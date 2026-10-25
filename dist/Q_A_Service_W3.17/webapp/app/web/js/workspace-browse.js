/**
 * 工作区「知识库」标签页 —— 只读浏览
 *
 * 三栏：已挂载知识库 → 意向性对象 → 对象详情 / 库内方案。
 * 数据源：/api/v1/kbases、/api/v1/kbases/:id、/api/v1/solutions。
 * service 模式下经文件交换协议实时读内核；后端不在时 adapter 回退静态扫描。
 * 只读：本面板不做任何写操作；点方案名只把 .lan 载入脚本工作台草稿。
 */
(function () {
  'use strict';

  const $ = (s, r = document) => r.querySelector(s);
  const esc = (s) => String(s == null ? '' : s).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
  const fmtKB = (n) => (n == null ? '—' : n < 1024 ? n + ' B' : (n / 1024).toFixed(1) + ' KB');

  let inited = false;
  let bases = [];
  let selBase = null;   // 当前选中库（api 项）
  let selEntry = null;  // 当前选中对象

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
      '    <div class="intent-toolbar"><span class="ide-hint" id="br-stat">知识库</span><button class="ws-btn ws-btn-small" id="br-refresh">刷新</button></div>' +
      '    <div class="ide-list" id="br-bases" style="max-height:none"></div>' +
      '  </div>' +
      '  <div class="intent-col">' +
      '    <div class="intent-toolbar"><span class="ide-hint" id="br-obj-stat">对象</span><input class="plug-input plug-input-sm" id="br-obj-q" placeholder="过滤 si/名" /></div>' +
      '    <div class="ide-list" id="br-objects" style="max-height:none"></div>' +
      '  </div>' +
      '  <div class="intent-col">' +
      '    <div class="intent-toolbar"><span class="ide-hint">详情</span></div>' +
      '    <div id="br-detail"></div>' +
      '  </div>' +
      '</div>';
    root.querySelector('#br-refresh').addEventListener('click', load);
    root.querySelector('#br-obj-q').addEventListener('input', renderObjects);
    return root;
  }

  function renderBases() {
    const box = $('#br-bases');
    if (!box) return;
    const stat = $('#br-stat');
    if (stat) stat.textContent = `知识库 ${bases.length}`;
    box.innerHTML = bases.length
      ? bases.map((b) =>
        `<div class="ide-item${selBase && String(selBase.id) === String(b.id) ? ' is-active' : ''}" data-id="${esc(b.id)}">` +
        `<b>${esc(b.name || b.id)}</b><span>${b.mounted ? '已挂载' : '未挂载'} · ${b.unitCount ?? b.objects ?? 0} 对象</span></div>`).join('')
      : '<div class="ide-item ide-empty">无知识库</div>';
    box.querySelectorAll('[data-id]').forEach((d) => d.addEventListener('click', () => openBase(d.dataset.id)));
  }

  let curEntries = [];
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
      renderObjects(); renderDetail();
    }));
  }

  function renderDetail() {
    const box = $('#br-detail');
    if (!box) return;
    if (!selBase) { box.innerHTML = '<div class="ide-hint">选择左侧知识库</div>'; return; }
    if (selEntry) {
      const refs = (selEntry.refs || []).map((r) => `<span class="plug-tag">${esc(r)}</span>`).join(' ');
      box.innerHTML =
        `<div class="ide-stat">对象 ${esc(selEntry.id)}</div>` +
        `<div class="ide-list" style="max-height:none">` +
        `<div class="ide-item"><b>名称</b><span>${esc(selEntry.name || selEntry.label || '—')}</span></div>` +
        `<div class="ide-item"><b>SI</b><span>${esc(selEntry.si != null ? selEntry.si : selEntry.id)}</span></div>` +
        `<div class="ide-item"><b>体积</b><span>${fmtKB(selEntry.size)}</span></div>` +
        `<div class="ide-item"><b>引用</b><span>${refs || '—'}</span></div>` +
        `</div>`;
      return;
    }
    box.innerHTML =
      `<div class="ide-stat">${esc(selBase.name || selBase.id)}</div>` +
      `<div class="ide-list" style="max-height:none">` +
      `<div class="ide-item"><b>登记</b><span>SI ${esc(selBase.id)}</span></div>` +
      `<div class="ide-item"><b>语境</b><span>${esc(selBase.context != null ? selBase.context : '—')}</span></div>` +
      `<div class="ide-item"><b>对象</b><span>${curEntries.length}</span></div>` +
      `<div class="ide-item"><b>体积</b><span>${fmtKB(selBase.totalSize)}</span></div>` +
      `<div class="ide-item"><b>依赖</b><span>${(selBase.depends || []).map(esc).join(', ') || '—'}</span></div>` +
      `</div>`;
  }

  async function openBase(id) {
    try {
      const d = await apiGet('/kbases/' + encodeURIComponent(id));
      selBase = d; selEntry = null;
      curEntries = d.entries || [];
      renderBases(); renderObjects(); renderDetail();
      status(`已载入 ${d.name}：${curEntries.length} 个对象`);
    } catch (e) { status('载入失败：' + e.message); }
  }

  async function load() {
    try {
      const [kb, sol] = await Promise.all([apiGet('/kbases'), apiGet('/solutions')]);
      bases = (kb || []).filter((b) => b.kind === 'units' || b.mounted);
      if (selBase && !bases.some((b) => String(b.id) === String(selBase.id))) { selBase = null; curEntries = []; selEntry = null; }
      renderBases();
      if (selBase) await openBase(selBase.id);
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
