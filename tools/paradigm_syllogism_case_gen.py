# -*- coding: utf-8 -*-
"""范式三段论案例知识库（P06）：三段论范式案例的生成与检验。

为什么要这个库：前面几轮卡在"数值级执行无法断言"——沙盒 op 不绑定参数，
按归档 SI 跑时输入是未绑定的 SuperIndex 参数。**换一个思路**：把"喂输入 + 比对
期望"这件事也做成库内方案，于是外部只需要读一个 `Match`/`Pass` 槽就能判断
整条范式链（P04 → P05）算得对不对，闭环不再依赖外部参数绑定。

编码方案（与三段论库一致）：
  MoodCode = C1*16 + C2*4 + C3，A/E/I/O = 0/1/2/3
  Index    = (Figure-1)*64 + MoodCode        → 0..255 覆盖 4 格 × 64 式
  Figure   = Index/64 + 1 ；MoodCode = Index%64

依赖：P06 → P04（范式三段论：被检验的范式）、P05（结论层：合法性记录）、
              P01（范式本体）、P02（范式登记）。
"""
import io, json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
Q_OF_TYPE, Q_STABLE_ID, Q_DISPLAY_ZH, Q_DOC = 786462, 786463, 786464, 786466
EPI = 65791
P01, P02, P04, P05 = 66197, 66198, 66200, 66201
OFFSET = 0x430000
NAME = '范式三段论案例知识库'
FOLDER = '..\\..\\KRS\\Paradigm_SyllogismCase_KRS'


def std(n, zh, doc, t):
    return [
        {'obj': n, 'q': Q_OF_TYPE, 'dataSI': t},
        {'obj': n, 'q': Q_DISPLAY_ZH, 'data': zh},
        {'obj': n, 'q': Q_DOC, 'data': doc},
        {'obj': n, 'q': Q_STABLE_ID, 'data': n},
    ]


def obj(spec, pfx, oid, typ, zh, doc, extra=()):
    n = '%s:c:%s' % (pfx, oid)
    spec['objects'].append({'id': oid, 'name': n})
    spec['puts'] += std(n, zh, doc, '%s:type:%s' % (pfx, typ))
    for qid, kind, val in extra:
        p = {'obj': n, 'q': '%s:q:%s' % (pfx, qid)}
        if kind == 'ref':
            p['dataSI'] = '%s:c:%s' % (pfx, val)
        elif kind == 'uint':
            p['dataUInt'] = val
        else:
            p['data'] = val
        spec['puts'].append(p)


TYPES = [
    ('case-type', '案例类型', '一条案例：编码、期望判定与来源。'),
    ('encoding-type', '编码类型', '案例编码方案（Index/MoodCode/Figure 的换算）。'),
    ('generator-type', '生成类型', '由 Index 生成 (MoodCode, FigureCode) 的生成器。'),
    ('checker-type', '检验类型', '把实际判定与期望判定比对并给结论的检验器。'),
    ('criterion-type', '判据类型', '检验判据 G1–G4（位权 1/2/4/8）。'),
    ('contract-type', '契约类型', '案例库对外接口契约。'),
    ('quality-type', '质性类型', '以本库模式登记的质性对象所归属的类型。'),
]

QUALS = [
    ('case-index', '案例序号', 'Index = (Figure-1)*64 + MoodCode。'),
    ('mood-code', '式编码', 'MoodCode = C1*16 + C2*4 + C3（A/E/I/O=0/1/2/3）。'),
    ('figure-code', '格编码', 'FigureCode = 1..4。'),
    ('expected-verdict', '期望判定', '该案例应当得到的 RuleValid（1 有效 / 0 无效）。'),
    ('actual-verdict', '实际判定', '范式链实际算出的 RuleValid。'),
    ('match-result', '比对结果', '期望与实际是否一致（1/0）。'),
    ('check-count', '检验数', '本次检验覆盖的案例条数。'),
    ('pass-count', '通过数', '比对一致的条数。'),
    ('bit-weight', '位权', '判据位的权值。'),
    ('contract-io', '接口约定', '契约输入输出编码。'),
    ('note', '注释', '补充说明。'),
    ('example', '例', '典型实例。'),
]

CRITERIA = [
    ('criterion-g1', 'G1 编码合法', 'Index 落在 0..255、Figure 在 1..4、MoodCode 在 0..63。', 1),
    ('criterion-g2', 'G2 期望有据', '期望判定必须来自有效式清单（24 式）或显式反例，不得凭空填。', 2),
    ('criterion-g3', 'G3 生成可复现', '同一 Index 必须每次生成同一 (MoodCode, FigureCode)——纯算术，无随机。', 4),
    ('criterion-g4', 'G4 比对闭环', '实际判定必须来自范式链（P04→P05），不得由案例库自填。', 8),
]

BODY = [
    ('case-spec', 'case-type', '案例规格',
     '一条案例的完整描述：{Index, MoodCode, FigureCode, ExpectedValid, 来源依据}。'
     '案例库只描述"该跑什么、期望什么"，不描述"怎么算"。',
     [('example', 'str', '{Index, Mood, Fig, Expected}')]),
    ('encoding-scheme', 'encoding-type', '编码方案',
     'Index = (Figure-1)*64 + MoodCode；MoodCode = C1*16 + C2*4 + C3；'
     'Figure = Index/64 + 1；反解 MoodCode = Index%64。',
     [('note', 'str', 'A/E/I/O = 0/1/2/3；0..255 覆盖 4 格 × 64 式')]),
    ('generator', 'generator-type', '案例生成器',
     '由 Index 用整数除模反解出 Figure 与 MoodCode，再由 MoodCode 反解 C1/C2/C3。'
     '纯算术、可复现，不依赖随机与外部输入。',
     [('note', 'str', '实现：ParadigmSyllogismCaseGenerate')]),
    ('checker', 'checker-type', '案例检验器',
     '把范式链实际算出的 Verdict 与案例的 ExpectedValid 比对：一致记通过，否则记失败；'
     '同时给出掩码（G1–G4 位权）便于定位是哪一条判据不成立。',
     [('note', 'str', '实现：ParadigmSyllogismCaseCheck')]),
    ('expectation-table', 'case-type', '有效式期望表',
     '24 个有效式（14 原生 + 5 弱式 + 4 第四格 + 1 第四格弱化）为期望有效，'
     '其余 232 式期望无效；表按 (Figure, C1C2C3) 登记，供 G2 核对。',
     [('note', 'str', '来源：Logic_Syllogism 的 24 有效式对象与 rule-check 流程')]),
    ('sweep-plan', 'case-type', '抽样计划',
     '最小覆盖 4 例：AAA-1（有效/图1）、EAE-1（有效/图1 两全称）、'
     'AAA-2（无效/中项不周延）、OAO-3（有效/含特称否定）。',
     [('check-count', 'uint', 4)]),
    ('report', 'case-type', '检验报告',
     '{CheckCount, PassCount, FailCount, Mask}；FailCount>0 时按案例序号回看期望表与范式链轨迹。',
     [('note', 'str', '报告只记录结果，不解释原因；原因看 P03 轨迹与 P05 依据链')]),
    ('case-barbara', 'case-type', '案例·Barbara（AAA-1）',
     'Index=0（Figure=1, Mood=0）；期望有效=1。',
     [('case-index', 'uint', 0), ('mood-code', 'uint', 0), ('figure-code', 'uint', 1),
      ('expected-verdict', 'uint', 1)]),
    ('case-celarent', 'case-type', '案例·Celarent（EAE-1）',
     'Index=17（Figure=1, Mood=17=EAE）；期望有效=1。',
     [('case-index', 'uint', 17), ('mood-code', 'uint', 17), ('figure-code', 'uint', 1),
      ('expected-verdict', 'uint', 1)]),
    ('case-aaa2', 'case-type', '案例·AAA-2（无效）',
     'Index=64（Figure=2, Mood=0=AAA）；中项不周延，期望有效=0。',
     [('case-index', 'uint', 64), ('mood-code', 'uint', 0), ('figure-code', 'uint', 2),
      ('expected-verdict', 'uint', 0)]),
    ('case-bocardo', 'case-type', '案例·Bocardo（OAO-3）',
     'Index=179（Figure=3, Mood=51=OAO）；期望有效=1。',
     [('case-index', 'uint', 179), ('mood-code', 'uint', 51), ('figure-code', 'uint', 3),
      ('expected-verdict', 'uint', 1)]),
]


def build():
    pfx = 'p06'
    spec = {'lib': {'name': NAME, 'folder': FOLDER, 'offset': OFFSET,
                    'depends': [EPI, P01, P02, P04, P05]},
            'objects': [], 'puts': []}
    for tid, zh, doc in TYPES:
        n = '%s:type:%s' % (pfx, tid)
        spec['objects'].append({'id': tid, 'name': n})
        spec['puts'] += std(n, zh, doc, '%s:type:case-type' % pfx)
    for qid, zh, doc in QUALS:
        n = '%s:q:%s' % (pfx, qid)
        spec['objects'].append({'id': qid, 'name': n})
        spec['puts'] += std(n, zh, doc, '%s:type:quality-type' % pfx)
    for oid, zh, doc, w in CRITERIA:
        obj(spec, pfx, oid, 'criterion-type', zh, doc,
            [('bit-weight', 'uint', w), ('note', 'str', '位权 %d' % w)])
    for oid, typ, zh, doc, extra in BODY:
        obj(spec, pfx, oid, typ, zh, doc, extra)

    obj(spec, pfx, 'contract-case-generate', 'contract-type', '生成契约',
        'ParadigmSyllogismCaseGenerate {Index} → {FigureCode, MoodCode}；'
        'Figure = Index/64 + 1，MoodCode = Index%64。',
        [('contract-io', 'str', 'CaseGenerate {Index} -> {Figure,Mood}')])
    obj(spec, pfx, 'contract-case-check', 'contract-type', '检验契约',
        'ParadigmSyllogismCaseCheck {ExpectedValid, ActualValid} → {Match}；'
        'Match = (Expected == Actual)。',
        [('contract-io', 'str', 'CaseCheck {Exp,Act} -> {Match}')])
    obj(spec, pfx, 'contract-case-run', 'contract-type', '端到端契约',
        'ParadigmSyllogismCaseRun {Index, ExpectedValid} → {Match, Verdict}；'
        '生成 → 调范式链（P04→P05）→ 比对，全部在库内完成，外部只读 Match。',
        [('contract-io', 'str', 'CaseRun {Index,Exp} -> {Match,Verdict}')])
    return spec


def main():
    spec = build()
    p = os.path.join(HERE, 'paradigm_p06_spec.json')
    json.dump(spec, open(p, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
    print('%s objects=%d puts=%d lib=%s offset=0x%06X depends=%s'
          % (os.path.basename(p), len(spec['objects']), len(spec['puts']),
             NAME, OFFSET, spec['lib']['depends']))


if __name__ == '__main__':
    main()