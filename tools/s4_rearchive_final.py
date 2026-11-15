# -*- coding: utf-8 -*-
# 服务库三方案最终重归档：按字典 SI 原位覆盖（先删根 + 整组伴随对象），
# 写入改造后的键投递版本。沙盒与仓库两处都写。
import os, sys, io, contextlib

EXCH = r'D:\AGI\Q_A\AI0001\Q_A\前端网页\app\data\sandbox\dbg\KRS\Service_Exchange'
os.environ['SVC_EXCHANGE_DIR'] = EXCH
sys.path.insert(0, r'D:\AGI\Q_A\AI0001\Q_A\tools')
import svc
svc.REQD = os.path.join(EXCH, 'requests')
svc.RSPD = os.path.join(EXCH, 'responses')

SBX = r'D:\AGI\Q_A\AI0001\Q_A\前端网页\app\data\sandbox\dbg'
SRC = r'D:\AGI\Q_A\AI0001\Q_A\KRS\Data\KRS_Solution'
TARGETS = [os.path.join(SBX, 'KRS', 'Calc_Service_KRS'),
           r'D:\AGI\Q_A\AI0001\Q_A\KRS\Calc_Service_KRS']

# 方案 -> (归档根 SI, 各自伴随组起始)
JOBS = [
    ('CalculatorStart', 3407912, 3407965),
    ('CalcResultForm',  3407913, 3407980),
    ('CalcResultError', 3407914, 3407995),
]


def call(op, p, t=300):
    with contextlib.redirect_stdout(io.StringIO()):
        try:
            return svc.call(op, p, timeout=t)
        except Exception as e:
            return False, str(e)


def dec(v):
    if isinstance(v, tuple):
        t, val = v
        if t == 4:
            return [dec(x) for x in val]
        if t == 3:
            return val.rstrip(b'\0').decode('utf-8', 'replace')
        return val
    return v


def run():
    for name, root, gstart in JOBS:
        victims = [root] + list(range(gstart, gstart + 15))
        for libdir in TARGETS:
            for s in victims:
                p = os.path.join(libdir, '%d.txt' % s)
                if os.path.exists(p):
                    os.remove(p)
        ok, pay = call('ws.sol.archive', {
            'context': 49, 'entry': 66175,
            'lan': os.path.join(SRC, name + '.lan'),
            'pi': os.path.join(SRC, name + '.pi'),
            'name': name, 'kbFolder': r'..\..\KRS\Calc_Service_KRS',
            'kbOffset': 0x340000, 'archiveSI': root})
        print('%-16s ok=%s %s' % (name, ok, str(dec(pay))[:80]))


if __name__ == '__main__':
    run()