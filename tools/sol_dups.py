# -*- coding: utf-8 -*-
"""精确列出重复归档：按 (库, 名字) 统计归档根数量，>1 即重复（同一方案被归档多次）。

用法：python -X utf8 tools/sol_dups.py
"""
import sys, os, io, contextlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'KRS', 'Data', 'KRS_Solution')


def src_names():
    s = set()
    for f in os.listdir(SRC):
        if os.path.isfile(os.path.join(SRC, f)) and f.endswith(('.lan', '.pi')):
            s.add(os.path.splitext(f)[0])
    return s


def libs():
    with contextlib.redirect_stdout(io.StringIO()):
        _, rows, _ = epi.call('kbase.list', {}, verbose=False)
    return [dict(r) if isinstance(r, list) else r for r in (rows or [])
            if (dict(r) if isinstance(r, list) else r).get('context')]


def main():
    sn = src_names()
    tot = 0
    print('%-28s %-16s %-6s %s' % ('方案名', '库', '份数', 'archiveSI 列表'))
    print('-' * 88)
    for d in libs():
        with contextlib.redirect_stdout(io.StringIO()):
            ok, pay, _ = epi.call('ws.sol.list', {'context': d['context']}, verbose=False)
        sol = (pay or {}).get('solutions') or [] if isinstance(pay, dict) else []
        by = {}
        for s in sol:
            n = (s.get('name') or '').strip()
            if n in sn:
                by.setdefault(n, []).append(s.get('archiveSI'))
        for n, sis in sorted(by.items()):
            if len(sis) > 1:
                tot += len(sis) - 1
                print('%-28s %-16s %-6d %s' % (n, d.get('name'), len(sis), sorted(sis)))
    print('-' * 88)
    print('多余归档根总数（应清理）: %d' % tot)


if __name__ == '__main__':
    main()