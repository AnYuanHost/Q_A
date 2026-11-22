# -*- coding: utf-8 -*-
"""给已登记知识库补写「依赖序」（KRIR 0x06 字段）。

为什么需要它：`assist.kb.create` 把 Params 构造成 5 槽（名/文件夹/相对地址/
Dll/回填），`CoreKRSRegisterServiceFunction` 实际从 **Range[5]** 读依赖序，
所以在线建库**无法**声明 depends；`kbase.list` 的 depends 只认登记字典里
KRIR 的 0x06 字段。本工具直接改 `KRS/KRS_Base/65558.txt`（内核登记字典对象），
改前自动备份。

编码（来自 Math_Base.cpp 的 SuperIndexToUIntFunction）：
    V = BE(bytes, n) + off(n),  off(1)=0, off(2)=255, off(3)=65790, off(4)=16843005
即每字节按「值+1」进位，n 取使 off(n) <= V 的最小长度。
依赖字段布局：u32 count, 然后逐项 u32 len + len 字节超索引。

用法：
  python -X utf8 tools/kb_depend_set.py --check              # 只解码打印现有依赖
  python -X utf8 tools/kb_depend_set.py --entry 66197 --deps 65791
前提：先停 daemon（tools\\launch\\stop-all.cmd），改完再 start-all。
"""
import os, shutil, struct, sys, time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DICT_OBJ = os.path.join(ROOT, 'KRS', 'KRS_Base', '65558.txt')
BACKUP = os.path.join(ROOT, 'tools', '_backup', 'KRS_Base_depend')


def off(n):
    return (256 ** n - 1) // 255 - n


def si_enc(v):
    n = 1
    while v > off(n) + 256 ** n - 1:
        n += 1
    be = v - off(n)
    return bytes((be >> ((n - 1 - i) * 8)) & 0xFF for i in range(n))


def si_dec(b):
    n = len(b)
    be = 0
    for x in b:
        be = (be << 8) | x
    return be + off(n)


def read_elems(path):
    buf = open(path, 'rb').read()
    o, out = 0, []
    while o + 4 <= len(buf):
        sz = struct.unpack('<I', buf[o:o + 4])[0]
        o += 4
        if o + sz > len(buf):
            raise SystemExit('bad framing at %d' % o)
        out.append(buf[o:o + sz])
        o += sz
    return out


def write_elems(path, elems):
    with open(path, 'wb') as f:
        for e in elems:
            f.write(struct.pack('<I', len(e)))
            f.write(e)


def pairs(elems):
    n = struct.unpack('<I', elems[0][:4])[0]
    return [(elems[1 + 2 * i], elems[2 + 2 * i]) for i in range(n)]


def dict_stream_index(pairs_):
    for i, (q, m) in enumerate(pairs_):
        if len(q) == 2 and q == b'\xff\x03':
            return i
    raise SystemExit('dict stream (CannedData) not found')


def decode_dict(m):
    n = struct.unpack('<I', m[:4])[0]
    hdr = m[4:16]
    o, items = 16, []
    while o + 4 <= len(m):
        ls = struct.unpack('<I', m[o:o + 4])[0]
        o += 4
        sib = m[o:o + ls]
        o += ls
        lr = struct.unpack('<I', m[o:o + 4])[0]
        o += 4
        rec = m[o:o + lr]
        o += lr
        items.append([sib, rec])
    return n, hdr, items


def encode_dict(n, hdr, items):
    out = [struct.pack('<I', n), hdr]
    for sib, rec in items:
        out.append(struct.pack('<I', len(sib)))
        out.append(sib)
        out.append(struct.pack('<I', len(rec)))
        out.append(rec)
    return b''.join(out)


def fields_of(rec):
    assert rec[:4] == b'KRIR', rec[:8]
    ver, flags = rec[4], rec[5]
    cnt = struct.unpack('<H', rec[6:8])[0]
    o, fs = 8, []
    for _ in range(cnt):
        tag = rec[o]
        ln = struct.unpack('<I', rec[o + 1:o + 5])[0]
        fs.append((tag, rec[o + 5:o + 5 + ln]))
        o += 5 + ln
    return ver, flags, fs


def encode_record(ver, flags, fs):
    out = [b'KRIR', bytes((ver, flags)), struct.pack('<H', len(fs))]
    for tag, p in fs:
        out.append(bytes((tag,)))
        out.append(struct.pack('<I', len(p)))
        out.append(p)
    return b''.join(out)


def dep_payload(sis):
    parts = [struct.pack('<I', len(sis))]
    for v in sis:
        e = si_enc(v)
        parts.append(struct.pack('<I', len(e)))
        parts.append(e)
    return b''.join(parts)


def dep_list(p):
    if len(p) < 4:
        return []
    c = struct.unpack('<I', p[:4])[0]
    o, out = 4, []
    for _ in range(c):
        ln = struct.unpack('<I', p[o:o + 4])[0]
        o += 4
        out.append(si_dec(p[o:o + ln]))
        o += ln
    return out


def load():
    elems = read_elems(DICT_OBJ)
    ps = pairs(elems)
    di = dict_stream_index(ps)
    n, hdr, items = decode_dict(ps[di][1])
    return elems, ps, di, n, hdr, items


def check():
    _, _, _, n, _, items = load()
    print('登记项 %d 条' % (n & 0x7fffffff))
    for sib, rec in items:
        si = si_dec(sib)
        ver, flags, fs = fields_of(rec)
        dep = [p for t, p in fs if t == 6]
        print('  %-6d fields=%s depends=%s'
              % (si, [t for t, _ in fs], dep_list(dep[0]) if dep else []))
    return 0


def apply(entry, deps):
    elems, ps, di, n, hdr, items = load()
    hit = 0
    for it in items:
        si = si_dec(it[0])
        if si != entry:
            continue
        hit += 1
        ver, flags, fs = fields_of(it[1])
        fs = [(t, p) for t, p in fs if t != 6]
        if deps:
            fs.append((6, dep_payload(deps)))
            fs.sort(key=lambda x: x[0])
        it[1] = encode_record(ver, flags, fs)
    if not hit:
        raise SystemExit('entry %d 不在登记字典里' % entry)

    stamp = time.strftime('%Y%m%d-%H%M%S')
    os.makedirs(BACKUP, exist_ok=True)
    bak = os.path.join(BACKUP, '65558.txt.%s' % stamp)
    shutil.copy2(DICT_OBJ, bak)

    ps[di] = (ps[di][0], encode_dict(n, hdr, items))
    new_elems = [struct.pack('<I', len(ps))]
    for q, m in ps:
        new_elems.append(q)
        new_elems.append(m)
    write_elems(DICT_OBJ, new_elems)
    print('entry %s depends=%s  备份=%s' % (entry, deps, os.path.relpath(bak, ROOT)))
    return 0


def main():
    if '--check' in sys.argv:
        return check()
    if '--entry' not in sys.argv:
        print(__doc__)
        return 2
    entry = int(sys.argv[sys.argv.index('--entry') + 1])
    deps = []
    if '--deps' in sys.argv:
        deps = [int(x) for x in sys.argv[sys.argv.index('--deps') + 1].split(',') if x]
    return apply(entry, deps)


if __name__ == '__main__':
    sys.exit(main())