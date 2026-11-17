#include"All_ZeroPollingRun_Base.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Fast_CMD/h.cpp/All_Fast_CMD.h"
#include"Intentionality/h.cpp/All_Intentionality.h"
#include"KRS_Lib/h.cpp/All_KRS_Lib.h"
#include"MapSearcher/h.cpp/All_MapSearcher.h"
#include"Math/h.cpp/All_Math.h"
#include"I_O/h.cpp/All_I_O.h"
#include"Polling_Base/h.cpp/All_Polling_Base.h"

#include<Windows.h>
#include<iostream>
#include<string>

// 注意：GetEleOrder / GetUIntElement / GetEleOrderSize 都是**宏**，
// 不能加命名空间限定（Q_A::GetUIntElement(x) 会展开成 Q_A::((...)[0]) 而报 C2589）。
// 故本文件统一 using namespace Q_A; 后裸用。
using namespace Q_A;

int main(int argc, char** argv)
{
	// cwd 自锚定到 exe 目录（两级深 → ..\.. 即仓库根），与其他生成器同款。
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

	std::cout << "ZeroPollingRun_Base generator/tests\n";
	std::cout.flush();

	if (RunGen) {
		bool Gen = ZeroPollingRunGenerateKRSDataFunction(EmptyElement, EmptyElement);
		std::cout << "ZeroPollingRunGenerateKRSData: " << (Gen ? "PASS" : "FAIL") << "\n";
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

	// ===== 构造环境（与 ServiceDaemon 启动同序，只到 ConstructEnvironment）=====
	Element EnvRoot;
	bool EnvOk = false;
	try {
		InitializeStaticEnvironmentElementFunction(EmptyElement, EmptyElement);
		MainInitializeFunction(EmptyElement, EnvRoot);
		InitiatorProcedureMainFunction(EnvRoot, EmptyElement);
		ConstructEnvironmentMainFunction(EmptyElement, EnvRoot);
		std::cout << "environment constructed\n";
		std::cout.flush();
		EnvOk = true;
	}
	catch (...) {
		EnvOk = false;
	}

	std::cout << "environment init: " << (EnvOk ? "OK" : "FAILED") << "\n";
	std::cout.flush();
	if (!EnvOk) {
		std::cout << "Result: FAIL\n";
		return 1;
	}

	// å»ºå¨å±éç¨æ å°æ£ç´¢å¨å¹¶ææ¥ç»æ¬åºã
	// UniversalMapSearcherElement æ¯æ®éå¨å±åéï¼æ¬ exe ä¸æ¬ DLL åä¸ä»½ã
	// ä¸ææ¥å DLL åé£ä»½æç©ºï¼ SubZpdCreate ä¼æç¡®æç»ã
	{
		NewUniversalMapSearcherOrderFunction(EmptyElement, UniversalMapSearcherElement);
		Element AD, AR, U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 1;
		UIntNewElementOrderFunction(U, AD);
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(AD, 0) |= UniversalMapSearcherElement;
		ZeroElementFunction(EmptyElement, AR);
		bool AOk = ZeroPollingAttachHostFunction(AD, AR);
		bool Attached = AOk && AR.KeySpace != nullptr && GetBoolElement(AR);
		std::cout << "attach host: " << (Attached ? "OK" : "FAILED") << std::endl;
		if (AR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, AR);
		ReleaseElementFunction(EmptyElement, AD);
	}

	// èªæ£åï¼{Environment}ãRange ç±èªæ£èªå·±æ Bool é ã
	Element Dom;
	{
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 1;
		UIntNewElementOrderFunction(U, Dom);
		ReleaseElementFunction(EmptyElement, U);
	}
	GetEleOrder(Dom, 0) |= EnvRoot;

	Element Rng;
	ZeroElementFunction(EmptyElement, Rng);
	bool Test = Code_Test::ZeroPollingRunSelfTestFunction(Dom, Rng);
	if (Rng.KeySpace != nullptr) {
		ReleaseElementFunction(EmptyElement, Rng);
	}
	ZeroElementFunction(EmptyElement, GetEleOrder(Dom, 0));
	ReleaseElementFunction(EmptyElement, Dom);

	std::cout.flush();
	std::cout << (Test ? "Result: PASS\n" : "Result: FAIL\n");
	return Test ? 0 : 1;
}