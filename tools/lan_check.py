# -*- coding: utf-8 -*-
"""按解析器的真实语义检查 .lan 节点行（算子 / [Domain] / Range / 状态词）。

背景（本轮实测）：`ws.sol.compile` 的 `stage_lan` 极少给出可用的错误位置。
`FstreamConstructSolutionSerialFunction` 的顺序是**固定**的：
    StringToStream >> MapInformation      (算子)
    FstreamConstructSolutionInformation   (Domain) —— 只有以 '(' 开头才被当作参数组
    FstreamConstructSolutionInformation   (Range)
    JumpSpace + EOFTest                   —— 位置不够就 throw
    FstreamConstructSolutionNodeState     (状态词)
所以「算子 / 输出名 / 状态词」三行简写会被依次读成 算子/Domain=输出名 /
Range=状态词 / 状态词=下一行，在任意位置都会失败（文件末尾同样）。

用法：python -X utf8 tools/lan_check.py [文件...]   （缺省检查 KRS/Data/KRS_Solution/*.lan）
"""
import glob
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'KRS', 'Data', 'KRS_Solution')
STATES = {'Tractable', 'Pending', 'Untractable', 'TraUntractable'}
STRUCT = {'{', '}', '[', ']', ']['}


def _toks(path):
    """切成 (行号, 词元)；结构标记单独保留，供扫描器定位块边界。"""
    out = []
    for no, raw in enumerate(open(path, encoding='utf-8-sig', errors='replace'), 1):
        t = raw.strip()
        if t:
            out.append((no, t))
    return out


def check(path):
    problems = []
    toks = _toks(path)
    # 去掉结构标记，只留内容词元（块边界不参与节点判断）
    body = [x for x in toks if x[1] not in STRUCT]
    i = 0
    while i < len(body):
        no, tok = body[i]
        if tok in STATES or tok.startswith('('):
            i += 1
            continue
        j = i + 1
        if j >= len(body):
            problems.append((no, tok, '文件在算子后结束'))
            break
        dom = body[j][1]
        if dom.startswith('('):
            depth = dom.count('(') - dom.count(')')
            k = j
            while depth > 0 and k + 1 < len(body):
                k += 1
                depth += body[k][1].count('(') - body[k][1].count(')')
            j = k + 1
        if j >= len(body):
            problems.append((no, tok, '缺输出名/状态词'))
            break
        rng_no, rng = body[j]
        if rng in STATES:
            # 三行简写：算子 / 输出 / 状态。范例里 NewOrderedPair、CopyElement X、
            # PutPairFirstElement a b 都是这种形态（解析器把输出读成 Domain、
            # 状态读成 Range，再读下一个词作状态词）——合法，不是错误。
            if j + 1 < len(body) and body[j + 1][1] in STATES:
                i = j + 2
            else:
                problems.append((no, tok, '三行简写但下一行不是状态词'))
                i = j
            continue
        if j + 1 >= len(body) or body[j + 1][1] not in STATES:
            nxt = body[j + 1][1] if j + 1 < len(body) else 'EOF'
            problems.append((rng_no, rng, '输出名后不是状态词（读到 %r）' % nxt))
            i = j
        else:
            i = j + 2
    return problems


def main():
    files = sys.argv[1:] or sorted(glob.glob(os.path.join(SRC, '*.lan')))
    bad = 0
    for p in files:
        probs = check(p)
        for no, tok, msg in probs:
            print('%s:%d  %s  —— %s' % (os.path.basename(p), no, tok, msg))
        if probs:
            bad += 1
    print('检查 %d 个文件，%d 个有问题' % (len(files), bad))
    return 0 if bad == 0 else 1


if __name__ == '__main__':
    sys.exit(main())