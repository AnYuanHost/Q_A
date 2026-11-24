# -*- coding: utf-8 -*-
"""问答流图维护知识库（Q01）spec 生成器。

知识库职责：给出"安全维护零轮询机内问答流图"的方法与判据——
何时可以缩容、哪些流程必须悬停、加锁顺序、以及"一条语句完成"的硬约束。

用法：
  python -X utf8 tools/qfm_kb_gen.py            # 产出 spec JSON
  python -X utf8 tools/qfm_kb_build.py          # 建库并回读 entry/context
"""
import json, os

sys_path = os.path.dirname(os.path.abspath(__file__))
import sys
sys.path.insert(0, sys_path)
from paradigm_kb_gen import (new_spec, add_type, add_qual, add_obj,
                             add_contract, write_spec, EPI_SCHEMA_ENTRY)

HERE = os.path.dirname(os.path.abspath(__file__))

Q01_TYPES = [
    ('method-type', '维护方法类型', '问答流图维护动作的元类型：回收、压实、地址安全约定。'),
    ('quality-type', '质性类型', '以本库模式登记的质性对象所归属的类型。'),
    ('contract-type', '方法解法契约类型', '方法解法契约对象的类型（对应 Epi_Schema 786451）。'),
    ('gate-type', '闸门类型', '维护期间需要悬停的流程闸门：后推、自举构建。'),
]

Q01_QUALS = [
    ('gate-kind', '闸门对象', '该闸门悬停的是哪个流程（后推 / 自举构建）。'),
    ('gate-reason', '悬停理由', '为什么该流程必须悬停：它按问答流图地址工作。'),
    ('gate-window', '悬停窗口', '闸门从哪条语句开始、到哪条语句结束（必须同一语句）。'),
    ('addr-safe', '地址无关性', '该流程不使用问答流图地址（传节点引用），因此无需悬停。'),
    ('trigger', '触发条件', '判定应当维护的前置条件。'),
    ('step-order', '步骤序号', '维护流程内部的执行序位。'),
    ('step-uses', '步骤使用映射', '该步骤调用的映射名。'),
    ('invariant', '不变式', '维护过程中必须恒成立的约束。'),
    ('contract-io', '接口约定', '方法解法契约的输入输出编码。'),
    ('note', '注释', '补充说明。'),
    ('example', '例', '实测样例与指纹。'),
]

Q01_OBJECTS = [
    ('m-qfm-reclaim', 'method-type', '回收已完成节点',
     '删除问答流图中已落定（Processed/Success）且不再被引用的节点；'
     '删除后槽位置空并累加 QFM_LazyNumber，是压实的输入。'),
    ('m-qfm-compact', 'method-type', '压实问答流图地址空间',
     '调 DefragmentQuestionFlowMap：把高地址的活节点搬到低地址空槽并截断 QFM_End。'
     '实测 [DFG] lazy=16 end=58->42 / [QFM] maintain end=26->19 reclaimed=7。'),
    ('m-qfm-addr-safety', 'method-type', '地址安全约定',
     '需要地址的流程才受压实影响：后推（按地址追写链指针）、自举构建'
     '（投入新解法立刻改写地址空间）。零轮询机的分配与执行传节点引用，'
     '不使用问答流图地址，因此无需悬停。'),
    ('g-pushback', 'gate-type', '后推闸门',
     '主流程的后推相位（KRSPollingDrivenZeroPushBack）在压实期间短路：'
     '它按地址改写 Next/Last 链指针，地址一变就会把链追到错误位置。'),
    ('g-bootstrap', 'gate-type', '自举构建闸门',
     'BootstrapBuildKeyedSolution / BootstrapConstructSolution 在压实期间入口返回：'
     '新解法会新建节点并扩 End，等于在搬动过程中改写地址空间。'),
    ('g-window', 'gate-type', '同一语句窗口',
     '加锁、压实、解锁必须发生在一条解决语言语句（一次 Map 调用）内。'
     '若跨语句，禁用后推后主流程再也推不动下一个问题，维护完成后无法恢复。'),
    ('t-trigger', 'method-type', '维护触发条件',
     '无在飞 PD（QuestionFlowExecInFlight==0）+ 空洞数 QFM_LazyNumber>=16 + '
     'QFM_End>=48 + 业务图静默（Tractable/Pending/Untractable 三链全空，'
     '即已注册的解决方案全部替换完）。'),
    ('t-unlock', 'method-type', '维护后恢复',
     '压实完成即在同一条语句内解除两道闸门并释放问答流图；'
     '此后智能体恢复产生新解决方案、继续执行任务。'),
]

Q01_STEPS = [
    ('step-halt', '悬停后推与构建', 'ServiceQuestionFlowMaintain'),
    ('step-lock', '持 QFM 互斥锁', 'QuestionFlowMapMutex（原语内部 recursive_mutex）'),
    ('step-compact', '压实地址空间', 'DefragmentQuestionFlowMap'),
    ('step-resume', '解除闸门并归还流图', 'ServiceQuestionFlowMaintain'),
]


def build_q01():
    spec = new_spec('问答流图维护知识库', '..\\..\\KRS\\QuestionFlowMaintain_KRS',
                    0x410000, [EPI_SCHEMA_ENTRY])
    pfx = 'q01'
    for tid, zh, doc in Q01_TYPES:
        add_type(spec, pfx, tid, zh, doc, 'method-type')
    for qid, zh, doc in Q01_QUALS:
        add_qual(spec, pfx, qid, zh, doc)
    for oid, typ, zh, doc in Q01_OBJECTS:
        add_obj(spec, pfx, oid, typ, zh, doc)
    for oid, zh, doc in Q01_STEPS:
        add_obj(spec, pfx, oid, 'method-type', zh, doc)

    # 闸门关系
    add_obj(spec, pfx, 'r-gate-pushback', 'gate-type', '后推闸门登记',
            '后推按地址工作，压实期间必须悬停。',
            [('gate-kind', 'str', 'pushback'),
             ('gate-reason', 'str', '按地址追写 Next/Last 链指针'),
             ('gate-window', 'str', '同一语句：gPDZPushBackSuspend 置位→压实→复位')])
    add_obj(spec, pfx, 'r-gate-bootstrap', 'gate-type', '自举构建闸门登记',
            '构建会投入新解法并改写地址空间，压实期间必须阻断。',
            [('gate-kind', 'str', 'bootstrap'),
             ('gate-reason', 'str', '新建节点/扩 End，等于在搬动中改写地址'),
             ('gate-window', 'str', '同一语句：gBootstrapBuildBlock 置位→压实→复位')])
    add_obj(spec, pfx, 'r-polling-safe', 'method-type', '轮询机地址无关性登记',
            '分配与执行不改问答流图地址，传节点引用即可安全并行。',
            [('addr-safe', 'str', 'true'),
             ('note', 'str', '轮询机 AllotPD/PDMain 均以节点引用工作')])
    add_obj(spec, pfx, 'r-invariant-window', 'method-type', '同一语句不变式',
            '加锁/压实/解锁三段不得跨语句。',
            [('invariant', 'str', '同一条解决语言语句内完成'),
             ('note', 'str', '否则禁用后推后无法恢复，主流程永久停摆')])

    add_contract(spec, pfx, 'c-maintain', '维护原语契约',
                 'ServiceQuestionFlowMaintain( ) → Order{did,endBefore,endAfter,reclaimed,lazy}',
                 '一条语句内完成悬停→压实→恢复；返回是否压实与前后 End。')
    add_obj(spec, pfx, 'ex-maintain', 'method-type', '例：维护指纹',
            '实测 [QFM] maintain did=1 end=22->17 reclaimed=5 lazy=5。',
            [('example', 'str', '[QFM] maintain did=1 end=26->19 reclaimed=7 lazy=7')])
    return spec


def main():
    write_spec('qfm_q01_spec.json', build_q01())


if __name__ == '__main__':
    main()