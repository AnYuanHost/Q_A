# -*- coding: utf-8 -*-
import os, sys, struct, time
try:
    sys.stdout.reconfigure(encoding='utf-8', errors='replace')
except Exception:
    pass

import os as _o
EX = _o.environ.get('SVC_EXCHANGE_DIR') or os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'KRS', 'Service_Exchange')
REQD = os.path.join(EX, 'requests'); RSPD = os.path.join(EX, 'responses')
MAGIC_REQ = 0x51535251; MAGIC_RSP = 0x51535250; VER = 1

def pkg(tag, content=b''):
    return bytes([tag]) + content
def p_empty(): return pkg(0)
def p_bool(b): return pkg(1, bytes([1 if b else 0]))
def p_uint(n): return pkg(2, struct.pack('<I', n & 0xFFFFFFFF))
def p_stream(s):
    if isinstance(s, str): s = s.encode('utf-8') + b'\0'
    return pkg(3, struct.pack('<I', len(s)) + s)
def p_order(ch): return pkg(4, struct.pack('<I', len(ch)) + b''.join(ch))
def to_pkg(v):
    if v is None: return p_empty()
    if isinstance(v, bool): return p_bool(v)
    if isinstance(v, int): return p_uint(v)
    if isinstance(v, (bytes, bytearray)): return p_stream(bytes(v))
    if isinstance(v, str): return p_stream(v)
    if isinstance(v, (list, tuple)): return p_order([to_pkg(x) for x in v])
    if isinstance(v, dict): return p_order([p_order([p_stream(k), to_pkg(x)]) for k, x in v.items()])
    return p_stream(str(v))

def encode_req(seq, op, params):
    root = p_order([p_uint(seq), p_stream(op),
        p_order([p_order([p_stream(k), to_pkg(v)]) for k, v in (params or {}).items()])])
    return struct.pack('<II', MAGIC_REQ, VER) + root

def decode_pkg(buf, pos):
    tag = buf[pos]; pos += 1
    if tag == 0: return (tag, None), pos
    if tag == 1: v = buf[pos] != 0; return (tag, v), pos + 1
    if tag == 2: return (tag, struct.unpack('<I', buf[pos:pos+4])[0]), pos + 4
    if tag == 3:
        n = struct.unpack('<I', buf[pos:pos+4])[0]; pos += 4
        return (tag, buf[pos:pos+n]), pos + n
    if tag == 4:
        n = struct.unpack('<I', buf[pos:pos+4])[0]; pos += 4
        ch = []
        for _ in range(n):
            p, pos = decode_pkg(buf, pos); ch.append(p)
        return (tag, ch), pos
    raise ValueError('bad tag %d' % tag)

def decode_rsp(buf):
    assert struct.unpack('<I', buf[:4])[0] == MAGIC_RSP, 'bad magic'
    (tag, root), _ = decode_pkg(buf, 8)
    seq, ok, pay, err = root[0][1], root[1][1], root[2], root[3]
    return seq, ok, pay, err

def show(p, ind='  '):
    tag, c = p
    if tag == 3:
        try: return repr(c.rstrip(b'\0').decode('utf-8'))
        except Exception: return 'hex:' + c[:64].hex()
    if tag == 4: return '[' + ', '.join(show(x) for x in c) + ']'
    return repr(c)

def call(op, params=None, timeout=60, quiet=False):
    seq = int(time.time() * 1000) % 100000000 + 1
    rp = os.path.join(REQD, '%d.req' % seq)
    sp = os.path.join(RSPD, '%d.rsp' % seq)
    for f in (rp, sp):
        try: os.remove(f)
        except OSError: pass
    with open(rp + '.tmp', 'wb') as f: f.write(encode_req(seq, op, params))
    os.replace(rp + '.tmp', rp)
    t0 = time.time()
    while time.time() - t0 < timeout:
        if os.path.exists(sp):
            time.sleep(0.05)
            with open(sp, 'rb') as f: buf = f.read()
            try: os.remove(sp)
            except OSError: pass
            s, ok, pay, err = decode_rsp(buf)
            emsg = err[1].rstrip(b'\0').decode('utf-8', 'replace') if err[1] else ''
            if not quiet:
                print('%s -> ok=%s pay=%s err=%s (%.0fms)' % (op, ok, show(pay)[:60000], emsg, (time.time()-t0)*1000))
            return ok, pay
        time.sleep(0.1)
    if not quiet:
        print('%s -> TIMEOUT' % op)
    return False, None

if __name__ == '__main__':
    import json
    op = sys.argv[1]
    params = json.loads(sys.argv[2]) if len(sys.argv) > 2 else {}
    call(op, params)
