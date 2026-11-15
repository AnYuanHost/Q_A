# -*- coding: utf-8 -*-
# 端到端最小驱动：跑一次 CalculatorStart 并保存 forms/receipts 交互，
# 用于配合 daemon_out/daemon_err 日志定位。
import os, sys, struct, glob, io, contextlib

EXCH = r'D:\AGI\Q_A\AI0001\Q_A\前端网页\app\data\sandbox\dbg\KRS\Service_Exchange'
os.environ['SVC_EXCHANGE_DIR'] = EXCH
sys.path.insert(0, r'D:\AGI\Q_A\AI0001\Q_A\tools')
import svc
svc.REQD = os.path.join(EXCH, 'requests')
svc.RSPD = os.path.join(EXCH, 'responses')

FORMS = os.path.join(EXCH, 'forms')
RCPTS = os.path.join(EXCH, 'receipts')
MAGIC = 0x51435250
KEYS = ['CalculatorStart', 'CalcIntInit', 'CalcIntInitB', 'CalcIntAdd',
        'CalcIntSub', 'CalcIntMul', 'CalcIntDiv', 'CalcIntDivBody',
        'CalcIntMod', 'CalcIntModBody', 'CalcIntEmpty',
        'CalcCompute', 'CalcResultForm', 'CalcResultError']


def call(op, p=None, t=180):
    with contextlib.redirect_stdout(io.StringIO()):
        try:
            return svc.call(op, p or {}, timeout=t)
        except Exception as e:
            return False, str(e)


def stream_pkg(s):
    b = s.encode('utf-8')
    return bytes([3]) + struct.pack('<I', len(b)) + b


def uint_pkg(v):
    return bytes([2]) + struct.pack('<I', v)


def order_pkg(i):
    return bytes([4]) + struct.pack('<I', len(i)) + b''.join(i)


def rcpt(seq, val):
    os.makedirs(RCPTS, exist_ok=True)
    d = struct.pack('<II', MAGIC, 1) + order_pkg([uint_pkg(seq), stream_pkg(val)])
    t = os.path.join(RCPTS, '%d.rcpt.tmp' % seq)
    open(t, 'wb').write(d)
    os.replace(t, os.path.join(RCPTS, '%d.rcpt' % seq))


def pf(p):
    b = open(p, 'rb').read()
    it, i = [], 0
    while i + 5 <= len(b):
        tg = b[i]
        ln = struct.unpack('<I', b[i + 1:i + 5])[0]
        if tg == 3 and ln < 4096 and i + 5 + ln <= len(b):
            it.append(b[i + 5:i + 5 + ln].rstrip(b'\x00').decode('utf-8', 'replace'))
            i += 5 + ln
            continue
        i += 1
    return (it[0] if it else None), it


def main():
    expr = sys.argv[1] if len(sys.argv) > 1 else '7+2'
    steps = int(sys.argv[2]) if len(sys.argv) > 2 else 150
    for pat in ('forms/*.form', 'receipts/*.rcpt', 'requests/*.req', 'responses/*.rsp'):
        for p in glob.glob(os.path.join(EXCH, pat)):
            try:
                os.remove(p)
            except OSError:
                pass
    print('inspire', call('sandbox.inspire.start', {'name': 'dbg'}, 240)[0])
    for k in KEYS:
        call('sandbox.task.register', {'name': k, 'stem': k})
    print('post', call('sandbox.task.post', {'name': 'CalculatorStart', 'count': 1})[0])
    ans = set()
    got = None
    for i in range(steps):
        ok, _p = call('sandbox.step', {}, 120)
        if not ok:
            continue
        for p in sorted(glob.glob(os.path.join(FORMS, '*.form'))):
            s = int(os.path.basename(p).split('.')[0])
            if s not in ans:
                ans.add(s)
                rcpt(s, expr)
        for f in sorted(glob.glob(os.path.join(FORMS, '*.form'))):
            t, its = pf(f)
            if t == 'CalcResult' and len(its) >= 4:
                got = its[3]
                break
        if got:
            print('RESULT at step', i)
            break
    for f in sorted(glob.glob(os.path.join(FORMS, '*.form'))):
        print('  form', os.path.basename(f), pf(f))
    print('RESULT =', got)


if __name__ == '__main__':
    main()