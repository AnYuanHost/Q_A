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

## 超索引基址（已迁移到独立区间）

Bootstrap 是独立插件——拥有**自己的私有意向性超索引体系**，不与内核 `IntentionalitySuperIndex` 冲突：

| 体系 | 基址 | 归属 |
|---|---|---|
| `BootstrapIntentionalitySuperIndex` | `0x20000` | **Bootstrap_Base 插件**（当前） |
| `IntentionalitySuperIndex` | `0x10000` | 内核 |
| `Intentionality_SuperIndex_Old` | `0xffff` | 废弃（旧基址 + 槽码 ≤39 会越界进内核区间，故迁出） |

定义见 `Bootstrap_Base/h.cpp/BootstrapIntentionalitySuperIndex.h`：
- `ISIOffset = 0x20000`
- 槽码沿用旧体系（`SBIIAOI=1`…`ISIAI=39`）
- 新增 `BootstrapSIID = 40`（插件私有知识库对象字典自身超索引）
- 新增 `BootstrapKRSM = 41`（插件在 `CoreKRSManager` 的注册超索引）
- 新增 `BootstrapInspireSolution = 0x8100`（「自举构建用解决方案」质性类型码，高区保留——SI=164096=0x28100，与内核 `0x81xx` 内部挂接质性同惯例，避开低位分配区间）。依赖自举构建的 KRS 在自身基础信息实例上以此质性挂接「字典意向性对象」SI（其 CannedData 槽存 SMIMD 序列化流=自举专用单节点父任务字典），详见 `04` 篇 §7。类型对象已落盘 `KRS/Bootstrap_KRS/164096.txt`（ShowStream=「自举构建用解决方案」），ISID 区间与页空序占用区间已同步追加；`CreateIntentionality_BootstrapInspireSolution` 供重建路径调用

`SolutionBootstrap.cpp` 中全部 `using namespace BootstrapIntentionalitySuperIndex;`（32 处 `CreateIntentionality_SBI*`）已完成迁移。

## 插件私有知识库对象字典（ISID）

Bootstrap 插件有自己的"知识库对象字典"——记录插件对象的超索引区间，落盘为 `KRS_Base\<BootstrapSIID>.txt`：

```cpp
Map CreateBootstrapIntentionalitySuperIndexDictionaries(&NullElementSet,&NullElementSet,...);
// 生成：字典对象超索引 = ISIOffset + BootstrapSIID(0x20028)
//        ISID_Order = 区间 [ISIOffset+SBIIAOI, ISIOffset+BootstrapSIID]
//        → 覆盖全部 SBI 对象槽码 1..40
// 落盘：CannedData 槽存 ISID 信息流 → FstreamWriteIntentionalityObject

Map OpenBootstrapIntentionalitySuperIndexDictionaries(&NullElementSet,&IntentionalitySuperIndexDictionaries,...);
// 装载：读字典对象 → CannedData → InformationToIntentionalitySuperIndexDictionaries → ISID
```

`CreateSolutionBootstrapKnowledge` 末尾已调用字典生成器——32 个 SBI 对象落盘后，再生成字典对象。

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
