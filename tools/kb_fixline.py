# -*- coding: utf-8 -*-
"""Rewrite a single physical line of a source file by exact match.

The recurring `\\n` mangling: building a C++ string literal through a shell
heredoc turns `"\\n"` into a real newline, which splits one statement across
two lines and breaks the build. Doing the replacement from a file (not from an
inline heredoc) keeps the escape intact, and pinning it to one physical line
avoids "replace a prefix, silently drop the suffix" mistakes.
"""
import sys

path, target_prefix, replacement = sys.argv[1], sys.argv[2], sys.argv[3]

with open(path, 'rb') as f:
    lines = f.read().decode('utf-8', 'replace').split('\n')

hits = 0
for i, L in enumerate(lines):
    if target_prefix in L:
        lines[i] = replacement
        hits += 1

with open(path, 'wb') as f:
    f.write('\n'.join(lines).encode('utf-8'))

print('replaced %d line(s)' % hits)