#pragma once
#include"E_S_M/h.cpp/E_S_M.h"
#include"ImGuiThemeIntentionalitySuperIndex.h"

// ==========================================================================
// ImGuiTheme_Base —— 主题/配色/字体/DPI 指令层（**零 imgui 依赖**）
//
// 设计定位（设计方案 §架构定位）：知识库只提供**能力**，调用逻辑在解决方案。
// 本库不 link imgui、不碰 ImGuiContext，只做主题数据的编码/解码/应用指令生成。
//
// 数据格式（设计方案 附.3）：
//   Q_ColorSlot : [u32 项数]{[u32 槽码][u32 ARGB]}×N
//   Q_StyleVar  : [u32 项数]{[u32 变量码][f64 值]}×N
//   Q_DpiSpec   : [u32 水平DPI][u32 垂直DPI][f32 缩放]
//
// 内置预设（ThemePreset）：
//   0 = Dark（默认深色，与前端 #10141a 背景同调）
//   1 = Light
//   2 = HighContrast（高对比，色弱友好）
// ==========================================================================
namespace Q_A {

	// ===== 主题编码器 =====
	class ThemeEncoder {
	public:
		ThemeEncoder();
		~ThemeEncoder();

		// 配色：追加一项（槽码 + ARGB）。
		void AddColor(unsigned int SlotCode, unsigned int Argb);
		// 样式变量：追加一项（变量码 + 值）。
		void AddStyleVar(unsigned int VarCode, double Value);

		// 取出编码结果（自动补前导项数）。
		const unsigned char* Colors() { Flush(); return ColorBuf_; }
		unsigned int ColorsSize() { Flush(); return ColorOff_; }
		const unsigned char* Vars() { Flush(); return VarBuf_; }
		unsigned int VarsSize() { Flush(); return VarOff_; }
		unsigned int ColorCount() const { return ColorCnt_; }
		unsigned int VarCount() const { return VarCnt_; }

	private:
		void Flush();
		void GrowColors(unsigned int Need);
		void GrowVars(unsigned int Need);

		unsigned char* ColorBuf_;
		unsigned int ColorCap_;
		unsigned int ColorOff_;
		unsigned int ColorCnt_;
		unsigned char* VarBuf_;
		unsigned int VarCap_;
		unsigned int VarOff_;
		unsigned int VarCnt_;
	};

	// ===== 主题解码器 =====
	class ThemeDecoder {
	public:
		bool ParseColors(const unsigned char* Data, unsigned int Size);
		bool ParseVars(const unsigned char* Data, unsigned int Size);
		unsigned int ColorCount() const { return ColorCnt_; }
		unsigned int VarCount() const { return VarCnt_; }
		// 取第 Index 项配色；越界返回 false。
		bool ColorAt(unsigned int Index, unsigned int& SlotCode, unsigned int& Argb) const;
		// 取第 Index 项样式变量；越界返回 false。
		bool VarAt(unsigned int Index, unsigned int& VarCode, double& Value) const;

	private:
		const unsigned char* ColorBase_ = nullptr;
		unsigned int ColorSize_ = 0;
		unsigned int ColorCnt_ = 0;
		const unsigned char* VarBase_ = nullptr;
		unsigned int VarSize_ = 0;
		unsigned int VarCnt_ = 0;
	};

	// ===== 内置预设填充（供生成器与测试共用）=====
	// Preset: 0 Dark / 1 Light / 2 HighContrast。未知值按 Dark。
	void ThemeFillPreset(unsigned int Preset, ThemeEncoder& Enc);

	// ===== 原语 Map（零 imgui 依赖）=====
	namespace ImGuiThemeDetail {
		// 版本探针：Domain 忽略；Range = "imgui-theme/0.4"。
		bool ImGuiThemeVersionFunction(Element& Domain, Element& Range);
		// 生成预设主题包：Domain = {预设号 UInt}；
		// Range = {配色数 UInt, 样式变量数 UInt, 配色字节流, 样式字节流}。
		bool ThemeBuildPresetFunction(Element& Domain, Element& Range);
		// 查配色：Domain = {配色字节流, 槽码 UInt}；
		// Range = ARGB UInt（未找到返回 0）。
		bool ThemeLookupColorFunction(Element& Domain, Element& Range);
	}

	bool ImGuiThemeGenerateKRSDataFunction(Element& Domain, Element& Range);
	extern Map ImGuiThemeGenerateKRSData;
}

extern "C" {
	__declspec(dllexport) extern Q_A::Map ImGuiThemeVersion;
	__declspec(dllexport) extern Q_A::Map ThemeBuildPreset;
	__declspec(dllexport) extern Q_A::Map ThemeLookupColor;
}