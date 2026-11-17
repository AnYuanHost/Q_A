#include"All_SubAgent_Base.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Fast_CMD/h.cpp/All_Fast_CMD.h"
#include"I_O/h.cpp/All_I_O.h"
#include"Intentionality/h.cpp/All_Intentionality.h"
#include"MapSearcher/h.cpp/All_MapSearcher.h"
#include"Math/h.cpp/All_Math.h"

#include<Windows.h>
#include<iostream>
#include<string>

// GetEleOrder / GetUIntElement 是宏，不能加命名空间限定。
using namespace Q_A;

int main(int argc, char** argv)
{
	{
		char ExePath[MAX_PATH];
		if (GetModuleFileNameA(nullptr, ExePath, MAX_PATH)) {
			std::string Dir(ExePath);
			size_t Pos = Dir.find_last_of("\\/");
			if (Pos != std::string::npos) {
				Dir.resize(Pos);
				SetCurrentDirectoryA(Dir.c_str());
			}
		}
	}

	bool RunGen = true;
	bool RunTest = true;
	for (int I = 1; I < argc; I++) {
		std::string A(argv[I]);
		if (A == "--no-gen") RunGen = false;
		if (A == "--gen-only") RunTest = false;
	}

	std::cout << "SubAgent_Base generator/tests\n";
	std::cout.flush();

	if (RunGen) {
		bool Gen = SubAgentGenerateKRSDataFunction(EmptyElement, EmptyElement);
		std::cout << "SubAgentGenerateKRSData: " << (Gen ? "PASS" : "FAIL") << "\n";
		std::cout.flush();
		if (!Gen) {
			std::cout << "Result: FAIL\n";
			return 1;
		}
	}

	if (!RunTest) {
		std::cout << "Result: PASS\n";
		return 0;
	}

	// 自检不依赖内核环境：子智能体库的通信面全是进程内结构。
	bool Test = Code_Test::SubAgentSelfTestFunction(EmptyElement, EmptyElement);

	std::cout.flush();
	std::cout << (Test ? "Result: PASS\n" : "Result: FAIL\n");
	return Test ? 0 : 1;
}