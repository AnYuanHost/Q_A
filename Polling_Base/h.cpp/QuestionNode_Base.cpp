#include"QuestionNode_Base.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"Solution/h.cpp/Solution.h"
#include<unordered_map>
#include<atomic>
#include<cstdio>
#include<cstring>

namespace Q_A {

	using namespace QuestionNode_Struct;

	std::recursive_mutex QuestionFlowMapMutex;

	static std::unordered_map<char*, unsigned int> QuestionFlowExecCountMap;

	// 期一修复：Enter 侧以节点 RangeTree 缓冲为键（每 PD 唯一），
	// InFlight 查询侧以引擎元素为键——键不匹配致引擎级在飞计数
	// 恒为 0，排空门/静默收尾形同虚设。改为进程级原子计数（跨
	// 引擎保守合并）；引擎级分桶待期二所有权协议落地后恢复。
	static std::atomic<unsigned int> QuestionFlowGlobalInFlight(0);

	void QuestionFlowExecEnter(Element& Engine)
	{
		QuestionFlowGlobalInFlight++;
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (Engine.KeySpace != nullptr) {
			QuestionFlowExecCountMap[Engine.KeySpace]++;
		}
	}

	void QuestionFlowExecLeave(Element& Engine)
	{
		if (QuestionFlowGlobalInFlight > 0) {
			QuestionFlowGlobalInFlight--;
		}
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (Engine.KeySpace != nullptr &&
			QuestionFlowExecCountMap[Engine.KeySpace] > 0) {
			QuestionFlowExecCountMap[Engine.KeySpace]--;
		}
	}

	unsigned int QuestionFlowExecInFlight(Element& Engine)
	{
		return QuestionFlowGlobalInFlight;
	}

	static std::unordered_map<char*, bool> QuestionFlowQuiesceMap;

	void QuestionFlowQuiesceSet(Element& Engine)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (Engine.KeySpace != nullptr) {
			QuestionFlowQuiesceMap[Engine.KeySpace] = true;
		}
	}

	bool QuestionFlowQuiesced(Element& Engine)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (Engine.KeySpace == nullptr) {
			return false;
		}
		return QuestionFlowQuiesceMap[Engine.KeySpace];
	}

	// 静默期仍须派发的节点 map 名：引擎机件 + 自举基础设施
	// （主循环捕获/构建/收尾判定 + 收尾/注销图的全部原语）。
	// 业务解法节点不在表中——静默后一律不再派发。
	bool QuestionFlowQuiesceBypass(Element& NodeMI)
	{
		static const char* AllowNames[] = {
			"KRSPollingDrivenZeroReplace", "KRSPollingDrivenZeroRecyclePD",
			"KRSPollingDrivenZeroAllotPD", "KRSPollingDrivenZeroPushBack",
			"KRSPollingDrivenZeroRecycle",
			"BootstrapInspireWindDown", "BootstrapCatchInspire",
			"BootstrapBuildKeyedSolution", "BootstrapInspireRearm",
			"BootstrapWaitInspireDrain", "BootstrapPostInspireQuestion",
			"BootstrapSetBool", "BootstrapClearBool",
			"BootstrapSetEngineExit", "BootstrapReleaseByType",
			"ReleaseElement", "ReleaseSolutionLanguageExplainManager",
			"ReleaseSolutionFactory", "NewBoolElement" };
		if (NodeMI.KeySpace == nullptr) {
			return false;
		}
		for (unsigned int midK = 0; midK < sizeof(AllowNames) / sizeof(AllowNames[0]); midK++) {
			size_t NameLen = strlen(AllowNames[midK]);
			if (NodeMI.Size == NameLen + 1 &&
				memcmp(NodeMI.KeySpace, AllowNames[midK], NameLen) == 0) {
				return true;
			}
		}
		return false;
	}

	bool SetQuestionNodeStateFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionNode_StateCode;

		GetUIntElement(GetEleOrder(Range, MapActiveState)) = GetUIntElement(Domain);

		return true;
	}

	Map SetQuestionNodeState(&UIntSet, &QuestionNodeSet, SetQuestionNodeStateFunction);

	bool QuestionParameterNodeTest(Element& Ele, Set& S)
	{
		if (PointerSetTest(Ele, PointerSet)) {
			return true;
		}
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			unsigned int midI, OrderSize;
			OrderSize = GetEleOrderSize(Ele);
			for (midI = 0; midI < OrderSize; midI++) {
				if (!QuestionParameterNodeTest(GetEleOrder(Ele, midI), S)) {
					return false;
				}
			}
		}
		return false;
	}

	Set QuestionParameterNode(EmptyElement, QuestionParameterNodeTest);

	bool ReleaseQuestionParameterNodeFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (NullElementSetTest(Range, NullElementSet)) {
			return true;
		}
		if (PointerSetTest(Range, NullElementSet)) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(*(Element*)GetPointerElement(Range), 0));
			ReleaseElementFunction(EmptyElement, GetEleOrder(*(Element*)GetPointerElement(Range), 1));
			ReleaseElementFunction(EmptyElement, *(Element*)GetPointerElement(Range));
		}
		if (ElementOrderSetTest(Range, ElementOrderSet)) {
			for (unsigned int midI = 0; midI < GetEleOrderSize(Range); midI++) {
				ReleaseQuestionParameterNodeFunction(EmptyElement, GetEleOrder(Range, midI));
			}
			ReleaseElementFunction(EmptyElement, Range);
		}
		return true;
	}

	Map ReleaseQuestionParameterNode(&NullElementSet, &QuestionParameterNode, ReleaseQuestionParameterNodeFunction);

	bool QuestionNodeSetTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 6) {
				if (ElementOrderSetTest(GetEleOrder(Ele, AntecedentQuestionOrder), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, PostQuestionOrder), ElementOrderSet) &&
					SuperIndexSetTest (GetEleOrder(Ele, MapInformation), SuperIndexSet) &&
					QuestionParameterNodeTest(GetEleOrder(Ele, DomainTree), QuestionParameterNode) &&
					QuestionParameterNodeTest(GetEleOrder(Ele, RangeTree), QuestionParameterNode) &&
					UIntSetTest(GetEleOrder(Ele, MapActiveState), UIntSet) &&
					SuperIndexSetTest(GetEleOrder(Ele, SuperIndex), SuperIndexSet)){
					unsigned int midI, PageSize;
					PageSize = GetEleOrderSize(GetEleOrder(Ele, AntecedentQuestionOrder));
					for (midI = 0; midI < PageSize; midI++) {
						if (!UIntSetTest(GetEleOrder(GetEleOrder(Ele, AntecedentQuestionOrder), midI), UIntSet)) {
							return false;
						}
					}
					PageSize = GetEleOrderSize(GetEleOrder(Ele, PostQuestionOrder));
					for (midI = 0; midI < PageSize; midI++) {
						if (!UIntSetTest(GetEleOrder(GetEleOrder(Ele, PostQuestionOrder), midI), UIntSet)) {
							return false;
						}
					}
					return true;
				}
			}
		}
		return false;
	}

	Set QuestionNodeSet(EmptyElement, QuestionNodeSetTest);

	bool NewQuestionNodeFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = 9;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, MapActiveState));
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, LastAddress));
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, NextAddress));

		GetUIntElement(GetEleOrder(Range, MapActiveState)) = QuestionNode_StateCode::QN_Zero;
		GetUIntElement(GetEleOrder(Range, LastAddress)) = UINT_MAX;
		GetUIntElement(GetEleOrder(Range, NextAddress)) = UINT_MAX;

		return true;
	}

	Map NewQuestionNode(&NullElementSet, &NullElementSet, NewQuestionNodeFunction);

	bool SetQuestionNodeSuperIndexFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionNode_Struct;

		if (!NullElementSetTest(GetEleOrder(Range, SuperIndex), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, SuperIndex) &= Domain;

		return true;
	}

	Map SetQuestionNodeSuperIndex(&SuperIndexSet, &QuestionNodeSet, SetQuestionNodeSuperIndexFunction);

	bool SetQuestionNodeAntecedentFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (!NullElementSetTest(GetEleOrder(Range, AntecedentQuestionOrder), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}
		GetEleOrder(Range, AntecedentQuestionOrder) &= Domain;
		return true;
	}

	Map SetQuestionNodeAntecedent(&ElementOrderSet, &QuestionNodeSet, SetQuestionNodeAntecedentFunction);

	bool GetQuestionNodeAntecedentFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Range &= GetEleOrder(Domain, AntecedentQuestionOrder);
		return true;
	}

	Map GetQuestionNodeAntecedent(&QuestionNodeSet, &NullElementSet, GetQuestionNodeAntecedentFunction);

	bool SetQuestionNodePostFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (!NullElementSetTest(GetEleOrder(Range, PostQuestionOrder), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}
		GetEleOrder(Range, PostQuestionOrder) &= Domain;
		return true;
	}

	Map SetQuestionNodePost(&ElementOrderSet, &QuestionNodeSet, SetQuestionNodePostFunction);

	bool GetQuestionNodePostFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Range &= GetEleOrder(Range, PostQuestionOrder);
		return true;
	}

	Map GetQuestionNodePost(&QuestionNodeSet, &NullElementSet, GetQuestionNodePostFunction);

	bool SetQuestionNodeMapInformationFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (!NullElementSetTest(GetEleOrder(Range, MapInformation), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}
		GetEleOrder(Range, MapInformation) &= Domain;
		return true;
	}

	Map SetQuestionNodeMapInformation(&SuperIndexSet, &QuestionNodeSet, SetQuestionNodeMapInformationFunction);

	bool GetQuestionNodeDomainFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Range &= GetEleOrder(Domain, DomainTree);
		return true;
	}

	Map GetQuestionNodeDomain(&QuestionNodeSet, &NullElementSet, GetQuestionNodeDomainFunction);

	bool SetQuestionNodeDomainFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (!NullElementSetTest(GetEleOrder(Range, DomainTree), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}
		GetEleOrder(Range, DomainTree) &= Domain;
		return true;
	}

	Map SetQuestionNodeDomain(&QuestionParameterNode, &QuestionNodeSet, SetQuestionNodeDomainFunction);

	bool GetQuestionNodeRangeFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Range &= GetEleOrder(Domain, RangeTree);
		return true;
	}

	Map GetQuestionNodeRange(&QuestionNodeSet, &NullElementSet, GetQuestionNodeRangeFunction);

	bool SetQuestionNodeRangeFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (!NullElementSetTest(GetEleOrder(Range, RangeTree), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}
		GetEleOrder(Range, RangeTree) &= Domain;
		return true;
	}

	Map SetQuestionNodeRange(&QuestionParameterNode, &QuestionNodeSet, SetQuestionNodeRangeFunction);

	bool ReleaseQuestionNodeFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		unsigned int midI;
		
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, AntecedentQuestionOrder)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, AntecedentQuestionOrder), midI));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, AntecedentQuestionOrder));
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, PostQuestionOrder)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PostQuestionOrder), midI));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, PostQuestionOrder));

		ReleaseQuestionParameterNodeFunction(EmptyElement, GetEleOrder(Range, DomainTree));
		ReleaseQuestionParameterNodeFunction(EmptyElement, GetEleOrder(Range, RangeTree));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, MapInformation));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, MapActiveState));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, LastAddress));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, NextAddress));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SuperIndex));

		ReleaseElementFunction(EmptyElement, Range);
		return true;
	}

	Map ReleaseQuestionNode(&NullElementSet, &QuestionNodeSet, ReleaseQuestionNodeFunction);

	bool RecursionCopyQuestionNodeTreeFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (PointerSetTest(GetEleOrder(Domain, 0), PointerSet)) {
			NewPointerElementFunction(EmptyElement, Range);
			
			CopyElementFunction(*(Element*)GetPointerElement(GetEleOrder(Domain, 0)),
				*(Element*)GetPointerElement(Range));
		}
		else {
			Element ParaOrder;

			GetUIntElement(GetEleOrder(Domain, 1)) = 2;
			UIntNewElementOrderFunction(GetEleOrder(Domain, 1), ParaOrder);

			GetUIntElement(GetEleOrder(Domain, 1)) = GetEleOrderSize(GetEleOrder(Domain, 0));
			UIntNewElementOrderFunction(GetEleOrder(Domain, 1), Range);

			unsigned int midI;
			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, 0)); midI++) {
				GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(Domain, 0), midI);
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 1);
				RecursionCopyQuestionNodeTreeFunction(ParaOrder, GetEleOrder(Range, midI));
			}
		}

		return true;
	}

	Map RecursionCopyQuestionNodeTree(&ElementOrderSet, &NullElementSet, RecursionCopyQuestionNodeTreeFunction);

	bool CopyQuestionNodeFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		NewQuestionNodeFunction(EmptyElement, Range);

		GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(Domain, AntecedentQuestionOrder));
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, AntecedentQuestionOrder));

		unsigned int midI;

		for (midI = 0; midI < GetUIntElement(UIntElement); midI++) {
			CopyElementFunction(GetEleOrder(GetEleOrder(Domain, AntecedentQuestionOrder), midI),
				GetEleOrder(GetEleOrder(Range, AntecedentQuestionOrder), midI));
		}

		GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(Domain, PostQuestionOrder));
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, PostQuestionOrder));

		for (midI = 0; midI < GetUIntElement(UIntElement); midI++) {
			CopyElementFunction(GetEleOrder(GetEleOrder(Domain, PostQuestionOrder), midI),
				GetEleOrder(GetEleOrder(Range, PostQuestionOrder), midI));
		}

		CopyElementFunction(GetEleOrder(Domain, MapInformation), GetEleOrder(Range, MapInformation));

		Element ParaOrder;
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, DomainTree);
		NewUIntElementFunction(EmptyElement, GetEleOrder(ParaOrder, 1));

		RecursionCopyQuestionNodeTreeFunction(ParaOrder, GetEleOrder(Range, DomainTree));

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, RangeTree);
		
		RecursionCopyQuestionNodeTreeFunction(ParaOrder, GetEleOrder(Range, RangeTree));

		ReleaseElementFunction(EmptyElement, GetEleOrder(ParaOrder, 1));

		CopyElementFunction(GetEleOrder(Domain, MapActiveState), GetEleOrder(Range, MapActiveState));

		CopyElementFunction(GetEleOrder(Domain, LastAddress), GetEleOrder(Range, LastAddress));

		CopyElementFunction(GetEleOrder(Domain, NextAddress), GetEleOrder(Range, NextAddress));

		return true;
	}

	Map CopyQuestionNode(&QuestionNodeSet, &NullElementSet, CopyQuestionNodeFunction);

	bool SortQuestionNodeLinkOrderFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		bool SwapState;
		unsigned int midI, midJ, SwapKey;
		for (midI = 0; midI < GetEleOrderSize(Range); midI += 2) {
			SwapState = true;

			for (midJ = GetEleOrderSize(Range) - 2; midJ > midI; midJ -= 2) {
				if (GetUIntElement(GetEleOrder(Range, midJ)) < GetUIntElement(GetEleOrder(Range, midJ - 2))) {

					SwapKey = GetUIntElement(GetEleOrder(Range, midJ));
					GetUIntElement(GetEleOrder(Range, midJ)) = GetUIntElement(GetEleOrder(Range, midJ - 2));
					GetUIntElement(GetEleOrder(Range, midJ - 2)) = SwapKey;

					SwapKey = GetUIntElement(GetEleOrder(Range, midJ + 1));
					GetUIntElement(GetEleOrder(Range, midJ + 1)) = GetUIntElement(GetEleOrder(Range, midJ - 1));
					GetUIntElement(GetEleOrder(Range, midJ - 1)) = SwapKey;

					SwapState = false;
				}
			}

			if (SwapState) {
				break;
			}
		}

		return true;
	}

	Map SortQuestionNodeLinkOrder(&NullElementSet, &ElementOrderSet, SortQuestionNodeLinkOrderFunction);

	bool ReleaseQuestionNodeLinkOrderFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(Range); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, midI));
		}

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseQuestionNodeLinkOrder(&NullElementSet, &ElementOrderSet, ReleaseQuestionNodeLinkOrderFunction);

	using namespace QuestionFlowMap_Struct;

	using namespace QuestionFlowMap_ReplacePackage;

	bool QuestionFlowMapReplacePackageTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 6) {
				if (ElementOrderSetTest(GetEleOrder(Ele, Package_RemoveNode), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, Package_AddNode), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, Package_ResetANP), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, Package_ResetPNA), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, Package_LoginElement), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, Package_LogoutElement), ElementOrderSet)) {
					return true;
				}
			}
		}

		return false;
	}

	Set QuestionFlowMapReplacePackage(EmptyElement, QuestionFlowMapReplacePackageTest);

	bool QuestionFlowMapTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 3) {
				if (ElementOrderSetTest(GetEleOrder(Ele, QFM_FEAddress), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, QFM_Parameter), ElementOrderSet)) {
					if (GetEleOrderSize(GetEleOrder(Ele, QFM_FEAddress)) == 8 &&
						GetEleOrderSize(GetEleOrder(Ele, QFM_Parameter)) == 6) {
						if (UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_FEAddress), QFM_ProcessedF), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_FEAddress), QFM_TractableF), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_FEAddress), QFM_PendingF), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_FEAddress), QFM_UntractableF), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_FEAddress), QFM_ProcessedE), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_FEAddress), QFM_TractableE), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_FEAddress), QFM_PendingE), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_FEAddress), QFM_UntractableE), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_Parameter), QFM_PageSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_Parameter), QFM_ExpandSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_Parameter), QFM_RetainSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_Parameter), QFM_End), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_Parameter), QFM_LazyNumber), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, QFM_Parameter), QFM_FirstEmpty), UIntSet)) {
							return true;
						}
					}
				}
			}
		}

		return false;
	}

	Set QuestionFlowMap(EmptyElement, QuestionFlowMapTest);

	bool NewQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 8;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, QFM_FEAddress));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedF));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableF));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingF));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableF));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedE));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingE));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableE));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedF)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableF)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingF)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableF)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedE)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingE)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableE)) = UINT_MAX;

		GetUIntElement(UIntElement) = 6;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, QFM_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_PageSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_ExpandSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_RetainSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_End));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_LazyNumber));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_FirstEmpty));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_PageSize)) = 16;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_ExpandSize)) = 2;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_RetainSize)) = 3;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_End)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_LazyNumber)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_FirstEmpty)) = UINT_MAX;

		return true;
	}

	Map NewQuestionFlowMap(&NullElementSet, &NullElementSet, NewQuestionFlowMapFunction);

	bool ExpandQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (Domain.KeySpace == nullptr || Domain.Size < 3) {
			throw Element(ExceptionCode::MemoryOut, nullptr);
		}
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, QFM_Parameter), QFM_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain, QFM_Parameter), QFM_End));
		unsigned int OrderSize = GetEleOrderSize(GetEleOrder(Domain, QFM_Order));

		if (End == PageSize * OrderSize) {
			unsigned int ExpandSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, QFM_Parameter), QFM_ExpandSize));
			unsigned int midI;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			Element EleOrder;
			GetUIntElement(UIntElement) = OrderSize + ExpandSize;
			UIntNewElementOrderFunction(UIntElement, EleOrder);
			
			GetUIntElement(UIntElement) = PageSize;
			for (midI = 0; midI < OrderSize; midI++) {
				GetEleOrder(EleOrder, midI) &= GetEleOrder(GetEleOrder(Domain, QFM_Order), midI);
			}
			for (midI; midI < OrderSize + ExpandSize; midI++) {
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(EleOrder, midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Domain, QFM_Order));
			GetEleOrder(Domain, QFM_Order) &= EleOrder;
		}

		NewQuestionNodeFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, QFM_Order), End / PageSize), End % PageSize));

		GetUIntElement(Range) = End;
		GetUIntElement(GetEleOrder(GetEleOrder(Domain, QFM_Parameter), QFM_End))++;

		return true;
	}

	Map ExpandQuestionFlowMap(&QuestionFlowMap, &UIntSet, ExpandQuestionFlowMapFunction);

	bool DefragmentQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionNode_StateCode;

		unsigned int FEAddress = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_FirstEmpty));

		if (FEAddress == UINT_MAX) {
			return true;
		}

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_End));
		unsigned int LeastAddress = End - GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_LazyNumber));

		Element EmptyAddress;
		NewUIntElementFunction(EmptyElement, EmptyAddress);
		GetUIntElement(EmptyAddress) = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_FirstEmpty));

		Element SwapElement;
		Element ZeroElement;

		unsigned int midI, midJ;
		unsigned int BackIndex;
		unsigned int NodeLastAddress, NodeNextAddress;
		unsigned int FirstNodeAddress, EndNodeAddress;

		for (midI = End - 1; midI >= LeastAddress; midI--) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= Range;
			GetQuestionFlowMapFunction(ParaPair, SwapElement);

			if (NullElementSetTest(SwapElement, NullElementSet)) {
				continue;
			}

			switch (GetUIntElement(GetEleOrder(SwapElement, MapActiveState)) & 0x7) {
			case QN_TraUntractable:
			case QN_Untractable:
				FirstNodeAddress = QFM_UntractableF;
				EndNodeAddress = QFM_UntractableE;
				break;
			case QN_Pending:
				FirstNodeAddress = QFM_PendingF;
				EndNodeAddress = QFM_PendingE;
				break;
			case QN_Processed:
				FirstNodeAddress = QFM_ProcessedF;
				EndNodeAddress = QFM_ProcessedE;
				break;
			default:
				FirstNodeAddress = QFM_TractableF;
				EndNodeAddress = QFM_TractableE;
				break;
			}

			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(SwapElement, AntecedentQuestionOrder)); midJ += 2) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(SwapElement, AntecedentQuestionOrder), midJ), NullElementSet)) {
					continue;
				}
				BackIndex = GetUIntElement(GetEleOrder(GetEleOrder(SwapElement, AntecedentQuestionOrder), midJ | 0x1));
				GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(SwapElement, AntecedentQuestionOrder), midJ);
				GetEleOrder(ParaPair, 1) |= Range;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				GetUIntElement(GetEleOrder(GetEleOrder(ZeroElement, PostQuestionOrder), BackIndex << 1))
					= GetUIntElement(EmptyAddress);
				ZeroElementFunction(EmptyElement, ZeroElement);
			}
			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(SwapElement, PostQuestionOrder)); midJ += 2) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(SwapElement, PostQuestionOrder), midJ), NullElementSet)) {
					continue;
				}
				BackIndex = GetUIntElement(GetEleOrder(GetEleOrder(SwapElement, PostQuestionOrder), midJ | 0x1));
				GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(SwapElement, PostQuestionOrder), midJ);
				GetEleOrder(ParaPair, 1) |= Range;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				GetUIntElement(GetEleOrder(GetEleOrder(ZeroElement, AntecedentQuestionOrder), BackIndex << 1))
					= GetUIntElement(EmptyAddress);
				ZeroElementFunction(EmptyElement, ZeroElement);
			}

			NodeLastAddress = GetUIntElement(GetEleOrder(SwapElement, LastAddress));
			NodeNextAddress = GetUIntElement(GetEleOrder(SwapElement, NextAddress));
			if (NodeLastAddress != UINT_MAX) {
				GetUIntElement(UIntElement) = NodeLastAddress;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= Range;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				GetUIntElement(GetEleOrder(ZeroElement, NextAddress)) = GetUIntElement(EmptyAddress);
				ZeroElementFunction(EmptyElement, ZeroElement);
			}
			else {
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), FirstNodeAddress)) = GetUIntElement(EmptyAddress);
			}
			if (NodeNextAddress != UINT_MAX) {
				GetUIntElement(UIntElement) = NodeNextAddress;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= Range;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				GetUIntElement(GetEleOrder(ZeroElement, LastAddress)) = GetUIntElement(EmptyAddress);
				ZeroElementFunction(EmptyElement, ZeroElement);
			}
			else {
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), EndNodeAddress)) = GetUIntElement(EmptyElement);
			}

			GetEleOrder(ParaPair, 0) |= EmptyElement;
			GetEleOrder(ParaPair, 1) &= SwapElement;
			PutQuestionFlowMapFunction(ParaPair, Range);

			for (midJ = GetUIntElement(EmptyAddress) + 1; midJ < LeastAddress; midJ++) {
				GetUIntElement(UIntElement) = midJ;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= Range;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				if (NullElementSetTest(ZeroElement, NullElementSet)) {
					GetUIntElement(EmptyAddress) = midJ;
					ZeroElementFunction(EmptyElement, ZeroElement);
					break;
				}
				ZeroElementFunction(EmptyElement, ZeroElement);
			}
			if (midJ == LeastAddress) {
				break;
			}
		}

		ZeroElementFunction(EmptyElement, ZeroElement);

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_PageSize));
		unsigned int RetainSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_RetainSize));
		unsigned int AimOrderSize = (LeastAddress + RetainSize * PageSize - 1) + 1;

		if (AimOrderSize < GetEleOrderSize(GetEleOrder(Range, QFM_Order))) {
			GetUIntElement(UIntElement) = AimOrderSize;
			Element EleOrder;
			UIntNewElementOrderFunction(UIntElement, EleOrder);
			for (midI = 0; midI < AimOrderSize; midI++) {
				GetEleOrder(EleOrder, midI) &= GetEleOrder(GetEleOrder(Range, QFM_Order), midI);
			}
			for (midI; midI < GetEleOrderSize(GetEleOrder(Range, QFM_Order)); midI++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Order), midI));
			}
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, QFM_Order));
			GetEleOrder(Range, QFM_Order) &= EleOrder;
		}
		
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_LazyNumber)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_FirstEmpty)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_End)) = LeastAddress;

		return true;
	}

	Map DefragmentQuestionFlowMap(&NullElementSet, &QuestionFlowMap, DefragmentQuestionFlowMapFunction);

	bool GetQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QFM_Parameter), QFM_PageSize));

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QFM_Parameter), QFM_End));
		unsigned int PageNumber = GetEleOrderSize(GetEleOrder(GetEleOrder(Domain, 1), QFM_Order));

		if (Address == UINT_MAX || Address >= End || PageSize == 0 ||
			Address / PageSize >= PageNumber) {
			ZeroElementFunction(EmptyElement, Range);
			return true;
		}

		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QFM_Order), Address / PageSize), Address % PageSize);

		return true;
	}

	Map GetQuestionFlowMap(&OrderedPairSet, &NullElementSet, GetQuestionFlowMapFunction);

	bool PutQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_PageSize));

		GetEleOrder(GetEleOrder(GetEleOrder(Range, QFM_Order), Address / PageSize), Address % PageSize) &= GetEleOrder(Domain, 1);

		return true;
	}

	Map PutQuestionFlowMap(&OrderedPairSet, &QuestionFlowMap, PutQuestionFlowMapFunction);

	bool ReadQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QFM_Parameter), QFM_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QFM_Parameter), QFM_End));
		unsigned int PageNumber = GetEleOrderSize(GetEleOrder(GetEleOrder(Domain, 1), QFM_Order));

		// 防御：无效/过期地址（并发摘除或构建异常）返回空元素而非越界解引用。
		if (Address == UINT_MAX || Address >= End || PageSize == 0 ||
			Address / PageSize >= PageNumber) {
			ZeroElementFunction(EmptyElement, Range);
			return true;
		}

		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QFM_Order), Address / PageSize), Address % PageSize);

		return true;
	}

	Map ReadQuestionFlowMap(&OrderedPairSet, &NullElementSet, ReadQuestionFlowMapFunction);

	bool RemoveQuestionFlowMapNodeFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionNode_Struct;
		using namespace QuestionNode_StateCode;
		using namespace QuestionFlowMap_Struct;

		unsigned int Address = GetUIntElement(Domain);
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_End));


		if (Address >= End) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int FE = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_FirstEmpty));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_PageSize));

		if (Address < FE) {
			GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_FirstEmpty)) = Address;
		}

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element Node;

		Element LinkNode;

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= Range;
		ReadQuestionFlowMapFunction(ParaPair, Node);


		switch (GetUIntElement(GetEleOrder(Node, MapActiveState)) & 0x7) {
		case QN_Untractable:
			if (GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableF)) == GetUIntElement(Domain)) {
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableF)) = GetUIntElement(GetEleOrder(Node, NextAddress));
			}
			if (GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableE)) == GetUIntElement(Domain)) {
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableE)) = GetUIntElement(GetEleOrder(Node, LastAddress));
			}
			break;
		case QN_Pending:
			if (GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingF)) == GetUIntElement(Domain)) {
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingF)) = GetUIntElement(GetEleOrder(Node, NextAddress));
			}
			if (GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingE)) == GetUIntElement(Domain)) {
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingE)) = GetUIntElement(GetEleOrder(Node, LastAddress));
			}
			break;
		case QN_Processed:
			if (GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedF)) == GetUIntElement(Domain)) {
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedF)) = GetUIntElement(GetEleOrder(Node, NextAddress));
			}
			if (GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedE)) == GetUIntElement(Domain)) {
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedE)) = GetUIntElement(GetEleOrder(Node, LastAddress));
			}
			break;
		default:
			if (GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableF)) == GetUIntElement(Domain)) {
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableF)) = GetUIntElement(GetEleOrder(Node, NextAddress));
			}
			if (GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE)) == GetUIntElement(Domain)) {
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE)) = GetUIntElement(GetEleOrder(Node, LastAddress));
			}
			break;
		}

		if (GetUIntElement(GetEleOrder(Node, LastAddress)) != UINT_MAX) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(Node, LastAddress);
			GetEleOrder(ParaPair, 1) |= Range;
			ReadQuestionFlowMapFunction(ParaPair, LinkNode);

			GetUIntElement(GetEleOrder(LinkNode, NextAddress)) = GetUIntElement(GetEleOrder(Node, NextAddress));

			ZeroElementFunction(EmptyElement, LinkNode);
		}

		if (GetUIntElement(GetEleOrder(Node, NextAddress)) != UINT_MAX) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(Node, NextAddress);
			GetEleOrder(ParaPair, 1) |= Range;
			ReadQuestionFlowMapFunction(ParaPair, LinkNode);

			GetUIntElement(GetEleOrder(LinkNode, LastAddress)) = GetUIntElement(GetEleOrder(Node, LastAddress));

			ZeroElementFunction(EmptyElement, LinkNode);
		}

		ZeroElementFunction(EmptyElement, Node);

		ReleaseQuestionNodeFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, QFM_Order), Address / PageSize), Address % PageSize));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_LazyNumber))++;

		return true;
	}

	Map RemoveQuestionFlowMapNode(&UIntSet, &QuestionFlowMap, RemoveQuestionFlowMapNodeFunction);

	bool TurnOrderToActiveQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		unsigned int NodeLastAddress;
		unsigned int NodeNextAddress;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ZeroElement;
		Element TurnNode;

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= Range;
		ReadQuestionFlowMapFunction(ParaPair, TurnNode);

		NodeLastAddress = GetUIntElement(GetEleOrder(TurnNode, LastAddress));
		NodeNextAddress = GetUIntElement(GetEleOrder(TurnNode, NextAddress));
		if (NodeLastAddress != UINT_MAX) {
			GetUIntElement(UIntElement) = NodeLastAddress;
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= Range;
			ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
			GetUIntElement(GetEleOrder(ZeroElement, NextAddress)) = NodeNextAddress;
			ZeroElementFunction(EmptyElement, ZeroElement);
		}
		else {
			GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingF)) = NodeNextAddress;
		}
		if (NodeNextAddress != UINT_MAX) {
			GetUIntElement(UIntElement) = NodeNextAddress;
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= Range;
			ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
			GetUIntElement(GetEleOrder(ZeroElement, LastAddress)) = NodeLastAddress;
			ZeroElementFunction(EmptyElement, ZeroElement);
		}
		else {
			GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingE)) = NodeLastAddress;
		}

		NodeLastAddress = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE));
		if (NodeLastAddress == UINT_MAX) {
			GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE))
				= GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableF))
				= GetUIntElement(Domain);
			GetUIntElement(GetEleOrder(TurnNode, LastAddress))
				= GetUIntElement(GetEleOrder(TurnNode, NextAddress))
				= UINT_MAX;
		}
		else {
			GetUIntElement(UIntElement) = NodeLastAddress;
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= Range;
			ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
			GetUIntElement(GetEleOrder(ZeroElement, NextAddress)) = GetUIntElement(Domain);
			ZeroElementFunction(EmptyElement, ZeroElement);

			GetUIntElement(GetEleOrder(TurnNode, LastAddress)) = NodeLastAddress;
			GetUIntElement(GetEleOrder(TurnNode, NextAddress)) = UINT_MAX;

			GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE)) = GetUIntElement(Domain);
		}

		GetUIntElement(UIntElement) = QuestionNode_StateCode::QN_Tractable;
		SetQuestionNodeStateFunction(UIntElement, TurnNode);

		ZeroElementFunction(EmptyElement, TurnNode);

		return true;
	}

	Map TurnOrderToActiveQuestionFlowMap(&UIntSet, &QuestionFlowMap, TurnOrderToActiveQuestionFlowMapFunction);

	bool OrderAddQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_StateCode;
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element KeyNode;

		Element LinkNode;

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= Range;
		ReadQuestionFlowMapFunction(ParaPair, KeyNode);

		switch (GetUIntElement(GetEleOrder(KeyNode, MapActiveState)) & 0x7) {
		case QN_TraUntractable:
		case QN_Untractable:

			if (GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableF)) == UINT_MAX) {
				
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableE)) = GetUIntElement(Domain);
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableF)) = GetUIntElement(Domain);

				GetUIntElement(GetEleOrder(KeyNode, LastAddress)) = UINT_MAX;
				GetUIntElement(GetEleOrder(KeyNode, NextAddress)) = UINT_MAX;
			}
			else {
				GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableE));
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= Range;
				ReadQuestionFlowMapFunction(ParaPair, LinkNode);

				GetUIntElement(GetEleOrder(LinkNode, NextAddress)) = GetUIntElement(Domain);

				GetUIntElement(GetEleOrder(KeyNode, LastAddress)) = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableE));
				GetUIntElement(GetEleOrder(KeyNode, NextAddress)) = UINT_MAX;

				ZeroElementFunction(EmptyElement, LinkNode);

				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableE)) = GetUIntElement(Domain);

			}

			break;

		case QN_Pending:

			if (GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingE)) == UINT_MAX) {
				
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingE)) = GetUIntElement(Domain);
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingF)) = GetUIntElement(Domain);

				GetUIntElement(GetEleOrder(KeyNode, LastAddress)) = UINT_MAX;
				GetUIntElement(GetEleOrder(KeyNode, NextAddress)) = UINT_MAX;
			}
			else {
				GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingE));
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= Range;
			ReadQuestionFlowMapFunction(ParaPair, LinkNode);

				GetUIntElement(GetEleOrder(LinkNode, NextAddress)) = GetUIntElement(Domain);

				GetUIntElement(GetEleOrder(KeyNode, LastAddress)) = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingE));
				GetUIntElement(GetEleOrder(KeyNode, NextAddress)) = UINT_MAX;

				ZeroElementFunction(EmptyElement, LinkNode);

				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingE)) = GetUIntElement(Domain);

			}

			break;

		case QN_Processed:

			if (GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedE)) == UINT_MAX) {
				
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedE)) = GetUIntElement(Domain);
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedF)) = GetUIntElement(Domain);
			
				GetUIntElement(GetEleOrder(KeyNode, LastAddress)) = UINT_MAX;
				GetUIntElement(GetEleOrder(KeyNode, NextAddress)) = UINT_MAX;
			}
			else {
				GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedE));
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= Range;
			ReadQuestionFlowMapFunction(ParaPair, LinkNode);

				GetUIntElement(GetEleOrder(LinkNode, NextAddress)) = GetUIntElement(Domain);

				GetUIntElement(GetEleOrder(KeyNode, LastAddress)) = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedE));
				GetUIntElement(GetEleOrder(KeyNode, NextAddress)) = UINT_MAX;

				ZeroElementFunction(EmptyElement, LinkNode);

				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedE)) = GetUIntElement(Domain);

			}

			break;

		default:

			if (GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE)) == UINT_MAX) {

				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE)) = GetUIntElement(Domain);
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableF)) = GetUIntElement(Domain);

				GetUIntElement(GetEleOrder(KeyNode, LastAddress)) = UINT_MAX;
				GetUIntElement(GetEleOrder(KeyNode, NextAddress)) = UINT_MAX;

			}
			else {
				GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE));
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= Range;
			ReadQuestionFlowMapFunction(ParaPair, LinkNode);

				GetUIntElement(GetEleOrder(LinkNode, NextAddress)) = GetUIntElement(Domain);

				GetUIntElement(GetEleOrder(KeyNode, LastAddress)) = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE));
				GetUIntElement(GetEleOrder(KeyNode, NextAddress)) = UINT_MAX;

				ZeroElementFunction(EmptyElement, LinkNode);

				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE)) = GetUIntElement(Domain);
			}

			break;
		}

		ZeroElementFunction(EmptyElement, KeyNode);

		return true;
	}

	Map OrderAddQuestionFlowMap(&UIntSet, &QuestionFlowMap, OrderAddQuestionFlowMapFunction);

	bool FirstTractableQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		GetUIntElement(Range) = GetUIntElement(GetEleOrder(GetEleOrder(Domain, QFM_FEAddress), QFM_TractableF));

		return true;
	}

	Map FirstTractableQuestionFlowMap(&QuestionFlowMap, &UIntSet, FirstTractableQuestionFlowMapFunction);

	bool FirstPendingQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		GetUIntElement(Range) = GetUIntElement(GetEleOrder(GetEleOrder(Domain, QFM_FEAddress), QFM_PendingF));

		return true;
	}

	Map FirstPendingQuestionFlowMap(&QuestionFlowMap, &UIntSet, FirstPendingQuestionFlowMapFunction);

	bool FirstProcessedQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		GetUIntElement(Range) = GetUIntElement(GetEleOrder(GetEleOrder(Domain, QFM_FEAddress), QFM_ProcessedF));

		return true;
	}

	Map FirstProcessedQuestionFlowMap(&QuestionFlowMap, &UIntSet, FirstProcessedQuestionFlowMapFunction);

	bool FirstUntractableQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		GetUIntElement(Range) = GetUIntElement(GetEleOrder(GetEleOrder(Domain, QFM_FEAddress), QFM_UntractableF));

		return true;
	}

	Map FirstUntractableQuestionFlowMap(&QuestionFlowMap, &UIntSet, FirstUntractableQuestionFlowMapFunction);

	bool NextQuestionFlowMapAddressFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QFM_Parameter), QFM_PageSize));
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		Element* EleTest = &GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 1), QFM_Order), Address / PageSize), Address % PageSize);

		GetUIntElement(Range) = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 1), QFM_Order), Address / PageSize), Address % PageSize), NextAddress));

		return true;
	}

	Map NextQuestionFlowMapAddress(&OrderedPairSet, &UIntSet, NextQuestionFlowMapAddressFunction);

	bool BackPushQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionNode_StateCode;
		using namespace QuestionNode_Struct;

		unsigned int midI, midJ;
		unsigned int PostQuestionOrderSize;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_PageSize));

		unsigned int NodeAddress;
		unsigned int NodeLastAddress, NodeNextAddress;

		unsigned int PostAddress;

		unsigned int CycleNextAddress;

		NodeAddress = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableF));

		unsigned int PostAddressArray[64];
		unsigned int PostNumber = 0;

		unsigned int PostAddAddress;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element TractableNode;

		unsigned int UIntTest = UINT_MAX;

		Element* EleTest;

		while (1) {
			if (NodeAddress == UINT_MAX) {
				break;
			}

			TractableNode |= GetEleOrder(GetEleOrder(GetEleOrder(Range, QFM_Order), NodeAddress / PageSize), NodeAddress % PageSize);
			
			CycleNextAddress = GetUIntElement(GetEleOrder(TractableNode, NextAddress));

			if ((GetUIntElement(GetEleOrder(TractableNode, MapActiveState)) & 0x7) == QN_Success) {

				Element* EleTest = &GetEleOrder(TractableNode, MapInformation);

				NodeLastAddress = GetUIntElement(GetEleOrder(TractableNode, LastAddress));
				NodeNextAddress = GetUIntElement(GetEleOrder(TractableNode, NextAddress));

				if (NodeLastAddress != UINT_MAX) {
					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, QFM_Order), NodeLastAddress / PageSize), NodeLastAddress % PageSize), NextAddress)) =
						NodeNextAddress;
				}
				else {
					GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableF)) = NodeNextAddress;
				}

				if (NodeNextAddress != UINT_MAX) {
					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, QFM_Order), NodeNextAddress / PageSize), NodeNextAddress % PageSize), LastAddress)) =
						NodeLastAddress;
				}
				else {
					GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE)) = NodeLastAddress;
				}

				NodeLastAddress = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedE));

				if (NodeLastAddress == UINT_MAX) {
					GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedE))
						= GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedF))
						= NodeAddress;
					GetUIntElement(GetEleOrder(TractableNode, NextAddress)) 
					= GetUIntElement(GetEleOrder(TractableNode, LastAddress)) = UINT_MAX;
				}
				else {
					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, QFM_Order), NodeLastAddress / PageSize), NodeLastAddress % PageSize), NextAddress))
						= NodeAddress;
					GetUIntElement(GetEleOrder(TractableNode, LastAddress)) = NodeLastAddress;
					GetUIntElement(GetEleOrder(TractableNode, NextAddress)) = UINT_MAX;
					GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedE)) = NodeAddress;
				}

				PostQuestionOrderSize = GetEleOrderSize(GetEleOrder(TractableNode, PostQuestionOrder));

				for (midI = 0; midI < PostQuestionOrderSize; midI+=2) {

					PostAddress = GetUIntElement(GetEleOrder(GetEleOrder(TractableNode, PostQuestionOrder), midI));

					for (midJ = 0; midJ < PostNumber; midJ++) {
						if (PostAddress == PostAddressArray[midJ]) {
							break;
						}
					}

					if (midJ == PostNumber) {
						PostAddressArray[PostNumber] = PostAddress;
						PostNumber++;
					}
				}

				GetUIntElement(UIntElement) = QN_Processed;
				SetQuestionNodeStateFunction(UIntElement, TractableNode);
			}

			ZeroElementFunction(EmptyElement, TractableNode);

			NodeAddress = CycleNextAddress;
		}

		bool PendingState;
		Element* UntractableEle;
		unsigned int UntractableAddress;
		unsigned int TractableAddress;

		for (midI = 0; midI < PostNumber; midI++) {

			UntractableAddress = PostAddressArray[midI];

			UntractableEle = &GetEleOrder(GetEleOrder(GetEleOrder(Range, QFM_Order), UntractableAddress / PageSize), UntractableAddress % PageSize);

			// 仅处理处于 Untractable/TraUntractable 链的后继：Tractable/
			// Pending/Processed 节点已在正确链上，强行摘链会破坏链结构
			// （内建编排节点的 Post 链即属此类）。
			{
				unsigned int SuccState = 0;
				if (!NullElementSetTest(*UntractableEle, NullElementSet)) {
					SuccState =
						GetUIntElement(GetEleOrder(*UntractableEle, MapActiveState)) & 0x7;
				}
				if (SuccState != QN_Untractable && SuccState != QN_TraUntractable) {
					continue;
				}
			}

			PendingState = true;

			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(*UntractableEle, AntecedentQuestionOrder)); midJ+=2) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(*UntractableEle, AntecedentQuestionOrder), midJ), NullElementSet)) {
					continue;
				}

				TractableAddress = GetUIntElement(GetEleOrder(GetEleOrder(*UntractableEle, AntecedentQuestionOrder), midJ));
				if (QN_Processed != (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Range, QFM_Order), TractableAddress / PageSize), TractableAddress % PageSize), MapActiveState)) & 0x7)) {
					PendingState = false;
					break;
				}
			}

			if (PendingState) {
				NodeNextAddress = GetUIntElement(GetEleOrder(*UntractableEle, NextAddress));
				NodeLastAddress = GetUIntElement(GetEleOrder(*UntractableEle, LastAddress));
				if (NodeLastAddress != UINT_MAX) {
					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, QFM_Order), NodeLastAddress / PageSize), NodeLastAddress % PageSize), NextAddress))
						= NodeNextAddress;
				}
				else {
					GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableF)) = NodeLastAddress;
				}
				if (NodeNextAddress != UINT_MAX) {
					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, QFM_Order), NodeNextAddress / PageSize), NodeNextAddress % PageSize), LastAddress))
						= NodeLastAddress;
				}
				else {
					GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableE)) = NodeNextAddress;
				}

				switch (GetUIntElement(GetEleOrder(*UntractableEle, MapActiveState)) & 0x7) {
				case QN_TraUntractable:
				{
					NodeLastAddress = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE));
					if (NodeLastAddress != UINT_MAX) {
						GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
							Range, QFM_Order), NodeLastAddress / PageSize), NodeLastAddress % PageSize), NextAddress))
							= UntractableAddress;
						GetUIntElement(GetEleOrder(*UntractableEle, LastAddress)) = NodeLastAddress;
						GetUIntElement(GetEleOrder(*UntractableEle, NextAddress)) = UINT_MAX;
						GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE)) = UntractableAddress;

					}
					else {
						GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableF))
							= GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE))
							= UntractableAddress;
						GetUIntElement(GetEleOrder(*UntractableEle, NextAddress))
							= GetUIntElement(GetEleOrder(*UntractableEle, LastAddress))
							= UINT_MAX;
					}

					GetUIntElement(UIntElement) = QN_Tractable;
					SetQuestionNodeStateFunction(UIntElement, *UntractableEle);
				}
					break;
				case QN_Untractable:
				{
					NodeLastAddress = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingE));
					if (NodeLastAddress != UINT_MAX) {
						GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
							Range, QFM_Order), NodeLastAddress / PageSize), NodeLastAddress % PageSize), NextAddress))
							= UntractableAddress;
						GetUIntElement(GetEleOrder(*UntractableEle, LastAddress)) = NodeLastAddress;
						GetUIntElement(GetEleOrder(*UntractableEle, NextAddress)) = UINT_MAX;
						GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingE)) = UntractableAddress;

					}
					else {
						GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingF))
							= GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingE))
							= UntractableAddress;
						GetUIntElement(GetEleOrder(*UntractableEle, NextAddress))
							= GetUIntElement(GetEleOrder(*UntractableEle, LastAddress))
							= UINT_MAX;
					}

					GetUIntElement(UIntElement) = QN_Pending;
					SetQuestionNodeStateFunction(UIntElement, *UntractableEle);
				}
					break;
				}
			}
		}

		return true;
	}

	Map BackPushQuestionFlowMap(&NullElementSet, &QuestionFlowMap, BackPushQuestionFlowMapFunction);

	bool LazyExpandQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_LazyNumber))++;

		return true;
	}

	Map LazyExpandQuestionFlowMap(&NullElementSet, &QuestionFlowMap, LazyExpandQuestionFlowMapFunction);

	bool ReplaceQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_StateCode;

		unsigned int midI, midJ;
		unsigned int NodeFirstAddress, NodeEndAddress;
		unsigned int NodeLastAddress, NodeNextAddress;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ExpandAddress;
		NewUIntElementFunction(EmptyElement, ExpandAddress);

		Element* OrderOrder;

		Element QFMNode;
		Element ZeroElement;

		OrderOrder = &GetEleOrder(Domain, Package_RemoveNode);
		for (midI = 0; midI < GetEleOrderSize(*OrderOrder); midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(*OrderOrder, midI);
			GetEleOrder(ParaPair, 1) |= Range;
			ReadQuestionFlowMapFunction(ParaPair, QFMNode);

			unsigned int UIntTest = GetUIntElement(GetEleOrder(QFMNode, MapActiveState));
			switch (GetUIntElement(GetEleOrder(QFMNode, MapActiveState)) & 0x7) {
			case QN_Untractable:
			case QN_TraUntractable:
				NodeFirstAddress = QFM_UntractableF;
				NodeEndAddress = QFM_UntractableE;
				break;
			case QN_Pending:
				NodeFirstAddress = QFM_PendingF;
				NodeEndAddress = QFM_PendingE;
				break;
			case QN_Processed:
				NodeFirstAddress = QFM_ProcessedF;
				NodeEndAddress = QFM_ProcessedE;
				break;
			default:
				NodeFirstAddress = QFM_TractableF;
				NodeEndAddress = QFM_TractableE;
				break;
			}

			NodeLastAddress = GetUIntElement(GetEleOrder(QFMNode, LastAddress));
			NodeNextAddress = GetUIntElement(GetEleOrder(QFMNode, NextAddress));
			if (NodeLastAddress != UINT_MAX) {
				GetUIntElement(UIntElement) = NodeLastAddress;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= Range;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				GetUIntElement(GetEleOrder(ZeroElement, NextAddress)) = NodeNextAddress;
				ZeroElementFunction(EmptyElement, ZeroElement);
			}
			else {
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), NodeFirstAddress)) = NodeNextAddress;
			}
			if (NodeNextAddress != UINT_MAX) {
				GetUIntElement(UIntElement) = NodeNextAddress;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= Range;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				GetUIntElement(GetEleOrder(ZeroElement, LastAddress)) = NodeLastAddress;
				ZeroElementFunction(EmptyElement, ZeroElement);
			}
			else {
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), NodeEndAddress)) = NodeLastAddress;
			}

			RemoveQuestionFlowMapNodeFunction(GetEleOrder(*OrderOrder, midI), Range);
			ZeroElementFunction(EmptyElement, QFMNode);

			ReleaseElementFunction(EmptyElement, GetEleOrder(*OrderOrder, midI));
		}
		ReleaseElementFunction(EmptyElement, *OrderOrder);

		OrderOrder = &GetEleOrder(Domain, Package_AddNode);
		for (midI = 0; midI < GetEleOrderSize(*OrderOrder); midI++) {
			QFMNode &= GetEleOrder(*OrderOrder, midI);

			switch (GetUIntElement(GetEleOrder(QFMNode, MapActiveState)) & 0x7) {
			case QN_Tractable:
				NodeFirstAddress = QFM_TractableF;
				NodeEndAddress = QFM_TractableE;
				break;
			case QN_Pending:
				NodeFirstAddress = QFM_PendingF;
				NodeEndAddress = QFM_PendingE;
				break;
			case QN_Untractable:
			case QN_TraUntractable:
				NodeFirstAddress = QFM_UntractableF;
				NodeEndAddress = QFM_UntractableE;
				break;
			default:
				NodeFirstAddress = NodeEndAddress = UINT_MAX;
				break;
			}

			if (NodeFirstAddress == UINT_MAX && NodeEndAddress == UINT_MAX) {
				continue;
			}

			ExpandQuestionFlowMapFunction(Range, ExpandAddress);

			NodeLastAddress = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), NodeEndAddress));
			if (NodeLastAddress == UINT_MAX) {
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), NodeFirstAddress))
					= GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), NodeEndAddress))
					= GetUIntElement(ExpandAddress);
				GetUIntElement(GetEleOrder(QFMNode, LastAddress))
					= GetUIntElement(GetEleOrder(QFMNode, NextAddress))
					= UINT_MAX;
			}
			else {
				GetUIntElement(UIntElement) = NodeLastAddress;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= Range;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				GetUIntElement(GetEleOrder(ZeroElement, NextAddress)) = GetUIntElement(ExpandAddress);
				ZeroElementFunction(EmptyElement, ZeroElement);

				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), NodeEndAddress)) = GetUIntElement(ExpandAddress);
				GetUIntElement(GetEleOrder(QFMNode, LastAddress)) = NodeLastAddress;
				GetUIntElement(GetEleOrder(QFMNode, NextAddress)) = UINT_MAX;
			}

			GetEleOrder(ParaPair, 0) |= ExpandAddress;
			GetEleOrder(ParaPair, 1) &= QFMNode;
			PutQuestionFlowMapFunction(ParaPair, Range);
		}
		ReleaseElementFunction(EmptyElement, *OrderOrder);

		OrderOrder = &GetEleOrder(Domain, Package_ResetANP);
		for (midI = 0; midI < GetEleOrderSize(*OrderOrder); midI += 2) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(*OrderOrder, midI);
			GetEleOrder(ParaPair, 1) |= Range;
			ReadQuestionFlowMapFunction(ParaPair, QFMNode);

			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(QFMNode, PostQuestionOrder)); midJ++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(QFMNode, PostQuestionOrder), midJ));
			}
			ReleaseElementFunction(EmptyElement, GetEleOrder(QFMNode, PostQuestionOrder));
			GetEleOrder(QFMNode, PostQuestionOrder) &= GetEleOrder(*OrderOrder, midI | 0x1);

			ZeroElementFunction(EmptyElement, QFMNode);
			ReleaseElementFunction(EmptyElement, GetEleOrder(*OrderOrder, midI));
		}
		ReleaseElementFunction(EmptyElement, *OrderOrder);

		OrderOrder = &GetEleOrder(Domain, Package_ResetPNA);
		for (midI = 0; midI < GetEleOrderSize(*OrderOrder); midI += 2) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(*OrderOrder, midI);
			GetEleOrder(ParaPair, 1) |= Range;
			ReadQuestionFlowMapFunction(ParaPair, QFMNode);

			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(QFMNode, AntecedentQuestionOrder)); midJ++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(QFMNode, AntecedentQuestionOrder), midJ));
			}
			ReleaseElementFunction(EmptyElement, GetEleOrder(QFMNode, AntecedentQuestionOrder));
			GetEleOrder(QFMNode, AntecedentQuestionOrder) &= GetEleOrder(*OrderOrder, midI | 0x1);

			ZeroElementFunction(EmptyElement, QFMNode);
			ReleaseElementFunction(EmptyElement, GetEleOrder(*OrderOrder, midI));
		}
		ReleaseElementFunction(EmptyElement, *OrderOrder);

		return true;
	}

	Map ReplaceQuestionFlowMap(&QuestionFlowMapReplacePackage, &QuestionFlowMap, ReplaceQuestionFlowMapFunction);

	bool ReleaseQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (NullElementSetTest(Range, NullElementSet)) {
			return true;
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedF));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableF));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingF));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableF));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedE));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingE));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableE));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, QFM_FEAddress));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_PageSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_ExpandSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_RetainSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_End));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_LazyNumber));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, QFM_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseQuestionFlowMap(&NullElementSet, &QuestionFlowMap, ReleaseQuestionFlowMapFunction);

	bool QuoteQuestionFlowMapTest(Element& Ele, Set& S)
	{
		return QuestionFlowMapTest(Ele, S);
	}

	Set QuoteQuestionFlowMap(EmptyElement, QuoteQuestionFlowMapTest);

	bool NewQuoteQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		return NewQuestionFlowMapFunction(EmptyElement, Range);
	}

	Map NewQuoteQuestionFlowMap(&NullElementSet, &NullElementSet, NewQuoteQuestionFlowMapFunction);

	bool ReleaseQuoteQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace QuestionFlowMap_Struct;

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedF));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableF));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingF));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableF));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_ProcessedE));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_TractableE));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_PendingE));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_FEAddress), QFM_UntractableE));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, QFM_FEAddress));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_PageSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_ExpandSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_RetainSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_End));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QFM_Parameter), QFM_LazyNumber));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, QFM_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseQuoteQuestionFlowMap(&NullElementSet, &QuoteQuestionFlowMap, ReleaseQuoteQuestionFlowMapFunction);

	/*
	bool QuestionNodeOrderTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele, QNO_Order), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, QNO_Parameter), ElementOrderSet)) {
					if (UIntSetTest(GetEleOrder(GetEleOrder(Ele, QNO_Parameter), QNO_PageSize), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele, QNO_Parameter), QNO_First), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele, QNO_Parameter), QNO_End), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele, QNO_Parameter), QNO_ExpandSize), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele, QNO_Parameter), QNO_RetainSize), UIntSet) &&
						UIntSetTest(GetEleOrder(GetEleOrder(Ele, QNO_Parameter), QNO_OrderSize), UIntSet)) {
						unsigned int midI, midJ;
						unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Ele, QNO_Parameter), QNO_PageSize));
						unsigned int OrderSize = GetEleOrderSize(GetEleOrder(Ele, QNO_Order));
						for (midI = 0; midI < OrderSize; midI++) {
							for (midJ = 0; midJ < PageSize; midJ++) {
								if (!(NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Ele, QNO_Order), midI), midJ), NullElementSet) ||
									QuestionNodeSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Ele, QNO_Order), midI), midJ), QuestionNodeSet))) {
									return false;
								}
							}
						}
						return true;
					}
				}
			}
		}

		return false;
	}

	Set QuestionNodeOrder(EmptyElement, QuestionNodeOrderTest);

	bool NewQuestionNodeOrderFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = 2;

		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 6;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, QNO_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_PageSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_First));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_End));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_ExpandSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_RetainSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_OrderSize));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_PageSize)) = 32;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_First)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_End)) = UINT_MAX;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_ExpandSize)) = 3;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_RetainSize)) = 4;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_OrderSize)) = 0;

		return true;
	}

	Map NewQuestionNodeOrder(&NullElementSet, &NullElementSet, NewQuestionNodeOrderFunction);

	bool ExpandQuestionNodeOrderFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_PageSize));
		unsigned int QNOSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_OrderSize));
		unsigned int OrderSize = GetEleOrderSize(GetEleOrder(Range, QNO_Order));

		if (QNOSize / PageSize == OrderSize) {
			unsigned int midI;
			unsigned int ExpandSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_ExpandSize));
			Element UIntElement;
			Element EleOrder;
			NewUIntElementFunction(EmptyElement, UIntElement);
			GetUIntElement(UIntElement) = OrderSize + ExpandSize;
			UIntNewElementOrderFunction(UIntElement, EleOrder);
			for (midI = 0; midI < OrderSize; midI++) {
				GetEleOrder(EleOrder, midI) &= GetEleOrder(GetEleOrder(Range, QNO_Order), midI);
			}
			GetUIntElement(UIntElement) = PageSize;
			for (midI; midI < OrderSize + ExpandSize; midI++) {
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(EleOrder, midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, QNO_Order));
			GetEleOrder(Range, QNO_Order) &= EleOrder;
		}

		GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_OrderSize))++;

		return true;
	}

	Map ExpandQuestionNodeOrder(&NullElementSet, &QuestionNodeOrder, ExpandQuestionNodeOrderFunction);

	bool ReadQuestionNodeOrderFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int OrderSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Parameter), QNO_OrderSize));
		if (Address >= OrderSize) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Parameter), QNO_PageSize));

		if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Order), Address / PageSize), Address % PageSize), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Order), Address / PageSize), Address % PageSize);

		return true;
	}

	Map ReadQuestionNodeOrder(&OrderedPairSet, &NullElementSet, ReadQuestionNodeOrderFunction);

	bool GetQuestionNodeOrderFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Parameter), QNO_End));
		unsigned int Start = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Parameter), QNO_First));

		if (Address >= End || Address < Start) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Parameter), QNO_PageSize));

		Range &= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Order), Address / PageSize), Address % PageSize);

		unsigned int midI;

		if (Address == Start) {
			for (midI = Start + 1; midI < End; midI++) {
				if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Order), midI / PageSize), midI % PageSize), NullElementSet)) {
					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Parameter), QNO_First)) = midI;
					break;
				}
			}
			if (midI >= End) {
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Parameter), QNO_First)) = UINT_MAX;
			}
		}

		if (Address == End) {
			for (midI = End - 1; midI != UINT_MAX; midI--) {
				if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Order), midI / PageSize), midI % PageSize), NullElementSet)) {
					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Parameter), QNO_End)) = midI;
					break;
				}
			}
			if (midI == UINT_MAX) {
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), QNO_Parameter), QNO_End)) = UINT_MAX;
			}
		}

		return true;
	}

	Map GetQuestionNodeOrder(&OrderedPairSet, &NullElementSet, GetQuestionNodeOrderFunction);

	bool PutQuestionNodeOrderFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int OrderSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_OrderSize));

		if (Address >= OrderSize) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_PageSize));

		if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, QNO_Order), Address / PageSize), Address % PageSize), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(GetEleOrder(GetEleOrder(Range, QNO_Order), Address / PageSize), Address % PageSize) &= Range;

		unsigned int Start = GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_First));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_End));

		if (Address < Start) {
			GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_First)) = Address;
		}
		if (End == UINT_MAX) {
			GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_End)) = Address;
		}
		else {
			if (Address > End) {
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_End)) = Address;
			}
		}

		return true;
	}

	Map PutQuestionNodeOrder(&OrderedPairSet, &QuestionNodeOrder, PutQuestionNodeOrderFunction);

	bool QuestionNodeOrderEmptyTestFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		if (GetUIntElement(GetEleOrder(GetEleOrder(Domain, QNO_Parameter), QNO_First)) == UINT_MAX) {
			GetBoolElement(Range) = true;
		}
		else {
			GetBoolElement(Range) = false;
		}

		return true;
	}

	Map QuestionNodeOrderEmptyTest(&QuestionNodeOrder, &BoolSet, QuestionNodeOrderEmptyTestFunction);

	bool ReleaseQuestionNodeOrderFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_PageSize));
		unsigned int OrderSize = GetEleOrderSize(GetEleOrder(Range, QNO_Order));
		unsigned int midI, midJ;
		for (midI = 0; midI < OrderSize; midI++) {
			for (midJ = 0; midJ < PageSize; midJ++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, QNO_Order), midI), midJ));
			}
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Order), midI));
		}
		
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, QNO_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_PageSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_First));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_End));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_ExpandSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, QNO_Parameter), QNO_RetainSize));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, QNO_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseQuestionNodeOrder(&NullElementSet, &QuestionNodeOrder, ReleaseQuestionNodeOrderFunction);

	bool QuestionMapSetTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 4) {
				if (QuestionNodeOrderTest(GetEleOrder(Ele, QM_Order_Processed), QuestionNodeOrder) &&
					QuestionNodeOrderTest(GetEleOrder(Ele, QM_Order_Tractable), QuestionNodeOrder) &&
					QuestionNodeOrderTest(GetEleOrder(Ele, QM_Order_Pending), QuestionNodeOrder) &&
					QuestionNodeOrderTest(GetEleOrder(Ele, QM_Order_Untractable), QuestionNodeOrder)) {
					return true;
				}
			}
		}
		return false;
	}

	Set QuestionMapSet(EmptyElement, QuestionMapSetTest);

	bool ResloveQuestionMapAddressFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		unsigned int UInt = GetUIntElement(Domain);

		GetUIntElement(GetEleOrder(Range, 1)) = UInt & 0x3ffffff;

		GetUIntElement(GetEleOrder(Range, 0)) = UInt >> (7 * 8 + 6);

		return true;
	}


	Map ResloveQuestionMapAddress(&UIntSet, &OrderedPairSet, ResloveQuestionMapAddressFunction);

	bool CompoundQuestionMapAddressFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		GetUIntElement(Range) = GetUIntElement(GetEleOrder(Domain, 0)) << (7 * 8 + 6) | GetUIntElement(GetEleOrder(Domain, 1));

		return true;
	}

	Map CompoudQuestionMapAddress(&OrderedPairSet, &UIntSet, CompoundQuestionMapAddressFunction);

	bool NewQuestionMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = 4;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewQuestionNodeOrderFunction(EmptyElement, GetEleOrder(Range, QM_Order_Processed));
		NewQuestionNodeOrderFunction(EmptyElement, GetEleOrder(Range, QM_Order_Tractable));
		NewQuestionNodeOrderFunction(EmptyElement, GetEleOrder(Range, QM_Order_Pending));
		NewQuestionNodeOrderFunction(EmptyElement, GetEleOrder(Range, QM_Order_Untractable));

		return true;
	}

	Map NewQuestionMap(&NullElementSet, &NullElementSet, NewQuestionMapFunction);

	bool ReleaseQuestionMapFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		ReleaseQuestionNodeOrderFunction(EmptyElement, GetEleOrder(Range, QM_Order_Processed));
		ReleaseQuestionNodeOrderFunction(EmptyElement, GetEleOrder(Range, QM_Order_Tractable));
		ReleaseQuestionNodeOrderFunction(EmptyElement, GetEleOrder(Range, QM_Order_Pending));
		ReleaseQuestionNodeOrderFunction(EmptyElement, GetEleOrder(Range, QM_Order_Untractable));

		ReleaseElementFunction(EmptyElement, Range);

		return false;
	}

	Map ReleaseQuestionMap(&NullElementSet, &QuestionMapSet, ReleaseQuestionMapFunction);
	*/
}