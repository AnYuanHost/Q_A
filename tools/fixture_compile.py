# -*- coding: utf-8 -*-
"""Compile solution scripts against the CaseFixture library.

`ws.sol.compile` refuses with `context_not_mounted` unless kbFolder/kbOffset
are supplied explicitly: a library whose SubEES resolves to Offset 0 (every
freshly created plugin library) is not "mounted" from the compile op's point
of view. Passing the trio (folder, offset, entry) is the working form.
"""
import contextlib
import io
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

SRC = r'..\..\KRS\Data\KRS_Solution'
FOLDER = r'..\..\KRS\CaseFixture_KRS'
OFFSET = 0x440000
ENTRY = 66205


def quiet(op, p, t=240):
    with contextlib.redirect_stdout(io.StringIO()):
        return epi.call(op, p, timeout=t, verbose=False)


def main():
    bad = 0
    for nm in sys.argv[1:]:
        params = {'lan': SRC + '\\' + nm + '.lan', 'pi': SRC + '\\' + nm + '.pi',
                  'name': nm, 'kbFolder': FOLDER, 'kbOffset': OFFSET,
                  'entry': ENTRY}
        ok, pay, err = quiet('ws.sol.compile', params)
        f = (pay or {}).get('firstNodes', 0)
        s = (pay or {}).get('secondNodes', 0)
        good = ok and s > 0
        if not good:
            bad += 1
        print('%s %-28s ok=%s first=%s second=%s err=%s'
              % ('OK  ' if good else 'FAIL', nm, ok, f, s, err))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())