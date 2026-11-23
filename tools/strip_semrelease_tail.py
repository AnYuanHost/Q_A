# -*- coding: utf-8 -*-
"""把方案脚本里的 BootstrapSemRelease 收尾节点剥离掉（逻辑已移到自举侧）。

背景：链尾释放（`BootstrapSemRelease`）原本由**每个方案自己**在图2 末尾声明，
103 个文件重复同样的四行，还要各自声明 `SemK<Stem>` / `SemRel<Stem>` 两个参数。
现在改为自举负责：构建成功时登记"本链节点集合"，引擎泵尾判定全部落定后统一
释放（BootstrapSemWatchChain / BootstrapSemSweepReleases）。脚本不再出现该节点。

用法：
  python -X utf8 tools/strip_semrelease_tail.py --check     # 只体检，不改
  python -X utf8 tools/strip_semrelease_tail.py             # 应用
"""
import glob
import os
import re
import sys

SOL = os.path.join('KRS', 'Data', 'KRS_Solution')
NODE = 'BootstrapSemRelease'


def strip_lan(text):
    """删掉 BootstrapSemRelease 的 4 行节点块（名字/域/输出/状态）。

    返回 (新文本, 被删的输出名集合, 跳过的原因或 None)。
    """
    lines = text.split('\n')
    out = []
    removed_outs = set()
    skipped = None
    i = 0
    while i < len(lines):
        cur = lines[i].strip()
        if cur == NODE:
            block = [lines[i + k] if i + k < len(lines) else '' for k in range(4)]
            dom = block[1].strip()
            outs = block[2].strip()
            if not dom.startswith('(') or not outs:
                skipped = 'block-shape'
                out.extend(block)
                i += 4
                continue
            removed_outs.add(outs)
            # 吞掉节点前的空行，避免留下连续空行
            while out and out[-1].strip() == '':
                out.pop()
            i += 4
            continue
        out.append(lines[i])
        i += 1
    return '\n'.join(out), removed_outs, skipped


def param_names_of(node_domain):
    m = re.findall(r'\(([^)]*)\)', node_domain)
    if not m:
        return []
    return m[0].split()


def strip_pi(text, candidates):
    """删掉只服务于被删节点的参数行（SemK*/SemRel*）。"""
    kept, removed = [], []
    for line in text.split('\n'):
        tok = line.split()
        if tok and tok[0] in candidates:
            removed.append(tok[0])
            continue
        kept.append(line)
    return '\n'.join(kept), removed


def check_text(text):
    if text.count('{') != text.count('}'):
        return 'brace-unbalanced'
    if text.count('[') != text.count(']'):
        return 'bracket-unbalanced'
    if NODE in text:
        return 'still-has-node'
    return None


def main():
    dry = '--check' in sys.argv
    lans = sorted(glob.glob(os.path.join(SOL, '*.lan')))
    changed = 0
    problems = []
    for lp in lans:
        raw = open(lp, encoding='utf-8', errors='surrogateescape').read()
        if NODE not in raw and 'SemK' not in raw and 'SemRel' not in raw:
            continue
        new, outs, skipped = strip_lan(raw)
        if skipped:
            problems.append((lp, skipped))
            continue
        if new == raw:
            continue
        # 收集 SemK / SemRel 参数名（来自 .pi；若 .pi 缺就当空）
        pp = lp[:-4] + '.pi'
        pi_raw = open(pp, encoding='utf-8', errors='surrogateescape').read() if os.path.exists(pp) else ''
        cand = set()
        for name in outs:
            cand.add(name)
        for line in pi_raw.split('\n'):
            tok = line.split()
            if tok and (tok[0].startswith('SemK') or tok[0].startswith('SemRel')):
                # 只删仍然没人用的（下面按 .lan 全文再判一次）
                cand.add(tok[0])
        unused = {c for c in cand if c not in re.sub(r'(?m)^\s*' + NODE + r'$', '', new)}
        pi_new, removed_pi = strip_pi(pi_raw, unused)
        bad = check_text(new)
        if bad:
            problems.append((lp, bad))
            continue
        if not dry:
            open(lp, 'w', encoding='utf-8', errors='surrogateescape').write(new)
            if pi_raw and pi_new != pi_raw:
                open(pp, 'w', encoding='utf-8', errors='surrogateescape').write(pi_new)
        changed += 1
        print('  %-46s -node[%s] -pi%s' % (
            os.path.basename(lp), ','.join(sorted(outs)) or '-',
            ('[' + ','.join(removed_pi) + ']') if removed_pi else '[]'))
    print('\n%s %d 个方案' % ('待改' if dry else '已改', changed))
    if problems:
        print('跳过/异常 %d 个：' % len(problems))
        for p, why in problems[:20]:
            print('   %-46s %s' % (os.path.basename(p), why))
    return 0


if __name__ == '__main__':
    sys.exit(main())