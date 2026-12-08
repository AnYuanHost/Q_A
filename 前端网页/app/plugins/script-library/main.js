/**
 * 脚本库（Node 侧）：已归档方案浏览/执行/重载/打包。
 *   list({context})                 → ws.sol.list
 *   routes()                        → ws.route.list     → {routes:[{op,archiveSI,flags}]}
 *   call({op,params})               → 通用 svc.call     → 执行路由解法
 *   tail({since})                   → ws.debug.tail     → 调试区增量
 *   compile({context,lan,pi})       → ws.sol.compile
 *   archive({context,lan,pi,name})  → ws.sol.archive
 *   registerRoute({op,archiveSI})   → ws.route.register
 *   source({name})                  → 读 KRS_Solution/<name>.lan/.pi
 *   save({name,lan,pi})             → 写回源文件（LF/无BOM）
 *   pack({context,archiveSI})       → ws.sol.pack
 */
'use strict';

const fs = require('fs');
const path = require('path');
const svc = require('../../server/service-exchange.js');
const adapter = require('../../server/kernel-adapter.js');

const ROOT = path.join(__dirname, '..', '..', '..');
const KRS_CANDIDATES = [
  process.env.KRS_DIR,
  path.join(ROOT, 'Q_A_Test-master', 'KRS'),
  path.join(ROOT, '..', 'KRS'),
].filter(Boolean);
const KRS = KRS_CANDIDATES.find((p) => {
  try { return fs.statSync(p).isDirectory(); } catch { return false; }
}) || KRS_CANDIDATES[KRS_CANDIDATES.length - 1];
const SRC_DIR = path.normalize(path.join(KRS, 'Data', 'KRS_Solution'));

const SAFE_STEM_RE = /^[A-Za-z0-9_\u4e00-\u9fa5.-]+$/;

function resolveSrcFile(name, ext) {
  const raw = String(name || '').trim().replace(/\.(lan|pi)$/i, '');
  if (!raw || raw.includes('..') || !SAFE_STEM_RE.test(raw)) {
    const e = new Error('非法脚本名称：仅允许字母、数字、中文、下划线、点与连字符');
    e.code = 400;
    throw e;
  }
  const target = path.normalize(path.join(SRC_DIR, raw + ext));
  if (!target.startsWith(SRC_DIR + path.sep)) {
    const e = new Error('非法脚本路径');
    e.code = 403;
    throw e;
  }
  return target;
}

function readSrc(name, ext) {
  const file = resolveSrcFile(name, ext);
  try { return fs.readFileSync(file, 'utf8'); }
  catch { return ''; }
}
function writeSrc(name, ext, text) {
  const file = resolveSrcFile(name, ext);
  // LF + 无 BOM（与 .lan/.pi 编译约定一致）
  const t = String(text || '').replace(/\r\n/g, '\n').replace(/^\uFEFF/, '');
  fs.mkdirSync(SRC_DIR, { recursive: true });
  fs.writeFileSync(file, t, 'utf8');
}

const _wsCache = new Map();
const WS_TTL_MS = 3000;

function invalidateLocal() {
  _wsCache.clear();
  try { adapter.invalidate(); } catch { }
}

async function callWs(op, params, cacheKey) {
  if (cacheKey) {
    const hit = _wsCache.get(cacheKey);
    if (hit && Date.now() - hit.at < WS_TTL_MS) return hit.value;
    if (hit && hit.inflight) return hit.inflight;
  }
  const run = async () => {
    const r = adapter.mode === 'service'
      ? await adapter.serviceCall(op, params, { timeoutMs: 25000 })
      : await svc.call(op, params, { timeoutMs: 25000 });
    if (!r || !r.ok) { const e = new Error((r && r.err) || op + ' 失败'); e.code = 502; throw e; }
    if (cacheKey) _wsCache.set(cacheKey, { at: Date.now(), value: r.payload });
    return r.payload;
  };
  if (!cacheKey) return run();
  const p = run().finally(() => {
    const cur = _wsCache.get(cacheKey);
    if (cur && cur.inflight === p) delete cur.inflight;
  });
  _wsCache.set(cacheKey, { at: 0, value: null, inflight: p });
  return p;
}

module.exports = {
  activate() {
    return {
      commands: {
        async list({ context, refresh } = {}) {
          const ctx = Number(context) || 7;
          if (refresh) _wsCache.delete('list:' + ctx);
          return callWs('ws.sol.list', { context: ctx }, 'list:' + ctx);
        },
        async routes({ refresh } = {}) {
          if (refresh) _wsCache.delete('routes');
          return callWs('ws.route.list', {}, 'routes');
        },
        async call({ op, params } = {}) {
          if (!op) { const e = new Error('op 不能为空'); e.code = 400; throw e; }
          const r = await svc.call(op, params || {}, { timeoutMs: 60000 });
          return r.payload;
        },
        async tail({ since } = {}) {
          return callWs('ws.debug.tail', { since: Number(since) || 0 });
        },
        async compile({ context, lan, pi } = {}) {
          return callWs('ws.sol.compile', { context: Number(context) || 7, lan, pi });
        },
        async archive({ context, lan, pi, name } = {}) {
          if (!name) { const e = new Error('name 不能为空'); e.code = 400; throw e; }
          resolveSrcFile(name, '.lan');
          const res = await callWs('ws.sol.archive', {
            context: Number(context) || 7, lan, pi, name });
          invalidateLocal();
          return res;
        },
        async registerRoute({ op, archiveSI } = {}) {
          if (!op || !archiveSI) { const e = new Error('op/archiveSI 必填'); e.code = 400; throw e; }
          const res = await callWs('ws.route.register', {
            op, archiveSI: Number(archiveSI), flags: 0 });
          _wsCache.delete('routes');
          return res;
        },
        async source({ name } = {}) {
          if (!name) { const e = new Error('name 不能为空'); e.code = 400; throw e; }
          return { lan: readSrc(name, '.lan'), pi: readSrc(name, '.pi') };
        },
        async save({ name, lan, pi } = {}) {
          if (!name) { const e = new Error('name 不能为空'); e.code = 400; throw e; }
          writeSrc(name, '.lan', lan);
          writeSrc(name, '.pi', pi);
          invalidateLocal();
          return { saved: true, name };
        },
        async pack({ context, archiveSI } = {}) {
          const params = { context: Number(context) || 7 };
          if (archiveSI) params.archiveSI = Number(archiveSI);
          const res = await callWs('ws.sol.pack', params);
          invalidateLocal();
          return res;
        },
      },
    };
  },
};
