# -*- coding: utf-8 -*-
"""手动触发第二跳：直接投递 MathUIntAdd，绕开未实现的自举循环再入。

## 为什么需要它

`ParadigmArithStep` 的两跳链第一跳能通（`built=1`），第二跳的
`MathUIntAdd` 占位也能正确留在 Untractable 链上等人认领——
但**没有任何东西再驱动捕获器**：捕获器节点执行一次后落 `0x7`，
地址被回收，图里再没有第二个（见 kernel-runtime-logic 的
「捕获器节点的完整生命周期」）。

与其先去实现 `InspireNext*KeyS` 执行器，这里用最直接的方式验证
"第二跳本身是通的"：单独投递 `MathUIntAdd`，看 `UIntAdd` 能否把
两个操作数加出来。若这条能通，说明缺的确实只是驱动，不是算子/参数链。

## 用法

    python -X utf8 tools/dbg_second_hop.py --stem MathUIntAdd --arg 3 --arg 4

期望 `OperandResult=7`。也支持 `--stem ParadigmArithStep` 做对照。
"""
import argparse
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import svc  # noqa: E402


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--stem', default='MathUIntAdd')
    ap.add_argument('--arg', action='append', type=int, default=[])
    ap.add_argument('--rounds', type=int, default=8)
    ap.add_argument('--keep', action='store_true', help='不关停内核')
    a = ap.parse_args()

    ok, pay = svc.call('service.ping', {}, timeout=20, quiet=True)
    if not ok:
        print('kernel not ready:', pay)
        return 2
    print('kernel ready')

    reg = {'name': a.stem, 'stem': a.stem}
    ok, pay = svc.call('sandbox.task.register', reg, timeout=60, quiet=True)
    print('register', ok, pay)

    post = {'name': a.stem, 'args': list(a.arg)}
    ok, pay = svc.call('sandbox.task.post', post, timeout=120, quiet=True)
    print('post', ok, pay)

    for i in range(a.rounds):
        ok, pay = svc.call('sandbox.step', {}, timeout=120, quiet=True)
        state = pay.get('state') if isinstance(pay, dict) else pay
        print('step %d' % i, ok, state)
        if isinstance(state, dict):
            vals = state.get('vars') or state.get('values')
            if vals:
                print('  vars:', vals)
        if not ok:
            break

    ok, pay = svc.call('sandbox.vars', {}, timeout=30, quiet=True)
    print('vars', ok, pay)

    if not a.keep:
        try:
            svc.call('service.shutdown', {}, timeout=20, quiet=True)
        except Exception:
            pass
    return 0


if __name__ == '__main__':
    sys.exit(main())