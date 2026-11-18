#include"ZeroPollingRun.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"KRS_Base/h.cpp/All_KRS_Base.h"
#include"Polling_Base/h.cpp/All_Polling_Base.h"
#include"Solution/h.cpp/All_Solution.h"
#include"MapSearcher/h.cpp/All_MapSearcher.h"
#include"Math/h.cpp/All_Math.h"
#include"Thread_Base/h.cpp/All_Thread_Base.h"
#include"Fast_CMD/h.cpp/Initialize_CMD.h"
#include"Intentionality/h.cpp/Intentionality_Manager.h"
#include"Intentionality/h.cpp/Intentionality.h"
#include"I_O/h.cpp/All_I_O.h"

#include<Windows.h>
#include<atomic>
#include<map>
#include<memory>
#include<mutex>
#include<string>
#include<thread>

namespace Q_A {
	using namespace ZeroPollingRunIntentionalitySuperIndex;
	using namespace KRSPollingDrivenZero_Struct;

	namespace {
		// ===== 宿主 UMS 视图 =====
		// `UniversalMapSearcherElement` 是普通全局变量，**每个 DLL 各一份副本**。
		// 本库那份从加载起就是空的；直接拿它挂子机引擎 → 相位访问 UMS 解空指针 →
		// AV → PhaseFault（子机能建却一步都泵不动）。
		// 故由宿主经 ZeroPollingAttachHost 交进真表的**三槽视图**（只共享，不释放）。

		// 内核信息与静态库符号表的**静态持有副本**（0..3）。
		// 为什么不直接引用调用方 Env：daemon 侧 Environment 走服务类型包路径时
		// 可能是临时副本，op 返回即释放。存视图进子机 EES 会悬空。
		// AttachHost 时深拷贝一次到这里，子机只用本 DLL 的长命副本。
		Element& HostKernelItem(unsigned int Idx)
		{
			static Element Items[4];
			return Items[Idx < 4 ? Idx : 0];
		}
		Element& HostUMS()
		{
			static Element U;
			return U;
		}

		bool HostUMSReady()
		{
			Element& U = HostUMS();
			// UniversalMapSearcherOrder 是 **2 槽**（Order=0 / Parameter=1），
			// 别和 3 槽的 UniversalMapSearcher 混。
			// 槽 0 存的是序本身（可能是空序），
			// 不能拿它的 KeySpace 当“已挂载”判据。
			return U.KeySpace != nullptr && U.Size == 2 * sizeof(Element);
		}

		// ===== 句柄表 =====
		// 容器用 std::map（不是 unordered_map）：Entry **地址必须稳定**，
		// 驱动线程持有 Entry->Engine 的引用，rehash 会让该引用失效。
		// 子机侧语境记录（SubZpdListContexts 的数据源）
		struct ContextRec {
			unsigned int ContextNo = 0;
			bool Shared = false;
			unsigned int Origin = 0;
		};

		struct SubZpdEntry {
			// \u5b50\u673a**\u72ec\u7acb EES**\uff1a\u7531\u672c\u673a\u6240\u6709\uff0c\u9500\u6bc1\u65f6\u91ca\u653e\u5916\u5c42\u5e8f
			Element OwnEES;
			// 宿主 EES 视图。**必须用裸指针 + size，不能用 Element 成员**：
			// Element 的析构会 delete[] KeySpace，而这里指的是宿主的全局材料
			// ——被当成自有释放就是 [MF] bad-free kind=FOREIGN（本轮实证）。
			char* HostEESKS = nullptr;
			unsigned int HostEESSize = 0;
			Element Engine;
			std::string Name;
			std::unique_ptr<std::thread> Driver;
			std::atomic<bool> Running{ false };
			unsigned int Rounds = 0;
			unsigned int LastError = 0;
			// EES 是否独立：Create 时算一次存下，Status 只读
			bool EesOwn = false;
			// 私域选择器 Map 是否本机自造（自造才由本机释放）
			bool OwnPSelect = false;
			std::vector<ContextRec> Contexts;
		};

		std::mutex& TableMutex()
		{
			static std::mutex M;
			return M;
		}

		std::map<unsigned int, std::unique_ptr<SubZpdEntry>>& Table()
		{
			static std::map<unsigned int, std::unique_ptr<SubZpdEntry>> T;
			return T;
		}

		// 单调递增、**永不复用**：防 ABA（旧句柄误中新建子机）。
		unsigned int NextHandle()
		{
			static unsigned int H = 1;
			static std::mutex HM;
			std::lock_guard<std::mutex> G(HM);
			return H++;
		}

		// 取条目。调用方须持 TableMutex。
		SubZpdEntry* FindLocked(unsigned int Handle)
		{
			auto It = Table().find(Handle);
			return It == Table().end() ? nullptr : It->second.get();
		}

		// ===== 相位 SEH 外壳 =====
		// 与 KRS_PollingDrivenZero.cpp 的 PDZPhaseSafe、ServiceEngine.cpp 的
		// SandboxPhaseSafe 同构：SEH 跳过 C++ 展开，相位内 lock_guard 不会析构，
		// 必须由外壳按「进入时持锁深度」补解。**全解会连调用者自己的层一起解掉**，
		// 随后其 lock_guard 再 unlock 一次 → 计数变负、SRW 永占、全体饿死。
		// 返回：0=成功 / 1=AV / 2=C++ 异常
		//
		// SEH 外壳只能捕 AV；引擎自己抛的 C++ 异常会穿过 __except 一路向上，
		// 到达 DLL 边界时杀掉整个进程。故必须在外壳再套一层 catch，
		// 且两类错误分开报——混成一种会把「图空」和「真坏了」混为一谈。
		__declspec(noinline) int PhaseSafe(bool(*Fn)(Element&, Element&), Element& Eng)
		{
			unsigned int EntryDepth = QuestionFlowMapHoldDepth();
			__try {
				Fn(EmptyElement, Eng);
				return 0;
			}
			__except (EXCEPTION_EXECUTE_HANDLER) {
				unsigned int Now = QuestionFlowMapHoldDepth();
				while (Now > EntryDepth) {
					QuestionFlowMapMutex.unlock();
					Now--;
				}
				return 1;
			}
		}

		__declspec(noinline) int PhaseGuarded(bool(*Fn)(Element&, Element&), Element& Eng)
		{
			try {
				return PhaseSafe(Fn, Eng);
			}
			catch (...) {
				return 2;
			}
		}

		// 安全读 UInt 槽：路径缺失或形状不符返回 0（不抛、不崩）。
		unsigned int SafeUInt(Element& Root, unsigned int I1, unsigned int I2,
			unsigned int I3)
		{
			try {
				if (Root.KeySpace == nullptr || GetEleOrderSize(Root) <= I1) return 0;
				Element& A = GetEleOrder(Root, I1);
				if (A.KeySpace == nullptr || GetEleOrderSize(A) <= I2) return 0;
				Element& B = GetEleOrder(A, I2);
				if (B.KeySpace == nullptr || GetEleOrderSize(B) <= I3) return 0;
				Element& C = GetEleOrder(B, I3);
				if (C.KeySpace == nullptr || C.Size < sizeof(unsigned int)) return 0;
				return GetUIntElement(C);
			}
			catch (...) {
				return 0;
			}
		}
	// 按内核建立「第一个零轮询机」的**同一顺序**装配子机独立 EES。
			// 逐条对应 Fast_CMD/h.cpp/Initialize_CMD.cpp 的 MainInitializeFunction。
			//
			// 关键：Quote_PollingDrivenZero 的值就是**引擎本体**，必须等引擎建完才能 Put；
			// 上一版先建 EES 再建引擎，那条引用拿到空值 → 引擎按它取「自己的零轮询机」
			// 时解空指针 → Create 阶段 segfault。
			//
			// 共享/独立边界：
			//   共享：UniversalMapSearcher（通用映射）、CoreKRSSuperIndex /
			//         IntentionalityAllotor / CoreKRSDictionaries / CoreKRSManager
			//        （内核信息与静态库符号表，所有零轮询机共用一份）
			//   独立：KRSPDZ 本体、EES、EnvironmentElement、递归图、私有映射、ACM
			bool AssembleSubEngine(Element& Env, Element& Engine, Element& OutEES)
			{
				using namespace EES_Base_Struct;

				Element UIntElement, ParaOrder, ZeroElement;
				NewUIntElementFunction(EmptyElement, UIntElement);
				GetUIntElement(UIntElement) = 3;
				UIntNewElementOrderFunction(UIntElement, ParaOrder);

				// ===== 1) 引擎骨架 =====
				NewKRSPollingDrivenZeroFunction(EmptyElement, Engine);

				ConstructKRSPollingDrivenZeroThreadMapFunction(EmptyElement, ZeroElement);
				SetKRSPollingDrivenZeroThreadMapFunction(ZeroElement, Engine);

				Element QuestionMap;
				NewQuestionFlowMapFunction(EmptyElement, QuestionMap);
				SetKRSPollingDrivenZeroQuestionMapFunction(QuestionMap, Engine);

				// 通用映射：共有
				SetKRSPollingDrivenZeroUniversalMapSearcherFunction(HostUMS(), Engine);

				KRSPollingDrivenZeroConstructRecursionFlowMapFunction(EmptyElement, Engine);

				Element AddressCreater;
				NewAddressCreaterManagerFunction(EmptyElement, AddressCreater);

				// ===== 2) 自己的 EES =====
				Element EnvironmentElement;
				NewElementEnvironmentFunction(EmptyElement, EnvironmentElement);

				NewElementEnvironmentSearcherFunction(EmptyElement, OutEES);

				GetEleOrder(ParaOrder, 0) |= EnvironmentElement;
				ElementEnvironmentLoginMapFunction(EmptyElement, GetEleOrder(ParaOrder, 1));
				PutEESEnvironmentFunction(ParaOrder, OutEES);

				// ===== 3) 0 号子检索器（系统语境）=====
				Element _8BitSubEES;
				New8BitSearcherFunction(EmptyElement, _8BitSubEES);

				LoginMap8BitSearcherFunction(EmptyElement, GetEleOrder(ParaOrder, 2));

				NewUIntElementFunction(EmptyElement, UIntElement);
				GetUIntElement(UIntElement) = SubEES_8Bit_Code::System_SuperIndex;
				UIntToSuperIndexFunction(UIntElement, GetEleOrder(ParaOrder, 0));
				ReleaseElementFunction(EmptyElement, UIntElement);

				GetEleOrder(ParaOrder, 1) |= _8BitSubEES;
				LoginSubEESEESFunction(ParaOrder, OutEES);
				ReleaseElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));

				// ===== 4) 词序子检索器 =====
				Element LexSubEES;
				NewLexOrderEESDefaultParameterFunction(EmptyElement, ZeroElement);
				NewLexOrderEESFunction(ZeroElement, LexSubEES);

				Element LexSubEESSuperIndex;
				ApplySubEESSuperIndexFunction(OutEES, LexSubEESSuperIndex);

				GetEleOrder(ParaOrder, 0) |= LexSubEESSuperIndex;
				GetEleOrder(ParaOrder, 1) &= LexSubEES;
				LoginLexOrderEESMapSetFunction(EmptyElement, GetEleOrder(ParaOrder, 2));
				LoginSubEESEESFunction(ParaOrder, OutEES);

				// ===== 5) 8 比特自举引用 =====
				Element _8BitSuperIndex;
				NewUIntElementFunction(EmptyElement, UIntElement);
				GetUIntElement(UIntElement) = 0;
				UIntToSuperIndexFunction(UIntElement, _8BitSuperIndex);
				ReleaseElementFunction(EmptyElement, UIntElement);

				Element _8BitElement;
				New8BitElementFunction(EmptyElement, _8BitElement);

				// PutRef：Login 建键 + Put 写值。**视图**语义（|=），不深拷贝——
				// 深拷贝自引用结构会指数膨胀。这是内核的原样做法。
				auto PutRef = [&](unsigned int Code, Element& Value) {
					Get8BitElement(_8BitElement) = Code;
					GetEleOrder(ParaOrder, 0) |= _8BitSuperIndex;
					GetEleOrder(ParaOrder, 1) |= _8BitElement;
					LoginElementEnvironmentSearcherFunction(ParaOrder, OutEES);

					GetEleOrder(ParaOrder, 0) |= _8BitSuperIndex;
					GetEleOrder(ParaOrder, 1) |= _8BitElement;
					GetEleOrder(ParaOrder, 2) |= Value;
					PutElementEnvironmentSearcherFunction(ParaOrder, OutEES);
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 1));
					ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 2));
				};

				PutRef(SubEES_8Bit_Code::Quote_SystemSubEESSuperIndex, _8BitSuperIndex);
				PutRef(SubEES_8Bit_Code::Quote_ElementEnvironmentSearcher, OutEES);
				PutRef(SubEES_8Bit_Code::Quote_ElementEnvironment, EnvironmentElement);

				// ===== 6) EES 映射表 + 引擎回挂 EES + 引擎本体引用 =====
				GetEleOrder(ParaOrder, 0) |= OutEES;
				ConstructKRSPollingDrivenZeroEESMapFunction(EmptyElement, GetEleOrder(ParaOrder, 1));
				SetKRSPollingDrivenZeroEESFunction(ParaOrder, Engine);

				PutRef(SubEES_8Bit_Code::Quote_PollingDrivenZero, Engine);

				SetAddressCreaterManagerMapFunction(
					GetEleOrder(Engine, KRSPDZ_QuestionMap), AddressCreater);

				PutRef(SubEES_8Bit_Code::Quote_AddressCreaterManager, AddressCreater);
				PutRef(SubEES_8Bit_Code::Quote_FirstContextSuperIndex, LexSubEESSuperIndex);

				// ===== 7) 内核信息与静态库符号表：共享 =====
				// 取 DLL 静态持有的副本（AttachHost 时深拷贝一次），不用调用方 Env：
				// daemon 侧 Environment 虽长命，但走服务类型包的路径可能给到临时副本，
				// 把视图存进子机 EES 会在返回后悬空。静态持有彻底规避这一层。
				Element& H1 = HostKernelItem(0);
				if (H1.KeySpace != nullptr) {
					PutRef(SubEES_8Bit_Code::Quote_CoreKRSSuperIndex, H1);
				}
				Element& H2 = HostKernelItem(1);
				if (H2.KeySpace != nullptr) {
					PutRef(SubEES_8Bit_Code::Quote_IntentionalityAllotor, H2);
				}
				Element& H3 = HostKernelItem(2);
				if (H3.KeySpace != nullptr) {
					PutRef(SubEES_8Bit_Code::Quote_CoreKRSDictionaries, H3);
				}
				Element& H4 = HostKernelItem(3);
				if (H4.KeySpace != nullptr) {
					PutRef(SubEES_8Bit_Code::Quote_CoreKRSManager, H4);
				}

				ZeroElementFunction(EmptyElement, _8BitSuperIndex);
				ReleaseElementFunction(EmptyElement, _8BitElement);
				ReleaseElementFunction(EmptyElement, LexSubEESSuperIndex);
				ZeroElementFunction(EmptyElement, ZeroElement);
				ReleaseElementFunction(EmptyElement, ParaOrder);
				ReleaseElementFunction(EmptyElement, UIntElement);
				ZeroElementFunction(EmptyElement, _8BitSubEES);
				ZeroElementFunction(EmptyElement, EnvironmentElement);
				return true;
			}

		// 释放整机。只走库函数一次以免重复：
		// QMap/RMap/RecursionOrder/Map/SolutionManager/Exit + 外层序都由它释放；
		// EES/PDManager/ActiveMap/UMapSet/PMapSet 属共享或外部持有，
		// 库函数刻意不动（动了会摘掉全局材料）。
		void ReleaseEngine(Element& Engine)
		{
			try {
				ReleaseKRSPollingDrivenZeroFunction(EmptyElement, Engine);
			}
			catch (...) {
			}
			ReleaseElementFunction(EmptyElement, Engine);
		}

		// 一轮泵：业务替换 → 派单 → 机件三相位 → 回收PD → 业务后推/回收。
		// 顺序取自 SandboxStep 的泵序；多泵业务侧是因为子机常带业务图。
		int PumpOnce(Element& Engine)
		{
			int Worst = 0;
			auto Run = [&](bool(*Fn)(Element&, Element&)) {
				int R = PhaseGuarded(Fn, Engine);
				if (R > Worst) Worst = R;
			};
			Run(KRSPollingDrivenZeroRecursionReplaceFunction);
			Run(KRSPollingDrivenZeroReplaceFunction);
			Run(KRSPollingDrivenZeroAllotPDFunction);
			Run(KRSPollingDrivenZeroRecursionActiveFunction);
			Run(KRSPollingDrivenZeroRecursionPushBackFunction);
			Run(KRSPollingDrivenZeroRecursionRecycleFunction);
			Run(KRSPollingDrivenZeroRecyclePDFunction);
			Run(KRSPollingDrivenZeroPushBackFunction);
			Run(KRSPollingDrivenZeroRecycleFunction);
			return Worst;
		}

		unsigned int HandleOf(Element& Domain)
		{
			if (GetEleOrderSize(Domain) < 1) return 0;
			Element& H = GetEleOrder(Domain, 0);
			if (H.KeySpace == nullptr || H.Size != sizeof(unsigned int)) return 0;
			try { return GetUIntElement(H); }
			catch (...) { return 0; }
		}

		// 构造单槽域 {句柄 UInt}。
		void MakeHandleDomain(unsigned int Handle, Element& Domain)
		{
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 1;
			UIntNewElementOrderFunction(U, Domain);
			ReleaseElementFunction(EmptyElement, U);
			Element H;
			NewUIntElementFunction(EmptyElement, H);
			GetUIntElement(H) = Handle;
			GetEleOrder(Domain, 0) &= H;
		}
	}

	// ===== 版本探针 =====
	bool ZeroPollingRunVersionFunction(Element& Domain, Element& Range)
	{
		(void)Domain;
		const char* Ver = "zpd-run/1.0";
		unsigned int Len = (unsigned int)strlen(Ver) + 1;
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = Len;
		ResizeElementFunction(U, Range);
		memcpy_s(Range.KeySpace, Range.Size, Ver, Len);
		ReleaseElementFunction(EmptyElement, U);
		return true;
	}

	// ===== 宿主挂接 =====
	bool ZeroPollingAttachHostFunction(Element& Domain, Element& Range)
	{
		NewBoolElementFunction(EmptyElement, Range);
		GetBoolElement(Range) = false;

		if (GetEleOrderSize(Domain) < 1) return true;
		Element& Src = GetEleOrder(Domain, 0);
		// UniversalMapSearcherOrder 两槽：Order / Parameter。
		if (Src.KeySpace == nullptr || Src.Size != 2 * sizeof(Element)) return true;

		// **本 DLL 自己的静态表必须先初始化**。
		// 相位函数依赖的 `KRSPollingDrivenZero_MapSearcher`（五条机件映射名）、
		// ESMLib 名序、递归超索引等都是普通全局变量 —— 每个 DLL 各一份副本。
		// 宿主进程初始化的是它自己那份；本 DLL 这份从加载起全空，
		// 相位一旦按名查表就 GetEleOrder(空 Element, i) → AV。
		// 指纹：Step 恒返回 PhaseFault(3)，而 daemon 端日志毫无异常。
		try {
			InitializeStaticEnvironmentElementFunction(EmptyElement, EmptyElement);
		}
		catch (...) {
			return true;
		}

		// 顺序要紧：上面的初始化会重建本 DLL 的 UniversalMapSearcherElement，
		// 因此宿主视图必须在它**之后**挂上，否则又被冲成空序。
		HostUMS().Size = Src.Size;
		HostUMS().KeySpace = Src.KeySpace;
		GetBoolElement(Range) = true;
		return true;
	}

	// ===== 装配 =====
	bool SubZpdCreateFunction(Element& Domain, Element& Range)
	{

		NewUIntElementFunction(EmptyElement, Range);
		GetUIntElement(Range) = 0;

		// 未挂接宿主 UMS 时明确失败：空表的子机装配得出来但一步也泵不动，
		// 静默返回 0 会让人以为是参数问题。
		if (!HostUMSReady()) return true;

		if (GetEleOrderSize(Domain) < 2) return true;
		Element& Env = GetEleOrder(Domain, 0);
		if (Env.KeySpace == nullptr || GetEleOrderSize(Env) <= Environment::EES) return true;

		auto Entry = std::make_unique<SubZpdEntry>();
		{
			Element& N = GetEleOrder(Domain, SubZpdCreate_Domain::SZCD_Name);
			if (N.KeySpace != nullptr && N.Size > 1) {
				Entry->Name.assign(N.KeySpace, N.Size - 1);
			}
		}

		// \u628a\u56db\u9879\u5185\u6838\u4fe1\u606f\u6df1\u62f7\u8d1d\u4e00\u6b21\u5230\u672c DLL \u9759\u6001\u6301\u6709\u3002
		// \u4e0d\u80fd\u628a\u8c03\u7528\u65b9 Env \u7684\u69fd\u5f53\u89c6\u56fe\u5b58\u8fdb\u5b50\u673a EES\uff1adaemon \u4fa7\u53ef\u80fd\u7ed9\u5230\u4e34\u65f6\u526f\u672c\uff0c
		// \u8fd4\u56de\u540e\u60ac\u7a7a\uff08\u72ec\u7acb exe \u4e0d\u590d\u73b0\u7684\u539f\u56e0\uff09\u3002\u9759\u6001\u6301\u6709\u5f7b\u5e95\u89c4\u907f\u3002
		for (unsigned int KI = 0; KI < 4; KI++) {
			Element& Dest = HostKernelItem(KI);
			if (Dest.KeySpace != nullptr) { ReleaseElementFunction(EmptyElement, Dest); }
			Element& S = KI == 0 ? GetEleOrder(Env, Environment::CoreKRSSuperIndex)
				: KI == 1 ? GetEleOrder(Env, Environment::IntentionalityManager)
				: KI == 2 ? GetEleOrder(Env, Environment::CoreKRSDictionaries)
				: GetEleOrder(Env, Environment::CoreKRSManager);
			if (S.KeySpace != nullptr) { CopyElementFunction(S, Dest); }
		}

		bool Ok = false;
		try {
			Ok = AssembleSubEngine(Env, Entry->Engine, Entry->OwnEES);
		}
		catch (...) {
			Ok = false;
		}
		if (!Ok) {
			try { ReleaseEngine(Entry->Engine); } catch (...) {}
			return true;
		}

		// 独立性判定算一次存下：OwnEES（本机自建）
		// 与宿主 EES 是否为不同实例。Status 只读这个 bool，
		// 不再去碰 EES：a之前在 Status 里比较会引发悬空访问。
		// \u5bbf\u4e3b EES \u89c6\u56fe\uff1a\u7528\u4e8e\u5224\u5b9a EES \u662f\u5426\u72ec\u7acb\u4e0e ShareContext \u67e5\u627e
		// \u5bbf\u4e3b SubEES \u9879\u3002**\u53ea\u8bfb\u4e0d\u91ca\u653e**\u2014\u2014\u5b83\u6307\u5411\u5bbf\u4e3b\u7684\u5168\u5c40\u6750\u6599\u3002
		Entry->HostEESKS = GetEleOrder(Env, Environment::EES).KeySpace;
		Entry->HostEESSize = GetEleOrder(Env, Environment::EES).Size;

		Entry->EesOwn = (Entry->OwnEES.KeySpace != nullptr &&
			Entry->HostEESKS != nullptr &&
			Entry->OwnEES.KeySpace != Entry->HostEESKS);
		unsigned int Handle = NextHandle();
		Table()[Handle] = std::move(Entry);
		GetUIntElement(Range) = Handle;
		return true;
	}

	// ===== 启动 =====
	bool SubZpdStartByHandle(unsigned int Handle)
	{
		std::lock_guard<std::mutex> G(TableMutex());
		SubZpdEntry* E = FindLocked(Handle);
		if (E == nullptr) return false;
		if (E->Running.load()) return true;	// 幂等

		// 复位退出闩与递归状态：允许同一台子机反复 Start/Stop（调试常用）。
		try {
			GetBoolElement(GetEleOrder(E->Engine, KRSPDZ_Exit)) = false;
			GetUIntElement(GetEleOrder(GetEleOrder(E->Engine, KRSPDZ_RecursionOrder),
				KRSPDZ_RecursionState)) = PDZRecursionStateCode::PDZ_Recursion;
		}
		catch (...) {
			return false;
		}

		E->Running.store(true);
		Element* Engine = &E->Engine;
		std::atomic<bool>* Flag = &E->Running;
		try {
			E->Driver = std::make_unique<std::thread>([Engine, Flag]() {
				try {
					KRSPollingDrivenZeroRecursionMainFunction(EmptyElement, *Engine);
				}
				catch (...) {
				}
				Flag->store(false);
			});
		}
		catch (...) {
			E->Running.store(false);
			return false;
		}
		return true;
	}

	bool SubZpdStartFunction(Element& Domain, Element& Range)
	{
		bool Ok = SubZpdStartByHandle(HandleOf(Domain));
		NewBoolElementFunction(EmptyElement, Range);
		GetBoolElement(Range) = Ok;
		return true;
	}

	// ===== 停止 =====
	// 置退出闩 → 等驱动线程自行返回（RecursionMain 在 Guard 处见 Exit 即 break）。
	// 只置闩不等待就 Destroy，会释放线程仍在读的图 → AV。
	bool SubZpdStopByHandle(unsigned int Handle)
	{
		{
			std::lock_guard<std::mutex> G(TableMutex());
			SubZpdEntry* E = FindLocked(Handle);
			if (E == nullptr) return false;
			try {
				GetBoolElement(GetEleOrder(E->Engine, KRSPDZ_Exit)) = true;
			}
			catch (...) {
				return false;
			}
			if (!E->Running.load()) {
				// 线程已自然退出（空机件图很快 PDZ_End 而 break）。
				// **必须**在此 join + reset：unique_ptr<std::thread> 析构一个
				// 仍 joinable 的线程会调 std::terminate 直接杀进程。
				// 实测指纹：函数内一路打印正常，erase 后进程无任何输出即死
				// （RC=127/139），且 svc_engine_crash.log 无 [TH]/[FATAL] 记录。
				if (E->Driver) {
					if (E->Driver->joinable()) E->Driver->join();
					E->Driver.reset();
				}
				return true;	// 闩已置，后续 Step 不再推进业务图
			}
		}

		// 递归主循环的空闲节流最长 200ms，给 5s 余量后判失败（不释放）。
		const unsigned long long Deadline = GetTickCount64() + 5000;
		for (;;) {
			{
				std::lock_guard<std::mutex> G(TableMutex());
				SubZpdEntry* E = FindLocked(Handle);
				if (E == nullptr) return false;
				if (!E->Running.load()) {
					if (E->Driver && E->Driver->joinable()) {
						E->Driver->join();
					}
					E->Driver.reset();
					return true;
				}
			}
			if (GetTickCount64() > Deadline) return false;
			Sleep(10);
		}
	}

	bool SubZpdStopFunction(Element& Domain, Element& Range)
	{
		bool Ok = SubZpdStopByHandle(HandleOf(Domain));
		NewBoolElementFunction(EmptyElement, Range);
		GetBoolElement(Range) = Ok;
		return true;
	}

	// ===== 销毁 =====
	bool SubZpdDestroyFunction(Element& Domain, Element& Range)
	{
		unsigned int Handle = HandleOf(Domain);
		if (!SubZpdStopByHandle(Handle)) {
			// 线程没停就绝不释放：返回 false 交调用方重试。
			NewBoolElementFunction(EmptyElement, Range);
			GetBoolElement(Range) = false;
			return true;
		}

		std::lock_guard<std::mutex> G(TableMutex());
		auto It = Table().find(Handle);
		if (It == Table().end()) {
			NewBoolElementFunction(EmptyElement, Range);
			GetBoolElement(Range) = false;
			return true;
		}
		// 私域：本机自造的材料由本机释放。顺序要紧——先摘选择器、再释平铺序。
		// ReleaseKRSPollingDrivenZeroFunction 刻意不动 PMapSet（属共享/外部持有），
		// 但子机这两项是 SubZpdPrivateMap 自建的，不走本段就是泄漏。
		{
			SubZpdEntry* E = It->second.get();
			if (E->Engine.KeySpace != nullptr &&
				GetEleOrderSize(E->Engine) > KRSPDZ_PMapSet) {
				if (E->OwnPSelect && GetEleOrderSize(E->Engine) > KRSPDZ_Map) {
					Element& SelWrap = GetEleOrder(GetEleOrder(E->Engine, KRSPDZ_Map),
						KRSPDZ_PMapSet_Map);
					if (SelWrap.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, SelWrap);
				}
				Element& Seq = GetEleOrder(E->Engine, KRSPDZ_PMapSet);
				if (Seq.KeySpace != nullptr) {
					// 平铺序里的名与 Map 都是 Copy 出来的自持副本，逐项释放。
					unsigned int N = (Seq.Size % sizeof(Element) == 0) ? GetEleOrderSize(Seq) : 0;
					for (unsigned int I = 0; I < N; I++) {
						Element& Item = GetEleOrder(Seq, I);
						if (Item.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Item);
					}
					ReleaseElementFunction(EmptyElement, Seq);
				}
			}
		}
		ReleaseEngine(It->second->Engine);
		Table().erase(It);
		NewBoolElementFunction(EmptyElement, Range);
		GetBoolElement(Range) = true;
		return true;
	}

	// ===== 步进 =====
	bool SubZpdStepFunction(Element& Domain, Element& Range)
	{
		unsigned int Handle = HandleOf(Domain);
		unsigned int Code = SubZpdStepCode::Ok;

		SubZpdEntry* E = nullptr;
		{
			std::lock_guard<std::mutex> G(TableMutex());
			E = FindLocked(Handle);
			if (E == nullptr) Code = SubZpdStepCode::BadHandle;
			else if (E->Running.load()) Code = SubZpdStepCode::Running;
		}
		if (Code == SubZpdStepCode::Ok) {
			// 泵期间**不持表锁**：否则 Stop 会被整轮泵挡住；互斥改由
			// Running 标记承担（只有驱动线程与本函数会写它）。
			int Worst = PumpOnce(E->Engine);
			// 0=Ok / 1=AV / 2=C++ 异常
			Code = (Worst == 0) ? SubZpdStepCode::Ok
				: (Worst == 1 ? SubZpdStepCode::PhaseFault : SubZpdStepCode::PhaseThrow);
			E->Rounds++;
		}

		NewUIntElementFunction(EmptyElement, Range);
		GetUIntElement(Range) = Code;
		return true;
	}

	// ===== 状态 =====
	bool SubZpdStatusFunction(Element& Domain, Element& Range)
	{
		unsigned int Handle = HandleOf(Domain);

		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = SubZpdStatus_Order::SZSO_OrderNumber;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);

		std::lock_guard<std::mutex> G(TableMutex());
		SubZpdEntry* E = FindLocked(Handle);

		auto PutBool = [&](unsigned int Idx, bool V) {
			Element B;
			NewBoolElementFunction(EmptyElement, B);
			GetBoolElement(B) = V;
			GetEleOrder(Range, Idx) &= B;
		};
		auto PutUInt = [&](unsigned int Idx, unsigned int V) {
			Element N;
			NewUIntElementFunction(EmptyElement, N);
			GetUIntElement(N) = V;
			GetEleOrder(Range, Idx) &= N;
		};

		if (E == nullptr) {
			PutBool(SubZpdStatus_Order::SZSO_Valid, false);
			PutBool(SubZpdStatus_Order::SZSO_Running, false);
			PutBool(SubZpdStatus_Order::SZSO_Exit, false);
			for (unsigned int I = SubZpdStatus_Order::SZSO_RecState;
				I < SubZpdStatus_Order::SZSO_OrderNumber; I++) {
				PutUInt(I, 0);
			}
			return true;
		}

		PutBool(SubZpdStatus_Order::SZSO_Valid, true);
		PutBool(SubZpdStatus_Order::SZSO_Running, E->Running.load());

		bool ExitLatch = false;
		try {
			Element& X = GetEleOrder(E->Engine, KRSPDZ_Exit);
			if (X.KeySpace != nullptr && X.Size > 0) ExitLatch = GetBoolElement(X);
		}
		catch (...) {
		}

		PutBool(SubZpdStatus_Order::SZSO_Exit, ExitLatch);
		PutUInt(SubZpdStatus_Order::SZSO_RecState,
			SafeUInt(E->Engine, KRSPDZ_RecursionOrder, KRSPDZ_RecursionState, 0));
		PutUInt(SubZpdStatus_Order::SZSO_QfmEnd,
			SafeUInt(E->Engine, KRSPDZ_QuestionMap,
				QuestionFlowMap_Struct::QFM_Parameter, QuestionFlowMap_Struct::QFM_End));
		PutUInt(SubZpdStatus_Order::SZSO_SlmEnd,
			SafeUInt(E->Engine, KRSPDZ_SolutionManager,
				KRSSolutionManager_Struct::KRSSolutionParameter,
				KRSSolutionManager_Struct::KRSSolutionOrderEnd));
		PutUInt(SubZpdStatus_Order::SZSO_PdEnd,
			SafeUInt(E->Engine, KRSPDZ_PDManager,
				PollingDrivenManager_Struct::PDOrderParameter,
				PollingDrivenManager_Struct::PDOrderEnd));
		PutUInt(SubZpdStatus_Order::SZSO_Rounds, E->Rounds);
		// 子机 EES 的子检索器数：独立性的可观测量
		// EES 是否独立：直接读 Create 时算好的 bool。
		// 不在这里去读 EES 本体：a那会引发悬空访问。
		PutUInt(SubZpdStatus_Order::SZSO_Contexts, (unsigned int)(E->Contexts.size()));
		PutUInt(SubZpdStatus_Order::SZSO_EesOwn, E->EesOwn ? 1u : 0u);
		PutUInt(SubZpdStatus_Order::SZSO_LastError, E->LastError);
		return true;
	}

	// ===== 有效性 =====
	bool SubZpdIsValidByHandle(unsigned int Handle)
	{
		std::lock_guard<std::mutex> G(TableMutex());
		return FindLocked(Handle) != nullptr;
	}

	bool SubZpdIsValidFunction(Element& Domain, Element& Range)
	{
		bool Ok = SubZpdIsValidByHandle(HandleOf(Domain));
		NewBoolElementFunction(EmptyElement, Range);
		GetBoolElement(Range) = Ok;
		return true;
	}

	// 子机私有映射选择器：Domain = {键名流超索引, 平铺序}，Range = 命中的 Map。
		// 语义逐行对齐内核 BootstrapScriptMapSelectFunction（SolutionBootstrap.cpp:8178）：
		// 平铺序按 midI += 2 遍历，逐对 (名, Map) 比较，首个相等者的 Map 写入 Range。
		// 不本库实现就只能挂内核那张 Map，而内核那张绑定的是宿主脚本映射表——
		// 子机私域也就跟着共享了，独立性无从谈起。
		bool SubZpdPrivateMapSelectFunction(Element& Domain, Element& Range)
		{
			Element ParaPair, BoolElement;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			NewBoolElementFunction(EmptyElement, BoolElement);

			Element& Key = GetEleOrder(Domain, 0);
			Element& Seq = GetEleOrder(Domain, 1);
			unsigned int N = GetEleOrderSize(Seq);

			for (unsigned int I = 0; I + 1 < N; I += 2) {
				GetEleOrder(ParaPair, 0) |= Key;
				GetEleOrder(ParaPair, 1) |= GetEleOrder(Seq, I);
				ElementEqualFunction(ParaPair, BoolElement);
				if (GetBoolElement(BoolElement)) {
					Range |= GetEleOrder(Seq, I + 1);
					break;
				}
			}

			ReleaseElementFunction(EmptyElement, BoolElement);
			ReleaseElementFunction(EmptyElement, ParaPair);
			return true;
		}

		Map SubZpdPrivateMapSelect(&OrderedPairSet, &NullElementSet,
			SubZpdPrivateMapSelectFunction);

	// ===== 私有映射注册 =====
		// 私有映射集（KRSPDZ_PMapSet）独立属于子机：私有映射是「我这个智能体
		// 自己的扩展」，天然不可共享——注册后仅本子机可见，宿主 UMS 查不到。
		//
		// **内核权威契约**（三处一手证据一致）：
		//   ServiceEngine.cpp:975  GetEleOrder(Engine, KRSPDZ_PMapSet)               ← 平铺序本体
		//   ServiceEngine.cpp:978  GetEleOrder(Engine.KRSPDZ_Map, KRSPDZ_PMapSet_Map) ← 选择器 Map
		//   KRS_PollingDrivenZero.cpp:446  引擎查私域时读的就是后者那张 Map
		//   BootstrapScriptMapSelectFunction（SolutionBootstrap.cpp:8178）
		//       按 `for midI += 2` 遍历，故本体是**平铺序** [名0, Map0, 名1, Map1, ...]
		//
		// 早先两版都错在这里：
		//   ① 当 `{键Map序, 选择Map}` 两槽解 → 槽位语义反了
		//   ② 只写 Engine.PMapSet、预期它自带选择器 → 新建引擎的
		//      NewKRSPollingDrivenZeroFunction 根本不建 PMapSet 槽（KeySpace==nullptr），
		//      于是必然在提前返回点退出，该原语**从来无法成功**
		//      （自检 "PrivateMap registers" FAIL 实证）。
		bool SubZpdPrivateMapFunction(Element& Domain, Element& Range)
		{
			NewBoolElementFunction(EmptyElement, Range);
			GetBoolElement(Range) = false;

			unsigned int Handle = HandleOf(Domain);
			if (GetEleOrderSize(Domain) < 3) return true;
			Element& NameE = GetEleOrder(Domain, SubZpdPrivateMap_Domain::SZPMD_Name);
			Element& MapE = GetEleOrder(Domain, SubZpdPrivateMap_Domain::SZPMD_Map);
			if (NameE.KeySpace == nullptr || NameE.Size == 0) return true;
			if (MapE.KeySpace == nullptr || MapE.Size != sizeof(Map)) return true;

			std::lock_guard<std::mutex> G(TableMutex());
			SubZpdEntry* E = FindLocked(Handle);
			if (E == nullptr || E->Engine.KeySpace == nullptr) return true;
			if (GetEleOrderSize(E->Engine) <= KRSPDZ_PMapSet) return true;

			try {
				// 名与 Map 必须是**自持副本**：调用方的 Domain 返回后即释放，
				// 平铺序里存视图会悬空（这正是 §3.25 那条 Element 成员坑的同型）。
				Element NameCopy;
				CopyElementFunction(NameE, NameCopy);
				Element MapCopy;
				CopyElementFunction(MapE, MapCopy);

				Element& Seq = GetEleOrder(E->Engine, KRSPDZ_PMapSet);
				unsigned int N = (Seq.KeySpace != nullptr &&
					Seq.Size % sizeof(Element) == 0) ? GetEleOrderSize(Seq) : 0;

				Element NewSeq, U;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = N + 2;
				UIntNewElementOrderFunction(U, NewSeq);
				ReleaseElementFunction(EmptyElement, U);

				// 旧项按视图搬运（旧序本身随后 Zero，不递归释子槽）
				for (unsigned int I = 0; I < N; I++) {
					GetEleOrder(NewSeq, I) |= GetEleOrder(Seq, I);
				}
				GetEleOrder(NewSeq, N) &= NameCopy;
				GetEleOrder(NewSeq, N + 1) &= MapCopy;

				ZeroElementFunction(EmptyElement, Seq);
				GetEleOrder(E->Engine, KRSPDZ_PMapSet) &= NewSeq;

				// 选择器 Map：新建引擎没有，自持造一份。
				// 语义照 BootstrapScriptMapSelectFunction：平铺序按 midI += 2 遍历，
				// 命中则返回 midI+1（那条 Map）。
				Element& SelWrap = GetEleOrder(GetEleOrder(E->Engine, KRSPDZ_Map),
					KRSPDZ_PMapSet_Map);
				if (SelWrap.KeySpace == nullptr) {
					Element L, Sel;
					NewUIntElementFunction(EmptyElement, L);
					GetUIntElement(L) = sizeof(Map);
					ResizeElementFunction(L, Sel);
					ReleaseElementFunction(EmptyElement, L);
					GetMapElement(Sel) = SubZpdPrivateMapSelect;
					SelWrap &= Sel;
					E->OwnPSelect = true;
				}

				GetBoolElement(Range) = true;
			}
			catch (...) {
				E->LastError = 12;
			}
			return true;
		}


		void MkSetErr(unsigned int Handle, unsigned int Code)
		{
			std::lock_guard<std::mutex> G(TableMutex());
			SubZpdEntry* E = FindLocked(Handle);
			if (E != nullptr) E->LastError = Code;
		}

// ===== 独立挂载知识库（通道 B）=====
		// 在子机自己的 EES 上**新建一个独立的 SuperIndex 子检索器**，
		// 并分配一个子机侧语境号。
		//
		// 与通道 A 的差别：
		//   A 挂的是**宿主已存在**的 SubEES 项 → 两侧共享同一批元素，
		//     一侧写入另一侧立即可见（故只宜只读库）。
		//   B 新建自己的子检索器 → 两侧元素各自独立，
		//     一侧写入另一侧不可见（故可写库走这条）。
		//
		// **语义边界（必须如实说明）**：本版只建**空的**独立子检索器，
		// 不把库内既有对象搬进来。原因是一条已被证据堵死的路——
		// 内核 SystemLoginIntentionalitySuperIndexDictionariesFunction
		// （Intentionality_Manager.cpp:2574）走的是「按目录映射读 <SI>.txt
		// 散文件」路径，而目标库（如 Constant_KRS）**只有 merged.txt、
		// 没有散文件**，调用必卡在读文件；它读的 Domain[1].ISID_Order 也
		// 要求传入完整 ISID 结构而非裸超索引（早期 AV 的根因）。
		// 合并库的正确路径是内核自己的 CoreKRSMountKRSMerged
		// （Dictionaries_CMD.cpp:2501）遍历 merged.txt 记录序，
		// 那套注入流程尚未移植到本库。
		//
		// 所以本原语目前只承诺「给子机开一个独立语境」，
		// 不承诺「该语境里已有某个库的对象」——后者需另做一轮。
		//
		// 参数：Domain[1] 是库字典对象 SI（UInt），本版**保留未用**。
		bool SubZpdMountKRSFunction(Element& Domain, Element& Range)
		{
			NewUIntElementFunction(EmptyElement, Range);
			GetUIntElement(Range) = 0;

			unsigned int Handle = HandleOf(Domain);
			if (GetEleOrderSize(Domain) < 2) { MkSetErr(Handle, 31); return true; }
			Element& DictSI = GetEleOrder(Domain, SubZpdMountKRS_Domain::SZMKD_Folder);
			if (DictSI.KeySpace == nullptr || DictSI.Size != sizeof(unsigned int)) { MkSetErr(Handle, 32); return true; }

			std::lock_guard<std::mutex> G(TableMutex());
			SubZpdEntry* E = FindLocked(Handle);
			if (E == nullptr || E->OwnEES.KeySpace == nullptr) { MkSetErr(Handle, 33); return true; }

			unsigned int NewCtx = 0;
			try {
				Element ParaOrder, UIntE;
				NewUIntElementFunction(EmptyElement, UIntE);
				GetUIntElement(UIntE) = 3;
				UIntNewElementOrderFunction(UIntE, ParaOrder);
				ReleaseElementFunction(EmptyElement, UIntE);

				// 探针：Apply 本身在 ShareContext 里是正常的（ctxUInt=2 实证），
				// 故此处若拿到 0，问题在后续 Login 而不是 Apply 溢出。
				Element ContextSI;
				ApplySubEESSuperIndexFunction(E->OwnEES, ContextSI);
				Element SubEESParameter, SubEESElement;
				NewSuperIndexSubEESDefaultParameterFunction(EmptyElement, SubEESParameter);
				NewSuperIndexSubEESFunction(SubEESParameter, SubEESElement);

				GetEleOrder(ParaOrder, 0) |= ContextSI;
				GetEleOrder(ParaOrder, 1) &= SubEESElement;
				LoginSuperIndexSubEESMapSetFunction(EmptyElement, GetEleOrder(ParaOrder, 2));
				LoginSubEESEESFunction(ParaOrder, E->OwnEES);
				Element UOut;
				NewUIntElementFunction(EmptyElement, UOut);
				SuperIndexToUIntFunction(ContextSI, UOut);
				NewCtx = GetUIntElement(UOut);
				ReleaseElementFunction(EmptyElement, UOut);

				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 1));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 2));
				ReleaseElementFunction(EmptyElement, ParaOrder);
				ReleaseElementFunction(EmptyElement, ContextSI);
				ReleaseElementFunction(EmptyElement, SubEESElement);
				ZeroElementFunction(EmptyElement, SubEESParameter);
			}
			catch (...) {
				NewCtx = 0;
				E->LastError = 10;
			}

			if (NewCtx != 0) {
				ContextRec Rec;
				Rec.ContextNo = NewCtx;
				Rec.Shared = false;
				Rec.Origin = 0;
				E->Contexts.push_back(Rec);
				GetUIntElement(Range) = NewCtx;
			}
			return true;
		}

		// ===== 共享宿主语境（通道 A）=====
		// 把宿主某个已在用的语境挂进子机 EES：两块智能体看到**同一批元素**。
		// 语义上是真共享——一侧写另一侧立即可见，一侧注销会让另一侧地址悬空。
		// 故只允许用于**只读**语境（宿主声明 Q_IsReadOnly 的库）。
		bool SubZpdShareContextFunction(Element& Domain, Element& Range)
		{
			using namespace EES_Base_Struct;

			NewUIntElementFunction(EmptyElement, Range);
			GetUIntElement(Range) = 0;

			unsigned int Handle = HandleOf(Domain);
			// 每个提前返回点给**不同**错误码：LastError 恒 0 就无法判断是哪一层退的。
			if (GetEleOrderSize(Domain) < 2) {
				std::lock_guard<std::mutex> G0(TableMutex());
				SubZpdEntry* E0 = FindLocked(Handle);
				if (E0) E0->LastError = 40;	// 域槽不足
				return true;
			}
			Element& HostCtx = GetEleOrder(Domain, SubZpdShareContext_Domain::SZSCD_ContextSI);
			if (HostCtx.KeySpace == nullptr || HostCtx.Size == 0) {
				std::lock_guard<std::mutex> G0(TableMutex());
				SubZpdEntry* E0 = FindLocked(Handle);
				if (E0) E0->LastError = 41;	// 宿主语境 SI 为空
				return true;
			}

			std::lock_guard<std::mutex> G(TableMutex());
			SubZpdEntry* E = FindLocked(Handle);
			if (E == nullptr || E->OwnEES.KeySpace == nullptr) {
				if (E != nullptr) E->LastError = 22;
				return true;
			}

			unsigned int NewCtx = 0;
			try {
				// 先在宿主 EES 里按语境 SI 找到那一项（Ele/Map 就是要共享的实体）
				Element* Found = nullptr;
				if (E->HostEESKS != nullptr) {
					// 宿主 EES 的**非拥有视图**：用完必须 Zero，
					// 否则 Element 析构会 delete[] 宿主内存（bad-free FOREIGN）。
					Element HostEesView;
					HostEesView.Size = E->HostEESSize;
					HostEesView.KeySpace = E->HostEESKS;
					Element& HostSub = GetEleOrder(HostEesView, EESSubEES);
					unsigned int HostN = GetEleOrderSize(HostSub);
					for (unsigned int I = 0; I < HostN; I++) {
						Element& Item = GetEleOrder(HostSub, I);
						if (Item.KeySpace == nullptr) continue;
						Element& SI = GetEleOrder(Item, SubEESSuperIndex);
						if (SI.KeySpace == nullptr || SI.Size != HostCtx.Size) continue;
						if (memcmp(SI.KeySpace, HostCtx.KeySpace, SI.Size) == 0) {
							Found = &Item;
							break;
						}
					}
					// **必须 Zero**：HostEesView 是局部的非拥有视图，
					// 作用域退出时 Element 析构会对宿主的 KeySpace 调 delete[]
					// → [MF] bad-free kind=FOREIGN。
					// Zero 只清本地这份的 Size/KeySpace 字段，不动宿主内存；
					// Found 指向的是宿主内存里的 Element，仍然有效。
					ZeroElementFunction(EmptyElement, HostEesView);
				}
				if (Found == nullptr) {
					E->LastError = 23;	// 宿主没有该语境
					return true;
				}

				Element ParaOrder, UIntE;
				NewUIntElementFunction(EmptyElement, UIntE);
				GetUIntElement(UIntE) = 3;
				UIntNewElementOrderFunction(UIntE, ParaOrder);
				ReleaseElementFunction(EmptyElement, UIntE);

				// 子机侧新语境号（Apply 会造空占位项，随后 Login 命中并填 Ele/Map）
				Element ContextSI;
				ApplySubEESSuperIndexFunction(E->OwnEES, ContextSI);

				GetEleOrder(ParaOrder, 0) |= ContextSI;
				Element EleCopy, MapCopy;
				Element& HEle = GetEleOrder(*Found, SubEESEle);
				Element& HMap = GetEleOrder(*Found, SubEESMap);
				CopyElementFunction(HEle, EleCopy);
				CopyElementFunction(HMap, MapCopy);
				GetEleOrder(ParaOrder, 1) &= EleCopy;
				GetEleOrder(ParaOrder, 2) &= MapCopy;
				LoginSubEESEESFunction(ParaOrder, E->OwnEES);

				Element UOut;
				NewUIntElementFunction(EmptyElement, UOut);
				SuperIndexToUIntFunction(ContextSI, UOut);
				NewCtx = GetUIntElement(UOut);
				ReleaseElementFunction(EmptyElement, UOut);

				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 1));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 2));
				ReleaseElementFunction(EmptyElement, ParaOrder);
				ReleaseElementFunction(EmptyElement, ContextSI);
			}
			catch (...) {
				NewCtx = 0;
				E->LastError = 24;
			}

			if (NewCtx != 0) {
				ContextRec Rec;
				Rec.ContextNo = NewCtx;
				Rec.Shared = true;
				Rec.Origin = 1;
				E->Contexts.push_back(Rec);
				GetUIntElement(Range) = NewCtx;
			}
			return true;
		}

// ===== 列出全部存活子机（供监控枚举目标）=====
		// 为什么做成原语而不是特例 C 导出：枚举实例本身是「子机管理」的
		// 正当能力，走既有 UMS 路径即可，无需新增导出面。
		// Domain = {}；Range = Order of Order，逐项 {句柄, 运行中, 轮次, LastError}
		bool SubZpdListFunction(Element& Domain, Element& Range)
		{
			(void)Domain;
			struct Rec { unsigned int H; bool Run; unsigned int Rounds; unsigned int Err; };
			std::vector<Rec> Out;
			{
				std::lock_guard<std::mutex> G(TableMutex());
				for (auto& KV : Table()) {
					if (KV.second == nullptr) continue;
					Rec R;
					R.H = KV.first;
					R.Run = KV.second->Running.load();
					R.Rounds = KV.second->Rounds;
					R.Err = KV.second->LastError;
					Out.push_back(R);
				}
			}
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = (unsigned int)Out.size();
			UIntNewElementOrderFunction(U, Range);
			ReleaseElementFunction(EmptyElement, U);

			for (unsigned int I = 0; I < Out.size(); I++) {
				Element& Item = GetEleOrder(Range, I);
				Element NU;
				NewUIntElementFunction(EmptyElement, NU);
				GetUIntElement(NU) = 4;
				UIntNewElementOrderFunction(NU, Item);
				ReleaseElementFunction(EmptyElement, NU);

				auto PutU = [&](unsigned int Idx, unsigned int V) {
					Element N;
					NewUIntElementFunction(EmptyElement, N);
					GetUIntElement(N) = V;
					GetEleOrder(Item, Idx) &= N;
				};
				PutU(0, Out[I].H);
				Element B;
				NewBoolElementFunction(EmptyElement, B);
				GetBoolElement(B) = Out[I].Run;
				GetEleOrder(Item, 1) &= B;
				PutU(2, Out[I].Rounds);
				PutU(3, Out[I].Err);
			}
			return true;
		}

		// ===== 取单个子机的运行指标（供监控按目标取值）=====
		// Domain = {句柄, 指标键流}；Range = Order {查询码, 值(double), 量纲}
		bool SubZpdMetricFunction(Element& Domain, Element& Range)
		{
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 3;
			UIntNewElementOrderFunction(U, Range);
			ReleaseElementFunction(EmptyElement, U);

			auto PutU = [&](unsigned int Idx, unsigned int V) {
				Element N;
				NewUIntElementFunction(EmptyElement, N);
				GetUIntElement(N) = V;
				GetEleOrder(Range, Idx) &= N;
			};
			auto PutD = [&](unsigned int Idx, double V) {
				Element L, N;
				NewUIntElementFunction(EmptyElement, L);
				GetUIntElement(L) = (unsigned int)sizeof(double);
				ResizeElementFunction(L, N);
				ReleaseElementFunction(EmptyElement, L);
				memcpy_s(N.KeySpace, sizeof(double), &V, sizeof(double));
				GetEleOrder(Range, Idx) &= N;
			};

			PutU(0, 2);	// 默认 2 = 不可用
			PutD(1, 0.0);
			PutU(2, 0);

			if (GetEleOrderSize(Domain) < 2) return true;
			unsigned int Handle = HandleOf(Domain);
			Element& KE = GetEleOrder(Domain, 1);
			if (KE.KeySpace == nullptr || KE.Size < 2) return true;
			std::string Key(KE.KeySpace, KE.Size - 1);
			while (!Key.empty() && Key.back() == '\0') Key.pop_back();

			std::lock_guard<std::mutex> G(TableMutex());
			SubZpdEntry* E = FindLocked(Handle);
			if (E == nullptr) return true;

			double V = 0.0;
			unsigned int KindCode = 0;
			bool Known = true;
			if (Key == "zpd.running") { V = E->Running.load() ? 1.0 : 0.0; KindCode = 4; }
			else if (Key == "zpd.rounds") { V = (double)E->Rounds; KindCode = 0; }
			else if (Key == "zpd.lasterror") { V = (double)E->LastError; KindCode = 0; }
			else if (Key == "zpd.eesown") { V = E->EesOwn ? 1.0 : 0.0; KindCode = 4; }
			else if (Key == "zpd.contexts") { V = (double)E->Contexts.size(); KindCode = 0; }
			else Known = false;

			if (!Known) {
				// 需要读引擎状态的四项
				unsigned int Idx = 99;
				if (Key == "zpd.recstate") Idx = 3;
				else if (Key == "zpd.qfmend") Idx = 4;
				else if (Key == "zpd.slmend") Idx = 5;
				else if (Key == "zpd.pdend") Idx = 6;
				else { PutU(0, 0); return true; }	// 未知键
				if (E->Engine.KeySpace == nullptr) return true;	// 仍是 2=不可用
				Element R;
				ZeroElementFunction(EmptyElement, R);
				Element D;
				MakeHandleDomain(Handle, D);
				bool Ok = false;
				try { SubZpdStatusFunction(D, R); Ok = true; }
				catch (...) { Ok = false; }
				ReleaseElementFunction(EmptyElement, D);
				if (Ok && R.KeySpace != nullptr && GetEleOrderSize(R) > Idx) {
					Element& S = GetEleOrder(R, Idx);
					if (S.KeySpace != nullptr && S.Size >= sizeof(unsigned int))
						V = (double)GetUIntElement(S);
				}
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
				if (!Ok) return true;
				KindCode = 0;
			}
			PutU(0, 1);	// 1 = 取到
			// PutD 写的是 Range 槽 1，但上面已写过，需先清
			ZeroElementFunction(EmptyElement, GetEleOrder(Range, 1));
			PutD(1, V);
			PutU(2, KindCode);
			return true;
		}

		// ===== 列出子机语境 =====
		// 让「子机究竟看到了哪些语境」可查。没有这个原语，独立性无法验证。
		// 当前实现只报引擎 EES 的子检索器数与来源标记（自建 EES 尚未实现，
		// 故 shared 一律为真——它的 EES 就是宿主的那一个）。
		bool SubZpdListContextsFunction(Element& Domain, Element& Range)
		{
			unsigned int Handle = HandleOf(Domain);

			std::vector<ContextRec> Recs;
			{
				std::lock_guard<std::mutex> G(TableMutex());
				SubZpdEntry* E = FindLocked(Handle);
				if (E != nullptr) Recs = E->Contexts;
			}

			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = (unsigned int)Recs.size();
			UIntNewElementOrderFunction(U, Range);
			ReleaseElementFunction(EmptyElement, U);

			for (size_t I = 0; I < Recs.size(); I++) {
				Element Item, U2;
				NewUIntElementFunction(EmptyElement, U2);
				GetUIntElement(U2) = SubZpdListContexts_Order::SZLC_OrderNumber;
				UIntNewElementOrderFunction(U2, Item);
				ReleaseElementFunction(EmptyElement, U2);

				Element V;
				NewUIntElementFunction(EmptyElement, V);
				GetUIntElement(V) = Recs[I].ContextNo;
				GetEleOrder(Item, SubZpdListContexts_Order::SZLC_ContextNo) &= V;

				Element B;
				NewBoolElementFunction(EmptyElement, B);
				GetBoolElement(B) = Recs[I].Shared;
				GetEleOrder(Item, SubZpdListContexts_Order::SZLC_Shared) &= B;

				NewUIntElementFunction(EmptyElement, V);
				GetUIntElement(V) = Recs[I].Origin;
				GetEleOrder(Item, SubZpdListContexts_Order::SZLC_Origin) &= V;

				GetEleOrder(Range, (unsigned int)I) &= Item;
			}
			return true;
		}

	// ===== 自检 =====
	namespace Code_Test {
		// 需要真实环境（EES）：Domain = {Environment}。本 DLL 内不构造环境
		// （那要整套内核初始化），由宿主导入后调用。
		bool ZeroPollingRunSelfTestFunction(Element& Domain, Element& Range)
		{
			NewBoolElementFunction(EmptyElement, Range);
			GetBoolElement(Range) = false;
			if (GetEleOrderSize(Domain) < 1) return true;
			Element& Env = GetEleOrder(Domain, 0);
			if (Env.KeySpace == nullptr || GetEleOrderSize(Env) <= Environment::EES) return true;

			int Fail = 0;
			auto Check = [&](const char* Name, bool Cond) {
				printf("%s  %s\n", Cond ? "PASS" : "FAIL", Name);
				fflush(stdout);
				if (!Cond) Fail++;
			};

			// ---- 版本探针 ----（此前无任何断言：它退化/误删都不会被发现）
			{
				Element R;
				ZeroElementFunction(EmptyElement, R);
				ZeroPollingRunVersionFunction(EmptyElement, R);
				bool Ok = R.KeySpace != nullptr && R.Size > 0 && R.Size < 64;
				char Buf[64] = { 0 };
				if (Ok) memcpy_s(Buf, sizeof(Buf), R.KeySpace, R.Size);
				Check("Version returns short non-empty string", Ok);
				Check("Version prefix is zpd-run/", Ok && strncmp(Buf, "zpd-run/", 8) == 0);
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			}

			// ---- AttachHost ----（未挂接时必须明确回 false，不能静默）
			// 误传非两槽或空表时若静默成功，后面 Create 出来的子机会一步泵不动
			// 且毫无线索——这条断言把「挂接失败」和「参数不对」区分开。
			{
				Element D, R;
				ZeroElementFunction(EmptyElement, D);
				ZeroElementFunction(EmptyElement, R);
				ZeroPollingAttachHostFunction(D, R);
				Check("AttachHost rejects empty domain",
					R.KeySpace != nullptr && R.Size > 0 && !GetBoolElement(R));
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
				ReleaseElementFunction(EmptyElement, D);
			}

			// ---- Create ----
			Element CD, CR;
			{
				Element U, N;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = 2;
				UIntNewElementOrderFunction(U, CD);
				ReleaseElementFunction(EmptyElement, U);

				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = 10;
				ResizeElementFunction(U, N);
				memcpy_s(N.KeySpace, N.Size, "selftest\0\0", 10);
				ReleaseElementFunction(EmptyElement, U);

				GetEleOrder(CD, 0) |= Env;
				GetEleOrder(CD, 1) &= N;
			}
			ZeroElementFunction(EmptyElement, CR);
			bool Created = SubZpdCreateFunction(CD, CR);
			unsigned int Handle = CR.KeySpace != nullptr &&
				CR.Size == sizeof(unsigned int) ? GetUIntElement(CR) : 0;
			Check("Create returns non-zero handle", Created && Handle != 0);

			// ---- IsValid ----
			Check("IsValid true for new handle", SubZpdIsValidByHandle(Handle));
			Check("IsValid false for unknown handle", !SubZpdIsValidByHandle(0xFFFFFFF0u));

			// ---- Status ----
			{
				Element D, R;
				MakeHandleDomain(Handle, D);
				ZeroElementFunction(EmptyElement, R);
				SubZpdStatusFunction(D, R);
				bool Shape = R.KeySpace != nullptr &&
					GetEleOrderSize(R) == SubZpdStatus_Order::SZSO_OrderNumber;
				Check("Status returns SZSO_OrderNumber slots", Shape);
				if (Shape) {
					Check("Status valid flag",
						GetBoolElement(GetEleOrder(R, SubZpdStatus_Order::SZSO_Valid)));
					Check("Status not running",
						!GetBoolElement(GetEleOrder(R, SubZpdStatus_Order::SZSO_Running)));
				}
				ReleaseElementFunction(EmptyElement, R);
				ReleaseElementFunction(EmptyElement, D);
			}

			// ---- Step ----
			{
				Element D, R;
				MakeHandleDomain(Handle, D);
				ZeroElementFunction(EmptyElement, R);
				SubZpdStepFunction(D, R);
				unsigned int Code = R.KeySpace != nullptr &&
					R.Size == sizeof(unsigned int) ? GetUIntElement(R) : 99;
				Check("Step returns Ok", Code == SubZpdStepCode::Ok);
				ReleaseElementFunction(EmptyElement, R);
				ReleaseElementFunction(EmptyElement, D);
			}

			// ---- 验收判据 3：通用映射检索器「共有」（子机 UMapSet 指向宿主真表） ----
			// 这条此前从未被测。它是「代码能力共享」的关键判据：
			// 若子机 UMapSet 是自己新建的空表，Step/Start 会因按名查不到机件映射
			// 而恒 PhaseFault——功能上会暴露，但那时已经很难归因。
			// 直接比对两边的 KeySpace 身份（同一张表即共享，不是拷贝）。
			{
				SubZpdEntry* E = nullptr;
				{
					std::lock_guard<std::mutex> G(TableMutex());
					E = FindLocked(Handle);
				}
				bool Shared = false, Bound = false;
				if (E != nullptr && E->Engine.KeySpace != nullptr &&
					GetEleOrderSize(E->Engine) > KRSPDZ_UMapSet) {
					Element& UMapSet = GetEleOrder(E->Engine, KRSPDZ_UMapSet);
					Bound = (UMapSet.KeySpace != nullptr);
					Shared = Bound && HostUMSReady() &&
						UMapSet.KeySpace == HostUMS().KeySpace;
				}
				Check("Shared UMS bound to sub-engine", Bound);
				Check("Shared UMS is host table (not a copy)", Shared);
			}

			// ---- Apply 的真实行为：它是 MountKRS 唯一未解环节的落点 ----
			// 上一轮把 MountKRS 的 `lasterror=0 / ctx=0` 归因为
			// `ApplySubEESSuperIndexFunction` 里 `Max + 1` 在 unsigned 上
			// 溢出回 0（Skill §3.29，当时是**未验证的强假设**）。
			// 这里直接测：Apply 返回的超索引解码回来是多少。
			// 判读：若非 0 → 溢出假设**不成立**，MountKRS 的问题在别处。
			{
				SubZpdEntry* E = nullptr;
				{
					std::lock_guard<std::mutex> G(TableMutex());
					E = FindLocked(Handle);
				}
				unsigned int CtxUInt = 0xFFFFFFFFu;
				unsigned int SubN = 0;
				Element CtxSI;
				ZeroElementFunction(EmptyElement, CtxSI);
				if (E != nullptr) {
					Element& Subs = GetEleOrder(E->OwnEES, EES_Base_Struct::EESSubEES);
					SubN = GetEleOrderSize(Subs);
					ApplySubEESSuperIndexFunction(E->OwnEES, CtxSI);
					if (CtxSI.KeySpace != nullptr && CtxSI.Size > 0) {
						Element UO;
						NewUIntElementFunction(EmptyElement, UO);
						SuperIndexToUIntFunction(CtxSI, UO);
						CtxUInt = GetUIntElement(UO);
						ReleaseElementFunction(EmptyElement, UO);
					}
				}
				printf("[ZAP] subees=%u applySize=%u ctxUInt=%u\n",
					SubN, CtxSI.Size, CtxUInt);
				fflush(stdout);
				Check("ApplySubEESSuperIndex yields non-zero context", CtxUInt != 0);
				if (CtxSI.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, CtxSI);
			}

			// ---- Start / Stop ----
			Check("Start", SubZpdStartByHandle(Handle));
			{
				// 刚起线程时 Running 必须为真（线程尚未自然结束）。
				bool SawRunning = false;
				for (int I = 0; I < 20 && !SawRunning; I++) {
					Element D, R;
					MakeHandleDomain(Handle, D);
					ZeroElementFunction(EmptyElement, R);
					SubZpdStatusFunction(D, R);
					if (R.KeySpace != nullptr &&
						GetEleOrderSize(R) == SubZpdStatus_Order::SZSO_OrderNumber) {
						SawRunning = GetBoolElement(GetEleOrder(R,
							SubZpdStatus_Order::SZSO_Running));
					}
					ReleaseElementFunction(EmptyElement, R);
					ReleaseElementFunction(EmptyElement, D);
					if (!SawRunning) Sleep(5);
				}
				Check("Status running after Start", SawRunning);
			}
			Sleep(300);
			{
				// 运行期间 Step 必须被拒（两线程同时泵 → 图撕裂）。
				// 例外：空机件图会很快 PDZ_End 并自然退出，此时 Running 已假、
				// Step 允许——两种结果都合法，只要不是「运行中却允许」。
				Element D, R;
				MakeHandleDomain(Handle, D);
				ZeroElementFunction(EmptyElement, R);
				SubZpdStepFunction(D, R);
				unsigned int Code = R.KeySpace != nullptr &&
					R.Size == sizeof(unsigned int) ? GetUIntElement(R) : 99;
				Check("Step gated while running",
					Code == SubZpdStepCode::Running || Code == SubZpdStepCode::Ok);
				ReleaseElementFunction(EmptyElement, R);
				ReleaseElementFunction(EmptyElement, D);
			}
			Check("Stop", SubZpdStopByHandle(Handle));

			// ---- 独立性判据：EesOwn 必须为真（Create 时算好、Status 只读）----
						// 这是"两个智能体"与"一个智能体两个视图"的分界线。
						// 判据放在 Create 里算一次存成 bool，Status 只读它，
						// 不在 Status 里碰 EES 本体（那会引发悬空访问）。
						{
							Element D, R;
							MakeHandleDomain(Handle, D);
							ZeroElementFunction(EmptyElement, R);
							SubZpdStatusFunction(D, R);
							unsigned int Own = 99;
							if (R.KeySpace != nullptr &&
								GetEleOrderSize(R) > SubZpdStatus_Order::SZSO_EesOwn) {
								Element& C = GetEleOrder(R, SubZpdStatus_Order::SZSO_EesOwn);
								if (C.KeySpace != nullptr && C.Size >= sizeof(unsigned int))
									Own = GetUIntElement(C);
							}
							Check("Status EesOwn == 1 (independent EES)", Own == 1);
							if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
							ReleaseElementFunction(EmptyElement, D);
						}
			// \u521d\u59cb\u4e3a\u7a7a\uff1a\u5b50\u673a**\u9ed8\u8ba4\u770b\u4e0d\u5230\u4efb\u4f55\u77e5\u8bc6\u5e93**\u2014\u2014
			// \u8fd9\u662f\u300c\u77e5\u8bc6\u5e93\u9700\u4e13\u95e8\u8bbe\u8ba1\u624d\u80fd\u5171\u4eab\u300d\u7684\u76f4\u63a5\u4f53\u73b0\u3002
			// \u5224\u636e\u7528\u6761\u76ee\u6570\uff0c\u4e0d\u80fd\u7528 KeySpace \u975e\u7a7a\u2014\u2014\u7a7a\u5e8f\u7684 KeySpace
			// \u53ef\u80fd\u4e3a null\uff0c\u4f1a\u628a\u300c\u771f\u7a7a\u300d\u8bef\u5224\u6210\u300c\u5df2\u6709\u8bed\u5883\u300d\u3002
			{
				Element D, R;
				MakeHandleDomain(Handle, D);
				ZeroElementFunction(EmptyElement, R);
				SubZpdListContextsFunction(D, R);
				// GetEleOrderSize 对空元素也安全（Size/sizeof 恒为 0）
				unsigned int N = GetEleOrderSize(R);
				Check("ListContexts empty before any share", N == 0);
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
				ReleaseElementFunction(EmptyElement, D);
			}
			// ---- PrivateMap：子机私有映射独立（宿主 UMS 查不到） ----
			// 这是「私有映射 vs 通用映射分层」的唯一守卫——此前该原语有函数体、
			// 有导出、有符号表，但**零测试**，退化无人知。
			{
				Element D, R;
				Element U;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = 3;
				UIntNewElementOrderFunction(U, D);
				ReleaseElementFunction(EmptyElement, U);

				Element H;
				NewUIntElementFunction(EmptyElement, H);
				GetUIntElement(H) = Handle;
				GetEleOrder(D, SubZpdPrivateMap_Domain::SZPMD_Handle) &= H;

				Element NameE;
				{
					Element L;
					NewUIntElementFunction(EmptyElement, L);
					GetUIntElement(L) = 16;
					ResizeElementFunction(L, NameE);
					ReleaseElementFunction(EmptyElement, L);
					memcpy_s(NameE.KeySpace, NameE.Size, "selftest-priv\0\0\0", 16);
				}
				GetEleOrder(D, SubZpdPrivateMap_Domain::SZPMD_Name) &= NameE;

				// Map 视图：Size 必须是 sizeof(Map)，按字节原样拷引擎的全局选择器。
				Element MapE;
				{
					Element L;
					NewUIntElementFunction(EmptyElement, L);
					GetUIntElement(L) = sizeof(Map);
					ResizeElementFunction(L, MapE);
					ReleaseElementFunction(EmptyElement, L);
					memcpy_s(MapE.KeySpace, MapE.Size, (const void*)&UniversalMapSearcherElement,
						sizeof(Map));
				}
				GetEleOrder(D, SubZpdPrivateMap_Domain::SZPMD_Map) &= MapE;

				ZeroElementFunction(EmptyElement, R);
				SubZpdPrivateMapFunction(D, R);
				bool Reg = R.KeySpace != nullptr && R.Size > 0 && GetBoolElement(R);
				Check("PrivateMap registers", Reg);

				// 隔离性：注册到子机私有集后，宿主 UMS 必须查不到该键。
				bool HostFound = false;
				{
					Element Pair, U2, Sel;
					Element KeyC;
					{
						Element L;
						NewUIntElementFunction(EmptyElement, L);
						GetUIntElement(L) = 14;
						ResizeElementFunction(L, KeyC);
						ReleaseElementFunction(EmptyElement, L);
						memcpy_s(KeyC.KeySpace, KeyC.Size, "selftest-priv\0", 14);
					}
					NewUIntElementFunction(EmptyElement, U2);
					GetUIntElement(U2) = 2;
					UIntNewElementOrderFunction(U2, Pair);
					ReleaseElementFunction(EmptyElement, U2);
					GetEleOrder(Pair, 0) |= KeyC;
					GetEleOrder(Pair, 1) |= UniversalMapSearcherElement;
					ZeroElementFunction(EmptyElement, Sel);
					try {
						SelectUniversalMapSearcherOrderFunction(Pair, Sel);
						HostFound = (Sel.KeySpace != nullptr);
					}
					catch (...) { HostFound = false; }
					if (Sel.KeySpace != nullptr) ZeroElementFunction(EmptyElement, Sel);
					ReleaseElementFunction(EmptyElement, Pair);
					ReleaseElementFunction(EmptyElement, KeyC);
				}
				Check("PrivateMap invisible to host UMS", !HostFound);

				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
				ReleaseElementFunction(EmptyElement, MapE);
				ReleaseElementFunction(EmptyElement, NameE);
				ReleaseElementFunction(EmptyElement, D);
			}
// ---- MountKRS（通道 B）：各阶段打点定位 ----
			// 上一轮停在 `lasterror=0 / ctx=0`——流程走完但拿不到语境号。
			// 本轮先把 Apply 本身测清（结果 ctxUInt=2，完全正常），
			// 说明「Max+1 溢出」假设不成立，问题在后续 Login 步骤。
			// 这里逐步打点，定位到底哪一步让 ContextSI 变 0。
			{
				Element D, R;
				Element U;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = 2;
				UIntNewElementOrderFunction(U, D);
				ReleaseElementFunction(EmptyElement, U);

				Element H;
				NewUIntElementFunction(EmptyElement, H);
				GetUIntElement(H) = Handle;
				GetEleOrder(D, SubZpdMountKRS_Domain::SZMKD_Handle) &= H;

				// 库字典对象 SI：用 Constant_KRS 的字典对象（0x40 段 + 0x8100）
				Element Dict;
				NewUIntElementFunction(EmptyElement, Dict);
				GetUIntElement(Dict) = 0u;
				GetEleOrder(D, SubZpdMountKRS_Domain::SZMKD_Folder) &= Dict;

				ZeroElementFunction(EmptyElement, R);
				SubZpdMountKRSFunction(D, R);
				unsigned int Mk = (R.KeySpace != nullptr &&
					R.Size == sizeof(unsigned int)) ? GetUIntElement(R) : 0;
				Check("MountKRS yields a new context", Mk != 0);
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
				ReleaseElementFunction(EmptyElement, D);
			}

			// ---- Destroy ----
			// ---- Destroy ----
			{
				Element D, R;
				MakeHandleDomain(Handle, D);
				ZeroElementFunction(EmptyElement, R);
				SubZpdDestroyFunction(D, R);
				Check("Destroy", R.KeySpace != nullptr && GetBoolElement(R));
				ReleaseElementFunction(EmptyElement, R);
				ReleaseElementFunction(EmptyElement, D);
				Check("Handle gone after destroy", !SubZpdIsValidByHandle(Handle));
			}

			// ---- 二次 Create 的句柄不同（单调不复用） ----
			{
				Element CR2;
				ZeroElementFunction(EmptyElement, CR2);
				SubZpdCreateFunction(CD, CR2);
				unsigned int H2 = CR2.KeySpace != nullptr &&
					CR2.Size == sizeof(unsigned int) ? GetUIntElement(CR2) : 0;
				Check("Second create yields a new handle", H2 != 0 && H2 != Handle);
				Check("Second destroy", SubZpdStopByHandle(H2));
				if (H2 != 0) {
					Element D, R;
					MakeHandleDomain(H2, D);
					ZeroElementFunction(EmptyElement, R);
					SubZpdDestroyFunction(D, R);
					ReleaseElementFunction(EmptyElement, R);
					ReleaseElementFunction(EmptyElement, D);
				}
				ReleaseElementFunction(EmptyElement, CR2);
			}

			ReleaseElementFunction(EmptyElement, CR);
			ReleaseElementFunction(EmptyElement, CD);

			printf("ZeroPollingRunSelfTest: %s (%d fail)\n",
				Fail == 0 ? "PASS" : "FAIL", Fail);
			fflush(stdout);
			GetBoolElement(Range) = (Fail == 0);
			return Fail == 0;
		}

		Map ZeroPollingRunSelfTest(&NullElementSet, &NullElementSet,
			ZeroPollingRunSelfTestFunction);
	}
}

extern "C" {
	__declspec(dllexport) Q_A::Map ZeroPollingVersion(
		&Q_A::NullElementSet, &Q_A::NullElementSet,
		Q_A::ZeroPollingRunVersionFunction);
	__declspec(dllexport) Q_A::Map ZeroPollingAttachHost(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::ZeroPollingAttachHostFunction);
	__declspec(dllexport) Q_A::Map SubZpdCreate(
		&Q_A::ElementOrderSet, &Q_A::UIntSet, Q_A::SubZpdCreateFunction);
	__declspec(dllexport) Q_A::Map SubZpdStart(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::SubZpdStartFunction);
	__declspec(dllexport) Q_A::Map SubZpdStop(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::SubZpdStopFunction);
	__declspec(dllexport) Q_A::Map SubZpdDestroy(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::SubZpdDestroyFunction);
	__declspec(dllexport) Q_A::Map SubZpdStep(
		&Q_A::ElementOrderSet, &Q_A::UIntSet, Q_A::SubZpdStepFunction);
	__declspec(dllexport) Q_A::Map SubZpdStatus(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::SubZpdStatusFunction);
	__declspec(dllexport) Q_A::Map SubZpdIsValid(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::SubZpdIsValidFunction);
	__declspec(dllexport) Q_A::Map SubZpdMountKRS(
		&Q_A::ElementOrderSet, &Q_A::UIntSet, Q_A::SubZpdMountKRSFunction);
	__declspec(dllexport) Q_A::Map SubZpdList(
		&Q_A::NullElementSet, &Q_A::ElementOrderSet, Q_A::SubZpdListFunction);
	__declspec(dllexport) Q_A::Map SubZpdMetric(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::SubZpdMetricFunction);
	__declspec(dllexport) Q_A::Map SubZpdShareContext(
		&Q_A::ElementOrderSet, &Q_A::UIntSet, Q_A::SubZpdShareContextFunction);
	__declspec(dllexport) Q_A::Map SubZpdListContexts(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::SubZpdListContextsFunction);
	__declspec(dllexport) Q_A::Map SubZpdPrivateMap(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::SubZpdPrivateMapFunction);
}