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
	std::fstream In("..\\Txt\\ESM_Manage.txt");
	std::fstream OutTable("..\\Txt\\ESM_Table.txt");
	std::fstream OutName("..\\Txt\\ESM_Name.txt");
	if (!In.is_open()) {
		return -1;
	}
	if (!OutTable.is_open()) {
		return -2;
	}
	if (!OutName.is_open()) {
		return -3;
	}
	std::string Name;
	std::string Type;
	std::string ElementType("Element");
	std::string SetType("Set");
	std::string MapType("Map");
	while (!In.eof()) {
		In >> Name >> Type;
		if (Type == ElementType) {
			OutTable << "GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */ElementSize;\nGetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&" << Name << ";\n";
		}
		else if (Type == SetType) {
			OutTable << "GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */SetSize;\nGetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&" << Name << ";\n";
		}
		else if (Type == MapType) {
			OutTable << "GetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).Size =	/*       */MapSize;\nGetEleOrder(ESM_Lib_Manage, (__LINE__ - StartLine) / 2).KeySpace = (char*)&" << Name << ";\n";
		}
		else {
			return false;
		}
		OutName << "GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).Size = /*      */" << Name.size() << ";\n";
		OutName << "GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace = new char[" << Name.size() << "];\n";
		OutName << "if (GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace == nullptr) {\n\treturn false;\n}\n";
		OutName << "strcpy_s(GetEleOrder(ESM_Lib_NameOrder, (__LINE__ - StartLine) / 5).KeySpace, " << Name.size() << ", (char*)\"" << Name << "\");\n";
		In >> Name;
	}
	OutTable.close();
	OutName.close();
	In.close();
	return 0;
}

#elif(Test_Index == 3)

int Test_Expression()
{
	unsigned int UIntNumber = 0;
	Element UIntEle(sizeof(unsigned int), new char[sizeof(unsigned int)]);

	Element TwoUIntEle(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
	GetEleOrder(TwoUIntEle, 0).Size = sizeof(unsigned int);
	GetEleOrder(TwoUIntEle, 0).KeySpace = new char[sizeof(unsigned int)];
	GetEleOrder(TwoUIntEle, 1).Size = sizeof(unsigned int);
	GetEleOrder(TwoUIntEle, 1).KeySpace = new char[sizeof(unsigned int)];

	GetUIntElement(GetEleOrder(TwoUIntEle, 0)) = GetUIntElement(GetEleOrder(TwoUIntEle, 1)) = 100;

	Element RepeatMatrix;

	NewBoolMatrixFunction(TwoUIntEle, RepeatMatrix);

	Element TwoUIntIndex;
	Element TwoUIntIndexSymmetry;

	CopyOrderedPairFunction(TwoUIntEle, TwoUIntIndex);
	CopyOrderedPairFunction(TwoUIntEle, TwoUIntIndexSymmetry);

	Element MidExpression;
	Element ABExpression;
	Element ABSymmetryExpression;
	Element BMatrxiExpression1;
	Element BMatrixExpression2;

	Element MidMapElement;
	MidMapElement.Size = sizeof(Map);

	Element ExpressionIndexPairEle(sizeof(Element) * 2, new char[sizeof(Element) * 2]);
	GetEleOrder(ExpressionIndexPairEle, 1).Size = sizeof(unsigned int);
	GetEleOrder(ExpressionIndexPairEle, 1).KeySpace = new char[sizeof(unsigned int)];

	GetUIntElement(UIntEle) = 0;
	NewExpressionFunction(UIntEle, MidExpression);

	MidMapElement.KeySpace = (char*)&ConstExpressionAssigning;
	SetExpressionMapFunction(MidMapElement, MidExpression);

	ExpressionDomainQuoteFunction(RepeatMatrix, MidExpression);
	
	GetUIntElement(UIntEle) = 1;
	NewExpressionFunction(UIntEle, ABExpression);

	GetPairFirstElementFunction(ABExpression, ExpressionIndexPairEle);

	GetUIntElement(GetEleOrder(ExpressionIndexPairEle, 1)) = 0;

	PutSubExpressionFunction(MidExpression, ExpressionIndexPairEle);

	PutPairFirstElementFunction(ExpressionIndexPairEle, ABExpression);

	PutExpressionRangeQuoteFunction(TwoUIntIndex, ABExpression);

	MidMapElement.KeySpace = (char*)&GetRandomZeroUIntInBoolMatrix;
	SetExpressionMapFunction(MidMapElement, ABExpression);

	GetExpressionValueFunction(EmptyElement, ABExpression);

	unsigned int UIntRead = GetUIntElement(GetEleOrder(TwoUIntIndex, 0));
	UIntRead = GetUIntElement(GetEleOrder(TwoUIntIndex, 1));

	MidMapElement.Size = 0;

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
	return Test_Expression();
#else
	return Test_Default();
#endif
}
