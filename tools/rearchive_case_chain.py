# -*- coding: utf-8 -*-
"""重建「范式三段论案例/展示」两库的方案归档区并各归档一次。

为什么需要它：`ws.sol.archive` **不幂等**——每调一次就在归档区新占一组
（档案槽 + 伴随对象），于是同一个方案名会在 `ws.sol.list` 里出现多条。
多次改脚本反复归档后，路由解析会挑中一组**过期的**档案（脚本内容还是
旧的），表现为"源码改了、沙盒行为没变"，比日志缺失更难察觉。

用法：
  python -X utf8 tools/rearchive_case_chain.py          # 清理 + 重新归档
  python -X utf8 tools/rearchive_case_chain.py --list   # 只看当前
前提：清理可在内核运行中执行（kb.obj.remove）；归档完成后必须重启内核，
因为 `ws.sol.list` 的源名索引是启动时预热的。
"""
import contextlib
import io
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = r'..\..\KRS\Data\KRS_Solution'

LIBS = {
    'case': (66202, '..\\..\\KRS\\Paradigm_SyllogismCase_KRS', 0x430000, 68),
    'view': (66203, '..\\..\\KRS\\Paradigm_SyllogismView_KRS', 0x440000, 69),
}

JOBS = [
    ('ParadigmSyllogismCaseQuery', 'case'),
    ('ParadigmSyllogismCaseGenerate', 'case'),
    ('ParadigmSyllogismCaseCheck', 'case'),
    ('ParadigmSyllogismCaseRun', 'case'),
    ('ParadigmCaseField', 'case'),
    ('ParadigmSyllogismCaseView', 'view'),
    ('ParadigmSyllogismCaseViewSource', 'view'),
    ('ParadigmSyllogismCaseResultForm', 'view'),
    ('ParadigmSyllogismCaseReport', 'view'),
]


def quiet(op, params, timeout=240):
    with contextlib.redirect_stdout(io.StringIO()):
        return epi.call(op, params, timeout=timeout, verbose=False)


def lib_dir(folder):
    return os.path.join(ROOT, 'KRS', folder.replace('\\', '/').split('/')[-1])


def archive_files(base, folder):
    d = lib_dir(folder)
    out = []
    for f in os.listdir(d):
        m = re.fullmatch(r'(\d+)\.txt', f)
        if not m:
            continue
        si = int(m.group(1))
        if si >= base + 40:
            out.append((si, os.path.join(d, f)))
    return sorted(out)


def objects_si(ctx):
    ok, objs, _ = quiet('kbase.objects', {'context': ctx}, timeout=180)
    return [o['si'] for o in (objs or []) if isinstance(o, dict) and o.get('si')]


def listing(ctx):
    ok, pay, _ = quiet('ws.sol.list', {'context': ctx}, timeout=180)
    return [(s.get('name'), s.get('archiveSI'))
            for s in (pay or {}).get('solutions', [])]


def clear_all():
    for key, (entry, folder, off, ctx) in LIBS.items():
        files = archive_files(off, folder)
        ctx_sis = set(objects_si(ctx))
        print('%s: 归档文件 %d 个，语境对象 %d 个' % (key, len(files), len(ctx_sis)))
        for si, path in files:
            if si in ctx_sis:
                ok, _, err = quiet('kb.obj.remove', {'entry': entry, 'si': si}, timeout=60)
                if not ok:
                    print('   remove ctx si=%d 失败: %s' % (si, err))
            try:
                os.remove(path)
            except OSError:
                pass
        print('   已清理')


def archive_all():
    for name, key in JOBS:
        entry, folder, off, ctx = LIBS[key]
        prm = {
            'lan': SRC + '\\' + name + '.lan',
            'pi': SRC + '\\' + name + '.pi',
            'name': name,
            'kbFolder': folder,
            'kbOffset': off,
            'entry': entry,
            'attachNow': 1,
        }
        ok, pay, err = quiet('ws.sol.compile', prm, timeout=180)
        if not ok:
            print('  %-34s COMPILE-FAIL %s' % (name, err))
            continue
        ok, pay, err = quiet('ws.sol.archive', prm, timeout=300)
        print('  %-34s archive=%s %s' % (name, ok, err if err else ''))


def main():
    if '--list' in sys.argv:
        for key, (entry, folder, off, ctx) in LIBS.items():
            print(key, 'ctx', ctx, listing(ctx))
        return 0
    clear_all()
    print('== 重新归档 ==')
    archive_all()
    print('提示：重启内核后跑 --list 验收（源名索引是启动时预热的）。')
    return 0


if __name__ == '__main__':
    sys.exit(main())