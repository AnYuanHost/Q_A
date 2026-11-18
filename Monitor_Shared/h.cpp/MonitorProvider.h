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

	struct MonitorProvider {
		const char* Name;			// 提供者名（GBK 含 NUL），如 "daemon"
		unsigned int Version;		// 契约版本，当前 1
		// 按键采集一个指标。Key 为 GBK 流（含 NUL）。
		unsigned int (*Query)(const char* Key, double* Out);
		// 枚举可用键：调用方以 Index=0,1,2... 反复调用直到返回 false。
		// 用枚举而不是内置键表，是为了让 daemon 加键时 DLL 无需改动——
		// DLL 里硬编码一份清单必然与 daemon 漂移。
		bool (*EnumKeys)(unsigned int Index, const char** OutKey, unsigned int* OutKind);
	};

	// 契约版本：结构与语义变化时递增，DLL 侧据此拒绝不兼容的表
	constexpr unsigned int ProviderVersion = 1;

}
}