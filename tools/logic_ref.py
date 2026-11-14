# -*- coding: utf-8 -*-
"""三段论规则法判定参考实现（脚本解法的期望值基准）。

编码约定（与 KRS/Data/KRS_Solution/Logic*.lan 一致）：
  proposition code = 2*quantity + quality
      quantity: 全称=1 特称=0 ; quality: 肯定=1 否定=0
      A=3 E=2 I=1 O=0
  term position in premise: 0=主词 1=谓词
  figure(fig) = f(major_mid_pos, minor_mid_pos):
      (0,1)=1  (1,1)=2  (0,0)=3  (1,0)=4
  mood code = c1*16 + c2*4 + c3  (c=0..3, A=3)
  violation mask bits: R1=1 R2=2 R3=4 R4=8 R5=16 R6=32
"""
LETTERS = 'OIEA'  # code 0..3 -> O I E A（A=3 E=2 I=1 O=0）

# 亚里士多德原生 14 式（Prior Analytics I.4-6，SEP §5.4 表）
ARISTOTLE = {
    ('A', 'A', 'A', 1): 'Barbara', ('E', 'A', 'E', 1): 'Celarent',
    ('A', 'I', 'I', 1): 'Darii', ('E', 'I', 'O', 1): 'Ferio',
    ('E', 'A', 'E', 2): 'Cesare', ('A', 'E', 'E', 2): 'Camestres',
    ('E', 'I', 'O', 2): 'Festino', ('A', 'O', 'O', 2): 'Baroco',
    ('A', 'A', 'I', 3): 'Darapti', ('E', 'A', 'O', 3): 'Felapton',
    ('I', 'A', 'I', 3): 'Disamis', ('A', 'I', 'I', 3): 'Datisi',
    ('O', 'A', 'O', 3): 'Bocardo', ('E', 'I', 'O', 3): 'Ferison',
}
# 弱式（存在预设下有效）
WEAK = {
    ('A', 'A', 'I', 1): 'Barbari', ('E', 'A', 'O', 1): 'Celaront',
    ('E', 'A', 'O', 2): 'Cesaro', ('A', 'E', 'O', 2): 'Camestros',
    ('A', 'A', 'I', 4): 'Bramantip',
}
# 第四格（后世补充）
FOURTH = {
    ('A', 'E', 'E', 4): 'Camenes', ('I', 'A', 'I', 4): 'Dimaris',
    ('E', 'A', 'O', 4): 'Fesapo', ('E', 'I', 'O', 4): 'Fresison',
}

FIG_POS = {1: (0, 1), 2: (1, 1), 3: (0, 0), 4: (1, 0)}
POS_FIG = {v: k for k, v in FIG_POS.items()}


def code(letter):
    return 'OIEA'.index(letter)


def letter(c):
    return LETTERS[c]


def q(c):
    return c >> 1


def n(c):
    return c & 1


def dist_subject(c):
    return q(c)          # 主词周延 iff 全称


def dist_predicate(c):
    return 1 - n(c)      # 谓词周延 iff 否定


def check(mood, fig):
    """mood: 3 letters (major, minor, conclusion); fig: 1..4 -> (valid, mask)"""
    c1, c2, c3 = (code(x) for x in mood)
    mp1, mp2 = FIG_POS[fig]
    # 中项周延性：中项在前提中的位置决定取主词/谓词周延性
    dm1 = dist_predicate(c1) if mp1 else dist_subject(c1)
    dm2 = dist_predicate(c2) if mp2 else dist_subject(c2)
    # S 只出现在小前提、P 只出现在大前提；另一项的位置由中项位置决定
    # mp==0（中项为主词）→ 另一项居谓词位；mp==1 → 另一项居主词位
    ds_prem = dist_predicate(c2) if mp2 == 0 else dist_subject(c2)
    dp_prem = dist_predicate(c1) if mp1 == 0 else dist_subject(c1)
    ds_concl = dist_subject(c3)
    dp_concl = dist_predicate(c3)

    mask = 0
    ng1, ng2, ng3 = 1 - n(c1), 1 - n(c2), 1 - n(c3)   # 1=否定
    if dm1 + dm2 < 1:
        mask |= 1                     # R1 中项至少周延一次
    if (ds_concl > ds_prem) or (dp_concl > dp_prem):
        mask |= 2                     # R2 前提不周延项不得在结论周延
    if ng1 + ng2 == 2:
        mask |= 4                     # R3 两否定前提
    if (ng1 + ng2 >= 1) != (ng3 == 1):
        mask |= 8                     # R4 否定前提与否定结论对应
    if q(c1) + q(c2) == 0:
        mask |= 16                    # R5 两特称前提
    if (q(c1) + q(c2) == 1) and q(c3) == 1:
        mask |= 32                    # R6 前提特称则结论特称
    return mask == 0, mask


def main():
    valid = {}
    for fig in (1, 2, 3, 4):
        for a in LETTERS:
            for b in LETTERS:
                for c in LETTERS:
                    ok, mask = check(a + b + c, fig)
                    if ok:
                        valid[(a, b, c, fig)] = mask
    print('valid count =', len(valid))
    for k in sorted(valid, key=lambda k: (k[3], k[0], k[1], k[2])):
        name = ARISTOTLE.get(k) or WEAK.get(k) or FOURTH.get(k) or '?'
        print('  %s-%d %-10s' % (''.join(k[:3]), k[3], name))
    known = set(ARISTOTLE) | set(WEAK) | set(FOURTH)
    print('known =', len(known))
    print('extra   =', sorted(set(valid) - known))
    print('missing =', sorted(known - set(valid)))


if __name__ == '__main__':
    main()
