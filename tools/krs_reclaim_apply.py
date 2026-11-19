# -*- coding: utf-8 -*-
"""执行回收：把清单里的旧版本归档对象移出库目录（不直接删除）。

先移到仓库外的回收目录，确认 daemon 正常工作后再由人工清空。
"""
import json
import os
import shutil
import sys

sys.stdout.reconfigure(encoding='utf-8', errors='replace')

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LIB = os.path.join(ROOT, 'KRS', 'ImGuiCore_KRS')
TRASH = os.path.join(os.environ.get('TEMP', ROOT), 'krs_reclaim_trash')

cand = json.load(open(os.path.join(ROOT, 'tools', '_reclaim_candidates.json'), encoding='utf-8'))
total = sum(len(c['drop']) for c in cand)
print('[RECLAIM] 待回收 %d 个对象' % total)

if '--apply' not in sys.argv:
    print('[RECLAIM] 这是预演（dry-run）。加 --apply 才真正移动文件。')
    sys.exit(0)

os.makedirs(TRASH, exist_ok=True)
moved = 0
missing = 0
for c in cand:
    for si in c['drop']:
        src = os.path.join(LIB, '%d.txt' % si)
        if not os.path.exists(src):
            missing += 1
            continue
        shutil.move(src, os.path.join(TRASH, '%d.txt' % si))
        moved += 1
print('[RECLAIM] 已移动 %d 个到 %s（缺失 %d）' % (moved, TRASH, missing))
print('[RECLAIM] 确认无误后可手工删除该目录')