# Daemon 监控智能体 · 设计方案

- 版本：v1（2026-11-18）
- 前置：零轮询机知识库群（`ZeroPolling_KRS` / `ZeroPollingRun_KRS` / `SubAgent_KRS`）
- 交付目标：`dist/Q_A_Service_W4.98` 起

---

## 1. 目标与边界

### 1.1 要解决的问题

目前 daemon 的监控逻辑是**散落的 C++ 代码**，且**策略与采集耦合**：

| 现有位置 | 做了什么 | 问题 |
| --- | --- | --- |
| `ServiceDaemonMain` 内 detach 线程 | 500ms 巡视：QFM/KRSWrite/SLM 锁孤儿、Allot busy 孤儿 | 硬编码周期与对象，无法按需增减监控项 |
| `SvcHeapProbe` | 堆校验失败即打日志 | 只在已坏时被动触发，无趋势、无阈值判定 |
| `SvcSandboxVarBindRescue` | 沙盒绑定锁救援 | 同上 |
| 请求滞留 | 无检测（只有启动清空） | 分发器卡死时只能靠人肉看 `requests/` 目录 |

即：**能做的都做了，但只能由写代码的人做**。运维者想「加一个监控项」「改个阈值」
「换个告警动作」都必须改 C++ 重编。

### 1.2 本设计要达成的形态

把监控做成**可投递的智能体能力**：

```
主智能体  ──投递监控需求（结构化序）──▶  监控子智能体（daemon 内部自走循环）
                                              │
                                              ├─ 按周期采集指标
                                              ├─ 按需求判定阈值
                                              └─ 产出告警/报告
主智能体  ◀──取报告（结构化序）──────────────┘
```

**关键性质**：

1. **策略与采集分离**。采集器（Provider）由 daemon 提供，只负责「读一个数」；
   监控需求（Watch）只描述「看什么、到多少算异常、异常了做什么」。
2. **加监控项不改 C++**。新增监控项只需 Provider 暴露一个键（若键已存在，
   连 Provider 都不用动），需求方在协议里指名即可。
3. **监控自身也是受管对象**。监控子智能体本身是一台零轮询机，其存活/轮次
   同样可被监控——这使「daemon 监控自身」在结构上自洽。
4. **可投递给沙盒/内核**。同一套原语既能监控 daemon 进程，也能监控
   沙盒子机（通过 `SubZpdStatus` 类指标），差别只在挂哪个 Provider。

### 1.3 本轮不做（明确划界）

- **不做强制能力位过滤**：监控智能体与主智能体同权限。
- **不做跨进程监控**：只监控当前 daemon 进程内对象。跨进程需另设采集通道。
- **不做持久化**：报告在内存环形缓冲里，daemon 重启即丢。
- **本轮监控项只做 daemon 自身健康**（用户确认范围）。内核/子机、沙盒、
  智能体存活三类键位**预留但不实现**，见 §4.3。

---

## 2. 库布局

沿用三库既有约定（私域偏移 `0x10000` 递增、登记 SI 递增）。

| 项 | 值 |
| --- | --- |
| 库名 | `Monitor_KRS` |
| 目录 | `KRS/Monitor_KRS` |
| 私域偏移 | `0x3B0000`（3866624） |
| 登记 SI | **66194** |
| 语境 SI | 60（随加载递增） |
| DLL | `Monitor_Base.dll` |
| 源码 | `Monitor_Base/` |

### 2.1 库内对象（沿用六基础对象 + 领域对象模式）

| SI | 名称 | 角色 |
| --- | --- | --- |
| +0 | 监控知识库管理者 | KRS Manager |
| +1 | 监控知识库第一存储页 | SubEES 页结构首页 |
| +2 | 监控知识库包含信息 | 领域对象 |
| +3 | 监控知识库意向性管理者字典 | ISID |
| +4 | 监控知识库基础信息 | CoreKRSBaseInformation |
| +5 | 监控知识库通用映射符号表 | UMS 符号表 |
| +6 | 监控项 | 类型：一条监视规则（键+阈值+动作） |
| +7 | 监控采样 | 类型：一次采集的指标快照 |
| +8 | 监控告警 | 类型：一次越界判定结果 |
| +9 | 监控报告 | 类型：告警的有界集合 |
| +10 | 监控提供者 | 类型：指标来源（跨 DLL 回调表） |

概念库 `ZeroPolling_KRS` 已有相位/状态类型，监控项作为**领域对象**建在本库，
理由是它的字段（阈值、动作、抑制窗口）只服务监控语义，不具通用性。

---

## 3. 核心设计：指标提供者（Provider）

### 3.1 为什么必须跨 DLL

daemon 的关键指标全是 `Service_Base.exe` 内的静态量：

| 键 | 值来源 | 在哪个模块 |
| --- | --- | --- |
| `heap.live` | `MemProbeLiveStats()` 的活跃指针数 | `.exe`（分配器钩子） |
| `heap.bytes` | 同上，字节数 | `.exe` |
| `badfree.count` | `MemProbeReports` | `.exe` |
| `heap.corrupt` | `SvcHeapBad` | `.exe` |
| `req.pending` | `requests/` 目录文件数 | `.exe`（交换目录） |
| `req.served` | `Served` | `.exe` |
| `uptime.sec` | `GetTickCount64() - T0` | `.exe` |
| `lock.orphan` | 看护线程巡视结果累加 | `.exe` |

`Monitor_Base.dll` **看不到**这些符号（各 DLL 独立地址空间，普通全局变量各一份副本——
这是 §3.22 已记录的坑）。

### 3.2 Provider 回调表

**单向依赖**：`Monitor_Base.dll` 定义表结构；daemon 填表；DLL 只调函数指针。

```cpp
// monitor_provider.h（DLL 与 exe 共享的头，只含 POD 与函数指针）
struct MonitorProvider {
    const char* Name;                                   // "daemon"
    unsigned int Version;
    // 按键采集一个指标。Key 为 GBK 流（含 NUL）。
    // 返回值：0=未知键  1=取到（写入 Out）  2=取到但不可用（如未启用）
    unsigned int (*Query)(const char* Key, double* Out);
    // 枚举可用键。会以 Index=0,1,2... 反复调用直到返回 false。
    bool (*EnumKeys)(unsigned int Index, const char** OutKey, unsigned int* OutKind);
};
```

**为什么用 `double` 传值**：指标可能是整数（指针数）、比率（命中率）或毫秒
（延迟）。统一 `double` 免掉按类型分派；整数在 `double` 的 53 位尾数内精确
（指针数远小于 2^53）。

**为什么 `EnumKeys` 而不是硬编码键表**：daemon 能提供什么指标是它自己的事。
DLL 侧不应内置一份可能与 daemon 漂移的清单——这正是本轮反复踩的
「四处对齐」坑（§3.30）。枚举让 DLL 自动发现，daemon 加键无需改 DLL。

### 3.3 挂接原语

`MonitorAttachProvider`：
- Domain = `{Provider 视图（Size == sizeof(MonitorProvider)）}`
- Range = Bool
- 语义：DLL 持有该表指针（**视图，不释放**），供自走循环调用。

与 `ZeroPollingAttachHost` 同样要注意：**先初始化本 DLL 静态表，再挂宿主视图**。

---

## 4. 监控需求协议（结构化序）

### 4.1 监视规则（Watch）

一条规则是一个序，槽位如下：

| 槽 | 名 | 类型 | 说明 |
| --- | --- | --- | --- |
| 0 | `Key` | 字节流 | 指标键（GBK 含 NUL），须在 Provider 枚举中出现 |
| 1 | `Op` | UInt | 比较算子：0=`>` 1=`>=` 2=`<` 3=`<=` 4=`==` 5=`!=` |
| 2 | `Threshold` | double | 阈值 |
| 3 | `Action` | UInt | 越界动作：0=仅记录 1=告警 2=告警并降频 3=告警并请求停止 |
| 4 | `CooldownMs` | UInt | 抑制窗口：同一规则在窗口内只报一次（0=不去重） |
| 5 | `Scale` | double | 采样后乘的系数（用于把字节转 MB 等）；0 视为 1 |

**为什么阈值用 double**：与 Provider 的 `double` 对齐，免类型分派。

**为什么算子做成码而非符号**：结构化序里存字符串算子需要解析，且跨 DLL
传字符串有所有权陷阱（`|=` 视图 vs `&=` 接管，前几轮踩过 bad-free）。

### 4.2 需求投递与报告取回

| 原语 | Domain | Range | 说明 |
| --- | --- | --- | --- |
| `MonitorSetPlan` | `{规则序}` | UInt 生效规则数 | 整体替换当前监控需求（原子） |
| `MonitorGetPlan` | `{}` | 规则序 | 回读当前需求，便于核对 |
| `MonitorSample` | `{}` | 采样序 | 立即采集一次全部指标（不等周期） |
| `MonitorReport` | `{sinceSeq?:UInt}` | 报告序 | 取告警，`sinceSeq` 之后的部分 |
| `MonitorStatus` | `{}` | 状态序 | 循环存活/轮次/规则数/告警数/LastError |
| `MonitorAttachProvider` | `{Provider 视图}` | Bool | 挂接指标来源 |

**`MonitorSetPlan` 整体替换而非增量**：需求是「当前应该监控什么」的完整陈述。
增量修改会引入「旧规则残留」这类难以察觉的状态；整体替换语义干净，
代价只是调用方要多传几条。

### 4.3 预留键位（本轮不实现，仅登记）

按用户确认范围，本轮只实现 daemon 自身健康。以下键位在设计中占位，
Provider 的 `EnumKeys` **不枚举**它们（避免「枚举出来但取不到」的假承诺）：

| 类别 | 预留键 |
| --- | --- |
| 内核/子机 | `zpd.recstate` `zpd.qfmend` `zpd.slmend` `zpd.pdend` `zpd.rounds` `zpd.lasterror` |
| 沙盒 | `sb.stepcount` `sb.busy` `sb.finished` `sb.engineown` |
| 智能体 | `agent.alive` `agent.queued` `agent.done` |

---

## 5. 自走监控循环

### 5.1 线程模型

daemon 侧持有一个 detach 线程，节奏：

```
每 TickMs（默认 500ms）：
  ① 遍历 Provider 枚举到的键，逐个 Query 采集 → 采样序
  ② 遍历 Watch 规则：取值 → 按 Scale 缩放 → 按 Op 比较 Threshold
  ③ 越界且过了 CooldownMs 抑制窗口 → 生成告警，追加进环形缓冲
  ④ 更新计数器（轮次/采样数/告警数）
```

**为什么线程在 daemon 侧而不是 DLL 侧**：采集要读 `.exe` 静态量，
函数指针表虽能跨 DLL 调用，但线程本身若跑在 DLL 内，DLL 卸载/重载会让
线程悬空。线程归 daemon 所有，DLL 只提供规则存储与判定逻辑——**判定逻辑
放在 DLL 里**（`MonitorEvaluate`），使「怎么判」是可替换的知识库行为，
线程只是节拍器。

### 5.2 抑制窗口

同一 `Key + Op + Threshold` 组合在 `CooldownMs` 内只产出一条告警。
不去重的话 500ms 一轮会把报告撑爆（实测风险：堆指针数持续增长时
每轮都越界）。

### 5.3 环形缓冲

报告保留最近 `MaxReports`（默认 64）条，超出按 FIFO 丢弃。
每条带自增 `Seq`，`MonitorReport(sinceSeq)` 据此做增量取。

---

## 6. 风险与对策

| 风险 | 后果 | 对策 |
| --- | --- | --- |
| Provider 函数指针悬空 | 采集时 AV | Provider 由 daemon 填在**静态**结构里（不随 op 栈释放），`AttachProvider` 只存指针；daemon 侧不重建该结构 |
| DLL 卸载后线程仍跑 | 访问已卸载代码 | 线程归 daemon；DLL 侧无线程 |
| 规则键拼错 | 该规则永不触发，静默失效 | `MonitorSetPlan` 对每个 Key 先做 Provider 枚举校验，未知键**计入失败并跳过**，`LastError` 记不匹配数 |
| 阈值单位混淆（字节 vs MB） | 判定永远不触发或永远触发 | 规则带 `Scale`；`MonitorSample` 返回原始值，报告里同时记录原始值与缩放后值 |
| 报告缓冲无界 | 内存增长 | 环形缓冲固定 64 条 |
| selftest 自身产生 bad-free | 掩盖真实问题 | 沿用既有做法：monitor 测试 op 用 `ReleaseOrderDeep`/深拷贝自持，不复用 `zpd.selftest` 的 `PushLog` 模式 |

---

## 7. 验收判据

1. **可投递**：`MonitorSetPlan` 投 1 条规则，`MonitorGetPlan` 能原样读回。
2. **可采集**：`MonitorSample` 返回 Provider 枚举到的全部键，且 `heap.live` 值
   落在合理量级（>0，且与 `mem.stats` op 返回的 `leaks` 一致）。
3. **可判定**：构造一条必定越界的规则（如 `heap.live > 0`），自走循环在
   2 个周期内产出告警。
4. **可抑制**：同一规则在 `CooldownMs` 窗口内只产出 1 条告警。
5. **可增量取**：`MonitorReport(sinceSeq=N)` 只返回 `Seq > N` 的告警。
6. **未知键不静默**：投一条 `Key="no.such.key"` 的规则，`MonitorSetPlan`
   返回的生效数少 1，`MonitorStatus.LastError` 反映不匹配。
7. **自走性**：不调用任何 op，等待 N 个周期后 `MonitorStatus.Rounds` 增长。
8. **监控自身**：`MonitorStatus` 能报出监控循环自己的轮次与告警数，
   即「daemon 监控自身」在结构上成立。
9. **不污染**：monitor 测试 op 运行后 bad-free 计数不增加。

---

## 8. 实施顺序

1. daemon 侧指标采集回调表（Provider 实现）—— 先把「能读到数」立住。
2. `Monitor_KRS` 库 + 生成器（结构与既有三库同构）。
3. `Monitor_Base.dll`：规则存储、判定、报告缓冲、Attach/Sample/SetPlan/GetPlan/Report/Status。
4. daemon 自走循环 + provider 注册。
5. `mon.probe` / `mon.selftest` 测试 op。
6. 双环境验证 + 打包。

每步独立可测，不攒到最后一次性验证。