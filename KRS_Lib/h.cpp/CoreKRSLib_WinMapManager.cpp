#include"CoreKRSLib_WinMapManager.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"I_O/h.cpp/All_I_O.h"

namespace Q_A {
	bool WinDllSetTest(Element& Ele, Set& S)
	{
		if (Ele.Size == sizeof(HMODULE)) {
			return true;
		}

		return false;
	}

	Set WinDllSet(EmptyElement, WinDllSetTest);

	bool NewWinDllFunction(Element& Domain, Element& Range)
	{
		Range.Size = sizeof(HMODULE);
		Range.KeySpace = (char*)new HMODULE;

		if (Range.KeySpace == nullptr) {
			Element ExcElement;
			throw ExcElement;
		}

		return true;
	}

	Map NewWinDll(&NullElementSet, &NullElementSet, NewWinDllFunction);

	bool LoadWinDllFunction(Element& Domain, Element& Range)
	{
		GetWinDllElement(Range) = LoadLibraryA(Domain.KeySpace);

		return true;
	}

	Map LoadWinDll(&WindowsAddress, &WinDllSet, LoadWinDllFunction);

	bool UnloadWinDllFunction(Element& Domain, Element& Range)
	{
		FreeLibrary(GetWinDllElement(Range));

		return true;
	}

	Map UnloadWinDll(&NullElementSet, &WinDllSet, UnloadWinDllFunction);

	bool GetElementFromWinDllFunction(Element& Domain, Element& Range)
	{
		using namespace CoreKRSLibMapManager_TypeName;

		if (GetUIntElement(GetEleOrder(Domain, 1)) == Element_Type) {
			Range.Size = sizeof(Element);
		}
		else if (GetUIntElement(GetEleOrder(Domain, 1)) == Set_Type) {
			Range.Size = sizeof(Set);
		}
		else if (GetUIntElement(GetEleOrder(Domain, 1)) == Map_Type) {
			Range.Size = sizeof(Map);
		}
		else {
			Element ExcElement;
			throw ExcElement;
		}

		if (GetWinDllElement(GetEleOrder(Domain, 2)) == 0) {
			Element ExcElement;
			throw ExcElement;
		}
		else {
			Range.KeySpace = (char*)GetProcAddress(GetWinDllElement(GetEleOrder(Domain, 2)), GetEleOrder(Domain, 0).KeySpace);
		}

		return true;
	}

	Map GetElementFromWinDll(&ElementOrderSet, &NullElementSet, GetElementFromWinDllFunction);

	bool ReleaseWinDllFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseWinDll(&NullElementSet, &WinDllSet, ReleaseWinDllFunction);

	bool DictionariesConstructDllElementManagerFunction(Element& Domain, Element& Range)
	{
		using namespace CoreKRSLibMapManager_Struct;
		using namespace DllElementManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain, IMM_Parameter), IMM_End));

		GetUIntElement(UIntElement) = End * DEM_OrderSize;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, DEM_Order));

		GetUIntElement(GetEleOrder(GetEleOrder(Range, DEM_Parameter), DEM_End)) = End;

		unsigned int midI;
		for (midI = 0; midI < End; midI++) {
			CopyElementFunction(GetEleOrder(GetEleOrder(Domain, IMM_Order), midI * IMM_OrderSize + IMM_Information),
				GetEleOrder(GetEleOrder(Range, DEM_Order), midI * DEM_OrderSize + DEM_Information));

			CopyElementFunction(GetEleOrder(GetEleOrder(Domain, IMM_Order), midI * IMM_OrderSize + IMM_ElementCategory),
				GetEleOrder(GetEleOrder(Range, DEM_Order), midI * DEM_OrderSize + DEM_ElementCategory));

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(Domain, IMM_Order), midI * IMM_OrderSize + IMM_Information);
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(GetEleOrder(Domain, IMM_Order), midI * IMM_OrderSize + IMM_ElementCategory);
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, DEM_Dll);
			GetElementFromWinDllFunction(ParaOrder, GetEleOrder(GetEleOrder(Range, DEM_Order), midI * DEM_OrderSize + DEM_Element));
		}

		return true;
	}

	Map DictionariesConstructDllElementManager(&CoreKRSLibMapManager, &DllElementManager, DictionariesConstructDllElementManagerFunction);
}
