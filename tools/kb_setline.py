# -*- coding: utf-8 -*-
"""Replace one physical source line, given the prefix that identifies it.

Writes tab characters and backslash escapes verbatim from a FILE (not from an
inline heredoc), which is what keeps "\\n" from turning into a real newline and
splitting the statement.

Usage:
  python -X utf8 tools/kb_setline.py <src> <identifying-substring> <replacement-file>
"""
import sys

src, needle, repl_file = sys.argv[1], sys.argv[2], sys.argv[3]
repl = open(repl_file, encoding='utf-8').read()
if repl.endswith('\n'):
    repl = repl[:-1]

with open(src, 'rb') as f:
    lines = f.read().decode('utf-8', 'replace').split('\n')

hits = 0
for i, L in enumerate(lines):
    if needle in L:
        lines[i] = repl
        hits += 1

with open(src, 'wb') as f:
    f.write('\n'.join(lines).encode('utf-8'))
print('replaced %d' % hits)