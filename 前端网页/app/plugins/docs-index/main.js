/**
 * 文档检索插件：聚合全仓库 Markdown 文档为统一可检索索引。
 *
 * 集合（collection）：
 *   kernel   内核文档    —— Doc/MD/**（开发布局：仓库根/Doc/MD）
 *   krs      知识库手册  —— KRS/<库>/xxx.md（意向性对象手册等，排除 Data/Service_Exchange）
 *   obsidian 知识域笔记  —— KRS/Data/Obsidian/**
 *   app      生态侧文档  —— 前端（webapp）下的手册/docs/交付说明等
 *   project  项目文档    —— 仓库根/包根的 README·AGENTS·INSTALL 及 MCP/skills 说明
 *   entries  知识条目    —— app/data/knowledge（kbase-write 插件沉淀的条目）
 *
 * 命令：collections / list / search / read / stats / refresh。
 * 各集合根目录按候选路径探测，不存在即跳过——开发布局与 dist 包布局通用。
 */
'use strict';

const fs = require('fs');
const path = require('path');

const ROOT = path.join(__dirname, '..', '..', '..'); // 前端网页（dev）/ webapp（dist）
const exists = (p) => { try { return fs.statSync(p).isDirectory(); } catch { return false; } };
const pick = (cands) => cands.find(exists) || null;

const REPO = path.join(ROOT, '..'); // dev: 仓库根；dist: 包根
const KRS = pick([path.join(REPO, 'KRS'), path.join(ROOT, 'KRS')]);
const DOC_MD = pick([
  path.join(ROOT, 'Q_A_Test-master', 'Doc', 'MD'),
  path.join(REPO, 'Doc', 'MD'),
  path.join(ROOT, 'Doc', 'MD'),
]);
const OBSIDIAN = KRS ? pick([path.join(KRS, 'Data', 'Obsidian')]) : null;
const KNOWLEDGE = pick([path.join(ROOT, 'app', 'data', 'knowledge')]);

const KRS_SKIP = new Set(['Data', 'Service_Exchange', 'Service_Exchange_Test', '_snapshots', 'Test_KRS']);
const MAX_TEXT = 400 * 1024;

/** 集合定义：root 为绝对路径，walk 决定是否递归/过滤 */
const COLLECTIONS = [
  { id: 'kernel', title: '内核文档', hint: 'Doc/MD' },
  { id: 'krs', title: '知识库手册', hint: 'KRS 各库' },
  { id: 'obsidian', title: '知识域笔记', hint: 'KRS/Data/Obsidian' },
  { id: 'app', title: '生态侧文档', hint: '前端网页' },
  { id: 'project', title: '项目文档', hint: '仓库根/包根' },
  { id: 'entries', title: '知识条目', hint: 'app/data/knowledge' },
];
const COL_TITLE = Object.fromEntries(COLLECTIONS.map((c) => [c.id, c.title]));

let _docs = null; // [{id,title,collection,file,dir,size,mtime,text}]

function titleOf(text, fallback) {
  const line = text.split(/\r?\n/).find((l) => l.trim().startsWith('#'));
  return (line || '').replace(/^#+\s*/, '').trim() || fallback;
}

function pushDoc(out, collection, abs, display) {
  let text = '';
  let st = null;
  try { st = fs.statSync(abs); text = fs.readFileSync(abs, 'utf8'); } catch { return; }
  if (st.size > MAX_TEXT) text = text.slice(0, MAX_TEXT);
  const base = path.basename(abs, '.md');
  out.push({
    id: collection + ':' + display,
    title: titleOf(text, base),
    collection,
    file: display,
    dir: path.dirname(display).replace(/\\/g, '/').replace(/^\.$/, ''),
    size: st.size,
    mtime: st.mtimeMs,
    text,
  });
}

/** 递归收集 dir 下全部 .md（skip 对每个层级目录名生效，用于排除数据副本/构建产物） */
function walkMd(out, collection, dir, rel, displayBase, skip) {
  let entries = [];
  try { entries = fs.readdirSync(dir, { withFileTypes: true }); } catch { return; }
  for (const e of entries) {
    const p = path.join(dir, e.name);
    const r = rel ? rel + '/' + e.name : e.name;
    if (e.isDirectory()) {
      if (skip && skip.has(e.name)) continue;
      walkMd(out, collection, p, r, displayBase, skip);
      continue;
    }
    if (!e.name.toLowerCase().endsWith('.md')) continue;
    pushDoc(out, collection, p, (displayBase ? displayBase + '/' : '') + r);
  }
}

function collect() {
  const out = [];

  // 内核文档 Doc/MD
  if (DOC_MD) walkMd(out, 'kernel', DOC_MD, '', 'Doc/MD');

  // 知识库手册：KRS/<库>/*.md（仅库目录顶层）
  if (KRS) {
    let libs = [];
    try { libs = fs.readdirSync(KRS, { withFileTypes: true }); } catch { libs = []; }
    for (const e of libs) {
      if (!e.isDirectory() || KRS_SKIP.has(e.name)) continue;
      walkMd(out, 'krs', path.join(KRS, e.name), '', `KRS/${e.name}`);
    }
  }

  // Obsidian 知识域笔记
  if (OBSIDIAN) walkMd(out, 'obsidian', OBSIDIAN, '', 'KRS/Data/Obsidian');

  // 生态侧文档：前端（webapp）目录内全部 md，跳过 data/plugins/server/web 内部与 node_modules
  walkMd(out, 'app', ROOT, '', '', new Set(['node_modules', '.git', 'data', 'plugins', 'server', 'web']));

  // 项目文档：仓库根/包根的 README·AGENTS·INSTALL 与各项目自带 md（跳过 KRS/Doc/dist/数据目录——已由其他集合覆盖）
  walkMd(out, 'project', REPO, '', '', new Set(['.git', 'node_modules', 'x64', 'x86', 'Debug', 'Release', 'KRS', 'Doc', 'dist', '_dumps', 'log', '前端网页', 'webapp', 'Txt', 'Data', 'Service_Exchange']));

  // 知识条目（kbase-write）
  if (KNOWLEDGE) walkMd(out, 'entries', KNOWLEDGE, '', 'app/data/knowledge');

  // 去重（同一路径被两个集合覆盖时保留先出现的）
  const seen = new Set();
  return out.filter((d) => { const k = d.collection + '|' + d.file; if (seen.has(k)) return false; seen.add(k); return true; });
}

function docs() { if (!_docs) _docs = collect(); return _docs; }
function byId(id) { return docs().find((d) => d.id === id) || null; }

function stats() {
  const per = {};
  for (const d of docs()) per[d.collection] = (per[d.collection] || 0) + 1;
  return {
    docs: docs().length,
    collections: COLLECTIONS.map((c) => ({ id: c.id, title: c.title, hint: c.hint, count: per[c.id] || 0 })).filter((c) => c.count > 0),
  };
}

function snippet(text, q) {
  const idx = text.toLowerCase().indexOf(q.toLowerCase());
  if (idx < 0) return '';
  const lineStart = text.lastIndexOf('\n', idx) + 1;
  return text.slice(Math.max(lineStart, idx - 40), idx + 90).replace(/\s+/g, ' ').trim();
}

module.exports = {
  activate() {
    return {
      commands: {
        /** 集合清单（带计数） */
        async collections() { return { collections: stats().collections }; },

        /** 浏览：按集合（可选目录前缀）列文档 */
        async list({ collection, dir, offset, limit } = {}) {
          let items = docs();
          if (collection) items = items.filter((d) => d.collection === collection);
          if (dir) items = items.filter((d) => d.dir === dir || d.dir.startsWith(dir + '/'));
          const total = items.length;
          const off = Math.max(0, Number(offset) || 0);
          const lim = Math.min(Math.max(1, Number(limit) || 200), 500);
          items = items.slice(off, off + lim).map(({ text, ...rest }) => rest);
          return { items, total };
        },

        /** 全文检索：标题加权 > 目录 > 正文；可按集合过滤 */
        async search({ q, collection, limit } = {}) {
          const k = String(q || '').trim().toLowerCase();
          const all = docs().filter((d) => !collection || d.collection === collection);
          if (!k) return { results: [], total: all.length };
          const scored = [];
          for (const d of all) {
            let score = 0;
            if (d.title.toLowerCase().includes(k)) score += 50;
            if (d.file.toLowerCase().includes(k)) score += 20;
            if (d.dir.toLowerCase().includes(k)) score += 8;
            if (d.text.toLowerCase().includes(k)) score += 5;
            if (!score) continue;
            scored.push({
              score,
              id: d.id, title: d.title, file: d.file, dir: d.dir,
              collection: d.collection, collectionTitle: COL_TITLE[d.collection] || d.collection,
              snippet: snippet(d.text, k),
            });
          }
          scored.sort((a, b) => b.score - a.score || a.title.localeCompare(b.title, 'zh'));
          return { results: scored.slice(0, Number(limit) || 40), total: scored.length, docs: all.length };
        },

        /** 读文档全文（按 list/search 返回的 id） */
        async read({ id } = {}) {
          const d = byId(String(id || ''));
          if (!d) { const e = new Error('文档不存在：' + id); e.code = 404; throw e; }
          // 手册等可能被外部重建——读盘取新，失败回退索引缓存
          const abs = findAbs(d);
          let text = d.text;
          if (abs) { try { text = fs.readFileSync(abs, 'utf8'); } catch { /* 用缓存 */ } }
          return { id: d.id, title: d.title, file: d.file, dir: d.dir, collection: d.collection, collectionTitle: COL_TITLE[d.collection] || d.collection, size: d.size, text };
        },

        async stats() { return { ...stats(), root: path.relative(ROOT, DOC_MD || ROOT).replace(/\\/g, '/') }; },

        /** 重建索引（文档增删后调用） */
        async refresh() { _docs = null; return stats(); },
      },
    };
  },
};

/** id 中登记的是展示路径；按集合前缀还原绝对路径 */
function findAbs(d) {
  const rel = d.file;
  switch (d.collection) {
    case 'kernel': return DOC_MD && rel.startsWith('Doc/MD/') ? path.join(DOC_MD, rel.slice(7)) : null;
    case 'krs': return KRS && rel.startsWith('KRS/') ? path.join(KRS, rel.slice(4)) : null;
    case 'obsidian': return OBSIDIAN && rel.startsWith('KRS/Data/Obsidian/') ? path.join(OBSIDIAN, rel.slice(18)) : null;
    case 'app': return path.join(ROOT, rel);
    case 'entries': return KNOWLEDGE && rel.startsWith('app/data/knowledge/') ? path.join(KNOWLEDGE, rel.slice(19)) : null;
    case 'project': return path.join(REPO, rel);
    default: return null;
  }
}
