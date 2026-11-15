# -*- coding: utf-8 -*-
# 打包环境 S4 验收：对 dist 包里的 dbg 沙盒跑 CalculatorStart 端到端，
# 断言路由键投递生效（route-hit=1）且产出结果表单。
import os, sys, struct, glob, io, contextlib

ROOT = r'D:\AGI\Q_A\AI0001\Q_A'
PKG = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'dist', 'Q_A_Service_W4.68')
SBX = os.path.join(PKG, r'webapp\app\data\sandbox\dbg')
EXE_DIR = os.path.join(SBX, r'x64\Release')
EXCH = os.path.join(SBX, r'KRS\Service_Exchange')
os.environ['SVC_EXCHANGE_DIR'] = EXCH
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import svc
svc.REQD = os.path.join(EXCH, 'requests')
svc.RSPD = os.path.join(EXCH, 'responses')

FORMS = os.path.join(EXCH, 'forms')
RCPTS = os.path.join(EXCH, 'receipts')
MAGIC_RCPT = 0x51435250
KEYS = ['CalculatorStart', 'CalcIntInit', 'CalcIntInitB', 'CalcIntAdd',
        'CalcIntSub', 'CalcIntMul', 'CalcIntDiv', 'CalcIntDivBody',
        'CalcIntMod', 'CalcIntModBody', 'CalcIntEmpty',
        'CalcCompute', 'CalcResultForm', 'CalcResultError']


def call(op, params=None, timeout=120):
    with contextlib.redirect_stdout(io.StringIO()):
        try:
            return svc.call(op, params or {}, timeout=timeout)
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


def pairs(v):
    m = {}
    if isinstance(v, list):
        for it in v:
            if isinstance(it, list) and len(it) == 2:
                m[it[0]] = it[1]
    return m


def stream_pkg(s):
    b = s.encode('utf-8')
    return bytes([3]) + struct.pack('<I', len(b)) + b


def uint_pkg(v):
    return bytes([2]) + struct.pack('<I', v)


def order_pkg(items):
    return bytes([4]) + struct.pack('<I', len(items)) + b''.join(items)


def write_rcpt(seq, value):
    os.makedirs(RCPTS, exist_ok=True)
    data = struct.pack('<II', MAGIC_RCPT, 1) + order_pkg([uint_pkg(seq), stream_pkg(value)])
    tmp = os.path.join(RCPTS, '%d.rcpt.tmp' % seq)
    open(tmp, 'wb').write(data)
    os.replace(tmp, os.path.join(RCPTS, '%d.rcpt' % seq))


def parse_form(path):
    b = open(path, 'rb').read()
    items = []
    i = 0
    while i + 5 <= len(b):
        tag = b[i]
        ln = struct.unpack('<I', b[i + 1:i + 5])[0]
        if tag == 3 and ln < 4096 and i + 5 + ln <= len(b):
            try:
                items.append(b[i + 5:i + 5 + ln].rstrip(b'\x00').decode('utf-8'))
            except UnicodeDecodeError:
                pass
            i += 5 + ln
            continue
        i += 1
    return (items[0] if items else None), items


def clear_exchange():
    for pat in ('forms/*.form', 'receipts/*.rcpt', 'requests/*.req', 'responses/*.rsp'):
        for p in glob.glob(os.path.join(EXCH, pat)):
            try:
                os.remove(p)
            except OSError:
                pass


def run(expr, want):
    clear_exchange()
    ok, _pay = call('sandbox.task.post', {'name': 'CalculatorStart', 'count': 1})
    if not ok:
        return 'post-fail', None
    answered = set()
    got = None
    for i in range(420):
        ok, _pay = call('sandbox.step', {}, timeout=120)
        if not ok:
            continue
        for p in sorted(glob.glob(os.path.join(FORMS, '*.form'))):
            seq = int(os.path.basename(p).split('.')[0])
            if seq not in answered:
                answered.add(seq)
                write_rcpt(seq, expr)
        for f in sorted(glob.glob(os.path.join(FORMS, '*.form'))):
            t, its = parse_form(f)
            if t == 'CalcResult' and len(its) >= 4:
                got = its[3]
                break
        if got:
            break
    return ('RT', got) if got else ('no-result', None)


def main():
    print('package:', PKG)
    ok, _p = call('service.ping', {}, timeout=10)
    print('ping ok=%s' % ok)
    ok, _p = call('sandbox.inspire.start', {'name': 'dbg'}, timeout=180)
    print('inspire.start ok=%s' % ok)
    for k in KEYS:
        call('sandbox.task.register', {'name': k, 'stem': k})

    ok, pay = call('sandbox.task.list', {})
    d = dec(pay)
    items = d[1][1] if isinstance(d, list) and len(d) > 1 else []
    for it in items:
        m = pairs(it)
        if str(m.get('name', '')).startswith('Calc'):
            print('   %-18s si=%-9s dict=%s' % (m.get('name'), m.get('si'), m.get('dict')))

    cases = [('7+2', '9'), ('7*3', '21')]
    fails = 0
    for expr, want in cases:
        kind, val = run(expr, want)
        okv = (kind == 'RT' and val == want)
        if not okv:
            fails += 1
        print('%-6s -> %-10s %-6s %s' % (expr, kind, str(val), 'PASS' if okv else 'FAIL'))

    route_hit = False
    err = os.path.join(EXE_DIR, 'daemon_err.log')
    if os.path.exists(err):
        raw = open(err, 'rb').read().decode('gbk', 'replace')
        route_hit = ('route-hit=1' in raw)
    print('route-key fallback hit: %s' % route_hit)

    verdict = (fails == 0) and route_hit
    print('PKG S4 verdict: %s' % ('PASS' if verdict else 'FAIL'))
    return 0 if verdict else 1


if __name__ == '__main__':
    sys.exit(main())