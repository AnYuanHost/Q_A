# -*- coding: utf-8 -*-
"""判据脚本：物化 SLM 与实际进入工厂的 SLM 是否同一份形状。

为什么需要：`[MAT] maps first=1 second=5`（直接从 .lan 编译）与
`[BBS] slm-size first=0 second=1`（工厂拿到的那份）不一致，是"投递后不展开"
的直接原因。两者之间隔着 路由表存取 -> EES 写入 -> 读取 -> 工厂绑定 四段，
每段都可能截断异构子树。本脚本只读日志，把这两个读数并排打出来。

用法：
  python -X utf8 tools/ctx_probe.py [--stem CaseFixtureInit] [--steps 6]
"""
import argparse
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LOG = os.path.join(ROOT, '前端网页', 'app', 'data', 'sandbox', 'dbg',
                   'x64', 'Release', 'daemon_err.log')


def read_mark():
    try:
        return os.path.getsize(LOG)
    except OSError:
        return 0


def tail_since(mark):
    with open(LOG, 'rb') as f:
        f.seek(mark)
        return f.read().decode('utf-8', 'replace')


def report(txt, stem):
    pats = {
        'materialized': r'\[MAT\] name=%s maps first=(\d+) second=(\d+)' % stem,
        'in-factory': r'\[BBS\] slm-size first=(\d+) second=(\d+)',
        'c2nd-end': r'\[C2ND\] end=(\d+)',
        'register': r'\[REG\] enter stem=%s' % stem,
    }
    out = {}
    for k, p in pats.items():
        out[k] = re.findall(p, txt)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--stem', default='CaseFixtureInit')
    ap.add_argument('--mark', type=int, default=None)
    a = ap.parse_args()
    mark = a.mark if a.mark is not None else read_mark()
    txt = tail_since(mark)
    r = report(txt, a.stem)
    print('stem=%s' % a.stem)
    print('  materialized : %s' % (r['materialized'][-3:] or 'none'))
    print('  in-factory   : %s' % (r['in-factory'][-3:] or 'none'))
    print('  c2nd-end     : %s' % (r['c2nd-end'][-6:] or 'none'))
    same = bool(r['materialized']) and bool(r['in-factory']) and \
        r['materialized'][-1] == r['in-factory'][-1]
    print('  VERDICT      : %s' % ('CONSISTENT' if same else 'MISMATCH'))
    return 0 if same else 1


if __name__ == '__main__':
    sys.exit(main())
