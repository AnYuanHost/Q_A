# -*- coding: utf-8 -*-
# S4 回归（隔离版）：每个用例前重启 dbg daemon，避免上一轮残留链污染。
import os, sys, struct, glob, io, contextlib, base64, subprocess, time, shutil

ROOT = r'D:\AGI\Q_A\AI0001\Q_A'
SBX = os.path.join(ROOT, r'前端网页\app\data\sandbox\dbg')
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

import os as _os
CASES = [('7+2', '9')]
if _os.environ.get('S4_CASES'):
    CASES = [(a, b) for a, b in (x.split(':') for x in _os.environ['S4_CASES'].split(','))]


def call(op, params=None, timeout=90):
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


def pkg_stream(s):
    b = s.encode('utf-8')
    return bytes([3]) + struct.pack('<I', len(b)) + b


def pkg_uint(v):
    return bytes([2]) + struct.pack('<I', v)


def pkg_order(items):
    return bytes([4]) + struct.pack('<I', len(items)) + b''.join(items)


def write_rcpt(seq, value):
    os.makedirs(RCPTS, exist_ok=True)
    data = struct.pack('<II', MAGIC_RCPT, 1) + pkg_order([pkg_uint(seq), pkg_stream(value)])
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
    for pat in ('forms/*.form', 'receipts/*.rcpt', 'receipts/*.rcpt.done',
                'receipts/*.rcpt.tmp', 'requests/*.req', 'responses/*.rsp'):
        for p in glob.glob(os.path.join(EXCH, pat)):
            try:
                os.remove(p)
            except OSError:
                pass


def restart_daemon():
    subprocess.run(['taskkill', '/F', '/IM', 'Service_Base.exe'],
                   capture_output=True)
    time.sleep(2)
    for f in ('daemon_err.log', 'daemon_out.log', 'svc_engine_crash.log'):
        p = os.path.join(EXE_DIR, f)
        if os.path.exists(p):
            try:
                os.remove(p)
            except OSError:
                pass
    clear_exchange()
    env = dict(os.environ)
    env.pop('QA_DIAG', None)
    if _os.environ.get('S4_DIAG'):
        env['QA_DIAG'] = '1'
    for k in ('QA_DIAG_EES', 'QA_DIAG_REL', 'QA_DIAG_BPW', 'QA_DIAG_PROM',
              'QA_DIAG_CHAIN'):
        if _os.environ.get(k):
            env[k] = '1'
    CREATE_NEW = 0x00000008 | 0x00000200
    with open(os.path.join(EXE_DIR, 'daemon_out.log'), 'wb') as o, \
            open(os.path.join(EXE_DIR, 'daemon_err.log'), 'wb') as e:
        subprocess.Popen([os.path.join(EXE_DIR, 'Service_Base.exe'),
                          '--sandbox', '--daemon'],
                         cwd=EXE_DIR, stdout=o, stderr=e, env=env,
                         creationflags=CREATE_NEW)
    # 等 ping 通
    for _ in range(40):
        time.sleep(1)
        ok, pay = call('service.ping', {}, timeout=5)
        if ok:
            return True
    return False


_QFLF = [0]


def _as_dict(v):
    """dec() 产出的 order 是 [k,v] 列表，其他形态原样返回。"""
    if isinstance(v, list):
        d = {}
        ok = False
        for it in v:
            if isinstance(it, list) and len(it) == 2 and isinstance(it[0], str):
                d[it[0]] = it[1]
                ok = True
        return d if ok else v
    return v


def _dump_qflow(i, pay):
    """S4_DUMP_QFLOW=1：打印 qflow 的链/边/目录演进，用于核对
    「视图是否显示全部方案及启发关系」。"""
    try:
        m = _as_dict(dec(pay))
        if not isinstance(m, dict):
            return
        q = _as_dict(m.get('qflow'))
        if not isinstance(q, dict):
            return
        ch = q.get('chains') or []
        lk = q.get('links') or []
        ks = [(_as_dict(c) or {}).get('key') for c in ch]
        cat = q.get('catalog') or []
        cks = [(_as_dict(c) or {}).get('key') for c in cat]
        grown = len(ch) != _QFLF[0]
        if lk or grown or i in (0, 3):
            _QFLF[0] = len(ch)
            sys.stderr.write('[QF] step=%d chains=%s links=%d catalog=%s%s' % (
                i, ks, len(lk), cks, chr(10)))
            sys.stderr.flush()
    except Exception:
        pass


def run_case(expr, steps=int(_os.environ.get('S4_STEPS','420'))):
    clear_exchange()
    ok, pay = call('sandbox.task.post', {'name': 'CalculatorStart', 'count': 1})
    if not ok:
        return ('post-fail', None)
    answered = set()
    for i in range(steps):
        ok, pay = call('sandbox.step', {})
        if not ok:
            import time as _t
            print('  [dbg] step %d failed: %r' % (i, pay), flush=True)
            return ('step-fail@%d' % i, None)
        for p in sorted(glob.glob(os.path.join(FORMS, '*.form'))):
            seq = int(os.path.basename(p).split('.')[0])
            if seq not in answered:
                answered.add(seq)
                write_rcpt(seq, expr)
        if _os.environ.get('S4_DUMP_QFLOW'):
            _dump_qflow(i, pay)

        for f in sorted(glob.glob(os.path.join(FORMS, '*.form'))):
            t, items = parse_form(f)
            if t == 'CalcResult' and len(items) >= 4:
                return ('RT', items[3])
            if t == 'CalcResultError' and len(items) >= 3:
                return ('ERR', items[2])
    return ('no-result', None)


def _archive_logs(tag):
    """把失败用例的 daemon 日志/交换目录快照拷到 logs/fail-<tag>/。"""
    try:
        # daemon 持有 daemon_err.log 句柄，必须先停进程才能拷贝；
        # 本用例已结束，下一个用例本来也会重启 daemon。
        subprocess.run(['taskkill', '/F', '/IM', 'Service_Base.exe'],
                       capture_output=True)
        time.sleep(1)
        # '*' and '%' are LEGAL in a case label but ILLEGAL in a Windows
        # path -- archiving a 6*4 / 8%3 failure used to raise OSError(22)
        # and throw the whole evidence bundle away.
        safe = ''.join(c if c.isalnum() or c in '+-' else '_' for c in tag)
        dst = os.path.join(ROOT, 'logs', 'fail-' + safe)
        os.makedirs(dst, exist_ok=True)
        for f in ('daemon_err.log', 'daemon_out.log', 'svc_engine_crash.log'):
            src = os.path.join(EXE_DIR, f)
            if os.path.exists(src):
                shutil.copy2(src, os.path.join(dst, f))
        for sub in ('forms', 'receipts'):
            src = os.path.join(EXCH, sub)
            if os.path.isdir(src):
                shutil.copytree(src, os.path.join(dst, sub), dirs_exist_ok=True)
        print('  [log] archived -> %s' % dst, flush=True)
    except Exception as e:
        print('  [log] archive failed: %r' % (e,), flush=True)


def main():
    fails = 0
    for expr, want in CASES:
        if not restart_daemon():
            print('%-6s  daemon-start-FAIL' % expr, flush=True)
            fails += 1
            continue
        ok, pay = call('sandbox.inspire.start', {'name': 'dbg'}, timeout=180)
        if not ok:
            # 这条早退分支以前不归档，inspire 失败轮的现场被下一个用例
            # 的 restart_daemon 直接清掉——最需要证据的时候反而没有。
            print('%-6s  inspire-FAIL' % expr, flush=True)
            fails += 1
            _archive_logs(expr + '-inspire')
            continue
        for k in KEYS:
            call('sandbox.task.register', {'name': k, 'stem': k})
        kind, val = run_case(expr)
        status = 'PASS' if (kind == 'RT' and val == want) else 'FAIL(want %s)' % want
        if status != 'PASS':
            fails += 1
            # 失败现场归档：restart_daemon 会清空日志，不归档的话下一个
            # 用例一开跑就把本轮的证据覆盖掉（这是排查时序抖动时最痛
            # 的诊断盲区）。
            _archive_logs(expr)
        print('%-6s -> %-10s %-12s %s' % (expr, kind, str(val), status), flush=True)
    print('== %d/%d pass ==' % (len(CASES) - fails, len(CASES)))
    return 0 if fails == 0 else 1


if __name__ == '__main__':
    sys.exit(main())