#pragma once
namespace Q_A {
	namespace SubAgentIntentionalitySuperIndex {
		// 子智能体知识库私有超索引基址。
		// 0x3A0000（3801088），接运行库 0x390000 段之后；
		// 经全 65536 值 bijective base-256 编码往返实算验证（0 miss）。
		constexpr unsigned int ISIOffset = 0x3A0000;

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
		constexpr unsigned int Q_AgentId = 100;		// 子智能体编号（UInt）
		constexpr unsigned int Q_TaskId = 101;		// 任务号（UInt）
		constexpr unsigned int Q_TaskKind = 102;		// 任务键（文本流）
		constexpr unsigned int Q_Payload = 103;		// 任务载荷（字节流）
		constexpr unsigned int Q_TaskState = 104;	// 任务状态码（UInt）
		constexpr unsigned int Q_OfType = 105;
		constexpr unsigned int Q_Capability = 106;	// 能力位（UInt）
		constexpr unsigned int Q_SubZpdHandle = 107;	// 承载子机句柄（UInt）
		constexpr unsigned int Q_Queued = 108;		// 待处理任务数（UInt）
		constexpr unsigned int Q_Done = 109;		// 已完成任务数（UInt）

		// ===== 类型对象 =====
		constexpr unsigned int T_SubAgentInstance = 6;	// 3801094 子智能体实例
		constexpr unsigned int T_TaskItem = 7;			// 3801095 任务项
		constexpr unsigned int T_MailboxBox = 8;		// 3801096 信箱
		constexpr unsigned int T_AgentState = 9;		// 3801097 子智能体状态

		// ===== 库内对象区间 =====
		constexpr unsigned int ObjectBegin = 0;
		constexpr unsigned int ObjectEnd = 63;

		// ===== 通用映射符号表键码（库私有空间）=====
		constexpr unsigned int MapSubAgentVersion = 8;	// 0x3A0008
		constexpr unsigned int MapSubAgentRegister = 9;
		constexpr unsigned int MapSubAgentUnregister = 10;
		constexpr unsigned int MapSubAgentStart = 11;
		constexpr unsigned int MapSubAgentStop = 12;
		constexpr unsigned int MapSubAgentPost = 13;
		constexpr unsigned int MapSubAgentTake = 14;
		constexpr unsigned int MapSubAgentHeartbeat = 15;
		constexpr unsigned int MapSubAgentList = 16;
		constexpr unsigned int MapSubAgentBroadcast = 17;

		// ===== 内核侧登记链 =====
		constexpr unsigned int EntrySI = 66193;

		// ===== 任务状态机（与概念库 C_TaskState 条目一致）=====
		namespace TaskState {
			constexpr unsigned int Posted = 0;		// 已投递，待认领
			constexpr unsigned int Claimed = 1;		// 已认领，执行中
			constexpr unsigned int Done = 2;		// 完成，结果可取
			constexpr unsigned int Failed = 3;		// 失败
			constexpr unsigned int Abandoned = 4;	// 超时/注销转放弃
		}

		// ===== 子智能体注册域/返回约定 =====
		namespace SubAgentRegister_Domain {
			constexpr unsigned int SAR_Name = 0;		// 名流（GBK 含 NUL）
			constexpr unsigned int SAR_Handle = 1;		// 承载子机句柄（UInt）
			constexpr unsigned int SAR_Capability = 2;	// 能力位（UInt，可省）
		}

		namespace SubAgentBroadcast_Domain {
			constexpr unsigned int SAB_Kind = 0;		// 任务键流
			constexpr unsigned int SAB_Payload = 1;		// 载荷（可省）
		}

		namespace SubAgentPost_Domain {
			constexpr unsigned int SAP_AgentId = 0;		// 子智能体编号
			constexpr unsigned int SAP_Kind = 1;		// 任务键流
			constexpr unsigned int SAP_Payload = 2;		// 载荷（可省）
		}

		namespace SubAgentTake_Domain {
			constexpr unsigned int SAT_AgentId = 0;
			constexpr unsigned int SAT_TaskId = 1;
		}

		namespace SubAgentTake_Order {
			constexpr unsigned int SATA_State = 0;		// UInt 任务状态
			constexpr unsigned int SATA_Payload = 1;	// 字节流（空=尚未完成）
			constexpr unsigned int SATA_Kind = 2;		// 任务键流
			constexpr unsigned int SATA_OrderNumber = 3;
		}

		namespace SubAgentHeartbeat_Order {
			constexpr unsigned int SAHB_State = 0;		// UInt 智能体状态
			constexpr unsigned int SAHB_Queued = 1;		// UInt 待处理数
			constexpr unsigned int SAHB_Done = 2;		// UInt 已完成数
			constexpr unsigned int SAHB_SubZpdRunning = 3;	// Bool 子机线程在跑
			constexpr unsigned int SAHB_OrderNumber = 4;
		}

		namespace SubAgentList_Order {
			constexpr unsigned int SAL_AgentId = 0;
			constexpr unsigned int SAL_Name = 1;
			constexpr unsigned int SAL_State = 2;
			constexpr unsigned int SAL_Queued = 3;
			constexpr unsigned int SAL_Done = 4;
			// 能力位必须可读回，否则 Register 写进去就等于丢失：
			// 设计上它是「约定层限制」（不做强制过滤，见增补案 §3.3），
			// 但「约定层」要能成立，前提是它至少**可观测**。
			constexpr unsigned int SAL_Capability = 5;
			constexpr unsigned int SAL_OrderNumber = 6;
		}

		// 智能体状态码
		namespace AgentState {
			constexpr unsigned int Idle = 0;		// 已注册未启动
			constexpr unsigned int Busy = 1;		// 子机线程在跑
			constexpr unsigned int Stopped = 2;		// 已停止
			constexpr unsigned int Error = 3;		// 出错
		}

		// SubAgentTake 约定：未完成任务的载荷为空（不是错误）。
	}
}