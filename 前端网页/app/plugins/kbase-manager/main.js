/**
 * 知识库管理插件（Node 侧）
 *
 * 面向两类知识源：
 *   - `KRS\*.txt`            超索引落盘的知识单元（二进制序列化对象）
 *   - `KRS\Data\Obsidian\Q_A` 中文双链知识域（质性/质料）
 *
 * 提供：统计 / 全文搜索 / 反向链接 / 双链关系图。为后续"知识库 CRUD 与内核写入"预留接口。
 */
'use strict';

const fs = require('fs');
const path = require('path');

const APP = path.join(__dirname, '..', '..');
const ROOT = path.join(APP, '..');
// 与 server/kernel-adapter.js 同一套候选：环境变量优先，其次旧工作区布局，最后内核仓库布局
const KRS_CANDIDATES = [
  process.env.KRS_DIR,
  path.join(ROOT, 'Q_A_Test-master', 'KRS'),
  path.join(ROOT, '..', 'KRS'),
].filter(Boolean);
const KRS = KRS_CANDIDATES.find((p) => {
  try { return fs.statSync(p).isDirectory(); } catch { return false; }
}) || KRS_CANDIDATES[KRS_CANDIDATES.length - 1];
const OBS = path.join(KRS, 'Data', 'Obsidian', 'Q_A');

let _notes = null;      // { title, file, text, links[] }
let _links = null;      // { from, to }[]

function collectNotes() {
  const out = [];
  const walk = (dir, rel) => {
    let entries = [];
    try { entries = fs.readdirSync(dir, { withFileTypes: true }); } catch { return; }
    for (const e of entries) {
      const p = path.join(dir, e.name);
      const r = rel ? `${rel}/${e.name}` : e.name;
      if (e.isDirectory()) { walk(p, r); continue; }
      if (!e.name.endsWith('.md')) continue;
      let text = '';
      try { text = fs.readFileSync(p, 'utf8'); } catch { /* ignore */ }
      const title = (text.split(/\r?\n/).find((l) => l.trim().startsWith('#')) || '').replace(/^#+\s*/, '').trim() || path.basename(e.name, '.md');
      const links = [...text.matchAll(/\[\[([^\]|]+)(?:\|[^\]]+)?\]\]/g)].map((m) => m[1].trim());
      out.push({ title, file: r, text, links, size: Buffer.byteLength(text, 'utf8') });
    }
  };
  walk(OBS, '');
  out.sort((a, b) => a.file.localeCompare(b.file, 'zh'));
  return out;
}

function ensure() {
  if (_notes) return;
  _notes = collectNotes();
  _links = [];
  const byTitle = new Map(_notes.map((n) => [n.title, n.file]));
  for (const n of _notes) for (const t of n.links) if (byTitle.has(t)) _links.push({ from: n.file, to: byTitle.get(t) });
}

const UNIT_TTL_MS = 30000;
let _unitCount = { at: 0, count: null };

function countKrsUnits(force) {
  const now = Date.now();
  if (!force && _unitCount.count !== null && now - _unitCount.at < UNIT_TTL_MS) {
    return _unitCount.count;
  }
  let count = 0;
  const walk = (dir) => {
    let entries = [];
    try { entries = fs.readdirSync(dir, { withFileTypes: true }); } catch { return; }
    for (const e of entries) {
      if (e.isDirectory()) { walk(path.join(dir, e.name)); continue; }
      if (!e.name.endsWith('.txt')) continue;
      const id = Number(path.basename(e.name, '.txt'));
      if (Number.isFinite(id)) count++;
    }
  };
  walk(KRS);
  _unitCount = { at: Date.now(), count };
  return count;
}

module.exports = {
  activate(ctx) {
    return {
      commands: {
        async stats() {
          ensure();
          const units = countKrsUnits(false);
          return {
            units,
            notes: _notes.length,
            links: _links.length,
            placeholders: _notes.filter((n) => n.size === 0).length,
            krsPath: path.relative(ROOT, KRS).replace(/\\/g, '/'),
          };
        },

        async refresh() {
          _notes = null; _links = null;
          _unitCount = { at: 0, count: null };
          ensure();
          return { ok: true, notes: _notes.length, units: countKrsUnits(true) };
        },

        async search({ q, limit } = {}) {
          ensure();
          const k = String(q || '').trim().toLowerCase();
          if (!k) return { results: [] };
          const hits = [];
          for (const n of _notes) {
            const idx = n.text.toLowerCase().indexOf(k);
            if (n.title.toLowerCase().includes(k) || idx >= 0) {
              const snippet = idx >= 0 ? n.text.slice(Math.max(0, idx - 30), idx + 60).replace(/\s+/g, ' ') : '';
              hits.push({ title: n.title, file: n.file, size: n.size, snippet });
              if (hits.length >= (Number(limit) || 50)) break;
            }
          }
          return { results: hits };
        },

        async backlinks({ file } = {}) {
          ensure();
          const target = String(file || '');
          const src = _links.filter((l) => l.to === target).map((l) => {
            const n = _notes.find((x) => x.file === l.from);
            return { file: l.from, title: n ? n.title : l.from };
          });
          const out = _links.filter((l) => l.from === target).map((l) => {
            const n = _notes.find((x) => x.file === l.to);
            return { file: l.to, title: n ? n.title : l.to };
          });
          return { backlinks: src, outlinks: out };
        },

        async graph() {
          ensure();
          const nodes = _notes.map((n) => ({ id: n.file, title: n.title, size: n.size }));
          return { nodes, edges: _links, nodeCount: nodes.length, edgeCount: _links.length };
        },
      },
    };
  },
};
