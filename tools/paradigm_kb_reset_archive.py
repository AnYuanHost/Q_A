# -*- coding: utf-8 -*-
"""重置管理范式知识库群的归档区，并一次性重新归档全部解法。

背景：合并库（只有 merged.txt）的归档区落在 `<offset+40>` 起的独立文件上；
反复归档会在不同 SI 上留下**同名的多组归档对象**（`ws.sol.list` 会出现
多条同名方案）。本工具先清掉归档区（语境登记 + `<SI>.txt` 文件），再按
JOBS 顺序各归档一次，最后重启内核验收。

用法：
  python -X utf8 tools/paradigm_kb_reset_archive.py            # 清理 + 重新归档
  python -X utf8 tools/paradigm_kb_reset_archive.py --list     # 只列出当前归档
前提：清理阶段可以在内核运行中执行（kb.obj.remove），归档后需重启内核
（`ws.sol.list` 的源名索引是启动时预热的）。
"""
import io, os, sys, contextlib, re

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi, paradigm_sol_build as B

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def quiet_call(op, p, timeout=240):
    with contextlib.redirect_stdout(io.StringIO()):
        return epi.call(op, p, timeout=timeout, verbose=False)


def lib_files(base):
    d = None
    for name in os.listdir(os.path.join(ROOT, 'KRS')):
        pass
    return None


def lib_dir(folder):
    # folder 形如 ..\..\KRS\Paradigm_Core_KRS
    return os.path.join(ROOT, *folder.replace('\\', '/').split('/')[-2:])


def archive_files(base, folder):
    d = os.path.join(ROOT, 'KRS', folder.replace('\\', '/').split('/')[-1])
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
    ok, objs, _ = quiet_call('kbase.objects', {'context': ctx}, timeout=180)
    return [o['si'] for o in (objs or []) if isinstance(o, dict) and o.get('si')]


def main():
    if '--list' in sys.argv:
        for lib, (entry, folder, off, ctx) in B.LIBS.items():
            ok, pay, _ = quiet_call('ws.sol.list', {'context': ctx}, timeout=180)
            print(lib, 'ctx', ctx, [(s.get('name'), s.get('archiveSI'))
                                    for s in (pay or {}).get('solutions', [])])
        return 0

    for lib, (entry, folder, off, ctx) in B.LIBS.items():
        files = archive_files(off, folder)
        ctx_sis = set(objects_si(ctx))
        print('%s: 归档文件 %d 个，语境对象 %d 个' % (lib, len(files), len(ctx_sis)))
        for si, path in files:
            if si in ctx_sis:
                ok, _, err = quiet_call('kb.obj.remove', {'entry': entry, 'si': si}, timeout=60)
                if not ok:
                    print('   remove ctx si=%d 失败: %s' % (si, err))
            os.remove(path)
        print('   已清理')

    print('== 重新归档 ==')
    # 不传 attachNow：合并库的 LI.Offset 实测为 0，attachNow=1 会直接
    # archive_unreachable；不传则走「挂接延后」分支返回 ok=True，
    # 归档对象已按 <SI>.txt 落盘，重启后 ws.sol.list 即可见。
    for name, lib in B.JOBS:
        entry, folder, off, ctx = B.LIBS[lib]
        prm = B.params(name, lib)
        prm.pop('attachNow', None)
        ok, pay, err = quiet_call('ws.sol.archive', prm, timeout=300)
        print('  %-20s ok=%s %s' % (name, ok, err if err else str(pay)[:80]))
    print('提示：现在重启内核（stop-all → start-all），再跑 --list 验收。')
    return 0


if __name__ == '__main__':
    sys.exit(main())