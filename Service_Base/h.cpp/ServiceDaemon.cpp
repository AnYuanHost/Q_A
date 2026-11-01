#include"All_Service_Base.h"
#include"KRS_Base/h.cpp/All_KRS_Base.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include<mutex>
#include<set>

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"Fast_CMD/h.cpp/All_Fast_CMD.h"
#include"Intentionality/h.cpp/All_Intentionality.h"
#include"KRS_Lib/h.cpp/All_KRS_Lib.h"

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
#include"Service_Base/h.cpp/ServiceObjectIO.h"
#include"MapSearcher/h.cpp/UniversalMapSearcher.h"

// 服务常驻进程：持续认领交换目录请求并按 op 路由响应。
// 与 KRS/Data/KRS_Solution/ServiceInspireLoop.lan 脚本同构的宿主实现；
// 引擎侧解法装载接通后由脚本承担本循环。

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

	// {名包,值包} 序偶类型包（params 表项同构）。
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

	// ---- 便捷构造：字段值包 ----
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

	// 数组 = Order[N]{类型包}（子包按引用装入）。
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

	// 引擎驱动标志：ServiceDaemon 是否已把 KRSPDZ 投入 RecursionMain 轮转
	// （false 时问答流图为空属正常——服务请求由宿主 dispatch 循环处理）
	Element gSvcEngine;
	Element* gSvcEngineP = nullptr;
	bool gEngineDriven = false;


	unsigned long gEngineCrashCode = 0;
	void* gEngineCrashAddr = nullptr;
	// 引擎代次：Prepare/Redeploy 各 +1——崩溃指纹按代次归因，
	// 区分"部署瞬间崩"与"驱动中后期崩"。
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
		// 期一指纹落盘：{tick, gen, code, addr, sym} → svc_engine_crash.log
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

	// 引擎终态轻量复活：终态根因多为循环收尾残留——KRSPDZ_Exit 置真
	// 后主循环置 PDZ_End 退出，而重投问题（SvcLoopPost）滞留未执行。
	// 原地复位 Exit=false + RecursionState=PDZ_Recursion，重驱动后滞留
	// 问题执行完成自举重投，引擎接续运行；不重建引擎不动共享环境。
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
		// PDZ_Recursion=0（运行态；PollingDriven_Zero_Base.h 未入本编译单元）
		GetUIntElement(GetEleOrder(ROrder, KRSPDZ_RecursionState)) = 0;
		if (GetEleOrderSize(*gSvcEngineP) > KRSPDZ_Exit) {
			Element& ExE = GetEleOrder(*gSvcEngineP, KRSPDZ_Exit);
			if (ExE.KeySpace != nullptr && ExE.Size > 0) ExE.KeySpace[0] = 0;
		}
		return true;
	}

	// 引擎终态复活：KRSPDZ 主函数仅当 RecursionState==PDZ_End 或 Exit 置真
	// 才返回——返回即终态，重驱动空转无效。连续空转计数到阈值后释放旧
	// 引擎元素、重跑 Prepare（重部署 ServiceInspireLoop+服务项）。
	static Element* G_KbEnvP = nullptr;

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
			Element NewEngine;
			NewEngine &= GetEleOrder(PrepDomain, 1);
			ReleaseElementFunction(EmptyElement, gSvcEngine);
			gSvcEngine &= NewEngine;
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
				fprintf(stderr, "[ENG] SEH crash code=0x%08X addr=%p%s",
					gEngineCrashCode, gEngineCrashAddr, "\n");
				fflush(stderr);
				if (++CrashStreak >= 8) break;
				Sleep(50);
				continue;
			}
			CrashStreak = 0;
			// 实功判定：驱动耗时>5ms 视为跑过实际工作（复活后接续的循环
			// 会常驻主循环不返回），复位连击计数。
			if (GetTickCount64() - DriveT0 > 5) {
				IdleStreak = 0;
				ReviveTries = 0;
				continue;
			}
			// 空闲返回（PDZ_End）不等于退役：让出时间片后重驱动。
			// 两级恢复——先轻量复活（Exit/State 复位，滞留重投问题执行），
			// 复活无效累计到上限才升级全量重部署（非幂等，保留冷却）。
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

	// 服务专用引擎（0xFF00 引导语境体系内的 KRSPDZ 本体）：
	// 引擎线程驱动它跑 ServiceInspireLoop 脚本；inspect.flow/machine 优先读它。

	// 对象 = Order[N]{序偶包{name包,值包}}（params 表同构）。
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

	// 目录下 *.txt 计数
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

	// 枚举目录下子目录名（KRS 挂载点列表）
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

	// ===== 类型包拆包（只读视图，不取得所有权）=====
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

	// 序偶表对象按字段名取字段类型包（无则 nullptr）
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

	// {CoreKRSManager, CoreKRSDictionaries, 内核语境SI, EES} —— ServiceKBaseList 域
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
		ZeroElementFunction(EmptyElement, GetEleOrder(FDomain, 1));
		ReleaseElementFunction(EmptyElement, FDomain);
		ReleaseElementFunction(EmptyElement, NameC);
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
	using namespace Q_A;


	// ===== W3 工作区写链（ws.* 宿主 op）=====
	struct WsLibInfo {
		unsigned int Offset = 0;
		std::string Folder;
		bool Mounted = false;
	};

	// 语境 → 库定位：SubEES 页内最小对象 SI 取段偏移；文件夹经 exe 侧
	// 文件夹字典（挂载时已登记 [offset,+0xFFFF] 段映射）。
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
					if (GetUIntElement(UIntE) == 0) continue;
					if (GetUIntElement(UIntE) < MinSI) MinSI = GetUIntElement(UIntE);
				}
			}
			break;
		}
		if (Info.Mounted && MinSI != UINT_MAX) {
			Info.Offset = MinSI & 0xFFFF0000u;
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
				while (!Info.Folder.empty() &&
					(Info.Folder.back() == '\0' || Info.Folder.back() == '/' ||
						Info.Folder.back() == '\\')) {
					Info.Folder.pop_back();
				}
			}
			ZeroElementFunction(EmptyElement, FolderView);
			ReleaseElementFunction(EmptyElement, SIEle);
		}
		ReleaseElementFunction(EmptyElement, UIntE);
		return Info.Mounted && Info.Offset != 0 && !Info.Folder.empty();
	}

	// 宿主侧深拷贝能力：插件经此在宿主 CRT 堆内复制元素，
	// 使转移进宿主对象（PutIntentionalityObject &=）的材质归宿主所有。
	bool SvcWsCopyFunction(Element& Domain, Element& Range)
	{
		CopyElementFunction(Domain, Range);
		return true;
	}
	Map SvcWsCopy(&NullElementSet, &NullElementSet, SvcWsCopyFunction);

	// 宿主能力表：域末传给插件写原语的 Map 元素序（WSOP_* 索引与
	// Workshop_Base WsDetail 约定一致）。元素 KeySpace 直持宿主 Map 地址——
	// 插件侧经 GetMapElement 调回宿主函数，使元素分配/释放全部发生在宿主
	// CRT 堆内（直接调 EES/对象函数会因跨模块堆混用在写路径上腐化）。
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

	// 全局 UMSO 上按符号名调插件 Map（dll 经符号表桥接已注册）。
	// Out 为 Range 深拷贝；返回 false = 映射未注册或调用失败。
	bool SvcUMSCall(const char* Name, Element& Dom, Element& Out)
	{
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
			fprintf(stderr, "[UMS] %s sel=%p\r\n", Name, (void*)Sel.KeySpace);
			if (Sel.KeySpace != nullptr) {
				Map& M = *(Map*)Sel.KeySpace;
				Ok = M.MapActive != nullptr && M.MapActive(Dom, Out);
				fprintf(stderr, "[UMS] %s active=%d\r\n", Name, (int)Ok);
			}
		}
		catch (...) {
			Ok = false;
		}
		ZeroElementFunction(EmptyElement, Sel);	// 序偶值视图
		ReleaseElementFunction(EmptyElement, Pair);
		ReleaseElementFunction(EmptyElement, NameC);
		return Ok;
	}

	// 版本文件 <folder>\_version.txt 存 u32 十进制。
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

	// 快照根 <repo>\KRS\_snapshots\lib_<hexOffset>\（cwd = x64\Release）。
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

	// 事务 journal：<snap root>\_journal.txt 内存放快照目录名；
	// 提交开始前若发现残留则以该快照回滚库文件夹（崩溃恢复）。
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

	// 幂等缓存：最近 64 条 requestId → {version, applied}。
	struct WsIdemItem { std::string ReqId; unsigned int Version; unsigned int Applied; };
	std::deque<WsIdemItem> gWsIdem;

	// <folder>\<Offset+3>.txt → CannedData 质料 → ISID 元素（拥有）。
	bool SvcWsIsidFromFile(const std::string& Folder, unsigned int Offset, Element& IsidOut)
	{
		Element ObjEle;
		if (!SvcObjIO::ReadObjectFile(
			Folder + "\\" + std::to_string(Offset + 3) + ".txt", ObjEle)) {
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

	// 语境重挂：按活语境 SIID 对象重建 ISID 登出 → 从（已还原的）
	// 文件重建 ISID 重新登录。仅 ws.commit 回滚 / snapshot.restore 使用。
	void SvcWsReloadContext(Element& CtxSIEle, Element& EES,
		const std::string& Folder, unsigned int Offset)
	{
		// 1) 活 ISID：读语境内 SIID 对象（offset+3）的 CannedData（offset+2）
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
		// 2) 活 ISID → SI 集合（用于差集登出）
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

	// 3) 逐对象重载（不走 SystemLogin 的页扩容路径）：读文件 →
	//    已登录键 Put 覆盖；未登录 OrderOut 时 Login+Put。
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
					// 符号表=能力声明而非用户数据：restore 不得回退。
					// 语境内仍持运行版对象——直接写回文件，防下次重启
					// UMS 桥接丢失写原语。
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
				if (!SvcObjIO::ReadObjectFile(
					Folder + "\\" + std::to_string(U2) + ".txt", ObjEle)) {
					continue;	// 区间空洞/缺文件跳过
				}
				Element SIEle;
				GetUIntElement(UIntE) = U2;
				UIntToSuperIndexFunction(UIntE, SIEle);
				bool PutOk = false;
				// 先试覆盖（已登录键）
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
				// 未登录键：Login + Put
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

	// 4) 差集登出：活 ISID 有、新 ISID 没有的 SI → Logout 摘键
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

	// 库文件夹内已落盘对象的最大 SI（_version.txt 等非数字名解析为 0 自动忽略）。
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
		return M;
	}

	bool SvcWsFileExists(const std::string& Path)
	{
		DWORD A = GetFileAttributesA(Path.c_str());
		return A != INVALID_FILE_ATTRIBUTES && !(A & FILE_ATTRIBUTE_DIRECTORY);
	}

	// 读文本文件（失败返回空串）。
	std::string SvcWsReadText(const std::string& Path)
	{
		std::ifstream F(Path, std::ios::binary);
		if (!F.is_open()) return std::string();
		std::ostringstream SS;
		SS << F.rdbuf();
		return SS.str();
	}

	// 读档案对象的方案名（ShowStream=ISIOffset+4 名流）；失败空串。
	std::string SvcGbkToUtf8(const std::string& S);

	std::string SvcWsArchiveName(const std::string& Folder,
		unsigned int Offset, unsigned int ArchiveSI)
	{
		Element Obj, Mat;
		std::string Out;
		std::string Path = Folder;
		if (!Path.empty() && Path.back() != '\\' && Path.back() != '/')
			Path += '\\';
		if (SvcObjIO::ReadObjectFile(Path + std::to_string(ArchiveSI) + ".txt", Obj) &&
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

	// CRC32（IEEE 802.3）——zip 打包用。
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

	// stored（无压缩）zip 打包。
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

	// base64 编码。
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

	// hex 解码（"01000000..."→原始字节）——kb.obj.put dataHex 二进制质料通道，
	// 服务层参数解码；内核写路径仍走原 Range[4] 字节流槽（Size 语义无 NUL 依赖）。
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
	// 读对象指定 SI 槽的 SI 值（失败返回 0）。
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

	// 收集档案方案对象组 SI 集（archive→info→fmap/smap→fmi/smi+prm）。
	// 与 SolutionArchiveReadFromFolder 同槽链；返回去重后的 SI 序。
	std::vector<unsigned int> SvcWsArchiveObjects(const std::string& Folder,
		unsigned int Offset, unsigned int ArchiveSI)
	{
		using namespace IntentionalitySuperIndex;
		// SA_* 槽位值（SolutionArchive_Struct 同值，直写防头依赖）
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
			if (SvcObjIO::ReadObjectFile(Dir + std::to_string(SI) + ".txt", Obj)) {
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

	// op/方案名安全字符（与 Workshop Ws5Detail::SafeName 同规则）。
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

	// params 序表（Order[N]{名值序偶包}）按键取字段值包（借用）。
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

	std::string SvcWsStrParam(Element& ParamsOut, const char* Key)
	{
		Element* V = SvcWsParam(ParamsOut, Key);
		if (V != nullptr && TPType(*V) == 3 && TPContent(*V).KeySpace != nullptr) {
			return TPContent(*V).KeySpace;
		}
		return "";
	}


	// ==== AssistKBOp：辅助知识库方案调用的内核知识库操作入口 ====
	// .lan 方案以 (Op名, params元素) 调用，按 op 分发到 Fast_CMD 服务函数；
	// Range 回填 {okBool,payload,errStr} 供 ServiceRespond 直接下发。



	// ==== 质料类型知识库：懒初始化确保 ====
	// 提供 5 个意向性对象：MaterialType(质料类型) / UInt(无符号整型) /
	//   SuperIndex(超索引) / Bool(布尔类型) / TextStream(文本流类型)。
	// Out[6] = {entry, matType, uint, si, bool, text}（全为 SI UInt）。
	static bool EnsureMaterialTypeKRS(unsigned int Out[6], const char*& Stage)
	{
		Stage = "env";
		if (G_KbEnvP == nullptr) return false;
		memset(Out, 0, sizeof(unsigned int) * 6);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		unsigned int EntryU = 0;

		// 1) 已登记项按目录 basename 匹配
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
					// 登记项残留但库目录已失：注销后走新建路径
					Element UU, UP;
					MakeUIntE(2, UU); UIntNewElementOrderFunction(UU, UP);
					ReleaseElementFunction(EmptyElement, UU);
					MakeUIntE(EU, GetEleOrder(UP, 0));
					try { CoreKRSUnregisterServiceFunction(*G_KbEnvP, UP); } catch (...) {}
					ReleaseElementFunction(EmptyElement, UP);
				}
			}
		}

		// 2) 未登记 → 创建目录骨架 + 登记 + 挂载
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
			ZeroElementFunction(EmptyElement, Rng);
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

		// 3) 确保挂载
		{
			Element U, P2;
			MakeUIntE(2, U); UIntNewElementOrderFunction(U, P2);
			ReleaseElementFunction(EmptyElement, U);
			MakeUIntE(EntryU, GetEleOrder(P2, 0));
			try { CoreKRSMountServiceFunction(*G_KbEnvP, P2); } catch (...) {}
			ReleaseElementFunction(EmptyElement, P2);
		}

		Stage = "ctx";
		// 4) 语境 SI → 枚举对象按 ShowStream 名匹配，缺失则创建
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
			try { Ok2 = CoreKRSObjectOpServiceFunction(*G_KbEnvP, Params); } catch (...) {}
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
			// 跨库质性引用：quality 为"目标库SI 目标对象SI"双值串 → 经本库符号表解析为本库符号SI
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
					// 扫描 KRS 各库目录首文件 SI 标记已占用段，取首个空闲段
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
					ZeroElementFunction(EmptyElement, Rng);
					ReleaseElementFunction(EmptyElement, Params);
					if (!Built) { Err = "kb_create_failed"; goto done; }
					MakeUIntE(5, U); UIntNewElementOrderFunction(U, Params);
					ReleaseElementFunction(EmptyElement, U);
					MakeBytesE(Nm.c_str(), (unsigned int)Nm.size() + 1, GetEleOrder(Params, 0));
					MakeBytesE(Fd.c_str(), (unsigned int)Fd.size() + 1, GetEleOrder(Params, 1));
					MakeBytesE((std::to_string(Off + 3) + ".txt").c_str(),
						(unsigned int)std::to_string(Off + 3).size() + 5, GetEleOrder(Params, 2));
					MakeBytesE("", 1, GetEleOrder(Params, 3));
					MakeUIntE(0, GetEleOrder(Params, 4));
					bool Reg = CoreKRSRegisterServiceFunction(*G_KbEnvP, Params);
					unsigned int ES = GetEleOrder(Params, 4).KeySpace != nullptr ?
						GetUIntElement(GetEleOrder(Params, 4)) : 0;
					ReleaseElementFunction(EmptyElement, Params);
					if (!Reg) { Err = "kb_register_failed"; goto done; }
					{
						// 新建库默认合并格式：登记后立即转换为单文件存储。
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
					// 目录已登记 → 直接挂载该登记项（避免同库双登记致管理器错乱）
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
					WIN32_FIND_DATAA Fd2; unsigned int MinSI = 0;
					std::string Pat = Fd;
					if (Pat.back() != '\\' && Pat.back() != '/') Pat += '\\';
					HANDLE H = FindFirstFileA((Pat + "*.txt").c_str(), &Fd2);
					if (H != INVALID_HANDLE_VALUE) {
						do {
							unsigned int V = (unsigned int)strtoul(Fd2.cFileName, nullptr, 10);
							if (V && (!MinSI || V < MinSI)) MinSI = V;
						} while (FindNextFileA(H, &Fd2));
						FindClose(H);
					}
					unsigned int FOff = MinSI & 0xffff0000;
					if (!FOff) { Err = "bad_folder"; goto done; }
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
				}
				else { Err = "bad_params"; goto done; }
				loadout:
				Element EP; UIntPkg(EntryU, EP);
				ObjPkg({ {"entry",&EP} }, PayPkg);
				ReleaseElementFunction(EmptyElement, EP); Ok = true;
			}
			else if (Op == "kb.obj.create" || Op == "kb.obj.remove" ||
				Op == "kb.obj.put" || Op == "kb.obj.slot.remove") {
				unsigned int OC = Op == "kb.obj.create" ? 1u : Op == "kb.obj.remove" ? 2u :
					Op == "kb.obj.put" ? 3u : 4u;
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
				try { R = CoreKRSObjectOpServiceFunction(*G_KbEnvP, Params); }
				catch (...) { }
				unsigned int Out = GetEleOrder(Params, 5).KeySpace != nullptr ?
					GetUIntElement(GetEleOrder(Params, 5)) : 0;
				ReleaseElementFunction(EmptyElement, Params);
				if (!R) { Err = "kb_obj_failed"; goto done; }
				if (OC == 1) { Element SP; UIntPkg(Out, SP); ObjPkg({ {"si",&SP} }, PayPkg); ReleaseElementFunction(EmptyElement, SP); }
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
				// {entry, si} → 查质性的质料类型标注；si 支持 "A B" 跨库串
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
						// 覆盖同名目录行（去重）：登记项的目录 basename 与扫描行 dir 一致即替换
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

	// 对象包字段（TagOrder 序偶表内）取字符串 / UInt。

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

	// 质料包 {t:"si"|"str"|"bytes"|"uint"|"bool", v} → 元素（拥有）。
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

	// pairs 值包（TagOrder 数组 {q,t,v}）→ 元素序 [{SI, 质料}]（拥有）。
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
						// 兼容 {q,t,v} 平铺形态——把 It 直接当质料包解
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

	// ctx 语境卡：{name,desc,count,types:{},params:[{name,type,value,context,from}]}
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

	// 单个语境参数行 {name,type,value,context,from}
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

	// inspect.snapshot 载荷：真实内核服务运行数据（前端页字段同名）
	// KbDomainP 非空时经 ServiceKBaseList 读内核已装载知识库登记表。
	void BuildInspectPayload(const std::string& ExchangeDir, unsigned int Served,
		unsigned long long T0, Element* KbDomainP, Element* EnvP, Element& PayPkg)
	{
		unsigned int Pending = CountTxt(ExchangeDir + "\\requests\\*.req");
		unsigned int Responded = CountTxt(ExchangeDir + "\\responses\\*.rsp");

		// 已装载知识库登记表（内核语境读取；内核未装载时目录扫描兜底）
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

		// ---- contexts：真实语境注册表（EES[EESSubEES] 遍历） ----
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

	// ---- machines：真实 KRSPDZ 引擎状态 ----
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

	// ---- questionFlow + flow：真实问答流图扫描 ----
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


		// ---- 顶层序偶表 ----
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

	// kbase.list 载荷：内核侧挂载点枚举 [{id,name,kind,path,objects}]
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

	// 服务守护入口：返回进程退出码。inspect.snapshot 返回运行时快照序偶表。
	int ServiceDaemonMain(bool Sandbox)
	{
		// SEH→C++ 异常翻译：插件/对象读路径的访问冲突收敛到既有 catch(...)，
		// 不再穿透杀进程。引擎线程自有 SEH 钩子不受影响（线程局部优先）。
		_set_se_translator([](unsigned int, EXCEPTION_POINTERS*) {
			throw std::runtime_error("SEH in service op");
		});
		const std::string ExchangeDir = "..\\..\\KRS\\Service_Exchange";
		CreateDirectoryA(ExchangeDir.c_str(), nullptr);
		CreateDirectoryA((ExchangeDir + "\\requests").c_str(), nullptr);
		CreateDirectoryA((ExchangeDir + "\\responses").c_str(), nullptr);
		const unsigned long long T0 = GetTickCount64();
		unsigned int Served = 0;
		std::cout << std::unitbuf;
		std::cout << "ServiceDaemon listening: " << ExchangeDir << "\n";

		// ===== 内核初始化 + 知识库装载（与 Q_A_Start 标准启动同序）=====
		// 装载后 KRS 登记项语境槽非空；失败时降级为静态/目录扫描数据。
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

			std::cout << "[init] load-dict...\n";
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
			std::cout << "[init] dict done\n";
			ReleaseElementFunction(EmptyElement, LoadRange);
			ReleaseElementFunction(EmptyElement, UIntE);

			MakeKbDomain(Environment, KbDomain);
			KbDomainP = &KbDomain;
			G_KbEnvP = &Environment;
			std::cout << "kernel dictionaries loaded\n";

			// ===== 服务专用引擎装配：0xFF00 引导体系 + 部署 ServiceInspireLoop =====
			// 成功则起引擎线程跑 RecursionMain（脚本自轮询请求、按 op 过滤认领）；
			// 失败保持宿主 dispatch 单轨。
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
					gEngineDriven = true;
					gEngineGeneration++;
					std::thread EngineThread([]() {
						RunSvcEngineGuarded();
					});
					EngineThread.detach();
					std::cout << "service engine thread started\n";
					// 登记 AssistKBOp 到 UMS（.lan 方案经引擎 MapSearcher→UMS 按名调用）。
					// 仿 CoreKRSConstructMapUMS 形状：三槽 {SI, Order{名,Map}, Parameter{N}}，
					// 经 LoginUniversalMapSearcherOrderFunction 追加进全局 UMSO。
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
						fprintf(stderr, "[UMS] AssistKBOpCall registered\n");
					}
					catch (...) {
						fprintf(stderr, "[UMS] AssistKBOpCall register failed\n");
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
		catch (...) {
			std::cout << "kernel init failed; degraded to static data\n";
		}

		Element DirC;
		MakeBytesE(ExchangeDir.c_str(), (unsigned int)ExchangeDir.size() + 1, DirC);

		Element FilterC;
		{
			// Host dispatch denies the ops served by the dedicated engine
			// (engine filter allows them): ping/echo/shutdown + inspect.qflow.
			// deny 名单由路由表条目生成——引擎认领哪些 op，宿主就
			// 避开哪些，单源防双轨漂移。路由表读不到时回退硬编码。
			std::string DenyStr = "!";
			{
				// 与引擎认领单源：SvcRoutes 实载条目名（prepare 时装填，
				// 避免此处再次读路由文件产生启动期瞬态失败→宿主偷单）。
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
		while (!Exit) {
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
			ServiceRequestNextFunction(NxDomain, NxRange);
			ReleaseElementFunction(EmptyElement, TimeoutC);
			ReleaseElementFunction(EmptyElement, NxDomain);

			Element& FoundE = GetEleOrder(NxRange, 0);
			bool Found = FoundE.Size != 0 && FoundE.KeySpace != nullptr && GetBoolElement(FoundE);
			if (!Found) {
				ReleaseElementFunction(EmptyElement, NxRange);
				continue;
			}
			Served++;
			Element& Req = GetEleOrder(NxRange, 1);

			// KbDomain 借用视图按请求重绑：运行期字典/管理器被重建时
			// （LoadCoreKRSManagement 替换 env 槽内容）旧借用视图指向过期数据。
			if (KbDomainP != nullptr) {
				GetEleOrder(KbDomain, 0) |= GetEleOrder(Environment, Environment::CoreKRSManager);
				GetEleOrder(KbDomain, 1) |= GetEleOrder(Environment, Environment::CoreKRSDictionaries);
				GetEleOrder(KbDomain, 2) |= GetEleOrder(Environment, Environment::CoreKRSSuperIndex);
				GetEleOrder(KbDomain, 3) |= GetEleOrder(Environment, Environment::EES);
			}

			Element OpOut;
			SvcField(Req, "op", OpOut);
			std::string Op = OpOut.KeySpace ? std::string(OpOut.KeySpace, OpOut.Size - 1) : "";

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
				// Domain = {EES, 内核语境SI} → 语境注册表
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
				// Domain = {KRSPDZ} → 问答流图 {nodes,edges,counts}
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
				// Domain = {KRSPDZ, served} → 轮询机状态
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
					BuildKbaseList(PayPkg);	// 内核未装载时目录扫描兜底
				}
			}
			else if (Op == "kbase.objects") {
				// params {context:UInt} → 遍历语境 SubEES 的 SISOrder → [{si,name}]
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
				// {context, si} → {si,name,size,pairs:[{q,t,v}]} 单对象全表读
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int CtxU = SvcWsUIntParam(ParamsOut, "context", 0);
				unsigned int ObjU = SvcWsUIntParam(ParamsOut, "si", 0);
				bool Done = false;
				if (CtxU != 0 && ObjU != 0 && KbDomainP != nullptr) {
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
				// {context} → {context,offset,writable,version,folder}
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
						MakeBoolE(CtxU != 2, B);	// 内核语境拒绝写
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
				// {context} → [{id}]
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
				// 事务：journal残留恢复 → guard → 版本核对 → journal+快照
				//       → 逐op → persist → version++ → 清 journal；失败全量回滚。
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
					// journal 残留 → 先回滚到上一个已提交快照
					{
						std::string Pending;
						if (SvcWsJournalRead(LI.Offset, Pending)) {
							SvcWsCopyTree(Pending, LI.Folder);
							SvcWsJournalClear(LI.Offset);
							// 活语境与文件已不一致——作废 ISM 并重挂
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

					// 写守卫：WorkshopGuard Map 优先；桥接缺失回退"非内核语境"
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
						// journal + 快照（先复制再写 journal）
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
									ZeroElementFunction(EmptyElement, Rng);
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
									ZeroElementFunction(EmptyElement, Rng);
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
				// {context, snapshot} → 快照覆盖库文件夹 + ISM 作废 + 语境重挂 + version++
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
				// {context,lan,pi[,name,archiveSI]} → 编译校验 / 编译+归档+区间扩展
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
				if (!Mounted) {
					// direct folder/offset path: archive into a data-type KB
					// that has no mounted context (e.g. Assist_KRS).
					Element RePrm;
					SvcField(Req, "params", RePrm);
					std::string DF = SvcWsStrParam(RePrm, "kbFolder");
					unsigned int DO = SvcWsUIntParam(RePrm, "kbOffset", 0);
					ReleaseElementFunction(EmptyElement, RePrm);
					if (!DF.empty() && DO != 0 && (DO & 0xFFFFu) == 0) {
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
					MakeBytesE(Lan.c_str(), (unsigned int)Lan.size(), GetEleOrder(Dom, 0));
					MakeBytesE(Pi.c_str(), (unsigned int)Pi.size(), GetEleOrder(Dom, 1));
					// 仅归档路径需要保留 SLM（移交归档 Map 消费），校验路径在 DLL 内释放
					Element KB;
					MakeBoolE(Op == "ws.sol.archive", KB);
					GetEleOrder(Dom, 2) |= KB;
					ReleaseElementFunction(EmptyElement, KB);
					ZeroElementFunction(EmptyElement, Rng);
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
						// 归档：档案槽自动/指定（offset+40..47），伴随对象自最大 SI+1 起
						unsigned int Arch = ArchReq;
						if (Arch == 0) {
							for (unsigned int S = LI.Offset + 40; S <= LI.Offset + 127; S++) {
								if (!SvcWsFileExists(LI.Folder + "/" +
									std::to_string(S) + ".txt")) { Arch = S; break; }
							}
						}
						unsigned int Cursor = SvcWsMaxSI(LI.Folder) + 1;
						bool BadSI = Arch < LI.Offset + 40 || Arch > LI.Offset + 127 ||
							SvcWsFileExists(LI.Folder + "/" +
							std::to_string(Arch) + ".txt");
						if (Arch == 0 || BadSI) {
							Ok = false; Err = "archive_si_unavailable";
							Element EmptyP;
							EmptyOrderPkg(EmptyP);
							PayPkg &= EmptyP;
							// SLM 未消费——置空防宿主跨堆释放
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
							unsigned int EndSI = GetEleOrderSize(ARng) >= 2 &&
								GetEleOrder(ARng, 1).KeySpace != nullptr ?
								GetUIntElement(GetEleOrder(ARng, 1)) : 0;
							if (AOk) {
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
							// SLM 已由归档 Map 在 DLL 内消费；保险置空再释放壳
							ZeroElementFunction(EmptyElement, GetEleOrder(ADom, 3));
							ZeroElementFunction(EmptyElement, ARng);
							ReleaseElementFunction(EmptyElement, ADom);
						}
					}
					ZeroElementFunction(EmptyElement, Rng);
					ReleaseElementFunction(EmptyElement, Dom);
				}
			}
			else if (Op == "ws.route.register") {
				// {op,archiveSI,flags=1} → {registered}：改写 Service 路由表对象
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
					ZeroElementFunction(EmptyElement, Rng);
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
					ZeroElementFunction(EmptyElement, Rng);
					ReleaseElementFunction(EmptyElement, Dom);
				}
			}
			else if (Op == "ws.kb.create") {
				// {folder,offset,name} → {created}：新建数据型知识库（4 管理对象+基础信息+空符号表）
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
					ZeroElementFunction(EmptyElement, Rng);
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
					ZeroElementFunction(EmptyElement, Rng);
					ReleaseElementFunction(EmptyElement, Dom);
				}
			}
			else if (Op == "assist.kb.create") {
				// {name,folder,offset,relative?,dll?} → {created,entry}：
				// 指定地址新建数据型知识库（WorkshopKRSCreate 骨架）→
				// 非交互内核登记（入口对象+启动信息链）→ 依赖优先挂载 → 字典落盘。
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				std::string Fd = SvcWsStrParam(ParamsOut, "folder");
				std::string Nm = SvcWsStrParam(ParamsOut, "name");
				std::string Rel = SvcWsStrParam(ParamsOut, "relative");
				std::string Dll = SvcWsStrParam(ParamsOut, "dll");
				unsigned int Off = SvcWsUIntParam(ParamsOut, "offset", 0);
				ReleaseElementFunction(EmptyElement, ParamsOut);

				// offset 省略(0) → 扫全部库目录已用段，取首个空闲 0x10000 段。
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
					}
					for (unsigned int Seg = 0x20000u; Seg < 0xFF0000u; Seg += 0x10000u) {
						if (!UsedSegs.count(Seg)) { Off = Seg; break; }
					}
				}
				if (Rel.empty()) Rel = std::to_string(Off + 3) + ".txt";

				bool Collide = false;
				if (!Fd.empty() && Off != 0 && (Off & 0xFFFFu) == 0 && Off > 0x10000u) {
					// 段冲突检查：任一已存在库目录含 <Off>.txt/<Off+3>.txt 即冲突。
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
					// a) 骨架：WorkshopKRSCreate {文件夹流, 偏移, 名流} → Bool。
					Element Dom, Rng, U;
					MakeUIntE(3, U);
					UIntNewElementOrderFunction(U, Dom);
					ReleaseElementFunction(EmptyElement, U);
					MakeBytesE(Fd.c_str(), (unsigned int)Fd.size() + 1, GetEleOrder(Dom, 0));
					MakeUIntE(Off, GetEleOrder(Dom, 1));
					MakeBytesE(Nm.c_str(), (unsigned int)Nm.size() + 1, GetEleOrder(Dom, 2));
					ZeroElementFunction(EmptyElement, Rng);
					bool R2 = SvcUMSCall("WorkshopKRSCreate", Dom, Rng) &&
						Rng.KeySpace != nullptr && GetBoolElement(Rng);
					ZeroElementFunction(EmptyElement, Rng);
					ReleaseElementFunction(EmptyElement, Dom);

					if (!R2) {
						Ok = false; Err = "kb_create_failed";
						Element EmptyP;
						EmptyOrderPkg(EmptyP);
						PayPkg &= EmptyP;
					}
					else {
						// b) 内核登记：Range = {名流(GBK), 文件夹流, 相对地址流,
						//    Dll地址流, 回填UInt}。
						Element Prms, U5;
						MakeUIntE(5, U5);
						UIntNewElementOrderFunction(U5, Prms);
						ReleaseElementFunction(EmptyElement, U5);

						// UTF-8 名 → UTF-16 → GBK 名流。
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

						bool R3 = false;
						try {
							R3 = CoreKRSRegisterServiceFunction(Environment, Prms);
						}
						catch (Element&) {
						}
						unsigned int EntryU =
							GetEleOrder(Prms, 4).KeySpace != nullptr ?
							GetUIntElement(GetEleOrder(Prms, 4)) : 0;
						ReleaseElementFunction(EmptyElement, Prms);

						if (!R3 || EntryU == 0) {
							Ok = false; Err = "kb_register_failed";
							Element EmptyP;
							EmptyOrderPkg(EmptyP);
							PayPkg &= EmptyP;
						}
						else {
							// 新建库默认合并格式。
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
			else if (Op == "assist.kb.unregister") {
				// {entry} → {unregistered}：运行时语境卸载 → 入口链递归注销 →
				// 字典/管理器摘除 → 字典落盘；库文件夹保留。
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
				// {entry}→已登记项挂载；{folder[,name,offset]}→已有库目录登记+挂载。
				// 返回 {loaded,entry,mounted}。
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
						// 目录登记：由 *.txt 文件名推导段基址（最小 SI & ~0xFFFF）。
						if (Off == 0) {
							std::string Dir = Fd;
							if (!Dir.empty() && Dir.back() != '\\' && Dir.back() != '/') Dir += '\\';
							unsigned int MinSI = 0;
							WIN32_FIND_DATAA Fd2;
							HANDLE H = FindFirstFileA((Dir + "*.txt").c_str(), &Fd2);
							if (H != INVALID_HANDLE_VALUE) {
								do {
									unsigned int V = (unsigned int)atoi(Fd2.cFileName);
									if (V >= 0x10000u && (MinSI == 0 || V < MinSI)) MinSI = V;
								} while (FindNextFileA(H, &Fd2));
								FindClose(H);
							}
							Off = MinSI & 0xFFFF0000u;
						}
						if (Nm.empty()) {
							Nm = Fd;
							while (!Nm.empty() && (Nm.back() == '\\' || Nm.back() == '/')) Nm.pop_back();
							size_t K = Nm.find_last_of("\\/");
							if (K != std::string::npos) Nm = Nm.substr(K + 1);
						}
						if (Off != 0 && !Nm.empty()) {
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
								R2 = CoreKRSRegisterServiceFunction(Environment, Prms);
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
							CoreKRSMountServiceFunction(Environment, Prms);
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
			else if (Op == "kbase.dirs") {
				// 枚举 KRS\ 下库目录 + 内核登记状态合并：
				// → [{dir,folder,offset,registered,mounted,entry,name}]
				std::vector<Element> Rows;
				std::vector<std::string> RowDirs;
				// a) 已登记项：manager 页遍历 → EntryInfo 解析文件夹。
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
				// b) 未登记库目录：不在 RegDirs 的 *_KRS 目录。
				for (const std::string& D : ListDirs("..\\..\\KRS\\*")) {
					if (D.size() < 4 || D.compare(D.size() - 4, 4, "_KRS") != 0) continue;
					bool Dup = false;
					for (size_t q = 0; q < RowDirs.size(); ++q)
						if (RowDirs[q] == D) { Dup = true; break; }
					if (Dup) continue;
					unsigned int MinSI = 0;
					std::string Dir = "..\\..\\KRS\\" + D + "\\";
					WIN32_FIND_DATAA Fd2;
					HANDLE H = FindFirstFileA((Dir + "*.txt").c_str(), &Fd2);
					if (H != INVALID_HANDLE_VALUE) {
						do {
							unsigned int V = (unsigned int)atoi(Fd2.cFileName);
							if (V >= 0x10000u && (MinSI == 0 || V < MinSI)) MinSI = V;
						} while (FindNextFileA(H, &Fd2));
						FindClose(H);
					}
					if (MinSI == 0) continue;
					Element DP, FP, OP, RP, MP, EP2, NP;
					StrPkgN(D, DP);
					StrPkgN(Dir, FP);
					UIntPkg(MinSI & 0xFFFF0000u, OP);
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
				Op == "kb.obj.put" || Op == "kb.obj.slot.remove") {
				// 库语境意向性对象增删改：kb.obj.create {entry,name?} → {si}
				//   kb.obj.remove {entry,si}  kb.obj.put {entry,si,quality,data}
				//   kb.obj.slot.remove {entry,si,quality}   → {done}
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int OpCode = Op == "kb.obj.create" ? 1u :
					Op == "kb.obj.remove" ? 2u :
					Op == "kb.obj.put" ? 3u : 4u;
				unsigned int EntryU = SvcWsUIntParam(ParamsOut, "entry", 0);
				unsigned int SIU = SvcWsUIntParam(ParamsOut, "si", 0);
				unsigned int QU = SvcWsUIntParam(ParamsOut, "quality", 0);
				std::string Data = SvcWsStrParam(ParamsOut,
					OpCode == 1u ? "name" : "data");
				std::string HexB = SvcWsStrParam(ParamsOut, "dataHex"), BinB;
				bool HasBinB = OpCode == 3u && !HexB.empty() && SvcWsHexDecode(HexB, BinB);
				// 类型化质料（与 AssistKBOp 路径一致）：dataSI/dataXref->SI，
				// dataUInt->UInt，dataBool->Bool；data->字节流（默认）。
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
						MatMode = 3; MatVal = SvcWsUIntParam(ParamsOut, "dataBool", 0);
					}
				}
				ReleaseElementFunction(EmptyElement, ParamsOut);

				if (KbDomainP == nullptr || EntryU == 0 ||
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
						R2 = CoreKRSObjectOpServiceFunction(Environment, Prms);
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
						UIntPkg(OpCode == 1u ? NewU : 1u, DP2);
						ObjPkg({ {OpCode == 1u ? "si" : "done",&DP2} }, PayPkg);
						ReleaseElementFunction(EmptyElement, DP2);
					}
				}
			}
			else if (Op == "ws.debug.output") {
				// {items:[{t,v}...]} -> {seq,line}：工作坊调试区输出行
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
					ZeroElementFunction(EmptyElement, Rng);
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
					ZeroElementFunction(EmptyElement, Rng);
				}
				ReleaseElementFunction(EmptyElement, Dom);
			}
			else if (Op == "ws.debug.tail") {
				// {since?} -> {lastSeq,lines}：增量拉取调试输出行
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int Since = SvcWsUIntParam(ParamsOut, "since", 0);
				ReleaseElementFunction(EmptyElement, ParamsOut);
				Element Dom, Rng, U;
				MakeUIntE(1, U);
				UIntNewElementOrderFunction(U, Dom);
				ReleaseElementFunction(EmptyElement, U);
				MakeUIntE(Since, GetEleOrder(Dom, 0));
				ZeroElementFunction(EmptyElement, Rng);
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
				ZeroElementFunction(EmptyElement, Rng);
				ReleaseElementFunction(EmptyElement, Dom);
			}
			else if (Op == "ws.sol.list") {
				// {context} → {solutions:[{archiveSI,name,hasLan,hasPi}]}
				// 扫库档案槽 offset+40..47，读档案对象 ShowStream 方案名。
				Element ParamsOut;
				SvcField(Req, "params", ParamsOut);
				unsigned int CtxU = SvcWsUIntParam(ParamsOut, "context", 0);
				ReleaseElementFunction(EmptyElement, ParamsOut);
				WsLibInfo LI;
				bool Done = false;
				if (CtxU != 0 && KbDomainP != nullptr &&
					SvcWsLibInfo(GetEleOrder(*KbDomainP, 3), CtxU, LI)) {
					const std::string SrcDir = "../../KRS/Data/KRS_Solution/";
					std::vector<Element*> Items;
					std::vector<Element> Store;
					for (unsigned int S = LI.Offset + 40; S <= LI.Offset + 127; S++) {
						if (!SvcWsFileExists(LI.Folder + "/" +
							std::to_string(S) + ".txt")) continue;
						std::string Nm = SvcWsArchiveName(LI.Folder, LI.Offset, S);
						Element AI, NP, LP, PP;
						UIntPkg(S, AI);
						StrPkgN(Nm, NP);
						UIntPkg(SvcWsFileExists(SrcDir + Nm + ".lan") ? 1 : 0, LP);
						UIntPkg(SvcWsFileExists(SrcDir + Nm + ".pi") ? 1 : 0, PP);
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
				// {} → {routes:[{op,archiveSI,flags}]}——读 524335.txt 路由表
				std::vector<ServiceRouteEntry> Rt;
				bool Done = false;
				if (ServiceRouteEntriesRead(Rt)) {
					std::vector<Element*> Items;
					std::vector<Element> Store;
					for (auto& RE : Rt) {
						Element OP, AI, FP;
						StrPkgN(RE.Op, OP);
						UIntPkg(RE.ArchiveSI, AI);
						UIntPkg(RE.Flags, FP);
						Element One;
						ObjPkg({ {"op",&OP},{"archiveSI",&AI},{"flags",&FP} }, One);
						Store.push_back(One);
						ReleaseElementFunction(EmptyElement, OP);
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
				// {context[,archiveSI]} → {name,zip_b64,files:[...]}
				// 打包指定（或全部）档案方案的 .lan/.pi 源为 stored zip。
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
					for (unsigned int S = LI.Offset + 40; S <= LI.Offset + 127; S++) {
						if (ArchReq != 0 && S != ArchReq) continue;
						if (!SvcWsFileExists(LI.Folder + "/" +
							std::to_string(S) + ".txt")) continue;
						std::string Nm = SvcWsArchiveName(LI.Folder, LI.Offset, S);
						if (Nm.empty()) continue;
						if (ArchReq != 0) PackName = Nm;
						// 同名方案按 archiveSI 分目录（多归档共存时 zip 条目唯一）
						std::string Base = std::to_string(S) + "/" + Nm;
						std::string Lan = SvcWsReadText(SrcDir + Nm + ".lan");
						std::string Pi = SvcWsReadText(SrcDir + Nm + ".pi");
						if (!Lan.empty()) Entries.push_back({ Base + ".lan", Lan });
						if (!Pi.empty()) Entries.push_back({ Base + ".pi", Pi });
						// 档案对象组（archive→info→fmap/smap→fmi/smi+prm）原文件入包
						for (unsigned int O2 : SvcWsArchiveObjects(LI.Folder, LI.Offset, S)) {
							std::string ObjPath = LI.Folder + "/" +
								std::to_string(O2) + ".txt";
							std::string ObjData = SvcWsReadText(ObjPath);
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
						// trace: Order[{tick, snap}] → 对象数组 {tick,snapshot}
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
						ObjPkg({ {"code",&CodeP},{"ticks",&TkP},
							{"timeout",&ToP},{"trace",&TrP} }, PayPkg);
						ReleaseElementFunction(EmptyElement, CodeP);
						ReleaseElementFunction(EmptyElement, TkP);
						ReleaseElementFunction(EmptyElement, ToP);
						ReleaseElementFunction(EmptyElement, TrP);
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
			else {
				Ok = false;
				Err = "unknown_op";
				Pack(3, OpOut, PayPkg);	// 回显 op 名
			}

		SvcRespond(DirC, Req, Ok, PayPkg, Err);
			std::cout << "served op=" << Op << " (total " << Served << ")\n";
			ReleaseElementFunction(EmptyElement, PayPkg);
			ReleaseElementFunction(EmptyElement, OpOut);
			ReleaseElementFunction(EmptyElement, NxRange);
		}
		ReleaseElementFunction(EmptyElement, FilterC);
		ReleaseElementFunction(EmptyElement, DirC);
		std::cout << "ServiceDaemon exit, served=" << Served << "\n";
		return 0;
	}
}
