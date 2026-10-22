#pragma once
#include"E_S_M/h.cpp/E_S_M.h"

namespace Q_A_Start {

	// 物化解决方案解释管理器：LoadSolutionExecuteCMDMainFunction 的非交互版，
	// 解决方案超索引经 SolutionSuperIndex 传入而非 cin 询问。
	// Domain = Environment；ExplainManager 为调用方已 New 的解释管理器，
	// 本函数把解决方案档案物化进其各槽位。
	bool KRSStartLoadSolutionFunction(Q_A::Element& Domain, Q_A::Element& SolutionSuperIndex,
		Q_A::Element& ExplainManager);

	// 装配 SolutionFactory 并启动 KRSPDZ 递归主循环：
	// SolutionExecuteExecuteCMDMainFunction 的非交互版（无 cls/getchar）。
	// Domain = Environment；ExplainManager 为已物化的解释管理器。
	bool KRSStartExecuteSolutionFunction(Q_A::Element& Domain, Q_A::Element& ExplainManager);

	// 标准启动流程：
	//   1. InitializeStaticEnvironmentElement —— 静态设施（ESM库序/检索器）。
	//   2. MainInitialize —— Environment 元素序 + EES + KRSPDZ 装配。
	//   3. InitiatorProcedureMain —— 内核 KRS 恢复（字典 + 超索引管理器）。
	//   4. ConstructEnvironmentMain —— 引用码固化到环境槽位。
	//   5. LoadCoreKRSDictionariesCMD —— 读内核字典，按依赖序 DFS 挂载登记知识库。
	//   6. 定位并执行启动解决方案（内核基础信息实例 CoreKRSStartupSolution 槽；
	//      argv[1] 可显式指定解决方案超索引覆盖定位结果）。
	//   7. 退出阶段：卸载各知识库语境（持久化运行时依赖）→ 字典/对象全量落盘
	//      → MainRecycle → RecycleStaticEnvironmentElement。
	// 返回 0 = 正常；非 0 = 启动失败。
	int StandardStartup(int argc, char** argv);
}
