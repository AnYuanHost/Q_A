#pragma once
#include"E_S_M/h.cpp/E_S_M.h"
#include"ImGuiWidgetIntentionalitySuperIndex.h"

// ==========================================================================
// ImGuiWidget_Base —— 控件/布局指令层（**零 imgui 依赖**）
//
// 设计定位（设计方案 §架构定位）：
//   知识库只提供**能力**，调用逻辑在解决方案（.lan/.pi）里。
//   本库不 link imgui、不碰 ImGuiContext，只做「中立指令块」的生产/解析：
//   脚本写指令 → 本库编码成字节块 → ImGuiCore_Base 解释执行。
//
// 指令块格式（设计方案 附.2）：
//   [u32 指令数]
//     { [u32 控键码] [u32 参数个数] [ {u32 类型码, u32 长度, 载荷} ] }
//
// 三期任务同时要求**实证该层是否划算**：见 ImGuiWidgetTestMain.cpp 末尾
// 的「指令层 vs 直调」代码量对比。
// ==========================================================================
namespace Q_A {

	// ===== 指令编码器：把参数追加进一个字节块 =====
	// 用法：Begin() → 逐个 AddXxx() → NextCmd() → ... → End()
	// 每个参数的字节布局：{u32 类型码, u32 长度, 载荷}
	class WidgetCmdEncoder {
	public:
		WidgetCmdEncoder();
		~WidgetCmdEncoder();

		// 开始一条新指令（控键码见 CmdXxx 常量）。
		void NextCmd(unsigned int CmdCode);
		// 参数追加（类型码 + 长度 + 载荷）。
		void AddUInt(unsigned int Value);
		void AddInt(int Value);
		void AddDouble(double Value);
		void AddString(const char* Text);
		void AddBool(bool Value);

		// 回填当前指令的参数个数。NextCmd 与三个取值函数内部都会调用，
		// 保证最后一条指令的参数个数不会遗落为 0。
		void FlushParams();

		// 取出完整字节块（含前导 u32 指令数）。调用方负责 CopyElement。
		const unsigned char* Data() { FlushParams(); return Buffer_; }
		unsigned int Size() { FlushParams(); return Offset_; }
		unsigned int CmdCount() { FlushParams(); return CmdCount_; }

	private:
		void Grow(unsigned int Need);
		void AppendRaw(const void* Src, unsigned int Len);

		unsigned char* Buffer_;
		unsigned int Capacity_;
		unsigned int Offset_;
		unsigned int CmdCount_;
		// 当前指令的参数个数写在控键码之后，故先占位、NextCmd 时回填。
		unsigned int ParamCountPos_;
		unsigned int ParamCount_;
	};

	// ===== 指令解码器：遍历字节块 =====
	struct WidgetCmdParam {
		unsigned int TypeCode;
		unsigned int Length;
		const unsigned char* Payload;
	};

	struct WidgetCmdItem {
		unsigned int CmdCode;
		unsigned int ParamCount;
		const unsigned char* ParamBase;	// 指向第一个参数（自身可再遍历）
	};

	class WidgetCmdDecoder {
	public:
		// Data 必须指向完整指令块（含前导 u32 指令数）。
		// 返回 false 表示格式非法（长度越界/类型码未知）。
		bool Parse(const unsigned char* Data, unsigned int Size);
		unsigned int CmdCount() const { return CmdCount_; }
		// 读第 Index 条指令；越界返回 false。
		bool CmdAt(unsigned int Index, WidgetCmdItem& Out) const;
		// 遍历某条指令的第 ParamIndex 个参数；越界返回 false。
		bool ParamAt(const WidgetCmdItem& Cmd, unsigned int ParamIndex, WidgetCmdParam& Out) const;
		// 便捷取值（类型不符返回 Default）。
		unsigned int AsUInt(const WidgetCmdParam& P, unsigned int Default) const;
		int AsInt(const WidgetCmdParam& P, int Default) const;
		double AsDouble(const WidgetCmdParam& P, double Default) const;
		bool AsBool(const WidgetCmdParam& P, bool Default) const;
		// AsString 返回指向载荷的指针（含 NUL）；调用方不负责释放。
		const char* AsString(const WidgetCmdParam& P) const;

	private:
		const unsigned char* Base_;
		unsigned int Size_;
		unsigned int CmdCount_;
	};

	// ===== 原语 Map 声明（全部零 imgui 依赖）=====
	namespace ImGuiWidgetDetail {
		// 指令块编码：Domain = {控键码 UInt, 参数序列}；
		// Range = 编码后的字节流元素（含前导 u32 指令数）。
		bool WidgetEncodeCmdFunction(Element& Domain, Element& Range);
		// 指令块解码自检：Domain = {字节流元素}；
		// Range = {指令数 UInt, 首条控键码 UInt}（越界/非法返回 false）。
		bool WidgetDecodeCmdFunction(Element& Domain, Element& Range);
		// 版本探针：Domain 忽略；Range = "imgui-widget/0.3"。
		bool ImGuiWidgetVersionFunction(Element& Domain, Element& Range);
	}

	// 生成器（幂等）：写 KRS\ImGuiWidget_KRS\ 六基础对象 + merged.txt，
	// 并向内核 KRS_Base 追加登记项 66181（v2 字典流）。
	bool ImGuiWidgetGenerateKRSDataFunction(Element& Domain, Element& Range);
	extern Map ImGuiWidgetGenerateKRSData;
}

extern "C" {
	__declspec(dllexport) extern Q_A::Map ImGuiWidgetVersion;
	__declspec(dllexport) extern Q_A::Map WidgetEncodeCmd;
	__declspec(dllexport) extern Q_A::Map WidgetDecodeCmd;
}