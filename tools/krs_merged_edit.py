# -*- coding: utf-8 -*-
"""merged.txt 记录级操作：删除指定 SI 记录 / 折叠散文件（沙盒或任意库目录）。

用法：
  python tools/krs_merged_edit.py drop   <libdir> <si>[,<si>...]
  python tools/krs_merged_edit.py fold   <libdir> [--dry-run]
  python tools/krs_merged_edit.py list   <libdir>
"""
import os
import struct
import sys


def parse_records(buf):
    """merged.txt -> [(si_bytes, body_bytes)]，body = [u32 对数][序偶...]。"""
    out = []
    pos = 0
    n = len(buf)
    while pos + 8 <= n:
        si_sz = struct.unpack_from('<I', buf, pos)[0]
        pos += 4
        if si_sz == 0 or pos + si_sz + 4 > n:
            break
        si = buf[pos:pos + si_sz]
        pos += si_sz
        body_start = pos
        cnt_sz = struct.unpack_from('<I', buf, pos)[0]
        if cnt_sz != 4 or pos + 8 > n:
            break
        pairs = struct.unpack_from('<I', buf, pos + 4)[0]
        pos += 4 + cnt_sz
        ok = True
        for _ in range(pairs):
            if pos + 4 > n:
                ok = False
                break
            s1 = struct.unpack_from('<I', buf, pos)[0]
            if pos + 4 + s1 > n:
                ok = False
                break
            pos += 4 + s1
            if pos + 4 > n:
                ok = False
                break
            s2 = struct.unpack_from('<I', buf, pos)[0]
            if pos + 4 + s2 > n:
                ok = False
                break
            pos += 4 + s2
        if not ok:
            break
        out.append((si, buf[body_start:pos]))
    return out


def si_to_uint(b):
    """SI 采用 bijective-256（每位贡献 +base-1），不能按大端直读。"""
    r, base = 0, 1
    for i, x in enumerate(b):
        r += (x << ((len(b) - 1 - i) * 8)) + base - 1
        base <<= 8
    return r


def uint_to_si(n):
    mid, base, length = n, 256, 1
    while mid >= base:
        mid = mid + 1 - base
        base <<= 8
        length += 1
    out = bytearray(length)
    for i in range(length):
        base >>= 8
        out[i] = mid // base
        mid %= base
    return bytes(out)


def write_records(path, recs):
    with open(path, 'wb') as f:
        for si, body in recs:
            f.write(struct.pack('<I', len(si)))
            f.write(si)
            f.write(body)


def cmd_list(lib):
    mp = os.path.join(lib, 'merged.txt')
    recs = parse_records(open(mp, 'rb').read())
    print('%s: %d records' % (mp, len(recs)))
    for si, body in recs:
        print('  si=%d bytes=%d' % (si_to_uint(si), len(body)))


def cmd_drop(lib, sis):
    mp = os.path.join(lib, 'merged.txt')
    recs = parse_records(open(mp, 'rb').read())
    drop = set(int(x) for x in sis)
    kept = [(si, b) for si, b in recs if si_to_uint(si) not in drop]
    print('drop %d records: %d -> %d' % (len(recs) - len(kept), len(recs), len(kept)))
    write_records(mp, kept)


def cmd_fold(lib, dry):
    mp = os.path.join(lib, 'merged.txt')
    recs = parse_records(open(mp, 'rb').read())
    by_si = {si_to_uint(si): (si, body) for si, body in recs}
    files = [f for f in os.listdir(lib) if f.endswith('.txt') and f[:-4].isdigit()]
    folded = 0
    for f in files:
        si = int(f[:-4])
        body = open(os.path.join(lib, f), 'rb').read()
        by_si[si] = (uint_to_si(si), body)
        folded += 1
    print('fold %d files; merged records %d -> %d' % (folded, len(recs), len(by_si)))
    if dry:
        return
    write_records(mp, [by_si[k] for k in sorted(by_si)])
    for f in files:
        os.remove(os.path.join(lib, f))
    print('merged.txt rewritten, sidecar .txt removed')


if __name__ == '__main__':
    if len(sys.argv) < 3:
        print(__doc__)
        sys.exit(1)
    action, lib = sys.argv[1], sys.argv[2]
    if action == 'list':
        cmd_list(lib)
    elif action == 'drop':
        cmd_drop(lib, sys.argv[3].split(','))
    elif action == 'fold':
        cmd_fold(lib, '--dry-run' in sys.argv)
    else:
        print(__doc__)
        sys.exit(1)
