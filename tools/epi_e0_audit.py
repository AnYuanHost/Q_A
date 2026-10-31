# -*- coding: utf-8 -*-
"""E0 audit: duplicate (obj,q) puts — intended vs actually stored."""
import json, glob, collections, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

# live context map by lib name (GBK names from daemon)
_, rows, _ = epi.call('kbase.list', {}, verbose=False)
NAME2 = {r['name']: r for r in rows if isinstance(r, dict)}
# map spec folder name -> live row via manifest entry id instead (names GBK-mangled)
MAN = {}
for f in glob.glob('tools/epi_*_spec.json.manifest.json'):
    m = json.load(open(f, encoding='utf-8'))
    MAN[m['entry']] = m

live_ctx = {r['id']: r['context'] for r in rows if isinstance(r, dict)}

report = []
for f in sorted(glob.glob('tools/epi_*_spec.json')):
    d = json.load(open(f, encoding='utf-8'))
    mf = f + '.manifest.json'
    man = json.load(open(mf, encoding='utf-8')) if os.path.exists(mf) else {}
    entry = man.get('entry')
    ctx = live_ctx.get(entry)
    si_map = man.get('si', {})
    # name->si for objects in this lib: build name table via manifest si + names are spec 'name' field
    idname = {o['id']: o['name'] for o in d['objects']}
    name2si = {idname[k]: v for k, v in si_map.items() if k in idname}
    groups = collections.defaultdict(list)
    for p in d.get('puts', []):
        groups[(p['obj'], p['q'])].append({k: v for k, v in p.items() if k not in ('obj', 'q')})
    for (ob, q), vals in groups.items():
        if len(vals) < 2:
            continue
        si = name2si.get(idname.get(ob, ob))
        stored = None
        if ctx and si:
            _, obj, _ = epi.call('kbase.object', {'context': ctx, 'si': si}, verbose=False)
            for pr in (obj or {}).get('pairs', []):
                if pr.get('q') == q:
                    stored = pr.get('m')
        report.append({'spec': f, 'obj': idname.get(ob, ob), 'q': q,
                       'si': si, 'ctx': ctx, 'intended': vals, 'stored': stored})
json.dump(report, open('tools/e0_dup_report.json', 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
for r in report:
    st = (r['stored'] or {}).get('v')
    print('%s | %s q=%s si=%s | intended=%d -> stored=%s' % (
        r['spec'].split('/')[-1], r['obj'], r['q'], r['si'], len(r['intended']), st))
print('TOTAL %d groups' % len(report))
