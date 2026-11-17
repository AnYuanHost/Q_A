#pragma once
#include"E_S_M/h.cpp/E_S_M.h"
#include"SubAgentIntentionalitySuperIndex.h"

// 子智能体知识库（SubAgent KRS）—— 子智能体管理与通信原语。
//
// 概念依据（Doc/MD/TextualMaterial/BasicTheory/Intelligent_Agent_Model/
// Single_Intelligent_Agent/Polling_Driven_And_ZPD.md §1）：
// 子智能体 = 强依附于主智能体的「残缺智能体」，其载体是一台子零轮询机。
// 它没有自主生命周期——启停转调 ZeroPollingRun 库，本库只负责
// **身份、能力、通信**三件事。
//
// 通信采用进程内双向信箱（M1 模式）：投递即入队、所有权随任务项移交；
// 收取按任务号出队、一次性语义（取走即摘除，避免重复消费）。
// 不用共享语境槽：占用标志是单项布尔且签出期不腾空，那条路会走到
// 「语境项砖化」（AGENTS.md 有完整记录）。M2/M3 模式在概念库登记为条目，
// 本期不实现——避免「文档说有、代码没有」。

namespace Q_A {
	bool SubAgentVersionFunction(Element& Domain, Element& Range);

	// **宿主挂接（必需）**：Domain = {宿主 UniversalMapSearcherElement 视图}；Range = Bool。
	// `UniversalMapSearcherElement` 是普通全局变量，每个 DLL 各一份副本；
	// 本库那份是空的。跨库转调（SubZpdStart/Stop/Status）必须经**宿主**的真表，
	// 否则按名解析恒失败——SubAgent 能注册收信，却永远起不动子机。
	bool SubAgentAttachHostFunction(Element& Domain, Element& Range);

	// 注册。Domain = {名流, 子机句柄, [能力位]}；Range = UInt agentId（0 = 失败）。
	bool SubAgentRegisterFunction(Element& Domain, Element& Range);

	// 注销。Domain = {agentId}；Range = Bool。
	bool SubAgentUnregisterFunction(Element& Domain, Element& Range);

	// 启动（转调运行库）。Domain = {agentId}；Range = Bool。
	bool SubAgentStartFunction(Element& Domain, Element& Range);

	// 停止（转调运行库）。Domain = {agentId}；Range = Bool。
	bool SubAgentStopFunction(Element& Domain, Element& Range);

	// 投递。Domain = {agentId, 键流, [载荷]}；Range = UInt taskId（0 = 失败）。
	bool SubAgentPostFunction(Element& Domain, Element& Range);

	// 取结果。Domain = {agentId, taskId}；Range = {state,payload,kind}。
	bool SubAgentTakeFunction(Element& Domain, Element& Range);

	// 心跳。Domain = {agentId}；Range = {state,queued,done,subZpdRunning}。
	bool SubAgentHeartbeatFunction(Element& Domain, Element& Range);

	// 全量快照。Domain = {}；Range = 逐项 {agentId,name,state,queued,done}。
	bool SubAgentListFunction(Element& Domain, Element& Range);

	// 广播。Domain = {键流, [载荷]}；Range = UInt 成功投递数。
	bool SubAgentBroadcastFunction(Element& Domain, Element& Range);

	namespace Code_Test {
		// 自检：注册→启动→投递→取结果→心跳→列表→广播→注销。
		// Domain = {Environment}（真实内核环境，用于 Create 承载子机）。
		bool SubAgentSelfTestFunction(Element& Domain, Element& Range);
		extern Map SubAgentSelfTest;
	}

	bool SubAgentGenerateKRSDataFunction(Element& Domain, Element& Range);
	extern Map SubAgentGenerateKRSData;
}

extern "C" {
	__declspec(dllexport) extern Q_A::Map SubAgentVersion;
	__declspec(dllexport) extern Q_A::Map SubAgentRegister;
	__declspec(dllexport) extern Q_A::Map SubAgentUnregister;
	__declspec(dllexport) extern Q_A::Map SubAgentStart;
	__declspec(dllexport) extern Q_A::Map SubAgentStop;
	__declspec(dllexport) extern Q_A::Map SubAgentPost;
	__declspec(dllexport) extern Q_A::Map SubAgentTake;
	__declspec(dllexport) extern Q_A::Map SubAgentHeartbeat;
	__declspec(dllexport) extern Q_A::Map SubAgentList;
	__declspec(dllexport) extern Q_A::Map SubAgentBroadcast;
}