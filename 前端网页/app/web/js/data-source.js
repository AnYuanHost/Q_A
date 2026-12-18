/**
 * 庞杂系统 · 内核控制台 — 数据源层
 *
 * 为整个前端提供统一的数据访问入口，内置自动降级：
 *
 *   1. live    —— 后端在线：fetch /api/v1/*（实时扫描真实 KRS 目录）
 *   2. offline —— 后端不可达或 file:// 直开：读取 offline-data.js 内嵌快照，功能完全一致
 *
 * 说明：第三级"内核插件接口"由后端 kernel-adapter 承载（KERNEL_MODE=kernel 时
 *       仍以 /api/v1/* 对外），故前端本层只需处理上面两级，内核接入时页面零改动。
 *
 * 判定逻辑：
 *   - 页面以 file:// 打开            → 直接 offline（浏览器不允许跨协议请求）
 *   - 页面经 http(s) 打开            → 先探活 /api/v1/health（2s 超时），成功为 live，失败降级 offline
 *
 * 对上层（app.js）暴露的接口与 REST 契约一一对应，上层无需感知当前处于哪种模式。
 */
'use strict';

const DataSource = (() => {
  /** live 模式的 API 根路径 */
  const API_BASE = '/api/v1';

  /** 当前模式：'live' | 'offline' */
  let mode = 'offline';

  /** 模式变更订阅（live⇄offline 切换即通知——UI 据此重绘徽标/重取数据） */
  const modeListeners = new Set();
  function setMode(m) {
    if (mode === m) return;
    mode = m;
    // 掉到离线就开一条独立的重探通道：此前只有「恰好又有取数动作」才会重探
    // （maybeReprobe 挂在 get() 里），用户停在页面上不动就永远停在 OFFLINE。
    // 后端冷启动（首次解包要过一遍杀毒扫描，可达一分钟）或重启，都会正好
    // 撞上这个坑——页面必须能自己爬回来，而不是等用户点一下。
    if (m === 'offline') startOfflineWatch();
    for (const fn of modeListeners) { try { fn(m); } catch { } }
  }

  /** 离线期的独立重探器：探到即回升 LIVE，交给 onModeChange 订阅者刷新数据 */
  let offlineTimer = null;
  function startOfflineWatch() {
    if (offlineTimer || location.protocol === 'file:') return;
    offlineTimer = setInterval(async () => {
      if (mode === 'live') { clearInterval(offlineTimer); offlineTimer = null; return; }
      if (probeInFlight) return;
      probeInFlight = true;
      try {
        if (await probe(API_BASE + '/health', PROBE_TIMEOUT_MS)) setMode('live');
      } finally { probeInFlight = false; }
    }, REPROBE_INTERVAL_MS);
  }

  /** 探活超时（毫秒）。
   * 不能设成 1-2s：后端启动瞬间可能正在做同步磁盘/进程枚举（实测空闲 1.4s、
   * 系统繁忙时可达数秒），这段时间后端进程活着但答不出话。超时太紧会把
   * 「忙」误判成「没在跑」，页面直接掉进离线快照。 */
  const PROBE_TIMEOUT_MS = 6000;

  /** 首次探活的重试退避（毫秒）：冷启动空窗几乎都在前几秒，退避重试比
   * 直接降级更贴近真实状态。全部失败才认定离线。 */
  const PROBE_RETRY_DELAYS = [400, 1200];

  /** offline 状态下后台重探活的节流间隔（毫秒） */
  const REPROBE_INTERVAL_MS = 3000;
  /** 数据接口上限：超过即按网络层失败降级。
   *  要远大于最慢的合法路径（冷启动首次 /solutions 曾经 60s+），
   *  否则「慢」会被误判成「断」，反而把可用数据换成快照。 */
  const API_TIMEOUT_MS = 90000;
  let lastProbeAt = 0;
  let probeInFlight = false;

  /** 带退避重试的探活：任意一次成功即算在线 */
  async function probeWithRetry() {
    if (await probe(API_BASE + '/health', PROBE_TIMEOUT_MS)) return true;
    for (const d of PROBE_RETRY_DELAYS) {
      await new Promise((r) => setTimeout(r, d));
      if (await probe(API_BASE + '/health', PROBE_TIMEOUT_MS)) return true;
    }
    return false;
  }

  /** 后台重探活：不阻塞当前离线取数，探活成功即回升 live */
  function maybeReprobe() {
    if (location.protocol === 'file:' || probeInFlight) return;
    if (Date.now() - lastProbeAt < REPROBE_INTERVAL_MS) return;
    lastProbeAt = Date.now();
    probeInFlight = true;
    probe(API_BASE + '/health', PROBE_TIMEOUT_MS)
      .then((ok) => { if (ok) setMode('live'); })
      .finally(() => { probeInFlight = false; });
  }

  /** ---------- 基础请求 ---------- */

  /** 带超时的 fetch 探活 */
  async function probe(url, timeoutMs) {
    const ctrl = new AbortController();
    const timer = setTimeout(() => ctrl.abort(), timeoutMs);
    try {
      const r = await fetch(url, { signal: ctrl.signal });
      return r.ok;
    } catch {
      return false;
    } finally {
      clearTimeout(timer);
    }
  }

  /** live 模式统一请求：返回 data 字段。
   *  fetch 抛错 = 网络层失败（后端不可达/连接中断）→ 触发降级；
   *  服务端已应答但 !r.ok/!j.ok = 业务错误（超时/参数错误）→ 带 apiError
   *  标记上抛，连接未断不降级。
   *
   *  **必须有超时**：探活有 6s 上限，数据接口以前没有——后端「活着但答不出」
   *  （事件循环被占、daemon 卡住、内核初始化）时 fetch 会一直挂着，
   *  get() 永远等不到 reject，也就永远没机会降级到离线快照：
   *  页面一直转圈，徽标却还是 LIVE，用户看到的就是「无法从后端获取服务」。
   *  超时按网络层失败处理（非 apiError），交给 get() 降级。 */
  async function apiGet(pathname, init) {
    const ctrl = new AbortController();
    const timer = setTimeout(() => ctrl.abort(), API_TIMEOUT_MS);
    let r;
    try {
      r = await fetch(API_BASE + pathname, Object.assign({ signal: ctrl.signal }, init || {}));
      // 头已回、体卡住时 abort 会在读体阶段抛错——这里不能把它当成「坏 JSON」
      // 吞掉（那会被标成 apiError 从而不降级），必须原样上抛走网络层失败。
      let j;
      try {
        j = await r.json();
      } catch (e2) {
        if (e2 && e2.name === 'AbortError') throw e2;
        j = { ok: false, error: 'bad json' };
      }
      if (!r.ok || !j.ok) {
        const e = new Error(j.error || `HTTP ${r.status}`);
        e.apiError = true;
        throw e;
      }
      return j.data;
    } finally {
      clearTimeout(timer);
    }
  }

  /** ---------- offline 模式：离线快照的字段映射 ---------- */

  const snap = () => window.QA_OFFLINE_DATA || null;
  let offlineLoadPromise = null;

  /** 按需懒加载 offline-data.js（11.8MB）：在线 live 模式完全跳过下载与语法解析，
   *  仅在 file:// 直开或后端不可达降级 offline 时动态注入加载一次。 */
  function ensureOfflineSnapshot() {
    if (window.QA_OFFLINE_DATA) return Promise.resolve(window.QA_OFFLINE_DATA);
    if (offlineLoadPromise) return offlineLoadPromise;
    if (typeof document === 'undefined') return Promise.resolve(null);
    offlineLoadPromise = new Promise((resolve, reject) => {
      const s = document.createElement('script');
      s.src = 'js/offline-data.js';
      s.async = true;
      s.onload = () => resolve(window.QA_OFFLINE_DATA || null);
      s.onerror = () => {
        offlineLoadPromise = null;
        reject(new Error('离线快照未加载（offline-data.js 缺失）'));
      };
      (document.head || document.documentElement).appendChild(s);
    });
    return offlineLoadPromise;
  }

  const OFFLINE_GETTERS = {
    '/status': () => Object.assign({ mode: 'offline' }, snap().status),
    '/superindex': (query) => {
      const limit = Number(/limit=(\d+)/.exec(query || '')?.[1] || 50);
      return snap().superIndex.slice(0, Math.max(1, Math.min(limit, 500)));
    },
    '/superindex/:id': (query, id) => {
      const hit = snap().superIndex.find((x) => x.superIndex === Number(id));
      if (!hit) throw new Error(`super index ${id} 不存在（离线快照内）`);
      // 序偶数据随各知识库条目分发（跨库引用也能命中）
      const kd = snap().kbasesData || {};
      for (const base of Object.values(kd)) {
        const e = (base.entries || []).find((x) => x.si === Number(id));
        if (e && e.pairs) return { ...hit, name: e.name, pairs: e.pairs };
      }
      return hit; // 快照不含文件头 HEX（需读盘），字段缺失由渲染层兼容
    },
    '/solutions': () => snap().solutions || [],
    '/solutions/source': (query) => {
      const q = new URLSearchParams(query || '');
      const raw = String(q.get('stem') || q.get('name') || '').trim().replace(/\.(lan|pi)$/i, '').toLowerCase();
      const all = snap().solutions || [];
      let lan = null, pi = null;
      for (const s of all) {
        const fn = String(s.file || '');
        const st = fn.replace(/\.(lan|pi)$/i, '').toLowerCase();
        if (st !== raw) continue;
        if (/\.lan$/i.test(fn)) lan = s.source != null ? s.source : null;
        else if (/\.pi$/i.test(fn)) pi = s.source != null ? s.source : null;
      }
      return { stem: raw, lan, pi, hasLan: lan != null, hasPi: pi != null };
    },
    '/solutions/graphs': () => snap().solutionGraphs || { items: [], edges: [] },
    '/solutions/owners': () => snap().solutionOwners || { total: 0, owned: 0, missing: [], conflictCount: 0, conflicts: [], orphanOwners: [], rows: [] },
    '/domains': () => snap().domains || [],
    '/polling': () => snap().polling,
    '/inspect': () => snap().inspect,
    '/cases': () => snap().kernelCases || [],
    '/issues': () => snap().issues || { sections: [], items: [] },
    '/names': () => snap().names || { names: {}, count: 0 },
    '/kbases': () => snap().kbases || [],
    '/kbases/depend': () => snap().kbDepend || {
      available: false,
      kinds: [
        { key: 'intent', label: '意向性依赖', desc: '意向性对象引用了其他库的对象' },
        { key: 'script', label: '脚本语言依赖', desc: '解决方案使用了其他库提供的映射' },
      ],
      items: [], edges: [],
      stats: { libs: 0, judged: 0, intent: 0, script: 0, both: 0, bothEdges: 0, edges: 0, unmatched: [] },
    },
    '/kbases/categories': () => snap().kbCategories || { source: 'offline', total: 0, categorized: 0, items: [] },
    '/kbases/category-check': () => { throw new Error('离线模式不支持在线界限裁决（需启动内核 category.check）'); },
    '/kbases/lifecycle': () => snap().kbLifecycle || {
      source: 'offline', total: 0, mounted: 0, seeds: 0, localized: 0, routeConfig: {}, entries: [],
    },
    '/kbases/object': (query) => {
      const q = new URLSearchParams(query || '');
      const si = Number(q.get('si'));
      const kd = snap().kbasesData || {};
      for (const base of Object.values(kd)) {
        const e = (base.entries || []).find((x) => Number(x.si) === si);
        if (e && e.pairs) return { source: 'offline', si, name: e.name || e.label || null, size: e.size || 0, pairs: e.pairs };
      }
      throw new Error(`对象 SI ${si} 详情未收录于离线快照`);
    },
    '/kbases/:id': (query, id) => {
      const d = snap().kbasesData && snap().kbasesData[id];
      if (!d) throw new Error(`知识库 ${id} 不存在（离线快照内）`);
      if (!d.names && snap().names && snap().names.names) {
        return Object.assign({ names: snap().names.names }, d);
      }
      return d;
    },
    '/maps': () => snap().mapOverviews || { schemaVersion: 1, totalMaps: 0, maps: {} },
    '/maps/searchers': () => {
      const mo = snap().mapOverviews || { maps: {} };
      const list = Object.values(mo.maps || {});
      return {
        source: 'offline',
        ok: 1,
        totalRegisteredMaps: list.length,
        coveredInIntentionality: list.length,
        overviewKBCount: mo.overviewKBCount || 31,
      };
    },
    '/maps/overview': (query) => {
      const q = new URLSearchParams(query || '');
      const name = String(q.get('name') || '').trim();
      const mo = (snap().mapOverviews && snap().mapOverviews.maps) || {};
      const soMap = (snap().solutionOverviews && snap().solutionOverviews.solutions) || {};
      const soHitKey = Object.keys(soMap).find((k) => k.toLowerCase() === name.toLowerCase());
      const soHit = soHitKey ? soMap[soHitKey] : null;
      if (mo[name]) {
        return Object.assign({
          source: 'offline',
          kind: 'kernel-map',
          isRegisteredMap: true,
          foundInIntentionality: true,
          hasSolutionOverview: !!soHit,
          solutionStem: soHit ? soHit.name : '',
        }, mo[name]);
      }
      const hit = (snap().solutions || []).find((s) => (s.stem || s.file || s.name || '').replace(/\.(lan|pi)$/i, '') === name);
      if (soHit || hit) {
        const base = (hit && hit.base) || {};
        return {
          source: 'offline',
          kind: 'inspired-solution',
          isRegisteredMap: false,
          foundInIntentionality: !!soHit,
          hasSolutionOverview: true,
          solutionStem: (soHit && soHit.name) || name,
          name,
          title: (soHit && soHit.title) || `${name}（启发性子问题 · 解决方案）`,
          providerKBId: (soHit && soHit.ownerKBId) || base.dir || base.baseId || (hit && (hit.ownerId || hit.dir)) || 'KRS_Solution',
          providerKBName: (soHit && soHit.ownerKBName) || base.baseName || (hit && (hit.ownerName || hit.owner || hit.dir)) || '解决方案库',
          searcherChannels: (soHit && soHit.registryChannels) || 'BootstrapSolutionDictMap',
          domainSet: 'SolutionGraph1',
          rangeSet: 'SolutionGraph2',
          domainElements: (soHit && soHit.inputElements) || '由前置问答流图（图 1）声明待替换父问题输入参数槽',
          rangeElements: (soHit && soHit.outputElements) || '由后置问答流图（图 2）子任务链收敛产出输出参数槽',
          taskSummary: (soHit && soHit.taskSummary) || `启发性子问题节点：由自举字典匹配解决方案「${name}」执行子图替换。`,
          taskMechanism: (soHit && soHit.decompositionFlow) || `离线快照模式；归属知识库：${base.baseName || (hit && (hit.ownerName || hit.dir)) || 'KRS_Solution'}。`,
          solution: { stem: (soHit && soHit.name) || name, ownerKBId: (soHit && soHit.ownerKBId) || base.dir || '', ownerKBName: (soHit && soHit.ownerKBName) || base.baseName || '', krsRel: (hit && hit.krsRel) || '' },
        };
      }
      return { source: 'offline', kind: 'unknown', isRegisteredMap: false, foundInIntentionality: false, hasSolutionOverview: false, name };
    },
    '/solutions/overviews': () => snap().solutionOverviews || { schemaVersion: 1, totalSolutions: 0, solutions: {} },
    '/solutions/registries': () => {
      const so = snap().solutionOverviews || { solutions: {} };
      const list = Object.values(so.solutions || {});
      return {
        source: 'offline',
        ok: 1,
        totalCatalogSolutions: list.length,
        coveredInIntentionality: list.length,
        overviewKBCount: so.overviewKBCount || 1,
      };
    },
    '/solutions/overview': (query) => {
      const q = new URLSearchParams(query || '');
      const rawName = String(q.get('name') || '').trim().replace(/\.(lan|pi)$/i, '');
      const soMap = (snap().solutionOverviews && snap().solutionOverviews.solutions) || {};
      const moMap = (snap().mapOverviews && snap().mapOverviews.maps) || {};
      const hitKey = Object.keys(soMap).find((k) => k.toLowerCase() === rawName.toLowerCase());
      if (hitKey && soMap[hitKey]) {
        const rec = soMap[hitKey];
        const solFiles = (snap().solutions || []).filter((s) => String((s.stem || s.file || s.name || '')).replace(/\.(lan|pi)$/i, '').toLowerCase() === rawName.toLowerCase());
        const lanEntry = solFiles.find((s) => /\.lan$/i.test(s.file || s.name || ''));
        const piEntry = solFiles.find((s) => /\.pi$/i.test(s.file || s.name || ''));
        return Object.assign({
          ok: true,
          source: 'offline',
          kind: 'solution-overview',
          foundInCatalog: true,
          foundInIntentionality: true,
          hasSameNameMap: !!moMap[rec.name],
          lanText: (lanEntry && lanEntry.source) || '',
          piText: (piEntry && piEntry.source) || '',
        }, rec);
      }
      return { ok: false, source: 'offline', kind: 'unknown', foundInCatalog: false, foundInIntentionality: false, name: rawName };
    },
  };

  /** 离线路由：把 pathname 匹配到 OFFLINE_GETTERS 的键（精确路由优先于动态段） */
  function offlineGet(pathnameWithQuery) {
    const [pathname, search = ''] = pathnameWithQuery.split('?');
    const data = snap();
    if (!data) throw new Error('离线快照未加载（offline-data.js 缺失）');

    if (Object.prototype.hasOwnProperty.call(OFFLINE_GETTERS, pathname)) {
      return OFFLINE_GETTERS[pathname](search);
    }

    // /superindex/123 形式的动态段
    const m = /^\/superindex\/(\d+)$/.exec(pathname);
    if (m) return OFFLINE_GETTERS['/superindex/:id'](search, m[1]);

    // /kbases/<id> 动态段（已排除 /kbases/depend 与 /kbases/object）
    const km = /^\/kbases\/([^/]+)$/.exec(pathname);
    if (km) return OFFLINE_GETTERS['/kbases/:id'](search, decodeURIComponent(km[1]));

    throw new Error(`离线模式暂不支持接口 ${pathname}`);
  }

  /** ---------- 对外 API（与 REST 契约同形） ---------- */

  return {
    /** 当前数据模式 */
    get mode() { return mode; },

    /** 初始化探测：决定 live / offline，返回最终模式 */
    async init() {
      if (location.protocol === 'file:') {
        await ensureOfflineSnapshot().catch(() => null);
        setMode('offline');
        return mode;
      }
      // 探活用轻量 /health（不扫盘）：冷启动空窗期带退避重试，避免一次抖动锁死离线
      const ok = await probeWithRetry();
      if (!ok) await ensureOfflineSnapshot().catch(() => null);
      setMode(ok ? 'live' : 'offline');
      return mode;
    },

    /** GET 任意契约路径，自动选择 live / offline。
     *  降级只发生在网络层失败（后端真实断连）；离线期间后台周期重探
     *  /health，后端恢复即自动回升 live——单次抖动不再永久锁死离线。 */
    async get(pathname) {
      if (mode === 'live') {
        try { return await apiGet(pathname); }
        catch (e) {
          if (e.apiError) throw e;
          await ensureOfflineSnapshot().catch(() => null);
          setMode('offline');
          throw new Error('后端连接中断，已降级为离线快照');
        }
      }
      maybeReprobe();
      await ensureOfflineSnapshot().catch(() => null);
      return offlineGet(pathname);
    },

    /** POST 写操作接口（需在线 live 模式，业务错误原样抛出不触发离线降级） */
    async post(pathname, body) {
      if (mode !== 'live') {
        maybeReprobe();
        throw new Error('当前处于离线快照模式，请启动后端与内核服务（start-all.cmd）后执行该操作');
      }
      try {
        return await apiGet(pathname, {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify(body || {}),
        });
      } catch (e) {
        if (e.apiError) throw e;
        setMode('offline');
        throw new Error('后端连接中断，已降级为离线快照');
      }
    },

    /** 订阅模式变更（live⇄offline）：fn(mode)；返回退订函数 */
    onModeChange(fn) {
      modeListeners.add(fn);
      return () => modeListeners.delete(fn);
    },
  };
})();
