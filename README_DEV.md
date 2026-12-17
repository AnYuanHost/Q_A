# Q_A 开发者交接包（Source Kit）

本包是 Q_A（问答/演绎推理）平台的**源码与智能体开发资产**完整副本，用于把项目
交接给新的开发者。它**不包含**构建产物、回归日志和大体积历史归档——那些可以
从源码重新生成，留在包里只会造成"跑的是旧二进制"这类误判。

包内包含：

| 目录 | 内容 |
|---|---|
| `Q_A.sln` + 各 `*_Base/`、`Math/`、`Solution/` 等 | 全部 C++ 源码与 Visual Studio 工程（41 个 vcxproj） |
| `KRS/` | 知识库数据：`.lan`（问答流图）+ `.pi`（参数声明）+ `*.txt`（归档对象） |
| `前端网页/` | 前端与 Node 服务端源码（不含 `node_modules`、沙盒副本） |
| `tools/` | 运维/回归/诊断脚本（Python + PowerShell） |
| `Doc/`、`Txt/` | 设计文档、手册、各级文本数据 |
| `q_a_mcp/`、`MCP/` | MCP 服务端源码与配置 |
| `.devin/` | **智能体开发资产**：skills、MCP 配置、rules |
| `AGENTS.md` | 项目级智能体规约（合并规则、构建约定、踩坑清单） |

> 本包由 `git ls-files` 精确导出，即**版本控制追踪的完整集合**。

---

## 1. 环境准备

### 1.1 必需组件

| 组件 | 版本要求 | 说明 |
|---|---|---|
| Windows | 10 / 11 x64 | 内核与全部工具链只支持 Windows |
| Visual Studio | 2022 或 2026（v143/v18 工具集） | 需安装「使用 C++ 的桌面开发」 |
| MSBuild | 随 VS 安装 | 路径示例见下 |
| Python | 3.9+ | `tools/` 下的回归与运维脚本 |
| Node.js | 18+ | 仅前端需要 |

MSBuild 常见路径（推荐优先使用 **64 位 `amd64\MSBuild.exe`** 搭配 `/p:PreferredToolArchitecture=x64`，避免 LTCG 全程序优化链接阶段触发 32 位链接器 2GB 堆上限 `C1002 / LNK1158`）：

```
C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\amd64\MSBuild.exe
C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\amd64\MSBuild.exe
```

用 `where msbuild` 或 VS Installer 确认自己的实际路径，后文命令按需替换。

### 1.2 目录与命名约定（**必须严格遵守，否则编译失败**）

工程文件把包含路径**硬编码**成了 `..\..\Q_A`（共 56 处），另有 4 处写成
`D:../../Q_A`。这意味着：

> **仓库目录名必须叫 `Q_A`，并且放在两层父目录之下。**

推荐结构（与原作者机器一致）：

```
D:\AGI\Q_A\AI0001\Q_A\      <- 解压到这里
```

只要满足「目录名是 `Q_A` 且相对深度为两层」即可，盘符和上层目录名可以不同：

```
<任意盘>\<任意>\<任意>\Q_A\   ← 这样也行
```

**反例**（会报 `无法打开包括文件 E_S_M/h.cpp/E_S_M.h`）：

```
D:\work\Q_A\            ← 只有一层父目录
D:\work\Q_A_Source_Kit\ ← 目录名不是 Q_A
```

如果不想改目录结构，就得批量修改 32 个 `.vcxproj` 的
`AdditionalIncludeDirectories`，把 `..\..\Q_A` 换成实际的绝对路径。

### 1.3 运行时目录约定

内核程序的**工作目录**决定了它去哪里找知识库：

```
<仓库根>/
  x64/Release/          <- 内核 exe 放这里（运行时目录）
  KRS/                  <- 知识库根（相对 exe 是 ..\..\KRS\）
  KRS/Service_Exchange/ <- 客户端与内核的请求/响应交换目录
  前端网页/app/         <- 前端与 Node 服务端
```

内核用相对路径 `..\..\KRS\...` 定位知识库，因此 **exe 必须位于 `x64/Release/`**，
且 `KRS/` 必须在仓库根。移动目录结构会导致知识库加载失败。

---

## 2. 编译

### 2.1 全量构建

```
MSBuild Q_A.sln -p:Configuration=Release -p:Platform=x64 -m
```

`-m` 开启并行编译。首次构建通常需要数分钟。

### 2.2 单项目构建（日常迭代推荐）

编译前务必先执行 `stop-all.cmd` 释放运行中进程的文件锁与系统虚拟提交内存：

```powershell
stop-all.cmd
MSBuild Bootstrap_Base\Bootstrap_Base.vcxproj -p:Configuration=Release -p:Platform=x64 -p:PreferredToolArchitecture=x64 -m:1 -nr:false
MSBuild Service_Base\Service_Base.vcxproj     -p:Configuration=Release -p:Platform=x64 -p:PreferredToolArchitecture=x64 -m:1 -nr:false
```

这两个是最常改动的项目：

- `Bootstrap_Base` —— 自举/捕获/筛选/构建与 `SolutionReplace` 子图替换链路
- `Service_Base` —— 服务宿主、沙盒调试流水线（`sandbox.*`）、191 个插件 `Map` 同模块薄转发与 `*DebugSim` 模拟原语

### 2.3 把产物放进运行时目录（双配置同步铁律）

**工程默认输出到各自目录下的 `x64\<Config>\`，不是仓库根的 `x64\<Config>\`。**
且主宿主运行 `x64\Release\Service_Base.exe`，而 `CoreKRSBridgeKRSMaps` 符号桥接与打包脚本加载的插件 DLL 来自 **`x64\Debug\*.dll`**。因此改动公共静态库（如 `Math`、`Solution`、`Bootstrap_Lib`、`Fast_CMD`）或插件 DLL 后，需同步 `Release` 与 `Debug` 两套产物：

```powershell
Copy-Item Bootstrap_Base\x64\Release\Bootstrap_Base.exe x64\Release\ -Force
Copy-Item Service_Base\x64\Release\Service_Base.exe     x64\Release\ -Force
# 若修改了公共库或插件 DLL，同步重编 Debug|x64 并更新 x64\Debug\*.dll：
MSBuild Service_Base\Service_Base.vcxproj -p:Configuration=Debug -p:Platform=x64 -p:PreferredToolArchitecture=x64 -m:1 -nr:false
Copy-Item Service_Base\x64\Debug\Service_Base.dll       x64\Debug\   -Force
Copy-Item Workshop_Base\x64\Debug\Workshop_Base.dll     x64\Debug\   -Force
```

忘记这一步会导致"改了代码但行为没变"——非常常见的困惑来源。

### 2.4 链接失败排查

链接阶段报文件被占用，几乎总是因为内核还在运行：

```powershell
taskkill /F /IM Service_Base.exe
```

---

## 3. 运行

### 3.1 启动（唯一的正确入口是 `start-all`）

```powershell
start-all.cmd            # 清场 -> 起内核 -> 起 web -> verify-conn -> 开浏览器
start-all.cmd --no-browser
stop-all.cmd
```

**不要手搓 `Service_Base.exe --daemon` + `node server.js`。** `start-all.cmd` 是仓库里唯一支持的启动路径（源头是 `tools/launch/start-all.ps1`，打包时整目录复制为包内 `scripts/`）。它的硬性语义：

1. 先 `stop-all` 把 web 与内核**全部**杀掉，并**证明杀干净**（退出码 0=真的没了，1=还有存活并列出 pid/端口）；杀不干净就中止；
2. 起内核 → 起 web → **跑 `verify-conn`**；
3. `verify-conn` PASS 才开浏览器，FAIL 直接中止并给定位提示。

> `verify-conn` 是"连接成功"的唯一判据。**端口在听、进程活着都不算连接成功**，这也是"页面显示 OFFLINE"最常见的来源。

#### 手动启动（仅用于排障，不是日常路径）

```powershell
cd x64\Release
.\Service_Base.exe --daemon
```

- **不带参数**：自检后退出（用于冒烟验证）
- `--daemon`：进入服务模式，持续处理请求
- `--sandbox --daemon`：带沙盒调试模式的守护进程
- stderr 会被重定向到当前目录的 `daemon_err.log`

停止：

```powershell
taskkill /F /IM Service_Base.exe
```

### 3.2 发起请求

内核与客户端通过文件交换通信，不占用网络端口：

```powershell
python tools\svc.py service.ping '{}'
```

`svc.py` 会把请求写进 `KRS/Service_Exchange/requests/`，等内核把响应写进
`responses/` 再读回。可用 `SVC_EXCHANGE_DIR` 环境变量指向别的交换目录
（测试隔离时很有用）。

常用 op：

| op | 用途 |
|---|---|
| `service.ping` | 存活探测 |
| `kbase.list` / `kbase.objects` / `kbase.object` | 查看知识库与其对象 |
| `kbase.merge` / `kb.obj.adopt` / `kb.obj.resync` | 合并存储持久化 / 散落对象收编 / ISID 区间同步 |
| `inspect.snapshot` / `inspect.flow` / `inspect.machine` | 查看运行快照 / 问答流图 / 机件图状态 |
| `ws.sol.compile` / `ws.sol.archive` | 编译 `.lan`+`.pi` / 归档为 16 对象组并收编根对象入 `SubEES` |
| `ws.route.register` / `ws.route.list` | 注册或查询服务路由表 |
| `assist.kb.load` / `assist.kb.create` / `assist.kb.depend` | 装载 / 创建知识库 / 更新并持久化 `65558.txt` `KRIR` 依赖序 |
| `sandbox.inspire.start` | 启动沙盒启发调试循环（支持 `attach: 0` 按需路由极速重臂） |
| `sandbox.entry.list` / `sandbox.task.list` | 查询顶层启发任务入口字典与已装载任务清单 |
| `sandbox.task.register` / `sandbox.task.post` | 注册任务解法 / 按名绑参（`args`）+ 子图替换布桩（`stubs`）投递任务 |
| `sandbox.loadTask` / `sandbox.step` / `sandbox.exit` | 启发流水线单步装载（扁平返回 `qflow/vars/simTrace`）/ 步进一轮 / 退出清理 |
| `sandbox.dbg.case` | 八段式一体闭环断言（布防→替换布桩→登记→按名绑参→投递→泵进→输出槽与桩轨迹断言→收场） |
| `map.searcher.list` / `map.overview.get` / `map.overview.audit` | 实时枚举内核四大映射检索器在册映射 / 按映射名检索「映射—概述—手册」意向性三元组 / 全量 1018 映射概述与磁盘手册 100% 覆盖审计 |
| `solution.overview.list` / `solution.overview.get` / `solution.overview.audit` | 实时枚举全平台解决方案名录与四大注册字典通道 / 按方案名（大小写不敏感）检索「解决方案—方案概述—脚本与手册」三元组 / 全量 438 套解决方案概述与脚本手册 100% 覆盖审计 |

完整的 op 列表见 `Service_Base/h.cpp/ServiceDaemon.cpp` 里的 `Op == "..."` 分支。

### 3.3 前端

```
cd 前端网页\app
npm install
node server\server.js
```

前端会启动本地服务并调用内核。具体端口与启动方式见 `前端网页/app/README.md`。

---

## 4. 知识库是怎么组织的

理解这一层是新增知识库的前提。

### 4.1 知识库 = 目录

```
KRS/<知识库名>/
  3407912.txt        <- 归档对象（按 SuperIndex 编号命名）
  3407913.txt
  ...
```

知识库本身就是一个目录，目录里的 `*.txt` 是**归档对象**，文件名即该对象的
SuperIndex 编号。

### 4.2 方案 = `.lan` + `.pi`

知识库里保存"怎么做一件事"的单位叫**方案（Solution）**，由两个文件描述：

- `KRS/Data/KRS_Solution/<名字>.lan` —— **问答流图**：节点、依赖、状态
- `KRS/Data/KRS_Solution/<名字>.pi` —— **参数声明**：每个参数的类型与绑定方式

一个 `.lan` 由两段组成：

```
{ 前置问答流图 }   ← 什么时候可以做这件事（触发条件）
{ 后置问答流图 }   ← 具体怎么做（节点链）
```

`.pi` 每行声明一个参数：

```
名字 类型 绑定信息 数量 登录方式
```

其中「登录方式」是最容易踩坑的地方，见 4.4。

### 4.3 节点状态决定执行顺序

节点状态词的含义（写在 `.lan` 每个节点的末尾）：

| 状态 | 含义 |
|---|---|
| `Pending` | 挂起：前置图中的待解决问题声明，或后置图中抛出待捕获的启发性问题 |
| `Tractable` | 可执行：无前驱依赖的原语节点，本轮直接派单执行 |
| `TraUntractable` | 追踪型不可执行：有前驱依赖的原语节点，前驱全部完成后自动晋升为 `Tractable` |
| `Untractable` | 启发性占位不可执行：前驱完成后晋升为 `Pending\|Inspire`，由自举捕获-筛选-构建流水线匹配子方案（或调试库 `*_DbgReplace` 替换方案）经 `SolutionReplace` 完成子图替换 |

编写约定：直接调用 C++ 映射原语的后置节点首层用 `Tractable`、有前驱的后续层用 `TraUntractable`；需要拆分为子方案解决的启发性占位节点用 `Untractable`（签名与目标子方案图 1 严格同构）。

### 4.5 专属调试知识库（`<Domain>_Debug_KRS`）与依赖意向性对象（`ConnInfo`）

- **专属领域调试库体系**：平台除 `SandboxDebug_KRS`（`entry=66206`，段 `0x550000`，登记全部 13 个 `sandbox.*` op 与 8 阶段调试规约）外，为 16 个功能知识库家族配套了专属 `<Domain>_Debug_KRS`（`Calc_Debug_KRS` .. `Constant_Debug_KRS`，`entry=66207..66222`，段 `0x600000..0x6F0000`）。每个专属调试库同时依赖被测本体库与 `SandboxDebug_KRS`，提供领域确定性模拟原语 `*DebugSim` 与替换方案 `KRS/<Domain>_Debug_KRS/solutions/<Child>_DbgReplace.{lan,pi}`，在检验父方案拆分逻辑时通过原生 `SolutionReplace` 替换后置图中的 `Untractable` 子任务并记录 `simTrace`。
- **依赖关系意向性对象（`ConnInfo`）**：每个知识库维护一个 `ConnInfo`（`连接信息`）意向性对象，按实测跨库对象引用与方案脚本调用写入 `IntentionalDependencyType`（`66170`）、`ScriptLanguageDependencyType`（`66171`）布尔槽及 `66223` / `66224` 目标库计数槽，供前端知识库依赖图直接读取渲染。

### 4.6 知识库动态生命周期与扩展名录（18 静态种子 + `kb_catalog.json`）

- **内核种子解耦边界**：`KRS/KRS_Base/65558.txt` 仅保留 **18 个静态种子知识库**（10 个基础引擎/服务/筛选/范畴库 + `KBEntry`、`KBComm`、`KBSync`、`KBDepend`、`KBLoadFlow`、`KBUnloadFlow`、`KBVersion`、`KBPublish` 8 个生命周期核心库）；其余 **86+ 个业务与调试知识库**统一登记在 `KRS/Data/KB_Registry/kb_catalog.json` 中，启动期按 `autoMount && isLocalized` 在内存中挂载，运行期动态加载（`kb.lifecycle.load`）、安全/级联卸载（`kb.lifecycle.unload`）、单仓稀疏 Git / 服务器双源拉取（`kb.sync.pull`）、线性版本热更新（`kb.version.check`）与发布登记（`kb.publish.register`）均**零字节改动** `KRS_Base`。
- **新业务知识库发布准入**：新增非种子业务知识库无需改写 `65558.txt`——建库并合并出 `merged.txt`、补齐《意向性对象手册.md》/`CategoryInfo`/`ConnInfo` 后，调用 `kb.publish.register {"kbId":"<Dir>_KRS","semver":"1.0.0"}` 即可自动分配 `anchorUid`、计算确定性 `manifestSha256` 并写入 `kb_catalog.json`（打包脚本 `tools/package-service.ps1` 自动校验并将 `KRS/Data/KB_Registry` 打入分发包）。

### 4.7 映射概述知识库群（`MapOverview_KRS` + 30 个 `<Provider>_MapOverview_KRS`）

- **四级映射检索器全覆盖**：内核通过 `KRSPollingDrivenZero_MapSearcher`（零轮询内建）、`KRSPDZ_PMapSet`（引擎私有 `SvcPMapTable` / `SvcUmsFwdTable` / `BootstrapScriptPMapSet`）、`KRSPDZ_UMapSet`（12 个插件 DLL `UniversalMapSearcher`）与 `ESM_Lib_Manage`（内核静态库）解析映射。`Service_Base/h.cpp/MapOverview_Base.{h,cpp}` 提供实时自省与三元组查询原语（`MapSearcherEnum`、`MapOverviewQuery`、`MapOverviewSync`、`MapOverviewAudit`）。
- **「映射—概述—文档手册」意向性三元组**：`MapOverview_KRS`（`0x5F0000`）定义本体词汇与关系质性超索引，30 个 `<Provider>_MapOverview_KRS`（`0x800000..0x9D0000`）按供给知识库归口存储全部 **1,018** 套 `MapEntity ↔ MapOverviewEntity ↔ MapManualEntity` 意向性对象，供前端所有图样式问答流图点击节点或其右侧「概述」按钮直取「在哪些元素上做哪些任务」并内联展开阅读 `Doc/MD/` 手册。新增 C++ `Map` 后运行 `python -X utf8 tools/map_overview_tool.py build-all` 与 `python -X utf8 tools/map_overview_verify.py` 即可增量同步并审计 100% 覆盖率。

### 4.8 解决方案概述知识库（`SolutionOverview_KRS` + `SolutionOverview_Debug_KRS`）

- **全量解决方案与四注册通道自省**：`Service_Base/h.cpp/SolutionOverview_Base.{h,cpp}` 导出 `SolutionCatalogEnum`、`SolutionOverviewQuery`、`SolutionOverviewSync`、`SolutionOverviewAudit`，实时扫描 `KRS/Data/KRS_Solution/`、`cases/`、`examples/` 与 `KRS/*_KRS/solutions/`，区分 `Source`（源头生产）、`Replace`（子图替换）、`BranchFilter`（`0x28102` 多分支筛选）、`Poster`、`DbgReplace` 与 `Case` 角色及四大登记字典通道。
- **「解决方案—方案概述—脚本与手册」三元网络**：`SolutionOverview_KRS`（`0x7B0000`，`anchorUid=68132`）构建全部 **438** 套 `SolutionEntity ↔ SolutionOverviewEntity ↔ SolutionScriptManualEntity` 三元组（配套 `SolutionOverview_Debug_KRS` `0x7C0000` 负责沙盒父子拆分检验）。前端「全部解决方案 · 视图演示」各方案框右上角、框内流图节点及 `flow-draw.js` 全部流图节点右侧均绘制显式 **`[概述]`** 胶囊按钮，点击后按节点身份智能展示解决方案概述或映射概述，支持递归点击芯片联查原子映射/子方案及内联查看 `.lan`/`.pi`/手册。新增或修改解决方案后运行 `python -X utf8 tools/solution_overview_tool.py build-all` 与 `python -X utf8 tools/solution_overview_verify.py` 即可保持 100% 覆盖。

### 4.4 参数绑定：`Login` vs `Common`（高频错误）

- `Login`：参数值来自**语境项**（`{语境SI, 键名}` 的查表），读写共享数据用它
- `Common`：参数值是 `.pi` 里直接给出的**字面量**

**规则：跨方案共享同一个值槽时，写入方和读取方必须同为 `Login`。**

如果写入方 `Login`、读取方 `Common`，读取方会拿到原始结构字节而不是值，
表现为答案变成 `0x72xxxxxx` 这类"像文字"的奇怪数字。这个坑在项目里踩过多次，
本项目自带检查脚本：

```powershell
python tools\pi_si_type_audit.py
```

它扫描所有 `.pi`，报告同一个 SuperIndex 被声明为不同类型的情况。新增方案后
建议跑一次。

---

## 5. 新增一个知识库（完整流程）

下面以一个示例知识库 `Demo_KRS` 为例，走通"创建 → 写方案 → 归档 → 验证"。

### 步骤 1：创建知识库目录

```powershell
python tools\svc.py ws.kb.create '{"folder":"..\\..\\KRS\\Demo_KRS","name":"Demo_KRS"}'
python tools\svc.py kbase.list '{}'
```

`kbase.list` 应能看到 `Demo_KRS`。

### 步骤 2：选定 SuperIndex 段

每个知识库在统一的 SuperIndex 空间中占据一段编号（归档对象名就是编号）。
新建时选一段未被占用的区间，避免与已有库冲突。先看现有占用：

```powershell
python tools\svc.py kbase.dirs '{}'
```

选定后，知识库内所有新对象的编号都落在该段内。

### 步骤 3：写方案（`.lan` + `.pi`）

放到 `KRS/Data/KRS_Solution/` 下。**最可靠的写法是照抄一个结构相近的现有
方案改**——下面是项目里真实存在且已验证可用的 `CalcIntEmpty` 作为参考：

`CalcIntEmpty.lan`：

```
{
	CalcIntEmpty
	( OperandA OperandB )
	OperandResult
	Pending
}
{
	CalcPostKeyedTask
	( Engine ResultErrorKeyS )
	PostRE
	TraUntractable

	BootstrapSemRelease
	( Engine SemKCalcIntEmpty )
	SemRelCalcIntEmpty
	TraUntractable
}
```

`CalcIntEmpty.pi`：

```
EmptyElement EmptyElement Null Unlimited Common
Engine SuperIndex 2 Unlimited Common
OperandA String OperandA Unlimited Login
OperandB String OperandB Unlimited Login
OperandResult String OperandResult Unlimited Login
ResultErrorKeyS String CalcResultError Unlimited Common
PostRE String PostRE Unlimited Login
SemKCalcIntEmpty String CalcIntEmpty Unlimited Common
SemRelCalcIntEmpty String SemRelCalcIntEmpty Unlimited Login
```

要点：

- 第一段是**前置图**：`方案名 (参数列表) 输出名 入口状态`。节点在此段表示
  "什么时候这个方案可以被触发"
- 第二段是**后置图**：真正执行的节点链，每个节点形如
  `算子 (参数...) 输出名 状态`
- 前置/后置图里用到的名字都要在 `.pi` 里声明
- `Engine` 固定为 `SuperIndex 2` + `Common`
- 跨方案共享的值槽用 `Login`（读写双方必须一致）
- 只在本方案内当常量用的（如信号量键名）用 `Common`
- 方案末尾通常放一个 `BootstrapSemRelease` 释放任务键信号量，否则该键会
  一直处于"忙"状态，后续同类任务被跳过

### 步骤 4：编译方案

编译接受的是**脚本内容流**，不是文件路径，因此宿主侧要先读文件：

```powershell
python tools\svc.py ws.sol.compile '{"name":"DemoEcho","lan":"<.lan 内容>","pi":"<.pi 内容>"}'
```

`tools/` 下已有封装好的封装脚本可参考；失败时响应里会带编译错误位置。

### 步骤 5：归档进知识库

```powershell
python tools\svc.py ws.sol.archive '{"context":<ctx>,"name":"DemoEcho","lan":"...","pi":"...","kbFolder":"..\\..\\KRS\\Demo_KRS","kbOffset":<段基>}'
```

注意事项：

- `ArchiveSI`（根对象）与 `CursorSI`（数据对象起点）**不能同址**，否则根对象
  会覆盖前面的图数据，档案读不出来
- `kbOffset` 传段基（如 `0x2A0000`），函数内部自己加偏移槽
- 归档成功后 `KRS/Demo_KRS/` 下会出现新的 `*.txt`

验证归档是否可读回：

```powershell
python tools\svc.py ws.sol.list '{"context":<ctx>,"kbFolder":"..\\..\\KRS\\Demo_KRS","kbOffset":<段基>}'
```

### 步骤 6：注册任务键并端到端验证

```powershell
python tools\svc.py ws.route.register '{"op":"demo.echo","archiveSI":<si>,"flags":1}'
```

沙盒里跑一遍：

```powershell
python tools\svc.py sandbox.inspire.start '{}'
python tools\svc.py sandbox.task.register '{"name":"DemoEcho","stem":"DemoEcho"}'
python tools\svc.py sandbox.task.post '{"name":"DemoEcho","count":1}'
python tools\svc.py sandbox.step '{}'
```

`step` 返回 `vars/flow/qflow/allotted` 快照，可以据此确认节点是否按预期推进。

### 步骤 7：跑类型审计

```powershell
python tools\pi_si_type_audit.py
```

输出 `no Login/Common conflicts` 才算干净。

### 步骤 8：折叠单文件并发布到远端 GitHub 仓库与 Release（动态扩展库）

非静态种子的动态知识库遵循 `Doc/项目资料/知识库包与远端同步发布标准.md`（远端仓库：`https://github.com/AnYuanHost/Q_A_KRS`）：

1. 将散落 `<SI>.txt` 折叠进单文件 `merged.txt`，并补充 `kb_meta.json`、`_version.txt`、`意向性对象手册.md`、`ConnInfo` 与 `CategoryInfo`；
2. 通过问答流 `KBPublishRegisterKB(<KBId>, <Semver>)`（或服务操作 `kb.publish.register` / CLI `python -X utf8 tools\kb_github_publisher.py publish-one --kb <KBId>`）自动分配或递增锚点版本戳 `rev`，将源码树推送至 GitHub `main` 分支 `src/<KBId>/`（其中定义存储元素、集合、映射的 DLL C++ 源码直接存于 `src/<KBId>/h.cpp/` 由 Git 统一管理）并更新 `kb_catalog.remote.json`，同时为该知识库创建独立的最新版本 GitHub Release `kb-<KBId>-v<semver>-r<rev>` 上传 `<KBId>-v<semver>-r<rev>.krs.zip`（并自动淘汰该库旧版 Release）；
3. 运行 `python -X utf8 tools\kb_github_live_verify.py` 验证远端名单同步、三类知识库（`PureData` / `SolutionLib` / `PluginDll`）独立 Release 包拉取挂载、版本检测与在线热更新全链路；主仓库完整运行分发包可通过 `python -X utf8 tools\kb_github_publisher.py publish-service --zip dist\Q_A_Service_W*.zip` 发布至 `AnYuanHost/Q_A` Releases。

---

## 6. 调试手段

### 6.1 日志

| 文件 | 位置 | 内容 |
|---|---|---|
| `daemon_err.log` | 运行时目录 | 内核诊断输出（主要看这个） |
| `daemon_out.log` | 运行时目录 | 标准输出 |
| `svc_engine_crash.log` | 运行时目录 | 崩溃与捕获链指纹 |

**日志有进程句柄，复制前必须先停进程**，否则 Windows 会拒绝访问：

```powershell
taskkill /F /IM Service_Base.exe
```

### 6.2 诊断开关

内核内置分级诊断，默认全关。按需开启：

| 环境变量 | 作用 | 开销 |
|---|---|---|
| `QA_DIAG=1` | 主诊断（`[BK]/[SCOPE]/[POSTK]` 等） | 中 |
| `QA_DIAG_CHAIN=1` | 打印挂起链头尾与每个节点 | **高，仅排障时开** |
| `QA_DIAG_EES=1` | 语境读写 | 高 |
| `QA_DIAG_REL=1` | 签出/归还 | 很高 |

> 诊断本身会改变时序。**常开会把稳定的用例打成失败**，这是排查时最容易
> 自欺的地方——先用默认配置复现，再定点开诊断。

### 6.3 回归测试

```powershell
python tools\s4_regress_isolated.py      # 开发树
python tools\s4_regress_pkg.py           # 打包环境
```

用 `S4_CASES` 指定用例，`S4_STEPS` 指定步进上限（默认 420，慢机器建议 900）：

```powershell
$env:S4_CASES='7+2:9,8-3:5,6*4:24,8/2:4,8%3:2'
$env:S4_STEPS='900'
python tools\s4_regress_isolated.py
```

失败时脚本会把现场（日志 + 表单 + 回执）归档到 `logs/fail-<用例>/`。

#### 沙盒父子拆分回归与三方协议审计（改动内核 / 方案 / 调试前端必跑）

```powershell
# 1) 独立无头沙盒执行 16 个专属调试库的 61 条父子拆分与原语检验案例（不依赖 Web 服务）
python -X utf8 tools/dbg_case_run.py --case tools/dbg_cases.all.json --batch-size 8

# 2) 单例快捷验证（指定方案、按名绑参、子图替换桩与期望输出槽）
python -X utf8 tools/dbg_case_run.py --stem CalcIntAdd --arg OperandA=15 --arg OperandB=12 --expect OperandResult=27

# 3) 沙盒协议三方覆盖对账（内核在线时验证 C++ 实现 == SandboxDebug_KRS 声明 == 前端 main.js 调用，13 条精确相等）
python -X utf8 tools/sandbox_debug_audit.py

# 4) 知识库 ConnInfo 依赖对象一致性校验 + 前端生态 11 项全量自检
python -X utf8 tools/kb_depend_verify.py
node "前端网页/app/tools/check-all.js"
```

#### 知识库功能完备性闸门（发布前必跑）

```powershell
python -X utf8 tools/kb_selftest.py               # 跑全部三层
python -X utf8 tools/kb_selftest.py l1            # 只跑某项
python -X utf8 tools/kb_selftest.py --verbose     # 带进度/失败明细
```

三层，全部跑在真实内核上、只看返回值，不读日志：

| 层 | 判据 | 基线 |
|---|---|---|
| `l1` | 每个库 `kbase.list` 可枚举、`mounted=true`、`context≠0`、`kbase.objects` 非空 | 87 库 / 0 失败 |
| `l2` | 每个归档方案 `ws.sol.list` 的 `hasLan` 与 `hasPi` 都为真 | 全量归档方案 / 0 失败 |
| `l3` | 每个 `.lan` 都能过 `ws.sol.compile`（用有效宿主库，不写库） | 316 套源 / 0 失败 |

退出码：0 全通过、1 有失败、2 内核不可达（先 `start-all` 或起独占 `--daemon`）。

**两个已知的 `ws.sol.list` 缺陷（脚本内已规避，不是数据问题）**：

1. **累计调用会把内核推到不可应答**（约第 70 次之后 `ping` 恒 False）。不是某个库坏了——曾误判为 `ctx=69` / `ctx=71`，但两者单独连查都正常。脚本对策：每 20 次主动重启内核（`KB_SELFTEST_BATCH` 可调）。
2. **库规模超阈值时该 op 本身会卡死**（`objects=595` 3.5s 正常、`objects=848` 超时）。脚本对 `objects > 700` 的库跳过（`KB_SELFTEST_OBJ_LIMIT` 可调）并在报告里单列。

**判定口径：先重试，再报红。** 单次调用超时不等于失败——批量扫描会让内核偶发一次不应答（实测 `UiMinTest4.lan` 在整轮里报过"编译调用失败"，单独编译却是 `firstNodes=1/secondNodes=5` 完全正常）。脚本对每一次失败都会重试 2 次，仍失败才计入 FAIL；若期间内核已被打死则先重启再重试。

所以：**看到 `RESULT: FAIL` 的那一条是真缺陷**，不是抖动。

跑一轮约 6~8 分钟（含 3 次重启）。
**归档前先看步数是否跑满**——`no-result` 有两种原因：链路真的停了，或者
步进次数用完但链还没走完。

---

## 7. 智能体开发资产（`.devin/`）

本项目的开发过程大量依赖智能体协作，相关资产一并交接：

```
.devin/
  skills/                      ← 领域知识（"怎么在这个项目里做事"）
    kernel-runtime-logic/      ← 内核启动、EES、知识库对象存取、脚本编译加载
    kernel-service-protocol/   ← 服务交换协议、投递/捕获/构建链路、排障期号
    solution-script-writing/   ← .lan/.pi 写法、参数绑定、共享槽所有权
    plugin-development/        ← 插件映射转发、专属调试库、方案归属与 Web 控制台规范
    problem-solving/           ← 通用排障手法与根因案例库
  rules/
    alignment.md               ← 八类强制对齐验算标准（改槽位/坐标/赋值前必验）
    packaging.md               ← 版本打包规则（小版本 W<x.y> 与大版本归档）
  mcp_config.json              ← MCP 服务端配置（**需改成本机路径**）
  mcp_config.local.json        ← 本地覆盖
  config.local.json            ← 权限白名单
.agents/
  skills/qa-project-atlas/     ← 全仓资料全景与跨格式直读工具（scripts/qa_docs.py）
AGENTS.md                      ← 项目规约：构建约定、流图渲染口径、分支合并制度、历史踩坑清单
```

### 7.1 使用前必须改的路径

`.devin/` 下有两个 MCP 配置文件，都写的是**原作者机器的绝对路径**：

`.devin/mcp_config.json`（Release 版）：

```json
{
  "mcpServers": {
    "q_a": {
      "command": "D:\\AGI\\Q_A\\AI0001\\Q_A\\x64\\MCPRun\\Q_A_MCP.exe",
      "args": []
    }
  }
}
```

`.devin/mcp_config.local.json`（本地覆盖版，指向 Debug）：

```json
{
  "mcpServers": {
    "q_a": {
      "command": "D:\\AGI\\Q_A\\AI0001\\Q_A\\x64\\Debug\\Q_A_MCP.exe",
      "transport": "stdio"
    }
  }
}
```

**必须改成你自己的实际路径**。`Q_A_MCP.exe` 在上一步的 solution 构建里
已经生成到 `x64/Release/`，所以最简做法是把它复制到配置里写的目录，或者
直接改配置指向 `x64/Release/Q_A_MCP.exe`：

```powershell
Copy-Item x64\Release\Q_A_MCP.exe x64\MCPRun\ -Force   # 若沿用原配置路径
```

改完重启编辑器/智能体，MCP 方能生效。可以用 `service.ping` 之外的方式验证：
MCP 连不上时编辑器通常会明确报 "server failed to start"。

`.devin/config.local.json` 是命令执行权限白名单，里面同样是绝对路径。它
不影响编译，但会影响智能体能否直接执行命令；建议按自己的环境重写，或先
清空让它逐步询问。

### 7.2 skills 的价值

`skills/` 里记录的是**这个项目特有的因果链**，不是通用知识。例如：

- `kernel-service-protocol` 按"期号"记录了一个个已定位的缺陷：症状 → 定位
  手法 → 根因 → 修复 → 验证。遇到同类现象时先搜这里，通常能省掉大量重复
  排查。
- `solution-script-writing` 记录了 `.lan/.pi` 的已验证写法与陷阱。

**这些文档是随项目演进的**。解决新问题后应把结论追加到对应 skill（优先更新
既有条目而不是新增重复条目），按「症状 → 定位手法 → 根因 → 修复 → 验证」
组织。

### 7.3 AGENTS.md

`AGENTS.md` 是项目级规约，包含构建命令、验证强制项、以及一份很长的"踩过的
坑"清单。开新工作前建议通读，尤其是：

- 修改后必须在开发树与打包环境**两处**验证
- 任何改动不得破坏使用旧接口的业务
- 归档对象的编号规则与 SuperIndex 段冲突的规避

---

## 8. 版本打包（交付给别人用）

本项目自带打包脚本：

```powershell
powershell -ExecutionPolicy Bypass -File tools\package-service.ps1 -Ver W6.36
```

产物在 `dist/Q_A_Service_W6.36/` 与其 `.zip`。脚本会：

- 复制内核 `x64\Release\*.exe`、`x64\Debug\*.dll`、87 个 KRS 知识库（含 16 个 `*_Debug_KRS` 与 `SandboxDebug_KRS`）、前端（含 `dbg_cases.all.json` 与离线快照）、启动/停止脚本（逐文件 MD5 对账）
- 排除沙盒副本、`node_modules`、日志
- 自动只保留最新 3 个日常迭代版本

版本号规则见 `.devin/rules/packaging.md`（日常小版本 `W<x.y>`，大版本归档至 `dist/history/`）。

---

## 9. 上手检查清单

你按下面顺序做完，说明全栈环境是通的：

1. 确认目录名是 `Q_A` 且深度为两层（见 1.2）
2. `MSBuild Q_A.sln -p:Configuration=Release -p:Platform=x64 -m` 与 `Debug|x64` 构建成功，产物已在 `x64\Release\` 与 `x64\Debug\`（单项目构建需手工复制，见 2.3）
3. `python -X utf8 tools\dbg_case_run.py --case tools\dbg_cases.all.json --batch-size 8` 输出 `RESULT: PASS (61/61 用例通过)`
4. `node "前端网页\app\tools\check-all.js"` 输出 `11 PASS / 0 FAIL`
5. `start-all.cmd --no-browser` 与 `verify-conn.cmd` 输出 `PASS`（`mode=service`、`kernelAlive=True`、`ping=pong`）
6. （独占守护进程下）`python -X utf8 tools\sandbox_debug_audit.py` 输出 `RESULT: PASS 实现 == 声明 == 调用（13 条）`
7. （独占守护进程下）`python -X utf8 tools\kb_selftest.py` 输出 `RESULT: PASS`
8. 测试或收工后执行 `stop-all.cmd`（退出码 `0` 证明无残留内核或端口监听）

> 注：solution 级构建把 exe 直接输出到仓库根的 `x64\Release\`；单项目构建
> （`MSBuild Service_Base\Service_Base.vcxproj ...`）则输出到
> `Service_Base\x64\Release\`，需要手工复制。这是两种构建方式最容易混淆的差别。

---

## 10. 常见问题

**改了代码但行为没变**
产物没复制到 `x64\Release\`。见 2.3。

**链接失败，提示文件被占用**
内核还在跑。`taskkill /F /IM Service_Base.exe`。

**启动后知识库加载失败**
检查 exe 是否在 `x64\Release/`、`KRS/` 是否在仓库根。内核用相对路径找库。

**答案是一串奇怪的十进制数（如 `1919250511`）**
这是把结构字节当整数了。换成十六进制看：`1919250511` = `0x7265704F` = `"Oper"`，
通常是某个参数槽里还是「键名占位」而非真实值。检查：
- 读写方 `Login`/`Common` 是否一致（跑 `pi_si_type_audit.py`）
- 生产该值的方案是否真的执行到了写入节点

**`no-result`**
先看日志末尾 `[QN] step=N` 是否等于步进上限。跑满了说明是步数不够，不是缺陷；
没跑满说明链真的停了。

**诊断一开就不复现了**
诊断改变时序属于常态。用默认配置复现，再用最小开关定位。

---

## 11. 本包不含什么

有意排除（都能从源码重新生成）：

- `x64/`、`*/x64/` 等构建产物与中间文件
- `dist/` 历史打包
- `logs/` 回归现场
- `前端网页/app/data/sandbox/` 下的沙盒副本
- `node_modules/`、`.vs/`
- `_semtest*/`、`_krs_bak/`、`_sbx_*/` 等一次性实验与备份目录

如果你需要一份"开箱即跑"的运行时包（含已编译二进制），用第 8 节的
`package-service.ps1`，二者用途不同：**本包用于开发与继续建设，打包脚本
用于分发运行**。

### 11.1 一个 `.gitignore` 的坑（已在包内修正）

本包的清单不是简单地取 `git ls-files`。因为 `.gitignore` 用的是 Visual
Studio 的官方模板，它连带把项目**真正需要**的文件也忽略了，实测导致首次
构建失败：

```
DebugTool\h.cpp\Debug_BaseTool.h(2,9): error C1083:
  无法打开包括文件: "All_H.h"
```

`DebugTool/h.cpp/All_H.h` 存在于工作区，但被 `.gitignore` 吞掉了。同类情况
还包括 `.devin/config.local.json`、`.devin/mcp_config.local.json`。

所以本包采用了「追踪文件 + 忽略扫描 + 显式补充」三重清单，把这类文件救回来。
**你后续新增源文件时，注意确认它没有被 `.gitignore` 误伤**：

```powershell
git status --ignored --short | Select-String '\.(h|cpp|vcxproj)$'
```

如果新文件出现在 `!!` 开头的行里，说明它被忽略了但可能必需，需要
`git add -f` 或调整 `.gitignore`。