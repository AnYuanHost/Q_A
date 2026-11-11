/**
 * 文档检索（前端侧）—— 全页文档浏览器
 *
 * 挂载于 #ws-plugin-body：左栏 = 集合过滤 + 搜索 + 文档列表（按目录分组），
 * 右栏 = DocView.render 渲染的 markdown 阅读区。
 * 同时注册 `window.QADocs.open(id)` 供侧栏/其他面板深链打开指定文档。
 */
(function () {
  'use strict';
  const esc = (s) => String(s == null ? '' : s).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');

  window.QAPluginHost.registerUI('docs-index', (host) => {
    const el = document.createElement('div');
    el.className = 'plug-panel';
    el.style.cssText = 'display:flex;flex-direction:column;height:100%;min-height:0;padding:10px 14px';
    el.innerHTML =
      '<div class="plug-row" style="flex:none">' +
      '<select class="filter-select" id="di-col"><option value="">全部集合</option></select>' +
      '<input class="plug-input" id="di-q" placeholder="搜索标题/正文…" />' +
      '<button class="ws-btn ws-btn-small" id="di-go">搜</button>' +
      '<button class="ws-btn ws-btn-small" id="di-refresh" title="重建索引">重建索引</button>' +
      '<span class="ide-hint" id="di-stat" style="margin:0"></span></div>' +
      '<div class="doc-browser" style="flex:1;display:grid;grid-template-columns:minmax(240px,320px) 1fr;gap:12px;min-height:0">' +
      '  <div class="ide-list" id="di-list" style="max-height:none;height:100%;overflow:auto"></div>' +
      '  <div id="di-view" class="doc-body" style="border:1px solid var(--line);border-radius:8px;overflow:auto;background:rgba(0,0,0,.15)"><div class="ide-hint" style="padding:20px">← 左侧选择文档，或搜索后点击结果</div></div>' +
      '</div>';

    const $ = (s) => el.querySelector(s);
    const list = $('#di-list');
    const view = $('#di-view');
    let docs = [];          // 当前列表项（list 或 search 结果）
    let mode = 'browse';    // browse | search
    let curId = null;

    const renderMd = (text) => (window.DocView ? DocView.render(text) : '<pre>' + esc(text) + '</pre>');

    async function openDoc(id) {
      try {
        const d = await host.call('docs-index', 'read', { id });
        curId = id;
        view.innerHTML = renderMd(d.text);
        view.scrollTop = 0;
        list.querySelectorAll('[data-id]').forEach((x) => x.classList.toggle('is-active', x.dataset.id === id));
        $('#di-stat').textContent = d.file;
      } catch (e) { host.status('读取失败：' + e.message); }
    }

    function renderListItems(items) {
      list.innerHTML = items.length
        ? items.map((d) =>
          `<div class="ide-item${d.id === curId ? ' is-active' : ''}" data-id="${esc(d.id)}">` +
          `<b>${esc(d.title)}</b><span>${d.collectionTitle ? `<i class="doc-tag">${esc(d.collectionTitle)}</i>` : ''}${esc(d.snippet || d.file)}</span></div>`
        ).join('')
        : '<div class="ide-item ide-empty">无文档</div>';
      list.querySelectorAll('[data-id]').forEach((x) => x.addEventListener('click', () => openDoc(x.dataset.id)));
    }

    /** 浏览模式：按目录分组展示当前集合文档 */
    async function browse() {
      mode = 'browse';
      const col = $('#di-col').value;
      list.innerHTML = '<div class="ide-item ide-empty">加载中…</div>';
      const r = await host.call('docs-index', 'list', { collection: col || undefined, limit: 500 });
      docs = r.items;
      // 按目录分组：目录头可折叠
      const groups = new Map();
      for (const d of docs) {
        const g = d.dir || '(根)';
        if (!groups.has(g)) groups.set(g, []);
        groups.get(g).push(d);
      }
      list.innerHTML = '';
      if (!docs.length) { list.innerHTML = '<div class="ide-item ide-empty">该集合暂无文档</div>'; return; }
      for (const [dir, items] of groups) {
        const head = document.createElement('div');
        head.className = 'ide-item';
        head.innerHTML = `<b>▾ ${esc(dir)}</b><span>${items.length}</span>`;
        const sub = document.createElement('div');
        for (const d of items) {
          const row = document.createElement('div');
          row.className = 'ide-item' + (d.id === curId ? ' is-active' : '');
          row.dataset.id = d.id;
          row.style.paddingLeft = '20px';
          row.innerHTML = `<b>${esc(d.title)}</b>`;
          row.addEventListener('click', () => openDoc(d.id));
          sub.appendChild(row);
        }
        head.addEventListener('click', () => { sub.hidden = !sub.hidden; head.querySelector('b').textContent = (sub.hidden ? '▸ ' : '▾ ') + dir; });
        list.appendChild(head);
        list.appendChild(sub);
      }
    }

    async function search() {
      const q = $('#di-q').value.trim();
      if (!q) { browse(); return; }
      mode = 'search';
      const col = $('#di-col').value;
      const r = await host.call('docs-index', 'search', { q, collection: col || undefined, limit: 100 });
      docs = r.results;
      $('#di-stat').textContent = `命中 ${r.total} / ${r.docs}`;
      renderListItems(r.results);
    }

    async function initCols() {
      const r = await host.call('docs-index', 'collections', {});
      const sel = $('#di-col');
      sel.innerHTML = '<option value="">全部集合</option>' +
        r.collections.map((c) => `<option value="${c.id}">${esc(c.title)}（${c.count}）</option>`).join('');
      $('#di-stat').textContent = `共 ${r.collections.reduce((a, c) => a + c.count, 0)} 篇`;
    }

    $('#di-go').addEventListener('click', search);
    $('#di-q').addEventListener('keydown', (e) => { if (e.key === 'Enter') search(); });
    $('#di-col').addEventListener('change', browse);
    $('#di-refresh').addEventListener('click', async () => {
      const s = await host.call('docs-index', 'refresh', {});
      host.status(`索引已重建：${s.docs} 篇`);
      initCols(); browse();
    });

    // 深链入口：其他面板可 window.QADocs.open('krs:KRS/...md')
    window.QADocs = { open: openDoc };

    initCols().then(browse).catch((e) => { list.innerHTML = `<div class="ide-item ide-empty">${esc(e.message)}</div>`; });
    return { title: '文档浏览', element: el };
  });
})();
