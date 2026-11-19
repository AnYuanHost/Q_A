# -*- coding: utf-8 -*-
"""按名字去重清理指定库的冗余归档（每个方案名只保留最新一份）。

用法：
  python tools/krs_lib_dedup.py UiFrame_KRS           # 预演
  python tools/krs_lib_dedup.py UiFrame_KRS --apply   # 执行（移到仓库外）

为什么需要：反复归档同名方案会不断吃新槽位，库容量（offset+40..+1023，
共 984）用满后归档直接报 archive_si_unavailable / archive_unreachable。
"""

import glob
import os
import shutil
import sys

sys.stdout.reconfigure(encoding='utf-8', errors='replace')

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TRASH = os.path.join(os.environ.get('TEMP', ROOT), 'krs_dedup_trash')


def show_name(path):
    """从归档对象里抠出 ShowStream 名字（最长可打印 ASCII 段）。"""
    b = open(path, 'rb').read()
    best, cur = b'', bytearray()
    for ch in b:
        if 32 <= ch < 127:
            cur.append(ch)
        else:
            if len(cur) > len(best):
                best = bytes(cur)
            cur = bytearray()
    if len(cur) > len(best):
        best = bytes(cur)
    return best.decode('ascii', 'replace')


def merged_sis(lib):
    """merged.txt 里收录的 SI 集合（不能删，仍被引用）。"""
    mp = os.path.join(lib, 'merged.txt')
    if not os.path.exists(mp):
        return set()
    b = open(mp, 'rb').read()
    out, cur = set(), 0
    while cur + 8 <= len(b):
        sz = int.from_bytes(b[cur:cur + 4], 'little')
        if sz == 0 or sz > 4 or cur + 4 + sz > len(b):
            break
        v, base = 0, 1
        for i in range(sz):
            v += (b[cur + 4 + i] << ((sz - 1 - i) * 8)) + base - 1
            base <<= 8
        cur += 4 + sz
        if cur + 8 > len(b):
            break
        cz = int.from_bytes(b[cur:cur + 4], 'little')
        if cz != 4:
            break
        n = int.from_bytes(b[cur + 4:cur + 8], 'little')
        cur += 8
        bad = False
        for _ in range(n * 2):
            if cur + 4 > len(b):
                bad = True
                break
            e = int.from_bytes(b[cur:cur + 4], 'little')
            if cur + 4 + e > len(b):
                bad = True
                break
            cur += 4 + e
        if bad:
            break
        out.add(v)
    return out


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return 1
    libname = sys.argv[1]
    apply_ = '--apply' in sys.argv
    lib = os.path.join(ROOT, 'KRS', libname)

    files = glob.glob(os.path.join(lib, '[0-9]*.txt'))
    by_name = {}
    for f in files:
        si = int(os.path.basename(f)[:-4])
        by_name.setdefault(show_name(f), []).append(si)

    ms = merged_sis(lib)
    drop = []
    # 只回收「名字确实是某个方案 stem」的对象：中文名（库结构对象、
    # 字段名等）在 GBK 控制台显示为乱码，且它们不是方案归档，删了会毁库。
    import re as _re
    def _is_stem(s):
        return bool(_re.fullmatch(r"[A-Za-z][A-Za-z0-9_]{2,63}", s or ""))

    for nm, sis in sorted(by_name.items()):
        # 名字抠不出来（空）的组不动：可能是库自身结构对象，
        # 按空名去重会误删别人的伴随对象。
        if not _is_stem(nm):
            continue
        if len(sis) < 2:
            continue
        keep = max(sis)
        for s in sis:
            if s != keep and s not in ms:
                drop.append((nm, s))

    print('[DEDUP] %s: 对象 %d，名字 %d 组' % (libname, len(files), len(by_name)))
    print('[DEDUP] 可回收 %d 个（同名旧版本、且不在 merged.txt）' % len(drop))
    for nm, s in drop[:15]:
        print('   %-30s %d' % (nm[:30], s))
    if not apply_:
        print('[DEDUP] 预演。加 --apply 执行。')
        return 0

    os.makedirs(TRASH, exist_ok=True)
    moved = 0
    for nm, s in drop:
        src = os.path.join(lib, '%d.txt' % s)
        if os.path.exists(src):
            shutil.move(src, os.path.join(TRASH, '%s_%d.txt' % (libname, s)))
            moved += 1
    print('[DEDUP] 已移动 %d 个到 %s' % (moved, TRASH))
    return 0


if __name__ == '__main__':
    sys.exit(main())