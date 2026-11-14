# -*- coding: utf-8 -*-
"""推导三段论判定的最简节点集（目标：单 .lan 块 ≤32 节点）。

恒等式（对 Mid*Pos ∈ {0,1} 恒成立）：
  DistM1 + DistPPrem = Q1 + CoNeg1
  DistM2 + DistSPrem = Q2 + CoNeg2
故中项/大小项周延可省去位置乘法，直接用 Q、CoNeg 表达：
  DistMSum      = DistM1 + DistM2
  DistSPrem     = Q2 + CoNeg2 - DistM2
  DistPPrem     = Q1 + CoNeg1 - DistM1
但减法是 UIntSub，须保证非负：DistM2 ≤ Q2+CoNeg2（成立，因 DistM2 是二者之一）。

最终避免减法的写法：R2 判定
  S 结论周延 Q3 > DistSPrem  等价性检验需 DistSPrem。
  改用：P/S 结论周延性只可能是 0/1；
  当且仅当 (Q3=1 且 DistSPrem=0) 或 (CoNeg3=1 且 DistPPrem=0) 才违规。
  DistSPrem=0 当且仅当 (Mid2Pos=0 → Q2=0) 或 (Mid2Pos=1 → CoNeg2=0)。
  即 DistSPrem = Mid2Pos*Q2 + (1-Mid2Pos)*CoNeg2 —— 仍需位置。
  但可写成 DistSPrem = CoNeg2 + Mid2Pos*(Q2 - CoNeg2)，减法风险仍存。
因此保留位置乘法（2 个节点/项）是安全做法；压缩点在别处。
"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import logic_ref

# 逐节点计数版实现
def count_nodes():
    return [
        'C3=Mod(Mood,4)', 'C1=Div(Mood,16)', 'MoodQ4=Div(Mood,4)', 'C2=Mod(MoodQ4,4)',
        'FigOdd=Mod(Fig,2)', 'Mid1Pos=Sub(1,FigOdd)',
        'FigM1=Sub(Fig,1)', 'FigHalf=Div(FigM1,2)', 'Mid2Pos=Sub(1,FigHalf)',
        'Q1=Div(C1,2)', 'Q2=Div(C2,2)', 'Q3=Div(C3,2)',
        'Neg1=Mod(C1,2)', 'Neg2=Mod(C2,2)', 'Neg3=Mod(C3,2)',
        'CoNeg1=Sub(1,Neg1)', 'CoNeg2=Sub(1,Neg2)', 'CoNeg3=Sub(1,Neg3)',
        'Mid1SubPos=Sub(1,Mid1Pos)', 'Mid2SubPos=Sub(1,Mid2Pos)',
        'Mid1Subj=Mul(Mid1SubPos,Q1)', 'Mid1Pred=Mul(Mid1Pos,CoNeg1)', 'DistM1=Add(Mid1Subj,Mid1Pred)',
        'Mid2Subj=Mul(Mid2SubPos,Q2)', 'Mid2Pred=Mul(Mid2Pos,CoNeg2)', 'DistM2=Add(Mid2Subj,Mid2Pred)',
        'DistMSum=Add(DistM1,DistM2)', 'R1Bad=Less(DistMSum,1)',
        'SSubjPart=Mul(Mid2Pos,Q2)', 'SPredPart=Mul(Mid2SubPos,CoNeg2)', 'DistSPrem=Add(SSubjPart,SPredPart)',
        'PSubjPart=Mul(Mid1Pos,Q1)', 'PPredPart=Mul(Mid1SubPos,CoNeg1)', 'DistPPrem=Add(PSubjPart,PPredPart)',
        'SConclOver=Greater(Q3,DistSPrem)', 'PConclOver=Greater(CoNeg3,DistPPrem)', 'R2Bad=Or(SConclOver,PConclOver)',
        'NegPremSum=Add(CoNeg1,CoNeg2)', 'NegPremFew=Less(NegPremSum,2)', 'R3Bad=Not(NegPremFew)',
        'ConclPos=Less(CoNeg3,1)', 'ConclNeg=Not(ConclPos)',
        'NoNegPrem=Less(NegPremSum,1)', 'HasNegPrem=Not(NoNegPrem)',
        'R4Same=Equal(HasNegPrem,ConclNeg)', 'R4Bad=Not(R4Same)',
        'QPremSum=Add(Q1,Q2)', 'R5Bad=Less(QPremSum,1)',
        'R6GT=Greater(QPremSum,1)', 'R6EQ=Equal(QPremSum,1)',
        'R6NotOne=Or(R5Bad,R6GT)', 'R6One=Not(R6NotOne)',
        'R6Univ=Greater(Q3,1)', 'R6Bad=And(R6One,R6Univ)',
        'BadA=Or(R1Bad,R2Bad)', 'BadB=Or(R3Bad,R4Bad)', 'BadC=Or(R5Bad,R6Bad)',
        'BadAB=Or(BadA,BadB)', 'AnyBad=Or(BadAB,BadC)', 'RuleValid=Not(AnyBad)',
    ]

if __name__ == '__main__':
    ns = count_nodes()
    print('总节点数：', len(ns))
    print('超出 32：', len(ns) - 32)