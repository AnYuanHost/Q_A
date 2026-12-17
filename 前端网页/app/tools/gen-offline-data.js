/**
 * 离线数据快照生成器
 *
 * 从真实项目数据（KRS 目录 + 案例矩阵结果）生成 web/js/offline-data.js，
 * 使前端在 file:// 或无后端环境下也能完整演示（数据源层自动降级，见 data-source.js）。
 *
 * 用法：node tools/gen-offline-data.js
 * 输出：web/js/offline-data.js（window.QA_OFFLINE_DATA = {...}）
 */
'use strict';

// 离线快照生成固定走静态 KRS 扫描，禁止触发 service-exchange 拉起内核 daemon
process.env.KERNEL_MODE = 'mock';

const fs = require('fs');
const path = require('path');

const APP_DIR = path.join(__dirname, '..');
const ROOT = path.join(APP_DIR, '..');
// 与 kernel-adapter.js 同一套候选：zyq 工作区布局 → 内核源码工作区布局
const KRS_CANDIDATES = [
  process.env.KRS_DIR,
  path.join(ROOT, 'Q_A_Test-master', 'KRS'),
  path.join(ROOT, '..', 'KRS'),
].filter(Boolean);
const KRS_DIR = KRS_CANDIDATES.find((p) => {
  try { return fs.statSync(p).isDirectory(); } catch { return false; }
}) || KRS_CANDIDATES[KRS_CANDIDATES.length - 1];
const CASE_JSON = path.join(APP_DIR, 'server', 'data', 'case-results.json');
const OUT = path.join(APP_DIR, 'web', 'js', 'offline-data.js');
const ledger = require(path.join(APP_DIR, 'server', 'ledger.js'));

/** KRS 目录时间戳 → 快照标签（与 kernel-adapter 的 krsSnapshotLabel 同规则，保证 live/offline 一致） */
function krsSnapshotLabel() {
  const pad = (n) => String(n).padStart(2, '0');
  try {
    const d = fs.statSync(KRS_DIR).mtime;
    return `Q_A_Test @ ${d.getFullYear()}-${pad(d.getMonth() + 1)}-${pad(d.getDate())} ${pad(d.getHours())}:${pad(d.getMinutes())}`;
  } catch {
    return 'Q_A_Test';
  }
}

/** 已知超索引的语义标注（与 kernel-adapter.js 保持一致） */
const KNOWN_SUPER_INDEX = {
  65576: { label: '解决方案入口', note: 'Execute\\h.cpp\\Main.cpp 中硬编码的解决方案超索引' },
  65540: { label: 'CMD 显示信息', note: '序列化对象内含 "CMD显示信息" 中文标签（实测）' },
};

/** 递归收集目录下所有文件（相对路径 + 元数据，深度与 kernel-adapter._walkAsync 对齐为 8） */
function scanDir(baseDir) {
  const out = [];
  const walk = (dir, rel, depth) => {
    if (depth > 8) return;
    let entries = [];
    try { entries = fs.readdirSync(dir, { withFileTypes: true }); } catch { return; }
    for (const e of entries) {
      const p = path.join(dir, e.name);
      const r = rel ? `${rel}/${e.name}` : e.name;
      if (e.isDirectory()) { walk(p, r, depth + 1); continue; }
      let st = null;
      try { st = fs.statSync(p); } catch { /* ignore */ }
      out.push({ rel: r, name: e.name, size: st ? st.size : 0, mtime: st ? st.mtime.toISOString() : null });
    }
  };
  walk(baseDir, '', 0);
  return out;
}

// ---- 超索引单元（全量计数与 live kernel-adapter 完全同源：同时覆盖 <SI>.txt 与 merged.txt 单文件合并对象） ----
const MAX_OFFLINE_SI = 500;
let totalSuperIndexCount = 0;
let superIndex = [];

// ---- 解决方案（与 live 同源：复用 kernel-adapter 的全 KRS .lan/.pi 扫描 + dir 分组字段） ----
let solutions = [];

// ---- 中文知识域（Obsidian 知识库，递归） ----
const domains = [];
{
  const obsidian = path.join(KRS_DIR, 'Data', 'Obsidian', 'Q_A');
  const walk = (dir, rel) => {
    let entries = [];
    try { entries = fs.readdirSync(dir, { withFileTypes: true }); } catch { return; }
    for (const e of entries) {
      const p = path.join(dir, e.name);
      const r = rel ? `${rel}/${e.name}` : e.name;
      if (e.isDirectory()) { walk(p, r); continue; }
      if (!e.name.endsWith('.md')) continue;
      let st = null;
      try { st = fs.statSync(p); } catch { /* ignore */ }
      let title = path.basename(e.name, '.md');
      try {
        const first = fs.readFileSync(p, 'utf8').split(/\r?\n/).find((l) => l.trim());
        if (first && first.startsWith('#')) title = first.replace(/^#+\s*/, '').trim();
      } catch { /* 用文件名兜底 */ }
      domains.push({ title, file: r, size: st ? st.size : 0, placeholder: st ? st.size === 0 : false });
    }
  };
  walk(obsidian, '');
  domains.sort((a, b) => a.file.localeCompare(b.file, 'zh'));
}

// ---- 运行时数据（运行快照\Deubg_Test） ----
const runtimeFiles = scanDir(path.join(ROOT, '运行快照', 'Deubg_Test', 'KRS'));
const runtimeLastWrite = runtimeFiles.reduce((m, f) => (f.mtime && f.mtime > m ? f.mtime : m), '');

// ---- 内核案例矩阵（VS2026 实测结果） ----
let kernelCases = null;
try {
  kernelCases = JSON.parse(fs.readFileSync(CASE_JSON, 'utf8'));
} catch { /* 未跑过矩阵时为 null */ }

// ---- 项目问题台账（解析《项目手册.md》第五章，与 adapter 共用 ledger.js） ----
let issues = { total: 0, open: 0, issues: [], source: '项目手册.md（快照）' };
try {
  issues = ledger.readLedger(path.join(ROOT, '项目手册.md'), '项目手册.md（快照）');
} catch { /* 台账缺失时为空 */ }

// ---- 知识库分组 + 引用边 + 方案归属/流图（与 live 同源：直接复用 kernel-adapter） ----
(async () => {
const adapter = require(path.join(APP_DIR, 'server', 'kernel-adapter.js'));
const topUnits = await adapter.listSuperIndex(MAX_OFFLINE_SI);
const liveStatus = await adapter.getStatus();
totalSuperIndexCount = liveStatus.superIndexCount || topUnits.length;
superIndex = topUnits.slice(0, MAX_OFFLINE_SI);
const haveKnown = new Set(superIndex.map((x) => x.superIndex));
for (const kid of Object.keys(KNOWN_SUPER_INDEX).map(Number)) {
  if (!haveKnown.has(kid)) {
    try {
      const hit = await adapter.getSuperIndex(kid);
      if (hit) {
        superIndex.push({ superIndex: hit.superIndex, path: hit.path, size: hit.size, modified: hit.modified, label: hit.label, note: hit.note });
        haveKnown.add(kid);
      }
    } catch { }
  }
}
superIndex.sort((a, b) => a.superIndex - b.superIndex);
try { await adapter.auditSolutionOwners(); } catch { /* 归属预热失败不阻塞 */ }
solutions = await adapter.listSolutions();
// 补齐离线方案源码，使离线模式下点击任意方案均可高亮展示与绘制流图
for (const s of solutions) {
  if (s.source == null && s.krsRel) {
    try { s.source = fs.readFileSync(path.join(KRS_DIR, s.krsRel), 'utf8'); } catch { }
  }
}
let solutionGraphs = { items: [], edges: [] };
try { solutionGraphs = await adapter.listSolutionGraphs(); } catch { }
let inspect = null;
try { inspect = await adapter.getInspect(); } catch { /* 检视快照缺失不阻塞 */ }
const kbases = await adapter.listKnowledgeBases();
let kbDepend = null;
try { kbDepend = await adapter.kbDependGraph(); } catch { }
let kbCategories = null;
try { kbCategories = await adapter.kbCategories(); } catch { }
let kbLifecycle = null;
try { kbLifecycle = await adapter.kbLifecycleCatalog(); } catch { }
let mapOverviews = null;
try { mapOverviews = adapter.getMapOverviewsSnapshot(); } catch { }
let solutionOverviews = null;
try { solutionOverviews = adapter.getSolutionOverviewsSnapshot(); } catch { }
const kbasesData = {};
let sharedNames = {};
const MAX_KB_ENTRIES = 120;
for (const b of kbases) {
  try {
    const detail = await adapter.getKnowledgeBase(b.id);
    if (detail.names && Object.keys(detail.names).length > Object.keys(sharedNames).length) {
      sharedNames = detail.names;
    }
    const slimEntries = (detail.entries || []).slice(0, MAX_KB_ENTRIES).map((e, idx) => {
      const copy = { ...e };
      if (idx >= 12) delete copy.pairs;
      else if (Array.isArray(copy.pairs) && copy.pairs.length > 16) copy.pairs = copy.pairs.slice(0, 16);
      return copy;
    });
    const { names: _omitNames, ...rest } = detail;
    kbasesData[b.id] = { ...rest, entries: slimEntries };
  } catch { /* 单库失败不阻塞整体 */ }
}

const snapshot = {
  generatedAt: new Date().toISOString(),
  source: `${path.relative(ROOT, KRS_DIR).replace(/\\/g, '/')} + case-results.json`,
  status: {
    mode: 'offline',
    system: '庞杂系统 Q_A 内核',
    snapshot: krsSnapshotLabel(),
    uptimeSec: 0,
    superIndexCount: totalSuperIndexCount,
    solutionEntrypoint: 65576,
    runtimeData: { present: runtimeFiles.length > 0, lastWrite: runtimeLastWrite, fileCount: runtimeFiles.length },
    kernelLink: null,
    notes: [
      '离线快照模式：数据由 tools/gen-offline-data.js 从真实 KRS 目录生成',
      '启动后端（start-all.cmd）即可切换为实时服务模式，页面零改动',
    ],
  },
  superIndex,
  solutions,
  solutionGraphs,
  domains,
  polling: {
    mode: 'offline',
    machines: [
      { name: 'KRSPollingDrivenZero', role: '零轮询机 · 智能体根结构', state: 'idle', round: 0 },
      { name: 'PollingDriven_Base', role: '轮询机 · 询问可执行问答节点', state: 'waiting', round: 0 },
      { name: 'PDZ_KRS_Pipe', role: '轮询机 ↔ KRS 数据管道', state: 'linked', round: 0 },
    ],
    questionFlow: [
      { state: '不可执行', count: 0 },
      { state: '可执行', count: 0 },
      { state: '等待', count: 0 },
      { state: '执行完成', count: 0 },
    ],
    note: '静态结构快照（真实轮次需内核服务接入后上报）',
  },
  kernelCases,
  issues,
  inspect,
  names: { names: sharedNames, count: Object.keys(sharedNames).length },
  kbDepend,
  kbCategories,
  kbLifecycle,
  mapOverviews,
  solutionOverviews,
  kbases,
  kbasesData,
};

const banner = `/**
 * 庞杂系统 · 内核控制台 — 离线数据快照
 *
 * 本文件由 tools/gen-offline-data.js 自动生成，请勿手工编辑。
 * 重新生成：node tools/gen-offline-data.js
 * 生成时间：${snapshot.generatedAt}
 *
 * 作用：前端在 file:// 直开或后端不可用时的完整降级数据源（见 data-source.js）。
 */
`;
fs.writeFileSync(OUT, banner + 'window.QA_OFFLINE_DATA = ' + JSON.stringify(snapshot) + ';\n', 'utf8');

console.log(`[gen-offline-data] 已生成 ${OUT} (${(fs.statSync(OUT).size / 1024).toFixed(1)} KB)`);
console.log(`  超索引全量 ${totalSuperIndexCount} 条（嵌入 ${superIndex.length} 条） | 解决方案 ${solutions.length} 个 | 知识域 ${domains.length} 个 | 知识库 ${kbases.length} 个 | 案例矩阵 ${kernelCases ? kernelCases.cases.length + ' 条' : '缺失'}`);
process.exit(0);
})().catch((e) => { console.error('[gen-offline-data] 失败：', e); process.exit(1); });
