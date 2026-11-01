# 09 — KRSPDZ 服务引擎稳定性修复方案（独立内核修复项目）

> 立项背景：E3 验收中 `Service KRSPDZ`（0xFF00 Inspire 语境专用引擎）在带真实业务挂起节点时反复 SEH 崩溃，导致 `epi.contract.fallback` 端到端无法闭环。该问题与 BSDM 登记内容无关（摘除挂接后仍崩），属引擎层既有竞态，独立立项修复。

## 1. 问题定义

### 1.1 现象

| 签名 | 触发条件 | 证据 |
|---|---|---|
| `KRSPollingDrivenZeroRecursionMainFunction+0x15` SEH `0xC0000005` | 引擎驱动后连续自崩溃（空闲态也崩，崩溃连击 → `RunSvcEngineGuarded` 复活/重部署循环 → `driven:false` 退役） | `svc_daemon.log` `[ENG] crash` 序列 |
| `Q_A::ThreadComplateTestFunction+0x8` SEH | 路由挂起节点被 Catch→BuildKeyed→Replace 替换的瞬间 | 首次 `epi.contract.fallback` 调用即触发 |
| `KRSPollingDrivenZeroReplaceFunction` 遍历悬空解法槽 | 解法执行后槽位未置空/被复用（skill 已记录） | `.devin/skills/solution-script-writing` §8 已知引擎竞态 |
| 节点线程偶发 AV（约 1/40s 时序竞争） | 连续长跑 | `kernel-runtime-logic` §6 端到端验证记录 |

### 1.2 影响面

- 服务路由 op（`ws.*`、`assist.*`、`epi.*`）在引擎退役后全部回落宿主分发 → `unknown_op`。
- E3 「挂起父任务→Catch→Match→Replace→Build/执行」全链无法稳定观察。
- 崩溃连击期 daemon 仍能服务宿主 op（降级正确），但引擎面等于不存在。

### 1.3 非目标

- 不重构问答流图模型本身（Pending/Catch/Match/Replace 语义不变）。
- 不改 `.lan/.pi` 脚本层（修复在引擎/宿主 C++ 层）。
- 不追求零崩溃的理论目标——目标是**可恢复的有界崩溃**：单请求失败可报 `engine_unstable`，不影响后续请求与其他 op。

## 2. 根因假说（按置信度排序）

### H1（高置信）：节点线程句柄生命周期——`std::ref` 悬垂

`NewAndActiveThreadFunction`（`Thread_Base/h.cpp/Thread_Base.cpp:83`）：

```cpp
std::thread MapThread(ThreadFunctionFunction,
    std::ref(Domain), std::ref(Range));
MapThread.detach();
```

- `Domain/Range` 是**调用栈上的 Element 引用**——detach 线程异步读它，节点帧可能被 Replace/Recycle 释放或搬移。
- `ThreadComplateTestFunction+0x8` 崩在读 `GetBoolElement(Domain)`——Domain 元素已悬垂。
- 与观察一致：崩溃集中在「挂起节点被替换移除」的时刻。

### H2（高置信）：解法槽遍历与释放竞态

`KRSPollingDrivenZeroReplaceFunction` 遍历 `KRSPDZ_SolutionManager` 时：

- 解法执行完毕槽位未置空（或槽被新解法复用）→ `GetEleOrder(Solution,0)` 读到已释放/半写元素 → SEH。
- skill 已记录「单发可通、重复调用可能崩」。
- `RecursionMain+0x15` 的**定点**崩溃（同地址、同寄存器签名）高度提示遍历读到固定形态悬垂元素，而非随机堆踩。

### H3（中置信）：元素搬迁与视图失效（元素语义层）

- `GetEleOrder` 返回的 `Element&` 是共享缓冲视图；`PushElementOrder`/`ReleaseElementOrder` 会令先前视图悬垂。
- Catch 项 MI 深拷贝已修过一轮（BCR 条目存副本），但同类问题可能残留在 Settle/RemoveNode/BuildKeyed 链的其他视图点。
- `QuestionFlowMapMutex` 只在部分路径持有（`BootstrapLoadInspireDictionaries` 持锁，RecursionMain 内部未必全程持锁）→ 遍历与并发节点写交错。

### H4（中置信）：跨模块元素所有权（CRT 堆混用）

- 服务引擎由 `Service_Base.exe` 创建，但解法部署/替换路径穿过 Bootstrap/Solution lib——若某处 `ReleaseElement` 发生在与分配不同的 CRT 堆，堆腐化后崩溃点漂移。
- skill 已明确该风险（`SvcWsCopy`/宿主能力表就是为防跨模块堆混用引入的）——但引擎内部路径未必全部遵守。

### H5（低置信）：驱动线程与宿主并发的锁顺序

- 引擎线程持有 `KRSWriteMutex`/QFMap 锁遍历，宿主分发线程同时 `kb.obj.put`/`ServiceRequestNext` → 死锁→超时假象或锁外读脏数据。
- 现有 `SvcRequestBusyUntil` 门闩只保护请求目录，不保护引擎内部结构。

## 3. 修复方案（分三期）

### 期一：诊断与防护（先止血、立证据）——目标：崩溃可定位、单请求失败有界

1. **崩溃指纹采集**（半天）
   - `SvcEngineFilter` 现已有 SEH 捕获：扩充记录崩溃时 `{函数,偏移,ExceptionAddress,线程id,在飞节点addr,当前SolutionSI}` 落 `svc_engine_crash.log`。
   - `RunSvcEngineGuarded` 加「崩溃画像」计数器（按签名聚合），`inspect.machine` 暴露 `engine.crashes[]`。

2. **解法槽生命周期加固**（1 天，对应 H2）
   - `SolutionManager` 条目执行完毕**显式置空**而非留悬垂；遍历时每项 `NullElementSetTest` + 槽位代次（generation）校验：遍历时快照 `End`，迭代中逐项 `ElementOrderSetTest` 短路。
   - `LogoutKRSSolutionManager` 后清零槽引用，禁止「登出后槽仍含元素」。

3. **节点线程引用安全**（1 天，对应 H1）
   - `NewAndActiveThreadFunction` 的 `Domain/Range` 改为**堆移交+自清理**：线程体持有元素所有权（拷贝构造到线程私有帧），detach 后原引用不再被读。
   - 线程完成回调（ThreadComplate 链）一律改经引擎内建完成队列轮询，不回调悬垂栈帧。

4. **请求级有界失败**（半天）
   - `BootstrapBuildKeyedSolution`/`ConstructInspireSolution` 外层 SEH 捕获（`__try/__except`），失败挂起节点回 Pending 或移除并标记 `BuildError`，**绝不**让整个 RecursionMain 崩溃——把「一次坏构建」收敛为「一个失败节点」。

**期一验收**：连续 200 次 `epi.contract.fallback` 调用，引擎不退役；失败请求返回结构化错误而非超时/unknown_op；crash 日志给出至少一个可复现定位点。

### 期二：结构性修复（消根）——目标：竞态消除

5. **解法/节点槽代次化**（2 天，H2 根治）
   - `SolutionManager`/`ThreadMap` 条目加 `generation` 字段；持有方保存 `{slot,gen}`，访问前校验 `slot.gen == held.gen`，失配即判失效。
   - 等价于轻量引用计数/代次句柄，改动集中在槽分配/回收两处函数。

6. **元素视图纪律审计**（2 天，H3）
   - 对 Replace/Settle/RemoveNode/BuildKeyed 全链做 `|=`（视图）vs `&=`（移交）vs `CopyElement`（深拷）审计表；凡「视图存活期跨越其他元素的 Release/Push」一律改深拷或重取。
   - 重点：`BCR`/`SMRP`/`SMPP` 链路、`QuestionFlow` 节点地址表、SLM 共享槽（CurSLM/CurPackage/SF）。

7. **锁协议统一**（1 天，H5）
   - 明确锁序：`QuestionFlowMapMutex`（图变更）→ `KRSWriteMutex`（对象写）→ `KRSMergedFileMutex`（落盘）；引擎遍历全程持 QFMap 锁，宿主 op 不持有引擎私有结构。
   - `SvcRequestBusyUntil` 门闩语义扩展到「引擎写屏障」：构建/替换关键段置位，宿主读路径（inspect）走快照不抢锁。

8. **跨堆边界核查**（1 天，H4）
   - `BootstrapConstructInspireSolution`/`SolutionArchiveReadFromFolder` 物化产物的所有权归属标注；凡跨 lib 移交元素统一走宿主 CRT 堆深拷（现有 `SvcWsCopy` 模式推广）。

**期二验收**：引擎连续运行 ≥1 小时零崩溃（压力：循环 post 测试键 + 路由 op 混合负载）；AddressSanitizer/CRT heap 校验无踩踏报告。

### 期三：E3 闭环与回归（1 天）

9. **端到端验证**：`epi.contract.fallback` 走 PostIf→Catch→BuildKeyed→Replace→执行→ServiceRespond 全链，返回 `{ok:true,payload}`；`inspect.flow` 可见节点轨迹。
10. **回归基线**：`Q_A_Start` 自举链、9 份既有 archive SLM 装载、`sandbox.run`、语义快照、`kbase.*` 全量 op 无回退。
11. **文档**：修复入 `08-已知问题与风险.md` 关闭项；skill `solution-script-writing` §8 竞态条目更新。

## 4. 实施顺序与依赖

```text
期一.1 崩溃指纹 ─┐
期一.2 槽位加固 ─┼→ 期一验收 → 期二.5 代次化 → 期二.6 视图审计 → 期二.7 锁协议 → 期二验收 → 期三闭环
期一.3 线程引用 ─┤                    ↘ 期二.8 跨堆核查 ↗
期一.4 有界失败 ─┘
```

- 期一各项独立可交付；期二.5/6 需串行（同一数据结构面）；期三依赖期二验收。

## 5. 验证与工具

- **压力脚本**：`tools/epi_engine_stress.py`（新增）——并发 N 路 svc 请求混合 `service.echo`/`epi.contract.fallback`/`ws.echo`，统计 ok/unknown_op/timeout/crash 分布。
- **崩溃归因**：`svc_engine_crash.log` + `inspect.machine.engine.crashes`。
- **堆校验**：`gflags` page heap 或 `_CrtSetDbgFlag`（Release 可用 `/RTC` 重编 Debug 变体验证）。
- **回归**：`tools/epi_e1_verify.py` + 快照算子冒烟 + `sandbox.run` code=1。

## 6. 风险与缓解

| 风险 | 缓解 |
|---|---|
| 修复改动触到共享热路径引入新竞态 | 每期单独可回滚提交；先加探针（期一.1）后动结构（期二） |
| 代次化改动面过大 | 只在 SolutionManager/ThreadMap 两槽加 gen，不扩散到全部元素 |
| 引擎稳定性掩盖业务缺陷 | 期一.4 保证失败节点可见（BuildError 标记进 inspect.flow） |
| 修复与 Q_A_Start 行为分叉 | 期三.10 强制 Q_A_Start 全链回归后才允许合并 |

## 7. 验收 Definition of Done

1. `epi.contract.fallback` 在 `Service_Base --daemon --sandbox` 下返回非 `unknown_op`/非 `timeout` 的结构化响应，连续 200 次无引擎退役。
2. `inspect.machine.driven` 持续 true ≥1 小时（混合负载）。
3. 崩溃日志若仍出现，每条都含完整定位字段且单请求失败有界（不拖垮引擎）。
4. 全部既有验收（语义快照、E0-E2、I0-I5/X05 回读、`sandbox.run`）零回退。
