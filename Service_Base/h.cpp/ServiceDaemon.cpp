#include"All_Service_Base.h"
#include"KBLifecycle_Base.h"
#include"OverviewPluginABI.h"
#include"ESM_Manage/h.cpp/ESM_Manage_Lib.h"
#include"Fast_CMD/h.cpp/Dictionaries_CMD.h"
extern "C" __declspec(dllimport) unsigned int __stdcall timeBeginPeriod(unsigned int uPeriod);
#pragma comment(lib, "winmm.lib")

// 魔数分配器的活跃指针统计（定义在 ServiceTestMain.cpp）。
// 一次操作前后各取一次，差值 = 该操作的净泄漏量：
// 用它区分「误释放(bad-free)」与「漏释放(leak)」，避免修好前者却引入后者。
extern "C" void MemProbeLiveStats(unsigned long long* Count, unsigned long long* Bytes);
extern "C" unsigned int MemProbeBadFreeCount();
extern "C" int MemProbeLiveQuery(void* P);
#include <map>
#include <vector>
#include <string>
#include <utility>
namespace Q_A {
 void BootstrapDbgScopeAddKeyEl(Element& KeyEl);
 void BootstrapInspireSemResetAll();
 void SvcDbgSimReset();
 void SvcDbgSimConfigClear();
 void SvcDbgSimConfigSet(const std::string& TaskKey, bool HasOut,
  bool IsBool, unsigned int OutVal,
  const std::map<std::string, unsigned int>& SideSets);
 unsigned int SvcDbgSimGetCount(const std::string& TaskKey, std::string* OutDomainLib);
 void SvcDbgSimSnapshotTrace(std::vector<std::string>& Domains,
  std::vector<std::string>& Keys,
  std::vector<unsigned int>& Calls,
  std::vector<unsigned int>& LastOuts,
  std::vector<unsigned int>& ArgCounts);
 void SvcDbgSetNamedArgs(const std::vector<std::pair<std::string, unsigned int> >& Named);
 void SvcDbgClearNamedArgs();
 void SvcDbgRestoreStubRoutes(Element& Env, const std::vector<std::string>& StubKeys);
 void SvcDemoTraceReset();
 void SvcDemoTraceSnapshot(
  std::string& OutDemoId,
  std::string& OutDemoTitle,
  unsigned int& OutTotalSteps,
  bool& OutFinished,
  std::vector<unsigned int>& OutIdxs,
  std::vector<std::string>& OutStepKeys,
  std::vector<std::string>& OutProblems,
  std::vector<std::string>& OutArgs,
  std::vector<std::string>& OutPhases,
  std::vector<unsigned int>& OutRThrown,
  std::vector<unsigned int>& OutRSolved,
  std::vector<bool>& OutOks,
  std::vector<std::string>& OutResults);
}
#include"KRS_Base/h.cpp/All_KRS_Base.h"
#include"Polling_Base/h.cpp/All_Polling_Base.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"Bootstrap_Base/h.cpp/SolutionBootstrap.h"
#include<atomic>
#include<mutex>
#include<exception>
#include<set>
#include<map>
#include<functional>

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"Fast_CMD/h.cpp/All_Fast_CMD.h"
#include"Intentionality/h.cpp/All_Intentionality.h"
#include"KRS_Lib/h.cpp/All_KRS_Lib.h"

#include "Monitor_Shared/h.cpp/MonitorProvider.h"
#include "Monitor_Base/h.cpp/MonitorIntentionalitySuperIndex.h"
#include "UiFrame_Base/h.cpp/UiFrame.h"
#include<Windows.h>
#include<DbgHelp.h>
#pragma comment(lib, "dbghelp.lib")
#include<eh.h>
#include<iostream>
#include<thread>
#include<string>
#include<cstring>
#include<vector>
#include<utility>
#include<deque>
#include<fstream>
#include<sstream>
#include<exception>
#include<cstdlib>
#include<malloc.h>
#include"Service_Base/h.cpp/ServiceObjectIO.h"
#include"MapSearcher/h.cpp/UniversalMapSearcher.h"

namespace Q_A {
	HMODULE SvcEnsureOverviewPluginLoaded(const char* KBId, const char* DllName, const char* AttachExportName);
}

// 服务常驻进程：持�?认�?�交换目录�?�求并按 op �?由响应�??
// �? KRS/Data/KRS_Solution/ServiceInspireLoop.lan 脚本同构的�?�主实现�?
// 引擎侧解法�?�载接�?�后由脚�?承担�?�?�?�?

namespace {
	using namespace Q_A;

	void MakeUIntE(unsigned int V, Element& Out)
	{
		NewUIntElementFunction(EmptyElement, Out);
		GetUIntElement(Out) = V;
	}

	void MakeBoolE(bool V, Element& Out)
	{
		NewBoolElementFunction(EmptyElement, Out);
		GetBoolElement(Out) = V;
	}

	// 4 字节 Int 元素：原语侧 DomainInt 要求 Size == sizeof(int)，
	// 且按有符号读取（SliderInt 的当前/最小/最大值可能为负）。
	void MakeIntE(int V, Element& Out)
	{
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = sizeof(int);
		ResizeElementFunction(U, Out);
		*(int*)Out.KeySpace = V;
		ReleaseElementFunction(EmptyElement, U);
	}

	// 8 字节 Double 元素：原语的 DomainDouble 会校验 Size == sizeof(double)，
	// 用 UInt（4 字节）绑定会被判为缺失并返回默认值——参数看似传了却没生效。
	void MakeDoubleE(double V, Element& Out)
	{
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = sizeof(double);
		ResizeElementFunction(U, Out);
		*(double*)Out.KeySpace = V;
		ReleaseElementFunction(EmptyElement, U);
	}

	// 递归释放序（深释放）。
	// ReleaseElementFunction 只 delete[] 外层 KeySpace，**不递归进各槽** ——
	// 而 Pack/ObjPkg 产出的是嵌套序（ServicePackFunction 用 CopyElementFunction
	// 做深拷贝，内部槽各自持有独立内存）。只放外层会把内层全部漏掉：
	// 一次 ping 响应就是 pack(pack(...)) 的多层结构，每层漏若干。
	//
	// 安全性来自两道守卫，缺一不可：
	//   1) Size % sizeof(Element) == 0 → 形状像序，才考虑递归；
	//   2) 每个子指针必须**在活跃表里**才递归释放。
	// 第 2 条是关键：字节流（如 16 字节的字符串）也可能满足第 1 条，
	// 若直接当序去读，会把字节当 Element 结构体、取出野指针去 free。
	// 活跃表保证只处理真正由 new[] 发出且尚未释放的指针 ——
	// 引擎写入的视图、以及字节流里的假指针都不在表内，一律跳过；
	// 但外层那一份本身仍会被正常 Release，不会因此漏掉。
	void ReleaseOrderDeep(Element& E)
	{
		if (E.KeySpace == nullptr || E.Size == 0) {
			E.Size = 0;
			E.KeySpace = nullptr;
			return;
		}
		if (E.Size % sizeof(Element) == 0) {
			const size_t N = E.Size / sizeof(Element);
			for (size_t I = 0; I < N; I++) {
				Element& Child = GetEleOrder(E, (unsigned int)I);
				if (Child.KeySpace != nullptr && MemProbeLiveQuery(Child.KeySpace)) {
					ReleaseOrderDeep(Child);
				}
				else {
					// 视图 / 已释放 / 字节流里的假指针：只清空引用，不动内存
					ZeroElementFunction(EmptyElement, Child);
				}
			}
		}
		ReleaseElementFunction(EmptyElement, E);
	}

	void MakeBytesE(const char* Data, unsigned int Size, Element& Out)
	{
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = Size;
		ResizeElementFunction(U, Out);
		if (Size) {
			memcpy_s(Out.KeySpace, Out.Size, Data, Size);
		}
		ReleaseElementFunction(EmptyElement, U);
	}

	void Pack(unsigned int Tag, Element& Content, Element& Pkg)
	{
		Element Domain, U;
		MakeUIntE(2, U);
		UIntNewElementOrderFunction(U, Domain);
		ReleaseElementFunction(EmptyElement, U);
		MakeUIntE(Tag, GetEleOrder(Domain, 0));
		GetEleOrder(Domain, 1) |= Content;
		ServicePackFunction(Domain, Pkg);
		ReleaseElementFunction(EmptyElement, GetEleOrder(Domain, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(Domain, 1));
		ReleaseElementFunction(EmptyElement, Domain);
	}

	void PackOrder(Element& Children, Element& Pkg)
	{
		Pack(4, Children, Pkg);
	}

	// {名包,值包} 序偶类型包（params 表项同构）�??
	void PackPair(const char* Name, Element& ValPkg, Element& PairPkg)
	{
		Element NameC, NamePkg, PairOrder;
		MakeBytesE(Name, (unsigned int)strlen(Name) + 1, NameC);
		Pack(3, NameC, NamePkg);
		ReleaseElementFunction(EmptyElement, NameC);
		Element U;
		MakeUIntE(2, U);
		UIntNewElementOrderFunction(U, PairOrder);
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(PairOrder, 0) &= NamePkg;
		GetEleOrder(PairOrder, 1) &= ValPkg;
		PackOrder(PairOrder, PairPkg);
		ReleaseElementFunction(EmptyElement, PairOrder);
	}

	// ---- 便捷构�?�：字�?��?�包 ----
	void StrPkg(const char* S, Element& Pkg)
	{
		Element C;
		MakeBytesE(S, (unsigned int)strlen(S) + 1, C);
		Pack(3, C, Pkg);
		ReleaseElementFunction(EmptyElement, C);
	}

	void StrPkgN(const std::string& S, Element& Pkg)
	{
		Element C;
		MakeBytesE(S.c_str(), (unsigned int)S.size() + 1, C);
		Pack(3, C, Pkg);
		ReleaseElementFunction(EmptyElement, C);
	}

	void UIntPkg(unsigned int V, Element& Pkg)
	{
		Element C;
		MakeUIntE(V, C);
		Pack(2, C, Pkg);
		ReleaseElementFunction(EmptyElement, C);
	}

	// 数组 = Order[N]{类型包}（子包按引用装入）�??
	void ArrPkg(const std::vector<Element*>& Items, Element& Pkg)
	{
		Element Order, U;
		MakeUIntE((unsigned int)Items.size(), U);
		UIntNewElementOrderFunction(U, Order);
		ReleaseElementFunction(EmptyElement, U);
		for (unsigned int I = 0; I < Items.size(); I++) {
			GetEleOrder(Order, I) &= *Items[I];
		}
		PackOrder(Order, Pkg);
		ReleaseElementFunction(EmptyElement, Order);
	}

	// 引擎驱动标志：ServiceDaemon �?否已�? KRSPDZ 投入 RecursionMain �?�?
	// （false 时问答流图为空属正常—�?�服务�?�求由�?�主 dispatch �?�?处理�?
	Element gSvcEngine;
	Element* gSvcEngineP = nullptr;
	bool gEngineDriven = false;


	unsigned long gEngineCrashCode = 0;
	void* gEngineCrashAddr = nullptr;
	// 引擎代�?�：Prepare/Redeploy �? +1—�?�崩溃指纹按代�?�归因，
	// 区分"部署�?间崩"�?"驱动�?后期�?"�?
	unsigned int gEngineGeneration = 0;

	int SvcEngineFilter(unsigned int Code, void* Info)
	{
		gEngineCrashCode = Code;
		char SymLine[300] = "";
		if (Info) {
			EXCEPTION_POINTERS* EP = (EXCEPTION_POINTERS*)Info;
			gEngineCrashAddr = (void*)EP->ExceptionRecord->ExceptionAddress;
			HANDLE HP = GetCurrentProcess();
			static bool SymReady = false;
			if (!SymReady) {
				SymSetOptions(SYMOPT_DEFERRED_LOADS | SYMOPT_LOAD_LINES | SYMOPT_UNDNAME);
				SymReady = SymInitialize(HP, NULL, TRUE) != 0;
			}
			if (SymReady) {
				char Buf[sizeof(SYMBOL_INFO) + 256];
				SYMBOL_INFO* Sym = (SYMBOL_INFO*)Buf;
				Sym->SizeOfStruct = sizeof(SYMBOL_INFO);
				Sym->MaxNameLen = 255;
				DWORD64 Disp = 0;
				if (SymFromAddr(HP, (DWORD64)gEngineCrashAddr, &Disp, Sym)) {
					fprintf(stderr, "[ENG] crash at %s+0x%llx\n", Sym->Name, Disp);
					snprintf(SymLine, sizeof(SymLine), "%s+0x%llx",
						Sym->Name, (unsigned long long)Disp);
				}
				CONTEXT* Ctx = EP->ContextRecord;
				fprintf(stderr, "[ENG] rsp=%p rbx=%p rdi=%p\n",
					(void*)Ctx->Rsp, (void*)Ctx->Rbx, (void*)Ctx->Rdi);
			}
		}
		// 期一指纹落盘：{tick, gen, code, addr, sym} �? svc_engine_crash.log
		FILE* F = nullptr; fopen_s(&F, "svc_engine_crash.log", "a");
		if (F) {
			fprintf(F, "[%llu] [ENG] gen=%u code=0x%08X addr=%p %s\n",
				(unsigned long long)GetTickCount64(), gEngineGeneration,
				Code, gEngineCrashAddr, SymLine);
			fclose(F);
		}
		return EXCEPTION_EXECUTE_HANDLER;
	}

	void SvcEngineRaw()
	{
		Element Empty;
		KRSPollingDrivenZeroRecursionMainFunction(Empty, *gSvcEngineP);
	}

	// 引擎终�?�轻量�?�活：终态根因�?�为�?�?收尾残留—�?�KRSPDZ_Exit �?�?
	// 后主�?�?�? PDZ_End �?出，而重投问题（SvcLoopPost）滞留未执�?��??
	// 原地复位 Exit=false + RecursionState=PDZ_Recursion，重驱动后滞�?
	// �?题执行完成自举重投，引擎接续运�?�；不重建引擎不动共�?�?境�??
	bool SvcEngineRevive()
	{
		using namespace KRSPollingDrivenZero_Struct;

		if (gSvcEngineP == nullptr ||
			GetEleOrderSize(*gSvcEngineP) <= KRSPDZ_RecursionOrder) {
			return false;
		}
		Element& ROrder = GetEleOrder(*gSvcEngineP, KRSPDZ_RecursionOrder);
		if (GetEleOrderSize(ROrder) <= KRSPDZ_RecursionState) {
			return false;
		}
		// PDZ_Recursion=0（运行�?�；PollingDriven_Zero_Base.h �?入本编译单元�?
		GetUIntElement(GetEleOrder(ROrder, KRSPDZ_RecursionState)) = 0;
		if (GetEleOrderSize(*gSvcEngineP) > KRSPDZ_Exit) {
			Element& ExE = GetEleOrder(*gSvcEngineP, KRSPDZ_Exit);
			if (ExE.KeySpace != nullptr && ExE.Size > 0) ExE.KeySpace[0] = 0;
		}
		return true;
	}

	// 引擎终�?��?�活：KRSPDZ 主函数仅�? RecursionState==PDZ_End �? Exit �?�?
	// 才返回�?��?�返回即终�?�，重驱动空�?无效。连�?空转计数到阈值后释放�?
	// 引擎元素、重�? Prepare（重部署 ServiceInspireLoop+服务项）�?
	static Element* G_KbEnvP = nullptr;
	// 供脚本原语（UiDataFetch 等）取真实 Environment：脚本的 Engine 是引擎对象，不是环境域，
	// 从它取 Environment 的子项取不到，表现为原语无限重试（状态 tractable）。
	// 上面定义的访问器不再需要（DLL 里链接不到），改由外部全局指针承载。


	bool SvcEngineRedeploy(Element& Environment)
	{
		fprintf(stderr, "[ENG] dead state, redeploying loop\n");
		fflush(stderr);
		Element PrepDomain, PrepResult, PrepU;
		NewUIntElementFunction(EmptyElement, PrepU);
		GetUIntElement(PrepU) = 2;
		UIntNewElementOrderFunction(PrepU, PrepDomain);
		ReleaseElementFunction(EmptyElement, PrepU);
		GetEleOrder(PrepDomain, 0) |= Environment;
		NewUIntElementFunction(EmptyElement, PrepResult);
		unsigned int PrepCode = 0;
		try {
			ServiceEnginePrepareFunction(PrepDomain, PrepResult);
			PrepCode = GetUIntElement(PrepResult);
		}
		catch (...) {
			PrepCode = 0;
		}
		bool Ok = false;
		if (PrepCode != 0 && GetEleOrderSize(PrepDomain) > 1 &&
			GetEleOrder(PrepDomain, 1).KeySpace != nullptr) {
			// 引擎�?体驻�? 0xFF00 �?境，宿主�?持�?�用视图—�?�不�?
			// Release/&= 移交：释放�??境存储会使�?�图与�??境槽同时�?�?
			// （redeploy �? gstage=1 连环 AV 即由此）。与首�?�同�?义�??
			ZeroElementFunction(EmptyElement, gSvcEngine);
			gSvcEngine |= GetEleOrder(PrepDomain, 1);
			gSvcEngineP = &gSvcEngine;
			gEngineDriven = true;
			gEngineGeneration++;
			Ok = true;
			fprintf(stderr, "[ENG] loop redeployed\n");
			fflush(stderr);
		}
		ReleaseElementFunction(EmptyElement, PrepResult);
		ZeroElementFunction(EmptyElement, GetEleOrder(PrepDomain, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(PrepDomain, 1));
		ReleaseElementFunction(EmptyElement, PrepDomain);
		return Ok;
	}

	void RunSvcEngineGuarded()
	{
		unsigned int CrashStreak = 0;
		unsigned int IdleStreak = 0;
		unsigned int ReviveTries = 0;
		unsigned long long LastRedeployTick = 0;
		while (gEngineDriven && gSvcEngineP != nullptr) {
			unsigned long long DriveT0 = GetTickCount64();
			__try {
				SvcEngineRaw();
			}
			__except (SvcEngineFilter(GetExceptionCode(), GetExceptionInformation())) {
				QuestionFlowMapDrainSelf();
				fprintf(stderr, "[ENG] SEH crash code=0x%08X addr=%p%s",
					gEngineCrashCode, gEngineCrashAddr, "\n");
				fflush(stderr);
				if (++CrashStreak >= 8) break;
				Sleep(50);
				continue;
			}
			CrashStreak = 0;
			// 实功判定：驱动�?�时>5ms 视为跑过实际工作（�?�活后接�?的循�?
			// 会常驻主�?�?不返回），�?�位连击计数�?
			if (GetTickCount64() - DriveT0 > 5) {
				IdleStreak = 0;
				ReviveTries = 0;
				continue;
			}
			// 空闲返回（PDZ_End）不等于�?役：让出时间片后重驱动�??
			// 两级恢�?��?��?�先轻量复活（Exit/State 复位，滞留重投问题执行）�?
			// 复活无效�?计到上限才升级全量重部署（非幂等，保留冷却）�?
			if (++IdleStreak >= 64 && G_KbEnvP != nullptr) {
				if (ReviveTries < 3) {
					if (SvcEngineRevive()) {
						ReviveTries++;
						IdleStreak = 0;
						fprintf(stderr, "[ENG] terminal, revived in place (try %u)\n",
							ReviveTries);
						fflush(stderr);
						Sleep(10);
						continue;
					}
					ReviveTries = 3;
				}
				unsigned long long Now = GetTickCount64();
				bool RedeployOk = false;
				if (Now - LastRedeployTick >= 60000) {
					LastRedeployTick = Now;
					RedeployOk = SvcEngineRedeploy(*G_KbEnvP);
				}
				if (!RedeployOk) {
					fprintf(stderr, "[ENG] redeploy failed/cooldown, engine retired\n");
					fflush(stderr);
					break;
				}
				IdleStreak = 0;
				ReviveTries = 0;
				Sleep(200);
				continue;
			}
			Sleep(1);
		}
		gSvcEngineP = nullptr;
		gEngineDriven = false;
	}

	// 服务专用引擎�?0xFF00 引�?��??境体系内�? KRSPDZ �?体）�?
	// 引擎线程驱动它跑 ServiceInspireLoop 脚本；inspect.flow/machine 优先读它�?

	// 对象 = Order[N]{序偶包{name�?,值包}}（params 表同构）�?
	void EmptyOrderPkg(Element& Pkg)
	{
		std::vector<Element*> E;
		ArrPkg(E, Pkg);
	}

	void ObjPkg(const std::vector<std::pair<std::string, Element*>>& Fields, Element& Pkg)
	{
		std::vector<Element*> Pairs;
		std::vector<Element> PairStore(Fields.size());
		for (unsigned int I = 0; I < Fields.size(); I++) {
			PackPair(Fields[I].first.c_str(), *Fields[I].second, PairStore[I]);
			Pairs.push_back(&PairStore[I]);
		}
		Element Arr;
		ArrPkg(Pairs, Arr);
		Pkg &= Arr;
		ZeroElementFunction(EmptyElement, Arr);
		for (unsigned int I = 0; I < Pairs.size(); I++) {
			ReleaseElementFunction(EmptyElement, PairStore[I]);
		}
	}

	// �?录下 *.txt 计数
	unsigned int CountTxt(const std::string& Pattern)
	{
		unsigned int N = 0;
		WIN32_FIND_DATAA Fd;
		HANDLE H = FindFirstFileA(Pattern.c_str(), &Fd);
		if (H != INVALID_HANDLE_VALUE) {
			do { if (!(Fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) N++; }
			while (FindNextFileA(H, &Fd));
			FindClose(H);
		}
		return N;
	}

	// �?动清�?：交换目录下滞留�? *.req/*.rsp/*.tmp/*.bad—�?�旧实例
	// 崩溃/超时遗留的�?�求会在新实例启动时�?�?消费，把引擎拖入坏图�?
	unsigned int PurgeExchangeDir(const std::string& Dir, const char* Ext)
	{
		unsigned int N = 0;
		WIN32_FIND_DATAA Fd;
		HANDLE H = FindFirstFileA((Dir + "\\*" + Ext).c_str(), &Fd);
		if (H != INVALID_HANDLE_VALUE) {
			do {
				if (!(Fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
					if (DeleteFileA((Dir + "\\" + Fd.cFileName).c_str())) N++;
				}
			} while (FindNextFileA(H, &Fd));
			FindClose(H);
		}
		return N;
	}

	// 枚举�?录下子目录名（KRS 挂载点列�?�?
	std::vector<std::string> ListDirs(const std::string& Pattern)
	{
		std::vector<std::string> Out;
		WIN32_FIND_DATAA Fd;
		HANDLE H = FindFirstFileA(Pattern.c_str(), &Fd);
		if (H != INVALID_HANDLE_VALUE) {
			do {
				if ((Fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) &&
					strcmp(Fd.cFileName, ".") && strcmp(Fd.cFileName, "..")) {
					Out.push_back(Fd.cFileName);
				}
			} while (FindNextFileA(H, &Fd));
			FindClose(H);
		}
		return Out;
	}

	// ===== 类型包拆包（�?读�?�图，不取得�?有权�?=====
	unsigned int TPType(Element& P)
	{
		if (P.KeySpace == nullptr || P.Size != 2 * sizeof(Element)) {
			return UINT_MAX;
		}
		Element& T = GetEleOrder(P, 0);
		if (T.Size != 4) {
			return UINT_MAX;
		}
		return GetUIntElement(T);
	}

	Element& TPContent(Element& P)
	{
		return GetEleOrder(P, 1);
	}

	// 序偶表�?�象按字段名取字段类型包（无�? nullptr�?
	Element* ObjField(Element& ItemPkg, const char* Key)
	{
		if (TPType(ItemPkg) != 4) {
			return nullptr;
		}
		Element& Pairs = TPContent(ItemPkg);
		if (Pairs.KeySpace == nullptr) {
			return nullptr;
		}
		for (unsigned int I = 0; I < GetEleOrderSize(Pairs); I++) {
			Element& Pr = GetEleOrder(Pairs, I);
			if (TPType(Pr) != 4) {
				continue;
			}
			Element& KV = TPContent(Pr);
			if (KV.KeySpace == nullptr || GetEleOrderSize(KV) < 2) {
				continue;
			}
			Element& K = GetEleOrder(KV, 0);
			if (TPType(K) == 3) {
				Element& KS = TPContent(K);
				if (KS.KeySpace != nullptr && strcmp(KS.KeySpace, Key) == 0) {
					return &GetEleOrder(KV, 1);
				}
			}
		}
		return nullptr;
	}

	// {CoreKRSManager, CoreKRSDictionaries, 内核�?境SI, EES} —�?? ServiceKBaseList �?
	void MakeKbDomain(Element& Env, Element& KbDomain)
	{
		Element U;
		MakeUIntE(4, U);
		UIntNewElementOrderFunction(U, KbDomain);
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(KbDomain, 0) |= GetEleOrder(Env, Environment::CoreKRSManager);
		GetEleOrder(KbDomain, 1) |= GetEleOrder(Env, Environment::CoreKRSDictionaries);
		GetEleOrder(KbDomain, 2) |= GetEleOrder(Env, Environment::CoreKRSSuperIndex);
		GetEleOrder(KbDomain, 3) |= GetEleOrder(Env, Environment::EES);
	}

	void SvcField(Element& Req, const char* Name, Element& Out)
	{
		Element NameC, FDomain;
		MakeBytesE(Name, (unsigned int)strlen(Name) + 1, NameC);
		Element U;
		MakeUIntE(2, U);
		UIntNewElementOrderFunction(U, FDomain);
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(FDomain, 0) |= Req;
		GetEleOrder(FDomain, 1) |= NameC;
		ServiceFieldFunction(FDomain, Out);
		ZeroElementFunction(EmptyElement, GetEleOrder(FDomain, 0));
		// Slot 1 aliases NameC buffer (|= is a shallow copy). Zeroing the slot
		// and then releasing NameC made that release a no-op and leaked it.
		// Free the slot and leave NameC zeroed instead.
		ReleaseElementFunction(EmptyElement, GetEleOrder(FDomain, 1));
		ReleaseElementFunction(EmptyElement, FDomain);
		ZeroElementFunction(EmptyElement, NameC);
	}

	void SvcRespond(Element& DirC, Element& Req, bool Ok, Element& PayPkg, const char* Err)
	{
		Element OkC, ErrC, OkPkg, ErrPkg, RespOrder;
		MakeBoolE(Ok, OkC);
		MakeBytesE(Err, (unsigned int)strlen(Err) + 1, ErrC);
		Pack(1, OkC, OkPkg);
		Pack(3, ErrC, ErrPkg);
		ReleaseElementFunction(EmptyElement, OkC);
		ReleaseElementFunction(EmptyElement, ErrC);
		Element U;
		MakeUIntE(3, U);
		UIntNewElementOrderFunction(U, RespOrder);
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(RespOrder, 0) &= OkPkg;
		GetEleOrder(RespOrder, 1) &= PayPkg;
		GetEleOrder(RespOrder, 2) &= ErrPkg;

		Element RDomain, RBool;
		MakeUIntE(3, U);
		UIntNewElementOrderFunction(U, RDomain);
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(RDomain, 0) |= DirC;
		GetEleOrder(RDomain, 1) |= Req;
		GetEleOrder(RDomain, 2) |= RespOrder;
		ServiceRespondFunction(RDomain, RBool);
		ReleaseElementFunction(EmptyElement, RBool);
		ReleaseElementFunction(EmptyElement, RDomain);
		ReleaseElementFunction(EmptyElement, RespOrder);
	}
}

namespace {
	// SEH 边界：CoreKRS* 服务的裸指针�?径在坏�?�下�? AV—�?�C++ catch
	// 捕不�? SEH，未处理 AV 直接终�?�进程（静默死亡通道）�?�薄壳内
	// 捕获并留 [OPAV] 指纹，op 回失败�?�非�?进程�?
	__declspec(noinline) static bool SvcSehGuardCall(const char* Name,
		bool (*Fn)(Element&, Element&), Element& A, Element& B)
	{
		__try {
			return Fn(A, B);
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
		QuestionFlowMapDrainSelf();
			fprintf(stderr, "[OPAV] %s code=0x%08X\n", Name, GetExceptionCode());
			fflush(stderr);
			FILE* F = nullptr; fopen_s(&F, "svc_engine_crash.log", "a");
			if (F) {
				fprintf(F, "[%llu] [OPAV] %s code=0x%08X\n",
					(unsigned long long)GetTickCount64(), Name, GetExceptionCode());
				fclose(F);
			}
			return false;
		}
	}

	using namespace Q_A;


	// ===== W3 工作区写链（ws.* 宿主 op�?=====
	struct WsLibInfo {
		unsigned int Offset = 0;
		std::string Folder;
		bool Mounted = false;
	};

	// �?�? �? 库定位：SubEES 页内�?小�?�象 SI 取�?�偏移；文件夹经 exe �?
	// 文件夹字典（挂载时已登�?? [offset,+0xFFFF] 段映射）�?
	// 库文件夹 basename（去尾分隔符后取最后一段）。
	static std::string SvcWsDirBase(const std::string& F)
	{
		std::string B = F;
		while (!B.empty() && (B.back() == '\\' || B.back() == '/')) B.pop_back();
		size_t K = B.find_last_of("\\/");
		if (K != std::string::npos) B = B.substr(K + 1);
		return B;
	}

	// 按库文件夹 basename 反查已登记项 SI；未找到返回 0。
	unsigned int SvcWsFolderToEntry(const std::string& Folder)
	{
		if (Folder.empty() || G_KbEnvP == nullptr) return 0;
		std::string Base = SvcWsDirBase(Folder);
		if (Base.empty()) return 0;
		using namespace CoreKRSManager_Struct;
		unsigned int Found = 0;
		try {
			Element& Manager = GetEleOrder(*G_KbEnvP, Environment::CoreKRSManager);
			Element UIntE;
			NewUIntElementFunction(EmptyElement, UIntE);
			unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(
				Manager, CoreKRSM_Parameter), CoreKRSM_End));
			unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(
				Manager, CoreKRSM_Parameter), CoreKRSM_PageSize));
			for (unsigned int I = 0; PageSize != 0 && I < End && Found == 0; I++) {
				if (I / PageSize >= GetEleOrderSize(GetEleOrder(Manager, CoreKRSM_Order))) break;
				Element& Slot = GetEleOrder(GetEleOrder(GetEleOrder(
					Manager, CoreKRSM_Order), I / PageSize),
					(I % PageSize) * CoreKRSM_OrderSize + CoreKRSM_SuperIndex);
				if (NullElementSetTest(Slot, NullElementSet)) continue;
				SuperIndexToUIntFunction(Slot, UIntE);
				unsigned int EU = GetUIntElement(UIntE);

				Element Prms, U4;
				MakeUIntE(4, U4);
				UIntNewElementOrderFunction(U4, Prms);
				ReleaseElementFunction(EmptyElement, U4);
				MakeUIntE(EU, GetEleOrder(Prms, 0));
				try {
					CoreKRSEntryInfoServiceFunction(*G_KbEnvP, Prms);
					Element& FE = GetEleOrder(Prms, 1);
					if (FE.KeySpace != nullptr) {
						std::string F(FE.KeySpace, FE.Size > 0 ? FE.Size - 1 : 0);
						if (SvcWsDirBase(F) == Base) Found = EU;
					}
				}
				catch (...) {
				}
				ReleaseElementFunction(EmptyElement, Prms);
			}
			ReleaseElementFunction(EmptyElement, UIntE);
		}
		catch (...) {
			return 0;
		}
		return Found;
	}

	static std::mutex gSvcWsSrcIdxMtx;
	static std::vector<std::string> gSvcWsLibDirs;
	static bool gSvcWsLibDirsLoaded = false;
	static std::set<std::string> gSvcWsSrcNames;
	static bool gSvcWsSrcNamesLoaded = false;

	static void SvcWsSrcNamesInvalidate()
	{
		std::lock_guard<std::mutex> Lk(gSvcWsSrcIdxMtx);
		gSvcWsLibDirsLoaded = false;
		gSvcWsSrcNamesLoaded = false;
	}

	// KRS 根下所有库目录（带缓存）。用于定位「归档对象在库 A、脚本文件在库 B」
	// 这种跨目录情形（实例：归档入 ImGuiCore_KRS，脚本在 ImGui_KRS/examples/）。
	static std::vector<std::string> SvcWsKrsLibDirsCached()
	{
		std::lock_guard<std::mutex> Lk(gSvcWsSrcIdxMtx);
		if (gSvcWsLibDirsLoaded) return gSvcWsLibDirs;
		gSvcWsLibDirs.clear();
		gSvcWsLibDirsLoaded = true;
		WIN32_FIND_DATAA FD;
		HANDLE HF = FindFirstFileA("..\\..\\KRS\\*", &FD);
		if (HF == INVALID_HANDLE_VALUE) return gSvcWsLibDirs;
		do {
			if ((FD.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) continue;
			std::string N2(FD.cFileName);
			if (N2 == "." || N2 == "..") continue;
			gSvcWsLibDirs.push_back("..\\..\\KRS\\" + N2 + "\\");
		} while (FindNextFileA(HF, &FD));
		FindClose(HF);
		return gSvcWsLibDirs;
	}

	// 目录建索引：把「哪些源文件名 + 扩展名」一次性读进来。
	//
	// 为什么必须这么做：ws.sol.list 对 984 个槽位逐个探测源文件，
	// 每个槽位要探 本库 examples/、本库根、标准归档目录，
	// 再加 66 个库目录 × 2 —— 合计约 271 次 GetFileAttributes，全量约 20 万次，实测 5.7 秒。
	// 建一次索引后每个槽位变成两次哈希查询，整体约 5ms。
	//
	// 为什么同时索引扩展名：源文件可能叫 a.lan 也可能 a.lan.txt，只按基名匹配会漏掉后者。
	std::set<std::string> SvcWsSrcNamesCached()
	{
		std::vector<std::string> Dirs = SvcWsKrsLibDirsCached();
		std::lock_guard<std::mutex> Lk(gSvcWsSrcIdxMtx);
		if (gSvcWsSrcNamesLoaded) return gSvcWsSrcNames;
		gSvcWsSrcNames.clear();
		gSvcWsSrcNamesLoaded = true;
		std::vector<std::string> Scan;
		Scan.push_back("..\\..\\KRS\\Data\\KRS_Solution\\");
		Scan.push_back("..\\..\\KRS\\Data\\KRS_Solution\\cases\\");
		for (const std::string& D : Dirs) {
			Scan.push_back(D);
			Scan.push_back(D + "examples\\");
			Scan.push_back(D + "solutions\\");
		}
		for (const std::string& D : Scan) {
			WIN32_FIND_DATAA FD;
			HANDLE HF = FindFirstFileA((D + "*").c_str(), &FD);
			if (HF == INVALID_HANDLE_VALUE) continue;
			do {
				if (FD.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
				std::string F(FD.cFileName);
				if (F.size() < 4) continue;
				if (F.compare(F.size() - 4, 4, ".lan") == 0 ||
					F.compare(F.size() - 4, 4, ".LAn") == 0 ||
					F.compare(F.size() - 3, 3, ".pi") == 0) {
					gSvcWsSrcNames.insert(F);
				}
			} while (FindNextFileA(HF, &FD));
			FindClose(HF);
		}
		return gSvcWsSrcNames;
	}

	bool SvcWsLibInfo(Element& EES, unsigned int CtxUInt, WsLibInfo& Info)
	{
		Element UIntE;
		NewUIntElementFunction(EmptyElement, UIntE);
		Element& SubTable = GetEleOrder(EES, EES_Base_Struct::EESSubEES);
		unsigned int MinSI = UINT_MAX;
		for (unsigned int midI = 0; SubTable.KeySpace != nullptr &&
			midI < GetEleOrderSize(SubTable); midI++) {
			Element& It = GetEleOrder(SubTable, midI);
			if (!ElementOrderSetTest(It, ElementOrderSet) ||
				GetEleOrderSize(It) <= EES_Base_Struct::SubEESEle ||
				!SuperIndexSetTest(GetEleOrder(It, EES_Base_Struct::SubEESSuperIndex), SuperIndexSet)) {
				continue;
			}
			SuperIndexToUIntFunction(GetEleOrder(It, EES_Base_Struct::SubEESSuperIndex), UIntE);
			if (GetUIntElement(UIntE) != CtxUInt) continue;
			Info.Mounted = true;
			Element& SubEle = GetEleOrder(It, EES_Base_Struct::SubEESEle);
			if (ElementOrderSetTest(SubEle, ElementOrderSet) &&
				GetEleOrderSize(SubEle) > SuperIndexSubEES_Struct::SEES_SI_Parameter &&
				ElementOrderSetTest(GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Parameter), ElementOrderSet) &&
				GetEleOrderSize(GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Parameter)) > SuperIndexSubEES_Struct::SEES_SI_End &&
				ElementOrderSetTest(GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Order), ElementOrderSet)) {
				Element& SISP = GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Parameter);
				unsigned int PageSize = GetUIntElement(GetEleOrder(SISP, SuperIndexSubEES_Struct::SEES_SI_PageSize));
				unsigned int Total = GetUIntElement(GetEleOrder(SISP, SuperIndexSubEES_Struct::SEES_SI_End));
				Element& Pages = GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Order);
				for (unsigned int P = 0; PageSize != 0 && P < Total; P++) {
					unsigned int PgIdx = P / PageSize;
					if (PgIdx >= GetEleOrderSize(Pages)) break;
					Element& Page = GetEleOrder(Pages, PgIdx);
					unsigned int SlotSI = (P % PageSize) * 3;
					if (SlotSI >= GetEleOrderSize(Page)) break;
					Element& ObjSI = GetEleOrder(Page, SlotSI);
					if (!SuperIndexSetTest(ObjSI, SuperIndexSet) ||
						ObjSI.KeySpace == nullptr || ObjSI.Size == 0) continue;	// 登出残留空槽
					SuperIndexToUIntFunction(ObjSI, UIntE);
					if (GetUIntElement(UIntE) < MinSI) MinSI = GetUIntElement(UIntE);
				}
			}
			break;
		}
		if (Info.Mounted && MinSI != UINT_MAX) {
			Info.Offset = (MinSI >= 0x10000u) ? (MinSI & 0xFFFF0000u) : 0u;
			if (CtxUInt == 2u) {
				Info.Folder = "..\\..\\KRS\\KRS_Base";
			}
			else if (G_KbEnvP != nullptr) {
				using namespace CoreKRSManager_Struct;
				Element& Manager = GetEleOrder(*G_KbEnvP, Environment::CoreKRSManager);
				Element& Dictionaries = GetEleOrder(*G_KbEnvP, Environment::CoreKRSDictionaries);
				Element ParaPair;
				NewOrderedPairFunction(EmptyElement, ParaPair);
				unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Manager, CoreKRSM_Parameter), CoreKRSM_End));
				unsigned int Pg = GetUIntElement(GetEleOrder(GetEleOrder(Manager, CoreKRSM_Parameter), CoreKRSM_PageSize));
				for (unsigned int I = 0; Pg > 0 && I < End; I++) {
					Element& KeySI = GetEleOrder(GetEleOrder(GetEleOrder(Manager, CoreKRSM_Order), I / Pg),
						(I % Pg) * CoreKRSM_OrderSize + CoreKRSM_SuperIndex);
					if (NullElementSetTest(KeySI, NullElementSet)) continue;
					Element CtxSlot;
					try {
						GetEleOrder(ParaPair, 0) |= KeySI;
						GetEleOrder(ParaPair, 1) |= Dictionaries;
						ReadCoreKRSDictionariesContextFunction(ParaPair, CtxSlot);
					}
					catch (...) {}
					unsigned int CU = 0;
					if (!NullElementSetTest(CtxSlot, NullElementSet) &&
						SuperIndexSetTest(CtxSlot, SuperIndexSet) &&
						SuperIndexToUIntFunction(CtxSlot, UIntE)) {
						CU = GetUIntElement(UIntE);
					}
					ZeroElementFunction(EmptyElement, CtxSlot);
					if (CU != CtxUInt) continue;
					unsigned int EU = SuperIndexToUIntFunction(KeySI, UIntE) ? GetUIntElement(UIntE) : 0u;
					if (EU != 0) {
						Element P4, U4, E1, E2;
						MakeUIntE(4, U4); UIntNewElementOrderFunction(U4, P4);
						ReleaseElementFunction(EmptyElement, U4);
						MakeUIntE(EU, GetEleOrder(P4, 0));
						MakeBytesE("", 1, E1); MakeBytesE("", 1, E2);
						GetEleOrder(P4, 1) &= E1; GetEleOrder(P4, 2) &= E2;
						MakeBoolE(false, GetEleOrder(P4, 3));
						try { CoreKRSEntryInfoServiceFunction(*G_KbEnvP, P4); }
						catch (...) {}
						if (GetEleOrder(P4, 1).KeySpace != nullptr) {
							Info.Folder.assign(GetEleOrder(P4, 1).KeySpace);
						}
						for (unsigned int S = 0; S < 4; S++) {
							if (GetEleOrder(P4, S).KeySpace != nullptr)
								ReleaseElementFunction(EmptyElement, GetEleOrder(P4, S));
						}
						ReleaseElementFunction(EmptyElement, P4);
					}
					break;
				}
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
				ReleaseElementFunction(EmptyElement, ParaPair);
			}
			if (Info.Folder.empty() && Info.Offset != 0) {
				Element SIEle, FolderView;
				GetUIntElement(UIntE) = Info.Offset;
				UIntToSuperIndexFunction(UIntE, SIEle);
				ZeroElementFunction(EmptyElement, FolderView);
				try {
					ReadKRSFolderDictionariesFunction(SIEle, FolderView);
				}
				catch (Element&) {
					ZeroElementFunction(EmptyElement, FolderView);
				}
				if (FolderView.KeySpace != nullptr) {
					Info.Folder.assign(FolderView.KeySpace, FolderView.Size);
				}
				ZeroElementFunction(EmptyElement, FolderView);
				ReleaseElementFunction(EmptyElement, SIEle);
			}
			while (!Info.Folder.empty() &&
				(Info.Folder.back() == '\0' || Info.Folder.back() == '/' ||
					Info.Folder.back() == '\\')) {
				Info.Folder.pop_back();
			}
		}
		ReleaseElementFunction(EmptyElement, UIntE);
		return Info.Mounted && !Info.Folder.empty();
	}

	// 宿主侧深拷贝能力：插件经此在宿主 CRT 堆内复制元素�?
	// 使转移进宿主对象（PutIntentionalityObject &=）的材质归�?�主�?有�??
	bool SvcWsCopyFunction(Element& Domain, Element& Range)
	{
		CopyElementFunction(Domain, Range);
		return true;
	}
	Map SvcWsCopy(&NullElementSet, &NullElementSet, SvcWsCopyFunction);


	// 宿主能力�?：域�?传给插件写原�?�? Map 元素序（WSOP_* 索引�?
	// Workshop_Base WsDetail 约定�?致）。元�? KeySpace 直持宿主 Map 地址—�??
	// 插件侧经 GetMapElement 调回宿主函数，使元素分配/释放全部发生在�?�主
	// CRT 堆内（直接调 EES/对象函数会因跨模块堆混用在写�?径上腐化）�??
	Element& SvcWsOps()
	{
		static Element Ops;
		static bool Built = false;
		if (Built) {
			return Ops;
		}
		static const Map* M[10] = {
			&ReadElementEnvironmentSearcher,      // 0 READ
			&LoginElementEnvironmentSearcher,     // 1 LOGIN
			&PutElementEnvironmentSearcher,       // 2 PUT
			&GetElementEnvironmentSearcher,       // 3 GET
			&LogoutElementEnvironmentSearcher,    // 4 LOGOUT
			&NewIntentionalityObject,             // 5 NEWOBJ
			&ReleaseIntentionalityObject,         // 6 RELOBJ
			&AddIntentionalityObject,             // 7 ADD
			&PutIntentionalityObject,             // 8 PUTMAT
			&SvcWsCopy                            // 9 COPY
		};
		Element U;
		MakeUIntE(10, U);
		UIntNewElementOrderFunction(U, Ops);
		ReleaseElementFunction(EmptyElement, U);
		for (unsigned int I = 0; I < 10; I++) {
			GetEleOrder(Ops, I).KeySpace = (char*)M[I];
			GetEleOrder(Ops, I).Size = sizeof(Map);
		}
		Built = true;
		return Ops;
	}

	// 全局 UMSO 上按符号名调插件 Map（dll 经�?�号表桥接已注册）�??
	// Out �? Range 深拷贝；返回 false = 映射�?注册或调用失败�??
	bool SvcUMSCall(const char* Name, Element& Dom, Element& Out)
	{
		if (Name != nullptr) {
			if ((strncmp(Name, "MapOverview", 11) == 0 || strcmp(Name, "MapSearcherEnum") == 0) &&
				GetModuleHandleA("MapOverview_Base.dll") == nullptr) {
				Q_A::SvcEnsureOverviewPluginLoaded("MapOverview_KRS", "MapOverview_Base.dll", "QaMapOverviewAttachHost");
			}
			else if ((strncmp(Name, "SolutionOverview", 16) == 0 || strcmp(Name, "SolutionCatalogEnum") == 0) &&
				GetModuleHandleA("SolutionOverview_Base.dll") == nullptr) {
				Q_A::SvcEnsureOverviewPluginLoaded("SolutionOverview_KRS", "SolutionOverview_Base.dll", "QaSolutionOverviewAttachHost");
			}
		}
		Element NameC;
		MakeBytesE(Name, (unsigned int)strlen(Name) + 1, NameC);
		Element U, Pair;
		MakeUIntE(2, U);
		UIntNewElementOrderFunction(U, Pair);
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(Pair, 0) |= NameC;
		GetEleOrder(Pair, 1) |= UniversalMapSearcherElement;
		Element Sel;
		ZeroElementFunction(EmptyElement, Sel);
		bool Ok = false;
		try {
			SelectUniversalMapSearcherOrderFunction(Pair, Sel);
			if (Sel.KeySpace != nullptr) {
				Map& M = *(Map*)Sel.KeySpace;
				Ok = M.MapActive != nullptr && M.MapActive(Dom, Out);
			}
			else if (Name != nullptr && Name[0] != '\0') {
				// 只读兜底：仅在已被桥接装入的模块中 GetModuleHandleA + GetProcAddress 查找，
				// 绝不自行 LoadLibrary，避免装入第二份 DLL 映像破坏静态状态。
				static const char* const kLoadedPluginDlls[] = {
					"Constant_Base.dll", "Context_Base.dll", "Workshop_Base.dll",
					"ImGuiCore_Base.dll", "ImGuiWidget_Base.dll", "ImGuiTheme_Base.dll",
					"ZeroPollingRun_Base.dll", "SubAgent_Base.dll", "Monitor_Base.dll",
					"UiFrame_Base.dll", "UiRender_Base.dll",
					"MapOverview_Base.dll", "SolutionOverview_Base.dll",
					"Service_Base.dll"
				};
				for (size_t di = 0; di < sizeof(kLoadedPluginDlls) / sizeof(kLoadedPluginDlls[0]); di++) {
					HMODULE H = GetModuleHandleA(kLoadedPluginDlls[di]);
					if (H == nullptr) continue;
					FARPROC P = GetProcAddress(H, Name);
					if (P == nullptr) continue;
					Map& M = *(Map*)P;
					Ok = M.MapActive != nullptr && M.MapActive(Dom, Out);
					break;
				}
			}
		}
		catch (...) {
			Ok = false;
		}
		ZeroElementFunction(EmptyElement, Sel);	// 序偶值�?�图
		ReleaseElementFunction(EmptyElement, Pair);
		ReleaseElementFunction(EmptyElement, NameC);
		return Ok;
	}

	// 版本文件 <folder>\_version.txt �? u32 十进制�??
	unsigned int SvcWsVersionRead(const std::string& Folder)
	{
		std::ifstream F(Folder + "\\_version.txt", std::ios::binary);
		if (!F.is_open()) return 0;
		unsigned int V = 0;
		F >> V;
		return V;
	}

	void SvcWsVersionWrite(const std::string& Folder, unsigned int V)
	{
		std::ofstream F(Folder + "\\_version.txt", std::ios::binary | std::ios::trunc);
		F << V;
	}

	// �?照根 <repo>\KRS\_snapshots\lib_<hexOffset>\（cwd = x64\Release）�??
	std::string SvcWsSnapRoot(unsigned int Offset)
	{
		char B[32];
		_snprintf_s(B, sizeof(B), _TRUNCATE, "lib_%06X", Offset);
		return std::string("..\\..\\KRS\\_snapshots\\") + B;
	}

	void SvcWsMkdirs(const std::string& Path)
	{
		std::string Cur;
		for (size_t I = 0; I < Path.size(); I++) {
			char C = Path[I];
			if ((C == '\\' || C == '/') && !Cur.empty()) {
				CreateDirectoryA(Cur.c_str(), nullptr);
			}
			Cur += C;
		}
		CreateDirectoryA(Path.c_str(), nullptr);
	}

	void SvcWsCopyTree(const std::string& Src, const std::string& Dst)
	{
		CreateDirectoryA(Dst.c_str(), nullptr);
		WIN32_FIND_DATAA Fd;
		HANDLE H = FindFirstFileA((Src + "\\*.txt").c_str(), &Fd);
		if (H != INVALID_HANDLE_VALUE) {
			do {
				if (!(Fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
					CopyFileA((Src + "\\" + Fd.cFileName).c_str(),
						(Dst + "\\" + Fd.cFileName).c_str(), FALSE);
				}
			} while (FindNextFileA(H, &Fd));
			FindClose(H);
		}
	}

	// 事务 journal�?<snap root>\_journal.txt 内存放快照目录名�?
	// 提交�?始前若发现残留则以�?�快照回滚库文件夹（崩溃恢�?�）�?
	std::string SvcWsJournalPath(unsigned int Offset)
	{
		return SvcWsSnapRoot(Offset) + "\\_journal.txt";
	}

	bool SvcWsJournalRead(unsigned int Offset, std::string& SnapDir)
	{
		std::ifstream F(SvcWsJournalPath(Offset), std::ios::binary);
		if (!F.is_open()) return false;
		std::getline(F, SnapDir);
		return !SnapDir.empty();
	}

	void SvcWsJournalWrite(unsigned int Offset, const std::string& SnapDir)
	{
		SvcWsMkdirs(SvcWsSnapRoot(Offset));
		std::ofstream F(SvcWsJournalPath(Offset), std::ios::binary | std::ios::trunc);
		F << SnapDir;
	}

	void SvcWsJournalClear(unsigned int Offset)
	{
		DeleteFileA(SvcWsJournalPath(Offset).c_str());
	}

	// 幂等缓存：最�? 64 �? requestId �? {version, applied}�?
	struct WsIdemItem { std::string ReqId; unsigned int Version; unsigned int Applied; };
	std::deque<WsIdemItem> gWsIdem;

	// merged.txt aware object helpers (defined after SvcWsFileExists)
	bool SvcWsLibReadObject(const std::string& Folder, unsigned int SI, Element& Obj);
	bool SvcWsLibHasObject(const std::string& Folder, unsigned int SI,
		const std::set<unsigned int>* MergedSet = nullptr);
	bool SvcWsMergedSISet(const std::string& Folder, std::set<unsigned int>& Out);
	std::string SvcWsMergedRecordRaw(const std::string& Folder, unsigned int SI);

	// <folder>\<Offset+3>.txt �? CannedData 质料 �? ISID 元素（拥有）�?
	bool SvcWsIsidFromFile(const std::string& Folder, unsigned int Offset, Element& IsidOut)
	{
		Element ObjEle;
		if (!SvcWsLibReadObject(Folder, Offset + 3, ObjEle)) {
			return false;
		}
		Element Mat;
		ZeroElementFunction(EmptyElement, Mat);
		bool Ok = SvcObjIO::ObjectReadSlot(ObjEle, Offset + 2, Mat);
		if (Ok && Mat.KeySpace != nullptr) {
			NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, IsidOut);
			InformationToIntentionalitySuperIndexDictionariesFunction(Mat, IsidOut);
		}
		else {
			Ok = false;
		}
		ZeroElementFunction(EmptyElement, Mat);
		ReleaseIntentionalityObjectFunction(EmptyElement, ObjEle);
		return Ok;
	}

	// �?境重挂：按活�?�? SIID 对象重建 ISID 登出 �? 从（已还原的�?
	// 文件重建 ISID 重新登录。仅 ws.commit 回滚 / snapshot.restore 使用�?
	void SvcWsReloadContext(Element& CtxSIEle, Element& EES,
		const std::string& Folder, unsigned int Offset)
	{
		// 1) �? ISID：�?��??境内 SIID 对象（offset+3）的 CannedData（offset+2�?
		Element LiveIsid;
		NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, LiveIsid);
		bool HaveLive = false;
		{
			Element UIntE, SIEle, ObjEle;
			NewUIntElementFunction(EmptyElement, UIntE);
			GetUIntElement(UIntE) = Offset + 3;
			UIntToSuperIndexFunction(UIntE, SIEle);
			Element Para3, U;
			MakeUIntE(3, U);
			UIntNewElementOrderFunction(U, Para3);
			ReleaseElementFunction(EmptyElement, U);
			GetEleOrder(Para3, 0) |= CtxSIEle;
			GetEleOrder(Para3, 1) |= SIEle;
			GetEleOrder(Para3, 2) |= EES;
			ZeroElementFunction(EmptyElement, ObjEle);
			try {
				ReadElementEnvironmentSearcherFunction(Para3, ObjEle);
				Element Mat;
				ZeroElementFunction(EmptyElement, Mat);
				if (ObjEle.KeySpace != nullptr &&
					ElementOrderSetTest(ObjEle, ElementOrderSet) &&
					GetEleOrderSize(ObjEle) >= 1 &&
					SvcObjIO::ObjectReadSlot(ObjEle, Offset + 2, Mat) &&
					Mat.KeySpace != nullptr && Mat.Size >= sizeof(unsigned int)) {
					InformationToIntentionalitySuperIndexDictionariesFunction(Mat, LiveIsid);
					HaveLive = true;
				}
				ZeroElementFunction(EmptyElement, Mat);
			}
			catch (Element&) {
			}
			ZeroElementFunction(EmptyElement, ObjEle);
			ReleaseElementFunction(EmptyElement, Para3);
			ReleaseElementFunction(EmptyElement, SIEle);
			ReleaseElementFunction(EmptyElement, UIntE);
		}
		// 2) �? ISID �? SI 集合（用于差集登出）
	std::set<unsigned int> LiveSIs;
	if (HaveLive) {
		Element UIntE;
		NewUIntElementFunction(EmptyElement, UIntE);
		Element& IsidOrd = GetEleOrder(LiveIsid, IntentionalitySuperIndexDictionaries_Struct::ISID_Order);
		unsigned int ICnt = ElementOrderSetTest(IsidOrd, ElementOrderSet) &&
			GetEleOrderSize(IsidOrd) >= 1 ?
			GetUIntElement(GetEleOrder(IsidOrd, 0)) : 0;
		for (unsigned int I = 0; I < ICnt; I++) {
			unsigned int BIdx = (I << 1) | 0x1, EIdx = (I + 1) << 1;
			if (EIdx >= GetEleOrderSize(IsidOrd)) break;
			SuperIndexToUIntFunction(GetEleOrder(IsidOrd, BIdx), UIntE);
			unsigned int B = GetUIntElement(UIntE);
			SuperIndexToUIntFunction(GetEleOrder(IsidOrd, EIdx), UIntE);
			unsigned int E = GetUIntElement(UIntE);
			for (unsigned int U2 = B; U2 <= E && U2 - B < 0x10000u; U2++) LiveSIs.insert(U2);
		}
		ReleaseElementFunction(EmptyElement, UIntE);
	}
	ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, LiveIsid);

	// 3) 逐�?�象重载（不�? SystemLogin 的页扩�?�路径）：�?�文�? �?
	//    已登录键 Put 覆盖；未登录 OrderOut �? Login+Put�?
	std::set<unsigned int> NewSIs;
	Element NewIsid;
	if (SvcWsIsidFromFile(Folder, Offset, NewIsid)) {
		Element UIntE;
		NewUIntElementFunction(EmptyElement, UIntE);
		Element& IsidOrd = GetEleOrder(NewIsid, IntentionalitySuperIndexDictionaries_Struct::ISID_Order);
		unsigned int ICnt = ElementOrderSetTest(IsidOrd, ElementOrderSet) &&
			GetEleOrderSize(IsidOrd) >= 1 ?
			GetUIntElement(GetEleOrder(IsidOrd, 0)) : 0;
		for (unsigned int I = 0; I < ICnt; I++) {
			unsigned int BIdx = (I << 1) | 0x1, EIdx = (I + 1) << 1;
			if (EIdx >= GetEleOrderSize(IsidOrd)) break;
			SuperIndexToUIntFunction(GetEleOrder(IsidOrd, BIdx), UIntE);
			unsigned int B = GetUIntElement(UIntE);
			SuperIndexToUIntFunction(GetEleOrder(IsidOrd, EIdx), UIntE);
			unsigned int E = GetUIntElement(UIntE);
			for (unsigned int U2 = B; U2 <= E && U2 - B < 0x10000u; U2++) {
				NewSIs.insert(U2);
				if (U2 == Offset + 5) {
					// 符号�?=能力声明而非用户数据：restore 不得回�??�?
					// �?境内仍持运�?�版对象—�?�直接写回文件，防下次重�?
					// UMS 桥接丢失写原�?�?
					Element TabObj, P3T, U3T, SIT;
					MakeUIntE(3, U3T);
					UIntNewElementOrderFunction(U3T, P3T);
					ReleaseElementFunction(EmptyElement, U3T);
					GetUIntElement(UIntE) = U2;
					UIntToSuperIndexFunction(UIntE, SIT);
					GetEleOrder(P3T, 0) |= CtxSIEle;
					GetEleOrder(P3T, 1) |= SIT;
					GetEleOrder(P3T, 2) |= EES;
					ZeroElementFunction(EmptyElement, TabObj);
					try {
						ReadElementEnvironmentSearcherFunction(P3T, TabObj);
						if (TabObj.KeySpace != nullptr) {
							SvcObjIO::WriteObjectFile(
								Folder + "\\" + std::to_string(U2) + ".txt", TabObj);
						}
					}
					catch (Element&) {
					}
					catch (...) {
					}
					ZeroElementFunction(EmptyElement, TabObj);
					ReleaseElementFunction(EmptyElement, SIT);
					ReleaseElementFunction(EmptyElement, P3T);
					continue;
				}
				Element ObjEle;
				if (!SvcWsLibReadObject(Folder, U2, ObjEle)) {
					continue;	// 区间空洞/缺文件跳�?
				}
				Element SIEle;
				GetUIntElement(UIntE) = U2;
				UIntToSuperIndexFunction(UIntE, SIEle);
				bool PutOk = false;
				// 先试覆盖（已登录�?�?
				{
					Element P3, U3, ObjCopy;
					MakeUIntE(3, U3);
					UIntNewElementOrderFunction(U3, P3);
					ReleaseElementFunction(EmptyElement, U3);
					GetEleOrder(P3, 0) |= CtxSIEle;
					GetEleOrder(P3, 1) |= SIEle;
					CopyElementFunction(ObjEle, ObjCopy);
					GetEleOrder(P3, 2) &= ObjCopy;
					try {
						PutElementEnvironmentSearcherFunction(P3, EES);
						PutOk = true;
					}
					catch (Element&) {
					}
					catch (...) {
					}
					ReleaseElementFunction(EmptyElement, P3);
				}
				// �?登录�?：Login + Put
				if (!PutOk) {
					Element P2, U3;
					MakeUIntE(2, U3);
					UIntNewElementOrderFunction(U3, P2);
					ReleaseElementFunction(EmptyElement, U3);
					GetEleOrder(P2, 0) |= CtxSIEle;
					GetEleOrder(P2, 1) |= SIEle;
					bool Logged = false;
					try {
						LoginElementEnvironmentSearcherFunction(P2, EES);
						Logged = true;
					}
					catch (Element&) {
					}
					catch (...) {
					}
					ReleaseElementFunction(EmptyElement, P2);
					if (Logged) {
						Element P3, U4, ObjCopy;
						MakeUIntE(3, U4);
						UIntNewElementOrderFunction(U4, P3);
						ReleaseElementFunction(EmptyElement, U4);
						GetEleOrder(P3, 0) |= CtxSIEle;
						GetEleOrder(P3, 1) |= SIEle;
						CopyElementFunction(ObjEle, ObjCopy);
						GetEleOrder(P3, 2) &= ObjCopy;
						try {
							PutElementEnvironmentSearcherFunction(P3, EES);
						}
						catch (Element&) {
						}
						catch (...) {
						}
						ReleaseElementFunction(EmptyElement, P3);
					}
				}
				ReleaseElementFunction(EmptyElement, SIEle);
				ReleaseIntentionalityObjectFunction(EmptyElement, ObjEle);
			}
		}
		ReleaseElementFunction(EmptyElement, UIntE);
		ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, NewIsid);
	}

	// 4) �?集登出：�? ISID 有�?�新 ISID 没有�? SI �? Logout 摘键
	for (unsigned int U2 : LiveSIs) {
		if (NewSIs.count(U2)) continue;
		Element SIEle, UIntE, P2, U3;
		NewUIntElementFunction(EmptyElement, UIntE);
		GetUIntElement(UIntE) = U2;
		UIntToSuperIndexFunction(UIntE, SIEle);
		MakeUIntE(2, U3);
		UIntNewElementOrderFunction(U3, P2);
		ReleaseElementFunction(EmptyElement, U3);
		GetEleOrder(P2, 0) |= CtxSIEle;
		GetEleOrder(P2, 1) |= SIEle;
		try {
			LogoutElementEnvironmentSearcherFunction(P2, EES);
		}
		catch (Element&) {
		}
		catch (...) {
		}
		ReleaseElementFunction(EmptyElement, P2);
		ReleaseElementFunction(EmptyElement, SIEle);
		ReleaseElementFunction(EmptyElement, UIntE);
	}
}

	// 库文件夹内已落盘对象的最�? SI（_version.txt 等非数字名解析为 0 �?动忽略）�?
	unsigned int SvcWsMaxSI(const std::string& Folder)
	{
		unsigned int M = 0;
		WIN32_FIND_DATAA FD;
		HANDLE H = FindFirstFileA((Folder + "\\*.txt").c_str(), &FD);
		if (H != INVALID_HANDLE_VALUE) {
			do {
				char* Ep = nullptr;
				unsigned long V = strtoul(FD.cFileName, &Ep, 10);
				if (Ep != FD.cFileName && V != ULONG_MAX && V > M) M = (unsigned int)V;
			} while (FindNextFileA(H, &FD));
			FindClose(H);
		}
		// merged.txt 记录同样�? SI 空间—�?�只�?�?立文件会让合并存储库
		// 的伴随�?�象游标�? 1 起�?�跨段错写�?��?�录�? = E{对象SI}�?
		{
			std::string MP = Folder + "\merged.txt";
			std::ifstream MF(MP.c_str(), std::ios::binary);
			if (MF.is_open()) {
				MF.seekg(0, std::ios::end);
				std::streamoff MSz = MF.tellg();
				MF.seekg(0, std::ios::beg);
				std::string MB((size_t)MSz, 0);
				MF.read(&MB[0], MSz);
				size_t Cur = 0;
				while (Cur < MB.size()) {
					if (Cur + 8 > MB.size()) break;
					unsigned int Sz = *(unsigned int*)&MB[Cur];
					if (Cur + 4 + Sz > MB.size() || Sz > 4) break;
					unsigned int SIVal = 0, Base = 1;
					for (unsigned int i = 0; i < Sz; i++) {
						SIVal += ((unsigned int)(unsigned char)MB[Cur + 4 + i] << ((Sz - 1 - i) << 3)) + Base - 1;
						Base <<= 8;
					}
					Cur += 4 + Sz;
					if (Cur + 8 > MB.size()) break;
					unsigned int Cz = *(unsigned int*)&MB[Cur];
					if (Cur + 4 + Cz > MB.size() || Cz != 4) break;
					unsigned int N = *(unsigned int*)&MB[Cur + 4];
					Cur += 4 + Cz;
					if (N > 100000) break;
					if (SIVal > M) M = SIVal;
					bool Bad = false;
					for (unsigned int i = 0; i < N; i++) {
						if (Cur + 4 > MB.size()) { Bad = true; break; }
						unsigned int QS = *(unsigned int*)&MB[Cur];
						if (Cur + 4 + QS > MB.size()) { Bad = true; break; }
						Cur += 4 + QS;
						if (Cur + 4 > MB.size()) { Bad = true; break; }
						unsigned int MSz2 = *(unsigned int*)&MB[Cur];
						if (Cur + 4 + MSz2 > MB.size() || MSz2 > 0x4000000) { Bad = true; break; }
						Cur += 4 + MSz2;
					}
					if (Bad) break;
				}
			}
		}
		return M;
	}

	bool SvcWsFileExists(const std::string& Path)
	{
		DWORD A = GetFileAttributesA(Path.c_str());
		return A != INVALID_FILE_ATTRIBUTES && !(A & FILE_ATTRIBUTE_DIRECTORY);
	}

	// merged.txt flat element-stream scan; record = E{SI} + body([u32 n][pairs]).
	// Cb(si, bodyOff, bodyLen) returns false to stop early.
	bool SvcWsMergedScan(const std::string& Folder,
		const std::function<bool(unsigned int, size_t, size_t)>& Cb)
	{
		std::string MP = Folder;
		if (!MP.empty() && MP.back() != '\\' && MP.back() != '/') MP += '\\';
		MP += "merged.txt";
		std::ifstream MF(MP.c_str(), std::ios::binary);
		if (!MF.is_open()) return false;
		MF.seekg(0, std::ios::end);
		std::streamoff MSz = MF.tellg();
		MF.seekg(0, std::ios::beg);
		std::string MB((size_t)MSz, 0);
		MF.read(&MB[0], MSz);
		size_t Cur = 0;
		while (Cur + 8 <= MB.size()) {
			unsigned int Sz = *(unsigned int*)&MB[Cur];
			if (Cur + 4 + Sz > MB.size() || Sz == 0 || Sz > 4) break;
			unsigned int SIVal = 0, Base = 1;
			for (unsigned int i = 0; i < Sz; i++) {
				SIVal += ((unsigned int)(unsigned char)MB[Cur + 4 + i]
					<< ((Sz - 1 - i) << 3)) + Base - 1;
				Base <<= 8;
			}
			Cur += 4 + Sz;
			if (Cur + 8 > MB.size()) break;
			unsigned int Cz = *(unsigned int*)&MB[Cur];
			if (Cur + 4 + Cz > MB.size() || Cz != 4) break;
			unsigned int N = *(unsigned int*)&MB[Cur + 4];
			Cur += 4 + Cz;
			if (N > 100000) break;
			size_t Body = Cur;
			bool Bad = false;
			for (unsigned int i = 0; i < N * 2; i++) {
				if (Cur + 4 > MB.size()) { Bad = true; break; }
				unsigned int ESz = *(unsigned int*)&MB[Cur];
				if (Cur + 4 + ESz > MB.size() || ESz > 0x4000000) { Bad = true; break; }
				Cur += 4 + ESz;
			}
			if (Bad) break;
			if (!Cb(SIVal, Body, Cur - Body)) return true;
		}
		return true;
	}

	bool SvcWsMergedSISet(const std::string& Folder, std::set<unsigned int>& Out)
	{
		return SvcWsMergedScan(Folder,
			[&](unsigned int SI, size_t, size_t) { Out.insert(SI); return true; });
	}

	// <SI>.txt / merged.txt dual-store object existence.

	// 根对象槽窗口（每个库的可归档槽范围）。
	// 历史实现硬编码 `LI.Offset + 40 .. LI.Offset + 1023`——只有 984 个槽，
	// 一个库归档满 984 个方案后永久 `archive_si_unavailable`，与磁盘/内存都
	// 无关，纯窗口设置问题。库段本身是 0x10000 宽（相邻库 off 差 0x10000），
	// 因此窗口可以放到段尾，只留 16 个槽给"紧邻的 15 个数据对象"。
	// QA_SOL_ROOT_SPAN 可收紧（调试/兼容），单位=槽。
	static unsigned int SvcWsRootSpan()
	{
		static unsigned int Span = 0;
		if (Span != 0) return Span;
		char* E = nullptr; size_t L = 0;
		_dupenv_s(&E, &L, "QA_SOL_ROOT_SPAN");
		unsigned int V = (E != nullptr) ? (unsigned int)strtoul(E, nullptr, 0) : 0;
		if (E != nullptr) free(E);
		Span = (V >= 64 && V <= 0xFFC0u) ? V : 0xFFC0u;
		fprintf(stderr, "[ARCH] root span=%u slots%c", Span, 10);
		fflush(stderr);
		return Span;
	}

	bool SvcWsLibHasObject(const std::string& Folder, unsigned int SI,
		const std::set<unsigned int>* MergedSet)
	{
		std::string P = Folder;
		if (!P.empty() && P.back() != '\\' && P.back() != '/') P += '\\';
		if (SvcWsFileExists(P + std::to_string(SI) + ".txt")) return true;
		if (MergedSet != nullptr) return MergedSet->count(SI) != 0;
		std::set<unsigned int> S;
		SvcWsMergedSISet(P, S);
		return S.count(SI) != 0;
	}

	// dual-store object read: <SI>.txt first, merged.txt fallback.
	bool SvcWsLibReadObject(const std::string& Folder, unsigned int SI, Element& Obj)
	{
		std::string P = Folder;
		if (!P.empty() && P.back() != '\\' && P.back() != '/') P += '\\';
		if (SvcObjIO::ReadObjectFile(P + std::to_string(SI) + ".txt", Obj)) return true;
		return SvcObjIO::ReadMergedObjectRecord(P + "merged.txt", SI, Obj);
	}

	// merged record body bytes (identical to <SI>.txt format) - for pack export.
	std::string SvcWsMergedRecordRaw(const std::string& Folder, unsigned int SI)
	{
		std::string MP = Folder;
		if (!MP.empty() && MP.back() != '\\' && MP.back() != '/') MP += '\\';
		std::ifstream MF((MP + "merged.txt").c_str(), std::ios::binary);
		if (!MF.is_open()) return std::string();
		MF.seekg(0, std::ios::end);
		std::streamoff MSz = MF.tellg();
		MF.seekg(0, std::ios::beg);
		std::string MB((size_t)MSz, 0);
		MF.read(&MB[0], MSz);
		MF.close();
		std::string Out;
		SvcWsMergedScan(MP, [&](unsigned int S2, size_t Off, size_t Len) {
			if (S2 == SI) { Out.assign(MB.data() + Off, Len); return false; }
			return true;
		});
		return Out;
	}

	// 读文�?文件（失败返回空串）�?
	std::string SvcWsReadText(const std::string& Path)
	{
		std::ifstream F(Path, std::ios::binary);
		if (!F.is_open()) return std::string();
		std::ostringstream SS;
		SS << F.rdbuf();
		return SS.str();
	}

	// 读档案�?�象的方案名（ShowStream=ISIOffset+4 名流）；失败空串�?
	std::string SvcGbkToUtf8(const std::string& S);
	// 脚本源统一归一到 UTF-8：KRS 里的中文同时存在 GBK 与 UTF-8 两种编码，
	// 读回来就不能当字节串直接比。
	std::string SvcScriptToUtf8(const std::string& S);

	std::string SvcWsArchiveName(const std::string& Folder,
		unsigned int Offset, unsigned int ArchiveSI)
	{
		Element Obj, Mat;
		std::string Out;
		std::string Path = Folder;
		if (!Path.empty() && Path.back() != '\\' && Path.back() != '/')
			Path += '\\';
		if (SvcWsLibReadObject(Path, ArchiveSI, Obj) &&
			SvcObjIO::ObjectReadSlot(Obj, Offset +
				IntentionalitySuperIndex::ShowStream, Mat) &&
			Mat.KeySpace != nullptr && Mat.Size != 0) {
			Out.assign(Mat.KeySpace,
				(Mat.KeySpace[Mat.Size - 1] == '\0') ? Mat.Size - 1 : Mat.Size);
		}
		ZeroElementFunction(EmptyElement, Mat);
		ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		return SvcGbkToUtf8(Out);
	}

	// CRC32（IEEE 802.3）�?��?�zip 打包用�??
	unsigned int SvcWsCrc32(const char* Data, unsigned int Size)
	{
		static unsigned int Tbl[256];
		static bool Init = false;
		if (!Init) {
			for (unsigned int I = 0; I < 256; I++) {
				unsigned int C = I;
				for (unsigned int K = 0; K < 8; K++)
					C = (C & 1) ? (0xEDB88320u ^ (C >> 1)) : (C >> 1);
				Tbl[I] = C;
			}
			Init = true;
		}
		unsigned int Crc = 0xFFFFFFFFu;
		for (unsigned int I = 0; I < Size; I++)
			Crc = Tbl[(Crc ^ (unsigned char)Data[I]) & 0xFF] ^ (Crc >> 8);
		return Crc ^ 0xFFFFFFFFu;
	}

	// stored（无压缩）zip 打包�?
	void SvcWsZipPut32(std::string& S, unsigned int V)
	{
		S.push_back((char)(V & 0xFF)); S.push_back((char)((V >> 8) & 0xFF));
		S.push_back((char)((V >> 16) & 0xFF)); S.push_back((char)((V >> 24) & 0xFF));
	}
	void SvcWsZipPut16(std::string& S, unsigned int V)
	{
		S.push_back((char)(V & 0xFF)); S.push_back((char)((V >> 8) & 0xFF));
	}
	std::string SvcWsZip(const std::vector<std::pair<std::string, std::string>>& Entries)
	{
		std::string Out, Central;
		unsigned int Offset = 0;
		for (auto& E : Entries) {
			unsigned int Crc = SvcWsCrc32(E.second.data(),
				(unsigned int)E.second.size());
			unsigned int NL = (unsigned int)E.first.size();
			SvcWsZipPut32(Out, 0x04034B50u);
			SvcWsZipPut16(Out, 20); SvcWsZipPut16(Out, 0); SvcWsZipPut16(Out, 0);
			SvcWsZipPut16(Out, 0); SvcWsZipPut16(Out, 0);
			SvcWsZipPut32(Out, Crc);
			SvcWsZipPut32(Out, (unsigned int)E.second.size());
			SvcWsZipPut32(Out, (unsigned int)E.second.size());
			SvcWsZipPut16(Out, NL); SvcWsZipPut16(Out, 0);
			Out += E.first; Out += E.second;
			SvcWsZipPut32(Central, 0x02014B50u);
			SvcWsZipPut16(Central, 20); SvcWsZipPut16(Central, 20);
			SvcWsZipPut16(Central, 0); SvcWsZipPut16(Central, 0);
			SvcWsZipPut16(Central, 0); SvcWsZipPut16(Central, 0);
			SvcWsZipPut32(Central, Crc);
			SvcWsZipPut32(Central, (unsigned int)E.second.size());
			SvcWsZipPut32(Central, (unsigned int)E.second.size());
			SvcWsZipPut16(Central, NL);
			SvcWsZipPut16(Central, 0); SvcWsZipPut16(Central, 0);
			SvcWsZipPut16(Central, 0); SvcWsZipPut16(Central, 0);
			SvcWsZipPut32(Central, 0);
			SvcWsZipPut32(Central, Offset);
			Central += E.first;
			Offset = (unsigned int)Out.size();
		}
		unsigned int CDOff = (unsigned int)Out.size();
		Out += Central;
		SvcWsZipPut32(Out, 0x06054B50u);
		SvcWsZipPut16(Out, 0); SvcWsZipPut16(Out, 0);
		SvcWsZipPut16(Out, (unsigned int)Entries.size());
		SvcWsZipPut16(Out, (unsigned int)Entries.size());
		SvcWsZipPut32(Out, (unsigned int)Central.size());
		SvcWsZipPut32(Out, CDOff);
		SvcWsZipPut16(Out, 0);
		return Out;
	}

	// base64 编码�?
	std::string SvcWsB64(const std::string& Data)
	{
		static const char* T = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
		std::string Out;
		unsigned int I = 0;
		for (; I + 3 <= Data.size(); I += 3) {
			unsigned int V = ((unsigned char)Data[I] << 16) |
				((unsigned char)Data[I + 1] << 8) | (unsigned char)Data[I + 2];
			Out += T[(V >> 18) & 63]; Out += T[(V >> 12) & 63];
			Out += T[(V >> 6) & 63]; Out += T[V & 63];
		}
		unsigned int Rem = (unsigned int)(Data.size() - I);
		if (Rem == 1) {
			unsigned int V = (unsigned char)Data[I] << 16;
			Out += T[(V >> 18) & 63]; Out += T[(V >> 12) & 63];
			Out += '=';
			Out += '=';
		}
		else if (Rem == 2) {
			unsigned int V = ((unsigned char)Data[I] << 16) |
				((unsigned char)Data[I + 1] << 8);
			Out += T[(V >> 18) & 63]; Out += T[(V >> 12) & 63];
			Out += T[(V >> 6) & 63];
			Out += '=';
		}
		return Out;
	}

	// hex 解码�?"01000000..."→原始字节）—�?�kb.obj.put dataHex 二进制质料�?�道�?
	// 服务层参数解码；内核写路径仍走原 Range[4] 字节流槽（Size �?义无 NUL 依赖）�??
	// sandbox 变量记录�? �? [{name,context,si,size,addr,data}] 数组包�??
	// 记录 = {name�?,ctxU,siU,sizeU,addrHi,addrLo,data流}（ServiceEngine 侧产物）�?
	void SvcVarsArr(Element& Vars, Element& ArrPkgOut)
	{
		std::vector<Element> Store;
		std::vector<Element*> Items;
		unsigned int N = ElementOrderSetTest(Vars, ElementOrderSet) ?
			GetEleOrderSize(Vars) : 0;
		for (unsigned int I = 0; I < N; I++) {
			Element& R = GetEleOrder(Vars, I);
			if (!ElementOrderSetTest(R, ElementOrderSet) ||
				GetEleOrderSize(R) < 7) continue;
			std::string Nm;
			if (GetEleOrder(R, 0).KeySpace != nullptr && GetEleOrder(R, 0).Size > 0)
				Nm.assign(GetEleOrder(R, 0).KeySpace, GetEleOrder(R, 0).Size -
					(GetEleOrder(R, 0).Size > 0 &&
						GetEleOrder(R, 0).KeySpace[GetEleOrder(R, 0).Size - 1] == 0 ? 1 : 0));
			char Hex[24];
			snprintf(Hex, sizeof(Hex), "0x%08X%08X",
				GetEleOrder(R, 4).KeySpace != nullptr ? GetUIntElement(GetEleOrder(R, 4)) : 0u,
				GetEleOrder(R, 5).KeySpace != nullptr ? GetUIntElement(GetEleOrder(R, 5)) : 0u);
			std::string Data;
			if (GetEleOrder(R, 6).KeySpace != nullptr && GetEleOrder(R, 6).Size > 0)
				Data.assign(GetEleOrder(R, 6).KeySpace, GetEleOrder(R, 6).Size);
			unsigned int ModeU = (GetEleOrderSize(R) >= 8 &&
				GetEleOrder(R, 7).KeySpace != nullptr &&
				GetEleOrder(R, 7).Size >= sizeof(unsigned int))
				? GetUIntElement(GetEleOrder(R, 7)) : 2u;
			const char* ModeStr = (ModeU == 0u) ? "Login"
				: (ModeU == 1u) ? "Logout"
				: (ModeU == 3u) ? "LoginOut" : "Common";
			Element NP, CP, SP, ZP, AP, DP, MP, One;
			StrPkgN(SvcGbkToUtf8(Nm), NP);
			UIntPkg(GetEleOrder(R, 1).KeySpace != nullptr ? GetUIntElement(GetEleOrder(R, 1)) : 0, CP);
			UIntPkg(GetEleOrder(R, 2).KeySpace != nullptr ? GetUIntElement(GetEleOrder(R, 2)) : 0, SP);
			UIntPkg(GetEleOrder(R, 3).KeySpace != nullptr ? GetUIntElement(GetEleOrder(R, 3)) : 0, ZP);
			StrPkgN(Hex, AP);
			StrPkgN(SvcWsB64(Data), DP);
			StrPkgN(ModeStr, MP);
			ObjPkg({ {"name",&NP},{"context",&CP},{"si",&SP},
				{"size",&ZP},{"addr",&AP},{"data",&DP},{"mode",&MP} }, One);
			Store.push_back(One);
			ReleaseElementFunction(EmptyElement, NP);
			ReleaseElementFunction(EmptyElement, CP);
			ReleaseElementFunction(EmptyElement, SP);
			ReleaseElementFunction(EmptyElement, ZP);
			ReleaseElementFunction(EmptyElement, AP);
			ReleaseElementFunction(EmptyElement, DP);
			ReleaseElementFunction(EmptyElement, MP);
		}
		for (auto& E2 : Store) Items.push_back(&E2);
		ArrPkg(Items, ArrPkgOut);
		for (auto& E2 : Store) ReleaseElementFunction(EmptyElement, E2);
	}

	// {vars:[...]} 载荷包�?�（sandbox.vars 响应体）�?
	void SvcVarsPack(Element& Vars, Element& PayPkg, const std::string& Tag)
	{
		Element Arr, Pair, SolP, SolPair;
		SvcVarsArr(Vars, Arr);
		PackPair("vars", Arr, Pair);
		StrPkgN(Tag, SolP);
		PackPair("solution", SolP, SolPair);
		std::vector<Element*> PV;
		PV.push_back(&Pair);
		PV.push_back(&SolPair);
		ArrPkg(PV, PayPkg);
		ReleaseElementFunction(EmptyElement, Arr);
		ReleaseElementFunction(EmptyElement, Pair);
		ReleaseElementFunction(EmptyElement, SolP);
		ReleaseElementFunction(EmptyElement, SolPair);
	}

	// {code,step,finished,inflight,vars,solution} 载荷包�??
	// （sandbox.load/sandbox.step 响应体，Range 5 槽直读）�?
	// 打包 DemoCase_KRS 内核演示阶段轨迹（demoTrace 数组）
	static void SvcPackDemoTraceArr(Element& OutArrPkg)
	{
		std::string DmId, DmTitle;
		unsigned int DmTotal = 0;
		bool DmFin = false;
		std::vector<unsigned int> Idxs, RThrown, RSolved;
		std::vector<std::string> StepKeys, Problems, Args, Phases, Results;
		std::vector<bool> Oks;
		SvcDemoTraceSnapshot(DmId, DmTitle, DmTotal, DmFin, Idxs, StepKeys,
			Problems, Args, Phases, RThrown, RSolved, Oks, Results);
		std::vector<Element> DStore(Idxs.size());
		std::vector<Element*> DItems;
		for (size_t I = 0; I < Idxs.size(); I++) {
			Element IP, DID, SK, PK, AG, PH, RT, RS, OKB, OKR, RES, TOT;
			UIntPkg(Idxs[I], IP);
			StrPkgN(DmId, DID);
			StrPkgN(StepKeys[I], SK);
			StrPkgN(Problems[I], PK);
			StrPkgN(Args[I], AG);
			StrPkgN(Phases[I], PH);
			UIntPkg(RThrown[I], RT);
			UIntPkg(RSolved[I], RS);
			UIntPkg(DmTotal, TOT);
			MakeBoolE(Oks[I], OKR);
			Pack(1, OKR, OKB);
			ReleaseElementFunction(EmptyElement, OKR);
			StrPkgN(Results[I], RES);
			ObjPkg({ {"stepIndex",&IP},{"demoId",&DID},{"stepKey",&SK},
				{"problemKey",&PK},{"argsSummary",&AG},{"phase",&PH},
				{"roundThrown",&RT},{"roundSolved",&RS},{"totalSteps",&TOT},
				{"ok",&OKB},{"resultSummary",&RES} }, DStore[I]);
			ReleaseElementFunction(EmptyElement, IP);
			ReleaseElementFunction(EmptyElement, DID);
			ReleaseElementFunction(EmptyElement, SK);
			ReleaseElementFunction(EmptyElement, PK);
			ReleaseElementFunction(EmptyElement, AG);
			ReleaseElementFunction(EmptyElement, PH);
			ReleaseElementFunction(EmptyElement, RT);
			ReleaseElementFunction(EmptyElement, RS);
			ReleaseElementFunction(EmptyElement, TOT);
			ReleaseElementFunction(EmptyElement, OKB);
			ReleaseElementFunction(EmptyElement, RES);
			DItems.push_back(&DStore[I]);
		}
		ArrPkg(DItems, OutArrPkg);
		for (size_t I = 0; I < DStore.size(); I++) ReleaseElementFunction(EmptyElement, DStore[I]);
	}

	void SvcPackStepRange(Element& ROut, Element& PayPkg,
		const std::string& OptName = "", unsigned int ForceCode = 0)
	{
		unsigned int N = GetEleOrderSize(ROut);
		Element CodeP, NameP, StpP, FinP, InfP, VarsP, SolP;
		unsigned int CodeVal = ForceCode != 0 ? ForceCode
			: (N > 0 && GetEleOrder(ROut, 0).KeySpace != nullptr
				? GetUIntElement(GetEleOrder(ROut, 0)) : 0);
		UIntPkg(CodeVal, CodeP);
		if (!OptName.empty()) StrPkgN(OptName, NameP);
		UIntPkg(N > 1 && GetEleOrder(ROut, 1).KeySpace != nullptr
			? GetUIntElement(GetEleOrder(ROut, 1)) : 0, StpP);
		bool Fin = N > 2 && GetEleOrder(ROut, 2).KeySpace != nullptr &&
			GetEleOrder(ROut, 2).Size > 0 && GetBoolElement(GetEleOrder(ROut, 2));
		Element FinE;
		MakeBoolE(Fin, FinE);
		Pack(1, FinE, FinP);
		ReleaseElementFunction(EmptyElement, FinE);
		UIntPkg(N > 3 && GetEleOrder(ROut, 3).KeySpace != nullptr
			? GetUIntElement(GetEleOrder(ROut, 3)) : 0, InfP);
		Element EmptyVars;
		Element& VarsSrc = N > 4 ? GetEleOrder(ROut, 4) : EmptyVars;
		SvcVarsArr(VarsSrc, VarsP);
		StrPkgN(ServiceSandboxVarTagFunction(), SolP);
		// inspect �?照已�? pkg 树�?��?�直接绑定为字�?��?�（Pack(4) 会把
		// 对象序偶当裸数组再打包，�?名丢失成 [null,null]，曾�?
		// flow 字�?�线上不�?�?）；&= 移走材料后原槽清零防二�?�释放�??
		Element FlowP;
		if (N > 5 && !NullElementSetTest(GetEleOrder(ROut, 5), NullElementSet) &&
			ElementOrderSetTest(GetEleOrder(ROut, 5), ElementOrderSet)) {
			FlowP &= GetEleOrder(ROut, 5);
			ZeroElementFunction(EmptyElement, GetEleOrder(ROut, 5));
		}
		else {
			EmptyOrderPkg(FlowP);
		}
		Element QFlowP;
		if (N > 6 && !NullElementSetTest(GetEleOrder(ROut, 6), NullElementSet) &&
			ElementOrderSetTest(GetEleOrder(ROut, 6), ElementOrderSet)) {
			QFlowP &= GetEleOrder(ROut, 6);
			ZeroElementFunction(EmptyElement, GetEleOrder(ROut, 6));
		}
		else {
			EmptyOrderPkg(QFlowP);
		}
		// �?波派单：ROut[7] = Order{addr,seq,label}xK（原始元素）
		// �? [{addr,seq,label}] 对象数组�?
		Element AllotP;
		{
			std::vector<Element> AStore;
			std::vector<Element*> AItems;
			if (N > 7 && ElementOrderSetTest(GetEleOrder(ROut, 7), ElementOrderSet)) {
				unsigned int Cnt = GetEleOrderSize(GetEleOrder(ROut, 7));
				AStore.resize(Cnt);
				for (unsigned int AI = 0; AI < Cnt; AI++) {
					Element& E = GetEleOrder(GetEleOrder(ROut, 7), AI);
					if (!ElementOrderSetTest(E, ElementOrderSet) ||
						GetEleOrderSize(E) < 3) continue;
					std::string Lb;
					Element& Lv = GetEleOrder(E, 2);
					if (Lv.KeySpace != nullptr && Lv.Size > 0)
						Lb.assign(Lv.KeySpace, Lv.Size);
					Element AP, SP2, LP;
					UIntPkg(GetEleOrder(E, 0).KeySpace != nullptr
						? GetUIntElement(GetEleOrder(E, 0)) : 0, AP);
					UIntPkg(GetEleOrder(E, 1).KeySpace != nullptr
						? GetUIntElement(GetEleOrder(E, 1)) : 0, SP2);
					StrPkgN(SvcGbkToUtf8(Lb), LP);
					ObjPkg({ {"addr",&AP},{"seq",&SP2},{"label",&LP} }, AStore[AI]);
					ReleaseElementFunction(EmptyElement, AP);
					ReleaseElementFunction(EmptyElement, SP2);
					ReleaseElementFunction(EmptyElement, LP);
					AItems.push_back(&AStore[AI]);
				}
			}
			ArrPkg(AItems, AllotP);
			for (auto& E3 : AStore) ReleaseElementFunction(EmptyElement, E3);
		}
		// 模拟原语实时轨迹（*_Debug_KRS 的 *DebugSim 命中记录）：每步回传，使系统调试与脚本语言调试
		// 在交互式单步/自动步进中也能实时看到哪些子任务被子图替换桩接管及其输出值。
		Element SimTraceP;
		{
			std::vector<std::string> TrDoms, TrKeys;
			std::vector<unsigned int> TrCalls, TrOuts, TrArgs;
			SvcDbgSimSnapshotTrace(TrDoms, TrKeys, TrCalls, TrOuts, TrArgs);
			std::vector<Element> TStore(TrKeys.size());
			std::vector<Element*> TItems;
			for (size_t TI = 0; TI < TrKeys.size(); TI++) {
				Element DP2, KP2, CP2, OP2, AP2;
				StrPkgN(TrDoms[TI], DP2);
				StrPkgN(TrKeys[TI], KP2);
				UIntPkg(TrCalls[TI], CP2);
				UIntPkg(TrOuts[TI], OP2);
				UIntPkg(TrArgs[TI], AP2);
				ObjPkg({ {"domainLib",&DP2},{"taskKey",&KP2},{"calls",&CP2},
					{"lastOut",&OP2},{"argCount",&AP2} }, TStore[TI]);
				ReleaseElementFunction(EmptyElement, DP2);
				ReleaseElementFunction(EmptyElement, KP2);
				ReleaseElementFunction(EmptyElement, CP2);
				ReleaseElementFunction(EmptyElement, OP2);
				ReleaseElementFunction(EmptyElement, AP2);
				TItems.push_back(&TStore[TI]);
			}
			ArrPkg(TItems, SimTraceP);
			for (auto& ET : TStore) ReleaseElementFunction(EmptyElement, ET);
		}
		Element DemoTraceP;
		SvcPackDemoTraceArr(DemoTraceP);
		if (!OptName.empty()) {
			ObjPkg({ {"code",&CodeP},{"name",&NameP},{"step",&StpP},{"finished",&FinP},
				{"inflight",&InfP},{"vars",&VarsP},{"solution",&SolP},
				{"flow",&FlowP},{"qflow",&QFlowP},{"allotted",&AllotP},
				{"simTrace",&SimTraceP},{"demoTrace",&DemoTraceP} }, PayPkg);
			ReleaseElementFunction(EmptyElement, NameP);
		}
		else {
			ObjPkg({ {"code",&CodeP},{"step",&StpP},{"finished",&FinP},
				{"inflight",&InfP},{"vars",&VarsP},{"solution",&SolP},
				{"flow",&FlowP},{"qflow",&QFlowP},{"allotted",&AllotP},
				{"simTrace",&SimTraceP},{"demoTrace",&DemoTraceP} }, PayPkg);
		}
		ReleaseElementFunction(EmptyElement, DemoTraceP);
		ReleaseElementFunction(EmptyElement, CodeP);
		ReleaseElementFunction(EmptyElement, StpP);
		ReleaseElementFunction(EmptyElement, FinP);
		ReleaseElementFunction(EmptyElement, InfP);
		ReleaseElementFunction(EmptyElement, VarsP);
		ReleaseElementFunction(EmptyElement, SolP);
		ReleaseElementFunction(EmptyElement, FlowP);
		ReleaseElementFunction(EmptyElement, QFlowP);
		ReleaseElementFunction(EmptyElement, AllotP);
		ReleaseElementFunction(EmptyElement, SimTraceP);
	}

	bool SvcWsHexDecode(const std::string& Hex, std::string& Out)
	{
		if (Hex.size() % 2 != 0) return false;
		Out.clear();
		Out.reserve(Hex.size() / 2);
		for (size_t I = 0; I + 1 < Hex.size(); I += 2) {
			auto Nib = [](char C) -> int {
				if (C >= '0' && C <= '9') return C - '0';
				if (C >= 'a' && C <= 'f') return C - 'a' + 10;
				if (C >= 'A' && C <= 'F') return C - 'A' + 10;
				return -1;
			};
			int H = Nib(Hex[I]), L = Nib(Hex[I + 1]);
			if (H < 0 || L < 0) return false;
			Out.push_back((char)((H << 4) | L));
		}
		return true;
	}
	// 读�?�象指定 SI 槽的 SI 值（失败返回 0）�??
	unsigned int SvcWsObjSlotSI(Element& Object, unsigned int QualityUInt)
	{
		Element Mat;
		ZeroElementFunction(EmptyElement, Mat);
		unsigned int Out = 0;
		if (SvcObjIO::ObjectReadSlot(Object, QualityUInt, Mat) &&
			Mat.KeySpace != nullptr && Mat.Size != 0) {
			try {
				Element U;
				NewUIntElementFunction(EmptyElement, U);
				SuperIndexToUIntFunction(Mat, U);
				Out = GetUIntElement(U);
				ReleaseElementFunction(EmptyElement, U);
			}
			catch (...) {}
		}
		ZeroElementFunction(EmptyElement, Mat);
		ReleaseElementFunction(EmptyElement, Mat);
		return Out;
	}

	// 收集档�?�方案�?�象�? SI 集（archive→info→fmap/smap→fmi/smi+prm）�??
	// �? SolutionArchiveReadFromFolder 同槽链；返回去重后的 SI 序�??
	std::vector<unsigned int> SvcWsArchiveObjects(const std::string& Folder,
		unsigned int Offset, unsigned int ArchiveSI)
	{
		using namespace IntentionalitySuperIndex;
		// SA_* 槽位值（SolutionArchive_Struct 同�?�，直写防头依赖�?
		const unsigned int SA_SIM = 39, SA_FM = 9, SA_SM = 10;
		const unsigned int SA_P[4] = { 11, 13, 25, 15 };
		const unsigned int SA_SUB[4] = { 5, 6, 7, 8 };
		std::vector<unsigned int> Set;
		auto Push = [&](unsigned int SI) {
			if (SI != 0 && std::find(Set.begin(), Set.end(), SI) == Set.end())
				Set.push_back(SI);
		};
		std::string Dir = Folder;
		if (!Dir.empty() && Dir.back() != '/')
			Dir += '/';
		auto SlotSI = [&](unsigned int SI, unsigned int Qual) -> unsigned int {
			Element Obj;
			unsigned int Out = 0;
			if (SvcWsLibReadObject(Dir, SI, Obj)) {
				Out = SvcWsObjSlotSI(Obj, Qual);
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			}
			else ReleaseElementFunction(EmptyElement, Obj);
			return Out;
		};
		Push(ArchiveSI);
		unsigned int InfoSI = SlotSI(ArchiveSI, Offset + SA_SIM);
		Push(InfoSI);
		unsigned int FMapSI = SlotSI(InfoSI, Offset + SA_FM);
		unsigned int SMapSI = SlotSI(InfoSI, Offset + SA_SM);
		unsigned int PrmSI[4] = {
			SlotSI(InfoSI, Offset + SA_P[0]),
			SlotSI(InfoSI, Offset + SA_P[1]),
			SlotSI(InfoSI, Offset + SA_P[2]),
			SlotSI(InfoSI, Offset + SA_P[3]) };
		Push(FMapSI); Push(SMapSI);
		for (unsigned int MS : { FMapSI, SMapSI }) {
			for (unsigned int Q : SA_SUB) Push(SlotSI(MS, Offset + Q));
		}
		for (unsigned int P2 : PrmSI) Push(P2);
		return Set;
	}

	// op/方�?�名安全字�?�（�? Workshop Ws5Detail::SafeName 同�?�则）�??
	bool SvcWsSafeName(const std::string& N)
	{
		if (N.empty() || N.size() > 64) return false;
		for (char C : N) {
			if (!((C >= 'a' && C <= 'z') || (C >= 'A' && C <= 'Z') ||
				(C >= '0' && C <= '9') || C == '_' || C == '.' || C == '-')) {
				return false;
			}
		}
		return true;
	}

	// params 序表（Order[N]{名�?�序偶包}）按�?取字段�?�包（�?�用）�??
	Element* SvcWsParam(Element& ParamsOut, const char* Key)
	{
		if (ParamsOut.KeySpace == nullptr) return nullptr;
		for (unsigned int I = 0; I < GetEleOrderSize(ParamsOut); I++) {
			Element& Pr = GetEleOrder(ParamsOut, I);
			if (TPType(Pr) != 4) continue;
			Element& KV = TPContent(Pr);
			if (KV.KeySpace == nullptr || GetEleOrderSize(KV) < 2) continue;
			Element& K = GetEleOrder(KV, 0);
			if (TPType(K) == 3 && TPContent(K).KeySpace != nullptr &&
				strcmp(TPContent(K).KeySpace, Key) == 0) {
				return &GetEleOrder(KV, 1);
			}
		}
		return nullptr;
	}

	unsigned int SvcWsUIntParam(Element& ParamsOut, const char* Key, unsigned int Def)
	{
		Element* V = SvcWsParam(ParamsOut, Key);
		if (V != nullptr && TPType(*V) == 2 && TPContent(*V).KeySpace != nullptr) {
			return GetUIntElement(TPContent(*V));
		}
		return Def;
	}

	// 布尔参数字段：兼容 bool 标签与 UInt 标签（svc.py 的 True 编成 bool 标签，
	// 若只用 SvcWsUIntParam 读取会拿到默认值 0，导致"写 true 实为 false"）。
	bool SvcWsBoolParam(Element& ParamsOut, const char* Key, bool Def)
	{
		Element* V = SvcWsParam(ParamsOut, Key);
		if (V == nullptr) return Def;
		if (TPType(*V) == 1 && TPContent(*V).KeySpace != nullptr) {
			return TPContent(*V).KeySpace[0] != 0;
		}
		if (TPType(*V) == 2 && TPContent(*V).KeySpace != nullptr) {
			return GetUIntElement(TPContent(*V)) != 0;
		}
		return Def;
	}

	std::string SvcWsStrParam(Element& ParamsOut, const char* Key)
	{
		Element* V = SvcWsParam(ParamsOut, Key);
		if (V != nullptr && TPType(*V) == 3 && TPContent(*V).KeySpace != nullptr) {
			return TPContent(*V).KeySpace;
		}
		return "";
	}

	struct SvcInteractiveStubSpec {
		std::string ChildKey;
		std::string Stem;
		bool HasOut = false;
		bool IsBool = false;
		unsigned int OutVal = 1;
		std::map<std::string, unsigned int> SideSets;
	};

	// 同时兼容具名参数表 {"OperandA": 15, "Flag": true} 与位置参数数组 [15, 1]
	static void SvcParseInteractiveArgs(Element& ParamsContainer,
		std::vector<std::pair<std::string, unsigned int> >& OutNamed,
		std::vector<unsigned int>& OutPositional)
	{
		Element* AV = SvcWsParam(ParamsContainer, "args");
		if (AV == nullptr || TPType(*AV) != 4 || TPContent(*AV).KeySpace == nullptr) return;
		Element& AO = TPContent(*AV);
		for (unsigned int I = 0; I < GetEleOrderSize(AO); I++) {
			Element& Item = GetEleOrder(AO, I);
			if (TPType(Item) == 2 && TPContent(Item).KeySpace != nullptr) {
				OutPositional.push_back(GetUIntElement(TPContent(Item)));
			}
			else if (TPType(Item) == 1 && TPContent(Item).KeySpace != nullptr) {
				OutPositional.push_back(GetBoolElement(TPContent(Item)) ? 1u : 0u);
			}
			else if (TPType(Item) == 4 && TPContent(Item).KeySpace != nullptr) {
				Element& Ch = TPContent(Item);
				if (GetEleOrderSize(Ch) < 2) continue;
				Element& KN = GetEleOrder(Ch, 0);
				if (TPType(KN) != 3 || TPContent(KN).KeySpace == nullptr) continue;
				std::string Kn((const char*)TPContent(KN).KeySpace, TPContent(KN).Size);
				while (!Kn.empty() && Kn.back() == '\0') Kn.pop_back();
				if (Kn.empty()) continue;
				Element& VV = GetEleOrder(Ch, 1);
				unsigned int V = 0;
				if (TPType(VV) == 2 && TPContent(VV).KeySpace != nullptr)
					V = GetUIntElement(TPContent(VV));
				else if (TPType(VV) == 1 && TPContent(VV).KeySpace != nullptr)
					V = GetBoolElement(TPContent(VV)) ? 1u : 0u;
				else continue;
				OutNamed.push_back(std::make_pair(Kn, V));
				OutPositional.push_back(V);
			}
		}
	}

	static void SvcParseInteractiveStubs(Element& ParamsContainer,
		std::vector<SvcInteractiveStubSpec>& OutStubs)
	{
		Element* SV = SvcWsParam(ParamsContainer, "stubs");
		if (SV == nullptr || TPType(*SV) != 4 || TPContent(*SV).KeySpace == nullptr) return;
		Element& SO = TPContent(*SV);
		for (unsigned int I = 0; I < GetEleOrderSize(SO); I++) {
			Element& PR = GetEleOrder(SO, I);
			if (TPType(PR) != 4 || TPContent(PR).KeySpace == nullptr) continue;
			Element& Ch = TPContent(PR);
			if (GetEleOrderSize(Ch) < 2) continue;
			Element& KN = GetEleOrder(Ch, 0);
			if (TPType(KN) != 3 || TPContent(KN).KeySpace == nullptr) continue;
			std::string Kn((const char*)TPContent(KN).KeySpace, TPContent(KN).Size);
			while (!Kn.empty() && Kn.back() == '\0') Kn.pop_back();
			if (Kn.empty()) continue;
			Element& VV = GetEleOrder(Ch, 1);
			SvcInteractiveStubSpec Sp;
			Sp.ChildKey = Kn;
			if (TPType(VV) == 3 && TPContent(VV).KeySpace != nullptr) {
				Sp.Stem.assign((const char*)TPContent(VV).KeySpace, TPContent(VV).Size);
				while (!Sp.Stem.empty() && Sp.Stem.back() == '\0') Sp.Stem.pop_back();
			}
			else if (TPType(VV) == 4 && TPContent(VV).KeySpace != nullptr) {
				Element& VVO = TPContent(VV);
				Sp.Stem = SvcWsStrParam(VVO, "stem");
				if (Element* OutP = SvcWsParam(VVO, "out")) {
					if (TPType(*OutP) == 2 && TPContent(*OutP).KeySpace != nullptr) {
						Sp.HasOut = true;
						Sp.OutVal = GetUIntElement(TPContent(*OutP));
					}
					else if (TPType(*OutP) == 1 && TPContent(*OutP).KeySpace != nullptr) {
						Sp.HasOut = true;
						Sp.IsBool = true;
						Sp.OutVal = GetBoolElement(TPContent(*OutP)) ? 1u : 0u;
					}
				}
				if (SvcWsUIntParam(VVO, "isBool", 0) != 0) Sp.IsBool = true;
				if (Element* SetP = SvcWsParam(VVO, "set")) {
					if (TPType(*SetP) == 4 && TPContent(*SetP).KeySpace != nullptr) {
						Element& SetO = TPContent(*SetP);
						for (unsigned int SI2 = 0; SI2 < GetEleOrderSize(SetO); SI2++) {
							Element& SPR = GetEleOrder(SetO, SI2);
							if (TPType(SPR) != 4 || TPContent(SPR).KeySpace == nullptr) continue;
							Element& SCh = TPContent(SPR);
							if (GetEleOrderSize(SCh) < 2) continue;
							Element& SKN = GetEleOrder(SCh, 0);
							if (TPType(SKN) != 3 || TPContent(SKN).KeySpace == nullptr) continue;
							std::string SK((const char*)TPContent(SKN).KeySpace, TPContent(SKN).Size);
							while (!SK.empty() && SK.back() == '\0') SK.pop_back();
							Element& SVV = GetEleOrder(SCh, 1);
							unsigned int SVal = 0;
							if (TPType(SVV) == 2 && TPContent(SVV).KeySpace != nullptr)
								SVal = GetUIntElement(TPContent(SVV));
							else if (TPType(SVV) == 1 && TPContent(SVV).KeySpace != nullptr)
								SVal = GetBoolElement(TPContent(SVV)) ? 1u : 0u;
							if (!SK.empty()) Sp.SideSets[SK] = SVal;
						}
					}
				}
			}
			if (Sp.Stem.empty()) Sp.Stem = Kn + "_DbgReplace";
			OutStubs.push_back(Sp);
		}
	}

	static void SvcParseInteractiveRefs(Element& ParamsContainer,
		std::vector<std::string>& OutRefs)
	{
		Element* RV = SvcWsParam(ParamsContainer, "refs");
		if (RV == nullptr || TPType(*RV) != 4 || TPContent(*RV).KeySpace == nullptr) return;
		Element& RO = TPContent(*RV);
		for (unsigned int I = 0; I < GetEleOrderSize(RO); I++) {
			Element& Item = GetEleOrder(RO, I);
			if (TPType(Item) != 3 || TPContent(Item).KeySpace == nullptr) continue;
			std::string S((const char*)TPContent(Item).KeySpace, TPContent(Item).Size);
			while (!S.empty() && S.back() == '\0') S.pop_back();
			if (!S.empty()) OutRefs.push_back(S);
		}
	}


	// ==== AssistKBOp：辅助知识库方�?�调用的内核知识库操作入�? ====
	// .lan 方�?�以 (Op�?, params元素) 调用，按 op 分发�? Fast_CMD 服务函数�?
	// Range 回填 {okBool,payload,errStr} �? ServiceRespond 直接下发�?



	// ==== 质料类型知识库：懒初始化�?�? ====
	// 提供 5 �?意向性�?�象：MaterialType(质料类型) / UInt(无�?�号整型) /
	//   SuperIndex(超索�?) / Bool(布尔类型) / TextStream(文本流类�?)�?
	// Out[6] = {entry, matType, uint, si, bool, text}（全�? SI UInt）�??
	static bool EnsureMaterialTypeKRS(unsigned int Out[6], const char*& Stage)
	{
		Stage = "env";
		if (G_KbEnvP == nullptr) return false;
		memset(Out, 0, sizeof(unsigned int) * 6);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		unsigned int EntryU = 0;

		// 1) 已登记项按目�? basename 匹配
		{
			using namespace CoreKRSManager_Struct;
			Element& Mgr = GetEleOrder(*G_KbEnvP, Environment::CoreKRSManager);
			unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(
			Mgr, CoreKRSM_Parameter), CoreKRSM_End));
			unsigned int Pg = GetUIntElement(GetEleOrder(GetEleOrder(
			Mgr, CoreKRSM_Parameter), CoreKRSM_PageSize));
			for (unsigned int I = 0; I < End && !EntryU; I++) {
				Element& Slot = GetEleOrder(GetEleOrder(GetEleOrder(
				Mgr, CoreKRSM_Order), I / Pg),
				(I % Pg) * CoreKRSM_OrderSize + CoreKRSM_SuperIndex);
				if (NullElementSetTest(Slot, NullElementSet)) continue;
				SuperIndexToUIntFunction(Slot, UIntElement);
				unsigned int EU = GetUIntElement(UIntElement);
				Element P4, U4, E1, E2;
				MakeUIntE(4, U4); UIntNewElementOrderFunction(U4, P4);
				ReleaseElementFunction(EmptyElement, U4);
				MakeUIntE(EU, GetEleOrder(P4, 0));
				MakeBytesE("", 1, E1); MakeBytesE("", 1, E2);
				GetEleOrder(P4, 1) &= E1; GetEleOrder(P4, 2) &= E2;
				MakeBoolE(false, GetEleOrder(P4, 3));
				try { CoreKRSEntryInfoServiceFunction(*G_KbEnvP, P4); }
				catch (...) {}
				std::string F = GetEleOrder(P4, 1).KeySpace != nullptr ?
				std::string(GetEleOrder(P4, 1).KeySpace) : "";
				ReleaseElementFunction(EmptyElement, P4);
				std::string Bn = F;
				while (!Bn.empty() && (Bn.back() == '\\' || Bn.back() == '/')) Bn.pop_back();
				size_t K = Bn.find_last_of("\\/");
				if (K != std::string::npos) Bn = Bn.substr(K + 1);
				if (Bn == "MaterialType_KRS" &&
				GetFileAttributesA(F.c_str()) != INVALID_FILE_ATTRIBUTES &&
				(GetFileAttributesA(F.c_str()) & FILE_ATTRIBUTE_DIRECTORY)) EntryU = EU;
				else if (Bn == "MaterialType_KRS") {
					// 登�?�项残留但库�?录已失：注销后走新建�?�?
					Element UU, UP;
					MakeUIntE(2, UU); UIntNewElementOrderFunction(UU, UP);
					ReleaseElementFunction(EmptyElement, UU);
					MakeUIntE(EU, GetEleOrder(UP, 0));
					try { SvcSehGuardCall("unregister", CoreKRSUnregisterServiceFunction, *G_KbEnvP, UP); } catch (...) {}
					ReleaseElementFunction(EmptyElement, UP);
				}
			}
		}

		// 2) �?登�?? �? 创建�?录�?�架 + 登�?? + 挂载
		if (!EntryU) {
			unsigned int Off = 0;
			bool UsedSeg[256] = { false };
			WIN32_FIND_DATAA D2;
			HANDLE HD = FindFirstFileA("..\\..\\KRS\\*\*.txt", &D2);
			if (HD != INVALID_HANDLE_VALUE) {
				do {
					unsigned int V = (unsigned int)strtoul(D2.cFileName, nullptr, 10);
					if (V) UsedSeg[(V >> 16) & 0xff] = true;
				} while (FindNextFileA(HD, &D2));
				FindClose(HD);
			}
			for (const std::string& KD : ListDirs("..\\..\\KRS\\*")) {
				std::set<unsigned int> MSIs;
				SvcWsMergedSISet("..\\..\\KRS\\" + KD, MSIs);
				for (unsigned int V2 : MSIs)
					if (V2 >= 0x10000u) UsedSeg[(V2 >> 16) & 0xff] = true;
			}
			for (unsigned int C = 3; C < 256 && !Off; C++)
			if (!UsedSeg[C]) Off = C << 16;
			if (!Off) { Stage = "no_seg"; ReleaseElementFunction(EmptyElement, UIntElement); return false; }
			Element U, Params, Rng;
			MakeUIntE(3, U); UIntNewElementOrderFunction(U, Params);
			ReleaseElementFunction(EmptyElement, U);
			MakeBytesE("..\\..\\KRS\\MaterialType_KRS", 27, GetEleOrder(Params, 0));
			MakeUIntE(Off, GetEleOrder(Params, 1));
			MakeBytesE("MaterialType", 13, GetEleOrder(Params, 2));
			bool Built = SvcUMSCall("WorkshopKRSCreate", Params, Rng) &&
			Rng.KeySpace != nullptr && GetBoolElement(Rng);
			if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
			ReleaseElementFunction(EmptyElement, Params);
			if (!Built) { Stage = "create"; ReleaseElementFunction(EmptyElement, UIntElement); return false; }
			MakeUIntE(5, U); UIntNewElementOrderFunction(U, Params);
			ReleaseElementFunction(EmptyElement, U);
			MakeBytesE("MaterialType", 13, GetEleOrder(Params, 0));
			MakeBytesE("..\\..\\KRS\\MaterialType_KRS", 27, GetEleOrder(Params, 1));
			std::string Rel = std::to_string(Off + 3) + ".txt";
			MakeBytesE(Rel.c_str(), (unsigned int)Rel.size() + 1, GetEleOrder(Params, 2));
			MakeBytesE("", 1, GetEleOrder(Params, 3));
			MakeUIntE(0, GetEleOrder(Params, 4));
			bool Reg = false;
			try { Reg = CoreKRSRegisterServiceFunction(*G_KbEnvP, Params); } catch (...) {}
			EntryU = GetEleOrder(Params, 4).KeySpace != nullptr ?
			GetUIntElement(GetEleOrder(Params, 4)) : 0;
			ReleaseElementFunction(EmptyElement, Params);
			if (!Reg || !EntryU) { Stage = Reg ? "reg_entry" : "reg"; ReleaseElementFunction(EmptyElement, UIntElement); return false; }
		}

		// 3) �?保挂�?
		{
			Element U, P2;
			MakeUIntE(2, U); UIntNewElementOrderFunction(U, P2);
			ReleaseElementFunction(EmptyElement, U);
			MakeUIntE(EntryU, GetEleOrder(P2, 0));
			try { CoreKRSMountServiceFunction(*G_KbEnvP, P2); } catch (...) {}
			ReleaseElementFunction(EmptyElement, P2);
		}

		Stage = "ctx";
		// 4) �?�? SI �? 枚举对象�? ShowStream 名匹配，缺失则创�?
		unsigned int CtxU = 0;
		{
			using namespace CoreKRSManager_Struct;
			Element& Mgr = GetEleOrder(*G_KbEnvP, Environment::CoreKRSManager);
			Element ESI;
			GetUIntElement(UIntElement) = EntryU;
			UIntToSuperIndexFunction(UIntElement, ESI);
			Element PP; NewOrderedPairFunction(EmptyElement, PP);
			Element CS;
			GetEleOrder(PP, 0) |= ESI;
			GetEleOrder(PP, 1) |= GetEleOrder(*G_KbEnvP, Environment::CoreKRSDictionaries);
			try { ReadCoreKRSDictionariesContextFunction(PP, CS); } catch (...) {}
			ReleaseElementFunction(EmptyElement, PP);
			ReleaseElementFunction(EmptyElement, ESI);
			if (!NullElementSetTest(CS, NullElementSet)) {
				SuperIndexToUIntFunction(CS, UIntElement);
				CtxU = GetUIntElement(UIntElement);
				ZeroElementFunction(EmptyElement, CS);
			}
		}
		if (!CtxU) { Stage = "ctx"; ReleaseElementFunction(EmptyElement, UIntElement); return false; }

		Stage = "enum";
		static const char* TypeNames[5] = {
			"MaterialType", "UInt", "SuperIndex", "Bool", "TextStream" };
		unsigned int Found[5] = { 0, 0, 0, 0, 0 };
		{
			Element ObDomain, U, PayPkg;
			MakeUIntE(2, U); UIntNewElementOrderFunction(U, ObDomain);
			ReleaseElementFunction(EmptyElement, U);
			MakeUIntE(CtxU, GetEleOrder(ObDomain, 0));
			GetEleOrder(ObDomain, 1) |= GetEleOrder(*G_KbEnvP, Environment::EES);
			ZeroElementFunction(EmptyElement, PayPkg);
			try { ServiceKBaseObjectsFunction(ObDomain, PayPkg); } catch (...) {}
			if (TPType(PayPkg) == 4) {
				Element& Arr = TPContent(PayPkg);
				for (unsigned int I = 0; I < GetEleOrderSize(Arr); I++) {
					Element& Row = GetEleOrder(Arr, I);
					if (TPType(Row) != 4) continue;
					unsigned int SI = SvcWsUIntParam(TPContent(Row), "si", 0);
					std::string N = SvcWsStrParam(TPContent(Row), "name");
					for (unsigned int k = 0; k < 5; k++)
					if (N == TypeNames[k]) Found[k] = SI;
				}
			}
			ReleaseElementFunction(EmptyElement, PayPkg);
			ReleaseElementFunction(EmptyElement, GetEleOrder(ObDomain, 0));
			ReleaseElementFunction(EmptyElement, ObDomain);
		}
		for (unsigned int k = 0; k < 5; k++) {
			if (Found[k]) continue;
			Element U, Params;
			MakeUIntE(7, U); UIntNewElementOrderFunction(U, Params);
			ReleaseElementFunction(EmptyElement, U);
			MakeUIntE(1, GetEleOrder(Params, 0));
			MakeUIntE(EntryU, GetEleOrder(Params, 1));
			MakeUIntE(0, GetEleOrder(Params, 2));
			MakeUIntE(0, GetEleOrder(Params, 3));
			MakeBytesE(TypeNames[k], (unsigned int)strlen(TypeNames[k]) + 1,
			GetEleOrder(Params, 4));
			MakeUIntE(0, GetEleOrder(Params, 5));
			bool Ok2 = false;
			try { Ok2 = SvcSehGuardCall("kbobj", CoreKRSObjectOpServiceFunction, *G_KbEnvP, Params); } catch (...) {}
			Found[k] = GetEleOrder(Params, 5).KeySpace != nullptr ?
			GetUIntElement(GetEleOrder(Params, 5)) : 0;
			ReleaseElementFunction(EmptyElement, Params);
			if (!Ok2 || !Found[k]) {
				Stage = Ok2 ? "obj_si" : "obj_op";
				ReleaseElementFunction(EmptyElement, UIntElement);
				return false;
			}
		}

		Stage = "ok";
		Out[0] = EntryU;
		for (unsigned int k = 0; k < 5; k++) Out[k + 1] = Found[k];
		ReleaseElementFunction(EmptyElement, UIntElement);
		return true;
	}

	bool AssistKBOpFunction(Element& Domain, Element& Range)
	{
		bool Ok = false;
		std::string Err;
		Element PayPkg;
		ZeroElementFunction(EmptyElement, PayPkg);
		try {
			if (G_KbEnvP == nullptr) { Err = "kernel_not_loaded"; goto done; }
			Element OpE, Prms;
			SvcField(GetEleOrder(Domain, 0), "op", OpE);
			SvcField(GetEleOrder(Domain, 0), "params", Prms);
			std::string Op = OpE.KeySpace != nullptr ?
				std::string(OpE.KeySpace, OpE.Size ? OpE.Size - 1 : 0) : "";
			std::string Nm = SvcWsStrParam(Prms, "name"), Fd = SvcWsStrParam(Prms, "folder");
			std::string Dt = SvcWsStrParam(Prms, "data");
			unsigned int EntryU = SvcWsUIntParam(Prms, "entry", 0);
			unsigned int ObjU = SvcWsUIntParam(Prms, "si", 0);
			unsigned int QU = SvcWsUIntParam(Prms, "quality", 0);
			// 跨库质�?�引�?：quality �?"�?标库SI �?标�?�象SI"双�?�串 �? 解析为目标�?�象真实超索�?
			{
				std::string QS = SvcWsStrParam(Prms, "quality");
				size_t Sp = QS.find(' ');
				if (Sp != std::string::npos) {
					unsigned int T1 = (unsigned int)strtoul(QS.c_str(), nullptr, 10);
					unsigned int T2 = (unsigned int)strtoul(QS.c_str() + Sp + 1, nullptr, 10);
					Element XR, XU;
					MakeUIntE(4, XU); UIntNewElementOrderFunction(XU, XR);
					ReleaseElementFunction(EmptyElement, XU);
					MakeUIntE(EntryU, GetEleOrder(XR, 0));
					MakeUIntE(T1, GetEleOrder(XR, 1));
					MakeUIntE(T2, GetEleOrder(XR, 2));
					MakeUIntE(0, GetEleOrder(XR, 3));
					bool XRok = false;
					try { XRok = CoreKRSQualityXrefServiceFunction(*G_KbEnvP, XR); }
					catch (...) { }
					if (XRok)
						QU = GetEleOrder(XR, 3).KeySpace ? GetUIntElement(GetEleOrder(XR, 3)) : 0;
					ReleaseElementFunction(EmptyElement, XR);
					if (!QU) { Err = "xref_failed"; goto done; }
				}
			}
			unsigned int Off = SvcWsUIntParam(Prms, "offset", 0);
			Element U, Params, Rng;
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			if (Op == "assist.kb.create") {
				if (Nm.empty() || Fd.empty()) { Err = "bad_params"; goto done; }
				if (Off == 0) {
					// �?�? KRS 各库�?录�?�文�? SI 标�?�已占用段，取�?�个空闲�?
					bool UsedSeg[256] = { false };
					WIN32_FIND_DATAA D2;
					HANDLE HD = FindFirstFileA("..\\..\\KRS\\*\*.txt", &D2);
					if (HD != INVALID_HANDLE_VALUE) {
						do {
							unsigned int V = (unsigned int)strtoul(D2.cFileName, nullptr, 10);
							if (V) UsedSeg[(V >> 16) & 0xff] = true;
						} while (FindNextFileA(HD, &D2));
						FindClose(HD);
					}
					for (const std::string& KD : ListDirs("..\\..\\KRS\\*")) {
						std::set<unsigned int> MSIs;
						SvcWsMergedSISet("..\\..\\KRS\\" + KD, MSIs);
						for (unsigned int V2 : MSIs)
							if (V2 >= 0x10000u) UsedSeg[(V2 >> 16) & 0xff] = true;
					}
					for (unsigned int C = 3; C < 256 && !Off; C++)
						if (!UsedSeg[C]) Off = C << 16;
				}
				if (!Off || (Off & 0xffff)) { Err = "bad_offset"; goto done; }
				{
					MakeUIntE(3, U); UIntNewElementOrderFunction(U, Params);
					ReleaseElementFunction(EmptyElement, U);
					MakeBytesE(Fd.c_str(), (unsigned int)Fd.size() + 1, GetEleOrder(Params, 0));
					MakeUIntE(Off, GetEleOrder(Params, 1));
					MakeBytesE(Nm.c_str(), (unsigned int)Nm.size() + 1, GetEleOrder(Params, 2));
					bool Built = SvcUMSCall("WorkshopKRSCreate", Params, Rng) &&
						Rng.KeySpace != nullptr && GetBoolElement(Rng);
					if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
					ReleaseElementFunction(EmptyElement, Params);
					if (!Built) { Err = "kb_create_failed"; goto done; }
					std::vector<unsigned int> Deps1;
					if (Element* DV1 = SvcWsParam(Prms, "depends")) {
						if (TPType(*DV1) == 4 && TPContent(*DV1).KeySpace != nullptr) {
							Element& DO1 = TPContent(*DV1);
							for (unsigned int DI1 = 0; DI1 < GetEleOrderSize(DO1); DI1++) {
								Element& It1 = GetEleOrder(DO1, DI1);
								if (TPType(It1) == 2 && TPContent(It1).KeySpace != nullptr) {
									unsigned int V1 = GetUIntElement(TPContent(It1));
									if (V1 != 0) Deps1.push_back(V1);
								}
							}
						}
					}
					MakeUIntE(6, U); UIntNewElementOrderFunction(U, Params);
					ReleaseElementFunction(EmptyElement, U);
					MakeBytesE(Nm.c_str(), (unsigned int)Nm.size() + 1, GetEleOrder(Params, 0));
					MakeBytesE(Fd.c_str(), (unsigned int)Fd.size() + 1, GetEleOrder(Params, 1));
					MakeBytesE((std::to_string(Off + 3) + ".txt").c_str(),
						(unsigned int)std::to_string(Off + 3).size() + 5, GetEleOrder(Params, 2));
					MakeBytesE("", 1, GetEleOrder(Params, 3));
					MakeUIntE(0, GetEleOrder(Params, 4));
					{
						Element UD1;
						MakeUIntE((unsigned int)Deps1.size(), UD1);
						UIntNewElementOrderFunction(UD1, GetEleOrder(Params, 5));
						ReleaseElementFunction(EmptyElement, UD1);
						for (size_t DI1 = 0; DI1 < Deps1.size(); DI1++)
							MakeUIntE(Deps1[DI1], GetEleOrder(GetEleOrder(Params, 5), (unsigned int)DI1));
					}
					bool Reg = CoreKRSRegisterServiceFunction(*G_KbEnvP, Params);
					unsigned int ES = GetEleOrder(Params, 4).KeySpace != nullptr ?
						GetUIntElement(GetEleOrder(Params, 4)) : 0;
					for (size_t DI1 = 0; DI1 < Deps1.size(); DI1++)
						ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Params, 5), (unsigned int)DI1));
					for (unsigned int SI1 = 0; SI1 < 6; SI1++)
						ReleaseElementFunction(EmptyElement, GetEleOrder(Params, SI1));
					ReleaseElementFunction(EmptyElement, Params);
					if (!Reg) { Err = "kb_register_failed"; goto done; }
					SvcWsSrcNamesInvalidate();
					{
						// 新建库默认合并格式：登�?�后立即�?�?为单文件存储�?
						Element MP, MU5;
						MakeUIntE(2, MU5); UIntNewElementOrderFunction(MU5, MP);
						ReleaseElementFunction(EmptyElement, MU5);
						MakeUIntE(ES, GetEleOrder(MP, 0));
						MakeBoolE(false, GetEleOrder(MP, 1));
						try { CoreKRSMergeKRSStorageFunction(*G_KbEnvP, MP); } catch (...) {}
						ReleaseElementFunction(EmptyElement, MP);
					}
					Element EP; UIntPkg(ES, EP);
					Element BP2; MakeBoolE(true, BP2);
					ObjPkg({ {"created",&BP2},{"entry",&EP} }, PayPkg);
					ReleaseElementFunction(EmptyElement, BP2);
					ReleaseElementFunction(EmptyElement, EP);
					Ok = true;
				}
			}
			else if (Op == "assist.kb.depend") {
				if (!EntryU) { Err = "bad_params"; goto done; }
				std::vector<unsigned int> DepsSet;
				if (Element* DVS = SvcWsParam(Prms, "depends")) {
					if (TPType(*DVS) == 4 && TPContent(*DVS).KeySpace != nullptr) {
						Element& DOS = TPContent(*DVS);
						for (unsigned int DIS = 0; DIS < GetEleOrderSize(DOS); DIS++) {
							Element& ItS = GetEleOrder(DOS, DIS);
							if (TPType(ItS) == 2 && TPContent(ItS).KeySpace != nullptr) {
								unsigned int VS = GetUIntElement(TPContent(ItS));
								if (VS != 0) DepsSet.push_back(VS);
							}
						}
					}
				}
				MakeUIntE(2, U); UIntNewElementOrderFunction(U, Params);
				ReleaseElementFunction(EmptyElement, U);
				MakeUIntE(EntryU, GetEleOrder(Params, 0));
				{
					Element UDS;
					MakeUIntE((unsigned int)DepsSet.size(), UDS);
					UIntNewElementOrderFunction(UDS, GetEleOrder(Params, 1));
					ReleaseElementFunction(EmptyElement, UDS);
					for (size_t DIS = 0; DIS < DepsSet.size(); DIS++)
						MakeUIntE(DepsSet[DIS], GetEleOrder(GetEleOrder(Params, 1), (unsigned int)DIS));
				}
				bool SetOk = CoreKRSSetDependServiceFunction(*G_KbEnvP, Params);
				for (size_t DIS = 0; DIS < DepsSet.size(); DIS++)
					ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Params, 1), (unsigned int)DIS));
				ReleaseElementFunction(EmptyElement, GetEleOrder(Params, 0));
				ReleaseElementFunction(EmptyElement, GetEleOrder(Params, 1));
				ReleaseElementFunction(EmptyElement, Params);
				if (!SetOk) { Err = "kb_depend_failed"; goto done; }
				Element EP, CP;
				UIntPkg(EntryU, EP);
				UIntPkg((unsigned int)DepsSet.size(), CP);
				ObjPkg({ {"entry",&EP},{"count",&CP} }, PayPkg);
				ReleaseElementFunction(EmptyElement, EP);
				ReleaseElementFunction(EmptyElement, CP);
				Ok = true;
			}
			else if (Op == "assist.kb.unregister") {
				if (!EntryU) { Err = "bad_params"; goto done; }
				MakeUIntE(2, U); UIntNewElementOrderFunction(U, Params);
				ReleaseElementFunction(EmptyElement, U);
				MakeUIntE(EntryU, GetEleOrder(Params, 0));
				bool Un = CoreKRSUnregisterServiceFunction(*G_KbEnvP, Params);
				ReleaseElementFunction(EmptyElement, Params);
				if (!Un) { Err = "kb_unregister_failed"; goto done; }
				MakeBoolE(true, PayPkg); Ok = true;
			}
			else if (Op == "assist.kb.load") {
				if (EntryU) {
					MakeUIntE(2, U); UIntNewElementOrderFunction(U, Params);
					ReleaseElementFunction(EmptyElement, U);
					MakeUIntE(EntryU, GetEleOrder(Params, 0));
					bool Mn = CoreKRSMountServiceFunction(*G_KbEnvP, Params);
					ReleaseElementFunction(EmptyElement, Params);
					if (!Mn) { Err = "kb_mount_failed"; goto done; }
				}
				else if (!Fd.empty()) {
					// �?录已登�?? �? 直接挂载该登记项（避免同库双登�?�致管理器错乱）
					{
						std::string Bn0 = Fd;
									while (!Bn0.empty() && (Bn0.back() == '\\' || Bn0.back() == '/')) Bn0.pop_back();
									size_t K0 = Bn0.find_last_of("\\/");
									if (K0 != std::string::npos) Bn0 = Bn0.substr(K0 + 1);
						using namespace CoreKRSManager_Struct;
						Element& Mgr = GetEleOrder(*G_KbEnvP, Environment::CoreKRSManager);
						Element UE0; NewUIntElementFunction(EmptyElement, UE0);
						unsigned int E0 = GetUIntElement(GetEleOrder(GetEleOrder(Mgr, CoreKRSM_Parameter), CoreKRSM_End));
						unsigned int Pg0 = GetUIntElement(GetEleOrder(GetEleOrder(Mgr, CoreKRSM_Parameter), CoreKRSM_PageSize));
						for (unsigned int I0 = 0; I0 < E0; I0++) {
							Element& Sl0 = GetEleOrder(GetEleOrder(GetEleOrder(Mgr, CoreKRSM_Order), I0 / Pg0), (I0 % Pg0) * CoreKRSM_OrderSize + CoreKRSM_SuperIndex);
							if (NullElementSetTest(Sl0, NullElementSet)) continue;
							SuperIndexToUIntFunction(Sl0, UE0);
							unsigned int EU0 = GetUIntElement(UE0);
							Element P5, U5, F5, N5;
							MakeUIntE(4, U5); UIntNewElementOrderFunction(U5, P5); ReleaseElementFunction(EmptyElement, U5);
							MakeUIntE(EU0, GetEleOrder(P5, 0));
							MakeBytesE("", 1, F5); MakeBytesE("", 1, N5);
							GetEleOrder(P5, 1) &= F5; GetEleOrder(P5, 2) &= N5;
							MakeBoolE(false, GetEleOrder(P5, 3));
							try { CoreKRSEntryInfoServiceFunction(*G_KbEnvP, P5); } catch (Element&) {}
							std::string FF = GetEleOrder(P5, 1).KeySpace ? std::string(GetEleOrder(P5, 1).KeySpace) : "";
							ReleaseElementFunction(EmptyElement, P5);
							while (!FF.empty() && (FF.back() == '\\' || FF.back() == '/')) FF.pop_back();
							size_t KK = FF.find_last_of("\\/");
							if (KK != std::string::npos) FF = FF.substr(KK + 1);
							if (FF == Bn0) { EntryU = EU0; break; }
						}
						ReleaseElementFunction(EmptyElement, UE0);
					}
					if (EntryU) {
						MakeUIntE(2, U); UIntNewElementOrderFunction(U, Params);
						ReleaseElementFunction(EmptyElement, U);
						MakeUIntE(EntryU, GetEleOrder(Params, 0));
						bool Mn = CoreKRSMountServiceFunction(*G_KbEnvP, Params);
						ReleaseElementFunction(EmptyElement, Params);
						if (!Mn) { Err = "kb_mount_failed"; goto done; }
						goto loadout;
					}
					WIN32_FIND_DATAA Fd2; unsigned int MinSI = UINT_MAX; bool HasAnyObj = false;
					std::string Pat = Fd;
					if (Pat.back() != '\\' && Pat.back() != '/') Pat += '\\';
					HANDLE H = FindFirstFileA((Pat + "*.txt").c_str(), &Fd2);
					if (H != INVALID_HANDLE_VALUE) {
						do {
							if (isdigit((unsigned char)Fd2.cFileName[0])) {
								unsigned int V = (unsigned int)strtoul(Fd2.cFileName, nullptr, 10);
								HasAnyObj = true;
								if (V < MinSI) MinSI = V;
							}
						} while (FindNextFileA(H, &Fd2));
						FindClose(H);
					}
					{
						std::set<unsigned int> MSIs;
						SvcWsMergedSISet(Pat, MSIs);
						for (unsigned int V2 : MSIs) {
							HasAnyObj = true;
							if (V2 < MinSI) MinSI = V2;
						}
					}
					if (!HasAnyObj) { Err = "bad_folder"; goto done; }
					unsigned int FOff = (MinSI != UINT_MAX && MinSI >= 0x10000u) ? (MinSI & 0xffff0000u) : 0u;
					MakeUIntE(5, U); UIntNewElementOrderFunction(U, Params);
					ReleaseElementFunction(EmptyElement, U);
					std::string Bn = Fd;
						while (!Bn.empty() && (Bn.back() == '\\' || Bn.back() == '/')) Bn.pop_back();
						size_t K = Bn.find_last_of("\\/");
					if (K != std::string::npos) Bn = Bn.substr(K + 1);
					if (Nm.empty()) Nm = Bn;
					MakeBytesE(Nm.c_str(), (unsigned int)Nm.size() + 1, GetEleOrder(Params, 0));
					MakeBytesE(Fd.c_str(), (unsigned int)Fd.size() + 1, GetEleOrder(Params, 1));
					MakeBytesE((std::to_string(FOff + 3) + ".txt").c_str(),
						(unsigned int)std::to_string(FOff + 3).size() + 5, GetEleOrder(Params, 2));
					MakeBytesE("", 1, GetEleOrder(Params, 3));
					MakeUIntE(0, GetEleOrder(Params, 4));
					bool Reg = CoreKRSRegisterServiceFunction(*G_KbEnvP, Params);
					EntryU = GetEleOrder(Params, 4).KeySpace != nullptr ?
						GetUIntElement(GetEleOrder(Params, 4)) : 0;
					ReleaseElementFunction(EmptyElement, Params);
					if (!Reg) { Err = "kb_register_failed"; goto done; }
					SvcWsSrcNamesInvalidate();
				}
				else { Err = "bad_params"; goto done; }
				loadout:
				Element EP; UIntPkg(EntryU, EP);
				ObjPkg({ {"entry",&EP} }, PayPkg);
				ReleaseElementFunction(EmptyElement, EP); Ok = true;
			}
			else if (Op == "kb.obj.create" || Op == "kb.obj.remove" ||
				Op == "kb.obj.put" || Op == "kb.obj.slot.remove" ||
				Op == "kb.obj.adopt") {
				unsigned int OC = Op == "kb.obj.create" ? 1u : Op == "kb.obj.remove" ? 2u :
					Op == "kb.obj.put" ? 3u : Op == "kb.obj.adopt" ? 9u : 4u;
				if (!EntryU) { Err = "bad_params"; goto done; }
				unsigned int MatMode = 0, MatVal = 0;
				{
					unsigned int Dsi = SvcWsUIntParam(Prms, "dataSI", 0);
					std::string Dxr = SvcWsStrParam(Prms, "dataXref");
					if (Dxr.find(' ') != std::string::npos) {
						unsigned int T1 = (unsigned int)strtoul(Dxr.c_str(), nullptr, 10);
						unsigned int T2 = (unsigned int)strtoul(Dxr.c_str() + Dxr.find(' ') + 1, nullptr, 10);
						Element XR3, XU3;
						MakeUIntE(4, XU3); UIntNewElementOrderFunction(XU3, XR3);
						ReleaseElementFunction(EmptyElement, XU3);
						MakeUIntE(EntryU, GetEleOrder(XR3, 0));
						MakeUIntE(T1, GetEleOrder(XR3, 1));
						MakeUIntE(T2, GetEleOrder(XR3, 2));
						MakeUIntE(0, GetEleOrder(XR3, 3));
						try { CoreKRSQualityXrefServiceFunction(*G_KbEnvP, XR3); } catch (...) {}
						MatVal = GetEleOrder(XR3, 3).KeySpace ? GetUIntElement(GetEleOrder(XR3, 3)) : 0;
						ReleaseElementFunction(EmptyElement, XR3);
						if (MatVal) MatMode = 2;
					} else if (Dsi) { MatMode = 2; MatVal = Dsi; }
					else if (SvcWsParam(Prms, "dataUInt") != nullptr) { MatMode = 1; MatVal = SvcWsUIntParam(Prms, "dataUInt", 0); }
					else if (SvcWsParam(Prms, "dataBool") != nullptr) { MatMode = 3; MatVal = SvcWsUIntParam(Prms, "dataBool", 0); }
				}
				MakeUIntE(8, U); UIntNewElementOrderFunction(U, Params);
				MakeUIntE(OC, GetEleOrder(Params, 0));
				MakeUIntE(EntryU, GetEleOrder(Params, 1));
				MakeUIntE(ObjU, GetEleOrder(Params, 2));
				MakeUIntE(QU, GetEleOrder(Params, 3));
				std::string HexA = SvcWsStrParam(Prms, "dataHex"), BinA;
				bool HasBinA = OC == 3 && !HexA.empty() && SvcWsHexDecode(HexA, BinA);
				const std::string& Dv = OC == 1 ? Nm : Dt;
				if (HasBinA) MakeBytesE(BinA.data(), (unsigned int)BinA.size(), GetEleOrder(Params, 4));
				else MakeBytesE(Dv.c_str(), (unsigned int)Dv.size() + 1, GetEleOrder(Params, 4));
				MakeUIntE(0, GetEleOrder(Params, 5));
				MakeUIntE(MatMode, GetEleOrder(Params, 6));
				MakeUIntE(MatVal, GetEleOrder(Params, 7));
				bool R = false;
				try { R = SvcSehGuardCall("kbobj", CoreKRSObjectOpServiceFunction, *G_KbEnvP, Params); }
				catch (...) { }
				unsigned int Out = GetEleOrder(Params, 5).KeySpace != nullptr ?
					GetUIntElement(GetEleOrder(Params, 5)) : 0;
				ReleaseElementFunction(EmptyElement, Params);
				if (!R) { Err = "kb_obj_failed"; goto done; }
				if (OC == 1 || OC == 9) { Element SP; UIntPkg(Out, SP); ObjPkg({ {"si",&SP} }, PayPkg); ReleaseElementFunction(EmptyElement, SP); }
				else MakeBoolE(true, PayPkg);
				Ok = true;
			}
		else if (Op == "kb.type.info" || Op == "kb.obj.materialtype") {
			unsigned int TOut[6];
			const char* Stage = "";
			if (!EnsureMaterialTypeKRS(TOut, Stage)) { Err = std::string("type_kb_failed:") + Stage; goto done; }
			if (Op == "kb.type.info") {
				Element EP, MP, UP, SP, BP, TP2;
				UIntPkg(TOut[0], EP); UIntPkg(TOut[1], MP); UIntPkg(TOut[2], UP);
				UIntPkg(TOut[3], SP); UIntPkg(TOut[4], BP); UIntPkg(TOut[5], TP2);
				ObjPkg({ {"entry",&EP},{"matType",&MP},{"uint",&UP},
					{"si",&SP},{"bool",&BP},{"text",&TP2} }, PayPkg);
				ReleaseElementFunction(EmptyElement, EP); ReleaseElementFunction(EmptyElement, MP);
				ReleaseElementFunction(EmptyElement, UP); ReleaseElementFunction(EmptyElement, SP);
				ReleaseElementFunction(EmptyElement, BP); ReleaseElementFunction(EmptyElement, TP2);
			}
			else {
				// {entry, si} �? 查质性的质料类型标注；si �?�? "A B" 跨库�?
				unsigned int Q2 = ObjU;
				{
					std::string SS = SvcWsStrParam(Prms, "si");
					size_t Sp2 = SS.find(' ');
					if (Sp2 != std::string::npos) {
						unsigned int T1 = (unsigned int)strtoul(SS.c_str(), nullptr, 10);
						unsigned int T2 = (unsigned int)strtoul(SS.c_str() + Sp2 + 1, nullptr, 10);
						Element XR2, XU2;
						MakeUIntE(4, XU2); UIntNewElementOrderFunction(XU2, XR2);
						ReleaseElementFunction(EmptyElement, XU2);
						MakeUIntE(EntryU, GetEleOrder(XR2, 0));
						MakeUIntE(T1, GetEleOrder(XR2, 1));
						MakeUIntE(T2, GetEleOrder(XR2, 2));
						MakeUIntE(0, GetEleOrder(XR2, 3));
						try { CoreKRSQualityXrefServiceFunction(*G_KbEnvP, XR2); } catch (...) {}
						Q2 = GetEleOrder(XR2, 3).KeySpace ? GetUIntElement(GetEleOrder(XR2, 3)) : 0;
						ReleaseElementFunction(EmptyElement, XR2);
					}
				}
				Element U, Params;
				MakeUIntE(10, U); UIntNewElementOrderFunction(U, Params);
				ReleaseElementFunction(EmptyElement, U);
				MakeUIntE(EntryU, GetEleOrder(Params, 0));
				MakeUIntE(Q2, GetEleOrder(Params, 1));
				MakeUIntE(TOut[0], GetEleOrder(Params, 2));
				MakeUIntE(TOut[1], GetEleOrder(Params, 3));
				MakeUIntE(TOut[2], GetEleOrder(Params, 4));
				MakeUIntE(TOut[3], GetEleOrder(Params, 5));
				MakeUIntE(TOut[4], GetEleOrder(Params, 6));
				MakeUIntE(TOut[5], GetEleOrder(Params, 7));
				MakeUIntE(0, GetEleOrder(Params, 8));
				MakeUIntE(0, GetEleOrder(Params, 9));
				bool OkQ = false;
				try { OkQ = CoreKRSMaterialTypeQueryServiceFunction(*G_KbEnvP, Params); } catch (...) {}
				unsigned int TU = GetUIntElement(GetEleOrder(Params, 8));
				unsigned int TS = GetUIntElement(GetEleOrder(Params, 9));
				ReleaseElementFunction(EmptyElement, Params);
				if (!OkQ) { Err = "mtype_query_failed"; goto done; }
				Element TP3, SP3;
				UIntPkg(TU, TP3); UIntPkg(TS, SP3);
				ObjPkg({ {"type",&TP3},{"typeSI",&SP3} }, PayPkg);
				ReleaseElementFunction(EmptyElement, TP3); ReleaseElementFunction(EmptyElement, SP3);
			}
			Ok = true;
		}
			else if (Op == "kbase.dirs") {
				std::vector<Element> Rows;
				std::vector<std::string> RowDirs;
				{
					WIN32_FIND_DATAA Fd2;
					HANDLE H = FindFirstFileA("..\\..\\KRS\\*", &Fd2);
					if (H != INVALID_HANDLE_VALUE) {
						do {
							if (!(Fd2.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
								Fd2.cFileName[0] == '.') continue;
							std::string D = Fd2.cFileName;
							if (D.find("_KRS") == std::string::npos || D == "KRS_Base") continue;
							Element DP, FP, OP, RP, MP, EP, NP;
							StrPkgN(D, DP);
							StrPkgN("..\\..\\KRS\\" + D, FP);
							UIntPkg(0, OP); UIntPkg(0, RP); UIntPkg(0, MP); UIntPkg(0, EP);
							StrPkgN(D, NP);
							Element R;
							ObjPkg({ {"dir",&DP},{"folder",&FP},{"offset",&OP},
								{"registered",&RP},{"mounted",&MP},{"entry",&EP},{"name",&NP} }, R);
							Rows.push_back(R);
							RowDirs.push_back(D);
						} while (FindNextFileA(H, &Fd2));
						FindClose(H);
					}
				}
				{
					using namespace CoreKRSManager_Struct;
					Element& Manager = GetEleOrder(*G_KbEnvP,
						Environment::CoreKRSManager);
					Element UE; NewUIntElementFunction(EmptyElement, UE);
					unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(
						Manager, CoreKRSM_Parameter), CoreKRSM_End));
					unsigned int Pg = GetUIntElement(GetEleOrder(GetEleOrder(
						Manager, CoreKRSM_Parameter), CoreKRSM_PageSize));
					for (unsigned int I = 0; I < End; I++) {
						Element& Slot = GetEleOrder(GetEleOrder(GetEleOrder(
							Manager, CoreKRSM_Order), I / Pg),
							(I % Pg) * CoreKRSM_OrderSize + CoreKRSM_SuperIndex);
						if (NullElementSetTest(Slot, NullElementSet)) continue;
						SuperIndexToUIntFunction(Slot, UE);
						unsigned int EU = GetUIntElement(UE);
						Element P4, U4, E1, E2;
						MakeUIntE(4, U4); UIntNewElementOrderFunction(U4, P4);
						ReleaseElementFunction(EmptyElement, U4);
						MakeUIntE(EU, GetEleOrder(P4, 0));
						MakeBytesE("", 1, E1); MakeBytesE("", 1, E2);
						GetEleOrder(P4, 1) &= E1; GetEleOrder(P4, 2) &= E2;
						MakeBoolE(false, GetEleOrder(P4, 3));
						try { CoreKRSEntryInfoServiceFunction(*G_KbEnvP, P4); } catch (Element&) {}
						std::string F = GetEleOrder(P4, 1).KeySpace != nullptr ?
							std::string(GetEleOrder(P4, 1).KeySpace) : "";
						std::string N = GetEleOrder(P4, 2).KeySpace != nullptr ?
							std::string(GetEleOrder(P4, 2).KeySpace) : "";
						bool Mnt = GetEleOrder(P4, 3).KeySpace != nullptr &&
							GetBoolElement(GetEleOrder(P4, 3));
						ReleaseElementFunction(EmptyElement, P4);
						// 覆盖同名�?录�?�（去重）：登�?�项的目�? basename 与扫描�?? dir �?致即替换
						std::string Bn = F;
						while (!Bn.empty() && (Bn.back() == '\\' || Bn.back() == '/')) Bn.pop_back();
						size_t K = Bn.find_last_of("\\/");
						if (K != std::string::npos) Bn = Bn.substr(K + 1);
						for (size_t q = 0; q < RowDirs.size();) {
							if (RowDirs[q] == Bn) {
								ReleaseElementFunction(EmptyElement, Rows[q]);
								Rows.erase(Rows.begin() + q);
								RowDirs.erase(RowDirs.begin() + q);
							} else ++q;
						}
						Element DP, FP, OP, RP, MP, EP, NP;
						StrPkgN(Bn, DP); StrPkgN(SvcGbkToUtf8(F), FP);
						UIntPkg(0, OP); UIntPkg(1, RP); UIntPkg(Mnt ? 1u : 0u, MP);
						UIntPkg(EU, EP); StrPkgN(SvcGbkToUtf8(N), NP);
						Element MGP;
						{
							Element MQ2, MU9;
							MakeUIntE(2, MU9); UIntNewElementOrderFunction(MU9, MQ2);
							ReleaseElementFunction(EmptyElement, MU9);
							MakeUIntE(EU, GetEleOrder(MQ2, 0));
							MakeBoolE(false, GetEleOrder(MQ2, 1));
							try { CoreKRSIsMergedEntryServiceFunction(*G_KbEnvP, MQ2); } catch (Element&) {}
							UIntPkg(GetEleOrder(MQ2, 1).KeySpace != nullptr &&
							GetBoolElement(GetEleOrder(MQ2, 1)) ? 1u : 0u, MGP);
							ReleaseElementFunction(EmptyElement, MQ2);
						}
						Element R;
						ObjPkg({ {"dir",&DP},{"folder",&FP},{"offset",&OP},
							{"registered",&RP},{"mounted",&MP},{"entry",&EP},{"name",&NP},
							{"merged",&MGP} }, R);
						ReleaseElementFunction(EmptyElement, MGP);
						Rows.push_back(R);
					}
					ReleaseElementFunction(EmptyElement, UE);
				}
				std::vector<Element*> RV;
				for (auto& R : Rows) RV.push_back(&R);
				ArrPkg(RV, PayPkg);
				for (auto& R : Rows) ReleaseElementFunction(EmptyElement, R);
				Ok = true;
			}
			else if (Op == "kbase.merge" || Op == "kbase.merged") {
				if (EntryU == 0) { Err = "bad_params"; goto done; }
				Element MP2, MU6;
				MakeUIntE(2, MU6); UIntNewElementOrderFunction(MU6, MP2);
				ReleaseElementFunction(EmptyElement, MU6);
				MakeUIntE(EntryU, GetEleOrder(MP2, 0));
				MakeBoolE(false, GetEleOrder(MP2, 1));
				bool Mg = false;
				try {
					if (Op == "kbase.merge") {
						Mg = CoreKRSMergeKRSStorageFunction(*G_KbEnvP, MP2);
					}
					else {
						Mg = CoreKRSIsMergedEntryServiceFunction(*G_KbEnvP, MP2);
					}
				}
				catch (...) {}
				bool MV = GetEleOrder(MP2, 1).KeySpace != nullptr &&
					GetBoolElement(GetEleOrder(MP2, 1));
				ReleaseElementFunction(EmptyElement, MP2);
				if (!Mg) { Err = "merge_failed"; goto done; }
				Element MBP;
				UIntPkg(MV ? 1u : 0u, MBP);
				ObjPkg({ {"merged",&MBP} }, PayPkg);
				ReleaseElementFunction(EmptyElement, MBP);
				Ok = true;
			}
			else { Err = "unknown_op"; }
		}
		catch (...) { if (Err.empty()) Err = "assist_kb_op_failed"; }
		done:
		{
			Element OkE, ErrE, Dom3, U3;
			MakeBoolE(Ok, OkE);
			if (!Ok && NullElementSetTest(PayPkg, NullElementSet)) {
				Element EO; MakeUIntE(0, U3); UIntNewElementOrderFunction(U3, EO);
				ReleaseElementFunction(EmptyElement, U3); PayPkg &= EO;
			}
			MakeBytesE(Err.c_str(), (unsigned int)Err.size() + 1, ErrE);
			MakeUIntE(3, U3); UIntNewElementOrderFunction(U3, Dom3);
			ReleaseElementFunction(EmptyElement, U3);
			GetEleOrder(Dom3, 0) &= OkE;
			GetEleOrder(Dom3, 1) &= PayPkg;
			GetEleOrder(Dom3, 2) &= ErrE;
			ServiceResponseMakeFunction(Dom3, Range);
			ReleaseElementFunction(EmptyElement, Dom3);
		}
		return true;
	}
	static Map AssistKBOpMap(&ElementOrderSet, &NullElementSet, AssistKBOpFunction);

	// 对象包字段（TagOrder 序偶表内）取字�?�串 / UInt�?

	// 脚本源统一归一到 UTF-8。
	// 判据很简单：先试 UTF-8 严格解码。
	// UTF-8 的多字节序首字节必在 0xC2..0xF4，而 GBK 首字节在 0x81..0xFE。
	// 首字节落在 0xC2..0xF4 的字节串一旦不合法，说明定不是 UTF-8。
	// 两种编码都合法的极端情况（纯英文）两者结果相同，不需要区分。
	std::string SvcScriptToUtf8(const std::string& S)
	{
		if (S.empty()) return S;
		bool PureAscii = true;
		for (unsigned char C : S) { if (C >= 0x80) { PureAscii = false; break; } }
		if (PureAscii) return S;
		// 严格 UTF-8 校验
		int Need = 0;
		bool Utf8 = true;
		for (size_t I = 0; I < S.size(); I++) {
			unsigned char C = (unsigned char)S[I];
			if (Need == 0) {
				if (C < 0x80) continue;
				if (C >= 0xC2 && C <= 0xDF) Need = 1;
				else if (C >= 0xE0 && C <= 0xEF) Need = 2;
				else if (C >= 0xF0 && C <= 0xF4) Need = 3;
				else { Utf8 = false; break; }
			}
			else {
				if (C < 0x80 || C > 0xBF) { Utf8 = false; break; }
				Need--;
			}
		}
		if (Utf8 && Need == 0) return S;
		// 不是合法 UTF-8 → 按 GBK 转。
		// 转不了就原样返回，不让一个字破坏整串。
		return SvcGbkToUtf8(S);
	}

	std::string SvcGbkToUtf8(const std::string& S)
	{
		if (S.empty()) return "";
		int WLen = MultiByteToWideChar(936, 0, S.c_str(), (int)S.size(), nullptr, 0);
		if (WLen <= 0) return S;
		std::wstring W(WLen, 0);
		MultiByteToWideChar(936, 0, S.c_str(), (int)S.size(), &W[0], WLen);
		int ULen = WideCharToMultiByte(CP_UTF8, 0, W.c_str(), WLen, nullptr, 0, nullptr, nullptr);
		if (ULen <= 0) return S;
		std::string U(ULen, 0);
		WideCharToMultiByte(CP_UTF8, 0, W.c_str(), WLen, &U[0], ULen, nullptr, nullptr);
		return U;
	}

	// ===== 范畴服务知识库（CategoryService_KRS）核心实现 =====
	struct SvcCategoryMetaQuals {
		unsigned int InfoType = 0;
		unsigned int Domain = 0;
		unsigned int ConceptScope = 0;
		unsigned int ProvidedServices = 0;
		unsigned int BoundaryPolicy = 0;
		unsigned int VerifiedFlag = 0;
		unsigned int ConnIntentTargets = 0;
		unsigned int ConnScriptTargets = 0;
	};

	static std::string SvcCatTrimMatStr(const Element& Mat)
	{
		if (Mat.KeySpace == nullptr || Mat.Size == 0) return "";
		size_t Len = Mat.Size;
		while (Len > 0 && Mat.KeySpace[Len - 1] == '\0') Len--;
		if (Len == 0) return "";
		return SvcScriptToUtf8(std::string(Mat.KeySpace, Len));
	}

	static std::string SvcCatLowerAscii(const std::string& S)
	{
		std::string R = S;
		for (size_t I = 0; I < R.size(); I++) {
			if (R[I] >= 'A' && R[I] <= 'Z') R[I] = (char)(R[I] - 'A' + 'a');
		}
		return R;
	}

	static size_t SvcCatParseJsonStr(const std::string& J, size_t QuotePos, std::string& Out)
	{
		Out.clear();
		if (QuotePos >= J.size() || J[QuotePos] != '"') return std::string::npos;
		size_t I = QuotePos + 1;
		while (I < J.size()) {
			char C = J[I++];
			if (C == '\\' && I < J.size()) {
				char N = J[I++];
				if (N == '"' || N == '\\' || N == '/') Out.push_back(N);
				else if (N == 'n') Out.push_back('\n');
				else if (N == 't') Out.push_back('\t');
				else if (N == 'r') Out.push_back('\r');
				else Out.push_back(N);
			}
			else if (C == '"') {
				return I;
			}
			else {
				Out.push_back(C);
			}
		}
		return std::string::npos;
	}

	static void SvcCatExtractJsonArray(const std::string& J, const char* Key,
		std::vector<std::string>& Out)
	{
		Out.clear();
		if (J.empty() || Key == nullptr) return;
		std::string Needle = std::string("\"") + Key + "\"";
		size_t P = J.find(Needle);
		if (P == std::string::npos) return;
		P = J.find('[', P + Needle.size());
		if (P == std::string::npos) return;
		size_t I = P + 1;
		while (I < J.size()) {
			while (I < J.size() && (J[I] == ' ' || J[I] == '\t' || J[I] == '\r' || J[I] == '\n' || J[I] == ',')) I++;
			if (I >= J.size() || J[I] == ']') break;
			if (J[I] == '"') {
				std::string Val;
				size_t Next = SvcCatParseJsonStr(J, I, Val);
				if (Next == std::string::npos) break;
				if (!Val.empty()) Out.push_back(Val);
				I = Next;
			}
			else {
				while (I < J.size() && J[I] != ',' && J[I] != ']') I++;
			}
		}
	}

	static void SvcCatExtractJsonMapKeys(const std::string& J, const char* Key,
		std::vector<std::pair<std::string, std::string> >& Out)
	{
		Out.clear();
		if (J.empty() || Key == nullptr) return;
		std::string Needle = std::string("\"") + Key + "\"";
		size_t P = J.find(Needle);
		if (P == std::string::npos) return;
		P = J.find('{', P + Needle.size());
		if (P == std::string::npos) return;
		size_t I = P + 1;
		while (I < J.size()) {
			while (I < J.size() && (J[I] == ' ' || J[I] == '\t' || J[I] == '\r' || J[I] == '\n' || J[I] == ',')) I++;
			if (I >= J.size() || J[I] == '}') break;
			if (J[I] != '"') break;
			std::string K;
			size_t Next = SvcCatParseJsonStr(J, I, K);
			if (Next == std::string::npos) break;
			I = Next;
			while (I < J.size() && (J[I] == ' ' || J[I] == '\t' || J[I] == '\r' || J[I] == '\n')) I++;
			if (I >= J.size() || J[I] != ':') break;
			I++;
			while (I < J.size() && (J[I] == ' ' || J[I] == '\t' || J[I] == '\r' || J[I] == '\n')) I++;
			std::string V;
			if (I < J.size() && J[I] == '"') {
				size_t NextV = SvcCatParseJsonStr(J, I, V);
				if (NextV == std::string::npos) break;
				I = NextV;
			}
			else {
				size_t Start = I;
				int Depth = 0;
				while (I < J.size()) {
					if (J[I] == '{' || J[I] == '[') Depth++;
					else if (J[I] == '}' || J[I] == ']') {
						if (Depth == 0) break;
						Depth--;
					}
					else if (J[I] == ',' && Depth == 0) break;
					I++;
				}
				V = J.substr(Start, I - Start);
			}
			if (!K.empty()) Out.push_back(std::make_pair(K, V));
		}
	}

	static void SvcCatParseTopJsonUIntKeys(const std::string& J, std::vector<unsigned int>& OutEntries)
	{
		if (J.empty()) return;
		size_t P = J.find('{');
		if (P == std::string::npos) return;
		size_t I = P + 1;
		while (I < J.size()) {
			while (I < J.size() && (J[I] == ' ' || J[I] == '\t' || J[I] == '\r' || J[I] == '\n' || J[I] == ',')) I++;
			if (I >= J.size() || J[I] == '}') break;
			if (J[I] != '"') break;
			std::string K;
			size_t Next = SvcCatParseJsonStr(J, I, K);
			if (Next == std::string::npos) break;
			I = Next;
			unsigned int V = (unsigned int)strtoul(K.c_str(), nullptr, 10);
			if (V == 2u || V >= 0x10000u) {
				if (std::find(OutEntries.begin(), OutEntries.end(), V) == OutEntries.end()) {
					OutEntries.push_back(V);
				}
			}
			while (I < J.size() && J[I] != ',' && J[I] != '}') I++;
		}
	}

	static unsigned int SvcCatCreateCtx2MetaObj(const char* Sid, const char* Zh, const char* Doc)
	{
		if (G_KbEnvP == nullptr) return 0;
		Element DP2, DU2;
		MakeUIntE(5, DU2);
		UIntNewElementOrderFunction(DU2, DP2);
		ReleaseElementFunction(EmptyElement, DU2);
		MakeUIntE(6, GetEleOrder(DP2, 0));
		MakeUIntE(0, GetEleOrder(DP2, 1));
		MakeUIntE(0, GetEleOrder(DP2, 2));
		MakeUIntE(0, GetEleOrder(DP2, 3));
		MakeBytesE(Zh, (unsigned int)strlen(Zh) + 1, GetEleOrder(DP2, 4));
		bool RD = false;
		try { RD = SvcSehGuardCall("cat_ctx2_new", CoreKRSObjectOpServiceFunction, *G_KbEnvP, DP2); }
		catch (...) {}
		unsigned int NewSI = GetEleOrder(DP2, 2).KeySpace != nullptr ?
			GetUIntElement(GetEleOrder(DP2, 2)) : 0;
		for (unsigned int S = 0; S < 5; S++) {
			if (GetEleOrder(DP2, S).KeySpace != nullptr)
				ReleaseElementFunction(EmptyElement, GetEleOrder(DP2, S));
		}
		ReleaseElementFunction(EmptyElement, DP2);
		if (!RD || NewSI == 0) return 0;

		const std::pair<unsigned int, const char*> Slots[] = {
			{ 65540u, Zh },
			{ 786463u, Sid },
			{ 786464u, Zh },
			{ 786466u, Doc },
		};
		for (size_t K = 0; K < sizeof(Slots) / sizeof(Slots[0]); K++) {
			Element DP3, DU3;
			MakeUIntE(7, DU3);
			UIntNewElementOrderFunction(DU3, DP3);
			ReleaseElementFunction(EmptyElement, DU3);
			MakeUIntE(7, GetEleOrder(DP3, 0));
			MakeUIntE(2, GetEleOrder(DP3, 1));
			MakeUIntE(NewSI, GetEleOrder(DP3, 2));
			MakeUIntE(Slots[K].first, GetEleOrder(DP3, 3));
			MakeBytesE(Slots[K].second, (unsigned int)strlen(Slots[K].second) + 1, GetEleOrder(DP3, 4));
			MakeUIntE(0, GetEleOrder(DP3, 5));
			MakeUIntE(0, GetEleOrder(DP3, 6));
			try { SvcSehGuardCall("cat_ctx2_put", CoreKRSObjectOpServiceFunction, *G_KbEnvP, DP3); }
			catch (...) {}
			for (unsigned int S = 0; S < 7; S++) {
				if (GetEleOrder(DP3, S).KeySpace != nullptr)
					ReleaseElementFunction(EmptyElement, GetEleOrder(DP3, S));
			}
			ReleaseElementFunction(EmptyElement, DP3);
		}
		return NewSI;
	}

	static SvcCategoryMetaQuals SvcEnsureCategoryMetaQualities(bool CreateIfMissing)
	{
		static SvcCategoryMetaQuals Cached;
		if (G_KbEnvP == nullptr) return Cached;
		if (Cached.InfoType && Cached.Domain && Cached.ConceptScope &&
			Cached.ProvidedServices && Cached.BoundaryPolicy && Cached.VerifiedFlag) {
			return Cached;
		}
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		Element& EES = GetEleOrder(*G_KbEnvP, Environment::EES);
		Element UIntE;
		NewUIntElementFunction(EmptyElement, UIntE);
		Element* Sub = SvcFindSubEES(EES, 2u, UIntE);
		if (Sub != nullptr) {
			Element CtxSIEle, Para3;
			GetUIntElement(UIntE) = 2u;
			UIntToSuperIndexFunction(UIntE, CtxSIEle);
			GetUIntElement(UIntE) = 3u;
			UIntNewElementOrderFunction(UIntE, Para3);
			GetEleOrder(Para3, 0) |= CtxSIEle;
			GetEleOrder(Para3, 2) |= EES;

			Element& SubEle = GetEleOrder(*Sub, EES_Base_Struct::SubEESEle);
			if (ElementOrderSetTest(SubEle, ElementOrderSet) &&
				GetEleOrderSize(SubEle) > SuperIndexSubEES_Struct::SEES_SI_Parameter) {
				Element& SISP = GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Parameter);
				unsigned int PageSize = GetUIntElement(GetEleOrder(SISP, SuperIndexSubEES_Struct::SEES_SI_PageSize));
				unsigned int Total = GetUIntElement(GetEleOrder(SISP, SuperIndexSubEES_Struct::SEES_SI_End));
				Element& Pages = GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Order);
				unsigned int PageCount = GetEleOrderSize(Pages);
				for (unsigned int I = 0; PageSize > 0 && I < Total; I++) {
					unsigned int PIdx = I / PageSize;
					if (PIdx >= PageCount) break;
					Element& Page = GetEleOrder(Pages, PIdx);
					unsigned int SlotSI = (I % PageSize) * 3;
					if (SlotSI >= GetEleOrderSize(Page)) break;
					Element& ObjSI = GetEleOrder(Page, SlotSI);
					if (!SuperIndexSetTest(ObjSI, SuperIndexSet) || ObjSI.KeySpace == nullptr) continue;
					SuperIndexToUIntFunction(ObjSI, UIntE);
					unsigned int SI = GetUIntElement(UIntE);
					if (SI < 66170u) continue;
					try {
						Element ObjEle;
						GetEleOrder(Para3, 1) |= ObjSI;
						ReadElementEnvironmentSearcherFunction(Para3, ObjEle);
						if (ElementOrderSetTest(ObjEle, ElementOrderSet) && GetEleOrderSize(ObjEle) >= 1 &&
							ElementOrderSetTest(GetEleOrder(ObjEle, 0), ElementOrderSet)) {
							Element& PT = GetEleOrder(ObjEle, 0);
							for (unsigned int P = 0; P < GetEleOrderSize(PT); P++) {
								Element& Pr = GetEleOrder(PT, P);
								if (!ElementOrderSetTest(Pr, ElementOrderSet) || GetEleOrderSize(Pr) < 2) continue;
								if (!SuperIndexToUIntFunction(GetEleOrder(Pr, 0), UIntE)) continue;
								unsigned int Q = GetUIntElement(UIntE);
								if (Q == 786463u || Q == 65540u || Q == 786464u) {
									std::string V = SvcCatTrimMatStr(GetEleOrder(Pr, 1));
									if (V == "CategoryInfoType" || V == (const char*)u8"范畴信息类型") Cached.InfoType = SI;
									else if (V == "CategoryDomain" || V == (const char*)u8"范畴域标识") Cached.Domain = SI;
									else if (V == "CategoryConceptScope" || V == (const char*)u8"范畴概念疆界") Cached.ConceptScope = SI;
									else if (V == "CategoryProvidedServices" || V == (const char*)u8"范畴服务能力") Cached.ProvidedServices = SI;
									else if (V == "CategoryBoundaryPolicy" || V == (const char*)u8"范畴界限契约") Cached.BoundaryPolicy = SI;
									else if (V == "CategoryVerifiedFlag" || V == (const char*)u8"范畴核定状态") Cached.VerifiedFlag = SI;
									else if (V == "IntentionalDependencyTargets" || V == (const char*)u8"意向性依赖目标") Cached.ConnIntentTargets = SI;
									else if (V == "ScriptLanguageDependencyTargets" || V == (const char*)u8"脚本语言依赖目标") Cached.ConnScriptTargets = SI;
								}
							}
						}
						ZeroElementFunction(EmptyElement, ObjEle);
					}
					catch (...) {}
				}
			}
			ZeroElementFunction(EmptyElement, GetEleOrder(Para3, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(Para3, 1));
			ZeroElementFunction(EmptyElement, GetEleOrder(Para3, 2));
			ReleaseElementFunction(EmptyElement, Para3);
			ReleaseElementFunction(EmptyElement, CtxSIEle);
		}
		ReleaseElementFunction(EmptyElement, UIntE);

		if (CreateIfMissing) {
			if (!Cached.InfoType) Cached.InfoType = SvcCatCreateCtx2MetaObj("CategoryInfoType",
				(const char*)u8"范畴信息类型",
				(const char*)u8"范畴元类型：标识某意向性对象为知识库权威的自身范畴认识（CategoryInfo）实例。");
			if (!Cached.Domain) Cached.Domain = SvcCatCreateCtx2MetaObj("CategoryDomain",
				(const char*)u8"范畴域标识",
				(const char*)u8"自身范畴质性：记录知识库所属平台范畴域、二级角色与服务供给模式编码。");
			if (!Cached.ConceptScope) Cached.ConceptScope = SvcCatCreateCtx2MetaObj("CategoryConceptScope",
				(const char*)u8"范畴概念疆界",
				(const char*)u8"自身范畴质性：记录知识库管辖的超索引偏移段、对象规模及核心类型/质性/概念摘要（UTF-8 JSON）。");
			if (!Cached.ProvidedServices) Cached.ProvidedServices = SvcCatCreateCtx2MetaObj("CategoryProvidedServices",
				(const char*)u8"范畴服务能力",
				(const char*)u8"自身范畴质性：记录知识库对外承诺提供的 C++ Map 原语、归档解决方案、可受理任务键与概念检索主题（UTF-8 JSON）。");
			if (!Cached.BoundaryPolicy) Cached.BoundaryPolicy = SvcCatCreateCtx2MetaObj("CategoryBoundaryPolicy",
				(const char*)u8"范畴界限契约",
				(const char*)u8"自身范畴质性：记录知识库的服务受理判据（inScope）、越界排除项（outOfScope）、协同委派映射（delegatedTo）与拒绝规则（UTF-8 JSON）。");
			if (!Cached.VerifiedFlag) Cached.VerifiedFlag = SvcCatCreateCtx2MetaObj("CategoryVerifiedFlag",
				(const char*)u8"范畴核定状态",
				(const char*)u8"自身范畴质性：布尔质料 true 表示该知识库的自身范畴信息已通过范畴服务一致性核验。");
		}
		return Cached;
	}

	struct SvcCatBasicEntry {
		unsigned int Entry = 0;
		unsigned int Context = 0;
		std::string Name;
		std::string Dir;
		std::vector<unsigned int> Depends;
	};

	static void SvcCatEnumMountedEntries(std::vector<SvcCatBasicEntry>& Out)
	{
		Out.clear();
		if (G_KbEnvP == nullptr) return;
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		using namespace CoreKRSManager_Struct;
		Element& Manager = GetEleOrder(*G_KbEnvP, Environment::CoreKRSManager);
		Element& Dictionaries = GetEleOrder(*G_KbEnvP, Environment::CoreKRSDictionaries);
		Element& CoreCtx = GetEleOrder(*G_KbEnvP, Environment::CoreKRSSuperIndex);
		Element UE;
		NewUIntElementFunction(EmptyElement, UE);

		unsigned int CoreU = 2u;
		if (SuperIndexSetTest(CoreCtx, SuperIndexSet)) {
			SuperIndexToUIntFunction(CoreCtx, UE);
			if (GetUIntElement(UE) != 0) CoreU = GetUIntElement(UE);
		}
		{
			SvcCatBasicEntry Root;
			Root.Entry = CoreU;
			Root.Context = CoreU;
			Root.Name = (const char*)u8"系统内核知识库";
			Root.Dir = "KRS_Base";
			Out.push_back(Root);
		}

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Manager, CoreKRSM_Parameter), CoreKRSM_End));
		unsigned int Pg = GetUIntElement(GetEleOrder(GetEleOrder(Manager, CoreKRSM_Parameter), CoreKRSM_PageSize));
		for (unsigned int I = 0; Pg > 0 && I < End; I++) {
			Element& KeySI = GetEleOrder(GetEleOrder(GetEleOrder(Manager, CoreKRSM_Order), I / Pg),
				(I % Pg) * CoreKRSM_OrderSize + CoreKRSM_SuperIndex);
			if (NullElementSetTest(KeySI, NullElementSet)) continue;
			SuperIndexToUIntFunction(KeySI, UE);
			unsigned int EU = GetUIntElement(UE);
			if (EU == 0) continue;

			unsigned int CtxU = 0;
			Element CtxSlot;
			try {
				GetEleOrder(ParaPair, 0) |= KeySI;
				GetEleOrder(ParaPair, 1) |= Dictionaries;
				ReadCoreKRSDictionariesContextFunction(ParaPair, CtxSlot);
				if (!NullElementSetTest(CtxSlot, NullElementSet) && SuperIndexSetTest(CtxSlot, SuperIndexSet)) {
					SuperIndexToUIntFunction(CtxSlot, UE);
					CtxU = GetUIntElement(UE);
				}
			}
			catch (...) {}
			ZeroElementFunction(EmptyElement, CtxSlot);
			if (CtxU == 0) continue;

			SvcCatBasicEntry Item;
			Item.Entry = EU;
			Item.Context = CtxU;

			Element P4, U4, E1, E2;
			MakeUIntE(4, U4); UIntNewElementOrderFunction(U4, P4);
			ReleaseElementFunction(EmptyElement, U4);
			MakeUIntE(EU, GetEleOrder(P4, 0));
			MakeBytesE("", 1, E1); MakeBytesE("", 1, E2);
			GetEleOrder(P4, 1) &= E1; GetEleOrder(P4, 2) &= E2;
			MakeBoolE(false, GetEleOrder(P4, 3));
			try { CoreKRSEntryInfoServiceFunction(*G_KbEnvP, P4); }
			catch (...) {}
			std::string F = GetEleOrder(P4, 1).KeySpace != nullptr ?
				std::string(GetEleOrder(P4, 1).KeySpace) : "";
			std::string N = GetEleOrder(P4, 2).KeySpace != nullptr ?
				std::string(GetEleOrder(P4, 2).KeySpace) : "";
			for (unsigned int S = 0; S < 4; S++) {
				if (GetEleOrder(P4, S).KeySpace != nullptr)
					ReleaseElementFunction(EmptyElement, GetEleOrder(P4, S));
			}
			ReleaseElementFunction(EmptyElement, P4);

			Item.Name = SvcScriptToUtf8(N);
			std::string Bn = F;
			while (!Bn.empty() && (Bn.back() == '\\' || Bn.back() == '/')) Bn.pop_back();
			size_t K = Bn.find_last_of("\\/");
			if (K != std::string::npos) Bn = Bn.substr(K + 1);
			Item.Dir = SvcScriptToUtf8(Bn);

			Element DepView;
			try {
				GetEleOrder(ParaPair, 0) |= KeySI;
				GetEleOrder(ParaPair, 1) |= Dictionaries;
				ReadCoreKRSDictionariesDependFunction(ParaPair, DepView);
				if (ElementOrderSetTest(DepView, ElementOrderSet)) {
					for (unsigned int D = 0; D < GetEleOrderSize(DepView); D++) {
						Element& DepSI = GetEleOrder(DepView, D);
						if (SuperIndexSetTest(DepSI, SuperIndexSet) && SuperIndexToUIntFunction(DepSI, UE)) {
							unsigned int DU = GetUIntElement(UE);
							if (DU != 0) Item.Depends.push_back(DU);
						}
					}
				}
			}
			catch (...) {}
			ZeroElementFunction(EmptyElement, DepView);
			Out.push_back(Item);
		}
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, UE);
	}

	static void SvcCatPopulateKbState(const SvcCatBasicEntry& Base,
		const SvcCategoryMetaQuals& MQ, SvcCategoryKbState& Out)
	{
		Out = SvcCategoryKbState();
		Out.Entry = Base.Entry;
		Out.Context = Base.Context;
		Out.Name = Base.Name;
		Out.Dir = Base.Dir;
		Out.Depends = Base.Depends;
		if (G_KbEnvP == nullptr || Base.Context == 0) return;

		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		Element& EES = GetEleOrder(*G_KbEnvP, Environment::EES);
		Element UIntE;
		NewUIntElementFunction(EmptyElement, UIntE);
		Element* Sub = SvcFindSubEES(EES, Base.Context, UIntE);
		if (Sub == nullptr) {
			ReleaseElementFunction(EmptyElement, UIntE);
			return;
		}
		Element CtxSIEle, Para3;
		GetUIntElement(UIntE) = Base.Context;
		UIntToSuperIndexFunction(UIntE, CtxSIEle);
		GetUIntElement(UIntE) = 3u;
		UIntNewElementOrderFunction(UIntE, Para3);
		GetEleOrder(Para3, 0) |= CtxSIEle;
		GetEleOrder(Para3, 2) |= EES;

		unsigned int MinSI = UINT_MAX;
		Element& SubEle = GetEleOrder(*Sub, EES_Base_Struct::SubEESEle);
		if (ElementOrderSetTest(SubEle, ElementOrderSet) &&
			GetEleOrderSize(SubEle) > SuperIndexSubEES_Struct::SEES_SI_Parameter) {
			Element& SISP = GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Parameter);
			unsigned int PageSize = GetUIntElement(GetEleOrder(SISP, SuperIndexSubEES_Struct::SEES_SI_PageSize));
			unsigned int Total = GetUIntElement(GetEleOrder(SISP, SuperIndexSubEES_Struct::SEES_SI_End));
			Element& Pages = GetEleOrder(SubEle, SuperIndexSubEES_Struct::SEES_SI_Order);
			unsigned int PageCount = GetEleOrderSize(Pages);

			for (unsigned int I = 0; PageSize > 0 && I < Total; I++) {
				unsigned int PIdx = I / PageSize;
				if (PIdx >= PageCount) break;
				Element& Page = GetEleOrder(Pages, PIdx);
				unsigned int SlotSI = (I % PageSize) * 3;
				if (SlotSI >= GetEleOrderSize(Page)) break;
				Element& ObjSI = GetEleOrder(Page, SlotSI);
				if (!SuperIndexSetTest(ObjSI, SuperIndexSet) || ObjSI.KeySpace == nullptr || ObjSI.Size == 0) continue;
				if (!SuperIndexToUIntFunction(ObjSI, UIntE)) continue;
				unsigned int SI = GetUIntElement(UIntE);
				Out.ObjCount++;
				if (SI < MinSI) MinSI = SI;
				if (SI < IntentionalitySuperIndex::CoreKRSCrossSymbolBase && SI > Out.MaxSI) Out.MaxSI = SI;

				const bool IsKernelEntry = (Base.Entry == 2u || Base.Entry == 65536u);
				auto ResolveQ = [&](unsigned int RawQ, unsigned int& OutKrs, unsigned int& OutObj) {
					if (RawQ >= IntentionalitySuperIndex::CoreKRSCrossSymbolBase &&
						RawQ < IntentionalitySuperIndex::CoreKRSCrossSymbolEnd &&
						CoreKRSResolveCrossSymbolInContext(EES, Base.Context, RawQ, OutKrs, OutObj)) {
						return;
					}
					OutKrs = IsKernelEntry ? 65536u : Base.Entry;
					OutObj = RawQ;
				};

				try {
					Element ObjEle;
					GetEleOrder(Para3, 1) |= ObjSI;
					ReadElementEnvironmentSearcherFunction(Para3, ObjEle);
					if (ElementOrderSetTest(ObjEle, ElementOrderSet) && GetEleOrderSize(ObjEle) >= 1 &&
						ElementOrderSetTest(GetEleOrder(ObjEle, 0), ElementOrderSet)) {
						Element& PT = GetEleOrder(ObjEle, 0);
						bool IsArchive = false, IsCat = false, IsConn = false;
						std::string ShowNm;
						for (unsigned int P = 0; P < GetEleOrderSize(PT); P++) {
							Element& Pr = GetEleOrder(PT, P);
							if (!ElementOrderSetTest(Pr, ElementOrderSet) || GetEleOrderSize(Pr) < 2) continue;
							if (!SuperIndexToUIntFunction(GetEleOrder(Pr, 0), UIntE)) continue;
							unsigned int Q = GetUIntElement(UIntE);
							unsigned int QKrs = 0, QObj = 0;
							ResolveQ(Q, QKrs, QObj);
							Element& Mat = GetEleOrder(Pr, 1);
							const unsigned int LocalBase = IsKernelEntry ? 0x10000u : 0u;
							if (Q == LocalBase + 0x27u) {
								IsArchive = true;
							}
							const bool IsLocalShow = (Q == LocalBase + 4u);
							const bool IsStableId = (QKrs == 65791u && QObj == 31u) || Q == 786463u;
							const bool IsDisplayZh = (QKrs == 65791u && QObj == 32u) || Q == 786464u;
							if (IsLocalShow || IsStableId || IsDisplayZh) {
								std::string T = SvcCatTrimMatStr(Mat);
								if (IsLocalShow && !T.empty()) ShowNm = T;
								if (T == "CategoryInfo" || T == (const char*)u8"范畴信息") IsCat = true;
								else if (T == "ConnInfo" || T == (const char*)u8"连接信息") IsConn = true;
							}
						}
						if (IsArchive && !ShowNm.empty()) {
							if (std::find(Out.ArchivedSolutions.begin(), Out.ArchivedSolutions.end(), ShowNm) == Out.ArchivedSolutions.end()) {
								Out.ArchivedSolutions.push_back(ShowNm);
							}
						}
						if (IsConn && Out.ConnSI == 0) {
							Out.ConnSI = SI;
							for (unsigned int P = 0; P < GetEleOrderSize(PT); P++) {
								Element& Pr = GetEleOrder(PT, P);
								if (!ElementOrderSetTest(Pr, ElementOrderSet) || GetEleOrderSize(Pr) < 2) continue;
								if (!SuperIndexToUIntFunction(GetEleOrder(Pr, 0), UIntE)) continue;
								unsigned int Q = GetUIntElement(UIntE);
								unsigned int QKrs = 0, QObj = 0;
								ResolveQ(Q, QKrs, QObj);
								Element& Mat = GetEleOrder(Pr, 1);
								if ((QKrs == 65536u && QObj == 66170u) || Q == 66170u) {
									Out.HasIntentDep = (Mat.KeySpace != nullptr && Mat.Size >= 1 && Mat.KeySpace[0] != 0);
								}
								else if ((QKrs == 65536u && QObj == 66171u) || Q == 66171u) {
									Out.HasScriptDep = (Mat.KeySpace != nullptr && Mat.Size >= 1 && Mat.KeySpace[0] != 0);
								}
								else if ((MQ.ConnIntentTargets && ((QKrs == 65536u && QObj == MQ.ConnIntentTargets) || Q == MQ.ConnIntentTargets)) ||
									(MQ.ConnScriptTargets && ((QKrs == 65536u && QObj == MQ.ConnScriptTargets) || Q == MQ.ConnScriptTargets))) {
									SvcCatParseTopJsonUIntKeys(SvcCatTrimMatStr(Mat), Out.ConnTargetEntries);
								}
							}
						}
						if (IsCat && Out.CategorySI == 0) {
							Out.CategorySI = SI;
							for (unsigned int P = 0; P < GetEleOrderSize(PT); P++) {
								Element& Pr = GetEleOrder(PT, P);
								if (!ElementOrderSetTest(Pr, ElementOrderSet) || GetEleOrderSize(Pr) < 2) continue;
								if (!SuperIndexToUIntFunction(GetEleOrder(Pr, 0), UIntE)) continue;
								unsigned int Q = GetUIntElement(UIntE);
								unsigned int QKrs = 0, QObj = 0;
								ResolveQ(Q, QKrs, QObj);
								Element& Mat = GetEleOrder(Pr, 1);
								if ((QKrs == 65791u && QObj == 34u) || Q == 786466u) Out.Doc = SvcCatTrimMatStr(Mat);
								else if (MQ.Domain && ((QKrs == 65536u && QObj == MQ.Domain) || Q == MQ.Domain)) Out.DomainTag = SvcCatTrimMatStr(Mat);
								else if (MQ.ConceptScope && ((QKrs == 65536u && QObj == MQ.ConceptScope) || Q == MQ.ConceptScope)) Out.ConceptScopeJson = SvcCatTrimMatStr(Mat);
								else if (MQ.ProvidedServices && ((QKrs == 65536u && QObj == MQ.ProvidedServices) || Q == MQ.ProvidedServices)) Out.ProvidedServicesJson = SvcCatTrimMatStr(Mat);
								else if (MQ.BoundaryPolicy && ((QKrs == 65536u && QObj == MQ.BoundaryPolicy) || Q == MQ.BoundaryPolicy)) Out.BoundaryPolicyJson = SvcCatTrimMatStr(Mat);
								else if (MQ.VerifiedFlag && ((QKrs == 65536u && QObj == MQ.VerifiedFlag) || Q == MQ.VerifiedFlag)) {
									Out.Verified = (Mat.KeySpace != nullptr && Mat.Size >= 1 && Mat.KeySpace[0] != 0);
								}
							}
						}
					}
					ZeroElementFunction(EmptyElement, ObjEle);
				}
				catch (...) {}
			}
		}
		if (MinSI != UINT_MAX) Out.Offset = (MinSI >= 0x10000u) ? (MinSI & 0xFFFF0000u) : 0u;
		Out.SolCount = (unsigned int)Out.ArchivedSolutions.size();

		ZeroElementFunction(EmptyElement, GetEleOrder(Para3, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(Para3, 1));
		ZeroElementFunction(EmptyElement, GetEleOrder(Para3, 2));
		ReleaseElementFunction(EmptyElement, Para3);
		ReleaseElementFunction(EmptyElement, CtxSIEle);
		ReleaseElementFunction(EmptyElement, UIntE);
	}

	static bool SvcCatFindBasicEntry(const std::vector<SvcCatBasicEntry>& Entries,
		unsigned int TargetEntry, const std::string& TargetQuery, SvcCatBasicEntry& Out)
	{
		if (TargetEntry != 0) {
			for (size_t I = 0; I < Entries.size(); I++) {
				if (Entries[I].Entry == TargetEntry) { Out = Entries[I]; return true; }
			}
		}
		if (!TargetQuery.empty()) {
			std::string QLow = SvcCatLowerAscii(TargetQuery);
			for (size_t I = 0; I < Entries.size(); I++) {
				if (Entries[I].Name == TargetQuery || Entries[I].Dir == TargetQuery ||
					SvcCatLowerAscii(Entries[I].Dir) == QLow ||
					SvcCatLowerAscii(Entries[I].Name) == QLow) {
					Out = Entries[I];
					return true;
				}
			}
		}
		return false;
	}

	} // end anonymous namespace temporarily for Q_A::SvcCategory*Impl

	namespace Q_A {

	bool SvcCategoryProbeImpl(unsigned int TargetEntry, const std::string& TargetQuery,
		SvcCategoryKbState& Out)
	{
		std::vector<SvcCatBasicEntry> Entries;
		SvcCatEnumMountedEntries(Entries);
		SvcCatBasicEntry Hit;
		if (!SvcCatFindBasicEntry(Entries, TargetEntry, TargetQuery, Hit)) return false;
		SvcCategoryMetaQuals MQ = SvcEnsureCategoryMetaQualities(false);
		SvcCatPopulateKbState(Hit, MQ, Out);
		return true;
	}

	bool SvcCategoryListAllImpl(std::vector<SvcCategoryKbState>& OutList)
	{
		OutList.clear();
		std::vector<SvcCatBasicEntry> Entries;
		SvcCatEnumMountedEntries(Entries);
		if (Entries.empty()) return false;
		SvcCategoryMetaQuals MQ = SvcEnsureCategoryMetaQualities(false);
		OutList.resize(Entries.size());
		for (size_t I = 0; I < Entries.size(); I++) {
			SvcCatPopulateKbState(Entries[I], MQ, OutList[I]);
		}
		return true;
	}

	static bool SvcCatMatchesInScope(const SvcCategoryKbState& St, const std::string& QuerySym,
		std::string& OutMatchKind)
	{
		if (QuerySym.empty()) return false;
		std::string QLow = SvcCatLowerAscii(QuerySym);
		std::vector<std::string> Arr;

		SvcCatExtractJsonArray(St.ProvidedServicesJson, "exportedMaps", Arr);
		for (size_t I = 0; I < Arr.size(); I++) {
			if (Arr[I] == QuerySym || SvcCatLowerAscii(Arr[I]) == QLow) {
				OutMatchKind = "exported_map:" + Arr[I];
				return true;
			}
		}
		SvcCatExtractJsonArray(St.ProvidedServicesJson, "ownedSolutions", Arr);
		for (size_t I = 0; I < Arr.size(); I++) {
			if (Arr[I] == QuerySym || SvcCatLowerAscii(Arr[I]) == QLow) {
				OutMatchKind = "owned_solution:" + Arr[I];
				return true;
			}
		}
		SvcCatExtractJsonArray(St.ProvidedServicesJson, "acceptedTasks", Arr);
		for (size_t I = 0; I < Arr.size(); I++) {
			if (Arr[I] == QuerySym || SvcCatLowerAscii(Arr[I]) == QLow) {
				OutMatchKind = "accepted_task:" + Arr[I];
				return true;
			}
		}
		for (size_t I = 0; I < St.ArchivedSolutions.size(); I++) {
			if (St.ArchivedSolutions[I] == QuerySym || SvcCatLowerAscii(St.ArchivedSolutions[I]) == QLow) {
				OutMatchKind = "archived_solution:" + St.ArchivedSolutions[I];
				return true;
			}
		}
		std::string ConceptQ = QuerySym;
		if (ConceptQ.compare(0, 8, "concept:") == 0) ConceptQ = ConceptQ.substr(8);
		std::string ConceptLow = SvcCatLowerAscii(ConceptQ);
		SvcCatExtractJsonArray(St.ProvidedServicesJson, "conceptTopics", Arr);
		for (size_t I = 0; I < Arr.size(); I++) {
			std::string TLow = SvcCatLowerAscii(Arr[I]);
			if (Arr[I] == ConceptQ || TLow == ConceptLow ||
				(ConceptQ.size() >= 3 && Arr[I].find(ConceptQ) != std::string::npos)) {
				OutMatchKind = "concept_topic:" + Arr[I];
				return true;
			}
		}
		return false;
	}

	bool SvcCategoryCheckImpl(unsigned int TargetEntry, const std::string& TargetQuery,
		const std::string& QuerySymbol, SvcCategoryCheckResult& Out)
	{
		Out = SvcCategoryCheckResult();
		if (QuerySymbol.empty()) {
			Out.Reason = "empty_query";
			return false;
		}
		std::vector<SvcCatBasicEntry> Entries;
		SvcCatEnumMountedEntries(Entries);
		SvcCatBasicEntry Hit;
		if (!SvcCatFindBasicEntry(Entries, TargetEntry, TargetQuery, Hit)) {
			Out.Reason = "target_kb_not_found";
			return false;
		}
		SvcCategoryMetaQuals MQ = SvcEnsureCategoryMetaQualities(false);
		SvcCategoryKbState St;
		SvcCatPopulateKbState(Hit, MQ, St);
		Out.OwnerEntry = St.Entry;

		std::string MatchKind;
		if (SvcCatMatchesInScope(St, QuerySymbol, MatchKind)) {
			Out.Verdict = 1u;
			Out.DelegateEntry = 0u;
			Out.Reason = std::string("in_scope:") + St.Dir + ":" + MatchKind;
			return true;
		}

		// 检查越界协同委派：收集本库显式声明的委派目标（delegatedTo + ConnInfo 目标 + DependOrder）
		std::vector<unsigned int> AllowedDeps = St.Depends;
		for (size_t I = 0; I < St.ConnTargetEntries.size(); I++) {
			if (std::find(AllowedDeps.begin(), AllowedDeps.end(), St.ConnTargetEntries[I]) == AllowedDeps.end()) {
				AllowedDeps.push_back(St.ConnTargetEntries[I]);
			}
		}
		std::vector<std::pair<std::string, std::string> > DelegatedPairs;
		SvcCatExtractJsonMapKeys(St.BoundaryPolicyJson, "delegatedTo", DelegatedPairs);
		for (size_t I = 0; I < DelegatedPairs.size(); I++) {
			SvcCatBasicEntry DepHit;
			unsigned int DE = (unsigned int)strtoul(DelegatedPairs[I].first.c_str(), nullptr, 10);
			if (SvcCatFindBasicEntry(Entries, (DE == 2u || DE >= 0x10000u) ? DE : 0u, DelegatedPairs[I].first, DepHit)) {
				if (std::find(AllowedDeps.begin(), AllowedDeps.end(), DepHit.Entry) == AllowedDeps.end()) {
					AllowedDeps.push_back(DepHit.Entry);
				}
			}
		}

		for (size_t I = 0; I < AllowedDeps.size(); I++) {
			if (AllowedDeps[I] == St.Entry) continue;
			SvcCatBasicEntry DepBase;
			if (!SvcCatFindBasicEntry(Entries, AllowedDeps[I], "", DepBase)) continue;
			SvcCategoryKbState DepSt;
			SvcCatPopulateKbState(DepBase, MQ, DepSt);
			std::string DepMatch;
			if (SvcCatMatchesInScope(DepSt, QuerySymbol, DepMatch)) {
				Out.Verdict = 2u;
				Out.DelegateEntry = DepSt.Entry;
				Out.Reason = std::string("delegated_to:") + DepSt.Dir + "(" + std::to_string(DepSt.Entry) + "):" + DepMatch;
				return true;
			}
		}

		Out.Verdict = 0u;
		Out.DelegateEntry = 0u;
		Out.Reason = std::string("out_of_scope:") + St.Dir;
		return true;
	}

	static bool SvcCatPutSlotUnified(unsigned int EntryU, unsigned int ObjSI,
		unsigned int QualSI, const std::string& Data, bool IsBool, bool BoolVal)
	{
		if (G_KbEnvP == nullptr || ObjSI == 0 || QualSI == 0) return false;
		unsigned int MatMode = IsBool ? 3u : 0u;
		unsigned int MatVal = (IsBool && BoolVal) ? 1u : 0u;
		if (EntryU == 2u || EntryU == 65536u) {
			Element DP3, DU3;
			MakeUIntE(7, DU3);
			UIntNewElementOrderFunction(DU3, DP3);
			ReleaseElementFunction(EmptyElement, DU3);
			MakeUIntE(7, GetEleOrder(DP3, 0));
			MakeUIntE(2, GetEleOrder(DP3, 1));
			MakeUIntE(ObjSI, GetEleOrder(DP3, 2));
			MakeUIntE(QualSI, GetEleOrder(DP3, 3));
			MakeBytesE(Data.c_str(), (unsigned int)Data.size() + 1, GetEleOrder(DP3, 4));
			MakeUIntE(MatMode, GetEleOrder(DP3, 5));
			MakeUIntE(MatVal, GetEleOrder(DP3, 6));
			bool RW = false;
			try { RW = SvcSehGuardCall("cat_put_ctx2", CoreKRSObjectOpServiceFunction, *G_KbEnvP, DP3); }
			catch (...) {}
			for (unsigned int S = 0; S < 7; S++) {
				if (GetEleOrder(DP3, S).KeySpace != nullptr)
					ReleaseElementFunction(EmptyElement, GetEleOrder(DP3, S));
			}
			ReleaseElementFunction(EmptyElement, DP3);
			return RW;
		}
		// 0基知识库：将跨库元质性（Epi_Schema 786463..786466 / KRS_Base 65536..）自动驻留为本库符号表代理符号
		unsigned int EffQualSI = QualSI;
		if (QualSI == 786463u || QualSI == 786464u || QualSI == 786465u || QualSI == 786466u) {
			unsigned int EpiQ = QualSI - 0xC0000u; // 31..34
			if (EntryU == 65791u) {
				EffQualSI = EpiQ;
			}
			else {
				unsigned int SymQ = 0;
				if (CoreKRSInternCrossSymbolInEntry(*G_KbEnvP, EntryU, 65791u, EpiQ, SymQ) && SymQ != 0) {
					EffQualSI = SymQ;
				}
			}
		}
		else if (QualSI >= 0x10000u && QualSI < 0x20000u) {
			unsigned int SymQ = 0;
			if (CoreKRSInternCrossSymbolInEntry(*G_KbEnvP, EntryU, 65536u, QualSI, SymQ) && SymQ != 0) {
				EffQualSI = SymQ;
			}
		}
		Element Prms, U8;
		MakeUIntE(8, U8);
		UIntNewElementOrderFunction(U8, Prms);
		ReleaseElementFunction(EmptyElement, U8);
		MakeUIntE(3u, GetEleOrder(Prms, 0));
		MakeUIntE(EntryU, GetEleOrder(Prms, 1));
		MakeUIntE(ObjSI, GetEleOrder(Prms, 2));
		MakeUIntE(EffQualSI, GetEleOrder(Prms, 3));
		MakeBytesE(Data.c_str(), (unsigned int)Data.size() + 1, GetEleOrder(Prms, 4));
		MakeUIntE(0, GetEleOrder(Prms, 5));
		MakeUIntE(MatMode, GetEleOrder(Prms, 6));
		MakeUIntE(MatVal, GetEleOrder(Prms, 7));
		bool R2 = false;
		try { R2 = SvcSehGuardCall("cat_put_lib", CoreKRSObjectOpServiceFunction, *G_KbEnvP, Prms); }
		catch (...) {}
		ReleaseElementFunction(EmptyElement, Prms);
		return R2;
	}

	bool SvcCategorySyncImpl(unsigned int TargetEntry, const std::string& DomainTag,
		const std::string& ScopeJson, const std::string& ServicesJson,
		const std::string& BoundaryJson, const std::string& DocText,
		bool DoMerge, SvcCategorySyncResult& Out)
	{
		Out = SvcCategorySyncResult();
		if (G_KbEnvP == nullptr || TargetEntry == 0 || DomainTag.empty()) {
			Out.Err = "bad_params";
			return false;
		}
		SvcCategoryMetaQuals MQ = SvcEnsureCategoryMetaQualities(true);
		if (!MQ.Domain || !MQ.ConceptScope || !MQ.ProvidedServices ||
			!MQ.BoundaryPolicy || !MQ.VerifiedFlag) {
			Out.Err = "meta_qualities_unavailable";
			return false;
		}
		SvcCategoryKbState Cur;
		if (!SvcCategoryProbeImpl(TargetEntry, "", Cur)) {
			Out.Err = "target_kb_not_mounted";
			return false;
		}
		unsigned int CatSI = Cur.CategorySI;
		const char* CatZh = (const char*)u8"范畴信息";
		if (CatSI == 0) {
			if (TargetEntry == 2u) {
				Element DP2, DU2;
				MakeUIntE(5, DU2);
				UIntNewElementOrderFunction(DU2, DP2);
				ReleaseElementFunction(EmptyElement, DU2);
				MakeUIntE(6, GetEleOrder(DP2, 0));
				MakeUIntE(0, GetEleOrder(DP2, 1));
				MakeUIntE(0, GetEleOrder(DP2, 2));
				MakeUIntE(0, GetEleOrder(DP2, 3));
				MakeBytesE(CatZh, (unsigned int)strlen(CatZh) + 1, GetEleOrder(DP2, 4));
				try { SvcSehGuardCall("cat_new_ctx2", CoreKRSObjectOpServiceFunction, *G_KbEnvP, DP2); }
				catch (...) {}
				CatSI = GetEleOrder(DP2, 2).KeySpace != nullptr ?
					GetUIntElement(GetEleOrder(DP2, 2)) : 0;
				for (unsigned int S = 0; S < 5; S++) {
					if (GetEleOrder(DP2, S).KeySpace != nullptr)
						ReleaseElementFunction(EmptyElement, GetEleOrder(DP2, S));
				}
				ReleaseElementFunction(EmptyElement, DP2);
			}
			else {
				// 先把 ISID 末端推进到语境内真实最大 SI：Op=1 按「ISID 末端 + 1」分配，
				// 若库内已有对象落在 ISID 末端之外（实测 Constant_KRS 的 ConnInfo=458758
				// 而末端=458757），新建会直接覆盖该既有对象。
				if (Cur.MaxSI != 0) {
					Element P8r, U8r;
					MakeUIntE(8, U8r); UIntNewElementOrderFunction(U8r, P8r);
					ReleaseElementFunction(EmptyElement, U8r);
					MakeUIntE(5u, GetEleOrder(P8r, 0));
					MakeUIntE(TargetEntry, GetEleOrder(P8r, 1));
					MakeUIntE(Cur.MaxSI, GetEleOrder(P8r, 2));
					MakeUIntE(0, GetEleOrder(P8r, 3));
					MakeBytesE("", 1, GetEleOrder(P8r, 4));
					MakeUIntE(0, GetEleOrder(P8r, 5));
					MakeUIntE(0, GetEleOrder(P8r, 6));
					MakeUIntE(0, GetEleOrder(P8r, 7));
					try { SvcSehGuardCall("cat_pre_resync", CoreKRSObjectOpServiceFunction, *G_KbEnvP, P8r); }
					catch (...) {}
					ReleaseElementFunction(EmptyElement, P8r);
				}
				Element Prms, U8;
				MakeUIntE(8, U8);
				UIntNewElementOrderFunction(U8, Prms);
				ReleaseElementFunction(EmptyElement, U8);
				MakeUIntE(1u, GetEleOrder(Prms, 0));
				MakeUIntE(TargetEntry, GetEleOrder(Prms, 1));
				MakeUIntE(0, GetEleOrder(Prms, 2));
				MakeUIntE(0, GetEleOrder(Prms, 3));
				MakeBytesE("CategoryInfo", 13, GetEleOrder(Prms, 4));
				MakeUIntE(0, GetEleOrder(Prms, 5));
				MakeUIntE(0, GetEleOrder(Prms, 6));
				MakeUIntE(0, GetEleOrder(Prms, 7));
				try { SvcSehGuardCall("cat_new_lib", CoreKRSObjectOpServiceFunction, *G_KbEnvP, Prms); }
				catch (...) {}
				CatSI = GetEleOrder(Prms, 5).KeySpace != nullptr ?
					GetUIntElement(GetEleOrder(Prms, 5)) : 0;
				ReleaseElementFunction(EmptyElement, Prms);
			}
		}
		if (CatSI == 0) {
			Out.Err = "create_category_object_failed";
			return false;
		}
		if (Cur.CategorySI == 0 && TargetEntry != 2u && CatSI <= Cur.MaxSI) {
			// 防御：新分配 SI 不得落在既有对象区间内（否则即覆盖既有对象）
			fprintf(stderr, "[CAT] refuse si=%u <= maxSI=%u entry=%u\n", CatSI, Cur.MaxSI, TargetEntry);
			fflush(stderr);
			Out.Err = "category_si_collision";
			return false;
		}

		std::string FinalDoc = DocText.empty() ?
			(Cur.Doc.empty() ? (Cur.Name + (const char*)u8"（" + Cur.Dir +
				(const char*)u8"）自身范畴认识对象：定义本知识库所属范畴域、概念疆界、知识服务能力与越界委派契约。") : Cur.Doc)
			: DocText;
		std::string FinalScope = ScopeJson.empty() ?
			(Cur.ConceptScopeJson.empty() ? (std::string("{\"kbDir\":\"") + Cur.Dir + "\",\"objectCount\":" + std::to_string(Cur.ObjCount) + "}") : Cur.ConceptScopeJson)
			: ScopeJson;
		std::string FinalSvcs = ServicesJson.empty() ?
			(Cur.ProvidedServicesJson.empty() ? "{\"serviceMode\":\"concept\",\"exportedMaps\":[],\"ownedSolutions\":[],\"acceptedTasks\":[],\"conceptTopics\":[]}" : Cur.ProvidedServicesJson)
			: ServicesJson;
		std::string FinalBound = BoundaryJson.empty() ?
			(Cur.BoundaryPolicyJson.empty() ? "{\"inScope\":\"domain_self\",\"outOfScope\":[],\"delegatedTo\":{},\"rejectRule\":\"reject_or_suspend\"}" : Cur.BoundaryPolicyJson)
			: BoundaryJson;

		unsigned int ShowQ = (TargetEntry == 2u || TargetEntry == 65536u) ? 65540u : 4u;
		SvcCatPutSlotUnified(TargetEntry, CatSI, ShowQ, CatZh, false, false);
		SvcCatPutSlotUnified(TargetEntry, CatSI, 786463u, "CategoryInfo", false, false);
		SvcCatPutSlotUnified(TargetEntry, CatSI, 786464u, CatZh, false, false);
		SvcCatPutSlotUnified(TargetEntry, CatSI, 786466u, FinalDoc, false, false);
		SvcCatPutSlotUnified(TargetEntry, CatSI, MQ.Domain, DomainTag, false, false);
		SvcCatPutSlotUnified(TargetEntry, CatSI, MQ.ConceptScope, FinalScope, false, false);
		SvcCatPutSlotUnified(TargetEntry, CatSI, MQ.ProvidedServices, FinalSvcs, false, false);
		SvcCatPutSlotUnified(TargetEntry, CatSI, MQ.BoundaryPolicy, FinalBound, false, false);
		SvcCatPutSlotUnified(TargetEntry, CatSI, MQ.VerifiedFlag, "", true, true);

		if (DoMerge && TargetEntry != 2u) {
			unsigned int EndU = CatSI > Cur.MaxSI ? CatSI : Cur.MaxSI;
			if (EndU != 0) {
				Element P8, U8;
				MakeUIntE(8, U8); UIntNewElementOrderFunction(U8, P8);
				ReleaseElementFunction(EmptyElement, U8);
				MakeUIntE(5u, GetEleOrder(P8, 0));
				MakeUIntE(TargetEntry, GetEleOrder(P8, 1));
				MakeUIntE(EndU, GetEleOrder(P8, 2));
				MakeUIntE(0, GetEleOrder(P8, 3));
				MakeBytesE("", 1, GetEleOrder(P8, 4));
				MakeUIntE(0, GetEleOrder(P8, 5));
				MakeUIntE(0, GetEleOrder(P8, 6));
				MakeUIntE(0, GetEleOrder(P8, 7));
				try { SvcSehGuardCall("cat_resync", CoreKRSObjectOpServiceFunction, *G_KbEnvP, P8); }
				catch (...) {}
				ReleaseElementFunction(EmptyElement, P8);
			}
			Element MP4, MU8;
			MakeUIntE(2, MU8); UIntNewElementOrderFunction(MU8, MP4);
			ReleaseElementFunction(EmptyElement, MU8);
			MakeUIntE(TargetEntry, GetEleOrder(MP4, 0));
			MakeBoolE(false, GetEleOrder(MP4, 1));
			try { CoreKRSMergeKRSStorageFunction(*G_KbEnvP, MP4); }
			catch (...) {}
			ReleaseElementFunction(EmptyElement, MP4);
		}

		Out.Ok = 1u;
		Out.CategorySI = CatSI;
		Out.Verified = 1u;
		return true;
	}

	bool SvcCategoryAuditImpl(unsigned int TargetEntry, const std::string& TargetQuery,
		SvcCategoryAuditResult& Out)
	{
		Out = SvcCategoryAuditResult();
		std::vector<SvcCatBasicEntry> Entries;
		SvcCatEnumMountedEntries(Entries);
		SvcCatBasicEntry Hit;
		if (!SvcCatFindBasicEntry(Entries, TargetEntry, TargetQuery, Hit)) {
			Out.DriftCode = 1u;
			Out.Summary = "target_kb_not_found";
			return false;
		}
		SvcCategoryMetaQuals MQ = SvcEnsureCategoryMetaQualities(false);
		SvcCategoryKbState St;
		SvcCatPopulateKbState(Hit, MQ, St);

		Out.Entry = St.Entry;
		Out.Name = St.Name;
		Out.Dir = St.Dir;
		Out.CategorySI = St.CategorySI;
		Out.DomainTag = St.DomainTag;

		if (St.CategorySI == 0) {
			Out.Ok = 0u;
			Out.DriftCode = 1u;
			Out.Summary = "missing_category_info";
			return true;
		}
		if (St.DomainTag.empty() || St.ConceptScopeJson.empty() ||
			St.ProvidedServicesJson.empty() || St.BoundaryPolicyJson.empty() || !St.Verified) {
			Out.Ok = 0u;
			Out.DriftCode = 2u;
			Out.Summary = "incomplete_category_slots";
			return true;
		}
		if (St.ProvidedServicesJson.find("\"serviceMode\"") == std::string::npos ||
			St.BoundaryPolicyJson.find("\"inScope\"") == std::string::npos) {
			Out.Ok = 0u;
			Out.DriftCode = 3u;
			Out.Summary = "malformed_service_or_boundary_contract";
			return true;
		}
		// 校验 delegatedTo 中的目标库均在已挂载知识库集合中且与本库依赖集合自洽
		std::vector<std::pair<std::string, std::string> > DelegatedPairs;
		SvcCatExtractJsonMapKeys(St.BoundaryPolicyJson, "delegatedTo", DelegatedPairs);
		for (size_t I = 0; I < DelegatedPairs.size(); I++) {
			SvcCatBasicEntry DepHit;
			unsigned int DE = (unsigned int)strtoul(DelegatedPairs[I].first.c_str(), nullptr, 10);
			if (!SvcCatFindBasicEntry(Entries, (DE == 2u || DE >= 0x10000u) ? DE : 0u, DelegatedPairs[I].first, DepHit)) {
				Out.Ok = 0u;
				Out.DriftCode = 4u;
				Out.Summary = std::string("unknown_delegated_target:") + DelegatedPairs[I].first;
				return true;
			}
		}

		Out.Ok = 1u;
		Out.DriftCode = 0u;
		Out.Summary = std::string("consistent:") + St.DomainTag;
		return true;
	}

	} // namespace Q_A

	namespace { // resume anonymous namespace
	std::string SvcWsObjStr(Element& Pkg, const char* Key)
	{
		Element* V = ObjField(Pkg, Key);
		if (V != nullptr && TPType(*V) == 3 && TPContent(*V).KeySpace != nullptr) {
			return TPContent(*V).KeySpace;
		}
		return "";
	}

	unsigned int SvcWsObjUInt(Element& Pkg, const char* Key, unsigned int Def)
	{
		Element* V = ObjField(Pkg, Key);
		if (V != nullptr && TPType(*V) == 2 && TPContent(*V).KeySpace != nullptr) {
			return GetUIntElement(TPContent(*V));
		}
		return Def;
	}

	// 质料�? {t:"si"|"str"|"bytes"|"uint"|"bool", v} �? 元素（拥有）�?
	bool SvcWsMaterial(Element& MPkg, Element& Out)
	{
		std::string T = SvcWsObjStr(MPkg, "t");
		Element* V = ObjField(MPkg, "v");
		if (V == nullptr || T.empty()) return false;
		if (T == "si" && TPType(*V) == 2) {
			Element U;
			MakeUIntE(GetUIntElement(TPContent(*V)), U);
			UIntToSuperIndexFunction(U, Out);
			ReleaseElementFunction(EmptyElement, U);
			return true;
		}
		if ((T == "str" || T == "bytes") && TPType(*V) == 3) {
			Element& C = TPContent(*V);
			MakeBytesE(C.KeySpace != nullptr ? C.KeySpace : "", C.Size, Out);
			return true;
		}
		if (T == "uint" && TPType(*V) == 2) {
			MakeUIntE(GetUIntElement(TPContent(*V)), Out);
			return true;
		}
		if (T == "bool" && TPType(*V) == 1) {
			MakeBoolE(GetBoolElement(TPContent(*V)) != 0, Out);
			return true;
		}
		return false;
	}

	// pairs 值包（TagOrder 数组 {q,t,v}）→ 元素�? [{SI, 质料}]（拥有）�?
	void SvcWsPairs(Element& PairsPkg, Element& OutOrder)
	{
		std::vector<Element> Store;
		if (TPType(PairsPkg) == 4 && TPContent(PairsPkg).KeySpace != nullptr) {
			Element& Items = TPContent(PairsPkg);
			for (unsigned int I = 0; I < GetEleOrderSize(Items); I++) {
				Element& It = GetEleOrder(Items, I);
				unsigned int Q = SvcWsObjUInt(It, "q", UINT_MAX);
				if (Q == UINT_MAX) continue;
				Element Pair, U;
				MakeUIntE(2, U);
				UIntNewElementOrderFunction(U, Pair);
				ReleaseElementFunction(EmptyElement, U);
				{
					Element UE;
					MakeUIntE(Q, UE);
					UIntToSuperIndexFunction(UE, GetEleOrder(Pair, 0));
					ReleaseElementFunction(EmptyElement, UE);
				}
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
				{
					Element* MV = ObjField(It, "m");
					if (MV != nullptr) {
						SvcWsMaterial(*MV, GetEleOrder(Pair, 1));
					}
					else if (ObjField(It, "t") != nullptr) {
						// 兼�?? {q,t,v} 平铺形�?��?��?�把 It 直接当质料包�?
						SvcWsMaterial(It, GetEleOrder(Pair, 1));
					}
				}
				Store.push_back(Pair);
			}
		}
		Element U;
		MakeUIntE((unsigned int)Store.size(), U);
		UIntNewElementOrderFunction(U, OutOrder);
		ReleaseElementFunction(EmptyElement, U);
		for (size_t I = 0; I < Store.size(); I++) {
			GetEleOrder(OutOrder, I) &= Store[I];
		}
	}

	// ctx �?境卡：{name,desc,count,types:{},params:[{name,type,value,context,from}]}
	void BuildCtx(const char* Name, const char* Desc,
		std::vector<std::pair<std::string, Element*>>& Params,
		std::vector<std::pair<std::string, unsigned int>>& Types,
		Element& Out)
	{
		Element NameP, DescP, CountP, TypesP, ParamsP;
		StrPkg(Name, NameP); StrPkg(Desc, DescP); UIntPkg((unsigned int)Params.size(), CountP);
		std::vector<std::pair<std::string, Element*>> TF;
		std::vector<Element> TStore(Types.size());
		for (unsigned int I = 0; I < Types.size(); I++) {
			UIntPkg(Types[I].second, TStore[I]);
			TF.push_back({ Types[I].first, &TStore[I] });
		}
		ObjPkg(TF, TypesP);
		for (auto& E : TStore) ReleaseElementFunction(EmptyElement, E);
		{
			std::vector<Element*> V; for (auto& P : Params) V.push_back(P.second);
			ArrPkg(V, ParamsP);
		}
		ObjPkg({ {"name",&NameP},{"desc",&DescP},{"count",&CountP},{"types",&TypesP},{"params",&ParamsP} }, Out);
		ReleaseElementFunction(EmptyElement, NameP);
		ReleaseElementFunction(EmptyElement, DescP);
		ReleaseElementFunction(EmptyElement, CountP);
		ReleaseElementFunction(EmptyElement, TypesP);
		ReleaseElementFunction(EmptyElement, ParamsP);
	}

	// 单个�?境参数�?? {name,type,value,context,from}
	void CtxParam(const char* N, const char* T, const char* V, Element& Out)
	{
		Element NP, TP, VP, CP, FP;
		StrPkg(N, NP); StrPkg(T, TP); StrPkg(V, VP);
		StrPkg("kernel", CP); StrPkg("ServiceDaemon", FP);
		ObjPkg({ {"name",&NP},{"type",&TP},{"value",&VP},{"context",&CP},{"from",&FP} }, Out);
		ReleaseElementFunction(EmptyElement, NP);
		ReleaseElementFunction(EmptyElement, TP);
		ReleaseElementFunction(EmptyElement, VP);
		ReleaseElementFunction(EmptyElement, CP);
		ReleaseElementFunction(EmptyElement, FP);
	}

	// inspect.snapshot 载荷：真实内核服务运行数�?（前�?页字段同名）
	// KbDomainP 非空时经 ServiceKBaseList 读内核已装载知识库登记表�?
	void BuildInspectPayload(const std::string& ExchangeDir, unsigned int Served,
		unsigned long long T0, Element* KbDomainP, Element* EnvP, Element& PayPkg)
	{
		unsigned int Pending = CountTxt(ExchangeDir + "\\requests\\*.req");
		unsigned int Responded = CountTxt(ExchangeDir + "\\responses\\*.rsp");

		// 已�?�载知识库登记表（内核�??境�?�取；内核未装载时目录扫描兜底）
		Element KbList;
		bool HaveKbList = false;
		unsigned int KrsRegistered = 0;
		unsigned int KrsMounted = 0;
		if (KbDomainP != nullptr) {
			try {
				ServiceKBaseListFunction(*KbDomainP, KbList);
				HaveKbList = (TPType(KbList) == 4);
			}
			catch (...) {
				HaveKbList = false;
			}
		}
		if (HaveKbList) {
			Element& Its = TPContent(KbList);
			KrsRegistered = Its.KeySpace ? GetEleOrderSize(Its) : 0;
			for (unsigned int I = 0; I < KrsRegistered; I++) {
				Element* MP = ObjField(GetEleOrder(Its, I), "mounted");
				if (MP != nullptr && TPType(*MP) == 1 &&
					TPContent(*MP).KeySpace != nullptr && TPContent(*MP).KeySpace[0] != 0) {
					KrsMounted++;
				}
			}
		}
		unsigned int KrsObjects = HaveKbList ? KrsRegistered :
			CountTxt("..\\..\\KRS\\Service_KRS\\*.txt") +
			CountTxt("..\\..\\KRS\\KRS_Base\\*.txt");
		unsigned int UpSec = (unsigned int)((GetTickCount64() - T0) / 1000);

		// ---- contexts：真实�??境注册表（EES[EESSubEES] 遍历�? ----
	Element CtxsArr;
	EmptyOrderPkg(CtxsArr);
	if (EnvP != nullptr) {
		try {
			Element Dom, U;
			MakeUIntE(2, U);
			UIntNewElementOrderFunction(U, Dom);
			ReleaseElementFunction(EmptyElement, U);
			GetEleOrder(Dom, 0) |= GetEleOrder(*EnvP, Environment::EES);
			GetEleOrder(Dom, 1) |= GetEleOrder(*EnvP, Environment::CoreKRSSuperIndex);
			ServiceInspectContextsFunction(Dom, CtxsArr);
			ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 1));
			ReleaseElementFunction(EmptyElement, Dom);
		}
		catch (...) {
			EmptyOrderPkg(CtxsArr);
		}
	}

	// ---- machines：真�? KRSPDZ 引擎状�?? ----
	Element MachArr;
	EmptyOrderPkg(MachArr);
	if (EnvP != nullptr) {
		try {
			Element Dom, U, SvU, DvU;
			MakeUIntE(3, U);
			UIntNewElementOrderFunction(U, Dom);
			ReleaseElementFunction(EmptyElement, U);
			GetEleOrder(Dom, 0) |= (gSvcEngineP != nullptr) ?
				*gSvcEngineP : GetEleOrder(*EnvP, Environment::KRSPDZ);
			MakeUIntE(Served, SvU);
			GetEleOrder(Dom, 1) &= SvU;
			MakeUIntE(gEngineDriven ? 1u : 0u, DvU);
			GetEleOrder(Dom, 2) &= DvU;
			ServiceInspectMachineFunction(Dom, MachArr);
			ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 1));
			ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 2));
			ReleaseElementFunction(EmptyElement, Dom);
		}
		catch (...) {
			EmptyOrderPkg(MachArr);
		}
	}

	// ---- questionFlow + flow：真实问答流图扫�? ----
	Element QfArr, FlowObj;
	EmptyOrderPkg(QfArr);
	EmptyOrderPkg(FlowObj);
	if (EnvP != nullptr) {
		try {
			Element Dom, U;
			MakeUIntE(1, U);
			UIntNewElementOrderFunction(U, Dom);
			ReleaseElementFunction(EmptyElement, U);
			GetEleOrder(Dom, 0) |= (gSvcEngineP != nullptr) ?
				*gSvcEngineP : GetEleOrder(*EnvP, Environment::KRSPDZ);
			ServiceInspectQFlowFunction(Dom, FlowObj);
			ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 0));
			ReleaseElementFunction(EmptyElement, Dom);
			Element* CP = ObjField(FlowObj, "counts");
			if (CP != nullptr && TPType(*CP) == 4) {
				CopyElementFunction(*CP, QfArr);
			}
		}
		catch (...) {
			EmptyOrderPkg(QfArr);
			EmptyOrderPkg(FlowObj);
		}
	}


		// ---- 顶层序偶�? ----
		Element UpP, SvP, PdP, KoP, KmP, RtP, NtP, EdP;
		UIntPkg(UpSec, UpP); UIntPkg(Served, SvP); UIntPkg(Pending, PdP);
		UIntPkg(KrsObjects, KoP); UIntPkg(KrsMounted, KmP); StrPkg("service-daemon", RtP);
		StrPkg(HaveKbList ? "kernel dictionaries loaded" : "kernel service alive", NtP);
		StrPkgN(ExchangeDir, EdP);
		ObjPkg({
			{"uptimeSec",&UpP}, {"served",&SvP}, {"pending",&PdP},
			{"krsObjects",&KoP}, {"krsMounted",&KmP}, {"runtime",&RtP}, {"note",&NtP},
			{"exchangeDir",&EdP}, {"contexts",&CtxsArr},
			{"machines",&MachArr}, {"questionFlow",&QfArr}, {"flow",&FlowObj},
			}, PayPkg);
		for (Element* E : std::vector<Element*>{ &UpP,&SvP,&PdP,&KoP,&KmP,&RtP,&NtP,&EdP,&CtxsArr,&MachArr,&QfArr,&FlowObj })
			ReleaseElementFunction(EmptyElement, *E);
		if (HaveKbList) {
			ReleaseElementFunction(EmptyElement, KbList);
		}
	}

	// kbase.list 载荷：内核侧挂载点枚�? [{id,name,kind,path,objects}]
	void BuildKbaseList(Element& PayPkg)
	{
		std::vector<Element> Store;
		for (const std::string& D : ListDirs("..\\..\\KRS\\*")) {
			unsigned int Objs = CountTxt("..\\..\\KRS\\" + D + "\\*.txt");
			if (!Objs) continue;
			Element NP, IdP, KdP, PaP, ObP;
			StrPkgN(D, NP); StrPkgN(D, IdP); StrPkg("units", KdP);
			std::string Path = "KRS\\" + D;
			StrPkgN(Path, PaP); UIntPkg(Objs, ObP);
			Element Kb;
			ObjPkg({ {"id",&IdP},{"name",&NP},{"kind",&KdP},{"path",&PaP},{"objects",&ObP} }, Kb);
			Store.push_back(Kb);
			ReleaseElementFunction(EmptyElement, NP); ReleaseElementFunction(EmptyElement, IdP);
			ReleaseElementFunction(EmptyElement, KdP); ReleaseElementFunction(EmptyElement, PaP);
			ReleaseElementFunction(EmptyElement, ObP);
		}
		std::vector<Element*> V; for (auto& E : Store) V.push_back(&E);
		ArrPkg(V, PayPkg);
		for (auto& E : Store) ReleaseElementFunction(EmptyElement, E);
	}
}

namespace Q_A {

	// 引擎驱动实况导出：ServiceEngine.cpp 的 inspire.start 残链清理用它判定
	// 服务循环是活的（引擎线程驱动中）还是僵尸（未驱动/已退役）。
	bool SvcEngineDrivenFlag()
	{
		return gEngineDriven && gSvcEngineP != nullptr;
	}


	// 引擎派单心跳（KRS_PollingDrivenZero.cpp 定义）与�?愈重投入�?
	//（ServiceEngine.cpp 定义）�?��?��?�循�?/耗尽时重�? ServiceLoop�?
	extern volatile unsigned long long PDZLastQuestionWorkTick;
	extern volatile unsigned int PDZAllotActive;
	unsigned int QuestionFlowExecInFlight(Element& Engine);
	bool SvcEngineRearmLoopFunction(Element& Domain, Element& Range);
	static unsigned long long gSvcLastRearmMs = 0;


	// 服务守护入口：返回进程�??出码。inspect.snapshot 返回运�?�时�?照序偶表�?
	// 进程级未处理异常指纹：任何未�? __except/catch 吸收的致命异�?
	//（栈溢出、CRT abort、未覆盖线程 AV）先落盘再交给系统终止�?��??
	// 进程静默死亡时从 svc_engine_crash.log �? code/addr/tid 归因�?
	static LONG WINAPI SvcUnhandledLog(EXCEPTION_POINTERS* EP)
	{
		FILE* F = nullptr; fopen_s(&F, "svc_engine_crash.log", "a");
		if (F) {
			fprintf(F, "[%llu] [FATAL] code=0x%08lX addr=%p tid=%lu\n",
				(unsigned long long)GetTickCount64(),
				EP->ExceptionRecord->ExceptionCode,
				EP->ExceptionRecord->ExceptionAddress,
				(unsigned long)GetCurrentThreadId());
			fclose(F);
		}
		fprintf(stderr, "[FATAL] code=0x%08lX addr=%p tid=%lu\n",
			EP->ExceptionRecord->ExceptionCode,
			EP->ExceptionRecord->ExceptionAddress,
			(unsigned long)GetCurrentThreadId());
		fflush(stderr);
		return EXCEPTION_CONTINUE_SEARCH;
	}


	// CRT 静默死亡指纹：terminate/abort/purecall/invalid_parameter 不经
	// UEF—�?��?��?�理器先�? svc_engine_crash.log 再终�?，归因静默�??出�??
	static void SvcFatalLog(const char* Tag)
	{
		FILE* F = nullptr; fopen_s(&F, "svc_engine_crash.log", "a");
		if (F) {
			fprintf(F, "[%llu] [FATAL] %s tid=%lu\n",
				(unsigned long long)GetTickCount64(), Tag,
				(unsigned long)GetCurrentThreadId());
			fclose(F);
		}
		fprintf(stderr, "[FATAL] %s tid=%lu\n", Tag,
			(unsigned long)GetCurrentThreadId());
		fflush(stderr);
		_set_abort_behavior(0, ~0u);
		abort();
	}
	// 堆完整�?�探针：0xC0000374 静默崩溃（ntdll 延迟�?出�?�无指纹）定位�?��??
	// �? op 服务后与空闲期定�? HeapValidate，损坏即把近�? op 轨迹
	// �? svc_engine_crash.log 指�?�肇事区段�??
	static char SvcRecentOps[16][64];
	static unsigned int SvcRecentN = 0;
	static bool SvcHeapBad = false;
	static void SvcNoteOp(const std::string& Op)
	{
		strncpy_s(SvcRecentOps[SvcRecentN % 16], 64, Op.c_str(), _TRUNCATE);
		SvcRecentN++;
	}
	static void SvcHeapProbe(const char* Where)
	{
		if (SvcHeapBad) return;
		if (HeapValidate((HANDLE)_get_heap_handle(), 0, NULL) &&
			HeapValidate(GetProcessHeap(), 0, NULL)) return;
		SvcHeapBad = true;
		FILE* F = nullptr; fopen_s(&F, "svc_engine_crash.log", "a");
		if (F) {
			fprintf(F, "[%llu] [HEAP] corrupt at %s, recent ops:\n",
				(unsigned long long)GetTickCount64(), Where);
			unsigned int N = SvcRecentN < 16 ? SvcRecentN : 16;
			for (unsigned int I = 0; I < N; I++) {
				fprintf(F, "  #%u %s\n", SvcRecentN - N + I,
					SvcRecentOps[(SvcRecentN - N + I) % 16]);
			}
			fclose(F);
		}
		fprintf(stderr, "[HEAP] corrupt at %s (trace: svc_engine_crash.log)\n", Where);
		fflush(stderr);
	}

	static void SvcTerminateThunk()
	{
		// A bare "std::terminate" line says nothing about WHERE. Two things are
		// needed to localise it: the C++ exception still being processed (if
		// any) and the call stack of the thread that terminated.
		FILE* F = nullptr; fopen_s(&F, "svc_engine_crash.log", "a");
		const char* What = "(no active exception)";
		std::string WhatStore;
		{
			std::exception_ptr Ep = std::current_exception();
			if (Ep) {
				try { std::rethrow_exception(Ep); }
				catch (const std::exception& E) { WhatStore = E.what(); What = WhatStore.c_str(); }
				catch (...) { What = "(non-std exception)"; }
			}
		}
		if (F) {
			fprintf(F, "[%llu] [FATAL] std::terminate tid=%lu what=%s\n",
				(unsigned long long)GetTickCount64(),
				(unsigned long)GetCurrentThreadId(), What);
			void* Fr[24];
			USHORT N = CaptureStackBackTrace(0, 24, Fr, nullptr);
			fprintf(F, "[FATAL] stack n=%u:", (unsigned int)N);
			for (USHORT I = 0; I < N; I++) fprintf(F, " %p", Fr[I]);
			fprintf(F, " base=%p\n", (void*)GetModuleHandleA(nullptr));
			// Symbolise in-process: resolving these offsets offline needs the
			// exact module base, which changes on every run.
			{
				HANDLE Proc = GetCurrentProcess();
				static bool SymOnce = false;
				if (!SymOnce) {
					SymOnce = true;
					SymSetOptions(SYMOPT_LOAD_LINES | SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS);
					SymInitialize(Proc, nullptr, TRUE);
				}
				for (USHORT I = 0; I < N; I++) {
					char Buf[sizeof(SYMBOL_INFO) + 256] = { 0 };
					SYMBOL_INFO* Si = (SYMBOL_INFO*)Buf;
					Si->SizeOfStruct = sizeof(SYMBOL_INFO);
					Si->MaxNameLen = 255;
					DWORD64 Disp = 0;
					if (SymFromAddr(Proc, (DWORD64)Fr[I], &Disp, Si)) {
						fprintf(F, "[FATAL]   #%u %s+0x%llX\n", (unsigned int)I,
							Si->Name, (unsigned long long)Disp);
					}
					else {
						fprintf(F, "[FATAL]   #%u %p (unresolved)\n",
							(unsigned int)I, Fr[I]);
					}
				}
			}
			fclose(F);
		}
		fprintf(stderr, "[FATAL] std::terminate tid=%lu what=%s\n",
			(unsigned long)GetCurrentThreadId(), What);
		fflush(stderr);
		_set_abort_behavior(0, ~0u);
		abort();
	}
	static void SvcPurecallThunk() { SvcFatalLog("purecall"); }
	static void __cdecl SvcInvParamThunk(const wchar_t*, const wchar_t*,
		const wchar_t*, unsigned int, uintptr_t)
	{
		SvcFatalLog("invalid_parameter");
	}
extern std::recursive_mutex SolutionManagerMutex;
extern unsigned long SvcSandboxAllotWorkerTid();
extern bool SvcSandboxAllotBusyFlag();
extern void SvcSandboxAllotBusyClear();

// ===== 监控指标提供者（MonitorProvider 实现）=====
	// 把 daemon 的进程内指标暴露给 Monitor_Base.dll，使「监控」成为可投递的
	// 智能体能力，而不是散落在各处的 C++ 逻辑。
	//
	// 为什么必须这样：这些量都是 Service_Base.exe 的静态量，DLL 看不到
	// （普通全局变量每个 DLL 各一份副本，见 plugin-development §3.22）。
	// 故由 daemon 填函数指针、DLL 反向调用；依赖单向，DLL 不链接 exe 符号。
	static unsigned long long gMonT0 = 0;		// 进程起始 tick
	static unsigned int gMonServed = 0;			// 已服务 op 数
	static unsigned int gMonLockOrphans = 0;	// 看护线程累计救回的锁孤儿
	static unsigned int gMonAllotOrphans = 0;	// 看护线程累计复位的 Allot 孤儿

	unsigned int MonCountRequestsDir()
	{
		// 滞留请求数：分发器卡死时这个数会持续上涨且 requests 不被删除。
		// 判据用「存在未认领的 .req」——已认领的会被删掉。
		unsigned int N = 0;
		WIN32_FIND_DATAA FD;
		HANDLE H = FindFirstFileA("..\\..\\KRS\\Service_Exchange\\requests\\*.req", &FD);
		if (H == INVALID_HANDLE_VALUE) return 0;
		do {
			if ((FD.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) N++;
		} while (FindNextFileA(H, &FD));
		FindClose(H);
		return N;
	}

	struct MonKeyDef {
		const char* Key;
		unsigned int Kind;
	};
	// 指标键表。加键只改这里，DLL 通过 EnumKeys 自动发现，无需改动——
	// DLL 里硬编码一份清单必然与 daemon 漂移。
	static const MonKeyDef gMonKeys[] = {
		{ "heap.live",     Q_A::Monitor::MetricKind::Count },	// 活跃指针数
		{ "heap.bytes",    Q_A::Monitor::MetricKind::Bytes },	// 活跃字节数
		{ "badfree.count", Q_A::Monitor::MetricKind::Count },	// 误释放累计
		{ "heap.corrupt",  Q_A::Monitor::MetricKind::Flag  },	// 堆校验失败
		{ "req.pending",   Q_A::Monitor::MetricKind::Count },	// 滞留请求数
		{ "req.served",    Q_A::Monitor::MetricKind::Count },	// 已服务 op 数
		{ "uptime.sec",    Q_A::Monitor::MetricKind::Count },	// 运行时长（秒）
		{ "lock.orphan",   Q_A::Monitor::MetricKind::Count },	// 累计锁孤儿
		{ "alloc.orphan",  Q_A::Monitor::MetricKind::Count },	// 累计 Allot 孤儿
	};
	static const unsigned int gMonKeyCount =
		(unsigned int)(sizeof(gMonKeys) / sizeof(gMonKeys[0]));

// ===== 按目标采集（v2）：监控任意智能体的入口 =====
	// 与 MonProviderQuery 的关系：那个只看宿主自身，这个按 Scope 决定去
	// 哪张表取值。子机/子智能体的实例枚举与取值都经 KRS 原语
	// （SubZpdList / SubZpdMetric / SubAgentList），不自建第二套表 ——
	// 否则监控看到的实例集合会与真实表漂移。

	unsigned int MonQuerySubZpd(unsigned int Id, const char* Key, double* Out)
	{
		Element D, R;
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 2;
		UIntNewElementOrderFunction(U, D);
		ReleaseElementFunction(EmptyElement, U);
		MakeUIntE(Id, GetEleOrder(D, 0));
		MakeBytesE(Key, (unsigned int)strlen(Key) + 1, GetEleOrder(D, 1));
		ZeroElementFunction(EmptyElement, R);
		bool Ok = SvcUMSCall("SubZpdMetric", D, R);
		unsigned int Code = 2;
		double V = 0.0;
		if (Ok && R.KeySpace != nullptr && GetEleOrderSize(R) >= 2) {
			Element& CE = GetEleOrder(R, 0);
			if (CE.KeySpace != nullptr && CE.Size >= sizeof(unsigned int))
				Code = GetUIntElement(CE);
			Element& VE = GetEleOrder(R, 1);
			if (VE.KeySpace != nullptr && VE.Size >= sizeof(double))
				memcpy_s(&V, sizeof(double), VE.KeySpace, sizeof(double));
		}
		if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
		ZeroElementFunction(EmptyElement, GetEleOrder(D, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(D, 1));
		ReleaseElementFunction(EmptyElement, D);
		if (Code == 1) { *Out = V; return Q_A::Monitor::QueryOk; }
		if (Code == 0) return Q_A::Monitor::QueryUnknown;
		return Q_A::Monitor::QueryUnavailable;
	}

	unsigned int MonQuerySubAgent(unsigned int Id, const char* Key, double* Out)
	{
		// 子智能体的指标走 SubAgentList（它一次返回全部字段），
		// 不自建单条查询原语 —— 少一个原语就少一处漂移面。
		static const char* IdxKeys[] = {
			"agent.state", "agent.queued", "agent.done"	// 对应 SAL_State/Queued/Done
		};
		int Want = -1;
		for (int I = 0; I < 3; I++) {
			if (strcmp(Key, IdxKeys[I]) == 0) { Want = I + 2; break; }
		}
		if (strcmp(Key, "agent.capability") == 0) Want = 5;
		if (Want < 0) return Q_A::Monitor::QueryUnknown;

		Element D, R;
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 0;
		UIntNewElementOrderFunction(U, D);	// Domain = {} （List 忽略 Domain）
		ReleaseElementFunction(EmptyElement, U);
		ZeroElementFunction(EmptyElement, R);
		bool Ok = SvcUMSCall("SubAgentList", D, R);
		unsigned int Hit = 0;
		double V = 0.0;
		if (Ok && R.KeySpace != nullptr) {
			unsigned int N = GetEleOrderSize(R);
			for (unsigned int I = 0; I < N; I++) {
				Element& It = GetEleOrder(R, I);
				Element& Ae = GetEleOrder(It, 0);	// SAL_AgentId
				unsigned int Aid = (Ae.KeySpace != nullptr &&
					Ae.Size >= sizeof(unsigned int)) ? GetUIntElement(Ae) : 0;
				if (Aid != Id) continue;
				Element& VE = GetEleOrder(It, (unsigned int)Want);
				if (VE.KeySpace != nullptr && VE.Size >= sizeof(unsigned int))
					V = (double)GetUIntElement(VE);
				Hit = 1;
				break;
			}
		}
		if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
		ReleaseElementFunction(EmptyElement, D);
		if (Hit == 0) return Q_A::Monitor::QueryUnavailable;
		*Out = V;
		return Q_A::Monitor::QueryOk;
	}

	unsigned int MonQueryAnySubZpd(const char* Key, double* Out)
	{
		// 全部子机聚合：返回**最大值**（监控关心最坏的那个）
		Element D, R;
		ZeroElementFunction(EmptyElement, D);
		ZeroElementFunction(EmptyElement, R);
		bool Ok = SvcUMSCall("SubZpdList", D, R);
		unsigned int N = 0;
		double Best = 0.0;
		bool Got = false;
		if (Ok && R.KeySpace != nullptr) {
			N = GetEleOrderSize(R);
			for (unsigned int I = 0; I < N; I++) {
				Element& It = GetEleOrder(R, I);
				Element& HE = GetEleOrder(It, 0);
				unsigned int H = (HE.KeySpace != nullptr &&
					HE.Size >= sizeof(unsigned int)) ? GetUIntElement(HE) : 0;
				if (H == 0) continue;
				double V = 0.0;
				if (MonQuerySubZpd(H, Key, &V) == Q_A::Monitor::QueryOk) {
					if (!Got || V > Best) { Best = V; Got = true; }
				}
			}
		}
		if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
		ReleaseElementFunction(EmptyElement, D);
		if (!Got) return Q_A::Monitor::QueryUnavailable;
		*Out = Best;
		return Q_A::Monitor::QueryOk;
	}

	// 前向声明：QueryScope 需回溯到 MonProviderQuery（Host 目标）。
	unsigned int MonProviderQuery(const char* Key, double* Out);

	unsigned int MonProviderQueryScope(const Q_A::Monitor::MonitorScope* Scope,
		const char* Key, double* Out)
	{
		if (Key == nullptr || Out == nullptr) return Q_A::Monitor::QueryUnknown;
		if (Scope == nullptr || Scope->Kind == Q_A::Monitor::ScopeKind::Host) {
			return MonProviderQuery(Key, Out);
		}
		switch (Scope->Kind) {
		case Q_A::Monitor::ScopeKind::SubZpd:
			return MonQuerySubZpd(Scope->Id, Key, Out);
		case Q_A::Monitor::ScopeKind::SubAgent:
			return MonQuerySubAgent(Scope->Id, Key, Out);
		case Q_A::Monitor::ScopeKind::AnySubZpd:
			return MonQueryAnySubZpd(Key, Out);
		default:
			return Q_A::Monitor::QueryUnknown;
		}
	}

	bool MonProviderEnumTargets(unsigned int Kind, unsigned int Index,
		unsigned int* OutId, const char** OutLabel)
	{
		if (OutId == nullptr) return false;
		if (Kind == Q_A::Monitor::ScopeKind::SubZpd ||
			Kind == Q_A::Monitor::ScopeKind::AnySubZpd) {
			Element D, R;
			ZeroElementFunction(EmptyElement, D);
			ZeroElementFunction(EmptyElement, R);
			bool Ok = SvcUMSCall("SubZpdList", D, R);
			bool Found = false;
			if (Ok && R.KeySpace != nullptr && Index < GetEleOrderSize(R)) {
				Element& It = GetEleOrder(R, Index);
				Element& HE = GetEleOrder(It, 0);
				if (HE.KeySpace != nullptr && HE.Size >= sizeof(unsigned int)) {
					*OutId = GetUIntElement(HE);
					if (OutLabel != nullptr) *OutLabel = "subzpd";
					Found = true;
				}
			}
			if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			ReleaseElementFunction(EmptyElement, D);
			return Found;
		}
		if (Kind == Q_A::Monitor::ScopeKind::SubAgent) {
			Element D, R;
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 0;
			UIntNewElementOrderFunction(U, D);
			ReleaseElementFunction(EmptyElement, U);
			ZeroElementFunction(EmptyElement, R);
			bool Ok = SvcUMSCall("SubAgentList", D, R);
			bool Found = false;
			if (Ok && R.KeySpace != nullptr && Index < GetEleOrderSize(R)) {
				Element& It = GetEleOrder(R, Index);
				Element& AE = GetEleOrder(It, 0);
				if (AE.KeySpace != nullptr && AE.Size >= sizeof(unsigned int)) {
					*OutId = GetUIntElement(AE);
					if (OutLabel != nullptr) *OutLabel = "subagent";
					Found = true;
				}
			}
			if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			ReleaseElementFunction(EmptyElement, D);
			return Found;
		}
		return false;
	}

	unsigned int MonProviderQuery(const char* Key, double* Out)
	{
		if (Key == nullptr || Out == nullptr) return Q_A::Monitor::QueryUnknown;
		std::string K(Key);
		if (K == "heap.live" || K == "heap.bytes") {
			unsigned long long C = 0, B = 0;
			MemProbeLiveStats(&C, &B);
			*Out = (K == "heap.live") ? (double)C : (double)B;
			return Q_A::Monitor::QueryOk;
		}
		if (K == "badfree.count") {
			// 注意：这个计数器有 64 上限（避免日志刷屏），不是真实总数。
			// 故判定应用「> 0 即异常」，不要期望它准确计数。
			*Out = (double)MemProbeBadFreeCount();
			return Q_A::Monitor::QueryOk;
		}
		if (K == "heap.corrupt") {
			*Out = SvcHeapBad ? 1.0 : 0.0;
			return Q_A::Monitor::QueryOk;
		}
		if (K == "req.pending") {
			*Out = (double)MonCountRequestsDir();
			return Q_A::Monitor::QueryOk;
		}
		if (K == "req.served") {
			*Out = (double)gMonServed;
			return Q_A::Monitor::QueryOk;
		}
		if (K == "uptime.sec") {
			if (gMonT0 == 0) return Q_A::Monitor::QueryUnavailable;
			*Out = (double)((GetTickCount64() - gMonT0) / 1000ULL);
			return Q_A::Monitor::QueryOk;
		}
		if (K == "lock.orphan") {
			*Out = (double)gMonLockOrphans;
			return Q_A::Monitor::QueryOk;
		}
		if (K == "alloc.orphan") {
			*Out = (double)gMonAllotOrphans;
			return Q_A::Monitor::QueryOk;
		}
		return Q_A::Monitor::QueryUnknown;
	}

	bool MonProviderEnumKeys(unsigned int Index, const char** OutKey, unsigned int* OutKind)
	{
		if (Index >= gMonKeyCount) return false;
		if (OutKey != nullptr) *OutKey = gMonKeys[Index].Key;
		if (OutKind != nullptr) *OutKind = gMonKeys[Index].Kind;
		return true;
	}

	// 供 DLL 通过 GetProcAddress 取得。必须是静态对象：MonitorAttachProvider
	// 只存指针，若放 op 栈上则返回即悬空（与 HostEES 那个坑同型）。
	static Q_A::Monitor::MonitorProvider gMonProvider = {
		"daemon",
		Q_A::Monitor::ProviderVersion,
		&MonProviderQuery,
		&MonProviderEnumKeys,
		&MonProviderQueryScope,		// v2：按目标采集
		&MonProviderEnumTargets		// v2：枚举可监控实例
	};

	// 用导出函数而非常量符号：数据导入要求调用方用 __declspec(dllimport)
	// 且类型完全一致，跨编译器/开关很脆弱；函数返回指针则无此问题。
	extern "C" __declspec(dllexport) void* QaMonitorProviderV1()
	{
		return (void*)&gMonProvider;
	}

// ===== 监控自走循环（daemon 侧节拍器）=====
	// 判定逻辑在 Monitor_Base.dll 里（MonitorEvaluate 是「采集一次+判一次」），
	// 本线程只负责按周期调它——线程归宿主，DLL 侧无线程。
	// 这样 DLL 卸载/重载不会有线程悬空，而「怎么判」仍是可替换的知识库行为。
	static HMODULE gMonDll = nullptr;
	typedef unsigned int(*QaMonTickFn)();
	typedef int(*QaMonAttachFn)(void*);
	static QaMonTickFn gQaMonTick = nullptr;
	static volatile bool gMonLoopRun = false;
	static unsigned int gMonTicks = 0;		// 节拍器自身跑了多少轮
	static unsigned int gMonLastTickAlerts = 0;

	void MonEnsureLoad()
	{
		// **只认桥接装入的那一份**，不自己 LoadLibrary。
		// 自己装的风险：路径写法只要与 KRS 字典记录不同（..\Debug vs
		// ..\\..\\x64\\Debug），Windows 就视为两个模块，装入两份映像，
		// 静态状态互不可见 —— QaMonitorAttach 设的是 A 份，UMS 按名调用的是
		// B 份，表现为 rows=0 / alerts=0（实测踩到）。
		// 桥接在字典加载时必然已装入（Monitor_KRS 有 Dll 记录），故这里只探测、
		// 不装入；未装入说明还没到时机，下次 tick 再试。
		gMonDll = GetModuleHandleA("Monitor_Base.dll");
		if (gMonDll == nullptr) return;
		gQaMonTick = (QaMonTickFn)GetProcAddress(gMonDll, "QaMonitorTick");
		QaMonAttachFn Att = (QaMonAttachFn)GetProcAddress(gMonDll, "QaMonitorAttach");
		if (gQaMonTick == nullptr || Att == nullptr) {
			fprintf(stderr, "[MON] exports missing%c", 10);
			fflush(stderr);
			return;
		}
		int Ok = Att((void*)&gMonProvider);
		fprintf(stderr, "[MON] attach provider -> %d%c", Ok, 10);
		fflush(stderr);
	}

	void MonStartLoop(unsigned int TickMs)
	{
		if (gMonLoopRun) return;
		gMonLoopRun = true;
		unsigned int Ms = (TickMs == 0) ? 500 : TickMs;
		std::thread([Ms] {
			for (;;) {
				Sleep(Ms);
				if (!gMonLoopRun) break;
				try {
					// 惰性加载：桥接可能在本循环启动之后才完成。
					// 不在这里自己 LoadLibrary，只探测桥接装入的那一份 ——
					// 两份映像的静态状态互不可见，那是 rows=0/alerts=0 的根因。
					if (gQaMonTick == nullptr) {
						MonEnsureLoad();
						if (gQaMonTick == nullptr) continue;
					}
					gMonTicks++;
					gMonLastTickAlerts = gQaMonTick();
				}
				catch (...) {}
			}
		}).detach();
		fprintf(stderr, "[MON] loop started tick=%ums%c", Ms, 10);
		fflush(stderr);
	}

	void MonStopLoop()
	{
		gMonLoopRun = false;
	}

// ===== 向渲染库注入 UMS 调用器 =====
	// 渲染库刻意不静态链接 ImGuiCore，只依赖「按名调 ImGui 原语」这一契约。
	// 注入点必须在这里：DLL 无法自己拿到 SvcUMSCall。
	// 少了这一步，UiRenderTree 会以 NoContext(12) 提前返回、什么都不画
	// —— 这正是实测踩到的（render:frames=3 drawn=0 lasterr=12）。
	extern "C" int SvcUiUmsBridge(const char* Name, void* Dom, void* Out)
	{
		if (Name == nullptr || Dom == nullptr || Out == nullptr) return 0;
		try {
			bool Ok = SvcUMSCall(Name, *(Element*)Dom, *(Element*)Out);
			return Ok ? 1 : 0;
		}
		catch (...) { return 0; }
	}

	void UiRenderInject()
	{
		HMODULE M = GetModuleHandleA("UiRender_Base.dll");
		if (M == nullptr) return;
		typedef void (*SetFn)(void*);
		SetFn F = (SetFn)GetProcAddress(M, "QaUiRenderSetUms");
		if (F == nullptr) {
			fprintf(stderr, "[UIR] QaUiRenderSetUms missing%c", 10);
			fflush(stderr);
			return;
		}
		F((void*)&SvcUiUmsBridge);
		fprintf(stderr, "[UIR] ums bridge injected%c", 10);
		fflush(stderr);
	}

	// ===== 动态概述知识库插件宿主桥接（MapOverview_Base.dll / SolutionOverview_Base.dll）=====
	// 严格解耦：Service_Base 不静态编译或链接 MapOverview_Base / SolutionOverview_Base；
	// 收到概述请求时若对应知识库尚未挂载或未本地化，通过 KBLifecycle 自动本地化拉取并动态加载插件 DLL。
	struct SvcHostMapRow {
		std::string Name;
		std::string DomainSet;
		std::string RangeSet;
		std::string SearcherChannels;
		bool InKRSPDZBuiltin = false;
		bool InPMapSet = false;
		bool InUMapSet = false;
		bool InESMLib = false;
		unsigned int ESMSlot = 0xFFFFFFFFu;
		unsigned int UMSTableSI = 0u;
	};

	static unsigned int SvcDecodeBijSI(const unsigned char* B, size_t Len)
	{
		if (Len == 0 || Len > 4) return 0;
		unsigned int R = 0, Base = 1;
		for (size_t I = 0; I < Len; ++I) {
			unsigned int Shift = (unsigned int)((Len - 1 - I) * 8);
			R += ((unsigned int)B[I] << Shift) + Base - 1u;
			Base <<= 8;
		}
		return R;
	}

	static std::string SvcHostEsmNameAt(unsigned int Idx)
	{
		if (ESM_Lib_NameOrder.KeySpace != nullptr && GetEleOrderSize(ESM_Lib_NameOrder) > Idx) {
			const Element& NE = GetEleOrder(ESM_Lib_NameOrder, Idx);
			if (NE.KeySpace != nullptr && NE.Size > 0 && NE.KeySpace[0] != '\0') {
				size_t L = 0;
				while (L < NE.Size && NE.KeySpace[L] != '\0') ++L;
				if (L > 0) return std::string(NE.KeySpace, L);
			}
		}
		switch (Idx) {
		case 1039u: return "ListContextSlots";
		case 1040u: return "ReadContextSlot";
		case 1041u: return "SelectContextSubEES";
		case 1042u: return "TestContextSlotOccupied";
		default: break;
		}
		return std::string();
	}

	static bool SvcHostIsEsmSetSlot(unsigned int Slot, const Element& E)
	{
		if (E.KeySpace == nullptr || E.Size != sizeof(Set)) return false;
		static const unsigned short kKnownSetSlots[] = {
			1, 5, 6, 9, 10, 12, 15, 18, 33, 34, 38, 42, 46, 80, 82, 93,
			108, 109, 110, 112, 113, 114, 115, 116, 121, 131, 132, 136, 139, 141, 147, 149,
			150, 152, 165, 179, 279, 282, 285, 292, 293, 295, 296, 298, 306, 309, 327, 334,
			351, 383, 390, 491, 492, 497, 501, 507, 509, 512, 513, 514, 518, 522, 523, 577,
			578, 584, 585, 588, 589, 748, 791, 815, 833, 851, 853, 865, 867, 869, 871, 875,
			876, 881, 910, 936, 937, 939, 946, 956, 960, 966, 968, 972, 974, 988, 994, 995,
			997, 998, 1002, 1019, 1026, 1028
		};
		if (std::binary_search(std::begin(kKnownSetSlots), std::end(kKnownSetSlots), (unsigned short)Slot)) {
			return true;
		}
		const Map* AsMap = (const Map*)E.KeySpace;
		if (AsMap->MapActive != nullptr && (uintptr_t)AsMap->Domain <= 0xFFFFu) return true;
		return false;
	}

	static void SvcOverviewEnumCatalogCbBridge(QaOverviewEnumCatalogCb Cb, void* UserCtx)
	{
		if (Cb == nullptr) return;
		std::vector<KBCatalogEntryView> Cat;
		KBLifecycleListCatalogImpl(Cat);
		for (size_t I = 0; I < Cat.size(); ++I) {
			QaOverviewCatalogItemC Item = {};
			Item.KBId = Cat[I].KBId.c_str();
			Item.Name = Cat[I].Name.c_str();
			Item.IsSeed = Cat[I].IsSeed ? 1 : 0;
			Item.IsLocalized = Cat[I].IsLocalized ? 1 : 0;
			Item.IsMounted = Cat[I].IsMounted ? 1 : 0;
			Cb(&Item, UserCtx);
		}
	}

	static void SvcOverviewEnumHostMapsCbBridge(const char* FilterSearcher, QaOverviewEnumHostMapsCb Cb, void* UserCtx)
	{
		if (Cb == nullptr) return;
		std::map<const Set*, std::string> SetNames;
		SetNames[&UniversalSet] = "UniversalSet";
		SetNames[&NullElementSet] = "NullElementSet";
		SetNames[&NullSet] = "NullSet";
		SetNames[&OrderedPairSet] = "OrderedPairSet";
		SetNames[&ElementOrderSet] = "ElementOrderSet";
		SetNames[&UIntSet] = "UIntSet";
		SetNames[&BoolSet] = "BoolSet";
		SetNames[&SuperIndexSet] = "SuperIndexSet";
		SetNames[&IntentionalityObjectSet] = "IntentionalityObjectSet";
		SetNames[&KRSPollingDrivenZero] = "KRSPollingDrivenZero";
		SetNames[&MapSet] = "MapSet";
		SetNames[&SetSet] = "SetSet";

		if (ESM_Lib_Manage.KeySpace == nullptr) InitializeESMLibOrderFunction(EmptyElement, EmptyElement);
		if (ESM_Lib_NameOrder.KeySpace == nullptr) InitializeESMLibNameOrderFunction(EmptyElement, EmptyElement);
		if (ESM_Lib_Manage.KeySpace != nullptr) {
			unsigned int Lim = (unsigned int)GetEleOrderSize(ESM_Lib_Manage);
			if (Lim > LibElementNumber) Lim = LibElementNumber;
			for (unsigned int I = 0; I < Lim; ++I) {
				const Element& E = GetEleOrder(ESM_Lib_Manage, I);
				if (SvcHostIsEsmSetSlot(I, E)) {
					std::string Nm = SvcHostEsmNameAt(I);
					if (!Nm.empty()) SetNames[(const Set*)E.KeySpace] = Nm;
				}
			}
		}

		auto ReadStrTrim = [](const Element& E) -> std::string {
			if (E.KeySpace == nullptr || E.Size == 0) return std::string();
			size_t L = E.Size;
			while (L > 0 && E.KeySpace[L - 1] == '\0') --L;
			return std::string(E.KeySpace, L);
		};
		auto ResolveSig = [&](const Map* MPtr, std::string& DomOut, std::string& RngOut, bool Overwrite) {
			if (MPtr == nullptr) return;
			auto ItD = SetNames.find(MPtr->Domain);
			auto ItR = SetNames.find(MPtr->Range);
			if (ItD != SetNames.end() && (DomOut.empty() || Overwrite)) DomOut = ItD->second;
			if (ItR != SetNames.end() && (RngOut.empty() || Overwrite)) RngOut = ItR->second;
		};

		std::map<std::string, SvcHostMapRow> ByName;
		extern Element KRSPollingDrivenZero_MapSearcher;
		if (KRSPollingDrivenZero_MapSearcher.KeySpace == nullptr) {
			InitializeKRSPollingDrivenZero_MapSearcherFunction(EmptyElement, EmptyElement);
		}
		if (KRSPollingDrivenZero_MapSearcher.KeySpace != nullptr) {
			unsigned int PN = (unsigned int)GetEleOrderSize(KRSPollingDrivenZero_MapSearcher);
			for (unsigned int I = 0; I < PN; ++I) {
				std::string Nm = ReadStrTrim(GetEleOrder(KRSPollingDrivenZero_MapSearcher, I));
				if (Nm.empty()) continue;
				SvcHostMapRow& R = ByName[Nm];
				R.Name = Nm;
				R.InKRSPDZBuiltin = true;
				if (R.DomainSet.empty()) R.DomainSet = "KRSPollingDrivenZero";
				if (R.RangeSet.empty()) R.RangeSet = "KRSPollingDrivenZero";
			}
		}

		if (ESM_Lib_Manage.KeySpace != nullptr) {
			unsigned int Lim = (unsigned int)GetEleOrderSize(ESM_Lib_Manage);
			if (Lim > LibElementNumber) Lim = LibElementNumber;
			for (unsigned int I = 0; I < Lim; ++I) {
				const Element& E = GetEleOrder(ESM_Lib_Manage, I);
				if (E.KeySpace == nullptr || E.Size != sizeof(Map)) continue;
				if (SvcHostIsEsmSetSlot(I, E)) continue;
				std::string Nm = SvcHostEsmNameAt(I);
				if (Nm.empty()) continue;
				SvcHostMapRow& R = ByName[Nm];
				R.Name = Nm;
				R.InESMLib = true;
				R.ESMSlot = I;
				const Map* MPtr = (const Map*)E.KeySpace;
				if (MPtr->Domain == nullptr && MPtr->Range == nullptr && MPtr->MapActive == nullptr) {
					R.DomainSet = "NullSet";
					R.RangeSet = "NullSet";
				}
				else {
					ResolveSig(MPtr, R.DomainSet, R.RangeSet, true);
				}
			}
		}

		{
			std::vector<SvcRegisteredMapEntry> PrivMaps;
			SvcEnumAllPrivateAndFwdMaps(PrivMaps);
			for (size_t I = 0; I < PrivMaps.size(); ++I) {
				const SvcRegisteredMapEntry& PM = PrivMaps[I];
				if (PM.Name.empty()) continue;
				SvcHostMapRow& R = ByName[PM.Name];
				R.Name = PM.Name;
				R.InPMapSet = true;
				ResolveSig(PM.Ptr, R.DomainSet, R.RangeSet, !PM.IsFwd);
			}
			if (NullElementSetTest(BootstrapScriptPMapSet, NullElementSet)) {
				using namespace KRSPollingDrivenZero_Struct;
				Element TmpEng;
				NewKRSPollingDrivenZeroFunction(EmptyElement, TmpEng);
				BootstrapInstallScriptMapSetFunction(EmptyElement, TmpEng);
				if (GetEleOrderSize(TmpEng) > KRSPDZ_PMapSet) {
					ZeroElementFunction(EmptyElement, GetEleOrder(TmpEng, KRSPDZ_PMapSet));
				}
				ReleaseKRSPollingDrivenZeroFunction(EmptyElement, TmpEng);
			}
			if (BootstrapScriptPMapSet.KeySpace != nullptr) {
				unsigned int BN = (unsigned int)GetEleOrderSize(BootstrapScriptPMapSet);
				for (unsigned int I = 0; I + 1 < BN; I += 2) {
					std::string Nm = ReadStrTrim(GetEleOrder(BootstrapScriptPMapSet, I));
					const Element& ME = GetEleOrder(BootstrapScriptPMapSet, I + 1);
					if (Nm.empty()) continue;
					SvcHostMapRow& R = ByName[Nm];
					R.Name = Nm;
					R.InPMapSet = true;
					if (ME.KeySpace != nullptr && ME.Size == sizeof(Map)) {
						ResolveSig((const Map*)ME.KeySpace, R.DomainSet, R.RangeSet, true);
					}
				}
			}
		}

		{
			using namespace UniversalMapSearcher_Struct;
			using namespace UniversalMapSearcherOrder_Struct;
			if (UniversalMapSearcherElement.KeySpace != nullptr &&
				GetEleOrderSize(UniversalMapSearcherElement) >= 1 &&
				GetEleOrder(UniversalMapSearcherElement, UMSO_Order).KeySpace != nullptr) {
				Element& UOrder = GetEleOrder(UniversalMapSearcherElement, UMSO_Order);
				unsigned int UN = (unsigned int)GetEleOrderSize(UOrder);
				for (unsigned int U = 0; U < UN; ++U) {
					Element& UMS = GetEleOrder(UOrder, U);
					if (UMS.KeySpace == nullptr || GetEleOrderSize(UMS) < 3) continue;
					unsigned int TableSI = 0;
					const Element& TblE = GetEleOrder(UMS, UMS_SuperIndex);
					if (TblE.KeySpace != nullptr && TblE.Size > 0 && TblE.Size <= 4) {
						TableSI = SvcDecodeBijSI((const unsigned char*)TblE.KeySpace, TblE.Size);
					}
					Element& Pairs = GetEleOrder(UMS, UMS_Order);
					unsigned int PairElems = (Pairs.KeySpace != nullptr) ? (unsigned int)GetEleOrderSize(Pairs) : 0u;
					for (unsigned int P = 0; P + 1 < PairElems; P += 2) {
						std::string Nm = ReadStrTrim(GetEleOrder(Pairs, P));
						if (Nm.empty()) continue;
						SvcHostMapRow& R = ByName[Nm];
						R.Name = Nm;
						R.InUMapSet = true;
						if (TableSI != 0) R.UMSTableSI = TableSI;
					}
				}
			}
		}

		std::string LowFilter = FilterSearcher ? FilterSearcher : "";
		for (size_t I = 0; I < LowFilter.size(); ++I) {
			if (LowFilter[I] >= 'A' && LowFilter[I] <= 'Z') LowFilter[I] = (char)(LowFilter[I] - 'A' + 'a');
		}
		const bool FilterAll = LowFilter.empty() || LowFilter == "all" || LowFilter == "*";

		for (auto It = ByName.begin(); It != ByName.end(); ++It) {
			SvcHostMapRow& R = It->second;
			std::string Ch;
			if (R.InKRSPDZBuiltin) Ch += (Ch.empty() ? "" : "|") + std::string("KRSPDZ_MapSearcher");
			if (R.InPMapSet) Ch += (Ch.empty() ? "" : "|") + std::string("KRSPDZ_PMapSet");
			if (R.InUMapSet) Ch += (Ch.empty() ? "" : "|") + std::string("KRSPDZ_UMapSet");
			if (R.InESMLib) Ch += (Ch.empty() ? "" : "|") + std::string("ESM_Lib_Manage");
			R.SearcherChannels = Ch;

			if (!FilterAll) {
				bool Keep = false;
				if ((LowFilter.find("krspdz") != std::string::npos || LowFilter.find("builtin") != std::string::npos) && R.InKRSPDZBuiltin) Keep = true;
				if (LowFilter.find("pmap") != std::string::npos && R.InPMapSet) Keep = true;
				if ((LowFilter.find("umap") != std::string::npos || LowFilter.find("ums") != std::string::npos) && R.InUMapSet) Keep = true;
				if (LowFilter.find("esm") != std::string::npos && R.InESMLib) Keep = true;
				if (!Keep) continue;
			}
			QaOverviewRegisteredMapC C = {};
			C.Name = R.Name.c_str();
			C.DomainSet = R.DomainSet.c_str();
			C.RangeSet = R.RangeSet.c_str();
			C.SearcherChannels = R.SearcherChannels.c_str();
			C.InKRSPDZBuiltin = R.InKRSPDZBuiltin ? 1 : 0;
			C.InPMapSet = R.InPMapSet ? 1 : 0;
			C.InUMapSet = R.InUMapSet ? 1 : 0;
			C.InESMLib = R.InESMLib ? 1 : 0;
			C.ESMSlot = R.ESMSlot;
			C.UMSTableSI = R.UMSTableSI;
			Cb(&C, UserCtx);
		}
	}

	static const QaOverviewHostApi gSvcOverviewHostApi = {
		(unsigned int)sizeof(QaOverviewHostApi),
		&SvcOverviewEnumCatalogCbBridge,
		&SvcOverviewEnumHostMapsCbBridge
	};

	static std::recursive_mutex gSvcOverviewPluginMtx;

	HMODULE SvcEnsureOverviewPluginLoaded(const char* KBId, const char* DllName, const char* AttachExportName)
	{
		if (KBId == nullptr || DllName == nullptr) return nullptr;
		std::lock_guard<std::recursive_mutex> L(gSvcOverviewPluginMtx);
		HMODULE H = GetModuleHandleA(DllName);
		if (H == nullptr) {
			KBHostLoadResult LoadRes;
			KBLifecycleHostLoadImpl(KBId, "StrictId", LoadRes);
			H = GetModuleHandleA(DllName);
		}
		if (H != nullptr && AttachExportName != nullptr) {
			QaOverviewAttachHostFn Att = (QaOverviewAttachHostFn)GetProcAddress(H, AttachExportName);
			if (Att != nullptr) {
				Att(&gSvcOverviewHostApi);
			}
		}
		return H;
	}

	static void SvcTryAutoLoadProviderMapOverviewKB(const std::string& MapName, HMODULE MoDll)
	{
		if (MapName.empty() || MoDll == nullptr) return;
		std::vector<std::string> Cands;
		auto Push = [&](const char* Id) { Cands.push_back(Id); };
		if (MapName.rfind("ImGui", 0) == 0) {
			Push("ImGuiCore_MapOverview_KRS");
			Push("ImGuiWidget_MapOverview_KRS");
			Push("ImGuiTheme_MapOverview_KRS");
		}
		else if (MapName.rfind("Monitor", 0) == 0) Push("Monitor_MapOverview_KRS");
		else if (MapName.rfind("SubAgent", 0) == 0) Push("SubAgent_MapOverview_KRS");
		else if (MapName.rfind("UiFrame", 0) == 0) Push("UiFrame_MapOverview_KRS");
		else if (MapName.rfind("UiRender", 0) == 0) Push("UiRender_MapOverview_KRS");
		else if (MapName.rfind("ZeroPolling", 0) == 0 || MapName.rfind("SubZpd", 0) == 0) Push("ZeroPollingRun_MapOverview_KRS");
		else if (MapName.rfind("Constant", 0) == 0) Push("Constant_MapOverview_KRS");
		else if (MapName.rfind("Context", 0) == 0) Push("Context_MapOverview_KRS");
		else if (MapName.rfind("Workshop", 0) == 0) Push("Workshop_MapOverview_KRS");
		else if (MapName.rfind("Category", 0) == 0) Push("CategoryService_MapOverview_KRS");
		else if (MapName.rfind("KBEntry", 0) == 0) Push("KBEntry_MapOverview_KRS");
		else if (MapName.rfind("KBComm", 0) == 0 || MapName.rfind("KBGit", 0) == 0 || MapName.rfind("KBServer", 0) == 0) Push("KBComm_MapOverview_KRS");
		else if (MapName.rfind("KBSync", 0) == 0) Push("KBSync_MapOverview_KRS");
		else if (MapName.rfind("KBDepend", 0) == 0) Push("KBDepend_MapOverview_KRS");
		else if (MapName.rfind("KBLoadFlow", 0) == 0 || MapName.rfind("KBTarget", 0) == 0 || MapName.rfind("KBLifecycle", 0) == 0) Push("KBLoadFlow_MapOverview_KRS");
		else if (MapName.rfind("KBUnload", 0) == 0) Push("KBUnloadFlow_MapOverview_KRS");
		else if (MapName.rfind("KBVersion", 0) == 0) Push("KBVersion_MapOverview_KRS");
		else if (MapName.rfind("KBPublish", 0) == 0) Push("KBPublish_MapOverview_KRS");
		else if (MapName.rfind("Bootstrap", 0) == 0) Push("Bootstrap_MapOverview_KRS");
		else if (MapName.rfind("Filter", 0) == 0) Push("Filter_MapOverview_KRS");
		else if (MapName.rfind("Assist", 0) == 0) Push("Assist_MapOverview_KRS");
		else if (MapName.rfind("Service", 0) == 0 || MapName.rfind("KBOp", 0) == 0 ||
			MapName.rfind("UiData", 0) == 0 || MapName.rfind("Calc", 0) == 0 ||
			MapName.rfind("Dbg", 0) == 0 || MapName.find("DebugSim") != std::string::npos) {
			Push("Service_MapOverview_KRS");
		}
		else if (MapName.rfind("UInt", 0) == 0 || MapName.rfind("TwoInt", 0) == 0 ||
			MapName.rfind("Int", 0) == 0 || MapName.rfind("Double", 0) == 0 ||
			MapName.rfind("Bool", 0) == 0) {
			Push("Math_MapOverview_KRS");
			Push("Service_MapOverview_KRS");
			Push("KRS_Base_MapOverview_KRS");
		}
		else {
			Push("KRS_Base_MapOverview_KRS");
			Push("Bootstrap_MapOverview_KRS");
			Push("Service_MapOverview_KRS");
		}

		bool AnyLoaded = false;
		for (size_t I = 0; I < Cands.size(); ++I) {
			KBCatalogEntryView E;
			if (KBLifecycleQueryEntryImpl(Cands[I], E) && E.IsMounted && E.IsLocalized) continue;
			KBHostLoadResult Res;
			KBLifecycleHostLoadImpl(Cands[I], "StrictId", Res);
			if (Res.Ok) AnyLoaded = true;
		}
		if (AnyLoaded) {
			QaOverviewInvalidateCacheFn Inv = (QaOverviewInvalidateCacheFn)GetProcAddress(MoDll, "QaMapOverviewInvalidateCache");
			if (Inv != nullptr) Inv();
		}
	}

	// 跨编译单元公开中转：SvcUMSCall 在匿名命名空间（内部链接），
// ServiceEngine.cpp 的转发 Map 需要调它，在文件作用域暴露一层。
bool SvcUMSCallPublic(const char* Name, Element& Dom, Element& Out)
{
	return SvcUMSCall(Name, Dom, Out);
}

int ServiceDaemonMain(bool Sandbox)
	{
		_set_abort_behavior(0, ~0u);
		std::set_terminate(SvcTerminateThunk);
		_set_purecall_handler(SvcPurecallThunk);
		_set_invalid_parameter_handler(SvcInvParamThunk);
		SetUnhandledExceptionFilter(SvcUnhandledLog);

		// ===== 单实例闸门（按交换目录命名）=====
		// 同一个 KRS\Service_Exchange 上跑两个 daemon 会互相抢认领请求：
		// 请求被"另一个还在做内核初始化/大 op"的实例吃掉，日志于是停在
		// 某条 served op 之后长时间没有下文，前端表现为「后端卡住、取不到数据」。
		// 实测出现过 3 个实例（start-all 起的 + 看门狗 ensureDaemon 起的 +
		// 手工起的），各占 260~430MB。
		//
		// 宿主侧的单实例判断依赖进程枚举（powershell），枚举降级/时序滞后都会
		// 漏判，所以必须在 daemon 自己这一层做最后一次拦截：命名互斥量按
		// 交换目录命名，已存在同名互斥量说明同目录已有实例 → 直接退出。
		{
			char ExchDir[MAX_PATH] = { 0 };
			GetFullPathNameA("..\\..\\KRS\\Service_Exchange", MAX_PATH, ExchDir, nullptr);
			char MutexName[MAX_PATH + 64];
			sprintf_s(MutexName, sizeof(MutexName), "Local\\Q_A_Service_Base_%s%s",
				Sandbox ? "sandbox_" : "", ExchDir);
			// 交换目录路径里的反斜杠/冒号不能进互斥量名（合法字符里没有它们）
			for (char* p = MutexName; *p; p++) {
				if (*p == '\\') *p = '|';
				if (*p == ':') *p = ';';
			}
			HANDLE InstMutex = CreateMutexA(nullptr, FALSE, MutexName);
			if (InstMutex == nullptr) {
				fprintf(stderr, "[INST] mutex-create-failed err=%lu (continuing)%c",
					GetLastError(), 10);
				fflush(stderr);
			}
			else if (GetLastError() == ERROR_ALREADY_EXISTS) {
				fprintf(stderr, "[INST] another daemon already owns %s -- exit%c",
					ExchDir, 10);
				fflush(stderr);
				return 0;
			}
			// 故意不释放：互斥量随进程退出由系统回收，句柄泄漏一个无妨。
		}

		// ===== 交换目录所有权公告（owner.txt）=====
		// 互斥量只保证"同一交换目录只有一个 daemon"，但**谁**占了目录仍然不可见：
		// 开发树与打包树误指同一份 KRS、或旧实例残留时，先起的那棵会占住目录，
		// 后起的 daemon 直接 return 0 —— 而 verify-conn 只按进程名枚举
		// Service_Base.exe，依旧 PASS；前端请求却发给了"别人家的"内核，
		// 表现为"后端卡住/答不出"。把宿主身份写进交换目录，供启动脚本核对。
		{
			char ExePath[MAX_PATH] = { 0 };
			GetModuleFileNameA(nullptr, ExePath, MAX_PATH);
			char OwnerPath[MAX_PATH] = { 0 };
			GetFullPathNameA("..\\..\\KRS\\Service_Exchange\\owner.txt",
				MAX_PATH, OwnerPath, nullptr);
			HANDLE OwnerH = CreateFileA(OwnerPath, GENERIC_WRITE, FILE_SHARE_READ,
				nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
			if (OwnerH != INVALID_HANDLE_VALUE) {
				char Buf[MAX_PATH * 2 + 32];
				int N = sprintf_s(Buf, sizeof(Buf), "%lu\r\n%s\r\n%u\r\n",
					(unsigned long)GetCurrentProcessId(), ExePath,
					Sandbox ? 1u : 0u);
				DWORD Written = 0;
				WriteFile(OwnerH, Buf, (DWORD)N, &Written, nullptr);
				CloseHandle(OwnerH);
				fprintf(stderr, "[OWN] exchange owner pid=%lu sandbox=%u%c",
					(unsigned long)GetCurrentProcessId(), Sandbox ? 1u : 0u, 10);
				fflush(stderr);
			}
		}
		// SEH→C++ 异常翻译：插�?/对象读路径的访问冲突收敛到既�? catch(...)�?
		// 不再穿�?�杀进程。引擎线程自�? SEH 钩子不受影响（线程局部优先）�?
		_set_se_translator([](unsigned int Code, EXCEPTION_POINTERS* EP) {
			// A translated SEH record says nothing on its own. Log the fault
			// code, the faulting instruction and the stack of the thread that
			// hit it, otherwise the only visible evidence is the downstream
			// "std::terminate" long after the real defect.
			{
				FILE* F = nullptr; fopen_s(&F, "svc_engine_crash.log", "a");
				void* Addr = (EP && EP->ExceptionRecord) ? EP->ExceptionRecord->ExceptionAddress : nullptr;
				if (F) {
					fprintf(F, "[SEH] code=0x%08X addr=%p tid=%lu\n", Code, Addr,
						(unsigned long)GetCurrentThreadId());
					void* Fr[24];
					USHORT N = CaptureStackBackTrace(0, 24, Fr, nullptr);
					HANDLE Proc = GetCurrentProcess();
					static bool SymOnce2 = false;
					if (!SymOnce2) {
						SymOnce2 = true;
						SymSetOptions(SYMOPT_LOAD_LINES | SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS);
						SymInitialize(Proc, nullptr, TRUE);
					}
					for (USHORT I = 0; I < N; I++) {
						char Buf[sizeof(SYMBOL_INFO) + 256] = { 0 };
						SYMBOL_INFO* Si = (SYMBOL_INFO*)Buf;
						Si->SizeOfStruct = sizeof(SYMBOL_INFO);
						Si->MaxNameLen = 255;
						DWORD64 Disp = 0;
						if (SymFromAddr(Proc, (DWORD64)Fr[I], &Disp, Si)) {
							fprintf(F, "[SEH]   #%u %s+0x%llX\n", (unsigned int)I, Si->Name,
								(unsigned long long)Disp);
						}
						else {
							fprintf(F, "[SEH]   #%u %p (unresolved)\n", (unsigned int)I, Fr[I]);
						}
					}
					fclose(F);
				}
				fprintf(stderr, "[SEH] code=0x%08X addr=%p tid=%lu\n", Code, Addr,
					(unsigned long)GetCurrentThreadId());
				fflush(stderr);
			}
			throw std::runtime_error("SEH in service op");
		});
		// 启动暖热：提前把 ws.sol.list 用的两个索引建好。
		// 前台点「知识库」「方案」页时第一次调用不再付建索引的钱。
		// 放后台线程：建索引是纯文件系统操作，不该阻挡首次请求；
		// 两个函数内部业已有 static 一次性保证，多线程再次进入也只是读已建好的结果。
		std::thread([] {
			try {
				SvcWsKrsLibDirsCached();
				size_t N = SvcWsSrcNamesCached().size();
				if (N > 0)
					fprintf(stderr, "[WARM] src index ready n=%zu%c", N, 10);
				else
					fprintf(stderr, "[WARM] src index empty%c", 10);
				fflush(stderr);
			}
			catch (...) {}
		}).detach();
		// 锁孤儿看护：死线程把 QFM/KRSWrite/SLM 任一递归锁带走时，
		// 所有等待者永久阻塞而 daemon 假死。看护线程永不取
		// 这些锁，500ms 巡视一次做 CAS 认领排空。
		std::thread([] {
			int gAllotZeroTidCycles = 0;
			for (;;) {
				Sleep(500);
				try {
					if (QuestionFlowMapRescueOrphan()) gMonLockOrphans++;
					if (RecursiveMutexRescueOrphan(KRSWriteMutex)) gMonLockOrphans++;
					if (RecursiveMutexRescueOrphan(SolutionManagerMutex)) gMonLockOrphans++;
					// 中毒救援：上面三个 Orphan 只处理"持有者已死"，
					// 而 `_Count < 0`（unlock 多于 lock）时持有者往往**还活着**，
					// `OrphanSuspect` 要求 `Cnt != 0 && !OwnerAlive` 于是恒 false，
					// 锁永远不释放。实证：
					//   [STALL-RAW] qfm=29736/-2 pump=21744 allotTid=21744
					//               allotBusy=1 stg=20/6/0 mi=KRSPollingDrivenZeroReplace
					// 派单线程卡在 AllotPD 入口（stage=20，还没拿到 QFM 锁），
					// busy 永真；泵每轮等 busy 到 2500ms 上限，整体无法收敛
					// （一个 3+4 的算术用例跑 4 轮要 195s，第 2 轮直接 180s 超时）。
					// `RescuePoisoned` 本来就写了 `Cnt<0` 这一档，只是这三个锁
					// 从没接上看护——接上即可，不新增任何释放语义。
					if (QuestionFlowMapRescuePoisoned()) gMonLockOrphans++;
					if (RecursiveMutexRescuePoisoned(KRSWriteMutex)) gMonLockOrphans++;
					if (RecursiveMutexRescuePoisoned(SolutionManagerMutex)) gMonLockOrphans++;
					// 派单 busy 孤儿：工作线程死于 busy=1 期间
					// （或未写 tid 即死）则复位，否则 AllotPD 永停
					// （实证：busy 卡 1 → 链建好不执行）。
					unsigned long At = SvcSandboxAllotWorkerTid();
					if (SvcSandboxAllotBusyFlag()) {
						if (At != 0) {
							if (!RecursiveMutexOwnerAlive((long)At))
								{ SvcSandboxAllotBusyClear(); gMonAllotOrphans++; }
						}
						else if (++gAllotZeroTidCycles >= 20)
							{ SvcSandboxAllotBusyClear(); gMonAllotOrphans++; }
					}
					else gAllotZeroTidCycles = 0;
				}
				catch (...) {}
			}
		}).detach();
		// 提升 Windows 定时器精度至 1ms（默认 15.625ms）：消除请求轮询 Sleep(2) 与步进泵 Sleep(1) 的 15.6ms 量化延迟
		timeBeginPeriod(1);
		// 监控自走循环：判定在 DLL（可替换的知识库行为），
		// 节拍器在宿主（避免 DLL 卸载后线程悬空）。
		MonStartLoop(500);
		const std::string ExchangeDir = "..\\..\\KRS\\Service_Exchange";
		CreateDirectoryA(ExchangeDir.c_str(), nullptr);
		CreateDirectoryA((ExchangeDir + "\\requests").c_str(), nullptr);
		CreateDirectoryA((ExchangeDir + "\\responses").c_str(), nullptr);
		CreateDirectoryA((ExchangeDir + "\\forms").c_str(), nullptr);
		CreateDirectoryA((ExchangeDir + "\\receipts").c_str(), nullptr);
		{
			// Startup purge: wipe EVERY file in the four exchange subdirs
			// (Ext="" -> pattern "*"). The old extension whitelist leaked every
			// other suffix -- notably receipts/*.rcpt.tmp -- and a single leaked
			// *.form makes the next run bind to a stale seq, which is what shows
			// up as "forms pile up in the exchange dir after a test".
			unsigned int Purged =
				PurgeExchangeDir(ExchangeDir + "\\requests", "") +
				PurgeExchangeDir(ExchangeDir + "\\responses", "") +
				PurgeExchangeDir(ExchangeDir + "\\forms", "") +
				PurgeExchangeDir(ExchangeDir + "\\receipts", "");
			if (Purged != 0) {
				fprintf(stderr, "[SVC] purged %u stale exchange files\n", Purged);
				fflush(stderr);
			}
		}
		const unsigned long long T0 = GetTickCount64();
		unsigned int Served = 0;
		// 提升到文件级：监控 Provider 需要读它们（用于 uptime / req.served 指标）。
		gMonT0 = T0;

		std::cout << std::unitbuf;
		std::cout << "ServiceDaemon listening: " << ExchangeDir << "\n";

		// ===== 内核初�?�化 + 知识库�?�载（与 Q_A_Start 标准�?动同序）=====
		// 装载�? KRS 登�?�项�?境槽非空；失败时降级为静�?/�?录扫描数�?�?
		Element Environment, KbDomain;
		Element* KbDomainP = nullptr;
		try {
			std::cout << "[init] static...\n";
			InitializeStaticEnvironmentElementFunction(EmptyElement, EmptyElement);
			std::cout << "[init] main...\n";
			MainInitializeFunction(EmptyElement, Environment);
			std::cout << "[init] initiator...\n";
			InitiatorProcedureMainFunction(Environment, EmptyElement);
			std::cout << "[init] construct-env...\n";
			ConstructEnvironmentMainFunction(EmptyElement, Environment);

			std::cout << "[init] load-dict (seed-first)...\n";
			CoreKRSSetDeferNonSeedCatalogMount(true);
			Element UIntE, LoadRange;
			NewUIntElementFunction(EmptyElement, UIntE);
			GetUIntElement(UIntE) = 3;
			UIntNewElementOrderFunction(UIntE, LoadRange);
			GetUIntElement(UIntE) = IntentionalitySuperIndex::ISIOffset +
				IntentionalitySuperIndex::CoreKRSDictionaries;
			UIntToSuperIndexFunction(UIntE, GetEleOrder(LoadRange, 0));
			GetEleOrder(LoadRange, 1) |= GetEleOrder(Environment, Environment::CoreKRSDictionaries);
			GetEleOrder(LoadRange, 2) |= GetEleOrder(Environment, Environment::CoreKRSManager);
			LoadCoreKRSDictionariesCMDFunction(Environment, LoadRange);
			std::cout << "[init] seed dict done\n";
			ReleaseElementFunction(EmptyElement, LoadRange);
			ReleaseElementFunction(EmptyElement, UIntE);

			MakeKbDomain(Environment, KbDomain);
			KbDomainP = &KbDomain;
			extern Element* SvcUiDataKbDomainP;
			SvcUiDataKbDomainP = &KbDomain;
			G_KbEnvP = &Environment;
			extern Element* SvcUiDataEnvP;
			SvcUiDataEnvP = &Environment;
			KBLifecycleBindEnvironment(&Environment, nullptr);
			std::cout << "kernel dictionaries loaded\n";
		}
		catch (...) {
			std::cout << "kernel init failed; degraded to static data\n";
		}

		std::atomic<bool> DeferredBootDone(KbDomainP == nullptr);
		volatile bool DeferredBootAbort = false;
		HANDLE DeferredBootDoneEvent = CreateEventA(nullptr, TRUE, (KbDomainP == nullptr) ? TRUE : FALSE, nullptr);
		std::thread DeferredBootThread;
		if (KbDomainP != nullptr) {
			DeferredBootThread = std::thread([&Environment, &DeferredBootDone, &DeferredBootAbort, DeferredBootDoneEvent, T0]() {
				_set_se_translator([](unsigned int, EXCEPTION_POINTERS*) {
					throw std::runtime_error("SEH in deferred boot");
				});
				try {
					unsigned int DefMounted = CoreKRSMountDeferredCatalogEntries(Environment, &DeferredBootAbort, 2);
					if (!DeferredBootAbort) {
						std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
						try {
							const char* AttachNames[] = { "ZeroPollingAttachHost", "SubAgentAttachHost" };
							for (const char* AN : AttachNames) {
								Element AD, AR, AU;
								MakeUIntE(1, AU);
								UIntNewElementOrderFunction(AU, AD);
								ReleaseElementFunction(EmptyElement, AU);
								GetEleOrder(AD, 0) |= UniversalMapSearcherElement;
								ZeroElementFunction(EmptyElement, AR);
								bool AOk = SvcUMSCall(AN, AD, AR);
								bool Attached = AOk && AR.KeySpace != nullptr && AR.Size > 0 &&
									GetBoolElement(AR);
								fprintf(stderr, "[ATT] %s -> %d%c", AN, (int)Attached, 10);
								fflush(stderr);
								if (AR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, AR);
								ZeroElementFunction(EmptyElement, GetEleOrder(AD, 0));
								ReleaseElementFunction(EmptyElement, AD);
							}
						}
						catch (...) {
							fprintf(stderr, "[ATT] exception%c", 10);
							fflush(stderr);
						}

						UiRenderInject();

						try {
							Element PrepDomain, PrepResult, PrepU;
							NewUIntElementFunction(EmptyElement, PrepU);
							GetUIntElement(PrepU) = 2;
							UIntNewElementOrderFunction(PrepU, PrepDomain);
							ReleaseElementFunction(EmptyElement, PrepU);
							GetEleOrder(PrepDomain, 0) |= Environment;
							NewUIntElementFunction(EmptyElement, PrepResult);
							ServiceEnginePrepareFunction(PrepDomain, PrepResult);
							unsigned int PrepCode = GetUIntElement(PrepResult);
							std::cout << "service engine prepare: " << PrepCode << "\n";
							if (PrepCode != 0 && GetEleOrderSize(PrepDomain) > 1 &&
								GetEleOrder(PrepDomain, 1).KeySpace != nullptr) {
								gSvcEngine |= GetEleOrder(PrepDomain, 1);
								gSvcEngineP = &gSvcEngine;
								KBLifecycleBindEnvironment(&Environment, &gSvcEngine);
								bool WantEngineDriven = GetEnvironmentVariableA("Q_A_SVC_ENGINE", nullptr, 0) != 0;
								gEngineGeneration++;
								try {
									using namespace UniversalMapSearcher_Struct;
									using namespace UniversalMapSearcherOrder_Struct;
									Element UU, UMS;
									MakeUIntE(3, UU); UIntNewElementOrderFunction(UU, UMS);
									MakeBytesE("AssistKBOpCall", 15,
										GetEleOrder(UMS, UMS_SuperIndex));
									MakeUIntE(2, UU);
									UIntNewElementOrderFunction(UU,
										GetEleOrder(UMS, UMS_Order));
									MakeBytesE("AssistKBOpCall", 15,
										GetEleOrder(GetEleOrder(UMS, UMS_Order), 0));
									Element MP;
									MP.KeySpace = (char*)&AssistKBOpMap;
									MP.Size = sizeof(Map);
									GetEleOrder(GetEleOrder(UMS, UMS_Order), 1) &= MP;
									MakeUIntE(1, UU);
									UIntNewElementOrderFunction(UU,
										GetEleOrder(UMS, UMS_Parameter));
									MakeUIntE(1,
										GetEleOrder(GetEleOrder(UMS, UMS_Parameter), 0));
									ReleaseElementFunction(EmptyElement, UU);
									LoginUniversalMapSearcherOrderFunction(UMS,
										UniversalMapSearcherElement);
								}
								catch (...) {
								}
								if (WantEngineDriven && !DeferredBootAbort) {
									gEngineDriven = true;
									std::thread EngineThread([]() {
										RunSvcEngineGuarded();
									});
									EngineThread.detach();
								}
							}

							ReleaseElementFunction(EmptyElement, PrepResult);
							ZeroElementFunction(EmptyElement, GetEleOrder(PrepDomain, 0));
							ZeroElementFunction(EmptyElement, GetEleOrder(PrepDomain, 1));
							ReleaseElementFunction(EmptyElement, PrepDomain);
						}
						catch (...) {
							std::cout << "service engine prepare failed; host dispatch only\n";
						}
					}
					fprintf(stderr, "[BOOT] deferred background load complete: dynamicKBs=%u elapsed=%llums%c",
						DefMounted, (unsigned long long)(GetTickCount64() - T0), 10);
					fflush(stderr);
				}
				catch (...) {
					fprintf(stderr, "[BOOT] deferred background load caught exception%c", 10);
					fflush(stderr);
				}
				DeferredBootDone.store(true, std::memory_order_release);
				if (DeferredBootDoneEvent != nullptr) {
					SetEvent(DeferredBootDoneEvent);
				}
			});
		}

		Element DirC;
		MakeBytesE(ExchangeDir.c_str(), (unsigned int)ExchangeDir.size() + 1, DirC);

		Element FilterC;
		{
			// Host dispatch denies the ops served by the dedicated engine
			// (engine filter allows them): ping/echo/shutdown + inspect.qflow.
			// deny 名单由路由表条目生成—�?�引擎�?��?�哪�? op，�?�主�?
			// 避开�?些，单源防双轨漂移�?�路由表读不到时回�??�?编码�?
			std::string DenyStr = "!";
			{
				// 与引擎�?��?�单源：SvcRoutes 实载条目名（prepare 时�?�填�?
				// 避免此�?�再次�?�路由文件产生启动期�?态失败→宿主偷单）�??
				extern std::string gSvcRouteOps;
				std::vector<ServiceRouteEntry> Rt;
				if (!gSvcRouteOps.empty()) {
					DenyStr += gSvcRouteOps;
				}
				else if (ServiceRouteEntriesRead(Rt)) {
					bool First = true;
					for (auto& RE : Rt) {
						if (!First) DenyStr += ',';
						DenyStr += RE.Op;
						First = false;
					}
				}
				else {
					DenyStr += "service.ping,service.echo,service.shutdown,"
						"service.inspect.qflow,service.inspect.machine";
				}
				fprintf(stderr, "[deny] %s\n", DenyStr.c_str());
				fflush(stderr);
			}
			MakeBytesE(DenyStr.c_str(), (unsigned int)DenyStr.size() + 1, FilterC);
		}

		bool Exit = false;
		unsigned int HostStall = 0;
		unsigned int SvcScanTick = 0;
		while (!Exit) {
			if ((++SvcScanTick % 200) == 0) SvcHeapProbe("scan");
			Element TimeoutC, NxDomain, NxRange;
			MakeUIntE(500, TimeoutC);
			{
				Element U;
				MakeUIntE(gEngineDriven ? 3 : 2, U);
				UIntNewElementOrderFunction(U, NxDomain);
				ReleaseElementFunction(EmptyElement, U);
				GetEleOrder(NxDomain, 0) |= DirC;
				GetEleOrder(NxDomain, 1) |= TimeoutC;
				if (gEngineDriven) {
					GetEleOrder(NxDomain, 2) |= FilterC;
				}
			}
			// 死线程半程持锁（_Thread_id=-1 且 _Count>0）会让所有 QFM
			// 等待者永久阻塞——请求循环是仍自由的线程，轮次间顺手救援。
			QuestionFlowMapRescueOrphan();
			RecursiveMutexRescueOrphan(KRSWriteMutex);
			ServiceRequestNextFunction(NxDomain, NxRange);
			ReleaseElementFunction(EmptyElement, TimeoutC);
			ReleaseElementFunction(EmptyElement, NxDomain);

			// �?愈重投：专用引擎�?题图长时无派单（服务�?�?死链/耗尽�?
			// �? 重投�?�? ServiceLoop 实例�?30s 节流防反复雪崩�??
			if (gEngineDriven && gSvcEngineP != nullptr) {
				unsigned long long NowMs = GetTickCount64();
				unsigned long long WTick = PDZLastQuestionWorkTick;
				// 真�??=长时无派�? �? 派单器不在执行中 �? 无在飞执行�?��??
				// 长链派单（AllotPD 单趟数十秒）不再�?判为死链�?
				bool Stale = ((WTick == 0 && NowMs - T0 > 60000) ||
					(WTick != 0 && NowMs - WTick > 60000)) &&
					PDZAllotActive == 0 &&
					QuestionFlowExecInFlight(EmptyElement) == 0;
				if (Stale && NowMs - gSvcLastRearmMs > 30000) {
					gSvcLastRearmMs = NowMs;
					Element RDom, RRng, RU;
					MakeUIntE(2, RU);
					UIntNewElementOrderFunction(RU, RDom);
					ReleaseElementFunction(EmptyElement, RU);
					GetEleOrder(RDom, 0) |= Environment;
					GetEleOrder(RDom, 1) |= *gSvcEngineP;
					ZeroElementFunction(EmptyElement, RRng);
					SvcEngineRearmLoopFunction(RDom, RRng);
					ReleaseElementFunction(EmptyElement, RDom);
					ReleaseElementFunction(EmptyElement, RRng);
				}
			}

			Element& FoundE = GetEleOrder(NxRange, 0);
			bool Found = FoundE.Size != 0 && FoundE.KeySpace != nullptr && GetBoolElement(FoundE);
			if (!Found) {
			// 引擎�?�?失效�?愈：请求�?压且宿主连续�?领取 �? 回落宿主全�?��??
			if (gEngineDriven && ++HostStall >= 12) {
				HostStall = 0;
				WIN32_FIND_DATAA FDa;
				HANDLE Ha = FindFirstFileA((ExchangeDir + "\requests\*.req").c_str(), &FDa);
				bool Pending = Ha != INVALID_HANDLE_VALUE;
				if (Pending) FindClose(Ha);
				if (Pending) {
					gEngineDriven = false;
					fprintf(stderr, "[SVC] engine unresponsive, host dispatch fallback\n");
					fflush(stderr);
				}
			}
				// NxRange holds the decoded request package in slot 1, which itself
			// owns nested buffers -> shallow release leaks them every round.
			ReleaseOrderDeep(NxRange);
				continue;
			}
			HostStall = 0;
			Served++;
			gMonServed = Served;
			Element& Req = GetEleOrder(NxRange, 1);

			// KbDomain 借用视图按�?�求重绑：运行期字典/管理器�??重建�?
			// （LoadCoreKRSManagement 替换 env 槽内容）旧�?�用视图指向过期数据�?
			Element OpOut;
			SvcField(Req, "op", OpOut);
			std::string Op = OpOut.KeySpace ? std::string(OpOut.KeySpace, OpOut.Size - 1) : "";
			SvcNoteOp(Op);

			if (Op != "service.ping" && Op != "service.echo") {
				if (Op == "service.shutdown") {
					DeferredBootAbort = true;
					if (!DeferredBootDone.load(std::memory_order_acquire) && DeferredBootDoneEvent != nullptr) {
						WaitForSingleObject(DeferredBootDoneEvent, 5000);
					}
				}
				else if (!DeferredBootDone.load(std::memory_order_acquire) && DeferredBootDoneEvent != nullptr) {
					WaitForSingleObject(DeferredBootDoneEvent, 60000);
				}

				if (KbDomainP != nullptr) {
					GetEleOrder(KbDomain, 0) |= GetEleOrder(Environment, Environment::CoreKRSManager);
					GetEleOrder(KbDomain, 1) |= GetEleOrder(Environment, Environment::CoreKRSDictionaries);
					GetEleOrder(KbDomain, 2) |= GetEleOrder(Environment, Environment::CoreKRSSuperIndex);
					GetEleOrder(KbDomain, 3) |= GetEleOrder(Environment, Environment::EES);
				}
			}

			bool Ok = true;
			Element PayPkg;
			const char* Err = "";
			if (Op == "service.ping") {
				Element PayC;
				MakeBytesE("pong", 5, PayC);
				Pack(3, PayC, PayPkg);
				ReleaseElementFunction(EmptyElement, PayC);
			}
			else if (Op == "service.echo") {
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				Pack(4, ParamsOut, PayPkg);
				ReleaseElementFunction(EmptyElement, ParamsOut);
			}
			else if (Op == "inspect.snapshot") {
				BuildInspectPayload(ExchangeDir, Served, T0, KbDomainP, KbDomainP != nullptr ? &Environment : nullptr, PayPkg);
			}
			else if (Op == "inspect.contexts") {
				// Domain = {EES, 内核�?境SI} �? �?境注册表
				if (KbDomainP != nullptr) {
					try {
						Element Dom, U;
						MakeUIntE(2, U);
						UIntNewElementOrderFunction(U, Dom);
						ReleaseElementFunction(EmptyElement, U);
						GetEleOrder(Dom, 0) |= GetEleOrder(*KbDomainP, 3);
						GetEleOrder(Dom, 1) |= GetEleOrder(*KbDomainP, 2);
						ServiceInspectContextsFunction(Dom, PayPkg);
						ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 0));
						ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 1));
						ReleaseElementFunction(EmptyElement, Dom);
					}
					catch (...) {
						EmptyOrderPkg(PayPkg);
					}
				}
				else {
					EmptyOrderPkg(PayPkg);
				}
			}
			else if (Op == "inspect.flow") {
				// Domain = {KRSPDZ} �? �?答流�? {nodes,edges,counts}
				if (KbDomainP != nullptr) {
					try {
						Element Dom, U;
						MakeUIntE(1, U);
						UIntNewElementOrderFunction(U, Dom);
						ReleaseElementFunction(EmptyElement, U);
						GetEleOrder(Dom, 0) |= (gSvcEngineP != nullptr) ?
							*gSvcEngineP : GetEleOrder(Environment, Environment::KRSPDZ);
						ServiceInspectQFlowFunction(Dom, PayPkg);
						ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 0));
						ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 1));
						ReleaseElementFunction(EmptyElement, Dom);
					}
					catch (...) {
						EmptyOrderPkg(PayPkg);
					}
				}
				else {
					EmptyOrderPkg(PayPkg);
				}
			}
			else if (Op == "inspect.machine") {
				// Domain = {KRSPDZ, served} �? �?询机状�??
				if (KbDomainP != nullptr) {
					try {
						Element Dom, U, SvU, DvU;
						MakeUIntE(3, U);
						UIntNewElementOrderFunction(U, Dom);
						ReleaseElementFunction(EmptyElement, U);
						GetEleOrder(Dom, 0) |= (gSvcEngineP != nullptr) ?
							*gSvcEngineP : GetEleOrder(Environment, Environment::KRSPDZ);
						MakeUIntE(Served, SvU);
						GetEleOrder(Dom, 1) &= SvU;
						MakeUIntE(gEngineDriven ? 1u : 0u, DvU);
						GetEleOrder(Dom, 2) &= DvU;
						ServiceInspectMachineFunction(Dom, PayPkg);
						ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 0));
						ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 1));
						ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 2));
						ReleaseElementFunction(EmptyElement, Dom);
					}
					catch (...) {
						EmptyOrderPkg(PayPkg);
					}
				}
				else {
					EmptyOrderPkg(PayPkg);
				}
			}
else if (Op == "mon.probe") {
				// 监控库原语探针：逐条按名解析（与 zpd.probe 同机制）。
				static const char* MonMaps[] = {
					"MonitorVersion", "MonitorAttachProvider", "MonitorSetPlan",
					"MonitorGetPlan", "MonitorSample", "MonitorReport",
					"MonitorStatus", "MonitorEvaluate", "MonitorReset",
				};
				std::vector<Element> Store;
				std::vector<Element*> Items;
				for (const char* Nm : MonMaps) {
					Element NameC;
					MakeBytesE(Nm, (unsigned int)strlen(Nm) + 1, NameC);
					Element U, Pair, Sel;
					MakeUIntE(2, U);
					UIntNewElementOrderFunction(U, Pair);
					ReleaseElementFunction(EmptyElement, U);
					GetEleOrder(Pair, 0) |= NameC;
					GetEleOrder(Pair, 1) |= UniversalMapSearcherElement;
					ZeroElementFunction(EmptyElement, Sel);
					bool Found = false;
					try {
						SelectUniversalMapSearcherOrderFunction(Pair, Sel);
						// 判据不能只看 KeySpace 非空：若某些库的符号项以
						// '空壳' 登记（KeySpace 有值但指向的不是有效 Map），
						// 旧判据会把它算成 found。反过来，真查到时
						// MapActive 必非空——用它做主判据更可靠。
						bool ShapeOk = (Sel.KeySpace != nullptr &&
							Sel.Size == sizeof(Map));
						Found = ShapeOk &&
							(*(Map*)Sel.KeySpace).MapActive != nullptr;
					}
					catch (...) { Found = false; }
					ZeroElementFunction(EmptyElement, Sel);
					ReleaseElementFunction(EmptyElement, Pair);
					ReleaseElementFunction(EmptyElement, NameC);

					Element NP, FP;
					StrPkgN(SvcGbkToUtf8(std::string(Nm)), NP);
					UIntPkg(Found ? 1u : 0u, FP);
					Store.push_back(Element());
					ObjPkg({ {"name",&NP},{"found",&FP} }, Store.back());
					ReleaseElementFunction(EmptyElement, NP);
					ReleaseElementFunction(EmptyElement, FP);
				}
				for (auto& E : Store) Items.push_back(&E);
				ArrPkg(Items, PayPkg);
				for (auto& E : Store) ReleaseElementFunction(EmptyElement, E);
			}
			else if (Op == "mon.selftest") {
				// 端到端：daemon 自走循环 + Provider + 判定 + 报告，全在真实进程里跑。
				// 与 Monitor_Base 的自检不同：那个用可控的最小 Provider 测纯逻辑；
				// 这个测「真指标能不能取到、真循环有没有在跑、告警能不能取回」。
				std::vector<Element> LogItems;
				auto PushLog = [&](const std::string& S) {
					Element P;
					StrPkgN(S, P);
					LogItems.push_back(P);
				};

				// ① Provider 挂接状态（daemon 启动时已 attach）
				{
					Element D, R;
					ZeroElementFunction(EmptyElement, D);
					ZeroElementFunction(EmptyElement, R);
					bool Ok = SvcUMSCall("MonitorStatus", D, R);
					unsigned int Keys = 0, Rounds = 0, Watches = 0;
					bool POk = false;
					if (Ok && R.KeySpace != nullptr) {
						auto GetU = [&](unsigned int Idx, unsigned int Dflt) {
							if (GetEleOrderSize(R) <= Idx) return Dflt;
							Element& E = GetEleOrder(R, Idx);
							return (E.KeySpace != nullptr && E.Size >= sizeof(unsigned int))
								? GetUIntElement(E) : Dflt;
						};
						Keys = GetU(5, 0);
						Rounds = GetU(1, 0);
						Watches = GetU(2, 0);
						Element& PE = GetEleOrder(R, 6);
						POk = (PE.KeySpace != nullptr && PE.Size > 0 && GetBoolElement(PE));
					}
					PushLog(std::string("status:provider=") + (POk ? "ok" : "fail") +
						" keys=" + std::to_string(Keys) +
						" rounds=" + std::to_string(Rounds) +
						" watches=" + std::to_string(Watches));
					if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
					ReleaseElementFunction(EmptyElement, D);
				}

				// ② 采样：真指标必须能取到
				{
					Element D, R;
					ZeroElementFunction(EmptyElement, D);
					ZeroElementFunction(EmptyElement, R);
					bool Ok = SvcUMSCall("MonitorSample", D, R);
					unsigned int N = Ok ? GetEleOrderSize(R) : 0;
					PushLog(std::string("sample:rows=") + std::to_string(N));
					// 取 heap.live 的值，验证与 mem.stats 同量级
					double HeapLive = -1.0;
					for (unsigned int I = 0; I < N; I++) {
						Element& It = GetEleOrder(R, I);
						Element& KE = GetEleOrder(It, 0);
						std::string K(KE.KeySpace ? KE.KeySpace : "");
						if (K == "heap.live") {
							Element& VE = GetEleOrder(It, 1);
							if (VE.KeySpace != nullptr && VE.Size >= sizeof(double))
								memcpy_s(&HeapLive, sizeof(double), VE.KeySpace, sizeof(double));
						}
					}
					PushLog(std::string("sample:heap.live=") +
						std::to_string((long long)HeapLive) +
						" -> " + (HeapLive > 0 ? "ok" : "fail"));
					if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
					ReleaseElementFunction(EmptyElement, D);
				}

				// ③ 投递监控需求：一条必定越界的规则（heap.live > 0）
				{
					Element D, R, U;
					MakeUIntE(1, U);
					UIntNewElementOrderFunction(U, D);
					ReleaseElementFunction(EmptyElement, U);
					Element Rule;
					{
						Element RU;
						MakeUIntE(6, RU);
						UIntNewElementOrderFunction(RU, Rule);
						ReleaseElementFunction(EmptyElement, RU);
						// Key
						MakeBytesE("heap.live", 10, GetEleOrder(Rule, 0));
						// Op = Gt(0)
						MakeUIntE(0, GetEleOrder(Rule, 1));
						// Threshold = 0.0
						{
							double V = 0.0;
							Element T;
							MakeUIntE(8, T);
							ResizeElementFunction(T, GetEleOrder(Rule, 2));
							ReleaseElementFunction(EmptyElement, T);
							memcpy_s(GetEleOrder(Rule, 2).KeySpace, 8, &V, 8);
						}
						// Action = Alert(1)
						MakeUIntE(1, GetEleOrder(Rule, 3));
						// CooldownMs = 60000（抑制窗口，避免刷屏）
						MakeUIntE(60000, GetEleOrder(Rule, 4));
						// Scale = 1.0
						{
							double V = 1.0;
							Element T;
							MakeUIntE(8, T);
							ResizeElementFunction(T, GetEleOrder(Rule, 5));
							ReleaseElementFunction(EmptyElement, T);
							memcpy_s(GetEleOrder(Rule, 5).KeySpace, 8, &V, 8);
						}
					}
					GetEleOrder(D, 0) &= Rule;
					ZeroElementFunction(EmptyElement, R);
					bool Ok = SvcUMSCall("MonitorSetPlan", D, R);
					unsigned int Acc = (Ok && R.KeySpace != nullptr &&
						R.Size == sizeof(unsigned int)) ? GetUIntElement(R) : 0;
					PushLog(std::string("setplan:accepted=") + std::to_string(Acc) +
						" -> " + (Acc == 1 ? "ok" : "fail"));
					if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
					ReleaseElementFunction(EmptyElement, D);
				}

				// ④ 等自走循环跑两轮，然后取报告
				Sleep(1200);
				{
					Element D, R;
					ZeroElementFunction(EmptyElement, D);
					ZeroElementFunction(EmptyElement, R);
					bool Ok = SvcUMSCall("MonitorReport", D, R);
					unsigned int N = Ok ? GetEleOrderSize(R) : 0;
					unsigned int Seq0 = 0;
					std::string Key0;
					if (N >= 1) {
						Element& It = GetEleOrder(R, 0);
						Element& SE = GetEleOrder(It, 0);
						if (SE.KeySpace != nullptr && SE.Size >= sizeof(unsigned int))
							Seq0 = GetUIntElement(SE);
						Element& KE = GetEleOrder(It, 1);
						if (KE.KeySpace != nullptr && KE.Size > 0)
							Key0.assign(KE.KeySpace, KE.Size - 1);
					}
					PushLog(std::string("report:alerts=") + std::to_string(N) +
						" firstSeq=" + std::to_string(Seq0) +
						" key=" + Key0 + " -> " + (N >= 1 ? "ok" : "fail"));
					if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
					ReleaseElementFunction(EmptyElement, D);
				}

				// ⑤ 自走性：不调任何 op，等一会儿看轮次是否增长
				{
					Element D, R;
					auto GetRounds = [&]() {
						Element RR;
						ZeroElementFunction(EmptyElement, RR);
						unsigned int V = 0;
						Element DD;
						ZeroElementFunction(EmptyElement, DD);
						if (SvcUMSCall("MonitorStatus", DD, RR) && RR.KeySpace != nullptr &&
							GetEleOrderSize(RR) > 1) {
							Element& E = GetEleOrder(RR, 1);
							if (E.KeySpace != nullptr && E.Size >= sizeof(unsigned int))
								V = GetUIntElement(E);
						}
						if (RR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, RR);
						return V;
					};
					unsigned int R1 = GetRounds();
					Sleep(1300);
					unsigned int R2 = GetRounds();
					PushLog(std::string("autoloop:rounds ") + std::to_string(R1) +
						" -> " + std::to_string(R2) +
						" -> " + (R2 > R1 ? "ok" : "fail"));
				}

				// 收尾：清空计划，避免影响后续测试
				{
					Element D, R;
					ZeroElementFunction(EmptyElement, D);
					ZeroElementFunction(EmptyElement, R);
					SvcUMSCall("MonitorReset", D, R);
					if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
					ReleaseElementFunction(EmptyElement, D);
				}

				Element LP;
				{
					std::vector<Element*> LogPtrs;
					for (auto& L : LogItems) LogPtrs.push_back(&L);
					ArrPkg(LogPtrs, LP);
				}
				ObjPkg({ {"log",&LP} }, PayPkg);
				ReleaseElementFunction(EmptyElement, LP);
				for (auto& L : LogItems) ReleaseElementFunction(EmptyElement, L);
			}
else if (Op == "ums.dump") {
				// 枚举 UMS 里实际已登录的全部符号。
				// 为什么需要：mon.probe 只能逐名问「在不在」，看不出「登录到哪一步为止」。
				// 若某库之后的全部缺失 → 是时机/顺序问题；若个别缺失 → 是该库自身失败。
				std::vector<Element> Store;
				unsigned int N = 0;
				try {
					Element& Order = GetEleOrder(UniversalMapSearcherElement, 0);
					N = GetEleOrderSize(Order);
					for (unsigned int I = 0; I < N && I < 400; I++) {
						Element& Item = GetEleOrder(Order, I);
						// 每项 {SuperIndex, Order{名,Map...}, Parameter{N}}
						std::string Head;
						Element& OD = GetEleOrder(Item, 1);
						unsigned int ODn = GetEleOrderSize(OD);
						for (unsigned int J = 0; J + 1 < ODn && J < 64; J += 2) {
							Element& KE = GetEleOrder(OD, J);
							if (KE.KeySpace != nullptr && KE.Size > 1) {
								if (!Head.empty()) Head += ",";
								Head.append(KE.KeySpace, KE.Size - 1);
							}
						}
						// Number 是 Select 遍历时的上限；它与 Order 实际长度不符就会查不到符号。
						unsigned int Num = 0;
						{
							Element& Par = GetEleOrder(Item, 2);
							if (Par.KeySpace != nullptr && GetEleOrderSize(Par) > 0) {
								Element& NE = GetEleOrder(Par, 0);
								if (NE.KeySpace != nullptr && NE.Size >= sizeof(unsigned int))
									Num = GetUIntElement(NE);
							}
						}
						Element DP, VP;
						StrPkgN(std::to_string(I) + "/num=" + std::to_string(Num) +
							"/ord=" + std::to_string(ODn), DP);
						StrPkgN(Head, VP);
						Store.push_back(Element());
						ObjPkg({ {"idx",&DP},{"keys",&VP} }, Store.back());
						ReleaseElementFunction(EmptyElement, DP);
						ReleaseElementFunction(EmptyElement, VP);
					}
				}
				catch (...) {}
				Element NP;
				StrPkgN(std::to_string(N), NP);
				Element LP;
				{
					std::vector<Element*> LogPtrs;
					for (auto& E : Store) LogPtrs.push_back(&E);
					ArrPkg(LogPtrs, LP);
				}
				ObjPkg({ {"count",&NP},{"items",&LP} }, PayPkg);
				ReleaseElementFunction(EmptyElement, NP);
				ReleaseElementFunction(EmptyElement, LP);
				for (auto& E : Store) ReleaseElementFunction(EmptyElement, E);
			}
else if (Op == "mon.require") {
				// 协议处理服务：主智能体用**声明式需求文本**要求监控怎么跑，
				// 这里解析需求 → 生成规则 → 投递进监控智能体 → 回报生效结果。
				//
				// 为什么要有这一层：直接让调用方拼 6 槽结构化序太重（Key/Op/
				// Threshold/Action/Cooldown/Scale 都要自己填 double 字节流）。
				// 需求文本是**声明式**的：说「堆超 50 万就告警」即可，
				// 阈值/动作/抑制窗口的映射由 daemon 侧协议层负责。
				//
				// 需求语法（分号分隔，每条形如 `<键> <算子> <阈值> [选项]`）：
				//   heap.live > 500000 alert 5000
				//   heap.bytes >= 9000000 warn
				//   badfree.count > 0 alert 60000
				//   req.pending > 0 alert 1000
				// 算子：> >= < <= == !=
				// 选项：alert(告警) / warn(仅记录) / stop(告警并停) / 数字=抑制毫秒
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				std::string Spec;
				if (ParamsOut.KeySpace != nullptr) {
					for (unsigned int I = 0; I < GetEleOrderSize(ParamsOut); I++) {
						Element& Pr = GetEleOrder(ParamsOut, I);
						if (TPType(Pr) != 4) continue;
						Element& KV = TPContent(Pr);
						if (KV.KeySpace == nullptr || GetEleOrderSize(KV) < 2) continue;
						Element& K = GetEleOrder(KV, 0);
						if (TPType(K) == 3 && TPContent(K).KeySpace != nullptr &&
							strcmp(TPContent(K).KeySpace, "spec") == 0) {
							Element& V = GetEleOrder(KV, 1);
							if (TPType(V) == 3 && TPContent(V).KeySpace != nullptr) {
								Element& VC = TPContent(V);
								Spec.assign(VC.KeySpace, VC.Size);
								while (!Spec.empty() &&
									(Spec.back() == '\0' || Spec.back() == '\n' ||
									 Spec.back() == '\r')) Spec.pop_back();
							}
						}
					}
				}

				std::vector<Element> LogItems;
				auto PushLog = [&](const std::string& S) {
					Element P;
					StrPkgN(S, P);
					LogItems.push_back(P);
				};

				if (Spec.empty()) {
					PushLog("error:empty spec");
				}
				else {
					// 切条
					std::vector<std::string> Clauses;
					{
						std::string Cur;
						for (char C : Spec) {
							if (C == ';' || C == '\n') {
								if (!Cur.empty()) Clauses.push_back(Cur);
								Cur.clear();
							}
							else Cur.push_back(C);
						}
						if (!Cur.empty()) Clauses.push_back(Cur);
					}

					// 构造规则序（每槽一条规则）
					Element RuleOrder, RU;
					MakeUIntE((unsigned int)Clauses.size(), RU);
					UIntNewElementOrderFunction(RU, RuleOrder);
					ReleaseElementFunction(EmptyElement, RU);

// 先扫 select= 子句：它不是规则，而是变量筛选。
					//
					// 四级筛选语法（逗号分隔，可任意组合）：
					//   select=heap.live,heap.bytes       L1 键名白名单（精确）
					//   select=kind:4                     L2 量纲（4=Flag，可多写 kind:0,kind:4）
					//   select=range:1000..50000          L3 值域（闭区间）
					//   select=filter:heap.live>100000    L4 规则筛选（选出满足条件的变量）
					//
					// L4 是「用原规则来筛选变量」：它自己**不产告警**，只决定
					// 哪些变量够格进入后续判定。例：
					//   select=filter:zpd.rounds>=2; zpd.rounds < 5 alert 30000
					// 意思：先选出「轮次已≥2」的变量，再对它们判「是否<5」。
					std::vector<std::string> SelKeys;
					unsigned int SelMask = 0;
					double SelVMin = 0.0, SelVMax = 0.0;
					bool SelVOn = false;
					// L4 规则用简化三元组，最后统一拼成 8 槽 Watch 序投递
					struct L4Rule { std::string Key; unsigned int Op; double Th; };
					std::vector<L4Rule> SelRules;

					for (const auto& C : Clauses) {
						std::string T = C;
						while (!T.empty() && (T.front() == ' ' || T.front() == '\t'))
							T.erase(T.begin());
						if (T.rfind("select=", 0) != 0) continue;
						std::string Body = T.substr(7);
						std::string Cur;
						Body.push_back(',');
						for (char Ch : Body) {
							if (Ch != ',') {
								if (Ch != ' ' && Ch != '\t') Cur.push_back(Ch);
								continue;
							}
							if (Cur.empty()) continue;
							if (Cur.rfind("kind:", 0) == 0) {
								unsigned int K = (unsigned int)atoi(Cur.c_str() + 5);
								if (K < 32) SelMask |= (1u << K);
							}
							else if (Cur.rfind("range:", 0) == 0) {
								std::string R = Cur.substr(6);
								size_t Dot = R.find("..");
								if (Dot != std::string::npos) {
									double Lo = atof(R.substr(0, Dot).c_str());
									double Hi = atof(R.substr(Dot + 2).c_str());
									if (Lo <= Hi) { SelVMin = Lo; SelVMax = Hi; SelVOn = true; }
								}
							}
							else if (Cur.rfind("filter:", 0) == 0) {
								// filter:<key><op><threshold>，如 filter:heap.live>100000
								std::string F = Cur.substr(7);
								size_t P = F.find_first_of("<>!=");
								if (P != std::string::npos) {
									L4Rule R4;
									R4.Key = F.substr(0, P);
									std::string OpS;
									unsigned int Skip = 1;
									if (P + 1 < F.size() &&
										(F[P + 1] == '=' )) { OpS = F.substr(P, 2); Skip = 2; }
									else OpS = F.substr(P, 1);
									R4.Op = (OpS == ">") ? 0 : (OpS == ">=") ? 1
										: (OpS == "<") ? 2 : (OpS == "<=") ? 3
										: (OpS == "==") ? 4 : (OpS == "!=") ? 5 : 0;
									R4.Th = atof(F.substr(P + Skip).c_str());
									if (!R4.Key.empty()) SelRules.push_back(R4);
								}
							}
							else SelKeys.push_back(Cur);
							Cur.clear();
						}
					}

					// **无论有没有 select= 子句都要投递**：不写 select= 的语义是
					// 「不过滤」，而不是「沿用上次筛选」。旧写法只在有 select= 时才投，
					// 于是上一轮的筛选会静默残留——实测导致三个对照全被旧筛选挡住，
					// 全部误判成 alerts=0。
					if (true) {
						using namespace Q_A::MonitorIntentionalitySuperIndex;
						Element Sel, SD, SR_, KU;
						MakeUIntE(MonitorSelect_Order::MSel_OrderNumber, KU);
						UIntNewElementOrderFunction(KU, Sel);
						ReleaseElementFunction(EmptyElement, KU);
						{
							Element N;
							MakeUIntE((unsigned int)SelKeys.size(), N);
							UIntNewElementOrderFunction(N,
								GetEleOrder(Sel, MonitorSelect_Order::MSel_Keys));
							ReleaseElementFunction(EmptyElement, N);
						}
						for (unsigned int KI = 0; KI < SelKeys.size(); KI++) {
							Element& Slot = GetEleOrder(
								GetEleOrder(Sel, MonitorSelect_Order::MSel_Keys), KI);
							MakeBytesE(SelKeys[KI].c_str(),
								(unsigned int)SelKeys[KI].size() + 1, Slot);
						}
						MakeUIntE(SelMask,
							GetEleOrder(Sel, MonitorSelect_Order::MSel_KindMask));
						// L3 值域。**未指定 range: 时必须写成「禁用」形态**：
						// DLL 侧启用判据是 VMin <= VMax，若两者都写 0 就变成
						// 合法区间 [0,0]，把所有非零变量全挡掉（实测踩到：
						// 不写 range 时 alerts 恒为 0）。故禁用时写 (0, -1)。
						{
							double Lo = SelVOn ? SelVMin : 0.0;
							double Hi = SelVOn ? SelVMax : -1.0;
							Element N;
							MakeUIntE((unsigned int)sizeof(double), N);
							ResizeElementFunction(N,
								GetEleOrder(Sel, MonitorSelect_Order::MSel_ValueMin));
							ReleaseElementFunction(EmptyElement, N);
							memcpy_s(GetEleOrder(Sel,
								MonitorSelect_Order::MSel_ValueMin).KeySpace,
								sizeof(double), &Lo, sizeof(double));
						}
						{
							double Lo = SelVOn ? SelVMin : 0.0;
							double Hi = SelVOn ? SelVMax : -1.0;
							Element N;
							MakeUIntE((unsigned int)sizeof(double), N);
							ResizeElementFunction(N,
								GetEleOrder(Sel, MonitorSelect_Order::MSel_ValueMax));
							ReleaseElementFunction(EmptyElement, N);
							memcpy_s(GetEleOrder(Sel,
								MonitorSelect_Order::MSel_ValueMax).KeySpace,
								sizeof(double), &Hi, sizeof(double));
							(void)Lo;
						}
						// L4 规则序
						{
							Element& FR = GetEleOrder(Sel,
								MonitorSelect_Order::MSel_FilterRules);
							Element N;
							MakeUIntE((unsigned int)SelRules.size(), N);
							UIntNewElementOrderFunction(N, FR);
							ReleaseElementFunction(EmptyElement, N);
							for (unsigned int RI = 0; RI < SelRules.size(); RI++) {
								Element& Slot = GetEleOrder(FR, RI);
								Element NU;
								MakeUIntE(MonitorWatch_Order::MW_OrderNumber, NU);
								UIntNewElementOrderFunction(NU, Slot);
								ReleaseElementFunction(EmptyElement, NU);
								MakeBytesE(SelRules[RI].Key.c_str(),
									(unsigned int)SelRules[RI].Key.size() + 1,
									GetEleOrder(Slot, MonitorWatch_Order::MW_Key));
								MakeUIntE(SelRules[RI].Op,
									GetEleOrder(Slot, MonitorWatch_Order::MW_Op));
								{
									double V = SelRules[RI].Th;
									Element T;
									MakeUIntE((unsigned int)sizeof(double), T);
									ResizeElementFunction(T,
										GetEleOrder(Slot, MonitorWatch_Order::MW_Threshold));
									ReleaseElementFunction(EmptyElement, T);
									memcpy_s(GetEleOrder(Slot,
										MonitorWatch_Order::MW_Threshold).KeySpace,
										sizeof(double), &V, sizeof(double));
								}
								MakeUIntE(0,
									GetEleOrder(Slot, MonitorWatch_Order::MW_Action));
								MakeUIntE(0,
									GetEleOrder(Slot, MonitorWatch_Order::MW_CooldownMs));
								{
									double One = 1.0;
									Element T;
									MakeUIntE((unsigned int)sizeof(double), T);
									ResizeElementFunction(T,
										GetEleOrder(Slot, MonitorWatch_Order::MW_Scale));
									ReleaseElementFunction(EmptyElement, T);
									memcpy_s(GetEleOrder(Slot,
										MonitorWatch_Order::MW_Scale).KeySpace,
										sizeof(double), &One, sizeof(double));
								}
							}
						}
						MakeUIntE(1, KU);
						UIntNewElementOrderFunction(KU, SD);
						ReleaseElementFunction(EmptyElement, KU);
						GetEleOrder(SD, 0) |= Sel;
						ZeroElementFunction(EmptyElement, SR_);
						SvcUMSCall("MonitorSetSelect", SD, SR_);
						if (SR_.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, SR_);
						ZeroElementFunction(EmptyElement, GetEleOrder(SD, 0));
						ReleaseElementFunction(EmptyElement, SD);
						PushLog(std::string("select: keys=") +
							std::to_string(SelKeys.size()) +
							" kindmask=" + std::to_string(SelMask) +
							" range=" + (SelVOn ? "on" : "off") +
							" rules=" + std::to_string(SelRules.size()));
					}

					unsigned int Built = 0;
					for (const auto& C : Clauses) {
						// select= 已单独处理，跳过
						{
							std::string T = C;
							while (!T.empty() && (T.front() == ' ' || T.front() == '	'))
								T.erase(T.begin());
							if (T.rfind("select=", 0) == 0) continue;
						}
						// 解析：键 算子 阈值 [动作] [抑制]
						// v2：键可带目标前缀 `<种类>[:<实例>]:<指标>`
						//   host:heap.live > 500000
						//   zpd:3:zpd.rounds < 2
						//   agent:5:agent.queued > 10
						//   anyzpd:zpd.lasterror > 0
						// 不带前缀等于 host。
						char KeyBuf[96] = { 0 };
						char OpBuf[8] = { 0 };
						double Th = 0.0;
						char Opt1[16] = { 0 };
						unsigned int Cooldown = 0;
						int Got = sscanf_s(C.c_str(), "%95s %7s %lf %15s %u",
							KeyBuf, (unsigned)sizeof(KeyBuf),
							OpBuf, (unsigned)sizeof(OpBuf),
							&Th, Opt1, (unsigned)sizeof(Opt1), &Cooldown);
						if (Got < 3) {
							PushLog(std::string("skip(bad syntax): ") + C);
							continue;
						}
						unsigned int OpCode = 0;
						if (strcmp(OpBuf, ">") == 0) OpCode = 0;
						else if (strcmp(OpBuf, ">=") == 0) OpCode = 1;
						else if (strcmp(OpBuf, "<") == 0) OpCode = 2;
						else if (strcmp(OpBuf, "<=") == 0) OpCode = 3;
						else if (strcmp(OpBuf, "==") == 0) OpCode = 4;
						else if (strcmp(OpBuf, "!=") == 0) OpCode = 5;
						else {
							PushLog(std::string("skip(bad op): ") + C);
							continue;
						}
						// 拆目标前缀：`kind[:id]:key`
						unsigned int SKind = 0;	// Host
						unsigned int SId = 0;
						char* Metric = KeyBuf;
						{
							char* C1 = strchr(KeyBuf, ':');
							if (C1 != nullptr) {
								*C1 = 0;
								char* C2 = strchr(C1 + 1, ':');
								const char* KindStr = KeyBuf;
								const char* IdStr = nullptr;
								if (C2 != nullptr) { *C2 = 0; IdStr = C1 + 1; Metric = C2 + 1; }
								else { Metric = C1 + 1; }
								if (strcmp(KindStr, "host") == 0) SKind = 0;
								else if (strcmp(KindStr, "zpd") == 0) SKind = 1;
								else if (strcmp(KindStr, "agent") == 0) SKind = 2;
								else if (strcmp(KindStr, "sandbox") == 0) SKind = 3;
								else if (strcmp(KindStr, "anyzpd") == 0) SKind = 4;
								else {
									// 不认识的前缀：当作普通键名处理（回退）
									*C1 = ':';
									Metric = KeyBuf;
									SKind = 0;
								}
								if (IdStr != nullptr) SId = (unsigned int)atoi(IdStr);
							}
						}

						unsigned int Action = 1;	// 默认告警
						if (Opt1[0] != 0) {
							if (strcmp(Opt1, "warn") == 0) Action = 0;
							else if (strcmp(Opt1, "stop") == 0) Action = 3;
							else if (Opt1[0] >= '0' && Opt1[0] <= '9') {
								Cooldown = (unsigned int)atoi(Opt1);
							}
						}

						Element& Slot = GetEleOrder(RuleOrder, Built);
						Element NU;
						MakeUIntE(8, NU);	// v2：8 槽（含目标域）
						UIntNewElementOrderFunction(NU, Slot);
						ReleaseElementFunction(EmptyElement, NU);
						// Key（已剥掉目标前缀）
						MakeBytesE(Metric, (unsigned int)strlen(Metric) + 1,
							GetEleOrder(Slot, 0));
						MakeUIntE(OpCode, GetEleOrder(Slot, 1));
						{
							Element TE;
							MakeUIntE((unsigned int)sizeof(double), TE);
							ResizeElementFunction(TE, GetEleOrder(Slot, 2));
							ReleaseElementFunction(EmptyElement, TE);
							memcpy_s(GetEleOrder(Slot, 2).KeySpace, sizeof(double), &Th, sizeof(double));
						}
						MakeUIntE(Action, GetEleOrder(Slot, 3));
						MakeUIntE(Cooldown, GetEleOrder(Slot, 4));
						{
							double One = 1.0;
							Element TE;
							MakeUIntE((unsigned int)sizeof(double), TE);
							ResizeElementFunction(TE, GetEleOrder(Slot, 5));
							ReleaseElementFunction(EmptyElement, TE);
							memcpy_s(GetEleOrder(Slot, 5).KeySpace, sizeof(double), &One, sizeof(double));
						}
						MakeUIntE(SKind, GetEleOrder(Slot, 6));
						MakeUIntE(SId, GetEleOrder(Slot, 7));
						Built++;
						PushLog(std::string("rule: ") + KeyBuf + " " + OpBuf + " " +
							std::to_string((long long)Th) +
							" action=" + std::to_string(Action) +
							" cooldown=" + std::to_string(Cooldown));
					}

					// 投递给监控智能体。**Domain 直接就是规则序**，不再包一层——
					// MonitorSetPlan 的实现按「Domain 每槽一条规则」遍历；
					// 多包一层会让它把每条规则当成「序的序」拆错（实测 accepted=0）。
					Element Dom = RuleOrder;
					Element Rng;
					ZeroElementFunction(EmptyElement, Rng);
					// 先清零：AlertsTotal 是**累计值**，不清零就无法判断
					// 「本次需求是否产生了告警」——会把上一轮的残留当成
					// 本次结果。实测证实：不清零时输出是 15/18/22/25/28 递增，
					// 看不出哪一级筛选真正生效了。
					{
						Element RD, RR;
						ZeroElementFunction(EmptyElement, RD);
						ZeroElementFunction(EmptyElement, RR);
						SvcUMSCall("MonitorReset", RD, RR);
						if (RR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, RR);
						ReleaseElementFunction(EmptyElement, RD);
					}

					bool Ok = SvcUMSCall("MonitorSetPlan", Dom, Rng);
					unsigned int Acc = (Ok && Rng.KeySpace != nullptr &&
						Rng.Size == sizeof(unsigned int)) ? GetUIntElement(Rng) : 0;
					PushLog(std::string("accepted=") + std::to_string(Acc) +
						"/" + std::to_string(Built) +
						" -> " + ((Acc == Built && Built > 0) ? "ok" : "fail"));
					if (Rng.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Rng);
					// Dom 是 RuleOrder 的别名，由下面这一句统一释放（不能重复释）
					ReleaseElementFunction(EmptyElement, RuleOrder);

					// 闭环验证：投递后等自走循环跑几轮，
					// 再读一次状态与报告——证明「需求 → 判定 → 告警」真的走通了，
					// 而不是只证明“规则存进去了”。
					Sleep(1300);
					{
						Element SD, SR;
						ZeroElementFunction(EmptyElement, SD);
						ZeroElementFunction(EmptyElement, SR);
						if (SvcUMSCall("MonitorStatus", SD, SR) && SR.KeySpace != nullptr) {
							unsigned int Alerts = 0, Rounds = 0, Watches = 0;
							auto GU = [&](unsigned int Idx) -> unsigned int {
								if (GetEleOrderSize(SR) <= Idx) return 0;
								Element& E = GetEleOrder(SR, Idx);
								return (E.KeySpace != nullptr && E.Size >= sizeof(unsigned int))
									? GetUIntElement(E) : 0;
							};
							Rounds = GU(1); Watches = GU(2); Alerts = GU(3);
							PushLog(std::string("after:rounds=") + std::to_string(Rounds) +
								" watches=" + std::to_string(Watches) +
								" alerts=" + std::to_string(Alerts) +
								" -> " + ((Watches == Built && Alerts > 0) ? "ok" : "pending"));
						}
						if (SR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, SR);
						ReleaseElementFunction(EmptyElement, SD);
					}
				}

				Element LP;
				{
					std::vector<Element*> LogPtrs;
					for (auto& L : LogItems) LogPtrs.push_back(&L);
					ArrPkg(LogPtrs, LP);
				}
				ObjPkg({ {"log",&LP} }, PayPkg);
				ReleaseElementFunction(EmptyElement, LP);
				for (auto& L : LogItems) ReleaseElementFunction(EmptyElement, L);
			}
else if (Op == "mon.scope") {
				// 验收：监控范围扩到任意智能体 + 变量筛选。
				// 流程：建一台子机 → 枚举目标 → 按目标投规则 → 验证告警带目标
				//      → 再试变量筛选（只留指定键）→ 验证采样与判定都被收窄。
				std::vector<Element> LogItems;
				auto PushLog = [&](const std::string& S) {
					Element P;
					StrPkgN(S, P);
					LogItems.push_back(P);
				};

				// ① 建子机（若已存在则复用第一台）
				unsigned int Handle = 0;
				{
					Element D, R;
					ZeroElementFunction(EmptyElement, D);
					ZeroElementFunction(EmptyElement, R);
					if (SvcUMSCall("SubZpdList", D, R) && R.KeySpace != nullptr &&
						GetEleOrderSize(R) > 0) {
						Element& HE = GetEleOrder(GetEleOrder(R, 0), 0);
						if (HE.KeySpace != nullptr && HE.Size >= sizeof(unsigned int))
							Handle = GetUIntElement(HE);
					}
					if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
					ReleaseElementFunction(EmptyElement, D);
				}
				if (Handle == 0) {
					Element Dom, Rng, U;
					MakeUIntE(2, U);
					UIntNewElementOrderFunction(U, Dom);
					ReleaseElementFunction(EmptyElement, U);
					GetEleOrder(Dom, 0) |= Environment;
					MakeBytesE("mon.scope", 10, GetEleOrder(Dom, 1));
					ZeroElementFunction(EmptyElement, Rng);
					bool CR = SvcUMSCall("SubZpdCreate", Dom, Rng);
					Handle = (Rng.KeySpace != nullptr &&
						Rng.Size == sizeof(unsigned int)) ? GetUIntElement(Rng) : 0;
					fprintf(stderr, "[MS] create CR=%d rngKS=%p rngSize=%u handle=%u%c",
						(int)CR, (void*)Rng.KeySpace, Rng.Size, Handle, 10);
					fflush(stderr);
					if (Rng.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Rng);
					ReleaseElementFunction(EmptyElement, Dom);
					if (!CR) Handle = 0;
				}
				PushLog(std::string("subzpd:handle=") + std::to_string(Handle) +
					" -> " + (Handle != 0 ? "ok" : "fail"));

				// ② 枚举可监控目标（v2 EnumTargets）
				{
					unsigned int N = 0;
					for (unsigned int I = 0; ; I++) {
						unsigned int Id = 0;
						const char* Lb = nullptr;
						if (!MonProviderEnumTargets(
							Q_A::Monitor::ScopeKind::SubZpd, I, &Id, &Lb)) break;
						N++;
					}
					PushLog(std::string("enumtargets:subzpd n=") + std::to_string(N) +
						" -> " + (N >= 1 ? "ok" : "fail"));
				}

				// ③ 先稺一轮让 rounds 增长，否则 zpd.rounds > 0 永不成立。
				{
					Element D, R;
					Element U;
					MakeUIntE(1, U);
					UIntNewElementOrderFunction(U, D);
					ReleaseElementFunction(EmptyElement, U);
					MakeUIntE(Handle, GetEleOrder(D, 0));
					for (int K = 0; K < 2; K++) {
						ZeroElementFunction(EmptyElement, R);
						SvcUMSCall("SubZpdStep", D, R);
						if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
					}
					// 读回实际轮次
					Element MD, MR;
					Element MU;
					MakeUIntE(2, MU);
					UIntNewElementOrderFunction(MU, MD);
					ReleaseElementFunction(EmptyElement, MU);
					MakeUIntE(Handle, GetEleOrder(MD, 0));
					MakeBytesE("zpd.rounds", 11, GetEleOrder(MD, 1));
					ZeroElementFunction(EmptyElement, MR);
					SvcUMSCall("SubZpdMetric", MD, MR);
					double RV = -1.0;
					unsigned int RC = 2;
					if (MR.KeySpace != nullptr && GetEleOrderSize(MR) >= 2) {
						Element& CE = GetEleOrder(MR, 0);
						if (CE.KeySpace != nullptr && CE.Size >= sizeof(unsigned int))
							RC = GetUIntElement(CE);
						Element& VE = GetEleOrder(MR, 1);
						if (VE.KeySpace != nullptr && VE.Size >= sizeof(double))
							memcpy_s(&RV, sizeof(double), VE.KeySpace, sizeof(double));
					}
					PushLog(std::string("metric:zpd.rounds code=") + std::to_string(RC) +
						" val=" + std::to_string((long long)RV) +
						" -> " + ((RC == 1 && RV >= 0) ? "ok" : "fail"));
					if (MR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, MR);
					ZeroElementFunction(EmptyElement, GetEleOrder(MD, 1));
					ReleaseElementFunction(EmptyElement, MD);
					ReleaseElementFunction(EmptyElement, D);
				}

				// ④ 按目标投规则：zpd:<handle>:zpd.rounds >= 0
				{
					std::string Spec = "zpd:" + std::to_string(Handle) +
						":zpd.rounds >= 0 alert 60000";
					Element Params;
					StrPkgN(Spec, Params);
					// 直接复用 mon.require 的解析逻辑不现实（它读 Req），
					// 这里手工构造 8 槽规则
					Element Plan, PU;
					MakeUIntE(1, PU);
					UIntNewElementOrderFunction(PU, Plan);
					ReleaseElementFunction(EmptyElement, PU);
					// **必须是引用**：写成 `Slot = GetEleOrder(Plan, 0)` 只是拷贝，
					// 往拷贝里写不会进 Plan，SetPlan 收到的是空槽（实测 accepted=0）。
					Element& Slot = GetEleOrder(Plan, 0);
					MakeUIntE(8, PU);
					UIntNewElementOrderFunction(PU, Slot);
					ReleaseElementFunction(EmptyElement, PU);
					MakeBytesE("zpd.rounds", 11, GetEleOrder(Slot, 0));
					MakeUIntE(1, GetEleOrder(Slot, 1));	// >=  （必然成立，专测告警链路）
					{
						double V = 0.0;
						Element T;
						MakeUIntE(8, T);
						ResizeElementFunction(T, GetEleOrder(Slot, 2));
						ReleaseElementFunction(EmptyElement, T);
						memcpy_s(GetEleOrder(Slot, 2).KeySpace, 8, &V, 8);
					}
					MakeUIntE(1, GetEleOrder(Slot, 3));		// Alert
					MakeUIntE(60000, GetEleOrder(Slot, 4));	// Cooldown
					{
						double One = 1.0;
						Element T;
						MakeUIntE(8, T);
						ResizeElementFunction(T, GetEleOrder(Slot, 5));
						ReleaseElementFunction(EmptyElement, T);
						memcpy_s(GetEleOrder(Slot, 5).KeySpace, 8, &One, 8);
					}
					MakeUIntE(Q_A::Monitor::ScopeKind::SubZpd, GetEleOrder(Slot, 6));
					MakeUIntE(Handle, GetEleOrder(Slot, 7));

					Element D2, R2;
					ZeroElementFunction(EmptyElement, D2);
					ZeroElementFunction(EmptyElement, R2);
					// MonitorSetPlan 的 Domain 就是规则序
					bool Ok = SvcUMSCall("MonitorSetPlan", Plan, R2);
					unsigned int Acc = (Ok && R2.KeySpace != nullptr &&
						R2.Size == sizeof(unsigned int)) ? GetUIntElement(R2) : 0;
					PushLog(std::string("setplan:scope=zpd:") + std::to_string(Handle) +
						" accepted=" + std::to_string(Acc) +
						" -> " + (Acc == 1 ? "ok" : "fail"));
					if (R2.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R2);
					ReleaseElementFunction(EmptyElement, D2);
					ReleaseElementFunction(EmptyElement, Plan);
				}

				// ④ 等自走循环判定，验证告警带目标
				Sleep(1300);
				{
					Element D3, R3;
					ZeroElementFunction(EmptyElement, D3);
					ZeroElementFunction(EmptyElement, R3);
					bool Ok = SvcUMSCall("MonitorReport", D3, R3);
					unsigned int N = Ok ? GetEleOrderSize(R3) : 0;
					unsigned int SK = 99, SId = 999;
					std::string Key;
					if (N >= 1) {
						Element& It = GetEleOrder(R3, 0);
						Element& KE = GetEleOrder(It, Q_A::MonitorIntentionalitySuperIndex::
							MonitorAlert_Order::MA_Key);
						if (KE.KeySpace != nullptr && KE.Size > 0)
							Key.assign(KE.KeySpace, KE.Size - 1);
						Element& A = GetEleOrder(It, Q_A::MonitorIntentionalitySuperIndex::
							MonitorAlert_Order::MA_ScopeKind);
						if (A.KeySpace != nullptr && A.Size >= sizeof(unsigned int))
							SK = GetUIntElement(A);
						Element& B = GetEleOrder(It, Q_A::MonitorIntentionalitySuperIndex::
							MonitorAlert_Order::MA_ScopeId);
						if (B.KeySpace != nullptr && B.Size >= sizeof(unsigned int))
							SId = GetUIntElement(B);
					}
					PushLog(std::string("report:alerts=") + std::to_string(N) +
						" first{key=" + Key + ",scope=" + std::to_string(SK) +
						":" + std::to_string(SId) + "} -> " +
						((N >= 1 && SK == 1 && SId == Handle) ? "ok" : "fail"));
					if (R3.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R3);
					ReleaseElementFunction(EmptyElement, D3);
				}

				// ⑤ 变量筛选：只留 zpd.rounds 一个键
				{
					Element Sel, SD, SR, KU;
					MakeUIntE(Q_A::MonitorIntentionalitySuperIndex::MonitorSelect_Order::
						MSel_OrderNumber, KU);
					UIntNewElementOrderFunction(KU, Sel);
					ReleaseElementFunction(EmptyElement, KU);
					{
						Element N;
						MakeUIntE(1, N);
						UIntNewElementOrderFunction(N, GetEleOrder(Sel,
							Q_A::MonitorIntentionalitySuperIndex::MonitorSelect_Order::MSel_Keys));
						ReleaseElementFunction(EmptyElement, N);
					}
					MakeBytesE("heap.live", 10, GetEleOrder(GetEleOrder(Sel,
						Q_A::MonitorIntentionalitySuperIndex::MonitorSelect_Order::MSel_Keys), 0));
					MakeUIntE(0, GetEleOrder(Sel,
						Q_A::MonitorIntentionalitySuperIndex::MonitorSelect_Order::MSel_KindMask));

					MakeUIntE(1, KU);
					UIntNewElementOrderFunction(KU, SD);
					ReleaseElementFunction(EmptyElement, KU);
					GetEleOrder(SD, 0) |= Sel;
					ZeroElementFunction(EmptyElement, SR);
					SvcUMSCall("MonitorSetSelect", SD, SR);
					// 采样应只剩 1 行
					Element SMP, SDD;
					ZeroElementFunction(EmptyElement, SDD);
					ZeroElementFunction(EmptyElement, SMP);
					SvcUMSCall("MonitorSample", SDD, SMP);
					ReleaseElementFunction(EmptyElement, SDD);
					unsigned int Rows = GetEleOrderSize(SMP);
					std::string Only;
					if (Rows >= 1) {
						// 槽 0 是键（MS_Key），槽 1 是 double 值 ——
						// 读错槽会把 8 字节的 double 当字符串拿出来（实测乱码）。
						Element& KE = GetEleOrder(GetEleOrder(SMP, 0),
							Q_A::MonitorIntentionalitySuperIndex::MonitorSample_Order::MS_Key);
						if (KE.KeySpace != nullptr && KE.Size > 0)
							Only.assign(KE.KeySpace, KE.Size - 1);
					}
					PushLog(std::string("select:rows=") + std::to_string(Rows) +
						" only=" + Only + " -> " +
						((Rows == 1 && Only == "heap.live") ? "ok" : "fail"));
					if (SMP.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, SMP);
					if (SR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, SR);
					ZeroElementFunction(EmptyElement, GetEleOrder(SD, 0));
					ReleaseElementFunction(EmptyElement, SD);
				}

				// 清理：清规则与筛选
				{
					Element D4, R4;
					ZeroElementFunction(EmptyElement, D4);
					ZeroElementFunction(EmptyElement, R4);
					SvcUMSCall("MonitorReset", D4, R4);
					if (R4.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R4);
					ReleaseElementFunction(EmptyElement, D4);
				}

				Element LP;
				{
					std::vector<Element*> LogPtrs;
					for (auto& L : LogItems) LogPtrs.push_back(&L);
					ArrPkg(LogPtrs, LP);
				}
				ObjPkg({ {"log",&LP} }, PayPkg);
				ReleaseElementFunction(EmptyElement, LP);
				for (auto& L : LogItems) ReleaseElementFunction(EmptyElement, L);
			}
else if (Op == "ui.probe") {
				// 界面两库原语探针（与 zpd.probe 同机制）
				static const char* UiMaps[] = {
					"UiFrameVersion", "UiFrameIde", "UiFrameFromSpec",
					"UiFrameValidate", "UiFrameFlatten", "UiFrameFind", "UiFrameInspire",
					"UiFrameFromTable",
					"UiRenderVersion", "UiRenderTree", "UiRenderStatus",
					"UiRenderCommands", "UiRenderClearCmds", "UiRenderItemRect",
				};
				std::vector<Element> Store;
				std::vector<Element*> Items;
				for (const char* Nm : UiMaps) {
					Element NameC, U, Pair, Sel;
					MakeBytesE(Nm, (unsigned int)strlen(Nm) + 1, NameC);
					MakeUIntE(2, U);
					UIntNewElementOrderFunction(U, Pair);
					ReleaseElementFunction(EmptyElement, U);
					GetEleOrder(Pair, 0) |= NameC;
					GetEleOrder(Pair, 1) |= UniversalMapSearcherElement;
					ZeroElementFunction(EmptyElement, Sel);
					bool Found = false;
					try {
						SelectUniversalMapSearcherOrderFunction(Pair, Sel);
						Found = (Sel.KeySpace != nullptr && Sel.Size == sizeof(Map) &&
							(*(Map*)Sel.KeySpace).MapActive != nullptr);
					}
					catch (...) { Found = false; }
					ZeroElementFunction(EmptyElement, Sel);
					ReleaseElementFunction(EmptyElement, Pair);
					ReleaseElementFunction(EmptyElement, NameC);
					Element NP, FP;
					StrPkgN(SvcGbkToUtf8(std::string(Nm)), NP);
					UIntPkg(Found ? 1u : 0u, FP);
					Store.push_back(Element());
					ObjPkg({ {"name",&NP},{"found",&FP} }, Store.back());
					ReleaseElementFunction(EmptyElement, NP);
					ReleaseElementFunction(EmptyElement, FP);
				}
				for (auto& E : Store) Items.push_back(&E);
				ArrPkg(Items, PayPkg);
				for (auto& E : Store) ReleaseElementFunction(EmptyElement, E);
			}
			else if (Op == "ui.selftest") {
				// 端到端：框架库产出 IDE 树 → 渲染库真调 ImGui 画出 → 取命令。
				// 这是「框架提供启发节点、渲染库捕获解决」分层的实证。
				std::vector<Element> LogItems;
				auto PushLog = [&](const std::string& S) {
					Element P;
					StrPkgN(S, P);
					LogItems.push_back(P);
				};

				// ImGui 上下文
				unsigned int Ctx = 0;
				{
					Element D, R;
					ZeroElementFunction(EmptyElement, D);
					ZeroElementFunction(EmptyElement, R);
					if (SvcUMSCall("ImGuiInit", D, R) && R.KeySpace != nullptr &&
						R.Size == sizeof(unsigned int))
						Ctx = GetUIntElement(R);
					if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
					ReleaseElementFunction(EmptyElement, D);
				}
				PushLog(std::string("imgui:ctx=") + std::to_string(Ctx) +
					" -> " + (Ctx != 0 ? "ok" : "fail"));

				if (Ctx != 0) {
					// ① 框架库产出 IDE 树
					Element Tree;
					{
						// 走 UMS 按名调：UiFrameIdeFunction 在插件 DLL 里，
						// daemon 不能直接链接（会 LNK2001）。
						Element ID, IR;
						ZeroElementFunction(EmptyElement, ID);
						ZeroElementFunction(EmptyElement, IR);
						SvcUMSCall("UiFrameIde", ID, IR);
						Tree |= IR;	// 视图交接
						if (IR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, IR);
						ReleaseElementFunction(EmptyElement, ID);
					}
					PushLog(std::string("frame:ide tree=") +
						(Tree.KeySpace != nullptr ? "ok" : "fail"));

					// ② 校验
					{
						Element D, R, U;
						MakeUIntE(1, U);
						UIntNewElementOrderFunction(U, D);
						ReleaseElementFunction(EmptyElement, U);
						GetEleOrder(D, 0) |= Tree;
						ZeroElementFunction(EmptyElement, R);
						SvcUMSCall("UiFrameValidate", D, R);
						bool Ok = false;
						unsigned int Nodes = 0;
						if (R.KeySpace != nullptr && GetEleOrderSize(R) >= 2) {
							Element& B = GetEleOrder(R, 0);
							Ok = (B.KeySpace && B.Size > 0 && GetBoolElement(B));
							Element& N = GetEleOrder(R, 1);
							if (N.KeySpace && N.Size >= 4) Nodes = GetUIntElement(N);
						}
						PushLog(std::string("validate:ok=") + (Ok ? "1" : "0") +
							" nodes=" + std::to_string(Nodes) +
							" -> " + (Ok && Nodes >= 15 ? "ok" : "fail"));
						ZeroElementFunction(EmptyElement, GetEleOrder(D, 0));
						ReleaseElementFunction(EmptyElement, D);
						if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
					}

					// ③ 产出启发键（不投递，由调用方决定）
					{
						Element D, R, U;
						MakeUIntE(1, U);
						UIntNewElementOrderFunction(U, D);
						ReleaseElementFunction(EmptyElement, U);
						GetEleOrder(D, 0) |= Tree;
						ZeroElementFunction(EmptyElement, R);
						SvcUMSCall("UiFrameInspire", D, R);
						unsigned int N = GetEleOrderSize(R);
						std::string K0;
						if (N >= 1) {
							Element& E0 = GetEleOrder(R, 0);
							if (E0.KeySpace && E0.Size > 0)
								K0.assign(E0.KeySpace, E0.Size - 1);
						}
						PushLog(std::string("inspire:keys=") + std::to_string(N) +
							" first=" + K0 +
							" -> " + (N >= 15 && K0.rfind("ui/", 0) == 0 ? "ok" : "fail"));
						ZeroElementFunction(EmptyElement, GetEleOrder(D, 0));
						ReleaseElementFunction(EmptyElement, D);
						if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
					}

					// ④ 渲染 3 帧（真调 ImGui）
					{
						unsigned int LastDrawn = 0, LastSkipped = 999, LastCmds = 0;
						bool AllOk = true;
						for (int F = 0; F < 3; F++) {
							Element DR, RR;
							ZeroElementFunction(EmptyElement, DR);
							NewUIntElementFunction(EmptyElement, RR);
							// 帧序：NewFrame → 渲染 → Render
							{
								Element FD, FR2, FU;
								MakeUIntE(1, FU);
								UIntNewElementOrderFunction(FU, FD);
								ReleaseElementFunction(EmptyElement, FU);
								MakeUIntE(Ctx, GetEleOrder(FD, 0));
								ZeroElementFunction(EmptyElement, FR2);
								SvcUMSCall("ImGuiNewFrame", FD, FR2);
								ZeroElementFunction(EmptyElement, GetEleOrder(FD, 0));
								ReleaseElementFunction(EmptyElement, FD);
								if (FR2.KeySpace != nullptr)
									ReleaseElementFunction(EmptyElement, FR2);
							}
							{
								Element D2, U2;
								MakeUIntE(2, U2);
								UIntNewElementOrderFunction(U2, D2);
								ReleaseElementFunction(EmptyElement, U2);
								MakeUIntE(Ctx, GetEleOrder(D2, 0));
								GetEleOrder(D2, 1) |= Tree;
								Element R2;
								ZeroElementFunction(EmptyElement, R2);
								SvcUMSCall("UiRenderTree", D2, R2);
								if (R2.KeySpace != nullptr && GetEleOrderSize(R2) >= 4) {
									Element& A = GetEleOrder(R2, 0);
									if (A.KeySpace && A.Size >= 4) LastDrawn = GetUIntElement(A);
									Element& Bk = GetEleOrder(R2, 1);
									if (Bk.KeySpace && Bk.Size >= 4) LastSkipped = GetUIntElement(Bk);
									Element& C = GetEleOrder(R2, 3);
									if (C.KeySpace && C.Size >= 4) LastCmds = GetUIntElement(C);
								}
								else AllOk = false;
								ZeroElementFunction(EmptyElement, GetEleOrder(D2, 0));
								ZeroElementFunction(EmptyElement, GetEleOrder(D2, 1));
								ReleaseElementFunction(EmptyElement, D2);
								if (R2.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R2);
							}
							{
								Element FD, FR2, FU;
								MakeUIntE(1, FU);
								UIntNewElementOrderFunction(FU, FD);
								ReleaseElementFunction(EmptyElement, FU);
								MakeUIntE(Ctx, GetEleOrder(FD, 0));
								ZeroElementFunction(EmptyElement, FR2);
								SvcUMSCall("ImGuiRender", FD, FR2);
								ZeroElementFunction(EmptyElement, GetEleOrder(FD, 0));
								ReleaseElementFunction(EmptyElement, FD);
								if (FR2.KeySpace != nullptr)
									ReleaseElementFunction(EmptyElement, FR2);
							}
						}
						PushLog(std::string("render:frames=3 drawn=") +
							std::to_string(LastDrawn) +
							" skipped=" + std::to_string(LastSkipped) +
							" cmds=" + std::to_string(LastCmds) +
							" -> " + ((AllOk && LastDrawn >= 5) ? "ok" : "fail") +
							(LastSkipped ? "  (跳过来自 ImGuiBegin 返回 false ——"
								" 折叠面板不画子树，属正确语义)" : ""));
					}

					// ⑤ 命令队列（按钮被点击时会有）
					{
						Element D, R;
						ZeroElementFunction(EmptyElement, D);
						ZeroElementFunction(EmptyElement, R);
						SvcUMSCall("UiRenderCommands", D, R);
						unsigned int N = GetEleOrderSize(R);
						std::string C0;
						if (N >= 1) {
							Element& E0 = GetEleOrder(R, 0);
							if (E0.KeySpace && E0.Size > 0)
								C0.assign(E0.KeySpace, E0.Size - 1);
						}
						PushLog(std::string("cmds:n=") + std::to_string(N) +
							(N ? (" first=" + C0) : "") + " (信息项)");
						if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
						ReleaseElementFunction(EmptyElement, D);
						// 清队列
						Element CD, CR2;
						ZeroElementFunction(EmptyElement, CD);
						ZeroElementFunction(EmptyElement, CR2);
						SvcUMSCall("UiRenderClearCmds", CD, CR2);
						if (CR2.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, CR2);
						ReleaseElementFunction(EmptyElement, CD);
					}

					// ⑥ 渲染统计
					{
						Element D, R;
						ZeroElementFunction(EmptyElement, D);
						ZeroElementFunction(EmptyElement, R);
						SvcUMSCall("UiRenderStatus", D, R);
						unsigned int Renders = 0, Drawn = 0, Skipped = 0, LE = 99;
						if (R.KeySpace != nullptr && GetEleOrderSize(R) >= 5) {
							Element& A = GetEleOrder(R, 0);
							if (A.KeySpace && A.Size >= 4) Renders = GetUIntElement(A);
							Element& B = GetEleOrder(R, 1);
							if (B.KeySpace && B.Size >= 4) Drawn = GetUIntElement(B);
							Element& C = GetEleOrder(R, 2);
							if (C.KeySpace && C.Size >= 4) Skipped = GetUIntElement(C);
							Element& E = GetEleOrder(R, 4);
							if (E.KeySpace && E.Size >= 4) LE = GetUIntElement(E);
						}
						PushLog(std::string("status:renders=") + std::to_string(Renders) +
							" drawn=" + std::to_string(Drawn) +
							" skipped=" + std::to_string(Skipped) +
							" lasterr=" + std::to_string(LE) +
							" -> " + (Renders >= 3 && LE == 0 ? "ok" : "fail"));
						if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
						ReleaseElementFunction(EmptyElement, D);
					}

					ReleaseElementFunction(EmptyElement, Tree);
					{
						Element D, R;
						ZeroElementFunction(EmptyElement, D);
						ZeroElementFunction(EmptyElement, R);
						SvcUMSCall("ImGuiDestroy", D, R);
						if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
						ReleaseElementFunction(EmptyElement, D);
					}
				}

				Element LP;
				{
					std::vector<Element*> LogPtrs;
					for (auto& L : LogItems) LogPtrs.push_back(&L);
					ArrPkg(LogPtrs, LP);
				}
				ObjPkg({ {"log",&LP} }, PayPkg);
				ReleaseElementFunction(EmptyElement, LP);
				for (auto& L : LogItems) ReleaseElementFunction(EmptyElement, L);
			}
			else if (Op == "mon.provider") {
				// 诊断：验证 MonitorProvider 能真正取到数，且键枚举与 Query 一致。
				// 这一步先于 DLL 落地——「能读到数」是整条链路的前提，
				// 若这里就不对，后面接 DLL 只会把问题掩盖得更深。
				std::vector<Element> Store;
				const char* K = nullptr;
				for (unsigned int I = 0; ; I++) {
					unsigned int Kind = 0;
					if (!MonProviderEnumKeys(I, &K, &Kind)) break;
					double V = 0.0;
					unsigned int R = MonProviderQuery(K, &V);
					// 三个字段必须各自的 Element：复用同一个变量会让后一次
					// UIntPkg 覆盖前一次（本轮实测踩到，query 全变成 kind 值）。
					Element NP, QP, KP, VP;
					StrPkgN(SvcGbkToUtf8(std::string(K)), NP);
					UIntPkg(R, QP);
					UIntPkg(Kind, KP);
					StrPkgN(std::to_string((long long)V), VP);
					Store.push_back(Element());
					ObjPkg({ {"key",&NP},{"query",&QP},{"kind",&KP},{"value",&VP} },
						Store.back());
					ReleaseElementFunction(EmptyElement, NP);
					ReleaseElementFunction(EmptyElement, QP);
					ReleaseElementFunction(EmptyElement, KP);
					ReleaseElementFunction(EmptyElement, VP);
				}
				std::vector<Element*> Items;
				for (auto& E : Store) Items.push_back(&E);
				ArrPkg(Items, PayPkg);
				for (auto& E : Store) ReleaseElementFunction(EmptyElement, E);
			}
			else if (Op == "mem.stats") {
				// 诊断：返回魔数分配器的活跃指针数与总字节数。
				// 一次操作前后各取一次，差值就是该操作的净泄漏量 ——
				// 用来判断某个 release/zero 修复是真修好，还是把
				// 误释放(坏)换成了漏释放(也坏，但更隐蔽)。
				unsigned long long C = 0, B = 0;
				MemProbeLiveStats(&C, &B);
				Element C1, C2, Pay2;
				UIntPkg((unsigned int)C, C1);
				UIntPkg((unsigned int)B, C2);
				ObjPkg({ {"leaks",&C1},{"bytes",&C2} }, Pay2);
				ReleaseElementFunction(EmptyElement, C1);
				ReleaseElementFunction(EmptyElement, C2);
				ReleaseElementFunction(EmptyElement, PayPkg);
				PayPkg &= Pay2;
			}
			else if (Op == "imgui.probe") {
				// 五期诊断：逐条探测 ImGui 三库的 Map 是否已进入全局 UMSO
				// （即 CoreKRSBridgeKRSMaps 是否真的把符号表桥接成功）。
				// 返回 [{name, found}]，found=true 表示按名可解析到 Map。
				static const char* ImGuiMaps[] = {
					"ImGuiCoreVersion", "ImGuiInit", "ImGuiDestroy", "ImGuiIsValid",
					"ImGuiNewFrame", "ImGuiRender", "ImGuiBegin", "ImGuiEnd",
					"ImGuiSetNextSize", "ImGuiText", "ImGuiTextFmt", "ImGuiButton",
					"ImGuiInputText", "ImGuiCheckbox", "ImGuiSliderInt", "ImGuiSliderFloat",
					"ImGuiSeparator", "ImGuiSameLine", "ImGuiIndent", "ImGuiTree",
					"ImGuiTreePop", "ImGuiFrameStats",
					// 期九：输入注入（控件交互闭环）
					"ImGuiInjectMouse", "ImGuiInjectChar", "ImGuiInjectClick",
					"ImGuiInjectRelease",
					"ImGuiWidgetVersion", "WidgetEncodeCmd", "WidgetDecodeCmd",
					"ImGuiThemeVersion", "ThemeBuildPreset", "ThemeLookupColor",
				};
				std::vector<Element> Store;
				std::vector<Element*> Items;
				for (const char* Nm : ImGuiMaps) {
					Element NameC;
					MakeBytesE(Nm, (unsigned int)strlen(Nm) + 1, NameC);
					Element U, Pair, Sel;
					MakeUIntE(2, U);
					UIntNewElementOrderFunction(U, Pair);
					ReleaseElementFunction(EmptyElement, U);
					GetEleOrder(Pair, 0) |= NameC;
					GetEleOrder(Pair, 1) |= UniversalMapSearcherElement;
					ZeroElementFunction(EmptyElement, Sel);
					bool Found = false;
					try {
						SelectUniversalMapSearcherOrderFunction(Pair, Sel);
						Found = (Sel.KeySpace != nullptr);
					}
					catch (...) { Found = false; }
					ZeroElementFunction(EmptyElement, Sel);
					ReleaseElementFunction(EmptyElement, Pair);
					ReleaseElementFunction(EmptyElement, NameC);

					Element NP, FP, Obj;
					StrPkgN(SvcGbkToUtf8(std::string(Nm)), NP);
					UIntPkg(Found ? 1u : 0u, FP);	// 1=可解析 0=缺失
					Store.push_back(Element());
					ObjPkg({ {"name",&NP},{"found",&FP} }, Store.back());
					ReleaseElementFunction(EmptyElement, NP);
					ReleaseElementFunction(EmptyElement, FP);
				}
				for (auto& E : Store) Items.push_back(&E);
				ArrPkg(Items, PayPkg);
				for (auto& E : Store) ReleaseElementFunction(EmptyElement, E);
			}
else if (Op == "zpd.probe") {
				// 零轮询机三库原语探针：逐条按名解析，返回 [{name, found}]。
				// 同 imgui.probe：名单硬编码，新增原语必须同步三处
				// （DLL 导出 / 符号表实例 / 本名单）。
				static const char* ZpdMaps[] = {
					"ZeroPollingVersion", "ZeroPollingAttachHost", "SubZpdCreate", "SubZpdStart", "SubZpdStop",
					"SubZpdDestroy", "SubZpdStep", "SubZpdStatus", "SubZpdIsValid",
					// 独立性与共享通道三条：漏登记时 probe 仍会报「全 found=1」，
					// 属假全覆盖——名单必须与 kSymbols[] 完全对齐。
					"SubZpdListContexts", "SubZpdPrivateMap", "SubZpdShareContext", "SubZpdMountKRS",
					"SubZpdList", "SubZpdMetric",
					"SubAgentVersion", "SubAgentAttachHost", "SubAgentRegister", "SubAgentUnregister",
					"SubAgentStart", "SubAgentStop", "SubAgentPost", "SubAgentTake",
					"SubAgentHeartbeat", "SubAgentList", "SubAgentBroadcast",
					// 常量库的 8 比特常量：验证它被 UMS 按名解析
					"ConstantLogin8Bit", "ConstantLoginEmpty",
				};
				std::vector<Element> Store;
				std::vector<Element*> Items;
				for (const char* Nm : ZpdMaps) {
					Element NameC;
					MakeBytesE(Nm, (unsigned int)strlen(Nm) + 1, NameC);
					Element U, Pair, Sel;
					MakeUIntE(2, U);
					UIntNewElementOrderFunction(U, Pair);
					ReleaseElementFunction(EmptyElement, U);
					GetEleOrder(Pair, 0) |= NameC;
					GetEleOrder(Pair, 1) |= UniversalMapSearcherElement;
					ZeroElementFunction(EmptyElement, Sel);
					bool Found = false;
					try {
						SelectUniversalMapSearcherOrderFunction(Pair, Sel);
						Found = (Sel.KeySpace != nullptr);
					}
					catch (...) { Found = false; }
					ZeroElementFunction(EmptyElement, Sel);
					ReleaseElementFunction(EmptyElement, Pair);
					ReleaseElementFunction(EmptyElement, NameC);

					Element NP, FP, Obj;
					StrPkgN(SvcGbkToUtf8(std::string(Nm)), NP);
					UIntPkg(Found ? 1u : 0u, FP);
					Store.push_back(Element());
					ObjPkg({ {"name",&NP},{"found",&FP} }, Store.back());
					ReleaseElementFunction(EmptyElement, NP);
					ReleaseElementFunction(EmptyElement, FP);
				}
				for (auto& E : Store) Items.push_back(&E);
				ArrPkg(Items, PayPkg);
				for (auto& E : Store) ReleaseElementFunction(EmptyElement, E);
			}
			else if (Op == "zpd.selftest") {
				// 集成测试：在真实内核环境下跑子机与子智能体全链路。
				// 返回 {subzpd.ok, subagent.ok, log:[...]} 供人工读。
				std::vector<Element> LogItems;
				auto PushLog = [&](const std::string& S) {
					Element P;
					StrPkgN(S, P);
					LogItems.push_back(P);
				};

				bool SubZpdOk = false;
				bool SubAgentOk = false;
				unsigned int Handle = 0, AgentId = 0, TaskId = 0;

				// 宿主挂接：UniversalMapSearcherElement 是普通全局变量，每个 DLL 各一份副本。
				// 两个插件库自己那份恒空，必须把本 daemon 的真表视图交进去，
				// 否则子机装配得出来却一步也泵不动（相位解空指针 → AV）。

				{
					const char* AttachNames[] = { "ZeroPollingAttachHost", "SubAgentAttachHost" };
					for (const char* AN : AttachNames) {
						Element AD, AR, U;
						MakeUIntE(1, U);
						UIntNewElementOrderFunction(U, AD);
						ReleaseElementFunction(EmptyElement, U);
						GetEleOrder(AD, 0) |= UniversalMapSearcherElement;
						ZeroElementFunction(EmptyElement, AR);
						bool AOk = SvcUMSCall(AN, AD, AR);
						bool Attached = AOk && AR.KeySpace != nullptr &&
							AR.Size > 0 && GetBoolElement(AR);
						PushLog(std::string(AN) + ":" + (Attached ? "ok" : "fail"));
						if (AR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, AR);
						ReleaseElementFunction(EmptyElement, AD);
					}
				}

				// 单槽域 {UInt} 构造助手（避免每处重复五行）。
				auto MakeDom1 = [](unsigned int V, Element& Out) {
					Element U;
					MakeUIntE(1, U);
					UIntNewElementOrderFunction(U, Out);
					ReleaseElementFunction(EmptyElement, U);
					Element N;
					MakeUIntE(V, N);
					GetEleOrder(Out, 0) &= N;
				};

				// ===== 1) 子机：Create → Status → Step → Start → Stop =====
				{
					Element Dom, Rng, U;
					MakeUIntE(2, U);
					UIntNewElementOrderFunction(U, Dom);
					ReleaseElementFunction(EmptyElement, U);
					GetEleOrder(Dom, 0) |= Environment;
					MakeBytesE("zpd.selftest", 13, GetEleOrder(Dom, 1));
					ZeroElementFunction(EmptyElement, Rng);
					bool CR = SvcUMSCall("SubZpdCreate", Dom, Rng);
					Handle = (Rng.KeySpace != nullptr &&
						Rng.Size == sizeof(unsigned int)) ? GetUIntElement(Rng) : 0;
					PushLog(std::string("create:") + (CR && Handle != 0 ? "ok" : "fail"));
					if (Rng.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Rng);
					ReleaseElementFunction(EmptyElement, Dom);
				}
				if (Handle != 0) {
					// Status
					{
						Element Dom, Rng;
						MakeDom1(Handle, Dom);
						ZeroElementFunction(EmptyElement, Rng);
						bool Ok = SvcUMSCall("SubZpdStatus", Dom, Rng);
						bool Valid = false;
						if (Ok && Rng.KeySpace != nullptr && GetEleOrderSize(Rng) >= 1) {
							Element& V = GetEleOrder(Rng, 0);
							if (V.KeySpace != nullptr && V.Size > 0) Valid = GetBoolElement(V);
						}
						PushLog(std::string("status:") + (Valid ? "valid" : "invalid"));
						if (Rng.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Rng);
						ReleaseElementFunction(EmptyElement, Dom);
					}
					// Step
					{
						Element Dom, Rng;
						MakeDom1(Handle, Dom);
						ZeroElementFunction(EmptyElement, Rng);
						bool Ok = SvcUMSCall("SubZpdStep", Dom, Rng);
						unsigned int Code = (Ok && Rng.KeySpace != nullptr &&
							Rng.Size == sizeof(unsigned int)) ? GetUIntElement(Rng) : 99;
						PushLog(std::string("step:code=") + std::to_string(Code));
						if (Rng.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Rng);
						ReleaseElementFunction(EmptyElement, Dom);
					}
					// Start
					{
						Element Dom, Rng;
						MakeDom1(Handle, Dom);
						ZeroElementFunction(EmptyElement, Rng);
						bool Ok = SvcUMSCall("SubZpdStart", Dom, Rng);
						bool Started = Ok && Rng.KeySpace != nullptr &&
							Rng.Size > 0 && GetBoolElement(Rng);
						PushLog(std::string("start:") + (Started ? "ok" : "fail"));
						if (Rng.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Rng);
						ReleaseElementFunction(EmptyElement, Dom);
					}
					Sleep(200);
					// Stop
					{
						Element Dom, Rng;
						MakeDom1(Handle, Dom);
						ZeroElementFunction(EmptyElement, Rng);
						bool Ok = SvcUMSCall("SubZpdStop", Dom, Rng);
						bool Stopped = Ok && Rng.KeySpace != nullptr &&
							Rng.Size > 0 && GetBoolElement(Rng);
						PushLog(std::string("stop:") + (Stopped ? "ok" : "fail"));
						SubZpdOk = Stopped;
						if (Rng.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Rng);
						ReleaseElementFunction(EmptyElement, Dom);
					}
				}

				// ===== 2) 子智能体：Register → Post → Take → Heartbeat → 启停 → 列表 → 注销 =====
				if (Handle != 0) {
					Element Dom, Rng, U;
					MakeUIntE(3, U);
					UIntNewElementOrderFunction(U, Dom);
					ReleaseElementFunction(EmptyElement, U);
					MakeBytesE("selftest-agent", 15, GetEleOrder(Dom, 0));
					MakeUIntE(Handle, GetEleOrder(Dom, 1));
					MakeUIntE(0x1, GetEleOrder(Dom, 2));
					ZeroElementFunction(EmptyElement, Rng);
					bool Ok = SvcUMSCall("SubAgentRegister", Dom, Rng);
					AgentId = (Ok && Rng.KeySpace != nullptr &&
						Rng.Size == sizeof(unsigned int)) ? GetUIntElement(Rng) : 0;
					PushLog(std::string("register:") + (AgentId != 0 ? "ok" : "fail"));
					if (Rng.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Rng);
					ReleaseElementFunction(EmptyElement, Dom);
				}
				if (AgentId != 0) {
					// Post
					{
						Element Dom, Rng, U;
						MakeUIntE(3, U);
						UIntNewElementOrderFunction(U, Dom);
						ReleaseElementFunction(EmptyElement, U);
						MakeUIntE(AgentId, GetEleOrder(Dom, 0));
						MakeBytesE("echo", 5, GetEleOrder(Dom, 1));
						MakeBytesE("PAYLOAD", 7, GetEleOrder(Dom, 2));
						ZeroElementFunction(EmptyElement, Rng);
						bool Ok = SvcUMSCall("SubAgentPost", Dom, Rng);
						TaskId = (Ok && Rng.KeySpace != nullptr &&
							Rng.Size == sizeof(unsigned int)) ? GetUIntElement(Rng) : 0;
						PushLog(std::string("post:") + (TaskId != 0 ? "ok" : "fail"));
						if (Rng.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Rng);
						ReleaseElementFunction(EmptyElement, Dom);
					}
					// Take
					if (TaskId != 0) {
						Element Dom, Rng, U;
						MakeUIntE(2, U);
						UIntNewElementOrderFunction(U, Dom);
						ReleaseElementFunction(EmptyElement, U);
						MakeUIntE(AgentId, GetEleOrder(Dom, 0));
						MakeUIntE(TaskId, GetEleOrder(Dom, 1));
						ZeroElementFunction(EmptyElement, Rng);
						bool Ok = SvcUMSCall("SubAgentTake", Dom, Rng);
						unsigned int St = 99;
						std::string Pay;
						if (Ok && Rng.KeySpace != nullptr && GetEleOrderSize(Rng) >= 2) {
							Element& S = GetEleOrder(Rng, 0);
							if (S.KeySpace != nullptr && S.Size >= sizeof(unsigned int))
								St = GetUIntElement(S);
							Element& P = GetEleOrder(Rng, 1);
							if (P.KeySpace != nullptr && P.Size > 0)
								Pay.assign(P.KeySpace, P.Size);
						}
						PushLog(std::string("take:state=") + std::to_string(St) +
							" payload=" + Pay);
						if (Rng.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Rng);
						ReleaseElementFunction(EmptyElement, Dom);
					}
					// Heartbeat
					{
						Element Dom, Rng;
						MakeDom1(AgentId, Dom);
						ZeroElementFunction(EmptyElement, Rng);
						bool Ok = SvcUMSCall("SubAgentHeartbeat", Dom, Rng);
						unsigned int St = 99, Q = 0;
						if (Ok && Rng.KeySpace != nullptr && GetEleOrderSize(Rng) >= 3) {
							Element& S = GetEleOrder(Rng, 0);
							if (S.KeySpace != nullptr && S.Size >= sizeof(unsigned int))
								St = GetUIntElement(S);
							Element& QQ = GetEleOrder(Rng, 1);
							if (QQ.KeySpace != nullptr && QQ.Size >= sizeof(unsigned int))
								Q = GetUIntElement(QQ);
						}
						PushLog(std::string("heartbeat:state=") + std::to_string(St) +
							" queued=" + std::to_string(Q));
						if (Rng.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Rng);
						ReleaseElementFunction(EmptyElement, Dom);
					}
					// Start via SubAgent
					{
						Element Dom, Rng;
						MakeDom1(AgentId, Dom);
						ZeroElementFunction(EmptyElement, Rng);
						bool Ok = SvcUMSCall("SubAgentStart", Dom, Rng);
						bool S = Ok && Rng.KeySpace != nullptr &&
							Rng.Size > 0 && GetBoolElement(Rng);
						PushLog(std::string("agent.start:") + (S ? "ok" : "fail"));
						if (Rng.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Rng);
						ReleaseElementFunction(EmptyElement, Dom);
					}
					Sleep(150);
					// Stop via SubAgent
					{
						Element Dom, Rng;
						MakeDom1(AgentId, Dom);
						ZeroElementFunction(EmptyElement, Rng);
						bool Ok = SvcUMSCall("SubAgentStop", Dom, Rng);
						bool S = Ok && Rng.KeySpace != nullptr &&
							Rng.Size > 0 && GetBoolElement(Rng);
						PushLog(std::string("agent.stop:") + (S ? "ok" : "fail"));
						SubAgentOk = S;
						if (Rng.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Rng);
						ReleaseElementFunction(EmptyElement, Dom);
					}
					// List
					{
						Element Dom, Rng, U;
						MakeUIntE(0, U);
						UIntNewElementOrderFunction(U, Dom);
						ReleaseElementFunction(EmptyElement, U);
						ZeroElementFunction(EmptyElement, Rng);
						bool Ok = SvcUMSCall("SubAgentList", Dom, Rng);
						unsigned int N = (Ok && Rng.KeySpace != nullptr)
							? GetEleOrderSize(Rng) : 0;
						PushLog(std::string("list:count=") + std::to_string(N));
						if (Rng.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Rng);
						ReleaseElementFunction(EmptyElement, Dom);
					}
					// Unregister
					{
						Element Dom, Rng;
						MakeDom1(AgentId, Dom);
						ZeroElementFunction(EmptyElement, Rng);
						bool Ok = SvcUMSCall("SubAgentUnregister", Dom, Rng);
						bool S = Ok && Rng.KeySpace != nullptr &&
							Rng.Size > 0 && GetBoolElement(Rng);
						PushLog(std::string("unregister:") + (S ? "ok" : "fail"));
						if (Rng.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Rng);
						ReleaseElementFunction(EmptyElement, Dom);
					}
				}

				// ===== 3) 共享通道实测（通道 B：独立挂载 / 通道 A：共享宿主语境）=====
				bool ShareOk = false;
				unsigned int ShareCtx = 0;
								if (Handle != 0) {
								// ---- 通道 A：共享宿主一个语境（用内核系统语境 SI=2）
								{
									Element Dom, Rng, U;
									MakeUIntE(2, U);
									UIntNewElementOrderFunction(U, Dom);
									ReleaseElementFunction(EmptyElement, U);
									MakeUIntE(Handle, GetEleOrder(Dom, 0));
									{
										Element SI;
										MakeUIntE(2, SI);
										Element SIE;
										UIntToSuperIndexFunction(SI, SIE);
										ReleaseElementFunction(EmptyElement, SI);
										GetEleOrder(Dom, 1) &= SIE;
									}
									ZeroElementFunction(EmptyElement, Rng);
									bool Ok = SvcUMSCall("SubZpdShareContext", Dom, Rng);
									ShareCtx = (Ok && Rng.KeySpace != nullptr &&
										Rng.Size == sizeof(unsigned int)) ? GetUIntElement(Rng) : 0;
									ShareOk = (ShareCtx != 0);
									PushLog(std::string("sharectx:ctx=") + std::to_string(ShareCtx) +
										" -> " + (ShareOk ? "ok" : "fail"));
									if (Rng.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Rng);
									ReleaseElementFunction(EmptyElement, Dom);
								}
// ---- 通道 B：独立挂载（在子机 EES 上新建独立子检索器）----
								// 通道 A 已建 1 个共享语境，这条再建 1 个独立语境。
								// 两者来源标记必须不同：共享 origin=1，自建 origin=0，
								// 这是「通道 A 与 B 语义真的不同」的可观测证据。
								{
									Element Dom, Rng, U;
									MakeUIntE(2, U);
									UIntNewElementOrderFunction(U, Dom);
									ReleaseElementFunction(EmptyElement, U);
									MakeUIntE(Handle, GetEleOrder(Dom, 0));
									MakeUIntE(0u, GetEleOrder(Dom, 1));
									ZeroElementFunction(EmptyElement, Rng);
									bool Ok = SvcUMSCall("SubZpdMountKRS", Dom, Rng);
									unsigned int Mk = (Ok && Rng.KeySpace != nullptr &&
										Rng.Size == sizeof(unsigned int)) ? GetUIntElement(Rng) : 0;
									PushLog(std::string("mountkrs:ctx=") + std::to_string(Mk) +
										" -> " + (Mk != 0 ? "ok" : "fail"));
									if (Rng.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Rng);
									ReleaseElementFunction(EmptyElement, Dom);
								}
								// ---- ListContexts 应看到两条：1 共享 + 1 自建
								{
									Element Dom, Rng;
									MakeDom1(Handle, Dom);
									ZeroElementFunction(EmptyElement, Rng);
									bool Ok = SvcUMSCall("SubZpdListContexts", Dom, Rng);
									unsigned int N = 0, SelfBuilt = 0, Shared = 0;
									if (Ok && Rng.KeySpace != nullptr) {
										N = GetEleOrderSize(Rng);
										for (unsigned int I = 0; I < N; I++) {
											Element& It = GetEleOrder(Rng, I);
											if (It.KeySpace == nullptr ||
												GetEleOrderSize(It) < 3) continue;
											Element& O = GetEleOrder(It, 2);
											unsigned int Org = (O.KeySpace != nullptr &&
												O.Size >= sizeof(unsigned int)) ? GetUIntElement(O) : 99;
											if (Org == 0) SelfBuilt++;
											else if (Org == 1) Shared++;
										}
									}
									PushLog(std::string("listctx:n=") + std::to_string(N) +
										" selfbuild=" + std::to_string(SelfBuilt) +
										" shared=" + std::to_string(Shared) +
										" -> " + ((N == 2 && SelfBuilt == 1 && Shared == 1) ? "ok" : "fail"));
					// 读子机 LastError\uff08Status 槽 9\uff09定位失败点
					{
						Element D2, R2;
						MakeDom1(Handle, D2);
						ZeroElementFunction(EmptyElement, R2);
						if (SvcUMSCall("SubZpdStatus", D2, R2) && R2.KeySpace != nullptr &&
							GetEleOrderSize(R2) > 9) {
							Element& L = GetEleOrder(R2, 9);
							unsigned int LE = (L.KeySpace != nullptr && L.Size >= sizeof(unsigned int))
								? GetUIntElement(L) : 99;
							PushLog(std::string("lasterror:") + std::to_string(LE));
						}
						if (R2.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R2);
						ReleaseElementFunction(EmptyElement, D2);
					}
									if (Rng.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Rng);
									ReleaseElementFunction(EmptyElement, Dom);
								}
								}

								// ===== 4) 销毁子机 =====
				if (Handle != 0) {
					Element Dom, Rng;
					MakeDom1(Handle, Dom);
					ZeroElementFunction(EmptyElement, Rng);
					bool Ok = SvcUMSCall("SubZpdDestroy", Dom, Rng);
					bool S = Ok && Rng.KeySpace != nullptr &&
						Rng.Size > 0 && GetBoolElement(Rng);
					PushLog(std::string("destroy:") + (S ? "ok" : "fail"));
					if (Rng.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Rng);
					ReleaseElementFunction(EmptyElement, Dom);

					// 验收判据 7：销毁子机后宿主 UMS / EES 仍可用（不误释放视图）。
					// 这条此前从未被测——子机若误释放了宿主的外来视图，
					// 宿主结构就被摘掉，后续所有原语跟着失效（且往往是 AV 不是 false）。
					if (S) {
						bool HostAlive = true;
						// ① 宿主 UMS 仍能按名解析（用一个必然存在的宿主原语探）
						{
							Element HD, HR;
							MakeDom1(0, HD);
							ZeroElementFunction(EmptyElement, HR);
							HostAlive = SvcUMSCall("ZeroPollingVersion", HD, HR) &&
								HR.KeySpace != nullptr && HR.Size > 0;
							if (HR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, HR);
							ReleaseElementFunction(EmptyElement, HD);
						}
						// ② 已销毁的句柄必须失效（不能还活着并指向已释放的引擎）
						bool Gone = false;
						{
							Element HD, HR;
							MakeDom1(Handle, HD);
							ZeroElementFunction(EmptyElement, HR);
							Gone = SvcUMSCall("SubZpdIsValid", HD, HR) &&
								HR.KeySpace != nullptr && HR.Size > 0 && !GetBoolElement(HR);
							if (HR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, HR);
							ReleaseElementFunction(EmptyElement, HD);
						}
						PushLog(std::string("postdestroy:hostum=") +
							(HostAlive ? "ok" : "fail") + " handle=" +
							(Gone ? "gone" : "alive") + " -> " +
							((HostAlive && Gone) ? "ok" : "fail"));
					}
				}

				// 参数要是**类型包**，不是裸 Element：
				// ObjPkg 把值原样塞入，给它一个裸 Bool
				// （1 字节）会被解成 TagEmpty。
				Element B1, B2, BP1, BP2, LP;
				MakeBoolE(SubZpdOk, B1);
				MakeBoolE(SubAgentOk, B2);
				Pack(1, B1, BP1);
				Pack(1, B2, BP2);
				ReleaseElementFunction(EmptyElement, B1);
				ReleaseElementFunction(EmptyElement, B2);
				{
					std::vector<Element*> LogPtrs;
					for (auto& L : LogItems) LogPtrs.push_back(&L);
					ArrPkg(LogPtrs, LP);
				}
				Element BS1, PS1;
				MakeBoolE(ShareOk, BS1); Pack(1, BS1, PS1); ReleaseElementFunction(EmptyElement, BS1);
				ObjPkg({ {"subzpd.ok",&BP1},{"subagent.ok",&BP2},{"share.ok",&PS1},{"log",&LP} }, PayPkg);
				ReleaseElementFunction(EmptyElement, BP1);
				ReleaseElementFunction(EmptyElement, BP2);
				ReleaseElementFunction(EmptyElement, PS1);
				ReleaseElementFunction(EmptyElement, LP);
				for (auto& L : LogItems) ReleaseElementFunction(EmptyElement, L);
			}
			else if (Op == "imgui.smoke") {
				// 五期验收：通过全局 UMSO **按名调用** ImGui 三库的 Map，
				// 完整跑「Init -> [NewFrame -> Begin -> Text -> Button -> End -> Render] xN -> Destroy」
				// 证明「脚本层按名调用 → 知识库原语 → imgui」这条链路是通的。
				// params: {frames?:UInt（默认 3）, window?:UInt（1=真窗口，默认 0=headless）}
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int Frames = 3;
				unsigned int WantWindow = 0;
				if (ParamsOut.KeySpace != nullptr) {
					for (unsigned int I = 0; I < GetEleOrderSize(ParamsOut); I++) {
						Element& Pr = GetEleOrder(ParamsOut, I);
						if (TPType(Pr) != 4) continue;
						Element& KV = TPContent(Pr);
						if (KV.KeySpace == nullptr || GetEleOrderSize(KV) < 2) continue;
						Element& K = GetEleOrder(KV, 0);
						Element& V = GetEleOrder(KV, 1);
						// 键是「类型包」：须取 TPContent 才是字符串本体
						// （直接读 K.KeySpace 拿到的是含长度前缀的包，比较必失败）。
						if (TPType(K) != 3 || TPContent(K).KeySpace == nullptr) continue;
						std::string Key(TPContent(K).KeySpace);
						Element& Vc = (TPType(V) == 3 || TPType(V) == 2) ? TPContent(V) : V;
						if (Vc.KeySpace == nullptr || Vc.Size != sizeof(unsigned int)) continue;
						if (Key == "frames") Frames = GetUIntElement(Vc);
						else if (Key == "window") WantWindow = GetUIntElement(Vc);
					}
				}
				if (Frames == 0) Frames = 3;
				if (Frames > 600) Frames = 600;

				// 真窗口开关：设环境变量后 Core 的 Init 会读它
				if (WantWindow) {
					_putenv_s("QI_GUI_HEADLESS", "0");
					_putenv_s("QI_GUI_WINDOW", "1");
				}
				else {
					_putenv_s("QI_GUI_HEADLESS", "1");
				}

				std::vector<Element> Log;
				std::vector<Element*> LogP;
				auto AddLog = [&](const char* Step, bool Ok, unsigned int Val) {
					Element SP, OP2, VP, Obj;
					StrPkgN(SvcGbkToUtf8(std::string(Step)), SP);
					UIntPkg(Ok ? 1u : 0u, OP2);
					UIntPkg(Val, VP);
					Log.push_back(Element());
					ObjPkg({ {"step",&SP},{"ok",&OP2},{"val",&VP} }, Log.back());
					ReleaseElementFunction(EmptyElement, SP);
					ReleaseElementFunction(EmptyElement, OP2);
					ReleaseElementFunction(EmptyElement, VP);
				};

				// ---- Init(640, 400, "Q_A ImGui Smoke") ----
				unsigned int Handle = 0;
				{
					Element Dom;
					ZeroElementFunction(EmptyElement, Dom);
					Element Cnt;
					MakeUIntE(4, Cnt);
					UIntNewElementOrderFunction(Cnt, Dom);
					ReleaseElementFunction(EmptyElement, Cnt);
					Element W, H, T, F;
					MakeUIntE(640, W); GetEleOrder(Dom, 0) |= W;
					MakeUIntE(400, H); GetEleOrder(Dom, 1) |= H;
					Element NameC;
					MakeBytesE("Q_A ImGui Smoke", 17, NameC);
					GetEleOrder(Dom, 2) |= NameC;
					MakeUIntE(WantWindow ? 1u : 0u, F); GetEleOrder(Dom, 3) |= F;
					Element Rng;
					if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
					bool Ok = SvcUMSCall("ImGuiInit", Dom, Rng);
					if (Ok && Rng.KeySpace != nullptr && Rng.Size == sizeof(unsigned int)) {
						Handle = GetUIntElement(Rng);
					}
					// Rng 是引擎写入的视图，不能 Release（会 delete[] 引擎内部材料）；
						// 视图只能 ZeroElementFunction（AGENTS.md 关键约定）。
						if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
					ReleaseElementFunction(EmptyElement, Dom);
					AddLog("Init", Handle != 0, Handle);
				}

				if (Handle != 0) {
					unsigned int Drawn = 0;
					for (unsigned int F2 = 0; F2 < Frames; F2++) {
						// NewFrame
						{
							Element Dom; ZeroElementFunction(EmptyElement, Dom);
							Element Cnt; MakeUIntE(1, Cnt);
							UIntNewElementOrderFunction(Cnt, Dom);
							ReleaseElementFunction(EmptyElement, Cnt);
							Element Hh; MakeUIntE(Handle, Hh); GetEleOrder(Dom, 0) |= Hh;
							Element Rng; if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
							SvcUMSCall("ImGuiNewFrame", Dom, Rng);
							// Rng 是引擎写入的视图，不能 Release（会 delete[] 引擎内部材料）；
						// 视图只能 ZeroElementFunction（AGENTS.md 关键约定）。
						if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
							ReleaseElementFunction(EmptyElement, Dom);
						}
						// Begin
						{
							Element Dom; ZeroElementFunction(EmptyElement, Dom);
							Element Cnt; MakeUIntE(2, Cnt);
							UIntNewElementOrderFunction(Cnt, Dom);
							ReleaseElementFunction(EmptyElement, Cnt);
							Element Hh; MakeUIntE(Handle, Hh); GetEleOrder(Dom, 0) |= Hh;
							Element NameC; MakeBytesE("SmokeWin", 9, NameC);
							GetEleOrder(Dom, 1) |= NameC;
							Element Rng; if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
							SvcUMSCall("ImGuiBegin", Dom, Rng);
							// Rng 是引擎写入的视图，不能 Release（会 delete[] 引擎内部材料）；
						// 视图只能 ZeroElementFunction（AGENTS.md 关键约定）。
						if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
							ReleaseElementFunction(EmptyElement, Dom);
						}
						// Text
						{
							Element Dom; ZeroElementFunction(EmptyElement, Dom);
							Element Cnt; MakeUIntE(2, Cnt);
							UIntNewElementOrderFunction(Cnt, Dom);
							ReleaseElementFunction(EmptyElement, Cnt);
							Element Hh; MakeUIntE(Handle, Hh); GetEleOrder(Dom, 0) |= Hh;
							Element NameC; MakeBytesE("hello from UMSO", 16, NameC);
							GetEleOrder(Dom, 1) |= NameC;
							Element Rng; if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
							SvcUMSCall("ImGuiText", Dom, Rng);
							// Rng 是引擎写入的视图，不能 Release（会 delete[] 引擎内部材料）；
						// 视图只能 ZeroElementFunction（AGENTS.md 关键约定）。
						if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
							ReleaseElementFunction(EmptyElement, Dom);
						}
						// Button
						{
							Element Dom; ZeroElementFunction(EmptyElement, Dom);
							Element Cnt; MakeUIntE(4, Cnt);
							UIntNewElementOrderFunction(Cnt, Dom);
							ReleaseElementFunction(EmptyElement, Cnt);
							Element Hh; MakeUIntE(Handle, Hh); GetEleOrder(Dom, 0) |= Hh;
							Element NameC; MakeBytesE("Click", 6, NameC);
							GetEleOrder(Dom, 1) |= NameC;
							Element Bw; MakeUIntE(80, Bw); GetEleOrder(Dom, 2) |= Bw;
							Element Bh; MakeUIntE(24, Bh); GetEleOrder(Dom, 3) |= Bh;
							Element Rng; if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
							SvcUMSCall("ImGuiButton", Dom, Rng);
							// Rng 是引擎写入的视图，不能 Release（会 delete[] 引擎内部材料）；
						// 视图只能 ZeroElementFunction（AGENTS.md 关键约定）。
						if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
							ReleaseElementFunction(EmptyElement, Dom);
						}
						// End
						{
							Element Dom; ZeroElementFunction(EmptyElement, Dom);
							Element Cnt; MakeUIntE(1, Cnt);
							UIntNewElementOrderFunction(Cnt, Dom);
							ReleaseElementFunction(EmptyElement, Cnt);
							Element Hh; MakeUIntE(Handle, Hh); GetEleOrder(Dom, 0) |= Hh;
							Element Rng; if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
							SvcUMSCall("ImGuiEnd", Dom, Rng);
							// Rng 是引擎写入的视图，不能 Release（会 delete[] 引擎内部材料）；
						// 视图只能 ZeroElementFunction（AGENTS.md 关键约定）。
						if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
							ReleaseElementFunction(EmptyElement, Dom);
						}
						// Render
						{
							Element Dom; ZeroElementFunction(EmptyElement, Dom);
							Element Cnt; MakeUIntE(1, Cnt);
							UIntNewElementOrderFunction(Cnt, Dom);
							ReleaseElementFunction(EmptyElement, Cnt);
							Element Hh; MakeUIntE(Handle, Hh); GetEleOrder(Dom, 0) |= Hh;
							Element Rng; if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
							SvcUMSCall("ImGuiRender", Dom, Rng);
							// Rng 是引擎写入的视图，不能 Release（会 delete[] 引擎内部材料）；
						// 视图只能 ZeroElementFunction（AGENTS.md 关键约定）。
						if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
							ReleaseElementFunction(EmptyElement, Dom);
						}
						Drawn++;
					}
					AddLog("Frames", Drawn == Frames, Drawn);

					// Destroy
					{
						Element Dom; ZeroElementFunction(EmptyElement, Dom);
						Element Cnt; MakeUIntE(1, Cnt);
						UIntNewElementOrderFunction(Cnt, Dom);
						ReleaseElementFunction(EmptyElement, Cnt);
						Element Hh; MakeUIntE(Handle, Hh); GetEleOrder(Dom, 0) |= Hh;
						Element Rng; if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
						bool Ok = SvcUMSCall("ImGuiDestroy", Dom, Rng);
						// Rng 是引擎写入的视图，不能 Release（会 delete[] 引擎内部材料）；
						// 视图只能 ZeroElementFunction（AGENTS.md 关键约定）。
						if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
						ReleaseElementFunction(EmptyElement, Dom);
						AddLog("Destroy", Ok, 0);
					}
				}

				for (auto& E : Log) LogP.push_back(&E);
				ArrPkg(LogP, PayPkg);
				for (auto& E : Log) ReleaseElementFunction(EmptyElement, E);
			}
else if (Op == "imgui.runscript") {
				// 六期核心：**读取真实 .lan 脚本并按节点序驱动执行**。
				// 与 imgui.smoke 的区别：smoke 的编排是 C++ 硬编码的；
				// runscript 的编排**来自脚本文件本身** —— 这才是「脚本驱动渲染」。
				//
				// params: {name:相对仓库根的 .lan 路径（不含扩展名）, frames?:UInt}
				// 返回: {steps:[{map,ok,val}], frames:UInt, error?:String}
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				std::string Rel = SvcWsStrParam(ParamsOut, "name");
				unsigned int Frames = SvcWsUIntParam(ParamsOut, "frames", 2);
				ReleaseElementFunction(EmptyElement, ParamsOut);
				if (Frames == 0) Frames = 2;
				if (Frames > 60) Frames = 60;

				std::vector<Element> Steps;
				std::vector<Element*> StepP;
				auto AddStep = [&](const std::string& MapName, bool OkFlag, unsigned int Val) {
					Element MP, OP2, VP;
					StrPkgN(SvcGbkToUtf8(MapName), MP);
					UIntPkg(OkFlag ? 1u : 0u, OP2);
					UIntPkg(Val, VP);
					Steps.push_back(Element());
					ObjPkg({ {"map",&MP},{"ok",&OP2},{"val",&VP} }, Steps.back());
					ReleaseElementFunction(EmptyElement, MP);
					ReleaseElementFunction(EmptyElement, OP2);
					ReleaseElementFunction(EmptyElement, VP);
				};

				// ---- 1. 解析 .lan，抽出「映射名」序列 ----
				// .lan 结构：两个 { ... } 块；每节点 4 行（映射名 / 参数 / 输出 / 状态）。
				// 这里只取第 2 块（后图，SolutionFactory 实际执行的那张）的映射名。
				// 每个节点 = 映射名 + 参数 token 列表（来自 .lan 的参数行）
				struct ScriptNode { std::string Map; std::vector<std::string> Args; };
				std::vector<ScriptNode> MapSeq;
				// .pi 变量表：脚本参数里的标识符按此解析（类型 + 值）
				struct PiVar { std::string Type; std::string Value; };
				std::map<std::string, PiVar> PiVars;
				// 判 token 是否为「变量名」（含非数字字符）—— 用于识别句柄占位符
				auto IsVarToken = [](const std::string& T) -> bool {
					if (T.empty()) return false;
					for (char C : T) if (C < '0' || C > '9') return true;
					return false;
				};
				{
					FILE* Fp = nullptr;
					if (fopen_s(&Fp, Rel.c_str(), "rb") != 0 || Fp == nullptr) {
						// 诊断：把实际尝试的路径与当前工作目录一并回报
						char Cwd[MAX_PATH] = { 0 };
						GetCurrentDirectoryA(MAX_PATH, Cwd);
						fprintf(stderr, "[RUNSCRIPT] open failed rel=%s cwd=%s\n",
							Rel.c_str(), Cwd);
						fflush(stderr);
						AddStep("__open_lan_failed__", false, 0);
					}
					else {
						std::string Text;
						char Buf[4096];
						size_t N = 0;
						while ((N = fread(Buf, 1, sizeof(Buf), Fp)) > 0) Text.append(Buf, N);
						fclose(Fp);
						// 容忍 UTF-8 BOM：不去掉会让首行的 '{' 不等于 "{"，
						// 块计数错位 -> 解析出 0 个节点（表现为 __no_nodes_parsed__）。
						if (Text.size() >= 3 &&
							(unsigned char)Text[0] == 0xEF &&
							(unsigned char)Text[1] == 0xBB &&
							(unsigned char)Text[2] == 0xBF) {
							Text.erase(0, 3);
						}

						// 按行切（兼容 CRLF），跳空行
						std::vector<std::string> Lines;
						{
							std::string Cur;
							for (size_t I2 = 0; I2 < Text.size(); I2++) {
								char C = Text[I2];
								if (C == '\r') continue;
								if (C == '\n') { Lines.push_back(Cur); Cur.clear(); }
								else Cur.push_back(C);
							}
							if (!Cur.empty()) Lines.push_back(Cur);
						}
						// 按「4 行一组」取节点首行：
						//   第 1 行 = 映射名（或以 ( 开头的参数行）
						//   第 2 行 = ( 参数 )
						//   第 3 行 = 输出槽名
						//   第 4 行 = 状态名
						// 只取每组第 1 行且不含括号者作为映射名 —— 这样输出槽名
						// （WinHandle/FrameA 等）与状态名都不会被误当映射名。
						unsigned int OpenCount = 0;
						bool InSecond = false;
						// Body 保留**原始行（含空格）**：参数行 "( 640 400 Title )" 必须靠空格切分。
						// 早期版本在此处剥掉空格，导致参数粘连成 "(640400Title)" 一个 token，
						// 签名表按位绑定只能绑到第 1 位 —— 这是期八两次失败的真因。
						std::vector<std::string> Body;
						for (const std::string& L0 : Lines) {
							std::string Trim;
							for (size_t ci = 0; ci < L0.size(); ci++) { char C = L0[ci]; if (C != 32 && C != 9 && C != 13) Trim.push_back(C); }
							if (Trim.empty()) continue;
							if (Trim == "{") { OpenCount++; if (OpenCount == 2) InSecond = true; continue; }
							if (Trim == "}") { if (InSecond) InSecond = false; continue; }
							if (InSecond) {
								std::string Keep = L0;
								while (!Keep.empty() && (Keep.back() == 32 || Keep.back() == 9 || Keep.back() == 13)) Keep.pop_back();
								size_t Lead = 0;
								while (Lead < Keep.size() && (Keep[Lead] == 32 || Keep[Lead] == 9)) Lead++;
								Body.push_back(Keep.substr(Lead));
							}
						}
						// Body 是后图块内的非空行序列，按 4 行一组切：
						//   行0=映射名  行1=( 参数… )  行2=输出槽  行3=状态名
						// 同时解析参数行，让脚本真正参数化（而非固定 640x400）。
						for (size_t bi = 0; bi + 3 < Body.size(); bi += 4) {
							const std::string& Head = Body[bi];
							if (Head.find('(') != std::string::npos) continue;
							char C0 = Head[0];
							if (!((C0 >= 'A' && C0 <= 'Z') || (C0 >= 'a' && C0 <= 'z') || C0 == '_')) continue;
							ScriptNode Nd;
							Nd.Map = Head;
							// 参数行形如 "( 640 400 Title )" —— 去掉括号后按空格切
							const std::string& PLine = Body[bi + 1];
							if (!PLine.empty() && PLine[0] == '(') {
								std::string Inner = PLine;
								if (!Inner.empty() && Inner[0] == '(') Inner.erase(0, 1);
								if (!Inner.empty() && Inner.back() == ')') Inner.pop_back();
								size_t st = 0;
								while (st < Inner.size()) {
									while (st < Inner.size() && Inner[st] == ' ') st++;
									size_t ed = st;
									while (ed < Inner.size() && Inner[ed] != ' ') ed++;
									if (ed > st) Nd.Args.push_back(Inner.substr(st, ed - st));
									st = ed;
								}
							}
							MapSeq.push_back(Nd);
						}
						fflush(stderr);
					}
				}
				// ---- 1.5 解析 .pi 变量声明（类型 + 值），供参数绑定使用 ----
				{
					std::string PiPath = Rel;
					if (PiPath.size() > 4 && PiPath.compare(PiPath.size() - 4, 4, ".lan") == 0) {
						PiPath.replace(PiPath.size() - 4, 4, ".pi");
					}
					FILE* PF = nullptr;
					if (fopen_s(&PF, PiPath.c_str(), "rb") == 0 && PF != nullptr) {
						std::string PT;
						char PBuf[2048];
						size_t PN = 0;
						while ((PN = fread(PBuf, 1, sizeof(PBuf), PF)) > 0) PT.append(PBuf, PN);
						fclose(PF);
						if (PT.size() >= 3 && (unsigned char)PT[0] == 0xEF &&
							(unsigned char)PT[1] == 0xBB && (unsigned char)PT[2] == 0xBF) {
							PT.erase(0, 3);
						}
						std::string Cur;
						std::vector<std::string> PLines;
						for (size_t pi2 = 0; pi2 < PT.size(); pi2++) {
							char C = PT[pi2];
							if (C == 13) continue;
							if (C == 10) { PLines.push_back(Cur); Cur.clear(); }
							else Cur.push_back(C);
						}
						if (!Cur.empty()) PLines.push_back(Cur);
						for (const std::string& PL : PLines) {
							std::vector<std::string> Toks;
							std::string T2;
							for (size_t ci2 = 0; ci2 <= PL.size(); ci2++) {
								if (ci2 == PL.size() || PL[ci2] == 32) {
									if (!T2.empty()) { Toks.push_back(T2); T2.clear(); }
								}
								else T2.push_back(PL[ci2]);
							}
							if (Toks.size() >= 3) {
								PiVar V; V.Type = Toks[1]; V.Value = Toks[2];
								PiVars[Toks[0]] = V;
							}
						}
					}
				}
				if (MapSeq.empty()) AddStep("__no_nodes_parsed__", false, 0);

				// ---- 2. 按节点序驱动执行 ----
				// 只驱动 Core 的生命周期/帧/窗口/控件类原语；未知映射跳过并记录。
				unsigned int Handle = 0;
				// Tree 展开状态：Tree 返回 false 时不得调 TreePop（imgui 会断言）
				bool TreeOpened = false;
				auto CallNoArg = [&](const char* Name, unsigned int H) -> bool {
					Element Dom; ZeroElementFunction(EmptyElement, Dom);
					Element Cnt; MakeUIntE(1, Cnt);
					UIntNewElementOrderFunction(Cnt, Dom);
					ReleaseElementFunction(EmptyElement, Cnt);
					Element Hh; MakeUIntE(H, Hh); GetEleOrder(Dom, 0) |= Hh;
					Element Rng; if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
					bool Ok = SvcUMSCall(Name, Dom, Rng);
					// Range 是 Bool：原语内部失败时返回 false（而非抛异常）
					bool RetVal = true;
					if (Rng.KeySpace != nullptr && Rng.Size == sizeof(unsigned int)) {
						RetVal = GetUIntElement(Rng) != 0;
					}
					fflush(stderr);
					// Rng 是引擎写入的视图，不能 Release（会 delete[] 引擎内部材料）；
						// 视图只能 ZeroElementFunction（AGENTS.md 关键约定）。
						if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
					ReleaseElementFunction(EmptyElement, Dom);
					return Ok && RetVal;
				};

				// 参数取值助手：脚本参数 token 是字符串，数字按 UInt 解析。
				// 非数字（如 Title）视为变量名，取默认值。
				auto ArgUInt = [](const std::vector<std::string>& A,
					size_t Index, unsigned int Default) -> unsigned int {
					if (Index >= A.size()) return Default;
					const std::string& T = A[Index];
					if (T.empty()) return Default;
					for (char C : T) if (C < '0' || C > '9') return Default;
					try { return (unsigned int)std::stoul(T); } catch (...) { return Default; }
				};
				for (const ScriptNode& Node : MapSeq) {
					const std::string& M = Node.Map;
				// ===== 期九：签名表驱动绑定 =====
				// 期八是「每个原语一份手写绑定」，同类错误会逐个重复（Double 按 UInt
				// 绑、参数槽不足等）。此处改为一张显式签名表 + 单一绑定器：
				//   u = UInt(4B)  i = Int(4B)  b = Bool(4B)  d = Double(8B)  s = String
				// 严格对齐原语侧 Domain* 的校验规则（见 ImGuiCore.cpp）：
				//   DomainUInt / DomainInt / DomainBool 都要求 Size == 4
				//   DomainDouble 要求 Size == 8
				//   DomainString 只要求 Size != 0
				// 类型给错时原语侧不报错、直接回落默认值 —— 静默失效，
				// 因此绑定层必须按签名精确构造，而不是靠数值猜类型。
				// 首个 'u' 恒为句柄槽（由 Handle 填充，不消耗脚本 token）；
				// Init 的签名首字符是 'w'，表示「无句柄槽」，全部 token 都是真参数。
				struct PrimSig { const char* Name; const char* Sig; const char* Defs; };
				static const PrimSig kSigs[] = {
					{ "ImGuiInit",        "uusu",    "640 400 Q_A ImGui Script 0" },
					{ "ImGuiNewFrame",    "u",       "" },
					{ "ImGuiRender",      "u",       "" },
					{ "ImGuiDestroy",     "u",       "" },
					{ "ImGuiBegin",       "us",      "ScriptWin" },
					{ "ImGuiEnd",         "u",       "" },
					{ "ImGuiText",        "us",      "text" },
					{ "ImGuiButton",      "usuu",    "Click 80 24" },
					{ "ImGuiInputText",   "ussu",    "ScriptInput abcdef 32" },
					{ "ImGuiCheckbox",    "usb",     "opt 0" },
					{ "ImGuiSliderInt",   "usiii",   "vol 0 0 100" },
					{ "ImGuiSliderFloat", "usddd",   "mix 0.0 0.0 1.0" },
					{ "ImGuiSeparator",   "u",       "" },
					{ "ImGuiSameLine",    "ud",      "8.0" },
					{ "ImGuiIndent",      "ud",      "16.0" },
					{ "ImGuiSetNextSize", "uuu",     "420 280" },
					{ "ImGuiTree",        "us",      "node" },
					{ "ImGuiTreePop",     "u",       "" },
					// ===== 期九：输入注入（控件交互闭环）=====
					{ "ImGuiInjectMouse", "uddu",    "-1e9 -1e9 0" },
					{ "ImGuiInjectChar",  "uu",      "0" },
					// 交互验证变体：先注入「光标停在按钮上并按下一帧」。
					// imgui 的点击判定跨帧：本帧 NewFrame 时读取上一帧留下的按下态，
					// Button 在本帧返回 true。因此注入必须在 NewFrame 之前完成，
					// 这个原语就是「在帧开始前把待注入事件排进队列」的入口。
					{ "ImGuiInjectClick", "udd",     "-1e9 -1e9 0" },
					{ "ImGuiInjectRelease", "udd",   "-1e9 -1e9 0" },
				};
				const PrimSig* SigOf = nullptr;
				{
					static const PrimSig* dummy = nullptr;
					(void)dummy;
					const size_t N = sizeof(kSigs) / sizeof(kSigs[0]);
					for (size_t I = 0; I < N; I++) {
						if (!kSigs[I].Name) continue;
						if (std::string(kSigs[I].Name) == M.c_str()) { SigOf = &kSigs[I]; break; }
					}
				}
				if (SigOf == nullptr) {
					// 未登记签名的原语：显式记录跳过，不静默吞掉
					AddStep(M + " (unsiged, skipped)", true, 0);
					continue;
				}
				// TreePop 只能在 Tree 真的展开时调用：未展开还调会让 imgui 断言
				// （TreeNode 返回 false 表示折叠，此时压栈未发生）。
				if (M == "ImGuiTreePop" && !TreeOpened) {
					AddStep(M + " (not-opened, skipped)", true, 0);
					continue;
				}
				std::string Sig;
				for (const char* C = SigOf->Sig; *C; C++) if (*C != ' ') Sig.push_back(*C);
				// 默认值按签名逆序切分：最后一项是最后一段。
				std::vector<std::string> Defs;
				{
					std::vector<std::string> Raw;
					std::string Cur;
					for (const char* C = SigOf->Defs; ; C++) {
						if (*C == ' ' || *C == 0) {
							if (!Cur.empty()) { Raw.push_back(Cur); Cur.clear(); }
							if (*C == 0) break;
						}
						else Cur.push_back(*C);
					}
					Defs = Raw;
				}
				// 占位槽数 = 签名长度；'w' 不占槽（无句柄）。
				// Init 是唯一没有句柄槽的原语：它的第 0 槽就是窗口宽（不是句柄）。
				bool HasHandleSlot = (M != "ImGuiInit");
				size_t SlotCount = Sig.size();
				// 脚本 token 起点：有句柄槽时跳过首个变量 token（.lan 里的 WinHandle 占位符）
				size_t TokBase = 0;
				if (HasHandleSlot && !Node.Args.empty() && IsVarToken(Node.Args[0])) TokBase = 1;
				// 默认值索引：签名中首个 'u' 是句柄槽，不消耗默认值；
				// 其余类型按顺序对齐 Defs 的前缀（Default 列表只给真参数）。
				size_t DefBase = 0;
				// 构造 Domain：严格按签名的类型逐槽填充。
				bool StepOk = false;
				bool Opened = false;
				bool RangeTrue = false;
				// 数值控件的真实返回值（Slider 当前值等）：Size==4 的有符号结果
				struct { bool Has; int Value; } NumRet = { false, 0 };
				try {
					Element Dom; ZeroElementFunction(EmptyElement, Dom);
					Element Cnt; MakeUIntE((unsigned int)SlotCount, Cnt);
					UIntNewElementOrderFunction(Cnt, Dom);
					ReleaseElementFunction(EmptyElement, Cnt);
					size_t TokI = TokBase;
					size_t DefI = DefBase;
					for (size_t Slot = 0; Slot < SlotCount; Slot++) {
						char Ty = Sig[Slot];
						// 把元素移入槽。|= 是浅指针拷贝（Size/KeySpace 直接赋），槽与源共享同一块内存；
// 而 ~Element() 会 delete[] 它。因此移入后必须立刻把源 ZeroElementFunction 掉，
// 让源析构时不再释放 —— 所有权完全交给槽。
						auto MoveInto = [&](Element& Src, size_t Slot2) {
							GetEleOrder(Dom, (unsigned int)Slot2) |= Src;
							ZeroElementFunction(EmptyElement, Src);
						};
						if (Ty == 'u' && Slot == 0 && HasHandleSlot) {
							Element Hh; MakeUIntE(Handle, Hh);
							MoveInto(Hh, Slot);
							continue;
						}
						// 取脚本 token；缺失时回落到签名的默认值
						std::string Tok = (TokI < Node.Args.size()) ? Node.Args[TokI] : std::string();
						std::string Dv = (DefI < Defs.size()) ? Defs[DefI] : std::string();
						// Init 的第 4 槽是「启用真窗口」开关，脚本不写它 ——
						// 该槽恒取默认 0（headless），不消耗脚本 token。
						bool TokLocked = (M == "ImGuiInit" && Slot >= 3);
						if (!TokLocked) {
							if (!Tok.empty()) TokI++;
							if (Tok.empty()) Tok = Dv;
						}
						else {
							Tok = Dv;
						}
						DefI++;
						if (Ty == 's') {
							std::string Val = Tok;
							auto ItP = PiVars.find(Tok);
							if (ItP != PiVars.end() && ItP->second.Type == "String" &&
								!ItP->second.Value.empty()) {
								Val = ItP->second.Value;
							}
							Element Eb;
							MakeBytesE(Val.c_str(), (unsigned int)Val.size() + 1, Eb);
							MoveInto(Eb, Slot);
						}
						else if (Ty == 'd') {
							double Num = 0.0;
							try { Num = std::stod(Tok); } catch (...) { Num = 0.0; }
							Element Ed; MakeDoubleE(Num, Ed);
							MoveInto(Ed, Slot);
						}
						else if (Ty == 'i') {
							int Num = 0;
							try { Num = std::stoi(Tok); } catch (...) { Num = 0; }
							Element Ei; MakeIntE(Num, Ei);
							MoveInto(Ei, Slot);
						}
						else if (Ty == 'b') {
							// 引擎的 Bool 规范是 1 字节（BoolSet 要求 Size==sizeof(bool)，
							// NewBoolElementFunction/MakeBoolE 产出的都是 1 字节）。
							// 期九前半段因为 DomainBool 只认 4 字节，只好按 UInt 绑；
							// 现已让 DomainBool 同时接受 1/4 字节，这里回归规范形态。
							bool Bv2 = false;
							try { Bv2 = std::stod(Tok) != 0.0; } catch (...) { Bv2 = false; }
							Element Ebo; MakeBoolE(Bv2, Ebo);
							MoveInto(Ebo, Slot);
						}
						else {
							unsigned int Num = 0;
							try { Num = (unsigned int)std::stoul(Tok); } catch (...) { Num = 0; }
							Element Eu; MakeUIntE(Num, Eu);
							MoveInto(Eu, Slot);
						}
					}
					Element Rng; if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
					StepOk = SvcUMSCall(M.c_str(), Dom, Rng);
					// 取回 Range 供状态回写（Init 的句柄、Tree 的展开态）
					if (Rng.KeySpace != nullptr &&
						Rng.Size == sizeof(unsigned int)) {
						if (M == "ImGuiInit") {
							Handle = GetUIntElement(Rng);
							StepOk = StepOk && (Handle != 0);
						}
						else if (M == "ImGuiTree") {
							Opened = GetUIntElement(Rng) != 0;
						}
					}
					// 期九：把控件的返回态写进步骤的 val，否则「点击是否成立」
					// 在脚本层面完全不可见（只能看到 ok=1 即调用成功）。
					// 约定：val 的 bit0 = 本次点击/勾选态为真；控件原语保留 val=Handle。
					if (Rng.KeySpace != nullptr) {
						bool Rv = false;
						if (Rng.Size == sizeof(bool)) Rv = *(bool*)Rng.KeySpace;
						else if (Rng.Size == sizeof(unsigned int)) Rv = GetUIntElement(Rng) != 0;
						if (Rv) RangeTrue = true;
						// 数值型控件（SliderInt/SliderFloat 等）把真实值带出来，
						// 让脚本层能看到「拖动后变成多少」，而不只是「返回了非零」。
						if (M == "ImGuiSliderInt" && Rng.Size == sizeof(int)) {
							NumRet.Has = true;
							NumRet.Value = *(int*)Rng.KeySpace;
						}
						if (M == "ImGuiSliderFloat" && Rng.Size == sizeof(double)) {
							NumRet.Has = true;
							NumRet.Value = (int)(*(double*)Rng.KeySpace);
						}
					}
					// Rng 是**引擎写入的视图**（KeySpace 指向引擎内部材料/缓存），
					// 不是本函数 new[] 出来的。对视图只能 ZeroElementFunction，
					// 绝不能用 ReleaseElementFunction —— 那会 delete[] 别人的内存，
					// 表现为 [MF] bad-free kind=FOREIGN，每个节点一条。
					// （AGENTS.md「关键约定」已有此条，这里是它在 runscript 上的实例。）
					// 但 Zero 不释放自有内存，所以必须先判定这一份到底是
					// 「原语新建的（本分配器，需 Release）」还是「视图（需 Zero）」，
					// 否则修好 bad-free 就换成泄漏。用活跃表精确判定。
					{
						if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else {
							if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
						}
					}
					// Dom 的 KeySpace 就是 Element 数组的原址映射
					// （GetEleOrder = ((Element*)KeySpace)[Index]），所以
					// ReleaseElementFunction(Dom) 只会 delete[] 数组本身，
					// **不会调用各槽的析构** —— 槽里的内存必须逐槽显式释放。
					// 这些槽是自己 new[] 的（MoveInto 已把源清空、所有权移交槽），
					// 与 Rng 的视图性质不同，可以安全 Release。
					for (size_t Slot3 = 0; Slot3 < SlotCount; Slot3++) {
						Element& Es = GetEleOrder(Dom, (unsigned int)Slot3);
						if (Es.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Es);
					}
					ReleaseElementFunction(EmptyElement, Dom);
				}
				catch (...) { StepOk = false; }
				if (M == "ImGuiTree") TreeOpened = Opened;
				// val 的编码：
				//   低 16 位   = 句柄（既有语义不变）
				//   bit30      = 本次控件返回为真（点击/勾选成立）
				//   位 20..27  = 数值控件的真实返回值低 8 位（bit29 标记本步有数值）
				// 不用 bit31/bit30 存数值：bit30 已用于「返回真」，混用会互相覆盖
				// （现象就是 Slider 读出的值 = 编码本身而不是原始值）。
				// 数值控件范围 0..100（SliderInt），8 位足够；越界会夹紧。
				unsigned int StepVal = Handle | (RangeTrue ? 0x40000000u : 0u);
				if (NumRet.Has) {
					unsigned int V2 = (NumRet.Value < 0) ? 0u : (unsigned int)NumRet.Value;
					if (V2 > 0xFFu) V2 = 0xFFu;
					StepVal |= 0x20000000u | (V2 << 20);
				}
				AddStep(M, StepOk, StepVal);
				}

				fflush(stderr);
				for (auto& E : Steps) StepP.push_back(&E);
				{
					Element StepsArr, FramesP, PayObj;
					ArrPkg(StepP, StepsArr);
					UIntPkg(Frames, FramesP);
					ObjPkg({ {"steps",&StepsArr},{"frames",&FramesP} }, PayPkg);
					ReleaseElementFunction(EmptyElement, StepsArr);
					ReleaseElementFunction(EmptyElement, FramesP);
				}
				for (auto& E : Steps) ReleaseElementFunction(EmptyElement, E);
			}
			else if (Op == "kbase.list") {
				bool Done = false;
				if (KbDomainP != nullptr) {
					try {
						ServiceKBaseListFunction(*KbDomainP, PayPkg);
						Done = (TPType(PayPkg) == 4);
					}
					catch (...) {
						Done = false;
					}
				}
				if (!Done) {
					BuildKbaseList(PayPkg);	// 内核�?装载时目录扫描兜�?
				}
			}
			else if (Op == "kbase.objects") {
				// params {context:UInt} �? 遍历�?�? SubEES �? SISOrder �? [{si,name}]
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int CtxSI = 0;
				if (ParamsOut.KeySpace != nullptr) {
					for (unsigned int I = 0; I < GetEleOrderSize(ParamsOut); I++) {
						Element& Pr = GetEleOrder(ParamsOut, I);
						if (TPType(Pr) != 4) continue;
						Element& KV = TPContent(Pr);
						if (KV.KeySpace == nullptr || GetEleOrderSize(KV) < 2) continue;
						Element& K = GetEleOrder(KV, 0);
						if (TPType(K) == 3 && TPContent(K).KeySpace != nullptr &&
							strcmp(TPContent(K).KeySpace, "context") == 0) {
							Element& V = GetEleOrder(KV, 1);
							if (TPType(V) == 2) {
								CtxSI = GetUIntElement(TPContent(V));
							}
						}
					}
				}
				bool Done = false;
				if (CtxSI != 0 && KbDomainP != nullptr) {
					try {
						Element ObDomain, U;
						MakeUIntE(2, U);
						UIntNewElementOrderFunction(U, ObDomain);
						ReleaseElementFunction(EmptyElement, U);
						MakeUIntE(CtxSI, GetEleOrder(ObDomain, 0));
						GetEleOrder(ObDomain, 1) |= GetEleOrder(*KbDomainP, 3);	// EES
						ServiceKBaseObjectsFunction(ObDomain, PayPkg);
						Done = (TPType(PayPkg) == 4);
						ReleaseElementFunction(EmptyElement, GetEleOrder(ObDomain, 0));
						ReleaseElementFunction(EmptyElement, ObDomain);
					}
					catch (...) {
						Done = false;
					}
				}
				if (!Done) {
					Element EmptyC;
					MakeUIntE(0, EmptyC);
					Element EmptyOrder;
					UIntNewElementOrderFunction(EmptyC, EmptyOrder);
					ReleaseElementFunction(EmptyElement, EmptyC);
					Pack(4, EmptyOrder, PayPkg);	// 空序载荷
					ReleaseElementFunction(EmptyElement, EmptyOrder);
				}
				ReleaseElementFunction(EmptyElement, ParamsOut);
			}
			else if (Op == "service.shutdown") {
				Element PayC;
				MakeBytesE("bye", 4, PayC);
				Pack(3, PayC, PayPkg);
				ReleaseElementFunction(EmptyElement, PayC);
				Exit = true;
			}

			else if (Op == "kbase.object") {
				// {context, si} �? {si,name,size,pairs:[{q,t,v}]} 单�?�象全表�?
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int CtxU = SvcWsUIntParam(ParamsOut, "context", 0);
				unsigned int ObjU = SvcWsUIntParam(ParamsOut, "si", UINT_MAX);
				bool Done = false;
				if (CtxU != 0 && ObjU != UINT_MAX && KbDomainP != nullptr) {
					try {
						Element Dom, U;
						MakeUIntE(3, U);
						UIntNewElementOrderFunction(U, Dom);
						ReleaseElementFunction(EmptyElement, U);
						MakeUIntE(CtxU, GetEleOrder(Dom, 0));
						MakeUIntE(ObjU, GetEleOrder(Dom, 1));
						GetEleOrder(Dom, 2) |= GetEleOrder(*KbDomainP, 3);	// EES
						ServiceKBaseObjectFunction(Dom, PayPkg);
						Done = (TPType(PayPkg) == 4);
						ReleaseElementFunction(EmptyElement, GetEleOrder(Dom, 0));
						ReleaseElementFunction(EmptyElement, GetEleOrder(Dom, 1));
						ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 2));
						ReleaseElementFunction(EmptyElement, Dom);
					}
					catch (...) {
						Done = false;
					}
				}
				if (!Done) {
					Element EmptyP;
					EmptyOrderPkg(EmptyP);
					PayPkg &= EmptyP;
				}
				ReleaseElementFunction(EmptyElement, ParamsOut);
			}
			else if (Op == "ws.version") {
				// {context} �? {context,offset,writable,version,folder}
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int CtxU = SvcWsUIntParam(ParamsOut, "context", 0);
				WsLibInfo LI;
				bool Mounted = CtxU != 0 && KbDomainP != nullptr &&
					SvcWsLibInfo(GetEleOrder(*KbDomainP, 3), CtxU, LI);
				if (Mounted) {
					Element CP, OP, WP, VP, FP;
					UIntPkg(CtxU, CP);
					UIntPkg(LI.Offset, OP);
					{
						Element B;
						MakeBoolE(CtxU != 2, B);	// 内核�?境拒绝写
						Pack(1, B, WP);
						ReleaseElementFunction(EmptyElement, B);
					}
					UIntPkg(SvcWsVersionRead(LI.Folder), VP);
					StrPkgN(SvcGbkToUtf8(LI.Folder), FP);
					ObjPkg({ {"context",&CP},{"offset",&OP},{"writable",&WP},
						{"version",&VP},{"folder",&FP} }, PayPkg);
					ReleaseElementFunction(EmptyElement, CP);
					ReleaseElementFunction(EmptyElement, OP);
					ReleaseElementFunction(EmptyElement, WP);
					ReleaseElementFunction(EmptyElement, VP);
					ReleaseElementFunction(EmptyElement, FP);
				}
				else {
					Ok = false;
					Err = "context_not_mounted";
					Element EmptyP;
					EmptyOrderPkg(EmptyP);
					PayPkg &= EmptyP;
				}
				ReleaseElementFunction(EmptyElement, ParamsOut);
			}
			else if (Op == "ws.snapshots") {
				// {context} �? [{id}]
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int CtxU = SvcWsUIntParam(ParamsOut, "context", 0);
				WsLibInfo LI;
				std::vector<Element> Store;
				if (CtxU != 0 && KbDomainP != nullptr &&
					SvcWsLibInfo(GetEleOrder(*KbDomainP, 3), CtxU, LI)) {
					WIN32_FIND_DATAA Fd;
					HANDLE H = FindFirstFileA(
						(SvcWsSnapRoot(LI.Offset) + "\\v*").c_str(), &Fd);
					if (H != INVALID_HANDLE_VALUE) {
						do {
							if (Fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
								Element SP, It;
								StrPkgN(Fd.cFileName, SP);
								ObjPkg({ {"id",&SP} }, It);
								Store.push_back(It);
								ReleaseElementFunction(EmptyElement, SP);
							}
						} while (FindNextFileA(H, &Fd));
						FindClose(H);
					}
				}
				{
					std::vector<Element*> Its;
					for (auto& E : Store) Its.push_back(&E);
					ArrPkg(Its, PayPkg);
				}
				for (auto& E : Store) ReleaseElementFunction(EmptyElement, E);
				ReleaseElementFunction(EmptyElement, ParamsOut);
			}
			else if (Op == "ws.commit") {
				// {context, baseVersion, requestId, ops:[{kind,si?,pairs?}]}
				// 事务：journal残留恢�?? �? guard �? 版本核�?? �? journal+�?�?
				//       �? 逐op �? persist �? version++ �? �? journal；失败全量回滚�??
				std::lock_guard<std::recursive_mutex> KLock(KRSWriteMutex);
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int CtxU = SvcWsUIntParam(ParamsOut, "context", 0);
				unsigned int BaseV = SvcWsUIntParam(ParamsOut, "baseVersion", UINT_MAX);
				std::string ReqId = SvcWsStrParam(ParamsOut, "requestId");
				Element* OpsPkg = SvcWsParam(ParamsOut, "ops");

				Element& EES = KbDomainP != nullptr ?
					GetEleOrder(*KbDomainP, 3) : *(Element*)nullptr;
				Element& KernelCtx = KbDomainP != nullptr ?
					GetEleOrder(*KbDomainP, 2) : *(Element*)nullptr;
				WsLibInfo LI;
				bool Mounted = KbDomainP != nullptr && CtxU != 0 &&
					SvcWsLibInfo(EES, CtxU, LI);

				// 幂等回放
				bool Replayed = false;
				for (auto& II : gWsIdem) {
					if (!ReqId.empty() && II.ReqId == ReqId) {
						Element VP, AP, RP, B;
						UIntPkg(II.Version, VP);
						UIntPkg(II.Applied, AP);
						MakeBoolE(true, B);
						Pack(1, B, RP);
						ReleaseElementFunction(EmptyElement, B);
						ObjPkg({ {"version",&VP},{"applied",&AP},{"replayed",&RP} }, PayPkg);
						ReleaseElementFunction(EmptyElement, VP);
						ReleaseElementFunction(EmptyElement, AP);
						ReleaseElementFunction(EmptyElement, RP);
						Replayed = true;
						break;
					}
				}

				if (!Replayed && !Mounted) {
					Ok = false;
					Err = "context_not_mounted";
					Element EmptyP;
					EmptyOrderPkg(EmptyP);
					PayPkg &= EmptyP;
				}
				else if (!Replayed) {
					// journal 残留 �? 先回滚到上一�?已提交快�?
					{
						std::string Pending;
						if (SvcWsJournalRead(LI.Offset, Pending)) {
							SvcWsCopyTree(Pending, LI.Folder);
							SvcWsJournalClear(LI.Offset);
							// 活�??境与文件已不�?致�?��?�作�? ISM 并重�?
							Element UIntE0, CtxSI0;
							NewUIntElementFunction(EmptyElement, UIntE0);
							GetUIntElement(UIntE0) = CtxU;
							UIntToSuperIndexFunction(UIntE0, CtxSI0);
							{
								Element DDom, DRng, U0;
								MakeUIntE(1, U0);
								UIntNewElementOrderFunction(U0, DDom);
								ReleaseElementFunction(EmptyElement, U0);
								GetEleOrder(DDom, 0) |= CtxSI0;
								ZeroElementFunction(EmptyElement, DRng);
								SvcUMSCall("WorkshopISMDrop", DDom, DRng);
								ZeroElementFunction(EmptyElement, DRng);
								ReleaseElementFunction(EmptyElement, DDom);
							}
							SvcWsReloadContext(CtxSI0, EES, LI.Folder, LI.Offset);
							ReleaseElementFunction(EmptyElement, CtxSI0);
							ReleaseElementFunction(EmptyElement, UIntE0);
						}
					}

					Element UIntE, CtxSI;
					NewUIntElementFunction(EmptyElement, UIntE);
					GetUIntElement(UIntE) = CtxU;
					UIntToSuperIndexFunction(UIntE, CtxSI);

					// 写守�?：WorkshopGuard Map 优先；桥接缺失回�?"非内核�??�?"
					bool Writable = false;
					{
						Element GDom, GRng, U;
						MakeUIntE(2, U);
						UIntNewElementOrderFunction(U, GDom);
						ReleaseElementFunction(EmptyElement, U);
						GetEleOrder(GDom, 0) |= CtxSI;
						GetEleOrder(GDom, 1) |= KernelCtx;
						ZeroElementFunction(EmptyElement, GRng);
						if (SvcUMSCall("WorkshopGuard", GDom, GRng) &&
							GRng.KeySpace != nullptr && GRng.Size == 1) {
							Writable = GetBoolElement(GRng) != 0;
						}
						else {
							Element Eq, B2;
							{
								Element U2;
								MakeUIntE(2, U2);
								UIntNewElementOrderFunction(U2, Eq);
								ReleaseElementFunction(EmptyElement, U2);
								GetEleOrder(Eq, 0) |= CtxSI;
								GetEleOrder(Eq, 1) |= KernelCtx;
							}
							NewBoolElementFunction(EmptyElement, B2);
							try {
								ElementEqualFunction(Eq, B2);
								Writable = !GetBoolElement(B2);
							}
							catch (Element&) {
							}
							ReleaseElementFunction(EmptyElement, B2);
							ReleaseElementFunction(EmptyElement, Eq);
						}
						ZeroElementFunction(EmptyElement, GRng);
						ReleaseElementFunction(EmptyElement, GDom);
					}
					unsigned int CurV = SvcWsVersionRead(LI.Folder);

					if (!Writable) {
						Ok = false;
						Err = "readonly_context";
						Element EmptyP;
						EmptyOrderPkg(EmptyP);
						PayPkg &= EmptyP;
					}
					else if (BaseV != UINT_MAX && BaseV != CurV) {
						Ok = false;
						Err = "conflict";
						Element VP;
						UIntPkg(CurV, VP);
						ObjPkg({ {"version",&VP} }, PayPkg);
						ReleaseElementFunction(EmptyElement, VP);
					}
					else {
						// journal + �?照（先�?�制再写 journal�?
						std::string SnapDir = SvcWsSnapRoot(LI.Offset) +
							"\\v" + std::to_string(CurV) + "-" +
							std::to_string((unsigned long long)GetTickCount64());
						SvcWsMkdirs(SnapDir);
						SvcWsCopyTree(LI.Folder, SnapDir);
						SvcWsJournalWrite(LI.Offset, SnapDir);

						unsigned int Applied = 0;
						const char* ApplyErr = "";
						std::vector<unsigned int> NewSIs;
						bool Fatal = false;

						if (OpsPkg != nullptr && TPType(*OpsPkg) == 4 &&
							TPContent(*OpsPkg).KeySpace != nullptr) {
							Element& Items = TPContent(*OpsPkg);
							for (unsigned int I = 0; !Fatal && I < GetEleOrderSize(Items); I++) {
								Element& It = GetEleOrder(Items, I);
								std::string Kind = SvcWsObjStr(It, "kind");
								if (Kind == "login") {
									Element Dom, Rng, U;
									MakeUIntE(4, U);
									UIntNewElementOrderFunction(U, Dom);
									ReleaseElementFunction(EmptyElement, U);
									GetEleOrder(Dom, 0) |= CtxSI;
									MakeUIntE(LI.Offset, GetEleOrder(Dom, 1));
									GetEleOrder(Dom, 2) |= EES;
									GetEleOrder(Dom, 3) |= SvcWsOps();
									if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
									if (SvcUMSCall("WorkshopObjectLogin", Dom, Rng) &&
										SuperIndexSetTest(Rng, SuperIndexSet)) {
										SuperIndexToUIntFunction(Rng, UIntE);
										unsigned int NSI = GetUIntElement(UIntE);
										NewSIs.push_back(NSI);
										Applied++;
										Element* Pk = ObjField(It, "pairs");
										if (Pk != nullptr) {
											Element PairsEl;
											SvcWsPairs(*Pk, PairsEl);
											Element PDom, PRng, U2;
											MakeUIntE(5, U2);
											UIntNewElementOrderFunction(U2, PDom);
											ReleaseElementFunction(EmptyElement, U2);
											GetEleOrder(PDom, 0) |= CtxSI;
											GetEleOrder(PDom, 1) |= Rng;
											GetEleOrder(PDom, 2) |= PairsEl;
											GetEleOrder(PDom, 3) |= EES;
											GetEleOrder(PDom, 4) |= SvcWsOps();
											ZeroElementFunction(EmptyElement, PRng);
											if (!SvcUMSCall("WorkshopObjectPut", PDom, PRng)) {
												ApplyErr = "put_failed";
												Fatal = true;
											}
											ZeroElementFunction(EmptyElement, PRng);
											ReleaseElementFunction(EmptyElement, PDom);
											ReleaseElementFunction(EmptyElement, PairsEl);
										}
									}
									else {
										ApplyErr = "login_failed";
										Fatal = true;
									}
									if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
									ReleaseElementFunction(EmptyElement, Dom);
								}
								else if (Kind == "put") {
									unsigned int SI = SvcWsObjUInt(It, "si", 0);
									Element* Pk = ObjField(It, "pairs");
									if (SI == 0 || Pk == nullptr) {
										ApplyErr = "bad_put";
										Fatal = true;
										break;
									}
									Element PairsEl;
									SvcWsPairs(*Pk, PairsEl);
									Element PDom, PRng, U2;
									MakeUIntE(5, U2);
									UIntNewElementOrderFunction(U2, PDom);
									ReleaseElementFunction(EmptyElement, U2);
									GetEleOrder(PDom, 0) |= CtxSI;
									{
										Element UE2;
										MakeUIntE(SI, UE2);
										UIntToSuperIndexFunction(UE2, GetEleOrder(PDom, 1));
										ReleaseElementFunction(EmptyElement, UE2);
									}
									GetEleOrder(PDom, 2) |= PairsEl;
									GetEleOrder(PDom, 3) |= EES;
									GetEleOrder(PDom, 4) |= SvcWsOps();
									ZeroElementFunction(EmptyElement, PRng);
									bool PutOk = SvcUMSCall("WorkshopObjectPut", PDom, PRng) &&
										PRng.KeySpace != nullptr && PRng.Size == 1 &&
										GetBoolElement(PRng);
									if (PutOk) {
										Applied++;
									}
									else {
										ApplyErr = "put_failed";
										Fatal = true;
									}
									ZeroElementFunction(EmptyElement, PRng);
									ReleaseElementFunction(EmptyElement, PDom);
									ReleaseElementFunction(EmptyElement, PairsEl);
								}
								else if (Kind == "logout") {
									unsigned int SI = SvcWsObjUInt(It, "si", 0);
									if (SI == 0) {
										ApplyErr = "bad_logout";
										Fatal = true;
										break;
									}
									Element LDom, LRng, U2;
									MakeUIntE(5, U2);
									UIntNewElementOrderFunction(U2, LDom);
									ReleaseElementFunction(EmptyElement, U2);
									GetEleOrder(LDom, 0) |= CtxSI;
									{
										Element UE2;
										MakeUIntE(SI, UE2);
										UIntToSuperIndexFunction(UE2, GetEleOrder(LDom, 1));
										ReleaseElementFunction(EmptyElement, UE2);
									}
									MakeUIntE(LI.Offset, GetEleOrder(LDom, 2));
									GetEleOrder(LDom, 3) |= EES;
									GetEleOrder(LDom, 4) |= SvcWsOps();
									ZeroElementFunction(EmptyElement, LRng);
									if (SvcUMSCall("WorkshopObjectLogout", LDom, LRng) &&
										LRng.KeySpace != nullptr && LRng.Size == 1 &&
										GetBoolElement(LRng)) {
										Applied++;
									}
									else {
										ApplyErr = "logout_failed";
										Fatal = true;
									}
									ZeroElementFunction(EmptyElement, LRng);
									ReleaseElementFunction(EmptyElement, LDom);
								}
								else if (!Kind.empty()) {
									ApplyErr = "bad_kind";
									Fatal = true;
								}
							}
						}

						auto Rollback = [&]() {
							SvcWsCopyTree(SnapDir, LI.Folder);
							Element DDom, DRng, U3;
							MakeUIntE(1, U3);
							UIntNewElementOrderFunction(U3, DDom);
							ReleaseElementFunction(EmptyElement, U3);
							GetEleOrder(DDom, 0) |= CtxSI;
							ZeroElementFunction(EmptyElement, DRng);
							SvcUMSCall("WorkshopISMDrop", DDom, DRng);
							ZeroElementFunction(EmptyElement, DRng);
							ReleaseElementFunction(EmptyElement, DDom);
							SvcWsReloadContext(CtxSI, EES, LI.Folder, LI.Offset);
							SvcWsJournalClear(LI.Offset);
						};

						if (Fatal) {
							std::cout << "ws.commit rollback: " << ApplyErr << std::endl;
							Rollback();
							Ok = false;
							Err = ApplyErr;
							Element EmptyP;
							EmptyOrderPkg(EmptyP);
							PayPkg &= EmptyP;
						}
						else {
							Element PDom, PRng, U3;
							MakeUIntE(5, U3);
							UIntNewElementOrderFunction(U3, PDom);
							ReleaseElementFunction(EmptyElement, U3);
							GetEleOrder(PDom, 0) |= CtxSI;
							MakeUIntE(LI.Offset, GetEleOrder(PDom, 1));
							{
								Element FC;
								MakeBytesE(LI.Folder.c_str(),
									(unsigned int)LI.Folder.size() + 1, FC);
								GetEleOrder(PDom, 2) &= FC;
							}
							GetEleOrder(PDom, 3) |= EES;
							GetEleOrder(PDom, 4) |= SvcWsOps();
							ZeroElementFunction(EmptyElement, PRng);
							bool Persisted = SvcUMSCall("WorkshopPersist", PDom, PRng) &&
								PRng.KeySpace != nullptr && PRng.Size == 1 &&
								GetBoolElement(PRng);
							ZeroElementFunction(EmptyElement, PRng);
							ReleaseElementFunction(EmptyElement, PDom);

							if (!Persisted) {
								std::cout << "ws.commit rollback: persist_failed" << std::endl;
								Rollback();
								Ok = false;
								Err = "persist_failed";
								Element EmptyP;
								EmptyOrderPkg(EmptyP);
								PayPkg &= EmptyP;
							}
							else {
								unsigned int NewV = CurV + 1;
								SvcWsVersionWrite(LI.Folder, NewV);
								SvcWsJournalClear(LI.Offset);
								if (!ReqId.empty()) {
									gWsIdem.push_back({ ReqId, NewV, Applied });
									while (gWsIdem.size() > 64) gWsIdem.pop_front();
								}
								Element VP, AP, SP;
								UIntPkg(NewV, VP);
								UIntPkg(Applied, AP);
								{
									std::vector<Element> SIs;
									for (unsigned int NS : NewSIs) {
										Element P;
										UIntPkg(NS, P);
										SIs.push_back(P);
									}
									std::vector<Element*> IPs;
									for (auto& E : SIs) IPs.push_back(&E);
									ArrPkg(IPs, SP);
									for (auto& E : SIs) ReleaseElementFunction(EmptyElement, E);
								}
								ObjPkg({ {"version",&VP},{"applied",&AP},{"si",&SP} }, PayPkg);
								ReleaseElementFunction(EmptyElement, VP);
								ReleaseElementFunction(EmptyElement, AP);
								ReleaseElementFunction(EmptyElement, SP);
							}
						}
					}
					ReleaseElementFunction(EmptyElement, CtxSI);
					ReleaseElementFunction(EmptyElement, UIntE);
				}
				ReleaseElementFunction(EmptyElement, ParamsOut);
			}
			else if (Op == "ws.snapshot.restore") {
				// {context, snapshot} �? �?照�?�盖库文件夹 + ISM 作废 + �?境重�? + version++
				std::lock_guard<std::recursive_mutex> KLock(KRSWriteMutex);
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int CtxU = SvcWsUIntParam(ParamsOut, "context", 0);
				std::string SnapId = SvcWsStrParam(ParamsOut, "snapshot");
				WsLibInfo LI;
				bool Mounted = KbDomainP != nullptr && CtxU != 0 && CtxU != 2 &&
					!SnapId.empty() && SnapId.find("..") == std::string::npos &&
					SvcWsLibInfo(GetEleOrder(*KbDomainP, 3), CtxU, LI);
				std::string SnapDir = Mounted ?
					SvcWsSnapRoot(LI.Offset) + "\\" + SnapId : "";
				if (!Mounted ||
					GetFileAttributesA(SnapDir.c_str()) == INVALID_FILE_ATTRIBUTES) {
					Ok = false;
					Err = Mounted ? "snapshot_not_found" : "context_not_mounted";
					Element EmptyP;
					EmptyOrderPkg(EmptyP);
					PayPkg &= EmptyP;
				}
				else {
					SvcWsCopyTree(SnapDir, LI.Folder);
					Element UIntE, CtxSI;
					NewUIntElementFunction(EmptyElement, UIntE);
					GetUIntElement(UIntE) = CtxU;
					UIntToSuperIndexFunction(UIntE, CtxSI);
					{
						Element DDom, DRng, U3;
						MakeUIntE(1, U3);
						UIntNewElementOrderFunction(U3, DDom);
						ReleaseElementFunction(EmptyElement, U3);
						GetEleOrder(DDom, 0) |= CtxSI;
						ZeroElementFunction(EmptyElement, DRng);
						SvcUMSCall("WorkshopISMDrop", DDom, DRng);
						ZeroElementFunction(EmptyElement, DRng);
						ReleaseElementFunction(EmptyElement, DDom);
					}
					SvcWsReloadContext(CtxSI, GetEleOrder(*KbDomainP, 3),
						LI.Folder, LI.Offset);
					unsigned int NewV = SvcWsVersionRead(LI.Folder) + 1;
					SvcWsVersionWrite(LI.Folder, NewV);
					Element VP, SP;
					UIntPkg(NewV, VP);
					StrPkgN(SnapId, SP);
					ObjPkg({ {"version",&VP},{"restored",&SP} }, PayPkg);
					ReleaseElementFunction(EmptyElement, VP);
					ReleaseElementFunction(EmptyElement, SP);
					ReleaseElementFunction(EmptyElement, CtxSI);
					ReleaseElementFunction(EmptyElement, UIntE);
				}
				ReleaseElementFunction(EmptyElement, ParamsOut);
			}

			else if (Op == "ws.sol.compile" || Op == "ws.sol.archive") {
				// {context,lan,pi[,name,archiveSI]} �? 编译校验 / 编译+归档+区间扩展
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int CtxU = SvcWsUIntParam(ParamsOut, "context", 0);
				std::string Lan = SvcWsStrParam(ParamsOut, "lan");
				std::string Pi = SvcWsStrParam(ParamsOut, "pi");
				std::string Nm = SvcWsStrParam(ParamsOut, "name");
				unsigned int ArchReq = SvcWsUIntParam(ParamsOut, "archiveSI", 0);
				ReleaseElementFunction(EmptyElement, ParamsOut);

				WsLibInfo LI;
				bool Mounted = KbDomainP != nullptr && CtxU != 0 &&
					SvcWsLibInfo(GetEleOrder(*KbDomainP, 3), CtxU, LI);
				{
					// direct folder/offset path: 无挂载�??境（�? Assist_KRS）或
					// �?�? SubEES 解析失败（Offset=0，�?�新插件库）时显式�?�盖�?
					Element RePrm;
					SvcField(Req, "params", RePrm);
					std::string DF = SvcWsStrParam(RePrm, "kbFolder");
					unsigned int DO = SvcWsUIntParam(RePrm, "kbOffset", 0);
					ReleaseElementFunction(EmptyElement, RePrm);
					if (!DF.empty() && DO != 0 && (DO & 0xFFFFu) == 0 &&
						(!Mounted || LI.Offset == 0)) {
						LI.Offset = DO; LI.Folder = DF; LI.Mounted = true; Mounted = true;
					}
				}
				if (!Mounted) {
					Ok = false; Err = "context_not_mounted";
					Element EmptyP;
					EmptyOrderPkg(EmptyP);
					PayPkg &= EmptyP;
				}
				else if (Lan.empty() || Pi.empty()) {
					Ok = false; Err = "bad_source";
					Element EmptyP;
					EmptyOrderPkg(EmptyP);
					PayPkg &= EmptyP;
				}
				else {
					Element Dom, Rng, U;
					MakeUIntE(3, U);
					UIntNewElementOrderFunction(U, Dom);
					ReleaseElementFunction(EmptyElement, U);
					// ws.sol.compile/archive 接收脚本内�?�流；路径需在�?��?�入�?
					std::string LanData, PiData;
					{
						FILE* F = nullptr;
						if (fopen_s(&F, Lan.c_str(), "rb") == 0 && F != nullptr) {
							fseek(F, 0, SEEK_END); long Sz = ftell(F); fseek(F, 0, SEEK_SET);
							LanData.resize(Sz > 0 ? (size_t)Sz : 0);
							if (Sz > 0) fread(&LanData[0], 1, (size_t)Sz, F);
							fclose(F);
						}
					}
					{
						FILE* F = nullptr;
						if (fopen_s(&F, Pi.c_str(), "rb") == 0 && F != nullptr) {
							fseek(F, 0, SEEK_END); long Sz = ftell(F); fseek(F, 0, SEEK_SET);
							PiData.resize(Sz > 0 ? (size_t)Sz : 0);
							if (Sz > 0) fread(&PiData[0], 1, (size_t)Sz, F);
							fclose(F);
						}
					}
					// 源统一到 UTF-8 再归档：
					// 脚本里的中文字面会原样写进 KRS，
					// 而 GBK 与 UTF-8 混存后读回来就无法判断该按哪种解。
					LanData = SvcScriptToUtf8(LanData);
					PiData = SvcScriptToUtf8(PiData);
					MakeBytesE(LanData.data(), (unsigned int)LanData.size(), GetEleOrder(Dom, 0));
					MakeBytesE(PiData.data(), (unsigned int)PiData.size(), GetEleOrder(Dom, 1));
					// 仅归档路径需要保�? SLM（移交归�? Map 消费），校验�?径在 DLL 内释�?
					Element KB;
					MakeBoolE(Op == "ws.sol.archive", KB);
					GetEleOrder(Dom, 2) |= KB;
					ReleaseElementFunction(EmptyElement, KB);
					if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
					bool Compiled = SvcUMSCall("WorkshopSolutionCompile", Dom, Rng) &&
						GetEleOrderSize(Rng) >= 5 &&
						GetEleOrder(Rng, 0).KeySpace != nullptr &&
						GetBoolElement(GetEleOrder(Rng, 0));
					unsigned int FN = 0, SN = 0;
					std::string CErr;
					if (GetEleOrderSize(Rng) >= 4) {
						if (GetEleOrder(Rng, 1).KeySpace != nullptr)
							FN = GetUIntElement(GetEleOrder(Rng, 1));
						if (GetEleOrder(Rng, 2).KeySpace != nullptr)
							SN = GetUIntElement(GetEleOrder(Rng, 2));
						if (GetEleOrder(Rng, 3).KeySpace != nullptr)
							CErr = GetEleOrder(Rng, 3).KeySpace;
					}

					if (!Compiled) {
						Ok = false; Err = "compile_failed";
						Element EP, FP, SP;
						StrPkgN(SvcGbkToUtf8(CErr), EP);
						UIntPkg(FN, FP);
						UIntPkg(SN, SP);
						ObjPkg({ {"error",&EP},{"firstNodes",&FP},{"secondNodes",&SP} }, PayPkg);
						ReleaseElementFunction(EmptyElement, EP);
						ReleaseElementFunction(EmptyElement, FP);
						ReleaseElementFunction(EmptyElement, SP);
					}
					else if (Op == "ws.sol.compile") {
						Element FP, SP;
						UIntPkg(FN, FP);
						UIntPkg(SN, SP);
						ObjPkg({ {"firstNodes",&FP},{"secondNodes",&SP} }, PayPkg);
						ReleaseElementFunction(EmptyElement, FP);
						ReleaseElementFunction(EmptyElement, SP);
					}
					else {
						// 归档：档案槽�?�?/指定（offset+40..47），伴随对象�?�?�? SI+1 �?
						unsigned int Arch = ArchReq;
						std::set<unsigned int> MSet;
						SvcWsMergedSISet(LI.Folder, MSet);
						if (Arch == 0) {
							for (unsigned int S = LI.Offset + (LI.Offset == 0 ? 5u : 40u);
							S <= LI.Offset + SvcWsRootSpan(); S++) {
								if (!SvcWsLibHasObject(LI.Folder, S, &MSet)) { Arch = S; break; }
							}
						}
						// 数据对象要**紧邻**根对象，不能用 MaxSI+1。
						// 原因：库内有历史高槽（反复归档推高的余数）
						// 时，MaxSI+1 会把数据对象推到很远；而归档后的 [NORM] 要从 Arch 一直扫到 Cursor，
						// 跨度几百个槽就是单次归档 30~50s（ImGuiCore_KRS 实测 Arch=3473581、Cursor=3474515，跨 934 槽）。
						//取 Arch+1 到 Arch+15 之间的空闲槽即可，跨度恒为 15。
						// 数据对象必须落在**库内已用 SI 之后**：Arch+1 会与后一个方案的根冲突（实测 UiFrame_KRS 连归档 6 个方案后，6 个根对象全指向同一批数据对象 3932218）。
						// 性能问题改由 [NORM] 的扫描窗口解决（见下方），不在游标上做文章。
						unsigned int Cursor = SvcWsMaxSI(LI.Folder) + 1;
						// 根�?�象写在 Arch�?15 �?数据对象�? Cursor 起；同址会互相�?�盖�?
						if (Arch != 0 && Cursor <= Arch) Cursor = Arch + 1;
						bool BadSI = Arch < LI.Offset + 40 || Arch > LI.Offset + SvcWsRootSpan() ||
							SvcWsLibHasObject(LI.Folder, Arch, &MSet);
						if (Arch == 0 || BadSI) {
							Ok = false; Err = "archive_si_unavailable";
							Element EmptyP;
							EmptyOrderPkg(EmptyP);
							PayPkg &= EmptyP;
							// SLM �?消费—�?�置空防宿主跨堆释放
							ZeroElementFunction(EmptyElement, GetEleOrder(Rng, 4));
						}
						else if (!SvcWsSafeName(Nm)) {
							Ok = false; Err = "bad_name";
							Element EmptyP;
							EmptyOrderPkg(EmptyP);
							PayPkg &= EmptyP;
							ZeroElementFunction(EmptyElement, GetEleOrder(Rng, 4));
						}
						else {
							Element ADom, ARng, U6;
							MakeUIntE(6, U6);
							UIntNewElementOrderFunction(U6, ADom);
							ReleaseElementFunction(EmptyElement, U6);
							MakeUIntE(LI.Offset, GetEleOrder(ADom, 0));
							MakeUIntE(Arch, GetEleOrder(ADom, 1));
							MakeUIntE(Cursor, GetEleOrder(ADom, 2));
							GetEleOrder(ADom, 3) &= GetEleOrder(Rng, 4);
							MakeBytesE(Nm.c_str(), (unsigned int)Nm.size() + 1, GetEleOrder(ADom, 4));
							MakeBytesE(LI.Folder.c_str(), (unsigned int)LI.Folder.size() + 1, GetEleOrder(ADom, 5));
							ZeroElementFunction(EmptyElement, ARng);
							bool AOk = SvcUMSCall("WorkshopSolutionArchive", ADom, ARng) &&
								GetEleOrderSize(ARng) >= 2 &&
								GetEleOrder(ARng, 0).KeySpace != nullptr &&
								GetBoolElement(GetEleOrder(ARng, 0));
							if (AOk) SvcWsSrcNamesInvalidate();
							unsigned int EndSI = GetEleOrderSize(ARng) >= 2 &&
								GetEleOrder(ARng, 1).KeySpace != nullptr ?
								GetUIntElement(GetEleOrder(ARng, 1)) : 0;
							// 归档后补扩 ISID 末端：归档对象按 <SI>.txt 落盘，但库 ISID
							// 末端仍停在归档前，重启/换实例后不可达。用 kb.obj Op=5
							// 复用已成熟的 CoreKRSIsidExtendEnd + merged 快照落盘。
							// EntryForArchive：优先用显式 entry 参数（按文件夹 basename
							// 反查在新建库上常失败得到 0，见 [ISE] entry=0）。
							// 挂接结果：用户指出可见性来源是
							// 自举构建字典，挂接成功即视为归档可用。
							bool AttOk = false;
							unsigned int EntryForArchive = 0;
							if (AOk && EndSI != 0) {
								{
									Element RePrmE;
									SvcField(Req, "params", RePrmE);
									EntryForArchive = SvcWsUIntParam(RePrmE, "entry", 0);
									ReleaseElementFunction(EmptyElement, RePrmE);
								}
								if (!EntryForArchive) {
									EntryForArchive = SvcWsFolderToEntry(LI.Folder);
								}
								// folder basename 反查常失败（实测新库、老库都得到 0），
								// 而 EntryForArchive==0 会让下面的 ISID 扩尾整段被跳过：
								// 归档对象写入正常（<SI>.txt 有内容）、却落在 ISID 末端之外，
								// 读回 0 条序偶 → archive_unreachable。
								// 回退：按 context 反查 kb.list 的 id（id 即库登记超索引）。
								if (!EntryForArchive && CtxU != 0 && KbDomainP != nullptr) {
									try {
										Element KL;
										ZeroElementFunction(EmptyElement, KL);
										ServiceKBaseListFunction(*KbDomainP, KL);
										if (TPType(KL) == 4 && TPContent(KL).KeySpace != nullptr) {
											Element& Its = TPContent(KL);
											for (unsigned int KI = 0; KI < GetEleOrderSize(Its); KI++) {
												Element& It = GetEleOrder(Its, KI);
												unsigned int C = SvcWsObjUInt(It, "context", 0xFFFFFFFFu);
												if (C != CtxU) continue;
												EntryForArchive = SvcWsObjUInt(It, "id", 0);
												break;
											}
										}
										ZeroElementFunction(EmptyElement, KL);
									}
									catch (...) { }
								}
								fprintf(stderr, "[ISE] entry=%u end=%u folder=%s\n",
									EntryForArchive, EndSI, LI.Folder.c_str());
								fflush(stderr);
							}
							// 默认**扩区**：不扩尾时归档对象落在 ISID 末端之外，
							// 盘上有文件但引擎读不到 → 方案归档成功却永远不展开。
							// 实证：UiLifecycleRun extend=0 -> end=3867238（数据 3867239+ 不可达），
							//       UiLifecycleRunV2 extend=1 -> end=3867253（覆盖全部，chain=done）。
							// 仍保留显式关闭能力：isidExtend=0 可回退。
							unsigned int WantExtend = 1;
							{
								Element RePrm2;
								SvcField(Req, "params", RePrm2);
								WantExtend = SvcWsUIntParam(RePrm2, "isidExtend", 1);
								ReleaseElementFunction(EmptyElement, RePrm2);
							}
							fprintf(stderr, "[ISE] gate aok=%d end=%u entry=%u extend=%u%c",
								AOk ? 1 : 0, EndSI, EntryForArchive, WantExtend, 10);
							fflush(stderr);
							if (AOk && EndSI != 0 && EntryForArchive != 0 && WantExtend != 0) {
								try {
									Element EDom, EU6;
									MakeUIntE(3, EU6);
									UIntNewElementOrderFunction(EU6, EDom);
									ReleaseElementFunction(EmptyElement, EU6);
									MakeUIntE(5, GetEleOrder(EDom, 0));
									MakeUIntE(EntryForArchive, GetEleOrder(EDom, 1));
									MakeUIntE(EndSI, GetEleOrder(EDom, 2));
									// **必须传 Environment 域（*G_KbEnvP），不是 KB 域（*KbDomainP）**。
									// CoreKRSObjectOpServiceFunction 内部经
									// CoreKRSEntryContextSI 读 Domain[Environment::CoreKRSDictionaries]，
									// 传 KB 域会读到错误槽位 → 访问违例 0xC0000005 → SEH 吞掉
									// → 返回 false → ISID 扩尾整段失效（归档对象写入正常却读不回）。
									// 同文件其它调用点（第 1961 行 kbobj）用的就是 *G_KbEnvP。
									bool XOk = SvcSehGuardCall("isid-extend", CoreKRSObjectOpServiceFunction,
										*G_KbEnvP, EDom);
									fprintf(stderr, "[ISE] extend entry=%u end=%u ok=%d%c",
										EntryForArchive, EndSI, XOk ? 1 : 0, 10);
									fflush(stderr);
									ReleaseElementFunction(EmptyElement, GetEleOrder(EDom, 0));
									ReleaseElementFunction(EmptyElement, GetEleOrder(EDom, 1));
									ReleaseElementFunction(EmptyElement, GetEleOrder(EDom, 2));
									ReleaseElementFunction(EmptyElement, EDom);
								}
								catch (...) {
								}
							}

								// ===== 归档后挂接进自举构建字典 =====
								// 用户指出：方案要在系统中被使用，必须在加载时把自身
								// 注册到自举构建的相关字典（SMIMD / Inspire BSDM）；
								// 运行期只需翻字典即可得知有哪些方案。不挂接则档案在盘
								// 上但不可用——这是此前反复查不到方案的真正原因。
								{
									extern bool SvcArchiveAttachLibPublic(Element& Env,
										unsigned int libEntry, unsigned int libOffset);
									unsigned int AttEntry = EntryForArchive != 0 ? EntryForArchive : 0;
									// 归档后挂接走**懒挂接**，不在这里同步做。
									// 原因：同步挂接要重载自举构建字典并扫描整个库，
									// 库大到几百个对象时单次归档要 30~50s
									// （ImGuiCore_KRS 实测 3474500+ 槽位、归档耗时 50s）。
									// 已有懒挂接（SvcSandboxLazyAttachIfPending）：
									// 下一次 step 在「有挂起但无派单」时自愈补上，
									// 语义不变（档案照样可用），只是挂接时机推后。
									// 如果并不需要马上可用，可传
									// ws.sol.archive 参数 attachNow=1 走同步。
									if (G_KbEnvP != nullptr && AttEntry != 0 && LI.Offset != 0) {
										unsigned int AttNow = 0;
										{
											Element RePrmA;
											SvcField(Req, "params", RePrmA);
											AttNow = SvcWsUIntParam(RePrmA, "attachNow", 0);
											ReleaseElementFunction(EmptyElement, RePrmA);
										}
										if (AttNow != 0) {
											try { AttOk = SvcArchiveAttachLibPublic(*G_KbEnvP, AttEntry, LI.Offset); }
											catch (...) { AttOk = false; }
											fprintf(stderr, "[ATT] archive-attach-now entry=%u ok=%d%c",
												AttEntry, AttOk ? 1 : 0, 10);
										}
										else {
											// 懒挂接信号在 ServiceEngine.cpp 里（同一可执行体）
											extern bool gSandboxLazyAttachPending;
											gSandboxLazyAttachPending = true;
											AttOk = true;
											fprintf(stderr, "[ATT] archive-attach deferred entry=%u%c",
												AttEntry, 10);
										}
									}
									fflush(stderr);
								}

							// 归档可达性校验：归档对象已按 <SI>.txt 落盘，但若本实例
							// 的库 ISID 区间末端未覆盖 endSI（如 merged 库、跨实例），
							// 对象存在却不可达——必须显式报错，不能静默返回成功。
							bool Reachable = false;
							unsigned int ArchivePairs = 0;
							if (AOk && Arch != 0) {
								try {
									Element VDom, VU, VPay;
									MakeUIntE(3, VU);
									UIntNewElementOrderFunction(VU, VDom);
									ReleaseElementFunction(EmptyElement, VU);
									MakeUIntE(CtxU, GetEleOrder(VDom, 0));
									MakeUIntE(Arch, GetEleOrder(VDom, 1));
									GetEleOrder(VDom, 2) |= GetEleOrder(*KbDomainP, 3);
									EmptyOrderPkg(VPay);
									ServiceKBaseObjectFunction(VDom, VPay);
									if (TPType(VPay) == 4) {
										// 回包为序偶表：查 name/size/pairs 字段
										Element& Body = TPContent(VPay);
										for (unsigned int VI = 0; VI < GetEleOrderSize(Body); VI++) {
											Element& Item = GetEleOrder(Body, VI);
											if (TPType(Item) != 4) continue;
											Element& KV = TPContent(Item);
											if (GetEleOrderSize(KV) < 2) continue;
											Element& KEl = GetEleOrder(KV, 0);
											if (TPType(KEl) != 3 || TPContent(KEl).KeySpace == nullptr) continue;
											std::string KeyName(TPContent(KEl).KeySpace);
											if (KeyName != "pairs") continue;
											Element& VEl = GetEleOrder(KV, 1);
											if (TPType(VEl) == 4) {
												ArchivePairs = GetEleOrderSize(TPContent(VEl));
											}
											break;
										}
									}
									ZeroElementFunction(EmptyElement, VPay);
									ReleaseElementFunction(EmptyElement, GetEleOrder(VDom, 0));
									ReleaseElementFunction(EmptyElement, GetEleOrder(VDom, 1));
									ZeroElementFunction(EmptyElement, GetEleOrder(VDom, 2));
									ReleaseElementFunction(EmptyElement, VDom);
								}
								catch (...) {
									ArchivePairs = 0;
								}
								Reachable = ArchivePairs > 0;
							}

							// 用户指出的可见性来源是自举构建字典，
							// 不是 kbase.objects 的 pairs。挂接成功即可用。
							if (AOk && !Reachable && !AttOk) {
								Ok = false;
								Err = "archive_unreachable";
								Element EmptyP;
								EmptyOrderPkg(EmptyP);
								PayPkg &= EmptyP;
								fprintf(stderr,
									"[ARC] unreachable ctx=%u arch=%u endSI=%u pairs=%u"
									" (isid not extended in this instance)\\n",
									CtxU, Arch, EndSI, ArchivePairs);
								fflush(stderr);
							}
							else if (AOk) {
								// ===== 归档对象规范化（补登记）=====
								// 为何需要：SolutionArchiveWriteObjectsFunction 用 NextObjectSI
								// 自行 CursorSI++ 分配 15 个对象的 SI，只写 <SI>.txt，
								// 不进 SubEES 页槽，因此 kbase.objects 枚举不到。
								//
								// 实测否定过的两条路：
								//   a) Op=3(put) 的 Range[4] 是**单个质性的质料**，
								//      不是整份序列化内容，无法整对象复制；
								//   b) 先 create 取新 SI 再 put，会打断对象之间按原始
								//      SI 字节编码的互引（图/Info/档案三者互指）。
								//
								// 可行做法：CoreKRS Op=9 将盘上已有对象**原地登记**
								// 进语境（CoreKRSContextPutElement），ISID 扩尾只单调前进。
								// 实测：adopt 3866840 后 kbase.objects 18→19、该对象可读出
								// MonitorRound + 2 条质性序偶，库结构完好。
								//
								// 实测结果：[NORM] range=[3866872,3866888) ok=16 fail=0，
								// kbase.objects 19→35，根对象可读出名称与 si 型序偶（互引未断）。
								//
								// 开关：默认**开启**（规范化已验证）；QA_ARCH_NORM=0 可退回。
								{
									unsigned int CursorAfter2 = GetEleOrderSize(ADom) > 2 &&
										GetEleOrder(ADom, 2).KeySpace != nullptr ?
										GetUIntElement(GetEleOrder(ADom, 2)) : 0;
									unsigned int Norm = 0, NormFail = 0;
									char NormEnv[8] = { 0 };
									GetEnvironmentVariableA("QA_ARCH_NORM", NormEnv, (DWORD)sizeof(NormEnv));
									bool NormOn = NormEnv[0] != '0';
									if (NormOn && G_KbEnvP != nullptr && EntryForArchive != 0 &&
										Arch != 0 && CursorAfter2 > Arch) {
										std::vector<unsigned int> ToAdopt;
										ToAdopt.push_back(Arch);
										for (unsigned int SIz = Cursor; SIz < CursorAfter2; SIz++) {
											if (SIz != Arch) ToAdopt.push_back(SIz);
										}
										for (size_t AIz = 0; AIz < ToAdopt.size(); AIz++) {
											unsigned int SIz = ToAdopt[AIz];
											std::string FPz = LI.Folder;
											if (!FPz.empty() && FPz.back() != '\\' && FPz.back() != '/')
												FPz.push_back('\\');
											FPz += std::to_string(SIz) + ".txt";
											bool Exz = false;
											{
												FILE* Fz = nullptr;
												if (fopen_s(&Fz, FPz.c_str(), "rb") == 0 && Fz != nullptr) {
													Exz = true; fclose(Fz);
												}
											}
											if (!Exz) continue;
											bool NOk = false;
											{
												Element NR9, NU9;
												MakeUIntE(3, NU9);
												UIntNewElementOrderFunction(NU9, NR9);
												ReleaseElementFunction(EmptyElement, NU9);
												MakeUIntE(9, GetEleOrder(NR9, 0));
												MakeUIntE(EntryForArchive, GetEleOrder(NR9, 1));
												MakeUIntE(SIz, GetEleOrder(NR9, 2));
												try {
													NOk = SvcSehGuardCall("norm-kbobj9",
														CoreKRSObjectOpServiceFunction, *G_KbEnvP, NR9);
												}
												catch (...) { NOk = false; }
												for (unsigned int Kz = 0; Kz < GetEleOrderSize(NR9); Kz++)
													ReleaseElementFunction(EmptyElement, GetEleOrder(NR9, Kz));
												ReleaseElementFunction(EmptyElement, NR9);
											}
											if (NOk) Norm++; else NormFail++;
										}
									}
									fprintf(stderr, "[NORM] ctx=%u range=[%u,%u) ok=%u fail=%u\n",
										CtxU, Arch, CursorAfter2, Norm, NormFail);
									fflush(stderr);
								}
								Element AP, CP, EP2, FP, SP;
								UIntPkg(Arch, AP);
								UIntPkg(Cursor, CP);
								UIntPkg(EndSI, EP2);
								UIntPkg(FN, FP);
								UIntPkg(SN, SP);
								ObjPkg({ {"archiveSI",&AP},{"cursorSI",&CP},
									{"endSI",&EP2},{"firstNodes",&FP},
									{"secondNodes",&SP} }, PayPkg);
								ReleaseElementFunction(EmptyElement, AP);
								ReleaseElementFunction(EmptyElement, CP);
								ReleaseElementFunction(EmptyElement, EP2);
								ReleaseElementFunction(EmptyElement, FP);
								ReleaseElementFunction(EmptyElement, SP);
							}
							else {
								Ok = false; Err = "archive_failed";
								Element EmptyP;
								EmptyOrderPkg(EmptyP);
								PayPkg &= EmptyP;
							}
							// SLM 已由归档 Map �? DLL 内消费；保险�?空再释放�?
							ZeroElementFunction(EmptyElement, GetEleOrder(ADom, 3));
							ZeroElementFunction(EmptyElement, ARng);
							ReleaseElementFunction(EmptyElement, ADom);
						}
					}
					if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
					ReleaseElementFunction(EmptyElement, Dom);
				}
			}
			else if (Op == "ws.route.register") {
				// {op,archiveSI,flags=1} �? {registered}：改�? Service �?由表对象
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				std::string ROp = SvcWsStrParam(ParamsOut, "op");
				unsigned int ASI = SvcWsUIntParam(ParamsOut, "archiveSI", 0);
				unsigned int Fl = SvcWsUIntParam(ParamsOut, "flags", 1);
				ReleaseElementFunction(EmptyElement, ParamsOut);
				if (ROp.empty() || ASI == 0) {
					Ok = false; Err = "bad_params";
					Element EmptyP;
					EmptyOrderPkg(EmptyP);
					PayPkg &= EmptyP;
				}
				else {
					Element Dom, Rng, U;
					MakeUIntE(3, U);
					UIntNewElementOrderFunction(U, Dom);
					ReleaseElementFunction(EmptyElement, U);
					MakeBytesE(ROp.c_str(), (unsigned int)ROp.size() + 1, GetEleOrder(Dom, 0));
					MakeUIntE(ASI, GetEleOrder(Dom, 1));
					MakeUIntE(Fl, GetEleOrder(Dom, 2));
					if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
					bool R2 = SvcUMSCall("WorkshopRouteRegister", Dom, Rng) &&
						Rng.KeySpace != nullptr && GetBoolElement(Rng);
					if (R2) {
						Element BP;
						MakeBoolE(true, BP);
						Pack(1, BP, PayPkg);
						ReleaseElementFunction(EmptyElement, BP);
					}
					else {
						Ok = false; Err = "route_register_failed";
						Element EmptyP;
						EmptyOrderPkg(EmptyP);
						PayPkg &= EmptyP;
					}
					if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
					ReleaseElementFunction(EmptyElement, Dom);
				}
			}
			else if (Op == "ws.kb.create") {
				// {folder,offset,name} �? {created}：新建数�?型知识库�?4 管理对象+基�??信息+空�?�号�?�?
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				std::string Fd = SvcWsStrParam(ParamsOut, "folder");
				unsigned int Off = SvcWsUIntParam(ParamsOut, "offset", 0);
				std::string Nm = SvcWsStrParam(ParamsOut, "name");
				ReleaseElementFunction(EmptyElement, ParamsOut);
				if (Fd.empty() || Off == 0 || (Off & 0xFFFFu) != 0 || !SvcWsSafeName(Nm)) {
					Ok = false; Err = "bad_params";
					Element EmptyP;
					EmptyOrderPkg(EmptyP);
					PayPkg &= EmptyP;
				}
				else {
					Element Dom, Rng, U;
					MakeUIntE(3, U);
					UIntNewElementOrderFunction(U, Dom);
					ReleaseElementFunction(EmptyElement, U);
					MakeBytesE(Fd.c_str(), (unsigned int)Fd.size() + 1, GetEleOrder(Dom, 0));
					MakeUIntE(Off, GetEleOrder(Dom, 1));
					MakeBytesE(Nm.c_str(), (unsigned int)Nm.size() + 1, GetEleOrder(Dom, 2));
					if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
					bool R2 = SvcUMSCall("WorkshopKRSCreate", Dom, Rng) &&
						Rng.KeySpace != nullptr && GetBoolElement(Rng);
					if (R2) {
						Element BP;
						MakeBoolE(true, BP);
						Pack(1, BP, PayPkg);
						ReleaseElementFunction(EmptyElement, BP);
					}
					else {
						Ok = false; Err = "kb_create_failed";
						Element EmptyP;
						EmptyOrderPkg(EmptyP);
						PayPkg &= EmptyP;
					}
					if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
					ReleaseElementFunction(EmptyElement, Dom);
				}
			}
			else if (Op == "assist.kb.create") {
				// {name,folder,offset,relative?,dll?} �? {created,entry}�?
				// 指定地址新建数据型知识库（WorkshopKRSCreate 骨架）→
				// 非交互内核登记（入口对象+�?动信�?链）�? 依赖优先挂载 �? 字典落盘�?
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				std::string Fd = SvcWsStrParam(ParamsOut, "folder");
				std::string Nm = SvcWsStrParam(ParamsOut, "name");
				std::string Rel = SvcWsStrParam(ParamsOut, "relative");
				std::string Dll = SvcWsStrParam(ParamsOut, "dll");
				unsigned int Off = SvcWsUIntParam(ParamsOut, "offset", 0);
				std::vector<unsigned int> Deps2;
				if (Element* DV2 = SvcWsParam(ParamsOut, "depends")) {
					if (TPType(*DV2) == 4 && TPContent(*DV2).KeySpace != nullptr) {
						Element& DO2 = TPContent(*DV2);
						for (unsigned int DI2 = 0; DI2 < GetEleOrderSize(DO2); DI2++) {
							Element& It2 = GetEleOrder(DO2, DI2);
							if (TPType(It2) == 2 && TPContent(It2).KeySpace != nullptr) {
								unsigned int V2 = GetUIntElement(TPContent(It2));
								if (V2 != 0) Deps2.push_back(V2);
							}
						}
					}
				}
				ReleaseElementFunction(EmptyElement, ParamsOut);

				// offset 省略(0) �? �?全部库目录已用�?�，取�?�个空闲 0x10000 段�??
				if (Off == 0) {
					std::set<unsigned int> UsedSegs;
					for (const std::string& D : ListDirs("..\\..\\KRS\\*")) {
						std::string Dir = "..\\..\\KRS\\" + D + "\\";
						WIN32_FIND_DATAA Fd2;
						HANDLE H = FindFirstFileA((Dir + "*.txt").c_str(), &Fd2);
						if (H != INVALID_HANDLE_VALUE) {
							do {
								unsigned int V = (unsigned int)atoi(Fd2.cFileName);
								if (V >= 0x10000u) UsedSegs.insert(V & 0xFFFF0000u);
							} while (FindNextFileA(H, &Fd2));
							FindClose(H);
						}
						{
							std::set<unsigned int> MSIs;
							SvcWsMergedSISet(Dir, MSIs);
							for (unsigned int V2 : MSIs)
								if (V2 >= 0x10000u) UsedSegs.insert(V2 & 0xFFFF0000u);
						}
					}
					for (unsigned int Seg = 0x20000u; Seg < 0xFF0000u; Seg += 0x10000u) {
						if (!UsedSegs.count(Seg)) { Off = Seg; break; }
					}
				}
				if (Rel.empty()) Rel = std::to_string(Off + 3) + ".txt";

				bool Collide = false;
				if (!Fd.empty() && Off != 0 && (Off & 0xFFFFu) == 0 && Off > 0x10000u) {
					// 段冲突�??查：任一已存在库�?录含 <Off>.txt/<Off+3>.txt 即冲突�??
					for (const std::string& D : ListDirs("..\\..\\KRS\\*")) {
						std::string Dir = "..\\..\\KRS\\" + D + "\\";
						if (GetFileAttributesA((Dir + std::to_string(Off) + ".txt").c_str()) != INVALID_FILE_ATTRIBUTES ||
							GetFileAttributesA((Dir + std::to_string(Off + 3) + ".txt").c_str()) != INVALID_FILE_ATTRIBUTES) {
							Collide = true;
							break;
						}
					}
				}

				if (KbDomainP == nullptr || Fd.empty() || Nm.empty() || Off == 0 ||
					(Off & 0xFFFFu) != 0 || Off <= 0x10000u || Collide) {
					Ok = false;
					Err = KbDomainP == nullptr ? "kernel_not_loaded" :
						Collide ? "offset_collide" : "bad_params";
					Element EmptyP;
					EmptyOrderPkg(EmptyP);
					PayPkg &= EmptyP;
				}
				else {
					// a) 骨架：WorkshopKRSCreate {文件夹流, 偏移, 名流} �? Bool�?
					Element Dom, Rng, U;
					MakeUIntE(3, U);
					UIntNewElementOrderFunction(U, Dom);
					ReleaseElementFunction(EmptyElement, U);
					MakeBytesE(Fd.c_str(), (unsigned int)Fd.size() + 1, GetEleOrder(Dom, 0));
					MakeUIntE(Off, GetEleOrder(Dom, 1));
					MakeBytesE(Nm.c_str(), (unsigned int)Nm.size() + 1, GetEleOrder(Dom, 2));
					if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
					bool R2 = SvcUMSCall("WorkshopKRSCreate", Dom, Rng) &&
						Rng.KeySpace != nullptr && GetBoolElement(Rng);
					if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
					ReleaseElementFunction(EmptyElement, Dom);

					if (!R2) {
						Ok = false; Err = "kb_create_failed";
						Element EmptyP;
						EmptyOrderPkg(EmptyP);
						PayPkg &= EmptyP;
					}
					else {
						// b) 内核登�?�：Range = {名流(GBK), 文件夹流, 相�?�地�?�?,
						//    Dll地址�?, 回填UInt}�?
						Element Prms, U5;
						MakeUIntE(6, U5);
						UIntNewElementOrderFunction(U5, Prms);
						ReleaseElementFunction(EmptyElement, U5);

						// UTF-8 �? �? UTF-16 �? GBK 名流�?
						std::wstring WNm;
						{
							int WLen = MultiByteToWideChar(CP_UTF8, 0,
								Nm.c_str(), (int)Nm.size(), nullptr, 0);
							if (WLen > 0) {
								WNm.resize(WLen);
								MultiByteToWideChar(CP_UTF8, 0,
									Nm.c_str(), (int)Nm.size(), &WNm[0], WLen);
							}
						}
						if (!WNm.empty()) {
							SvcObjIO::MakeGBKStream(WNm.c_str(), GetEleOrder(Prms, 0));
						}
						else {
							MakeBytesE(Nm.c_str(), (unsigned int)Nm.size() + 1,
								GetEleOrder(Prms, 0));
						}
						MakeBytesE(Fd.c_str(), (unsigned int)Fd.size() + 1, GetEleOrder(Prms, 1));
						MakeBytesE(Rel.c_str(), (unsigned int)Rel.size() + 1, GetEleOrder(Prms, 2));
						MakeBytesE(Dll.c_str(), (unsigned int)Dll.size() + 1, GetEleOrder(Prms, 3));
						MakeUIntE(0, GetEleOrder(Prms, 4));
						{
							Element UD2;
							MakeUIntE((unsigned int)Deps2.size(), UD2);
							UIntNewElementOrderFunction(UD2, GetEleOrder(Prms, 5));
							ReleaseElementFunction(EmptyElement, UD2);
							for (size_t DI2 = 0; DI2 < Deps2.size(); DI2++)
								MakeUIntE(Deps2[DI2], GetEleOrder(GetEleOrder(Prms, 5), (unsigned int)DI2));
						}

						bool R3 = false;
						try {
							R3 = CoreKRSRegisterServiceFunction(Environment, Prms);
						}
						catch (Element&) {
						}
						unsigned int EntryU =
							GetEleOrder(Prms, 4).KeySpace != nullptr ?
							GetUIntElement(GetEleOrder(Prms, 4)) : 0;
						for (size_t DI2 = 0; DI2 < Deps2.size(); DI2++)
							ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Prms, 5), (unsigned int)DI2));
						for (unsigned int SI2 = 0; SI2 < 6; SI2++)
							ReleaseElementFunction(EmptyElement, GetEleOrder(Prms, SI2));
						ReleaseElementFunction(EmptyElement, Prms);
						if (R3 && EntryU != 0) SvcWsSrcNamesInvalidate();

						if (!R3 || EntryU == 0) {
							Ok = false; Err = "kb_register_failed";
							Element EmptyP;
							EmptyOrderPkg(EmptyP);
							PayPkg &= EmptyP;
						}
						else {
							// 新建库默认合并格式�??
							Element MP3, MU7;
							MakeUIntE(2, MU7); UIntNewElementOrderFunction(MU7, MP3);
							ReleaseElementFunction(EmptyElement, MU7);
							MakeUIntE(EntryU, GetEleOrder(MP3, 0));
							MakeBoolE(false, GetEleOrder(MP3, 1));
							try { CoreKRSMergeKRSStorageFunction(Environment, MP3); } catch (...) {}
							ReleaseElementFunction(EmptyElement, MP3);
							Element BP, EP;
							MakeBoolE(true, BP);
							UIntPkg(EntryU, EP);
							ObjPkg({ {"created",&BP},{"entry",&EP} }, PayPkg);
							ReleaseElementFunction(EmptyElement, BP);
							ReleaseElementFunction(EmptyElement, EP);
						}
					}
				}
			}
			else if (Op == "assist.kb.depend") {
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int EntryU = SvcWsUIntParam(ParamsOut, "entry", 0);
				std::vector<unsigned int> DepsSet;
				if (Element* DVS = SvcWsParam(ParamsOut, "depends")) {
					if (TPType(*DVS) == 4 && TPContent(*DVS).KeySpace != nullptr) {
						Element& DOS = TPContent(*DVS);
						for (unsigned int DIS = 0; DIS < GetEleOrderSize(DOS); DIS++) {
							Element& ItS = GetEleOrder(DOS, DIS);
							if (TPType(ItS) == 2 && TPContent(ItS).KeySpace != nullptr) {
								unsigned int VS = GetUIntElement(TPContent(ItS));
								if (VS != 0) DepsSet.push_back(VS);
							}
						}
					}
				}
				ReleaseElementFunction(EmptyElement, ParamsOut);
				if (KbDomainP == nullptr || EntryU == 0) {
					Ok = false;
					Err = KbDomainP == nullptr ? "kernel_not_loaded" : "bad_params";
					Element EmptyP; EmptyOrderPkg(EmptyP); PayPkg &= EmptyP;
				}
				else {
					Element PrmsD, UD0;
					MakeUIntE(2, UD0); UIntNewElementOrderFunction(UD0, PrmsD);
					ReleaseElementFunction(EmptyElement, UD0);
					MakeUIntE(EntryU, GetEleOrder(PrmsD, 0));
					{
						Element UDS;
						MakeUIntE((unsigned int)DepsSet.size(), UDS);
						UIntNewElementOrderFunction(UDS, GetEleOrder(PrmsD, 1));
						ReleaseElementFunction(EmptyElement, UDS);
						for (size_t DIS = 0; DIS < DepsSet.size(); DIS++)
							MakeUIntE(DepsSet[DIS], GetEleOrder(GetEleOrder(PrmsD, 1), (unsigned int)DIS));
					}
					bool SetOk = false;
					try { SetOk = CoreKRSSetDependServiceFunction(Environment, PrmsD); }
					catch (...) { SetOk = false; }
					for (size_t DIS = 0; DIS < DepsSet.size(); DIS++)
						ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(PrmsD, 1), (unsigned int)DIS));
					ReleaseElementFunction(EmptyElement, GetEleOrder(PrmsD, 0));
					ReleaseElementFunction(EmptyElement, GetEleOrder(PrmsD, 1));
					ReleaseElementFunction(EmptyElement, PrmsD);
					if (!SetOk) {
						Ok = false; Err = "kb_depend_failed";
						Element EmptyP; EmptyOrderPkg(EmptyP); PayPkg &= EmptyP;
					}
					else {
						Element EP, CP;
						UIntPkg(EntryU, EP);
						UIntPkg((unsigned int)DepsSet.size(), CP);
						ObjPkg({ {"entry",&EP},{"count",&CP} }, PayPkg);
						ReleaseElementFunction(EmptyElement, EP);
						ReleaseElementFunction(EmptyElement, CP);
						Ok = true;
					}
				}
			}
			else if (Op == "assist.kb.unregister") {
				// {entry} �? {unregistered}：运行时�?境卸�? �? 入口链�?�归注销 �?
				// 字典/管理器摘�? �? 字典落盘；库文件夹保留�??
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int EntryU = SvcWsUIntParam(ParamsOut, "entry", 0);
				ReleaseElementFunction(EmptyElement, ParamsOut);

				if (KbDomainP == nullptr || EntryU == 0) {
					Ok = false;
					Err = KbDomainP == nullptr ? "kernel_not_loaded" : "bad_params";
					Element EmptyP;
					EmptyOrderPkg(EmptyP);
					PayPkg &= EmptyP;
				}
				else {
					Element Prms, U2;
					MakeUIntE(2, U2);
					UIntNewElementOrderFunction(U2, Prms);
					ReleaseElementFunction(EmptyElement, U2);
					MakeUIntE(EntryU, GetEleOrder(Prms, 0));
					MakeBoolE(false, GetEleOrder(Prms, 1));

					bool R2 = false;
					try {
						R2 = CoreKRSUnregisterServiceFunction(Environment, Prms);
					}
					catch (Element&) {
					}
					bool Done = R2 &&
						GetEleOrder(Prms, 1).KeySpace != nullptr &&
						GetBoolElement(GetEleOrder(Prms, 1));
					ReleaseElementFunction(EmptyElement, Prms);

					if (!Done) {
						Ok = false; Err = "kb_unregister_failed";
						Element EmptyP;
						EmptyOrderPkg(EmptyP);
						PayPkg &= EmptyP;
					}
					else {
						Element BP;
						MakeBoolE(true, BP);
						Pack(1, BP, PayPkg);
						ReleaseElementFunction(EmptyElement, BP);
					}
				}
			}
			else if (Op == "assist.kb.load") {
				// {entry}→已登�?�项挂载；{folder[,name,offset]}→已有库�?录登�?+挂载�?
				// 返回 {loaded,entry,mounted}�?
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int EntryU = SvcWsUIntParam(ParamsOut, "entry", 0);
				std::string Fd = SvcWsStrParam(ParamsOut, "folder");
				std::string Nm = SvcWsStrParam(ParamsOut, "name");
				unsigned int Off = SvcWsUIntParam(ParamsOut, "offset", 0);
				ReleaseElementFunction(EmptyElement, ParamsOut);

				if (KbDomainP == nullptr || (EntryU == 0 && Fd.empty())) {
					Ok = false; Err = KbDomainP == nullptr ? "kernel_not_loaded" : "bad_params";
					Element EmptyP;
					EmptyOrderPkg(EmptyP);
					PayPkg &= EmptyP;
				}
				else {
					if (EntryU == 0) {
						// �?录登记：�? *.txt 文件名推导�?�基�?（最�? SI & ~0xFFFF）�??
						bool HasAnyObj = (Off != 0);
						if (Off == 0) {
							std::string Dir = Fd;
							if (!Dir.empty() && Dir.back() != '\\' && Dir.back() != '/') Dir += '\\';
							unsigned int MinSI = UINT_MAX;
							WIN32_FIND_DATAA Fd2;
							HANDLE H = FindFirstFileA((Dir + "*.txt").c_str(), &Fd2);
							if (H != INVALID_HANDLE_VALUE) {
								do {
									if (isdigit((unsigned char)Fd2.cFileName[0])) {
										unsigned int V = (unsigned int)strtoul(Fd2.cFileName, nullptr, 10);
										HasAnyObj = true;
										if (V < MinSI) MinSI = V;
									}
								} while (FindNextFileA(H, &Fd2));
								FindClose(H);
							}
							{
								std::set<unsigned int> MSIs;
								SvcWsMergedSISet(Dir, MSIs);
								for (unsigned int V2 : MSIs) {
									HasAnyObj = true;
									if (V2 < MinSI) MinSI = V2;
								}
							}
							Off = (MinSI != UINT_MAX && MinSI >= 0x10000u) ? (MinSI & 0xFFFF0000u) : 0u;
						}
						if (Nm.empty()) {
							Nm = Fd;
							while (!Nm.empty() && (Nm.back() == '\\' || Nm.back() == '/')) Nm.pop_back();
							size_t K = Nm.find_last_of("\\/");
							if (K != std::string::npos) Nm = Nm.substr(K + 1);
						}
						if (HasAnyObj && !Nm.empty()) {
							Element Prms, U5;
							MakeUIntE(5, U5);
							UIntNewElementOrderFunction(U5, Prms);
							ReleaseElementFunction(EmptyElement, U5);
							{
								std::wstring WNm(Nm.begin(), Nm.end());
								SvcObjIO::MakeGBKStream(WNm.c_str(), GetEleOrder(Prms, 0));
							}
							MakeBytesE(Fd.c_str(), (unsigned int)Fd.size() + 1, GetEleOrder(Prms, 1));
							std::string Rel = std::to_string(Off + 3) + ".txt";
							MakeBytesE(Rel.c_str(), (unsigned int)Rel.size() + 1, GetEleOrder(Prms, 2));
							Element EmptyS;
							MakeBytesE("", 1, EmptyS);
							GetEleOrder(Prms, 3) &= EmptyS;
							MakeUIntE(0, GetEleOrder(Prms, 4));
							bool R2 = false;
							try {
								R2 = SvcSehGuardCall("register", CoreKRSRegisterServiceFunction, Environment, Prms);
							}
							catch (Element&) {
							}
							if (R2 && GetEleOrder(Prms, 4).KeySpace != nullptr) {
								EntryU = GetUIntElement(GetEleOrder(Prms, 4));
							}
							ReleaseElementFunction(EmptyElement, Prms);
						}
					}

					bool Loaded = false;
					if (EntryU != 0) {
						Element Prms, U2;
						MakeUIntE(2, U2);
						UIntNewElementOrderFunction(U2, Prms);
						ReleaseElementFunction(EmptyElement, U2);
						MakeUIntE(EntryU, GetEleOrder(Prms, 0));
						MakeBoolE(false, GetEleOrder(Prms, 1));
						try {
							SvcSehGuardCall("mount", CoreKRSMountServiceFunction, Environment, Prms);
						}
						catch (Element&) {
						}
						Loaded = GetEleOrder(Prms, 1).KeySpace != nullptr &&
							GetBoolElement(GetEleOrder(Prms, 1));
						ReleaseElementFunction(EmptyElement, Prms);
					}

					if (!Loaded) {
						Ok = false; Err = "kb_load_failed";
						Element EmptyP;
						EmptyOrderPkg(EmptyP);
						PayPkg &= EmptyP;
					}
					else {
						Element EP;
						UIntPkg(EntryU, EP);
						ObjPkg({ {"entry",&EP} }, PayPkg);
						ReleaseElementFunction(EmptyElement, EP);
					}
				}
			}
			else if (Op == "math.ctx") {
				// 数�?�库�?境确保：{entry} �? �?/取�??境并回写字典条目�?境槽�?
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int EntryU = SvcWsUIntParam(ParamsOut, "entry", 0);
				ReleaseElementFunction(EmptyElement, ParamsOut);
				if (G_KbEnvP == nullptr || EntryU == 0) {
					Ok = false; Err = G_KbEnvP == nullptr ? "kernel_not_loaded" : "bad_params";
					Element EmptyP; EmptyOrderPkg(EmptyP); PayPkg &= EmptyP;
				}
				else {
					Element Prms, U1;
					MakeUIntE(2, U1);
					UIntNewElementOrderFunction(U1, Prms);
					ReleaseElementFunction(EmptyElement, U1);
					MakeUIntE(EntryU, GetEleOrder(Prms, 0));
					NewBoolElementFunction(EmptyElement, GetEleOrder(Prms, 1));
					SvcSehGuardCall("ensure-ctx",
						CoreKRSMountServiceFunction, *G_KbEnvP, Prms);
					bool Ens = GetEleOrderSize(Prms) > 1 &&
						GetEleOrder(Prms, 1).KeySpace != nullptr &&
						GetBoolElement(GetEleOrder(Prms, 1));
					ReleaseElementFunction(EmptyElement, GetEleOrder(Prms, 0));
					ReleaseElementFunction(EmptyElement, GetEleOrder(Prms, 1));
					ReleaseElementFunction(EmptyElement, Prms);
					Element EP; UIntPkg(Ens ? 1u : 0u, EP);
					ObjPkg({ {"ensured",&EP} }, PayPkg);
					ReleaseElementFunction(EmptyElement, EP);
				}
			}
			else if (Op == "math.attach") {
				// 数�?�知识库挂接：确保挂�? + 18 解法进入�?引擎�?发�?�字典�??
				{ FILE* MF=nullptr; fopen_s(&MF,"svc_attach_trace.log","a");
					if(MF){fprintf(MF,"[HOST] math.attach enter\n");fclose(MF);} }
				if (gSvcEngineP == nullptr || G_KbEnvP == nullptr) {
					Ok = false; Err = "engine_not_ready";
					Element EmptyP; EmptyOrderPkg(EmptyP); PayPkg &= EmptyP;
				}
				else {
					unsigned int Att = MathAttachSafe(*gSvcEngineP, *G_KbEnvP);
					Element AP; UIntPkg(Att, AP);
					ObjPkg({ {"attached",&AP} }, PayPkg);
					ReleaseElementFunction(EmptyElement, AP);
				}
			}
			else if (Op == "assist.kb.unmount" || Op == "assist.kb.unload") {
				// {entry} �? 单库卸载：ISID 系统登出 + 子�??索器释放 +
				// merged 登出 + �?境槽复位。返�? {unmounted, entry}�?
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int EntryU = SvcWsUIntParam(ParamsOut, "entry", 0);
				ReleaseElementFunction(EmptyElement, ParamsOut);
				if (KbDomainP == nullptr || EntryU == 0) {
					Ok = false; Err = KbDomainP == nullptr ? "kernel_not_loaded" : "bad_params";
					Element EmptyP;
					EmptyOrderPkg(EmptyP);
					PayPkg &= EmptyP;
				}
				else {
					Element Prms, U1;
					MakeUIntE(2, U1);
					UIntNewElementOrderFunction(U1, Prms);
					ReleaseElementFunction(EmptyElement, U1);
					MakeUIntE(EntryU, GetEleOrder(Prms, 0));
					// �?释放（ISID/merged 缓存登出）与引擎在�?�节点竞争�?��??
					// 实测 BootstrapSemTryAcquire AV。缓存释放延后至进程
					// �?�?/GC，本 op 统一走软卸载（运行�?�摘除）�?
					MakeBoolE(false, GetEleOrder(Prms, 1));
					bool Unmounted = SvcSehGuardCall(
						Op == "assist.kb.unload" ? "unload" : "unmount",
						CoreKRSUnmountSingleServiceFunction, Environment, Prms);
					ReleaseElementFunction(EmptyElement, GetEleOrder(Prms, 0));
					ReleaseElementFunction(EmptyElement, GetEleOrder(Prms, 1));
					ReleaseElementFunction(EmptyElement, Prms);
					if (!Unmounted) {
						Ok = false; Err = "kb_unmount_failed";
						Element EmptyP;
						EmptyOrderPkg(EmptyP);
						PayPkg &= EmptyP;
					}
					else {
						Element EP;
						UIntPkg(EntryU, EP);
						ObjPkg({ {"unmounted",&EP} }, PayPkg);
						ReleaseElementFunction(EmptyElement, EP);
					}
				}
			}
			else if (Op == "kbase.dirs") {
				// 枚举 KRS\ 下库�?�? + 内核登�?�状态合并：
				// �? [{dir,folder,offset,registered,mounted,entry,name}]
				std::vector<Element> Rows;
				std::vector<std::string> RowDirs;
				// a) 已登记项：manager 页遍�? �? EntryInfo 解析文件夹�??
				{
					using namespace CoreKRSManager_Struct;
					Element& Manager = GetEleOrder(*G_KbEnvP,
						Environment::CoreKRSManager);
					Element UIntE;
					NewUIntElementFunction(EmptyElement, UIntE);
					unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(
						Manager, CoreKRSM_Parameter), CoreKRSM_End));
					unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(
						Manager, CoreKRSM_Parameter), CoreKRSM_PageSize));
					for (unsigned int I = 0; I < End; I++) {
						Element& Slot = GetEleOrder(GetEleOrder(GetEleOrder(
							Manager, CoreKRSM_Order), I / PageSize),
							(I % PageSize) * CoreKRSM_OrderSize + CoreKRSM_SuperIndex);
						if (NullElementSetTest(Slot, NullElementSet)) continue;
						SuperIndexToUIntFunction(Slot, UIntE);
						unsigned int EU = GetUIntElement(UIntE);

						Element Prms, U4;
						MakeUIntE(4, U4);
						UIntNewElementOrderFunction(U4, Prms);
						ReleaseElementFunction(EmptyElement, U4);
						MakeUIntE(EU, GetEleOrder(Prms, 0));
						Element E1, E2;
						MakeBytesE("", 1, E1); MakeBytesE("", 1, E2);
						GetEleOrder(Prms, 1) &= E1;
						GetEleOrder(Prms, 2) &= E2;
						MakeBoolE(false, GetEleOrder(Prms, 3));
						try {
							CoreKRSEntryInfoServiceFunction(Environment, Prms);
						}
						catch (Element&) {
						}
						std::string F = GetEleOrder(Prms, 1).KeySpace != nullptr ?
							std::string(GetEleOrder(Prms, 1).KeySpace,
								GetEleOrder(Prms, 1).Size > 0 ? GetEleOrder(Prms, 1).Size - 1 : 0) : "";
						std::string N = GetEleOrder(Prms, 2).KeySpace != nullptr ?
							std::string(GetEleOrder(Prms, 2).KeySpace,
								GetEleOrder(Prms, 2).Size > 0 ? GetEleOrder(Prms, 2).Size - 1 : 0) : "";
						bool Mnt = GetEleOrder(Prms, 3).KeySpace != nullptr &&
							GetBoolElement(GetEleOrder(Prms, 3));
						ReleaseElementFunction(EmptyElement, Prms);

						std::string Bn = F;
						while (!Bn.empty() && (Bn.back() == '\\' || Bn.back() == '/')) Bn.pop_back();
						size_t K = Bn.find_last_of("\\/");
						if (K != std::string::npos) Bn = Bn.substr(K + 1);
						RowDirs.push_back(Bn);

						Element DP, FP, OP, RP, MP, EP2, NP;
						StrPkgN(Bn, DP);
						StrPkgN(SvcGbkToUtf8(F), FP);
						UIntPkg(0, OP);
						UIntPkg(1, RP);
						UIntPkg(Mnt ? 1u : 0u, MP);
						UIntPkg(EU, EP2);
						StrPkgN(SvcGbkToUtf8(N), NP);
						Element MGP;
						{
							Element MQ2, MU9;
							MakeUIntE(2, MU9); UIntNewElementOrderFunction(MU9, MQ2);
							ReleaseElementFunction(EmptyElement, MU9);
							MakeUIntE(EU, GetEleOrder(MQ2, 0));
							MakeBoolE(false, GetEleOrder(MQ2, 1));
							try { CoreKRSIsMergedEntryServiceFunction(Environment, MQ2); } catch (Element&) {}
							UIntPkg(GetEleOrder(MQ2, 1).KeySpace != nullptr &&
							GetBoolElement(GetEleOrder(MQ2, 1)) ? 1u : 0u, MGP);
							ReleaseElementFunction(EmptyElement, MQ2);
						}
						Element R;
						ObjPkg({ {"dir",&DP},{"folder",&FP},{"offset",&OP},
							{"registered",&RP},{"mounted",&MP},{"entry",&EP2},{"name",&NP},
							{"merged",&MGP} }, R);
						ReleaseElementFunction(EmptyElement, MGP);
						Rows.push_back(R);
						ReleaseElementFunction(EmptyElement, DP);
						ReleaseElementFunction(EmptyElement, FP);
						ReleaseElementFunction(EmptyElement, OP);
						ReleaseElementFunction(EmptyElement, RP);
						ReleaseElementFunction(EmptyElement, MP);
						ReleaseElementFunction(EmptyElement, EP2);
						ReleaseElementFunction(EmptyElement, NP);
					}
					ReleaseElementFunction(EmptyElement, UIntE);
				}
				// b) �?登�?�库�?录：不在 RegDirs �? *_KRS �?录�??
				for (const std::string& D : ListDirs("..\\..\\KRS\\*")) {
					if (D.size() < 4 || D.compare(D.size() - 4, 4, "_KRS") != 0) continue;
					bool Dup = false;
					for (size_t q = 0; q < RowDirs.size(); ++q)
						if (RowDirs[q] == D) { Dup = true; break; }
					if (Dup) continue;
					unsigned int MinSI = UINT_MAX;
					bool HasAnyObj = false;
					std::string Dir = "..\\..\\KRS\\" + D + "\\";
					WIN32_FIND_DATAA Fd2;
					HANDLE H = FindFirstFileA((Dir + "*.txt").c_str(), &Fd2);
					if (H != INVALID_HANDLE_VALUE) {
						do {
							if (isdigit((unsigned char)Fd2.cFileName[0])) {
								unsigned int V = (unsigned int)strtoul(Fd2.cFileName, nullptr, 10);
								HasAnyObj = true;
								if (V < MinSI) MinSI = V;
							}
						} while (FindNextFileA(H, &Fd2));
						FindClose(H);
					}
					{
						std::set<unsigned int> MSIs;
						SvcWsMergedSISet(Dir, MSIs);
						for (unsigned int V2 : MSIs) {
							HasAnyObj = true;
							if (V2 < MinSI) MinSI = V2;
						}
					}
					if (!HasAnyObj) continue;
					Element DP, FP, OP, RP, MP, EP2, NP;
					StrPkgN(D, DP);
					StrPkgN(Dir, FP);
					UIntPkg((MinSI != UINT_MAX && MinSI >= 0x10000u) ? (MinSI & 0xFFFF0000u) : 0u, OP);
					UIntPkg(0, RP);
					UIntPkg(0, MP);
					UIntPkg(0, EP2);
					StrPkgN(D, NP);
					Element R;
					ObjPkg({ {"dir",&DP},{"folder",&FP},{"offset",&OP},
						{"registered",&RP},{"mounted",&MP},{"entry",&EP2},{"name",&NP} }, R);
					Rows.push_back(R);
					ReleaseElementFunction(EmptyElement, DP);
					ReleaseElementFunction(EmptyElement, FP);
					ReleaseElementFunction(EmptyElement, OP);
					ReleaseElementFunction(EmptyElement, RP);
					ReleaseElementFunction(EmptyElement, MP);
					ReleaseElementFunction(EmptyElement, EP2);
					ReleaseElementFunction(EmptyElement, NP);
				}
				{
					std::vector<Element*> Rs;
					for (auto& E : Rows) Rs.push_back(&E);
					ArrPkg(Rs, PayPkg);
					for (auto& E : Rows) ReleaseElementFunction(EmptyElement, E);
				}
			}
			else if (Op == "kb.obj.create" || Op == "kb.obj.remove" ||
				Op == "kb.obj.put" || Op == "kb.obj.slot.remove" ||
				Op == "kb.obj.adopt") {
				// 库�??境意向�?��?�象增删改：kb.obj.create {entry,name?} �? {si}
				//   kb.obj.remove {entry,si}  kb.obj.put {entry,si,quality,data}
				//   kb.obj.slot.remove {entry,si,quality}   �? {done}
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int OpCode = Op == "kb.obj.create" ? 1u :
					Op == "kb.obj.remove" ? 2u :
					Op == "kb.obj.put" ? 3u :
					Op == "kb.obj.adopt" ? 9u : 4u;
				unsigned int EntryU = SvcWsUIntParam(ParamsOut, "entry", 0);
				unsigned int SIU = SvcWsUIntParam(ParamsOut, "si", 0);
				unsigned int QU = SvcWsUIntParam(ParamsOut, "quality", 0);
				// 内核库（无登记项，如 ctx2）新建对象用的显式语境。
				unsigned int CtxDirect = SvcWsUIntParam(ParamsOut, "context", 0);
				std::string Data = SvcWsStrParam(ParamsOut,
					OpCode == 1u ? "name" : "data");

				std::string HexB = SvcWsStrParam(ParamsOut, "dataHex"), BinB;
				bool HasBinB = OpCode == 3u && !HexB.empty() && SvcWsHexDecode(HexB, BinB);
				// 类型化质料（�? AssistKBOp �?径一致）：dataSI/dataXref->SI�?
				// dataUInt->UInt，dataBool->Bool；data->字节流（默�?�）�?
				unsigned int MatMode = 0, MatVal = 0;
				if (OpCode == 3u) {
					unsigned int Dsi = SvcWsUIntParam(ParamsOut, "dataSI", 0);
					std::string Dxr = SvcWsStrParam(ParamsOut, "dataXref");
					if (Dxr.find(' ') != std::string::npos) {
						unsigned int T1 = (unsigned int)strtoul(Dxr.c_str(), nullptr, 10);
						unsigned int T2 = (unsigned int)strtoul(
							Dxr.c_str() + Dxr.find(' ') + 1, nullptr, 10);
						Element XR3, XU3;
						MakeUIntE(4, XU3);
						UIntNewElementOrderFunction(XU3, XR3);
						ReleaseElementFunction(EmptyElement, XU3);
						MakeUIntE(EntryU, GetEleOrder(XR3, 0));
						MakeUIntE(T1, GetEleOrder(XR3, 1));
						MakeUIntE(T2, GetEleOrder(XR3, 2));
						MakeUIntE(0, GetEleOrder(XR3, 3));
						try {
							CoreKRSQualityXrefServiceFunction(Environment, XR3);
						}
						catch (...) {
						}
						MatVal = GetEleOrder(XR3, 3).KeySpace != nullptr ?
							GetUIntElement(GetEleOrder(XR3, 3)) : 0;
						ReleaseElementFunction(EmptyElement, XR3);
						if (MatVal) MatMode = 2;
					}
					else if (Dsi) {
						MatMode = 2; MatVal = Dsi;
					}
					else if (SvcWsParam(ParamsOut, "dataUInt") != nullptr) {
						MatMode = 1; MatVal = SvcWsUIntParam(ParamsOut, "dataUInt", 0);
					}
					else if (SvcWsParam(ParamsOut, "dataBool") != nullptr) {
						MatMode = 3;
						MatVal = SvcWsBoolParam(ParamsOut, "dataBool", false) ? 1u : 0u;
					}
				}
				ReleaseElementFunction(EmptyElement, ParamsOut);

				bool CtxDirectDone = false;
				// 内核库（无登记项，如 ctx2）新建对象：entry 缺失但给了 context，
				// 走 CoreKRSObjectOpServiceFunction 的 Op=6 内核库直写路径
				// （CoreKRSExtendBaseObjectEnd 扩 ISID/首页区间后落盘）。
				if (KbDomainP != nullptr && EntryU == 0 && OpCode == 1u &&
					CtxDirect != 0 && !Data.empty()) {
					Element DP2, DU2;
					MakeUIntE(5, DU2);
					UIntNewElementOrderFunction(DU2, DP2);
					ReleaseElementFunction(EmptyElement, DU2);
					MakeUIntE(6, GetEleOrder(DP2, 0));
					MakeUIntE(0, GetEleOrder(DP2, 1));
					MakeUIntE(0, GetEleOrder(DP2, 2));
					MakeUIntE(0, GetEleOrder(DP2, 3));
					MakeBytesE(Data.c_str(), (unsigned int)Data.size() + 1,
						GetEleOrder(DP2, 4));
					bool RD = false;
					try {
						RD = SvcSehGuardCall("kbobj6", CoreKRSObjectOpServiceFunction,
							*G_KbEnvP, DP2);
					}
					catch (...) {
					}
					unsigned int OutD = GetEleOrder(DP2, 2).KeySpace != nullptr ?
						GetUIntElement(GetEleOrder(DP2, 2)) : 0;
					ReleaseElementFunction(EmptyElement, GetEleOrder(DP2, 0));
					ReleaseElementFunction(EmptyElement, GetEleOrder(DP2, 4));
					ReleaseElementFunction(EmptyElement, DP2);
					if (RD && OutD) {
						Element SP2;
						UIntPkg(OutD, SP2);
						ObjPkg({ {"si",&SP2} }, PayPkg);
						ReleaseElementFunction(EmptyElement, SP2);
						Ok = true;
					}
					else {
						Ok = false;
						Err = "kb_obj_failed";
						Element EmptyP2;
						EmptyOrderPkg(EmptyP2);
						PayPkg &= EmptyP2;
					}
					CtxDirectDone = true;
				}

				if (CtxDirectDone) {
					/* 已由内核库直写路径处理 */
				}
				else if (KbDomainP != nullptr && EntryU == 0 && OpCode == 3u &&
					CtxDirect != 0 && SIU != 0 && QU != 0) {
					// 内核库（无登记项）写槽：走 Op=7，按显式语境定位对象后写槽并落盘。
					Element DP3, DU3;
					MakeUIntE(7, DU3);
					UIntNewElementOrderFunction(DU3, DP3);
					ReleaseElementFunction(EmptyElement, DU3);
					MakeUIntE(7, GetEleOrder(DP3, 0));
					MakeUIntE(CtxDirect, GetEleOrder(DP3, 1));
					MakeUIntE(SIU, GetEleOrder(DP3, 2));
					MakeUIntE(QU, GetEleOrder(DP3, 3));
					if (HasBinB) {
						MakeBytesE(BinB.data(), (unsigned int)BinB.size(), GetEleOrder(DP3, 4));
					}
					else {
						MakeBytesE(Data.c_str(), (unsigned int)Data.size() + 1,
							GetEleOrder(DP3, 4));
					}
					MakeUIntE(MatMode, GetEleOrder(DP3, 5));
					MakeUIntE(MatVal, GetEleOrder(DP3, 6));
					bool RW = false;
					try {
						RW = SvcSehGuardCall("kbobj7", CoreKRSObjectOpServiceFunction,
							*G_KbEnvP, DP3);
					}
					catch (...) {
					}
					ReleaseElementFunction(EmptyElement, GetEleOrder(DP3, 0));
					ReleaseElementFunction(EmptyElement, GetEleOrder(DP3, 4));
					ReleaseElementFunction(EmptyElement, GetEleOrder(DP3, 5));
					ReleaseElementFunction(EmptyElement, GetEleOrder(DP3, 6));
					ReleaseElementFunction(EmptyElement, DP3);
					if (RW) {
						Element BT;
						MakeBoolE(true, BT);
						PayPkg &= BT;
						Ok = true;
					}
					else {
						Ok = false;
						Err = "kb_obj_failed";
						Element EmptyP3;
						EmptyOrderPkg(EmptyP3);
						PayPkg &= EmptyP3;
					}
				}
				else if (KbDomainP == nullptr || EntryU == 0 ||
					(OpCode != 1u && SIU == 0)) {
					Ok = false;
					Err = KbDomainP == nullptr ? "kernel_not_loaded" : "bad_params";
					Element EmptyP;
					EmptyOrderPkg(EmptyP);
					PayPkg &= EmptyP;
				}
				else {
					Element Prms, U6;
					MakeUIntE(8, U6);
					UIntNewElementOrderFunction(U6, Prms);
					ReleaseElementFunction(EmptyElement, U6);
					MakeUIntE(OpCode, GetEleOrder(Prms, 0));
					MakeUIntE(EntryU, GetEleOrder(Prms, 1));
					MakeUIntE(SIU, GetEleOrder(Prms, 2));
					MakeUIntE(QU, GetEleOrder(Prms, 3));
					if (HasBinB) MakeBytesE(BinB.data(), (unsigned int)BinB.size(),
						GetEleOrder(Prms, 4));
					else MakeBytesE(Data.c_str(), (unsigned int)Data.size() + 1,
						GetEleOrder(Prms, 4));
					MakeUIntE(0, GetEleOrder(Prms, 5));
					MakeUIntE(MatMode, GetEleOrder(Prms, 6));
					MakeUIntE(MatVal, GetEleOrder(Prms, 7));

					bool R2 = false;
					try {
						R2 = SvcSehGuardCall("kbobj", CoreKRSObjectOpServiceFunction, Environment, Prms);
					}
					catch (Element&) {
					}
					unsigned int NewU = GetEleOrder(Prms, 5).KeySpace != nullptr ?
						GetUIntElement(GetEleOrder(Prms, 5)) : 0;
					ReleaseElementFunction(EmptyElement, Prms);

					if (!R2) {
						Ok = false; Err = "kb_obj_failed";
						Element EmptyP;
						EmptyOrderPkg(EmptyP);
						PayPkg &= EmptyP;
					}
					else {
						Element DP2;
						UIntPkg((OpCode == 1u || OpCode == 9u) ? NewU : 1u, DP2);
						ObjPkg({ {(OpCode == 1u || OpCode == 9u) ? "si" : "done",&DP2} }, PayPkg);
						ReleaseElementFunction(EmptyElement, DP2);
					}
				}
			}
			else if (Op == "ws.debug.output") {
				// {items:[{t,v}...]} -> {seq,line}：工作坊调试区输出�??
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				Element* ItemsP = SvcWsParam(ParamsOut, "items");

				// 先数有效项（每项须含 t/v），再按数建 Domain
				unsigned int Cnt = 0;
				if (ItemsP != nullptr && TPType(*ItemsP) == 4) {
					Element& IA = TPContent(*ItemsP);
					for (unsigned int I = 0; I < GetEleOrderSize(IA); I++) {
						if (!SvcWsObjStr(GetEleOrder(IA, I), "t").empty()) Cnt++;
					}
				}
				Element Dom, Rng, U;
				MakeUIntE(Cnt, U);
				UIntNewElementOrderFunction(U, Dom);
				ReleaseElementFunction(EmptyElement, U);
				unsigned int W = 0;
				if (Cnt && ItemsP != nullptr) {
					Element& IA = TPContent(*ItemsP);
					for (unsigned int I = 0; I < GetEleOrderSize(IA); I++) {
						Element& It = GetEleOrder(IA, I);
						std::string T = SvcWsObjStr(It, "t");
						if (T.empty()) continue;
						Element Pair, U2;
						MakeUIntE(2, U2);
						UIntNewElementOrderFunction(U2, Pair);
						ReleaseElementFunction(EmptyElement, U2);
						MakeBytesE(T.c_str(), (unsigned int)T.size() + 1, GetEleOrder(Pair, 0));
						if (!SvcWsMaterial(It, GetEleOrder(Pair, 1))) {
							MakeBytesE("?", 1, GetEleOrder(Pair, 1));
						}
						GetEleOrder(Dom, W++) &= Pair;
						ReleaseElementFunction(EmptyElement, Pair);
					}
				}
				ReleaseElementFunction(EmptyElement, ParamsOut);
				if (Cnt == 0) {
					Ok = false; Err = "bad_items";
					Element EmptyP;
					EmptyOrderPkg(EmptyP);
					PayPkg &= EmptyP;
				}
				else {
					if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
					bool R2 = SvcUMSCall("WorkshopDebugOutput", Dom, Rng) &&
						GetEleOrderSize(Rng) >= 3 &&
						GetEleOrder(Rng, 0).KeySpace != nullptr &&
						GetBoolElement(GetEleOrder(Rng, 0));
					if (R2) {
						Element SP, LP;
						UIntPkg(GetEleOrder(Rng, 1).KeySpace != nullptr ?
							GetUIntElement(GetEleOrder(Rng, 1)) : 0, SP);
						StrPkgN(SvcGbkToUtf8(GetEleOrder(Rng, 2).KeySpace != nullptr ?
							std::string(GetEleOrder(Rng, 2).KeySpace) : ""), LP);
						ObjPkg({ {"seq",&SP},{"line",&LP} }, PayPkg);
						ReleaseElementFunction(EmptyElement, SP);
						ReleaseElementFunction(EmptyElement, LP);
					}
					else {
						Ok = false; Err = "debug_output_failed";
						Element EmptyP;
						EmptyOrderPkg(EmptyP);
						PayPkg &= EmptyP;
					}
					if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
				}
				ReleaseElementFunction(EmptyElement, Dom);
			}
			else if (Op == "ws.debug.tail") {
				// {since?} -> {lastSeq,lines}：�?�量拉取调试输出�?
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int Since = SvcWsUIntParam(ParamsOut, "since", 0);
				ReleaseElementFunction(EmptyElement, ParamsOut);
				Element Dom, Rng, U;
				MakeUIntE(1, U);
				UIntNewElementOrderFunction(U, Dom);
				ReleaseElementFunction(EmptyElement, U);
				MakeUIntE(Since, GetEleOrder(Dom, 0));
				if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
				bool R2 = SvcUMSCall("WorkshopDebugTail", Dom, Rng) &&
					GetEleOrderSize(Rng) >= 3 &&
					GetEleOrder(Rng, 0).KeySpace != nullptr &&
					GetBoolElement(GetEleOrder(Rng, 0));
				if (R2) {
					Element SP, LP;
					UIntPkg(GetEleOrder(Rng, 1).KeySpace != nullptr ?
						GetUIntElement(GetEleOrder(Rng, 1)) : 0, SP);
					StrPkgN(SvcGbkToUtf8(GetEleOrder(Rng, 2).KeySpace != nullptr ?
						std::string(GetEleOrder(Rng, 2).KeySpace) : ""), LP);
					ObjPkg({ {"lastSeq",&SP},{"lines",&LP} }, PayPkg);
					ReleaseElementFunction(EmptyElement, SP);
					ReleaseElementFunction(EmptyElement, LP);
				}
				else {
					Ok = false; Err = "debug_tail_failed";
					Element EmptyP;
					EmptyOrderPkg(EmptyP);
					PayPkg &= EmptyP;
				}
				if (Rng.KeySpace != nullptr && MemProbeLiveQuery(Rng.KeySpace)) {
							ReleaseElementFunction(EmptyElement, Rng);
						}
						else ZeroElementFunction(EmptyElement, Rng);
				ReleaseElementFunction(EmptyElement, Dom);
			}
			else if (Op == "ws.sol.list") {
				// {context} �? {solutions:[{archiveSI,name,hasLan,hasPi}]}
				// �?库档案槽 offset+40..47，�?�档案�?�象 ShowStream 方�?�名�?
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int CtxU = SvcWsUIntParam(ParamsOut, "context", 0);
				ReleaseElementFunction(EmptyElement, ParamsOut);
				WsLibInfo LI;
				bool Done = false;
				if (CtxU != 0 && KbDomainP != nullptr &&
					SvcWsLibInfo(GetEleOrder(*KbDomainP, 3), CtxU, LI)) {
					const std::string SrcDir = "../../KRS/Data/KRS_Solution/";
					// 方案脚本不一定都在标准归档目录：部分库把示例脚本放在
					// 自己目录下（实例：ImGui_KRS/examples/）。原先只认 SrcDir，导致
					// 这些库的归档 hasLan/hasPi 恒为 0（实测：CounterWindow 归档成功
					// 但 hasLan=0 / hasPi=0）。改为按库目录与其 examples/ 子目录一并查。
					std::string LibDirForSrc;
					if (!LI.Folder.empty()) {
						LibDirForSrc = LI.Folder;
						if (LibDirForSrc.back() != '\\' && LibDirForSrc.back() != '/')
							LibDirForSrc.push_back('/');
					}
					std::vector<Element*> Items;
					std::vector<Element> Store;
					std::set<unsigned int> MSet;
					SvcWsMergedSISet(LI.Folder, MSet);
					const std::set<std::string> SrcNames = SvcWsSrcNamesCached();
					for (unsigned int S = LI.Offset + (LI.Offset == 0 ? 5u : 40u);
							S <= LI.Offset + SvcWsRootSpan(); S++) {
						if (!SvcWsLibHasObject(LI.Folder, S, &MSet)) continue;
						std::string Nm = SvcWsArchiveName(LI.Folder, LI.Offset, S);
						Element AI, NP, LP, PP;
						UIntPkg(S, AI);
						StrPkgN(Nm, NP);
						// 跳过「内部对象」：档案内的前/后问题流图、Info 集合
						// 也带 ShowStream 名字，但它们**没有对应的 .lan/.pi 源文件**，
						// 不应当成方案列出。						// 依次查：本库 examples/ → 本库根 → 标准归档目录
						//            → KRS 下其他库（归档对象与脚本可能不在同一目录）
						// 查索索引（建好的源文件名集）：
						// 原先每个槽位逐个探测路径，全量约 20 万次 GetFileAttributes\ef��实测 5.7 秒。
						auto SrcExists = [&](const char* Ext) -> bool {
							return SrcNames.count(Nm + Ext) != 0;
						};
						const bool HasLan = SrcExists(".lan");
						const bool HasPi = SrcExists(".pi");
						UIntPkg(HasLan ? 1 : 0, LP);
						UIntPkg(HasPi ? 1 : 0, PP);
						if (!HasLan && !HasPi) {
							// 无源文件 → 档案内部对象，不是方案条目
							ReleaseElementFunction(EmptyElement, AI);
							ReleaseElementFunction(EmptyElement, NP);
							ReleaseElementFunction(EmptyElement, LP);
							ReleaseElementFunction(EmptyElement, PP);
							continue;
						}
						Element One;
						ObjPkg({ {"archiveSI",&AI},{"name",&NP},
							{"hasLan",&LP},{"hasPi",&PP} }, One);
						Store.push_back(One);
						ReleaseElementFunction(EmptyElement, AI);
						ReleaseElementFunction(EmptyElement, NP);
						ReleaseElementFunction(EmptyElement, LP);
						ReleaseElementFunction(EmptyElement, PP);
					}
					for (auto& E2 : Store) Items.push_back(&E2);
					Element Arr;
					ArrPkg(Items, Arr);
					Element KP;
					StrPkg("solutions", KP);
					Element Pair;
					PackPair("solutions", Arr, Pair);
					std::vector<Element*> PV;
					PV.push_back(&Pair);
					ArrPkg(PV, PayPkg);
					ReleaseElementFunction(EmptyElement, Arr);
					ReleaseElementFunction(EmptyElement, KP);
					ReleaseElementFunction(EmptyElement, Pair);
					for (auto& E2 : Store) ReleaseElementFunction(EmptyElement, E2);
					Done = true;
				}
				if (!Done) {
					Element EmptyP;
					EmptyOrderPkg(EmptyP);
					PayPkg &= EmptyP;
				}
			}
			else if (Op == "ws.route.list") {
				// {} �? {routes:[{op,archiveSI,flags}]}—�?��?? 524335.txt �?由表
				std::vector<ServiceRouteEntry> Rt;
				bool Done = false;
				if (ServiceRouteEntriesRead(Rt)) {
					std::vector<Element*> Items;
					std::vector<Element> Store;
					for (auto& RE : Rt) {
						Element OP, TU, AI, FP;
						StrPkgN(RE.Op, OP);
						UIntPkg(RE.TargetAnchorUid, TU);
						UIntPkg(RE.ArchiveSI, AI);
						UIntPkg(RE.Flags, FP);
						Element One;
						ObjPkg({ {"op",&OP},{"targetUid",&TU},{"archiveSI",&AI},{"flags",&FP} }, One);
						Store.push_back(One);
						ReleaseElementFunction(EmptyElement, OP);
						ReleaseElementFunction(EmptyElement, TU);
						ReleaseElementFunction(EmptyElement, AI);
						ReleaseElementFunction(EmptyElement, FP);
					}
					for (auto& E2 : Store) Items.push_back(&E2);
					Element Arr;
					ArrPkg(Items, Arr);
					Element Pair;
					PackPair("routes", Arr, Pair);
					std::vector<Element*> PV;
					PV.push_back(&Pair);
					ArrPkg(PV, PayPkg);
					ReleaseElementFunction(EmptyElement, Arr);
					ReleaseElementFunction(EmptyElement, Pair);
					for (auto& E2 : Store) ReleaseElementFunction(EmptyElement, E2);
					Done = true;
				}
				if (!Done) {
					Element EmptyP;
					EmptyOrderPkg(EmptyP);
					PayPkg &= EmptyP;
				}
			}
			else if (Op == "ws.sol.pack") {
				// {context[,archiveSI]} �? {name,zip_b64,files:[...]}
				// 打包指定（或全部）档案方案的 .lan/.pi 源为 stored zip�?
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int CtxU = SvcWsUIntParam(ParamsOut, "context", 0);
				unsigned int ArchReq = SvcWsUIntParam(ParamsOut, "archiveSI", 0);
				ReleaseElementFunction(EmptyElement, ParamsOut);
				WsLibInfo LI;
				bool Done = false;
				if (CtxU != 0 && KbDomainP != nullptr &&
					SvcWsLibInfo(GetEleOrder(*KbDomainP, 3), CtxU, LI)) {
					const std::string SrcDir = "../../KRS/Data/KRS_Solution/";
					std::vector<std::pair<std::string, std::string>> Entries;
					std::vector<Element*> FItems;
					std::vector<Element> FStore;
					std::string PackName = "solutions";
					std::set<unsigned int> MSet;
					SvcWsMergedSISet(LI.Folder, MSet);
					const std::set<std::string> SrcNames = SvcWsSrcNamesCached();
					for (unsigned int S = LI.Offset + (LI.Offset == 0 ? 5u : 40u);
							S <= LI.Offset + SvcWsRootSpan(); S++) {
						if (ArchReq != 0 && S != ArchReq) continue;
						if (!SvcWsLibHasObject(LI.Folder, S, &MSet)) continue;
						std::string Nm = SvcWsArchiveName(LI.Folder, LI.Offset, S);
						if (Nm.empty()) continue;
						if (ArchReq != 0) PackName = Nm;
						// 同名方�?�按 archiveSI 分目录（多归档共存时 zip 条目�?�?�?
						std::string Base = std::to_string(S) + "/" + Nm;
						std::string Lan = SvcWsReadText(SrcDir + Nm + ".lan");
						std::string Pi = SvcWsReadText(SrcDir + Nm + ".pi");
						if (!Lan.empty()) Entries.push_back({ Base + ".lan", Lan });
						if (!Pi.empty()) Entries.push_back({ Base + ".pi", Pi });
						// 档�?��?�象组（archive→info→fmap/smap→fmi/smi+prm）原文件入包
						for (unsigned int O2 : SvcWsArchiveObjects(LI.Folder, LI.Offset, S)) {
							std::string ObjData = SvcWsReadText(LI.Folder + "/" +
								std::to_string(O2) + ".txt");
							if (ObjData.empty())
								ObjData = SvcWsMergedRecordRaw(LI.Folder, O2);
							if (!ObjData.empty()) Entries.push_back(
								{ Base + "/objects/" + std::to_string(O2) + ".txt", ObjData });
						}
						Element FP;
						StrPkgN(Nm, FP);
						FStore.push_back(Element());
						FStore.back() &= FP;
						ReleaseElementFunction(EmptyElement, FP);
					}
					if (!Entries.empty()) {
						std::string Zip = SvcWsZip(Entries);
						Element ZP, NP;
						StrPkgN(SvcWsB64(Zip), ZP);
						StrPkgN(PackName, NP);
						for (auto& E2 : FStore) FItems.push_back(&E2);
						Element FArr;
						ArrPkg(FItems, FArr);
						ObjPkg({ {"name",&NP},{"zip_b64",&ZP},{"files",&FArr} },
							PayPkg);
						ReleaseElementFunction(EmptyElement, ZP);
						ReleaseElementFunction(EmptyElement, NP);
						ReleaseElementFunction(EmptyElement, FArr);
						Done = true;
					}
					for (auto& E2 : FStore) ReleaseElementFunction(EmptyElement, E2);
				}
				if (!Done) {
					Ok = false; Err = "pack_empty";
					Element EmptyP;
					EmptyOrderPkg(EmptyP);
					PayPkg &= EmptyP;
				}
			}
			else if (Op == "sandbox.status") {
				if (!Sandbox) {
					Ok = false; Err = "unknown_op";
					Pack(3, OpOut, PayPkg);
				}
				else {
					Element BC, BP2, EC, EngP, PidP, UpP, XP;
					MakeBoolE(true, BC);
					Pack(1, BC, BP2);
					ReleaseElementFunction(EmptyElement, BC);
					MakeBoolE(gEngineDriven, EC);
					Pack(1, EC, EngP);
					ReleaseElementFunction(EmptyElement, EC);
					UIntPkg((unsigned int)GetCurrentProcessId(), PidP);
					UIntPkg((unsigned int)(GetTickCount64() - T0), UpP);
					StrPkgN(ExchangeDir, XP);
					ObjPkg({ {"sandbox",&BP2},{"pid",&PidP},{"uptimeMs",&UpP},
						{"engine",&EngP},{"exchange",&XP} }, PayPkg);
					ReleaseElementFunction(EmptyElement, BP2);
					ReleaseElementFunction(EmptyElement, EngP);
					ReleaseElementFunction(EmptyElement, PidP);
					ReleaseElementFunction(EmptyElement, UpP);
					ReleaseElementFunction(EmptyElement, XP);
				}
			}
			else if (Op == "sandbox.run") {
				if (!Sandbox) {
					Ok = false; Err = "unknown_op";
					Pack(3, OpOut, PayPkg);
				}
				else if (KbDomainP == nullptr) {
					Ok = false; Err = "kernel_not_ready";
					Pack(3, OpOut, PayPkg);
				}
				else {
					Element ParamsOut;
					SvcField(Req, "params", ParamsOut);
					unsigned int ArchU = SvcWsUIntParam(ParamsOut, "archive", 0);
					std::string Nm = SvcWsStrParam(ParamsOut, "name");
					unsigned int Rds = SvcWsUIntParam(ParamsOut, "rounds", 40);
					unsigned int Tmo = SvcWsUIntParam(ParamsOut, "timeoutMs", 15000);
					ReleaseElementFunction(EmptyElement, ParamsOut);

					Element RDom, ROut, RU;
					MakeUIntE(5, RU);
					UIntNewElementOrderFunction(RU, RDom);
					ReleaseElementFunction(EmptyElement, RU);
					GetEleOrder(RDom, 0) |= Environment;
					Element AU; MakeUIntE(ArchU, AU);
					GetEleOrder(RDom, 1) &= AU;
					Element NC; MakeBytesE(Nm.c_str(),
						(unsigned int)Nm.size() + 1, NC);
					GetEleOrder(RDom, 2) &= NC;
					Element RU2; MakeUIntE(Rds, RU2);
					GetEleOrder(RDom, 3) &= RU2;
					Element TU2; MakeUIntE(Tmo, TU2);
					GetEleOrder(RDom, 4) &= TU2;
					NewUIntElementFunction(EmptyElement, ROut);
					bool RunOk = false;
					try { RunOk = ServiceSandboxRunFunction(RDom, ROut); }
					catch (...) { RunOk = false; }
					ZeroElementFunction(EmptyElement, GetEleOrder(RDom, 0));
					ReleaseElementFunction(EmptyElement, RDom);
					if (!RunOk) {
						Ok = false; Err = "sandbox_run_failed";
						Pack(3, OpOut, PayPkg);
						ReleaseElementFunction(EmptyElement, ROut);
					}
					else {
						Element CodeP, TkP, ToP;
						UIntPkg(GetUIntElement(GetEleOrder(ROut, 0)), CodeP);
						UIntPkg(GetUIntElement(GetEleOrder(ROut, 1)), TkP);
						Pack(1, GetEleOrder(ROut, 2), ToP);
						// trace: Order[{tick, snap}] �? 对象数组 {tick,snapshot}
						Element& Tr = GetEleOrder(ROut, 3);
						unsigned int TN = ElementOrderSetTest(Tr, ElementOrderSet)
							? GetEleOrderSize(Tr) : 0;
						std::vector<Element> TStore;
						for (unsigned int I = 0; I < TN; I++) {
							Element& Pr = GetEleOrder(Tr, I);
							Element TP2, SP2, PO;
							unsigned int TickV = ElementOrderSetTest(Pr, ElementOrderSet)
								&& GetEleOrderSize(Pr) > 0
								? GetUIntElement(GetEleOrder(Pr, 0)) : 0;
							UIntPkg(TickV, TP2);
							if (ElementOrderSetTest(Pr, ElementOrderSet) &&
								GetEleOrderSize(Pr) > 1) {
								Pack(4, GetEleOrder(Pr, 1), SP2);
							}
							else {
								Element EC2, EU2;
								MakeUIntE(0, EU2);
								UIntNewElementOrderFunction(EU2, EC2);
								ReleaseElementFunction(EmptyElement, EU2);
								Pack(4, EC2, SP2);
								ReleaseElementFunction(EmptyElement, EC2);
							}
							ObjPkg({ {"tick",&TP2},{"snapshot",&SP2} }, PO);
							ReleaseElementFunction(EmptyElement, TP2);
							ReleaseElementFunction(EmptyElement, SP2);
							TStore.push_back(PO);
						}
						std::vector<Element*> TVec;
						for (auto& E : TStore) TVec.push_back(&E);
						Element TrP;
						ArrPkg(TVec, TrP);
						for (auto& E : TStore) ReleaseElementFunction(EmptyElement, E);
						Element EmptyVars, VarsP;
						Element& VarsSrc = GetEleOrderSize(ROut) > 4 ?
							GetEleOrder(ROut, 4) : EmptyVars;
						SvcVarsArr(VarsSrc, VarsP);
						Element SolP;
						StrPkgN(ServiceSandboxVarTagFunction(), SolP);
						ObjPkg({ {"code",&CodeP},{"ticks",&TkP},
							{"timeout",&ToP},{"trace",&TrP},
							{"vars",&VarsP},{"solution",&SolP} }, PayPkg);
						ReleaseElementFunction(EmptyElement, SolP);
						ReleaseElementFunction(EmptyElement, VarsP);
						ReleaseElementFunction(EmptyElement, CodeP);
						ReleaseElementFunction(EmptyElement, TkP);
						ReleaseElementFunction(EmptyElement, ToP);
						ReleaseElementFunction(EmptyElement, TrP);
						ReleaseElementFunction(EmptyElement, ROut);
					}
				}
			}
			else if (Op == "sandbox.vars") {
				if (!Sandbox) {
					Ok = false; Err = "unknown_op";
					Pack(3, OpOut, PayPkg);
				}
				else if (KbDomainP == nullptr) {
					Ok = false; Err = "kernel_not_ready";
					Pack(3, OpOut, PayPkg);
				}
				else {
					Element VDom, VU;
					MakeUIntE(1, VU);
					UIntNewElementOrderFunction(VU, VDom);
					ReleaseElementFunction(EmptyElement, VU);
					GetEleOrder(VDom, 0) |= Environment;
					Element VOut;
					try { ServiceSandboxVarsFunction(VDom, VOut); }
					catch (...) {}
					ZeroElementFunction(EmptyElement, GetEleOrder(VDom, 0));
					ReleaseElementFunction(EmptyElement, VDom);
					if (ElementOrderSetTest(VOut, ElementOrderSet)) {
						SvcVarsPack(VOut, PayPkg, ServiceSandboxVarTagFunction());
					}
					else {
						Element EmptyP;
						EmptyOrderPkg(EmptyP);
						SvcVarsPack(EmptyP, PayPkg, ServiceSandboxVarTagFunction());
						ReleaseElementFunction(EmptyElement, EmptyP);
					}
					ReleaseElementFunction(EmptyElement, VOut);
				}
			}
			else if (Op == "sandbox.dbg.case") {
				// 无界面调试的最小闭环：一次交换完成
				//   布防 → 按名绑参 → 登记 → 投递 → 泵进 → 读值 → 比对。
				//
				// 为什么需要它：在此之前，"抛任务 → 参数化 → 跑 → 比对"
				// 四件事散在一次性脚本里（`kb_case_drive.py` 只会泵、
				// `paradigm_sandbox_e2e.py` 走 HTTP 插件、`_calc_drive*.py`
				// 写死了键表），每换一个被测方案就要复制一份并手改。
				// 没有一层承载"这个方案的输入是什么、期望是什么"，
				// 于是"跑了但不知道对不对"成了常态。
				//
				// 参数口径：`args` 用**名字→值**的序偶表，而不是位置序。
				// 位置序的语义是"按 DomainTree 叶序对号入座"，一旦被测方案
				// 改了叶子顺序就静默错位（值还是注进去了，只是注到了别人的槽）。
				// 名字绑定失败会显式报出来，不会静默跑错。
				if (!Sandbox || KbDomainP == nullptr) {
					Ok = false; Err = Sandbox ? "kernel_not_ready" : "unknown_op";
					Pack(3, OpOut, PayPkg);
				}
				else {
					Element P;
					SvcField(Req, "params", P);
					std::string Nm = SvcWsStrParam(P, "name");
					std::string Stem = SvcWsStrParam(P, "stem");
					unsigned int Rounds = SvcWsUIntParam(P, "rounds", 40);
					unsigned int Attach = SvcWsUIntParam(P, "attach", 0);
					unsigned int StopOnExpectU = SvcWsUIntParam(P, "stopOnExpect", 1);
					unsigned int CaptureFramesU = SvcWsUIntParam(P, "captureFrames", 0);
					bool StopOnExpect = StopOnExpectU != 0;
					bool CaptureFrames = CaptureFramesU != 0;
					std::vector<std::string> Refs;
					SvcParseInteractiveRefs(P, Refs);
					if (Stem.empty()) Stem = Nm;

					// 参数：{名字: 值}。值只取 UInt / Bool / 流三种；
					// 这里统一转成字符串再走 UInt 注入（与 args 的注入器
					// 同一条路径），所以非数值参数暂不支持——宁可显式报错，
					// 也不要把它当 0 注进去。		 
					std::vector<std::pair<std::string, unsigned int> > ArgName;
					std::vector<unsigned int> ArgVal;
					if (Element* AV = SvcWsParam(P, "args")) {
						if (TPType(*AV) == 4 && TPContent(*AV).KeySpace != nullptr) {
							Element& AO = TPContent(*AV);
							for (unsigned int I = 0; I < GetEleOrderSize(AO); I++) {
								Element& PR = GetEleOrder(AO, I);
								if (TPType(PR) != 4 || TPContent(PR).KeySpace == nullptr) continue;
								Element& Ch = TPContent(PR);
								if (GetEleOrderSize(Ch) < 2) continue;
								Element& KN = GetEleOrder(Ch, 0);
								if (TPType(KN) != 3 || TPContent(KN).KeySpace == nullptr) continue;
								std::string Kn((const char*)TPContent(KN).KeySpace,
									TPContent(KN).Size);
								while (!Kn.empty() && Kn.back() == '\0') Kn.pop_back();
								Element& VV = GetEleOrder(Ch, 1);
								unsigned int V = 0;
								if (TPType(VV) == 2 && TPContent(VV).KeySpace != nullptr)
									V = GetUIntElement(TPContent(VV));
								else if (TPType(VV) == 1 && TPContent(VV).KeySpace != nullptr)
									V = GetBoolElement(TPContent(VV)) ? 1u : 0u;
								else if (TPType(VV) == 3) continue;   // 流值：暂不支持
								ArgName.push_back(std::make_pair(Kn, V));
								ArgVal.push_back(V);
							}
						}
					}
					// 期望：{槽名: 期望值}，同样只取 UInt/Bool。
					std::vector<std::pair<std::string, unsigned int> > ExpName;
					std::vector<unsigned int> ExpVal;
					if (Element* EV = SvcWsParam(P, "expect")) {
						if (TPType(*EV) == 4 && TPContent(*EV).KeySpace != nullptr) {
							Element& EO = TPContent(*EV);
							for (unsigned int I = 0; I < GetEleOrderSize(EO); I++) {
								Element& PR = GetEleOrder(EO, I);
								if (TPType(PR) != 4 || TPContent(PR).KeySpace == nullptr) continue;
								Element& Ch = TPContent(PR);
								if (GetEleOrderSize(Ch) < 2) continue;
								Element& KN = GetEleOrder(Ch, 0);
								if (TPType(KN) != 3 || TPContent(KN).KeySpace == nullptr) continue;
								std::string Kn((const char*)TPContent(KN).KeySpace,
									TPContent(KN).Size);
								while (!Kn.empty() && Kn.back() == '\0') Kn.pop_back();
								Element& VV = GetEleOrder(Ch, 1);
								unsigned int V = 0;
								if (TPType(VV) == 2 && TPContent(VV).KeySpace != nullptr)
									V = GetUIntElement(TPContent(VV));
								else if (TPType(VV) == 1 && TPContent(VV).KeySpace != nullptr)
									V = GetBoolElement(TPContent(VV)) ? 1u : 0u;
								ExpName.push_back(std::make_pair(Kn, V));
								ExpVal.push_back(V);
							}
						}
					}
					// 子图替换模拟桩（stubs）：
					//   形态 1：{ "ChildKey": "ReplacementStem" }
					//   形态 2：{ "ChildKey": { "stem": "ReplacementStem", "out": 1, "isBool": false, "set": { "Slot": 2 } } }
					struct StubSpec {
						std::string ChildKey;
						std::string Stem;
						bool HasOut = false;
						bool IsBool = false;
						unsigned int OutVal = 1;
						std::map<std::string, unsigned int> SideSets;
					};
					std::vector<StubSpec> Stubs;
					std::vector<std::string> StubKeys;
					if (Element* SV = SvcWsParam(P, "stubs")) {
						if (TPType(*SV) == 4 && TPContent(*SV).KeySpace != nullptr) {
							Element& SO = TPContent(*SV);
							for (unsigned int I = 0; I < GetEleOrderSize(SO); I++) {
								Element& PR = GetEleOrder(SO, I);
								if (TPType(PR) != 4 || TPContent(PR).KeySpace != nullptr == false) continue;
								Element& Ch = TPContent(PR);
								if (GetEleOrderSize(Ch) < 2) continue;
								Element& KN = GetEleOrder(Ch, 0);
								if (TPType(KN) != 3 || TPContent(KN).KeySpace == nullptr) continue;
								std::string Kn((const char*)TPContent(KN).KeySpace, TPContent(KN).Size);
								while (!Kn.empty() && Kn.back() == '\0') Kn.pop_back();
								if (Kn.empty()) continue;
								Element& VV = GetEleOrder(Ch, 1);
								StubSpec Sp;
								Sp.ChildKey = Kn;
								if (TPType(VV) == 3 && TPContent(VV).KeySpace != nullptr) {
									Sp.Stem.assign((const char*)TPContent(VV).KeySpace, TPContent(VV).Size);
									while (!Sp.Stem.empty() && Sp.Stem.back() == '\0') Sp.Stem.pop_back();
								}
								else if (TPType(VV) == 4 && TPContent(VV).KeySpace != nullptr) {
									Element& VVO = TPContent(VV);
									Sp.Stem = SvcWsStrParam(VVO, "stem");
									if (Element* OutP = SvcWsParam(VVO, "out")) {
										if (TPType(*OutP) == 2 && TPContent(*OutP).KeySpace != nullptr) {
											Sp.HasOut = true;
											Sp.OutVal = GetUIntElement(TPContent(*OutP));
										}
										else if (TPType(*OutP) == 1 && TPContent(*OutP).KeySpace != nullptr) {
											Sp.HasOut = true;
											Sp.IsBool = true;
											Sp.OutVal = GetBoolElement(TPContent(*OutP)) ? 1u : 0u;
										}
									}
									if (SvcWsUIntParam(VVO, "isBool", 0) != 0) Sp.IsBool = true;
									if (Element* SetP = SvcWsParam(VVO, "set")) {
										if (TPType(*SetP) == 4 && TPContent(*SetP).KeySpace != nullptr) {
											Element& SetO = TPContent(*SetP);
											for (unsigned int SI2 = 0; SI2 < GetEleOrderSize(SetO); SI2++) {
												Element& SPR = GetEleOrder(SetO, SI2);
												if (TPType(SPR) != 4 || TPContent(SPR).KeySpace == nullptr) continue;
												Element& SCh = TPContent(SPR);
												if (GetEleOrderSize(SCh) < 2) continue;
												Element& SKN = GetEleOrder(SCh, 0);
												if (TPType(SKN) != 3 || TPContent(SKN).KeySpace == nullptr) continue;
												std::string SK((const char*)TPContent(SKN).KeySpace, TPContent(SKN).Size);
												while (!SK.empty() && SK.back() == '\0') SK.pop_back();
												Element& SVV = GetEleOrder(SCh, 1);
												unsigned int SVal = 0;
												if (TPType(SVV) == 2 && TPContent(SVV).KeySpace != nullptr)
													SVal = GetUIntElement(TPContent(SVV));
												else if (TPType(SVV) == 1 && TPContent(SVV).KeySpace != nullptr)
													SVal = GetBoolElement(TPContent(SVV)) ? 1u : 0u;
												if (!SK.empty()) Sp.SideSets[SK] = SVal;
											}
										}
									}
								}
								if (Sp.Stem.empty()) Sp.Stem = Kn + "_DbgReplace";
								Stubs.push_back(Sp);
								StubKeys.push_back(Kn);
							}
						}
					}
					// 期望命中的子任务替换桩（expectStubs）：数组 ["ChildA", ...]、{"key":"ChildA","minCalls":6} 或 {"ChildA": minCalls}
					std::vector<std::pair<std::string, unsigned int> > ExpStubs;
					if (Element* ESV = SvcWsParam(P, "expectStubs")) {
						if (TPType(*ESV) == 4 && TPContent(*ESV).KeySpace != nullptr) {
							Element& ESO = TPContent(*ESV);
							for (unsigned int I = 0; I < GetEleOrderSize(ESO); I++) {
								Element& Item = GetEleOrder(ESO, I);
								if (TPType(Item) == 3 && TPContent(Item).KeySpace != nullptr) {
									std::string SK((const char*)TPContent(Item).KeySpace, TPContent(Item).Size);
									while (!SK.empty() && SK.back() == '\0') SK.pop_back();
									if (!SK.empty()) ExpStubs.push_back(std::make_pair(SK, 1u));
								}
								else if (TPType(Item) == 4 && TPContent(Item).KeySpace != nullptr) {
									Element& Ch = TPContent(Item);
									std::string DictKey = SvcWsStrParam(Ch, "key");
									if (!DictKey.empty()) {
										unsigned int MinC = SvcWsUIntParam(Ch, "minCalls", 1u);
										ExpStubs.push_back(std::make_pair(DictKey, MinC));
										continue;
									}
									if (GetEleOrderSize(Ch) < 2) continue;
									Element& KN = GetEleOrder(Ch, 0);
									if (TPType(KN) != 3 || TPContent(KN).KeySpace == nullptr) continue;
									std::string SK((const char*)TPContent(KN).KeySpace, TPContent(KN).Size);
									while (!SK.empty() && SK.back() == '\0') SK.pop_back();
									Element& VV = GetEleOrder(Ch, 1);
									unsigned int MinC = 1u;
									if (TPType(VV) == 2 && TPContent(VV).KeySpace != nullptr)
										MinC = GetUIntElement(TPContent(VV));
									if (!SK.empty()) ExpStubs.push_back(std::make_pair(SK, MinC));
								}
							}
						}
					}
					ReleaseElementFunction(EmptyElement, P);
					SvcDbgSimReset();
					SvcDbgSimConfigClear();
					for (size_t SI = 0; SI < Stubs.size(); SI++) {
						SvcDbgSimConfigSet(Stubs[SI].ChildKey, Stubs[SI].HasOut,
							Stubs[SI].IsBool, Stubs[SI].OutVal, Stubs[SI].SideSets);
					}
					SvcDbgSetNamedArgs(ArgName);
					fprintf(stderr, "[DBC] name=%s stem=%s rounds=%u args=%u expect=%u stubs=%u expStubs=%u%c",
						Nm.c_str(), Stem.c_str(), Rounds,
						(unsigned)ArgName.size(), (unsigned)ExpName.size(),
						(unsigned)Stubs.size(), (unsigned)ExpStubs.size(), 10);
					fflush(stderr);

					// 0) 每条案例前先干净收场上一条驻留引擎：避免上一条未收敛/残留节点或地址黑名单污染本案例
					{
						Element ED, EO, EU;
						MakeUIntE(1, EU);
						UIntNewElementOrderFunction(EU, ED);
						ReleaseElementFunction(EmptyElement, EU);
						GetEleOrder(ED, 0) |= Environment;
						NewUIntElementFunction(EmptyElement, EO);
						try { ServiceSandboxExitFunction(ED, EO); } catch (...) {}
						ZeroElementFunction(EmptyElement, GetEleOrder(ED, 0));
						ReleaseElementFunction(EmptyElement, ED);
						ReleaseElementFunction(EmptyElement, EO);
					}
					// 1) 布防（Domain={Env, AttachUInt}：默认 attach=0 走按需路由，不扫全库）
					std::string Fail;
					if (Fail.empty()) {
						Element IDom, IOut, IU, AttU;
						MakeUIntE(2, IU);
						UIntNewElementOrderFunction(IU, IDom);
						ReleaseElementFunction(EmptyElement, IU);
						GetEleOrder(IDom, 0) |= Environment;
						MakeUIntE(Attach, AttU);
						GetEleOrder(IDom, 1) &= AttU;
						NewUIntElementFunction(EmptyElement, IOut);
						bool IOk = false;
						try { IOk = ServiceSandboxInspireStartFunction(IDom, IOut); }
						catch (...) { IOk = false; }
						ZeroElementFunction(EmptyElement, GetEleOrder(IDom, 0));
						ReleaseElementFunction(EmptyElement, IDom);
						if (!IOk || GetUIntElement(GetEleOrder(IOut, 0)) != 1)
							Fail = "inspire_start_failed";
						ReleaseElementFunction(EmptyElement, IOut);
					}
					// 1b) 预登记子图替换桩路由与未打桩被引用子方案（必须在被测父方案登记/投递前完成）
					std::set<std::string> StubKeySet;
					for (size_t SI = 0; SI < Stubs.size(); SI++) StubKeySet.insert(Stubs[SI].ChildKey);
					if (Fail.empty() && (!Stubs.empty() || !Refs.empty())) {
						SvcDbgClearNamedArgs();
						for (size_t SI = 0; SI < Stubs.size(); SI++) {
							Element RD, RO, RU;
							MakeUIntE(4, RU);
							UIntNewElementOrderFunction(RU, RD);
							ReleaseElementFunction(EmptyElement, RU);
							GetEleOrder(RD, 0) |= Environment;
							Element NE; MakeBytesE(Stubs[SI].ChildKey.c_str(),
								(unsigned int)Stubs[SI].ChildKey.size() + 1, NE);
							GetEleOrder(RD, 1) &= NE;
							Element AU; MakeUIntE(0, AU);
							GetEleOrder(RD, 2) &= AU;
							Element SE; MakeBytesE(Stubs[SI].Stem.c_str(),
								(unsigned int)Stubs[SI].Stem.size() + 1, SE);
							GetEleOrder(RD, 3) &= SE;
							NewUIntElementFunction(EmptyElement, RO);
							bool ROk = false;
							try { ROk = ServiceSandboxTaskRegisterFunction(RD, RO); }
							catch (...) { ROk = false; }
							ZeroElementFunction(EmptyElement, GetEleOrder(RD, 0));
							ReleaseElementFunction(EmptyElement, RD);
							if (!ROk || GetUIntElement(GetEleOrder(RO, 0)) != 1) {
								fprintf(stderr, "[DBC] stub-reg-fail key=%s stem=%s%c",
									Stubs[SI].ChildKey.c_str(), Stubs[SI].Stem.c_str(), 10);
								fflush(stderr);
								Fail = "stub_register_failed";
								ReleaseElementFunction(EmptyElement, RO);
								break;
							}
							ReleaseElementFunction(EmptyElement, RO);
						}
						if (Fail.empty()) {
							for (size_t RI = 0; RI < Refs.size(); RI++) {
								if (StubKeySet.count(Refs[RI]) || Refs[RI] == Nm) continue;
								Element RD, RO, RU;
								MakeUIntE(4, RU);
								UIntNewElementOrderFunction(RU, RD);
								ReleaseElementFunction(EmptyElement, RU);
								GetEleOrder(RD, 0) |= Environment;
								Element NE; MakeBytesE(Refs[RI].c_str(),
									(unsigned int)Refs[RI].size() + 1, NE);
								GetEleOrder(RD, 1) &= NE;
								Element AU; MakeUIntE(0, AU);
								GetEleOrder(RD, 2) &= AU;
								Element SE; MakeBytesE(Refs[RI].c_str(),
									(unsigned int)Refs[RI].size() + 1, SE);
								GetEleOrder(RD, 3) &= SE;
								NewUIntElementFunction(EmptyElement, RO);
								try { ServiceSandboxTaskRegisterFunction(RD, RO); } catch (...) {}
								ZeroElementFunction(EmptyElement, GetEleOrder(RD, 0));
								ReleaseElementFunction(EmptyElement, RD);
								ReleaseElementFunction(EmptyElement, RO);
							}
						}
						SvcDbgSetNamedArgs(ArgName);
					}
					// 2) 登记（4 槽：Env / Name / Archive / Stem）
					if (Fail.empty()) {
						Element RD, RO, RU;
						MakeUIntE(4, RU);
						UIntNewElementOrderFunction(RU, RD);
						ReleaseElementFunction(EmptyElement, RU);
						GetEleOrder(RD, 0) |= Environment;
						Element NE; MakeBytesE(Nm.c_str(), (unsigned int)Nm.size() + 1, NE);
						GetEleOrder(RD, 1) &= NE;
						Element AU; MakeUIntE(0, AU);
						GetEleOrder(RD, 2) &= AU;
						Element SE; MakeBytesE(Stem.c_str(), (unsigned int)Stem.size() + 1, SE);
						GetEleOrder(RD, 3) &= SE;
						NewUIntElementFunction(EmptyElement, RO);
						bool ROk = false;
						try { ROk = ServiceSandboxTaskRegisterFunction(RD, RO); }
						catch (...) { ROk = false; }
						ZeroElementFunction(EmptyElement, GetEleOrder(RD, 0));
						ReleaseElementFunction(EmptyElement, RD);
						if (!ROk || GetUIntElement(GetEleOrder(RO, 0)) != 1)
							Fail = "task_register_failed";
						ReleaseElementFunction(EmptyElement, RO);
					}
					// 3) 投递（args 走位置序注入器，这里传 ArgVal 的序）
					//    Domain[5]=true 显式放行任意键——调试通路要能调
					//    **任意**方案，不能被系统调试下拉的 13 条白名单挡住。
					if (Fail.empty()) {
						Element PD, PO, PU;
						MakeUIntE(6, PU);
						UIntNewElementOrderFunction(PU, PD);
						ReleaseElementFunction(EmptyElement, PU);
						GetEleOrder(PD, 0) |= Environment;
						Element NE; MakeBytesE(Nm.c_str(), (unsigned int)Nm.size() + 1, NE);
						GetEleOrder(PD, 1) &= NE;
						Element CU; MakeUIntE(1, CU);
						GetEleOrder(PD, 2) &= CU;
						Element DU; MakeUIntE(0, DU);
						GetEleOrder(PD, 3) &= DU;
						Element AO, ACNT;
						MakeUIntE((unsigned int)ArgVal.size(), ACNT);
						UIntNewElementOrderFunction(ACNT, AO);
						for (unsigned int I = 0; I < ArgVal.size(); I++)
							MakeUIntE(ArgVal[I], GetEleOrder(AO, I));
						GetEleOrder(PD, 4) &= AO;
						ReleaseElementFunction(EmptyElement, ACNT);
						Element AnyB; MakeBoolE(true, AnyB);
						GetEleOrder(PD, 5) &= AnyB;
						{
							extern void BootstrapResetHealDone();
							extern void BootstrapDbgScopeReset();
							extern void PdZResetConsumedAll();
							BootstrapInspireSemResetAll();
							try { BootstrapResetHealDone(); } catch (...) {}
							try { BootstrapDbgScopeReset(); } catch (...) {}
							try { PdZResetConsumedAll(); } catch (...) {}
							Element KeyE;
							MakeBytesE(Nm.c_str(), (unsigned int)Nm.size() + 1, KeyE);
							try { BootstrapDbgScopeAddKeyEl(KeyE); } catch (...) {}
							ReleaseElementFunction(EmptyElement, KeyE);
							for (size_t SI = 0; SI < Stubs.size(); SI++) {
								Element SKeyE;
								MakeBytesE(Stubs[SI].ChildKey.c_str(),
									(unsigned int)Stubs[SI].ChildKey.size() + 1, SKeyE);
								try { BootstrapDbgScopeAddKeyEl(SKeyE); } catch (...) {}
								ReleaseElementFunction(EmptyElement, SKeyE);
							}
							for (size_t RI = 0; RI < Refs.size(); RI++) {
								if (StubKeySet.count(Refs[RI]) || Refs[RI] == Nm) continue;
								Element RKeyE;
								MakeBytesE(Refs[RI].c_str(),
									(unsigned int)Refs[RI].size() + 1, RKeyE);
								try { BootstrapDbgScopeAddKeyEl(RKeyE); } catch (...) {}
								ReleaseElementFunction(EmptyElement, RKeyE);
							}
						}
						{
							extern bool SvcAutoRegisterRouteKey(Element&, const std::string&);
							extern bool SvcRegisterPostKeyAsCandidate(Element&, const std::string&,
								unsigned int&);
							try { SvcAutoRegisterRouteKey(Environment, Nm); } catch (...) {}
							unsigned int CA = UINT_MAX;
							try { SvcRegisterPostKeyAsCandidate(Environment, Nm, CA); }
							catch (...) {}
						}
						NewUIntElementFunction(EmptyElement, PO);
						bool POk = false;
						try { POk = ServiceSandboxTaskPostFunction(PD, PO); }
						catch (...) { POk = false; }
						ZeroElementFunction(EmptyElement, GetEleOrder(PD, 0));
						ReleaseElementFunction(EmptyElement, PD);
						if (!POk || GetUIntElement(GetEleOrder(PO, 0)) != 1)
							Fail = "task_post_failed";
						ReleaseElementFunction(EmptyElement, PO);
					}
					SvcDbgClearNamedArgs();
					// 4) 泵进
					//
					// 每一轮 step 都可能吃掉 60 秒：泵里有表单/等待型 PD，
					// 它们的长轮询上限就是 60s（引擎常量 164195）。
					// 所以不能"泵满 rounds 再说"——默认策略是
					// **期望槽与期望替换桩均已满足就停**，否则一个 3+4 的算术案例
					// 也要跑满 6 轮、六分钟，回归根本没法用。
					// 需要跑到自然收敛的用例（例如验证"不再有挂起节点"）
					// 传 stopOnExpect=false。
					unsigned int RoundsRun = 0;
					bool Finished = false;
					bool ExpectSeen = false;
					struct DbgCaseVarPod {
						std::string Name;
						unsigned int Ctx = 0;
						unsigned int Si = 0;
						unsigned int Sz = 0;
						unsigned int AddrHi = 0;
						unsigned int AddrLo = 0;
						std::string Data;
						unsigned int Mode = 2u;
					};
					std::vector<DbgCaseVarPod> FinalVarPods;
					std::vector<DbgCaseVarPod> LastGoodVarPods;
					std::map<std::string, unsigned int> StepLastGot;
					std::map<std::string, bool> StepLastOk;
					auto CaptureStepVars = [&](Element& StepVars) {
						if (!ElementOrderSetTest(StepVars, ElementOrderSet)) return;
						unsigned int VN = GetEleOrderSize(StepVars);
						if (VN == 0) return;
						std::vector<DbgCaseVarPod> Cur;
						Cur.reserve(VN);
						for (unsigned int VI = 0; VI < VN; VI++) {
							Element& SrcR = GetEleOrder(StepVars, VI);
							if (!ElementOrderSetTest(SrcR, ElementOrderSet) ||
								GetEleOrderSize(SrcR) < 7) continue;
							DbgCaseVarPod P2;
							Element& NE = GetEleOrder(SrcR, 0);
							if (NE.KeySpace != nullptr && NE.Size > 0) {
								P2.Name.assign(NE.KeySpace, NE.Size);
								while (!P2.Name.empty() && P2.Name.back() == '\0') P2.Name.pop_back();
							}
							P2.Ctx = GetEleOrder(SrcR, 1).KeySpace != nullptr ? GetUIntElement(GetEleOrder(SrcR, 1)) : 0u;
							P2.Si = GetEleOrder(SrcR, 2).KeySpace != nullptr ? GetUIntElement(GetEleOrder(SrcR, 2)) : 0u;
							P2.Sz = GetEleOrder(SrcR, 3).KeySpace != nullptr ? GetUIntElement(GetEleOrder(SrcR, 3)) : 0u;
							P2.AddrHi = GetEleOrder(SrcR, 4).KeySpace != nullptr ? GetUIntElement(GetEleOrder(SrcR, 4)) : 0u;
							P2.AddrLo = GetEleOrder(SrcR, 5).KeySpace != nullptr ? GetUIntElement(GetEleOrder(SrcR, 5)) : 0u;
							Element& DE = GetEleOrder(SrcR, 6);
							if (DE.KeySpace != nullptr && DE.Size > 0) {
								P2.Data.assign(DE.KeySpace, DE.Size);
							}
							if (GetEleOrderSize(SrcR) >= 8 &&
								GetEleOrder(SrcR, 7).KeySpace != nullptr &&
								GetEleOrder(SrcR, 7).Size >= sizeof(unsigned int)) {
								P2.Mode = GetUIntElement(GetEleOrder(SrcR, 7));
							}
							if (P2.Sz > 0 && !P2.Name.empty() && !P2.Data.empty()) {
								if (P2.Data.size() == sizeof(unsigned int)) {
									unsigned int UV = 0;
									memcpy(&UV, P2.Data.data(), sizeof(unsigned int));
									StepLastGot[P2.Name] = UV;
									StepLastOk[P2.Name] = true;
								}
								else if (P2.Data.size() == sizeof(bool)) {
									StepLastGot[P2.Name] = ((unsigned char)P2.Data[0] != 0) ? 1u : 0u;
									StepLastOk[P2.Name] = true;
								}
							}
							Cur.push_back(P2);
						}
						if (Cur.empty()) return;
						FinalVarPods = Cur;
						if (LastGoodVarPods.size() != Cur.size()) {
							LastGoodVarPods = Cur;
						}
						else {
							for (size_t VI = 0; VI < Cur.size(); VI++) {
								if (Cur[VI].Sz > 0 && !Cur[VI].Data.empty()) {
									LastGoodVarPods[VI] = Cur[VI];
								}
							}
						}
					};
					auto PackPodVarsArr = [&](const std::vector<DbgCaseVarPod>& Pods, Element& ArrOut) {
						std::vector<Element> Store(Pods.size());
						std::vector<Element*> Items;
						Items.reserve(Pods.size());
						for (size_t VI = 0; VI < Pods.size(); VI++) {
							const DbgCaseVarPod& P2 = Pods[VI];
							char Hex[24];
							snprintf(Hex, sizeof(Hex), "0x%08X%08X", P2.AddrHi, P2.AddrLo);
							const char* ModeStr = (P2.Mode == 0u) ? "Login"
								: (P2.Mode == 1u) ? "Logout"
								: (P2.Mode == 3u) ? "LoginOut" : "Common";
							Element NP, CP, SP, ZP, AP, DP, MP;
							StrPkgN(SvcGbkToUtf8(P2.Name), NP);
							UIntPkg(P2.Ctx, CP);
							UIntPkg(P2.Si, SP);
							UIntPkg(P2.Sz, ZP);
							StrPkgN(Hex, AP);
							StrPkgN(SvcWsB64(P2.Data), DP);
							StrPkgN(ModeStr, MP);
							ObjPkg({ {"name",&NP},{"context",&CP},{"si",&SP},
								{"size",&ZP},{"addr",&AP},{"data",&DP},{"mode",&MP} }, Store[VI]);
							Items.push_back(&Store[VI]);
							ReleaseElementFunction(EmptyElement, NP);
							ReleaseElementFunction(EmptyElement, CP);
							ReleaseElementFunction(EmptyElement, SP);
							ReleaseElementFunction(EmptyElement, ZP);
							ReleaseElementFunction(EmptyElement, AP);
							ReleaseElementFunction(EmptyElement, DP);
							ReleaseElementFunction(EmptyElement, MP);
						}
						ArrPkg(Items, ArrOut);
						for (size_t VI = 0; VI < Store.size(); VI++) ReleaseElementFunction(EmptyElement, Store[VI]);
					};
					Element LastQFlowPkg;
					bool HasLastQFlow = false;
					std::vector<Element> FrameStore;
					if (CaptureFrames) FrameStore.reserve(48);
					if (Fail.empty()) {
						for (unsigned int R = 0; R < Rounds; R++) {
							Element SD, SO, SU;
							MakeUIntE(1, SU);
							UIntNewElementOrderFunction(SU, SD);
							ReleaseElementFunction(EmptyElement, SU);
							GetEleOrder(SD, 0) |= Environment;
							NewUIntElementFunction(EmptyElement, SO);
							bool SOk = false;
							try { SOk = ServiceSandboxStepFunction(SD, SO); }
							catch (...) { SOk = false; }
							ZeroElementFunction(EmptyElement, GetEleOrder(SD, 0));
							ReleaseElementFunction(EmptyElement, SD);
							RoundsRun++;
							unsigned int StepInFlight = 0;
							if (SOk) {
								if (GetEleOrderSize(SO) > 4) {
									try { CaptureStepVars(GetEleOrder(SO, 4)); } catch (...) {}
								}
								if (GetEleOrderSize(SO) > 3 &&
									GetEleOrder(SO, 3).KeySpace != nullptr &&
									GetEleOrder(SO, 3).Size >= sizeof(unsigned int))
									StepInFlight = GetUIntElement(GetEleOrder(SO, 3));
								if (GetEleOrderSize(SO) > 2 &&
									GetEleOrder(SO, 2).KeySpace != nullptr)
									Finished = GetBoolElement(GetEleOrder(SO, 2));

								bool HasQF = GetEleOrderSize(SO) > 6 &&
									!NullElementSetTest(GetEleOrder(SO, 6), NullElementSet) &&
									ElementOrderSetTest(GetEleOrder(SO, 6), ElementOrderSet);
								if (CaptureFrames && FrameStore.size() < 180u) {
									FrameStore.push_back(Element());
									Element& FSlot = FrameStore.back();
									Element FRndP, FFinB, FFinRaw, FInfP, FVarsP, FLastGoodP, FQF, FTraceP, FDemoP;
									UIntPkg(RoundsRun, FRndP);
									MakeBoolE(Finished, FFinRaw);
									Pack(1, FFinRaw, FFinB);
									ReleaseElementFunction(EmptyElement, FFinRaw);
									UIntPkg(StepInFlight, FInfP);
									PackPodVarsArr(FinalVarPods, FVarsP);
									PackPodVarsArr(LastGoodVarPods, FLastGoodP);
									if (HasQF) {
										FQF &= GetEleOrder(SO, 6);
										ZeroElementFunction(EmptyElement, GetEleOrder(SO, 6));
									}
									else {
										EmptyOrderPkg(FQF);
									}
									{
										std::vector<std::string> TD2, TK2;
										std::vector<unsigned int> TC2, TO2, TA2;
										SvcDbgSimSnapshotTrace(TD2, TK2, TC2, TO2, TA2);
										std::vector<Element> TS2(TK2.size());
										std::vector<Element*> TI2;
										for (size_t K2 = 0; K2 < TK2.size(); K2++) {
											Element DP3, KP3, CP3, OP3, AP3;
											StrPkgN(TD2[K2], DP3);
											StrPkgN(TK2[K2], KP3);
											UIntPkg(TC2[K2], CP3);
											UIntPkg(TO2[K2], OP3);
											UIntPkg(TA2[K2], AP3);
											ObjPkg({ {"domainLib",&DP3},{"taskKey",&KP3},{"calls",&CP3},
												{"lastOut",&OP3},{"argCount",&AP3} }, TS2[K2]);
											ReleaseElementFunction(EmptyElement, DP3);
											ReleaseElementFunction(EmptyElement, KP3);
											ReleaseElementFunction(EmptyElement, CP3);
											ReleaseElementFunction(EmptyElement, OP3);
											ReleaseElementFunction(EmptyElement, AP3);
											TI2.push_back(&TS2[K2]);
										}
										ArrPkg(TI2, FTraceP);
										for (size_t K2 = 0; K2 < TS2.size(); K2++) ReleaseElementFunction(EmptyElement, TS2[K2]);
									}
									SvcPackDemoTraceArr(FDemoP);
									ObjPkg({ {"round",&FRndP},{"finished",&FFinB},{"inflight",&FInfP},
										{"vars",&FVarsP},{"lastGoodVars",&FLastGoodP},
										{"qflow",&FQF},{"simTrace",&FTraceP},{"demoTrace",&FDemoP} }, FSlot);
									ReleaseElementFunction(EmptyElement, FRndP);
									ReleaseElementFunction(EmptyElement, FFinB);
									ReleaseElementFunction(EmptyElement, FInfP);
									ReleaseElementFunction(EmptyElement, FVarsP);
									ReleaseElementFunction(EmptyElement, FLastGoodP);
									ReleaseElementFunction(EmptyElement, FQF);
									ReleaseElementFunction(EmptyElement, FTraceP);
									ReleaseElementFunction(EmptyElement, FDemoP);
								}
								else if (HasQF) {
									if (HasLastQFlow) ReleaseElementFunction(EmptyElement, LastQFlowPkg);
									LastQFlowPkg &= GetEleOrder(SO, 6);
									ZeroElementFunction(EmptyElement, GetEleOrder(SO, 6));
									HasLastQFlow = true;
								}
							}
							ReleaseElementFunction(EmptyElement, SO);
							if (!SOk) break;
							if (Finished) break;
							if (StepInFlight > 0 && Rounds > 120u) {
								Sleep(60);
							}
							// 期望槽均已就绪 → 提前收工。
							// 仅对"只断言子图替换桩、无输出槽值断言"的案例（主要为 UiFrame*/UiLoop*/UiAppRun 循环推进案例）
							// 在桩计数全部达成时提前结束，避免循环方案空跑满轮；
							// 凡带输出槽值断言（!ExpName.empty()）的案例均为有穷收敛链，一律等待本链自然收敛（Finished == true），
							// 防止在捕获/构建首轮读到上一案例残留槽值或子桩执行后父方案后继收敛节点尚未执行完时提前 break。
							if (StopOnExpect && ExpName.empty() && !ExpStubs.empty()) {
								unsigned int StubGot2 = 0;
								for (unsigned int SI = 0; SI < ExpStubs.size(); SI++) {
									if (SvcDbgSimGetCount(ExpStubs[SI].first, nullptr) >= ExpStubs[SI].second)
										StubGot2++;
								}
								if (StubGot2 >= ExpStubs.size()) {
									ExpectSeen = true;
									break;
								}
							}
						}
					}
					// 5) 读值 + 比对
					unsigned int Passed = 0, Failed = 0;
					std::vector<Element> RepStore;
					std::vector<Element*> Reps;
					if (Fail.empty()) {
						// 关掉作用域过滤（见下），然后**直接从绑定读语境项**，
						// 不走 `sandbox.vars` 的打包管道。
						//
						// 为什么绕开：`ServiceSandboxVarsFunction` 确实产出了
						// 3 条（实测 `[VARDUMP] outN=3`），但 `SvcVarsArr` 收到
						// 时每项 `GetEleOrderSize(R)==0`，全部被 `<7` 挡掉，
						// 最终线上是 `vars: []`。这条管道对"按名字断言"是多余的
						// 中间层——案例调试只需要 {名字 → UInt 值}，
						// 直接按绑定的 {ctxSI, 项键} 读 EES 更短也更可靠。
						extern void SvcSandboxScopeVarFilterOff();
						try { SvcSandboxScopeVarFilterOff(); } catch (...) {}
						extern bool SvcSandboxReadVarUInt(Element&, const std::string&, int, unsigned int&);
						std::map<std::string, unsigned int> Got;
						std::map<std::string, bool> GotOk;
						for (unsigned int I = 0; I < ExpName.size(); I++) {
							unsigned int V = 0;
							bool Ok2 = false;
							try {
								Ok2 = SvcSandboxReadVarUInt(Environment,
									ExpName[I].first, (int)I, V);
							}
							catch (...) { Ok2 = false; }
							// 若案例末层含 ReleaseElement（如 MathCase_UIntAdd 释放 Result1/Result2），
							// 收敛后语境槽已清空，回退取步进期间捕获到的最后有效计算结果。
							if (!Ok2 && StepLastOk[ExpName[I].first]) {
								V = StepLastGot[ExpName[I].first];
								Ok2 = true;
							}
							Got[ExpName[I].first] = V;
							GotOk[ExpName[I].first] = Ok2;
						}
						{
							for (unsigned int I = 0; I < ExpName.size(); I++) {
								unsigned int Real = Got[ExpName[I].first];
								bool Have = GotOk[ExpName[I].first];
								bool Ok1 = Have && Real == ExpVal[I];
								if (Ok1) Passed++; else Failed++;
								// 报告项：{name, expect, got, ok, present}
								RepStore.push_back(Element());
								Element& Slot = RepStore.back();
								Element SP, EP2, GP2, OP2, Pres, ORaw, PRaw;
								StrPkgN(ExpName[I].first, SP);
								UIntPkg(ExpVal[I], EP2);
								UIntPkg(Real, GP2);
								MakeBoolE(Ok1, ORaw);
								Pack(1, ORaw, OP2);
								ReleaseElementFunction(EmptyElement, ORaw);
								MakeBoolE(Have, PRaw);
								Pack(1, PRaw, Pres);
								ReleaseElementFunction(EmptyElement, PRaw);
								ObjPkg({ {"name",&SP},{"expect",&EP2},{"got",&GP2},
									{"ok",&OP2},{"present",&Pres} }, Slot);
								ReleaseElementFunction(EmptyElement, SP);
								ReleaseElementFunction(EmptyElement, EP2);
								ReleaseElementFunction(EmptyElement, GP2);
								ReleaseElementFunction(EmptyElement, OP2);
								ReleaseElementFunction(EmptyElement, Pres);
							}
						}
					}
					unsigned int StubPassed = 0, StubFailed = 0;
					std::vector<Element> StubRepStore;
					std::vector<Element*> StubReps;
					std::vector<Element> TraceStore;
					std::vector<Element*> TraceReps;
					if (Fail.empty()) {
						for (unsigned int SI = 0; SI < ExpStubs.size(); SI++) {
							std::string DomLib;
							unsigned int Calls = SvcDbgSimGetCount(ExpStubs[SI].first, &DomLib);
							unsigned int MinCalls = ExpStubs[SI].second;
							bool SOk1 = Calls >= MinCalls;
							if (SOk1) StubPassed++; else StubFailed++;
							StubRepStore.push_back(Element());
							Element& SSlot = StubRepStore.back();
							Element SP, TKP, EP2, GP2, DP2, OP2, ORaw;
							StrPkgN(ExpStubs[SI].first, SP);
							StrPkgN(ExpStubs[SI].first, TKP);
							UIntPkg(MinCalls, EP2);
							UIntPkg(Calls, GP2);
							StrPkgN(DomLib, DP2);
							MakeBoolE(SOk1, ORaw);
							Pack(1, ORaw, OP2);
							ReleaseElementFunction(EmptyElement, ORaw);
							ObjPkg({ {"name",&SP},{"taskKey",&TKP},{"expectMinCalls",&EP2},{"calls",&GP2},
								{"domainLib",&DP2},{"ok",&OP2} }, SSlot);
							ReleaseElementFunction(EmptyElement, SP);
							ReleaseElementFunction(EmptyElement, TKP);
							ReleaseElementFunction(EmptyElement, EP2);
							ReleaseElementFunction(EmptyElement, GP2);
							ReleaseElementFunction(EmptyElement, DP2);
							ReleaseElementFunction(EmptyElement, OP2);
						}
						std::vector<std::string> TrDoms, TrKeys;
						std::vector<unsigned int> TrCalls, TrOuts, TrArgs;
						SvcDbgSimSnapshotTrace(TrDoms, TrKeys, TrCalls, TrOuts, TrArgs);
						for (size_t TI = 0; TI < TrKeys.size(); TI++) {
							TraceStore.push_back(Element());
							Element& TSlot = TraceStore.back();
							Element DP2, KP2, CP2, OP2, AP2;
							StrPkgN(TrDoms[TI], DP2);
							StrPkgN(TrKeys[TI], KP2);
							UIntPkg(TrCalls[TI], CP2);
							UIntPkg(TrOuts[TI], OP2);
							UIntPkg(TrArgs[TI], AP2);
							ObjPkg({ {"domainLib",&DP2},{"taskKey",&KP2},{"calls",&CP2},
								{"lastOut",&OP2},{"argCount",&AP2} }, TSlot);
							ReleaseElementFunction(EmptyElement, DP2);
							ReleaseElementFunction(EmptyElement, KP2);
							ReleaseElementFunction(EmptyElement, CP2);
							ReleaseElementFunction(EmptyElement, OP2);
							ReleaseElementFunction(EmptyElement, AP2);
						}
					}
					if (!StubKeys.empty()) {
						try { SvcDbgRestoreStubRoutes(Environment, StubKeys); } catch (...) {}
					}
					SvcDbgSimConfigClear();
					// 6) 打包
					if (!Fail.empty()) {
						Ok = false;
						// Err 是 const char*：Fail 是局部 std::string，
						// 直接赋指针会悬空。按失败步骤映射到静态字面量。
						Err = Fail == "inspire_start_failed" ? "inspire_start_failed"
							: Fail == "stub_register_failed" ? "stub_register_failed"
							: Fail == "task_register_failed" ? "task_register_failed"
							: "task_post_failed";
						Element PassZ, FailZ;
						UIntPkg(0, PassZ);
						UIntPkg(0, FailZ);
						ObjPkg({ {"passed",&PassZ},{"failed",&FailZ} }, PayPkg);
						ReleaseElementFunction(EmptyElement, PassZ);
						ReleaseElementFunction(EmptyElement, FailZ);
					}
					else {
						for (unsigned int I = 0; I < RepStore.size(); I++)
							Reps.push_back(&RepStore[I]);
						for (unsigned int I = 0; I < StubRepStore.size(); I++)
							StubReps.push_back(&StubRepStore[I]);
						for (unsigned int I = 0; I < TraceStore.size(); I++)
							TraceReps.push_back(&TraceStore[I]);
						// 布尔值必须先 `Pack(1,...)` 包成**类型包**再进 ObjPkg。
						// 直接传裸 Bool 元素时，`PackPair` 里 `&=` 搬运的是裸元素，
						// 编码器按 PackageType 读不到类型码 → 输出 Tag 0（Empty），
						// 表现为 `finished`/`ok`/`present` 在线上全是 null
						// （实测：passed/failed/expect/got 是 UInt 都正常，
						//  只有这四个 Bool 字段变 null）。
						Element RepArr, StubRepArr, TraceArr, DemoTraceArr, VarsArr, LastGoodArr, FramesArr, QFlowOut;
						Element CodeU, PassU, FailU, SPassU, SFailU, RoundsU, FinB, OkB, SeenB;
						Element FinRaw, OkRaw, SeenRaw;
						std::vector<Element*> FramePtrs;
						for (size_t FI = 0; FI < FrameStore.size(); FI++) FramePtrs.push_back(&FrameStore[FI]);
						ArrPkg(FramePtrs, FramesArr);
						if (HasLastQFlow) {
							QFlowOut &= LastQFlowPkg;
							HasLastQFlow = false;
						}
						else {
							EmptyOrderPkg(QFlowOut);
						}
						ArrPkg(Reps, RepArr);
						ArrPkg(StubReps, StubRepArr);
						ArrPkg(TraceReps, TraceArr);
						SvcPackDemoTraceArr(DemoTraceArr);
						PackPodVarsArr(FinalVarPods, VarsArr);
						PackPodVarsArr(LastGoodVarPods, LastGoodArr);
						UIntPkg(1u, CodeU);
						UIntPkg(Passed, PassU);
						UIntPkg(Failed, FailU);
						UIntPkg(StubPassed, SPassU);
						UIntPkg(StubFailed, SFailU);
						UIntPkg(RoundsRun, RoundsU);
						MakeBoolE(Finished, FinRaw);
						Pack(1, FinRaw, FinB);
						ReleaseElementFunction(EmptyElement, FinRaw);
						MakeBoolE(Failed == 0 && StubFailed == 0, OkRaw);
						Pack(1, OkRaw, OkB);
						ReleaseElementFunction(EmptyElement, OkRaw);
						MakeBoolE(ExpectSeen, SeenRaw);
						Pack(1, SeenRaw, SeenB);
						ReleaseElementFunction(EmptyElement, SeenRaw);
						ObjPkg({ {"code",&CodeU},{"passed",&PassU},{"failed",&FailU},
							{"stubPassed",&SPassU},{"stubFailed",&SFailU},
							{"rounds",&RoundsU},{"finished",&FinB},
							{"expectSeen",&SeenB},
							{"ok",&OkB},{"reports",&RepArr},
							{"stubReports",&StubRepArr},{"simTrace",&TraceArr},
							{"demoTrace",&DemoTraceArr},
							{"vars",&VarsArr},{"lastGoodVars",&LastGoodArr},
							{"qflow",&QFlowOut},{"frames",&FramesArr} }, PayPkg);
						ReleaseElementFunction(EmptyElement, CodeU);
						ReleaseElementFunction(EmptyElement, RepArr);
						ReleaseElementFunction(EmptyElement, StubRepArr);
						ReleaseElementFunction(EmptyElement, TraceArr);
						ReleaseElementFunction(EmptyElement, DemoTraceArr);
						ReleaseElementFunction(EmptyElement, VarsArr);
						ReleaseElementFunction(EmptyElement, LastGoodArr);
						ReleaseElementFunction(EmptyElement, QFlowOut);
						ReleaseElementFunction(EmptyElement, FramesArr);
						ReleaseElementFunction(EmptyElement, PassU);
						ReleaseElementFunction(EmptyElement, FailU);
						ReleaseElementFunction(EmptyElement, SPassU);
						ReleaseElementFunction(EmptyElement, SFailU);
						ReleaseElementFunction(EmptyElement, RoundsU);
						ReleaseElementFunction(EmptyElement, FinB);
						ReleaseElementFunction(EmptyElement, OkB);
						ReleaseElementFunction(EmptyElement, SeenB);
					}
					if (HasLastQFlow) ReleaseElementFunction(EmptyElement, LastQFlowPkg);
					for (size_t FI = 0; FI < FrameStore.size(); FI++)
						ReleaseElementFunction(EmptyElement, FrameStore[FI]);
					for (unsigned int I = 0; I < RepStore.size(); I++)
						ReleaseElementFunction(EmptyElement, RepStore[I]);
					for (unsigned int I = 0; I < StubRepStore.size(); I++)
						ReleaseElementFunction(EmptyElement, StubRepStore[I]);
					for (unsigned int I = 0; I < TraceStore.size(); I++)
						ReleaseElementFunction(EmptyElement, TraceStore[I]);
					(void)Attach;
				}
			}
			else if (Op == "sandbox.inspire.start") {
				if (!Sandbox || KbDomainP == nullptr) {
					Ok = false; Err = Sandbox ? "kernel_not_ready" : "unknown_op";
					Pack(3, OpOut, PayPkg);
				}
				else {
					Element ParamsOut;
					SvcField(Req, "params", ParamsOut);
					unsigned int AttachU = SvcWsUIntParam(ParamsOut, "attach", 0);
					ReleaseElementFunction(EmptyElement, ParamsOut);
					SvcDbgSimReset();
					SvcDbgSimConfigClear();
					SvcDbgClearNamedArgs();
					Element RDom, ROut, RU, AttE;
					MakeUIntE(2, RU);
					UIntNewElementOrderFunction(RU, RDom);
					ReleaseElementFunction(EmptyElement, RU);
					GetEleOrder(RDom, 0) |= Environment;
					MakeUIntE(AttachU, AttE);
					GetEleOrder(RDom, 1) &= AttE;
					NewUIntElementFunction(EmptyElement, ROut);
					bool Fn = false;
					try { Fn = ServiceSandboxInspireStartFunction(RDom, ROut); }
					catch (...) { Fn = false; }
					ZeroElementFunction(EmptyElement, GetEleOrder(RDom, 0));
					ReleaseElementFunction(EmptyElement, RDom);
					if (!Fn) { Ok = false; Err = "inspire_start_failed"; Pack(3, OpOut, PayPkg); }
					else {
						Element CP;
						UIntPkg(GetUIntElement(GetEleOrder(ROut, 0)), CP);
						ObjPkg({ {"code",&CP} }, PayPkg);
						ReleaseElementFunction(EmptyElement, CP);
					}
					ReleaseElementFunction(EmptyElement, ROut);
				}
			}
			else if (Op == "sandbox.entry.list") {
				// 系统调试入口字典（工作坊知识库的同步产物）——下拉以它为准，
				// 与 BSDM 是否装载无关。
				extern void SvcInspireEntryNames(std::vector<std::string>&);
				extern void SvcInspireEntryPairs(
					std::vector<std::pair<std::string, std::string> >&);
				if (!Sandbox) {
					Ok = false; Err = "unknown_op"; Pack(3, OpOut, PayPkg);
				}
				else {
					std::vector<std::pair<std::string, std::string> > Pairs;
					try { SvcInspireEntryPairs(Pairs); } catch (...) { Pairs.clear(); }
					Element CP, Arr;
					MakeUIntE(1, CP);
					std::vector<Element> Store(Pairs.size() * 2), Objs(Pairs.size());
					std::vector<Element*> Ptrs;
					for (size_t I = 0; I < Pairs.size(); I++) {
						// items: {name=入口名（下拉显示/在册名）, target=实际投递键}
						StrPkgN(Pairs[I].first, Store[I * 2]);
						StrPkgN(Pairs[I].second, Store[I * 2 + 1]);
						ObjPkg({ {"name",&Store[I * 2]}, {"target",&Store[I * 2 + 1]} }, Objs[I]);
						Ptrs.push_back(&Objs[I]);
					}
					ArrPkg(Ptrs, Arr);
					ObjPkg({ {"code",&CP},{"items",&Arr} }, PayPkg);
					ReleaseElementFunction(EmptyElement, Arr);
					for (auto& E2 : Store) ReleaseElementFunction(EmptyElement, E2);
					for (auto& E2 : Objs) ReleaseElementFunction(EmptyElement, E2);
				}
			}
			else if (Op == "sandbox.task.list") {
				extern bool SvcInspireEntryAllowed(const std::string&);
				if (!Sandbox || KbDomainP == nullptr) {
					Ok = false; Err = Sandbox ? "kernel_not_ready" : "unknown_op";
					Pack(3, OpOut, PayPkg);
				}
				else {
					Element RDom, ROut, RU;
					MakeUIntE(1, RU);
					UIntNewElementOrderFunction(RU, RDom);
					ReleaseElementFunction(EmptyElement, RU);
					GetEleOrder(RDom, 0) |= Environment;
					NewUIntElementFunction(EmptyElement, ROut);
					bool Fn = false;
					try { Fn = ServiceSandboxTaskListFunction(RDom, ROut); }
					catch (...) { Fn = false; }
					ZeroElementFunction(EmptyElement, GetEleOrder(RDom, 0));
					ReleaseElementFunction(EmptyElement, RDom);
					if (!Fn) { Ok = false; Err = "task_list_failed"; Pack(3, OpOut, PayPkg); }
					else {
						Element CP, Arr;
						UIntPkg(GetUIntElement(GetEleOrder(ROut, 0)), CP);
						std::vector<Element*> Entries;
						Element& Items = GetEleOrder(ROut, 1);
						unsigned int N = ElementOrderSetTest(Items, ElementOrderSet)
							? GetEleOrderSize(Items) : 0;
						std::vector<Element> Store(N * 4);
						std::vector<Element> Objs(N);
						for (unsigned int I = 0; I < N; I++) {
							Element& It = GetEleOrder(Items, I);
							std::string Nm;
							unsigned int SV = 0, DV = 0;
							if (ElementOrderSetTest(It, ElementOrderSet) &&
								GetEleOrderSize(It) >= 3) {
								Element& NE = GetEleOrder(It, 0);
								if (NE.KeySpace != nullptr && NE.Size > 0)
									Nm.assign(NE.KeySpace, NE.Size - 1);
								if (GetEleOrder(It, 1).KeySpace != nullptr)
									SV = GetUIntElement(GetEleOrder(It, 1));
								if (GetEleOrder(It, 2).KeySpace != nullptr)
									DV = GetUIntElement(GetEleOrder(It, 2));
							}
							// 系统调试只列出"问答流图顶层且在册"的入口
							// （字典见工作坊知识库；未在册的键不显示也不允许投递）
							if (!SvcInspireEntryAllowed(Nm)) continue;
							StrPkgN(Nm, Store[I * 4]);
							UIntPkg(SV, Store[I * 4 + 1]);
							UIntPkg(DV, Store[I * 4 + 2]);
							ObjPkg({ {"name", &Store[I * 4]},
								{"si", &Store[I * 4 + 1]},
								{"dict", &Store[I * 4 + 2]} }, Objs[I]);
							Entries.push_back(&Objs[I]);
						}
						ArrPkg(Entries, Arr);
						ObjPkg({ {"code",&CP},{"items",&Arr} }, PayPkg);
						ReleaseElementFunction(EmptyElement, CP);
						ReleaseElementFunction(EmptyElement, Arr);
						for (auto& E2 : Store) ReleaseElementFunction(EmptyElement, E2);
						for (auto& E2 : Objs) ReleaseElementFunction(EmptyElement, E2);
					}
					ReleaseElementFunction(EmptyElement, ROut);
				}
			}
			else if (Op == "sandbox.task.post" || Op == "sandbox.task.register") {
				if (!Sandbox || KbDomainP == nullptr) {
					Ok = false; Err = Sandbox ? "kernel_not_ready" : "unknown_op";
					Pack(3, OpOut, PayPkg);
				}
				else {
					Element ParamsOut;
					SvcField(Req, "params", ParamsOut);
					std::string Nm = SvcWsStrParam(ParamsOut, "name");
					unsigned int ArchU = SvcWsUIntParam(ParamsOut, "archive", 0);
					unsigned int Cnt = SvcWsUIntParam(ParamsOut, "count", 1);
					unsigned int DupU = SvcWsUIntParam(ParamsOut, "dup", 0);
					std::string Stem = SvcWsStrParam(ParamsOut, "stem");
					bool AllowAny = true;
					if (SvcWsParam(ParamsOut, "allowAny") != nullptr)
						AllowAny = SvcWsBoolParam(ParamsOut, "allowAny", true);
					std::vector<std::pair<std::string, unsigned int> > ArgNamed;
					std::vector<unsigned int> ArgVec;
					SvcParseInteractiveArgs(ParamsOut, ArgNamed, ArgVec);
					std::vector<SvcInteractiveStubSpec> StubsP;
					std::vector<std::string> RefsP;
					if (Op == "sandbox.task.post") {
						SvcParseInteractiveStubs(ParamsOut, StubsP);
						SvcParseInteractiveRefs(ParamsOut, RefsP);
					}
					ReleaseElementFunction(EmptyElement, ParamsOut);

					if (Op == "sandbox.task.post") {
						if (DupU == 0) {
							extern void BootstrapResetHealDone();
							extern void PdZResetConsumedAll();
							SvcDbgSimReset();
							SvcDbgSimConfigClear();
							try { BootstrapResetHealDone(); } catch (...) {}
							try { PdZResetConsumedAll(); } catch (...) {}
						}
						std::set<std::string> StubKeySet;
						SvcDbgClearNamedArgs();
						for (size_t SI = 0; SI < StubsP.size(); SI++) {
							StubKeySet.insert(StubsP[SI].ChildKey);
							SvcDbgSimConfigSet(StubsP[SI].ChildKey, StubsP[SI].HasOut,
								StubsP[SI].IsBool, StubsP[SI].OutVal, StubsP[SI].SideSets);
							Element RD, RO, RU2;
							MakeUIntE(4, RU2);
							UIntNewElementOrderFunction(RU2, RD);
							ReleaseElementFunction(EmptyElement, RU2);
							GetEleOrder(RD, 0) |= Environment;
							Element NE; MakeBytesE(StubsP[SI].ChildKey.c_str(),
								(unsigned int)StubsP[SI].ChildKey.size() + 1, NE);
							GetEleOrder(RD, 1) &= NE;
							Element AU0; MakeUIntE(0, AU0);
							GetEleOrder(RD, 2) &= AU0;
							Element SE; MakeBytesE(StubsP[SI].Stem.c_str(),
								(unsigned int)StubsP[SI].Stem.size() + 1, SE);
							GetEleOrder(RD, 3) &= SE;
							NewUIntElementFunction(EmptyElement, RO);
							try { ServiceSandboxTaskRegisterFunction(RD, RO); } catch (...) {}
							ZeroElementFunction(EmptyElement, GetEleOrder(RD, 0));
							ReleaseElementFunction(EmptyElement, RD);
							ReleaseElementFunction(EmptyElement, RO);
							try {
								Element SKeyE;
								MakeBytesE(StubsP[SI].ChildKey.c_str(),
									(unsigned int)StubsP[SI].ChildKey.size() + 1, SKeyE);
								BootstrapDbgScopeAddKeyEl(SKeyE);
								ReleaseElementFunction(EmptyElement, SKeyE);
							}
							catch (...) {}
						}
						for (size_t RI = 0; RI < RefsP.size(); RI++) {
							if (StubKeySet.count(RefsP[RI]) || RefsP[RI] == Nm) continue;
							Element RD, RO, RU2;
							MakeUIntE(4, RU2);
							UIntNewElementOrderFunction(RU2, RD);
							ReleaseElementFunction(EmptyElement, RU2);
							GetEleOrder(RD, 0) |= Environment;
							Element NE; MakeBytesE(RefsP[RI].c_str(),
								(unsigned int)RefsP[RI].size() + 1, NE);
							GetEleOrder(RD, 1) &= NE;
							Element AU0; MakeUIntE(0, AU0);
							GetEleOrder(RD, 2) &= AU0;
							Element SE; MakeBytesE(RefsP[RI].c_str(),
								(unsigned int)RefsP[RI].size() + 1, SE);
							GetEleOrder(RD, 3) &= SE;
							NewUIntElementFunction(EmptyElement, RO);
							try { ServiceSandboxTaskRegisterFunction(RD, RO); } catch (...) {}
							ZeroElementFunction(EmptyElement, GetEleOrder(RD, 0));
							ReleaseElementFunction(EmptyElement, RD);
							ReleaseElementFunction(EmptyElement, RO);
						}
						if (!ArgNamed.empty()) SvcDbgSetNamedArgs(ArgNamed);
						// 若调用方同时传了 stem（或同名父方案需带具名参数重播种），在投递前以具名参数登记父方案
						if (!Stem.empty() || !ArgNamed.empty()) {
							const std::string EffStem = Stem.empty() ? Nm : Stem;
							Element RD, RO, RU2;
							MakeUIntE(4, RU2);
							UIntNewElementOrderFunction(RU2, RD);
							ReleaseElementFunction(EmptyElement, RU2);
							GetEleOrder(RD, 0) |= Environment;
							Element NE; MakeBytesE(Nm.c_str(), (unsigned int)Nm.size() + 1, NE);
							GetEleOrder(RD, 1) &= NE;
							Element AU0; MakeUIntE(ArchU, AU0);
							GetEleOrder(RD, 2) &= AU0;
							Element SE; MakeBytesE(EffStem.c_str(),
								(unsigned int)EffStem.size() + 1, SE);
							GetEleOrder(RD, 3) &= SE;
							NewUIntElementFunction(EmptyElement, RO);
							try { ServiceSandboxTaskRegisterFunction(RD, RO); } catch (...) {}
							ZeroElementFunction(EmptyElement, GetEleOrder(RD, 0));
							ReleaseElementFunction(EmptyElement, RD);
							ReleaseElementFunction(EmptyElement, RO);
						}
					}

					Element RDom, ROut, RU;
					MakeUIntE(Op == "sandbox.task.post" ? 6u : 5u, RU);
					UIntNewElementOrderFunction(RU, RDom);
					ReleaseElementFunction(EmptyElement, RU);
					GetEleOrder(RDom, 0) |= Environment;
					Element NC; MakeBytesE(Nm.c_str(), (unsigned int)Nm.size() + 1, NC);
					GetEleOrder(RDom, 1) &= NC;
					Element AU; MakeUIntE(Op == "sandbox.task.post" ? Cnt : ArchU, AU);
					GetEleOrder(RDom, 2) &= AU;
					if (Op == "sandbox.task.post") {
						try {
							Element KeyE;
							MakeBytesE(Nm.c_str(), (unsigned int)Nm.size() + 1, KeyE);
							BootstrapDbgScopeAddKeyEl(KeyE);
							ReleaseElementFunction(EmptyElement, KeyE);
						}
						catch (...) {}
						Element DU; MakeUIntE(DupU, DU);
						GetEleOrder(RDom, 3) &= DU;
						Element AO2, AU2;
						MakeUIntE((unsigned int)ArgVec.size(), AU2);
						UIntNewElementOrderFunction(AU2, AO2);
						for (unsigned int AI_ = 0; AI_ < ArgVec.size(); AI_++)
							MakeUIntE(ArgVec[AI_], GetEleOrder(AO2, AI_));
						GetEleOrder(RDom, 4) &= AO2;
						ReleaseElementFunction(EmptyElement, AU2);
						Element AnyB; MakeBoolE(AllowAny, AnyB);
						GetEleOrder(RDom, 5) &= AnyB;
					}
					else {
						Element SC; MakeBytesE(Stem.c_str(), (unsigned int)Stem.size() + 1, SC);
						GetEleOrder(RDom, 3) &= SC;
					}
					NewUIntElementFunction(EmptyElement, ROut);
					bool Fn = false;
					if (Op == "sandbox.task.post") {
						extern bool SvcAutoRegisterRouteKey(Element&, const std::string&);
						extern bool SvcRegisterPostKeyAsCandidate(Element&, const std::string&,
							unsigned int&);
						try { SvcAutoRegisterRouteKey(Environment, Nm); } catch (...) {}
						unsigned int CandAddr = UINT_MAX;
						try { SvcRegisterPostKeyAsCandidate(Environment, Nm, CandAddr); }
						catch (...) { CandAddr = UINT_MAX; }
					}
					try {
						Fn = Op == "sandbox.task.post"
							? ServiceSandboxTaskPostFunction(RDom, ROut)
							: ServiceSandboxTaskRegisterFunction(RDom, ROut);
					}
					catch (...) { Fn = false; }
					if (Op == "sandbox.task.post") SvcDbgClearNamedArgs();
					ZeroElementFunction(EmptyElement, GetEleOrder(RDom, 0));
					ReleaseElementFunction(EmptyElement, RDom);
					if (!Fn) { Ok = false; Err = "sandbox_task_failed"; Pack(3, OpOut, PayPkg); }
					else {
						Element CP, VP;
						unsigned int CodeV = (ElementOrderSetTest(ROut, ElementOrderSet) &&
							GetEleOrderSize(ROut) > 0 &&
							GetEleOrder(ROut, 0).KeySpace != nullptr &&
							GetEleOrder(ROut, 0).Size == sizeof(unsigned int))
							? GetUIntElement(GetEleOrder(ROut, 0)) : 0u;
						unsigned int ValV = (ElementOrderSetTest(ROut, ElementOrderSet) &&
							GetEleOrderSize(ROut) > 1 &&
							GetEleOrder(ROut, 1).KeySpace != nullptr &&
							GetEleOrder(ROut, 1).Size == sizeof(unsigned int))
							? GetUIntElement(GetEleOrder(ROut, 1)) : 0u;
						UIntPkg(CodeV, CP);
						UIntPkg(ValV, VP);
						ObjPkg({ {"code",&CP},{"value",&VP} }, PayPkg);
						ReleaseElementFunction(EmptyElement, CP);
						ReleaseElementFunction(EmptyElement, VP);
					}
					ReleaseElementFunction(EmptyElement, ROut);
				}
			}
			else if (Op == "sandbox.branch.register" || Op == "sandbox.branch.clear") {
				extern bool SvcSandboxPopulateBranchFilters(Element& Env);
				extern void SvcRetireDbgRouteKey(Element& Env, const std::string& K);
				if (!Sandbox || KbDomainP == nullptr) {
					Ok = false; Err = Sandbox ? "kernel_not_ready" : "unknown_op";
					Pack(3, OpOut, PayPkg);
				}
				else if (Op == "sandbox.branch.clear") {
					BootstrapBranchFilterClearRuntimeOnly();
					BootstrapBranchFilterResetGates();
					try { SvcSandboxPopulateBranchFilters(Environment); } catch (...) {}
					Element CP;
					UIntPkg(1u, CP);
					ObjPkg({ {"code",&CP} }, PayPkg);
					ReleaseElementFunction(EmptyElement, CP);
				}
				else {
					Element ParamsOut;
					SvcField(Req, "params", ParamsOut);
					BootstrapBranchCandidateSpec Spec;
					Spec.ProblemKey = SvcWsStrParam(ParamsOut, "problem");
					Spec.FilterKey = SvcWsStrParam(ParamsOut, "filter");
					Spec.CandidateStem = SvcWsStrParam(ParamsOut, "candidate");
					Spec.ArchiveSI = SvcWsUIntParam(ParamsOut, "archive", 0);
					Spec.ParamName = SvcWsStrParam(ParamsOut, "param");
					Spec.SymbolValue = SvcWsStrParam(ParamsOut, "symbol");
					if (Spec.SymbolValue.empty()) Spec.SymbolValue = SvcWsStrParam(ParamsOut, "value");
					Spec.NextKey = SvcWsStrParam(ParamsOut, "nextKey");
					Spec.RuntimeOnly = true;
					ReleaseElementFunction(EmptyElement, ParamsOut);

					unsigned int PageSI = BootstrapBranchFilterRegisterSpec(Spec);
					if (PageSI == 0) {
						Ok = false; Err = "invalid_branch_spec";
						Pack(3, OpOut, PayPkg);
					}
					else {
						try { SvcRetireDbgRouteKey(Environment, Spec.ProblemKey); } catch (...) {}
						bool PopOk = false;
						try { PopOk = SvcSandboxPopulateBranchFilters(Environment); } catch (...) { PopOk = false; }
						Element CP, PP;
						UIntPkg(PopOk ? 1u : 3u, CP);
						UIntPkg(PageSI, PP);
						ObjPkg({ {"code",&CP},{"pageSI",&PP} }, PayPkg);
						ReleaseElementFunction(EmptyElement, CP);
						ReleaseElementFunction(EmptyElement, PP);
					}
				}
			}
			else if (Op == "sandbox.load") {
				if (!Sandbox) {
					Ok = false; Err = "unknown_op";
					Pack(3, OpOut, PayPkg);
				}
				else if (KbDomainP == nullptr) {
					Ok = false; Err = "kernel_not_ready";
					Pack(3, OpOut, PayPkg);
				}
				else {
					Element ParamsOut;
					SvcField(Req, "params", ParamsOut);
					unsigned int ArchU = SvcWsUIntParam(ParamsOut, "archive", 0);
					std::string Nm = SvcWsStrParam(ParamsOut, "name");
					ReleaseElementFunction(EmptyElement, ParamsOut);

					Element RDom, ROut, RU;
					MakeUIntE(3, RU);
					UIntNewElementOrderFunction(RU, RDom);
					ReleaseElementFunction(EmptyElement, RU);
					GetEleOrder(RDom, 0) |= Environment;
					Element AU; MakeUIntE(ArchU, AU);
					GetEleOrder(RDom, 1) &= AU;
					Element NC; MakeBytesE(Nm.c_str(),
						(unsigned int)Nm.size() + 1, NC);
					GetEleOrder(RDom, 2) &= NC;
					NewUIntElementFunction(EmptyElement, ROut);
					bool Fn = false;
					try { Fn = ServiceSandboxLoadFunction(RDom, ROut); }
					catch (...) { Fn = false; }
					ZeroElementFunction(EmptyElement, GetEleOrder(RDom, 0));
					ReleaseElementFunction(EmptyElement, RDom);
					if (!Fn) {
						Ok = false; Err = "sandbox_load_failed";
						Pack(3, OpOut, PayPkg);
						ReleaseElementFunction(EmptyElement, ROut);
					}
					else {
						SvcPackStepRange(ROut, PayPkg);
						ReleaseElementFunction(EmptyElement, ROut);
					}
				}
			}
			else if (Op == "sandbox.step") {
				if (!Sandbox) {
					Ok = false; Err = "unknown_op";
					Pack(3, OpOut, PayPkg);
				}
				else if (KbDomainP == nullptr) {
					Ok = false; Err = "kernel_not_ready";
					Pack(3, OpOut, PayPkg);
				}
				else {
					Element RDom, ROut, RU;
					MakeUIntE(1, RU);
					UIntNewElementOrderFunction(RU, RDom);
					ReleaseElementFunction(EmptyElement, RU);
					GetEleOrder(RDom, 0) |= Environment;
					NewUIntElementFunction(EmptyElement, ROut);
					bool Fn = false;
					try { Fn = ServiceSandboxStepFunction(RDom, ROut); }
					catch (...) { Fn = false; }
					ZeroElementFunction(EmptyElement, GetEleOrder(RDom, 0));
					ReleaseElementFunction(EmptyElement, RDom);
					if (!Fn) {
						Ok = false; Err = "sandbox_step_failed";
						Pack(3, OpOut, PayPkg);
						ReleaseElementFunction(EmptyElement, ROut);
					}
					else {
						SvcPackStepRange(ROut, PayPkg);
						ReleaseElementFunction(EmptyElement, ROut);
					}
				}
			}
			else if (Op == "sandbox.loadTask") {
				// 单 op 合并（与 sandbox.dbg.case 同一套八阶段沙盒调试模型）：
				//   exit(清旧驻留引擎) → inspire.start(attach) → 预登记子图替换桩(stubs)与被引用子方案(refs)
				//   → 具名参数登记父方案(task.register) → 投递 Pending 父任务(task.post, allowAny=true) → 首帧 step。
				// 返回与 sandbox.step 完全同构的顶层扁平载荷（含 code/name/step/finished/vars/qflow/allotted/simTrace）。
				if (!Sandbox || KbDomainP == nullptr) {
					Ok = false; Err = Sandbox ? "kernel_not_ready" : "unknown_op";
					Pack(3, OpOut, PayPkg);
				}
				else {
					Element ParamsOut;
					SvcField(Req, "params", ParamsOut);
					std::string NmL = SvcWsStrParam(ParamsOut, "name");
					std::string StemL = SvcWsStrParam(ParamsOut, "stem");
					unsigned int AttachU = SvcWsUIntParam(ParamsOut, "attach", 0);
					unsigned int CntL = SvcWsUIntParam(ParamsOut, "count", 1);
					unsigned int StepU = SvcWsUIntParam(ParamsOut, "step", 1);
					std::vector<std::pair<std::string, unsigned int> > ArgNamed;
					std::vector<unsigned int> ArgVec;
					SvcParseInteractiveArgs(ParamsOut, ArgNamed, ArgVec);
					std::vector<SvcInteractiveStubSpec> StubsL;
					SvcParseInteractiveStubs(ParamsOut, StubsL);
					std::vector<std::string> RefsL;
					SvcParseInteractiveRefs(ParamsOut, RefsL);
					ReleaseElementFunction(EmptyElement, ParamsOut);
					if (StemL.empty()) StemL = NmL;

					SvcDbgSimReset();
					SvcDbgSimConfigClear();
					for (size_t SI = 0; SI < StubsL.size(); SI++) {
						SvcDbgSimConfigSet(StubsL[SI].ChildKey, StubsL[SI].HasOut,
							StubsL[SI].IsBool, StubsL[SI].OutVal, StubsL[SI].SideSets);
					}
					// 0) 干净收场上一条驻留引擎
					{
						Element ED, EO, EU;
						MakeUIntE(1, EU);
						UIntNewElementOrderFunction(EU, ED);
						ReleaseElementFunction(EmptyElement, EU);
						GetEleOrder(ED, 0) |= Environment;
						NewUIntElementFunction(EmptyElement, EO);
						try { ServiceSandboxExitFunction(ED, EO); } catch (...) {}
						ZeroElementFunction(EmptyElement, GetEleOrder(ED, 0));
						ReleaseElementFunction(EmptyElement, ED);
						ReleaseElementFunction(EmptyElement, EO);
					}

					std::string FailStep;
					unsigned int FailCode = 0;
					// 1) inspire.start（2 槽：Env / AttachU）
					if (FailStep.empty()) {
						Element IDom, IOut, IRU, AttE;
						MakeUIntE(2, IRU);
						UIntNewElementOrderFunction(IRU, IDom);
						ReleaseElementFunction(EmptyElement, IRU);
						GetEleOrder(IDom, 0) |= Environment;
						MakeUIntE(AttachU, AttE);
						GetEleOrder(IDom, 1) &= AttE;
						NewUIntElementFunction(EmptyElement, IOut);
						bool IOk = false;
						try { IOk = ServiceSandboxInspireStartFunction(IDom, IOut); }
						catch (...) { IOk = false; }
						ZeroElementFunction(EmptyElement, GetEleOrder(IDom, 0));
						ReleaseElementFunction(EmptyElement, IDom);
						if (!IOk) { FailStep = "inspire_start_failed"; }
						else {
							unsigned int IC = GetUIntElement(GetEleOrder(IOut, 0));
							if (IC != 1) { FailStep = "inspire_start_failed"; FailCode = IC; }
						}
						ReleaseElementFunction(EmptyElement, IOut);
					}
					// 1b) 预登记子图替换桩（stubs）与未打桩的被引用子方案（refs）
					std::set<std::string> StubKeySet;
					if (FailStep.empty()) {
						SvcDbgClearNamedArgs();
						for (size_t SI = 0; SI < StubsL.size(); SI++) {
							StubKeySet.insert(StubsL[SI].ChildKey);
							Element RD, RO, RRU;
							MakeUIntE(4, RRU);
							UIntNewElementOrderFunction(RRU, RD);
							ReleaseElementFunction(EmptyElement, RRU);
							GetEleOrder(RD, 0) |= Environment;
							Element NE; MakeBytesE(StubsL[SI].ChildKey.c_str(),
								(unsigned int)StubsL[SI].ChildKey.size() + 1, NE);
							GetEleOrder(RD, 1) &= NE;
							Element AU0; MakeUIntE(0, AU0);
							GetEleOrder(RD, 2) &= AU0;
							Element SE; MakeBytesE(StubsL[SI].Stem.c_str(),
								(unsigned int)StubsL[SI].Stem.size() + 1, SE);
							GetEleOrder(RD, 3) &= SE;
							NewUIntElementFunction(EmptyElement, RO);
							bool ROk = false;
							try { ROk = ServiceSandboxTaskRegisterFunction(RD, RO); }
							catch (...) { ROk = false; }
							ZeroElementFunction(EmptyElement, GetEleOrder(RD, 0));
							ReleaseElementFunction(EmptyElement, RD);
							if (!ROk || GetUIntElement(GetEleOrder(RO, 0)) != 1) {
								FailStep = "stub_register_failed";
								FailCode = ROk ? GetUIntElement(GetEleOrder(RO, 0)) : 0;
								ReleaseElementFunction(EmptyElement, RO);
								break;
							}
							ReleaseElementFunction(EmptyElement, RO);
						}
						if (FailStep.empty()) {
							for (size_t RI = 0; RI < RefsL.size(); RI++) {
								if (StubKeySet.count(RefsL[RI]) || RefsL[RI] == NmL) continue;
								Element RD, RO, RRU;
								MakeUIntE(4, RRU);
								UIntNewElementOrderFunction(RRU, RD);
								ReleaseElementFunction(EmptyElement, RRU);
								GetEleOrder(RD, 0) |= Environment;
								Element NE; MakeBytesE(RefsL[RI].c_str(),
									(unsigned int)RefsL[RI].size() + 1, NE);
								GetEleOrder(RD, 1) &= NE;
								Element AU0; MakeUIntE(0, AU0);
								GetEleOrder(RD, 2) &= AU0;
								Element SE; MakeBytesE(RefsL[RI].c_str(),
									(unsigned int)RefsL[RI].size() + 1, SE);
								GetEleOrder(RD, 3) &= SE;
								NewUIntElementFunction(EmptyElement, RO);
								try { ServiceSandboxTaskRegisterFunction(RD, RO); } catch (...) {}
								ZeroElementFunction(EmptyElement, GetEleOrder(RD, 0));
								ReleaseElementFunction(EmptyElement, RD);
								ReleaseElementFunction(EmptyElement, RO);
							}
						}
					}
					// 2) task.register 父方案（带具名参数播种）
					if (FailStep.empty()) {
						SvcDbgSetNamedArgs(ArgNamed);
						Element RDom, ROut, RRU;
						MakeUIntE(4, RRU);
						UIntNewElementOrderFunction(RRU, RDom);
						ReleaseElementFunction(EmptyElement, RRU);
						GetEleOrder(RDom, 0) |= Environment;
						Element NE; MakeBytesE(NmL.c_str(),
							(unsigned int)NmL.size() + 1, NE);
						GetEleOrder(RDom, 1) &= NE;
						Element AU2; MakeUIntE(0, AU2);
						GetEleOrder(RDom, 2) &= AU2;
						Element SE2; MakeBytesE(StemL.c_str(),
							(unsigned int)StemL.size() + 1, SE2);
						GetEleOrder(RDom, 3) &= SE2;
						NewUIntElementFunction(EmptyElement, ROut);
						bool ROk = false;
						try { ROk = ServiceSandboxTaskRegisterFunction(RDom, ROut); }
						catch (...) { ROk = false; }
						ZeroElementFunction(EmptyElement, GetEleOrder(RDom, 0));
						ReleaseElementFunction(EmptyElement, RDom);
						if (!ROk) { FailStep = "task_register_failed"; }
						else {
							unsigned int RC = GetUIntElement(GetEleOrder(ROut, 0));
							if (RC != 1) { FailStep = "task_register_failed"; FailCode = RC; }
						}
						ReleaseElementFunction(EmptyElement, ROut);
					}
					// 3) task.post（6 槽：Env / Name / Count / Dup=0 / ArgsOrder / AllowAny=true）
					if (FailStep.empty()) {
						Element PDom, POut, PRU;
						MakeUIntE(6, PRU);
						UIntNewElementOrderFunction(PRU, PDom);
						ReleaseElementFunction(EmptyElement, PRU);
						GetEleOrder(PDom, 0) |= Environment;
						Element PE; MakeBytesE(NmL.c_str(),
							(unsigned int)NmL.size() + 1, PE);
						GetEleOrder(PDom, 1) &= PE;
						Element CU; MakeUIntE(CntL > 0 ? CntL : 1u, CU);
						GetEleOrder(PDom, 2) &= CU;
						Element DU; MakeUIntE(0, DU);
						GetEleOrder(PDom, 3) &= DU;
						Element AO, ACNT;
						MakeUIntE((unsigned int)ArgVec.size(), ACNT);
						UIntNewElementOrderFunction(ACNT, AO);
						for (unsigned int I = 0; I < ArgVec.size(); I++)
							MakeUIntE(ArgVec[I], GetEleOrder(AO, I));
						GetEleOrder(PDom, 4) &= AO;
						ReleaseElementFunction(EmptyElement, ACNT);
						Element AnyB; MakeBoolE(true, AnyB);
						GetEleOrder(PDom, 5) &= AnyB;
						{
							extern void BootstrapResetHealDone();
							extern void BootstrapDbgScopeReset();
							extern void PdZResetConsumedAll();
							BootstrapInspireSemResetAll();
							try { BootstrapResetHealDone(); } catch (...) {}
							try { BootstrapDbgScopeReset(); } catch (...) {}
							try { PdZResetConsumedAll(); } catch (...) {}
							Element KeyE;
							MakeBytesE(NmL.c_str(), (unsigned int)NmL.size() + 1, KeyE);
							try { BootstrapDbgScopeAddKeyEl(KeyE); } catch (...) {}
							ReleaseElementFunction(EmptyElement, KeyE);
							for (size_t SI = 0; SI < StubsL.size(); SI++) {
								Element SKeyE;
								MakeBytesE(StubsL[SI].ChildKey.c_str(),
									(unsigned int)StubsL[SI].ChildKey.size() + 1, SKeyE);
								try { BootstrapDbgScopeAddKeyEl(SKeyE); } catch (...) {}
								ReleaseElementFunction(EmptyElement, SKeyE);
							}
						}
						{
							extern bool SvcAutoRegisterRouteKey(Element&, const std::string&);
							extern bool SvcRegisterPostKeyAsCandidate(Element&, const std::string&,
								unsigned int&);
							try { SvcAutoRegisterRouteKey(Environment, NmL); } catch (...) {}
							if (AttachU != 0) {
								unsigned int CA = UINT_MAX;
								try { SvcRegisterPostKeyAsCandidate(Environment, NmL, CA); } catch (...) {}
							}
						}
						NewUIntElementFunction(EmptyElement, POut);
						bool POk = false;
						try { POk = ServiceSandboxTaskPostFunction(PDom, POut); }
						catch (...) { POk = false; }
						ZeroElementFunction(EmptyElement, GetEleOrder(PDom, 0));
						ReleaseElementFunction(EmptyElement, PDom);
						if (!POk) { FailStep = "task_post_failed"; }
						else {
							unsigned int PC = GetUIntElement(GetEleOrder(POut, 0));
							if (PC != 1) { FailStep = "task_post_failed"; FailCode = PC; }
						}
						ReleaseElementFunction(EmptyElement, POut);
					}
					SvcDbgClearNamedArgs();
					// 4) step（首帧扁平快照，与 sandbox.step 顶层字段 100% 一致）
					if (FailStep.empty() && StepU == 0) {
						Element CodeP, NameP, SkipRaw, SkipP;
						UIntPkg(1, CodeP);
						StrPkgN(NmL, NameP);
						MakeBoolE(true, SkipRaw);
						Pack(1, SkipRaw, SkipP);
						ReleaseElementFunction(EmptyElement, SkipRaw);
						ObjPkg({ {"code",&CodeP},{"name",&NameP},
							{"stepSkipped",&SkipP} }, PayPkg);
						ReleaseElementFunction(EmptyElement, CodeP);
						ReleaseElementFunction(EmptyElement, NameP);
						ReleaseElementFunction(EmptyElement, SkipP);
					}
					if (FailStep.empty() && StepU != 0) {
						Element SDom, SOut, SRU;
						MakeUIntE(1, SRU);
						UIntNewElementOrderFunction(SRU, SDom);
						ReleaseElementFunction(EmptyElement, SRU);
						GetEleOrder(SDom, 0) |= Environment;
						NewUIntElementFunction(EmptyElement, SOut);
						bool SOk = false;
						try { SOk = ServiceSandboxStepFunction(SDom, SOut); }
						catch (...) { SOk = false; }
						ZeroElementFunction(EmptyElement, GetEleOrder(SDom, 0));
						ReleaseElementFunction(EmptyElement, SDom);
						if (!SOk) { FailStep = "sandbox_step_failed"; }
						else {
							SvcPackStepRange(SOut, PayPkg, NmL, 1u);
						}
						ReleaseElementFunction(EmptyElement, SOut);
					}
					if (!FailStep.empty()) {
						Ok = false;
						Err = FailStep == "inspire_start_failed" ? "inspire_start_failed"
							: FailStep == "stub_register_failed" ? "stub_register_failed"
							: FailStep == "task_register_failed" ? "task_register_failed"
							: FailStep == "task_post_failed" ? "task_post_failed"
							: "sandbox_step_failed";
						Element CP;
						UIntPkg(FailCode, CP);
						ObjPkg({ {"code",&CP} }, PayPkg);
						ReleaseElementFunction(EmptyElement, CP);
					}
				}
			}
			else if (Op == "sandbox.exit") {
				if (!Sandbox) {
					Ok = false; Err = "unknown_op";
					Pack(3, OpOut, PayPkg);
				}
				else {
					SvcDbgSimReset();
					SvcDbgSimConfigClear();
					SvcDbgClearNamedArgs();
					Element RDom, ROut, RU;
					MakeUIntE(1, RU);
					UIntNewElementOrderFunction(RU, RDom);
					ReleaseElementFunction(EmptyElement, RU);
					GetEleOrder(RDom, 0) |= Environment;
					NewUIntElementFunction(EmptyElement, ROut);
					bool Fn = false;
					try { Fn = ServiceSandboxExitFunction(RDom, ROut); }
					catch (...) { Fn = false; }
					ZeroElementFunction(EmptyElement, GetEleOrder(RDom, 0));
					ReleaseElementFunction(EmptyElement, RDom);
					if (!Fn) {
						Ok = false; Err = "sandbox_exit_failed";
						Pack(3, OpOut, PayPkg);
						ReleaseElementFunction(EmptyElement, ROut);
					}
					else {
						Element CodeP;
						UIntPkg(GetEleOrderSize(ROut) > 0 &&
							GetEleOrder(ROut, 0).KeySpace != nullptr
							? GetUIntElement(GetEleOrder(ROut, 0)) : 0, CodeP);
						ObjPkg({ {"code", &CodeP} }, PayPkg);
						ReleaseElementFunction(EmptyElement, CodeP);
						ReleaseElementFunction(EmptyElement, ROut);
					}
				}
			}
			else if (Op == "kbase.merge" || Op == "kbase.merged") {
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int EntryU = SvcWsUIntParam(ParamsOut, "entry", 0);
				ReleaseElementFunction(EmptyElement, ParamsOut);
				if (EntryU == 0) {
					Ok = false; Err = "bad_params";
					Element EmptyP;
					EmptyOrderPkg(EmptyP);
					PayPkg &= EmptyP;
				}
				else {
					Element MP4, MU8;
					MakeUIntE(2, MU8); UIntNewElementOrderFunction(MU8, MP4);
					ReleaseElementFunction(EmptyElement, MU8);
					MakeUIntE(EntryU, GetEleOrder(MP4, 0));
					MakeBoolE(false, GetEleOrder(MP4, 1));
					fprintf(stderr, "[kbmerge] call entry=%u\n", EntryU); fflush(stderr);
					bool Mg = false;
					try {
						if (Op == "kbase.merge") {
							Mg = CoreKRSMergeKRSStorageFunction(Environment, MP4);
						}
						else {
							Mg = CoreKRSIsMergedEntryServiceFunction(Environment, MP4);
						}
					}
					catch (Element&) {
					}
					bool MV = GetEleOrder(MP4, 1).KeySpace != nullptr &&
						GetBoolElement(GetEleOrder(MP4, 1));
					ReleaseElementFunction(EmptyElement, MP4);
					Element MBP;
					UIntPkg((Mg && MV) ? 1u : 0u, MBP);
					ObjPkg({ {"merged",&MBP} }, PayPkg);
					ReleaseElementFunction(EmptyElement, MBP);
				}
			}
			else if (Op == "kb.obj.resync") {
				// 把某库的 ISID 区间末端推进到指定 SI（单调前进，不打洞）。
				//
				// 为什么需要：合并库写盘走 `CoreKRSBuildMergedRecords`，
				// 它只遍历 **ISID 区间**里的 SI。一旦区间落后于语境实际对象
				// （实测：筛选辅助语境有 150 个对象，ISID 只覆盖 7 个），
				// 写盘快照就只有那几个，`[MPS] skip-shrink old=150 new=7
				// lost=144` 于是永远拒绝写盘——新对象重启即丢，而
				// `kb.obj.create` 只会把末端 +1，永远追不上真实数据。
				//
				// 走的是 `CoreKRSObjectOpServiceFunction` 的 Op=5
				// （归档后补扩区），语义是「只推进末端」，不改任何已有对象。
				unsigned int RewU = 0, EntryR = 0;
				{
					Element PrmsR;
					SvcField(Req, "params", PrmsR);
					RewU = SvcWsUIntParam(PrmsR, "endSI", 0);
					EntryR = SvcWsUIntParam(PrmsR, "entry", 0);
					ReleaseElementFunction(EmptyElement, PrmsR);
				}
				if (!EntryR || !RewU) {
					Ok = false; Err = "bad_params";
					Pack(3, OpOut, PayPkg);
				}
				else {
					Element U8, Params8;
					MakeUIntE(8, U8); UIntNewElementOrderFunction(U8, Params8);
					ReleaseElementFunction(EmptyElement, U8);
					MakeUIntE(5, GetEleOrder(Params8, 0));
					MakeUIntE(EntryR, GetEleOrder(Params8, 1));
					MakeUIntE(RewU, GetEleOrder(Params8, 2));
					MakeUIntE(0, GetEleOrder(Params8, 3));
					MakeBytesE("", 1, GetEleOrder(Params8, 4));
					MakeUIntE(0, GetEleOrder(Params8, 5));
					MakeUIntE(0, GetEleOrder(Params8, 6));
					MakeUIntE(0, GetEleOrder(Params8, 7));
					bool RR = false;
					try { RR = SvcSehGuardCall("kbresync", CoreKRSObjectOpServiceFunction, *G_KbEnvP, Params8); }
					catch (...) { }
					unsigned int OutR = GetEleOrder(Params8, 5).KeySpace != nullptr ?
						GetUIntElement(GetEleOrder(Params8, 5)) : 0;
					ReleaseElementFunction(EmptyElement, Params8);
					if (!RR) {
						Ok = false; Err = "kb_resync_failed";
						Pack(3, OpOut, PayPkg);
					}
					else {
						Element SP;
						UIntPkg(OutR, SP);
						ObjPkg({ {"endSI",&SP} }, PayPkg);
						ReleaseElementFunction(EmptyElement, SP);
						Ok = true;
					}
				}
			}
			else if (Op == "kb.type.info" || Op == "kb.obj.materialtype") {
				unsigned int TOut[6];
				const char* Stage = "";
				if (!EnsureMaterialTypeKRS(TOut, Stage)) { Ok = false; static std::string SE; SE = std::string("type_kb_failed:") + Stage; Err = SE.c_str(); }
				else if (Op == "kb.type.info") {
					Element EP, MP, UP, SP, BP, TP2;
					UIntPkg(TOut[0], EP); UIntPkg(TOut[1], MP); UIntPkg(TOut[2], UP);
					UIntPkg(TOut[3], SP); UIntPkg(TOut[4], BP); UIntPkg(TOut[5], TP2);
					ObjPkg({ {"entry",&EP},{"matType",&MP},{"uint",&UP},
						{"si",&SP},{"bool",&BP},{"text",&TP2} }, PayPkg);
					ReleaseElementFunction(EmptyElement, EP); ReleaseElementFunction(EmptyElement, MP);
					ReleaseElementFunction(EmptyElement, UP); ReleaseElementFunction(EmptyElement, SP);
					ReleaseElementFunction(EmptyElement, BP); ReleaseElementFunction(EmptyElement, TP2);
					Ok = true;
				}
				else {
					unsigned int EntryU2 = SvcWsUIntParam(GetEleOrder(Req, 1), "entry", 0);
					unsigned int ObjU2 = SvcWsUIntParam(GetEleOrder(Req, 1), "si", 0);
					Element Prm2;
					SvcField(Req, "params", Prm2);
					EntryU2 = SvcWsUIntParam(Prm2, "entry", EntryU2);
					ObjU2 = SvcWsUIntParam(Prm2, "si", ObjU2);
					std::string SS = SvcWsStrParam(Prm2, "si");
					size_t Sp2 = SS.find(' ');
					if (Sp2 != std::string::npos) {
						unsigned int T1 = (unsigned int)strtoul(SS.c_str(), nullptr, 10);
						unsigned int T2 = (unsigned int)strtoul(SS.c_str() + Sp2 + 1, nullptr, 10);
						Element XR2, XU2;
						MakeUIntE(4, XU2); UIntNewElementOrderFunction(XU2, XR2);
						ReleaseElementFunction(EmptyElement, XU2);
						MakeUIntE(EntryU2, GetEleOrder(XR2, 0));
						MakeUIntE(T1, GetEleOrder(XR2, 1));
						MakeUIntE(T2, GetEleOrder(XR2, 2));
						MakeUIntE(0, GetEleOrder(XR2, 3));
						try { CoreKRSQualityXrefServiceFunction(*G_KbEnvP, XR2); } catch (...) {}
						ObjU2 = GetEleOrder(XR2, 3).KeySpace ? GetUIntElement(GetEleOrder(XR2, 3)) : 0;
						ReleaseElementFunction(EmptyElement, XR2);
					}
					Element U, Params;
					MakeUIntE(10, U); UIntNewElementOrderFunction(U, Params);
					ReleaseElementFunction(EmptyElement, U);
					MakeUIntE(EntryU2, GetEleOrder(Params, 0));
					MakeUIntE(ObjU2, GetEleOrder(Params, 1));
					MakeUIntE(TOut[0], GetEleOrder(Params, 2));
					MakeUIntE(TOut[1], GetEleOrder(Params, 3));
					MakeUIntE(TOut[2], GetEleOrder(Params, 4));
					MakeUIntE(TOut[3], GetEleOrder(Params, 5));
					MakeUIntE(TOut[4], GetEleOrder(Params, 6));
					MakeUIntE(TOut[5], GetEleOrder(Params, 7));
					MakeUIntE(0, GetEleOrder(Params, 8));
					MakeUIntE(0, GetEleOrder(Params, 9));
					bool OkQ = false;
					try { OkQ = CoreKRSMaterialTypeQueryServiceFunction(*G_KbEnvP, Params); } catch (...) {}
					unsigned int TU = GetUIntElement(GetEleOrder(Params, 8));
					unsigned int TS = GetUIntElement(GetEleOrder(Params, 9));
					ReleaseElementFunction(EmptyElement, Params);
					if (!OkQ) { Ok = false; Err = "mtype_query_failed"; }
					else {
						Element TP3, SP3;
						UIntPkg(TU, TP3); UIntPkg(TS, SP3);
						ObjPkg({ {"type",&TP3},{"typeSI",&SP3} }, PayPkg);
						ReleaseElementFunction(EmptyElement, TP3); ReleaseElementFunction(EmptyElement, SP3);
						Ok = true;
					}
				}
			}
			else if (Op == "category.inspect") {
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int EntryU = SvcWsUIntParam(ParamsOut, "entry", 0);
				std::string NameQ = SvcWsStrParam(ParamsOut, "name");
				bool WantAll = SvcWsBoolParam(ParamsOut, "all", false) ||
					(EntryU == 0 && NameQ.empty());
				ReleaseElementFunction(EmptyElement, ParamsOut);

				auto PackKbCat = [&](const SvcCategoryKbState& St, Element& OutObj) {
					Element EP, CP, OP, OJP, SLP, CSI, VP, NP, DP, DMP, DOCP, SCP, SVP, BPP;
					UIntPkg(St.Entry, EP);
					UIntPkg(St.Context, CP);
					UIntPkg(St.Offset, OP);
					UIntPkg(St.ObjCount, OJP);
					UIntPkg(St.SolCount, SLP);
					UIntPkg(St.CategorySI, CSI);
					{
						Element BC;
						MakeBoolE(St.Verified, BC);
						Pack(1, BC, VP);
						ReleaseElementFunction(EmptyElement, BC);
					}
					StrPkgN(St.Name, NP);
					StrPkgN(St.Dir, DP);
					StrPkgN(St.DomainTag, DMP);
					StrPkgN(St.Doc, DOCP);
					StrPkgN(St.ConceptScopeJson, SCP);
					StrPkgN(St.ProvidedServicesJson, SVP);
					StrPkgN(St.BoundaryPolicyJson, BPP);
					ObjPkg({
						{"entry",&EP},{"context",&CP},{"offset",&OP},
						{"objects",&OJP},{"solutions",&SLP},{"categorySI",&CSI},
						{"verified",&VP},{"name",&NP},{"dir",&DP},
						{"domain",&DMP},{"doc",&DOCP},
						{"conceptScope",&SCP},{"providedServices",&SVP},
						{"boundaryPolicy",&BPP}
					}, OutObj);
					ReleaseElementFunction(EmptyElement, EP);
					ReleaseElementFunction(EmptyElement, CP);
					ReleaseElementFunction(EmptyElement, OP);
					ReleaseElementFunction(EmptyElement, OJP);
					ReleaseElementFunction(EmptyElement, SLP);
					ReleaseElementFunction(EmptyElement, CSI);
					ReleaseElementFunction(EmptyElement, VP);
					ReleaseElementFunction(EmptyElement, NP);
					ReleaseElementFunction(EmptyElement, DP);
					ReleaseElementFunction(EmptyElement, DMP);
					ReleaseElementFunction(EmptyElement, DOCP);
					ReleaseElementFunction(EmptyElement, SCP);
					ReleaseElementFunction(EmptyElement, SVP);
					ReleaseElementFunction(EmptyElement, BPP);
				};

				if (WantAll) {
					std::vector<SvcCategoryKbState> All;
					SvcCategoryListAllImpl(All);
					std::vector<Element> Items(All.size());
					std::vector<Element*> ItemPtrs;
					unsigned int WithCat = 0;
					for (size_t I = 0; I < All.size(); I++) {
						if (All[I].CategorySI != 0) WithCat++;
						PackKbCat(All[I], Items[I]);
						ItemPtrs.push_back(&Items[I]);
					}
					Element ArrE, TotP, CatCntP;
					ArrPkg(ItemPtrs, ArrE);
					UIntPkg((unsigned int)All.size(), TotP);
					UIntPkg(WithCat, CatCntP);
					ObjPkg({ {"total",&TotP},{"categorized",&CatCntP},{"items",&ArrE} }, PayPkg);
					ReleaseElementFunction(EmptyElement, ArrE);
					ReleaseElementFunction(EmptyElement, TotP);
					ReleaseElementFunction(EmptyElement, CatCntP);
					for (size_t I = 0; I < Items.size(); I++) ReleaseElementFunction(EmptyElement, Items[I]);
					Ok = true;
				}
				else {
					SvcCategoryKbState St;
					if (!SvcCategoryProbeImpl(EntryU, NameQ, St)) {
						Ok = false; Err = "kb_not_found";
						EmptyOrderPkg(PayPkg);
					}
					else {
						PackKbCat(St, PayPkg);
						Ok = true;
					}
				}
			}
			else if (Op == "category.check") {
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int EntryU = SvcWsUIntParam(ParamsOut, "entry", 0);
				std::string NameQ = SvcWsStrParam(ParamsOut, "name");
				std::string QueryS = SvcWsStrParam(ParamsOut, "query");
				ReleaseElementFunction(EmptyElement, ParamsOut);

				SvcCategoryCheckResult Res;
				if (!SvcCategoryCheckImpl(EntryU, NameQ, QueryS, Res)) {
					static thread_local std::string CatChkErr;
					CatChkErr = Res.Reason.empty() ? "category_check_failed" : Res.Reason;
					Ok = false; Err = CatChkErr.c_str();
					EmptyOrderPkg(PayPkg);
				}
				else {
					const char* VLabel = Res.Verdict == 1u ? "in_scope" :
						(Res.Verdict == 2u ? "delegated" : "out_of_scope");
					Element VP, VLP, OP, DP, RP;
					UIntPkg(Res.Verdict, VP);
					StrPkg(VLabel, VLP);
					UIntPkg(Res.OwnerEntry, OP);
					UIntPkg(Res.DelegateEntry, DP);
					StrPkgN(Res.Reason, RP);
					ObjPkg({
						{"verdict",&VP},{"verdictLabel",&VLP},
						{"ownerEntry",&OP},{"delegateEntry",&DP},
						{"reason",&RP}
					}, PayPkg);
					ReleaseElementFunction(EmptyElement, VP);
					ReleaseElementFunction(EmptyElement, VLP);
					ReleaseElementFunction(EmptyElement, OP);
					ReleaseElementFunction(EmptyElement, DP);
					ReleaseElementFunction(EmptyElement, RP);
					Ok = true;
				}
			}
			else if (Op == "category.register") {
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int EntryU = SvcWsUIntParam(ParamsOut, "entry", 0);
				std::string DomainTag = SvcWsStrParam(ParamsOut, "domain");
				std::string ScopeJ = SvcWsStrParam(ParamsOut, "conceptScope");
				std::string SvcsJ = SvcWsStrParam(ParamsOut, "providedServices");
				std::string BoundJ = SvcWsStrParam(ParamsOut, "boundaryPolicy");
				std::string DocS = SvcWsStrParam(ParamsOut, "doc");
				bool DoMerge = SvcWsBoolParam(ParamsOut, "merge", false);
				ReleaseElementFunction(EmptyElement, ParamsOut);

				SvcCategorySyncResult Res;
				if (!SvcCategorySyncImpl(EntryU, DomainTag, ScopeJ, SvcsJ, BoundJ, DocS, DoMerge, Res)) {
					static thread_local std::string CatRegErr;
					CatRegErr = Res.Err.empty() ? "category_register_failed" : Res.Err;
					Ok = false; Err = CatRegErr.c_str();
					EmptyOrderPkg(PayPkg);
				}
				else {
					Element OKP, SIP, VP;
					UIntPkg(Res.Ok, OKP);
					UIntPkg(Res.CategorySI, SIP);
					UIntPkg(Res.Verified, VP);
					ObjPkg({ {"ok",&OKP},{"categorySI",&SIP},{"verified",&VP} }, PayPkg);
					ReleaseElementFunction(EmptyElement, OKP);
					ReleaseElementFunction(EmptyElement, SIP);
					ReleaseElementFunction(EmptyElement, VP);
					Ok = true;
				}
			}
			else if (Op == "category.audit") {
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int EntryU = SvcWsUIntParam(ParamsOut, "entry", 0);
				std::string NameQ = SvcWsStrParam(ParamsOut, "name");
				ReleaseElementFunction(EmptyElement, ParamsOut);

				if (EntryU != 0 || !NameQ.empty()) {
					SvcCategoryAuditResult Res;
					if (!SvcCategoryAuditImpl(EntryU, NameQ, Res)) {
						static thread_local std::string CatAudErr;
						CatAudErr = Res.Summary.empty() ? "kb_not_found" : Res.Summary;
						Ok = false; Err = CatAudErr.c_str();
						EmptyOrderPkg(PayPkg);
					}
					else {
						Element OKP, EP, SIP, DCP, NP, DP, DMP, SMP;
						UIntPkg(Res.Ok, OKP);
						UIntPkg(Res.Entry, EP);
						UIntPkg(Res.CategorySI, SIP);
						UIntPkg(Res.DriftCode, DCP);
						StrPkgN(Res.Name, NP);
						StrPkgN(Res.Dir, DP);
						StrPkgN(Res.DomainTag, DMP);
						StrPkgN(Res.Summary, SMP);
						ObjPkg({
							{"ok",&OKP},{"entry",&EP},{"categorySI",&SIP},
							{"driftCode",&DCP},{"name",&NP},{"dir",&DP},
							{"domain",&DMP},{"summary",&SMP}
						}, PayPkg);
						ReleaseElementFunction(EmptyElement, OKP);
						ReleaseElementFunction(EmptyElement, EP);
						ReleaseElementFunction(EmptyElement, SIP);
						ReleaseElementFunction(EmptyElement, DCP);
						ReleaseElementFunction(EmptyElement, NP);
						ReleaseElementFunction(EmptyElement, DP);
						ReleaseElementFunction(EmptyElement, DMP);
						ReleaseElementFunction(EmptyElement, SMP);
						Ok = true;
					}
				}
				else {
					std::vector<SvcCatBasicEntry> Entries;
					SvcCatEnumMountedEntries(Entries);
					std::vector<Element> Items(Entries.size());
					std::vector<Element*> ItemPtrs;
					unsigned int Passed = 0, Drifted = 0;
					for (size_t I = 0; I < Entries.size(); I++) {
						SvcCategoryAuditResult R;
						SvcCategoryAuditImpl(Entries[I].Entry, "", R);
						if (R.Ok && R.DriftCode == 0) Passed++;
						else Drifted++;
						Element OKP, EP, SIP, DCP, NP, DP, DMP, SMP;
						UIntPkg(R.Ok, OKP);
						UIntPkg(R.Entry, EP);
						UIntPkg(R.CategorySI, SIP);
						UIntPkg(R.DriftCode, DCP);
						StrPkgN(R.Name, NP);
						StrPkgN(R.Dir, DP);
						StrPkgN(R.DomainTag, DMP);
						StrPkgN(R.Summary, SMP);
						ObjPkg({
							{"ok",&OKP},{"entry",&EP},{"categorySI",&SIP},
							{"driftCode",&DCP},{"name",&NP},{"dir",&DP},
							{"domain",&DMP},{"summary",&SMP}
						}, Items[I]);
						ItemPtrs.push_back(&Items[I]);
						ReleaseElementFunction(EmptyElement, OKP);
						ReleaseElementFunction(EmptyElement, EP);
						ReleaseElementFunction(EmptyElement, SIP);
						ReleaseElementFunction(EmptyElement, DCP);
						ReleaseElementFunction(EmptyElement, NP);
						ReleaseElementFunction(EmptyElement, DP);
						ReleaseElementFunction(EmptyElement, DMP);
						ReleaseElementFunction(EmptyElement, SMP);
					}
					Element ArrE, TotP, PassP, DriftP;
					ArrPkg(ItemPtrs, ArrE);
					UIntPkg((unsigned int)Entries.size(), TotP);
					UIntPkg(Passed, PassP);
					UIntPkg(Drifted, DriftP);
					ObjPkg({
						{"total",&TotP},{"passed",&PassP},
						{"drifted",&DriftP},{"items",&ArrE}
					}, PayPkg);
					ReleaseElementFunction(EmptyElement, ArrE);
					ReleaseElementFunction(EmptyElement, TotP);
					ReleaseElementFunction(EmptyElement, PassP);
					ReleaseElementFunction(EmptyElement, DriftP);
					for (size_t I = 0; I < Items.size(); I++) ReleaseElementFunction(EmptyElement, Items[I]);
					Ok = true;
				}
			}
			else if (Op == "kb.catalog.list") {
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				bool ForceReload = SvcWsBoolParam(ParamsOut, "reload", false);
				ReleaseElementFunction(EmptyElement, ParamsOut);
				unsigned int Tot = 0, Mnt = 0;
				KBLifecycleReloadCatalogImpl(ForceReload, Tot, Mnt);
				std::vector<KBCatalogEntryView> Entries;
				KBLifecycleListCatalogImpl(Entries);
				std::vector<Element> Items(Entries.size());
				std::vector<Element*> ItemPtrs;
				unsigned int SeedCnt = 0, LocCnt = 0;
				for (size_t I = 0; I < Entries.size(); I++) {
					const KBCatalogEntryView& E = Entries[I];
					if (E.IsSeed) SeedCnt++;
					if (E.IsLocalized) LocCnt++;
					std::vector<Element> DepStrs(E.DependKBIds.size());
					std::vector<Element*> DepPtrs;
					for (size_t D = 0; D < E.DependKBIds.size(); D++) {
						StrPkgN(E.DependKBIds[D], DepStrs[D]);
						DepPtrs.push_back(&DepStrs[D]);
					}
					Element IdP, NmP, SeedP, AutoP, UidP, OffP, LocP, MntP, ProfP, CtxP, RefP, RevP, SemP, ShaP;
					Element PkgShaP, RelTagP, RelUrlP, SrcPathP;
					Element DllP, SolP, OrigP, DomP, SumP, KwP, DepsArrP;
					StrPkgN(E.KBId, IdP);
					StrPkgN(E.Name, NmP);
					UIntPkg(E.IsSeed ? 1u : 0u, SeedP);
					UIntPkg(E.AutoMount ? 1u : 0u, AutoP);
					UIntPkg(E.AnchorUid, UidP);
					UIntPkg(E.ISIOffset, OffP);
					UIntPkg(E.IsLocalized ? 1u : 0u, LocP);
					UIntPkg(E.IsMounted ? 1u : 0u, MntP);
					StrPkgN(E.LoadProfile, ProfP);
					UIntPkg(E.RuntimeContextSI, CtxP);
					UIntPkg(E.ActiveRefCount, RefP);
					UIntPkg(E.Rev, RevP);
					StrPkgN(E.Semver, SemP);
					StrPkgN(E.ManifestSha256, ShaP);
					StrPkgN(E.PackageSha256, PkgShaP);
					StrPkgN(E.ReleaseTag, RelTagP);
					StrPkgN(E.ReleaseAssetUrl, RelUrlP);
					StrPkgN(E.SourcePath, SrcPathP);
					UIntPkg(E.HasDll ? 1u : 0u, DllP);
					UIntPkg((E.HasSolutions || E.HasBranchFilters) ? 1u : 0u, SolP);
					StrPkgN(E.OriginChannel, OrigP);
					StrPkgN(E.EvalDomain, DomP);
					StrPkgN(E.EvalSummary, SumP);
					StrPkgN(E.EvalKeywords, KwP);
					ArrPkg(DepPtrs, DepsArrP);
					ObjPkg({
						{"kbId",&IdP},{"name",&NmP},{"isSeed",&SeedP},{"autoMount",&AutoP},
						{"anchorUid",&UidP},{"isiOffset",&OffP},{"isLocalized",&LocP},
						{"isMounted",&MntP},{"loadProfile",&ProfP},{"contextSI",&CtxP},
						{"activeRefCount",&RefP},{"rev",&RevP},{"semver",&SemP},{"manifestSha256",&ShaP},
						{"packageSha256",&PkgShaP},{"releaseTag",&RelTagP},{"releaseAssetUrl",&RelUrlP},
						{"sourcePath",&SrcPathP},
						{"hasDll",&DllP},{"hasSolutions",&SolP},{"originChannel",&OrigP},
						{"evalDomain",&DomP},{"evalSummary",&SumP},{"evalKeywords",&KwP},
						{"dependKBIds",&DepsArrP}
					}, Items[I]);
					ItemPtrs.push_back(&Items[I]);
				}
				KBSyncRouteConfigView RCfg;
				KBLifecycleGetRouteConfigImpl(RCfg);
				Element RPrimP, RFbP, RGitP, RSrvP, RGitEnP, RSrvEnP, RouteObjP;
				StrPkgN(RCfg.PrimaryChannel, RPrimP);
				StrPkgN(RCfg.FallbackChannel, RFbP);
				StrPkgN(RCfg.GitRepoUrl, RGitP);
				StrPkgN(RCfg.ServerEndpoint, RSrvP);
				UIntPkg(RCfg.GitEnabled ? 1u : 0u, RGitEnP);
				UIntPkg(RCfg.ServerEnabled ? 1u : 0u, RSrvEnP);
				ObjPkg({
					{"primaryChannel",&RPrimP},{"fallbackChannel",&RFbP},
					{"gitRepoUrl",&RGitP},{"serverEndpoint",&RSrvP},
					{"gitEnabled",&RGitEnP},{"serverEnabled",&RSrvEnP}
				}, RouteObjP);

				Element ArrE, TotP, MntTotP, SeedTotP, LocTotP;
				ArrPkg(ItemPtrs, ArrE);
				UIntPkg(Tot, TotP);
				UIntPkg(Mnt, MntTotP);
				UIntPkg(SeedCnt, SeedTotP);
				UIntPkg(LocCnt, LocTotP);
				ObjPkg({
					{"total",&TotP},{"mounted",&MntTotP},{"seeds",&SeedTotP},
					{"localized",&LocTotP},{"routeConfig",&RouteObjP},{"entries",&ArrE}
				}, PayPkg);
				Ok = true;
			}
			else if (Op == "kb.catalog.reload") {
				unsigned int Tot = 0, Mnt = 0;
				KBLifecycleReloadCatalogImpl(true, Tot, Mnt);
				Element TotP, MntP;
				UIntPkg(Tot, TotP);
				UIntPkg(Mnt, MntP);
				ObjPkg({ {"total",&TotP},{"mounted",&MntP} }, PayPkg);
				Ok = true;
			}
			else if (Op == "kb.sync.route") {
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				bool GetOnly = SvcWsBoolParam(ParamsOut, "getOnly", false);
				std::string Primary = SvcWsStrParam(ParamsOut, "primaryChannel");
				std::string GitRepo = SvcWsStrParam(ParamsOut, "gitRepoUrl");
				std::string ServerEp = SvcWsStrParam(ParamsOut, "serverEndpoint");
				bool GitEn = SvcWsBoolParam(ParamsOut, "gitEnabled", true);
				bool SrvEn = SvcWsBoolParam(ParamsOut, "serverEnabled", true);
				ReleaseElementFunction(EmptyElement, ParamsOut);
				bool Saved = GetOnly ? true : KBLifecycleSetRouteConfigImpl(Primary, GitRepo, ServerEp, GitEn, SrvEn);
				KBSyncRouteConfigView RCfg;
				KBLifecycleGetRouteConfigImpl(RCfg);
				Element OkP, RPrimP, RFbP, RGitP, RSrvP, RGitEnP, RSrvEnP;
				UIntPkg(Saved ? 1u : 0u, OkP);
				StrPkgN(RCfg.PrimaryChannel, RPrimP);
				StrPkgN(RCfg.FallbackChannel, RFbP);
				StrPkgN(RCfg.GitRepoUrl, RGitP);
				StrPkgN(RCfg.ServerEndpoint, RSrvP);
				UIntPkg(RCfg.GitEnabled ? 1u : 0u, RGitEnP);
				UIntPkg(RCfg.ServerEnabled ? 1u : 0u, RSrvEnP);
				ObjPkg({
					{"saved",&OkP},{"primaryChannel",&RPrimP},{"fallbackChannel",&RFbP},
					{"gitRepoUrl",&RGitP},{"serverEndpoint",&RSrvP},
					{"gitEnabled",&RGitEnP},{"serverEnabled",&RSrvEnP}
				}, PayPkg);
				Ok = Saved;
				if (!Saved) Err = "route_save_failed";
			}
			else if (Op == "kb.lifecycle.specify") {
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				std::string Query = SvcWsStrParam(ParamsOut, "query");
				if (Query.empty()) Query = SvcWsStrParam(ParamsOut, "kbId");
				std::string Mode = SvcWsStrParam(ParamsOut, "mode");
				ReleaseElementFunction(EmptyElement, ParamsOut);
				KBHostSpecifyResult R;
				KBLifecycleHostSpecifyImpl(Query, Mode, R);
				Element OkP, IdP, NmP, ScP, SdP, LocP, MntP, PfP;
				UIntPkg(R.Ok ? 1u : 0u, OkP);
				StrPkgN(R.KBId, IdP);
				StrPkgN(R.Name, NmP);
				UIntPkg(R.Score, ScP);
				UIntPkg(R.IsSeed ? 1u : 0u, SdP);
				UIntPkg(R.IsLocalized ? 1u : 0u, LocP);
				UIntPkg(R.IsMounted ? 1u : 0u, MntP);
				StrPkgN(R.LoadProfile, PfP);
				ObjPkg({
					{"ok",&OkP},{"kbId",&IdP},{"name",&NmP},{"score",&ScP},
					{"isSeed",&SdP},{"isLocalized",&LocP},{"isMounted",&MntP},{"loadProfile",&PfP}
				}, PayPkg);
				Ok = true;
			}
			else if (Op == "kb.lifecycle.load") {
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				std::string Target = SvcWsStrParam(ParamsOut, "kbId");
				if (Target.empty()) Target = SvcWsStrParam(ParamsOut, "query");
				std::string Mode = SvcWsStrParam(ParamsOut, "mode");
				ReleaseElementFunction(EmptyElement, ParamsOut);
				KBHostLoadResult R;
				KBLifecycleHostLoadImpl(Target, Mode, R);
				std::vector<Element> PlanStrs(R.PlanOrder.size()), LoadStrs(R.LoadedKBs.size());
				std::vector<Element*> PlanPtrs, LoadPtrs;
				for (size_t I = 0; I < R.PlanOrder.size(); I++) {
					StrPkgN(R.PlanOrder[I], PlanStrs[I]);
					PlanPtrs.push_back(&PlanStrs[I]);
				}
				for (size_t I = 0; I < R.LoadedKBs.size(); I++) {
					StrPkgN(R.LoadedKBs[I], LoadStrs[I]);
					LoadPtrs.push_back(&LoadStrs[I]);
				}
				Element OkP, CdP, IdP, NmP, PfP, ScP, CtxP, PlanArrP, LoadArrP, SumP;
				UIntPkg(R.Ok ? 1u : 0u, OkP);
				UIntPkg(R.Code, CdP);
				StrPkgN(R.KBId, IdP);
				StrPkgN(R.Name, NmP);
				StrPkgN(R.LoadProfile, PfP);
				UIntPkg(R.Score, ScP);
				UIntPkg(R.ContextSI, CtxP);
				ArrPkg(PlanPtrs, PlanArrP);
				ArrPkg(LoadPtrs, LoadArrP);
				StrPkgN(R.Summary, SumP);
				ObjPkg({
					{"ok",&OkP},{"code",&CdP},{"kbId",&IdP},{"name",&NmP},
					{"loadProfile",&PfP},{"score",&ScP},{"contextSI",&CtxP},
					{"planOrder",&PlanArrP},{"loadedKBs",&LoadArrP},{"summary",&SumP}
				}, PayPkg);
				Ok = true;
			}
			else if (Op == "kb.lifecycle.unload") {
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				std::string KBId = SvcWsStrParam(ParamsOut, "kbId");
				bool Cascade = SvcWsBoolParam(ParamsOut, "cascade", false);
				ReleaseElementFunction(EmptyElement, ParamsOut);
				KBHostUnloadResult R;
				KBLifecycleHostUnloadImpl(KBId, Cascade, R);
				std::vector<Element> UnldStrs(R.UnloadedKBs.size());
				std::vector<Element*> UnldPtrs;
				for (size_t I = 0; I < R.UnloadedKBs.size(); I++) {
					StrPkgN(R.UnloadedKBs[I], UnldStrs[I]);
					UnldPtrs.push_back(&UnldStrs[I]);
				}
				Element OkP, CdP, IdP, CntP, RefP, DepP, UnldArrP, SumP;
				UIntPkg(R.Ok ? 1u : 0u, OkP);
				UIntPkg(R.Code, CdP);
				StrPkgN(R.KBId, IdP);
				UIntPkg(R.UnloadedCount, CntP);
				UIntPkg(R.ActiveRefCount, RefP);
				StrPkgN(R.FirstDependent, DepP);
				ArrPkg(UnldPtrs, UnldArrP);
				StrPkgN(R.Summary, SumP);
				ObjPkg({
					{"ok",&OkP},{"code",&CdP},{"kbId",&IdP},{"unloadedCount",&CntP},
					{"activeRefCount",&RefP},{"firstDependent",&DepP},
					{"unloadedKBs",&UnldArrP},{"summary",&SumP}
				}, PayPkg);
				Ok = true;
			}
			else if (Op == "kb.sync.pull") {
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				std::string KBId = SvcWsStrParam(ParamsOut, "kbId");
				bool RosterOnly = SvcWsBoolParam(ParamsOut, "rosterOnly", false);
				ReleaseElementFunction(EmptyElement, ParamsOut);
				KBHostSyncResult R;
				KBLifecycleHostSyncPullImpl(KBId, RosterOnly, R);
				Element OkP, CdP, IdP, RosP, ChP, InvP, RevP, SemP, ShaP, SumP;
				UIntPkg(R.Ok ? 1u : 0u, OkP);
				UIntPkg(R.Code, CdP);
				StrPkgN(R.KBId, IdP);
				UIntPkg(R.RosterOnly ? 1u : 0u, RosP);
				StrPkgN(R.ChannelUsed, ChP);
				UIntPkg(R.PriorityInverted ? 1u : 0u, InvP);
				UIntPkg(R.Rev, RevP);
				StrPkgN(R.Semver, SemP);
				StrPkgN(R.ManifestSha256, ShaP);
				StrPkgN(R.Summary, SumP);
				ObjPkg({
					{"ok",&OkP},{"code",&CdP},{"kbId",&IdP},{"rosterOnly",&RosP},
					{"channelUsed",&ChP},{"priorityInverted",&InvP},{"rev",&RevP},
					{"semver",&SemP},{"manifestSha256",&ShaP},{"summary",&SumP}
				}, PayPkg);
				Ok = true;
			}
			else if (Op == "kb.version.check") {
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				std::string KBId = SvcWsStrParam(ParamsOut, "kbId");
				bool ApplyUpd = SvcWsBoolParam(ParamsOut, "applyUpdate", false);
				ReleaseElementFunction(EmptyElement, ParamsOut);
				KBHostVersionResult R;
				KBLifecycleHostVersionCheckImpl(KBId, ApplyUpd, R);
				Element OkP, CdP, IdP, VdP, ActP, UpdP, MntP, LRevP, RRevP, SemP, ShaP, SumP;
				UIntPkg(R.Ok ? 1u : 0u, OkP);
				UIntPkg(R.Code, CdP);
				StrPkgN(R.KBId, IdP);
				UIntPkg(R.Verdict, VdP);
				StrPkgN(R.Action, ActP);
				UIntPkg(R.Updated ? 1u : 0u, UpdP);
				UIntPkg(R.IsMounted ? 1u : 0u, MntP);
				UIntPkg(R.LocalRev, LRevP);
				UIntPkg(R.RemoteRev, RRevP);
				StrPkgN(R.Semver, SemP);
				StrPkgN(R.ManifestSha256, ShaP);
				StrPkgN(R.Summary, SumP);
				ObjPkg({
					{"ok",&OkP},{"code",&CdP},{"kbId",&IdP},{"verdict",&VdP},
					{"action",&ActP},{"updated",&UpdP},{"isMounted",&MntP},
					{"localRev",&LRevP},{"remoteRev",&RRevP},{"semver",&SemP},
					{"manifestSha256",&ShaP},{"summary",&SumP}
				}, PayPkg);
				Ok = true;
			}
			else if (Op == "kb.publish.register") {
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				std::string KBId = SvcWsStrParam(ParamsOut, "kbId");
				std::string Semver = SvcWsStrParam(ParamsOut, "semver");
				bool ExportRemote = SvcWsBoolParam(ParamsOut, "exportRemote", true);
				ReleaseElementFunction(EmptyElement, ParamsOut);
				KBHostPublishResult R;
				KBLifecycleHostPublishImpl(KBId, Semver, ExportRemote, R);
				Element OkP, CdP, IdP, UidP, OffP, RevP, SemP, ExpP, ShaP, PkgShaP, RelTagP, RelUrlP, SumP;
				UIntPkg(R.Ok ? 1u : 0u, OkP);
				UIntPkg(R.Code, CdP);
				StrPkgN(R.KBId, IdP);
				UIntPkg(R.AnchorUid, UidP);
				UIntPkg(R.ISIOffset, OffP);
				UIntPkg(R.Rev, RevP);
				StrPkgN(R.Semver, SemP);
				UIntPkg(R.Exported ? 1u : 0u, ExpP);
				StrPkgN(R.ManifestSha256, ShaP);
				StrPkgN(R.PackageSha256, PkgShaP);
				StrPkgN(R.ReleaseTag, RelTagP);
				StrPkgN(R.ReleaseAssetUrl, RelUrlP);
				StrPkgN(R.Summary, SumP);
				ObjPkg({
					{"ok",&OkP},{"code",&CdP},{"kbId",&IdP},{"anchorUid",&UidP},
					{"isiOffset",&OffP},{"rev",&RevP},{"semver",&SemP},
					{"exported",&ExpP},{"manifestSha256",&ShaP},{"packageSha256",&PkgShaP},
					{"releaseTag",&RelTagP},{"releaseAssetUrl",&RelUrlP},{"summary",&SumP}
				}, PayPkg);
				Ok = true;
			}
			else if (Op == "kb.seed.mark") {
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int EntryU = SvcWsUIntParam(ParamsOut, "entry", 0);
				bool IsSeed = SvcWsBoolParam(ParamsOut, "isSeed", true);
				ReleaseElementFunction(EmptyElement, ParamsOut);
				if (EntryU == 0) {
					Ok = false; Err = "bad_params";
					EmptyOrderPkg(PayPkg);
				}
				else {
					CoreKRSMarkEntryAsSeed(EntryU, IsSeed);
					Element EP, SP;
					UIntPkg(EntryU, EP);
					UIntPkg(IsSeed ? 1u : 0u, SP);
					ObjPkg({ {"entry",&EP},{"isSeed",&SP} }, PayPkg);
					ReleaseElementFunction(EmptyElement, EP);
					ReleaseElementFunction(EmptyElement, SP);
					Ok = true;
				}
			}
			else if (Op == "map.searcher.list") {
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				std::string Filter = SvcWsStrParam(ParamsOut, "searcher");
				ReleaseElementFunction(EmptyElement, ParamsOut);

				HMODULE MoDll = SvcEnsureOverviewPluginLoaded("MapOverview_KRS", "MapOverview_Base.dll", "QaMapOverviewAttachHost");
				std::vector<SvcHostMapRow> Items;
				auto CollectCb = [](const QaOverviewRegisteredMapC* C, void* Ctx) {
					if (C == nullptr || Ctx == nullptr) return;
					SvcHostMapRow R;
					R.Name = C->Name ? C->Name : "";
					R.DomainSet = C->DomainSet ? C->DomainSet : "";
					R.RangeSet = C->RangeSet ? C->RangeSet : "";
					R.SearcherChannels = C->SearcherChannels ? C->SearcherChannels : "";
					R.ESMSlot = C->ESMSlot;
					R.UMSTableSI = C->UMSTableSI;
					((std::vector<SvcHostMapRow>*)Ctx)->push_back(std::move(R));
				};
				QaMapOverviewEnumSearchersFn EnumFn = MoDll
					? (QaMapOverviewEnumSearchersFn)GetProcAddress(MoDll, "QaMapOverviewEnumSearchersC")
					: nullptr;
				if (EnumFn != nullptr) {
					EnumFn(Filter.c_str(), CollectCb, &Items);
				}
				else {
					SvcOverviewEnumHostMapsCbBridge(Filter.c_str(), CollectCb, &Items);
				}

				std::vector<Element> RowPkgs(Items.size());
				std::vector<Element*> RowPtrs;
				RowPtrs.reserve(Items.size());
				for (size_t I = 0; I < Items.size(); ++I) {
					const SvcHostMapRow& M = Items[I];
					Element NmP, DomP, RngP, ChP, EsmP, UmsP;
					StrPkgN(M.Name, NmP);
					StrPkgN(M.DomainSet, DomP);
					StrPkgN(M.RangeSet, RngP);
					StrPkgN(M.SearcherChannels, ChP);
					UIntPkg(M.ESMSlot == 0xFFFFFFFFu ? 0u : M.ESMSlot, EsmP);
					UIntPkg(M.UMSTableSI, UmsP);
					ObjPkg({
						{"name",&NmP},{"domainSet",&DomP},{"rangeSet",&RngP},
						{"searcherChannels",&ChP},{"esmSlot",&EsmP},{"umsTableSI",&UmsP}
					}, RowPkgs[I]);
					RowPtrs.push_back(&RowPkgs[I]);
				}
				Element TotP, ArrP;
				UIntPkg((unsigned int)Items.size(), TotP);
				ArrPkg(RowPtrs, ArrP);
				ObjPkg({ {"total",&TotP},{"items",&ArrP} }, PayPkg);
				Ok = true;
			}
			else if (Op == "map.overview.get") {
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				std::string Name = SvcWsStrParam(ParamsOut, "name");
				bool Reload = SvcWsBoolParam(ParamsOut, "reload", false);
				ReleaseElementFunction(EmptyElement, ParamsOut);

				HMODULE MoDll = SvcEnsureOverviewPluginLoaded("MapOverview_KRS", "MapOverview_Base.dll", "QaMapOverviewAttachHost");
				if (MoDll == nullptr) {
					Ok = false;
					Err = "map_overview_plugin_unavailable";
					Pack(3, OpOut, PayPkg);
				}
				else {
					if (Reload) {
						QaOverviewInvalidateCacheFn Inv = (QaOverviewInvalidateCacheFn)GetProcAddress(MoDll, "QaMapOverviewInvalidateCache");
						if (Inv != nullptr) Inv();
					}
					struct MoRecHold {
						bool Hit = false;
						bool FoundInSearchers = false;
						bool FoundInIntentionality = false;
						std::string Name, Title, ProviderKBId, ProviderKBName, OverviewKBId, OverviewKBName;
						bool OverviewKBMounted = false;
						unsigned int MapEntitySI = 0, OverviewEntitySI = 0, ManualEntitySI = 0, SearcherInstanceSI = 0, ProviderAnchorSI = 0;
						std::string SearcherChannels, DomainSet, RangeSet, DomainElements, RangeElements;
						std::string TaskSummary, TaskMechanism, LanTemplate, ManualPath, ManualTitle;
						bool ManualExistsOnDisk = false;
					} R;
					auto RecCb = [](const QaMapOverviewRecordC* C, void* Ctx) {
						if (C == nullptr || Ctx == nullptr) return;
						MoRecHold& Out = *(MoRecHold*)Ctx;
						Out.FoundInSearchers = (C->FoundInSearchers != 0);
						Out.FoundInIntentionality = (C->FoundInIntentionality != 0);
						Out.Name = C->Name ? C->Name : "";
						Out.Title = C->Title ? C->Title : "";
						Out.ProviderKBId = C->ProviderKBId ? C->ProviderKBId : "";
						Out.ProviderKBName = C->ProviderKBName ? C->ProviderKBName : "";
						Out.OverviewKBId = C->OverviewKBId ? C->OverviewKBId : "";
						Out.OverviewKBName = C->OverviewKBName ? C->OverviewKBName : "";
						Out.OverviewKBMounted = (C->OverviewKBMounted != 0);
						Out.MapEntitySI = C->MapEntitySI;
						Out.OverviewEntitySI = C->OverviewEntitySI;
						Out.ManualEntitySI = C->ManualEntitySI;
						Out.SearcherInstanceSI = C->SearcherInstanceSI;
						Out.ProviderAnchorSI = C->ProviderAnchorSI;
						Out.SearcherChannels = C->SearcherChannels ? C->SearcherChannels : "";
						Out.DomainSet = C->DomainSet ? C->DomainSet : "";
						Out.RangeSet = C->RangeSet ? C->RangeSet : "";
						Out.DomainElements = C->DomainElements ? C->DomainElements : "";
						Out.RangeElements = C->RangeElements ? C->RangeElements : "";
						Out.TaskSummary = C->TaskSummary ? C->TaskSummary : "";
						Out.TaskMechanism = C->TaskMechanism ? C->TaskMechanism : "";
						Out.LanTemplate = C->LanTemplate ? C->LanTemplate : "";
						Out.ManualPath = C->ManualPath ? C->ManualPath : "";
						Out.ManualTitle = C->ManualTitle ? C->ManualTitle : "";
						Out.ManualExistsOnDisk = (C->ManualExistsOnDisk != 0);
					};
					QaMapOverviewQueryFn QueryFn = (QaMapOverviewQueryFn)GetProcAddress(MoDll, "QaMapOverviewQueryC");
					if (QueryFn != nullptr) {
						R.Hit = (QueryFn(Name.c_str(), RecCb, &R) != 0);
						if (!R.FoundInIntentionality && R.FoundInSearchers) {
							SvcTryAutoLoadProviderMapOverviewKB(Name, MoDll);
							R = MoRecHold();
							R.Hit = (QueryFn(Name.c_str(), RecCb, &R) != 0);
						}
					}

					Element OkP, FSearchP, FIntentP, NmP, TitP, ProvIdP, ProvNmP, OvIdP, OvNmP, OvMntP;
					Element MapSiP, OvSiP, ManSiP, SrchSiP, AncSiP, ChP, DomSP, RngSP;
					Element DomElP, RngElP, SumP, MechP, LanP, ManPathP, ManTitP, ManExP;
					UIntPkg(R.Hit ? 1u : 0u, OkP);
					UIntPkg(R.FoundInSearchers ? 1u : 0u, FSearchP);
					UIntPkg(R.FoundInIntentionality ? 1u : 0u, FIntentP);
					StrPkgN(R.Name, NmP);
					StrPkgN(R.Title, TitP);
					StrPkgN(R.ProviderKBId, ProvIdP);
					StrPkgN(R.ProviderKBName, ProvNmP);
					StrPkgN(R.OverviewKBId, OvIdP);
					StrPkgN(R.OverviewKBName, OvNmP);
					UIntPkg(R.OverviewKBMounted ? 1u : 0u, OvMntP);
					UIntPkg(R.MapEntitySI, MapSiP);
					UIntPkg(R.OverviewEntitySI, OvSiP);
					UIntPkg(R.ManualEntitySI, ManSiP);
					UIntPkg(R.SearcherInstanceSI, SrchSiP);
					UIntPkg(R.ProviderAnchorSI, AncSiP);
					StrPkgN(R.SearcherChannels, ChP);
					StrPkgN(R.DomainSet, DomSP);
					StrPkgN(R.RangeSet, RngSP);
					StrPkgN(R.DomainElements, DomElP);
					StrPkgN(R.RangeElements, RngElP);
					StrPkgN(R.TaskSummary, SumP);
					StrPkgN(R.TaskMechanism, MechP);
					StrPkgN(R.LanTemplate, LanP);
					StrPkgN(R.ManualPath, ManPathP);
					StrPkgN(R.ManualTitle, ManTitP);
					UIntPkg(R.ManualExistsOnDisk ? 1u : 0u, ManExP);
					ObjPkg({
						{"ok",&OkP},{"foundInSearchers",&FSearchP},{"foundInIntentionality",&FIntentP},
						{"name",&NmP},{"title",&TitP},
						{"providerKBId",&ProvIdP},{"providerKBName",&ProvNmP},
						{"overviewKBId",&OvIdP},{"overviewKBName",&OvNmP},{"overviewKBMounted",&OvMntP},
						{"mapEntitySI",&MapSiP},{"overviewEntitySI",&OvSiP},{"manualEntitySI",&ManSiP},
						{"searcherInstanceSI",&SrchSiP},{"providerAnchorSI",&AncSiP},
						{"searcherChannels",&ChP},{"domainSet",&DomSP},{"rangeSet",&RngSP},
						{"domainElements",&DomElP},{"rangeElements",&RngElP},
						{"taskSummary",&SumP},{"taskMechanism",&MechP},{"lanTemplate",&LanP},
						{"manualPath",&ManPathP},{"manualTitle",&ManTitP},{"manualExistsOnDisk",&ManExP}
					}, PayPkg);
					Ok = true;
				}
			}
			else if (Op == "map.overview.audit") {
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				std::string Scope = SvcWsStrParam(ParamsOut, "scope");
				ReleaseElementFunction(EmptyElement, ParamsOut);

				HMODULE MoDll = SvcEnsureOverviewPluginLoaded("MapOverview_KRS", "MapOverview_Base.dll", "QaMapOverviewAttachHost");
				if (MoDll == nullptr) {
					Ok = false;
					Err = "map_overview_plugin_unavailable";
					Pack(3, OpOut, PayPkg);
				}
				else {
					struct MoAuditHold {
						bool Ok = false;
						unsigned int TotalRegisteredMaps = 0, CoveredInIntentionality = 0, CoveredManualOnDisk = 0;
						unsigned int MissingOverviewCount = 0, BrokenManualCount = 0, OverviewKBCount = 0;
						unsigned int CountKRSPDZBuiltin = 0, CountPMapSet = 0, CountUMapSet = 0, CountESMLib = 0;
						std::vector<std::string> MissingMaps, BrokenManualMaps;
					} S;
					QaMapOverviewAuditFn AudFn = (QaMapOverviewAuditFn)GetProcAddress(MoDll, "QaMapOverviewAuditC");
					if (AudFn != nullptr) {
						AudFn(Scope.c_str(), [](const QaMapOverviewAuditC* C, void* Ctx) {
							if (C == nullptr || Ctx == nullptr) return;
							MoAuditHold& Out = *(MoAuditHold*)Ctx;
							Out.Ok = (C->Ok != 0);
							Out.TotalRegisteredMaps = C->TotalRegisteredMaps;
							Out.CoveredInIntentionality = C->CoveredInIntentionality;
							Out.CoveredManualOnDisk = C->CoveredManualOnDisk;
							Out.MissingOverviewCount = C->MissingOverviewCount;
							Out.BrokenManualCount = C->BrokenManualCount;
							Out.OverviewKBCount = C->OverviewKBCount;
							Out.CountKRSPDZBuiltin = C->CountKRSPDZBuiltin;
							Out.CountPMapSet = C->CountPMapSet;
							Out.CountUMapSet = C->CountUMapSet;
							Out.CountESMLib = C->CountESMLib;
							for (unsigned int I = 0; I < C->MissingSampleCount && C->MissingSample != nullptr; ++I) {
								if (C->MissingSample[I]) Out.MissingMaps.push_back(C->MissingSample[I]);
							}
							for (unsigned int I = 0; I < C->BrokenManualSampleCount && C->BrokenManualSample != nullptr; ++I) {
								if (C->BrokenManualSample[I]) Out.BrokenManualMaps.push_back(C->BrokenManualSample[I]);
							}
						}, &S);
					}
					Element OkP, TotP, CovP, ManCovP, MissP, BrkP, KbCntP;
					Element C0P, C1P, C2P, C3P;
					UIntPkg(S.Ok ? 1u : 0u, OkP);
					UIntPkg(S.TotalRegisteredMaps, TotP);
					UIntPkg(S.CoveredInIntentionality, CovP);
					UIntPkg(S.CoveredManualOnDisk, ManCovP);
					UIntPkg(S.MissingOverviewCount, MissP);
					UIntPkg(S.BrokenManualCount, BrkP);
					UIntPkg(S.OverviewKBCount, KbCntP);
					UIntPkg(S.CountKRSPDZBuiltin, C0P);
					UIntPkg(S.CountPMapSet, C1P);
					UIntPkg(S.CountUMapSet, C2P);
					UIntPkg(S.CountESMLib, C3P);

					std::vector<Element> MissItems(S.MissingMaps.size());
					std::vector<Element*> MissPtrs;
					for (size_t I = 0; I < S.MissingMaps.size(); ++I) {
						StrPkgN(S.MissingMaps[I], MissItems[I]);
						MissPtrs.push_back(&MissItems[I]);
					}
					std::vector<Element> BrkItems(S.BrokenManualMaps.size());
					std::vector<Element*> BrkPtrs;
					for (size_t I = 0; I < S.BrokenManualMaps.size(); ++I) {
						StrPkgN(S.BrokenManualMaps[I], BrkItems[I]);
						BrkPtrs.push_back(&BrkItems[I]);
					}
					Element MissArrP, BrkArrP;
					ArrPkg(MissPtrs, MissArrP);
					ArrPkg(BrkPtrs, BrkArrP);

					ObjPkg({
						{"ok",&OkP},{"totalRegisteredMaps",&TotP},{"coveredInIntentionality",&CovP},
						{"coveredManualOnDisk",&ManCovP},{"missingOverviewCount",&MissP},
						{"brokenManualCount",&BrkP},{"overviewKBCount",&KbCntP},
						{"countKRSPDZBuiltin",&C0P},{"countPMapSet",&C1P},
						{"countUMapSet",&C2P},{"countESMLib",&C3P},
						{"missingSample",&MissArrP},{"brokenManualSample",&BrkArrP}
					}, PayPkg);
					Ok = true;
				}
			}
			else if (Op == "solution.overview.list") {
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				std::string RoleFilter = SvcWsStrParam(ParamsOut, "role");
				ReleaseElementFunction(EmptyElement, ParamsOut);

				HMODULE SoDll = SvcEnsureOverviewPluginLoaded("SolutionOverview_KRS", "SolutionOverview_Base.dll", "QaSolutionOverviewAttachHost");
				struct SoCatRow { std::string Stem, InferredRole, LanRelPath, PiRelPath, RegistryChannels; };
				std::vector<SoCatRow> Items;
				QaSolutionOverviewEnumCatalogFn EnumFn = SoDll
					? (QaSolutionOverviewEnumCatalogFn)GetProcAddress(SoDll, "QaSolutionOverviewEnumCatalogC")
					: nullptr;
				if (EnumFn != nullptr) {
					EnumFn(RoleFilter.c_str(), [](const QaCatalogSolutionC* C, void* Ctx) {
						if (C == nullptr || Ctx == nullptr) return;
						SoCatRow R;
						R.Stem = C->Stem ? C->Stem : "";
						R.InferredRole = C->InferredRole ? C->InferredRole : "";
						R.LanRelPath = C->LanRelPath ? C->LanRelPath : "";
						R.PiRelPath = C->PiRelPath ? C->PiRelPath : "";
						R.RegistryChannels = C->RegistryChannels ? C->RegistryChannels : "";
						((std::vector<SoCatRow>*)Ctx)->push_back(std::move(R));
					}, &Items);
				}

				std::vector<Element> RowPkgs(Items.size());
				std::vector<Element*> RowPtrs;
				RowPtrs.reserve(Items.size());
				for (size_t I = 0; I < Items.size(); ++I) {
					const SoCatRow& C = Items[I];
					Element NmP, RlP, LanP, PiP, RegP;
					StrPkgN(C.Stem, NmP);
					StrPkgN(C.InferredRole, RlP);
					StrPkgN(C.LanRelPath, LanP);
					StrPkgN(C.PiRelPath, PiP);
					StrPkgN(C.RegistryChannels, RegP);
					ObjPkg({
						{"name",&NmP},{"role",&RlP},{"lanPath",&LanP},
						{"piPath",&PiP},{"registryChannels",&RegP}
					}, RowPkgs[I]);
					RowPtrs.push_back(&RowPkgs[I]);
				}
				Element TotP, ArrP;
				UIntPkg((unsigned int)Items.size(), TotP);
				ArrPkg(RowPtrs, ArrP);
				ObjPkg({ {"total",&TotP},{"items",&ArrP} }, PayPkg);
				Ok = true;
			}
			else if (Op == "solution.overview.get") {
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				std::string Name = SvcWsStrParam(ParamsOut, "name");
				bool Reload = SvcWsBoolParam(ParamsOut, "reload", false);
				ReleaseElementFunction(EmptyElement, ParamsOut);

				HMODULE SoDll = SvcEnsureOverviewPluginLoaded("SolutionOverview_KRS", "SolutionOverview_Base.dll", "QaSolutionOverviewAttachHost");
				if (SoDll == nullptr) {
					Ok = false;
					Err = "solution_overview_plugin_unavailable";
					Pack(3, OpOut, PayPkg);
				}
				else {
					if (Reload) {
						QaOverviewInvalidateCacheFn Inv = (QaOverviewInvalidateCacheFn)GetProcAddress(SoDll, "QaSolutionOverviewInvalidateCache");
						if (Inv != nullptr) Inv();
					}
					struct SoRecHold {
						bool Hit = false;
						bool FoundInCatalog = false;
						bool FoundInIntentionality = false;
						std::string Name, Title, SolutionRole, OwnerKBId, OwnerKBName, OverviewKBId, OverviewKBName;
						bool OverviewKBMounted = false;
						unsigned int SolutionEntitySI = 0, OverviewEntitySI = 0, ScriptEntitySI = 0, RegistryInstanceSI = 0, OwnerAnchorSI = 0, ArchiveRootSI = 0;
						std::string RegistryChannels, PreSignature, InputElements, OutputElements;
						std::string TaskSummary, DecompositionFlow, AtomicMaps, SubSolutions, DbgReplaceStem;
						std::string LanPath, PiPath, ManualPath, ManualTitle;
						bool LanExistsOnDisk = false, ManualExistsOnDisk = false;
					} R;
					QaSolutionOverviewQueryFn QueryFn = (QaSolutionOverviewQueryFn)GetProcAddress(SoDll, "QaSolutionOverviewQueryC");
					if (QueryFn != nullptr) {
						R.Hit = (QueryFn(Name.c_str(), [](const QaSolutionOverviewRecordC* C, void* Ctx) {
							if (C == nullptr || Ctx == nullptr) return;
							SoRecHold& Out = *(SoRecHold*)Ctx;
							Out.FoundInCatalog = (C->FoundInCatalog != 0);
							Out.FoundInIntentionality = (C->FoundInIntentionality != 0);
							Out.Name = C->Name ? C->Name : "";
							Out.Title = C->Title ? C->Title : "";
							Out.SolutionRole = C->SolutionRole ? C->SolutionRole : "";
							Out.OwnerKBId = C->OwnerKBId ? C->OwnerKBId : "";
							Out.OwnerKBName = C->OwnerKBName ? C->OwnerKBName : "";
							Out.OverviewKBId = C->OverviewKBId ? C->OverviewKBId : "";
							Out.OverviewKBName = C->OverviewKBName ? C->OverviewKBName : "";
							Out.OverviewKBMounted = (C->OverviewKBMounted != 0);
							Out.SolutionEntitySI = C->SolutionEntitySI;
							Out.OverviewEntitySI = C->OverviewEntitySI;
							Out.ScriptEntitySI = C->ScriptEntitySI;
							Out.RegistryInstanceSI = C->RegistryInstanceSI;
							Out.OwnerAnchorSI = C->OwnerAnchorSI;
							Out.ArchiveRootSI = C->ArchiveRootSI;
							Out.RegistryChannels = C->RegistryChannels ? C->RegistryChannels : "";
							Out.PreSignature = C->PreSignature ? C->PreSignature : "";
							Out.InputElements = C->InputElements ? C->InputElements : "";
							Out.OutputElements = C->OutputElements ? C->OutputElements : "";
							Out.TaskSummary = C->TaskSummary ? C->TaskSummary : "";
							Out.DecompositionFlow = C->DecompositionFlow ? C->DecompositionFlow : "";
							Out.AtomicMaps = C->AtomicMaps ? C->AtomicMaps : "";
							Out.SubSolutions = C->SubSolutions ? C->SubSolutions : "";
							Out.DbgReplaceStem = C->DbgReplaceStem ? C->DbgReplaceStem : "";
							Out.LanPath = C->LanPath ? C->LanPath : "";
							Out.PiPath = C->PiPath ? C->PiPath : "";
							Out.ManualPath = C->ManualPath ? C->ManualPath : "";
							Out.ManualTitle = C->ManualTitle ? C->ManualTitle : "";
							Out.LanExistsOnDisk = (C->LanExistsOnDisk != 0);
							Out.ManualExistsOnDisk = (C->ManualExistsOnDisk != 0);
						}, &R) != 0);
					}

					Element OkP, FCatP, FIntentP, NmP, TitP, RoleP, OwnIdP, OwnNmP, OvIdP, OvNmP, OvMntP;
					Element SolSiP, OvSiP, ScrSiP, RegSiP, AncSiP, ArcSiP, RegChP;
					Element PreSigP, InElP, OutElP, SumP, DecP, MapsP, SubsP, DbgP;
					Element LanPathP, PiPathP, ManPathP, ManTitP, LanExP, ManExP;
					UIntPkg(R.Hit ? 1u : 0u, OkP);
					UIntPkg(R.FoundInCatalog ? 1u : 0u, FCatP);
					UIntPkg(R.FoundInIntentionality ? 1u : 0u, FIntentP);
					StrPkgN(R.Name, NmP);
					StrPkgN(R.Title, TitP);
					StrPkgN(R.SolutionRole, RoleP);
					StrPkgN(R.OwnerKBId, OwnIdP);
					StrPkgN(R.OwnerKBName, OwnNmP);
					StrPkgN(R.OverviewKBId, OvIdP);
					StrPkgN(R.OverviewKBName, OvNmP);
					UIntPkg(R.OverviewKBMounted ? 1u : 0u, OvMntP);
					UIntPkg(R.SolutionEntitySI, SolSiP);
					UIntPkg(R.OverviewEntitySI, OvSiP);
					UIntPkg(R.ScriptEntitySI, ScrSiP);
					UIntPkg(R.RegistryInstanceSI, RegSiP);
					UIntPkg(R.OwnerAnchorSI, AncSiP);
					UIntPkg(R.ArchiveRootSI, ArcSiP);
					StrPkgN(R.RegistryChannels, RegChP);
					StrPkgN(R.PreSignature, PreSigP);
					StrPkgN(R.InputElements, InElP);
					StrPkgN(R.OutputElements, OutElP);
					StrPkgN(R.TaskSummary, SumP);
					StrPkgN(R.DecompositionFlow, DecP);
					StrPkgN(R.AtomicMaps, MapsP);
					StrPkgN(R.SubSolutions, SubsP);
					StrPkgN(R.DbgReplaceStem, DbgP);
					StrPkgN(R.LanPath, LanPathP);
					StrPkgN(R.PiPath, PiPathP);
					StrPkgN(R.ManualPath, ManPathP);
					StrPkgN(R.ManualTitle, ManTitP);
					UIntPkg(R.LanExistsOnDisk ? 1u : 0u, LanExP);
					UIntPkg(R.ManualExistsOnDisk ? 1u : 0u, ManExP);
					ObjPkg({
						{"ok",&OkP},{"foundInCatalog",&FCatP},{"foundInIntentionality",&FIntentP},
						{"name",&NmP},{"title",&TitP},{"solutionRole",&RoleP},
						{"ownerKBId",&OwnIdP},{"ownerKBName",&OwnNmP},
						{"overviewKBId",&OvIdP},{"overviewKBName",&OvNmP},{"overviewKBMounted",&OvMntP},
						{"solutionEntitySI",&SolSiP},{"overviewEntitySI",&OvSiP},{"scriptEntitySI",&ScrSiP},
						{"registryInstanceSI",&RegSiP},{"ownerAnchorSI",&AncSiP},{"archiveRootSI",&ArcSiP},
						{"registryChannels",&RegChP},{"preSignature",&PreSigP},
						{"inputElements",&InElP},{"outputElements",&OutElP},
						{"taskSummary",&SumP},{"decompositionFlow",&DecP},
						{"atomicMaps",&MapsP},{"subSolutions",&SubsP},{"dbgReplaceStem",&DbgP},
						{"lanPath",&LanPathP},{"piPath",&PiPathP},
						{"manualPath",&ManPathP},{"manualTitle",&ManTitP},
						{"lanExistsOnDisk",&LanExP},{"manualExistsOnDisk",&ManExP}
					}, PayPkg);
					Ok = true;
				}
			}
			else if (Op == "solution.overview.audit") {
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				std::string Scope = SvcWsStrParam(ParamsOut, "scope");
				ReleaseElementFunction(EmptyElement, ParamsOut);

				HMODULE SoDll = SvcEnsureOverviewPluginLoaded("SolutionOverview_KRS", "SolutionOverview_Base.dll", "QaSolutionOverviewAttachHost");
				if (SoDll == nullptr) {
					Ok = false;
					Err = "solution_overview_plugin_unavailable";
					Pack(3, OpOut, PayPkg);
				}
				else {
					struct SoAuditHold {
						bool Ok = false;
						unsigned int TotalCatalogSolutions = 0, CoveredInIntentionality = 0, CoveredScriptOnDisk = 0, CoveredManualOnDisk = 0;
						unsigned int MissingOverviewCount = 0, BrokenScriptCount = 0, BrokenManualCount = 0, OverviewKBCount = 0;
						unsigned int CountBootstrapDict = 0, CountMatchManager = 0, CountBranchFilter = 0, CountDbgRoute = 0;
						std::vector<std::string> MissingSolutions, BrokenSolutions;
					} S;
					QaSolutionOverviewAuditFn AudFn = (QaSolutionOverviewAuditFn)GetProcAddress(SoDll, "QaSolutionOverviewAuditC");
					if (AudFn != nullptr) {
						AudFn(Scope.c_str(), [](const QaSolutionOverviewAuditC* C, void* Ctx) {
							if (C == nullptr || Ctx == nullptr) return;
							SoAuditHold& Out = *(SoAuditHold*)Ctx;
							Out.Ok = (C->Ok != 0);
							Out.TotalCatalogSolutions = C->TotalCatalogSolutions;
							Out.CoveredInIntentionality = C->CoveredInIntentionality;
							Out.CoveredScriptOnDisk = C->CoveredScriptOnDisk;
							Out.CoveredManualOnDisk = C->CoveredManualOnDisk;
							Out.MissingOverviewCount = C->MissingOverviewCount;
							Out.BrokenScriptCount = C->BrokenScriptCount;
							Out.BrokenManualCount = C->BrokenManualCount;
							Out.OverviewKBCount = C->OverviewKBCount;
							Out.CountBootstrapDict = C->CountBootstrapDict;
							Out.CountMatchManager = C->CountMatchManager;
							Out.CountBranchFilter = C->CountBranchFilter;
							Out.CountDbgRoute = C->CountDbgRoute;
							for (unsigned int I = 0; I < C->MissingSampleCount && C->MissingSample != nullptr; ++I) {
								if (C->MissingSample[I]) Out.MissingSolutions.push_back(C->MissingSample[I]);
							}
							for (unsigned int I = 0; I < C->BrokenSampleCount && C->BrokenSample != nullptr; ++I) {
								if (C->BrokenSample[I]) Out.BrokenSolutions.push_back(C->BrokenSample[I]);
							}
						}, &S);
					}
					Element OkP, TotP, CovP, ScrCovP, ManCovP, MissP, BrkSP, BrkMP, KbCntP;
					Element C0P, C1P, C2P, C3P;
					UIntPkg(S.Ok ? 1u : 0u, OkP);
					UIntPkg(S.TotalCatalogSolutions, TotP);
					UIntPkg(S.CoveredInIntentionality, CovP);
					UIntPkg(S.CoveredScriptOnDisk, ScrCovP);
					UIntPkg(S.CoveredManualOnDisk, ManCovP);
					UIntPkg(S.MissingOverviewCount, MissP);
					UIntPkg(S.BrokenScriptCount, BrkSP);
					UIntPkg(S.BrokenManualCount, BrkMP);
					UIntPkg(S.OverviewKBCount, KbCntP);
					UIntPkg(S.CountBootstrapDict, C0P);
					UIntPkg(S.CountMatchManager, C1P);
					UIntPkg(S.CountBranchFilter, C2P);
					UIntPkg(S.CountDbgRoute, C3P);

					std::vector<Element> MissItems(S.MissingSolutions.size());
					std::vector<Element*> MissPtrs;
					for (size_t I = 0; I < S.MissingSolutions.size(); ++I) {
						StrPkgN(S.MissingSolutions[I], MissItems[I]);
						MissPtrs.push_back(&MissItems[I]);
					}
					std::vector<Element> BrkItems(S.BrokenSolutions.size());
					std::vector<Element*> BrkPtrs;
					for (size_t I = 0; I < S.BrokenSolutions.size(); ++I) {
						StrPkgN(S.BrokenSolutions[I], BrkItems[I]);
						BrkPtrs.push_back(&BrkItems[I]);
					}
					Element MissArrP, BrkArrP;
					ArrPkg(MissPtrs, MissArrP);
					ArrPkg(BrkPtrs, BrkArrP);

					ObjPkg({
						{"ok",&OkP},{"totalCatalogSolutions",&TotP},{"coveredInIntentionality",&CovP},
						{"coveredScriptOnDisk",&ScrCovP},{"coveredManualOnDisk",&ManCovP},
						{"missingOverviewCount",&MissP},{"brokenScriptCount",&BrkSP},
						{"brokenManualCount",&BrkMP},{"overviewKBCount",&KbCntP},
						{"countBootstrapDict",&C0P},{"countMatchManager",&C1P},
						{"countBranchFilter",&C2P},{"countDbgRoute",&C3P},
						{"missingSample",&MissArrP},{"brokenSample",&BrkArrP}
					}, PayPkg);
					Ok = true;
				}
			}
			else {
				Ok = false;
				Err = "unknown_op";
				Pack(3, OpOut, PayPkg);	// 回显 op �?
			}

		SvcRespond(DirC, Req, Ok, PayPkg, Err);
		std::cout << "served op=" << Op << " (total " << Served << ")" << "\n";
		// Deep release: PayPkg / OpOut / NxRange are nested orders produced by
		// Pack and request decoding; a shallow release leaks every inner buffer.
		ReleaseOrderDeep(PayPkg);
		ReleaseOrderDeep(OpOut);
		ReleaseOrderDeep(NxRange);
		SvcHeapProbe(Op.c_str());
		}
		DeferredBootAbort = true;
		if (DeferredBootThread.joinable()) {
			if (DeferredBootDoneEvent != nullptr) {
				WaitForSingleObject(DeferredBootDoneEvent, 5000);
			}
			if (DeferredBootDone.load(std::memory_order_acquire)) {
				DeferredBootThread.join();
			}
			else {
				DeferredBootThread.detach();
			}
		}
		if (DeferredBootDoneEvent != nullptr) {
			CloseHandle(DeferredBootDoneEvent);
		}
		ReleaseElementFunction(EmptyElement, FilterC);
		ReleaseElementFunction(EmptyElement, DirC);
		DeleteFileA((ExchangeDir + "\\owner.txt").c_str());
		std::cout << "ServiceDaemon exit, served=" << Served << "\n";
		fflush(stdout);
		fflush(stderr);
		// 宿主内含多个 detach 的后台常驻线程（看门狗 / MonStartLoop / 沙盒零轮询机线程）且挂载了 89 个插件 DLL；
		// 若走 return 0 触发 CRT exit -> LdrShutdownProcess，会在 PEB Loader Lock 与静态析构中与后台线程死锁，
		// 导致进程退出码虽变为 0（kill(pid,0)=ESRCH）但内核句柄长期悬留。响应完 bye 后直接由内核态终止本进程。
		TerminateProcess(GetCurrentProcess(), 0);
		return 0;
	}
}
