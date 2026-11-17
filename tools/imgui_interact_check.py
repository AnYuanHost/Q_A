# -*- coding: utf-8 -*-
"""期九验收：控件交互闭环 —— 注入鼠标，验证 Button 的 Range 真的变真。

关键：imgui 的点击需要「按下 + 抬起」跨两次 NewFrame 才能成立，
且命中测试按屏幕坐标。因此单靠 .lan 顺序执行一次 Button 是不会成立的
（Button 在被调用的当帧就返回当时的点击态）。
本脚本直接驱动 runscript 的两组变体，用 val 的 bit30 观测点击是否成立。
"""
import sys
sys.path.insert(0, 'tools')
import svc
import re

BS = chr(92)
SUF = BS + 'x00'
PAT = re.compile(
    r"\(3, b'map" + re.escape(SUF) + r"'\), \(3, b'([^']*?)" + re.escape(SUF) + r"'\)\]\), "
    r"\(4, \[\(3, b'ok" + re.escape(SUF) + r"'\), \(2, (\d+)\)\]\), "
    r"\(4, \[\(3, b'val" + re.escape(SUF) + r"'\), \(2, (\d+)\)\]\)"
)


def run(stem, frames=2):
    rel = '..' + BS + '..' + BS + 'KRS' + BS + 'ImGui_KRS' + BS + 'examples' + BS + stem + '.lan'
    r = svc.call('imgui.runscript', {'name': rel, 'frames': frames},
                 timeout=180, quiet=True)
    return r[0], PAT.findall(str(r[1]))


def main():
    ok, rows = run('InteractDemo')
    print('=== InteractDemo (rpc ok=%s) ===' % ok)
    if not rows:
        print('  解析失败')
        return 1
    hit = None
    for m, o, v in rows:
        iv = int(v)
        flag = (iv & 0x40000000) != 0
        print('  %s %-18s val=%-12s rangeTrue=%s' % ('OK  ' if o == '1' else 'FAIL', m, v, flag))
        if m == 'ImGuiButton':
            hit = flag
    print()
    print('Button Range 为真:', hit)
    return 0


if __name__ == '__main__':
    sys.exit(main())