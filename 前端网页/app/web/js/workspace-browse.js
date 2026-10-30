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
  let depView = false;    // 依赖关系视图开关（视图按钮切换，右侧区域绘制）
  let siNames = new Map();   // SI→中文名（当前详情批次解析结果）
  let siNameCache = new Map(); // SI→名称（跨详情缓存；''=未解析）
  let segCtxCache = new Map(); // 段(高16位)→语境SI（定位跨库SI所属库）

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
    root.innerHTML =
      '<div class="browse-grid">' +
      '  <div class="intent-col">' +
      '    <div class="intent-toolbar"><span class="ide-hint" id="br-stat">知识库</span>' +
      '      <button class="ws-btn ws-btn-small" id="br-new">新建</button>' +
      '      <button class="ws-btn ws-btn-small" id="br-refresh">刷新</button>' +
      '      <button class="ws-btn ws-btn-small" id="br-depview" title="知识库依赖关系图">视图</button></div>' +
      '    <div class="ide-list" id="br-bases" style="max-height:none"></div>' +
      '  </div>' +
      '  <div class="intent-col">' +
      '    <div class="intent-toolbar"><span class="ide-hint" id="br-obj-stat">对象</span>' +
      '      <button class="ws-btn ws-btn-small" id="br-obj-new" title="在当前知识库中新建意向性对象">+对象</button>' +
      '      <input class="plug-input plug-input-sm" id="br-obj-q" placeholder="过滤 si/名" /></div>' +
      '    <div class="ide-list" id="br-objects" style="max-height:none"></div>' +
      '  </div>' +
      '  <div class="intent-col">' +
      '    <div class="intent-toolbar"><span class="ide-hint">属性栏</span></div>' +
      '    <div id="br-detail" style="display:flex;flex-direction:column;flex:1;min-height:0;overflow:auto"></div>' +
      '  </div>' +
      '</div>';
    root.querySelector('#br-refresh').addEventListener('click', load);
    root.querySelector('#br-depview').addEventListener('click', () => { depView = !depView; renderDetail(); });
    root.querySelector('#br-new').addEventListener('click', kbCreate);
    root.querySelector('#br-obj-new').addEventListener('click', objCreate);
    root.querySelector('#br-obj-q').addEventListener('input', renderObjects);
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
    const stat = $('#br-stat');
    if (stat) stat.textContent = `知识库 ${bases.length}`;
    box.innerHTML = bases.length
      ? bases.map((b, i) => {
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
      : '<div class="ide-item ide-empty">无知识库</div>';
    box.querySelectorAll('.kb-op').forEach((d) => d.addEventListener('click', (ev) => {
      ev.stopPropagation();
      const b = bases[Number(d.dataset.i)];
      if (d.dataset.op === 'unreg') kbUnregister(b);
      else if (d.dataset.op === 'merge') kbMerge(b);
      else kbLoad(b);
    }));
    box.querySelectorAll('.ide-item[data-i]').forEach((d) => d.addEventListener('click', () => openBase(bases[Number(d.dataset.i)])));
  }

  /* ── 对象清单 ── */

  function renderObjects() {
    const box = $('#br-objects');
    if (!box) return;
    const q = ($('#br-obj-q') ? $('#br-obj-q').value : '').trim().toLowerCase();
    const list = q ? curEntries.filter((e) => String(e.id).includes(q) || String(e.name || '').toLowerCase().includes(q)) : curEntries;
    const stat = $('#br-obj-stat');
    if (stat) stat.textContent = `对象 ${list.length}/${curEntries.length}`;
    box.innerHTML = list.length
      ? list.map((e) =>
        `<div class="ide-item${selEntry && String(selEntry.id) === String(e.id) ? ' is-active' : ''}" data-id="${esc(e.id)}">` +
        `<b>${esc(e.name || e.label || e.id)}</b><span>SI ${esc(e.id)} · ${fmtKB(e.size)}</span></div>`).join('')
      : '<div class="ide-item ide-empty">无对象</div>';
    box.querySelectorAll('[data-id]').forEach((d) => d.addEventListener('click', () => {
      selEntry = curEntries.find((x) => String(x.id) === d.dataset.id) || null;
      objDetail = null; editIdx = -1;
      renderObjects(); openDetail();
    }));
  }

  /* ── 详情（对象槽表 + 编辑） ── */

  const gbkDec = typeof TextDecoder !== 'undefined' ? new TextDecoder('gbk') : null;
  function slotText(m) {
    if (!m) return '—';
    if (m.t === 'si') return `SI ${m.v}`;
    const v = m.v || '';
    try {
      const bytes = atob(v);
      // 可显示判据：纯可打印 ASCII，或 GBK 解码后全部为可显示文本
      // （ASCII 可打印 / CJK 统一表意 / 中文标点 / 全角）且含中文字符。
      // 其余（二进制、符号混杂、解码残片）一律不显示。
      if (/^[ -~]+$/.test(bytes)) return bytes;
      if (gbkDec) {
        const u8 = Uint8Array.from(bytes, (c) => c.charCodeAt(0));
        const t = gbkDec.decode(u8).replace(/\0+$/, '');
        if (t && !t.includes('�') && /[一-鿿]/.test(t) &&
            /^[ -~一-鿿　-〿＀-￯‘’“”…·]+$/.test(t)) {
          return t;
        }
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

  /* ── 依赖关系视图（右侧区域，视图按钮开合） ── */

  function depGraphSVG() {
    const reg = bases.filter((b) => b.registered && b.entry != null);
    if (!reg.length) return '<div class="ide-item ide-empty">无已登记知识库</div>';
    const byId = new Map(reg.map((b) => [Number(b.entry), b]));
    // 拓扑深度分层：depends 指向被依赖库；层 0=无依赖（底座），向右递增
    const memo = new Map();
    const depth = (b) => {
      const id = Number(b.entry);
      if (memo.has(id)) return memo.get(id);
      memo.set(id, 0);
      const deps = (b.depends || []).map(Number).filter((x) => byId.has(x));
      const d = deps.length ? 1 + Math.max(...deps.map((x) => depth(byId.get(x)))) : 0;
      memo.set(id, d);
      return d;
    };
    reg.forEach(depth);
    const layers = new Map();
    reg.forEach((b) => {
      const d = memo.get(Number(b.entry));
      if (!layers.has(d)) layers.set(d, []);
      layers.get(d).push(b);
    });
    const W = 150, H = 30, GX = 46, GY = 14;
    const maxDepth = Math.max(...layers.keys());
    const maxRows = Math.max(...[...layers.values()].map((l) => l.length));
    const pos = new Map();
    [...layers.entries()].forEach(([d, arr]) => {
      arr.sort((a, b2) => String(a.name || '').localeCompare(String(b2.name || ''), 'zh'));
      arr.forEach((b, i) => pos.set(Number(b.entry), {
        x: d * (W + GX), y: i * (H + GY) + (maxRows - arr.length) * (H + GY) / 2 }));
    });
    const svgW = (maxDepth + 1) * (W + GX) + 10;
    const svgH = maxRows * (H + GY) + 10;
    let out = `<svg width="${svgW}" height="${svgH}" style="display:block">` +
      '<defs><marker id="br-arw" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="7" markerHeight="7" orient="auto-start-reverse">' +
      '<path d="M0,0 L10,5 L0,10 z" fill="#8a97a8"/></marker></defs>';
    reg.forEach((b) => {
      const p = pos.get(Number(b.entry));
      (b.depends || []).map(Number).forEach((dep) => {
        const t = pos.get(dep);
        if (!t) return;
        out += `<line x1="${p.x}" y1="${p.y + H / 2}" x2="${t.x + W}" y2="${t.y + H / 2}"` +
          ` stroke="#8a97a8" stroke-width="1.2" marker-end="url(#br-arw)"/>`;
      });
    });
    reg.forEach((b) => {
      const p = pos.get(Number(b.entry));
      const dim = b.mounted ? '' : ' opacity="0.45"';
      const nm = String(b.name || b.dir || b.entry);
      out += `<g${dim}><rect x="${p.x}" y="${p.y}" width="${W}" height="${H}" rx="5"` +
        ` fill="${b.system ? '#2b3a4d' : '#274a3a'}" stroke="#567"/>` +
        `<text x="${p.x + W / 2}" y="${p.y + H / 2 + 4}" fill="#dfe7ee" font-size="11"` +
        ` text-anchor="middle">${esc(nm.length > 11 ? nm.slice(0, 10) + '…' : nm)}<title>${esc(nm)} (entry ${b.entry})</title></text></g>`;
    });
    return out + '</svg>';
  }

  function renderDepView(box) {
    box.innerHTML =
      '<div class="ide-stat">知识库依赖视图 · 箭头指向被依赖库 · 半透=未挂载</div>' +
      `<div style="flex:1;min-height:0;overflow:auto;padding:8px">${depGraphSVG()}</div>`;
  }

  /* ── 跨库 SI 名称解析：段→语境缓存 + 全库扫描兜底 ── */

  async function resolveSiName(si) {
    si = Number(si);
    if (siNameCache.has(si)) return siNameCache.get(si);
    const hit = curEntries.find((e) => Number(e.id) === si);
    if (hit && hit.name) { siNameCache.set(si, hit.name); return hit.name; }
    const seg = si & 0xFFFF0000;
    const tryCtx = async (ctx) => {
      try {
        const r = await svcCall('kbase.object', { context: ctx, si });
        const nm = r.payload && r.payload.name;
        if (nm) { segCtxCache.set(seg, ctx); siNameCache.set(si, nm); return nm; }
      } catch (_) { }
      return null;
    };
    if (segCtxCache.has(seg)) {
      const n = await tryCtx(segCtxCache.get(seg));
      if (n) return n;
    }
    for (const b of bases) {
      if (!b.mounted || b.context == null) continue;
      const n = await tryCtx(b.context);
      if (n) return n;
    }
    siNameCache.set(si, '');
    return '';
  }

  async function resolvePairNames() {
    siNames = new Map();
    const sis = new Set();
    ((objDetail && objDetail.pairs) || []).forEach((p) => {
      if (Number(p.q) > 0) sis.add(Number(p.q));
      if (p.m && p.m.t === 'si' && Number(p.m.v) > 0) sis.add(Number(p.m.v));
    });
    await Promise.all([...sis].map(async (si) => siNames.set(si, await resolveSiName(si))));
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
    if (depView) { renderDepView(box); return; }
    if (!selBase) { box.innerHTML = '<div class="ide-hint">选择左侧知识库</div>'; return; }
    if (selEntry) {
      const canEdit = !!(selBase.registered && selBase.mounted);
      const pairs = (objDetail && objDetail.pairs) || [];
      const propRow = (i, p) => {
        if (canEdit && editIdx === i) {
          const matTxt = p && p.m ? (slotTextT(p.q, p.m) === '质料信息非标准格式' ? '' : slotTextT(p.q, p.m)) : '';
          return `<div class="ide-item br-prop-edit">` +
            `<b><input class="plug-input plug-input-sm" id="br-pe-q" value="${esc(p ? p.q : '')}" placeholder="质性超索引"/></b>` +
            `<span><input class="plug-input plug-input-sm" id="br-pe-m" value="${esc(matTxt)}" placeholder="质料（按字符串处理）"/>` +
            `<u class="kb-op" id="br-pe-save">保存</u><u class="kb-op" id="br-pe-cancel">取消</u></span></div>`;
        }
        return `<div class="ide-item${canEdit ? ' br-prop' : ''}"${canEdit ? ` data-pi="${i}"` : ''}>` +
          `<b>${esc(qDisp(p.q))}</b><span>${esc(p.m && p.m.t === 'si' ? siDisp(p.m.v) : slotTextT(p.q, p.m))}` +
          (canEdit ? ` <u class="kb-op" data-del-prop data-q="${esc(p.q)}">移除</u>` : '') + `</span></div>`;
      };
      const rows = pairs.map((p, i) => propRow(i, p)).join('') +
        (canEdit && editIdx === 'new' ? propRow('new', null) : '');
      box.innerHTML =
        `<div class="ide-stat">对象 ${esc(selEntry.id)} · ${esc((objDetail && objDetail.name) || selEntry.name || '—')}` +
        (canEdit ? ` <u class="kb-op" id="br-prop-add">新增属性</u> <u class="kb-op" id="br-obj-del">删对象</u>` : '') +
        `</div>` +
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
    if (selEntry && selBase && selBase.context != null) {
      try {
        const r = await svcCall('kbase.object', { context: selBase.context, si: Number(selEntry.id) });
        objDetail = r.payload || null;
      } catch { objDetail = null; }
      // 批量查询各质性的质料类型标注（MaterialType_KRS），缓存供显示解码
      mtCache = new Map();
      const qs = [...new Set(((objDetail && objDetail.pairs) || []).map((p) => Number(p.q)).filter((n) => n > 0))];
      await Promise.all(qs.map(async (q) => {
        try {
          const tq = await svcCall('kb.obj.materialtype', { entry: Number(selBase.entry), si: q });
          mtCache.set(q, tq && tq.payload ? Number(tq.payload.type) || 0 : 0);
        } catch (_) { mtCache.set(q, 0); }
      }));
      await resolvePairNames();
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
      selBase = b; selEntry = null; objDetail = null; editIdx = -1;
      // 已挂载库取语境对象清单；未登记库直接扫文件不可行则空表
      if (b.mounted && b.context != null) {
        const r = await svcCall('kbase.objects', { context: b.context });
        curEntries = (r.payload || []).map((o) => ({ id: o.si, name: o.name, size: o.size }));
      } else {
        const d = b.id != null ? await apiGet('/kbases/' + encodeURIComponent(b.id)).catch(() => null) : null;
        curEntries = (d && d.entries) || [];
      }
      renderBases(); renderObjects(); renderDetail();
      status(`已载入 ${b.name || b.dir}：${curEntries.length} 个对象`);
    } catch (e) { status('载入失败：' + e.message); }
  }

  async function load() {
    try {
      const r = await svcCall('kbase.dirs', {});
      const dirs = (r.payload || []);
      // 登记项补 objects/context（kbase.list 提供挂载计数与语境）
      let reg = [];
      try { reg = (await svcCall('kbase.list', {})).payload || []; } catch { }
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
