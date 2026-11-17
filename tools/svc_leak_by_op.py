# -*- coding: utf-8 -*-
"""按 op 分别测量净泄漏，用于把「框架层泄漏」拆到具体 op。

用法：python tools/svc_leak_by_op.py [轮数]
无参则依次测 ping / kbase.list / inspect.contexts。
"""
import sys
sys.path.insert(0, 'tools')
import svc
import re

BS = chr(92)
PAT = re.compile(r"\(3, b'(\w+)" + re.escape(BS) + r"x00'\), \(2, (\d+)\)")


def stats():
    r = svc.call('mem.stats', {}, timeout=60, quiet=True)
    return {k: int(v) for k, v in PAT.findall(str(r[1]))}


def measure(op, params, rounds):
    b = stats()
    prev = b
    deltas = []
    for i in range(rounds):
        svc.call(op, params, timeout=120, quiet=True)
        c = stats()
        deltas.append(c['leaks'] - prev['leaks'])
        prev = c
    return deltas


def main():
    rounds = int(sys.argv[1]) if len(sys.argv) > 1 else 3
    cases = [
        ('service.ping', {}),
        ('kbase.list', {}),
    ]
    print('每轮净增对象数（越小越好；=0 表示该 op 不泄漏）')
    for op, params in cases:
        d = measure(op, params, rounds)
        print('  %-16s %s' % (op, d))
    return 0


if __name__ == '__main__':
    sys.exit(main())