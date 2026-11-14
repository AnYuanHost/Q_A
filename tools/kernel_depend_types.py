# -*- coding: utf-8 -*-
"""在内核知识库 ctx2 新建两个依赖类型概念对象。

「意向性依赖类型」——某库的意向性对象引用了其他知识库的对象。
「脚本语言依赖类型」——某库的解决方案中使用了其他知识库提供的映射。

用法：python -X utf8 tools/kernel_depend_types.py
"""
import sys, os, io, contextlib, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

ENTRY = 2          # 系统内核知识库
CTX = 2
Q_DISPLAY_ZH = 786464
Q_OF_TYPE = 786462
Q_DOC = 786466
Q_STABLE_ID = 786463

TYPES = [
    ('IntentionalDependencyType', '意向性依赖类型',
     '依赖类型：某知识库的意向性对象引用了其他知识库的对象（跨库 dataXref 引用），'
     '即在意向性层面构成对该库的依赖。'),
    ('ScriptLanguageDependencyType', '脚本语言依赖类型',
     '依赖类型：某知识库下的解决方案（.lan/.pi）使用了其他知识库提供的映射，'
     '即在脚本语言层面构成对该库的依赖。'),
]

MANIFEST = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                        '_kernel_depend_types.json')


def find(rows, name):
    for r in rows or []:
        d = dict(r) if isinstance(r, list) else r
        if (d.get('name') or '') == name:
            return d.get('si')
    return None


def objs():
    with contextlib.redirect_stdout(io.StringIO()):
        ok, rows, _ = epi.call('kbase.objects', {'context': CTX}, verbose=False)
    return rows or []


def main():
    rows = objs()
    out = {}
    for nm, zh, doc in TYPES:
        si = find(rows, nm) or find(rows, zh)
        if si:
            print('exists  %-32s si=%d' % (nm, si))
            out[nm] = si
            continue
        with contextlib.redirect_stdout(io.StringIO()):
            r = epi.call('kb.obj.create', {'entry': ENTRY, 'name': nm}, verbose=False)
        assert r[0] and (r[1] or {}).get('si'), 'create %s failed: %s' % (nm, r[2])
        si = r[1]['si']
        for q, val in ((Q_OF_TYPE, None), (Q_DISPLAY_ZH, zh), (Q_DOC, doc),
                       (Q_STABLE_ID, nm)):
            req = {'entry': ENTRY, 'si': si, 'quality': q}
            if val is None:
                continue
            req['data'] = val
            with contextlib.redirect_stdout(io.StringIO()):
                rr = epi.call('kb.obj.put', req, verbose=False)
            assert rr[0], 'put %s q=%s failed: %s' % (nm, q, rr[2])
        # ShowStream（段基址+4）写中文
        with contextlib.redirect_stdout(io.StringIO()):
            epi.call('kb.obj.put', {'entry': ENTRY, 'si': si,
                                    'quality': (si & 0xFFFF0000) + 4, 'data': zh},
                     verbose=False)
        print('created %-32s si=%d' % (nm, si))
        out[nm] = si
    json.dump(out, open(MANIFEST, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
    print('manifest ->', MANIFEST)


if __name__ == '__main__':
    main()