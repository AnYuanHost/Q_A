# 方案的第一个节点读到未初始化绑定（Login 槽拿到字典序）

## 症状

同一个 `CopyElement(UInt Common) -> UInt Login` 节点，放在方案**第一步**得到
16 字节的序，放在**第二步**得到正确的 4 字节 UInt。

```
O0 (第一步)  size=16  04000000 00000000 704fdbde 2b020000
O2 (第二步)  size=4   04000000
ObjU (输入)  size=4   3c014400     ← 4456764
```

`O0` 的 16 字节里装着 `{Size=4, KeySpace=<指针>}`——那是**字典序元素本身**，
不是它的值。也就是说输入槽绑定到了 `SLPD_Information` 这个序，而不是其中的
某一项。

## 最小复现

```lan
{
	KBProbe8 ( ) Out Pending
}
{
	CopyElement ( ObjU ) O0   Tractable      ← 读错
	CopyElement ( ObjU ) O2   TraUntractable ← 读对
}
```
```pi
ObjU UInt 4456764 Unlimited Common
O0   UInt 3  Unlimited Login
O2   UInt 4  Unlimited Login
```

方案**只有一个工作节点**时也会错（见 KBProbe1 的 Library 探针），所以与
ascender、与后续节点都无关。

## 已尝试的修复（无效，已回退）

把 `Solution_Language.cpp:1213` 的 `midK` 遍历起点从 0 改为 1，重编译后
`O0` 仍是 `size=16`。说明 `FirstAddress` 不是这条坏绑定的产生路径——
绑定阶段用别的依据定位输入槽。**该改动已 `git checkout` 回退。**

结论：定位必须从"绑定阶段把输入槽指向哪里"入手，而不是从
`FirstAddress` 的计算入手。

## 待验证的定位方向

`Solution/Language/Solution_Language.cpp:1176`
`SolutionLanguageParameterDictionariesCalculateFirstAddressFunction`

它为每个参数计算"首次出现位置"，为此遍历 `Domain` 的节点序与参数表。
节点序 `SLNO_Order` 的**条目下标从 0 开始**（`midK / NodePageSize`、
`midK % NodePageSize`），而参数**首槽被当作"名字+输出"占用**，工作节点
实际从下标 1 起。于是 `midK=0` 时它比对的是节点序第 0 项与参数第 0 项：

- 参数第 0 项 = 该参数的**名字槽**（或输出槽），不是输入；
- 一旦名字在节点序里出现（几乎是必然，因为图 1 的占位节点与图 2 同构），
  就把 `FirstAddress` 记成指向参数表里的**序位置**，而非正确的槽。

绑定阶段据此把输入槽指向 `SLPD_Information`（字典序），于是节点读到一个
16 字节的序。

## 影响面

- 只影响**每个参数第一次被消费的那个节点**——因为 `FirstAddress` 只记首次出现。
- 表现为"方案的第一步总是拿到坏绑定"，而后续步骤正常，极易误判为
  "第一个原语没有执行"或"原语实现有问题"。
- 这就是此前 `KBOpFindLibrary` 里 `LibFolder` 表现为"被释放的 16 字节序"
  的真正原因之一——我当时把它归因为"`.pi` 字面量与内核字典共享缓冲区"，
  那一半结论（换值就好了）是观察正确、归因错误。

1. **节点序第 0 项到底是什么。** 打印 `SLNO_Order[0]` 的 `DomainTree` 与
   `RangeTree`，看它是否就是"名字+输出"的头节点。若是，则"输入槽从 1 起"
   这条推论成立，问题在别处（绑定写入端）。
2. **绑定写入端。** 找到把 `.pi` 的 Common 项写进节点 `AntecedentQuestionOrder`
   的地方，打印它算出的槽号与目标元素形状。这是唯一能直接看到"写错槽"的位置。
3. **判据**：修好后 `KBProbe8` 的 `O0` 必须是 `size=4`、hex `04000000` 的
   前四字节为 `3c014400`（= 4456764）。

## 附带发现（已独立记录）

`NewOrderedPair` 的 Domain **必须为空**。传两个元素进去不会报错，但 Range
会变成 2 元素序而不是序对，后续 `PutPair*` 会静默失败、`CopyElement` 覆盖后
得到 `size=0`。这是构造序对的唯一正确写法：
```
NewOrderedPair
EmptyElement
Pair
```
再用 `PutPairFirstElement` / `PutPairSecoundElement` 填两个元素。

---

## 期七十九：不被派发的原因（进行中，未收敛）

### 已确认的事实（都是直接读数）

1. **`CopyElement` 节点在可执行链上，但链头越过它**
   ```
   [PROM] blk a=2 ante=0 ast=0x2 mi=CopyElement ami=UIntAdd qend=14
   [HEADSX] trF=6 trE=10 ... end=14      ← 链头 6，不含 2
   ```
   `a=2` 状态一直是 `0x2`（Tractable），前驱 `a=0` 也是 Tractable。

2. **修复 pass 报成功但链头没变**
   ```
   [PB] relink a=2 st=0x7 ok=1      ← 说 0x7，实际该节点是 0x2
   ```
   修复 pass 看到的节点状态与实际不符，这是它"修了什么"和"链头为何不动"
   对不上的直接原因。

3. **派发相位从未进入**
   `PollingDrivenZeroActiveFunction` 入口探针 `[PDENT]` 0 次，
   `PollingDrivenZeroMainFunction` 入口探针 `[PDTRN]` 0 次。
   但 `[HEADSX]` 持续输出 → `BackPushQuestionFlowMap` 在被调用。
   所以消费可执行链的是**另一条循环**，不是 `PollingDrivenZeroMainFunction`。

4. **`UIntAdd` 的 `[PDG]` 有记录，`CopyElement` 的一次都没有**
   ```
   [PDG] node=0 mi=UIntAdd k0=FE01 k1=01000000 got sz=4 ord=0   ← 参数序号叶子
   ```
   说明 `UIntAdd` 的叶子解析走通了，`CopyElement` 的没走。

### 下一步判据

`PollingDrivenZeroPush`（ESM_Lib 529）与 `PollingDrivenZeroRecursionPush`
（531）都会调 `BackPush`。要确认**哪一个被调用**：在这两个函数入口各加一条
唯一标记，一次运行即可分清。找到真正的循环后，才能解释
"节点 Tractable 却不在链头可达路径上"。

### 构建环境备忘（本轮踩到）

- `Workshop_Base.ipdb (corrupt ipdb)` → 删 `Workshop_Base/x64/Release/*.ipdb|*.iobj`
  后 `-t:Rebuild`。
- `Bootstrap_Lib` 必须 `-p:IntDir=<repo>\Bootstrap_Lib\x64\Release\ -t:Rebuild`，
  否则 obj 落在 `Bootstrap_Lib/Bootstrap_Lib/x64/Release/`，改动进不了 exe。
- `daemon_err.log` 的 mtime 在追加数 KB 后**可以不变**，判断"这次有没有输出"
  必须按字节偏移读（`tools/kb_log_tail.py` / `tools/kb_log_grep.py`）。

---

## 期八十：两个 QFM 并存（已确证）

### 直接读数

在 `BackPushQuestionFlowMapFunction` 里按 `QFM_Order` 的 KeySpace 给链头指纹
分键，一次运行就分出了两个对象：

```
[HEADSX] ks=...437260 trF=1 trE=1  unF=2  unE=0  end=6      ← DbgInspireLoop 引擎自己的地图
[HEADSX] ks=...E54F10 trF=0 trE=4  unF=1  unE=7  end=9      ← 业务方案的地图
```

之后 `ks=...E54F10` 这一条自己走完了：

```
trF=1 trE=6 → trF=0 trE=6 → trF=0 trE=0 → trF=0 trE=10 → trF=6 trE=10
```

`trF` 从 1 跳到 0、再跳到 6，正好解释了"节点 2 状态是 Tractable 但链头是 6"。

### 关键结论

之前几轮反复出现的"链头在两套值之间跳"，原因是**两个 QFM 对象在交替被观察**，
而不是同一个地图被原地重建。我此前用"`[PB] rebind` 计数为 0"否定过两对象假设，
那个推断是错的：`rebind` 比较的是 `RecGraph` 与 `LiveGraph` 的 KeySpace，
与 `BackPush` 收到的那个 `Range` 是不是同一个对象，是两件事。

### 下一步判据

`trF` 从 1 跳 0 再跳 6 是本轮唯一还没解释的跃变。要在
`NextQuestionFlowMapAddressFunction` 与 `SetQuestionNodeStateFunction` 两处
各打一条"改的是哪个 ks、把谁的 trF 从什么改成什么"，一次运行即可定位
是哪一步把链头推过了节点 2。

---

## 期八十一：业务图被整条清空的直接证据

### 现象序列（业务图 end=14）

```
trF=1 trE=10 → trF=MAX trE=10 → trF=0 → trF=0 trE=11 unF=MAX → ... → trF=MAX trE=MAX unF=MAX
```

链头先被摘成空、再被重建为 0、最后整张图没有任何链头。

### 直接原因（[RMHEAD] 序列）

```
[RMHEAD] rm=1 head-now=3 next=3 last=4294967295
[RMHEAD] rm=3 head-now=7 next=7 last=4294967295
[RMHEAD] rm=7 head-now=MAX next=MAX last=4294967295
```

`rm=7` 打印 `next=MAX`，于是把链头写成 `MAX`，同时 `last=MAX`，所以把链尾也写成
`MAX` —— 一张还有 12 个节点的图被判成空链。

**`rm=7` 的 `next/last` 不可能真的都是 `MAX`**，因为它之前 `rm=3` 时才把链头接到
7 上。也就是说 7 号节点在两次摘除之间被改写成了"单节点"形态。

### 与空指针写的对应关系

就在 `rm=1` 之前有一处：

```
[GV] av=addr=0000000000000028 write=0 n=12
```

`0x28 = 40 = 5 * sizeof(Element)`，正是 `Element` 第 5 槽（`PostQuestionOrder`）
的偏移。即某处对一个 `KeySpace == nullptr` 的元素取了第 5 个子项，读到的不是
`next/last`，于是 `rm=7` 读到 `MAX/MAX`。

### 下一步判据

把 `[GV]` 的写点按调用栈对齐到具体函数（`rva=18E700` 落在 KRS_PollingDrivenZero
区间），同时给 `RemoveQuestionFlowMapNodeFunction` 入口加一条 `Address` 与
`Node.KeySpace` 是否为空的前置判断，一次运行即可确认是不是"对已释放节点做摘除"。
