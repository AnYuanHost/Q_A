# -*- coding: utf-8 -*-
"""Calculator 端到端：投递 CalculatorStart → 泵步 → 输入表单回执 → 结果表单断言。

用法：python tools/calc_e2e_run.py [expr] [--exchange <dir>]
默认 expr=3+4，交换目录取沙盒 dbg。
"""
import os
import sys
import struct
import glob
import time

EXPR = '3+4'
for a in sys.argv[1:]:
    if a.startswith('--exchange='):
        pass
    elif not a.startswith('--'):
        EXPR = a

EXCH = os.environ.get('SVC_EXCHANGE_DIR') or os.path.join(
    os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
    '前端网页', 'app', 'data', 'sandbox', 'dbg', 'KRS', 'Service_Exchange')
os.environ['SVC_EXCHANGE_DIR'] = EXCH
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import svc  # noqa: E402

FORMS = os.path.join(EXCH, 'forms')
RCPTS = os.path.join(EXCH, 'receipts')
MAGIC_RCPT = 0x51435250
VERSION = 1
T_EMPTY, T_BOOL, T_UINT, T_STREAM, T_ORDER = 0, 1, 2, 3, 4


def decode(b, pos=0):
    tag = b[pos]; pos += 1
    if tag == T_EMPTY:
        return ('E', None), pos
    if tag == T_BOOL:
        return ('B', b[pos] != 0), pos + 1
    if tag == T_UINT:
        return ('U', struct.unpack_from('<I', b, pos)[0]), pos + 4
    if tag == T_STREAM:
        n = struct.unpack_from('<I', b, pos)[0]; pos += 4
        return ('S', b[pos:pos + n].decode('utf-8', 'replace').rstrip('\x00')), pos + n
    if tag == T_ORDER:
        n = struct.unpack_from('<I', b, pos)[0]; pos += 4
        out = []
        for _ in range(n):
            v, pos = decode(b, pos)
            out.append(v)
        return ('O', out), pos
    raise ValueError('bad tag %d' % tag)


def read_form(path):
    b = open(path, 'rb').read()
    v, _ = decode(b, 8)
    return v


def stream_pkg(s):
    bs = s.encode('utf-8')
    return bytes([T_STREAM]) + struct.pack('<I', len(bs)) + bs


def uint_pkg(v):
    return bytes([T_UINT]) + struct.pack('<I', v)


def order_pkg(items):
    return bytes([T_ORDER]) + struct.pack('<I', len(items)) + b''.join(items)


def write_rcpt(seq, value):
    os.makedirs(RCPTS, exist_ok=True)
    data = (struct.pack('<II', MAGIC_RCPT, VERSION) +
            order_pkg([uint_pkg(seq), stream_pkg(value)]))
    tmp = os.path.join(RCPTS, '%d.rcpt.tmp' % seq)
    with open(tmp, 'wb') as f:
        f.write(data)
    os.replace(tmp, os.path.join(RCPTS, '%d.rcpt' % seq))


def form_title(v):
    try:
        return v[1][0][1]
    except Exception:
        return ''


def main():
    for d in (FORMS, RCPTS):
        os.makedirs(d, exist_ok=True)
        for p in glob.glob(os.path.join(d, '*')):
            try:
                os.remove(p)
            except OSError:
                pass

    ok, pay = svc.call('sandbox.task.post',
                       {'name': 'CalculatorStart', 'count': 1},
                       timeout=30, quiet=True)
    print('post CalculatorStart ok=%s' % ok, flush=True)
    if not ok:
        print('payload=%r' % (pay,), flush=True)
        return 2

    answered = set()
    input_form = None
    result_form = None
    for i in range(3000):
        try:
            ok, pay = svc.call('sandbox.step', {}, timeout=20, quiet=True)
        except Exception as e:  # noqa: BLE001
            print('step %d err %r' % (i, e), flush=True)
            time.sleep(0.05)
            continue
        for p in sorted(glob.glob(os.path.join(FORMS, '*.form')),
                        key=lambda x: int(os.path.basename(x).split('.')[0])):
            seq = int(os.path.basename(p).split('.')[0])
            if seq in answered:
                continue
            try:
                v = read_form(p)
            except Exception as e:  # noqa: BLE001
                print('form seq=%d decode-err %r' % (seq, e), flush=True)
                answered.add(seq)
                continue
            title = form_title(v)
            if title == 'CalcResult':
                result_form = (seq, v)
                print('RESULT form seq=%d step=%d %r' % (seq, i, v), flush=True)
            else:
                input_form = (seq, v)
                print('INPUT form seq=%d step=%d %r' % (seq, i, v), flush=True)
                write_rcpt(seq, EXPR)
                print('  receipt seq=%d val=%r' % (seq, EXPR), flush=True)
            answered.add(seq)
        if result_form is not None:
            break
        if i % 50 == 0:
            print('..step %d' % i, flush=True)

    print('=' * 60, flush=True)
    if input_form:
        print('input form  :', input_form[1], flush=True)
    else:
        print('input form  : MISSING', flush=True)
    if result_form:
        print('result form :', result_form[1], flush=True)
        try:
            val = result_form[1][1][1][1][1][1][1][1]
        except Exception:
            val = None
        print('Answer      : %r (expect %s)' % (val, EXPR), flush=True)
        return 0 if val == str(eval(EXPR)) else 3
    print('result form : MISSING', flush=True)
    return 4


if __name__ == '__main__':
    sys.exit(main())
