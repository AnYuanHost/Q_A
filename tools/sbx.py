# -*- coding: utf-8 -*-
"""Small helper: drive the dbg sandbox through the web plugin channel."""
import base64
import json
import struct
import sys
import time
import urllib.error
import urllib.request

URL = 'http://127.0.0.1:3789/api/v1/plugins/sandbox/command'

# HTTP_PROXY on this host points at a local bridge that hijacks localhost
# (same reason curl needs --noproxy '*'); an explicit empty ProxyHandler
# keeps every request on the loopback path.
_OPENER = urllib.request.build_opener(urllib.request.ProxyHandler({}))


def call(cmd, args, timeout=280, tries=3):
    body = json.dumps({'command': cmd, 'args': args}).encode()
    last = None
    for _ in range(tries):
        req = urllib.request.Request(URL, data=body,
                                     headers={'Content-Type': 'application/json'})
        try:
            return json.load(_OPENER.open(req, timeout=timeout))
        except urllib.error.HTTPError as e:
            last = 'HTTP %s' % e.code
            time.sleep(1.0)
        except Exception as e:
            last = str(e)
            time.sleep(1.0)
    raise SystemExit('call failed: %s %s' % (cmd, last))


def payload(r):
    return (r.get('data') or {}).get('payload') or {}


def dec(v):
    raw = base64.b64decode(v['data'])
    sz = v.get('size')
    if sz == 4:
        return struct.unpack('<I', raw[:4])[0]
    if sz == 1:
        return raw[0]
    try:
        return raw.decode('utf-8').rstrip('\0')
    except Exception:
        return raw.hex()


def varval(r, name):
    for v in payload(r).get('vars') or []:
        if v.get('name') == name:
            return dec(v)
    return None


def arm(sid='dbg'):
    return call('inspireStart', {'id': sid}, timeout=280)


def reg(name, stem=None, sid='dbg'):
    return call('taskRegister', {'id': sid, 'name': name, 'stem': stem or name})


def post(name, args=None, count=1, sid='dbg'):
    a = {'id': sid, 'name': name, 'count': count}
    if args is not None:
        a['args'] = args
    return call('taskPost', a)


def step(sid='dbg', n=1):
    r = None
    for _ in range(n):
        r = call('step', {'id': sid})
    return r


def counts(r):
    q = payload(r).get('qflow') or {}
    return {c.get('state'): c.get('count') for c in (q.get('counts') or [])}


if __name__ == '__main__':
    cmd = sys.argv[1]
    if cmd == 'step':
        print(json.dumps(counts(step()), ensure_ascii=False))
    elif cmd == 'post':
        print(payload(post(sys.argv[2], [int(x) for x in sys.argv[3:]] or None)))