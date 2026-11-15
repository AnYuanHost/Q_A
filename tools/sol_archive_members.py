# -*- coding: utf-8 -*-
"""精确解析每个归档根的伴随对象：读根的 pairs 里所有 si 引用，推出该归档的真实成员。

用法：python -X utf8 tools/sol_archive_members.py <context> <rootSI> [rootSI...]
"""
import sys, os, io, contextlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi


def obj_of(ctx, si):
    with contextlib.redirect_stdout(io.StringIO()):
        ok, o, _ = epi.call('kbase.object', {'context': ctx, 'si': si}, verbose=False)
    return o if ok else None


def main():
    ctx = int(sys.argv[1])
    roots = [int(x) for x in sys.argv[2:]]
    for r in roots:
        o = obj_of(ctx, r)
        name = (o or {}).get('name')
        pairs = (o or {}).get('pairs') or []
        refs = []
        for p in pairs:
            m = p.get('m') or {}
            if m.get('t') == 'si':
                refs.append(m.get('v'))
        print('root %-8d name=%-20s pairs=%d refs=%s' % (r, name, len(pairs), refs))


if __name__ == '__main__':
    main()