#include"Intentionality_MapManager.h"

#include"E_S_M\h.cpp\All_E_S_M.h"
#include"I_O\h.cpp\All_I_O.h"
#include"Language\h.cpp\All_Language.h"
#include"Math\h.cpp\All_Math.h"

namespace Q_A {

	namespace IntentionalityMapManager_TypeName {
		const char* Element_TypeName = "Element";
		const char* Set_TypeName = "Set";
		const char* Map_TypeName = "Map";
	}

	bool IntentionalityMapManagerTest(Element& Ele, Set& S)
	{
		using namespace IntentionalityMapManager_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele, IMM_Parameter), ElementOrderSet)) {
					if (GetEleOrderSize(GetEleOrder(Ele, IMM_Parameter)) == 1) {
						if (UIntSetTest(GetEleOrder(GetEleOrder(Ele, IMM_Parameter), IMM_End), UIntSet)) {
							return true;
						}
					}
				}
			}
		}

		return false;
	}

	Set IntentionalityMapManager(EmptyElement, IntentionalityMapManagerTest);

	bool NewIntentionalityMapManagerFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalityMapManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 1;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, IMM_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, IMM_Parameter), IMM_End));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, IMM_Parameter), IMM_End)) = 0;

		return true;
	}

	Map NewIntentionalityMapManager(&NullElementSet, &NullElementSet, NewIntentionalityMapManagerFunction);

	bool SortIntentionalityMapManagerFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalityMapManager_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, IMM_Parameter), IMM_End));

		if (End <= 1) {
			return true;
		}

		unsigned int midI, midJ;
		bool SwapState;
		for (midI = End - 1; midI > 0;midI --) {
			SwapState = true;
			for (midJ = 1; midJ < midI; midJ++) {
				GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Range, IMM_Order), midJ * IMM_OrderSize + IMM_Information);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Range, IMM_Order), (midJ - 1) * IMM_OrderSize + IMM_Information);

				StreamLexicographicalOrderBeforeFunction(ParaPair, BoolElement);

				if (GetBoolElement(BoolElement)) {
					SwapState = false;
					SwapElementFunction(GetEleOrder(GetEleOrder(Range, IMM_Order), midJ * IMM_OrderSize + IMM_Information),
						GetEleOrder(GetEleOrder(Range, IMM_Order), (midJ - 1) * IMM_OrderSize + IMM_Information));
					SwapElementFunction(GetEleOrder(GetEleOrder(Range, IMM_Order), midJ * IMM_OrderSize + IMM_ElementCategory),
						GetEleOrder(GetEleOrder(Range, IMM_Order), midJ * IMM_OrderSize + IMM_ElementCategory));
				}
			}

			if (SwapState) {
				continue;
			}
		}

		return true;
	}

	Map SortIntentiopnalityMapManager(&NullElementSet, &IntentionalityMapManager, SortIntentionalityMapManagerFunction);

	bool FstreamStructIntentionalityMapManagerFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalityMapManager_Struct;
		using namespace IntentionalityMapManager_TypeName;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element StringElement;
		NewStringFunction(EmptyElement, StringElement);

		unsigned int End;

		GetFstreamElement(Domain) >> End;

		GetUIntElement(GetEleOrder(GetEleOrder(Range, IMM_Parameter), IMM_End)) = End;

		GetUIntElement(UIntElement) = End * IMM_OrderSize;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, IMM_Order));

		unsigned int midI;
		for (midI = 0; midI < End; midI++) {
			GetFstreamElement(Domain) >> GetStringElement(StringElement);

			StringToStreamFunction(StringElement, GetEleOrder(GetEleOrder(Range, IMM_Order), midI * IMM_OrderSize + IMM_Information));

			GetFstreamElement(Domain) >> GetStringElement(StringElement);

			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, IMM_Order), midI * IMM_OrderSize + IMM_ElementCategory));
			if (GetStringElement(StringElement) == Element_TypeName) {
				GetUIntElement(GetEleOrder(GetEleOrder(Range, IMM_Order), midI * IMM_OrderSize + IMM_ElementCategory)) = Element_Type;
			}
			else if (GetStringElement(StringElement) == Set_TypeName) {
				GetUIntElement(GetEleOrder(GetEleOrder(Range, IMM_Order), midI * IMM_OrderSize + IMM_ElementCategory)) = Set_Type;
			}
			else if (GetStringElement(StringElement) == Map_TypeName) {
				GetUIntElement(GetEleOrder(GetEleOrder(Range, IMM_Order), midI * IMM_OrderSize + IMM_ElementCategory)) = Map_Type;
			}
			else {
				Element ExcElement;
				throw ExcElement;
			}

			GetFstreamElement(Domain) >> GetStringElement(StringElement);
		}

		SortIntentionalityMapManagerFunction(EmptyElement, Range);

		ReleaseStringFunction(EmptyElement, StringElement);

		return true;
	}

	Map FstreamStructIntentionalityMapManager(&FstreamSet, &IntentionalityMapManager, FstreamStructIntentionalityMapManagerFunction);

	bool ReleaseIntentionalityMapManagerFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalityMapManager_Struct;

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, IMM_Parameter), IMM_End));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, IMM_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseIntentionalityMapManagers(&NullElementSet, &IntentionalityMapManager, ReleaseIntentionalityMapManagerFunction);

	bool DllElementManagerTest(Element& Ele, Set& S)
	{
		using namespace DllElementManager_Struct;

		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 4) {
				return true;
			}
		}

		return false;
	}

	Set DllElementManager(EmptyElement, DllElementManagerTest);

	bool NewDllElementManagerFunction(Element& Domain, Element& Range)
	{
		using namespace DllElementManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 4;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 1;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, DEM_Parameter));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, DEM_Parameter), DEM_End));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, DEM_Parameter), DEM_End)) = 0;

		return true;
	}

	Map NewDllElementManager(&NullElementSet, &NullElementSet, NewDllElementManagerFunction);

	bool SetDllElementManagerSuperIndexFunction(Element& Domain, Element& Range)
	{
		using namespace DllElementManager_Struct;

		if (!NullElementSetTest(GetEleOrder(Range, DEM_SuperIndex), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, DEM_SuperIndex) &= Domain;

		return true;
	}

	Map SetDllElementManagerSuperIndex(&SuperIndexSet, &DllElementManager, SetDllElementManagerSuperIndexFunction);

	bool ReadDllElementManagerSuperIndexFunction(Element& Domain, Element& Range)
	{
		using namespace DllElementManager_Struct;

		Range |= GetEleOrder(Range, DEM_SuperIndex);

		return true;
	}

	Map ReadDllElementManagerSuperIndex(&DllElementManager, &NullElementSet, ReadDllElementManagerSuperIndexFunction);

	bool SetDllElementManagerDllFunction(Element& Domain, Element& Range)
	{
		using namespace DllElementManager_Struct;

		if (!NullElementSetTest(GetEleOrder(Range, DEM_Dll), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, DEM_Dll) &= Domain;

		return true;
	}

	Map SetDllElementManagerDll(&UniversalSet, &DllElementManager, SetDllElementManagerDllFunction);

	bool GetDllElementManagerDllFunction(Element& Domain, Element& Range)
	{
		using namespace DllElementManager_Struct;

		Range &= GetEleOrder(Domain, DEM_Dll);

		return true;
	}

	Map GetDllElementManagerDll(&DllElementManager, &NullElementSet, GetDllElementManagerDllFunction);

	bool SelectDllElementManagerFunction(Element& Domain, Element& Range)
	{
		using namespace DllElementManager_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int OrderEnd = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), DEM_Parameter), DEM_End));
		unsigned int Start, End;
		unsigned int MidAddress;

		Start = 0;
		End = OrderEnd;

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);

		while (1) {
			if (Start >= End) {
				break;
			}

			MidAddress = (Start + End) / 2;
			
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), DEM_Order), MidAddress * DEM_OrderSize + DEM_Information);

			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				GetUIntElement(Range) = MidAddress;
				return true;
			}

			StreamLexicographicalOrderBeforeFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				End = MidAddress;
				continue;
			}
			else {
				Start = MidAddress + 1;
				continue;
			}
		}

		GetUIntElement(Range) = UINT_MAX;

		return true;
	}

	Map SelectDllElementManager(&OrderedPairSet, &UIntSet, SelectDllElementManagerFunction);

	bool ReadDllElementManagerElementFunction(Element& Domain, Element& Range)
	{
		using namespace DllElementManager_Struct;

		if (GetUIntElement(GetEleOrder(Domain, 0)) >= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), DEM_Parameter), DEM_End))) {
			Element ExcElement;
			throw ExcElement;
		}

		Range |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), DEM_Order), GetUIntElement(GetEleOrder(Domain, 0)) * DEM_OrderSize + DEM_Element);

		return true;
	}

	Map ReadDllElementManagerElement(&OrderedPairSet, &NullElementSet, ReadDllElementManagerElementFunction);

	bool ReleaseDllElementManagerFunction(Element& Domain, Element& Range)
	{
		using namespace DllElementManager_Struct;

		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(Range, DEM_Parameter), DEM_End)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, DEM_Order), midI * DEM_OrderSize + DEM_Information));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, DEM_Order));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, DEM_Parameter), DEM_End));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, DEM_Parameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseDllElementManager(&NullElementSet, &DllElementManager, ReleaseDllElementManagerFunction);
}