# -*- coding: utf-8 -*-
"""Q_A service-exchange client with full payload decode (svc.py truncates)."""
import os, sys, json, time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import svc


def to_py(p):
    tag, c = p
    if tag == 0:
        return None
    if tag in (1, 2):
        return c
    if tag == 3:
        b = c.rstrip(b'\0')
        try:
            return b.decode('utf-8')
        except UnicodeDecodeError:
            return 'hex:' + b.hex()
    items = [to_py(x) for x in c]
    def ispair(x):
        return isinstance(x, list) and len(x) == 2 and isinstance(x[0], str)
    if items and all(ispair(x) for x in items):
        return {x[0]: x[1] for x in items}
    return items


_LAST_SEQ = 0


def _next_seq():
    global _LAST_SEQ
    s = int(time.time() * 1000) % 1000000000 + 1
    if s <= _LAST_SEQ:
        s = _LAST_SEQ + 1
    _LAST_SEQ = s
    return s


def call(op, params=None, timeout=60, verbose=True):
    seq = _next_seq()
    rp = os.path.join(svc.REQD, '%d.req' % seq)
    sp = os.path.join(svc.RSPD, '%d.rsp' % seq)
    for f in (rp, sp):
        try:
            os.remove(f)
        except OSError:
            pass
    with open(rp + '.tmp', 'wb') as f:
        f.write(svc.encode_req(seq, op, params))
    os.replace(rp + '.tmp', rp)
    t0 = time.time()
    while time.time() - t0 < timeout:
        if os.path.exists(sp):
            time.sleep(0.05)
            with open(sp, 'rb') as f:
                buf = f.read()
            try:
                os.remove(sp)
            except OSError:
                pass
            s, ok, pay, err = svc.decode_rsp(buf)
            emsg = err[1].rstrip(b'\0').decode('utf-8', 'replace') if err[1] else ''
            paypy = to_py(pay)
            ms = (time.time() - t0) * 1000
            if verbose:
                print('%s -> ok=%s err=%s (%.0fms)' % (op, ok, emsg, ms))
                print(json.dumps(paypy, ensure_ascii=False, indent=1)[:4000])
            return ok, paypy, emsg
        time.sleep(0.1)
    print('%s -> TIMEOUT' % op)
    return False, None, 'timeout'


if __name__ == '__main__':
    op = sys.argv[1]
    params = json.loads(sys.argv[2]) if len(sys.argv) > 2 else {}
    call(op, params)
