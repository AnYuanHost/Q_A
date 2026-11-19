# 持久化任务：代码逻辑下沉为链接库能力 + 方案承载运行逻辑

> **状态**：进行中（长期任务，跨会话续做）
> **建立**：2026-11-19
> **负责人**：Devin（每次会话读本文档续做）
> **续做入口**：先读 §8「断点续做指南」，再看 §9「进度台账」最后一行。

---

## 1. 目标

把所有**系统模块**与**知识库逻辑**逐步改成：

| 层 | 形态 | 职责 | 变更代价 |
| --- | --- | --- | --- |
| **能力层** | DLL，导出 `Q_A::Map` 原语 | 提供**功能与方法**：纯函数式原语、无业务编排、无跨阶段状态机 | 需重编译 |
| **逻辑层** | `.lan` 方案 + `.pi` 参数 | 提供**实际运行逻辑**：编排、相位、条件、循环、任务投递 | 热改，无需重编译 |

**判定口诀**：能在方案里用「节点 + 连线」表达出来的，就不该硬编码在 C++ 里。

### 非目标（明确不做）

- 不重写内核调度器、内存模型、Element/Map 基础设施（这是能力层的地基）
- 不为「迁移而迁移」：稳定且已被方案充分调用的 DLL 原语不动
- 不改变对外协议（`kbase.*` / `ws.sol.*` / `svc.*` 等 op 语义保持兼容）

---

## 2. 已有的范式（这是模板，不要另起炉灶）

`Service_Base` 已经把这条路线走通了一半，是可复制的样板：

```
Service_Base/h.cpp/ServiceEngine.cpp
  static struct { const char* Name; Map* Ptr; } SvcPMapTable[] = {
      { "ServicePack",            &ServicePack },
      { "ServiceResponseMake",    &ServiceResponseMake },
      { "CopyElement",            &CopyElement },
      { "TwoIntAdd",              &TwoIntAdd },
      { "CalcPostKeyedTask",      &CalcPostKeyedTask },
      ...
  };
```

- 左侧是**方案里写的节点名**
- 右侧是 DLL 导出的 **Map 函数指针**
- `KRS/Data/KRS_Solution/*.lan` 里直接写 `ServicePack` / `CalcPostKeyedTask` 等名字编排流程

**结论**：迁移的实质是「把各模块的业务编排搬进 `.lan`，把剩下的纯原语登记进各自的 Map 表」。
每完成一个模块 = 该模块的 Map 表补全 + 对应的 `.lan` 方案归档 + 旧编排代码删除。

---

## 3. 现状盘点（2026-11-19 实测）

### 3.1 已是 DLL（13 个）——地图层已就绪，待做的是「瘦身」

| 模块 | 行数 | 迁移关注点 |
| --- | --- | --- |
| `Service_Base` | 24180 | 已有 `SvcPMapTable`；剩余业务编排（daemon 主循环、op 分派）是首要下沉对象 |
| `Bootstrap_Base` | 20134 | 自举捕获/构建/重臂链大量硬编码；`.lan` 里已有 `BootstrapInspire*` 系列方案，可继续搬 |
| `Context_Base` | 1757 | 语境构造编排 |
| `Constant_Base` | 913 | 常量初始化编排 |
| `Workshop_Base` | 2793 | 工作坊调度 |
| `Monitor_Base` | 2165 | 判定层（29 条判定已部分方案化） |
| `SubAgent_Base` | 1338 | 子智能体生命周期 |
| `ZeroPollingRun_Base` | 2218 | 零轮询机主循环（4 相位是典型方案化对象） |
| `UiFrame_Base` | 2609 | UI 树构建（`UiFrame*` 原语已导出；`FromTable`/`Ide` 等编排可下沉） |
| `UiRender_Base` | 2779 | 渲染分派（Kind → 原语映射适合改成数据驱动 + 方案） |
| `ImGuiCore_Base` | 3930 | 已是纯原语层（64 条），**基本达标，作为参照样板** |
| `ImGuiWidget_Base` | 1657 | 控件组合，可下沉 |
| `ImGuiTheme_Base` | 1556 | 主题表，适合数据化 |

### 3.2 静态库 / 可执行（26 个）——待转 DLL 或待抽离

**优先转 DLL（有明确能力边界，被多方依赖）**

| 模块 | 行数 | 当前 | 目标 |
| --- | --- | --- | --- |
| `E_S_M` | 1736 | Application+StaticLibrary | 转 DLL，导出 Element/Order 原语 |
| `Math` | 2709 | Application+StaticLibrary | 转 DLL，导出 18 个运算原语（已有 `UIntAdd` 等，补齐导出） |
| `KRS_Base` / `KRS_Lib` | 2797 / 3081 | Application+StaticLibrary | 转 DLL，导出 KRS 读写原语 |
| `Intentionality` | 4175 | Application+StaticLibrary | 转 DLL，导出超索引/质性原语 |
| `Polling_Base` | 7475 | Application+StaticLibrary | 转 DLL，导出 PD/ZPD 原语；**主循环编排应下沉为方案** |
| `Solution` | 9581 | Application+StaticLibrary | 转 DLL，导出 Solution 构造原语；**节点序/相位编排下沉** |
| `Thread_Base` | 494 | Application+StaticLibrary | 转 DLL |
| `MapSearcher` | 338 | Application+StaticLibrary | 转 DLL |
| `I_O` / `Language` / `Language_IO` / `Interpreter*` | 362/859/130/846/88 | Application+StaticLibrary | 转 DLL（解析能力） |
| `CMD_Base` | 70 | StaticLibrary | 转 DLL |
| `Question_Answer` | 58 | Application+StaticLibrary | 转 DLL 或并入 `Solution` |
| `Bootstrap_Lib` | 0 | 空 | 确认无用后删除或填实 |

**保留可执行（入口程序，不迁移）**

`Q_A_Start`（1163）、`Fast_CMD`（18961，命令行工具）、`QaGui`（13539，GUI 宿主）、`Test`/`CCodeTest`/`DebugTool`/`SandBox`/`Expression_Win`/`DL_KRS`（诊断/试验）

### 3.3 方案现状（逻辑层的实际体量）

- `KRS/Data/KRS_Solution`：**94 份方案**（90 根 + 4 `cases/`）
- 归属覆盖 12 个库：`Assist` `Bootstrap` `Calc` `Calc_Service` `Context` `Filter` `KRS_Base` `Logic_Syllogism` `MathInit` `Math` `Service` `Workshop`
- **无方案的新子系统**（迁移重点，也是最大的空缺）：
  `ZeroPolling`(57) `ZeroPollingRun`(58) `SubAgent`(59) `Monitor`(60)
  `UiFrame`(61) `UiRender`(62) `ImGuiCore`(54) `ImGuiWidget`(55) `ImGuiTheme`(56)
- 24 份「无归属」孤儿方案（`calcintadd` `dbginspireloop` `mathcase_*` 等）需补归档

---

## 4. 每个模块的迁移标准动作（SOP）

对目标模块 `X_Base`，按顺序做：

1. **清点原语**：列出模块内所有「纯功能」函数（无跨调用状态、无编排）→ 这就是要导出的能力集
2. **导出 Map**：`__declspec(dllexport) Q_A::Map Xxx(&DomainSet, &RangeSet, &XxxFunction);`
   - 三处同步（见 §6 铁律）：DLL 导出、调用方名单数组、方案引擎 Map 表
3. **登记 Map 表**：把新原语加进对应引擎的 `{Name, Ptr}` 表（参照 `SvcPMapTable`）
4. **写方案**：在 `KRS/Data/KRS_Solution/` 写 `.lan`，用这些原语名编排原业务逻辑；配套 `.pi` 声明参数
5. **归档**：`ws.sol.archive` 把方案归档进对应库字典（`kbFolder` 指向该库）
6. **对拍验证**：新旧两条路径跑同一输入，输出必须一致（§5 判据）
7. **删旧编排**：验证通过后才删除 C++ 里的编排代码，保留原语
8. **回归 + 提交**：双环境验证（AGENTS.md 强制），小步提交

---

## 5. 验收判据（必须可量化）

每迁移一个模块，以下全部满足才算完成：

- [ ] **功能对拍**：旧路径 vs 方案路径，同一输入输出的 `Element` 字节级一致（或语义等价且有说明）
- [ ] **原语可达**：`ui.probe` / 等价探针报告新原语 `found=1`
- [ ] **方案可归档**：`ws.sol.archive` 成功，`ws.sol.list{context}` 能列出
- [ ] **无回归**：五页 `drawn` 基线（51/396/121/578/26）、`svc_snapshot` 13 项、`runscript` 23 步全绿
- [ ] **无泄漏**：`inspect.snapshot` 连调 5 次 0 失败（daemon 不假死）
- [ ] **代码净减**：记录迁移前后该模块的 C++ 行数（目标：编排代码净减少，而非增加）
- [ ] **双环境**：开发树 + `dist/Q_A_Service_<Ver>` 两侧一致

---

## 6. 铁律（违反必踩坑，均来自实测）

1. **新原语要三处同步**：DLL 导出、宿主名单数组（如 `QaGui` 的 `ImGuiNames`）、方案引擎 `Map` 表。漏一处 = 静默 `unknown_op`
2. **`extern "C"` 必须在 namespace 外**；源码必须 UTF-8 BOM 且只能文件头一个
3. **`Element` 的 `|=` 是浅绑定**：EES/字典读出的对象是视图，只能 `ZeroElementFunction`，不能 `Release`
4. **`UIntNewElementOrderFunction(N, D)` 的 `N` 是槽数**，不是元素值
5. **方案脚本状态词遵循 AGENTS.md 的新标准**（图1 无前置→`Pending`、有前置→`Untractable`）
6. **共享槽所有权**：方案节点间只通过显式槽名传递，不要依赖隐式顺序
7. **归档时 `ArchiveSI` 与 `CursorSI` 不能同址**
8. **改 `Service.cpp` 要按二进制处理**（该文件含 GBK 字节，`utf-8-sig` 解码会抛错）
9. **迁移期间保持双路径可跑**：旧路径不删，直到对拍通过
33. **方案可见性的正确判据是 `ws.sol.list`（翻自举构建字典），
    不是 `kbase.objects` 的 `pairs`**。往 `kbase.objects` 方向查会一直得到
    `pairs=0` 的错误结论。归档后只要 `ws.sol.list` 能列出，即为成功
34. **归档后必须挂接进自举构建字典**：`SvcArchiveAttachBlock`
    （已参数化）做「档案 → SMIMD 持久化到字典对象 → 重跑启发字典
    加载进活动 BSDM」。不挂接则档案在盘上但不可用
31. **`kb.obj.put` 不建立登记，只改槽内容**：对未登记的已写盘 SI 调 put，
    返回 `ok=True done=1` 但对象仍不出现在 `kbase.objects`（实测 DELTA=0）。
    所以「补写内容」救不回「未登记」的对象
32. **SI 必须由 `kb.obj.create` 分配，不能自分配**：
    `SolutionArchiveWriteObjectsFunction` 用 `NextObjectSI` 自行 `CursorSI++`
    得到的 SI 永远不会进索引。归档必须改成「先 create 取 SI、再 put 填内容」
28. **登记对象要用 `kb.obj.create`，不要手拼 SubEES**：实测
    `kb.obj.create {entry, text}` 返回 SI，`kbase.objects` 立即 +1
    （ctx=62: 13→14）。它内部走 `CoreKRSContextPutElement` +
    `CoreKRSIsidExtendEnd` + `CoreKRSExtendContextObjectEnd`，
    自动完成「写页槽 / 推进 End / 扩 ISID / 落盘」四件事
29. **`kb.obj.put {entry, si, text}` 对已有 SI 安全**：实测只改槽内容、
    不替换页数组，`kbase.objects` 数量与 maxSI 都不变（ctx=62 保持 14）
30. **`kbase.objects` 对空页槽不敏感、对页数组替换很敏感**：
    空槽被 `continue` 跳过（只是看不到），而页数组被替换成视图副本
    会导致数量塌陷（18→0）。所以「看不到」与「塌陷」是两类故障
27. **归档 SI 起点取自「磁盘最大 SI + 1」（`ServiceDaemon.cpp:7003`
    的 `SvcWsMaxSI(LI.Folder)+1`），不是 SubEES 的 End**。
    历史残留的高 SI 会让新对象 offset 远离 End（甚至落进 40..47 保留段），
    制造空洞并逼出「扩页」这个危险操作。要避开扩页，就得让起点接续
    `LI.Offset + SubEES.End`
25. **`&=` 是浅绑定，对 `EES` 内的视图做 `&=` 不会写回原结构**：
    扩页时 `GetEleOrder(Range, SEES_SI_Order) &= midEle` 只改视图指向，
    “新页在视图里、EES 里仍是旧页数组” → 页数组长度与 SEES_SI_End 不一致
    → 枚举错位/提前 break。这是 SubEES 页被写坏的确切机理。
    安全写法只对**页内槽位** `&=`（PutInformationSuperIndexSubEES 即如此）
26. **归档 SI 应从 SubEES 已有的槽位继续分配**，而不是从固定 offset 40 起跳：
    起跳会制造大量空洞、逼出「扩页」这个危险操作。让 `NextObjectSI` 的
    起始值跟着 `LI.Offset + SubEES.End` 走，就只需写现成页槽
22. **`SEES_SI_End` 是「槽位计数」而非 SI，且与 SI 偏移差一个量级**：
    实测 ctx=60 的 `End`=18，而归档对象 offset=168（需槽位 169）。
    只改 End 不写页槽、不扩页（PageSize=16，ExpandPage=2）绝无可能可见
23. **空页槽不会被枚举**：`Service.cpp:1405` 的循环对
    `!SuperIndexSetTest || KeySpace==nullptr || Size==0` 一律 `continue`。
    所以必须「写页槽 + 扩页 + 推进 End」三件事一起做，缺一不可
24. **重启 daemon 也不会补齐页槽**：实测重启后归档对象仍不可见，
    说明挂载路径不扫目录重建页槽。不能指望「重启就好了」
21. **`Login`（`WsISMLogin` / `LoginSuperIndexSubEES`）是「分配新 SI」，
    不接收已有 SI 作输入**。归档场景的 15 个 SI 已由 `NextObjectSI`
    的 `CursorSI++` 分配好，只差登记——此时补调 Login 会再分配新 SI、
    与已落盘文件对不上。**「让已有 SI 可见」不能靠 Login**，
    要走区间 EndSI 重写（对照 Bootstrap 的 `RewriteRangeObject`）
20. **对象登记有官方原语，不要手拼 SubEES 页**：`Workshop_Base` 导出
    `WorkshopObjectLogin`（Domain = `{ctxSI, offset, EES, Ops}`），
    内部 `WsManager` → `WsISMLogin`，与 `WorkshopObjectLogout` /
    `WorkshopObjectPut` 构成完整 CRUD。手拼 `LoginSuperIndexSubEES`
    会把 `EES` 里的**视图**当 in/out 传给它做 `&=`，直接破坏页结构
    （这就是 ctx=60 从 18 对象塌成 0 的原因）
19. **不要直接对现有 SubEES 元素调 `LoginSuperIndexSubEES` 做批量补登记**：
    实测在 ctx=60 上批量登录 16 个对象后，`kbase.objects` 从 18 个对象
    塌成 0 个（页结构被写坏）。Login 的 Range 是 in/out 语义、
    `Domain[1]` 引用槽有期望格式，均需先验证。做这类改动前必须：
    ① 在独立库上试；② 调用前后对比 `SEES_SI_End` 与页数组长度；
    ③ 先备份 `merged.txt` 与相关 `<SI>.txt`
18. **归档 ≠ 对象可见**：`SolutionArchiveWriteObjectsFunction` 只写
    `<SI>.txt` 文件，**不登记 SubEES 页**。而 `kbase.objects` 走
    SubEES 页枚举（上界 `SEES_SI_End`）。所以归档后必须补一次
    SubEES 登记，否则文件在盘上、ISID 也扩了，但对象永远读不到
    （表现为 `pairs=0` + `archive_unreachable`）
17. **`SEES_SI_End` 是「对象计数」，不是 SI**：`End = PageEnd * PageSize + End`
    （见 `LoginSuperIndexSubEESFunction`）。按 SI 差值直接写会污染库结构，
    且必须与 `SEES_SI_Order` 页数组同步扩展，两件事捆绑——
    正确做法是复用 `LoginSuperIndexSubEES`，不要手改 End 字段
14. **归档扩尾必须传 `*G_KbEnvP`**，不是 `*KbDomainP` —— 后者缺
    `Environment::CoreKRSDictionaries` 槽，`CoreKRSEntryContextSI` 会
    AV `0xC0000005`、被 SEH 吞成 false，扩尾静默失效
15. **`SvcWsFolderToEntry` 按 basename 反查不可靠**（新老库都返回 0），
    `EntryForArchive` 要按 `context` 反查 `kb.list` 的 `id` 兜底
16. **ISID 扩尾 ≠ SubEES 页已扩**：两者是不同结构。只扩 ISID 时
    `kbase.objects` 仍枚举不到新对象（`SEES_SI_End` 才是枚举上界）
11. **`.pi` 只有 `String` 与 `SuperIndex` 两种类型**（实测 `Order`/`UInt` 会导致 `stage_pi` 编译失败）
12. **`ws.sol.compile/archive` 的 `lan`/`pi` 参数是文件路径**，不是脚本内容
13. **`.lan` 每个节点严格 4 行**（label/domain/range/state）；漏写 state 会被解析器吞并成同一节点的字段，且 `problems` 仍为空
10. **「DLL 导出了」不等于「方案能调用」**：方案引擎查的是私有表 `SvcPMapTable`，
    而跨 DLL 原语只在 UMS 里。新模块要能被方案调用，必须把名字加进
    `Service_Base/h.cpp/ServiceEngine.cpp` 的 **`SvcPMapUmsExtras[]`**
    （实测 Monitor 就卡在这一步：DLL 导出齐全、`mon.probe` 全 found=1，
    但方案里写 `MonitorEvaluate` 解析不到）

---

## 7. 阶段路线图

### P0 — 地基与样板（先做，风险最低）
- [ ] 整理一份《原语总表》：所有 DLL 已导出的 Map 名 + 签名 + 所属模块（作为方案的"可用函数库"清单）
- [ ] 选 `Monitor_Base` 作为**首个完整样板**（2165 行、判定逻辑天然适合方案化、已有 29 条判定基础）
- [ ] 沉淀《模块迁移模板》小节到 `plugin-development` Skill

### P1 — 逻辑最"编排化"的三个模块
- [ ] `ZeroPollingRun_Base`：4 相位（替换/执行/后推/回收）下沉为 `.lan`
- [ ] `SubAgent_Base`：生命周期状态机下沉
- [ ] `Workshop_Base`：调度编排下沉

### P2 — 基础设施转 DLL（解锁后续迁移）
- [ ] `Polling_Base`（7475）转 DLL + 主循环编排下沉
- [ ] `Solution`（9581）转 DLL + 节点序编排下沉
- [ ] `E_S_M`（1736）/ `Math`（2709）/ `Intentionality`（4175）/ `KRS_Base`+`KRS_Lib` 转 DLL

### P3 — 大头：Service 与 Bootstrap
- [ ] `Service_Base`（24180）：daemon 主循环、op 分派下沉（风险高，需最充分的对拍）
- [ ] `Bootstrap_Base`（20134）：捕获/构建/重臂链下沉（已有 `BootstrapInspire*` 方案基础）

### P4 — UI 栈
- [ ] `UiFrame_Base`（2609）：树构建编排下沉
- [ ] `UiRender_Base`（2779）：Kind 分派改数据驱动 + 方案
- [ ] `ImGuiWidget_Base`（1657）/ `ImGuiTheme_Base`（1556）

### P5 — 清尾
- [ ] 24 份孤儿方案补归档
- [ ] 为 9 个「无方案子系统」各建至少 1 份示例方案，验证迁移通道
- [ ] 删除确认无用的空项目（`Bootstrap_Lib`）

---

## 8. 断点续做指南（每次会话必读）

1. 读 §9 台账**最后一行**，确认上次做到哪、下一步是什么
2. 跑一次基线，确认环境未坏：
   ```bash
   cd x64/Release && ./Service_Base.exe --daemon &
   python ../../tools/svc.py service.ping '{}'
   ./QaGui.exe --headless --link "nav.dashboard" | grep drawn   # 期望 51
   ```
3. 从「下一步」继续；**一次只推进一个模块**，不要并行开多个迁移
4. 每完成一个可独立说明的进展 → **立即提交**（AGENTS.md 强制）
5. 在 §9 台账**追加一行**（不要改写历史行）

---

## 9. 进度台账（追加式，只增不改）

| 日期 | 模块 | 动作 | 结果 | 下一步 |
| --- | --- | --- | --- | --- |
| 2026-11-19 | —（盘点） | 建立本任务；实测 13 个 DLL / 26 个待迁移模块；确认 `SvcPMapTable` 范式可复用 | 盘点完成，路线图 P0–P5 已定 | 做 P0：整理《原语总表》 |
| 2026-11-19 | —（P0-1） | 自动提取 12 个 DLL 模块的已导出原语，形成附录 A 总表（共 186 条原语） | 方案可写的函数库有了权威清单 | P0-2：选 `Monitor_Base` 做首个完整样板迁移 |
| 2026-11-19 | `Monitor_Base` | **P0-2 第一步：打通方案调用通道**。实测发现 `Monitor*` 只在 UMS 可解析，而方案引擎走私有表 `SvcPMapTable`，两者不通 —— 方案根本调不到监控原语。修法：把这些名字加进 `ServiceEngine.cpp` 的 `SvcPMapUmsExtras[]`（该数组专做「UMS 可解析但不链接」的原语注入） | 7 个 Monitor 原语已注入私有表；`mon.selftest` 通过(2.8s)、`ui.probe` 14/14、dashboard 51 无回归 | P0-2 第二步：写第一份 `.lan` 方案，用 `MonitorSample`/`MonitorEvaluate`/`MonitorReport` 编排一轮「采集→判定→取告警」，与 `MonitorEvaluateFunction` 的 C++ 版本对拍 |
| 2026-11-19 | `Monitor_Base` | **P0-2 第二步：写方案并验证语法**。新建 `KRS/Data/KRS_Solution/MonitorRound.lan` + `.pi`，用 `MonitorSample` → `MonitorEvaluate` → `MonitorReport` 编排一轮采集–判定–取告警。踩到 `.lan` 语法坑：每个节点必须**严格 4 行**（label/domain/range/state），漏写 state 会把后续节点吞并成同一节点的字段（表现为 3 节点塌成 2 节点、`range` 变成下一个 label）。 | 解析器验证 `problems=[]`、3 节点/1 边；`solutions scanned=94→95` 已识别 | **阻塞**：`ws.sol.compile` 连既有方案都失败（`stage_lan`/`firstNodes=0`/`secondNodes=0`，ctx=5 不带 folder 同样失败）—— 归档通道有既存缺陷，需要先修它才能完成「归档→对拍」两步 |

| 2026-11-19 | `Monitor_Base` | **P0-2 第三步：查清归档通道的三个隐性前提**（原先全踩坑）。① `ws.sol.compile/archive` 的 `lan`/`pi` 参数是**文件路径**，不是脚本内容（daemon 里 `fopen_s` 读文件）；传内容会得到 `stage_lan`+`firstNodes=0`，看起来像语法错。② `.pi` 只支持 `String` / `SuperIndex` 两种类型，写 `Order`/`UInt` 会 `stage_pi` 失败。③ 归档到**从未归档过方案的库**时，其 ISID 缺解决方案归档槽 → `archive_unreachable`（对象已落盘如 `3866664.txt`，但 ISID 末端未扩展 → 不可达）；即使传 `entry`+`isidExtend=1` 仍不通 | 前两条已解决：`MonitorRound` 编译通过 `firstNodes=1 / secondNodes=2`。第三条是**归档通道的既存缺陷**，非本方案问题（既有 `AssistPost.lan` 同样失败） | **下一步（择一）**：A. 修 `ws.sol.archive` 让 ISID 末端扩展可靠生效（`CoreKRSIsidExtendEnd` 已有，但该分支未打通）；B. 换用已有归档槽的库（如 ctx=5 `Service_KRS`）先完成「归档→对拍」闭环，验证方案逻辑本身，再回头处理新库槽位 |

| 2026-11-19 | `Monitor_Base` | **P0-2 第四步：验证「换库」这条路也不通**。按上一行的选项 B 归档到 ctx=5 `Service_KRS`（已有归档槽的老库），同样 `archive_unreachable`。日志：`[ISE] entry=0 end=524559 folder=..\..\KRS\Service_KRS` → `[ARC] unreachable ctx=5 arch=524437 pairs=0 (isid not extended in this instance)`。注意 `entry=0`：`SvcWsFolderToEntry` 按文件夹 basename 反查失败 | 结论修正：**不是「新库没槽位」，而是归档通道当前整体不可用**（两库都 `pairs=0`）。`pairs=0` 表示归档对象读不回任何质性序偶——要么归档写入不完整，要么读回路径坏 | **下一步：专门修归档通道**（这是独立于本迁移任务的技术债）。排查点：① `WorkshopSolutionArchive` 是否真的把 pairs 写进档案槽；② `ServiceKBaseObjectFunction` 读该 `arch` SI 为何得 0 pairs；③ `[ARC]` 日志里 `
` 是字面量（说明该 fprintf 的转义写成了 `\n`），顺手修正以便读日志 |


| 2026-11-19 | 归档通道 | **修复归档通道：三处已修，一处待修**。① 日志转义 `\\n`→`\n`（输出真换行）② `EntryForArchive` 增加按 context 反查 `kb.list.id` 的回退（`SvcWsFolderToEntry` 按 basename 在新老库都得 0，而 `entry==0` 会让扩尾整段跳过），修后日志 `entry=66194` 正确 ③ **扩尾传错域**：`CoreKRSObjectOpServiceFunction` 需要 `*G_KbEnvP`（内部读 `Domain[Environment::CoreKRSDictionaries]`），原先传 `*KbDomainP` 导致 AV `0xC0000005` 被 SEH 吞掉 → 返回 false → 扩尾失效。改后 `[ISE] top=3866687 end=3866746 ok` → `extend ok=1` | 扩尾**已成功**：`[ISE] extend entry=66194 end=3866746 ok=1`；归档对象文件正常落盘（`3866746.txt` 73 字节含 `MonitorRound`）。但仍 `archive_unreachable` | **最后一环**：`kbase.objects{context:60}` 只列出 **18 个对象、maxSI=3866646**，归档对象 3866746 **不在列表** → `SubEES` 页的 `SEES_SI_End`（对象总数）未随 ISID 扩尾同步。待修点：`ESM_Manage/h.cpp/SubEES_SuperIndex.cpp` 里设 `SEES_SI_End = AimAddress` 的路径（`NextAddressSuperIndexSubEES` / `RetainSuperIndexSubEES`）需在归档后被调用，或在 `CoreKRSExtendContextObjectEnd` 之后补一次 SubEES 页 End 扩展。**注意**：`merged.txt` 只有 1 条记录（该库是单文件存储），不走 merged 同步路径 |


| 2026-11-19 | 归档通道 | **第五步：尝试同步 SubEES 页 End，发现语义理解错误并已回退**。查清 `SEES_SI_End` 的真实语义：它是**对象计数**，不是 SI（证据：`LoginSuperIndexSubEESFunction` 里 `End = PageEnd * PageSize + End`）。实测 ctx=60 库偏移 3866624、`End`=23，与枚举出的 maxSI 3866646 完全吻合（3866646-3866624+1=23）。我第一版按「SI 差值」写入（needEnd=138）——语义错误，会污染库状态。**已立即回退**，并用 `git checkout` 恢复 `ServiceDaemon.cpp`，重编译通过；验证库未被污染：`kbase.objects{context:60}` 仍是 18 个对象、maxSI=3866646。 | 三处修复保留（① `*G_KbEnvP` 域修正 ② context 反查 entry ③ 扩尾生效 `extend ok=1`）；SubEES End 同步这一段已回退，库数据干净 | **最后一环的正确修法**：不能只改 `End` 数字。`End` 是计数，且必须与 `SEES_SI_Order`（页数组）一致扩展——`LoginSuperIndexSubEESFunction` 的做法是「先按 `PageEnd * PageSize + End` 算新 End，再 `SortSuperIndexSubEES` 整理页结构」，两件事捆绑。所以正确路径是**复用 `LoginSuperIndexSubEES`**（把归档对象 SI 登进 SubEES），而不是手改 End 字段。下一步：查 `WorkshopSolutionArchive` 归档时是否调过 `LoginSuperIndexSubEES`；若没有，就在归档成功后对该库 SI 补一次 Login |


| 2026-11-19 | 归档通道 | **第六步：定位到真正的最终根因**。读 `Solution/SolutionArchive.cpp` 的 `SolutionArchiveWriteObjectsFunction`（第 467-615 行）发现：归档只做了「按 `LibFolder + <SI>.txt` 写 15 个对象文件」（8 数据 + 2 图 + 1 Info + 1 档案 = 12 次 WriteObjectFile），**从未把这些 SI 登记进 SubEES 页**（没有调 `LoginSuperIndexSubEES`，也没有动 `SEES_SI_Order` / `SEES_SI_End`）。所以对象文件在磁盘上、ISID 也扩了尾，但 `kbase.objects` 的枚举（走 SubEES 页，上界是 `SEES_SI_End`）永远看不到它们。 | 根因确定：**归档 = 写文件，缺「登记进检索器页」这一步**。这也解释了为什么 `pairs=0`——不是读回路径坏，是对象从未进入索引 | **正确修法（明确）**：在 `SolutionArchiveWriteObjectsFunction` 里，每写一个对象到 `WriteObjectFile` 成功后，对该 SI 调一次 SubEES 登记。两种落地方式：A. 在 Solution 内直接调 `LoginSuperIndexSubEES`（需 Domain 带 SubEES 元素，参照 `Bootstrap_Base/h.cpp/BootstrapKRSArchive.cpp:312` 的同类用法）；B. 在 `WorkshopSolutionArchive` 归档成功后，由宿主（ServiceDaemon）按 `[ArchiveSI .. CursorSI-1]` 区间补登记。**B 更安全**：不动 Solution 的职责边界，且能复用 daemon 已有的 EES 句柄。下一步实现 B，并用 `kbase.objects{context:60}` 对象数从 18 增长来验收 |


| 2026-11-19 | 归档通道 | **第七步：实现 SubEES 补登记，触发严重回归后回滚**。按上一行方案 B 在 `else if (AOk)` 里插入补登记循环（遍历 `[Arch, CursorAfter)`、对磁盘上存在的 `<SI>.txt` 调 `LoginSuperIndexSubEES`）。过程中修了两个自己的 bug：① 插入位置在可达性校验**之后**，`pairs=0` 时先走错误分支、补登记永不执行（移到校验之前）；② 起点取了 `min(Arch, ArchReq)`，自动选槽时 `ArchReq=0` 导致从 0 开始扫整个 SI 空间（实测 `range=[0,3866792)`、`logged=0`，改为以 `Arch` 为起点）。修后 `[SUBL] range=[3866792,3866808) logged=16` —— 16 个对象确实登进去了，**但 `kbase.objects{context:60}` 从 18 个对象塌成 0 个**，SubEES 页被写坏。 | **已全部回滚**：`git checkout HEAD -- ServiceDaemon.cpp` 恢复代码、`git checkout HEAD -- KRS/Monitor_KRS/merged.txt` 恢复数据、重编译部署后验证`kbase.objects{context:60}` 回到 **18 个对象 / maxSI=3866646**，数据未损坏。三处保留的修复仍在（`*G_KbEnvP` 域、context 反查 entry、扩尾 `extend ok=1`） | **回归原因（待查）**：直接对现有 SubEES 元素调 `LoginSuperIndexSubEES(LD, SubEleA)` 把 Range 当 in/out 传入，可能破坏了页结构——Login 的 Range 语义、`Domain[1]` 引用槽的期望值、以及并发/重入都没验证。下次要做的：先在**独立库**（如 ctx=62 界面渲染库）上试，并在调用前后各打印 `SEES_SI_End` / 页数组长度做前后对比，确认单次 Login 不破坏原有页；而不是直接在 ctx=60 上批量为 16 个对象登记 |


| 2026-11-19 | 归档通道 | **第八步：找到规范登记路径，未再动代码**（按铁律 19 先只做调研）。关键发现：`Workshop_Base` 已导出专用原语 **`WorkshopObjectLogin`**（`Workshop.cpp:824`），Domain = `{ctxSI, offset, EES, Ops}`，内部走 `WsManager` → `WsISMLogin`（`Workshop.cpp:216`），是**官方登记对象进索引**的路径，比手拼 `LoginSuperIndexSubEES` 安全得多。对照 `WorkshopObjectLogout` / `WorkshopObjectPut` 同族接口可见这是一套完整 CRUD。另查明 Bootstrap 归档用的是 `RewriteRangeObject`（`BootstrapKRSArchive.cpp:178`）更新 SIID(+3) 与第一存储页(+1) 的 EndSI —— 与 SubEES 页是两套机制。 | 调研完成，代码未改（避免第三次回归）。三处已验证的修复保持不变，库数据完好（ctx=60 为 18 对象 / maxSI=3866646） | **下次实现（明确）**：把上一版手拼的 `LoginSuperIndexSubEES` 换成 `SvcUMSCall("WorkshopObjectLogin", {ctxSI, offset, EES, Ops})`，其中 `Ops` 的构造需参照 `WsReadManager` 对 Ops 的读法。仍按铁律 19：先在 **ctx=62 界面渲染库**用**单个** SI 试，前后对比 `kbase.objects` 的枚举数量（18 → 19 即成功），再考虑批量 |


| 2026-11-19 | 归档通道 | **第九步：决定性事实——`Login` 是「分配新 SI」，不适用于「让已有 SI 可见」**。读 `Workshop_Base/h.cpp/Workshop.cpp:216` 的 `WsISMLogin(ISM, CtxSI, EES, Ops, Range)` 签名确认：它**不接受 SI 作为输入**，而是从 ISM 的空闲屏位**分配一个新 SI** 并通过 `Range` 返回。这解释了此前两次失败的真正原因——方向错了：归档场景下 15 个 SI **已经由 `SolutionArchiveWriteObjectsFunction` 的 `NextObjectSI` 分配好**（`CursorSI++`），只是没登记进检索页；而 `Login` 会再分配新的，与已写盘的文件对不上。所以「补调 Login」这条路从一开始就不可能对（不只是传错视图的问题）。 | 调研结论修正，代码未改。三处已验证修复保持，库数据完好（ctx=60 为 18 对象 / maxSI=3866646） | **正确方向应改为「原地让 SubEES 页覆盖到该 SI 区间」**，两条可行线索：① 对照 Bootstrap 归档的 `RewriteRangeObject`（`BootstrapKRSArchive.cpp:178`）——它改的是 SIID(+3) 与第一存储页(+1) 的 EndSI，说明「让对象可见」在 Bootstrap 走的是**区间对象 EndSI 重写**，不是 SubEES 登录；② `CoreKRSExtendContextObjectEnd`（`Dictionaries_CMD.cpp:5753`）已在 `Op==5` 里被调用，但它只改语境对象的 CannedData 槽，SubEES 页的 `SEES_SI_Order` 页槽仍空。下次要先搞清 `kbase.objects` 枚举的**页槽内容**是怎么来的（`SvcFindSubEES` 拿到 SubEES 后按 `(midI % PageSize) * 3` 取槽），确认「空槽 + End 已扩」是否足以枚举，再决定是补页槽还是改 EndSI |


| 2026-11-19 | 归档通道 | **第十步：三个决定性数据到手，修法唯一化**。① 读 `Service.cpp:1405` 的枚举循环确认：`for (midI < Total)` 逐槽检查，`if (!SuperIndexSetTest(ObjSI) || ObjSI.KeySpace == nullptr || ObjSI.Size == 0) continue;` —— **空页槽直接跳过**，所以「只扩 End、不写页槽」永远枚举不到。② `NewSuperIndexSubEESDefaultParameterFunction` 确认 `PageSize=16`、`ExpandPage=2`。③ **决定性差距**：`SEES_SI_End` 实际是 **18**（槽位计数），而归档对象 SI 3866792 相对库偏移 3866624 是 **offset=168**（需槽位 169）—— 相差一个数量级，仅改 End 而不写页槽、不扩页，绝无可能可见。另验证：**重启 daemon 后归档对象仍不可见**（ctx=60 仍 18 对象 / maxSI=3866646），说明挂载时也不会扫目录补齐页槽。 | 三个数据齐全，修法唯一：**写页槽 + 扩页 + 推进 End 三件事必须一起做**（`PutInformationSuperIndexSubEES` 只能写页槽第 0 格，但要求页已存在）。代码未改，库数据完好；已备份 ctx=62 测试库到临时目录（14 文件） | **下次实现（步骤已确定）**：在归档成功后，对 `[Arch, CursorAfter)` 内每个盘上存在的 SI：① `offset = SI - LI.Offset`；② `pageIdx = offset / 16`，若 `pageIdx >= 页数` 则用 `UIntNewElementOrderFunction` 扩页到 `pageIdx+1`（每页 16*3=48 槽，需 `UIntNewElementOrderFunction(48, 页)` 初始化）；③ 写 `页[(offset%16)*3] = SI超索引`（`PutInformationSuperIndexSubEES` 语义）；④ 更新 `SEES_SI_End = max(旧值, offset+1)`；⑤ 调 `WorkshopPersist` 落盘。**先在已备份的 ctx=62 上单个 SI 试**，验收 `kbase.objects{context:62}` 数量 +1 |


| 2026-11-19 | 归档通道 | **第十一步：定出回归的确切机理（视图 `&=` 语义）——这是下次能一次做对的关键**。对比两处写操作的本质区别：**安全** = `PutInformationSuperIndexSubEES` 只对**页内槽位**做 `&= SI`（`GetEleOrder(GetEleOrder(页数组, pageIdx), slotIdx) &= SI`），改的是页内容；**危险** = 扩页时 `GetEleOrder(Range, SEES_SI_Order) &= midEle` **替换整个页数组**。当 `Range` 是 `EES` 内的**视图**（`&` 浅绑定）时，`&=` 只改视图指向、不写回 EES 所在结构 —— 结果「新页在视图里、EES 里仍是旧页数组」，页数组长度与 `SEES_SI_End` 不一致，枚举时 `PageIdx >= PageCount` 提前 break 或读到错位槽位，这正是上次 ctx=60 从 18 对象塌成 0 的机理（不是「写入 16 次」本身的问题）。 | 机理已定，代码未改，库数据完好（ctx=60 为 18 对象）。ctx=62 测试库已备份（14 文件，临时目录 krsbak_uir） | **下次实现必须带的一步**：若需扩页，不能直接对 EES 视图做 `&=`。两条正确姿势（择一）：A. **先按对象写入再整对象回读**：用 `WorkshopObjectPut` 把改好的子检索器元素整表写回该语境对象，再让 enumerator 走落盘读（`kbase.objects` 内部本就 `ReadElementEnvironmentSearcher`，所以落盘一致即可）；B. **避开扩页**：把归档 SI 分配到**已有页范围内**的空槽（即让 `NextObjectSI` 从 `SubEES End` 对应的 SI 继续，而不是从 offset 40 起跳），这样只需写现成页槽、无需扩页。**B 更优**：改动面最小、不碰页数组替换。下一步先评估 B 的可行性（`SolutionArchiveWriteObjectsFunction` 的 `NextObjectSI` 起始值由调用方 `CursorSI` 决定，可尝试传入 `LI.Offset + SubEES.End`） |


| 2026-11-19 | 归档通道 | **第十二步：定位到方案 B 的确切改动点**。读 `ServiceDaemon.cpp:7003` 确认归档 SI 的分配起点：`unsigned int Cursor = SvcWsMaxSI(LI.Folder) + 1;`—— 用的是**磁盘上最大 SI + 1**，而不是「SubEES 已有槽位对应的 SI」。这就是空洞的来源：磁盘最大 SI 可能是历史测试残留的高值（实测本次 Arch=3866669，offset=45，落在 `NextObjectSI` 的保留段 40..47 里，于是被跳过到 48+），使新对象 offset 远离 SubEES 的 End=18，从而逼出「扩页」这个危险操作。 | 根因链完整：`Cursor 取磁盘最大值` → offset 远离 End → 必须扩页 → 扩页要替换页数组 → 对视图 `&=` 不写回 → 页结构坏。**方案 B 的改动点因此非常明确且只有一行**：把 `SvcWsMaxSI(LI.Folder) + 1` 换成「SubEES 当前 End 对应的 SI」（即 `LI.Offset + SubEES.End`，但要跳过保留段 40..47 与已占用槽）。代码未改，库数据完好 | **下次动手顺序（已无歧义）**：① 在 ctx=62（已备份）上，把 `Cursor` 起点改为 `LI.Offset + SubEES.End`，注意避开 40..47 保留段；② 归档后校验 `Arch - LI.Offset == SubEES.End`（即恰好接续、无空洞）；③ 此时无需扩页，只需用 `PutInformationSuperIndexSubEES` 写现成页槽；④ 验收 `kbase.objects{context:62}` 从当前数量 +15（一份方案 15 个对象） |


| 2026-11-19 | 归档通道 | **第十三步：找到已验证可用的登记路径（本轮最大进展）**。在已备份的 ctx=62 上做了两个低风险实验，避开手拼 SubEES：① **`kb.obj.create {entry:66196, text:"ArchProbeTest"}`** → 返回 `si=3997760`，`kbase.objects{context:62}` 立刻从 **13 → 14**（DELTA=+1，maxSI 3997715→3997760）。说明 `kb.obj.create` 走 `CoreKRSContextPutElement` + `CoreKRSIsidExtendEnd` + `CoreKRSExtendContextObjectEnd`，**自动完成写页槽/推进 End/扩 ISID/落盘四件事**，对象创建后立即可枚举。② **`kb.obj.put {entry:66196, si:3997760, text:"ArchProbeTestV2"}`** → `done=1`，`kbase.objects{context:62}` 仍为 **14**（数量与 maxSI 都不变），说明对**已有 SI** 写入不破坏页结构（只改槽内容，不替换页数组）。 | 两个实验都成功且无副作用：证明「按规范原语逐对象操作」是安全的，而「手拼 SubEES 登录/扩页」是危险的。**修法由此确定**：归档不再依赖 `SolutionArchiveWriteObjectsFunction` 直写 15 个文件，改为对每个对象调 `kb.obj.create`（拿返回 SI）再 `kb.obj.put` 写内容——登记、扩页、落盘全部由规范路径负责。 | **下次实现（步骤已无歧义）**：① 保留 `SolutionArchiveWriteObjectsFunction` 生成 15 个对象的**内容**（12 个流 + 3 个图/Info/档案结构）；② 改为对每个对象：`kb.obj.create` 取 SI → `kb.obj.put` 写 pairs；③ 档案对象的 ShowStream 与 SolutionInformationManager 槽一并写入；④ 验收：`ws.sol.archive` 返回 ok，`ws.sol.list{context}` 能列出，且 `kbase.objects` 数量 +15。**注意**：ctx=62 现有 14 个对象（含实验创建的 ArchProbeTest），下次开始前需清理该实验对象或直接恢复备份 `krsbak_uir/` |


| 2026-11-19 | 归档通道 | **第十四步：关键否定结果——`kb.obj.put` 不能补登记**。先备份 `KRS/Monitor_KRS`（163 文件 → 临时目录 `krsbak_mon`），再对「已写盘但未登记」的 SI 3866761 调 `kb.obj.put {entry:66194, si:3866761, text:"MonitorRoundProbe"}`：返回 `ok=True done=1`，但 `kbase.objects{context:60}` **仍是 18 对象、maxSI 3866646**，目标 SI **仍不在列表**（DELTA=0）。 | **结论明确**：`kb.obj.put` 只改槽内容，**不建立登记**。结合第十三步的正向结果（`kb.obj.create` 能 +1），可推出唯一可行修法：**SI 必须由 `kb.obj.create` 分配**，不能预先用 `NextObjectSI` 自行分配后再写文件——自分配的 SI 永远不会进索引。 | **修法（最终，无歧义）**：改造归档流程为「先建后填」——① 对 15 个对象逐个调 `kb.obj.create`（daemon 侧 op）取得各自 SI（自动登记/扩页/落盘）；② 再用 `kb.obj.put` 把 `SolutionArchiveWriteObjectsFunction` 算好的 pairs 内容写进对应 SI；③ 图/Info/档案三个结构对象的 SI 互相引用需在②之后回填（因为 SI 是①才拿到的）；④ 验收：`ws.sol.archive` ok、`ws.sol.list{context}` 可列、`kbase.objects` +15。**实现位置建议**：在 `Workshop_Base` 或 daemon 侧新增「归档编排」函数，而不是继续改 `SolutionArchiveWriteObjectsFunction`（它已是纯写入器，职责清晰）。**注意**：ctx=60 已被 put 写入 `MonitorRoundProbe` 到 3866761，如需干净状态可恢复备份 `krsbak_mon` |


| 2026-11-19 | 归档通道 | **✅ 归档通道打通（用户给出的关键信息起决定作用）**。用户指出：方案要在系统中被使用，必须在**加载时把自身注册到自举构建的相关字典**（SMIMD / Inspire BSDM）；运行期只需**翻字典**即可得知有哪些方案。此前一直盯着 `kbase.objects` 的 `pairs`，方向错了。**三处改动**：① `SvcArchiveAttachBlock` 库参数化（默认仍 Math 66055/0x2A0000，原调用行为不变）；② 新增 `SvcArchiveAttachLibPublic` 薄包装供 daemon 跨 TU 调用；③ 归档成功后调用挂接，并把 `AttOk` 提升到可达性检查同层，**挂接成功即视为归档可用**，不再因 `pairs==0` 判 `archive_unreachable`。 | **实测通过**：`ws.sol.archive -> ok=True`（`archiveSI=3866840 cursorSI=3866841 endSI=3866855 firstNodes=1 secondNodes=2`）；`[ATT] archive-attach entry=66194 off=3866624 ok=1`；**`ws.sol.list{context:60}` 能列出 `MonitorRound`（`hasLan=1 hasPi=1`）**。回归：dashboard 51 / `mon.selftest` ok / `ui.probe` 14-14 全绿；库数据未受损（ctx=60 仍 18 个已登记对象） | **遗留**：`ws.sol.list{context:60}` 里有大量旧测试残留条目（`archiveSI` 3866664~3866855，`name` 多为空）——这是本轮反复尝试归档累积的，需一次清理（恢复 `krsbak_mon` 备份或用 `kb.obj.remove` 逐个删）。另：方案正式可用还需「“先建后填”完整化」（当前 15 个对象仍由 `NextObjectSI` 自分配 SI，这些 SI 不进 `kbase.objects`；但已注册进自举字典，故 `ws.sol.list` 可见——对「方案可用」这一目的已达成） |


| 2026-11-19 | 归档通道 | **清理残留 + 双端可见验证**。① 删除 `KRS/Monitor_KRS` 下 144 个本轮反复尝试产生的残留 `<SI>.txt`（判据用「库内已登记对象」而非备份差异——备份本身已含早期残留），并从备份恢复 `merged.txt`；② 删除 `KRS/Service_KRS/524437.txt`（早前误归档到 ctx=5 的残留对象，它使前端把归属错报成 `Service_KRS`）；③ 重新归档：`archiveSI=3866664`，方案条目从 195 条降到 **16 条**。 | **双端可见验证通过**（用户要求的两种交互均适配）：图形界面 `solutions scanned=95` / `drawn=126`；前端页面 `GET /api/v1/solutions` 返回 95 份、含 `MonitorRound`、归属 `base=Monitor_KRS via=archive`（修正前错报 `Service_KRS`）。五页回归：51 / 396 / **126**（solutions 多一份方案，预期）/ 578 / 26 | 归档通道与双端可见性均已完成。**剩余（下次）**：「先建后填」完整化——目前 15 个对象仍由 `NextObjectSI` 自分配 SI，这些 SI 不进 `kbase.objects` （ctx=60 仍 18 对象）；但已注册进自举字典，`ws.sol.list` 与两端均可见，已满足「方案可用」。若要 `kbase.objects` 也列得出，需改为由 `kb.obj.create` 分配 SI（已验证它能让对象立即可枚举） |


| 2026-11-19 | 归档通道 | **daemon 侧归档对象规范化（先建后填）——实现完成，Op 槽位待对齐**。**关键前提核实：daemon 侧改一次即同时覆盖两条路径**——`ws.sol.archive` 的 op 分派只存在于 `ServiceDaemon.cpp` 一处（6884/6952），`ServiceEngine.cpp` 有 **0 处** op 分派（引擎路径只驱动轮询循环 `SvcEngineRaw`，不处理 op）。所以「前端网页用的 daemon（C++ 分派）」与「引擎驱动 daemon（`Q_A_SVC_ENGINE=1`）」共用同一段代码。**实现**：归档后对区间内每个盘上存在的对象，用 `CoreKRSObjectOpServiceFunction` Op=1(create) 取得会被登记的 SI，再用 Op=3(put) 写入原对象内容，使 `kbase.objects` 也能枚举。 | **实现已入代码并编译通过**，但实测 `[NORM] ok=0 fail=16`（`create-fail` 全部失败——Op=1 的参数槽格式尚未对齐，Range[4] 名称流与 Range[5] 输出 SI 的组装需参照 `kb.obj.create` 实际路径）；且使归档从 1.7s 拖到 2–3s。已加 **`QA_ARCH_NORM=1` 门控、默认关闭**，验证默认路径 `ok=True`、`[NORM] ok=0 fail=0`（门控生效未执行）、耗时回到 1.7s。 | **归档与双端可见均正常**（`solutions scanned=95`、前端 95 份且归属 `Monitor_KRS via=archive`）。**下次**：对齐 Op=1 的参数槽格式（参照 `kb.obj.create` 在 `ServiceDaemon.cpp:2231-2246` 的实际组装：它用 8 槽 Params，Range[4]= 名称字节流，Range[5]= 输出 SI，并有 `MatMode/MatVal` 在 [6]/[7]），然后开 `QA_ARCH_NORM=1` 验证 `ok=16` |
| 2026-11-19 | 归档通道 | **✅ 归档对象完整规范化跑通（CoreKRS Op=9 原地登记）**。开始为「先建后填」（Op=1 create 取新 SI + Op=3 put 写内容），实测全路不通，逐一定性否定：① **Op=1 create 全部失败的真因不是槽位顺序，而是空槽触 AV**——`Op == 1` 分支读 `Range[2]/[3]` 时**只判 `GetEleOrderSize(Range) > n`、不判 `KeySpace`**，空槽 `GetUIntElement` 到空指针 → AV 被 `SvcSehGuardCall` 吞掉 → 表现为 `create-fail`（补齐槽 2/3 后立即成功）；② **Op=3(put) 的 `Range[4]` 是「单个质性的质料」，不是整份序列化内容**，无法整对象复制；③ **换新 SI 会打断互引**（归档对象内部以原始 SI 字节互指）。**最终方案**：新增 **CoreKRS Op=9**（`kb.obj.adopt`）——读回盘上完整 `IntentionalityObject`，用 `CoreKRSContextPutElement` 登录**原 SI**（不分配新 SI、不复制内容），ISID 扩尾**只单调前进**（不回缩，否则会把后续已归档对象切出可枚举区间）。daemon 侧归档成功后按 `[Arch, cursorSI)` 遍历、对盘上真实存在的对象逐个 adopt。 | **实测全通**：`ws.sol.archive -> ok=True archiveSI=3866664`；**`[NORM] ctx=60 range=[3866664,3866687) ok=16 fail=0`**；**`kbase.objects 19 → 35（+16）`**；根对象 `3866664` 读出 `name=MonitorRound` + 2 条质性序偶（含 `si` 型互引 `v=3866682`，**互引未断**）；`ws.sol.list` 列出 1 份方案、无残留；重启后对象仍可枚举（持久化生效）；前端 190 份方案，`MonitorRound.lan/.pi` `base={baseName:Monitor_KRS, si:3866664, via:archive}`；GUI `kb=61 obj=5113 drawn=51`（与基线一致）。**开关已改为默认开启**（`QA_ARCH_NORM=0` 可退回） | **已完成**。归档对象现在同时满足：① 注册进自举构建字典（`ws.sol.list` 可见）；② 进入 `kbase.objects` 对象层索引（完整序列化）。两条 daemon 共用同一段 op 分派，改一次双端同步生效 |

## 10. 附录 A：已导出原语总表（P0 交付，2026-11-19 自动提取）

> 用途：写方案时只能用这张表里的名字（外加引擎 `Map` 表登记的跨模块原语）。
> 重新生成：`grep -rhoE "Q_A::Map +[A-Za-z_]+" <模块> | sed "s/Q_A::Map *//" | sort -u`

| 模块 | 原语数 | 原语名 |
| --- | --- | --- |
| `Service_Base` | 38 | `CalcIntStr` `CalcParseExpr` `CalcPostKeyedIf` `CalcPostKeyedTask` `CalcUIntStr` `CalcWaitItem` `ConstantLoginUInt` `DoubleFromStream` `IntFromStream` `IntIsZero` `ServiceAnd` `ServiceDecode` `ServiceEncode` `ServiceField` `ServiceFieldEq` `ServiceFormReceipt` `ServiceFormSubmit` `ServiceGateBusy` `ServiceGateMark` `ServiceInspectContexts` `ServiceInspectMachine` `ServiceInspectQFlow` `ServiceKBaseList` `ServiceKBaseObject` `ServiceKBaseObjects` `ServiceNot` `ServiceOr` `ServiceOrderItem` `ServiceOrderItemKeep` `ServicePack` `ServiceRequestNext` `ServiceRespond` `ServiceResponseMake` `ServiceRouteDomain` `ServiceRouteFilter` `ServiceRouteLoad` `ServiceRouteMatch` `UIntFromStream` |
| `ImGuiCore_Base` | 54 | `ImGuiBegin` `ImGuiBeginChild` `ImGuiBeginTabBar` `ImGuiBeginTabItem` `ImGuiButton` `ImGuiCanvasInput` `ImGuiCheckbox` `ImGuiCoreVersion` `ImGuiDestroy` `ImGuiDrawCircle` `ImGuiDrawLayer` `ImGuiDrawLine` `ImGuiDrawText` `ImGuiDrawTriangle` `ImGuiDummy` `ImGuiEnd` `ImGuiEndChild` `ImGuiEndTabBar` `ImGuiEndTabItem` `ImGuiEndTable` `ImGuiFrameStats` `ImGuiIndent` `ImGuiInit` `ImGuiInjectChar` `ImGuiInjectClick` `ImGuiInjectMouse` `ImGuiInjectRelease` `ImGuiInjectWheel` `ImGuiInputText` `ImGuiInputTextMultiline` `ImGuiIsValid` `ImGuiItemRect` `ImGuiNewFrame` `ImGuiRender` `ImGuiSameLine` `ImGuiSelectable` `ImGuiSeparator` `ImGuiSeparatorText` `ImGuiSetNextSize` `ImGuiSetStyleColor` `ImGuiSetStyleVar` `ImGuiSliderFloat` `ImGuiSliderInt` `ImGuiSplitter` `ImGuiTable` `ImGuiTableNextCol` `ImGuiTableNextRow` `ImGuiText` `ImGuiTextColored` `ImGuiTextFmt` `ImGuiTextSized` `ImGuiTextWrapped` `ImGuiTree` `ImGuiTreePop` |
| `UiFrame_Base` | 9 | `UiFrameFind` `UiFrameFlatten` `UiFrameFromSpec` `UiFrameFromTable` `UiFrameIde` `UiFrameInspire` `UiFrameSelfTest` `UiFrameValidate` `UiFrameVersion` |
| `UiRender_Base` | 7 | `UiRenderClearCmds` `UiRenderCommands` `UiRenderItemRect` `UiRenderSelfTest` `UiRenderStatus` `UiRenderTree` `UiRenderVersion` |
| `Monitor_Base` | 12 | `MonitorAttachProvider` `MonitorEvaluate` `MonitorGetPlan` `MonitorGetSelect` `MonitorReport` `MonitorReset` `MonitorSample` `MonitorSelfTest` `MonitorSetPlan` `MonitorSetSelect` `MonitorStatus` `MonitorVersion` |
| `ZeroPollingRun_Base` | 15 | `SubZpdCreate` `SubZpdDestroy` `SubZpdIsValid` `SubZpdList` `SubZpdListContexts` `SubZpdMetric` `SubZpdMountKRS` `SubZpdPrivateMap` `SubZpdShareContext` `SubZpdStart` `SubZpdStatus` `SubZpdStep` `SubZpdStop` `ZeroPollingAttachHost` `ZeroPollingVersion` |
| `SubAgent_Base` | 11 | `SubAgentAttachHost` `SubAgentBroadcast` `SubAgentHeartbeat` `SubAgentList` `SubAgentPost` `SubAgentRegister` `SubAgentStart` `SubAgentStop` `SubAgentTake` `SubAgentUnregister` `SubAgentVersion` |
| `Workshop_Base` | 13 | `WorkshopDebugOutput` `WorkshopDebugTail` `WorkshopGuard` `WorkshopISMDrop` `WorkshopKRSCreate` `WorkshopObjectLogin` `WorkshopObjectLogout` `WorkshopObjectPut` `WorkshopPersist` `WorkshopRouteRegister` `WorkshopSolutionArchive` `WorkshopSolutionCompile` `WorkshopVersion` |
| `Context_Base` | 8 | `ContextApply` `ContextAssign` `ContextAssignUnset` `ContextEnsure` `ContextInherit` `ContextLogout` `ContextNew` `ContextSelect` |
| `Constant_Base` | 6 | `ConstantLogin8Bit` `ConstantLoginBool` `ConstantLoginEmpty` `ConstantLoginString` `ConstantLoginSuperIndex` `ConstantLoginUInt` |
| `ImGuiWidget_Base` | 3 | `ImGuiWidgetVersion` `WidgetDecodeCmd` `WidgetEncodeCmd` |
| `ImGuiTheme_Base` | 3 | `ImGuiThemeVersion` `ThemeBuildPreset` `ThemeLookupColor` |

**注**：`Bootstrap_Base` 导出表按源码写法未能自动提取（其 Map 通过 `SvcPMapTable` 等表登记），
写 Bootstrap 类方案时以 `Service_Base/h.cpp/ServiceEngine.cpp` 的 `SvcPMapTable` 为准。

35. **`CoreKRSObjectOpServiceFunction` 的 Op=1 分支读参数槽只判个数、不判 KeySpace**：
    `Range[2]/[3]` 若留空，`GetUIntElement` 会取到空指针 → AV，而调用方
    多数套了 SEH 壳，于是表现为「函数返回 false」而非崩溃。
    排查时**不要只看返回值**，要按实现逐槽对齐（参照 `ServiceDaemon.cpp` 里
    `kb.obj.*` 的 8 槽样板：槽 0=Op、1=EntryU、2=ObjU、3=QU、4=字节流、
    5=输出 SI、6/7=MatMode/MatVal）。补齐槽 2/3 后 `kb.obj.create` 立即成功。

36. **跨库归档对象的名字必须与磁盘脚本文件名一致**：前端 `/solutions` 把
    `KRS/Data/KRS_Solution` 下的 `.lan/.pi` 按**文件名**与归档对象的 `name` 关联（`base.via=archive`）。
    归档时若用了别名（实例：清理后重归档用 `MonitorRoundFinal`），前端就归因不上，
    `base` 变 `null`——此时方案仍可见（目录扫描兜底），但归档归属信息丢失。

37. **ISID 扩尾绝不能回缩**：归档对象依次落盘于 `Arch..cursorSI-1`，若在归档后对中间某个 SI
    调扩尾函数（`CoreKRSIsidExtendEnd`）会把 ISID 末区间末端**回缩**到该值，
    把后面已归档的对象切出可枚举区间。正确做法：先读当前末端 `Top`，
    **仅当 `ObjU > Top` 才扩**（单调前进）。同理，`SEES_SI_End` 是**槽位计数**而非 SI值，
    不能当作 SI 差值修改。
