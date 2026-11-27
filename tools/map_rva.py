# -*- coding: utf-8 -*-
"""把 [GV] 打印的 rva 还原成函数名（MSVC .map 的 Publics by Value 表）。

为什么需要：沙盒 daemon 每次 ASLR 基址不同，只留帧地址事后无从还原；
异常处理器因此同时打印 base 与 rva，本脚本负责最后一步——按 rva 落到
最近的、起始地址不大于 rva 的公开符号。

用法：
  python -X utf8 tools/map_rva.py 18E700 60773 C3B50
  python -X utf8 tools/map_rva.py --map x64/Release/Service_Base.map 18E700
"""
import argparse
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEFAULT_MAP = os.path.join(ROOT, 'x64', 'Release', 'Service_Base.map')
ROW = re.compile(r'^\s+([0-9A-Fa-f]{4}):([0-9A-Fa-f]{8})\s+(\S+)\s+([0-9A-Fa-f]{16})\s+(.*)$')


def load(path):
    rows = []
    started = False
    with open(path, 'r', encoding='utf-8', errors='replace') as f:
        for line in f:
            if not started:
                if 'Publics by Value' in line:
                    started = True
                continue
            if not line.strip():
                continue
            m = ROW.match(line.rstrip('\n'))
            if not m:
                continue
            seg, off, name, va, lib = m.groups()
            if seg != '0001':  # 只要 .text 段，数据符号对定位无意义
                continue
            rows.append((int(off, 16), name, lib.strip()))
    rows.sort()
    return rows


def resolve(rows, rva):
    lo, hi = 0, len(rows) - 1
    best = None
    while lo <= hi:
        mid = (lo + hi) // 2
        if rows[mid][0] <= rva:
            best = rows[mid]
            lo = mid + 1
        else:
            hi = mid - 1
    return best


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('rvas', nargs='+')
    ap.add_argument('--map', default=DEFAULT_MAP)
    a = ap.parse_args()
    if not os.path.exists(a.map):
        print('map not found: %s' % a.map)
        return 1
    rows = load(a.map)
    print('symbols: %d' % len(rows))
    for r in a.rvas:
        rva = int(r, 16)
        hit = resolve(rows, rva)
        if not hit:
            print('0x%X  <below first symbol>' % rva)
            continue
        off, name, lib = hit
        print('0x%X  %s +0x%X   [%s]' % (rva, name, rva - off, lib))
    return 0


if __name__ == '__main__':
    sys.exit(main())