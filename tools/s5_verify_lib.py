# -*- coding: utf-8 -*-
# S5 验证（真正的"服务库缺失"）：把 dbg 沙盒里的 Calc_Service_KRS 归档
# 临时移走，使服务侧方案（CalcResultForm / CalcResultError）根本不存在，
# 然后投递 CalculatorStart。链路必须停在投递点，不得产出结果表单。
#
# 结束时无条件恢复归档。
import os, sys, struct, glob, io, contextlib, subprocess, time, shutil

ROOT = r'D:\AGI\Q_A\AI0001\Q_A'
SBX = os.path.join(ROOT, r'前端网页\app\data\sandbox\dbg')
EXE_DIR = os.path.join(SBX, r'x64\Release')
SVC_LIB = os.path.join(SBX, r'KRS\Calc_Service_KRS')
STASH = os.path.join(SBX, r'KRS\Calc_Service_KRS.s5stash')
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
        'CalcIntMod', 'CalcIntModBody', 'CalcIntEmpty', 'CalcCompute']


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
    for pat in ('forms/*.form', 'receipts/*.rcpt', 'requests/*.req', 'responses/*.rsp'):
        for p in glob.glob(os.path.join(EXCH, pat)):
            try:
                os.remove(p)
            except OSError:
                pass


def web_pid():
    try:
        out = subprocess.run(['netstat', '-ano'], capture_output=True).stdout.decode('gbk', 'replace')
        for line in out.split(chr(10)):
            if ':3789' in line and 'LISTENING' in line:
                return int(line.split()[-1])
    except Exception:
        pass
    return 0


def kill_all():
    pid = web_pid()
    if pid:
        subprocess.run(['taskkill', '/F', '/PID', str(pid)], capture_output=True)
        time.sleep(2)
    for _ in range(2):
        subprocess.run(['taskkill', '/F', '/IM', 'Service_Base.exe'], capture_output=True)
        time.sleep(3)


def restart_daemon():
    kill_all()
    for f in ('daemon_err.log', 'daemon_out.log', 'svc_engine_crash.log'):
        p = os.path.join(EXE_DIR, f)
        if os.path.exists(p):
            try:
                os.remove(p)
            except OSError:
                pass
    clear_exchange()
    env = dict(os.environ, QA_DIAG='1')
    with open(os.path.join(EXE_DIR, 'daemon_out.log'), 'wb') as o, \
            open(os.path.join(EXE_DIR, 'daemon_err.log'), 'wb') as e:
        subprocess.Popen([os.path.join(EXE_DIR, 'Service_Base.exe'), '--sandbox', '--daemon'],
                         cwd=EXE_DIR, stdout=o, stderr=e, env=env,
                         creationflags=0x00000008 | 0x00000200)
    for _ in range(40):
        time.sleep(1)
        ok, _p = call('service.ping', {}, timeout=5)
        if ok:
            return True
    return False


def stash_lib():
    if os.path.isdir(STASH):
        shutil.rmtree(STASH)
    shutil.move(SVC_LIB, STASH)


def restore_lib():
    if os.path.isdir(STASH):
        if os.path.isdir(SVC_LIB):
            shutil.rmtree(SVC_LIB)
        shutil.move(STASH, SVC_LIB)


def main():
    rc = 1
    try:
        stash_lib()
        print('stashed Calc_Service_KRS -> %s' % STASH, flush=True)
        if not restart_daemon():
            print('daemon start FAIL')
            return 1
        ok, _p = call('sandbox.inspire.start', {'name': 'dbg'}, timeout=180)
        print('inspire.start ok=%s' % ok, flush=True)
        for k in KEYS:
            call('sandbox.task.register', {'name': k, 'stem': k})

        ok, pay = call('sandbox.task.list', {})
        listed = dec(pay)
        names = set()
        items = listed[1][1] if isinstance(listed, list) and len(listed) > 1 else []
        for it in items:
            names.add(pairs(it).get('name'))
        svc_present = ('CalcResultForm' in names) or ('CalculatorStart' in names)
        print('service-library tasks present? %s (CalcResultForm=%s CalculatorStart=%s)'
              % (svc_present, 'CalcResultForm' in names, 'CalculatorStart' in names),
              flush=True)

        clear_exchange()
        ok, pay = call('sandbox.task.post', {'name': 'CalculatorStart', 'count': 1})
        print('post ok=%s' % ok, flush=True)

        answered = set()
        saw_result = False
        for i in range(150):
            ok, _pay = call('sandbox.step', {}, timeout=120)
            if not ok:
                continue
            for p in sorted(glob.glob(os.path.join(FORMS, '*.form'))):
                seq = int(os.path.basename(p).split('.')[0])
                if seq not in answered:
                    answered.add(seq)
                    write_rcpt(seq, '7+2')
            for f in sorted(glob.glob(os.path.join(FORMS, '*.form'))):
                t, _it = parse_form(f)
                if t in ('CalcResult', 'CalcResultError'):
                    saw_result = True

        for f in sorted(glob.glob(os.path.join(FORMS, '*.form'))):
            t, _it = parse_form(f)
            print('  form %s: %s' % (os.path.basename(f), t))

        ok_verdict = (not svc_present) and (not saw_result)
        print('S5 verdict: %s' % ('PASS - service library removed, no result produced'
                                  if ok_verdict else 'FAIL'))
        rc = 0 if ok_verdict else 1
    finally:
        kill_all()
        restore_lib()
        print('restored Calc_Service_KRS', flush=True)
    return rc


if __name__ == '__main__':
    sys.exit(main())