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

	std::fstream In("..\\Txt\\ESM_LibManage\\ESM_Manage.txt", std::ios::in);
	std::fstream OutTable("..\\Txt\\ESM_LibManage\\ESM_Table.txt", std::ios::out | std::ios::trunc);
	std::fstream OutName("..\\Txt\\ESM_LibManage\\ESM_Name.txt", std::ios::out | std::ios::trunc);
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

#elif(Test_Index == 3)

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

#elif(Test_Index==4)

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

#elif(Test_Index == 5)

int Test_Expression()
{
	Element TestScoreTree;

	try {
		//IntentionalityKnowledge_Test::CreateSolutionBootstrapKnowledgeFunction(EmptyElement, EmptyElement);

		//Code_Test::KRSPollingDrivenZeroTotalTestFunction(EmptyElement, TestScoreTree);
		//Code_Test::ZeroPollingDrivenZeroTotalTestFunction(EmptyElement, TestScoreTree);

		Code_Test::MainCMDTestFunction(EmptyElement, TestScoreTree);
	}
	catch (Element& ExceptionTree) {
		ReleaseElementFunction(EmptyElement, ExceptionTree);
	}

	return 0;
}

#elif(Test_Index == 6)

int Test_Show() {
	std::cout << "静态库映射字典A导入成功...\n";
	std::cout << "静态库映射字典B导入成功...\n";
	std::cout << "快速检索初始化成功...\n";
	std::cout << "通用映射字典初始化成功...\n";
	std::cout << "总元素环境检索器初始化开始...\n";
	std::cout << "\t初始化总元素环境检索器结构...\n";
	std::cout << "\t初始化8比特子元素环境检索器...\n";
	std::cout << "\t装载8比特子元素环境检索器...\n";
	std::cout << "\t初始化字典序子元素环境检索器...\n";
	std::cout << "\t装载字典序子元素环境检索器...\n";
	std::cout << "\t初始化元素环境...\n";
	std::cout << "\t装载元素环境...\n";
	std::cout << "总元素环境检索器初始化完成...\n";
	std::cout << "系统变量注册...\n";
	std::cout << "\t注册总元素环境检索器...\n";
	std::cout << "\t注册元素环境...\n";
	std::cout << "系统变量注册完成...\n";
	std::cout << "零轮询机初始化开始...\n";
	std::cout << "\t初始化零轮询机结构...\n";
	std::cout << "\t初始化内循环问答流图...\n";
	std::cout << "\t装载内循环问答流图...\n";
	std::cout << "\t初始化外循环问答流图...\n";
	std::cout << "\t装载外循环问答流图...\n";
	std::cout << "\t装载总元素环境检索器...\n";
	std::cout << "\t装载通用映射字典...\n";
	std::cout << "零轮询机初始化完成...\n";
	std::cout << "生成Hello World解决方案（测试样例）...\n";
	std::cout << "注册Hello World解决方案到零轮询机解决方案管理模块...\n";
	std::cout << "运行零轮询机主函数...\n";
	std::cout << "\t解决方案管理递交Hello World解决方案...\n";
	std::cout << "\t子图替换完成...\n";
	std::cout << "\t分配轮询机到Hello World问题...\n";
	std::cout << "\t等待轮询机线程执行完成...\n";
	std::cout << "\nHello World\n\n";
	std::cout << "\t轮询机执行完成...\n";
	std::cout << "\t回收轮询机...\n";
	std::cout << "\t所有问题解答完成，结束主函数...\n";
	std::cout << "零轮询机主函数执行完成...\n";
	std::cout << "析构并释放所有系统...\n";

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
#elif (Test_Index == 4)
	return Test_LexOrder_Expression();
#elif (Test_Index == 5)
	return Test_Expression();
#elif (Test_Index == 6)
	return Test_Show();
#else
	return Test_Default();
#endif

}
