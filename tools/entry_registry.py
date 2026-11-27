# -*- coding: utf-8 -*-
"""Maintain the sandbox inspire-entry registry.

The registry is a tab-separated `stem<TAB>target<TAB>allow` list that the
kernel loads exactly once per process (lazily, cached forever). Two
consequences drive this tool:

  1. Appending with `printf >>` welds the new row onto the previous one when
     the file's last line has no trailing newline - the result makes BOTH
     entries unreadable and only shows up later as "post rejected" (code 6)
     with no other symptom. So the whole file is always rewritten here.
  2. The kernel caches the table, so after a change the sandbox must be
     restarted before the new entry can be posted.

Usage:
  python -X utf8 tools/entry_registry.py                 # rewrite canonical list
  python -X utf8 tools/entry_registry.py NewStem [More]  # also ensure these rows
"""

import io
import os
import shutil
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MAIN = os.path.join(ROOT, 'KRS', 'Workshop_KRS', 'inspire_entries.txt')
SBOX = os.path.join(ROOT, '前端网页', 'app', 'data', 'sandbox')

HEADER = ['# 系统调试启发任务入口（由 KB 对象生成，勿手改）',
          '# stem\ttarget\tallow']

# Canonical entries. Keeping them here rather than scraping the possibly
# already-welded file is what makes the rewrite able to heal corruption.
BASE = [
    ('CalculatorStart', 'CalculatorStart'),
    ('ParadigmSyllogismCaseViewSource', 'ParadigmSyllogismCaseView'),
    ('CaseFixtureInit', 'CaseFixtureInit'),
    ('CaseFixturePick', 'CaseFixturePick'),
    ('CaseFixtureCase', 'CaseFixtureCase'),
    ('KBOpCaseFetch', 'KBOpCaseFetch'),
    ('ParadigmCaseField', 'ParadigmCaseField'),
    # 内核/方案语言的最小验证探针：`--extra` 方式登记会被下一次重写冲掉，
    # 而探针本身是回归判据的一部分，必须常驻。
    ('ContextMaintainSelfTest', 'ContextMaintainSelfTest'),
    ('ContextMaintainSelfTestSource', 'ContextMaintainSelfTest'),
    ('ContextMaintainEnsure', 'ContextMaintainEnsure'),
    ('ContextMaintainPut', 'ContextMaintainPut'),
    ('ContextMaintainGet', 'ContextMaintainGet'),
    ('ContextMaintainLogout', 'ContextMaintainLogout'),
]


def rows(extra=()):
    out = []
    seen = set()
    for stem, target in list(BASE) + [(e, e) for e in extra]:
        if stem in seen:
            continue
        seen.add(stem)
        out.append('%s\t%s\t1' % (stem, target))
    return out


def write(path, lines):
    io.open(path, 'w', encoding='utf-8', newline='\n').write(
        '\n'.join(HEADER + lines) + '\n')


def main():
    lines = rows(sys.argv[1:])
    write(MAIN, lines)
    print('main: %d entries' % len(lines))
    for sid in sorted(os.listdir(SBOX)):
        d = os.path.join(SBOX, sid, 'KRS', 'Workshop_KRS')
        if os.path.isdir(d):
            shutil.copy2(MAIN, os.path.join(d, 'inspire_entries.txt'))
            print('sandbox %s: synced' % sid)
    return 0


if __name__ == '__main__':
    sys.exit(main())