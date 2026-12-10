# -*- coding: utf-8 -*-
"""把仓库的 Debug DLL 同步进沙盒（与 `_sb_sync_kernel.py` 配对使用）。

## 为什么必须单独一个脚本

`Service_Base.vcxproj` / `Bootstrap_Base.vcxproj` 的四个配置里，
**只有 `Debug|x64` 是 DynamicLibrary**，其余都是 Application：

    Debug|Win32    -> Application
    Release|Win32  -> Application
    Debug|x64      -> DynamicLibrary    ← 唯一的 DLL 来源
    Release|x64    -> Application       ← exe

于是沙盒的实际形态是「Release exe + Debug DLL」：exe 每次 Release 构建都会更新，
而 DLL 需要显式 `-p:Configuration=Debug` 才会重编。`_sb_sync_kernel.py`
只拷 exe、不拷 DLL，结果就是**改了 `Bootstrap_Base` / `Service_Base` 的代码，
沙盒里执行的一直是旧 DLL**——日志里连新加的打印都看不到。

排查这个问题花掉的轮次，比它本身值得的多。判据只有一条：

    grep -a -c '<你新加的日志前缀>' _dbgcase/x64/Release/Service_Base.dll

grep 不到，就说明改动不在执行路径上。

## 它做什么

1. 对指定工程跑 `MSBuild -p:Configuration=Debug -p:Platform=x64`；
2. 把产物 DLL 拷进沙盒的 `x64/Release/`（沙盒把 exe 与 dll 放同一目录）；
3. 拷完再 grep 一次新前缀，把结果打出来——**同步没成功要当场可见**。

## 用法

    python -X utf8 tools/_sb_sync_dlls.py --probe "CT] ch="
    python -X utf8 tools/_sb_sync_dlls.py --proj Service_Base --proj Bootstrap_Base

只重建不拷：`--no-copy`；只拷不重建：`--no-build`。
"""
import argparse
import os
import re
import shutil
import subprocess
import sys

ROOT = r'D:\AGI\Q_A\AI0001\Q_A'
MSBUILD = (r'C:\Program Files\Microsoft Visual Studio\18\Community'
           r'\MSBuild\Current\Bin\MSBuild.exe')
SANDBOX = os.path.join(ROOT, '_dbgcase', 'x64', 'Release')

# 默认只同步 Bootstrap_Base。
#
# `Service_Base.dll` 的新 Debug 产物**放进去沙盒就起不来**（5 秒内
# `kernel not ready`，`[RL] s5` 之后直接退）：它依赖调试版 CRT，
# 与 Release `Service_Base.exe` 的运行库不匹配。而只换
# `Bootstrap_Base.dll`（同样是 Debug、同样依赖调试 CRT）却能正常跑——
# 差别在于 exe 自己也导出同名符号，`Service_Base.dll` 与它的冲突更直接。
#
# 所以当前可用的组合是固定的一条：
#     Release Service_Base.exe
#   + 旧 Service_Base.dll（11-20）
#   + 新 Debug Bootstrap_Base.dll   ← 代码改动靠这一份生效
#
# 真正要改 `Service_Base` 里的逻辑（例如捕获器在
# `Bootstrap_Base` 之外的部分），必须先把构建链统一，见
# `kernel-runtime-logic` 里「沙盒跑的是 Release exe + 旧 Debug DLL」一节。
DEFAULT_PROJS = ('Bootstrap_Base',)


def build(proj):
    """按 Debug|x64 配置构建单个工程；返回 (ok, 产物路径或 None)。"""
    vcx = os.path.join(ROOT, proj, proj + '.vcxproj')
    if not os.path.isfile(vcx):
        return False, None
    cmd = [MSBUILD, vcx, '-p:Configuration=Debug', '-p:Platform=x64',
           '-m', '-v:m']
    r = subprocess.run(cmd, capture_output=True, text=True, errors='replace')
    if r.returncode != 0:
        tail = '\n'.join((r.stdout or '').splitlines()[-15:])
        print('  build FAIL %s\n%s' % (proj, tail))
        return False, None
    # 产物在 <proj>/x64/Debug/<proj>.dll
    out = os.path.join(ROOT, proj, 'x64', 'Debug', proj + '.dll')
    if not os.path.isfile(out):
        print('  build ok but no dll at %s' % out)
        return False, None
    return True, out


def has_literal(path, literal):
    """二进制里是否含该字面量（bytes 直接查，避免编码问题）。"""
    try:
        with open(path, 'rb') as f:
            return literal.encode('utf-8', 'replace') in f.read()
    except OSError:
        return False


def sync_one(proj, do_build=True, do_copy=True):
    src = os.path.join(ROOT, proj, 'x64', 'Debug', proj + '.dll')
    if do_build:
        ok, built = build(proj)
        if not ok:
            return False
        src = built
    if not os.path.isfile(src):
        print('  missing %s' % src)
        return False
    if not do_copy:
        print('  skip-copy %s' % os.path.basename(src))
        return True
    if not os.path.isdir(SANDBOX):
        print('  sandbox dir absent, run dbg_case_run.py once first')
        return False
    dst = os.path.join(SANDBOX, proj + '.dll')
    shutil.copyfile(src, dst)
    print('  %-22s %8d B -> sandbox' % (os.path.basename(dst), os.path.getsize(dst)))
    return True


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--proj', action='append', default=None,
                    help='工程名，可重复；默认 Service_Base + Bootstrap_Base')
    ap.add_argument('--probe', default=None,
                    help='同步后要在 DLL 里 grep 到的新日志字面量')
    ap.add_argument('--no-build', action='store_true')
    ap.add_argument('--no-copy', action='store_true')
    a = ap.parse_args()

    projs = a.proj or list(DEFAULT_PROJS)
    bad = 0
    for p in projs:
        print('== %s ==' % p)
        if not sync_one(p, not a.no_build, not a.no_copy):
            bad += 1

    if a.probe:
        print('== probe %r ==' % a.probe)
        for p in projs:
            dll = os.path.join(SANDBOX, p + '.dll')
            if not os.path.isfile(dll):
                continue
            hit = has_literal(dll, a.probe)
            print('  %-24s %s' % (p + '.dll', 'PRESENT' if hit else 'ABSENT'))
            if not hit:
                bad += 1

    print('OK' if bad == 0 else 'FAIL %d' % bad)
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())