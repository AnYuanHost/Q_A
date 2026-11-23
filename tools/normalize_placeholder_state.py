# -*- coding: utf-8 -*-
"""把"方案占位节点"的状态统一成 `Untractable`（不再用 `TraUntractable`）。

判据（唯一、可机械判定）：图2 里某个节点的名字在 `KRS/Data/KRS_Solution/`
下**存在同名 .lan** —— 说明它是别的方案的占位（构建期/捕获期要被替换），
不是本地算子。

为什么要 Untractable：`TraUntractable` 是"待前驱"——前驱一就绪引擎就会把它
提升为 `Tractable` 并按算子名去找实现，找不到就原地重试（实测
ParadigmSyllogismCaseQuery 在 tractable/wait 之间反复跳、链永不推进）。
`Untractable` 表示"本地不可执行"，只等占位替换，语义正确。

原生算子（如 CopyElement / BootstrapSemRelease）保持原状态不动。

用法：
  python -X utf8 tools/normalize_placeholder_state.py --check
  python -X utf8 tools/normalize_placeholder_state.py
"""
import glob
import os
import re
import sys

SOL = os.path.join('KRS', 'Data', 'KRS_Solution')
STATES = ('Tractable', 'Pending', 'Untractable', 'TraUntractable')


def blocks(lines):
    """按顶层 { } 分块，返回 [(start_idx, end_idx)]（不含花括号行）。"""
    out, depth, start = [], 0, None
    for i, ln in enumerate(lines):
        s = ln.strip()
        if s == '{':
            depth += 1
            if depth == 1:
                start = i + 1
        elif s == '}':
            depth -= 1
            if depth == 0 and start is not None:
                out.append((start, i))
                start = None
    return out


def normalize(path, sol_stems, apply=False):
    raw = open(path, encoding='utf-8', errors='surrogateescape').read()
    lines = raw.split('\n')
    bl = blocks(lines)
    if len(bl) < 2:
        return []
    a, b = bl[1]                      # 第二块 = 图2
    changes = []
    for i in range(a, b):
        name = lines[i].strip()
        if not name or name not in sol_stems:
            continue
        # 后继三行：域 / 输出 / 状态
        j = i + 3
        if j >= b or lines[j].strip() not in STATES:
            continue
        if lines[j].strip() == 'TraUntractable':
            changes.append((name, lines[j].strip(), 'Untractable'))
            if apply:
                lines[j] = lines[j].replace('TraUntractable', 'Untractable')
    if apply and changes:
        open(path, 'w', encoding='utf-8', errors='surrogateescape').write('\n'.join(lines))
    return changes


def native_ops():
    """内核原生算子表（ServiceEngine.cpp 的 SvcPMapTable）。

    判据必须盖过"同名 .lan"：像 `ServiceInspectContexts` 既是一个脚本方案名，
    又是宿主注册的原生算子（`{ "X", &X }`），节点调用的是**算子**而不是占位。
    """
    names = set()
    try:
        src = open(os.path.join('Service_Base', 'h.cpp', 'ServiceEngine.cpp'),
                   encoding='utf-8', errors='replace').read()
        names = set(re.findall(r'\{\s*"([A-Za-z_][A-Za-z0-9_]*)",\s*&', src))
    except OSError:
        pass
    return names


def main():
    apply = '--check' not in sys.argv
    stems = {os.path.basename(p)[:-4] for p in glob.glob(os.path.join(SOL, '*.lan'))}
    stems -= native_ops()
    total, files = 0, 0
    for p in sorted(glob.glob(os.path.join(SOL, '*.lan'))):
        ch = normalize(p, stems, apply)
        if ch:
            files += 1
            total += len(ch)
            print('  %-44s %s' % (os.path.basename(p),
                                  ', '.join('%s' % n for n, _o, _n in ch)))
    print('\n%s %d 个方案 / %d 个占位节点' %
          ('待改' if not apply else '已改', files, total))
    return 0


if __name__ == '__main__':
    sys.exit(main())