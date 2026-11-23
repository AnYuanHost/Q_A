# -*- coding: utf-8 -*-
"""工作坊知识库：新增「启发任务入口字典」（管理面）+ 同步产物。

系统调试只允许投递"问答流图顶层的启发节点"，且必须在册。字典本身落在
工作坊知识库里，用意向性对象管理：
  · 类型 `inspire-entry-type`     —— 一条入口登记
  · 类型 `inspire-gate-type`      —— 入口闸门（功能对象）
  · 质性 `entry-stem / entry-target / entry-poster / entry-signature /
        entry-allow / entry-top / entry-note`
  · 功能对象 `gate-sandbox-task`  —— 说明这是"系统调试投递门"，内核按它裁决

同时输出同步产物 `KRS/Workshop_KRS/inspire_entries.txt`（stem<TAB>target<TAB>allow），
内核启动首次使用时读取它（KB 是权威，文件是构建产物，本工具保证一致）。

用法：
  python -X utf8 tools/inspire_entry_gen.py           # 生成 spec + 落库 + 同步产物
  python -X utf8 tools/inspire_entry_gen.py --spec    # 只生成 spec
"""
import io
import json
import os
import sys
import contextlib

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import epi_lib  # noqa: E402

Q_OF_TYPE, Q_STABLE_ID, Q_DISPLAY_ZH, Q_DOC = 786462, 786463, 786464, 786466
LIB_NAME = '工作坊知识库'
LIB_FOLDER = '..\\..\\KRS\\Workshop_KRS'
PFX = 'wi'
ARTIFACT = os.path.join(HERE, '..', 'KRS', 'Workshop_KRS', 'inspire_entries.txt')

# 已登记的两条入口（系统调试只允许投递"问答流图视图顶层的启发任务"）
# 字段：id, 入口名(下拉/在册名), target(实际投递的任务键), poster(抛出者), 签名, allow, 说明
# 入口名 = 顶层**方案**名；target = 它抛出的**问句键**。两者可以不同：
# 源头方案 `XSource` 图1 为空、图2 只有一个 `X ... Pending` 节点，
# 系统调试下拉里应看到 `XSource`（顶层方案），而链里等待的是 `X`。
ENTRIES = [
    ('entry-calculatorstart', 'CalculatorStart', 'CalculatorStart', 'CalculatorStart',
     'Engine', '1', '顶层 poster：图1 单节点即问句，图2 是答题链。'),
    ('entry-paradigmcaseviewsource', 'ParadigmSyllogismCaseViewSource',
     'ParadigmSyllogismCaseView', 'ParadigmSyllogismCaseViewSource',
     'Index;ExpectedValid', '1',
     '顶层源头方案：图1 为空，图2 单节点抛出 ParadigmSyllogismCaseView 问句；'
     '系统调试按源头名投递，内核解析成它抛出的问句键。'),
]

TYPES = [
    ('inspire-entry-type', '启发任务入口',
     '系统调试可投递的一条入口：任务键 + 回答者 + 抛出者 + 签名 + 是否放行。'),
    ('inspire-gate-type', '启发任务闸门',
     '裁决"某任务键是否允许从系统调试投递"的功能对象。'),
    ('quality-type', '质性类型', '本库模式登记的质性对象所归属的类型。'),
]

QUALS = [
    ('entry-stem', '任务键', '系统调试投递时使用的键（= 问答流图顶层节点的 MI）。'),
    ('entry-target', '回答者', '真正回答该问句的方案名（图1 与问句同签名）。'),
    ('entry-poster', '抛出者', '抛出该问句的方案（图1 为空时是 Source 方案）。'),
    ('entry-signature', '签名', '图1 参数名序（分号分隔），占位必须逐字一致。'),
    ('entry-allow', '放行', '1=允许从系统调试投递；0=仅登记不放行。'),
    ('entry-top', '顶层', '该入口是否位于问答流图视图的顶层（无替换边指向）。'),
    ('entry-note', '说明', '人读备注：为什么它算顶层、边界在哪里。'),
]


def std(n, zh, doc, t):
    return [
        {'obj': n, 'q': Q_OF_TYPE, 'dataSI': t},
        {'obj': n, 'q': Q_DISPLAY_ZH, 'data': zh},
        {'obj': n, 'q': Q_DOC, 'data': doc},
        {'obj': n, 'q': Q_STABLE_ID, 'data': n},
    ]


def obj(spec, oid, typ, zh, doc, extra=()):
    n = '%s:c:%s' % (PFX, oid)
    spec['objects'].append({'id': oid, 'name': n})
    spec['puts'] += std(n, zh, doc, '%s:type:%s' % (PFX, typ))
    for qid, kind, val in extra:
        p = {'obj': n, 'q': '%s:q:%s' % (PFX, qid)}
        if kind == 'uint':
            p['dataUInt'] = val
        else:
            p['data'] = val
        spec['puts'].append(p)


def build():
    spec = {'lib': {'name': LIB_NAME, 'folder': LIB_FOLDER, 'offset': 0},
            'objects': [], 'puts': []}
    for tid, zh, doc in TYPES:
        n = '%s:type:%s' % (PFX, tid)
        spec['objects'].append({'id': tid, 'name': n})
        spec['puts'] += std(n, zh, doc, '%s:type:quality-type' % PFX)
    for qid, zh, doc in QUALS:
        n = '%s:q:%s' % (PFX, qid)
        spec['objects'].append({'id': qid, 'name': n})
        spec['puts'] += std(n, zh, doc, '%s:type:quality-type' % PFX)

    # 功能对象：系统调试投递门
    obj(spec, 'gate-sandbox-task', 'inspire-gate-type', '闸门·系统调试投递',
        '系统调试的启发任务只接受"问答流图顶层且在册"的键；未登记一律拒绝'
        '（sandbox.task.post / register 返回 entry_not_registered）。',
        [('entry-note', 'str', '内核按 KRS/Workshop_KRS/inspire_entries.txt 裁决')])

    for oid, stem, target, poster, sig, allow, note in ENTRIES:
        obj(spec, oid, 'inspire-entry-type', '入口·%s' % stem,
            '键 %s：由 %s 抛出、%s 回答；签名 %s。' % (stem, poster, target, sig),
            [('entry-stem', 'str', stem), ('entry-target', 'str', target),
             ('entry-poster', 'str', poster), ('entry-signature', 'str', sig),
             ('entry-allow', 'uint', int(allow)), ('entry-top', 'uint', 1),
             ('entry-note', 'str', note)])
    return spec


def write_artifact():
    lines = ['# 系统调试启发任务入口（由 KB 对象生成，勿手改）',
             '# stem\ttarget\tallow']
    for _oid, stem, target, _poster, _sig, allow, _note in ENTRIES:
        lines.append('%s\t%s\t%s' % (stem, target, allow))
    with open(ARTIFACT, 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(lines) + '\n')
    print('同步产物：%s（%d 条）' % (os.path.relpath(ARTIFACT), len(ENTRIES)))


def main():
    spec = build()
    p = os.path.join(HERE, 'inspire_entry_spec.json')
    json.dump(spec, open(p, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
    print('%s objects=%d puts=%d lib=%s' % (
        os.path.basename(p), len(spec['objects']), len(spec['puts']), LIB_NAME))
    if '--spec' in sys.argv:
        return 0
    with contextlib.redirect_stdout(io.StringIO()):
        epi_lib.run(p)
    print('落库完成')
    write_artifact()
    return 0


if __name__ == '__main__':
    sys.exit(main())