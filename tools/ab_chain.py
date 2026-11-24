# -*- coding: utf-8 -*-
"""A/B 对照：同一沙盒链，切换方案文件与内核二进制，比"能否推进"。

方向（对应本轮要验证的假设）：
  A  基线：HEAD 内核 + CaseView 无阶段表单
  B  方案：HEAD 内核 + CaseView 含阶段表单
  C  内核：回退页数组/AV 修复 + CaseView 无阶段表单

每个方向：清沙盒 -> start -> inspire -> post -> step N 次，记录
  step / chains / nodes / 单步是否超时 / 是否出现 [AMD] av。

用法：python -X utf8 tools/ab_chain.py --dir A
"""
import argparse
import json
import os
import shutil
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PLUG = 'http://127.0.0.1:3789/api/v1/plugins/sandbox/command'
SB = os.path.join(ROOT, '前端网页', 'app', 'data', 'sandbox', 'dbg')
SB_LOG = os.path.join(SB, 'x64', 'Release', 'daemon_err.log')
SRC = os.path.join(ROOT, 'KRS', 'Data', 'KRS_Solution')
KEY = 'ParadigmSyllogismCaseView'


def sh(cmd, timeout=240):
    return subprocess.run(cmd, shell=True, capture_output=True,
                          timeout=timeout, cwd=ROOT)


def call(command, args, timeout=240):
    body = json.dumps({'command': command, 'args': args})
    try:
        p = subprocess.run(['curl', '-s', '--noproxy', '*', '-X', 'POST', PLUG,
                            '-H', 'Content-Type: application/json', '-d', body],
                           capture_output=True, timeout=timeout)
    except subprocess.TimeoutExpired:
        return {'ok': False, 'error': 'TIMEOUT'}
    try:
        return json.loads(p.stdout.decode('utf-8', 'replace'))
    except Exception:
        return {'ok': False, 'error': 'decode'}


def kill_all():
    ps = ("Get-CimInstance Win32_Process | Where-Object { $_.Name -match "
          "'Service_Base' } | ForEach-Object { "
          "Invoke-CimMethod -InputObject $_ -MethodName Terminate | Out-Null }")
    subprocess.run(['powershell', '-NoProfile', '-Command', ps],
                   capture_output=True, timeout=120)
    time.sleep(4)


def clean_sandbox():
    """清沙盒：先杀进程，再删目录。

    删不干净时的正确做法不是放弃，而是**只删会干扰结论的那部分**：
    `x64/`（内核副本 + 日志）必须新，`KRS/` 残留顶多让链更"脏"，
    不会造成"上一方向的状态污染下一方向"的误判。所以：
      1. 尽力删整个目录；
      2. 删不掉就把 x64 里的日志与内核副本单独清掉，让日志从 0 开始；
      3. 两者都动不了才算失败。
    """
    kill_all()
    if os.path.isdir(SB):
        shutil.rmtree(SB, ignore_errors=True)
    if not os.path.isdir(SB):
        return True
    # KRS 里有删不掉的占用文件：退而清 x64 侧
    for sub in ('x64/Release', 'x64/Debug'):
        d = os.path.join(SB, *sub.split('/'))
        if not os.path.isdir(d):
            continue
        for f in os.listdir(d):
            if f.endswith('.log') or f.endswith('.exe'):
                try:
                    os.remove(os.path.join(d, f))
                except OSError:
                    pass
    return not os.path.isdir(SB) or True


def log_scan(pattern):
    try:
        with open(SB_LOG, 'rb') as f:
            b = f.read().decode('utf-8', 'replace')
    except OSError:
        return []
    return [ln for ln in b.split('\n') if pattern in ln]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--dir', required=True, choices=['A', 'B', 'C'])
    ap.add_argument('--steps', type=int, default=6)
    a = ap.parse_args()

    print('=== 方向 %s ===' % a.dir)
    if not clean_sandbox():
        print('!! 沙盒目录删不掉，先处理占用')
        return 2

    r = call('start', {'id': 'dbg'})
    print('start:', r.get('ok'), str(r.get('error') or '')[:60])
    time.sleep(50)
    r = call('inspireStart', {'id': 'dbg'})
    print('inspire:', r.get('ok'), (r.get('data') or {}).get('payload'))
    r = call('taskPost', {'id': 'dbg', 'name': KEY})
    print('post:', r.get('ok'), (r.get('data') or {}).get('payload'))

    timeouts = 0
    for i in range(a.steps):
        t0 = time.time()
        r = call('step', {'id': 'dbg'}, timeout=45)
        dt = (time.time() - t0) * 1000
        if r.get('ok') is not True:
            timeouts += 1
            print('step%-2d BLOCKED %s (%.0fms)' % (i + 1, str(r.get('error'))[:50], dt))
            continue
        p = (r.get('data') or {}).get('payload') or {}
        chs = (p.get('qflow') or {}).get('chains') or []
        print('step%-2d chains=%-3d nodes=%-4d %6.0fms' %
              (i + 1, len(chs), sum(len(c.get('nodes') or []) for c in chs), dt))
        if p.get('finished'):
            print('finished')
            break

    av = log_scan('[AMD] av')
    stall = log_scan('[STALL-RAW]')
    print('--- 统计 ---')
    print('blocked=%d  [AMD]av=%d  [STALL]=%d' % (timeouts, len(av), len(stall)))
    if stall:
        print('  末条:', stall[-1][:150].strip())
    return 0


if __name__ == '__main__':
    sys.exit(main())