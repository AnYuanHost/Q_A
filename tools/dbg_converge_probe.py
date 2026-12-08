# -*- coding: utf-8 -*-
"""收敛探针：起一个私有沙盒，投一条任务，逐轮 step 并计时。

## 为什么单独写这个

`sandbox.dbg.case` 把布防/登记/投递/泵进/比对压在一次交换里，跑到超时
只能看到"整次调用慢"，看不出**哪一轮**慢、慢在哪个相位。收敛问题必须
按轮量化：每轮耗时、`finished`/`inflight` 的变化、以及泵内面包屑
（`[STPF] exit crumb=N(name)`）落在哪一档。

## 它怎么判

- 单轮耗时超过 `--slow` 阈值就单独标出来（默认 10s）；
- 每轮打印 `finished` / `inflight` / 本轮新增的节点状态计数变化；
- 结束后统计：总共几轮、最慢一轮、有多少轮"什么都没变"（空转）。

空转轮是收敛失败的核心证据：引擎在转，但没有任何节点状态推进。

## 用法

    python -X utf8 tools/dbg_converge_probe.py --stem ParadigmArithStep \\
        --arg OperandA=3 --arg OperandB=4 --rounds 8
"""
import argparse
import json
import os
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)

SANDBOX = os.path.join(ROOT, '_dbgcase')
EXCHANGE = os.path.join(SANDBOX, 'KRS', 'Service_Exchange')
KRS_SKIP = {'Service_Exchange', 'Service_Exchange_Test'}


def log(m):
    print(m, flush=True)


def find_exe():
    for rel in (('x64', 'Release', 'Service_Base.exe'),
                ('Service_Base', 'x64', 'Release', 'Service_Base.exe')):
        p = os.path.join(ROOT, *rel)
        if os.path.exists(p):
            return p
    raise SystemExit('找不到 Service_Base.exe')


def find_dll_dir():
    for rel in (('x64', 'Debug'), ('x64', 'Release')):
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
    import shutil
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
    import shutil
    exe, dlls = find_exe(), find_dll_dir()
    out = os.path.join(SANDBOX, 'x64', 'Release', 'Service_Base.exe')
    os.makedirs(os.path.dirname(out), exist_ok=True)
    if reset or not _same_file(exe, out):
        shutil.copy2(exe, out)
        log('  exe -> %s' % out)
    _sync_flat_dir(dlls, os.path.dirname(out), exts=('.dll',))
    src_krs, dst_krs = os.path.join(ROOT, 'KRS'), os.path.join(SANDBOX, 'KRS')
    os.makedirs(dst_krs, exist_ok=True)
    if reset or not os.path.isdir(os.path.join(dst_krs, 'Service_KRS')):
        n = 0
        for name in os.listdir(src_krs):
            if name in KRS_SKIP:
                continue
            s, d = os.path.join(src_krs, name), os.path.join(dst_krs, name)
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
        if nsol:
            log('  KRS_Solution: 增量同步 %d 个脚本' % nsol)
    for sub in ('requests', 'responses'):
        os.makedirs(os.path.join(EXCHANGE, sub), exist_ok=True)
    own = os.path.join(EXCHANGE, 'owner.txt')
    if os.path.exists(own):
        try:
            os.remove(own)
        except OSError:
            pass
    return out


def start_daemon(diag=False):
    exe = os.path.join(SANDBOX, 'x64', 'Release', 'Service_Base.exe')
    logf = open(os.path.join(SANDBOX, 'probe.out'), 'wb')
    # --diag 时打开 QA_DIAG=1（逐项诊断）；默认关闭以反映真实运行耗时与收敛速度。
    env = dict(os.environ)
    if diag:
        env['QA_DIAG'] = '1'
    p = subprocess.Popen([exe, '--daemon', '--sandbox'],
                         cwd=os.path.dirname(exe), stdout=logf,
                         stderr=subprocess.STDOUT, env=env)
    os.environ['SVC_EXCHANGE_DIR'] = EXCHANGE
    import svc
    svc.REQD = os.path.join(EXCHANGE, 'requests')
    svc.RSPD = os.path.join(EXCHANGE, 'responses')
    for _ in range(90):
        time.sleep(1)
        try:
            if svc.call('service.ping', {}, timeout=5, quiet=True)[0]:
                return p, svc
        except Exception:
            pass
    p.terminate()
    raise SystemExit('沙盒内核未应答')


def snap_of(pay):
    """从 step 载荷抽 {finished, inflight, counts, nodeIds}。"""
    import epi
    d = epi.to_py(pay) if not isinstance(pay, dict) else pay
    if not isinstance(d, dict):
        return {}
    out = {'finished': d.get('finished'), 'inflight': d.get('inflight'),
           'step': d.get('step')}
    flow = d.get('flow') or {}
    counts = {}
    ids = []
    if isinstance(flow, dict):
        for c in (flow.get('counts') or []):
            if isinstance(c, dict) and c.get('count'):
                counts[c.get('state')] = c.get('count')
        for n in (flow.get('nodes') or []):
            if isinstance(n, dict):
                ids.append((n.get('id'), n.get('state')))
    out['counts'] = counts
    out['nodes'] = ids
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--stem', required=True)
    ap.add_argument('--arg', action='append', default=[])
    ap.add_argument('--rounds', type=int, default=8)
    ap.add_argument('--slow', type=float, default=10.0, help='单轮慢阈值（秒）')
    ap.add_argument('--reset', action='store_true')
    ap.add_argument('--diag', action='store_true', help='打开 QA_DIAG=1 逐项诊断日志')
    a = ap.parse_args()

    args = {}
    for kv in a.arg:
        k, _, v = kv.partition('=')
        args[k] = int(v, 0)

    log('== 布置沙盒 ==')
    stage(reset=a.reset)
    log('== 启动 daemon（--sandbox）==')
    p, svc = start_daemon(diag=a.diag)
    log('  pid=%d' % p.pid)
    try:
        r = svc.call('sandbox.dbg.case', {
            'name': a.stem, 'stem': a.stem, 'rounds': 0,
            'args': args, 'expect': {}}, timeout=200, quiet=True)
        log('布防+登记+投递 ok=%s' % r[0])
        prev = None
        slow = 0
        idle = 0
        worst = (0.0, -1)
        for i in range(a.rounds):
            t0 = time.time()
            ok, pay = svc.call('sandbox.step', {}, timeout=180, quiet=True)
            dt = time.time() - t0
            s = snap_of(pay) if ok else {}
            if dt > a.slow:
                slow += 1
                log('  !! round %d  %.1fs（超过 %.0fs 阈值）' % (i, dt, a.slow))
            if dt > worst[0]:
                worst = (dt, i)
            cur = s.get('counts') or {}
            changed = (prev is None) or (cur != prev)
            if not changed:
                idle += 1
            log('  round %-2d %6.1fs finished=%-5s inflight=%-3s %s%s'
                % (i, dt, s.get('finished'), s.get('inflight'),
                   ','.join('%s=%s' % (k, v) for k, v in sorted(cur.items())),
                   '' if changed else '   <== 无变化'))
            prev = cur
            if s.get('finished'):
                log('  已收敛，提前结束')
                break
        log('')
        log('轮数=%d 慢轮=%d 空转轮=%d 最慢=%.1fs(round %d)'
            % (a.rounds, slow, idle, worst[0], worst[1]))
    finally:
        try:
            svc.call('service.shutdown', {}, timeout=10, quiet=True)
        except Exception:
            pass
        time.sleep(1)
        if p.poll() is None:
            p.terminate()
    return 0


if __name__ == '__main__':
    sys.exit(main())