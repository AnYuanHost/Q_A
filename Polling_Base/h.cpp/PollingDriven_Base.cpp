#include "PollingDriven_Base.h"
#include <string>

#include<cstdio>
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"QuestionNode_Base.h"
#include"MapSearcher/h.cpp/UniversalMapSearcher.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"Solution/h.cpp/All_Solution.h"
#include"Math/h.cpp/All_Math.h"
#include"Question_Answer/h.cpp/All_Q_A.h"

namespace Q_A {
	using namespace PollingDriven_Struct;
	using namespace PollingDriven_StateCode;

	bool PollingDrivenSetTest(Element& Ele, Set& S)
	{
		return true;
	}

	Set PollingDrivenSet(EmptyElement, PollingDrivenSetTest);

	bool NewPollingDrivenFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 8;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, PD_State));
		GetUIntElement(GetEleOrder(Range, PD_State)) = PD_Free;

		NewActiveMapFunction(EmptyElement, GetEleOrder(Range, PD_MapElement));

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, PD_Map));

		return true;
	}

	Map NewPollingDriven(&NullElementSet, &NullElementSet, NewPollingDrivenFunction);
	
	bool SetEESPollingDrivenFunction(Element& Domain, Element& Range)
	{
		if (!(NullElementSetTest(GetEleOrder(Range, PD_EES), NullElementSet))) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, PD_EES) &= GetEleOrder(Domain, 0);
		GetEleOrder(GetEleOrder(Range, PD_Map), PD_EES_Map) &= GetEleOrder(Domain, 1);

		return true;
	}

	Map SetEESPollingDriven(&OrderedPairSet, &PollingDrivenSet, SetEESPollingDrivenFunction);

	bool GetEESPollingDrivenFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Domain, PD_Map), PD_EES_Map));

		Range &= GetEleOrder(Domain, PD_EES);

		return true;
	}

	Map GetEESPollingDriven(&PollingDrivenSet, &NullElementSet, GetEESPollingDrivenFunction);

	bool SetStatePollingDrivenFunction(Element& Domain, Element& Range)
	{
		GetUIntElement(GetEleOrder(Range, PD_State)) = GetUIntElement(Domain);

		return true;
	}

	Map SetStatePollingDriven(&UIntSet, &PollingDrivenSet, SetStatePollingDrivenFunction);

	bool GetStatePollingDrivenFunction(Element& Domain, Element& Range)
	{
		GetUIntElement(Range) = GetUIntElement(GetEleOrder(Domain, PD_State));

		return true;
	}

	Map GetStatePollingDriven(&PollingDrivenSet, &UIntSet, GetStatePollingDrivenFunction);

	bool SetQuestionNodePollingDrivenFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, PD_QuestionNode), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, PD_QuestionNode) |= Domain;

		return true;
	}

	Map SetQuestionNodePollingDriven(&QuestionNodeSet, &PollingDrivenSet, SetQuestionNodePollingDrivenFunction);

	bool GetQuestionNodePollingDrivenFunction(Element& Domain, Element& Range)
	{
		Range |= GetEleOrder(Domain, PD_QuestionNode);

		return true;
	}

	Map GetQuestionNodePollingDriven(&PollingDrivenSet, &NullElementSet, GetQuestionNodePollingDrivenFunction);

	bool QuestionNodeConstructMapPollingDrivenFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Range, PD_QuestionNode), DomainTree);
		GetEleOrder(ParaPair, 1) |= Range;

		QuestionNodeConstructMapDomainPollingDrivenFunction(ParaPair,
			GetEleOrder(GetEleOrder(Range, PD_MapElement), 0));

		GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Range, PD_QuestionNode), RangeTree);
		QuestionNodeConstructMapDomainPollingDrivenFunction(ParaPair,
			GetEleOrder(GetEleOrder(Range, PD_MapElement), 1));

		QuestionNodeConstructMapMapPollingDrivenFunction(
			Range, 
			GetEleOrder(GetEleOrder(Range, PD_MapElement), 2)
		);

		return true;
	}

	Map QuestionNodeConstructMapPollingDriven(&NullElementSet, &PollingDrivenSet, QuestionNodeConstructMapPollingDrivenFunction);

	bool QuestionNodeDestructMapPollingDrivenFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Range, PD_QuestionNode), DomainTree);
		GetEleOrder(ParaPair, 1) |= Range;

		QuestionNodeDestructMapDomainPollingDrivenFunction(ParaPair,
			GetEleOrder(GetEleOrder(Range, PD_MapElement), 0));

		GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Range, PD_QuestionNode), RangeTree);
		QuestionNodeDestructMapDomainPollingDrivenFunction(ParaPair,
			GetEleOrder(GetEleOrder(Range, PD_MapElement), 1));
		return true;
	}

	Map QuestionNodeDestructMapPollingDriven(&NullElementSet, &PollingDrivenSet, QuestionNodeDestructMapPollingDrivenFunction);

	bool QuestionNodeConstructMapMapPollingDrivenFunction(Element& Domain, Element& Range)
	{
		using namespace PollingDriven_Struct;
		using namespace QuestionNode_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element ZeroElement;

		ZeroElementFunction(EmptyElement, Range);

		if (!NullElementSetTest(GetEleOrder(Domain, PD_PMapSet), NullElementSet)) {

			if (!NullElementSetTest(GetEleOrder(GetEleOrder(Domain, PD_Map), PD_PMapSet_Map), NullElementSet)) {
				GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Domain, PD_QuestionNode), MapInformation);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, PD_PMapSet);
				GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, PD_Map), PD_PMapSet_Map), PD_PMapSet_Select)).MapActive(
					ParaPair,
					Range
				);
			}

		}

		if (!NullElementSetTest(Range, NullElementSet)) {
			return true;
		}

		if (!NullElementSetTest(GetEleOrder(Domain, PD_UMapSet), NullElementSet)) {

			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Domain, PD_QuestionNode), MapInformation);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, PD_UMapSet);
			SelectUniversalMapSearcherOrderFunction(ParaPair, Range);

		}

		if (!NullElementSetTest(Range, NullElementSet)) {
			return true;
		}

		ElementNameToSuperIndexRQFunction(GetEleOrder(GetEleOrder(Domain, PD_QuestionNode), MapInformation), ZeroElement);

		if (NullElementSetTest(ZeroElement, NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		SuperIndexToElementRQFunction(ZeroElement, Range);

		if (NullElementSetTest(Range, NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		return true;
	}

	Map QuestionNodeConstructMapMapPollingDriven(&SuperIndexSet, &NullElementSet, QuestionNodeConstructMapMapPollingDrivenFunction);

	bool QuestionNodeConstructMapDomainPollingDrivenFunction(Element& Domain, Element& Range)
	{
		if (NullElementSetTest(GetEleOrder(Domain, 0), NullElementSet)) {
			return true;
		}

		using namespace RQNCMDPD_Domain;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element DomainElement;
		GetUIntElement(UIntElement) = 6;
		UIntNewElementOrderFunction(UIntElement, DomainElement);

		GetEleOrder(DomainElement, QuestionTreeNode) |= GetEleOrder(Domain, 0);
		GetEleOrder(DomainElement, EES) |= GetEleOrder(GetEleOrder(Domain, 1), PD_EES);

		NewUIntElementFunction(EmptyElement, GetEleOrder(DomainElement, DomainUInt));

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(DomainElement, EESParameter));

		GetEleOrder(DomainElement, EESGetMap) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PD_Map), PD_EES_Map), PD_EES_Get);
		GetEleOrder(DomainElement, EESOccupyMap) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PD_Map), PD_EES_Map), PD_EES_Occupy);

		RecursionQuestionNodeConstructMapDomainPollingDrivenFunction(DomainElement, Range);

		ReleaseElementFunction(EmptyElement, GetEleOrder(DomainElement, EESParameter));
		ReleaseElementFunction(EmptyElement, GetEleOrder(DomainElement, DomainUInt));

		return true;
	}

	Map QuestionNodeConstructMapDomainPollingDriven(&OrderedPairSet, &NullElementSet, QuestionNodeConstructMapDomainPollingDrivenFunction);

	bool RecursionQuestionNodeConstructMapDomainPollingDrivenFunction(Element& Domain, Element& Range)
	{
		using namespace RQNCMDPD_Domain;
		unsigned int midI;
		unsigned int OrderSize;

		Element DomainElement;
		
		GetUIntElement(GetEleOrder(Domain, DomainUInt)) = 6;

		UIntNewElementOrderFunction(GetEleOrder(Domain, DomainUInt), DomainElement);

		GetEleOrder(DomainElement, EES) |= GetEleOrder(Domain, EES);
		GetEleOrder(DomainElement, DomainUInt) |= GetEleOrder(Domain, DomainUInt);
		GetEleOrder(DomainElement, EESParameter) |= GetEleOrder(Domain, EESParameter);
		GetEleOrder(DomainElement, EESGetMap) |= GetEleOrder(Domain, EESGetMap);
		GetEleOrder(DomainElement, EESOccupyMap) |= GetEleOrder(Domain, EESOccupyMap);

		if (GetEleOrder(Domain, QuestionTreeNode).Size != 0) {
			OrderSize = GetEleOrderSize(GetEleOrder(Domain, QuestionTreeNode));
			GetUIntElement(GetEleOrder(Domain, DomainUInt)) = OrderSize;
			UIntNewElementOrderFunction(GetEleOrder(Domain, DomainUInt), Range);
			for (midI = 0; midI < OrderSize; midI++){
				GetEleOrder(DomainElement, QuestionTreeNode) |= GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), midI);
				RecursionQuestionNodeConstructMapDomainPollingDrivenFunction(DomainElement, GetEleOrder(Range, midI));
			}
		}
		else {
			// Empty leaf (unbound output slot): nothing to resolve, skip the
			// EES occupy/get pair entirely. Reading order slots on a null
			// KeySpace dereferences a null pointer.
			if (NullElementSetTest(GetEleOrder(Domain, QuestionTreeNode), NullElementSet)) {
				return true;
			}
			if (!NullElementSetTest(GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), 0), NullElementSet) &&
				!NullElementSetTest(GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), 1), NullElementSet)) {


				GetEleOrder(GetEleOrder(Domain, EESParameter), 0) |= GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), 0);
				GetEleOrder(GetEleOrder(Domain, EESParameter), 1) |= GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), 1);
				GetMapElement(GetEleOrder(Domain, EESOccupyMap)).MapActive(
					GetEleOrder(Domain, EESParameter),
					GetEleOrder(Domain, EES)
				);

				GetEleOrder(GetEleOrder(Domain, EESParameter), 2) |= GetEleOrder(Domain, EES);
				GetMapElement(GetEleOrder(Domain, EESGetMap)).MapActive(
					GetEleOrder(Domain, EESParameter),
					Range
				);
			}
			else {
				Element& _t = GetEleOrder(Domain, QuestionTreeNode);
				Element& _s0 = GetEleOrder(_t, 0);
			}
		}

		return true;
	}

	Map RecursionQuestionNodeConstructMapDomainPollingDriven(&ElementOrderSet, &NullElementSet, RecursionQuestionNodeConstructMapDomainPollingDrivenFunction);;

	bool QuestionNodeDestructMapDomainPollingDrivenFunction(Element& Domain, Element& Range)
	{
		if (NullElementSetTest(GetEleOrder(Domain, 0), NullElementSet)) {
			return true;
		}

		using namespace RQNDCMDPD_Domain;
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = 6;

		Element DomainElement;
		UIntNewElementOrderFunction(UIntElement, DomainElement);

		GetEleOrder(DomainElement, QuestionTreeNode) |= GetEleOrder(Domain, 0);
		GetEleOrder(DomainElement, EES) |= GetEleOrder(GetEleOrder(Domain, 1), PD_EES);

		NewUIntElementFunction(EmptyElement, GetEleOrder(DomainElement, DomainUInt));

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(DomainElement, EESParameter));

		Map* MapTest = &GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PD_Map), PD_EES_Map), PD_EES_Put));

		GetEleOrder(DomainElement, EESPutMap) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PD_Map), PD_EES_Map), PD_EES_Put);
		GetEleOrder(DomainElement, EESRelieveOccupyMap) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PD_Map), PD_EES_Map), PD_EES_RelieveOccupy);

		RecursionQuestionNodeDestructMapDomainPollingDrivenFunction(DomainElement, Range);

		ReleaseElementFunction(EmptyElement, GetEleOrder(DomainElement, EESParameter));
		ReleaseElementFunction(EmptyElement, GetEleOrder(DomainElement, DomainUInt));

		return true;
	}

	Map QuestionNodeDestructMapDomainPollingDriven(&ElementOrderSet, &ElementOrderSet, QuestionNodeDestructMapDomainPollingDrivenFunction);

	bool RecursionQuestionNodeDestructMapDomainPollingDrivenFunction(Element& Domain, Element& Range)
	{
		using namespace RQNDCMDPD_Domain;
		unsigned int midI;
		unsigned int OrderSize;

		if (GetEleOrder(Domain, QuestionTreeNode).Size  != 0) {

			Element DomainElement;

			GetUIntElement(GetEleOrder(Domain, DomainUInt)) = 6;

			UIntNewElementOrderFunction(GetEleOrder(Domain, DomainUInt), DomainElement);

			GetEleOrder(DomainElement, EES) |= GetEleOrder(Domain, EES);
			GetEleOrder(DomainElement, DomainUInt) |= GetEleOrder(Domain, DomainUInt);
			GetEleOrder(DomainElement, EESParameter) |= GetEleOrder(Domain, EESParameter);
			GetEleOrder(DomainElement, EESPutMap) |= GetEleOrder(Domain, EESPutMap);
			GetEleOrder(DomainElement, EESRelieveOccupyMap) |= GetEleOrder(Domain, EESRelieveOccupyMap);

			OrderSize = GetEleOrderSize(GetEleOrder(Domain, QuestionTreeNode));
			GetUIntElement(GetEleOrder(Domain, DomainUInt)) = OrderSize;
			for (midI = 0; midI < OrderSize; midI++) {
				GetEleOrder(DomainElement, QuestionTreeNode) |= GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), midI);
				RecursionQuestionNodeDestructMapDomainPollingDrivenFunction(DomainElement, GetEleOrder(Range, midI));
			}

			ReleaseElementFunction(EmptyElement, Range);
		}
		else {
			if (!NullElementSetTest(GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), 0), NullElementSet) &&
				!NullElementSetTest(GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), 1), NullElementSet)) {
				GetEleOrder(GetEleOrder(Domain, EESParameter), 0) |= GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), 0);
				GetEleOrder(GetEleOrder(Domain, EESParameter), 1) |= GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), 1);
				GetMapElement(GetEleOrder(Domain, EESRelieveOccupyMap)).MapActive(
					GetEleOrder(Domain, EESParameter),
					GetEleOrder(Domain, EES)
				);

				GetEleOrder(GetEleOrder(Domain, EESParameter), 2) &= Range;
				GetMapElement(GetEleOrder(Domain, EESPutMap)).MapActive(
					GetEleOrder(Domain, EESParameter),
					GetEleOrder(Domain, EES)
				);
			}
		}

		return true;
	}

	Map RecursionQuestionNodeDestructMapDomainPollingDriven(&ElementOrderSet, &ElementOrderSet, RecursionQuestionNodeDestructMapDomainPollingDrivenFunction);

	bool PollingDrivenMainFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_Struct;
		Element& MIDbg = GetEleOrder(GetEleOrder(Range, PD_QuestionNode), MapInformation);

		GetUIntElement(GetEleOrder(Range, PD_State)) = PD_Wait;

		try {
			QuestionNodeConstructMapPollingDrivenFunction(EmptyElement, Range);
		}
		catch (...) {
			throw;
		}
		{
			Element& MapEleDbg = GetEleOrder(GetEleOrder(Range, PD_MapElement), 2);
		}

		GetUIntElement(GetEleOrder(Range, PD_State)) = PD_Active;

		try {
			GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, PD_Map), PD_Thread_Map), PD_Thread_Active)).MapActive(
				GetEleOrder(Range, PD_MapElement),
				GetEleOrder(Range, PD_Thread)
			);
		}
		catch (...) {
			throw;
		}

		return true;
	}

	Map PollingDrivenMain(&NullElementSet, &PollingDrivenSet, PollingDrivenMainFunction);

	bool PollingDrivenComplateFunction(Element& Domain, Element& Range)
	{
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, PD_Map), PD_Thread_Map), PD_Thread_Release)).MapActive(
			EmptyElement,
			GetEleOrder(Range, PD_Thread)
		);

		GetUIntElement(GetEleOrder(Range, PD_State)) = PD_Processed;

		QuestionNodeDestructMapPollingDrivenFunction(EmptyElement, Range);

		return true;
	}

	Map PollingDrivenComplate(&NullElementSet, &PollingDrivenSet, PollingDrivenComplateFunction);

	bool PollingDrivenComplateTestFunction(Element& Domain, Element& Range)
	{
		return GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, PD_Map), PD_Thread_Map), PD_Thread_Test)).MapActive(
			GetEleOrder(Domain, PD_Thread),
			Range
		);
	}

	Map PollingDrivenComplateTest(&PollingDrivenSet, &BoolSet, PollingDrivenComplateTestFunction);

	bool ReleasePollingDrivenFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, PD_State));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, PD_MapElement));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, PD_Map));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleasePollingDriven(&NullElementSet, &PollingDrivenSet, ReleasePollingDrivenFunction);

	using namespace PollingDrivenManager_Struct;

	bool PollingDrivenManagerTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele, PDOrderParameter), ElementOrderSet)) {
					if (GetEleOrderSize(GetEleOrder(Ele, PDOrderParameter)) == 5) {
						if (UIntSetTest(GetEleOrder(GetEleOrder(Ele, PDOrderParameter), PDOrderPageSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, PDOrderParameter), PDOrderExpandSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, PDOrderParameter), PDOrderRetainSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, PDOrderParameter), PDOrderEnd), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, PDOrderParameter), PDOrderEmptySize), UIntSet)) {
							return true;
						}
					}
				}
			}
		}

		return false;
	}

	Set PollingDrivenManager(EmptyElement, PollingDrivenManagerTest);

	bool NewPollingDrivenManagerFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 5;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, PDOrderParameter));

		{
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderPageSize));
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderExpandSize));
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderRetainSize));
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEnd));
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEmptySize));
			GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderPageSize)) = 16;
			GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderExpandSize)) = 3;
			GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderRetainSize)) = 2;
			GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEnd)) = 0;
			GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEmptySize)) = 0;
		}

		return true;
	}

	Map NewPollingDrivenManager(&NullElementSet, &NullElementSet, NewPollingDrivenManagerFunction);

	bool ReadPollingDrivenManagerFunction(Element& Domain, Element& Range)
	{
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PDOrderParameter), PDOrderPageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PDOrderParameter), PDOrderEnd));
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		if (Address >= End) {
			Element ExcElement;
			throw ExcElement;
		}

		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PDOrder), Address / PageSize), Address % PageSize);

		return true;
	}

	Map ReadPollingDrivenManager(&OrderedPairSet, &NullElementSet, ReadPollingDrivenManagerFunction);

	bool RecursionPollingDrivenNodeOccupyTestFunction(Element& Domain, Element& Range)
	{
		if (GetEleOrder(Domain, 0).Size == 0) {
			if (GetEleOrder(GetEleOrder(Domain, 0), 0).Size == 0) {
				return true;
			}
			else {
				GetEleOrder(GetEleOrder(Domain, 3), 0) |= GetEleOrder(GetEleOrder(Domain, 0), 0);
				GetEleOrder(GetEleOrder(Domain, 3), 1) |= GetEleOrder(GetEleOrder(Domain, 0), 1);
				GetEleOrder(GetEleOrder(Domain, 3), 2) |= GetEleOrder(Domain, 1);
				GetOccupyElementEnvironmentSearcherFunction(GetEleOrder(Domain, 3), GetEleOrder(Domain, 4));

				if (GetBoolElement(GetEleOrder(Domain, 4)) == true) {
					GetBoolElement(Range) = true;
				}
			}
		}
		else {
			unsigned int midI;

			Element ParaOrder;
			GetUIntElement(GetEleOrder(Domain, 3)) = 4;
			UIntNewElementOrderFunction(GetEleOrder(Domain, 3), ParaOrder);

			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, 0)); midI++) {
				GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(Domain, 0), midI);
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 1);
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, 2);
				GetEleOrder(ParaOrder, 3) |= GetEleOrder(Domain, 3);
				RecursionPollingDrivenNodeOccupyTestFunction(ParaOrder, Range);

				if (GetBoolElement(Range) == true) {
					break;
				}
			}
		}

		return true;
	}

	Map RecursionPollingDrivenNodeOccupyTest(&ElementOrderSet, &BoolSet, RecursionPollingDrivenNodeOccupyTestFunction);

	bool PollingDrivenNodeOccupyTestFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_Struct;

		GetBoolElement(Range) = false;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ParaOrder;
		GetUIntElement(UIntElement) = 4;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element RecursionParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, RecursionParaOrder);

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(Domain, 0), DomainTree);
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 1);
		GetEleOrder(ParaOrder, 2) |= UIntElement;
		GetEleOrder(ParaOrder, 3) |= RecursionParaOrder;
		RecursionPollingDrivenNodeOccupyTestFunction(ParaOrder, Range);

		if (GetBoolElement(Range) == true) {
			return true;
		}

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(Domain, 0), RangeTree);
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 1);
		GetEleOrder(ParaOrder, 2) |= UIntElement;
		GetEleOrder(ParaOrder, 3) |= RecursionParaOrder;
		RecursionPollingDrivenNodeOccupyTestFunction(ParaOrder, Range);

		return true;
	}

	Map PollingDrivenNodeOccupyTest(&OrderedPairSet, &BoolSet, PollingDrivenNodeOccupyTestFunction);

	bool RecursionPollingDrivenNodeOccupyFunction(Element& Domain, Element& Range)
	{
		if (GetEleOrder(Domain, 0).Size == 0) {
			if (GetEleOrder(GetEleOrder(Domain, 0), 0).Size == 0) {
				return true;
			}
			else {
				GetEleOrder(GetEleOrder(Domain, 2), 0) |= GetEleOrder(GetEleOrder(Domain, 0), 0);
				GetEleOrder(GetEleOrder(Domain, 2), 1) |= GetEleOrder(GetEleOrder(Domain, 0), 1);
				OccupyElementEnvironmentSearcherFunction(GetEleOrder(Domain, 2), Range);
			}

			return true;
		}
		else {
			Element ParaOrder;
			GetUIntElement(GetEleOrder(GetEleOrder(Domain, 1), 2)) = 3;
			UIntNewElementOrderFunction(GetEleOrder(GetEleOrder(Domain, 1), 2), ParaOrder);

			unsigned int midI;
			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, 0)); midI++) {
				GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(Domain, 0), midI);
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 1);
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, 2);
				RecursionPollingDrivenNodeOccupyFunction(ParaOrder, Range);
			}
		}

		return true;
	}

	Map RecursionPollingDrivenNodeOccupy(&ElementOrderSet, &ElementEnvironmentSearcher, RecursionPollingDrivenNodeOccupyFunction);

	bool PollingDrivenNodeOccupyFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element RecursionParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, RecursionParaOrder);

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, DomainTree);
		GetEleOrder(ParaOrder, 1) |= UIntElement;
		GetEleOrder(ParaOrder, 2) |= RecursionParaOrder;
		RecursionPollingDrivenNodeOccupyFunction(ParaOrder, Range);

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, RangeTree);
		GetEleOrder(ParaOrder, 1) |= UIntElement;
		GetEleOrder(ParaOrder, 2) |= RecursionParaOrder;
		RecursionPollingDrivenNodeOccupyFunction(ParaOrder, Range);

		return true;
	}

	Map PollingDrivenNodeOccupy(&QuestionNodeSet, &ElementEnvironmentSearcher, PollingDrivenNodeOccupyFunction);

	bool RecursionPollingDrivenNodeRelieveOccupyFunction(Element& Domain, Element& Range)
	{
		if (GetEleOrder(Domain, 0).Size == 0) {
			if (GetEleOrder(GetEleOrder(Domain, 0), 0).Size == 0) {
				return true;
			}
			else {
				GetEleOrder(GetEleOrder(Domain, 2), 0) |= GetEleOrder(GetEleOrder(Domain, 0), 0);
				GetEleOrder(GetEleOrder(Domain, 2), 1) |= GetEleOrder(GetEleOrder(Domain, 0), 1);
				RelieveOccupyElementEnvironmentSearcherFunction(GetEleOrder(Domain, 2), Range);
			}
		}
		else {
			Element ParaOrder;
			GetUIntElement(GetEleOrder(Domain, 1)) = 3;
			UIntNewElementOrderFunction(GetEleOrder(Domain, 1), ParaOrder);

			unsigned int midI;
			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, 0)); midI++) {
				GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(Domain, 0), midI);
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 1);
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, 2);
				RecursionPollingDrivenNodeRelieveOccupyFunction(ParaOrder, Range);
			}
		}

		return true;
	}

	Map RecursionPollingDrivenNodeRelieveOccupy(&ElementOrderSet, &ElementEnvironmentSearcher, RecursionPollingDrivenNodeRelieveOccupyFunction);

	bool PollingDrivenNodeRelieveOccupyFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element RecursionParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, RecursionParaOrder);

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, DomainTree);
		GetEleOrder(ParaOrder, 1) |= UIntElement;
		GetEleOrder(ParaOrder, 2) |= RecursionParaOrder;
		RecursionPollingDrivenNodeRelieveOccupyFunction(ParaOrder, Range);

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, RangeTree);
		GetEleOrder(ParaOrder, 1) |= UIntElement;
		GetEleOrder(ParaOrder, 2) |= RecursionParaOrder;
		RecursionPollingDrivenNodeRelieveOccupyFunction(ParaOrder, Range);

		return true;
	}

	Map PollingDrivenNodeRelieveOccupy(&QuestionNodeSet, &ElementEnvironmentSearcher, PollingDrivenNodeRelieveOccupyFunction);

	bool AddPollingDrivenManagerFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderPageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEnd));
		unsigned int ExpandSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderExpandSize));
		unsigned int OrderSize = GetEleOrderSize(GetEleOrder(Range, PDOrder));

		unsigned int AimSize = OrderSize + ExpandSize;

		if (End % PageSize == 0 &&
			End / PageSize == GetEleOrderSize(GetEleOrder(Range, PDOrder))) {
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element EleOrder;

			GetUIntElement(UIntElement) = AimSize;
			UIntNewElementOrderFunction(UIntElement, EleOrder);

			for (midI = 0; midI < OrderSize; midI++) {
				GetEleOrder(EleOrder, midI) &= GetEleOrder(GetEleOrder(Range, PDOrder), midI);
			}

			GetUIntElement(UIntElement) = PageSize;
			for (midI; midI < AimSize; midI++) {
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(EleOrder, midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, PDOrder));
			GetEleOrder(Range, PDOrder) &= EleOrder;
		}

		GetEleOrder(GetEleOrder(GetEleOrder(Range, PDOrder), End / PageSize), End % PageSize) &= Domain;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEnd))++;

		return true;
	}

	Map AddPollingDrivenManager(&PollingDrivenSet, &PollingDrivenManager, AddPollingDrivenManagerFunction);

	bool RemovePollingDrivenManagerFunction(Element& Domain, Element& Range)
	{
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderPageSize));
		unsigned int AimAddress = GetUIntElement(Domain);
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEnd));

		if (AimAddress >= End) {
			Element ExcElement;
			throw ExcElement;
		}
		
		ReleasePollingDrivenFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, PDOrder), AimAddress / PageSize), AimAddress % PageSize));
		GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEmptySize))++;

		return true;
	}

	Map RemovePollingDrivenManager(&UIntSet, &PollingDrivenManager, RemovePollingDrivenManagerFunction);

	bool DefragmentPollingDrivenManagerFunction(Element& Domain, Element& Range)
	{
		unsigned int midI, midJ;
		unsigned int OrderSize = GetEleOrderSize(GetEleOrder(Range, PDOrder));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderPageSize));
		unsigned int RetainSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderRetainSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEnd));
		unsigned int EmptySize = GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEmptySize));

		unsigned int AimSize;
		bool SwapState;

		if (End == 0) {
			Element ExcElement;
			throw ExcElement;
		}

		for (midI = 0; midI < End; midI++) {
			SwapState = true;
			for (midJ = End - 1; midJ > 0; midJ--) {
				if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, PDOrder), midJ / PageSize), midJ % PageSize), NullElementSet) &&
					NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, PDOrder), (midJ - 1) / PageSize), (midJ - 1) % PageSize), NullElementSet)) {
					SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Range, PDOrder), midJ / PageSize), midJ % PageSize),
						GetEleOrder(GetEleOrder(GetEleOrder(Range, PDOrder), (midJ - 1) / PageSize), (midJ - 1) % PageSize));
					SwapState = false;
				}
			}
			if (SwapState) {
				break;
			}
		}

		AimSize = (End - EmptySize - 1) / PageSize + RetainSize;
		if (AimSize < OrderSize) {
			Element ElementOrder;
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			GetUIntElement(UIntElement) = (End - EmptySize - 1) / PageSize + RetainSize;
			UIntNewElementOrderFunction(UIntElement, ElementOrder);

			for (midI = 0; midI < AimSize; midI++) {
				GetEleOrder(ElementOrder, midI) &= GetEleOrder(GetEleOrder(Range, PDOrder), midI);
			}
			for (midI; midI < OrderSize; midI++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDOrder), midI));
			}

			GetEleOrder(Range, PDOrder) &= ElementOrder;
		}

		GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEnd)) = End - EmptySize;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEmptySize)) = 0;

		return true;
	}

	Map DefragmentPollingDrivenManager(&NullElementSet, &PollingDrivenManager, DefragmentPollingDrivenManagerFunction);

	bool ReleasePollingDrivenManagerFunction(Element& Domain, Element& Range)
	{
		{
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderPageSize));
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderExpandSize));
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderRetainSize));
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEnd));
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEmptySize));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, PDOrderParameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleasePollingDrivenManager(&NullElementSet, &PollingDrivenManager, ReleasePollingDrivenManagerFunction);
}
