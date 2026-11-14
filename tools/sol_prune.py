# -*- coding: utf-8 -*-
"""按库清理重复归档根：每 (库,名) 保留 archiveSI 最小的一份，摘除其余根+伴随。

仅做语境摘除（kb.obj.remove）；不删文件（merged 库无逐文件）。
每删一个 SI 前先备份其 kbase.object 快照到 _krs_bak。

用法：python -X utf8 tools/sol_prune.py <context> <name> [keepSI]
"""
import sys, os, io, json, contextlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BAK = os.path.join(ROOT, '_krs_bak', 'pruned_solutions_20261114')


def spans(roots, width=16):
    rng = []
    for r in roots:
        rng += list(range(r, r + width))
    return rng


def main():
    ctx = int(sys.argv[1])
    name = sys.argv[2]
    keep = int(sys.argv[3]) if len(sys.argv) > 3 else None

    with contextlib.redirect_stdout(io.StringIO()):
        ok, pay, _ = epi.call('ws.sol.list', {'context': ctx}, verbose=False)
    hits = [s for s in ((pay or {}).get('solutions') or []) if s.get('name') == name]
    roots = sorted(s.get('archiveSI') for s in hits)
    if len(roots) <= 1:
        print('no dup for %s: %s' % (name, roots))
        return
    if keep is None:
        keep = roots[0]
    dele = [r for r in roots if r != keep]
    print('keep=%d delete roots=%s' % (keep, dele))

    os.makedirs(BAK, exist_ok=True)
    entry = {d['context']: d['id'] for d in
             (dict(r) if isinstance(r, list) else r
              for r in (epi.call('kbase.list', {}, verbose=False)[1] or []))}.get(ctx)
    if not entry:
        print('entry not found for ctx', ctx)
        return
    print('entry=%d' % entry)

    # 备份
    dump = {}
    for si in spans(dele):
        with contextlib.redirect_stdout(io.StringIO()):
            o = epi.call('kbase.object', {'context': ctx, 'si': si}, verbose=False)
        dump[str(si)] = o[1]
    with open(os.path.join(BAK, '%s_%d.json' % (name, ctx)), 'w', encoding='utf-8') as f:
        json.dump(dump, f, ensure_ascii=False, indent=1)
    print('backed up %d objects' % len(dump))

    n = 0
    for si in spans(dele):
        with contextlib.redirect_stdout(io.StringIO()):
            r = epi.call('kb.obj.remove', {'entry': entry, 'si': si}, verbose=False)
        if r[0]:
            n += 1
    print('removed %d/%d' % (n, len(spans(dele))))


if __name__ == '__main__':
    main()