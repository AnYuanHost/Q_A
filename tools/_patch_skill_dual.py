# -*- coding: utf-8 -*-
import io

p = 'D:/AGI/Q_A/AI0001/Q_A/.devin/skills/plugin-development/SKILL.md'
t = io.open(p, encoding='utf-8').read()

old_start = t.find('### 9.4 当前状态与遗留（重要）')
assert old_start > 0

new_tail = '''### 9.4 双图结构（关键修复，已端到端验证）

**引擎执行的是后图（SL_SecoundMap），不是前图（SL_FirstMap）**：
`FstreamConstructSolutionLanguageExplainManagerMapFunction` 两次解析 `.lan`
（Bool=true→前图、false→后图）；`SolutionFactory`（`SolutionFactoryNewSolution`
等）读的是 **`SL_SecoundMap`**。只序列化前图 → 加载后节点为 0 → 引擎部署空解法。
必须照内核先例双图都存：

- Info 槽 `SBRQAFM(9)` → **前图对象**（`SL_FirstMap` 4 件套）
- Info 槽 `SARQAFM(10)` → **后图对象**（`SL_SecoundMap` 4 件套）
- **每方案 16 对象**：档案 + Info + 2 图 + 8 图数据 + 4 参数字典
- 12 条序列化流：前图 4 + 后图 4 + 参数 4
- **节点数校验读后图**（`SL_SecoundMap` 的 `SLNO_End`），前图可能为 0 属正常

**验证数据**（Service 库 7 方案）：后图节点数 3/4/4/4/3/3/23，
118 对象（6 基础 + 112 方案），引擎 `[PLAN] ... loaded from KRS archive nodes=N`，
ping→pong / echo / inspect.machine / inspect.qflow / unknown_op 全通过。

### 9.5 当前状态

- **生成器**：`ServiceKRSData.cpp` 的 `EnableSolutionArchive = true`——生成 112
  对象、区间扩到 [524288, 524406]。
- **加载**：`ServiceEngine.cpp` 的 `LoadPlanSLM` 优先 `SolutionArchiveReadFromFolder`
  （库文件夹直读，内核 `CoreKRSResolveKRSFile` 同构），失败回落 `.lan/.pi` 编译。
- **EES 语境通道**（`SolutionArchiveRead`）暂不启用：daemon 挂载物化不完整
  （只物化前 48 对象）且读后 EES 索引重排会使 SubEES 视图失效（读第 5 个对象即崩）。
  待修内核挂载/索引稳定性后再启用；当前文件直读已满足"受 ISID 管理 + 从库读"。
- **其他三库**：Bootstrap 库方案可同机制接入；Constant/Context 库无脚本方案。
- **遗留**：Bootstrap 库知识化接入；EES 通道稳定性；83+ 对象挂载完整性。
'''

t = t[:old_start] + new_tail
io.open(p, 'w', encoding='utf-8', newline='').write(t)
print('skill updated: dual-map fix + status')
