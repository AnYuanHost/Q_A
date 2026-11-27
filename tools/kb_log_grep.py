# -*- coding: utf-8 -*-
"""Report whether a marker appears in the tail of a log, and dump the tail."""
import sys

p = sys.argv[1]
mark = sys.argv[2] if len(sys.argv) > 2 else None
n = int(sys.argv[3]) if len(sys.argv) > 3 else 25

with open(p, 'rb') as f:
    f.seek(0, 2)
    sz = f.tell()
    f.seek(max(0, sz - 400000))
    data = f.read()
txt = data.decode('utf-8', 'replace')

if mark:
    hits = [l for l in txt.split('\n') if mark in l]
    print('%s count in last 400KB: %d' % (mark, len(hits)))
    for l in hits[-min(n, 20):]:
        print('  ' + l[:220])

print('--- tail ---')
for l in [x for x in txt.split('\n') if x.strip()][-n:]:
    print(l[:220])