#include"All_Workshop_Base.h"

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
	// cwd 自锚定到 exe 目录（两级深 → ..\.. 即仓库根），与 Constant/Context 同款。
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

	std::cout << "Workshop_Base generator/tests\n";

	bool GenResult = Q_A::WorkshopGenerateKRSDataFunction(Q_A::EmptyElement, Q_A::EmptyElement);
	std::cout << "WorkshopGenerateKRSData: " << (GenResult ? "PASS" : "FAIL") << "\n";

	// 桥接原语自检：WorkshopVersion 经 Map 调用应得版本流。
	bool VerResult = false;
	{
		Q_A::Element D, R;
		Q_A::ZeroElementFunction(Q_A::EmptyElement, D);
		Q_A::ZeroElementFunction(Q_A::EmptyElement, R);
		VerResult = Q_A::WorkshopVersionFunction(D, R) &&
			R.KeySpace != nullptr && std::string(R.KeySpace) == "workshop/0.2";
		Q_A::ZeroElementFunction(Q_A::EmptyElement, D);
		Q_A::ReleaseElementFunction(Q_A::EmptyElement, R);
	}
	std::cout << "WorkshopVersion: " << (VerResult ? "PASS" : "FAIL") << "\n";
	std::cout.flush();

	bool Ok = GenResult && VerResult;
	std::cout << (Ok ? "Result: PASS\n" : "Result: FAIL\n");
	return Ok ? 0 : 1;
}
