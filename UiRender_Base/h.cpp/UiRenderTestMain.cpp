#include"All_UiRender_Base.h"
#include"E_S_M/h.cpp/All_E_S_M.h"
#include <Windows.h>
#include <iostream>
#include <string>
using namespace Q_A;
int main(int argc, char** argv)
{
	{
		char ExePath[MAX_PATH];
		if (GetModuleFileNameA(nullptr, ExePath, MAX_PATH)) {
			std::string Dir(ExePath);
			size_t Pos = Dir.find_last_of("\/");
			if (Pos != std::string::npos) { Dir.resize(Pos); SetCurrentDirectoryA(Dir.c_str()); }
		}
	}
	bool RunGen = true, RunTest = true;
	for (int I = 1; I < argc; I++) {
		std::string A(argv[I]);
		if (A == "--no-gen") RunGen = false;
		if (A == "--gen-only") RunTest = false;
	}
	std::cout << "UiRender_Base generator/tests\n";
	std::cout.flush();
	if (RunGen) {
		bool Gen = UiRenderGenerateKRSDataFunction(EmptyElement, EmptyElement);
		std::cout << "UiRenderGenerateKRSData: " << (Gen ? "PASS" : "FAIL") << "\n";
		std::cout.flush();
		if (!Gen) { std::cout << "Result: FAIL\n"; return 1; }
	}
	if (!RunTest) { std::cout << "Result: PASS\n"; return 0; }
	Element Rng;
	ZeroElementFunction(EmptyElement, Rng);
	bool Test = Code_Test::UiRenderSelfTestFunction(EmptyElement, Rng);
	if (Rng.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Rng);
	std::cout.flush();
	std::cout << (Test ? "Result: PASS\n" : "Result: FAIL\n");
	return Test ? 0 : 1;
}
