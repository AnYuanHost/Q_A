// QaGuiTheme —— 前端视觉复刻（琥珀磷光工业终端风）
//
// 数据来源：前端网页/app/web/css/style.css 的 :root 变量与各组件规则，
// 逐项映射到 ImGuiCol_* 与 ImGuiStyleVar_*。
//
// 为什么要在 GUI 里重做一遍，而不是「看起来差不多就行」：
// 前端那套配色的关键不是某一个颜色，而是**层次关系**——
// 背景 #0b0e11 < 抬升 #10141a < 面板 #0e1216，边框 #1d242c 极暗只在需要时
// 显出分隔，而琥珀 #f2a93b 只用在「当前项/强调/数字」上。
// 若把琥珀用在普通文字，整个界面会变成一片橙，反而失去焦点。
#pragma once

#include <Windows.h>
#include <cstdio>
#include <string>

namespace QaGuiTheme {

	// ===== 前端设计系统（与 css/style.css :root 一致）=====
	namespace Color {
		constexpr unsigned int Bg          = 0xFF0B0E11;	// --bg
		constexpr unsigned int BgRaise     = 0xFF10141A;	// --bg-raise
		constexpr unsigned int BgPanel     = 0xFF0E1216;	// --bg-panel
		constexpr unsigned int Line        = 0xFF1D242C;	// --line
		constexpr unsigned int LineStrong  = 0xFF2A333D;	// --line-strong
		constexpr unsigned int Ink         = 0xFFE8E4DB;	// --ink
		constexpr unsigned int InkDim      = 0xFF9AA3AD;	// --ink-dim
		constexpr unsigned int InkFaint    = 0xFF5C6670;	// --ink-faint
		constexpr unsigned int Amber       = 0xFFF2A93B;	// --amber
		constexpr unsigned int AmberHot    = 0xFFFFC76B;	// --amber-hot
		constexpr unsigned int AmberDeep   = 0xFFB97C1E;	// --amber-deep
		constexpr unsigned int Danger      = 0xFFE05D4B;	// --danger
		constexpr unsigned int Ok          = 0xFF57C98B;	// --ok
	}

	// 带 alpha 的辅助（ARGB，A 在高字节）
	constexpr unsigned int WithAlpha(unsigned int Rgb, unsigned int A)
	{
		return (A << 24) | (Rgb & 0x00FFFFFF);
	}

	// ===== 色槽表：{ImGuiCol_*, ARGB} =====
	// 顺序无关，逐条 apply。
	struct ColorPair { unsigned int Slot; unsigned int Argb; };

	inline const ColorPair* Colors(unsigned int& Count)
	{
		// 局部 static：只构造一次，避免每帧重建 60+ 项。
		// **编号必须与 ThirdParty/imgui/imgui.h 的 ImGuiCol_ 枚举顺序逐项一致**，
		// 不能凭记忆写——1.93 在 CheckMark 之后插入了 CheckboxSelectedBg、
		// 在 ResizeGripActive 之后插入了 InputTextCursor，
		// 我第一版凭印象编号，从第 19 项起全部错位，
		// 结果 63 项里 2 项越界被拒、其余 61 项颜色全落到错误的槽上
		// （而且完全不报错，只是「配色不对」）。
		static const ColorPair Table[] = {
			{ 0  /*Text*/,                  Color::Ink },
			// 普通文字用 --ink（暖白），不用琥珀：琥珀只留给强调，
			// 否则整屏发橙，反而看不出哪个是当前项。
			{ 1  /*TextDisabled*/,          Color::InkFaint },
			{ 2  /*WindowBg*/,              Color::Bg },
			{ 3  /*ChildBg*/,               Color::BgPanel },
			{ 4  /*PopupBg*/,               0xFF161B22 },
			{ 5  /*Border*/,                Color::Line },
			{ 6  /*BorderShadow*/,          0x00000000 },
			{ 7  /*FrameBg*/,               Color::BgRaise },
			{ 8  /*FrameBgHovered*/,        0xFF161C23 },
			{ 9  /*FrameBgActive*/,         WithAlpha(Color::Amber, 0x22) },
			{ 10 /*TitleBg*/,               Color::BgRaise },
			{ 11 /*TitleBgActive*/,         Color::BgRaise },
			{ 12 /*TitleBgCollapsed*/,      Color::BgPanel },
			{ 13 /*MenuBarBg*/,             Color::BgPanel },
			{ 14 /*ScrollbarBg*/,           0xFF0D1115 },
			{ 15 /*ScrollbarGrab*/,         0xFF2A333D },
			{ 16 /*ScrollbarGrabHovered*/,  0xFF3A4552 },
			{ 17 /*ScrollbarGrabActive*/,   Color::AmberDeep },
			{ 18 /*CheckMark*/,             Color::Amber },
			{ 19 /*CheckboxSelectedBg*/,    WithAlpha(Color::Amber, 0x2E) },
			{ 20 /*SliderGrab*/,            Color::Amber },
			{ 21 /*SliderGrabActive*/,      Color::AmberHot },
			{ 22 /*Button*/,                0xFF1A2029 },
			{ 23 /*ButtonHovered*/,         WithAlpha(Color::Amber, 0x2E) },
			{ 24 /*ButtonActive*/,          WithAlpha(Color::Amber, 0x4A) },
			{ 25 /*Header*/,                WithAlpha(Color::Amber, 0x1F) },
			{ 26 /*HeaderHovered*/,         WithAlpha(Color::Amber, 0x38) },
			{ 27 /*HeaderActive*/,          WithAlpha(Color::Amber, 0x55) },
			{ 28 /*Separator*/,             Color::LineStrong },
			{ 29 /*SeparatorHovered*/,      Color::Amber },
			{ 30 /*SeparatorActive*/,       Color::AmberHot },
			{ 31 /*ResizeGrip*/,            WithAlpha(Color::Amber, 0x10) },
			{ 32 /*ResizeGripHovered*/,     WithAlpha(Color::Amber, 0x40) },
			{ 33 /*ResizeGripActive*/,      WithAlpha(Color::Amber, 0x70) },
			{ 34 /*InputTextCursor*/,       Color::Amber },
			{ 35 /*TabHovered*/,            WithAlpha(Color::Amber, 0x30) },
			{ 36 /*Tab*/,                   0xFF12171D },
			{ 37 /*TabSelected*/,           Color::BgRaise },
			{ 38 /*TabSelectedOverline*/,   Color::Amber },
			{ 39 /*TabDimmed*/,             0xFF0F1419 },
			{ 40 /*TabDimmedSelected*/,     0xFF141A20 },
			{ 41 /*TabDimmedSelectedOverline*/, 0xFF3A4552 },
			{ 42 /*PlotLines*/,             Color::InkDim },
			{ 43 /*PlotLinesHovered*/,      Color::Amber },
			{ 44 /*PlotHistogram*/,         Color::Ok },
			{ 45 /*PlotHistogramHovered*/,  Color::Amber },
			{ 46 /*TableHeaderBg*/,         0xFF141A21 },
			{ 47 /*TableBorderStrong*/,     Color::LineStrong },
			{ 48 /*TableBorderLight*/,      Color::Line },
			{ 49 /*TableRowBg*/,            0x00000000 },
			{ 50 /*TableRowBgAlt*/,         WithAlpha(Color::BgRaise, 0x66) },
			{ 51 /*TextLink*/,              Color::Amber },
			{ 52 /*TextSelectedBg*/,        WithAlpha(Color::Amber, 0x55) },
			{ 53 /*TreeLines*/,             0xFF2A333D },
			{ 54 /*DragDropTarget*/,        Color::AmberHot },
			{ 55 /*DragDropTargetBg*/,      WithAlpha(Color::Amber, 0x22) },
			{ 56 /*UnsavedMarker*/,         Color::Amber },
			{ 57 /*NavCursor*/,             Color::Amber },
			{ 58 /*NavWindowingHighlight*/, WithAlpha(Color::AmberHot, 0xCC) },
			{ 59 /*NavWindowingDimBg*/,     WithAlpha(Color::Bg, 0x99) },
			{ 60 /*ModalWindowDimBg*/,      WithAlpha(Color::Bg, 0xCC) },
		};
		Count = (unsigned int)(sizeof(Table) / sizeof(Table[0]));
		return Table;
	}

	// ===== 样式变量表：{自定义变量码, 值} =====
	// 变量码约定见 ImGuiCore 的 ImGuiSetStyleVarFunction（刻意不用
	// ImGuiStyleVar_ 原值：那枚举随版本变动，自定义编号才能保证库升级后脚本不炸）。
	struct VarPair { unsigned int Code; double Value; };

	inline const VarPair* Vars(unsigned int& Count)
	{
		static const VarPair Table[] = {
			{ 0  /*Alpha*/,                 1.0 },
			// 前端间距节奏是 4px：framePadding 5,4 / itemSpacing 8,6
			{ 1  /*FramePadding.x*/,        8.0 },
			{ 2  /*FramePadding.y*/,        5.0 },
			{ 3  /*WindowRounding*/,        0.0 },	// 前端是直角为主，圆角只给卡片
			{ 4  /*FrameRounding*/,         5.0 },
			{ 5  /*ItemSpacing.x*/,         8.0 },
			{ 6  /*ItemSpacing.y*/,         6.0 },
			{ 7  /*WindowPadding.x*/,       16.0 },
			{ 8  /*WindowPadding.y*/,       14.0 },
			{ 9  /*WindowBorderSize*/,      1.0 },
			{ 10 /*FrameBorderSize*/,       1.0 },
			{ 11 /*ChildBorderSize*/,       1.0 },
			{ 12 /*PopupRounding*/,         8.0 },
			{ 13 /*TabRounding*/,           4.0 },
			{ 14 /*ScrollbarRounding*/,     6.0 },
			{ 15 /*ScrollbarSize*/,         12.0 },
			{ 16 /*GrabMinSize*/,           10.0 },
			{ 17 /*CellPadding.x*/,         8.0 },
			{ 18 /*CellPadding.y*/,         5.0 },
			{ 19 /*SeparatorTextBorderSize*/, 1.0 },
			{ 20 /*DisabledAlpha*/,         0.45 },
		};
		Count = (unsigned int)(sizeof(Table) / sizeof(Table[0]));
		return Table;
	}
}