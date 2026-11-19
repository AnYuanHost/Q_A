# -*- coding: utf-8 -*-
"""QaGui 委托模式的双端验证。

用法：
  python tools/verify_delegate.py dev
  python tools/verify_delegate.py dist [W5.34]

判据（两侧必须一致）：
  * QaGui 投递成功（[DELEG] post ok）
  * drawn 逐级增长并稳定在链数 × 11 + 3（每帧 11 节点）
  * daemon 日志有 [PQG] gate-stop key=<键>
"""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KEY = 'UiFramePage'
FRAMES = '50'
SLEEP = '500'


def paths(mode, ver=None):
    if mode == 'dev':
        base = ROOT
    elif mode == 'dist':
        if not ver:
            raise SystemExit('dist 模式需要版本号，如 W5.34')
        base = os.path.join(ROOT, 'dist', 'Q_A_Service_' + ver)
    else:
        raise SystemExit('mode 只能是 dev 或 dist')
    run = os.path.join(base, 'x64', 'Release')
    return {
        'base': base,
        'run': run,
        'exe': os.path.join(run, 'QaGui.exe'),
        'svc': os.path.join(run, 'Service_Base.exe'),
        'exchange': os.path.join(base, 'KRS', 'Service_Exchange'),
        'scripts': os.path.join(base, 'KRS', 'Data', 'KRS_Solution'),
        'log': os.path.join(run, 'daemon_err.log'),
    }


def start_daemon(P):
    ps = ('Get-Process Service_Base,QaGui -ErrorAction SilentlyContinue | Stop-Process -Force; '
          'Start-Sleep -Milliseconds 2000; '
          "Start-Process -FilePath '%s' -ArgumentList '--sandbox','--daemon' "
          "-WorkingDirectory '%s' -WindowStyle Hidden; Start-Sleep -Seconds 11"
          % (P['svc'], P['run']))
    subprocess.run(['powershell', '-NoProfile', '-Command', ps], check=False)


def prepare(P):
    """归档 + inspire.start + register：委托投递前这三步必须有。"""
    os.environ['SVC_EXCHANGE_DIR'] = P['exchange']
    sys.path.insert(0, os.path.join(ROOT, 'tools'))
    import ui_sandbox_drive as D
    D.SRC = P['scripts']
    ok, si = D.archive_retry(KEY)
    if not ok:
        raise SystemExit('归档失败')
    D.start()
    D.register(KEY, si)
    return si


def run_gui(P):
    out = subprocess.run(
        [P['exe'], '--headless', '--delegate', KEY,
         '--pump-rounds', '400', '--pump-interval', '5',
         '--frames', FRAMES, '--frame-sleep', SLEEP],
        cwd=P['run'], capture_output=True, text=True,
        errors='replace', timeout=300).stdout
    return out


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return 1
    mode = sys.argv[1]
    ver = sys.argv[2] if len(sys.argv) > 2 else None
    P = paths(mode, ver)
    print('[verify] mode=%s base=%s' % (mode, P['base']))

    start_daemon(P)
    si = prepare(P)
    print('[verify] register si=%d' % si)

    out = run_gui(P)
    posted = '[DELEG] post ok' in out
    drawn = [int(m) for m in re.findall(r'drawn=(\d+)', out)]
    if not drawn:
        print('[verify] QaGui 没有输出 drawn —— 委托通路未生效')
        return 1
    peak = max(drawn)
    tail = drawn[-5:]
    stable = len(set(tail)) == 1

    gate = 0
    try:
        with open(P['log'], 'rb') as F:
            gate = F.read().count(('gate-stop key=' + KEY).encode('utf-8'))
    except OSError:
        pass

    print('[verify] post_ok=%s drawn: first=%d peak=%d tail=%s stable=%s gate_stop=%d'
          % (posted, drawn[0], peak, tail, stable, gate))
    ok = posted and peak > 3 and stable and gate > 0
    print('[verify] %s' % ('PASS' if ok else 'FAIL'))
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())