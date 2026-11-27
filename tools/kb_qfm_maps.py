# -*- coding: utf-8 -*-
"""Group [HEADSX] lines by map identity and print the end/head range per map.

The two live QFMs print with different QFM_Order KeySpace, so grouping by
that pointer answers "how many maps are there, and what does each one hold"
without guessing.
"""
import collections
import re
import sys

p = sys.argv[1] if len(sys.argv) > 1 else None
win = int(sys.argv[2]) if len(sys.argv) > 2 else 600000

with open(p, 'rb') as f:
    f.seek(0, 2)
    sz = f.tell()
    f.seek(max(0, sz - win))
    data = f.read()
txt = data.decode('utf-8', 'replace')

pat = re.compile(r'HEADSX\] ks=(\S+) trF=(\d+) trE=(\d+) unF=(\d+) unE=(\d+) end=(\d+)')
groups = collections.defaultdict(list)
for line in txt.split('\n'):
    m = pat.search(line)
    if m:
        groups[m.group(1)].append(tuple(int(m.group(i)) for i in range(2, 7)))

print('maps: %d' % len(groups))
for ks, rows in groups.items():
    ends = sorted(set(r[4] for r in rows))
    trf = sorted(set(r[0] for r in rows))
    tre = sorted(set(r[1] for r in rows))
    print('ks=%s samples=%d end=%s trF=%s trE=%s'
          % (ks, len(rows), ends, trf[:6], tre[:6]))