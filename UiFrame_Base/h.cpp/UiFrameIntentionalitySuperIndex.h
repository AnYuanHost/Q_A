#pragma once

#include<string>
#include<mutex>
namespace Q_A {
	namespace UiFrameIntentionalitySuperIndex {
		// 界面框架知识库私有超索引基址。
		// 0x3C0000（3932160），接监控库 0x3B0000 段之后。
		constexpr unsigned int ISIOffset = 0x3C0000;

		// ===== 固定基础对象码（镜像内核 ISIMI/SIID 布局）=====
		constexpr unsigned int ISIMI = 0;
		constexpr unsigned int One_SuperIndex = 1;
		constexpr unsigned int CannedData = 2;
		constexpr unsigned int SIIDI = 3;
		constexpr unsigned int ShowStream = 4;
		constexpr unsigned int BaseInformation = 4;

		// ===== 镜像内核质性码（本库空间）=====
		constexpr unsigned int E_Belong_S = 38;
		constexpr unsigned int CoreKRSElementTable = 75;
		constexpr unsigned int CoreKRSMapTable = 76;
		constexpr unsigned int CoreKRSBaseInformation = 77;

		// ===== 插件对象码 =====
		constexpr unsigned int MapTable = 5;

		// ===== 本库私有质性码 =====
		constexpr unsigned int Q_UiKind = 100;		// 组件类型（UInt）
		constexpr unsigned int Q_UiId = 101;		// 稳定标识（文本流）
		constexpr unsigned int Q_UiTitle = 102;		// 显示名（文本流）
		constexpr unsigned int Q_UiAttrKey = 103;	// 属性键（文本流）
		constexpr unsigned int Q_UiAttrValue = 104;	// 属性值（文本流）
		constexpr unsigned int Q_UiFlags = 105;		// 位标志（UInt）
		constexpr unsigned int Q_Note = 106;		// 说明（文本流）

		// ===== 类型对象码（与基础对象 0..5 错开）=====
		constexpr unsigned int T_UiNode = 6;		// 界面节点
		constexpr unsigned int T_UiAttr = 7;		// 界面属性
		constexpr unsigned int T_UiFrame = 8;		// 界面框架
		constexpr unsigned int T_UiInspire = 9;		// 启发工作项

		// ===== 库内对象区间 =====
		constexpr unsigned int ObjectBegin = 0;
		constexpr unsigned int ObjectEnd = 63;

		// ===== 通用映射符号表键码（库私有空间）=====
		constexpr unsigned int MapUiFrameVersion = 8;		// 0x3C0008
		constexpr unsigned int MapUiFrameIde = 9;
		constexpr unsigned int MapUiFrameFromSpec = 10;
		constexpr unsigned int MapUiFrameValidate = 11;
		constexpr unsigned int MapUiFrameFlatten = 12;
		constexpr unsigned int MapUiFrameInspire = 13;
		constexpr unsigned int MapUiFrameFind = 14;
		constexpr unsigned int MapUiFrameFromTable = 15;

		// ===== 内核侧登记链 =====
		constexpr unsigned int EntrySI = 66195;

		// ===== 组件类型（Kind）=====
		// 只收录「能直接映射到现有 ImGui 原语」的种类；
		// Table/Tabs/Splitter/ScrollRegion 用 20..23，与渲染库编号对齐。
		namespace UiKind {
			constexpr unsigned int Root = 0;		// 根容器（只承载子节点）
			constexpr unsigned int Panel = 1;		// ImGuiBegin/End
			constexpr unsigned int Text = 2;		// ImGuiText/Fmt
			constexpr unsigned int Button = 3;		// ImGuiButton
			constexpr unsigned int InputText = 4;	// ImGuiInputText
			constexpr unsigned int Checkbox = 5;	// ImGuiCheckbox
			constexpr unsigned int SliderInt = 6;	// ImGuiSliderInt
			constexpr unsigned int SliderFloat = 7;	// ImGuiSliderFloat
			constexpr unsigned int Separator = 8;	// ImGuiSeparator
			constexpr unsigned int Row = 9;			// ImGuiSameLine（横排容器）
			constexpr unsigned int Indent = 10;		// ImGuiIndent（缩进容器）
			constexpr unsigned int Tree = 11;		// ImGuiTree/TreePop
			constexpr unsigned int KindMax = 11;

			// 预留（框架库可声明，渲染库本轮不支持——会被计入 skipped 并列出名）
			constexpr unsigned int Table = 20;
			constexpr unsigned int Tabs = 21;
			constexpr unsigned int Splitter = 22;
			constexpr unsigned int ScrollRegion = 23;
			// 表格行与单页：Table 只有 Begin/End 不够——不推进行就全挤在一格里，
			// Tabs 只有 Begin/End 则没有单页可放内容。
			constexpr unsigned int TableRow = 24;
			constexpr unsigned int TabItem = 25;
			// 26..29：前端排版所需（大标题/换行文本/可选中项/间隔）
			constexpr unsigned int TextSized = 26;
			constexpr unsigned int TextWrapped = 27;
			constexpr unsigned int Selectable = 28;
			constexpr unsigned int Dummy = 29;
			constexpr unsigned int SeparatorText = 30;
			constexpr unsigned int InputMultiline = 31;
			// 32..35：画布绘图（图谱用）
			constexpr unsigned int Canvas = 32;
			constexpr unsigned int DrawLine = 33;
			constexpr unsigned int DrawCircle = 34;
			constexpr unsigned int DrawText = 35;
			constexpr unsigned int KindMaxExt = 36;	// 36 = DrawTriangle（边箭头）
		}

		// Kind → 名称流（供报告与诊断；未认识的返回 nullptr）
		inline const char* UiKindName(unsigned int K)
		{
			switch (K) {
			case UiKind::Root: return "Root";
			case UiKind::Panel: return "Panel";
			case UiKind::Text: return "Text";
			case UiKind::Button: return "Button";
			case UiKind::InputText: return "InputText";
			case UiKind::Checkbox: return "Checkbox";
			case UiKind::SliderInt: return "SliderInt";
			case UiKind::SliderFloat: return "SliderFloat";
			case UiKind::Separator: return "Separator";
			case UiKind::Row: return "Row";
			case UiKind::Indent: return "Indent";
			case UiKind::Tree: return "Tree";
			case UiKind::Table: return "Table";
			case UiKind::Tabs: return "Tabs";
			case UiKind::Splitter: return "Splitter";
			case UiKind::ScrollRegion: return "ScrollRegion";
			case UiKind::TableRow: return "TableRow";
			case UiKind::TabItem: return "TabItem";
			case UiKind::TextSized: return "TextSized";
			case UiKind::TextWrapped: return "TextWrapped";
			case UiKind::Selectable: return "Selectable";
			case UiKind::Dummy: return "Dummy";
			case UiKind::SeparatorText: return "SeparatorText";
			case UiKind::InputMultiline: return "InputMultiline";
			case UiKind::Canvas: return "Canvas";
			case UiKind::DrawLine: return "DrawLine";
			case UiKind::DrawCircle: return "DrawCircle";
			case UiKind::DrawText: return "DrawText";
			default: return nullptr;
			}
		}

		// 名称 → Kind（DSL 解析用；未认识返回 UINT_MAX）
		inline unsigned int UiKindFromName(const std::string& N)
		{
			for (unsigned int K = 0; K <= UiKind::KindMax; K++) {
				const char* S = UiKindName(K);
				if (S != nullptr && N == S) return K;
			}
			if (N == "Table") return UiKind::Table;
			if (N == "Tabs") return UiKind::Tabs;
			if (N == "Splitter") return UiKind::Splitter;
			if (N == "ScrollRegion") return UiKind::ScrollRegion;
			if (N == "TableRow") return UiKind::TableRow;
			if (N == "TabItem") return UiKind::TabItem;
			if (N == "TextSized") return UiKind::TextSized;
			if (N == "TextWrapped") return UiKind::TextWrapped;
			if (N == "Selectable") return UiKind::Selectable;
			if (N == "Dummy") return UiKind::Dummy;
			if (N == "SeparatorText") return UiKind::SeparatorText;
			return UINT_MAX;
		}

		// ===== 节点序槽位（固定 6 槽）=====
		// 固定槽而不是任意 key-value：渲染侧读取要常数时间、无解析、无歧义；
		// 可变的部分放进 Attrs。与 Monitor 的规则序同构，维护习惯一致。
		namespace UiNode_Order {
			constexpr unsigned int UN_Kind = 0;			// UInt
			constexpr unsigned int UN_Id = 1;			// 文本流（含 NUL）
			constexpr unsigned int UN_Title = 2;		// 文本流（含 NUL）
			constexpr unsigned int UN_Attrs = 3;		// Order of Order {Key, Value}
			constexpr unsigned int UN_Children = 4;		// Order of 同构节点
			constexpr unsigned int UN_Flags = 5;		// UInt
			constexpr unsigned int UN_OrderNumber = 6;
		}

		// 属性对槽位
		namespace UiAttr_Order {
			constexpr unsigned int UA_Key = 0;
			constexpr unsigned int UA_Value = 1;
			constexpr unsigned int UA_OrderNumber = 2;
		}

		// ===== 位标志 =====
		namespace UiFlags {
			constexpr unsigned int Visible = 0x1;
			constexpr unsigned int ReadOnly = 0x2;
			constexpr unsigned int Collapsed = 0x4;
			// 本节点已作为启发节点投递（由 UiFrameInspire 置位，防重复投递）。
			// 这是框架库与捕获方的交接标记。
			constexpr unsigned int Inspire = 0x8;
		}

		// ===== 错误码（每个提前返回点独立，维持「LastError=0 即没进函数体」判据）=====
		namespace UiFrameError {
			constexpr unsigned int Ok = 0;
			constexpr unsigned int BadDomain = 11;
			constexpr unsigned int BadShape = 12;
			constexpr unsigned int BadSpec = 13;
			constexpr unsigned int Throw = 14;
		}
	}
}