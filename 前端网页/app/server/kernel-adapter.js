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
const lanFlow = require('./lan-flow.js');

const MODE = (process.env.KERNEL_MODE || 'mock').toLowerCase();
const KERNEL_ENDPOINT = process.env.KERNEL_ENDPOINT || '';
// service 模式：经 ServiceExchange 文件协议直连内核 Service_Base 插件
// 协议见 .devin/skills/kernel-service-protocol/SKILL.md
// 启用规则：KERNEL_MODE=service / SERVICE_EXCHANGE_DIR 显式开启；
// 未显式指定 kernel/mock 时，交换目录存在即自动启用（打包内直跑
// node server\server.js 不再静默落到 mock）。KERNEL_MODE=mock 仍可
// 强制关闭。
const _explicitMode = process.env.KERNEL_MODE
  ? MODE : null;
const _svc = (_explicitMode === 'kernel' || _explicitMode === 'mock')
  ? null : require('./service-exchange');
const serviceExchange = (_svc && (MODE === 'service' ||
  process.env.SERVICE_EXCHANGE_DIR ||
  (_explicitMode === null && fs.existsSync(_svc.exchangeDir()))))
  ? _svc : null;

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

/* kbase.list 调用降频缓存（期九）。
 * 背景：内核侧 kbase.list 每次调用会在 daemon 净增约 4535 个堆对象
 * （线性、可预测，见 Doc/项目资料/kbase.list内存净增问题记录.md）。
 * 该增长只在「频繁调用」时显著，故在此降低调用次数，而不去改内核释放逻辑
 * —— 四条内核侧修复路径已实测全部失败（会伴栈溢出/AV/格式不一致）。
 *
 * 与「纯缓存」的区别：这里带**主动失效**。凡是会改变知识库登记/挂载状态的
 * 写操作，成功后立刻清空，避免前端显示过期的知识库列表。
 * TTL 默认 15s，可用 QA_KBASE_LIST_TTL_MS 调整；QA_NO_KBASE_LIST_CACHE=1 关闭。
 */
const KBASE_LIST_CACHE = { at: 0, value: null, inflight: null };
const KBASE_LIST_TTL_MS = Number(process.env.QA_KBASE_LIST_TTL_MS || 30000);
const KBASE_LIST_OFF = process.env.QA_NO_KBASE_LIST_CACHE === '1';
const KBASE_DIRS_CACHE = { at: 0, map: null, raw: null, inflight: null };
const KB_DETAIL_CACHE = new Map(); // id -> { at, data }
const KB_DETAIL_TTL_MS = Number(process.env.QA_KB_DETAIL_TTL_MS || 5 * 60 * 1000);
let KB_MUTATED_SINCE_BOOT = false;
/* 会改变知识库登记/挂载状态的 op：成功后必须让 kbase.list 缓存失效。
 * 用显式清单而不是前缀正则 —— 前缀会误伤只读 op：
 *   kb.type.info / kb.obj.materialtype  只读，不该使缓存失效
 *   kbase.merged                        只读查询，会被 kbase.merge 前缀误判
 * 只读 op 被误判不会报错，但会让降频形同虚设。 */
const KBASE_MUTATING_OPS = new Set([
  'assist.kb.create', 'assist.kb.depend', 'assist.kb.load', 'assist.kb.unload',
  'assist.kb.unmount', 'assist.kb.unregister',
  'kbase.merge', 'kbase.unreg',
  'kb.obj.create', 'kb.obj.put', 'kb.obj.remove', 'kb.obj.slot.remove', 'kb.obj.adopt', 'kb.obj.resync',
  'category.register',
  'kb.lifecycle.load', 'kb.lifecycle.unload', 'kb.sync.pull',
  'kb.version.check', 'kb.publish.register', 'kb.catalog.reload',
  'ws.commit', 'ws.snapshot.restore', 'ws.route.register',
  'ws.sol.archive', 'ws.sol.pack',
  'ws.kb.create',
]);
function kbaseMutating(op) {
  if (KBASE_MUTATING_OPS.has(op)) return true;
  // assist.kb.* 是知识库生命周期，新增子类也应失效
  return /^assist\.kb\./.test(op);
}

function invalidateKbaseList() {
  KBASE_LIST_CACHE.at = 0;
  KBASE_LIST_CACHE.value = null;
  KBASE_DIRS_CACHE.at = 0;
  KBASE_DIRS_CACHE.map = null;
  KBASE_DIRS_CACHE.raw = null;
}

async function getKbaseDirsMap(timeoutMs = 6000) {
  if (!serviceExchange) return new Map();
  const now = Date.now();
  if (KBASE_DIRS_CACHE.map && now - KBASE_DIRS_CACHE.at < 60000) return KBASE_DIRS_CACHE.map;
  if (KBASE_DIRS_CACHE.inflight) return KBASE_DIRS_CACHE.inflight;
  KBASE_DIRS_CACHE.inflight = (async () => {
    try {
      const dr = await serviceExchange.call('kbase.dirs', {}, { timeoutMs });
      const m = new Map();
      const arr = (dr && dr.ok && Array.isArray(dr.payload)) ? dr.payload : [];
      for (const d of arr) {
        if (d && d.entry != null && d.dir) m.set(Number(d.entry), String(d.dir));
      }
      if (m.size > 0) {
        KBASE_DIRS_CACHE.map = m;
        KBASE_DIRS_CACHE.raw = arr;
        KBASE_DIRS_CACHE.at = Date.now();
      }
      return KBASE_DIRS_CACHE.map || m;
    } catch {
      return KBASE_DIRS_CACHE.map || new Map();
    } finally {
      KBASE_DIRS_CACHE.inflight = null;
    }
  })();
  return KBASE_DIRS_CACHE.inflight;
}

/** 统一 kbase.list 降频入口：所有内部与外部调用共享同一份 TTL 缓存与在飞 Promise，
 *  避免绕过缓存导致 daemon 每次调用净增 ~4535 个堆对象。 */
async function callKbaseList(params = {}, timeoutMs = 8000) {
  if (!serviceExchange) return null;
  const svc = serviceExchange;
  if (KBASE_LIST_OFF) return svc.call('kbase.list', params || {}, { timeoutMs });
  const now = Date.now();
  const hit = KBASE_LIST_CACHE.value;
  if (hit !== null && now - KBASE_LIST_CACHE.at < KBASE_LIST_TTL_MS) return hit;
  if (KBASE_LIST_CACHE.inflight) return KBASE_LIST_CACHE.inflight;
  KBASE_LIST_CACHE.inflight = (async () => {
    try {
      const r = await svc.call('kbase.list', params || {}, { timeoutMs });
      if (r && r.ok) { KBASE_LIST_CACHE.value = r; KBASE_LIST_CACHE.at = Date.now(); }
      return r;
    } finally {
      KBASE_LIST_CACHE.inflight = null;
    }
  })();
  return KBASE_LIST_CACHE.inflight;
}

/** inspect.snapshot 在飞合并 + 120ms 微缓存：200ms 持续刷新与仪表盘并发请求共享同一次 IPC，
 *  避免单轮打两次交换目录请求及超时时双倍累加 hungStrikes。 */
const INSPECT_SNAP_CACHE = { at: 0, value: null, inflight: null };
async function callInspectSnapshot() {
  if (!serviceExchange) return null;
  const now = Date.now();
  if (!CACHE_OFF && INSPECT_SNAP_CACHE.value && now - INSPECT_SNAP_CACHE.at < 120) {
    return INSPECT_SNAP_CACHE.value;
  }
  if (INSPECT_SNAP_CACHE.inflight) return INSPECT_SNAP_CACHE.inflight;
  INSPECT_SNAP_CACHE.inflight = (async () => {
    try {
      const svc = serviceExchange;
      const r = await svc.call('inspect.snapshot', {}, { timeoutMs: 1500 });
      if (r && r.ok) {
        const pl = (r.payload && typeof r.payload === 'object' && !Array.isArray(r.payload))
          ? r.payload
          : Object.fromEntries((Array.isArray(r.payload) ? r.payload : [])
            .filter((p) => Array.isArray(p) && p.length === 2));
        INSPECT_SNAP_CACHE.value = pl;
        INSPECT_SNAP_CACHE.at = Date.now();
        return pl;
      }
      return null;
    } finally {
      INSPECT_SNAP_CACHE.inflight = null;
    }
  })();
  return INSPECT_SNAP_CACHE.inflight;
}

function mockPollingState() {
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
}

async function staticInspectFallback() {
  return asyncTtlCache('inspectStatic', async () => {
    const sols = await adapter.listSolutions();
    const flowFile = sols.find((s) => /ServiceInspireLoop\.lan$/i.test(s.file))
      || sols.find((s) => /\.lan$/i.test(s.file));
    let flowSrc = flowFile ? flowFile.source : null;
    if (flowFile && !flowSrc) {
      const pair = await adapter.getSolutionSource(flowFile.file).catch(() => null);
      flowSrc = pair ? pair.lan : null;
    }
    const pol = mockPollingState();
    return {
      contexts: buildContexts(sols),
      flow: flowFile && flowSrc
        ? buildSolutionFlow(flowSrc, flowFile.file)
        : { nodes: [], edges: [], source: null },
      machines: pol.machines,
      questionFlow: pol.questionFlow,
      pollingNote: pol.note,
    };
  }, 30000);
}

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
const MANUAL_DESC_CACHE = new Map(); // dir -> { mtimeMs, map }
const DISK_SI_DIR_CACHE = new Map(); // dir -> { mtimeKey, objs }
const DISK_SI_INDEX = { ready: false, at: 0, inflight: null, value: null };
const _statCache = new Map();
const _solNodeInfoCache = new Map();
const _overviewRespCache = new Map();

function invalidateKbSnap() {
  KB_SNAP.at = 0;
  KB_DETAIL_CACHE.clear();
  DISK_SI_INDEX.at = 0;
  _solNodeInfoCache.clear();
  _overviewRespCache.clear();
}

/** 手册《意向性对象手册.md》→ {si: desc}：按文件 mtime 缓存，避免每次重复同步读盘与正则扫描 */
function readManualDescs(dir) {
  if (!dir) return new Map();
  const fp = path.join(KRS_DIR, dir, '意向性对象手册.md');
  try {
    const st = fs.statSync(fp);
    const hit = MANUAL_DESC_CACHE.get(dir);
    if (hit && hit.mtimeMs === st.mtimeMs) return hit.map;
    const m = new Map();
    const text = fs.readFileSync(fp, 'utf8');
    for (const line of text.split('\n')) {
      const r = /^\|\s*(\d+)\s*\|([^|]*)\|([^|]*)\|\s*$/.exec(line.trim());
      if (r) m.set(Number(r[1]), String(r[3]).trim().replace(/^\*\s*/, ''));
    }
    MANUAL_DESC_CACHE.set(dir, { mtimeMs: st.mtimeMs, map: m });
    return m;
  } catch {
    return new Map();
  }
}

const SKIP_KRS_TOP_DIRS = new Set(['Data', 'Service_Exchange', 'Service_Exchange_Test', 'Test_KRS']);
const CROSS_SYM_HOOK = 0x8100;
const CROSS_SYM_BASE = 0x01800000;
const CROSS_SYM_END = 0x01820000;
const KRS_BASE_UID = 0x10000;
const EPI_CONCEPTS_UID = 65791;

function isPrintableAsciiCString(b) {
  if (!b || b.length < 2 || b[b.length - 1] !== 0) return false;
  for (let i = 0; i < b.length - 1; i++) {
    if (b[i] < 0x20 || b[i] > 0x7e) return false;
  }
  return true;
}

/** 解析单库对象集（bySi）中对象 4 槽 0x8100 挂接的跨知识库引用符号表：
 *  <SI(LocalSymSI)> -> <[u32 l1][SI(KRS_SuperIndex)][u32 l2][SI(TargetObjSI)]> */
function parseSymTabFromBySi(bySi, uidToDir) {
  const symToTarget = new Map();
  const targetToSym = new Map();
  if (!bySi) return { symTabSi: null, symToTarget, targetToSym };
  const baseObj = bySi.get(4);
  if (!baseObj || !Array.isArray(baseObj.pairs)) return { symTabSi: null, symToTarget, targetToSym };
  let symTabSi = null;
  for (const p of baseObj.pairs) {
    if (decodeSIBytes(p.q) === CROSS_SYM_HOOK) {
      symTabSi = decodeSIBytes(p.m);
      break;
    }
  }
  if (symTabSi == null || !bySi.has(symTabSi)) return { symTabSi: null, symToTarget, targetToSym };
  const symObj = bySi.get(symTabSi);
  for (const p of (symObj.pairs || [])) {
    const localSym = decodeSIBytes(p.q);
    if (localSym == null || localSym < CROSS_SYM_BASE || localSym >= CROSS_SYM_END) continue;
    const mb = p.m;
    if (!mb || mb.length < 10) continue;
    const l1 = mb.readUInt32LE(0);
    if (l1 < 1 || l1 > 4 || 8 + l1 > mb.length) continue;
    const l2 = mb.readUInt32LE(4 + l1);
    if (l2 < 1 || l2 > 4 || 8 + l1 + l2 !== mb.length) continue;
    const targetUid = decodeSIBytes(mb.subarray(4, 4 + l1));
    const targetSi = decodeSIBytes(mb.subarray(8 + l1, 8 + l1 + l2));
    if (targetUid == null || targetSi == null) continue;
    const targetDir = targetUid === KRS_BASE_UID
      ? 'KRS_Base'
      : (uidToDir ? (uidToDir.get(targetUid) || null) : null);
    symToTarget.set(localSym, { targetUid, targetDir, targetSi });
    targetToSym.set(`${targetUid}:${targetSi}`, localSym);
  }
  return { symTabSi, symToTarget, targetToSym };
}

/** 在指定知识库作用域（meta）内识别 1..4 字节超索引质料（库内 0 基对象或跨库代理符号） */
function detectScopedMaterialSi(qSi, mBuf, objSi, meta) {
  if (!mBuf || mBuf.length < 1 || mBuf.length > 4) return null;
  const isKernel = meta && meta.dir === 'KRS_Base';
  const relQ = qSi != null ? (isKernel ? (qSi & 0xffff) : qSi) : -1;
  if (relQ === 2 || relQ === 4) return null;
  if (mBuf.length >= 2 && isPrintableAsciiCString(mBuf)) return null;
  const msi = decodeSIBytes(mBuf);
  if (msi == null || msi === objSi) return null;
  if (msi >= CROSS_SYM_BASE && msi < CROSS_SYM_END) {
    const xTarget = meta && meta.symTab ? meta.symTab.symToTarget.get(msi) : null;
    if (xTarget) return { kind: 'xref', si: msi, target: xTarget };
    return null;
  }
  if (isKernel) {
    if (msi >= 0x10000 && meta.bySi && meta.bySi.has(msi)) {
      return { kind: 'local', si: msi };
    }
    return null;
  }
  if (msi >= 4 && meta && meta.bySi && meta.bySi.has(msi)) {
    return { kind: 'local', si: msi };
  }
  return null;
}

function loadCatalogUidMapsSync() {
  const uidToDir = new Map([[KRS_BASE_UID, 'KRS_Base'], [2, 'KRS_Base']]);
  const dirToUid = new Map([['KRS_Base', KRS_BASE_UID]]);
  try {
    const catPath = path.join(KRS_DIR, 'Data', 'KB_Registry', 'kb_catalog.json');
    if (fs.existsSync(catPath)) {
      const catDoc = JSON.parse(fs.readFileSync(catPath, 'utf8'));
      for (const e of ((catDoc && catDoc.entries) || [])) {
        const uid = Number(e && e.anchoring && e.anchoring.anchorUid);
        const dir = String((e && e.kbId) || '').trim();
        if (Number.isFinite(uid) && uid >= 2 && dir) {
          uidToDir.set(uid, dir);
          dirToUid.set(dir, uid);
        }
      }
    }
  } catch { /* ignore */ }
  return { uidToDir, dirToUid };
}

/** 零 IPC 磁盘级全仓超索引元数据索引（SI→名称、SI→手册描述、SI→所属目录、目录→对象集与跨库符号表）。
 *  按各库 merged.txt mtime 增量复用，首次异步构建 ~120ms，彻底解除单库查看对 191 库 IPC 轮询的依赖。 */
async function ensureDiskSiIndex() {
  const now = Date.now();
  if (DISK_SI_INDEX.value && now - DISK_SI_INDEX.at < 5 * 60 * 1000) return DISK_SI_INDEX.value;
  if (DISK_SI_INDEX.inflight) return DISK_SI_INDEX.inflight;
  DISK_SI_INDEX.inflight = (async () => {
    try {
      const fsp = fs.promises;
      const { uidToDir, dirToUid } = loadCatalogUidMapsSync();
      let dirents = [];
      try { dirents = await fsp.readdir(KRS_DIR, { withFileTypes: true }); } catch { dirents = []; }
      const kbDirs = dirents
        .filter((e) => e.isDirectory() && !SKIP_KRS_TOP_DIRS.has(e.name) && !e.name.startsWith('_'))
        .map((e) => e.name);

      const perDir = new Map();
      let idx = 0;
      const worker = async () => {
        while (idx < kbDirs.length) {
          const dir = kbDirs[idx++];
          const absDir = path.join(KRS_DIR, dir);
          const mergedPath = path.join(absDir, 'merged.txt');
          let mergedStat = null;
          try { mergedStat = await fsp.stat(mergedPath); } catch { mergedStat = null; }
          const mtimeKey = mergedStat ? `m:${mergedStat.size}:${mergedStat.mtimeMs}` : 'loose';
          const cachedDir = DISK_SI_DIR_CACHE.get(dir);
          if (cachedDir && mtimeKey !== 'loose' && cachedDir.mtimeKey === mtimeKey) {
            perDir.set(dir, cachedDir.objs);
            continue;
          }
          const objs = [];
          const seen = new Set();
          if (mergedStat) {
            try {
              const buf = await fsp.readFile(mergedPath);
              for (const o of parseObjectFile('merged.txt', buf)) {
                if (o.si == null) continue;
                seen.add(o.si);
                objs.push({ si: o.si, name: pairsShowName(o.pairs), size: 0, pairs: o.pairs });
              }
            } catch { /* ignore */ }
          }
          // 补充散文件 <SI>.txt（未合并或新增散文件）
          try {
            const sub = await fsp.readdir(absDir, { withFileTypes: true });
            for (const f of sub) {
              if (!f.isFile() || !/^\d+\.txt$/i.test(f.name)) continue;
              const si = Number(path.basename(f.name, '.txt'));
              if (!Number.isFinite(si) || seen.has(si)) continue;
              try {
                const buf = await fsp.readFile(path.join(absDir, f.name));
                const parsed = parseObjectFile(f.name, buf);
                for (const o of parsed) {
                  if (o.si == null || seen.has(o.si)) continue;
                  seen.add(o.si);
                  objs.push({ si: o.si, name: pairsShowName(o.pairs), size: buf.length, pairs: o.pairs });
                }
              } catch { /* ignore */ }
            }
          } catch { /* ignore */ }
          if (mtimeKey !== 'loose') DISK_SI_DIR_CACHE.set(dir, { mtimeKey, objs });
          perDir.set(dir, objs);
        }
      };
      await Promise.all(Array.from({ length: Math.min(12, kbDirs.length || 1) }, worker));

      const allSis = new Set(Object.keys(KNOWN_SUPER_INDEX).map(Number).filter(Number.isFinite));
      const names = new Map();
      const descs = new Map();
      const ownerDirBySi = new Map();
      const namesObj = Object.create(null);
      const perDirMeta = new Map();

      // 优先索引 KRS_Base（全局唯一 >= 0x10000 段），再索引全部 0 基知识库及其跨库符号表
      const orderedDirs = [...perDir.keys()].sort((a, b) => (a === 'KRS_Base' ? -1 : b === 'KRS_Base' ? 1 : a.localeCompare(b)));
      for (const dir of orderedDirs) {
        const objs = perDir.get(dir) || [];
        const bySi = new Map();
        for (const o of objs) bySi.set(o.si, o);
        const libDescs = readManualDescs(dir);
        const symTab = dir === 'KRS_Base'
          ? { symTabSi: null, symToTarget: new Map(), targetToSym: new Map() }
          : parseSymTabFromBySi(bySi, uidToDir);
        const anchorUid = dirToUid.get(dir) || (dir === 'KRS_Base' ? KRS_BASE_UID : null);
        perDirMeta.set(dir, { dir, anchorUid, objs, bySi, manualDescs: libDescs, symTab });

        if (dir === 'KRS_Base') {
          for (const [si, d] of libDescs) {
            if (d) descs.set(si, d);
          }
          for (const o of objs) {
            allSis.add(o.si);
            ownerDirBySi.set(o.si, dir);
            if (o.name) {
              names.set(o.si, o.name);
              namesObj[String(o.si)] = o.name;
            }
          }
        } else {
          for (const o of objs) {
            allSis.add(o.si);
          }
        }
      }

      const val = {
        allSis, names, namesObj, descs, ownerDirBySi,
        perDir, perDirMeta, uidToDir, dirToUid,
        count: names.size, at: Date.now(),
      };
      DISK_SI_INDEX.value = val;
      DISK_SI_INDEX.at = val.at;
      DISK_SI_INDEX.ready = true;
      return val;
    } finally {
      DISK_SI_INDEX.inflight = null;
    }
  })();
  return DISK_SI_INDEX.inflight;
}

/** 按需单知识库详情加载：仅请求当前知识库 1 次 kbase.objects（~10ms），
 *  并按本库条目及出向引用 SI 按需裁剪 names/descs（载荷从 ~1.9MB 降至 ~10KB）。 */
async function getSingleKbDetailService(id) {
  if (!serviceExchange) return null;
  const key = String(id);
  const hit = KB_DETAIL_CACHE.get(key);
  if (hit && Date.now() - hit.at < KB_DETAIL_TTL_MS) return hit.data;

  const lr = await callKbaseList({}, 6000);
  const rows = (lr && lr.ok && Array.isArray(lr.payload)) ? lr.payload : [];
  if (!rows.length) return null;

  const slugOf = (s) => String(s || '').toLowerCase().replace(/_/g, '-');
  let row = rows.find((b) => String(b.id) === key);
  let dirByEntry = KBASE_DIRS_CACHE.map;
  if (!row) {
    dirByEntry = await getKbaseDirsMap(6000);
    row = rows.find((b) => {
      const d = b.dir || dirByEntry.get(Number(b.id)) || (Number(b.id) === 2 ? 'KRS_Base' : '');
      return d && (d === key || slugOf(d) === key.toLowerCase());
    });
  }
  if (!row) return null;

  // 并行发起当前单库的 kbase.objects IPC、目录映射与磁盘超索引元数据表（互不串行等待）
  const [objResp, dirsMap, diskIdx] = await Promise.all([
    (row.mounted && row.context != null)
      ? serviceExchange.call('kbase.objects', { context: Number(row.context) }, { timeoutMs: 8000 }).catch(() => null)
      : Promise.resolve(null),
    dirByEntry ? Promise.resolve(dirByEntry) : getKbaseDirsMap(6000),
    Promise.race([
      ensureDiskSiIndex().catch(() => null),
      new Promise((r) => setTimeout(() => r(DISK_SI_INDEX.value || null), 350)),
    ]),
  ]);

  const dir = row.dir || dirsMap.get(Number(row.id)) || (Number(row.id) === 2 ? 'KRS_Base' : null);
  if (dir && row.dir == null) row.dir = dir;
  const libDescs = readManualDescs(dir);
  const entries = [];

  if (row.mounted && row.context != null) {
    const r = objResp;
    if (r && r.ok && Array.isArray(r.payload)) {
      for (const o of r.payload) {
        if (!o || o.si == null) continue;
        entries.push({
          id: String(o.si),
          label: o.name || String(o.si),
          name: o.name || null,
          si: o.si,
          kind: 'unit',
          sub: '意向性对象',
          desc: libDescs.get(Number(o.si)) || null,
          path: `context:${row.context}`,
          size: o.size || 0,
          refs: o.refs || [],
        });
      }
    }
  } else if (diskIdx && dir && diskIdx.perDir.has(dir)) {
    const meta = diskIdx.perDirMeta ? diskIdx.perDirMeta.get(dir) : null;
    for (const o of diskIdx.perDir.get(dir)) {
      const refs = [];
      for (const p of o.pairs) {
        const qsi = decodeSIBytes(p.q);
        const det = detectScopedMaterialSi(qsi, p.m, o.si, meta);
        if (det) refs.push(det.si);
      }
      entries.push({
        id: String(o.si),
        label: o.name || String(o.si),
        name: o.name || null,
        si: o.si,
        kind: 'unit',
        sub: '意向性对象',
        desc: libDescs.get(Number(o.si)) || null,
        path: dir,
        size: o.size || 0,
        refs: [...new Set(refs)],
      });
    }
  }

  // 只携带本库条目及跨库符号表引用 ghost 节点所需的 names、descs 与 xrefs（严格隔离各 0 基库局部 SI）
  const scopedNames = Object.create(null);
  const scopedDescs = Object.create(null);
  const scopedXrefs = Object.create(null);
  const idxVal = diskIdx || DISK_SI_INDEX.value;
  const selfMeta = (idxVal && idxVal.perDirMeta && dir) ? idxVal.perDirMeta.get(dir) : null;
  for (const e of entries) {
    if (e.name) scopedNames[String(e.si)] = e.name;
    if (e.desc) scopedDescs[String(e.si)] = e.desc;
    for (const ref of (e.refs || [])) {
      const rsi = Number(ref);
      if (!Number.isFinite(rsi)) continue;
      const sk = String(rsi);
      const xTarget = (selfMeta && selfMeta.symTab) ? selfMeta.symTab.symToTarget.get(rsi) : null;
      if (xTarget) {
        const tMeta = (idxVal && idxVal.perDirMeta && xTarget.targetDir)
          ? idxVal.perDirMeta.get(xTarget.targetDir) : null;
        const tObj = tMeta ? tMeta.bySi.get(xTarget.targetSi) : null;
        const tName = (tObj && tObj.name)
          || (xTarget.targetUid === KRS_BASE_UID && KNOWN_SUPER_INDEX[xTarget.targetSi] && KNOWN_SUPER_INDEX[xTarget.targetSi].label)
          || null;
        const tLabel = `${xTarget.targetDir || xTarget.targetUid}#${xTarget.targetSi}`;
        scopedNames[sk] = tName ? `${tName} (${tLabel})` : tLabel;
        const tDesc = (tMeta && tMeta.manualDescs && tMeta.manualDescs.get(xTarget.targetSi)) || null;
        if (tDesc) scopedDescs[sk] = tDesc;
        scopedXrefs[sk] = {
          krsUid: xTarget.targetUid,
          dir: xTarget.targetDir || null,
          si: xTarget.targetSi,
          name: tName,
        };
      } else if (rsi >= 0x10000) {
        if (!scopedNames[sk] && idxVal && idxVal.names.has(rsi)) {
          scopedNames[sk] = idxVal.names.get(rsi);
        }
        if (!scopedDescs[sk] && idxVal && idxVal.descs.has(rsi)) {
          scopedDescs[sk] = idxVal.descs.get(rsi);
        }
      } else {
        if (!scopedNames[sk] && selfMeta && selfMeta.bySi.has(rsi)) {
          const lo = selfMeta.bySi.get(rsi);
          if (lo && lo.name) scopedNames[sk] = lo.name;
        }
        if (!scopedDescs[sk]) {
          const d = libDescs.get(rsi) || null;
          if (d) scopedDescs[sk] = d;
        }
      }
    }
  }

  const data = {
    id: String(row.id),
    dir: dir || undefined,
    name: row.name,
    kind: row.kind,
    path: row.mounted ? `context:${row.context}` : (dir || ''),
    stats: { entries: entries.length, edges: entries.reduce((s2, x) => s2 + (x.refs || []).length, 0) },
    names: scopedNames,
    descs: scopedDescs,
    xrefs: scopedXrefs,
    entries,
    source: 'kernel',
    mounted: row.mounted,
    context: row.context,
    depends: row.depends || [],
  };
  KB_DETAIL_CACHE.set(String(row.id), { at: Date.now(), data });
  if (key !== String(row.id)) KB_DETAIL_CACHE.set(key, { at: Date.now(), data });
  KB_LIVE.details.set(String(row.id), { at: Date.now(), data });
  return data;
}

async function kbSnapshot() {
  if (!serviceExchange) throw new Error('service mode disabled');
  if (KB_SNAP.snap && Date.now() - KB_SNAP.at < 60000) return KB_SNAP.snap;
  if (KB_SNAP.inflight) return KB_SNAP.inflight;
  KB_SNAP.inflight = (async () => {
    try {
      const svc = serviceExchange;
      const lr = await callKbaseList({}, 8000);
      const rows = (lr && lr.ok ? lr.payload : []);
      if (!rows.length) throw new Error('empty kbase.list');
      // kbase.dirs：登记 SI → 库目录名（读手册用）；失败不阻断快照
      const dirByEntry = new Map();
      try {
        const dr = await svc.call('kbase.dirs', {}, { timeoutMs: 8000 });
        for (const d of (dr && dr.ok && dr.payload) || [])
          if (d && d.entry != null && d.dir) dirByEntry.set(Number(d.entry), d.dir);
      } catch { }
      const names = {};
      const descs = {};   // 全库 SI → 手册描述（跨库 ghost 节点兜底显示）
      const bases = new Array(rows.length);
      // 分批小并发+批间让步：daemon 串行认领请求，每批 3 个并在批间让步 10ms，
      // 避免后台快照在 3s 预热期一次性积压 6 个 .req 把前台 ws.sol.list / ping 挤到超时
      for (let i = 0; i < rows.length; i += 3) {
        await Promise.all(rows.slice(i, i + 3).map(async (b, j) => {
          const idx = i + j;
          const entries = [];
          const dir = dirByEntry.get(Number(b.id)) ||
            (Number(b.id) === 2 ? 'KRS_Base' : null);
          if (dir && b.dir == null) b.dir = dir;
          // 手册描述：无 ShowStream 的对象经手册描述兜底显示
          const libDescs = readManualDescs(dir);
          for (const [si, d] of libDescs) if (d && !descs[si]) descs[si] = d;
          if (b.mounted && b.context != null) {
            try {
              const r = await svc.call('kbase.objects', { context: Number(b.context) }, { timeoutMs: 12000 });
              if (r && r.ok && Array.isArray(r.payload)) {
                for (const o of r.payload) {
                  if (!o || o.si == null) continue;
                  entries.push({
                    id: String(o.si), label: o.name || String(o.si),
                    name: o.name || null, si: o.si, kind: 'unit', sub: '意向性对象',
                    desc: libDescs.get(Number(o.si)) || null,
                    path: `context:${b.context}`, size: o.size || 0, refs: o.refs || [],
                  });
                  if (o.name) names[String(o.si)] = o.name;
                }
              }
            } catch { /* 单库失败保留空 entries，不阻断快照 */ }
          }
          bases[idx] = { row: b, entries };
        }));
        if (i + 3 < rows.length) await new Promise((r) => setTimeout(r, 10));
      }
      const snap = { bases, names, descs, at: Date.now() };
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
function ttlCache(key, producer, ttlMs) {
  if (CACHE_OFF) return producer();
  const now = Date.now();
  const ttl = ttlMs || CACHE_TTL_MS;
  const hit = _cache.get(key);
  if (hit && now - hit.at < ttl) return hit.value;
  const value = producer();
  _cache.set(key, { at: now, value });
  return value;
}

/** 异步版的 TTL 缓存。
 *  ttlCache 是同步的，对 async producer 会把 Promise 存进缓存——那样失败也会
 *  被缓存住，而且并发时无法共享同一个在飞请求。这里单独处理：
 *    - 命中未过期 → 直接返回
 *    - 有在飞请求 → 复用（避免并发重复计算）
 *    - 失败不写缓存（下次可重试）
 *  /solutions/graphs 要解析全部 .lan 并做子图同构校验，实测 26~32 秒，
 *  前端每次打开「全部方案视图」都等这么久不可接受。 */
const _asyncCache = new Map();
const _asyncInflight = new Map();
const GRAPHS_TTL_MS = Number(process.env.QA_GRAPHS_TTL_MS || 10 * 60 * 1000);
async function asyncTtlCache(key, producer, ttlMs) {
  if (CACHE_OFF) return producer();
  const now = Date.now();
  const ttl = ttlMs || GRAPHS_TTL_MS;
  const hit = _asyncCache.get(key);
  if (hit && now - hit.at < ttl) return hit.value;
  const fly = _asyncInflight.get(key);
  if (fly) return fly;
  const p = (async () => {
    try {
      const value = await producer();
      _asyncCache.set(key, { at: Date.now(), value });
      return value;
    } finally {
      _asyncInflight.delete(key);
    }
  })();
  _asyncInflight.set(key, p);
  return p;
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
/* 目录树扫描缓存：★ 这是后端假死的根源，不是优化项。
 *
 * scanKrs 每次调用都完整递归 + 逐文件 statSync。kbaseFiles() 为了取「某个库
 * 目录直属的文件」，每次都调 scanKrs(KRS_DIR) 全量扫一遍；而 unitObjects()
 * 对每个知识库各调一次 kbaseFiles，archiveOwnerMap / solutionOwnerMap 又各
 * 遍历全部知识库——于是 O(库数 × 文件数) 次全量 stat。
 *
 * 实测 /api/v1/solutions 单次 114s（CPU profile：stat 占 ~70s、open ~12s，
 * 全在 walk 里），期间 Node 事件循环被占死，连 /api/v1/health 都答不出——
 * 前端探活超时即判 OFFLINE，表现就是「前端无法访问后端」。
 *
 * 文件树不需要秒级新鲜度：缓存 30s，把 12×N 次扫描压回 1 次。 */
const _scanCache = new Map();
/* 目录树 TTL 要**远大于一次扫描耗时**：全新解包首次扫描实测 77-81s
 * （文件不在系统/杀毒缓存里，单次 stat 可到 10ms 量级），若 TTL 只有 30s，
 * 缓存永远在"刚填好就过期"，同步路径于是无休止地整扫，把事件循环按死。
 * 文件树变化用 invalidateScanCache() 显式失效，不靠 TTL 收敛。 */
const SCAN_TTL_MS = Number(process.env.QA_SCAN_TTL_MS || 10 * 60 * 1000);
/** 同步入口：**只读缓存**，绝不自己扫盘（同进程枚举那条铁律）。
 *  缓存没有/过期就踢一次异步预热，先返回手里的（可能陈旧、可能为空）。
 *  所有对外入口都在 async 侧 await 过 ensureKrsScan()，首次不会读到空。 */
function scanKrs(baseDir) {
  const hit = _scanCache.get(baseDir);
  if (hit && Date.now() - hit.at < SCAN_TTL_MS) return hit.value;
  /* 子目录不要单独预热：KRS_DIR 的全树缓存里本来就有这些文件，直接筛子集。
   * 否则 listSolutions 会对「标准归档目录 + 每个库目录 + examples」各踢一次
   * 扫描（几十次并发 _walkAsync），冷启动时自己又造出一轮 IO 洪水——实测
   * 干掉了别的瓶颈后仍要 46s，来源就是这里。 */
  if (baseDir !== KRS_DIR && baseDir.startsWith(KRS_DIR + path.sep)) {
    const all = _scanCache.get(KRS_DIR);
    if (all && Date.now() - all.at < SCAN_TTL_MS) {
      const relBase = path.relative(KRS_DIR, baseDir).replace(/\\/g, '/');
      const prefix = relBase ? relBase + '/' : '';
      const sub = all.value
        .filter((f) => f.rel.startsWith(prefix))
        .map((f) => ({ rel: f.rel.slice(prefix.length), name: f.name, size: f.size, mtime: f.mtime }));
      _scanCache.set(baseDir, { at: Date.now(), value: sub });
      return sub;
    }
    warmScanKrs(KRS_DIR).catch(() => { });
    return hit ? hit.value : [];
  }
  warmScanKrs(baseDir).catch(() => { });
  return hit ? hit.value : [];
}

/* 异步扫描 + 启动预热。
 *
 * 同步 scanKrs 有个致命的第一次：全新解包的文件不在系统缓存/杀毒白名单里，
 * statSync 单个可到 10ms 量级，5682 个文件 → 实测 77 秒。这 77 秒里事件循环
 * 完全死住，/api/v1/health 也答不出，前端探活 6s 超时 → OFFLINE。缓存虽能把
 * 后续请求降到毫秒，但「第一次」必须挪出请求路径。
 *
 * 做法：启动即异步预热（fs.promises，不阻塞），请求入口 await 这份预热。
 * 预热完成后同步 scanKrs 读到的就是热缓存。 */
const SCAN_WALK_CONCURRENCY = Number(process.env.QA_SCAN_CONCURRENCY || 12);
async function _walkAsync(baseDir) {
  const out = [];
  const fsp = fs.promises;
  const queue = [{ dir: baseDir, depth: 0 }];
  let active = 0;
  return new Promise((resolve) => {
    const pump = () => {
      if (queue.length === 0 && active === 0) {
        resolve(out);
        return;
      }
      while (active < SCAN_WALK_CONCURRENCY && queue.length > 0) {
        const { dir, depth } = queue.shift();
        active++;
        fsp.readdir(dir, { withFileTypes: true }).then((entries) => {
          for (const e of entries) {
            const p = path.join(dir, e.name);
            if (e.isDirectory()) {
              if (depth + 1 <= 8) queue.push({ dir: p, depth: depth + 1 });
              continue;
            }
            out.push({
              rel: path.relative(baseDir, p).replace(/\\/g, '/'),
              name: e.name,
              size: 0,
              mtime: null,
            });
          }
        }).catch(() => { }).finally(() => {
          active--;
          pump();
        });
      }
    };
    pump();
  });
}

/** 按需补 size/mtime（带内存缓存，invalidateScanCache 时清空）。 */
async function statOne(absPath) {
  const hit = _statCache.get(absPath);
  if (hit) return hit;
  try {
    const st = await fs.promises.stat(absPath);
    const val = { size: st.size, mtime: st.mtime.toISOString() };
    _statCache.set(absPath, val);
    return val;
  } catch { return { size: 0, mtime: null }; }
}

const _scanWarm = new Map();
/** 预热某目录树（幂等，在飞共享）。完成后写入同步缓存。 */
function warmScanKrs(baseDir) {
  const hit = _scanCache.get(baseDir);
  if (hit && Date.now() - hit.at < SCAN_TTL_MS) return Promise.resolve(hit.value);
  const fly = _scanWarm.get(baseDir);
  if (fly) return fly;
  const p = (async () => {
    try {
      const out = await _walkAsync(baseDir);
      _scanCache.set(baseDir, { at: Date.now(), value: out });
      return out;
    } finally { _scanWarm.delete(baseDir); }
  })();
  _scanWarm.set(baseDir, p);
  return p;
}

/** 请求入口用：确保 KRS 目录树已就绪（异步等待，不阻塞事件循环）。
 *  返回扫描结果；调用方可据此判断"目录确实为空"还是"扫描没拿到"，
 *  避免把空结果写进带长 TTL 的缓存。 */
async function ensureKrsScan() {
  return warmScanKrs(KRS_DIR);
}

/** 首屏的扫描等待上限：正常重启后预热只要 1-2 秒，这里给 8 秒足够覆盖；
 *  只有「全新解包首跑」才会超过（冷文件系统 + 杀毒扫描，实测 60s+），
 *  那时退回缓存里已有的条目，别让页面空转一分钟。 */
const SOLS_SCAN_WAIT_MS = Number(process.env.QA_SOLS_SCAN_WAIT_MS || 8000);
/** 归属图的后台预热延迟：错开首屏与目录树预热，避免三批 IO 叠在一起
 *  把事件循环淹没（那会连带把前端探活的 6s 超时拖爆）。 */
const OWNER_WARM_DELAY_MS = Number(process.env.QA_OWNER_WARM_DELAY_MS || 8000);
let _ownerWarmTimer = null;
/* 方案源码内存缓存：冷启动时读 300 份 .lan/.pi 同样是 IO 洪水（每次 open
 * 都要过杀毒），会连带把探活拖爆。列表先给 file/size/modified，源码由后台
 * 预热填进来；详情面板拿到的 source 为 null 时刷新一次即可。 */
const _srcCache = new Map();
/* stem(小写) → {lan, pi} 的绝对路径。listSolutions 扫描时顺手登记，
 * 「全部方案视图」需要按 stem 直接读盘（不能等后台源码预热——那份预热
 * 要 8s 后才开始，而视图往往在那之前就被点开了）。 */
const _solAbs = new Map();
let _srcWarmTimer = null;
function warmSourcesAtomically(entries) {
  if (_srcWarmTimer || !entries || !entries.length) return;
  _srcWarmTimer = setTimeout(async () => {
    _srcWarmTimer = null;
    const fsp = fs.promises;
    let i = 0;
    const worker = async () => {
      while (i < entries.length) {
        const { abs } = entries[i++];
        if (_srcCache.has(abs)) continue;
        try { _srcCache.set(abs, await fsp.readFile(abs, 'utf8')); } catch { /* 读不到就不缓存 */ }
      }
    };
    await Promise.all(Array.from({ length: Math.min(16, entries.length) }, worker)).catch(() => { });
    // 不再清空 'solutions' 缓存：列表载荷保持轻量（不含全量源码），单方案源码走 /solutions/source 毫秒级直出
  }, 1500);
  if (_srcWarmTimer.unref) _srcWarmTimer.unref();
}
function ownerMapsWarm() {
  if (_ownerWarmTimer) return;
  _ownerWarmTimer = setTimeout(() => {
    _ownerWarmTimer = null;
    solutionOwnerTable()
      // 归属表就绪 → 立刻让「方案清单」缓存失效：否则首屏那份
      // ownerState='pending' 的结果会带着空归属留在缓存里十分钟，
      // 用户看到的归属就会"一会儿有一会儿没有"。
      .then(() => {
        _asyncCache.delete('solutions');
        _asyncCache.delete('solArchives');
        _asyncCache.delete('solutionGraphs');
      })
      .catch(() => { });
  }, OWNER_WARM_DELAY_MS);
  if (_ownerWarmTimer.unref) _ownerWarmTimer.unref();
}

/** 只列 KRS/Data/KRS_Solution（目录树未就绪时的降级路径）。
 *  只读已有缓存，**不发起任何扫描、不读源码**：这条路是在"冷启动还没扫完"
 *  时走的，再去做 IO 就失去了降级的意义。列表字段够前端渲染，源码等下次
 *  刷新（缓存已就绪）再补。 */
function listSolutionsFromStandardDirOnly() {
  const dir = path.join(KRS_DIR, 'Data', 'KRS_Solution');
  const out = [];
  for (const f of scanKrs(dir)) {
    if (!/\.(lan|pi)$/i.test(f.name)) continue;
    const item = {
      file: f.name,
      dir: f.rel.includes('/') ? f.rel.slice(0, f.rel.lastIndexOf('/')) : '.',
      krsRel: 'Data/KRS_Solution/' + f.rel,
      size: f.size,
      modified: f.mtime,
      base: null,
      // 这条降级路径还没算归属（目录树都没扫完），状态是"待定"而不是"没有"
      ownerState: 'pending',
    };
    if (/\.lan$/i.test(f.name)) item.language = '解决方案语言（Solution Language）';
    if (/\.pi$/i.test(f.name)) item.language = '解决方案参数（Parameter Info）';
    out.push(item);
  }
  out.sort((a, b) => (a.dir + a.file).localeCompare(b.dir + b.file, 'zh'));
  return out;
}

/** 启动预热：让首个请求不必承担全量扫描。
 *  延后 3s 再开始：全新解包时这轮扫描要把 6000 个文件过一遍杀毒，CPU/磁盘
 *  会饱和，抢走前端首屏探活的时间片。先让 server 空转几秒把 listen 后的
 *  首批请求服务掉，再开始预热。 */
function warmOnBoot() {
  setTimeout(() => { warmScanKrs(KRS_DIR).catch(() => { }); }, 3000).unref();
}
warmOnBoot();

/** 目录树缓存失效（写入类操作后主动调用，避免读到旧树）。 */
function invalidateScanCache() { _scanCache.clear(); _statCache.clear(); }

function listTxtUnits() {
  if (!_scanCache.has(KRS_DIR)) {
    warmScanKrs(KRS_DIR).catch(() => { });
    return [];
  }
  return ttlCache('units', () => {
    const allScanned = scanKrs(KRS_DIR);
    const out = [];
    const seenDirSi = new Set();
    for (const f of allScanned) {
      if (!f.name.endsWith('.txt')) continue;
      const topSeg = f.rel.split('/')[0];
      if (topSeg === 'Data' || topSeg === 'Service_Exchange' || topSeg === 'Service_Exchange_Test' || topSeg === 'Test_KRS' || topSeg.startsWith('_')) continue;
      const id = Number(path.basename(f.name, '.txt'));
      if (!Number.isFinite(id)) continue;
      const dirKey = (f.rel.includes('/') ? f.rel.slice(0, f.rel.lastIndexOf('/')) : '') + ':' + id;
      if (seenDirSi.has(dirKey)) continue;
      seenDirSi.add(dirKey);
      const known = KNOWN_SUPER_INDEX[id];
      out.push({
        superIndex: id,
        path: f.rel,
        size: f.size,
        modified: f.mtime,
        label: known ? known.label : '知识单元（KRS 序列化对象）',
        note: known ? known.note : '按超索引编号落盘的二进制序列化对象',
      });
    }
    for (const f of allScanned) {
      if (f.name !== 'merged.txt') continue;
      const topSeg = f.rel.split('/')[0];
      if (topSeg === 'Data' || topSeg === 'Service_Exchange' || topSeg === 'Service_Exchange_Test' || topSeg === 'Test_KRS' || topSeg.startsWith('_')) continue;
      const dirPrefix = f.rel.includes('/') ? f.rel.slice(0, f.rel.lastIndexOf('/')) : '';
      try {
        const buf = fs.readFileSync(path.join(KRS_DIR, f.rel));
        const elems = splitElems(buf);
        let i = 0;
        while (i + 1 < elems.length) {
          const siElem = elems[i], cntElem = elems[i + 1];
          if (cntElem.length !== 4 || siElem.length < 1 || siElem.length > 4) { i++; continue; }
          const n = cntElem.readUInt32LE(0);
          if (!n || n > 100000 || i + 2 + n * 2 > elems.length) { i++; continue; }
          const id = decodeSIBytes(siElem);
          let byteLen = 4 + siElem.length + 8;
          for (let k = 0; k < n * 2; k++) byteLen += 4 + elems[i + 2 + k].length;
          if (id !== null && Number.isFinite(id)) {
            const dirKey = dirPrefix + ':' + id;
            if (!seenDirSi.has(dirKey)) {
              seenDirSi.add(dirKey);
              const known = KNOWN_SUPER_INDEX[id];
              out.push({
                superIndex: id,
                path: f.rel,
                size: byteLen,
                modified: f.mtime,
                label: known ? known.label : '知识单元（merged.txt 合并存储对象）',
                note: known ? known.note : '按单文件 merged.txt 落盘的二进制序列化对象',
              });
            }
          }
          i += 2 + n * 2;
        }
      } catch { /* ignore unreadable merged.txt */ }
    }
    return out.sort((a, b) => a.superIndex - b.superIndex);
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
    // `KRS/Data`、交换目录、`_snapshots` 快照备份目录等不是知识库：
    // 纳入会导致离线清单虚增数十个备份库、且污染 solutionOwnerHits 归属裁决与拖慢扫描。
    const topSeg = dirRel.split('/')[0];
    if (topSeg === 'Data' || topSeg === 'Service_Exchange' || topSeg === 'Service_Exchange_Test' || topSeg === 'Test_KRS' || topSeg.startsWith('_')) continue;
    // units 判定看"是否存在对象单元"（数值 SI 名单元或 merged.txt 合并存储），
    // 不能用 every(.txt)——库目录的附属文件（意向性对象手册.md 等）会把整个库误判为 files
    const kind = /obsidian/i.test(dirRel) ? 'obsidian'
      : /krs_solution/i.test(dirRel) ? 'solution'
      : fs_.some((x) => /^\d+\.txt$/i.test(x.name) || x.name === 'merged.txt') ? 'units' : 'files';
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
const utf8s = new TextDecoder('utf-8', { fatal: true });
const utf8l = new TextDecoder('utf-8');

/** 质料/ShowStream 字节 → 文本：UTF-8 严格解码优先（前端经 kb.obj.put 写入的
 *  就是 UTF-8），失败回落 GBK（内核落盘旧数据）。原先一律 GBK 解码导致 UTF-8
 *  中文在详情/图谱里显示为「乱码」。 */
function decodeText(b) {
  if (!b || !b.length) return '';
  try { return utf8s.decode(b); } catch { return gbk.decode(b); }
}

/** 紧凑超索引字节 → SI 数值（与 C++ Math_Base.cpp::SuperIndexToUIntFunction 1..4 字节双射 base-256 严格一致） */
function decodeSIBytes(b) {
  if (!b || b.length < 1 || b.length > 4) return null;
  const MUL = [1, 256, 65536, 16777216];
  let base = 1;
  let out = 0;
  for (let i = 0; i < b.length; i++) {
    out += b[i] * MUL[b.length - 1 - i] + base - 1;
    base *= 256;
  }
  return out;
}

/** 元素流 → 元素数组（[u32 长度][内容] 序列，截断容忍） */
function splitElems(buf) {
  const elems = [];
  let off = 0;
  while (off + 4 <= buf.length) {
    const sz = buf.readUInt32LE(off);
    off += 4;
    if (off + sz > buf.length) break;
    elems.push(buf.subarray(off, off + sz));
    off += sz;
  }
  return elems;
}

/** 元素流 → [{q: Buffer, m: Buffer}]，截断容忍 */
function parseUnitPairs(buf) {
  const elems = splitElems(buf);
  if (elems.length < 3) return [];
  const count = elems[0].length === 4 ? elems[0].readUInt32LE(0) : 0;
  const pairs = [];
  for (let i = 1; i + 1 < elems.length && pairs.length < count; i += 2) {
    pairs.push({ q: elems[i], m: elems[i + 1] });
  }
  return pairs;
}

/** 从已解析序偶数组中取 ShowStream 显示名 */
function pairsShowName(pairs) {
  for (const p of pairs) {
    const qsi = decodeSIBytes(p.q);
    if (qsi !== null && (qsi & 0xffff) === 4) {
      const t = decodeText(p.m).replace(/\0+$/, '').trim();
      return t || null;
    }
  }
  return null;
}

/** 单元的 ShowStream 质料（显示名）；无该质性或质料为空返回 null */
function unitShowName(buf) {
  return pairsShowName(parseUnitPairs(buf));
}

/** 全部单元的 SI → 显示名（含 <SI>.txt 与 merged.txt；长 TTL 缓存，由 invalidate() 主动失效） */
function unitNameMap() {
  return ttlCache('unitNames', () => {
    const map = new Map();
    for (const u of listTxtUnits()) {
      try {
        const n = unitShowName(fs.readFileSync(path.join(KRS_DIR, u.path)));
        if (n && !map.has(u.superIndex)) map.set(u.superIndex, n);
      } catch { /* 读取失败的单元跳过 */ }
    }
    for (const f of scanKrs(KRS_DIR)) {
      if (f.name !== 'merged.txt') continue;
      const topSeg = f.rel.split('/')[0];
      if (topSeg === 'Data' || topSeg === 'Service_Exchange' || topSeg === 'Service_Exchange_Test' || topSeg === 'Test_KRS' || topSeg.startsWith('_')) continue;
      try {
        const objs = parseObjectFile('merged.txt', fs.readFileSync(path.join(KRS_DIR, f.rel)));
        for (const o of objs) {
          if (o.si == null || map.has(o.si)) continue;
          const n = pairsShowName(o.pairs);
          if (n) map.set(o.si, n);
        }
      } catch { /* ignore */ }
    }
    return map;
  }, SCAN_TTL_MS);
}

/** 全部已知意向性对象 SI 集合（与 C++ Service.cpp::MatIsSI 同口径：区分 2..4 字节 SI 引用与短文本/UInt） */
function knownUnitSis() {
  return ttlCache('knownUnitSis', () => {
    const set = new Set(Object.keys(KNOWN_SUPER_INDEX).map(Number).filter(Number.isFinite));
    for (const u of listTxtUnits()) {
      if (Number.isFinite(u.superIndex)) set.add(u.superIndex);
    }
    for (const f of scanKrs(KRS_DIR)) {
      if (f.name !== 'merged.txt') continue;
      const topSeg = f.rel.split('/')[0];
      if (topSeg === 'Data' || topSeg === 'Service_Exchange' || topSeg === 'Service_Exchange_Test' || topSeg === 'Test_KRS' || topSeg.startsWith('_')) continue;
      try {
        const elems = splitElems(fs.readFileSync(path.join(KRS_DIR, f.rel)));
        let i = 0;
        while (i + 1 < elems.length) {
          const siElem = elems[i], cntElem = elems[i + 1];
          if (cntElem.length !== 4 || siElem.length < 1 || siElem.length > 4) { i++; continue; }
          const n = cntElem.readUInt32LE(0);
          if (!n || n > 100000 || i + 2 + n * 2 > elems.length) { i++; continue; }
          const si = decodeSIBytes(siElem);
          if (si !== null) set.add(si);
          i += 2 + n * 2;
        }
      } catch { /* ignore */ }
    }
    return set;
  }, SCAN_TTL_MS);
}

/** 质料元素 → 展示结构：SI 引用 / UTF-8|GBK 文本 / 原始字节 */
function decodeMaterial(b, nameOf) {
  if (!b.length) return { type: 'empty' };
  if (b.length >= 2 && b.length <= 4) {
    const si = decodeSIBytes(b);
    if (si !== null && knownUnitSis().has(si)) {
      return { type: 'si', si, name: nameOf(si) || null };
    }
  }
  if ([...b].every((x) => x === 0 || x >= 0x20)) {
    const t = decodeText(b).replace(/\0+$/, '');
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

/** 知识库目录直属的意向性对象 → 逐对象产出 {si, pairs}。
 *  落盘两形态（与 tools/krs_ref_audit.py iter_objects 同构）：
 *    <SI>.txt   —— 单对象元素流 [u32对数][{质性,质料}×n]
 *    merged.txt —— 平铺元素流，对象块 = [对象SI 元素][u32对数][{质性,质料}×n]
 *  此前只按单对象解析，merged 库中的档案/描述单元完全扫不到。 */
async function unitObjects(dirRel) {
  // 同一库的对象要被 solutionOwnerMap 和 archiveOwnerMap 各遍历一遍，
  // 每次都要读盘 + 解析全部 .txt（merged.txt 尤其大）。不缓存就是双倍。
  // TTL 取 60s：目录树可以缓存十分钟，对象内容不行（用户会改对象）。
  return asyncTtlCache('unitObjects:' + dirRel, () => _unitObjectsUncachedAsync(dirRel), 60000);
}

/** 单文件 → 对象数组（同步解析部分，供异步读取复用） */
function parseObjectFile(name, buf) {
  const out = [];
  if (name === 'merged.txt') {
    const elems = splitElems(buf);
    let i = 0;
    while (i + 1 < elems.length) {
      const siElem = elems[i], cntElem = elems[i + 1];
      if (cntElem.length !== 4 || siElem.length < 1 || siElem.length > 4) { i++; continue; }
      const n = cntElem.readUInt32LE(0);
      if (!n || n > 100000 || i + 2 + n * 2 > elems.length) { i++; continue; }
      const pairs = [];
      for (let k = 0; k < n * 2; k += 2) pairs.push({ q: elems[i + 2 + k], m: elems[i + 3 + k] });
      out.push({ si: decodeSIBytes(siElem), pairs });
      i += 2 + n * 2;
    }
  } else {
    const si = Number(path.basename(name, '.txt'));
    if (Number.isFinite(si)) out.push({ si, pairs: parseUnitPairs(buf) });
  }
  return out;
}

/** 异步版：读盘走 fs.promises + 限流并发。
 *  这是「后端假死」的最后一环——同步 readFileSync 每个 .txt 都要 open/stat，
 *  杀毒实时扫描下单个 open 实测 2.5ms，一个库几百个对象就是秒级，而
 *  listSolutions 要遍历全部知识库两遍。改成异步后事件循环始终可答 health，
 *  前端探活不再因为「后端在忙」而判离线。 */
const OBJ_READ_CONCURRENCY = Number(process.env.QA_OBJ_READ_CONCURRENCY || 16);
async function _unitObjectsUncachedAsync(dirRel) {
  const allFiles = kbaseFiles(dirRel);
  const out = [];
  const seenSi = new Set();
  const fsp = fs.promises;
  const mergedFile = allFiles.find((x) => x.name === 'merged.txt');
  if (mergedFile) {
    try {
      const buf = await fsp.readFile(path.join(KRS_DIR, mergedFile.rel));
      for (const o of parseObjectFile('merged.txt', buf)) {
        if (o.si != null) seenSi.add(o.si);
        out.push(o);
      }
    } catch { /* fallback to loose files */ }
  }
  const files = allFiles.filter((x) => {
    if (!/^\d+\.txt$/i.test(x.name)) return false;
    const si = Number(path.basename(x.name, '.txt'));
    return Number.isFinite(si) && !seenSi.has(si);
  });
  let idx = 0;
  const worker = async () => {
    while (idx < files.length) {
      const f = files[idx++];
      let buf;
      try { buf = await fsp.readFile(path.join(KRS_DIR, f.rel)); } catch { continue; }
      const objs = parseObjectFile(f.name, buf);
      for (const o of objs) {
        if (o.si != null && seenSi.has(o.si)) continue;
        if (o.si != null) seenSi.add(o.si);
        out.push(o);
      }
    }
  };
  await Promise.all(Array.from({ length: Math.min(OBJ_READ_CONCURRENCY, files.length || 1) }, worker));
  return out;
}

/** ===== 方案归属：一次遍历、确定性裁决 =====
 *
 * 归属不稳定的三个来源（都已修）：
 *  ① 两套扫描各走一遍、各自 `if (!map.has())` **先到先得** —— 命中顺序取决于
 *     `buildKnowledgeBases()` 的排序（按 unitCount 降序，文件数一变顺序就变），
 *     同名方案在多个库出现时归属会随之漂移；
 *  ② 描述单元（低字 0xC）与档案对象（低字 0x27 + ShowStream）被混在一起比，
 *     谁先被扫到谁赢，档案（权威）可能被描述单元盖住；
 *  ③ 前端按 `.pi` 优先取 base，若同名两文件落在不同库，显示还会再变一次。
 *
 * 现在的口径：**先收集全部命中，再按固定优先级裁决**：
 *      via：archive（库字典里真正加载的档案对象） > descriptor（描述单元声明）
 *      同级多库：按库目录名字典序（`dirRel`）取第一个 —— 与扫描顺序无关。
 *    多命中的情况保留在 `conflicts` 里，随方案一起返回，界面上可见。
 */
/** 这个"名字"像不像一个方案（而不是一段正文）？
 *  0x0C（描述单元）与 ShowStream 槽在别的对象里也放普通文本，实测混进过
 *  `translation, macmillan 1929 nidditch edition, oxford`、
 *  `问题·主体当时相信什么、依据什…`、`笛卡尔《第一哲学沉思集》第一沉思`
 *  这类。它们被当成方案名会污染归属表，甚至和真方案撞名。
 *  方案名/路径：无空白、长度可控、主体只含字母数字下划线连字符中文与点。 */
function looksLikeSolutionName(raw) {
  const t = String(raw || '').trim();
  if (!t || /\s/.test(t) || t.length > 96) return false;
  const stem = t.replace(/\\/g, '/').split('/').pop().replace(/\.(lan|pi|con)$/i, '');
  return /^[\w\u4e00-\u9fa5.\-]+$/.test(stem);
}

async function solutionOwnerHits() {
  return asyncTtlCache('solOwnerHits', async () => {
    const hits = new Map(); // stem小写 -> [{baseId, baseName, dirRel, si, via}]
    const push = (b, si, rawName, via) => {
      if (!looksLikeSolutionName(rawName)) return;
      const stem = path.basename(String(rawName).replace(/\\/g, '/'))
        .replace(/\.(lan|pi|con)$/i, '').toLowerCase();
      if (!stem) return;
      if (!hits.has(stem)) hits.set(stem, []);
      const list = hits.get(stem);
      // 同一库、同一来源只记一次（同一对象里可能重复出现同一路径）
      if (list.some((h) => h.baseId === b.id && h.via === via && h.si === si)) return;
      list.push({ baseId: b.id, baseName: b.name, dirRel: b.dirRel || '', si, via });
    };
    for (const b of buildKnowledgeBases().filter((x) => x.kind === 'units')) {
      for (const o of await unitObjects(b.dirRel)) {
        let isArchive = false;
        let archName = null;
        for (const p of o.pairs) {
          const qsi = decodeSIBytes(p.q);
          if (qsi === null) continue;
          const low = qsi & 0xffff;
          if (low === 0x27) isArchive = true;                       // SolutionInformationManager
          else if (low === 4) {                                     // ShowStream
            const t = decodeText(p.m).replace(/\0+$/, '').trim();
            if (t) archName = t;
          } else if (low === 0x0c) {                                // 解决方案替换后参数信息
            const t = decodeText(p.m).replace(/\0+$/, '').trim();
            // 形状校验统一在 push 里做（looksLikeSolutionName）
            if (/\.(lan|pi|con)$/i.test(t)) push(b, o.si, t, 'descriptor');
          }
        }
        if (isArchive && archName) push(b, o.si, archName, 'archive');
      }
    }
    return hits;
  });
}

/** 命中列表 → 唯一归属（确定性：archive 优先 → 库角色优先级 → 目录名字典序）
 *
 *  库角色优先级解决的是"同一个方案被归档进多个库"这类历史重复：
 *  · 页面/应用方案（UiAppRun、UiPage*）同时归档在 `UiFrame_KRS`（页面库）
 *    与 `ImGuiCore_KRS`（控件库）—— 归属应是页面库；
 *  · ImGui 控件示例（CounterWindow/FormInput/ListPanel）同时归档在
 *    `ImGuiCore_KRS` 与 `Monitor_KRS`（监控示例）—— 归属应是控件库；
 *  · Calc 家族同时归档在 `Calc_KRS` 与 `Calc_Service_KRS`（服务路由）；
 *  · AssistRegister 同时归档在 `Assist_KRS` 与 `Workshop_KRS`。
 *  数字越小越"专用"。未列出的库排在已列出之后，仍按目录名字典序，保证
 *  同一份数据每次得到同一结果。 */
const OWNER_LIB_RANK = {
  UiFrame_KRS: 10, UiRender_KRS: 11, ImGuiWidget_KRS: 12,
  Calc_KRS: 10, SubAgent_KRS: 10, Assist_KRS: 10, Filter_KRS: 10,
  ImGuiCore_KRS: 20, Bootstrap_KRS: 20, KRS_Base: 25,
  Workshop_KRS: 40, Calc_Service_KRS: 40,
  // 监控/示例库排在最后：ImGui 控件示例（CounterWindow/FormInput/ListPanel）
  // 同时归档在 ImGuiCore_KRS 与 Monitor_KRS，归属必须是控件库而不是监控示例。
  Monitor_KRS: 45,
  // 调试库优先级排在业务库之后，确保正式方案归属恒归本体库，专属替换方案归 *_Debug_KRS。
  SandboxDebug_KRS: 50,
  Calc_Debug_KRS: 55, Math_Debug_KRS: 55, LogicSyllogism_Debug_KRS: 55,
  Paradigm_Debug_KRS: 55, SubAgent_Debug_KRS: 55, ImGui_Debug_KRS: 55,
  Monitor_Debug_KRS: 55, UiFrame_Debug_KRS: 55, Context_Debug_KRS: 55,
  Filter_Debug_KRS: 55, Assist_Debug_KRS: 55, Workshop_Debug_KRS: 55,
  Service_Debug_KRS: 55, ZeroPolling_Debug_KRS: 55,
  QuestionFlowMaintain_Debug_KRS: 55, Constant_Debug_KRS: 55,
  CategoryService_Debug_KRS: 55,
  KBEntry_Debug_KRS: 55, KBComm_Debug_KRS: 55,
  KBSync_Debug_KRS: 55, KBDepend_Debug_KRS: 55,
  KBLoadFlow_Debug_KRS: 55, KBUnloadFlow_Debug_KRS: 55,
  KBVersion_Debug_KRS: 55, KBPublish_Debug_KRS: 55,
};
function ownerLibRank(dirRel) {
  const name = String(dirRel || '').split('/').pop();
  const r = OWNER_LIB_RANK[name];
  return r == null ? 30 : r;
}

function pickOwner(list) {
  return [...list].sort((a, b) => {
    const pa = a.via === 'archive' ? 0 : 1;
    const pb = b.via === 'archive' ? 0 : 1;
    if (pa !== pb) return pa - pb;
    const ra = ownerLibRank(a.dirRel), rb = ownerLibRank(b.dirRel);
    if (ra !== rb) return ra - rb;
    const da = String(a.dirRel || '');
    const db = String(b.dirRel || '');
    if (da !== db) return da < db ? -1 : 1;
    return (a.baseId || '') < (b.baseId || '') ? -1 : 1;
  })[0];
}

/** stem → 归属（含冲突明细）。冲突 = 同一 stem 在多个库有声明/归档。 */
async function solutionOwnerTable() {
  return asyncTtlCache('solOwners', async () => {
    const hits = await solutionOwnerHits();
    const map = new Map();       // stem -> {baseId, baseName, dirRel, si, via, conflicts}
    const conflicts = new Map(); // stem -> [{baseName, via, si}]
    for (const [stem, list] of hits) {
      const best = pickOwner(list);
      // 冲突 = **跨库**的多重登记。同一个库里出现多个描述单元（历史重复归档）
      // 不是冲突，不能算进来——否则 SolutionBootstrap 会被标成"冲突"却只有
      // 一个库名。
      const others = list.filter((h) => h.baseId !== best.baseId);
      if (others.length) {
        const seen = new Set();
        const uniq = [];
        for (const h of others) {
          if (seen.has(h.baseId)) continue;
          seen.add(h.baseId);
          // 同库里若能同时给出 archive/descriptor，优先展示 archive
          const same = others.filter((x) => x.baseId === h.baseId);
          const pick = same.find((x) => x.via === 'archive') || h;
          uniq.push({
            baseId: pick.baseId, baseName: pick.baseName,
            dirRel: pick.dirRel || '', via: pick.via, si: pick.si,
          });
        }
        conflicts.set(stem, uniq);
      }
      map.set(stem, Object.assign({}, best, {
        conflictCount: 1 + (conflicts.has(stem) ? conflicts.get(stem).length : 0),
      }));
    }
    return { map, conflicts };
  });
}

/** 兼容旧接口：描述单元视角的归属表（已并入 solutionOwnerTable） */
async function solutionOwnerMap() {
  const { map } = await solutionOwnerTable();
  return map;
}

/** 兼容旧接口：档案对象视角的归属表（已并入 solutionOwnerTable） */
async function archiveOwnerMap() {
  const { map } = await solutionOwnerTable();
  return map;
}

/* ===== 知识库依赖判定（两类）=====
 * 判定口径与 tools/kb_depend_audit.py 一致：
 *   intent —— 意向性依赖：本库意向性对象引用的 SI **精确归属**其他库；
 *   script —— 脚本语言依赖：本库已归档方案的 .lan 映射名命中其他库已归档方案名。
 * 两者的数据源不同，时效性也不同，所以分开取：
 *
 *   intent：实时。复用 kbSnapshot() 已缓存的每库对象 `refs`（就是 kbase.objects
 *     的 refs，与 audit 同源），零额外 svc。61 库一次 kbase.objects 约 15s，
 *     而这个快照为了详情视图本来就要建（60s TTL），不必额外付。
 *   script：判定快照。**不能用 ws.sol.list 现算**——实测
 *     `ws.sol.list {context: 内核文档管理知识库}` 单次 >15s 并把 daemon 卡死
 *     （之后 service.ping 超时），全量判定跑不完。快照由
 *     `python tools/kb_depend_audit.py` 产出并已被 kb_depend_verify.py 校验过
 *     与每库 ConnInfo 的布尔槽一致；本地档案扫描（archiveOwnerMap）只认得出
 *     14 个库的档案对象，覆盖太窄，仅作补充。
 */
const KB_DEP_SNAP = { key: '', value: null };
/** 依赖类型白名单：只有两类**判定**。登记声明（`depends`/DependOrder）不是依赖，
 *  不进 kinds、不建边、不计入统计与图例。前端 KB_DEP_COLOR 与之逐字对应。 */
const KB_DEP_KINDS = ['intent', 'script'];

/** 判定快照的候选路径（按顺序取第一个存在的）：
 *  ① `server/data/kb_depend.json` —— 随前端一起发布，打包后也读得到；
 *  ② `tools/_kb_depend_result.json` —— audit 工具产物（仅源码树里有）。
 *  打包只复制 KRS/webapp/scripts，②在包里不存在，所以必须把①入 git。 */
function kbDependSnapshotPaths() {
  return [
    path.join(__dirname, 'data', 'kb_depend.json'),
    path.join(path.dirname(KRS_DIR), 'tools', '_kb_depend_result.json'),
  ];
}

/** 判定快照（按 mtime 缓存）。返回 {items|null, file, at, error}。 */
function readKbDependSnapshot() {
  let file = null, st = null;
  for (const f of kbDependSnapshotPaths()) {
    try { st = fs.statSync(f); file = f; break; } catch { /* 试下一个 */ }
  }
  if (!file) {
    KB_DEP_SNAP.key = '';
    KB_DEP_SNAP.value = { items: null, file: null, at: null, error: 'snapshot-missing' };
    return KB_DEP_SNAP.value;
  }
  const key = file + '@' + st.mtimeMs;
  if (KB_DEP_SNAP.key === key) return KB_DEP_SNAP.value;
  let items = null, error = null;
  try {
    const arr = JSON.parse(fs.readFileSync(file, 'utf8'));
    if (Array.isArray(arr)) items = arr; else error = 'snapshot-not-array';
  } catch (e) { error = 'snapshot-bad-json: ' + e.message; }
  KB_DEP_SNAP.key = key;
  KB_DEP_SNAP.value = { items, file, at: st.mtimeMs, error };
  return KB_DEP_SNAP.value;
}

/** 判定快照 → Map<库id, Map<目标库id, 次数>>（intent / script 各一份）。
 *  快照按库名给结果，这里按 name 解析回登记 id；解析不到记入 unmatched。 */
function snapshotDeps(snap, rows) {
  const byEntry = new Map(rows.map((r) => [String(r.id), r]));
  const byName = new Map(rows.map((r) => [String(r.name || ''), r]));
  const intent = new Map(), script = new Map(), unmatched = [];
  for (const d of ((snap && snap.items) || [])) {
    const r = byEntry.get(String(d.entry)) || byName.get(String(d.lib));
    if (!r) { unmatched.push(d.lib || d.entry); continue; }
    const conv = (obj) => {
      const m = new Map();
      for (const [nm, cnt] of Object.entries(obj || {})) {
        const t = byName.get(String(nm));
        if (t) m.set(String(t.id), cnt);
      }
      return m;
    };
    intent.set(String(r.id), conv(d.intent));
    script.set(String(r.id), conv(d.script));
  }
  return { intent, script, unmatched };
}

const LAN_MAPS = { key: '', map: null };
const LAN_STATES = new Set(['Tractable', 'Untractable', 'TraUntractable', 'Pending', 'Wait']);
const LAN_MAP_RE = /^([A-Z][A-Za-z0-9_]+)$/;

/** 方案源 .lan → 该方案用到的映射名集合（stem 小写为键） */
function sourceLanMaps() {
  const dirs = [path.join(KRS_DIR, 'Data', 'KRS_Solution')];
  try {
    for (const ent of fs.readdirSync(KRS_DIR, { withFileTypes: true })) {
      if (!ent.isDirectory()) continue;
      if (/_Debug_KRS$/i.test(ent.name)) dirs.push(path.join(KRS_DIR, ent.name, 'solutions'));
      else if (ent.name === 'ImGui_KRS') dirs.push(path.join(KRS_DIR, ent.name, 'examples'));
    }
  } catch { /* ignore */ }
  const entries = [];
  let keyParts = [];
  for (const d of dirs) {
    try {
      const st = fs.statSync(d);
      if (!st.isDirectory()) continue;
      const fsList = scanKrs(d).filter((f) => /\.lan$/i.test(f.name));
      keyParts.push(d + '@' + st.mtimeMs + ':' + fsList.length);
      for (const f of fsList) entries.push({ name: f.name, abs: path.join(d, f.rel) });
    } catch { /* skip missing */ }
  }
  if (!entries.length) return new Map();
  const key = keyParts.join('|');
  if (LAN_MAPS.key === key && LAN_MAPS.map) return LAN_MAPS.map;
  const map = new Map();
  for (const f of entries) {
    const stem = path.basename(f.name, path.extname(f.name)).toLowerCase();
    const set = new Set();
    let txt = '';
    try { txt = fs.readFileSync(f.abs, 'utf8'); } catch { /* 读不到当无映射 */ }
    for (const raw of txt.split('\n')) {
      const s = raw.trim();
      if (!s || s === '{' || s === '}' || s === '[' || s === ']' || s === '][' || s.startsWith('(')) continue;
      if (LAN_STATES.has(s)) continue;
      if (LAN_MAP_RE.test(s)) set.add(s);
    }
    if (set.size) map.set(stem, set);
  }
  LAN_MAPS.key = key; LAN_MAPS.map = map;
  return map;
}

/** 从 KRS_Base/65558.txt（内核知识库字典意向性对象 KRIR 记录流）直接解析登记库元数据：{id, name, dir, depends}。
 *  这使冷启动与离线快照生成均能直接从内核登记意向性对象定位每库目录与依赖声明。 */
function registeredKbEntryTable() {
  return ttlCache('regKbEntries', () => {
    const byEntry = new Map();
    const byDir = new Map();
    const byName = new Map();
    const addRec = (rec) => {
      byEntry.set(String(rec.id), rec);
      if (rec.dir && !byDir.has(rec.dir)) byDir.set(rec.dir, rec);
      if (rec.name && !byName.has(rec.name)) byName.set(rec.name, rec);
    };
    addRec({ id: 2, name: '系统内核知识库', dir: 'KRS_Base', depends: [] });
    let buf;
    try { buf = fs.readFileSync(path.join(KRS_DIR, 'KRS_Base', '65558.txt')); } catch { buf = null; }
    if (buf) {
      let stream = null;
      for (const p of parseUnitPairs(buf)) {
        if (decodeSIBytes(p.q) === 65538) { stream = p.m; break; }
      }
      if (stream && stream.length >= 16) {
        const cnt = (stream.readUInt32LE(0) & 0x7fffffff) >>> 0;
        let off = 16;
        for (let i = 0; i < cnt && off + 4 <= stream.length; i++) {
          const sLen = stream.readUInt32LE(off); off += 4;
          if (off + sLen + 4 > stream.length) break;
          const ent = decodeSIBytes(stream.subarray(off, off + sLen)); off += sLen;
          const kLen = stream.readUInt32LE(off); off += 4;
          if (off + kLen > stream.length) break;
          const krir = stream.subarray(off, off + kLen); off += kLen;
          if (krir.length >= 8 && krir.subarray(0, 4).toString('ascii') === 'KRIR') {
            const fcnt = krir.readUInt16LE(6);
            let ko = 8, name = null, dir = null;
            const depends = [];
            for (let f = 0; f < fcnt && ko + 5 <= krir.length; f++) {
              const tag = krir[ko];
              const flen = krir.readUInt32LE(ko + 1);
              ko += 5;
              if (ko + flen > krir.length) break;
              const fbuf = krir.subarray(ko, ko + flen);
              ko += flen;
              if (tag === 1) {
                name = decodeText(fbuf).replace(/\0+$/, '').trim() || null;
              } else if (tag === 2) {
                const fstr = decodeText(fbuf).replace(/\0+$/, '').replace(/\\/g, '/').replace(/\/+$/, '');
                dir = fstr.split('/').pop() || null;
              } else if (tag === 6 && fbuf.length >= 4) {
                const dcnt = fbuf.readUInt32LE(0);
                let doff = 4;
                for (let d = 0; d < dcnt && doff + 4 <= fbuf.length; d++) {
                  const dlen = fbuf.readUInt32LE(doff); doff += 4;
                  if (doff + dlen > fbuf.length) break;
                  const dsi = decodeSIBytes(fbuf.subarray(doff, doff + dlen));
                  doff += dlen;
                  if (dsi && dsi >= 2 && dsi !== ent && !depends.includes(dsi)) depends.push(dsi);
                }
              }
            }
            if (ent && dir) addRec({ id: ent, name: name || dir, dir, depends });
          }
        }
      }
    }
    try {
      const catPath = path.join(KRS_DIR, 'Data', 'KB_Registry', 'kb_catalog.json');
      if (fs.existsSync(catPath)) {
        const catDoc = JSON.parse(fs.readFileSync(catPath, 'utf8'));
        for (const e of (catDoc && Array.isArray(catDoc.entries) ? catDoc.entries : [])) {
          const ent = Number(e && e.anchoring && e.anchoring.anchorUid);
          const dir = String((e && e.kbId) || '').trim();
          if (!Number.isFinite(ent) || ent < 2 || !dir) continue;
          if (byEntry.has(String(ent))) continue;
          const rawDeps = (e && e.dependencies && Array.isArray(e.dependencies.depends)) ? e.dependencies.depends : [];
          const depends = [];
          for (const d of rawDeps) {
            const dsi = Number(d);
            if (Number.isFinite(dsi) && dsi >= 2 && dsi !== ent && !depends.includes(dsi)) depends.push(dsi);
          }
          addRec({ id: ent, name: String(e.name || dir).trim() || dir, dir, depends });
        }
      }
    } catch { /* ignore catalog fallback read errors */ }
    return { byEntry, byDir, byName };
  }, SCAN_TTL_MS);
}

/** 解析 KRS_Base 中连接信息目标映射质性（IntentionalDependencyTargets / ScriptLanguageDependencyTargets）的 SI */
function connInfoTargetQualities() {
  return ttlCache('connTargetQuals', () => {
    let qIntentTargets = null, qScriptTargets = null;
    for (const f of kbaseFiles('KRS_Base').filter((x) => /^\d+\.txt$/i.test(x.name))) {
      const si = Number(path.basename(f.name, '.txt'));
      if (!Number.isFinite(si) || si < 66170) continue;
      let buf;
      try { buf = fs.readFileSync(path.join(KRS_DIR, f.rel)); } catch { continue; }
      for (const p of parseUnitPairs(buf)) {
        const q = decodeSIBytes(p.q);
        if (q === 786463 || q === 65540 || q === 786464) {
          const v = decodeText(p.m).replace(/\0+$/, '').trim();
          if (v === 'IntentionalDependencyTargets' || v === '意向性依赖目标') qIntentTargets = si;
          else if (v === 'ScriptLanguageDependencyTargets' || v === '脚本语言依赖目标') qScriptTargets = si;
        }
      }
    }
    return { qIntentTargets, qScriptTargets };
  }, 60000);
}

/** 解析 KRS_Base 中自身范畴认识（CategoryInfo）的 5 个范畴元质性 SI */
function categoryMetaQualities() {
  return ttlCache('catMetaQuals', () => {
    const out = {
      qDomain: null, qScope: null, qServices: null, qBoundary: null, qVerified: null,
    };
    for (const f of kbaseFiles('KRS_Base').filter((x) => /^\d+\.txt$/i.test(x.name))) {
      const si = Number(path.basename(f.name, '.txt'));
      if (!Number.isFinite(si) || si < 66170) continue;
      let buf;
      try { buf = fs.readFileSync(path.join(KRS_DIR, f.rel)); } catch { continue; }
      for (const p of parseUnitPairs(buf)) {
        const q = decodeSIBytes(p.q);
        if (q === 786463 || q === 65540 || q === 786464) {
          const v = decodeText(p.m).replace(/\0+$/, '').trim();
          if (v === 'CategoryDomain' || v === '范畴域标识') out.qDomain = si;
          else if (v === 'CategoryConceptScope' || v === '范畴概念疆界') out.qScope = si;
          else if (v === 'CategoryProvidedServices' || v === '范畴服务能力') out.qServices = si;
          else if (v === 'CategoryBoundaryPolicy' || v === '范畴界限契约') out.qBoundary = si;
          else if (v === 'CategoryVerifiedFlag' || v === '范畴核定状态') out.qVerified = si;
        }
      }
    }
    return out;
  }, 60000);
}

/** 直接从各知识库的「连接信息」（ConnInfo）意向性对象与全库对象引用中提取两类依赖数据。
 *  优先读取内存语义快照（SEM.snap），未就绪时直接读取各库 merged.txt/<SI>.txt 意向性对象，
 *  确保前端拿到的数据真实源自每个知识库的依赖关系意向性对象。 */
async function readIntentionalityDependObjects(rows) {
  const reg = registeredKbEntryTable();
  const { qIntentTargets, qScriptTargets } = connInfoTargetQualities();
  let semSnap = null;
  try { semSnap = require('./semantic-snapshot').snap(); } catch { semSnap = null; }

  const validIds = new Set(rows.map((r) => String(r.id)));
  const idByName = new Map(rows.map((r) => [String(r.name || ''), String(r.id)]));
  const dirOfRow = (r) => {
    if (r.dir) return String(r.dir);
    const hit = reg.byEntry.get(String(r.id)) || reg.byName.get(String(r.name || ''));
    return hit ? hit.dir : null;
  };

  // 读取每库磁盘意向性对象（用于读取 ConnInfo + 从各库跨库符号表与序偶直接还原精确跨库引用）
  const objsById = new Map();
  const dirById = new Map();
  const idByUid = new Map();
  const { uidToDir, dirToUid } = loadCatalogUidMapsSync();
  for (const r of rows) {
    const id = String(r.id);
    const d = dirOfRow(r) || (Number(r.id) === 2 || Number(r.id) === KRS_BASE_UID ? 'KRS_Base' : null);
    if (d) {
      dirById.set(id, d);
      const uid = dirToUid.get(d) || (d === 'KRS_Base' ? KRS_BASE_UID : Number(r.id));
      if (Number.isFinite(uid)) idByUid.set(uid, id);
    }
    if (Number.isFinite(Number(r.id))) idByUid.set(Number(r.id), id);
  }
  if (!idByUid.has(KRS_BASE_UID) && validIds.has('2')) idByUid.set(KRS_BASE_UID, '2');

  await Promise.all(rows.map(async (r) => {
    const dir = dirById.get(String(r.id));
    if (!dir) return;
    try { objsById.set(String(r.id), await unitObjects(dir)); } catch { /* ignore */ }
  }));

  const metaById = new Map();
  for (const [id, list] of objsById) {
    const d = dirById.get(id) || '';
    const bySi = new Map();
    for (const o of list) if (o && o.si != null) bySi.set(o.si, o);
    const symTab = d === 'KRS_Base'
      ? { symTabSi: null, symToTarget: new Map(), targetToSym: new Map() }
      : parseSymTabFromBySi(bySi, uidToDir);
    metaById.set(id, { dir: d, bySi, symTab });
  }

  const connIntent = new Map();   // id -> Map<toId, count>
  const connScript = new Map();   // id -> Map<toId, count>
  const connFlags = new Map();    // id -> {si, hasIntent, hasScript, hasTargetSlots}
  let connCount = 0;

  const parseTargetJson = (txt) => {
    const m = new Map();
    if (!txt) return m;
    try {
      const obj = JSON.parse(txt);
      if (obj && typeof obj === 'object') {
        for (const [k, v] of Object.entries(obj)) {
          const n = Number(v);
          if (!Number.isFinite(n) || n <= 0) continue;
          const tid = validIds.has(String(k))
            ? String(k)
            : (idByUid.get(Number(k)) || idByName.get(String(k)) || null);
          if (tid) m.set(tid, n);
        }
      }
    } catch { /* ignore malformed */ }
    return m;
  };

  for (const r of rows) {
    const id = String(r.id);
    const meta = metaById.get(id);
    const t2s = (meta && meta.symTab) ? meta.symTab.targetToSym : new Map();
    const matchQ = (rawQ, targetUid, targetSi, legacyQ) => {
      if (legacyQ != null && rawQ === legacyQ) return true;
      if (meta && meta.dir === 'KRS_Base' && targetUid === KRS_BASE_UID && rawQ === targetSi) return true;
      const sym = t2s.get(`${targetUid}:${targetSi}`);
      return sym != null && rawQ === sym;
    };
    let foundConn = null;

    // ① 优先从运行时语义快照读取 ConnInfo 对象
    if (semSnap && semSnap.objects) {
      for (const rec of Object.values(semSnap.objects)) {
        if (String(rec.entry) !== id) continue;
        if (rec.name === 'ConnInfo' || rec.name === '连接信息' || rec.stableId === 'ConnInfo') {
          let hi = false, hs = false, itTxt = '', stTxt = '';
          for (const p of (rec.pairs || [])) {
            const mv = p.m || {};
            const isQ = (uid, tsi, leg) =>
              (Number(p.qKrs) === uid && Number(p.qTarget) === tsi) || matchQ(p.q, uid, tsi, leg);
            if (isQ(KRS_BASE_UID, 66170, 66170)) {
              if (mv.t === 'bool') hi = !!mv.v;
              else if (mv.t === 'bytes' && mv.v) { const b = Buffer.from(String(mv.v), 'base64'); hi = b.length >= 1 && b[0] !== 0; }
              else hi = !!mv.v;
            } else if (isQ(KRS_BASE_UID, 66171, 66171)) {
              if (mv.t === 'bool') hs = !!mv.v;
              else if (mv.t === 'bytes' && mv.v) { const b = Buffer.from(String(mv.v), 'base64'); hs = b.length >= 1 && b[0] !== 0; }
              else hs = !!mv.v;
            } else if (qIntentTargets && isQ(KRS_BASE_UID, qIntentTargets, qIntentTargets)) {
              itTxt = mv.t === 'bytes' ? Buffer.from(String(mv.v || ''), 'base64').toString('utf8').replace(/\0+$/, '') : String(mv.v || '');
            } else if (qScriptTargets && isQ(KRS_BASE_UID, qScriptTargets, qScriptTargets)) {
              stTxt = mv.t === 'bytes' ? Buffer.from(String(mv.v || ''), 'base64').toString('utf8').replace(/\0+$/, '') : String(mv.v || '');
            }
          }
          foundConn = { si: rec.si, hi, hs, itMap: parseTargetJson(itTxt), stMap: parseTargetJson(stTxt), hasSlots: !!(itTxt || stTxt) };
          break;
        }
      }
    }

    // ② 语义快照未就绪时直接从本库磁盘意向性对象（merged.txt / <SI>.txt）解析 ConnInfo
    if (!foundConn) {
      for (const o of (objsById.get(id) || [])) {
        let isConn = false;
        for (const p of o.pairs) {
          const q = decodeSIBytes(p.q);
          if (q !== null && (
            (meta && meta.dir === 'KRS_Base' ? (q & 0xffff) === 4 : q === 4) ||
            matchQ(q, EPI_CONCEPTS_UID, 31, 786463) ||
            matchQ(q, EPI_CONCEPTS_UID, 32, 786464)
          )) {
            const t = decodeText(p.m).replace(/\0+$/, '').trim();
            if (t === 'ConnInfo' || t === '连接信息') { isConn = true; break; }
          }
        }
        if (!isConn) continue;
        let hi = false, hs = false, itTxt = '', stTxt = '';
        for (const p of o.pairs) {
          const q = decodeSIBytes(p.q);
          if (matchQ(q, KRS_BASE_UID, 66170, 66170)) hi = p.m.length >= 1 && p.m[0] !== 0;
          else if (matchQ(q, KRS_BASE_UID, 66171, 66171)) hs = p.m.length >= 1 && p.m[0] !== 0;
          else if (qIntentTargets && matchQ(q, KRS_BASE_UID, qIntentTargets, qIntentTargets)) itTxt = decodeText(p.m).replace(/\0+$/, '').trim();
          else if (qScriptTargets && matchQ(q, KRS_BASE_UID, qScriptTargets, qScriptTargets)) stTxt = decodeText(p.m).replace(/\0+$/, '').trim();
        }
        foundConn = { si: o.si, hi, hs, itMap: parseTargetJson(itTxt), stMap: parseTargetJson(stTxt), hasSlots: !!(itTxt || stTxt) };
        break;
      }
    }

    if (foundConn) {
      connCount++;
      connFlags.set(id, {
        si: foundConn.si,
        hasIntent: foundConn.hi,
        hasScript: foundConn.hs,
        hasTargetSlots: foundConn.hasSlots,
      });
      connIntent.set(id, foundConn.hi ? foundConn.itMap : new Map());
      connScript.set(id, foundConn.hs ? foundConn.stMap : new Map());
    }
  }

  // ③ 磁盘对象级跨库 SI 引用直算（基于每库对象 4 槽 0x8100 跨库符号表还原精确跨库质性/质料引用，零 SI 段碰撞）
  const diskIntent = new Map();
  for (const r of rows) {
    const id = String(r.id);
    const meta = metaById.get(id);
    const ih = new Map();
    if (meta && meta.dir !== 'KRS_Base' && meta.symTab && meta.symTab.symToTarget.size > 0) {
      const symMap = meta.symTab.symToTarget;
      const symTabSi = meta.symTab.symTabSi;
      for (const o of (objsById.get(id) || [])) {
        if (o.si === symTabSi) continue;
        const hitTargets = new Set();
        for (const p of o.pairs) {
          const qsi = decodeSIBytes(p.q);
          if (qsi != null && symMap.has(qsi)) {
            const qt = symMap.get(qsi);
            const tid = idByUid.get(qt.targetUid);
            if (tid && tid !== id) hitTargets.add(`${tid}:${qt.targetSi}`);
          }
          const det = detectScopedMaterialSi(qsi, p.m, o.si, meta);
          if (det && det.kind === 'xref' && det.target) {
            const tid = idByUid.get(det.target.targetUid);
            if (tid && tid !== id) hitTargets.add(`${tid}:${det.target.targetSi}`);
          }
        }
        for (const tk of hitTargets) {
          const tid = tk.split(':')[0];
          ih.set(tid, (ih.get(tid) || 0) + 1);
        }
      }
    }
    diskIntent.set(id, ih);
  }

  return { connCount, connFlags, connIntent, connScript, diskIntent };
}

/** 意向性依赖（实时）：结合 KB_SNAP 每库对象 refs 与该库跨库符号表（0x8100）做精确跨库引用归属。
 *  KB_SNAP 未就绪返回 null（调用方回退 ConnInfo / 磁盘意向性对象直算）。 */
async function computeIntentDeps(rows) {
  const snap = KB_SNAP.snap;
  if (!snap || !snap.bases || !snap.bases.length) return null;
  const idxVal = await ensureDiskSiIndex().catch(() => null);
  const { dirToUid } = loadCatalogUidMapsSync();
  const idByUid = new Map();
  const dirById = new Map();
  for (const r of rows) {
    const id = String(r.id);
    if (r.dir) {
      dirById.set(id, String(r.dir));
      const uid = dirToUid.get(String(r.dir));
      if (uid != null) idByUid.set(uid, id);
    }
    if (Number.isFinite(Number(r.id))) idByUid.set(Number(r.id), id);
  }
  if (!idByUid.has(KRS_BASE_UID)) {
    const kRow = rows.find((r) => Number(r.id) === 2 || r.dir === 'KRS_Base');
    if (kRow) idByUid.set(KRS_BASE_UID, String(kRow.id));
  }

  const entriesById = new Map();
  for (const { row, entries } of snap.bases) {
    const id = String(row.id);
    entriesById.set(id, entries);
    if (row.dir && !dirById.has(id)) dirById.set(id, String(row.dir));
  }

  const out = new Map();
  for (const r of rows) {
    const id = String(r.id);
    const dir = dirById.get(id) || (Number(r.id) === 2 ? 'KRS_Base' : null);
    const meta = (idxVal && idxVal.perDirMeta && dir) ? idxVal.perDirMeta.get(dir) : null;
    const symMap = (meta && meta.symTab) ? meta.symTab.symToTarget : null;
    const ih = new Map();
    for (const e of (entriesById.get(id) || [])) {
      if (meta && meta.symTab && e.si === meta.symTab.symTabSi) continue;
      for (const ref of (e.refs || [])) {
        const rsi = Number(ref);
        if (!Number.isFinite(rsi)) continue;
        if (symMap && symMap.has(rsi)) {
          const xt = symMap.get(rsi);
          const tid = idByUid.get(xt.targetUid);
          if (tid && tid !== id) ih.set(tid, (ih.get(tid) || 0) + 1);
        } else if (rsi >= 0x10000) {
          const tid = idByUid.get(KRS_BASE_UID);
          if (tid && tid !== id) ih.set(tid, (ih.get(tid) || 0) + 1);
        }
      }
      // 同步统计本对象跨库质性引用（仅靠 refs 只含质料引用，跨库质性引用同样构成意向性依赖）
      if (meta && meta.bySi && symMap && meta.bySi.has(e.si)) {
        const diskObj = meta.bySi.get(e.si);
        const seenQ = new Set();
        for (const p of (diskObj.pairs || [])) {
          const qsi = decodeSIBytes(p.q);
          if (qsi != null && symMap.has(qsi) && !seenQ.has(qsi)) {
            seenQ.add(qsi);
            const xt = symMap.get(qsi);
            const tid = idByUid.get(xt.targetUid);
            if (tid && tid !== id) ih.set(tid, (ih.get(tid) || 0) + 1);
          }
        }
      }
    }
    out.set(id, ih);
  }
  return out;
}

/** 脚本语言依赖（本地权威归属扫描）：solutionOwnerTable + 源 .lan 映射（不依赖 KB_SNAP 就绪） */
async function computeScriptDepsLocal(rows) {
  const out = new Map();
  let ownerMap;
  try { ownerMap = await archiveOwnerMap(); } catch { return out; }
  const reg = registeredKbEntryTable();
  const snap = KB_SNAP.snap;
  const dirById = new Map();
  if (snap && snap.bases) {
    for (const { row } of snap.bases) if (row.dir) dirById.set(String(row.id), String(row.dir));
  }
  for (const r of rows) {
    const id = String(r.id);
    if (r.dir) dirById.set(id, String(r.dir));
    else {
      const hit = reg.byEntry.get(id) || reg.byName.get(String(r.name || ''));
      if (hit && hit.dir) dirById.set(id, hit.dir);
    }
  }
  const idByDir = new Map();
  for (const [id, dir] of dirById) if (!idByDir.has(dir)) idByDir.set(dir, id);

  const prov = new Map();             // stem -> 库目录名（唯一权威归属）
  const libStems = new Map();         // 库目录名 -> [stem]
  for (const [stem, hit] of ownerMap) {
    const dir = String(hit.dirRel || hit.baseName || '').split('/').pop();
    if (!dir) continue;
    prov.set(stem, dir);
    if (!libStems.has(dir)) libStems.set(dir, []);
    libStems.get(dir).push(stem);
  }
  const lanMaps = sourceLanMaps();
  for (const r of rows) {
    const id = String(r.id);
    const dir = dirById.get(id) || '';
    const sh = new Map();
    for (const stem of (libStems.get(dir) || [])) {
      for (const mp of (lanMaps.get(stem) || [])) {
        const pdir = prov.get(mp.toLowerCase());
        if (!pdir || pdir === dir) continue;
        const pid = idByDir.get(pdir);
        if (pid != null) sh.set(pid, (sh.get(pid) || 0) + 1);
      }
    }
    out.set(id, sh);
  }
  return out;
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
    const topDir = String(base.dirRel || '').split('/')[0];
    const idxVal = DISK_SI_INDEX.value;
    const selfMeta = (idxVal && idxVal.perDirMeta && topDir) ? idxVal.perDirMeta.get(topDir) : null;
    const manualDescs = (selfMeta && selfMeta.manualDescs) || readManualDescs(base.dirRel);
    const rawBySi = new Map();
    const objFiles = files.filter((f) => /^\d+\.txt$/i.test(f.name) || f.name === 'merged.txt');
    for (const f of objFiles) {
      let buf = null;
      try { buf = fs.readFileSync(abs(f.rel)); } catch { continue; }
      for (const o of parseObjectFile(f.name, buf)) {
        const si = o.si;
        if (si == null || !Number.isFinite(si) || rawBySi.has(si)) continue;
        rawBySi.set(si, { si, name: pairsShowName(o.pairs), pairs: o.pairs, file: f });
      }
    }
    const { uidToDir } = loadCatalogUidMapsSync();
    const symTab = (selfMeta && selfMeta.symTab)
      ? selfMeta.symTab
      : (topDir === 'KRS_Base' ? { symTabSi: null, symToTarget: new Map(), targetToSym: new Map() } : parseSymTabFromBySi(rawBySi, uidToDir));
    const localMeta = { dir: topDir, bySi: rawBySi, symTab };
    const resolveNameScoped = (siNum) => {
      if (siNum == null) return null;
      if (symTab.symToTarget.has(siNum)) {
        const xt = symTab.symToTarget.get(siNum);
        const tMeta = (idxVal && idxVal.perDirMeta && xt.targetDir) ? idxVal.perDirMeta.get(xt.targetDir) : null;
        const tObj = tMeta ? tMeta.bySi.get(xt.targetSi) : null;
        const tName = (tObj && tObj.name)
          || (xt.targetUid === KRS_BASE_UID && KNOWN_SUPER_INDEX[xt.targetSi] && KNOWN_SUPER_INDEX[xt.targetSi].label)
          || null;
        const tLabel = `${xt.targetDir || xt.targetUid}#${xt.targetSi}`;
        return tName ? `${tName} (${tLabel})` : tLabel;
      }
      if (rawBySi.has(siNum) && rawBySi.get(siNum).name) return rawBySi.get(siNum).name;
      if (siNum >= 0x10000) {
        return (idxVal && idxVal.names.get(siNum)) || (KNOWN_SUPER_INDEX[siNum] && KNOWN_SUPER_INDEX[siNum].label) || null;
      }
      return null;
    };
    const bySi = new Map();
    for (const [si, item] of rawBySi) {
      const f = item.file;
      const known = topDir === 'KRS_Base' ? KNOWN_SUPER_INDEX[si] : null;
      const name = item.name || (known && known.label) || null;
      const desc = manualDescs.get(si) || null;
      const refs = new Set();
      const pairs = item.pairs.map((p) => {
        const qsi = decodeSIBytes(p.q);
        const det = detectScopedMaterialSi(qsi, p.m, si, localMeta);
        let m;
        if (det) {
          m = { type: 'si', si: det.si, name: resolveNameScoped(det.si) };
          if (det.kind === 'xref' && det.target) {
            m.refKrs = det.target.targetUid;
            m.refDir = det.target.targetDir;
            m.refSi = det.target.targetSi;
          }
          refs.add(String(det.si));
        } else {
          m = decodeMaterial(p.m, () => null);
          if (m.type === 'si') {
            // 非本库合法 SI 的短字节还原为文本或 raw
            const b = p.m;
            const txt = [...b].every((x) => x === 0 || x >= 0x20) ? decodeText(b).replace(/\0+$/, '').trim() : '';
            m = txt ? { type: 'text', text: txt } : {
              type: 'raw', size: b.length,
              hex: (b.length <= 48 ? b : b.subarray(0, 48)).toString('hex') + (b.length > 48 ? '…' : ''),
            };
          }
        }
        return {
          qHex: p.q.toString('hex'),
          qSI: qsi,
          qName: resolveNameScoped(qsi),
          m,
        };
      });
      bySi.set(si, {
        id: String(si), si,
        kind: known ? 'known' : 'unit',
        name,
        desc,
        label: `${si} · ${name || desc || '未命名对象'}`,
        sub: `${item.pairs.length} 意向性序偶`,
        path: f.rel, size: f.name === 'merged.txt' ? 0 : f.size, modified: f.mtime,
        pairs,
        refs: [...refs],
      });
    }
    return [...bySi.values()].sort((a, b) => a.si - b.si);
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
  /** 该库「合并存储」里承载的对象 SI 集合（merged.txt 记录级）。
 *  用来区分"散文件副本"（可以直接移走）与"合并存储副本"
 *  （删它要重建库的 merged，属高风险操作，建议只靠裁决忽略）。 */
function mergedObjectSis(dirRel) {
  return ttlCache('mergedSis:' + dirRel, () => {
    const out = new Set();
    if (!dirRel) return out;
    let buf;
    try { buf = fs.readFileSync(path.join(KRS_DIR, dirRel, 'merged.txt')); } catch { return out; }
    for (const o of parseObjectFile('merged.txt', buf)) {
      if (o.si != null) out.add(o.si);
    }
    return out;
  }, 60000);
}

const adapter = {
  mode: MODE === 'kernel' ? 'kernel' : (serviceExchange ? 'service' : 'mock'),

  /** 通用服务调用：service 模式下直接走交换目录协议 */
  async serviceCall(op, params, opts) {
    if (!serviceExchange) {
      const e = new Error('service 模式未启用：set KERNEL_MODE=service 或 SERVICE_EXCHANGE_DIR');
      e.code = 503; throw e;
    }
    // kbase.list 降频：内核侧每次调用净增约 4535 个堆对象（见
    // Doc/项目资料/kbase.list内存净增问题记录.md）。这里按 TTL 复用结果，
    // 并以写操作主动失效来避免过期数据。
    if (op === 'kbase.list') {
      return callKbaseList(params || {}, 8000);
    }
    // kbase.object 的 bytes 质料须零损失：raw 模式取回 Buffer 再转 base64
    const callOpts = Object.assign({}, opts || {}, op === 'kbase.object' ? { raw: true } : {});
    const r = await serviceExchange.call(op, params || {}, callOpts);
    if (r && op === 'kbase.object' && r.payload) {
      r.payload = require('./service-exchange').kbaseObjectToWire(r.payload);
    }
    // 写操作成功后失效：kbase.list 降频缓存、全库快照与异步图缓存都要按范围重建
    if (r && r.ok && kbaseMutating(op)) {
      KB_MUTATED_SINCE_BOOT = true;
      if (/^(ws\.(commit|snapshot\.restore|sol\.archive|sol\.pack|kb\.create)|assist\.kb\.|kbase\.(merge|unreg))/.test(op)) {
        adapter.invalidate();
      } else {
        _cache.clear();
        _asyncCache.delete('kbDependGraph');
        _asyncCache.delete('kbCategories');
        _asyncCache.delete('kbLifecycleCatalog');
        DISK_SI_DIR_CACHE.clear();
        invalidateKbaseList();
        invalidateKbSnap();
        try { require('./semantic-snapshot').markDirty(); } catch { }
      }
    }
    return r;
  },

  async getStatus() {
    if (adapter.mode === 'kernel') return kernelCall('/api/v1/status');
    if (adapter.mode === 'service') {
      // ping 有 5~15s 间歇延迟：超时只降级为 kernelAlive=false，
      // 不让整个 /status 失败（否则仪表盘报加载失败+误标断连，
      // 而 inspect 等其他 op 明明在工作）。
      // 内核初始化（~15-40s）期间 daemon 进程已活但不认领请求，
      // 此时 ping 必然打满超时——压到 4s 并借进程存活区分
      // 「初始化中/忙」与「真离线」，首屏不再干等 12s。
      let kernelAlive = false, kernelReply = null;
      try {
        const r = await serviceExchange.call('service.ping', {}, { timeoutMs: 4000 });
        kernelAlive = !!r.ok;
        kernelReply = r.payload;
      } catch (e) {
        kernelReply = String((e && e.message) || e);
        if (!kernelAlive && serviceExchange.main.daemonRunning()) {
          kernelReply = 'daemon 存活但未应答（内核初始化中或忙）：' + kernelReply;
        }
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
    await ensureKrsScan();
    return listTxtUnits().slice(0, Math.max(1, Math.min(limit, 500)));
  },

  async getSuperIndex(id) {
    if (adapter.mode === 'kernel') return kernelCall(`/api/v1/superindex/${id}`);
    await ensureKrsScan();
    const hit = listTxtUnits().find((x) => x.superIndex === id);
    if (!hit) { const e = new Error(`super index ${id} 不存在`); e.code = 404; throw e; }
    const out = { ...hit };
    // 尝试读取文件：解析意向性序偶 + 显示名，并保留文件头十六进制作为序列化证据
    try {
      const buf = fs.readFileSync(path.join(KRS_DIR, out.path));
      const names = unitNameMap();
      const nameOf = (si) => names.get(si) || (KNOWN_SUPER_INDEX[si] && KNOWN_SUPER_INDEX[si].label) || null;
      if (path.basename(out.path) === 'merged.txt') {
        const rec = parseObjectFile('merged.txt', buf).find((o) => o.si === id);
        if (rec) {
          out.name = pairsShowName(rec.pairs) || null;
          out.pairs = rec.pairs.map((p, idx) => {
            const qsi = decodeSIBytes(p.q);
            return {
              index: idx,
              qSI: qsi,
              qName: qsi !== null ? nameOf(qsi) || null : null,
              m: decodeMaterial(p.m, nameOf),
            };
          });
        }
      } else {
        out.name = unitShowName(buf) || null;
        out.pairs = parseUnitDetail(buf, nameOf);
      }
      out.headerHex = buf.subarray(0, 32).toString('hex').replace(/(..)/g, '$1 ').trim();
      out.headerAscii = buf.subarray(0, 32).toString('latin1').replace(/[^\x20-\x7e]/g, '.');
    } catch { /* 只读失败不影响元数据展示 */ }
    return out;
  },

/** 归属审阅：逐个方案给出「在哪些库被声明/归档」与「最终裁决 + 冲突」。
   *  用于发现三类问题：① 脚本存在但没有任何库登记（无归属）；
   *  ② 同一方案在多个库都有档案（冲突）；③ 归属表里指向已不存在的脚本。 */
  async auditSolutionOwners() {
    await ensureKrsScan();
    const { map, conflicts } = await solutionOwnerTable();
    const hits = await solutionOwnerHits();
    const dir = path.join(KRS_DIR, 'Data', 'KRS_Solution');
    const stdDiskStems = new Set(
      scanKrs(dir).filter((f) => /\.(lan|pi)$/i.test(f.name))
        .map((f) => f.name.replace(/\.(lan|pi)$/i, '').toLowerCase())
    );
    const libDiskStems = new Set();
    for (const b of buildKnowledgeBases()) {
      if (!b.dirRel) continue;
      for (const rel of [b.dirRel, b.dirRel + '/examples', b.dirRel + '/solutions']) {
        const d2 = path.join(KRS_DIR, rel);
        try {
          if (!fs.statSync(d2).isDirectory()) continue;
          for (const f of scanKrs(d2)) {
            if (/\.(lan|pi)$/i.test(f.name)) {
              libDiskStems.add(f.name.replace(/\.(lan|pi)$/i, '').toLowerCase());
            }
          }
        } catch { /* ignore */ }
      }
    }
    const diskStems = new Set([...stdDiskStems, ...[...libDiskStems].filter((s) => map.has(s))]);
    const withMerged = (list) => (list || []).map((c) => Object.assign({}, c, {
      inMerged: mergedObjectSis(c.dirRel).has(c.si),
    }));
    const rows = [...hits.keys()].sort().map((stem) => ({
      stem,
      onDisk: diskStems.has(stem),
      owner: map.get(stem) || null,
      hits: hits.get(stem) || [],
      conflicts: withMerged(conflicts.get(stem)),
    }));
    const missing = [...diskStems].filter((s) => !map.has(s)).sort();
    const orphanOwners = [...map.keys()].filter((s) => !diskStems.has(s)).sort();
    const conflictRows = rows.filter((r) => r.conflicts.length > 0);
    return {
      total: diskStems.size,
      owned: diskStems.size - missing.length,
      missing,
      conflictCount: conflictRows.length,
      conflicts: conflictRows,
      orphanOwners,
      rows,
    };
  },

  async listSolutions() {
    if (adapter.mode === 'kernel') return kernelCall('/api/v1/solutions');
    // 首屏的等待上限：全新解包首次要读 6000 个文件（冷文件系统 + 杀毒实时扫描，
    // 实测 60-80s）。这段时间不该让方案页空转，更不该让探活陪着一起等。
    // 超时就先给「不带归属」的清单，归属列在缓存建好后自然补上。
    const scanned = await Promise.race([
      ensureKrsScan(),
      new Promise((r) => setTimeout(() => r(null), SOLS_SCAN_WAIT_MS).unref()),
    ]);
    if (!scanned) {
      // 目录树还没就绪：只出缓存里已有的标准归档目录条目（零 IO）
      return listSolutionsFromStandardDirOnly();
    }
    if (!scanned.length) return [];
    let ownerDegraded = false;
    const rows = await asyncTtlCache('solutions', async () => {
      // 归属图要读遍各库全部 .txt（UiFrame_KRS 一个库 2363 个对象文件），
      // 冷启动首次 40s+。**没建好就不发起**：`Promise.race` 兜不住——定时器
      // 在完成回调洪水里同样被延迟（实测 8s 上限被拖到 90s）。首屏先出
      // 「归属待定」清单，表由 ownerMapsWarm() 在后台建，建好后立即让本缓存
      // 失效（见 ownerMapsWarm），下一次请求就带归属——不会空十分钟。
      //
      // 归属裁决只走一张表（solutionOwnerTable）：一次遍历、archive 优先、
      // 同级按库目录字典序 —— 与扫描顺序无关，重复请求结果恒等。
      let ownerMap = null;
      let ownerConflicts = null;
      if (_asyncCache.has('solOwners')) {
        ({ map: ownerMap, conflicts: ownerConflicts } = await solutionOwnerTable());
      } else {
        // _unitObjectsUncachedAsync 已跳过 merged.txt 覆盖的散文件，全量归属表仅需 ~150ms：
        // 直接带 5s 上限等待一次，使冷启动首次请求即可完整收录全部 *_Debug_KRS 调试解决方案。
        const resolved = await Promise.race([
          solutionOwnerTable().catch(() => null),
          new Promise((r) => setTimeout(() => r(null), 5000).unref()),
        ]);
        if (resolved) {
          ownerMap = resolved.map;
          ownerConflicts = resolved.conflicts;
        } else {
          ownerDegraded = true;
          ownerMapsWarm();
        }
      }
      const out = [];
      // 扫描范围 = 标准归档目录（历史行为，整目录收）＋ 各库自己的目录
      // （其中只收**已归档/已登记**的方案）。
      //
      // 为什么需要后一半：部分库把方案脚本放在自己目录下，实例是
      // KRS/ImGui_KRS/examples/ 的 8 份 ImGui 控件示例——它们已被
      // ws.sol.archive 归档进 ImGuiCore_KRS（hasLan=1/hasPi=1），是真正的
      // 解决方案；只扫 KRS/Data/KRS_Solution 会把它们漏掉。
      //
      // 为什么要用「已归档」当判据：早前递归全 KRS 会把未被任何库收录的
      // 野生 .lan/.pi 也算成方案（实测多 12 份），所以对非标准目录额外
      // 要求该 stem 在 archiveOwnerMap / solutionOwnerMap 里有记录。
      const SOLUTION_DIR = path.join(KRS_DIR, 'Data', 'KRS_Solution');
      const hasSolDir = (() => {
        try { return fs.statSync(SOLUTION_DIR).isDirectory(); } catch { return false; }
      })();
      const candidates = [];
      if (hasSolDir) {
        for (const f of scanKrs(SOLUTION_DIR)) {
          if (/\.(lan|pi)$/i.test(f.name)) {
            candidates.push({
              f, inStd: true, abs: path.join(SOLUTION_DIR, f.rel),
              dirTag: f.rel.includes('/') ? f.rel.slice(0, f.rel.lastIndexOf('/')) : '.',
              krsRel: 'Data/KRS_Solution/' + f.rel,
            });
          }
        }
      }
      // 各库目录本身、以及它们的 examples 子目录。
      // 关键：脚本目录会自成一组（实例 ImGui_KRS/examples 的 kind 是 files、
      // 不是 units），所以这里**不能按 kind==='units' 过滤**，否则取不到。
      const libDirs = new Set();
      for (const b of buildKnowledgeBases()) {
        if (!b.dirRel) continue;
        libDirs.add(b.dirRel);
        libDirs.add(b.dirRel + '/examples');
        libDirs.add(b.dirRel + '/solutions');
      }
      for (const rel of libDirs) {
        const dir = path.join(KRS_DIR, rel);
        try {
          if (!fs.statSync(dir).isDirectory()) continue;
        } catch { continue; }
        for (const f of scanKrs(dir)) {
          if (!/\.(lan|pi)$/i.test(f.name)) continue;
          candidates.push({
            f, inStd: false, abs: path.join(dir, f.rel),
            dirTag: rel,
            krsRel: rel + '/' + f.rel,
          });
        }
      }
      const emitted = new Set();
      // 源码读盘同样走异步：每份 .lan 都要 open，同步读会把事件循环按在盘上
      const picked = [];
      for (const c of candidates) {
        const stemKey = c.f.name.replace(/\.(lan|pi)$/i, '').toLowerCase();
        const base = ownerMap ? (ownerMap.get(stemKey) || null) : null;
        // 非标准目录：只收已归档/已登记的方案（野生脚本不算方案）
        if (!c.inStd && !base) continue;
        const dedupKey = c.f.name.toLowerCase();
        if (emitted.has(dedupKey)) continue;
        emitted.add(dedupKey);
        // 登记绝对路径：全部方案视图要自己读源码（见 _solAbs 注释）
        const reg = _solAbs.get(stemKey) || {};
        if (/\.lan$/i.test(c.f.name)) reg.lan = c.abs; else reg.pi = c.abs;
        _solAbs.set(stemKey, reg);
        picked.push(Object.assign({ base, stemKey }, c));
      }
      // 源码读盘并发（原来逐个 await，冷启动 306 份 × 20ms 串成 6s）
      let pickIdx = 0;
      // 源码预热：与归属图同一批后台任务，错开首屏
      warmSourcesAtomically(picked);
      const readWorker = async () => {
        while (pickIdx < picked.length) {
          const { f, abs, dirTag, krsRel, base, stemKey } = picked[pickIdx++];
          const st = await statOne(abs);
          const item = {
            file: f.name,
            dir: dirTag,
            krsRel,
            size: st.size,
            modified: st.mtime,
          };
          if (/\.lan$/i.test(f.name)) item.language = '解决方案语言（Solution Language）';
          if (/\.pi$/i.test(f.name)) item.language = '解决方案参数（Parameter Info）';
          // 列表载荷始终保持轻量，不内联 1088 份完整源码（单份源码走 /solutions/source 内存直出）
          item.source = null;
          item.base = base;
          item.ownerState = ownerMap ? 'ok' : 'pending';
          if (base && ownerConflicts && ownerConflicts.has(stemKey)) {
            item.ownerConflicts = ownerConflicts.get(stemKey);
          }
          out.push(item);
        }
      };
      await Promise.all(Array.from({ length: Math.min(24, picked.length || 1) }, readWorker));
      out.sort((a, b) => (a.dir + a.file).localeCompare(b.dir + b.file, 'zh'));
      return out;
    });
    if (ownerDegraded) _asyncCache.delete('solutions');
    return rows;
  },

  /** 单解决方案 .lan + .pi 合并极速读取（一次往返，优先命中内存 _srcCache） */
  async getSolutionSource(stemName) {
    const clean = String(stemName || '').trim().replace(/\.(lan|pi)$/i, '');
    if (!clean) { const e = new Error('缺少解决方案名 stem'); e.code = 400; throw e; }
    const low = clean.toLowerCase();
    if (!_solAbs.has(low)) {
      await adapter.listSolutions();
    }
    const reg = _solAbs.get(low) || {};
    const fsp = fs.promises;
    const readCached = async (abs) => {
      if (!abs) return null;
      if (_srcCache.has(abs)) return _srcCache.get(abs);
      try {
        const txt = await fsp.readFile(abs, 'utf8');
        _srcCache.set(abs, txt);
        return txt;
      } catch {
        return null;
      }
    };
    const [lan, pi] = await Promise.all([readCached(reg.lan), readCached(reg.pi)]);
    return {
      stem: clean,
      lan,
      pi,
      hasLan: lan != null,
      hasPi: pi != null,
    };
  },

  /**
   * 全部解决方案视图演示数据：每方案一份问答流图 + 启发性父节点替换关系。
   *  - parentSigs：图1（graphs[0]）节点的签名集；空数组 = 图1为空（顶层方案）。
   *  - 签名 = 映射名|域结构|值域结构——跳过参数名，只比对参数树结构：
   *    裸参数名→'*'；'(a b c)'→'(N)'按顶层元素计数；
   *    'EmptyElement'与'SuperIndex <n>'为字面量/引用键，保留原值。
   *  - edges：父方案实现图中 **Pending/Untractable 挂起占位节点**（启发性
   *    父任务槽）结构签名命中子方案图1签名 → from→to 一条有向边；
   *    同一 (from,to) 只出一条，nodes 记录全部命中节点名。
   *    （占位状态域限 Pending/Untractable 是防塌缩误连：裸名归一后
   *    CopyElement|*|* 之类 TraUntractable 工作节点不会误入匹配。）
   *  - 每条边附 check：被指向方案前置图与发起方案后置图匹配部分的
   *    诱导子图同构校验（映射名+参数数量结构一致、两侧状态均在
   *    Pending/Untractable 范围）→ {ok, problems, matched}。
   */
  async listSolutionGraphs() {
    if (adapter.mode === 'kernel') return kernelCall('/api/v1/solutions/graphs');
    await ensureKrsScan();
    // **必须缓存**：这里要解析全部 .lan（94 份）、算结构签名、做诱导子图
    // 同构校验，实测单次 26~32 秒。不缓存时前端每次打开「全部方案视图」
    // 都要重新算一遍，用户看到的就是「点了没反应」。
    const g = await asyncTtlCache('solutionGraphs', () => this._buildSolutionGraphs());
    // 残缺结果（有 .lan 读不到 → 边全丢）不能钉在缓存里十分钟：
    // 删除要放在 asyncTtlCache 返回之后——缓存是在 producer 返回后才写入的。
    if (g && g.degraded) _asyncCache.delete('solutionGraphs');
    return g;
  },

  /** 实际构建（内部用；外部请走 listSolutionGraphs 以命中缓存）。 */
  async _buildSolutionGraphs() {
    const sols = await adapter.listSolutions();
    // 参数树结构签名：名→'*'，序组→'(N)'（顶层元素计数），字面量保留
    const sigStruct = (s) => {
      const t = String(s || '').trim();
      if (t === 'EmptyElement') return 'EmptyElement';
      const si = /^SuperIndex\s+(\d+)/.exec(t);
      if (si) return 'SI' + si[1];
      if (t.startsWith('(') && t.endsWith(')')) {
        const inner = t.slice(1, -1).trim();
        let cnt = 0, depth = 0;
        for (const w of inner.split(/\s+/)) {
          if (!w) continue;
          if (depth === 0) cnt++;
          depth += (w.match(/\(/g) || []).length - (w.match(/\)/g) || []).length;
        }
        return '(' + cnt + ')';
      }
      return t ? '*' : '';
    };
    const sig = (n) => `${n.label}|${sigStruct(n.domain)}|${sigStruct(n.range)}`;

    // ① 同名 .lan+.pi 归并（与前端 stems 归并同口径）
    const stems = new Map();
    for (const s of sols) {
      const m = /^(.*)\.(lan|pi)$/i.exec(s.file);
      const stem = m ? m[1] : s.file;
      const ext = m ? m[2].toLowerCase() : '';
      if (!stems.has(stem)) stems.set(stem, { stem, dir: s.dir, base: null, lan: false, pi: false, g: null });
      const it = stems.get(stem);
      if (ext === 'lan') { it.lan = true; it.lanSrc = s.source; }
      else if (ext === 'pi') { it.pi = true; it.piSrc = s.source; }
      if (!it.base && s.base) it.base = s.base;
    }

    // ①b 补齐源码。listSolutions 的 source 来自后台预热缓存，首屏往往是 null
    //     —— 而本视图就是靠 .lan 源码解析连接关系的，缺源码等于整张图没有边。
    //     这里按 _solAbs 里的绝对路径自己并发读（限 8 路），只补缺的那部分；
    //     读不到的记进 missing，并让上层**不要把残缺结果缓存十分钟**。
    {
      // .lan 决定节点/占位边，.pi 决定投递键——**两者缺一都会丢边**，
      // 只补 .lan 会静默丢掉全部 rel='post'（实测 25 条）。
      const need = [];
      for (const it of stems.values()) {
        const reg = _solAbs.get(it.stem.toLowerCase()) || {};
        if (it.lan && it.lanSrc == null && reg.lan) {
          if (_srcCache.has(reg.lan)) it.lanSrc = _srcCache.get(reg.lan);
          else need.push({ it, key: 'lanSrc', abs: reg.lan });
        }
        if (it.pi && it.piSrc == null && reg.pi) {
          if (_srcCache.has(reg.pi)) it.piSrc = _srcCache.get(reg.pi);
          else need.push({ it, key: 'piSrc', abs: reg.pi });
        }
      }
      let i = 0;
      const worker = async () => {
        const fsp = fs.promises;
        while (i < need.length) {
          const { it, key, abs } = need[i++];
          if (it[key] != null) continue;
          try {
            const txt = await fsp.readFile(abs, 'utf8');
            _srcCache.set(abs, txt);
            it[key] = txt;
          } catch { /* 读不到就留 null */ }
        }
      };
      await Promise.all(Array.from({ length: Math.min(16, need.length || 1) }, worker));
    }
    const missingSources = [...stems.values()]
      .filter((it) => (it.lan && it.lanSrc == null) || (it.pi && it.piSrc == null)).length;

    // ② 逐方案解析问答流图，提取图1签名与实现图签名集
    // 自指签名走 token 级精确比对（映射名+参数名全同）——实现图节点与图1
    // 占位节点逐字相同才算"自问自答"（如首节点抢拷贝惯例 CopyElement
    // SvcPackage→PkgCopy 与图1 Pending 占位全同）。结构签名会把参数名归一，
    // 必须留在 Pending 限定的跨方案边里，否则全部服务方案互指塌缩。
    const tok = (s) => (String(s || '').match(/[^\s()]+/g) || []).join(',');
    const sigTok = (n) => `${n.label}|${tok(n.domain)}|${tok(n.range)}`;
    // 「向后抛出别的任务」的映射家族——方案的承载槽就是这些节点。
    // 以算子族而非节点状态判定语义：状态是可调的执行参数（Untractable 会
    // 永久停住，故实际声明用 TraUntractable），而"投递了另一个任务键"才是
    // 替换关系的本质。实测仓库内只有这四种。
    const POST_OP = new Set([
      'CalcPostKeyedTask', 'CalcPostKeyedIf',
      'BootstrapPostIf', 'BootstrapPostInspireQuestion',
    ]);
    // 投递算子 domain 的首个参数名，如 "( Engine InitKeyA )" → "InitKeyA"。
    // 首参是 Engine（语境句柄），第二个才是任务键参数名。
    // 投递算子的 domain 参数位次——任务键**不在同一个位置**：
    //   CalcPostKeyedTask ( Engine KeyName )               键在第 2 位
    //   BootstrapPostIf  ( Engine Cond KeyName )           键在第 3 位
    //   CalcPostKeyedIf  ( Engine CondA CondB KeyName )    键在第 4 位
    //   BootstrapPostInspireQuestion ( Engine K Dup Max )  键在第 2 位
    // 早先一律取「第一个非 Engine 参数」，对带条件的算子会取到**条件变量名**
    // （CalcIntDiv 的 BNotZero → BNotZeroD），于是画出一堆指向不存在方案的边。
    const POST_KEY_ARG = {
      CalcPostKeyedTask: 1,
      BootstrapPostIf: 2,
      CalcPostKeyedIf: 3,
      BootstrapPostInspireQuestion: 1,
    };
    const domainArgs = (domain) => String(domain || '')
      .replace(/^\s*\(/, '').replace(/\)\s*$/, '')
      .split(/\s+/).filter(Boolean)
      .filter((w) => !/^\(/.test(w) && !/\)$/.test(w));
    const keyParamName = (label, domain) => {
      const args = domainArgs(domain);
      const idx = POST_KEY_ARG[label];
      if (idx != null && args.length > idx) return args[idx];
      // 位次表只是「这条路常见写法」的提示，不是硬约定：CalcIntDiv 里
      // CalcPostKeyedIf 写成 ( Engine BNotZero BodyKeyS ) 只有 3 个参数，
      // 按 idx=3 取会越界 → 返回 null → CalcIntDiv→CalcIntDivBody/CalcIntEmpty
      // 两条边直接消失（实测正是这个原因）。
      // 这些算子的形状恒为「Engine 打头，条件是中间若干 Bool，任务键收尾」，
      // 所以越界时取**最后一个非 Engine 参数**。
      for (let i = args.length - 1; i >= 0; i--) {
        if (args[i] !== 'Engine') return args[i];
      }
      return null;
    };

    // <stem>.pi 的 String 行 → 绑定表 {参数名: 字面量}。
    // 行格式：名字 类型 绑定 数量 登录方式
    //   InitKeyA String CalcIntInit Unlimited Common
    // 只有 String 类型的绑定是字面量（任务键名）；SuperIndex/EmptyElement
    // 是引用与占位，不参与任务键匹配。
    const parsePiBindings = (src) => {
      const map = new Map();
      for (const raw of String(src || '').split(/\r?\n/)) {
        const line = raw.trim();
        if (!line || line.startsWith('#')) continue;
        const parts = line.split(/\s+/);
        if (parts.length < 3) continue;
        if (parts[1] !== 'String') continue;
        map.set(parts[0], parts[2]);
      }
      return map;
    };
    const items = [];
    for (const it of stems.values()) {
      it.parentSigs = [];
      it.ownSigs = new Set();
      it.postKeys = new Set();
      it.placeholders = [];   // [{label, dom, rng, sig}]
      it.heuristicSlots = []; // [{label, sig}] 后置图中全部 Pending/Untractable 启发槽（供 *_DbgReplace 同构分支候选匹配）
      it.postRefs = [];       // [{key,label,dom,rng,sig,self}] 投递型关系
      it.selfRef = false;
      // 自指的来源：'post' = 投递算子投回了自己（BootstrapPostIf/PostInspireQuestion
      // 的键绑定 == 自身），'placeholder' = 图2 节点与自身图1 的启发占位逐字相同。
      // 视图按来源给自指环配色（投递型用投递色、占位型用替换色）。
      it.selfVia = null;
      // 每个方案的投递键解析表：<stem>.pi 的 String 字面量绑定。
      const piBindings = parsePiBindings(it.piSrc);
      if (it.lan && it.lanSrc != null) {
        try {
          const g = lanFlow.build(it.lanSrc);
          it.g = { nodes: g.nodes, edges: g.edges, graphs: g.graphs };
          const byId = new Map(g.nodes.map((n) => [n.id, n]));
          const nodeIdsOf = (gr) => gr.layers.reduce((a, l) => a.concat(l), []);
          const g0 = g.graphs[0];
          const pToks = new Set();
          if (g0) for (const id of nodeIdsOf(g0)) {
            const n = byId.get(id);
            if (n) { it.parentSigs.push(sig(n)); pToks.add(sigTok(n)); }
          }
          for (const gr of g.graphs.slice(1)) for (const id of nodeIdsOf(gr)) {
            const n = byId.get(id);
            if (!n) continue;
            const nSigTok = sigTok(n);
            const selfHit = pToks.has(nSigTok);
            if (n.state === 'Untractable' || n.state === 'Pending') {
              it.heuristicSlots.push({ label: n.label, sig: sig(n) });
            }
            // 占位符候选：label 恰好是另一个方案的 stem
            // （自指不能 continue 跳过——它的投递键仍要收，否则自指方案
            //  的 postKeys 恒空，投递型关系就永远算不出来。）
            if (!selfHit && n.label && n.label !== it.stem && stems.has(n.label)) {
              it.placeholders.push({
                label: n.label, dom: n.domain, rng: n.range,
                sig: sig(n), sigTok: nSigTok,
              });
            }
            // ===== 启发占位符：图2 中 label == 另一个方案名 的节点 =====
            // 这是**唯一正确**的启发关系载体（用户指正 + 沙盒实证）：
            //   子方案图1： ChildName ( P1 P2 ) ChildOut Pending
            //   父方案图2： ChildName ( P1 P2 ) ChildOut Untractable  ← 状态必须是
            //                                                   Untractable
            //   引擎侧：部署即 QN_Untractable|QN_Inspire；前驱全部落定后晋升
            //           Pending|0x100 进捕获链，被「捕获-构建-替换」成子任务链。
            //   前端侧：这条占位就是父子连线。
            // 注意 TraUntractable **不是**占位符（实测 inspire=0，当普通节点永远
            // 不捕获）——这是上一版犯的错（用 CalcPostKeyedTask 投递键代替占位符）。
            //
            // ===== 第二类关系：任务投递（与占位并列，不是它的替代） =====
            // 投递算子（POST_OP）的第一个 domain 参数名在 <stem>.pi 里绑定的
            // 字面量就是被投递的任务键。它和占位是两种不同的机制：
            //   占位 = 图2 里放一个「子方案名」节点，构建期替换
            //   投递 = 运行时抛一个任务键出去，由捕获链另起一条链
            // 两条都要算，否则用投递组装的方案（Ui* / Bootstrap*）永远是孤岛。
            if (POST_OP.has(n.label)) {
              const keyName = keyParamName(n.label, n.domain);
              const target = keyName ? piBindings.get(keyName) : null;
              if (target) {
                it.postKeys.add(target);
                const selfPost = (target === it.stem);
                if (selfPost) { it.selfRef = true; it.selfVia = 'post'; }
                it.postRefs.push({
                  key: target, label: n.label,
                  dom: n.domain, rng: n.range,
                  sig: sig(n), sigTok: nSigTok,
                  self: selfPost,
                });
              }
            }
            // 自问自答：实现图命中自身图1问题的节点 = 自指（在框上画自指
            // 曲线，不算向其他方案提出的问题）。放在投递收集之后判定，
            // 以免自指节点的投递键被一起吞掉。
            if (selfHit) {
              it.selfRef = true;
              if (!it.selfVia) it.selfVia = 'placeholder';
              continue;
            }
            //
            // 这里走过两条弯路，都记下来避免再犯：
            //   a) 只收 Pending/Untractable 状态 → edges 恒为 0。真实投递
            //      节点全是 TraUntractable（Untractable 会永久停住，见
            //      solution-script-writing），状态不该被用来表达"提问"。
            //   b) 放开到全状态 → 306 条边全指向同一个方案，命中全是
            //      CopyElement（每个方案都有的通用节点），塌缩。
            //   c) 用算子族（POST_OP）筛出承载槽仍为 0 条边——因为拿
            //      「投递节点的签名」去比「子方案图1的签名」永远不等：
            //        父: CalcPostKeyedTask|(2)|*
            //        子: CalcIntInit|(1)|*
            //      签名里根本不包含"投递了哪个任务"。
            //
            // 真正的关系在参数绑定里：投递算子的第一个 domain 参数名
            // （如 InitKeyA）在 <stem>.pi 中绑定的字面量就是任务键名
            // （CalcIntInit）。用它匹配子方案 stem 才是正确的边。
          }
        } catch { /* 解析失败按无图处理 */ }

        // ===== 第三类关系：分支候选（rel='branch'） =====
        //
        // 分支控制的语义：**一个节点（或一组固定节点）有多个匹配任务，
        // 候选的父任务必须与抛出的父问题同构**。CalcCompute 就是这种节点：
        // 它的投递键 OpInS 是运行期值（CalcParseExpr 把表达式里的运算符
        // 解析成 CalcIntAdd/Sub/Mul/Div/Mod 之一），所以 .pi 里没有任何字面量
        // 可以拿去连边——视图上它就成了孤岛，看不到它抛出 CalcIntAdd。
        //
        // 修法：脚本把这张「符号 → 候选方案」的表**显式写进 .pi**：
        //   OpPlusKeyS    String CalcIntAdd  Unlimited Common
        //   OpMinusKeyS   String CalcIntSub  Unlimited Common
        //   ...
        // 名字里的符号就是分支控制的输入（+ - * / %），值就是它要抛出的方案。
        // 这样既不改变运行期（这些槽只作声明，投递仍走 OpInS），
        // 又让「谁抛出谁」在脚本里可读、在视图里可见。
        const BRANCH_SYMBOL = {
          Plus: '+', Minus: '-', Star: '*', Slash: '/', Percent: '%',
        };
        it.branchRefs = [];
        for (const [bn, bv] of piBindings) {
          const m = /^Op(Plus|Minus|Star|Slash|Percent)KeyS$/.exec(bn);
          if (!m) continue;
          it.branchRefs.push({ key: bv, symbol: BRANCH_SYMBOL[m[1]], binding: bn });
        }
        it.branchRefs.forEach((b) => it.postKeys.add(b.key));

        // ===== 第四类关系：启发声明（rel='inspire'）=====
        // 自举构建流水线的阶段推进过去只写在 C++ 与语境键里（
        // `BootstrapPostInspireQuestion ( Engine LogoutAKey )` + Startup 的键↔SLM 表），
        // 脚本层看不见"谁启发谁"，图上整条自举链是孤岛。
        // 新规范要求关系必须落在脚本里，故用 `.pi` 的显式声明表达：
        //   InspireNextKeyS String <下一阶段方案名> Unlimited Common
        // 一条声明 = "本方案会启发/推进到 <方案>"，可多条（按捕获项择一的分支）。
        // **只是声明**：没有任何 `.lan` 节点引用它，运行期零影响。
        it.inspireRefs = [];
        for (const [bn, bv] of piBindings) {
          if (!/^InspireNext\w*KeyS$/.test(bn)) continue;
          it.inspireRefs.push({ key: bv, binding: bn });
        }
      }
      // ===== 生产-消费面（方案的不变式） =====
      // 一个解决方案 = 消费（图1 前置问答流图的节点，运行时被移除）
      //            + 生产（图2 后置问答流图的节点，运行时被加入）。
      // `consumes` 空 = 没有前置可消费 → 它是**纯生产者（源头）**，
      // 负责抛出"最开始那个启发性问题"；反过来，非空却没有生产者指向它，
      // 就是断链（消费了没人生产的问题）。
      const gn = (it.g && it.g.nodes) || [];
      it.consumes = gn.filter((n) => n.graph === 0).map((n) => n.label);
      it.produces = gn.filter((n) => n.graph > 0).map((n) => n.label);
      // 海报方案（poster）：图1 空、后置图**只有一个节点**且那不是方案名
// （如 `BootstrapInspireTask`）。它是"按名投递/解析某个父问题键"的入口，
// 不是替换链的一环；**多节点的图1 空方案是源头**（如 BootstrapInspireInitialize，
// 它的推进关系写在 .pi 的 InspireNext*KeyS 声明里，图2 里自然没有方案名）。
      it.isPoster = it.consumes.length === 0 && it.produces.length === 1 &&
        !it.produces.some((l) => stems.has(l));
      it.isSource = !it.isPoster && it.consumes.length === 0 && it.produces.length > 0;
      items.push(it);
    }

    // ③ 关系匹配：两类边，都算
    //
    //   kind='placeholder' —— 图2 里 label==子方案名 的占位节点（构建期替换）。
    //   kind='post'        —— 图2 里的投递算子，其 .pi 绑定字面量 == 子方案名
    //                         （运行时抛任务键，捕获链另起一条链）。
    //
    // 历史上只算了第一类，导致「用投递组装」的方案（Ui* / Bootstrap* /
    // Calc*）在图里全是孤岛——而它们恰恰是运行界面真正跑的那批。
    // 反过来，早先也有人试图只靠投递算子签名去连边（见上面弯路 c），
    // 那是拿签名当键比，必然不等；正确键在 .pi 绑定表里。
    const byStem = new Map(items.map((x) => [x.stem, x]));
    // 专属调试知识库的子图替换方案（*_DbgReplace）：图 1 启发性节点与父方案后置图待消费的
    // Pending/Untractable 占位节点严格同构，沙盒调试期按路由择一替换，属于同构分支候选（rel='branch'）。
    const dbgReplaceBySig = new Map();
    for (const it of items) {
      if (!/_DbgReplace$/i.test(it.stem)) continue;
      const s0 = it.parentSigs && it.parentSigs.length ? it.parentSigs[0] : null;
      if (!s0) continue;
      if (!dbgReplaceBySig.has(s0)) dbgReplaceBySig.set(s0, []);
      dbgReplaceBySig.get(s0).push(it);
    }
    const edgeMap = new Map(); // "from|to|kind" -> edge
    const addEdge = (from, to, kind, item) => {
      const ek = from + '|' + to + '|' + kind;
      if (!edgeMap.has(ek)) edgeMap.set(ek, { from, to, rel: kind, items: [] });
      edgeMap.get(ek).items.push(item);
    };
    for (const p of items) {
      for (const ph of (p.placeholders || [])) {
        const c = byStem.get(ph.label);
        if (!c) continue;
        // 签名一致性：占位符的三段应与子方案图1 逐字一致（label/参数名/输出名）。
        // 不一致说明声明有误（多写/少写参数名），前端据此标红。
        const cSig = c.parentSigs && c.parentSigs.length ? c.parentSigs[0] : null;
        addEdge(p.stem, c.stem, 'placeholder',
          { sig: ph.sig, childSig: cSig, ok: ph.sig === cSig, key: ph.label });
      }
      if (!/_DbgReplace$/i.test(p.stem)) {
        for (const hs of (p.heuristicSlots || [])) {
          for (const dbg of (dbgReplaceBySig.get(hs.sig) || [])) {
            if (dbg.stem === p.stem) continue;
            addEdge(p.stem, dbg.stem, 'branch', {
              sig: hs.sig,
              childSig: dbg.parentSigs[0],
              ok: true,
              key: dbg.stem,
              symbol: 'DBG',
              binding: 'DbgReplace',
            });
          }
        }
      }
      for (const pr of (p.postRefs || [])) {
        const c = byStem.get(pr.key);
        // 自指不产出边（自己指自己只能画环，由 selfRef 单独呈现）；
        // 指向不存在的方案要留痕——那是真实的声明错误，不能静默丢弃。
        // 但其中一类根本不是方案关系：任务字典键（assist.task 走点号命名、
        // RouteKey/TaskKey/SvcLoopKey 走 Key 后缀）。它们由
        // BootstrapPostInspireQuestion 投给任务注册表，下游不是子图替换——
        // 归为 rel='task' 单独一类，别再画成"目标缺失"的红告警（实测 4 条
        // 假红边全来自这一类）。
        if (!c) {
          const isTaskKey = /[.]/.test(pr.key) || /Key$/.test(pr.key);
          addEdge(p.stem, pr.key, isTaskKey ? 'task' : 'post',
            { sig: pr.sig, childSig: null, ok: false, key: pr.key, missing: true });
          continue;
        }
        if (pr.self) continue;
        // 条件算子（CalcPostKeyedIf / BootstrapPostIf）投递到**方案名**时，
        // 语义是"条件成立才把这个方案作为占位抛出"，与占位替换同构，只是多了
        // 一个 Bool 守卫 —— 按 placeholder 建模，并标 cond:true（视图加「条件」）。
        const isCond = pr.label === 'CalcPostKeyedIf' || pr.label === 'BootstrapPostIf';
        addEdge(p.stem, c.stem, isCond ? 'placeholder' : 'post',
          { sig: pr.sig, childSig: c.parentSigs && c.parentSigs.length ? c.parentSigs[0] : null,
            ok: true, key: pr.key, cond: isCond });
      }
      // 自指（自我投递 / 图2 抛出与自身图1 同名节点）：输出成 from===to 的自环，
      // 视图画成一个"回到自己"的环。它不是"没有关系"，而是"把任务再抛给自己一次"。
      if (p.selfRef) {
        addEdge(p.stem, p.stem, 'self', {
          sig: '', childSig: p.parentSigs && p.parentSigs[0] ? p.parentSigs[0] : null,
          ok: !(p.selfRefCheck && p.selfRefCheck.ok === false),
          key: p.stem,
          // 自指已全部改为占位替换（投递算子清零），来源统一按占位标记；
          // selfVia 仅作诊断字段保留，不再驱动配色。
          via: 'placeholder',
        });
      }
      // 分支候选边：符号 → 候选方案。与投递边分开一类，因为它的成立条件
      // 不是「签名逐字一致」而是「候选的父任务与该节点的父问题同构」。
      for (const br of (p.branchRefs || [])) {
        const c = byStem.get(br.key);
        if (!c) {
          addEdge(p.stem, br.key, 'branch',
            { sig: '', childSig: null, ok: false, key: br.key, missing: true,
              symbol: br.symbol, binding: br.binding });
          continue;
        }
        if (br.key === p.stem) continue;
        addEdge(p.stem, c.stem, 'branch',
          { sig: '', childSig: c.parentSigs && c.parentSigs.length ? c.parentSigs[0] : null,
            ok: true, key: br.key, symbol: br.symbol, binding: br.binding });
      }
      // 启发声明边（rel='inspire'）：`.pi` 的 `InspireNext*KeyS` 声明。
      // 目标必须是存在的方案；指向不存在的名字按"声明错误"留痕（视图不画）。
      for (const ir of (p.inspireRefs || [])) {
        const c = byStem.get(ir.key);
        if (!c) {
          addEdge(p.stem, ir.key, 'inspire',
            { sig: '', childSig: null, ok: false, key: ir.key, missing: true, binding: ir.binding });
          continue;
        }
        if (ir.key === p.stem) continue;
        addEdge(p.stem, c.stem, 'inspire',
          { sig: '', childSig: c.parentSigs && c.parentSigs.length ? c.parentSigs[0] : null,
            ok: true, key: ir.key, binding: ir.binding });
      }
    }
    // ===== 启发父任务本体（BootstrapInspireTask）的消费边 =====
    // 海报方案（*Post）的图2 只有一个节点 `BootstrapInspireTask` —— 它代表
    // "一个启发父任务的本体"，运行期会被改写成具体键（HeuristicA 等）后由
    // 捕获链消费。但它的 label 不是方案名，普通的占位匹配规则接不住，
    // 图上就成了"抛出问题却无人消费"的断口。
    // 这里按**签名**连边：图2 含 `BootstrapInspireTask` 的方案（生产者）
    // → 图1 以同名签名为入口的方案（消费者，如 InspireTaskConsumer）。
    {
      const TASK_SIG = 'BootstrapInspireTask';
      const consumers = items.filter((it) => (it.g && it.g.nodes || [])
        .some((n) => n.graph === 0 && n.label === TASK_SIG));
      const producers = items.filter((it) => (it.g && it.g.nodes || [])
        .some((n) => n.graph > 0 && n.label === TASK_SIG));
      for (const pr of producers) {
        for (const c of consumers) {
          if (pr.stem === c.stem) continue;
          addEdge(pr.stem, c.stem, 'placeholder',
            { sig: TASK_SIG, childSig: TASK_SIG, ok: true, key: TASK_SIG });
        }
      }
    }

    const edges = [...edgeMap.values()].map((e) => ({
      from: e.from, to: e.to, rel: e.rel,
      nodes: e.items.map((x) => x.sig),
      // 投递型没有「签名必须逐字相同」这条约束（投递节点签名是
      // BootstrapPostIf|* 之类，与子方案图1 签名本就不同），
      // 只按 missing 判定；占位型才比签名。分支型同理（它的成立条件是
      // 父任务同构，不是签名逐字相等）。
      // 投递/分支/启发声明都没有「签名必须逐字相同」这条约束，
      // 只按"目标是否存在"判定（missing）。
      sigOk: e.items.every((x) => (e.rel === 'post' || e.rel === 'branch'
        || e.rel === 'inspire' || e.rel === 'self'
        ? !x.missing : x.ok)),
      // 分支边的输入符号（+ - * / %），前端画在连线上
      symbol: e.rel === 'branch' ? (e.items[0] || {}).symbol : undefined,
      // 自指来源（post/placeholder）——自指环按它选配色
      via: e.rel === 'self' ? (e.items[0] || {}).via : undefined,
      // 条件占位：多了一个 Bool 守卫（CalcPostKeyedIf / BootstrapPostIf）
      cond: (e.items || []).some((x) => x.cond) || undefined,
      sigDetail: e.items,
      // items 留一份原文：checkMatch 要从这里取 key/missing。
      // 之前只写了 sigDetail，e.items 在构造后就拿不到了——
      // 于是 checkMatch 收到 undefined，key 恒空，
      // 把 33 条本来正确的边全判成「投递键未解析出来」。
      items: e.items,
    }));

    // 去重防线：**已被占位边同向覆盖的启发声明不再输出**。
    // 历史遗留的 .pi 里可能还留着 `InspireNext*KeyS`，它指向的目标已经由
    // 占位节点（图2 label==目标方案名）表达；两条都画就会变成"蓝色占位 +
    // 绿色启发"两根线（用户反馈的 UiLoopSelf→UiLoopSelf2 正是这种）。
    // 这里按 (from,to) 把与占位边重复的 inspire 全部丢掉，只保留"占位替代
    // 不了"的部分（自举家族、FilterSelectPost 这类唯一表达）。
    {
      const phPairs = new Set(edges.filter((e) => e.rel === 'placeholder')
        .map((e) => e.from + '>' + e.to));
      for (let i = edges.length - 1; i >= 0; i--) {
        const e = edges[i];
        if (e.rel === 'inspire' && phPairs.has(e.from + '>' + e.to)) edges.splice(i, 1);
      }
    }

    // ④ 指向一致性校验
    //
    // 边成立与否只做三件事：
    //   1) 子方案确有图1（前置图非空）——空图1意味着它不接受任何触发；
    //   2) 投递键/占位名确实解析出来了（不是猜的）；
    //   3) 子方案确有实现图（后置图非空）。
    //
    // **曾经的 bug**：这里传的是 `e.nodes[0]`，而 e.nodes 装的是签名串
    // （"ImGuiStageInit|(3)|*"），永远非空 —— 于是「投递键未解析出来」
    // 这条检查从未生效。现在改传 e.items[].key（真实的键/占位名）。
    const idsOf = (gr) => gr.layers.reduce((a, l) => a.concat(l), []);
    const checkMatch = (p, c, items4) => {
      const problems = [];
      if (!p || !p.g) problems.push('发起方案缺少流图数据');
      if (!c || !c.g) problems.push('被指向方案缺少流图数据');
      if (problems.length) return { ok: false, problems };
      const cG0 = c.g.graphs[0];
      const cG0N = cG0 ? idsOf(cG0).length : 0;
      if (!cG0N && !c.isPoster) problems.push(c.isSource
        ? `${c.stem}：源头方案（图1 空）不应被指向`
        : `${c.stem}：前置图为空，无法被任务键触发`);
      const postG = c.g.graphs.slice(1).reduce((a, gr) => a + idsOf(gr).length, 0);
      if (!postG) problems.push(`${c.stem}：后置图无节点`);
      const keys = (items4 || []).map((x) => x.key).filter(Boolean);
      if (!keys.length) problems.push('投递键/占位名未解析出来');
      const missing = (items4 || []).filter((x) => x.missing).map((x) => x.key);
      if (missing.length) problems.push(`目标方案不存在：${missing.join(',')}`);
      return { ok: problems.length === 0, problems, matched: keys };
    };
    for (const e of edges) {
      // 自指边：目标就是自己，不走图1/签名校验（那套是给"父指向子"用的）。
      if (e.rel === 'self') {
        const bad = (e.items || []).filter((x) => x.ok === false);
        e.check = bad.length
          ? { ok: false, problems: [`自指结构失配：${e.from}`], matched: [e.from] }
          : { ok: true, problems: [], matched: [e.from] };
        continue;
      }
      // 启发声明只是"本方案会推进到 <方案>"的静态声明，不参与图1/签名校验
      // （目标可能是海报方案或循环体）；只检查目标是否存在。
      if (e.rel === 'inspire') {
        const missing = (e.items || []).filter((x) => x.missing).map((x) => x.key);
        e.check = missing.length
          ? { ok: false, problems: [`目标方案不存在：${missing.join(',')}`], matched: [] }
          : { ok: true, problems: [], matched: (e.items || []).map((x) => x.key).filter(Boolean) };
        continue;
      }
      e.check = checkMatch(byStem.get(e.from), byStem.get(e.to), e.items);
    }
    for (const it of items) {
      if (!it.selfRef) continue;
      const g0 = it.g && it.g.graphs[0];
      const problems = [];
      if (!(g0 && idsOf(g0).length)) problems.push('自指但前置图为空：没有任何任务键能触发它');
      // 自指的落点要能看见：把投递给自己的键列出来，前端据此画自环标记。
      it.selfRefCheck = {
        ok: problems.length === 0, problems,
        keys: (it.postRefs || []).filter((x) => x.self).map((x) => x.key),
      };
    }

    for (const it of items) { delete it.lanSrc; delete it.piSrc; delete it.ownSigs; delete it.postKeys; delete it.postRefs; delete it.heuristicSlots; }
    // 源码没补齐就如实上报：前端据此提示并自动重取，
    // 上层也不要把它当成"可缓存十分钟"的成品（见 listSolutionGraphs）。
    return { items, edges, degraded: missingSources > 0, missingSources };
  },

  /* ---- 知识库（按目录分组 + 引用图） ---- */

  /**
   * 按目录聚合 KRS 序列化单元 → "已加载知识库"清单。
   * 只收录内核知识库管理中的单元库（units：KRS_Base、Bootstrap_KRS 等）——
   * Obsidian 知识域与解决方案目录不是内核加载的知识库单元，不列入。
   */
  async listKnowledgeBases() {
    if (adapter.mode === 'kernel') return kernelCall('/api/v1/kbases');
    // ① 真实内核服务：直接请求降频缓存的 kbase.list（零目录整扫等待、零 191 库 IPC 风暴）
    if (serviceExchange) {
      try {
        const lr = await callKbaseList({}, 8000);
        const payload = lr && lr.ok ? lr.payload : null;
        if (Array.isArray(payload) && payload.length) {
          const rows = payload.map((b) => snapRow(b, false));
          KB_LIVE.list = rows; KB_LIVE.listAt = Date.now();
          // 后台静默预热零 IPC 磁盘超索引表（供跨库 ghost 解名立即命中）
          ensureDiskSiIndex().catch(() => { });
          return rows;
        }
      } catch { /* 落到陈旧/静态兜底 */ }
      if (KB_LIVE.list) return KB_LIVE.list.map((b) => ({ ...b, stale: true }));
      if (KB_SNAP.snap) return KB_SNAP.snap.bases.map(({ row }) => snapRow(row, true));
    }
    await ensureKrsScan();
    return ttlCache('kbases', () =>
      buildKnowledgeBases().filter((b) => b.kind === 'units')
        .map(({ dirRel, ...b }) => ({ source: 'mock', ...b })));
  },

  /**
   * 单个知识库详情：按需单库加载（~10ms 1 次 IPC + 按需裁剪本库与出向引用名称表）。
   */
  async getKnowledgeBase(id) {
    if (adapter.mode === 'kernel') return kernelCall(`/api/v1/kbases/${encodeURIComponent(id)}`);
    if (serviceExchange) {
      try {
        const single = await getSingleKbDetailService(id);
        if (single) return single;
      } catch { /* 单库查询异常 → 陈旧缓存/静态兜底 */ }
      const stale = KB_LIVE.details.get(String(id));
      if (stale) return { ...stale.data, stale: true };
      if (KB_SNAP.snap) {
        const base = KB_SNAP.snap.bases.find(({ row }) => String(row.id) === String(id));
        if (base) {
          const { row, entries } = base;
          return {
            id: String(row.id), name: row.name, kind: row.kind,
            path: `context:${row.context}`,
            stats: { entries: entries.length, edges: entries.reduce((s2, x) => s2 + (x.refs || []).length, 0) },
            names: {}, descs: {}, entries,
            source: 'kernel', mounted: row.mounted, context: row.context,
            depends: row.depends || [], stale: true,
          };
        }
      }
      if (KB_LIVE.list && KB_LIVE.list.some((b) => String(b.id) === String(id))) {
        const e = new Error(`内核服务暂不可用，知识库 ${id} 请稍后重试`); e.code = 503; throw e;
      }
    }
    await ensureKrsScan();
    const diskIdx = await ensureDiskSiIndex().catch(() => null);
    return ttlCache('kbase:' + id, () => {
      const b = buildKnowledgeBases().find((x) => x.id === id && x.kind === 'units');
      if (!b) { const e = new Error(`知识库 ${id} 不存在`); e.code = 404; throw e; }
      const entries = buildKbEntries(b);
      const topDir = String(b.dirRel || '').split('/')[0];
      const selfMeta = (diskIdx && diskIdx.perDirMeta && topDir) ? diskIdx.perDirMeta.get(topDir) : null;
      const scopedNames = Object.create(null);
      const scopedXrefs = Object.create(null);
      for (const e of entries) {
        if (e.name) scopedNames[String(e.si)] = e.name;
        for (const r of (e.refs || [])) {
          const rsi = Number(r);
          if (!Number.isFinite(rsi)) continue;
          const xTarget = (selfMeta && selfMeta.symTab) ? selfMeta.symTab.symToTarget.get(rsi) : null;
          if (xTarget) {
            const tMeta = (diskIdx && diskIdx.perDirMeta && xTarget.targetDir)
              ? diskIdx.perDirMeta.get(xTarget.targetDir) : null;
            const tObj = tMeta ? tMeta.bySi.get(xTarget.targetSi) : null;
            const tName = (tObj && tObj.name) || null;
            const tLabel = `${xTarget.targetDir || xTarget.targetUid}#${xTarget.targetSi}`;
            scopedNames[String(rsi)] = tName ? `${tName} (${tLabel})` : tLabel;
            scopedXrefs[String(rsi)] = { krsUid: xTarget.targetUid, dir: xTarget.targetDir, si: xTarget.targetSi, name: tName };
          } else if (rsi >= 0x10000 && diskIdx && diskIdx.names.has(rsi)) {
            scopedNames[String(rsi)] = diskIdx.names.get(rsi);
          } else if (selfMeta && selfMeta.bySi.has(rsi) && selfMeta.bySi.get(rsi).name) {
            scopedNames[String(rsi)] = selfMeta.bySi.get(rsi).name;
          }
        }
      }
      return {
        id: b.id, name: b.name, kind: b.kind, path: b.path,
        stats: { entries: entries.length, edges: entries.reduce((s, x) => s + (x.refs || []).length, 0) },
        names: scopedNames,
        xrefs: scopedXrefs,
        entries,
      };
    });
  },

  /** 全库名表：{names:{si:name}, count, at} —— 零 IPC 磁盘元数据索引直出 */
  async getGlobalNames() {
    if (adapter.mode === 'kernel') return { names: {}, count: 0 };
    try {
      const idx = await ensureDiskSiIndex();
      if (idx && idx.namesObj) {
        return { names: idx.namesObj, count: idx.count, at: idx.at };
      }
    } catch { /* fallback below */ }
    if (KB_SNAP.snap) {
      return { names: KB_SNAP.snap.names, count: Object.keys(KB_SNAP.snap.names).length, at: KB_SNAP.at };
    }
    return { names: {}, count: 0, at: 0, stale: true };
  },

  async kbDependGraph() {
    return asyncTtlCache('kbDependGraph', () => this._buildKbDependGraph(), 5 * 60 * 1000);
  },

  async _buildKbDependGraph() {
    await ensureKrsScan();
    let rows = await this.listKnowledgeBases();
    const snap = readKbDependSnapshot();
    const reg = registeredKbEntryTable();
    if (rows.every((r) => r.source === 'mock')) {
      if (reg.byEntry.size > 1) {
        const snapCtx = new Map(((snap && snap.items) || []).map((d) => [String(d.entry), d.ctx]));
        rows = [...reg.byEntry.values()].map((rec) => ({
          id: rec.id,
          name: rec.name,
          dir: rec.dir,
          context: snapCtx.has(String(rec.id)) ? snapCtx.get(String(rec.id)) : null,
          mounted: true,
          system: Number(rec.id) === 2,
          depends: rec.depends || [],
        }));
      } else if (snap && Array.isArray(snap.items) && snap.items.length) {
        rows = snap.items.map((d) => ({
          id: d.entry,
          name: d.lib,
          dir: d.dir || null,
          context: d.ctx != null ? d.ctx : null,
          mounted: d.ctx != null,
          system: Number(d.entry) === 2,
          depends: [],
        }));
      }
    }

    const [liveIntent, objDeps, localScript] = await Promise.all([
      computeIntentDeps(rows),
      readIntentionalityDependObjects(rows),
      computeScriptDepsLocal(rows),
    ]);
    const snapDeps = snapshotDeps(snap, rows);

    // 1. 意向性依赖：实时 KB_SNAP refs 优先 → 每库 ConnInfo (66170 + IntentionalDependencyTargets) → 磁盘意向性对象直算 → 快照兜底
    const intentSrc = new Map();
    for (const r of rows) {
      const id = String(r.id);
      const cf = objDeps.connFlags.get(id);
      if (liveIntent && liveIntent.has(id)) {
        intentSrc.set(id, liveIntent.get(id));
      } else if (cf && cf.hasTargetSlots && objDeps.connIntent.has(id)) {
        intentSrc.set(id, objDeps.connIntent.get(id));
      } else if (objDeps.diskIntent.has(id) && objDeps.diskIntent.get(id).size > 0) {
        intentSrc.set(id, objDeps.diskIntent.get(id));
      } else if (cf && !cf.hasIntent) {
        intentSrc.set(id, new Map());
      } else if (snapDeps.intent.has(id)) {
        intentSrc.set(id, snapDeps.intent.get(id));
      } else {
        intentSrc.set(id, new Map());
      }
    }

    // 2. 脚本语言依赖：每库 ConnInfo (66171 + ScriptLanguageDependencyTargets) 优先 → 本地权威档案扫描 → 快照兜底（绝不重复累加）
    const scriptSrc = new Map();
    for (const r of rows) {
      const id = String(r.id);
      const cf = objDeps.connFlags.get(id);
      if (cf && cf.hasTargetSlots && objDeps.connScript.has(id)) {
        scriptSrc.set(id, objDeps.connScript.get(id));
      } else if (cf && !cf.hasScript) {
        scriptSrc.set(id, new Map());
      } else if (localScript.has(id) && localScript.get(id).size > 0) {
        scriptSrc.set(id, localScript.get(id));
      } else if (snapDeps.script.has(id)) {
        scriptSrc.set(id, snapDeps.script.get(id));
      } else {
        scriptSrc.set(id, new Map());
      }
    }

    const items = rows.map((r) => {
      const cf = objDeps.connFlags.get(String(r.id));
      return {
        id: r.id, name: r.name, context: r.context != null ? r.context : null,
        mounted: !!r.mounted, system: !!r.system, depends: r.depends || [],
        connInfoSI: cf ? cf.si : null,
        intent: [], script: [], hasIntent: false, hasScript: false, judged: false,
      };
    });
    const itemById = new Map(items.map((it) => [String(it.id), it]));

    const edges = new Map();   // "from>to" -> 聚合：同一条边可能两类条件都满足
    const bump = (from, to, kind, n) => {
      if (String(from) === String(to)) return;      // 自指不画
      if (!KB_DEP_KINDS.includes(kind)) return;     // 只认两类判定，登记声明不算依赖
      const k = String(from) + '>' + String(to);
      if (!edges.has(k)) {
        edges.set(k, { from, to, kinds: [], intentCount: 0, scriptCount: 0 });
      }
      const e = edges.get(k);
      if (!e.kinds.includes(kind)) e.kinds.push(kind);
      if (kind === 'intent') e.intentCount += (n || 1);
      else e.scriptCount += (n || 1);
    };

    // ① 两类判定 → 条目明细 + 边
    const apply = (src, kind) => {
      for (const [from, tos] of (src || new Map())) {
        const it = itemById.get(String(from));
        if (!it) continue;
        it.judged = true;
        for (const [to, cnt] of tos) {
          const t = itemById.get(String(to));
          if (!t) continue;
          if (kind === 'intent') it.intent.push({ to: t.id, toName: t.name, count: cnt });
          else it.script.push({ to: t.id, toName: t.name, count: cnt });
          bump(it.id, t.id, kind, cnt);
        }
      }
    };
    apply(intentSrc, 'intent');
    apply(scriptSrc, 'script');
    for (const it of items) {
      it.intent.sort((a, b) => b.count - a.count);
      it.script.sort((a, b) => b.count - a.count);
      it.hasIntent = it.intent.length > 0;
      it.hasScript = it.script.length > 0;
    }

    // ② 边收口：kinds 固定顺序（前端按顺序取色）；此时留下的每条边至少命中
    //    一类判定（登记声明在建边阶段已被 bump 滤掉）
    const list = [...edges.values()].map((e) => ({
      ...e, kinds: KB_DEP_KINDS.filter((k) => e.kinds.includes(k)),
    })).filter((e) => e.kinds.length > 0).sort((a, b) => (a.from - b.from) || (a.to - b.to));

    const judged = items.filter((it) => it.judged);
    return {
      available: judged.length > 0,
      basis: {
        mode: (liveIntent || objDeps.connCount > 0) ? 'live' : 'snapshot',
        intent: liveIntent
          ? `KB_SNAP 实时对象引用 + ConnInfo 意向性对象（${objDeps.connCount} 库）`
          : `ConnInfo 意向性对象（66170 + 目标槽，${objDeps.connCount} 库）+ 磁盘对象引用`,
        script: objDeps.connCount > 0
          ? `ConnInfo 意向性对象（66171 + 目标槽，${objDeps.connCount} 库）+ 权威档案扫描`
          : '本地权威档案扫描',
        connInfoObjects: objDeps.connCount,
        at: new Date().toISOString(),
        snapshotAt: snap.at ? new Date(snap.at).toISOString() : null,
        file: snap.file
          ? path.relative(path.dirname(KRS_DIR), snap.file).replace(/\\/g, '/') : null,
        error: snap.error || null,
      },
      kinds: [
        { key: 'intent', label: '意向性依赖', desc: '意向性对象引用了其他库的对象' },
        { key: 'script', label: '脚本语言依赖', desc: '解决方案使用了其他库提供的映射' },
      ],
      items, edges: list,
      stats: {
        libs: items.length, judged: judged.length,
        intent: judged.filter((x) => x.hasIntent).length,
        script: judged.filter((x) => x.hasScript).length,
        both: judged.filter((x) => x.hasIntent && x.hasScript).length,
        // bothEdges = 同时命中两类判定的依赖边条数（前端画成间隔双色）。
        // 图例直接显示它：为 0 说明"图上没有双色线"是数据事实，不是渲染失效。
        bothEdges: list.filter((e) => e.kinds.length >= 2).length,
        edges: list.length, unmatched: snapDeps.unmatched,
      },
    };
  },

  /** 全仓知识库自身范畴认识总览（直读各知识库 CategoryInfo / 范畴信息 意向性对象） */
  async kbCategories() {
    return asyncTtlCache('kbCategories', () => this._buildKbCategories(), 5 * 60 * 1000);
  },

  async _buildKbCategories() {
    const parseJsonSafe = (s, defVal) => {
      if (!s || typeof s !== 'string') return defVal;
      try { return JSON.parse(s); } catch { return defVal; }
    };
    const normalizeItem = (raw) => ({
      entry: Number(raw.entry || raw.id || 0),
      context: raw.context != null ? Number(raw.context) : null,
      offset: Number(raw.offset || 0),
      objects: Number(raw.objects || 0),
      solutions: Number(raw.solutions || 0),
      categorySI: Number(raw.categorySI || 0),
      verified: !!raw.verified,
      name: raw.name || '',
      dir: raw.dir || '',
      domain: raw.domain || '',
      doc: raw.doc || '',
      conceptScope: typeof raw.conceptScope === 'object' && raw.conceptScope
        ? raw.conceptScope : parseJsonSafe(raw.conceptScope, {}),
      providedServices: typeof raw.providedServices === 'object' && raw.providedServices
        ? raw.providedServices : parseJsonSafe(raw.providedServices, {}),
      boundaryPolicy: typeof raw.boundaryPolicy === 'object' && raw.boundaryPolicy
        ? raw.boundaryPolicy : parseJsonSafe(raw.boundaryPolicy, {}),
    });

    if (serviceExchange) {
      try {
        const r = await serviceExchange.call('category.inspect', { all: true }, { timeoutMs: 12000 });
        if (r && r.ok && r.payload && Array.isArray(r.payload.items)) {
          const items = r.payload.items.map(normalizeItem);
          return {
            source: 'kernel',
            total: Number(r.payload.total || items.length),
            categorized: Number(r.payload.categorized || items.filter((x) => x.categorySI > 0).length),
            items,
          };
        }
      } catch { /* 回退磁盘意向性对象直读 */ }
    }

    await ensureKrsScan();
    const reg = registeredKbEntryTable();
    const mq = categoryMetaQualities();
    const entries = [{ entry: 2, name: '系统内核知识库', dir: 'KRS_Base' }];
    for (const [ent, info] of reg.byEntry.entries()) {
      if (Number(ent) !== 2) entries.push({ entry: Number(ent), name: info.name || info.dir, dir: info.dir });
    }
    const { uidToDir } = loadCatalogUidMapsSync();
    const items = [];
    for (const row of entries) {
      let objs = [];
      try { objs = await unitObjects(row.dir); } catch { objs = []; }
      const bySi = new Map();
      for (const o of objs) if (o && o.si != null) bySi.set(o.si, o);
      const symTab = row.dir === 'KRS_Base'
        ? { targetToSym: new Map() }
        : parseSymTabFromBySi(bySi, uidToDir);
      const matchQ = (rawQ, targetUid, targetSi, legacyQ) => {
        if (legacyQ != null && rawQ === legacyQ) return true;
        if (row.dir === 'KRS_Base' && targetUid === KRS_BASE_UID && rawQ === targetSi) return true;
        const sym = symTab.targetToSym.get(`${targetUid}:${targetSi}`);
        return sym != null && rawQ === sym;
      };
      let catObj = null;
      for (const o of objs) {
        for (const p of o.pairs) {
          const q = decodeSIBytes(p.q);
          if (q !== null && (
            (row.dir === 'KRS_Base' ? (q & 0xffff) === 4 : q === 4) ||
            matchQ(q, EPI_CONCEPTS_UID, 31, 786463) ||
            matchQ(q, EPI_CONCEPTS_UID, 32, 786464)
          )) {
            const t = decodeText(p.m).replace(/\0+$/, '').trim();
            if (t === 'CategoryInfo' || t === '范畴信息') { catObj = o; break; }
          }
        }
        if (catObj) break;
      }
      let domain = '', doc = '', scopeTxt = '', svcsTxt = '', boundTxt = '', verified = false;
      if (catObj) {
        for (const p of catObj.pairs) {
          const q = decodeSIBytes(p.q);
          if (matchQ(q, EPI_CONCEPTS_UID, 34, 786466)) doc = decodeText(p.m).replace(/\0+$/, '').trim();
          else if (mq.qDomain && matchQ(q, KRS_BASE_UID, mq.qDomain, mq.qDomain)) domain = decodeText(p.m).replace(/\0+$/, '').trim();
          else if (mq.qScope && matchQ(q, KRS_BASE_UID, mq.qScope, mq.qScope)) scopeTxt = decodeText(p.m).replace(/\0+$/, '').trim();
          else if (mq.qServices && matchQ(q, KRS_BASE_UID, mq.qServices, mq.qServices)) svcsTxt = decodeText(p.m).replace(/\0+$/, '').trim();
          else if (mq.qBoundary && matchQ(q, KRS_BASE_UID, mq.qBoundary, mq.qBoundary)) boundTxt = decodeText(p.m).replace(/\0+$/, '').trim();
          else if (mq.qVerified && matchQ(q, KRS_BASE_UID, mq.qVerified, mq.qVerified)) verified = p.m.length >= 1 && p.m[0] !== 0;
        }
      }
      items.push(normalizeItem({
        entry: row.entry,
        context: null,
        offset: row.dir === 'KRS_Base' ? 0x10000 : 0,
        objects: objs.length,
        solutions: 0,
        categorySI: catObj ? catObj.si : 0,
        verified,
        name: row.name,
        dir: row.dir,
        domain,
        doc,
        conceptScope: scopeTxt,
        providedServices: svcsTxt,
        boundaryPolicy: boundTxt,
      }));
    }
    return {
      source: 'disk-intentionality',
      total: items.length,
      categorized: items.filter((x) => x.categorySI > 0).length,
      items,
    };
  },

  /** 范畴服务界限裁决：判定 query 在目标知识库中属于 InScope(1) / Delegated(2) / OutOfScope(0) */
  async kbCategoryCheck({ entry, name, query } = {}) {
    const qStr = String(query || '').trim();
    if (!qStr) { const e = new Error('需要 query 参数'); e.code = 400; throw e; }
    if (serviceExchange) {
      const params = { query: qStr };
      if (entry != null && Number(entry) > 0) params.entry = Number(entry);
      if (name) params.name = String(name);
      const r = await serviceExchange.call('category.check', params, { timeoutMs: 10000 });
      if (r && r.ok && r.payload) return { source: 'kernel', ...r.payload };
    }
    const cats = await adapter.kbCategories();
    const lowTarget = String(name || '').toLowerCase();
    const hit = cats.items.find((x) =>
      (entry != null && Number(entry) === x.entry) ||
      (lowTarget && (x.dir.toLowerCase() === lowTarget || x.name.toLowerCase() === lowTarget))
    );
    if (!hit) { const e = new Error('目标知识库不存在'); e.code = 404; throw e; }
    const qLow = qStr.toLowerCase();
    const matchIn = (it) => {
      const sv = it.providedServices || {};
      for (const k of ['exportedMaps', 'ownedSolutions', 'acceptedTasks']) {
        for (const s of (sv[k] || [])) {
          if (String(s).toLowerCase() === qLow) return `${k}:${s}`;
        }
      }
      for (const s of (sv.conceptTopics || [])) {
        if (String(s).toLowerCase() === qLow || (qStr.length >= 3 && String(s).includes(qStr))) return `conceptTopics:${s}`;
      }
      return null;
    };
    const direct = matchIn(hit);
    if (direct) {
      return { source: 'disk-intentionality', verdict: 1, verdictLabel: 'in_scope', ownerEntry: hit.entry, delegateEntry: 0, reason: `in_scope:${hit.dir}:${direct}` };
    }
    const delMap = (hit.boundaryPolicy && hit.boundaryPolicy.delegatedTo) || {};
    for (const depKey of Object.keys(delMap)) {
      const depIt = cats.items.find((x) => x.dir === depKey || x.name === depKey || String(x.entry) === depKey);
      if (!depIt) continue;
      const depHit = matchIn(depIt);
      if (depHit) {
        return { source: 'disk-intentionality', verdict: 2, verdictLabel: 'delegated', ownerEntry: hit.entry, delegateEntry: depIt.entry, reason: `delegated_to:${depIt.dir}(${depIt.entry}):${depHit}` };
      }
    }
    return { source: 'disk-intentionality', verdict: 0, verdictLabel: 'out_of_scope', ownerEntry: hit.entry, delegateEntry: 0, reason: `out_of_scope:${hit.dir}` };
  },

  /** 知识库动态生命周期与扩展名录总览（18 静态种子 + kb_catalog.json 动态名录 + 双源路由配置） */
  async kbLifecycleCatalog({ reload = false } = {}) {
    if (reload) _asyncCache.delete('kbLifecycleCatalog');
    return asyncTtlCache('kbLifecycleCatalog', () => this._buildKbLifecycleCatalog({ reload }), 5 * 60 * 1000);
  },

  async _buildKbLifecycleCatalog({ reload = false } = {}) {
    const parseHexOrInt = (v) => {
      if (typeof v === 'number') return v >>> 0;
      if (typeof v === 'string' && v.trim()) {
        const s = v.trim();
        return (s.startsWith('0x') || s.startsWith('0X')) ? (parseInt(s, 16) >>> 0) : (Number(s) >>> 0);
      }
      return 0;
    };
    const normalizeEntry = (raw) => {
      const anc = raw.anchoring || {};
      const art = raw.artifact || {};
      const dep = raw.dependencies || {};
      const ver = raw.versionInfo || {};
      const ev = raw.evalProfile || {};
      const isiOff = parseHexOrInt(raw.isiOffset != null ? raw.isiOffset : anc.isiOffset);
      return {
        kbId: String(raw.kbId || ''),
        name: String(raw.name || raw.kbId || ''),
        isSeed: !!(raw.isSeed),
        autoMount: raw.autoMount !== undefined ? !!(raw.autoMount) : true,
        anchorUid: Number(raw.anchorUid != null ? raw.anchorUid : (anc.anchorUid || 0)),
        isiOffset: isiOff,
        isiOffsetHex: '0x' + isiOff.toString(16).toUpperCase().padStart(6, '0'),
        isLocalized: raw.isLocalized !== undefined ? !!(raw.isLocalized) : !!(art.isLocalized),
        isMounted: raw.isMounted !== undefined ? !!(raw.isMounted) : false,
        loadProfile: String(raw.loadProfile || art.loadProfile || 'PureData'),
        hasDll: raw.hasDll !== undefined ? !!(raw.hasDll) : !!(art.hasDll),
        hasSolutions: raw.hasSolutions !== undefined ? !!(raw.hasSolutions) : !!(art.hasSolutions || art.hasBranchFilters),
        contextSI: Number(raw.contextSI || 0),
        activeRefCount: Number(raw.activeRefCount || 0),
        rev: Number(raw.rev != null ? raw.rev : (ver.rev || 1)),
        semver: String(raw.semver || ver.semver || '1.0.0'),
        manifestSha256: String(raw.manifestSha256 || ver.manifestSha256 || ''),
        originChannel: String(raw.originChannel || ver.originChannel || 'local'),
        evalDomain: String(raw.evalDomain || ev.domain || ''),
        evalSummary: String(raw.evalSummary || ev.summary || ''),
        evalKeywords: String(raw.evalKeywords || ev.keywordsText || ''),
        dependKBIds: Array.isArray(raw.dependKBIds) ? raw.dependKBIds.map(String)
          : (Array.isArray(dep.dependKBIds) ? dep.dependKBIds.map(String) : []),
      };
    };
    const normalizeRoute = (rc) => ({
      primaryChannel: String((rc && rc.primaryChannel) || 'git'),
      fallbackChannel: String((rc && rc.fallbackChannel) || (((rc && rc.primaryChannel) === 'server') ? 'git' : 'server')),
      gitRepoUrl: String((rc && rc.gitRepoUrl) || '..\\..\\KRS\\Data\\KB_RemoteGitRepo'),
      serverEndpoint: String((rc && rc.serverEndpoint) || '..\\..\\KRS\\Data\\KB_RemoteServerShare'),
      gitEnabled: rc && rc.gitEnabled !== undefined ? !!(rc.gitEnabled) : true,
      serverEnabled: rc && rc.serverEnabled !== undefined ? !!(rc.serverEnabled) : true,
    });

    if (serviceExchange) {
      try {
        const r = await serviceExchange.call('kb.catalog.list', { reload: !!reload }, { timeoutMs: 12000 });
        if (r && r.ok && r.payload && Array.isArray(r.payload.entries)) {
          const entries = r.payload.entries.map(normalizeEntry);
          return {
            source: 'kernel',
            total: Number(r.payload.total || entries.length),
            mounted: Number(r.payload.mounted != null ? r.payload.mounted : entries.filter((x) => x.isMounted).length),
            seeds: Number(r.payload.seeds != null ? r.payload.seeds : entries.filter((x) => x.isSeed).length),
            localized: Number(r.payload.localized != null ? r.payload.localized : entries.filter((x) => x.isLocalized).length),
            routeConfig: normalizeRoute(r.payload.routeConfig),
            entries,
          };
        }
      } catch { /* 回退磁盘 kb_catalog.json */ }
    }

    const regDir = path.join(KRS_DIR, 'Data', 'KB_Registry');
    const catFile = path.join(regDir, 'kb_catalog.json');
    const routeFile = path.join(regDir, 'kb_sync_routes.json');
    let rawEntries = [];
    let rawRoute = null;
    try {
      const doc = JSON.parse(fs.readFileSync(catFile, 'utf8'));
      if (doc && Array.isArray(doc.entries)) rawEntries = doc.entries;
    } catch { rawEntries = []; }
    try {
      rawRoute = JSON.parse(fs.readFileSync(routeFile, 'utf8'));
    } catch { rawRoute = null; }

    const entries = rawEntries.map((it) => {
      const norm = normalizeEntry(it);
      const diskMerged = path.join(KRS_DIR, norm.kbId, 'merged.txt');
      if (fs.existsSync(diskMerged)) norm.isLocalized = true;
      // 静态/离线视图下按启动默认挂载策略估算挂载态（isSeed 或 autoMount 且已本地化）
      norm.isMounted = norm.isLocalized && (norm.isSeed || norm.autoMount);
      return norm;
    });
    const refMap = new Map();
    for (const e of entries) {
      if (!e.isMounted) continue;
      for (const depId of e.dependKBIds) {
        refMap.set(depId, (refMap.get(depId) || 0) + 1);
      }
    }
    for (const e of entries) {
      e.activeRefCount = refMap.get(e.kbId) || 0;
    }
    return {
      source: 'disk-catalog',
      total: entries.length,
      mounted: entries.filter((x) => x.isMounted).length,
      seeds: entries.filter((x) => x.isSeed).length,
      localized: entries.filter((x) => x.isLocalized).length,
      routeConfig: normalizeRoute(rawRoute),
      entries,
    };
  },

  /** 知识库生命周期动作执行（specify / load / unload / route / pull / version / publish / reload） */
  async kbLifecycleAction(payload = {}) {
    const action = String(payload.action || '').trim();
    if (!action) { const e = new Error('需要 action 参数'); e.code = 400; throw e; }

    if (action === 'specify') {
      const query = String(payload.query || payload.kbId || '').trim();
      if (!query) { const e = new Error('需要 query 参数'); e.code = 400; throw e; }
      const mode = String(payload.mode || 'AILlmSelect');
      if (serviceExchange) {
        try {
          const r = await serviceExchange.call('kb.lifecycle.specify', { query, mode }, { timeoutMs: 10000 });
          if (r && r.ok && r.payload) {
            return {
              source: 'kernel',
              ok: !!r.payload.ok,
              kbId: r.payload.kbId || '',
              name: r.payload.name || '',
              score: Number(r.payload.score || 0),
              isSeed: !!r.payload.isSeed,
              isLocalized: !!r.payload.isLocalized,
              isMounted: !!r.payload.isMounted,
              loadProfile: r.payload.loadProfile || '',
            };
          }
        } catch { /* 回退磁盘特征评分 */ }
      }
      const cat = await adapter.kbLifecycleCatalog();
      const qLow = query.toLowerCase();
      const direct = cat.entries.find((e) =>
        e.kbId.toLowerCase() === qLow || e.name.toLowerCase() === qLow || String(e.anchorUid) === query);
      if (direct) {
        return {
          source: 'disk-catalog', ok: true, kbId: direct.kbId, name: direct.name, score: 100,
          isSeed: direct.isSeed, isLocalized: direct.isLocalized, isMounted: direct.isMounted, loadProfile: direct.loadProfile,
        };
      }
      const wantDbg = /调试|debug/i.test(query);
      const chars = Array.from(query).filter((c) => c.trim());
      const bigrams = [];
      for (let i = 0; i + 1 < chars.length; i++) bigrams.push(chars[i] + chars[i + 1]);
      let best = null, bestScore = 0;
      for (const e of cat.entries) {
        if (!wantDbg && e.kbId.endsWith('_Debug_KRS')) continue;
        let sc = 0;
        if (e.kbId.includes(query)) sc += 80;
        if (e.name.includes(query)) sc += 80;
        if (e.evalKeywords.includes(query)) sc += 55;
        if (e.evalSummary.includes(query)) sc += 45;
        if (e.evalDomain.includes(query)) sc += 20;
        for (const bg of bigrams) {
          if (bg === '知识' || bg === '识库') { if (e.name.includes(bg)) sc += 1; continue; }
          if (e.name.includes(bg)) sc += 12;
          if (e.evalSummary.includes(bg)) sc += 7;
          if (e.evalKeywords.includes(bg)) sc += 5;
        }
        if (sc > bestScore) { bestScore = sc; best = e; }
      }
      return {
        source: 'disk-catalog',
        ok: !!best,
        kbId: best ? best.kbId : '',
        name: best ? best.name : '',
        score: bestScore,
        isSeed: best ? best.isSeed : false,
        isLocalized: best ? best.isLocalized : false,
        isMounted: best ? best.isMounted : false,
        loadProfile: best ? best.loadProfile : '',
      };
    }

    if (!serviceExchange) {
      const e = new Error(`当前为静态离线/mock 模式，需启动内核服务（start-all.cmd）以执行生命周期操作：${action}`);
      e.code = 503;
      throw e;
    }

    const opMap = {
      load: ['kb.lifecycle.load', {
        kbId: String(payload.kbId || ''),
        query: String(payload.query || ''),
        mode: String(payload.mode || 'AILlmSelect'),
      }, 45000, true],
      unload: ['kb.lifecycle.unload', {
        kbId: String(payload.kbId || ''),
        cascade: !!payload.cascade,
      }, 30000, true],
      route: ['kb.sync.route', {
        getOnly: !!payload.getOnly,
        primaryChannel: String(payload.primaryChannel || 'git'),
        gitRepoUrl: String(payload.gitRepoUrl || ''),
        serverEndpoint: String(payload.serverEndpoint || ''),
        gitEnabled: payload.gitEnabled !== false,
        serverEnabled: payload.serverEnabled !== false,
      }, 12000, false],
      pull: ['kb.sync.pull', {
        kbId: String(payload.kbId || ''),
        rosterOnly: !!payload.rosterOnly,
      }, 60000, true],
      version: ['kb.version.check', {
        kbId: String(payload.kbId || ''),
        applyUpdate: !!payload.applyUpdate,
      }, 60000, !!payload.applyUpdate],
      publish: ['kb.publish.register', {
        kbId: String(payload.kbId || ''),
        semver: String(payload.semver || ''),
        exportRemote: payload.exportRemote !== false,
      }, 30000, true],
      reload: ['kb.catalog.reload', {}, 12000, true],
    };

    const spec = opMap[action];
    if (!spec) {
      const e = new Error(`未知生命周期动作：${action}`);
      e.code = 400;
      throw e;
    }
    const [op, params, timeoutMs, mutates] = spec;
    const r = await serviceExchange.call(op, params, { timeoutMs });
    if (mutates) {
      KB_MUTATED_SINCE_BOOT = true;
      adapter.invalidate();
    }
    if (!r || !r.ok) {
      const e = new Error((r && r.error) || `${op} 调用失败`);
      e.code = 500;
      throw e;
    }
    return { source: 'kernel', action, op, ...(r.payload || {}) };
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
  /** 清空全层级缓存：工作区提交/回滚/归档改写 KRS 后调用，使知识库/方案/超索引/语义快照立即反映新数据 */
  invalidate() {
    const n = _cache.size + _asyncCache.size;
    _cache.clear();
    _asyncCache.clear();
    invalidateScanCache();
    _srcCache.clear();
    DISK_SI_DIR_CACHE.clear();
    INSPECT_SNAP_CACHE.at = 0;
    INSPECT_SNAP_CACHE.value = null;
    invalidateKbaseList();
    invalidateKbSnap();
    try { require('./semantic-snapshot').markDirty(); } catch { }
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
    // ① 真实内核服务：inspect.snapshot 载荷中的轮询机与问题流状态（共享在飞请求）
    try {
      const pl = await callInspectSnapshot();
      if (pl && (Array.isArray(pl.machines) || Array.isArray(pl.questionFlow))) {
        return {
          mode: 'kernel',
          machines: Array.isArray(pl.machines) ? pl.machines : [],
          questionFlow: Array.isArray(pl.questionFlow) ? pl.questionFlow : [],
          note: '内核服务 inspect.snapshot 实时上报',
        };
      }
    } catch { /* 服务未运行 → 静态兜底 */ }
    return mockPollingState();
  },

  /**
   * 内核检视快照：语境注册表 / 问答流图 / 轮询机。
   *   ① 内核服务在线 → 单次 inspect.snapshot（不再重复二次 IPC 与逐轮全量解析 223 份 .pi）
   *   ② 离线/缺字段兜底 → 30s 缓存的 KRS 静态底图
   */
  async getInspect() {
    if (adapter.mode === 'kernel') return kernelCall('/api/v1/inspect');
    try {
      const pl = await callInspectSnapshot();
      if (pl) {
        if (pl.contexts != null && pl.flow != null && pl.machines != null && pl.questionFlow != null) {
          return { source: 'kernel', ...pl };
        }
        const stat = await staticInspectFallback();
        return { source: 'kernel', ...stat, ...pl };
      }
    } catch { /* 服务未运行 / op 未知 → 落到静态快照 */ }
    const stat = await staticInspectFallback();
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

  _ensureDiskSiIndex: ensureDiskSiIndex,
  _getKbaseDirsMap: getKbaseDirsMap,

  async _buildDiskSemanticRecords(dir, contextNum, entryId) {
    const idx = await ensureDiskSiIndex();
    if (!idx || !idx.perDir.has(dir)) return null;
    const rawObjs = idx.perDir.get(dir);
    const meta = idx.perDirMeta ? idx.perDirMeta.get(dir) : null;
    const symMap = (meta && meta.symTab) ? meta.symTab.symToTarget : null;
    return rawObjs.map((o) => {
      const pairs = (o.pairs || []).map((p) => {
        const q = decodeSIBytes(p.q);
        const mb = p.m;
        let m = { t: 'bytes', v: '' };
        const det = detectScopedMaterialSi(q, mb, o.si, meta);
        if (det) {
          m = det.kind === 'xref' && det.target
            ? { t: 'si', v: det.si, refKrs: det.target.targetUid, refSi: det.target.targetSi }
            : { t: 'si', v: det.si };
        } else if (mb && mb.length > 0) {
          m = { t: 'bytes', v: mb.toString('base64') };
        }
        const recPair = { q: q != null ? q : 0, m };
        if (q != null && symMap && symMap.has(q)) {
          const qt = symMap.get(q);
          recPair.qKrs = qt.targetUid;
          recPair.qTarget = qt.targetSi;
        }
        return recPair;
      });
      return {
        si: o.si,
        entry: entryId,
        context: contextNum,
        name: o.name || null,
        size: o.size || 0,
        pairs,
      };
    });
  },

  /** O(1) 超索引归属定位（支持 0 基库内定位 + 0x01800000 跨库代理符号自动解引用）：
   *  hostContext 可选（传入当前浏览语境号或库目录名，即可精确区分各 0 基库并解析跨库引用符号表） */
  async locateSuperIndex(rawSi, withObject = false, hostContext = null) {
    let si = Number(rawSi);
    if (!Number.isFinite(si) || si < 0) return { found: false, si: 0 };
    const [idx, lr, dirByEntry] = await Promise.all([
      ensureDiskSiIndex().catch(() => null),
      serviceExchange ? callKbaseList({}, 6000).catch(() => null) : Promise.resolve(null),
      serviceExchange ? getKbaseDirsMap(6000).catch(() => new Map()) : Promise.resolve(new Map()),
    ]);
    const rows = (lr && lr.ok && Array.isArray(lr.payload)) ? lr.payload : [];
    const rowDir = (b) => b.dir || dirByEntry.get(Number(b.id)) || (Number(b.id) === 2 ? 'KRS_Base' : null);

    let ownerDir = null;
    if (hostContext != null && hostContext !== '') {
      const hNum = Number(hostContext);
      if (Number.isFinite(hNum)) {
        const hRow = rows.find((b) => Number(b.context) === hNum || Number(b.id) === hNum);
        if (hRow) ownerDir = rowDir(hRow);
      } else if (idx && idx.perDirMeta && idx.perDirMeta.has(String(hostContext))) {
        ownerDir = String(hostContext);
      }
      if (ownerDir && si >= CROSS_SYM_BASE && si < CROSS_SYM_END && idx && idx.perDirMeta) {
        const hMeta = idx.perDirMeta.get(ownerDir);
        const xt = (hMeta && hMeta.symTab) ? hMeta.symTab.symToTarget.get(si) : null;
        if (xt) {
          ownerDir = xt.targetDir || (xt.targetUid === KRS_BASE_UID ? 'KRS_Base' : null);
          si = xt.targetSi;
        }
      }
    }
    if (!ownerDir) {
      ownerDir = (si >= 0x10000 && idx && idx.ownerDirBySi.get(si)) ? idx.ownerDirBySi.get(si) : null;
    }

    const tMeta = (ownerDir && idx && idx.perDirMeta) ? idx.perDirMeta.get(ownerDir) : null;
    const tObj = tMeta ? tMeta.bySi.get(si) : null;
    const name = (tObj && tObj.name) || (si >= 0x10000 && idx && idx.names.get(si)) || null;
    const desc = (tMeta && tMeta.manualDescs && tMeta.manualDescs.get(si))
      || (si >= 0x10000 && idx && idx.descs.get(si)) || null;
    let matchedRow = null;
    if (ownerDir && rows.length) {
      matchedRow = rows.find((b) => rowDir(b) === ownerDir) || null;
    }
    const ctx = matchedRow && matchedRow.mounted && matchedRow.context != null ? Number(matchedRow.context) : null;
    let object = null;
    if (withObject && ctx != null && serviceExchange) {
      try {
        const r = await serviceExchange.call('kbase.object', { context: ctx, si }, { timeoutMs: 8000, raw: true });
        if (r && r.ok && r.payload) {
          object = require('./service-exchange').kbaseObjectToWire(r.payload);
        }
      } catch { /* ignore */ }
    }
    return {
      found: !!(ownerDir || matchedRow || object),
      si,
      requestedSi: Number(rawSi),
      dir: ownerDir,
      entry: matchedRow ? Number(matchedRow.id) : (tMeta ? tMeta.anchorUid : null),
      kbName: matchedRow ? matchedRow.name : ownerDir,
      context: ctx,
      name: (object && object.name) || name,
      desc,
      object,
    };
  },

  /** 单对象详情 {si,name,size,pairs:[{q,t,v}]}——严格按 (context, si) 0 基作用域读取，
   *  并对跨库代理符号（0x01800000..0x01820000）及内核段对象（>= 0x10000）自动定位目标语境 */
  async getKBaseObject(context, si) {
    let ctx = Number(context);
    let targetSi = Number(si);
    if ((targetSi >= CROSS_SYM_BASE && targetSi < CROSS_SYM_END) || targetSi >= 0x10000) {
      try {
        const loc = await adapter.locateSuperIndex(targetSi, false, ctx);
        if (loc && loc.context != null) {
          ctx = loc.context;
          targetSi = loc.si;
        }
      } catch { /* 定位失败回落原参数 */ }
    }
    try {
      const sem = require('./semantic-snapshot');
      if (sem.snap()) {
        const s = sem.snap();
        const key = (s.ctxEntry[ctx] || '') + ':' + targetSi;
        const altKey = (targetSi >= 0x10000 && s.indexes && s.indexes.bySi)
          ? s.indexes.bySi[targetSi] : null;
        const o = s.objects[key] || (altKey && s.objects[altKey]);
        if (o) {
          return {
            source: 'sem-snapshot', snapshotId: s.snapshotId,
            si: o.si, entry: o.entry, context: o.context,
            name: o.name, size: o.size, pairs: o.pairs,
          };
        }
      }
    } catch { /* 快照未就绪走直读 */ }
    const svc = require('./service-exchange');
    const r = await svc.call('kbase.object', { context: ctx, si: targetSi },
      { timeoutMs: 10000, raw: true });
    if (!r || !r.ok) { const e = new Error((r && r.err) || 'object_read_failed'); e.code = 502; throw e; }
    return { source: 'kernel', context: ctx, ...svc.kbaseObjectToWire(r.payload) };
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
    adapter.invalidate();
    return { source: 'kernel', ...r.payload };
  },

  /** 快照回滚 {context, snapshot} */
  async wsSnapshotRestore(payload) {
    const svc = require('./service-exchange');
    const r = await svc.call('ws.snapshot.restore', payload, { timeoutMs: 60000 });
    if (!r || !r.ok) { const e = new Error((r && r.err) || 'restore_failed'); e.code = 502; throw e; }
    adapter.invalidate();
    return { source: 'kernel', ...r.payload };
  },

  /* ---- 映射检索器与映射概述三元溯源（MapOverview_KRS + 30 *_MapOverview_KRS） ---- */

  _mapOvCache: { mtime: 0, data: null },

  getMapOverviewsSnapshot() {
    const jsonPath = path.join(__dirname, '..', 'data', 'map-overviews.json');
    try {
      const st = fs.statSync(jsonPath);
      if (adapter._mapOvCache.data && adapter._mapOvCache.mtime === st.mtimeMs) {
        return adapter._mapOvCache.data;
      }
      const parsed = JSON.parse(fs.readFileSync(jsonPath, 'utf8'));
      if (parsed && parsed.maps && typeof parsed.maps === 'object') {
        adapter._mapOvCache = { mtime: st.mtimeMs, data: parsed };
        return parsed;
      }
    } catch { /* fallback below */ }
    return { schemaVersion: 1, centralKBId: 'MapOverview_KRS', overviewKBCount: 0, totalMaps: 0, maps: {} };
  },

  async _buildSolutionNodeInfo(stemName) {
    if (!stemName) return null;
    const hitCached = _solNodeInfoCache.get(stemName);
    if (hitCached !== undefined) return hitCached;
    try {
      const sols = await adapter.listSolutions();
      let byStem = _cache.get('_solIndexByStem');
      if (!byStem || !byStem.value) {
        const m = new Map();
        const stemOf = (s) => String((s && (s.stem || s.file || s.name)) || '').replace(/\.(lan|pi)$/i, '');
        for (const s of (sols || [])) {
          const st = stemOf(s);
          if (!st) continue;
          if (!m.has(st)) m.set(st, []);
          m.get(st).push(s);
        }
        _cache.set('_solIndexByStem', { at: Date.now(), value: m });
        byStem = { value: m };
      }
      const hits = byStem.value.get(stemName) || [];
      if (!hits.length) {
        _solNodeInfoCache.set(stemName, null);
        return null;
      }
      const lanEntry = hits.find((s) => /\.lan$/i.test(s.file || s.name || '')) || hits[0];
      const piEntry = hits.find((s) => /\.pi$/i.test(s.file || s.name || '')) || null;
      const reg = _solAbs.get(stemName.toLowerCase()) || {};
      let lanSrc = (lanEntry && lanEntry.source) || (reg.lan && _srcCache.get(reg.lan)) || '';
      if (!lanSrc && reg.lan) {
        try { lanSrc = fs.readFileSync(reg.lan, 'utf8'); _srcCache.set(reg.lan, lanSrc); } catch { }
      }
      if (!lanSrc && lanEntry && lanEntry.krsRel) {
        try { lanSrc = fs.readFileSync(path.join(KRS_DIR, lanEntry.krsRel), 'utf8'); } catch { }
      }
      let piSrc = (piEntry && piEntry.source) || (reg.pi && _srcCache.get(reg.pi)) || '';
      if (!piSrc && reg.pi) {
        try { piSrc = fs.readFileSync(reg.pi, 'utf8'); _srcCache.set(reg.pi, piSrc); } catch { }
      }
      if (!piSrc && piEntry && piEntry.krsRel) {
        try { piSrc = fs.readFileSync(path.join(KRS_DIR, piEntry.krsRel), 'utf8'); } catch { }
      }
      const parsed = lanSrc ? lanFlow.build(lanSrc) : null;
      const gNodes = (parsed && parsed.nodes) || [];
      const preNodes = gNodes.filter((n) => n.graph === 0);
      const postNodes = gNodes.filter((n) => n.graph > 0);
      const piParams = {};
      for (const ln of String(piSrc || '').split(/\r?\n/)) {
        const cols = ln.trim().split(/\s+/);
        if (cols.length >= 5 && cols[0] !== 'EmptyElement') {
          piParams[cols[0]] = { type: cols[1], val: cols[2], scope: cols[3], mode: cols[4] };
        }
      }
      const p0 = preNodes[0] || null;
      const base = (lanEntry && lanEntry.base) || (piEntry && piEntry.base) || null;
      const dbgStem = stemName + '_DbgReplace';
      const dbgHits = byStem.value.get(dbgStem) || [];
      const dbgHit = dbgHits[0] || null;
      const dbgBase = dbgHit && dbgHit.base;
      const info = {
        stem: stemName,
        ownerKBId: (base && (base.dir || base.baseDir || base.baseId)) || lanEntry.dir || '',
        ownerKBName: (base && base.baseName) || lanEntry.ownerName || lanEntry.dir || '',
        krsRel: lanEntry.krsRel || '',
        parentDomain: p0 ? (p0.domain || '') : '',
        parentRange: p0 ? (p0.range || '') : '',
        parentState: p0 ? (p0.state || '') : '',
        childMaps: [...new Set(postNodes.map((n) => n.label).filter(Boolean))],
        childNodeCount: postNodes.length,
        piParams,
        dbgReplaceStem: dbgHit ? dbgStem : null,
        dbgReplaceOwner: (dbgBase && dbgBase.baseName) || (dbgHit && dbgHit.dir) || null,
      };
      _solNodeInfoCache.set(stemName, info);
      return info;
    } catch {
      return null;
    }
  },

  _readManualMarkdown(manualRelPath, providerKBId = '', overviewKBId = '') {
    if (!manualRelPath) return '';
    const norm = String(manualRelPath).replace(/\\/g, '/').replace(/^\/+/, '');
    if (norm.startsWith('KRS/')) {
      const viaKrs = adapter._readRepoTextFile(norm);
      if (viaKrs) return viaKrs;
    }
    const docRoots = [
      path.join(ROOT, 'Q_A_Test-master', 'Doc', 'MD'),
      path.join(ROOT, '..', 'Doc', 'MD'),
      path.join(ROOT, 'Doc', 'MD'),
      path.join(ROOT, 'app', 'docs'),
    ];
    for (const dr of docRoots) {
      const abs = path.normalize(path.join(dr, norm));
      if (!abs.startsWith(path.normalize(dr))) continue;
      try {
        if (fs.statSync(abs).isFile()) return fs.readFileSync(abs, 'utf8');
      } catch { }
    }
    // Fallback to KB-localized docs/maps/ inside KRS/<ProviderKBId>/ or KRS/<OverviewKBId>/
    const baseFn = path.posix.basename(norm);
    const projMatch = norm.match(/-Project\/(.+)$/);
    const subTail = projMatch ? projMatch[1] : '';
    for (const kb of [providerKBId, overviewKBId]) {
      if (!kb) continue;
      const cands = [];
      if (subTail) cands.push(path.join(KRS_DIR, kb, 'docs', 'maps', subTail));
      if (baseFn) cands.push(path.join(KRS_DIR, kb, 'docs', 'maps', baseFn));
      for (const cp of cands) {
        try {
          if (fs.statSync(cp).isFile()) return fs.readFileSync(cp, 'utf8');
        } catch { }
      }
    }
    return '';
  },

  async getMapOverview({ name, includeManual = true } = {}) {
    const mapName = String(name || '').trim();
    if (!mapName) { const e = new Error('缺少映射名称 name'); e.code = 400; throw e; }
    const cacheKey = `map:${mapName}:${includeManual ? 1 : 0}`;
    if (_overviewRespCache.has(cacheKey)) return _overviewRespCache.get(cacheKey);

    const snap = adapter.getMapOverviewsSnapshot();
    const staticHit = (snap && snap.maps && snap.maps[mapName]) ? { ...snap.maps[mapName] } : null;
    let liveHit = null;
    // 快照已命中且运行期未发生动态库变更时，直接走内存快照零 IPC 返回（515ms -> <2ms）；
    // 仅在快照未命中或动态加载过新知识库时才向内核 IPC 增量查询。
    if (serviceExchange && (!staticHit || KB_MUTATED_SINCE_BOOT)) {
      try {
        const r = await serviceExchange.call('map.overview.get', { name: mapName }, { timeoutMs: 3000 });
        if (r && r.ok && r.payload && (r.payload.foundInIntentionality || r.payload.foundInSearchers)) {
          liveHit = r.payload;
        }
      } catch { /* fallback to staticHit */ }
    }

    const solInfo = await adapter._buildSolutionNodeInfo(mapName);
    const solSnap = adapter.getSolutionOverviewsSnapshot();
    const solOvHit = (solSnap && solSnap._byLower && solSnap._byLower[mapName.toLowerCase()]) || null;
    const merged = Object.assign(
      {
        name: mapName,
        source: liveHit ? 'kernel' : (staticHit ? 'snapshot' : ((solOvHit || solInfo) ? 'solution' : 'none')),
        isRegisteredMap: !!(liveHit ? liveHit.foundInSearchers : staticHit),
        foundInIntentionality: !!(liveHit ? liveHit.foundInIntentionality : staticHit),
        hasSolutionOverview: !!(solOvHit || solInfo),
        solutionStem: (solOvHit && solOvHit.name) || (solInfo && solInfo.stem) || '',
      },
      staticHit || {},
      liveHit || {}
    );

    if (!merged.isRegisteredMap && solInfo) {
      merged.kind = 'inspired-solution';
      merged.title = merged.title || `${mapName}（启发性子问题 · 解决方案）`;
      merged.providerKBId = solInfo.ownerKBId || 'KRS_Solution';
      merged.providerKBName = solInfo.ownerKBName || '解决方案库';
      merged.searcherChannels = 'BootstrapSolutionDictMap';
      const domVars = String(solInfo.parentDomain || '').replace(/^[(\s]+|[)\s]+$/g, '').split(/\s+/).filter(Boolean);
      const rngVars = String(solInfo.parentRange || '').replace(/^[(\s]+|[)\s]+$/g, '').split(/\s+/).filter(Boolean);
      merged.domainSet = domVars.length > 1 ? `ElementOrderSet(${domVars.length})` : (domVars.length === 1 ? ((solInfo.piParams[domVars[0]] && solInfo.piParams[domVars[0]].type) || 'UniversalSet') : 'NullElementSet');
      merged.rangeSet = rngVars.length ? ((solInfo.piParams[rngVars[0]] && solInfo.piParams[rngVars[0]].type) || 'UniversalSet') : 'NullElementSet';
      merged.domainElements = domVars.length
        ? domVars.map((v, i) => {
            const p = solInfo.piParams[v];
            return `[${i}] ${v}${p ? `（.pi 类型=${p.type}, 模式=${p.mode}${p.mode === 'Common' ? ', 绑定值=' + p.val : ''}）` : ''}`;
          }).join('；')
        : 'EmptyElement（无前置输入参数，作为源头纯生产方案直接投递）';
      merged.rangeElements = rngVars.length
        ? rngVars.map((v) => {
            const p = solInfo.piParams[v];
            return `${v}${p ? `（.pi 类型=${p.type}, 模式=${p.mode}）` : ''} —— 接收子图收敛产出`;
          }).join('；')
        : 'EmptyElement（无显式值域接收槽，通过语境共享槽或后续推进生效）';
      merged.taskSummary = `启发性子问题节点（非原子 C++ 映射）：在自举运行期由 BootstrapSolutionDictMap 字典匹配同构解决方案「${mapName}」，将其拆分为 ${solInfo.childNodeCount} 个后置问答流图子任务节点（${(solInfo.childMaps || []).slice(0, 8).join(' → ') || '空'}）执行子图替换。`;
      merged.taskMechanism = `归属知识库：${merged.providerKBName}${merged.providerKBId ? ' (' + merged.providerKBId + ')' : ''}` +
        (solInfo.dbgReplaceStem ? `；沙盒调试期可由配套替换方案「${solInfo.dbgReplaceStem}」（${solInfo.dbgReplaceOwner || '调试库'}）拦截模拟以独立验证父方案拆分正确性。` : '。');
    } else {
      merged.kind = merged.isRegisteredMap ? 'kernel-map' : 'unknown';
    }

    if (solInfo) merged.solution = solInfo;
    if (includeManual && merged.manualPath) {
      merged.manualText = adapter._readManualMarkdown(merged.manualPath, merged.providerKBId || '', merged.overviewKBId || '');
      merged.manualExistsOnDisk = !!merged.manualText || !!merged.manualExistsOnDisk;
    } else if (includeManual && !merged.manualPath && solInfo && solInfo.ownerKBId) {
      const kbMan = path.join(KRS_DIR, solInfo.ownerKBId, '意向性对象手册.md');
      try {
        if (fs.statSync(kbMan).isFile()) {
          merged.kbManualPath = `KRS/${solInfo.ownerKBId}/意向性对象手册.md`;
          merged.manualText = fs.readFileSync(kbMan, 'utf8');
        }
      } catch { }
    }
    _overviewRespCache.set(cacheKey, merged);
    return merged;
  },

  async getMapSearchers() {
    if (serviceExchange) {
      try {
        const r = await serviceExchange.call('map.overview.audit', { scope: 'all' }, { timeoutMs: 90000 });
        if (r && r.ok && r.payload) return { source: 'kernel', ...r.payload };
      } catch { }
    }
    const snap = adapter.getMapOverviewsSnapshot();
    const maps = Object.values((snap && snap.maps) || {});
    let c0 = 0, c1 = 0, c2 = 0, c3 = 0;
    for (const m of maps) {
      const ch = String(m.searcherChannels || '');
      if (ch.includes('KRSPDZ_MapSearcher')) c0++;
      if (ch.includes('KRSPDZ_PMapSet')) c1++;
      if (ch.includes('KRSPDZ_UMapSet')) c2++;
      if (ch.includes('ESM_Lib_Manage')) c3++;
    }
    return {
      source: 'snapshot',
      ok: 1,
      totalRegisteredMaps: maps.length,
      coveredInIntentionality: maps.length,
      coveredManualOnDisk: maps.length,
      missingOverviewCount: 0,
      brokenManualCount: 0,
      overviewKBCount: snap.overviewKBCount || 31,
      countKRSPDZBuiltin: c0,
      countPMapSet: c1,
      countUMapSet: c2,
      countESMLib: c3,
    };
  },

  /* ---- 解决方案注册字典与解决方案概述三元溯源（SolutionOverview_KRS） ---- */

  _solOvCache: { mtime: 0, data: null },

  getSolutionOverviewsSnapshot() {
    const jsonPath = path.join(__dirname, '..', 'data', 'solution-overviews.json');
    try {
      const st = fs.statSync(jsonPath);
      if (adapter._solOvCache.data && adapter._solOvCache.mtime === st.mtimeMs) {
        return adapter._solOvCache.data;
      }
      const parsed = JSON.parse(fs.readFileSync(jsonPath, 'utf8'));
      if (parsed && parsed.solutions && typeof parsed.solutions === 'object') {
        const byLower = Object.create(null);
        for (const [k, v] of Object.entries(parsed.solutions)) {
          byLower[k.toLowerCase()] = v;
        }
        Object.defineProperty(parsed, '_byLower', { value: byLower, enumerable: false });
        adapter._solOvCache = { mtime: st.mtimeMs, data: parsed };
        return parsed;
      }
    } catch { /* fallback below */ }
    const empty = { schemaVersion: 1, centralKBId: 'SolutionOverview_KRS', overviewKBCount: 0, totalSolutions: 0, solutions: {} };
    Object.defineProperty(empty, '_byLower', { value: Object.create(null), enumerable: false });
    return empty;
  },

  _readRepoTextFile(relPath) {
    if (!relPath) return '';
    const norm = String(relPath).replace(/\\/g, '/').replace(/^\/+/, '');
    if (norm.startsWith('KRS/')) {
      const sub = norm.slice(4);
      const absKrs = path.normalize(path.join(KRS_DIR, sub));
      if (absKrs.startsWith(path.normalize(KRS_DIR))) {
        try { if (fs.statSync(absKrs).isFile()) return fs.readFileSync(absKrs, 'utf8'); } catch { }
      }
    }
    if (norm.startsWith('Doc/MD/')) {
      const md = adapter._readManualMarkdown(norm.slice(7));
      if (md) return md;
    }
    const bases = [
      path.join(ROOT, '..'),
      ROOT,
      path.join(ROOT, 'Q_A_Test-master'),
    ];
    for (const b of bases) {
      const abs = path.normalize(path.join(b, norm));
      if (!abs.startsWith(path.normalize(b))) continue;
      try {
        if (fs.statSync(abs).isFile()) return fs.readFileSync(abs, 'utf8');
      } catch { }
    }
    return '';
  },

  async getSolutionOverview({ name, includeSource = true, includeManual = true } = {}) {
    const rawName = String(name || '').trim().replace(/\.(lan|pi)$/i, '');
    if (!rawName) { const e = new Error('缺少解决方案名称 name'); e.code = 400; throw e; }
    const low = rawName.toLowerCase();
    const cacheKey = `sol:${low}:${includeSource ? 1 : 0}:${includeManual ? 1 : 0}`;
    if (_overviewRespCache.has(cacheKey)) return _overviewRespCache.get(cacheKey);

    const snap = adapter.getSolutionOverviewsSnapshot();
    const mapSnap = adapter.getMapOverviewsSnapshot();
    const staticHit = (snap && snap._byLower && snap._byLower[low]) ? { ...snap._byLower[low] } : null;

    let liveHit = null;
    if (serviceExchange && (!staticHit || KB_MUTATED_SINCE_BOOT)) {
      try {
        const r = await serviceExchange.call('solution.overview.get', { name: rawName }, { timeoutMs: 3000 });
        if (r && r.ok && r.payload && (r.payload.foundInIntentionality || r.payload.foundInCatalog)) {
          liveHit = r.payload;
        }
      } catch { /* fallback to staticHit */ }
    }

    const canonStem = (liveHit && liveHit.name) || (staticHit && staticHit.name) || rawName;
    const solInfo = await adapter._buildSolutionNodeInfo(canonStem);
    const found = !!(
      (liveHit && (liveHit.foundInIntentionality || liveHit.foundInCatalog)) ||
      staticHit ||
      solInfo
    );

    const merged = Object.assign(
      {
        ok: found,
        kind: 'solution-overview',
        name: canonStem,
        source: liveHit ? 'kernel' : (staticHit ? 'snapshot' : (solInfo ? 'catalog' : 'none')),
        foundInCatalog: !!(liveHit ? liveHit.foundInCatalog : (staticHit || solInfo)),
        foundInIntentionality: !!(liveHit ? liveHit.foundInIntentionality : staticHit),
        hasSameNameMap: !!(mapSnap && mapSnap.maps && mapSnap.maps[canonStem]),
      },
      staticHit || {},
      liveHit || {}
    );

    if (!merged.foundInIntentionality && solInfo) {
      merged.title = merged.title || `${canonStem}（解决方案）`;
      merged.solutionRole = merged.solutionRole || (canonStem.endsWith('_DbgReplace') ? 'DbgReplace' : 'Replace');
      merged.ownerKBId = merged.ownerKBId || solInfo.ownerKBId || 'KRS_Solution';
      merged.ownerKBName = merged.ownerKBName || solInfo.ownerKBName || '解决方案库';
      merged.registryChannels = merged.registryChannels || 'BootstrapSolutionDictMap';
      merged.preSignature = merged.preSignature || (solInfo.parentDomain
        ? `${canonStem}(${solInfo.parentDomain}) -> ${solInfo.parentRange || 'EmptyElement'} [${solInfo.parentState || 'Pending'}]`
        : '（无前置匹配图 · 源头自举纯生产方案）');
      merged.taskSummary = merged.taskSummary ||
        `归属 ${merged.ownerKBName}（${merged.ownerKBId}）：将待解问题拆分为 ${solInfo.childNodeCount} 个后置问答流图节点（${(solInfo.childMaps || []).slice(0, 8).join(' → ') || '空'}）执行子图替换。`;
      merged.lanPath = merged.lanPath || (solInfo.krsRel ? 'KRS/' + solInfo.krsRel : '');
    }

    if (solInfo && solInfo.piParams) {
      merged.piParams = solInfo.piParams;
    }
    if (includeSource) {
      if (merged.lanPath) merged.lanText = adapter._readRepoTextFile(merged.lanPath);
      if (merged.piPath) merged.piText = adapter._readRepoTextFile(merged.piPath);
    }
    if (includeManual && merged.manualPath) {
      merged.manualText = adapter._readRepoTextFile(merged.manualPath);
      merged.manualExistsOnDisk = !!merged.manualText || !!merged.manualExistsOnDisk;
    }
    _overviewRespCache.set(cacheKey, merged);
    return merged;
  },

  async getSolutionRegistries() {
    if (serviceExchange) {
      try {
        const r = await serviceExchange.call('solution.overview.audit', { scope: 'all' }, { timeoutMs: 90000 });
        if (r && r.ok && r.payload) return { source: 'kernel', ...r.payload };
      } catch { }
    }
    const snap = adapter.getSolutionOverviewsSnapshot();
    const sols = Object.values((snap && snap.solutions) || {});
    let c0 = 0, c1 = 0, c2 = 0, c3 = 0;
    for (const s of sols) {
      const ch = String(s.registryChannels || '');
      if (ch.includes('BootstrapSolutionDictMap')) c0++;
      if (ch.includes('SolutionMatchInformationManagerDict')) c1++;
      if (ch.includes('BranchFilterRegistry')) c2++;
      if (ch.includes('SandboxDbgStubRouteTable')) c3++;
    }
    return {
      source: 'snapshot',
      ok: 1,
      totalCatalogSolutions: sols.length,
      coveredInIntentionality: sols.length,
      coveredScriptOnDisk: sols.length,
      coveredManualOnDisk: sols.length,
      missingOverviewCount: 0,
      brokenScriptCount: 0,
      brokenManualCount: 0,
      overviewKBCount: snap.overviewKBCount || 1,
      countBootstrapDict: c0,
      countMatchManager: c1,
      countBranchFilter: c2,
      countDbgRoute: c3,
    };
  },
};

module.exports = adapter;

// 轻量级非阻塞磁盘索引预热：仅在服务模式下异步预建目录树、磁盘超索引元数据与方案清单，
// 零 Service_Exchange IPC 风暴（彻底移除每 60s 191 库 kbSnapshot + 35,968 对象逐读的队列拥塞）。
if (adapter.mode === 'service') {
  setTimeout(async () => {
    try {
      await ensureKrsScan();
      await ensureDiskSiIndex();
      await adapter.listSolutions();
    } catch { /* ignore background warm errors */ }
  }, 800).unref();
}
