#pragma once
#include"E_S_M/h.cpp/E_S_M.h"
#include<mutex>
#include<Windows.h>
#include<tlhelp32.h>

namespace Q_A {
	// 问答流图（QFM_Order/QFM_Parameter 及各链）的全局互斥：
	// 任何读写流图节点/链结构的代码路径在执行期间必须持有该锁——
	// ReadQuestionFlowMap 等返回的是页内视图，并发增删会使其悬空。
	extern std::recursive_mutex QuestionFlowMapMutex;

	// SEH（__except EXCEPTION_EXECUTE_HANDLER）会跳过 C++ 展开——
	// AV 时 lock_guard 析构不运行，本线程对该递归锁的持锁深度
	// 永久 +N：存活线程持锁不放 = 其它线程永远阻塞（沙盒冻结
	// 实证指纹：daemon 零 CPU、请求堆积、进程只剩请求线程）。
	// 在一切可能吞掉持锁期 AV 的 __except/线程退出路径调用：
	// 排干本线程残余深度。native_handle() -> _Mtx_internal_imp_t*，
	// _Thread_id/_Count 即持有者与递归深度（MSVC 14.x 布局）。
	// 锁孤儿救援：持锁线程死亡（AV/异常退出）且未经过任何排水路径时，
	// recursive_mutex 的 SRW 永占、所有等待者永久阻塞于 WaitOnAddress
	// （wedge 实证×2：id=-1/count=1 半程持锁 + id=死线程/count=-2 死持锁，
	// daemon 零 CPU、请求堆积、进程只剩请求线程）。
	// 三种孤儿形态：
	//   1) id=-1 && count!=0        —— 加锁半程死（count 写完 tid 未写）
	//   2) id=死线程 && count!=0    —— 持锁期死亡未排水
	//   3) srw!=0 && id=-1 && count==0 —— 最早半程死（SRW 已拿、簿记未写）
	// 救援必须两次观测间隔复验（正常加锁瞬态同形但仅持续纳秒级），
	// 然后 CAS 认领所有权、计数归一、走正常 unlock 释放 SRW。
	inline bool RecursiveMutexOwnerAlive(long Tid)
	{
		HANDLE Snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
		if (Snap == INVALID_HANDLE_VALUE) return true;  // 判不出按活处理
		THREADENTRY32 E; E.dwSize = sizeof(E);
		DWORD Self = GetCurrentProcessId();
		bool Alive = false;
		if (Thread32First(Snap, &E)) {
			do {
				if (E.th32OwnerProcessID == Self &&
					(long)E.th32ThreadID == Tid) { Alive = true; break; }
			} while (Thread32Next(Snap, &E));
		}
		CloseHandle(Snap);
		return Alive;
	}

	inline bool RecursiveMutexOrphanSuspect(_Mtx_internal_imp_t* M, long& Id)
	{
		Id = M->_Thread_id;
		int Cnt = M->_Count;
		void* Srw = M->_Critical_section._M_srw_lock;
		// SRW 未持有则不存在阻塞，且绝不能对未持锁调
		// unlock（对未持 SRWLOCK 释放是 UB，会写坏计数）。
		if (Srw == nullptr) return false;
		if (Id == -1) return true;  // died-in-unlock-tail orphan: SRW held, owner -1, Cnt==0
		// (40ms re-probe filters the ns-scale transient mid-lock/mid-unlock window)
		return Cnt != 0 && !RecursiveMutexOwnerAlive(Id);
	}

	inline bool RecursiveMutexRescueOrphan(std::recursive_mutex& Mtx)
	{
		try {
			_Mtx_internal_imp_t* M = reinterpret_cast<_Mtx_internal_imp_t*>(&Mtx);
			if (M == nullptr) return false;
			long Id;
			if (!RecursiveMutexOrphanSuspect(M, Id)) return false;
			Sleep(40);
			if (!RecursiveMutexOrphanSuspect(M, Id)) return false;
			const long Tid = (long)GetCurrentThreadId();
			if (Id == Tid) return false;
			if (_InterlockedCompareExchange(&M->_Thread_id, Tid, Id) != Id)
				return false;
			// 认领成功：计数归一后按正常 unlock 路径释放 SRW。
			M->_Count = 1;
			Mtx.unlock();
			return true;
		}
		catch (...) { return false; }
	}
	// 计数中毒救援：SEH 跳过 C++ 展开 + drain/relock 不配对会把
	// _Count 推到天文数字（实证 [WD] qfm=<tid>/528046628、1519819438），
	// 此后 unlock 永远无法归零 -> SRW 永占、全体线程饿死。
	// 正常持锁深度只有个位数，超过 PoisonLimit 只可能是簿记损坏：
	// CAS 认领所有权 -> 计数归一 -> 走正常 unlock 释放 SRW。
	inline bool RecursiveMutexRescuePoisoned(std::recursive_mutex& Mtx,
		long PoisonLimit = 100000)
	{
		try {
			_Mtx_internal_imp_t* M = reinterpret_cast<_Mtx_internal_imp_t*>(&Mtx);
			if (M == nullptr) return false;
			long Cnt = M->_Count;
			long Id = M->_Thread_id;
			void* Srw = M->_Critical_section._M_srw_lock;
			// 三种簿记损坏形态（[WD] 实证）：
			//   ① Cnt 天文数字（drain/relock 正反馈，528046628）
			//   ② Cnt < 0（unlock 多于 lock，-1）
			//   ③ Cnt == 0 但 SRW 仍被占（持锁与簿记脱钩）
			// 任一种都会让 unlock 永远无法归零 -> SRW 永占 -> 全体饿死。
			bool Poison = (Cnt > PoisonLimit) || (Cnt < 0) ||
				(Cnt == 0 && Srw != nullptr && Id != -1);
			if (!Poison) return false;
			if (Id == -1) return false;
			const long Tid = (long)GetCurrentThreadId();
			if (Id == Tid) return false;
			if (_InterlockedCompareExchange(&M->_Thread_id, Tid, Id) != Id)
				return false;
			M->_Count = 1;
			Mtx.unlock();
			return true;
		}
		catch (...) { return false; }
	}
	// 排干本线程残余深度，返回实际解锁层数（供"全释再重锁"精确配平）。
	// **只排本线程**：不能用 RescueOrphan 收尾——那个函数会给"疑似孤儿"
	// 的**其它线程**认领所有权并 unlock，等于替别人放锁；随后别人的
	// lock_guard 再 unlock 一次就把 _Count 打成负数、SRW 永占
	// （[STALL-RAW] qfm=<allotTid>/1 + allotBusy=1 实证）。
	// 孤儿/中毒回收统一交给看护线程（RecursiveMutexRescueOrphan/Poisoned）。
	inline unsigned int RecursiveMutexDrainSelfCount(std::recursive_mutex& Mtx)
	{
		unsigned int N = 0;
		try {
			_Mtx_internal_imp_t* M = reinterpret_cast<_Mtx_internal_imp_t*>(&Mtx);
			if (M == nullptr) return 0;
			const long Tid = (long)GetCurrentThreadId();
			for (int i = 0; i < 512 && M->_Thread_id == Tid && M->_Count > 0; i++) {
				Mtx.unlock();
				N++;
			}
		}
		catch (...) {}
		return N;
	}
	inline void RecursiveMutexDrainSelf(std::recursive_mutex& Mtx) { RecursiveMutexDrainSelfCount(Mtx); }
	inline void QuestionFlowMapDrainSelf() { RecursiveMutexDrainSelf(QuestionFlowMapMutex); }
	inline unsigned int QuestionFlowMapDrainSelfCount() { return RecursiveMutexDrainSelfCount(QuestionFlowMapMutex); }
	inline bool QuestionFlowMapRescuePoisoned() { return RecursiveMutexRescuePoisoned(QuestionFlowMapMutex); }

	inline bool QuestionFlowMapRescueOrphan() { return RecursiveMutexRescueOrphan(QuestionFlowMapMutex); }
	// 本线程对锁的递归深度（让位路径用）：嵌套派单（CalcWaitItem
	// 内联泵）下深度可 >1——单层 unlock 等于没放，等待窗内锁仍被占，
	// 外部相位/请求饿死（零 CPU 冻结实证）。读 _Count 供"全释再重锁"。
	inline unsigned int RecursiveMutexHoldDepth(std::recursive_mutex& Mtx)
	{
		try {
			_Mtx_internal_imp_t* M = reinterpret_cast<_Mtx_internal_imp_t*>(&Mtx);
			if (M == nullptr) return 0;
			if (M->_Thread_id != (long)GetCurrentThreadId()) return 0;
			long C = M->_Count;
			if (C <= 0) return 0;
			// 中毒计数必须 clamp：调用方按返回值逐层重锁，直接拿
			// 5 亿会让 for 循环 lock 5 亿次，把簿记损坏放大成永久饥饿。
			if (C > 64) return 64;
			return (unsigned int)C;
		}
		catch (...) { return 0; }
	}
	inline unsigned int QuestionFlowMapHoldDepth() { return RecursiveMutexHoldDepth(QuestionFlowMapMutex); }
	// 无锁原始快照：卡死归因时读"谁持锁、深度多少"。不能 try_lock——
	// 看门狗若也要拿锁，就会和被卡的线程一起堵死（实测带锁探针零输出）。
	// 这里只读 SRW 簿记两个字段，异常一律归零。
	inline void RecursiveMutexRawSnap(std::recursive_mutex& Mtx, long& Id, long& Cnt)
	{
		Id = -1; Cnt = 0;
		_Mtx_internal_imp_t* M = reinterpret_cast<_Mtx_internal_imp_t*>(&Mtx);
		if (M != nullptr) { Id = M->_Thread_id; Cnt = M->_Count; }
	}
	inline void QuestionFlowMapRawSnap(long& Id, long& Cnt) { RecursiveMutexRawSnap(QuestionFlowMapMutex, Id, Cnt); }
	// 栈余量探针：递归派单（AllotPD -> PDMain -> 节点函数 -> 嵌套泵）会把 1MB 线程栈用完，
	// 栈溢出是 fastfail（无 [FATAL]、进程直接消失）。返回当前 SP 到栈最低预留区的字节数。
	inline unsigned long long RecursiveStackRemain()
	{
		char Probe = 0;
		ULONG_PTR P = (ULONG_PTR)&Probe;
		MEMORY_BASIC_INFORMATION MBI;
		if (VirtualQuery((LPCVOID)P, &MBI, sizeof(MBI)) == 0) return 0;
		ULONG_PTR Alloc = (ULONG_PTR)MBI.AllocationBase;
		ULONG_PTR Low = (ULONG_PTR)MBI.BaseAddress;
		for (int I = 0; I < 4096; I++) {
			if (Low == 0) break;
			if (VirtualQuery((LPCVOID)(Low - 1), &MBI, sizeof(MBI)) == 0) break;
			if ((ULONG_PTR)MBI.AllocationBase != Alloc) break;
			Low = (ULONG_PTR)MBI.BaseAddress;
		}
		return (unsigned long long)(P - Low);
	}

	// 在飞节点映射执行计数（按引擎元素缓冲地址分桶）：
	// PD 线程派发的节点执行期间不在任何链上，链扫描无法感知——
	// 收尾判定以 InFlight==1（仅自身）作为"无在飞工作"依据。
	void QuestionFlowExecEnter(Element& Engine);
	void QuestionFlowExecLeave(Element& Engine);
	unsigned int QuestionFlowExecInFlight(Element& Engine);
	extern volatile unsigned int PDZDefragStage;
	extern volatile unsigned int PDZDefragMid;
	extern volatile unsigned int PDZExpandCallerId;

	// Hole-reuse veto hook. ExpandQuestionFlowMapFunction recycles freed slots;
	// a slot still held by a live Pending|Inspire post placeholder must not be
	// handed out again, or the next allocation overwrites that placeholder
	// before its capture chain runs and the task is lost. The host registers
	// a predicate here (return true = slot is reserved, skip it).
	void QuestionFlowSlotReserveHookSet(bool (*Fn)(unsigned int));

	// 静默栅：收尾开始后阻断业务节点的 PD 派发（白名单内的
	// 基础设施/收尾图 map 仍放行）。与在飞计数共用引擎键空间。
	void QuestionFlowQuiesceSet(Element& Engine);
	bool QuestionFlowQuiesced(Element& Engine);
	void QuestionFlowQuiesceClear(Element& Engine);
	bool QuestionFlowQuiesceBypass(Element& NodeMI);
	namespace QuestionNode_Struct {
		constexpr unsigned int AntecedentQuestionOrder		= 0;
		constexpr unsigned int PostQuestionOrder			= 1;
		constexpr unsigned int MapInformation				= 2;
		constexpr unsigned int DomainTree					= 3;
		constexpr unsigned int RangeTree					= 4;
		constexpr unsigned int MapActiveState				= 5;
		constexpr unsigned int LastAddress					= 6;
		constexpr unsigned int NextAddress					= 7;
		constexpr unsigned int SuperIndex					= 8;
	}

	namespace QuestionNode_StateCode {
		constexpr unsigned int QN_Zero				= 0;
		constexpr unsigned int QN_Processed			= 1;
		constexpr unsigned int QN_Tractable			= 2;
		constexpr unsigned int QN_Pending			= 3;
		constexpr unsigned int QN_Untractable		= 4;
		constexpr unsigned int QN_Wait				= 5;
		constexpr unsigned int QN_Success			= 6;
		constexpr unsigned int QN_TraUntractable	= 7;

		constexpr unsigned int QN_Parallel			= 0x8;
		constexpr unsigned int QN_Inspire			= 0x100;
	}

	bool SetQuestionNodeStateFunction(Element& Domain, Element& Range);

	extern Map SetQuestionNodeState;

	bool QuestionParameterNodeTest(Element& Ele, Set& S);

	extern Set QuestionParameterNode;

	bool ReleaseQuestionParameterNodeFunction(Element& Domain, Element& Range);

	extern Map ReleaseQuestionParameterNode;

	bool QuestionNodeSetTest(Element& Ele, Set& S);

	extern Set QuestionNodeSet;

	bool NewQuestionNodeFunction(Element& Domain, Element& Range);

	extern Map NewQuestionNode;

	bool SetQuestionNodeSuperIndexFunction(Element& Domain, Element& Range);

	extern Map SetQuestionNodeSuperIndex;

	bool SetQuestionNodeAntecedentFunction(Element& Domain, Element& Range);

	extern Map SetQuestionNodeAntecedent;

	bool GetQuestionNodeAntecedentFunction(Element& Domain, Element& Range);

	extern Map GetQuestionNodeAntecedent;

	bool SetQuestionNodePostFunction(Element& Domain, Element& Range);

	extern Map SetQuestionNodePost;

	bool GetQuestionNodePostFunction(Element& Domain, Element& Range);

	extern Map GetQuestionNodePost;

	bool SetQuestionNodeMapInformationFunction(Element& Domain, Element& Range);

	extern Map SetQuestionNodeMapInformation;

	bool GetQuestionNodeDomainFunction(Element& Domain, Element& Range);

	extern Map GetQuestionNodeDomain;

	bool SetQuestionNodeDomainFunction(Element& Domain, Element& Range);

	extern Map SetQuestionNodeDomain;

	bool GetQuestionNodeRangeFunction(Element& Domain, Element& Range);

	extern Map GetQuestionNodeRange;

	bool SetQuestionNodeRangeFunction(Element& Domain, Element& Range);

	extern Map SetQuestionNodeRange;

	bool ReleaseQuestionNodeFunction(Element& Domain, Element& Range);

	extern Map ReleaseQuestionNode;

	bool DeepCopyElementFunction(Element& Src, Element& Dst);

	bool RecursionCopyQuestionNodeTreeFunction(Element& Domain, Element& Range);

	extern Map RecursionCopyQuestionNodeTree;

	bool CopyQuestionNodeFunction(Element& Domain, Element& Range);

	extern Map CopyQuestionNode;

	bool SortQuestionNodeLinkOrderFunction(Element& Domain, Element& Range);

	extern Map SortQuestionNodeLinkOrder;

	bool ReleaseQuestionNodeLinkOrderFunction(Element& Domain, Element& Range);

	extern Map ReleaseQuestionNodeLinkOrder;

	namespace QuestionFlowMap_Struct {
		constexpr unsigned int QFM_Order				= 0;
		constexpr unsigned int QFM_FEAddress			= 1;
			constexpr unsigned int QFM_ProcessedF				= 0;
			constexpr unsigned int QFM_TractableF				= 1;
			constexpr unsigned int QFM_PendingF					= 2;
			constexpr unsigned int QFM_UntractableF				= 3;
			constexpr unsigned int QFM_ProcessedE				= 4;
			constexpr unsigned int QFM_TractableE				= 5;
			constexpr unsigned int QFM_PendingE					= 6;
			constexpr unsigned int QFM_UntractableE				= 7;
		constexpr unsigned int QFM_Parameter			= 2;
			constexpr unsigned int QFM_PageSize					= 0;
			constexpr unsigned int QFM_ExpandSize				= 1;
			constexpr unsigned int QFM_RetainSize				= 2;
			constexpr unsigned int QFM_End						= 3;
			constexpr unsigned int QFM_LazyNumber				= 4;
			constexpr unsigned int QFM_FirstEmpty				= 5;
	}

	namespace QuestionFlowMap_ReplacePackage {
		constexpr unsigned int Package_RemoveNode		= 0;
		constexpr unsigned int Package_AddNode			= 1;
		constexpr unsigned int Package_ResetANP			= 2;
		constexpr unsigned int Package_ResetPNA			= 3;
		constexpr unsigned int Package_LoginElement		= 4;
		constexpr unsigned int Package_LogoutElement	= 5;
	}

	bool QuestionFlowMapReplacePackageTest(Element& Ele, Set& S);

	extern Set QuestionFlowMapReplacePackage;

	bool QuestionFlowMapTest(Element& Ele, Set& S);

	extern Set QuestionFlowMap;

	bool NewQuestionFlowMapFunction(Element& Domain, Element& Range);
	
	extern Map NewQuestionFlowMap;

	bool ExpandQuestionFlowMapFunction(Element& Domain, Element& Range);
	// 启动体检清扫：清除历史遗留坏节点，返回清扫数。
	unsigned int SweepQuestionFlowMapFunction(Element& QFM);

	extern Map ExpandQuestionFlowMap;

	bool DefragmentQuestionFlowMapFunction(Element& Domain, Element& Range);

	extern Map DefragmentQuestionFlowMap;

	bool GetQuestionFlowMapFunction(Element& Domain, Element& Range);

	extern Map GetQuestionFlowMap;

	bool PutQuestionFlowMapFunction(Element& Domain, Element& Range);

	extern Map PutQuestionFlowMap;

	bool ReadQuestionFlowMapFunction(Element& Domain, Element& Range);

	extern Map ReadQuestionFlowMap;

	// 期二：SEH 安全节点读——描述符完好但 KeySpace 已野的槽位
	// 连 ElementOrderSetTest/GetEleOrderSize 都会 AV，经此收敛。
	bool SafeReadQuestionNodeState(Element& Nd, unsigned int& State);
	// 读完整状态字（基础态 | 标志位）。上面那个只返回基础态（& 0x7），
	// 任何 `状态 & QN_Inspire` 的判断都必须用这个版本，否则恒为假。
	bool SafeReadQuestionNodeStateFull(Element& Nd, unsigned int& State);
	bool SafeQuestionNodeField(Element& Nd, unsigned int Field, Element*& Out);

	bool RemoveQuestionFlowMapNodeFunction(Element& Domain, Element& Range);

	extern Map RemoveQuestionFlowMapNode;

	bool TurnOrderToActiveQuestionFlowMapFunction(Element& Domain, Element& Range);

	extern Map TurnOrderToActiveQuestionFlowMap;

	bool OrderAddQuestionFlowMapFunction(Element& Domain, Element& Range);

	extern Map OrderAddQuestionFlowMap;

	bool FirstTractableQuestionFlowMapFunction(Element& Domain, Element& Range);

	extern Map FirstTractableQuestionFlowMap;

	bool FirstPendingQuestionFlowMapFunction(Element& Domain, Element& Range);

	extern Map FirstPendingQuestionFlowMap;

	bool FirstProcessedQuestionFlowMapFunction(Element& Domain, Element& Range);

	extern Map FirstProcessedQuestionFlowMap;

	bool FirstUntractableQuestionFlowMapFunction(Element& Domain, Element& Range);

	extern Map FirstUntractableQuestionFlowMap;

	bool NextQuestionFlowMapAddressFunction(Element& Domain, Element& Range);

	extern Map NextQuestionFlowMapAddress;

	bool BackPushQuestionFlowMapFunction(Element& Domain, Element& Range);

	extern Map BackPushQuestionFlowMap;

	bool LazyExpandQuestionFlowMapFunction(Element& Domain, Element& Range);

	extern Map LazyExpandQuestionFlowMap;

	bool ReplaceQuestionFlowMapFunction(Element& Domain, Element& Range);

	extern Map ReplaceQuestionFlowMap;

	bool ReleaseQuestionFlowMapFunction(Element& Domain, Element& Range);

	extern Map ReleaseQuestionFlowMap;

	bool QuoteQuestionFlowMapTest(Element& Ele, Set& S);

	extern Set QuoteQuestionFlowMap;

	bool NewQuoteQuestionFlowMapFunction(Element& Domain, Element& Range);

	extern Map NewQuoteQuestionFlowMap;

	bool ReleaseQuoteQuestionFlowMapFunction(Element& Domain, Element& Range);

	extern Map ReleaseQuoteQuestionFlowMap;

	/*
	namespace QuestionNodeOrder_Struct {
		constexpr unsigned int QNO_Order		= 0;
		constexpr unsigned int QNO_Parameter	= 1;
			constexpr unsigned int QNO_PageSize		= 0;
			constexpr unsigned int QNO_First		= 1;
			constexpr unsigned int QNO_End			= 2;
			constexpr unsigned int QNO_ExpandSize	= 3;
			constexpr unsigned int QNO_RetainSize	= 4;
			constexpr unsigned int QNO_OrderSize	= 5;
	}

	using namespace QuestionNodeOrder_Struct;

	bool QuestionNodeOrderTest(Element& Ele, Set& S);

	extern Set QuestionNodeOrder;

	bool NewQuestionNodeOrderFunction(Element& Domain, Element& Range);

	extern Map NewQuestionNodeOrder;

	bool ExpandQuestionNodeOrderFunction(Element& Domain, Element& Range);

	extern Map ExpandQuestionNodeOrder;

	bool ReadQuestionNodeOrderFunction(Element& Domain, Element& Range);

	extern Map ReadQuestionNodeOrder;

	bool GetQuestionNodeOrderFunction(Element& Domain, Element& Range);

	extern Map GetQuestionNodeOrder;
	
	bool PutQuestionNodeOrderFunction(Element& Domain, Element& Range);

	extern Map PutQuestionNodeOrder;

	bool QuestionNodeOrderEmptyTestFunction(Element& Domain, Element& Range);

	extern Map QuestionNodeOrderEmptyTest;

	bool ReleaseQuestionNodeOrderFunction(Element& Domain, Element& Range);

	extern Map ReleaseQuestionNodeOrder;

	namespace QuestionMap_Struct {
		constexpr unsigned int QM_Order_Processed		= 0;
		constexpr unsigned int QM_Order_Tractable		= 1;
		constexpr unsigned int QM_Order_Pending			= 2;
		constexpr unsigned int QM_Order_Untractable		= 3;
	}

	using namespace QuestionMap_Struct;

	bool QuestionMapSetTest(Element& Ele, Set& S);

	extern Set QuestionMapSet;

	bool ResloveQuestionMapAddressFunction(Element& Domain, Element& Range);

	extern Map ResloveQuestionMapAddress;

	bool CompoundQuestionMapAddressFunction(Element& Domain, Element& Range);

	extern Map CompoundQuestionMapAddress;

	bool NewQuestionMapFunction(Element& Domain, Element& Range);

	extern Map NewQuestionMap;

	bool ReleaseQuestionMapFunction(Element& Domain, Element& Range);

	extern Map ReleaseQuestionMap;
	*/

}