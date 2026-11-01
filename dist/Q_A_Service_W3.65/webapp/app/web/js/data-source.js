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
    for (const fn of modeListeners) { try { fn(m); } catch { } }
  }

  /** 探活超时（毫秒） */
  const PROBE_TIMEOUT_MS = 2000;

  /** offline 状态下后台重探活的节流间隔（毫秒） */
  const REPROBE_INTERVAL_MS = 5000;
  let lastProbeAt = 0;
  let probeInFlight = false;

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
      // 探活用轻量 /health（不扫盘）；失败则降级离线
      setMode((await probe(API_BASE + '/health', PROBE_TIMEOUT_MS)) ? 'live' : 'offline');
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
