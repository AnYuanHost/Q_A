# 三段论范式案例改造 · 交接（最新）

## 需求

三段论范式案例**不应通过前端网页填写**，而应自动生成案例数据与测试样例，
关键节点把「案例测试数据 + 中间计算结果 + 最终结果」打包到前端表单做只读展示。

---

## 本轮成果：链已经真的在跑

`inspect.flow` 状态统计从最初的「全部 0x7 / 0x104 卡死」推进到：

```
{processed: N, success: 3, tractable: 1, tra-untractable: 18, ...}
```

- `SyllogismStage2` 的 `BoolOr/BoolNot/UIntGreater` 进入可执行链——三段论规则判定在真跑；
- `ParadigmCaseField` 子链能被捕获并构建（`added=14`）；
- `[RPLS] bounds` 从 `rmv=57005` 变为 `fan=1 fpn=1 rmv=1 add=14`（边界表与移除表都正常）。

## 本轮修掉的 6 个根因（全部已提交）

1. **占位状态字**：必须 `Untractable`（→`0x104`），写 `TraUntractable`
   得到 `0x7`，捕获扫描永远不认领。
2. **`SolutionReplace` 双下标**：`RemoveAddress`（AddNode 序号）与
   `RemoveSlot`（槽下标）必须分表存放；地址在 `LazyNumber>0` 时
   **不连续**。
3. **`DbgCatchScanCore` 二次释放**：读失败时 `Node` 绑定的是异常对象，
   再 `ZeroElementFunction` 就是二次释放，daemon 直接踩 `0xFFFFFFFFFFFFFFFF`。
4. **`LoginKRSSolutionManager` 浅拷贝**：`&=` 移交后 `SolutionElement`
   随工厂一起被释放，管理器里只剩描述符空壳 → `RemoveNode/AddNode`
   读作 null → 替换退化成"只加不减"。
5. **`DeepCopyElement` 叶值判定**：`KeySpace!=nullptr && Size==0`
   会把 `{uint}` 短缓冲误认成 `{ctx,key}` 叶对。
6. **`0x104` 不得被根提升**：`APNumber==0` 的根提升会把 `Inspire` 位
   清掉，占位从此无人认领。

## 当前唯一卡点

`a=24 ServicePack`（`ParadigmCaseField` 子图的**首节点**）停在
`wait` 且 `ante=[]`——子图首节点没被接到父图上游。

判据：`inspect.flow` 里 `state=wait && ante==[]` 的非控制面节点。

同一现象先前在 `ParadigmCaseField` 自己身上出现过（改成"首节点消费
上游槽"后消失），说明是**子图首节点与父图占位的接线**还没完全对齐。

排查方向：
1. `SolutionReplaceKRSQuestionFlowMapFunction` 的 `ap-post` 段里，
   `RemoveSlot[AAddNumber-1]` 之后压缩时是否把父节点后置序的
   **新增段起点**算对了（`NewOrder` 长度 = 原长 + (新增−移除)×2）；
2. `AAddNode[0].AntecedentQuestionOrder` 在 `APNumber>0` 时是否真的
   写入了 `AP[0]`（`[RPLS] bounds fan=1` 说明边界表有值，但
   `APNumber` 可能仍是 0——`AP` 只在 `ap-post` 命中时增长）；
3. 若 `APNumber==0` 而 `fan>0`，说明父占位的前驱来自**更上游**，
   应当接该上游而不是清空。

## 环境与命令

```bash
cmd //c start-all.cmd -NoBrowser      # 唯一启动入口，末尾 verify-conn PASS
/tmp/sb.sh inspireStart '{"id":"dbg"}'
/tmp/sb.sh taskRegister '{"id":"dbg","name":"ParadigmSyllogismCaseView","stem":"ParadigmSyllogismCaseView"}'
/tmp/sb.sh taskPost '{"id":"dbg","name":"ParadigmSyllogismCaseView","count":1}'
/tmp/sb.sh step '{"id":"dbg"}'        # 每次跑 30~60 轮
```

curl 必须带 `--noproxy '*'`（本机 `HTTP_PROXY` 指向 AnyBridge，
会把 localhost 请求劫持成 404）。

沙盒互斥量被旧进程占住时，只能用 WMI 强杀：

```powershell
$p = Get-CimInstance Win32_Process -Filter "ProcessId=<pid>"
Invoke-CimMethod -InputObject $p -MethodName Terminate
```

## 诊断指纹速查

| 指纹 | 含义 |
|---|---|
| `[RPLS] bounds fpn/fan/apb/rmv/add` | 边界表与 Remove/Add 表实况 |
| `[RPLS] ap i= rn= an=: s→a` | 命中槽 ↔ AddNode 序号对照 |
| `[RPS] slot st= rmv= add=` | 管理器里那份解法的状态与形状 |
| `[BBI] remnode pk= first=` | 构建期收到的待移除地址 |
| `[BKI] owned rmv= add=` | 深拷贝后的形状 |
| `[BKC] addnode-none / dead-early / nodes` | 子图落地情况 |
| `[RPLX] seh-stage=` | 替换期硬件异常（被 SEH 吞） |

## 方法论备忘

- `[PROM] blk` 只打印**被阻塞**的节点；业务图规模看 `[QN] step= bend=`。
- `ante=2` 正常（前驱表 `{地址, 槽号}` 成对）；`ante=0` 才是孤儿；
  `ante=[4294967295]` 说明该槽从未被写入。
- `ws.sol.archive` **不幂等**，反复归档会留下同名多组档案，路由会挑到
  旧版本（"源码改了行为没变"）。清理只能删 `<SI>.txt` 槽文件。
- ⚠ 不要整段清空归档区：会删掉库自身 ISID、`merged.txt` 被截断。
  恢复源：`前端网页/app/data/sandbox/<id>/KRS/<库名>/`。
- `ws.sol.compile` 的 `lan`/`pi` **必须绝对路径**；文件末尾要有 CRLF。
- 沙盒 KRS 是仓库副本，改脚本后要 `sandbox.reset` 才同步。

---

## 本轮追加修复（第 7~9 条）

7. **`SolutionReplace` 的 `AAdd` 前驱写回要按 `APNumber` 边界保护**：
   越界读 `AP[]` 拿到的是未初始化的 `0xFFFFFFFF` —— 哨兵的另一来源。
8. **路由表条目必须深拷贝**（`d778648`）：`SvcAutoRegisterRouteKey`
   用 `&=` 写进 `NmE/SLM/Fl/Ent`，这些局部元素析构后路由条目留下悬空
   `KeySpace`。**诊断字节看起来完全正确，`ElementEqual` 却永远判不等**。
   修好后 `nomatch` 归零，一次 45 步的运行里 `success` 从 3 涨到 68。
9. **`__try` 与 C++ 异常处理不能共存**：可能 AV 的两次信号量播种抽成
   独立 `noinline` SEH 壳 `SvcSeedSemGuard`。

## 仍然卡住的最后一环

`ParadigmSyllogismCaseView`（投递入口）构建时报
`[BBI] guarded-fail code=0xC0000005`，`[BKC] a=8 built=0`。

栈（已符号化）：

```
#4  BootstrapBuildKeyedSolution +0xC34
#5-#12 (同一地址重复)  BootstrapBuildKeyedSolution +0xD06
#13 BsBuildInspireGuarded +0x1F
#14 BootstrapBuildKeyedSolution +0xE86
#15 BootstrapBuildKeyedSolution +0x22F5
#16 NewQuestionNodeFunction +0x165
#17 QuestionNodeConstructMapMapPollingDrivenFunction +0x... 
#19 RecursionPollingDrivenNodeOccupyFunction +0x148
```

AV 地址有两种形态：`addr=0x1A`（空基址+26 字节读）与
`addr=0xFFFFFFFFFFFFFFFF`（-1 指针，典型数组越界索引）。

**已排除**：QFM 容量（`bend=124` / `bpgs=9`，容量 144 没满）；
地址分配器 QFM 重绑（`[ACM] rebind` 从不打印，说明指针相同）；
堆损坏（无 `[MF]` 记录）。

**下一步**：`#16 NewQuestionNodeFunction+0x165` 是 `ExpandQFMImpl` 里
`NewQuestionNodeFunction(EmptyElement, GetEleOrder(HolePage, HoleAddr % PageSize))`
那一行——顺着 `+0x1A`/`-1` 两个地址形态去核 `HolePage` 的
`GetEleOrderSize` 是否可能小于 `PageSize`（短页只在 `KeySpace == nullptr`
时重建，`Size` 非零但短的分支走"迁移保留可读槽"，可能留下不足容量的页）。
