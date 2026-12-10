# -*- coding: utf-8 -*-
"""沙盒 daemon 单点验证：对指定交换目录发一条 op，打印真实响应。

为什么不走前端插件：前端 `sandbox.load` 先要复制 1.3GB KRS、再拉 web，
一轮分钟级，且会污染主交换目录。这里只验证**协议层与 op 分派**，
交换目录由 `SVC_EXCHANGE_DIR` 显式指定（tools/svc.py 读它），
与主内核完全隔离。

用法：
  python -X utf8 tools/sandbox_probe.py <交换目录> <op> [params-json]

例：
  python -X utf8 tools/sandbox_probe.py D:\\AGI\\Q_A\\_sandbox_audit\\KRS\\Service_Exchange sandbox.status
"""
import json
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        return 2
    exdir = sys.argv[1]
    op = sys.argv[2]
    params = json.loads(sys.argv[3]) if len(sys.argv) > 3 else {}

    # svc.py 在 import 时读 SVC_EXCHANGE_DIR，必须先设再导入
    os.environ['SVC_EXCHANGE_DIR'] = exdir
    import svc

    t0 = time.time()
    try:
        # svc.call 自己会打印一行摘要，返回值是 (ok, payload) ——它并不统一
        # 三件套，这里两种形状都接住，避免"验证脚本自己失败"误导判断。
        r = svc.call(op, params, timeout=180)
    except Exception as e:
        print('op=%s  异常: %r' % (op, e))
        return 1
    dt = time.time() - t0
    if isinstance(r, (tuple, list)) and len(r) == 3:
        ok, pay, err = r
    elif isinstance(r, (tuple, list)) and len(r) == 2:
        ok, pay = r
        err = ''
    else:
        ok, pay, err = bool(r), r, ''
    print('op=%s  %.2fs  ok=%s  err=%s' % (op, dt, ok, err))
    print(svc.show(pay)[:4000] if hasattr(svc, 'show') else pay)
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())