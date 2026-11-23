# -*- coding: utf-8 -*-
"""按显式 entry/context/folder 归档指定方案（绕开 owners 的 slug→entry 反查）。

背景：`ws.sol.archive` 里 ISID 扩尾依赖 `EntryForArchive`，而这个值要么来自
`entry` 参数、要么按 `ctx` 反查 kbase.list；owners 的 `baseId` 是 slug
（"paradigm-syllogism-krs"），拿来当 entry 会变成 0 → `[ISE] gate ... entry=0`
→ 扩尾跳过 → `archive_unreachable`。这里直接把数字传对。

用法：
  python -X utf8 tools/archive_by_entry.py ParadigmSyllogismRun 66200 67 Paradigm_Syllogism_KRS
"""
import contextlib
import io
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

SRC = r'..\..\KRS\Data\KRS_Solution'


def q(op, p, t=240):
    with contextlib.redirect_stdout(io.StringIO()):
        return epi.call(op, p, timeout=t, verbose=False)


def main():
    a = sys.argv[1:]
    if len(a) < 4:
        print(__doc__)
        return 2
    jobs = [(a[i], int(a[i + 1]), int(a[i + 2]), a[i + 3])
            for i in range(0, len(a) - 3, 4)]
    bad = 0
    for nm, entry, ctx, folder in jobs:
        prm = {'lan': SRC + '\\' + nm + '.lan',
               'pi': SRC + '\\' + nm + '.pi',
               'name': nm, 'kbFolder': '..\\..\\KRS\\' + folder,
               'kbOffset': 0, 'entry': entry, 'context': ctx}
        okc, _, errc = q('ws.sol.compile', prm)
        if not okc:
            print('%-28s compile FAIL %s' % (nm, errc))
            bad += 1
            continue
        oka, _, erra = q('ws.sol.archive', prm)
        print('%-28s archive=%s %s' % (nm, oka, erra or ''))
        if not oka:
            bad += 1
    # 回读
    ctxs = {c for _n, _e, c, _f in jobs}
    for ctx in ctxs:
        okL, payL, _ = q('ws.sol.list', {'context': ctx})
        names = {(s.get('name') or ''): (s.get('archiveSI'), s.get('hasLan'), s.get('hasPi'))
                 for s in ((payL or {}).get('solutions') or [])}
        for nm, _e, c, _f in jobs:
            if c == ctx:
                print('  list ctx=%d %-28s %s' % (ctx, nm, names.get(nm)))
    return 0 if bad == 0 else 1


if __name__ == '__main__':
    sys.exit(main())