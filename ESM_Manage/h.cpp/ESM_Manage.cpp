#include"ESM_Manage.h"

namespace Q_A {
	bool SetPairTest(Element& Ele, Set& S)
	{
		if (OrderedPairTest(Ele,OrderedPairSet)) {
			if (GetEleOrder(Ele, 0).Size == sizeof(Set) &&
				GetEleOrder(Ele, 1).Size == sizeof(Set)) {
				return true;
			}
		}
		return false;
	}

	Set SetPair(EmptyElement, SetPairTest);

	bool PairInSetPairParameterTest(Element& Ele, Set& S)
	{
		if (OrderedPairTest(Ele, OrderedPairSet)) {
			if (OrderedPairTest(GetEleOrder(Ele, 0), OrderedPairSet) &&
				SetPairTest(GetEleOrder(Ele, 1), SetPair)) {
				return true;
			}
		}
		return false;
	}

	Set PairInSetPairParameter(EmptyElement, PairInSetPairParameterTest);

	bool PairInSetPairTestFunction(Element& Domain, Element& Range)
	{
		GetBoolElement(Range) =
			GetSetElement(GetEleOrder(GetEleOrder(Domain, 1), 0)).TestFunction(GetEleOrder(GetEleOrder(Domain, 0), 0), GetSetElement(GetEleOrder(GetEleOrder(Domain, 1), 0))) &&
			GetSetElement(GetEleOrder(GetEleOrder(Domain, 1), 1)).TestFunction(GetEleOrder(GetEleOrder(Domain, 0), 1), GetSetElement(GetEleOrder(GetEleOrder(Domain, 1), 1)));
		return true;
	}

	Map PairInSetPairTest(&PairInSetPairParameter, &BoolSet, PairInSetPairTestFunction);

	bool ESMManageOrderTest(Element& Ele, Set& S)
	{
		if (Ele.Size == sizeof(Element) * 3) {
			return ElementOrderSetTest(GetEleOrder(Ele, 0), ElementOrderSet) &&
				ElementOrderSetTest(GetEleOrder(Ele, 1), ElementOrderSet) &&
				ElementOrderSetTest(GetEleOrder(Ele, 2), ElementOrderSet);
		}
		return false;
	}

	Set ESMManageOrder(EmptyElement, ESMManageOrderTest);

	bool NewESMManageOrderByHeadFunction(Element& Domain, Element& Range)
	{
		unsigned int Step = 8;

		char GetChar = 0;
		unsigned int Statues = 1;

		unsigned int ElementNumber = 0;
		unsigned int SetNumber = 0;
		unsigned int MapNumber = 0;
		std::string* ElementString = new std::string[0];
		std::string* SetString = new std::string[0];
		std::string* MapString = new std::string[0];

		std::string midString = "";
		std::string* midStringOrder;

		std::fstream HeadFile(Domain.KeySpace);
		if (!HeadFile.is_open()) {
			return false;
		}

		HeadFile.seekg(0);

		while (!HeadFile.eof()) {
			HeadFile.read(&GetChar, 1);
			switch (GetChar) {
			case ' ':
			case '\t':
			case '\n':
				switch (Statues) {
				case 14:
					Statues = 15;
					midString = "";
					break;
				case 18:
					Statues = 19;
					midString = "";
					break;
				case 22:
					Statues == 23;
					midString = "";
					break;
				case 15:
				case 19:
				case 23:
					break;
				default:
					Statues = 1;
					break;
				}
			case ';':
				switch (Statues) {
				case 24:
					if (ElementNumber % Step == 0) {
						midStringOrder = new std::string[ElementNumber + Step];
						for (unsigned int midI = 0; midI < ElementNumber; midI++) {
							midStringOrder[midI] = ElementString[midI];
						}
						midStringOrder[ElementNumber] = midString;
						delete[] ElementString;
						ElementString = midStringOrder;
						ElementNumber++;
					}
					else {
						ElementString[ElementNumber++] = midString;
					}
					break;
				case 25:
					if (SetNumber % Step == 0) {
						midStringOrder = new std::string[SetNumber + Step];
						for (unsigned int midI = 0; midI < SetNumber; midI++){
							midStringOrder[midI] = SetString[midI];
						}
						midStringOrder[SetNumber] = midString;
						delete[] SetString;
						SetString = midStringOrder;
						SetNumber++;
					}
					else {
						SetString[SetNumber++] = midString;
					}
					break;
				case 26:
					if (MapNumber % Step == 0) {
						midStringOrder = new std::string[MapNumber + Step];
						for (unsigned int midI = 0; midI < MapNumber; midI++) {
							midStringOrder[midI] = MapString[midI];
						}
						midStringOrder[MapNumber] = midString;
						delete[] MapString;
						MapString = midStringOrder;
						MapNumber++;
					}
					else {
						MapString[MapNumber++] = midString;
					}
					break;
				}
				break;
			case 'e':
				Statues = (Statues == 1) * 2
						+ (Statues == 9) * 10
						+ (Statues == 11) * 12
						+ (Statues == 16) * 17;
				break;
			case 'x':
				Statues = (Statues == 2) * 3;
				break;
			case 't':
				Statues = (Statues == 3) * 4
						+ (Statues == 13) * 14
						+ (Statues == 17) * 18;
				break;
			case 'r':
				Statues = (Statues == 4) * 5;
				break;
			case 'n':
				Statues = (Statues == 5) * 6
						+ (Statues == 12) * 13;
				break;
			case 'E':
				Statues = (Statues == 7) * 8;
				break;
			case 'l':
				Statues = (Statues == 8) * 9;
				break;
			case 'm':
				Statues = (Statues == 10) * 11;
				break;
			case 'S':
				Statues = (Statues == 7) * 16;
				break;
			case 'M':
				Statues = (Statues == 7) * 20;
				break;
			case 'a':
				Statues = (Statues == 20) * 21;
				break;
			case 'p':
				Statues = (Statues == 21) * 22;
				break;
			default:
				switch (Statues) {
				case 15:
					Statues = 24;
				case 19:
					Statues = 25;
				case 23:
					Statues = 26;
				case 24:
				case 25:
				case 26:
					midString += GetChar;
					break;
				}
				break;
			}
		}

		HeadFile.close();

		std::fstream CppFile(Range.KeySpace);
		Statues = 0;

		unsigned int LeftDelimiterStackNumber = 0;
		unsigned int LastFunctionShift = 0;

		while (!CppFile.eof()) {
			CppFile.read(&GetChar, 1);
			switch (GetChar) {
			case ' ':
			case '\n':
			case '\t':
				Statues = (Statues == 0) * 1
						+ (Statues == 5) * 6;
				break;
			case 'b':
				Statues = (Statues == 1 && LeftDelimiterStackNumber == 1) * 2;
				break;
			case 'o':
				Statues = (Statues == 2) * 3
						+ (Statues == 3) * 4;
				break;
			case 'l':
				Statues = (Statues == 4) * 5;
				break;
			case '{':
				if (LeftDelimiterStackNumber == 1) {
					LastFunctionShift = CppFile.tellg();
				}
				LeftDelimiterStackNumber++;
				break;
			case '}':
				LeftDelimiterStackNumber--;
				break;
			}
		}

		CppFile.seekp(LastFunctionShift);

		return false;
	}

	Map NewESMManageOrderByHead(&WindowsAddress, &WindowsAddress, NewESMManageOrderByHeadFunction);
}
