# -*- coding: utf-8 -*-
"""解析 imgui.smoke 的返回：抽 step / ok / val 三元组。

str(bytes) 中 NUL 显示为字面反斜杠 + x00（两个字符），故用 SUF 拼接正则。
"""
import sys, re
sys.path.insert(0, 'tools')
import svc

SUF = chr(92) + 'x00'


def run(frames=3, window=0):
    params = {'frames': frames}
    if window:
        params['window'] = window
    r = svc.call('imgui.smoke', params, timeout=180, quiet=True)
    s = str(r[1])
    # 每个日志项： (4, [(3, b'step\x00'), (3, b'STEP\x00')]), (4, [(3, b'ok\x00'), (2, N)]), (4, [(3, b'val\x00'), (2, M)])
    pat = re.compile(
        r"\(3, b'step" + re.escape(SUF) + r"'\), \(3, b'([A-Za-z]+)" + re.escape(SUF) + r"'\)\]\), "
        r"\(4, \[\(3, b'ok" + re.escape(SUF) + r"'\), \(2, (\d+)\)\]\), "
        r"\(4, \[\(3, b'val" + re.escape(SUF) + r"'\), \(2, (\d+)\)\]\)"
    )
    rows = pat.findall(s)
    return r[0], rows, s


def report(tag, frames, window):
    ok, rows, raw = run(frames, window)
    print('=== %s (frames=%d, window=%d) ===' % (tag, frames, window))
    if not rows:
        print('解析失败，原始串前 500：')
        print(raw[:500])
        return False
    allok = True
    for step, o, v in rows:
        mark = 'OK  ' if o == '1' else 'FAIL'
        if o != '1':
            allok = False
        print('  %s %-10s ok=%s val=%s' % (mark, step, o, v))
    # 期望三个步骤都 ok，且 Frames 的 val == frames
    framesVal = [int(v) for st, o, v in rows if st == 'Frames']
    if framesVal and framesVal[0] != frames:
        print('  FAIL Frames 计数不符：期望 %d 实得 %d' % (frames, framesVal[0]))
        allok = False
    print('  => %s' % ('PASS' if allok else 'FAIL'))
    print()
    return allok


if __name__ == '__main__':
    a = report('headless', 3, 0)
    b = report('真窗口', 5, 1)
    print('总判定:', 'PASS' if (a and b) else 'FAIL')
    sys.exit(0 if (a and b) else 1)