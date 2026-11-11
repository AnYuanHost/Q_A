# -*- coding: utf-8 -*-
"""计算器端到端（HTTP 表单通道版）：验证核心前端弹窗所走的 API。

链路：POST /api/v1/plugins/sandbox/command {inspireStart,taskPost,step}
      GET /api/v1/forms → POST /api/v1/forms/submit|cancel|dismiss
用法：python tools/calc_e2e_http.py [expr] [base-url] [sandbox-id]
"""
import json
import sys
import time
import urllib.request

EXPR = sys.argv[1] if len(sys.argv) > 1 else '3+4'
BASE = sys.argv[2] if len(sys.argv) > 2 else 'http://localhost:3789'
SBX = sys.argv[3] if len(sys.argv) > 3 else 'dbg'
DIRKEY = 'sandbox:' + SBX


def http(path, body=None, timeout=60):
    url = BASE + path
    data = None
    headers = {}
    if body is not None:
        data = json.dumps(body).encode('utf-8')
        headers['Content-Type'] = 'application/json'
    req = urllib.request.Request(url, data=data, headers=headers,
                                 method='POST' if body is not None else 'GET')
    with urllib.request.urlopen(req, timeout=timeout) as r:
        j = json.loads(r.read().decode('utf-8'))
    if not j.get('ok'):
        raise RuntimeError(j.get('error') or 'request failed')
    return j['data']


def plugin(cmd, args=None, timeout=90):
    r = http('/api/v1/plugins/sandbox/command',
             {'command': cmd, 'args': dict({'id': SBX}, **(args or {}))}, timeout)
    if isinstance(r, dict) and r.get('ok') is False:
        raise RuntimeError(r.get('err') or 'plugin failed')
    return r.get('payload', r) if isinstance(r, dict) else r


def forms():
    return http('/api/v1/forms').get('forms', [])


def main():
    print('inspireStart →', plugin('inspireStart'))
    tl = plugin('taskList')
    names = [it.get('name') for it in tl.get('items', [])]
    print('taskList → code=%s count=%d' % (tl.get('code'), len(names)))
    if 'CalculatorStart' not in names:
        print('FAIL: CalculatorStart 不在字典')
        return 2
    print('taskPost →', plugin('taskPost', {'name': 'CalculatorStart', 'count': 1}))

    answered = set()
    input_seen = False
    result = None
    for i in range(3000):
        try:
            plugin('step', timeout=30)
        except Exception as e:  # noqa: BLE001
            print('step %d err %r' % (i, e))
            time.sleep(0.1)
            continue
        for f in forms():
            key = (f['dirKey'], f['seq'])
            if key in answered:
                continue
            if f['dirKey'] != DIRKEY:
                continue
            if f['kind'] == 'result':
                vals = [(x.get('label') or x.get('name'), x.get('value')) for x in f['fields']]
                print('RESULT form #%d step=%d %s' % (f['seq'], i, vals))
                result = f
                http('/api/v1/forms/dismiss', {'dirKey': f['dirKey'], 'seq': f['seq']})
                answered.add(key)
            else:
                print('INPUT  form #%d step=%d %r' % (f['seq'], i, f['fields']))
                r = http('/api/v1/forms/submit',
                         {'dirKey': f['dirKey'], 'seq': f['seq'], 'value': EXPR})
                print('  submit →', r)
                input_seen = True
                answered.add(key)
        if result is not None:
            break
        if i % 50 == 0:
            print('..step %d' % i)

    print('=' * 60)
    print('input form  :', 'OK' if input_seen else 'MISSING')
    if result is None:
        print('result form : MISSING')
        return 4
    val = None
    for x in result['fields']:
        if (x.get('label') or '').lower() == 'answer':
            val = x.get('value')
    print('Answer      : %r (expect %s)' % (val, EXPR))
    return 0 if val == str(eval(EXPR)) else 3


if __name__ == '__main__':
    sys.exit(main())
