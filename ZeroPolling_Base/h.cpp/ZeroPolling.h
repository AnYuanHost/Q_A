#pragma once
#include"E_S_M/h.cpp/E_S_M.h"
#include"ZeroPollingIntentionalitySuperIndex.h"

// 零轮询机概念知识库（ZPD Concept KRS）。
//
// 本库**无 DLL**：它只承载"零轮询机/轮询机/相位/状态/信箱"的概念骨架，
// 供脚本层按类型检索语义——避免把 PDZ_Recursion=0 … PDZ_End=7 这类
// 结构常量硬编码进脚本。
//
// 生成器写六个基础对象（镜像内核 ISIMI/SIID 布局）+ 10 个类型对象 +
// 24 条概念条目，合并为 merged.txt，并在内核 65558 追加登记项 66191。

namespace Q_A {
	// 生成器：cwd 须为 x64\Release（..\.. 即仓库根）。
	// 幂等：六基础对象齐备 + merged.txt 存在 + 字典已含 66191 → 直接跳过。
	bool ZeroPollingGenerateKRSDataFunction(Element& Domain, Element& Range);
	extern Map ZeroPollingGenerateKRSData;

	namespace Code_Test {
		// 生成后自检：逐对象校验槽数与关键质料。
		bool ZeroPollingKRSDataTestFunction(Element& Domain, Element& Range);
		extern Map ZeroPollingKRSDataTest;
	}
}