/**
 * 内核接口适配层（可替换接口层）
 *
 * 这是前后端与"庞杂系统内核"之间的唯一边界，按两种模式实现同一套契约：
 *
 *  - mock 模式（当前）：从本地真实 KRS 数据目录扫描元数据 + 内置语义示例，
 *    让展示版立刻可用；问答用确定性的演示逻辑回答。
 *  - kernel 模式（未来）：AnYuanHost 的"接口作为插件装进内核"就绪后，
 *    设置环境变量 KERNEL_ENDPOINT 指向插件暴露的 HTTP 端点即可切换，
 *    前端与路由零改动。
 *
 * 切换方式：set KERNEL_MODE=kernel && set KERNEL_ENDPOINT=http://127.0.0.1:PORT
 */
'use strict';

const fs = require('fs');
const path = require('path');

const ledger = require('./ledger');

const MODE = (process.env.KERNEL_MODE || 'mock').toLowerCase();
const KERNEL_ENDPOINT = process.env.KERNEL_ENDPOINT || '';
// service 模式：经 ServiceExchange 文件协议直连内核 Service_Base 插件
// 协议见 .devin/skills/kernel-service-protocol/SKILL.md
const serviceExchange = (MODE === 'service' || process.env.SERVICE_EXCHANGE_DIR)
  ? require('./service-exchange') : null;

// 项目根 = app/ 的上一级
const ROOT = path.join(__dirname, '..', '..');
// KRS 目录：环境变量优先；其次 zyq 工作区布局（Q_A_Test-master/KRS）；
// 最后回退到内核源码工作区布局（app 放在内核仓库根目录下时 ROOT/../KRS）
const KRS_CANDIDATES = [
  process.env.KRS_DIR,
  path.join(ROOT, 'Q_A_Test-master', 'KRS'),
  path.join(ROOT, '..', 'KRS'),
].filter(Boolean);
const KRS_DIR = KRS_CANDIDATES.find((p) => {
  try { return fs.statSync(p).isDirectory(); } catch { return false; }
}) || KRS_CANDIDATES[KRS_CANDIDATES.length - 1];
const RUNTIME_KRS_DIR = path.join(ROOT, '运行快照', 'Deubg_Test', 'KRS');

/** 已知超索引的语义标注（来自源码与数据实测，见《项目手册.md》第一章） */
const KNOWN_SUPER_INDEX = {
  65576: { label: '解决方案入口', note: 'Execute\\h.cpp\\Main.cpp 中硬编码的解决方案超索引' },
  65540: { label: 'CMD 显示信息', note: '序列化对象内含 "CMD显示信息" 中文标签（实测）' },
};

const startedAt = Date.now();

/**
 * 轻量 TTL 缓存：避免同一批请求反复扫盘（147 个 txt + 递归知识域）。
 * 目录变化会在 TTL（默认 3s）内反映，演示/评审足够。
 * 关闭：环境变量 QA_NO_CACHE=1；调 TTL：QA_CACHE_TTL_MS。
 */
const _cache = new Map();

/* 内核知识库实回应答缓存：daemon 僵死/重启/抖动的瞬时窗口内，
 * svc 失败的请求回落到最后一次成功数据（stale 标记），
 * 而不是落到静态扫描给出误导性的「知识库不存在」404。 */
const KB_LIVE = { list: null, listAt: 0, details: new Map() };

/* 全库 SI→显示名 名表：跨库 ghost/序偶补名的服务端缓存。
 * 一次性逐语境 kbase.objects 汇总（daemon 串行 ~150ms/ctx），60s TTL——
 * 之前前端逐 ghost 再逐语境 probing，单次点击可打数百个 svc 请求把
 * daemon 队列压死（"点击多个知识库后内核失去响应"的根因）。 */
const KB_NAMES = { map: null, at: 0, inflight: null };

/* 全量知识库快照：bases[] + entries[] + names{}——
 * 前端所有知识库查询（清单/详情/图谱/跨库补名）落到同一份快照，
 * 60s TTL + 写操作主动失效 + 构建失败回陈旧快照。
 * 一次构建 ~4s（kbase.list + 逐语境 kbase.objects），其后所有查询零 svc 请求。 */
const KB_SNAP = { snap: null, at: 0, inflight: null };

function invalidateKbSnap() { KB_SNAP.at = 0; }

async function kbSnapshot() {
  if (KB_SNAP.snap && Date.now() - KB_SNAP.at < 60000) return KB_SNAP.snap;
  if (KB_SNAP.inflight) return KB_SNAP.inflight;
  KB_SNAP.inflight = (async () => {
    try {
      const svc = require('./service-exchange');
      const lr = await svc.call('kbase.list', {}, { timeoutMs: 8000 });
      const rows = (lr && lr.ok ? lr.payload : []);
      if (!rows.length) throw new Error('empty kbase.list');
      const names = {};
      const bases = new Array(rows.length);
      // 分批并发：daemon 串行处理总量不变，并发只省客户端排队等待
      for (let i = 0; i < rows.length; i += 6) {
        await Promise.all(rows.slice(i, i + 6).map(async (b, j) => {
          const idx = i + j;
          const entries = [];
          if (b.mounted && b.context != null) {
            try {
              const r = await svc.call('kbase.objects', { context: Number(b.context) }, { timeoutMs: 12000 });
              if (r && r.ok && Array.isArray(r.payload)) {
                for (const o of r.payload) {
                  if (!o || o.si == null) continue;
                  entries.push({
                    id: String(o.si), label: o.name || String(o.si),
                    name: o.name || null, si: o.si, kind: 'unit', sub: '意向性对象',
                    path: `context:${b.context}`, size: o.size || 0, refs: o.refs || [],
                  });
                  if (o.name) names[String(o.si)] = o.name;
                }
              }
            } catch { /* 单库失败保留空 entries，不阻断快照 */ }
          }
          bases[idx] = { row: b, entries };
        }));
      }
      const snap = { bases, names, at: Date.now() };
      KB_SNAP.snap = snap; KB_SNAP.at = snap.at;
      return snap;
    } finally { KB_SNAP.inflight = null; }
  })();
  return KB_SNAP.inflight;
}

/** 快照行的统一出口形态（与 listKnowledgeBases 旧行格式一致） */
function snapRow(b, stale) {
  const row = {
    source: 'kernel',
    path: b.mounted ? `context:${b.context}` : '',
    unitCount: b.objects || 0,
    totalSize: b.totalSize || 0,
    ...b,
  };
  if (stale) row.stale = true;
  return row;
}
const sandboxClients = new Map();   // sandboxId -> service-exchange 客户端
const CACHE_TTL_MS = Number(process.env.QA_CACHE_TTL_MS || 3000);
const CACHE_OFF = process.env.QA_NO_CACHE === '1';
function ttlCache(key, producer) {
  if (CACHE_OFF) return producer();
  const now = Date.now();
  const hit = _cache.get(key);
  if (hit && now - hit.at < CACHE_TTL_MS) return hit.value;
  const value = producer();
  _cache.set(key, { at: now, value });
  return value;
}

/** KRS 目录最新时间戳 → "Q_A_Test @ YYYY-MM-DD HH:mm"（动态计算，替代原先的硬编码字符串） */
function krsSnapshotLabel() {
  const pad = (n) => String(n).padStart(2, '0');
  try {
    const d = fs.statSync(KRS_DIR).mtime;
    return `Q_A_Test @ ${d.getFullYear()}-${pad(d.getMonth() + 1)}-${pad(d.getDate())} ${pad(d.getHours())}:${pad(d.getMinutes())}`;
  } catch {
    return 'Q_A_Test（未找到 KRS 目录）';
  }
}

/** ---- kernel 模式：转发到内核插件端点 ---- */
async function kernelCall(pathname, init) {
  if (!KERNEL_ENDPOINT) {
    const e = new Error('kernel 模式未配置 KERNEL_ENDPOINT（内核插件接口尚未就绪）');
    e.code = 503;
    throw e;
  }
  const r = await fetch(KERNEL_ENDPOINT.replace(/\/$/, '') + pathname, init);
  if (!r.ok) throw new Error(`kernel responded ${r.status}`);
  return r.json();
}

/** ---- mock 模式工具：扫描真实 KRS 目录 ---- */
function scanKrs(baseDir) {
  const out = [];
  const walk = (dir, depth) => {
    if (depth > 8) return;
    let entries = [];
    try { entries = fs.readdirSync(dir, { withFileTypes: true }); } catch { return; }
    for (const e of entries) {
      const p = path.join(dir, e.name);
      if (e.isDirectory()) walk(p, depth + 1);
      else {
        let st = null;
        try { st = fs.statSync(p); } catch { /* ignore */ }
        out.push({
          rel: path.relative(baseDir, p).replace(/\\/g, '/'),
          name: e.name,
          size: st ? st.size : 0,
          mtime: st ? st.mtime.toISOString() : null,
        });
      }
    }
  };
  walk(baseDir, 0);
  return out;
}

function listTxtUnits() {
  return ttlCache('units', () => {
    const files = scanKrs(KRS_DIR).filter((f) => f.name.endsWith('.txt'));
    return files
      .map((f) => {
        const id = Number(path.basename(f.name, '.txt'));
        const known = KNOWN_SUPER_INDEX[id];
        return {
          superIndex: Number.isFinite(id) ? id : null,
          path: f.rel,
          size: f.size,
          modified: f.mtime,
          label: known ? known.label : '知识单元（KRS 序列化对象）',
          note: known ? known.note : '按超索引编号落盘的二进制序列化对象',
        };
      })
      .filter((x) => x.superIndex !== null)
      .sort((a, b) => a.superIndex - b.superIndex);
  });
}

function readRuntimeInfo() {
  return ttlCache('runtime', () => {
    try {
      fs.statSync(RUNTIME_KRS_DIR);
      const files = scanKrs(RUNTIME_KRS_DIR);
      return {
        present: true,
        lastWrite: files.reduce((m, f) => (f.mtime && f.mtime > m ? f.mtime : m), ''),
        fileCount: files.length,
      };
    } catch {
      return { present: false, lastWrite: null, fileCount: 0 };
    }
  });
}

/* ---- 知识库分组与引用推断（mock 模式） ---- */

/** KRS 文件（跳过 .obsidian 等隐藏目录）按目录分组 → 知识库列表 */
function buildKnowledgeBases() {
  const files = scanKrs(KRS_DIR).filter((f) => !f.rel.split('/').some((s) => s.startsWith('.')));
  const groups = new Map(); // dirRel -> files[]
  for (const f of files) {
    const dir = f.rel.includes('/') ? f.rel.slice(0, f.rel.lastIndexOf('/')) : '';
    if (!groups.has(dir)) groups.set(dir, []);
    groups.get(dir).push(f);
  }
  const KIND_ORDER = { units: 0, solution: 1, obsidian: 2, files: 3 };
  const bases = [];
  for (const [dirRel, fs_] of groups) {
    const kind = /obsidian/i.test(dirRel) ? 'obsidian'
      : /krs_solution/i.test(dirRel) ? 'solution'
      : fs_.every((x) => x.name.toLowerCase().endsWith('.txt')) ? 'units' : 'files';
    bases.push({
      id: (dirRel || 'krs-root').toLowerCase().replace(/[^a-z0-9一-龥]+/g, '-').replace(/^-+|-+$/g, '') || 'krs',
      name: dirRel ? dirRel.split('/').pop() : 'KRS（根目录）',
      path: dirRel || '.',
      dirRel,
      kind,
      unitCount: fs_.length,
      totalSize: fs_.reduce((s, x) => s + (x.size || 0), 0),
    });
  }
  return bases.sort((a, b) => (KIND_ORDER[a.kind] - KIND_ORDER[b.kind]) || b.unitCount - a.unitCount);
}

/** 该知识库目录直属的文件（子目录属于它们自己的库） */
function kbaseFiles(dirRel) {
  const prefix = dirRel ? dirRel + '/' : '';
  return scanKrs(KRS_DIR)
    .filter((f) => !f.rel.split('/').some((s) => s.startsWith('.')))
    .filter((f) => dirRel
      ? f.rel.startsWith(prefix) && !f.rel.slice(prefix.length).includes('/')
      : !f.rel.includes('/'));
}

/** 二进制单元 → 推断引用的超索引（全字节扫描 LE uint32，命中已知单元编号） */
function inferUnitRefsFromBuf(buf, selfId, idset) {
  const refs = new Set();
  for (let i = 0; i + 4 <= buf.length; i++) {
    const v = buf.readUInt32LE(i);
    if (v !== selfId && idset.has(v)) refs.add(v);
  }
  return [...refs].map(String);
}

/* ---- 意向性对象解析（.txt 元素流，见 FstreamWriteIntentionalityObjectFunction） ----
 * 文件 = [u32 字节数][内容] 元素序列；首元素为 UInt(序偶数)，其后逐对 {质性元素, 质料元素}。
 * 超索引紧凑编码：`ff XX`→0x10000+XX-1（内核空间）；`前缀 ff XX`→(前缀+2)<<16 + XX-2
 * （00ff→0x20000 自举空间，01ff→0x30000……）。ShowStream 质性 = 各空间的 +4 槽（低字恒为 4）。 */

const gbk = new TextDecoder('gbk');

/** 紧凑超索引字节 → SI 数值；无法识别返回 null */
function decodeSIBytes(b) {
  if (b.length === 2 && b[0] === 0xff) return 0x10000 + b[1] - 1;
  if (b.length === 3 && b[1] === 0xff) return (b[0] + 2) * 0x10000 + b[2] - 2;
  return null;
}

/** 元素流 → [{q: Buffer, m: Buffer}]，截断容忍 */
function parseUnitPairs(buf) {
  const elems = [];
  let off = 0;
  while (off + 4 <= buf.length) {
    const sz = buf.readUInt32LE(off);
    off += 4;
    if (off + sz > buf.length) break;
    elems.push(buf.subarray(off, off + sz));
    off += sz;
  }
  if (elems.length < 3) return [];
  const count = elems[0].length === 4 ? elems[0].readUInt32LE(0) : 0;
  const pairs = [];
  for (let i = 1; i + 1 < elems.length && pairs.length < count; i += 2) {
    pairs.push({ q: elems[i], m: elems[i + 1] });
  }
  return pairs;
}

/** 单元的 ShowStream 质料（显示名）；无该质性或质料为空返回 null */
function unitShowName(buf) {
  for (const p of parseUnitPairs(buf)) {
    const qsi = decodeSIBytes(p.q);
    if (qsi !== null && (qsi & 0xffff) === 4) {
      const t = gbk.decode(p.m).replace(/\0+$/, '').trim();
      return t || null;
    }
  }
  return null;
}

/** 全部单元的 SI → 显示名（解析各自 ShowStream 质性，供质性/质料引用解名） */
function unitNameMap() {
  return ttlCache('unitNames', () => {
    const map = new Map();
    for (const u of listTxtUnits()) {
      try {
        const n = unitShowName(fs.readFileSync(path.join(KRS_DIR, u.path)));
        if (n && !map.has(u.superIndex)) map.set(u.superIndex, n);
      } catch { /* 读取失败的单元跳过 */ }
    }
    return map;
  });
}

/** 质料元素 → 展示结构：SI 引用 / GBK 文本 / 复合结构 / 原始字节 */
function decodeMaterial(b, nameOf) {
  if (!b.length) return { type: 'empty' };
  const si = decodeSIBytes(b);
  if (si !== null) return { type: 'si', si, name: nameOf(si) || null };
  if ([...b].every((x) => x === 0 || x >= 0x20)) {
    const t = gbk.decode(b).replace(/\0+$/, '');
    if (t.trim()) return { type: 'text', text: t };
  }
  return {
    type: 'raw', size: b.length,
    hex: (b.length <= 48 ? b : b.subarray(0, 48)).toString('hex') + (b.length > 48 ? '…' : ''),
  };
}

/** 单元文件 → 结构化意向性：[{qSI,qHex,qName, m:{...}}] */
function parseUnitDetail(buf, nameOf) {
  return parseUnitPairs(buf).map((p) => {
    const qsi = decodeSIBytes(p.q);
    return {
      qHex: p.q.toString('hex'),
      qSI: qsi,
      qName: qsi !== null ? nameOf(qsi) || null : null,
      m: decodeMaterial(p.m, nameOf),
    };
  });
}

/** 方案文件 → 归属知识库映射。
 *  归属由知识库单元自行声明：描述单元（"…脚本文件/参数表文件"）中
 *  质性低字 0xC（解决方案替换后参数信息，各空间同槽）的质料 = 方案文件路径。 */
function solutionOwnerMap() {
  return ttlCache('solOwners', () => {
    const map = new Map(); // 文件名 -> {baseId, baseName, si, desc}
    for (const b of buildKnowledgeBases().filter((x) => x.kind === 'units')) {
      for (const f of kbaseFiles(b.dirRel).filter((x) => x.name.endsWith('.txt'))) {
        let buf;
        try { buf = fs.readFileSync(path.join(KRS_DIR, f.rel)); } catch { continue; }
        for (const p of parseUnitPairs(buf)) {
          const qsi = decodeSIBytes(p.q);
          if (qsi === null || (qsi & 0xffff) !== 0x0c) continue;
          const txt = gbk.decode(p.m).replace(/\0+$/, '').trim();
          if (!/\.(lan|pi|con)$/i.test(txt)) continue;
          const fname = path.basename(txt.replace(/\\/g, '/'));
          if (!map.has(fname)) {
            map.set(fname, { baseId: b.id, baseName: b.name, si: Number(path.basename(f.name, '.txt')) });
          }
        }
      }
    }
    return map;
  });
}

/** 方案档案对象 → 归属知识库映射（权威：库字典（ISID）中实际加载的档案）。
 *  档案对象识别：含 SolutionInformationManager 质性槽（各库偏移+39，低字=0x27）；
 *  其 ShowStream（低字=4）质料为方案名 → <名>.lan/.pi 归属该库。 */
function archiveOwnerMap() {
  return ttlCache('solArchives', () => {
    const map = new Map(); // 文件名 -> {baseId, baseName, si, desc}
    for (const b of buildKnowledgeBases().filter((x) => x.kind === 'units')) {
      for (const f of kbaseFiles(b.dirRel).filter((x) => x.name.endsWith('.txt'))) {
        let buf;
        try { buf = fs.readFileSync(path.join(KRS_DIR, f.rel)); } catch { continue; }
        let isArchive = false, name = null;
        for (const p of parseUnitPairs(buf)) {
          const qsi = decodeSIBytes(p.q);
          if (qsi === null) continue;
          const low = qsi & 0xffff;
          if (low === 0x27) isArchive = true;                     // SolutionInformationManager
          else if (low === 4) name = gbk.decode(p.m).replace(/\0+$/, '').trim() || name; // ShowStream
        }
        if (!isArchive || !name) continue;
        const si = Number(path.basename(f.name, '.txt'));
        for (const ext of ['.lan', '.pi']) {
          const fn = name + ext;
          if (!map.has(fn)) {
            map.set(fn, { baseId: b.id, baseName: b.name, si, desc: 'solution-archive' });
          }
        }
      }
    }
    return map;
  });
}

/* ---- 内核检视数据（语境 / 问答流图 / 轮询机） ---- */

/** .pi 参数表行解析：名 类型 值 语境 登录态 */
function parsePiTableRows(src) {
  return src.split(/\r?\n/).map((l) => l.trim()).filter(Boolean)
    .map((l) => l.split(/\s+/));
}

/**
 * EES 语境注册表（系统快照）：.pi 语境列 Unlimited = 参数名自身为键，
 * 登录态列（Common 常量输入 / Login 输出槽 / Logout 部署即注销）即语境注册类别。
 * 每行 = 该语境类别下登记的一个参数（名称/类型/值/语境/登记方案）。跨方案聚合。
 */
function buildContexts(sols) {
  const desc = {
    Common: '常量输入 —— 解法部署期登记的不变参数',
    Login: '登录输出槽 —— Map 以 Occupy 写入的语境项',
    Logout: '部署即注销 —— 解法部署瞬间从语境移除的项',
  };
  const ctxs = new Map(); // 登录态 -> {name, params[], types{}}
  for (const s of sols.filter((x) => /\.pi$/i.test(x.file) && x.source)) {
    const stem = s.file.replace(/\.pi$/i, '');
    for (const c of parsePiTableRows(s.source)) {
      const [name, type, value, context = 'Unlimited', login = 'Common'] = c;
      if (!ctxs.has(login)) ctxs.set(login, { name: login, params: [], types: {} });
      const g = ctxs.get(login);
      g.params.push({ name, type, value, context, from: stem });
      g.types[type] = (g.types[type] || 0) + 1;
    }
  }
  return [...ctxs.values()]
    .map((g) => ({ name: g.name, desc: desc[g.name] || '', count: g.params.length, types: g.types, params: g.params }))
    .sort((a, b) => b.count - a.count || a.name.localeCompare(b.name));
}

/**
 * .lan 脚本 → 单向数据流图（从左向右）：
 * 每块 `{ Map名 ( 输入参数 ) 输出变量 可解性 }` = 一个节点；
 * 输入参数命中前驱节点的输出变量即数据流边（producer → consumer）。
 */
function buildSolutionFlow(src, file) {
  const nodes = [];
  const produced = new Map(); // 输出变量 -> 节点 id
  const edges = [];
  let i = 0;
  for (const m of src.matchAll(
    /([A-Za-z_]\w*)\s*\r?\n\s*\(([^)]*)\)\s*\r?\n\s*([A-Za-z_]\w*)\s*\r?\n\s*([A-Za-z]\w*)/g)) {
    const id = `${m[3]}#${i}`;
    const args = m[2].trim().split(/\s+/).filter(Boolean);
    nodes.push({ id, label: m[1], out: m[3], state: m[4], args });
    i++;
  }
  for (const n of nodes) produced.set(n.out, n.id);
  for (const n of nodes) {
    for (const a of n.args) {
      const from = produced.get(a);
      if (from && from !== n.id) edges.push({ from, to: n.id });
    }
  }
  return { nodes, edges, source: file };
}

/** Obsidian md → [[双链]] 目标（先按标题匹配，再按文件名匹配） */
function obsidianRefs(absPath, titleMap) {
  const refs = new Set();
  try {
    const text = fs.readFileSync(absPath, 'utf8');
    for (const m of text.matchAll(/\[\[([^\]|#]+)(?:#[^\]|]*)?(?:\|[^\]]*)?\]\]/g)) {
      const t = m[1].trim();
      const hit = titleMap.get(t) || titleMap.get(t + '.md');
      if (hit) refs.add(hit);
    }
  } catch { /* ignore */ }
  return [...refs];
}

/** 按知识库 kind 生成统一条目：{id, si?, kind, label, sub, path, size, refs[]} */
function buildKbEntries(base) {
  const files = kbaseFiles(base.dirRel);
  const abs = (rel) => path.join(KRS_DIR, rel);

  if (base.kind === 'units') {
    const idset = new Set(listTxtUnits().map((u) => u.superIndex));
    const names = unitNameMap();
    const nameOf = (si) => names.get(si) || (KNOWN_SUPER_INDEX[si] && KNOWN_SUPER_INDEX[si].label) || null;
    const entries = files.map((f) => {
      const si = Number(path.basename(f.name, '.txt'));
      const known = KNOWN_SUPER_INDEX[si];
      let buf = null;
      try { buf = fs.readFileSync(abs(f.rel)); } catch { /* 按无解析处理 */ }
      const name = buf ? unitShowName(buf) : null;
      return {
        id: String(si), si,
        kind: known ? 'known' : 'unit',
        name: name || (known && known.label) || null,
        label: `${si} · ${name || (known ? known.label : '未命名对象')}`,
        sub: buf ? `${parseUnitPairs(buf).length} 意向性序偶` : 'KRS 序列化对象',
        path: f.rel, size: f.size, modified: f.mtime,
        pairs: buf ? parseUnitDetail(buf, nameOf) : [],
        refs: Number.isFinite(si) && buf ? inferUnitRefsFromBuf(buf, si, idset) : [],
      };
    });
    return entries.sort((a, b) => a.si - b.si);
  }

  if (base.kind === 'obsidian') {
    const entries = files.filter((f) => f.name.endsWith('.md')).map((f) => {
      let title = path.basename(f.name, '.md');
      try {
        const first = fs.readFileSync(abs(f.rel), 'utf8').split(/\r?\n/).find((l) => l.trim());
        if (first && first.startsWith('#')) title = first.replace(/^#+\s*/, '').trim();
      } catch { /* 用文件名兜底 */ }
      const id = base.dirRel ? f.rel.slice(base.dirRel.length + 1) : f.rel;
      return { id, kind: 'note', label: title, sub: id, path: f.rel, size: f.size, refs: [] };
    });
    const titleMap = new Map();
    for (const e of entries) {
      titleMap.set(e.label, e.id);
      const bn = e.id.replace(/\.md$/i, '').split('/').pop();
      if (!titleMap.has(bn)) titleMap.set(bn, e.id);
    }
    for (const e of entries) e.refs = obsidianRefs(abs(e.path), titleMap);
    return entries.sort((a, b) => a.id.localeCompare(b.id, 'zh'));
  }

  if (base.kind === 'solution') {
    const stems = new Map(); // stem -> {lan?, pi?}
    for (const f of files) {
      const m = /^(.*)\.(lan|pi)$/i.exec(f.name);
      if (m) { if (!stems.has(m[1])) stems.set(m[1], {}); stems.get(m[1])[m[2].toLowerCase()] = f.name; }
    }
    return files.map((f) => {
      const ext = path.extname(f.name).toLowerCase();
      const refs = [];
      if (ext === '.pi') {
        try {
          for (const line of fs.readFileSync(abs(f.rel), 'utf8').split(/\r?\n/)) {
            const t = line.trim().split(/\s+/);
            if (t[1] === 'SuperIndex' && /^\d+$/.test(t[2] || '')) refs.push(t[2]);
          }
        } catch { /* ignore */ }
      }
      if (ext === '.lan') {
        const stem = f.name.slice(0, -4);
        const pi = stems.get(stem) && stems.get(stem).pi;
        if (pi) refs.push(pi); // .lan → 同名 .pi
      }
      return {
        id: f.name,
        kind: ext === '.lan' ? 'script' : 'file',
        label: f.name,
        sub: ext === '.lan' ? '解决方案语言脚本' : ext === '.pi' ? '参数表' : '文件',
        path: f.rel, size: f.size, modified: f.mtime,
        refs: [...new Set(refs)],
      };
    });
  }

  // files：其他目录，平铺展示
  return files.map((f) => ({
    id: f.name, kind: 'file', label: f.name, sub: '文件',
    path: f.rel, size: f.size, modified: f.mtime, refs: [],
  }));
}

/** ---- 对外契约 ---- */
const adapter = {
  mode: MODE === 'kernel' ? 'kernel' : (serviceExchange ? 'service' : 'mock'),

  /** 通用服务调用：service 模式下直接走交换目录协议 */
  async serviceCall(op, params) {
    if (!serviceExchange) {
      const e = new Error('service 模式未启用：set KERNEL_MODE=service 或 SERVICE_EXCHANGE_DIR');
      e.code = 503; throw e;
    }
    const r = await serviceExchange.call(op, params || {});
    // 写操作成功后使快照失效：下次查询重建拿新数据
    if (r && r.ok && /^(kb\.obj|assist\.|kbase\.merge|kbase\.unreg)/.test(op)) {
      invalidateKbSnap();
      require('./semantic-snapshot').markDirty();   // 语义快照同周期重建
    }
    return r;
  },

  async getStatus() {
    if (adapter.mode === 'kernel') return kernelCall('/api/v1/status');
    if (adapter.mode === 'service') {
      // ping 有 5~15s 间歇延迟：超时只降级为 kernelAlive=false，
      // 不让整个 /status 失败（否则仪表盘报加载失败+误标断连，
      // 而 inspect 等其他 op 明明在工作）。
      let kernelAlive = false, kernelReply = null;
      try {
        const r = await serviceExchange.call('service.ping', {}, { timeoutMs: 12000 });
        kernelAlive = !!r.ok;
        kernelReply = r.payload;
      } catch (e) {
        kernelReply = String((e && e.message) || e);
      }
      const units = listTxtUnits();
      return {
        mode: 'service',
        system: '庞杂系统 Q_A 内核',
        snapshot: krsSnapshotLabel(),
        kernelAlive, kernelReply,
        daemonDegraded: serviceExchange.main.degraded(),
        uptimeSec: Math.round((Date.now() - startedAt) / 1000),
        superIndexCount: units.length,
        solutionEntrypoint: 65576,
        kernelLink: serviceExchange.exchangeDir(),
        notes: ['service 模式：经 Service_Exchange 文件协议直连内核 Service_Base 插件'],
      };
    }
    const units = listTxtUnits();
    const runtime = readRuntimeInfo();
    return {
      mode: 'mock',
      system: '庞杂系统 Q_A 内核',
      snapshot: krsSnapshotLabel(),
      uptimeSec: Math.round((Date.now() - startedAt) / 1000),
      superIndexCount: units.length,
      solutionEntrypoint: 65576,
      runtimeData: runtime,
      kernelLink: KERNEL_ENDPOINT || null,
      notes: [
        '展示版运行于 mock 模式：数据扫描自本地真实 KRS 目录',
        '内核插件接口就绪后用 KERNEL_MODE=kernel 切换，前端零改动',
      ],
    };
  },

  async listSuperIndex(limit = 50) {
    if (adapter.mode === 'kernel') return kernelCall(`/api/v1/superindex?limit=${limit}`);
    return listTxtUnits().slice(0, Math.max(1, Math.min(limit, 500)));
  },

  async getSuperIndex(id) {
    if (adapter.mode === 'kernel') return kernelCall(`/api/v1/superindex/${id}`);
    const hit = listTxtUnits().find((x) => x.superIndex === id);
    if (!hit) { const e = new Error(`super index ${id} 不存在`); e.code = 404; throw e; }
    // 尝试读取文件：解析意向性序偶 + 显示名，并保留文件头十六进制作为序列化证据
    try {
      const buf = fs.readFileSync(path.join(KRS_DIR, hit.path));
      const names = unitNameMap();
      const nameOf = (si) => names.get(si) || (KNOWN_SUPER_INDEX[si] && KNOWN_SUPER_INDEX[si].label) || null;
      hit.name = unitShowName(buf) || null;
      hit.pairs = parseUnitDetail(buf, nameOf);
      hit.headerHex = buf.subarray(0, 32).toString('hex').replace(/(..)/g, '$1 ').trim();
      hit.headerAscii = buf.subarray(0, 32).toString('latin1').replace(/[^\x20-\x7e]/g, '.');
    } catch { /* 只读失败不影响元数据展示 */ }
    return hit;
  },

  async listSolutions() {
    if (adapter.mode === 'kernel') return kernelCall('/api/v1/solutions');
    return ttlCache('solutions', () => {
      const archives = archiveOwnerMap();
      const owners = solutionOwnerMap();
      const out = [];
      for (const f of scanKrs(KRS_DIR).filter((x) => /\.(lan|pi)$/i.test(x.name))) {
        const item = {
          file: f.name,
          dir: f.rel.includes('/') ? f.rel.slice(0, f.rel.lastIndexOf('/')) : '.',
          size: f.size,
          modified: f.mtime,
        };
        if (/\.lan$/i.test(f.name)) item.language = '解决方案语言（Solution Language）';
        if (/\.pi$/i.test(f.name)) item.language = '解决方案参数（Parameter Info）';
        try { item.source = fs.readFileSync(path.join(KRS_DIR, f.rel), 'utf8'); } catch { /* 无源码按二进制展示 */ }
        // 归属：库字典中加载的档案对象（ISID 收录的 Solution Archive）优先；
        // 次为描述单元登记（+0xC 脚本源地址对象）。未载入任何库字典的方案
        // （如孤儿脚本）base=null → 归入"未登记归属"，不再按 .pi 空间猜测。
        item.base = archives.get(f.name) || owners.get(f.name) || null;
        out.push(item);
      }
      return out.sort((a, b) => (a.dir + a.file).localeCompare(b.dir + b.file, 'zh'));
    });
  },

  /* ---- 知识库（按目录分组 + 引用图） ---- */

  /**
   * 按目录聚合 KRS 序列化单元 → "已加载知识库"清单。
   * 只收录内核知识库管理中的单元库（units：KRS_Base、Bootstrap_KRS 等）——
   * Obsidian 知识域与解决方案目录不是内核加载的知识库单元，不列入。
   */
  async listKnowledgeBases() {
    if (adapter.mode === 'kernel') return kernelCall('/api/v1/kbases');
    // ① 真实内核服务：kbase.list op 返回内核已装载知识库登记项
    //    {id:登记SI, name:ShowStream, kind, mounted, context:语境SI, depends:[SI]}
    try {
      const s = await kbSnapshot();
      const rows = s.bases.map(({ row }) => snapRow(row, false));
      KB_LIVE.list = rows; KB_LIVE.listAt = Date.now();
      return rows;
    } catch { /* 快照构建失败 → 陈旧快照 → 陈旧缓存 → 静态扫描兜底 */ }
    if (KB_SNAP.snap) return KB_SNAP.snap.bases.map(({ row }) => snapRow(row, true));
    if (KB_LIVE.list) return KB_LIVE.list.map((b) => ({ ...b, stale: true }));
    return ttlCache('kbases', () =>
      buildKnowledgeBases().filter((b) => b.kind === 'units')
        .map(({ dirRel, ...b }) => ({ source: 'mock', ...b })));
  },

  /**
   * 单个知识库详情：条目 + 引用关系。
   *   units    —— .txt 序列化对象；refs 按二进制中检索到的已知超索引推断（意向性对象经质性互连的落盘痕迹）
   *   obsidian —— md 笔记；refs 来自 [[双链]] 解析
   *   solution —— .lan/.pi；refs：.lan→同名 .pi，.pi→参数中的 SuperIndex 值
   *   files    —— 其他文件，无引用
   */
  async getKnowledgeBase(id) {
    if (adapter.mode === 'kernel') return kernelCall(`/api/v1/kbases/${encodeURIComponent(id)}`);
    // ① 内核服务：全量快照取详情——entries/名表全部快照内解决，零额外请求
    try {
      const s = await kbSnapshot();
      const base = s.bases.find(({ row }) => String(row.id) === String(id));
      if (base) {
        const { row, entries } = base;
        const data = {
          id: String(row.id),
          name: row.name,
          kind: row.kind,
          path: `context:${row.context}`,
          stats: { entries: entries.length, edges: entries.reduce((s2, x) => s2 + (x.refs || []).length, 0) },
          // 全库名表作 detail.names：跨库 ghost/序偶补名前端一次全拿，零请求
          names: s.names,
          entries,
          source: 'kernel',
          mounted: row.mounted,
          context: row.context,
          depends: row.depends || [],
        };
        KB_LIVE.details.set(String(id), { at: Date.now(), data });
        return data;
      }
    } catch { /* 快照构建失败 → 陈旧快照 → 陈旧缓存 → 静态扫描兜底 */ }
    if (KB_SNAP.snap) {
      const base = KB_SNAP.snap.bases.find(({ row }) => String(row.id) === String(id));
      if (base) {
        const { row, entries } = base;
        return {
          id: String(row.id), name: row.name, kind: row.kind,
          path: `context:${row.context}`,
          stats: { entries: entries.length, edges: entries.reduce((s2, x) => s2 + (x.refs || []).length, 0) },
          names: KB_SNAP.snap.names, entries,
          source: 'kernel', mounted: row.mounted, context: row.context,
          depends: row.depends || [], stale: true,
        };
      }
    }
    const stale = KB_LIVE.details.get(String(id));
    if (stale) return { ...stale.data, stale: true };
    if (KB_LIVE.list && KB_LIVE.list.some((b) => String(b.id) === String(id))) {
      const e = new Error(`内核服务暂不可用，知识库 ${id} 请稍后重试`); e.code = 503; throw e;
    }
    return ttlCache('kbase:' + id, () => {
      const b = buildKnowledgeBases().find((x) => x.id === id && x.kind === 'units');
      if (!b) { const e = new Error(`知识库 ${id} 不存在`); e.code = 404; throw e; }
      const entries = buildKbEntries(b);
      return {
        id: b.id, name: b.name, kind: b.kind, path: b.path,
        stats: { entries: entries.length, edges: entries.reduce((s, x) => s + (x.refs || []).length, 0) },
        // 全局 SI→显示名映射：跨库 ghost 节点解名（ShowStream 质料）
        names: Object.fromEntries(unitNameMap()),
        entries,
      };
    });
  },

  /** 全库名表：{names:{si:name}, count, at} —— 快照内取，前端跨库解析一次取全 */
  async getGlobalNames() {
    if (adapter.mode === 'kernel') return { names: {}, count: 0 };
    try {
      const s = await kbSnapshot();
      return { names: s.names, count: Object.keys(s.names).length, at: s.at };
    } catch {
      const map = KB_SNAP.snap ? KB_SNAP.snap.names : {};
      return { names: map, count: Object.keys(map).length, at: KB_SNAP.at, stale: true };
    }
  },

  /* ---- 内核插件桥（独立于 mock/kernel 模式，只要配置了 KERNEL_ENDPOINT 即可） ---- */

  async listKernelPlugins() {
    if (!KERNEL_ENDPOINT) return { configured: false, endpoint: null, plugins: [] };
    const r = await fetch(KERNEL_ENDPOINT.replace(/\/$/, '') + '/api/v1/plugins');
    if (!r.ok) { const e = new Error(`内核插件宿主响应 ${r.status}`); e.code = 502; throw e; }
    const j = await r.json();
    return { configured: true, endpoint: KERNEL_ENDPOINT, plugins: (j && j.data) || [] };
  },

  async invokeKernelPlugin({ id, command, args } = {}) {
    if (!KERNEL_ENDPOINT) { const e = new Error('未配置 KERNEL_ENDPOINT'); e.code = 503; throw e; }
    if (!id || !command) { const e = new Error('需要 id 与 command'); e.code = 400; throw e; }
    const url = KERNEL_ENDPOINT.replace(/\/$/, '') + '/api/v1/plugins/command?id=' +
      encodeURIComponent(id) + '&cmd=' + encodeURIComponent(command);
    const r = await fetch(url, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: typeof args === 'string' ? args : JSON.stringify(args || {}),
    });
    if (!r.ok) { const e = new Error(`内核插件命令失败 ${r.status}`); e.code = 502; throw e; }
    const j = await r.json();
    // 宿主返回 {ok,data}，这里解包，避免控制台再包一层
    return (j && j.ok !== undefined && j.data !== undefined) ? j.data : j;
  },

  /** 轻量健康检查：探活专用，不扫盘（前端 data-source 的 probe 也走这里） */
  /** 清空 TTL 缓存：工作区提交/回滚改写 KRS 后调用，使知识库/方案/超索引视图立即反映新数据 */
  invalidate() {
    const n = _cache.size;
    _cache.clear();
    return { cleared: n };
  },

  /** 内核服务客户端：主 daemon（默认）或指定沙盒客户端（sandbox 插件注册） */
  svc(target) {
    const sx = require('./service-exchange');
    if (!target || target === 'main') return sx.main;
    const c = sandboxClients.get(target);
    if (!c) { const e = new Error(`沙盒不存在或未启动：${target}`); e.code = 404; throw e; }
    return c;
  },

  /** 沙盒客户端注册表（sandbox 插件创建/销毁时维护） */
  registerSandboxClient(id, client) { sandboxClients.set(id, client); },
  unregisterSandboxClient(id) { sandboxClients.delete(id); },

  async getHealth() {
    return {
      ok: true,
      mode: adapter.mode,
      uptimeSec: Math.round((Date.now() - startedAt) / 1000),
      kernelEndpoint: KERNEL_ENDPOINT || null,
      cache: { enabled: !CACHE_OFF, ttlMs: CACHE_TTL_MS, entries: _cache.size },
    };
  },

  async listDomains() {
    if (adapter.mode === 'kernel') return kernelCall('/api/v1/domains');
    return ttlCache('domains', () => {
      // 中文知识域来自 KRS 的 Obsidian 知识库（喂给内核的词典/知识源），递归收集
      const obsidian = path.join(KRS_DIR, 'Data', 'Obsidian', 'Q_A');
      const out = [];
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
          out.push({ title, file: r, size: st ? st.size : 0, placeholder: st ? st.size === 0 : false });
        }
      };
      walk(obsidian, '');
      return out.sort((a, b) => a.file.localeCompare(b.file, 'zh'));
    });
  },

  async getPollingState() {
    if (adapter.mode === 'kernel') return kernelCall('/api/v1/polling');
    // ① 真实内核服务：inspect.snapshot 载荷中的轮询机与问题流状态
    try {
      const svc = require('./service-exchange');
      const r = await svc.call('inspect.snapshot', {}, { timeoutMs: 1500 });
      if (r && r.ok && r.payload && typeof r.payload === 'object') {
        const pl = r.payload;
        if (Array.isArray(pl.machines) || Array.isArray(pl.questionFlow)) {
          return {
            mode: 'kernel',
            machines: Array.isArray(pl.machines) ? pl.machines : [],
            questionFlow: Array.isArray(pl.questionFlow) ? pl.questionFlow : [],
            note: '内核服务 inspect.snapshot 实时上报',
          };
        }
      }
    } catch { /* 服务未运行 → 静态兜底 */ }
    // mock：给出结构化的轮询机视图（语义来自 Doc 文档，数值为演示值）
    return {
      mode: 'mock',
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
      note: '真实轮次需内核接入后上报（插件接口就绪前为静态结构展示）',
    };
  },

  /**
   * 内核检视快照：语境注册表 / 问答流图 / 轮询机。
   *   ① 内核服务在线 → service-exchange 文件协议 inspect.snapshot（真实运行时数据）
   *   ② 离线兜底     → KRS 静态扫描：语境=.pi 组列聚合；流图=.lan 数据流；轮询机=结构快照
   */
  async getInspect() {
    if (adapter.mode === 'kernel') return kernelCall('/api/v1/inspect');
    // 静态底图（内核未提供的字段兜底用）
    const sols = await adapter.listSolutions();
    const flowFile = sols.find((s) => /ServiceInspireLoop\.lan$/i.test(s.file))
      || sols.find((s) => /\.lan$/i.test(s.file) && s.source);
    const pol = await adapter.getPollingState();
    const stat = {
      contexts: buildContexts(sols),
      flow: flowFile && flowFile.source
        ? buildSolutionFlow(flowFile.source, flowFile.file)
        : { nodes: [], edges: [], source: null },
      machines: pol.machines,
      questionFlow: pol.questionFlow,
      pollingNote: pol.note,
    };
    // ① 真实内核服务（ServiceInspireLoop 路由 inspect.snapshot 后生效）
    try {
      const svc = require('./service-exchange');
      const r = await svc.call('inspect.snapshot', {}, { timeoutMs: 1500 });
      if (r && r.ok) {
        // payload 经 toJs 还原：序偶表已是对象；兼容旧序偶数组形态
        const pl = (r.payload && typeof r.payload === 'object' && !Array.isArray(r.payload))
          ? r.payload
          : Object.fromEntries((Array.isArray(r.payload) ? r.payload : [])
            .filter((p) => Array.isArray(p) && p.length === 2));
        return { source: 'kernel', ...stat, ...pl };
      }
    } catch { /* 服务未运行 / op 未知 → 落到静态快照 */ }
    // ② 静态快照
    return {
      source: 'mock',
      ...stat,
      note: '内核服务未在线：语境与流图来自 KRS 方案脚本静态解析；内核接入后经 inspect.snapshot 上报实时数据',
    };
  },

  /** 内核案例矩阵：VS2026 对 9 个案例逐个构建+运行的实测结果（tools/run-case-matrix 产出） */
  async getKernelCases() {
    if (adapter.mode === 'kernel') return kernelCall('/api/v1/cases');
    try {
      return JSON.parse(fs.readFileSync(path.join(__dirname, 'data', 'case-results.json'), 'utf8'));
    } catch {
      const e = new Error('尚未生成案例矩阵（缺失 server/data/case-results.json）');
      e.code = 404;
      throw e;
    }
  },

  /**
   * 项目问题台账：实时解析《项目手册.md》第五章的问题表格，
   * 让控制台前端能直接展示项目问题状态（评审/接力两用）。
   * 解析逻辑与离线快照共用 ledger.js，口径一致。
   */
  async getIssues() {
    if (adapter.mode === 'kernel') return kernelCall('/api/v1/issues');
    try {
      return ledger.readLedger(path.join(ROOT, '项目手册.md'), '项目手册.md（实时解析）');
    } catch {
      const e = new Error('未找到 项目手册.md');
      e.code = 404;
      throw e;
    }
  },

  async askQuestion(payload) {
    if (adapter.mode === 'kernel') {
      return kernelCall('/api/v1/question', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify(payload || {}),
      });
    }
    const text = String((payload && payload.text) || '').trim();
    if (!text) { const e = new Error('缺少问题文本 text'); e.code = 400; throw e; }
    // 演示回答：基于关键词的确定性响应，展示问答流的结构
    const steps = [
      { op: 'Intentionality', desc: '匹配意向性对象，定位相关知识域' },
      { op: 'SolutionMatch', desc: '在解决方案集合中检索可应用的子图替换规则' },
      { op: 'QuestionFlowMap', desc: '生成子问题节点，标记为可执行' },
      { op: 'PollingDriven', desc: '轮询机领取节点并执行，写回 KRS' },
    ];
    return {
      mode: 'mock',
      question: text,
      answer: `【演示回答】内核尚未接入（mock 模式）。问题「${text}」已按问答流图完成一次模拟推演，共 ${steps.length} 步。`,
      steps,
      superIndexUsed: [65576],
      latencyMs: 0,
    };
  },

  /* ---- W3 工作区提交链（ws.* 服务 op，service 模式专属） ---- */

  /** 单对象详情 {si,name,size,pairs:[{q,t,v}]}——优先命中语义快照（零 svc） */
  async getKBaseObject(context, si) {
    try {
      const sem = require('./semantic-snapshot');
      if (sem.snap()) {
        const s = sem.snap();
        const key = (s.ctxEntry[context] || '') + ':' + si;
        const o = s.objects[key];
        if (o) {
          return {
            source: 'sem-snapshot', snapshotId: s.snapshotId,
            si: o.si, name: o.name, size: o.size, pairs: o.pairs,
          };
        }
      }
    } catch { /* 快照未就绪走直读 */ }
    const svc = require('./service-exchange');
    const r = await svc.call('kbase.object', { context: Number(context), si: Number(si) }, { timeoutMs: 10000 });
    if (!r || !r.ok) { const e = new Error((r && r.err) || 'object_read_failed'); e.code = 502; throw e; }
    return { source: 'kernel', ...r.payload };
  },

  /* ---- E2 完整语义快照算子（semantic-snapshot.js，设计§7.5） ---- */
  async getSemMeta() { return require('./semantic-snapshot').meta(); },
  async getSemObject(key) { return require('./semantic-snapshot').objectDetail(key); },
  async getSemIncoming(si) { return require('./semantic-snapshot').incoming(si); },
  async getSemQualityUses(q) { return require('./semantic-snapshot').qualityUses(q); },
  async semWalk(params) { return require('./semantic-snapshot').walk(params || {}); },

  /** 工作区版本/可写状态 {context,offset,writable,version,folder} */
  async getWsVersion(context) {
    const svc = require('./service-exchange');
    const r = await svc.call('ws.version', { context: Number(context) }, { timeoutMs: 8000 });
    if (!r || !r.ok) { const e = new Error((r && r.err) || 'ws_version_failed'); e.code = 502; throw e; }
    return { source: 'kernel', ...r.payload };
  },

  /** 快照清单 [{id}] */
  async listWsSnapshots(context) {
    const svc = require('./service-exchange');
    const r = await svc.call('ws.snapshots', { context: Number(context) }, { timeoutMs: 8000 });
    if (!r || !r.ok) { const e = new Error((r && r.err) || 'ws_snapshots_failed'); e.code = 502; throw e; }
    return r.payload || [];
  },

  /** 受控提交 {context, baseVersion, requestId, ops:[{kind,si?,pairs?}]} */
  async wsCommit(payload) {
    const svc = require('./service-exchange');
    const r = await svc.call('ws.commit', payload, { timeoutMs: 90000 });
    if (!r) { const e = new Error('service timeout'); e.code = 504; throw e; }
    if (!r.ok) {
      const e = new Error(r.err || 'commit_failed');
      e.code = r.err === 'conflict' ? 409 : 502;
      e.payload = r.payload;
      throw e;
    }
    return { source: 'kernel', ...r.payload };
  },

  /** 快照回滚 {context, snapshot} */
  async wsSnapshotRestore(payload) {
    const svc = require('./service-exchange');
    const r = await svc.call('ws.snapshot.restore', payload, { timeoutMs: 60000 });
    if (!r || !r.ok) { const e = new Error((r && r.err) || 'restore_failed'); e.code = 502; throw e; }
    return { source: 'kernel', ...r.payload };
  },
};

module.exports = adapter;

// 快照预热：服务模式下后台预构建，首个知识库点击不再陪跑 ~4s 汇总。
// daemon 未起时 svc.call 会顺带拉起（watchdog 同源），失败静默下轮再试。
// 摘要快照就绪后接力构建语义快照（~2000 对象逐读，分钟级后台任务）。
if (adapter.mode === 'service') {
  const warm = () => kbSnapshot()
    .then(() => require('./semantic-snapshot').ensureBuild())
    .catch(() => { });
  setTimeout(warm, 3000);
  setInterval(warm, 60000).unref();   // 60s 保活刷新，快照常热
}
