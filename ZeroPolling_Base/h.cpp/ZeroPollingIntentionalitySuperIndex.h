#pragma once
namespace Q_A {
	namespace ZeroPollingIntentionalitySuperIndex {
		// 零轮询机概念知识库私有意向性超索引基址。
		// 选取 0x380000（3670016）：经全 65536 值 bijective base-256 编码
		// 往返实算验证通过（0 miss），零字节分布与已投产段同型；
		// 仓库内 0x38xxxx 零引用（0x340000 有 3 处引用故不可用，
		// 0x40000/0x50000 属编码缺陷段）。
		constexpr unsigned int ISIOffset = 0x380000;

		// ===== 固定基础对象码（镜像内核 ISIMI/SIID 布局）=====
		constexpr unsigned int ISIMI = 0;			// 3670016 知识库管理者对象
		constexpr unsigned int One_SuperIndex = 1;	// 3670017 第一存储页对象
		constexpr unsigned int CannedData = 2;		// 3670018 包含信息对象 / CannedData 质性码
		constexpr unsigned int SIIDI = 3;			// 3670019 意向性管理者字典对象
		constexpr unsigned int ShowStream = 4;		// ShowStream 质性码
		constexpr unsigned int BaseInformation = 4;	// 3670020 基础信息实例对象（SI 与 ShowStream 码同址无冲突）

		// ===== 镜像内核质性码（本库空间）=====
		constexpr unsigned int E_Belong_S = 38;				// 0x380026 归属标记质性
		constexpr unsigned int CoreKRSElementTable = 75;	// 0x38004B 动态链接库符号表质性
		constexpr unsigned int CoreKRSMapTable = 76;		// 0x38004C 通用映射检索符号表质性
		constexpr unsigned int CoreKRSBaseInformation = 77;	// 0x38004D 基础信息类型

		// ===== 插件对象码 =====
		constexpr unsigned int MapTable = 5;				// 3670021 通用映射符号表实例对象（本库无 DLL，空表）

		// ===== 本库私有质性码 =====
		// 100/101 为 UInt 或文本流质料；102/103 为数据流。
		constexpr unsigned int Q_ConceptOrder = 100;	// 概念序号（UInt）
		constexpr unsigned int Q_Note = 101;			// 概念说明（文本流，GBK 含 NUL）
		constexpr unsigned int Q_PhaseCode = 102;		// 相位码（UInt，对齐 PDZRecursionStateCode）
		constexpr unsigned int Q_StateCode = 103;		// 状态码（UInt，对齐 KRSPDZ 结构槽序）
		constexpr unsigned int Q_OfType = 105;			// 实例 → 类型对象
		constexpr unsigned int Q_SlotIndex = 106;		// 结构槽下标（UInt，对齐 KRSPDZ_XXX）
		constexpr unsigned int Q_IsReadOnly = 107;		// 只读标记（Bool 4 字节）

		// ===== 类型对象（对象码）=====
		constexpr unsigned int T_ZeroPolling = 6;		// 3670022 零轮询机类型
		constexpr unsigned int T_PollingDriven = 7;		// 3670023 轮询机类型
		constexpr unsigned int T_Phase = 8;				// 3670024 零轮询机相位类型
		constexpr unsigned int T_State = 9;				// 3670025 零轮询机状态类型
		constexpr unsigned int T_Thread = 10;			// 3670026 轮询机线程类型
		constexpr unsigned int T_QuestionMap = 11;		// 3670027 问答流图类型
		constexpr unsigned int T_EES = 12;				// 3670028 元素环境检索器类型
		constexpr unsigned int T_SolutionManager = 13;	// 3670029 解决方案管理类型
		constexpr unsigned int T_SubAgent = 14;			// 3670030 子智能体类型
		constexpr unsigned int T_Mailbox = 15;			// 3670031 信箱类型

		// ===== 概念条目（对象码）=====
		constexpr unsigned int C_MainLoop = 16;			// 主循环
		constexpr unsigned int C_PhaseRecursionReplace = 17;
		constexpr unsigned int C_PhaseRecursionActive = 18;
		constexpr unsigned int C_PhaseRecursionPushBack = 19;
		constexpr unsigned int C_PhaseRecursionRecycle = 20;
		constexpr unsigned int C_PhaseBusinessReplace = 21;
		constexpr unsigned int C_PDAllot = 22;			// 轮询机分配
		constexpr unsigned int C_PDRecycle = 23;		// 轮询机回收
		constexpr unsigned int C_ExitLatch = 24;		// 退出闩
		constexpr unsigned int C_RecursionState = 25;	// 递归状态
		constexpr unsigned int C_ThreadActive = 26;		// 线程启用
		constexpr unsigned int C_ThreadTest = 27;		// 线程检测
		constexpr unsigned int C_ThreadRelease = 28;	// 线程结束
		constexpr unsigned int C_MapInherit = 29;		// 映射继承（三级）
		constexpr unsigned int C_NodeRefSuffice = 30;	// 节点引用充分性
		constexpr unsigned int C_SubAgentBind = 31;		// 子智能体依附律
		constexpr unsigned int C_MailboxPost = 32;		// 信箱投递
		constexpr unsigned int C_MailboxTake = 33;		// 信箱收取
		constexpr unsigned int C_PhaseIsolation = 34;	// 相位隔离
		constexpr unsigned int C_LockRescue = 35;		// 锁与救援
		constexpr unsigned int C_MailboxModeInProc = 36;	// 信箱模式 M1 进程内
		constexpr unsigned int C_MailboxModeContext = 37;	// 信箱模式 M2 语境项
		constexpr unsigned int C_MailboxModeFile = 38;		// 信箱模式 M3 文件
		constexpr unsigned int C_TaskState = 39;			// 任务状态机

		// ===== 库内对象区间 =====
		constexpr unsigned int ObjectBegin = 0;	// 3670016
		constexpr unsigned int ObjectEnd = 63;	// 3670079

		// ===== 内核侧登记链 =====
		constexpr unsigned int EntrySI = 66191;	// 登记项（KRIR 记录载体）
	}
}