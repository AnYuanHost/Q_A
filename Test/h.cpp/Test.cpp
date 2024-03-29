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
#define HLength 22
#define CppLength 27

	char HFileString[] = "..\\Txt\\Test_Use_H.txt";
	char CppFileString[] = "..\\Txt\\Test_Use_Cpp.txt";

	bool AddressStatues;

	Element HFileAddress(HLength, new char[HLength]);

	Element CppFileAddress(CppLength, new char[CppLength]);

	for (unsigned int midI = 0; midI < HLength; midI++) {
		HFileAddress.KeySpace[midI] = HFileString[midI];
	}
	for (unsigned int midI = 0; midI < CppLength; midI++) {
		CppFileAddress.KeySpace[midI] = CppFileString[midI];
	}

	NewESMManageOrderByHeadFunction(HFileAddress, CppFileAddress);

	return 0;
}

#elif(Test_Index == 3)

#endif

int Test()
{
#if (Test_Index == 1)
	return Test_K_Means();
#elif (Test_Index == 2)
	return Test_ESM_Manage();
#else
	return 0;
#endif
}
