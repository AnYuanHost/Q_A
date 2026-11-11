# -*- coding: utf-8 -*-
# KRIR v2 迁移：登记信息记录由入口对象 CannedData 迁入登记字典序列化流
# （65558.txt 的 CannedData 槽 v2 格式 [n|0x80000000]+[SI][记录]），
# 登记项对象还原为 {ShowStream→名} 纯意向性对象。
# 用法：python tools/kb_reg_dict.py [--dry-run]
# 前提：先停 Service_Base daemon；迁移前自动备份到 tools/_backup/KRS_Base_pre_krir2/。
import os, sys, struct, shutil

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KRS_BASE = os.path.join(ROOT, 'KRS', 'KRS_Base')
BACKUP = os.path.join(ROOT, 'tools', '_backup', 'KRS_Base_pre_krir2')
DRY = '--dry-run' in sys.argv

Q_CANNED = b'\xff\x03'   # ISIOffset+CannedData 编码
Q_SHOW = b'\xff\x05'     # ISIOffset+ShowStream 编码
DICT_OBJ = os.path.join(KRS_BASE, '65558.txt')


def si_dec(b):
    r, base = 0, 1
    for i, byte in enumerate(b):
        r += (byte << ((len(b) - 1 - i) * 8)) + base - 1
        base <<= 8
    return r


def parse(path):
    buf = open(path, 'rb').read()
    off, elems = 0, []
    while off + 4 <= len(buf):
        sz = struct.unpack('<I', buf[off:off + 4])[0]
        off += 4
        if off + sz > len(buf):
            break
        elems.append(buf[off:off + sz])
        off += sz
    return elems


def pairs_of(elems):
    if len(elems) < 1 or len(elems[0]) != 4:
        return []
    n = struct.unpack('<I', elems[0])[0]
    out = []
    for i in range(1, len(elems) - 1, 2):
        out.append((elems[i], elems[i + 1]))
        if len(out) >= n:
            break
    return out


def write_obj(path, pairs):
    elems = [struct.pack('<I', len(pairs))]
    for q, m in pairs:
        elems.append(q)
        elems.append(m)
    buf = b''.join(struct.pack('<I', len(e)) + e for e in elems)
    if not DRY:
        with open(path, 'wb') as f:
            f.write(buf)


def main():
    # 1) 读字典流 v0：登记项 SI 列表。
    dict_pairs = pairs_of(parse(DICT_OBJ))
    dict_stream = None
    dict_q = None
    for q, m in dict_pairs:
        if q == Q_CANNED:
            dict_q, dict_stream = q, m
    assert dict_stream is not None, 'dict stream not found in 65558'
    raw_n = struct.unpack('<I', dict_stream[:4])[0]
    assert raw_n & 0x80000000 == 0, 'already v2'
    n, page, exp, ret = struct.unpack('<IIII', dict_stream[:16])
    off = 16
    sis = []
    for _ in range(n):
        l = struct.unpack('<I', dict_stream[off:off + 4])[0]
        off += 4
        sis.append(dict_stream[off:off + l])
        off += l
    print('dict entries: %d (page=%d exp=%d ret=%d)' % (n, page, exp, ret))

    # 2) 逐登记项：取入口对象 CannedData 的 KRIR 记录，入口还原 {ShowStream}。
    records = {}
    stripped, missing = 0, []
    for sib in sis:
        si = si_dec(sib)
        path = os.path.join(KRS_BASE, '%d.txt' % si)
        if not os.path.exists(path):
            missing.append(si)
            records[sib] = b''
            continue
        prs = pairs_of(parse(path))
        rec = b''
        show = None
        other = []
        for q, m in prs:
            if q == Q_CANNED and m[:4] == b'KRIR':
                rec = m
            elif q == Q_SHOW:
                show = (q, m)
            else:
                other.append((q, m))
        records[sib] = rec
        # 还原：仅保留 ShowStream（序偶按质性升序——单对无需排序）。
        new_pairs = ([show] if show else []) + [p for p in other if p[0] != Q_CANNED]
        if len(prs) != len(new_pairs):
            write_obj(path, new_pairs)
            stripped += 1

    # 3) 重写字典流为 v2：[n|0x80000000][page][exp][ret]+[SI][记录]。
    out = bytearray()
    out += struct.pack('<I', n | 0x80000000)
    out += struct.pack('<III', page, exp, ret)
    n_rec = 0
    for sib in sis:
        out += struct.pack('<I', len(sib)) + sib
        rec = records.get(sib, b'')
        out += struct.pack('<I', len(rec)) + rec
        if rec:
            n_rec += 1
    new_pairs = [(q, m) for q, m in dict_pairs if q != Q_CANNED] + [(dict_q, bytes(out))]
    # 序偶按质性升序：Q_CANNED(ff03) 必在最前。
    new_pairs.sort(key=lambda p: p[0])
    write_obj(DICT_OBJ, new_pairs)

    print('stripped entries: %d, records embedded: %d, unregistered-entry SIs missing: %s'
          % (stripped, n_rec, missing if missing else 'none'))
    if DRY:
        print('(dry-run, no writes)')


if __name__ == '__main__':
    if not DRY and not os.path.exists(BACKUP):
        shutil.copytree(KRS_BASE, BACKUP)
        print('backup -> %s' % BACKUP)
    main()
