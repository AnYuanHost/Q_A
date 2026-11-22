# -*- coding: utf-8 -*-
"""按"归档根对象"精确清理方案归档（同库旧版本 / 指定库的跨库副本）。

与 `krs_lib_dedup.py` 的差别：不靠"最长可打印 ASCII 段"猜名字，而是解析
对象槽 —— **只有同时含 `SolutionInformationManager`（低字 0x27）与
`ShowStream`（低字 4）的对象才算归档根**，名字取自 ShowStream 质料。
这样伴随数据对象（里面也可能含方案名字节）不会被误判成同名组，
也就不会把唯一的那份根当成"旧版本"删掉（Calc_KRS 的 RealCalc 曾这样丢）。

只移动散文件 `.txt`（移到 %TEMP%/krs_prune_trash，可回滚）；merged.txt
里承载的记录不动（它们不是散文件副本）。

用法：
  python -X utf8 tools/sol_owner_prune.py ls    Calc_KRS
  python -X utf8 tools/sol_owner_prune.py dup   Calc_KRS            # 预演同库去重
  python -X utf8 tools/sol_owner_prune.py dup   Calc_KRS --apply
  python -X utf8 tools/sol_owner_prune.py drop  ImGuiCore_KRS --names UiAppRun,UiPageDash --apply
"""
import os, re, sys, glob, shutil, struct

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TRASH = os.path.join(os.environ.get('TEMP', ROOT), 'krs_prune_trash')


def elems(buf):
    out, pos, n = [], 0, len(buf)
    while pos + 4 <= n:
        sz = struct.unpack_from('<I', buf, pos)[0]
        pos += 4
        if sz == 0 or pos + sz > n:
            break
        out.append(buf[pos:pos + sz])
        pos += sz
    return out


def si_of(b):
    if len(b) == 2 and b[0] == 0xff:
        return 0x10000 + b[1] - 1
    if len(b) == 3 and b[1] == 0xff:
        return (b[0] + 2) * 0x10000 + b[2] - 2
    return None


def obj_of(path):
    """单文件 → [(si, pairs)]（与前端 parseObjectFile 同构）"""
    buf = open(path, 'rb').read()
    out = []
    es = elems(buf)
    i = 0
    if os.path.basename(path) == 'merged.txt':
        while i + 1 < len(es):
            si_e, cnt_e = es[i], es[i + 1]
            if len(cnt_e) != 4 or not (1 <= len(si_e) <= 4):
                i += 1
                continue
            n = struct.unpack_from('<I', cnt_e, 0)[0]
            if not n or n > 100000 or i + 2 + n * 2 > len(es):
                i += 1
                continue
            pairs = [(es[i + 2 + k], es[i + 3 + k]) for k in range(0, n * 2, 2)]
            out.append((si_of(si_e), pairs))
            i += 2 + n * 2
    else:
        si = int(os.path.basename(path)[:-4])
        # 单对象文件：首元素是 u32 对数，其后才是 {质性, 质料} 对
        count = struct.unpack_from('<I', es[0], 0)[0] if es and len(es[0]) == 4 else 0
        pairs = [(es[1 + k], es[2 + k]) for k in range(0, 2 * count, 2)
                 if 2 + k < len(es)]
        out.append((si, pairs))
    return out


def roots_of(path):
    """→ [(name, si)]：含 0x27 且带 ShowStream 的对象"""
    res = []
    for si, pairs in obj_of(path):
        is_arch = False
        name = None
        for q, m in pairs:
            qsi = si_of(q)
            if qsi is None:
                continue
            low = qsi & 0xffff
            if low == 0x27:
                is_arch = True
            elif low == 4:
                t = m.rstrip(b'\0')
                if t:
                    try:
                        name = t.decode('utf-8')
                    except UnicodeDecodeError:
                        name = t.decode('gbk', 'replace')
        if is_arch and name and re.fullmatch(r'[\w\u4e00-\u9fa5.\-]{2,96}', name):
            res.append((name, si))
    return res


def merged_sis(libdir):
    p = os.path.join(libdir, 'merged.txt')
    if not os.path.exists(p):
        return set()
    return {si for si, _ in obj_of(p) if isinstance(si, int)}


def scan(lib):
    d = os.path.join(ROOT, 'KRS', lib)
    ms = merged_sis(d)
    by = {}
    for f in glob.glob(os.path.join(d, '[0-9]*.txt')):
        si = int(os.path.basename(f)[:-4])
        for name, rsi in roots_of(f):
            by.setdefault(name, []).append((rsi, si in ms))
    return d, ms, by


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        return 1
    mode, lib = sys.argv[1], sys.argv[2]
    apply_ = '--apply' in sys.argv
    names = None
    for i, a in enumerate(sys.argv):
        if a == '--names' and i + 1 < len(sys.argv):
            names = {x.strip() for x in sys.argv[i + 1].split(',') if x.strip()}

    d, ms, by = scan(lib)
    print('[SCAN] %s 归档根名 %d 组，merged 记录 %d 条' % (lib, len(by), len(ms)))
    if mode == 'ls':
        for nm in sorted(by):
            print('   %-32s %s' % (nm, sorted(si for si, _ in by[nm])))
        return 0

    drop = []
    for nm, items in sorted(by.items()):
        sis = sorted(si for si, _ in items)
        if mode == 'dup':
            if len(sis) < 2:
                continue
            keep = sis[-1]
            drop += [(nm, s) for s in sis if s != keep and s not in ms]
        elif mode == 'drop':
            if names is not None and nm not in names:
                continue
            drop += [(nm, s) for s in sis if s not in ms]

    print('[PLAN] 可移动 %d 个散文件' % len(drop))
    for nm, s in drop[:20]:
        print('   %-32s %d' % (nm, s))
    if not apply_ or not drop:
        if not apply_:
            print('[PLAN] 预演；加 --apply 执行')
        return 0

    os.makedirs(TRASH, exist_ok=True)
    moved = 0
    for nm, s in drop:
        src = os.path.join(d, '%d.txt' % s)
        if os.path.exists(src):
            shutil.move(src, os.path.join(TRASH, '%s_%d.txt' % (lib, s)))
            moved += 1
    print('[APPLY] 已移动 %d 个 -> %s' % (moved, TRASH))
    return 0


if __name__ == '__main__':
    sys.exit(main())