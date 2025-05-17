#include"Solution_Manager.h"
#include"Language/h.cpp/Stream_Base.h"
#include"ESM_Manage/h.cpp/SubEES_8Bit.h"

namespace Q_A {

	using namespace SolutionManager_Struct;

	bool SolutionManagerTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 7) {
				if (QuestionFlowMapTest(GetEleOrder(Ele, SM_MergeMap), QuestionFlowMap) &&
					QuestionFlowMapTest(GetEleOrder(Ele, SM_ReplaceMap), QuestionFlowMap) &&
					SuperIndexSetTest(GetEleOrder(Ele, SM_MergeSuperIndex), SuperIndexSet) &&
					SuperIndexSetTest(GetEleOrder(Ele, SM_ReplaceSuperIndex), SuperIndexSet) &&
					ElementEnvironmentSetTest(GetEleOrder(Ele, SM_EES), ElementEnvironmentSearcher) &&
					SuperIndexSetTest(GetEleOrder(Ele, SM_SubEES), SuperIndexSet)){
					return true;
				}
			}
		}
		return false;
	}

	Set SolutionManager(EmptyElement, SolutionManagerTest);

	bool NewSolutionManagerFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 7;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, SM_Parameter));

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SM_Parameter), SM_MergeMapParameter));

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SM_Parameter), SM_ReplaceMapParameter));

		return true;
	}

	Map NewSolutionManager(&NullElementSet, &NullElementSet, NewSolutionManagerFunction);

	bool SetSolutionManagerMergeSuperIndexFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, SM_MergeSuperIndex), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SM_MergeSuperIndex));
		}

		CopyElementFunction(Domain, GetEleOrder(Range, SM_MergeSuperIndex));

		return true;
	}

	Map SetSolutionManagerMergeSuperIndex(&SuperIndexSet, &SolutionManager, SetSolutionManagerMergeSuperIndexFunction);

	bool SetSolutionManagerReplaceSuperIndexFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, SM_ReplaceSuperIndex), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		CopyElementFunction(Domain, GetEleOrder(Range, SM_ReplaceSuperIndex));

		return true;
	}

	Map SetSolutionManagerReplaceSuperIndex(&SuperIndexSet, &SolutionManager, SetSolutionManagerReplaceSuperIndexFunction);

	bool SetSolutionManagerEESFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, SM_EES), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, SM_EES) |= Domain;

		return true;
	}

	Map SetSolutionManagerEES(&ElementEnvironmentSearcher, &SolutionManager, SetSolutionManagerEESFunction);

	bool SetSolutionManagerSubEESFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, SM_EES), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		CopyElementFunction(Domain, GetEleOrder(Range, SM_SubEES));

		return true;
	}

	Map SetSolutionManagerSubEES(&SuperIndexSet, &SolutionManager, SetSolutionManagerSubEESFunction);

	bool ReleaseSolutionManagerFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SM_MergeSuperIndex));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SM_ReplaceSuperIndex));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SM_SubEES));

		unsigned int midI;

		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(Range, SM_Parameter), SM_MergeMapParameter), SM_MapFirstNodeOrder)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, SM_Parameter), SM_MergeMapParameter), SM_MapFirstNodeOrder), midI));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SM_Parameter), SM_MergeMapParameter), SM_MapFirstNodeOrder));
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(Range, SM_Parameter), SM_MergeMapParameter), SM_MapEndNodeOrder)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, SM_Parameter), SM_MergeMapParameter), SM_MapEndNodeOrder), midI));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SM_Parameter), SM_MergeMapParameter), SM_MapEndNodeOrder));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SM_Parameter), SM_MergeMapParameter));

		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(Range, SM_Parameter), SM_ReplaceMapParameter), SM_MapFirstNodeOrder)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, SM_Parameter), SM_ReplaceMapParameter), SM_MapFirstNodeOrder), midI));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SM_Parameter), SM_ReplaceMapParameter), SM_MapFirstNodeOrder));
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(Range, SM_Parameter), SM_ReplaceMapParameter), SM_MapEndNodeOrder)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, SM_Parameter), SM_ReplaceMapParameter), SM_MapEndNodeOrder), midI));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SM_Parameter), SM_ReplaceMapParameter), SM_MapEndNodeOrder));
		
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, SM_Parameter), SM_ReplaceMapParameter));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SM_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionManager(&NullElementSet, &SolutionManager, ReleaseSolutionManagerFunction);

	bool SolutionToQuestionFlowMapStructFunction(Element& Domain, Element& Range)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionNode_StateCode;
		using namespace QuestionFlowMap_Struct;
		using namespace Solution_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		NewQuestionFlowMapFunction(EmptyElement, Range);

		unsigned int AddNodeNumber = GetEleOrderSize(GetEleOrder(Domain, Solution_AddNode));
		unsigned int StateOrderFirst, StateOrderEnd;
		unsigned int NodeLastAddress, NodeNextAddress;

		unsigned int midI;

		Element NodeElement;
		Element ZeroElement;

		Element ExpandAddress;
		NewUIntElementFunction(EmptyElement, ExpandAddress);

		for (midI = 0; midI < AddNodeNumber; midI++) {
			CopyQuestionNodeFunction(GetEleOrder(GetEleOrder(Domain, Solution_AddNode), midI), NodeElement);

			switch (GetUIntElement(GetEleOrder(NodeElement, MapActiveState))) {
			case QN_Tractable:
				StateOrderFirst = QFM_TractableF;
				StateOrderEnd = QFM_TractableE;
				break;
			case QN_Pending:
				StateOrderFirst = QFM_PendingF;
				StateOrderEnd = QFM_PendingE;
				break;
			case QN_Untractable:
			case QN_TraUntractable:
				StateOrderFirst = QFM_UntractableF;
				StateOrderEnd = QFM_UntractableE;
				break;
			default:
				Element ExcElement;
				throw ExcElement;
			}

			ExpandQuestionFlowMapFunction(Range, ExpandAddress);

			NodeLastAddress = GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), StateOrderEnd));
			if (NodeLastAddress != UINT_MAX) {
				GetUIntElement(UIntElement) = NodeLastAddress;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= Range;
				ReadQuestionFlowMapFunction(ParaPair, ZeroElement);
				GetUIntElement(GetEleOrder(ZeroElement, NextAddress))
					= GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), StateOrderEnd))
					= GetUIntElement(ExpandAddress);
				ZeroElementFunction(EmptyElement, ZeroElement);
				GetUIntElement(GetEleOrder(NodeElement, LastAddress)) = NodeLastAddress;
			}
			else {
				GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), StateOrderFirst))
					= GetUIntElement(GetEleOrder(GetEleOrder(Range, QFM_FEAddress), StateOrderEnd))
					= GetUIntElement(ExpandAddress);
			}

			GetEleOrder(ParaPair, 0) |= ExpandAddress;
			GetEleOrder(ParaPair, 1) &= NodeElement;
			PutQuestionFlowMapFunction(ParaPair, Range);
		}

		return true;
	}

	Map SolutionToQuestionFlowMapStruct(&SolutionSet, &NullElementSet, SolutionToQuestionFlowMapStructFunction);

	bool QuestionFlowMapStructToSolutionFunction(Element& Domain, Element& Range)
	{
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionNode_StateCode;
		using namespace QuestionFlowMap_Struct;
		using namespace Solution_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element NodeElement;

		unsigned int OrderLength;

		OrderLength = GetUIntElement(GetEleOrder(GetEleOrder(Domain, QFM_Parameter), QFM_End));

		NewSolutionFunction(EmptyElement, Range);

		GetUIntElement(UIntElement) = OrderLength;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, Solution_AddNode));

		unsigned int midI;
		for (midI = 0; midI < OrderLength; midI++) {
			GetUIntElement(UIntElement) = midI;
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= Domain;
			ReadQuestionFlowMapFunction(ParaPair, NodeElement);
 
			CopyQuestionNodeFunction(NodeElement, GetEleOrder(GetEleOrder(Range, Solution_AddNode), midI));

			ZeroElementFunction(EmptyElement, NodeElement);
		}

		return true;
	}

	Map QuestionFlowMapStructToSolution(&QuestionFlowMap, &NullElementSet, QuestionFlowMapStructToSolutionFunction);

	bool ImportStructSolutionFunction(Element& Domain, Element& Range)
	{
		Element StartAscendObject;
		Element AscendOrder;
		Element MapInformationSuperIndex;
		Element MapInformationObject;
		Element InLinkSuperIndex;
		Element InLinkObject;
		Element StateSuperIndex;
		Element StateObject;
		Element MapInformationOrder;
		Element InLinkOrder;
		Element StateOrder;

		Element ZeroElement;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		ReadElementEnvironmentSearcherFunction(Domain, StartAscendObject);

		Element GAIOSuperIndex;
		GetUIntElement(UIntElement) = Intentionality_SuperIndex::ISIOffset + Intentionality_SuperIndex::GAIO;
		UIntToSuperIndexFunction(UIntElement, GAIOSuperIndex);

		Element CannedDataSuperIndex;
		GetUIntElement(UIntElement) = Intentionality_SuperIndex::ISIOffset + Intentionality_SuperIndex::CannedData;
		UIntToSuperIndexFunction(UIntElement, CannedDataSuperIndex);

		GetEleOrder(ParaOrder, 0) |= GAIOSuperIndex;
		GetEleOrder(ParaOrder, 1) |= StartAscendObject;

		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= StartAscendObject;
		ReadIntentionalityObjectFunction(ParaOrder, AscendOrder);

		Element UIntOffset;
		NewUIntElementFunction(EmptyElement, UIntOffset);

		GetUIntElement(UIntOffset) = 0;

		GetEleOrder(ParaOrder, 0) |= AscendOrder;
		GetEleOrder(ParaOrder, 1) |= UIntOffset;
		StreamReadElementFunction(ParaOrder, MapInformationSuperIndex);

		GetUIntElement(UIntOffset) += MapInformationSuperIndex.Size + sizeof(unsigned int);

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaOrder, 1) |= MapInformationSuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, 1);
		ReadElementEnvironmentSearcherFunction(ParaOrder, MapInformationObject);

		GetEleOrder(ParaOrder, 0) |= AscendOrder;
		GetEleOrder(ParaOrder, 1) |= UIntOffset;
		StreamReadElementFunction(ParaOrder, InLinkSuperIndex);

		GetUIntElement(UIntOffset) += InLinkSuperIndex.Size + sizeof(unsigned int);

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaOrder, 1) |= InLinkSuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, 1);
		ReadElementEnvironmentSearcherFunction(ParaOrder, InLinkObject);

		GetEleOrder(ParaOrder, 0) |= AscendOrder;
		GetEleOrder(ParaOrder, 1) |= UIntOffset;
		StreamReadElementFunction(ParaOrder, StateSuperIndex);

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaOrder, 1) |= StateSuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, 1);
		ReadElementEnvironmentSearcherFunction(ParaOrder, StateObject);

		Element SolutionFactoryElement;
		NewSolutionFactoryFunction(EmptyElement, SolutionFactoryElement);

		NewSolutionFactorySolutionFunction(EmptyElement, SolutionFactoryElement);

		GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
		GetEleOrder(ParaOrder, 1) |= MapInformationObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= MapInformationObject;
		ReadIntentionalityObjectFunction(ParaOrder, ZeroElement);

		StreamToElementOrderFunction(ZeroElement, MapInformationOrder);
		ZeroElementFunction(EmptyElement, ZeroElement);

		ConstructSolutionFactoryMapInformationFunction(MapInformationOrder, SolutionFactoryElement);

		GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
		GetEleOrder(ParaOrder, 1) |= StateObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= StateObject;
		ReadIntentionalityObjectFunction(ParaOrder, StateOrder);

		ConstructSolutionFactoryNodeStateFunction(StateOrder, SolutionFactoryElement);

		GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
		GetEleOrder(ParaOrder, 1) |= InLinkObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= InLinkObject;
		ReadIntentionalityObjectFunction(ParaOrder, InLinkOrder);

		ConstructSolutionFactoryInsideLinkFunction(InLinkOrder, SolutionFactoryElement);

		GetSolutionFactorySolutionFunction(SolutionFactoryElement, Range);

		ReleaseSolutionFactoryFunction(EmptyElement, SolutionFactoryElement);

		ZeroElementFunction(EmptyElement, StartAscendObject);
		ZeroElementFunction(EmptyElement, AscendOrder);

		ZeroElementFunction(EmptyElement, MapInformationSuperIndex);
		ZeroElementFunction(EmptyElement, MapInformationObject);
		ZeroElementFunction(EmptyElement, InLinkSuperIndex);
		ZeroElementFunction(EmptyElement, InLinkObject);
		ZeroElementFunction(EmptyElement, StateSuperIndex);
		ZeroElementFunction(EmptyElement, StateObject);

		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(MapInformationOrder); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(MapInformationOrder, midI));
		}
		ReleaseElementFunction(EmptyElement, MapInformationOrder);

		ZeroElementFunction(EmptyElement, InLinkOrder);
		ZeroElementFunction(EmptyElement, StateOrder);

		return true;
	}

	Map ImportStructSolution(&ElementOrderSet, &NullElementSet, ImportStructSolutionFunction);

	bool ExportStructSolutionFunction(Element& Domain, Element& Range)
	{
		using namespace Solution_Struct;

		Element StartAscendObject;
		Element AscendOrder;
		Element MapInformationSuperIndex;
		Element MapInformationObject;
		Element InLinkSuperIndex;
		Element InLinkObject;
		Element StateSuperIndex;
		Element StateObject;
		Element MapInformationOrder;
		Element InLinkOrder;
		Element StateOrder;

		unsigned int midI;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 1);
		GetEleOrder(ParaOrder, 1) |= Range;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, 2);
		ReadElementEnvironmentSearcherFunction(ParaOrder, StartAscendObject);

		Element GAIOSuperIndex;
		GetUIntElement(UIntElement) = Intentionality_SuperIndex::ISIOffset + Intentionality_SuperIndex::GAIO;
		UIntToSuperIndexFunction(UIntElement, GAIOSuperIndex);

		GetEleOrder(ParaOrder, 0) |= GAIOSuperIndex;
		GetEleOrder(ParaOrder, 1) |= StartAscendObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= StartAscendObject;
		ReadIntentionalityObjectFunction(ParaOrder, AscendOrder);

		Element ConnedDataSuperIndex;
		GetUIntElement(UIntElement) = Intentionality_SuperIndex::ISIOffset + Intentionality_SuperIndex::CannedData;
		UIntToSuperIndexFunction(UIntElement, ConnedDataSuperIndex);

		Element UIntOffset;
		NewUIntElementFunction(EmptyElement, UIntOffset);

		GetUIntElement(UIntOffset) = 0;

		GetEleOrder(ParaOrder, 0) |= AscendOrder;
		GetEleOrder(ParaOrder, 1) |= UIntOffset;
		StreamReadElementFunction(ParaOrder, MapInformationSuperIndex);

		GetUIntElement(UIntOffset) += sizeof(unsigned int) + MapInformationSuperIndex.Size;

		GetEleOrder(ParaOrder, 0) |= AscendOrder;
		GetEleOrder(ParaOrder, 1) |= UIntOffset;
		StreamReadElementFunction(ParaOrder, StateSuperIndex);

		GetUIntElement(UIntOffset) += sizeof(unsigned int) + StateSuperIndex.Size;

		GetEleOrder(ParaOrder, 0) |= AscendOrder;
		GetEleOrder(ParaOrder, 1) |= UIntOffset;
		StreamReadElementFunction(ParaOrder, InLinkSuperIndex);

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 1);
		GetEleOrder(ParaOrder, 1) |= MapInformationSuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, 2);
		ReadElementEnvironmentSearcherFunction(ParaOrder, MapInformationObject);

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 1);
		GetEleOrder(ParaOrder, 1) |= StateSuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, 2);
		ReadElementEnvironmentSearcherFunction(ParaOrder, StateObject);

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 1);
		GetEleOrder(ParaOrder, 1) |= InLinkSuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, 2);
		ReadElementEnvironmentSearcherFunction(ParaOrder, InLinkObject);

		GetEleOrder(ParaOrder, 0) |= ConnedDataSuperIndex;
		GetEleOrder(ParaOrder, 1) |= MapInformationObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= MapInformationObject;
		GetIntentionalityObjectFunction(ParaOrder, MapInformationOrder);

		ReleaseElementFunction(EmptyElement, MapInformationOrder);

		ExportSolutionFactoryMapInformationFunction(GetEleOrder(Domain, 0), MapInformationOrder);

		GetEleOrder(ParaOrder, 0) &= MapInformationOrder;
		GetEleOrder(ParaOrder, 1) |= UIntElement;
		PutIntentionalityObjectFunction(ParaOrder, MapInformationObject);

		GetEleOrder(ParaOrder, 0) |= ConnedDataSuperIndex;
		GetEleOrder(ParaOrder, 1) |= StateObject;
		GetIntentionalityObjectFunction(ParaOrder, StateOrder);

		ReleaseElementFunction(EmptyElement, StateOrder);

		ExportSolutionFactoryNodeStateFunction(GetEleOrder(Domain, 0), StateOrder);

		GetEleOrder(ParaOrder, 0) &= StateOrder;
		GetEleOrder(ParaOrder, 1) |= UIntElement;
		PutIntentionalityObjectFunction(ParaOrder, StateObject);

		GetEleOrder(ParaOrder, 0) |= ConnedDataSuperIndex;
		GetEleOrder(ParaOrder, 1) |= InLinkObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= InLinkObject;
		GetIntentionalityObjectFunction(ParaOrder, InLinkOrder);

		ReleaseElementFunction(EmptyElement, InLinkOrder);

		ExportSolutionFactoryInsideLinkFunction(GetEleOrder(Domain, 0), InLinkOrder);

		GetEleOrder(ParaOrder, 0) &= InLinkOrder;
		GetEleOrder(ParaOrder, 1) |= UIntElement;
		PutIntentionalityObjectFunction(ParaOrder, InLinkObject);

		ZeroElementFunction(EmptyElement, StartAscendObject);
		ZeroElementFunction(EmptyElement, AscendOrder);

		ZeroElementFunction(EmptyElement, MapInformationSuperIndex);
		ZeroElementFunction(EmptyElement, MapInformationObject);
		ZeroElementFunction(EmptyElement, InLinkSuperIndex);
		ZeroElementFunction(EmptyElement, InLinkObject);
		ZeroElementFunction(EmptyElement, StateSuperIndex);
		ZeroElementFunction(EmptyElement, StateObject);

		return true;
	}

	Map ExportStructSolution(&ElementOrderSet, &SuperIndexSet, ExportStructSolutionFunction);

	namespace CMD_Main {

		using namespace Environment;

		bool SolutionManageMainInitializeFunction(Element& Domain, Element& Range)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);

			GetUIntElement(UIntElement) = EnvironmentOrderLength;
			UIntNewElementOrderFunction(UIntElement, Range);

			Element EnvironmentElement;
			NewElementEnvironmentFunction(EmptyElement, EnvironmentElement);

			NewElementEnvironmentSearcherFunction(EmptyElement, GetEleOrder(Range, EES));

			Element _8BitSubEES;
			New8BitSearcherFunction(EmptyElement, _8BitSubEES);

			LoginMap8BitSearcherFunction(EmptyElement, GetEleOrder(ParaOrder, 2));

			GetUIntElement(UIntElement) = 0;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(ParaOrder, 0));

			GetEleOrder(ParaOrder, 1) |= _8BitSubEES;

			LoginSubEESEESFunction(ParaOrder, GetEleOrder(Range, EES));

			ReleaseElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));

			Element SuperIndexSubEES;
			NewSuperIndexSubEESFunction(EmptyElement, SuperIndexSubEES);

			LoginSuperIndexSubEESMapSetFunction(EmptyElement, GetEleOrder(ParaOrder, 2));
			
			GetUIntElement(UIntElement) = 1;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(ParaOrder, 0));

			GetEleOrder(ParaOrder, 1) |= SuperIndexSubEES;

			LoginSubEESEESFunction(ParaOrder, GetEleOrder(Range, EES));

			ReleaseElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));

			Element LexOrderSubEES;
			NewLexOrderEESFunction(EmptyElement, LexOrderSubEES);

			LoginLexOrderEESMapSetFunction(EmptyElement, GetEleOrder(ParaOrder, 2));

			GetUIntElement(UIntElement) = 2;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(ParaOrder, 0));

			GetEleOrder(ParaOrder, 1) |= LexOrderSubEES;

			LoginSubEESEESFunction(ParaOrder, GetEleOrder(Range, EES));

			ReleaseElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));

			Element _8BitSuperIndex;
			GetUIntElement(UIntElement) = 0;
			UIntToSuperIndexFunction(UIntElement, _8BitSuperIndex);

			Element _8BitElement;
			New8BitElementFunction(EmptyElement, _8BitElement);

			Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_ElementEnvironmentSearcher;
			GetEleOrder(ParaOrder, 0) |= _8BitSuperIndex;
			GetEleOrder(ParaOrder, 1) |= _8BitElement;
			LoginElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, EES));

			GetEleOrder(ParaOrder, 0) |= _8BitSuperIndex;
			GetEleOrder(ParaOrder, 1) |= _8BitElement;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, EES);
			PutElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, EES));
			
			Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_ElementEnvironment;
			GetEleOrder(ParaOrder, 0) |= _8BitSuperIndex;
			GetEleOrder(ParaOrder, 1) |= _8BitElement;
			LoginElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, EES));

			GetEleOrder(ParaOrder, 0) |= _8BitSuperIndex;
			GetEleOrder(ParaOrder, 1) |= _8BitElement;
			GetEleOrder(ParaOrder, 2) |= EnvironmentElement;
			PutElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, EES));

			GetUIntElement(UIntElement) = 1;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(Range, SubEES));

			Element IntentionalityAllocator;
			NewIntentionalitySuperIndexManagerFunction(EmptyElement, IntentionalityAllocator);



			ZeroElementFunction(EmptyElement, _8BitSubEES);
			ZeroElementFunction(EmptyElement, EnvironmentElement);

			return true;
		}

		Map SolutionManageMainInitialize(&NullElementSet, &NullElementSet, SolutionManageMainInitializeFunction);

		bool SolutionManageMainFunction(Element& Domain, Element& Range)
		{
			unsigned int InInt;
			char IntChar;

			unsigned int MenuIndex = 0;

			unsigned int SwitchIndex;

			Element SolutionManage;

			Element UIntElement;  
			NewUIntElementFunction(EmptyElement, UIntElement);

			Element ParaOrder;
			GetUIntElement(UIntElement) = 5;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);

			Element ManageEnvironment;
			SolutionManageMainInitializeFunction(EmptyElement, ManageEnvironment);

			while (1) {

				switch (MenuIndex) {
				case 0:

					PrintfSolutionManageMenu_1Function(EmptyElement, EmptyElement);

					scanf_s("%d", &SwitchIndex);

					switch (SwitchIndex) {

					case 1:
						ImportSolutionManageMainFunction(ManageEnvironment, SolutionManage);
						if (!NullElementSetTest(SolutionManage, NullElementSet)) {
							MenuIndex = 1;
						}
						break;
					case 2:
						NewSolutionManageMainFunction(ManageEnvironment, SolutionManage);
						if (!NullElementSetTest(SolutionManage, NullElementSet)) {
							MenuIndex = 1;
						}
						break;
					case 3:
						return true;
					default:
						break;
					}
					break;
				case 1:
					break;

				}

			}

			return true;
		}

		Map SolutionManageMain(&NullElementSet, &NullElementSet, SolutionManageMainFunction);

		bool PrintfSolutionManageMenu_1Function(Element& Domain, Element& Range)
		{
			system("cls");

			printf("You Must Either Import a Solution or Create One\n");

			printf("1. Import\n");

			printf("2. Create\n");

			printf("3. Return\n");

			return true;
		}

		Map PrintSolutionMangeMenu_1(&NullElementSet, &NullElementSet, PrintfSolutionManageMenu_1Function);

		bool ImportSolutionManageMainFunction(Element& Domain, Element& Range)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			Element ManageSuperIndex;

			PrintfImportSolutionManageMainFunction(EmptyElement, EmptyElement);

			scanf_s("%d", &GetUIntElement(UIntElement));

			UIntToSuperIndexFunction(UIntElement, ManageSuperIndex);

			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			GetEleOrder(ParaPair, 0) |= ManageSuperIndex;
			GetEleOrder(ParaPair, 1) |= Domain;

			ImportSolutionManageFunction(ParaPair, Range);

			return true;
		}

		Map ImportSolutionManageMain(&ElementOrderSet, &NullElementSet, ImportSolutionManageMainFunction);

		bool PrintfImportSolutionManageMainFunction(Element& Domain, Element& Range)
		{
			system("cls");

			printf("Type an unsigned integer, convert it to the corresponding hyperindex, and expand the search from the hyperindex according to the format until the load is complete.\n");

			return true;
		}

		Map PrintfImportSolutionManageMain(&NullElementSet, &NullElementSet, PrintfImportSolutionManageMainFunction);

		bool ImportSolutionManageFunction(Element& Domain, Element& Range)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(Domain, 1), Environment::SubEES);
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 0);
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(GetEleOrder(Domain, 1), Environment::EES);

			ImportStructSolutionFunction(ParaOrder, Range);

			return true;
		}

		Map ImportSolutionManage(&OrderedPairSet, &NullElementSet, ImportSolutionManageFunction);

		bool NewSolutionManageMainFunction(Element& Domain, Element& Range)
		{
			return true;
		}

		Map NewSolutionManageMain(&NullElementSet, &NullElementSet, NewSolutionManageMainFunction);
	}
}