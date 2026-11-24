# -*- coding: utf-8 -*-
"""对照测量：投递一条深链，逐轮记录 step 耗时与 [STEPT]/[SCAN] 指纹。

用法：
  python -X utf8 tools/step_bench.py --steps 20
  python -X utf8 tools/step_bench.py --steps 20 --section 5        # 只跑第 5 段

口径：每段先 inspire + post，然后连步 N 次，输出
  step / round / chains / nodes / 本步耗时(ms)
并从沙盒日志抽出 [STEPT] 与 [SCAN] 行做汇总。
"""
import argparse
import json
import os
import re
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PORT = 3789
PLUG = 'http://127.0.0.1:%d/api/v1/plugins/sandbox/command' % PORT
SB_LOG = os.path.join(ROOT, '前端网页', 'app', 'data', 'sandbox', 'dbg',
                      'x64', 'Release', 'daemon_err.log')
KEY = 'ParadigmSyllogismCaseView'


def call(command, args, timeout=240):
    body = json.dumps({'command': command, 'args': args})
    p = subprocess.run(['curl', '-s', '--noproxy', '*', '-X', 'POST', PLUG,
                        '-H', 'Content-Type: application/json', '-d', body],
                       capture_output=True, timeout=timeout)
    try:
        return json.loads(p.stdout.decode('utf-8', 'replace'))
    except Exception:
        return {'ok': False, 'error': 'decode: %r' % p.stdout[:200]}


LOG_MARK = {'off': 0}


def log_mark():
    """记录日志当前偏移：后面只读新增部分，避免把上一段/上一版的指纹当成本次结果。"""
    try:
        LOG_MARK['off'] = os.path.getsize(SB_LOG)
    except OSError:
        LOG_MARK['off'] = 0


def log_since(pattern, n=8):
    try:
        with open(SB_LOG, 'rb') as f:
            f.seek(LOG_MARK['off'])
            buf = f.read().decode('utf-8', 'replace')
    except OSError:
        return []
    hits = [ln for ln in buf.split('\n') if re.search(pattern, ln)]
    return hits[-n:]


def kill_sandbox_daemons():
    """清掉挂在沙盒交换目录上的 daemon。

    必须走 WMI Terminate：内核态阻塞的进程用 taskkill /F 会"返回成功却杀不掉"，
    于是下一次 spawn 立刻被 [INST] another daemon already owns 挡回来。
    """
    ps = ("Get-CimInstance Win32_Process -Filter \"Name='Service_Base.exe'\" | "
          "ForEach-Object { if ($_.CommandLine -match 'sandbox') { "
          "Invoke-CimMethod -InputObject $_ -MethodName Terminate | Out-Null } }")
    subprocess.run(['powershell', '-NoProfile', '-Command', ps],
                   capture_output=True, timeout=120)
    time.sleep(3)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--steps', type=int, default=20)
    ap.add_argument('--section', type=int, default=0)
    ap.add_argument('--key', default=KEY)
    a = ap.parse_args()

    sec = 0 if a.section == 0 else a.section
    print('=== section %d ===' % sec)
    kill_sandbox_daemons()
    r = call('reset', {'id': 'dbg'})
    print('reset:', r.get('ok'), r.get('error') or '')
    r = call('start', {'id': 'dbg'})
    print('start:', r.get('ok'), r.get('error') or '')
    time.sleep(40)
    log_mark()
    r = call('inspireStart', {'id': 'dbg'})
    print('inspire:', r.get('ok'), (r.get('data') or {}).get('payload'), r.get('error') or '')
    r = call('taskPost', {'id': 'dbg', 'name': a.key})
    print('post:', r.get('ok'), (r.get('data') or {}).get('payload'), r.get('error') or '')

    total = 0.0
    for i in range(a.steps):
        t0 = time.time()
        r = call('step', {'id': 'dbg'})
        dt = (time.time() - t0) * 1000.0
        total += dt
        if not r.get('ok'):
            print('step%d FAIL %s' % (i + 1, r.get('error')))
            break
        p = (r.get('data') or {}).get('payload') or {}
        q = p.get('qflow') or {}
        chs = q.get('chains') or []
        nodes = sum(len(c.get('nodes') or []) for c in chs)
        print('step%-3d round=%-4s chains=%-3d nodes=%-4d %6.0fms'
              % (i + 1, p.get('round'), len(chs), nodes, dt))
        if p.get('finished'):
            print('finished at step %d' % (i + 1))
            break
    print('平均 %.0fms/步，合计 %.1fs' % (total / max(1, a.steps), total / 1000.0))

    st = log_since(r'\[STEPT\]', 8)
    sc = log_since(r'\[SCAN\]', 8)
    if st:
        print('--- [STEPT] ---')
        for ln in st:
            print(' ', ln.strip())
    if sc:
        print('--- [SCAN] ---')
        for ln in sc:
            print(' ', ln.strip())
    return 0


if __name__ == '__main__':
    sys.exit(main())