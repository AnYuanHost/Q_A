# -*- coding: utf-8 -*-
"""KRS_Base 登记项迁移：启动信息链+入口对象 → 管理字典数据记录（KRIR v2）。

对 dict 流（65558.txt CannedData）中的每个登记项 SI：
  读入口对象 {ShowStream(65540)→名, 65557→启动信息SI}，沿启动信息链读
  文件夹(65589)/相对(65590)/Dll(65577)/依赖(65600)/字典SI(65602) 各实例
  CannedData(65538)，合成 KRIR 记录嵌入 dict 流 v2 对应项。
  删除：入口、启动信息、五类实例对象文件；启动信息其余槽（附属实例——
  合并库符号表等）保留对象文件，记录 0x07 Aux 域保留 {质性SI, 实例SI} 链接。

KRIR 布局: 'KRIR' u8(ver=1) u8(flags) u16(字段数) + 字段 u8 tag|u32 len|payload
dict 流 v2: [u32 n|0x80000000][页][扩][留] 逐项 [u32长,SI][u32长,记录]
序偶按质性升序（SelectIntentionalityObject 二分查找）。

用法: python tools/kb_reg_to_dict.py [--dry-run]
前提: 先停 Service_Base daemon；迁移前自动备份到 tools/_backup/KRS_Base_pre_dict/。
"""
import os, sys, struct, shutil

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KRS_BASE = os.path.join(ROOT, 'KRS', 'KRS_Base')
BACKUP = os.path.join(ROOT, 'tools', '_backup', 'KRS_Base_pre_dict')
DRY = '--dry-run' in sys.argv

Q_CANNED = b'\xff\x03'
Q_SHOW = b'\xff\x05'
Q_START = b'\xff\x16'      # 65557 启动信息
DICT_OBJ = os.path.join(KRS_BASE, '65558.txt')

# 启动信息链类型槽（UInt）：Dll/文件夹/相对/依赖/字典SI
KNOWN_Q = {65577: 5, 65589: 2, 65590: 3, 65600: 6, 65602: 4}
U_CANNED = 65538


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
    return [(elems[i], elems[i + 1])
            for i in range(1, min(len(elems) - 1, n * 2), 2)]


def write_obj(path, pairs):
    buf = b''.join(struct.pack('<I', len(e)) + e for e in
                   [struct.pack('<I', len(pairs))]
                   + [x for p in pairs for x in p])
    if not DRY:
        with open(path, 'wb') as f:
            f.write(buf)


def field(tag, payload):
    if not payload:
        return b''
    return bytes((tag,)) + struct.pack('<I', len(payload)) + payload


def build_record(name, vals, aux):
    fields = (field(1, name) + field(2, vals.get(2)) + field(3, vals.get(3))
              + field(4, vals.get(4)) + field(5, vals.get(5))
              + field(6, vals.get(6)))
    if aux:
        ab = struct.pack('<I', len(aux))
        for qu, sib in aux:
            ab += struct.pack('<II', qu, len(sib)) + sib
        fields += field(7, ab)
    cnt, o = 0, 0
    while o + 5 <= len(fields):
        cnt += 1
        o += 5 + struct.unpack('<I', fields[o + 1:o + 5])[0]
    return b'KRIR' + bytes((1, 0)) + struct.pack('<H', cnt) + fields


def main():
    dict_pairs = pairs_of(parse(DICT_OBJ))
    dict_stream = next(m for q, m in dict_pairs if q == Q_CANNED)
    raw_n = struct.unpack('<I', dict_stream[:4])[0]
    assert raw_n & 0x80000000 == 0, 'already v2'
    n, page, exp, ret = struct.unpack('<IIII', dict_stream[:16])
    off, sis = 16, []
    for _ in range(n):
        l = struct.unpack('<I', dict_stream[off:off + 4])[0]
        off += 4
        sis.append(dict_stream[off:off + l])
        off += l
    print('dict entries: %d (page=%d exp=%d ret=%d)' % (n, page, exp, ret))

    records, delete, missing = {}, set(), []
    for sib in sis:
        si = si_dec(sib)
        path = os.path.join(KRS_BASE, '%d.txt' % si)
        if not os.path.exists(path):
            missing.append(si)
            records[sib] = b''
            continue
        epairs = pairs_of(parse(path))
        name = next((m for q, m in epairs if q == Q_SHOW), b'')
        st = next((m for q, m in epairs if q == Q_START), None)
        vals, aux, chain = {}, [], [si]
        if st is not None:
            st_u = si_dec(st)
            sp = os.path.join(KRS_BASE, '%d.txt' % st_u)
            if os.path.exists(sp):
                chain.append(st_u)
                for q, m in pairs_of(parse(sp)):
                    qu = si_dec(q)
                    if qu == 65540:
                        continue  # 启动信息对象自身的 ShowStream 不入记录
                    if qu in KNOWN_Q:
                        inst_u = si_dec(m)
                        chain.append(inst_u)
                        ip = os.path.join(KRS_BASE, '%d.txt' % inst_u)
                        if os.path.exists(ip):
                            cm = next((mm for qq, mm in pairs_of(parse(ip))
                                       if qq == Q_CANNED), None)
                            vals[KNOWN_Q[qu]] = cm
                    else:
                        aux.append((qu, m))  # 附属实例：对象保留、记录存链接
        records[sib] = build_record(name, vals, aux)
        delete.update(chain)

    out = struct.pack('<I', n | 0x80000000) + struct.pack('<III', page, exp, ret)
    n_rec = 0
    for sib in sis:
        out += struct.pack('<I', len(sib)) + sib
        rec = records.get(sib, b'')
        out += struct.pack('<I', len(rec)) + rec
        n_rec += 1 if rec else 0

    print('records: %d, objects to delete: %d, missing entries: %s'
          % (n_rec, len(delete), missing if missing else 'none'))
    if DRY:
        for sib in sis:
            si = si_dec(sib)
            print('  %d rec=%dB' % (si, len(records.get(sib, b''))))
        return

    new_pairs = [(q, m) for q, m in dict_pairs if q != Q_CANNED] \
        + [(Q_CANNED, bytes(out))]
    new_pairs.sort(key=lambda p: p[0])
    write_obj(DICT_OBJ, new_pairs)
    for si in delete:
        p = os.path.join(KRS_BASE, '%d.txt' % si)
        if os.path.exists(p):
            os.remove(p)
    print('deleted %d object files; dict stream v2 written' % len(delete))


if __name__ == '__main__':
    if not DRY and not os.path.exists(BACKUP):
        shutil.copytree(KRS_BASE, BACKUP)
        print('backup -> %s' % BACKUP)
    main()
