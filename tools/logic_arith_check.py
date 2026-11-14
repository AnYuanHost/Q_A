# -*- coding: utf-8 -*-
"""验证「纯算术、无位运算、无分支」的六规则判定式，与 logic_ref 交叉比对。

脚本 .lan 无位运算映射（无 UIntShiftLeft/UIntOr），因此必须用
UIntDiv/UIntMod/UIntLess/UIntGreater/UIntLE/ElementEqual + BoolAnd/BoolOr/BoolNot
+ TranslateBoolToUInt 表达。此文件即该表达式的 Python 等价实现。
"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import logic_ref

FIG_POS = logic_ref.FIG_POS


def arith_check(mood, fig):
    """纯算术版判定：返回 (valid, violations dict)"""
    c1, c2, c3 = (logic_ref.code(x) for x in mood)
    f = fig

    # mp1 = 1 - (f mod 2) ; mp2 = 1 - ((f-1) div 2)
    mp1 = 1 - (f % 2)
    mp2 = 1 - ((f - 1) // 2)
    assert (mp1, mp2) == FIG_POS[f], ((mp1, mp2), FIG_POS[f])

    def q(c):
        return c // 2

    def n(c):
        return c % 2

    q1, q2, q3 = q(c1), q(c2), q(c3)
    n1, n2, n3 = n(c1), n(c2), n(c3)

    # 周延性（0/1 整数）
    dist_subj = lambda c: q(c)
    dist_pred = lambda c: 1 - n(c)
    # 中项位置选择
    dm1 = dist_pred(c1) if mp1 else dist_subj(c1)
    dm2 = dist_pred(c2) if mp2 else dist_subj(c2)
    # 小项在大前提？不：S 在小前提，P 在大前提
    # mp2==0（中项在小前提为主词）→ S 居谓词位
    ds_prem = dist_pred(c2) if mp2 == 0 else dist_subj(c2)
    dp_prem = dist_pred(c1) if mp1 == 0 else dist_subj(c1)
    ds_concl = dist_subj(c3)
    dp_concl = dist_pred(c3)

    # 否定标记（1=否定）：与 logic_ref 的 n() 互补
    ng1, ng2, ng3 = 1 - n1, 1 - n2, 1 - n3
    r1 = 1 if (dm1 + dm2) < 1 else 0
    r2 = 1 if (ds_concl > ds_prem or dp_concl > dp_prem) else 0
    r3 = 1 if (ng1 + ng2) == 2 else 0
    r4 = 1 if ((1 if (ng1 + ng2) >= 1 else 0) != (1 if ng3 == 1 else 0)) else 0
    r5 = 1 if (q1 + q2) == 0 else 0
    r6 = 1 if ((q1 + q2 == 1) and q3 == 1) else 0

    v = dict(R1=r1, R2=r2, R3=r3, R4=r4, R5=r5, R6=r6)
    valid = 1 if sum(v.values()) == 0 else 0
    return valid, v


def main():
    mism = []
    valid_set = set()
    for f in (1, 2, 3, 4):
        for m1 in 'AEIO':
            for m2 in 'AEIO':
                for m3 in 'AEIO':
                    mood = (m1, m2, m3)
                    av, _ = arith_check(mood, f)
                    rv, mask = logic_ref.check(mood, f)
                    rvalid = 1 if mask == 0 else 0
                    if av != rvalid:
                        mism.append((mood, f, av, rvalid, mask))
                    if av:
                        valid_set.add((m1, m2, m3, f))
    print('纯算术版有效式总数：', len(valid_set))
    print('与参考实现不一致：', len(mism))
    for x in mism[:10]:
        print('  ', x)
    # 对照 24 经典式
    known = set()
    for tab in (logic_ref.ARISTOTLE, logic_ref.WEAK, logic_ref.FOURTH):
        for k in tab:
            known.add(k)
    known.add(('A', 'E', 'O', 4))  # AEO-4 扩展式
    print('经典 24 式覆盖：', 'OK' if valid_set == known else 'DIFF')
    print('  extra  :', sorted(valid_set - known))
    print('  missing:', sorted(known - valid_set))
    return 0 if (not mism and valid_set == known) else 1


if __name__ == '__main__':
    sys.exit(main())