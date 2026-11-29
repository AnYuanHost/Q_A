# 解决方案脚本语言手册

> 适用范围：Q_A 内核 `KRS/Data/KRS_Solution/` 下的解决方案脚本（`.lan` + `.pi`）。
> 本手册的每一条语法结论都来自**当前编译器实现**（`Solution/h.cpp/Solution_Language.cpp`）
> 并在真实内核实例上实测（`ws.sol.compile` / `ws.sol.archive`）。与旧版说明冲突之处，
> 以本手册 + 源码为准，差异见 [附录 D](#附录-d与旧版语法说明的差异)。

***

## 目录

1. [语言是什么](#1-语言是什么)
2. [基础语法](#2-基础语法)
   - 2.1 [文件形态与编码](#21-文件形态与编码)
   - 2.2 [图块](#22-图块)
   - 2.3 [节点](#23-节点)
   - 2.4 [参数树](#24-参数树)
   - 2.5 [串行与并行](#25-串行与并行)
   - 2.6 [状态词](#26-状态词)
   - 2.7 [参数表 `.pi`](#27-参数表-pi)
   - 2.8 [语法速查与常见报错](#28-语法速查与常见报错)
3. [基础应用](#3-基础应用)
   - 3.1 [最小可编译方案](#31-最小可编译方案)
   - 3.2 [叶子步骤：直接调用原语](#32-叶子步骤直接调用原语)
   - 3.3 [组合方案：把任务拆给子方案](#33-组合方案把任务拆给子方案)
   - 3.4 [循环与并行收尾](#34-循环与并行收尾)
   - 3.5 [接收方方案与源头方案](#35-接收方方案与源头方案)
   - 3.6 [编译、归档与验证](#36-编译归档与验证)
4. [设计理念](#4-设计理念)
   - 4.1 [一个方案 = 移除前置问题 + 增加后置问题](#41-一个方案--移除前置问题--增加后置问题)
   - 4.2 [语言不提供控制结构](#42-语言不提供控制结构)
   - 4.3 [启发性父问题：把决策也写成问题](#43-启发性父问题把决策也写成问题)
   - 4.4 [任务拆碎、分散实现](#44-任务拆碎分散实现)
   - 4.5 [最小完备的映射集](#45-最小完备的映射集)
   - 4.6 [三段式：捕获 → 筛选 → 构建](#46-三段式捕获--筛选--构建)
5. [拓展说明](#5-拓展说明)
   - 5.1 [语境与参数生命周期](#51-语境与参数生命周期)
   - 5.2 [共享槽所有权](#52-共享槽所有权)
   - 5.3 [多轮替换链](#53-多轮替换链)
   - 5.4 [写插件以扩展语言能力](#54-写插件以扩展语言能力)
   - 5.5 [可观测性与调试](#55-可观测性与调试)
   - 5.6 [性能与规模](#56-性能与规模)
   - 5.7 [硬限制速查](#57-硬限制速查)
6. [附录](#附录-a术语表)
   - [附录 A：术语表](#附录-a术语表)
   - [附录 B：原语速查](#附录-b原语速查)
   - [附录 C：编写核对清单](#附录-c编写核对清单)
   - [附录 D：与旧版语法说明的差异](#附录-d与旧版语法说明的差异)

***

## 1. 语言是什么

解决方案脚本是 Q_A 内核的**问答流图改写规则**。它不是通用编程语言：没有变量赋值、
没有 `if`、没有 `while`、没有函数调用。它只有一件事要做——

> 描述「一段问答流图节点是怎么被替换成另一段问答流图节点的」。

一个方案由两个文件组成：

| 文件 | 角色 | 一句话说明 |
| --- | --- | --- |
| `<名>.lan` | 主文件 | 前后两张节点图的**结构、映射、参数引用、状态** |
| `<名>.pi` | 参数表 | 节点里出现的每个参数名的**类型、初值、语境、登录态** |

内核把 `.lan` 编译成"解释管理器"（两张节点序图 + 参数字典 + 语境字典 + 登录/登出表），
再序列化进所属知识库（KRS）的意向性对象组。运行期由**轮询驱动引擎**（KRSPDZ）把后置图
实例化、拼进全局问答流图并逐节点执行。

理解这套语言，只需要抓住三个概念：

- **节点** = 一张映射表（"做什么"）加上它的输入/输出参数名（"对什么做"）。
- **状态词** = 节点在被拼进全局图之后，进入哪条待执行队列。
- **前置/后置图** = 替换前要摘掉的旧节点、替换后要装上的新节点。

其余全部是围绕这三点的约定、纪律和工程实践。

***

## 2. 基础语法

### 2.1 文件形态与编码

```
KRS/Data/KRS_Solution/
    <方案名>.lan
    <方案名>.pi
```

**`.lan` 的书写约定：**

- **UTF-8 编码、不带 BOM**。带 BOM 会让编译在 `stage_lan` 阶段失败
  （实测返回 `{'error':'stage_lan','firstNodes':0,'secondNodes':0}`，**没有任何行号提示**）。
- 换行 **LF**。实测 CRLF 能通过编译（词法层把 `\r` 视同空白），但仓库统一 LF，
  工具链（前端脚本编辑器、归档脚本）也按 LF 校验，混用会在 diff 里产生噪音。
- 缩进用 **Tab**。缩进只影响可读性，不影响语义；层级与 `{ } [ ]` 嵌套深度对应。

> **坑（已实测）**：文本工具写文件时极易引入 BOM。凡编译突然全部报 `stage_lan`
> 而 diff 看起来正常，先检查文件头三字节是否为 `EF BB BF`。

### 2.2 图块

`.lan` 由**恰好两个**花括号图块组成，依次是：

```text
{
    <前置图：要摘掉的旧节点>
}
{
    <后置图：要装上的新节点>
}
```

- **第一个 `{}` = 前置图（替换前）**。它描述父方案图 2 里那个"待消费的占位节点"的形状。
  前置图默认**只用来匹配/摘除**，其中的节点不会进入运行图。
- **第二个 `{}` = 后置图（替换后）**。只有它会被实例化进全局问答流图。

**图块的两条硬规则（实测）：**

1. **只认前两个图块，多余的静默丢弃。** 写第三个 `{}` 不会报错，
   但编译结果只统计前两块。实测：第一块空、第二块 3 节点、第三块 2 节点 →
   返回 `firstNodes=0, secondNodes=3`，第三块的内容完全消失。
2. **元素之间不要求分隔符。** 节点四行之间可以直接换行，也可以多空几行；
   词法层把空格、Tab、LF、CR 一律当空白跳过。

前置图为**空**（`{ }` 里什么都不写）表示"本方案不摘除任何东西"——这是**源头方案**的形态（见 §3.5）。

### 2.3 节点

一个节点是**四行**：

```text
Map名
( 定义域参数… )
出参名
状态词
```

逐行说明：

| 行 | 名称 | 含义 |
| --- | --- | --- |
| 1 | **Map 名** | 要执行的映射名。内核按"公共检索 → 私有检索 → 静态库检索"依次找它。 |
| 2 | **定义域（Domain）** | 输入参数树，见 §2.4。 |
| 3 | **值域（Range）** | 输出参数名。必须恰好一个名字（不写括号）。 |
| 4 | **状态词** | `Tractable` / `Pending` / `Untractable` / `TraUntractable` 四选一，见 §2.6。 |

**为什么第 3 行只有一个名字？** 因为 `.lan` 里只能表达"一个节点一个输出槽"。
需要多个结果时，输出一个**序**（把结果装进一个参数里），由下游节点用序操作原语取用。
这是"元素序"模型，而不是多返回值模型。

节点示例：

```text
	UIntAdd
	( OperandA OperandB )
	Sum
	Tractable
```

### 2.4 参数树

第二行的定义域是一个**嵌套参数树**，只有两种成分：

- **叶子**：一个名字（裸词）。例如 `OperandA`。
- **序组**：小括号包住一群子项，例如 `( P0 P1 )`。可以任意嵌套：`( A ( B C ) D )`。

叶子**可以只写一个名字，不带括号**——单个叶子与单元素序组在语义上等价。
实际脚本里两种写法都常见：`TwoIntAdd` 这类固定二元操作习惯写 `( OperandA OperandB )`，
而只有空参数时写 `EmptyElement`（`EmptyElement` 同时在 `.pi` 里登记为
`EmptyElement EmptyElement Null Unlimited Common`，即"这里放一个空元素"）。

**叶子名字的解析规则**：叶子名就是参数名，内核用它在**参数字典**里查条目
（拿到类型 / 初值 / 语境 / 登录态），再按名字在**语境**里取实际元素。所以
`.lan` 里出现的每个名字都必须在 `.pi` 里登记过；反之 `.pi` 里可以有 `.lan`
完全不用的名字（例如只用于注销的参数）。

### 2.5 串行与并行

**串行是默认行为**：块内的节点按书写顺序自动串成一条链——每个节点成为后续节点的前置，
前一个节点的输出序成为后一个节点的输入链。

**并行**用方括号表达：

```text
	[ 分支 A 的节点… ]
	[ 分支 B 的节点… ]
```

语义（与内核 `FstreamConstructSolutionParallelFunction` 一致）：

- 每个 `[ … ]` 是一个**分支**；分支内部按书写顺序串行。
- **分支之间由 `][` 串联**：上一个分支的**尾节点**是下一个分支首节点的前置。
- **整个并行构造的输入链**：第一个分支首节点共享它前面的输入链（若并行构造是块首项，
  则输入链为空 = 无前置）。所以并行构造不会"跳"出串行主线。
- **整个并行构造的输出链**：所有分支的**尾节点**合并（按分支序号）成为后继节点的前置。

也就是说：`[ A ][ B ] 之后 C` 表示 —— A、B 都要等前面的东西完成；C 要等 A 和 B 都完成；
A 与 B 之间没有顺序关系（可同时执行）。

**最典型的用法——循环方案里"抛出下一轮"与"本轮收尾"并行**：

```text
{
	UiLoopSelf
	( Engine )
	LoopSelfDone
	Pending
}
{
	ImGuiInit
	( LsW LsH LsTitle LsFlag )
	LsCtx
	Tractable

	ImGuiNewFrame
	( LsCtx )
	LsFrameOk
	TraUntractable

	ImGuiRender
	( LsCtx )
	LsRendered
	TraUntractable
	[
			UiLoopSelf2
			( Engine )
			LoopSelf2Done
			Untractable
	][
			ImGuiDestroy
			( LsCtx )
			LsDestroyed
			TraUntractable
		
			CopyElement
			DoneS
			LoopSelfDone
			TraUntractable
	]
}
```

这里的意图：渲染完成后，**一边**抛出下一轮的占位节点 `UiLoopSelf2`，
**另一边**（并行）销毁本轮的窗口。如果把占位节点排在收尾链**之后**，它就要等
`ImGuiDestroy` 完成才进入捕获队列，每轮都白白多等一段，循环会明显变慢甚至看起来"卡住"。
**规则：抛下一轮的占位节点，只等真正必须先完成的前置（通常就是渲染），收尾放到并行分支里。**

### 2.6 状态词

状态词决定节点被实例化后进入哪条**待执行队列**，一共有四个关键字：

| 状态词 | 进入的队列 | 完整语义 |
| --- | --- | --- |
| `Tractable` | 可执行链 | 满足前置即可分配执行 |
| `Pending` | 挂起链 | 前置已完成，但还需要等待（通常因为"这是要给别的方案消费的占位节点"） |
| `Untractable` | 不可执行链 | 有前置未完成；前置完成后**迁入 Pending 链** |
| `TraUntractable` | 不可执行链（特殊） | 有前置未完成；前置完成后**直接迁入可执行链**，不再等待 |

内部状态码（`FstreamConstructSolutionNodeState`）：`Tractable=2`、`Pending=3`、
`Untractable=4`、`TraUntractable=7`。另有一位正交标志 `QN_Inspire=0x100`，标记
"运行期投递生成的占位符"，见 §4.2。

**（1）无前置节点按角色二选一。** 块首节点（以及块首并行构造的每个分支首节点）没有前置，只能写：

- **普通工作节点 → `Tractable`**：立即可以干活。
- **占位/模板节点 → `Pending`**：它的存在意义就是"被别的方案匹配替换"。
  前置图里那个唯一的头节点、海报方案（`XxxPost`）的唯一节点，都属于这一类。

**（2）有前置节点只能写 `Untractable` 或 `TraUntractable`。** 写 `Tractable` 或
`Pending` **能通过编译**（实测），但语义错误：有前置却写 `Tractable` 会把整条链一次性
全部激活、无视顺序；有前置却写 `Pending` 会让它在原地挂起、永远等不到正确的迁移时机。

这是本语言**最隐蔽的陷阱**——编译不报错，跑起来才表现为"顺序错乱 / 永久卡住"。
所以状态词必须逐节点核验。

**（3）`TraUntractable` 与 `Untractable` 怎么选？**

- 选 `TraUntractable`：前置完成后**立刻**要干活的节点（绝大多数工作节点）。
- 选 `Untractable`：本节点在运行期**要变成一个"被抛出的占位任务"**，等别的方案来接。
  典型就是图 2 里写着"下一段方案名"的那个占位节点。

**（4）为什么后置图的首节点必须 `Tractable`？** 实例化时，父任务的占位节点已经被摘掉了，
后置图首节点是"没有前驱的起始子任务"。写 `TraUntractable` 会让它停在不执行链上等
一个永远不会到来的前置。

### 2.7 参数表 `.pi`

每一行五列，空格或 Tab 分隔：

```text
名字  类型  值  语境  登录态
```

| 列 | 含义 | 取值 |
| --- | --- | --- |
| 1 | **参数名** | 与 `.lan` 里的叶子名逐字一致。不能含空格。 |
| 2 | **类型** | `String` / `UInt` / `SuperIndex` / `Bool` / `EmptyElement` |
| 3 | **值** | 随类型而定（见下） |
| 4 | **语境** | `Unlimited`（参数名自身为键）或某个语境名（在语境表中可检索） |
| 5 | **登录态** | `Login` / `Logout` / `Common` / `LoginOut` |

**五列缺一不可。** 实测：只写三列（`OperandA UInt 3 Common`）会报
`stage_pi` 失败；只写两列同样失败；登录态拼错（如 `Foo`）也失败。

**类型与值的对应：**

| 类型 | 值列写法 | 说明 |
| --- | --- | --- |
| `String` | 任意裸词 | 建成字符串流。**值不能包含空格**。 |
| `UInt` | 十进制整数 | 建成无符号整数元素。 |
| `SuperIndex` | 十进制整数 | 建成**超索引元素**（`28 ff xx` 编码），指向既有的 KRS 对象/槽位，不是数值本身。 |
| `Bool` | `0` / `1` | 建成布尔元素。 |
| `EmptyElement` | 习惯写 `Null` | 建成空元素（占位）。 |

**登录态语义：**

| 登录态 | 含义 | 何时用 |
| --- | --- | --- |
| `Common` | 常量，不参与登录/登出调度 | 纯输入常量、语境预注册的键（`Engine`、`SvcDir`、三类型的 `One`/`Zero`/`Two`、各种 `Tag*` 等） |
| `Login` | 被映射**写入**的输出槽，部署时登录占位 | 任何作为节点出参被写的槽 |
| `Logout` | 部署瞬间注销语境项 | 确实只需要在装配期存在的项（少见；用错会导致运行期访问悬空） |
| `LoginOut` | 部署时先登录后注销 | 罕见 |

**两条最容易踩的纪律：**

1. **凡是"被写"的槽必须 `Login`。** 如果输出参数误标 `Common`，映射执行时
   写槽会命中一个未注册的键 → 取址失败 → 越界写 → **崩溃**（不是报错）。
2. **同一份 `.pi` 里多个 `Login` 输出槽不要给相同的初值字面量。** 登录按字面量值去重，
   两个 `UInt 0` 的槽会指向**同一块存储**，最后显示的都是同一个值。
   给互不相同的初值（`UInt 0` / `UInt 1` / `UInt 2`…）。

**关于第 3 列的槽号语义（实现细节，有坑）：** 对 `UInt` 行，第三列同时承担"UInt
字面量初值"的角色；编译器还会用它做语境槽分配——取值 **小于 256** 且未被占用时视为
**显式槽号**，否则按名字顺序分配。`Login`/`Logout` 行整体平移到 `0x1000`/`0x2000` 段，
`Common` 行从 0 起。

由此得出两条实践规则：

1. **脚本作者不需要关心槽号**：同名必同槽、异名必异槽，顺序分配即可。
2. **不要用 `UInt` 行表达 `0xFF00` 这类语境号常量**。它 ≥ 256，虽然不会被当成槽号，
   但会被当作该参数的 UInt 初值——与固定语境超索引撞值后，语境项会被覆盖
   （实证：`.pi` 里写 `CtxUInt UInt 65280` 撞上 `BootstrapInspireContext::ContextSI`）。
   要引用固定语境，应改用 `SuperIndex` 类型的语境项或 `Context*` 原语。

### 2.8 语法速查与常见报错

**速查表**

```text
{                    前置图开始
}                    前置图结束
{                    后置图开始
Map名                 (1) 映射名
( A ( B C ) D )       (2) 定义域参数树
出参名                (3) 值域名，单个
状态词                (4) Tractable|Pending|Untractable|TraUntractable
[ … ][ … ]          并行构造：分支内串行，分支之间自左向右串
}                    后置图结束
```

**报错对照（编译接口 `ws.sol.compile` 返回）**

| 返回 | 含义 | 排查 |
| --- | --- | --- |
| `ok=True, {firstNodes, secondNodes}` | 编译成功 | 两个数应与手数一致 |
| `err=compile_failed, error='stage_lan'` | `.lan` 解析失败 | ① 文件头 BOM；② 图块数不是 2；③ 某节点少行（参数或状态词缺失）；④ 状态词拼错 |
| `err=compile_failed, error='stage_pi'` | `.pi` 解析失败 | ① 列数不足 5；② 类型名不在五种之内；③ 登录态拼错；④ 参数名含空格 |
| `err=context_not_mounted` | 目标库未挂载 | 检查 `context`，或显式传 `kbFolder` + `kbOffset` |
| `err=bad_source` / `bad_name` | 源文件路径/方案名为空或不合法 | 检查参数 |
| `err=archive_si_unavailable` | 档案槽被占 | 先清槽（见 §5.6「归档」） |

**编译不会替你检查的三件事**（必须人工核验）：

1. 状态词与前置是否一致（§2.6 (2)）。
2. 映射名是否真的存在（不存在的映射名要到运行期才暴露）。
3. `.pi` 里的输出槽是否都声明为 `Login`（§2.7）。

***

## 3. 基础应用

### 3.1 最小可编译方案

`KRS/Data/KRS_Solution/ManualAddDemo.lan`

```text
{
	ManualAddDemo
	( OperandA OperandB )
	ManualSum
	Pending
}
{
	TwoIntAdd
	( OperandA OperandB )
	ManualSum
	Tractable
}
```

`KRS/Data/KRS_Solution/ManualAddDemo.pi`

```text
OperandA UInt 3 Unlimited Common
OperandB UInt 4 Unlimited Common
ManualSum UInt 0 Unlimited Login
```

读法：

- 这段方案要**摘掉**一个叫 `ManualAddDemo` 的占位节点（前置图，单节点、无前置、`Pending`）。
- 换上一条**后置链**：执行 `TwoIntAdd(OperandA, OperandB) → ManualSum`。
  `TwoIntAdd` 是后置图首节点，没有前驱，所以写 `Tractable`。
- 三个参数在 `.pi` 里登记；输入是常量（`Common`），输出槽要写（`Login`）。

实测编译结果：

```text
ws.sol.compile -> ok=True pay=[['firstNodes', 1], ['secondNodes', 1]]
```

### 3.2 叶子步骤：直接调用原语

"叶子步骤"是最终干活的方案——它的后置图直接写原语映射名。原语分两类：

- **元素操作**（`E_S_M`）：`CopyElement`、`NewOrderedPair`、`PutPairFirstElement`、
  `PutPairSecoundElement`、`ReleaseElement`、`ElementEqual`、`UIntAdd`、`UIntSub`…
- **库能力**（各插件导出）：`ServicePack`、`ServiceRespond`、
  `BootstrapPostInspireQuestion`、`ImGuiRender` 等。

例：一份"返回计算结果"的收尾解法（真实方案 `CalcIntAdd` 的节选）

```text
{
	CalcIntAdd
	( OperandA OperandB )
	OperandResult
	Pending
}
{
	TwoIntAdd
	( OperandA OperandB )
	OperandResult
	Tractable

	CalcResultForm
	( Engine )
	ResultDone
	Untractable
}
```

要点：第一节点 `Tractable` 直接计算；第二个节点有两个前置含义——既等前一个节点，
又在运行期"抛出"一个待处理的占位任务（`Untractable`）。

**原语写错了会怎样？** 编译不报错。运行期该节点会因为找不到映射而无法执行。
所以写叶子方案前，先确认映射名存在：查 `Doc/MD/Lib_Introduce/` 下对应库的文档
（每个映射一篇，含 `Map Xxx(&DomainSet, &RangeSet, Fn);` 签名），
或直接搜源码里的 `Map <名>(`。完整清单见 [附录 B](#附录-b原语速查)。

### 3.3 组合方案：把任务拆给子方案

组合方案的后置图**不写具体计算**，只写"接下来要做哪几件事"——每个"事"都是
一个以**子方案名**为映射名的占位节点。

```text
{
	CalculatorStart
	( Engine )
	CalcDone
	Pending
}
{
	...
	CalcIntInit
	( InitSource )
	InitResult
	Untractable

	CalcIntInitB
	( InitSource )
	InitResult
	Untractable

	CalcCompute
	( AInS BInS OpInS )
	ComputeDone
	Untractable

	CopyElement
	DoneS
	CalcDone
	TraUntractable
}
```

（真实方案 `CalculatorStart` 的后置图是长链，这里是尾部结构；完整内容见 `KRS/Data/KRS_Solution/CalculatorStart.lan`。）

这里 `CalcIntInit`、`CalcCompute` 既是**映射名**又是**方案名**：运行期内核在
私有检索集里找到"由某方案注册的同名映射"，于是这个节点被替换为该方案的执行链。

**参数怎么传给子方案？** 两种接法：

1. **共享槽（推荐）**：子方案 `.pi` 里把输入参数声明为 `SuperIndex <槽SI> Common`，
   父方案把结果**直接写进同一个 SI**。此时父方案占位节点里直接写该槽名，按槽键匹配，
   连 `CopyElement` 桥接节点都省掉。
2. **同名继承**：子方案的输入参数名与父方案占位节点的参数名一致，语境从父任务继承。

### 3.4 循环与并行收尾

循环 = 方案在自己的后置图里**再抛一次自己（或下一形态）的占位节点**。
见 §2.5 的 `UiLoopSelf` 例。三条要点：

1. 抛下一轮的占位节点写 `Untractable`（有前置，前置完成后变占位）。
2. 占位节点要与收尾步骤**并行**（`[ ][ ]`），只等真正必须先完成的前置。
3. 循环里更新的状态要写回**共享槽**（`Login` 槽 / `SuperIndex` 槽），下一轮才读得到。

### 3.5 接收方方案与源头方案

**接收方方案（poster / 海报方案）**：前置图为空，后置图只有一个节点，专门用来
"接住某个被抛出的问题键"：

`KRS/Data/KRS_Solution/BuildPost.lan`

```text
{
}
{
	BootstrapInspireTask
	EmptyElement
	EmptyElement
	Pending
}
```

（对应的 `BuildPost.pi` 全部参数都是空行/无需参数——它只用于注册一个可被按名解析的键。）

**源头方案**：负责抛出"最开始那个启发性问题"。形态为**前置图为空**，
后置图**单节点**，其签名逐字复制目标方案的图 1：

`KRS/Data/KRS_Solution/CalcComputeSource.lan`

```text
{
}
{
	CalcCompute
	( AInS BInS OpInS )
	ComputeDone
	Pending
}
```

源码里 `CalcComputeSource.pi` 把三个输入声明为 `SuperIndex 917520/917521/917522`
（共享槽），这样源头抛出的问题与 `CalcCompute` 的图 1 完全同构，能得到正确匹配。

**判据（生产-消费不变式）**：任何方案都是"消费图 1 + 生产图 2"，两头都要有归属。
如果一个方案没有前置可消费（图 1 为空），它就是**源头**，职责是抛问题；
如果它的图 1 非空却没有任何方案生产它，就是**断链**，必须补一份源头方案。

### 3.6 编译、归档与验证

**编译（只校验，不落库）**

```text
python tools/svc.py ws.sol.compile ^
  {"context":7,"lan":"../../KRS/Data/KRS_Solution/ManualAddDemo.lan","pi":"../../KRS/Data/KRS_Solution/ManualAddDemo.pi"}
```

路径相对**内核进程的工作目录**（`x64/Release`），所以是 `../../KRS/...`。
返回 `firstNodes`/`secondNodes` 应与手数一致。

**归档（写进知识库，运行时才能真正加载）**

```text
python tools/svc.py ws.sol.archive ^
  {"context":7,"lan":"...ManualAddDemo.lan","pi":"...ManualAddDemo.pi","name":"ManualAddDemo"}
```

实测成功返回：

```text
ok=True pay=[['archiveSI', 655424], ['cursorSI', 655425],
             ['endSI', 655439], ['firstNodes', 1], ['secondNodes', 1]]
```

参数补充：

| 参数 | 作用 |
| --- | --- |
| `context` | 目标库语境号（`ws.sol.list` 可查库列表） |
| `archiveSI` | 指定档案根槽（`offset+40..`）；不传则自动选第一个空槽 |
| `kbFolder` / `kbOffset` | 库未挂载或自动解析失败时显式指定目录与段偏移 |
| `entry` | 库登记项；不传时按目录名反查，再按 `context` 反查 |
| `isidExtend` | 是否扩展库区间末端（默认 1，**必须为 1**，否则重启后读不到） |
| `attachNow` | 是否同步挂接进自举构建字典（默认惰性，下次 `step` 时补挂） |

**归档后必须验证可达**：返回 `ok=True` 仍可能是"盘上有文件但本实例读不到"。
出现 `err=archive_unreachable` 时，在**当前实例内重新归档一次**即可（ISID 末端已扩）。
交付口径：`.lan/.pi` 源文件随包分发，由**每个目标实例各自归档一次**——
归档结果不跨实例、不跨重启。

**前端路径**：脚本库插件（`前端网页/app/plugins/script-library/`）提供
`list / compile / archive / source / save / pack` 六个命令，`save` 会强制写成
LF + 无 BOM，是写脚本时最省心的落盘方式。

***

## 4. 设计理念

### 4.1 一个方案 = 移除前置问题 + 增加后置问题

方案的**本质**只有一句话：

> 移除图 1 里那个"前置问答流图中的节点"（消费一个问题），
> 增加图 2 里那一片"后置问答流图中的节点"（提出新的问题/执行新的工作）。

由此推出三个工程结论：

1. **两头都必须有归属。** 不允许"只消费不生产"（那就是一个黑洞：问题消失了，没人继续），
   也不允许"凭空消费"（图 1 里的节点必须真的存在于某个上下文里）。
2. **顶层必须有生产者。** 画面上"没有任何关系指向它"的方案，就是源头，其图 1 必须为空。
   如果发现一个顶层方案的图 1 非空，说明有断链，应补源头方案。
3. **替换关系必须方向单调**。父在上、子在下——父方案生产、子方案消费。

**A 节点 / P 节点**：解法局部子图里，"前置为空"的节点（ANode）和"后置为空"的节点
（PNode）标记与全局图的**交界**。拼接时专门协调这两处边界连接。
它们与"待移除节点（RemoveNode）/ 新增节点（AddNode）"是两类完全不同的东西：
A/P 是**边界标记**，Remove/Add 是**全局图里被摘掉/装上的具体节点**。

### 4.2 语言不提供控制结构

问："怎么写 if / while？"

答：**不写。** 语言里没有语句级控制流。分支与循环一律表达为：

> 在需要分叉/循环的位置 **抛出一个空父任务占位节点**（只带映射名 + 参数树，不带可执行体），
> 让它进入挂起链；再由捕获-匹配-替换链把它换成对应的子任务链。

实现路径：

```text
抛出占位（BootstrapPostInspireQuestion / PostIf / 投递节点）
   → 占位符状态 QN_Pending | QN_Inspire(0x100) 进入挂起链
   → BootstrapCatchInspire 捕获（只查 0x100 占位符）
   → BSDM 字典 → BootstrapMatchInspire 匹配
   → BootstrapConstructSolution 装配子方案 → 拼进问答流图执行
   → 子图里可以再抛新的占位 → 递归
```

**关键区分：`0x100` 是捕获的唯一入口标志。** 它只由运行期的投递系（
`BootstrapPostInspireQuestion`、poster 方案实例化补丁、`sandbox.task.post`）产生。
`.lan` 静态写出的 `Pending` **拿不到 0x100**，所以不会被捕获——这正是
"静态 `.lan` 写不出 0x100"的含义，也是为什么"在后置图里写一个 `Pending` 占位"
不等于"抛出了任务"。

**副作用**：`Pending` 的双重语义必须分清——

| 形态 | 来源 | 会被捕获吗 |
| --- | --- | --- |
| `QN_Pending ∣ QN_Inspire` (0x100) | 运行期投递 | **会** |
| 普通 `QN_Pending` | 部署产物 / 前置完成后的迁移 | 不会 |

### 4.3 启发性父问题：把决策也写成问题

"用哪个方案模板？""参数该怎么二次加工？""走哪条分支？"——这些**元决策**也不写死在引擎里，
而是同样写成启发性父任务节点，交给已登记的解法来回答。

两种调控通道（按字典类型分）：

- **空父任务字典（BEPD）→ `AllowLoad` 调控**：每个候选条目有 `AllowLoad` 标志，
  匹配时只放行 `true` 的条目。分支控制解法先算出该选谁，再把选中的条目放开。
  **候选初始一律登记 `AllowLoad=false`**——这样即使分支节点在决策完成前被提前捕获，
  也是零命中等下一轮，天然时序安全。
- **单/复杂父任务字典（SMIMD）→ 参数绑定调控**：没有 `AllowLoad`，靠"抛出的占位节点带上
  计算所得的具体参数绑定"来约束匹配，不同绑定命中不同解法。

设计原则：**先计算、再调控**。分支挂起节点应放在控制子任务之后（由控制子图的尾部携带，
或由控制子任务显式投递）。

### 4.4 任务拆碎、分散实现

评估任何一个"语言该支持的能力"时，先问一句：

> 它能不能表达成「挂起节点 + 字典登记的解法 + 匹配替换」？

能，就**不要**做成语言级特性。粒度越细，可被匹配的接点越多：

1. 不要把多步决策硬编码进一个巨型子图——能独立成任务的步骤一律抛成占位节点。
2. 每个挂起节点都是一次向**全部**已登记字典的广播请求。本库暂时没有解法的步骤，
   照样先抛节点，后续接入的库可以补解法（**解法可后补，任务结构先行**）。
3. 可预期才可编排：子图里抛新父任务时，新父任务的键/参数绑定必须在子图 `.pi` 里可推导
   （靠继承或构造），否则匹配会漂移或零命中。

对照表（在做"C++ 已有功能要不要暴露成映射"的决定时用）：

| C++ 侧 | 脚本侧对应写法 |
| --- | --- |
| 函数调用序列 | 节点序 + 前置链（状态词表达依赖） |
| 参数 / 局部变量 | `.pi` 参数 + 登录态 + 语境 |
| `if` / `while` | 空父任务占位 + 字典匹配替换 + 循环再抛 |
| 数据结构读写 | 元素序操作映射 + 检索器读写原语 |
| 返回值 | 输出参数（`Login`）经写槽原语写回 |
| 函数指针 / 回调 | 方案模板 + 字典匹配分派 |

### 4.5 最小完备的映射集

每个知识库的 DLL 对外导出的映射集 = 该库的命令接口。设计目标是**完备即可、最小为准**：

- **该新增**：纯元素级原语——脚本确实够不到的（进程/线程/IO/检索器构造等）。
- **不该新增**："读几个元素 → 调已有映射 → 写回"的**编排组合**——这种写成脚本。
  新增一个映射的完整成本是：函数体 + 名序槽位（须保二分有序）+ 符号表 + 跨库符号化 +
  持久化 + 长期维护。
- **判别法**：如果新映射与已有映射只差"固定参数/固定流程"，它应该是**方案**，不是符号。

### 4.6 三段式：捕获 → 筛选 → 构建

需要抛出子任务时，**不允许直接把目标方案名写死在投递端**。必须走三段：

1. **多方案捕获**：把"这次要解决什么"写进候选字典，
   让**所有**匹配的候选一起被捕获（候选登录即 `AllowLoad=false` 休眠）。
2. **筛选**：由筛选服务按判据放行唯一方案。判据只写在这一段
   （`.pi` 声明 + 筛选规则），绝不写在投递端。
3. **构建**：只对筛选后仍 `AllowLoad=true` 的那一条执行构建/替换。

为什么：直连构建等于把"匹配结果"写死在投递方——谁抛出谁散落在各脚本里、无法审计，
等价候选之间没有比较，投递键写错/重复也没有关卡能拦。

**纪律**：投递端只提供**问题**（父任务签名 + 语境槽），不提供**答案**（目标方案名）；
筛选必须**可回放**（同一个父问题 + 同一批候选，放行结果必须一致）。

***

## 5. 拓展说明

### 5.1 语境与参数生命周期

参数部署时每个参数的语境指派只有两条来源：

1. **父任务继承**：父任务节点已被解释、参数绑定到具体语境项——子方案里同名参数沿匹配
   继承父语境，父子共享同一语境项。
2. **语境构造启发节点**：父任务里没出现的参数，由语境构造解法指派
   （`ContextInherit` 继承 → `ContextAssignUnset` 只填空缺 → 尾部投递续构建）。

`Context_Base` 提供的脚本可达原语：`ContextApply`（申请新语境）、`ContextEnsure`
（固定语境幂等确保）、`ContextLogout`、`ContextSelect`、`ContextAssign`、
`ContextAssignUnset`、`ContextInherit`、`ContextNew`。

**生命周期**：`.pi` 的 `Logout` 在**方案部署瞬间**执行，而不是方案结束时。
所以"运行期还需要读的项"绝对不能标 `Logout`（否则后续节点访问悬空）。
需要跨代存在的槽（第二、三代还要用）应标 `Common` 并保证引擎侧会重新播种。

**注销 ≠ 释放**：注销只是把参数从检索器里摘掉注册键，**不释放元素**。
先释放载荷、再走注销，否则元素成为检索器外的孤儿内存。

### 5.2 共享槽所有权

- **语境项存放独立缓冲**：`SuperIndex` 键项必须用深拷贝移交
  （共享静态/全局缓冲会被收尾的 `ReleaseElement` 二次释放）。
- **`PutPair*` 的 `&=` 是移动**：把值塞进序偶会**掏空源变量**。要先 `CopyElement` 再塞。
- **`ReleaseElement` 是"写空值回共享项"**：它把语境项的值槽清空。脚本**仍应保留
  释放收尾**（不释放才是泄漏），引擎侧已兜住"跨代读到空"的问题；调试视图里
  被释放槽显示为空是正常现象。
- **部分节点会变异输入槽**（游标语义）：例如 `ServiceOrderItem(序, 索引)` 会把索引参数
  推进，`sandbox.vars` 看到的是**运行后的活值**，不是 `.pi` 里声明的初值。

### 5.3 多轮替换链

复杂任务极少一次替换到位：挂起父任务经捕获 → 匹配 → 替换展开的子图**自身仍可携带
新的占位节点**，下一轮再捕获、再替换，如此递归，直到落到可执行子图。

"旧父任务不断抛出新父任务"是机制常态，不是异常。能走多深取决于**参与匹配的库数量
与各自字典的解法供给**——库越多、字典越全，能收敛的任务越复杂。

### 5.4 写插件以扩展语言能力

当某个能力确实是"脚本够不到的纯原语"时，按以下顺序接入（详见
`.devin/skills/plugin-development`）：

1. 在库的 C++ 里实现 `Map` 函数，域/值使用既有的集合类型。
2. 登记进 `ESM_Lib_NameOrder`（保持二分有序）与 DLL 符号表。
3. 确认它能被脚本的**私有检索集**解析（例如自举家族的
   `BootstrapScriptMapTable`：把"名字 → Map 指针"登记进去，
   脚本节点直接写该名字即可命中）。
4. 补文档：`Doc/MD/Lib_Introduce/<库>-Project/.../<映射名>.md`，格式为
   `Map 名(&DomainSet, &RangeSet, Fn);` + 语义 + 案例。

**验证方法**：编译一份只含该映射名的最小方案，`ws.sol.compile` 通过后，
再看运行期该节点是否 `done`。若节点 done 但函数没执行，说明映射名解析到了别处
（通常是名序表或私有检索集没登记）。

### 5.5 可观测性与调试

| 手段 | 用途 |
| --- | --- |
| `ws.sol.list {context}` | 看库里有哪些已归档方案，`hasLan/hasPi` 是否为 1 |
| `ws.sol.compile` | 纯语法/参数校验，最快定位 `stage_lan` / `stage_pi` |
| `sandbox.status` / `sandbox.vars` | 沙盒 daemon 状态、变量的**运行后活值** |
| `sandbox.inspire.start` | 启动启发式引擎（装配自举语境、引擎、字典） |
| `sandbox.task.post` | 投递任务键（会把该键登记进系统调试作用域） |
| `sandbox.step` | 泵一步并采集问答流图快照（单步约百毫秒级，是硬约束） |
| 前端「全部解决方案视图」 / 单方案流图 | 看替换关系、节点执行状态 |
| 日志探针 | 保留低频生命周期探针（`[WD]`/`[BK]`/`[DRN]`/`[SC]`/`[STL]`/`[PQ]`/`[DRIVE]`/`[SEM]`/`[ARGS]`/`[CANDREG]`），热路径探针用完即删 |

**读节点的两条通道**：前端 `inspect.flow` 优先读节点 `MapInformation` 槽作为 label，
所以**脚本里的映射名/键名就是前端看到的名字**——键常量应写成可读的服务名
（如 `"ServicePing"`），不要用数字。若前端显示 "SI 0"/"node #N"，说明该节点的
MapInformation 没写入（检查它是否由投递映射产生）。

**沙盒注意**：`--sandbox` daemon 与常规 daemon **共用同一个交换目录**，
必须先把常规 daemon 停掉，否则两者会互抢请求。

### 5.6 性能与规模

- **`.lan` 单文件**：实测 100 个节点仍可编译（旧版"32 节点上限"已不再成立，见附录 D）。
  但**可维护性**上建议单块 ≤ 32 节点：太长时前端流图难读、定位困难、归档对象也更大。
  超长时优先做**代数化简**，其次按"解码 / 判定 / 汇总"分段成多个方案用投递衔接。
- **归档耗时**：随库内已用槽数增长。`archiveSI` 槽位被占时报 `archive_si_unavailable`，
  需先清槽再归档。同组相邻的方案 root 必须**降序归档**，否则先写的解法数据会覆盖后一个。
- **单步耗时**：`sandbox.step` 单步是硬约束（百毫秒级），长链要按步数估算总耗时。

### 5.7 硬限制速查

| 限制 | 数值/行为 | 证据 |
| --- | --- | --- |
| 图块数 | **只认前 2 个**，多余的静默丢弃 | 三块实测 `secondNodes` 只算第二块 |
| 单块节点数 | 实测 100 可编译（旧 32 上限已不成立） | 31/32/33/40/64/100 全部 `ok=True` |
| 值域 | **恰好一个名字** | 解析器按三行固定次序读取 |
| `.pi` 列数 | **必须 5 列** | 3 列 / 2 列均 `stage_pi` |
| 类型关键字 | 仅 5 种 | `String/UInt/SuperIndex/Bool/EmptyElement` |
| 登录态关键字 | 仅 4 种 | `Login/Logout/Common/LoginOut` |
| 文件编码 | UTF-8，**不能有 BOM** | 带 BOM 报 `stage_lan` |
| 换行 | LF（CRLF 可编译，但仓库统一 LF） | 实测 CRLF `ok=True` |
| 状态词 | 4 个关键字，**大小写敏感** | 源码字面值比对 |

***

## 附录 A：术语表

| 术语 | 英文/代号 | 解释 |
| --- | --- | --- |
| 问答流图 | Question Flow Map (QFM) | 全局节点图，节点分四条链：可执行/挂起/不可执行/已处理 |
| 前置图 / 后置图 | First / Second Map | 方案的两个图块：替换前 / 替换后 |
| 占位节点 | Inspire Node | 只带映射名与参数树的空任务节点，等待被方案替换 |
| `0x100` 标志 | `QN_Inspire` | 与状态码正交的标志位，标记"运行期投递产生的占位符"，是捕获的唯一入口 |
| 捕获 | Catch (`BootstrapCatchInspire`) | 扫挂起链里 0x100 占位符，交给字典匹配 |
| 匹配 | Match | 按父问题结构与字典条目比较，产出候选 |
| 构建 | Build (`BootstrapConstructSolution`) | 把选中的方案装配成 Solution 并拼进流图 |
| 字典 | BEPD / SMIMD / BSDM | 空父任务字典 / 单复杂父任务字典 / 自举构建专用字典 |
| `AllowLoad` | — | 字典条目里的放行开关，初始 `false` |
| 方案工厂 | SolutionFactory | 把解释管理器装配成可运行的 Solution 实例 |
| A 节点 / P 节点 | ANode / PNode | 局部子图的前缘/后缘边界节点（纯标记） |
| 源头方案 | Source | 前置图空、后置图单节点，负责抛出最开始的问题 |
| 海报方案 | Poster | 按名解析某个父问题键的入口方案（如 `BuildPost`） |
| 共享槽 | Shared Slot | 用 `SuperIndex <SI>` 声明的、跨方案读取的参数 |
| 语境 | Context | 参数所属的命名空间；`Unlimited` 表示参数名自身为键 |

## 附录 B：原语速查

完整签名与语义见 `Doc/MD/Lib_Introduce/`（每映射一篇）。下列为常用项，
按库分组，括号内为「定义域 → 值域」。

**元素与集合（`E_S_M`）**

```text
CopyElement            (UniversalSet → NullElementSet)        深拷贝元素（含序的子项所有权）
NewOrderedPair         (NullElementSet → NullElementSet)      建空序偶
PutPairFirstElement    (UniversalSet → OrderedPairSet)        把值移入序偶第一槽（移动！）
PutPairSecoundElement  (UniversalSet → OrderedPairSet)        移入第二槽
GetPairFirstElement    (OrderedPairSet → UniversalSet)
GetPairSecoundElement  (OrderedPairSet → UniversalSet)
ReleaseElement         (NullElementSet → UniversalSet)        释放/写空
NewUIntElement / NewBoolElement / NewCharElement
UIntNewElementOrder / UIntPutElementOrder / UIntGetElementOrder
ElementEqual           (OrderedPairSet → BoolSet)
ElementOrderMerge / ElementOrderation / ResizeElement / SwapElement
ZeroElement / QuoteElement / CareElement
```

**数学（`Math`）**

```text
UIntAdd / UIntSub / UIntMul / UIntDiv        (OrderedPairSet → UIntSet)
UIntLess / UIntGreater / UIntLE / UIntGE     (TwoUIntPairSet → BoolSet)
UIntZero                                     (NullElementSet → UIntSet)
UIntToSuperIndex                             (UIntSet → SuperIndexSet)
SuperIndexToUInt                             (SuperIndexSet → UIntSet)
SuperIndexPrecursor / SuperIndexSuccess      超索引前驱/后继
```

注意：`UIntSub` 是**无符号**减法，出现负数会下溢。

**字符串（`Language`）**

```text
NewString / ReleaseString
StringToStream     (StringSet → NullElementSet)      字符串 → 流
StreamToString
StreamGetElement / StreamPutElement / StreamReadElement
```

**循环引擎（`KRS_Base` + `Polling_Base`）**

```text
NewKRSPollingDrivenZero / KRSPollingDrivenZeroReplace / …Recycle / …AllotPD / …PushBack
ReadQuestionFlowMap / ReplaceQuestionFlowMap / GetQuestionNodeXX / SetQuestionNodeXX
FirstPendingQuestionFlowMap / BackPushQuestionFlowMap
```

**解决方案（`Solution`）**

```text
NewSolutionFactory / SolutionFactoryGetSolution / LoginKRSSolutionManager
SolutionReplaceKRSQuestionFlowMap          拼接：摘 RemoveNode、装 AddNode、接 A/P 边界
NewSolutionLanguageExplainManager / FstreamConstructSolutionLanguageExplainManagerMap
ReadSolutionLanguageNodeOrder / Login/LogoutSolutionLanguageXX
```

**检索器（`ESM_Manage`）**

```text
LoginSuperIndexSubEES / SelectSuperIndexSubEES / PutSuperIndexSuperIndexSubEES
OccupyElementEnvironmentSearcher / ElementEnvironmentReadElement / …
```

**文件（`I_O` / `Language_IO`）**

```text
NewFstream / OpenFstream / CloseFstream / PutElementToFstream / GetElementFromFstream
WinFileGetAllString / WinFilePutAllString / …
```

**自举构建脚本可达映射（`BootstrapScriptMapTable`，私有检索集）**

```text
BootstrapCatchInspire / BootstrapMatchInspire / BootstrapConstructSolution
BootstrapPostInspireQuestion / BootstrapPostIf / BootstrapInspireRearm
BootstrapBuildKeyedSolution / BootstrapSelectCatchItem / BootstrapPrepareConstructItem
BootstrapSettleCatchItem / BootstrapInspireWindDown / BootstrapWaitInspireDrain
BootstrapSetEngineExit / BootstrapSetBool / BootstrapClearBool / BootstrapReleaseByType
SetBootstrapEmptyParentAllowLoad / GetBEPDDictionariesMap / GetSMIMDDictionariesMap
BootstrapAttachInspireSolutions / FilterApplyAllowLoad / BootstrapBranchCandidateSelect
```

> 这些名字的**权威清单**在 `Bootstrap_Base/h.cpp/SolutionBootstrap.cpp` 的
> `BootstrapScriptMapTable[]`。新增一项即"让脚本能调一个新原语"，不需要改语法。

**第三类"映射"：方案名本身。** 一个已注册的方案（`ws.route.register` 登记的路由键，
或 `sandbox.task.register` 注册的键）也表现为一个可用的映射名。于是节点写成

```text
	CalcCompute
	( AInS BInS OpInS )
	ComputeDone
	Untractable
```

时，内核按名解析到这个方案，把它**替换**成该方案的后置图——这就是"组合方案"的实现机制
（§3.3）。注意：**方案名与 DLL 导出的原语名共享同一套检索**，所以命名不要与已有原语撞车。
`TwoIntAdd`、`CalcResultForm` 这类名字属于"方案/私有检索集提供"，不在静态库文档里，
查不到时先搜 `ESM_Lib_NameOrder` / 私有检索集登记表 / 路由表。

## 附录 C：编写核对清单

新写一份方案，按顺序自检：

**`.lan`**

- [ ] 恰好两个图块，第一个是前置（要摘的），第二个是后置（要装的）。
- [ ] 每个节点四行齐全：映射名 / `( 定义域 )` / 出参名 / 状态词。
- [ ] 无前置节点：普通工作 → `Tractable`，占位/模板 → `Pending`。
- [ ] 有前置节点：一律 `Untractable` 或 `TraUntractable`（**逐个节点看过**）。
- [ ] 后置图首节点是 `Tractable`（它没有前驱）。
- [ ] 循环方案里"抛下一轮"的占位与收尾**并行**，只等必须先完成的前置。
- [ ] 前置图为空的方案，后置图是单节点，且签名逐字复制目标方案的图 1。
- [ ] 映射名真实存在（查文档或源码）。
- [ ] UTF-8 无 BOM，LF 换行。

**`.pi`**

- [ ] `.lan` 里出现的每个名字都有登记。
- [ ] 五列齐全，类型/登录态关键字拼写正确。
- [ ] 被写的输出槽都是 `Login`；同名字面量的输出槽初值互不相同。
- [ ] 跨方案共享的参数用 `SuperIndex <槽SI>`。
- [ ] 运行期还要用的项没有标 `Logout`。

**交付**

- [ ] `ws.sol.compile` 通过，`firstNodes/secondNodes` 与预期一致。
- [ ] `ws.sol.archive` 返回 `ok=True`，记下 `archiveSI`。
- [ ] 若报 `archive_unreachable`，在当前实例重新归档一次。
- [ ] 开发环境与打包环境各验证一遍（双环境）。
- [ ] 提交 Git。

## 附录 D：与旧版语法说明的差异

旧文档（`Doc/MD/Lib_Introduce/Solution-Project/Solution_Language_Syntax/`）记录的是
早期形态。下列差异已经过实测确认，以本手册为准：

| 主题 | 旧说明 | 现状（实测） |
| --- | --- | --- |
| 每节点行数 | 四行，第三行写 `( Range Parameter )` | **第三行只写一个名字**，不写括号；按三行顺序读取 |
| 节点状态词含义 | `Pending`="前置已完成但等待" | 分两层：运行期投递的 `Pending∣0x100` 才会被捕获；普通 `Pending` 不会 |
| 单块节点数上限 | 未记载（技能中曾记 32） | **32 上限已不成立**，实测 100 节点可编译 |
| 图块数 | 未明确 | **只认前 2 个**，第三块静默丢弃 |
| 编码 | 未记载 | **不能有 BOM**；CRLF 可编译但仓库统一 LF |
| `.pi` 基础类型 | 四种 | 五种，多一个 `EmptyElement` |
| 并行子图 | "与前后节点全连接" | 分支之间由 `][` **串联**（上一分支尾 → 下一分支首），整体输入/输出按构造边界连 |
| `SuperIndex` 类型 | "输入无符号整型，但转化为无符号整型" | 建成**超索引元素**（指向既有对象/槽），不是数值 |
| 控制结构 | — | 语言**不提供**；分支/循环一律"抛占位 → 捕获 → 替换" |

> 旧目录保留作历史参考，其中的**语法细节不再可信**。新增/修改方案请只依据本手册。

***

## 参考

- 编译器实现：`Solution/h.cpp/Solution_Language.cpp`、`Solution_Language.h`
- 引擎与状态机：`KRS_Base`（KRSPDZ 主循环）、`Polling_Base`（流图原语）
- 捕获/匹配/构建：`Bootstrap_Base/h.cpp/SolutionBootstrap.cpp`
- 原语文档：`Doc/MD/Lib_Introduce/**`
- 工程纪律与踩坑记录：`AGENTS.md`、`.devin/skills/solution-script-writing`、
  `.devin/skills/kernel-runtime-logic`、`.devin/skills/plugin-development`
- 脚本样例库：`KRS/Data/KRS_Solution/`（约 220 份方案，本手册的例子均取自其中）