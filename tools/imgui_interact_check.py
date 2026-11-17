# -*- coding: utf-8 -*-
"""期九验收：控件交互闭环。

覆盖两类交互，都要看到**控件返回值真的变化**，而不只是「调用成功」：
  Button   点击（按下帧 + 松开帧）           → Range 由 false 变 true
  Checkbox 点击（按下帧 + 松开帧）           → 勾选态由 0 变 1
  Slider   按下并停在目标 x 坐标             → 当前值由初值变为按比例折算值

判定依据：Service 侧 AddStep 把控件返回态编进 val 的 bit30
（bit30 = 本次控件返回为真），因此脚本层可直接观测。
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
BIT30 = 0x40000000


def run(stem, frames=2):
    rel = '..' + BS + '..' + BS + 'KRS' + BS + 'ImGui_KRS' + BS + 'examples' + BS + stem + '.lan'
    r = svc.call('imgui.runscript', {'name': rel, 'frames': frames},
                 timeout=180, quiet=True)
    return r[0], PAT.findall(str(r[1]))


def show(stem, rows):
    print('=== %s ===' % stem)
    for m, o, v in rows:
        iv = int(v)
        print('  %s %-22s val=%-12s ret=%s'
              % ('OK  ' if o == '1' else 'FAIL', m, v, (iv & BIT30) != 0))


def slider_val(v):
    """bit29 标记「本步有数值返回值」，位 20..27 存放其低 8 位。"""
    iv = int(v)
    if iv & 0x20000000:
        return (iv >> 20) & 0xFF
    return None


def main():
    fail = 0

    # 1) Button：最后一次 Button 应返回真
    ok, rows = run('InteractDemo')
    show('InteractDemo (Button)', rows)
    btns = [int(v) & BIT30 for m, o, v in rows if m == 'ImGuiButton']
    if not ok or not btns or btns[-1] == 0:
        print('  => FAIL（Button 点击未成立，rets=%s）' % btns)
        fail += 1
    else:
        print('  => PASS（Button 点击成立：%s）' % btns)
    print()

    # 2) Checkbox：最后一次 Checkbox 应返回真（勾选态翻转）
    ok, rows = run('CheckboxInteract')
    show('CheckboxInteract (Checkbox)', rows)
    chks = [int(v) & BIT30 for m, o, v in rows if m == 'ImGuiCheckbox']
    if not ok or not chks or chks[-1] == 0:
        print('  => FAIL（Checkbox 未翻转，rets=%s）' % chks)
        fail += 1
    else:
        print('  => PASS（Checkbox 勾选态翻转：%s）' % chks)
    print()

    # 3) Slider：按下并停在目标 x 后，值应不等于初值
    ok, rows = run('SliderInteract')
    show('SliderInteract (SliderInt)', rows)
    sls = [slider_val(v) for m, o, v in rows if m == 'ImGuiSliderInt']
    sls = [x for x in sls if x is not None]
    if not ok or not sls:
        print('  => FAIL（Slider 无可读值）')
        fail += 1
    elif sls[-1] == 30:
        print('  => FAIL（Slider 值仍为初值 30，拖动未生效）')
        fail += 1
    else:
        print('  => PASS（Slider 值由初值 30 变为 %d，序列 %s）' % (sls[-1], sls))
    print()

    print('总判定:', 'PASS' if fail == 0 else ('FAIL %d 项' % fail))
    return 0 if fail == 0 else 1


if __name__ == '__main__':
    sys.exit(main())