#pragma once
#include"E_S_M/h.cpp/E_S_M.h"
#include"WorkshopIntentionalitySuperIndex.h"

namespace Q_A {
	// ===== 工作坊知识库（操作工具生态插件库，私域 0xA0000）=====
	// W1 骨架原语；对象校验/版本/增删改/快照/提交/沙盒等写原语
	// 按计划案在 W3-W5 以同构方式逐个接入并扩充符号表。

	// WorkshopVersion：Domain 忽略；Range = 版本流 "workshop/0.2"。
	// 用于验证内核桥接通路（符号表 → GetProcAddress → Map 调用）。
	bool WorkshopVersionFunction(Element& Domain, Element& Range);

	// ===== W3 写原语（全部显式传语境/偏移/EES——不依赖 8Bit 引用
	//   与文件夹字典：本 DLL 的这两个全局实例独立为空）。=====
	// WorkshopGuard {语境SI, 内核语境SI} → Bool：目标语境可写（内核语境拒绝）。
	bool WorkshopGuardFunction(Element& Domain, Element& Range);
	// WorkshopObjectLogin {语境SI, 偏移UInt, EES} → SI：ISM 分配 + 挂空对象。
	bool WorkshopObjectLoginFunction(Element& Domain, Element& Range);
	// WorkshopObjectPut {语境SI, 对象SI, 序偶序[{质性SI,质料}], EES} → Bool。
	bool WorkshopObjectPutFunction(Element& Domain, Element& Range);
	// WorkshopObjectLogout {语境SI, 对象SI, 偏移UInt, EES} → Bool。
	bool WorkshopObjectLogoutFunction(Element& Domain, Element& Range);
	// WorkshopPersist {语境SI, 偏移UInt, 文件夹流, EES} → Bool：
	// ISM/页/SIID 写回对象 + ISID 全区间逐对象落盘到指定文件夹。
	bool WorkshopPersistFunction(Element& Domain, Element& Range);
	// WorkshopISMDrop {语境SI} → Bool：作废缓存 ISM（还原/重挂后用）。
	bool WorkshopISMDropFunction(Element& Domain, Element& Range);
	// ===== W5 脚本/建库原语（纯计算/文件写——无宿主对象触碰）=====
	// WorkshopSolutionCompile {lan流, pi流} → {ok, 前图节点, 后图节点, 错误流, SLM}。
	bool WorkshopSolutionCompileFunction(Element& Domain, Element& Range);
	// WorkshopSolutionArchive {偏移, 档案SI, 游标SI, SLM, 名流, 文件夹流} → {ok, endSI}。
	bool WorkshopSolutionArchiveFunction(Element& Domain, Element& Range);
	// WorkshopRouteRegister {op流, 档案SI, 标志} → Bool：Service 路由表追加/更新。
	bool WorkshopRouteRegisterFunction(Element& Domain, Element& Range);
	// WorkshopKRSCreate {文件夹流, 偏移, 名流} → Bool：数据型库 6 对象骨架。
	bool WorkshopKRSCreateFunction(Element& Domain, Element& Range);
	// WorkshopDebugOutput {序偶{type流,值}...} → {ok, seq, line流}：调试区输出行。
	bool WorkshopDebugOutputFunction(Element& Domain, Element& Range);
	// WorkshopDebugTail {since} → {ok, lastSeq, lines流}：增量拉取输出行。
	bool WorkshopDebugTailFunction(Element& Domain, Element& Range);
}
extern "C" {
	// Map 对象本体须以未修饰名导出，内核桥接按符号名 GetProcAddress 取得
	// Map* 装配通用映射检索器（UMS 键 = 公开名流）。
	__declspec(dllexport) extern Q_A::Map WorkshopVersion;
	__declspec(dllexport) extern Q_A::Map WorkshopGuard;
	__declspec(dllexport) extern Q_A::Map WorkshopObjectLogin;
	__declspec(dllexport) extern Q_A::Map WorkshopObjectPut;
	__declspec(dllexport) extern Q_A::Map WorkshopObjectLogout;
	__declspec(dllexport) extern Q_A::Map WorkshopPersist;
	__declspec(dllexport) extern Q_A::Map WorkshopISMDrop;
	__declspec(dllexport) extern Q_A::Map WorkshopSolutionCompile;
	__declspec(dllexport) extern Q_A::Map WorkshopSolutionArchive;
	__declspec(dllexport) extern Q_A::Map WorkshopRouteRegister;
	__declspec(dllexport) extern Q_A::Map WorkshopKRSCreate;
	__declspec(dllexport) extern Q_A::Map WorkshopDebugOutput;
	__declspec(dllexport) extern Q_A::Map WorkshopDebugTail;
}
namespace Q_A {
	// ===== 工作坊知识库数据对象生成（测试/生成器用）=====
	// 在 KRS\Workshop_KRS\ 写 655360-655365 六个意向性对象文件
	// （管理者/首页/包含信息/管理者字典/基础信息实例/映射符号表实例），
	// 并向内核 KRS_Base 写登记链对象 65633-65637 + 更新字典对象 65558
	// 与内核 ISID(65539)/首页(65537) 覆盖区间到 65637。
	// 幂等：已有登记项则跳过重复登记。
	bool WorkshopGenerateKRSDataFunction(Element& Domain, Element& Range);
	extern Map WorkshopGenerateKRSData;
}
