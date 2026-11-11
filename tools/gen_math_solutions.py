# -*- coding: utf-8 -*-
"""生成 Math_KRS 数学问题解法（.lan/.pi）。
跨库协议：抛方以 BootstrapPostInspireQuestion(Engine, Math<Type><Op>Key) 抛出
带 OperandA/OperandB 绑定的挂起节点；本库解法按同名键被捕获构建，计算后
写回 OperandResult 槽并抛 MathDoneKey 续接。
文件规范：无 BOM、LF 换行（skill 硬性要求）。
"""
import os

OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                   'KRS', 'Data', 'KRS_Solution')

# (文件名, 键名, 键码, 计算映射名)
OPS = [
    ('MathUIntAdd',    'MathUIntAddKey',    16, 'UIntAdd'),
    ('MathUIntSub',    'MathUIntSubKey',    17, 'UIntSub'),
    ('MathUIntMul',    'MathUIntMulKey',    18, 'UIntMul'),
    ('MathUIntDiv',    'MathUIntDivKey',    19, 'UIntDiv'),
    ('MathUIntMod',    'MathUIntModKey',    20, 'UIntMod'),
    ('MathUIntPow',    'MathUIntPowKey',    21, 'UIntPow'),
    ('MathIntAdd',     'MathIntAddKey',     22, 'TwoIntAdd'),
    ('MathIntSub',     'MathIntSubKey',     23, 'TwoIntSub'),
    ('MathIntMul',     'MathIntMulKey',     24, 'TwoIntMul'),
    ('MathIntDiv',     'MathIntDivKey',     25, 'TwoIntDiv'),
    ('MathIntMod',     'MathIntModKey',     26, 'IntMod'),
    ('MathIntPow',     'MathIntPowKey',     27, 'IntPow'),
    ('MathDoubleAdd',  'MathDoubleAddKey',  28, 'DoubleAdd'),
    ('MathDoubleSub',  'MathDoubleSubKey',  29, 'DoubleSub'),
    ('MathDoubleMul',  'MathDoubleMulKey',  30, 'DoubleMul'),
    ('MathDoubleDiv',  'MathDoubleDivKey',  31, 'DoubleDiv'),
    ('MathDoubleMod',  'MathDoubleModKey',  32, 'DoubleMod'),
    ('MathDoublePow',  'MathDoublePowKey',  33, 'DoublePow'),
]

ISIOFFSET = 0x2A0000

def pi(keyname, keycode, mapname):
    return f"""Engine SuperIndex 2 Unlimited Common
BSDM SuperIndex 1 Unlimited Common
ACM SuperIndex 3 Unlimited Common
SvcDir SuperIndex 164170 Unlimited Common
SvcPackage String SvcPackage Unlimited Common
TagUIntV SuperIndex 164194 Unlimited Common
OkTrue SuperIndex 164179 Unlimited Common
EmptyElement EmptyElement Null Unlimited Common
{keyname} SuperIndex {ISIOFFSET + keycode} Unlimited Common
MathDictSI SuperIndex {ISIOFFSET + 3} Unlimited Common
OperandA SuperIndex {ISIOFFSET + 48} Unlimited Login
OperandB SuperIndex {ISIOFFSET + 49} Unlimited Login
OperandResult SuperIndex {ISIOFFSET + 50} Unlimited Login
PostedS String PostedS Unlimited Login
PkgCopy String PkgCopy Unlimited Login
BCR String BCR Unlimited Login
Built String Built Unlimited Login
PayPkg String PayPkg Unlimited Login
RespOrder String RespOrder Unlimited Login
"""

def lan(name, mapname):
    return f"""{{
	{name}
	( OperandA OperandB )
	OperandResult
	Pending
}}
{{
	{mapname}
	( OperandA OperandB )
	OperandResult
	Tractable
}}
"""

def main():
    n = 0
    for name, key, code, mp in OPS:
        for ext, text in (('.pi', pi(key, code, mp)), ('.lan', lan(name, mp))):
            path = os.path.join(OUT, name + ext)
            with open(path, 'w', encoding='utf-8', newline='\n') as f:
                f.write(text)
            n += 1
    print(f'generated {n} files in {OUT}')

if __name__ == '__main__':
    main()
