#pragma once
namespace Q_A {
	namespace ZeroPollingRunIntentionalitySuperIndex {
		// 零轮询机运行知识库私有超索引基址。
		// 0x390000（3735552），紧接概念库 0x380000 段之后；
		// 经全 65536 值 bijective base-256 编码往返实算验证（0 miss）。
		constexpr unsigned int ISIOffset = 0x390000;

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
		constexpr unsigned int Q_HandleId = 100;		// 子机句柄号（UInt）
		constexpr unsigned int Q_RoundCount = 101;		// 已泵轮次（UInt）
		constexpr unsigned int Q_ErrorCode = 102;		// 错误码（UInt）
		constexpr unsigned int Q_ErrorText = 103;		// 错误文本（文本流）
		constexpr unsigned int Q_OfType = 105;
		constexpr unsigned int Q_Running = 106;			// 驱动线程在跑（Bool 4B）
		constexpr unsigned int Q_ExitLatch = 107;		// 退出闩已置（Bool 4B）

		// ===== 类型对象 =====
		constexpr unsigned int T_SubZpd = 6;			// 3735558 子零轮询机实例类型
		constexpr unsigned int T_RunStats = 7;			// 3735559 运行统计类型
		constexpr unsigned int T_RunError = 8;			// 3735560 运行错误类型

		// ===== 归档槽（由 SolutionArchiveWriteObjects 写）=====
		constexpr unsigned int ArchiveSlotBegin = 40;
		constexpr unsigned int ArchiveSlotEnd = 47;

		// ===== 实例区（自 +48）=====
		constexpr unsigned int InstanceBegin = 48;

		// ===== 库内对象区间 =====
		constexpr unsigned int ObjectBegin = 0;
		constexpr unsigned int ObjectEnd = 63;

		// ===== 通用映射符号表键码（库私有空间）=====
		constexpr unsigned int MapZeroPollingVersion = 8;	// 0x390008
		constexpr unsigned int MapSubZpdCreate = 9;
		constexpr unsigned int MapSubZpdStart = 10;
		constexpr unsigned int MapSubZpdStop = 11;
		constexpr unsigned int MapSubZpdDestroy = 12;
		constexpr unsigned int MapSubZpdStep = 13;
		constexpr unsigned int MapSubZpdStatus = 14;
		constexpr unsigned int MapSubZpdIsValid = 15;
		constexpr unsigned int MapSubZpdMountKRS = 16;
		constexpr unsigned int MapSubZpdShareContext = 17;
		constexpr unsigned int MapSubZpdListContexts = 18;
		constexpr unsigned int MapSubZpdPrivateMap = 19;

		// ===== 内核侧登记链 =====
		constexpr unsigned int EntrySI = 66192;

		// ===== 子机域/返回约定 =====
		namespace SubZpdCreate_Domain {
			constexpr unsigned int SZCD_EES = 0;		// 共享总元素检索器
			constexpr unsigned int SZCD_Name = 1;		// 子机名流（GBK 含 NUL）
			constexpr unsigned int SZCD_Capacity = 2;	// 保留容量（UInt，本版忽略）
		}

		namespace SubZpdStatus_Order {
			constexpr unsigned int SZSO_Valid = 0;		// Bool
			constexpr unsigned int SZSO_Running = 1;	// Bool
			constexpr unsigned int SZSO_Exit = 2;		// Bool
			constexpr unsigned int SZSO_RecState = 3;	// UInt 递归状态
			constexpr unsigned int SZSO_QfmEnd = 4;		// UInt 业务图节点数
			constexpr unsigned int SZSO_SlmEnd = 5;		// UInt 解决方案数
			constexpr unsigned int SZSO_PdEnd = 6;		// UInt 在册轮询机数
			constexpr unsigned int SZSO_Rounds = 7;		// UInt 已泵轮次
			constexpr unsigned int SZSO_Contexts = 8;
			constexpr unsigned int SZSO_LastError = 9;
			constexpr unsigned int SZSO_EesOwn = 10;	// 1 = EES 独立（Create 时判定）
			constexpr unsigned int SZSO_OrderNumber = 11;
		}

		// SubZpdMountKRS：在子机 EES 上独立挂载一个知识库（通道 B）
		namespace SubZpdMountKRS_Domain {
			constexpr unsigned int SZMKD_Handle = 0;	// 子机句柄
			constexpr unsigned int SZMKD_Folder = 1;	// 库字典对象 SI（UInt，由本库解码成 ISID）
		}

		// SubZpdShareContext：共享宿主一个只读语境（通道 A）
		namespace SubZpdShareContext_Domain {
			constexpr unsigned int SZSCD_Handle = 0;	// 子机句柄
			constexpr unsigned int SZSCD_ContextSI = 1;	// 宿主语境 SI
		}

		// SubZpdListContexts：逐项 {语境号, 是否共享, 来源}
		namespace SubZpdListContexts_Order {
			constexpr unsigned int SZLC_ContextNo = 0;	// UInt 子机侧语境号
			constexpr unsigned int SZLC_Shared = 1;		// Bool 是否共享自宿主
			constexpr unsigned int SZLC_Origin = 2;		// UInt 0=自建 / 1=共享
			constexpr unsigned int SZLC_OrderNumber = 3;
		}

		// SubZpdPrivateMap：向子机私有映射集注册
		namespace SubZpdPrivateMap_Domain {
			constexpr unsigned int SZPMD_Handle = 0;	// 子机句柄
			constexpr unsigned int SZPMD_Name = 1;		// 键名流（GBK 含 NUL）
			constexpr unsigned int SZPMD_Map = 2;		// Map 视图（Size == sizeof(Map)）
		}

		// SubZpdCreate 诊断码（Range 为句柄，0 = 失败）
		namespace SubZpdCreateCode {
			constexpr unsigned int Ok = 0;
			constexpr unsigned int NoHostUMS = 1;	// 未 AttachHost
			constexpr unsigned int BadEnvironment = 2;	// 宿主 Environment 形状不对
			constexpr unsigned int AssembleFailed = 3;	// 引擎装配异常
		}

		// SubZpdStep 返回码
		namespace SubZpdStepCode {
			constexpr unsigned int Ok = 0;			// 正常泵完一轮
			constexpr unsigned int BadHandle = 1;	// 句柄无效
			constexpr unsigned int Running = 2;		// 驱动线程在跑，禁止同步步进
			constexpr unsigned int PhaseFault = 3;	// 相位内 AV（已隔离，机件图可能受损）
			constexpr unsigned int PhaseThrow = 4;	// 相位内 C++ 异常（常见于引擎自己的形状校验拒绝）
		}
	}
}