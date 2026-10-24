#include"All_Service_Base.h"
#include"KRS_Base/h.cpp/All_KRS_Base.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"Fast_CMD/h.cpp/All_Fast_CMD.h"
#include"Intentionality/h.cpp/All_Intentionality.h"
#include"KRS_Lib/h.cpp/All_KRS_Lib.h"

#include<Windows.h>
#include<iostream>
#include<thread>
#include<string>
#include<cstring>
#include<vector>
#include<utility>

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

	int SvcEngineFilter(unsigned int Code, void* Info)
	{
		gEngineCrashCode = Code;
		if (Info) {
			gEngineCrashAddr = (void*)((EXCEPTION_POINTERS*)Info)->ExceptionRecord->ExceptionAddress;
		}
		return EXCEPTION_EXECUTE_HANDLER;
	}

	void SvcEngineRaw()
	{
		Element Empty;
		KRSPollingDrivenZeroRecursionMainFunction(Empty, *gSvcEngineP);
	}

	void RunSvcEngineGuarded()
	{
		__try {
			SvcEngineRaw();
			fputs("[ENG] recursion returned", stderr);
		}
		__except (SvcEngineFilter(GetExceptionCode(), GetExceptionInformation())) {
			char B[160];
			_snprintf_s(B, sizeof(B), _TRUNCATE, "[ENG] SEH crash code=0x%08X addr=%p",
				gEngineCrashCode, gEngineCrashAddr);
			fputs(B, stderr);
		}
		fflush(stderr);
		// engine exited or crashed: yield engine-owned ops back to
		// host dispatch so ping/echo/shutdown keep being served.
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
	int ServiceDaemonMain()
	{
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
					std::thread EngineThread([]() {
						RunSvcEngineGuarded();
					});
					EngineThread.detach();
					std::cout << "service engine thread started\n";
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
			const char* HostDeny =
				"!service.ping,service.echo,service.shutdown,"
				"service.inspect.qflow,service.inspect.machine";
			MakeBytesE(HostDeny, (unsigned int)strlen(HostDeny) + 1, FilterC);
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
