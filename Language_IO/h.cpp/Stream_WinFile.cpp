#include"Stream_WinFile.h"

namespace Q_A {
	bool WinFileGetUIntFunction(Element& Domain, Element& Range)
	{
		GetFstreamElement(Domain) >> GetUIntElement(Domain);
		return true;
	}

	Map WinFileGetUInt(&FstreamSet, &UIntSet, WinFileGetUIntFunction);

	bool WinFilePutUIntFunction(Element& Domain, Element& Range)
	{
		GetFstreamElement(Range) << GetUIntElement(Domain);
		return true;
	}

	Map WinFIlePutUInt(&UIntSet, &FstreamSet, WinFilePutUIntFunction);

	bool WinFileGetStringFunction(Element& Domain, Element& Range)
	{
		std::string Key;
		GetFstreamElement(Domain) >> Key;
		Range.Size = Key.size() + 1;
		Range.KeySpace = new char[Range.Size];
		strcpy_s(Range.KeySpace, Range.Size, Key.c_str());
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
}