# -*- coding: utf-8 -*-
"""沙盒单步推进与常量/Login变量生命周期回归校验。

验证两项核心契约：
1. 按步前进（单波次推进）：
   - `MathCase_UIntAdd`（4 层拓扑：NewUIntElement×2 → UIntAdd → UIntSub → ReleaseElement×2）：
     载入首帧（loadTask 默认 step=1）仅展开方案图、首层为 tractable（尚未执行任何工作层）；
     随后第 1~4 次 sandbox.step 严格每次仅推进一层，不会一次跨多层连跑。
   - 多方案父子拆分（`CalcIntAdd` → 启发性子任务 `MathUIntAdd_DbgReplace`）：
     父图前置层、子图替换展开、子桩执行、父图后继层同样逐波推进。
2. 常量规则与 Login 变量构造/操作/释放生命周期：
   - `OperandA`、`OperandB` 识别为 `Common`（常量），载入即具 4B UInt 值 6、7；
   - `Result1`、`Result2` 识别为 `Login`（运行期变量，非字符串常量）：
     载入首帧为 0B 待构造 → 第 1 步经 `NewUIntElement` 构造为 4B UInt(0) →
     第 2 步 `UIntAdd` 写入 `Result1=13`（此时 `Result2` 仍为 0）→
     第 3 步 `UIntSub` 写入 `Result2=4294967295` →
     第 4 步经 `ReleaseElement` 释放回 0B，且 `finished=True`。
"""
import base64
import os
import shutil
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import dbg_case_run as dcr
import epi


def decode_uint(b64_str):
    if not b64_str:
        return None
    raw = base64.b64decode(b64_str)
    if len(raw) != 4:
        return None
    return struct.unpack('<I', raw)[0]


def var_map(pay):
    out = {}
    for v in (pay.get('vars') or []):
        if isinstance(v, dict) and v.get('name'):
            out[v['name']] = v
    return out


def chain_states(pay, key=None, exclude_head=True):
    qf = pay.get('qflow') or {}
    out = []
    for c in (qf.get('chains') or []):
        if not isinstance(c, dict):
            continue
        if key and c.get('key') != key:
            continue
        for n in (c.get('nodes') or []):
            if isinstance(n, dict):
                if exclude_head and key and n.get('label') == key:
                    continue
                out.append((n.get('label'), n.get('state')))
    return out


def assert_eq(got, want, msg):
    if got != want:
        raise AssertionError('%s: got=%r != want=%r' % (msg, got, want))


def main():
    dcr.stage(reset=False)
    src = os.path.join(dcr.ROOT, 'KRS', 'Data', 'KRS_Solution', 'cases')
    dst = os.path.join(dcr.SANDBOX, 'KRS', 'Data', 'KRS_Solution')
    for ext in ('.lan', '.pi'):
        shutil.copy2(os.path.join(src, 'MathCase_UIntAdd' + ext),
                     os.path.join(dst, 'MathCase_UIntAdd' + ext))

    proc, svc = dcr.start_daemon()
    try:
        print('=== [1/4] Verify warm inspire.start(0) -> MathCase_UIntAdd single-step & UIntSub Result2 capture ===')
        ok_w, pay_w = svc.call('sandbox.inspire.start', {'attach': 0}, timeout=60, quiet=True)
        assert_eq(ok_w, True, 'warm inspire.start(0) ok')
        assert_eq(epi.to_py(pay_w).get('code'), 1, 'warm inspire.start(0) code == 1')
        ok, pay = svc.call('sandbox.loadTask', {
            'name': 'MathCase_UIntAdd',
            'stem': 'MathCase_UIntAdd',
            'attach': 0,
            'count': 1,
        }, timeout=120, quiet=True)
        p0 = epi.to_py(pay)
        assert_eq(ok, True, 'loadTask ok')
        assert_eq(p0.get('finished'), False, 'loadTask not finished')
        st0 = chain_states(p0, 'MathCase_UIntAdd')
        print('  load states:', st0)
        assert_eq(st0, [
            ('NewUIntElement', 'tractable'),
            ('NewUIntElement', 'tractable'),
            ('UIntAdd', 'tra-untractable'),
            ('UIntSub', 'tra-untractable'),
            ('ReleaseElement', 'tra-untractable'),
            ('ReleaseElement', 'tra-untractable'),
        ], 'load initial node states')

        vm0 = var_map(p0)
        print('  load vars:', {k: (v.get('mode'), v.get('size'), decode_uint(v.get('data'))) for k, v in vm0.items()})
        assert_eq(vm0['OperandA'].get('mode'), 'Common', 'OperandA mode Common')
        assert_eq(decode_uint(vm0['OperandA'].get('data')), 6, 'OperandA == 6')
        assert_eq(vm0['OperandB'].get('mode'), 'Common', 'OperandB mode Common')
        assert_eq(decode_uint(vm0['OperandB'].get('data')), 7, 'OperandB == 7')
        assert_eq(vm0['Result1'].get('mode'), 'Login', 'Result1 mode Login')
        assert_eq(vm0['Result1'].get('size'), 0, 'Result1 unconstructed 0B on load')
        assert_eq(vm0['Result2'].get('mode'), 'Login', 'Result2 mode Login')
        assert_eq(vm0['Result2'].get('size'), 0, 'Result2 unconstructed 0B on load')

        # Step 1: NewUIntElement x 2 -> Result1=0(4B), Result2=0(4B), UIntAdd tractable
        ok, pay = svc.call('sandbox.step', {}, timeout=60, quiet=True)
        p1 = epi.to_py(pay)
        st1 = chain_states(p1, 'MathCase_UIntAdd')
        vm1 = var_map(p1)
        print('  step1 states:', st1, 'vars:', {k: (v.get('size'), decode_uint(v.get('data'))) for k, v in vm1.items()})
        assert_eq(p1.get('finished'), False, 'step1 not finished')
        assert_eq(st1[0][1] in ('done', 'processed'), True, 'step1 NewUIntElement[0] done')
        assert_eq(st1[1][1] in ('done', 'processed'), True, 'step1 NewUIntElement[1] done')
        assert_eq(st1[2], ('UIntAdd', 'tractable'), 'step1 UIntAdd promoted to tractable (not yet run)')
        assert_eq(st1[3], ('UIntSub', 'tra-untractable'), 'step1 UIntSub still tra-untractable')
        assert_eq(vm1['Result1'].get('size'), 4, 'step1 Result1 constructed 4B UInt')
        assert_eq(decode_uint(vm1['Result1'].get('data')), 0, 'step1 Result1 == 0')
        assert_eq(vm1['Result2'].get('size'), 4, 'step1 Result2 constructed 4B UInt')
        assert_eq(decode_uint(vm1['Result2'].get('data')), 0, 'step1 Result2 == 0')

        # Step 2: UIntAdd -> Result1=13(4B), Result2=0(4B), UIntSub tractable
        ok, pay = svc.call('sandbox.step', {}, timeout=60, quiet=True)
        p2 = epi.to_py(pay)
        st2 = chain_states(p2, 'MathCase_UIntAdd')
        vm2 = var_map(p2)
        print('  step2 states:', st2, 'vars:', {k: (v.get('size'), decode_uint(v.get('data'))) for k, v in vm2.items()})
        assert_eq(p2.get('finished'), False, 'step2 not finished')
        assert_eq(st2[2][0], 'UIntAdd', 'step2 UIntAdd label')
        assert_eq(st2[2][1] in ('done', 'processed'), True, 'step2 UIntAdd done')
        assert_eq(st2[3], ('UIntSub', 'tractable'), 'step2 UIntSub promoted to tractable')
        assert_eq(st2[4], ('ReleaseElement', 'tra-untractable'), 'step2 ReleaseElement[0] still tra-untractable')
        assert_eq(decode_uint(vm2['Result1'].get('data')), 13, 'step2 Result1 == 13')
        assert_eq(decode_uint(vm2['Result2'].get('data')), 0, 'step2 Result2 still 0')

        # Step 3: UIntSub -> Result1=13(4B), Result2=4294967295(4B), ReleaseElement x 2 tractable
        ok, pay = svc.call('sandbox.step', {}, timeout=60, quiet=True)
        p3 = epi.to_py(pay)
        st3 = chain_states(p3, 'MathCase_UIntAdd')
        vm3 = var_map(p3)
        print('  step3 states:', st3, 'vars:', {k: (v.get('size'), decode_uint(v.get('data'))) for k, v in vm3.items()})
        assert_eq(p3.get('finished'), False, 'step3 not finished')
        assert_eq(st3[3][0], 'UIntSub', 'step3 UIntSub label')
        assert_eq(st3[3][1] in ('done', 'processed'), True, 'step3 UIntSub done')
        assert_eq(st3[4], ('ReleaseElement', 'tractable'), 'step3 ReleaseElement[0] tractable')
        assert_eq(st3[5], ('ReleaseElement', 'tractable'), 'step3 ReleaseElement[1] tractable')
        assert_eq(decode_uint(vm3['Result1'].get('data')), 13, 'step3 Result1 == 13')
        assert_eq(decode_uint(vm3['Result2'].get('data')), 0xFFFFFFFF, 'step3 Result2 == 0xFFFFFFFF')

        # Step 4: ReleaseElement x 2 -> Result1=0B, Result2=0B, finished=True
        ok, pay = svc.call('sandbox.step', {}, timeout=60, quiet=True)
        p4 = epi.to_py(pay)
        st4 = chain_states(p4, 'MathCase_UIntAdd')
        vm4 = var_map(p4)
        print('  step4 states:', st4, 'finished:', p4.get('finished'),
              'vars:', {k: (v.get('size'), decode_uint(v.get('data'))) for k, v in vm4.items()})
        assert_eq(st4[4][0], 'ReleaseElement', 'step4 ReleaseElement[0] label')
        assert_eq(st4[4][1] in ('done', 'processed', 'success'), True, 'step4 ReleaseElement[0] completed')
        assert_eq(st4[5][0], 'ReleaseElement', 'step4 ReleaseElement[1] label')
        assert_eq(st4[5][1] in ('done', 'processed', 'success'), True, 'step4 ReleaseElement[1] completed')
        assert_eq(vm4['Result1'].get('size'), 0, 'step4 Result1 released to 0B')
        assert_eq(vm4['Result2'].get('size'), 0, 'step4 Result2 released to 0B')
        assert_eq(p4.get('finished'), True, 'step4 finished == True')

        print('=== [2/4] Verify attach=1 System Debugging (inspire.start + task.post + step) & loadTask(attach=1) ===')
        ok_s1, pay_s1 = svc.call('sandbox.inspire.start', {'attach': 1}, timeout=120, quiet=True)
        assert_eq(ok_s1, True, 'inspire.start(attach=1) ok')
        assert_eq(epi.to_py(pay_s1).get('code'), 1, 'inspire.start(attach=1) code == 1')
        ok_tp, pay_tp = svc.call('sandbox.task.post', {
            'name': 'MathCase_UIntAdd',
            'stem': 'MathCase_UIntAdd',
            'count': 1,
            'dup': 0,
            'allowAny': True,
        }, timeout=60, quiet=True)
        assert_eq(ok_tp, True, 'task.post(MathCase_UIntAdd) ok')
        assert_eq(epi.to_py(pay_tp).get('code'), 1, 'task.post(MathCase_UIntAdd) code == 1')
        # Expand step (step 0 in sys-debug doPost) + 4 execution waves
        ok, pay = svc.call('sandbox.step', {}, timeout=60, quiet=True)
        ps0 = epi.to_py(pay)
        assert_eq(chain_states(ps0, 'MathCase_UIntAdd')[0], ('NewUIntElement', 'tractable'), 'sysdbg expand step')
        svc.call('sandbox.step', {}, timeout=60, quiet=True)  # wave 1: NewUIntElement x 2
        svc.call('sandbox.step', {}, timeout=60, quiet=True)  # wave 2: UIntAdd
        ok, pay = svc.call('sandbox.step', {}, timeout=60, quiet=True)  # wave 3: UIntSub
        ps3 = epi.to_py(pay)
        vms3 = var_map(ps3)
        print('  sysdbg step3 UIntSub states:', chain_states(ps3, 'MathCase_UIntAdd'),
              'Result1=', decode_uint(vms3['Result1'].get('data')),
              'Result2=', decode_uint(vms3['Result2'].get('data')))
        assert_eq(decode_uint(vms3['Result1'].get('data')), 13, 'sysdbg step3 Result1 == 13')
        assert_eq(decode_uint(vms3['Result2'].get('data')), 0xFFFFFFFF, 'sysdbg step3 Result2 == 0xFFFFFFFF')
        ok, pay = svc.call('sandbox.step', {}, timeout=60, quiet=True)  # wave 4: ReleaseElement x 2
        assert_eq(epi.to_py(pay).get('finished'), True, 'sysdbg step4 finished')

        ok_l1, pay_l1 = svc.call('sandbox.loadTask', {
            'name': 'MathCase_UIntAdd',
            'stem': 'MathCase_UIntAdd',
            'attach': 1,
            'count': 1,
        }, timeout=120, quiet=True)
        assert_eq(ok_l1, True, 'loadTask(attach=1) ok')
        assert_eq(epi.to_py(pay_l1).get('code'), 1, 'loadTask(attach=1) code == 1')

        print('=== [3/4] Verify sandbox.dbg.case pre-ReleaseElement Result1 & Result2 capture ===')
        ok_dc, pay_dc = svc.call('sandbox.dbg.case', {
            'name': 'MathCase_UIntAdd',
            'stem': 'MathCase_UIntAdd',
            'rounds': 20,
            'attach': 0,
            'stopOnExpect': 1,
            'expect': {'Result1': 13, 'Result2': 0xFFFFFFFF},
        }, timeout=120, quiet=True)
        pdc = epi.to_py(pay_dc)
        assert_eq(ok_dc, True, 'dbg.case MathCase_UIntAdd ok')
        assert_eq(pdc.get('passed'), 2, 'dbg.case passed == 2')
        assert_eq(pdc.get('failed'), 0, 'dbg.case failed == 0')
        lg_map = {v['name']: v for v in (pdc.get('lastGoodVars') or []) if isinstance(v, dict) and v.get('name')}
        assert_eq(decode_uint(lg_map['Result1'].get('data')), 13, 'dbg.case lastGoodVars Result1 == 13')
        assert_eq(decode_uint(lg_map['Result2'].get('data')), 0xFFFFFFFF, 'dbg.case lastGoodVars Result2 == 0xFFFFFFFF')

        print('=== [4/4] Verify multi-solution parent->child single-step progression (CalcIntAdd) ===')
        ok, pay = svc.call('sandbox.loadTask', {
            'name': 'CalcIntAdd',
            'stem': 'CalcIntAdd',
            'attach': 0,
            'count': 1,
            'args': {'OperandA': 15, 'OperandB': 12},
            'stubs': {'CalcResultForm': {'stem': 'CalcResultForm_DbgReplace'}},
        }, timeout=120, quiet=True)
        pc0 = epi.to_py(pay)
        assert_eq(ok, True, 'CalcIntAdd loadTask ok')
        assert_eq(pc0.get('finished'), False, 'CalcIntAdd loadTask not prematurely finished')
        steps_taken = 0
        pci = pc0
        for i in range(16):
            ok, pay = svc.call('sandbox.step', {}, timeout=60, quiet=True)
            pci = epi.to_py(pay)
            steps_taken += 1
            print('  CalcIntAdd step%d: engineStep=%s finished=%s chains=%d' % (
                steps_taken, pci.get('step'), pci.get('finished'),
                len((pci.get('qflow') or {}).get('chains') or [])))
            if pci.get('finished'):
                break
        if steps_taken < 2:
            raise AssertionError('CalcIntAdd finished in %d steps (expected multi-wave single-stepping)' % steps_taken)
        if not pci.get('finished'):
            raise AssertionError('CalcIntAdd did not converge within 16 steps')
        assert_eq(decode_uint(var_map(pci)['OperandResult'].get('data')), 27, 'CalcIntAdd OperandResult == 27')

        print('PASS: sandbox_step_verify all assertions green!')
        return 0
    finally:
        dcr.stop_daemon(proc, svc)


if __name__ == '__main__':
    sys.exit(main())
