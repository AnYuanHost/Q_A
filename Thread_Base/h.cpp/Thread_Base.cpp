#include"Thread_Base.h"
#include<cstdio>
#include<windows.h>
#include<DbgHelp.h>
#pragma comment(lib, "dbghelp.lib")
#ifndef EXCEPTION_EXECUTE_HANDLER
#define EXCEPTION_EXECUTE_HANDLER 1
#endif

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"Polling_Base\h.cpp\All_Polling_Base.h"

#include<future>

namespace Q_A {
	bool ThreadSetTest(Element& Ele, Set& S)
	{
		if (Ele.Size == sizeof(std::thread)) {
			return true;
		}

		return false;
	}

	Set ThreadSet(EmptyElement, ThreadSetTest);

	// 崩溃指纹：追加到进程工作目录 svc_engine_crash.log。
	// 期一止血项——与 ServiceDaemon 的引擎指纹共用同一文件。
	static void ThreadCrashLog(const char* Line)
	{
		FILE* F = nullptr; fopen_s(&F, "svc_engine_crash.log", "a");
		if (F) {
			fprintf(F, "[%llu] %s\n",
				(unsigned long long)GetTickCount64(), Line);
			fclose(F);
		}
	}

	static int SehThreadFilter(unsigned int Code, void* Info)
	{
		char LineBuf[384];
		int Pos = snprintf(LineBuf, sizeof(LineBuf),
			"[TH] node thread AV code=0x%08X", Code);
		fprintf(stderr, "%s", LineBuf);
		if (Info) {
			EXCEPTION_POINTERS* EP = (EXCEPTION_POINTERS*)Info;
			void* Addr = (void*)EP->ExceptionRecord->ExceptionAddress;
			HANDLE HP = GetCurrentProcess();
			static bool SymReady = false;
			if (!SymReady) {
				SymSetOptions(SYMOPT_DEFERRED_LOADS | SYMOPT_UNDNAME);
				SymReady = SymInitialize(HP, NULL, TRUE) != 0;
			}
			if (SymReady) {
				char Buf[sizeof(SYMBOL_INFO) + 256];
				SYMBOL_INFO* Sym = (SYMBOL_INFO*)Buf;
				Sym->SizeOfStruct = sizeof(SYMBOL_INFO);
				Sym->MaxNameLen = 255;
				DWORD64 Disp = 0;
				if (SymFromAddr(HP, (DWORD64)Addr, &Disp, Sym)) {
					Pos += snprintf(LineBuf + Pos, sizeof(LineBuf) - Pos,
						" at %s+0x%llx", Sym->Name, (unsigned long long)Disp);
					fprintf(stderr, " at %s+0x%llx", Sym->Name, (unsigned long long)Disp);
				}
				else {
					Pos += snprintf(LineBuf + Pos, sizeof(LineBuf) - Pos, " at %p", Addr);
					fprintf(stderr, " at %p", Addr);
				}
			}
		}
		fputs("\n", stderr);
		fflush(stderr);
		ThreadCrashLog(LineBuf);
		return EXCEPTION_EXECUTE_HANDLER;
	}

	// 期一探针：map 执行前校验 ActiveMap 序与域元素缓冲可读性——
	// 悬空缓冲在此落指纹并跳过执行，节点滞留 Wait 而非线程 AV。
	// 返回 0=可读；>0=阶段（1=AM序 2=域序 3=域子叶 4=Map体）。
	__declspec(noinline) static int PDMemReadable(const void* Addr, SIZE_T Need)
	{
		if (Addr == nullptr || Need == 0) {
			return 1;
		}
		char* P = (char*)Addr;
		while (Need > 0) {
			MEMORY_BASIC_INFORMATION MBI;
			if (VirtualQuery(P, &MBI, sizeof(MBI)) == 0 ||
				MBI.State != MEM_COMMIT ||
				(MBI.Protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY |
					PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) == 0) {
				return 0;
			}
			SIZE_T Avail = (SIZE_T)MBI.RegionSize - (P - (char*)MBI.BaseAddress);
			P = (char*)MBI.BaseAddress + MBI.RegionSize;
			Need = Avail >= Need ? 0 : Need - Avail;
		}
		return 1;
	}

	static void PDSymLog(const char* Tag, void* Addr)
	{
		char B[256];
		HANDLE HP = GetCurrentProcess();
		static bool SymReady = false;
		if (!SymReady) {
			SymSetOptions(SYMOPT_DEFERRED_LOADS | SYMOPT_UNDNAME);
			SymReady = SymInitialize(HP, NULL, TRUE) != 0;
		}
		if (SymReady) {
			char Buf[sizeof(SYMBOL_INFO) + 256];
			SYMBOL_INFO* Sym = (SYMBOL_INFO*)Buf;
			Sym->SizeOfStruct = sizeof(SYMBOL_INFO);
			Sym->MaxNameLen = 255;
			DWORD64 Disp = 0;
			if (SymFromAddr(HP, (DWORD64)Addr, &Disp, Sym)) {
				snprintf(B, sizeof(B), "%s map=%s+0x%llx",
					Tag, Sym->Name, (unsigned long long)Disp);
				ThreadCrashLog(B);
				return;
			}
		}
		snprintf(B, sizeof(B), "%s map=%p", Tag, Addr);
		ThreadCrashLog(B);
	}

	static int PDExecProbe(Element& AM)
	{
		if (!PDMemReadable(AM.KeySpace, AM.Size < 64 ? AM.Size : 64)) {
			ThreadCrashLog("[PDP] stage=1 AM-keyspace wild");
			return 1;
		}
		if (AM.Size < 3 * sizeof(Element)) {
			return 0;
		}
		Element& Dom = ((Element*)AM.KeySpace)[0];
		// 空域闸：DomainTree 空槽/子叶未解析出值的节点不派发——
		// map 对空域一律解引用崩（TwoIntAdd+0xc/BuildKeyed+0x28f 型），
		// 跳过执行由完成协议收尾，节点按成功态流转。
		if (Dom.Size == 0 || Dom.KeySpace == nullptr) {
			void* MP = ((Element*)AM.KeySpace)[2].KeySpace;
			void* FP = PDMemReadable(MP, sizeof(Map))
				? (void*)((Map*)MP)->MapActive : nullptr;
			// legal empty domain: only maps that declare NullElementSet
			// (no-operand maps) may run on the null element.  ElementOrderSet
			// accepts Size==0 incidentally - running those dereferences null
			// leaves (BuildKeyed+0x28f type AV).
			if (FP != nullptr) {
				bool Acc = false;
				__try {
					Acc = ((Map*)MP)->Domain == &NullElementSet;
				}
				__except (EXCEPTION_EXECUTE_HANDLER) { Acc = false; }
				if (Acc) { return 0; }
			}
			PDSymLog("[PDP] stage=6 empty-domain skipped", FP);
			return 6;
		}
		if (Dom.Size > (64u << 20) ||
			!PDMemReadable(Dom.KeySpace, Dom.Size < 4096 ? Dom.Size : 4096)) {
			char B[160];
			snprintf(B, sizeof(B), "[PDP] stage=2 dom wild sz=%u ks=%p",
				Dom.Size, (void*)Dom.KeySpace);
			ThreadCrashLog(B);
			return 2;
		}
		Element& Mp = ((Element*)AM.KeySpace)[2];
		if (Mp.KeySpace == nullptr || Mp.Size < sizeof(Map) ||
			!PDMemReadable(Mp.KeySpace, sizeof(Map))) {
			char B[160];
			snprintf(B, sizeof(B), "[PDP] stage=4 map wild sz=%u ks=%p",
				Mp.Size, (void*)Mp.KeySpace);
			ThreadCrashLog(B);
			return 4;
		}
		Set* DomSet = ((Map*)Mp.KeySpace)->Domain;
		const bool StrictOrderDom = (DomSet == &ElementOrderSet || DomSet == &OrderedPairSet);
		bool ProbeSubElements = false;
		if (Dom.Size % sizeof(Element) == 0) {
			if (StrictOrderDom) {
				ProbeSubElements = true;
			}
			else if (DomSet != &UniversalSet) {
				unsigned int PN = Dom.Size / sizeof(Element);
				if (PN > 1024) { PN = 1024; }
				ProbeSubElements = (PN > 0);
				for (unsigned int PI = 0; PI < PN && ProbeSubElements; PI++) {
					Element& PC = ((Element*)Dom.KeySpace)[PI];
					if (PC.Size == 0 && PC.KeySpace == nullptr) continue;
					unsigned long long PtrU = (unsigned long long)(uintptr_t)PC.KeySpace;
					if (PC.Size > 0x4000000u || PtrU < 0x10000ull || PtrU >= 0x0000800000000000ull) {
						ProbeSubElements = false;
					}
				}
			}
		}
		if (ProbeSubElements) {
			unsigned int N = Dom.Size / sizeof(Element);
			if (N > 1024) { N = 1024; }
			for (unsigned int I = 0; I < N; I++) {
				Element& C = ((Element*)Dom.KeySpace)[I];
				// {0,null} 叶 = EmptyElement 字面量参数（如 ServiceResponseMake
				// 的第三操作数）——合法空参数，放行执行。未绑定叶描述符
				// （{ctx,key} 槽位缺失）已在构造期抛异常回退，到不了这里。
				// 仅 Size==0 放行；Size>0 无缓冲属畸形叶，落下方野指针检查。
				if (C.Size == 0) {
					continue;
				}
				if (C.Size > (64u << 20) ||
					!PDMemReadable(C.KeySpace, C.Size < 512 ? C.Size : 512)) {
					char B[160];
					snprintf(B, sizeof(B), "[PDP] stage=3 leaf=%u wild sz=%u ks=%p",
						I, C.Size, (void*)C.KeySpace);
					ThreadCrashLog(B);
					return 3;
				}
				// 子序下探一层：BKDom 类域的子项是 Routes/BCR/Engine 的
				// 视图——视图缓冲悬垂在此命中（BuildKeyed+0x28f 型）。
				// 扁平数据（字符串/流）前 16 字节会伪造成孙级描述符——
				// 先按 Size/VA 上界做合规格预扫，不合规格按叶跳过；
				// 合规格但缓冲不可读才是真野视图。
				if (C.Size % sizeof(Element) == 0 && C.Size >= sizeof(Element) &&
					C.Size <= 4096 * sizeof(Element)) {
					unsigned int GN = C.Size / sizeof(Element);
					if (GN > 512) { GN = 512; }
					bool Plausible = true;
					for (unsigned int G = 0; G < GN && Plausible; G++) {
						Element& GC = ((Element*)C.KeySpace)[G];
						if (GC.Size > 0x4000000u ||
							(unsigned long long)(uintptr_t)GC.KeySpace >= 0x0000800000000000ull) {
							Plausible = false;
						}
					}
					if (Plausible) {
						for (unsigned int G = 0; G < GN; G++) {
							Element& GC = ((Element*)C.KeySpace)[G];
							if (GC.KeySpace == nullptr || GC.Size == 0) { continue; }
							if (!PDMemReadable(GC.KeySpace, GC.Size < 256 ? GC.Size : 256)) {
								char B[192];
								snprintf(B, sizeof(B), "[PDP] stage=5 leaf=%u sub=%u wild sz=%u ks=%p",
									I, G, GC.Size, (void*)GC.KeySpace);
								ThreadCrashLog(B);
								return 5;
							}
						}
					}
				}
			}
		}
		return 0;
	}

	// 期一崩溃转储：map 执行 AV 时把 ActiveMap/域描述符逐槽落盘——
	// 定位悬垂缓冲层级（BuildKeyed+0x28f / TwoIntAdd+0xc 型）。
	__declspec(noinline) static unsigned long long ThreadStackRemain()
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
	__declspec(noinline) static void DumpAMDescriptors(Element& AM, unsigned int Code,
		void* FaultAddr, unsigned long long StackRem)
	{
		char B[256];
		FILE* F = nullptr; fopen_s(&F, "svc_engine_crash.log", "a");
		auto Out = [&](const char* S) {
			fputs(S, stderr); fflush(stderr);
			if (F) { fputs(S, F); fputc('\n', F); }
		};
		snprintf(B, sizeof(B), "[AMD] av=0x%08X addr=%p off=%lld stk=%llu am sz=%u ks=%p",
			Code, FaultAddr,
			(long long)((char*)FaultAddr - (char*)GetModuleHandleA(NULL)),
			StackRem, AM.Size, (void*)AM.KeySpace);
		Out(B);
		__try {
			unsigned int N = AM.Size / sizeof(Element);
			if (N > 8) { N = 8; }
			for (unsigned int I = 0; I < N; I++) {
				Element& C = ((Element*)AM.KeySpace)[I];
				snprintf(B, sizeof(B), "[AMD]  am[%u] sz=%u ks=%p",
					I, C.Size, (void*)C.KeySpace);
				Out(B);
			}
			if (AM.Size >= sizeof(Element)) {
				Element& Dom = ((Element*)AM.KeySpace)[0];
				unsigned int DN = Dom.Size / sizeof(Element);
				snprintf(B, sizeof(B), "[AMD]  dom sz=%u ks=%p n=%u",
					Dom.Size, (void*)Dom.KeySpace, DN);
				Out(B);
				if (DN > 64) { DN = 64; }
				for (unsigned int I = 0; I < DN; I++) {
					Element& C = ((Element*)Dom.KeySpace)[I];
					snprintf(B, sizeof(B), "[AMD]  dom[%u] sz=%u ks=%p",
						I, C.Size, (void*)C.KeySpace);
					Out(B);
				}
			}
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			Out("[AMD]  dump-self-av");
		}
		__try {
			if (AM.Size >= 3 * sizeof(Element)) {
				void* MP = ((Element*)AM.KeySpace)[2].KeySpace;
				if (PDMemReadable(MP, sizeof(Map))) {
					Map* M = (Map*)MP;
					snprintf(B, sizeof(B), "[AMD]  map ks=%p dom=%p rng=%p fn=%p",
						MP, (void*)M->Domain, (void*)M->Range, (void*)M->MapActive);
					Out(B);
					HANDLE HP = GetCurrentProcess();
					static bool SymReady = false;
					if (!SymReady) {
						SymSetOptions(SYMOPT_DEFERRED_LOADS | SYMOPT_UNDNAME);
						SymReady = SymInitialize(HP, NULL, TRUE) != 0;
					}
					if (SymReady) {
						char Buf[sizeof(SYMBOL_INFO) + 256];
						SYMBOL_INFO* Sym = (SYMBOL_INFO*)Buf;
						Sym->SizeOfStruct = sizeof(SYMBOL_INFO);
						Sym->MaxNameLen = 255;
						DWORD64 Disp = 0;
						if (SymFromAddr(HP, (DWORD64)M->MapActive, &Disp, Sym)) {
							snprintf(B, sizeof(B), "[AMD]  fn=%s+0x%llx",
								Sym->Name, (unsigned long long)Disp);
							Out(B);
						}
					}
				}
			}
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			Out("[AMD]  map-dump-av");
		}
		if (F) { fclose(F); }
	}

	static void ThreadExecBody(Element& Domain, Element& Range)
	{
		if (PDExecProbe(Domain) != 0) {
			return;
		}
		__try {
			ActiveMapExecuteFunction(EmptyElement, Domain);
		}
		__except (DumpAMDescriptors(Domain, GetExceptionCode(),
			GetExceptionInformation()->ExceptionRecord->ExceptionAddress,
			ThreadStackRemain()),
			EXCEPTION_EXECUTE_HANDLER) {
		}
	}


	bool ThreadFunctionFunction(Element& Domain, Element& Range)
	{
		// 全程 SEH 边界：ExecEngine 提取、在飞计数、执行体、计数归还
		// 各步独立防护——执行体崩溃后 Leave/完成标志仍尽量送达，
		// 避免悬空引用二次异常逃出线程体（std::terminate 级进程事故）。
		__try {
			Element& ExecEngine = GetEleOrder(Domain, 1);
			QuestionFlowExecEnter(ExecEngine);
			__try {
				ThreadExecBody(Domain, Range);
			}
			__except (SehThreadFilter(GetExceptionCode(), GetExceptionInformation())) {
			}
			QuestionFlowExecLeave(ExecEngine);
		}
		__except (SehThreadFilter(GetExceptionCode(), GetExceptionInformation())) {
		}

		__try {
			GetBoolElement(Range) = true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			ThreadCrashLog("[TH] completion-flag write AV — node stays QN_Wait");
		}

		return true;
	}

	Map ThreadFunction(&ActiveMapSet, &BoolSet, ThreadFunctionFunction);

	// 期一线程所有权修复：detached 线程不再以 std::ref 持有
	// PD 元素序（KeySpace）内的 Element 引用——序内引用在 PD 元素
	// 释放/重排后立即悬空。描述符 {Size,KeySpace} 值拷贝移交堆任务，
	// 线程只依赖共享缓冲本体（由完成协议保活）；描述副本收尾置空，
	// 防止 ~Element 误 delete 共享 KeySpace。
	struct NodeThreadJob {
		Element Domain;
		Element Range;
	};

	static void NodeThreadMain(NodeThreadJob* Job)
	{
		ThreadFunctionFunction(Job->Domain, Job->Range);
		Job->Domain.Size = 0; Job->Domain.KeySpace = nullptr;
		Job->Range.Size = 0; Job->Range.KeySpace = nullptr;
		delete Job;
	}

	bool NewAndActiveThreadFunction(Element& Domain, Element& Range)
	{
		
		NewBoolElementFunction(EmptyElement, Range);
		GetBoolElement(Range) = false;

		NodeThreadJob* Job;
		try {
			Job = new NodeThreadJob();
		}
		catch (...) {
			// 任务分配失败：置完成标志让节点走完回收通路，
			// 指纹记录"未执行即完成"供排查。
			ThreadCrashLog("[TH] job alloc failed — node completes unexecuted");
			GetBoolElement(Range) = true;
			return true;
		}
		Job->Domain.Size = Domain.Size; Job->Domain.KeySpace = Domain.KeySpace;
		Job->Range.Size = Range.Size; Job->Range.KeySpace = Range.KeySpace;

		// 隔离验证：worker 线程路径疑似持锁死亡导致全局死锁，
		// 本版改为引擎线程内联执行（同一 SEH/ExecEnter 协议）。
		Job->Domain.Size = 0; Job->Domain.KeySpace = nullptr;
		Job->Range.Size = 0; Job->Range.KeySpace = nullptr;
		delete Job;
		try {
			ThreadFunctionFunction(Domain, Range);
		}
		catch (...) {
			ThreadCrashLog("[TH] inline exec throw — node completes unexecuted");
			try { GetBoolElement(Range) = true; } catch (...) {}
		}

		return true;
	}

	Map NewAndActiveThread(&ActiveMapSet, &NullElementSet, NewAndActiveThreadFunction);

	bool ThreadComplateTestFunction(Element& Domain, Element& Range)
	{
		GetBoolElement(Range) = GetBoolElement(Domain);
		return true;
	}

	Map ThreadComplateTest(&BoolSet, &BoolSet, ThreadComplateTestFunction);

	bool ThreadComplateFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, Range);
		return true;
	}

	Map ThreadComplate(&NullElementSet, &BoolSet, ThreadComplateFunction);

	bool LoginThreadMapFunction(Element& Domain, Element& Range)
	{
		using namespace PollingDrivenZero_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, Range);

		for (unsigned int midI = 0; midI < GetEleOrderSize(Range); midI++) {
			GetEleOrder(Range, midI).Size = sizeof(Map);
		}

		GetEleOrder(Range, PDZ_Thread_Active		).KeySpace = (char*)&NewAndActiveThread;
		GetEleOrder(Range, PDZ_Thread_Test			).KeySpace = (char*)&ThreadComplateTest;
		GetEleOrder(Range, PDZ_Thread_Release		).KeySpace = (char*)&ThreadComplate;

		return true;
	}

	Map LoginThreadMap(&NullElementSet, &NullElementSet, LoginThreadMapFunction);
}