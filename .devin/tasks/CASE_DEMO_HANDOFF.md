# 三段论范式案例改造 · 交接（最新）

## 需求

三段论范式案例**不应通过前端网页填写**，而应：
1. 自动生成案例数据与测试样例进行演示；
2. 关键节点把应展示的信息打包到前端表单显示——**案例测试数据、中间计算结果、最终结果全面展示**；
3. 按此实际要求调整案例的脚本语言（`.lan`/`.pi`）。

---

## 当前状态（本轮结束）

链已能**实际执行**：`inspect.flow` 的 `processed` 从 2 稳定增长到 46+，
`SyllogismStage2` 的 `BoolOr/BoolNot` 进入可执行链——三段论判定在真跑。
剩下最后一步：`ParadigmSyllogismCaseResultForm` 里的表单链仍未触发，
因为第一个 `ParadigmCaseField` 占位（低地址 `a=24` 附近）的前驱值仍是
`4294967295`（哨兵），它不进入执行链，下游 `ServiceFormSubmit` 就一直等。

## 本轮攻克的四个根因（都已提交）

### 1. 占位状态字：必须 `Untractable`，不能 `TraUntractable`

`SolutionFactorySecoundNodeStateConstructFunction` 只给 `QN_Untractable`
加 `QN_Inspire` → `0x104`；捕获扫描只认 `0x103/0x104`。
写 `TraUntractable` 得到纯 `0x7`，**永远不会被任何捕获器认领**。

判定指纹：`[BKC] nodes key=<父方案>: ... (st=0x104)` 健康；
`st=0x7` 说明这张占位根本不会被替换。

**这一条让 `ParadigmCaseField` 子链从「从未构建过」变成能被构建。**

### 2. `SolutionReplace` 的双下标语义（最深的坑，已修）

父节点后置序的每次命中同时需要：
- `RemoveAddress[n]` = `Solution_AddNode` **序号**（取 `AAdd[k]` 的值）
- `RemoveSlot[n]` = 父节点后置序的**槽下标**（定位写入 / 压缩移位）

`ExpandQFMImpl` 在 `LazyNumber>0` 时**逐页复用空槽**，一次只给一个地址，
N 个节点地址**不保证连续**。旧代码把 `midJ/2` 当 AddNode 序号用 → 写错位置，
或在 1 元素序上算出 `4294967294` 抛出 → 整轮替换被 SEH 吞掉 → 子图悬空。

附带两坑（同已修）：`for (midJ; ...)` 没从 0 起；压缩终点用了「序长」
而非「槽数」（序长是槽数 2 倍，多跑一倍写越界 → `[RPLX] seh-stage=4`）。

### 3. `DbgCatchScanCore` 读失败二次释放（已修）

`ReadQuestionFlowMapFunction` 抛出的正是 `Q_A::Element` 异常对象，
catch 里再 `ZeroElementFunction(Node)` = 二次释放，
实测 `[MF] bad-free kind=DOUBLE-FREE(ours)` 后整条 daemon 踩
`0xFFFFFFFFFFFFFFFF` 退出。改为把描述符抹成 null 并跳过该节点。

### 4. `ws.sol.archive` 不幂等

反复归档留下同名多组档案，**路由会挑到旧的那一组**——"源码改了、
沙盒行为没变"。清理只能删 `<SI>.txt` 槽文件（`kb.obj.remove` 清不掉列表）。

⚠ 不要整段清空归档区：会连库自身 ISID 一起删掉、`merged.txt` 被截断
（实测 25843 → 9751 字节），库直接坏。恢复源：
`前端网页/app/data/sandbox/dbg/KRS/<库名>/`（沙盒是仓库完整副本）。

---

## 下一步（唯一待解）

**问题**：`[RPLS] ap i=0 rn=0 an=1: adds: 1`
——父节点（`ParadigmSyllogismCaseResultForm`）的后置序里没有可替换槽
（`rn=0`），但有 1 个新增节点。于是该新增节点的前驱被写成哨兵 `4294967295`。

**判据**：`inspect.flow` 里 `ante=[4294967295]` 且 `state=pending` 的节点
就是它。出现即代表"父节点后置序没有被 `SolutionReplace` 改写过"。

**排查方向**（按序）：
1. 打印该父节点的 `Solution_RemoveNode` / `Solution_AddNode` 实际内容
   （`[RPLX] st=` 已带 rmv/add 计数，看是不是 9999=null）；
2. 若 `RemoveNode` 为 null，说明 `SolutionLanguageExplainManagerConstructAPNodeOrder`
   没把图1 的占位登记为"待移除"——检查 `SL_FirstMapPNode` 是否为空
   （图1 只有一个节点时它是 PNode，应计入）；
3. 确认 `AAddNode[midJ]` 的回连写入用的是 `RemoveSlot`（已改）。

## 环境状态

- 开发树 `verify-conn PASS`
- 沙盒 `dbg` 可正常起停；卡住时用
  `Invoke-CimMethod -InputObject (Get-CimInstance Win32_Process -Filter "ProcessId=<pid>") -MethodName Terminate`
  强杀（`Stop-Process` 对内核态阻塞进程无效）
- 最近提交：`4fa6f09`（双下标）、`ca428cc`（二次释放 + 指纹）、
  `f8e7cae`（表单链路首次跑通）

## 方法论备忘

- `[PROM] blk` **只打印被阻塞的节点**，能推进的不打印；
  业务图节点总数看 `[QN] step= bend=`。
- `[GV]` 只在 `QA_MEMGUARD` 打开时报告；符号化必须带模块基址（ASLR）。
- grep 到关键行**先确认它属于本次运行**（看行号是否在本次区间内）。
- 沙盒 KRS 是仓库副本，改了仓库脚本要 `sandbox.reset` 才会同步。
- `ws.sol.compile` 的 `lan`/`pi` **必须绝对路径**；文件末尾要有 CRLF。
- 改"部署期播种"类函数后第一件事是看 `bend` 有没有掉（掉了立刻回退）。