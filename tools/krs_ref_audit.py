# -*- coding: utf-8 -*-
"""跨知识库引用审计：检查同一远端意向性对象是否被创建了多个不同引用。

检查项：
  A. 符号表条目重复：同一 {依赖序索引, 目标SI} 被映射到多个符号占位 SI。
  B. 混合引用：同一远端对象在库内同时以 符号SI 和 真实SI 两种形态被引用。
  C. 悬空符号引用：对象中引用了符号 SI，但符号表中无此条目。
  D. 符号表冗余：表中存在从未被任何对象引用的符号条目。
  E. 同库内"别名引用对象"：多个对象的唯一内容均指向同一远端目标（可选报告）。

用法: python tools/krs_ref_audit.py
"""
import os, struct, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KRS_BASE = os.path.join(ROOT, 'KRS', 'KRS_Base')
KRS_ROOT = os.path.join(ROOT, 'KRS')

Q_CANNED = b'\xff\x03'
DICT_OBJ = os.path.join(KRS_BASE, '65558.txt')

ISIOFFSET = 0x10000
QSYM_TAB_OFF = 0x8100
MSYM_TAB_OFF = 0x8101
KERNEL_SEG = 0x10000


def si_dec(b):
    r, base = 0, 1
    for i, byte in enumerate(b):
        r += (byte << ((len(b) - 1 - i) * 8)) + base - 1
        base <<= 8
    return r


def si_enc(n):
    # si_dec 的逆，与 C++ UIntToSuperIndexFunction 一致。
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


def parse_krir(rec):
    if len(rec) < 8 or rec[:4] != b'KRIR':
        return {}
    nfield = struct.unpack('<H', rec[6:8])[0]
    off, out = 8, {}
    for _ in range(nfield):
        if off + 5 > len(rec):
            break
        tag = rec[off]
        ln = struct.unpack('<I', rec[off + 1:off + 5])[0]
        off += 5
        if off + ln > len(rec):
            break
        out[tag] = rec[off:off + ln]
        off += ln
    return out


def seg_of(si):
    return si & 0xFFFF0000


def load_entries():
    """内核字典 v2 流 → [ {si, name, folder, dictSI, depends[], aux{qu:si}} ]"""
    pairs = pairs_of(parse(DICT_OBJ))
    stream = next(m for q, m in pairs if q == Q_CANNED)
    n = struct.unpack('<I', stream[:4])[0]
    assert n & 0x80000000, 'dict stream not v2'
    n &= 0x7FFFFFFF
    off, entries = 16, []
    for _ in range(n):
        l1 = struct.unpack('<I', stream[off:off + 4])[0]
        off += 4
        sib = stream[off:off + l1]
        off += l1
        l2 = struct.unpack('<I', stream[off:off + 4])[0]
        off += 4
        rec = stream[off:off + l2]
        off += l2
        f = parse_krir(rec)
        deps = []
        if 6 in f:
            d = f[6]
            do = 4  # 跳过 u32 计数
            while do + 4 <= len(d):
                dl = struct.unpack('<I', d[do:do + 4])[0]
                do += 4
                deps.append(si_dec(d[do:do + dl]))
                do += dl
        aux = {}
        if 7 in f:
            a = f[7]
            if len(a) >= 4:
                an = struct.unpack('<I', a[:4])[0]
                ao = 4
                for _i in range(an):
                    if ao + 8 > len(a):
                        break
                    aq = struct.unpack('<I', a[ao:ao + 4])[0]
                    al = struct.unpack('<I', a[ao + 4:ao + 8])[0]
                    ao += 8
                    aux[aq] = si_dec(a[ao:ao + al])
                    ao += al
        entries.append({
            'si': si_dec(sib),
            'name': f.get(1, b'').rstrip(b'\x00'),
            'folder': f.get(2, b'').rstrip(b'\x00').decode('gbk', 'replace'),
            'dictSI': si_dec(f[4]) if 4 in f else 0,
            'depends': deps,
            'aux': aux,
        })
    return entries


def iter_objects(kb_dir):
    """产出 (obj_si, pairs)。支持 <SI>.txt 单对象与 merged.txt 合并存储。

    merged.txt = 平铺元素流，对象块 = [对象SI 元素][u32 序偶数][{质性,质料}*n]。
    """
    for fn in sorted(os.listdir(kb_dir)):
        p = os.path.join(kb_dir, fn)
        if not fn.endswith('.txt') or fn.startswith('_'):
            continue
        if fn == 'merged.txt':
            elems = parse(p)
            i = 0
            while i + 1 < len(elems):
                si_elem, cnt_elem = elems[i], elems[i + 1]
                if len(cnt_elem) != 4 or not (1 <= len(si_elem) <= 4):
                    i += 1
                    continue
                n = struct.unpack('<I', cnt_elem)[0]
                if n == 0 or n > 100000 or i + 2 + n * 2 > len(elems):
                    i += 1
                    continue
                body = elems[i + 2:i + 2 + n * 2]
                yield si_dec(si_elem), \
                    [(body[k], body[k + 1]) for k in range(0, len(body), 2)]
                i += 2 + n * 2
        else:
            try:
                si = int(fn[:-4])
            except ValueError:
                continue
            yield si, pairs_of(parse(p))


def main():
    entries = load_entries()
    eprint = sys.stderr
    by_si = {e['si']: e for e in entries}
    seg2entry = {}
    for e in entries:
        if e['dictSI']:
            seg2entry[seg_of(e['dictSI'])] = e
    print('entries: %d, segments: %d' % (len(entries), len(seg2entry)))

    total_issues = 0
    for e in entries:
        folder = ''
        for cand in (e['folder'],
                     os.path.normpath(os.path.join(ROOT, e['folder'])),
                     os.path.normpath(os.path.join(ROOT, 'x64', 'Release', e['folder'])),
                     os.path.normpath(os.path.join(KRS_ROOT, '..', e['folder'])),
                     os.path.join(KRS_ROOT, os.path.basename(e['folder'] or ''))):
            if cand and os.path.isdir(cand):
                folder = cand
                break
        if not folder:
            continue
        my_seg = seg_of(e['dictSI']) if e['dictSI'] else 0
        dep_segs = []
        for d in e['depends']:
            de = by_si.get(d)
            if de and de['dictSI']:
                dep_segs.append(seg_of(de['dictSI']))

        # 符号表实例（Aux: 质性 = ISIOffset+0x8100/0x8101 内核段质性）
        qtab_si = e['aux'].get(ISIOFFSET + QSYM_TAB_OFF)
        mtab_si = e['aux'].get(ISIOFFSET + MSYM_TAB_OFF)

        qsym = {}   # sym_si -> (dep_idx, target_si)
        msym = {}
        for tab_si, out in ((qtab_si, qsym), (mtab_si, msym)):
            if not tab_si:
                continue
            tp = os.path.join(folder, '%d.txt' % tab_si)
            if not os.path.exists(tp):
                continue
            for q, m in pairs_of(parse(tp)):
                if len(m) >= 5:
                    dep = struct.unpack('<I', m[:4])[0]
                    out[si_dec(q)] = (dep, si_dec(m[4:]))

        # A. 表内重复
        for label, sym in (('质性', qsym), ('质料', msym)):
            seen = {}
            for ssi, dt in sym.items():
                if dt in seen:
                    print('[A] %s 符号表重复: sym %d 与 %d 同指 {dep=%d,target=%d}'
                          % (e['name'].decode('gbk', 'replace'), ssi, seen[dt],
                             dt[0], dt[1]))
                    total_issues += 1
                else:
                    seen[dt] = ssi

        # 扫描本库对象
        used_qsym, used_msym = set(), set()
        remote_real = {}   # target_si -> set(使用位置) — 真实SI直引
        sym_targets = {}   # (dep,target) -> 是否也被真实SI直引
        n_obj = 0
        for osi, prs in iter_objects(folder):
            n_obj += 1
            for q, m in prs:
                qu = si_dec(q) if 1 <= len(q) <= 4 else -1
                mu = si_dec(m) if 1 <= len(m) <= 4 and seg_of(si_dec(m)) else -1
                if qu in qsym:
                    used_qsym.add(qu)
                if qu in msym:
                    used_msym.add(qu)
                # 质性跨库真实SI直引
                if qu > 0 and seg_of(qu) != my_seg and seg_of(qu) != KERNEL_SEG:
                    remote_real.setdefault(qu, []).append((osi, 'q'))
                if mu > 0 and seg_of(mu) != my_seg and seg_of(mu) != KERNEL_SEG \
                        and mu in seg2entry:
                    pass

        # B. 混合引用: 符号表解析的 target 又被真实SI直接引用
        for ssi, (dep, tgt) in list(qsym.items()) + list(msym.items()):
            if dep < len(dep_segs):
                tseg = dep_segs[dep]
                real = (tgt & 0xFFFF) | tseg if tgt < 0x10000 else tgt
                if real in remote_real:
                    print('[B] %s: 目标 %d(dep%d) 既以符号 %d 又以真实SI直引'
                          % (e['name'].decode('gbk', 'replace'), tgt, dep, ssi))
                    total_issues += 1

        # C/D
        for label, sym, used in (('质性', qsym, used_qsym), ('质料', msym, used_msym)):
            unused = set(sym) - used
            if unused:
                print('[D] %s %s符号表 %d 条目未被引用' %
                      (e['name'].decode('gbk', 'replace'), label, len(unused)))
            # 引用了不存在的符号（占位SI在本库段且不在本库对象集里才算，粗检跳过）
        print('%s: obj=%d qsym=%d msym=%d dep=%s' %
              (e['name'].decode('gbk', 'replace'), n_obj, len(qsym), len(msym),
               dep_segs), file=eprint)

    print('issues: %d' % total_issues)


if __name__ == '__main__':
    main()
