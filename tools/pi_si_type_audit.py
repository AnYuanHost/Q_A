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
    """返回 (superindex_rows, string_rows)。

    superindex_rows: [(name, si, loginout)]  键 = SuperIndex 数值
    string_rows:     [(name, key, loginout)] 键 = 参数字面量名，同一个
                     名字在多个 .pi 里出现时类型也必须一致（写入方 Login、
                     读取方 Common 会读到结构字节）。
    """
    si_out, str_out = [], []
    with open(path, 'r', encoding='utf-8', errors='replace') as f:
        for ln in f:
            ln = ln.strip()
            if not ln or ln.startswith('#'):
                continue
            m = RE_ROW.match(ln)
            if not m:
                continue
            name, typ, key, _unlimited, loginout = m.groups()
            if typ == 'SuperIndex':
                try:
                    si_v = int(key)
                except ValueError:
                    continue
                if si_v == 0:
                    continue
                si_out.append((name, si_v, loginout))
            elif typ == 'String':
                if not key:
                    continue
                str_out.append((name, key, loginout))
    return si_out, str_out


def main():
    show_all = '--all' in sys.argv
    # si -> [(stem, name, loginout)]；strkey -> 同上
    owners = defaultdict(list)
    strowners = defaultdict(list)
    files = sorted(x for x in os.listdir(PI_DIR) if x.endswith('.pi'))
    for fn in files:
        stem = fn[:-3]
        si_rows, str_rows = parse_pi(os.path.join(PI_DIR, fn))
        for name, si, loginout in si_rows:
            owners[si].append((stem, name, loginout))
        for name, key, loginout in str_rows:
            strowners[key].append((stem, name, loginout))

    conflicts = []
    for si, lst in sorted(owners.items()):
        kinds = {k for _s, _n, k in lst}
        if len(kinds) > 1:
            conflicts.append((si, lst))

    print('scanned %d .pi files, %d distinct SuperIndex values, '
          '%d distinct String keys'
          % (len(files), len(owners), len(strowners)))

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

    str_conflicts = []
    for key, lst in sorted(strowners.items()):
        kinds = {k for _s, _n, k in lst}
        if len(kinds) > 1:
            str_conflicts.append((key, lst))

    # String-name mixing is NOT a defect by default: the same literal name
    # is often a Login parameter in one solution and a Common constant in
    # another by design (e.g. BCR). Only gate it behind --str so the
    # default run stays actionable (88 mixed keys otherwise).
    if '--str' not in sys.argv:
        return 1 if conflicts else 0

    if not str_conflicts:
        print('no String-name Login/Common conflicts')
    else:
        print('== %d String key declared with MIXED types =='
              % len(str_conflicts))
        for key, lst in str_conflicts:
            print('String "%s":' % key)
            for stem, name, kind in lst:
                print('  %-28s %-18s %s' % (stem, name, kind))

    return 1 if (conflicts or str_conflicts) else 0


if __name__ == '__main__':
    sys.exit(main())