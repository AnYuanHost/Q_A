#include"AddressCreater.h"

#include"Solution/h.cpp/All_Solution.h"
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"Polling_Base/h.cpp/All_Polling_Base.h"

#include<cstdio>

namespace Q_A {

	bool AddressCreaterTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			unsigned int midI;
			for (midI = 0; midI < GetEleOrderSize(Ele); midI++) {
				if (!UIntSetTest(GetEleOrder(Ele, midI), UIntSet)) {
					return false;
				}
				return true;
			}
		}
		return false;
	}

	Set AddressCreater(EmptyElement, AddressCreaterTest);

	bool AddressCreaterTransformFunction(Element& Domain, Element& Range)
	{
		GetUIntElement(Range) = GetUIntElement(GetEleOrder(GetEleOrder(Domain, 1), GetUIntElement(GetEleOrder(Domain, 0))));

		return true;
	}

	Map AddressCreaterTransform(&OrderedPairSet, &UIntSet, AddressCreaterTransformFunction);

	bool ReleaseAddressCreaterFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(Range); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, midI));
		}

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseAddressCreater(&NullElementSet, &AddressCreater, ReleaseAddressCreaterFunction);

	using namespace AddressCreaterManager_Struct;

	bool AddressCreaterManagerTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 1) {
				if (QuestionFlowMapTest(GetEleOrder(Ele, ACM_QuestionFlowMap), UIntSet)) {
					return true;
				}
			}
		}

		return false;
	}

	Set AddressCreaterManager(EmptyElement, AddressCreaterManagerTest);

	bool NewAddressCreaterManagerFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 1;
		UIntNewElementOrderFunction(UIntElement, Range);

		return true;
	}

	Map NewAddressCreaterManager(&NullElementSet, &NullElementSet, NewAddressCreaterManagerFunction);

	bool SetAddressCreaterManagerMapFunction(Element& Domain, Element& Range)
	{
		using namespace AddressCreaterManager_Struct;

		GetEleOrder(Range, ACM_QuestionFlowMap) |= Domain;

		return true;
	}

	Map SetAddressCreaterManagerMap(&QuestionFlowMap, &AddressCreaterManager, SetAddressCreaterManagerMapFunction);

	bool ReleaseAddressCreaterManagerFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseAddressCreaterManager(&NullElementSet, &AddressCreaterManager, ReleaseAddressCreaterManagerFunction);

	bool NextAddressCreaterManagerFunction(Element& Domain, Element& Range)
	{
		using namespace AddressCreaterManager_Struct;

		UIntNewElementOrderFunction(GetEleOrder(Domain, 0), Range);

		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(Domain, 0)); midI++) {
			NewUIntElementFunction(EmptyElement, GetEleOrder(Range, midI));
			ExpandQuestionFlowMapFunction(GetEleOrder(GetEleOrder(Domain, 1), ACM_QuestionFlowMap), GetEleOrder(Range, midI));
		}

		return true;
	}

	Map NextAddressCreaterManager(&OrderedPairSet, &NullElementSet, NextAddressCreaterManagerFunction);

	bool ReleaseAddressOrderFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(Range); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, midI));
		}

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseAddressOrder(&NullElementSet, &ElementOrderSet, ReleaseAddressOrderFunction);
}