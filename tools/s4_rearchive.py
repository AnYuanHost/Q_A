# -*- coding: utf-8 -*-
# S4 改造后的方案重新归档（带 context —— ws.sol.archive 必须有它才能解析
# 挂载库，否则直接 Ok=false 且 payload 空）。
#
#   服务库 Calc_Service_KRS(ctx 49) <- CalculatorStart / CalcResultForm / CalcResultError
#   主库   Calc_KRS        (ctx 48) <- CalcInt*（键投递版）与 CalcCompute
import os, sys, io, shutil, contextlib

EXCH = r'D:\AGI\Q_A\AI0001\Q_A\前端网页\app\data\sandbox\dbg\KRS\Service_Exchange'
os.environ['SVC_EXCHANGE_DIR'] = EXCH
sys.path.insert(0, r'D:\AGI\Q_A\AI0001\Q_A\tools')
import svc
svc.REQD = os.path.join(EXCH, 'requests')
svc.RSPD = os.path.join(EXCH, 'responses')

SBX = r'D:\AGI\Q_A\AI0001\Q_A\前端网页\app\data\sandbox\dbg'
SRC = r'..\..\KRS\Data\KRS_Solution'

SVC = (r'..\..\KRS\Calc_Service_KRS', 0x340000, 'Calc_Service_KRS', 49)
MAIN = (r'..\..\KRS\Calc_KRS',         0x0E0000, 'Calc_KRS',         48)

LIB = {
    'CalculatorStart': SVC,
    'CalcResultForm':  SVC,
    'CalcResultError': SVC,
    'CalcCompute':     MAIN,
    'CalcIntAdd':      MAIN,
    'CalcIntSub':      MAIN,
    'CalcIntMul':      MAIN,
    'CalcIntDiv':      MAIN,
    'CalcIntDivBody':  MAIN,
    'CalcIntMod':      MAIN,
    'CalcIntModBody':  MAIN,
    'CalcIntEmpty':    MAIN,
}


def call(op, params):
    with contextlib.redirect_stdout(io.StringIO()):
        try:
            return svc.call(op, params, timeout=240)
        except Exception as e:
            return False, str(e)


def dec(v):
    if isinstance(v, tuple):
        tag, val = v
        if tag == 4:
            return [dec(x) for x in val]
        if tag == 3:
            return val.rstrip(b'\0').decode('utf-8', 'replace')
        return val
    return v


def pairs(v):
    m = {}
    if isinstance(v, list):
        for it in v:
            if isinstance(it, list) and len(it) == 2:
                m[it[0]] = it[1]
    return m


def task_map():
    ok, pay = call('sandbox.task.list', {})
    d = dec(pay)
    out = {}
    items = d[1][1] if isinstance(d, list) and len(d) > 1 else []
    for it in items:
        m = pairs(it)
        if m.get('name'):
            out[m['name']] = (m.get('si'), m.get('dict'))
    return out


def main(names):
    tm = task_map()
    for name in names:
        if name not in LIB:
            print('%-16s SKIP (not in LIB map)' % name)
            continue
        folder, off, dirname, ctx = LIB[name]
        # 源文件取仓库正本：沙盒下是旧副本，改造后的版本在开发树里。
        lan = os.path.join(r'D:\AGI\Q_A\AI0001\Q_A\KRS\Data\KRS_Solution', name + '.lan')
        pi = lan[:-4] + '.pi'
        if not (os.path.exists(lan) and os.path.exists(pi)):
            print('%-16s SKIP (source missing: %s)' % (name, lan))
            continue
        ent = tm.get(name)
        si = ent[0] if ent else None
        root = os.path.join(SBX, 'KRS', dirname, '%d.txt' % si) if si else None
        if root and os.path.exists(root):
            shutil.copy2(root, root + '.bak')
        params = {'context': ctx, 'lan': lan, 'pi': pi, 'name': name,
                  'kbFolder': folder, 'kbOffset': off}
        if si:
            params['archiveSI'] = si
        ok, pay = call('ws.sol.archive', params)
        print('%-16s ctx=%s si=%-8s ok=%s %s'
              % (name, ctx, si, ok, str(dec(pay))[:100]))


if __name__ == '__main__':
    main(sys.argv[1:] or list(LIB.keys()))