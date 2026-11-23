# -*- coding: utf-8 -*-
"""沙盒闭环诊断代理（插件命令 API 的薄封装 + 有序探针）。

为什么需要它：系统调试的每一步（inspire.start / register / post / step）
都会改动驻留引擎状态，靠人手在前端点按钮无法复现「同一序列、可回放」的
失败。这里把序列固化成脚本，逐 op 打印 code / err / 耗时，并在关键点
抓 daemon.log 尾部指纹，便于把「哪一段断」变成日志事实。

用法（默认 3789 开发树、沙盒 case1）：
  python -X utf8 tools/sandbox_probe.py log --tail 20000
  python -X utf8 tools/sandbox_probe.py start
  python -X utf8 tools/sandbox_probe.py inspire --attach 1
  python -X utf8 tools/sandbox_probe.py tasks
  python -X utf8 tools/sandbox_probe.py loop --name ParadigmSyllogismCaseView --rounds 8
  python -X utf8 tools/sandbox_probe.py e2e            # 完整序列 + 日志快照
"""
import json
import sys
import time
import urllib.request

PORT = 3789
SB = 'case1'


def api(name, args=None, timeout=180):
    body = json.dumps({'command': name, 'args': args or {}}).encode('utf-8')
    req = urllib.request.Request(
        'http://127.0.0.1:%d/api/v1/plugins/sandbox/command' % PORT,
        data=body, headers={'Content-Type': 'application/json'}, method='POST')
    opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))
    t0 = time.time()
    try:
        with opener.open(req, timeout=timeout) as r:
            j = json.loads(r.read().decode('utf-8'))
    except Exception as e:  # 传输层失败也要可见（超时/连接断开）
        return {'ok': False, 'error': 'transport: %s' % e,
                'ms': int((time.time() - t0) * 1000)}
    j['ms'] = int((time.time() - t0) * 1000)
    return j


def show(tag, j, codes=('code',)):
    if j.get('ok'):
        d = j.get('data')
        p = d.get('payload') if isinstance(d, dict) and 'payload' in d else d
        if isinstance(p, dict):
            keep = {k: p.get(k) for k in codes if k in p}
            extra = ''
            if 'items' in p:
                extra = ' items=%d' % len(p.get('items') or [])
            if 'vars' in p:
                extra += ' vars=%d' % len(p.get('vars') or [])
            if 'chains' in p:
                extra += ' chains=%s' % (p.get('chains'),)
            print('%-12s ok=%s %s%s  (%dms)' % (tag, j['ok'], keep, extra, j.get('ms', 0)))
            return p
        print('%-12s ok=%s data=%r (%dms)' % (tag, j['ok'], d, j.get('ms', 0)))
        return d
    print('%-12s FAIL ok=%s err=%s (%dms)' % (tag, j['ok'], j.get('error'), j.get('ms', 0)))
    return None


def code_of(p):
    if isinstance(p, dict):
        try:
            return int(p.get('code', -1))
        except (TypeError, ValueError):
            return -1
    return -1


def dump_log(mark=None, tail=8000):
    j = api('log', {'id': SB, 'tail': tail})
    if not j.get('ok'):
        print('log FAIL', j)
        return ''
    txt = (j.get('data') or {}).get('log') or ''
    if mark:
        print('--- daemon.log（从 %r 起）---' % mark)
        k = txt.rfind(mark)
        if k >= 0:
            txt = txt[k:]
        else:
            print('（未找到标记 %r，输出尾部）' % mark)
    print(txt[-tail:])
    return txt


def op_inspire(attach):
    j = api('inspireStart', {'id': SB})
    p = show('inspire', j)
    return code_of(p)


def op_tasks():
    j = api('taskList', {'id': SB})
    p = show('task.list', j)
    items = (p or {}).get('items') or []
    for it in items[:25]:
        print('   %-28s si=%s dict=%s' % (it.get('name'), it.get('si'), it.get('dict')))
    return items


def op_register(name, stem=None):
    j = api('taskRegister', {'id': SB, 'name': name, 'stem': stem or name})
    return code_of(show('register', j))


def op_post(name, count=1):
    j = api('taskPost', {'id': SB, 'name': name, 'count': count})
    return code_of(show('post', j))


def op_step(n=1):
    p = None
    for i in range(n):
        j = api('step', {'id': SB}, timeout=120)
        p = show('step#%d' % (i + 1), j)
    return p


def op_vars():
    j = api('vars', {'id': SB})
    p = show('vars', j)
    vs = {}
    for it in (p or {}).get('vars') or []:
        if isinstance(it, dict) and it.get('name') is not None:
            vs[it['name']] = it.get('value')
    return vs


def e2e(name='ParadigmSyllogismCaseView', rounds=8, attach=1):
    print('== start ==')
    show('start', api('start', {'id': SB}, timeout=120))
    print('== step0 (daemon 就绪探针) ==')
    api('inspireStart', {'id': SB})
    dump_log('[IST]')
    print('== inspire attach=%d ==' % attach)
    c = op_inspire(attach)
    dump_log('[IST]')
    if c != 1:
        print('inspire code=%s —— 停在这里，先修 start' % c)
        return 2
    print('== task.list ==')
    items = op_tasks()
    dump_log('[BST]')
    print('== register/post/step ==')
    op_register(name)
    op_post(name)
    print('== steps ==')
    op_step(rounds)
    dump_log('[STPF]')
    vs = op_vars()
    print('关键变量：')
    for k in ('Match', 'FormFields', 'FormReady', 'Report', 'Verdict',
              'Derivable', 'FigureCode', 'MoodCode'):
        if k in vs:
            print('   %-12s = %r' % (k, vs[k]))
    return 0


def main():
    global PORT, SB
    argv = sys.argv[1:]
    if '--port' in argv:
        PORT = int(argv[argv.index('--port') + 1])
    if '--id' in argv:
        SB = argv[argv.index('--id') + 1]
    cmd = argv[0] if argv else 'e2e'

    def num(flag, default):
        return int(argv[argv.index(flag) + 1]) if flag in argv else default

    if cmd == 'log':
        dump_log(None, num('--tail', 8000))
    elif cmd == 'start':
        show('start', api('start', {'id': SB}, timeout=180))
    elif cmd == 'stop':
        show('stop', api('stop', {'id': SB}, timeout=180))
    elif cmd == 'reset':
        show('reset', api('reset', {'id': SB}, timeout=900))
    elif cmd == 'inspect':
        print(json.dumps(api('inspect', {'id': SB}), ensure_ascii=False)[:4000])
    elif cmd == 'inspire':
        print('code=%s' % op_inspire(num('--attach', 1)))
    elif cmd == 'tasks':
        op_tasks()
    elif cmd == 'register':
        nm = argv[argv.index('--name') + 1] if '--name' in argv else 'ParadigmSyllogismCaseView'
        print('code=%s' % op_register(nm, argv[argv.index('--stem') + 1] if '--stem' in argv else None))
    elif cmd == 'post':
        nm = argv[argv.index('--name') + 1] if '--name' in argv else 'ParadigmSyllogismCaseView'
        print('code=%s' % op_post(nm, num('--count', 1)))
    elif cmd == 'step':
        op_step(num('--rounds', 1))
    elif cmd == 'vars':
        print(json.dumps(op_vars(), ensure_ascii=False))
    elif cmd == 'loop':
        nm = argv[argv.index('--name') + 1] if '--name' in argv else 'ParadigmSyllogismCaseView'
        return e2e(nm, num('--rounds', 8), num('--attach', 1))
    elif cmd == 'e2e':
        return e2e(argv[argv.index('--name') + 1] if '--name' in argv else 'ParadigmSyllogismCaseView',
                   num('--rounds', 8), num('--attach', 1))
    else:
        print(__doc__)
    return 0


if __name__ == '__main__':
    sys.exit(main() or 0)