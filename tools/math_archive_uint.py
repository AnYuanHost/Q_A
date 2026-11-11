# -*- coding: utf-8 -*-
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import svc

NAMES = [
    'MathUIntAdd', 'MathUIntSub', 'MathUIntMul', 'MathUIntDiv', 'MathUIntMod',
    'MathUIntPow', 'MathIntAdd',
]
FOLDER = r'..\..\KRS\Math_KRS'
SRC = r'..\..\KRS\Data\KRS_Solution'

for nm in NAMES:
    params = {
        'context': 36,
        'lan': SRC + '\\' + nm + '.lan',
        'pi': SRC + '\\' + nm + '.pi',
        'name': nm,
        'kbFolder': FOLDER,
        'kbOffset': 0x2A0000,
    }
    print('==', nm)
    svc.call('ws.sol.archive', params, timeout=90)
