# -*- coding: utf-8 -*-
"""为全仓每一个知识库构建并持久化权威「自身范畴认识」（CategoryInfo / 范畴信息）意向性对象。

设计要点：
1. 融合「九大范畴域精确职责画像」+「磁盘/运行期真实对象类型、质性、概念样本」+
   「权威归属 0x27 解决方案与导出 C++ Map 原语」+「ConnInfo 真实依赖委派映射」，
   为全部已挂载知识库（含系统内核知识库 entry=2、Math_KRS 及新增范畴服务双库）生成专属范畴定义；
2. 零拓扑污染：所有范畴槽质性统一采用 KRS_Base 范畴元质性，质料采用 UTF-8 结构化文本/JSON 与布尔值，
   不向业务库注入伪跨库超索引引用；
3. 历史多区间合并库无损修复：启动前可选离线修复 Math_KRS 等库 merged.txt 中 SIIDI (Offset+3) 的
   分段空洞为单闭区间 [Offset, MaxSI]，确保 CoreKRSBuildMergedRecords 零丢失（LOST == 0）持久化。

用法：
  python -X utf8 tools/kb_category_fill.py --fix-isid-offline   # 守护进程未启动时修复多段 ISID 空洞
  python -X utf8 tools/kb_category_fill.py --apply              # 在独占 daemon 下写入全部知识库 CategoryInfo 并落盘
"""
import collections
import contextlib
import io
import json
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
KRS_DIR = os.path.join(ROOT, 'KRS')
sys.path.insert(0, HERE)

import kb_depend_audit as kda
import krs_merged_edit as kme

Q_OF_TYPE, Q_STABLE_ID, Q_DISPLAY_ZH, Q_DOC = 786462, 786463, 786464, 786466

# 各知识库公开导出/直连归属的 C++ Map 原语权威映射表
EXPORTED_MAPS_BY_DIR = {
    'KRS_Base': [
        'CopyElement', 'NewOrderedPair', 'PutPairFirstElement',
        'PutPairSecoundElement', 'CopyElementOrder', 'UIntSuccessor',
    ],
    'Bootstrap_KRS': [
        'BootstrapPostInspireQuestion', 'BootstrapInspireTask', 'BootstrapPostIf',
        'BootstrapWaitInspireDrain', 'BootstrapSetBool', 'BootstrapClearBool',
        'BootstrapSemTryAcquire', 'BootstrapSemRelease', 'BootstrapCatchInspire',
        'BootstrapConstructSolution', 'BootstrapBuildKeyedSolution',
        'BootstrapSetEngineExit', 'BootstrapAttachInspireSolutions',
        'BootstrapSFLoadParameters', 'BootstrapFillInspireContext',
    ],
    'Constant_KRS': [
        'ConstantLoginString', 'ConstantLoginUInt', 'ConstantLoginSuperIndex',
        'ConstantLoginBool', 'ConstantLoginEmpty', 'ConstantLogin8Bit',
    ],
    'Service_KRS': [
        'ServicePack', 'ServiceEncode', 'ServiceDecode', 'ServiceRequestNext',
        'ServiceRespond', 'ServiceField', 'ServiceOrderItem', 'ServiceOrderItemKeep',
        'ServiceFieldEq', 'ServiceResponseMake', 'ServiceOr', 'ServiceNot', 'ServiceAnd',
        'ServiceKBaseList', 'ServiceKBaseObjects', 'ServiceKBaseObject',
        'ServiceInspectContexts', 'ServiceInspectQFlow', 'ServiceInspectQFlowGuarded',
        'ServiceInspectMachine', 'ServiceRouteLoad', 'ServiceRouteFilter',
        'ServiceRouteMatch', 'ServiceRouteDomain', 'ServiceGateBusy', 'ServiceGateMark',
        'ServiceFormSubmit', 'ServiceFormReceipt', 'ServiceUIntStr', 'ServiceFieldSeq',
        'KBOpFindLibrary', 'KBOpFindObject', 'KBOpFetch', 'UiDataFetch',
    ],
    'Context_KRS': [
        'ContextApply', 'ContextEnsure', 'ContextLogout', 'ContextNew',
        'ContextSelect', 'ContextAssign', 'ContextInherit', 'ContextAssignUnset',
    ],
    'Workshop_KRS': [
        'WorkshopGuard', 'WorkshopObjectLogin', 'WorkshopObjectPut', 'WorkshopObjectLogout',
        'WorkshopPersist', 'WorkshopISMDrop', 'WorkshopKRSCreate', 'WorkshopSolutionCompile',
        'WorkshopSolutionArchive', 'WorkshopRouteRegister', 'WorkshopDebugOutput',
        'WorkshopDebugTail', 'WorkshopVersion',
    ],
    'Assist_KRS': ['AssistKBOpCall'],
    'Filter_KRS': ['FilterApplyAllowLoad'],
    'Math_KRS': [
        'UIntAdd', 'UIntSub', 'UIntMul', 'UIntDiv', 'UIntMod', 'UIntPow',
        'TwoIntAdd', 'TwoIntSub', 'TwoIntMul', 'TwoIntDiv', 'IntMod', 'IntPow',
        'DoubleAdd', 'DoubleSub', 'DoubleMul', 'DoubleDiv', 'DoublePow', 'DoubleMod',
        'BoolAnd', 'BoolOr', 'BoolNot',
    ],
    'Calc_KRS': [
        'CalcParseExpr', 'CalcPostKeyedTask', 'CalcPostKeyedIf',
        'UIntFromStream', 'IntFromStream', 'DoubleFromStream',
        'CalcUIntStr', 'CalcIntStr', 'IntIsZero', 'CalcWaitItem',
    ],
    'Calc_Service_KRS': ['ServiceFormSubmit', 'ServiceFormReceipt'],
    'ImGuiCore_KRS': [
        'ImGuiInit', 'ImGuiDestroy', 'ImGuiIsValid', 'ImGuiNewFrame', 'ImGuiRender',
        'ImGuiFrameStats', 'ImGuiBegin', 'ImGuiEnd', 'ImGuiText', 'ImGuiButton',
        'ImGuiInputText', 'ImGuiCheckbox', 'ImGuiSliderInt', 'ImGuiSliderFloat',
        'ImGuiTable', 'ImGuiTree', 'ImGuiDrawLine', 'ImGuiInjectClick',
    ],
    'ImGuiWidget_KRS': ['WidgetEncodeCmd', 'WidgetDecodeCmd', 'ImGuiWidgetVersion'],
    'ImGuiTheme_KRS': ['ThemePresetApply', 'ThemeColorLookup', 'ImGuiThemeVersion'],
    'ZeroPollingRun_KRS': [
        'ZeroPollingAttachHost', 'SubZpdCreate', 'SubZpdStart', 'SubZpdStop',
        'SubZpdStep', 'SubZpdDestroy', 'SubZpdIsValid', 'SubZpdShareContext',
        'SubZpdMountKRS', 'SubZpdListContexts', 'SubZpdPrivateMap',
        'SubZpdStatus', 'SubZpdMetric', 'SubZpdList', 'ZeroPollingRunVersion',
    ],
    'SubAgent_KRS': [
        'SubAgentAttachHost', 'SubAgentRegister', 'SubAgentUnregister',
        'SubAgentStart', 'SubAgentStop', 'SubAgentPost', 'SubAgentBroadcast',
        'SubAgentTake', 'SubAgentHeartbeat', 'SubAgentList', 'SubAgentVersion',
    ],
    'Monitor_KRS': [
        'MonitorAttachProvider', 'MonitorSetPlan', 'MonitorGetPlan',
        'MonitorSetSelect', 'MonitorGetSelect', 'MonitorSample',
        'MonitorEvaluate', 'MonitorReport', 'MonitorStatus', 'MonitorReset', 'MonitorVersion',
    ],
    'UiFrame_KRS': [
        'UiFrameIde', 'UiFrameFromSpec', 'UiFrameFromTable', 'UiFrameValidate',
        'UiFrameFlatten', 'UiFrameFind', 'UiFrameInspire', 'UiFrameVersion',
    ],
    'UiRender_KRS': [
        'UiRenderTree', 'UiRenderStatus', 'UiRenderCommands',
        'UiRenderClearCmds', 'UiRenderItemRect', 'UiRenderVersion',
    ],
    'QuestionFlowMaintain_KRS': ['ServiceQuestionFlowMaintain'],
    'CategoryService_KRS': [
        'CategoryProbe', 'CategoryBoundaryCheck', 'CategorySync', 'CategoryAudit',
    ],
    'KBEntry_KRS': [
        'KBEntryReloadCatalog', 'KBEntryQueryRecord', 'KBEntryUpsertState',
        'KBEntryTryLock', 'KBEntryUnlock', 'KBEntryAllocContext',
        'KBEntryLoadIntentionality', 'KBEntryLoadPluginDll',
        'KBEntryRegisterSolutions', 'KBEntryUnregisterSolutions',
        'KBEntryUnloadPluginDll', 'KBEntryReleaseContext',
    ],
    'KBLoadFlow_KRS': [
        'KBLoadFlowEvalCandidate', 'KBTargetSpecifyResolve',
        'KBLifecycleQueuePush', 'KBLifecycleQueuePoll',
    ],
    'KBDepend_KRS': [
        'KBDependBuildTopoPlan', 'KBDependPlanNext',
        'KBDependCheckReverseRefs', 'KBDependReleasePlan',
        'KBDependDrainMidPrereqs',
    ],
    'KBComm_KRS': [
        'KBCommPackVerify', 'KBGitPing', 'KBGitTransferRoster',
        'KBGitTransferSingleKB', 'KBServerPing',
        'KBServerTransferRoster', 'KBServerTransferSingleKB',
    ],
    'KBSync_KRS': [
        'KBSyncEvalPrimaryRoute', 'KBSyncEvalInvertedRoute',
        'KBSyncAtomicCommitKB', 'KBSyncCommitRoster',
    ],
    'KBVersion_KRS': [
        'KBVersionCompareTarget', 'KBVersionNextInstalled', 'KBVersionSyncLocalStamp',
    ],
    'KBPublish_KRS': [
        'KBPublishValidateLocal', 'KBPublishAllocOrBumpAnchor', 'KBPublishExportToRegistry',
    ],
    'KBUnloadFlow_KRS': [
        'KBUnloadFlowEvalCandidate', 'KBUnloadFirstDependent',
        'KBUnloadDrainRemainingDeps',
    ],
    'Calc_Debug_KRS': ['CalcDebugSim'],
    'Math_Debug_KRS': ['MathDebugSim'],
    'LogicSyllogism_Debug_KRS': ['LogicDebugSim'],
    'Paradigm_Debug_KRS': ['ParadigmDebugSim'],
    'SubAgent_Debug_KRS': ['SubAgentDebugSim'],
    'ImGui_Debug_KRS': ['ImGuiDebugSim'],
    'UiFrame_Debug_KRS': ['UiFrameDebugSim'],
    'Monitor_Debug_KRS': ['MonitorDebugSim'],
    'Context_Debug_KRS': ['ContextDebugSim'],
    'Filter_Debug_KRS': ['FilterDebugSim'],
    'Assist_Debug_KRS': ['AssistDebugSim'],
    'Workshop_Debug_KRS': ['WorkshopDebugSim'],
    'Service_Debug_KRS': ['ServiceDebugSim'],
    'ZeroPolling_Debug_KRS': ['ZeroPollingDebugSim'],
    'QuestionFlowMaintain_Debug_KRS': ['QfmDebugSim'],
    'Constant_Debug_KRS': ['ConstantDebugSim'],
    'CategoryService_Debug_KRS': ['CategoryDebugSim'],
    'KBEntry_Debug_KRS': ['KBEntryDebugSim'],
    'KBLoadFlow_Debug_KRS': ['KBLoadFlowDebugSim'],
    'KBDepend_Debug_KRS': ['KBDependDebugSim'],
    'KBComm_Debug_KRS': ['KBCommDebugSim'],
    'KBSync_Debug_KRS': ['KBSyncDebugSim'],
    'KBVersion_Debug_KRS': ['KBVersionDebugSim'],
    'KBPublish_Debug_KRS': ['KBPublishDebugSim'],
    'KBUnloadFlow_Debug_KRS': ['KBUnloadFlowDebugSim'],
}

# 认识论 25 库逐库精准专题定义
EPI_PROFILES = {
    'Epi_Schema_KRS': ('schema', '认识论顶层元模式（类型、质性、关系谓词与集合构造契约）', ['执行有副作用的系统 I/O', '具体流派个案文献裁决']),
    'Epi_Sources_KRS': ('sources', '中西方认识论经典原典、作者、年代与文献引证索引', ['形式算术求值', '运行时流图调度']),
    'Epi_Concepts_KRS': ('concepts', '知识、信念、真理、辩护、怀疑论等核心认识论基础概念定义', ['插件 DLL 原语执行', 'GUI 绘制']),
    'Epi_Arguments_KRS': ('arguments', '经典认识论论证结构（前提-推论-反例-盖梯尔问题等论证链）', ['数值计算', '文件交换协议']),
    'Epi_Questions_KRS': ('questions', '认识论核心问题域（知识可能性、界限、来源与辩护结构问题谱系）', ['底层内存分配', '窗口渲染']),
    'Epi_Rationalism_KRS': ('school_rationalism', '大陆唯理论传统（笛卡尔天赋观念、斯宾诺莎、莱布尼茨理性直观与演绎）', ['经验主义感官还原论断', '数值原语执行']),
    'Epi_Empiricism_KRS': ('school_empiricism', '英国经验论传统（洛克白板说、贝克莱、休谟印象与观念及归纳问题）', ['唯理论先天综合先验演绎', '系统守护进程控制']),
    'Epi_Kant_KRS': ('school_kant', '康德批判哲学与先验认识论（感性直观形式、知性十二范畴、先验统觉与物自体界限）', ['经验心理学生理测量', '插件原语调用']),
    'Epi_ChineseClassical_KRS': ('school_chinese', '中国古典认识论（墨家三表法、名实之辨、荀子解蔽、格物致知与知行合一）', ['西方形式三段论字节编码', '系统服务路由']),
    'Epi_Nyaya_KRS': ('school_nyaya', '印度正理派量论（现量、比量、譬喻量、圣言量四量与五支作法论式）', ['底层 EES 检索器生命周期控制']),
    'Epi_Buddhist_KRS': ('school_buddhist', '佛教因明与量论（陈那、法称现量与比量二分、自相与共相、三分说）', ['正理派实在论圣言量独立性', '系统线程调度']),
    'Epi_Knowledge_KRS': ('topic_knowledge', '知识三要素分析（JTB 定义、盖梯尔反例、第四条件与知识归赋语境）', ['算术表达式解析', '前端视图绘制']),
    'Epi_Justification_KRS': ('topic_justification', '认知辩护理论（基础主义、融贯主义、外在主义可靠论与德性认识论）', ['操作系统命令执行', '流图碎片压实']),
    'Epi_SourcesOfKnowing_KRS': ('topic_sources', '知识来源分类（知觉、记忆、内省、理性推理与证言认知机制）', ['C++ 动态库符号桥接']),
    'Epi_Naturalized_KRS': ('topic_naturalized', '自然化认识论（蒯因自然主义转向、认知科学与进化认识论接口）', ['纯先验第一哲学独断建构', '服务交换目录读写']),
    'Epi_CompareJustification_KRS': ('compare_justification', '跨传统认知辩护比较（融贯/基础主义与墨家三表、正理派及因明量果跨文化对照）', ['单一传统原典孤立存储', '算子执行']),
    'Epi_CompareSources_KRS': ('compare_sources', '跨传统知识来源比较（西方知觉/理性与印度现比量、中国闻见知行跨体系映射）', ['数值计算与界面交互']),
    'Epi_Explorer_KRS': ('explorer', '认识论知识图谱跨库导览、专题检索入口与比较路径组织', ['修改下层专库原始概念断言']),
    'Epi_IntentionalSchema_KRS': ('intentional_schema', '意向性认知理论元模式（意向行为、意向内容、指向对象、满足条件与适应方向质性）', ['具体算术或界面渲染执行']),
    'Epi_CognitiveActs_KRS': ('cognitive_acts', '认知与意向行为分类（判断、知觉、设想、怀疑、悬搁与反思行为结构）', ['底层线程/进程管理']),
    'Epi_EvidenceJudgment_KRS': ('evidence_judgment', '证据权重、似真度评估与认知判断形成规则', ['浮点硬件运算原语实现']),
    'Epi_BeliefRevision_KRS': ('belief_revision', '信念修正理论（AGM 扩展/收缩/修正公设、认知承诺与反例更新机制）', ['直接改写内核 65558 挂载字典']),
    'Epi_InquiryMethods_KRS': ('inquiry_methods', '意向性探究方法论（苏格拉底追问、假设演绎、溯因推理与概念澄清方案）', ['低层 TLV 二进制封包']),
    'Epi_InquiryCases_KRS': ('inquiry_cases', '认识论与意向性探究教学/验证案例库（跨流派问题拆解实例）', ['生产服务守护路由分发']),
    'Epi_CompareIntentionality_KRS': ('compare_intentionality', '中西印意向性与心物指向比较（布伦塔诺/胡塞尔意向性与唯识见相二分、名实指向对照）', ['底层引擎轮询调度']),
}

DOC_PROFILES = {
    'DocManage_KRS': ('doc_manage', '平台文档总索引、知识库分类导航与跨册检索总控导览', ['直接替代代码实现或内核运行期字典']),
    'DocKernel_KRS': ('doc_kernel', 'C++ 内核 15 个基础工程模块与 800+ 函数/结构体/映射接口规范镜像对象库', ['运行期动态状态存储', '业务推理执行']),
    'DocManual_KRS': ('doc_manual', 'Q_A 脚本语言手册（.lan/.pi 语法）、前端工作台操作指南与工具链使用手册对象库', ['直接编译执行脚本源码']),
    'DocNotes_KRS': ('doc_notes', '非公理演绎问答理论、意向性网络哲学基础与 Obsidian 概念图谱笔记对象库', ['底层插件 DLL 符号导出']),
    'DocApp_KRS': ('doc_app', '前端 Web 控制台、REST/TLV 适配接口与内置工作台插件说明对象库', ['C++ 内核内存管理']),
    'DocProject_KRS': ('doc_project', '专题知识库群架构设计方案、分离标准规程与阶段性工程报告对象库', ['实时监控采样与流图压实']),
    'DocEntries_KRS': ('doc_entries', '全平台文档快速入口词条与高频检索锚点目录库', ['大体量正文镜像冗余存储']),
}

SPECIFIC_PROFILES = {
    'KRS_Base': (
        'dom.kernel', 'core_root',
        '系统内核根知识库：定义全仓基础意向性自举结构（ISIMI/SIIDI/CannedData/ShowStream）、知识库注册表（65558）及跨库通用元词表（ConnInfo 依赖质性与 CategoryInfo 范畴元质性），并提供基础 ESM 元素与序列操作原语。',
        ['具体业务领域知识推理', '前端页面渲染', '特定专题调试桩模拟'],
    ),
    'MaterialType_KRS': (
        'dom.kernel', 'material_type',
        '质料类型基础库：定义意向性对象序偶质料槽的数据编码分类（字节流、无符号整型、布尔、超索引引用等）与类型自检契约。',
        ['复杂业务方案编排', '网络/文件交换服务', '界面控件布局'],
    ),
    'Constant_KRS': (
        'dom.kernel', 'constant_seed',
        '常量知识库：提供 String/UInt/SuperIndex/Bool/Empty/8Bit 六种基础字面量向目标语境（SubEES）幂等播种的最小完备原语集。',
        ['算术逻辑求值', '复杂流程控制（交由调用方 .lan 脚本组合）'],
    ),
    'Bootstrap_KRS': (
        'dom.engine', 'bootstrap_pipeline',
        '自举构建知识库：管辖启发性挂起问题捕获（BootstrapCatchInspire）、候选匹配、构建期参数/语境装配及 SolutionReplace 四边界子图物理替换流水线。',
        ['具体学科领域问题求解', '非自举业务库直接裸调底层投递算子（业务库须通过图 2 Untractable 启发节点接入）'],
    ),
    'Context_KRS': (
        'dom.engine', 'context_lifecycle',
        '语境知识库：管辖运行期 SubEES 语境动态申请/固定确保/注销（Apply/Ensure/Logout）以及解法参数语境字典（SLCD）的父任务继承与默认指派。',
        ['业务数值运算', '跨进程文件交换协议解析'],
    ),
    'Filter_KRS': (
        'dom.engine', 'branch_filter',
        '筛选辅助知识库：管辖同一父任务命中多候选方案时的分支可判定筛选与 AllowLoad 门控放行规则。',
        ['子图替换构建本身（委派 Bootstrap_KRS）', '具体领域数值或文本加工'],
    ),
    'ZeroPolling_KRS': (
        'dom.engine', 'zeropolling_model',
        '零轮询机概念知识库：定义 KRSPollingDrivenZero 问答流图驱动引擎的四相位状态迁移模型、链结构与并发不变量概念体系。',
        ['子零轮询机线程句柄实例管理（归属 ZeroPollingRun_KRS）', '具体业务插件渲染'],
    ),
    'ZeroPollingRun_KRS': (
        'dom.engine', 'zeropolling_runtime',
        '零轮询机运行知识库：提供受主智能体管控的子零轮询机（SubZpd）创建、启停、单步驱动、双通道语境共享/独立挂载及运行态指标查询原语与编排方案。',
        ['子智能体身份注册与业务信箱协议（归属 SubAgent_KRS）', '前端 HTTP 服务适配'],
    ),
    'QuestionFlowMaintain_KRS': (
        'dom.engine', 'qflow_compaction',
        '问答流图维护知识库：负责零轮询机运行期已完成节点的悬停后推、碎片压实回收（ServiceQuestionFlowMaintain）与高水位治理方案。',
        ['业务子任务逻辑推理', '知识库磁盘合并存储（归属 Workshop_KRS/内核存储层）'],
    ),
    'Form_KRS': (
        'dom.formal', 'formal_structure',
        '形式知识库：定义抽象形式符号、语法结构与形式化表达规范，作为逻辑与数学知识库的概念底座。',
        ['有副作用的运行时系统调用', 'GUI 窗口绘制'],
    ),
    'SetTheory_KRS': (
        'dom.formal', 'set_theory',
        '集合论知识库：承载基础集合论公理、元素归属、子集包含、并交差补、笛卡尔积、序偶、等价关系与映射集合概念体系。',
        ['外部文件 I/O', '界面交互事件处理'],
    ),
    'MiscSetTheory_KRS': (
        'dom.formal', 'misc_set_theory',
        '杂项集合论知识库：承载扩展集合构造、基数/序数性质、归纳结构与特殊集合族补充概念。',
        ['系统服务路由分发', '前端表单交互'],
    ),
    'MathInit_KRS': (
        'dom.formal', 'math_init',
        '数学初始化知识库：负责算术类型基础常量、数值语境预热与基础算术自检初始化方案。',
        ['复杂交互式表达式解析表单（归属 Calc_KRS / Calc_Service_KRS）'],
    ),
    'Math_KRS': (
        'dom.formal', 'math_arithmetic',
        '数学知识库：提供 UInt/Int/Double 四则、取模、幂运算及 BoolAnd/BoolOr/BoolNot 布尔代数原语与基础数学运算解决方案。',
        ['前后端交互表单回执拼装（归属 Calc_Service_KRS）', '自然语言哲学文本考据'],
    ),
    'Calc_KRS': (
        'dom.formal', 'calculator_core',
        '计算器核心知识库：负责算术表达式词法解析（CalcParseExpr）、按运算符分支任务拆分（加减乘除模幂及除零守卫）与字符串数值互转方案。',
        ['前后端服务通道监听（委派 Service_KRS / Calc_Service_KRS）'],
    ),
    'Calc_Service_KRS': (
        'dom.formal', 'calculator_service',
        '计算器前后端服务知识库：衔接前端计算表单请求、调用 Calc_KRS 表达式求值并经 ServiceFormSubmit/Receipt 输出结果或错误回执。',
        ['底层算术算子实现（委派 Math_KRS）', '通用知识库增删改管理'],
    ),
    'Logic_Term_KRS': (
        'dom.formal', 'logic_term',
        '词项逻辑知识库：定义主项、谓项、中项、周延性、外延与内涵等传统词项逻辑基础概念与槽结构。',
        ['完整三段论格与式有效性判定（归属 Logic_Syllogism_KRS）'],
    ),
    'Logic_Categorical_KRS': (
        'dom.formal', 'logic_categorical',
        '直言命题逻辑知识库：定义全称肯定(A)、全称否定(E)、特称肯定(I)、特称否定(O)四类直言命题编码、质与量及对当方阵关系。',
        ['多前提三段论规则汇总推理（归属 Logic_Syllogism_KRS）'],
    ),
    'Logic_Syllogism_KRS': (
        'dom.formal', 'logic_syllogism',
        '三段论逻辑知识库：负责定言三段论四格与式解码（SyllogismDecode）及两阶段六条三段论形式有效性规则判定解决方案（SyllogismStage1/Stage2）。',
        ['企业管理业务范式调度与前端案例展示（归属 Paradigm_*_KRS）'],
    ),
    'Logic_Deduction_KRS': (
        'dom.formal', 'logic_deduction',
        '演绎推理知识库：承载一般形式演绎有效性与保真性准则、推理规则抽象及三段论向通用演绎体系的衔接概念。',
        ['经验归纳概率统计', '底层文件交换 I/O'],
    ),
    'Service_KRS': (
        'dom.service', 'exchange_protocol',
        '服务知识库：管辖前后端文件交换目录协议、TLV 类型包编解码（ServicePack/Encode/Decode）、内核对象/流图/机件状态检视（ServiceKBase*/Inspect*）与服务路由循环。',
        ['具体学科计算或逻辑规则判定', '未经工作坊门控的裸磁盘覆写'],
    ),
    'Workshop_KRS': (
        'dom.service', 'workshop_toolchain',
        '工作坊知识库：管辖受控写门控（WorkshopGuard）、意向性对象增删改与持久化、新知识库脚手架创建、.lan/.pi 方案编译归档及调试输出尾流。',
        ['特定领域概念本体定义', '越过写门控直接变异内核只读根结构'],
    ),
    'Assist_KRS': (
        'dom.service', 'kb_assistant',
        '辅助知识库：提供面向无源码分发包场景的知识库运维编排、登记卸载、对象操作转发（AssistKBOp）与启发任务辅助投递方案。',
        ['替代范畴服务知识库做跨库服务界限裁决（归属 CategoryService_KRS）'],
    ),
    'CategoryService_KRS': (
        'dom.service', 'category_governance',
        '范畴服务知识库：定义平台九大范畴域分类本体与知识服务界限三值裁决模型，提供范畴实时内省（CategoryProbe）、界限裁决（CategoryBoundaryCheck）、范畴同步（CategorySync）与漂移审计（CategoryAudit）原语及维护解决方案。',
        ['越俎代庖执行其他知识库的具体领域算术/逻辑/渲染业务', '通过质料硬引用污染业务知识库既有依赖图'],
    ),
    'SubAgent_KRS': (
        'dom.agent_monitor', 'subagent_coordination',
        '子智能体知识库：基于子零轮询机载体提供子智能体身份能力登记、启停编排、点对点/广播信箱投递（SubAgentPost/Broadcast）、结果提取与心跳巡检服务。',
        ['子零轮询机底层线程与语境页表构造（委派 ZeroPollingRun_KRS）'],
    ),
    'Monitor_KRS': (
        'dom.agent_monitor', 'runtime_monitor',
        '监控知识库：提供宿主指标提供者挂接、采集计划与筛选规则配置、按需采样（MonitorSample）、阈值评估与增量告警报告生成服务。',
        ['在插件 DLL 内私自创建后台常驻线程', '直接强杀或修改被监控业务流图'],
    ),
    'ImGuiCore_KRS': (
        'dom.ui', 'imgui_core',
        'ImGui 核心知识库：提供即时模式 GUI 上下文生命周期、帧状态机、窗口/表格/树布局、基础交互控件、矢量画布绘制及无头测试输入注入共 54 个底层原语。',
        ['声明式界面 DSL 解析与业务启发任务拆分（归属 UiFrame_KRS）', '主题预设配色数据管理（归属 ImGuiTheme_KRS）'],
    ),
    'ImGuiWidget_KRS': (
        'dom.ui', 'imgui_widget_codec',
        'ImGui 控件知识库：提供与渲染后端解耦的二进制控件指令流编码与解码（WidgetEncodeCmd / WidgetDecodeCmd）代数原语。',
        ['直接持有 ImGui 渲染上下文或发起绘制帧'],
    ),
    'ImGuiTheme_KRS': (
        'dom.ui', 'imgui_theme',
        'ImGui 主题知识库：管理 Dark / Light / HighContrast 三套预设配色表与样式变量表的构造及按槽检索服务。',
        ['控件事件处理与业务状态拉取'],
    ),
    'UiFrame_KRS': (
        'dom.ui', 'declarative_ui_frame',
        '界面框架知识库：提供零渲染耦合的声明式界面结构树构造（IDE 骨架/缩进 DSL/DSV 数据表转换）、结构校验、节点检索及向流图投递 ui/<Kind>/<Id> 启发交互问题与多分页工作台方案。',
        ['直接调用底层像素或 ImGui 绘制 API（统一委派 UiRender_KRS 解释渲染）'],
    ),
    'UiRender_KRS': (
        'dom.ui', 'ui_render_bridge',
        '界面渲染知识库：作为 UiFrame 声明树到 ImGuiCore 绘制原语的解释桥，负责整树遍历渲染、交互命令队列收集清空与控件屏幕矩形反查。',
        ['业务数据查询拼装', '静态链接 ImGui 本体（通过 UMS 按名回调解耦）'],
    ),
    'Paradigm_Core_KRS': (
        'dom.paradigm_doc', 'paradigm_ontology',
        '范式本体知识库：定义通用管理/推理范式的核心元概念、阶段契约、输入前提槽与结论输出槽规范。',
        ['具体三段论格与式真值计算（委派 Logic_Syllogism_KRS）', '具体案例表单展示（归属 Paradigm_SyllogismView_KRS）'],
    ),
    'Paradigm_Registry_KRS': (
        'dom.paradigm_doc', 'paradigm_registry',
        '范式登记知识库：负责可用范式条目的注册表维护、按领域/能力检索与候选范式元数据供给方案。',
        ['范式实例运行时派发执行（归属 Paradigm_Dispatch_KRS）'],
    ),
    'Paradigm_Dispatch_KRS': (
        'dom.paradigm_doc', 'paradigm_dispatch',
        '范式调度知识库：负责根据输入问题特征从范式登记表选择目标范式并拆解派发执行阶段的编排方案。',
        ['底层逻辑规则合法性证明（委派专业逻辑知识库）'],
    ),
    'Paradigm_Syllogism_KRS': (
        'dom.paradigm_doc', 'paradigm_syllogism',
        '范式三段论知识库：将通用范式框架特化到三段论推理场景，衔接范式前提绑定与 Logic_Syllogism_KRS 形式有效性检验方案。',
        ['原始算术运算', '底层服务文件交换'],
    ),
    'Paradigm_Conclusion_KRS': (
        'dom.paradigm_doc', 'paradigm_conclusion',
        '范式结论知识库：负责汇总范式推理阶段产出、生成有效结论陈述或违规诊断摘要（ParadigmConclusionDerive 等方案）。',
        ['前端窗口布局渲染'],
    ),
    'Paradigm_SyllogismCase_KRS': (
        'dom.paradigm_doc', 'paradigm_case',
        '范式三段论案例知识库：承载标准有效式（如 Barbara/Celarent/Darii/Ferio）与典型谬误反例的结构化案例拆解与批量核验方案。',
        ['通用算子导出或系统级语境销毁'],
    ),
    'Paradigm_SyllogismView_KRS': (
        'dom.paradigm_doc', 'paradigm_view',
        '范式三段论案例展示知识库：负责将范式三段论案例的前提、中项周延分析与结论校验结果组织为面向用户的展示回执与表单视图方案。',
        ['修改底层三段论形式公理'],
    ),
    'CaseFixture_KRS': (
        'dom.paradigm_doc', 'case_fixture',
        '测试样例知识库：提供跨领域可复现的基准测试靶标对象、期望断言夹具（CaseFixture* 方案）与结构化回归输入样本。',
        ['生产环境常驻服务循环控制'],
    ),
    'SandboxDebug_KRS': (
        'dom.debug', 'sandbox_harness',
        '沙盒调试知识库：把 13 个 sandbox.* 调试操作、8 个调试阶段、L1/L2/L3 三层故障归因及 SolutionReplace 子图替换检验链封装为可审计的一等意向性对象体系。',
        ['在非 --sandbox 正式生产守护进程中注入测试桩或篡改正式业务路由'],
    ),
    'KBEntry_KRS': (
        'dom.service', 'kb_entry_foundation',
        '条目维护知识库：维护外部持久化条目字典配置（kb_catalog.json）、运行期挂载态与防重互斥锁，提供单库四步原子挂载（分配语境、注入意向性网络、装载 DLL 桥接 UMS、注册自举解法）与三步逆序卸载执行方案，解耦动态库与内核 65558 登记表。',
        ['多库依赖拓扑递归排序（委派 KBDepend_KRS）', '远端网络拉取传输（委派 KBSync_KRS / KBComm_KRS）'],
    ),
    'KBLoadFlow_KRS': (
        'dom.service', 'kb_load_orchestration',
        '加载流程知识库：承载加卸载请求服务循环、人/AI 指明前置入口（KBTargetSpecify）以及针对单库实际加载问题（KBLoadExecute）的专属分支筛选解决方案，按字典状态精确分派本地装载或远端拉取。',
        ['底层 SubEES/DLL 物理装载实现（委派 KBEntry_KRS）', '依赖 DAG 拓扑展开（委派 KBDepend_KRS）'],
    ),
    'KBDepend_KRS': (
        'dom.service', 'kb_dependency_planner',
        '知识库依赖分析知识库：依据条目字典前置冗余依赖表执行有向图拓扑排序与环检测，将高层请求“加载 A”拆解为拓扑序“只加载 X”遍历链并提供已挂载幂等守卫。',
        ['亲自执行文件同步或 DLL 挂载（抛出单库实际加载任务交由 KBLoadFlow_KRS 捕获）'],
    ),
    'KBComm_KRS': (
        'dom.service', 'kb_comm_transport',
        '通信知识库：统一协议封包纠错与 SHA-256 完整性校验，分层封装 Git 通信族（单仓稀疏检出名单与单库）及知识库服务器通信族（探活 ping、传输与核验五步标准方案）。',
        ['主备通道优先级裁决与反转重试策略（委派 KBSync_KRS）', '直接向内核 EES 挂载语境'],
    ),
    'KBSync_KRS': (
        'dom.service', 'kb_localization_sync',
        '本地化/同步知识库：提供远端总名单获取与单库拉取主问题，通过首选路由筛选 1 与失败重试优先级反转筛选 2 协调 Git 与服务器双通道容错拉取，并执行暂存区原子落盘替换。',
        ['底层传输协议指令实现（委派 KBComm_KRS）', '落盘后直接绕过加载流程修改运行期语境（委派 KBLoadFlow_KRS）'],
    ),
    'KBVersion_KRS': (
        'dom.service', 'kb_version_control',
        '版本控制知识库：基于轻量级线性版本戳（rev + semver + manifestSha256）巡检比对本地与远端名单版本差异，编排冷更新拉取或已挂载库“安全卸载 -> 拉取 -> 重挂载”热更新闭环。',
        ['在内核问答流图内引入复杂多分支合并冲突树（复杂源码历史归属底层 Git 仓库）'],
    ),
    'KBPublish_KRS': (
        'dom.service', 'kb_publish_registry',
        '发布知识库：核验待发布知识库的范畴声明与合并存储完整性，为新库分配全局唯一锚定信息（anchorUid 与私域偏移段），为改动库推进线性修订号并导出至注册表仓库。',
        ['介入常规领域推理问答求解'],
    ),
    'KBUnloadFlow_KRS': (
        'dom.service', 'kb_unload_orchestration',
        '卸载流程知识库：独立管辖知识库卸载请求门控、逆依赖活跃引用安全检查（默认阻塞保护与可选逆拓扑级联卸载）以及 KBUnloadExecute 专属分支筛选方案，分派至条目维护库完成逆序安全卸载。',
        ['强制卸载内核静态种子库', '直接绕过逆依赖检查销毁正被上游库引用的语境'],
    ),
}


# 已知因多段 ISID 空洞导致 [MPS] skip-shrink 无法落盘的历史库（Bootstrap_KRS 虽两段但可正常落盘，不纳入）
ISID_FIX_TARGETS = ('Math_KRS',)


def fix_multi_segment_isid_offline():
    """离线无损修复 merged.txt 中 SIIDI (Offset+3) 含多段空洞的知识库（如 Math_KRS）。
    只将 Offset+3 的 CannedData (Offset+2) 区间表归并为单闭区间 [Offset, DiskMaxSI]，
    不删除、不改写任何业务对象记录，使内核挂载与 CoreKRSBuildMergedRecords 100% 覆盖既有记录。"""
    dirs = kda.parse_65558_dirs()
    fixed = 0
    for ent, dname in sorted(dirs.items()):
        if ent == 2 or not dname or dname not in ISID_FIX_TARGETS:
            continue
        mp = os.path.join(KRS_DIR, dname, 'merged.txt')
        if not os.path.isfile(mp):
            continue
        recs = kme.parse_records(open(mp, 'rb').read())
        if not recs:
            continue
        all_sis = [kme.si_to_uint(s) for s, _ in recs]
        # 同时纳入目录下散落 <SI>.txt 的最大 SI
        kb_path = os.path.join(KRS_DIR, dname)
        loose_files = [
            int(fn[:-4]) for fn in os.listdir(kb_path)
            if fn.endswith('.txt') and fn[:-4].isdigit() and int(fn[:-4]) >= 0x10000
        ]
        max_si = max(all_sis + loose_files)
        offset = min(all_sis) & 0xFFFF0000
        siidi = offset + 3
        canned_q = offset + 2

        new_recs = []
        changed = False
        for si_b, body in recs:
            si_u = kme.si_to_uint(si_b)
            if si_u != siidi:
                new_recs.append((si_b, body))
                continue
            elems = kda.split_elems(body)
            if not elems or len(elems[0]) != 4:
                new_recs.append((si_b, body))
                continue
            cnt = struct.unpack_from('<I', elems[0])[0]
            pairs = [(elems[1 + k], elems[2 + k]) for k in range(0, min(cnt * 2, len(elems) - 1), 2)]
            new_pairs = []
            for qb, mb in pairs:
                qu = kda.dec_si(qb)
                if qu == canned_q and len(mb) >= 4:
                    seg_cnt = struct.unpack_from('<I', mb, 0)[0]
                    st_b = kme.uint_to_si(offset)
                    en_b = kme.uint_to_si(max_si)
                    want_mb = (
                        struct.pack('<I', 1) +
                        struct.pack('<I', len(st_b)) + st_b +
                        struct.pack('<I', len(en_b)) + en_b
                    )
                    # 只修复真正的多段空洞（seg_cnt > 1）；单区间库保持原状，避免无谓改写
                    if seg_cnt > 1 and mb != want_mb:
                        print('[FIX-ISID] %-28s SI=%d intervals=%d -> 1 [0x%X..0x%X]'
                              % (dname, siidi, seg_cnt, offset, max_si))
                        mb = want_mb
                        changed = True
                new_pairs.append((qb, mb))
            if changed:
                buf_parts = [struct.pack('<I', 4), struct.pack('<I', len(new_pairs))]
                for qb, mb in new_pairs:
                    buf_parts.append(struct.pack('<I', len(qb)) + qb)
                    buf_parts.append(struct.pack('<I', len(mb)) + mb)
                body = b''.join(buf_parts)
            new_recs.append((si_b, body))

        if changed:
            # 同时把该库散落的 <SI>.txt 中尚未在 merged.txt 出现的记录一并无损并入 merged.txt，
            # 防止挂载只读 merged.txt 分支漏掉历史散落对象
            by_si = {kme.si_to_uint(s): (s, b) for s, b in new_recs}
            added_loose = 0
            for lsi in loose_files:
                if lsi not in by_si:
                    lbody = open(os.path.join(kb_path, '%d.txt' % lsi), 'rb').read()
                    if len(lbody) >= 8:
                        by_si[lsi] = (kme.uint_to_si(lsi), lbody)
                        added_loose += 1
            kme.write_records(mp, [by_si[k] for k in sorted(by_si)])
            print('[FIX-ISID] %-28s merged.txt updated (records=%d, folded_missing_loose=+%d)'
                  % (dname, len(by_si), added_loose))
            fixed += 1
    print('[FIX-ISID] Total KBs coalesced: %d' % fixed)
    return fixed


def inspect_disk_concepts(kb_dir):
    """直接从本库磁盘对象提取真实核心类型、核心质性与领域概念样本（绝不空造）。"""
    core_types, core_quals, concepts = [], [], []
    obj_cnt = 0
    min_si = None
    for si, pairs in kda.iter_disk_objects(kb_dir):
        if not si:
            continue
        obj_cnt += 1
        if min_si is None or si < min_si:
            min_si = si
        sid, zh, show = '', '', ''
        is_arch = False
        for q, m in pairs:
            if q is None:
                continue
            lo = q & 0xFFFF
            if lo in (0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E):
                is_arch = True
            elif q == Q_STABLE_ID:
                sid = kda.dec_text(m)
            elif q == Q_DISPLAY_ZH:
                zh = kda.dec_text(m)
            elif lo == 4:
                show = kda.dec_text(m)
        if is_arch:
            continue
        label = zh or show or sid
        if not label or label in ('ConnInfo', '连接信息', 'CategoryInfo', '范畴信息'):
            continue
        if any(k in label for k in ('知识库管理者', '第一存储页', 'CannedData', '意向性管理字典',
                                    '启动信息记录', '占用区间记录', '信息链记录', '结构对象')):
            continue
        if ':type:' in sid or label.endswith('类型'):
            if label not in core_types and len(core_types) < 8:
                core_types.append(label)
        elif ':q:' in sid or '质性' in label:
            if label not in core_quals and len(core_quals) < 8:
                core_quals.append(label)
        else:
            if label not in concepts and len(concepts) < 12:
                concepts.append(label)
    offset = (min_si & 0xFFFF0000) if min_si else (0x10000 if kb_dir == 'KRS_Base' else 0)
    return offset, obj_cnt, core_types, core_quals, concepts


def resolve_profile(kb_dir, kb_name, exported_maps, owned_sols):
    if kb_dir in SPECIFIC_PROFILES:
        dom_code, sub_role, in_scope, out_of_scope = SPECIFIC_PROFILES[kb_dir]
    elif kb_dir in EPI_PROFILES:
        sub_role, topic_desc, out_of_scope = EPI_PROFILES[kb_dir]
        dom_code = 'dom.epistemology'
        in_scope = '认识论与意向性理论专库（%s）：负责%s的结构化概念、命题关系与跨库引证检索服务。' % (kb_name, topic_desc)
    elif kb_dir in DOC_PROFILES:
        sub_role, doc_desc, out_of_scope = DOC_PROFILES[kb_dir]
        dom_code = 'dom.paradigm_doc'
        in_scope = '平台知识文档专库（%s）：负责%s。' % (kb_name, doc_desc)
    elif kb_dir.endswith('_Debug_KRS'):
        base_stem = kb_dir[:-len('_Debug_KRS')]
        dom_code = 'dom.debug'
        sub_role = 'domain_debug_' + base_stem.lower()
        sim_list = ', '.join(exported_maps) or '*DebugSim'
        in_scope = (
            '%s（专属调试知识库）：提供模拟原语 %s 与 *_DbgReplace 子图替换解决方案，'
            '配合沙盒调试知识库经 SolutionReplace 检验对应本体知识库父→子任务拆分与汇聚逻辑正确性。'
            % (kb_name, sim_list)
        )
        out_of_scope = [
            '严禁介入非 --sandbox 正式生产业务问答流图',
            '不替代被测本体知识库对外提供正式业务推理或领域概念权威定义',
        ]
    else:
        dom_code = 'dom.service'
        sub_role = kb_dir.lower()
        in_scope = '%s（%s）专属知识对象与解决方案服务。' % (kb_name, kb_dir)
        out_of_scope = ['跨范畴未声明的外部领域职责']

    if kb_dir.endswith('_Debug_KRS') or kb_dir == 'SandboxDebug_KRS':
        svc_mode = 'debug_sim'
    elif exported_maps and owned_sols:
        svc_mode = 'primitive+solution'
    elif exported_maps:
        svc_mode = 'primitive'
    elif owned_sols:
        svc_mode = 'solution'
    else:
        svc_mode = 'concept'

    domain_tag = '%s:%s:%s' % (dom_code, sub_role, svc_mode)
    return dom_code, sub_role, svc_mode, domain_tag, in_scope, out_of_scope


def compute_authoritative_solutions(libs):
    sm = kda.src_maps()
    valid_stems = set(sm.keys())
    sol_hits_by_stem = collections.defaultdict(list)
    for d in libs:
        kb_dir = d.get('dir') or ''
        if not kb_dir:
            continue
        hits = kda.disk_solution_hits(kb_dir, valid_stems)
        for st_low, via in hits.items():
            via_rank = 0 if via == 'archive' else 1
            sol_hits_by_stem[st_low].append((via_rank, kda.owner_lib_rank(kb_dir), kb_dir, d['entry']))
    owned_by_entry = collections.defaultdict(list)
    for st_low, cands in sorted(sol_hits_by_stem.items()):
        best = sorted(cands)[0]
        exact_stem = sm[st_low][0]
        owned_by_entry[best[3]].append(exact_stem)
    return owned_by_entry


def apply_all_categories():
    import epi

    # 先执行一次依赖审计并写回 ConnInfo，使全部 89 个库（含新增双库与 Math_KRS）的 ConnInfo 最新且准确
    print('[STEP 1] Refreshing ConnInfo & dependency truth across all mounted KBs...')
    import subprocess
    subprocess.check_call([sys.executable, '-X', 'utf8', os.path.join(HERE, 'kb_depend_audit.py'), '--apply'])

    dep_rows = json.load(open(os.path.join(HERE, '_kb_depend_result.json'), encoding='utf-8'))
    dep_by_entry = {int(r['entry']): r for r in dep_rows}
    dir_by_entry = {int(r['entry']): (r.get('dir') or '') for r in dep_rows}
    name_by_entry = {int(r['entry']): (r.get('lib') or '') for r in dep_rows}

    libs = kda.libs_and_dirs()
    for d in libs:
        d['entry'] = int(d['id'])
        dir_by_entry.setdefault(d['entry'], d.get('dir') or '')
        name_by_entry.setdefault(d['entry'], d.get('name') or '')

    owned_sols_by_entry = compute_authoritative_solutions(libs)

    print('[STEP 2] Building and registering CategoryInfo for %d mounted KBs...' % len(libs))
    ok_cnt = 0
    for d in sorted(libs, key=lambda x: (x['context'], x['entry'])):
        ent = int(d['entry'])
        ctx = int(d['context'])
        kb_dir = d.get('dir') or ('KRS_Base' if ent == 2 else '')
        kb_name = d.get('name') or kb_dir

        offset, disk_obj_cnt, core_types, core_quals, concepts = inspect_disk_concepts(kb_dir)
        exported_maps = list(EXPORTED_MAPS_BY_DIR.get(kb_dir, []))
        owned_sols = sorted(owned_sols_by_entry.get(ent, []))
        accepted_tasks = [s for s in owned_sols if not s.endswith('Source')]

        dom_code, sub_role, svc_mode, domain_tag, in_scope, out_of_scope = resolve_profile(
            kb_dir, kb_name, exported_maps, owned_sols
        )

        # 组装 delegatedTo：与本库 ConnInfo 依赖目标 + runtime depends 严格互证
        dep_info = dep_by_entry.get(ent, {})
        intent_targets = {int(k): int(v) for k, v in (dep_info.get('intentEntries') or {}).items()}
        script_targets = {int(k): int(v) for k, v in (dep_info.get('scriptEntries') or {}).items()}
        runtime_deps = [int(x) for x in (d.get('depends') or []) if int(x)]

        all_dep_entries = []
        for te in list(intent_targets.keys()) + list(script_targets.keys()) + runtime_deps:
            if te != ent and te in dir_by_entry and te not in all_dep_entries:
                all_dep_entries.append(te)

        delegated_to = {}
        for te in all_dep_entries:
            t_dir = dir_by_entry.get(te) or str(te)
            t_nm = name_by_entry.get(te) or t_dir
            reasons = []
            if te in intent_targets:
                reasons.append('意向性概念/类型引用(%d处)' % intent_targets[te])
            if te in script_targets:
                reasons.append('脚本子任务/映射协同(%d处)' % script_targets[te])
            if not reasons:
                reasons.append('挂载期声明协同依赖')
            delegated_to[t_dir] = '%s：%s' % (t_nm, '、'.join(reasons))

        concept_topics = list(dict.fromkeys([kb_name, kb_dir, sub_role] + core_types[:4] + concepts[:8]))

        scope_obj = {
            'kbDir': kb_dir,
            'kbName': kb_name,
            'entry': ent,
            'offsetHex': '0x%06X' % offset,
            'objectCount': disk_obj_cnt,
            'coreTypes': core_types[:6],
            'coreQualities': core_quals[:6],
            'summary': '%s管辖私域段 0x%06X，承载 %d 个意向性对象。' % (kb_name, offset, disk_obj_cnt),
        }
        services_obj = {
            'serviceMode': svc_mode,
            'exportedMaps': exported_maps,
            'ownedSolutions': owned_sols,
            'acceptedTasks': accepted_tasks,
            'conceptTopics': concept_topics,
        }
        boundary_obj = {
            'inScope': in_scope,
            'outOfScope': out_of_scope,
            'delegatedTo': delegated_to,
            'rejectRule': (
                '仅在 --sandbox 隔离调试引擎中响应子图替换请求；正式生产流图一律拒绝激活。'
                if dom_code == 'dom.debug'
                else '凡不命中本库导出原语、归档方案、受理任务键及概念主题，且不属于 delegatedTo 协同委派目标的请求，一律判定 OutOfScope(0) 拒绝越界代劳。'
            ),
        }
        doc_text = (
            '【自身范畴认识】%s（%s，范畴域 %s）：%s '
            '供给模式=%s，导出原语 %d 项，归档方案 %d 套，协同委派目标 %d 个。'
            % (kb_name, kb_dir, domain_tag, in_scope, svc_mode,
               len(exported_maps), len(owned_sols), len(delegated_to))
        )

        scope_json = json.dumps(scope_obj, ensure_ascii=False, separators=(',', ':'))
        services_json = json.dumps(services_obj, ensure_ascii=False, separators=(',', ':'))
        boundary_json = json.dumps(boundary_obj, ensure_ascii=False, separators=(',', ':'))

        with contextlib.redirect_stdout(io.StringIO()):
            ok_r, pay_r, err_r = epi.call('category.register', {
                'entry': ent,
                'domain': domain_tag,
                'conceptScope': scope_json,
                'providedServices': services_json,
                'boundaryPolicy': boundary_json,
                'doc': doc_text,
                'merge': (ent != 2),
            }, timeout=60, verbose=False)
        assert ok_r and isinstance(pay_r, dict) and pay_r.get('categorySI'), \
            'category.register failed for %s (entry=%d): %s (%s)' % (kb_dir, ent, err_r, pay_r)
        ok_cnt += 1
        print('  [%2d/%2d] %-32s entry=%-6d catSI=%-8d mode=%-18s maps=%-2d sols=%-2d deps=%d'
              % (ok_cnt, len(libs), kb_dir, ent, int(pay_r['categorySI']),
                 svc_mode, len(exported_maps), len(owned_sols), len(delegated_to)))

    # 实测：单库 category.register(merge) 后，个别库（Epi_Concepts / SubAgent / Monitor_Debug）
    # 磁盘记录仍停在中间态（只有名称槽），重启即回退为缺槽。全部写完后对每个非内核库再统一
    # kbase.merge 一轮，保证磁盘与内存一致（随后由 kb_category_verify.py --disk-only 复核）。
    remerged = 0
    for d in libs:
        ent = int(d['entry'])
        if ent == 2:
            continue
        with contextlib.redirect_stdout(io.StringIO()):
            ok_m, _, _ = epi.call('kbase.merge', {'entry': ent}, timeout=60, verbose=False)
        remerged += 1 if ok_m else 0
    print('[REMERGE] final kbase.merge pass: %d / %d' % (remerged, len(libs) - 1))

    # 全量跑一次在线 category.audit 验证 0 漂移
    with contextlib.redirect_stdout(io.StringIO()):
        ok_a, pay_a, err_a = epi.call('category.audit', {}, timeout=60, verbose=False)
    assert ok_a and isinstance(pay_a, dict), 'category.audit failed: %s' % err_a
    print('[AUDIT] total=%s passed=%s drifted=%s'
          % (pay_a.get('total'), pay_a.get('passed'), pay_a.get('drifted')))
    assert pay_a.get('drifted') == 0 and pay_a.get('passed') == len(libs), \
        'category.audit detected drift: %s' % json.dumps(
            [x for x in (pay_a.get('items') or []) if x.get('driftCode') != 0],
            ensure_ascii=False
        )

    # 输出快照供前端离线数据与校验脚本对照
    with contextlib.redirect_stdout(io.StringIO()):
        ok_all, pay_all, _ = epi.call('category.inspect', {'all': True}, timeout=60, verbose=False)
    if ok_all and isinstance(pay_all, dict):
        snap_out = os.path.join(HERE, 'kb_category_truth.json')
        pub_out = os.path.join(ROOT, '前端网页', 'app', 'server', 'data', 'kb_categories.json')
        payload_txt = json.dumps(pay_all, ensure_ascii=False, indent=1) + '\n'
        with open(snap_out, 'wb') as f:
            f.write(payload_txt.encode('utf-8'))
        os.makedirs(os.path.dirname(pub_out), exist_ok=True)
        with open(pub_out, 'wb') as f:
            f.write(payload_txt.encode('utf-8'))
        print('[SNAPSHOT] Wrote %s & %s' % (snap_out, pub_out))


def main():
    if '--fix-isid-offline' in sys.argv:
        fix_multi_segment_isid_offline()
        return 0
    if '--apply' in sys.argv:
        apply_all_categories()
        return 0
    print('Usage: python -X utf8 tools/kb_category_fill.py [--fix-isid-offline | --apply]')
    return 1


if __name__ == '__main__':
    sys.exit(main())
