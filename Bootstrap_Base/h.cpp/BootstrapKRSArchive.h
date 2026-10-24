#pragma once
#include"E_S_M/h.cpp/E_S_M.h"

namespace Q_A {
	// 自举知识库解决方案知识化：照内核启动方案与服务知识库同一模式，
	// 把自举构建用 .lan/.pi 脚本编译为 SLM 并序列化为 Solution Archive
	// 对象组（档案 + 信息 + 前/后图 + 图数据四件套×2 + 参数字典×4 =
	// 16 对象/方案）写入 KRS\Bootstrap_KRS，并扩展本库超索引字典区间。
	//
	// 档案对象固定占 ISIOffset+40+i 槽位段（内核启动方案 65576=+40 的
	// 同一约定；WriteObjects 游标跳过 +40..+47），伴随对象自 +48 起顺序
	// 分配；+10..+39 预留为描述单元扩展区。
	//
	// 槽位分配（8 方案，占满档案段）：
	//   +40 BootstrapInspireLoop        +41 BootstrapInspireInitialize
	//   +42 BootstrapInspireDispatch    +43 BootstrapInspireBuild
	//   +44 BootstrapInspireCleanupA    +45 BootstrapInspireLogoutA
	//   +46 BootstrapInspireCleanupB    +47 BootstrapInspireLogoutB
	//
	// 调用方式：Bootstrap_Base.exe gen-krs（BootstrapTestMain 参数触发）。
	bool BootstrapGenerateSolutionArchiveFunction(Element& Domain, Element& Range);
	// Range 约定 Bool 元素（生成成败），Map 集测试放宽为 NullElementSet
	// 与服务生成器同例——调用方直接调 Function 并自备 Bool Range。

	extern Map BootstrapGenerateSolutionArchive;
}
