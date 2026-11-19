# GUI 脚本化移植方案（C++ → 脚本语言）

> 目标：图形界面不再由 C++ 直接调用 imgui 库完成呈现，
> **改为向内核递交一个「图形界面启动任务」，由自举构建逐步展开完成启动/运行/关闭**。

---

## 一、现状盘点（已完成审阅）

### C++ 当前承担的职责（`QaGui/h.cpp/QaGuiMain.cpp`，12462 行）

| 阶段 | C++ 代码位置 | 内容 |
|---|---|---|
| 启动 | `8919` `InitGui(1280,800,"Q_A 图形界面")` | `ImGuiInit` 建上下文+真窗口 |
| 帧循环 | `10264` `for(;;)` | 循环体由 C++ 控制 |
| 帧开始 | `10412` `CallUi("ImGuiNewFrame")` | 每帧 NewFrame |
| 交互注入 | `10386`/`11448`/`11512` | 鼠标/滚轮/点击注入（测试用） |
| 建树 | `9298` `BuildPage(...)` | **~4000 行 C++** 构建整棵 UI 树 |
| 渲染 | `11765` `CallUi("UiRenderTree")` | 树 → 绘制指令 |
| 呈现 | `12008` `CallUi("ImGuiRender")` | Render + Present |
| 关闭 | `12414` `CallUi("ImGuiDestroy")` | 释放后端与上下文 |

**关键观察**：C++ 里其实**已经全是 `CallUi("ImGuiXxx")` 按名调用**（经 UMSO），
没有直接链接 imgui。所以「不直接调 imgui」这条已经成立；
真正要移的是**「谁来决定调哪些原语、按什么顺序、循环几次」**——
即控制流与页面内容，目前硬编码在 C++。

### 已确认的机制事实

1. **ImGui 原语已在 UMSO**：`imgui.probe` 全部 `found=1`；
   `imgui.runscript` 能按节点序执行 `.lan`（`steps` 全 `ok=1`）。
2. **`.lan` 节点可以直接写 ImGui 映射名**（上一轮实测 `ImGuiInit` 节点状态变 `done`）。
3. **循环机制现成**：`FilterIterate.lan` 用 `BootstrapPostInspireQuestion`
   自我重投递实现迭代。GUI 的每帧循环可照此写。
4. **`.lan` 硬限制**：每块 ≤32 节点，只认前两块。

---

## 二、本轮已完成的基础设施

### 1. 同模块原语转发桥（关键）

**问题**：把 `ImGuiCore_Base.dll` 的 `Map*` 直接挂进引擎私有表 →
释放时走 `Service_Base` 的堆 → `[MF] bad-free kind=FOREIGN` → 崩溃。

**解法**（`ServiceEngine.cpp`）：
```cpp
static bool SvcUmsFwd_ImGuiInit(Element& D, Element& R) {
    return SvcUMSCallPublic("ImGuiInit", D, R);   // 按名去 UMSO 调真 Map
}
static Map SvcUmsFwdMap_ImGuiInit(&NullElementSet, &NullElementSet, SvcUmsFwd_ImGuiInit);
// 72 个这样的转发，登记进 KRSPDZ_PMapSet
```
跨模块只发生**调用**，不发生**释放** → 堆归属正确。

已覆盖：ImGui 上下文/窗口/控件/画布/样式/输入注入、UiRender 树、SubAgent 共 72 个。

### 2. `SvcUMSCall` 跨 TU 暴露
原本在匿名命名空间（内部链接），加 `SvcUMSCallPublic` 薄转发。

### 3. 生命周期脚本骨架（3 份，已编译+归档）

| 方案 | 图2 内容 |
|---|---|
| `UiLifecycleBegin` | `ImGuiInit (WinW WinH TitleS) → GuiCtx` |
| `UiLifecycleFrame` | `ImGuiNewFrame → UiRenderTree → ImGuiRender` |
| `UiLifecycleEnd` | `ImGuiDestroy` |

---

## 三、后续移植方案（分五步，按依赖顺序）

### 步骤 1：UI 编排原语（新建知识库 `UiOrchestra_KRS`）

**为什么新建**：这些原语既不属于 ImGui 库（它们是**编排**，不是绘制），
也不属于 Bootstrap 库（那是启发机制）。职责是「脚本如何驱动一个持续运行的帧循环」。

所需原语（草案）：

| 原语 | 作用 | 为什么必须 |
|---|---|---|
| `UiFrameTick` | 帧计数器 + 退出条件（窗口关闭/帧数上限） | `.lan` 无循环变量 |
| `UiLoopRepost` | 把当前任务键重新投递给自己（下一帧） | 循环载体（可复用 `BootstrapPostInspireQuestion`，但它需要任务键槽位管理） |
| `UiPageSelect` | 当前页 ID → 页面方案名 | 页面切换在脚本侧决策 |
| `UiDataFetch` | 按 op 名取 daemon 数据，结果写入共享槽 | 页面内容需要数据（对应 C++ 的 `FetchTable`） |
| `UiLayoutBegin/End` | 容器嵌套（Panel/Tabs/Columns） | 对应 C++ 的 `MakeContainer` |

**验收**：每加一个原语，用一份最小 `.lan` 在沙盒里跑到 `done`。

### 步骤 2：帧循环脚本化

```lan
{  UiAppRun  ( Engine )  AppDone  Pending  }
{
    UiFrameTick          ( FrameNo MaxFrames )   TickOk    Tractable
    UiLifecycleFrame     ( GuiCtx )              FrameAlive TraUntractable
    UiAppRun             ( Engine )              Repost     Pending   ← 自投递=下一帧
}
```
要点：`UiAppRun` 自投递节点**无前驱之外**还要能终止（靠 `UiFrameTick` 的退出条件）。

### 步骤 3：页面树脚本化（工作量最大）

C++ 的 `BuildPage` ≈4000 行，按页拆成独立方案：

| 页面 | 现有 C++ 函数 | 对应脚本方案 |
|---|---|---|
| 仪表盘 | `BuildDashboard` | `UiPageDashboard` |
| 知识库 | `BuildKbasePage` | `UiPageKbase` |
| 方案 | `BuildSolutionsPage` | `UiPageSolutions` |
| 数据面板 | `BuildDataPage` | `UiPageData` |
| 工作区 | 其他 | `UiPageWorkspace` |

每页拆成「骨架方案（布局） + 若干控件组方案」，用启发占位串联
（沿用已确立的 `Pending`（无前置）/ `Untractable`（有前置）规则）。


> **2026-11-19 更新：委托通路已打通（`--delegate`）**
>
> 已在 `QaGuiMain.cpp` 中实现，`--build-cpp` 保留旧路径作回退：
>
> ```
> QaGui --delegate UiFramePage [--pump-rounds N] [--pump-interval ms]
> ```
>
> 实现要点（与下面「删除 ~4000 行」的原始设想有偏差）：
> * **不能**让 GUI 直接显示脚本的 ImGui 窗口——脚本的 `ImGuiInit` 跑在
>   daemon 进程内、每帧建销窗口，QaGui 是另一个进程拿不到。
> * 正确切法：脚本算「这一屏该有什么」（快照），GUI 在自己进程里用
>   DSL（`UiFrameFromSpec`）画出来。进程边界不动。
> * 泵跑后台线程：`sandbox.step` 单步 164ms，放进渲染帧会把帧率钉死在 6FPS。
>
> 双端实测一致（`tools/verify_delegate.py`）：
> 开发侧与 dist/W5.34 均 first=3 → peak=81 → 稳定。
>
> 剩余：`BuildPage` 等 ~4000 行尚未删除（作为回退保留）；
> 页面树脚本化（步骤 3）完成后才能删。

### 步骤 4：QaGui 退化为「任务递交器」

最终 `QaGuiMain.cpp` 只保留：
1. 解析命令行
2. 向内核递交 `UiAppRun` 任务（`sandbox.task.post` 或 `ws.route.register`）
3. 泵轮询（或在引擎线程里跑）
4. 退出

删除 `BuildPage` / `PageMain` / 各 `BuildXxxPage` 等 ~4000 行。

### 步骤 5：双端验证 + 打包

- 开发环境：`QaGui --headless` 应能画出与现在一致的界面
- 打包环境：`dist/Q_A_Service_W<x>/` 内同样验证
- 回归：五页数据不退化

---

## 四、当前阻塞（必须先解决）

**`sandbox.task.register` 带 `archive` 参数会崩溃**：
```
[NORM] ctx=60 range=[...] ok=16 fail=0
[RL] s5
[GV] av=addr=0000000000000000
[FATAL] code=0xC0000005
```
- 旧版 W5.32 二进制**同样崩溃** → 既有问题，非本轮引入
- 影响：无法在沙盒里把脚本方案跑到 ImGui 节点，端到端验证被挡住

**不阻塞的部分**：`ws.sol.compile` / `ws.sol.archive` 都正常，
桥接层已编译通过并已正确接入 `KRSPDZ_PMapSet`。

**下一步应先修这个崩溃**，否则步骤 2 之后都无法验证。
定位建议：`[RL] s5` 在 `Service.cpp:443`，其后的路由重载链
（`ServiceRouteAppend` / `SvcRouteLoadSLM`）在注册触发重载时对空元素解引用。

---

## 五、估量与风险

| 步骤 | 相对工作量 | 风险 |
|---|---|---|
| 1 编排原语 | 中 | 中（新库+新原语，需逐个验证） |
| 2 帧循环 | 小 | 高（自投递循环的终止条件、捕获链重入） |
| 3 页面树 | **大**（4000 行 C++ 改写） | 中（逐页可独立验证） |
| 4 QaGui 退化 | 小 | 低 |
| 5 验证打包 | 中 | 低 |

**最关键的风险点**：步骤 2 的帧循环。`.lan` 的启发替换是「一次性展开」语义，
用它做「每帧重复」需要靠自投递，而自投递会持续占用捕获链——
QaGui 目前是单线程同步循环，改成异步捕获驱动后，帧率与输入延迟可能显著变化。
**建议步骤 2 先做「每帧一次投递、C++ 侧泵」的混合模式验证可行性，再决定是否完全异步。**
---

## 六、本轮实证结果（2026-11-19 更新）

### 已跑通：脚本驱动完整生命周期

`UiMinTest4` 整条链 `chain=done`，7 节点全 done：

```
ImGuiInit → ImGuiNewFrame → ImGuiRender → ImGuiDestroy
  → CopyElement → BootstrapSemRelease
sandbox.vars: WinHandle=1  FrameOk=1  Rendered=1（均为成功返回值）
```

**这证明「图形界面启动/运行/关闭可完全由 .lan 完成」是成立的**，
不再需要 C++ 直接调用 imgui。

### 四个静默失败坑（详见 solution-script-writing 期四十九）

1. 参数个数必须 = 签名长度（`ImGuiInit "uusu"` 要 4 个）
2. 输出槽类型必须 = 原语返回类型（写错时 `ante=[]`，前驱建不起来）
3. 图2 末尾必须有 `BootstrapSemRelease`（否则链停 `waiting`）
4. `.pi` 字面量不能含空格

### 两个引擎缺陷（已修并提交）

- `SandboxSegFolder` 硬编码段表缺新库 → 加按文件反查兜底
- `ServiceRouteDomainFunction` 深拷贝抛 SEH，`catch(...)` 接不住 → 加 `__try/__except`

### 未解决：UiLifecycleRun 不展开

```
UiLifecycleRun: 根 archiveSI=3866984，数据对象 3867224+
                              ↑ 相隔 240 槽（非连续）
UiMinTest4:     根 3867208，数据紧随其后（连续）→ 能展开
```

**当前判断**：根对象与数据对象跨了多个 16 槽段时，展开路径失败。
需查 `SolutionArchiveReadFromFolder` 对 `ArchiveSI` 与 `Cursor` 间隔的假设，
或归档时强制让 `Cursor = Arch + 1`（本次尝试因 `archive_si_unavailable`
和 `archive_unreachable` 未成功，需先清出连续空闲区）。

**下一步建议**：在干净库（上下文 62/UI_Render_KRS，已有备份）上
先验证「根与数据连续」是否确实是展开的必要条件，再决定改归档侧还是读档侧。

---

## 七、帧循环可行性验证（2026-11-19）

### 已验证：自投递确实能产生新链

`UiLoopTest.lan`：

```
ImGuiIsValid      ( EmptyElement )        ValidFlag   Tractable
BootstrapPostIf   ( Engine ContinueFlag SelfKey ) RepostAddr TraUntractable
CopyElement       ( DoneS )               LoopDone    TraUntractable
BootstrapSemRelease ( Engine SemKUiLoopTest ) SemRelLoop TraUntractable
```

投递后泵若干步，`sandbox.step` 显示：

```
chains=2  states=['waiting', 'posted']
```

即 `BootstrapPostIf` 成功挂起了一个**同键的新占位**（state=`posted`），
循环载体在机制上成立。

### 阻塞：同键自投递不被消费

```
[CATCH] skip a=6 raw=0x101 key=UiLoopTest
```

`raw=0x101` = `QN_Pending(0x1) | QN_Inspire(0x100)`，按约定这是**应被捕获的
投递占位符**，但捕获链跳过了它——因为该键正是**当前存活链的键**，
同键重捕获会形成自捕获死循环，引擎有保护性跳过。

新链因此停在 `posted`，不再推进。

### 对帧循环设计的影响（重要）

「每帧把同一任务键重投给自己」这条路**走不通**。可选变通：

| 方案 | 做法 | 代价 |
|---|---|---|
| A. 键带序号 | 每帧投 `UiFrame_<n>`，n 递增 | 需要帧计数原语 + 键拼装原语，且方案会无限增长 |
| B. 双键乒乓 | `UiFrameA` / `UiFrameB` 互相投递 | 只需两份方案，键不增长。**推荐** |
| C. 引擎侧放开 | 允许同键重捕获但加深度上限 | 改引擎核心，风险高 |

**结论**：步骤 2（帧循环）应采用**方案 B（双键乒乓）**。
这不需要新建 UiOrchestra_KRS 的循环原语，`BootstrapPostIf` 已够用，
只差一个「帧计数/退出条件」的判定来源。

---

## 八、双键乒乓实测（2026-09-19 续）

### 结果：B 键始终 idle，A 键停在 posted

```
archive SI: UiFrameA=3866989  UiFrameB=3866990
register(A) ok / post(A) ok
round 0..7: A=['waiting','posted']  B=['idle']   （8 轮不变）
```

### 关键日志

```
[SCOPE] build key=UiFrameA nodes=[25,29) params=10 snap=4 vars=10
[CATCH] skip a=6 raw=0x101 key=UiFrameA
[PIF] 计数 = 0        ← BootstrapPostIf 从未执行
```

### 根因（两个叠加）

1. **`BootstrapPostIf` 节点根本没跑到**
   `[PIF]` 日志计数 0。原因是它前面有 `ImGuiNewFrame`，
   而帧解决方案里 `GuiCtx UInt 0` 没有真实句柄（没有先跑 `ImGuiInit`），
   `ImGuiNewFrame` 永远推进不了 → 后续节点（含 PostIf）永不执行。
2. **即使执行了，A 键的自投递仍会被 `[CATCH] skip` 跳过**
   与第七节同因：该键是当前存活链的键。

### 修正方向

双键乒乓要成立，必须满足：
- 帧方案**先拿到有效 GuiCtx**（由独立的 UiLifecycleBegin 产出并写入共享槽，
  或帧方案内含 Init/Destroy）；
- 投递目标键 `UiFrameB` **不是当前链的键**（这条已满足）；
- 但 A 自己的 `posted` 占位仍会被跳过 —— 这说明**发起链自身也在被反复扫描**，
  它停在 posted 而不是结束，是 `CopyElement→FrameADone` 没有落定。

**结论**：帧循环的障碍不是「投递」本身，而是
**发起链没能正常收尾**（停在 waiting/posted），
导致后续帧的投递占位堆积而不被消费。

### 下一步（明确）

1. 先让帧方案能在**有效 GuiCtx** 下跑完一次（不含投递），确认 `chain=done`；
2. 再加投递节点，观察 A 链是否收尾、B 链是否被构建；
3. 若 A 收尾后 B 仍 idle，则问题在「跨键投递的消费条件」，需查
   `DbgPendingRouteHit` / `DbgCatchScanCore` 对 posted 占位的前驱检查。

---

## 九、跨键投递实测：仍被 CATCH 跳过（2026-11-19 终）

### 实验

`UiFrameSelf` (→ NextKeyB=UiFrameSelf2) 与 `UiFrameSelf2` (→ NextKeyA=UiFrameSelf)
互投，两份方案都已归档（si=3866993/3866994）。

### 结果

```
round 0..7: Self=['idle']  Self2=['waiting','posted']
[CATCH] skip a=6 raw=0x101 key=UiFrameSelf2
```

投递**确实产生了跨键占位**（Self2 出现 `posted`），但**同样被 CATCH 跳过**。

### 关键结论（本轮最重要的一条）

`[CATCH] skip raw=0x101` **不是"同键保护"，而是一条普遍规则**：
`DbgCatchScanCore` 只消费满足「前驱全部落定」的投递占位符。

`BootstrapPostIf` 挂出的占位节点**没有前驱**（它是独立挂到特殊问答流图的），
所以 ante 检查很可能把它判成"前驱未落定"或"无前驱不可捕获"而跳过。

### 对帧循环的最终判断

用 `BootstrapPostIf` 做帧循环**不可行**——它挂出的占位进不了捕获链。
可行的替代：

1. **`BootstrapPostInspireQuestion`**：看 FilterIterate 的用法，它挂的占位是
   带前驱语义的（挂在当前链尾），可能能被捕获。**下一步优先试这个**。
2. 或者由 daemon 侧按帧驱动：C++ 侧每帧 `sandbox.task.post` 一次 ——
   但这违背"完全脚本驱动"的目标，只能作为过渡。
3. 或者在引擎侧放开「无前驱的 0x101 占位」的捕获条件（改 `DbgCatchScanCore`），
   风险中等但一劳永逸。

### 本轮已达成的能力（可交付）

尽管帧循环未成，以下已经完全跑通并验证：

- 脚本驱动 ImGui 完整生命周期：Init→NewFrame→Render→Destroy→收尾，chain=done
- 插件原语可被脚本调用（同模块转发桥，72 个）
- 两个引擎缺陷已修（段基反查、路由深拷贝 SEH）
- ISID 扩尾默认开启（归档即可见）

---

## 十、帧循环跑通（2026-11-19 成功）

### 结论：`BootstrapPostInspireQuestion` 能循环，`BootstrapPostIf` 不能

| 原语 | 投递结果 | 能否循环 |
|---|---|---|
| `BootstrapPostIf` | `[CATCH] skip raw=0x101`，占位无前驱不被消费 | **不能** |
| `BootstrapPostInspireQuestion` | 占位带链尾前驱语义，正常被捕获构建 | **能** |

### 实测（UiLoopQ ↔ UiLoopQ2 双键乒乓）

```
r0  Q n=3 ['done','done','posted']       | Q2 n=3 ['done','running','built']
r3  Q n=4 ['done','done','done','built'] | Q2 n=4 ['done','done','running','built']
r9  Q n=6 ['done','done','done','done']  | Q2 n=6 ['done','done','done','done']
```

链数量随轮次持续增长，两键交替 `done`，`running`/`built`/`posted` 反复出现
→ **投递→捕获→构建→执行→再投递 的闭环成立**。

### 两个必要条件（踩过）

1. **必须用 `BootstrapPostInspireQuestion`**，不是 `PostIf`
2. **两个键都必须 `sandbox.task.register{archive:SI}`**
   只注册被投递的发起键不够——Q2 会一直停在 `pending` 永远不展开。
   （`[AUTO] route+` 只自动登记被 post 的那个键）

### 已知风险

- 链数量无上限增长（r0=3 → r9=6），实际使用必须加**退出条件**，
  否则无限堆积。退出条件可由 `ContinueFlag`（Bool 共享槽）控制
  `BootstrapPostIf` 式的条件判断，或用帧计数。
- 本次未做帧率/延迟测量。

### 至此，步骤 1、2 的机制验证完成

- 步骤 1（编排原语）：`BootstrapPostInspireQuestion` + 双键乒乓已够用，
  **不需要新建 UiOrchestra_KRS 的循环原语**
- 步骤 2（帧循环）：机制成立，缺退出条件与帧计数
- 剩余：步骤 3 页面树脚本化（工作量最大）、步骤 4 QaGui 退化、步骤 5 验证打包

---

## 十一、帧循环 + ImGui 合并实测（2026-11-19）

`UiFrameLoopA ↔ UiFrameLoopB`（各含 Init 外置的 NewFrame/Render + PostInspireQuestion）

```
r0  A n=2 ['pending','idle']      | B n=1 ['idle']
r2  A n=2 ['done','posted']       | B n=2 ['pending','idle']
r5  A n=2 ['done','posted']       | B n=2 ['done','posted']
r7  A n=2 ['done','posted']       | B n=2 ['done','posted']   ← 停在这
```

**跑通了一轮完整乒乓**（A done → B done），但之后不再推进。

### 卡点日志

```
[CATCH] skip a=6 raw=0x101 key=UiFrameLoopA
[CATCH] skip a=0 raw=0x101 key=UiFrameLoopB
```

两个键的投递占位都被跳过。

### 与 UiLoopQ 成功案例的差异（重要线索）

| | UiLoopQ（成功，链数 3→6） | UiFrameLoopA（卡住） |
|---|---|---|
| 节点序 | PostInspireQuestion 在**最后**（CopyElement 之后无） | PostInspireQuestion 之后还有 CopyElement |
| 图2 节点数 | 7 | 4 |
| ImGui 节点 | 有 Init/NewFrame/Render/Destroy（自带 Ctx） | **只有 NewFrame/Render，GuiCtx 来自外部 Common 槽（无真实句柄）** |

推断：`UiFrameLoopA` 的 `GuiCtx` 没有真实句柄，`ImGuiNewFrame`/`Render`
虽然报了 done，但 `PostInspireQuestion` 挂出的占位在**下一轮构建时**
因为上下文缺失而无法被消费 → 被 skip。

### 下一步（明确）

1. 帧方案必须**自带 ImGuiInit 产出有效 Ctx**（或由 Begin 方案写好共享槽后再跑帧方案）；
2. 或者把 PostInspireQuestion 移到图2 **末尾**（照 UiLoopQ 的成功形状）；
3. 两者都试，逐一排除。

---

## 十二、帧循环 + ImGui 完整跑通（2026-11-19 成功）

### 结论：脚本可以每帧真正驱动 ImGui 渲染

`UiLoopSelf ↔ UiLoopSelf2`（各自**自带 ImGuiInit/NewFrame/Render/Destroy**，
`BootstrapPostInspireQuestion` 置于图2 **末尾之后**）：

```
r0  A ['done','posted']                 | B ['waiting','posted']
r3  A ['done','done','posted']          | B ['done','running','built']
r6  A ['done','waiting','done','built'] | B ['done','done','running','built']
r9  A 6条 ['done','done','done','done'] | B 5条 ['done','done','done','done']
```

链数量随轮次持续增长，`running`/`built`/`posted` 反复出现
→ **每帧都执行了 ImGuiNewFrame + ImGuiRender 并投出下一帧**。闭环成立。

### 使能条件（与上一轮失败的差异，两条都必要）

1. **帧方案必须自带 `ImGuiInit` 产出有效 `GuiCtx`**
   上一轮 `UiFrameLoopA` 的 Ctx 来自外部 Common 槽、无真实句柄 →
   跑一轮就卡。本轮每份帧方案自己 Init/Destroy。
2. **`BootstrapPostInspireQuestion` 放在 ImGui 节点之后**
   （上一轮它后面还有 CopyElement，位置更靠前）

### 累计已跑通的完整能力链

```
投递 UiLoopSelf 任务
  → 捕获构建 → ImGuiInit（建窗口）
  → ImGuiNewFrame → ImGuiRender（渲染一帧）
  → ImGuiDestroy（收尾）
  → PostInspireQuestion 投出 UiLoopSelf2
  → 同上跑一帧 → 再投回 UiLoopSelf
  → 循环持续
```

**这就是「向内核递交图形界面启动任务，由自举构建逐步展开完成运行」的验证原型。**

### 剩余工作（按依赖顺序）

1. **退出条件**：当前链数量无限增长（r9 已 6 条）。需要帧计数上限或
   `ImGuiIsValid` 失效检测（窗口关闭）来停止投递。
2. **页面树脚本化**：帧方案里插入页面构建节点（标题/控件/布局），
   取代 C++ 的 `BuildPage`（~4000 行）。这是工作量最大的一步。
3. **QaGui 退化**：只保留任务递交 + 泵。
4. **双端验证 + 打包**。

---

## 十三、链无限增长的根因与退出条件（2026-11-19 定案）

### 先答用户的问题：不是引擎 bug，是我的脚本无条件抛链

```lan
BootstrapPostInspireQuestion       ← 图2 普通节点，每帧无条件执行
( Engine NextKeyS ) LsRepost TraUntractable
```

`grep -cE "If|Bool|Continue" UiLoopSelf.lan` = **0**，没有任何门控。
每帧构建必然抛一次下一帧 → 无限增长。

### 关键机制发现：`BootstrapPostInspireQuestion` 有同键去重

源码 `SolutionBootstrap.cpp:6215`：

```
// 同 MapInformation 的挂起节点去重：扫 Pending 链，已有同键节点则直接
// 返回其地址——防止多轮重复 post 导致同键解法并发部署互踩共享工作槽。
// Optional Domain[2]=UInt!=0: skip the same-key dedupe（调试用）
```

**我的双键乒乓（A↔B）恰好绕过了它**——每帧的键都不同，去重永不命中。

### 实证对照

| 写法 | 链数变化 | 结论 |
|---|---|---|
| 双键乒乓 `UiLoopSelf ↔ UiLoopSelf2`（PostInspireQuestion） | r0=3 → r9=6，**持续增长** | 绕过同键去重 → 无限抛链 |
| 单键自投 `UiLoopOnce`（SelfKey=自己） | r0=2 → r2=3 → r9=**3 稳定** | 同键去重生效 → **有界** |

### 退出条件的正确做法（两条路）

1. **单键自投 + 同键去重**（最简单，已验证有界）
   `<Key> String <SelfName>`，靠引擎同键去重天然限流。
   缺点：并发度低，一帧一个实例。
2. **门控版**：需要「条件版 PostInspireQuestion」。
   现有 `BootstrapPostIf` 是**条件版但占位无前驱、会被 `[CATCH] skip`**
   （本轮实测 `UiLoopGate` → A done 但 B 永远 idle），**不能用于续链**。
   → 若要多帧并发 + 可退出，需要**新增原语**
   `BootstrapPostInspireQuestionIf`（Domain 加 Bool 门），属新功能。

### 建议

帧循环优先用**方案 1（单键自投 + 同键去重）**，已实证有界、无需改引擎。
真实交互场景每帧一个实例也够用（QaGui 原本就是单线程逐帧）。
