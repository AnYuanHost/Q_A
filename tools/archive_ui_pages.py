# -*- coding: utf-8 -*-
"""把运行界面的 6 个方案归档到「界面框架知识库」（UiFrame_KRS）。

为什么换库：ImGuiCore_KRS 的 984 个槽只能装约 65 个方案（每个方案 1 根 +
14 伴随对象），而 KRS_Solution 里有 148 个方案，反复测试已把它用满，
归档直接报 archive_si_unavailable。UiFrame_KRS（entry 66195 / ctx 61 /
offset 0x3C0000）的 984 个槽全空，正好装这批 UI 方案。
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ui_sandbox_drive as D

CTX = 61
FOLDER = r'..\..\KRS\UiFrame_KRS'
OFFSET = 0x3C0000

NAMES = ['UiAppRun', 'UiPageDash', 'UiPageKbase', 'UiPageSols', 'UiPageWork', 'UiPageDashOne']

if __name__ == '__main__':
    D.start()
    sis = {}
    for nm in NAMES:
        ok, si = D.archive_retry(nm, context=CTX, folder=FOLDER, offset=OFFSET)
        print('ARCH %-14s ok=%s si=%d' % (nm, ok, si))
        if ok:
            sis[nm] = si
    for nm, si in sis.items():
        D.register(nm, si)
    print('DONE', len(sis), 'of', len(NAMES))