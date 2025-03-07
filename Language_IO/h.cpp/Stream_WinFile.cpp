#include"Stream_WinFile.h"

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
		std::string Key;
		GetFstreamElement(Domain) >> Key;
		Range.Size = Key.size() + 1;
		Range.KeySpace = new char[Range.Size];
		memcpy_s(Range.KeySpace, Range.Size,
			Key.c_str(), Range.Size);
		return false;
	}

	Map WinFileGetString(&FstreamSet, &NullElementSet, WinFilePutStringFunction);

	bool WinFilePutStringFunction(Element& Domain, Element& Range)
	{
		GetFstreamElement(Range) << Domain.KeySpace;
		return false;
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