# -*- coding: utf-8 -*-
"""问答流图维护知识库：把 QuestionFlowMaintain / QuestionFlowMaintainSource 归档进
`QuestionFlowMaintain_KRS`（entry=66204, context=70）。

背景（本轮实测结论）：
  - 该库的 **context 是 70**，不是 67（67 属于「范式三段论知识库」entry=66200）。
    早先按 ctx=67 归档，`EntryForArchive` 按 context 反查 kbase.list 命中的是
    别人的库 → 写入位置错、或直接落进 `archive_failed` 分支。
  - `ws.sol.compile` 的 `stage_lan` 失败与 `( )` 空括号、CRLF、BOM 都无关
    （三者已实测排除）：先编译自己的 `.lan` 作为基线，再对目标方案逐个归档。

用法：python -X utf8 tools/qfm_archive.py [--check]
"""
import contextlib
import io
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'KRS', 'Data', 'KRS_Solution')
KB_FOLDER = os.path.join('..', '..', 'KRS', 'QuestionFlowMaintain_KRS')

LIB = {'kbFolder': KB_FOLDER, 'kbOffset': 4259840, 'entry': 66204, 'context': 70}
JOBS = ['QuestionFlowMaintainSource', 'QuestionFlowMaintain']


def q(op, p, t=240):
    with contextlib.redirect_stdout(io.StringIO()):
        return epi.call(op, p, timeout=t, verbose=False)


def main():
    check = '--check' in sys.argv
    # 基线：用一个已知能归档的方案验证 ws.sol.compile 通路本身可用
    okb, payb, errb = q('ws.sol.compile', dict(LIB, name='AssistEcho',
                                               lan=os.path.join(SRC, 'AssistEcho.lan'),
                                               pi=os.path.join(SRC, 'AssistEcho.pi')))
    print('baseline AssistEcho compile:', okb, payb if not okb else 'ok', errb)
    if not okb:
        print('!! 基线就失败 —— 不是方案脚本的问题，先查 ws.sol.compile 通路')
        return 2
    if check:
        return 0

    bad = 0
    for nm in JOBS:
        prm = dict(LIB, name=nm,
                   lan=os.path.join(SRC, nm + '.lan'),
                   pi=os.path.join(SRC, nm + '.pi'))
        okc, payc, errc = q('ws.sol.compile', prm)
        if not okc:
            print('%-32s compile FAIL %s %s' % (nm, errc, payc))
            bad += 1
            continue
        oka, paya, erra = q('ws.sol.archive', prm, t=300)
        print('%-32s archive=%s %s %s' % (nm, oka, paya if not oka else '', erra))
        if not oka:
            bad += 1
    okl, payl, _ = q('ws.sol.list', {'context': 70})
    sols = (payl or {}).get('solutions') or []
    print('ws.sol.list ctx=70 ->', [(s.get('name'), s.get('archiveSI')) for s in sols])
    return 0 if bad == 0 else 1


if __name__ == '__main__':
    sys.exit(main())