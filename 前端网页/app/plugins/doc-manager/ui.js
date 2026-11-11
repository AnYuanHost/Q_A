/**
 * 文档管理（前端侧）—— DocManage_KRS 追踪看板
 *
 * 顶栏 = 状态统计 + 同步/检查/清理按钮；列表 = 在册文档记录（集合/状态过滤、
 * 关键词检索）；行点击 → DocView 打开预览；行尾 ✕ → 注销记录。
 */
(function () {
  'use strict';
  const esc = (s) => String(s == null ? '' : s).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
  const ST = { ok: ['一致', '#57c98b'], tracked: ['在册', '#8aa'], changed: ['已变更', '#f2a93b'], missing: ['缺失', '#e05555'], removed: ['已注销', '#666'], untracked: ['未登记', '#888'], '?': ['?', '#555'] };

  window.QAPluginHost.registerUI('doc-manager', (host) => {
    const el = document.createElement('div');
    el.className = 'plug-panel';
    el.style.cssText = 'display:flex;flex-direction:column;height:100%;min-height:0;padding:10px 14px';
    el.innerHTML =
      '<div class="plug-row" style="flex:none">' +
      '<button class="ws-btn ws-btn-small ws-btn-accent" id="dm-sync">同步扫描</button>' +
      '<button class="ws-btn ws-btn-small" id="dm-check">变更检查</button>' +
      '<button class="ws-btn ws-btn-small" id="dm-prune" title="注销全部缺失记录">缺失清理</button>' +
      '<span class="ide-hint" id="dm-stat" style="margin:0"></span></div>' +
      '<div class="plug-row" style="flex:none">' +
      '<select class="filter-select" id="dm-col"><option value="">全部集合</option><option value="kernel">内核文档</option><option value="krs">知识库手册</option><option value="obsidian">知识域笔记</option><option value="app">生态侧文档</option><option value="project">项目文档</option><option value="entries">知识条目</option></select>' +
      '<select class="filter-select" id="dm-status"><option value="">全部状态</option><option value="ok">一致</option><option value="changed">已变更</option><option value="missing">缺失</option><option value="tracked">在册</option></select>' +
      '<input class="plug-input" id="dm-q" placeholder="检索记录…" /><button class="ws-btn ws-btn-small" id="dm-go">搜</button></div>' +
      '<div class="ide-list" id="dm-list" style="flex:1;max-height:none;overflow:auto"></div>';

    const $ = (s) => el.querySelector(s);
    const list = $('#dm-list');
    let busy = false;

    const badge = (st) => { const [t, c] = ST[st] || ST['?']; return `<i class="doc-tag" style="color:${c};border-color:${c}">${t}</i>`; };

    async function stats() {
      try {
        const s = await host.call('doc-manager', 'stats', {});
        $('#dm-stat').textContent = `在册 ${s.total}` +
          Object.entries(s.byStatus || {}).map(([k, v]) => ` · ${(ST[k] || [k])[0]} ${v}`).join('');
      } catch (e) { $('#dm-stat').textContent = e.message; }
    }

    async function load() {
      const q = $('#dm-q').value.trim();
      const args = { collection: $('#dm-col').value || undefined, status: $('#dm-status').value || undefined, limit: 300 };
      list.innerHTML = '<div class="ide-item ide-empty">加载中…</div>';
      try {
        const r = q ? await host.call('doc-manager', 'search', { q, limit: 300 })
                    : await host.call('doc-manager', 'list', args);
        const items = r.items || r.results || [];
        list.innerHTML = items.length ? '' : '<div class="ide-item ide-empty">无记录</div>';
        for (const it of items) {
          const row = document.createElement('div');
          row.className = 'ide-item';
          row.innerHTML = `<b>${badge(it.status)}${esc(it.file.split('/').pop())}</b><span>${esc(it.file)}</span><button class="kb-op kb-op-x" data-del title="注销记录">✕</button>`;
          row.querySelector('b').addEventListener('click', () => {
            if (window.DocView) DocView.openById(it.docIndexId).catch((e) => host.status('预览失败：' + e.message));
          });
          row.querySelector('[data-del]').addEventListener('click', async (ev) => {
            ev.stopPropagation();
            try { await host.call('doc-manager', 'deregister', { id: it.id }); host.status('已注销：' + it.file); load(); stats(); }
            catch (e) { host.status('注销失败：' + e.message); }
          });
          list.appendChild(row);
        }
      } catch (e) { list.innerHTML = `<div class="ide-item ide-empty">${esc(e.message)}</div>`; }
    }

    async function run(cmd, label) {
      if (busy) { host.status('管理操作进行中…'); return; }
      busy = true;
      $('#dm-stat').textContent = label + '中…（大集合需数十秒）';
      try {
        const r = await host.call('doc-manager', cmd, { collection: $('#dm-col').value || undefined });
        host.status(label + '完成：' + JSON.stringify(r));
      } catch (e) { host.status(label + '失败：' + e.message); }
      busy = false;
      load(); stats();
    }

    $('#dm-sync').addEventListener('click', () => run('sync', '同步扫描'));
    $('#dm-check').addEventListener('click', () => run('check', '变更检查'));
    $('#dm-prune').addEventListener('click', () => run('prune', '缺失清理'));
    $('#dm-go').addEventListener('click', load);
    $('#dm-q').addEventListener('keydown', (e) => { if (e.key === 'Enter') load(); });
    $('#dm-col').addEventListener('change', load);
    $('#dm-status').addEventListener('change', load);

    load(); stats();
    return { title: '文档管理', element: el };
  });
})();
