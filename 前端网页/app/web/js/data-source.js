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
   *  标记上抛，连接未断不降级。 */
  async function apiGet(pathname, init) {
    const r = await fetch(API_BASE + pathname, init);
    const j = await r.json().catch(() => ({ ok: false, error: 'bad json' }));
    if (!r.ok || !j.ok) {
      const e = new Error(j.error || `HTTP ${r.status}`);
      e.apiError = true;
      throw e;
    }
    return j.data;
  }

  /** ---------- offline 模式：离线快照的字段映射 ---------- */

  const snap = () => window.QA_OFFLINE_DATA || null;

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
    '/solutions': () => snap().solutions,
    '/domains': () => snap().domains,
    '/polling': () => snap().polling,
    '/inspect': () => snap().inspect,
    '/cases': () => snap().kernelCases,
    '/kbases': () => snap().kbases || [],
    '/kbases/:id': (query, id) => {
      const d = snap().kbasesData && snap().kbasesData[id];
      if (!d) throw new Error(`知识库 ${id} 不存在（离线快照内）`);
      return d;
    },
  };

  /** 离线路由：把 pathname 匹配到 OFFLINE_GETTERS 的键 */
  function offlineGet(pathnameWithQuery) {
    const [pathname, search = ''] = pathnameWithQuery.split('?');
    const data = snap();
    if (!data) throw new Error('离线快照未加载（offline-data.js 缺失）');

    // /superindex/123 形式的动态段
    const m = /^\/superindex\/(\d+)$/.exec(pathname);
    if (m) return OFFLINE_GETTERS['/superindex/:id'](search, m[1]);

    // /kbases/<id> 动态段
    const km = /^\/kbases\/(.+)$/.exec(pathname);
    if (km) return OFFLINE_GETTERS['/kbases/:id'](search, decodeURIComponent(km[1]));

    const getter = OFFLINE_GETTERS[pathname] || OFFLINE_GETTERS['/status'];
    return getter(search);
  }

  /** ---------- 对外 API（与 REST 契约同形） ---------- */

  return {
    /** 当前数据模式 */
    get mode() { return mode; },

    /** 初始化探测：决定 live / offline，返回最终模式 */
    async init() {
      if (location.protocol === 'file:') {
        setMode('offline');
        return mode;
      }
      // 探活用轻量 /health（不扫盘）：冷启动空窗期带退避重试，避免一次抖动锁死离线
      setMode((await probeWithRetry()) ? 'live' : 'offline');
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
          setMode('offline');
          throw new Error('后端连接中断，已降级为离线快照');
        }
      }
      maybeReprobe();
      return offlineGet(pathname);
    },

    /** 订阅模式变更（live⇄offline）：fn(mode)；返回退订函数 */
    onModeChange(fn) {
      modeListeners.add(fn);
      return () => modeListeners.delete(fn);
    },
  };
})();
