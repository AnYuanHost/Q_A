#pragma once
namespace Q_A {
	namespace ImGuiCoreIntentionalitySuperIndex {
		// ImGui 核心知识库私有意向性超索引基址。
		// 选取 0x350000（3473408）：经全 65536 值 bijective base-256 编码往返
		// 实算验证通过（0 miss），零字节分布与已投产段（0x70000/0xA0000/0x2A0000）
		// 同型；仓库内 0x35xxxx 零引用（0x340000 有 3 处引用故不可用）。
		constexpr unsigned int ISIOffset = 0x350000;

		// ===== 固定基础对象码（镜像内核 ISIMI/SIID 布局）=====
		constexpr unsigned int ISIMI = 0;			// 3473408 知识库管理者对象
		constexpr unsigned int One_SuperIndex = 1;	// 3473409 第一存储页对象
		constexpr unsigned int CannedData = 2;		// 3473410 包含信息对象 / CannedData 质性码
		constexpr unsigned int SIIDI = 3;			// 3473411 意向性管理者字典对象
		constexpr unsigned int ShowStream = 4;		// ShowStream 质性码
		constexpr unsigned int BaseInformation = 4;	// 3473412 基础信息实例对象（SI 与 ShowStream 码同址无冲突）

		// ===== 镜像内核质性码（本库空间）=====
		constexpr unsigned int E_Belong_S = 38;				// 0x350026 归属标记质性
		constexpr unsigned int CoreKRSElementTable = 75;	// 0x35004B 动态链接库符号表质性
		constexpr unsigned int CoreKRSMapTable = 76;		// 0x35004C 通用映射检索符号表质性
		constexpr unsigned int CoreKRSBaseInformation = 77;	// 0x35004D 基础信息类型

		// ===== 插件对象码 =====
		constexpr unsigned int MapTable = 5;				// 3473413 通用映射符号表实例对象

		// ===== Core 库私有质性码（设计方案 B.1）=====
		// 100/101 为 UInt 或文本流质料；102/103/104 为 CannedData 数据流。
		constexpr unsigned int Q_ArtifactVersion = 100;	// 产物版本（文本流 "imgui/1.93.x"）
		constexpr unsigned int Q_ContextRef = 101;		// 上下文实例引用
		constexpr unsigned int Q_DrawDataPack = 102;		// 绘制数据包（CannedData）
		constexpr unsigned int Q_FrameStatsPack = 103;	// 帧统计包（CannedData）
		constexpr unsigned int Q_ErrorPack = 104;		// 错误包（CannedData）
		constexpr unsigned int Q_OfType = 105;			// 实例 → 类型对象
		constexpr unsigned int Q_HandleId = 106;		// 库内句柄编号（UInt）
		constexpr unsigned int Q_BackendKind = 107;		// 后端种类（0 无/1 WARP/2 硬件）
		constexpr unsigned int Q_CapabilityBits = 108;	// 能力位（UInt）

		// ===== 类型对象偏移（设计方案 B.2）=====
		constexpr unsigned int T_ContextType = 6;		// 3473414 ImGui上下文类型
		constexpr unsigned int T_DrawDataType = 7;		// 3473415 ImGui绘制数据类型
		constexpr unsigned int T_FrameStatsType = 8;	// 3473416 ImGui帧统计类型
		constexpr unsigned int T_ErrorType = 9;			// 3473417 ImGui错误报告类型

		// ===== 方案档案槽（由 SolutionArchiveWriteObjects 写）=====
		constexpr unsigned int ArchiveSlotBegin = 40;	// 3473448-3473455（8 个槽）
		constexpr unsigned int ArchiveSlotEnd = 47;

		// ===== 实例与伴随对象区（自 +48）=====
		constexpr unsigned int MainContextInstance = 48;	// 3473456 ImGui主上下文实例
		constexpr unsigned int ContextInstance = 49;		// 3473457 ImGui上下文实例
		constexpr unsigned int FrameStatsInstance = 50;		// 3473458 ImGui帧统计实例
		constexpr unsigned int ErrorInstance = 51;			// 3473459 ImGui错误报告实例
		constexpr unsigned int DrawDataInstance = 52;		// 3473460 ImGui绘制数据实例
		constexpr unsigned int ReservedInstanceBegin = 53;	// 3473461-3473471 预留

		// ===== 库内对象区间 =====
		// ObjectBegin/ObjectEnd 为 ISID 声明区间与首页空序区间端点。
		// 设计方案附.4：规划 ObjectEnd = +63（3473471），由归档实际推进。
		// 区间内缺失的对象文件在挂载扫描时被安全跳过（ISID 允许空洞）。
		constexpr unsigned int ObjectBegin = 0;	// 3473408
		constexpr unsigned int ObjectEnd = 63;	// 3473471

		// ===== 通用映射符号表键码（地图身份，库私有空间）=====
		constexpr unsigned int MapImGuiInit = 8;		// 0x350008
		constexpr unsigned int MapImGuiDestroy = 9;		// 0x350009
		constexpr unsigned int MapImGuiIsValid = 10;	// 0x35000A
		constexpr unsigned int MapImGuiNewFrame = 11;	// 0x35000B
		constexpr unsigned int MapImGuiRender = 12;		// 0x35000C

		// ===== 内核侧登记链（方案要求 66176-66180，本期只用 66176）=====
		constexpr unsigned int EntrySI = 66176;			// 登记项（KRIR 记录载体）
	}
}