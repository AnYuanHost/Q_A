# -*- coding: utf-8 -*-
"""从 ESM_Manage 的映射注册表静态提取"内核内建算子名"。

原理：`ESM_Manage_Lib.cpp` 里每个内建算子有两处登记——
    GetEleOrder(ESM_Lib_Manage,    <idx>).KeySpace = (char*)&<Map>;
    memcpy_s(GetEleOrder(ESM_Lib_NameOrder, <idx>).KeySpace, ..., (char*)"<Name>", ...);
按 idx 配对即可得到「能被映射表解释的名字」全集。

这条集合是审阅解决方案的判据：图2 里若是内建算子名，就该直接执行；
若还想让它"挂成占位等子方案"，那就是错的。

用法：python -X utf8 tools/esm_names.py        # 打印全部
      python -X utf8 tools/esm_names.py --check file.lan ...
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'ESM_Manage', 'h.cpp', 'ESM_Manage_Lib.cpp')

RE_IMPL = re.compile(r'GetEleOrder\(ESM_Lib_Manage,\s*(\d+)\)\.KeySpace\s*=\s*\(char\*\)&(\w+)')
RE_NAME = re.compile(r'GetEleOrder\(ESM_Lib_NameOrder,\s*(\d+)\)\.KeySpace,\s*\d+,\s*\(char\*\)"([^"]+)"')


def load():
    impl, name = {}, {}
    with open(SRC, encoding='utf-8', errors='ignore') as f:
        for line in f:
            m = RE_IMPL.search(line)
            if m:
                impl[int(m.group(1))] = m.group(2)
                continue
            m = RE_NAME.search(line)
            if m:
                name[int(m.group(1))] = m.group(2)
    out = {}
    for idx, nm in name.items():
        out[nm] = impl.get(idx, '')
    return out


def main():
    builtin = load()
    print('内建算子名 %d 个' % len(builtin))
    if '--check' in sys.argv:
        files = [a for a in sys.argv[1:] if not a.startswith('--')]
        sys.path.insert(0, os.path.join(ROOT, 'tools'))
        import placeholder_audit as PA
        bad = 0
        for p in files:
            stem = os.path.basename(p)[:-4]
            g = PA.parse(p)
            if len(g) < 2:
                continue
            for n in g[1]:
                if n['label'] in builtin:
                    print('%-34s:%d  %-28s  内建算子（%s）不该作为启发节点'
                          % (stem, n['line'], n['label'], builtin[n['label']]))
                    bad += 1
        print('可疑节点 %d 个' % bad)
        return 0 if bad == 0 else 1
    for nm in sorted(builtin):
        print('  %-40s %s' % (nm, builtin[nm]))
    return 0


if __name__ == '__main__':
    sys.exit(main())