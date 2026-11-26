# -*- coding: utf-8 -*-
"""测试样例知识库（P07）：为范式案例提供"可直接执行的测试样例"。

为什么需要这个库：先前范式三段论案例的输入来自前端手填，或者靠
`.pi` 里的 Login 哨兵值，导致「跑起来也不知道在测什么」。本库把测试
样例本身作为一等对象入库，做到三件事：

  1. **初始化测试案例**（P07FixtureInit）：由样例序号纯算术反解出
     案例的全部基础参数（Index / MoodCode / FigureCode / ExpectedValid），
     不需要任何人填。
  2. **快捷解决方案**（P07FixtureNext / P07FixtureBatch / P07FixtureVerdict）：
     取样例、步进、合成判定，供上层案例链直接消费。
  3. **启发性问题**（P07FixtureAskSeries / P07FixtureAskCase /
     P07FixtureAskExpect）：把"这一批样例怎么跑""这一条样例期望什么"
     "本条样例的依据在哪里"抛成可追溯的问答流图节点，而不是写死在
     脚本里。

编码方案与 P06 完全一致（同一套期望表口径）：
  MoodCode = C1*16 + C2*4 + C3，A/E/I/O = 0/1/2/3
  Index    = (Figure-1)*64 + MoodCode  → 0..255

依赖：P07 → P06（范式三段论案例：被测对象）、P04（范式三段论）、
              P01（范式本体）、P02（范式登记）、Epi_Schema（质料字典）。
"""
import json
import os

HERE = os.path.dirname(os.path.abspath(__file__))

Q_OF_TYPE, Q_STABLE_ID, Q_DISPLAY_ZH, Q_DOC = 786462, 786463, 786464, 786466

EPI = 65791
P01, P02, P04 = 66197, 66198, 66200
P06 = 66202

NAME = '测试样例知识库'
FOLDER = '..\\..\\KRS\\CaseFixture_KRS'
OFFSET = 0x440000
PFX = 'p07'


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
    spec['puts'] += std(n, zh, doc, '%s:type:fixture-type' % PFX)


def add_qual(spec, qid, zh, doc, typ='quality-type'):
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


# 库自身的类型（fixture-type 之下的一层，避免与其他库的类型链冲突）
TYPES = [
    ('fixture-type', '样例类型', '测试样例对象的顶层类型：本库所有条目都归属它。'),
    ('suite-type', '样例集类型', '一组有序测试样例：给定序号范围与覆盖率口径。'),
    ('step-type', '步进类型', '样例之间的推进：下一序、批量推进、跨格推进。'),
    ('expect-type', '期望类型', '期望判定及其依据：有效式清单来源与反例说明。'),
    ('issue-type', '启发性问题类型', '把"怎么跑这批样例"抛成可追溯的问答节点。'),
    ('quick-type', '快捷类型', '一步到位的常用组合：取样例并直接给出判定。'),
]

QUALS = [
    ('fixture-seq', '样例序号', '本样例在样例集中的序号（0 起）。'),
    ('fixture-index', '样例编码', 'Index = (Figure-1)*64 + MoodCode。'),
    ('fixture-mood', '样例式编码', 'MoodCode = C1*16 + C2*4 + C3。'),
    ('fixture-figure', '样例格编码', 'FigureCode = Index/64 + 1。'),
    ('fixture-expect', '样例期望', '该样例期望得到的 RuleValid（1 有效 / 0 无效）。'),
    ('fixture-total', '样例总数', '样例集中预先登记的样例条数。'),
    ('fixture-mask', '样例判据掩码', 'G1–G4 位权之和，用于一次报出全部不成立条目。'),
    ('fixture-note', '样例说明', '面向人的一句说明，进入表单标题下方。'),
    ('fixture-moodstr', '样例式名', '式编码的助记名（AAA/EAE/…）。'),
    ('fixture-major', '大前提式', '第一格大前提的质（A/E/I/O → 0/1/2/3）。'),
    ('fixture-minor', '小前提式', '小前提的质。'),
    ('fixture-concl', '结论式', '结论的质。'),
    ('fixture-reason', '依据说明', '该样例为什么期望有效/无效。'),
]

# ── 样例集：包含有效式、弱式与典型反例，覆盖 4 格 ──
# (序号, Index, 期望, 式名, 依据)
SUITE = [
    (0, 0, 1, 'AAA-1', 'Barbara：全称肯定三段论的典范，24 有效式之首。'),
    (1, 17, 1, 'EAE-1', 'Celarent：大前提全称否定、小前提全称肯定，结论全称否定。'),
    (2, 2, 1, 'AII-1', 'Darii：全称肯定 + 特称肯定，结论特称肯定。'),
    (3, 64, 0, 'AAA-2', '反例：第二格 AAA 中项两次都不周延，属中项不周延谬误。'),
    (4, 179, 1, 'OAO-3', 'Bocardo：特称否定 + 全称肯定，结论特称否定。'),
    (5, 128, 0, 'AAA-4', '反例：第四格 AAA 违反"小项不得在结论中周延"。'),
    (6, 255, 0, 'OOO-4', '反例：两个特称否定前提推不出任何结论（规则 5）。'),
    (7, 51, 1, 'AEO-1', '弱式：由 AAA-1 直接弱化得到，仍属有效推理。'),
]

# 全库 256 式中有效式的条数（14 原生 + 5 弱式 + 4 第四格 + 1 第四格弱化）
VALID_TOTAL = 24


def build():
    spec = {
        'lib': {'name': NAME, 'folder': FOLDER, 'offset': OFFSET,
                'depends': [EPI, P01, P02, P04, P06]},
        'objects': [],
        'puts': [],
    }
    for tid, zh, doc in TYPES:
        add_type(spec, tid, zh, doc)
    for qid, zh, doc in QUALS:
        add_qual(spec, qid, zh, doc)

    # 顶层分类型质性（承 fixture-type）
    add_type(spec, 'suite', '样例集', '预先登记好的有序样例外壳。')
    add_qual(spec, 'suite-case', '样例集条目', '样例集里的一条成员，指向具体样例。', 'suite-type')
    add_qual(spec, 'suite-total', '样例集规模', '样例集条目数。', 'suite-type')

    # ── 样例集本体 ──
    add_obj(spec, 'suite-syllogism', 'suite-type', '三段论样例集',
            '8 条样例：覆盖第 1/2/3/4 格，含 5 条有效式（含 1 条弱式）与 '
            '3 条典型反例（中项不周延、大项不当周延、两特称否定前提）。'
            '序号 0..7 与 CaseFixtureInit 的序号一一对应。',
            [('fixture-total', 'uint', len(SUITE)),
             ('fixture-note', 'str', '覆盖 4 格；有效 5 / 无效 3')])
    add_obj(spec, 'suite-global', 'suite-type', '全库规模',
            '全库 256 个式的期望分布：%d 个有效式，其余 %d 式为无效。'
            '用于批量检验时给出"应通过多少条"的期望值。'
            % (VALID_TOTAL, 256 - VALID_TOTAL),
            [('fixture-total', 'uint', 256),
             ('fixture-expect', 'uint', VALID_TOTAL)])

    for seq, index, expect, mood_name, reason in SUITE:
        fig = index // 64 + 1
        mood = index % 64
        add_obj(spec, 'sample-%d' % seq, 'fixture-type',
                '样例 %d · %s' % (seq, mood_name),
                'Index=%d → Figure=%d, MoodCode=%d；期望 RuleValid=%d。%s'
                % (index, fig, mood, expect, reason),
                [('fixture-seq', 'uint', seq),
                 ('fixture-index', 'uint', index),
                 ('fixture-mood', 'uint', mood),
                 ('fixture-figure', 'uint', fig),
                 ('fixture-expect', 'uint', expect),
                 ('fixture-moodstr', 'str', mood_name),
                 ('fixture-reason', 'str', reason)])

    # ── 基础功能：初始化 ──
    add_obj(spec, 'init', 'fixture-type', '样例初始化器',
            '给定样例序号 seq，返回该样例的全部基础参数：Index / MoodCode / '
            'FigureCode / ExpectedValid / 式名。纯算术反解，无随机、无外部输入——'
            '这正是"直接产生测试数据"的入口。实现：CaseFixtureInit。',
            [('fixture-note', 'str', 'CaseFixtureInit {Seq} -> {Index,Mood,Fig,Expect}')])
    add_obj(spec, 'contract-init', 'fixture-type', '初始化契约',
            'CaseFixtureInit 的入出约定：{Seq} → {Index, MoodCode, FigureCode, '
            'ExpectedValid, MoodName}。Seq 越界时按 8 取模，保证总能给出样例。',
            [('fixture-note', 'str', 'Seq mod 8；越界不报错，取模后仍可执行')])

    # ── 快捷解决方案 ──
    add_obj(spec, 'next', 'quick-type', '快捷·取下一例',
            '把序号推进一格并按取模回绕，用于串行遍历样例集。实现：CaseFixtureNext。',
            [('fixture-note', 'str', 'CaseFixtureNext {Seq} -> {Seq2}')])
    add_obj(spec, 'batch', 'quick-type', '快捷·批量推进',
            '一次推进多格（步长为 1..7），用于按格抽样式遍历。实现：CaseFixtureBatch。',
            [('fixture-note', 'str', 'CaseFixtureBatch {Seq, Step} -> {Seq2}')])
    add_obj(spec, 'verdict', 'quick-type', '快捷·合成判定',
            '把 ExpectedValid 与 ActualValid 合成一条结论：'
            'Match = (Expected == Actual)，Mask 按 G1–G4 位权给出。'
            '上层案例链只读这一个结论即可收尾。实现：CaseFixtureVerdict。',
            [('fixture-mask', 'uint', 15),
             ('fixture-note', 'str', 'CaseFixtureVerdict {Exp, Act} -> {Match, Mask}')])

    # ── 启发性问题 ──
    add_obj(spec, 'ask-series', 'issue-type', '启发·这批样例怎么跑',
            '抛出的问题：应以哪一批样例、按什么顺序跑？答案由样例集对象给出，'
            '而不是写死在调用方脚本里。对应图2 占位 CaseFixtureAskSeries。',
            [('fixture-note', 'str', '问题键：测试样例->样例集')])
    add_obj(spec, 'ask-case', 'issue-type', '启发·这一条样例是什么',
            '抛出的问题：第 seq 条样例的编码与期望判定是什么？答案由 '
            'CaseFixtureInit 反解给出。对应图2 占位 CaseFixtureAskCase。',
            [('fixture-note', 'str', '问题键：测试样例->样例参数')])
    add_obj(spec, 'ask-expect', 'issue-type', '启发·这条样例的依据在哪',
            '抛出的问题：该期望判定的依据是有效式清单还是显式反例？'
            '答案由样例对象的 fixture-reason 槽给出，可在前端只读展示。',
            [('fixture-note', 'str', '问题键：测试样例->期望依据')])

    return spec


def main():
    spec = build()
    p = os.path.join(HERE, 'case_fixture_p07_spec.json')
    with open(p, 'w', encoding='utf-8') as f:
        json.dump(spec, f, ensure_ascii=False, indent=1)
    print('%s objects=%d puts=%d lib=%s offset=0x%06X depends=%s'
          % (os.path.basename(p), len(spec['objects']), len(spec['puts']),
             NAME, OFFSET, spec['lib']['depends']))


if __name__ == '__main__':
    main()