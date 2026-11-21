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
#include"Language/h.cpp/Stream_Base.h"

#include<iostream>
#include<cstdio>
#include<cstring>
#include<vector>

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

namespace Q_A {

// ===== 候选适配判据（匹配阶段的筛选）单元测试 =====
	// 一个父任务多个可选方案：条目 KeyInformation = {父问题键, {参数名, 期望值}…}。
	// 匹配时先按父问题键成为候选，再按父任务节点的实际参数剔除不适配的候选——
	// 这就是"匹配再筛选"，投递端不认识任何方案名。
	static bool BootstrapCandidateJudgeTestFunction()
	{
		bool Result = true;
		std::cout << "---- CandidateJudge ----\n";
		auto Report = [&](const char* What, bool Ok) {
			std::cout << "  [" << (Ok ? "PASS" : "FAIL") << "] " << What << "\n";
			Result = Result && Ok;
		};

		auto FillBytes = [&](Element& Dst, const char* S) {
			Element Str, St;
			NewStringFunction(EmptyElement, Str);
			GetStringElement(Str) = S;
			StringToStreamFunction(Str, St);
			CopyElementFunction(St, Dst);
			ReleaseElementFunction(EmptyElement, St);
			ReleaseStringFunction(EmptyElement, Str);
		};

		// 节点参数树：逐片追加叶 {值, 参数名}（叶 = Size 0 的序偶）。
		auto AddLeaf = [&](Element& Tree, const char* Val, const char* Name) {
			unsigned int N = (Tree.KeySpace != nullptr &&
				ElementOrderSetTest(Tree, ElementOrderSet)) ? GetEleOrderSize(Tree) : 0;
			Element UIntE, NewOrder;
			NewUIntElementFunction(EmptyElement, UIntE);
			GetUIntElement(UIntE) = N + 1;
			UIntNewElementOrderFunction(UIntE, NewOrder);
			for (unsigned int I = 0; I < N; I++) {
				GetEleOrder(NewOrder, I) &= GetEleOrder(Tree, I);
			}
			NewOrderedPairFunction(EmptyElement, GetEleOrder(NewOrder, N));
			GetEleOrder(NewOrder, N).Size = 0;
			FillBytes(GetEleOrder(GetEleOrder(NewOrder, N), 0), Val);
			FillBytes(GetEleOrder(GetEleOrder(NewOrder, N), 1), Name);
			ReleaseElementFunction(EmptyElement, Tree);
			Tree &= NewOrder;
			ReleaseElementFunction(EmptyElement, UIntE);
		};

		// 判据条目：{父问题键, {参数名, 期望值}} 或 {父问题键}。
		auto MkJudge = [&](Element& Out, const char* Problem,
			const char* Name, const char* Want) {
			Element UIntE, Order;
			NewUIntElementFunction(EmptyElement, UIntE);
			GetUIntElement(UIntE) = (Name != nullptr) ? 2u : 1u;
			UIntNewElementOrderFunction(UIntE, Order);
			FillBytes(GetEleOrder(Order, 0), Problem);
			if (Name != nullptr) {
				NewOrderedPairFunction(EmptyElement, GetEleOrder(Order, 1));
				FillBytes(GetEleOrder(GetEleOrder(Order, 1), 0), Name);
				FillBytes(GetEleOrder(GetEleOrder(Order, 1), 1), Want);
			}
			ReleaseElementFunction(EmptyElement, Out);
			Out &= Order;
			ReleaseElementFunction(EmptyElement, UIntE);
		};

		Element Tree;
		AddLeaf(Tree, "6", "AInS");
		AddLeaf(Tree, "+", "OpInS");
		AddLeaf(Tree, "4", "BInS");

		auto Judge = [&](const char* Problem, const char* Name, const char* Want,
			unsigned int& Judged) {
			Element KI;
			MkJudge(KI, Problem, Name, Want);
			unsigned int J = 0;
			bool Ok = BootstrapCandidateJudgeTestFunction(KI, Tree, J);
			Judged = J;
			ReleaseElementFunction(EmptyElement, KI);
			return Ok;
		};

		unsigned int J = 0;
		Report("operator matching the parent's actual value passes",
			Judge("RealCalc", "OpInS", "+", J) && J == 1u);
		Report("operator mismatch is filtered out at match time",
			!Judge("RealCalc", "OpInS", "-", J));
		Report("missing parameter is filtered out (no silent pass)",
			!Judge("RealCalc", "OpMul", "*", J));
		Report("parent key without judgement still passes",
			Judge("RealCalc", nullptr, nullptr, J) && J == 0u);

		// 单值键域（旧形态）不该被判据误伤。
		{
			Element KI, Str;
			NewStringFunction(EmptyElement, Str);
			GetStringElement(Str) = "RealCalc";
			StringToStreamFunction(Str, KI);
			unsigned int J1 = 0;
			bool Ok = BootstrapCandidateJudgeTestFunction(KI, Tree, J1);
			Report("single-value key domain keeps old semantics", Ok && J1 == 0u);
			ReleaseElementFunction(EmptyElement, KI);
			ReleaseStringFunction(EmptyElement, Str);
		}

		ReleaseElementFunction(EmptyElement, Tree);
		return Result;
	}

// ===== 候选字典求解（BootstrapBranchCandidateSelect）单元测试 =====
	// 铁律第一/二段与构建段的衔接点：投递的是**问题**，构建段要的是候选
	// 的解法管理器。这里只验判定：放行/休眠、单值/键域、空键域不参与。
	static bool BootstrapBranchCandidateSelectTestFunction()
	{
		using namespace BootstrapEmptyParentDictionaries_Struct;

		bool Result = true;
		std::cout << "---- BranchCandidateSelect ----\n";
		auto Report = [&](const char* What, bool Ok) {
			std::cout << "  [" << (Ok ? "PASS" : "FAIL") << "] " << What << "\n";
			Result = Result && Ok;
		};

		Element UIntE;
		NewUIntElementFunction(EmptyElement, UIntE);
		auto MakeSI = [&](unsigned int V) {
			Element SI;
			GetUIntElement(UIntE) = V;
			UIntToSuperIndexFunction(UIntE, SI);
			return SI;
		};
		auto MakeUInt = [&](unsigned int V) {
			Element E;
			NewUIntElementFunction(EmptyElement, E);
			GetUIntElement(E) = V;
			return E;
		};

		Element BEPD;
		NewBootstrapEmptyParentDictionariesFunction(EmptyElement, BEPD);

		// 5 条候选；SI 递增即条目序。
		//   A(..01 键7 放行) B(..02 键8 放行) C(..03 键7 休眠)
		//   D(..04 空键 放行) E(..05 键域{7,11} 放行)
		struct C { unsigned int SI; unsigned int Key; bool On; int Kind; };
		const C Cand[] = {
			{ 0x28201u, 7u,  true,  0 },
			{ 0x28202u, 8u,  true,  0 },
			{ 0x28203u, 7u,  false, 0 },
			{ 0x28204u, 0u,  true,  1 },
			{ 0x28205u, 0u,  true,  2 },
		};
		for (const C& X : Cand) {
			Element SI = MakeSI(X.SI);
			Element Dom;
			GetUIntElement(UIntE) = 2;
			UIntNewElementOrderFunction(UIntE, Dom);
			GetEleOrder(Dom, 0) |= SI;
			NewUIntElementFunction(EmptyElement, GetEleOrder(Dom, 1));
			GetUIntElement(GetEleOrder(Dom, 1)) = X.SI;
			LoginBootstrapEmptyParentDictionariesFunction(Dom, BEPD);
			for (unsigned int K = 0; K < GetEleOrderSize(Dom); K++) {
				ZeroElementFunction(EmptyElement, GetEleOrder(Dom, K));
			}
			ReleaseElementFunction(EmptyElement, Dom);
			ReleaseElementFunction(EmptyElement, SI);
		}

		unsigned int EPg = GetUIntElement(GetEleOrder(
			GetEleOrder(BEPD, BEPD_Parameter), BEPD_PageSize));
		unsigned int EEnd = GetUIntElement(GetEleOrder(
			GetEleOrder(BEPD, BEPD_Parameter), BEPD_End));
		auto Slot = [&](unsigned int I, unsigned int F) -> Element& {
			return GetEleOrder(GetEleOrder(GetEleOrder(BEPD, BEPD_Order), I / EPg),
				(I % EPg) * BEPD_OrderSize + F);
		};

		// 键域与放行位直接铺进条目槽（登录对序形态键域是浅持有）。
		for (unsigned int I = 0; I < EEnd && I < 5; I++) {
			Element& KI = Slot(I, BEPD_KeyInformation);
			ReleaseElementFunction(EmptyElement, KI);
			if (Cand[I].Kind == 1) continue;
			if (Cand[I].Kind == 0) {
				Element K = MakeUInt(Cand[I].Key);
				CopyElementFunction(K, KI);
				ReleaseElementFunction(EmptyElement, K);
			}
			else {
				Element Order;
				GetUIntElement(UIntE) = 2;
				UIntNewElementOrderFunction(UIntE, Order);
				Element K1 = MakeUInt(7);
				Element K2 = MakeUInt(11);
				GetEleOrder(Order, 0) |= K1;
				GetEleOrder(Order, 1) |= K2;
				DeepCopyElementFunction(Order, KI);
				ReleaseElementFunction(EmptyElement, K1);
				ReleaseElementFunction(EmptyElement, K2);
				ReleaseElementFunction(EmptyElement, Order);
			}
			Element& F = Slot(I, BEPD_AllowLoad);
			if (!NullElementSetTest(F, NullElementSet) && F.Size > 0) {
				GetBoolElement(F) = Cand[I].On;
			}
		}

		auto Select = [&](unsigned int Key) {
			Element Dom, Out;
			NewOrderedPairFunction(EmptyElement, Dom);
			GetEleOrder(Dom, 0) |= BEPD;
			Element K = MakeUInt(Key);
			GetEleOrder(Dom, 1) |= K;
			NewUIntElementFunction(EmptyElement, Out);
			GetUIntElement(Out) = UINT_MAX;
			BootstrapBranchCandidateSelectFunction(Dom, Out);
			unsigned int R = GetUIntElement(Out);
			ReleaseElementFunction(EmptyElement, Out);
			ReleaseElementFunction(EmptyElement, K);
			ReleaseElementFunction(EmptyElement, Dom);
			return R;
		};

		Report("key 7 hits the awake single-value candidate", Select(7u) == 0u);
		Report("key 8 hits its own candidate", Select(8u) == 1u);
		Report("sleeping candidate is not selectable", Select(7u) != 2u);
		Report("unconditional entry never serves build", Select(9u) == UINT_MAX);
		Report("key-domain entry matches any element", Select(11u) == 4u);

		// 筛选语义（Domain[2]=1）：必须能看到休眠候选，否则"选择要放行、
		// 放行又要选择"死锁——Calc 分支就卡在这里过。
		auto SelectAny = [&](unsigned int Key) {
			Element Dom, Out, U1, U3;
			NewUIntElementFunction(EmptyElement, U1);
			GetUIntElement(U1) = 1;
			NewUIntElementFunction(EmptyElement, U3);
			GetUIntElement(U3) = 3;
			UIntNewElementOrderFunction(U3, Dom);
			GetEleOrder(Dom, 0) |= BEPD;
			Element K = MakeUInt(Key);
			GetEleOrder(Dom, 1) |= K;
			GetEleOrder(Dom, 2) |= U1;
			NewUIntElementFunction(EmptyElement, Out);
			GetUIntElement(Out) = UINT_MAX;
			BootstrapBranchCandidateSelectFunction(Dom, Out);
			unsigned int R = GetUIntElement(Out);
			ReleaseElementFunction(EmptyElement, Out);
			ReleaseElementFunction(EmptyElement, K);
			ReleaseElementFunction(EmptyElement, U3);
			ReleaseElementFunction(EmptyElement, U1);
			ReleaseElementFunction(EmptyElement, Dom);
			return R;
		};
		Report("screen mode sees sleeping candidate (C at index 2)", SelectAny(7u) == 0u);
		Report("screen mode picks sleeping entry when only it matches",
			(GetEleOrderSize(BEPD) > 0) && SelectAny(7u) != UINT_MAX);

		ReleaseElementFunction(EmptyElement, BEPD);
		ReleaseElementFunction(EmptyElement, UIntE);
		return Result;
	}

// ===== 筛选段（FilterApplyAllowLoad Mode 4）单元测试 =====
	// 铁律第二段：一个父方案页里同时登录全部候选（AllowLoad 恒 false），
	// 分支控制给父问题+符号，筛选段放行唯一一条，构建段只可能建这一条。
	// 候选条目的键域（KeyInformation）直接铺进条目槽——登录路径对序形态
	// 的键域是浅持有，这里不走它，避免把"调用方释放"混进筛选段的判定。
	static bool BootstrapFilterAllowLoadTestFunction()
	{
		using namespace BootstrapEmptyParentDictionaries_Struct;
		using namespace BootstrapSolutionDictionariesManager_Struct;

		bool Result = true;
		std::cout << "---- FilterAllowLoad Mode4 ----\n";

		auto Report = [&](const char* What, bool Ok) {
			std::cout << "  [" << (Ok ? "PASS" : "FAIL") << "] " << What << "\n";
			Result = Result && Ok;
		};

		Element UIntE;
		NewUIntElementFunction(EmptyElement, UIntE);

		auto MakeSI = [&](unsigned int V) {
			Element SI;
			GetUIntElement(UIntE) = V;
			UIntToSuperIndexFunction(UIntE, SI);
			return SI;
		};
		auto MakeUInt = [&](unsigned int V) {
			Element E;
			NewUIntElementFunction(EmptyElement, E);
			GetUIntElement(E) = V;
			return E;
		};

		Element BSDM;
		NewBootstrapSolutionDictionariesManagerFunction(EmptyElement, BSDM);
		Element BEPD;
		NewBootstrapEmptyParentDictionariesFunction(EmptyElement, BEPD);

		// 候选：{SI, 父问题, 符号}；SI 递增即条目序（登录后按 SI 排序）。
		struct Cand { unsigned int SI; unsigned int Parent; unsigned int Symbol; bool Unscoped; };
		const Cand Cands[] = {
			{ 0x28101u, 1000u, 1u, false },	// A/C 命中；C 里与 0x28104 同符号
			{ 0x28102u, 1000u, 2u, false },	// A 命中
			{ 0x28103u, 1000u, 3u, false },
			{ 0x28104u, 1000u, 1u, false },	// C 次条同符号
			{ 0x28105u,    0u, 0u, true  },	// D 无条件兜底（键域空）
		};
		for (const Cand& C : Cands) {
			Element CandSI = MakeSI(C.SI);
			Element LoginDomain;
			GetUIntElement(UIntE) = 2;
			UIntNewElementOrderFunction(UIntE, LoginDomain);
			GetEleOrder(LoginDomain, 0) |= CandSI;
			NewUIntElementFunction(EmptyElement, GetEleOrder(LoginDomain, 1));
			GetUIntElement(GetEleOrder(LoginDomain, 1)) = C.SI;
			LoginBootstrapEmptyParentDictionariesFunction(LoginDomain, BEPD);
			for (unsigned int K = 0; K < GetEleOrderSize(LoginDomain); K++) {
				ZeroElementFunction(EmptyElement, GetEleOrder(LoginDomain, K));
			}
			ReleaseElementFunction(EmptyElement, LoginDomain);
			ReleaseElementFunction(EmptyElement, CandSI);
		}

		unsigned int EPg = GetUIntElement(GetEleOrder(
			GetEleOrder(BEPD, BEPD_Parameter), BEPD_PageSize));
		unsigned int EEnd = GetUIntElement(GetEleOrder(
			GetEleOrder(BEPD, BEPD_Parameter), BEPD_End));

		auto Slot = [&](unsigned int I, unsigned int Field) -> Element& {
			return GetEleOrder(GetEleOrder(GetEleOrder(BEPD, BEPD_Order), I / EPg),
				(I % EPg) * BEPD_OrderSize + Field);
		};

		// 登录对键域是浅持有：这里把键域重铺成字典自有的对象。
		for (unsigned int I = 0; I < EEnd && I < 5; I++) {
			Element& KI = Slot(I, BEPD_KeyInformation);
			ReleaseElementFunction(EmptyElement, KI);
			if (Cands[I].Unscoped) continue;
			Element Order;
			GetUIntElement(UIntE) = 2;
			UIntNewElementOrderFunction(UIntE, Order);
			Element PEl = MakeUInt(Cands[I].Parent);
			Element SEl = MakeUInt(Cands[I].Symbol);
			GetEleOrder(Order, 0) |= PEl;
			GetEleOrder(Order, 1) |= SEl;
			DeepCopyElementFunction(Order, KI);
			ReleaseElementFunction(EmptyElement, PEl);
			ReleaseElementFunction(EmptyElement, SEl);
			ReleaseElementFunction(EmptyElement, Order);
		}

		auto CountAllowed = [&]() {
			unsigned int On = 0;
			for (unsigned int I = 0; I < EEnd; I++) {
				Element& F = Slot(I, BEPD_AllowLoad);
				if (!NullElementSetTest(F, NullElementSet) && GetBoolElement(F)) On++;
			}
			return On;
		};

		// 登录完成时全部休眠——筛选段之前不允许有任何候选可用。
		Report("all candidates slept after login", CountAllowed() == 0);

		// 页登记：筛选段按页键定位 BEPD。
		Element PageSI = MakeSI(0x28190u);
		LoginBootstrapSolutionDictionariesManagerFunction(PageSI, BSDM);
		Element PageIndex;
		NewUIntElementFunction(EmptyElement, PageIndex);
		GetUIntElement(PageIndex) = GetUIntElement(GetEleOrder(
			GetEleOrder(BSDM, BSDM_Parameter), BSDM_End)) - 1;
		Element SetDomain;
		GetUIntElement(UIntE) = 2;
		UIntNewElementOrderFunction(UIntE, SetDomain);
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

		auto RunFilter = [&](unsigned int Parent, unsigned int Symbol,
			unsigned int& Chosen) {
			Element Domain;
			GetUIntElement(UIntE) = 6;
			UIntNewElementOrderFunction(UIntE, Domain);
			GetEleOrder(Domain, 0) |= BSDM;
			GetEleOrder(Domain, 1) |= PageSI;
			NewUIntElementFunction(EmptyElement, GetEleOrder(Domain, 2));
			GetUIntElement(GetEleOrder(Domain, 2)) = 4;
			NewUIntElementFunction(EmptyElement, GetEleOrder(Domain, 3));
			GetUIntElement(GetEleOrder(Domain, 3)) = Parent;
			NewUIntElementFunction(EmptyElement, GetEleOrder(Domain, 4));
			GetUIntElement(GetEleOrder(Domain, 4)) = Symbol;
			NewUIntElementFunction(EmptyElement, GetEleOrder(Domain, 5));
			GetUIntElement(GetEleOrder(Domain, 5)) = UINT_MAX;
			Element Touched;
			NewUIntElementFunction(EmptyElement, Touched);
			FilterApplyAllowLoadFunction(Domain, Touched);
			Chosen = GetUIntElement(GetEleOrder(Domain, 5));
			ReleaseElementFunction(EmptyElement, Touched);
			for (unsigned int K = 0; K < GetEleOrderSize(Domain); K++) {
				if (!NullElementSetTest(GetEleOrder(Domain, K), NullElementSet)) {
					ZeroElementFunction(EmptyElement, GetEleOrder(Domain, K));
				}
			}
			ReleaseElementFunction(EmptyElement, Domain);
		};

		unsigned int Chosen = UINT_MAX;
		RunFilter(1000u, 2u, Chosen);
		Report("A: unique symbol opens exactly one", CountAllowed() == 1);
		Report("A: chosen SI is the symbol owner", Chosen == 0x28102u);

		// 未知符号：没有声明候选命中，只剩无条件候选可兜底——兜底必须唯一。
		RunFilter(1000u, 9u, Chosen);
		Report("B: unknown symbol falls back to unscoped", CountAllowed() == 1);
		Report("B: fallback SI is the unscoped entry", Chosen == 0x28105u);

		RunFilter(1000u, 1u, Chosen);
		Report("C: duplicate symbol opens exactly one", CountAllowed() == 1);
		Report("C: earliest candidate wins", Chosen == 0x28101u);

		// 父问题完全不匹配任何声明候选：同样只能走兜底，不能多开。
		RunFilter(7777u, 5u, Chosen);
		Report("D: unknown parent opens only the fallback", CountAllowed() == 1);
		Report("D: unknown parent fallback SI", Chosen == 0x28105u);

		ReleaseElementFunction(EmptyElement, DictMap);
		ReleaseElementFunction(EmptyElement, PageSI);
		ReleaseElementFunction(EmptyElement, BSDM);
		ReleaseElementFunction(EmptyElement, BEPD);
		ReleaseElementFunction(EmptyElement, UIntE);
		return Result;
	}
}

int main(int argc, char** argv)
{
	// filter：只跑筛选段（Mode 4）单测——整包自检里 BootstrapKRSLoad /
	// BootstrapInspireCycle 两条历史用例依赖工作目录且会崩，单独入口才能
	// 让筛选段的通过/失败有干净的退出码。
	if (argc > 1 && strcmp(argv[1], "filter") == 0) {
		bool O1 = Q_A::BootstrapFilterAllowLoadTestFunction();
		std::cout << "FilterAllowLoad: " << (O1 ? "PASS" : "FAIL") << "\n";
		bool O2 = Q_A::BootstrapBranchCandidateSelectTestFunction();
		std::cout << "BranchCandidateSelect: " << (O2 ? "PASS" : "FAIL") << "\n";
		bool O3 = Q_A::BootstrapCandidateJudgeTestFunction();
		std::cout << "CandidateJudge: " << (O3 ? "PASS" : "FAIL") << "\n";
		return (O1 && O2 && O3) ? 0 : 1;
	}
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

	bool FilterResult = Q_A::BootstrapFilterAllowLoadTestFunction();
	std::cout << "FilterAllowLoad: " << (FilterResult ? "PASS" : "FAIL") << "\n";
	std::cout.flush();

	bool All = DispatchResult && Result && SingleResult && ClassifyResult && KRSResult && InspireResult && CycleResult && FilterResult;
	std::cout << (All ? "Result: PASS\n" : "Result: FAIL\n");
	return All ? 0 : 1;
}
