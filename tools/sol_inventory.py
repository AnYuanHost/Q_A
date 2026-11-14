# -*- coding: utf-8 -*-
"""精确核对：散文件方案（KRS_Solution/*.lan|*.pi）与其归档档案的一致性。

只有散文件才是"方案源"；库内其余有名对象不是方案。
对每个散文件名 N，在各库中查是否存在 ShowStream==N 的归档根（ws.sol.list 结果里按名匹配）。

用法：python -X utf8 tools/sol_inventory.py
"""
import sys, os, io, json, contextlib, re
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'KRS', 'Data', 'KRS_Solution')


def libs():
    with contextlib.redirect_stdout(io.StringIO()):
        _, rows, _ = epi.call('kbase.list', {}, verbose=False)
    out = []
    for r in rows or []:
        d = dict(r) if isinstance(r, list) else r
        if d.get('context') and d.get('id'):
            out.append(d)
    return out


def sol_list(ctx):
    with contextlib.redirect_stdout(io.StringIO()):
        ok, pay, err = epi.call('ws.sol.list', {'context': ctx}, verbose=False)
    if not ok or not isinstance(pay, dict):
        return []
    return pay.get('solutions') or []


def src_map():
    """name -> {'lan':bool,'pi':bool,'dir':bool}"""
    m = {}
    for f in os.listdir(SRC):
        p = os.path.join(SRC, f)
        if os.path.isdir(p):
            continue
        base, ext = os.path.splitext(f)
        if ext not in ('.lan', '.pi'):
            continue
        e = m.setdefault(base, {'lan': False, 'pi': False})
        e[ext[1:]] = True
    return m


def main():
    sm = src_map()
    subs = {}
    for f in os.listdir(SRC):
        p = os.path.join(SRC, f)
        if os.path.isdir(p):
            subs[f] = sorted(x for x in os.listdir(p))

    L = libs()
    arch = {}   # name -> [(libname, si)]
    for d in L:
        for s in sol_list(d['context']):
            n = (s.get('name') or '').strip()
            if n in sm:
                arch.setdefault(n, []).append((d.get('name'), s.get('archiveSI')))

    print('库 %d / 散文件方案 %d / 子目录 %s' % (len(L), len(sm), list(subs)))
    print()
    print('%-30s %-6s %-6s %-28s' % ('方案名', 'lan', 'pi', '归档'))
    print('-' * 78)
    only_src, ok, multi = [], [], []
    for n in sorted(sm):
        flags = ('Y' if sm[n]['lan'] else '-') + '/' + ('Y' if sm[n]['pi'] else '-')
        rs = arch.get(n)
        if not rs:
            where = '(未归档)'
            only_src.append(n)
        elif len(rs) > 1:
            where = '多库:' + str([r[0] for r in rs])
            multi.append((n, rs))
        else:
            where = '%s @%s' % (rs[0][0], rs[0][1])
            ok.append(n)
        print('%-30s %-6s %-28s' % (n, flags, where))

    print()
    print('== 汇总 ==')
    print('已归档且唯一: %d' % len(ok))
    print('未归档(仅散文件): %d -> %s' % (len(only_src), only_src))
    print('多库重复归档: %d -> %s' % (len(multi), [m[0] for m in multi]))
    miss_pi = [n for n in sm if sm[n]['lan'] and not sm[n]['pi']]
    miss_lan = [n for n in sm if sm[n]['pi'] and not sm[n]['lan']]
    print('有lan无pi: %s' % miss_pi)
    print('有pi无lan: %s' % miss_lan)


if __name__ == '__main__':
    main()