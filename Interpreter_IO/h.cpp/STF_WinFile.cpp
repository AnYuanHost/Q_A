#include"STF_WinFile.h"

#include"Language_IO/h.cpp/Stream_WinFile.h"
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"I_O/h.cpp/All_I_O.h"

namespace Q_A {
	bool WinFileGetStandedTernaryFormFunction(Element& Domain, Element& Range)
	{
		Range.Size = sizeof(Element) * 3;
		Range.KeySpace = new char[Range.Size];
		if (Range.KeySpace == nullptr) {
			return false;
		}
		WinFileGetStringFunction(Domain, GetEleOrder(Range, 0));
		WinFileGetStringFunction(Domain, GetEleOrder(Range, 1));
		WinFileGetStringFunction(Domain, GetEleOrder(Range, 2));

#ifdef _DEBUG
		Element* EleTest1 = &GetEleOrder(Range, 0);
		Element* EleTest2 = &GetEleOrder(Range, 1);
		Element* EleTest3 = &GetEleOrder(Range, 2);
#endif
		return true;
	}

	Map WinFileGetStandedTernaryForm(&FstreamSet, &NullElementSet, WinFileGetStandedTernaryFormFunction);

	bool WinFilePutStandedTernaryFormFunction(Element& Domain, Element& Range)
	{
		WinFilePutStringFunction(GetEleOrder(Domain, 0), Range);
		WinFilePutSpaceFunction(EmptyElement, Range);
		WinFilePutStringFunction(GetEleOrder(Domain, 1), Range);
		WinFilePutSpaceFunction(EmptyElement, Range);
		WinFilePutStringFunction(GetEleOrder(Domain, 2), Range);
		WinFilePutLineFunction(EmptyElement, Range);
		return true;
	}

	Map WinFilePutStandedTernaryForm(&UniversalSet, &FstreamSet, WinFilePutStandedTernaryFormFunction);

	bool WinFileGetSTFOrderFunction(Element& Domain, Element& Range)
	{
		Element UIntElement(sizeof(unsigned int), new char[sizeof(unsigned int)]);
		WinFileGetUIntFunction(Domain, UIntElement);
		Range.Size = sizeof(Element) * GetUIntElement(UIntElement);
		Range.KeySpace = new char[Range.Size];
		for (unsigned int midI = 0; midI < GetUIntElement(UIntElement); midI++) {
			WinFileGetStandedTernaryFormFunction(Domain, GetEleOrder(Range, midI));
		}
		return false;
	}

	Map WinFileGetSTFOrder(&FstreamSet, &NullElementSet, WinFileGetSTFOrderFunction);

	bool WinFilePutSTFOrderFunction(Element& Domain, Element& Range)
	{
		Element UIntElement(sizeof(unsigned int), new char[sizeof(unsigned int)]);
		GetUIntElement(UIntElement) = Domain.Size / sizeof(Element);
		WinFilePutUIntFunction(UIntElement, Range);
		WinFilePutLineFunction(EmptyElement, Range);
		for (unsigned int midI = 0; midI < GetUIntElement(UIntElement); midI++) {
			WinFilePutStandedTernaryFormFunction(GetEleOrder(Domain, midI), Range);
		}
		return true;
	}

	Map WinFilePutSTFOrder(&ElementOrderSet, &FstreamSet, WinFilePutSTFOrderFunction);
}