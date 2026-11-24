# -*- coding: utf-8 -*-
"""实时采集 [STEPT]/[SCAN]：每步之后增量读日志，输出作用域扫描规模。

用法：先 `export QA_SB_DIAG=1` 再 start-all，然后
  python -X utf8 tools/scan_probe.py --steps 20
"""
import argparse
import json
import os
import re
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PLUG = 'http://127.0.0.1:3789/api/v1/plugins/sandbox/command'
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
        return {'ok': False, 'error': 'decode'}


def kill_sandbox_daemons():
    ps = ("Get-CimInstance Win32_Process -Filter \"Name='Service_Base.exe'\" | "
          "ForEach-Object { if ($_.CommandLine -match 'sandbox') { "
          "Invoke-CimMethod -InputObject $_ -MethodName Terminate | Out-Null } }")
    subprocess.run(['powershell', '-NoProfile', '-Command', ps],
                   capture_output=True, timeout=120)
    time.sleep(3)


def new_lines(off):
    """读 off 之后的内容，返回 (行列表, 新偏移)。

    两个坑：①内核以无缓冲方式写，帧/字符串里可能夹着 \\n，按行切会切出伪行；
    ②文件会被截断/重建，旧偏移可能越界。所以用 f.tell() 取真实位置，
    并且只认以 '[' 开头的行（诊断指纹都是这种形状）。
    """
    try:
        with open(SB_LOG, 'rb') as f:
            f.seek(0, 2)
            size = f.tell()
            if off > size:
                off = 0
            f.seek(off)
            buf = f.read().decode('utf-8', 'replace')
            new = f.tell()
    except OSError:
        return [], off
    lines = [ln for ln in buf.split('\n') if ln.startswith('[')]
    return lines, new


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--steps', type=int, default=20)
    a = ap.parse_args()

    kill_sandbox_daemons()
    off = os.path.getsize(SB_LOG) if os.path.exists(SB_LOG) else 0
    print('reset:', (call('reset', {'id': 'dbg'}) or {}).get('ok'))
    print('start:', (call('start', {'id': 'dbg'}) or {}).get('ok'))
    time.sleep(40)
    off = os.path.getsize(SB_LOG) if os.path.exists(SB_LOG) else 0
    print('inspire:', (call('inspireStart', {'id': 'dbg'}) or {}).get('data'))
    print('post:', (call('taskPost', {'id': 'dbg', 'name': KEY}) or {}).get('data'))

    for i in range(a.steps):
        r = call('step', {'id': 'dbg'})
        lines, off = new_lines(off)
        scan = [ln for ln in lines if '[SCAN]' in ln]
        st = [ln for ln in lines if '[STEPT]' in ln]
        p = (r.get('data') or {}).get('payload') or {}
        q = p.get('qflow') or {}
        chs = q.get('chains') or []
        nodes = sum(len(c.get('nodes') or []) for c in chs)
        print('step%-3d nodes=%-4d chains=%-3d %s | %s'
              % (i + 1, nodes, len(chs),
                 scan[-1].strip() if scan else '-',
                 st[-1].strip() if st else '-'))
        if p.get('finished'):
            break
    return 0


if __name__ == '__main__':
    sys.exit(main())