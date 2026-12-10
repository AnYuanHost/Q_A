# -*- coding: utf-8 -*-
"""构建范畴服务知识库（CategoryService_KRS, 0x560000）与范畴服务调试知识库（CategoryService_Debug_KRS, 0x700000）。

职责：
1. 在系统内核知识库（KRS_Base, context=2）确保 6 个范畴元词表对象存在；
2. 更新 SandboxDebug_KRS 中的 CategoryDebugSim 模拟原语登记项并持久化；
3. 创建/更新 CategoryService_KRS（0x560000），写入范畴元类型、16 个范畴服务质性、
   9 大平台知识域分类实例、4 类供给模式实例、3 类界限裁决实例、4 个 C++ 原语规格、
   7 套维护方案规格、4 类范畴漂移故障实例与 3 个上游跨库意向性锚点，并归档 7 套正式 .lan/.pi 方案；
4. 创建/更新 CategoryService_Debug_KRS（0x700000），生成并归档 3 套 *_DbgReplace.{lan,pi}
   子图替换方案，登记拆分检验案例至 tools/dbg_cases.all.json 与前端数据目录。

用法（需在独占 Service_Base.exe --daemon 会话下执行）：
  python -X utf8 tools/category_service_kb_gen.py --apply
"""
import collections
import contextlib
import io
import json
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
KRS_DIR = os.path.join(ROOT, 'KRS')
SOL_DIR = os.path.join(KRS_DIR, 'Data', 'KRS_Solution')
sys.path.insert(0, HERE)

Q_OF_TYPE, Q_STABLE_ID, Q_DISPLAY_ZH, Q_DOC = 786462, 786463, 786464, 786466

SERVICE_ENTRY = 65623
WORKSHOP_ENTRY = 65633
ASSIST_ENTRY = 65638
SANDBOX_DEBUG_ENTRY = 66206

CAT_NAME = '范畴服务知识库'
CAT_DIR = 'CategoryService_KRS'
CAT_FOLDER = '..\\..\\KRS\\CategoryService_KRS'
CAT_OFFSET = 0x560000
CAT_PFX = 'cat'

CAT_DBG_NAME = '范畴服务调试知识库'
CAT_DBG_DIR = 'CategoryService_Debug_KRS'
CAT_DBG_FOLDER = '..\\..\\KRS\\CategoryService_Debug_KRS'
CAT_DBG_OFFSET = 0x700000
CAT_DBG_PFX = 'catdbg'

KERNEL_META_SPECS = [
    ('CategoryInfoType', '范畴信息类型',
     '范畴元类型：标识某意向性对象为知识库权威的自身范畴认识（CategoryInfo）实例。'),
    ('CategoryDomain', '范畴域标识',
     '自身范畴质性：记录知识库所属平台范畴域、二级角色与服务供给模式编码。'),
    ('CategoryConceptScope', '范畴概念疆界',
     '自身范畴质性：记录知识库管辖的超索引偏移段、对象规模及核心类型/质性/概念摘要（UTF-8 JSON）。'),
    ('CategoryProvidedServices', '范畴服务能力',
     '自身范畴质性：记录知识库对外承诺提供的 C++ Map 原语、归档解决方案、可受理任务键与概念检索主题（UTF-8 JSON）。'),
    ('CategoryBoundaryPolicy', '范畴界限契约',
     '自身范畴质性：记录知识库的服务受理判据（inScope）、越界排除项（outOfScope）、协同委派映射（delegatedTo）与拒绝规则（UTF-8 JSON）。'),
    ('CategoryVerifiedFlag', '范畴核定状态',
     '自身范畴质性：布尔质料 true 表示该知识库的自身范畴信息已通过范畴服务一致性核验。'),
]

CAT_FORMAL_SOLUTIONS = [
    'CategoryDefinePipelineSource',
    'CategoryDefinePipeline',
    'CategoryDeriveBoundary',
    'CategoryVerifyMaintain',
    'CategoryBoundaryAdjudicateSource',
    'CategoryBoundaryAdjudicate',
    'CategoryCheckDispatch',
]

CAT_DBG_REPLACEMENTS = [
    ('CategoryDeriveBoundary', ['TargetEntry', 'DomainTag'], 'SyncOk', 9210),
    ('CategoryVerifyMaintain', ['TargetEntry', 'SyncOk'], 'VerifyOk', 9220),
    ('CategoryCheckDispatch', ['TargetEntry', 'QuerySymbol'], 'ChildVerdict', 9230),
]

CAT_DBG_CASES = [
    {
        'id': 'cat_define_pipeline_decomp',
        'owner': CAT_DBG_DIR,
        'targetKb': CAT_DIR,
        'name': 'CategoryDefinePipeline',
        'stem': 'CategoryDefinePipeline',
        'rounds': 180,
        'args': {
            'TargetEntry': 65623,
        },
        'stubs': {
            'CategoryDeriveBoundary': {
                'stem': 'CategoryDeriveBoundary_DbgReplace',
                'out': 10,
            },
            'CategoryVerifyMaintain': {
                'stem': 'CategoryVerifyMaintain_DbgReplace',
                'out': 20,
            },
        },
        'expect': {
            'ProbeOk': 1,
            'SyncOk': 10,
            'VerifyOk': 20,
            'PipelineCode': 30,
        },
        'expectStubs': [
            'CategoryDeriveBoundary',
            'CategoryVerifyMaintain',
        ],
        'note': '检验 CategoryDefinePipeline 父方案先经 CategoryProbe 实时探测目标知识库，再拆分为 CategoryDeriveBoundary 与 CategoryVerifyMaintain 两个启发性子任务并汇聚求和（10+20=30）。',
    },
    {
        'id': 'cat_boundary_adjudicate_decomp',
        'owner': CAT_DBG_DIR,
        'targetKb': CAT_DIR,
        'name': 'CategoryBoundaryAdjudicate',
        'stem': 'CategoryBoundaryAdjudicate',
        'rounds': 160,
        'args': {
            'TargetEntry': 65623,
        },
        'stubs': {
            'CategoryCheckDispatch': {
                'stem': 'CategoryCheckDispatch_DbgReplace',
                'out': 2,
            },
        },
        'expect': {
            'AdjProbeOk': 1,
            'ChildVerdict': 2,
            'VerdictCode': 2,
        },
        'expectStubs': [
            'CategoryCheckDispatch',
        ],
        'note': '检验 CategoryBoundaryAdjudicate 父方案探测目标知识库后拆分为 CategoryCheckDispatch 启发性子任务并回写界限裁决码（VerdictCode=2 委派态）。',
    },
]


def write_no_bom(path, text):
    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(text.encode('utf-8'))


def generate_debug_solutions():
    sol_out = os.path.join(KRS_DIR, CAT_DBG_DIR, 'solutions')
    os.makedirs(sol_out, exist_ok=True)
    stems = []
    for task_nm, params, out_var, def_val in CAT_DBG_REPLACEMENTS:
        stem = task_nm + '_DbgReplace'
        dom_str = '( %s )' % (' '.join(params))
        lan_txt = (
            '{\n'
            '\t%s\n'
            '\t%s\n'
            '\t%s\n'
            '\tPending\n'
            '}\n'
            '{\n'
            '\tCategoryDebugSim\n'
            '\t( SimKeyS SimDefaultOut )\n'
            '\t%s\n'
            '\tTractable\n'
            '}\n'
        ) % (task_nm, dom_str, out_var, out_var)

        pi_lines = [
            'EmptyElement EmptyElement Null Unlimited Common',
            'Engine SuperIndex 2 Unlimited Common',
        ]
        for idx, p in enumerate(params):
            if p == 'DomainTag':
                pi_lines.append('%s String dom.service:core:solution Unlimited Common' % p)
            elif p == 'QuerySymbol':
                pi_lines.append('%s String ServicePack Unlimited Common' % p)
            else:
                pi_lines.append('%s UInt %d Unlimited Common' % (p, 65623 + idx))
        pi_lines.append('%s UInt %d Unlimited Login' % (out_var, 80 + len(stems)))
        pi_lines.append('SimKeyS String %s Unlimited Common' % task_nm)
        pi_lines.append('SimDefaultOut UInt %d Unlimited Common' % def_val)
        write_no_bom(os.path.join(sol_out, stem + '.lan'), lan_txt)
        write_no_bom(os.path.join(sol_out, stem + '.pi'), '\n'.join(pi_lines) + '\n')
        stems.append(stem)
    return stems


def build_category_service_spec(anchor_sis):
    spec = {
        'lib': {
            'name': CAT_NAME,
            'folder': CAT_FOLDER,
            'offset': CAT_OFFSET,
            'depends': [SERVICE_ENTRY, ASSIST_ENTRY, WORKSHOP_ENTRY],
        },
        'objects': [],
        'puts': [],
    }

    def std(n, zh, doc, t):
        return [
            {'obj': n, 'q': Q_OF_TYPE, 'dataSI': t},
            {'obj': n, 'q': Q_DISPLAY_ZH, 'data': zh},
            {'obj': n, 'q': Q_DOC, 'data': doc},
            {'obj': n, 'q': Q_STABLE_ID, 'data': n},
        ]

    def add_type(tid, zh, doc):
        n = '%s:type:%s' % (CAT_PFX, tid)
        spec['objects'].append({'id': tid, 'name': n})
        spec['puts'] += std(n, zh, doc, '%s:type:category-type' % CAT_PFX)

    def add_qual(qid, zh, doc):
        n = '%s:q:%s' % (CAT_PFX, qid)
        spec['objects'].append({'id': qid, 'name': n})
        spec['puts'] += std(n, zh, doc, '%s:type:category-type' % CAT_PFX)

    def add_obj(oid, typ, zh, doc, extra=()):
        n = '%s:c:%s' % (CAT_PFX, oid)
        spec['objects'].append({'id': oid, 'name': n})
        spec['puts'] += std(n, zh, doc, '%s:type:%s' % (CAT_PFX, typ))
        for qid, kind, val in extra:
            p = {'obj': n, 'q': '%s:q:%s' % (CAT_PFX, qid)}
            if kind == 'si_raw':
                p['dataSI'] = int(val)
            elif kind == 'ref':
                p['dataSI'] = '%s:c:%s' % (CAT_PFX, val)
            elif kind == 'uint':
                p['dataUInt'] = int(val)
            else:
                p['data'] = str(val)
            spec['puts'].append(p)
        return n

    types = [
        ('category-type', '范畴元类型', '范畴服务知识库全部本体对象的顶层元类型。'),
        ('domain-taxonomy-type', '知识域分类类型', '划分平台全部知识库所属学科/工程领域的分类节点类型。'),
        ('service-mode-type', '服务供给模式类型', '描述知识库对外提供知识服务的形态（原语算子/方案编排/静态概念/子图替换检验）。'),
        ('boundary-verdict-type', '界限裁决结果类型', '范畴界限裁决的三值语义类型（范畴内受理 / 越界委派 / 越界拒绝）。'),
        ('primitive-spec-type', '范畴服务原语规格类型', '登记范畴服务 C++ Map 原语与宿主服务 op 的输入输出契约。'),
        ('workflow-spec-type', '范畴维护方案规格类型', '登记本库归档的范畴确立、界限裁决与漂移维护 .lan 解决方案。'),
        ('drift-issue-type', '范畴漂移故障类型', '描述知识库演化过程中自身范畴声明与实际能力脱节的诊断规则。'),
    ]
    for tid, zh, doc in types:
        add_type(tid, zh, doc)

    quals = [
        ('domain-code', '范畴域编码', '平台范畴域唯一短码（如 dom.kernel、dom.formal、dom.epistemology）。'),
        ('layer-tier', '架构层级', '所属平台架构分层（L0-Kernel / L1-Engine / L1-Domain / L2-UI / L3-Service / L4-Debug）。'),
        ('in-scope-rule', '域内准入准则', '归入该范畴域的知识库必须具备的核心职责特征。'),
        ('out-scope-rule', '域外排除准则', '该范畴域明确禁止越界承担的外部职责。'),
        ('mode-code', '供给模式编码', 'primitive / solution / concept / debug_sim。'),
        ('mode-criteria', '模式判定判据', '依据导出映射数、归档方案数与目录特征判定供给模式的规则。'),
        ('verdict-code', '裁决状态码', '1=InScope（范畴内受理）、2=Delegated（越界委派协同）、0=OutOfScope（越界拒绝挂起）。'),
        ('verdict-action', '裁决后续动作', '问答流图或调用方收到该裁决码后的标准处置动作。'),
        ('map-symbol', '原语映射符号', '对应 C++ SvcPMapTable 注册的 Map 符号名。'),
        ('op-name', '服务操作名', '对应 ServiceDaemon.cpp 的 category.* 服务交换 op 名。'),
        ('domain-sig', '定义域槽签名', '原语或方案的输入槽位与类型契约。'),
        ('range-sig', '值域槽签名', '原语或方案的输出槽位与类型契约。'),
        ('sol-stem', '方案脚本名', '归档 .lan/.pi 解决方案名称。'),
        ('child-tasks', '拆分子任务集', '父方案在后置问答流图中抛出的 Untractable 启发性子任务列表。'),
        ('drift-code', '漂移诊断码', '1=缺失 CategoryInfo、2=必填槽残缺、3=方案清单失配、4=委派目标与 ConnInfo 失配。'),
        ('upstream-anchor', '上游依赖锚点', '指向 Service_KRS / Assist_KRS / Workshop_KRS 权威对象的跨库意向性引用锚点。'),
    ]
    for qid, zh, doc in quals:
        add_qual(qid, zh, doc)

    domains = [
        ('dom-kernel', '内核基座域', 'dom.kernel', 'L0-Kernel',
         '负责基础元素/集合/映射（ESM）、超索引字典、质料类型编码及基础字面量常量注册（KRS_Base、MaterialType_KRS、Constant_KRS）。',
         '不承载上层业务问答流图、界面绘制或领域专门推理。'),
        ('dom-engine', '自举与流图引擎域', 'dom.engine', 'L1-Engine',
         '负责问答流图捕获-筛选-语境指派-子图构建替换、子零轮询机生命周期调度与流图碎片压实维护（Bootstrap_KRS、ZeroPolling*_KRS、Context_KRS、Filter_KRS、QuestionFlowMaintain_KRS）。',
         '不定义具体学科领域概念，不直接处理前端协议或业务案例语义。'),
        ('dom-formal', '形式逻辑与数学计算域', 'dom.formal', 'L1-Domain',
         '负责形式结构、集合论公理、四则/幂模数值求值以及词项/直言命题/三段论形式演绎推理（Form_KRS、SetTheory*_KRS、Math*_KRS、Calc*_KRS、Logic_*_KRS）。',
         '不承担跨进程服务路由、GUI 控件渲染或经验哲学文献考据。'),
        ('dom-epistemology', '认识论与意向性理论域', 'dom.epistemology', 'L1-Domain',
         '承载 25 个认识论与意向性认知理论知识库（Epi_*_KRS），提供中西方认识论流派、知识来源、辩护理论、认知行为、信念修正与探究案例的结构化概念检索服务。',
         '纯静态概念与论证关系供给库，不导出 C++ 算子映射，不执行有副作用的系统 I/O。'),
        ('dom-service', '系统服务与工程治理域', 'dom.service', 'L3-Service',
         '负责前后端 TLV 文件交换协议、受控写门控与编译归档、新库构建辅助及全仓知识库范畴界定与维护（Service_KRS、Workshop_KRS、Assist_KRS、CategoryService_KRS）。',
         '不越界替代业务领域库执行算术、逻辑推导或具体学科概念解释。'),
        ('dom-agent-monitor', '多智能体与运行监控域', 'dom.agent_monitor', 'L3-Service',
         '负责子智能体注册/信箱通信协同以及宿主运行指标采样、阈值规则评估与增量告警输出（SubAgent_KRS、Monitor_KRS）。',
         '子零轮询机底层线程句柄委托 ZeroPollingRun_KRS 管理，不在监控库内自建后台轮询线程。'),
        ('dom-ui', '声明式界面与即时渲染域', 'dom.ui', 'L2-UI',
         '严格分层管辖声明式界面结构树（UiFrame_KRS）、渲染解释桥（UiRender_KRS）与即时模式 GUI 原语/控件编解码/主题配色（ImGuiCore/Widget/Theme_KRS）。',
         'UiFrame 不耦合具体渲染后端，ImGuiTheme/Widget 不执行窗口消息循环，业务数据拉取委托服务域原语。'),
        ('dom-paradigm-doc', '管理范式与知识文档域', 'dom.paradigm_doc', 'L1-Domain',
         '负责管理范式本体/登记/调度/三段论案例结论展示（Paradigm_*_KRS、CaseFixture_KRS）以及平台内核 API/手册/笔记文档结构化导览（Doc*_KRS）。',
         '形式三段论校验委派给三段论逻辑域，底层对象存储与检索复用内核检索原语。'),
        ('dom-debug', '沙盒与领域调试检验域', 'dom.debug', 'L4-Debug',
         '涵盖 SandboxDebug_KRS 与 17 个 *_Debug_KRS，专职在隔离沙盒中提供 *DebugSim 模拟原语、*_DbgReplace 子图替换方案与父子拆分回归案例。',
         '严禁介入正式生产环境业务问答流图，仅在 --sandbox 沙盒模式下激活执行。'),
    ]
    for oid, zh, code, tier, ins, outs in domains:
        add_obj(oid, 'domain-taxonomy-type', zh,
                '平台九大范畴域之一（%s，层级 %s）：%s' % (code, tier, ins),
                [
                    ('domain-code', 'str', code),
                    ('layer-tier', 'str', tier),
                    ('in-scope-rule', 'str', ins),
                    ('out-scope-rule', 'str', outs),
                ])

    modes = [
        ('mode-primitive', '原语算子供给模式', 'primitive',
         '导出最小完备 C++ Map 原语（注册于 SvcPMapTable / SvcUmsFwdTable），提供脚本层不可直接组合表达的底层算子能力。'),
        ('mode-solution', '问答方案编排模式', 'solution',
         '归档 0x27 .lan/.pi 解决方案，通过前置匹配模板与后置子任务流图（含 Untractable 启发拆分）对外提供问题求解服务。'),
        ('mode-concept', '静态概念检索模式', 'concept',
         '不绑定私有 C++ DLL、不执行副作用编排，专注承载结构化类型-质性-概念关系图谱，由 KBOpFindObject/KBOpFetch 统一检索。'),
        ('mode-debug-sim', '子图替换检验模式', 'debug_sim',
         '面向被测本体知识库提供 *DebugSim 模拟原语与 *_DbgReplace 替换解决方案，在沙盒中经 SolutionReplace 检验父方案拆分正确性。'),
    ]
    for oid, zh, mcode, crit in modes:
        add_obj(oid, 'service-mode-type', zh, crit, [
            ('mode-code', 'str', mcode),
            ('mode-criteria', 'str', crit),
        ])

    verdicts = [
        ('verdict-in-scope', '范畴内受理（InScope）', 1,
         '请求符号命中目标知识库 CategoryInfo 声明的导出原语、归档方案、受理任务键或概念主题，由本库直接受理执行。'),
        ('verdict-delegated', '越界协同委派（Delegated）', 2,
         '请求符号超出目标库直接供给范围，但命中本库 CategoryBoundaryPolicy.delegatedTo 与 ConnInfo 声明的依赖知识库范畴，返回委派目标 entry 交由下游协同解答。'),
        ('verdict-out-of-scope', '越界拒绝挂起（OutOfScope）', 0,
         '请求符号既不在本库服务能力清单内，亦无任何已声明依赖库承接，判定越界拒绝受理或保留挂起等待重路由。'),
    ]
    for oid, zh, vcode, act in verdicts:
        add_obj(oid, 'boundary-verdict-type', zh, act, [
            ('verdict-code', 'uint', vcode),
            ('verdict-action', 'str', act),
        ])

    prims = [
        ('prim-category-probe', '范畴实时内省原语（CategoryProbe）',
         'CategoryProbe', 'category.inspect',
         'Order{ TargetEntryOrName }',
         'Order{ ok:UInt, entry:UInt, context:UInt, objCount:UInt, solCount:UInt, hasCategory:UInt, profileJson:Stream }',
         '实时内省任意已挂载知识库的语境对象规模、0x27 归档方案数及 CategoryInfo 存在状态。'),
        ('prim-category-boundary-check', '范畴界限裁决原语（CategoryBoundaryCheck）',
         'CategoryBoundaryCheck', 'category.check',
         'Order{ TargetEntryOrName, QuerySymbolStream }',
         'Order{ verdict:UInt(1/2/0), ownerEntry:UInt, delegateEntry:UInt, reason:Stream }',
         '依据目标库及其受依赖库的 CategoryInfo 与 ConnInfo，对请求能力给出受理(1)/委派(2)/越界(0)三值裁决。'),
        ('prim-category-sync', '范畴登记同步原语（CategorySync）',
         'CategorySync', 'category.register',
         'Order{ TargetEntry:UInt, DomainTag:Stream, ScopeJson:Stream, ServicesJson:Stream, BoundaryJson:Stream }',
         'Order{ ok:UInt, categorySI:UInt, verified:UInt }',
         '幂等创建或更新目标知识库的 CategoryInfo（范畴信息）意向性对象并置核定标记。'),
        ('prim-category-audit', '范畴漂移审计原语（CategoryAudit）',
         'CategoryAudit', 'category.audit',
         'Order{ TargetEntryOrName }',
         'Order{ ok:UInt, categorySI:UInt, driftCode:UInt(0..4), summary:Stream }',
         '校验目标知识库 CategoryInfo 五槽完备性、服务界限契约合法性及委派目标与挂载依赖的一致性。'),
    ]
    for oid, zh, msym, opnm, dsig, rsig, doc in prims:
        add_obj(oid, 'primitive-spec-type', zh, doc, [
            ('map-symbol', 'str', msym),
            ('op-name', 'str', opnm),
            ('domain-sig', 'str', dsig),
            ('range-sig', 'str', rsig),
        ])

    workflows = [
        ('sol-define-source', '范畴确立流水线源头方案', 'CategoryDefinePipelineSource', 'CategoryDefinePipeline',
         '顶层源头方案：产出 CategoryDefinePipeline 挂起任务，满足全部解决方案流图生产-消费不变式。'),
        ('sol-define-pipeline', '范畴确立与维护父方案', 'CategoryDefinePipeline',
         'CategoryDeriveBoundary, CategoryVerifyMaintain',
         '父方案：先调用 CategoryProbe 内省目标库，再拆分为范畴界限核定写入与范畴漂移审计两个启发性子任务并汇聚结果。'),
        ('sol-derive-boundary', '范畴界限核定写入子方案', 'CategoryDeriveBoundary', '—',
         '子方案：承接父方案拆分出的范畴界限核定任务，调用 CategorySync 将范畴定义写入目标知识库。'),
        ('sol-verify-maintain', '范畴漂移审计子方案', 'CategoryVerifyMaintain', '—',
         '子方案：承接父方案拆分出的维护核验任务，调用 CategoryAudit 验证零漂移。'),
        ('sol-adjudicate-source', '服务界限裁决源头方案', 'CategoryBoundaryAdjudicateSource', 'CategoryBoundaryAdjudicate',
         '顶层源头方案：产出 CategoryBoundaryAdjudicate 挂起任务，满足生产-消费不变式。'),
        ('sol-adjudicate-parent', '知识服务界限裁决父方案', 'CategoryBoundaryAdjudicate', 'CategoryCheckDispatch',
         '父方案：先探测确认目标库在线，再抛出 CategoryCheckDispatch 启发性子任务完成 InScope/Delegated/OutOfScope 裁决。'),
        ('sol-check-dispatch', '界限裁决执行子方案', 'CategoryCheckDispatch', '—',
         '子方案：调用 CategoryBoundaryCheck 原语提取目标库对请求符号的最终裁决码。'),
    ]
    for oid, zh, stem, children, doc in workflows:
        add_obj(oid, 'workflow-spec-type', zh, doc, [
            ('sol-stem', 'str', stem),
            ('child-tasks', 'str', children),
        ])

    drifts = [
        ('drift-missing-object', '缺失自身范畴对象（漂移码 1）', 1,
         '知识库尚未创建 CategoryInfo（范畴信息）意向性对象，需执行 CategoryDefinePipeline 或 category.register 建立自身范畴。'),
        ('drift-incomplete-slots', '范畴质性槽残缺（漂移码 2）', 2,
         'CategoryInfo 对象缺少范畴域、概念疆界、服务能力、界限契约或核定标记中任一必填质性槽。'),
        ('drift-contract-malformed', '服务或界限契约失配（漂移码 3）', 3,
         'CategoryProvidedServices 或 CategoryBoundaryPolicy JSON 结构残缺或与本库真实供给模式不一致。'),
        ('drift-delegation-mismatch', '委派目标失配（漂移码 4）', 4,
         'CategoryBoundaryPolicy.delegatedTo 指向了不存在或未挂载的目标知识库，需与 ConnInfo 依赖同步对齐。'),
    ]
    for oid, zh, dcode, doc in drifts:
        add_obj(oid, 'drift-issue-type', zh, doc, [
            ('drift-code', 'uint', dcode),
        ])

    for key, zh, tdir in (
        ('service', '服务知识库协同锚点', 'Service_KRS'),
        ('assist', '辅助知识库协同锚点', 'Assist_KRS'),
        ('workshop', '工作坊知识库协同锚点', 'Workshop_KRS'),
    ):
        asi = anchor_sis.get(tdir, 0)
        ex = [('domain-code', 'str', tdir)]
        if asi:
            ex.append(('upstream-anchor', 'si_raw', asi))
        add_obj('anchor-' + key, 'category-type', zh,
                '显式绑定上游基础服务库 %s 的独占意向性对象锚点，供范畴服务原语与维护方案协同调用。' % tdir,
                ex)

    return spec


def build_category_debug_spec(cat_entry, cat_anchor_si, p08_sim_si, dbg_stems):
    spec = {
        'lib': {
            'name': CAT_DBG_NAME,
            'folder': CAT_DBG_FOLDER,
            'offset': CAT_DBG_OFFSET,
            'depends': [cat_entry, SANDBOX_DEBUG_ENTRY],
        },
        'objects': [],
        'puts': [],
    }

    def std(n, zh, doc, t):
        return [
            {'obj': n, 'q': Q_OF_TYPE, 'dataSI': t},
            {'obj': n, 'q': Q_DISPLAY_ZH, 'data': zh},
            {'obj': n, 'q': Q_DOC, 'data': doc},
            {'obj': n, 'q': Q_STABLE_ID, 'data': n},
        ]

    def add_type(tid, zh, doc):
        n = '%s:type:%s' % (CAT_DBG_PFX, tid)
        spec['objects'].append({'id': tid, 'name': n})
        spec['puts'] += std(n, zh, doc, '%s:type:debug-type' % CAT_DBG_PFX)

    def add_qual(qid, zh, doc):
        n = '%s:q:%s' % (CAT_DBG_PFX, qid)
        spec['objects'].append({'id': qid, 'name': n})
        spec['puts'] += std(n, zh, doc, '%s:type:debug-type' % CAT_DBG_PFX)

    def add_obj(oid, typ, zh, doc, extra=()):
        n = '%s:c:%s' % (CAT_DBG_PFX, oid)
        spec['objects'].append({'id': oid, 'name': n})
        spec['puts'] += std(n, zh, doc, '%s:type:%s' % (CAT_DBG_PFX, typ))
        for qid, kind, val in extra:
            p = {'obj': n, 'q': '%s:q:%s' % (CAT_DBG_PFX, qid)}
            if kind == 'si_raw':
                p['dataSI'] = int(val)
            elif kind == 'uint':
                p['dataUInt'] = int(val)
            else:
                p['data'] = str(val)
            spec['puts'].append(p)

    add_type('debug-type', '专属调试类型', '范畴服务调试知识库的顶层调试对象类型。')
    add_type('sim-prim-type', '领域模拟原语类型', '封装本库提供给沙盒调试库使用的确定性模拟原语（CategoryDebugSim）。')
    add_type('target-bind-type', '被测本体绑定类型', '显式指向范畴服务知识库权威对象的跨库意向性锚点。')
    add_type('replace-sol-type', '子图替换方案类型', '用于经 SolutionReplace 替换范畴服务父方案 Untractable 启发性子任务的模拟方案。')
    add_type('decomp-case-type', '父子拆分检验案例类型', '检验范畴服务父解决方案拆分为子任务后完整收敛的声明式回归案例。')

    add_qual('sim-symbol', '模拟映射符号', 'C++ 导出的模拟原语 Map 符号名。')
    add_qual('sandbox-sim-ref', '沙盒调试原语登记引用', '指向 SandboxDebug_KRS 中对应模拟原语登记对象的超索引引用。')
    add_qual('target-anchor-ref', '被测库对象锚点引用', '指向 CategoryService_KRS 独占对象的超索引引用。')
    add_qual('target-kb-dir', '被测库目录', '被测本体知识库目录标识。')
    add_qual('replace-target-task', '被替换子任务名', '父方案后置问答流图中待替换的启发性节点名。')
    add_qual('replace-stem', '替换方案脚本名', '本库 solutions/ 目录下的替换脚本 stem。')
    add_qual('case-parent', '被测父方案', '案例投递并检验其子任务拆分过程的父方案名。')
    add_qual('case-stubs', '替换桩集合', '案例运行前注入 DbgRoutes 的子任务→替换方案映射。')
    add_qual('case-expect', '收敛断言', '父方案收敛后的输出槽与模拟原语命中轨迹断言。')

    sim_extra = [('sim-symbol', 'str', 'CategoryDebugSim')]
    if p08_sim_si:
        sim_extra.append(('sandbox-sim-ref', 'si_raw', p08_sim_si))
    add_obj('sim-primitive', 'sim-prim-type', '范畴服务调试模拟原语（CategoryDebugSim）',
            '为 CategoryService_KRS 的后置流图 Untractable 启发性节点提供类型保持输出与调用轨迹记录。',
            sim_extra)

    t_ex = [('target-kb-dir', 'str', CAT_DIR)]
    if cat_anchor_si:
        t_ex.append(('target-anchor-ref', 'si_raw', cat_anchor_si))
    add_obj('target-kb-0', 'target-bind-type', '被测本体锚点·CategoryService_KRS',
            '绑定被测本体知识库 CategoryService_KRS 的权威意向性对象锚点，维护范畴服务功能与方案拆分正确性。',
            t_ex)

    for st in dbg_stems:
        tgt = st[:-len('_DbgReplace')]
        add_obj('rep-' + tgt.lower(), 'replace-sol-type', '替换方案·' + st,
                '通过 SolutionReplace 替换父方案抛出的启发性子任务 %s，调用 CategoryDebugSim 完成确定性闭环。' % tgt,
                [
                    ('replace-target-task', 'str', tgt),
                    ('replace-stem', 'str', st),
                    ('sim-symbol', 'str', 'CategoryDebugSim'),
                ])

    for c in CAT_DBG_CASES:
        cid = c['id']
        stubs_s = ', '.join('%s->%s' % (k, v.get('stem')) for k, v in (c.get('stubs') or {}).items())
        exp_s = json.dumps({'expect': c.get('expect', {}), 'expectStubs': c.get('expectStubs', [])}, ensure_ascii=False)
        add_obj('case-' + cid, 'decomp-case-type', '拆分检验·' + cid,
                '检验父方案 %s 的子任务分解与汇聚闭环（替换桩：%s）。' % (c['stem'], stubs_s),
                [
                    ('case-parent', 'str', c['stem']),
                    ('case-stubs', 'str', stubs_s),
                    ('case-expect', 'str', exp_s),
                ])
    return spec


def update_dbg_cases_json():
    for path in (
        os.path.join(HERE, 'dbg_cases.all.json'),
        os.path.join(ROOT, '前端网页', 'app', 'server', 'data', 'dbg_cases.all.json'),
    ):
        if not os.path.isfile(path):
            continue
        raw = json.load(open(path, encoding='utf-8'))
        cases = [c for c in (raw.get('cases') or []) if c.get('owner') != CAT_DBG_DIR]
        cases.extend(CAT_DBG_CASES)
        write_no_bom(path, json.dumps({'cases': cases}, ensure_ascii=False, indent=2) + '\n')
        print('[CASES] Updated %s (total=%d)' % (path, len(cases)))


def ensure_kernel_meta_objects():
    import epi
    with contextlib.redirect_stdout(io.StringIO()):
        _, rows, _ = epi.call('kbase.objects', {'context': 2}, verbose=False)
    found = {}
    for r in (rows or []):
        if not isinstance(r, dict) or not r.get('si'):
            continue
        si = int(r['si'])
        nm = (r.get('name') or '').strip()
        for sid, zh, _ in KERNEL_META_SPECS:
            if nm in (sid, zh):
                found[sid] = si
        if si >= 66170 and len(found) < len(KERNEL_META_SPECS):
            with contextlib.redirect_stdout(io.StringIO()):
                ok_d, det, _ = epi.call('kbase.object', {'context': 2, 'si': si}, verbose=False)
            if ok_d and isinstance(det, dict):
                for p in (det.get('pairs') or []):
                    if p.get('q') == Q_STABLE_ID:
                        v = str((p.get('m') or {}).get('v') or '').strip()
                        for sid, _, _ in KERNEL_META_SPECS:
                            if v == sid:
                                found[sid] = si
    for sid, zh, doc in KERNEL_META_SPECS:
        if sid in found:
            print('[META-CTX2] exists  %-28s si=%d' % (sid, found[sid]))
            continue
        with contextlib.redirect_stdout(io.StringIO()):
            ok_c, pay_c, err_c = epi.call('kb.obj.create', {'context': 2, 'name': zh}, verbose=False)
        assert ok_c and isinstance(pay_c, dict) and pay_c.get('si'), 'create ctx2 %s failed: %s' % (sid, err_c)
        qsi = int(pay_c['si'])
        for q, v in ((65540, zh), (Q_STABLE_ID, sid), (Q_DISPLAY_ZH, zh), (Q_DOC, doc)):
            with contextlib.redirect_stdout(io.StringIO()):
                ok_p, _, err_p = epi.call('kb.obj.put', {'context': 2, 'si': qsi, 'quality': q, 'data': v}, verbose=False)
            assert ok_p, 'put ctx2 %s q=%d failed: %s' % (sid, q, err_p)
        found[sid] = qsi
        print('[META-CTX2] created %-28s si=%d' % (sid, qsi))
    manifest_p = os.path.join(HERE, '_kernel_category_meta.json')
    write_no_bom(manifest_p, json.dumps(found, ensure_ascii=False, indent=2) + '\n')
    return found


def adopt_and_merge_kb(kb_dir, entry, context):
    import epi
    d = os.path.join(KRS_DIR, kb_dir)
    with contextlib.redirect_stdout(io.StringIO()):
        _, cur_ob, _ = epi.call('kbase.objects', {'context': context}, verbose=False)
    in_mem = {int(x['si']) for x in (cur_ob or []) if isinstance(x, dict) and x.get('si')}
    loose_sis = []
    if os.path.isdir(d):
        loose_sis = sorted(
            int(fn[:-4]) for fn in os.listdir(d)
            if fn.endswith('.txt') and fn[:-4].isdigit() and int(fn[:-4]) >= 0x10000
        )
    adopted = 0
    for si in loose_sis:
        if si not in in_mem:
            with contextlib.redirect_stdout(io.StringIO()):
                ok_ad, _, _ = epi.call('kb.obj.adopt', {'entry': entry, 'si': si}, verbose=False)
            if ok_ad:
                adopted += 1
                in_mem.add(si)
    max_si = max(in_mem) if in_mem else (max(loose_sis) if loose_sis else 0)
    if max_si:
        with contextlib.redirect_stdout(io.StringIO()):
            epi.call('kb.obj.resync', {'entry': entry, 'endSI': max_si}, verbose=False)
    with contextlib.redirect_stdout(io.StringIO()):
        ok_m, pay_m, err_m = epi.call('kbase.merge', {'entry': entry}, verbose=False)
    assert ok_m, 'kbase.merge %s (entry=%d) failed: %s (%s)' % (kb_dir, entry, err_m, pay_m)
    return adopted, max_si


def archive_solutions_into_kb(kb_dir, kb_offset, entry, context, sol_pairs, force=False):
    import epi
    import kb_depend_audit as kda
    existing = set() if force else set(
        st for st, via in kda.disk_solution_hits(kb_dir, {s.lower() for s, _, _ in sol_pairs}).items()
        if via == 'archive'
    )
    archived_new = 0
    for stem, lan_abs, pi_abs in sol_pairs:
        if stem.lower() in existing:
            continue
        assert os.path.isfile(lan_abs) and os.path.isfile(pi_abs), 'Missing solution file for %s' % stem
        with contextlib.redirect_stdout(io.StringIO()):
            ok_a, pay_a, err_a = epi.call('ws.sol.archive', {
                'context': context,
                'entry': entry,
                'kbFolder': '..\\..\\KRS\\' + kb_dir,
                'kbOffset': kb_offset,
                'name': stem,
                'lan': lan_abs,
                'pi': pi_abs,
            }, verbose=False)
        assert ok_a, 'ws.sol.archive %s -> %s failed: %s (%s)' % (stem, kb_dir, err_a, pay_a)
        existing.add(stem.lower())
        archived_new += 1
        print('[ARCHIVE] %-36s -> %s' % (stem, kb_dir))
    return archived_new


def apply_live():
    import epi
    import epi_lib

    # 1. 确保内核 KRS_Base 中的 6 个范畴元词表对象已创建
    ensure_kernel_meta_objects()

    # 2. 更新 SandboxDebug_KRS 以登记 p08:c:sim-category (CategoryDebugSim)
    subprocess.check_call([sys.executable, '-X', 'utf8', os.path.join(HERE, 'sandbox_debug_kb_gen.py'), '--write'])
    p08_row = epi_lib.find_entry('沙盒调试知识库')
    assert p08_row, 'SandboxDebug_KRS not mounted'
    adopt_and_merge_kb('SandboxDebug_KRS', p08_row['id'], p08_row['context'])
    p08_sids = epi_lib.list_objects(p08_row['context'], by_sid=True)
    p08_sim_si = p08_sids.get('p08:c:sim-category', 0)

    # 3. 查询上游独占锚点 SI（Service_KRS / Assist_KRS / Workshop_KRS）
    with contextlib.redirect_stdout(io.StringIO()):
        _, all_rows, _ = epi.call('kbase.list', {}, verbose=False)
    si_owners = collections.defaultdict(list)
    objs_by_entry = {}
    ctx_by_entry = {}
    for r in (all_rows or []):
        if not isinstance(r, dict) or not r.get('context'):
            continue
        ent, ctx = int(r['id']), int(r['context'])
        ctx_by_entry[ent] = ctx
        with contextlib.redirect_stdout(io.StringIO()):
            _, ob, _ = epi.call('kbase.objects', {'context': ctx}, verbose=False)
        ob = [x for x in (ob or []) if isinstance(x, dict) and x.get('si')]
        objs_by_entry[ent] = ob
        for x in ob:
            si_owners[int(x['si'])].append((ctx, x.get('size') or 0))

    def pick_unique_anchor(ent):
        ctx = ctx_by_entry.get(ent, 0)
        for ob in reversed(objs_by_entry.get(ent, [])):
            si = int(ob['si'])
            if (ob.get('size') or 0) <= 0:
                continue
            cand = si_owners.get(si) or []
            withc = [c for c, sz in cand if sz > 0]
            eff = list(set(withc if withc else [c for c, _ in cand]))
            if len(eff) == 1 and eff[0] == ctx:
                return si
        return 0

    anchor_sis = {
        'Service_KRS': pick_unique_anchor(SERVICE_ENTRY),
        'Assist_KRS': pick_unique_anchor(ASSIST_ENTRY),
        'Workshop_KRS': pick_unique_anchor(WORKSHOP_ENTRY),
    }
    print('[ANCHORS]', anchor_sis)

    # 4. 构建并挂载 CategoryService_KRS（0x560000）
    spec_dir = os.path.join(HERE, '_debug_kb_specs')
    os.makedirs(spec_dir, exist_ok=True)
    cat_spec = build_category_service_spec(anchor_sis)
    cat_spec_path = os.path.join(spec_dir, CAT_DIR + '.spec.json')
    write_no_bom(cat_spec_path, json.dumps(cat_spec, ensure_ascii=False, indent=1) + '\n')

    cat_disk_dir = os.path.join(KRS_DIR, CAT_DIR)
    if epi_lib.find_entry(CAT_NAME) is None and os.path.isdir(cat_disk_dir) and not os.path.isfile(os.path.join(cat_disk_dir, 'merged.txt')):
        if not os.listdir(cat_disk_dir):
            os.rmdir(cat_disk_dir)
    epi_lib.run(cat_spec_path)
    cat_row = epi_lib.find_entry(CAT_NAME)
    assert cat_row, 'CategoryService_KRS missing after epi_lib.run'
    with contextlib.redirect_stdout(io.StringIO()):
        ok_dep, _, err_dep = epi.call('assist.kb.depend', {
            'entry': cat_row['id'],
            'depends': cat_spec['lib']['depends'],
        }, verbose=False)
    assert ok_dep, 'assist.kb.depend CategoryService_KRS failed: %s' % err_dep

    formal_pairs = [
        (st, os.path.abspath(os.path.join(SOL_DIR, st + '.lan')),
         os.path.abspath(os.path.join(SOL_DIR, st + '.pi')))
        for st in CAT_FORMAL_SOLUTIONS
    ]
    force_arch = '--rearchive' in sys.argv
    archive_solutions_into_kb(CAT_DIR, CAT_OFFSET, cat_row['id'], cat_row['context'], formal_pairs, force=force_arch)
    adopt_and_merge_kb(CAT_DIR, cat_row['id'], cat_row['context'])
    cat_sids = epi_lib.list_objects(cat_row['context'], by_sid=True)
    cat_anchor_si = cat_sids.get('cat:c:prim-category-probe') or max(cat_sids.values())

    # 5. 构建并挂载 CategoryService_Debug_KRS（0x700000）
    dbg_stems = generate_debug_solutions()
    dbg_spec = build_category_debug_spec(cat_row['id'], cat_anchor_si, p08_sim_si, dbg_stems)
    dbg_spec_path = os.path.join(spec_dir, CAT_DBG_DIR + '.spec.json')
    write_no_bom(dbg_spec_path, json.dumps(dbg_spec, ensure_ascii=False, indent=1) + '\n')

    dbg_disk_dir = os.path.join(KRS_DIR, CAT_DBG_DIR)
    stage_sol_dir = os.path.join(spec_dir, '_sol_stage_' + CAT_DBG_DIR)
    if os.path.isdir(stage_sol_dir):
        shutil.rmtree(stage_sol_dir)
    need_restore_sol = False
    if epi_lib.find_entry(CAT_DBG_NAME) is None and os.path.isdir(dbg_disk_dir) and not os.path.isfile(os.path.join(dbg_disk_dir, 'merged.txt')):
        src_sol = os.path.join(dbg_disk_dir, 'solutions')
        if os.path.isdir(src_sol):
            shutil.move(src_sol, stage_sol_dir)
            need_restore_sol = True
        if not os.listdir(dbg_disk_dir):
            os.rmdir(dbg_disk_dir)
    try:
        epi_lib.run(dbg_spec_path)
    finally:
        if need_restore_sol and os.path.isdir(stage_sol_dir):
            os.makedirs(dbg_disk_dir, exist_ok=True)
            dst_sol = os.path.join(dbg_disk_dir, 'solutions')
            if os.path.isdir(dst_sol):
                shutil.rmtree(dst_sol)
            shutil.move(stage_sol_dir, dst_sol)

    dbg_row = epi_lib.find_entry(CAT_DBG_NAME)
    assert dbg_row, 'CategoryService_Debug_KRS missing after epi_lib.run'
    with contextlib.redirect_stdout(io.StringIO()):
        ok_d2, _, err_d2 = epi.call('assist.kb.depend', {
            'entry': dbg_row['id'],
            'depends': dbg_spec['lib']['depends'],
        }, verbose=False)
    assert ok_d2, 'assist.kb.depend CategoryService_Debug_KRS failed: %s' % err_d2

    dbg_sol_dir = os.path.join(dbg_disk_dir, 'solutions')
    dbg_pairs = [
        (st, os.path.abspath(os.path.join(dbg_sol_dir, st + '.lan')),
         os.path.abspath(os.path.join(dbg_sol_dir, st + '.pi')))
        for st in dbg_stems
    ]
    archive_solutions_into_kb(CAT_DBG_DIR, CAT_DBG_OFFSET, dbg_row['id'], dbg_row['context'], dbg_pairs)
    adopt_and_merge_kb(CAT_DBG_DIR, dbg_row['id'], dbg_row['context'])

    # 6. 更新 dbg_cases.all.json 与三库手册
    update_dbg_cases_json()
    for dname in ('SandboxDebug_KRS', CAT_DIR, CAT_DBG_DIR):
        subprocess.check_call([sys.executable, '-X', 'utf8', os.path.join(HERE, 'krs_manual_gen.py'), '--lib', dname])
    print('[DONE] CategoryService_KRS (entry=%d, ctx=%d) & CategoryService_Debug_KRS (entry=%d, ctx=%d) built and merged!'
          % (cat_row['id'], cat_row['context'], dbg_row['id'], dbg_row['context']))


if __name__ == '__main__':
    if '--apply' in sys.argv:
        apply_live()
    else:
        stems = generate_debug_solutions()
        update_dbg_cases_json()
        print('[OFFLINE] Generated %d debug replacement solutions + updated dbg_cases.all.json' % len(stems))
