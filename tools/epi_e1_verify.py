# -*- coding: utf-8 -*-
"""E1 verification: traverse clock-case network per design §5.1 acceptance."""
import json, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

man = {}
for n in ('epi_i0_spec.json', 'epi_i1_spec.json', 'epi_i2_spec.json',
          'epi_b0_spec.json', 'epi_b2_spec.json'):
    m = json.load(open('tools/%s.manifest.json' % n, encoding='utf-8'))
    man[n.split('_')[1]] = m

CTX = {}
_, rows, _ = epi.call('kbase.list', {}, verbose=False)
for r in rows:
    if isinstance(r, dict):
        CTX[r['id']] = r['context']
        if r['id'] in (66003, 66009, 66015):
            print('LIB entry=%s ctx=%s name=%s objs=%s deps=%s'
                  % (r['id'], r['context'], r['name'],
                     r.get('objects'), r.get('depends')))

I0E, I1E, I2E = man['i0']['entry'], man['i1']['entry'], man['i2']['entry']
S = {k: v['si'] for k, v in man.items()}

def obj(entry, si):
    _, o, err = epi.call('kbase.object',
                         {'context': CTX[entry], 'si': si}, verbose=False)
    assert o, 'read %s/%s: %s' % (entry, si, err)
    return o

def slots(o):
    return {p['q']: p.get('m') for p in o.get('pairs', [])}

def mat(m):
    if not m:
        return None
    return m.get('v') if m.get('t') == 'bytes' else m

def show(label, o, qs=None):
    sl = slots(o)
    print('\n[%s] %s' % (label, o.get('name')))
    for q, m in sorted(sl.items()):
        if qs and q not in qs:
            continue
        print('   q=%s -> %s' % (q, mat(m)))

i0, i1, i2 = S['i0'], S['i1'], S['i2']

# --- acceptance 1: 主体当时相信什么、依据什么？ -> J1 + E1 ---
print('\n=== 验收1：主体当时相信什么、依据什么 ===')
j1 = obj(I2E, i2['epi:case:clock:j1'])
sl = slots(j1)
print('J1 命题 xref ->', mat(sl[i0['epi:intent:q:jdg-proposition']]))
print('J1 态度 xref ->', mat(sl[i0['epi:intent:q:jdg-attitude']]))
basis_set = sl[i0['epi:intent:q:jdg-basis']]['v']
bs = obj(I2E, basis_set)
first = slots(bs)[786528]['v']           # first-item
it = obj(I2E, first)
e1_si = slots(it)[786529]['v']           # member-value
e1 = obj(I2E, e1_si)
show('J1 依据成员 E1', e1,
     {i0['epi:intent:q:ev-content'], i0['epi:intent:q:ev-source'],
      i0['epi:intent:q:ev-scope']})

# --- acceptance 2: 后来哪些依据失效？ -> weakening rel ---
print('\n=== 验收2：削弱关系实例 ===')
rw = obj(I2E, i2['epi:case:clock:rel-weaken'])
show('rel-weaken', rw,
     {786483, 786484, 786485, 786486,
      i0['epi:intent:q:rel-criterion'], i0['epi:intent:q:rel-situation']})

# --- acceptance 3: 修正后是否仍是同一命题？ ---
print('\n=== 验收3：命题身份 vs 判断版本 ===')
j2 = obj(I2E, i2['epi:case:clock:j2'])
p1 = mat(slots(j1)[i0['epi:intent:q:jdg-proposition']])
p2 = mat(slots(j2)[i0['epi:intent:q:jdg-proposition']])
print('J1 proposition:', p1)
print('J2 proposition:', p2)
print('同一命题:', p1 == p2)
print('J2 态度 ->', mat(slots(j2)[i0['epi:intent:q:jdg-attitude']]))
rev = obj(I2E, i2['epi:case:clock:rev1'])
show('rev1', rev, {i0['epi:intent:q:rev-before'],
                   i0['epi:intent:q:rev-after'],
                   i0['epi:intent:q:rev-trigger'],
                   i0['epi:intent:q:rev-reason']})

# --- 核心验证：对象作质性（B2 概念在 q 位） ---
print('\n=== 核心验证：J1 上 B2 概念对象作质性 ===')
B2K, B2J = 917512, 917515
sl = slots(j1)
for qsi, label in ((B2K, 'knowledge'), (B2J, 'justification')):
    m = sl.get(qsi)
    assert m, 'concept-quality slot missing: %s' % qsi
    asm = obj(I2E, m['v'])
    asl = slots(asm)
    print('q=%s (%s概念) -> %s' % (qsi, label, asm.get('name')))
    print('   结论:', mat(asl[i0['epi:intent:q:asm-conclusion']]))

# --- I0 规则对象回读 ---
print('\n=== I0 质性使用规则 ===')
for rid in ('epi:intent:rule:concept-knowledge',
            'epi:intent:rule:concept-justification',
            'epi:intent:rule:subject-viewpoint'):
    r = obj(I0E, i0[rid])
    rsl = slots(r)
    print('%s: 质性=%s 宿主=%s 质料类型=%s 基数=%s'
          % (r.get('name'),
             mat(rsl[i0['epi:intent:q:rule-quality']]),
             mat(rsl[i0['epi:intent:q:rule-host-type']]),
             mat(rsl[i0['epi:intent:q:rule-material-type']]),
             mat(rsl[i0['epi:intent:q:rule-cardinality']])))

# --- 案例根成员链 ---
print('\n=== 案例根成员链 ===')
root = obj(I1E, i1['epi:case:clock:root'])
ms = slots(root)[i0['epi:intent:q:case-member']]['v']
cur = slots(obj(I1E, ms)).get(786528)
names = []
while cur:
    it = obj(I1E, cur['v'])
    isl = slots(it)
    mv = isl[786529]
    if mv.get('t') in ('si','xref'):
        names.append(obj(I1E, mv['v']).get('name'))
    cur = isl.get(786530)
print('成员(%d):' % len(names), names)
print('\nALL OK')
