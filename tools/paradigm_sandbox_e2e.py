# -*- coding: utf-8 -*-
"""范式库端到端验证（沙盒 dbg）：重置沙盒 → 投递范式方案 → 步进 → 读变量。

为什么这样验：三库在开发树/打包侧只证到"可枚举、可归档"；范式是否真的能被
**执行**（启发占位被替换成 Math 库的方案、UInt 计算出正确结果）必须在驻留引擎里
跑一轮。沙盒（`前端网页/app/data/sandbox/dbg`）是唯一可无窗口运行的引擎实例：
插件命令 `reset` 会把仓库 KRS 整份重拷进去（含新三库与 `.lan/.pi`），
`loadTask` 负责 inspire.start → task.register → task.post → 首帧 step。

用法：
  python -X utf8 tools/paradigm_sandbox_e2e.py                 # 默认 dbg
  python -X utf8 tools/paradigm_sandbox_e2e.py --port 3789
  python -X utf8 tools/paradigm_sandbox_e2e.py --no-reset      # 复用已同步的沙盒
"""
import json, sys, time, urllib.request

PORT = 3789
SB = 'dbg'


def cmd(name, args=None, timeout=300):
    body = json.dumps({'command': name, 'args': args or {}}).encode('utf-8')
    req = urllib.request.Request(
        'http://127.0.0.1:%d/api/v1/plugins/sandbox/command' % PORT, data=body,
        headers={'Content-Type': 'application/json'}, method='POST')
    opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))
    with opener.open(req, timeout=timeout) as r:
        j = json.loads(r.read().decode('utf-8'))
    if not j.get('ok'):
        raise SystemExit('%s 失败: %s' % (name, j.get('error')))
    return j.get('data')


def vars_of(d):
    out = {}
    for it in (d or {}).get('vars') or []:
        if isinstance(it, dict) and it.get('name') is not None:
            out[it['name']] = it.get('value')
    return out


def run_case(name, expect, rounds=6, attach=1):
    print('\n== %s ==' % name)
    r = cmd('loadTask', {'id': SB, 'name': name, 'attach': attach}, timeout=300)
    print('  loadTask ok=%s' % r.get('ok'))
    v = vars_of(r)
    for i in range(rounds):
        st = cmd('step', {'id': SB}, timeout=120)
        v.update(vars_of(st))
        if all(k in v for k in expect):
            break
    got = {k: v.get(k) for k in expect}
    print('  期望 %s' % expect)
    print('  实得 %s' % got)
    return got


def main():
    global PORT
    if '--port' in sys.argv:
        PORT = int(sys.argv[sys.argv.index('--port') + 1])
    if '--no-reset' not in sys.argv:
        print('== 重置沙盒 %s（重拷仓库 KRS → 新三库与脚本进沙盒）==' % SB)
        r = cmd('reset', {'id': SB}, timeout=600)
        print('  reset ok=%s' % r.get('ok'))
        time.sleep(1)

    # 1) 范式 → 具体库：启发占位替换到 MathUIntAdd，3+4 应得 7
    g1 = run_case('ParadigmArithStep', {'OperandResult': 7})
    # 2) 良构判据：W1=1,W3=1 其余 0 → Mask = 1+4 = 5，Ok = false
    g2 = run_case('ParadigmWellFormed', {'Mask': 5, 'Ok': 0})

    bad = 0
    if g1.get('OperandResult') != 7:
        print('FAIL ParadigmArithStep 期望 OperandResult=7，实得 %r' % g1.get('OperandResult'))
        bad += 1
    if g2.get('Mask') != 5:
        print('FAIL ParadigmWellFormed 期望 Mask=5，实得 %r' % g2.get('Mask'))
        bad += 1
    print('\n%s' % ('全部通过' if not bad else 'FAIL %d 项' % bad))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())