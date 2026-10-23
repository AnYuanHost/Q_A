#include"All_Constant_Base.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"ESM_Manage/h.cpp/EES_Base.h"
#include"ESM_Manage/h.cpp/SubEES_SuperIndex.h"
#include"Math/h.cpp/All_Math.h"
#include"I_O/h.cpp/All_I_O.h"
#include"Intentionality/h.cpp/Intentionality.h"

#include<Windows.h>
#include<iostream>
#include<string>

int main()
{
	// cwd 自锚定到 exe 目录（两级深 → ..\.. 即仓库根），与 Test/Q_A_MCP 同款。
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

	std::cout << "Constant_Base generator/tests\n";

	bool GenResult = Q_A::ConstantGenerateKRSDataFunction(Q_A::EmptyElement, Q_A::EmptyElement);
	std::cout << "ConstantGenerateKRSData: " << (GenResult ? "PASS" : "FAIL") << "\n";
	std::cout.flush();

	std::cout << (GenResult ? "Result: PASS\n" : "Result: FAIL\n");
	return GenResult ? 0 : 1;
}
