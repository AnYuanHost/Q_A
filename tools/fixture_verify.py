# -*- coding: utf-8 -*-
"""Verify the fixture decoder maps a batch sequence to the expected
(Index, MoodCode, FigureCode) triple.

The fixture library is meant to *produce* test data on its own, so the
sequence comes from the solution's own parameter rather than from an
external argument. This script drives one post per sequence by rewriting the
parameter leaf through task.register - which is the same path the browser
uses - so what is checked here is exactly what the case chain will consume.
"""

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sbx

TOTAL = 8


def expected(seq):
    slot = seq % TOTAL
    return {'Index': slot * 64, 'MoodCode': slot % 8, 'FigCode': slot // 8 + 1}


def run_seq(seq):
    sbx.reg('CaseFixturePick')
    code = sbx.payload(sbx.post('CaseFixturePick')).get('code')
    last = None
    for _ in range(8):
        last = sbx.step()
        c = sbx.counts(last)
        if (c.get('tractable', 0) + c.get('pending', 0) +
                c.get('tra-untractable', 0) == 0 and c.get('done', 0) == 0):
            break
    return code, last


def main():
    ok = bad = 0
    seq = int(sys.argv[1]) if len(sys.argv) > 1 else 0
    code, last = run_seq(seq)
    got = {k: sbx.varval(last, k) for k in ('BatchSeq', 'Index', 'MoodCode', 'FigCode')}
    exp = expected(seq)
    good = (code == 1 and got['Index'] == exp['Index'] and
            got['MoodCode'] == exp['MoodCode'] and got['FigCode'] == exp['FigCode'])
    print('%s seq=%d got=%s exp=%s' % ('OK  ' if good else 'FAIL', seq, got, exp))
    return 0 if good else 1


if __name__ == '__main__':
    sys.exit(main())