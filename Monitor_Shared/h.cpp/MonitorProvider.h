// MonitorProvider —— daemon 指标采集的跨 DLL 契约。
//
// 为什么需要这张表：监控要读的关键指标（堆活跃指针、bad-free 计数、
// 请求滞留数、锁孤儿、uptime…）全是 Service_Base.exe 内的静态量。
// Monitor_Base.dll 看不到它们 —— 普通全局变量在每个 DLL 各有一份副本，
// 宿主初始化的只是它自己那份（见 plugin-development SKILL §3.22）。
//
// 依赖方向是**单向**的：DLL 定义本结构体与消费逻辑；exe 填表；
// DLL 只通过函数指针调用。DLL 不链接 exe 的任何符号。
//
// 值统一用 double 传递：指标可能是整数（指针数）、比率（命中率）或毫秒
// （延迟）。统一 double 免掉按类型分派；整数在 double 的 53 位尾数内精确，
// 而指针数远小于 2^53。
#pragma once

namespace Q_A {
namespace Monitor {

	// Query 返回值
	constexpr unsigned int QueryUnknown = 0;	// 该键不认识
	constexpr unsigned int QueryOk = 1;			// 取到，Out 已写入
	constexpr unsigned int QueryUnavailable = 2;	// 认识但当前不可用（如未启用）

	// 指标量纲，供调用方做单位换算与展示，不参与判定
	namespace MetricKind {
		constexpr unsigned int Count = 0;	// 计数
		constexpr unsigned int Bytes = 1;	// 字节
		constexpr unsigned int Millis = 2;	// 毫秒
		constexpr unsigned int Ratio = 3;	// 比率 0..1
		constexpr unsigned int Flag = 4;	// 0/1
	}

	// ===== 监控目标（Scope）=====
	// 「监控任意智能体」的落点：同一条规则除了「看什么指标」，
	// 还要说「看谁的」。目标用两段表示：
	//   Kind：目标的种类（见 ScopeKind）
	//   Id  ：该种类下的实例号（0 表示「全体」，仅对支持聚合的键有意义）
	//
	// 为什么不做成字符串（如 "zpd:3"）：解析字符串要跨 DLL 传文本并处理
	// 各种边界，而 Kind+Id 是两个整数，零歧义、零所有权问题。
	namespace ScopeKind {
		constexpr unsigned int Host = 0;		// 宿主进程自身（daemon）
		constexpr unsigned int SubZpd = 1;		// 子零轮询机（按句柄）
		constexpr unsigned int SubAgent = 2;	// 子智能体（按编号）
		constexpr unsigned int Sandbox = 3;	// 沙盒（全局单例，Id 忽略）
		constexpr unsigned int AnySubZpd = 4;	// 全部子机聚合（Id 忽略）
	}

	// 单个目标的标识
	struct MonitorScope {
		unsigned int Kind;
		unsigned int Id;
	};

	struct MonitorProvider {
		const char* Name;			// 提供者名（GBK 含 NUL），如 "daemon"
		unsigned int Version;		// 契约版本
		// 按键采集一个指标。Key 为 GBK 流（含 NUL）。
		// Scope 为 nullptr 时等价于 {Host, 0}，兼容旧调用方。
		unsigned int (*Query)(const char* Key, double* Out);
		// 枚举可用键：调用方以 Index=0,1,2... 反复调用直到返回 false。
		// 用枚举而不是内置键表，是为了让 daemon 加键时 DLL 无需改动——
		// DLL 里硬编码一份清单必然与 daemon 漂移。
		bool (*EnumKeys)(unsigned int Index, const char** OutKey, unsigned int* OutKind);

		// ===== v2 新增（带目标）=====
		// 按「目标 + 键」采集。这是「监控任意智能体」的核心入口。
		// Scope->Kind 决定去哪张表找实例；不支持的组合返回 QueryUnknown。
		unsigned int (*QueryScope)(const MonitorScope* Scope, const char* Key, double* Out);
		// 枚举某个目标种类下**存在的实例**：Index=0,1,2... 直到 false。
		// 用来让调用方发现「现在有哪些子机/子智能体可监控」。
		bool (*EnumTargets)(unsigned int Kind, unsigned int Index,
			unsigned int* OutId, const char** OutLabel);
	};

	// 契约版本：结构与语义变化时递增，DLL 侧据此拒绝不兼容的表。
	// v2：新增 QueryScope / EnumTargets；v1 的 Query/EnumKeys 保持原语义
	//（等价于 Host 目标），故旧 DLL 配新 exe 仍可只监控宿主。
	constexpr unsigned int ProviderVersion = 2;

}
}