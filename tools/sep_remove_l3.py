# -*- coding: utf-8 -*-
"""按真实引用关系精确摘除 Calc_KRS 的两个 L3 归档（保留 CalcCompute）。

映射（由根对象 pairs 的 si 引用确证）：
  root 917544 CalculatorStart  -> 字典集合 917592  => 块 917590..917604
  root 917545 CalcCompute      -> 字典集合 917577  => 块 917575..917589（保留）
  root 917546 CalcResultForm   -> 字典集合 917562  => 块 917560..917574

用法：python -X utf8 tools/sep_remove_l3.py [--apply]
"""
import sys, os, io, contextlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

CTX = 48
ENTRY = 66139


def sol_list(ctx):
    with contextlib.redirect_stdout(io.StringIO()):
        ok, pay, _ = epi.call('ws.sol.list', {'context': ctx}, verbose=False)
    return [(s.get('name') or '', s.get('archiveSI')) for s in ((pay or {}).get('solutions') or [])]


def main():
    apply_ = '--apply' in sys.argv
    before = sol_list(CTX)
    names = [n for n, _ in before if n]
    print('删除前：条目 %d，含 CalcCompute=%s CalculatorStart=%s CalcResultForm=%s' % (
        len(before), 'CalcCompute' in names, 'CalculatorStart' in names, 'CalcResultForm' in names))

    # 目标：摘除 CalculatorStart 与 CalcResultForm
    plan = {
        'CalculatorStart': (917544, list(range(917590, 917605))),
        'CalcResultForm': (917546, list(range(917560, 917575))),
    }
    keep = {'CalcCompute': (917545, list(range(917575, 917590)))}

    dels = []
    for k, (root, block) in plan.items():
        dels.append(root)
        dels += block
        print('  删 %-18s root=%d block=%d..%d' % (k, root, block[0], block[-1]))
    for k, (root, block) in keep.items():
        print('  留 %-18s root=%d block=%d..%d' % (k, root, block[0], block[-1]))

    # 安全检查：待删集合不得包含保留集合任何元素
    overlap = set(dels) & (set(keep['CalcCompute'][1]) | {keep['CalcCompute'][0]})
    assert not overlap, 'overlap with kept objects: %s' % sorted(overlap)
    print('  重叠检查：无（%d 个待删）' % len(dels))

    if not apply_:
        print('\n(dry-run；加 --apply 执行)')
        return 0

    n = 0
    for si in dels:
        with contextlib.redirect_stdout(io.StringIO()):
            r = epi.call('kb.obj.remove', {'entry': ENTRY, 'si': si}, verbose=False)
        if r[0]:
            n += 1
    print('  已删 %d/%d' % (n, len(dels)))

    after = sol_list(CTX)
    an = [x for x, _ in after if x]
    print('删除后：条目 %d，含 CalcCompute=%s CalculatorStart=%s CalcResultForm=%s' % (
        len(after), 'CalcCompute' in an, 'CalculatorStart' in an, 'CalcResultForm' in an))
    # 校验保留方案仍可读
    with contextlib.redirect_stdout(io.StringIO()):
        ok, o, _ = epi.call('kbase.object', {'context': CTX, 'si': 917545}, verbose=False)
    print('  CalcCompute 根可读=%s name=%s' % (ok, (o or {}).get('name')))
    with contextlib.redirect_stdout(io.StringIO()):
        ok2, o2, _ = epi.call('kbase.object', {'context': CTX, 'si': 917576}, verbose=False)
    print('  CalcCompute 后图可读=%s name=%s' % (ok2, (o2 or {}).get('name')))
    return 0


if __name__ == '__main__':
    sys.exit(main())