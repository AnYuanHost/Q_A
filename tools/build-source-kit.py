# -*- coding: utf-8 -*-
"""Build the developer hand-off kit: tracked sources PLUS required-but-ignored files.

`git ls-files` alone is NOT sufficient: `.gitignore` (the stock Visual Studio
template) also swallows files this project genuinely needs, e.g.
`DebugTool/h.cpp/All_H.h` and the local agent config under `.devin/`. Shipping
only tracked files produced a kit that failed to compile. So the kit is:

    tracked files  +  explicit extra list  +  a scan of code files that
    git ignores but which live under source directories

Build outputs, logs, sandbox copies and one-off experiment scripts stay out.
"""
import glob
import os
import shutil
import subprocess
import zipfile

ROOT = r'D:\AGI\Q_A\AI0001\Q_A'
OUT = r'D:\AGI\Q_A\_devkit\Q_A_Source_Kit'
ZIP = r'D:\AGI\Q_A\_devkit\Q_A_Source_Kit.zip'

# Agent assets + the hand-off README. `.local.json` files are user config but
# they define the MCP server wiring, so they ship as templates to adapt.
EXTRA = [
    'README_DEV.md',
    '.devin/config.local.json',
    '.devin/mcp_config.local.json',
    'DebugTool/h.cpp/All_H.h',
]

# Source trees to scan for ignored-but-required code files. Deliberately does
# NOT include tools/ (full of throwaway _*.py probes) or data dirs.
SCAN_DIRS = [
    'DebugTool', 'E_S_M', 'Math', 'Solution', 'Language', 'Language_IO',
    'I_O', 'Intentionality', 'KRS_Base', 'KRS_Lib', 'ESM_Manage',
    'Polling_Base', 'Question_Answer', 'MapSearcher', 'Thread_Base',
    'Context_Base', 'Constant_Base', 'Bootstrap_Base', 'Bootstrap_Lib',
    'Service_Base', 'Workshop_Base', 'Fast_CMD', 'CMD_Base', 'SandBox',
    'Interpreter', 'Interpreter_IO', 'Expression_Win', 'DL_KRS', 'CCodeTest',
    'q_a_mcp', 'MCP',
]
CODE_EXT = ('.h', '.hpp', '.cpp', '.c', '.vcxproj', '.vcxproj.filters',
            '.def', '.rc')


def tracked_files():
    raw = subprocess.run(
        ['git', '-C', ROOT, 'ls-files', '-z'],
        stdout=subprocess.PIPE, check=True).stdout
    return [p for p in raw.decode('utf-8', 'surrogateescape').split('\0') if p]


def ignored_code_files(already):
    out = []
    for d in SCAN_DIRS:
        for base, dirs, names in os.walk(os.path.join(ROOT, d)):
            dirs[:] = [x for x in dirs
                       if x.lower() not in ('x64', 'debug', 'release', '.vs', 'obj')]
            for n in names:
                if not n.lower().endswith(CODE_EXT):
                    continue
                rel = os.path.relpath(os.path.join(base, n), ROOT).replace('\\', '/')
                if rel not in already:
                    out.append(rel)
    return out


def main():
    if os.path.isdir(OUT):
        shutil.rmtree(OUT)
    os.makedirs(OUT, exist_ok=True)

    files = tracked_files()
    seen = set(files)
    extra_hits = [p for p in ignored_code_files(seen)]
    allrel = files + extra_hits
    for name in EXTRA:
        if name not in seen:
            allrel.append(name)
            seen.add(name)

    copied = 0
    total = 0
    missing = []
    for rel in allrel:
        src = os.path.join(ROOT, rel)
        if not os.path.isfile(src):
            missing.append(rel)
            continue
        dst = os.path.join(OUT, rel)
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        shutil.copy2(src, dst)
        copied += 1
        total += os.path.getsize(src)

    print('copied %d files (%d tracked + %d ignore-rescued + %d extra), %.1f MB'
          % (copied, len(files), len(extra_hits), len(EXTRA), total / 1048576.0))
    if extra_hits:
        print('rescued from .gitignore:')
        for p in extra_hits[:12]:
            print('  +', p)
    if missing:
        print('missing in worktree: %d' % len(missing))
        for s in missing[:10]:
            print('  -', s)

    if os.path.exists(ZIP):
        os.remove(ZIP)
    with zipfile.ZipFile(ZIP, 'w', zipfile.ZIP_DEFLATED, compresslevel=6) as z:
        for base, _dirs, names in os.walk(OUT):
            for n in names:
                full = os.path.join(base, n)
                z.write(full, os.path.relpath(full, OUT))
    print('zip: %s (%.1f MB)' % (ZIP, os.path.getsize(ZIP) / 1048576.0))


if __name__ == '__main__':
    main()