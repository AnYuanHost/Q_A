#include"All_ZeroPolling_Base.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"I_O/h.cpp/All_I_O.h"
#include"Intentionality/h.cpp/Intentionality.h"

#include<Windows.h>
#include<iostream>
#include<string>

int main()
{
	// cwd 自锚定到 exe 目录（两级深 → ..\.. 即仓库根），与 Constant/ImGuiCore 同款。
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

	std::cout << "ZeroPolling_Base generator/tests\n";

	bool Gen = Q_A::ZeroPollingGenerateKRSDataFunction(Q_A::EmptyElement, Q_A::EmptyElement);
	std::cout << "ZeroPollingGenerateKRSData: " << (Gen ? "PASS" : "FAIL") << "\n";

	bool Test = false;
	if (Gen) {
		Q_A::Element Range;
		Q_A::ZeroElementFunction(Q_A::EmptyElement, Range);
		Test = Q_A::Code_Test::ZeroPollingKRSDataTestFunction(Q_A::EmptyElement, Range);
		if (Range.KeySpace != nullptr) {
			Q_A::ReleaseElementFunction(Q_A::EmptyElement, Range);
		}
	}
	std::cout.flush();

	bool Ok = Gen && Test;
	std::cout << (Ok ? "Result: PASS\n" : "Result: FAIL\n");
	return Ok ? 0 : 1;
}