# -*- coding: utf-8 -*-
"""管理范式知识库群（P01–P03）spec 生成器。

用法：
  python -X utf8 tools/paradigm_kb_gen.py              # 产出三份 spec JSON
  python tools/epi_lib.py tools/paradigm_p01_spec.json # 依次建库（幂等）
  python tools/epi_lib.py tools/paradigm_p02_spec.json
  python tools/epi_lib.py tools/paradigm_p03_spec.json

设计依据见 Doc/项目资料/管理范式知识库群-设计方案.md；
良构判据位权（1/2/4/8/16/32）见该文档 §1.3，脚本 ParadigmWellFormed 与之同口径。
跨库质料一律 dataXref "<目标entry> <目标SI>"，不复制被依赖库对象。
"""
import json, os

HERE = os.path.dirname(os.path.abspath(__file__))

# ── 认识论模式库（Epi_Schema, entry 65791）通用质性：跨库按绝对 SI 复用 ──
Q_OF_TYPE = 786462
Q_STABLE_ID = 786463
Q_DISPLAY_ZH = 786464
Q_DISPLAY_EN = 786465
Q_DOC = 786466

EPI_SCHEMA_ENTRY = 65791


def std_puts(name, zh, doc, type_name, en=None):
    p = [
        {'obj': name, 'q': Q_OF_TYPE, 'dataSI': type_name},
        {'obj': name, 'q': Q_DISPLAY_ZH, 'data': zh},
        {'obj': name, 'q': Q_DOC, 'data': doc},
        {'obj': name, 'q': Q_STABLE_ID, 'data': name},
    ]
    if en:
        p.append({'obj': name, 'q': Q_DISPLAY_EN, 'data': en})
    return p


def new_spec(name, folder, offset, depends=None):
    lib = {'name': name, 'folder': folder, 'offset': offset}
    if depends:
        lib['depends'] = list(depends)
    return {'lib': lib, 'objects': [], 'puts': []}


def add_type(spec, pfx, tid, zh, doc, meta='type'):
    n = '%s:type:%s' % (pfx, tid)
    spec['objects'].append({'id': tid, 'name': n})
    spec['puts'] += std_puts(n, zh, doc, '%s:type:%s' % (pfx, meta))
    return n


def add_qual(spec, pfx, qid, zh, doc):
    n = '%s:q:%s' % (pfx, qid)
    spec['objects'].append({'id': qid, 'name': n})
    spec['puts'] += std_puts(n, zh, doc, '%s:type:quality-type' % pfx)
    return n


def add_obj(spec, pfx, oid, typ, zh, doc, extra=(), en=None):
    n = '%s:c:%s' % (pfx, oid)
    spec['objects'].append({'id': oid, 'name': n})
    spec['puts'] += std_puts(n, zh, doc, '%s:type:%s' % (pfx, typ), en)
    for qid, kind, val in extra:
        p = {'obj': n, 'q': '%s:q:%s' % (pfx, qid)}
        if kind == 'ref':
            p['dataSI'] = '%s:c:%s' % (pfx, val)
        elif kind == 'xref':
            p['dataXref'] = val
        elif kind == 'uint':
            p['dataUInt'] = val
        else:
            p['data'] = val
        spec['puts'].append(p)
    return n


def add_contract(spec, pfx, cid, zh, io, note):
    """方法解法契约对象：类型 contract-type（对应 Epi_Schema 786451 方法解法契约）。"""
    return add_obj(spec, pfx, cid, 'contract-type', zh,
                   '接口：%s。%s' % (io, note),
                   [('contract-io', 'str', io), ('note', 'str', note)])


# ═══════════════ P01 范式本体知识库 ═══════════════

P01_TYPES = [
    ('paradigm-type', '范式类型', '范式相关对象的元类型：范式、范式族、实例、源头范式。'),
    ('part-type', '范式部件类型', '范式五段部件的类型：目标、前置图、步骤链、后置图、收尾。'),
    ('step-type', '步骤类型', '步骤算子的类型：绑定、调用、分支、产出、收尾。'),
    ('criterion-type', '判据类型', '良构判据对象的类型，每位对应一个位权。'),
    ('slot-type', '槽类型', '范式槽类别的类型：输入、输出、语境、共享、占用。'),
    ('quality-type', '质性类型', '以本库模式登记的质性对象所归属的类型。'),
    ('contract-type', '方法解法契约类型', '方法解法契约对象的类型（对应 Epi_Schema 786451）。'),
]

P01_QUALS = [
    ('has-part', '具有部件', '范式与其五段部件之一的关系。'),
    ('has-step', '具有步骤', '范式族/范式与其步骤序列的关系。'),
    ('step-order', '步骤序号', '步骤在链中的序位（从 1 起）。'),
    ('step-uses', '步骤使用映射', '该步骤调用的映射名或子范式名。'),
    ('step-from', '步骤取用槽', '该步骤读取的输入槽名（须由前步/前置图/语境提供）。'),
    ('step-to', '步骤写入槽', '该步骤写出的输出槽名。'),
    ('slot-kind', '槽类别', '槽属于输入/输出/语境/共享/被占用写。'),
    ('satisfies', '满足判据', '对象满足某条良构判据。'),
    ('violates', '违反判据', '对象违反某条良构判据，及其后果说明。'),
    ('bit-weight', '位权', '判据位在 Mask 中的权值（1/2/4/8/16/32）。'),
    ('instance-of', '实例属于范式', '实例与范式的对应关系。'),
    ('wellformed-by', '按此流程判良构', '范式按哪条流程判定良构性。'),
    ('belongs-to-family', '属于范式族', '范式归属的范式族。'),
    ('contract-io', '接口约定', '方法解法契约的输入输出编码。'),
    ('example', '例', '典型实例。'),
    ('note', '注释', '补充说明与解释学提示。'),
]

P01_PARTS = [
    ('part-goal', '目标槽', '范式回答什么问题：图1 头节点 MI 与适用条件。缺 W1 即无法被匹配。'),
    ('part-preflow', '前置图', '进入范式时必须被消费的问答流图节点，对应 .lan 第一个 {} 块。'),
    ('part-steps', '步骤链', '有序推理步骤，对应 .lan 第二个 {} 块（串行/并行构造）。'),
    ('part-postflow', '后置图', '范式完成时生产的节点；需他人执行的写为启发占位节点。'),
    ('part-closeout', '收尾', '释放、写回、记账；必须与占位并行，不得抢前置。'),
]

P01_STEPS = [
    ('step-bind', '步骤·绑定', '把输入槽绑定到语境项（不产生新节点）。'),
    ('step-invoke', '步骤·调用', '调用一个映射或子范式，读输入槽写输出槽。'),
    ('step-branch', '步骤·分支', '按 Bool 条件择一继续，两支互斥。'),
    ('step-emit', '步骤·产出', '在图2 产出一个节点（含启发占位）。'),
    ('step-close', '步骤·收尾', '释放/写回/记账，作为并行分支的收尾端。'),
]

P01_SLOTS = [
    ('slot-input', '输入槽', '本范式从图1/语境读取的槽。'),
    ('slot-output', '输出槽', '本范式写出的槽；被 Map Occupy 写入者须在 .pi 登录。'),
    ('slot-context', '语境槽', '由父任务继承或语境构造填写的槽。'),
    ('slot-shared', '共享槽', '跨方案复用的槽，须声明所有权，不得双写。'),
    ('slot-occupied', '占用写槽', '被 Occupy 写入的输出槽，未登录即越界。'),
]

P01_CRITERIA = [
    ('criterion-w1', 'W1 目标明确', 'goal 非空且等于图1 头节点 MI；违规则无法匹配、永远待前驱。', 1),
    ('criterion-w2', 'W2 前置有据', 'preflow 非空，或显式标记源头范式（图1 空 + 图2 单节点）；违规即断链。', 2),
    ('criterion-w3', 'W3 步骤有序', 'steps 非空且每步输入由前步输出/前置图/语境提供；违规即 SubEES miss 或错槽。', 4),
    ('criterion-w4', 'W4 产消守恒', 'postflow 非空且每个占位都有生产方；违规即抛出的任务无人接。', 8),
    ('criterion-w5', 'W5 收尾唯一', 'closeout 恰好一处且与占位并行；违规即循环里 Untractable 堆积。', 16),
    ('criterion-w6', 'W6 状态词合法', '无前置→Tractable（工作）/Pending（占位）；有前置→Untractable 或 TraUntractable。', 32),
]

P01_CONCEPTS = [
    ('paradigm', 'paradigm-type', '范式',
     '可复用、可追踪的理性推理结构：目标/前置图/步骤链/后置图/收尾五段齐全。',
     [('has-part', 'ref', 'part-goal'),
      ('note', 'str', '五段部件逐个登记为独立对象；同一对象不得重复 has-part（E0 契约）。')]),
    ('paradigm-family', 'paradigm-type', '范式族',
     '同一目标问题类型下的一组范式，按适用条件与优先级排序。',
     [('note', 'str', '范式族是匹配的检索单位；族内范式共享目标键。')]),
    ('paradigm-instance', 'paradigm-type', '范式实例',
     '一次具体执行：范式键 + 实例键 + 已走步骤 + 轨迹。',
     [('note', 'str', '实例键用于按实例回放轨迹。')]),
    ('paradigm-source', 'paradigm-type', '源头范式',
     '图1 为空、图2 单节点的范式：职责是抛出最开始那个问题。',
     [('note', 'str', '源头范式允许被指向，不按"凭空消费"判错。')]),
    ('wellformed-procedure', 'paradigm-type', '良构判定流程',
     '逐条核验 W1–W6，把违规位累加成 Mask，Mask==0 即良构。',
     [('wellformed-by', 'ref', 'criterion-w1')]),
]

P01_EXAMPLES = [
    ('ex-wellformed-ok', '良构范式示例（三段论判定）',
     'W1–W6 全满足：目标=LogicSyllogismCheck、前置=该任务键占位、步骤=3 步、后置=结论占位、收尾=释放。',
     [('example', 'str', 'Mask=0'), ('satisfies', 'ref', 'criterion-w1')]),
    ('ex-wellformed-bad', '非良构范式示例（收尾抢前置）',
     '占位节点排在收尾链之后：占位的前驱包含 ImGuiDestroy/CopyElement/SemRelease，循环里必然堆积。',
     [('example', 'str', 'Mask=16'), ('violates', 'ref', 'criterion-w5')]),
]


def build_p01():
    spec = new_spec('范式本体知识库', '..\\..\\KRS\\Paradigm_Core_KRS', 0x3E0000,
                    [EPI_SCHEMA_ENTRY])
    pfx = 'p01'
    for tid, zh, doc in P01_TYPES:
        add_type(spec, pfx, tid, zh, doc, 'paradigm-type')
    for qid, zh, doc in P01_QUALS:
        add_qual(spec, pfx, qid, zh, doc)
    for oid, zh, doc in P01_PARTS:
        add_obj(spec, pfx, oid, 'part-type', zh, doc)
    for oid, zh, doc in P01_STEPS:
        add_obj(spec, pfx, oid, 'step-type', zh, doc)
    for oid, zh, doc in P01_SLOTS:
        add_obj(spec, pfx, oid, 'slot-type', zh, doc,
                [('slot-kind', 'str', oid.split('-', 1)[1])])
    for oid, zh, doc, w in P01_CRITERIA:
        add_obj(spec, pfx, oid, 'criterion-type', zh, doc,
                [('bit-weight', 'uint', w)])
    for oid, typ, zh, doc, extra in P01_CONCEPTS:
        add_obj(spec, pfx, oid, typ, zh, doc, extra)
    for oid, zh, doc, extra in P01_EXAMPLES:
        add_obj(spec, pfx, oid, 'paradigm-type', zh, doc, extra)
    add_contract(spec, pfx, 'contract-paradigm-wellformed', '良构判定契约',
                 'ParadigmWellFormed {W1..W6} → {Mask, Ok}',
                 'Mask = W1*1 + W2*2 + W3*4 + W4*8 + W5*16 + W6*32；Ok = (Mask==0)。')
    return spec


# ═══════════════ P02 范式登记知识库 ═══════════════

P02_TYPES = [
    ('registry-type', '登记类型', '登记相关对象的类型：登记表、登记流程。'),
    ('index-type', '索引类型', '索引对象的类型：按目标键/归属库/范式族检索。'),
    ('match-type', '匹配类型', '匹配对象与结果对象的类型。'),
    ('lifecycle-type', '生命周期类型', '登记态与迁移表的类型。'),
    ('rule-type', '规则类型', '匹配规则、优先级规则、并列消解规则的类型。'),
    ('quality-type', '质性类型', '以本库模式登记的质性对象所归属的类型。'),
    ('contract-type', '方法解法契约类型', '方法解法契约对象的类型（对应 Epi_Schema 786451）。'),
]

P02_QUALS = [
    ('registered-as', '登记为', '范式键与登记表项的对应。'),
    ('indexed-by', '索引键', '索引对象按其检索的键。'),
    ('goal-key', '目标键', '范式回答的问题键（= 图1 头节点 MI 的数值化）。'),
    ('priority', '优先级', '更专用的范式优先级更高（数值小者优先）。'),
    ('lifecycle-state', '登记态', 'draft/active/suspended/retired 四态之一。'),
    ('supersedes', '取代', '新版本范式取代旧版本（旧版本转 retired，不删除）。'),
    ('paradigm-of-lib', '归属库', '范式归属的知识库登记超索引。'),
    ('matches', '匹配到', '匹配结果为该范式键。'),
    ('matched-by', '被匹配', '反向：该范式被哪些目标键匹配。'),
    ('transition-to', '可迁移到', '当前状态允许迁移到的目标状态。'),
    ('version-of', '版本', '同一范式族的版本号（递增）。'),
    ('contract-io', '接口约定', '方法解法契约的输入输出编码。'),
    ('example', '例', '典型实例。'),
    ('note', '注释', '补充说明。'),
]

P02_OBJECTS = [
    ('registry-table', 'registry-type', '登记表契约',
     '范式键 → {目标键, 登记态, 优先级, 归属库, 版本}；只存活动口径，不存执行数据。',
     [('note', 'str', '登记表不删除历史项：退役只改登记态。')]),
    ('index-by-goal', 'index-type', '目标键索引',
     '目标键 → 范式键集合；匹配的第一跳。',
     [('indexed-by', 'str', 'goal-key')]),
    ('index-by-lib', 'index-type', '归属库索引',
     '归属库 → 范式键集合；用于"这个库提供了哪些范式"。',
     [('indexed-by', 'str', 'paradigm-of-lib')]),
    ('index-by-family', 'index-type', '范式族索引',
     '范式族 → 范式键集合；用于族内择优。',
     [('indexed-by', 'str', 'belongs-to-family')]),
    ('registry-procedure', 'registry-type', '登记流程',
     '校验 GoalKey/ParadigmKey 非零 → 写入登记表 → 更新三个索引 → 返回登记槽与总数。',
     [('note', 'str', '同键重复登记视为"覆盖登记态与优先级"，不新建槽。')]),
    ('match-rule', 'rule-type', '匹配规则',
     '按目标键取候选集合，只保留 active，优先级数值最小者胜。',
     [('note', 'str', 'draft/suspended/retired 一律不参与匹配。')]),
    ('match-priority', 'rule-type', '优先级规则',
     '越专用（目标键更具体、前置图要求更多）优先级数值越小；同族内新版本优先。',
     [('priority', 'uint', 0)]),
    ('match-tiebreak', 'rule-type', '并列消解',
     '同优先级同版本时取登记更晚者；仍并列则取 ParadigmKey 较小者（确定性）。',
     [('note', 'str', '禁止"先到先得"这类随扫描顺序漂移的裁决。')]),
    ('match-procedure', 'match-type', '匹配流程',
     '目标键 → 索引 → 过滤 active → 按优先级排序 → 并列消解 → 产出 match-result。',
     [('note', 'str', '无命中返回 Miss=1，不抛异常。')]),
    ('match-result', 'match-type', '匹配结果',
     '{ParadigmKey, Priority, 依据键, Miss}；依据键记录是命中索引还是命中族内规则。',
     [('matches', 'str', 'paradigm')]),
    ('state-draft', 'lifecycle-type', '草稿态',
     '可修改、不参与匹配；良构判据未过时停留在此。',
     [('lifecycle-state', 'uint', 0)]),
    ('state-active', 'lifecycle-type', '可用态',
     '参与匹配的正常态；只有良构（Mask==0）的范式可进入。',
     [('lifecycle-state', 'uint', 1)]),
    ('state-suspended', 'lifecycle-type', '暂停态',
     '保留登记与依赖，但不参与匹配（依赖库缺失/冲突排查时使用）。',
     [('lifecycle-state', 'uint', 2)]),
    ('state-retired', 'lifecycle-type', '退役态',
     '仅留档审计：对象不删除，轨迹仍可回读。',
     [('lifecycle-state', 'uint', 3)]),
    ('transition-table', 'lifecycle-type', '迁移表',
     'draft→active；active→suspended；suspended→active；active|suspended→retired。其余迁移非法。',
     [('transition-to', 'str', 'active|suspended|retired')]),
    ('retire-procedure', 'lifecycle-type', '退役流程',
     '置 retired → 从三个索引摘除（保留登记表行）→ 记录取代关系（若有新版）。',
     [('note', 'str', '退役不删除对象：历史轨迹要能回读。')]),
]

P02_EXAMPLES = [
    ('ex-register', '登记示例', 'ParadigmRegister {GoalKey=164000, ParadigmKey=1, Priority=0, State=1} → {Slot=1, Count=1}',
     [('example', 'str', 'GoalKey=164000')]),
    ('ex-match-miss', '匹配未命中示例', '目标键无 active 候选时返回 Miss=1（不抛异常，由调度段决定降级）。',
     [('example', 'str', 'Miss=1')]),
]


def build_p02(p01_entry=None):
    deps = [EPI_SCHEMA_ENTRY] + ([p01_entry] if p01_entry else [])
    spec = new_spec('范式登记知识库', '..\\..\\KRS\\Paradigm_Registry_KRS', 0x3F0000, deps)
    pfx = 'p02'
    for tid, zh, doc in P02_TYPES:
        add_type(spec, pfx, tid, zh, doc, 'registry-type')
    for qid, zh, doc in P02_QUALS:
        add_qual(spec, pfx, qid, zh, doc)
    for oid, typ, zh, doc, extra in P02_OBJECTS:
        add_obj(spec, pfx, oid, typ, zh, doc, extra)
    for oid, zh, doc, extra in P02_EXAMPLES:
        add_obj(spec, pfx, oid, 'registry-type', zh, doc, extra)
    add_contract(spec, pfx, 'contract-paradigm-register', '登记契约',
                 'ParadigmRegister {GoalKey, ParadigmKey, Priority, State} → {Slot, Count}',
                 'State：0=draft 1=active 2=suspended 3=retired；State=1 且良构才参与匹配。')
    add_contract(spec, pfx, 'contract-paradigm-match', '匹配契约',
                 'ParadigmMatch {GoalKey, Ctx} → {ParadigmKey, Priority, Miss}',
                 '只在 active 集合里择优；无命中 Miss=1。')
    add_contract(spec, pfx, 'contract-paradigm-retire', '退役契约',
                 'ParadigmRetire {ParadigmKey} → {Result}',
                 'Result：0=成功 1=键不存在 2=已退役；对象不删除。')
    return spec


# ═══════════════ P03 范式调度知识库 ═══════════════

P03_TYPES = [
    ('dispatch-type', '调度类型', '调度链与调度流程的类型。'),
    ('heuristic-type', '启发类型', '启发占位契约与占位状态的类型。'),
    ('trace-type', '轨迹类型', '轨迹记录、字段与查询的类型。'),
    ('step-run-type', '步骤运行类型', '步骤推进与并行构造的类型。'),
    ('quality-type', '质性类型', '以本库模式登记的质性对象所归属的类型。'),
    ('contract-type', '方法解法契约类型', '方法解法契约对象的类型（对应 Epi_Schema 786451）。'),
]

P03_QUALS = [
    ('inspires', '启发', '范式通过启发占位节点把任务交给具体方案。'),
    ('dispatched-to', '调度到', '调度链的下一段（占位所在库/方案）。'),
    ('step-index', '步骤序号', '推进到第几步（从 1 起）。'),
    ('step-state', '步骤状态', '0=完成 1=继续 2=挂起。'),
    ('trace-of', '轨迹属于实例', '轨迹记录与范式实例的对应。'),
    ('parallel-with', '并行于', '占位节点与收尾链并行，互不抢前置。'),
    ('completes-at', '完成于', '范式的完成判定点（最后一步/收尾返回）。'),
    ('uses-contract', '使用契约', '调度使用哪份启发契约。'),
    ('contract-io', '接口约定', '方法解法契约的输入输出编码。'),
    ('example', '例', '典型实例。'),
    ('note', '注释', '补充说明。'),
]

P03_OBJECTS = [
    ('heuristic-contract', 'heuristic-type', '启发占位契约',
     '占位节点 = （目标方案名 参数名… 输出名 Untractable），label 与参数逐字复制目标图1 头节点。',
     [('uses-contract', 'ref', 'heuristic-state')]),
    ('heuristic-state', 'heuristic-type', '占位状态规定',
     '成为图2 首节点且待他库消费时写 Untractable；poster 单节点写 Pending；链中静态挂起不被捕获。',
     [('note', 'str', '0x100（Pending|Inspire）只能由投递映射产生，.lan 写不出。')]),
    ('dispatch-chain', 'dispatch-type', '调度链',
     '匹配（P02）→ 摆占位 → 捕获 → 构建 → 步骤推进 → 收尾；每段一件，不合并。',
     [('dispatched-to', 'str', 'ParadigmInspire')]),
    ('dispatch-procedure', 'dispatch-type', '调度流程',
     '按范式五段取参数：目标键入匹配、前置图入占位、步骤链入推进、后置图入产出、收尾入并行块。',
     [('note', 'str', '调度不写死实现：占位 label 由范式给出，不由调度器发明。')]),
    ('step-advance', 'step-run-type', '步骤推进',
     '读 StepIdx 与步骤表 → 取下一步输入 → 输出 Next 与 State（0 完成/1 继续/2 挂起）。',
     [('step-index', 'uint', 0)]),
    ('parallel-block', 'step-run-type', '并行块',
     '[ 占位 ][ 收尾链 ] 同一构造内两分支：占位只等真正前置，收尾并行收场。',
     [('parallel-with', 'str', 'closeout'), ('note', 'str', '串行写法会让占位前驱包含整条收尾链，循环里堆积 Untractable。')]),
    ('completion-report', 'dispatch-type', '完成汇总',
     '范式完成时汇总产出槽与轨迹条数，作为上一层的返回。',
     [('completes-at', 'str', 'last-step')]),
    ('trace-record', 'trace-type', '轨迹记录',
     '一条轨迹 = {范式键, 实例键, 步骤序号, 状态, 产出槽}；追加写，不改历史。',
     [('trace-of', 'str', 'paradigm-instance')]),
    ('trace-field', 'trace-type', '轨迹字段',
     '五个字段固定顺序：paradiagmKey/instKey/stepIndex/state/outSlot。',
     [('step-index', 'uint', 5)]),
    ('trace-procedure', 'trace-type', '轨迹记录流程',
     '按实例键追加一条记录 → 返回该实例轨迹条数；条数单调递增。',
     [('note', 'str', '轨迹是"推理过程可管理"的证据链，不许覆盖。')]),
    ('trace-query', 'trace-type', '轨迹回放',
     '按实例键取全部轨迹，按步骤序号升序回放：走过哪些范式、卡在哪一步。',
     [('trace-of', 'str', 'paradigm-instance')]),
]

P03_EXAMPLES = [
    ('ex-inspire', '启发示例（三段论判定范式）',
     '范式 ParadigmSyllogismCheck 的目标键=LogicSyllogismCheck，占位 label 与参数逐字复制该方案图1。',
     [('example', 'str', 'label=LogicSyllogismCheck'), ('inspires', 'str', 'LogicSyllogismCheck')]),
    ('ex-parallel', '并行示例', 'ImGuiRender 之后 [占位][Destroy→CopyElement→SemRelease]：占位只等 Render。',
     [('example', 'str', '[占位][收尾]'), ('parallel-with', 'str', 'closeout')]),
]


def build_p03(p01_entry=None, p02_entry=None):
    deps = [EPI_SCHEMA_ENTRY] + [x for x in (p01_entry, p02_entry) if x]
    spec = new_spec('范式调度知识库', '..\\..\\KRS\\Paradigm_Dispatch_KRS', 0x400000, deps)
    pfx = 'p03'
    for tid, zh, doc in P03_TYPES:
        add_type(spec, pfx, tid, zh, doc, 'dispatch-type')
    for qid, zh, doc in P03_QUALS:
        add_qual(spec, pfx, qid, zh, doc)
    for oid, typ, zh, doc, extra in P03_OBJECTS:
        add_obj(spec, pfx, oid, typ, zh, doc, extra)
    for oid, zh, doc, extra in P03_EXAMPLES:
        add_obj(spec, pfx, oid, 'dispatch-type', zh, doc, extra)
    add_contract(spec, pfx, 'contract-paradigm-inspire', '启发契约',
                 'ParadigmInspire {ParadigmKey, GoalKey} → {InspireSI, StepCount}',
                 '占位签名逐字复制目标图1；返回占位对象 SI 与步骤数。')
    add_contract(spec, pfx, 'contract-paradigm-step', '推进契约',
                 'ParadigmStep {InstKey, StepIdx} → {Next, State}',
                 'State：0=完成 1=继续 2=挂起。')
    add_contract(spec, pfx, 'contract-paradigm-trace', '轨迹契约',
                 'ParadigmTrace {InstKey, StepIdx, State} → {Count}',
                 '按实例键追加，Count 单调递增。')
    return spec


def write_spec(fn, spec):
    p = os.path.join(HERE, fn)
    json.dump(spec, open(p, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
    print('%s objects=%d puts=%d lib=%s offset=0x%06X depends=%s'
          % (fn, len(spec['objects']), len(spec['puts']), spec['lib']['name'],
             spec['lib']['offset'], spec['lib'].get('depends')))
    return p


def main():
    write_spec('paradigm_p01_spec.json', build_p01())
    print('P02/P03 的 depends 需要 P01 的真实 entry：用 tools/paradigm_kb_build.py 串起来建。')


if __name__ == '__main__':
    main()