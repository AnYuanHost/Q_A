# -*- coding: utf-8 -*-
"""生成并维护插件知识库、服务扩展与补缺核心映射的详细说明文档（Doc/MD/Lib_Introduce/）
以及前端静态映射索引（前端网页/app/server/static-maps.json）。

目标：
1. 保证所有公开导出的 C++ 插件 Map、服务层脚本原语、子图替换调试模拟原语（*DebugSim）
   以及解决方案实际引用的补缺内核原语（BoolAnd/BoolOr/BoolNot/DoublePow/DoubleMod/UIntSuccessor 等）
   均具备结构化 Markdown 文档；
2. 每篇文档显式给出：
   - 与 doc-index.js 严格兼容的 C++ `Map <Name>(&<DomSet>, &<RngSet>, <Fn>);` 定义；
   - 所属知识库、DLL 导出与引擎同模块转发通道（SvcPMapTable / SvcUmsFwdTable）；
   - 定义域（Domain）与值域（Range）逐槽结构契约；
   - 核心特点、所有权/可变性语义（|= / &= / 深拷贝 / 跨 DLL 堆归属）与边界容错行为；
   - 4 行标准 `.lan` 节点示例与配套 `.pi` 参数绑定示例；
3. 生成《知识库映射完备性与特点总览.md》，系统论述各功能知识库映射集的最小完备性与边界。
"""
import glob
import json
import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
LIB_INTRO = os.path.join(ROOT, 'Doc', 'MD', 'Lib_Introduce')
STATIC_MAPS_JSON = os.path.join(ROOT, '前端网页', 'app', 'server', 'static-maps.json')


def norm_doc_set(raw_set, is_range=False, min_slots=0):
    """将内部别名集合归一到 doc-index.js arityOk 可精确校验的标准集合名。"""
    if raw_set in ('TwoBoolPair', 'TwoUIntPair', 'TwoIntPair', 'DoublePair', 'DoublePairSet', 'OrderedPairSet'):
        return 'OrderedPairSet'
    if raw_set in ('UniversalSet', '') and not is_range and min_slots != 1:
        return 'ElementOrderSet'
    if raw_set in ('NullElementSet',) and not is_range and min_slots >= 1:
        return 'ElementOrderSet'
    return raw_set or ('NullElementSet' if is_range else 'ElementOrderSet')


# 逐库详细元数据与映射契约表：
# (map_name, dom_set, rng_set, fn_name, summary_zh, dom_slots, rng_desc, traits, lan_dom, lan_rng, pi_lines)
LIB_SPECS = [
    {
        'project': 'Constant_Base-Project',
        'module': 'Constant_Base',
        'kb': 'Constant_KRS（常量知识库，私域偏移 0x070000，入口 65618）',
        'dll': 'Constant_Base.dll（经 SvcPMapTable / SvcUmsFwdTable 同模块安全转发）',
        'completeness': (
            '覆盖 Q_A 元素体系全部 6 种基础字面量形态（String 字节流、UInt 无符号整型、'
            'SuperIndex 变长超索引、Bool 布尔值、Empty 空占位、8Bit 系统引用槽），'
            '构成向任意目标语境（SubEES）幂等注册常量的最小完备原语基；复杂复合常量均可通过这 6 条原语加 E_S_M 序构造组合表达，无需扩张冗余映射。'
        ),
        'maps': [
            ('ConstantLoginString', 'ElementOrderSet', 'UIntSet', 'ConstantLoginStringFunction',
             '向目标语境幂等登录并写入 UTF-8/字节流常量副本',
             '[0] CtxSI（SuperIndex：目标语境超索引）；[1] Key（Stream/SuperIndex：常量项键）；[2] Val（Stream：待写入字符串字节流）；[3] EES（ElementEnvironmentSearcher：总检索器，沙盒脚本亦可传 Engine）',
             'UIntSet（成功写入返回 1，参数不足或检索器无效返回 0）',
             '幂等覆盖写：若键未在目标 SubEES 登录，先执行 LoginElementEnvironmentSearcher + SortElementEnvironmentSearcher，再深拷贝字节流 Put 入槽；不会夺取调用方输入缓冲所有权，跨轮重复调用安全。',
             '( CtxSI ConstKeyS HelloS Engine )', 'LoginOk',
             ['CtxSI SuperIndex 65280 Unlimited Common', 'ConstKeyS String GreetingKey Unlimited Common',
              'HelloS String HelloQA Unlimited Common', 'Engine SuperIndex 2 Unlimited Common',
              'LoginOk UInt 101 Unlimited Login']),
            ('ConstantLoginUInt', 'ElementOrderSet', 'UIntSet', 'ConstantLoginUIntFunction',
             '向目标语境幂等登录并写入 32 位无符号整型（UInt）常量',
             '[0] CtxSI（SuperIndex：目标语境超索引）；[1] Key（项键元素）；[2] Val（UInt：4 字节无符号整数）；[3] EES/Engine（总检索器或零轮询机引擎）',
             'UIntSet（成功返回 1，失败返回 0）',
             'Service_Base 内置同构加速实现并同步导出于 Constant_Base.dll；支持直接传入 Engine 自动解包 KRSPDZ_EES，先探测后 Login+Sort+Put 独立 UInt 副本，避免共享常量缓冲在收尾阶段被二次释放。',
             '( CtxSI NumKeyS InitValU Engine )', 'LoginOk',
             ['CtxSI SuperIndex 65280 Unlimited Common', 'NumKeyS String LimitKey Unlimited Common',
              'InitValU UInt 42 Unlimited Common', 'Engine SuperIndex 2 Unlimited Common',
              'LoginOk UInt 101 Unlimited Login']),
            ('ConstantLoginSuperIndex', 'ElementOrderSet', 'UIntSet', 'ConstantLoginSuperIndexFunction',
             '向目标语境幂等登录并写入变长超索引（SuperIndex）常量',
             '[0] CtxSI（SuperIndex：目标语境超索引）；[1] Key（项键元素）；[2] Val（SuperIndex：1~4 字节变长超索引）；[3] EES（总环境检索器）',
             'UIntSet（成功返回 1，失败返回 0）',
             '专用于跨知识库对象引用或语境句柄的常量化落槽；注意 SuperIndex 为窄叶元素而非嵌套元素树，内部采用字节级独立拷贝而非树深拷贝，防止把超索引字节误解释为 Element* 导致访问违例。',
             '( CtxSI RefKeyS TargetSI EES )', 'LoginOk',
             ['CtxSI SuperIndex 65280 Unlimited Common', 'RefKeyS String TargetRef Unlimited Common',
              'TargetSI SuperIndex 65536 Unlimited Common', 'EES SuperIndex 1 Unlimited Common',
              'LoginOk UInt 101 Unlimited Login']),
            ('ConstantLoginBool', 'ElementOrderSet', 'UIntSet', 'ConstantLoginBoolFunction',
             '向目标语境幂等登录并写入布尔（Bool）常量',
             '[0] CtxSI（SuperIndex：目标语境超索引）；[1] Key（项键元素）；[2] Val（Bool：1 字节布尔元素）；[3] EES（总环境检索器）',
             'UIntSet（成功返回 1，失败返回 0）',
             '用于条件门控标志、信号量初值与分支开关的幂等播种；重复调用直接覆盖原布尔槽值而不破坏 SubEES 有序索引。',
             '( CtxSI FlagKeyS TrueFlag EES )', 'LoginOk',
             ['CtxSI SuperIndex 65280 Unlimited Common', 'FlagKeyS String GateOpen Unlimited Common',
              'TrueFlag Bool 1 Unlimited Common', 'EES SuperIndex 1 Unlimited Common',
              'LoginOk UInt 101 Unlimited Login']),
            ('ConstantLoginEmpty', 'ElementOrderSet', 'UIntSet', 'ConstantLoginEmptyFunction',
             '在目标语境预注册空占位项（仅建键不赋非空值）',
             '[0] CtxSI（SuperIndex：目标语境超索引）；[1] Key（项键元素）；[2] EES（总环境检索器，共 3 槽）',
             'UIntSet（成功返回 1，失败返回 0）',
             '三参形态（无值元素槽）：专用于预先开辟跨方案共享输出信箱或待填结果槽，使下游节点签出前键已存在于有序 SubEES 中。',
             '( CtxSI MailboxKeyS EES )', 'LoginOk',
             ['CtxSI SuperIndex 65280 Unlimited Common', 'MailboxKeyS String OutSlotKey Unlimited Common',
              'EES SuperIndex 1 Unlimited Common', 'LoginOk UInt 101 Unlimited Login']),
            ('ConstantLogin8Bit', 'ElementOrderSet', 'UIntSet', 'ConstantLogin8BitFunction',
             '向总环境检索器的 8Bit 系统引用子检索器（SI=0）写入单字节/引用槽',
             '[0] QuoteIndex（1 字节 8Bit 槽号或键元素）；[1] Val（待绑定元素副本）；[2] EES（总环境检索器）',
             'UIntSet（成功返回 1，失败返回 0）',
             '直接操作 EES 系统级 8Bit 快速引用表（SI=0），调用前需避免覆盖内核保留引用槽（如 Quote_CoreKRSSuperIndex / Quote_IntentionalityAllotor）。',
             '( SlotIdxS SlotValU EES )', 'LoginOk',
             ['SlotIdxS UInt 16 Unlimited Common', 'SlotValU UInt 1 Unlimited Common',
              'EES SuperIndex 1 Unlimited Common', 'LoginOk UInt 101 Unlimited Login']),
        ],
    },
    {
        'project': 'Context_Base-Project',
        'module': 'Context_Base',
        'kb': 'Context_KRS（语境知识库，私域偏移 0x090000，入口 65628）',
        'dll': 'Context_Base.dll（全部 8 个原语均经 SvcUmsFwdTable 同模块转发接入引擎）',
        'completeness': (
            '分为「SubEES 运行期语境生命周期（Apply / Ensure / Logout）」与'
            '「SLCD 解法语境指派字典加工（New / Select / Assign / Inherit / AssignUnset）」两组共 8 个正交原语，'
            '完整支撑 `plugin-development` §3.17 的两条语境来源（父任务匹配包继承 + 语境构造启发性问题兜底指派），'
            '项级读写直接复用内核 EES 原语，满足最小完备准则。'
        ),
        'maps': [
            ('ContextApply', 'ElementOrderSet', 'NullElementSet', 'ContextApplyFunction',
             '向总环境检索器动态申请并挂载一个全新 SuperIndexSubEES 语境',
             '[0] EES（ElementEnvironmentSearcher：总环境检索器，或含 EES 的宿主元素）',
             'SuperIndex 元素（新分配并完成 LoginSubEESEES 挂载的语境超索引；失败为空）',
             '内部串联 ApplySubEESSuperIndex → NewSuperIndexSubEESDefaultParameter → NewSuperIndexSubEES → LoginSuperIndexSubEESMapSet → LoginSubEESEES 五步原子装配；返回的新语境可立即用于承载局部会话参数，用毕须配对 ContextLogout 释放。',
             '( EES )', 'NewCtxSI',
             ['EES SuperIndex 1 Unlimited Common', 'NewCtxSI SuperIndex 65281 Unlimited Login']),
            ('ContextEnsure', 'ElementOrderSet', 'BoolSet', 'ContextEnsureFunction',
             '幂等确保指定固定超索引的语境（SubEES）已创建并挂载',
             '[0] CtxSI（SuperIndex：期望确保的固定语境超索引，如 0xFF00）；[1] EES/Engine（总环境检索器或引擎对象）',
             'BoolSet（已挂载或本次成功新建挂载返回 true，参数非法返回 false）',
             '将 0xFF00 固定引导语境模式通用化：先线性扫描 EES[EESSubEES] 探测目标 SI，已存在则零开销直接返回 true；未存在则构造默认 SuperIndexSubEES 直接登录（不消耗 Apply 动态号段），天然幂等。',
             '( CtxSI Engine )', 'ReadyB',
             ['CtxSI SuperIndex 65280 Unlimited Common', 'Engine SuperIndex 2 Unlimited Common',
              'ReadyB Bool 0 Unlimited Login']),
            ('ContextLogout', 'ElementOrderSet', 'BoolSet', 'ContextLogoutFunction',
             '从总环境检索器摘除指定语境并释放其 SubEES 存储本体',
             '[0] CtxSI（SuperIndex：待注销的语境超索引）；[1] EES（总环境检索器）',
             'BoolSet（成功摘除并释放返回 true，语境不存在或受保护返回 false）',
             '依次执行 LogoutSubEESEES 摘除登记项与 ReleaseSuperIndexSubEES 释放底层页表；调用前须确保无在途轮询节点正签出该语境中的元素，禁止对内核根语境调用。',
             '( CtxSI EES )', 'LogoutOk',
             ['CtxSI SuperIndex 65281 Unlimited Common', 'EES SuperIndex 1 Unlimited Common',
              'LogoutOk Bool 0 Unlimited Login']),
            ('ContextNew', 'NullElementSet', 'ElementOrderSet', 'ContextNewFunction',
             '构造空的解决方案语境指派字典（SLCD）实例',
             'EmptyElement（空定义域，无需输入参数）',
             'ElementOrderSet（初始化完毕的空 SLCD 语境字典元素，可供 ContextAssign / ContextInherit 写入）',
             '分配全新 SLCD 容器并初始化页表参数，调用方或接收语境槽拥有返回元素所有权。',
             'EmptyElement', 'CtxDict',
             ['EmptyElement EmptyElement Null Unlimited Common', 'CtxDict String CtxDictSlot Unlimited Login']),
            ('ContextSelect', 'ElementOrderSet', 'NullElementSet', 'ContextSelectFunction',
             '在语境指派字典（SLCD）中按语境信息键查询已指派的语境超索引',
             '[0] SLCD（语境指派字典元素）；[1] Key（Stream：参数或语境信息键字节流）',
             'SuperIndex 元素（命中且已指派时返回对应语境 SI 副本；键不存在或尚未指派时返回空元素）',
             '纯只读查询原语，不修改 SLCD 内部顺序与槽位；适合在语境构造脚本中检查特定参数是否已获父任务继承。',
             '( CtxDict KeyNameS )', 'FoundCtxSI',
             ['CtxDict String CtxDictSlot Unlimited Common', 'KeyNameS String OperandA Unlimited Common',
              'FoundCtxSI SuperIndex 65280 Unlimited Login']),
            ('ContextAssign', 'ElementOrderSet', 'BoolSet', 'ContextAssignFunction',
             '对语境指派字典（SLCD）中已存在的单个键显式指派语境超索引',
             '[0] SLCD（目标语境指派字典）；[1] Key（Stream：语境信息键）；[2] CtxSI（SuperIndex：目标语境超索引）',
             'BoolSet（键存在于 SLCD 且成功写入返回 true，键不存在返回 false）',
             '覆盖式单点指派（Put 语义）：仅当条目已在 SLCD 中声明时才更新其语境 SI 槽，防止拼写错误的幽灵键污染字典。',
             '( CtxDict KeyNameS CtxSI )', 'AssignOk',
             ['CtxDict String CtxDictSlot Unlimited Common', 'KeyNameS String LocalBuf Unlimited Common',
              'CtxSI SuperIndex 65280 Unlimited Common', 'AssignOk Bool 0 Unlimited Login']),
            ('ContextAssignUnset', 'ElementOrderSet', 'UIntSet', 'ContextAssignUnsetFunction',
             '将语境指派字典（SLCD）中所有尚未指派的空缺条目统一填为默认语境',
             '[0] SLCD（目标语境指派字典）；[1] DefaultCtxSI（SuperIndex：兜底语境超索引）',
             'UIntSet（本次实际被填充的未指派条目数量）',
             '严格遵守「只填空缺、不踩继承」不变式：仅对 SI 槽为空（NullElementSetTest 为真）的条目写入 DefaultCtxSI，必须在 ContextInherit 之后调用以完成自举语境构造闭环。',
             '( CtxDict DefaultCtxSI )', 'FilledCount',
             ['CtxDict String CtxDictSlot Unlimited Common', 'DefaultCtxSI SuperIndex 65280 Unlimited Common',
              'FilledCount UInt 101 Unlimited Login']),
            ('ContextInherit', 'ElementOrderSet', 'UIntSet', 'ContextInheritFunction',
             '从父任务匹配包（SMRP/SMPP）或源 SLCD 向目标 SLCD 继承同名参数的语境指派',
             '[0] Source（SMRP 解决方案匹配结果包、SMPP 参数匹配包或上游 SLCD）；[1] TargetSLCD（当前待构建子方案的 SLCD 副本）',
             'UIntSet（成功匹配并继承语境超索引的参数条目个数）',
             '多态识别源容器形状：若输入为 SMRP 则自动下钻 `SMRP → SMPP → SMPP_Context` 提取父节点实际绑定语境，仅填充目标 SLCD 中同名且尚未指派的槽位，保障父子任务通过同一语境项零拷贝交接数据。',
             '( CurMatchPkg CurCtxDict )', 'InheritedCount',
             ['CurMatchPkg String MatchPkgSlot Unlimited Common', 'CurCtxDict String CtxDictSlot Unlimited Common',
              'InheritedCount UInt 101 Unlimited Login']),
        ],
    },
    {
        'project': 'Workshop_Base-Project',
        'module': 'Workshop_Base',
        'kb': 'Workshop_KRS（工作坊知识库，私域偏移 0x0A0000，入口 65633）',
        'dll': 'Workshop_Base.dll（全部 13 个原语统一经 SvcUmsFwdTable 同模块转发）',
        'completeness': (
            '提供面向工具生态的受控写路径与编译归档闭环：写门控（Guard）、意向性对象增删改与持久化（ObjectLogin / ObjectPut / ObjectLogout / Persist / ISMDrop）、'
            '新库骨架生成（KRSCreate）、脚本编译归档与路由登记（SolutionCompile / SolutionArchive / RouteRegister）以及调试输出流（DebugOutput / DebugTail）。'
            '全部原语显式接收语境/偏移/EES 参数，不依赖跨 DLL 全局 8Bit 引用副本。'
        ),
        'maps': [
            ('WorkshopVersion', 'NullElementSet', 'NullElementSet', 'WorkshopVersionFunction',
             '返回工作坊插件库版本标识字节流（桥接连通性探针）',
             'EmptyElement（忽略输入）',
             '字节流元素（固定返回 `"workshop/0.2\\0"`）',
             '无状态纯函数，用于校验内核 UMSO 符号表装载、GetProcAddress 解析与同模块转发链路是否完好。',
             'EmptyElement', 'VerS',
             ['EmptyElement EmptyElement Null Unlimited Common', 'VerS String VerSlot Unlimited Login']),
            ('WorkshopGuard', 'ElementOrderSet', 'BoolSet', 'WorkshopGuardFunction',
             '校验目标语境是否允许工作坊写入（拦截对内核根语境的误写）',
             '[0] TargetCtxSI（SuperIndex：待写目标语境 SI）；[1] CoreCtxSI（SuperIndex：内核根语境 SI）',
             'BoolSet（目标非空且不等于内核根语境时返回 true，否则返回 false）',
             '所有写操作的前置安全门：强制拒绝直接篡改 `KRS_Base` 内核根语境（0x10000 段），确保业务写操作隔离在插件/领域知识库自身私域内。',
             '( TargetCtxSI CoreCtxSI )', 'WritableB',
             ['TargetCtxSI SuperIndex 655360 Unlimited Common', 'CoreCtxSI SuperIndex 65536 Unlimited Common',
              'WritableB Bool 0 Unlimited Login']),
            ('WorkshopObjectLogin', 'ElementOrderSet', 'NullElementSet', 'WorkshopObjectLoginFunction',
             '在目标知识库语境的 ISM 分配器中申请新超索引并挂载空意向性对象',
             '[0] CtxSI（SuperIndex：目标库语境 SI）；[1] Offset（UInt：目标库私域偏移基址，如 0x0A0000）；[2] EES（总环境检索器）',
             'SuperIndex 元素（新分配并注册入 SubEES 的对象超索引；失败为空）',
             '自动物化或复用该库缓存的 ISM 分配器，分配新 SI 并向目标语境挂载空意向性对象；后续需调用 WorkshopPersist 将更新后的 ISID/空序落盘。',
             '( CtxSI KbOffsetU EES )', 'NewObjSI',
             ['CtxSI SuperIndex 655360 Unlimited Common', 'KbOffsetU UInt 655360 Unlimited Common',
              'EES SuperIndex 1 Unlimited Common', 'NewObjSI SuperIndex 655400 Unlimited Login']),
            ('WorkshopObjectPut', 'ElementOrderSet', 'BoolSet', 'WorkshopObjectPutFunction',
             '向目标语境中的意向性对象批量写入或更新 `<质性SI, 质料>` 序偶槽',
             '[0] CtxSI（SuperIndex：语境 SI）；[1] ObjSI（SuperIndex：目标对象 SI）；[2] Pairs（Order：形如 `{QualitySI, Material}` 的序偶序列）；[3] EES（总环境检索器）',
             'BoolSet（全部序偶成功写入对象并回写语境返回 true，否则返回 false）',
             '遵守单质性覆盖语义：若对象已有同质性槽则原地 Put 更新质料，若无则 AddIntentionalityObject 扩槽后写入，深拷贝质料缓冲避免悬空。',
             '( CtxSI ObjSI PairList EES )', 'PutOk',
             ['CtxSI SuperIndex 655360 Unlimited Common', 'ObjSI SuperIndex 655400 Unlimited Common',
              'PairList String PairListSlot Unlimited Common', 'EES SuperIndex 1 Unlimited Common',
              'PutOk Bool 0 Unlimited Login']),
            ('WorkshopObjectLogout', 'ElementOrderSet', 'BoolSet', 'WorkshopObjectLogoutFunction',
             '从目标语境注销单个意向性对象并向 ISM 归还其超索引',
             '[0] CtxSI（SuperIndex：语境 SI）；[1] ObjSI（SuperIndex：待注销对象 SI）；[2] Offset（UInt：库私域基址）；[3] EES（总环境检索器）',
             'BoolSet（成功摘除并回收超索引返回 true；基础骨架对象 Offset+0..3 拒绝注销返回 false）',
             '内置基础设施保护：拒绝注销偏移段前 4 个管理对象（ISIMI / 首页 / CannedData / SIIDI）。注意：对 merged.txt 合并存储库不建议在线删对象，以免快照收缩截断。',
             '( CtxSI ObjSI KbOffsetU EES )', 'LogoutOk',
             ['CtxSI SuperIndex 655360 Unlimited Common', 'ObjSI SuperIndex 655400 Unlimited Common',
              'KbOffsetU UInt 655360 Unlimited Common', 'EES SuperIndex 1 Unlimited Common',
              'LogoutOk Bool 0 Unlimited Login']),
            ('WorkshopPersist', 'ElementOrderSet', 'BoolSet', 'WorkshopPersistFunction',
             '将目标知识库的 ISM 分配器、存储页空序与 ISID 全区间对象同步序列化落盘',
             '[0] CtxSI（SuperIndex：语境 SI）；[1] Offset（UInt：库私域基址）；[2] Folder（Stream：库磁盘文件夹路径）；[3] EES（总环境检索器）',
             'BoolSet（元数据与全部对象成功写盘返回 true，I/O 异常返回 false）',
             '严格落实 `plugin-development` §3.7 同步写回纪律：先 UpdateParameter 重算页参数，再将 ISM/EmptyOrder/ISID 序列化回 Offset+0/1/3 的 CannedData 槽，最后逐对象落盘。',
             '( CtxSI KbOffsetU FolderS EES )', 'PersistOk',
             ['CtxSI SuperIndex 655360 Unlimited Common', 'KbOffsetU UInt 655360 Unlimited Common',
              'FolderS String ../../KRS/Workshop_KRS Unlimited Common', 'EES SuperIndex 1 Unlimited Common',
              'PersistOk Bool 0 Unlimited Login']),
            ('WorkshopISMDrop', 'ElementOrderSet', 'BoolSet', 'WorkshopISMDropFunction',
             '作废工作坊 DLL 内部缓存的指定语境 ISM 分配器实例',
             '[0] CtxSI（SuperIndex：已发生外部快照还原或语境重载的语境 SI）',
             'BoolSet（缓存命中并清理或原本无缓存均返回 true）',
             '当宿主执行 `ws.snapshot.restore` 或 `SvcWsReloadContext` 从磁盘回滚知识库对象后，必须调用本原语丢弃旧内存分配器缓存，防止下次分配沿用回滚前的旧游标。',
             '( CtxSI )', 'DropOk',
             ['CtxSI SuperIndex 655360 Unlimited Common', 'DropOk Bool 0 Unlimited Login']),
            ('WorkshopSolutionCompile', 'ElementOrderSet', 'ElementOrderSet', 'WorkshopSolutionCompileFunction',
             '在内存沙盒中编译 `.lan` 问答流图源码与 `.pi` 参数表源码并产出 SLM',
             '[0] LanStream（Stream：无 UTF-8 BOM 的 `.lan` 文本字节流）；[1] PiStream（Stream：无 UTF-8 BOM 的 `.pi` 文本字节流）',
             'ElementOrderSet（5 槽结果序：`[0] ok:Bool, [1] firstNodes:UInt, [2] secondNodes:UInt, [3] errText:Stream, [4] slm:SLM`）',
             '纯计算/临时文件编译通路，不触碰宿主正在运行的问答流图与语境；内置 SEH 异常保护，语法错误或缺失文件时安全返回 `ok=false` 与可读错误流。',
             '( LanSrcS PiSrcS )', 'CompileRes',
             ['LanSrcS String LanCodeSlot Unlimited Common', 'PiSrcS String PiCodeSlot Unlimited Common',
              'CompileRes String CompileOutSlot Unlimited Login']),
            ('WorkshopSolutionArchive', 'ElementOrderSet', 'ElementOrderSet', 'WorkshopSolutionArchiveFunction',
             '将已编译的 SLM 解决方案序列化归档为目标知识库的意向性对象簇',
             '[0] Offset（UInt：目标库偏移基址）；[1] ArchiveSI（UInt：主档案对象 SI）；[2] CursorSI（UInt：伴随对象起始游标 SI）；[3] SLM（已编译解决方案管理器）；[4] Name（Stream：方案名，如 `"CalcIntAdd"`）；[5] Folder（Stream：库目录路径）',
             'ElementOrderSet（2 槽结果序：`[0] ok:Bool, [1] endSI:UInt`，其中 `endSI` 为本次归档实际占用的末尾超索引）',
             '写入主档案对象与伴随节点/参数对象，是 `solutionOwnerTable()` 中最高优先级 `archive` 归属裁决的权威数据来源。',
             '( KbOffsetU ArchSIU CursorSIU SlmObj SolNameS FolderS )', 'ArchRes',
             ['KbOffsetU UInt 655360 Unlimited Common', 'ArchSIU UInt 655410 Unlimited Common',
              'CursorSIU UInt 655411 Unlimited Common', 'SlmObj String SlmSlot Unlimited Common',
              'SolNameS String DemoSol Unlimited Common', 'FolderS String ../../KRS/Workshop_KRS Unlimited Common',
              'ArchRes String ArchResSlot Unlimited Login']),
            ('WorkshopRouteRegister', 'ElementOrderSet', 'BoolSet', 'WorkshopRouteRegisterFunction',
             '向服务路由表（524335.txt）幂等追加或更新 `op → 方案档案SI` 映射条目',
             '[0] OpName（Stream：服务操作名，如 `"workshop.echo"`）；[1] ArchiveSI（UInt：处理该请求的方案档案 SI）；[2] Flags（UInt：路由标志位，bit0=1 表示写操作）',
             'BoolSet（成功更新路由表文件返回 true，参数非法或写盘失败返回 false）',
             '若同名 `op` 已存在则原地更新其 `ArchiveSI` 与 `Flags`，不产生重复路由项；配合 `ServiceRouteLoad` 可实现零重启热更新服务处理器。',
             '( OpNameS ArchSIU RouteFlagU )', 'RegOk',
             ['OpNameS String workshop.echo Unlimited Common', 'ArchSIU UInt 655400 Unlimited Common',
              'RouteFlagU UInt 0 Unlimited Common', 'RegOk Bool 0 Unlimited Login']),
            ('WorkshopKRSCreate', 'ElementOrderSet', 'BoolSet', 'WorkshopKRSCreateFunction',
             '在指定目录初始化一个全新业务知识库的 6 个标准基础意向性对象骨架',
             '[0] Folder（Stream：新知识库目录路径）；[1] Offset（UInt：64KB 对齐的私域超索引偏移基址）；[2] LibName（Stream：知识库中文/标准显示名）',
             'BoolSet（成功生成 Offset+0..5 六个基础对象文件返回 true，目录不可写或偏移非法返回 false）',
             '一次性生成 ISIMI 管理者（+0）、首页空序（+1）、CannedData（+2）、ISID 字典（+3）、基础信息实例（+4）与空符号表实例（+5），建库后可直接执行 `kbase.merge` 转为单文件 `merged.txt` 模式。',
             '( FolderS OffsetU LibNameS )', 'CreateOk',
             ['FolderS String ../../KRS/Demo_KRS Unlimited Common', 'OffsetU UInt 6291456 Unlimited Common',
              'LibNameS String 示例知识库 Unlimited Common', 'CreateOk Bool 0 Unlimited Login']),
            ('WorkshopDebugOutput', 'ElementOrderSet', 'ElementOrderSet', 'WorkshopDebugOutputFunction',
             '向工作坊内存环形调试日志缓冲区追加一条结构化输出行',
             '变长序偶序列 `{TypeStream, ValueElement}...`（每项描述一段输出片段的类型标签与值）',
             'ElementOrderSet（3 槽序：`[0] ok:Bool, [1] seq:UInt（递增行序号）, [2] line:Stream（格式化后的单行文本）`）',
             '线程安全（内部互斥锁保护递增序号与环形队列），专门供 `.lan` 解决方案在不打开文件句柄的前提下向前端工作坊控制台实时吐出观测点数据。',
             '( TagPair )', 'DbgOutRes',
             ['TagPair String TagPairSlot Unlimited Common', 'DbgOutRes String DbgOutSlot Unlimited Login']),
            ('WorkshopDebugTail', 'ElementOrderSet', 'ElementOrderSet', 'WorkshopDebugTailFunction',
             '按序号游标增量拉取工作坊调试日志缓冲区中的新输出行',
             '[0] SinceSeq（UInt：上次已读行号；传 0 拉取当前缓冲区全部存活行）',
             'ElementOrderSet（3 槽序：`[0] ok:Bool, [1] lastSeq:UInt（最新行号）, [2] lines:Stream（换行拼接的增量日志流）`）',
             'O(N) 只读快照扫描，不消费/不清空环形缓冲区，允许多个前端观测面板各自维护游标独立轮询。',
             '( SinceSeqU )', 'TailRes',
             ['SinceSeqU UInt 0 Unlimited Common', 'TailRes String TailOutSlot Unlimited Login']),
        ],
    },
    {
        'project': 'ZeroPollingRun_Base-Project',
        'module': 'ZeroPollingRun_Base',
        'kb': 'ZeroPollingRun_KRS（零轮询机运行知识库，私域偏移 0x390000，入口 66192）',
        'dll': 'ZeroPollingRun_Base.dll（全部 15 个原语均经 SvcUmsFwdTable 同模块转发）',
        'completeness': (
            '围绕「受主智能体完全管控的子零轮询机（SubZpd）」提供完整生命周期（Create / Start / Stop / Step / Destroy / IsValid）、'
            '双通道语境隔离与共享（ShareContext 通道 A 只读共享、MountKRS 通道 B 独立挂载、ListContexts）、私有映射注入（PrivateMap）'
            '与可观测性（Status / Metric / List）共 15 个原语，严格维护主/子机 UMS 真表挂接与线程退出同步不变式。'
        ),
        'maps': [
            ('ZeroPollingVersion', 'NullElementSet', 'NullElementSet', 'ZeroPollingRunVersionFunction',
             '返回零轮询机运行库版本标识流 `"zpd-run/1.0"`',
             'EmptyElement（忽略输入）', '字节流元素（`"zpd-run/1.0\\0"`）',
             '无副作用桥接探针，用于确认 ZeroPollingRun_Base.dll 已挂载且 UMS 转发可达。',
             'EmptyElement', 'VerS',
             ['EmptyElement EmptyElement Null Unlimited Common', 'VerS String VerSlot Unlimited Login']),
            ('ZeroPollingAttachHost', 'ElementOrderSet', 'BoolSet', 'ZeroPollingAttachHostFunction',
             '将宿主进程的全局通用映射检索器（UniversalMapSearcherElement）视图挂接至本 DLL',
             '[0] HostUMSView（宿主 UniversalMapSearcherElement 三槽视图元素）',
             'BoolSet（视图结构合法并完成静态绑定返回 true，否则返回 false）',
             '跨 DLL 必需前置：因每个 DLL 拥有独立的全局变量副本，未调用本原语挂接宿主真表时 `SubZpdCreate` 会显式拒绝创建，避免子机在 Replace/Active 相位解空指针崩溃；内部仅持浅视图不释放宿主内存。',
             '( HostUms )', 'AttachOk',
             ['HostUms String HostUmsSlot Unlimited Common', 'AttachOk Bool 0 Unlimited Login']),
            ('SubZpdCreate', 'ElementOrderSet', 'UIntSet', 'SubZpdCreateFunction',
             '装配一台全新的子零轮询机实例并返回单调递增句柄',
             '[0] EES（宿主环境检索器引用）；[1] Name（Stream：子机标识名）；[2] Capacity（UInt：初始问答流图节点容量）',
             'UIntSet（大于 0 的子机句柄 UInt；若未执行 ZeroPollingAttachHost 或参数非法则返回 0）',
             '句柄表受互斥锁保护且单调递增永不复用（防 ABA 问题）；子机共享宿主 UniversalMapSearcherElement 以继承全部公开原语，初始处于静止态（未起驱动线程）。',
             '( EES ZpdNameS CapU )', 'ZpdHandle',
             ['EES SuperIndex 1 Unlimited Common', 'ZpdNameS String WorkerZpd0 Unlimited Common',
              'CapU UInt 256 Unlimited Common', 'ZpdHandle UInt 101 Unlimited Login']),
            ('SubZpdStart', 'ElementOrderSet', 'BoolSet', 'SubZpdStartFunction',
             '为指定句柄的子零轮询机启动后台四相位驱动线程',
             '[0] Handle（UInt：SubZpdCreate 返回的子机句柄）',
             'BoolSet（成功启动或已在运行返回 true，句柄无效返回 false）',
             '驱动线程运行期间严禁对该句柄并发调用同步 `SubZpdStep`（本库内部做互斥拦截以防问答流图并发撕裂）。',
             '( ZpdHandle )', 'StartOk',
             ['ZpdHandle UInt 1 Unlimited Common', 'StartOk Bool 0 Unlimited Login']),
            ('SubZpdStop', 'ElementOrderSet', 'BoolSet', 'SubZpdStopFunction',
             '置子零轮询机退出门闩并阻塞等待其后台驱动线程安全退出',
             '[0] Handle（UInt：子机句柄）',
             'BoolSet（线程已完全退出且 `PDZEngineLoopActive` 归零返回 true，句柄无效返回 false）',
             '强同步语义：必须等到工作线程真正离开四相位循环才返回，确保随后的 `SubZpdDestroy` 不会释放线程仍在读取的问答流图。',
             '( ZpdHandle )', 'StopOk',
             ['ZpdHandle UInt 1 Unlimited Common', 'StopOk Bool 0 Unlimited Login']),
            ('SubZpdDestroy', 'ElementOrderSet', 'BoolSet', 'SubZpdDestroyFunction',
             '停止子零轮询机（若在运行）、释放整机问答流图与语境资源并从句柄表摘除',
             '[0] Handle（UInt：子机句柄）',
             'BoolSet（成功销毁返回 true，句柄已销毁或无效返回 false）',
             '内部自动先执行 `SubZpdStop` 同步停机再销毁整机结构；销毁后原句柄永久失效，后续对其调用任何 `SubZpd*` 均安全返回 false/0。',
             '( ZpdHandle )', 'DestroyOk',
             ['ZpdHandle UInt 1 Unlimited Common', 'DestroyOk Bool 0 Unlimited Login']),
            ('SubZpdStep', 'ElementOrderSet', 'UIntSet', 'SubZpdStepFunction',
             '在静止态（无后台线程）下同步驱动子零轮询机执行一轮四相位泵进',
             '[0] Handle（UInt：处于停止态的子机句柄）',
             'UIntSet（`SubZpdStepCode` 状态码：正常推进/空闲收敛/句柄无效/后台线程冲突拒绝）',
             '确定性单步调试核心原语：若该子机后台线程正在运行（`running=true`），本映射立即拒绝并返回冲突码，绝不并发踩图。',
             '( ZpdHandle )', 'StepCode',
             ['ZpdHandle UInt 1 Unlimited Common', 'StepCode UInt 101 Unlimited Login']),
            ('SubZpdStatus', 'ElementOrderSet', 'ElementOrderSet', 'SubZpdStatusFunction',
             '读取子零轮询机当前 8 槽运行状态快照',
             '[0] Handle（UInt：子机句柄）',
             'ElementOrderSet（8 槽 `SubZpdStatus_Order`：有效性、运行标志、累计轮次、挂起数、可执行数、在途数、最近错误码、名称流）',
             '只读无锁/短锁快照拷贝，可在子机后台运行期间安全轮询，供主智能体或 Monitor 守护线程观测子机健康度。',
             '( ZpdHandle )', 'StatusOrd',
             ['ZpdHandle UInt 1 Unlimited Common', 'StatusOrd String StatusSlot Unlimited Login']),
            ('SubZpdIsValid', 'ElementOrderSet', 'BoolSet', 'SubZpdIsValidFunction',
             '判定子零轮询机句柄在句柄表中是否存活有效',
             '[0] Handle（UInt：待测子机句柄）',
             'BoolSet（存活返回 true，0 或已销毁句柄返回 false）',
             'O(1)/O(logN) 句柄表只读查询，不触碰子机引擎内部锁。',
             '( ZpdHandle )', 'ValidB',
             ['ZpdHandle UInt 1 Unlimited Common', 'ValidB Bool 0 Unlimited Login']),
            ('SubZpdList', 'NullElementSet', 'ElementOrderSet', 'SubZpdListFunction',
             '枚举当前进程内全部存活的子零轮询机摘要列表',
             'EmptyElement（空定义域）',
             'ElementOrderSet（每项为 `{handle:UInt, running:Bool, rounds:UInt, lastError:UInt}` 的 4 槽子序）',
             '为 Daemon 监控智能体（`MonProviderEnumTargets`）提供动态子机发现能力，返回深拷贝快照。',
             'EmptyElement', 'ZpdListOrd',
             ['EmptyElement EmptyElement Null Unlimited Common', 'ZpdListOrd String ListSlot Unlimited Login']),
            ('SubZpdMetric', 'ElementOrderSet', 'ElementOrderSet', 'SubZpdMetricFunction',
             '按指标键名读取指定子零轮询机的单项量化运行指标',
             '[0] Handle（UInt：子机句柄）；[1] MetricKey（Stream：指标键名流，如轮次、队列深度、错误数）',
             'ElementOrderSet（3 槽序：`[0] code:UInt, [1] value:Double, [2] unit:Stream`）',
             '与 `MonitorProvider` v2 按作用域采集接口直接对齐，未知指标键或无效句柄通过 `code != 0` 显式报错而非静默回 0。',
             '( ZpdHandle MetricKeyS )', 'MetricOrd',
             ['ZpdHandle UInt 1 Unlimited Common', 'MetricKeyS String rounds Unlimited Common',
              'MetricOrd String MetricSlot Unlimited Login']),
            ('SubZpdMountKRS', 'ElementOrderSet', 'UIntSet', 'SubZpdMountKRSFunction',
             '在子零轮询机自己的 EES 上独立挂载一个知识库副本（通道 B：状态隔离）',
             '[0] Handle（UInt：子机句柄）；[1] DictEntrySI（UInt：目标知识库字典登记超索引）',
             'UIntSet（子机侧新分配的独立语境超索引号；失败返回 0）',
             '通道 B 强隔离语义：从磁盘独立装载意向性对象入子机私有 SubEES，主/子机任意一侧修改对象对另一侧均不可见，避免并发写争用。',
             '( ZpdHandle EntrySIU )', 'SubCtxU',
             ['ZpdHandle UInt 1 Unlimited Common', 'EntrySIU UInt 66055 Unlimited Common',
              'SubCtxU UInt 101 Unlimited Login']),
            ('SubZpdShareContext', 'ElementOrderSet', 'UIntSet', 'SubZpdShareContextFunction',
             '将宿主的只读知识库语境直接共享映射给子零轮询机（通道 A：零拷贝共享）',
             '[0] Handle（UInt：子机句柄）；[1] HostCtxSI（UInt/SuperIndex：宿主已挂载语境超索引）',
             'UIntSet（子机侧绑定的共享语境编号；失败返回 0）',
             '通道 A 真共享视图：底层指向同一份 SubEES 存储，零内存复制开销，仅适用于静态概念库或只读规则库，禁止在共享语境上做并发写签出。',
             '( ZpdHandle HostCtxU )', 'SharedCtxU',
             ['ZpdHandle UInt 1 Unlimited Common', 'HostCtxU UInt 65536 Unlimited Common',
              'SharedCtxU UInt 101 Unlimited Login']),
            ('SubZpdListContexts', 'ElementOrderSet', 'ElementOrderSet', 'SubZpdListContextsFunction',
             '列出指定子零轮询机已挂载或共享的全部语境清单',
             '[0] Handle（UInt：子机句柄）',
             'ElementOrderSet（每项为 `{ctxSI:UInt, isShared:Bool, source:Stream}` 的 3 槽描述序）',
             '清晰区分每个语境来自通道 A（共享）还是通道 B（独立挂载），便于审计子智能体的知识边界。',
             '( ZpdHandle )', 'CtxListOrd',
             ['ZpdHandle UInt 1 Unlimited Common', 'CtxListOrd String CtxListSlot Unlimited Login']),
            ('SubZpdPrivateMap', 'ElementOrderSet', 'BoolSet', 'SubZpdPrivateMapFunction',
             '向指定子零轮询机的私有映射检索表（PMapSet）注入专属原语映射',
             '[0] Handle（UInt：子机句柄）；[1] MapName（Stream：映射符号名流）；[2] MapView（Map 元素视图，Size == sizeof(Map)）',
             'BoolSet（成功注入子机私有表返回 true，句柄或 Map 视图非法返回 false）',
             '作用域严格受限于该台子机：注入的映射不会污染宿主全局 `UniversalMapSearcherElement`，是赋予不同子智能体差异化私有能力的核心机制。',
             '( ZpdHandle MapNameS MapViewE )', 'BindOk',
             ['ZpdHandle UInt 1 Unlimited Common', 'MapNameS String CustomOp Unlimited Common',
              'MapViewE String MapViewSlot Unlimited Common', 'BindOk Bool 0 Unlimited Login']),
        ],
    },
    {
        'project': 'SubAgent_Base-Project',
        'module': 'SubAgent_Base',
        'kb': 'SubAgent_KRS（子智能体知识库，私域偏移 0x3A0000，入口 66193）',
        'dll': 'SubAgent_Base.dll（全部 11 个原语均经 SvcUmsFwdTable 同模块转发）',
        'completeness': (
            '严格遵循「子智能体 = 依附于主智能体的子零轮询机载体 + 身份/能力登记 + M1 进程内双向信箱」模型：'
            '生命周期启停委托给 `ZeroPollingRun_Base`（Start / Stop），本库专注于注册注销（Register / Unregister）、'
            '点对点与广播任务投递（Post / Broadcast）、一次性结果出队（Take）及状态监控（Heartbeat / List），11 个原语职责正交完备，彻底规避共享语境槽砖化风险。'
        ),
        'maps': [
            ('SubAgentVersion', 'NullElementSet', 'NullElementSet', 'SubAgentVersionFunction',
             '返回子智能体插件库版本标识流',
             'EmptyElement（忽略输入）', '字节流元素（版本字符串流）',
             '用于验证 SubAgent_Base.dll 导出表与内核 UMSO 桥接是否生效。',
             'EmptyElement', 'VerS',
             ['EmptyElement EmptyElement Null Unlimited Common', 'VerS String VerSlot Unlimited Login']),
            ('SubAgentAttachHost', 'ElementOrderSet', 'BoolSet', 'SubAgentAttachHostFunction',
             '向子智能体 DLL 注入宿主全局通用映射检索器（UniversalMapSearcherElement）真表视图',
             '[0] HostUMSView（宿主 UniversalMapSearcherElement 三槽视图）',
             'BoolSet（挂接成功返回 true，否则返回 false）',
             '跨库调用前提：`SubAgentStart` / `SubAgentStop` / `SubAgentHeartbeat` 需经宿主 UMS 真表转调 `SubZpd*` 原语，挂接后方可驱动底层子零轮询机。',
             '( HostUms )', 'AttachOk',
             ['HostUms String HostUmsSlot Unlimited Common', 'AttachOk Bool 0 Unlimited Login']),
            ('SubAgentRegister', 'ElementOrderSet', 'UIntSet', 'SubAgentRegisterFunction',
             '将一台已创建的子零轮询机句柄登记为具名子智能体并分配信箱',
             '[0] Name（Stream：子智能体角色名）；[1] SubZpdHandle（UInt：底层子零轮询机句柄）；[2] CapBits（UInt，可选：能力掩码位）',
             'UIntSet（单调递增的 `agentId`，大于 0 表示成功，0 表示参数无效）',
             '为该子智能体初始化独立的入站请求队列与出站结果信箱（M1 信箱模式），不与任何语境槽共享占用锁。',
             '( AgentNameS ZpdHandleU )', 'AgentIdU',
             ['AgentNameS String SolverWorker Unlimited Common', 'ZpdHandleU UInt 1 Unlimited Common',
              'AgentIdU UInt 101 Unlimited Login']),
            ('SubAgentUnregister', 'ElementOrderSet', 'BoolSet', 'SubAgentUnregisterFunction',
             '注销指定子智能体身份并清空回收其双向信箱队列',
             '[0] AgentId（UInt：子智能体编号）',
             'BoolSet（成功摘除返回 true，编号不存在返回 false）',
             '注销前若子智能体仍在运行会先尝试停止；信箱中尚未被 Take 的残留载荷由本函数统一安全释放，防止内存泄漏。',
             '( AgentIdU )', 'UnregOk',
             ['AgentIdU UInt 1 Unlimited Common', 'UnregOk Bool 0 Unlimited Login']),
            ('SubAgentStart', 'ElementOrderSet', 'BoolSet', 'SubAgentStartFunction',
             '启动指定子智能体绑定的底层子零轮询机',
             '[0] AgentId（UInt：子智能体编号）',
             'BoolSet（底层子机成功进入运行态返回 true，agentId 无效或子机句柄失效返回 false）',
             '内部通过跨库接口转调 `ZeroPollingRun_Base` 启动驱动线程，并同步更新子智能体登记态为 Running。',
             '( AgentIdU )', 'StartOk',
             ['AgentIdU UInt 1 Unlimited Common', 'StartOk Bool 0 Unlimited Login']),
            ('SubAgentStop', 'ElementOrderSet', 'BoolSet', 'SubAgentStopFunction',
             '停止指定子智能体绑定的底层子零轮询机（保留身份与信箱）',
             '[0] AgentId（UInt：子智能体编号）',
             'BoolSet（成功同步停机返回 true，编号无效返回 false）',
             '停机后信箱中已产出的结果仍可被主智能体经 `SubAgentTake` 正常取回。',
             '( AgentIdU )', 'StopOk',
             ['AgentIdU UInt 1 Unlimited Common', 'StopOk Bool 0 Unlimited Login']),
            ('SubAgentPost', 'ElementOrderSet', 'UIntSet', 'SubAgentPostFunction',
             '向指定子智能体入站信箱投递一条按键命名的异步任务请求',
             '[0] AgentId（UInt：目标子智能体编号）；[1] TaskKey（Stream：任务键名流）；[2] Payload（Element，可选：附加输入载荷）',
             'UIntSet（单调递增的 `taskId`，大于 0 表示入队成功，0 表示目标不存在）',
             '采用深拷贝入队移交所有权：调用方原缓冲不受影响，子智能体消费任务与主智能体后续节点完全解耦，彻底避免共享语境槽签出锁死。',
             '( AgentIdU TaskKeyS PayloadS )', 'TaskIdU',
             ['AgentIdU UInt 1 Unlimited Common', 'TaskKeyS String SubVerify Unlimited Common',
              'PayloadS String InputData Unlimited Common', 'TaskIdU UInt 101 Unlimited Login']),
            ('SubAgentTake', 'ElementOrderSet', 'ElementOrderSet', 'SubAgentTakeFunction',
             '按 `(agentId, taskId)` 从子智能体出站信箱一次性取出任务执行结果',
             '[0] AgentId（UInt：子智能体编号）；[1] TaskId（UInt：`SubAgentPost` 返回的任务号）',
             'ElementOrderSet（3 槽序：`[0] state:UInt（0=不存在/1=排队中/2=已完成）, [1] payload:Element, [2] kind:UInt`）',
             '一次性消费语义（consume-once）：当任务已完成时，取出结果的同时从出站信箱摘除该条目，防止下游循环重复消费同一结果。',
             '( AgentIdU TaskIdU )', 'TakeResOrd',
             ['AgentIdU UInt 1 Unlimited Common', 'TaskIdU UInt 1 Unlimited Common',
              'TakeResOrd String TakeResSlot Unlimited Login']),
            ('SubAgentHeartbeat', 'ElementOrderSet', 'ElementOrderSet', 'SubAgentHeartbeatFunction',
             '采集指定子智能体的存活状态、待处理队列深度与底层子机运行态心跳',
             '[0] AgentId（UInt：子智能体编号）',
             'ElementOrderSet（4 槽序：`[0] state:UInt, [1] queued:UInt, [2] done:UInt, [3] subZpdRunning:Bool`）',
             '非阻塞O(1)探针：主智能体可在等待长耗时子任务期间轮询本原语判断子智能体是否卡死或掉线。',
             '( AgentIdU )', 'HbOrd',
             ['AgentIdU UInt 1 Unlimited Common', 'HbOrd String HbSlot Unlimited Login']),
            ('SubAgentList', 'NullElementSet', 'ElementOrderSet', 'SubAgentListFunction',
             '获取当前已登记的全部子智能体全量状态快照列表',
             'EmptyElement（空定义域）',
             'ElementOrderSet（每项为 `{agentId:UInt, name:Stream, state:UInt, queued:UInt, done:UInt}` 的 5 槽描述序）',
             '线程安全全表快照，供协调方案与前端监控视图展示多智能体拓扑。',
             'EmptyElement', 'AgentListOrd',
             ['EmptyElement EmptyElement Null Unlimited Common', 'AgentListOrd String AgentListSlot Unlimited Login']),
            ('SubAgentBroadcast', 'ElementOrderSet', 'UIntSet', 'SubAgentBroadcastFunction',
             '向当前所有存活子智能体的入站信箱广播同一任务键与载荷',
             '[0] TaskKey（Stream：广播任务键名流）；[1] Payload（Element，可选：广播载荷，每个接收方各获一份深拷贝）',
             'UIntSet（本次成功接收广播入队的子智能体数量）',
             '一对多扇出原语：内部对每个存活子智能体分别深拷贝载荷入队，互不共享底层缓冲区。',
             '( TaskKeyS PayloadS )', 'SentCountU',
             ['TaskKeyS String SyncEpoch Unlimited Common', 'PayloadS String Epoch1 Unlimited Common',
              'SentCountU UInt 101 Unlimited Login']),
        ],
    },
    {
        'project': 'Monitor_Base-Project',
        'module': 'Monitor_Base',
        'kb': 'Monitor_KRS（监控知识库，私域偏移 0x3B0000，入口 66194）',
        'dll': 'Monitor_Base.dll（全部 11 个原语均经 SvcUmsFwdTable 同模块转发，消除旧 SvcPMapUmsExtras 裸指针跨堆风险）',
        'completeness': (
            '将「宿主指标采集提供者（AttachProvider）」与「可脚本编排的规则判定逻辑（SetPlan / GetPlan / SetSelect / GetSelect / Sample / Evaluate / Report / Status / Reset）」彻底解耦：'
            'DLL 侧不自行起后台线程（节拍器归宿主或 `.lan` 方案），既消除 DLL 卸载线程悬空风险，又覆盖采集→筛选→阈值判定→增量告警拉取→复位的全闭环。'
        ),
        'maps': [
            ('MonitorVersion', 'NullElementSet', 'NullElementSet', 'MonitorVersionFunction',
             '返回监控知识库插件版本标识流',
             'EmptyElement（忽略输入）', '字节流元素（版本字符串流）',
             '无状态连通性探针。',
             'EmptyElement', 'VerS',
             ['EmptyElement EmptyElement Null Unlimited Common', 'VerS String VerSlot Unlimited Login']),
            ('MonitorAttachProvider', 'ElementOrderSet', 'BoolSet', 'MonitorAttachProviderFunction',
             '向监控库挂接宿主 `MonitorProvider` 跨模块指标查询回调表指针',
             '[0] ProviderPtrView（指向宿主静态生存期 `MonitorProvider` 结构体的视图元素）',
             'BoolSet（校验 `ProviderVersion` 兼容并完成挂接返回 true，否则返回 false）',
             '注意：传入的 `MonitorProvider` 结构体在宿主侧必须具有静态/进程级生命周期（不能放在栈帧上）；宿主也只应对桥接已装入的那一份 `Monitor_Base.dll`（`GetModuleHandleA`）挂接，切勿二次 `LoadLibrary`。',
             '( ProviderView )', 'AttachOk',
             ['ProviderView String ProvSlot Unlimited Common', 'AttachOk Bool 0 Unlimited Login']),
            ('MonitorSetPlan', 'ElementOrderSet', 'UIntSet', 'MonitorSetPlanFunction',
             '配置或替换监控阈值判定规则计划表',
             '[0] RuleOrder（Order：监控规则条目序列，每条含指标键、比较算子、阈值与级别）',
             'UIntSet（解析通过并正式生效的规则条数）',
             '整体原子替换当前生效的规则集，非法规则条目自动过滤不致崩溃。',
             '( RuleListOrd )', 'ActiveRulesU',
             ['RuleListOrd String RulesSlot Unlimited Common', 'ActiveRulesU UInt 101 Unlimited Login']),
            ('MonitorGetPlan', 'NullElementSet', 'ElementOrderSet', 'MonitorGetPlanFunction',
             '回读当前生效的监控规则计划表快照',
             'EmptyElement（空定义域）',
             'ElementOrderSet（当前生效的全部规则条目序列深拷贝）',
             '只读快照，供前端监控面板或审计方案核对当前阈值配置。',
             'EmptyElement', 'PlanOrd',
             ['EmptyElement EmptyElement Null Unlimited Common', 'PlanOrd String PlanSlot Unlimited Login']),
            ('MonitorSetSelect', 'ElementOrderSet', 'BoolSet', 'MonitorSetSelectFunction',
             '设置监控变量白名单与量纲掩码筛选器（v2 按需采集）',
             '[0] SelectOrder（Order：`{白名单指标键序, 量纲掩码 UInt}`）',
             'BoolSet（筛选器设置成功返回 true）',
             '在指标规模较大时仅采集并评估命中白名单或指定量纲的变量，降低高频轮询开销。',
             '( FilterSpecOrd )', 'SelOk',
             ['FilterSpecOrd String FilterSlot Unlimited Common', 'SelOk Bool 0 Unlimited Login']),
            ('MonitorGetSelect', 'NullElementSet', 'ElementOrderSet', 'MonitorGetSelectFunction',
             '回读当前设置的监控变量筛选器配置',
             'EmptyElement（空定义域）',
             'ElementOrderSet（2 槽序：`{白名单键序, 量纲掩码 UInt}`）',
             '与 `MonitorSetSelect` 对称的只读配置回读原语。',
             'EmptyElement', 'CurSelOrd',
             ['EmptyElement EmptyElement Null Unlimited Common', 'CurSelOrd String CurSelSlot Unlimited Login']),
            ('MonitorSample', 'NullElementSet', 'ElementOrderSet', 'MonitorSampleFunction',
             '经已挂接的 Provider 即时采集一帧受监控指标样本（不触发告警入队）',
             'EmptyElement（空定义域）',
             'ElementOrderSet（采样结果条目序列，每项含目标作用域、指标键、当前数值与时间戳）',
             '纯观测采样：不推进告警序号、不改写告警历史，未挂接 Provider 时安全返回空序。',
             'EmptyElement', 'SampleOrd',
             ['EmptyElement EmptyElement Null Unlimited Common', 'SampleOrd String SampleSlot Unlimited Login']),
            ('MonitorEvaluate', 'NullElementSet', 'UIntSet', 'MonitorEvaluateFunction',
             '执行单步监控闭环：采集一帧指标 + 按生效规则逐条判定 + 将违例追加至告警队列',
             'EmptyElement（空定义域）',
             'UIntSet（本轮评估新触发并追加的告警条数）',
             '既可由 `.lan` 方案（如 `MonitorRound.lan`）显式编排调度，也可由 daemon 节拍器周期触发；内部互斥保护，多线程安全。',
             'EmptyElement', 'AddedAlertsU',
             ['EmptyElement EmptyElement Null Unlimited Common', 'AddedAlertsU UInt 101 Unlimited Login']),
            ('MonitorReport', 'ElementOrderSet', 'ElementOrderSet', 'MonitorReportFunction',
             '按告警序号游标增量拉取已触发的告警记录序列',
             '空定义域或 `[0] SinceSeq（UInt：仅拉取序号大于 SinceSeq 的新增告警）`',
             'ElementOrderSet（告警记录序列，每项含 seq、指标键、实测值、阈值与级别）',
             '只读增量游标语义，不销毁历史记录（清理走 `MonitorReset`）。',
             '( SinceSeqU )', 'AlertOrd',
             ['SinceSeqU UInt 0 Unlimited Common', 'AlertOrd String AlertSlot Unlimited Login']),
            ('MonitorStatus', 'NullElementSet', 'ElementOrderSet', 'MonitorStatusFunction',
             '读取监控子系统整体状态摘要（Provider 挂接态、规则数、累计采样轮次与累计告警数）',
             'EmptyElement（空定义域）',
             'ElementOrderSet（状态摘要序列）',
             '轻量级健康自检接口，常数时间返回。',
             'EmptyElement', 'MonStatOrd',
             ['EmptyElement EmptyElement Null Unlimited Common', 'MonStatOrd String MonStatSlot Unlimited Login']),
            ('MonitorReset', 'NullElementSet', 'BoolSet', 'MonitorResetFunction',
             '清空监控库内已配置的规则表、筛选器与历史告警队列（保留 Provider 挂接）',
             'EmptyElement（空定义域）',
             'BoolSet（重置完成返回 true）',
             '用于测试案例收尾或监控策略全量重装前的干净复位，不会断开 `MonitorAttachProvider` 已注入的宿主回调表。',
             'EmptyElement', 'ResetOk',
             ['EmptyElement EmptyElement Null Unlimited Common', 'ResetOk Bool 0 Unlimited Login']),
        ],
    },
    {
        'project': 'UiFrame_Base-Project',
        'module': 'UiFrame_Base',
        'kb': 'UiFrame_KRS（界面框架知识库，私域偏移 0x3C0000，入口 66195）',
        'dll': 'UiFrame_Base.dll（全部 8 个原语均经 SvcUmsFwdTable 同模块转发）',
        'completeness': (
            '负责纯声明式、零渲染依赖的界面结构树构造与校验：内置标准 IDE 骨架（Ide）、紧凑缩进 DSL 解析（FromSpec）、'
            '任意二维 DSV 数据表自动转交互表格树（FromTable）、结构自洽性校验（Validate）、DFS 展平与按 Id 检索（Flatten / Find），'
            '以及向问答流图按节点投递 `ui/<Kind>/<Id>` 启发性子问题（Inspire），与下游 `UiRender_Base` 形成清晰的「结构模型 ↔ 绘制后端」解耦。'
        ),
        'maps': [
            ('UiFrameVersion', 'NullElementSet', 'NullElementSet', 'UiFrameVersionFunction',
             '返回界面框架知识库版本标识流',
             'EmptyElement（忽略输入）', '字节流元素（版本字符串流）',
             '零依赖桥接探针。',
             'EmptyElement', 'VerS',
             ['EmptyElement EmptyElement Null Unlimited Common', 'VerS String VerSlot Unlimited Login']),
            ('UiFrameIde', 'NullElementSet', 'ElementOrderSet', 'UiFrameIdeFunction',
             '构造与前端工作台同构的标准四区 IDE 界面根节点树（活动栏/侧栏/编辑区/底部面板）',
             'EmptyElement（空定义域）',
             'ElementOrderSet（层次化 UI 节点树根元素）',
             '开箱即用的标准宿主布局模板，可直接喂给 `UiFrameValidate` 校验或 `UiRenderTree` 渲染。',
             'EmptyElement', 'IdeTree',
             ['EmptyElement EmptyElement Null Unlimited Common', 'IdeTree String TreeSlot Unlimited Login']),
            ('UiFrameFromSpec', 'ElementOrderSet', 'ElementOrderSet', 'UiFrameFromSpecFunction',
             '将紧凑缩进文本 DSL 解析构造为层次化界面节点树',
             '[0] SpecText（Stream：按行缩进表示父子层级的 `<Kind> <Id> [Title] [k=v ...]` 描述流）',
             'ElementOrderSet（解析生成的根节点树）',
             '纯函数无全局副作用，让 `.lan` 脚本仅凭一段多行字符串常量即可声明复杂窗口层级。',
             '( SpecDslS )', 'SpecTree',
             ['SpecDslS String Window_main_Demo Unlimited Common', 'SpecTree String SpecTreeSlot Unlimited Login']),
            ('UiFrameFromTable', 'ElementOrderSet', 'ElementOrderSet', 'UiFrameFromTableFunction',
             '将制表符分隔（DSV）二维文本直接绑定构造为可点击交互的 Table 界面节点树',
             '[0] TableId（Stream：表格节点 Id）；[1] DsvText（Stream：`\\n` 分行、`\\t` 分列、首行表头的文本流，可直接接 `UiDataFetch` 输出）；[2] ActionSpec（Stream，可选：形如 `"name:kb.open:"` 的可点击列命令前缀规则）',
             'ElementOrderSet（Table 节点树，命中 ActionSpec 的单元格自动生成带 `cmd` 属性的 Button 子节点）',
             '打通「后端取数 → 界面呈现 → 点击回传命令」的数据驱动闭环，无需为每张业务表手写循环控件脚本。',
             '( TblIdS DsvTextS ClickRuleS )', 'TableTree',
             ['TblIdS String KbTable Unlimited Common', 'DsvTextS String id\tname Unlimited Common',
              'ClickRuleS String name:kb.open: Unlimited Common', 'TableTree String TblTreeSlot Unlimited Login']),
            ('UiFrameValidate', 'ElementOrderSet', 'ElementOrderSet', 'UiFrameValidateFunction',
             '对界面节点树执行结构合法性、Id 唯一性与父子嵌套约束校验',
             '[0] NodeTree（待校验的界面节点树根元素）',
             'ElementOrderSet（3 槽序：`[0] ok:Bool, [1] nodes:UInt（节点总数）, [2] errors:Order<Stream>（错误明细列表）`）',
             '在送入渲染器前静态拦截重复 Id、非法容器嵌套或损坏槽位，错误列表逐条可读。',
             '( IdeTree )', 'ValReport',
             ['IdeTree String TreeSlot Unlimited Common', 'ValReport String ValRepSlot Unlimited Login']),
            ('UiFrameFlatten', 'ElementOrderSet', 'ElementOrderSet', 'UiFrameFlattenFunction',
             '按深度优先（DFS）前序遍历将界面节点树展平为线性摘要列表',
             '[0] NodeTree（界面节点树根元素）',
             'ElementOrderSet（每项为 `{Kind:Stream, Id:Stream, Depth:UInt, Path:Stream}` 的 4 槽序）',
             '便于脚本按序审计界面树结构、统计特定控件数量或导出大纲快照。',
             '( IdeTree )', 'FlatList',
             ['IdeTree String TreeSlot Unlimited Common', 'FlatList String FlatSlot Unlimited Login']),
            ('UiFrameFind', 'ElementOrderSet', 'ElementOrderSet', 'UiFrameFindFunction',
             '在界面节点树中按控件 `Id` 递归检索目标子树节点',
             '[0] NodeTree（界面节点树根元素）；[1] TargetId（Stream：待查找的控件 Id 字符串流）',
             'ElementOrderSet（2 槽序：`[0] found:Bool, [1] node:Element（命中节点的深拷贝，未命中为空）`）',
             '返回独立拷贝而非内部裸指针，安全隔离后续局部变换。',
             '( IdeTree TargetIdS )', 'FindRes',
             ['IdeTree String TreeSlot Unlimited Common', 'TargetIdS String sidebar Unlimited Common',
              'FindRes String FindSlot Unlimited Login']),
            ('UiFrameInspire', 'ElementOrderSet', 'UIntSet', 'UiFrameInspireFunction',
             '遍历界面节点树并将尚未派发的业务区域作为 `ui/<Kind>/<Id>` 启发性问题投递入引擎',
             '[0] Engine（KRSPollingDrivenZero 引擎实例）；[1] NodeTree（界面节点树，成功后就地标记 Inspire 已投递位）',
             'UIntSet（本次新投递进问答流图的启发性节点个数）',
             '自带去重幂等位（Inspire flag）：同一棵树重复调用返回 0，不会重复抛出相同面板的构建任务。',
             '( Engine IdeTree )', 'PostedCountU',
             ['Engine SuperIndex 2 Unlimited Common', 'IdeTree String TreeSlot Unlimited Common',
              'PostedCountU UInt 101 Unlimited Login']),
        ],
    },
    {
        'project': 'UiRender_Base-Project',
        'module': 'UiRender_Base',
        'kb': 'UiRender_KRS（界面渲染知识库，私域偏移 0x3D0000，入口 66196）',
        'dll': 'UiRender_Base.dll（经 SvcUmsFwdTable 同模块转发 + 宿主 QaUiRenderSetUms 注入 UMS 桥）',
        'completeness': (
            '作为 `UiFrame_Base` 声明树到 `ImGuiCore_Base` 绘制原语之间的解释器层，刻意不静态链接 ImGui，仅通过宿主注入的 UMS 回调按名调用 ImGui 原语；'
            '提供整树渲染（Tree）、状态诊断（Status）、交互命令队列拉取与清空（Commands / ClearCmds）以及控件屏幕矩形反查（ItemRect，支撑 DPI 无关的自动化点击验收）6 个完备原语。'
        ),
        'maps': [
            ('UiRenderVersion', 'NullElementSet', 'NullElementSet', 'UiRenderVersionFunction',
             '返回界面渲染知识库版本标识流',
             'EmptyElement（忽略输入）', '字节流元素（版本字符串流）',
             '无状态桥接探针。',
             'EmptyElement', 'VerS',
             ['EmptyElement EmptyElement Null Unlimited Common', 'VerS String VerSlot Unlimited Login']),
            ('UiRenderTree', 'ElementOrderSet', 'ElementOrderSet', 'UiRenderTreeFunction',
             '在指定 ImGui 上下文当前帧内递归解释渲染一棵 `UiFrame` 界面节点树',
             '[0] GuiCtxHandle（UInt：已处于 NewFrame 帧内的 ImGui 上下文句柄）；[1] NodeTree（`UiFrame` 产出的界面节点树）',
             'ElementOrderSet（渲染报告序：含已绘制节点数、跳过未知 Kind 数、触发按钮数与错误码）',
             '可观测降级设计：遇到未支持的控件 Kind 不静默丢弃也不崩溃，而是计入 `skipped` 计数并记录名称；若宿主未调用 `QaUiRenderSetUms` 注入 UMS 桥则显式返回 `NoContext(12)` 错误码。',
             '( GuiCtx IdeTree )', 'RenderRep',
             ['GuiCtx UInt 1 Unlimited Common', 'IdeTree String TreeSlot Unlimited Common',
              'RenderRep String RepSlot Unlimited Login']),
            ('UiRenderStatus', 'NullElementSet', 'ElementOrderSet', 'UiRenderStatusFunction',
             '读取渲染器累计渲染帧数、挂起交互命令数、UMS 桥就绪态与最近一次错误码',
             'EmptyElement（空定义域）',
             'ElementOrderSet（状态诊断序）',
             '排障首选原语：可立即区分「UMS 桥未注入」「句柄不在帧内」与「正常渲染零告警」。',
             'EmptyElement', 'RenderStat',
             ['EmptyElement EmptyElement Null Unlimited Common', 'RenderStat String StatSlot Unlimited Login']),
            ('UiRenderCommands', 'NullElementSet', 'ElementOrderSet', 'UiRenderCommandsFunction',
             '读取渲染期间用户（或注入点击）触发的交互命令键队列',
             'EmptyElement（空定义域）',
             'ElementOrderSet（`Order<Stream>`：每项为一条由 Button `cmd` 属性触发的命令字符串流，如 `"kb.open:Math_KRS"`）',
             '将即时模式 GUI 的瞬态布尔点击转化为脚本可在帧后从容路由的命令队列；配合 `UiRenderClearCmds` 完成单帧事件消费。',
             'EmptyElement', 'CmdList',
             ['EmptyElement EmptyElement Null Unlimited Common', 'CmdList String CmdListSlot Unlimited Login']),
            ('UiRenderClearCmds', 'NullElementSet', 'BoolSet', 'UiRenderClearCmdsFunction',
             '清空渲染器当前累积的交互命令队列',
             'EmptyElement（空定义域）',
             'BoolSet（清空完成返回 true）',
             '通常在每帧消费完 `UiRenderCommands` 后调用，防止上一帧点击命令在下一帧被重复分发。',
             'EmptyElement', 'ClearOk',
             ['EmptyElement EmptyElement Null Unlimited Common', 'ClearOk Bool 0 Unlimited Login']),
            ('UiRenderItemRect', 'ElementOrderSet', 'ElementOrderSet', 'UiRenderItemRectFunction',
             '按控件 `Id` 查询最近一次渲染采集到的屏幕包围盒矩形坐标',
             '[0] ItemId（Stream：目标控件在 `UiFrame` 树中的 `Id` 字符串流）',
             'ElementOrderSet（5 槽序：`[0] found:Bool, [1] x0:Double, [2] y0:Double, [3] x1:Double, [4] y1:Double`）',
             '消除自动化 UI 回归对硬编码像素坐标的脆弱依赖：先渲染一帧采集真实布局矩形，再取中心点喂给 `ImGuiInjectClick`，天然免疫字体/边距/DPI 变化。',
             '( ItemIdS )', 'RectOrd',
             ['ItemIdS String btn_submit Unlimited Common', 'RectOrd String RectSlot Unlimited Login']),
        ],
    },
    {
        'project': 'ImGuiWidget_Base-Project',
        'module': 'ImGuiWidget_Base',
        'kb': 'ImGuiWidget_KRS（ImGui 控件指令知识库，私域偏移 0x360000，入口 66181）',
        'dll': 'ImGuiWidget_Base.dll（零 imgui 依赖，经 SvcUmsFwdTable 同模块转发）',
        'completeness': (
            '提供与具体渲染后端解耦的中立二进制控件指令块编解码（`[u32 指令数]{[u32 控键码][u32 参数数][{类型,长度,载荷}×P]}×N`），'
            '由 `WidgetEncodeCmd`、`WidgetDecodeCmd` 与 `ImGuiWidgetVersion` 3 个原语构成自包含编解码代数。'
        ),
        'maps': [
            ('ImGuiWidgetVersion', 'NullElementSet', 'NullElementSet', 'ImGuiWidgetVersionFunction',
             '返回控件指令层版本标识流 `"imgui-widget/0.3"`',
             'EmptyElement（忽略输入）', '字节流元素（`"imgui-widget/0.3\\0"`）',
             '零 ImGui 上下文依赖的桥接探针。',
             'EmptyElement', 'VerS',
             ['EmptyElement EmptyElement Null Unlimited Common', 'VerS String VerSlot Unlimited Login']),
            ('WidgetEncodeCmd', 'ElementOrderSet', 'NullElementSet', 'WidgetEncodeCmdFunction',
             '将控键码与类型化参数序列编码为中立二进制控件指令块字节流',
             '[0] CmdCode（UInt：控件指令操作码）；[1..N] Params（各类型参数元素：UInt/Int/Double/Bool/Stream）',
             '字节流元素（含前导 u32 指令计数与完整参数 TLV 载荷的紧凑字节块）',
             '自动回填参数个数并按字节对齐序列化，产出的字节块可跨语境存储或交由解码器校验回放。',
             '( CmdCodeU LabelS )', 'CmdBlob',
             ['CmdCodeU UInt 1 Unlimited Common', 'LabelS String ClickMe Unlimited Common',
              'CmdBlob String BlobSlot Unlimited Login']),
            ('WidgetDecodeCmd', 'ElementOrderSet', 'NullElementSet', 'WidgetDecodeCmdFunction',
             '解析并校验控件指令块字节流的完整性，返回指令总数与首条控键码',
             '[0] CmdBlob（Stream：`WidgetEncodeCmd` 产出的二进制指令块）',
             'ElementOrderSet（2 槽序：`[0] cmdCount:UInt, [1] firstCmdCode:UInt`；若长度越界或类型码非法则返回 false）',
             '内置严格边界检查（`Off + 8 + L <= Size_`），任何截断或畸形字节块均在解码期安全拦截，绝不越界读。',
             '( CmdBlob )', 'DecSummary',
             ['CmdBlob String BlobSlot Unlimited Common', 'DecSummary String DecSlot Unlimited Login']),
        ],
    },
    {
        'project': 'ImGuiTheme_Base-Project',
        'module': 'ImGuiTheme_Base',
        'kb': 'ImGuiTheme_KRS（ImGui 主题知识库，私域偏移 0x370000，入口 66182）',
        'dll': 'ImGuiTheme_Base.dll（零 imgui 依赖，经 SvcUmsFwdTable 同模块转发）',
        'completeness': (
            '专注管理界面配色表（`[u32 N]{[u32 槽码][u32 ARGB]}×N`）与样式变量表（`[u32 N]{[u32 变量码][f64 值]}×N`），'
            '内置 Dark（0，与前端 `#10141a` 同调）/ Light（1）/ HighContrast（2，高对比无圆角）三套预设及按槽检索，3 个原语零渲染耦合。'
        ),
        'maps': [
            ('ImGuiThemeVersion', 'NullElementSet', 'NullElementSet', 'ImGuiThemeVersionFunction',
             '返回主题知识库版本标识流 `"imgui-theme/0.4"`',
             'EmptyElement（忽略输入）', '字节流元素（`"imgui-theme/0.4\\0"`）',
             '零依赖连通性探针。',
             'EmptyElement', 'VerS',
             ['EmptyElement EmptyElement Null Unlimited Common', 'VerS String VerSlot Unlimited Login']),
            ('ThemeBuildPreset', 'ElementOrderSet', 'NullElementSet', 'ThemeBuildPresetFunction',
             '按预设编号构建完整主题数据包（配色字节流 + 样式变量字节流）',
             '[0] PresetId（UInt：`0=Dark` 默认深色，`1=Light` 浅色，`2=HighContrast` 高对比；未知值自动回退 Dark）',
             'ElementOrderSet（4 槽序：`[0] colorCount:UInt, [1] varCount:UInt, [2] colorBlob:Stream, [3] styleVarBlob:Stream`）',
             '纯数据生成，不触碰 `GImGui` 全局上下文，生成的配色流可交由 `ThemeLookupColor` 查询或逐项应用到 `ImGuiSetStyleColor`。',
             '( PresetIdU )', 'ThemePkg',
             ['PresetIdU UInt 0 Unlimited Common', 'ThemePkg String ThemePkgSlot Unlimited Login']),
            ('ThemeLookupColor', 'ElementOrderSet', 'NullElementSet', 'ThemeLookupColorFunction',
             '在主题配色字节流中按颜色槽码检索对应的 32 位 ARGB 颜色值',
             '[0] ColorBlob（Stream：`ThemeBuildPreset` 产出的第 2 槽配色流）；[1] SlotCode（UInt：颜色槽编号，如 `2=WindowBg`）',
             'UInt 元素（命中返回 32 位 `0xAARRGGBB` 无符号整数；未命中或流损坏安全返回 `0`）',
             '内置 `ThemeDecoder` 长度边界校验，O(N) 扫描无动态泄漏。',
             '( ColorBlob SlotCodeU )', 'ArgbU',
             ['ColorBlob String ColorBlobSlot Unlimited Common', 'SlotCodeU UInt 2 Unlimited Common',
              'ArgbU UInt 101 Unlimited Login']),
        ],
    },
]

# ImGuiCore_Base 54 个原语批量精确定义
IMGUI_CORE_MAPS = [
    ('ImGuiCoreVersion', 'NullElementSet', 'NullElementSet', 'ImGuiCoreVersionFunction',
     '返回 ImGui 核心库版本标识流 `"imgui-core/0.2"`', 'EmptyElement（忽略输入）', '字节流元素', 'EmptyElement', 'VerS'),
    ('ImGuiInit', 'ElementOrderSet', 'NullElementSet', 'ImGuiInitFunction',
     '创建 headless ImGuiContext 上下文并绑定创建线程与显示尺寸', '[0] Width:UInt；[1] Height:UInt；[2] Title:Stream（可选）', 'UInt 句柄（失败或重名返回 0）', '( WidthU HeightU TitleS )', 'WinHandle'),
    ('ImGuiDestroy', 'ElementOrderSet', 'NullElementSet', 'ImGuiDestroyFunction',
     '销毁指定句柄的 ImGuiContext 并从上下文表摘除', '[0] Handle:UInt', 'Bool（成功销毁返回 true）', '( WinHandle )', 'DestroyedB'),
    ('ImGuiIsValid', 'ElementOrderSet', 'NullElementSet', 'ImGuiIsValidFunction',
     '检查 ImGui 上下文句柄是否存活有效（不校验线程 ID）', '[0] Handle:UInt', 'Bool（有效返回 true）', '( WinHandle )', 'ValidB'),
    ('ImGuiNewFrame', 'ElementOrderSet', 'NullElementSet', 'ImGuiNewFrameFunction',
     '开启新绘制帧（前置：已 Init 且当前不在未闭合帧内）', '[0] Handle:UInt', 'Bool（成功进入 FRAME 态返回 true，重入未 Render 帧返回 false 且置错误码 3）', '( WinHandle )', 'FrameOk'),
    ('ImGuiRender', 'ElementOrderSet', 'NullElementSet', 'ImGuiRenderFunction',
     '结束当前绘制帧并生成 DrawData 绘制列表（前置：FRAME 态）', '[0] Handle:UInt', 'Bool（成功闭合帧返回 true）', '( WinHandle )', 'RenderedB'),
    ('ImGuiBegin', 'ElementOrderSet', 'NullElementSet', 'ImGuiBeginFunction',
     '在当前帧开启具名窗口容器（须与 ImGuiEnd 成对调用）', '[0] Handle:UInt；[1] Title:Stream；[2] Flags:UInt（可选）', 'Bool（窗口可见且未折叠返回 true）', '( WinHandle TitleS )', 'WinVisB'),
    ('ImGuiEnd', 'ElementOrderSet', 'NullElementSet', 'ImGuiEndFunction',
     '闭合当前窗口容器（与 ImGuiBegin 配对）', '[0] Handle:UInt', 'Bool（成功闭合返回 true）', '( WinHandle )', 'EndOk'),
    ('ImGuiSetNextSize', 'ElementOrderSet', 'NullElementSet', 'ImGuiSetNextSizeFunction',
     '预设下一个窗口或子区域的初始像素宽高', '[0] Handle:UInt；[1] Width:UInt/Double；[2] Height:UInt/Double', 'Bool', '( WinHandle WidthU HeightU )', 'SizeOk'),
    ('ImGuiText', 'ElementOrderSet', 'NullElementSet', 'ImGuiTextFunction',
     '在当前窗口内输出纯文本行（不做格式化占位解析，防格式串漏洞）', '[0] Handle:UInt；[1] Text:Stream', 'Bool', '( WinHandle TextS )', 'TxtOk'),
    ('ImGuiTextFmt', 'ElementOrderSet', 'NullElementSet', 'ImGuiTextFmtFunction',
     '按受控格式模板输出带单个浮点/数值参数的格式化文本', '[0] Handle:UInt；[1] Fmt:Stream；[2] Val:Double/UInt', 'Bool', '( WinHandle FmtS ValU )', 'FmtOk'),
    ('ImGuiTextColored', 'ElementOrderSet', 'BoolSet', 'ImGuiTextColoredFunction',
     '以指定 32 位 RGBA/ARGB 颜色输出着色文本行', '[0] Handle:UInt；[1] ColorUInt:UInt；[2] Text:Stream', 'BoolSet', '( WinHandle ColorU TextS )', 'ColTxtOk'),
    ('ImGuiTextSized', 'ElementOrderSet', 'BoolSet', 'ImGuiTextSizedFunction',
     '按指定字号缩放比例渲染标题或强调文本', '[0] Handle:UInt；[1] Scale:Double/UInt；[2] Text:Stream', 'BoolSet', '( WinHandle ScaleU TextS )', 'SzTxtOk'),
    ('ImGuiTextWrapped', 'ElementOrderSet', 'BoolSet', 'ImGuiTextWrappedFunction',
     '按当前容器可用宽度自动折行渲染长段落文本', '[0] Handle:UInt；[1] Text:Stream', 'BoolSet', '( WinHandle LongTextS )', 'WrapOk'),
    ('ImGuiSeparatorText', 'ElementOrderSet', 'BoolSet', 'ImGuiSeparatorTextFunction',
     '渲染带内嵌小标题文本的水平分组分隔线', '[0] Handle:UInt；[1] Label:Stream', 'BoolSet', '( WinHandle GroupTitleS )', 'SepTxtOk'),
    ('ImGuiButton', 'ElementOrderSet', 'NullElementSet', 'ImGuiButtonFunction',
     '渲染可点击按钮并返回本帧是否被点击命中', '[0] Handle:UInt；[1] Label:Stream；[2] Width:UInt（可选）；[3] Height:UInt（可选）', 'Bool（本帧完成点击释放命中时返回 true）', '( WinHandle BtnLabelS BtnW BtnH )', 'ClickedB'),
    ('ImGuiSelectable', 'ElementOrderSet', 'BoolSet', 'ImGuiSelectableFunction',
     '渲染列表/菜单可选择行并返回本帧选中状态', '[0] Handle:UInt；[1] Label:Stream；[2] Selected:Bool（可选）', 'BoolSet', '( WinHandle RowLabelS SelB )', 'PickedB'),
    ('ImGuiDummy', 'ElementOrderSet', 'BoolSet', 'ImGuiDummyFunction',
     '在布局流中插入指定宽高的空白占位块', '[0] Handle:UInt；[1] Width:UInt/Double；[2] Height:UInt/Double', 'BoolSet', '( WinHandle PadW PadH )', 'DummyOk'),
    ('ImGuiInputText', 'ElementOrderSet', 'NullElementSet', 'ImGuiInputTextFunction',
     '渲染单行文本输入框并返回编辑/提交后的字符串流', '[0] Handle:UInt；[1] Label:Stream；[2] InitText:Stream；[3] MaxLen:UInt', 'Stream（当前或提交后的文本流）', '( WinHandle LabelS InitS MaxLenU )', 'InputOutS'),
    ('ImGuiInputTextMultiline', 'ElementOrderSet', 'ElementOrderSet', 'ImGuiInputMultilineFunction',
     '渲染多行文本编辑区并返回当前内容与变更标志', '[0] Handle:UInt；[1] Label:Stream；[2] Text:Stream；[3] Width:UInt；[4] Height:UInt', 'ElementOrderSet（`{changed:Bool, text:Stream}`）', '( WinHandle LabelS BodyS AreaW AreaH )', 'MultiOut'),
    ('ImGuiCheckbox', 'ElementOrderSet', 'NullElementSet', 'ImGuiCheckboxFunction',
     '渲染布尔复选框并返回交互后的最新布尔值', '[0] Handle:UInt；[1] Label:Stream；[2] Checked:Bool', 'Bool（切换后的布尔状态）', '( WinHandle LabelS CurBool )', 'NextBool'),
    ('ImGuiSliderInt', 'ElementOrderSet', 'NullElementSet', 'ImGuiSliderIntFunction',
     '渲染有符号整数滑块控件并返回最新整数值', '[0] Handle:UInt；[1] Label:Stream；[2] Cur:Int；[3] Min:Int；[4] Max:Int', 'Int（拖动后的当前值）', '( WinHandle LabelS CurI MinI MaxI )', 'NextI'),
    ('ImGuiSliderFloat', 'ElementOrderSet', 'NullElementSet', 'ImGuiSliderFloatFunction',
     '渲染双精度浮点滑块控件并返回最新浮点值', '[0] Handle:UInt；[1] Label:Stream；[2] Cur:Double；[3] Min:Double；[4] Max:Double', 'Double（拖动后的当前值）', '( WinHandle LabelS CurD MinD MaxD )', 'NextD'),
    ('ImGuiSeparator', 'ElementOrderSet', 'NullElementSet', 'ImGuiSeparatorFunction',
     '在当前布局容器中插入水平分隔线', '[0] Handle:UInt', 'Bool', '( WinHandle )', 'SepOk'),
    ('ImGuiSameLine', 'ElementOrderSet', 'NullElementSet', 'ImGuiSameLineFunction',
     '指示下一个控件与上一控件排在同一水平行', '[0] Handle:UInt；[1] Spacing:Double（可选，<0 使用默认间距）', 'Bool', '( WinHandle )', 'SameOk'),
    ('ImGuiIndent', 'ElementOrderSet', 'NullElementSet', 'ImGuiIndentFunction',
     '调整后续控件的水平缩进偏移（正数右缩进，负数反缩进）', '[0] Handle:UInt；[1] IndentW:Double', 'Bool', '( WinHandle IndentW )', 'IndOk'),
    ('ImGuiTree', 'ElementOrderSet', 'NullElementSet', 'ImGuiTreeFunction',
     '创建可折叠树节点（返回 true 时须在子树绘制结束后调用 ImGuiTreePop）', '[0] Handle:UInt；[1] Label:Stream', 'Bool（展开态返回 true）', '( WinHandle NodeLabelS )', 'ExpandedB'),
    ('ImGuiTreePop', 'ElementOrderSet', 'NullElementSet', 'ImGuiTreePopFunction',
     '闭合已展开的树节点作用域（与 ImGuiTree 配对）', '[0] Handle:UInt', 'Bool', '( WinHandle )', 'PopOk'),
    ('ImGuiTable', 'ElementOrderSet', 'BoolSet', 'ImGuiTableFunction',
     '开启多列结构化表格容器（返回 true 时须配对调用 ImGuiEndTable）', '[0] Handle:UInt；[1] TableId:Stream；[2] Columns:UInt；[3] Flags:UInt（可选）', 'BoolSet', '( WinHandle TblIdS ColCntU )', 'TblOpenB'),
    ('ImGuiEndTable', 'ElementOrderSet', 'BoolSet', 'ImGuiEndTableFunction',
     '闭合当前表格容器（与 ImGuiTable 配对）', '[0] Handle:UInt', 'BoolSet', '( WinHandle )', 'TblEndB'),
    ('ImGuiTableNextRow', 'ElementOrderSet', 'BoolSet', 'ImGuiTableNextRowFunction',
     '在当前打开的表格中推进到下一数据行', '[0] Handle:UInt；[1] RowFlags:UInt（可选）', 'BoolSet', '( WinHandle )', 'RowOk'),
    ('ImGuiTableNextCol', 'ElementOrderSet', 'BoolSet', 'ImGuiTableNextColFunction',
     '在当前表格行中推进到下一单元格列', '[0] Handle:UInt', 'BoolSet（该列可见返回 true）', '( WinHandle )', 'ColOk'),
    ('ImGuiBeginTabBar', 'ElementOrderSet', 'BoolSet', 'ImGuiBeginTabBarFunction',
     '开启标签页栏容器（返回 true 时须配对 ImGuiEndTabBar）', '[0] Handle:UInt；[1] TabBarId:Stream', 'BoolSet', '( WinHandle TabBarIdS )', 'BarOpenB'),
    ('ImGuiEndTabBar', 'ElementOrderSet', 'BoolSet', 'ImGuiEndTabBarFunction',
     '闭合当前标签页栏容器', '[0] Handle:UInt', 'BoolSet', '( WinHandle )', 'BarEndB'),
    ('ImGuiBeginTabItem', 'ElementOrderSet', 'BoolSet', 'ImGuiBeginTabItemFunction',
     '声明单个标签页项（激活选中返回 true，且须配对 ImGuiEndTabItem）', '[0] Handle:UInt；[1] TabLabel:Stream', 'BoolSet', '( WinHandle TabLabelS )', 'TabActiveB'),
    ('ImGuiEndTabItem', 'ElementOrderSet', 'BoolSet', 'ImGuiEndTabItemFunction',
     '闭合当前选中的标签页内容作用域', '[0] Handle:UInt', 'BoolSet', '( WinHandle )', 'TabEndB'),
    ('ImGuiSplitter', 'ElementOrderSet', 'UIntSet', 'ImGuiSplitterFunction',
     '渲染可拖拽水平/垂直分割条并返回调整后的首区像素尺寸', '[0] Handle:UInt；[1] Id:Stream；[2] Vertical:Bool/UInt；[3] Size1:UInt', 'UIntSet（更新后的分区尺寸）', '( WinHandle SplitIdS VertU Size1U )', 'NewSize1U'),
    ('ImGuiBeginChild', 'ElementOrderSet', 'BoolSet', 'ImGuiBeginChildFunction',
     '开启带独立滚动与裁剪区的子面板容器（须无条件配对 ImGuiEndChild）', '[0] Handle:UInt；[1] Width:UInt；[2] Height:UInt；[3] Flags:UInt；[4] ChildId:Stream', 'BoolSet', '( WinHandle SubW SubH SubFlags SubIdS )', 'ChildVisB'),
    ('ImGuiEndChild', 'ElementOrderSet', 'BoolSet', 'ImGuiEndChildFunction',
     '闭合当前子面板容器（与 ImGuiBeginChild 配对）', '[0] Handle:UInt', 'BoolSet', '( WinHandle )', 'ChildEndB'),
    ('ImGuiSetStyleColor', 'ElementOrderSet', 'BoolSet', 'ImGuiSetStyleColorFunction',
     '修改当前上下文指定 ImGuiCol 颜色槽的 RGBA/ARGB 配色', '[0] Handle:UInt；[1] ColIdx:UInt；[2] ColorARGB:UInt', 'BoolSet', '( WinHandle ColIdxU ArgbU )', 'StyleColOk'),
    ('ImGuiSetStyleVar', 'ElementOrderSet', 'BoolSet', 'ImGuiSetStyleVarFunction',
     '修改当前上下文指定 ImGuiStyleVar 样式变量的数值（圆角/内边距/透明度等）', '[0] Handle:UInt；[1] VarIdx:UInt；[2] Val:Double/UInt', 'BoolSet', '( WinHandle VarIdxU ValU )', 'StyleVarOk'),
    ('ImGuiItemRect', 'ElementOrderSet', 'ElementOrderSet', 'ImGuiItemRectFunction',
     '读取当前帧上一个刚绘制完的控件在屏幕空间中的最小/最大矩形坐标', '[0] Handle:UInt', 'ElementOrderSet（`{x0:Double, y0:Double, x1:Double, y1:Double}`）', '( WinHandle )', 'LastRectOrd'),
    ('ImGuiFrameStats', 'ElementOrderSet', 'NullElementSet', 'ImGuiFrameStatsFunction',
     '读取上一已完成帧的绘制统计（帧号、顶点数、索引数、CmdList 数）', '[0] Handle:UInt', 'ElementOrderSet（4 槽 UInt 统计序；首帧返回全 0）', '( WinHandle )', 'StatsOrd'),
    ('ImGuiDrawLayer', 'ElementOrderSet', 'BoolSet', 'ImGuiDrawLayerFunction',
     '切换后续矢量绘制指令的目标图层（窗口前景/背景/画布层）', '[0] Handle:UInt；[1] LayerMode:UInt', 'BoolSet', '( WinHandle LayerU )', 'LayerOk'),
    ('ImGuiCanvasInput', 'ElementOrderSet', 'ElementOrderSet', 'ImGuiCanvasInputFunction',
     '开辟指定宽高的交互画布区并捕获鼠标悬停、拖拽与滚轮状态', '[0] Handle:UInt；[1] CanvasId:Stream；[2] Width:UInt；[3] Height:UInt', 'ElementOrderSet（画布原点坐标与鼠标交互状态序）', '( WinHandle CanvasIdS CanvasW CanvasH )', 'CanvasState'),
    ('ImGuiDrawLine', 'ElementOrderSet', 'BoolSet', 'ImGuiDrawLineFunction',
     '在当前窗口/画布 DrawList 上绘制抗锯齿矢量线段', '[0] Handle:UInt；[1] X1；[2] Y1；[3] X2；[4] Y2；[5] ColorARGB:UInt；[6] Thickness（可选）', 'BoolSet', '( WinHandle X1U Y1U X2U Y2U ColorU )', 'LineOk'),
    ('ImGuiDrawCircle', 'ElementOrderSet', 'BoolSet', 'ImGuiDrawCircleFunction',
     '在当前 DrawList 上绘制空心或实心矢量圆', '[0] Handle:UInt；[1] CX；[2] CY；[3] Radius；[4] ColorARGB:UInt；[5] Filled:Bool/UInt（可选）', 'BoolSet', '( WinHandle CXU CYU RadU ColorU )', 'CircleOk'),
    ('ImGuiDrawTriangle', 'ElementOrderSet', 'BoolSet', 'ImGuiDrawTriangleFunction',
     '在当前 DrawList 上绘制空心或实心矢量三角形（流图箭头绘制基元）', '[0] Handle:UInt；[1..6] X1,Y1,X2,Y2,X3,Y3；[7] ColorARGB:UInt', 'BoolSet', '( WinHandle X1U Y1U X2U Y2U X3U Y3U ColorU )', 'TriOk'),
    ('ImGuiDrawText', 'ElementOrderSet', 'BoolSet', 'ImGuiDrawTextFunction',
     '在当前 DrawList 的任意像素坐标处直接绘制矢量文本标注', '[0] Handle:UInt；[1] X；[2] Y；[3] ColorARGB:UInt；[4] Text:Stream', 'BoolSet', '( WinHandle PosXU PosYU ColorU LabelS )', 'DrawTxtOk'),
    ('ImGuiInjectMouse', 'ElementOrderSet', 'NullElementSet', 'ImGuiInjectMouseFunction',
     '向 headless 上下文输入队列注入鼠标移动与按键按下/抬起状态', '[0] Handle:UInt；[1] X:Double；[2] Y:Double；[3] Down:UInt（1=按下，0=抬起）', 'Bool', '( WinHandle MouseX MouseY DownU )', 'InjMouseOk'),
    ('ImGuiInjectClick', 'ElementOrderSet', 'NullElementSet', 'ImGuiInjectClickFunction',
     '在帧前向输入队列注入指定坐标的鼠标左键按下事件（配合下一帧 ImGuiInjectRelease 构成完整点击）', '[0] Handle:UInt；[1] X:Double；[2] Y:Double', 'Bool（允许在 NewFrame 之前调用）', '( WinHandle ClickX ClickY )', 'InjClickOk'),
    ('ImGuiInjectRelease', 'ElementOrderSet', 'NullElementSet', 'ImGuiInjectReleaseFunction',
     '在帧前向输入队列注入鼠标左键释放事件以触发按钮/可选项命中判定', '[0] Handle:UInt；[1] X:Double；[2] Y:Double', 'Bool', '( WinHandle ClickX ClickY )', 'InjRelOk'),
    ('ImGuiInjectChar', 'ElementOrderSet', 'NullElementSet', 'ImGuiInjectCharFunction',
     '向 headless 上下文输入队列注入单个 Unicode 字符输入事件（驱动 InputText 测试）', '[0] Handle:UInt；[1] Codepoint:UInt', 'Bool', '( WinHandle CharCodeU )', 'InjCharOk'),
    ('ImGuiInjectWheel', 'ElementOrderSet', 'NullElementSet', 'ImGuiInjectWheelFunction',
     '向 headless 上下文输入队列注入水平/垂直滚轮增量事件（驱动滚动与画布缩放测试）', '[0] Handle:UInt；[1] WheelX:Double；[2] WheelY:Double', 'Bool', '( WinHandle WheelX WheelY )', 'InjWheelOk'),
]

LIB_SPECS.append({
    'project': 'ImGuiCore_Base-Project',
    'module': 'ImGuiCore_Base',
    'kb': 'ImGuiCore_KRS（ImGui 核心知识库，私域偏移 0x350000，入口 66176）',
    'dll': 'ImGuiCore_Base.dll（全部 54 个原语均经 SvcUmsFwdTable 同模块转发，零跨模块堆释放风险）',
    'completeness': (
        '覆盖即时模式 GUI 的完整正交基：上下文与帧状态机（Init / Destroy / IsValid / NewFrame / Render / FrameStats）、'
        '窗口与复合布局（Begin / End / SetNextSize / BeginChild / EndChild / BeginTabBar..EndTabItem / Table..TableNextCol / Splitter / Tree / TreePop / SameLine / Indent / Separator / Dummy）、'
        '文本与交互控件（Text / TextFmt / TextColored / TextSized / TextWrapped / SeparatorText / Button / Selectable / Checkbox / SliderInt / SliderFloat / InputText / InputTextMultiline）、'
        '样式与坐标反查（SetStyleColor / SetStyleVar / ItemRect）、矢量画布（DrawLayer / CanvasInput / DrawLine / DrawCircle / DrawTriangle / DrawText）'
        '以及无窗口自动化回归必需的输入注入原语（InjectMouse / InjectClick / InjectRelease / InjectChar / InjectWheel）共 54 个原语。'
        '严格校验创建线程 ID 与 INIT↔FRAME 帧序状态机（违例置错误码 1..4 并安全返回 false，绝不崩溃）。'
    ),
    'maps': [
        (nm, ds, rs, fn, zh, dslots, rdesc,
         '线程亲和与帧状态机保护：除 Init / IsValid /CoreVersion 及帧前输入注入（InjectClick/Release/Mouse/Char/Wheel）外，其余绘制与布局原语均要求同线程且处于 `ImGuiNewFrame` 与 `ImGuiRender` 之间的 FRAME 态；违例返回 false 并记录 `ImGuiCoreLastErrorCode()`（1=句柄无效，2=线程不符，3=帧序错误，4=创建失败），支持纯 headless 无显示器回归。',
         ldom, lrng,
         ['WinHandle UInt 1 Unlimited Common', f'{lrng} UInt 101 Unlimited Login'])
        for (nm, ds, rs, fn, zh, dslots, rdesc, ldom, lrng) in IMGUI_CORE_MAPS
    ],
})

# Service_Base 全部原语（协议/知识库检视/路由表单计算/调试模拟原语）
SERVICE_MAPS = [
    # 1. 交换协议与逻辑门
    ('ServicePack', 'ElementOrderSet', 'ElementOrderSet', 'ServicePackFunction',
     '将类型标签（0..4）与内容元素封装为标准二元 TLV 类型包（TypedPackage）',
     '[0] Tag（UInt：`0=Empty, 1=Bool, 2=UInt, 3=Stream, 4=Order`）；[1] Content（对应内容元素）',
     'ElementOrderSet（2 槽类型包 `{TagUInt, ContentCopy}`）',
     '前后端零共享内存交换的数据基元，深拷贝内容元素保证生命周期独立。', '( TagU ContentS )', 'TypedPkg'),
    ('ServiceEncode', 'ElementOrderSet', 'NullElementSet', 'ServiceEncodeFunction',
     '将嵌套 TLV 类型包树序列化为紧凑二进制字节流（不含文件帧头）',
     '[0] TypedPkg（`ServicePack` 产出的根类型包）', '字节流元素（TLV 编码流）',
     '与 `ServiceDecode` 严格互逆，递归编码任意深度的 TagOrder 子树。', '( TypedPkg )', 'TlvBytes'),
    ('ServiceDecode', 'ElementOrderSet', 'ElementOrderSet', 'ServiceDecodeFunction',
     '将 TLV 二进制字节流反序列化还原为嵌套类型包树',
     '[0] TlvStream（字节流元素）', 'ElementOrderSet（还原后的根类型包；畸形或越界流安全返回空）',
     '内置帧长度边界核验，抵御截断或损坏输入。', '( TlvBytes )', 'DecodedPkg'),
    ('ServiceRequestNext', 'ElementOrderSet', 'ElementOrderSet', 'ServiceRequestNextFunction',
     '扫描服务交换目录认领序号最小的待处理请求文件（`.req`）并解码',
     '[0] ExchangeDir（Stream：交换目录路径）；[1] TimeoutMs（UInt：超时毫秒数，0 为单次非阻塞扫描）',
     'ElementOrderSet（3 槽序：`[0] hit:Bool, [1] reqPkg:TypedPackage, [2] reqPath:Stream`）',
     '原子认领防重放：按最小递增序号读取解码后立即删除 `.req` 文件，防止并发循环重复消费同一请求。', '( SvcDirS TimeoutU )', 'ClaimOrd'),
    ('ServiceRespond', 'ElementOrderSet', 'NullElementSet', 'ServiceRespondFunction',
     '从请求包提取 seq 并将响应三元组原子编码写入 `responses/<seq>.rsp`',
     '[0] ExchangeDir（Stream）；[1] ReqPkg（原请求类型包）；[2] RespOrder（`ServiceResponseMake` 产出的 `{okPkg, payloadPkg, errPkg}`）',
     'Bool（写盘并原子改名成功返回 true）',
     '采用先写 `.tmp` 临时文件再原子重命名为 `.rsp` 的协议，确保前端轮询绝不会读到半写文件；写完同时自动释放写门闩。', '( SvcDirS SvcPackage RespOrder )', 'RespDone'),
    ('ServiceField', 'ElementOrderSet', 'NullElementSet', 'ServiceFieldFunction',
     '从请求类型包中按保留名（`seq`/`op`/`params`）或参数名提取对应内容元素',
     '[0] ReqPkg（请求类型包）；[1] FieldName（Stream：字段名流）',
     '命中字段的解包内容元素（未命中返回空元素）',
     '统一屏蔽顶层帧头与 `params` 序偶表差异，脚本单节点即可提取任意请求实参。', '( SvcPackage FieldNameS )', 'FieldVal'),
    ('ServiceFieldSeq', 'ElementOrderSet', 'UIntSet', 'ServiceFieldSeqFunction',
     '从请求类型包或表单包中直接提取 32 位请求序号（`seq`）',
     '[0] Pkg（请求包或表单包）', 'UIntSet（请求序号 UInt，缺失返回 0）',
     '专为回执对账与表单流水号关联提供的无分配快速提取算子。', '( SvcPackage )', 'SeqU'),
    ('ServiceFieldEq', 'ElementOrderSet', 'NullElementSet', 'ServiceFieldEqFunction',
     '判定请求类型包中指定字段的字节内容是否与期望字面量完全相等',
     '[0] ReqPkg（请求类型包）；[1] FieldName（Stream）；[2] ExpectBytes（Stream）',
     'Bool（字节级完全匹配返回 true，否则返回 false）',
     '服务循环 `op` 路由分发的核心谓词，常与 `BootstrapPostIf` 组合使用。', '( SvcPackage OpFieldS PingLitS )', 'IsPingB'),
    ('ServiceOrderItem', 'ElementOrderSet', 'ElementOrderSet', 'ServiceOrderItemFunction',
     '按 UInt 下标从元素序列中提取子元素的深拷贝',
     '[0] OrderEle（目标序列元素）；[1] Index（UInt：4 字节零基下标）',
     '子元素深拷贝（越界或下标非 4 字节 UInt 时安全返回空）',
     '注意下标槽必须是 4 字节 UInt（不能传 2/3 字节裸 SuperIndex）。', '( ListOrd IdxU )', 'ItemCopy'),
    ('ServiceOrderItemKeep', 'ElementOrderSet', 'ElementOrderSet', 'ServiceOrderItemKeepFunction',
     '按 UInt 下标从元素序列中提取子元素并完整保留原序列不被消费清空',
     '[0] OrderEle（目标序列元素）；[1] Index（UInt：零基下标）',
     '子元素独立副本',
     '在需要对同一复合返回序多次提取不同槽位（如依次取第 0、1、2 槽）的脚本链中避免源序列被置空。', '( ListOrd IdxU )', 'KeptItem'),
    ('ServiceResponseMake', 'ElementOrderSet', 'ElementOrderSet', 'ServiceResponseMakeFunction',
     '将 `(ok, payloadPkg, errStream)` 组装为 `ServiceRespond` 所需的标准三槽响应序',
     '[0] OkBool（Bool）；[1] PayloadPkg（载荷类型包）；[2] ErrStream（错误描述字节流）',
     'ElementOrderSet（3 槽响应类型包序）',
     '自动为 `OkBool` 与 `ErrStream` 补齐 TagBool/TagStream 类型包外壳。', '( OkB PayPkg ErrS )', 'RespOrder'),
    ('ServiceOr', 'ElementOrderSet', 'NullElementSet', 'ServiceOrFunction',
     '对两个或序列中的布尔条件执行逻辑或（OR）归约',
     '[0] BoolA（Bool）；[1] BoolB（Bool）', 'Bool（任一为真返回 true）',
     '容忍空元素输入（空按 false 处理），用于多路路由汇聚门控。', '( CondA CondB )', 'AnyTrueB'),
    ('ServiceAnd', 'ElementOrderSet', 'NullElementSet', 'ServiceAndFunction',
     '对两个布尔条件执行逻辑与（AND）组合判定',
     '[0] BoolA（Bool）；[1] BoolB（Bool）', 'Bool（两者皆真返回 true）',
     '服务路由与门闩双重条件合取原语（如 `请求命中 && !WriteBusy`）。', '( CondA CondB )', 'BothTrueB'),
    ('ServiceNot', 'ElementOrderSet', 'NullElementSet', 'ServiceNotFunction',
     '对布尔元素执行逻辑非（NOT）取反',
     '[0] BoolIn（Bool）', 'Bool（取反结果）',
     '常用于将命中标志翻转为默认兜底分支触发条件。', '( CondA )', 'NotCondB'),
    ('ServiceUIntStr', 'ElementOrderSet', 'NullElementSet', 'ServiceUIntStrFunction',
     '将 32 位无符号整数（UInt）格式化为十进制 ASCII 字符串字节流（含结尾 NUL）',
     '[0] Val（UInt）', 'Stream（十进制数字文本流，如 `"42\\0"`）',
     '脚本向表单、报告或日志输出数值结果的标准桥接转换器。', '( ValU )', 'ValStrS'),
    # 2. 知识库访问、运行态检视与流图维护
    ('ServiceKBaseList', 'ElementOrderSet', 'ElementOrderSet', 'ServiceKBaseListFunction',
     '枚举内核当前已登记的全部知识库及其挂载语境状态（TagOrder 类型包）',
     '[0] CoreKRSManager；[1] CoreKRSDictionaries；[2] CoreCtxSI；[3] EES',
     'ElementOrderSet（TagOrder 类型包：每项含 `id, name, kind, mounted, context`）',
     '直接读取内核登记表实时语境槽而非扫盘，真实反映各库装载与挂载态。', '( Mgr Dicts CoreCtx EES )', 'KbListPkg'),
    ('ServiceKBaseObjects', 'ElementOrderSet', 'ElementOrderSet', 'ServiceKBaseObjectsFunction',
     '枚举指定已挂载语境内的全部意向性对象超索引与 ShowStream 名称列表',
     '[0] CtxSIUInt（UInt：目标语境编号）；[1] EES（总环境检索器）',
     'ElementOrderSet（TagOrder 类型包：`[{si, name}]`）',
     '直接遍历 SubEES 页表提取对象与 GBK->UTF-8 显示名，避免逐对象二次检索开销。', '( CtxU EES )', 'ObjListPkg'),
    ('ServiceKBaseObject', 'ElementOrderSet', 'ElementOrderSet', 'ServiceKBaseObjectFunction',
     '读取指定语境内单个意向性对象的完整 `<质性, 质料>` 序偶表并编码为 TLV 对象包',
     '[0] CtxSIUInt（UInt）；[1] ObjSIUInt（UInt）；[2] EES（总环境检索器）',
     'ElementOrderSet（TagOrder 对象包：`{si, name, size, pairs:[{q, t, v}]}`）',
     '结合 `SvcCollectMountedSIs` 真实挂载集合精准区分小尺寸质料是对象超索引引用还是普通字节值。', '( CtxU ObjU EES )', 'ObjDetailPkg'),
    ('KBOpFindLibrary', 'ElementOrderSet', 'NullElementSet', 'KBOpFindLibraryFunction',
     '面向脚本的知识库定位原语：按方案所属库（scope=0）或入口超索引解析已挂载语境号',
     '[0] Engine（零轮询机引擎）；[1] Scope（UInt：`0` 表示当前方案归属库，非 0 为目标库入口 SI）',
     'UInt（目标知识库在当前内核中的挂载语境编号 `CtxSI`，未找到返回 0）',
     '彻底取代按文件夹字符串查库的脆弱做法，与 `KBOpFindObject`、`KBOpFetch` 组成三步脚本读库闭环。', '( Engine ScopeU )', 'LibCtxU'),
    ('KBOpFindObject', 'ElementOrderSet', 'NullElementSet', 'KBOpFindObjectFunction',
     '在指定知识库语境内按对象名称（ShowStream 或 stable-id）定位意向性对象超索引',
     '[0] Engine；[1] CtxSI（UInt：`KBOpFindLibrary` 返回的语境号）；[2] ObjectName（Stream：目标对象名流）',
     'UInt（命中对象的超索引数值，未命中返回 0）',
     '支持 UTF-8/GBK 显示名与 `786463` 稳定标识符匹配，让脚本按语义名而非硬编码数字引用样本对象。', '( Engine LibCtxU ObjNameS )', 'FoundObjU'),
    ('KBOpFetch', 'ElementOrderSet', 'ElementOrderSet', 'KBOpFetchFunction',
     '直接从已挂载语境读取指定意向性对象在给定质性超索引槽上的原始质料并摊平为五元组',
     '[0] Engine；[1] CtxSI（UInt）；[2] ObjSI（UInt）；[3] QualitySI（UInt：质性超索引）；[4] OutOrder（可选预分配 5 槽序）',
     'ElementOrderSet（5 槽序：`[0] Kind(1..6), [1] Size, [2] UIntVal, [3] TextStream, [4] IsSuperIndexRef`）',
     '绕过 TLV 二次重编码直接解读真实存储元素，精准保留 `Intent/UInt/Text/Order/SI/Empty` 六种类型区分。', '( Engine LibCtxU FoundObjU QualSIU )', 'FetchOutOrd'),
    ('UiDataFetch', 'ElementOrderSet', 'ElementOrderSet', 'UiDataFetchFunction',
     '面向界面脚本的零反射取数原语：调用内核列表/对象查询并将结果摊平为制表符分隔（DSV）文本流',
     '[0] EnvOrEngineRef；[1] OpSel（UInt 或 `"kbase.list"`/`"kbase.objects"` 字符串流）；[2] CtxSel（UInt）；[3] Limit（UInt：最大行数）',
     'Stream（首行表头、`\\t` 分列、`\\n` 分行的 UTF-8 DSV 文本流，可直接喂给 `UiFrameFromTable` 或 `ImGuiText`）',
     '现已以 `extern "C"` 未修饰名正式导出：支持字符串字面量传 `OpSel`，避免 `.pi` 同值 `UInt 0` 槽位共享冲撞。', '( Engine OpNameS CtxU LimitU )', 'DsvOutS'),
    ('ServiceInspectContexts', 'ElementOrderSet', 'ElementOrderSet', 'ServiceInspectContextsFunction',
     '检视总环境检索器（EES）当前挂载的全部 SubEES 语境统计表',
     '[0] EES；[1] CoreCtxSI（内核根语境 SI）',
     'ElementOrderSet（TagOrder 数组：每项含 `si, type, name, objects, totalSize`）',
     '前端「语境检视」面板的权威数据源。', '( EES CoreCtx )', 'CtxSnapPkg'),
    ('ServiceInspectQFlow', 'ElementOrderSet', 'ElementOrderSet', 'ServiceInspectQFlowFunction',
     '采集零轮询机当前实时问答流图（QuestionFlowMap）的节点、前后驱有向边与状态计数快照',
     '[0] Engine（KRSPollingDrivenZero 引擎实例）',
     'ElementOrderSet（TagOrder 对象：`{nodes, edges, counts}`）',
     '完整导出每个存活节点的地址、映射名、6 种激活态标志与前驱/后继连接。', '( Engine )', 'QFlowSnapPkg'),
    ('ServiceInspectQFlowGuarded', 'ElementOrderSet', 'ElementOrderSet', 'ServiceInspectQFlowGuardedFunction',
     '带 SEH 结构化异常防护壳的实时问答流图快照采集原语',
     '[0] Engine（KRSPollingDrivenZero 引擎实例）',
     'ElementOrderSet（成功时同 `ServiceInspectQFlow`；若并发压实/替换中途触发访问异常则清空 Range 并返回 false）',
     '保证并发高频观测时即使遇到瞬态页迁移也不会把半填残缺图误报为「空流图」或令宿主崩溃。', '( Engine )', 'SafeSnapPkg'),
    ('ServiceInspectMachine', 'ElementOrderSet', 'ElementOrderSet', 'ServiceInspectMachineFunction',
     '采集零轮询机本体运行状态（名称、角色、递归状态、轮次、在途派单数及问答流图摘要）',
     '[0] Engine（KRSPollingDrivenZero）；[1] ServedCount（UInt：已处理请求计数）',
     'ElementOrderSet（TagOrder 机件状态包）',
     '前端顶栏连接心跳与机件状态仪表的核心观测原语。', '( Engine ServedU )', 'MachSnapPkg'),
    ('ServiceQuestionFlowMaintain', 'NullElementSet', 'ElementOrderSet', 'ServiceQuestionFlowMaintainFunction',
     '在单语句原子窗口内悬停后推与自举构建、压实（Defragment）问答流图以回收已完成惰性节点并恢复闸门',
     '空定义域 `{}` 或 `[0] Engine`（缺省自动定位当前驻留引擎）',
     'ElementOrderSet（5 槽 UInt 序：`[0] did, [1] endBefore, [2] endAfter, [3] reclaimed, [4] lazy`）',
     '`QuestionFlowMaintain_KRS` 的落地核心算子：压实期间节点物理地址会迁移，因此必须由同一原语成对启闭 `gPDZPushBackSuspend` 与 `gBootstrapBuildBlock` 两道原子闸门，杜绝跨节点门闩死锁。', '( )', 'MaintainRep'),
    # 3. 路由、表单、计算与筛选辅助原语
    ('ServiceRouteLoad', 'ElementOrderSet', 'ElementOrderSet', 'ServiceRouteLoadFunction',
     '从服务路由表对象（524335）装载并物化全部 `op → SLM` 内存路由表',
     '[0] EES（总环境检索器）', 'ElementOrderSet（首槽合成 `ServiceLoop`、末槽合成 `ServiceDefault` 的 `{键名流, SLM, 标志}` 路由序）',
     '支持工作坊注册新路由后在线重跑实现热加载。', '( EES )', 'RoutesOrd'),
    ('ServiceRouteFilter', 'ElementOrderSet', 'NullElementSet', 'ServiceRouteFilterFunction',
     '根据当前写门闩忙碌态从路由表生成本轮允许认领的 `op` 白名单流',
     '[0] Routes（路由表序）；[1] WriteBusy（Bool：写门闩占用标志）',
     'Stream（逗号分隔的可认领 `op` 名单流）',
     '当 `WriteBusy=true` 时自动剔除写类请求，使其留在磁盘队列保序等待而不阻塞并发只读查询。', '( RoutesOrd BusyB )', 'AllowOpsS'),
    ('ServiceRouteMatch', 'ElementOrderSet', 'NullElementSet', 'ServiceRouteMatchFunction',
     '将已认领的请求包与内存路由表比对并输出待抛出的处理方案键名流',
     '[0] ReqPkg（请求类型包）；[1] Routes（路由表序）',
     'Stream（命中返回对应 `op` 键名流，未命中返回 `"ServiceDefault\\0"`）',
     '保证任何未知 `op` 均收敛到标准错误回包方案而非悬空挂起。', '( SvcPackage RoutesOrd )', 'MatchedKeyS'),
    ('ServiceRouteDomain', 'ElementOrderSet', 'ElementOrderSet', 'ServiceRouteDomainFunction',
     '将捕获结果（BCR）、有效路由对 `{键, SLM}×N`、Engine 与地址分配器（ACM）打包为单元素紧凑构建域并写回 BCR',
     '[0] BCR（捕获结果共享槽）；[1] Routes（路由表）；[2] Engine；[3] ACM（地址创建器）',
     'ElementOrderSet（奇数长度 `2N+3` 紧凑构建域 `[BCR, Key1, SLM1, ..., Engine, ACM]`，直供 `BootstrapBuildKeyedSolution`）',
     '自动剔除空槽并将最新 BCR 深拷贝写回输入共享槽，解决 `.lan` 单输出叶限制下的复合构建域交付。', '( BCR DbgRoutes Engine ACM )', 'BKDom'),
    ('ServiceGateBusy', 'ElementOrderSet', 'NullElementSet', 'ServiceGateBusyFunction',
     '查询服务层全局写操作门闩当前是否处于忙碌占用态',
     '[0] Dummy（任意占位输入或空序）', 'Bool（写操作在途返回 true，空闲返回 false）',
     '无锁原子读取，配合 `ServiceRouteFilter` 实现读写分离调度。', '( Engine )', 'IsBusyB'),
    ('ServiceGateMark', 'ElementOrderSet', 'NullElementSet', 'ServiceGateMarkFunction',
     '在认领到写类服务请求时置位写操作门闩（响应写盘完成时由 ServiceRespond 自动释放）',
     '[0] FoundWrite（Bool：本轮认领的是否为写请求）', 'Bool（门闩最新状态）',
     '成对门闩机制的加锁端。', '( FoundWriteB )', 'GateStateB'),
    ('ServiceFormSubmit', 'ElementOrderSet', 'NullElementSet', 'ServiceFormSubmitFunction',
     '向服务交换目录投递交互式表单定义并等待前端用户提交填写结果（支持多字段字典回执）',
     '[0] Title/FormId（Stream）；[1..N] 字段规格描述流',
     'Stream 或结构化回执流（用户提交的字段文本值）',
     '打通 `.lan` 解决方案（如计算器/三段论视图）与 Web 前端 `form-modal.js` 的人机交互通道。', '( FormTitleS FieldSpecS )', 'UserInputS'),
    ('ServiceFormReceipt', 'ElementOrderSet', 'NullElementSet', 'ServiceFormReceiptFunction',
     '向前端写入只读结果回执卡片（无需用户二次输入，立即完成）',
     '[0] FormId/Title（Stream）；[1] Label（Stream）；[2] ValueText（Stream）',
     'UInt/Bool（回执落盘完成标志）',
     '用于方案尾端非阻塞呈递计算结论或校验报告。', '( ReceiptTitleS LabelS AnswerS )', 'ReceiptDone'),
    ('FilterApplyAllowLoad', 'ElementOrderSet', 'UIntSet', 'FilterApplyAllowLoadFunction',
     '三段式多方案捕获后的筛选执行原语：按匹配判据在 BEPD 候选字典中唯一放行匹配方案的 AllowLoad 位',
     '[0] EngineOrBSDM；[1] FilterRule/Key（筛选键或算符判据）',
     'UIntSet（本次被筛选放行置 `AllowLoad=true` 的候选条目数）',
     '`Filter_KRS` 核心落地算子：落实「多方案休眠捕获 → 筛选服务按同构签名与分支判据唯一放行 → 构建替换」铁律。', '( Engine FilterRuleS )', 'AllowedCntU'),
    ('DbgCatchKeyedPending', 'OrderedPairSet', 'ElementOrderSet', 'DbgCatchKeyedPendingFunction',
     '沙盒调试循环专用的挂起启发节点扫描捕获原语（以 DbgRoutes 登记键表为权威判据）',
     '[0] Engine（KRSPollingDrivenZero）；[1] DbgRoutes（已登记的调试路由表）',
     'ElementOrderSet（BCR 捕获结果序；本轮零命中时保留上一代未消费命中项不覆盖为空）',
     '内置 SEH 扫描防护与「零命中不抹除待消费 BCR」防抖逻辑，确保子任务启发占位稳定触发子图替换。', '( Engine DbgRoutes )', 'BCR'),
    ('AssistKBOpCall', 'ElementOrderSet', 'ElementOrderSet', 'AssistKBOpFunction',
     '辅助知识库服务请求统一分发算子（处理 `assist.kb.*` 与 `kb.obj.*` 知识库运维指令）',
     '[0] SvcPackage（已解码的服务请求 TLV 类型包）',
     'ElementOrderSet（可直接交由 `ServiceRespond` 写回的 3 槽响应类型包序）',
     '现已同步补入 `SvcUmsFwdTable` 同模块转发，使 `AssistKBOp.lan` 脚本模式与 daemon 直派模式行为严格一致。', '( SvcPackage )', 'RespOrder'),
    ('CalcParseExpr', 'ElementOrderSet', 'ElementOrderSet', 'CalcParseExprFunction',
     '解析四则运算表达式文本流（如 `"12 + 5"`），拆出左操作数、运算符与右操作数',
     '[0] ExprStream（Stream：用户输入的算术表达式字符串流）',
     'ElementOrderSet（解析出的操作数与算符分量序，并同步种入计算语境槽）',
     '自动处理首尾空白、负号与五种整数算符（`+ - * / %`），非法输入导向 `CalcIntEmpty` 报错分支。', '( ExprS )', 'ParsedOrd'),
    ('CalcPostKeyedTask', 'ElementOrderSet', 'BoolSet', 'CalcPostKeyedTaskFunction',
     '按任务键名向指定引擎投递挂起启发任务节点（过渡期辅助算子，新方案应优先采用启发占位节点）',
     '[0] Engine；[1] TaskKey（Stream）', 'BoolSet（成功投递返回 true）',
     '供历史过渡方案兼容使用；按 AGENTS.md 规范，非自举库无条件推进应改用图 2 启发占位节点。', '( Engine TaskKeyS )', 'PostedB'),
    ('CalcPostKeyedIf', 'ElementOrderSet', 'BoolSet', 'CalcPostKeyedIfFunction',
     '带布尔条件门控的键控启发性子任务投递原语（条件为真才抛出子任务，为假跳过）',
     '[0] Engine；[1] Cond（Bool：触发条件）；[2] TaskKey（Stream：目标任务键名流）',
     'BoolSet（实际发生投递返回 true，条件为假不投递返回 false）',
     'AGENTS.md 明确许可保留的条件分支投递原语（如除零检测 `CalcIntDiv`/`CalcIntMod` 分流与循环门控 `UiFrameA/B`），须在 `.pi` 中以 `InspireNext*KeyS` 声明推进目标。', '( Engine IsNonZeroB BodyKeyS )', 'PostedIfB'),
    ('UIntFromStream', 'ElementOrderSet', 'UIntSet', 'UIntFromStreamFunction',
     '将 ASCII 数字字节流解析转换为 32 位无符号整数（UInt）元素',
     '[0] NumStream（Stream：如 `"123\\0"`）', 'UIntSet（解析得到的 UInt 值，空或非法流返回 0）',
     '纯值转换不修改源流。', '( NumTextS )', 'ValU'),
    ('IntFromStream', 'ElementOrderSet', 'NullElementSet', 'IntFromStreamFunction',
     '将可带正负号的 ASCII 数字字节流解析为 32 位有符号整数（Int）元素',
     '[0] NumStream（Stream：如 `"-45\\0"`）', 'Int 元素（4 字节有符号整数）',
     '支持前导空白与 `+/-` 符号位解析。', '( SignedTextS )', 'ValI'),
    ('DoubleFromStream', 'ElementOrderSet', 'NullElementSet', 'DoubleFromStreamFunction',
     '将浮点文本字节流解析为 64 位双精度浮点数（Double）元素',
     '[0] NumStream（Stream：如 `"3.14\\0"`）', 'Double 元素（8 字节双精度浮点数）',
     '支持小数点与科学计数法格式解析。', '( FloatTextS )', 'ValD'),
    ('CalcUIntStr', 'ElementOrderSet', 'NullElementSet', 'CalcUIntStrFunction',
     '将无符号整数（UInt）转换为计算器显示用十进制字符串字节流',
     '[0] Val（UInt）', 'Stream（十进制字符串流）',
     '与 `CalcIntStr` 配对用于结果表单文本拼装。', '( ValU )', 'OutStrS'),
    ('CalcIntStr', 'ElementOrderSet', 'NullElementSet', 'CalcIntStrFunction',
     '将 32 位有符号整数（Int）格式化为带符号十进制字符串字节流',
     '[0] Val（Int）', 'Stream（如 `"-12\\0"` 或 `"7\\0"`）',
     '被 `CalcResultForm.lan` 直接调用以格式化四则运算最终结果。', '( AnswerI )', 'AnswerStrS'),
    ('IntIsZero', 'ElementOrderSet', 'BoolSet', 'IntIsZeroFunction',
     '判定 32 位整数（Int/UInt）元素的值是否为 0',
     '[0] Val（4 字节 Int/UInt 元素）', 'BoolSet（值为 0 返回 true，非 0 返回 false）',
     '`CalcIntDiv` 与 `CalcIntMod` 除数非零守卫判定的核心谓词。', '( DivisorI )', 'IsZeroB'),
    ('CalcWaitItem', 'ElementOrderSet', 'NullElementSet', 'CalcWaitItemFunction',
     '轮询等待计算语境中指定共享项就绪并取出其当前值',
     '[0] EngineOrCtx；[1] ItemKey（Stream）', '就绪元素副本',
     '带超时保护，避免异步表单未提交时忙等烧满 CPU。', '( Engine KeyS )', 'ReadyVal'),
    ('CategoryProbe', 'ElementOrderSet', 'ElementOrderSet', 'CategoryProbeFunction',
     '实时内省目标知识库的挂载语境、意向性对象规模、已归档方案数与自身范畴（CategoryInfo）存在状态',
     '[0] TargetEntryOrName（UInt 登记项 entry 如 65623 / 2，或 UTF-8 Stream 知识库中文名/目录名）',
     'ElementOrderSet（7 槽：`[0] ok:UInt`、`[1] entry:UInt`、`[2] context:UInt`、`[3] objCount:UInt`、`[4] solCount:UInt`、`[5] hasCategory:UInt`、`[6] profileJson:Stream`）',
     '范畴服务知识库（`CategoryService_KRS`）核心内省原语：持 `KRSWriteMutex` 只读扫描目标语境 `SubEES`，微秒级提取对象规模、`0x27` 归档方案与既有 `CategoryInfo` 摘要，不产生跨库伪依赖边。',
     '( TargetEntry )', 'ProbeOrder'),
    ('CategoryBoundaryCheck', 'ElementOrderSet', 'ElementOrderSet', 'CategoryBoundaryCheckFunction',
     '依据目标知识库及其受依赖库的 CategoryInfo 与 ConnInfo，裁决请求符号属于范畴内受理、越界委派或越界拒绝',
     '[0] TargetEntryOrName（UInt 或 Stream）；[1] QuerySymbol（Stream：待判定映射名、方案任务键或概念主题前缀）',
     'ElementOrderSet（4 槽：`[0] verdict:UInt(1=InScope, 2=Delegated, 0=OutOfScope)`、`[1] ownerEntry:UInt`、`[2] delegateEntry:UInt`、`[3] reason:Stream`）',
     '范畴服务界限裁决原语：先检索目标库自身 `CategoryProvidedServices`（导出映射/归档方案/受理任务键/概念主题），未命中则沿 `CategoryBoundaryPolicy.delegatedTo` 与 `ConnInfo` 依赖边检索下游协同库，实现跨知识库精确职责边界裁决。',
     '( TargetEntry QuerySymbol )', 'CheckOrder'),
    ('CategorySync', 'ElementOrderSet', 'ElementOrderSet', 'CategorySyncFunction',
     '在目标知识库中幂等创建或更新权威「自身范畴认识（CategoryInfo / 范畴信息）」意向性对象',
     '[0] TargetEntry（UInt）；[1] DomainTag（Stream）；[2] ScopeJson（Stream）；[3] ServicesJson（Stream）；[4] BoundaryJson（Stream）',
     'ElementOrderSet（3 槽：`[0] ok:UInt`、`[1] categorySI:UInt`、`[2] verified:UInt`）',
     '同时兼容系统内核知识库（`entry=2, context=2` 走 `Op=6/Op=7`）与全部插件知识库（走 `Op=1/Op=3`），统一使用 `KRS_Base` 范畴元质性作为槽质性以避免污染知识库间意向性依赖拓扑。',
     '( TargetEntry DomainTag ScopeS ServicesS BoundaryS )', 'SyncOrder'),
    ('CategoryAudit', 'ElementOrderSet', 'ElementOrderSet', 'CategoryAuditFunction',
     '审计目标知识库的 CategoryInfo 自身范畴对象完备性、服务契约合法性及委派目标一致性',
     '[0] TargetEntryOrName（UInt 或 Stream）',
     'ElementOrderSet（4 槽：`[0] ok:UInt`、`[1] categorySI:UInt`、`[2] driftCode:UInt(0=一致,1=缺对象,2=缺槽,3=契约失配,4=委派失配)`、`[3] summary:Stream`）',
     '用于 `CategoryDefinePipeline` 收尾校验与全仓范畴漂移巡检，确保声明的范畴界限与运行期挂载依赖严格一致。',
     '( TargetEntry )', 'AuditOrder'),
]

# 17 个专属 *_Debug_KRS 子图替换模拟原语
DEBUG_SIM_SPECS = [
    ('CalcDebugSim', 'Calc_Debug_KRS', 'Calc_KRS / Calc_Service_KRS', '四则运算表单回显与错误回执子任务（CalcResultForm / CalcResultError / CalcCompute）'),
    ('MathDebugSim', 'Math_Debug_KRS', 'Math_KRS / MathInit_KRS', '算术初始化与基础运算子任务（MathUIntAdd / MathUIntInit 等）'),
    ('LogicDebugSim', 'LogicSyllogism_Debug_KRS', 'Logic_Syllogism_KRS / Logic_Term..Deduction_KRS', '三段论解码与两阶段规则判定子任务（SyllogismDecode / SyllogismStage1 / SyllogismStage2）'),
    ('ParadigmDebugSim', 'Paradigm_Debug_KRS', 'Paradigm_Core..View_KRS / CaseFixture_KRS', '管理范式与三段论案例分解链全部启发性子任务（Query / Generate / Run / Check / ResultForm / Report / CaseField 等）'),
    ('SubAgentDebugSim', 'SubAgent_Debug_KRS', 'SubAgent_KRS', '子智能体生命周期分解子任务（Enroll / Kick / Probe / Fetch / Mailbox / Bootstrap / DispatchTask / CollectResult / Retire）'),
    ('ImGuiDebugSim', 'ImGui_Debug_KRS', 'ImGuiCore_KRS / ImGuiWidget_KRS / ImGuiTheme_KRS', 'ImGui 仪表盘与多窗口组合子任务（ImGuiShellFrame / ImGuiDemoTrio / ImGuiStageInit..Teardown / CounterWindow / FormInput / ListPanel）'),
    ('MonitorDebugSim', 'Monitor_Debug_KRS', 'Monitor_KRS', '监控守护采集与评估轮询子任务'),
    ('UiFrameDebugSim', 'UiFrame_Debug_KRS', 'UiFrame_KRS / UiRender_KRS', '界面工作台多分页（UiPageDash / Kbase / Sols / DashOne / Work）及 16 个并行收尾回环子任务单跳收敛桩'),
    ('ContextDebugSim', 'Context_Debug_KRS', 'Context_KRS', '语境维护与自检流水线子任务（ContextMaintainEnsure / Put / Get / Logout）'),
    ('FilterDebugSim', 'Filter_Debug_KRS', 'Filter_KRS', '多方案候选筛选与分支放行验证子任务'),
    ('AssistDebugSim', 'Assist_Debug_KRS', 'Assist_KRS', '辅助知识库查询与运维编排验证子任务'),
    ('WorkshopDebugSim', 'Workshop_Debug_KRS', 'Workshop_KRS', '工作坊编译、归档与调试输出编排验证子任务'),
    ('ServiceDebugSim', 'Service_Debug_KRS', 'Service_KRS', '服务请求路由与处理器子任务'),
    ('ZeroPollingDebugSim', 'ZeroPolling_Debug_KRS', 'ZeroPollingRun_KRS', '子零轮询机创建、单步驱动与挂载编排验证子任务'),
    ('QfmDebugSim', 'QuestionFlowMaintain_Debug_KRS', 'QuestionFlowMaintain_KRS', '问答流图在线压实维护验证子任务'),
    ('ConstantDebugSim', 'Constant_Debug_KRS', 'Constant_KRS', '常量跨语境幂等播种验证子任务'),
    ('CategoryDebugSim', 'CategoryService_Debug_KRS', 'CategoryService_KRS', '范畴确立、界限核定写入、漂移审计与界限裁决子任务（CategoryDeriveBoundary / CategoryVerifyMaintain / CategoryCheckDispatch）'),
]

for sim_name, dbg_kb, target_kb, sim_scope in DEBUG_SIM_SPECS:
    SERVICE_MAPS.append((
        sim_name, 'ElementOrderSet', 'NullElementSet', f'{sim_name}Function',
        f'`{dbg_kb}` 提供的专属子图替换调试模拟原语（面向 {target_kb} 的父子任务拆分验证）',
        '[0] SimTaskTag（Stream：被替换的启发性子任务键名，如 `"CalcResultForm"`）；[1] SimOutVal（UInt/Bool/Stream：默认确定性模拟输出值）；[2..N] ParentArgs（可选：承接父方案传入的全部实参叶，用于核验父→子参数树绑定完整性）',
        '与目标子任务输出槽同构的值元素（支持 UInt / Bool / Stream 自动类型保持，亦可由 `sandbox.dbg.case` 的 `stubs[key].out` 在线覆写）',
        f'专为 `{dbg_kb}` → `SandboxDebug_KRS` 子图替换模拟机制打造，覆盖 {sim_scope}：执行时一方面向父方案输出槽写入确定性模拟值（并可按 `stubs[key].set` 同步写入 `0xFF00` 共享 Common 伴随槽），另一方面向内核 `gDbgSimTrace` 记录 `{dbg_kb}` 命中次数、实参元数与输出快照，供 `expectStubs` 严格断言「父方案拆出的 Untractable 子任务确实已被捕获并经 SolutionReplace 子图替换执行」。',
        '( SimTaskTagS SimDefaultOutU ArgInU )', 'SimOutSlot',
    ))

LIB_SPECS.append({
    'project': 'Service_Base-Project',
    'module': 'Service_Base',
    'kb': 'Service_KRS（服务知识库，0x080000）/ CategoryService_KRS（0x560000）/ QuestionFlowMaintain_KRS / Calc_Service_KRS / *_Debug_KRS',
    'dll': 'Service_Base.exe / Service_Base.dll（全部以 extern "C" 未修饰名导出并直登 SvcPMapTable）',
    'completeness': (
        '集成了前后端文件交换 TLV 协议（15 个）、知识库与运行态检视及流图压实维护（12 个）、'
        '范畴服务核心原语（CategoryProbe / CategoryBoundaryCheck / CategorySync / CategoryAudit 共 4 个）、'
        '服务路由/表单回执/算术脚本辅助/候选筛选（18 个）以及 17 个专属 `*_Debug_KRS` 子图替换模拟原语，'
        '全部驻留宿主同模块 `SvcPMapTable`，零跨模块堆释放风险。'
    ),
    'maps': [
        (nm, ds, rs, fn, zh, dslots, rdesc, traits, ldom, lrng,
         ['Engine SuperIndex 2 Unlimited Common', f'{lrng} UInt 101 Unlimited Login'])
        for (nm, ds, rs, fn, zh, dslots, rdesc, traits, ldom, lrng) in SERVICE_MAPS
    ],
})

# Bootstrap_Base 在脚本层暴露的 15 个自举原语
BOOTSTRAP_SCRIPT_MAPS = [
    ('BootstrapPostInspireQuestion', 'ElementOrderSet', 'UIntSet', 'BootstrapPostInspireQuestionFunction',
     '向零轮询机问答流图投递一个 `Pending|QN_Inspire(0x100)` 启发性父问题节点（仅限自举基础设施与海报方案使用）',
     '[0] Engine；[1] KeyStream（任务键名流）；[2] AllowDup（UInt）；[3] SpecPair（可选参数树规格）', 'UIntSet（新节点地址，失败返回 UINT_MAX）'),
    ('BootstrapInspireTask', 'ElementOrderSet', 'NullElementSet', 'BootstrapInspireTaskFunction',
     '海报方案（Poster）专用的按名启发任务声明算子', '[0..N] 任务参数', '占位输出'),
    ('BootstrapPostIf', 'ElementOrderSet', 'UIntSet', 'BootstrapPostIfFunction',
     '当布尔条件为真时向引擎投递指定键名的启发性问题节点（条件投递原语）',
     '[0] Cond（Bool）；[1] KeyStream；[2] Engine', 'UIntSet（投递节点地址或跳过标志）'),
    ('BootstrapWaitInspireDrain', 'ElementOrderSet', 'BoolSet', 'BootstrapWaitInspireDrainFunction',
     '等待问答流图中在途的启发性挂起任务排空收敛', '[0] Engine', 'BoolSet（已排空返回 true）'),
    ('BootstrapSetBool', 'ElementOrderSet', 'BoolSet', 'BootstrapSetBoolFunction',
     '将指定布尔共享槽置为 true', '[0] TargetBoolSlot', 'BoolSet（恒为 true）'),
    ('BootstrapClearBool', 'ElementOrderSet', 'BoolSet', 'BootstrapClearBoolFunction',
     '将指定布尔共享槽复位为 false（常用于并发解法尾节点释放 Busy 标志）', '[0] TargetBoolSlot', 'BoolSet（恒为 false）'),
    ('BootstrapSemTryAcquire', 'ElementOrderSet', 'BoolSet', 'BootstrapSemTryAcquireFunction',
     '非阻塞尝试获取命名启发信号量（防单实例循环方案并发重入叠图）', '[0] SemKey', 'BoolSet（获取成功返回 true）'),
    ('BootstrapSemRelease', 'ElementOrderSet', 'BoolSet', 'BootstrapSemReleaseFunction',
     '释放命名启发信号量（循环方案必须在与下一轮占位并行的收尾分支末尾调用）', '[0] SemKey', 'BoolSet（释放完成返回 true）'),
    ('BootstrapCatchInspire', 'ElementOrderSet', 'ElementOrderSet', 'BootstrapCatchInspireFunction',
     '扫描问答流图挂起链并对照 BSDM 解法字典捕获匹配的启发性父问题，生成 BCR 捕获结果项',
     '[0] BSDM；[1] Engine', 'ElementOrderSet（BCR 捕获结果序列，不修改被捕获父节点自身状态）'),
    ('BootstrapConstructSolution', 'ElementOrderSet', 'ElementOrderSet', 'BootstrapConstructSolutionFunction',
     '按 BCR 捕获项与已指派语境字典构造待拼入全局流图的局部子图实例',
     '[0] BCR；[1] BSDM；[2] Engine；[3] ACM', 'ElementOrderSet（构造结果包）'),
    ('BootstrapBuildKeyedSolution', 'ElementOrderSet', 'UIntSet', 'BootstrapBuildKeyedSolutionFunction',
     '消费紧凑构建域（BKDom）中的捕获项并按匹配键的 SLM 执行子图构建与 `SolutionReplace` 物理替换',
     '[0] BKDom（`ServiceRouteDomain` 产出的奇数长紧凑域）；[1] Engine', 'UIntSet（本轮完成构建并替换入图的子方案实例数）'),
    ('BootstrapSetEngineExit', 'ElementOrderSet', 'BoolSet', 'BootstrapSetEngineExitFunction',
     '置位零轮询机退出标志（`KRSPDZ_Exit`），引导引擎在当前轮收尾后优雅停机',
     '[0] Engine', 'BoolSet（true）'),
    ('BootstrapAttachInspireSolutions', 'ElementOrderSet', 'UIntSet', 'BootstrapAttachInspireSolutionsFunction',
     '将知识库归档的候选解法批量装载提交至 Inspire BSDM 字典管理器',
     '[0] BSDM；[1] EES', 'UIntSet（成功提交的解法条目数）'),
    ('BootstrapSFLoadParameters', 'ElementOrderSet', 'BoolSet', 'BootstrapSFLoadParametersFunction',
     '在解决方案工厂构建期将 SLM 参数表（SLPD）装载进工厂实例',
     '[0] SolutionFactory；[1] SLM', 'BoolSet（true）'),
    ('BootstrapFillInspireContext', 'ElementOrderSet', 'BoolSet', 'BootstrapFillInspireContextFunction',
     '在解决方案工厂构建期为未显式指派语境的参数填充启发式默认语境（0xFF00）',
     '[0] SolutionFactory；[1] DefaultCtxSI', 'BoolSet（true）'),
]

LIB_SPECS.append({
    'project': 'Bootstrap_Base-Project',
    'module': 'Bootstrap_Base',
    'kb': 'Bootstrap_KRS（自举构建知识库，私域偏移 0x020000，入口 65595）',
    'dll': 'Bootstrap_Lib 静态链接进宿主 SvcPMapTable（无跨 DLL 堆边界）',
    'completeness': (
        '提供自举捕获—语境构造—子图构建替换（Catch → Construct / BuildKeyed → SolutionReplace）与并发信号量门控的底层流水线算子；'
        '按 AGENTS.md 强制规范，非自举业务知识库一律通过「图 2 启发占位节点 + 三段式捕获筛选构建」推进，不直接调用自举投递算子。'
    ),
    'maps': [
        (nm, ds, rs, fn, zh, dslots, rdesc,
         '自举基础设施级原语：严格遵守「启发性父任务节点在捕获期零状态变更、唯经 SolutionReplace 按 RemoveNode 物理移除完成消费」的生命周期不变式。',
         '( Engine )', 'BootOut',
         ['Engine SuperIndex 2 Unlimited Common', 'BootOut UInt 101 Unlimited Login'])
        for (nm, ds, rs, fn, zh, dslots, rdesc) in BOOTSTRAP_SCRIPT_MAPS
    ],
})

# 补齐存量内核库中被 .lan 实际调用但此前缺独立 .md 文档的原语
CORE_PATCH_DOCS = [
    ('E_S_M-Project', 'ESM_Base', 'UIntSuccessor', 'UIntSet', 'UIntSet', 'UIntSuccessorFunction',
     '无符号整数后继映射（输入 UInt 值加 1 写入值域 UInt）',
     'UIntSet（单个 32 位无符号整数 `n`）', 'UIntSet（`n + 1`，32 位无符号回绕语义）',
     '皮亚诺算术基础后继算子；支持输入与输出绑定同一语境槽做自增计数（`SolutionFactory` 已专门针对同名输入输出槽做防空树保护），但常规方案推荐分离输入输出槽以提升可读性。',
     'CountIn', 'CountNext',
     ['CountIn UInt 1 Unlimited Common', 'CountNext UInt 101 Unlimited Login']),
    ('E_S_M-Project', 'ESM_Base', 'CopyElementOrder', 'ElementOrderSet', 'ElementOrderSet', 'CopyElementOrderFunction',
     '复制元素序列顶层结构与各槽描述符至目标元素序列',
     'ElementOrderSet（源元素序）', 'ElementOrderSet（复制生成的目标元素序）',
     '复制序列容器骨架与子槽浅描述符；若需递归克隆异构子树应使用 `DeepCopyElement`，对含 SuperIndex 窄叶的异构树则应优先使用本映射或逐槽复制。',
     '( SrcOrder )', 'DstOrder',
     ['SrcOrder String SrcOrdSlot Unlimited Common', 'DstOrder String DstOrdSlot Unlimited Login']),
    ('Math-Project', 'Math_Base', 'BoolAnd', 'OrderedPairSet', 'BoolSet', 'BoolAndFunction',
     '布尔逻辑与映射（当且仅当序偶中两个 Bool 分量均为 true 时输出 true）',
     'OrderedPairSet（`<BoolSet, BoolSet>` 二元布尔序偶）', 'BoolSet（`A && B` 布尔结果）',
     '演绎推理（`SyllogismStage2`、`CaseFixtureExpect`、`ParadigmConclusionDerive`）的核心布尔代数算子；无短路副作用，两输入叶均在签出就绪后求值。',
     '( CondA CondB )', 'AndOutB',
     ['CondA Bool 1 Unlimited Common', 'CondB Bool 1 Unlimited Common', 'AndOutB Bool 0 Unlimited Login']),
    ('Math-Project', 'Math_Base', 'BoolOr', 'OrderedPairSet', 'BoolSet', 'BoolOrFunction',
     '布尔逻辑或映射（序偶中任一 Bool 分量为 true 时输出 true）',
     'OrderedPairSet（`<BoolSet, BoolSet>` 二元布尔序偶）', 'BoolSet（`A || B` 布尔结果）',
     '与 `BoolAnd`、`BoolNot` 共同构成功能完备的命题逻辑布尔代数基（`SyllogismStage2` 六条三段论违规规则汇总即由级联 `BoolOr` 完成）。',
     '( CondA CondB )', 'OrOutB',
     ['CondA Bool 0 Unlimited Common', 'CondB Bool 1 Unlimited Common', 'OrOutB Bool 0 Unlimited Login']),
    ('Math-Project', 'Math_Base', 'BoolNot', 'BoolSet', 'BoolSet', 'BoolNotFunction',
     '布尔逻辑非映射（对单个 Bool 元素求反）',
     'BoolSet（单个布尔元素 `A`）', 'BoolSet（`!A` 布尔结果）',
     '一元布尔求反算子；在三段论校验链尾用于将「任一规则违例 `AnyBad`」翻转为「推理有效 `RuleValid`」。',
     '( AnyBadB )', 'ValidB',
     ['AnyBadB Bool 0 Unlimited Common', 'ValidB Bool 1 Unlimited Login']),
    ('Math-Project', 'Math_Base', 'DoublePow', 'OrderedPairSet', 'UniversalSet', 'DoublePowFunction',
     '双精度浮点幂运算映射（计算 `base ^ exp`）',
     'OrderedPairSet（`<DoubleSet, DoubleSet>`：`[0]` 底数，`[1]` 指数）', 'DoubleSet（64 位双精度幂结果）',
     '底层调用 `std::pow`，供 `MathDoublePow.lan` 方案直接封装为可复用数学子任务。',
     '( BaseD ExpD )', 'PowOutD',
     ['BaseD Double 2.0 Unlimited Common', 'ExpD Double 8.0 Unlimited Common', 'PowOutD Double 0.0 Unlimited Login']),
    ('Math-Project', 'Math_Base', 'DoubleMod', 'OrderedPairSet', 'UniversalSet', 'DoubleModFunction',
     '双精度浮点取模映射（计算 `fmod(a, b)`）',
     'OrderedPairSet（`<DoubleSet, DoubleSet>`：`[0]` 被除数，`[1]` 除数）', 'DoubleSet（64 位双精度浮点余数）',
     '底层调用 `std::fmod`，供 `MathDoubleMod.lan` 方案封装；调用方应确保除数非 0.0。',
     '( NumA NumB )', 'ModOutD',
     ['NumA Double 7.5 Unlimited Common', 'NumB Double 2.0 Unlimited Common', 'ModOutD Double 0.0 Unlimited Login']),
    ('Solution-Project', 'SolutionFactory', 'SolutionLanguageExplainManagerConstructAPNodeOrder', 'ElementOrderSet', 'BoolSet', 'SolutionLanguageExplainManagerConstructAPNodeOrderFunction',
     '在解决方案解释管理器（SLM）上预构造前后图的边界交接点索引（ANode / PNode 序）',
     'SLM 元素', 'BoolSet',
     '自举构建首步算子：识别局部子图中无前驱入口（ANode）与无后继出口（PNode）以协调 `SolutionReplace` 四边界拼接。',
     '( SlmObj )', 'ApOk',
     ['SlmObj String SlmSlot Unlimited Common', 'ApOk Bool 0 Unlimited Login']),
    ('Solution-Project', 'SolutionFactory', 'SetSolutionFactoryQuestionFlowMap', 'OrderedPairSet', 'BoolSet', 'SetSolutionFactoryQuestionFlowMapFunction',
     '向解决方案工厂实例绑定目标全局问答流图（QuestionFlowMap）视图',
     'OrderedPairSet（`<QuestionFlowMap, SolutionFactory>`）', 'BoolSet',
     '构建流水线装配算子，浅视图绑定不复制整张全局流图。',
     '( QfmView FactoryObj )', 'BindOk',
     ['QfmView String QfmSlot Unlimited Common', 'FactoryObj String FacSlot Unlimited Common', 'BindOk Bool 0 Unlimited Login']),
    ('Solution-Project', 'SolutionFactory', 'SolutionFactoryNewSolution', 'ElementOrderSet', 'BoolSet', 'SolutionFactoryNewSolutionFunction',
     '在解决方案工厂内部初始化一个新的待装填 Solution 实例容器',
     'SolutionFactory 元素', 'BoolSet',
     '必须在装填节点地址与登录登出表之前调用。',
     '( FactoryObj )', 'NewSolOk',
     ['FactoryObj String FacSlot Unlimited Common', 'NewSolOk Bool 0 Unlimited Login']),
    ('Solution-Project', 'SolutionFactory', 'SetSolutionFactoryAddressManager', 'OrderedPairSet', 'BoolSet', 'SetSolutionFactoryAddressManagerFunction',
     '向解决方案工厂实例绑定问答流图节点地址创建管理器（ACM）',
     'OrderedPairSet（`<AddressCreaterManager, SolutionFactory>`）', 'BoolSet',
     '注意 ACM 内部的 QuestionFlowMap 引用必须与当前实时引擎流图一致，避免新节点扩页落入旧图。',
     '( AcmObj FactoryObj )', 'BindAcmOk',
     ['AcmObj String AcmSlot Unlimited Common', 'FactoryObj String FacSlot Unlimited Common', 'BindAcmOk Bool 0 Unlimited Login']),
    ('Solution-Project', 'SolutionFactory', 'SolutionFactoryAskAddress', 'ElementOrderSet', 'BoolSet', 'SolutionFactoryAskAddressFunction',
     '按图 2 待新增节点数向绑定的地址创建器（ACM）批量申请全局问答流图节点槽位',
     'SolutionFactory 元素', 'BoolSet',
     '在替换入图前一次性预留连续/可用节点地址。',
     '( FactoryObj )', 'AskAddrOk',
     ['FactoryObj String FacSlot Unlimited Common', 'AskAddrOk Bool 0 Unlimited Login']),
    ('Solution-Project', 'SolutionFactory', 'SolutionFactoryConstructSecoundNodeOrder', 'ElementOrderSet', 'BoolSet', 'SolutionFactoryConstructSecoundNodeOrderFunction',
     '按已指派语境字典与申请到的全局地址实例化图 2（后置问答流图）全部问题节点',
     'SolutionFactory 元素', 'BoolSet',
     '将编译态模板节点物化为绑定具体 `{CtxSI, ItemKey}` 语境叶的可执行/启发性运行期节点。',
     '( FactoryObj )', 'SecNodesOk',
     ['FactoryObj String FacSlot Unlimited Common', 'SecNodesOk Bool 0 Unlimited Login']),
    ('Solution-Project', 'SolutionFactory', 'SolutionFactorySetSolutionInformation', 'ElementOrderSet', 'BoolSet', 'SolutionFactorySetSolutionInformationFunction',
     '向工厂产出的 Solution 写入待移除节点（RemoveNode）与新增节点（AddNode）边界信息',
     'SolutionFactory 元素', 'BoolSet',
     '确立「消费图 1 挂起父节点 + 生产图 2 子节点群」的原子替换清单。',
     '( FactoryObj )', 'SetInfoOk',
     ['FactoryObj String FacSlot Unlimited Common', 'SetInfoOk Bool 0 Unlimited Login']),
    ('Solution-Project', 'SolutionFactory', 'SolutionFactoryConstructLoginOut', 'ElementOrderSet', 'BoolSet', 'SolutionFactoryConstructLoginOutFunction',
     '按参数表（SLPD）的 Login/Logout/Common 属性构造该解决方案实例的语境项生命周期表',
     'SolutionFactory 元素', 'BoolSet',
     '决定方案部署时哪些局部槽需自动在语境登录、收尾时哪些临时槽可安全回收。',
     '( FactoryObj )', 'LoginOutOk',
     ['FactoryObj String FacSlot Unlimited Common', 'LoginOutOk Bool 0 Unlimited Login']),
    ('Solution-Project', 'SolutionFactory', 'SolutionFactoryGetSolution', 'ElementOrderSet', 'ElementOrderSet', 'SolutionFactoryGetSolutionFunction',
     '从已完成装配的解决方案工厂移出最终构建好的 Solution 实例供 `SolutionReplace` 拼入全局流图',
     'SolutionFactory 元素', 'Solution 元素',
     '`BootstrapInspireBuild.lan` 构建链收官算子。',
     '( FactoryObj )', 'BuiltSolution',
     ['FactoryObj String FacSlot Unlimited Common', 'BuiltSolution String BuiltSolSlot Unlimited Login']),
]


def render_map_md(name, dom_set, rng_set, fn_name, kb_label, dll_label,
                  summary_zh, dom_slots, rng_desc, traits, lan_dom, lan_rng, pi_lines):
    pi_block = '\n'.join(pi_lines)
    return f"""# {name}

***

映射 `{name}` 接受 `{dom_set}` 为定义域，`{rng_set}` 为值域，C++ 原型定义如下：

```C++
Map {name}(&{dom_set}, &{rng_set}, {fn_name});
```

- **功能概述**：{summary_zh}。
- **归属知识库**：{kb_label}
- **导出与引擎转发通道**：{dll_label}

***

## 定义域与值域契约

- **定义域（`{dom_set}`）槽位结构**：
  {dom_slots}
- **值域（`{rng_set}`）输出结构**：
  {rng_desc}

## 映射特点与边界/所有权语义

{traits}

***

## 案例（`.lan` 节点与 `.pi` 参数绑定）

```lan
{name}
{lan_dom}
{lan_rng}
Tractable
```

配套 `.pi` 参数声明示例（注意各 `Login` 槽位须使用互异的初值键以避免 `0xFF00` 语境同键冲撞）：

```text
{pi_block}
```
"""


def write_utf8_nobom(path, content):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write(content)


def main():
    written = 0
    static_additions = {}

    for lib in LIB_SPECS:
        proj_dir = os.path.join(LIB_INTRO, lib['project'])
        mod_dir = os.path.join(proj_dir, lib['module'])
        index_rows = []
        for (nm, ds, rs, fn, zh, dslots, rdesc, traits, ldom, lrng, pi_lines) in lib['maps']:
            md_path = os.path.join(mod_dir, f'{nm}.md')
            md_body = render_map_md(
                nm, ds, rs, fn, lib['kb'], lib['dll'],
                zh, dslots, rdesc, traits, ldom, lrng, pi_lines
            )
            write_utf8_nobom(md_path, md_body)
            written += 1
            index_rows.append(f'| [`{nm}`](./{lib["module"]}/{nm}.md) | `{ds}` | `{rs}` | {zh} |')
            static_additions[nm] = {'kind': 'Map', 'lib': lib['module']}

        proj_index = f"""# {lib['project']}

## 归属与桥接架构

- **对应知识库**：{lib['kb']}
- **动态库与转发机制**：{lib['dll']}

## 映射集完备性评估

{lib['completeness']}

## 导出原语清单（共 {len(lib['maps'])} 项）

| 映射名 | 定义域集合 | 值域集合 | 核心职责 |
| --- | --- | --- | --- |
{chr(10).join(index_rows)}
"""
        write_utf8_nobom(os.path.join(proj_dir, f'{lib["project"]}.md'), proj_index)

    for (proj, mod, nm, ds, rs, fn, zh, dslots, rdesc, traits, ldom, lrng, pi_lines) in CORE_PATCH_DOCS:
        md_path = os.path.join(LIB_INTRO, proj, mod, f'{nm}.md')
        kb_label = f'内核基础库（{proj} / {mod}，静态登记于 ESM_Manage_Lib 名序表）'
        dll_label = '宿主内核静态链接（ESM_Lib_Manage 第一级二分检索直达）'
        write_utf8_nobom(md_path, render_map_md(
            nm, ds, rs, fn, kb_label, dll_label,
            zh, dslots, rdesc, traits, ldom, lrng, pi_lines
        ))
        written += 1
        static_additions[nm] = {'kind': 'Map', 'lib': mod}

    # 生成全平台《知识库映射完备性与特点总览.md》
    overview_rows = []
    for lib in LIB_SPECS:
        overview_rows.append(
            f'| `{lib["module"]}` | {lib["kb"]} | {len(lib["maps"])} | {lib["completeness"]} |'
        )
    overview_md = f"""# Q_A 知识库映射完备性与特点总览

> 本文档对 Q_A 平台全部功能型插件知识库、服务层原语、自举构建原语及专属调试知识库模拟原语（`*DebugSim`）进行完备性审阅与特点归档。各映射的逐槽定义域/值域契约、所有权语义与 `.lan`/`.pi` 节点案例详见同目录下对应 `<Lib>-Project/<Module>/<MapName>.md`。

## 1. 公开映射最小完备准则与跨模块安全转发契约

1. **最小完备准则（`plugin-development` §2.1）**：
   - 仅当某项能力无法由既有元素操作组合表达（如操作系统 I/O、线程与子零轮询机句柄管理、DLL 跨模块回调桥、底层 EES/SubEES 挂载、ImGui 上下文状态机、原子流图压实等）时，才导出为 C++ `Map` 原语；
   - 凡属「读取语境元素 → 调用既有原语 → 组合写回」的业务流程，一律收敛为知识库解决方案（`.lan`/`.pi`）并通过启发占位节点（`Untractable`）完成父子分解。
2. **同模块转发铁律（消除 `FOREIGN` 跨堆释放崩溃）**：
   - 插件 DLL 导出的 `Map` 实例驻留于各插件模块映像，引擎私有表 `KRSPDZ_PMapSet` 若直接持有外模块裸 `Map*`（如历史 `SvcPMapUmsExtras`），容器释放或重装时将触发跨模块堆释放崩溃；
   - 现已将全部 12 个 C++ 插件知识库共 **191 个导出映射**（连同 `AssistKBOpCall` 与 16 个 `*DebugSim` 模拟原语）100% 纳入 `Service_Base` 同模块表（`SvcPMapTable` 直连 + `SvcUmsFwdTable` 同模块转发包装），并修复了 `UiDataFetch` 的 `extern "C"` 未修饰符号导出与 `SvcUMSCall` 已加载模块只读 `GetProcAddress` 兜底。

## 2. 各功能知识库映射集完备性与特点矩阵

| 插件/模块 | 关联知识库 | 原语数 | 完备性论证与核心特点 |
| --- | --- | --- | --- |
{chr(10).join(overview_rows)}

## 3. 静态概念知识库群审阅结论（零冗余导出）

- **认识论知识库群（25 个 `Epi_*_KRS`）**、**文档与导览知识库群（7 个 `Doc*_KRS`）**、**集合论与逻辑基础静态库（`SetTheory_KRS`、`Logic_Term_KRS`、`Logic_Categorical_KRS`、`Logic_Deduction_KRS`）** 等纯概念/公理/规则载体库不绑定私有 C++ DLL，全部查询均由通用内核检索原语（`KBOpFindLibrary` → `KBOpFindObject` → `KBOpFetch` 及 `ServiceKBaseObjects`/`ServiceKBaseObject`）完备覆盖，无需且不应为其增设专用 C++ 映射。

## 4. 专属调试知识库（`*_Debug_KRS`）子图替换模拟原语体系

- 为在不依赖外部窗口、表单阻塞或无限回环的前提下严格检验每一个父解决方案拆分子任务（图 2 `Untractable` 启发占位节点）的正确性，各专属调试库（`<Domain>_Debug_KRS`，显式依赖本体知识库与 `SandboxDebug_KRS`）分别提供：
  1. **专属模拟原语**（`CalcDebugSim`、`MathDebugSim`、`LogicDebugSim`、`ParadigmDebugSim`、`SubAgentDebugSim`、`ImGuiDebugSim`、`MonitorDebugSim`、`UiFrameDebugSim`、`ContextDebugSim`、`FilterDebugSim`、`AssistDebugSim`、`WorkshopDebugSim`、`ServiceDebugSim`、`ZeroPollingDebugSim`、`QfmDebugSim`、`ConstantDebugSim`）；
  2. **可执行的替换解决方案**（`KRS/<Domain>_Debug_KRS/solutions/<ChildTask>_DbgReplace.{{lan,pi}}`，其图 1 与被替换子任务同构匹配，图 2 调用本库 `*DebugSim` 产出确定性结果并记录调用轨迹）；
  3. 交由 `SandboxDebug_KRS`（`sandbox.dbg.case` 的 `stubs` / `expectStubs` 协议）在独立沙盒引擎中通过原生 `SolutionReplace` 子图替换完成全量父子拆分案例闭环检验。
"""
    write_utf8_nobom(os.path.join(LIB_INTRO, '知识库映射完备性与特点总览.md'), overview_md)

    # 同步更新 static-maps.json
    if os.path.exists(STATIC_MAPS_JSON):
        sm = json.load(open(STATIC_MAPS_JSON, 'r', encoding='utf-8'))
    else:
        sm = {'generatedFrom': 'plugin_map_docs_gen.py', 'maps': {}, 'sets': {}}
    maps_dict = sm.setdefault('maps', {})
    added_sm = 0
    for k, v in sorted(static_additions.items()):
        if k not in maps_dict:
            maps_dict[k] = v
            added_sm += 1
    sm['maps'] = dict(sorted(maps_dict.items()))
    with open(STATIC_MAPS_JSON, 'w', encoding='utf-8', newline='\n') as f:
        json.dump(sm, f, ensure_ascii=False, indent=1)
        f.write('\n')

    print(f'Generated {written} per-Map Markdown docs + 13 project indexes + completeness overview; added {added_sm} entries to static-maps.json')


if __name__ == '__main__':
    main()
