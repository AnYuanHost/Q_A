# -*- coding: utf-8 -*-
"""设计 Stage2（只做规则判定，输入为 Stage1 已算出的量）并验证 ≤32 节点。

Stage1 输出（跨解法传递）：Q1 Q2 Q3 CoNeg1 CoNeg2 CoNeg3 DistM1 DistM2 Mid1Pos Mid2Pos
Stage2 任务：
  1) R1 = DistM1+DistM2 < 1
  2) DistSPrem / DistPPrem（由位置与 Q/CoNeg 算）
  3) R2..R6 + 汇总
"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import logic_ref
import logic_lan_eval as E


def stage1_nodes():
    return ['C3', 'C1', 'MoodQ4', 'C2', 'FigOdd', 'Mid1Pos', 'FigM1', 'FigHalf', 'Mid2Pos',
            'Q1', 'Q2', 'Q3', 'Neg1', 'Neg2', 'Neg3', 'CoNeg1', 'CoNeg2', 'CoNeg3',
            'Mid1SubPos', 'Mid2SubPos', 'Mid1Subj', 'Mid1Pred', 'DistM1',
            'Mid2Subj', 'Mid2Pred', 'DistM2', 'DistMSum']


def stage2_nodes():
    return ['R1Bad',
            'SSubjPart', 'SPredPart', 'DistSPrem',
            'PSubjPart', 'PPredPart', 'DistPPrem',
            'SConclOver', 'PConclOver', 'R2Bad',
            'NegPremSum', 'NegPremFew', 'R3Bad',
            'ConclPos', 'ConclNeg', 'NoNegPrem', 'HasNegPrem', 'R4Same', 'R4Bad',
            'QPremSum', 'R5Bad',
            'R6GT', 'R6NotOne', 'R6One', 'R6Univ', 'R6Bad',
            'BadA', 'BadB', 'BadC', 'BadAB', 'AnyBad', 'RuleValid']


def run_two_stage(m1, m2, m3, fig):
    c1, c2, c3 = (logic_ref.code(x) for x in (m1, m2, m3))
    mood = c1 * 16 + c2 * 4 + c3
    e = {'MoodCode': mood, 'FigureCode': fig, 'One': 1, 'Two': 2,
         'Code2': 2, 'Code4': 4, 'Code16': 16}

    def N(k):
        v = e[k]
        return 1 if v is True else (0 if v is False else v)

    # ---- Stage1 ----
    e['C3'] = e['MoodCode'] % 4
    e['C1'] = e['MoodCode'] // 16
    e['MoodQ4'] = e['MoodCode'] // 4
    e['C2'] = e['MoodQ4'] % 4
    e['FigOdd'] = e['FigureCode'] % 2
    e['Mid1Pos'] = 1 - e['FigOdd']
    e['FigM1'] = e['FigureCode'] - 1
    e['FigHalf'] = e['FigM1'] // 2
    e['Mid2Pos'] = 1 - e['FigHalf']
    e['Q1'] = e['C1'] // 2
    e['Q2'] = e['C2'] // 2
    e['Q3'] = e['C3'] // 2
    e['Neg1'] = e['C1'] % 2
    e['Neg2'] = e['C2'] % 2
    e['Neg3'] = e['C3'] % 2
    e['CoNeg1'] = 1 - e['Neg1']
    e['CoNeg2'] = 1 - e['Neg2']
    e['CoNeg3'] = 1 - e['Neg3']
    e['Mid1SubPos'] = 1 - e['Mid1Pos']
    e['Mid2SubPos'] = 1 - e['Mid2Pos']
    e['Mid1Subj'] = e['Mid1SubPos'] * e['Q1']
    e['Mid1Pred'] = e['Mid1Pos'] * e['CoNeg1']
    e['DistM1'] = e['Mid1Subj'] + e['Mid1Pred']
    e['Mid2Subj'] = e['Mid2SubPos'] * e['Q2']
    e['Mid2Pred'] = e['Mid2Pos'] * e['CoNeg2']
    e['DistM2'] = e['Mid2Subj'] + e['Mid2Pred']
    e['DistMSum'] = e['DistM1'] + e['DistM2']

    # ---- Stage2 ----
    e['R1Bad'] = e['DistMSum'] < 1
    e['SSubjPart'] = e['Mid2Pos'] * e['Q2']
    e['SPredPart'] = e['Mid2SubPos'] * e['CoNeg2']
    e['DistSPrem'] = e['SSubjPart'] + e['SPredPart']
    e['PSubjPart'] = e['Mid1Pos'] * e['Q1']
    e['PPredPart'] = e['Mid1SubPos'] * e['CoNeg1']
    e['DistPPrem'] = e['PSubjPart'] + e['PPredPart']
    e['SConclOver'] = e['Q3'] > e['DistSPrem']
    e['PConclOver'] = e['CoNeg3'] > e['DistPPrem']
    e['R2Bad'] = bool(e['SConclOver']) or bool(e['PConclOver'])
    e['NegPremSum'] = e['CoNeg1'] + e['CoNeg2']
    e['NegPremFew'] = e['NegPremSum'] < 2
    e['R3Bad'] = not e['NegPremFew']
    e['ConclPos'] = e['CoNeg3'] < 1
    e['ConclNeg'] = not e['ConclPos']
    e['NoNegPrem'] = e['NegPremSum'] < 1
    e['HasNegPrem'] = not e['NoNegPrem']
    e['R4Same'] = bool(e['HasNegPrem']) == bool(e['ConclNeg'])
    e['R4Bad'] = not e['R4Same']
    e['QPremSum'] = e['Q1'] + e['Q2']
    e['R5Bad'] = e['QPremSum'] < 1
    e['R6GT'] = e['QPremSum'] > 1
    e['R6NotOne'] = bool(e['R5Bad']) or bool(e['R6GT'])
    e['R6One'] = not e['R6NotOne']
    e['R6Univ'] = e['Q3'] > 1
    e['R6Bad'] = bool(e['R6One']) and bool(e['R6Univ'])
    e['BadA'] = bool(e['R1Bad']) or bool(e['R2Bad'])
    e['BadB'] = bool(e['R3Bad']) or bool(e['R4Bad'])
    e['BadC'] = bool(e['R5Bad']) or bool(e['R6Bad'])
    e['BadAB'] = bool(e['BadA']) or bool(e['BadB'])
    e['AnyBad'] = bool(e['BadAB']) or bool(e['BadC'])
    e['RuleValid'] = not e['AnyBad']
    return e


def main():
    s1, s2 = stage1_nodes(), stage2_nodes()
    print('Stage1 节点数：', len(s1), 'OK' if len(s1) <= 32 else 'OVER')
    print('Stage2 节点数：', len(s2), 'OK' if len(s2) <= 32 else 'OVER')
    mism = []
    valid = set()
    for fig in (1, 2, 3, 4):
        for a in 'AEIO':
            for b in 'AEIO':
                for c in 'AEIO':
                    e = run_two_stage(a, b, c, fig)
                    rv, mask = logic_ref.check((a, b, c), fig)
                    if bool(e['RuleValid']) != bool(rv):
                        mism.append(((a, b, c, fig), e['RuleValid'], rv, mask))
                    if e['RuleValid']:
                        valid.add((a, b, c, fig))
    known = set(logic_ref.ARISTOTLE) | set(logic_ref.WEAK) | set(logic_ref.FOURTH)
    known.add(('A', 'E', 'O', 4))
    print('两段式与参考不一致：', len(mism))
    for x in mism[:5]:
        print('   ', x)
    print('有效式数：', len(valid), '一致：', valid == known)
    return 0 if (len(s1) <= 32 and len(s2) <= 32 and not mism and valid == known) else 1


if __name__ == '__main__':
    sys.exit(main())