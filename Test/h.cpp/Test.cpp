#include"Test.h"

#if (Test_Index == 1)
int Test_K_Means()
{
	Element K_MeansOrder(sizeof(Element) * 4, new char[sizeof(Element) * 4]);
	memset(K_MeansOrder.KeySpace, 0, sizeof(Element) * 4);

	GetEleOrder(K_MeansOrder, 0) = Element(sizeof(unsigned int), (char*)new unsigned int[1]);
	GetUIntElement(GetEleOrder(K_MeansOrder, 0)) = 3;

	Element DataSize(sizeof(unsigned int) * 2, (char*)new unsigned int[2]);
	GetUIntOrder(DataSize, 0) = 8;
	GetUIntOrder(DataSize, 1) = 2;

	NewDoubleMatrixFunction(DataSize, GetEleOrder(K_MeansOrder, 3));

	ReleaseElementFun(EmptyElement, DataSize);

	double X_Key[] = { 1,2,1,2,4,5,4,5 };
	double Y_Key[] = { 1,1,2,2,3,3,4,4 };

	double* Data = (double*)(GetEleOrder(K_MeansOrder, 3).KeySpace + sizeof(unsigned int) * 2);

	for (unsigned int midI = 0; midI < 8; midI++) {
		Data[midI * 2] = X_Key[midI];
		Data[midI * 2 + 1] = Y_Key[midI];
	}

	Element EndStatus(sizeof(bool), (char*)new bool[1]);

	GetBoolElement(EndStatus) = false;

	K_MeansRandomMeansFunction(EmptyElement, K_MeansOrder);
	double* Means = (double*)(GetEleOrder(K_MeansOrder, 1).KeySpace + sizeof(unsigned int) * 2);

	while (!GetBoolElement(EndStatus)) {
		K_MeansGetNewMeansGeneralFunction(EmptyElement, K_MeansOrder);
		K_MeansGetNewMeansPointFunction(K_MeansOrder, EndStatus);
	}

	ReleaseElementFun(EmptyElement, EndStatus);
	ReleaseK_MeansOrderFunction(EmptyElement, K_MeansOrder);

	return 0;
}

#elif (Test_Index == 2)

int Test_ESM_Manage()
{

	unsigned int midI, LibNumber, midJ;

	std::fstream In("..\\Txt\\ESM_LibManage\\ESM_Manage.txt");
	std::fstream OutTable("..\\Txt\\ESM_LibManage\\ESM_Table.txt");
	std::fstream OutName("..\\Txt\\ESM_LibManage\\ESM_Name.txt");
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

	Element EleOrder(sizeof(Element) * 2 * LibNumber, new char[sizeof(Element) * 2 * LibNumber]);
	Element FileElement;
	Element OrderPair(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
	Element BoolElement(sizeof(bool), new char[sizeof(bool)]);
	FileElement.KeySpace = (char*)&In;

	for (midI = 0; midI < LibNumber; midI++) {
		WinFileGetStringFunction(FileElement, GetEleOrder(EleOrder, midI << 1));
		WinFileGetStringFunction(FileElement, GetEleOrder(EleOrder, (midI << 1) + 1));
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
		OutName << "GetEleOrder(ESM_Lib_NameOrder, " << midI << ").Size = /*      */" << GetEleOrder(EleOrder,midI << 1).Size << ";\n";
		OutName << "GetEleOrder(ESM_Lib_NameOrder, " << midI << ").KeySpace = new char[" << GetEleOrder(EleOrder, midI << 1).Size << "];\n";
		OutName << "if (GetEleOrder(ESM_Lib_NameOrder, " << midI << ").KeySpace == nullptr) {\n\treturn false;\n}\n";
		OutName << "strcpy_s(GetEleOrder(ESM_Lib_NameOrder, " << midI << ").KeySpace, " << GetEleOrder(EleOrder, midI << 1).Size << ", (char*)\"" << Name << "\");\n";
	}
	OutTable.close();
	OutName.close();
	In.close();
	return 0;
}

#elif(Test_Index == 3)

int Test_ElementEnvironment_Expression()
{
	NewESMLibOrderFunction(EmptyElement, EmptyElement);
	NewESMLibNameOrderFunction(EmptyElement, EmptyElement);
	NewLexOrderEESFunction(EmptyElement, EmptyElement);

	if (!EEOrderTreeRootInitializeFunction(EmptyElement, EmptyElement)) {
		return 1;
	}

	Element SubEESName;
	Element SuperIndex;
	Element SubEES;
	Element ElementParameter(sizeof(Element) * 3, new char[sizeof(Element) * 3]);
	Element UIntElement(sizeof(unsigned int), new char[sizeof(unsigned int)]);

	SubEESName.Size = 12;
	SubEESName.KeySpace = new char[12];
	strcpy_s(SubEESName.KeySpace,12 , "LexOrderEES");

	ElementNameToSuperIndexRQFunction(SubEESName, SuperIndex);

	NewSubElementEnvironmentSearcherFunction(SuperIndex, SubEES);

	SubElementEnvironmentSearcherToWholeFunction(SubEES, EE_OrderTreeRoot);

	ReleaseElementFunction(EmptyElement, SubEESName);

	Element NExpressionFileName;
	Element NExpressionFile;
	Element NExpression;

	NExpressionFileName.Size = 51;
	NExpressionFileName.KeySpace = new char[51];
	strcpy_s(NExpressionFileName.KeySpace, 51, "../Txt/Test_Txt/Expression_Test/NameExpression.txt");

	Element SExpression;
	Element Expression;

	NewFstreamFunction(EmptyElement, NExpressionFile);
	OpenFstreamFunction(NExpressionFileName, NExpressionFile);

	ReleaseElementFunction(EmptyElement, NExpressionFileName);

	WinFileGetExpressionStreamFunction(NExpressionFile, NExpression);

	GetEleOrder(ElementParameter, 0) |= NExpression;
	GetUIntElement(UIntElement) = 0;
	GetEleOrder(ElementParameter, 1) |= UIntElement;

	ExpressionStreamNodeToSuperIndexNodeFunction(NExpression, SExpression);

	ExpressionSuperIndexNodeToExpressionFunction(SExpression, Expression);

#ifdef _DEBUG
	Element* EleTest1 = &GetEleOrder(Expression, 0);
#endif

	CloseFstreamFunction(EmptyElement, NExpressionFile);

	Element STFFileName;
	STFFileName.Size = 40;
	STFFileName.KeySpace = new char[STFFileName.Size];
	strcpy_s(STFFileName.KeySpace, 40, "../Txt/Test_Txt/Expression_Test/STF.txt");

	Element UIntParameterName;
	UIntParameterName.Size = 18;
	UIntParameterName.KeySpace = new char[UIntParameterName.Size];
	strcpy_s(UIntParameterName.KeySpace, 18,"UIntParameterFile");

	Element UIntParameterFileName;
	UIntParameterFileName.Size = 50;
	UIntParameterFileName.KeySpace = new char[UIntParameterFileName.Size];
	strcpy_s(UIntParameterFileName.KeySpace, 50, "../Txt/Test_Txt/Expression_Test/UIntParameter.txt");

	GetEleOrder(ElementParameter, 0) |= SuperIndex;
	GetEleOrder(ElementParameter, 1) |= UIntParameterName;

	LoginElementIndexInElementEnvironmentFunction(ElementParameter, EE_OrderTreeRoot);
	SortElementEnvironmentNodeFunction(EmptyElement, EE_OrderTreeRoot);

	GetEleOrder(ElementParameter, 0) |= EE_OrderTreeRoot;
	GetEleOrder(ElementParameter, 1) |= SuperIndex;
	GetEleOrder(ElementParameter, 2) |= UIntParameterName;

	SelectElementEnvironmentFunction(ElementParameter, UIntElement);

	GetEleOrder(GetEleOrder(EE_OrderTreeRoot, 0), GetUIntElement(UIntElement)) &= UIntParameterFileName;

	Element STFFile;
	NewFstreamFunction(EmptyElement, STFFile);
	OpenFstreamFunction(STFFileName, STFFile);
	
	Element StringOrder;
	WinFileGetSTFOrderFunction(STFFile, StringOrder);

	Element STFInter;
	NewStandedTernaryFormInterFunction(EmptyElement, STFInter);
	SetStandedTernaryFormEENodeFunction(EE_OrderTreeRoot, STFInter);
	SetStandedTernaryFormSubEESFunction(SuperIndex, STFInter);
	SetStandedTernaryFormEESOrderFunction(StringOrder, STFInter);

	StandedTernaryFormExecuteFunction(EmptyElement, STFInter);

	Element ConstParameterFileName;
	ConstParameterFileName.Size = 56;
	ConstParameterFileName.KeySpace = new char[ConstParameterFileName.Size];
	strcpy_s(ConstParameterFileName.KeySpace, 56, "../Txt/Test_Txt/Expression_Test/ExpressionParameter.txt");
	
	Element ConstParameterFile;
	NewFstreamFunction(EmptyElement, ConstParameterFile);
	OpenFstreamFunction(ConstParameterFileName, ConstParameterFile);

	Element ConstParameterString;
	WinFileGetAllStringFunction(ConstParameterFile, ConstParameterString);

	Element ConstParameterEES;
	StringPairOrderSelectSubEESFunction(ConstParameterString, ConstParameterEES);

	GetEleOrder(ElementParameter, 0) |= EE_OrderTreeRoot;
	GetEleOrder(ElementParameter, 1) |= ConstParameterEES;

	Element ConstParameter;
	StringPairOrderSelectElementFunction(ElementParameter, ConstParameter);

	Element midUInt;
	NewUIntElementFunction(EmptyElement, midUInt);
	GetUIntElement(midUInt) = 0;

	PushElementOrderFunction(midUInt, ConstParameter);

	ExpressionParameterizationFunction(ConstParameter, Expression);

#ifdef _DEBUG

#endif

	GetExpressionValueFunction(EmptyElement, Expression);

	GetExpressionRangeFunction(Expression, midUInt);

#ifdef _DEBUG
	unsigned int UIntTest = GetUIntElement(midUInt);
#endif

	ReleaseLibNameOrderFunction(EmptyElement, EmptyElement);

	ZeroElementFunction(EmptyElement, midUInt);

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
	return Test_K_Means();
#elif (Test_Index == 2)
	return Test_ESM_Manage();
#elif (Test_Index == 3)
	return Test_ElementEnvironment_Expression();
#else
	return Test_Default();
#endif
}
