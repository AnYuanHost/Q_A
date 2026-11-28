# -*- coding: utf-8 -*-
"""驱动一个脚本方案端到端跑完：物化 → 注册 → 投递 → 泵步 → 读变量。

为什么不复用 `_calc_drive3.py`：那份写死了 Calculator 的键表与表单回执，
每次新建验证都要改它，最后变成一堆近似副本。这里只留三件事——写文件、
泵轮次、读活值——其余都从命令行参数来。

用法：
  python -X utf8 tools/kb_case_drive.py --stem Foo --lan Foo.lan --pi Foo.pi \
      --steps 400 [--vars] [--name Foo]

`--lan/--pi` 给的是 `KRS/Data/KRS_Solution/` 下的**文件名**，不是路径。
"""
import argparse
import glob
import json
import os
import shutil
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# QA_DRIVE_ROOT：双环境验证用。打包树里跑同一套驱动时，方案源文件、沙盒
# 目录、交换目录都在这棵树内；指错根就拿不到打包副本的真实回归
# （实测用仓库根驱动打包实例：交换目录对不上，inspire.start 直接超时）。
RUN_ROOT = os.environ.get('QA_DRIVE_ROOT') or ROOT
SANDBOX = os.path.join(RUN_ROOT, '前端网页', 'app', 'data', 'sandbox', 'dbg')
if not os.path.isdir(os.path.join(RUN_ROOT, '前端网页')):
    SANDBOX = os.path.join(RUN_ROOT, 'webapp', 'app', 'data', 'sandbox', 'dbg')
# QA_DRIVE_EXCHANGE：直接指定交换目录。打包实例的交换目录在**包根**的
# KRS\Service_Exchange（不是 sandbox/dbg 下那份，那份只在系统调试启动器
# 拉起沙盒时才有），所以打包验证必须显式给这个变量，靠猜路径会落到一个
# 不存在的目录上，表现为 register 直接报 No such file or directory。
_EXPLICIT_EX = os.environ.get('QA_DRIVE_EXCHANGE')
os.environ['SVC_EXCHANGE_DIR'] = _EXPLICIT_EX or os.path.join(SANDBOX, 'KRS', 'Service_Exchange')
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import svc  # noqa: E402

svc.REQD = os.path.join(svc.EX, 'requests')
svc.RSPD = os.path.join(svc.EX, 'responses')

SRC = os.path.join(RUN_ROOT, 'KRS', 'Data', 'KRS_Solution')


def call(op, params=None, timeout=60):
    try:
        return svc.call(op, params or {}, timeout=timeout)
    except Exception as e:  # noqa: BLE001
        return False, str(e)


def sync(stem):
    """Copy the sources into the sandbox solution dir.

    The sandbox compiles from its own `KRS/Data/KRS_Solution`, so editing the
    repo copy alone changes nothing the kernel can see. This is the single most
    common reason a "fix" appears not to have taken effect.
    """
    dst = os.path.join(SANDBOX, 'KRS', 'Data', 'KRS_Solution')
    os.makedirs(dst, exist_ok=True)
    n = 0
    for ext in ('.lan', '.pi'):
        s = os.path.join(SRC, stem + ext)
        if not os.path.exists(s):
            continue
        shutil.copyfile(s, os.path.join(dst, stem + ext))
        n += 1
    return n


def _jbytes(o):
    if isinstance(o, (bytes, bytearray)):
        return o.decode('utf-8', 'replace').replace(chr(0), '')
    return str(o)


def pump(key, steps, name=None):
    ok, pay = call('sandbox.inspire.start', {}, timeout=120)
    print('inspire.start ok=%s' % ok, flush=True)
    ok, pay = call('sandbox.task.register', {'name': name or key, 'stem': key},
                   timeout=120)
    print('register %-24s ok=%s %s' % (key, ok, str(pay)[:80]), flush=True)
    if not ok:
        return False
    ok, pay = call('sandbox.task.post', {'name': name or key, 'count': 1},
                   timeout=60)
    print('post ok=%s %s' % (ok, str(pay)[:80]), flush=True)
    for i in range(steps):
        ok, pay = call('sandbox.step', {}, timeout=120)
        if not ok:
            print('step FAILED @%d %s' % (i, str(pay)[:160]), flush=True)
            return False
        if i % 50 == 0:
            print('  ..step %d' % i, flush=True)
    return True


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--stem', required=True)
    ap.add_argument('--name', default=None)
    ap.add_argument('--steps', type=int, default=300)
    ap.add_argument('--vars', action='store_true')
    ap.add_argument('--flow', action='store_true')
    a = ap.parse_args()

    n = sync(a.stem)
    print('synced %d files for %s' % (n, a.stem), flush=True)
    ok = pump(a.stem, a.steps, a.name)

    if a.vars:
        ok2, pay = call('sandbox.vars', {}, timeout=60)
        print('--- vars ---', flush=True)
        # 变量值里带 bytes（流的原始字节），json 默认不能序列化——
        # 之前直接把整个 --vars 输出打崩，看不到任何变量。
        print(json.dumps(pay, ensure_ascii=False, default=_jbytes)[:6000],
              flush=True)
    if a.flow:
        ok2, pay = call('inspect.flow', {}, timeout=60)
        print('--- flow ---', flush=True)
        print(json.dumps(pay, ensure_ascii=False, default=_jbytes)[:4000], flush=True)

    log = os.path.join(SANDBOX, 'x64', 'Release', 'daemon_err.log')
    if _EXPLICIT_EX:
        log = os.path.join(os.path.dirname(_EXPLICIT_EX), '..', 'x64',
                           'Release', 'daemon_err.log')
    if os.path.exists(log):
        print('--- daemon_err tail (%s) ---' % log, flush=True)
        with open(log, 'rb') as f:
            f.seek(0, 2)
            f.seek(max(0, f.tell() - 4000))
            txt = f.read().decode('utf-8', 'replace')
        print(txt[-4000:], flush=True)
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())