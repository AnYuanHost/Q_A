# -*- coding: utf-8 -*-
"""沙盒调试知识库（P08）：把沙盒调试的全部服务操作封装成可审计的映射集。

为什么需要这个库：审阅结论是——沙盒调试此前**完全绕开知识库**，
14 个 sandbox.* op 全部由 `Service_Base/h.cpp/ServiceDaemon.cpp` 的
`Op == "sandbox.xxx"` 硬编码分支分发，知识库里**零登记**。后果有三个：

  1. **不可审计**："内核调试能做哪些事"只能靠读 C++ 源码回答，
     而 C++ 侧只实现了 11 个 op、前端引用了 14 个，差额无人知道；
  2. **不可替代**：op 分派写死在 daemon 里，没法用方案/脚本去组合；
  3. **不可发现**：子智能体侧只知道 `sandbox.task.post` 一个名字
     （且只出现在注释里），要调试就得先读文档。

本库把「调试任务」本身作为一等对象入库，让调试链可以被声明、被列举、
被审计：

  - **op 目录**：13 个已实现的 sandbox.* op，逐条登记参数、载荷与前置条件；
  - **阶段对象**：装载 → 投递 → 泵进 → 观测 → 收场，五个阶段各自的对象；
  - **故障分层**：L1 映射函数 / L2 脚本绑定 / L3 引擎调度，三层各有判据，
    防止把某一层的症状误记到另一层；
  - **启发性问题**：把"这条链为什么不推进"抛成可追溯的问答流图节点。

依赖：P05（服务知识库：op 分派的实现归属）、
      P07（测试样例知识库：可复现的调试靶子）。

## 与 C++ 的对应关系（审计口径）

| 本库对象       | C++ 实现位置                                      |
|----------------|---------------------------------------------------|
| op:sandbox.*   | ServiceDaemon.cpp `Op == "sandbox.*"` 分支         |
| 映射函数       | ServiceEngine.cpp `ServiceSandbox*Function`        |
| 前端调用方     | 前端网页/app/plugins/sandbox/main.js              |

审计判据：本库登记的 op 名集合必须与 daemon 的 `Op == "sandbox.` 分支
集合**逐条相等**。任何一侧多出条目都说明"能力与声明脱节"。
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

Q_OF_TYPE, Q_STABLE_ID, Q_DISPLAY_ZH, Q_DOC = 786462, 786463, 786464, 786466

P05 = 65623     # 服务知识库
P07 = 66205     # 测试样例知识库
P04 = 66200     # 范式三段论（L1 映射函数的既有被验证对象）

NAME = '沙盒调试知识库'
FOLDER = '..\\..\\KRS\\SandboxDebug_KRS'
OFFSET = 0x550000
PFX = 'p08'


def std(n, zh, doc, t):
    return [
        {'obj': n, 'q': Q_OF_TYPE, 'dataSI': t},
        {'obj': n, 'q': Q_DISPLAY_ZH, 'data': zh},
        {'obj': n, 'q': Q_DOC, 'data': doc},
        {'obj': n, 'q': Q_STABLE_ID, 'data': n},
    ]


def add_type(spec, tid, zh, doc):
    n = '%s:type:%s' % (PFX, tid)
    spec['objects'].append({'id': tid, 'name': n})
    spec['puts'] += std(n, zh, doc, '%s:type:debug-type' % PFX)


def add_qual(spec, qid, zh, doc, typ='debug-type'):
    n = '%s:q:%s' % (PFX, qid)
    spec['objects'].append({'id': qid, 'name': n})
    spec['puts'] += std(n, zh, doc, '%s:type:%s' % (PFX, typ))


def add_obj(spec, oid, typ, zh, doc, extra=()):
    n = '%s:c:%s' % (PFX, oid)
    spec['objects'].append({'id': oid, 'name': n})
    spec['puts'] += std(n, zh, doc, '%s:type:%s' % (PFX, typ))
    for qid, kind, val in extra:
        p = {'obj': n, 'q': '%s:q:%s' % (PFX, qid)}
        if kind == 'ref':
            p['dataSI'] = '%s:c:%s' % (PFX, val)
        elif kind == 'uint':
            p['dataUInt'] = val
        else:
            p['data'] = val
        spec['puts'].append(p)
    return n


TYPES = [
    ('debug-type', '调试类型', '本库所有调试对象的顶层类型。'),
    ('op-type', '调试操作类型', '一个服务操作（sandbox.*）：参数、载荷、前置条件。'),
    ('stage-type', '调试阶段类型', '调试链上的一个阶段：装载/投递/泵进/观测/收场。'),
    ('layer-type', '故障层级类型', '故障归属的层级：映射函数/脚本绑定/引擎调度。'),
    ('chain-type', '调试链类型', '把阶段串起来的一条完整调试流程。'),
    ('issue-type', '启发性问题类型', '把"为什么不推进"抛成可追溯的问答节点。'),
    ('sim-primitive-type', '模拟原语类型', '由专属调试知识库（*_Debug_KRS）提供的确定性可执行模拟原语（*DebugSim），用于在替换解决方案后图中生成确定性输出并记录调用轨迹。'),
    ('replace-sol-type', '替换解决方案类型', '由专属调试知识库提供的子图替换解决方案（*_DbgReplace）：图 1 与父方案 Untractable 启发占位同构匹配，图 2 调用模拟原语完成确定性闭环。'),
    ('decomp-case-type', '父子拆分检验案例类型', '通过子图替换检验父解决方案拆分为子任务过程正确性的声明式检验案例。'),
]

QUALS = [
    ('op-name', '操作名', '服务 op 的完整名称，如 sandbox.task.post。'),
    ('op-params', '参数表', '该 op 接受的 params 字段，逗号分隔，? 结尾表示可选。'),
    ('op-payload', '载荷字段', '成功时 payload 里的字段，逗号分隔。'),
    ('op-pre', '前置条件', '调用前必须成立的条件；不成立时的错误码。'),
    ('op-impl', '实现位置', 'C++ 实现所在的函数或分支，用于审计对照。'),
    ('op-gate', '门控条件', 'op 只在何种 daemon 模式下可用。'),
    ('stage-order', '阶段序号', '该阶段在调试链上的执行次序（0 起）。'),
    ('stage-ops', '阶段内操作', '该阶段用到的 op 序列。'),
    ('stage-pass', '通过判据', '判定该阶段成功的事实判据，不看日志。'),
    ('layer-id', '层级编号', 'L1/L2/L3。'),
    ('layer-symptom', '层级症状', '该层故障的典型外部表现。'),
    ('layer-probe', '层级探针', '区分该层故障的最小验证手段。'),
    ('layer-misjudge', '易误判为', '该层故障最常被误记成哪一层。'),
    ('chain-stages', '链阶段序', '本链包含的阶段对象，用 -> 连接。'),
    ('chain-pass', '链通过判据', '整条链跑通的事实判据。'),
    ('issue-layer', '问题层级', '该问题应按哪一层排查。'),
    ('sim-map-name', '模拟映射名', '专属调试库对应的 C++ 模拟原语符号名（如 CalcDebugSim）。'),
    ('sim-owner-kb', '归属调试库', '提供该模拟原语与替换解决方案集的专属调试知识库目录名。'),
    ('sim-target-kb', '被测本体库', '该专属调试知识库所检验的本体功能知识库。'),
    ('stub-bind-rule', '子图替换绑定规则', '登记与恢复子任务键→替换方案 SLM 路由的协议规则。'),
]

# ── op 目录：与 ServiceDaemon.cpp 的 `Op == "sandbox.*"` 分支逐条对应 ──
# (op 名, zh, doc, params, payload, pre, impl, gate)
OPS = [
    ('status', '沙盒状态', '宿主自检：确认当前 daemon 是沙盒模式、交换目录在哪、引擎是否在跑。',
     '—', 'sandbox,pid,uptimeMs,engine,exchange',
     'daemon 以 --sandbox 启动', 'Op == "sandbox.status"（宿主直组，无映射函数）', '仅沙盒模式'),
    ('run', '整链跑', '不装箱、直接跑一条完整链到收敛：给定档案 SI 或脚本名，驱动 N 轮并返回逐轮快照。',
     'archive? 或 name, rounds?, timeoutMs?', 'code,ticks,timeout,trace,vars,solution',
     '内核已装载；SLM 可物化', 'ServiceSandboxRunFunction（ServiceEngine.cpp）', '仅沙盒模式'),
    ('vars', '变量转储', '按最近一次 run/load 捕获的绑定，重转语境项现值（调试侧栏数据源）。',
     '—', 'vars[name,context,si,size,addr,data]',
     '至少跑过一次 run/load', 'ServiceSandboxVarsFunction（ServiceEngine.cpp）', '仅沙盒模式'),
    ('inspire.start', '启发布防', '装配调试引擎骨架：种下语境、路由表与信号量，供随后 register/post 使用。',
     'attach?', 'code', '内核已装载', 'ServiceSandboxInspireStartFunction（ServiceEngine.cpp）', '仅沙盒模式'),
    ('entry.list', '入口清单', '列出系统调试入口字典（工作坊知识库的同步产物），下拉框以它为准。',
     '—', 'code,items[name,target]', '无', '宿主直读 SvcInspireEntryPairs', '仅沙盒模式'),
    ('task.list', '任务清单', '列出当前允许投递的任务键及其在册状态。',
     '—', 'code,items', '入口字典可读', '宿主 + SvcInspireEntryAllowed', '仅沙盒模式'),
    ('task.register', '任务登记', '把一个脚本/档案登记成可投递的任务键：物化 SLM、写入路由表、种语境与信号量。',
     'name, stem?, archive?', 'code', 'inspire.start 已布防', 'ServiceSandboxTaskRegisterFunction（ServiceEngine.cpp）', '仅沙盒模式'),
    ('task.post', '任务投递', '按任务键抛出 Pending 占位，可带操作数 args 注入首图叶子。',
     'name, count?, dup?, args?', 'code', '任务键已登记', 'ServiceSandboxTaskPostFunction（ServiceEngine.cpp）', '仅沙盒模式'),
    ('load', '装箱调试', '装载一条解决方案到调试引擎（不投递），返回首帧快照。',
     'archive? 或 name', 'code,step,finished,inflight,vars,snap',
     '内核已装载', 'ServiceSandboxLoadFunction（ServiceEngine.cpp）', '仅沙盒模式'),
    ('step', '泵一轮', '驻留引擎泵一轮四相位，推进节点状态并回传活值与流图快照。',
     '—', 'code,step,finished,inflight,vars,snap',
     '已 load 或 task.post', 'ServiceSandboxStepFunction（ServiceEngine.cpp）', '仅沙盒模式'),
    ('exit', '收场', '释放调试引擎与本次会话的语境/信号量，回到未布防状态。',
     '—', 'code', '无', 'ServiceSandboxExitFunction（ServiceEngine.cpp）', '仅沙盒模式'),
    ('loadTask', '装载并投递', '单 op 合并：inspire.start → task.register → task.post → step，一次交换完成装载与首帧。'
     'step=0 时只装配不泵帧——引擎既有缺陷下泵可能很久不收敛，但"装配是否成功"仍可独立判定。',
     'name, stem?, attach?, count?, step?', 'code,name,step[,stepSkipped]',
     '内核已装载', 'Op == "sandbox.loadTask"（宿主顺序调用四个映射函数）', '仅沙盒模式'),
    ('dbg.case', '案例断言跑', '无界面闭环断言与子图替换模拟驱动：一次交换内顺序完成启发布防、子任务替换桩预登记（stubs）、父任务登记、按名参数注入投递（args）、多轮泵进（经原生 SolutionReplace 完成 Untractable 子图替换）、期望槽比对（expect）与替换桩轨迹核验（expectStubs/simTrace），结束自动恢复路由隔离。',
     'name, stem?, rounds?, attach?, stopOnExpect?, args?, expect?, stubs?, expectStubs?',
     'passed,failed,stubPassed,stubFailed,rounds,finished,expectSeen,ok,reports,stubReports,simTrace',
     '内核已装载', 'Op == "sandbox.dbg.case"（ServiceDaemon.cpp 宿主闭环驱动）', '仅沙盒模式'),
    ('branch.register', '分支筛选登记', '在沙盒调试引擎中动态登记自定义分支筛选器绑定（目标启发问题键 -> 筛选任务键 -> 筛选方案脚本）。',
     'questionKey, filterKey, filterStem?',
     'code',
     'inspire.start 已布防', 'Op == "sandbox.branch.register"（ServiceDaemon.cpp / ServiceEngine.cpp）', '仅沙盒模式'),
    ('branch.clear', '分支筛选清空', '清空沙盒调试会话动态追加的自定义分支筛选器规则（或按问题键定向清除）。',
     'questionKey?',
     'code',
     '无', 'Op == "sandbox.branch.clear"（ServiceDaemon.cpp / ServiceEngine.cpp）', '仅沙盒模式'),
]

# ── 五个阶段 ──
# (id, zh, doc, order, ops, pass)
STAGES = [
    ('stage-status', '自检阶段',
     '确认对面是沙盒 daemon 而不是主内核：两者共用同一套 op 名，误连会把调试写进正式库。',
     0, 'sandbox.status', 'payload.sandbox == true 且 exchange 指向沙盒目录'),
    ('stage-arm', '布防阶段',
     '装配调试引擎骨架（语境 + 路由表 + 信号量）。没有它，后面的 register 无处落脚。',
     1, 'sandbox.inspire.start', 'code == 1，且随后 task.list 可读'),
    ('stage-stub', '替换布桩阶段',
     '在被测父方案登记前，把父方案后图中的 Untractable 子任务键原地绑定至 *_Debug_KRS 提供的替换解决方案（*_DbgReplace），使后续捕获构建经 SolutionReplace 走模拟子图。',
     2, 'sandbox.task.register(name=ChildKey, stem=*_DbgReplace) 或 dbg.case.stubs',
     'DbgRoutes 中对应子任务键指向替换方案 SLM，且案例结束自动恢复原路由隔离'),
    ('stage-register', '登记阶段',
     '把待调脚本变成可投递的任务键。此阶段失败会导致 post 找不到键。',
     3, 'sandbox.task.register 或 (loadTask 内部)', 'code == 1，且 task.list 里出现该键'),
    ('stage-post', '投递阶段',
     '按任务键抛出 Pending 占位。args 在这里注入首图叶子操作数。',
     4, 'sandbox.task.post 或 (loadTask 内部)', 'code == 1，且首帧 snap 里出现挂起节点'),
    ('stage-pump', '泵进阶段',
     '反复 step 推进四相位，直到 finished。这是唯一会真正改变节点状态的阶段。',
     5, 'sandbox.step × N', 'snap.finished == true；或 inflight 归零后仍不 finished（=卡死）'),
    ('stage-observe', '观测阶段',
     '取活值与流图，判断"值对不对"和"链有没有按预期生长"。',
     6, 'sandbox.vars + inspect.flow', 'vars 里目标槽值等于期望；flow 里出现预期的子节点'),
    ('stage-exit', '收场阶段',
     '释放调试引擎。不做会留下孤儿引擎，下一条链会挂到上一个会话的地址空间上。',
     7, 'sandbox.exit', 'code == 1，且随后 status 显示 engine=false'),
]

# ── 故障三层 ──
LAYERS = [
    ('layer-l1', 'L1 映射函数',
     'C++ 映射函数自身的行为：参数绑定、槽位所有权、返回值形状。'
     '这一层的问题**必须优先用 C++ 测试验证**，不能拿脚本现象去猜。',
     'L1', 'op 返回 ok=true 但载荷字段缺失/类型错；或 SEH 崩溃',
     '直接写 C++ 测试调该映射函数（如 Bootstrap_Base.exe filter），不经脚本与引擎',
     '误记成"脚本写错了"或"引擎没调度"'),
    ('layer-l2', 'L2 脚本绑定',
     '`.lan`/`.pi` 的绑定：参数名、Login/Common 语境归属、共享槽所有权。'
     '这一层错的表现是"值进不去/出不来"，而映射函数本身是对的。',
     'L2', 'op 成功但语境项为空；或节点停在待前驱',
     'ws.sol.compile 编译通过后，用最小脚本只做一次 put/get 验证绑定',
     '误记成"映射函数坏了"'),
    ('layer-l3', 'L3 引擎调度',
     '引擎的派发、状态转换、语境生命周期：节点是否被派发、状态是否推进、'
     '交换协议是否完成。这一层的证据来自 step 快照与机件图，不是来自编译。',
     'L3', 'step 返回但 finished 恒 false；或 inflight 长期不归零',
     'step 快照的 snapshot 逐轮对比：节点地址/状态/轮次有没有变化',
     '误记成"脚本没写对"（于是反复改脚本，问题不变）'),
]

CHAINS = [
    ('chain-script', '脚本调试链', '把一段 .lan/.pi 装进沙盒并泵到收敛，用于验证脚本本身。',
     'stage-status -> stage-arm -> stage-register -> stage-pump -> stage-observe -> stage-exit',
     '目标槽 vars 值等于期望，且 finished == true'),
    ('chain-task', '任务调试链', '从系统调试入口抛一个任务键，观察它启发出的子链是否生长。',
     'stage-status -> stage-arm -> stage-register -> stage-post -> stage-pump -> stage-observe -> stage-exit',
     'flow 里出现该键对应的子节点，且其状态从挂起转为已落定'),
    ('chain-run', '整链调试链', '不装箱，直接跑一条完整链到收敛，用于回归既有链路。',
     'stage-status -> sandbox.run -> stage-observe -> stage-exit',
     'code == 1（收敛）且 trace 逐轮 ticks 递增'),
    ('chain-stub-decomp', '子图替换父子拆分检验链',
     '由专属调试知识库（*_Debug_KRS）提供模拟原语与替换解决方案（*_DbgReplace），交由本调试库在沙盒中通过 SolutionReplace 子图替换驱动父方案完整执行，检验父→子任务分解、参数绑定与后续汇聚逻辑。',
     'stage-status -> stage-arm -> stage-stub -> stage-register -> stage-post -> stage-pump -> stage-observe -> stage-exit',
     'failed == 0（父方案输出槽全部命中期望）且 stubFailed == 0（全部被拆分启发性子任务均经子图替换命中模拟原语）'),
]

SIM_PRIMITIVES = [
    ('sim-calc', '计算调试模拟原语', 'CalcDebugSim', 'Calc_Debug_KRS', 'Calc_KRS / Calc_Service_KRS'),
    ('sim-math', '数学调试模拟原语', 'MathDebugSim', 'Math_Debug_KRS', 'Math_KRS / MathInit_KRS'),
    ('sim-logic', '三段论调试模拟原语', 'LogicDebugSim', 'LogicSyllogism_Debug_KRS', 'Logic_Syllogism_KRS'),
    ('sim-paradigm', '管理范式调试模拟原语', 'ParadigmDebugSim', 'Paradigm_Debug_KRS', 'Paradigm_Core..View_KRS / CaseFixture_KRS'),
    ('sim-subagent', '子智能体调试模拟原语', 'SubAgentDebugSim', 'SubAgent_Debug_KRS', 'SubAgent_KRS'),
    ('sim-imgui', 'ImGui调试模拟原语', 'ImGuiDebugSim', 'ImGui_Debug_KRS', 'ImGuiCore_KRS / ImGuiWidget_KRS / ImGuiTheme_KRS'),
    ('sim-monitor', '监控调试模拟原语', 'MonitorDebugSim', 'Monitor_Debug_KRS', 'Monitor_KRS'),
    ('sim-uiframe', '界面框架调试模拟原语', 'UiFrameDebugSim', 'UiFrame_Debug_KRS', 'UiFrame_KRS / UiRender_KRS'),
    ('sim-context', '语境调试模拟原语', 'ContextDebugSim', 'Context_Debug_KRS', 'Context_KRS'),
    ('sim-filter', '筛选调试模拟原语', 'FilterDebugSim', 'Filter_Debug_KRS', 'Filter_KRS'),
    ('sim-assist', '辅助库调试模拟原语', 'AssistDebugSim', 'Assist_Debug_KRS', 'Assist_KRS'),
    ('sim-workshop', '工作坊调试模拟原语', 'WorkshopDebugSim', 'Workshop_Debug_KRS', 'Workshop_KRS'),
    ('sim-service', '服务调试模拟原语', 'ServiceDebugSim', 'Service_Debug_KRS', 'Service_KRS'),
    ('sim-zeropolling', '零轮询调试模拟原语', 'ZeroPollingDebugSim', 'ZeroPolling_Debug_KRS', 'ZeroPollingRun_KRS'),
    ('sim-qfm', '流图维护调试模拟原语', 'QfmDebugSim', 'QuestionFlowMaintain_Debug_KRS', 'QuestionFlowMaintain_KRS'),
    ('sim-constant', '常量调试模拟原语', 'ConstantDebugSim', 'Constant_Debug_KRS', 'Constant_KRS'),
    ('sim-category', '范畴服务调试模拟原语', 'CategoryDebugSim', 'CategoryService_Debug_KRS', 'CategoryService_KRS'),
    ('sim-kbentry', '条目维护调试模拟原语', 'KBEntryDebugSim', 'KBEntry_Debug_KRS', 'KBEntry_KRS'),
    ('sim-kbloadflow', '加载流程调试模拟原语', 'KBLoadFlowDebugSim', 'KBLoadFlow_Debug_KRS', 'KBLoadFlow_KRS'),
    ('sim-kbdepend', '依赖分析调试模拟原语', 'KBDependDebugSim', 'KBDepend_Debug_KRS', 'KBDepend_KRS'),
    ('sim-kbcomm', '通信协议调试模拟原语', 'KBCommDebugSim', 'KBComm_Debug_KRS', 'KBComm_KRS'),
    ('sim-kbsync', '本地化同步调试模拟原语', 'KBSyncDebugSim', 'KBSync_Debug_KRS', 'KBSync_KRS'),
    ('sim-kbversion', '版本控制调试模拟原语', 'KBVersionDebugSim', 'KBVersion_Debug_KRS', 'KBVersion_KRS'),
    ('sim-kbpublish', '知识库发布调试模拟原语', 'KBPublishDebugSim', 'KBPublish_Debug_KRS', 'KBPublish_KRS'),
    ('sim-kbunloadflow', '卸载流程调试模拟原语', 'KBUnloadFlowDebugSim', 'KBUnloadFlow_Debug_KRS', 'KBUnloadFlow_KRS'),
]

ISSUES = [
    ('issue-op-missing', '操作为什么直接报 unknown_op',
     '按 op 名逐条核对：daemon 的 `Op == "sandbox.*"` 分支集合 vs 前端 main.js 里的调用集合。'
     '两侧不等就是能力与声明脱节。',
     'layer-l2'),
    ('issue-no-progress', '为什么 step 跑了但链不推进',
     '先看 inflight：非 0 说明卡在派发（L3）；为 0 而不 finished 说明没有节点可派发（可能 L2 绑定或 L3 空域）。',
     'layer-l3'),
    ('issue-slot-empty', '为什么语境项取到空值',
     '先用 C++ 测试证明映射函数本身正确，再查 .pi 的 Login/Common 归属与共享槽所有权。',
     'layer-l2'),
    ('issue-map-crash', '为什么调用映射函数会崩',
     '这是 L1 独占的判据：脱离引擎、脱离脚本，用最小 C++ 用例复现。',
     'layer-l1'),
]


def build():
    spec = {
        'lib': {'name': NAME, 'folder': FOLDER, 'offset': OFFSET,
                'depends': [P05, P07, P04]},
        'objects': [],
        'puts': [],
    }
    for tid, zh, doc in TYPES:
        add_type(spec, tid, zh, doc)
    for qid, zh, doc in QUALS:
        add_qual(spec, qid, zh, doc)

    # op 目录
    for op, zh, doc, params, payload, pre, impl, gate in OPS:
        add_obj(spec, 'op-%s' % op, 'op-type', zh, doc, [
            ('op-name', 'str', 'sandbox.' + op),
            ('op-params', 'str', params),
            ('op-payload', 'str', payload),
            ('op-pre', 'str', pre),
            ('op-impl', 'str', impl),
            ('op-gate', 'str', gate),
        ])

    # 阶段
    for sid, zh, doc, order, ops, ps in STAGES:
        add_obj(spec, sid, 'stage-type', zh, doc, [
            ('stage-order', 'uint', order),
            ('stage-ops', 'str', ops),
            ('stage-pass', 'str', ps),
        ])

    # 故障层
    for lid, zh, doc, code, symptom, probe, misjudge in LAYERS:
        add_obj(spec, lid, 'layer-type', zh, doc, [
            ('layer-id', 'str', code),
            ('layer-symptom', 'str', symptom),
            ('layer-probe', 'str', probe),
            ('layer-misjudge', 'str', misjudge),
        ])

    # 调试链
    for cid, zh, doc, stages, ps in CHAINS:
        add_obj(spec, cid, 'chain-type', zh, doc, [
            ('chain-stages', 'str', stages),
            ('chain-pass', 'str', ps),
        ])

    # 启发性问题
    for iid, zh, doc, layer in ISSUES:
        add_obj(spec, iid, 'issue-type', zh, doc, [
            ('issue-layer', 'ref', layer),
        ])

    # 专属调试库子图替换模拟原语登记表
    for sid, zh, map_nm, owner_kb, target_kb in SIM_PRIMITIVES:
        add_obj(spec, sid, 'sim-primitive-type', zh,
                '%s 提供的子图替换模拟原语 %s，用于对 %s 抛出的启发性子任务执行确定性子图替换模拟并记录命中轨迹。'
                % (owner_kb, map_nm, target_kb), [
                    ('sim-map-name', 'str', map_nm),
                    ('sim-owner-kb', 'str', owner_kb),
                    ('sim-target-kb', 'str', target_kb),
                    ('stub-bind-rule', 'str', 'Name=ChildTaskKey -> Stem=%s/solutions/<ChildTaskKey>_DbgReplace' % owner_kb),
                ])

    return spec


def main():
    out = os.path.join(HERE, 'sandbox_debug_kb.spec.json')
    spec = build()
    json.dump(spec, open(out, 'w', encoding='utf-8'),
              ensure_ascii=False, indent=1)
    nobj = len(spec['objects'])
    nput = len(spec['puts'])
    print('spec=%s objects=%d puts=%d' % (out, nobj, nput))
    print('ops=%d stages=%d layers=%d chains=%d issues=%d'
          % (len(OPS), len(STAGES), len(LAYERS), len(CHAINS), len(ISSUES)))
    if '-w' in sys.argv or '--write' in sys.argv:
        import epi_lib
        epi_lib.run(out)


if __name__ == '__main__':
    main()