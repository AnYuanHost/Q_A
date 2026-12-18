/**
 * 工作区「知识库」标签页 —— 生命周期管理 + 意向性对象增删改查
 *
 * 三栏：知识库（含未登记库目录）→ 意向性对象 → 对象详情/槽编辑。
 * 生命周期：新建(初始化地址→建库+登记+挂载) / 注销(解除登记) / 加载(登记或挂载)。
 * 对象操作：新建对象 / 删除对象 / 置槽材料 / 删槽。
 * 数据源：POST /api/v1/svc → service-exchange → daemon 宿主 op
 *   （assist.kb.create/load/unregister、kbase.dirs、kb.obj.*、kbase.object(s)）。
 */
(function () {
  'use strict';

  const $ = (s, r = document) => r.querySelector(s);
  const esc = (s) => String(s == null ? '' : s).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
  const fmtKB = (n) => (n == null ? '—' : n < 1024 ? n + ' B' : (n / 1024).toFixed(1) + ' KB');

  let inited = false;
  let bases = [];
  let selBase = null;
  let selEntry = null;
  let curEntries = [];
  let objDetail = null;   // 当前选中对象的 {si,name,pairs:[{q,m:{t,v}}]}
  let mtCache = new Map(); // 质性SI→质料类型码（MaterialType_KRS 标注查询缓存）
  let editIdx = -1;       // 正在编辑的属性行（-1 无 / 索引 / 'new'）
  let siNames = new Map();   // SI→中文名（当前详情批次解析结果）
  let siNameCache = new Map(); // SI→名称（跨详情缓存；''=未解析）
  let segCtxCache = new Map(); // 段(高16位)→语境SI（定位跨库SI所属库）
  let remoteStack = [];      // 跨库对象详情栈 [{si,ctx,detail,entry}]——引用对象逐级查看/返回
  let descMap = new Map();   // SI→描述（当前库《意向性对象手册.md》解析结果）

  async function svcCall(op, params) {
    const r = await fetch('/api/v1/svc', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ op, params: params || {} }),
    });
    const j = await r.json().catch(() => ({ ok: false, error: 'bad json' }));
    if (!r.ok || !j.ok) throw new Error(j.error || `HTTP ${r.status}`);
    if (j.data && j.data.ok === false) throw new Error(j.data.err || op + ' failed');
    return j.data || {};
  }
  async function apiGet(p) {
    const r = await fetch('/api/v1' + p);
    const j = await r.json();
    if (!j.ok) throw new Error(j.error || 'HTTP ' + r.status);
    return j.data;
  }

  const status = (m) => {
    if (window.QAPluginHost) QAPluginHost.status(m);
    else if (window.Workbench) Workbench.setStatus(m);
  };

  function shell() {
    const root = $('#browse-root');
    if (!root) return null;
    const initL = window.QAFold ? window.QAFold.get('br.left', false) : false;
    const initR = window.QAFold ? window.QAFold.get('br.right', false) : false;
    root.innerHTML =
      '<div class="browse-grid' + (initL ? ' is-left-collapsed' : '') + (initR ? ' is-right-collapsed' : '') + '" id="br-grid">' +
      '  <div class="intent-col br-col-left">' +
      '    <div class="intent-toolbar"><span class="ide-hint" id="br-stat" style="margin-bottom:0">知识库</span>' +
      '      <input class="plug-input plug-input-sm" id="br-base-q" placeholder="筛选库名/目录" style="max-width:110px" />' +
      '      <button class="ws-btn ws-btn-small" id="br-new">新建</button>' +
      '      <button class="ws-btn ws-btn-small" id="br-refresh">刷新</button>' +
      '      <button class="qa-fold-btn qa-fold-icon" id="br-fold-left" type="button" style="margin-left:auto" title="收起知识库列表栏">«</button></div>' +
      '    <div class="ide-list" id="br-bases" style="max-height:none"></div>' +
      '  </div>' +
      '  <div class="intent-col br-col-mid">' +
      '    <div class="intent-toolbar">' +
      '      <button class="qa-fold-btn is-folded" id="br-open-left" type="button"' + (initL ? '' : ' hidden') + ' title="展开知识库列表栏">» 知识库</button>' +
      '      <span class="ide-hint" id="br-obj-stat" style="margin-bottom:0">对象</span>' +
      '      <button class="ws-btn ws-btn-small" id="br-obj-new" title="在当前知识库中新建意向性对象">+对象</button>' +
      '      <input class="plug-input plug-input-sm" id="br-obj-q" placeholder="过滤 si/名" style="max-width:140px" />' +
      '      <button class="qa-fold-btn is-folded" id="br-open-right" type="button" style="margin-left:auto"' + (initR ? '' : ' hidden') + ' title="展开右侧对象属性栏">属性栏 «</button></div>' +
      '    <div class="ide-list" id="br-objects" style="max-height:none"></div>' +
      '  </div>' +
      '  <div class="intent-col br-col-right">' +
      '    <div class="intent-toolbar"><span class="ide-hint" style="margin-bottom:0">属性栏</span>' +
      '      <button class="qa-fold-btn qa-fold-icon" id="br-fold-right" type="button" style="margin-left:auto" title="收起右侧属性栏">»</button></div>' +
      '    <div id="br-detail" style="display:flex;flex-direction:column;flex:1;min-height:0;overflow:auto"></div>' +
      '  </div>' +
      '</div>';
    const grid = root.querySelector('#br-grid');
    const openL = root.querySelector('#br-open-left');
    const openR = root.querySelector('#br-open-right');
    const setLeft = (folded) => {
      grid.classList.toggle('is-left-collapsed', folded);
      if (openL) openL.hidden = !folded;
      if (window.QAFold) window.QAFold.set('br.left', folded);
    };
    const setRight = (folded) => {
      grid.classList.toggle('is-right-collapsed', folded);
      if (openR) openR.hidden = !folded;
      if (window.QAFold) window.QAFold.set('br.right', folded);
    };
    root.querySelector('#br-fold-left').addEventListener('click', () => setLeft(true));
    root.querySelector('#br-open-left').addEventListener('click', () => setLeft(false));
    root.querySelector('#br-fold-right').addEventListener('click', () => setRight(true));
    root.querySelector('#br-open-right').addEventListener('click', () => setRight(false));
    root.querySelector('#br-refresh').addEventListener('click', load);
    root.querySelector('#br-new').addEventListener('click', kbCreate);
    root.querySelector('#br-obj-new').addEventListener('click', objCreate);
    root.querySelector('#br-base-q').addEventListener('input', renderBases);
    root.querySelector('#br-obj-q').addEventListener('input', renderObjects);
    root.querySelector('#br-bases').addEventListener('click', (ev) => {
      const opEl = ev.target.closest('.kb-op[data-i]');
      if (opEl) {
        ev.stopPropagation();
        const b = bases[Number(opEl.dataset.i)];
        if (!b) return;
        if (opEl.dataset.op === 'unreg') kbUnregister(b);
        else if (opEl.dataset.op === 'merge') kbMerge(b);
        else kbLoad(b);
        return;
      }
      const itemEl = ev.target.closest('.ide-item[data-i]');
      if (itemEl) {
        const b = bases[Number(itemEl.dataset.i)];
        if (b) openBase(b);
      }
    });
    root.querySelector('#br-objects').addEventListener('click', (ev) => {
      const d = ev.target.closest('[data-id]');
      if (!d) return;
      selEntry = curEntries.find((x) => String(x.id) === d.dataset.id) || null;
      objDetail = null; editIdx = -1;
      renderObjects(); openDetail();
    });
    return root;
  }

  /* ── 生命周期操作 ── */

  async function kbCreate() {
    const folder = prompt('初始化地址（后端文件夹，相对 daemon 运行目录，如 ../../KRS/MyKb_KRS）：', '../../KRS/MyKb_KRS');
    if (!folder) return;
    const name = prompt('知识库名称（留空取目录名）：', '') ||
      folder.replace(/[\\/]+$/, '').split(/[\\/]/).pop();
    try {
      status('新建知识库中……');
      const r = await svcCall('assist.kb.create', { name, folder });
      status(`登记完成：${name}（SI ${r.payload && r.payload.entry}）`);
      await load();
    } catch (e) { status('新建失败：' + e.message); }
  }

  async function kbUnregister(b) {
    if (!confirm(`解除登记「${b.name || b.dir}」(${b.entry})？\n解除后重启不再加载；库文件夹保留不删。`)) return;
    try {
      await svcCall('assist.kb.unregister', { entry: Number(b.entry) });
      status(`已注销：${b.name || b.dir}`);
      await load();
    } catch (e) { status('注销失败：' + e.message); }
  }

  async function kbLoad(b) {
    try {
      const params = b.registered ? { entry: Number(b.entry) } : { folder: b.folder };
      const r = await svcCall('assist.kb.load', params);
      status(`已加载：${b.name || b.dir}（SI ${r.payload && r.payload.entry}）`);
      await load();
    } catch (e) { status('加载失败：' + e.message); }
  }

  async function kbMerge(b) {
    if (!confirm(`将「${b.name || b.dir}」的多文件存储合并为单文件格式？\n合并后删除各对象分散文件，读写走 merged.txt。`)) return;
    try {
      status('合并存储中……');
      await svcCall('kbase.merge', { entry: Number(b.entry) });
      status(`已合并：${b.name || b.dir}`);
      await load();
    } catch (e) { status('合并失败：' + e.message); }
  }

  /* ── 库清单（kbase.dirs：目录+登记状态合并） ── */

  function renderBases() {
    const box = $('#br-bases');
    if (!box) return;
    const q = ($('#br-base-q') ? $('#br-base-q').value : '').trim().toLowerCase();
    const filtered = [];
    for (let i = 0; i < bases.length; i++) {
      const b = bases[i];
      if (!q || String(b.name || '').toLowerCase().includes(q) || String(b.dir || '').toLowerCase().includes(q) || String(b.entry || '').includes(q)) {
        filtered.push({ b, i });
      }
    }
    const stat = $('#br-stat');
    if (stat) stat.textContent = q ? `知识库 ${filtered.length}/${bases.length}` : `知识库 ${bases.length}`;
    box.innerHTML = filtered.length
      ? filtered.map(({ b, i }) => {
        const ld = (!b.registered || !b.mounted)
          ? `<u class="kb-op" data-i="${i}" data-op="load" title="${b.registered ? '挂载已登记项' : '登记并挂载目录库'}">加载</u>`
          : '';
        const mg = (b.registered && !b.system && b.merged === 0)
          ? `<u class="kb-op" data-i="${i}" data-op="merge" title="多文件存储合并为单文件">合并</u>`
          : '';
        const fmt = b.registered ? (b.merged ? ' · 合并' : ' · 多文件') : '';
        const st = b.mounted ? '已挂载' : (b.registered ? '已登记·未挂载' : '未登记');
        return `<div class="ide-item${selBase && (selBase.entry || selBase.dir) === (b.entry || b.dir) ? ' is-active' : ''}" data-i="${i}">` +
          `<b>${esc(b.name || b.dir)}</b><span>${st}${fmt} · ${b.objects || 0} 对象 ${ld}${mg}</span></div>`;
      }).join('')
      : '<div class="ide-item ide-empty">无匹配知识库</div>';
  }

  /* ── 手册（意向性对象描述） ──
     数据源：KRS/<dir>/意向性对象手册.md，经 /api/v1/files/read?scope=krs 读取。
     行格式 `| SI | 名称 | 描述 |`；描述前 `*` 为人工锁定标记（解析时剥除）。 */

  const MANUAL_NAME = '意向性对象手册.md';

  function parseManual(text) {
    const m = new Map();
    if (!text) return m;
    for (const line of String(text).split('\n')) {
      const r = /^\|\s*(\d+)\s*\|([^|]*)\|([^|]*)\|\s*$/.exec(line.trim());
      if (r) m.set(Number(r[1]), String(r[3]).trim().replace(/^\*\s*/, ''));
    }
    return m;
  }

  async function loadManual(b) {
    descMap = new Map();
    const dir = b.dir || (b.name === '系统内核知识库' ? 'KRS_Base' : null);
    if (!dir) return;
    try {
      const d = await apiGet('/files/read?scope=krs&path=' +
        encodeURIComponent(dir + '/' + MANUAL_NAME));
      descMap = parseManual(d && d.text);
    } catch (_) { /* 无手册：描述列留空，不视为错误 */ }
  }

  function objDesc(si) {
    return descMap.get(Number(si)) || '';
  }

  /* ── 对象清单 ── */

  /* 大对象集渲染：超过 DESC_LIMIT 时启用虚拟滚动——只渲染视窗内节点
     （上下留 overscan），不显示中文描述；集合降到阈值以下才恢复全量
     渲染并显示描述行。解决大型库（如内核文档管理知识库 800+ 对象）
     全量 DOM 渲染造成的卡顿。 */
  const DESC_LIMIT = 100;
  const ROW_H = 34, OVERSCAN = 8;
  let virtList = null, virtRowH = ROW_H;

  function objItemHtml(e, showDesc) {
    const dsc = showDesc ? objDesc(e.id) : '';
    return `<div class="ide-item${selEntry && String(selEntry.id) === String(e.id) ? ' is-active' : ''}" data-id="${esc(e.id)}"${dsc ? ` title="${esc(dsc)}"` : ''}>` +
      `<b>${esc(e.name || e.label || e.id)}</b><span>SI ${esc(e.id)} · ${fmtKB(e.size)}` +
      (dsc ? `<br/>${esc(dsc)}` : '') + `</span></div>`;
  }

  function bindObjItems() { /* 事件已委托在 #br-objects 容器上，免去每次滚动绑定监听 */ }

  function renderObjects() {
    const box = $('#br-objects');
    if (!box) return;
    const q = ($('#br-obj-q') ? $('#br-obj-q').value : '').trim().toLowerCase();
    const list = q ? curEntries.filter((e) => String(e.id).includes(q) ||
      String(e.name || '').toLowerCase().includes(q) ||
      objDesc(e.id).toLowerCase().includes(q)) : curEntries;
    const stat = $('#br-obj-stat');
    if (stat) stat.textContent = `对象 ${list.length}/${curEntries.length}`;

    if (list.length <= DESC_LIMIT) {
      virtList = null;
      box.style.maxHeight = 'none';
      box.style.overflow = 'visible';
      box.onscroll = null;
      box.innerHTML = list.length
        ? list.map((e) => objItemHtml(e, true)).join('')
        : '<div class="ide-item ide-empty">无对象</div>';
      bindObjItems(box);
      return;
    }

    // 虚拟滚动模式：只渲染视窗附近的节点，无描述行（行高固定）。
    if (virtList !== list) box.scrollTop = 0;
    virtList = list;
    box.style.maxHeight = '420px';
    box.style.overflow = 'auto';
    const renderSlice = () => {
      if (!virtList) return;
      const top = box.scrollTop, h = box.clientHeight || 420;
      const start = Math.max(0, Math.floor(top / virtRowH) - OVERSCAN);
      const end = Math.min(virtList.length, Math.ceil((top + h) / virtRowH) + OVERSCAN);
      box.innerHTML = `<div style="height:${Math.round(start * virtRowH)}px"></div>` +
        virtList.slice(start, end).map((e) => objItemHtml(e, false)).join('') +
        `<div style="height:${Math.round((virtList.length - end) * virtRowH)}px"></div>`;
      bindObjItems(box);
      // 首帧后用实际行高校正（名称换行时微调）。
      const it = box.querySelector('.ide-item');
      if (it && virtRowH === ROW_H) {
        const rh = it.offsetHeight + 4;
        if (rh > 20 && Math.abs(rh - ROW_H) > 1) virtRowH = rh;
      }
    };
    let raf = 0;
    box.onscroll = () => {
      if (raf) return;
      raf = requestAnimationFrame(() => { raf = 0; renderSlice(); });
    };
    renderSlice();
  }

  /* ── 详情（对象槽表 + 编辑） ── */

  const gbkDec = typeof TextDecoder !== 'undefined' ? new TextDecoder('gbk') : null;
  const utf8Dec = typeof TextDecoder !== 'undefined' ? new TextDecoder('utf-8', { fatal: true }) : null;
  function slotText(m) {
    if (!m) return '—';
    if (m.t === 'si') return `SI ${m.v}`;
    const v = m.v || '';
    try {
      const bytes = atob(v);
      // 可显示判据：纯可打印 ASCII，或 UTF-8/GBK 解码后全部为可显示文本
      // （ASCII 可打印 / CJK 统一表意 / 中文标点 / 全角）且含中文字符。
      // 其余（二进制、符号混杂、解码残片）一律不显示。
      if (/^[ -~]+$/.test(bytes)) return bytes;
      const u8 = Uint8Array.from(bytes, (c) => c.charCodeAt(0));
      // UTF-8 优先（前端经 kb.obj.put 写入即 UTF-8），GBK 兜底（内核落盘旧数据）。
      // 旧版只走 GBK，UTF-8 中文被误读成 GBK 码点即「乱码」。
      const ok = (t) => t && !t.includes('�') && /[一-鿿]/.test(t) &&
        /^[ -~一-鿿　-〿＀-￯‘’“”…·—–]+$/.test(t);
      if (utf8Dec) {
        try {
          const t = utf8Dec.decode(u8).replace(/\0+$/, '');
          if (ok(t)) return t;
        } catch (_) { /* 非 UTF-8 → GBK 兜底 */ }
      }
      if (gbkDec) {
        const t = gbkDec.decode(u8).replace(/\0+$/, '');
        if (ok(t)) return t;
      }
      return '质料信息非标准格式';
    } catch { return '质料信息非标准格式'; }
  }

  // 按质料类型标注解码显示：1=UInt 2=SI 3=Bool 4=文本；0 走通用判定
  function slotTextT(q, m) {
    if (!m) return '—';
    if (m.t === 'si') return `SI ${m.v}`;
    const t = mtCache.get(Number(q)) || 0;
    if (t && m.t === 'bytes') {
      try {
        const b = atob(m.v || '');
        if (t === 1 && b.length >= 4) {
          const u8 = Uint8Array.from(b.slice(0, 4), (c) => c.charCodeAt(0));
          return String(new DataView(u8.buffer).getUint32(0, true));
        }
        if (t === 3 && b.length >= 1) return b.charCodeAt(0) ? 'true' : 'false';
      } catch (_) { /* fallthrough */ }
    }
    return slotText(m);
  }

  /* ── 跨库 SI 名称解析：服务端 O(1) 磁盘索引定位 + 全库名表一次拉取（消除 177 库串行 IPC 探测） ── */
  let globalNamesReq = null;
  async function ensureGlobalSiNames() {
    if (globalNamesReq) return globalNamesReq;
    globalNamesReq = apiGet('/names')
      .then((d) => {
        const m = (d && d.names) || {};
        for (const [k, v] of Object.entries(m)) {
          if (v && !siNameCache.has(Number(k))) siNameCache.set(Number(k), v);
        }
        return m;
      })
      .catch(() => null);
    return globalNamesReq;
  }

  function activeHostContext() {
    if (remoteStack.length) return remoteStack[remoteStack.length - 1].ctx;
    return (selBase && selBase.context != null) ? selBase.context : null;
  }

  function scopedSiCacheKey(si, ctx) {
    si = Number(si);
    if (si >= 0x10000 && si < 0x01800000) return 'g:' + si;
    return (ctx != null ? String(ctx) : 'cur') + ':' + si;
  }

  async function resolveSiObject(si, hostCtxOpt) {
    si = Number(si);
    if (!Number.isFinite(si) || si < 0) return null;
    const hostCtx = hostCtxOpt != null ? hostCtxOpt : activeHostContext();
    // 1. 优先走后端 /kbases/locate?withObject=1（支持 0 基语境隔离 + 0x01800000 跨库符号表自动解引用）
    try {
      const ctxQ = hostCtx != null ? `&context=${encodeURIComponent(hostCtx)}` : '';
      const loc = await apiGet(`/kbases/locate?si=${si}${ctxQ}&withObject=1`);
      if (loc && loc.object && loc.context != null) {
        if ((loc.si & 0xFFFF0000) !== 0 && loc.si < 0x01800000) {
          segCtxCache.set(loc.si & 0xFFFF0000, loc.context);
        }
        if (loc.name) {
          siNameCache.set(scopedSiCacheKey(si, hostCtx), loc.name);
          siNameCache.set(scopedSiCacheKey(loc.si, loc.context), loc.name);
        }
        return { ctx: loc.context, resolvedSi: loc.si, payload: loc.object };
      }
    } catch (_) { /* 旧端点兜底 */ }
    const seg = si & 0xFFFF0000;
    const tryCtx = async (ctx) => {
      try {
        const r = await svcCall('kbase.object', { context: ctx, si });
        const p = r.payload;
        if (p && (p.name || (p.pairs || []).length || Number(p.size) > 0)) {
          if (seg !== 0 && si < 0x01800000) segCtxCache.set(seg, ctx);
          return { ctx, resolvedSi: si, payload: p };
        }
      } catch (_) { }
      return null;
    };
    if (seg !== 0 && si < 0x01800000 && segCtxCache.has(seg)) {
      const h = await tryCtx(segCtxCache.get(seg));
      if (h) return h;
    }
    if (hostCtx != null) {
      const h = await tryCtx(hostCtx);
      if (h) return h;
    }
    return null;
  }

  async function resolveSiName(si) {
    si = Number(si);
    const hostCtx = activeHostContext();
    const ck = scopedSiCacheKey(si, hostCtx);
    if (siNameCache.has(ck)) return siNameCache.get(ck);
    if (!remoteStack.length) {
      const hit = curEntries.find((e) => Number(e.id) === si);
      if (hit && hit.name) { siNameCache.set(ck, hit.name); return hit.name; }
    }
    if (si >= 0x10000 && si < 0x01800000) {
      await ensureGlobalSiNames();
      if (siNameCache.has(si)) {
        const gnm = siNameCache.get(si);
        siNameCache.set(ck, gnm);
        return gnm;
      }
    }
    const r = await resolveSiObject(si, hostCtx);
    const nm = r && r.payload ? r.payload.name : '';
    siNameCache.set(ck, nm || '');
    return nm || '';
  }

  function currentDetailPairs() {
    const f = remoteStack[remoteStack.length - 1];
    return f ? (f.detail.pairs || []) : ((objDetail && objDetail.pairs) || []);
  }

  async function resolvePairNames(pairs) {
    siNames = new Map();
    const sis = new Set();
    (pairs || currentDetailPairs()).forEach((p) => {
      if (Number(p.q) > 0) sis.add(Number(p.q));
      if (p.m && p.m.t === 'si' && Number(p.m.v) > 0) sis.add(Number(p.m.v));
    });
    await Promise.all([...sis].map(async (si) => siNames.set(si, await resolveSiName(si))));
  }

  // 点击 SI 引用（质性/质料）→ 定位所属语境取回完整序偶，压栈查看。
  async function openRemoteDetail(si) {
    si = Number(si);
    if (!Number.isFinite(si) || si < 0) return;
    const hit = await resolveSiObject(si);
    if (!hit) { status('目标对象在当前挂载语境中不可检索：SI ' + si); return; }
    const owner = bases.find((b) => b.context === hit.ctx);
    remoteStack.push({ si: hit.resolvedSi != null ? hit.resolvedSi : si, ctx: hit.ctx, detail: hit.payload, entry: owner ? owner.entry : 0 });
    const framePairs = hit.payload.pairs || [];
    await resolvePairNames(framePairs);
    // 远端对象的质性类型标注（MaterialType_KRS）按所属库登记项查询
    if (remoteStack.length && owner && owner.entry) {
      const qs = [...new Set(framePairs.map((p) => Number(p.q)).filter((n) => n > 0))];
      await Promise.all(qs.map(async (q) => {
        try {
          const tq = await svcCall('kb.obj.materialtype', { entry: Number(owner.entry), si: q });
          mtCache.set(q, tq && tq.payload ? Number(tq.payload.type) || 0 : 0);
        } catch (_) { mtCache.set(q, 0); }
      }));
    }
    renderDetail();
  }

  function backRemote() {
    remoteStack.pop();
    resolvePairNames().then(() => renderDetail());
  }

  function siDisp(v) {
    const nm = siNames.get(Number(v));
    return nm ? `${nm} (SI ${v})` : `SI ${v}`;
  }

  function qDisp(q) {
    const nm = siNames.get(Number(q));
    return nm ? `q ${q}·${nm}` : `q ${q}`;
  }

  function renderDetail() {
    const box = $('#br-detail');
    if (!box) return;
    if (!selBase) { box.innerHTML = '<div class="ide-hint">选择左侧知识库</div>'; return; }
    if (selEntry) {
      const canEdit = !!(selBase.registered && selBase.mounted);
      const frame = remoteStack.length ? remoteStack[remoteStack.length - 1] : null;
      const pairs = frame ? (frame.detail.pairs || []) : ((objDetail && objDetail.pairs) || []);
      const propRow = (i, p, editable) => {
        if (editable === undefined) editable = canEdit;
        if (editable && editIdx === i) {
          const matTxt = p && p.m ? (slotTextT(p.q, p.m) === '质料信息非标准格式' ? '' : slotTextT(p.q, p.m)) : '';
          return `<div class="ide-item br-prop-edit">` +
            `<b><input class="plug-input plug-input-sm" id="br-pe-q" value="${esc(p ? p.q : '')}" placeholder="质性超索引"/></b>` +
            `<span><input class="plug-input plug-input-sm" id="br-pe-m" value="${esc(matTxt)}" placeholder="质料（按字符串处理）"/>` +
            `<u class="kb-op" id="br-pe-save">保存</u><u class="kb-op" id="br-pe-cancel">取消</u></span></div>`;
        }
        // 质性与 SI 质料均为可点击引用——进入其所属语境查看完整序偶
        // （本库对象可编辑者保留双击编辑/移除入口）。
        const matCell = p.m && p.m.t === 'si'
          ? `<u class="kb-op br-ref" data-si="${esc(p.m.v)}" title="查看对象 SI ${esc(p.m.v)}">${esc(siDisp(p.m.v))}</u>`
          : esc(slotTextT(p.q, p.m));
        return `<div class="ide-item${editable ? ' br-prop' : ''}"${editable ? ` data-pi="${i}"` : ''}>` +
          `<b><u class="kb-op br-ref" data-si="${esc(p.q)}" title="查看质性对象 SI ${esc(p.q)}">${esc(qDisp(p.q))}</u></b><span>${matCell}` +
          (editable ? ` <u class="kb-op" data-del-prop data-q="${esc(p.q)}">移除</u>` : '') + `</span></div>`;
      };
      // 远端对象帧：只读展示 + 返回上级。
      if (frame) {
        const rows = pairs.length
          ? pairs.map((p, i) => propRow(i, p, false)).join('')
          : '<div class="ide-item"><b>—</b><span>（无属性）</span></div>';
        box.innerHTML =
          `<div class="ide-stat"><u class="kb-op" id="br-remote-back">← 返回上级</u> ` +
          `跨库对象 ${esc(frame.si)} · ${esc(frame.detail.name || '—')} · 语境 ${esc(frame.ctx)}</div>` +
          `<div class="ide-list" style="flex:1;min-height:0;overflow:auto">${rows}</div>`;
        $('#br-remote-back').addEventListener('click', backRemote);
        box.querySelectorAll('.br-ref').forEach((d) =>
          d.addEventListener('click', (ev) => { ev.stopPropagation(); openRemoteDetail(Number(d.dataset.si)); }));
        return;
      }
      const rows = pairs.map((p, i) => propRow(i, p)).join('') +
        (canEdit && editIdx === 'new' ? propRow('new', null) : '');
      const dsc = objDesc(selEntry.id);
      box.innerHTML =
        `<div class="ide-stat">对象 ${esc(selEntry.id)} · ${esc((objDetail && objDetail.name) || selEntry.name || '—')}` +
        (canEdit ? ` <u class="kb-op" id="br-prop-add">新增属性</u> <u class="kb-op" id="br-obj-del">删对象</u>` : '') +
        `</div>` +
        (dsc ? `<div class="ide-item"><b>描述</b><span>${esc(dsc)}</span></div>` : '') +
        `<div class="ide-list" style="flex:1;min-height:0;overflow:auto">` +
        (rows || '<div class="ide-item"><b>—</b><span>（无属性）</span></div>') +
        `</div>`;
      if (canEdit) {
        const add = $('#br-prop-add');
        if (add) add.addEventListener('click', () => { editIdx = 'new'; renderDetail(); });
        const del = $('#br-obj-del');
        if (del) del.addEventListener('click', objRemove);
        box.querySelectorAll('[data-del-prop]').forEach((d) =>
          d.addEventListener('click', (ev) => { ev.stopPropagation(); slotRemove(Number(d.dataset.q)); }));
        box.querySelectorAll('[data-pi]').forEach((d) =>
          d.addEventListener('dblclick', () => { editIdx = Number(d.dataset.pi); renderDetail(); }));
        const save = $('#br-pe-save');
        if (save) save.addEventListener('click', propSave);
        const cancel = $('#br-pe-cancel');
        if (cancel) cancel.addEventListener('click', () => { editIdx = -1; renderDetail(); });
      }
      box.querySelectorAll('.br-ref').forEach((d) =>
        d.addEventListener('click', (ev) => { ev.stopPropagation(); openRemoteDetail(Number(d.dataset.si)); }));
      return;
    }
    const delable = !!(selBase.registered && !selBase.system);
    box.innerHTML =
      `<div class="ide-stat">${esc(selBase.name || selBase.dir)}</div>` +
      `<div class="ide-list" style="flex:1;overflow:auto">` +
      `<div class="ide-item"><b>登记</b><span>${selBase.registered ? 'SI ' + esc(selBase.entry) : '未登记'}</span></div>` +
      `<div class="ide-item"><b>语境</b><span>${esc(selBase.context != null ? selBase.context : '—')}</span></div>` +
      `<div class="ide-item"><b>目录</b><span>${esc(selBase.folder || '—')}</span></div>` +
      `<div class="ide-item"><b>对象</b><span>${curEntries.length}</span></div>` +
      `</div>` +
      (selBase.registered
        ? `<div class="br-detail-foot">` +
          (delable
            ? `<button class="ws-btn ws-btn-danger" id="br-kb-del">删除</button>`
            : `<button class="ws-btn ws-btn-disabled" disabled title="内核知识库不可删除">删除</button>`) +
          `</div>`
        : '');
    if (delable) $('#br-kb-del').addEventListener('click', () => kbUnregister(selBase));
  }

  async function openDetail() {
    remoteStack = [];
    if (selEntry && selBase && selBase.context != null) {
      try {
        const r = await svcCall('kbase.object', { context: selBase.context, si: Number(selEntry.id) });
        objDetail = r.payload || null;
      } catch { objDetail = null; }
      // 跨点击复用 mtCache（质性 SI 的质料类型恒定，仅对尚未缓存的新质性查询一次）
      const qs = [...new Set(((objDetail && objDetail.pairs) || []).map((p) => Number(p.q)).filter((n) => n > 0 && !mtCache.has(n)))];
      await Promise.all([
        resolvePairNames(),
        ...qs.map(async (q) => {
          try {
            const tq = await svcCall('kb.obj.materialtype', { entry: Number(selBase.entry), si: q });
            mtCache.set(q, tq && tq.payload ? Number(tq.payload.type) || 0 : 0);
          } catch (_) { mtCache.set(q, 0); }
        }),
      ]);
    }
    renderDetail();
  }

  /* ── 对象 CRUD ── */

  async function objCreate() {
    if (!selBase || !selBase.registered) { status('先选中一个已登记知识库'); return; }
    const name = prompt('新对象 ShowStream 名（可空）：', '') ?? '';
    try {
      const r = await svcCall('kb.obj.create', { entry: Number(selBase.entry), name });
      status(`新建对象 SI ${r.payload && r.payload.si}`);
      await openBase(selBase);
    } catch (e) { status('新建对象失败：' + e.message); }
  }

  async function objRemove() {
    if (!confirm(`删除对象 SI ${selEntry.id}？（从语境摘除，文件保留）`)) return;
    try {
      await svcCall('kb.obj.remove', { entry: Number(selBase.entry), si: Number(selEntry.id) });
      status(`已删除 SI ${selEntry.id}`);
      selEntry = null; objDetail = null;
      await openBase(selBase);
    } catch (e) { status('删除失败：' + e.message); }
  }

  async function slotPut() {
    const q = prompt('质性超索引（UInt，如 65538=CannedData / 库基址+ShowStream）：', '65538');
    if (q == null) return;
    const data = prompt('材料（写入为流）：', '');
    if (data == null) return;
    try {
      await svcCall('kb.obj.put', { entry: Number(selBase.entry), si: Number(selEntry.id), quality: Number(q), data });
      status('已置槽');
      await openDetail();
    } catch (e) { status('置槽失败：' + e.message); }
  }

  // 质性超索引可检索校验：仅查当前知识库对象清单（跨域检索待补充）
  function qualityRetrievable(q) {
    if (curEntries.some((e) => Number(e.id) === q)) return true;
    const pairs = (objDetail && objDetail.pairs) || [];
    return pairs.some((p) => Number(p.q) === q);   // 已存在的槽位质性放行
  }

  // 属性保存（双击编辑/新增）：先置新槽，质性变更再删旧槽；质料按字符串处理
  // 属性保存（双击编辑/新增）：先置新槽，质性变更再删旧槽；质料按字符串处理。
  // 质性可为跨库引用"目标库SI 目标对象SI"（空格分隔）——字符串下发由后端
  // 符号表解析为本库符号SI（表单缺失自动初始化+依赖补登+分配注册）。
  async function propSave() {
    const oldP = (editIdx === 'new') ? null : (objDetail.pairs || [])[editIdx];
    const rawQ = $('#br-pe-q').value.trim();
    const newM = $('#br-pe-m').value;
    const xref = rawQ.includes(' ');
    let newQ;
    if (xref) {
      const toks = rawQ.split(/\s+/);
      if (toks.length !== 2 || !/^\d+$/.test(toks[0]) || !/^\d+$/.test(toks[1])) {
        status('跨库引用须为"目标库SI 目标对象SI"两个超索引'); return;
      }
      newQ = rawQ;
    } else {
      newQ = Number(rawQ);
      if (!Number.isInteger(newQ) || newQ <= 0) { status('质性超索引须为正整数'); return; }
      if (!qualityRetrievable(newQ)) {
        status('质性超索引在当前知识库内不可检索（跨域引用请用"目标库SI 目标对象SI"）'); return;
      }
    }
    // 质料类型标注：查质性对象是否经意向性网络声明质料类型
    // （MaterialType_KRS：1=无符号整型 2=超索引 3=布尔 4=文本流；0=未标注按文本）。
    let mt = 0;
    try {
      const tq = await svcCall('kb.obj.materialtype', { entry: Number(selBase.entry), si: xref ? newQ : Number(newQ) });
      mt = tq && tq.payload ? Number(tq.payload.type) || 0 : 0;
    } catch (_) { mt = 0; }
    const put = { entry: Number(selBase.entry), si: Number(selEntry.id), quality: xref ? newQ : Number(newQ) };
    const mtStr = newM.trim();
    if (mt === 1) {
      if (!/^\d+$/.test(mtStr)) { status('该质性要求无符号整型质料'); return; }
      put.dataUInt = Number(mtStr);
    } else if (mt === 2) {
      if (/^\d+\s+\d+$/.test(mtStr)) put.dataXref = mtStr;
      else if (/^\d+$/.test(mtStr)) put.dataSI = Number(mtStr);
      else { status('该质性要求超索引质料（SI 或"目标库SI 目标对象SI"）'); return; }
    } else if (mt === 3) {
      if (!/^(0|1|true|false)$/i.test(mtStr)) { status('该质性要求布尔质料（0/1/true/false）'); return; }
      put.dataBool = /^(1|true)$/i.test(mtStr) ? 1 : 0;
    } else {
      put.data = newM;
    }
    try {
      await svcCall('kb.obj.put', put);
      if (oldP && Number(oldP.q) !== Number(newQ)) {
        await svcCall('kb.obj.slot.remove', { entry: Number(selBase.entry), si: Number(selEntry.id), quality: Number(oldP.q) });
      }
      editIdx = -1;
      status('属性已保存');
      await openDetail();
    } catch (e) { status('保存失败：' + e.message); }
  }

  async function slotRemove(q) {
    if (!confirm(`删除质性 ${q} 槽？`)) return;
    try {
      await svcCall('kb.obj.slot.remove', { entry: Number(selBase.entry), si: Number(selEntry.id), quality: q });
      status('已删槽');
      await openDetail();
    } catch (e) { status('删槽失败：' + e.message); }
  }

  /* ── 数据装配 ── */

  async function openBase(b) {
    try {
      selBase = b; selEntry = null; objDetail = null; editIdx = -1; remoteStack = [];
      renderBases();
      const fetchEntries = async () => {
        if (b.mounted && b.context != null) {
          const r = await svcCall('kbase.objects', { context: b.context });
          return (r.payload || []).map((o) => ({ id: o.si, name: o.name, size: o.size }));
        }
        const d = b.id != null ? await apiGet('/kbases/' + encodeURIComponent(b.id)).catch(() => null) : null;
        return (d && d.entries) || [];
      };
      const [entries] = await Promise.all([fetchEntries(), loadManual(b)]);
      if (selBase !== b) return;
      curEntries = entries;
      renderObjects(); renderDetail();
      status(`已载入 ${b.name || b.dir}：${curEntries.length} 个对象`);
    } catch (e) { status('载入失败：' + e.message); }
  }

  async function load() {
    try {
      const [r, lr] = await Promise.all([
        svcCall('kbase.dirs', {}),
        svcCall('kbase.list', {}).catch(() => ({ payload: [] })),
      ]);
      const dirs = (r.payload || []);
      const reg = lr.payload || [];
      bases = dirs.map((d) => {
        const hit = reg.find((x) => Number(x.id) === Number(d.entry));
        return { ...d, context: hit ? hit.context : null, objects: hit ? hit.objects : 0,
          depends: hit && hit.depends ? hit.depends : [],
          mounted: hit ? !!hit.mounted : d.mounted,
          system: hit ? !!hit.system : ['Bootstrap_KRS','Constant_KRS','Service_KRS','Context_KRS','Workshop_KRS','Assist_KRS','MaterialType_KRS','KRS_Base'].includes(d.dir) };
      });
      if (!bases.length) {
        const kb = await apiGet('/kbases').catch(() => []);
        bases = (kb || []).map((b) => ({ dir: b.name, name: b.name, entry: b.id, registered: 1, mounted: b.mounted ? 1 : 0, context: b.context, objects: b.unitCount || b.objects || 0, folder: '' }));
      }
      if (selBase && !bases.some((b) => (b.entry || b.dir) === (selBase.entry || selBase.dir))) { selBase = null; curEntries = []; selEntry = null; }
      renderBases();
      if (selBase) await openBase(selBase);
      else { renderObjects(); renderDetail(); }
    } catch (e) {
      const box = $('#br-bases');
      if (box) box.innerHTML = `<div class="ide-item ide-empty">${esc(e.message)}</div>`;
    }
  }

  function init() {
    if (inited) { load(); return; }
    if (!shell()) return;
    inited = true;
    load();
  }

  window.WorkspaceBrowse = { init, load };
})();
