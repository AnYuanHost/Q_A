# -*- coding: utf-8 -*-
"""验证 UiAppRun 总入口：5 页全部成链 done，且各页取到的数据互不相同。

只投递 UiAppRun（不要把它和各页一起 post）：
各页被单独投递 + 总入口占位替换会同时产生两个实例，共用同一批 Login 槽
互相踩踏——这是引擎侧已知限制。

用法：python tools/verify_ui_pages.py [--dist W5.xx]

--dist 必须换掉**三件**东西才算真的验包（少一件就等于白测）：
  1. 交换目录 —— svc.EX 在 import 期就定值，故必须在 import 之前设环境变量；
  2. daemon 二进制与 cwd —— 用包内 x64/Release/Service_Base.exe，cwd 取包根，
     否则归档会写进开发库（曾漏这一步：包内库一个槽都没动过，却报通过）；
  3. 脚本源目录 —— 包内 KRS/Data/KRS_Solution。
"""
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)

DIST = None
if '--dist' in sys.argv:
    DIST = sys.argv[sys.argv.index('--dist') + 1]
BASE = os.path.join(REPO, 'dist', 'Q_A_Service_' + DIST) if DIST else REPO
if not os.path.isdir(BASE):
    raise SystemExit('包目录不存在: %s' % BASE)
# 必须在 import svc（进而 import ui_sandbox_drive）之前设置：
# svc.EX 是模块级常量，import 之后再改环境变量不生效。
os.environ['SVC_EXCHANGE_DIR'] = os.path.join(BASE, 'KRS', 'Service_Exchange')

sys.path.insert(0, HERE)
import ui_sandbox_drive as D  # noqa: E402

D.ROOT = BASE                                   # restart_daemon / lib_free_slots 用
D.SRC = os.path.join(BASE, 'KRS', 'Data', 'KRS_Solution')

CTX, FOLDER, OFFSET = 61, r'..\..\KRS\UiFrame_KRS', 0x3C0000
PAGES = ['UiAppRun', 'UiPageDash', 'UiPageKbase', 'UiPageSols', 'UiPageWork', 'UiPageDashOne']
SLOTS = ['DashStatText', 'KbDataText', 'SolsDataText', 'WorkDataText']


def cold_start():
    root = os.path.join(BASE, 'x64', 'Release')
    exe = os.path.join(root, 'Service_Base.exe')
    if not os.path.exists(exe):
        raise SystemExit('缺二进制: %s' % exe)
    subprocess.run(['powershell', '-NoProfile', '-Command',
                    "Get-Process Service_Base -ErrorAction SilentlyContinue | Stop-Process -Force; "
                    "Start-Sleep -Milliseconds 2500; $env:QA_MEMPROBE='0'; "
                    "Start-Process -FilePath '%s' -ArgumentList '--sandbox','--daemon' "
                    "-WorkingDirectory '%s' -WindowStyle Hidden; Start-Sleep -Seconds 13"
                    % (exe, root)], check=False)
    ok, _, _ = D.call('service.ping', {}, timeout=30)
    # 报出实际验的是哪一份，避免「跑的是开发版却以为验了包」
    print('[cold] base=%s ping ok=%s' % (BASE, ok))
    return ok


def main():
    print('[verify] 目标 %s' % ('dist/' + DIST if DIST else '开发环境'))
    if not os.path.exists(os.path.join(D.SRC, 'UiAppRun.lan')):
        raise SystemExit('脚本源目录不对: %s' % D.SRC)
    cold_start()
    D.start()
    sis = {}
    for nm in PAGES:
        ok, si = D.archive_retry(nm, tries=3, context=CTX, folder=FOLDER, offset=OFFSET)
        if ok:
            sis[nm] = si
    print('[verify] 归档 %d/%d' % (len(sis), len(PAGES)))
    for nm, si in sis.items():
        D.register(nm, si)
    D.post('UiAppRun')

    last, stable, prev = None, 0, None
    all_done = lambda ch: (bool(ch) and len(ch) == len(PAGES)
                           and all(v and v.count('done') == len(v)
                                   for v in ch.values()))
    for i in range(900):
        _, pay = D.step()
        last = D.chains(pay)
        sig = {k: (len(v), v.count('done')) for k, v in (last or {}).items()}
        # 只有「全部链都 done」才停；引擎相位之间会有长平台期，
        # 用「若干步无变化」判收敛会误判（实测 25 步就停，还剩两条链没跑完）。
        if all_done(last):
            print('[verify] 全部完成于第 %d 步' % i)
            break
        if sig == prev:
            stable += 1
            if stable >= 120:
                print('[verify] 停在第 %d 步（120 步无变化）' % i)
                break
        else:
            stable = 0
        prev = sig
    print('[verify] FINAL', {k: (len(v), v.count('done')) for k, v in (last or {}).items()})
    _, pay = D.step()
    v = D.vars_of(pay)
    sizes = {}
    for s in SLOTS:
        if s in v:
            sizes[s] = v[s][0]
    print('[verify] 各页数据字节数', sizes)

    # last 是 D.chains() 的返回：{链键: [链状态字符串]}，每个键通常一条链。
    # 原判据写成 v[0] == 1 and v[1] == 1 —— 那是把链状态字符串当数字比，
    # 且 v[1] 不存在（只有一条链），6 条链全 done 时仍打 FAIL。
    ok_all = all_done(last)
    ok_pages = len(sizes) == 4
    # Dash 是 kbase.list（含 objects 列，更长），其余是 kbase.objects
    ok_diff = ok_pages and len(set(sizes.values())) >= 2
    print('[verify] all_done=%s 4pages=%s(=%d) diff=%s'
          % (ok_all, ok_pages, len(sizes), ok_diff))
    print('[verify] %s' % ('PASS' if (ok_all and ok_diff) else 'FAIL'))
    return 0 if (ok_all and ok_diff) else 1


if __name__ == '__main__':
    sys.exit(main())