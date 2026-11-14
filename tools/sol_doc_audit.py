# -*- coding: utf-8 -*-
"""文档 ↔ 实际 一致性核对。

检查项：
 1. 文档/技能里提到的 *.lan / *.pi 方案名，是否真的存在散文件 → 找出"文档写了但文件没了"
 2. 散文件是否被某库归档（"文件在但没归档"）
 3. 各库《意向性对象手册.md》的对象数是否与 kbase.list 一致

用法：python -X utf8 tools/sol_doc_audit.py
"""
import sys, os, io, re, json, contextlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'KRS', 'Data', 'KRS_Solution')
DOCS = ['AGENTS.md', 'INSTALL.md']
SKILLS = os.path.join(ROOT, '.devin', 'skills')


def src_names():
    s = set()
    for f in os.listdir(SRC):
        if os.path.isfile(os.path.join(SRC, f)) and f.endswith(('.lan', '.pi')):
            s.add(os.path.splitext(f)[0])
    # cases 子目录
    cd = os.path.join(SRC, 'cases')
    if os.path.isdir(cd):
        for f in os.listdir(cd):
            if f.endswith(('.lan', '.pi')):
                s.add(os.path.splitext(f)[0])
    return s


def doc_files():
    out = []
    for d in DOCS:
        p = os.path.join(ROOT, d)
        if os.path.exists(p):
            out.append(p)
    for r, _, fs in os.walk(SKILLS):
        for f in fs:
            if f.endswith('.md'):
                out.append(os.path.join(r, f))
    p = os.path.join(ROOT, 'Doc', '项目资料')
    if os.path.isdir(p):
        for f in os.listdir(p):
            if f.endswith('.md'):
                out.append(os.path.join(p, f))
    return out


SOL_PAT = re.compile(r'\b([A-Z][A-Za-z0-9_]{2,40})\.(?:lan|pi)\b')


def main():
    sn = src_names()
    missing = {}     # 文档提到的方案名 -> 出现的文档
    for p in doc_files():
        try:
            txt = open(p, encoding='utf-8', errors='replace').read()
        except Exception:
            continue
        for m in SOL_PAT.finditer(txt):
            n = m.group(1)
            if n not in sn:
                missing.setdefault(n, set()).add(os.path.relpath(p, ROOT))
    print('== 1. 文档提到但散文件不存在的方案 ==')
    if not missing:
        print('  (无)')
    for n, where in sorted(missing.items()):
        print('  %-32s %s' % (n, sorted(where)[:3]))

    print()
    print('== 2. 散文件方案是否已归档 ==')
    libs = []
    with contextlib.redirect_stdout(io.StringIO()):
        _, rows, _ = epi.call('kbase.list', {}, verbose=False)
    for r in rows or []:
        d = dict(r) if isinstance(r, list) else r
        if d.get('context'):
            libs.append(d)
    arch = set()
    for d in libs:
        with contextlib.redirect_stdout(io.StringIO()):
            ok, pay, _ = epi.call('ws.sol.list', {'context': d['context']}, verbose=False)
        for s in ((pay or {}).get('solutions') or []):
            n = (s.get('name') or '').strip()
            if n:
                arch.add(n)
    noarch = sorted(sn - arch)
    print('  已归档 %d / 散文件 %d' % (len(sn & arch), len(sn)))
    if noarch:
        print('  未归档: %s' % noarch)

    print()
    print('== 3. 手册对象数 vs kbase.list ==')
    bad = 0
    for d in libs:
        nm = d.get('name') or ''
        dirs = [x for x in os.listdir(os.path.join(ROOT, 'KRS'))
                if os.path.isdir(os.path.join(ROOT, 'KRS', x))]
        hit = None
        for x in dirs:
            mf = os.path.join(ROOT, 'KRS', x, '意向性对象手册.md')
            if not os.path.exists(mf):
                continue
            try:
                head = open(mf, encoding='utf-8', errors='replace').read(600)
            except Exception:
                continue
            m = re.search(r'登记 SI[：:]\s*(\d+)', head)
            if m and int(m.group(1)) == d['id']:
                hit = (x, mf, head)
                break
        if not hit:
            continue
        m2 = re.search(r'对象数[：:]\s*(\d+)', hit[2])
        if not m2:
            continue
        docn = int(m2.group(1))
        real = d.get('objects')
        if docn != real:
            bad += 1
            print('  %-22s 手册=%d  实际=%d' % (hit[0], docn, real))
    if not bad:
        print('  (全部一致)')


if __name__ == '__main__':
    main()