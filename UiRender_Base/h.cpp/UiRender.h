#pragma once
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"UiRenderIntentionalitySuperIndex.h"

#include<string>
#include<vector>

namespace Q_A {
	using namespace UiRenderIntentionalitySuperIndex;

	// ===== 版本探针 =====
	bool UiRenderVersionFunction(Element& Domain, Element& Range);
	__declspec(dllexport) extern Q_A::Map UiRenderVersion;

	// ===== 渲染一棵界面树 =====
	// Domain = {ImGui 上下文句柄, 节点树}；Range = 渲染报告
	// 遍历节点树并按 Kind 调对应 ImGui 原语。未支持的 Kind 计入 skipped
	// 并记录名称——「声明了但画不出来」必须可见，不能静默丢。
	bool UiRenderTreeFunction(Element& Domain, Element& Range);
	__declspec(dllexport) extern Q_A::Map UiRenderTree;

	// ===== 状态 =====
	bool UiRenderStatusFunction(Element& Domain, Element& Range);
	__declspec(dllexport) extern Q_A::Map UiRenderStatus;

	// ===== 取交互命令队列 =====
	// Range = Order<字节流>，每条一个命令键（来自 Button 的 cmd 属性）
	bool UiRenderCommandsFunction(Element& Domain, Element& Range);
	__declspec(dllexport) extern Q_A::Map UiRenderCommands;

	// ===== 清空命令队列 =====
	bool UiRenderClearCmdsFunction(Element& Domain, Element& Range);
	__declspec(dllexport) extern Q_A::Map UiRenderClearCmds;

	// ===== 生成器 =====
	bool UiRenderGenerateKRSDataFunction(Element& Domain, Element& Range);

	// ===== 自检 =====
	namespace Code_Test {
		bool UiRenderSelfTestFunction(Element& Domain, Element& Range);
		__declspec(dllexport) extern Q_A::Map UiRenderSelfTest;
	}
}