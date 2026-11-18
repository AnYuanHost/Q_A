#pragma once
#include"E_S_M/h.cpp/E_S_M.h"
#include"ZeroPollingRunIntentionalitySuperIndex.h"

// 零轮询机运行知识库（ZPD Run KRS）—— 子零轮询机生命周期原语。
//
// 子系统 = 一台「受主侧完全管控的子零轮询机」。它没有自主生命周期：
// Create 装配、Start 起线程、Stop 置退出闩并等线程退出、Destroy 释放。
//
// 装配路径照抄 BootstrapEnsureInspireContext 的引擎段
// （Bootstrap_Base/h.cpp/SolutionBootstrap.cpp:3125 起）与
// SandboxAssembleEngine（Service_Base/h.cpp/ServiceEngine.cpp:1968），
// 缺槽位会在首次 Replace 处段错。
//
// 关键不变量：
//   1) 子机的 EES 与 UniversalMapSearcherElement **共享**（不从零轮询机复制）——
//      这是「映射继承」的实现形态，也是子机能调父库原语的前提。
//   2) Stop 必须等驱动线程真正退出（PDZEngineLoopActive 归零）；
//      未等就 Destroy 会释放线程仍在读的图 → AV。
//   3) 驱动线程在跑时禁止同步 Step——两线程同时泵四相位 → 图撕裂。
//   4) 句柄表以互斥保护、单调递增不复用，防 ABA。

namespace Q_A {
	// 版本探针：Range = 版本流 "zpd-run/1.0"。
	bool ZeroPollingRunVersionFunction(Element& Domain, Element& Range);

	// **宿主挂接（必需）**：Domain = {宿主 UniversalMapSearcherElement 视图}；Range = Bool。
	//
	// 为什么必须有：`UniversalMapSearcherElement` 是普通全局变量，**每个 DLL
	// 各持一份副本**。本库自己那份从初始化起就是空的——若直接拿它挂到子机
	// 引擎上，Replace/Active 相位访问 UMS 即解空指针 → AV → PhaseFault；
	// 子机能装配成功却一步都泵不动，且错误被 SEH 吞成「相位异常」看不出来。
	//
	// 本原语把宿主那份的三槽视图记进本库静态变量（**只共享视图，不释放**），
	// 此后 ConstructEESMap / 子机 UMS 槽位都指向宿主真表。
	// 未挂接时 Create 明确失败（不静默降级）：空表的子机是废机。
	bool ZeroPollingAttachHostFunction(Element& Domain, Element& Range);

	// 装配子机。Domain = {EES, 名流, 容量}；Range = UInt 句柄（0 = 失败）。
	bool SubZpdCreateFunction(Element& Domain, Element& Range);

	// 起驱动线程。Domain = {句柄}；Range = Bool。
	bool SubZpdStartFunction(Element& Domain, Element& Range);

	// 置退出闩并等线程退出。Domain = {句柄}；Range = Bool。
	bool SubZpdStopFunction(Element& Domain, Element& Range);

	// Stop + 释放整机 + 摘表。Domain = {句柄}；Range = Bool。
	bool SubZpdDestroyFunction(Element& Domain, Element& Range);

	// 同步泵一轮。Domain = {句柄}；Range = UInt 返回码（SubZpdStepCode）。
	bool SubZpdStepFunction(Element& Domain, Element& Range);

	// 状态快照。Domain = {句柄}；Range = 8 槽序（SubZpdStatus_Order）。
	bool SubZpdStatusFunction(Element& Domain, Element& Range);

	// 句柄有效性。Domain = {句柄}；Range = Bool。
	bool SubZpdIsValidFunction(Element& Domain, Element& Range);

	// 列出子机语境。Domain = {句柄}；Range = 逐项 {语境号, 是否共享, 来源}。
	bool SubZpdListContextsFunction(Element& Domain, Element& Range);

	// 在子机 EES 上独立挂载一个知识库（通道 B）。
	// Domain = {句柄, 库字典对象 SI（UInt）}；Range = UInt 子机侧语境号。
	// 与通道 A 相反：元素各自独立，一侧写入另一侧不可见。
	bool SubZpdMountKRSFunction(Element& Domain, Element& Range);

	// 列出全部存活子机（供监控枚举目标）。
	// Domain = {}；Range = 逐项 {句柄, 运行中, 轮次, LastError}
	bool SubZpdListFunction(Element& Domain, Element& Range);

	// 取单个子机的运行指标。
	// Domain = {句柄, 指标键流}；Range = {查询码, 值(double), 量纲}
	bool SubZpdMetricFunction(Element& Domain, Element& Range);

	// 共享宿主只读语境（通道 A）。
	// Domain = {句柄, 宿主语境 SI}；Range = UInt 子机侧语境号。
	// 真共享�9a一侧写另一侧立即可见�8故只宜只读语境。
	bool SubZpdShareContextFunction(Element& Domain, Element& Range);

	// 向子机**私有**映射集注册。Domain = {句柄, 键名流, Map 视图}；Range = Bool。
	// 私有映射天然不可共享：注册后仅本子机可见，宿主 UMS 查不到。
	bool SubZpdPrivateMapFunction(Element& Domain, Element& Range);


	// 内部跨库接口：SubAgent 库经此转调，不经 UMS 按名解析。
	// 返回 false = 句柄无效。
	bool SubZpdStartByHandle(unsigned int Handle);
	bool SubZpdStopByHandle(unsigned int Handle);
	bool SubZpdIsValidByHandle(unsigned int Handle);

	namespace Code_Test {
		// 自检：Create→IsValid→Step→Status→Start→Stop→Destroy 全链路。
		bool ZeroPollingRunSelfTestFunction(Element& Domain, Element& Range);
		extern Map ZeroPollingRunSelfTest;
	}

	// 生成器：写六基础对象 + 3 类型对象 + merged.txt + 登记 66192。
	bool ZeroPollingRunGenerateKRSDataFunction(Element& Domain, Element& Range);
	extern Map ZeroPollingRunGenerateKRSData;
}

extern "C" {
	// Map 本体须以未修饰名导出，内核桥接按符号名 GetProcAddress 取 Map*。
	__declspec(dllexport) extern Q_A::Map ZeroPollingVersion;
	__declspec(dllexport) extern Q_A::Map SubZpdCreate;
	__declspec(dllexport) extern Q_A::Map SubZpdStart;
	__declspec(dllexport) extern Q_A::Map SubZpdStop;
	__declspec(dllexport) extern Q_A::Map SubZpdDestroy;
	__declspec(dllexport) extern Q_A::Map SubZpdStep;
	__declspec(dllexport) extern Q_A::Map SubZpdStatus;
	__declspec(dllexport) extern Q_A::Map SubZpdIsValid;
}