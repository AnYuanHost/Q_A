# -*- coding: utf-8 -*-
""".map 符号化：把 [GV]/[FATAL]/[ENGREL] 里的绝对地址反查成函数名。

为什么需要：沙盒日志里的 AV 栈只有绝对地址，靠猜无法定位到「哪一行解引用了
空指针」。内核构建保留 .map（当前构建在 Service_Base/x64/Release/），
配合模块实际装载基址即可还原 RVA → 最近的公开符号。

用法：
  python -X utf8 tools/map_sym.py 0x7FF663ED65B3 0x7FF845FB6DF6 --base 0x7FF663E20000
  python -X utf8 tools/map_sym.py --log <daemon_err.log>  # 自动抓最近一段 [GV]/[FATAL] 栈
"""
import re
import sys

MAP = r'Service_Base/x64/Release/Service_Base.map'


def load(path=MAP):
    pubs = []
    mod_base = 0x140000000
    with open(path, 'r', encoding='utf-8', errors='replace') as f:
        for line in f:
            m = re.search(r'Preferred load address is ([0-9a-fA-F]+)', line)
            if m:
                mod_base = int(m.group(1), 16)
            m = re.match(r'\s*([0-9a-fA-F]{4}):([0-9a-fA-F]{8})\s+(\S+)\s+([0-9a-fA-F]{16})', line)
            if not m:
                continue
            va = int(m.group(4), 16)
            if va == 0:
                continue
            pubs.append((va, m.group(3)))
    pubs.sort()
    return pubs, mod_base


def resolve(addr, pubs, base):
    rva = addr - base
    lo, hi = 0, len(pubs) - 1
    best = None
    while lo <= hi:
        mid = (lo + hi) // 2
        if pubs[mid][0] <= rva:
            best = pubs[mid]
            lo = mid + 1
        else:
            hi = mid - 1
    if best is None:
        return '?'
    return '%s+0x%X' % (best[1], rva - best[0])


def main():
    argv = sys.argv[1:]
    pubs, pref = load()
    base = pref
    if '--base' in argv:
        base = int(argv[argv.index('--base') + 1], 16)
        argv = [a for a in argv if a not in ('--base', hex(base))]
    if '--log' in argv:
        path = argv[argv.index('--log') + 1]
        txt = open(path, 'r', encoding='utf-8', errors='replace').read()
        k = txt.rfind('[GV] av=')
        if k < 0:
            k = txt.rfind('[FATAL]')
            print(txt[k:k + 600] if k >= 0 else '(无栈)')
            return
        block = txt[k:k + 3000]
        print(block.split('----')[0])
        base = pref
        for a in re.findall(r'0x([0-9A-Fa-f]{16})', block):
            pass
        for m in re.finditer(r'#(\d+) (0000([0-9A-Fa-f]{12}))', block):
            addr = int(m.group(2), 16)
            print('  #%-2s %s' % (m.group(1), resolve(addr, pubs, base)))
        return
    for a in argv:
        if a.startswith('0x') or a.startswith('0X'):
            addr = int(a, 16)
            print('%s → %s' % (a, resolve(addr, pubs, base)))


if __name__ == '__main__':
    main()