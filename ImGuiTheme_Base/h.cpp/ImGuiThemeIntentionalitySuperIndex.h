#pragma once
namespace Q_A {
	namespace ImGuiThemeIntentionalitySuperIndex {
		// ImGui 主题知识库私有意向性超索引基址。
		// 选取 0x370000（3604480）：与 Core(0x350000)/Widget(0x360000) 相邻同型；
		// 经全 65536 值 bijective base-256 编码往返实算验证通过（0 miss），
		// 零字节分布与已投产段同型；仓库内 0x37xxxx 零引用。
		constexpr unsigned int ISIOffset = 0x370000;

		// ===== 固定基础对象码（镜像内核 ISIMI/SIID 布局）=====
		constexpr unsigned int ISIMI = 0;			// 3604480 知识库管理者对象
		constexpr unsigned int One_SuperIndex = 1;	// 3604481 第一存储页对象
		constexpr unsigned int CannedData = 2;		// 3604482 包含信息对象 / CannedData 质性码
		constexpr unsigned int SIIDI = 3;			// 3604483 意向性管理者字典对象
		constexpr unsigned int ShowStream = 4;		// ShowStream 质性码
		constexpr unsigned int BaseInformation = 4;	// 3604484 基础信息实例对象
		constexpr unsigned int MapTable = 5;		// 3604485 通用映射符号表实例对象

		// ===== 镜像内核质性码（本库空间）=====
		constexpr unsigned int E_Belong_S = 38;				// 0x370026
		constexpr unsigned int CoreKRSElementTable = 75;	// 0x37004B
		constexpr unsigned int CoreKRSMapTable = 76;		// 0x37004C
		constexpr unsigned int CoreKRSBaseInformation = 77;	// 0x37004D

		// ===== Theme 库私有质性码（设计方案 B.1 / 附.3）=====
		constexpr unsigned int Q_OfType = 100;		// 实例 → 类型对象
		constexpr unsigned int Q_ColorSlot = 101;	// 配色槽数组（CannedData）
		constexpr unsigned int Q_StyleVar = 102;	// 样式变量数组（CannedData）
		constexpr unsigned int Q_FontSpec = 103;	// 字体规格（文本流）
		constexpr unsigned int Q_DpiSpec = 104;		// DPI 规格（CannedData）

		// ===== 类型对象（附.3：+6 主题类型 / +7 字体规格类型）=====
		constexpr unsigned int T_ThemeType = 6;		// 3604486 主题类型
		constexpr unsigned int T_FontType = 7;		// 3604487 字体规格类型

		// ===== 实例对象（附.3：+10 主题实例 / +11 字体规格实例）=====
		constexpr unsigned int I_ThemeInstance = 10;	// 3604490 主题实例（缺省）
		constexpr unsigned int I_FontInstance = 11;		// 3604491 字体规格实例

		// ===== 方案档案槽（附.3：+40..+47 共 8 个）=====
		constexpr unsigned int ArchiveBegin = 40;	// 3604512
		constexpr unsigned int ArchiveEnd = 47;		// 3604519

		// ===== ISID / 首页空序区间端点（附.4）=====
		constexpr unsigned int ObjectBegin = 0;		// 3604480
		constexpr unsigned int ObjectEnd = 63;		// 3604543

		// ===== 内核登记项 =====
		// 实测：Core 66176、Widget 66181，故 Theme 取 66186-66190。
		constexpr unsigned int EntrySI = 66186;
		constexpr unsigned int StartInfoSI = 66187;
		constexpr unsigned int DllSI = 66188;
		constexpr unsigned int FolderSI = 66189;
		constexpr unsigned int RelativeSI = 66190;

		// ===== 依赖（DependOrder，写进 KRIR tag 6）=====
		constexpr unsigned int DependBootstrap = 65595;
		constexpr unsigned int DependCore = 66176;
		constexpr unsigned int DependWidget = 66181;
	}
}