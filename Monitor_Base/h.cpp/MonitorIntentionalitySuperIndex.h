#pragma once
namespace Q_A {
	namespace MonitorIntentionalitySuperIndex {
		// 监控知识库私有超索引基址。
		// 0x3B0000（3866624），接子智能体库 0x3A0000 段之后。
		// 沿用三库的基址规则（0x10000 递增，已验证 bijective base-256 往返 0 miss）。
		constexpr unsigned int ISIOffset = 0x3B0000;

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
		constexpr unsigned int Q_MonKey = 100;			// 指标键（文本流）
		constexpr unsigned int Q_MonOp = 101;			// 比较算子（UInt）
		constexpr unsigned int Q_MonThreshold = 102;	// 阈值（double 字节流）
		constexpr unsigned int Q_MonAction = 103;		// 越界动作（UInt）
		constexpr unsigned int Q_MonCooldown = 104;		// 抑制窗口毫秒（UInt）
		constexpr unsigned int Q_MonScale = 105;		// 采样缩放系数（double 字节流）
		constexpr unsigned int Q_MonValue = 106;		// 采样值（double 字节流）
		constexpr unsigned int Q_MonSeq = 107;			// 序号（UInt）
		constexpr unsigned int Q_Note = 108;			// 说明（文本流）

		// ===== 类型对象码（与基础对象 0..5 错开）=====
		constexpr unsigned int T_MonitorWatch = 6;		// 监控项
		constexpr unsigned int T_MonitorSample = 7;		// 监控采样
		constexpr unsigned int T_MonitorAlert = 8;		// 监控告警
		constexpr unsigned int T_MonitorReport = 9;		// 监控报告
		constexpr unsigned int T_MonitorProvider = 10;	// 监控提供者

		// ===== 库内对象区间 =====
		constexpr unsigned int ObjectBegin = 0;
		constexpr unsigned int ObjectEnd = 63;

		// ===== 通用映射符号表键码（库私有空间）=====
		constexpr unsigned int MapMonitorVersion = 8;		// 0x3B0008
		constexpr unsigned int MapMonitorAttachProvider = 9;
		constexpr unsigned int MapMonitorSetPlan = 10;
		constexpr unsigned int MapMonitorGetPlan = 11;
		constexpr unsigned int MapMonitorSample = 12;
		constexpr unsigned int MapMonitorReport = 13;
		constexpr unsigned int MapMonitorStatus = 14;
		constexpr unsigned int MapMonitorEvaluate = 15;		// 单步判定（供外部驱动测试）
		constexpr unsigned int MapMonitorReset = 16;		// 清空规则与告警

		// ===== 内核侧登记链 =====
		constexpr unsigned int EntrySI = 66194;

		// ===== 比较算子 =====
		namespace MonOp {
			constexpr unsigned int Gt = 0;		// >
			constexpr unsigned int Ge = 1;		// >=
			constexpr unsigned int Lt = 2;		// <
			constexpr unsigned int Le = 3;		// <=
			constexpr unsigned int Eq = 4;		// ==
			constexpr unsigned int Ne = 5;		// !=
		}

		// ===== 越界动作 =====
		namespace MonAction {
			constexpr unsigned int Record = 0;		// 仅记录
			constexpr unsigned int Alert = 1;		// 告警
			constexpr unsigned int AlertThrottle = 2;	// 告警并把后续采样降频
			constexpr unsigned int AlertStop = 3;	// 告警并请求停止监控循环
		}

		// ===== 监视规则（Watch）序槽位 =====
		// 监控目标种类（与 Monitor_Shared/h.cpp/MonitorProvider.h 的 ScopeKind 对齐）
		namespace MonScope {
			constexpr unsigned int Host = 0;		// 宿主进程自身
			constexpr unsigned int SubZpd = 1;		// 子零轮询机（按句柄）
			constexpr unsigned int SubAgent = 2;	// 子智能体（按编号）
			constexpr unsigned int Sandbox = 3;		// 沙盒
			constexpr unsigned int AnySubZpd = 4;	// 全部子机聚合
		}

		namespace MonitorWatch_Order {
			constexpr unsigned int MW_Key = 0;			// 字节流 指标键（GBK 含 NUL）
			constexpr unsigned int MW_Op = 1;			// UInt 比较算子
			constexpr unsigned int MW_Threshold = 2;	// double 阈值
			constexpr unsigned int MW_Action = 3;		// UInt 越界动作
			constexpr unsigned int MW_CooldownMs = 4;	// UInt 抑制窗口
			constexpr unsigned int MW_Scale = 5;		// double 缩放系数（0 视为 1）
			// ---- v2：目标域 ----
			// 「监控任意智能体」的落点：同一指标要能指定看谁的。
			// 旧规则（6 槽）仍可用，缺省等价于 {Host, 0}。
			constexpr unsigned int MW_ScopeKind = 6;	// UInt 目标种类
			constexpr unsigned int MW_ScopeId = 7;		// UInt 目标实例号
			constexpr unsigned int MW_OrderNumber = 8;
			// 兼容基线的「最小槽数」：少于 6 槽即形状不合法；6~7 槽按 v1 语义办
			constexpr unsigned int MW_MinSlots = 6;
		}

		// ===== 变量筛选（Selection）=====
		// 用户要「筛选某些符合要求的变量，只检测这些变量」。
		// 两种筛选方式，可叠加：
		//   SelectKeys ：精确白名单（键名列表）；空 = 不过滤
		//   SelectKinds：按量纲过滤（如只看 Flag 类）；空 = 不过滤
		// 其余键一律不采集、不判定、不进报告。
		// ===== 三级变量筛选 + 规则筛选（v3）=====
		// 筛选器与判定器分离：筛选器先选出「候选变量集」，
		// 判定器（Watch 规则）只对候选集里的变量作结论。
		//
		// 三级依次收窄，任一级不通过即淘汰：
		//   L1 键名白名单  （精确匹配，空=不过滤）
		//   L2 量纲位掩码  （bit n = MetricKind n，0=不过滤）
		//   L3 值域区间    （Min<=v<=Max；Min>Max 视为不启用）
		// 然后再用 FilterRules（与 Watch 同形）做第四道：
		//   每条过滤规则都必须在该变量上成立，才算通过。
		namespace MonitorSelect_Order {
			constexpr unsigned int MSel_Keys = 0;			// 字节流数组 L1：键名白名单
			constexpr unsigned int MSel_KindMask = 1;		// UInt L2：量纲位掩码
			constexpr unsigned int MSel_ValueMin = 2;		// double L3：值域下界
			constexpr unsigned int MSel_ValueMax = 3;		// double L3：值域上界
			constexpr unsigned int MSel_FilterRules = 4;	// Order L4：过滤规则（与 Watch 同形）
			constexpr unsigned int MSel_OrderNumber = 5;
		}

		// 筛选器统计（供 Status 回报，使「为什么只剩这几个变量」可观测）
		namespace MonitorSelectStat_Order {
			constexpr unsigned int MSS_Raw = 0;			// UInt Provider 枚举到的总数
			constexpr unsigned int MSS_AfterL1 = 1;		// UInt 过 L1 后
			constexpr unsigned int MSS_AfterL2 = 2;		// UInt 过 L2 后
			constexpr unsigned int MSS_AfterL3 = 3;		// UInt 过 L3 后
			constexpr unsigned int MSS_AfterRules = 4;	// UInt 过筛选规则后
			constexpr unsigned int MSS_OrderNumber = 5;
		}

		// ===== 采样序槽位 =====
		namespace MonitorSample_Order {
			constexpr unsigned int MS_Key = 0;		// 字节流
			constexpr unsigned int MS_Value = 1;	// double 原始值
			constexpr unsigned int MS_Query = 2;	// UInt Query 返回码
			constexpr unsigned int MS_Kind = 3;		// UInt 量纲
			constexpr unsigned int MS_OrderNumber = 4;
		}

		// ===== 告警序槽位 =====
		namespace MonitorAlert_Order {
			constexpr unsigned int MA_Seq = 0;			// UInt 自增序号
			constexpr unsigned int MA_Key = 1;			// 字节流
			constexpr unsigned int MA_Op = 2;			// UInt
			constexpr unsigned int MA_Threshold = 3;	// double
			constexpr unsigned int MA_RawValue = 4;		// double 原始值
			constexpr unsigned int MA_ScaledValue = 5;	// double 缩放后值
			constexpr unsigned int MA_Action = 6;		// UInt
			constexpr unsigned int MA_TickMs = 7;		// UInt 发生时的 tick
			constexpr unsigned int MA_ScopeKind = 8;	// v2 UInt 目标种类
			constexpr unsigned int MA_ScopeId = 9;		// v2 UInt 目标实例
			constexpr unsigned int MA_OrderNumber = 10;
		}

		// ===== 状态序槽位 =====
		namespace MonitorStatus_Order {
			constexpr unsigned int MST_Alive = 0;		// Bool 循环存活
			constexpr unsigned int MST_Rounds = 1;		// UInt 已跑轮次
			constexpr unsigned int MST_Watches = 2;		// UInt 生效规则数
			constexpr unsigned int MST_Alerts = 3;		// UInt 累计告警数
			constexpr unsigned int MST_LastSeq = 4;		// UInt 最近告警序号
			constexpr unsigned int MST_Keys = 5;		// UInt Provider 可用键数
			constexpr unsigned int MST_ProviderOk = 6;	// Bool Provider 已挂接
			constexpr unsigned int MST_LastError = 7;	// UInt 最近错误
			constexpr unsigned int MST_Orders = 8;		// UInt 环形缓冲内告警数
			// v3：筛选逐级统计——「为什么只剩这几个变量」必须可观测。
			constexpr unsigned int MST_SelRaw = 9;		// UInt Provider 枚举总数
			constexpr unsigned int MST_SelL1 = 10;		// UInt 过 L1（键名）后
			constexpr unsigned int MST_SelL2 = 11;		// UInt 过 L2（量纲）后
			constexpr unsigned int MST_SelL3 = 12;		// UInt 过 L3（值域）后
			constexpr unsigned int MST_SelRules = 13;	// UInt 过 L4（规则）后
			constexpr unsigned int MST_OrderNumber = 14;
		}

		// ===== 错误码（每个提前返回点独立，便于「LastError=0 即没进函数体」判据）=====
		namespace MonError {
			constexpr unsigned int Ok = 0;
			constexpr unsigned int NoProvider = 10;		// Provider 未挂接
			constexpr unsigned int BadDomain = 11;		// 域形状不对
			constexpr unsigned int BadKey = 12;			// 键不在 Provider 枚举里
			constexpr unsigned int BadShape = 13;		// 规则序形状不对
			constexpr unsigned int Throw = 14;			// 内部异常
		}
	}
}