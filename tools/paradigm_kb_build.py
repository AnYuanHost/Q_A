# -*- coding: utf-8 -*-
"""管理范式知识库群（P01–P03）建库驱动：按依赖顺序建库并回读验收。

P02/P03 的 depends 需要 P01/P02 的真实登记 entry，而 entry 由内核在
assist.kb.create 时分配，所以不能一次写死——本脚本串三步：
  P01 → 读 entry → 写 P02 spec → 建 P02 → 读 entry → 写 P03 spec → 建 P03

用法：
  python -X utf8 tools/paradigm_kb_build.py          # 建库（幂等）
  python -X utf8 tools/paradigm_kb_build.py --check  # 只回读验收，不建库
"""
import io, json, os, sys, contextlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi
import epi_lib
import paradigm_kb_gen as gen

HERE = os.path.dirname(os.path.abspath(__file__))
LIBS = [
    ('paradigm_p01_spec.json', '范式本体知识库', 0x3E0000),
    ('paradigm_p02_spec.json', '范式登记知识库', 0x3F0000),
    ('paradigm_p03_spec.json', '范式调度知识库', 0x400000),
]


def quiet():
    return contextlib.redirect_stdout(io.StringIO())


def entry_of(name):
    with quiet():
        ok, rows, _ = epi.call('kbase.list', {}, verbose=False)
    for r in rows or []:
        if isinstance(r, dict) and r.get('name') == name:
            return r
    return None


def build_one(spec, fn):
    p = gen.write_spec(fn, spec)
    with quiet():
        epi_lib.run(p)
    man = json.load(open(p + '.manifest.json', encoding='utf-8'))
    return man


def check():
    bad = 0
    for fn, name, off in LIBS:
        r = entry_of(name)
        if not r:
            print('MISS %s（未建库）' % name)
            bad += 1
            continue
        with quiet():
            ok, objs, _ = epi.call('kbase.objects', {'context': r['context']}, verbose=False)
        sis = [o['si'] for o in (objs or []) if isinstance(o, dict) and o.get('si')]
        base = (min(sis) & 0xFFFF0000) if sis else 0
        print('%-12s entry=%-6s ctx=%-5s objects=%-4s base=0x%06X depends=%s'
              % (name, r['id'], r['context'], len(sis), base, r.get('depends')))
        if base != off:
            print('  WARN 段基址 0x%06X != 设计 0x%06X' % (base, off))
            bad += 1
        if not r.get('depends'):
            print('  WARN 依赖未登记')
            bad += 1
    return bad


def main():
    if '--check' in sys.argv:
        return 1 if check() else 0

    man1 = build_one(gen.build_p01(), 'paradigm_p01_spec.json')
    print('P01 entry=%s objects=%d' % (man1['entry'], len(man1['si'])))

    man2 = build_one(gen.build_p02(man1['entry']), 'paradigm_p02_spec.json')
    print('P02 entry=%s objects=%d' % (man2['entry'], len(man2['si'])))

    man3 = build_one(gen.build_p03(man1['entry'], man2['entry']),
                     'paradigm_p03_spec.json')
    print('P03 entry=%s objects=%d' % (man3['entry'], len(man3['si'])))

    print('')
    return 1 if check() else 0


if __name__ == '__main__':
    sys.exit(main())