# -*- coding: utf-8 -*-
"""方案编译 + 归档 + 在库回读（按库参数驱动的通用口）。

为什么单独成工具：本仓库的 `ws.sol.archive` 有两条硬性前置——
  1. `entry` / `kbFolder` / `kbOffset` 必须**显式**给（只给 folder 会
     archive_unreachable；entry 缺失会退化成"按文件夹名反查"，新库恒为 0）；
  2. 归档后必须在**同一实例**内用 `ws.sol.list {context}` 回读 hasLan/hasPi，
     否则"归档成功"和"在库可枚举"是两件事。

用法：
  python -X utf8 tools/paradigm_sol_archive.py --entry 66203 \
      --folder "..\\..\\KRS\\Paradigm_SyllogismView_KRS" --offset 0x440000 \
      --ctx 69 --name ParadigmSyllogismCaseView --name ParadigmSyllogismCaseViewSource
  python -X utf8 tools/paradigm_sol_archive.py ... --check-only
"""
import contextlib
import io
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

SRC = r'..\..\KRS\Data\KRS_Solution'


def quiet(op, p, timeout=180):
    with contextlib.redirect_stdout(io.StringIO()):
        return epi.call(op, p, timeout=timeout, verbose=False)


def sol_list(ctx):
    ok, pay, _ = quiet('ws.sol.list', {'context': ctx})
    out = {}
    for s in ((pay or {}).get('solutions') or []):
        nm = (s.get('name') or '').strip()
        if nm:
            out[nm] = (s.get('hasLan'), s.get('hasPi'))
    return out


def params(name, entry, folder, off):
    # attachNow=1：独立库（非 merged），归档后立即把档案挂进本实例字典，
    # 否则 ws.sol.list 看不到（见文件头说明）。
    return {'lan': SRC + '\\' + name + '.lan', 'pi': SRC + '\\' + name + '.pi',
            'name': name, 'kbFolder': folder, 'kbOffset': off,
            'entry': entry, 'attachNow': 1}


def main():
    a = sys.argv[1:]

    def flag(k, d=None):
        return a[a.index(k) + 1] if k in a else d

    entry = int(flag('--entry', '0'))
    folder = flag('--folder', '')
    off = int(flag('--offset', '0'), 16)
    ctx = int(flag('--ctx', '0'))
    names = [a[i + 1] for i, x in enumerate(a) if x == '--name']
    if not names or entry == 0 or not folder:
        print(__doc__)
        return 2

    before = sol_list(ctx)
    print('归档前 在库=%d' % len(before))

    if '--check-only' not in a:
        for nm in names:
            ok, pay, err = quiet('ws.sol.compile',
                                 params(nm, entry, folder, off))
            print('  compile %-36s ok=%s %s' % (nm, ok, err))
            if not ok:
                continue
            ok, pay, err = quiet('ws.sol.archive',
                                 params(nm, entry, folder, off))
            print('  archive %-36s ok=%s %s' % (nm, ok, err))
            time.sleep(0.3)

    after = sol_list(ctx)
    print('归档后 在库=%d' % len(after))
    bad = 0
    for nm in names:
        hit = after.get(nm)
        good = bool(hit) and bool(hit[0]) and bool(hit[1])
        if not good:
            bad += 1
        print('   %-36s %-4s %s' % (nm, 'OK' if good else 'MISS', hit))
    print('结果：%s' % ('全部在库' if bad == 0 else 'FAIL %d 项' % bad))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())