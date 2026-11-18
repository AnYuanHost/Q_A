#pragma once
namespace Q_A {
	namespace UiRenderIntentionalitySuperIndex {
		// 界面渲染知识库私有超索引基址。
		// 0x3D0000（3997696），接界面框架库 0x3C0000 段之后。
		constexpr unsigned int ISIOffset = 0x3D0000;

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
		constexpr unsigned int Q_RenderCount = 100;	// 累计渲染次数（UInt）
		constexpr unsigned int Q_SkipCount = 101;	// 累计跳过数（UInt）
		constexpr unsigned int Q_LastError = 102;	// 最近错误（UInt）
		constexpr unsigned int Q_CmdKey = 103;		// 命令键（文本流）
		constexpr unsigned int Q_Note = 104;		// 说明（文本流）

		// ===== 类型对象码 =====
		constexpr unsigned int T_RenderReport = 6;	// 渲染报告
		constexpr unsigned int T_RenderCmd = 7;		// 交互命令
		constexpr unsigned int T_RenderStat = 8;	// 渲染统计

		// ===== 库内对象区间 =====
		constexpr unsigned int ObjectBegin = 0;
		constexpr unsigned int ObjectEnd = 63;

		// ===== 通用映射符号表键码（库私有空间）=====
		constexpr unsigned int MapUiRenderVersion = 8;		// 0x3D0008
		constexpr unsigned int MapUiRenderTree = 9;
		constexpr unsigned int MapUiRenderStatus = 10;
		constexpr unsigned int MapUiRenderCommands = 11;
		constexpr unsigned int MapUiRenderClearCmds = 12;

		// ===== 内核侧登记链 =====
		constexpr unsigned int EntrySI = 66196;

		// ===== 渲染报告槽位 =====
		// Range = {drawn, skipped, skippedKinds:Order<字节流>, cmds}
		namespace UiReport_Order {
			constexpr unsigned int UR_Drawn = 0;		// UInt 实际画出的节点数
			constexpr unsigned int UR_Skipped = 1;		// UInt 未画出数
			constexpr unsigned int UR_SkippedKinds = 2;	// Order<字节流> 跳过原因
			constexpr unsigned int UR_Cmds = 3;			// UInt 本次产生命令数
			constexpr unsigned int UR_OrderNumber = 4;
		}

		// ===== 状态槽位 =====
		namespace UiStatus_Order {
			constexpr unsigned int US_Renders = 0;		// UInt 累计渲染次数
			constexpr unsigned int US_Drawn = 1;		// UInt 累计画出节点数
			constexpr unsigned int US_Skipped = 2;		// UInt 累计跳过数
			constexpr unsigned int US_Cmds = 3;			// UInt 队列中命令数
			constexpr unsigned int US_LastError = 4;	// UInt
			constexpr unsigned int US_OrderNumber = 5;
		}

		// ===== 错误码 =====
		namespace UiRenderError {
			constexpr unsigned int Ok = 0;
			constexpr unsigned int BadDomain = 11;
			constexpr unsigned int NoContext = 12;	// ImGui 上下文无效
			constexpr unsigned int Throw = 14;
		}
	}
}