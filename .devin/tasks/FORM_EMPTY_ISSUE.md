# 表单内容为空 · 问题档案与已尝试方案

> 状态：**未解决**（表单能落盘，但 title/fields 为空）
> 最后更新：本轮结束时
> 相关提交：`959afe7` `40b848b` `83ca0e1` `0ca7e4c` `b3f63e8` `0165ef4`

---

## 一、问题陈述

用方案链（`ServicePack` → `ServiceFormSubmit`）向沙盒表单通道提交一个结果表单时：

- 文件**确实落盘**：`[MAP] FormSubmit wrote seq=1 bytes=15`
- 但解码出来是空表单：

```json
{ "title": "表单", "fields": [], "kind": "confirm" }
```

期望是 `title` 有内容、`fields` 至少一项（`kind=result`）。

解码工具：`C:/Users/ANYUAN~1/AppData/Local/Temp/formdump.js`（调用 `前端网页/app/server/forms.js` 的 `parseFormFile`）。

---

## 二、关键观测（都是常开指纹，可直接复现）

### 2.1 表单包的类型码是 UINT_MAX

```
[MAP] FormSubmit enter
[MAP] FormPkg type=4 sz=32
[MAP] FormPkg n=2
[MAP] FormPkg[0] sz=16 ks=1 tag=4294967295
[MAP] FormPkg[1] sz=16 ks=1 tag=4294967295
[MAP] FormSubmit wrote seq=1 bytes=15
```

`tag` 应为 3（stream）或 4（order），`4294967295` = `UINT_MAX` → 类型码槽没被写入。

### 2.2 `ServicePack` 在写表单那条链上从未被调用

```
[PACKIN] 最后一条在 576975 行
[FormSubmit enter 最后一次在 582921 行
日志总长 621445 行
```

即 `FormSubmit` 之前的大约 6000～45000 行内，`ServicePack` 一次都没有执行 → 那个空包不是由 `ServicePack` 产生的。

### 2.3 类型码本身是好的（换一条链时）

```
[PACKIN] dn=2 d0sz=4 d0ks=1 t=4 csz=16 cks=1
[PACKIN] dn=2 d0sz=4 d0ks=1 t=3 csz=1  cks=1
[PACKIN] dn=2 d0sz=4 d0ks=1 t=2 csz=4  cks=1
```

`t=2/3/4` 说明 `TagStrC`/`TagOrdC` 这类 `SuperIndex 164180/164181` 叶子**能够**正确解析。所以不是"SuperIndex 叶子一律解不出来"。

### 2.4 节点建出来了、状态对、就是没人派单

**最小复现方案 `KBOpFormMin`**（10 节点，全内建原语，不依赖任何 SuperIndex 叶子）：

```
[SCOPE] build key=KBOpFormMin nodes=[21,31) params=16 snap=10 vars=16
[ADDQ] a=21..30 st=0x7 ok=1            ← 后继节点入不可执行链
[ADDQ] a=25 st=0x2 ok=1                ← 首节点入可执行链，报成功
[ADDSKIP] 计数 = 0                     ← Expand 没失败，节点确实入链
[CASEX] addr=22..30 uf=22 ue=22..29    ← 全部正常挂到 22 起的链
[HEADSX] trF=8 trE=21 unF=22 unE=30 end=31
```

**矛盾点**：首节点报"入链成功"，但可执行链头是 `8`，不是 `25`；链从 `22` 起，也不含 `25`。

### 2.5 链头在"两套值"之间交替

`[HEADSX]` 改成变化时打印后，稳定看到两组值来回跳：

```
[HEADSX] trF=4 trE=4  unF=5  unE=0   end=6
[HEADSX] trF=8 trE=21 unF=22 unE=30  end=31
[HEADSX] trF=4 trE=4  unF=5  unE=0   end=6
[HEADSX] trF=8 trE=21 unF=22 unE=30  end=31
```

两套 `end` 不同（6 vs 31）→ 地图内容被换过或重置过。

### 2.6 "两个 QFM 对象"这个假设已被证伪

`PollingDrivenZeroRecursionPushFunction` 里有 rebind 逻辑（`RecGraph` vs `LiveGraph`）。把它改成变化时打印后：

```
[PB] rebind  计数 = 0
```

`RecGraph.KeySpace == LiveGraph.KeySpace` 始终成立 → **不是**两个 QFM 对象。

---

## 三、已尝试的方案（按时间顺序）

### 3.1 已修复并提交的缺陷

| # | 缺陷 | 修法 | 效果 | 提交 |
|---|---|---|---|---|
| 1 | 路由槽的 SLM 子槽从未被填充（`mslm=1 sslm=0`），`ServiceRouteDomain` 整对丢弃 | 子槽为空时重新指回全局表（别名，不能深拷贝） | `[RT] valid` 5 → 20；`KBOpFetchSlot` 首次全量构建 `snap=15` | `959afe7` |
| 2 | 链拼接前不校验 `LinkNode`，形状不通过时返回空元素但不抛异常 → 写 `NextAddress` 即 `0xC0000005` | 拼接前校验 `KeySpace`/形状/槽位 | 修复 pass 不再静默丢节点 | `40b848b` |
| 3 | `FEAddress` 序在单次调用内被反复重新解析，并发 recycle 会在两次读之间换掉子槽 | 函数入口一次性取出引用，函数体内 36 处访问复用 | **表单首次落盘**；`[CYCX]=0` | `83ca0e1` |
| 4 | 诊断探针用固定预算（40/8 条），关键轮次前就耗尽 → 导致"探针无输出=路径没走"的误判 | 全部改为"变化时打印" | 抓到 2.5 的交替现象 | `b3f63e8` `0165ef4` |

### 3.2 试过但**没有**解决问题的方向

| 方向 | 做法 | 结果 |
|---|---|---|
| 提升 `SuperIndex` 叶子播种 | 分析 `InitSandboxCommonVarsInner` 的 `IsSI` 排除规则 | 类型码在别的链上能解出 `t=2/3/4`，说明这不是本问题的原因 |
| 换用 `ParadigmCaseField` 构造字段 | 把 14 节点字段构造器代入链 | `SCOPE build` 成功 50 次但链仍不推进 |
| 自造轻量字段构造器 `KBOpFieldA` | 13 节点静态字段 | 从未被 BCR 捕获 |
| 最小化到纯内建原语 | 写 `KBOpFormMin`（10 节点，无 SuperIndex 依赖） | 仍然卡在 2.4 的矛盾点 → **成功把问题从"表单语义"隔离到"派单机制"** |
| 假设存在两个 QFM 对象 | rebind 探针改变化时打印 | 计数 0，**假设证伪** |
| 清沙盒归档槽 | 删 `>= 4456488` 的 `.txt` | 只影响物化，不影响派单 |
| 缩短/加长热身 | 改 `QA_SEM_WATCHDOG_MS`、调整热身轮数 | 只影响能否进入执行，不解决 2.4 |

---

## 四、复现步骤

```bash
# 1) 构建（必须走 sln，输出目录依赖 SolutionDir）
cmd //c stop-all.cmd
MSBuild Q_A.sln -p:Configuration=Release -p:Platform=x64 -m

# 2) 同步沙盒二进制 + 源码
cp x64/Release/Service_Base.exe 前端网页/app/data/sandbox/dbg/x64/Release/
cp KRS/Data/KRS_Solution/KBOpFormMin.* 前端网页/app/data/sandbox/dbg/KRS/Data/KRS_Solution/

# 3) 入口花名册（改完必须重启内核）
python -X utf8 tools/entry_registry.py KBOpFormMin    # 已包含在 BASE 里

# 4) 启动 + 跑
cmd //c start-all.cmd -NoBrowser
```

```python
# 顺序必须是：重臂 → 热身跑完 → 登记 → 投递
sbx.call('inspireStart', {'id': 'dbg'})
sbx.reg('CaseFixturePick'); sbx.post('CaseFixturePick')
for _ in range(5):
    c = sbx.counts(sbx.step())
    if c.get('tra-untractable', 0) == 0 and c.get('tractable', 0) == 0: break
sbx.reg('KBOpFormMin')
sbx.post('KBOpFormMin')
for _ in range(10): sbx.step()
```

判据 grep：

```bash
L=前端网页/app/data/sandbox/dbg/x64/Release/daemon_err.log
grep -a "ADDQ] a=25 st=0x2"      $L | tail -2    # 首节点入可执行链
grep -a "HEADSX]"            $L | tail -6    # 链头交替
grep -ac "ADDSKIP]"          $L              # 应为 0
grep -ac "PB] rebind"        $L              # 应为 0（两对象假设已证伪）
ls 前端网页/app/data/sandbox/dbg/KRS/Service_Exchange/forms/
node .../formdump.js <那个 .form>
```

---

## 五、下一步的判据（还没做）

在**地图生命周期**两侧各加一条常开指纹，一次运行即可定论：

1. `NewQuestionFlowMapFunction` 入口/出口：打印 `KeySpace`、`QFM_End`；
2. `PollingDrivenZeroRecursionPushFunction` 入口：打印当前 `RecGraph.KeySpace` 与 `QFM_End`。

**判定**：
- 若两处 `KeySpace` 相同但 `end` 在 6/31 之间变 → 地图被**原地重建**，需要找到重建点并让链写入与重建串行化；
- 若 `KeySpace` 不同 → 回到"两个对象"，但 rebind 的判据（`KeySpace` 比较）也得改成比较更深一层。

---

## 六、可复用的方法论（本轮教训）

1. **先确认诊断探针是否生效**：`SvcDiagF` 只在 `QA_DIAG` 下输出，而**沙盒内核不继承 host 环境变量**。`grep -c` 为 0 时先怀疑开关，不要急着推理。
2. **探针不能用固定预算**：40 条/8 条都会在关键轮次前耗尽，制造"路径没走"的假象。一律"变化时打印"。
3. **一次运行读全部断点**：沙盒重臂成本高，一轮加一个探针太慢。
4. **一个现象先问"哪一行日志能一票否决它"**，写出那行再跑。
5. **修复落在数据产生的源头**，不要在消费端绕过（否则一个缺陷变成两处依赖）。
6. **最小化优先**：`KBOpFormMin` 把问题从"表单语义"隔离到"派单机制"，是本轮唯一真正推进的一步。

---

## 七、相关文件

| 文件 | 作用 |
|---|---|
| `Polling_Base/h.cpp/QuestionNode_Base.cpp` | `OrderAddQuestionFlowMapFunction`、`BackPushQuestionFlowMapFunction`、`ReadQFMInner`（`[HEADSX]` `[CASEX]` `[ARMX]` `[PGX]` `[CYCX]` `[LINKEX]` `[ADDSKIP]` `[PB] relink` 全在此） |
| `Polling_Base/h.cpp/PollingDriven_Zero_Base.cpp` | `PollingDrivenZeroRecursionPushFunction`（rebind 逻辑、`[PB] rebind`） |
| `Service_Base/h.cpp/Service.cpp` | `ServicePack`（`[PACKIN]`/`[PACKBAD]`）、`ServiceUIntStr`（`[USTR]`）、`ServiceFormSubmit`（`[MAP]`）、`ServiceRouteDomain`（`[RT]`） |
| `Service_Base/h.cpp/ServiceEngine.cpp` | `MaterializeSandboxSLM`（`[MAT]`）、`DbgRoutesItemAppend`（`[RAPX]`） |
| `Bootstrap_Base/h.cpp/SolutionBootstrap.cpp` | 构建匹配循环（`[BKD]`）、`[BKE] empty-build` |
| `KRS/Data/KRS_Solution/KBOpFormMin.{lan,pi}` | 最小复现方案 |
| `tools/sbx.py` | 沙盒驱动小工具（已配 `ProxyHandler({})` 绕本机代理） |
| `tools/fixture_compile.py` | 编译校验（带 `kbFolder`/`kbOffset`/`entry` 三件套） |
| `tools/entry_registry.py` | 入口花名册重写（改完必须重启内核） |