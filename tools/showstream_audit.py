# -*- coding: utf-8 -*-
"""检查各知识库意向性对象的 ShowStream（显示名）汉化情况。

数据来源：
  - kbase.objects {context} → 每个对象的 name 字段即 ShowStream（段基址+4）
  - kbase.object {context,si} → pairs 里取 786464(中文显示名) 与 ShowStream 槽比对

分三档判定：
  A 已汉化     ShowStream 含中文
  B 待汉化     有 786464 中文值，但 ShowStream 不是它（或为空）
  C 无中文源   无 786464，ShowStream 为英文/空（不属"未汉化"，需补中文源才有意义）

用法：
  python -X utf8 tools/showstream_audit.py            # 全库普查（快，仅 A/C 分档）
  python -X utf8 tools/showstream_audit.py --deep     # 深查 B（逐对象取 pairs，慢）
  python -X utf8 tools/showstream_audit.py --deep --lib 三段论逻辑知识库
  python -X utf8 tools/showstream_audit.py --deep --fix   # 把 B 改写成中文
"""
import sys, os, io, contextlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

Q_SHOWSTREAM_REL = 4
Q_DISPLAY_ZH = 786464


def has_cjk(s):
    for ch in s or '':
        o = ord(ch)
        if 0x4E00 <= o <= 0x9FFF or 0x3400 <= o <= 0x4DBF:
            return True
    return False


def libs(only=None):
    with contextlib.redirect_stdout(io.StringIO()):
        _, rows, _ = epi.call('kbase.list', {}, verbose=False)
    out = [dict(r) if isinstance(r, list) else r for r in (rows or [])]
    out = [d for d in out if d.get('context')]
    if only:
        out = [d for d in out if str(d.get('id')) == str(only) or d.get('name') == only]
    return out


def objs(ctx):
    with contextlib.redirect_stdout(io.StringIO()):
        ok, rows, _ = epi.call('kbase.objects', {'context': ctx}, verbose=False)
    return rows or []


def obj_of(ctx, si):
    with contextlib.redirect_stdout(io.StringIO()):
        ok, o, _ = epi.call('kbase.object', {'context': ctx, 'si': si}, verbose=False)
    return o if ok else None


def main():
    deep = '--deep' in sys.argv
    fix = '--fix' in sys.argv
    only = None
    if '--lib' in sys.argv:
        only = sys.argv[sys.argv.index('--lib') + 1]

    L = libs(only)
    rows_out = []
    tot = a = b = c = 0
    detail = []
    for d in L:
        ctx = d['context']
        rows = objs(ctx)
        na = nb = nc = 0
        pend = []
        for r in rows:
            if not isinstance(r, dict) or not r.get('si'):
                continue
            nm = r.get('name') or ''
            tot += 1
            if not nm:
                nc += 1
                continue
            if has_cjk(nm):
                na += 1
                continue
            nc += 1
            if deep:
                o = obj_of(ctx, r['si'])
                zh = None
                cur = nm
                for p in ((o or {}).get('pairs') or []):
                    m = p.get('m') or {}
                    if p.get('q') == Q_DISPLAY_ZH and m.get('t') == 'bytes':
                        zh = m.get('v') or ''
                    if p.get('q') == (r['si'] & 0xFFFF0000) + Q_SHOWSTREAM_REL \
                            and m.get('t') == 'bytes':
                        cur = m.get('v') or ''
                if zh and cur != zh:
                    nb += 1
                    nc -= 1
                    pend.append((r['si'], cur, zh))
        a += na
        b += nb
        c += nc
        rows_out.append((d.get('name'), d.get('id'), ctx, len(rows), na, nb, nc))
        if pend:
            detail.append((d.get('name'), pend))

    hdr = '%-26s %-7s %-6s %-6s %-8s %s' % ('知识库', 'id', '对象', '已汉化', '待汉化', '无中文名')
    print(hdr)
    print('-' * 84)
    for nm, i, ctx, n, na, nb, nc in rows_out:
        print('%-26s %-7s %-6d %-6d %-8d %d' % (str(nm)[:26], i, n, na, nb, nc))
    print('-' * 84)
    print('合计：对象 %d，已汉化 %d，待汉化 %d，无中文名 %d'
          % (tot, a, b if deep else 0, c))
    if not deep:
        print('（"待汉化"需 --deep 逐对象比对 786464 才能判定；上方"无中文名"= ShowStream 不含中文）')

    if detail:
        print()
        print('== 待汉化明细 ==')
        for nm, pend in detail[:6]:
            print(' [%s] %d 条' % (nm, len(pend)))
            for si, cur, zh in pend[:8]:
                print('   si=%-9d 现=%-26s 应=%s' % (si, str(cur)[:26], str(zh)[:26]))

    if fix and deep:
        print()
        print('== 修复 ==')
        for d in L:
            n = localize(d['context'], d['id'])
            if n:
                print('  %-26s 改写 %d' % (d.get('name'), n))


def localize(ctx, entry):
    n = 0
    for r in objs(ctx):
        if not isinstance(r, dict) or not r.get('si'):
            continue
        si = r['si']
        o = obj_of(ctx, si)
        if not o:
            continue
        zh = None
        for p in ((o or {}).get('pairs') or []):
            m = p.get('m') or {}
            if p.get('q') == Q_DISPLAY_ZH and m.get('t') == 'bytes':
                zh = m.get('v') or ''
        if not zh or (o.get('name') or '') == zh:
            continue
        with contextlib.redirect_stdout(io.StringIO()):
            r2 = epi.call('kb.obj.put', {
                'entry': entry, 'si': si,
                'quality': (si & 0xFFFF0000) + Q_SHOWSTREAM_REL, 'data': zh},
                verbose=False)
        if r2[0]:
            n += 1
    return n


if __name__ == '__main__':
    main()