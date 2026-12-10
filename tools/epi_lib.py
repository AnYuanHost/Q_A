# -*- coding: utf-8 -*-
"""Declarative KRS builder for the epistemology KB group (per plan doc).

Usage:
  python -X utf8 tools/epi_lib.py <spec.json>
Spec = {"lib": {"name","folder","offset"}, "objects": [...], "puts": [...]}
Manifest (logical-id -> SI) is written to <spec>.manifest.json; reruns are
idempotent: existing objects (matched by ShowStream name) are reused.
"""
import json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi


def find_entry(name):
    _, rows, _ = epi.call('kbase.list', {}, verbose=False)
    for r in rows or []:
        if isinstance(r, dict) and r.get('name') == name:
            return r
    return None


def ensure_lib(spec):
    lib = spec['lib']
    row = find_entry(lib['name'])
    if row:
        return row['id'], row['context']
    params = {
        'name': lib['name'],
        'folder': lib['folder'],
        'offset': lib['offset'],
    }
    if lib.get('depends'):
        params['depends'] = list(lib['depends'])
    ok, pay, err = epi.call('assist.kb.create', params, verbose=False)
    assert ok, 'kb.create failed: %s' % err
    row = find_entry(lib['name'])
    assert row, 'lib not in kbase.list after create'
    return row['id'], row['context']


def list_objects(context, by_sid=False):
    _, rows, _ = epi.call('kbase.objects', {'context': context}, verbose=False)
    out = {}
    for r in rows or []:
        if isinstance(r, dict) and r.get('name'):
            out[r['name']] = r['si']
    if by_sid:
        for r in rows or []:
            if not isinstance(r, dict) or not r.get('si'):
                continue
            _, obj, _ = epi.call('kbase.object',
                                 {'context': context, 'si': r['si']},
                                 verbose=False)
            for pr in (obj or {}).get('pairs', []):
                m = pr.get('m') or {}
                if pr.get('q') == 786463 and m.get('t') == 'bytes':
                    out.setdefault(m.get('v'), r['si'])
    return out


def ensure_obj(entry, existing, name):
    if name in existing:
        return existing[name], False
    ok, pay, err = epi.call('kb.obj.create', {'entry': entry, 'name': name},
                            verbose=False)
    assert ok and isinstance(pay, dict) and pay.get('si'), \
        'obj.create %s failed: %s' % (name, err)
    existing[name] = pay['si']
    return pay['si'], True


def put(entry, si, spec_put):
    req = {'entry': entry, 'si': si, 'quality': spec_put['q']}
    if 'dataSI' in spec_put:
        req['dataSI'] = spec_put['dataSI']
    elif 'dataXref' in spec_put:
        req['dataXref'] = spec_put['dataXref']
    elif 'dataUInt' in spec_put:
        req['dataUInt'] = spec_put['dataUInt']
    elif 'dataBool' in spec_put:
        req['dataBool'] = spec_put['dataBool']
    else:
        req['data'] = spec_put.get('data', '')
    ok, pay, err = epi.call('kb.obj.put', req, verbose=False)
    assert ok, 'put si=%s q=%s failed: %s' % (si, spec_put['q'], err)


def run(spec_path):
    spec = json.load(open(spec_path, encoding='utf-8'))
    entry, context = ensure_lib(spec)
    print('lib=%s entry=%s context=%s' % (spec['lib']['name'], entry, context))

    existing = list_objects(context, by_sid=True)
    manifest_path = spec_path + '.manifest.json'
    manifest = {}
    if os.path.exists(manifest_path):
        raw_manifest = json.load(open(manifest_path, encoding='utf-8'))
        while isinstance(raw_manifest, dict) and isinstance(raw_manifest.get('si'), dict):
            raw_manifest = raw_manifest['si']
        if isinstance(raw_manifest, dict):
            manifest = {
                k: v for k, v in raw_manifest.items()
                if isinstance(v, int) and k not in ('entry', 'context', 'offset')
            }

    si_of = dict(existing)
    created = 0
    for ob in spec.get('objects', []):
        si, new = ensure_obj(entry, si_of, ob['name'])
        manifest[ob.get('id', ob['name'])] = si
        created += new

    # E0 契约：同一 (obj,q) 只允许一个质料；多值关系必须用集合对象
    seen = set()
    for p in spec.get('puts', []):
        k = (p['obj'], str(p['q']))
        assert k not in seen,             'duplicate put (obj,q)=%s —— 改用 epi:set:* 集合对象' % (k,)
        seen.add(k)
    nput = 0
    for p in spec.get('puts', []):
        src = si_of.get(p['obj'])
        assert src, 'unknown obj %s' % p['obj']
        q = p['q']
        if isinstance(q, str):
            q = si_of.get(q)
            assert q, 'unknown quality obj %s' % p['q']
        pp = dict(p)
        pp['q'] = q
        if 'dataSI' in pp and isinstance(pp['dataSI'], str):
            pp['dataSI'] = si_of[pp['dataSI']]
        put(entry, src, pp)
        nput += 1

    json.dump({'entry': entry, 'context': context,
               'offset': spec['lib']['offset'], 'si': manifest},
              open(manifest_path, 'w', encoding='utf-8'),
              ensure_ascii=False, indent=1)
    print('objects=%d (+%d) puts=%d manifest=%s'
          % (len(si_of), created, nput, manifest_path))
    nloc = localize(context, entry)
    print('localized=%d' % nloc)


def localize(context, entry):
    '''ShowStream 中文化：display-zh(786464) 有值者把名称槽(段基址+4)改为中文；
    对象缺名称槽时 put 即补建。返回改写数。'''
    _, rows, _ = epi.call('kbase.objects', {'context': context}, verbose=False)
    n = 0
    for r in rows or []:
        if not isinstance(r, dict) or not r.get('si'):
            continue
        si = r['si']
        _, obj, _ = epi.call('kbase.object',
                             {'context': context, 'si': si}, verbose=False)
        zh = None
        for pr in (obj or {}).get('pairs', []):
            m = pr.get('m') or {}
            if pr.get('q') == 786464 and m.get('t') == 'bytes' and m.get('v'):
                zh = m['v']
        if not zh or zh == r.get('name'):
            continue
        ok, _, err = epi.call('kb.obj.put', {
            'entry': entry, 'si': si,
            'quality': (si & 0xFFFF0000) + 4, 'data': zh}, verbose=False)
        assert ok, 'localize si=%s failed: %s' % (si, err)
        n += 1
    return n


if __name__ == '__main__':
    run(sys.argv[1])
