# -*- coding: utf-8 -*-
"""全 op 响应快照：动响应层之前必须先有这层护栏。

为什么需要它：svc.py 只报 ok=True/false，看不出 payload 少了内容。改响应
编码（例如把 payload 改成预编码字节）时，最容易出现的故障是
「payload 少一层嵌套 / 某个字段丢失」，此时 ok 仍然为真、前端却读不出来。
本工具保存每个 op 的**原始响应字节** + sha256，改造前后逐字节对比。

用法（基线不入库：它依赖当前 daemon 状态，且 tools/_snap 已被 gitignore）：
  python tools/svc_snapshot.py save  tools/_snap/base.json      # 改造前存基线
  python tools/svc_snapshot.py check tools/_snap/base.json      # 改造后对比
  python tools/svc_snapshot.py save  tools/_snap/base.json -v   # 同时打印每项摘要

只读约束：只包含无副作用的 op。`mem.stats`（值持续变化）与
`imgui.*`（需要帧/上下文）不纳入，否则快照不可复现。
带 create/put/remove/archive/register/load/run 语义的 op 一律不纳入。
"""
import hashlib
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import svc
import svc_raw_bytes

# 只读 op 与其参数。参数必须固定，否则快照不可复现。
OPS = [
    ('service.ping', {}),
    ('service.echo', {'v': 'snapshot'}),
    ('kbase.list', {}),
    ('kbase.dirs', {}),
    ('kbase.objects', {'context': 36}),
    ('kb.type.info', {'entry': 66055}),
    ('inspect.contexts', {}),
    ('inspect.flow', {}),
    ('ws.route.list', {}),
    ('ws.snapshots', {}),
    ('sandbox.status', {}),
    ('sandbox.vars', {}),
    ('sandbox.task.list', {}),
]


def snapshot(verbose=False):
    out = {}
    fails = []
    for op, params in OPS:
        try:
            data = svc_raw_bytes.call_raw(op, params)
        except SystemExit as e:
            fails.append((op, str(e)))
            continue
        # 响应头里的 seq 每次不同，替换掉它才能比较内容。
        # 结构：MAGIC(4) VER(4) TagOrder(1) count(4) TagUInt(1) seq(4) ...
        norm = bytearray(data)
        if len(norm) >= 18 and norm[8] == 4 and norm[13] == 2:
            norm[14:18] = b'\0\0\0\0'
        h = hashlib.sha256(bytes(norm)).hexdigest()
        out[op] = {'bytes': len(data), 'sha256': h}
        if verbose:
            print('  %-22s bytes=%-6d sha=%s' % (op, len(data), h[:16]))
    return out, fails


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        return 1
    mode, path = sys.argv[1], sys.argv[2]
    verbose = '-v' in sys.argv

    if mode == 'save':
        snap, fails = snapshot(verbose)
        with open(path, 'w', encoding='utf-8') as f:
            json.dump(snap, f, indent=2, sort_keys=True)
        print('saved %d ops to %s' % (len(snap), path))
        if fails:
            print('FAILED ops (%d):' % len(fails))
            for op, why in fails:
                print('  %-22s %s' % (op, why))
        return 0

    if mode == 'check':
        with open(path, encoding='utf-8') as f:
            base = json.load(f)
        snap, fails = snapshot(verbose)
        bad = 0
        for op in sorted(base):
            b = base[op]
            c = snap.get(op)
            if c is None:
                print('MISSING  %-22s (was %d bytes)' % (op, b['bytes']))
                bad += 1
            elif c['sha256'] != b['sha256']:
                print('CHANGED  %-22s bytes %d -> %d' % (op, b['bytes'], c['bytes']))
                bad += 1
        for op in sorted(snap):
            if op not in base:
                print('NEW      %-22s (%d bytes)' % (op, snap[op]['bytes']))
        print()
        print('总判定:', 'PASS（%d 项一致）' % len(base) if bad == 0
              else 'FAIL（%d 项变化）' % bad)
        if fails:
            for op, why in fails:
                print('  op %s 取响应失败: %s' % (op, why))
            bad += len(fails)
        return 0 if bad == 0 else 1

    print('unknown mode:', mode)
    return 1


if __name__ == '__main__':
    sys.exit(main())