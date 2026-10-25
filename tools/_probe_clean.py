# -*- coding: utf-8 -*-
# 清理 W3 诊断探针：fprintf(stderr,"[X]...")/std::cout<<"[X]..."/配套 fflush(stderr)
# 保留：[ENG]（引擎 SEH 报告）、[init]（启动进度）、原有非探针 stderr 输出。
import re, io, sys

PREFIXES = ('WSC','RLD','UMS','WSV','W3DBG','KBO','PER','WSP','WIL','WOL','RCD',
            'WRM','WOP','SLG','SLOGIN','WD','BK','ST','DRIVE','CT','STL','SC',
            'PQ','DRN','LEES','KRSX','UMSO')
PAT = re.compile(r'"\[(' + '|'.join(PREFIXES) + r')\]')

FILES = [
    'Service_Base/h.cpp/ServiceDaemon.cpp',
    'Service_Base/h.cpp/Service.cpp',
    'Workshop_Base/h.cpp/Workshop.cpp',
    'Intentionality/h.cpp/Intentionality_Manager.cpp',
    'Bootstrap_Base/h.cpp/SolutionBootstrap.cpp',
]

def clean(lines):
    out = []
    i = 0
    removed = 0
    while i < len(lines):
        l = lines[i]
        # 整块 UMSO 诊断 if（ServiceDaemon）
        if '[W3DBG]' in l:
            removed += 1
            i += 1
            continue
        if PAT.search(l):
            removed += 1
            # 语句可能跨行：若本行没有 ';' 结束，继续吞到含 ';' 的行
            # 但 cout 跨行以 std::endl; 结尾；fprintf 跨行以 ); 结尾
            j = i
            # 若本行已含完整语句（分号出现且在探针串之后），单行删
            tail = l[l.find('"'):]
            if ';' in l:
                # 单行完整语句——删本行；随后独立 fflush(stderr); 也删
                i += 1
                while i < len(lines) and lines[i].strip() == 'fflush(stderr);':
                    removed += 1
                    i += 1
                continue
            # 跨行：删到第一个含 ';' 的行
            i += 1
            while i < len(lines) and ';' not in lines[i]:
                removed += 1
                i += 1
            if i < len(lines):
                removed += 1
                i += 1
            # 吞掉紧跟的 fflush
            while i < len(lines) and lines[i].strip() == 'fflush(stderr);':
                removed += 1
                i += 1
            continue
        out.append(l)
        i += 1
    return out, removed

DRY = '--apply' not in sys.argv
for f in FILES:
    raw = io.open(f, 'r', encoding='utf-8').read()
    had_bom = raw.startswith('\ufeff')
    lines = raw.split('\n')
    out, n = clean(lines)
    print(f'{f}: remove {n} lines')
    if not DRY:
        body = '\n'.join(out)
        io.open(f, 'w', encoding='utf-8', newline='').write(
            ('\ufeff' if had_bom else '') + body.lstrip('\ufeff'))
print('done' if not DRY else 'dry-run')
