# -*- coding: utf-8 -*-
"""Read only the NEW bytes appended to a kernel log, from a saved offset.

Why this exists: `daemon_err.log` is appended to while three kernels run, and
its mtime is NOT reliable on this filesystem - a grow of several KB can leave
mtime unchanged. Using mtime to decide "did this run log anything" therefore
produces false negatives, which is how several wrong conclusions were drawn.

Usage:
  python -X utf8 tools/kb_log_tail.py --file <log> --mark <bytes> [--grep PDLS]
  python -X utf8 tools/kb_log_tail.py --file <log> --size      # just print size
"""
import argparse
import os
import sys


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--file', required=True)
    ap.add_argument('--mark', type=int, default=0)
    ap.add_argument('--size', action='store_true')
    ap.add_argument('--grep', default=None)
    ap.add_argument('--tail', type=int, default=40)
    a = ap.parse_args()

    sz = os.path.getsize(a.file)
    if a.size:
        print(sz)
        return 0
    if sz < a.mark:
        print('(file shrank: %d -> %d - kernel restarted with a fresh log)' % (a.mark, sz))
        return 0
    with open(a.file, 'rb') as f:
        f.seek(a.mark)
        data = f.read()
    txt = data.decode('utf-8', 'replace')
    lines = txt.split('\n')
    if a.grep:
        lines = [l for l in lines if a.grep in l]
    lines = [l for l in lines if l.strip()]
    for l in lines[-a.tail:]:
        print(l)
    print('--- new bytes: %d, matched lines: %d' % (len(data), len(lines)))
    return 0


if __name__ == '__main__':
    sys.exit(main())