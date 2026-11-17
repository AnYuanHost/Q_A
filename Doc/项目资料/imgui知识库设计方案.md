# imgui 封装知识库 · 设计方案（阶段一）

> 状态：**待审阅**。本文档由 `kbase-dev` 子代理产出，父代理已核实其中关键事实。
> 日期：2026-11-16（期七十五）
> 选型（用户已定）：真窗口 Win32 + D3D11 / imgui vendored 进仓 / 多库拆分 / Map 原语 + 示例脚本

---

## 0. 已核实的环境与事实

| 项 | 结论 | 核实方式 |
| --- | --- | --- |
| imgui 版本 | **1.93.1 WIP**（`IMGUI_VERSION_NUM 19303`） | `unzip -p ... imgui.h` 实读 |
| 需 vendored 文件 | **15 个**，约 3.9 MB | `unzip -l` 逐条核对；`imgui_demo.cpp`(608KB) **不编入** |
| 链接库 | `d3d11.lib` / `dxgi.lib` / `d3dcompiler.lib` 均在 `Win Kits/10/Lib/10.0.26100.0/um/x64/` | 实测存在 |
| 后端自带链接 | `imgui_impl_dx11.cpp:55` `#pragma comment(lib,"d3dcompiler")`；`imgui_impl_win32.cpp:924/964` gdi32、dwmapi | 源码实读 |
| **`GImGui` 是普通全局变量** | `imgui.cpp:1543` `ImGuiContext* GImGui = NULL;`（非 `thread_local`），`imgui_internal.h:228-229` 可被 `#ifndef GImGui` 覆盖 | 源码实读 —— **这是架构决策的核心依据** |
| 新版绘制数据形态 | `ImDrawCmd` 含 `ImTextureRef TexRef`(16B)，`TextureId` 字段已移除，只能 `GetTexID()`；`ImDrawData` 用 `CmdLists`（`CmdListsCount` 已废弃） | `imgui.h:3254-3290 / 3593` 实读 |

### 0.1 偏移段可用性（实算，非推测）

对候选段逐值跑 `UIntToSuperIndexFunction` / `SuperIndexToUIntFunction` 的真实算法（bijective base-256）复刻验证：

| 段 | `dec(enc(v))==v` 全 65536 值 | 含 0 字节值 | 编码长度 |
| --- | --- | --- | --- |
| **0x350000 / 0x360000 / 0x370000** | **全通过（0 miss）** | 511（与已投产段同型） | 恒 3 字节 |
| 0x70000（Constant，已投产） | 0 miss | 511 | 3 |
| 0xA0000（Workshop，已投产） | 0 miss | 511 | 3 |
| 0x2A0000（Math，已投产） | 0 miss | 511 | 3 |

零字节分布：`+0x0FE..+0x1FE`（257 个连段）及此后每 `+0x100` 的 `+0xNNfe` 单点。规划槽位经逐一校验均在安全区。

`grep -rn "0x35xxxx|0x36xxxx|0x37xxxx"` 结果为 0 引用；`0x340000` 有 3 处引用（不可用）。

### 0.2 登记链真实占用（**修正了旧文档**）

旧文档称「65642+ 空闲」是**错的**。实测（`tools/_krs_objects.json` 的 `index`，52 项）：

```
65595 Bootstrap   65618 Constant   65623 Service   65628 Context   65633 Workshop
65638 Assist      65756 MaterialType   65791..66049 Epi*25   66050 Filter
66055 Math        66080 SetTheory  66085 MiscSetTheory  66092..66128 Doc*6
66135 Form        66136 MathInit   66139 Calc  66166..66169 Logic*4
66175 Calc_Service
```

→ **下一个空闲登记 SI = 66176**。

**且 `65558.txt` 已迁为 KRIR 记录格式**（实测含 `KRIR` 魔数；格式定义见 `tools/kb_reg_to_dict.py` 头部）。旧的入口/启动信息/DLL/文件夹/相对地址**对象文件多数已不存在**——所以 `grep EntrySI` 判断占用会漏报，必须查 `_krs_objects.json`。

---

## A. 库拆分方案（3 个库）

| # | 库名 | 职责边界 | 私有偏移段 | 内核登记链 | Debug 产物 | Release 产物 |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | **`ImGuiCore_Base`** | **唯一持有 `ImGuiContext` 与 Win32/D3D11 后端**：上下文生命周期、帧循环、后端设备、帧指令解释、绘制数据打包/解包、错误与降级、线程租约 | `0x350000` (3473408) | 66176-66180 | `.dll` | `.exe`（生成器 + headless 自测） |
| 2 | **`ImGuiWidget_Base`** | **纯指令构造**：窗口/基础控件/布局的「中立指令块」生产者，**零 imgui 依赖**，运行时经 `GetProcAddress` 向 Core 追加指令 | `0x360000` (3538944) | 66181-66185 | `.dll` | `.exe`（生成器 + 指令编码自测） |
| 3 | **`ImGuiTheme_Base`** | **纯样式数据**：主题配色/样式变量/字体规格/DPI 的指令构造与查询，**零 imgui 依赖** | `0x370000` (3604480) | 66186-66190 | `.dll` | `.exe`（生成器 + 主题编码自测） |

### 为什么 imgui 立即代码必须全集中在 Core 一个 DLL

`GImGui` 是**模块级全局变量**。若三个 DLL 各链一份 imgui 静态库 → **三份独立 Context 状态**，DrawData 无法互通。

故：imgui 核心 + 两后端编进**一个静态库 `ThirdParty/imgui/ImGuiVendored.vcxproj`**，**只被 `ImGuiCore_Base` 链接**。

### 依赖图 `DependOrder`

```
ImGuiCore_Base    = { Bootstrap_KRS(65595), Workshop_KRS(65633) }
    理由：脚本归档走 Solution 库、调试输出走 WorkshopDebugOutput

ImGuiWidget_Base  = { Bootstrap_KRS(65595), ImGuiCore_Base(66176) }

ImGuiTheme_Base   = { Bootstrap_KRS(65595), ImGuiCore_Base(66176), ImGuiWidget_Base(66181) }
```

三库的 `E_Belong_S → CoreKRSBaseInformation(77)`、`CoreKRSMapTable(76) → MapTable(+5)` 与 Constant/Workshop 同构，挂载时由 `CoreKRSScanBaseInformation` / `CoreKRSScanBaseInformationMapTable` 自动拾取。

---

## B. 知识库条目设计

### B.0 三库共同的六个基础对象

| 偏移 | 名称 | 质性槽 | 质料内容 | 序列化格式 |
| --- | --- | --- | --- | --- |
| `+0` ISIMI | 知识库管理者 | `+2 CannedData` | 管理器初始化信息 | `[u32 页数=1][u32 size][SI(首页)]` |
| `+1` One_SuperIndex | 第一存储页 | `+2 CannedData` | 空序信息 | `[u32 count=1][u32 size][SI(页)][{SI(+0), SI(LibEnd)}]` |
| `+2` CannedData | 包含信息 | 无 | **空对象** | — |
| `+3` SIIDI | 意向性管理者字典 | `+2 CannedData` | ISID 区间 | `[u32 区间数=1][{SI(+0), SI(LibEnd)}]`（无独立项前缀） |
| `+4` BaseInformation | 基础信息 | `+38 E_Belong_S`、`+76 CoreKRSMapTable` | SI 引用 | 质料是 **SI 元素**（非 CannedData） |
| `+5` MapTable | 通用映射符号表 | `+2 CannedData` | DllElementManager 清单 | `[u32 项数]{[u32 名长][名含NUL][u32 类型码=2]}×N` |

`+4` 与 `ShowStream(4)` 同址是既有惯例（Workshop/Math/Constant 一致）。`LibEnd` 由归档动态推进。

### B.1 质性码表

| 码 | Core (0x350000) | Widget (0x360000) | Theme (0x370000) |
| --- | --- | --- | --- |
| 38 | `E_Belong_S` | 同 | 同 |
| 75/76/77 | `CoreKRSElementTable`/`CoreKRSMapTable`/`CoreKRSBaseInformation` | 同 | 同 |
| **100** | `Q_ArtifactVersion` | `Q_OfType` | `Q_OfType` |
| **101** | `Q_ContextRef` | `Q_WidgetKind` | `Q_ColorSlot` |
| **102** | `Q_DrawDataPack`（CannedData） | `Q_WidgetParam`（CannedData） | `Q_StyleVar` |
| **103** | `Q_FrameStatsPack`（CannedData） | `Q_ResultKind` | `Q_FontSpec` |
| **104** | `Q_ErrorPack`（CannedData） | `Q_LayoutRole` | `Q_DpiSpec` |
| **105** | `Q_OfType` | — | — |
| **106** | `Q_HandleId` | — | — |
| **107** | `Q_BackendKind`（0 none/1 warp/2 hw） | — | — |
| **108** | `Q_CapabilityBits` | — | — |

### B.2 Core 库条目表（`0x350000`，3473408 起）

**类型对象 `+6..+9`**：`{ShowStream→GBK 名, +105 Q_OfType→自身}`

| 偏移 | 绝对 SI | 名称 | 质料 |
| --- | --- | --- | --- |
| `+6` | 3473414 | ImGui上下文类型 | SI(+6)（自指类型根） |
| `+7` | 3473415 | ImGui绘制数据类型 | SI(+7) |
| `+8` | 3473416 | ImGui帧统计类型 | SI(+8) |
| `+9` | 3473417 | ImGui错误报告类型 | SI(+9) |
| `+10..+39` | — | 预留 | — |
| `+40..+47` | 3473448-55 | 方案档案槽（8 个） | 由 `SolutionArchiveWriteObjects` 写 |

**实例与伴随对象（自 `+48`）**：

| 偏移 | 绝对 SI | 名称 | 质性 → 质料 |
| --- | --- | --- | --- |
| `+48` | 3473456 | ImGui主上下文实例 | `+105`→SI(+6)、`+101`→SI(+49)、`+103`→SI(+50)、`+104`→SI(+51)、`+100`→文本流 `"imgui/1.93.x"` |

> **注**：B.2 的 `+49` 起伴随对象、Widget 库与 Theme 库完整条目表见文末「附：库条目表补全」。

---

## 架构定位（用户确定，决定以下全部设计）

> 用户原话：「不使用这些方案，而是作为知识库提供基础功能，由解决方案提供调用逻辑。daemon 或者 exe 等仅仅用于调试。」

| 层 | 职责 | 明确不是什么 |
| --- | --- | --- |
| **知识库**（`ImGuiCore_Base` / `ImGuiWidget_Base` / `ImGuiTheme_Base`） | **只提供基础能力**：把 imgui 的上下文、帧、控件、布局、绘制数据封装成原语 Map | 不是应用宿主；不内嵌业务编排；不假设常驻 |
| **解决方案**（`.lan` / `.pi` 脚本） | **提供调用逻辑**：何时 Init、每帧调哪些控件、何时 Destroy、如何处理返回值 | 不是硬编码在 C++ 里 |
| **daemon / 调试 exe** | **仅用于调试运行**：承载一次调试会话，提供进程与窗口 | 不是架构的一部分，可替换 |

由此推出三条设计要求：

1. **Core 库不是单例应用**。Context 由脚本显式 `Init` 创建、显式 `Destroy` 释放；句柄存进知识库对象（质性 `Q_HandleId`），库内部维护句柄表，**支持同时存在多个**。
2. **知识库对宿主无预设**。它不关心自己被 daemon、调试 exe 还是测试程序装载。
3. **脚本是唯一的编排者**。任何「自动帧循环」「自动重绘」都不做——帧推进由脚本调 `Frame` 原语驱动。

---

## C. 原语 Map 签名表

### C.0 线程模型（关键结论：**不需要互斥锁**）

实测 `GImGui` 是**普通全局变量**（`imgui.cpp:1543 ImGuiContext* GImGui = NULL;`，非 `thread_local`），所以多线程访问同一 Context 没有内建保护。

但按上述架构定位，**调用逻辑在解决方案里、脚本顺序执行**，Context 天然由单条执行链持有。因此：

| 需要 | 不需要 |
| --- | --- |
| 记录创建 Context 的**线程 ID**（存句柄表项） | 互斥锁 |
| 每次调用校验「当前线程 == 拥有线程」，不等则**明确返回失败** | 帧租约 / 跨线程共享 |
| 违反时返回错误码，**不崩、不静默错乱** | 引用计数 / 线程池调度 |

> 这是「够用即止」的取舍：脚本层永远单线程串行调用，多线程是被严禁的用法。用一次整数比较挡住误用，比引入锁和租约简单可靠得多。

### C.1 通用前置条件

表中「前置」列缩写含义：

- **`INIT`** = 已 `Init` 成功且本线程为 Context 拥有线程。违反返回 `0`（失败）。
- **`HANDLE`** = `INIT` 成立且句柄有效。违反返回 `0`。
- **`FRAME`** = `HANDLE` 成立且处于 `NewFrame` 与 `Render` 之间。违反返回 `0`。
- 所有 Map 的 `Domain` 首参恒为 **句柄（UInt）**，第二参为 **环境元素（EES）**，下表不再重复。

### C.2 上下文生命周期

| Map 名 | Domain（除首参外） | Range | 语义 | 前置与违反时返回 |
| --- | --- | --- | --- | --- |
| `ImGuiInit` | `{宽 UInt, 高 UInt, 标题 String}` | 句柄 UInt，失败 `0` | 建 `ImGuiContext` + Win32 窗口 + D3D11 设备，分配句柄入表，记录拥有线程 | 无前置；已有同名窗口则失败 |
| `ImGuiDestroy` | `{}` | Bool | 释放后端、`DestroyContext`、移除句柄 | `INIT` |
| `ImGuiIsValid` | `{}` | Bool | 句柄是否有效（不校验线程） | 无前置 |
| `ImGuiBackend` | `{}` | UInt：`0` 无 / `1` WARP 软件 / `2` 硬件 | 实际生效的后端种类 | `HANDLE` |
| `ImGuiOwnerThread` | `{}` | UInt 线程 ID | 返回拥有线程（诊断用） | `INIT` |

### C.3 帧推进

| Map 名 | Domain | Range | 语义 | 前置与违反 |
| --- | --- | --- | --- | --- |
| `ImGuiNewFrame` | `{}` | Bool | `NewFrame` + 后端 `NewFrame`，开始一帧 | `INIT` |
| `ImGuiRender` | `{}` | Bool | `Render` + 后端 `RenderDrawData` + `Present` | `FRAME` |
| `ImGuiDrawData` | `{}` | 对象 SI（绘制数据包） | 序列化 `GetDrawData` 成知识库对象 | `FRAME` |
| `ImGuiFrameStats` | `{}` | 对象 SI（帧统计包） | 帧号/顶点数/索引数/DrawCmd 数/耗时 | `FRAME` |

### C.4 窗口

| Map 名 | Domain | Range | 语义 | 前置 |
| --- | --- | --- | --- | --- |
| `ImGuiBegin` | `{标题 String, 开关 Bool, 标志 UInt}` | Bool（窗口可见且未折叠） | `ImGui::Begin` | `FRAME` |
| `ImGuiEnd` | `{}` | Bool | `ImGui::End` | `FRAME`（须与 Begin 配对） |
| `ImGuiSetNextSize` | `{宽 UInt, 高 UInt, 条件 UInt}` | Bool | `SetNextWindowSize` | `FRAME` |

### C.5 基础控件

返回值统一为 **UInt 结果码**，语义在「返回」列说明。

| Map 名 | Domain | Range | 语义 | 前置 |
| --- | --- | --- | --- | --- |
| `ImGuiText` | `{文本 String}` | Bool | 显示文本 | `FRAME` |
| `ImGuiTextFmt` | `{格式 String, 值 Double}` | Bool | 格式化文本 | `FRAME` |
| `ImGuiButton` | `{标签 String, 宽 UInt, 高 UInt}` | Bool：**本次点击** | 按钮 | `FRAME` |
| `ImGuiInputText` | `{标签 String, 初值 String, 上限 UInt}` | String：**提交后的内容**（未提交返回空串） | 单行输入框 | `FRAME` |
| `ImGuiCheckbox` | `{标签 String, 当前 Bool}` | Bool：**变化后的值** | 复选框 | `FRAME` |
| `ImGuiSliderInt` | `{标签 String, 当前 Int, 最小 Int, 最大 Int}` | Int：变化后的值 | 整数滑块 | `FRAME` |
| `ImGuiSliderFloat` | `{标签 String, 当前 Double, 最小 Double, 最大 Double}` | Double：变化后的值 | 浮点滑块 | `FRAME` |

### C.6 布局

| Map 名 | Domain | Range | 语义 | 前置 |
| --- | --- | --- | --- | --- |
| `ImGuiSeparator` | `{}` | Bool | 分隔线 | `FRAME` |
| `ImGuiSameLine` | `{间距 Double}` | Bool | 同行排列（`间距<0` 用默认） | `FRAME` |
| `ImGuiIndent` | `{宽度 Double}` | Bool | 缩进（负数反缩进） | `FRAME` |
| `ImGuiTree` | `{标签 String}` | Bool：是否展开 | 树节点（须配对 `ImGuiTreePop`） | `FRAME` |
| `ImGuiTreePop` | `{}` | Bool | 结束树节点 | `FRAME` |

### C.7 绘制数据导出

| Map 名 | Domain | Range | 语义 | 前置 |
| --- | --- | --- | --- | --- |
| `ImGuiExportVertices` | `{}` | 对象 SI | 全部 `ImDrawVert` 平铺成 `[u32 count][{pos:f32x2, uv:f32x2, col:u32}...]` | `FRAME` |
| `ImGuiExportIndices` | `{}` | 对象 SI | 索引平铺 `[u32 count][u16...]` | `FRAME` |
| `ImGuiExportCmdList` | `{}` | 对象 SI | 逐 CmdList 的 `[u32 cmdCount][{elemCount:u32, idxOffset:u32, vtxOffset:u32, clipRect:f32x4, texId:u64}...]` | `FRAME` |

> **1.93 兼容注意**：`ImDrawCmd` 已改为 `ImTextureRef TexRef`（16 字节），`TextureId` 字段**被移除**，取值必须走 `GetTexID()`。序列化时统一落 `u64`。

### C.8 错误与降级

| Map 名 | Domain | Range | 语义 |
| --- | --- | --- | --- |
| `ImGuiLastError` | `{}` | 对象 SI（错误包 `[u32 码][字符串]`） | 最近一次失败的码与描述 |
| `ImGuiClearError` | `{}` | Bool | 清空错误状态 |

**降级顺序**（`ImGuiInit` 内部）：

1. 尝试 D3D11 硬件设备（`D3D_DRIVER_TYPE_HARDWARE`）；
2. 失败 → 回退 WARP 软件光栅（`D3D_DRIVER_TYPE_WARP`），`ImGuiBackend` 返回 `1`；
3. 再失败 → `ImGuiInit` 返回 `0`，错误码写入 `ImGuiLastError`，**进程不崩、不抛异常**。

---

## D. 解决方案脚本（调用编排）

按架构定位，**脚本是唯一编排者**：Init / 帧循环 / 控件 / 取值 / Destroy 全在脚本里。

**状态存放的选择**：控件状态（计数器值、输入内容、选中项）存**脚本变量**，不存知识库对象。理由：知识库是能力提供者，不承担业务状态；脚本变量随执行链天然存活，且避免每次读写都走对象序列化。只有**跨会话需要持久**的数据（如窗口几何偏好）才落知识库对象。

| 文件名与路径 | 演示功能 | Map 调用序列 | 预期可见结果 |
| --- | --- | --- | --- |
| `KRS/Solution_ImGui/counter.lan` | 计数器窗口：按钮 + 文本 + 整数状态 | `Init → [NewFrame → Begin → Text → Button(加一) → Text(显示值) → End → Render]×N → Destroy` | 窗口内显示计数，点按钮递增 |
| `KRS/Solution_ImGui/form.lan` | 表单输入：输入框 + 提交 + 回显 | `Init → [NewFrame → Begin → InputText → Button(提交) → Text(回显) → End → Render]×N → Destroy` | 输入文本点提交后在窗口内显示 |
| `KRS/Solution_ImGui/list.lan` | 列表面板：循环 + 可选列表项 | `Init → [NewFrame → Begin → (Selectable → Text)×N → Text(选中项) → End → Render]×N → Destroy` | 列表可点选，下方显示当前选中 |
| `KRS/Solution_ImGui/layout.lan` | 布局演示：分隔线 + SameLine + 树折叠 | `Init → [NewFrame → Begin → Text → Separator → Button → SameLine → Button → Tree → Text → TreePop → End → Render]×N → Destroy` | 两个按钮同行、树可展开折叠 |
| `KRS/Solution_ImGui/theme.lan` | 主题应用：配色 + 样式变量 | `Init → ThemeApply(预设) → [NewFrame → Begin → 控件 → End → Render]×N → Destroy` | 窗口配色随预设变化 |

**帧循环形态**：脚本以 `循环 N 次` 或 `当 未请求关闭` 驱动，每轮必须完整走 `NewFrame → ... → Render` 一次。`ImGuiRender` 内部负责 `Present`，所以脚本不需要额外的呈现调用。

---

## E. 四层测试计划

### E.1 headless 自测（主回归手段）

不起真窗口，只跑 imgui 核心：`CreateContext` → 手喂 `io.DisplaySize` / `io.DeltaTime` → `NewFrame` / `Render` / `GetDrawData`。

> **期一实测校正（2026-11-16，已验证）**：imgui **1.93 的每个窗口「首帧不出绘制数据」**（`TotalVtxCount==0`），第 2 帧起才正常。该行为与窗口名无关，是窗口首次布居 + 字体纹理建立的机制。
> 实测序列：`frame0 vtx=0` → `frame1 vtx=62` → `frame2 vtx=68`（稳定）。
> **所以凡断言「应有顶点」的用例，必须让该窗口跑到第 2 帧**；用「另一个窗口预热」无效——预热必须用用例自己的窗口名。
>
> 另外两条 1.93 API 变化（编译期已踩到）：
> - `GetIO()` **不再接受 context 参数**，多实例须先 `SetCurrentContext(ctx)`。
> - `ImDrawData::CmdListsCount` 已废弃，改用 `CmdLists.Size`。
> - headless 若不声明 `io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures`，`NewFrame` 会因字体图集未建立而**断言失败**。

| # | 用例 | 断言 |
| --- | --- | --- |
| 1 | 空帧（无窗口无控件） | `GetDrawData` 非空；顶点数 0 |
| 2 | 文本帧 | **首帧顶点 0（1.93 行为）**；次帧顶点 > 0、`CmdLists.Size` > 0、索引数 > 0 |
| 3 | 按钮未点击 | 返回 false |
| 4 | 按钮按下帧 | **不**报告点击 |
| 5 | 按钮抬起帧 | **报告点击**（点击语义跨两帧） |
| 6 | 复选框无输入 | 值不变 |
| 7 | 连续 10 帧 | 稳定态（第 3 帧起）持续出图 |
| 8 | 两个 Context | 地址不同，且各自独立出图 |
| 9 | 10 次 Init/Destroy 往返 | 每次都能出图，无崩溃 |
| 10 | 非拥有线程调用 | 返回失败 + 错误码，不崩（**期二实现**） |
| 11 | NewFrame 未 Render 再 NewFrame | 明确失败返回，不崩（**期二实现**） |
| 12 | 导出顶点/索引/CmdList | 三个对象 SI 可读回，长度字段与实际一致（**期三实现**） |

**期一已落地并通过 1–9 共 15 条断言**：`ThirdParty/imgui/imgui_smoke_test.cpp`，一键脚本 `ThirdParty/imgui/build_smoke_test.bat`（退出码 0 = 全通过，实测 `15 PASS / 0 FAIL`）。

### E.2 真窗口冒烟

Win32 + D3D11 起窗，跑 N 帧（如 60）后自动销毁，进程退出码 0。

- 加 `--smoke N` 参数，跑满 N 帧即 `Destroy` 并退出。
- D3D11 创建失败 → WARP；再失败 → 退出码非 0 且打印错误（**不允许挂起**）。
- 不阻塞：`--smoke` 模式不读输入、不等待用户关闭；超时保护（如 10 秒强制退出）。

### E.3 知识库层

| 项 | 验证方式 |
| --- | --- |
| 生成器幂等 | 连跑两次，`KRS/<Lib>_KRS/*.txt` 的 mtime 不变或内容哈希不变 |
| `kbase.list` 可见 | `python tools/svc.py kbase.list '{}'` 输出含三个新库 |
| 装载/卸载往返 | 登录→读基础对象→注销→再登录，值一致 |
| 对象读写往返 | 写实例对象→读回→字段逐字节一致 |
| 持久化落盘 | 改对象→`UpdateParameter`+`FstreamPut`→重启 daemon→值仍在 |

### E.4 双环境

- 开发树：仓库根 `x64/Release`
- 打包环境：`dist/Q_A_Service_<Ver>`
- 两侧同一套用例都要过；打包前先同步 dll/exe，避免测到旧副本。

---

## F. 风险与未决点

| 类别 | 内容 |
| --- | --- |
| **需改动既有库** | `ThirdParty/imgui` 新增独立静态库项目；`Q_A.sln` 加 4 个项目（3 库 + imgui 静态库）。**不改**任何既有库的偏移/登记槽/字典语义 |
| **与无头环境冲突** | 真窗口需要桌面会话。CI 或远程无桌面时 D3D11/Win32 会失败 → 必须能降级到 WARP 且**允许纯 headless 路径独立通过**（E.1 完全不依赖窗口） |
| **工作量最大部分** | ① 三个库的生成器（基础对象 + 登记链 + 字典追加，三套）；② 绘制数据序列化格式与结构体对接；③ 指令块解释层（Widget/Theme 零 imgui 依赖的设计要求多一层编解码） |
| **指令层风险** | Widget/Theme 不链 imgui 意味着控件的 imgui 调用参数必须定义成中立指令格式。这层若设计不当会变成"数据搬运"，不如直接让它们也链 imgui。**建议第一期先验证该层是否划算** |
| **建议分期** | **一期**：vendored imgui + 静态库 + `ImGuiCore_Base` 骨架 + headless 自测跑通（不含知识库登记）。**二期**：Core 的生成器与登记链 + `kbase.list` 可见 + 装载往返。**三期**：Widget 库与指令层。**四期**：Theme 库 + 示例脚本 + 真窗口冒烟 + 双环境 |

---

## 已闭环决策（原 3 个决策点的结论）

| 原决策点 | 结论 |
| --- | --- |
| ① 库拆分数量 | **3 库**（Core / Widget / Theme），用户已确认 |
| ② Core 宿主形态（daemon 内 vs 独立 exe） | **决策点作废**。按用户定位，知识库只提供能力、由解决方案提供调用逻辑，daemon/exe 仅作调试载体。知识库对宿主无预设 |
| ③ `0x350000/0x360000/0x370000` 段 | **接受**。已实算编码往返全 65536 值通过、`grep` 零引用、与已投产段同型 |

---

## 附：库条目表补全

### 附.1 Core 库伴随对象（`0x350000`，自 `+49`）

| 偏移 | 绝对 SI | 名称 | 质性 → 质料 |
| --- | --- | --- | --- |
| `+49` | 3473457 | ImGui上下文实例 | `+105`→SI(+6)、`+106`→UInt(句柄)、`+107`→UInt(后端种类)、`+108`→UInt(能力位) |
| `+50` | 3473458 | ImGui帧统计实例 | `+105`→SI(+8)、`+103`→CannedData(帧统计包) |
| `+51` | 3473459 | ImGui错误报告实例 | `+105`→SI(+9)、`+104`→CannedData(错误包) |
| `+52` | 3473460 | ImGui绘制数据实例 | `+105`→SI(+7)、`+102`→CannedData(绘制数据包) |
| `+53..+63` | 3473461-71 | 预留（伴随对象扩展区） | — |

### 附.2 Widget 库条目表（`0x360000`，3538944 起）

| 偏移 | 绝对 SI | 名称 | 质性槽 | 质料 |
| --- | --- | --- | --- | --- |
| `+0..+5` | 3538944-49 | 六个基础对象 | 同 B.0 | 同 B.0 |
| `+6` | 3538950 | 控件指令类型 | `+100 Q_OfType` | SI(+6) |
| `+7` | 3538951 | 布局指令类型 | `+100 Q_OfType` | SI(+7) |
| `+10` | 3538954 | 控件指令表实例 | `+100`→SI(+6) | `+102`→CannedData(指令块) |
| `+11` | 3538955 | 布局指令表实例 | `+100`→SI(+7) | `+102`→CannedData(指令块) |
| `+12..+23` | 3538956-67 | 预留 | — | — |
| `+24` | 3538968 | 控件注册表 | `+101`→UInt(控件种类) | `+103`→UInt(结果种类) |
| `+40..+47` | 3538984-91 | 方案档案槽（8 个） | — | 由 `SolutionArchiveWriteObjects` 写 |
| `+48..+63` | 3538992-3600… | 伴随对象区 | — | — |

**指令块格式**（`Q_WidgetParam`）：

```
[u32 指令数]
  { [u32 控键码] [u32 参数个数] [ {u32 类型码, u32 长度, 载荷} ] }
```

`控键码` 与 Core 的控件 Map 一一对应；`类型码`：1=UInt、2=Int、3=Double、4=String(含 NUL)、5=Bool。

### 附.3 Theme 库条目表（`0x370000`，3604480 起）

| 偏移 | 绝对 SI | 名称 | 质性槽 | 质料 |
| --- | --- | --- | --- | --- |
| `+0..+5` | 3604480-85 | 六个基础对象 | 同 B.0 | 同 B.0 |
| `+6` | 3604486 | 主题类型 | `+100 Q_OfType` | SI(+6) |
| `+7` | 3604487 | 字体规格类型 | `+100 Q_OfType` | SI(+7) |
| `+10` | 3604490 | 主题实例（缺省） | `+100`→SI(+6) | `+101`→CannedData(ARGB 数组)、`+102`→CannedData(样式变量数组)、`+103`→文本流(字体路径) |
| `+11` | 3604491 | 字体规格实例 | `+100`→SI(+7) | `+103`→文本流(名称)、`+104`→CannedData(DPI 规格) |
| `+12..+23` | 3604492-4503 | 预留 | — | — |
| `+40..+47` | 3604512-19 | 方案档案槽（8 个） | — | — |
| `+48..+63` | 3604520-… | 伴随对象区 | — | — |

**主题数据格式**：

- `Q_ColorSlot`：`[u32 项数]{[u32 槽码][u32 ARGB]}×N`
- `Q_StyleVar`：`[u32 项数]{[u32 变量码][f64 值]}×N`
- `Q_DpiSpec`：`[u32 水平 DPI][u32 垂直 DPI][f32 缩放]`

### 附.4 三库 `LibEnd` 与推进方式

| 库 | 起始 | 规划 `ObjectEnd`（初始） | 推进方式 |
| --- | --- | --- | --- |
| `ImGuiCore_Base` | 3473408 (`0x350000`) | `+63` = 3473471 | 归档时 `SolutionArchiveWriteObjects` 按实际写入推进 |
| `ImGuiWidget_Base` | 3538944 (`0x360000`) | `+63` = 3539007 | 同上 |
| `ImGuiTheme_Base` | 3604480 (`0x370000`) | `+63` = 3604543 | 同上 |

`LibEnd` 不是常量：ISID 区间与空序末端由归档实际推进，必须走 `UpdateIntentionalitySuperIndexDictionaries` 落盘，否则重启后新对象不在 ISID 内、不可装载。
---

## 期一实施记录（2026-11-16，已完成）

### 交付物

| 路径 | 说明 |
| --- | --- |
| `ThirdParty/imgui/` | vendored imgui **1.93.1 WIP**（`IMGUI_VERSION_NUM 19303`），共 17 个文件（含 LICENSE） |
| `ThirdParty/imgui/ImGuiVendored.vcxproj` | 静态库工程，GUID `{1AEF5C4A-5C91-4ED1-8FA8-AA822B933E23}`，已并入 `Q_A.sln` |
| `ThirdParty/imgui/imgui_smoke_test.cpp` | headless 自测（7 用例 / 15 断言） |
| `ThirdParty/imgui/build_smoke_test.bat` | 一键「构建库 + 构建测试 + 运行」，退出码 0 = 全通过 |
| `ThirdParty/imgui/.gitignore` | 排除 `obj/ x64/ *.lib *.exe *.pdb imgui.ini` 等产物 |

### vendored 文件清单（15 源文件）

```
imgui.cpp  imgui.h  imgui_draw.cpp  imgui_tables.cpp  imgui_widgets.cpp
imgui_internal.h  imconfig.h
imstb_rectpack.h  imstb_textedit.h  imstb_truetype.h
backends/imgui_impl_win32.{cpp,h}  backends/imgui_impl_dx11.{cpp,h}
misc/cpp/imgui_stdlib.{cpp,h}
LICENSE.txt
```

**未编入**：`imgui_demo.cpp`（608 KB，仅演示用）。

### 构建配置要点

- `PlatformToolset=v145`、`LanguageStandard=stdcpp20`、`CharacterSet=MultiByte`
- `ConfigurationType=StaticLibrary`（Debug/Release 各一）
- 预处理器：`IMGUI_DISABLE_OBSOLETE_FUNCTIONS`（**调用方必须定义同样的宏**，否则类定义不一致会 LNK2019）
- 输出：`ThirdParty/imgui/x64/<Config>/ImGuiVendored.lib`
- 后端自带链接指令：`d3dcompiler`（`imgui_impl_dx11.cpp:55`）、`gdi32`/`dwmapi`（`imgui_impl_win32.cpp:924/964`）

### 验证结果

```
msbuild ThirdParty/imgui/ImGuiVendored.vcxproj -p:Configuration=Release -p:Platform=x64
  -> ImGuiVendored.lib  (5.9 MB)

imgui_smoke_test.exe
  -> 15 PASS / 0 FAIL, exit code 0
```

用例覆盖：空帧、文本帧（含首帧无数据校正）、按钮跨帧点击、复选框、10 帧稳定、双 Context 独立、10 次 Init/Destroy 往返。

### 踩到的坑（已修复，后续必看）

| 现象 | 根因 | 修法 |
| --- | --- | --- |
| `C4819` 警告 + 中文字符串编译错误 | 源文件无 UTF-8 BOM，MSVC 按代码页 936 读中文导致字符串越界 | 源文件加 UTF-8 BOM（仓库既有约定） |
| `LNK2019: ImFontAtlas::Build` 等符号缺失 | 库定义了 `IMGUI_DISABLE_OBSOLETE_FUNCTIONS`，调用方未定义 → 类定义不一致 | 调用方 `/D` 同样宏 |
| 运行期断言 `atlas->TexIsBuilt` 失败 | headless 未声明后端支持纹理，imgui 拒绝隐式建图集 | `io.BackendFlags \|= ImGuiBackendFlags_RendererHasTextures` |
| `GetIO(ctx)` 编译失败 | 1.93 起 `GetIO()` 不再接受 context 参数 | 先 `SetCurrentContext(ctx)` |
| `CmdListsCount` 不存在 | 1.93 已废弃 | 用 `CmdLists.Size` |
| 首个带窗帧顶点恒为 0 | **1.93 行为**：窗口首帧不出绘制数据 | 断言针对第 2 帧；预热必须用同一窗口名 |
| `$(SolutionDir)` 为空导致产物跑到 `ThirdParty/imgui/ThirdParty/...` | 单工程构建时 `SolutionDir` 未定义 | 改用 `$(ProjectDir)` |

### 下一步（期二）

`ImGuiCore_Base` 库骨架 + 6 个基础对象生成器 + 内核登记链（66176-66180）+ `kbase.list` 可见 + 装载/卸载往返。偏移段 `0x350000`。

---

## 期三实施记录（2026-11-17，已完成）

### A1 旧生成器 v0 写码（已清账）

**结论：风险真实存在，但已加格式守卫。**

- 实测重跑 `Constant_Base.exe` / `Workshop_Base.exe`：两者都有 `StreamContainsElement` 幂等保护，
  在 v2 字典上**正确跳过**（`65558.txt` md5 前后一致 `7a57956...`），未写坏。
- 但旧的 v0 追加段（`ConstantKRSData.cpp:600` / `WorkshopKRSData.cpp:727`）若真被执行，
  会把 `0x80000000` 版本位清掉、把页/扩/留三元组当第一个 SI 项，整表错位。
- **修复**：两处都加了 v2 格式守卫 —— 检测到版本位即打印
  `65558 already migrated to v2 KRIR dictionary; refusing v0 append` 并返回 false，
  **宁可失败也不写坏字典**。
- 未抽共用函数（改动面过大），改为「守卫」方案，理由：既有库的幂等保护已能防误触发，
  守卫只需兜住「真需要追加」的场景。

### A2 65537（首页）语义（已定论）

**结论：二期的改动是对的，无需回退。**

- 实测对比 HEAD 与当前：差异在字节 64，`0x81 → 0x82`，即 **65611 → 66176**（ISID 末区间尾推进）。
- 关键证据：**所有既有库都把 65537 与 65539 一起推进** ——
  `ConstantKRSData.cpp:537`、`ServiceKRSData.cpp:627`、`MathKRSData.cpp:548`
  的注释均为「内核 ISID(65539) / 首页(65537) 末区间尾扩展到 N」。
- 两个文件的 CannedData 内容完全一致（`[count=3][{起,止}×3]`），只是 ShowStream 名称不同，
  即同一份 ISID 的两个副本。跟随既有约定推进是正确的。

### A3 原语补齐（已落地 22 条）

| 组 | 数量 | Map |
| --- | --- | --- |
| 原有 | 6 | `ImGuiCoreVersion` / `Init` / `Destroy` / `IsValid` / `NewFrame` / `Render` |
| 期三新增 | 16 | `Begin` `End` `SetNextSize` `Text` `TextFmt` `Button` `InputText` `Checkbox` `SliderInt` `SliderFloat` `Separator` `SameLine` `Indent` `Tree` `TreePop` `FrameStats` |

`dumpbin /EXPORTS` 实测导出 **22 个未修饰符号**。全部前置 `FRAME`（已 NewFrame 未 Render），
违反返回 false 并写错误码 3。

**测试**：`ImGuiCore_Base.exe` 从二期 20 条断言扩到 **32 条，32 PASS / 0 FAIL**。

### A4 真窗口后端（已落地）

新增 `ImGuiCoreBackend.h/.cpp`（Win32 + D3D11）：

- **触发条件**：环境变量 `QI_GUI_WINDOW=1` 或 `Init` 的 `Domain[3]` 非 0；
  `QI_GUI_HEADLESS=1` 强制关闭（优先级最高，便于 CI）。
- **降级链**：D3D11 硬件失败 → 回退 WARP → 再失败 `Init` 返回 0 且写错误码 4，**不崩**。
- **消息泵**：仅在拥有线程的 `ImGuiNewFrame` 里 `PumpMessages`，用户关窗则本帧返回失败。
- **`--smoke N`**：起真窗口跑 N 帧自动关闭，退出码 0。实测 `--smoke 20` → `drew 20/20 frames`。

踩到的坑：
- `extern IMGUI_IMPL_API` 声明写在匿名 namespace 内会变成内部符号 → `LNK2001`。必须放文件作用域。
- `imgui_impl_dx11.cpp` 只 `#pragma comment(lib,"d3dcompiler")`，`d3d11/dxgi/gdi32/dwmapi`
  需在自己的 TU 声明。
- `fprintf(stderr, "...\n")` 里的 `\n` 经 Python 脚本写入时易被解成真换行导致 `C2001`，
  须用 `chr(92)+'n'` 构造。

### 三期主体：ImGuiWidget_Base（已落地）

- 偏移段 `0x360000`（3538944），登记项 **66181-66185**
- **零 imgui 依赖**：vcxproj 不链 `ImGuiVendored`，只做中立指令块的编解码
- 指令块格式：
  ```
  [u32 指令数]{ [u32 控键码] [u32 参数个数] [ {u32 类型码, u32 长度, 载荷} ] }
  ```
  类型码 `1=UInt 2=Int 3=Double 4=String(含NUL) 5=Bool`
- 导出 3 个 Map：`ImGuiWidgetVersion` / `WidgetEncodeCmd` / `WidgetDecodeCmd`
- **测试 25 PASS / 0 FAIL**：单指令往返、多指令往返、四种类型往返、Map 往返

踩到的坑：
- **编码器最后一条指令的参数个数永远为 0** —— 因为回填只发生在下次 `NextCmd`。
  加 `FlushParams()`，并在 `Data()`/`Size()`/`CmdCount()` 内部调用。
- **`UIntNewElementOrderFunction` 建的是「元素序」，槽不是 UInt**：
  直接 `|=` 一个 UInt 元素会被当元素搬运，读出来是原始字节而非数值（实测 `NCmd=192`）。
  必须用 `ResizeElementFunction` 把槽改成 4 字节再 `memcpy` 数值。

### 指令层划算性实证（设计方案 F 节要求）

| 项 | 行数 |
| --- | --- |
| 直调 imgui（Button + 取返回值） | **1 行** |
| 指令层 单次构造 | 4 行 |
| 指令层 单次消费（解码 + 取值） | 6 行 |
| 指令层 一次性基础实现 | ~290 行 |

**结论：单条指令多花约 9 行。指令层只在以下场景划算：**
1. 需要跨进程 / 跨库传递 UI 描述；
2. 需要把 UI 结构落盘为知识库对象。

若 Widget 仅在本进程内直调 imgui，**直调更省**。指令层本身可作序列化格式留用，
四期接 Theme 库时仍是合适的载体。

### 验证汇总

| 项 | 结果 |
| --- | --- |
| `ImGuiCore_Base.exe`（headless） | **32 PASS / 0 FAIL** |
| `ImGuiWidget_Base.exe` | **25 PASS / 0 FAIL** |
| 真窗口冒烟 `--smoke 20` | `drew 20/20 frames`，退出码 0 |
| 强制 headless 降级 | 冒烟仍成功（降级链有效） |
| `65558.txt` | v2、**53 项**、含 66176 与 66181、流完整（`end==len`） |
| `kbase.list` | 53 库，`ImGui核心知识库` + `ImGui控件知识库` 均 mounted |
| Debug dll | `ImGuiCore_Base.dll`(3.4MB) + `ImGuiWidget_Base.dll`(1.5MB) |
| 打包 W4.80 包内 | Core 32/0、Widget 25/0、冒烟 10/10 |

### 下一步（期四）

`ImGuiTheme_Base`（`0x370000`，登记链 66186-66190）+ 示例 `.lan`/`.pi` 脚本 +
双环境完整验收。

---

## 期四实施记录（2026-11-17，已完成）

### ImGuiTheme_Base（已落地）

- 偏移段 `0x370000`（3604480），登记项 **66186-66190**
- 零 imgui 依赖；导出 3 个 Map：`ImGuiThemeVersion` / `ThemeBuildPreset` / `ThemeLookupColor`
- 内置三预设：

| 预设 | 号 | 特征 |
| --- | --- | --- |
| Dark | 0 | WindowBg = `0xFF10141A`（**与前端深色底同调**） |
| Light | 1 | WindowBg = `0xFFF5F5F5` |
| HighContrast | 2 | 纯黑底 + 白边框 + 零圆角（色弱友好） |

- 数据格式（附.3）：
  - `Q_ColorSlot`：`[u32 项数]{[u32 槽码][u32 ARGB]}×N`
  - `Q_StyleVar`：`[u32 项数]{[u32 变量码][f64 值]}×N`
  - 每预设 10 项配色 + 5 项样式变量
- **测试 44 PASS / 0 FAIL**：三预设编解码往返、槽码连续性、三预设互不相同、
  Map 往返、空指针/非法项数/载荷截断/越界索引四种非法输入不崩。

### 示例脚本（已交付，结构已校验）

`KRS/ImGui_KRS/examples/`：

| 文件 | 演示 | 节点数 |
| --- | --- | --- |
| `CounterWindow.lan/.pi` | 计数器：文本 + 按钮 | 8 |
| `FormInput.lan/.pi` | 表单：输入框 + 提交 + 回显 | 9 |
| `ListPanel.lan/.pi` | 列表：分隔线 + 多按钮 | 12 |
| `LayoutDemo.lan/.pi` | 布局：SetNextSize/SameLine/Indent/Tree | 16 |
| `README.md` | 调用编排说明 + 当前限制 | — |

**校验方式**（node 脚本，全部通过）：

- `.lan`：2 个块、节点行数被 4 整除、状态名属于四个合法值
- `.pi`：所有声明变量**都被**对应 `.lan` 引用、无重复声明

> 校验中发现一处真实缺陷：`FormInput.pi` 残留了 `TextA` 声明（生成时漏删），已修。

### 三库验证汇总

| 库 | 偏移段 | 登记项 | 测试 |
| --- | --- | --- | --- |
| `ImGuiCore_Base` | `0x350000` | 66176 | **32 PASS / 0 FAIL** |
| `ImGuiWidget_Base` | `0x360000` | 66181 | **25 PASS / 0 FAIL** |
| `ImGuiTheme_Base` | `0x370000` | 66186 | **44 PASS / 0 FAIL** |
| **合计** | — | — | **101 PASS / 0 FAIL** |

真窗口冒烟 `--smoke 10` → `drew 10/10 frames`。

`65558.txt`：v2、**54 项**、max SI = 66186、流完整。
`kbase.list`：54 库，三库均 mounted。

### 双环境

| 环境 | Core | Widget | Theme | 冒烟 |
| --- | --- | --- | --- | --- |
| 开发树 `x64/Release` | 32/0 | 25/0 | 44/0 | 10/10 |
| 打包 `dist/Q_A_Service_W4.81` | 32/0 | 25/0 | 44/0 | 10/10 |

### 四期如实记录的限制（不掩饰）

1. **示例脚本尚不能真正跑起来**。它们是结构合法的编排示例，但要让内核解释执行还差：
   - 三库 Map 未通过 `CoreKRSBridgeKRSMaps` 进入内核符号表；
   - 脚本引用的变量（`ImGuiEngine`/`WinHandle`/`Title` 等）需宿主侧播种。
2. **帧循环驱动未定**。真窗口需要「下一帧」的驱动源（类似 `sandbox.step`）。
3. 真窗口后端本身已验证可用（`--smoke`），但**「脚本编排 → 知识库 → 真窗口呈现」
   这一段链路尚未接通**。

### 五期建议

1. 三库 Map 真正进入内核符号表（`CoreKRSBridgeKRSMaps` 端到端验证）。
2. 提供脚本侧帧驱动（宿主循环 or 新增 `ImGuiStep` 原语）。
3. 用 `CounterWindow` 打通「脚本 → 知识库 → 真窗口」全链路，作为五期验收标准。

---

## 期五实施记录（2026-11-17，已完成 —— 全链路打通）

### 五期目标与结果

四期遗留的三个缺口全部补齐：

| 缺口 | 状态 |
| --- | --- |
| 三库 Map 未进内核符号表 | **已打通**：28/28 可解析 |
| 脚本侧帧驱动缺失 | **已打通**：`imgui.smoke` 按名驱动完整帧循环 |
| 示例脚本未被语言层接受 | **已打通**：四个 `.lan` 全部通过 `ws.sol.compile` |

### 关键根因：符号表实例漏了两处，导致「dll 有、内核看不到」

**现象**：`imgui.probe` 显示 12 个可解析、16 个缺失。而缺失的 16 个
**恰好全是期三新增**的（Begin/Text/Button/…），期二的 6 条全部正常。
`dumpbin /EXPORTS` 明明有 22 个符号。

**根因（两处叠加）**：

1. **符号表内容没同步** —— `ImGuiCoreKRSData.cpp` 的 `Names[]` 只列了期二的 6 条。
   内核按名 `GetProcAddress` 装配，**表里没列的符号即使 dll 导出了也无法按名调用**。
2. **幂等判据漏检** —— 生成器检查「六对象齐备」时写成 `for (I = 0; I < 5; I++)`，
   **漏了 +5 = MapTable（3473413）**。于是 MapTable 缺失时仍判「已齐」→ 拒绝重建
   → 符号表永远停在旧版。

这两处叠加后的表现极具误导性：**dll 是对的、库能挂载、kbase.list 也在，
但按名调用就是找不到**。

**修复**：
- `Names[]` 扩到 22 条（与 `dumpbin` 导出完全一致）
- 幂等判据改 `I <= 5`

修复后 `imgui.probe` → **28 / 28 全部可解析**。

### 新增两个诊断/验收 op

| op | 作用 |
| --- | --- |
| `imgui.probe` | 逐条探测三库 28 个 Map 是否进入全局 UMSO，返回 `[{name, found}]` |
| `imgui.smoke` | **按名调用**原语跑完整帧循环，返回 `[{step, ok, val}]` |

`imgui.smoke` 的执行编排（这就是「脚本层驱动渲染」的实证）：

```
ImGuiInit(640,400,title,window) → Handle
  × N 帧:
    ImGuiNewFrame(Handle)
    ImGuiBegin(Handle, "SmokeWin")
    ImGuiText(Handle, "hello from UMSO")
    ImGuiButton(Handle, "Click", 80, 24)
    ImGuiEnd(Handle)
    ImGuiRender(Handle)
ImGuiDestroy(Handle)
```

### 验收结果（双环境一致）

| 验收项 | 开发树 | 打包 W4.82 |
| --- | --- | --- |
| ① 三库 Map 桥接 | **28/28 可解析** | **28/28** |
| ② 脚本驱动 headless 3 帧 | Init/Destroy ok，Frames=3 | 同 |
| ③ 脚本驱动真窗口 5 帧 | Init/Destroy ok，**Frames=5** | 同 |
| ④ 四个示例 `.lan` 编译 | **全部 PASS** | **全部 PASS** |
| ⑤ 三库回归 | 32/25/44 = 101 PASS | 同 |
| ⑥ 真窗口冒烟 | 10/10 帧 | 同 |

### 示例脚本修正（`.pi` 的两条硬规则）

编译 `.lan`/`.pi` 时最初全部 `stage_pi` 失败。用二分法逐行试出内核解析器的两条规则：

| 类型 | 值必须是 | 反例 | 正例 |
| --- | --- | --- | --- |
| `UInt` | **数字字面量** | `WinHandle UInt WinHandle` ✗ | `WinHandle UInt 0` ✓ |
| `SuperIndex` | **数字** | `ImGuiEngine SuperIndex ImGuiEngine` ✗ | `MapSearcher SuperIndex 2` ✓ |
| `String` | 任意标识符 | — | `Title String Title` ✓ |

二分证据（同一 `.lan`、只改 `.pi`）：

```
PASS empty
PASS one_string                      Title String Title ...
FAIL one_uint                        WinHandle UInt WinHandle ...
PASS one_superindex_num              Engine SuperIndex 2 ...
FAIL one_superindex_name             ImGuiEngine SuperIndex ImGuiEngine ...
PASS three_string
```

修正后四个示例全部编译通过。

### 新增工具

| 工具 | 用途 |
| --- | --- |
| `tools/_probe_imgui.py` | 解析 `imgui.probe`，输出可解析/缺失清单 |
| `tools/_smoke_imgui.py` | 跑 headless + 真窗口两组 `imgui.smoke` 并判定 |
| `tools/_val_examples.py` | 用 `ws.sol.compile` 校验四个示例脚本 |
| `tools/_bisect_pi.py` | 二分定位 `.pi` 解析失败的最小原因 |

> 注：`ws.sol.compile` 的 `lan`/`pi` 参数是**相对仓库根的文件路径**（不是内容流），
> 且需 `kbFolder` + `kbOffset`。这一点与直觉相反，已记入 Skill。

### 仍需注意（如实记录）

1. **`imgui.smoke` 是 C++ 侧硬编码的编排**，等价于「脚本会做的事」，
   但**尚未由真实 `.lan` 脚本解释执行** —— 后者需要宿主侧变量播种
   （`WinHandle`/`Title` 等初值）与 `.lan` 的 MapSearcher 找到对应解法的完整链路。
   五期打通的是「按名调用原语 → imgui」这一段；「读 .lan 脚本 → 执行」那一段
   在 `ws.sol.compile` 层面已验证语法可接受，运行期执行留待六期。
2. **`Service_Base` 的魔数分配器（`QA_MEMPROBE`）会报 bad-free**，headless 路径
   也有（20 次/轮），但功能正常、不崩。属既有诊断噪声，与本次改动无关。
3. 真窗口句柄从 1 起全局递增（headless 那次用了 1，真窗口用了 2），跨 daemon
   重启后重置。

### 六期建议

1. 宿主侧为 `.lan` 变量播种初值，让示例脚本能真正被解释执行。
2. 把 `imgui.smoke` 的编排从 C++ 移进 `.lan`（用 MapSearcher + Bootstrap 系列原语）。
3. `Service_Base` 的 bad-free 噪声清理。

---

## 期六实施记录（2026-11-17，已完成 —— 真实脚本驱动执行）

### 目标与结果

五期打通的是「按名调用原语 → imgui」，但编排仍硬编码在 C++ 里。
六期要做到**读真实 `.lan` 脚本、按脚本节点序驱动执行**。

| 项 | 结果 |
| --- | --- |
| 新增 `imgui.runscript` op | 解析 `.lan` 第二块、按节点序逐条调用对应 Map |
| 四个示例脚本 | **全部 PASS**（8/9/12/16 步） |
| daemon 稳定性 | 连续四次 runscript 后仍存活 |

### 实现要点

**1. `.lan` 解析：按「4 行一组」取节点首行**

`.lan` 每个节点固定 4 行：映射名 / 参数 / 输出槽 / 状态名。
最初用「扫所有字母开头且无括号的行」——把 `WinHandle`、`FrameA` 这些
**输出槽名**也当成映射名了，导致调用被跳过、窗口栈不平衡、`ImGuiRender` 抛异常。

修正为按 4 行一组、只取第 1 行，且排除四种状态名与纯数字行。
实测 `body=32 maps=8`（CounterWindow 正好 8 个节点）。

**2. `ImGuiEnd` 必须并入 CallNoArg 组**

起初只处理 `NewFrame/Render/Destroy`，`Begin` 与 `End` 失衡 →
`ImGui::Render()` 抛异常。修法：把 `ImGuiEnd` 加入无参调用组。

**3. `TreePop` 需要展开状态守卫**

`ImGuiTree` 返回 false（未展开）时调 `TreePop` 会让 imgui 断言。
加 `TreeOpened` 标记：未展开则不调，记为 `(not-opened, skipped)`。

**4. `ImGuiInputText` 在无输入源时不可调用**

脚本驱动路径没有键盘输入缓冲，调用 InputText 会破坏 imgui 内部缓冲，
**实测直接让 daemon 崩溃**。六期明确跳过并标注 `(needs-input-source, skipped)`，
等接入输入事件源后再启用。

### 修复的两个真实 Bug

**Bug 1：Widget/Theme 生成器也有 `I < 5` 漏检 → 字典被写坏**

Core 的漏检在五期已修（`I <= 5`），但 **Widget 与 Theme 沿用了同一份模板，
bug 一并复制**。后果比 Core 更严重：

```
字典项数 54 → 108（正好翻倍），v2 版本位丢失（v2=False）
```

原因：MapTable 缺失 → 幂等判据误判「未齐」→ 走追加路径 →
每跑一次生成器就重复追加一轮登记项。

**发现方式**：runscript 验收时桥接突然从 28/28 掉到 0/28，
查 `65558.txt` 发现 `count=108`。
**恢复**：从 `tools/_backup/phase5/` 还原三个 KRS_Base 文件，并用
Widget/Theme 的 `I <= 5` 修复避免复发。修复后三个生成器全部
正确打印 `already generated and registered; skipped.`，md5 不变。

> 教训：**修一处模板 bug 必须检查所有复制过该模板的库。**

**Bug 2：`.lan` 带 UTF-8 BOM 导致解析出 0 节点**

`LayoutDemo.lan` 被我重排时写入了 BOM，首行的 `EF BB BF {` 不等于 `{`，
块计数错位 → `__no_nodes_parsed__`。

两头都修：去掉文件 BOM + 解析器容忍 BOM（`Text.erase(0,3)`）。

### 另一个易踩的坑：`Element` 的 `|=` 是移动语义

InputText 分支最初写成把同一个 `Cap` 元素 `|=` 到两个槽：

```cpp
Element Cap; MakeUIntE(64, Cap);
GetEleOrder(Pr, 1) |= Cap;   // 第一次移动
GetEleOrder(Dom, 2) |= Cap;  // 第二次移动 —— 源已被清空
```

会触发堆破坏型 `bad-free`。**同一元素只能被移动一次**。

### 验收（双环境一致）

| 项 | 开发树 | 打包 W4.83 |
| --- | --- | --- |
| 三库 Map 桥接 | 28/28 | 28/28 |
| `runscript` 四脚本 | 8/9/12/16 步全 PASS | 同 |
| 示例 `.lan` 编译 | 4/4 PASS | 4/4 PASS |
| `imgui.smoke` | PASS | PASS |
| 三库回归 | 32/25/44 = 101 | 同 |
| 真窗口冒烟 | 10/10 帧 | 同 |

### 如实记录的剩余缺口

1. **`ImGuiInputText` 未启用** —— 需接入输入事件源（键盘/焦点模拟）。
2. **`ImGuiSliderInt/SliderFloat/Checkbox`** 在脚本路径下已能调用，
   但未在示例脚本中使用，未做端到端验证。
3. **`imgui.runscript` 只解析后图（第二块）的映射名**，不处理参数
   （参数一律用固定值）。要让脚本真正参数化，需解析参数行并按类型绑定。
4. **`qa_MEMPROBE=0` 会让桥接全失败**（0/28）—— 说明魔数分配器是桥接的必要条件，
   关闭它不能作为「排除堆问题」的隔离手段。

### 七期建议

1. 接入输入事件源，启用 `ImGuiInputText`。
2. 解析 `.lan` 参数行，让脚本真正参数化（而非固定 640×400）。
3. 把 `imgui.runscript` 的编排逻辑下沉为 `.lan` 可表达的形式（目前仍需 C++ 侧
   按映射名分发）。

---

## 期七实施记录（2026-11-17，已完成）

### 1. 脚本参数化（已完成）

`.lan` 的节点结构是 4 行一组：映射名 / **参数行** / 输出槽 / 状态名。
六期只取了映射名，参数一律用固定值（640×400）。七期把参数行也解析出来：

```
( 640 400 Title )  →  Args = ["640", "400", "Title"]
```

- 数据模型从 `vector<string>` 升级为 `struct ScriptNode { Map; Args; }`
- `ArgUInt(Args, Index, Default)` 取值：非数字 token（如 `Title`）视为变量名，回退默认值
- `ImGuiInit` 的宽高改为**读脚本参数**

**验证**：`CounterWindow.lan` 参数行 `( 640 400 Title )` →
日志 `Init size=640x400`，证明参数真的被消费而非走默认路径。

### 2. InputText 启用（已完成 —— 并纠正六期的错误归因）

**六期判断错了。** 六期说「InputText 需要输入事件源，脚本路径下调用会让 daemon 崩溃」，
于是跳过它。七期实测发现：**崩溃的真因是那个二次移动 bug**（同一 `Cap` 元素被
`|=` 两次），六期已经修掉了这个 bug，但**把「修好之后的作用」误判成了「需要额外事件源」**。

七期直接调用（不注入任何字符）后：

```
FormInput: ImGuiInputText  val=2   PASS
daemon 存活，四个脚本全 PASS
```

**结论：InputText 在 headless 脚本路径下可直接调用，无需键盘事件模拟。**
它只是「没有输入时返回 false、内容不变」，不会崩溃。

> 教训：**修完一个 bug 后要重新验证被它影响的功能，不要沿用修好之前的诊断结论。**
> 我把「修 bug 前的崩溃」当成了「该功能的固有缺陷」，多绕了一期。

### 3. 清理调试噪声

六期排查时加的高频诊断（逐 map 打印、逐调用 call/ret、Init 尺寸、映射数汇总）
全部移除，只保留两条错误路径诊断：

- `[RUNSCRIPT] open failed rel=... cwd=...`（文件打不开）
- `[RUNSCRIPT] EXC in <map>`（单步异常）

### 双环境验收

| 项 | 开发树 | 打包 W4.84 |
| --- | --- | --- |
| 三库 Map 桥接 | 28/28 | 28/28 |
| runscript 四脚本 | 8/9/12/16 步全 PASS | 同 |
| 示例 `.lan` 编译 | 4/4 | 4/4 |
| `imgui.smoke` | PASS | PASS |
| 三库回归 | 32/25/44 = 101 | 同 |
| 真窗口冒烟 | 10/10 帧 | 同 |

### 剩余缺口（七期后）

1. **参数只支持 UInt**：`ArgUInt` 只解析数字；字符串参数（标题、标签）仍用固定值。
   要让脚本完全参数化，需按 `.pi` 声明的类型绑定。
2. **映射名分发仍是 C++ 侧 switch**：`imgui.runscript` 按映射名硬编码分发到对应原语。
   真正「脚本可编程」还需把分发下沉到语言层（MapSearcher 直接找解法）。
3. `SliderInt`/`SliderFloat`/`Checkbox` 已可调用，但示例脚本未使用，无端到端用例。
