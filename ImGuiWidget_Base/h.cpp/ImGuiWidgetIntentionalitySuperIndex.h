#pragma once
namespace Q_A {
	namespace ImGuiWidgetIntentionalitySuperIndex {
		// ImGui 控件知识库私有意向性超索引基址。
		// 选取 0x360000（3538944）：与 Core(0x350000)/Theme(0x370000) 相邻同型；
		// 经全 65536 值 bijective base-256 编码往返实算验证通过（0 miss），
		// 零字节分布与已投产段同型；仓库内 0x36xxxx 零引用。
		constexpr unsigned int ISIOffset = 0x360000;

		// ===== 固定基础对象码（镜像内核 ISIMI/SIID 布局）=====
		constexpr unsigned int ISIMI = 0;			// 3538944 知识库管理者对象
		constexpr unsigned int One_SuperIndex = 1;	// 3538945 第一存储页对象
		constexpr unsigned int CannedData = 2;		// 3538946 包含信息对象 / CannedData 质性码
		constexpr unsigned int SIIDI = 3;			// 3538947 意向性管理者字典对象
		constexpr unsigned int ShowStream = 4;		// ShowStream 质性码
		constexpr unsigned int BaseInformation = 4;	// 3538948 基础信息实例对象
		constexpr unsigned int MapTable = 5;		// 3538949 通用映射符号表实例对象

		// ===== 镜像内核质性码（本库空间）=====
		constexpr unsigned int E_Belong_S = 38;				// 0x360026 归属标记质性
		constexpr unsigned int CoreKRSElementTable = 75;	// 0x36004B
		constexpr unsigned int CoreKRSMapTable = 76;		// 0x36004C
		constexpr unsigned int CoreKRSBaseInformation = 77;	// 0x36004D

		// ===== Widget 库私有质性码（设计方案 B.1 / 附.2）=====
		constexpr unsigned int Q_OfType = 100;			// 实例 → 类型对象
		constexpr unsigned int Q_WidgetKind = 101;		// 控件种类（UInt）
		constexpr unsigned int Q_WidgetParam = 102;		// 指令块（CannedData 参数包）
		constexpr unsigned int Q_ResultKind = 103;		// 结果种类（UInt）
		constexpr unsigned int Q_LayoutRole = 104;		// 布局角色（UInt）

		// ===== 类型对象（附.2：+6 控件指令类型 / +7 布局指令类型）=====
		constexpr unsigned int T_WidgetCmdType = 6;		// 3538950 控件指令类型
		constexpr unsigned int T_LayoutCmdType = 7;		// 3538951 布局指令类型

		// ===== 实例对象（附.2：+10 控件指令表 / +11 布局指令表 / +24 控件注册表）=====
		constexpr unsigned int I_WidgetCmdTable = 10;	// 3538954 控件指令表实例
		constexpr unsigned int I_LayoutCmdTable = 11;	// 3538955 布局指令表实例
		constexpr unsigned int I_WidgetRegistry = 24;	// 3538968 控件注册表

		// ===== 方案档案槽（附.2：+40..+47 共 8 个）=====
		constexpr unsigned int ArchiveBegin = 40;		// 3538984
		constexpr unsigned int ArchiveEnd = 47;			// 3538991

		// ===== 指令类型码（附.2 指令块格式）=====
		constexpr unsigned int ParamUInt = 1;
		constexpr unsigned int ParamInt = 2;
		constexpr unsigned int ParamDouble = 3;
		constexpr unsigned int ParamString = 4;	// 含 NUL
		constexpr unsigned int ParamBool = 5;

		// ===== 控键码（与 Core 原语 Map 一一对应）=====
		constexpr unsigned int CmdBegin = 1;
		constexpr unsigned int CmdEnd = 2;
		constexpr unsigned int CmdText = 3;
		constexpr unsigned int CmdButton = 4;
		constexpr unsigned int CmdInputText = 5;
		constexpr unsigned int CmdCheckbox = 6;
		constexpr unsigned int CmdSliderInt = 7;
		constexpr unsigned int CmdSliderFloat = 8;
		constexpr unsigned int CmdSeparator = 9;
		constexpr unsigned int CmdSameLine = 10;
		constexpr unsigned int CmdIndent = 11;
		constexpr unsigned int CmdTree = 12;
		constexpr unsigned int CmdTreePop = 13;
		constexpr unsigned int CmdSetNextSize = 14;

		// ===== 内核登记项 =====
		// 实测 tools/_krs_objects.json 的 index：Core 占 66176，
		// 故 widget 紧随其后取 66181-66185（设计方案 A 节）。
		constexpr unsigned int EntrySI = 66181;
		constexpr unsigned int StartInfoSI = 66182;
		constexpr unsigned int DllSI = 66183;
		constexpr unsigned int FolderSI = 66184;
		constexpr unsigned int RelativeSI = 66185;

		// ===== ISID / 首页空序区间端点（设计方案附.4）=====
		// ObjectEnd 为规划上界，由归档实际推进。
		constexpr unsigned int ObjectBegin = 0;		// 3538944
		constexpr unsigned int ObjectEnd = 63;		// 3539007

		// ===== 依赖（DependOrder，写进 KRIR tag 6）=====
		constexpr unsigned int DependBootstrap = 65595;
		constexpr unsigned int DependCore = 66176;
	}
}