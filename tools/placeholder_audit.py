# -*- coding: utf-8 -*-
"""审计：解决方案图2 里的"启发占位节点"是否其实是可解释任务。

判据（用户口径）：**任何一个可以在映射列表中被查询到的任务**都不应作为
启发占位节点——占位节点的语义是"抛出一个由子方案解决的问题"，它必须
真的需要另一个方案来做；如果这个名字本身就能在映射表里查到（内建算子），
那它就该被直接执行，而不是挂成挂起占位等人来消费。

数据来源：ESM_Manage 的映射名字表（tools 里已有解析先例可参考），
这里用 `KRS/KRS_Base` 的名字字典 + 归档方案的 label 做交叉核对。
由于内核映射表在运行时组装，这里以**实测能解释的名字集合**为准：
从 `KRS/Data/KRS_Solution/*.lan` 里出现过的算子名，与运行期
`esm.lib.list` 返回的映射名求交。

用法：python -X utf8 tools/placeholder_audit.py [--live]
"""
import glob
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'KRS', 'Data', 'KRS_Solution')
STATES = {'Tractable', 'Pending', 'Untractable', 'TraUntractable'}
STRUCT = {'{', '}', '[', ']', ']['}


def parse(path):
    """返回 [[node...], [node...]]；node = {label, domain, range, state, line}.

    块边界用深度计数切：`{` 深度 0→1 开一个新块，`}` 深度 1→0 收块。
    """
    toks = []
    for no, raw in enumerate(open(path, encoding='utf-8-sig', errors='replace'), 1):
        t = raw.strip()
        if t:
            toks.append((no, t))
    graphs, cur, depth = [], [], 0
    for no, t in toks:
        if t == '{':
            depth += 1
            if depth == 1:
                cur = []
            continue
        if t == '}':
            depth -= 1
            if depth == 0:
                graphs.append(cur)
            continue
        if depth >= 1 and t not in ('[', ']', ']['):
            cur.append((no, t))
    out = []
    for g in graphs:
        nodes = []
        i = 0
        while i < len(g):
            label = g[i][1]
            if label in STATES or label.startswith('('):
                i += 1
                continue
            j = i + 1
            dom = []
            if j < len(g) and g[j][1].startswith('('):
                d = g[j][1].count('(') - g[j][1].count(')')
                dom.append(g[j][1])
                while d > 0 and j + 1 < len(g):
                    j += 1
                    dom.append(g[j][1])
                    d += g[j][1].count('(') - g[j][1].count(')')
                j += 1
            if j + 1 >= len(g):
                break
            rng, st = g[j][1], g[j + 1][1]
            if st not in STATES:
                break
            nodes.append({'label': label, 'domain': ' '.join(dom),
                          'range': rng, 'state': st, 'line': g[i][0]})
            i = j + 2
        out.append(nodes)
    return out


def main():
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import esm_names
    builtin = esm_names.load()
    files = sorted(glob.glob(os.path.join(SRC, '*.lan')))
    # 方案名 ≠ 文件名是常态（候选族 RealCalcToInt* / 筛选族 Filter* /
    # ParadigmEmptyClose→ParadigmEmptyTask 都是这样），判据必须用**图1 首节点
    # 的 label** 而不是文件名。
    provided = set()
    for p in files:
        g = parse(p)
        if g and g[0]:
            provided.add(g[0][0]['label'])
    rows = []
    for p in files:
        stem = os.path.basename(p)[:-4]
        g = parse(p)
        if len(g) < 2:
            continue
        for n in g[1]:
            rows.append((stem, n['label'], n['state'], n['domain'], n['line']))
    print('方案文件 %d，图2 节点 %d' % (len(files), len(rows)))

    from collections import Counter
    pend = [r for r in rows if r[2] == 'Pending']
    print()
    print('=== 判据 1：内建算子被写成 Pending（必须为 0）===')
    bad1 = [r for r in pend if r[1] in builtin]
    for r in bad1:
        print('  ✗ %-32s:%d  %-28s' % (r[0], r[4], r[1]))
    print('  合计 %d' % len(bad1))

    print()
    print('=== 判据 2：Pending 占位的名字既非内建算子、也无方案提供（必须为 0）===')
    bad2 = [r for r in pend if r[1] not in builtin and r[1] not in provided]
    for r in bad2:
        print('  ✗ %-32s:%d  %-28s  ← 没有方案提供这个名字' % (r[0], r[4], r[1]))
    print('  合计 %d' % len(bad2))

    print()
    print('=== 判据 3：同名既是内建算子、又有方案提供（歧义，需人工确认）===')
    amb = sorted(set(r[1] for r in rows if r[1] in builtin and r[1] in provided))
    for nm in amb:
        who = sorted({r[0] for r in rows if r[1] == nm})
        print('  ? %-28s in %s' % (nm, ', '.join(who)))
    print('  合计 %d' % len(amb))

    print()
    print('图2 内建算子的状态分布（直接执行才是对的）:')
    print(' ', dict(Counter(r[2] for r in rows if r[1] in builtin)))
    return 0 if (not bad1 and not bad2) else 1


if __name__ == '__main__':
    sys.exit(main())