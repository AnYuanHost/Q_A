#pragma once
#include"E_S_M/h.cpp/E_S_M.h"
#include"ImGuiCoreIntentionalitySuperIndex.h"

// 期二：本库原语的最小可用子集（Init/Destroy/IsValid/NewFrame/Render + 版本探针）。
// 完整 46 条原语（C.2-C.8：窗口/控件/布局/绘制数据导出/错误降级）留到三期。
//
// 期二实现边界（必读）：
//   本期的 Init 只建 headless 上下文（ImGuiContext + DisplaySize/DeltaTime +
//   RendererHasTextures），**不建 Win32 窗口、不建 D3D11 设备**。理由：设计方案
//   E.1 明确 headless 自测是主回归手段，真窗口冒烟排在四期；本期目标是让库能被
//   内核看见/装载，不需要呈现链路。四期把后端接进来时本文件的函数签名不变。
//
// 线程模型（设计方案 C.0）：GImGui 是普通全局变量，无内建保护；脚本串行调用，
// 故不加锁，只记录创建上下文的线程 ID，每次调用比对，不等即明确返回失败。

namespace Q_A {
	// 版本探针：Domain 忽略；Range = 版本流 "imgui-core/0.2"。
	// 用途：验证内核桥接通路（符号表 → GetProcAddress → Map 调用）。
	bool ImGuiCoreVersionFunction(Element& Domain, Element& Range);

	// ImGuiInit：Domain = {宽 UInt, 高 UInt, 标题 String(可省)}；Range = 句柄 UInt。
	// 建 ImGuiContext（headless），记录拥有线程与显示尺寸；失败（含已有同名窗口）
	// 返回 0 并写错误码。无前置。
	bool ImGuiInitFunction(Element& Domain, Element& Range);

	// ImGuiDestroy：Domain = {句柄 UInt}；Range = Bool。销毁上下文并从表里摘除。
	bool ImGuiDestroyFunction(Element& Domain, Element& Range);

	// ImGuiIsValid：Domain = {句柄 UInt}；Range = Bool。只判句柄有效性（不校验线程）。
	bool ImGuiIsValidFunction(Element& Domain, Element& Range);

	// ImGuiNewFrame：Domain = {句柄 UInt}；Range = Bool。前置 INIT 且当前不在帧内
	// （未 Render 再 NewFrame 明确失败、不崩）。
	bool ImGuiNewFrameFunction(Element& Domain, Element& Range);

	// ImGuiRender：Domain = {句柄 UInt}；Range = Bool。前置 FRAME（已 NewFrame）。
	bool ImGuiRenderFunction(Element& Domain, Element& Range);

	// ===== 期三新增（设计方案 C.4-C.6：窗口 / 控件 / 布局）=====
	// 全部前置 FRAME（已 NewFrame 未 Render）；违反返回 false 并写错误码 3。
	// 控件返回值语义见各自注释。

	// 窗口：Begin 返回「窗口可见且未折叠」；须与 End 配对。
	bool ImGuiBeginFunction(Element& Domain, Element& Range);
	bool ImGuiEndFunction(Element& Domain, Element& Range);
	// SetNextSize：Domain = {句柄, 宽 UInt, 高 UInt}；Range = Bool。
	bool ImGuiSetNextSizeFunction(Element& Domain, Element& Range);

	// 文本：Domain = {句柄, 文本 String}；Range = Bool。
	bool ImGuiTextFunction(Element& Domain, Element& Range);
	// 格式化文本：Domain = {句柄, 格式 String, 值 Double}；Range = Bool。
	bool ImGuiTextFmtFunction(Element& Domain, Element& Range);

	// 按钮：Domain = {句柄, 标签 String, 宽 UInt, 高 UInt}；Range = Bool（本次点击）。
	bool ImGuiButtonFunction(Element& Domain, Element& Range);

	// 输入框：Domain = {句柄, 标签 String, 初值 String, 上限 UInt}；
	// Range = String（提交后的内容；未提交返回空串）。
	bool ImGuiInputTextFunction(Element& Domain, Element& Range);

	// 复选框：Domain = {句柄, 标签 String, 当前 Bool}；Range = Bool（变化后的值）。
	bool ImGuiCheckboxFunction(Element& Domain, Element& Range);

	// 整数滑块：Domain = {句柄, 标签 String, 当前 Int, 最小 Int, 最大 Int}；
	// Range = Int（变化后的值）。
	bool ImGuiSliderIntFunction(Element& Domain, Element& Range);

	// 浮点滑块：Domain = {句柄, 标签 String, 当前 Double, 最小 Double, 最大 Double}；
	// Range = Double（变化后的值）。
	bool ImGuiSliderFloatFunction(Element& Domain, Element& Range);

	// 布局：Domain = {句柄}；Range = Bool。
	bool ImGuiSeparatorFunction(Element& Domain, Element& Range);
	// 同行：Domain = {句柄, 间距 Double}（<0 用默认）；Range = Bool。
	bool ImGuiSameLineFunction(Element& Domain, Element& Range);
	// 缩进：Domain = {句柄, 宽度 Double}（负数反缩进）；Range = Bool。
	bool ImGuiIndentFunction(Element& Domain, Element& Range);
	// 树节点：Domain = {句柄, 标签 String}；Range = Bool（是否展开）。须与 TreePop 配对。
	bool ImGuiTreeFunction(Element& Domain, Element& Range);
	bool ImGuiTreePopFunction(Element& Domain, Element& Range);

	// 帧统计：Domain = {句柄}；Range = {帧号 UInt, 顶点数 UInt, 索引数 UInt,
	// CmdList 数 UInt}。前置 FRAME（须在 Render 前取，Render 后 GetDrawData 才有值，
	// 故本函数取「上一帧」的统计；首帧返回全 0）。
	bool ImGuiFrameStatsFunction(Element& Domain, Element& Range);

	// 最近一次失败的码与描述（诊断用，不经知识库对象）：
	// 0 无错 / 1 句柄无效 / 2 线程不符 / 3 帧序错误 / 4 上下文创建失败。
	unsigned int ImGuiCoreLastErrorCode();
	const char* ImGuiCoreLastErrorText();
}
extern "C" {
	// Map 对象本体须以未修饰名导出，内核桥接按符号名 GetProcAddress 取得
	// Map* 装配通用映射检索器（UMS 键 = 公开名流）。
	__declspec(dllexport) extern Q_A::Map ImGuiCoreVersion;
	__declspec(dllexport) extern Q_A::Map ImGuiInit;
	__declspec(dllexport) extern Q_A::Map ImGuiDestroy;
	__declspec(dllexport) extern Q_A::Map ImGuiIsValid;
	__declspec(dllexport) extern Q_A::Map ImGuiNewFrame;
	__declspec(dllexport) extern Q_A::Map ImGuiRender;
	// 期三新增 18 条
	__declspec(dllexport) extern Q_A::Map ImGuiBegin;
	__declspec(dllexport) extern Q_A::Map ImGuiEnd;
	__declspec(dllexport) extern Q_A::Map ImGuiSetNextSize;
	__declspec(dllexport) extern Q_A::Map ImGuiText;
	__declspec(dllexport) extern Q_A::Map ImGuiTextFmt;
	__declspec(dllexport) extern Q_A::Map ImGuiButton;
	__declspec(dllexport) extern Q_A::Map ImGuiInputText;
	__declspec(dllexport) extern Q_A::Map ImGuiCheckbox;
	__declspec(dllexport) extern Q_A::Map ImGuiSliderInt;
	__declspec(dllexport) extern Q_A::Map ImGuiSliderFloat;
	__declspec(dllexport) extern Q_A::Map ImGuiSeparator;
	__declspec(dllexport) extern Q_A::Map ImGuiSameLine;
	__declspec(dllexport) extern Q_A::Map ImGuiIndent;
	__declspec(dllexport) extern Q_A::Map ImGuiTree;
	__declspec(dllexport) extern Q_A::Map ImGuiTable;
	__declspec(dllexport) extern Q_A::Map ImGuiEndTable;
	__declspec(dllexport) extern Q_A::Map ImGuiTableNextRow;
	__declspec(dllexport) extern Q_A::Map ImGuiTableNextCol;
	__declspec(dllexport) extern Q_A::Map ImGuiBeginTabBar;
	__declspec(dllexport) extern Q_A::Map ImGuiEndTabBar;
	__declspec(dllexport) extern Q_A::Map ImGuiBeginTabItem;
	__declspec(dllexport) extern Q_A::Map ImGuiEndTabItem;
	__declspec(dllexport) extern Q_A::Map ImGuiSplitter;
	__declspec(dllexport) extern Q_A::Map ImGuiBeginChild;
	__declspec(dllexport) extern Q_A::Map ImGuiEndChild;

	__declspec(dllexport) extern Q_A::Map ImGuiTreePop;
	__declspec(dllexport) extern Q_A::Map ImGuiFrameStats;
	// 期九：输入注入（控件交互闭环）
	__declspec(dllexport) extern Q_A::Map ImGuiInjectMouse;
	__declspec(dllexport) extern Q_A::Map ImGuiInjectChar;
	// ImGuiInjectClick：Domain = {句柄, X Double, Y Double}；Range = Bool。
	// 允许非帧态调用（NewFrame 之前），用于把按下态排进队列供本帧命中。
	__declspec(dllexport) extern Q_A::Map ImGuiInjectClick;
	// ImGuiInjectRelease：Domain = {句柄, X Double, Y Double}；Range = Bool。
	// 排入「松开」事件；一次完整点击 = 按下帧 + 松开帧。
	__declspec(dllexport) extern Q_A::Map ImGuiInjectRelease;
}
namespace Q_A {
	// ===== 期九新增：输入注入（控件交互闭环）=====
	// ImGuiInjectMouse：Domain = {句柄, X Double, Y Double, Down UInt}；Range = Bool。
	// 注入「按下」需两次调用（先 Down=1 再 Down=0）才形成一次点击。
	bool ImGuiInjectMouseFunction(Element& Domain, Element& Range);
	// ImGuiInjectChar：Domain = {句柄, 字符码 UInt}；Range = Bool。
	bool ImGuiInjectCharFunction(Element& Domain, Element& Range);
	// ImGuiInjectClick：Domain = {句柄, X Double, Y Double}；Range = Bool。
	bool ImGuiInjectClickFunction(Element& Domain, Element& Range);
	// ImGuiInjectRelease：Domain = {句柄, X Double, Y Double}；Range = Bool。
	bool ImGuiInjectReleaseFunction(Element& Domain, Element& Range);
	// ===== ImGui 核心知识库数据对象生成（生成器/测试用）=====
	// 在 KRS\ImGuiCore_KRS\ 写 3473408-3473413 六个意向性对象文件
	// （管理者/首页/包含信息/管理者字典/基础信息实例/映射符号表实例）
	// 并写合并单文件 merged.txt（挂载路径），
	// 另向内核 KRS_Base 追加登记项 66176（KRIR 记录进 65558 字典 v2 流）
	// 并把内核 ISID(65539)/首页(65537) 末区间尾推进到 66176。
	// 幂等：六对象齐备且字典已含 66176 则直接返回成功、不重写任何文件。
	bool ImGuiCoreGenerateKRSDataFunction(Element& Domain, Element& Range);
	extern Map ImGuiCoreGenerateKRSData;
}