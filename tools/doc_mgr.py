# -*- coding: utf-8 -*-
"""文档管理器（DocManage_KRS 管理方法实现层）。

把文档文件登记为「文档管理知识库」的追踪记录对象（doc:<col>:<path>），
维护基线指纹/时间戳，周期性对账发现 新增/变更/缺失。

用法（daemon 在线，走 service-exchange）：
  python -X utf8 tools/doc_mgr.py scan [--col kernel]     # 全量同步：新文档建记录+在册记录校验
  python -X utf8 tools/doc_mgr.py check [--col kernel]    # 只校验不建记录（报告未登记文件数）
  python -X utf8 tools/doc_mgr.py register <path>         # 登记/重置单个文档基线
  python -X utf8 tools/doc_mgr.py rebaseline <id|all>     # 接受当前态为新基线
  python -X utf8 tools/doc_mgr.py deregister <id>         # 注销记录（不动文件）
  python -X utf8 tools/doc_mgr.py prune [--col kernel]    # 注销全部"缺失"记录
  python -X utf8 tools/doc_mgr.py list [--col X] [--status X] [--limit N]
  python -X utf8 tools/doc_mgr.py search <q>
  python -X utf8 tools/doc_mgr.py stats
  python -X utf8 tools/doc_mgr.py locate <id>
  python -X utf8 tools/doc_mgr.py report

记录对象 puts：of-type→文档记录 / doc-path / doc-collection→col / doc-title /
doc-dir / doc-ext / doc-hash(SHA-1) / doc-size / doc-mtime / doc-status→state /
tracked-since / last-check / managed-by。
本地缓存 tools/dm_records.json：name→{si,hash,mtime,status}，加速 check（--deep 改为逐对象读盘比对）。
"""
import os, sys, json, time, hashlib

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import epi

REPO = os.path.dirname(HERE)                       # 仓库根（tools/..）
FRONT = os.path.join(REPO, '前端网页')              # dev 前端根（dist 下由 doc-manager 插件接管）
LIB_NAME = '文档管理知识库'
CACHE = os.path.join(HERE, 'dm_records.json')
MANIFEST = os.path.join(HERE, 'dm_spec.json.manifest.json')

exists_dir = lambda p: os.path.isdir(p)

# 集合定义：与 docs-index 插件同一口径（dev 布局）
KRS = os.path.join(REPO, 'KRS')
DOC_MD = os.path.join(REPO, 'Doc', 'MD')
OBSIDIAN = os.path.join(KRS, 'Data', 'Obsidian')
KNOWLEDGE = os.path.join(FRONT, 'app', 'data', 'knowledge')
KRS_SKIP = {'Data', 'Service_Exchange', 'Service_Exchange_Test', '_snapshots', 'Test_KRS'}
APP_SKIP = {'node_modules', '.git', 'data', 'plugins', 'server', 'web'}
PROJ_SKIP = {'.git', 'node_modules', 'x64', 'x86', 'Debug', 'Release', 'KRS', 'Doc',
             'dist', '_dumps', 'log', '前端网页', 'webapp', 'Txt', 'Data',
             'Service_Exchange', 'Service_Exchange_Test', '_snapshots'}

COLLECTIONS = [
    ('kernel', '内核文档', DOC_MD, 'Doc/MD', None),
    ('krs', '知识库手册', KRS, 'KRS', KRS_SKIP),
    ('obsidian', '知识域笔记', OBSIDIAN, 'KRS/Data/Obsidian', None),
    ('app', '生态侧文档', FRONT, '', APP_SKIP),
    ('project', '项目文档', REPO, '', PROJ_SKIP),
    ('entries', '知识条目', KNOWLEDGE, 'app/data/knowledge', None),
]

S = json.load(open(MANIFEST, encoding='utf-8'))['si']  # id→SI（质性/状态/集合/类型/登记表）


# 文档集合 → 专有管理库（DocManage 基础库只留 schema/方法契约，
# 记录对象按集合落在对应类别库，由 dm_migrate.py 建立）
LIB_BY_COL = {
    'kernel': '内核文档管理知识库', 'krs': '手册文档管理知识库',
    'obsidian': '笔记文档管理知识库', 'app': '生态文档管理知识库',
    'project': '项目文档管理知识库', 'entries': '知识条目管理知识库',
}
_LIB_ROWS = None


def _libs():
    global _LIB_ROWS
    if _LIB_ROWS is None:
        ok, rows, err = epi.call('kbase.list', {}, verbose=False)
        _LIB_ROWS = {r['name']: (r['id'], r['context'])
                     for r in rows or [] if isinstance(r, dict)}
    return _LIB_ROWS


def lib_ids(col=None):
    """col→类别管理库 (entry,context)；col=None→基础库（schema 持有者）。"""
    want = LIB_BY_COL.get(col, LIB_NAME) if col else LIB_NAME
    hit = _libs().get(want)
    if not hit:
        raise SystemExit('库未挂载：%s' % want)
    return hit


def col_of(name):
    return name.split(':', 2)[1] if name.startswith('doc:') else None


def call(op, params):
    ok, pay, err = epi.call(op, params, verbose=False)
    if not ok:
        raise RuntimeError('%s failed: %s' % (op, err))
    return pay


def sha1(path):
    h = hashlib.sha1()
    with open(path, 'rb') as f:
        for chunk in iter(lambda: f.read(1 << 20), b''):
            h.update(chunk)
    return h.hexdigest()


def title_of(text, base):
    for line in text.splitlines():
        t = line.strip()
        if t.startswith('#'):
            return t.lstrip('#').strip() or base
    return base


def walk_md(root, display_base, skip):
    """产出 (display_path, abs_path) —— display 与 docs-index file 一致。"""
    out = []
    if not exists_dir(root):
        return out
    for dirpath, dirnames, filenames in os.walk(root):
        if skip:
            dirnames[:] = [d for d in dirnames if d not in skip]
        for fn in filenames:
            if not fn.lower().endswith('.md'):
                continue
            ap = os.path.join(dirpath, fn)
            rel = os.path.relpath(ap, root).replace('\\', '/')
            disp = (display_base + '/' + rel) if display_base else rel
            out.append((disp, ap))
    return out


def scan_files(collections=None):
    """全部可见文档 {display: abs}。"""
    files = {}
    for cid, title, root, base, skip in COLLECTIONS:
        if collections and cid not in collections:
            continue
        for disp, ap in walk_md(root, base, skip):
            files.setdefault(cid, {})[disp] = ap
    return files


def load_cache():
    try:
        return json.load(open(CACHE, encoding='utf-8'))
    except Exception:
        return {}


def save_cache(c):
    json.dump(c, open(CACHE, 'w', encoding='utf-8'), ensure_ascii=False, indent=0)


def rec_name(col, disp):
    return 'doc:%s:%s' % (col, disp)


def existing_records(context):
    """kbase.objects → {name: si}（仅 doc: 前缀记录）。"""
    ok, rows, err = epi.call('kbase.objects', {'context': context}, verbose=False)
    out = {}
    for r in rows or []:
        n = r.get('name') or ''
        if n.startswith('doc:'):
            out[n] = r['si']
    return out


def put(entry, si, qid, data=None, uint=None, xref=None):
    req = {'entry': entry, 'si': si, 'quality': S[qid]}
    if xref is not None:
        req['dataSI'] = xref
    elif uint is not None:
        req['dataUInt'] = uint
    else:
        req['data'] = data if data is not None else ''
    call('kb.obj.put', req)


Q_OF_TYPE = 786462  # Epi_Schema 通用"of-type"质性（全局，不在本库 manifest）


def kb_baseline(ctx, si):
    """读记录对象的基线指纹与状态（kbase.object 对）。"""
    ok, obj, err = epi.call('kbase.object', {'context': ctx, 'si': si}, verbose=False)
    if not ok or not isinstance(obj, dict):
        return {}
    out = {}
    for pr in obj.get('pairs', []):
        m = pr.get('m') or {}
        if pr.get('q') == S['doc-hash'] and m.get('t') == 'bytes':
            out['hash'] = m.get('v')
        elif pr.get('q') == S['doc-status'] and m.get('t') == 'si':
            out['statusSi'] = m.get('v')
    return out


def write_baseline(entry, si, col, disp, ap, title, status='ok', first=False):
    raw = open(ap, 'rb').read()
    stat = os.stat(ap)
    now = int(time.time())
    if first:
        call('kb.obj.put', {'entry': entry, 'si': si, 'quality': Q_OF_TYPE, 'dataSI': S['doc-record']})
        put(entry, si, 'doc-path', data=disp)
        put(entry, si, 'doc-collection', xref=S[col])
        put(entry, si, 'doc-title', data=title)
        put(entry, si, 'doc-dir', data=os.path.dirname(disp).replace('\\', '/'))
        put(entry, si, 'doc-ext', data=os.path.splitext(disp)[1])
        put(entry, si, 'managed-by', data='tools/doc_mgr.py')
        put(entry, si, 'tracked-since', uint=now)
    put(entry, si, 'doc-hash', data=hashlib.sha1(raw).hexdigest())
    put(entry, si, 'doc-size', uint=stat.st_size)
    put(entry, si, 'doc-mtime', uint=int(stat.st_mtime))
    put(entry, si, 'doc-status', xref=S[status])
    put(entry, si, 'last-check', uint=now)
    return now


def cmd_scan(args):
    """同步扫描：新文档建记录（基线=当前态），在册记录只校验状态。"""
    cols = set(args['col']) if args.get('col') else None
    baseline = args.get('baseline')
    cache = load_cache()
    files = scan_files(cols)
    res = {'scanned': 0, 'created': 0, 'ok': 0, 'changed': 0, 'missing': 0, 'untracked': 0}
    for col, fs in files.items():
        entry, ctx = lib_ids(col)
        existing = existing_records(ctx)
        seen = set()
        for disp, ap in fs.items():
            res['scanned'] += 1
            name = rec_name(col, disp)
            seen.add(name)
            if name not in existing:
                stat = os.stat(ap)
                raw = open(ap, 'rb').read()
                try:
                    title = title_of(raw.decode('utf-8'), os.path.basename(disp)[:-3])
                except UnicodeDecodeError:
                    title = os.path.basename(disp)[:-3]
                si = call('kb.obj.create', {'entry': entry, 'name': name})['si']
                write_baseline(entry, si, col, disp, ap, title, 'ok', first=True)
                cache[name] = {'si': si, 'hash': hashlib.sha1(raw).hexdigest(), 'status': 'ok'}
                res['created'] += 1
                continue
            # 在册：基线优先取 KB 对（缓存缺失时读盘补登），再与当前指纹比对
            c = cache.get(name)
            if c is None or 'hash' not in c:
                kb = kb_baseline(ctx, existing[name])
                c = dict(c or {})
                c['si'] = existing[name]
                if kb.get('hash'):
                    c['hash'] = kb['hash']
                cache[name] = c
            base = c.get('hash')
            cur = sha1(ap)
            if base is None:
                c['hash'] = cur
                res['ok'] += 1
                continue
            if cur == base:
                st = 'ok'
                res['ok'] += 1
            else:
                st = 'ok' if baseline else 'changed'
                res['changed'] += 1
                if baseline:
                    write_baseline(entry, existing[name], col, disp, ap, '', 'ok')
                    c['hash'] = cur
            put(entry, existing[name], 'doc-status', xref=S[st])
            put(entry, existing[name], 'last-check', uint=int(time.time()))
            c['status'] = st
        # 消失文件 → 缺失
        for name, si in existing.items():
            if name in seen:
                continue
            c = cache.get(name) or {}
            if c.get('status') == 'missing':
                continue
            put(entry, si, 'doc-status', xref=S['missing'])
            put(entry, si, 'last-check', uint=int(time.time()))
            cache.setdefault(name, {'si': si})['status'] = 'missing'
            res['missing'] += 1
    save_cache(cache)
    print(json.dumps(res, ensure_ascii=False))


def cmd_check(args):
    """只校验：不建记录；报告未登记文件数。"""
    cols = set(args['col']) if args.get('col') else None
    cache = load_cache()
    files = scan_files(cols)
    res = {'checked': 0, 'ok': 0, 'changed': 0, 'missing': 0, 'untracked': 0}
    for col, fs in files.items():
        entry, ctx = lib_ids(col)
        existing = existing_records(ctx)
        for disp, ap in fs.items():
            name = rec_name(col, disp)
            if name in existing:
                continue
            res['untracked'] += 1
        for name, si in existing.items():
            disp = name.split(':', 2)[2]
            ap = fs.get(disp)
            res['checked'] += 1
            c = cache.get(name)
            if c is None or 'hash' not in c:
                kb = kb_baseline(ctx, si)
                c = dict(c or {})
                c['si'] = si
                if kb.get('hash'):
                    c['hash'] = kb['hash']
                cache[name] = c
            if not ap or not os.path.exists(ap):
                st = 'missing'
                res['missing'] += 1
            else:
                cur = sha1(ap)
                st = 'ok' if cur == c.get('hash', cur) else 'changed'
                res[st] += 1
            put(entry, si, 'doc-status', xref=S[st])
            put(entry, si, 'last-check', uint=int(time.time()))
            cache.setdefault(name, {'si': si})['status'] = st
    save_cache(cache)
    print(json.dumps(res, ensure_ascii=False))


def find_abs(col, disp):
    """display path → (abs, collection root)。返回 None 表示该集合根不存在。"""
    for cid, title, root, base, skip in COLLECTIONS:
        if cid != col:
            continue
        if base and disp.startswith(base + '/'):
            return os.path.join(root, disp[len(base) + 1:])
        if not base:
            return os.path.join(root, disp)
    return None


def cmd_register(args):
    """登记单文档：path 可为 display（doc:col:path 或 col:path）或绝对/相对路径。"""
    p = args['path']
    if p.startswith('doc:'):
        _, col, disp = p.split(':', 2)
    elif ':' in p.split('/')[0].split('\\')[0]:
        col, disp = p.split(':', 1)
    else:
        ap0 = os.path.abspath(p)
        col, disp = None, None
        for cid, t, root, base, skip in COLLECTIONS:
            if not exists_dir(root):
                continue
            rel = os.path.relpath(ap0, root)
            if not rel.startswith('..'):
                col = cid
                disp = (base + '/' + rel.replace('\\', '/')) if base else rel.replace('\\', '/')
                break
        if not col:
            raise SystemExit('路径不在任何文档集合内：%s' % p)
    entry, ctx = lib_ids(col)
    existing = existing_records(ctx)
    ap = find_abs(col, disp)
    if not ap or not os.path.exists(ap):
        raise SystemExit('文件不存在：%s:%s' % (col, disp))
    name = rec_name(col, disp)
    raw = open(ap, 'rb').read()
    try:
        title = title_of(raw.decode('utf-8'), os.path.basename(disp)[:-3])
    except UnicodeDecodeError:
        title = os.path.basename(disp)[:-3]
    first = name not in existing
    si = existing.get(name) or call('kb.obj.create', {'entry': entry, 'name': name})['si']
    write_baseline(entry, si, col, disp, ap, title, 'ok', first=first)
    cache = load_cache()
    cache[name] = {'si': si, 'hash': hashlib.sha1(raw).hexdigest(), 'status': 'ok'}
    save_cache(cache)
    print(json.dumps({'si': si, 'id': name, 'status': 'ok', 'created': first}, ensure_ascii=False))


def cmd_rebaseline(args):
    """接受当前态为新基线：id=all 处理全部 changed/missing 中仍存在的。"""
    cache = load_cache()
    targets = None
    if args['id'] != 'all':
        targets = [args['id']]
    n = 0
    for col in LIB_BY_COL:
        entry, ctx = lib_ids(col)
        existing = existing_records(ctx)
        names = existing.keys() if targets is None else targets
        for name in names:
            if name not in existing:
                continue
            disp = name.split(':', 2)[2]
            ap = find_abs(col, disp)
            if not ap or not os.path.exists(ap):
                continue
            raw = open(ap, 'rb').read()
            try:
                title = title_of(raw.decode('utf-8'), os.path.basename(disp)[:-3])
            except UnicodeDecodeError:
                title = os.path.basename(disp)[:-3]
            write_baseline(entry, existing[name], col, disp, ap, title, 'ok')
            cache[name] = {'si': existing[name], 'hash': hashlib.sha1(raw).hexdigest(), 'status': 'ok'}
            n += 1
    save_cache(cache)
    print(json.dumps({'rebaselined': n}, ensure_ascii=False))


def cmd_deregister(args):
    entry, ctx = lib_ids(col_of(args['id']))
    existing = existing_records(ctx)
    si = existing.get(args['id'])
    if not si:
        raise SystemExit('记录不存在：%s' % args['id'])
    call('kb.obj.remove', {'entry': entry, 'si': si})
    cache = load_cache()
    cache.pop(args['id'], None)
    save_cache(cache)
    print(json.dumps({'done': True, 'id': args['id']}, ensure_ascii=False))


def cmd_prune(args):
    cols = set(args['col']) if args.get('col') else None
    cache = load_cache()
    n = 0
    for col in LIB_BY_COL:
        if cols and col not in cols:
            continue
        entry, ctx = lib_ids(col)
        existing = existing_records(ctx)
        for name, si in list(existing.items()):
            if (cache.get(name) or {}).get('status') == 'missing':
                call('kb.obj.remove', {'entry': entry, 'si': si})
                cache.pop(name, None)
                n += 1
    save_cache(cache)
    print(json.dumps({'pruned': n}, ensure_ascii=False))


def all_records(cols=None):
    """全部类别库记录 {name: si}（只读聚合）。"""
    out = {}
    for col in LIB_BY_COL:
        if cols and col not in cols:
            continue
        entry, ctx = lib_ids(col)
        out.update(existing_records(ctx))
    return out


def cmd_list(args):
    existing = all_records(set(args['col']) if args.get('col') else None)
    cache = load_cache()
    items = []
    for name, si in existing.items():
        _, col, disp = name.split(':', 2)
        st = (cache.get(name) or {}).get('status', '?')
        if args.get('status') and st not in args['status']:
            continue
        items.append({'id': name, 'si': si, 'col': col, 'status': st, 'file': disp})
    items.sort(key=lambda x: x['file'])
    lim = int(args.get('limit') or 200)
    print(json.dumps({'total': len(items), 'items': items[:lim]}, ensure_ascii=False))


def cmd_search(args):
    existing = all_records()
    cache = load_cache()
    q = args['q'].lower()
    hits = []
    for name, si in existing.items():
        if q in name.lower():
            c = cache.get(name) or {}
            hits.append({'id': name, 'si': si, 'status': c.get('status', '?')})
    print(json.dumps({'total': len(hits), 'results': hits[:100]}, ensure_ascii=False))


def cmd_stats(args):
    existing = all_records()
    cache = load_cache()
    by_col, by_st = {}, {}
    for name in existing:
        col = name.split(':', 2)[1]
        st = (cache.get(name) or {}).get('status', '?')
        by_col[col] = by_col.get(col, 0) + 1
        by_st[st] = by_st.get(st, 0) + 1
    print(json.dumps({'total': len(existing), 'byCollection': by_col, 'byStatus': by_st},
                     ensure_ascii=False))


def cmd_locate(args):
    name = args['id']
    col, disp = name.split(':', 2)[1], name.split(':', 2)[2]
    ap = find_abs(col, disp)
    print(json.dumps({'id': name, 'collection': col, 'abs': ap,
                      'exists': bool(ap and os.path.exists(ap))}, ensure_ascii=False))


def cmd_report(args):
    existing = all_records()
    cache = load_cache()
    files = scan_files()
    disk = {rec_name(c, d) for c, fs in files.items() for d in fs}
    tracked = set(existing)
    missing_recs = [n for n in tracked if (cache.get(n) or {}).get('status') == 'missing']
    changed = [n for n in tracked if (cache.get(n) or {}).get('status') == 'changed']
    untracked = sorted(disk - tracked)
    print(json.dumps({
        'records': len(tracked), 'onDisk': len(disk),
        'ok': sum(1 for n in tracked if (cache.get(n) or {}).get('status') == 'ok'),
        'changed': changed[:50], 'missing': missing_recs[:50],
        'untracked': untracked[:50],
        'changedTotal': len(changed), 'missingTotal': len(missing_recs), 'untrackedTotal': len(untracked),
    }, ensure_ascii=False))


CMDS = {'scan': cmd_scan, 'check': cmd_check, 'register': cmd_register,
        'rebaseline': cmd_rebaseline, 'deregister': cmd_deregister, 'prune': cmd_prune,
        'list': cmd_list, 'search': cmd_search, 'stats': cmd_stats,
        'locate': cmd_locate, 'report': cmd_report}


def parse(argv):
    args = {'col': None, 'status': None, 'baseline': False, 'limit': None}
    pos = []
    i = 0
    while i < len(argv):
        a = argv[i]
        if a in ('--col', '--status', '--limit'):
            key = a[2:]
            args[key] = (args[key] or [])
            if key in ('col', 'status'):
                args[key].append(argv[i + 1])
            else:
                args[key] = argv[i + 1]
            i += 2
        elif a == '--baseline':
            args['baseline'] = True
            i += 1
        else:
            pos.append(a)
            i += 1
    # 单参数命令共用 pos[0]：register→path、deregister/rebaseline/locate→id、search→q
    if pos:
        args.setdefault('path', pos[0])
        args.setdefault('id', pos[0])
        args.setdefault('q', pos[0])
    return args


if __name__ == '__main__':
    if len(sys.argv) < 2 or sys.argv[1] not in CMDS:
        print(__doc__)
        sys.exit(1)
    args = parse(sys.argv[2:])
    CMDS[sys.argv[1]](args)
