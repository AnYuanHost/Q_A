#!/usr/bin/env python3
"""对齐全库静态自检（alignment lint）。

对应 `.devin/rules/alignment.md` 里**可自动化**的条款。
跑这个脚本不能证明代码正确，但能拦住历史上真实发生过的那几类错。

用法：
    python -X utf8 tools/align_check.py          # 只报问题
    python -X utf8 tools/align_check.py -v       # 附带统计

退出码：0 = 无问题；1 = 有问题（可用于提交前钩子）。
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# 只扫这些目录下的 .cpp/.h，跳过构建产物与前端副本
SCAN_DIRS = [
    'Service_Base', 'Solution', 'Bootstrap_Base', 'KRS_Base', 'KRS_Lib',
    'E_S_M', 'Polling_Base', 'Math', 'Intentionality', 'ESM_Manage',
    'Thread_Base', 'Language', 'Language_IO', 'Fast_CMD', 'Workshop_Base',
    'DL_KRS', 'I_O', 'Dictionaries_CMD', 'Constant_Base',
]
SKIP_DIRS = {'dist', '_dbgcase', '_semtest', '_semtest2', 'x64', '.git',
             'node_modules', '_krs_bak'}

# ── 条款 3：单位对齐 ────────────────────────────────────────────
# GetEleOrderSize 已除过 sizeof(Element)，再除一次是错的
RE_DOUBLE_DIV = re.compile(r'GetEleOrderSize\s*\(([^()]*(?:\([^()]*\))?[^()]*)\)\s*/\s*sizeof\s*\(\s*Element\s*\)')

# ── 条款 4：赋值语义 ───────────────────────────────────────────
# 浅绑定（|= 一个共享结构）之后紧跟 Release 该槽，等于释放对方
RE_SHALLOW_BIND = re.compile(r'GetEleOrder\s*\(\s*(\w+)\s*,\s*([\w:]+)\s*\)\s*\|=\s*GetEleOrder\s*\(\s*\w+\s*,\s*([\w:]+)\s*\)')
RE_RELEASE_SLOT = re.compile(r'ReleaseElementFunction\s*\(\s*\w+\s*,\s*GetEleOrder\s*\(\s*(\w+)\s*,\s*([\w:]+)\s*\)\s*\)')

# ── 条款 1：改槽号的痕迹 ───────────────────────────────────────
# 对 Domain/结构 直接下标取槽（而不是用常量名），可疑
RE_MAGIC_SLOT = re.compile(r'GetEleOrder\s*\(\s*Domain\s*,\s*(\d+)\s*\)')

WARN = []
INFO = []


def iter_files():
    for d in SCAN_DIRS:
        base = os.path.join(ROOT, d)
        if not os.path.isdir(base):
            continue
        for dirpath, dirnames, filenames in os.walk(base):
            dirnames[:] = [x for x in dirnames if x not in SKIP_DIRS]
            for fn in filenames:
                if fn.endswith(('.cpp', '.h')):
                    yield os.path.join(dirpath, fn)


def rel(p):
    return os.path.relpath(p, ROOT).replace('\\', '/')


def read_text(p):
    try:
        with open(p, 'rb') as f:
            raw = f.read()
    except OSError:
        return None
    for enc in ('utf-8', 'gb18030', 'latin-1'):
        try:
            return raw.decode(enc)
        except UnicodeDecodeError:
            continue
    return None


def check_double_div(path, text):
    for m in RE_DOUBLE_DIV.finditer(text):
        line = text[:m.start()].count('\n') + 1
        WARN.append((rel(path), line,
                     '单位重复换算：GetEleOrderSize 已返回元素个数，不能再 / sizeof(Element)'))


def check_shallow_release(path, text):
    """同一个 (对象, 槽) 先被 |= 浅绑定到**另一个活体元素**，随后又被 Release。

    只对非字面量源报警：`|= 1`、`|= 3` 这类是现建的临时值，
    不共享任何缓冲，释放它是安全的。
    """
    binds = {}
    for m in RE_SHALLOW_BIND.finditer(text):
        obj, slot, src = m.group(1), m.group(2).strip(), m.group(3).strip()
        if re.fullmatch(r'\d+', src):
            continue
        binds.setdefault((obj, slot), []).append((text[:m.start()].count('\n') + 1, src))
    for m in RE_RELEASE_SLOT.finditer(text):
        obj, slot = m.group(1), m.group(2).strip()
        line = text[:m.start()].count('\n') + 1
        for bline, src in binds.get((obj, slot), []):
            if bline < line:
                WARN.append((rel(path), line,
                             '浅绑定后 Release：%s[%s] |= %s 于第 %d 行，'
                             '此处的 ReleaseElementFunction 释放的是 %s 本身'
                             % (obj, slot, src, bline, src)))
                break


def check_magic_slot(path, text):
    for m in RE_MAGIC_SLOT.finditer(text):
        line = text[:m.start()].count('\n') + 1
        INFO.append((rel(path), line,
                     'Domain[%s] 用字面量下标取槽；改槽号前须先量 GetEleOrderSize(Domain)'
                     % m.group(1)))


def main():
    verbose = '-v' in sys.argv
    nfiles = 0
    for p in iter_files():
        text = read_text(p)
        if text is None:
            continue
        nfiles += 1
        check_double_div(p, text)
        check_shallow_release(p, text)
        check_magic_slot(p, text)

    for t in WARN:
        print('WARN  %s:%d  %s' % t)
    if verbose:
        for t in INFO:
            print('INFO  %s:%d  %s' % t)
        print('\n扫描文件 %d 个；WARN %d 条；INFO %d 条' % (nfiles, len(WARN), len(INFO)))
    return 1 if WARN else 0


if __name__ == '__main__':
    sys.exit(main())