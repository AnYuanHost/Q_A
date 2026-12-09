# -*- coding: utf-8 -*-
"""依赖判定 + 连接信息对象构建（高效版：只用 kbase.objects 的 refs 字段）。

两类依赖（满足任一即视为依赖）：
  1. 意向性依赖：本库意向性对象的引用（refs）落在其他知识库 SI 段。
  2. 脚本语言依赖：本库解决方案（.lan）节点映射名命中了其他库已归档方案名
     （即使用了其他知识库提供的映射）。

落位：每个库一个「连接信息」对象（ConnInfo）。满足哪类就写
  q=66170（意向性依赖类型）/ q=66171（脚本语言依赖类型），质料为 Bool(true)；
  不满足则不写该槽 —— 读取时未见即默认 false。

用法：
  python -X utf8 tools/kb_depend_audit.py            判定并打印
  python -X utf8 tools/kb_depend_audit.py --apply     同时写连接信息对象
"""
import sys, os, io, re, json, contextlib, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'KRS', 'Data', 'KRS_Solution')

T_INTENT = 66170
T_SCRIPT = 66171
Q_ZH = 786464
Q_DOC = 786466
Q_STABLE = 786463
CONN_NAME = 'ConnInfo'
CONN_ZH = '连接信息'
STATES = ('Tractable', 'Untractable', 'TraUntractable', 'Pending', 'Wait')
MAP_RE = re.compile(r'^([A-Z][A-Za-z0-9_]+)$')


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


def src_maps():
    out = {}
    scan_dirs = [SRC, os.path.join(SRC, 'cases'), os.path.join(ROOT, 'KRS', 'ImGui_KRS', 'examples')]
    krs_root = os.path.join(ROOT, 'KRS')
    if os.path.isdir(krs_root):
        for ent in sorted(os.listdir(krs_root)):
            if ent.endswith('_Debug_KRS'):
                scan_dirs.append(os.path.join(krs_root, ent, 'solutions'))
    for d in scan_dirs:
        if not os.path.isdir(d):
            continue
        for f in os.listdir(d):
            if f.endswith('.lan'):
                st = os.path.splitext(f)[0]
                if st not in out or d.startswith(SRC):
                    out[st] = lan_maps(os.path.join(d, f))
    return out


def main():
    apply_ = '--apply' in sys.argv
    L = libs()

    segs = []
    for d in L:
        o = objs(d['context'])
        sis = [x.get('si') for x in o if x.get('si')]
        if not sis:
            continue
        segs.append({'base': min(sis) & 0xFFFF0000, 'ctx': d['context'],
                     'name': d.get('name'), 'entry': d.get('id'),
                     'objs': o, 'n': len(sis)})

    # 精确 SI → 库归属表（段会重叠：如 Form_KRS 与 Epi_Schema 同为 0xC0000，
    # 共占 29 个 SI）。共占时以「该库此 SI 对象有实际内容（size>0）」者为准；
    # 仍并列则视为歧义，不计入依赖（避免误报）。
    si_own = collections.defaultdict(list)   # si -> [(ctx, size)]
    for s in segs:
        for r in s['objs']:
            si = r.get('si')
            if si:
                si_own[si].append((s['ctx'], r.get('size') or 0))
    ctx2lib = {s['ctx']: s for s in segs}

    def owners_of(ref):
        """返回该 SI 的候选库 ctx 列表（共占时优先有内容者）。"""
        cand = si_own.get(ref) or []
        if not cand:
            return []
        withc = [c for c, sz in cand if sz > 0]
        return withc if withc else [c for c, _ in cand]

    # 预共享：一次遍历统计「被引用 SI 的候选库」
    ref_count = collections.Counter()
    for s in segs:
        for r in s['objs']:
            for ref in (r.get('refs') or []):
                if isinstance(ref, int) and ref:
                    ref_count[ref] += 1
    ambig = {ref: owners_of(ref) for ref in ref_count
             if len(set(owners_of(ref))) > 1}

    # 方案名 -> 提供库 ctx（缓存每库方案集合，避免第二趟重复发起 88 次 ws.sol.list）
    prov = collections.defaultdict(set)
    sols_by_ctx = {}
    objs_by_ctx = {}
    for s in segs:
        objs_by_ctx[s['ctx']] = s['objs']
        sn = sol_names(s['ctx'])
        sols_by_ctx[s['ctx']] = sn
        for nm in sn:
            prov[nm].add(s['ctx'])
    sm = src_maps()

    results = []
    for s in sorted(segs, key=lambda x: x['base']):
        ctx, base = s['ctx'], s['base']

        # 意向性依赖：引用的 SI 归属其他库（精确 SI 匹配，避开段重叠误判）
        ih = collections.Counter()
        for r in s['objs']:
            for ref in (r.get('refs') or []):
                if not isinstance(ref, int) or not ref:
                    continue
                own = owners_of(ref)
                if len(set(own)) == 1 and own[0] != ctx:
                    ih[ctx2lib[own[0]]['name']] += 1

        # 脚本语言依赖：本库方案的映射名命中其他库方案名
        sh = collections.Counter()
        ctx2lib = {x['ctx']: x for x in segs}
        for nm in sols_by_ctx.get(ctx, ()):
            for mp in sm.get(nm, ()):
                for pctx in prov.get(mp, ()):
                    if pctx == ctx:
                        continue
                    t = ctx2lib.get(pctx)
                    if t:
                        sh[t['name']] += 1

        results.append({'lib': s['name'], 'entry': s['entry'], 'ctx': ctx,
                        'base': base, 'intent': dict(ih), 'script': dict(sh),
                        'has_intent': bool(ih), 'has_script': bool(sh)})

    print('%-24s %-5s %-6s %-6s %s' % ('知识库', 'ctx', '意向性', '脚本', '依赖目标'))
    print('-' * 104)
    for r in results:
        tgt = sorted(set(list(r['intent']) + list(r['script'])))
        print('%-24s %-5d %-6s %-6s %s' % (
            str(r['lib'])[:24], r['ctx'],
            'YES' if r['has_intent'] else '-',
            'YES' if r['has_script'] else '-', ', '.join(tgt)[:56]))
    print('-' * 104)
    print('库 %d：意向性 %d / 脚本 %d / 两者皆有 %d' %
          (len(results),
           sum(1 for r in results if r['has_intent']),
           sum(1 for r in results if r['has_script']),
           sum(1 for r in results if r['has_intent'] and r['has_script'])))
    out = os.path.join(ROOT, 'tools', '_kb_depend_result.json')
    json.dump(results, open(out, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
    print('结果 -> ' + out)
    # 随前端发布的那一份：打包只复制 webapp/，不复制 tools/，
    # 所以必须同步到 app/server/data，否则包内依赖图看不到 script 类判定。
    pub = os.path.join(ROOT, '前端网页', 'app', 'server', 'data', 'kb_depend.json')
    if os.path.isdir(os.path.dirname(pub)):
        json.dump(results, open(pub, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
        print('结果 -> ' + pub)

    if apply_:
        print('\n== 写入连接信息对象 ==')
        for r in results:
            print('  %-24s %s' % (str(r['lib'])[:24], apply_conn(r, objs_by_ctx.get(r['ctx']))))


def apply_conn(r, cached_objs=None):
    ctx, entry = r['ctx'], r['entry']
    if not entry:
        return 'skip(no-entry)'
    si = None
    for x in (cached_objs if cached_objs is not None else objs(ctx)):
        if (x.get('name') or '') in (CONN_NAME, CONN_ZH):
            si = x.get('si')
            break
    new = False
    if not si:
        with contextlib.redirect_stdout(io.StringIO()):
            rr = epi.call('kb.obj.create', {'entry': entry, 'name': CONN_NAME}, verbose=False)
        if not (rr[0] and (rr[1] or {}).get('si')):
            return 'create-failed:%s' % rr[2]
        si, new = rr[1]['si'], True
        doc = ('连接信息：记录本知识库对外依赖的判定结果。'
               '槽 66170=意向性依赖类型、66171=脚本语言依赖类型，'
               '布尔质料 true 表示满足该依赖；缺槽即不满足。')
        for q, v in ((Q_STABLE, CONN_NAME), (Q_ZH, CONN_ZH), (Q_DOC, doc),
                     ((si & 0xFFFF0000) + 4, CONN_ZH)):
            with contextlib.redirect_stdout(io.StringIO()):
                epi.call('kb.obj.put', {'entry': entry, 'si': si,
                                        'quality': q, 'data': v}, verbose=False)
    w = []
    for q, ok in ((T_INTENT, r['has_intent']), (T_SCRIPT, r['has_script'])):
        if not ok:
            continue
        with contextlib.redirect_stdout(io.StringIO()):
            rr = epi.call('kb.obj.put', {'entry': entry, 'si': si, 'quality': q,
                                         'dataBool': True}, verbose=False)
        if rr[0]:
            w.append(str(q))
    return 'si=%d%s flags=%s' % (si, '(new)' if new else '', ','.join(w) or '-')


if __name__ == '__main__':
    main()