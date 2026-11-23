# -*- coding: utf-8 -*-
"""范式结论知识库（P05）：管理「结论的合法性」与依据链追踪。

知识范畴划分（范式生态四层）：

  ① 范式层      P01 范式本体 / P02 范式登记 / P03 范式调度
                回答：范式是什么、有哪些、怎么跑与怎么记轨迹
  ② 领域范式层  P04 范式三段论（案例）……后续各领域照此包装
                回答：某个领域的方法如何以范式身份被执行
  ③ 结论层      P05 范式结论（本库）
                回答：结论是什么、合法性从哪来、怎么传递给下游、怎么追踪
  ④ 任务层      外部方案/用例：消费结论并回读其合法性（不在本库）

为什么单独成层：**合法性的来源与推理的实现是两件事**。三段论库负责"这个式子有效
吗"（warrant 合法）；范式层负责"这条推理跑沒跑通"（执行轨迹）；结论层负责
"这条结论能不能被当成知识用"（前提合法 ∧ warrant 合法 ∧ 传递成立 ⇒ 结论合法）。
三者混在一个库里，任何一层演进都会牵动另外两层。

依赖：P05 → P01（范式本体：结论是范式产出）、P03（调度：轨迹）、
              Epi_Justification 65961（证成：结论合法性的上位概念）。

用法：
  python -X utf8 tools/paradigm_conclusion_gen.py            # 产出 spec
  python -X utf8 tools/epi_lib.py tools/paradigm_p05_spec.json
"""
import io, json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
Q_OF_TYPE, Q_STABLE_ID, Q_DISPLAY_ZH, Q_DOC = 786462, 786463, 786464, 786466

EPI = 65791
P01, P03 = 66197, 66199
EPI_JUSTIFICATION = 65961
OFFSET = 0x420000
NAME = '范式结论知识库'
FOLDER = '..\\..\\KRS\\Paradigm_Conclusion_KRS'


def std(name, zh, doc, t):
    return [
        {'obj': name, 'q': Q_OF_TYPE, 'dataSI': t},
        {'obj': name, 'q': Q_DISPLAY_ZH, 'data': zh},
        {'obj': name, 'q': Q_DOC, 'data': doc},
        {'obj': name, 'q': Q_STABLE_ID, 'data': name},
    ]


def obj(spec, pfx, oid, typ, zh, doc, extra=()):
    n = '%s:c:%s' % (pfx, oid)
    spec['objects'].append({'id': oid, 'name': n})
    spec['puts'] += std(n, zh, doc, '%s:type:%s' % (pfx, typ))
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


TYPES = [
    ('conclusion-type', '结论类型', '结论记录、前提项、推理依据（warrant）的元类型。'),
    ('criterion-type', '合法性判据类型', '结论合法性判据 L1–L4，每位一个位权。'),
    ('state-type', '结论状态类型', '结论的生命周期状态：断言/推出/证实/被驳。'),
    ('trace-type', '追踪类型', '结论依据链的追踪对象与流程。'),
    ('schema-type', '传递范式类型', '合法性传递范式（前提合法 ∧ warrant 合法 ⇒ 结论合法）。'),
    ('quality-type', '质性类型', '以本库模式登记的质性对象所归属的类型。'),
    ('contract-type', '方法解法契约类型', '结论层对外接口契约。'),
]

QUALS = [
    ('claim', '结论内容', '被断定的命题（编码或引用）。'),
    ('has-premise', '前提为', '支撑该结论的前提项。'),
    ('has-warrant', '依据为', '该结论所依据的推理规则/范式（跨库引用三段论有效式）。'),
    ('legality-mask', '合法性掩码', '按 L1–L4 位权累加的违规掩码，0=合法。'),
    ('legality-state', '结论状态', '0 断言 / 1 推出 / 2 证实 / 3 被驳。'),
    ('derived-from', '由之推出', '结论由哪条推理实例推出（实例键）。'),
    ('transmits-to', '传递到', '合法性能否以及如何传给下游结论。'),
    ('judged-by', '据以判定', '判定所依据的判据对象。'),
    ('trace-of', '追踪属于', '依据链追踪记录所属结论。'),
    ('chain-index', '链序号', '依据链中该跳的序号。'),
    ('bit-weight', '位权', '判据位在掩码中的权值。'),
    ('transition-to', '可迁移到', '状态允许迁移到的目标状态。'),
    ('contract-io', '接口约定', '契约的输入输出编码。'),
    ('example', '例', '典型实例。'),
    ('note', '注释', '补充说明。'),
]

CRITERIA = [
    ('legality-l1', 'L1 前提有据', '每条前提都必须是"已登记且状态≥推出"的结论或显式假设。',
     '违规即结论建立在无依据的前提上（循环论证/悬空前提）。', 1),
    ('legality-l2', 'L2 warrant 合法', '推理依据必须指向一条合法规则或有效范式（跨库引用）。',
     '违规即"依据本身不成立"（无效式、被驳范式）。', 2),
    ('legality-l3', 'L3 传递成立', '依据所声明的传递范式必须覆盖本例的输入形状（前提数/结构）。',
     '违规即形式不匹配（如把三段论套到两前提以外的形状）。', 4),
    ('legality-l4', 'L4 无冲突', '同一结论不得同时存在"证实"与"被驳"两条记录。',
     '违规即知识库自相矛盾，必须先消解再使用。', 8),
]

STATES = [
    ('state-asserted', '状态·断言', '有人提出，尚未给出依据；不参与下游引用。', 0),
    ('state-derived', '状态·推出', '有依据链（前提+warrant+传递）但尚未独立复核。', 1),
    ('state-verified', '状态·证实', '依据链完整且通过复核，可被下游当作知识使用。', 2),
    ('state-refuted', '状态·被驳', '存在反例或被推翻；保留记录，不再传递。', 3),
]

BODY = [
    ('conclusion-record', 'conclusion-type', '结论记录',
     '一条结论的完整记录：{内容, 前提集, warrant, 传递范式, 掩码, 状态, 实例键}。'
     '记录只追加不覆盖，状态变更另立记录，便于回放。', ()),
    ('premise-item', 'conclusion-type', '前提项',
     '结论的一条前提：指向另一条结论（或显式假设），并标注该前提当前状态。', ()),
    ('warrant', 'conclusion-type', '推理依据',
     '结论所依据的推理规则或范式；必须跨库指向具体对象（如三段论有效式 AAA-1）。', ()),
    ('transmission-schema', 'schema-type', '合法性传递范式',
     '若 前提全部合法 ∧ warrant 合法 ∧ 传递成立，则结论合法（状态可进"推出"）。'
     '这是"前提合法性传递到结论"的显式契约，不允许隐式假定。', ()),
    ('transmission-failure', 'schema-type', '传递失败情形',
     '无效式 / 中项不周延 / 前提含未证实项 / 形状不匹配 —— 结论**不得**继承合法性，'
     '只能停在"断言"或被驳。', ()),
    ('trace-link', 'trace-type', '依据链追踪记录',
     '一跳到一跳地记录：结论 ← 前提/依据/warrant；序号单调，允许按实例键回放。', ()),
    ('trace-procedure', 'trace-type', '追踪流程',
     '按实例键取全部 link → 按 chain-index 升序 → 逐跳核对状态与掩码 → 产出"为何合法/为何不合法"。', ()),
    ('trace-query', 'trace-type', '追踪查询',
     '给定结论键 → 返回依据链与每跳状态；缺链则明确报"无依据"。', ()),
    ('state-transition-table', 'state-type', '状态迁移表',
     '断言→推出→证实；断言|推出→被驳；被驳→（仅新实例重开）。禁止 证实→推出 回退。', ()),
    ('case-barbara', 'conclusion-type', '案例·Barbara 的结论合法性',
     '前提1 全称肯定合法 + 前提2 全称肯定合法 + warrant AAA-1 有效 + 形状匹配 → '
     '结论"所有 S 是 P"合法（Mask=0，状态=推出）。', ()),
    ('case-aaa2-failure', 'conclusion-type', '案例·AAA-2 的传递失败',
     'warrant AAA-2 无效（中项不周延）→ L2 违规（Mask=2）→ 结论不得继承合法性，停在断言。', ()),
]


def build():
    pfx = 'p05'
    spec = {'lib': {'name': NAME, 'folder': FOLDER, 'offset': OFFSET,
                    'depends': [EPI, P01, P03, EPI_JUSTIFICATION]},
            'objects': [], 'puts': []}
    for tid, zh, doc in TYPES:
        n = '%s:type:%s' % (pfx, tid)
        spec['objects'].append({'id': tid, 'name': n})
        spec['puts'] += std(n, zh, doc, '%s:type:conclusion-type' % pfx)
    for qid, zh, doc in QUALS:
        n = '%s:q:%s' % (pfx, qid)
        spec['objects'].append({'id': qid, 'name': n})
        spec['puts'] += std(n, zh, doc, '%s:type:quality-type' % pfx)

    for oid, zh, doc, _why, w in CRITERIA:
        obj(spec, pfx, oid, 'criterion-type', zh, doc,
            [('bit-weight', 'uint', w),
             ('note', 'str', '位权 %d；与 ParadigmConclusionLegality 的输入位一一对应' % w)])
    for oid, zh, doc, v in STATES:
        obj(spec, pfx, oid, 'state-type', zh, doc, [('legality-state', 'uint', v)])
    for oid, typ, zh, doc, extra in BODY:
        obj(spec, pfx, oid, typ, zh, doc, extra)

    # 三个契约：判定 / 推出 / 追踪
    obj(spec, pfx, 'contract-conclusion-legality', 'contract-type', '合法性判定契约',
        'ParadigmConclusionLegality {L1,L2,L3,L4} → {Mask, Legal}；Mask=Σ位权，Legal=(Mask==0)。',
        [('contract-io', 'str', 'ParadigmConclusionLegality {L1..L4} -> {Mask,Legal}')])
    obj(spec, pfx, 'contract-conclusion-derive', 'contract-type', '结论推出契约',
        'ParadigmConclusionDerive {PremiseLegal, PremiseTotal, RuleValid} → {Derivable}；'
        'Derivable = (PremiseLegal ≥ PremiseTotal) ∧ (PremiseLegal ≤ PremiseTotal) ∧ RuleValid；'
        '调用方按 Derivable 映射状态（1→推出，0→停留断言）。',
        [('contract-io', 'str', 'ParadigmConclusionDerive {P,T,R} -> {Derivable}')])
    obj(spec, pfx, 'contract-conclusion-trace', 'contract-type', '结论追踪契约',
        'ParadigmConclusionTrace {ChainCount} → {ChainCount2}；按实例键追加一跳并返回链长。',
        [('contract-io', 'str', 'ParadigmConclusionTrace {N} -> {N+1}')])
    return spec


def main():
    spec = build()
    p = os.path.join(HERE, 'paradigm_p05_spec.json')
    json.dump(spec, open(p, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
    print('%s objects=%d puts=%d lib=%s offset=0x%06X depends=%s'
          % (os.path.basename(p), len(spec['objects']), len(spec['puts']),
             NAME, OFFSET, spec['lib']['depends']))


if __name__ == '__main__':
    main()