# -*- coding: utf-8 -*-
"""内核知识库登记项压缩迁移：遗留启动信息链 → KRIR v1 紧凑记录。

遗留形态（每登记项 5~7 个意向性对象）：
    入口对象 {ShowStream→名, 65557→启动信息SI}
    启动信息 {ShowStream, 65589→文件夹实例, 65590→相对实例,
              65577→Dll实例, 65600→依赖实例, 65602→字典SI实例, <其它槽→aux>}
    各实例 {CannedData→载荷, ShowStream→名}

紧凑形态（每登记项 1 个对象）：
    入口对象 {ShowStream→名, CannedData→KRIR记录}
    KRIR := 'KRIR' u8(ver=1) u8(flags) u16(字段数) 字段*
    字段 := u8 tag | u32 len | payload
      0x01 名  0x02 文件夹  0x03 相对  0x04 字典SI  0x05 Dll
      0x06 依赖流  0x07 附属实例链[u32 n]{u32 质性SI,u32 len,SI字节}*

【必须在 daemon 停止时运行】——内核内存态不读盘。

用法：python -X utf8 tools/kb_reg_compact.py [--dir <KRS_Base>] [--dry-run]
"""
import os, struct, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KRS_BASE = os.path.join(ROOT, 'KRS', 'KRS_Base')
for i, a in enumerate(sys.argv):
    if a == '--dir' and i + 1 < len(sys.argv):
        KRS_BASE = sys.argv[i + 1]
DRY = '--dry-run' in sys.argv

ISIOFFSET = 0x10000
Q_SHOW = ISIOFFSET + 4
Q_STARTINFO = ISIOFFSET + 21          # 65557
Q_CANNED = ISIOFFSET + 2              # 65538
KNOWN = {53: 0x02, 54: 0x03, 66: 0x04, 41: 0x05, 64: 0x06}
TAG_NAME, TAG_AUX = 0x01, 0x07


def si_dec(b):
    """SuperIndexToUInt：双射 base-256。"""
    r, base = 0, 1
    for i, byte in enumerate(b):
        r += (byte << ((len(b) - 1 - i) * 8)) + base - 1
        base <<= 8
    return r


def si_enc(u):
    """UIntToSuperIndex。"""
    base, length = 256, 1
    while u >= base:
        u = u + 1 - base
        base <<= 8
        length += 1
    out = []
    for _ in range(length):
        base >>= 8
        out.append(u // base)
        u %= base
    return bytes(out)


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
    """元素流 → [(q_payload, m_payload)]（首元素为序偶数）。"""
    if len(elems) < 1 or len(elems[0]) != 4:
        return []
    n = struct.unpack('<I', elems[0])[0]
    out = []
    for i in range(1, len(elems) - 1, 2):
        out.append((elems[i], elems[i + 1]))
        if len(out) >= n:
            break
    return out


def obj_file(si):
    p = os.path.join(KRS_BASE, '%d.txt' % si)
    return parse(p) if os.path.exists(p) else None


def canned_of(elems):
    for q, m in pairs_of(elems):
        if si_dec(q) == Q_CANNED:
            return m
    return None


def build_krir(name_m, fields, aux):
    out = bytearray(b'KRIR\x01\x00\x00\x00')
    n = 0

    def fld(tag, payload):
        nonlocal n
        if payload:
            out.extend(bytes([tag]))
            out.extend(struct.pack('<I', len(payload)))
            out.extend(payload)
            n += 1

    fld(TAG_NAME, name_m)
    for tag in (0x02, 0x03, 0x04, 0x05, 0x06):
        fld(tag, fields.get(tag))
    if aux:
        blob = struct.pack('<I', len(aux))
        for qsi, sib in aux:
            blob += struct.pack('<II', qsi, len(sib)) + sib
        fld(TAG_AUX, blob)
    struct.pack_into('<H', out, 6, n)
    return bytes(out)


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
    converted, skipped, removed = 0, 0, []
    for fn in sorted(os.listdir(KRS_BASE)):
        if not fn.endswith('.txt') or not fn[:-4].isdigit():
            continue
        si = int(fn[:-4])
        elems = obj_file(si)
        if not elems:
            continue
        pairs = pairs_of(elems)
        start_si = None
        name_m = None
        for q, m in pairs:
            if si_dec(q) == Q_STARTINFO:
                start_si = si_dec(m)
            elif si_dec(q) == Q_SHOW:
                name_m = m
        if start_si is None:
            continue  # 非登记项/无链

        # 已含 KRIR 记录 → 幂等跳过
        c = canned_of(elems)
        if c and c[:4] == b'KRIR':
            skipped += 1
            continue

        start_elems = obj_file(start_si)
        if start_elems is None:
            print('  si=%d 启动信息 %d 缺文件，跳过' % (si, start_si))
            continue

        fields, aux, delete_sis = {}, [], [start_si]
        for q, m in pairs_of(start_elems):
            qsi = si_dec(q)
            off = qsi - ISIOFFSET
            inst = si_dec(m)
            if off in KNOWN:
                ie = obj_file(inst)
                if ie is not None:
                    fields[KNOWN[off]] = canned_of(ie)
                    delete_sis.append(inst)
            elif off != 4:  # ShowStream 以外的非标准槽 → 附属实例链保留
                aux.append((qsi, m))

        rec = build_krir(name_m, fields, aux)
        new_pairs = [(q, m) for q, m in pairs if si_dec(q) != Q_STARTINFO]
        new_pairs.append((si_enc(Q_CANNED), rec))
        # 序偶必须按质性 SI 升序——SelectIntentionalityObject 是二分查找。
        new_pairs.sort(key=lambda p: si_dec(p[0]))
        write_obj(os.path.join(KRS_BASE, fn), new_pairs)

        for d in delete_sis:
            p = os.path.join(KRS_BASE, '%d.txt' % d)
            if os.path.exists(p):
                removed.append(d)
                if not DRY:
                    os.remove(p)
        converted += 1
        print('  entry=%d start=%d fields=%s aux=%d del=%d' %
              (si, start_si, sorted(fields), len(aux), len(delete_sis)))

    print('converted=%d skipped=%d removed_files=%d dry=%s' %
          (converted, skipped, len(removed), DRY))


if __name__ == '__main__':
    main()
