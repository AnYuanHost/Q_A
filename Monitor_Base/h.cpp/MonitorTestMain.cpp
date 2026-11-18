#include"All_Monitor_Base.h"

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

	std::cout << "Monitor_Base generator/tests\n";
	std::cout.flush();

	if (RunGen) {
		bool Gen = MonitorGenerateKRSDataFunction(EmptyElement, EmptyElement);
		std::cout << "MonitorGenerateKRSData: " << (Gen ? "PASS" : "FAIL") << "\n";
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

	// 监控自检不依赖内核环境：它测的是「判定/抑制/增量取」这些纯逻辑，
	// 与「指标从哪来」是两件事。用一个可控的最小 Provider 就够。
	// 这样自检能独立跑，不必启动 daemon。
	Element Rng;
	ZeroElementFunction(EmptyElement, Rng);
	bool Test = Code_Test::MonitorSelfTestFunction(EmptyElement, Rng);
	if (Rng.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Rng);

	std::cout.flush();
	std::cout << (Test ? "Result: PASS\n" : "Result: FAIL\n");
	return Test ? 0 : 1;
}