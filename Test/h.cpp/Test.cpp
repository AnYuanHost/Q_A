#include"Test.h"

#if (Test_Index == 1)

int Test_ESM_Manage()
{

	unsigned int midI, LibNumber, midJ;

	std::fstream In("..\\..\\Txt\\ESM_LibManage\\ESM_Manage.txt", std::ios::in);
	std::fstream OutTable("..\\..\\Txt\\ESM_LibManage\\ESM_Table.txt", std::ios::out | std::ios::trunc);
	std::fstream OutName("..\\..\\Txt\\ESM_LibManage\\ESM_Name.txt", std::ios::out | std::ios::trunc);
	if (!In.is_open()) {
		return -1;
	}
	if (!OutTable.is_open()) {
		return -2;
	}
	if (!OutName.is_open()) {
		return -3;
	}

	std::string midString;
	char* Name;
	char* Type;
	char ElementType[] = "Element";
	char SetType[] = "Set";
	char MapType[] = "Map";
	midI = 0;

	In >> LibNumber;

	Element UIntElement;
	NewUIntElementFunction(EmptyElement, UIntElement);

	GetUIntElement(UIntElement) = LibNumber << 1;
	Element EleOrder;
	UIntNewElementOrderFunction(UIntElement, EleOrder);
	Element FileElement;
	Element OrderPair;
	NewOrderedPairFunction(EmptyElement, OrderPair);
	Element BoolElement;
	NewBoolElementFunction(EmptyElement, BoolElement);

	Element String;
	NewStringFunction(EmptyElement, String);

	FileElement.KeySpace = (char*)&In;

	for (midI = 0; midI < LibNumber; midI++) {
		WinFileGetStringFunction(FileElement, String);
		StringToStreamFunction(String, GetEleOrder(EleOrder, midI << 1));
		WinFileGetStringFunction(FileElement, String);
		StringToStreamFunction(String, GetEleOrder(EleOrder, (midI << 1) | 0x1));
		In >> midString;
		for (midJ = midI; midJ != 0; midJ--) {
			GetEleOrder(OrderPair, 0) |= GetEleOrder(EleOrder, midJ << 1);
			GetEleOrder(OrderPair, 1) |= GetEleOrder(EleOrder, (midJ - 1) << 1);
			StreamLexicographicalOrderBeforeFunction(OrderPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				SwapElementFunction(GetEleOrder(EleOrder, midJ << 1), GetEleOrder(EleOrder, (midJ - 1) << 1));
				SwapElementFunction(GetEleOrder(EleOrder, (midJ << 1) + 1), GetEleOrder(EleOrder, ((midJ - 1) << 1) + 1));
			}
			else {
				break;
			}
		}
	}

	for(midI = 0;midI < LibNumber;midI++) {
		Type = GetEleOrder(EleOrder, (midI << 1) + 1).KeySpace;
		Name = GetEleOrder(EleOrder, midI << 1).KeySpace;
		if (strcmp(Type,"Element") == 0) {
			OutTable << "GetEleOrder(ESM_Lib_Manage, " << midI << ").Size =	/*       */ElementSize; \nGetEleOrder(ESM_Lib_Manage, " << midI << ").KeySpace = (char*)&" << Name << "; \n";
		}
		else if (strcmp(Type, "Set") == 0) {
			OutTable << "GetEleOrder(ESM_Lib_Manage, " << midI << ").Size =	/*       */SetSize; \nGetEleOrder(ESM_Lib_Manage, " << midI << ").KeySpace = (char*)&" << Name << "; \n";
		}
		else if (strcmp(Type, "Map") == 0) {
			OutTable << "GetEleOrder(ESM_Lib_Manage, " << midI << ").Size =	/*       */MapSize; \nGetEleOrder(ESM_Lib_Manage, " << midI << ").KeySpace = (char*)&" << Name << "; \n";
		}
		else {
			return false;
		}
		OutName << "GetUIntElement(UIntElement) = " << GetEleOrder(EleOrder, midI << 1).Size << ";\n";
		OutName << "ResizeElementFunction(UIntElement, GetEleOrder(ESM_Lib_NameOrder, " << midI << "));\n";
		OutName << "memcpy_s(GetEleOrder(ESM_Lib_NameOrder, " << midI << ").KeySpace, " << GetEleOrder(EleOrder, midI << 1).Size << ", (char*)\"" << Name << "\", " << GetEleOrder(EleOrder, midI << 1).Size << ");\n";
	}
	OutTable.close();
	OutName.close();
	In.close();

	ReleaseStringFunction(EmptyElement, String);
	return 0;
}

#elif(Test_Index == 2)

int Test_ElementEnvironment_Expression()
{
	Element TestScoreTree;

	try {
		Code_Test::EleEnvTotalTestFunction(EmptyElement, TestScoreTree);
	}
	catch (Element& ExceptionTree) {
		ReleaseElementFunction(EmptyElement, ExceptionTree);
	}

	return 0;
}

#elif(Test_Index == 3)

int Test_LexOrder_Expression() {
	Element TestScoreTree;

	try {
		Code_Test::LexOrderEESTotalTestFunction(EmptyElement, TestScoreTree);
	}
	catch (Element& ExceptionTree) {
		ReleaseElementFunction(EmptyElement, ExceptionTree);
	}

	return 0;
}

#elif(Test_Index == 4)

int Test_Expression()
{
	Element TestScoreTree;

	try {
		//Code_Test::SuperIndexSubEESMainTestFunction(EmptyElement, TestScoreTree);

		//Code_Test::KRSPollingDrivenZeroTotalTestFunction(EmptyElement, TestScoreTree);
		//Code_Test::ZeroPollingDrivenZeroTotalTestFunction(EmptyElement, TestScoreTree);

		Code_Test::MainCMDTestFunction(EmptyElement, TestScoreTree);
	}
	catch (Element& ExceptionTree) {
		ReleaseElementFunction(EmptyElement, ExceptionTree);
	}

	return 0;
}

#else

int Test_Default()
{
	system("Lex.exe"); 

	return 0;
}

#endif

int Test()
{
#if (Test_Index == 1)
	return Test_ESM_Manage();
#elif (Test_Index == 2)
	return Test_ElementEnvironment_Expression();
#elif (Test_Index == 3)
	return Test_LexOrder_Expression();
#elif (Test_Index == 4)
	return Test_Expression();
#elif (Test_Index == 5)
	return Test_Show();
#else
	return Test_Default();
#endif

}