#include"CoreKRS_Manager.h"

namespace Q_A {

	using namespace CoreKRSObject_Struct;

	bool CoreKRSObjectTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 4) {
				if (!(SuperIndexSetTest(GetEleOrder(Ele, CoreKRSObject_SuperIndex), SuperIndexSet) &&
					SuperIndexSetTest(GetEleOrder(Ele, CoreKRSObject_SubEES), SuperIndexSet))) {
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

	bool ReleaseCoreKRSObjectFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, CoreKRSObject_SuperIndex));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, CoreKRSObject_SubEES));

		ReleaseElementFunction(EmptyElement, Range); 

		return true;
	}

	Map ReleaseCoreKRSObject(&NullElementSet, &CoreKRSObject, ReleaseCoreKRSObjectFunction);

	using namespace CoreKRSManager_Struct;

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