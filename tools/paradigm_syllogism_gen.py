# -*- coding: utf-8 -*-
"""范式三段论知识库（P04）：把三段论打包成「范式」并接进范式管理生态。

设计依据：Doc/项目资料/管理范式知识库群-设计方案.md（P01–P03）与本文件头。
一句话：P04 不重新实现三段论算法，而是把**已有的三段论方案**
（SyllogismDecode / SyllogismStage1 / SyllogismStage2，归档在 Logic_Syllogism
ctx 51）按范式五段重新编排成一条可执行链，并在范式管理里登记成「一个范式」。

用法：
  python -X utf8 tools/paradigm_syllogism_gen.py            # 产出 spec
  python -X utf8 tools/paradigm_syllogism_build.py          # 建库 + 对象 + 手册
"""
import json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))

# Epi_Schema 通用质性（跨库按绝对 SI 复用）
Q_OF_TYPE = 786462
Q_STABLE_ID = 786463
Q_DISPLAY_ZH = 786464
Q_DISPLAY_EN = 786465
Q_DOC = 786466

EPI = 65791
P01, P02, P03 = 66197, 66198, 66199
LOGIC_SYL = 66168           # 三段论逻辑知识库（被本库依赖）
OFFSET = 0x410000
NAME = '范式三段论知识库'
FOLDER = '..\\..\\KRS\\Paradigm_Syllogism_KRS'


def std(name, zh, doc, type_name, en=None):
    p = [
        {'obj': name, 'q': Q_OF_TYPE, 'dataSI': type_name},
        {'obj': name, 'q': Q_DISPLAY_ZH, 'data': zh},
        {'obj': name, 'q': Q_DOC, 'data': doc},
        {'obj': name, 'q': Q_STABLE_ID, 'data': name},
    ]
    if en:
        p.append({'obj': name, 'q': Q_DISPLAY_EN, 'data': en})
    return p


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


def qual(spec, pfx, qid, zh, doc):
    n = '%s:q:%s' % (pfx, qid)
    spec['objects'].append({'id': qid, 'name': n})
    spec['puts'] += std(n, zh, doc, '%s:type:quality-type' % pfx)
    return n


TYPES = [
    ('paradigm-type', '范式类型', '本库范式对象的元类型（与 P01 的范式类型同构，本地独立登记）。'),
    ('step-type', '范式步骤类型', '范式步骤对象：每一步绑定一个既有方案的实现。'),
    ('case-type', '范式案例类型', '范式的典型实例（有效/无效各若干）。'),
    ('contract-type', '方法解法契约类型', '范式到方案实现的接口契约（输入输出编码）。'),
    ('rule-type', '三段论规则引用类型', '指向三段论知识库六条判定规则的引用对象。'),
    ('quality-type', '质性类型', '以本库模式登记的质性对象所归属的类型。'),
]

QUALS = [
    ('paradigm-goal', '范式目标', '该范式回答的问题键与适用条件。'),
    ('paradigm-family', '属于范式族', '范式归属的族（这里：直言三段论有效性判定族）。'),
    ('has-step', '具有步骤', '范式与步骤序列的关系。'),
    ('step-order', '步骤序号', '步骤在链条中的序位。'),
    ('step-impl', '步骤实现', '该步骤调用的既有方案（跨库引用）。'),
    ('uses-library', '使用知识库', '步骤实现所在的库（依赖声明依据）。'),
    ('judges-validity', '判定有效性', '范式产出：有效/无效判定。'),
    ('encodes-mood', '编码式', '输入 MoodCode 的编码方式（c1*16+c2*4+c3，A/E/I/O=0/1/2/3）。'),
    ('encodes-figure', '编码格', '输入 FigureCode 的编码方式（1..4）。'),
    ('well-formed-mask', '良构掩码', '按 P01 的 W1–W6 位权给出的良构掩码（0=良构）。'),
    ('instance-of', '实例属于范式', '案例与范式的对应。'),
    ('rule-ref', '规则引用', '指向三段论六条判定规则的引用。'),
    ('contract-io', '接口约定', '范式契约的输入输出编码。'),
    ('example', '例', '典型实例。'),
    ('note', '注释', '补充说明与解释学提示。'),
]

STEPS = [
    ('step-decode', 1, '步骤一·编码解码', '把 (MoodCode, FigureCode) 拆成 C1/C2/C3 与中项位置。',
     'SyllogismDecode'),
    ('step-distribution', 2, '步骤二·周延与量质', '由三类命题求周延项与否定位（分布计算）。',
     'SyllogismStage1'),
    ('step-rules', 3, '步骤三·规则判定', '按六条规则判定，输出 RuleValid 与违规掩码。',
     'SyllogismStage2'),
    ('step-verdict', 4, '步骤四·给出结论', '把 RuleValid 转成范式产出 Verdict（1 有效 / 0 无效）。',
     'CopyElement'),
    ('step-trace', 5, '步骤五·记录轨迹', '追加一条轨迹（范式键/实例键/步骤/状态/产出）。',
     'ParadigmTrace'),
]

CASES = [
    ('case-barbara', '案例 Barbara（AAA-1）', 'MoodCode=0 FigureCode=1；期望 Verdict=1。',
     [('example', 'str', 'AAA-1 有效'), ('judges-validity', 'uint', 1)]),
    ('case-celarent', '案例 Celarent（EAE-1）', 'MoodCode=17 FigureCode=1；期望 Verdict=1。',
     [('example', 'str', 'EAE-1 有效'), ('judges-validity', 'uint', 1)]),
    ('case-aaa2', '案例 AAA-2（无效）', 'MoodCode=0 FigureCode=2；中项不周延，期望 Verdict=0。',
     [('example', 'str', 'AAA-2 无效'), ('judges-validity', 'uint', 0)]),
    ('case-bocardo', '案例 Bocardo（OAO-3）', 'MoodCode=42 FigureCode=3；期望 Verdict=1。',
     [('example', 'str', 'OAO-3 有效'), ('judges-validity', 'uint', 1)]),
]


def build(logic_si=None):
    """logic_si: {对象名: SI}，来自三段论库；用于把步骤实现与规则做成跨库引用。"""
    pfx = 'p04'
    spec = {'lib': {'name': NAME, 'folder': FOLDER, 'offset': OFFSET,
                    'depends': [LOGIC_SYL, P01, P02, P03]},
            'objects': [], 'puts': []}
    for tid, zh, doc in TYPES:
        n = '%s:type:%s' % (pfx, tid)
        spec['objects'].append({'id': tid, 'name': n})
        spec['puts'] += std(n, zh, doc, '%s:type:paradigm-type' % pfx)
    for qid, zh, doc in QUALS:
        qual(spec, pfx, qid, zh, doc)

    # 范式本体：五段（目标/前置/步骤/后置/收尾）
    obj(spec, pfx, 'paradigm-syllogism-validity', 'paradigm-type',
        '直言三段论有效性判定范式',
        '目标：给定 (MoodCode, FigureCode) 判定该三段论是否有效。'
        '前置图消费该问题；步骤链依次调用 SyllogismDecode→Stage1→Stage2；'
        '后置图产出 Verdict；收尾记录轨迹并释放。',
        [('paradigm-goal', 'uint', 164100),
         ('paradigm-family', 'ref', 'family-categorical-syllogism'),
         ('well-formed-mask', 'uint', 0),
         ('note', 'str', '本范式不重写算法：六个规则判定沿用三段论库既有方案，'
                         '范式只负责编排与追踪。')])
    obj(spec, pfx, 'family-categorical-syllogism', 'paradigm-type',
        '直言三段论范式族',
        '同一目标键下的一组三段论判定范式；族内按适用条件（是否需要归谬/弱式）细分。',
        [('note', 'str', '族是匹配的检索单位：先按目标键命中族，再按优先级选具体范式。')])
    obj(spec, pfx, 'wellformed-record', 'paradigm-type',
        '良构记录（W1–W6）',
        '逐条标注 W1 目标明确 / W2 前置有据 / W3 步骤有序 / W4 产消守恒 / '
        'W5 收尾唯一 / W6 状态词合法，Mask=0。',
        [('well-formed-mask', 'uint', 0)])

    # 步骤：每步绑定一个既有方案的实现
    for oid, order, zh, doc, impl in STEPS:
        extra = [('has-step', 'ref', 'paradigm-syllogism-validity'),
                 ('step-order', 'uint', order),
                 ('step-impl', 'str', impl)]
        if logic_si and impl in logic_si:
            extra.append(('step-impl', 'xref', '%d %d' % (LOGIC_SYL, logic_si[impl]))) \
                if False else None
        obj(spec, pfx, oid, 'step-type', zh, doc, extra)

    # 规则引用（跨库）：指向三段论库的六条规则对象
    for i in range(1, 7):
        nm = 'rule-r%d' % i
        doc = '三段论判定规则 R%d（定义与违规位掩码见三段论逻辑知识库）。' % i
        rname = 'rule-r%d' % i
        extra = [('has-step', 'ref', 'step-rules')]
        if logic_si and rname in logic_si:
            extra.append(('rule-ref', 'xref', '%d %d' % (LOGIC_SYL, logic_si[rname])))
        else:
            extra.append(('rule-ref', 'str', rname))
        obj(spec, pfx, nm, 'rule-type', '规则 R%d' % i, doc, extra)

    for oid, zh, doc, extra in CASES:
        obj(spec, pfx, oid, 'case-type', zh, doc,
            extra + [('instance-of', 'ref', 'paradigm-syllogism-validity')])

    obj(spec, pfx, 'contract-paradigm-syllogism', 'contract-type',
        '范式执行契约',
        '接口：ParadigmSyllogismRun {MoodCode, FigureCode} → {Verdict}。'
        'Verdict=1 有效、0 无效；中间量（C1..C3/周延/规则掩码）由被调用方案写入共享槽。',
        [('contract-io', 'str', 'ParadigmSyllogismRun {MoodCode,FigureCode} -> {Verdict}'),
         ('encodes-mood', 'str', 'c1*16+c2*4+c3，A/E/I/O=0/1/2/3'),
         ('encodes-figure', 'str', '1..4')])
    return spec


def main():
    logic_si = {}
    try:
        sys.path.insert(0, HERE)
        import epi
        import io as _io, contextlib as _c
        with _c.redirect_stdout(_io.StringIO()):
            ok, rows, _ = epi.call('kbase.list', {}, verbose=False)
        ctx = None
        for r in rows or []:
            if isinstance(r, dict) and r.get('id') == LOGIC_SYL:
                ctx = r.get('context')
        if ctx:
            with _c.redirect_stdout(_io.StringIO()):
                ok, objs, _ = epi.call('kbase.objects', {'context': ctx}, verbose=False)
            for o in objs or []:
                if isinstance(o, dict) and o.get('name'):
                    logic_si[o['name']] = o['si']
            print('三段论库对象 %d 个（用于跨库引用解析）' % len(logic_si))
    except Exception as e:
        print('WARN 解析三段论库失败，跳过跨库引用：%s' % e)

    spec = build(logic_si)
    p = os.path.join(HERE, 'paradigm_p04_spec.json')
    json.dump(spec, open(p, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
    print('%s objects=%d puts=%d lib=%s offset=0x%06X depends=%s'
          % (os.path.basename(p), len(spec['objects']), len(spec['puts']),
             NAME, OFFSET, spec['lib']['depends']))


if __name__ == '__main__':
    main()