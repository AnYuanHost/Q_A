#include"All_Bootstrap_Base.h"
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"ESM_Manage/h.cpp/ESM_Manage_Lib.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"Math/h.cpp/All_Math.h"
#include"Question_Answer/h.cpp/Q_A_Base.h"
#include"Solution/h.cpp/SolutionFactory.h"
#include"Solution/h.cpp/Solution_Language.h"
#include"Solution/h.cpp/Solution.h"
#include"Solution/h.cpp/AddressCreater.h"
#include"KRS_Lib/h.cpp/CoreKRS_Manager.h"
#include"KRS_Base/h.cpp/KRS_PollingDrivenZero.h"
#include"Polling_Base/h.cpp/QuestionNode_Base.h"

#include<iostream>
#include<cstdio>
#include<cstring>

namespace Q_A {

	// ===== 简单脚本语言分派检测 =====
	// 模拟脚本侧按名称驱动 Map 的完整链路（与 KRSPDZ 节点
	// MapInformation 解析同构）：
	//   名称流 ──GetUIntFromESMLib──> ESMLib 索引 ──UIntToSuperIndex──> SI
	//     ──SuperIndexToElementRQ──> ESM_Lib_Manage[索引] 元素
	//     ──MapActive──> 实际执行
	// L1 名称可达：二分查找命中；L2 指针就绪：元素非空；
	// L3 可执行：MapActive 实际调用成功。
	// L3b 桥接模拟：向指针槽注入本模块内的 Map 地址（等价于
	// DLL 符号表桥接解析完成后的状态），验证脚本路径端到端可执行。
	static bool BootstrapScriptDispatchDetectFunction()
	{
		InitializeESMLibOrderFunction(EmptyElement, EmptyElement);
		InitializeESMLibNameOrderFunction(EmptyElement, EmptyElement);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element NameEle;
		Element SIEle;
		Element Ele;
		Element IdxEle;

		// 检测名单：内核对照（脚本名单既有项）+ Bootstrap 编排/管理名 + 阴性对照。
		static const char* Names[] = {
			"NewSolutionFactory",
			"LoginKRSSolutionManager",
			"BootstrapAttachInspireDictionaries",
			"BootstrapBranchControlDefragmentTest",
			"BootstrapBranchControlLoginTest",
			"BootstrapBranchControlLogoutTest",
			"BootstrapBranchControlNormalTest",
			"BootstrapBranchControlReleaseTest",
			"BootstrapCatchInspire",
			"BootstrapConstructSolution",
			"BootstrapEmptyParentDictionaries",
			"BootstrapLoadInspireDictionaries",
			"BootstrapMatchInspire",
			"BootstrapReadInspireDictionaries",
			"NewBootstrapSolutionDictionariesManager",
			"LoginBootstrapSolutionDictionariesManager",
			"SelectBootstrapSolutionDictionariesManager",
			"GetBootstrapSolutionDictionariesManagerDictionaries",
			"DefragmentBootstrapSolutionDictionariesManager",
			"SolutionMatchFactoryMain",
			"BootstrapNoSuchMap",
		};

		unsigned int Found = 0, WithPtr = 0, Missing = 0;

		std::cout << "---- Script Dispatch Detect ----\n";
		std::cout << "Idx | Name | L1 Name | L2 Element\n";

		for (const char* Name : Names) {
			// 名称序条目带 NUL 结尾（ESMLib 惯例），检测名同样补齐。
			unsigned int Len = (unsigned int)strlen(Name) + 1;
			GetUIntElement(UIntElement) = Len;
			ResizeElementFunction(UIntElement, NameEle);
			memcpy_s(NameEle.KeySpace, Len, Name, Len);

			NewUIntElementFunction(EmptyElement, IdxEle);
			GetUIntFromESMLibFunction(NameEle, IdxEle);
			unsigned int Idx = GetUIntElement(IdxEle);

			std::cout << (Idx == UINT_MAX ? "  - " : "    ") << "| "
				<< Name << " | ";

			if (Idx == UINT_MAX) {
				std::cout << "MISS | -\n";
				Missing++;
			}
			else {
				Found++;
				std::cout << "HIT(" << Idx << ") | ";

				// L2：脚本解析精确路径——SI 编码后经 SuperIndexToElementRQ 取元素。
				ZeroElementFunction(EmptyElement, SIEle);
				ElementNameToSuperIndexRQFunction(NameEle, SIEle);
				ZeroElementFunction(EmptyElement, Ele);
				SuperIndexToElementRQFunction(SIEle, Ele);
				ReleaseElementFunction(EmptyElement, SIEle);

				if (NullElementSetTest(Ele, NullElementSet) || Ele.KeySpace == nullptr) {
					std::cout << "EMPTY\n";
				}
				else {
					WithPtr++;
					std::cout << "PTR(size=" << Ele.Size << ")\n";
				}
				ZeroElementFunction(EmptyElement, Ele);
			}

			ReleaseElementFunction(EmptyElement, IdxEle);
			ReleaseElementFunction(EmptyElement, NameEle);
		}

		std::cout << "L1 name hits: " << Found << "/" << (Found + Missing)
			<< ", L2 pointer-ready: " << WithPtr << "/" << Found << "\n";

		// L3a 执行对照：内核 Map NewSolutionFactory 全链解析 + 实际调用。
		bool ControlExec = false;
		{
			GetUIntElement(UIntElement) = 19;
			ResizeElementFunction(UIntElement, NameEle);
			memcpy_s(NameEle.KeySpace, 19, "NewSolutionFactory", 19);
			ElementNameToSuperIndexRQFunction(NameEle, SIEle);
			if (!NullElementSetTest(SIEle, NullElementSet)) {
				SuperIndexToElementRQFunction(SIEle, Ele);
			}
			if (!NullElementSetTest(Ele, NullElementSet) && Ele.KeySpace != nullptr) {
				Element SF;
				GetMapElement(Ele).MapActive(EmptyElement, SF);
				if (!NullElementSetTest(SF, NullElementSet)) {
					ReleaseSolutionFactoryFunction(EmptyElement, SF);
					ControlExec = true;
				}
				ZeroElementFunction(EmptyElement, SF);
			}
			ZeroElementFunction(EmptyElement, Ele);
			ReleaseElementFunction(EmptyElement, SIEle);
			ReleaseElementFunction(EmptyElement, NameEle);
		}
		std::cout << "L3a kernel control (NewSolutionFactory): "
			<< (ControlExec ? "EXEC-OK" : "EXEC-FAIL") << "\n";

		// L3b 桥接模拟：NewBootstrapSolutionDictionariesManager 名称
		// 已在名称序（索引由 L1 实测），指针槽待桥接。此处注入本模块
		// 内 Map 地址等价于桥接解析完成态，验证脚本路径可执行。
		bool BridgeExec = false;
		unsigned int BridgeIdx = UINT_MAX;
		{
			GetUIntElement(UIntElement) = 40;
			ResizeElementFunction(UIntElement, NameEle);
			memcpy_s(NameEle.KeySpace, 40,
				"NewBootstrapSolutionDictionariesManager", 40);
			NewUIntElementFunction(EmptyElement, IdxEle);
			GetUIntFromESMLibFunction(NameEle, IdxEle);
			BridgeIdx = GetUIntElement(IdxEle);
			ReleaseElementFunction(EmptyElement, IdxEle);

			if (BridgeIdx != UINT_MAX) {
				Element& Slot = GetEleOrder(ESM_Lib_Manage, BridgeIdx);
				Slot.Size = sizeof(Map);
				Slot.KeySpace = (char*)&NewBootstrapSolutionDictionariesManager;

				ElementNameToSuperIndexRQFunction(NameEle, SIEle);
				if (!NullElementSetTest(SIEle, NullElementSet)) {
					SuperIndexToElementRQFunction(SIEle, Ele);
				}
				if (!NullElementSetTest(Ele, NullElementSet) && Ele.KeySpace != nullptr) {
					Element BSDM;
					GetMapElement(Ele).MapActive(EmptyElement, BSDM);
					if (!NullElementSetTest(BSDM, NullElementSet)) {
						ReleaseBootstrapSolutionDictionariesManagerFunction(
							EmptyElement, BSDM);
						BridgeExec = true;
					}
					ZeroElementFunction(EmptyElement, BSDM);
				}
				ZeroElementFunction(EmptyElement, Ele);
				ReleaseElementFunction(EmptyElement, SIEle);

				// 恢复空槽，保持检测后表格原状。
				Slot.Size = 0;
				Slot.KeySpace = nullptr;
			}
			ReleaseElementFunction(EmptyElement, NameEle);
		}
		std::cout << "L3b bridge-simulated (NewBootstrapSolutionDictionariesManager): "
			<< (BridgeExec ? "EXEC-OK" : "EXEC-FAIL") << "\n";

		std::cout << "Verdict: "
			<< (WithPtr > 2
				? "script can drive Bootstrap maps now"
				: "Bootstrap names registered but pointer slots empty - "
				"script path blocked until DLL symbol-table bridge fills "
				"ESM_Lib_Manage; bridge-sim proves chain executable")
			<< "\n";

		ReleaseElementFunction(EmptyElement, UIntElement);
		ReleaseESMLibNameOrderFunction(EmptyElement, EmptyElement);
		ReleaseESMLibOrderFunction(EmptyElement, EmptyElement);

		return Found > 0 && ControlExec && BridgeExec;
	}

	// 自举构建字典管理语境测试：自建最小 EES（检索器 + 元素环境），
	// 调 BootstrapLoadInspireDictionaries——内部 Ensure 以固定语境
	// 超索引 BootstrapInspireContext::ContextSI 登记 SuperIndexSubEES
	// 语境并把 Inspire BSDM 注册到固定项 DictionariesManagerSI；
	// 验证经检索信息 {语境SI, 项SI} 可取回 BSDM 本体，且二次调用幂等。
	static bool BootstrapInspireContextTestFunction()
	{
		using namespace Q_A::EES_Base_Struct;

		bool Result = true;

		// 最小 EES：检索器 + 元素环境本体（ElementEnvironment + LoginMap）。
		Element Env;
		Element EnvMap;
		Element EES;
		NewElementEnvironmentFunction(EmptyElement, Env);
		ElementEnvironmentLoginMapFunction(EmptyElement, EnvMap);
		NewElementEnvironmentSearcherFunction(EmptyElement, EES);
		Element PutPair;
		NewOrderedPairFunction(EmptyElement, PutPair);
		GetEleOrder(PutPair, 0) &= Env;
		GetEleOrder(PutPair, 1) &= EnvMap;
		PutEESEnvironmentFunction(PutPair, EES);
		ReleaseElementFunction(EmptyElement, PutPair);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		// 空 CoreKRSDictionaries——无登记项时仅确保语境与 BSDM 注册。
		Element CoreKRSD;
		NewCoreKRSDictionariesFunction(EmptyElement, CoreKRSD);

		Element LoadDomain;
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, LoadDomain);
		GetEleOrder(LoadDomain, 0) |= CoreKRSD;
		GetEleOrder(LoadDomain, 1) |= EES;

		Element Count;
		NewUIntElementFunction(EmptyElement, Count);

		if (!BootstrapLoadInspireDictionariesFunction(LoadDomain, Count)) {
			Result = false;
		}
		std::cout << "  [" << (Result ? "PASS" : "FAIL")
			<< "] first Load returns true, loaded=" << GetUIntElement(Count) << "\n";

		// 语境登记检查：EES SubEES 序中命中 SI(ContextSI)。
		Element CtxSI;
		GetUIntElement(UIntElement) =
			BootstrapInspireContext::ContextSI;
		UIntToSuperIndexFunction(UIntElement, CtxSI);
		Element ItemSI;
		GetUIntElement(UIntElement) =
			BootstrapInspireContext::DictionariesManagerSI;
		UIntToSuperIndexFunction(UIntElement, ItemSI);

		Element EqPair;
		NewOrderedPairFunction(EmptyElement, EqPair);
		Element BoolEle;
		NewBoolElementFunction(EmptyElement, BoolEle);
		unsigned int SubEESNumber =
			GetEleOrderSize(GetEleOrder(EES, EESSubEES));
		unsigned int midI;
		for (midI = 0; midI < SubEESNumber; midI++) {
			GetEleOrder(EqPair, 0) |= CtxSI;
			GetEleOrder(EqPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(
				EES, EESSubEES), midI), SubEESSuperIndex);
			ElementEqualFunction(EqPair, BoolEle);
			if (GetBoolElement(BoolEle)) {
				break;
			}
		}
		bool ContextFound = (midI != SubEESNumber);
		std::cout << "  [" << (ContextFound ? "PASS" : "FAIL")
			<< "] inspire context SI registered in EES\n";
		Result &= ContextFound;

		// 检索信息 {语境SI, 项SI, EES} 取回 BSDM 并验型。
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		GetEleOrder(ParaOrder, 0) |= CtxSI;
		GetEleOrder(ParaOrder, 1) |= ItemSI;
		GetEleOrder(ParaOrder, 2) |= EES;

		Element BSDMView;
		bool ReadOk = false;
		try {
			ReadElementEnvironmentSearcherFunction(ParaOrder, BSDMView);
			ReadOk = true;
		}
		catch (Element&) {
		}
		bool TypeOk = ReadOk && !NullElementSetTest(BSDMView, NullElementSet) &&
			BootstrapSolutionDictionariesManagerTest(BSDMView,
				BootstrapSolutionDictionariesManager);
		std::cout << "  [" << (TypeOk ? "PASS" : "FAIL")
			<< "] search information resolves to Inspire BSDM\n";
		Result &= TypeOk;
		ZeroElementFunction(EmptyElement, BSDMView);

		// 幂等：再次 Load——语境不重复登记，BSDM 仍为可读的 BSDM。
		ReleaseElementFunction(EmptyElement, Count);
		NewUIntElementFunction(EmptyElement, Count);
		bool Again = BootstrapLoadInspireDictionariesFunction(LoadDomain, Count);
		unsigned int SubEESNumber2 =
			GetEleOrderSize(GetEleOrder(EES, EESSubEES));
		bool Idempotent = Again && SubEESNumber2 == SubEESNumber;
		std::cout << "  [" << (Idempotent ? "PASS" : "FAIL")
			<< "] second Load idempotent (context count unchanged)\n";
		Result &= Idempotent;

		// 清理：Get 摘出 BSDM → Release；摘除语境 SubEES → 释放检索器本体；
		// 释放 EES 剩余槽（EESEnvironment/SISOrder/EESSubEES/Parameter/GetMap）。
		Element BSDMOut;
		try {
			GetElementEnvironmentSearcherFunction(ParaOrder, BSDMOut);
		}
		catch (Element&) {
		}
		if (!NullElementSetTest(BSDMOut, NullElementSet)) {
			ReleaseBootstrapSolutionDictionariesManagerFunction(EmptyElement, BSDMOut);
		}
		ZeroElementFunction(EmptyElement, BSDMOut);

		Element SubEESOut;
		{
			Element LogoutPair;
			NewOrderedPairFunction(EmptyElement, LogoutPair);
			GetEleOrder(LogoutPair, 0) |= CtxSI;
			GetEleOrder(LogoutPair, 1) |= EES;
			try {
				LogoutSubEESEESFunction(LogoutPair, SubEESOut);
			}
			catch (Element&) {
			}
			ReleaseElementFunction(EmptyElement, LogoutPair);
		}
		if (!NullElementSetTest(SubEESOut, NullElementSet)) {
			ReleaseSuperIndexSubEESFunction(EmptyElement, SubEESOut);
		}
		ZeroElementFunction(EmptyElement, SubEESOut);

		ReleaseElementFunction(EmptyElement, ParaOrder);
		ReleaseElementFunction(EmptyElement, EqPair);
		ReleaseElementFunction(EmptyElement, BoolEle);
		ReleaseElementFunction(EmptyElement, CtxSI);
		ReleaseElementFunction(EmptyElement, ItemSI);
		ReleaseElementFunction(EmptyElement, Count);
		ZeroElementFunction(EmptyElement, GetEleOrder(LoadDomain, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(LoadDomain, 1));
		ReleaseElementFunction(EmptyElement, LoadDomain);
		ReleaseCoreKRSDictionariesFunction(EmptyElement, CoreKRSD);
		ReleaseElementFunction(EmptyElement, UIntElement);

		ReleaseElementFunction(EmptyElement, GetEleOrder(EES, EESEnvironment));
		ReleaseElementFunction(EmptyElement, GetEleOrder(EES, SISOrder));
		ReleaseElementFunction(EmptyElement, GetEleOrder(EES, EESSubEES));
		ReleaseElementEnvironmentSearcherFunction(EmptyElement, EES);

		return Result;
	}

	// 自举构建主循环机制链测试（脚本语言的"挂起→捕获→匹配→专属工厂→
	// 登录系统解决方案管理"端到端）：
	//   Ensure（语境+BSDM+专用引擎+地址生成器）
	//   → 登录空父任务字典（BEPD，解法=解释管理器直连）
	//   → 登录启发性父问题（专用图挂起节点）
	//   → BootstrapCatchInspire（捕获命中）
	//   → BootstrapConstructSolution（分派：专属工厂装配→产解→登录引擎
	//     解决方案管理——不做二次加工参数）
	//   → 断言引擎解决方案管理器 End==1。
	static bool BootstrapInspireCycleTestFunction()
	{
		using namespace Q_A::EES_Base_Struct;
		using namespace Q_A::KRSPollingDrivenZero_Struct;
		using namespace Q_A::SolutionLanguageExplainManager_Struct;
		using namespace Q_A::KRSSolutionManager_Struct;
		using namespace Q_A::BootstrapSolutionDictionariesManager_Struct;

		bool Result = true;

		// 最小 EES：检索器 + 元素环境本体（ElementEnvironment + LoginMap）。
		Element Env;
		Element EnvMap;
		Element EES;
		NewElementEnvironmentFunction(EmptyElement, Env);
		ElementEnvironmentLoginMapFunction(EmptyElement, EnvMap);
		NewElementEnvironmentSearcherFunction(EmptyElement, EES);
		Element PutPair;
		NewOrderedPairFunction(EmptyElement, PutPair);
		GetEleOrder(PutPair, 0) &= Env;
		GetEleOrder(PutPair, 1) &= EnvMap;
		PutEESEnvironmentFunction(PutPair, EES);
		ReleaseElementFunction(EmptyElement, PutPair);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		// 空 CoreKRSDictionaries——Load 内部 Ensure 语境+BSDM+引擎+ACM。
		Element CoreKRSD;
		NewCoreKRSDictionariesFunction(EmptyElement, CoreKRSD);

		Element LoadDomain;
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, LoadDomain);
		GetEleOrder(LoadDomain, 0) |= CoreKRSD;
		GetEleOrder(LoadDomain, 1) |= EES;

		Element Count;
		NewUIntElementFunction(EmptyElement, Count);
		BootstrapLoadInspireDictionariesFunction(LoadDomain, Count);
		ZeroElementFunction(EmptyElement, GetEleOrder(LoadDomain, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(LoadDomain, 1));
		ReleaseElementFunction(EmptyElement, LoadDomain);
		ReleaseCoreKRSDictionariesFunction(EmptyElement, CoreKRSD);

		// 检索信息取回引擎/BSDM/ACM。
		Element CtxSI;
		GetUIntElement(UIntElement) = BootstrapInspireContext::ContextSI;
		UIntToSuperIndexFunction(UIntElement, CtxSI);
		Element EngineSI;
		GetUIntElement(UIntElement) = BootstrapInspireContext::KRSPDZSI;
		UIntToSuperIndexFunction(UIntElement, EngineSI);
		Element BSDMSI;
		GetUIntElement(UIntElement) = BootstrapInspireContext::DictionariesManagerSI;
		UIntToSuperIndexFunction(UIntElement, BSDMSI);
		Element ACMSI;
		GetUIntElement(UIntElement) = BootstrapInspireContext::AddressCreaterSI;
		UIntToSuperIndexFunction(UIntElement, ACMSI);

		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element Engine;
		GetEleOrder(ParaOrder, 0) |= CtxSI;
		GetEleOrder(ParaOrder, 1) |= EngineSI;
		GetEleOrder(ParaOrder, 2) |= EES;
		ReadElementEnvironmentSearcherFunction(ParaOrder, Engine);

		Element BSDM;
		GetEleOrder(ParaOrder, 0) |= CtxSI;
		GetEleOrder(ParaOrder, 1) |= BSDMSI;
		GetEleOrder(ParaOrder, 2) |= EES;
		ReadElementEnvironmentSearcherFunction(ParaOrder, BSDM);

		Element ACM;
		GetEleOrder(ParaOrder, 0) |= CtxSI;
		GetEleOrder(ParaOrder, 1) |= ACMSI;
		GetEleOrder(ParaOrder, 2) |= EES;
		ReadElementEnvironmentSearcherFunction(ParaOrder, ACM);

		bool EngineOk = !NullElementSetTest(Engine, NullElementSet) &&
			KRSPollingDrivenZeroTest(Engine, KRSPollingDrivenZero);
		bool BSDMOk = BootstrapSolutionDictionariesManagerTest(BSDM,
			BootstrapSolutionDictionariesManager);
		bool ACMOk = !NullElementSetTest(ACM, NullElementSet);
		std::cout << "  [" << (EngineOk && BSDMOk && ACMOk ? "PASS" : "FAIL")
			<< "] ensure created dedicated engine + BSDM + ACM\n";
		Result &= EngineOk && BSDMOk && ACMOk;

		// 空父任务解法：1 节点解释管理器（SecoundMap 节点状态 Pending——
		// 不经执行，仅验证装配/登录）。
		Element SLM;
		NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);

		Element NodeIndex;
		NewUIntElementFunction(EmptyElement, NodeIndex);
		LoginSolutionLanguageNodeOrderFunction(GetEleOrder(SLM, SL_FirstMap), NodeIndex);
		LoginSolutionLanguageNodeOrderFunction(GetEleOrder(SLM, SL_SecoundMap), NodeIndex);

		Element SLMNode;
		GetEleOrder(ParaOrder, 0) |= NodeIndex;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(SLM, SL_SecoundMap);
		ReadSolutionLanguageNodeOrderFunction(ParaOrder, SLMNode);
		GetUIntElement(UIntElement) = Q_A::QuestionNode_StateCode::QN_Pending;
		SetQuestionNodeStateFunction(UIntElement, SLMNode);
		ZeroElementFunction(EmptyElement, SLMNode);
		ReleaseElementFunction(EmptyElement, NodeIndex);

		// 登录 BEPD 字典：条目 {SolutionSI=0x28102, AllowLoad(显式放行), SLM}。
		// 登录默认 AllowLoad=false——恒通条目须显式放行。
		Element DictSI;
		GetUIntElement(UIntElement) =
			BootstrapIntentionalitySuperIndex::ISIOffset + 0x8102;
		UIntToSuperIndexFunction(UIntElement, DictSI);

		Element BEPD;
		NewBootstrapEmptyParentDictionariesFunction(EmptyElement, BEPD);
		Element BEPDLoginDomain;
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, BEPDLoginDomain);
		GetEleOrder(BEPDLoginDomain, 0) |= DictSI;
		GetEleOrder(BEPDLoginDomain, 1) &= SLM;
		LoginBootstrapEmptyParentDictionariesFunction(BEPDLoginDomain, BEPD);
		ZeroElementFunction(EmptyElement, GetEleOrder(BEPDLoginDomain, 0));
		ReleaseElementFunction(EmptyElement, BEPDLoginDomain);

		{
			Element EnableDom;
			NewOrderedPairFunction(EmptyElement, EnableDom);
			NewUIntElementFunction(EmptyElement, GetEleOrder(EnableDom, 0));
			GetUIntElement(GetEleOrder(EnableDom, 0)) = 0;
			NewBoolElementFunction(EmptyElement, GetEleOrder(EnableDom, 1));
			GetBoolElement(GetEleOrder(EnableDom, 1)) = true;
			SetBootstrapEmptyParentAllowLoadFunction(EnableDom, BEPD);
			ReleaseElementFunction(EmptyElement, EnableDom);
		}

		// BSDM 登录页 + 挂 BEPD 字典 + 6 槽操作表。
		LoginBootstrapSolutionDictionariesManagerFunction(DictSI, BSDM);

		Element PageIndex;
		NewUIntElementFunction(EmptyElement, PageIndex);
		GetUIntElement(PageIndex) =
			GetUIntElement(GetEleOrder(GetEleOrder(BSDM, BSDM_Parameter), BSDM_End)) - 1;

		Element SetDomain;
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, SetDomain);
		GetEleOrder(SetDomain, 0) |= PageIndex;
		GetEleOrder(SetDomain, 1) |= BEPD;
		SetBootstrapSolutionDictionariesManagerDictionariesFunction(SetDomain, BSDM);
		ZeroElementFunction(EmptyElement, GetEleOrder(SetDomain, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(SetDomain, 1));

		Element DictMap;
		GetBEPDDictionariesMapFunction(EmptyElement, DictMap);
		GetEleOrder(SetDomain, 0) |= PageIndex;
		GetEleOrder(SetDomain, 1) |= DictMap;
		SetBootstrapSolutionDictionariesManagerDictionariesMapFunction(SetDomain, BSDM);
		ZeroElementFunction(EmptyElement, GetEleOrder(SetDomain, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(SetDomain, 1));
		ReleaseElementFunction(EmptyElement, SetDomain);
		ReleaseElementFunction(EmptyElement, PageIndex);

		// 登录启发性父问题（专用图挂起节点）。
		Element LoopKey;
		GetUIntElement(UIntElement) =
			BootstrapIntentionalitySuperIndex::ISIOffset + 0x8103;
		UIntToSuperIndexFunction(UIntElement, LoopKey);

		Element PostDomain;
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, PostDomain);
		GetEleOrder(PostDomain, 0) |= Engine;
		GetEleOrder(PostDomain, 1) |= LoopKey;

		Element NodeAddress;
		NewUIntElementFunction(EmptyElement, NodeAddress);
		BootstrapPostInspireQuestionFunction(PostDomain, NodeAddress);
		ZeroElementFunction(EmptyElement, GetEleOrder(PostDomain, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(PostDomain, 1));
		ReleaseElementFunction(EmptyElement, PostDomain);

		bool Posted = GetUIntElement(NodeAddress) != UINT_MAX;
		std::cout << "  [" << (Posted ? "PASS" : "FAIL")
			<< "] posted pending heuristic question on special map\n";
		Result &= Posted;

		// 捕获。
		Element CatchDomain;
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, CatchDomain);
		GetEleOrder(CatchDomain, 0) |= GetEleOrder(Engine, KRSPDZ_QuestionMap);
		GetEleOrder(CatchDomain, 1) |= BSDM;

		Element BCR;
		BootstrapCatchInspireFunction(CatchDomain, BCR);
		ZeroElementFunction(EmptyElement, GetEleOrder(CatchDomain, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(CatchDomain, 1));
		ReleaseElementFunction(EmptyElement, CatchDomain);

		bool Caught = GetEleOrderSize(BCR) == 1;
		std::cout << "  [" << (Caught ? "PASS" : "FAIL")
			<< "] catch matched pending question (BCR size="
			<< GetEleOrderSize(BCR) << ")\n";
		Result &= Caught;

		// 分派：专属工厂 → 产解 → 登录系统解决方案管理。
		Element ConstructDomain;
		GetUIntElement(UIntElement) = BootstrapConstructSolution_Struct::BCS_OrderSize;
		UIntNewElementOrderFunction(UIntElement, ConstructDomain);
		GetEleOrder(ConstructDomain, BootstrapConstructSolution_Struct::BCS_CatchResult) |= BCR;
		GetEleOrder(ConstructDomain, BootstrapConstructSolution_Struct::BCS_KRSPDZ) |= Engine;
		GetEleOrder(ConstructDomain, BootstrapConstructSolution_Struct::BCS_AddressCreater) |= ACM;

		Element Produced;
		NewUIntElementFunction(EmptyElement, Produced);
		BootstrapConstructSolutionFunction(ConstructDomain, Produced);
		ZeroElementFunction(EmptyElement, GetEleOrder(ConstructDomain, BootstrapConstructSolution_Struct::BCS_CatchResult));
		ZeroElementFunction(EmptyElement, GetEleOrder(ConstructDomain, BootstrapConstructSolution_Struct::BCS_KRSPDZ));
		ZeroElementFunction(EmptyElement, GetEleOrder(ConstructDomain, BootstrapConstructSolution_Struct::BCS_AddressCreater));
		ReleaseElementFunction(EmptyElement, ConstructDomain);

		bool ProducedOk = GetUIntElement(Produced) == 1;
		std::cout << "  [" << (ProducedOk ? "PASS" : "FAIL")
			<< "] dispatch produced and logged in solutions (count="
			<< GetUIntElement(Produced) << ")\n";
		Result &= ProducedOk;

		// 引擎解决方案管理 End==1（解已入队，待 Replace 阶段应用）。
		unsigned int SMEnd = GetUIntElement(GetEleOrder(GetEleOrder(
			GetEleOrder(Engine, KRSPDZ_SolutionManager), KRSSolutionParameter),
			KRSSolutionOrderEnd));
		bool SMOk = SMEnd == 1;
		std::cout << "  [" << (SMOk ? "PASS" : "FAIL")
			<< "] engine solution manager holds 1 pending solution\n";
		Result &= SMOk;

		// 清理。
		ReleaseElementFunction(EmptyElement, BCR);
		ReleaseElementFunction(EmptyElement, Produced);
		ReleaseElementFunction(EmptyElement, NodeAddress);
		ReleaseElementFunction(EmptyElement, LoopKey);
		ReleaseElementFunction(EmptyElement, DictSI);

		// BEPD（页内持有——显式释放；BSDM 本体经 Get 摘出释放）。
		ReleaseBootstrapEmptyParentDictionariesFunction(EmptyElement, BEPD);

		Element BSDMOut;
		GetEleOrder(ParaOrder, 0) |= CtxSI;
		GetEleOrder(ParaOrder, 1) |= BSDMSI;
		GetEleOrder(ParaOrder, 2) |= EES;
		GetElementEnvironmentSearcherFunction(ParaOrder, BSDMOut);
		if (!NullElementSetTest(BSDMOut, NullElementSet)) {
			ReleaseBootstrapSolutionDictionariesManagerFunction(EmptyElement, BSDMOut);
		}
		ZeroElementFunction(EmptyElement, BSDMOut);

		Element ACMOut;
		GetEleOrder(ParaOrder, 0) |= CtxSI;
		GetEleOrder(ParaOrder, 1) |= ACMSI;
		GetEleOrder(ParaOrder, 2) |= EES;
		GetElementEnvironmentSearcherFunction(ParaOrder, ACMOut);
		if (!NullElementSetTest(ACMOut, NullElementSet)) {
			ReleaseAddressCreaterManagerFunction(EmptyElement, ACMOut);
		}
		ZeroElementFunction(EmptyElement, ACMOut);

		Element EngineOut;
		GetEleOrder(ParaOrder, 0) |= CtxSI;
		GetEleOrder(ParaOrder, 1) |= EngineSI;
		GetEleOrder(ParaOrder, 2) |= EES;
		GetElementEnvironmentSearcherFunction(ParaOrder, EngineOut);
		if (!NullElementSetTest(EngineOut, NullElementSet)) {
			ReleaseKRSPollingDrivenZeroFunction(EmptyElement, EngineOut);
		}
		ZeroElementFunction(EmptyElement, EngineOut);

		Element SubEESOut;
		{
			Element LogoutPair;
			NewOrderedPairFunction(EmptyElement, LogoutPair);
			GetEleOrder(LogoutPair, 0) |= CtxSI;
			GetEleOrder(LogoutPair, 1) |= EES;
			try {
				LogoutSubEESEESFunction(LogoutPair, SubEESOut);
			}
			catch (Element&) {
			}
			ReleaseElementFunction(EmptyElement, LogoutPair);
		}
		if (!NullElementSetTest(SubEESOut, NullElementSet)) {
			ReleaseSuperIndexSubEESFunction(EmptyElement, SubEESOut);
		}
		ZeroElementFunction(EmptyElement, SubEESOut);

		ReleaseElementFunction(EmptyElement, ParaOrder);
		ReleaseElementFunction(EmptyElement, CtxSI);
		ReleaseElementFunction(EmptyElement, EngineSI);
		ReleaseElementFunction(EmptyElement, BSDMSI);
		ReleaseElementFunction(EmptyElement, ACMSI);
		ReleaseElementFunction(EmptyElement, Count);
		ReleaseElementFunction(EmptyElement, UIntElement);
		ZeroElementFunction(EmptyElement, Engine);
		ZeroElementFunction(EmptyElement, BSDM);
		ZeroElementFunction(EmptyElement, ACM);

		ReleaseElementFunction(EmptyElement, GetEleOrder(EES, EESEnvironment));
		ReleaseElementFunction(EmptyElement, GetEleOrder(EES, SISOrder));
		ReleaseElementFunction(EmptyElement, GetEleOrder(EES, EESSubEES));
		ReleaseElementEnvironmentSearcherFunction(EmptyElement, EES);

		return Result;
	}
}

int main(int argc, char** argv)
{
	// gen-krs：自举知识库解决方案知识化——把 8 个自举脚本编译为
	// Solution Archive 意向性对象组写入 Bootstrap_KRS 并扩展 SIID 区间。
	if (argc > 1 && strcmp(argv[1], "gen-krs") == 0) {
		Q_A::Element BoolOut;
		Q_A::NewBoolElementFunction(Q_A::EmptyElement, BoolOut);
		Q_A::BootstrapGenerateSolutionArchiveFunction(Q_A::EmptyElement, BoolOut);
		bool Ok = GetBoolElement(BoolOut);
		Q_A::ReleaseElementFunction(Q_A::EmptyElement, BoolOut);
		std::cout << "gen-krs: " << (Ok ? "OK" : "FAIL") << "\n";
		return Ok ? 0 : 1;
	}

	std::cout << "Bootstrap_Base unit tests\n";

	// Script-dispatch detection first: self-contained (ESMLib tables only).
	bool DispatchResult = Q_A::BootstrapScriptDispatchDetectFunction();
	std::cout << "ScriptDispatchDetect: " << (DispatchResult ? "PASS" : "FAIL") << "\n";
	std::cout.flush();

	// Run the self-contained classification test first and flush, so its result
	// is visible even if a later (pre-existing) test crashes.
	bool ClassifyResult = Q_A::Code_Test::SolutionParentClassifyBaseTestFunction(
		Q_A::EmptyElement, Q_A::EmptyElement);
	std::cout << "SolutionParentClassify: " << (ClassifyResult ? "PASS" : "FAIL") << "\n";
	std::cout.flush();

	bool SingleResult = Q_A::Code_Test::SingleMatchBaseTestFunction(
		Q_A::EmptyElement, Q_A::EmptyElement);
	std::cout << "SingleMatch: " << (SingleResult ? "PASS" : "FAIL") << "\n";
	std::cout.flush();

	bool Result = Q_A::Code_Test::SolutionMatchBaseTestFunction(
		Q_A::EmptyElement, Q_A::EmptyElement);
	std::cout << "SolutionMatch: " << (Result ? "PASS" : "FAIL") << "\n";
	std::cout.flush();

	// KRS load test is self-contained (file-level reads only).
	bool KRSResult = Q_A::Code_Test::BootstrapKRSLoadTestFunction(
		Q_A::EmptyElement, Q_A::EmptyElement);
	std::cout << "BootstrapKRSLoad: " << (KRSResult ? "PASS" : "FAIL") << "\n";
	std::cout.flush();

	bool InspireResult = Q_A::BootstrapInspireContextTestFunction();
	std::cout << "BootstrapInspireContext: " << (InspireResult ? "PASS" : "FAIL") << "\n";
	std::cout.flush();

	bool CycleResult = Q_A::BootstrapInspireCycleTestFunction();
	std::cout << "BootstrapInspireCycle: " << (CycleResult ? "PASS" : "FAIL") << "\n";
	std::cout.flush();

	bool All = DispatchResult && Result && SingleResult && ClassifyResult && KRSResult && InspireResult && CycleResult;
	std::cout << (All ? "Result: PASS\n" : "Result: FAIL\n");
	return All ? 0 : 1;
}
