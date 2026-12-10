# -*- coding: utf-8 -*-
"""16 个专属领域调试知识库（<Domain>_Debug_KRS）与子图替换检验案例生成器。

架构约定（用户确认口径）：
  1. 每个功能型知识库家族派生专属 `<Domain>_Debug_KRS`（0x600000..0x6F0000，64KB 对齐无重叠），
     同时依赖被测本体知识库 `<Domain>_KRS` 与 `SandboxDebug_KRS`（66206，沙盒调试知识库）。
  2. 每个 `<Domain>_Debug_KRS` 提供：
     - 领域确定性模拟原语对象（绑定 C++ `<Domain>DebugSim` 映射）；
     - 可执行的子任务及子图替换解决方案（`KRS/<Domain>_Debug_KRS/solutions/*_DbgReplace.{lan,pi}`），
       其前置图（图 1）与父方案后置图中的 `Untractable`/`Pending` 启发性子任务严格同构，
       后置图（图 2）调用 `<Domain>DebugSim` 生成类型对齐输出并记录 `simTrace`；
     - 父子任务拆分检验案例对象与 `tools/dbg_cases.all.json` 全量无头检验集。
  3. 交由 `SandboxDebug_KRS`（`sandbox.dbg.case`）通过原生 `SolutionReplace` 子图替换完成模拟与断言。

用法：
  python -X utf8 tools/domain_debug_kbs_gen.py --generate   # 离线生成全部 solutions/*.{lan,pi} 与 tools/dbg_cases.all.json
  python -X utf8 tools/domain_debug_kbs_gen.py --apply      # 在线归档 25 个未登记正式方案 + 建 16 个调试库 + 归档 + 依赖审计 + merge + 手册
"""
import glob
import io
import json
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

KRS_DIR = os.path.join(ROOT, 'KRS')
SOL_DIR = os.path.join(KRS_DIR, 'Data', 'KRS_Solution')
CASES_OUT = os.path.join(HERE, 'dbg_cases.all.json')
WEB_CASES_OUT = os.path.join(ROOT, '前端网页', 'app', 'server', 'data', 'dbg_cases.all.json')

Q_OF_TYPE, Q_STABLE_ID, Q_DISPLAY_ZH, Q_DOC = 786462, 786463, 786464, 786466
SANDBOX_DEBUG_ENTRY = 66206

STATES = {'Tractable', 'Pending', 'Untractable', 'TraUntractable', 'Wait'}

# ── 需补齐权威 0x27 档案归属的正式方案 -> 权威归属库目录名 ──
FORMAL_UNOWNED_TARGET = {
    'casefixturecase': 'CaseFixture_KRS',
    'casefixtureexpect': 'CaseFixture_KRS',
    'casefixtureinit': 'CaseFixture_KRS',
    'casefixturepick': 'CaseFixture_KRS',
    'cleanupapost': 'Bootstrap_KRS',
    'contextmaintainbootstrap': 'Context_KRS',
    'contextmaintainensure': 'Context_KRS',
    'contextmaintainget': 'Context_KRS',
    'contextmaintainlogout': 'Context_KRS',
    'contextmaintainput': 'Context_KRS',
    'contextmaintainselftest': 'Context_KRS',
    'contextmaintainselftestsource': 'Context_KRS',
    'imguiappdashboard': 'ImGuiCore_KRS',
    'imguiappdashboardsource': 'ImGuiCore_KRS',
    'imguidemotrio': 'ImGuiCore_KRS',
    'imguishellframe': 'ImGuiCore_KRS',
    'imguistageframe': 'ImGuiCore_KRS',
    'imguistageinit': 'ImGuiCore_KRS',
    'imguistageteardown': 'ImGuiCore_KRS',
    'kbopcasefetch': 'Assist_KRS',
    'kbopfetchslot': 'Assist_KRS',
    'kbopfielda': 'Assist_KRS',
    'kbopformmin': 'Assist_KRS',
    'mathcase_chainaddmul': 'Math_KRS',
    'mathcase_paralleldivmod': 'Math_KRS',
    'mathcase_servicecalc': 'Math_KRS',
    'mathcase_uintadd': 'Math_KRS',
    'paradigmcaseannounce': 'Paradigm_SyllogismCase_KRS',
    'paradigmcaseflow': 'Paradigm_SyllogismCase_KRS',
    'paradigmcaserun': 'Paradigm_SyllogismCase_KRS',
    'paradigmcaseverdict': 'Paradigm_SyllogismCase_KRS',
    'paradigmstageform': 'Paradigm_SyllogismCase_KRS',
    'subagentbootstrap': 'SubAgent_KRS',
    'subagentcollectresult': 'SubAgent_KRS',
    'subagentdispatchtask': 'SubAgent_KRS',
    'subagentenroll': 'SubAgent_KRS',
    'subagentfetch': 'SubAgent_KRS',
    'subagentkick': 'SubAgent_KRS',
    'subagentlifecycle': 'SubAgent_KRS',
    'subagentlifecyclesource': 'SubAgent_KRS',
    'subagentmailbox': 'SubAgent_KRS',
    'subagentprobe': 'SubAgent_KRS',
    'subagentretire': 'SubAgent_KRS',
}

# ── 16 个专属调试知识库定义 ──
DEBUG_LIBS = [
    {
        'dir': 'Calc_Debug_KRS',
        'name': '计算调试知识库',
        'pfx': 'dbg_calc',
        'offset': 0x600000,
        'sim_map': 'CalcDebugSim',
        'p08_sim_id': 'p08:c:sim-calc',
        'target_dirs': ['Calc_KRS', 'Calc_Service_KRS'],
        'replacements': [
            ('CalcResultForm', 'CalcResultForm'),
            ('CalcResultError', 'CalcResultError'),
            ('CalcIntInit', 'CalcIntInit'),
            ('CalcIntInitB', 'CalcIntInitB'),
            ('CalcCompute', 'CalcCompute'),
            ('RealCalc', 'RealCalcToIntAdd'),
            ('CalcIntAdd', 'CalcIntAdd'),
            ('CalcIntSub', 'CalcIntSub'),
            ('CalcIntMul', 'CalcIntMul'),
            ('CalcIntDiv', 'CalcIntDiv'),
            ('CalcIntMod', 'CalcIntMod'),
        ],
    },
    {
        'dir': 'Math_Debug_KRS',
        'name': '数学调试知识库',
        'pfx': 'dbg_math',
        'offset': 0x610000,
        'sim_map': 'MathDebugSim',
        'p08_sim_id': 'p08:c:sim-math',
        'target_dirs': ['Math_KRS', 'MathInit_KRS'],
        'replacements': [
            ('MathUIntAdd', 'MathUIntAdd'),
        ],
    },
    {
        'dir': 'LogicSyllogism_Debug_KRS',
        'name': '三段论逻辑调试知识库',
        'pfx': 'dbg_logic',
        'offset': 0x620000,
        'sim_map': 'LogicDebugSim',
        'p08_sim_id': 'p08:c:sim-logic',
        'target_dirs': ['Logic_Syllogism_KRS', 'Logic_Term_KRS', 'Logic_Categorical_KRS', 'Logic_Deduction_KRS'],
        'replacements': [
            ('SyllogismDecode', 'SyllogismDecode'),
            ('SyllogismStage1', 'SyllogismStage1'),
            ('SyllogismStage2', 'SyllogismStage2'),
        ],
    },
    {
        'dir': 'Paradigm_Debug_KRS',
        'name': '管理范式调试知识库',
        'pfx': 'dbg_paradigm',
        'offset': 0x630000,
        'sim_map': 'ParadigmDebugSim',
        'p08_sim_id': 'p08:c:sim-paradigm',
        'target_dirs': [
            'Paradigm_Core_KRS', 'Paradigm_Registry_KRS', 'Paradigm_Dispatch_KRS',
            'Paradigm_Syllogism_KRS', 'Paradigm_Conclusion_KRS',
            'Paradigm_SyllogismCase_KRS', 'Paradigm_SyllogismView_KRS', 'CaseFixture_KRS',
        ],
        'replacements': [
            ('ParadigmEmptyTask', 'ParadigmEmptyClose'),
            ('ParadigmConclusionDerive', 'ParadigmConclusionDerive'),
            ('ParadigmConclusionTrace', 'ParadigmConclusionTrace'),
            ('ParadigmStep', 'ParadigmStep'),
            ('ParadigmTrace', 'ParadigmTrace'),
            ('ParadigmSyllogismRun', 'ParadigmSyllogismRun'),
            ('ParadigmSyllogismCaseGenerate', 'ParadigmSyllogismCaseGenerate'),
            ('ParadigmSyllogismCaseCheck', 'ParadigmSyllogismCaseCheck'),
            ('ParadigmSyllogismCaseQuery', 'ParadigmSyllogismCaseQuery'),
            ('ParadigmSyllogismCaseRun', 'ParadigmSyllogismCaseRun'),
            ('ParadigmSyllogismCaseResultForm', 'ParadigmSyllogismCaseResultForm'),
            ('ParadigmSyllogismCaseReport', 'ParadigmSyllogismCaseReport'),
            ('ParadigmCaseField', 'ParadigmCaseField'),
            ('ParadigmCaseAnnounce', 'ParadigmCaseAnnounce'),
            ('ParadigmCaseVerdict', 'ParadigmCaseVerdict'),
            ('CaseFixtureCase', 'CaseFixtureCase'),
        ],
    },
    {
        'dir': 'SubAgent_Debug_KRS',
        'name': '子智能体调试知识库',
        'pfx': 'dbg_subagent',
        'offset': 0x640000,
        'sim_map': 'SubAgentDebugSim',
        'p08_sim_id': 'p08:c:sim-subagent',
        'target_dirs': ['SubAgent_KRS', 'ZeroPollingRun_KRS'],
        'replacements': [
            ('SubAgentEnroll', 'SubAgentEnroll'),
            ('SubAgentKick', 'SubAgentKick'),
            ('SubAgentProbe', 'SubAgentProbe'),
            ('SubAgentFetch', 'SubAgentFetch'),
            ('SubAgentMailbox', 'SubAgentMailbox'),
            ('SubAgentBootstrap', 'SubAgentBootstrap'),
            ('SubAgentDispatchTask', 'SubAgentDispatchTask'),
            ('SubAgentCollectResult', 'SubAgentCollectResult'),
            ('SubAgentRetire', 'SubAgentRetire'),
        ],
    },
    {
        'dir': 'ImGui_Debug_KRS',
        'name': 'ImGui调试知识库',
        'pfx': 'dbg_imgui',
        'offset': 0x650000,
        'sim_map': 'ImGuiDebugSim',
        'p08_sim_id': 'p08:c:sim-imgui',
        'target_dirs': ['ImGuiCore_KRS', 'ImGuiWidget_KRS', 'ImGuiTheme_KRS'],
        'replacements': [
            ('ImGuiStageInit', 'ImGuiStageInit'),
            ('ImGuiStageFrame', 'ImGuiStageFrame'),
            ('ImGuiStageTeardown', 'ImGuiStageTeardown'),
            ('ImGuiShellFrame', 'ImGuiShellFrame'),
            ('ImGuiDemoTrio', 'ImGuiDemoTrio'),
            ('CounterWindow', 'CounterWindow'),
            ('FormInput', 'FormInput'),
            ('ListPanel', 'ListPanel'),
        ],
    },
    {
        'dir': 'UiFrame_Debug_KRS',
        'name': '界面框架调试知识库',
        'pfx': 'dbg_uiframe',
        'offset': 0x660000,
        'sim_map': 'UiFrameDebugSim',
        'p08_sim_id': 'p08:c:sim-uiframe',
        'target_dirs': ['UiFrame_KRS', 'UiRender_KRS', 'ImGuiCore_KRS'],
        'replacements': [
            ('UiPageDash', 'UiPageDash'),
            ('UiPageKbase', 'UiPageKbase'),
            ('UiPageSols', 'UiPageSols'),
            ('UiPageDashOne', 'UiPageDashOne'),
            ('UiPageWork', 'UiPageWork'),
            ('UiFrameA', 'UiFrameA'),
            ('UiFrameB', 'UiFrameB'),
            ('UiFrameLoopA', 'UiFrameLoopA'),
            ('UiFrameLoopB', 'UiFrameLoopB'),
            ('UiFrameSelf', 'UiFrameSelf'),
            ('UiFrameSelf2', 'UiFrameSelf2'),
            ('UiLoopGate', 'UiLoopGate'),
            ('UiLoopGate2', 'UiLoopGate2'),
            ('UiLoopQ', 'UiLoopQ'),
            ('UiLoopQ2', 'UiLoopQ2'),
            ('UiLoopSelf', 'UiLoopSelf'),
            ('UiLoopSelf2', 'UiLoopSelf2'),
            ('UiFramePage', 'UiFramePage'),
            ('UiGateTick', 'UiGateTick'),
            ('UiGateTick2', 'UiGateTick2'),
            ('UiLoopOnce', 'UiLoopOnce'),
            ('UiLoopTest', 'UiLoopTest'),
        ],
    },
    {
        'dir': 'Monitor_Debug_KRS',
        'name': '监控调试知识库',
        'pfx': 'dbg_monitor',
        'offset': 0x670000,
        'sim_map': 'MonitorDebugSim',
        'p08_sim_id': 'p08:c:sim-monitor',
        'target_dirs': ['Monitor_KRS'],
        'replacements': [],
        'harness': 'monitor',
    },
    {
        'dir': 'Context_Debug_KRS',
        'name': '语境调试知识库',
        'pfx': 'dbg_context',
        'offset': 0x680000,
        'sim_map': 'ContextDebugSim',
        'p08_sim_id': 'p08:c:sim-context',
        'target_dirs': ['Context_KRS'],
        'replacements': [
            ('ContextMaintainEnsure', 'ContextMaintainEnsure'),
            ('ContextMaintainPut', 'ContextMaintainPut'),
            ('ContextMaintainGet', 'ContextMaintainGet'),
        ],
    },
    {
        'dir': 'Filter_Debug_KRS',
        'name': '筛选调试知识库',
        'pfx': 'dbg_filter',
        'offset': 0x690000,
        'sim_map': 'FilterDebugSim',
        'p08_sim_id': 'p08:c:sim-filter',
        'target_dirs': ['Filter_KRS'],
        'replacements': [],
        'harness': 'filter',
    },
    {
        'dir': 'Assist_Debug_KRS',
        'name': '辅助调试知识库',
        'pfx': 'dbg_assist',
        'offset': 0x6A0000,
        'sim_map': 'AssistDebugSim',
        'p08_sim_id': 'p08:c:sim-assist',
        'target_dirs': ['Assist_KRS'],
        'replacements': [],
        'harness': 'assist',
    },
    {
        'dir': 'Workshop_Debug_KRS',
        'name': '工作坊调试知识库',
        'pfx': 'dbg_workshop',
        'offset': 0x6B0000,
        'sim_map': 'WorkshopDebugSim',
        'p08_sim_id': 'p08:c:sim-workshop',
        'target_dirs': ['Workshop_KRS'],
        'replacements': [],
        'harness': 'workshop',
    },
    {
        'dir': 'Service_Debug_KRS',
        'name': '服务调试知识库',
        'pfx': 'dbg_service',
        'offset': 0x6C0000,
        'sim_map': 'ServiceDebugSim',
        'p08_sim_id': 'p08:c:sim-service',
        'target_dirs': ['Service_KRS'],
        'replacements': [],
        'harness': 'service',
    },
    {
        'dir': 'ZeroPolling_Debug_KRS',
        'name': '零轮询调试知识库',
        'pfx': 'dbg_zpd',
        'offset': 0x6D0000,
        'sim_map': 'ZeroPollingDebugSim',
        'p08_sim_id': 'p08:c:sim-zeropolling',
        'target_dirs': ['ZeroPollingRun_KRS', 'ZeroPolling_KRS'],
        'replacements': [],
        'harness': 'zeropolling',
    },
    {
        'dir': 'QuestionFlowMaintain_Debug_KRS',
        'name': '流图维护调试知识库',
        'pfx': 'dbg_qfm',
        'offset': 0x6E0000,
        'sim_map': 'QfmDebugSim',
        'p08_sim_id': 'p08:c:sim-qfm',
        'target_dirs': ['QuestionFlowMaintain_KRS'],
        'replacements': [],
        'harness': 'qfm',
    },
    {
        'dir': 'Constant_Debug_KRS',
        'name': '常量调试知识库',
        'pfx': 'dbg_const',
        'offset': 0x6F0000,
        'sim_map': 'ConstantDebugSim',
        'p08_sim_id': 'p08:c:sim-constant',
        'target_dirs': ['Constant_KRS'],
        'replacements': [],
        'harness': 'constant',
    },
]


def parse_lan_tokens(path):
    txt = open(path, encoding='utf-8-sig', errors='replace').read()
    tokens = []
    i, n = 0, len(txt)
    while i < n:
        if txt[i].isspace():
            i += 1
            continue
        if txt[i:i + 2] == '][':
            tokens.append('][')
            i += 2
            continue
        if txt[i] in '{}[]':
            tokens.append(txt[i])
            i += 1
            continue
        if txt[i] == '(':
            d, j = 0, i
            while j < n:
                if txt[j] == '(':
                    d += 1
                elif txt[j] == ')':
                    d -= 1
                    if d == 0:
                        j += 1
                        break
                j += 1
            tokens.append(' '.join(txt[i:j].split()))
            i = j
            continue
        j = i
        while j < n and not txt[j].isspace() and txt[j] not in '{}[]()':
            j += 1
        w = txt[i:j]
        if w == 'SuperIndex':
            while j < n and txt[j].isspace():
                j += 1
            k = j
            while k < n and not txt[k].isspace() and txt[k] not in '{}[]()':
                k += 1
            tokens.append('SuperIndex ' + txt[j:k])
            i = k
        else:
            tokens.append(w)
            i = j
    graphs, cur, depth = [], [], 0
    for t in tokens:
        if t == '{':
            depth += 1
            if depth == 1:
                cur = []
        elif t == '}':
            depth -= 1
            if depth == 0:
                graphs.append(cur)
        elif depth >= 1 and t not in ('[', ']', ']['):
            cur.append(t)
    parsed = []
    for g in graphs:
        nodes, k = [], 0
        while k + 3 < len(g):
            if g[k + 3] in STATES:
                nodes.append({'label': g[k], 'domain': g[k + 1], 'range': g[k + 2], 'state': g[k + 3]})
                k += 4
            else:
                k += 1
        parsed.append(nodes)
    return parsed


def parse_pi_map(path):
    rows = {}
    for ln in open(path, encoding='utf-8-sig', errors='replace').read().splitlines():
        s = ln.strip()
        if not s:
            continue
        parts = s.split()
        if len(parts) >= 5:
            rows[parts[0]] = parts[:5]
    return rows


def extract_domain_vars(dom_str):
    t = dom_str.strip()
    if t == 'EmptyElement' or t.startswith('SuperIndex '):
        return []
    if t.startswith('(') and t.endswith(')'):
        inner = t[1:-1].strip()
        if not inner:
            return []
        return [w for w in re.findall(r'[A-Za-z_][A-Za-z0-9_]*', inner) if w not in ('EmptyElement', 'SuperIndex')]
    return [t] if re.match(r'^[A-Za-z_][A-Za-z0-9_]*$', t) else []


def write_no_bom(path, content):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(content.encode('utf-8'))


def assert_pi_no_collision(pi_path, rows):
    """SLPD_BaseInformation（0xFF00 EES 键）无碰撞强校验。"""
    seen = {}
    for r in rows:
        nm, tp, val, ctx, mode = r
        if tp in ('EmptyElement', 'SuperIndex'):
            continue
        key = (tp, val)
        if key in seen and seen[key] != nm:
            raise AssertionError('PI key collision in %s: %s and %s share %s' % (pi_path, seen[key], nm, key))
        seen[key] = nm


def generate_replacement_pair(sol_out_dir, child_label, src_stem, sim_map):
    src_lan = os.path.join(SOL_DIR, src_stem + '.lan')
    src_pi = os.path.join(SOL_DIR, src_stem + '.pi')
    assert os.path.isfile(src_lan) and os.path.isfile(src_pi), 'Missing source %s' % src_stem
    graphs = parse_lan_tokens(src_lan)
    assert graphs and graphs[0], 'Empty Graph 0 in %s' % src_lan
    g0 = graphs[0][0]
    assert g0['label'] == child_label, 'Label mismatch: expected %s got %s' % (child_label, g0['label'])
    pi_map = parse_pi_map(src_pi)

    dom_vars = extract_domain_vars(g0['domain'])
    rng_var = g0['range']
    assert rng_var in pi_map, 'Range var %s missing in %s' % (rng_var, src_pi)

    rows = [
        ['EmptyElement', 'EmptyElement', 'Null', 'Unlimited', 'Common'],
        ['Engine', 'SuperIndex', '2', 'Unlimited', 'Common'],
    ]
    used_names = {'EmptyElement', 'Engine'}
    used_keys = set()

    def add_row(r):
        nm, tp, val, ctx, mode = r
        if nm in used_names:
            return
        if tp not in ('EmptyElement', 'SuperIndex'):
            if (tp, val) in used_keys:
                # 若源 .pi 输入参数撞了同一默认键，给 Common 输入分配独立高位键，避免别名覆盖
                if tp == 'UInt':
                    cand = 8100 + len(rows)
                    while ('UInt', str(cand)) in used_keys:
                        cand += 1
                    val = str(cand)
                elif tp == 'String':
                    val = '%s_%s_Slot' % (child_label, nm)
            used_keys.add((tp, val))
        used_names.add(nm)
        rows.append([nm, tp, val, ctx, mode])

    # 先放输出槽（严格保留原输出槽的 EES 键，保证跨方案共享槽时完全兼容）
    rng_row = list(pi_map[rng_var])
    add_row(rng_row)
    for v in dom_vars:
        if v in pi_map:
            vr = list(pi_map[v])
            # Bool 只有 0/1 两个 EES 键：若输出槽也是 Bool，把输入形参占位改成独立 UInt 键，
            # 留出 Bool 另一键给 SimDefaultOut（SolutionReplace 构建期会把输入形参重绑到父槽）。
            if rng_row[1] == 'Bool' and vr[1] == 'Bool':
                vr[1] = 'UInt'
                vr[2] = str(8300 + len(rows))
            add_row(vr)
        else:
            add_row([v, 'UInt', str(8200 + len(rows)), 'Unlimited', 'Common'])

    # SimKeyS（必须等于 child_label，供 SvcDebugSimExecute 匹配 stubs[child_label]）
    sim_key_val = child_label
    if ('String', sim_key_val) in used_keys:
        # 极少数输出槽本身用了 child_label 作字符串键时，把输出槽改到独立槽名（替换方案走输出绑定树而非按名共享）
        for r in rows:
            if r[0] == rng_var and r[1] == 'String' and r[2] == sim_key_val:
                used_keys.discard(('String', sim_key_val))
                r[2] = sim_key_val + '_OutSlot'
                used_keys.add(('String', r[2]))
    add_row(['SimKeyS', 'String', sim_key_val, 'Unlimited', 'Common'])

    rng_tp = pi_map[rng_var][1]
    if rng_tp == 'String':
        add_row(['SimDefaultOut', 'String', 'SimOut_' + child_label, 'Unlimited', 'Common'])
    else:
        def_val = '9101' if ('UInt', '9101') not in used_keys else '9102'
        add_row(['SimDefaultOut', 'UInt', def_val, 'Unlimited', 'Common'])

    # 后置图模拟原语只绑定常量 SimKeyS 与 SimDefaultOut，避免上游兄弟子任务被桩替换后未写中间槽导致 PDExecProbe 空叶拒派
    sim_dom = '( SimKeyS SimDefaultOut )'

    extra_nodes = []
    out_target = rng_var

    # 特殊跨兄弟共享槽 / TLV 包装适配
    if child_label == 'ParadigmCaseField':
        add_row(['TagStrC', 'SuperIndex', '164180', 'Unlimited', 'Common'])
        add_row(['RawSimOut', 'String', 'RawSimOut_' + child_label, 'Unlimited', 'Login'])
        out_target = 'RawSimOut'
        extra_nodes.append(('ServicePack', '( TagStrC RawSimOut )', rng_var, 'TraUntractable'))
    elif child_label == 'ParadigmSyllogismCaseGenerate':
        add_row(['MoodCode', 'UInt', '1', 'Unlimited', 'Login'])
        add_row(['SimMoodVal', 'UInt', '17', 'Unlimited', 'Common'])
        extra_nodes.append(('CopyElement', 'SimMoodVal', 'MoodCode', 'TraUntractable'))
    elif child_label == 'ParadigmSyllogismCaseQuery':
        add_row(['MoodCodeOut', 'UInt', '7', 'Unlimited', 'Login'])
        add_row(['SimMoodVal', 'UInt', '17', 'Unlimited', 'Common'])
        extra_nodes.append(('CopyElement', 'SimMoodVal', 'MoodCodeOut', 'TraUntractable'))
    elif child_label == 'ParadigmSyllogismCaseRun':
        # ParadigmSyllogismCaseView 在其后读取 MoodCode (UInt 1) 与 Verdict (UInt 3)
        add_row(['Verdict', 'UInt', '3', 'Unlimited', 'Login'])
        if 'ExpectedValid' in used_names:
            extra_nodes.append(('CopyElement', 'ExpectedValid', 'Verdict', 'TraUntractable'))
        else:
            add_row(['SimVerdictVal', 'UInt', '19', 'Unlimited', 'Common'])
            extra_nodes.append(('CopyElement', 'SimVerdictVal', 'Verdict', 'TraUntractable'))

    rep_stem = child_label + '_DbgReplace'
    lan_lines = [
        '{',
        '\t' + child_label,
        '\t' + g0['domain'],
        '\t' + rng_var,
        '\tPending',
        '}',
        '{',
        '\t' + sim_map,
        '\t' + sim_dom,
        '\t' + out_target,
        '\tTractable',
    ]
    for nl, nd, nr, ns in extra_nodes:
        lan_lines += ['', '\t' + nl, '\t' + nd, '\t' + nr, '\t' + ns]
    lan_lines.append('}')

    lan_path = os.path.join(sol_out_dir, rep_stem + '.lan')
    pi_path = os.path.join(sol_out_dir, rep_stem + '.pi')
    assert_pi_no_collision(pi_path, rows)
    write_no_bom(lan_path, '\n'.join(lan_lines) + '\n')
    write_no_bom(pi_path, '\n'.join(' '.join(r) for r in rows) + '\n')
    return rep_stem


def generate_harness_trio(sol_out_dir, kind, sim_map):
    """为 8 个基础设施调试库生成：父分解检验方案 + 可执行子方案 + 替换方案三件套。"""
    stems = []

    def emit(stem, lan_txt, pi_rows):
        lan_p = os.path.join(sol_out_dir, stem + '.lan')
        pi_p = os.path.join(sol_out_dir, stem + '.pi')
        assert_pi_no_collision(pi_p, pi_rows)
        write_no_bom(lan_p, lan_txt.strip() + '\n')
        write_no_bom(pi_p, '\n'.join(' '.join(r) for r in pi_rows) + '\n')
        stems.append(stem)

    std_head = [
        ['EmptyElement', 'EmptyElement', 'Null', 'Unlimited', 'Common'],
        ['Engine', 'SuperIndex', '2', 'Unlimited', 'Common'],
    ]

    if kind == 'monitor':
        p_stem, c_stem, r_stem = 'MonitorVerifyParent', 'MonitorVerifyChild', 'MonitorVerifyChild_DbgReplace'
        emit(p_stem, """
{
\tMonitorVerifyParent
\t( ProbeSeed )
\tVerifyDone
\tPending
}
{
\tMonitorReset
\tEmptyElement
\tResetOk
\tTractable

\tMonitorEvaluate
\tEmptyElement
\tEvalCount
\tTraUntractable

\tMonitorVerifyChild
\t( EvalCount )
\tChildOut
\tUntractable

\tCopyElement
\tChildOut
\tVerifyDone
\tTraUntractable
}
""", std_head + [
            ['ProbeSeed', 'UInt', '101', 'Unlimited', 'Common'],
            ['ResetOk', 'Bool', '0', 'Unlimited', 'Login'],
            ['EvalCount', 'UInt', '11', 'Unlimited', 'Login'],
            ['ChildOut', 'UInt', '12', 'Unlimited', 'Login'],
            ['VerifyDone', 'UInt', '13', 'Unlimited', 'Login'],
        ])
    elif kind == 'filter':
        p_stem, c_stem, r_stem = 'FilterVerifyParent', 'FilterVerifyChild', 'FilterVerifyChild_DbgReplace'
        emit(p_stem, """
{
\tFilterVerifyParent
\t( SeedA SeedB )
\tVerifyDone
\tPending
}
{
\tUIntAdd
\t( SeedA SeedB )
\tFilteredSeed
\tTractable

\tFilterVerifyChild
\t( FilteredSeed )
\tChildOut
\tUntractable

\tCopyElement
\tChildOut
\tVerifyDone
\tTraUntractable
}
""", std_head + [
            ['SeedA', 'UInt', '10', 'Unlimited', 'Common'],
            ['SeedB', 'UInt', '20', 'Unlimited', 'Common'],
            ['FilteredSeed', 'UInt', '11', 'Unlimited', 'Login'],
            ['ChildOut', 'UInt', '12', 'Unlimited', 'Login'],
            ['VerifyDone', 'UInt', '13', 'Unlimited', 'Login'],
        ])
    elif kind == 'assist':
        p_stem, c_stem, r_stem = 'AssistVerifyParent', 'AssistVerifyChild', 'AssistVerifyChild_DbgReplace'
        emit(p_stem, """
{
\tAssistVerifyParent
\t( ProbeSeed )
\tVerifyDone
\tPending
}
{
\tKBOpFindLibrary
\t( Engine ZeroC )
\tLibCtx
\tTractable

\tAssistVerifyChild
\t( LibCtx )
\tChildOut
\tUntractable

\tCopyElement
\tChildOut
\tVerifyDone
\tTraUntractable
}
""", std_head + [
            ['ProbeSeed', 'UInt', '101', 'Unlimited', 'Common'],
            ['ZeroC', 'UInt', '0', 'Unlimited', 'Common'],
            ['LibCtx', 'UInt', '11', 'Unlimited', 'Login'],
            ['ChildOut', 'UInt', '12', 'Unlimited', 'Login'],
            ['VerifyDone', 'UInt', '13', 'Unlimited', 'Login'],
        ])
    elif kind == 'workshop':
        p_stem, c_stem, r_stem = 'WorkshopVerifyParent', 'WorkshopVerifyChild', 'WorkshopVerifyChild_DbgReplace'
        emit(p_stem, """
{
\tWorkshopVerifyParent
\t( SeedVal )
\tVerifyDone
\tPending
}
{
\tWorkshopDebugOutput
\t( DbgTag )
\tWsOut
\tTractable

\tWorkshopVerifyChild
\t( SeedVal )
\tChildOut
\tUntractable

\tCopyElement
\tChildOut
\tVerifyDone
\tTraUntractable
}
""", std_head + [
            ['SeedVal', 'UInt', '18', 'Unlimited', 'Common'],
            ['DbgTag', 'String', 'WorkshopVerifyProbe', 'Unlimited', 'Common'],
            ['WsOut', 'String', 'WsOutSlot', 'Unlimited', 'Login'],
            ['ChildOut', 'UInt', '12', 'Unlimited', 'Login'],
            ['VerifyDone', 'UInt', '13', 'Unlimited', 'Login'],
        ])
    elif kind == 'service':
        p_stem, c_stem, r_stem = 'ServiceVerifyParent', 'ServiceVerifyChild', 'ServiceVerifyChild_DbgReplace'
        emit(p_stem, """
{
\tServiceVerifyParent
\t( InCode )
\tVerifyDone
\tPending
}
{
\tServiceUIntStr
\t( InCode )
\tCodeStr
\tTractable

\tServicePack
\t( TagStrC CodeStr )
\tPkg
\tTraUntractable

\tServiceEncode
\t( Pkg )
\tWireBytes
\tTraUntractable

\tServiceDecode
\t( WireBytes )
\tDecodedPkg
\tTraUntractable

\tServiceVerifyChild
\t( InCode )
\tChildOut
\tUntractable

\tCopyElement
\tChildOut
\tVerifyDone
\tTraUntractable
}
""", std_head + [
            ['TagStrC', 'SuperIndex', '164180', 'Unlimited', 'Common'],
            ['InCode', 'UInt', '200', 'Unlimited', 'Common'],
            ['CodeStr', 'String', 'CodeStrSlot', 'Unlimited', 'Login'],
            ['Pkg', 'String', 'PkgSlot', 'Unlimited', 'Login'],
            ['WireBytes', 'String', 'WireBytesSlot', 'Unlimited', 'Login'],
            ['DecodedPkg', 'String', 'DecodedPkgSlot', 'Unlimited', 'Login'],
            ['ChildOut', 'UInt', '12', 'Unlimited', 'Login'],
            ['VerifyDone', 'UInt', '13', 'Unlimited', 'Login'],
        ])
    elif kind == 'zeropolling':
        p_stem, c_stem, r_stem = 'ZeroPollingVerifyParent', 'ZeroPollingVerifyChild', 'ZeroPollingVerifyChild_DbgReplace'
        emit(p_stem, """
{
\tZeroPollingVerifyParent
\t( ProbeHandle )
\tVerifyDone
\tPending
}
{
\tZeroPollingVersion
\tEmptyElement
\tVerStr
\tTractable

\tSubZpdIsValid
\t( ProbeHandle )
\tValidFlag
\tTraUntractable

\tZeroPollingVerifyChild
\t( ProbeHandle )
\tChildOut
\tUntractable

\tCopyElement
\tChildOut
\tVerifyDone
\tTraUntractable
}
""", std_head + [
            ['ProbeHandle', 'UInt', '0', 'Unlimited', 'Common'],
            ['VerStr', 'String', 'ZpdVerSlot', 'Unlimited', 'Login'],
            ['ValidFlag', 'Bool', '0', 'Unlimited', 'Login'],
            ['ChildOut', 'UInt', '12', 'Unlimited', 'Login'],
            ['VerifyDone', 'UInt', '13', 'Unlimited', 'Login'],
        ])
    elif kind == 'qfm':
        p_stem, c_stem, r_stem = 'QfmVerifyParent', 'QfmVerifyChild', 'QfmVerifyChild_DbgReplace'
        emit(p_stem, """
{
\tQfmVerifyParent
\t( ProbeStep )
\tVerifyDone
\tPending
}
{
\tServiceQuestionFlowMaintain
\tEmptyElement
\tMaintOut
\tTractable

\tQfmVerifyChild
\t( ProbeStep )
\tChildOut
\tUntractable

\tCopyElement
\tChildOut
\tVerifyDone
\tTraUntractable
}
""", std_head + [
            ['ProbeStep', 'UInt', '1', 'Unlimited', 'Common'],
            ['MaintOut', 'String', 'MaintOutSlot', 'Unlimited', 'Login'],
            ['ChildOut', 'UInt', '12', 'Unlimited', 'Login'],
            ['VerifyDone', 'UInt', '13', 'Unlimited', 'Login'],
        ])
    elif kind == 'constant':
        p_stem, c_stem, r_stem = 'ConstantVerifyParent', 'ConstantVerifyChild', 'ConstantVerifyChild_DbgReplace'
        emit(p_stem, """
{
\tConstantVerifyParent
\t( ProbeSeed )
\tVerifyDone
\tPending
}
{
\tServiceOrderItem
\t( Engine One )
\tEESEle
\tTractable

\tConstantLoginString
\t( DefCtxSI ConstKeyS ConstValS EESEle )
\tRegOk
\tTraUntractable

\tConstantVerifyChild
\t( RegOk )
\tChildOut
\tUntractable

\tCopyElement
\tChildOut
\tVerifyDone
\tTraUntractable
}
""", std_head + [
            ['ProbeSeed', 'UInt', '101', 'Unlimited', 'Common'],
            ['One', 'SuperIndex', '164174', 'Unlimited', 'Common'],
            ['DefCtxSI', 'SuperIndex', '65280', 'Unlimited', 'Common'],
            ['ConstKeyS', 'String', 'ConstDbgVerifyKey', 'Unlimited', 'Common'],
            ['ConstValS', 'String', 'ConstDbgVerifyVal', 'Unlimited', 'Common'],
            ['EESEle', 'String', 'EESEleSlot', 'Unlimited', 'Login'],
            ['RegOk', 'UInt', '11', 'Unlimited', 'Login'],
            ['ChildOut', 'UInt', '12', 'Unlimited', 'Login'],
            ['VerifyDone', 'UInt', '13', 'Unlimited', 'Login'],
        ])
    else:
        raise ValueError('Unknown harness kind: %s' % kind)

    # 源头入口方案（图 1 为空、图 2 抛出父分解检验方案占位，满足「顶层必为源头」生产-消费不变式）
    p_g0 = parse_lan_tokens(os.path.join(sol_out_dir, p_stem + '.lan'))[0][0]
    p_pi = parse_pi_map(os.path.join(sol_out_dir, p_stem + '.pi'))
    src_rows = list(std_head)
    seen_src = {'EmptyElement', 'Engine'}
    for v in extract_domain_vars(p_g0['domain']) + [p_g0['range']]:
        if v not in seen_src and v in p_pi:
            src_rows.append(list(p_pi[v]))
            seen_src.add(v)
    emit(p_stem + 'Source', """
{
}
{
\t%s
\t%s
\t%s
\tPending
}
""" % (p_g0['label'], p_g0['domain'], p_g0['range']), src_rows)

    # 可执行子方案 + 对应替换方案
    emit(c_stem, """
{
\t%s
\t( InVal )
\tOutVal
\tPending
}
{
\tUIntAdd
\t( InVal One )
\tOutVal
\tTractable
}
""" % c_stem, std_head + [
        ['InVal', 'UInt', '5', 'Unlimited', 'Common'],
        ['One', 'UInt', '1', 'Unlimited', 'Common'],
        ['OutVal', 'UInt', '12', 'Unlimited', 'Login'],
    ])

    emit(r_stem, """
{
\t%s
\t( InVal )
\tOutVal
\tPending
}
{
\t%s
\t( SimKeyS SimDefaultOut )
\tOutVal
\tTractable
}
""" % (c_stem, sim_map), std_head + [
        ['InVal', 'UInt', '5', 'Unlimited', 'Common'],
        ['OutVal', 'UInt', '12', 'Unlimited', 'Login'],
        ['SimKeyS', 'String', c_stem, 'Unlimited', 'Common'],
        ['SimDefaultOut', 'UInt', '9101', 'Unlimited', 'Common'],
    ])
    return stems, (p_stem, c_stem, r_stem)


def build_all_cases():
    """构造覆盖全部 16 个 *_Debug_KRS 家族的无头子图替换父子拆分检验集。"""
    cases = [
        # 1. Calc_Debug_KRS
        {
            'id': 'calc-decomp-add',
            'owner': 'Calc_Debug_KRS',
            'name': 'CalcIntAdd',
            'stem': 'CalcIntAdd',
            'rounds': 32,
            'args': {'OperandA': 15, 'OperandB': 12},
            'stubs': {'CalcResultForm': {'stem': 'CalcResultForm_DbgReplace'}},
            'expect': {'OperandResult': 27},
            'expectStubs': ['CalcResultForm'],
        },
        {
            'id': 'calc-decomp-sub',
            'owner': 'Calc_Debug_KRS',
            'name': 'CalcIntSub',
            'stem': 'CalcIntSub',
            'rounds': 32,
            'args': {'OperandA': 25, 'OperandB': 9},
            'stubs': {'CalcResultForm': {'stem': 'CalcResultForm_DbgReplace'}},
            'expect': {'OperandResult': 16},
            'expectStubs': ['CalcResultForm'],
        },
        {
            'id': 'calc-decomp-mul',
            'owner': 'Calc_Debug_KRS',
            'name': 'CalcIntMul',
            'stem': 'CalcIntMul',
            'rounds': 32,
            'args': {'OperandA': 6, 'OperandB': 7},
            'stubs': {'CalcResultForm': {'stem': 'CalcResultForm_DbgReplace'}},
            'expect': {'OperandResult': 42},
            'expectStubs': ['CalcResultForm'],
        },
        {
            'id': 'calc-decomp-divbody',
            'owner': 'Calc_Debug_KRS',
            'name': 'CalcIntDivBody',
            'stem': 'CalcIntDivBody',
            'rounds': 32,
            'args': {'OperandA': 28, 'OperandB': 7},
            'stubs': {'CalcResultForm': {'stem': 'CalcResultForm_DbgReplace'}},
            'expect': {'OperandResult': 4},
            'expectStubs': ['CalcResultForm'],
        },
        {
            'id': 'calc-decomp-modbody',
            'owner': 'Calc_Debug_KRS',
            'name': 'CalcIntModBody',
            'stem': 'CalcIntModBody',
            'rounds': 32,
            'args': {'OperandA': 29, 'OperandB': 6},
            'stubs': {'CalcResultForm': {'stem': 'CalcResultForm_DbgReplace'}},
            'expect': {'OperandResult': 5},
            'expectStubs': ['CalcResultForm'],
        },
        {
            'id': 'calc-decomp-empty',
            'owner': 'Calc_Debug_KRS',
            'name': 'CalcIntEmpty',
            'stem': 'CalcIntEmpty',
            'rounds': 32,
            'stubs': {'CalcResultError': {'stem': 'CalcResultError_DbgReplace'}},
            'expect': {},
            'expectStubs': ['CalcResultError'],
        },
        {
            'id': 'calc-decomp-compute',
            'owner': 'Calc_Debug_KRS',
            'name': 'CalcCompute',
            'stem': 'CalcCompute',
            'rounds': 32,
            'stubs': {'RealCalc': {'stem': 'RealCalc_DbgReplace'}},
            'expect': {},
            'expectStubs': ['RealCalc'],
        },
        {
            'id': 'calc-decomp-real2add',
            'owner': 'Calc_Debug_KRS',
            'name': 'RealCalc',
            'stem': 'RealCalcToIntAdd',
            'rounds': 32,
            'stubs': {'CalcIntAdd': {'stem': 'CalcIntAdd_DbgReplace', 'out': 88}},
            'expect': {'OperandResult': 88},
            'expectStubs': ['CalcIntAdd'],
        },
        {
            'id': 'calc-decomp-real2sub',
            'owner': 'Calc_Debug_KRS',
            'name': 'RealCalc',
            'stem': 'RealCalcToIntSub',
            'rounds': 32,
            'stubs': {'CalcIntSub': {'stem': 'CalcIntSub_DbgReplace', 'out': 77}},
            'expect': {'OperandResult': 77},
            'expectStubs': ['CalcIntSub'],
        },
        {
            'id': 'calc-decomp-real2mul',
            'owner': 'Calc_Debug_KRS',
            'name': 'RealCalc',
            'stem': 'RealCalcToIntMul',
            'rounds': 32,
            'stubs': {'CalcIntMul': {'stem': 'CalcIntMul_DbgReplace', 'out': 66}},
            'expect': {'OperandResult': 66},
            'expectStubs': ['CalcIntMul'],
        },
        {
            'id': 'calc-decomp-real2div',
            'owner': 'Calc_Debug_KRS',
            'name': 'RealCalc',
            'stem': 'RealCalcToIntDiv',
            'rounds': 32,
            'stubs': {'CalcIntDiv': {'stem': 'CalcIntDiv_DbgReplace', 'out': 55}},
            'expect': {'OperandResult': 55},
            'expectStubs': ['CalcIntDiv'],
        },
        {
            'id': 'calc-decomp-real2mod',
            'owner': 'Calc_Debug_KRS',
            'name': 'RealCalc',
            'stem': 'RealCalcToIntMod',
            'rounds': 32,
            'stubs': {'CalcIntMod': {'stem': 'CalcIntMod_DbgReplace', 'out': 44}},
            'expect': {'OperandResult': 44},
            'expectStubs': ['CalcIntMod'],
        },

        # 2. Math_Debug_KRS
        {
            'id': 'math-prim-add',
            'owner': 'Math_Debug_KRS',
            'name': 'MathUIntAdd',
            'stem': 'MathUIntAdd',
            'rounds': 24,
            'args': {'OperandA': 3, 'OperandB': 4},
            'expect': {'OperandResult': 7},
        },
        {
            'id': 'math-prim-sub',
            'owner': 'Math_Debug_KRS',
            'name': 'MathUIntSub',
            'stem': 'MathUIntSub',
            'rounds': 24,
            'args': {'OperandA': 12, 'OperandB': 5},
            'expect': {'OperandResult': 7},
        },
        {
            'id': 'math-prim-mul',
            'owner': 'Math_Debug_KRS',
            'name': 'MathUIntMul',
            'stem': 'MathUIntMul',
            'rounds': 24,
            'args': {'OperandA': 6, 'OperandB': 8},
            'expect': {'OperandResult': 48},
        },
        {
            'id': 'math-prim-div',
            'owner': 'Math_Debug_KRS',
            'name': 'MathUIntDiv',
            'stem': 'MathUIntDiv',
            'rounds': 24,
            'args': {'OperandA': 12, 'OperandB': 3},
            'expect': {'OperandResult': 4},
        },
        {
            'id': 'math-prim-mod',
            'owner': 'Math_Debug_KRS',
            'name': 'MathUIntMod',
            'stem': 'MathUIntMod',
            'rounds': 24,
            'args': {'OperandA': 7, 'OperandB': 4},
            'expect': {'OperandResult': 3},
        },
        {
            'id': 'math-decomp-arithstep-stub',
            'owner': 'Math_Debug_KRS',
            'name': 'ParadigmArithStep',
            'stem': 'ParadigmArithStep',
            'rounds': 32,
            'args': {'OperandA': 3, 'OperandB': 4},
            'stubs': {'MathUIntAdd': {'stem': 'MathUIntAdd_DbgReplace', 'out': 99}},
            'expect': {'OperandResult': 99},
            'expectStubs': ['MathUIntAdd'],
        },

        # 3. LogicSyllogism_Debug_KRS
        {
            'id': 'logic-syllogism-decode',
            'owner': 'LogicSyllogism_Debug_KRS',
            'name': 'SyllogismDecode',
            'stem': 'SyllogismDecode',
            'rounds': 32,
            'args': {'MoodCode': 0, 'FigureCode': 1},
            'expect': {'DecC1': 0},
        },
        {
            'id': 'logic-syllogism-stage1',
            'owner': 'LogicSyllogism_Debug_KRS',
            'name': 'SyllogismStage1',
            'stem': 'SyllogismStage1',
            'rounds': 32,
            'args': {'MoodCode': 0, 'FigureCode': 1},
            'expect': {'C1': 0},
        },
        {
            'id': 'logic-syllogism-stage2-barbara',
            'owner': 'LogicSyllogism_Debug_KRS',
            'name': 'SyllogismStage2',
            'stem': 'SyllogismStage2',
            'rounds': 48,
            'args': {
                'DistMSum': 1, 'Mid1Pos': 1, 'Mid2Pos': 1,
                'Q1': 1, 'Q2': 1, 'Q3': 1,
                'CoNeg1': 0, 'CoNeg2': 0, 'CoNeg3': 0,
            },
            'expect': {'RuleValid': 1},
        },

        # 4. Paradigm_Debug_KRS
        {
            'id': 'paradigm-decomp-inspire',
            'owner': 'Paradigm_Debug_KRS',
            'name': 'ParadigmInspire',
            'stem': 'ParadigmInspire',
            'rounds': 32,
            'args': {'StepCount': 5},
            'stubs': {'ParadigmEmptyTask': {'stem': 'ParadigmEmptyTask_DbgReplace', 'out': 5}},
            'expect': {'Ready': 1},
            'expectStubs': ['ParadigmEmptyTask'],
        },
        {
            'id': 'paradigm-decomp-syllogism-run',
            'owner': 'Paradigm_Debug_KRS',
            'name': 'ParadigmSyllogismRun',
            'stem': 'ParadigmSyllogismRun',
            'rounds': 48,
            'args': {'MoodCode': 0, 'FigureCode': 1},
            'stubs': {
                'SyllogismDecode': {'stem': 'SyllogismDecode_DbgReplace', 'out': 0},
                'SyllogismStage1': {'stem': 'SyllogismStage1_DbgReplace', 'out': 0},
                'SyllogismStage2': {'stem': 'SyllogismStage2_DbgReplace', 'out': 1},
                'ParadigmConclusionDerive': {'stem': 'ParadigmConclusionDerive_DbgReplace', 'out': 1},
                'ParadigmConclusionTrace': {'stem': 'ParadigmConclusionTrace_DbgReplace', 'out': 1},
                'ParadigmStep': {'stem': 'ParadigmStep_DbgReplace', 'out': 2},
                'ParadigmTrace': {'stem': 'ParadigmTrace_DbgReplace', 'out': 1},
            },
            'expect': {'Verdict': 1},
            'expectStubs': [
                'SyllogismDecode', 'SyllogismStage1', 'SyllogismStage2',
                'ParadigmConclusionDerive', 'ParadigmConclusionTrace',
                'ParadigmStep', 'ParadigmTrace',
            ],
        },
        {
            'id': 'paradigm-decomp-caserun-inner',
            'owner': 'Paradigm_Debug_KRS',
            'name': 'ParadigmSyllogismCaseRun',
            'stem': 'ParadigmSyllogismCaseRun',
            'rounds': 48,
            'args': {'Index': 0, 'ExpectedValid': 1},
            'stubs': {
                'ParadigmSyllogismCaseGenerate': {'stem': 'ParadigmSyllogismCaseGenerate_DbgReplace', 'out': 1},
                'ParadigmSyllogismRun': {'stem': 'ParadigmSyllogismRun_DbgReplace', 'out': 1},
                'ParadigmSyllogismCaseCheck': {'stem': 'ParadigmSyllogismCaseCheck_DbgReplace', 'out': 1},
            },
            'expect': {'Match': 1},
            'expectStubs': [
                'ParadigmSyllogismCaseGenerate', 'ParadigmSyllogismRun', 'ParadigmSyllogismCaseCheck',
            ],
        },
        {
            'id': 'paradigm-decomp-caseview',
            'owner': 'Paradigm_Debug_KRS',
            'name': 'ParadigmSyllogismCaseView',
            'stem': 'ParadigmSyllogismCaseView',
            'rounds': 48,
            'args': {'CaseIndex': 0, 'ExpectedValid': 1},
            'stubs': {
                'ParadigmSyllogismCaseQuery': {'stem': 'ParadigmSyllogismCaseQuery_DbgReplace', 'out': 1},
                'ParadigmSyllogismCaseRun': {'stem': 'ParadigmSyllogismCaseRun_DbgReplace', 'out': 1},
                'ParadigmSyllogismCaseResultForm': {'stem': 'ParadigmSyllogismCaseResultForm_DbgReplace', 'out': 63},
                'ParadigmSyllogismCaseReport': {'stem': 'ParadigmSyllogismCaseReport_DbgReplace', 'out': 777},
            },
            'expect': {'Report': 777},
            'expectStubs': [
                'ParadigmSyllogismCaseQuery', 'ParadigmSyllogismCaseRun',
                'ParadigmSyllogismCaseResultForm', 'ParadigmSyllogismCaseReport',
            ],
        },
        {
            'id': 'paradigm-decomp-caseflow',
            'owner': 'Paradigm_Debug_KRS',
            'name': 'ParadigmCaseFlow',
            'stem': 'ParadigmCaseFlow',
            'rounds': 80,
            'args': {'CaseNo': 0},
            'stubs': {
                'CaseFixtureCase': {'stem': 'CaseFixtureCase_DbgReplace', 'out': 0},
                'ParadigmSyllogismRun': {'stem': 'ParadigmSyllogismRun_DbgReplace', 'out': 1},
            },
            'expect': {'Verdict': 1},
            'expectStubs': ['CaseFixtureCase', 'ParadigmSyllogismRun'],
        },
        {
            'id': 'paradigm-decomp-caserun-top',
            'owner': 'Paradigm_Debug_KRS',
            'name': 'ParadigmCaseRun',
            'stem': 'ParadigmCaseRun',
            'rounds': 80,
            'args': {'CaseNo': 0},
            'stubs': {
                'CaseFixtureCase': {'stem': 'CaseFixtureCase_DbgReplace', 'out': 0},
                'ParadigmCaseAnnounce': {'stem': 'ParadigmCaseAnnounce_DbgReplace', 'out': 10},
                'ParadigmSyllogismRun': {'stem': 'ParadigmSyllogismRun_DbgReplace', 'out': 1},
                'ParadigmCaseVerdict': {'stem': 'ParadigmCaseVerdict_DbgReplace', 'out': 1},
            },
            'expect': {'Done': 1},
            'expectStubs': [
                'CaseFixtureCase', 'ParadigmCaseAnnounce', 'ParadigmSyllogismRun', 'ParadigmCaseVerdict',
            ],
        },
        {
            'id': 'paradigm-decomp-resultform',
            'owner': 'Paradigm_Debug_KRS',
            'name': 'ParadigmSyllogismCaseResultForm',
            'stem': 'ParadigmSyllogismCaseResultForm',
            'rounds': 96,
            'stubs': {'ParadigmCaseField': {'stem': 'ParadigmCaseField_DbgReplace'}},
            'expect': {'FormDone': 1},
            'expectStubs': [{'key': 'ParadigmCaseField', 'minCalls': 6}],
        },
        {
            'id': 'paradigm-decomp-announce',
            'owner': 'Paradigm_Debug_KRS',
            'name': 'ParadigmCaseAnnounce',
            'stem': 'ParadigmCaseAnnounce',
            'rounds': 96,
            'args': {'CaseNo': 2, 'Expected': 1},
            'stubs': {'ParadigmCaseField': {'stem': 'ParadigmCaseField_DbgReplace'}},
            'expect': {'CaseLabel': 128},
            'expectStubs': [{'key': 'ParadigmCaseField', 'minCalls': 6}],
        },
        {
            'id': 'paradigm-decomp-verdict',
            'owner': 'Paradigm_Debug_KRS',
            'name': 'ParadigmCaseVerdict',
            'stem': 'ParadigmCaseVerdict',
            'rounds': 96,
            'args': {'CaseNo': 0, 'MoodCode': 0, 'FigureCode': 1, 'Verdict': 1, 'Expected': 1},
            'stubs': {
                'ParadigmSyllogismCaseCheck': {'stem': 'ParadigmSyllogismCaseCheck_DbgReplace', 'out': 1},
                'ParadigmCaseField': {'stem': 'ParadigmCaseField_DbgReplace'},
            },
            'expect': {'Match': 1},
            'expectStubs': ['ParadigmSyllogismCaseCheck', {'key': 'ParadigmCaseField', 'minCalls': 6}],
        },

        # 5. SubAgent_Debug_KRS
        {
            'id': 'subagent-decomp-bootstrap',
            'owner': 'SubAgent_Debug_KRS',
            'name': 'SubAgentBootstrap',
            'stem': 'SubAgentBootstrap',
            'rounds': 32,
            'stubs': {
                'SubAgentEnroll': {'stem': 'SubAgentEnroll_DbgReplace'},
                'SubAgentKick': {'stem': 'SubAgentKick_DbgReplace'},
            },
            'expect': {},
            'expectStubs': ['SubAgentEnroll', 'SubAgentKick'],
        },
        {
            'id': 'subagent-decomp-mailbox',
            'owner': 'SubAgent_Debug_KRS',
            'name': 'SubAgentMailbox',
            'stem': 'SubAgentMailbox',
            'rounds': 32,
            'stubs': {
                'SubAgentProbe': {'stem': 'SubAgentProbe_DbgReplace'},
                'SubAgentFetch': {'stem': 'SubAgentFetch_DbgReplace'},
            },
            'expect': {},
            'expectStubs': ['SubAgentProbe', 'SubAgentFetch'],
        },
        {
            'id': 'subagent-decomp-collect',
            'owner': 'SubAgent_Debug_KRS',
            'name': 'SubAgentCollectResult',
            'stem': 'SubAgentCollectResult',
            'rounds': 32,
            'stubs': {'SubAgentMailbox': {'stem': 'SubAgentMailbox_DbgReplace'}},
            'expect': {},
            'expectStubs': ['SubAgentMailbox'],
        },
        {
            'id': 'subagent-decomp-dispatch',
            'owner': 'SubAgent_Debug_KRS',
            'name': 'SubAgentDispatchTask',
            'stem': 'SubAgentDispatchTask',
            'rounds': 32,
            'stubs': {'SubAgentBootstrap': {'stem': 'SubAgentBootstrap_DbgReplace'}},
            'expect': {},
            'expectStubs': ['SubAgentBootstrap'],
        },
        {
            'id': 'subagent-decomp-lifecycle',
            'owner': 'SubAgent_Debug_KRS',
            'name': 'SubAgentLifecycle',
            'stem': 'SubAgentLifecycle',
            'rounds': 40,
            'stubs': {
                'SubAgentBootstrap': {'stem': 'SubAgentBootstrap_DbgReplace'},
                'SubAgentDispatchTask': {'stem': 'SubAgentDispatchTask_DbgReplace'},
                'SubAgentCollectResult': {'stem': 'SubAgentCollectResult_DbgReplace'},
                'SubAgentRetire': {'stem': 'SubAgentRetire_DbgReplace'},
            },
            'expect': {},
            'expectStubs': [
                'SubAgentBootstrap', 'SubAgentDispatchTask', 'SubAgentCollectResult', 'SubAgentRetire',
            ],
        },

        # 6. ImGui_Debug_KRS
        {
            'id': 'imgui-decomp-shellframe',
            'owner': 'ImGui_Debug_KRS',
            'name': 'ImGuiShellFrame',
            'stem': 'ImGuiShellFrame',
            'rounds': 32,
            'stubs': {
                'ImGuiStageInit': {'stem': 'ImGuiStageInit_DbgReplace'},
                'ImGuiStageFrame': {'stem': 'ImGuiStageFrame_DbgReplace'},
                'ImGuiStageTeardown': {'stem': 'ImGuiStageTeardown_DbgReplace'},
            },
            'expect': {},
            'expectStubs': ['ImGuiStageInit', 'ImGuiStageFrame', 'ImGuiStageTeardown'],
        },
        {
            'id': 'imgui-decomp-demotrio',
            'owner': 'ImGui_Debug_KRS',
            'name': 'ImGuiDemoTrio',
            'stem': 'ImGuiDemoTrio',
            'rounds': 32,
            'stubs': {
                'CounterWindow': {'stem': 'CounterWindow_DbgReplace'},
                'FormInput': {'stem': 'FormInput_DbgReplace'},
                'ListPanel': {'stem': 'ListPanel_DbgReplace'},
            },
            'expect': {},
            'expectStubs': ['CounterWindow', 'FormInput', 'ListPanel'],
        },
        {
            'id': 'imgui-decomp-dashboard',
            'owner': 'ImGui_Debug_KRS',
            'name': 'ImGuiAppDashboard',
            'stem': 'ImGuiAppDashboard',
            'rounds': 32,
            'stubs': {
                'ImGuiShellFrame': {'stem': 'ImGuiShellFrame_DbgReplace'},
                'ImGuiDemoTrio': {'stem': 'ImGuiDemoTrio_DbgReplace'},
            },
            'expect': {},
            'expectStubs': ['ImGuiShellFrame', 'ImGuiDemoTrio'],
        },

        # 7. UiFrame_Debug_KRS
        {
            'id': 'uiframe-decomp-apprun',
            'owner': 'UiFrame_Debug_KRS',
            'name': 'UiAppRun',
            'stem': 'UiAppRun',
            'rounds': 64,
            'stubs': {
                'UiPageDash': {'stem': 'UiPageDash_DbgReplace'},
                'UiPageKbase': {'stem': 'UiPageKbase_DbgReplace'},
                'UiPageSols': {'stem': 'UiPageSols_DbgReplace'},
                'UiPageDashOne': {'stem': 'UiPageDashOne_DbgReplace'},
                'UiPageWork': {'stem': 'UiPageWork_DbgReplace'},
            },
            'expect': {},
            'expectStubs': ['UiPageDash', 'UiPageKbase', 'UiPageSols', 'UiPageDashOne', 'UiPageWork'],
        },
        {
            'id': 'uiframe-cycle-frame-a',
            'owner': 'UiFrame_Debug_KRS',
            'name': 'UiFrameA',
            'stem': 'UiFrameA',
            'rounds': 32,
            'stubs': {'UiFrameB': {'stem': 'UiFrameB_DbgReplace'}},
            'expect': {},
            'expectStubs': ['UiFrameB'],
        },
        {
            'id': 'uiframe-cycle-frameloop-a',
            'owner': 'UiFrame_Debug_KRS',
            'name': 'UiFrameLoopA',
            'stem': 'UiFrameLoopA',
            'rounds': 32,
            'stubs': {'UiFrameLoopB': {'stem': 'UiFrameLoopB_DbgReplace'}},
            'expect': {},
            'expectStubs': ['UiFrameLoopB'],
        },
        {
            'id': 'uiframe-cycle-frameself',
            'owner': 'UiFrame_Debug_KRS',
            'name': 'UiFrameSelf',
            'stem': 'UiFrameSelf',
            'rounds': 32,
            'stubs': {'UiFrameSelf2': {'stem': 'UiFrameSelf2_DbgReplace'}},
            'expect': {},
            'expectStubs': ['UiFrameSelf2'],
        },
        {
            'id': 'uiframe-cycle-loopgate',
            'owner': 'UiFrame_Debug_KRS',
            'name': 'UiLoopGate',
            'stem': 'UiLoopGate',
            'rounds': 32,
            'stubs': {'UiLoopGate2': {'stem': 'UiLoopGate2_DbgReplace'}},
            'expect': {},
            'expectStubs': ['UiLoopGate2'],
        },
        {
            'id': 'uiframe-cycle-loopq',
            'owner': 'UiFrame_Debug_KRS',
            'name': 'UiLoopQ',
            'stem': 'UiLoopQ',
            'rounds': 32,
            'stubs': {'UiLoopQ2': {'stem': 'UiLoopQ2_DbgReplace'}},
            'expect': {},
            'expectStubs': ['UiLoopQ2'],
        },
        {
            'id': 'uiframe-cycle-loopself',
            'owner': 'UiFrame_Debug_KRS',
            'name': 'UiLoopSelf',
            'stem': 'UiLoopSelf',
            'rounds': 32,
            'stubs': {'UiLoopSelf2': {'stem': 'UiLoopSelf2_DbgReplace'}},
            'expect': {},
            'expectStubs': ['UiLoopSelf2'],
        },
        {
            'id': 'uiframe-self-framepage',
            'owner': 'UiFrame_Debug_KRS',
            'name': 'Test_UiFramePage',
            'stem': 'UiFramePage',
            'rounds': 36,
            'stubs': {'UiFramePage': {'stem': 'UiFramePage_DbgReplace'}},
            'expect': {},
            'expectStubs': ['UiFramePage'],
        },
        {
            'id': 'uiframe-self-gatetick',
            'owner': 'UiFrame_Debug_KRS',
            'name': 'Test_UiGateTick',
            'stem': 'UiGateTick',
            'rounds': 24,
            'stubs': {'UiGateTick': {'stem': 'UiGateTick_DbgReplace'}},
            'expect': {},
            'expectStubs': ['UiGateTick'],
        },
        {
            'id': 'uiframe-self-looponce',
            'owner': 'UiFrame_Debug_KRS',
            'name': 'Test_UiLoopOnce',
            'stem': 'UiLoopOnce',
            'rounds': 32,
            'stubs': {'UiLoopOnce': {'stem': 'UiLoopOnce_DbgReplace'}},
            'expect': {},
            'expectStubs': ['UiLoopOnce'],
        },
        {
            'id': 'uiframe-self-looptest',
            'owner': 'UiFrame_Debug_KRS',
            'name': 'Test_UiLoopTest',
            'stem': 'UiLoopTest',
            'rounds': 24,
            'stubs': {'UiLoopTest': {'stem': 'UiLoopTest_DbgReplace'}},
            'expect': {},
            'expectStubs': ['UiLoopTest'],
        },

        # 8. Monitor_Debug_KRS
        {
            'id': 'monitor-formal-round',
            'owner': 'Monitor_Debug_KRS',
            'name': 'MonitorRound',
            'stem': 'MonitorRound',
            'rounds': 24,
            'expect': {'Samples': 0},
        },
        {
            'id': 'monitor-decomp-verify',
            'owner': 'Monitor_Debug_KRS',
            'name': 'MonitorVerifyParent',
            'stem': 'MonitorVerifyParent',
            'rounds': 32,
            'stubs': {'MonitorVerifyChild': {'stem': 'MonitorVerifyChild_DbgReplace', 'out': 501}},
            'expect': {'VerifyDone': 501},
            'expectStubs': ['MonitorVerifyChild'],
        },

        # 9. Context_Debug_KRS
        {
            'id': 'context-decomp-selftest',
            'owner': 'Context_Debug_KRS',
            'name': 'ContextMaintainSelfTest',
            'stem': 'ContextMaintainSelfTest',
            'rounds': 36,
            'args': {'Value': 42},
            'stubs': {
                'ContextMaintainEnsure': {'stem': 'ContextMaintainEnsure_DbgReplace', 'out': 1},
                'ContextMaintainPut': {'stem': 'ContextMaintainPut_DbgReplace', 'out': 1},
                'ContextMaintainGet': {'stem': 'ContextMaintainGet_DbgReplace', 'out': 42},
            },
            'expect': {'Verdict': 1},
            'expectStubs': ['ContextMaintainEnsure', 'ContextMaintainPut', 'ContextMaintainGet'],
        },
        {
            'id': 'context-decomp-bootstrap',
            'owner': 'Context_Debug_KRS',
            'name': 'ContextMaintainBootstrap',
            'stem': 'ContextMaintainBootstrap',
            'rounds': 36,
            'stubs': {
                'ContextMaintainEnsure': {'stem': 'ContextMaintainEnsure_DbgReplace', 'out': 1},
                'ContextMaintainPut': {'stem': 'ContextMaintainPut_DbgReplace', 'out': 1},
                'ContextMaintainGet': {'stem': 'ContextMaintainGet_DbgReplace', 'out': 77},
            },
            'expect': {'Report': 77},
            'expectStubs': ['ContextMaintainEnsure', 'ContextMaintainPut', 'ContextMaintainGet'],
        },

        # 10. Filter_Debug_KRS
        {
            'id': 'filter-decomp-verify',
            'owner': 'Filter_Debug_KRS',
            'name': 'FilterVerifyParent',
            'stem': 'FilterVerifyParent',
            'rounds': 32,
            'args': {'SeedA': 10, 'SeedB': 20},
            'stubs': {'FilterVerifyChild': {'stem': 'FilterVerifyChild_DbgReplace', 'out': 502}},
            'expect': {'VerifyDone': 502},
            'expectStubs': ['FilterVerifyChild'],
        },

        # 11. Assist_Debug_KRS
        {
            'id': 'assist-decomp-verify',
            'owner': 'Assist_Debug_KRS',
            'name': 'AssistVerifyParent',
            'stem': 'AssistVerifyParent',
            'rounds': 32,
            'stubs': {'AssistVerifyChild': {'stem': 'AssistVerifyChild_DbgReplace', 'out': 503}},
            'expect': {'VerifyDone': 503},
            'expectStubs': ['AssistVerifyChild'],
        },

        # 12. Workshop_Debug_KRS
        {
            'id': 'workshop-decomp-verify',
            'owner': 'Workshop_Debug_KRS',
            'name': 'WorkshopVerifyParent',
            'stem': 'WorkshopVerifyParent',
            'rounds': 32,
            'stubs': {'WorkshopVerifyChild': {'stem': 'WorkshopVerifyChild_DbgReplace', 'out': 504}},
            'expect': {'VerifyDone': 504},
            'expectStubs': ['WorkshopVerifyChild'],
        },

        # 13. Service_Debug_KRS
        {
            'id': 'service-decomp-verify',
            'owner': 'Service_Debug_KRS',
            'name': 'ServiceVerifyParent',
            'stem': 'ServiceVerifyParent',
            'rounds': 36,
            'stubs': {'ServiceVerifyChild': {'stem': 'ServiceVerifyChild_DbgReplace', 'out': 505}},
            'expect': {'VerifyDone': 505},
            'expectStubs': ['ServiceVerifyChild'],
        },

        # 14. ZeroPolling_Debug_KRS
        {
            'id': 'zeropolling-decomp-verify',
            'owner': 'ZeroPolling_Debug_KRS',
            'name': 'ZeroPollingVerifyParent',
            'stem': 'ZeroPollingVerifyParent',
            'rounds': 32,
            'stubs': {'ZeroPollingVerifyChild': {'stem': 'ZeroPollingVerifyChild_DbgReplace', 'out': 506}},
            'expect': {'VerifyDone': 506},
            'expectStubs': ['ZeroPollingVerifyChild'],
        },

        # 15. QuestionFlowMaintain_Debug_KRS
        {
            'id': 'qfm-formal-maintain',
            'owner': 'QuestionFlowMaintain_Debug_KRS',
            'name': 'QuestionFlowMaintain',
            'stem': 'QuestionFlowMaintain',
            'rounds': 24,
            'expect': {},
        },
        {
            'id': 'qfm-decomp-verify',
            'owner': 'QuestionFlowMaintain_Debug_KRS',
            'name': 'QfmVerifyParent',
            'stem': 'QfmVerifyParent',
            'rounds': 32,
            'stubs': {'QfmVerifyChild': {'stem': 'QfmVerifyChild_DbgReplace', 'out': 507}},
            'expect': {'VerifyDone': 507},
            'expectStubs': ['QfmVerifyChild'],
        },

        # 16. Constant_Debug_KRS
        {
            'id': 'constant-decomp-verify',
            'owner': 'Constant_Debug_KRS',
            'name': 'ConstantVerifyParent',
            'stem': 'ConstantVerifyParent',
            'rounds': 32,
            'stubs': {'ConstantVerifyChild': {'stem': 'ConstantVerifyChild_DbgReplace', 'out': 508}},
            'expect': {'VerifyDone': 508},
            'expectStubs': ['ConstantVerifyChild'],
        },
    ]
    return cases


def generate_offline():
    total_sols = 0
    for lib in DEBUG_LIBS:
        sol_out = os.path.join(KRS_DIR, lib['dir'], 'solutions')
        os.makedirs(sol_out, exist_ok=True)
        lib['generated_sols'] = []
        for child_lbl, src_stem in lib['replacements']:
            st = generate_replacement_pair(sol_out, child_lbl, src_stem, lib['sim_map'])
            lib['generated_sols'].append(st)
            total_sols += 1
        if lib.get('harness'):
            stems, _ = generate_harness_trio(sol_out, lib['harness'], lib['sim_map'])
            lib['generated_sols'].extend(stems)
            total_sols += len(stems)
        print('[GEN] %-32s offset=0x%06X sols=%d' % (
            lib['dir'], lib['offset'], len(lib['generated_sols'])))

    cases = build_all_cases()
    cases_json = json.dumps({'cases': cases}, ensure_ascii=False, indent=2) + '\n'
    write_no_bom(CASES_OUT, cases_json)
    os.makedirs(os.path.dirname(WEB_CASES_OUT), exist_ok=True)
    write_no_bom(WEB_CASES_OUT, cases_json)
    print('[GEN] Total debug solutions generated: %d | Total verification cases: %d -> %s & %s' % (
        total_sols, len(cases), CASES_OUT, WEB_CASES_OUT))
    return cases


def build_lib_spec(lib, cases_for_lib, target_entries, target_anchors, p08_sim_si):
    pfx = lib['pfx']
    depends = list(dict.fromkeys(target_entries + [SANDBOX_DEBUG_ENTRY]))
    spec = {
        'lib': {
            'name': lib['name'],
            'folder': '..\\..\\KRS\\' + lib['dir'],
            'offset': lib['offset'],
            'depends': depends,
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
        n = '%s:type:%s' % (pfx, tid)
        spec['objects'].append({'id': tid, 'name': n})
        spec['puts'] += std(n, zh, doc, '%s:type:debug-type' % pfx)

    def add_qual(qid, zh, doc):
        n = '%s:q:%s' % (pfx, qid)
        spec['objects'].append({'id': qid, 'name': n})
        spec['puts'] += std(n, zh, doc, '%s:type:debug-type' % pfx)

    def add_obj(oid, typ, zh, doc, extra=()):
        n = '%s:c:%s' % (pfx, oid)
        spec['objects'].append({'id': oid, 'name': n})
        spec['puts'] += std(n, zh, doc, '%s:type:%s' % (pfx, typ))
        for qid, kind, val in extra:
            p = {'obj': n, 'q': '%s:q:%s' % (pfx, qid)}
            if kind == 'si_raw':
                p['dataSI'] = int(val)
            elif kind == 'ref':
                p['dataSI'] = '%s:c:%s' % (pfx, val)
            elif kind == 'uint':
                p['dataUInt'] = int(val)
            else:
                p['data'] = str(val)
            spec['puts'].append(p)
        return n

    add_type('debug-type', '专属调试类型', '%s 的顶层调试对象类型。' % lib['name'])
    add_type('sim-prim-type', '领域模拟原语类型', '封装本库提供给沙盒调试库使用的确定性模拟原语（%s）。' % lib['sim_map'])
    add_type('target-bind-type', '被测本体绑定类型', '显式指向被测本体知识库权威对象的跨库意向性锚点。')
    add_type('replace-sol-type', '子图替换方案类型', '用于经 SolutionReplace 替换父方案 Untractable 启发性子任务的模拟方案。')
    add_type('decomp-case-type', '父子拆分检验案例类型', '检验父解决方案拆分为子任务后完整收敛的声明式回归案例。')

    add_qual('sim-symbol', '模拟映射符号', 'C++ 导出的模拟原语 Map 符号名。')
    add_qual('sandbox-sim-ref', '沙盒调试原语登记引用', '指向 SandboxDebug_KRS 中对应模拟原语登记对象的超索引引用。')
    add_qual('target-anchor-ref', '被测库对象锚点引用', '指向被测本体知识库独占对象的超索引引用（构成精确意向性依赖）。')
    add_qual('target-kb-dir', '被测库目录', '被测本体知识库目录标识。')
    add_qual('replace-target-task', '被替换子任务名', '父方案后置问答流图中待替换的启发性节点名。')
    add_qual('replace-stem', '替换方案脚本名', '本库 solutions/ 目录下的替换脚本 stem。')
    add_qual('case-parent', '被测父方案', '案例投递并检验其子任务拆分过程的父方案名。')
    add_qual('case-stubs', '替换桩集合', '案例运行前注入 DbgRoutes 的子任务→替换方案映射。')
    add_qual('case-expect', '收敛断言', '父方案收敛后的输出槽与模拟原语命中轨迹断言。')

    # 1. 领域模拟原语对象（引用 SandboxDebug_KRS 中对应 p08:c:sim-* 对象，建立真实意向性依赖）
    sim_extra = [('sim-symbol', 'str', lib['sim_map'])]
    if p08_sim_si:
        sim_extra.append(('sandbox-sim-ref', 'si_raw', p08_sim_si))
    add_obj('sim-primitive', 'sim-prim-type',
            '%s模拟原语（%s）' % (lib['name'].replace('知识库', ''), lib['sim_map']),
            '为 %s 家族的后置流图 Untractable 启发性节点提供类型保持输出、共享槽副作用写回与调用轨迹记录。' % ', '.join(lib['target_dirs']),
            sim_extra)

    # 2. 被测本体库跨库锚点对象（每个目标本体库一个对象，建立精确意向性依赖）
    for idx, (tdir, anchor_si) in enumerate(target_anchors):
        ex = [('target-kb-dir', 'str', tdir)]
        if anchor_si:
            ex.append(('target-anchor-ref', 'si_raw', anchor_si))
        add_obj('target-kb-%d' % idx, 'target-bind-type',
                '被测本体锚点·%s' % tdir,
                '绑定被测本体知识库 %s 的权威意向性对象锚点，维护功能完备性与方案拆分正确性。' % tdir,
                ex)

    # 3. 替换解决方案对象
    for st in lib.get('generated_sols', []):
        if not st.endswith('_DbgReplace'):
            continue
        tgt = st[:-len('_DbgReplace')]
        add_obj('rep-' + tgt.lower(), 'replace-sol-type',
                '替换方案·%s' % st,
                '通过 SolutionReplace 替换父方案抛出的启发性子任务 %s，调用 %s 完成确定性闭环。' % (tgt, lib['sim_map']),
                [
                    ('replace-target-task', 'str', tgt),
                    ('replace-stem', 'str', st),
                    ('sim-symbol', 'str', lib['sim_map']),
                ])

    # 4. 父子拆分检验案例对象
    for c in cases_for_lib:
        cid = c['id']
        stubs_s = ', '.join('%s->%s' % (k, v.get('stem')) for k, v in (c.get('stubs') or {}).items()) or '直接原语检验'
        exp_s = json.dumps({'expect': c.get('expect', {}), 'expectStubs': c.get('expectStubs', [])}, ensure_ascii=False)
        add_obj('case-' + cid, 'decomp-case-type',
                '拆分检验·%s' % cid,
                '检验父方案 %s 的子任务分解与汇聚闭环（替换桩：%s）。' % (c['stem'], stubs_s),
                [
                    ('case-parent', 'str', c['stem']),
                    ('case-stubs', 'str', stubs_s),
                    ('case-expect', 'str', exp_s),
                ])
    return spec


def apply_live():
    import collections
    import epi
    import epi_lib

    cases = generate_offline()

    # 1. 查询当前已挂载知识库及每库对象，建立目录->(entry, context, offset, unique_anchor_si)
    ok, rows, err = epi.call('kbase.list', {}, verbose=False)
    assert ok and rows, 'kbase.list failed: %s' % err

    # 先按本地磁盘的最小 SI 反推现有目录 -> context/entry 映射（双射 base-256 解码）
    def dec_si_bytes(b):
        mul = (1, 256, 65536, 16777216)
        if not (1 <= len(b) <= 4):
            return None
        base, out = 1, 0
        for idx_b, xb in enumerate(b):
            out += xb * mul[len(b) - 1 - idx_b] + base - 1
            base *= 256
        return out

    def disk_base_and_names(dname):
        p = os.path.join(KRS_DIR, dname)
        mp = os.path.join(p, 'merged.txt')
        if not os.path.isfile(mp):
            return 0
        import struct
        buf = open(mp, 'rb').read()
        off = 0
        while off + 4 <= len(buf):
            sz = struct.unpack_from('<I', buf, off)[0]
            off += 4
            if off + sz > len(buf):
                break
            b = buf[off:off + sz]
            off += sz
            v = dec_si_bytes(b)
            if v and v >= 0x10000:
                return v & 0xFFFF0000
        return 0

    def disk_archived_stems(dname):
        """只认真实 0x27 档案对象（且必须在 merged.txt 中落盘），不把 0x0c 描述单元或仅散落 <SI>.txt 当成已归档。"""
        import struct
        mp = os.path.join(KRS_DIR, dname, 'merged.txt')
        if not os.path.isfile(mp):
            return set()
        buf = open(mp, 'rb').read()
        elems, off = [], 0
        while off + 4 <= len(buf):
            sz = struct.unpack_from('<I', buf, off)[0]
            off += 4
            if off + sz > len(buf):
                break
            elems.append(buf[off:off + sz])
            off += sz
        out = set()
        i = 0
        while i + 1 < len(elems):
            if len(elems[i + 1]) == 4 and 1 <= len(elems[i]) <= 4:
                cnt = struct.unpack_from('<I', elems[i + 1])[0]
                if 0 < cnt <= 100000 and i + 2 + cnt * 2 <= len(elems):
                    is_arch, nm = False, ''
                    for k in range(0, cnt * 2, 2):
                        q = dec_si_bytes(elems[i + 2 + k])
                        m = elems[i + 3 + k]
                        if q is None:
                            continue
                        lo = q & 0xFFFF
                        if lo == 0x27 or (0x28 <= lo <= 0x2E):
                            is_arch = True
                        elif lo == 2 and dec_si_bytes(m) is not None and (dec_si_bytes(m) & 0xFFFF) == 0x27:
                            is_arch = True
                        elif lo == 4:
                            raw = m.rstrip(b'\x00')
                            try:
                                nm = raw.decode('utf-8').strip()
                            except Exception:
                                nm = raw.decode('gbk', 'replace').strip()
                    if is_arch and nm:
                        out.add(nm.lower())
                    i += 2 + cnt * 2
                    continue
            i += 1
        return out

    def adopt_loose_objects(dname, kb_row):
        """把库目录下尚未进入 SubEES 的散落 <SI>.txt（如历史 ws.sol.archive 漏收编的 Arch 根对象）通过 kb.obj.adopt 收编进 SubEES。"""
        d = os.path.join(KRS_DIR, dname)
        if not os.path.isdir(d):
            return 0
        ctx, entry = kb_row['context'], kb_row['id']
        _, cur_ob, _ = epi.call('kbase.objects', {'context': ctx}, verbose=False)
        in_mem = {x['si'] for x in (cur_ob or []) if isinstance(x, dict) and x.get('si')}
        loose_sis = sorted(
            int(fn[:-4]) for fn in os.listdir(d)
            if fn.endswith('.txt') and fn[:-4].isdigit() and int(fn[:-4]) >= 0x10000
        )
        missing = [si for si in loose_sis if si not in in_mem]
        if not missing:
            return 0
        adopted = 0
        for si in missing:
            ok_ad, _, _ = epi.call('kb.obj.adopt', {'entry': entry, 'si': si}, verbose=False)
            if ok_ad:
                adopted += 1
        if adopted:
            epi.call('kb.obj.resync', {'entry': entry, 'endSI': max(loose_sis)}, verbose=False)
            touched_entries.add(entry)
            touched_dirs.add(dname)
        return adopted

    # 拉取每库对象表（用于精确非重叠 anchor SI 选择及目录识别）
    kb_by_name = {}
    objs_by_ctx = {}
    si_owners = collections.defaultdict(list)
    for r in rows:
        if not isinstance(r, dict) or not r.get('context'):
            continue
        ctx = r['context']
        kb_by_name[r.get('name', '')] = r
        _, ob, _ = epi.call('kbase.objects', {'context': ctx}, verbose=False)
        ob = [x for x in (ob or []) if isinstance(x, dict) and x.get('si')]
        objs_by_ctx[ctx] = ob
        for x in ob:
            si_owners[x['si']].append((ctx, x.get('size') or 0))

    def is_unique_owner(si, ctx):
        cand = si_owners.get(si) or []
        withc = [c for c, sz in cand if sz > 0]
        eff = list(set(withc if withc else [c for c, _ in cand]))
        return len(eff) == 1 and eff[0] == ctx

    # 建立 dir_name -> runtime row 映射
    ZH_BY_DIR = {
        'KRS_Base': '系统内核知识库',
        'Bootstrap_KRS': '自举构建知识库',
        'Constant_KRS': '常量知识库',
        'Service_KRS': '服务知识库',
        'Context_KRS': '语境知识库',
        'Workshop_KRS': '工作坊知识库',
        'Assist_KRS': '辅助知识库',
        'MathInit_KRS': 'MathInit_KRS',
        'Calc_KRS': 'Calc_KRS',
        'Calc_Service_KRS': '计算器前后端服务知识库',
        'Filter_KRS': '筛选辅助知识库',
        'Math_KRS': '数学知识库',
        'Logic_Term_KRS': '词项逻辑知识库',
        'Logic_Categorical_KRS': '直言命题逻辑知识库',
        'Logic_Syllogism_KRS': '三段论逻辑知识库',
        'Logic_Deduction_KRS': '演绎推理知识库',
        'ImGuiCore_KRS': 'ImGui核心知识库',
        'ImGuiWidget_KRS': 'ImGui控件知识库',
        'ImGuiTheme_KRS': 'ImGui主题知识库',
        'ZeroPolling_KRS': '零轮询机概念知识库',
        'ZeroPollingRun_KRS': '零轮询机运行知识库',
        'SubAgent_KRS': '子智能体知识库',
        'Monitor_KRS': '监控知识库',
        'UiFrame_KRS': '界面框架知识库',
        'UiRender_KRS': '界面渲染知识库',
        'Paradigm_Core_KRS': '范式本体知识库',
        'Paradigm_Registry_KRS': '范式登记知识库',
        'Paradigm_Dispatch_KRS': '范式调度知识库',
        'Paradigm_Syllogism_KRS': '范式三段论知识库',
        'QuestionFlowMaintain_KRS': '问答流图维护知识库',
        'Paradigm_Conclusion_KRS': '范式结论知识库',
        'Paradigm_SyllogismCase_KRS': '范式三段论案例知识库',
        'Paradigm_SyllogismView_KRS': '范式三段论案例展示知识库',
        'CaseFixture_KRS': '测试样例知识库',
        'SandboxDebug_KRS': '沙盒调试知识库',
    }
    row_by_dir = {}
    for dname, zh in ZH_BY_DIR.items():
        if zh in kb_by_name:
            row_by_dir[dname] = kb_by_name[zh]
        elif dname in kb_by_name:
            row_by_dir[dname] = kb_by_name[dname]
        else:
            # 按 folder / 段基址兜底匹配
            b = disk_base_and_names(dname)
            for r in rows:
                ctx = r.get('context')
                obs = objs_by_ctx.get(ctx, [])
                if obs and b and (min(x['si'] for x in obs) & 0xFFFF0000) == b:
                    row_by_dir[dname] = r
                    break

    needed_dirs = set(FORMAL_UNOWNED_TARGET.values())
    for lib in DEBUG_LIBS:
        needed_dirs.update(lib['target_dirs'])
    for dname in sorted(needed_dirs):
        assert dname in row_by_dir, 'Cannot resolve runtime KB row for %s (available: %s)' % (
            dname, sorted(kb_by_name.keys()))

    touched_entries = set()
    touched_dirs = set()

    # 确保 Paradigm_SyllogismView_KRS 拥有段重叠区（0x440000）之外的独占锚点 SI，
    # 使 Paradigm_Debug_KRS -> 范式三段论案例展示知识库 具备真实可审计的意向性依赖引用
    pview_row = row_by_dir['Paradigm_SyllogismView_KRS']
    pview_ctx = pview_row['context']
    if adopt_loose_objects('Paradigm_SyllogismView_KRS', pview_row):
        _, pv_obs0, _ = epi.call('kbase.objects', {'context': pview_ctx}, verbose=False)
        objs_by_ctx[pview_ctx] = [x for x in (pv_obs0 or []) if isinstance(x, dict) and x.get('si')]
        for x in objs_by_ctx[pview_ctx]:
            if (pview_ctx, x.get('size') or 0) not in si_owners[x['si']]:
                si_owners[x['si']].append((pview_ctx, x.get('size') or 0))
    if not any(ob.get('si') and (ob.get('size') or 0) > 0 and is_unique_owner(ob['si'], pview_ctx)
               for ob in objs_by_ctx.get(pview_ctx, [])):
        max_44 = max((si for si in si_owners if (si & 0xFFFF0000) == 0x440000), default=0x44014C)
        epi.call('kb.obj.resync', {'entry': pview_row['id'], 'endSI': max_44 + 4}, verbose=False)
        ok_pv, pay_pv, err_pv = epi.call('kb.obj.create', {
            'entry': pview_row['id'], 'name': 'pview:c:debug-anchor'
        }, verbose=False)
        assert ok_pv and (pay_pv or {}).get('si'), 'create pview anchor failed: %s' % err_pv
        pv_si = int(pay_pv['si'])
        pv_zh = '展示锚点·调试依赖绑定'
        for q_pv, v_pv in (
            (Q_STABLE_ID, 'pview:c:debug-anchor'),
            (Q_DISPLAY_ZH, pv_zh),
            ((pv_si & 0xFFFF0000) + 4, pv_zh),
            (Q_DOC, '范式三段论案例展示知识库独占意向性锚点（避开 0x440000 段重叠区），供管理范式调试知识库建立精确意向性依赖。'),
        ):
            epi.call('kb.obj.put', {'entry': pview_row['id'], 'si': pv_si, 'quality': q_pv, 'data': v_pv}, verbose=False)
        _, pv_obs, _ = epi.call('kbase.objects', {'context': pview_ctx}, verbose=False)
        objs_by_ctx[pview_ctx] = [x for x in (pv_obs or []) if isinstance(x, dict) and x.get('si')]
        si_owners[pv_si].append((pview_ctx, 128))
        touched_entries.add(pview_row['id'])
        touched_dirs.add('Paradigm_SyllogismView_KRS')
        print('[ANCHOR] Created unique anchor SI %d in Paradigm_SyllogismView_KRS' % pv_si)

    # 查询 SandboxDebug_KRS 中 p08:c:sim-* 的真实 SI
    p08_row = row_by_dir['SandboxDebug_KRS']
    p08_sids = epi_lib.list_objects(p08_row['context'], by_sid=True)

    # 收集磁盘正式方案（含 cases/ 子目录）的真实大小写与绝对路径
    formal_files = {}
    for sub in (SOL_DIR, os.path.join(SOL_DIR, 'cases')):
        if not os.path.isdir(sub):
            continue
        for fn in os.listdir(sub):
            if fn.endswith('.lan'):
                stem_exact = fn[:-4]
                lan_abs = os.path.abspath(os.path.join(sub, stem_exact + '.lan'))
                pi_abs = os.path.abspath(os.path.join(sub, stem_exact + '.pi'))
                if os.path.isfile(pi_abs):
                    formal_files[stem_exact.lower()] = (stem_exact, lan_abs, pi_abs)

    def archive_into_kb(kb_dir, kb_row, stem_exact, lan_abs, pi_abs, existing_arch_lower):
        if stem_exact.lower() in existing_arch_lower:
            return False
        ctx = kb_row['context']
        entry = kb_row['id']
        obs = objs_by_ctx.get(ctx) or []
        offset = (min(x['si'] for x in obs) & 0xFFFF0000) if obs else disk_base_and_names(kb_dir)
        ok_a, pay_a, err_a = epi.call('ws.sol.archive', {
            'context': ctx,
            'entry': entry,
            'kbFolder': '..\\..\\KRS\\' + kb_dir,
            'kbOffset': offset,
            'name': stem_exact,
            'lan': lan_abs,
            'pi': pi_abs,
        }, verbose=False)
        assert ok_a, 'ws.sol.archive %s -> %s failed: %s (%s)' % (stem_exact, kb_dir, err_a, pay_a)
        existing_arch_lower.add(stem_exact.lower())
        touched_entries.add(entry)
        touched_dirs.add(kb_dir)
        return True

    # ── 步骤 A：归档需补齐权威 0x27 档案归属的正式方案 ──
    existing_sol_by_dir = {}
    for dname in set(FORMAL_UNOWNED_TARGET.values()):
        r = row_by_dir[dname]
        touched_entries.add(r['id'])
        touched_dirs.add(dname)
        adopt_loose_objects(dname, r)
        existing_sol_by_dir[dname] = disk_archived_stems(dname)

    arch_formal_cnt = 0
    for low_stem, target_dir in sorted(FORMAL_UNOWNED_TARGET.items()):
        assert low_stem in formal_files, 'Formal solution %s missing on disk' % low_stem
        stem_exact, lan_abs, pi_abs = formal_files[low_stem]
        if archive_into_kb(target_dir, row_by_dir[target_dir], stem_exact, lan_abs, pi_abs,
                           existing_sol_by_dir[target_dir]):
            arch_formal_cnt += 1
            print('[ARCH-FORMAL] %-32s -> %s' % (stem_exact, target_dir))
    print('[ARCH-FORMAL] newly archived: %d / %d' % (arch_formal_cnt, len(FORMAL_UNOWNED_TARGET)))

    # ── 步骤 B：创建并填充 16 个 <Domain>_Debug_KRS + 归档各自 solutions/*.{lan,pi} ──
    spec_dir = os.path.join(HERE, '_debug_kb_specs')
    os.makedirs(spec_dir, exist_ok=True)

    for lib in DEBUG_LIBS:
        t_entries = []
        t_anchors = []
        for tdir in lib['target_dirs']:
            trow = row_by_dir.get(tdir)
            if not trow:
                continue
            t_entries.append(trow['id'])
            tctx = trow['context']
            anchor = 0
            for ob in reversed(objs_by_ctx.get(tctx, [])):
                si = ob.get('si')
                if si and (ob.get('size') or 0) > 0 and is_unique_owner(si, tctx):
                    anchor = si
                    break
            t_anchors.append((tdir, anchor))

        p08_sim_si = p08_sids.get(lib['p08_sim_id'], 0)
        cases_for_lib = [c for c in cases if c.get('owner') == lib['dir']]
        spec = build_lib_spec(lib, cases_for_lib, t_entries, t_anchors, p08_sim_si)
        spec_path = os.path.join(spec_dir, lib['dir'] + '.spec.json')
        write_no_bom(spec_path, json.dumps(spec, ensure_ascii=False, indent=1) + '\n')

        kb_disk_dir = os.path.join(KRS_DIR, lib['dir'])
        stage_sol_dir = os.path.join(spec_dir, '_sol_stage_' + lib['dir'])
        if os.path.isdir(stage_sol_dir):
            import shutil as _sh
            _sh.rmtree(stage_sol_dir)
        need_restore_sol = False
        if epi_lib.find_entry(lib['name']) is None and os.path.isdir(kb_disk_dir) and not os.path.isfile(os.path.join(kb_disk_dir, 'merged.txt')):
            import shutil as _sh
            src_sol = os.path.join(kb_disk_dir, 'solutions')
            if os.path.isdir(src_sol):
                _sh.move(src_sol, stage_sol_dir)
                need_restore_sol = True
            if not os.listdir(kb_disk_dir):
                os.rmdir(kb_disk_dir)

        existing_drow = epi_lib.find_entry(lib['name'])
        need_epi_run = (existing_drow is None) or (lib['dir'] == 'Paradigm_Debug_KRS')
        if need_epi_run:
            try:
                epi_lib.run(spec_path)
            finally:
                if need_restore_sol and os.path.isdir(stage_sol_dir):
                    import shutil as _sh
                    os.makedirs(kb_disk_dir, exist_ok=True)
                    dst_sol = os.path.join(kb_disk_dir, 'solutions')
                    if os.path.isdir(dst_sol):
                        _sh.rmtree(dst_sol)
                    _sh.move(stage_sol_dir, dst_sol)

        drow = epi_lib.find_entry(lib['name'])
        assert drow, 'Debug KB %s missing after epi_lib.run' % lib['name']

        # 补写 65558.txt / CoreKRSDictionaries DependOrder（使 kbase.list depends 字段准确反映被测库与 SandboxDebug_KRS）
        ok_dep, _, err_dep = epi.call('assist.kb.depend', {
            'entry': drow['id'],
            'depends': spec['lib']['depends'],
        }, verbose=False)
        assert ok_dep, 'assist.kb.depend %s failed: %s' % (lib['dir'], err_dep)

        # 先把历史散落但漏进 merged.txt 的 <Arch>.txt 根对象收编进 SubEES
        adopted_cnt = adopt_loose_objects(lib['dir'], drow)
        existing_dbg_sols = disk_archived_stems(lib['dir'])
        # 若刚收编进 SubEES 尚未 merge，也用 SubEES 中已有 0x27 避免重复创建新 SI
        _, pay_ds, _ = epi.call('ws.sol.list', {'context': drow['context']}, verbose=False)
        for s in ((pay_ds or {}).get('solutions') or []):
            nm_s = (s.get('name') or '').strip().lower()
            asi = s.get('archiveSI')
            if nm_s and asi and os.path.isfile(os.path.join(kb_disk_dir, '%d.txt' % int(asi))):
                existing_dbg_sols.add(nm_s)

        # 更新 objs_by_ctx 以便 archive_into_kb 取 offset
        _, dob, _ = epi.call('kbase.objects', {'context': drow['context']}, verbose=False)
        objs_by_ctx[drow['context']] = [x for x in (dob or []) if isinstance(x, dict) and x.get('si')]

        sol_folder = os.path.join(KRS_DIR, lib['dir'], 'solutions')
        dbg_arch_cnt = 0
        for st in lib.get('generated_sols', []):
            lan_abs = os.path.abspath(os.path.join(sol_folder, st + '.lan'))
            pi_abs = os.path.abspath(os.path.join(sol_folder, st + '.pi'))
            if archive_into_kb(lib['dir'], drow, st, lan_abs, pi_abs, existing_dbg_sols):
                dbg_arch_cnt += 1
        adopt_loose_objects(lib['dir'], drow)
        touched_entries.add(drow['id'])
        touched_dirs.add(lib['dir'])
        print('[DBG-KB] %-32s entry=%d ctx=%d offset=0x%06X adopted=+%d archived=+%d' % (
            lib['dir'], drow['id'], drow['context'], lib['offset'], adopted_cnt, dbg_arch_cnt))

    # 在跑依赖审计前先对已修改的库执行一次 resync + kbase.merge，使新增的 0x27 档案写入 merged.txt 供磁盘审计读取
    for dname in sorted(touched_dirs):
        r_m = row_by_dir.get(dname) or next((epi_lib.find_entry(x['name']) for x in DEBUG_LIBS if x['dir'] == dname), None)
        if not r_m:
            continue
        _, cur_m, _ = epi.call('kbase.objects', {'context': r_m['context']}, verbose=False)
        max_m = max((x.get('si') or 0 for x in (cur_m or []) if isinstance(x, dict)), default=0)
        if max_m:
            epi.call('kb.obj.resync', {'entry': r_m['id'], 'endSI': max_m}, verbose=False)
        ok_pm, pay_pm, err_pm = epi.call('kbase.merge', {'entry': r_m['id']}, verbose=False)
        assert ok_pm, 'pre-audit kbase.merge %s failed: %s (%s)' % (dname, err_pm, pay_pm)

    # ── 步骤 C：运行 kb_depend_audit.py --apply 更新 ConnInfo 与 kb_depend.json ──
    print('[AUDIT] Running tools/kb_depend_audit.py --apply ...')
    subprocess.check_call([sys.executable, '-X', 'utf8', os.path.join(HERE, 'kb_depend_audit.py'), '--apply'])

    # ConnInfo 可能写入任意已挂载库：对本次新增/修改的库全部执行 kbase.merge 落盘到 merged.txt
    # 同时若 kb_depend_audit 在新库写了 ConnInfo，merge 会把 ConnInfo 一并持久化进 merged.txt！
    touched_entries.add(p08_row['id'])
    touched_dirs.add('SandboxDebug_KRS')
    for ent in sorted(touched_entries):
        ok_m, pay_m, err_m = epi.call('kbase.merge', {'entry': ent}, verbose=False)
        assert ok_m, 'kbase.merge entry=%s failed: %s (%s)' % (ent, err_m, pay_m)
    print('[MERGE] Merged %d touched KBs into merged.txt' % len(touched_entries))

    # ── 步骤 D：生成/更新意向性对象手册.md ──
    for dname in sorted(touched_dirs):
        subprocess.check_call([
            sys.executable, '-X', 'utf8',
            os.path.join(HERE, 'krs_manual_gen.py'), '--lib', dname,
        ])
    print('[MANUAL] Updated manuals for %d KBs' % len(touched_dirs))


if __name__ == '__main__':
    if '--apply' in sys.argv:
        apply_live()
    else:
        generate_offline()
