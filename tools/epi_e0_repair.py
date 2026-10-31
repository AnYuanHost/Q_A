# -*- coding: utf-8 -*-
"""E0 repair: set-model schema in B0 + chain-set repair for dup groups."""
import json, glob, sys, os, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

B0_ENTRY, B0_CTX = 65791, 10
_, rows, _ = epi.call('kbase.list', {}, verbose=False)
live_ctx = {r['id']: r['context'] for r in rows if isinstance(r, dict)}
_, objs0, _ = epi.call('kbase.objects', {'context': B0_CTX}, verbose=False)
name2si = {o['name']: o['si'] for o in objs0 if isinstance(o, dict) and o.get('name')}

def ensure_obj(entry, name):
    _, objs, _ = epi.call('kbase.objects', {'context': live_ctx[entry]}, verbose=False)
    for o in objs or []:
        if isinstance(o, dict) and o.get('name') == name:
            return o['si']
    ok, pay, err = epi.call('kb.obj.create', {'entry': entry, 'name': name}, verbose=False)
    assert ok, 'create %s: %s' % (name, err)
    return pay['si']

def put(entry, si, q, **kw):
    req = {'entry': entry, 'si': si, 'quality': q}
    req.update(kw)
    ok, _, err = epi.call('kb.obj.put', req, verbose=False)
    assert ok, 'put %s q=%s: %s' % (si, q, err)

SCHEMA = [('epi:type:set', '集合类型'), ('epi:type:set-item', '集合项类型'),
          ('epi:q:first-item', '首项'), ('epi:q:member-value', '成员值'),
          ('epi:q:next-item', '下一项')]
QS = {}
for sid, zh in SCHEMA:
    si = ensure_obj(B0_ENTRY, sid)
    QS[sid.split(':')[-1]] = si
    put(B0_ENTRY, si, 786463, data=sid)          # stable-id
    put(B0_ENTRY, si, 786464, data=zh)           # display-zh
    put(B0_ENTRY, si, (si & 0xFFFF0000) + 4, data=zh)  # ShowStream
print('schema:', QS)

# set-object meta qualities: of-type 786462, stable-id 786463, display-zh 786464
T_SET, T_ITEM = QS['set'], QS['set-item']
Q_FIRST, Q_VAL, Q_NEXT = QS['first-item'], QS['member-value'], QS['next-item']

reps = json.load(open('tools/e0_dup_report.json', encoding='utf-8'))
for r in reps:
    spec = json.load(open(r['spec'], encoding='utf-8'))
    man = json.load(open(r['spec'] + '.manifest.json', encoding='utf-8'))
    entry = man['entry']
    idname = {o['id']: o['name'] for o in spec['objects']}
    host_si = r['si']
    q = r['q']
    set_sid = 'epi:set:%s:%s' % (r['obj'], q)
    L = ensure_obj(entry, set_sid)
    put(entry, L, 786462, dataXref='%d %d' % (B0_ENTRY, T_SET))
    put(entry, L, 786463, data=set_sid)
    put(entry, L, 786464, data='%s·多值集合' % r['obj'].split(':')[-1])
    prev = None
    members = []
    for i, v in enumerate(r['intended']):
        msid = '%s#%d' % (set_sid, i)
        M = ensure_obj(entry, msid)
        put(entry, M, 786462, dataXref='%d %d' % (B0_ENTRY, T_ITEM))
        put(entry, M, 786463, data=msid)
        if 'dataXref' in v:
            put(entry, M, Q_VAL, dataXref=v['dataXref'])
        elif 'dataSI' in v:
            tgt = v['dataSI']
            tgt_si = man['si'].get({o['id']: o['id'] for o in spec['objects']}.get(tgt, tgt)) or man['si'].get(tgt)
            put(entry, M, Q_VAL, dataSI=tgt_si)
        elif 'data' in v:
            put(entry, M, Q_VAL, data=v['data'])
        if prev:
            put(entry, prev, Q_NEXT, dataSI=M)
        else:
            put(entry, L, Q_FIRST, dataSI=M)
        prev = M
        members.append(M)
    put(entry, host_si, q, dataSI=L)
    print('repaired %s -> set %s (%d members)' % (r['obj'], L, len(members)))
