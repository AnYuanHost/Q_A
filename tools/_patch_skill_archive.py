# -*- coding: utf-8 -*-
import io

p = 'D:/AGI/Q_A/AI0001/Q_A/.devin/skills/plugin-development/SKILL.md'
t = io.open(p, encoding='utf-8').read()

add = '''
## 9. 解决方案知识化（Solution Archive）——结构规范与当前状态

**审计结论（2026-10）**：除内核库外，Bootstrap/Constant/Context/Service 四库的
解决方案**此前均不受超索引字典管理**——脚本在运行时经 `CompileSolutionSLM`
从 `.lan/.pi` 文件编译，KRS 里只有基础对象（ISIMI/页/SIID/基础信息/映射符号表）。
内核库的"启动解决方案"（65576）是唯一先例：档案对象 → Info → 图/参数字典 →
CannedData 流，加载时 `DataConstruct*` 反序列化物化。

### 9.1 意向性结构（每方案 11 对象，照内核先例）

```
档案对象 { ShowStream(名流), SolutionInformationManager(39) → InfoSI }
Info 对象 { ShowStream, SBRQAFM(9) → 图SI,
            SRPI(11)/SLIPI(13)/SLOPI(25)/SRCI(15) → 参数字典对象SI }
图对象   { ShowStream, QAFMSMI(5)/QAFMSNSI(6)/QAFMSILI(7)/QAFMSDI(8)
           → 四件套 CannedData 对象SI }
数据对象 { CannedData(2) → 序列化流 }
```

**槽位常量**：档案 SI 固定占 `ISIOffset+40+i`（i=方案序号，照内核 65576=offset+40）；
其余 10 对象自 `ISIOffset+ObjectEnd+1` 顺序分配，写入器自动跳过 40..47 段。
SIID 区间与首页链 End 必须同步扩到最终对象 SI。

### 9.2 序列化/反序列化（Solution 库 `SolutionArchive.h/.cpp`）

| 流 | 序列化（结构→流） | 反序列化（流→结构） |
|---|---|---|
| MapInformation | `SolutionLanguageNodeOrderMapInformationToData` | `DataConstructSolutionLanguageNodeOrderMapInformation` |
| State | `...StateToData` | `...State` |
| InsideLink | `...InsideLinkToData` | `...InsideLink` |
| DomainParameter | `...DomainParameterToData` | `...DomainParameter` |
| Parameter | `SolutionLanguageParameterDictionariesToData` | `DataConstructSolutionLanguageParameterDictionaries` |
| Login/Logout | `LoginOutInformationDictionariesToData` ×2 | `DataConstructLoginOutInformationDictionaries` ×2 |
| Context | `SolutionLanguageContextDictionariesToData` | `DataConstructSolutionLanguageContextDictionaries` |

**模块 API**：`SolutionArchiveSerializeSLM` / `SolutionArchiveDeserializeSLM` /
`SolutionArchiveWriteObjects`（写 11 对象到库文件夹）/ `SolutionArchiveRead`
（EES 语境通道，**域必须 3 元 `{语境SI, 对象SI, EES}`**，遍历 SubEES 列表试读并缓存
语境 SI）/ `SolutionArchiveReadFromFolder`（库文件夹直读）。

### 9.3 踩过的坑（已修）

- **EES 读对象是 3 元域**：`{SI, EES}` 二元会越界崩溃；对象在 SubEES 语境里，
  EES 顶层项是语境本身。读不存在的语境/项抛 C++ 异常（可捕获）。
- **Read 返回视图**：读出的对象只能 `ZeroElementFunction`，`Release` 会释放
  EES 内部内存导致后续崩溃。
- **`EES[EESSubEES]` 是"每项 3 槽子序"列表**（`GetEleOrder(list,i)` 再取
  `SubEESSuperIndex`），不是平铺。
- **CannedData 质性必须用库偏移**：`ISIOffsetValue + CannedData`；全局
  `ISIOffset` 是内核库偏移，会导致 Select 失败。
- **读成功后 EES 索引可能重排**：遍历出的语境 SI 要缓存（CtxHint），后续直读。
- **新建 C++ 文件必须加 UTF-8 BOM**：否则 MSVC 按 CP936 解析中文注释，
  破坏后续语法（`extern Map` 报"缺少类型说明符"）。
- **源码与 obj 同秒时间戳会让增量构建跳过编译**：改完必须 `touch` 源文件，
  否则运行的是旧二进制（曾导致探针一直存在）。

### 9.4 当前状态与遗留（重要）

- **生成器**：`ServiceKRSData.cpp` 的方案知识化段已实现（`EnableSolutionArchive`
  开关，**默认 false**）；开启时生成 7 方案 × 11 对象 = 77 对象并扩区间。
- **遗留 bug（未启用原因）**：
  1. **反序列化往返丢节点**：档案加载成功但 `SL_FirstMap` 节点数=0
     （序列化流首 u32 应=节点数，读回为 0）→ 引擎部署空解法。
  2. **83 对象挂载下引擎线程不稳定**（崩溃退出）。
- **当前默认**：加载走 `.lan/.pi` 文件编译（`LoadPlanSLM` 已回退），系统功能完好；
  archive 加载代码保留在 `SolutionArchiveRead*`，待上述 bug 修复后启用。
- **其他三库**：Bootstrap 库方案（BootstrapInspire*）同机制可接入；Constant/Context
  库无脚本方案（纯数据对象），无需知识化，其 ISID 区间完整。
'''

assert '解决方案知识化（Solution Archive）' not in t
t = t.rstrip('\n') + '\n' + add
io.open(p, 'w', encoding='utf-8', newline='').write(t)
print('plugin-development skill updated')
