# -*- coding: utf-8 -*-
"""Compile one or more solution scripts through the running kernel."""
import json
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOL = os.path.join(ROOT, 'KRS', 'Data', 'KRS_Solution')


def compile_one(name, timeout=180):
    params = {
        'name': name,
        'lan': os.path.join(SOL, name + '.lan'),
        'pi': os.path.join(SOL, name + '.pi'),
    }
    p = subprocess.run([sys.executable, '-X', 'utf8', os.path.join(ROOT, 'tools', 'svc.py'),
                        'ws.sol.compile', json.dumps(params)],
                       capture_output=True, text=True, timeout=timeout)
    out = (p.stdout or '') + (p.stderr or '')
    return out.strip()


def main():
    names = sys.argv[1:]
    bad = 0
    for n in names:
        out = compile_one(n)
        ok = ('"firstNodes"' in out and '"firstNodes": 0' not in out) or '"ok": true' in out.lower()
        flag = 'OK ' if ('firstNodes": 0' not in out) else 'FAIL'
        if flag == 'FAIL':
            bad += 1
        print('%s %s\n%s\n' % (flag, n, out[:600]))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())