# -*- coding: utf-8 -*-
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__))))
import svc

NAMES = [
    'MathIntSub', 'MathIntMul', 'MathIntDiv', 'MathIntMod', 'MathIntPow',
    'MathDoubleAdd', 'MathDoubleSub', 'MathDoubleMul', 'MathDoubleDiv',
    'MathDoubleMod', 'MathDoublePow',
]

FOLDER = r'..\..\KRS\Math_KRS'
SRC = r'..\..\KRS\Data\KRS_Solution'

base = 2752564
for i, nm in enumerate(NAMES):
    params = {
        'context': 36,
        'lan': SRC + '\\' + nm + '.lan',
        'pi': SRC + '\\' + nm + '.pi',
        'name': nm,
        'kbFolder': FOLDER,
        'kbOffset': 0x2A0000,
    }
    print('==', nm, base + i)
    svc.call('ws.sol.archive', params, timeout=90)
