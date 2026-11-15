# -*- coding: utf-8 -*-
# S4 契约探针：注册 -> 投递 -> 步进，紧凑输出流图/变量/表单，供回归对比。
# 用法: python tools/s4_probe.py [expr] [steps] [--sandbox=dbg|script] [--noreg] [--keep]
import os, sys, struct, glob, io, contextlib, base64

SBX_NAME = 'dbg'
ARGS = [a for a in sys.argv[1:] if not a.startswith('--')]
FLAGS = [a for a in sys.argv[1:] if a.startswith('--')]
for f in FLAGS:
    if f.startswith('--sandbox='):
        SBX_NAME = f.split('=', 1)[1]

SBX = r'D:\AGI\Q_A\AI0001\Q_A\前端网页\app\data\sandbox\%s' % SBX_NAME
EXCH = os.path.join(SBX, 'KRS', 'Service_Exchange')
os.environ['SVC_EXCHANGE_DIR'] = EXCH
sys.path.insert(0, r'D:\AGI\Q_A\AI0001\Q_A\tools')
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


def call(op, params=None, timeout=90):
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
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
    """order of [name, value] pairs -> dict"""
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


def vardata(v):
    if not isinstance(v, str):
        return str(v)
    try:
        raw = base64.b64decode(v)
    except Exception:
        return v
    try:
        s = raw.rstrip(b'\x00').decode('utf-8')
        if s.isprintable() and len(s) > 0:
            return s
    except Exception:
        pass
    if len(raw) == 4:
        return 'u:%d' % struct.unpack('<I', raw)[0]
    return raw.hex()


def qflow_counts(p):
    nodes = edges = 0
    top = p.get('qflow')
    if isinstance(top, list):
        top = pairs(top)
    if not isinstance(top, dict):
        return 0, 0
    if isinstance(top.get('nodes'), list):
        nodes += len(top['nodes'])
    if isinstance(top.get('edges'), list):
        edges += len(top['edges'])
    chains = top.get('chains') or []
    if isinstance(chains, list):
        for c in chains:
            if isinstance(c, list):
                c = pairs(c)
            if not isinstance(c, dict):
                continue
            if isinstance(c.get('nodes'), list):
                nodes += len(c['nodes'])
            if isinstance(c.get('edges'), list):
                edges += len(c['edges'])
    return nodes, edges


def show(step, pay):
    if not isinstance(pay, list):
        print('step %d pay=%s' % (step, str(pay)[:160]))
        return None
    p = pairs(pay)
    nodes, edges = qflow_counts(p)
    vars_ = p.get('vars') or []
    vd = {}
    for it in vars_:
        m = pairs(it)
        if 'name' in m:
            vd[m['name']] = vardata(m.get('data'))
    print('step %-3d code=%s finished=%s inflight=%s nodes=%d edges=%d vars=%d' %
          (step, p.get('code'), p.get('finished'), p.get('inflight'), nodes, edges, len(vars_)))
    return p, vd


def main():
    expr = ARGS[0] if ARGS else '7+2'
    steps = int(ARGS[1]) if len(ARGS) > 1 else 60
    print('== sandbox=%s expr=%s steps=%d ==' % (SBX_NAME, expr, steps))
    if '--noreg' not in FLAGS:
        ok, pay = call('sandbox.inspire.start', {'name': SBX_NAME}, timeout=120)
        print('inspire.start ok=%s pay=%s' % (ok, str(dec(pay))[:80]))
        for k in KEYS:
            ok, pay = call('sandbox.task.register', {'name': k, 'stem': k})
            print('  register %-16s ok=%s' % (k, ok))
    ok, pay = call('sandbox.task.list', {})
    lst = dec(pay)
    items = lst[1][1] if isinstance(lst, list) and len(lst) > 1 else []
    print('-- task.list (%d) --' % len(items))
    for it in items:
        m = pairs(it)
        print('   %-24s si=%-10s dict=%s' % (m.get('name'), m.get('si'), m.get('dict')))

    if '--keep' not in FLAGS:
        clear_exchange()
    ok, pay = call('sandbox.task.post', {'name': 'CalculatorStart', 'count': 1})
    print('post ok=%s pay=%s' % (ok, str(dec(pay))[:100]))

    answered = set()
    last = None
    for i in range(steps):
        ok, pay = call('sandbox.step', {})
        if not ok:
            print('step_failed@%d %s' % (i, str(pay)[:160]))
            break
        r = show(i, dec(pay))
        if r:
            last = r
        for p in sorted(glob.glob(os.path.join(FORMS, '*.form'))):
            seq = int(os.path.basename(p).split('.')[0])
            if seq not in answered:
                answered.add(seq)
                title, items2 = parse_form(p)
                print('   form seq=%d title=%s items=%s -> reply %s' % (seq, title, items2, expr))
                write_rcpt(seq, expr)
        if last:
            _, vd = last
            if vd.get('ResultDone') or vd.get('CalcDone') and vd.get('ResultDone'):
                pass
        if any(parse_form(f)[0] == 'CalcResult' for f in glob.glob(os.path.join(FORMS, '*.form'))):
            print('RESULT-FORM at step %d' % i)
            break
    if last:
        p, vd = last
        print('-- final vars (%d) --' % len(vd))
        for k in sorted(vd):
            print('   %-18s %s' % (k, vd[k]))
    for f in sorted(glob.glob(os.path.join(FORMS, '*.form'))):
        title, items2 = parse_form(f)
        print('  form %s: %s %s' % (os.path.basename(f), title, items2))


if __name__ == '__main__':
    main()