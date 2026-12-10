# -*- coding: utf-8 -*-
"""把 ISID 区间推进到库内真实最高 SI，让合并库能完整落盘。

## 为什么需要这一步

合并库（只有 `merged.txt` 的库）写盘前会重建"全量快照"，而快照只遍历
**ISID 区间**里的 SI（`CoreKRSBuildMergedRecords`）。当 ISID 只登记了
第一段、而语境对象散落在多个不连续段里时，快照就只有第一段那几个，
写盘被 `[MPS] skip-shrink ... lost=N` 正确拦下 —— 新对象重启即丢。

实测：筛选辅助语境 150 个对象、分布在 7 个段
（`[0x250000,0x250005] [0x250028,0x250030] ...`），ISID 只有第一段，
于是 `old=150 new=7 lost=144` 一直拒绝写盘；把末端推到 0x2501F1 后
变成 `new=150 added=0`，写盘通过。

## 判据

对每个库：
  1. 枚举语境对象，取 `max(si)`；
  2. 调 `kb.obj.resync {entry, endSI=max}` 推进末端（单调，不改已有对象）；
  3. 立刻做一次写盘动作（`kb.obj.put` 写回 ConnInfo 的中文名），
     触发合并库快照，看日志是否出现 `[MPS] write ...`。

只推进末端不会打洞、不会删对象——`Op=5` 的语义就是"后端只前移"。
"""
import contextlib
import io
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TARGETS = [
    ('工作坊知识库', 7, 65633),
    ('意向性探究方法知识库', 32, 66027),
    ('筛选辅助知识库', 35, 66050),
    ('数学知识库', 36, 66055),
]
Q_ZH = 786464
Q_STABLE = 786463
CONN_ZH = '连接信息'


def call(op, params=None, timeout=90):
    with contextlib.redirect_stdout(io.StringIO()):
        return epi.call(op, params, timeout=timeout, verbose=False)


def objs(ctx):
    ok, rows, _ = call('kbase.objects', {'context': ctx})
    return [r for r in (rows or []) if isinstance(r, dict)]


def segments(sis):
    if not sis:
        return []
    sis = sorted(sis)
    out, st, prev = [], sis[0], sis[0]
    for x in sis[1:]:
        if x == prev + 1:
            prev = x
        else:
            out.append((st, prev))
            st = prev = x
    out.append((st, prev))
    return out


def find_conn(ctx):
    for r in objs(ctx):
        if (r.get('name') or '') in ('ConnInfo', CONN_ZH):
            return r.get('si')
    return None


def main():
    apply_ = '--apply' in sys.argv
    for nm, ctx, entry in TARGETS:
        lst = objs(ctx)
        sis = [r.get('si') for r in lst if r.get('si')]
        if not sis:
            print('%-20s ctx=%-3d 语境为空，跳过' % (nm, ctx))
            continue
        segs = segments(sis)
        top = max(sis)
        print('%-20s ctx=%-3d n=%-4d 段数=%d top=%s'
              % (nm, ctx, len(sis), len(segs), hex(top)))
        for a, b in segs:
            print('    [%s, %s] n=%d' % (hex(a), hex(b), b - a + 1))
        if not apply_:
            continue
        ok, pay, err = call('kb.obj.resync', {'entry': entry, 'endSI': top})
        print('    resync ok=%s pay=%s err=%s' % (ok, pay, err))
        # 触发一次写盘：把 ConnInfo 的中文名写回（幂等，不改变语义）
        si = find_conn(ctx)
        if si:
            call('kb.obj.put', {'entry': entry, 'si': si,
                                'quality': Q_ZH, 'data': CONN_ZH})
            call('kb.obj.put', {'entry': entry, 'si': si,
                                'quality': Q_STABLE, 'data': 'ConnInfo'})
            print('    touch ConnInfo si=%d' % si)
        else:
            print('    ConnInfo 不存在，需先跑 kb_conninfo_fill.py')
    return 0


if __name__ == '__main__':
    sys.exit(main())