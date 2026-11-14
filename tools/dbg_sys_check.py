# -*- coding: utf-8 -*-
"""系统调试工作区端到端检查：dbg 沙盒 inspire.start → task.list → task.post → step。

用法：
  python -X utf8 tools/dbg_sys_check.py [--sandbox <路径>] [--task CalculatorStart] [--steps 12]
"""
import sys, os, io, json, time, contextlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEFAULT_SB = os.path.join(ROOT, 'dist', 'Q_A_Service_W4.65', 'webapp', 'app',
                          'data', 'sandbox', 'dbg', 'KRS', 'Service_Exchange')


def arg(name, default=None):
    if name in sys.argv:
        i = sys.argv.index(name)
        if i + 1 < len(sys.argv):
            return sys.argv[i + 1]
    return default


def main():
    sb = arg('--sandbox', DEFAULT_SB)
    task = arg('--task', 'CalculatorStart')
    steps = int(arg('--steps', '12'))
    os.environ['SVC_EXCHANGE_DIR'] = sb

    import epi
    print('== 沙盒交换目录')
    print('  ', sb)

    t0 = time.time()
    with contextlib.redirect_stdout(io.StringIO()):
        ok, pay, err = epi.call('service.ping', {}, verbose=False, timeout=10)
    print('  ping:', ok, 'err=', err, '(%.0fms)' % ((time.time() - t0) * 1000))
    if not ok:
        return 1

    print('== inspire.start')
    t0 = time.time()
    with contextlib.redirect_stdout(io.StringIO()):
        ok, pay, err = epi.call('sandbox.inspire.start', {}, verbose=False, timeout=60)
    print('  ok=%s err=%s code=%s (%.0fms)' % (
        ok, err, (pay or {}).get('code') if isinstance(pay, dict) else pay,
        (time.time() - t0) * 1000))

    print('== task.list')
    with contextlib.redirect_stdout(io.StringIO()):
        ok, pay, err = epi.call('sandbox.task.list', {}, verbose=False, timeout=30)
    items = (pay or {}).get('items') if isinstance(pay, dict) else None
    items = items or []
    names = [t.get('name') for t in items if isinstance(t, dict)]
    print('  条目数=%d ok=%s err=%s' % (len(items), ok, err))
    print('  键:', names[:20])
    hit = task in names
    print('  **包含 %s: %s**' % (task, hit))

    if not hit:
        print('\n! 目标任务不在字典中——系统调试无法递交该任务')
        return 2

    print('\n== task.post name=%s count=1' % task)
    with contextlib.redirect_stdout(io.StringIO()):
        ok, pay, err = epi.call('sandbox.task.post',
                                {'name': task, 'count': 1}, verbose=False, timeout=30)
    print('  ok=%s err=%s payload=%s' % (ok, err, str(pay)[:160]))

    print('\n== step × %d（观察 qflow 与变量）' % steps)
    prev_sig = None
    for i in range(steps):
        with contextlib.redirect_stdout(io.StringIO()):
            ok, p, err = epi.call('sandbox.step', {}, verbose=False, timeout=60)
        if not ok or not isinstance(p, dict):
            print('  step%d ok=%s err=%s' % (i + 1, ok, err))
            break
        q = p.get('qflow') or {}
        chains = q.get('chains') or []
        # 链式流图把存活节点放在 chains[] 内，顶层 nodes/edges 为空序
        nodes = list(q.get('nodes') or [])
        edges = list(q.get('edges') or [])
        for ch in chains:
            nodes += (ch.get('nodes') or [])
            edges += (ch.get('edges') or [])
        vs = p.get('vars') or []
        nulls = sum(1 for n in nodes if not isinstance(n, dict))
        sig = '%d/%d/%d' % (len(chains), len(nodes), len(edges))
        mark = '' if sig != prev_sig else ' (无变化)'
        prev_sig = sig
        print('  step%-2d engine=%s finished=%-5s 链=%d 节点=%-3d 边=%-3d 变量=%d%s%s' % (
            i + 1, p.get('step'), p.get('finished'), len(chains), len(nodes),
            len(edges), len(vs), mark, (' [null=%d!]' % nulls) if nulls else ''))
        if vs:
            short = ['%s=%s' % (v.get('name'), str(v.get('data'))[:24]) for v in vs[:6]]
            print('         变量:', ', '.join(short))
        if p.get('finished'):
            print('  → 已收敛')
            break
    return 0


if __name__ == '__main__':
    sys.exit(main())