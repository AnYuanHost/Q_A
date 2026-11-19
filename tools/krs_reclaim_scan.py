# -*- coding: utf-8 -*-
"""列出库内可回收的冗余归档对象（同名重复的旧版本）。

用途：反复归档同名方案会不断占用新槽位，库容量（offset+40..+1023，共 984）
用满后归档就报 archive_si_unavailable。清理时需要保留**最新**一份、
以及被 merged.txt 引用但无独立 .txt 的记录。

只打印清单，不删任何东西。
"""
import glob
import json
import os
import sys

sys.stdout.reconfigure(encoding='utf-8', errors='replace')

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LIB = os.path.join(ROOT, 'KRS', 'ImGuiCore_KRS')
OFFSET = 0x350000
LO, HI = OFFSET + 40, OFFSET + 1023


def read_showstream(path):
    """从归档对象里抠出 ShowStream 名字（粗解析：找最长可打印 ASCII 段）。"""
    b = open(path, 'rb').read()
    best = b''
    cur = bytearray()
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


def merged_sis():
    mp = os.path.join(LIB, 'merged.txt')
    b = open(mp, 'rb').read()
    out = set()
    cur = 0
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
    have = set()
    for f in glob.glob(os.path.join(LIB, '[0-9]*.txt')):
        si = int(os.path.basename(f)[:-4])
        if LO <= si <= HI:
            have.add(si)
    ms = merged_sis()

    # 按 ShowStream 名字分组（只解析文件名之外的名字成本高，改名策略：
    # 只对「同名脚本重新归档」产生的重复做归并，按名字分组）
    by_name = {}
    for si in sorted(have):
        nm = read_showstream(os.path.join(LIB, '%d.txt' % si))
        by_name.setdefault(nm, []).append(si)

    print('[LIB] 槽 %d..%d，已占 %d / %d' % (LO, HI, len(have), HI - LO + 1))
    cand = []
    for nm, sis in sorted(by_name.items()):
        if len(sis) < 2:
            continue
        keep = max(sis)                       # 保留最新
        drop = [s for s in sis if s != keep and s not in ms]
        if drop:
            cand.append((nm, keep, drop))
    total = sum(len(d) for _, _, d in cand)
    print('[LIB] 冗余（同名旧版本、且不在 merged）可回收 = %d 个' % total)
    for nm, keep, drop in cand[:40]:
        print('   %-34s 保留 %d  可删 %s' % (nm[:34], keep, drop))
    out = os.path.join(ROOT, 'tools', '_reclaim_candidates.json')
    json.dump([{'name': n, 'keep': k, 'drop': d} for n, k, d in cand],
              open(out, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
    print('[LIB] 清单已写到', out)


if __name__ == '__main__':
    main()