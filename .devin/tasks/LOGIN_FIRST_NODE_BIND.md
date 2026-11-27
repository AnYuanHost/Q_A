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
