# -*- coding: utf-8 -*-
"""审计 .pi 参数声明：同一个 SuperIndex 被不同方案声明成不同类型。

背景（期六十三）：CalcCompute 的 AInS/BInS/OpInS 声明为 Common，而写入方
CalculatorStart 的 AOutS/BOutS/OpOutS 是 Login，且共用同一组 SI。
Common 直接从 EES 读该位置的原始结构字节，只有 Login 才经环境项拿到值，
于是读取侧拿到垃圾，投递出一个完全不相关的任务键。

判据：一个 SuperIndex 同时出现在多个 .pi 里时，两侧的末尾类型词
（Login / Common）必须一致。

用法：
  python tools/pi_si_type_audit.py            # 只报告冲突
  python tools/pi_si_type_audit.py --all      # 连非冲突的 SI 也列出
"""
import os
import re
import sys
from collections import defaultdict

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PI_DIR = os.path.join(ROOT, 'KRS', 'Data', 'KRS_Solution')

# 形如：AOutS SuperIndex 917520 Unlimited Login
RE_ROW = re.compile(r'^(\S+)\s+(\S+)\s+(\S+)\s+(\S+)\s+(\S+)\s*$')


def parse_pi(path):
    """返回 [(name, type, si, loginout)]，只取 SuperIndex 行。"""
    out = []
    with open(path, 'r', encoding='utf-8', errors='replace') as f:
        for ln in f:
            ln = ln.strip()
            if not ln or ln.startswith('#'):
                continue
            m = RE_ROW.match(ln)
            if not m:
                continue
            name, typ, si, _unlimited, loginout = m.groups()
            if typ != 'SuperIndex':
                continue
            try:
                si_v = int(si)
            except ValueError:
                continue
            if si_v == 0:
                continue
            out.append((name, si_v, loginout))
    return out


def main():
    show_all = '--all' in sys.argv
    # si -> [(stem, name, loginout)]
    owners = defaultdict(list)
    files = sorted(x for x in os.listdir(PI_DIR) if x.endswith('.pi'))
    for fn in files:
        stem = fn[:-3]
        for name, si, loginout in parse_pi(os.path.join(PI_DIR, fn)):
            owners[si].append((stem, name, loginout))

    conflicts = []
    for si, lst in sorted(owners.items()):
        kinds = {k for _s, _n, k in lst}
        if len(kinds) > 1:
            conflicts.append((si, lst))

    print('scanned %d .pi files, %d distinct SuperIndex values'
          % (len(files), len(owners)))

    if not conflicts:
        print('no Login/Common conflicts')
    else:
        print('\n== %d SuperIndex declared with MIXED types ==' % len(conflicts))
        for si, lst in conflicts:
            print('\nSI %d:' % si)
            for stem, name, kind in lst:
                print('  %-28s %-18s %s' % (stem, name, kind))

    if show_all:
        print('\n== all SuperIndex ==')
        for si, lst in sorted(owners.items()):
            kinds = sorted({k for _s, _n, k in lst})
            names = ', '.join('%s:%s' % (s, n) for s, n, _k in lst)
            print('SI %-8d [%s] %s' % (si, '/'.join(kinds), names))

    return 1 if conflicts else 0


if __name__ == '__main__':
    sys.exit(main())