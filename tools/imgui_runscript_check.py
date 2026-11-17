# -*- coding: utf-8 -*-
"""六期验收：用 imgui.runscript 让 .lan 脚本驱动真实执行。

关键：name 参数是**相对运行目录（x64/Release）的路径**，
daemon 的 cwd 是 x64/Release，故仓库根的 KRS 是 ..\..\KRS\...
"""
import sys
sys.path.insert(0, 'tools')
import svc

BS = chr(92)
CASES = [
    'CounterWindow',
    'FormInput',
    'ListPanel',
    'LayoutDemo',
    # 期八新增：Checkbox / SliderInt / SliderFloat 此前没有任何端到端用例，
    # 脚本路径下这三个原语只填了 2 个参数槽，第三槽起恒取默认值。
    'WidgetsDemo',
    # 期九：控件交互闭环（注入鼠标按下/松开，验证 Button 的 Range 真的变真）
    'InteractDemo',
    # 期九：Checkbox 点击翻转 / Slider 拖动改值（各自独立的交互路径）
    'CheckboxInteract',
    'SliderInteract',
]


def run_one(stem, frames=2):
    rel = '..' + BS + '..' + BS + 'KRS' + BS + 'ImGui_KRS' + BS + 'examples' + BS + stem + '.lan'
    r = svc.call('imgui.runscript', {'name': rel, 'frames': frames},
                 timeout=180, quiet=True)
    return r[0], str(r[1])


def parse(s):
    """抽 {map, ok, val} 三元组。"""
    import re
    SUF = chr(92) + 'x00'
    pat = re.compile(
        r"\(3, b'map" + re.escape(SUF) + r"'\), \(3, b'([^']*?)" + re.escape(SUF) + r"'\)\]\), "
        r"\(4, \[\(3, b'ok" + re.escape(SUF) + r"'\), \(2, (\d+)\)\]\), "
        r"\(4, \[\(3, b'val" + re.escape(SUF) + r"'\), \(2, (\d+)\)\]\)"
    )
    return pat.findall(s)


def main():
    fail = 0
    for stem in CASES:
        ok, raw = run_one(stem)
        rows = parse(raw)
        print('=== %s (rpc ok=%s) ===' % (stem, ok))
        if not rows:
            print('  解析失败，原始前 300：', raw[:300])
            fail += 1
            continue
        bad = [m for m, o, v in rows if o != '1']
        for m, o, v in rows:
            print('  %s %-28s val=%s' % ('OK  ' if o == '1' else 'FAIL', m, v))
        if bad:
            fail += 1
            print('  => FAIL（%d 步失败）' % len(bad))
        else:
            print('  => PASS（%d 步全成功）' % len(rows))
        print()
    print('总判定:', 'PASS' if fail == 0 else ('FAIL %d 个' % fail))
    return 0 if fail == 0 else 1


if __name__ == '__main__':
    sys.exit(main())