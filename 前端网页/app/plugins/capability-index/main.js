/**
 * 能力索引（Capability Index）
 *
 * 回答"没有文档 AI 不知道该用什么"：把
 *   - 插件（id/名称/描述/命令）
 *   - 技能（.opencode/skill/* 的 name/description）
 *   - 内核文档（Doc/MD 项目分类与数量）
 *   - 映射（Map 定义数量）
 * 汇总为一份可搜索目录。
 */
'use strict';

const fs = require('fs');
const path = require('path');
const docIndex = require('../../server/doc-index.js');
const pluginHost = require('../../server/plugin-host.js');

const APP = path.join(__dirname, '..', '..');
const ROOT = path.join(APP, '..');
const REPO = path.join(ROOT, '..'); // dev: 仓库根；dist: 包根
const dirExists = (p) => { try { return fs.statSync(p).isDirectory(); } catch { return false; } };
const SKILL_ROOTS = [
  path.join(REPO, '.devin', 'skills'),
  path.join(REPO, '.agents', 'skills'),
  path.join(REPO, '.opencode', 'skill'),
  path.join(ROOT, '.opencode', 'skill'),
].filter(dirExists);
const DOC = docIndex.DOC;

const CACHE_TTL_MS = 30000;
let _cache = null;
let _cacheAt = 0;

function readPlugins() {
  return pluginHost.scan().map((m) => ({
    type: '插件', id: m.id || m.dir, title: m.name || m.id || m.dir,
    desc: m.description || '', where: 'app/plugins/' + (m.dir || m.id),
    commands: ((m.contributes && m.contributes.commands) || []).map((c) => c.title || c.id),
  }));
}

function parseSkillFrontmatter(text, fallbackName) {
  const fm = /^---\r?\n([\s\S]*?)\r?\n---/.exec(text);
  const block = fm ? fm[1] : text;
  const name = (/^name:\s*(.+)$/m.exec(block) || [])[1] || fallbackName;
  let desc = '';
  const dm = /^description:\s*(.*)$/m.exec(block);
  if (dm) {
    const first = dm[1].trim();
    if (first && first !== '>' && first !== '|' && first !== '>-' && first !== '|-') {
      desc = first.replace(/^['"]|['"]$/g, '');
    } else {
      const after = block.slice(dm.index + dm[0].length).split(/\r?\n/);
      const lines = [];
      for (const l of after) {
        if (!l) continue;
        if (/^\s+/.test(l)) lines.push(l.trim());
        else break;
      }
      desc = lines.join(' ');
    }
  }
  return { name: name.trim(), desc: desc.trim() };
}

function readSkills() {
  const out = [];
  const seen = new Set();
  for (const sroot of SKILL_ROOTS) {
    let dirs = [];
    try { dirs = fs.readdirSync(sroot, { withFileTypes: true }).filter((e) => e.isDirectory()).map((e) => e.name); } catch { continue; }
    for (const d of dirs) {
      try {
        const text = fs.readFileSync(path.join(sroot, d, 'SKILL.md'), 'utf8');
        const { name, desc } = parseSkillFrontmatter(text, d);
        if (seen.has(name)) continue;
        seen.add(name);
        out.push({ type: '技能', id: name, title: name, desc, where: path.relative(REPO, path.join(sroot, d)).replace(/\\/g, '/') });
      } catch { /* ignore */ }
    }
  }
  return out;
}

function readDocsAndMaps() {
  const idx = docIndex.index();
  const docs = (idx.projects || []).map((pr) => ({
    type: '文档',
    id: pr.name,
    title: pr.name,
    desc: `${pr.docs + pr.maps} 篇手册（映射 ${pr.maps}）`,
    where: pr.name === 'Other' ? 'Doc/MD' : 'Doc/MD/Lib_Introduce/' + pr.name,
  }));
  return { docs, maps: idx.totals ? idx.totals.maps : (idx.maps || []).length };
}

function catalog(force) {
  const now = Date.now();
  const curPlugins = pluginHost.scan().length;
  if (!force && _cache && now - _cacheAt < CACHE_TTL_MS && _cache.plugins.length === curPlugins) {
    return _cache;
  }
  const plugins = readPlugins();
  const skills = readSkills();
  const { docs, maps } = readDocsAndMaps();
  _cache = {
    plugins, skills, docs,
    summary: {
      plugins: plugins.length,
      skills: skills.length,
      docProjects: docs.length,
      maps,
      generatedAt: new Date().toISOString(),
    },
  };
  _cacheAt = now;
  return _cache;
}

module.exports = {
  activate() {
    return {
      commands: {
        async catalog({ refresh } = {}) { return catalog(!!refresh); },
        async refresh() { return catalog(true); },
        async search({ q, limit } = {}) {
          const c = catalog();
          const entries = [...c.plugins, ...c.skills, ...c.docs];
          const k = String(q || '').trim().toLowerCase();
          const hits = k
            ? entries.filter((e) => (e.title + ' ' + e.desc + ' ' + (e.commands || []).join(' ')).toLowerCase().includes(k))
            : entries;
          return { results: hits.slice(0, Number(limit) || 60), total: entries.length, summary: c.summary };
        },
      },
    };
  },
};
