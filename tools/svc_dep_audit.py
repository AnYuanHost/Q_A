# -*- coding: utf-8 -*-
"""审计事实收集：服务知识库提供哪些映射、哪些库的方案调用了它们。

输出：
  1. 服务知识库（Service_KRS）归档的方案名 = 它对外提供的"服务映射"
  2. 各库散文件方案 -> 使用了哪些 Service* 映射（按 .lan 节点映射名）
  3. 每个库的方案清单（用于判断哪些属于"服务执行"层）

用法：python -X utf8 tools/svc_dep_audit.py
"""
import sys, os, io, re, json, contextlib, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'KRS', 'Data', 'KRS_Solution')
STATES = ('Tractable', 'Untractable', 'TraUntractable', 'Pending', 'Wait')
MAP_RE = re.compile(r'^([A-Za-z_][A-Za-z0-9_]*)$')


def libs():
    with contextlib.redirect_stdout(io.StringIO()):
        ok, rows, _ = epi.call('kbase.list', {}, verbose=False)
    return [dict(r) if isinstance(r, list) else r for r in (rows or [])
            if (dict(r) if isinstance(r, list) else r).get('context')]


def objs(ctx):
    with contextlib.redirect_stdout(io.StringIO()):
        ok, rows, _ = epi.call('kbase.objects', {'context': ctx}, verbose=False)
    return [dict(r) if isinstance(r, list) else r for r in (rows or [])]


def sol_names(ctx):
    out = set()
    with contextlib.redirect_stdout(io.StringIO()):
        ok, pay, _ = epi.call('ws.sol.list', {'context': ctx}, verbose=False)
    for s in ((pay or {}).get('solutions') or []):
        n = (s.get('name') or '').strip()
        if n:
            out.add(n)
    return out


def lan_maps(path):
    out = set()
    try:
        txt = open(path, encoding='utf-8', errors='replace').read()
    except Exception:
        return out
    for ln in txt.split('\n'):
        s = ln.strip()
        if not s or s in ('{', '}', '[', ']', '][') or s.startswith('('):
            continue
        if s in STATES:
            continue
        m = MAP_RE.match(s)
        if m:
            out.add(m.group(1))
    return out


def main():
    L = libs()
    ctx_of = {d['name']: d['context'] for d in L}
    id_of = {d['name']: d.get('id') for d in L}

    svc_ctx = ctx_of.get('服务知识库')
    svc_sols = sol_names(svc_ctx) if svc_ctx else set()
    print('== 服务知识库 (ctx=%s, entry=%s)' % (svc_ctx, id_of.get('服务知识库')))
    print('   归档方案 %d 个:' % len(svc_sols))
    # 只关心"看起来是服务映射"的（首字母大写、且不是纯数字名）
    svc_maps = sorted(n for n in svc_sols if re.match(r'^[A-Z][A-Za-z0-9_]*$', n))
    for n in svc_maps:
        print('     ', n)

    print()
    print('== 方案文件 -> 使用的 Service* 映射')
    # 收集所有散文件方案
    files = {}
    for d in (SRC, os.path.join(SRC, 'cases')):
        if not os.path.isdir(d):
            continue
        for f in os.listdir(d):
            if f.endswith('.lan'):
                nm = os.path.splitext(f)[0]
                files[nm] = lan_maps(os.path.join(d, f))

    # 每个方案用了哪些服务映射（含 ServicePack/ServiceFormSubmit 等前缀命中）
    users = {}
    svc_prefix = re.compile(r'^Service[A-Z]')
    for nm, maps in files.items():
        hit = sorted(m for m in maps if svc_prefix.match(m))
        if hit:
            users[nm] = hit

    print('   使用服务映射的方案 %d 个:' % len(users))
    for nm in sorted(users):
        print('     %-28s -> %s' % (nm, ', '.join(users[nm])))

    print()
    print('== 每库方案归属（用于分层判断）')
    all_sols = {}
    for d in L:
        ns = sol_names(d['context'])
        mine = sorted(n for n in ns if n in files)
        if mine:
            all_sols[d['name']] = mine
    for lib in sorted(all_sols):
        svc_using = [n for n in all_sols[lib] if n in users]
        print('   %-24s 方案 %-3d  其中用服务映射 %d: %s' % (
            lib, len(all_sols[lib]), len(svc_using), ', '.join(svc_using)[:80]))

    out = os.path.join(ROOT, 'tools', '_svc_audit.json')
    json.dump({'svc_maps': svc_maps, 'users': users, 'lib_sols': all_sols},
              open(out, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
    print('\n结果 -> ' + out)


if __name__ == '__main__':
    main()