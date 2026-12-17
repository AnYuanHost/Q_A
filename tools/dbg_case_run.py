# -*- coding: utf-8 -*-
"""无界面调试驱动：不启动 web / 前端 / 图形界面，直接起沙盒内核跑调试案例。

## 为什么要有这一份

在此之前，"抛任务 → 参数化 → 跑 → 比对"四件事散在一次性脚本里，且各有硬伤：

  * `paradigm_sandbox_e2e.py` 走 `POST /api/v1/plugins/sandbox/command`，
    **必须先把 web server 拉起来**——图形界面挂了就调不了；
  * `kb_case_drive.py` 直连交换目录（这点是对的），但只会"写文件 + 泵 N 轮"，
    没有参数注入、没有期望比对，对不对要人眼看日志；
  * `_calc_drive*.py` 把键表和表单回执写死在脚本里，换一个被测方案就得复制一份。

本脚本只依赖两样东西：一个可执行的 `Service_Base.exe`，和一棵完整的 KRS 树。
两者都在仓库里，因此可以**完全离线、无窗口**地跑回归。

## 它怎么工作

1. 在 `<root>/_dbgcase/` 下布置一个独立沙盒（exe + dll + KRS 副本），
   交换目录是 `_dbgcase/KRS/Service_Exchange`——与主内核、与前端沙盒都不相交；
2. `subprocess` 起 `Service_Base.exe --daemon --sandbox`；
3. 用 `tools/svc.py` 的交换协议直接发 `sandbox.dbg.case`
   （布防 → 登记 → 按名绑参 → 投递 → 泵进 → 读值 → 比对，一次交换完成）；
4. 打印逐槽报告并以退出码反映成败，可直接进 CI。

## 用法

    python -X utf8 tools/dbg_case_run.py --case tools/dbg_cases.default.json
    python -X utf8 tools/dbg_case_run.py --stem ParadigmArithStep \
        --arg OperandA=3 --arg OperandB=4 --expect OperandResult=7

`--case` 读声明式用例表（见 `tools/dbg_cases.default.json`），
`--stem/--arg/--expect` 是单例快捷方式，两者可混用（命令行优先）。
"""
import argparse
import json
import os
import shutil
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)

SANDBOX = os.path.join(ROOT, '_dbgcase')
EXCHANGE = os.path.join(SANDBOX, 'KRS', 'Service_Exchange')

# 复制哪些 KRS 库。
#
# 这里**不排除任何库**：曾经为了把布置时间从分钟级压到十几秒，跳过
# `UiFrame_KRS`/`ImGuiCore_KRS`/`_snapshots`，结果沙盒在 `BEPDlg` 阶段
# 直接 SEH 崩溃（`av=addr=0`，紧跟 `[BEPDlg-w] solinfo ok`）——
# `--sandbox` 启动时的 BEPD 对话框要按名解析解法档案，缺库就解不到。
# 布置慢一点可以接受，"能起不来"不可接受。
KRS_SKIP = {'Service_Exchange', 'Service_Exchange_Test'}


def log(msg):
    print(msg, flush=True)


def find_exe():
    for rel in (('x64', 'Release', 'Service_Base.exe'),
                ('Service_Base', 'x64', 'Release', 'Service_Base.exe')):
        p = os.path.join(ROOT, *rel)
        if os.path.exists(p):
            return p
    raise SystemExit('找不到 Service_Base.exe')


def find_dll_dir():
    for rel in (('x64', 'Debug'), ('x64', 'Release'),
                ('前端网页', 'app', 'data', 'sandbox', 'dbg', 'x64', 'Debug')):
        d = os.path.join(ROOT, *rel)
        if os.path.isdir(d) and any(n.endswith('.dll') for n in os.listdir(d)):
            return d
    raise SystemExit('找不到 dll 目录')


def _same_file(a, b):
    try:
        sa, sb = os.stat(a), os.stat(b)
        return sa.st_size == sb.st_size and abs(sa.st_mtime - sb.st_mtime) < 1.0
    except OSError:
        return False


def _sync_flat_dir(src_dir, dst_dir, exts=None):
    if not os.path.isdir(src_dir):
        return 0
    os.makedirs(dst_dir, exist_ok=True)
    n = 0
    for name in os.listdir(src_dir):
        if exts and not any(name.lower().endswith(e) for e in exts):
            continue
        sp = os.path.join(src_dir, name)
        if not os.path.isfile(sp):
            continue
        dp = os.path.join(dst_dir, name)
        if not _same_file(sp, dp):
            shutil.copy2(sp, dp)
            n += 1
    return n


def stage(reset=False):
    """布置沙盒：exe + dll + KRS 子集 + 空交换目录。"""
    exe = find_exe()
    dlls = find_dll_dir()
    out_exe = os.path.join(SANDBOX, 'x64', 'Release', 'Service_Base.exe')
    os.makedirs(os.path.dirname(out_exe), exist_ok=True)
    if reset or not _same_file(exe, out_exe):
        shutil.copy2(exe, out_exe)
        log('  exe -> %s' % out_exe)
    _sync_flat_dir(dlls, os.path.dirname(out_exe), exts=('.dll',))
    _sync_flat_dir(dlls, os.path.join(SANDBOX, 'x64', 'Debug'), exts=('.dll',))
    # KRS：逐个库复制，跳过大的界面库；方案源必须完整（调试要编译它们）
    src_krs = os.path.join(ROOT, 'KRS')
    dst_krs = os.path.join(SANDBOX, 'KRS')
    os.makedirs(dst_krs, exist_ok=True)
    if reset or not os.path.isdir(os.path.join(dst_krs, 'Service_KRS')):
        n = 0
        for name in os.listdir(src_krs):
            if name in KRS_SKIP:
                continue
            s = os.path.join(src_krs, name)
            d = os.path.join(dst_krs, name)
            if not os.path.isdir(s):
                continue
            if os.path.isdir(d):
                if reset:
                    shutil.rmtree(d, ignore_errors=True)
                else:
                    continue
            shutil.copytree(s, d)
            n += 1
        log('  KRS: 复制 %d 个库' % n)
    else:
        nsol = _sync_flat_dir(
            os.path.join(src_krs, 'Data', 'KRS_Solution'),
            os.path.join(dst_krs, 'Data', 'KRS_Solution'),
            exts=('.lan', '.pi'))
        nsol += _sync_flat_dir(
            os.path.join(src_krs, 'Data', 'KRS_Solution', 'cases'),
            os.path.join(dst_krs, 'Data', 'KRS_Solution', 'cases'),
            exts=('.lan', '.pi'))
        nsol += _sync_flat_dir(
            os.path.join(src_krs, 'Data', 'KB_Registry'),
            os.path.join(dst_krs, 'Data', 'KB_Registry'))
        ndbg = _sync_flat_dir(
            os.path.join(src_krs, 'KRS_Base'),
            os.path.join(dst_krs, 'KRS_Base'))
        for name in os.listdir(src_krs):
            if name in KRS_SKIP or name == 'KRS_Base':
                continue
            s = os.path.join(src_krs, name)
            d = os.path.join(dst_krs, name)
            if not os.path.isdir(s):
                continue
            if not os.path.isdir(d):
                shutil.copytree(s, d)
                ndbg += 1
            elif name.endswith('_Debug_KRS') or name == 'SandboxDebug_KRS':
                ndbg += _sync_flat_dir(s, d)
                ndbg += _sync_flat_dir(
                    os.path.join(s, 'solutions'),
                    os.path.join(d, 'solutions'),
                    exts=('.lan', '.pi'))
            else:
                for aux_fn in ('merged.txt', 'branch_filters.txt'):
                    aux_src = os.path.join(s, aux_fn)
                    aux_dst = os.path.join(d, aux_fn)
                    if os.path.isfile(aux_src) and not _same_file(aux_src, aux_dst):
                        shutil.copy2(aux_src, aux_dst)
                        ndbg += 1
                ndbg += _sync_flat_dir(
                    os.path.join(s, 'solutions'),
                    os.path.join(d, 'solutions'),
                    exts=('.lan', '.pi'))
        if nsol or ndbg:
            log('  KRS 增量同步: %d 个主方案脚本, %d 项调试库资产' % (nsol, ndbg))
    for sub in ('requests', 'responses'):
        os.makedirs(os.path.join(EXCHANGE, sub), exist_ok=True)
    # 离线回归沙盒固定屏蔽外网路由（避免 KBGitPing 随外网在线态在 50/51 间浮动或无网超时）
    sb_route = os.path.join(dst_krs, 'Data', 'KB_Registry', 'kb_sync_route.json')
    if os.path.isdir(os.path.dirname(sb_route)):
        with open(sb_route, 'w', encoding='utf-8') as rf:
            json.dump({
                'primaryChannel': 'git',
                'fallbackChannel': 'server',
                'gitEnabled': False,
                'serverEnabled': False,
                'gitRepoUrl': '',
                'serverEndpoint': '',
            }, rf, ensure_ascii=False, indent=2)
    # owner.txt 是运行时产物；带上会让存活判定认错宿主
    own = os.path.join(EXCHANGE, 'owner.txt')
    if os.path.exists(own):
        try:
            os.remove(own)
        except OSError:
            pass
    return out_exe


def start_daemon():
    exe = os.path.join(SANDBOX, 'x64', 'Release', 'Service_Base.exe')
    cwd = os.path.dirname(exe)
    logf = open(os.path.join(SANDBOX, 'daemon.out'), 'wb')
    env = dict(os.environ)
    env['QI_GUI_HEADLESS'] = '1'
    p = subprocess.Popen([exe, '--daemon', '--sandbox'], cwd=cwd,
                         env=env, stdout=logf, stderr=subprocess.STDOUT)
    os.environ['SVC_EXCHANGE_DIR'] = EXCHANGE
    import svc
    svc.REQD = os.path.join(EXCHANGE, 'requests')
    svc.RSPD = os.path.join(EXCHANGE, 'responses')
    for _ in range(90):
        time.sleep(1)
        try:
            ok, pay = svc.call('service.ping', {}, timeout=5, quiet=True)
            if ok:
                return p, svc
        except Exception:
            pass
    p.terminate()
    raise SystemExit('沙盒内核未能在 90s 内应答；看 %s' % os.path.join(SANDBOX, 'daemon.out'))


def load_cases(path, extra_args, extra_expect, extra_stubs=None, extra_expect_stubs=None):
    """读用例表；命令行给的单例追加到列表末尾。"""
    cases = []
    if path:
        with open(path, encoding='utf-8') as f:
            data = json.load(f)
        for c in (data.get('cases') or []):
            cases.append({
                'id': c.get('id', ''),
                'owner': c.get('owner', ''),
                'label': c.get('label') or c.get('name') or c.get('stem'),
                'kb': c.get('kb', ''),
                'name': c.get('name') or c.get('stem'),
                'stem': c.get('stem') or c.get('name'),
                'rounds': c.get('rounds', 6),
                'stopOnExpect': c.get('stopOnExpect', 1),
                'args': dict(c.get('args') or {}),
                'expect': dict(c.get('expect') or {}),
                'stubs': dict(c.get('stubs') or {}),
                'expectStubs': list(c.get('expectStubs') or []),
            })
    if extra_args or extra_expect or extra_stubs or extra_expect_stubs or CLI_STEM:
        if CLI_STEM:
            args, expect, stubs = {}, {}, {}
            for kv in (extra_args or []):
                k, _, v = kv.partition('=')
                args[k] = int(v, 0)
            for kv in (extra_expect or []):
                k, _, v = kv.partition('=')
                expect[k] = int(v, 0)
            for kv in (extra_stubs or []):
                k, _, v = kv.partition('=')
                stubs[k] = v or (k + '_DbgReplace')
            cases.append({
                'label': CLI_STEM,
                'kb': '',
                'name': CLI_STEM,
                'stem': CLI_STEM,
                'rounds': CLI_ROUNDS,
                'stopOnExpect': 1,
                'args': args,
                'expect': expect,
                'stubs': stubs,
                'expectStubs': list(extra_expect_stubs or list(stubs.keys())),
            })
    return cases


def run_case(svc, c):
    """跑一个用例并返回**已转成 Python 对象**的载荷。

    `svc.call` 返回的是解码后的原始 `(tag, content)` 树，不是 dict——
    直接 `.get()` 会 AttributeError。`epi.to_py` 负责把序偶表转成 dict、
    把流转成字符串，比对逻辑才能写得像人话。
    """
    import epi
    p = {
        'name': c['name'],
        'stem': c['stem'],
        'rounds': c['rounds'],
        'stopOnExpect': int(c.get('stopOnExpect', 1)),
        'args': c['args'],
        'expect': c['expect'],
    }
    if c.get('stubs'):
        p['stubs'] = c['stubs']
    if c.get('expectStubs'):
        p['expectStubs'] = c['expectStubs']
    ok, pay = svc.call('sandbox.dbg.case', p, timeout=600, quiet=True)
    try:
        return ok, epi.to_py(pay)
    except Exception:
        return ok, {}


def report(case, ok, pay):
    title = case.get('label') or case['name']
    if not ok:
        log('  FAIL %-32s 调用失败: %s' % (title, str(pay)[:200]))
        return 1
    passed = pay.get('passed', 0)
    failed = pay.get('failed', 0)
    spassed = pay.get('stubPassed', 0)
    sfailed = pay.get('stubFailed', 0)
    fin = pay.get('finished')
    log('  %-32s passed=%s failed=%s stubPassed=%s stubFailed=%s rounds=%s finished=%s'
        % (title, passed, failed, spassed, sfailed, pay.get('rounds'), fin))
    bad = 0
    for r in (pay.get('reports') or []):
        mark = 'ok  ' if r.get('ok') else 'FAIL'
        if not r.get('ok'):
            bad += 1
        log('      [%s] %-24s expect=%-6s got=%-6s present=%s'
            % (mark, r.get('name'), r.get('expect'), r.get('got'),
               r.get('present')))
    for sr in (pay.get('stubReports') or []):
        mark = 'stub' if sr.get('ok') else 'FAIL'
        if not sr.get('ok'):
            bad += 1
        log('      [%s] %-24s minCalls=%-4s calls=%-4s lib=%s'
            % (mark, sr.get('name'), sr.get('expectMinCalls'),
               sr.get('calls'), sr.get('domainLib') or '-'))
    return 1 if (failed or sfailed or bad) else 0


CLI_STEM = ''
CLI_ROUNDS = 4


def stop_daemon(proc, svc):
    if proc is None:
        return
    try:
        svc.call('service.shutdown', {}, timeout=6, quiet=True)
    except Exception:
        pass
    time.sleep(0.5)
    if proc.poll() is None:
        try:
            proc.terminate()
            proc.wait(timeout=4)
        except Exception:
            try:
                proc.kill()
            except Exception:
                pass
    for sub in ('requests', 'responses'):
        d = os.path.join(EXCHANGE, sub)
        if os.path.isdir(d):
            for n in os.listdir(d):
                try:
                    os.remove(os.path.join(d, n))
                except OSError:
                    pass
    own = os.path.join(EXCHANGE, 'owner.txt')
    if os.path.exists(own):
        try:
            os.remove(own)
        except OSError:
            pass


def main():
    global CLI_STEM, CLI_ROUNDS
    ap = argparse.ArgumentParser()
    ap.add_argument('--case', default=None, help='用例表 JSON')
    ap.add_argument('--stem', default=None, help='单例：被测方案名')
    ap.add_argument('--arg', action='append', default=[], help='name=value')
    ap.add_argument('--expect', action='append', default=[], help='name=value')
    ap.add_argument('--stub', action='append', default=[], help='ChildKey=ReplacementStem')
    ap.add_argument('--expect-stub', action='append', default=[], help='ChildKey')
    ap.add_argument('--rounds', type=int, default=6)
    ap.add_argument('--only', default=None,
                    help='按逗号分隔的 id/name/stem/owner 过滤子集')
    ap.add_argument('--batch-size', type=int, default=6,
                    help='每 N 个用例自动重启沙盒 daemon，消除跨代捕获链 BCR 争用（0=不重启）')
    ap.add_argument('--reset', action='store_true', help='重铺沙盒')
    ap.add_argument('--keep', action='store_true', help='跑完不杀 daemon')
    a = ap.parse_args()

    CLI_STEM = a.stem or ''
    CLI_ROUNDS = a.rounds
    if not a.case and not a.stem:
        ap.error('至少给 --case 或 --stem')

    cases = load_cases(a.case, a.arg, a.expect, a.stub, a.expect_stub)
    if a.only:
        flt = {x.strip() for x in a.only.split(',') if x.strip()}
        cases = [c for c in cases if (
            c.get('id') in flt or c.get('name') in flt or
            c.get('stem') in flt or c.get('kb') in flt or c.get('owner') in flt
        )]
    log('== 布置沙盒 %s ==' % SANDBOX)
    stage(reset=a.reset)
    log('== 启动沙盒内核（--sandbox，无窗口、无 web）==')
    proc, svc = start_daemon()
    log('  daemon pid=%d' % proc.pid)

    log('== 跑 %d 个用例 ==' % len(cases))
    bad = 0
    need_recycle = False
    try:
        for idx, c in enumerate(cases):
            if idx > 0 and (need_recycle or (a.batch_size > 0 and (idx % a.batch_size) == 0)):
                stop_daemon(proc, svc)
                proc, svc = start_daemon()
                need_recycle = False
                log('  [batch-recycle] daemon pid=%d (%d/%d)' % (proc.pid, idx, len(cases)))
            t0 = time.time()
            ok, pay = run_case(svc, c)
            dt = time.time() - t0
            lbl = '%s[%s]' % (c['name'], c['stem']) if c['stem'] != c['name'] else c['name']
            log('-- %s (%.1fs)' % (lbl, dt))
            bad += report(c, ok, pay)
            if c.get('stem') == 'UiAppRun' and not pay.get('finished'):
                need_recycle = True
    finally:
        if not a.keep:
            stop_daemon(proc, svc)
    log('')
    log('RESULT: %s (%d/%d 用例通过)'
        % ('PASS' if bad == 0 else 'FAIL', len(cases) - bad, len(cases)))
    return 0 if bad == 0 else 1


if __name__ == '__main__':
    sys.exit(main())