# IntentionalitySuperIndex

***

命名空间IntentionalitySuperIndex定义了现行意向性超索引类型编号常量（constexpr unsigned int），用于判定静态库元素的结构类型。

***

| 常量 | 值 | 说明 |
| --- | --- | --- |
| ISIOffset | 0xffff + 1 | 现行偏移基准，较旧版大 1（即 0x10000 = 65536） |
| ISIMI | 0 | 意向性超索引管理器信息；对应对象 65536「默认意向性知识库管理者」 |
| One_SuperIndex | 1 | 单一超索引；对应对象 65537「默认意向性管理者第一存储页」 |
| CannedData | 2 | 预制数据（通用数据载荷）；对应对象 65538「包含信息」 |
| SIIDI | 3 | 意向性超索引字典；对应对象 65539「默认意向性管理者字典」 |
| ShowStream | 4 | 展示信息流（对象的显示名）；对应对象 65540「CMD描述信息展示」 |
| QAFMSMI | 5 | 问答流图结构映射信息流；对应对象 65541 |
| QAFMSNSI | 6 | 问答流图结构节点状态信息流；对应对象 65542 |
| QAFMSILI | 7 | 问答流图结构内连接信息流；对应对象 65543 |
| QAFMSDI | 8 | 问答流图结构节点域信息流；对应对象 65544 |
| SBRQAFM | 9 | 解决方案替换前问答流图；对应对象 65545 |
| SARQAFM | 10 | 解决方案替换后问答流图；对应对象 65546 |
| SRPI | 11 | 解决方案前置（递归）参数信息；对应对象 65547「解决方案前置问答流图参数信息」 |
| FileAddress | 12 | 文件地址；对应对象 65548 |
| SLIPI | 13 | 解决方案登录（注册）参数信息；对应对象 65549「解决方案注册参数信息」 |
| SRCI | 15 | 解决方案（递归）语境信息；对应对象 65551「解决方案前置问答流图语境信息」 |
| LanguageFile | 19 | 语言文件；对象 65555「解决方案语言语言文件」在磁盘存在但管理器未分配 |
| CoreKRSDExecuteInformation | 21 | 核心知识库执行信息；对应对象 65557「系统内核知识库启动信息」 |
| CoreKRSDictionaries | 22 | 核心知识库字典；对应对象 65558「系统内核用知识库意向性字典加载信息」 |
| SLOPI | 25 | 解决方案注销（登出）参数信息；对应对象 65561「解决方案注销参数信息」 |
| SDMS | 34 | 解决方案字典管理信息集合；对应对象 65570 |
| SolutionSet | 35 | 解决方案集合；对应对象 65571 |
| SDS | 36 | 解决方案信息字典信息集合；对应对象 65572 |
| E_Belong_S | 38 | 元素属于集合；对应对象 65574 |
| SolutionInformationManager | 39 | 解决方案信息管理；对应对象 65575「系统内核解决方案信息字典信息」 |
| SLEMMapInformation | 41 | 解决方案语言解释管理器映射信息（槽标签）。注意：偏移 41 上的实际对象 65577 为「系统内核知识库动态链接库信息」，二者仅是编号重合，非同一语义 |
| ParameterFile | 44 | 参数文件；对应对象 65580「解决方案语言参数文件」 |
| CoreKRSDDllAddress | 55 | 核心知识库动态链接库地址（槽标签）。无对应 KRS 对象：仅在交互式"新增 CoreKRS 字典条目"时作为条目对象中 DLL 地址槽的类型标签，槽值指向其动态链接库信息对象 |
| CoreKRSDependInformation | 64 | 依赖知识库信息（槽标签）。无对应 KRS 对象：启动信息实例上的依赖挂接质性，槽值指向「依赖信息实例」对象（其 CannedData 承载依赖入口超索引序） |
| CoreKRSQualitySymbolTable | 0x8100 | 依赖库质性符号表（槽标签）。无对应 KRS 对象：启动信息实例上的「质性符号表实例」挂接质性，槽值为符号表实例对象超索引。取内核段高区保留值（ISIOffset+0x8100 → 98560），避开低位对象分配区间 |
| CoreKRSMaterialSymbolTable | 0x8101 | 依赖库质料符号表（槽标签）。无对应 KRS 对象：启动信息实例上的「质料符号表实例」挂接质性，槽值为符号表实例对象超索引（ISIOffset+0x8101 → 98561） |

现行编号不连续，空缺编号（如 14、16～18、20、23～24、26～33、37、40、42～43、45～54、56～63、65～0x80FF）为预留、历史保留或由运行时动态分配占用，不代表不存在对应结构。引用写法为 `IntentionalitySuperIndex::CannedData`，命名空间位于 Q_A 命名空间内。

***

典型用法为将元素结构的首位置与类型编号比较，以判定该元素的结构类型：

```C++
if (GetEleOrder(TestElement, 0) == IntentionalitySuperIndex::CannedData)
{
	// TestElement 为预制数据结构
}
```

通过宏 GetEleOrder 读取元素结构的首位置（序号 0），与本命名空间给出的类型编号比对，相等即表示该元素属于对应的系统内置结构。

***

本命名空间是旧版 Intentionality_SuperIndex_Old 的现行替代，偏移基准由 0xffff 提升为 0xffff + 1（即 0x10000），编号经重新规划且不再连续，两版编号不可混用，旧版编号见 [Intentionality_SuperIndex_Old](Intentionality_SuperIndex_Old.md)。本命名空间仅提供编号常量，不涉及内存管理。

***

## 内核知识库实测对象对照（KRS_Base）

以下数据来自内核启动后 `IntentionalitySuperIndexManager` 的实测遍历（`intentionality_show`）及对 `KRS/KRS_Base/<超索引>.txt` 持久化文件的直接解析。持久化格式为 `PutElementToFstream` 序列化：`u32 元素数`（有序对个数）+ 每对 `{超索引元素, 信息元素}`；单级超索引序列化为 `ff <偏移+1>` 两字节（如 `ff 05` = ShowStream）。

对象分两类：

- **类型对象**：对象自身超索引恰为 `ISIOffset + 类型编号`，作为该意向性类型的元对象存在（如 65540 即 ShowStream 类型对象）。
- **实例对象**：由管理器动态分配超索引，承载具体知识（如系统内核启动解决方案及其各部件）。

| 超索引 | 偏移 | 对应常量 | ShowStream | 状态 | 对象内其他槽（载荷字节数） |
| --- | --- | --- | --- | --- | --- |
| 65536 | 0 | ISIMI | 默认意向性知识库管理者 | 已分配 | CannedData[10B] |
| 65537 | 1 | One_SuperIndex | 默认意向性管理者第一存储页 | 已分配 | CannedData[70B] |
| 65538 | 2 | CannedData | 包含信息 | 已分配 | — |
| 65539 | 3 | SIIDI | 默认意向性管理者字典 | 已分配 | CannedData[64B] |
| 65540 | 4 | ShowStream | CMD描述信息展示 | 已分配 | — |
| 65541 | 5 | QAFMSMI | 问答流图结构映射信息流 | 已分配 | — |
| 65542 | 6 | QAFMSNSI | 问答流图结构节点状态信息流 | 已分配 | — |
| 65543 | 7 | QAFMSILI | 问答流图结构内连接信息流 | 已分配 | — |
| 65544 | 8 | QAFMSDI | 问答流图结构节点域信息流 | 已分配 | — |
| 65545 | 9 | SBRQAFM | 解决方案替换前问答流图 | 已分配 | — |
| 65546 | 10 | SARQAFM | 解决方案替换后问答流图 | 已分配 | — |
| 65547 | 11 | SRPI | 解决方案前置问答流图参数信息 | 已分配 | — |
| 65548 | 12 | FileAddress | 文件地址 | 已分配 | — |
| 65549 | 13 | SLIPI | 解决方案注册参数信息 | 已分配 | — |
| 65550 | 14 | — | 解决方案注销参数信息 | 仅磁盘 | — |
| 65551 | 15 | SRCI | 解决方案前置问答流图语境信息 | 已分配 | — |
| 65552 | 16 | — | 解决方案后置问答流图语境信息 | 仅磁盘 | — |
| 65553 | 17 | — | 系统内核启动解决方案信息管理 | 已分配 | SBRQAFM SARQAFM SRPI SLIPI SRCI LanguageFile SLOPI E_Belong_S ParameterFile（各持 2B 超索引引用） |
| 65554 | 18 | — | 解决方案后置问答流图参数信息 | 仅磁盘 | — |
| 65555 | 19 | LanguageFile | 解决方案语言语言文件 | 仅磁盘 | — |
| 65556 | 20 | — | 系统内核启动解决方案前置问答流图参数信息 | 已分配 | CannedData[0B] E_Belong_S |
| 65557 | 21 | CoreKRSDExecuteInformation | 系统内核知识库启动信息 | 已分配 | — |
| 65558 | 22 | CoreKRSDictionaries | 系统内核用知识库意向性字典加载信息 | 已分配 | CannedData[16B] |
| 65559 | 23 | — | 系统内核启动解决方案后置问答流图参数信息 | 已分配 | CannedData[168B] E_Belong_S |
| 65560 | 24 | — | 系统内核启动解决方案注销参数信息 | 已分配 | CannedData[4B] E_Belong_S |
| 65561 | 25 | SLOPI | 解决方案注销参数信息 | 已分配 | — |
| 65562 | 26 | — | 系统内核启动解决方案后置问答流图内连接信息 | 已分配 | CannedData[80B] E_Belong_S |
| 65563 | 27 | — | 系统内核启动解决方案后置问答流图状态信息 | 已分配 | CannedData[16B] E_Belong_S |
| 65564 | 28 | — | 系统内核启动解决方案前置问答流图内连接信息 | 已分配 | CannedData[0B] E_Belong_S |
| 65565 | 29 | — | 系统内核启动解决方案前置问答流图状态信息 | 已分配 | CannedData[0B] E_Belong_S |
| 65566 | 30 | — | 系统内核启动解决方案后置问答流图语境 | 已分配 | CannedData[0B] E_Belong_S |
| 65567 | 31 | — | 系统内核解决方案自举构建初始化解决方案注销参数 | 仅磁盘 | CannedData[0B] E_Belong_S |
| 65568 | 32 | — | 系统内核解决方案自举构建初始化解决方案后置问答流图参数 | 仅磁盘 | CannedData[0B] E_Belong_S |
| 65569 | 33 | — | 系统内核启动解决方案后置问答流图 | 已分配 | QAFMSMI QAFMSNSI QAFMSILI QAFMSDI E_Belong_S |
| 65570 | 34 | SDMS | 解决方案字典管理信息集合 | 已分配 | — |
| 65571 | 35 | SolutionSet | 解决方案集合 | 已分配 | — |
| 65572 | 36 | SDS | 解决方案信息字典信息集合 | 已分配 | — |
| 65573 | 37 | — | 系统内核解决方案字典管理信息 | 已分配 | CannedData[22B] E_Belong_S |
| 65574 | 38 | E_Belong_S | 元素属于集合 | 已分配 | — |
| 65575 | 39 | SolutionInformationManager | 系统内核解决方案信息字典信息 | 已分配 | CannedData[10B] E_Belong_S |
| 65576 | 40 | — | 系统内核启动解决方案 | 已分配 | E_Belong_S SolutionInformationManager |
| 65577 | 41 | （SLEMMapInformation 同编号） | 系统内核知识库动态链接库信息 | 已分配 | — |
| 65578 | 42 | — | 解决方案语言表达信息管理 | 已分配 | — |
| 65579 | 43 | — | 解决方案语言表达问答流图集合 | 已分配 | — |
| 65580 | 44 | ParameterFile | 解决方案语言参数文件 | 已分配 | — |
| 65581 | 45 | — | 系统内核启动解决方案前置问答流图 | 已分配 | QAFMSMI QAFMSNSI QAFMSILI QAFMSDI E_Belong_S |
| 65582 | 46 | — | 系统内核启动解决方案前置问答流图参数 | 已分配 | CannedData[46B] E_Belong_S |
| 65583 | 47 | — | 系统内核启动解决方案注册参数 | 已分配 | CannedData[4B] E_Belong_S |
| 65584 | 48 | — | 系统内核启动解决方案前置问答流图语境 | 已分配 | CannedData[21B] E_Belong_S |
| 65585 | 49 | — | 系统内核启动解决方案前置问答流图映射信息 | 已分配 | CannedData[4B] E_Belong_S |
| 65586 | 50 | — | 系统内核启动解决方案后置问答流图映射信息 | 已分配 | CannedData[88B] E_Belong_S |
| 65587 | 51 | — | 系统内核启动解决方案脚本文件 | 已分配 | FileAddress[50B] |
| 65588 | 52 | — | 系统内核启动解决方案参数表文件 | 已分配 | FileAddress[49B] |
| 65589 | 53 | — | 文件夹地址 | 仅磁盘 | — |
| 65590 | 54 | — | 系统内核用知识库字典意向性对象相对地址 | 仅磁盘 | — |

**说明：**

- 「已分配」= 对象超索引在管理器中登记且 `ReadElementEnvironmentSearcher` 可读出对象；「仅磁盘」= `KRS/KRS_Base/<超索引>.txt` 文件存在且含有效 ShowStream，但其超索引未在管理器中登记（空闲或被挤出），共 8 个：65550、65552、65554、65555、65567、65568、65589、65590。
- 偏移 38 的槽标签记为 E_Belong_S：解决方案类对象中的该槽存放其所属集合的超索引。
- CoreKRSDDllAddress = 55 是槽标签常量，无对应 KRS 对象；仅在交互式"新增 CoreKRS 字典条目"（`LoginCoreKRSDictionariesCMDFunction` 的 New 分支）时给条目对象添加 DLL 地址槽，槽值指向其动态链接库信息对象 65577。当前 KRS_Base 启动数据不包含该槽。
- 65553 是「系统内核启动解决方案」的解决方案信息管理对象，实测槽位引用：SBRQAFM→65581（前置问答流图）、SARQAFM→65569（后置问答流图）、SRPI→65582、SLIPI→65583、SRCI→65584、LanguageFile→65587、SLOPI→65560、ParameterFile→65588、E_Belong_S→65575。
- 65576「系统内核启动解决方案」实测槽位引用：SolutionInformationManager→65553、E_Belong_S→65571（解决方案集合）；其对象结构即启动解决方案的顶层档案。
- 65587/65588 的 FileAddress 槽存放相对路径流：65587→`../../KRS/Data/KRS_Solution/SolutionBootstrap.lan`（脚本文件），65588→`../../KRS/Data/KRS_Solution/SolutionBootstrap.pi`（参数表文件）。
