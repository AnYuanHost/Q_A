# -*- coding: utf-8 -*-
"""范式三段论案例展示知识库（P07）：启发案例流程 + 关键步骤组装表单输出。

定位：P06 负责"生成 + 检验"（算得对不对），P07 负责"看得见"——
它在案例流程的关键步骤抓取信息（编码、判定、合法性），按展示字段约定
组装成一份可渲染的表单，输出到系统调试界面。

依赖：P07 → P06（案例生成与检验）、P05（结论层）、P04（范式）、P01（范式本体）。
"""
import io, json, os

HERE = os.path.dirname(os.path.abspath(__file__))
Q_OF_TYPE, Q_STABLE_ID, Q_DISPLAY_ZH, Q_DOC = 786462, 786463, 786464, 786466
EPI, P01, P04, P05, P06 = 65791, 66197, 66200, 66201, 66202
OFFSET = 0x440000
NAME = '范式三段论案例展示知识库'
FOLDER = '..\\..\\KRS\\Paradigm_SyllogismView_KRS'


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
    ('view-type', '展示类型', '展示字段、表单布局与渲染入口的类型。'),
    ('field-type', '字段类型', '展示字段（名称/来源槽/取值口径）。'),
    ('form-type', '表单类型', '表单契约与回执。'),
    ('criterion-type', '判据类型', '展示判据 V1–V4（位权 1/2/4/8）。'),
    ('contract-type', '契约类型', '展示层对外接口。'),
    ('quality-type', '质性类型', '以本库模式登记的质性对象所归属的类型。'),
]

QUALS = [
    ('field-slot', '取值槽', '该展示字段从哪个共享槽取值。'),
    ('field-order', '字段序', '表单中的显示顺序。'),
    ('field-source', '来源层', '该字段由哪一层产生（P04/P05/P06）。'),
    ('field-present', '字段存在', '该字段是否已取到值（0/1）。'),
    ('bit-weight', '位权', '判据位权。'),
    ('form-layout', '表单布局', '一行一字段，序按 field-order。'),
    ('contract-io', '接口约定', '契约输入输出。'),
    ('note', '注释', '补充说明。'),
    ('example', '例', '典型实例。'),
]

CRITERIA = [
    ('criterion-v1', 'V1 字段齐全', '编码/判定/合法性三类字段都取到值。', 1),
    ('criterion-v2', 'V2 取值有源', '每个字段都能追到产生它的那一层（P04/P05/P06）。', 2),
    ('criterion-v3', 'V3 顺序稳定', '字段序固定，同一案例两次渲染顺序一致。', 4),
    ('criterion-v4', 'V4 只读不写', '展示层不得改写被展示的槽（只 CopyElement 读）。', 8),
]

BODY = [
    ('field-index', 'field-type', '字段·案例序号',
     '来源槽 Index；来源层 P06。', [('field-slot', 'str', 'Index'), ('field-order', 'uint', 1),
                              ('field-source', 'str', 'P06')]),
    ('field-figure', 'field-type', '字段·格',
     '来源槽 FigureCode；来源层 P06（生成器）。', [('field-slot', 'str', 'FigureCode'),
                                        ('field-order', 'uint', 2), ('field-source', 'str', 'P06')]),
    ('field-mood', 'field-type', '字段·式',
     '来源槽 MoodCode；来源层 P06（生成器）。', [('field-slot', 'str', 'MoodCode'),
                                      ('field-order', 'uint', 3), ('field-source', 'str', 'P06')]),
    ('field-verdict', 'field-type', '字段·判定',
     '来源槽 Verdict；来源层 P04（三段论范式链）。', [('field-slot', 'str', 'Verdict'),
                                         ('field-order', 'uint', 4), ('field-source', 'str', 'P04')]),
    ('field-derivable', 'field-type', '字段·结论合法性',
     '来源槽 Derivable；来源层 P05（结论层传递）。', [('field-slot', 'str', 'Derivable'),
                                          ('field-order', 'uint', 5), ('field-source', 'str', 'P05')]),
    ('field-match', 'field-type', '字段·检验结果',
     '来源槽 Match；来源层 P06（检验器）。', [('field-slot', 'str', 'Match'),
                                   ('field-order', 'uint', 6), ('field-source', 'str', 'P06')]),
    ('form-case-report', 'form-type', '表单·案例检验报告',
     '六字段一表：序号/格/式/判定/合法性/检验结果；一行一字段，序按 field-order。'
     '只读渲染，不回写。', [('form-layout', 'str', 'index|figure|mood|verdict|derivable|match')]),
    ('form-receipt', 'form-type', '表单回执',
     '{FormFields, FormReady}：FormFields 是字段位掩码（按 field-order 置位），'
     'FormReady=(FormFields≥1)。', [('note', 'str', '回执只说明"表单可渲染"，不解释内容')]),
]


def build():
    pfx = 'p07'
    spec = {'lib': {'name': NAME, 'folder': FOLDER, 'offset': OFFSET,
                    'depends': [EPI, P01, P04, P05, P06]},
            'objects': [], 'puts': []}
    for tid, zh, doc in TYPES:
        n = '%s:type:%s' % (pfx, tid)
        spec['objects'].append({'id': tid, 'name': n})
        spec['puts'] += std(n, zh, doc, '%s:type:view-type' % pfx)
    for qid, zh, doc in QUALS:
        n = '%s:q:%s' % (pfx, qid)
        spec['objects'].append({'id': qid, 'name': n})
        spec['puts'] += std(n, zh, doc, '%s:type:quality-type' % pfx)
    for oid, zh, doc, w in CRITERIA:
        obj(spec, pfx, oid, 'criterion-type', zh, doc, [('bit-weight', 'uint', w)])
    for oid, typ, zh, doc, extra in BODY:
        obj(spec, pfx, oid, typ, zh, doc, extra)

    obj(spec, pfx, 'view-scene', 'view-type', '展示场景',
        '系统调试界面投递 ParadigmSyllogismCaseView 后，右键抽屉显示"案例检验报告"表单；'
        '字段来源跨 P04/P05/P06 三层，展示层只读。',
        [('note', 'str', '投递入口：sandbox.task.post {name:"ParadigmSyllogismCaseView"}')])
    obj(spec, pfx, 'contract-view', 'contract-type', '展示契约',
        'ParadigmSyllogismCaseView {Index, ExpectedValid} → {Match, FieldMask}；'
        '先跑案例（P06 CaseRun），再把六字段按序置位。',
        [('contract-io', 'str', 'CaseView {Index,Exp} -> {Match,FieldMask}')])
    obj(spec, pfx, 'contract-form', 'contract-type', '表单契约',
        'ParadigmSyllogismCaseForm {Verdict, Derivable, Match} → {FormFields, FormReady}；'
        'FormFields = Verdict*16 + Derivable*8 + Match*4（按 field-order 置位）。',
        [('contract-io', 'str', 'CaseForm {V,D,M} -> {FormFields,FormReady}')])
    return spec


def main():
    spec = build()
    p = os.path.join(HERE, 'paradigm_p07_spec.json')
    json.dump(spec, open(p, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
    print('%s objects=%d puts=%d lib=%s offset=0x%06X depends=%s'
          % (os.path.basename(p), len(spec['objects']), len(spec['puts']),
             NAME, OFFSET, spec['lib']['depends']))


if __name__ == '__main__':
    main()