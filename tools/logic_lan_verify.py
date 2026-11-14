# -*- coding: utf-8 -*-
"""逐节点验证 SyllogismRuleCheck.lan 的算术式（模拟脚本的整数语义）。

脚本映射语义（与 ESM 实现一致）：
  UIntDiv(a,b) = a // b（b!=0）
  UIntMod(a,b) = a % b
  UIntSub(a,b) = a - b（无符号，脚本里我们保证不出现负数）
  UIntMul/UIntAdd = 普通乘加
  UIntLess(a,b)  -> bool a<b
  UIntGreater(a,b)-> bool a>b
  BoolOr/BoolNot  -> bool
关键：脚本里 UIntSub 不能出现负数，因此所有「减法」都必须先确认被减数 ≥ 减数。
"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import logic_ref
import logic_arith_check


def eval_nodes(c1, c2, c3, fig):
    """按 .lan 节点顺序求值；返回 dict 与是否出现负中间值。"""
    n = {}
    neg = []

    def sub(a, b, name):
        v = n[a] - n[b]
        if v < 0:
            neg.append((name, n[a], n[b]))
            v = 0
        n[name] = v
        return v

    def div(a, b, name):
        assert n[b] != 0, (name, 'div by zero')
        n[name] = n[a] // n[b]

    def mod(a, b, name):
        assert n[b] != 0, (name, 'mod by zero')
        n[name] = n[a] % n[b]

    n['Code2'] = 2
    n['Code4'] = 4
    n['Code16'] = 16
    n['One'] = 1
    n['Two'] = 2
    n['MoodCode'] = c1 * 16 + c2 * 4 + c3
    n['FigureCode'] = fig

    # 解码：C1 = MoodCode//16 ; C2 = (MoodCode//4)%4 ; C3 = MoodCode%4
    mod('MoodCode', 'Code4', 'C3')
    div('MoodCode', 'Code16', 'C1')
    div('MoodCode', 'Code4', 'MoodQ4')
    mod('MoodQ4', 'Code4', 'C2')
    mod('FigureCode', 'Code2', 'FigOdd')
    sub('One', 'FigOdd', 'Mid1Pos')
    sub('FigureCode', 'One', 'FigM1')
    div('FigM1', 'Code2', 'FigHalf')
    sub('One', 'FigHalf', 'Mid2Pos')

    div('C1', 'Code2', 'Q1')
    mod('C1', 'Code2', 'Neg1')
    div('C2', 'Code2', 'Q2')
    mod('C2', 'Code2', 'Neg2')
    div('C3', 'Code2', 'Q3')
    mod('C3', 'Code2', 'Neg3')

    sub('One', 'Neg1', 'CoNeg1')
    sub('One', 'Neg2', 'CoNeg2')
    sub('One', 'Neg3', 'CoNeg3')

    # 中项周延：Mid*Pos==1 表示中项在该前提处谓词位 → 取谓词周延性(1-Neg)
    n['Mid1Subj'] = (1 - n['Mid1Pos']) * n['Q1']
    n['Mid1Pred'] = n['Mid1Pos'] * n['CoNeg1']
    n['DistM1'] = n['Mid1Subj'] + n['Mid1Pred']
    n['Mid2Subj'] = (1 - n['Mid2Pos']) * n['Q2']
    n['Mid2Pred'] = n['Mid2Pos'] * n['CoNeg2']
    n['DistM2'] = n['Mid2Subj'] + n['Mid2Pred']
    n['DistMSum'] = n['DistM1'] + n['DistM2']
    n['R1Bad'] = n['DistMSum'] < 1

    # 小项/大项在前提的周延：与中项互补位置
    # 中项在主词(Mid*Pos==0) → 另一项居谓词位
    n['SSubjPart'] = n['Mid2Pos'] * n['Q2']
    n['SPredPart'] = (1 - n['Mid2Pos']) * n['CoNeg2']
    n['DistSPrem'] = n['SSubjPart'] + n['SPredPart']
    n['PSubjPart'] = n['Mid1Pos'] * n['Q1']
    n['PPredPart'] = (1 - n['Mid1Pos']) * n['CoNeg1']
    n['DistPPrem'] = n['PSubjPart'] + n['PPredPart']
    n['SConclOver'] = n['Q3'] > n['DistSPrem']
    n['PConclOver'] = n['CoNeg3'] > n['DistPPrem']
    n['R2Bad'] = bool(n['SConclOver'] or n['PConclOver'])

    # R3 两否定前提
    n['NegPremSum'] = n['CoNeg1'] + n['CoNeg2']
    n['R3Bad'] = n['NegPremSum'] == 2

    # R4 否定前提与否定结论对应
    n['HasNegPrem'] = n['NegPremSum'] >= 1
    n['ConclNeg'] = n['CoNeg3'] == 1
    n['R4Bad'] = bool(n['HasNegPrem']) != bool(n['ConclNeg'])

    # R5 两特称前提
    n['QPremSum'] = n['Q1'] + n['Q2']
    n['R5Bad'] = n['QPremSum'] == 0

    # R6 前提有一特称则结论必须特称
    n['OnePart'] = n['QPremSum'] == 1
    n['ConclUniv'] = n['Q3'] == 1
    n['R6Bad'] = bool(n['OnePart'] and n['ConclUniv'])

    n['AnyBad'] = (bool(n['R1Bad']) or bool(n['R2Bad']) or bool(n['R3Bad'])
                   or bool(n['R4Bad']) or bool(n['R5Bad']) or bool(n['R6Bad']))
    n['RuleValid'] = not n['AnyBad']
    return n, neg


def main():
    bad_pos = []
    mismatch = []
    valid = set()
    for fig in (1, 2, 3, 4):
        for m1 in 'AEIO':
            for m2 in 'AEIO':
                for m3 in 'AEIO':
                    c1, c2, c3 = (logic_ref.code(x) for x in (m1, m2, m3))
                    n, neg = eval_nodes(c1, c2, c3, fig)
                    if neg:
                        bad_pos.append(((m1, m2, m3, fig), neg))
                    ref_valid, mask = logic_ref.check((m1, m2, m3), fig)
                    if bool(n['RuleValid']) != bool(ref_valid):
                        mismatch.append(((m1, m2, m3, fig), n['RuleValid'], ref_valid, mask))
                    if n['RuleValid']:
                        valid.add((m1, m2, m3, fig))
    print('负中间值（脚本不可接受）：', len(bad_pos))
    for b in bad_pos[:5]:
        print('   ', b)
    print('与参考不一致：', len(mismatch))
    for m in mismatch[:5]:
        print('   ', m)
    known = set(logic_ref.ARISTOTLE) | set(logic_ref.WEAK) | set(logic_ref.FOURTH)
    known.add(('A', 'E', 'O', 4))
    print('有效式数：', len(valid), ' 与经典 24 式一致：', valid == known)
    print('  extra  :', sorted(valid - known))
    print('  missing:', sorted(known - valid))
    return 0 if (not bad_pos and not mismatch and valid == known) else 1


if __name__ == '__main__':
    sys.exit(main())