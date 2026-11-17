# -*- coding: utf-8 -*-
"""五期：用内核 ws.sol.compile 校验 .lan/.pi 示例的语法。

注意参数语义（与 tools/_calc_compile_dbg.py 一致）：
  - lan / pi 传的是**相对仓库根的文件路径**，不是内容流；
  - 还需 kbFolder + kbOffset 指定归档目标知识库。
"""
import sys, os, glob
sys.path.insert(0, 'tools')
import svc

DIR = 'KRS/ImGui_KRS/examples'
# 归档目标：借用 Calc_KRS 的偏移段做纯语法校验（不真正归档则不写盘）
KB = {'kbFolder': r'..\..\KRS\Calc_KRS', 'kbOffset': 0x0E0000}


def compile_one(lan_path):
    base = lan_path[:-4]
    name = os.path.basename(base)
    # 转成内核期望的相对路径形式（..\..\KRS\ImGui_KRS\examples\Xxx）
    rel = '..\\..\\' + lan_path.replace('/', '\\')
    relbase = rel[:-4]
    p = {'lan': relbase + '.lan', 'pi': relbase + '.pi', 'name': name}
    p.update(KB)
    r = svc.call('ws.sol.compile', p, timeout=180, quiet=True)
    return r[0], r[1]


def main():
    files = sorted(glob.glob(os.path.join(DIR, '*.lan')))
    if not files:
        print('未找到 .lan 示例')
        return 1
    fail = 0
    for f in files:
        name = os.path.basename(f)
        try:
            ok, pay = compile_one(f)
        except Exception as e:
            print('FAIL %-20s 异常: %s' % (name, e))
            fail += 1
            continue
        s = str(pay)
        detail = '' if ok else s[:200]
        if not ok:
            fail += 1
        print(('PASS ' if ok else 'FAIL ') + name.ljust(20) + detail)
    print()
    print('总判定:', 'PASS' if fail == 0 else ('FAIL %d 个' % fail))
    return 0 if fail == 0 else 1


if __name__ == '__main__':
    sys.exit(main())