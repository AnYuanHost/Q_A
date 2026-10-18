# 05-IntentionalityCreater——自举知识库生成

`SolutionBootstrap.cpp` 后半段的 `namespace IntentionalityCreater`——通过 `FstreamRead*` 从文件读信息流 + `CreateIntentionality_SBI*` 生成 KRS 意向性对象，构成系统**自举知识库**（冷启动时无需外部数据，模块自己生成基础设施的 KRS 档案）。

## 命名约定

`CreateIntentionality_SBI<X>` 中 `X` 编码对象类型：

| 后缀 | 含义 | 例 |
|---|---|---|
| `*AOI` | AnyOrderInformation | `CreateIntentionality_SBIIAOI` |
| `*NMI` | NodeMapInformation | `CreateIntentionality_SBCNMI` |
| `*NSI` | NodeStateInformation | `CreateIntentionality_SBCNSI` |
| `*NII` | NodeInsideInformation | `CreateIntentionality_SBCNII` |
| `*NILI` | NodeInsideLinkInformation | `CreateIntentionality_SBCNILI` |
| `*LI` | LinkInformation | `CreateIntentionality_SBILI` |
| `*NISI` | NodeInsideSuperIndexInformation | `CreateIntentionality_SBCNISI` |
| `*NISEESI` | NodeInsideSubEESInformation | `CreateIntentionality_SBCNISEESI` |
| `*NIII` | NodeInsideIntentionalityInformation | `CreateIntentionality_SBCNIII` |
| `*LSI`/`LSEESI`/`LII` | Link 的 SuperIndex/SubEES/Intentionality 变体 | `CreateIntentionality_SBILSI` 等 |
| `*CN*` | C（CannedData?）节点系列 | `CreateIntentionality_SBICNMI` 等 |
| `*I*` | Intentionality 系列 | `CreateIntentionality_SBIILI` 等 |
| `*R*` | Recursion/Relation 系列 | `CreateIntentionality_SBRI`/`SBRLI` 等 |

完整清单：`SBIIAOI, SBCNMI, SBCNSI, SBCNII, SBCNILI, SBILI, SBIAOI, SBCNISI, SBCNISEESI, SBCNIII, SBILSI, SBILSEESI, SBILII, SBICNMI, SBICNSI, SBICNII, SBICNILI, SBICNISI, SBICNISEESI, SBICNIII, SBIILI, SBIILSI, SBIILSEESI, SBIILII, SBRI, SBRISI, SBRISEESI, SBRIII, SBRLI, SBRLISI, SBRLISEESI, SBRLIII`（32 个）

## 序列化读入（文件→信息）

| Map | 签名 | 功能 |
|---|---|---|
| `FstreamReadInformationStructInformation` | `(&StreamSet,&NullElementSet)` | 读 4 元序文件头→递归取信息结构→`Resize`+`RecursionPutInformationStructStream` 重建 Range |
| `FstreamReadInformationSubEESInformation` | `(&StreamSet,&NullElementSet)` | 读 SubEES 信息流 |
| `BootstrapFstreamReadInformationInformation` | — | 统一入口分发 |
| `RecursionFstreamGetInformationStruct` | `(&ElementOrderSet,&ElementOrderSet)` | 递归读信息结构（Domain=`<Fstream,UIntSize,UIntNumber>`） |

## `CreateSolutionBootstrapKnowledge`

**总入口**——`(&NullElementSet,&NullElementSet)`：

```
依次调用 32 个 CreateIntentionality_SBI*Function
    ↓ 每个生成一个意向性对象（<类型超索引, 信息>序偶表）
    ↓ 经 FstreamPut 写入 KRS_Base\<UInt>.txt 持久化
```

生成的对象挂在知识库的固定超索引下，供内核启动时 `OpenIntentionalitySuperIndexDictionaries`/`IntentionalityManageLoad` 恢复。

## ⚠ 关键兼容性警告

**当前实现使用 `Intentionality_SuperIndex_Old`（`ISIOffset=0xffff`）体系**——与新内核 `IntentionalitySuperIndex`（`0x10000`）**不兼容**：

| 体系 | 基址 | 状态 |
|---|---|---|
| `Intentionality_SuperIndex_Old` | `0xffff` | Bootstrap_Base 生成器所用（旧） |
| `IntentionalitySuperIndex` | `0x10000` | 新内核加载器所用 |

→ 用 `CreateSolutionBootstrapKnowledge` 生成的知识库对象，**新加载器不识别**。需将全部 `CreateIntentionality_SBI*` 的槽位超索引从 `ISIOffset` 系迁移到 `IntentionalitySuperIndex` 系。此迁移**尚未执行**——列入 [08-已知问题](08-已知问题与风险.md)。

## 典型生成调用样例

```cpp
// 每个 CreateIntentionality_SBI* 内部大致：
Element IO;
NewIntentionalityObjectFunction(EmptyElement, IO);       // 建意向性对象

Element Info;
FstreamReadInformationStructInformationFunction(FileStream, Info);  // 从文件读信息

AddIntentionalityObjectFunction(<类型超索引, Info>, IO);  // 加槽 <类型, 信息>
AddIntentionalityObjectFunction(<ShowStream超索引, Stream>, IO);

FstreamPutIntentionalityObjectFunction(<IO, UInt地址>, FileStream);  // 落盘
```

## 扩展新类型步骤

1. 在 `Intentionality_SuperIndex.h`（或 `_Old`）定义新类型超索引常量
2. 在 `IntentionalityCreater` 命名空间写 `CreateIntentionality_SBI<X>Function`——构造对象 + 填充信息槽
3. `Map CreateIntentionality_SBI<X>` 注册
4. 在 `CreateSolutionBootstrapKnowledge` 里插入调用点（按依赖序）
5. 验证生成文件的槽位超索引与 `SelectIntentionalityObject` 的查询常量一致
