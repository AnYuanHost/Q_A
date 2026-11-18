#pragma once
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"UiFrameIntentionalitySuperIndex.h"

#include<string>
#include<vector>

namespace Q_A {
	using namespace UiFrameIntentionalitySuperIndex;

	// ===== 版本探针 =====
	bool UiFrameVersionFunction(Element& Domain, Element& Range);
	__declspec(dllexport) extern Q_A::Map UiFrameVersion;

	// ===== 产出标准 IDE 框架 =====
	// Domain = {}；Range = 根节点树
	// 对应前端 index.html 的区域结构：活动栏 / 侧栏 / 编辑区 / 底部面板。
	bool UiFrameIdeFunction(Element& Domain, Element& Range);
	__declspec(dllexport) extern Q_A::Map UiFrameIde;

	// ===== 从紧凑文本 DSL 构造 =====
	// Domain = {描述文本流}；Range = 根节点树
	// 语法：缩进=层级，`<Kind> <Id> [Title] [k=v ...]`
	bool UiFrameFromSpecFunction(Element& Domain, Element& Range);
	__declspec(dllexport) extern Q_A::Map UiFrameFromSpec;

	// ===== 表格数据 → 表格树（交互闭环的数据绑定层）=====
	// Domain = {表名流, DSV 文本流, [可点击列:命令前缀]}；Range = Table 节点树
	// DSV：行 '\n'、字段 '\t'、首行表头。任何 op 返回的二维数据都能走这里，
	// 不必为每个面板单写构造代码。
	// 第三槽可选，形如 "name:kb.open:" —— 该列数据行变 Button，
	// 点击产生 cmd = 前缀 + 单元格值（由渲染库入队，调用方帧后取走）。
	bool UiFrameFromTableFunction(Element& Domain, Element& Range);
	__declspec(dllexport) extern Q_A::Map UiFrameFromTable;

	// ===== 结构自洽校验 =====
	// Domain = {节点树}；Range = {ok:Bool, nodes:UInt, errors:Order<字节流>}
	bool UiFrameValidateFunction(Element& Domain, Element& Range);
	__declspec(dllexport) extern Q_A::Map UiFrameValidate;

	// ===== 深度优先展平 =====
	// Domain = {节点树}；Range = Order of {Kind,Id,Depth,Path}
	bool UiFrameFlattenFunction(Element& Domain, Element& Range);
	__declspec(dllexport) extern Q_A::Map UiFrameFlatten;

	// ===== 按 Id 查找节点 =====
	// Domain = {节点树, Id 流}；Range = {found:Bool, node:节点}
	bool UiFrameFindFunction(Element& Domain, Element& Range);
	__declspec(dllexport) extern Q_A::Map UiFrameFind;

	// ===== 投递启发节点（两类库的交接点）=====
	// Domain = {引擎, 节点树}；Range = UInt 本次投递数
	// 遍历树，对每个非 Root 且未置 Inspire 位的节点调
	// BootstrapPostInspireQuestion，键为 "ui/<Kind>/<Id>"，成功后置位。
	// 重复调用返回 0（Inspire 位生效），不会重复投递。
	bool UiFrameInspireFunction(Element& Domain, Element& Range);
	__declspec(dllexport) extern Q_A::Map UiFrameInspire;

	// ===== 生成器 =====
	bool UiFrameGenerateKRSDataFunction(Element& Domain, Element& Range);

	// ===== 自检 =====
	namespace Code_Test {
		bool UiFrameSelfTestFunction(Element& Domain, Element& Range);
		__declspec(dllexport) extern Q_A::Map UiFrameSelfTest;
	}
}