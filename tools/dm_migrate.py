# -*- coding: utf-8 -*-
"""文档管理知识库分层迁移：DocManage 仅留基础 schema/方法契约，
doc:<col>:* 记录按集合迁往专有类别管理库。

类别库（依赖基础库 66092，记录槽内集合/状态引用经 dataXref 回指）：
  kernel   内核文档管理知识库   DocKernel_KRS    0x290000
  krs      手册文档管理知识库   DocManual_KRS    0x2B0000
  obsidian 笔记文档管理知识库   DocNotes_KRS     0x2C0000
  app      生态文档管理知识库   DocApp_KRS       0x2D0000
  project  项目文档管理知识库   DocProject_KRS   0x2E0000
  entries  知识条目管理知识库   DocEntries_KRS   0x2F0000

用法：
  python -X utf8 tools/dm_migrate.py --libs          # 建库+登记表根+manifest
  python -X utf8 tools/dm_migrate.py --migrate [--col kernel]  # 迁记录
  python -X utf8 tools/dm_migrate.py --verify        # 校验分布
"""
import json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MANIFEST = os.path.join(ROOT, '前端网页', 'app', 'data', 'dm-manifest.json')

BASE_ENTRY, BASE_CTX = 66092, 39
BASE_SEG = 0x280000
# Epi_Schema 通用质性
Q_OF_TYPE, Q_STABLE_ID, Q_DISPLAY_ZH, Q_DOC = 786462, 786463, 786464, 786466
# DocManage 质性/对象 SI（见 dm-manifest.json）
Q_ADAPTED = 2621470
Q_DOC_COUNT = 2621469
Q_SHOW = BASE_SEG + 4            # 本段 ShowStream（读对象名用）
BASE_REGISTRY = 2621503
DOC_RECORD_TYPE = 2621448

LIBS = [
    ('kernel',   '内核文档管理知识库', 'DocKernel_KRS',   0x290000, '内核文档登记表'),
    ('krs',      '手册文档管理知识库', 'DocManual_KRS',   0x2B0000, '手册文档登记表'),
    ('obsidian', '笔记文档管理知识库', 'DocNotes_KRS',    0x2C0000, '笔记文档登记表'),
    ('app',      '生态文档管理知识库', 'DocApp_KRS',      0x2D0000, '生态文档登记表'),
    ('project',  '项目文档管理知识库', 'DocProject_KRS',  0x2E0000, '项目文档登记表'),
    ('entries',  '知识条目管理知识库', 'DocEntries_KRS',  0x2F0000, '知识条目登记表'),
]


def kb_list():
    ok, rows, _ = epi.call('kbase.list', {}, verbose=False)
    return rows or []


def find_entry(name):
    for r in kb_list():
        if r.get('name') == name:
            return r
    return None


def ensure_lib(name, folder, offset):
    row = find_entry(name)
    if row:
        return row['id'], row['context']
    ok, pay, err = epi.call('assist.kb.create', {
        'name': name, 'folder': '..\\..\\KRS\\%s' % folder,
        'offset': offset}, verbose=False)
    assert ok, 'kb.create %s failed: %s' % (name, err)
    row = find_entry(name)
    assert row, '%s not in kbase.list after create' % name
    return row['id'], row['context']


def find_obj(context, name):
    ok, rows, _ = epi.call('kbase.objects', {'context': context}, verbose=False)
    for r in rows or []:
        if r.get('name') == name:
            return r['si']
    return None


def put(entry, si, q, **kw):
    req = {'entry': entry, 'si': si, 'quality': q}
    req.update(kw)
    ok, _, err = epi.call('kb.obj.put', req, verbose=False)
    assert ok, 'put si=%s q=%s failed: %s' % (si, hex(q), err)


def ensure_registry(entry, context, zh_name, col):
    si = find_obj(context, 'doc-registry')
    if not si:
        ok, pay, err = epi.call('kb.obj.create',
                                {'entry': entry, 'name': 'doc-registry'},
                                verbose=False)
        assert ok and pay.get('si'), 'registry create failed: %s' % err
        si = pay['si']
        put(entry, si, Q_OF_TYPE, dataXref='%d %d' % (BASE_ENTRY, BASE_REGISTRY))
        put(entry, si, Q_STABLE_ID, data='dm:registry:%s' % col)
        put(entry, si, Q_DISPLAY_ZH, data=zh_name)
        put(entry, si, Q_DOC,
            data='%s文档记录的登记表根对象；管理方法与质性定义见文档管理知识库（66092）。' % zh_name[:-3])
        put(entry, si, Q_ADAPTED,
            dataXref='%d %d' % (BASE_ENTRY, BASE_REGISTRY))
        ok2, _, _ = epi.call('kb.obj.put', {
            'entry': entry, 'si': si,
            'quality': (si & 0xFFFF0000) + 4, 'data': zh_name}, verbose=False)
    return si


def cmd_libs():
    manifest = json.load(open(MANIFEST, encoding='utf-8'))
    cols = manifest.setdefault('collections', {})
    for col, name, folder, offset, zh in LIBS:
        entry, ctx = ensure_lib(name, folder, offset)
        reg = ensure_registry(entry, ctx, zh, col)
        cols[col] = {'entry': entry, 'context': ctx, 'offset': offset,
                     'folder': folder, 'name': name, 'registry': reg}
        print('%-10s entry=%s ctx=%s offset=0x%X registry=%s'
              % (col, entry, ctx, offset, reg))
    json.dump(manifest, open(MANIFEST, 'w', encoding='utf-8'),
              ensure_ascii=False, indent=1)
    print('manifest updated: collections=%d' % len(cols))


def migrate_pairs(entry, src_pairs, dst_si, base_seg=BASE_SEG):
    """把一条记录的槽对写入新库对象；基础库 SI 材质转 dataXref。"""
    for p in src_pairs:
        q = p.get('q', 0)
        if (q & 0xFFFF) == 4:
            continue                       # ShowStream 由 create name 写入
        m = p.get('m') or {}
        t, v = m.get('t'), m.get('v')
        if t == 'si':
            seg = (v or 0) & 0xFFFF0000
            if seg == base_seg:
                put(entry, dst_si, q, dataXref='%d %d' % (BASE_ENTRY, v))
            else:
                put(entry, dst_si, q, dataSI=v)
        elif t == 'uint':
            put(entry, dst_si, q, dataUInt=v)
        elif t == 'bool':
            put(entry, dst_si, q, dataBool=v)
        elif isinstance(v, str) and v.startswith('hex:'):
            hx = v[4:]
            # epi 解码 rstrip(0)：LE uint 高位零被剥掉，回写必须补满 4 字节
            if len(hx) < 8:
                hx = hx.ljust(8, '0')
            put(entry, dst_si, q, dataHex=hx)
        else:
            put(entry, dst_si, q, data=v if v is not None else '')


def cmd_migrate(only=None):
    manifest = json.load(open(MANIFEST, encoding='utf-8'))
    cols = manifest['collections']
    ok, rows, _ = epi.call('kbase.objects', {'context': BASE_CTX}, verbose=False)
    recs = [r for r in (rows or [])
            if isinstance(r.get('name'), str) and r['name'].startswith('doc:')]
    print('records in base: %d' % len(recs))
    done = {}
    for r in recs:
        col = r['name'].split(':', 2)[1] if r['name'].count(':') >= 2 else ''
        if col not in cols or (only and col != only):
            continue
        li = cols[col]
        entry, ctx = li['entry'], li['context']
        # 幂等：目标已存在同名记录 → 只删源
        dst = find_obj(ctx, r['name'])
        if not dst:
            ok, pay, err = epi.call(
                'kb.obj.create', {'entry': entry, 'name': r['name']},
                verbose=False)
            assert ok and pay.get('si'), 'create %s: %s' % (r['name'], err)
            dst = pay['si']
            ok, o, _ = epi.call('kbase.object',
                                {'context': BASE_CTX, 'si': r['si']},
                                verbose=False)
            migrate_pairs(entry, (o or {}).get('pairs', []), dst)
        ok, _, err = epi.call('kb.obj.remove',
                              {'entry': BASE_ENTRY, 'si': r['si']},
                              verbose=False)
        assert ok, 'remove %s: %s' % (r['si'], err)
        done[col] = done.get(col, 0) + 1
        if done[col] % 100 == 0:
            print('  %s: %d' % (col, done[col]))
    # 各类别登记表 doc-count
    for col, li in cols.items():
        n = done.get(col)
        if not n:
            continue
        ok, rows2, _ = epi.call('kbase.objects', {'context': li['context']},
                                verbose=False)
        cnt = sum(1 for x in (rows2 or [])
                  if str(x.get('name', '')).startswith('doc:'))
        put(li['entry'], li['registry'], Q_DOC_COUNT, dataUInt=cnt)
    print('migrated:', done)


def cmd_repair():
    """修复已迁记录中被截断 hex 写坏的字段（doc-size 等应为字节的槽）。"""
    manifest = json.load(open(MANIFEST, encoding='utf-8'))
    sq = manifest['si']
    UINT_QS = [sq[k] for k in ('doc-size', 'doc-mtime',
                             'tracked-since', 'last-check') if k in sq]
    Q_PATH = sq['doc-path']
    import os.path as _p
    fixed = 0
    for col, li in manifest.get('collections', {}).items():
        ok, rows, _ = epi.call('kbase.objects', {'context': li['context']},
                               verbose=False)
        for r in (rows or []):
            if not str(r.get('name', '')).startswith('doc:'):
                continue
            ok, o, _ = epi.call('kbase.object',
                                {'context': li['context'], 'si': r['si']},
                                verbose=False)
            path = None
            for p in (o or {}).get('pairs', []):
                if p.get('q') == Q_PATH and (p.get('m') or {}).get('t') == 'bytes':
                    path = (p['m'] or {}).get('v')
            for p in (o or {}).get('pairs', []):
                if p.get('q') not in UINT_QS:
                    continue
                t = (p.get('m') or {}).get('t')
                if t == 'bytes':
                    continue
                # 字段值已不可复原 → doc-size/doc-mtime 由文件重建，时间戳取 mtime
                val = int(os.path.getmtime(path)) if path and os.path.exists(path) \
                    else int(__import__('time').time())
                if p.get('q') == sq.get('doc-size') and path and os.path.exists(path):
                    val = os.path.getsize(path)
                put(li['entry'], r['si'], p['q'], dataUInt=val)
                fixed += 1
                print('  repaired %s q=%s -> %d' % (r['name'], hex(p['q']), val))
    print('repaired:', fixed)


def cmd_verify():
    manifest = json.load(open(MANIFEST, encoding='utf-8'))
    ok, rows, _ = epi.call('kbase.objects', {'context': BASE_CTX}, verbose=False)
    left = [r['si'] for r in (rows or [])
            if str(r.get('name', '')).startswith('doc:')]
    print('base doc:* left:', len(left))
    for col, li in manifest.get('collections', {}).items():
        ok, rows2, _ = epi.call('kbase.objects', {'context': li['context']},
                                verbose=False)
        n = sum(1 for x in (rows2 or [])
                if str(x.get('name', '')).startswith('doc:'))
        print('  %-10s ctx=%s objects=%d doc-records=%d'
              % (col, li['context'], len(rows2 or []), n))


if __name__ == '__main__':
    if '--libs' in sys.argv:
        cmd_libs()
    elif '--migrate' in sys.argv:
        only = None
        if '--col' in sys.argv:
            only = sys.argv[sys.argv.index('--col') + 1]
        cmd_migrate(only)
    elif '--repair' in sys.argv:
        cmd_repair()
    elif '--verify' in sys.argv:
        cmd_verify()
    else:
        print(__doc__)
