#include"CoreKRS_Manager.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"

namespace Q_A {

	using namespace CoreKRSObject_Struct;

	bool CoreKRSObjectTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 6) {
				if (!(SuperIndexSetTest(GetEleOrder(Ele, CoreKRSObject_SuperIndex), SuperIndexSet) &&
					SuperIndexSetTest(GetEleOrder(Ele, CoreKRSObject_SubEES), SuperIndexSet)) &&
					SuperIndexSetTest(GetEleOrder(Ele, CoreKRSObject_LoginSuperIndex), SuperIndexSet) &&
					SuperIndexSetTest(GetEleOrder(Ele, CoreKRSObject_LogoutSuperIndex), SuperIndexSet)) {
					return false;
				}
				return true;
			}
		}

		return false;
	}

	Set CoreKRSObject(EmptyElement, CoreKRSObjectTest);

	bool NewCoreKRSObjectFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 4;
		UIntNewElementOrderFunction(UIntElement, Range);

		return true;
	}

	Map NewCoreKRSObject(&NullElementSet, &NullElementSet, NewCoreKRSObjectFunction);

	bool SetCoreKRSObjectSuperIndexFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, CoreKRSObject_SuperIndex));

		CopyElementFunction(Domain, GetEleOrder(Range, CoreKRSObject_SuperIndex));

		return true;
	}

	Map SetCoreKRSObjectSuperIndex(&SuperIndexSet, &CoreKRSObject, SetCoreKRSObjectSuperIndexFunction);

	bool SetCoreKRSObjectSubEESFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, CoreKRSObject_SubEES));

		CopyElementFunction(EmptyElement, GetEleOrder(Range, CoreKRSObject_SubEES));

		return true;
	}

	Map SetCoreKRSObjectSubEES(&SuperIndexSet, &CoreKRSObject, SetCoreKRSObjectSubEESFunction);

	bool ReadCoreKRSObjectSubEESFunction(Element& Domain, Element& Range)
	{
		Range |= GetEleOrder(Domain, CoreKRSObject_SubEES);

		return true;
	}

	Map ReadCoreKRSObjectSubEES(&CoreKRSObject, &NullElementSet, ReadCoreKRSObjectSubEESFunction);

	bool SetLoginSuperIndexCoreKRSObjectFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, CoreKRSObject_LoginSuperIndex));

		CopyElementFunction(Domain, GetEleOrder(Range, CoreKRSObject_LoginSuperIndex));

		return true;
	}

	Map SetLoginSuperIndexCoreKRSObject(&SuperIndexSet, &CoreKRSObject, SetLoginSuperIndexCoreKRSObjectFunction);

	bool SetLogoutSuperIndexCoreKRSObjectFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, CoreKRSObject_LogoutSuperIndex));

		CopyElementFunction(Domain, GetEleOrder(Range, CoreKRSObject_LogoutSuperIndex));

		return true;
	}

	Map SetLogoutSuperIndexCoreKRSObject(&SuperIndexSet, &CoreKRSObject, SetLogoutSuperIndexCoreKRSObjectFunction);

	bool ReadLoginSuperIndexCoreKRSObjectFunction(Element& Domain, Element& Range)
	{
		Range |= GetEleOrder(Domain, CoreKRSObject_LoginSuperIndex);

		return true;
	}

	Map ReadLoginSuperIndexCoreKRSObject(&CoreKRSObject, &NullElementSet, ReadLoginSuperIndexCoreKRSObjectFunction);

	bool ReadLogoutSuperIndexCoreKRSObjectFunction(Element& Domain, Element& Range)
	{
		Range |= GetEleOrder(Domain, CoreKRSObject_LogoutSuperIndex);

		return true;
	}

	Map ReadLogoutSuperIndexCoreKRSObject(&CoreKRSObject, &NullElementSet, ReadLogoutSuperIndexCoreKRSObjectFunction);

	bool ReleaseDictionariesCoreKRSObjectSubEESFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, CoreKRSObject_Dictionaries)); midI += 2) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRSObject_Dictionaries), midI));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRSObject_Dictionaries), midI | 0x1));
		}

		return true;
	}

	Map ReleaseDictionariesCoreKRSObjectSubEES(&NullElementSet, &CoreKRSObject, ReleaseDictionariesCoreKRSObjectSubEESFunction);

	bool ReleaseCoreKRSObjectFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, CoreKRSObject_SuperIndex));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, CoreKRSObject_SubEES));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, CoreKRSObject_LoginSuperIndex));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, CoreKRSObject_LogoutSuperIndex));

		ReleaseElementFunction(EmptyElement, Range); 

		return true;
	}

	Map ReleaseCoreKRSObject(&NullElementSet, &CoreKRSObject, ReleaseCoreKRSObjectFunction);

	using namespace CoreKRSManager_Struct;

	using namespace CoreKRSObject_StateCode;

	bool CoreKRSManagerTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele, CoreKRS_Order), ElementOrderSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, CoreKRS_Parameter), ElementOrderSet)) {
					if (GetEleOrderSize(GetEleOrder(Ele, CoreKRS_Parameter)) == 4) {
						if (UIntSetTest(GetEleOrder(GetEleOrder(Ele, CoreKRS_Parameter), CoreKRS_PageSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, CoreKRS_Parameter), CoreKRS_ExpandSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, CoreKRS_Parameter), CoreKRS_RetainSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, CoreKRS_Parameter), CoreKRS_End), UIntSet)) {
							return true;
						}
					}
				}
			}
		}

		return false;
	}

	Set CoreKRSManager(EmptyElement, CoreKRSManagerTest);

	bool NewCoreKRSManagerFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 4;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, CoreKRS_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRS_Parameter), CoreKRS_PageSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRS_Parameter), CoreKRS_ExpandSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRS_Parameter), CoreKRS_RetainSize));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRS_Parameter), CoreKRS_End));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRS_Parameter), CoreKRS_PageSize)) = 16;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRS_Parameter), CoreKRS_ExpandSize)) = 2;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRS_Parameter), CoreKRS_RetainSize)) = 3;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRS_Parameter), CoreKRS_End)) = 0;

		return true;
	}

	Map NewCoreKRSManager(&NullElementSet, &NullElementSet, NewCoreKRSManagerFunction);

	bool SelectCoreKRSManagerFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int Start = 0;
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), CoreKRS_Parameter), CoreKRS_End));

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), CoreKRS_Parameter), CoreKRS_PageSize));

		unsigned int midAddress;

		while (Start < End) {
			midAddress = (Start + End) / 2;

			GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), CoreKRS_Order), midAddress / PageSize), midAddress % PageSize), 0), CoreKRSObject_SuperIndex);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				GetUIntElement(Range) = midAddress;
				return true;
			}

			SuperIndexLessFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				End = midAddress;
			}
			else {
				Start = midAddress + 1;
			}
		}

		GetUIntElement(Range) = UINT_MAX;

		return true;
	}

	Map SelectCoreKRSManager(&OrderedPairSet, &UIntSet, SelectCoreKRSManagerFunction);

	bool LoginCoreKRSManagerFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int Start = 0;
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 1), CoreKRS_Parameter), CoreKRS_End));

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), CoreKRS_Parameter), CoreKRS_End));

		unsigned int midAddress;
		bool LoginState = true;

		while (Start < End) {
			midAddress = (Start + End) / 2;

			GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), CoreKRS_Order), midAddress / PageSize), midAddress % PageSize);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				LoginState = false;
			}
			if (SuperIndexLessFunction(ParaPair, BoolElement)) {
				End = midAddress;
			}
			else {
				Start = midAddress + 1;
			}
		}

		midAddress = (End + Start) / 2;

		if (LoginState) {
			if (End == GetEleOrderSize(GetEleOrder(GetEleOrder(Domain, 1), CoreKRS_Order)) * PageSize) {

				Element UIntElement;
				NewUIntElementFunction(EmptyElement, UIntElement);

				unsigned int ExpandSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), CoreKRS_Parameter), CoreKRS_ExpandSize));

				Element EleOrder;

				GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(GetEleOrder(Domain, 1), CoreKRS_Order)) + ExpandSize;
				UIntNewElementOrderFunction(UIntElement, EleOrder);

				GetUIntElement(UIntElement) = PageSize;

				unsigned int midI;
				for (midI = 0; midI < GetEleOrderSize(GetEleOrder(GetEleOrder(Domain, 1), CoreKRS_Order)); midI++) {
					GetEleOrder(EleOrder, midI) &= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), CoreKRS_Order), midI);
				}
				for (midI; midI < GetEleOrderSize(EleOrder); midI++) {
					UIntNewElementOrderFunction(UIntElement, GetEleOrder(EleOrder, midI));
				}

				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Domain, 1), CoreKRS_Order));
				GetEleOrder(GetEleOrder(Domain, 1), CoreKRS_Order) &= EleOrder;
			}
			
			unsigned int midI;
			for (midI = End; midI > midAddress; midI--) {
				GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), CoreKRS_Order), midI / PageSize), midI % PageSize)
					&= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), CoreKRS_Order), (midI - 1) / PageSize), (midI - 1) % PageSize);
			}

			NewOrderedPairFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), CoreKRS_Order), midI / PageSize), midI % PageSize));
			NewCoreKRSObjectFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), CoreKRS_Order), midAddress / PageSize), midAddress % PageSize), 0));
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), CoreKRS_Order), midAddress / PageSize), midAddress % PageSize), 1));
		
			CopyElementFunction(Domain, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 1), CoreKRS_Order), midAddress / PageSize), midAddress % PageSize), 0), CoreKRSObject_SuperIndex));

			GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), CoreKRS_Parameter), CoreKRS_End))++;
		}

		return true;
	}

	Map LoginCoreKRSManager(&SuperIndexSet, &CoreKRSManager, LoginCoreKRSManagerFunction);

	bool LogoutCoreKRSManagerFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= Range;
		SelectCoreKRSManagerFunction(ParaPair, UIntElement);
		
		if (GetUIntElement(UIntElement) == UINT_MAX) {
			Element ExcElement;
			throw ExcElement;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRS_Parameter), CoreKRS_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRS_Parameter), CoreKRS_End));
		unsigned int Retain = GetUIntElement(GetEleOrder(GetEleOrder(Range, CoreKRS_Parameter), CoreKRS_RetainSize));

		unsigned int Address = GetUIntElement(UIntElement);

		if ((End - 1) % PageSize == 0 &&
			((End - 1) / PageSize < GetEleOrderSize(GetEleOrder(Range, CoreKRS_Order)) - Retain)) {
			unsigned int AimSize = (End - 1) / PageSize + Retain;

			Element EleOrder;
			GetUIntElement(UIntElement) = AimSize;
			UIntNewElementOrderFunction(UIntElement, EleOrder);

			unsigned int midI;
			for (midI = 0; midI < AimSize; midI++) {
				GetEleOrder(EleOrder, midI) &= GetEleOrder(GetEleOrder(Range, CoreKRS_Order), midI);
			}
			for (midI; midI < GetEleOrderSize(GetEleOrder(Range, CoreKRS_Order)); midI++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRS_Order), midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, CoreKRS_Order));
			GetEleOrder(Range, CoreKRS_Order) &= EleOrder;
		}

		ReleaseCoreKRSObjectFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Range, CoreKRS_Order), Address / PageSize), Address % PageSize), 0));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Range, CoreKRS_Order), Address / PageSize), Address % PageSize), 1));

		return true;
	}

	Map LogoutCoreKRSManager(&SuperIndexSet, &CoreKRSManager, LogoutCoreKRSManagerFunction);

	bool SetObjectStateCoreKRSManagerFunction(Element& Domain, Element& Range)
	{
		return true;
	}

	Map SetObjectStateCoreKRSManager(&OrderedPairSet, &CoreKRSManager, SetObjectStateCoreKRSManagerFunction);

	bool ReadObjectStateCoreKRSManagerFunction(Element& Domain, Element& Raneg)
	{
		return true;
	}

	Map ReadObjectStateCoreKRSManager(&OrderedPairSet, &NullElementSet, ReadObjectStateCoreKRSManagerFunction);

	bool ReleaseCoreKRSManagerFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRS_Parameter), CoreKRS_PageSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRS_Parameter), CoreKRS_ExpandSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRS_Parameter), CoreKRS_RetainSize));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, CoreKRS_Parameter), CoreKRS_End));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, CoreKRS_Parameter));

		return true;
	}

	Map ReleaseCoreKRSManager(&NullElementSet, &CoreKRSManager, ReleaseCoreKRSManagerFunction);
}