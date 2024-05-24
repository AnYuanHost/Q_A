#include"WinFile.h"

namespace Q_A {
	bool FstreamSetTest(Element& Ele, Set& S)
	{
		return Ele.Size == sizeof(std::fstream);
	}

	Set FstreamSet(EmptyElement, FstreamSetTest);

	bool WindowsAddressTest(Element& Ele, Set& S)
	{
		return PathFileExistsA(Ele.KeySpace);
	}

	Set WindowsAddress(EmptyElement, WindowsAddressTest);

	bool NewFstreamFunction(Element& Domain, Element& Range)
	{
		std::fstream* midFstream = new std::fstream;
		if (midFstream == nullptr) {
			return false;
		}
		Range.Size = sizeof(std::fstream);
		Range.KeySpace = (char*)midFstream;
		return true;
	}

	Map NewFstream(&NullElementSet, &NullElementSet, NewFstreamFunction);

	bool OpenFstreamFunction(Element& Domain, Element& Range)
	{
		GetFstreamElement(Range).open(Domain.KeySpace);
		if (GetFstreamElement(Range).is_open()) {
			return true;
		}
		else {
			return false;
		}
	}

	Map OpenFstream(&WindowsAddress, &FstreamSet, OpenFstreamFunction);

	bool OpenFstreamParameterPairTest(Element& Ele, Set& S)
	{
		if (OrderedPairTest(Ele, OrderedPairSet)) {
			if (WindowsAddressTest(GetEleOrder(Ele, 0), WindowsAddress) &&
				UIntSetTest(GetEleOrder(Ele, 1), UIntSet)) {
				return true;
			}
		}
		return false;
	}

	Set OpenFstreamParameterPair(EmptyElement, OpenFstreamParameterPairTest);

	bool OpenFstreamByParaFunction(Element& Domain, Element& Range)
	{
		GetFstreamElement(Range).open(GetEleOrder(Domain, 0).KeySpace, GetUIntElement(GetEleOrder(Domain, 1)));
		return GetFstreamElement(Range).is_open();
	}

	Map OpenFstreamByPara(&OpenFstreamParameterPair, &FstreamSet, OpenFstreamByParaFunction);

	bool CloseFstreamFunction(Element& Domain, Element& Range)
	{
		if (GetFstreamElement(Range).is_open()) {
			GetFstreamElement(Range).close();
		}
		return true;
	}

	Map CloseFstream(&NullElementSet, &FstreamSet, CloseFstreamFunction);

	bool GetCharFromFstreamFunction(Element& Domain, Element& Range)
	{
		GetFstreamElement(Domain).read(Range.KeySpace, sizeof(char));
		return true;
	}

	Map GetCharFromFstream(&FstreamSet, &CharSet, GetCharFromFstreamFunction);

	bool PutCharToFstreamFunction(Element& Domain, Element& Range)
	{
		GetFstreamElement(Range).write(Domain.KeySpace, sizeof(char));
		return true;
	}

	Map PutCharToFstream(&CharSet, &FstreamSet, PutCharToFstreamFunction);

	bool GetStreamFromFstreamFunction(Element& Domain, Element& Range)
	{
		GetFstreamElement(Domain).read(Range.KeySpace, Range.Size);
		return true;
	}

	Map GetStreamFromFstream(&FstreamSet, &UniversalSet, GetStreamFromFstreamFunction);

	bool PutStreamToFstreamFunction(Element& Domain, Element& Range)
	{
		GetFstreamElement(Range).write(Domain.KeySpace, Domain.Size);
		return true;
	}

	Map PutStreamToFstream(&UniversalSet, &FstreamSet, PutStreamToFstreamFunction);

	bool SetFstreamSeekPFunction(Element& Domain, Element& Range)
	{
		GetFstreamElement(Range).seekp(GetUIntElement(Domain), SEEK_SET);
		return true;
	}

	Map SetFstreamSeekP(&UIntSet, &FstreamSet, SetFstreamSeekPFunction);

	bool GetFstreamSeekPFunction(Element& Domain, Element& Range)
	{
		GetUIntElement(Range) = GetFstreamElement(Domain).tellp();
		return true;
	}

	Map GetFstreamSeekP(&FstreamSet, &UIntSet, GetFstreamSeekPFunction);

	bool SetFstreamSeekGFunction(Element& Domain, Element& Range)
	{
		GetFstreamElement(Range).seekg(GetUIntElement(Domain));
		return true;
	}

	Map SetFstreamSeekG(&UIntSet, &FstreamSet, SetFstreamSeekGFunction);

	bool GetFstreamSeekGFunction(Element& Domain, Element& Range)
	{
		GetUIntElement(Range) = GetFstreamElement(Domain).tellg();
		return false;
	}

	Map GetFstreamSeekG(&FstreamSet, &UIntSet, GetFstreamSeekGFunction);

	bool GetElementFromFstreamFunction(Element& Domain, Element& Range)
	{
		GetFstreamElement(Domain).read((char*)&Range.Size, sizeof(unsigned int));
		Range.KeySpace = new char[Range.Size];
		if (Range.KeySpace == nullptr) {
			return false;
		}
		GetFstreamElement(Domain).read(Range.KeySpace, Range.Size);
		return true;
	}

	Map GetElementFromFstream(&FstreamSet, &NullElementSet, GetElementFromFstreamFunction);

	bool PutElementToFstreamFunction(Element& Domain, Element& Range)
	{
		GetFstreamElement(Range).write(Range.KeySpace, Range.Size);
		return true;
	}

	Map PutElementToFstream(&UniversalSet, &FstreamSet, PutElementToFstreamFunction);

	bool ClearFstreamFunction(Element& Domain, Element& Range)
	{
		std::fstream CloseFstream(Range.KeySpace, std::ios::out | std::ios::trunc);
		CloseFstream.close();
		return true;
	}

	Map ClearFstream(&NullElementSet, &WindowsAddress, ClearFstreamFunction);

	bool NewBaseFileAddressElementFunction(Element& Domain, Element& Range)
	{
		Range.Size = 27;
		Range.KeySpace = new char[27];
		char midString[] = "../../Txt/WinFileBase.txt";
		for (unsigned int midI = 0; midI < 27; midI++) {
			Range.KeySpace[midI] = midString[midI];
		}
		return true;
	}

	Map NewBaseFileAddressElement(&NullElementSet, &NullElementSet, NewBaseFileAddressElementFunction);

}