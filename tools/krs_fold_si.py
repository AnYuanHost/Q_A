# -*- coding: utf-8 -*-
"""把已合并库目录里残留的 <SI>.txt 散对象回叠进 merged.txt 并删除散文件。

策略：
- 白名单边车（内核直读路径文件）保留为文件，不 fold 不删。
- si 与 merged 记录一致     -> 删文件
- si 与 merged 记录冲突     -> si 比 merged.txt 新则 si 版回叠，否则保留 merged 版删文件
- si 孤儿且与库同段         -> 回叠（合并后写入的归档/对象，ReadFromFolder 可达的活数据）
- si 孤儿且段外             -> 删（外来残留）

用法: python tools/krs_fold_si.py [--dry-run]
"""
import os, struct, sys, shutil

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KRS = os.path.join(ROOT, 'KRS')
DRY = '--dry-run' in sys.argv

# 内核直读路径边车：ReadObjectFile/WriteObjectFile 按 <SI>.txt 直接寻址，
# 合并进 merged.txt 后文件必须仍在。
SIDECARS = {
    'Service_KRS': {524288, 524289, 524290, 524291, 524292, 524293, 524335},
    'Assist_KRS':  {720897, 720899},
    'Context_KRS': {589824, 589825, 589826, 589827, 589828, 589829},
}


def parse(buf):
    off, elems = 0, []
    while off + 4 <= len(buf):
        sz = struct.unpack('<I', buf[off:off + 4])[0]
        off += 4
        if off + sz > len(buf):
            break
        elems.append(buf[off:off + sz])
        off += sz
    return elems


def si_dec(b):
    r, base = 0, 1
    for i, x in enumerate(b):
        r += (x << ((len(b) - 1 - i) * 8)) + base - 1
        base <<= 8
    return r


def si_enc(n):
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


def merged_records(path):
    """merged.txt -> (有序 [(si, body_bytes)], {si: idx})；body = [u32 n][pairs] 原始字节"""
    elems = parse(open(path, 'rb').read())
    recs, i = [], 0
    while i + 1 < len(elems):
        si_e, cnt = elems[i], elems[i + 1]
        if len(cnt) != 4 or not (1 <= len(si_e) <= 4):
            i += 1
            continue
        n = struct.unpack('<I', cnt)[0]
        if n == 0 or n > 100000 or i + 2 + n * 2 > len(elems):
            i += 1
            continue
        body = b''.join(struct.pack('<I', len(e)) + e for e in elems[i + 1:i + 2 + n * 2])
        recs.append((si_dec(si_e), body))
        i += 2 + n * 2
    return recs


def write_merged(path, recs):
    out = bytearray()
    for si, body in recs:
        sb = si_enc(si)
        out += struct.pack('<I', len(sb)) + sb + body
    with open(path, 'wb') as f:
        f.write(bytes(out))


def main():
    for lib in sorted(os.listdir(KRS)):
        d = os.path.join(KRS, lib)
        mp = os.path.join(d, 'merged.txt')
        if not os.path.isdir(d) or not os.path.isfile(mp):
            continue
        si_files = [f for f in os.listdir(d)
                    if f.endswith('.txt') and f[:-4].isdigit()]
        if not si_files:
            continue
        recs = merged_records(mp)
        mrec = {si: body for si, body in recs}
        seg = min(mrec) & 0xFFFF0000 if mrec else 0
        mtm = os.path.getmtime(mp)
        side = SIDECARS.get(lib, set())
        n_dup = n_fold = n_keepm = n_seg_out = n_side = 0
        folds = {}
        for f in si_files:
            si = int(f[:-4])
            fp = os.path.join(d, f)
            if si in side:
                n_side += 1
                continue
            body = open(fp, 'rb').read()
            if si in mrec:
                if mrec[si] == body:
                    n_dup += 1
                elif os.path.getmtime(fp) > mtm:
                    folds[si] = body   # si 更新：si 版回叠
                    n_fold += 1
                else:
                    n_keepm += 1       # merged 更新：弃 si
            elif (si & 0xFFFF0000) == seg:
                folds[si] = body       # 同段孤儿：归档/边车对象回叠
                n_fold += 1
            else:
                n_seg_out += 1         # 段外孤儿：外来残留
        if not DRY:
            # 应用回叠：原位替换 + 追加，按 SI 排序追加
            seen = set()
            new_recs = []
            for si, body in recs:
                new_recs.append((si, folds.pop(si, body)))
                seen.add(si)
            for si in sorted(folds):
                if si not in seen:
                    new_recs.append((si, folds[si]))
            write_merged(mp, new_recs)
            for f in si_files:
                si = int(f[:-4])
                if si in side:
                    continue
                os.remove(os.path.join(d, f))
        print(f"{lib:32} keep={n_side} dup-del={n_dup} fold={n_fold} "
              f"merged-wins-del={n_keepm} foreign-del={n_seg_out}")
    print(('DRY-RUN ' if DRY else '') + 'done')


if __name__ == '__main__':
    main()
