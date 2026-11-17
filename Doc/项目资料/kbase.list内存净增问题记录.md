# kbase.list 每轮内存净增 4535 —— 已定位、未修复，采用降频规避

> 记录日期：2026-11-17（期九）
> 状态：**根因已定位，四条修复路径实测全部失败**；当前采用「降频 + 带失效的缓存」规避。

## 一、现象

每次调用 `kbase.list`，daemon 的活跃堆对象净增约 **4535 个**（线性、可预测、不回落）。

用魔数分配器统计（`mem.stats` op / `tools/svc_leak_by_op.py`）实测：

| op | 每轮净增对象 |
| --- | --- |
| `service.ping` | +36（其中约 +27 是空闲期也存在的后台分配） |
| `kbase.list` | **+4535** |

不崩溃、返回数据正确、`bad-free` 计数为 0。属于**纯内存增长**。

## 二、定位结论（可复用）

在 daemon 的 `kbase.list` 分支三处打点：

```
[KB] before func  leaks=370104
[KB] after  func  leaks=374551 done=1     ← +4447
[KB] after  branch leaks=374551           ← +0
```

**泄漏 100% 在 `ServiceKBaseListFunction` 内部，响应路径一个对象都不漏。**

这否掉了两个早期猜测：不是 `SvcRespond`，也不是 `PayPkg` 的释放。

### 结构事实（实测）

```
[LIST] slots=55 Count=54 End=54
[ADD]  idx=0 size=32 type=4 bytes=5
[FIN]  count=55 bytes=11978
```

- 内核登记表 `End = 54`，`Count = 54`，列表槽数 `= Count+1 = 55`（第 0 槽是「系统内核知识库」）。
- `KRS/*_KRS` 目录有 55 个，但登记表只认 54 项 —— **不要用目录数推断条目数**。
- 响应 wire 格式：
  `MAGIC(4) VER(4) [TagOrder][count=4][seqPkg][okPkg][payloadPkg][errPkg]`，
  其中 `payloadPkg = [TagOrder][count=55][entry × 55]`。
- 每个 entry 是 `{id,name,kind,mounted,context,objects,totalSize,depends,system}` 的嵌套类型包。

## 三、根因

```cpp
bool ServicePackFunction(Element& Domain, Element& Range)
{
    NewOrderedPairFunction(EmptyElement, Range);
    CopyElementFunction(...);   // 逐字节 memcpy，不是递归深拷贝
    CopyElementFunction(...);
}
```

`CopyElementFunction` 只是 `new char[Size]` + `memcpy`。当内容是 Element 序时，
**拷贝出的子 Element 结构体里仍是原指针** —— `Range` 与源共享同一批内层缓冲。

形成死结：

- 浅释放源 → 内层缓冲全部泄漏（就是这 4535）
- 深释放源 → 释放了副本仍在使用的内存 → 段错误 / AV

更深一层的问题：

> `Element` 只有 `Size` + `KeySpace` 两个字段，**没有所有权语义**。
> 同一个指针可能是「自建」「视图」「浅拷贝别名」，三者无法区分。

`MemProbeLiveQuery` 只能排除「外来指针」，**不能判定所有权** —— 这是排查中
最容易走偏的一点。

## 四、四条修复路径实测结论（全部失败，勿重走）

| # | 做法 | 结果 |
| --- | --- | --- |
| 1 | 递归深释放 `List` | 栈溢出 `0xC00000FD`（别名成环，递归不终止） |
| 2 | 改迭代 BFS + 逆序释放 | 段错误 |
| 3 | 流式生成（逐条编码，不建 `List` 树） | `count` 差 1 / `system` 字段丢失，wire 不一致 |
| 4 | Pack 改真深拷贝（+ 只深放 `List`） | `ping` 36→66、`kbase.list` 4535→12183（**翻倍**） |
| 4b | Pack 深拷贝 + 18 处释放点全改深释放 | **AV `0xC0000005`** |

### 第 4/4b 条为何失败（关键数据）

`ping` 的 payload 只有 `"pong"` 四个字节，**没有任何嵌套**，仅因 Pack 改深拷贝
就从 36 涨到 66 —— 证明净增是**按 Pack 调用次数**累积的，与内容大小无关。
`kbase.list`（55 条 × 9 字段 × 每字段一次 Pack）因此翻到 12k。

而 4b 崩溃的原因是 `CopyTypedPackage` **只对 `TagOrder` 递归**，其余类型仍走
字节拷贝 —— 深拷贝是**不彻底的**：Order 层独立了、叶子层还在别名。
在「部分独立」的图上做深释放，比全共享更危险（全共享时浅释放只是漏，部分共享时会崩）。

## 五、当前处置：降频（不改引擎）

在 `前端网页/app/server/kernel-adapter.js` 的 `serviceCall()` 加 `kbase.list`
的 TTL 缓存 + 写操作主动失效。

理由：

- 4535/轮只在**调用频繁**时显著；降低调用次数即线性降低增长。
- 不动引擎，零崩溃风险。
- 相比「纯缓存」增加了失效控制，避免此前否决的「过期数据」问题。

失效触发条件（写操作成功后清缓存）：
`kb.obj.*`、`assist.*`、`kbase.merge`、`kbase.unreg`、`ws.commit`、`ws.sol.archive`、
`ws.route.register` 等会改变知识库登记/挂载状态的 op。

## 六、若要真正修复

必须从**数据模型**入手，而不是继续在释放侧或拷贝侧做局部修补：

1. 给 `Element` 增加所有权标记或引用计数，使「自建 / 视图 / 别名」可判定；
2. 或者让 `CopyTypedPackage` 对**所有**类型彻底深拷贝（含叶子），
   然后同步把所有释放点改为深释放；
3. 两者都需要跨模块改动，且必须用 `tools/svc_snapshot.py` 保证
   全部 op 的响应字节不变。

## 七、相关工具

| 工具 | 用途 |
| --- | --- |
| `tools/svc_leak_by_op.py` | 按 op 分别测量每轮净增对象数 |
| `tools/svc_raw_bytes.py` | 取单个 op 的原始响应字节，可逐字节 diff |
| `tools/svc_snapshot.py` | 只读 op 的基线快照（字节数 + sha256），save / check |
| `tools/imgui_leak_check.py` | 跑 N 轮看净增长（通用） |

`svc_snapshot.py` 的价值：只测 `ok=True` 发现不了「payload 少一层嵌套 / 某字段丢失」，
这次正是靠它定位到 `count` 差 1 和 `system` 字段丢失。