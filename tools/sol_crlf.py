# -*- coding: utf-8 -*-
"""Normalize solution scripts to CRLF.

The script reader treats a bare LF as a truncated file: the second graph
silently parses to a single node (`snap=1`) and everything downstream looks
like "the solution has only one step". Writing files through Python (or any
tool that defaults to LF) is the usual way this comes back, so every batch
of new scripts goes through here before compiling.
"""
import io
import os
import sys

SOL = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                   'KRS', 'Data', 'KRS_Solution')


def main():
    names = sys.argv[1:]
    if not names:
        print(__doc__)
        return 2
    for nm in names:
        for ext in ('.lan', '.pi'):
            f = os.path.join(SOL, nm + ext)
            if not os.path.exists(f):
                print('missing %s' % f)
                continue
            raw = io.open(f, 'rb').read()
            new = raw.replace(b'\r\n', b'\n').replace(b'\n', b'\r\n')
            if new != raw:
                io.open(f, 'wb').write(new)
                print('crlf %s' % os.path.basename(f))
            else:
                print('ok   %s' % os.path.basename(f))
    return 0


if __name__ == '__main__':
    sys.exit(main())