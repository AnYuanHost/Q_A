/**
 * 文档管理器（DocManage_KRS 管理方法的前端实现层）
 *
 * 与 tools/doc_mgr.py 同一套语义：把文档文件登记为「文档管理知识库」的
 * 追踪记录对象（doc:<col>:<path>），维护 SHA-1 基线指纹，
 * 对账发现 新增/变更/缺失。只读文件系统、只写注册表（只读契约）。
 *
 * 基线缓存放 ctx.state.records（自动持久化到 data/plugin-state/doc-manager.json），
 * 与 doc_mgr.py 的 tools/dm_records.json 各自独立——两边都能跑，先写者赢。
 *
 * 命令：sync / check / register / rebaseline / deregister / prune /
 *       list / search / stats / locate / doc。
 */
'use strict';

const fs = require('fs');
const path = require('path');
const crypto = require('crypto');
const adapter = require('../../server/kernel-adapter.js');

const APP_DIR = path.join(__dirname, '..', '..');
const ROOT = path.join(APP_DIR, '..');                 // 前端网页（dev）/ webapp（dist）
const REPO = path.join(ROOT, '..');                    // dev: 仓库根；dist: 包根
const LIB_NAME = '文档管理知识库';
const Q_OF_TYPE = 786462;

const dirExists = (p) => { try { return fs.statSync(p).isDirectory(); } catch { return false; } };
const pick = (cands) => cands.find(dirExists) || null;

const KRS = pick([path.join(REPO, 'KRS'), path.join(ROOT, 'KRS')]);
const DOC_MD = pick([path.join(REPO, 'Doc', 'MD'), path.join(ROOT, 'Doc', 'MD'), path.join(ROOT, 'Q_A_Test-master', 'Doc', 'MD')]);
const OBSIDIAN = KRS ? pick([path.join(KRS, 'Data', 'Obsidian')]) : null;
const KNOWLEDGE = pick([path.join(APP_DIR, 'data', 'knowledge')]);

const KRS_SKIP = new Set(['Data', 'Service_Exchange', 'Service_Exchange_Test', '_snapshots', 'Test_KRS']);
const APP_SKIP = new Set(['node_modules', '.git', 'data', 'plugins', 'server', 'web']);
const PROJ_SKIP = new Set(['.git', 'node_modules', 'x64', 'x86', 'Debug', 'Release', 'KRS', 'Doc',
  'dist', '_dumps', 'log', '前端网页', 'webapp', 'Txt', 'Data', 'Service_Exchange', 'Service_Exchange_Test', '_snapshots']);

const COLLECTIONS = [
  { id: 'kernel', title: '内核文档', root: DOC_MD, base: 'Doc/MD', skip: null },
  { id: 'krs', title: '知识库手册', root: KRS, base: 'KRS', skip: KRS_SKIP },
  { id: 'obsidian', title: '知识域笔记', root: OBSIDIAN, base: 'KRS/Data/Obsidian', skip: null },
  { id: 'app', title: '生态侧文档', root: ROOT, base: '', skip: APP_SKIP },
  { id: 'project', title: '项目文档', root: REPO, base: '', skip: PROJ_SKIP },
  { id: 'entries', title: '知识条目', root: KNOWLEDGE, base: 'app/data/knowledge', skip: null },
];

/** 质性/状态/集合 SI 表（app/data/dm-manifest.json，由 dm_kb_gen+epi_lib 产出后拷入） */
const S = (() => {
  try { return JSON.parse(fs.readFileSync(path.join(APP_DIR, 'data', 'dm-manifest.json'), 'utf8')).si; }
  catch { return {}; }
})();

const recName = (col, disp) => `doc:${col}:${disp}`;
const sha1 = (buf) => crypto.createHash('sha1').update(buf).digest('hex');

function titleOf(text, base) {
  const line = String(text).split(/\r?\n/).find((l) => l.trim().startsWith('#'));
  return (line || '').replace(/^#+\s*/, '').trim() || base;
}

function walkMd(root, base, skip) {
  const out = [];
  if (!root || !dirExists(root)) return out;
  const walk = (dir, rel) => {
    let es = [];
    try { es = fs.readdirSync(dir, { withFileTypes: true }); } catch { return; }
    for (const e of es) {
      const p = path.join(dir, e.name);
      const r = rel ? rel + '/' + e.name : e.name;
      if (e.isDirectory()) {
        if (skip && skip.has(e.name)) continue;
        walk(p, r); continue;
      }
      if (!e.name.toLowerCase().endsWith('.md')) continue;
      out.push({ disp: base ? base + '/' + r : r, abs: p });
    }
  };
  walk(root, '');
  return out;
}

function scanFiles(cols) {
  const files = {};
  for (const c of COLLECTIONS) {
    if (cols && !cols.has(c.id)) continue;
    files[c.id] = {};
    for (const f of walkMd(c.root, c.base, c.skip)) files[c.id][f.disp] = f.abs;
  }
  return files;
}

function findAbs(col, disp) {
  for (const c of COLLECTIONS) {
    if (c.id !== col || !c.root) continue;
    if (c.base && disp.startsWith(c.base + '/')) return path.join(c.root, disp.slice(c.base.length + 1));
    if (!c.base) return path.join(c.root, disp);
  }
  return null;
}

/* 文档集合 → 专有管理库（DocManage 基础库只留 schema/方法契约；
 * 记录对象按集合落在对应类别库，由 tools/dm_migrate.py 建立） */
const LIB_BY_COL = {
  kernel: '内核文档管理知识库', krs: '手册文档管理知识库',
  obsidian: '笔记文档管理知识库', app: '生态文档管理知识库',
  project: '项目文档管理知识库', entries: '知识条目管理知识库',
};
let _libRows = null;
const _libCache = {};
async function libIds(col) {
  const want = col ? LIB_BY_COL[col] : LIB_NAME;
  if (_libCache[want]) return _libCache[want];
  if (!_libRows) {
    const r = await adapter.serviceCall('kbase.list', {});
    _libRows = (r && r.payload) || [];
  }
  for (const row of _libRows) {
    if (row && row.name === want) {
      _libCache[want] = { entry: row.id, context: row.context };
      return _libCache[want];
    }
  }
  const e = new Error(`库未挂载：${want}`); e.code = 404; throw e;
}
const colOf = (name) => name.split(':')[1];
/** 逐集合库迭代：cols(Set|null) → [{col, entry, context, existing}] */
async function* iterLibs(cols) {
  for (const col of Object.keys(LIB_BY_COL)) {
    if (cols && !cols.has(col)) continue;
    const { entry, context } = await libIds(col);
    yield { col, entry, context, existing: await existingRecords(context) };
  }
}

async function svc(op, params) {
  const r = await adapter.serviceCall(op, params);
  if (!r || r.ok === false) { const e = new Error((r && (r.err || r.error)) || (op + ' failed')); e.code = 500; throw e; }
  return r.payload;
}

async function existingRecords(context) {
  const rows = await svc('kbase.objects', { context });
  const out = {};
  for (const r of rows || []) {
    const n = r && r.name;
    if (typeof n === 'string' && n.startsWith('doc:')) out[n] = r.si;
  }
  return out;
}

async function put(entry, si, qid, body) {
  const req = { entry, si, quality: S[qid] };
  if (body.xref != null) req.dataSI = body.xref;
  else if (body.uint != null) req.dataUInt = body.uint;
  else req.data = body.data == null ? '' : String(body.data);
  await svc('kb.obj.put', req);
}

const STATUS_IDS = ['tracked', 'ok', 'changed', 'missing', 'removed', 'untracked'];
const SI_TO_STATUS = Object.fromEntries(STATUS_IDS.filter((k) => S[k]).map((k) => [S[k], k]));

async function kbBaseline(context, si) {
  const obj = await svc('kbase.object', { context, si });
  const out = {};
  for (const pr of (obj && obj.pairs) || []) {
    const m = pr.m || {};
    if (pr.q === S['doc-hash'] && m.t === 'bytes') out.hash = m.v;
    else if (pr.q === S['doc-status'] && (m.t === 'si' || m.t === 'uint')) out.statusSi = m.v;
  }
  if (out.statusSi != null) out.status = SI_TO_STATUS[out.statusSi];
  return out;
}

/** 给返回页的记录懒读 KB 基线回填状态（≤limit 条，避免全表读盘） */
async function hydrateStatus(context, state, items, cap) {
  const n = Math.min(items.length, Number(cap) || 50);
  for (let i = 0; i < n; i++) {
    const it = items[i];
    if (it.status !== '?' && it.status !== undefined) continue;
    try {
      const kb = await kbBaseline(context, it.si);
      if (kb.status) {
        it.status = kb.status;
        const c = state.records[it.id] || (state.records[it.id] = { si: it.si });
        c.status = kb.status;
        if (kb.hash && !c.hash) c.hash = kb.hash;
      }
    } catch { /* 保留 ? */ }
  }
  return items;
}

async function writeBaseline(entry, si, col, disp, ap, title, status, first, state) {
  const raw = fs.readFileSync(ap);
  const st = fs.statSync(ap);
  const now = Math.floor(Date.now() / 1000);
  if (first) {
    await adapter.serviceCall('kb.obj.put', { entry, si, quality: Q_OF_TYPE, dataSI: S['doc-record'] });
    await put(entry, si, 'doc-path', { data: disp });
    await put(entry, si, 'doc-collection', { xref: S[col] });
    await put(entry, si, 'doc-title', { data: title });
    await put(entry, si, 'doc-dir', { data: path.posix.dirname(disp) === '.' ? '' : path.posix.dirname(disp) });
    await put(entry, si, 'doc-ext', { data: path.posix.extname(disp) });
    await put(entry, si, 'managed-by', { data: 'doc-manager(前端)' });
    await put(entry, si, 'tracked-since', { uint: now });
  }
  await put(entry, si, 'doc-hash', { data: sha1(raw) });
  await put(entry, si, 'doc-size', { uint: st.size });
  await put(entry, si, 'doc-mtime', { uint: Math.floor(st.mtimeMs / 1000) });
  await put(entry, si, 'doc-status', { xref: S[status] });
  await put(entry, si, 'last-check', { uint: now });
  state.records[recName(col, disp)] = { si, hash: sha1(raw), status };
}

async function doSync(ctx, state, { collection, baseline } = {}) {
  const cols = collection ? new Set([].concat(collection)) : null;
  const files = scanFiles(cols);
  const res = { scanned: 0, created: 0, ok: 0, changed: 0, missing: 0 };
  for (const [col, fsMap] of Object.entries(files)) {
    const { entry, context } = await libIds(col);
    const existing = await existingRecords(context);
    const seen = new Set();
    for (const [disp, ap] of Object.entries(fsMap)) {
      res.scanned++;
      const name = recName(col, disp);
      seen.add(name);
      if (!(name in existing)) {
        const raw = fs.readFileSync(ap);
        let title;
        try { title = titleOf(raw.toString('utf8'), path.posix.basename(disp).replace(/\.md$/i, '')); }
        catch { title = path.posix.basename(disp); }
        const created = await svc('kb.obj.create', { entry, name });
        await writeBaseline(entry, created.si, col, disp, ap, title, 'ok', true, state);
        res.created++;
        continue;
      }
      let c = state.records[name];
      if (!c || c.hash == null) {
        const kb = await kbBaseline(context, existing[name]);
        c = Object.assign(c || {}, { si: existing[name] });
        if (kb.hash) c.hash = kb.hash;
        state.records[name] = c;
      }
      const cur = sha1(fs.readFileSync(ap));
      if (c.hash == null) { c.hash = cur; res.ok++; continue; }
      let st = 'ok';
      if (cur === c.hash) res.ok++;
      else {
        res.changed++;
        if (baseline) { await writeBaseline(entry, existing[name], col, disp, ap, '', 'ok', false, state); c.hash = cur; }
        else st = 'changed';
      }
      await put(entry, existing[name], 'doc-status', { xref: S[st] });
      await put(entry, existing[name], 'last-check', { uint: Math.floor(Date.now() / 1000) });
      c.status = st;
    }
    // 消失文件 → 缺失
    for (const [name, si] of Object.entries(existing)) {
      if (seen.has(name)) continue;
      const c = state.records[name] || (state.records[name] = { si });
      if (c.status === 'missing') continue;
      await put(entry, si, 'doc-status', { xref: S.missing });
      await put(entry, si, 'last-check', { uint: Math.floor(Date.now() / 1000) });
      c.status = 'missing';
      res.missing++;
    }
  }
  ctx.state = state; // 落盘
  return res;
}

module.exports = {
  activate(ctx) {
    const state = ctx.state.records ? ctx.state : (ctx.state = { records: {} });

    /** 单文档登记：id 或 {col, disp} 或 fs 路径 */
    async function registerOne({ id, path: p }) {
      let col, disp;
      if (id && id.startsWith('doc:')) [, col, disp] = id.split(':', 3);
      else if (id && /^[a-z]+:/.test(id)) [col, disp] = id.split(':', 2);
      else if (p) {
        const ap0 = path.resolve(p);
        for (const c of COLLECTIONS) {
          if (!c.root || !dirExists(c.root)) continue;
          const rel = path.relative(c.root, ap0);
          if (rel.startsWith('..')) continue;
          col = c.id;
          disp = c.base ? c.base + '/' + rel.replace(/\\/g, '/') : rel.replace(/\\/g, '/');
          break;
        }
        if (!col) { const e = new Error('路径不在任何文档集合内：' + p); e.code = 400; throw e; }
      } else { const e = new Error('需要 id 或 path'); e.code = 400; throw e; }
      const { entry, context } = await libIds(col);
      const existing = await existingRecords(context);
      const ap = findAbs(col, disp);
      if (!ap || !fs.existsSync(ap)) { const e = new Error(`文件不存在：${col}:${disp}`); e.code = 404; throw e; }
      const name = recName(col, disp);
      const raw = fs.readFileSync(ap);
      const title = titleOf(raw.toString('utf8'), path.posix.basename(disp).replace(/\.md$/i, ''));
      const first = !(name in existing);
      const si = first ? (await svc('kb.obj.create', { entry, name })).si : existing[name];
      await writeBaseline(entry, si, col, disp, ap, title, 'ok', first, state);
      ctx.state = state;
      return { si, id: name, status: 'ok', created: first };
    }

    return {
      commands: {
        async sync(args) { return doSync(ctx, state, args); },

        async check({ collection } = {}) {
          const cols = collection ? new Set([].concat(collection)) : null;
          const files = scanFiles(cols);
          const res = { checked: 0, ok: 0, changed: 0, missing: 0, untracked: 0 };
          for await (const { col, entry, context, existing } of iterLibs(cols)) {
            for (const disp of Object.keys(files[col] || {}))
              if (!(recName(col, disp) in existing)) res.untracked++;
            for (const [name, si] of Object.entries(existing)) {
              const disp = name.split(':', 3)[2];
              res.checked++;
              let c = state.records[name];
              if (!c || c.hash == null) {
                const kb = await kbBaseline(context, si);
                c = Object.assign(c || {}, { si });
                if (kb.hash) c.hash = kb.hash;
                state.records[name] = c;
              }
              const ap = files[col] && files[col][disp];
              let st;
              if (!ap || !fs.existsSync(ap)) { st = 'missing'; res.missing++; }
              else { st = sha1(fs.readFileSync(ap)) === c.hash ? 'ok' : 'changed'; res[st]++; }
              await put(entry, si, 'doc-status', { xref: S[st] });
              await put(entry, si, 'last-check', { uint: Math.floor(Date.now() / 1000) });
              c.status = st;
            }
          }
          ctx.state = state;
          return res;
        },

        async register(args) { return registerOne(args); },

        async rebaseline({ id } = {}) {
          let n = 0;
          for await (const { col, entry, existing } of iterLibs(null)) {
            const targets = id === 'all' ? Object.keys(existing) : [id];
            for (const name of targets) {
              if (!(name in existing)) continue;
              const disp = name.split(':', 3)[2];
              const ap = findAbs(col, disp);
              if (!ap || !fs.existsSync(ap)) continue;
              const raw = fs.readFileSync(ap);
              const title = titleOf(raw.toString('utf8'), path.posix.basename(disp).replace(/\.md$/i, ''));
              await writeBaseline(entry, existing[name], col, disp, ap, title, 'ok', false, state);
              n++;
            }
          }
          ctx.state = state;
          return { rebaselined: n };
        },

        async deregister({ id } = {}) {
          const { entry, context } = await libIds(colOf(id));
          const existing = await existingRecords(context);
          const si = existing[id];
          if (!si) { const e = new Error('记录不存在：' + id); e.code = 404; throw e; }
          await svc('kb.obj.remove', { entry, si });
          delete state.records[id];
          ctx.state = state;
          return { done: true, id };
        },

        async prune({ collection } = {}) {
          const cols = collection ? new Set([].concat(collection)) : null;
          let n = 0;
          for await (const { entry, existing } of iterLibs(cols)) {
            for (const [name, si] of Object.entries(existing)) {
              if ((state.records[name] || {}).status === 'missing') {
                await svc('kb.obj.remove', { entry, si });
                delete state.records[name];
                n++;
              }
            }
          }
          ctx.state = state;
          return { pruned: n };
        },

        async list({ collection, status, limit, offset } = {}) {
          const cols = collection ? new Set([].concat(collection)) : null;
          const items = [];
          const ctxOf = {};
          for await (const { col, context, existing } of iterLibs(cols)) {
            for (const [name, si] of Object.entries(existing)) {
              const disp = name.split(':', 3)[2];
              const st = (state.records[name] || {}).status || '?';
              if (status && st !== status) continue;
              ctxOf[name] = context;
              items.push({ id: name, si, col, status: st, file: disp, docIndexId: `${col}:${disp}` });
            }
          }
          items.sort((a, b) => a.file.localeCompare(b.file, 'zh'));
          const total = items.length;
          const off = Math.max(0, Number(offset) || 0);
          const page = items.slice(off, off + (Number(limit) || 200));
          for (const it of page) await hydrateStatus(ctxOf[it.id], state, [it], 1);
          ctx.state = state;
          return { items: page, total };
        },

        async search({ q, limit } = {}) {
          const k = String(q || '').toLowerCase();
          const hits = [];
          const ctxOf = {};
          for await (const { col, context, existing } of iterLibs(null)) {
            for (const [name, si] of Object.entries(existing)) {
              if (!k || name.toLowerCase().includes(k)) {
                const disp = name.split(':', 3)[2];
                ctxOf[name] = context;
                hits.push({ id: name, si, col, status: (state.records[name] || {}).status || '?', file: disp, docIndexId: `${col}:${disp}` });
              }
            }
          }
          const page = hits.slice(0, Number(limit) || 100);
          for (const it of page) await hydrateStatus(ctxOf[it.id], state, [it], 1);
          ctx.state = state;
          return { results: page, total: hits.length };
        },

        async stats() {
          const byCollection = {}, byStatus = {};
          let total = 0;
          for await (const { existing } of iterLibs(null)) {
            for (const name of Object.keys(existing)) {
              const col = name.split(':')[1];
              const st = (state.records[name] || {}).status || '?';
              byCollection[col] = (byCollection[col] || 0) + 1;
              byStatus[st] = (byStatus[st] || 0) + 1;
              total++;
            }
          }
          return { total, byCollection, byStatus };
        },

        async locate({ id } = {}) {
          const [, col, disp] = String(id || '').split(':', 3);
          const ap = findAbs(col, disp);
          return { id, collection: col, abs: ap, exists: !!(ap && fs.existsSync(ap)) };
        },

        /** 记录详情 + 预览（透传 docs-index.read） */
        async doc({ id } = {}) {
          const { context } = await libIds(colOf(id));
          const existing = await existingRecords(context);
          const si = existing[id];
          if (!si) { const e = new Error('记录不存在：' + id); e.code = 404; throw e; }
          const [, col, disp] = id.split(':', 3);
          const rec = { id, si, col, file: disp, status: (state.records[id] || {}).status || '?', docIndexId: `${col}:${disp}` };
          try { rec.preview = await ctx.call('docs-index', 'read', { id: rec.docIndexId }); } catch { rec.preview = null; }
          return rec;
        },
      },
    };
  },
};
