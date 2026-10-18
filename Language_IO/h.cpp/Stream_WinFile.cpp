#include"Stream_WinFile.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"I_O/h.cpp/All_I_O.h"
#include"Language/h.cpp/Stream_Base.h"

namespace Q_A {
	bool WinFileGetUIntFunction(Element& Domain, Element& Range)
	{
		GetFstreamElement(Domain) >> GetUIntElement(Range);
		return true;
	}

	Map WinFileGetUInt(&FstreamSet, &UIntSet, WinFileGetUIntFunction);

	bool WinFilePutUIntFunction(Element& Domain, Element& Range)
	{
		GetFstreamElement(Range) << GetUIntElement(Domain);
		return true;
	}

	Map WinFilePutUInt(&UIntSet, &FstreamSet, WinFilePutUIntFunction);

	bool WinFileGetStringFunction(Element& Domain, Element& Range)
	{
		GetFstreamElement(Domain) >> GetStringElement(Range);
		return true;
	}

	Map WinFileGetString(&FstreamSet, &StringSet, WinFileGetStringFunction);

	bool WinFilePutStringFunction(Element& Domain, Element& Range)
	{
		GetFstreamElement(Range) << GetStringElement(Domain);
		return true;
	}

	Map WinFilePutString(&StreamSet, &FstreamSet, WinFilePutStringFunction);

	bool WinFilePutLineFunction(Element& Domain, Element& Range)
	{
		GetFstreamElement(Range) << '\n';
		return true;
	}

	Map WinFilePutLine(&NullElementSet, &FstreamSet, WinFilePutLineFunction);

	bool WinFilePutSpaceFunction(Element& Domain, Element& Range)
	{
		GetFstreamElement(Range) << ' ';
		return true;
	}

	Map WinFilePutSpace(&NullElementSet, &FstreamSet, WinFilePutSpaceFunction);

	bool WinFileGetAllStringFunction(Element& Domain, Element& Range)
	{
		Element midUInt(sizeof(unsigned int), new char[sizeof(unsigned int)]);
		WinFileGetUIntFunction(Domain, midUInt);
		UIntNewElementOrderFunction(midUInt, Range);
		for (unsigned int midI = 0; midI < GetUIntElement(midUInt); midI++) {
			NewStringFunction(EmptyElement, GetEleOrder(Range, midI));
			WinFileGetStringFunction(Domain, GetEleOrder(Range, midI));
		}
		return true;
	}

	Map WinFileGetAllString(&FstreamSet, &NullElementSet, WinFileGetAllStringFunction);

	bool WinFilePutAllStringFunction(Element& Domain, Element& Range)
	{
		Element midUInt(sizeof(unsigned int), new char[sizeof(unsigned int)]);
		GetUIntElement(midUInt) = Domain.Size / sizeof(Element);
		for (unsigned int midI = 0; midI < GetUIntElement(midUInt); midI++) {
			WinFilePutStringFunction(GetEleOrder(Domain, midI), Range);
			WinFilePutLineFunction(EmptyElement, Range);
		}
		return true;
	}

	Map WinFilePutAllString(&ElementOrderSet, &FstreamSet, WinFilePutAllStringFunction);
}