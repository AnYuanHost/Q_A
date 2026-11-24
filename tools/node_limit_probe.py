# -*- coding: utf-8 -*-
"""二分定位 ws.sol.compile 的节点数上限：对同一份模板逐行加长，找出首个失败点。"""
import contextlib
import io
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

LIB = {'kbFolder': '..' + chr(92) + '..' + chr(92) + 'KRS' + chr(92) + 'QuestionFlowMaintain_KRS',
       'kbOffset': 4259840, 'entry': 66204, 'context': 70}
TMP = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), '_limit')


def q(op, p, t=240):
    with contextlib.redirect_stdout(io.StringIO()):
        return epi.call(op, p, timeout=t, verbose=False)


def write(name, text):
    p = os.path.join(TMP, name)
    with open(p, 'w', encoding='utf-8', newline='\r\n') as f:
        f.write(text)
    return p


def probe(n):
    head = "{\r\n\tP\r\n\t( A B )\r\n\tDone\r\n\tPending\r\n}\r\n{\r\n"
    body = "\tCopyElement\r\n\tStage\r\n\tDone\r\n\tTractable\r\n" + \
           "".join("\tCopyElement\r\n\tStage\r\n\tDone\r\n\tTraUntractable\r\n" for _ in range(n - 1))
    lp = write('n%d.lan' % n, head + body + "}\r\n")
    pp = write('n.pi', "Engine SuperIndex 2 Unlimited Common\r\n"
                       "Stage String Stage Unlimited Common\r\n"
                       "Done String Done Unlimited Login\r\n")
    ok, pay, err = q('ws.sol.compile', dict(LIB, name='L%d' % n, lan=lp, pi=pp))
    return ok, pay, err


def main():
    os.makedirs(TMP, exist_ok=True)
    lo, hi = 1, 200
    # 先确认 1 和上界
    ok1, _, _ = probe(1)
    ok200, _, _ = probe(200)
    if not ok1:
        print('基线 n=1 就失败，先查环境')
        return 2
    if ok200:
        print('n=200 都能过，上限不在这里')
        return 0
    while lo + 1 < hi:
        mid = (lo + hi) // 2
        ok, pay, err = probe(mid)
        print('n=%-4d %s' % (mid, 'OK' if ok else 'FAIL'))
        if ok:
            lo = mid
        else:
            hi = mid
    print('上限：%d 通过，%d 失败' % (lo, hi))
    return 0


if __name__ == '__main__':
    sys.exit(main())