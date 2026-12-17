/**
 * 工作区侧边栏面板（内置贡献）
 *
 * 面板只做"外壳 + 调用插件命令"，具体能力由插件提供（outline / pi-helper / snippets / maplib / kbase-manager / docs-index）。
 * 这样新增能力 = 新增插件，不必改工作区。
 */
(function () {
  'use strict';

  const $ = (s, r = document) => r.querySelector(s);
  const scriptEl = () => $('#ws-lan');
  const piEl = () => $('#ws-pi');
  const esc = (s) => String(s == null ? '' : s)
    .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;');

  function insertTo(el, text) {
    if (!el) { QAPluginHost.status('请先打开「工作区」'); return; }
    const s = el.selectionStart == null ? el.value.length : el.selectionStart;
    const e = el.selectionEnd == null ? s : el.selectionEnd;
    el.value = el.value.slice(0, s) + text + el.value.slice(e);
    el.selectionStart = el.selectionEnd = s + text.length;
    el.dispatchEvent(new Event('input'));
    el.focus();
  }

  function gotoLine(el, line) {
    if (!el) return;
    const lines = el.value.split('\n');
    let off = 0;
    for (let i = 0; i < line - 1 && i < lines.length; i++) off += lines[i].length + 1;
    el.focus();
    el.setSelectionRange(off, off + (lines[line - 1] || '').length);
    const lh = 21; // ≈ 行高（px），仅用于滚动定位
    el.scrollTop = Math.max(0, (line - 1) * lh - 40);
  }

  const debounce = (fn, ms) => { let t; return (...a) => { clearTimeout(t); t = setTimeout(() => fn(...a), ms); }; };

  async function safe(fn, fallback) {
    try { return await fn(); } catch (e) { QAPluginHost.status('插件调用失败：' + e.message); return fallback; }
  }

  /* ---------- 面板 1：大纲 ---------- */
  const outlinePanel = {
    title: '大纲',
    render(el) {
      el.innerHTML = '<div class="ide-hint">解析当前 .lan 的节点与状态</div><div class="ide-list" id="ide-outline"></div>';
      const box = el.querySelector('#ide-outline');
      const refresh = async () => {
        const r = await safe(() => QAPluginHost.call('outline', 'outline', { lan: scriptEl() ? scriptEl().value : '' }), null);
        if (!r) { box.innerHTML = '<div class="ide-item ide-empty">插件不可用（需实时后端）</div>'; return; }
        box.innerHTML = r.nodes.length
          ? r.nodes.map((n) => `<div class="ide-item" data-line="${Number(n.line) || 0}"><b>${esc(n.name || '—')}</b><span>${esc(n.state)} · L${Number(n.line) || 0}</span></div>`).join('')
          : '<div class="ide-item ide-empty">无节点</div>';
        box.querySelectorAll('[data-line]').forEach((d) => d.addEventListener('click', () => {
          const line = Number(d.dataset.line);
          gotoLine(scriptEl(), line);
          // 联动：按行号找到流图节点并高亮
          const g = window.WorkspaceStore ? WorkspaceStore.get('flow') : null;
          const n = g && g.nodes ? g.nodes.find((x) => x.line === line) : null;
          if (window.WorkspaceStore) WorkspaceStore.set('selectedNode', n ? n.id : null);
        }));
      };
      if (scriptEl()) scriptEl().addEventListener('input', debounce(refresh, 500));
      refresh();
    },
  };

  /* ---------- 面板 2：参数表 ---------- */
  const piPanel = {
    title: '参数表',
    render(el) {
      el.innerHTML =
        '<div class="ide-hint">检查脚本参数是否在 .pi 登记</div>' +
        '<div class="ide-list" id="ide-pi-list"></div>' +
        '<div class="plug-row" style="margin-top:8px">' +
        '  <button class="ws-btn ws-btn-small" id="ide-pi-fill">补齐缺失</button>' +
        '  <button class="ws-btn ws-btn-small" id="ide-pi-prune">清理未用</button>' +
        '</div>';
      const box = el.querySelector('#ide-pi-list');
      const refresh = async () => {
        const r = await safe(() => QAPluginHost.call('pi-helper', 'check', { lan: scriptEl() ? scriptEl().value : '', pi: piEl() ? piEl().value : '' }), null);
        if (!r) { box.innerHTML = '<div class="ide-item ide-empty">插件不可用</div>'; return; }
        const rows = [
          ...r.missing.map((p) => `<div class="ide-item"><b>${esc(p)}</b><span>缺失</span></div>`),
          ...r.unused.map((p) => `<div class="ide-item"><b>${esc(p)}</b><span>未使用</span></div>`),
        ];
        box.innerHTML = rows.length ? rows.join('') : '<div class="ide-item ide-empty">全部匹配 ✓</div>';
      };
      el.querySelector('#ide-pi-fill').addEventListener('click', async () => {
        const r = await safe(() => QAPluginHost.call('pi-helper', 'fill', { lan: scriptEl() ? scriptEl().value : '', pi: piEl() ? piEl().value : '' }), null);
        if (!r) return;
        if (!r.added.length) { QAPluginHost.status('没有缺失参数'); return; }
        if (piEl()) { piEl().value = r.pi; piEl().dispatchEvent(new Event('input')); }
        QAPluginHost.status('已补齐 ' + r.added.length + ' 行');
        refresh();
      });
      el.querySelector('#ide-pi-prune').addEventListener('click', async () => {
        const r = await safe(() => QAPluginHost.call('pi-helper', 'prune', { lan: scriptEl() ? scriptEl().value : '', pi: piEl() ? piEl().value : '' }), null);
        if (!r) return;
        if (piEl()) { piEl().value = r.pi; piEl().dispatchEvent(new Event('input')); }
        QAPluginHost.status('已清理 ' + r.removed.length + ' 个未用参数');
        refresh();
      });
      if (scriptEl()) scriptEl().addEventListener('input', debounce(refresh, 600));
      if (piEl()) piEl().addEventListener('input', debounce(refresh, 600));
      refresh();
    },
  };

  /* ---------- 面板 3：片段 ---------- */
  const snippetsPanel = {
    title: '片段',
    render(el) {
      el.innerHTML = '<div class="ide-hint">点击插入到脚本光标处</div><div class="ide-list" id="ide-snips"></div>';
      const box = el.querySelector('#ide-snips');
      safe(() => QAPluginHost.call('snippets', 'list', {}), null).then(async (r) => {
        if (!r) { box.innerHTML = '<div class="ide-item ide-empty">插件不可用</div>'; return; }
        box.innerHTML = r.snippets.map((s) => `<div class="ide-item" data-id="${esc(s.id)}"><b>${esc(s.title)}</b><span>${esc(s.desc)}</span></div>`).join('');
        box.querySelectorAll('[data-id]').forEach((d) => d.addEventListener('click', async () => {
          const s = await safe(() => QAPluginHost.call('snippets', 'get', { id: d.dataset.id }), null);
          if (s) { insertTo(scriptEl(), s.lan); QAPluginHost.status('已插入：' + s.title); }
        }));
      });
    },
  };

  /* ---------- 面板 3.5：版本对比 ---------- */
  const versionPanel = {
    title: '版本',
    render(el) {
      el.innerHTML =
        '<div class="plug-row"><input class="plug-input" id="ide-ver-name" placeholder="快照名（可空）" /><button class="ws-btn ws-btn-small" id="ide-ver-save">保存</button></div>' +
        '<div class="ide-list" id="ide-ver-list"></div>' +
        '<div class="sd-lines" id="ide-ver-diff" hidden></div>';
      const list = el.querySelector('#ide-ver-list');
      const diffBox = el.querySelector('#ide-ver-diff');

      const refresh = async () => {
        const r = await safe(() => QAPluginHost.call('script-diff', 'list', {}), null);
        if (!r) { list.innerHTML = '<div class="ide-item ide-empty">插件不可用</div>'; return; }
        list.innerHTML = r.snapshots.length
          ? r.snapshots.map((s) => `<div class="ide-item" data-id="${esc(s.id)}"><b>${esc(s.name)}</b><span>${s.lanLines} 行</span></div>`).join('')
          : '<div class="ide-item ide-empty">尚无快照</div>';
        list.querySelectorAll('[data-id]').forEach((d) => d.addEventListener('click', () => showDiff(d.dataset.id)));
      };

      const showDiff = async (id) => {
        const r = await safe(() => QAPluginHost.call('script-diff', 'diff', { id, lan: scriptEl() ? scriptEl().value : '', pi: piEl() ? piEl().value : '' }), null);
        if (!r) return;
        diffBox.hidden = false;
        diffBox.innerHTML =
          `<div class="sd-stat">「${esc(r.name)}」 .lan +${r.lan.stat.add}/−${r.lan.stat.del}；.pi +${r.pi.stat.add}/−${r.pi.stat.del}</div>` +
          r.lan.ops.map((o) => `<div class="sd-line sd-${o.type}"><span class="sd-sign">${o.type === 'add' ? '+' : o.type === 'del' ? '−' : ' '}</span>${esc(o.text) || ' '}</div>`).join('');
        QAPluginHost.status('已对比：' + r.name);
      };

      el.querySelector('#ide-ver-save').addEventListener('click', async () => {
        const name = el.querySelector('#ide-ver-name').value.trim();
        const r = await safe(() => QAPluginHost.call('script-diff', 'save', { name, lan: scriptEl() ? scriptEl().value : '', pi: piEl() ? piEl().value : '' }), null);
        if (r) { QAPluginHost.status('已保存快照：' + r.name); el.querySelector('#ide-ver-name').value = ''; refresh(); }
      });
      refresh();
    },
  };

  /* ---------- 面板 4：映射库 ---------- */
  const maplibPanel = {
    title: '映射库',
    render(el) {
      el.innerHTML =
        '<div class="plug-row"><input class="plug-input" id="ide-map-q" placeholder="搜索映射名 / 定义域 / 值域" /><button class="ws-btn ws-btn-small" id="ide-map-go">搜</button></div>' +
        '<div class="ide-list" id="ide-map-list"></div>';
      const box = el.querySelector('#ide-map-list');
      const run = async () => {
        const q = el.querySelector('#ide-map-q').value.trim();
        const r = await safe(() => QAPluginHost.call('maplib', 'search', { q, limit: 60 }), null);
        if (!r) { box.innerHTML = '<div class="ide-item ide-empty">插件不可用</div>'; return; }
        box.innerHTML = r.results.length
          ? r.results.map((x) => `<div class="ide-item" data-name="${esc(x.name)}"><b>${esc(x.name)}</b><span>${esc(x.domain)} → ${esc(x.range)}</span></div>`).join('')
          : '<div class="ide-item ide-empty">无匹配</div>';
        box.querySelectorAll('[data-name]').forEach((d) => d.addEventListener('click', async () => {
          const n = await safe(() => QAPluginHost.call('maplib', 'node', { name: d.dataset.name }), null);
          if (n) { insertTo(scriptEl(), n.lan); QAPluginHost.status('已插入节点：' + n.name + '（请替换参数占位）'); }
        }));
      };
      el.querySelector('#ide-map-go').addEventListener('click', run);
      el.querySelector('#ide-map-q').addEventListener('keydown', (e) => { if (e.key === 'Enter') run(); });
      run();
    },
  };

  /* ---------- 面板 5：知识库 ---------- */
  const kbasePanel = {
    title: '知识库',
    render(el) {
      el.innerHTML =
        '<div class="plug-row"><input class="plug-input" id="ide-kb-q" placeholder="搜索知识域" /><button class="ws-btn ws-btn-small" id="ide-kb-go">搜</button></div>' +
        '<div class="ide-stat" id="ide-kb-stat"></div><div class="ide-list" id="ide-kb-list"></div>';
      const list = el.querySelector('#ide-kb-list');
      safe(() => QAPluginHost.call('kbase-manager', 'stats', {}), null).then((s) => {
        if (s) el.querySelector('#ide-kb-stat').textContent = `单元 ${s.units} · 知识域 ${s.notes} · 双链 ${s.links}`;
      });
      const run = async () => {
        const q = el.querySelector('#ide-kb-q').value.trim();
        const r = await safe(() => QAPluginHost.call('kbase-manager', 'search', { q }), null);
        if (!r) { list.innerHTML = '<div class="ide-item ide-empty">插件不可用</div>'; return; }
        list.innerHTML = r.results.length
          ? r.results.map((x) => `<div class="ide-item"><b>${esc(x.title)}</b><span>${esc(x.snippet || x.file)}</span></div>`).join('')
          : '<div class="ide-item ide-empty">无匹配</div>';
      };
      el.querySelector('#ide-kb-go').addEventListener('click', run);
      el.querySelector('#ide-kb-q').addEventListener('keydown', (e) => { if (e.key === 'Enter') run(); });
    },
  };

  /* ---------- 面板 6：文档 ---------- */
  const docsPanel = {
    title: '文档',
    render(el) {
      el.innerHTML =
        '<div class="plug-row"><select class="filter-select" id="ide-doc-col"><option value="">全部集合</option></select></div>' +
        '<div class="plug-row"><input class="plug-input" id="ide-doc-q" placeholder="搜索文档（标题/正文）" /><button class="ws-btn ws-btn-small" id="ide-doc-go">搜</button></div>' +
        '<div class="ide-stat" id="ide-doc-stat"></div>' +
        '<div class="ide-list" id="ide-doc-list"></div>';
      const list = el.querySelector('#ide-doc-list');
      const open = (id) => {
        if (!window.DocView) return;
        DocView.openById(id).catch((e) => QAPluginHost.status('打开失败：' + e.message));
      };
      safe(() => QAPluginHost.call('docs-index', 'collections', {}), null).then((r) => {
        if (!r) return;
        el.querySelector('#ide-doc-col').innerHTML = '<option value="">全部集合</option>' +
          r.collections.map((c) => `<option value="${c.id}">${esc(c.title)}（${c.count}）</option>`).join('');
        el.querySelector('#ide-doc-stat').textContent = `共 ${r.collections.reduce((a, c) => a + c.count, 0)} 篇 · 点击查看全文`;
      });
      const run = async () => {
        const q = el.querySelector('#ide-doc-q').value.trim();
        const col = el.querySelector('#ide-doc-col').value;
        if (!q) {
          const r = await safe(() => QAPluginHost.call('docs-index', 'list', { collection: col || undefined, limit: 200 }), null);
          if (!r) { list.innerHTML = '<div class="ide-item ide-empty">插件不可用</div>'; return; }
          el.querySelector('#ide-doc-stat').textContent = `${r.total} 篇 · 点击查看全文`;
          list.innerHTML = r.items.length
            ? r.items.map((x) => `<div class="ide-item" data-id="${esc(x.id)}"><b>${esc(x.title)}</b><span>${esc(x.file)}</span></div>`).join('')
            : '<div class="ide-item ide-empty">该集合暂无文档</div>';
        } else {
          const r = await safe(() => QAPluginHost.call('docs-index', 'search', { q, collection: col || undefined, limit: 40 }), null);
          if (!r) { list.innerHTML = '<div class="ide-item ide-empty">插件不可用</div>'; return; }
          el.querySelector('#ide-doc-stat').textContent = `命中 ${r.total} · 点击查看全文`;
          list.innerHTML = r.results.length
            ? r.results.map((x) => `<div class="ide-item" data-id="${esc(x.id)}"><b><i class="doc-tag">${esc(x.collectionTitle)}</i>${esc(x.title)}</b><span>${esc(x.snippet || x.file)}</span></div>`).join('')
            : '<div class="ide-item ide-empty">无匹配</div>';
        }
        list.querySelectorAll('[data-id]').forEach((d) => d.addEventListener('click', () => open(d.dataset.id)));
      };
      el.querySelector('#ide-doc-go').addEventListener('click', run);
      el.querySelector('#ide-doc-q').addEventListener('keydown', (e) => { if (e.key === 'Enter') run(); });
      el.querySelector('#ide-doc-col').addEventListener('change', run);
      run();
    },
  };

  /* ---------- 面板 6.5：文档管理（DocManage_KRS 追踪） ---------- */
  const docMgrPanel = {
    title: '文档管理',
    render(el) {
      el.innerHTML =
        '<div class="ide-stat" id="ide-dm-stat"></div>' +
        '<div class="plug-row"><button class="ws-btn ws-btn-small" id="ide-dm-open">打开管理面板</button>' +
        '<button class="ws-btn ws-btn-small" id="ide-dm-check">变更检查</button></div>' +
        '<div class="ide-list" id="ide-dm-list" style="max-height:160px"></div>';
      const list = el.querySelector('#ide-dm-list');
      const refresh = async () => {
        const s = await safe(() => QAPluginHost.call('doc-manager', 'stats', {}), null);
        if (!s) { el.querySelector('#ide-dm-stat').textContent = '插件不可用（需实时后端）'; return; }
        el.querySelector('#ide-dm-stat').textContent = `在册 ${s.total}` +
          Object.entries(s.byStatus || {}).map(([k, v]) => ` · ${{ ok: '一致', changed: '已变更', missing: '缺失', tracked: '在册' }[k] || k} ${v}`).join('');
        const r = await safe(() => QAPluginHost.call('doc-manager', 'list', { status: 'changed', limit: 20 }), null);
        const items = (r && r.items) || [];
        list.innerHTML = items.length
          ? items.map((x) => `<div class="ide-item" data-id="${esc(x.docIndexId)}"><b><i class="doc-tag" style="color:#f2a93b;border-color:#f2a93b">已变更</i>${esc(x.file.split('/').pop())}</b><span>${esc(x.file)}</span></div>`).join('')
          : '<div class="ide-item ide-empty">无变更文档</div>';
        list.querySelectorAll('[data-id]').forEach((d) => d.addEventListener('click', () => {
          if (window.DocView) DocView.openById(d.dataset.id).catch((e) => QAPluginHost.status('预览失败：' + e.message));
        }));
      };
      el.querySelector('#ide-dm-open').addEventListener('click', () => { if (window.IDEOpenPlugin) IDEOpenPlugin('doc-manager', '文档管理'); });
      el.querySelector('#ide-dm-check').addEventListener('click', async () => {
        el.querySelector('#ide-dm-stat').textContent = '变更检查中…（大集合需数十秒）';
        const r = await safe(() => QAPluginHost.call('doc-manager', 'check', {}), null);
        if (r) QAPluginHost.status(`检查完成：ok ${r.ok} · 变更 ${r.changed} · 缺失 ${r.missing} · 未登记 ${r.untracked}`);
        refresh();
      });
      refresh();
    },
  };

  /* ---------- 面板 7：知识条目 ---------- */
  const kwPanel = {
    title: '知识条目',
    render(el) {
      el.innerHTML =
        '<div class="plug-row"><input class="plug-input" id="ide-kw-title" placeholder="条目标题" /></div>' +
        '<textarea class="intent-textarea intent-textarea-sm" id="ide-kw-body" placeholder="正文（Markdown）"></textarea>' +
        '<div class="plug-row" style="margin-top:6px"><button class="ws-btn ws-btn-small" id="ide-kw-save">保存</button><button class="ws-btn ws-btn-small" id="ide-kw-refresh">刷新</button></div>' +
        '<div class="ide-list" id="ide-kw-list"></div>';
      const list = el.querySelector('#ide-kw-list');
      const refresh = async () => {
        const r = await safe(() => QAPluginHost.call('kbase-write', 'list', {}), null);
        if (!r) { list.innerHTML = '<div class="ide-item ide-empty">插件不可用</div>'; return; }
        list.innerHTML = r.items.length
          ? r.items.map((it) => `<div class="ide-item" data-id="${it.id}"><b>${esc(it.title)}</b><span>${(it.tags || []).join('、') || '—'}</span></div>`).join('')
          : '<div class="ide-item ide-empty">尚无条目</div>';
        list.querySelectorAll('[data-id]').forEach((d) => d.addEventListener('click', async () => {
          const g = await safe(() => QAPluginHost.call('kbase-write', 'get', { id: d.dataset.id }), null);
          if (!g) return;
          el.querySelector('#ide-kw-title').value = g.item.title;
          el.querySelector('#ide-kw-body').value = g.content.replace(/^#\s*.+\n/, '').replace(/标签：.+\n/, '').trim();
          QAPluginHost.status('已加载：' + g.item.title);
        }));
      };
      el.querySelector('#ide-kw-save').addEventListener('click', async () => {
        const title = el.querySelector('#ide-kw-title').value.trim();
        if (!title) { QAPluginHost.status('请填写标题'); return; }
        const r = await safe(() => QAPluginHost.call('kbase-write', 'save', { title, content: el.querySelector('#ide-kw-body').value, tags: [] }), null);
        if (r) { QAPluginHost.status('已保存：' + r.item.title); refresh(); }
      });
      el.querySelector('#ide-kw-refresh').addEventListener('click', refresh);
      refresh();
    },
  };

  /* ---------- 面板 7.5：需求生成（文档驱动） ---------- */
  const demandPanel = {
    title: '需求生成',
    render(el) {
      el.innerHTML =
        '<div class="plug-row"><input class="plug-input" id="ide-need" placeholder="需求：无符号相加 / 新建元素…" /><button class="ws-btn ws-btn-small" id="ide-need-go">生成</button></div>' +
        '<div class="ide-stat" id="ide-need-stat"></div>' +
        '<div class="ide-list" id="ide-need-list"></div>';
      const list = el.querySelector('#ide-need-list');

      const insert = (c) => {
        WorkspaceActions.insertScript(c.lan);
        const pi = piEl();
        if (pi) {
          pi.value = (pi.value.replace(/\s+$/, '') + '\n' + c.pi.join('\n') + '\n').replace(/^\n+/, '');
          pi.dispatchEvent(new Event('input'));
        }
        WorkspaceActions.validate();
        WorkspaceActions.refreshFlow();
      };

      const run = async () => {
        const need = el.querySelector('#ide-need').value.trim();
        if (!need) { QAPluginHost.status('请输入需求'); return; }
        const r = await safe(() => QAPluginHost.call('script-composer', 'composeByNeed', { need }), null);
        if (!r) return;
        list.innerHTML = r.candidates.map((c, i) =>
          `<div class="ide-item" data-name="${c.name}"><b>${i === 0 ? '★ ' : ''}${esc(c.name)}</b><span>${esc(c.domain)} → ${esc(c.range)}</span></div>`
        ).join('');
        list.querySelectorAll('[data-name]').forEach((d) => d.addEventListener('click', async () => {
          const c = await safe(() => QAPluginHost.call('script-composer', 'compose', { name: d.dataset.name }), null);
          if (!c) return;
          insert(c);
          el.querySelector('#ide-need-stat').textContent = '已插入 ' + c.name;
          QAPluginHost.status('已插入：' + c.name);
        }));
        insert(r);
        el.querySelector('#ide-need-stat').textContent = `${r.candidates.length} 个候选 · 已插入 ${r.name}`;
        QAPluginHost.status('已生成并插入：' + r.name + (r.validation.length ? `（${r.validation.length} 条提示）` : ''));
      };

      el.querySelector('#ide-need-go').addEventListener('click', run);
      el.querySelector('#ide-need').addEventListener('keydown', (e) => { if (e.key === 'Enter') run(); });
    },
  };

  /* ---------- 面板：资源管理器 ---------- */
  const fmtKB = (n) => (n == null ? '' : n < 1024 ? n + ' B' : (n / 1024).toFixed(1) + ' KB');

  async function apiGet(pathWithQuery) {
    const r = await fetch('/api/v1' + pathWithQuery);
    const j = await r.json();
    if (!j.ok) throw new Error(j.error || 'HTTP ' + r.status);
    return j.data;
  }

  async function apiPost(pathWithQuery, body) {
    const r = await fetch('/api/v1' + pathWithQuery, {
      method: 'POST', headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify(body || {}),
    });
    const j = await r.json();
    if (!j.ok) throw new Error(j.error || 'HTTP ' + r.status);
    return j.data;
  }

  async function openFile(node) {
    try {
      const d = await apiGet(`/files/read?scope=${encodeURIComponent(filesPanel.scope)}&path=${encodeURIComponent(node.path)}`);
      if (node.ext === '.lan') {
        WorkspaceActions.setLan(d.text);
        Workbench.selectTab('script');
        WorkspaceActions.validate(); WorkspaceActions.refreshFlow();
        QAPluginHost.status('已载入脚本：' + node.name);
      } else if (node.ext === '.pi') {
        WorkspaceActions.setPi(d.text);
        Workbench.selectTab('script');
        QAPluginHost.status('已载入参数表：' + node.name);
      } else {
        Workbench.output(`===== ${d.path} (${fmtKB(d.size)}) =====\n` + d.text.slice(0, 6000));
        QAPluginHost.status('已预览：' + node.name);
      }
    } catch (e) { QAPluginHost.status('读取失败：' + e.message); }
  }

  function renderTree(nodes, level, box) {
    for (const n of nodes) {
      const row = document.createElement('div');
      row.className = 'ide-item';
      row.style.paddingLeft = (6 + level * 12) + 'px';
      if (n.type === 'dir') {
        row.innerHTML = `<b>▾ ${esc(n.name)}</b>`;
        box.appendChild(row);
        let sub = null;
        if (n.children) { sub = document.createElement('div'); renderTree(n.children, level + 1, sub); box.appendChild(sub); }
        row.addEventListener('click', () => {
          if (!sub) return;
          sub.hidden = !sub.hidden;
          row.querySelector('b').textContent = (sub.hidden ? '▸ ' : '▾ ') + n.name;
        });
      } else {
        row.innerHTML = `<b>${esc(n.name)}</b><span>${fmtKB(n.size)}</span>`;
        row.addEventListener('click', () => openFile(n));
        box.appendChild(row);
      }
    }
  }

  /* ---------- 面板：案例脚本 ---------- */
  // 列出 KRS/Data/KRS_Solution/cases 下的 .lan/.pi 成对脚本，
  // 点击把同名 .lan/.pi 一并载入右侧编辑区（script 语境活动栏可见）。
  const casesPanel = {
    title: '案例',
    render(el) {
      el.innerHTML =
        '<div class="ide-hint">点击载入到右侧 .lan/.pi 编辑区</div>' +
        '<div class="ide-list" id="ide-cases"></div>';
      const box = el.querySelector('#ide-cases');
      const q = (p) => `/files/read?scope=krs&path=${encodeURIComponent(p)}`;
      const loadCase = async (c) => {
        try {
          const lan = await apiGet(q(c.lan));
          if (window.WorkspaceActions) WorkspaceActions.setLan(lan.text);
          try {
            const pi = await apiGet(q(c.pi));
            if (window.WorkspaceActions) WorkspaceActions.setPi(pi.text);
          } catch (_) { /* 无同名 .pi 则保留当前参数表 */ }
          if (window.Workbench) Workbench.selectTab('script');
          if (window.WorkspaceActions) { WorkspaceActions.validate(); WorkspaceActions.refreshFlow(); }
          QAPluginHost.status('已载入案例：' + c.name);
        } catch (e) { QAPluginHost.status('载入案例失败：' + e.message); }
      };
      const load = async () => {
        box.innerHTML = '<div class="ide-item ide-empty">加载中…</div>';
        try {
          const d = await apiGet('/files/tree?scope=krs&path=' + encodeURIComponent('Data/KRS_Solution/cases') + '&depth=4');
          const files = [];
          (function walk(nodes, rel) {
            for (const n of (nodes || [])) {
              if (n.type === 'dir') { if (n.children) walk(n.children, rel + n.name + '/'); }
              else if (n.ext === '.lan') files.push({ lan: n.path, pi: n.path.replace(/\.lan$/, '.pi'), name: (rel + n.name).replace(/\.lan$/, '') });
            }
          })(d.children, '');
          box.innerHTML = '';
          if (!files.length) { box.innerHTML = '<div class="ide-item ide-empty">（暂无案例）</div>'; return; }
          for (const c of files) {
            const row = document.createElement('div');
            row.className = 'ide-item';
            row.innerHTML = `<b>${esc(c.name)}</b><span>.lan/.pi</span>`;
            row.addEventListener('click', () => loadCase(c));
            box.appendChild(row);
          }
        } catch (e) { box.innerHTML = `<div class="ide-item ide-empty">${esc(e.message)}</div>`; }
      };
      load();
    },
  };

  const filesPanel = {
    title: '资源管理器',
    scope: 'repo',
    render(el) {
      el.innerHTML =
        '<div class="plug-row"><select class="filter-select" id="ide-fs-scope"><option value="repo">内核仓库</option><option value="app">生态侧 app</option><option value="krs">知识库 KRS</option></select>' +
        '<button class="ws-btn ws-btn-small" id="ide-fs-refresh">刷新</button></div>' +
        '<div class="ide-list" id="ide-fs-tree" style="max-height:420px"></div>';
      const box = el.querySelector('#ide-fs-tree');
      const load = async () => {
        filesPanel.scope = el.querySelector('#ide-fs-scope').value;
        box.innerHTML = '<div class="ide-item ide-empty">加载中…</div>';
        try {
          const d = await apiGet(`/files/tree?scope=${filesPanel.scope}&depth=3`);
          box.innerHTML = '';
          renderTree(d.children, 0, box);
        } catch (e) { box.innerHTML = `<div class="ide-item ide-empty">${esc(e.message)}</div>`; }
      };
      el.querySelector('#ide-fs-scope').addEventListener('change', load);
      el.querySelector('#ide-fs-refresh').addEventListener('click', load);
      load();
    },
  };

  /* ---------- 面板 8：方案推演 ---------- */
  const runnerPanel = {
    title: '方案推演',
    render(el) {
      el.innerHTML =
        '<button class="ws-btn ws-btn-small ws-btn-accent" id="ide-run-go">推演当前脚本</button>' +
        '<div class="ide-list" id="ide-run-list" style="margin-top:8px"></div>' +
        '<pre class="plug-out" id="ide-run-out" hidden></pre>';
      const list = el.querySelector('#ide-run-list');
      const run = async () => {
        const r = await safe(() => QAPluginHost.call('script-runner', 'run', { lan: scriptEl() ? scriptEl().value : '' }), null);
        if (!r) { list.innerHTML = '<div class="ide-item ide-empty">插件不可用</div>'; return; }
        list.innerHTML = r.trace.length
          ? r.trace.map((t) => `<div class="ide-item"><b>#${t.step}</b><span>L${t.layer} ${esc(t.node)} · ${esc(t.action)}</span></div>`).join('')
          : '<div class="ide-item ide-empty">无可执行节点</div>';
        const out = el.querySelector('#ide-run-out');
        if (r.blocked.length) { out.hidden = false; out.textContent = '阻塞：\n' + r.blocked.map((x) => `- ${x.label}：${x.reason}`).join('\n'); }
        else out.hidden = true;
        QAPluginHost.status(r.ok ? '推演完成：无阻塞' : `推演完成：${r.blocked.length} 个阻塞`);
      };
      el.querySelector('#ide-run-go').addEventListener('click', run);
      run();
    },
  };

  /* ---------- 面板 9：能力索引 ---------- */
  const capPanel = {
    title: '能力索引',
    render(el) {
      el.innerHTML =
        '<div class="plug-row"><input class="plug-input" id="ide-cap-q" placeholder="搜索能力（映射/插件/技能/文档）" /><button class="ws-btn ws-btn-small" id="ide-cap-go">搜</button></div>' +
        '<div class="ide-stat" id="ide-cap-stat"></div><div class="ide-list" id="ide-cap-list"></div>';
      const list = el.querySelector('#ide-cap-list');
      const run = async () => {
        const q = el.querySelector('#ide-cap-q').value.trim();
        const r = await safe(() => QAPluginHost.call('capability-index', 'search', { q, limit: 40 }), null);
        if (!r) { list.innerHTML = '<div class="ide-item ide-empty">插件不可用</div>'; return; }
        el.querySelector('#ide-cap-stat').textContent = `插件 ${r.summary.plugins} · 技能 ${r.summary.skills} · 映射 ${r.summary.maps}`;
        list.innerHTML = r.results.length
          ? r.results.map((x) => `<div class="ide-item"><b>${esc(x.title)}</b><span>${esc(x.type)} · ${esc(x.desc)}</span></div>`).join('')
          : '<div class="ide-item ide-empty">无匹配</div>';
      };
      el.querySelector('#ide-cap-go').addEventListener('click', run);
      el.querySelector('#ide-cap-q').addEventListener('keydown', (e) => { if (e.key === 'Enter') run(); });
      run();
    },
  };

  /* ---------- 通用：插件快捷面板（命令 + 输出） ---------- */
  const quickPanel = (title, items) => ({
    title,
    render(el) {
      el.innerHTML = '<div class="plug-row" id="qp-btns"></div><pre class="plug-out" id="qp-out" hidden></pre>';
      const row = el.querySelector('#qp-btns');
      const out = el.querySelector('#qp-out');
      for (const it of items) {
        const b = document.createElement('button');
        b.className = 'ws-btn ws-btn-small';
        b.textContent = it.label;
        b.addEventListener('click', async () => {
          const args = it.args ? it.args() : {};
          const r = await safe(() => QAPluginHost.call(it.plugin, it.command, args), null);
          if (r == null) return;
          out.hidden = false;
          out.textContent = typeof r === 'string' ? r : (r.markdown || JSON.stringify(r, null, 2));
          QAPluginHost.status(it.label + '：完成');
        });
        row.appendChild(b);
      }
    },
  });

  const quickLint = quickPanel('深度校验', [
    { label: '检查当前脚本', plugin: 'lint-plus', command: 'check', args: () => ({ lan: scriptEl() ? scriptEl().value : '' }) },
  ]);
  const quickDocgen = quickPanel('方案文档', [
    { label: '生成文档', plugin: 'script-docgen', command: 'generate', args: () => ({ lan: scriptEl() ? scriptEl().value : '', pi: piEl() ? piEl().value : '' }) },
    { label: '存为知识条目', plugin: 'script-docgen', command: 'saveAsKnowledge', args: () => ({ lan: scriptEl() ? scriptEl().value : '', pi: piEl() ? piEl().value : '' }) },
  ]);
  /* ---------- 面板：内核插件（C++ DLL） ---------- */
  const kernelPanel = {
    title: '内核插件',
    render(el) {
      el.innerHTML = '<div class="plug-row"><button class="ws-btn ws-btn-small ws-btn-accent" id="kpl-refresh">刷新</button><span class="ide-hint" id="kpl-stat">—</span></div><div class="ide-list" id="kpl-list"></div><pre class="plug-out" id="kpl-out" hidden></pre>';
      const list = el.querySelector('#kpl-list');
      const out = el.querySelector('#kpl-out');

      const load = async () => {
        list.innerHTML = '<div class="ide-item ide-empty">加载中…</div>';
        const r = await safe(() => apiGet('/kernel/plugins'), null);
        if (!r) { list.innerHTML = '<div class="ide-item ide-empty">插件不可用</div>'; return; }
        if (!r.configured) {
          el.querySelector('#kpl-stat').textContent = '未配置 KERNEL_ENDPOINT';
          list.innerHTML = '<div class="ide-item ide-empty">启动内核插件宿主后，设置 KERNEL_ENDPOINT 并重启后端</div>';
          return;
        }
        el.querySelector('#kpl-stat').textContent = `${r.plugins.length} 个内核插件 · ${r.endpoint}`;
        list.innerHTML = r.plugins.length
          ? r.plugins.map((p) => `<div class="ide-item"><b>${esc(p.name)}</b><span>${esc(p.id)} v${esc(p.version)} · ${(p.commands || []).map((c) => c.name).join('/')}</span></div>`).join('')
          : '<div class="ide-item ide-empty">宿主未返回插件</div>';
        // 命令按钮
        for (const p of r.plugins) {
          for (const c of (p.commands || [])) {
            const b = document.createElement('button');
            b.className = 'ws-btn ws-btn-small';
            b.textContent = `${p.name} · ${c.title || c.name}`;
            b.addEventListener('click', async () => {
              const res = await safe(() => apiPost('/kernel/plugin', { id: p.id, command: c.name, args: '' }), null);
              if (!res) return;
              out.hidden = false;
              out.textContent = JSON.stringify(res, null, 2);
              QAPluginHost.status(`${p.name}.${c.name} 完成`);
            });
            list.appendChild(b);
          }
        }
      };

      el.querySelector('#kpl-refresh').addEventListener('click', load);
      load();
    },
  };

  const quickDep = quickPanel('依赖图', [
    { label: '分析方案依赖', plugin: 'dep-graph', command: 'graph', args: () => ({}) },
  ]);
  const quickSync = quickPanel('文档同步', [
    { label: '检查同步状态', plugin: 'doc-sync', command: 'status', args: () => ({}) },
    { label: '变更文档', plugin: 'doc-sync', command: 'updates', args: () => ({ limit: 30 }) },
  ]);
  const quickTest = quickPanel('自检', [
    { label: '一键自检', plugin: 'test-runner', command: 'checkAll', args: () => ({}) },
    { label: '引擎单测', plugin: 'test-runner', command: 'engineTests', args: () => ({}) },
  ]);

  /* ---------- 工作区标签页：问答流图 ---------- */
  let flowReady = false;

  function redrawFlow() {
    const canvas = document.querySelector('#ide-flow-canvas');
    const g = window.WorkspaceStore ? WorkspaceStore.get('flow') : null;
    if (!canvas || !g) return;
    canvas.height = Math.max(320, 60 + g.graphs.reduce((s, x) => s + x.layers.length * 58, 0));
    if (window.FlowDraw) window.FlowDraw.draw(canvas, g, { highlightId: WorkspaceStore.get('selectedNode') });
    const stat = document.querySelector('#ide-flow-stat');
    if (stat) stat.textContent = `${g.graphs.length} 图 · ${g.nodeCount} 节点 · ${g.edgeCount} 边`;
  }

  async function drawFlow() {
    const canvas = document.querySelector('#ide-flow-canvas');
    if (!canvas) return;
    const g = await safe(() => QAPluginHost.call('flow-preview', 'graph', { lan: scriptEl() ? scriptEl().value : '' }), null);
    if (!g) return;
    if (window.WorkspaceStore) WorkspaceStore.set('flow', g);
    redrawFlow();
  }

  function ensureFlow() {
    const root = document.querySelector('#flow-root');
    if (!root) return;
    if (!flowReady) {
      flowReady = true;
      root.innerHTML =
        '<div class="plug-row"><button class="ws-btn ws-btn-small" id="ide-flow-refresh">重新解析</button><span class="ide-hint" id="ide-flow-stat">—</span></div>' +
        '<canvas id="ide-flow-canvas" width="900" height="460" class="plug-canvas"></canvas>';
      root.querySelector('#ide-flow-refresh').addEventListener('click', drawFlow);
    }
    drawFlow();
  }

  /* ---------- 工作区标签页：调试（对齐沙盒调试模式 SandboxDebug_KRS + <Domain>_Debug_KRS） ---------- */
  const dbg = {
    trace: [], blocked: [], i: -1, ready: false, outSeq: 0, outTimer: null,
    vars: [], varTypes: {}, varLastGood: {},
    sandboxId: 'script', solution: '', step: 0, engineStep: 0,
    _chainSig: '', _changed: false, finished: false, loaded: false,
    lastLan: null, lastPi: null, stepping: false, playing: false, loading: false,
    _varKeys: '', graph: null, _flowRefit: false, _flowStepKey: -2,
    qflow: null, execSet: new Set(), waveSet: new Set(), doneAddr: new Set(),
    attach: 0, _attachTried: false,
    // 沙盒调试对齐扩展：静态签名分析、具名参数、子图替换桩、模拟轨迹与闭环断言
    inspection: null, _inspSig: '',
    argValues: {}, extraArgsText: '', stubConfigs: {}, expectText: '',
    simTrace: [], caseReport: null,
  };

  function dbgParseKvPairs(text) {
    const out = {};
    const raw = String(text || '').trim();
    if (!raw) return out;
    for (const part of raw.split(/[,;\n]+/)) {
      const s = part.trim();
      if (!s) continue;
      const eq = s.indexOf('=');
      if (eq <= 0) continue;
      const k = s.slice(0, eq).trim();
      const vStr = s.slice(eq + 1).trim();
      if (!k || !vStr) continue;
      if (/^(true|false)$/i.test(vStr)) out[k] = /^true$/i.test(vStr) ? 1 : 0;
      else if (/^-?\d+$/.test(vStr)) out[k] = Number(vStr) >>> 0;
    }
    return out;
  }

  function dbgCollectArgs() {
    const out = {};
    const params = (dbg.inspection && Array.isArray(dbg.inspection.inputParams))
      ? dbg.inspection.inputParams : [];
    for (const p of params) {
      if (Object.prototype.hasOwnProperty.call(dbg.argValues, p.name)) {
        const v = dbg.argValues[p.name];
        if (v !== '' && v != null) {
          out[p.name] = p.paramKind === 'bool' ? (v ? true : false) : (Number(v) >>> 0);
        }
      }
    }
    const extra = dbgParseKvPairs(dbg.extraArgsText);
    for (const [k, v] of Object.entries(extra)) out[k] = v;
    return out;
  }

  function dbgCollectStubs() {
    const out = {};
    for (const [taskKey, cfg] of Object.entries(dbg.stubConfigs)) {
      if (!cfg || !cfg.enabled) continue;
      const stem = (cfg.stem || (taskKey + '_DbgReplace')).trim();
      const outTrim = String(cfg.outText == null ? '' : cfg.outText).trim();
      if (outTrim !== '' && (/^-?\d+$/.test(outTrim) || /^(true|false)$/i.test(outTrim))) {
        const spec = { stem };
        if (/^(true|false)$/i.test(outTrim)) {
          spec.out = /^true$/i.test(outTrim);
          spec.isBool = 1;
        } else {
          spec.out = Number(outTrim) >>> 0;
        }
        out[taskKey] = spec;
      } else {
        out[taskKey] = stem;
      }
    }
    return out;
  }

  function dbgSyncInspection(insp) {
    dbg.inspection = insp || null;
    if (!insp) {
      dbg._inspSig = '';
      dbg.argValues = {};
      dbg.stubConfigs = {};
      return;
    }
    const sig = [
      insp.taskName || '',
      (insp.inputParams || []).map((p) => `${p.name}:${p.paramKind}:${p.defaultVal}`).join(','),
      (insp.heuristicChildren || []).map((h) => `${h.taskKey}:${h.state}:${h.stubStem}`).join(','),
    ].join('|');
    const prevArgs = dbg.argValues || {};
    const prevStubs = dbg.stubConfigs || {};
    const sameTask = dbg._inspSig.split('|')[0] === (insp.taskName || '');
    dbg._inspSig = sig;

    const nextArgs = {};
    for (const p of (insp.inputParams || [])) {
      if (sameTask && Object.prototype.hasOwnProperty.call(prevArgs, p.name)) {
        nextArgs[p.name] = prevArgs[p.name];
      } else {
        nextArgs[p.name] = p.paramKind === 'bool' ? !!p.defaultVal : (Number(p.defaultVal) >>> 0);
      }
    }
    dbg.argValues = nextArgs;

    const nextStubs = {};
    for (const h of (insp.heuristicChildren || [])) {
      if (sameTask && prevStubs[h.taskKey]) {
        nextStubs[h.taskKey] = Object.assign({}, prevStubs[h.taskKey], { meta: h });
      } else {
        nextStubs[h.taskKey] = {
          enabled: !!(h.hasStub && !h.isSelfLoop && h.state === 'Untractable'),
          stem: h.stubStem,
          outText: '',
          meta: h,
        };
      }
    }
    dbg.stubConfigs = nextStubs;
  }

  function renderDbgConfig() {
    const root = document.querySelector('#debug-root');
    if (!root) return;
    const argsBox = root.querySelector('#dbg-args-box');
    const stubsBox = root.querySelector('#dbg-stubs-box');
    const extraEl = root.querySelector('#dbg-extra-args');
    const expEl = root.querySelector('#dbg-expect');
    const headHint = root.querySelector('#dbg-cfg-summary');
    const insp = dbg.inspection;

    if (headHint) {
      const aCnt = Object.keys(dbgCollectArgs()).length;
      const sCnt = Object.values(dbg.stubConfigs).filter((c) => c && c.enabled).length;
      headHint.textContent = `沙盒参数(${aCnt}) · 子图替换桩(${sCnt})`;
    }

    if (argsBox) {
      const params = (insp && Array.isArray(insp.inputParams)) ? insp.inputParams : [];
      if (!params.length) {
        argsBox.innerHTML = '<div class="ide-hint" style="margin:0">图1 无显式数值形参</div>';
      } else {
        argsBox.innerHTML = params.map((p) => {
          const val = Object.prototype.hasOwnProperty.call(dbg.argValues, p.name)
            ? dbg.argValues[p.name] : p.defaultVal;
          if (p.paramKind === 'bool') {
            return `<div class="sdbg-kv-row">` +
              `<span class="sdbg-kv-key">${esc(p.name)}</span>` +
              `<label class="sdbg-chk"><input type="checkbox" data-dbg-arg-bool="${esc(p.name)}"${val ? ' checked' : ''}> Bool</label>` +
              `</div>`;
          }
          return `<div class="sdbg-kv-row">` +
            `<span class="sdbg-kv-key">${esc(p.name)}</span>` +
            `<input class="ide-input sdbg-num" type="number" data-dbg-arg-uint="${esc(p.name)}" value="${esc(val)}">` +
            `</div>`;
        }).join('');
        argsBox.querySelectorAll('[data-dbg-arg-uint]').forEach((inp) => {
          inp.addEventListener('input', () => {
            const k = inp.dataset.dbgArgUint;
            dbg.argValues[k] = inp.value === '' ? '' : (Number(inp.value) >>> 0);
          });
        });
        argsBox.querySelectorAll('[data-dbg-arg-bool]').forEach((chk) => {
          chk.addEventListener('change', () => {
            dbg.argValues[chk.dataset.dbgArgBool] = chk.checked;
          });
        });
      }
    }

    if (extraEl && extraEl.value !== dbg.extraArgsText) extraEl.value = dbg.extraArgsText;
    if (expEl && expEl.value !== dbg.expectText) expEl.value = dbg.expectText;

    if (stubsBox) {
      const entries = Object.entries(dbg.stubConfigs);
      if (!entries.length) {
        stubsBox.innerHTML = '<div class="ide-hint" style="margin:0">图2 无启发性子任务</div>';
      } else {
        stubsBox.innerHTML = entries.map(([taskKey, cfg]) => {
          const m = cfg.meta || {};
          const kbTag = m.debugKbDir ? m.debugKbDir.replace(/_Debug_KRS$/, '') : (m.hasRealSolution ? '真实可用' : '动态桩');
          return `<div class="sdbg-stub-row">` +
            `<label class="sdbg-chk" title="勾选=替换为 ${esc(cfg.stem)} (${esc(m.simMap || 'DebugSim')})；取消=执行真实子方案">` +
            `<input type="checkbox" data-dbg-stub="${esc(taskKey)}"${cfg.enabled ? ' checked' : ''}>` +
            `<b>${esc(taskKey)}</b></label>` +
            `<span class="sdbg-badge">${esc(kbTag)}</span>` +
            `<input class="ide-input sdbg-out-inp" type="text" data-dbg-stub-out="${esc(taskKey)}" placeholder="默认" value="${esc(cfg.outText || '')}">` +
            `</div>`;
        }).join('');
        stubsBox.querySelectorAll('[data-dbg-stub]').forEach((chk) => {
          chk.addEventListener('change', () => {
            const k = chk.dataset.dbgStub;
            if (dbg.stubConfigs[k]) dbg.stubConfigs[k].enabled = chk.checked;
            if (headHint) {
              const aCnt = Object.keys(dbgCollectArgs()).length;
              const sCnt = Object.values(dbg.stubConfigs).filter((c) => c && c.enabled).length;
              headHint.textContent = `沙盒参数(${aCnt}) · 子图替换桩(${sCnt})`;
            }
          });
        });
        stubsBox.querySelectorAll('[data-dbg-stub-out]').forEach((inp) => {
          inp.addEventListener('input', () => {
            const k = inp.dataset.dbgStubOut;
            if (dbg.stubConfigs[k]) dbg.stubConfigs[k].outText = inp.value;
          });
        });
      }
    }
  }

  function dbgEvaluateLiveExpect() {
    const exp = dbgParseKvPairs(dbg.expectText);
    const keys = Object.keys(exp);
    if (!keys.length || !dbg.vars.length) return null;
    const vMap = new Map();
    for (const v of dbg.vars) {
      if (!v || !v.name) continue;
      const disp = dbgVarDisplay(v);
      const u = dbgB64ToBytes(disp.v && disp.v.data);
      let num = null;
      if (u.length === 1) num = u[0] !== 0 ? 1 : 0;
      else if (u.length === 4) num = new DataView(u.buffer, u.byteOffset, 4).getUint32(0, true);
      vMap.set(v.name, num);
    }
    const reports = keys.map((k) => {
      const want = exp[k];
      const got = vMap.has(k) ? vMap.get(k) : null;
      const present = got !== null && got !== undefined;
      return { name: k, expect: want, got: present ? got : '—', ok: present && got === want };
    });
    const passed = reports.filter((r) => r.ok).length;
    return {
      source: 'live',
      finished: dbg.finished,
      rounds: dbg.engineStep || dbg.step,
      passed,
      failed: reports.length - passed,
      reports,
      stubReports: [],
    };
  }

  function renderDbgSimPanel() {
    const root = document.querySelector('#debug-root');
    if (!root) return;
    const box = root.querySelector('#dbg-sim-panel');
    if (!box) return;
    const parts = [];
    if (dbg.simTrace && dbg.simTrace.length) {
      parts.push('<div class="sdbg-sim-list">' + dbg.simTrace.map((t) =>
        `<div class="sdbg-sim-row">` +
        `<span class="sdbg-badge sdbg-badge-sim">${esc((t.domainLib || 'Sim').replace(/_KRS$/, ''))}</span>` +
        `<b>${esc(t.taskKey)}</b><span>×${Number(t.calls) || 0}</span>` +
        `<span class="sdbg-sim-out">out=${esc(t.lastOut)}</span>` +
        `</div>`
      ).join('') + '</div>');
    }
    const rep = dbg.caseReport || (dbg.finished ? dbgEvaluateLiveExpect() : null);
    if (rep) {
      const okAll = Number(rep.failed || 0) === 0 && Number(rep.stubFailed || 0) === 0 && !!rep.finished;
      const title = rep.source === 'live' ? '步进收敛断言' : 'dbg.case 闭环断言';
      parts.push(
        `<div class="sdbg-rep-box ${okAll ? 'is-ok' : 'is-fail'}">` +
        `<div class="sdbg-rep-head"><b>${esc(title)} · ${okAll ? 'PASS' : 'FAIL'}</b>` +
        `<span>${Number(rep.rounds) || 0}轮 · 槽 ${rep.passed || 0}/${(rep.passed || 0) + (rep.failed || 0)}</span></div>` +
        ((rep.reports || []).map((r) =>
          `<div class="sdbg-rep-line ${r.ok ? 'is-ok' : 'is-fail'}"><b>${r.ok ? 'OK' : 'FAIL'}</b> <code>${esc(r.name)}</code> 期望=${esc(r.expect)} 实测=${esc(r.got)}</div>`
        ).join('')) +
        ((rep.stubReports || []).map((sr) =>
          `<div class="sdbg-rep-line ${sr.ok ? 'is-ok' : 'is-fail'}"><b>${sr.ok ? 'STUB' : 'MISS'}</b> <code>${esc(sr.taskKey)}</code> ×${Number(sr.calls) || 0}</div>`
        ).join('')) +
        `</div>`
      );
    }
    box.hidden = parts.length === 0;
    box.innerHTML = parts.join('');
  }

  /* 变量 KeySpace 原始字节 → 按解析类型显示（base64 → 类型化值） */
  const DBG_VAR_TYPES = [
    ['auto', '自动'], ['uint', 'uint'], ['int', 'int'], ['bool', 'bool'],
    ['float', 'float'], ['double', 'double'], ['si', 'si'],
    ['gbk', 'str(GBK)'], ['utf8', 'str(UTF-8)'], ['hex', 'hex'],
  ];

  function dbgB64ToBytes(b64) {
    try {
      const s = atob(b64 || '');
      const u = new Uint8Array(s.length);
      for (let i = 0; i < s.length; i++) u[i] = s.charCodeAt(i);
      return u;
    } catch { return new Uint8Array(0); }
  }

  function dbgVarParse(v, type) {
    const u = dbgB64ToBytes(v.data);
    if (u.length === 0) return '（空）';   // 已释放/空项——区别于未转储的占位
    const dv = new DataView(u.buffer, u.byteOffset, u.byteLength);
    const asStr = (enc) => {
      try {
        let t = new TextDecoder(enc).decode(u);
        const nul = t.indexOf('\0');
        return nul >= 0 ? t.slice(0, nul) : t;
      } catch { return '(解码失败)'; }
    };
    const hex = () => {
      const b = [];
      for (let i = 0; i < Math.min(u.length, 64); i++) b.push(u[i].toString(16).padStart(2, '0'));
      return b.join(' ') + (u.length > 64 ? ' …' : '');
    };
    let t = type;
    if (t === 'auto') {
      const s = asStr('utf-8');
      if (u.length === 1) t = 'bool';
      else if (u.length === 4) t = 'uint';
      else if (u.length > 0 && /^[\x20-\x7e　-鿿\-—]*$/.test(s) && !/\ufffd/.test(s)) t = 'utf8';
      else t = 'hex';
    }
    switch (t) {
      case 'uint': case 'si':
        return u.length >= 4 ? String(dv.getUint32(0, true)) : '(不足4字节)';
      case 'int':
        return u.length >= 4 ? String(dv.getInt32(0, true)) : '(不足4字节)';
      case 'bool':
        return u.length >= 1 ? String(u[0] !== 0) : '(空)';
      case 'float':
        return u.length >= 4 ? String(dv.getFloat32(0, true)) : '(不足4字节)';
      case 'double':
        return u.length >= 8 ? String(dv.getFloat64(0, true)) : '(不足8字节)';
      case 'gbk': return asStr('gbk');
      case 'utf8': return asStr('utf-8');
      default: return hex();
    }
  }

  // 最后有效值：收尾释放节点（ReleaseElement）把共享槽清成空元素
  // 后，终态快照只剩空——按变量名保留最后一次非空数据，当前为空时
  // 展示「最后有效值」并标注已释放，不把合法空槽误报成有值。
  function dbgCaptureVars(list) {
    if (!Array.isArray(list)) return list;
    if (!dbg.varLastGood) dbg.varLastGood = {};
    // 空元素（JSON null）不是变量——滤掉，否则渲染层读 v.size/v.addr 抛错
    const clean = list.filter((v) => v && typeof v === 'object');
    for (const v of clean) {
      if (v.size > 0 && v.data) {
        dbg.varLastGood[v.name] = { data: v.data, size: v.size };
      }
    }
    return clean;
  }

  function dbgVarMode(v) {
    if (v && v.mode) return String(v.mode);
    const pv = dbg.inspection && dbg.inspection.piVars && v ? dbg.inspection.piVars[v.name] : null;
    return (pv && pv.mode) ? String(pv.mode) : '';
  }

  function dbgVarRoleLabel(v) {
    const m = dbgVarMode(v);
    if (m === 'Login' || m === 'LoginOut') return '变量';
    if (m === 'Common') return '常量';
    if (m === 'Logout') return '注销';
    return '';
  }

  function dbgVarDisplay(v) {
    if (v && v.size > 0 && v.data) return { v, released: false, pendingConstruct: false };
    const g = dbg.varLastGood && v ? dbg.varLastGood[v.name] : null;
    if (g) return { v: Object.assign({}, v, { data: g.data, size: g.size }), released: true, pendingConstruct: false };
    const m = dbgVarMode(v);
    return { v, released: false, pendingConstruct: (m === 'Login' || m === 'LoginOut') };
  }

  function dbgVarMetaText(v, disp) {
    const role = dbgVarRoleLabel(v);
    const prefix = role ? `${role} · ` : '';
    if (disp && disp.released) return `${prefix}0 B · 已释放`;
    if (disp && disp.pendingConstruct) return `${prefix}0 B · 待构造`;
    return `${prefix}${v.size} B · ${v.addr}`;
  }

  function dbgVarDataText(v, t, disp) {
    if (disp && disp.pendingConstruct) return '（待构造）';
    let out = dbgVarParse(disp ? disp.v : v, t);
    if (disp && disp.released) out += '（已释放·最后有效值）';
    return out;
  }

  function renderDbgVars() {
    const root = document.querySelector('#debug-root');
    if (!root) return;
    const box = root.querySelector('#dbg-vars-list');
    const stat = root.querySelector('#dbg-vars-stat');
    if (!box) return;
    if (stat) stat.textContent = dbg.vars.length
      ? `${dbg.vars.length} 项${dbg.solution ? ' · ' + dbg.solution : ''}` : '未转储';
    if (!dbg.vars.length) {
      dbg._varKeys = '';
      box.innerHTML = '<div class="ide-hint" style="padding:10px">沙盒运行后此处显示变量的 KeySpace 数据</div>';
      return;
    }
    // 变量集未变 → 原地更新数值/元信息，保留 DOM：步进刷新不闪、
    // 不清空、保滚动位置与类型选择状态。
    const keys = dbg.vars.map((v) => v.name).join('|');
    const cards = box.querySelectorAll('.dbg-var');
    if (keys === dbg._varKeys && cards.length === dbg.vars.length) {
      dbg.vars.forEach((v, i) => {
        const card = cards[i];
        const t = dbg.varTypes[v.name] || 'auto';
        const disp = dbgVarDisplay(v);
        const meta = card.querySelector('.dv-meta');
        if (meta) meta.textContent = dbgVarMetaText(v, disp);
        const name = card.querySelector('.dv-name');
        if (name) name.title = `si=${v.si} · ctx=${v.context}${dbgVarMode(v) ? ' · ' + dbgVarMode(v) : ''}`;
        const sel = card.querySelector('.dv-type');
        if (sel && sel.value !== t) sel.value = t;
        const dataEl = card.querySelector('.dv-data');
        if (dataEl) {
          const out = dbgVarDataText(v, t, disp);
          if (dataEl.textContent !== out) dataEl.textContent = out;
          dataEl.title = out;
        }
      });
      return;
    }
    dbg._varKeys = keys;
    box.innerHTML = dbg.vars.map((v, i) => {
      const t = dbg.varTypes[v.name] || 'auto';
      const disp = dbgVarDisplay(v);
      const out = dbgVarDataText(v, t, disp);
      const opts = DBG_VAR_TYPES.map(([k, l]) =>
        `<option value="${k}"${k === t ? ' selected' : ''}>${l}</option>`).join('');
      return `<div class="dbg-var" data-i="${i}">` +
        `<div class="dv-name" title="si=${v.si} · ctx=${v.context}${dbgVarMode(v) ? ' · ' + dbgVarMode(v) : ''}">${esc(v.name)}</div>` +
        `<div class="dv-meta">${esc(dbgVarMetaText(v, disp))}</div>` +
        `<div class="dv-body"><select class="dv-type">${opts}</select>` +
        `<span class="dv-data" title="${esc(out)}">${esc(out)}</span></div>` +
        `</div>`;
    }).join('');
    box.querySelectorAll('.dbg-var .dv-type').forEach((sel) => {
      sel.addEventListener('change', () => {
        const card = sel.closest('.dbg-var');
        const v = dbg.vars[Number(card.dataset.i)];
        dbg.varTypes[v.name] = sel.value;
        const disp = dbgVarDisplay(v);
        const out = dbgVarDataText(v, sel.value, disp);
        const dataEl = card.querySelector('.dv-data');
        dataEl.textContent = out;
        dataEl.title = out;
      });
    });
  }

  /** 确保沙盒可用：不存在则创建，未运行则启动。
   *  只列一次——list 的进程枚举（PowerShell ~300ms+/沙盒）是进入调试的
   *  主要开销；已在跑直接返回，缺失/停止统一交给 start 兜底自检。 */
  async function dbgEnsureSandbox() {
    const id = dbg.sandboxId;
    const l = await safe(() => QAPluginHost.call('sandbox', 'list', {}), null);
    const sb = l && (l.sandboxes || []).find((x) => x.id === id);
    if (sb && sb.running) return true;
    if (!sb) {
      QAPluginHost.status(`创建沙盒 ${id}…`);
      const c = await safe(() => QAPluginHost.call('sandbox', 'create', { id }), null);
      if (!c) return false;
    }
    QAPluginHost.status('启动沙盒 daemon…');
    const st = await safe(() => QAPluginHost.call('sandbox', 'start', { id }), null);
    return !!st;
  }

  /** daemon 冻结自恢复：请求无人领取/op 处理挂死时所有调用都超时——
   *  唯一恢复手段是重启进程（service.shutdown 也会排队，stopDaemon 按 pid 强杀）。
   *  成功重启返回 true；引擎随之销毁，调用方需提示重新载入。 */
  async function dbgRestartSandbox() {
    const id = dbg.sandboxId;
    await safe(() => QAPluginHost.call('sandbox', 'stop', { id }), null);
    return !!(await safe(() => QAPluginHost.call('sandbox', 'start', { id }), null));
  }

  /** 下一步：沙盒驱动引擎执行一轮 + 重新采样变量快照；同步推进静态步骤游标。
   *  步进在飞时忽略连点（防交叠执行）；变量显示等新捕获到达再原地更新。 */
  /** 波次推进：sandbox.step 回报的 allotted[{addr,label,seq}] =
   *  本波被轮询机派单的全部问答流图节点（并行组同波次返回）。
   *  addr = QFM 槽位 = 部署序 = lan-flow nodes 下标（label 校验，
   *  失配回退标签匹配）。execSet=全部已执行，waveSet=本波。 */
  /** qflow 快照更替：上一快照中处于活动态（派单中/可执行/挂起/已成功）
   *  而本次从 QFM 摘除的节点 = 已处理移除（NewUIntElement 等首批节点
   *  常在 load 初始化轮派单、首个 step 前即完成摘除——allotted/qflow
   *  都捕不到，缺此追踪会回退显示 .lan 声明的 Tractable 初态）。
   *  摘除槽位记入 doneAddr（key=QFM 槽位=静态节点下标）。 */
  const DBG_QFLOW_ACTIVE = new Set(['wait', 'tractable', 'pending', 'untractable', 'tra-untractable', 'success', 'processed', 'done']);
  /** qflow 节点清洗：合并 nodes 与各链 nodes，剔除空元素（C++ 侧
   *  SvcArrPkg 搬空源元素后 MergedN 拷贝为空，序列化成 JSON null——
   *  直接 Number(n.addr) 会抛 TypeError 打断 loadDebug，dbg.loaded
   *  永远不置位，表现为「下一步/播放点了没反应、变量不显示」）。 */
  function dbgQflowNodes(qf) {
    const out = [];
    const push = (arr) => { if (Array.isArray(arr)) for (const n of arr) if (n && typeof n === 'object') out.push(n); };
    if (!qf) return out;
    push(qf.nodes);
    if (Array.isArray(qf.chains)) for (const c of qf.chains) if (c) push(c.nodes);
    return out;
  }
  function dbgApplyQflow(qf) {
    // 引擎拆除/daemon 冻结时旧帧必须消失（对齐系统调试恒赋值语义）
    if (!qf || (!Array.isArray(qf.nodes) && !Array.isArray(qf.chains))) {
      dbg.qflow = { source: '', chains: [], nodes: [], edges: [] };
      return;
    }
    const prev = dbg.qflow ? dbgQflowNodes(dbg.qflow) : [];
    const next = new Set(dbgQflowNodes(qf).map((n) => Number(n.addr)));
    const isChained = Array.isArray(qf.chains) && qf.chains.length > 0;
    dbg.qflow = qf;
    dbgSyncAddrNodeMap();
    for (const n of prev) {
      const a = Number(n.addr);
      if (DBG_QFLOW_ACTIVE.has(n.state) && !next.has(a)) {
        // 任务流水线（chains 模式）下 addr 是启发引擎全局 QFM 槽位而非静态下标——
        // 仅记录解析出的静态节点 id，防止 QFM 槽号与 g.nodes[idx] 发生下标串位。
        const id = dbgNodeIdByAddr(a, n.label);
        if (id) dbg.doneAddr.add(id);
        else if (!isChained && !n.label) dbg.doneAddr.add(a);
      }
    }
  }
  /** 主链节点：启发流水线下 qflow.chains 按任务键分链——取 key=草稿名
   *  的链（单脚本调试只着色投递任务本体；派生启发链属系统调试视图）。
   *  旧扁平格式（无 chains）返回 qflow.nodes。 */
  function dbgMainChainNodes() {
    const q = dbg.qflow;
    if (!q) return [];
    if (Array.isArray(q.chains) && q.chains.length) {
      const c = q.chains.find((x) => x.key === dbg.solution) || q.chains[0];
      return (c && Array.isArray(c.nodes)) ? c.nodes.filter((n) => n && typeof n === 'object') : [];
    }
    return Array.isArray(q.nodes) ? q.nodes.filter((n) => n && typeof n === 'object') : [];
  }
  /** 构建 QFM 节点地址 -> 静态流图节点 id 的确定性 1-to-1 映射：
   *  启发流水线下 QFM 槽号（如 0,1,2,5,6,7）与静态 g.nodes 下标（0..5）错位；
   *  旧版按 `!execSet.has(x.id)` 无状态查找会导致：
   *    1) UIntSub(addr=5) 加入 execSet 后 renderDbgFlow 反查返回 null；
   *    2) 两个并行 ReleaseElement(addr=6,7) 均撞到首个 '1-4'，导致 Result2 的释放节点滞留「待前驱」。
   *  按主链业务节点构造序与静态 g.nodes 一一配对并持久化到 _addrToNodeId，彻底消除错位与同名碰撞。 */
  function dbgSyncAddrNodeMap() {
    if (!dbg._addrToNodeId) dbg._addrToNodeId = new Map();
    const g = dbg.graph;
    if (!g || !Array.isArray(g.nodes) || !g.nodes.length) return dbg._addrToNodeId;
    const gNodes = g.nodes;
    const chainNodes = dbgMainChainNodes();
    if (!chainNodes.length) return dbg._addrToNodeId;
    const bizNodes = chainNodes.filter((n, idx) => {
      if (!n || typeof n !== 'object') return false;
      if (Number(n.inspire) === 1 && chainNodes.length > gNodes.length && idx === 0) return false;
      if (idx === 0 && dbg.solution && n.label === dbg.solution && chainNodes.length === gNodes.length + 1) return false;
      return true;
    });
    if (bizNodes.length === gNodes.length &&
        bizNodes.every((bn, k) => gNodes[k] && (!bn.label || bn.label === gNodes[k].label))) {
      bizNodes.forEach((bn, k) => {
        dbg._addrToNodeId.set(Number(bn.addr), gNodes[k].id);
      });
      return dbg._addrToNodeId;
    }
    const claimed = new Set();
    bizNodes.forEach((bn, k) => {
      const addr = Number(bn.addr);
      if (dbg._addrToNodeId.has(addr)) {
        claimed.add(dbg._addrToNodeId.get(addr));
        return;
      }
      if (k < gNodes.length && gNodes[k] && gNodes[k].label === bn.label && !claimed.has(gNodes[k].id)) {
        dbg._addrToNodeId.set(addr, gNodes[k].id);
        claimed.add(gNodes[k].id);
        return;
      }
      if (gNodes[addr] && (!bn.label || gNodes[addr].label === bn.label) && !claimed.has(gNodes[addr].id)) {
        dbg._addrToNodeId.set(addr, gNodes[addr].id);
        claimed.add(gNodes[addr].id);
        return;
      }
      const hit = gNodes.find((x) => x && x.label === bn.label && !claimed.has(x.id));
      if (hit) {
        dbg._addrToNodeId.set(addr, hit.id);
        claimed.add(hit.id);
      }
    });
    return dbg._addrToNodeId;
  }
  function dbgNodeIdByAddr(addr, label) {
    const g = dbg.graph;
    if (!g || !Array.isArray(g.nodes)) return null;
    const a = Number(addr);
    if (dbg._addrToNodeId && dbg._addrToNodeId.has(a)) return dbg._addrToNodeId.get(a);
    dbgSyncAddrNodeMap();
    if (dbg._addrToNodeId && dbg._addrToNodeId.has(a)) return dbg._addrToNodeId.get(a);
    const n = g.nodes[a];
    if (n && (!label || n.label === label)) return n.id;
    const hit = g.nodes.find((x) => x && x.label === label && !dbg.execSet.has(x.id));
    return hit ? hit.id : null;
  }
  function dbgApplyWave(allotted, isInitial) {
    const prevExec = new Set(dbg.execSet);
    dbg.waveSet = new Set();
    const readyIds = [];
    const justDoneIds = [];
    if (dbg.qflow && (Array.isArray(dbg.qflow.nodes) || Array.isArray(dbg.qflow.chains))) {
      // 严格区分「已完成（execSet）」与「本轮待执行（readyIds）」：
      // 载入首帧（isInitial=true）首批节点为 tractable（待执行），绝不能提前标为已执行；
      // 每次点击「下一步」执行完一波后，本波刚落定的节点记入 execSet 与 justDoneIds，
      // 刚晋升为 tractable/wait 的直接后继记入 readyIds 作为下一波高亮提示。
      const activeLabels = new Set();
      for (const n of dbgMainChainNodes()) {
        if (n && n.label) activeLabels.add(n.label);
        const id = dbgNodeIdByAddr(Number(n.addr), n.label);
        if (!id) continue;
        if (n.state === 'success' || n.state === 'processed' || n.state === 'done') {
          if (!prevExec.has(id)) justDoneIds.push(id);
          dbg.execSet.add(id);
          continue;
        }
        if (n.state === 'wait' || n.state === 'tractable') {
          readyIds.push(id);
        }
      }
      if (dbg.graph && Array.isArray(dbg.graph.nodes)) {
        dbg.graph.nodes.forEach((gn, idx) => {
          if (!gn) return;
          if (dbg.doneAddr.has(gn.id) || dbg.doneAddr.has(idx)) {
            if (!prevExec.has(gn.id)) justDoneIds.push(gn.id);
            dbg.execSet.add(gn.id);
          }
        });
      }
      if (Array.isArray(dbg.simTrace) && dbg.graph && Array.isArray(dbg.graph.nodes)) {
        for (const t of dbg.simTrace) {
          if (!t || !t.taskKey || !(Number(t.calls) > 0)) continue;
          for (const gn of dbg.graph.nodes) {
            if (gn && gn.label === t.taskKey && !activeLabels.has(gn.label)) {
              if (!prevExec.has(gn.id)) justDoneIds.push(gn.id);
              dbg.execSet.add(gn.id);
              dbg.doneAddr.add(gn.id);
            }
          }
        }
      }
    } else if (!isInitial && Array.isArray(allotted) && allotted.length) {
      for (const a of allotted) {
        if (!a || typeof a !== 'object') continue;
        const id = dbgNodeIdByAddr(Number(a.addr), a.label);
        if (id) {
          if (!prevExec.has(id)) justDoneIds.push(id);
          dbg.execSet.add(id);
        }
      }
    } else if (!isInitial && !Array.isArray(allotted) && dbg.i < dbg.trace.length - 1) {
      dbg.i++;
      const t = dbg.trace[dbg.i];
      if (t) { dbg.execSet.add(t.nodeId); justDoneIds.push(t.nodeId); }
    }
    const waveTargets = isInitial ? readyIds : (justDoneIds.length ? justDoneIds : readyIds);
    waveTargets.forEach((id) => dbg.waveSet.add(id));
    if (isInitial) {
      dbg.i = -1;
      return;
    }
    const cursorSet = new Set(justDoneIds.length ? justDoneIds : [...dbg.execSet]);
    let last = -1;
    dbg.trace.forEach((t, i) => { if (cursorSet.has(t.nodeId) && i > last) last = i; });
    if (last >= 0) dbg.i = last;
  }

  /** 全图+引擎轮次状态签名：
   *  覆盖全部链（主链 + 展开的子方案链）、引擎拓扑步数、变量活值摘要与模拟命中，
   *  防止多方案子图单步执行期间主链节点状态暂未变化而被前端误判为"空转"连泵多步。 */
  function dbgChainSig() {
    const allNodes = dbgQflowNodes(dbg.qflow)
      .map((n) => `${n.addr}:${n.label || ''}:${n.state || ''}`).join(',');
    const sim = (dbg.simTrace || []).map((t) => `${t.taskKey}:${t.calls}`).join(',');
    const varSig = (dbg.vars || []).map((v) => `${v.name}:${v.size}:${v.data || ''}`).join(',');
    return `${dbg.engineStep || 0}|${dbg.doneAddr.size}|${allNodes}|${sim}|${varSig}` +
      (dbg.finished ? '|F' : '');
  }

  /** 单次泵：sandbox.step 一轮，应用 qflow/allotted/vars/simTrace，**不渲染**。
   *  返回 'ok' | 'finished' | 'error' | 'unloaded'。 */
  async function dbgPumpOnce() {
    if (!dbg.loaded) return 'unloaded';
    const r = await safe(() => QAPluginHost.call('sandbox', 'step', { id: dbg.sandboxId }), null);
    // daemon 冻结：调用层超时(!r)或内部 op 超时(ok:false+timeout)——
    // 重启进程是唯一能恢复的手段；引擎随进程销毁，调试会话失效。
    if (!r || (r.ok === false && /timeout|timed out|无响应/i.test(r.err || ''))) {
      QAPluginHost.status('sandbox.step 无响应，重启沙盒 daemon…');
      const ok = await dbgRestartSandbox();
      dbg.loaded = false; renderDebug();
      QAPluginHost.status(ok ? '沙盒 daemon 已重启 · 调试会话已失效，请重新载入'
                             : '沙盒 daemon 重启失败——见 sandbox log');
      return 'error';
    }
    if (r.ok === false) { QAPluginHost.status('sandbox.step 失败：' + ((r && r.err) || '无响应')); return 'error'; }
    const p = r.payload || {};
    dbg.vars = Array.isArray(p.vars) ? dbgCaptureVars(p.vars) : dbg.vars;
    if (Array.isArray(p.simTrace)) dbg.simTrace = p.simTrace;
    dbg.solution = dbg.solution || p.solution || '';
    dbg.engineStep = Number(p.step) || dbg.engineStep || 0;
    dbg.finished = !!p.finished;
    try { dbgApplyQflow(p.qflow); dbgApplyWave(p.allotted, false); } catch (e) { console.warn('[dbg] apply failed', e); }
    const sig = dbgChainSig();
    dbg._changed = sig !== dbg._chainSig;
    if (dbg._changed) { dbg._chainSig = sig; dbg.step = (dbg.step || 0) + 1; }
    return dbg.finished ? 'finished' : 'ok';
  }

  /** 下一步 / 播放单步：泵到问答流图出现一次**可见推进**（或完成/出错）
   *  才统一渲染——一次点击 = 图上前进一步，轮次与图严格绑定；
   *  引擎内部的捕获/构建空转泵被吞掉，不再出现「点了跑好几轮但图没动」。 */
  async function dbgDoStep() {
    if (!dbg.loaded) { QAPluginHost.status('尚未载入方案（进入调试视图自动加载）'); return false; }
    if (dbg.stepping) return true;
    dbg.stepping = true;
    QAPluginHost.status(`第 ${(dbg.step || 0) + 1} 轮推进中…`);
    try {
      // 内核 sandbox.step 已内置「单波次落定即停步」语义（内部自动消化机件泵）；
      // 一次点击「下一步」严格对应一次可见波次推进（仅在机件重臂/懒挂接空泵时最多补 1 次）。
      for (let i = 0; i < 2; i++) {
        const st = await dbgPumpOnce();
        if (st === 'error' || st === 'unloaded') return false;
        if (st === 'finished' || dbg._changed) break;
      }
      // 空转兜底：脚本调试默认 attach=0（跳过档案解法挂接，重臂 ~0.05s）。
      // 若脚本引用了档案里的复合解法，捕获/构建会一直匹配不上——首次
      // 点击就 24 泵无推进时自动切完整挂接重载一次（一次性，不循环）。
      if (!dbg._changed && !dbg.finished && !dbg._attachTried &&
          (dbg.step || 0) === 0 && dbg.attach === 0) {
        dbg._attachTried = true;
        dbg.attach = 1;
        QAPluginHost.status('本脚本可能依赖档案解法——切换完整挂接重载…');
        dbg.stepping = false;
        await loadDebug(false);
        if (dbg.loaded) return await dbgDoStep();
        return false;
      }
      try { renderDbgVars(); renderDbgSimPanel(); applyStep(); } catch (e) { console.warn('[dbg] render failed', e); }
      QAPluginHost.status(`第 ${dbg.step} 轮${dbg.finished ? ' · 引擎已完成' : ' · 引擎运行中'} · 变量 ${dbg.vars.length} · 模拟命中 ${(dbg.simTrace || []).length}`);
      return true;
    } finally { dbg.stepping = false; }
  }

  /** 重置：按当前参数与子图替换桩配置重臂启发流水线并重投任务 */
  async function dbgDoReset() {
    if (!dbg.loaded && !dbg.solution) { await loadDebug(false); return; }
    dbg.playing = false;
    QAPluginHost.status('重置中：重臂沙盒流水线并按当前参数/替换桩重投任务…');
    dbg.i = -1; dbg._flowStepKey = -2; dbg._flowRefit = true;
    dbg.step = 0; dbg.engineStep = 0; dbg._chainSig = ''; dbg._changed = false;
    dbg.finished = false; dbg.simTrace = []; dbg.caseReport = null;
    dbg.execSet = new Set(); dbg.waveSet = new Set(); dbg.doneAddr = new Set();
    dbg._addrToNodeId = new Map();
    dbg.qflow = null;
    try { renderDbgSimPanel(); applyStep(); } catch (e) { console.warn('[dbg] reset render failed', e); }
    const lan = scriptEl() ? scriptEl().value : '';
    const pi = piEl() ? piEl().value : '';
    const loadReq = {
      id: dbg.sandboxId,
      attach: dbg.attach,
      args: dbgCollectArgs(),
      stubs: dbgCollectStubs(),
    };
    if (lan.trim()) { loadReq.lan = lan; loadReq.pi = pi; }
    let r = await safe(() => QAPluginHost.call('sandbox', 'loadTask', loadReq), null);
    const timedOut = !r || (r.ok === false && /timeout|timed out|无响应/i.test(r.err || ''));
    if (timedOut) {
      QAPluginHost.status('沙盒重置无响应，重启沙盒 daemon…');
      if (await dbgRestartSandbox()) {
        r = await safe(() => QAPluginHost.call('sandbox', 'loadTask', loadReq), null);
      }
    }
    if (!r || r.ok === false) { QAPluginHost.status('重置失败：' + ((r && r.err) || '无响应')); return; }
    const p = r.payload || {};
    dbg.varLastGood = {};
    if (Array.isArray(p.lastGoodVars)) dbgCaptureVars(p.lastGoodVars);
    if (Array.isArray(p.vars)) dbg.vars = dbgCaptureVars(p.vars);
    dbg.simTrace = Array.isArray(p.simTrace) ? p.simTrace : [];
    dbg.solution = p.name || dbg.solution || p.solution || '_debug_draft';
    dbg.step = 0; dbg.engineStep = Number(p.step) || 0;
    dbg.finished = !!p.finished;
    dbg.loaded = p.code === 1;
    dbg.i = -1; dbg._flowStepKey = -2;
    dbg.execSet = new Set(); dbg.waveSet = new Set(); dbg.doneAddr = new Set();
    dbg._addrToNodeId = new Map();
    try { dbgApplyQflow(p.qflow); dbgApplyWave(p.allotted, true); } catch (e) { console.warn('[dbg] qflow apply failed', e); }
    dbg._chainSig = dbgChainSig(); dbg._changed = false;
    try { renderDbgVars(); renderDbgSimPanel(); applyStep(); } catch (e) { console.warn('[dbg] render failed', e); }
    QAPluginHost.status(p.code === 1
      ? `已重置 · 参数与替换桩已就绪 · 变量 ${dbg.vars.length}`
      : `重置失败 code=${p.code}`);
  }

  /** 一键闭环断言：对当前编辑区 .lan/.pi 草稿调用 sandbox.dbg.case */
  async function dbgDoRunCase() {
    const lan = scriptEl() ? scriptEl().value : '';
    const pi = piEl() ? piEl().value : '';
    if (!lan.trim()) { QAPluginHost.status('脚本编辑区为空——先编辑或载入一个 .lan'); return; }
    dbg.playing = false;
    if (!(await dbgEnsureSandbox())) { QAPluginHost.status('沙盒不可用'); return; }
    const stubs = dbgCollectStubs();
    const args = dbgCollectArgs();
    const expect = dbgParseKvPairs(dbg.expectText);
    const expectStubs = Object.keys(stubs);
    QAPluginHost.status('正在执行沙盒闭环断言（dbg.case）…');
    const r = await safe(() => QAPluginHost.call('sandbox', 'dbgCase', {
      id: dbg.sandboxId,
      lan,
      pi,
      rounds: 40,
      attach: dbg.attach,
      stopOnExpect: 1,
      args,
      stubs,
      expect,
      expectStubs,
    }), null);
    if (!r || r.ok === false) {
      QAPluginHost.status('闭环断言失败：' + ((r && r.err) || '无响应'));
      return;
    }
    const p = r.payload || {};
    dbg.varLastGood = {};
    if (Array.isArray(p.lastGoodVars)) dbgCaptureVars(p.lastGoodVars);
    if (Array.isArray(p.vars)) dbg.vars = dbgCaptureVars(p.vars);
    dbg.simTrace = Array.isArray(p.simTrace) ? p.simTrace : [];
    dbg.caseReport = Object.assign({ source: 'dbgCase' }, p);
    dbg.finished = !!p.finished;
    dbg.engineStep = Number(p.rounds) || 0;
    dbg.loaded = false; // dbg.case 内部执行了收场 exit，后续若继续单步点「重置」即可
    if (dbg.finished && dbg.graph && Array.isArray(dbg.graph.nodes)) {
      dbg.graph.nodes.forEach((gn) => { if (gn && gn.id) dbg.execSet.add(gn.id); });
    }
    renderDbgVars();
    renderDbgSimPanel();
    renderDebug();
    const okAll = Number(p.failed || 0) === 0 && Number(p.stubFailed || 0) === 0 && !!p.finished;
    QAPluginHost.status(`闭环断言 ${okAll ? 'PASS' : 'FAIL'} · ${p.rounds || 0} 轮 · 槽 ${p.passed || 0}/${(p.passed || 0) + (p.failed || 0)} · 替换命中 ${(dbg.simTrace || []).length} 项（点「重置」可恢复单步会话）`);
  }

  /** 退出调试：通知内核注销全部注册语境项并拆解引擎，
   *  清空本地会话状态——下次进入调试视图重新部署注册。 */
  async function dbgDoExit() {
    if (!dbg.loaded && !dbg.solution && !dbg.vars.length && !dbg.caseReport) return;
    dbg.playing = false;
    const r = await safe(() => QAPluginHost.call('sandbox', 'exit', { id: dbg.sandboxId }), null);
    dbg.vars = []; dbg.trace = []; dbg.blocked = []; dbg.i = -1;
    dbg.solution = ''; dbg.step = 0; dbg.engineStep = 0; dbg._chainSig = ''; dbg._changed = false;
    dbg.finished = false; dbg.loaded = false;
    dbg._varKeys = ''; dbg.graph = null; dbg._flowRefit = false; dbg._flowStepKey = -2;
    dbg.qflow = null; dbg.execSet = new Set(); dbg.waveSet = new Set(); dbg.doneAddr = new Set();
    dbg._addrToNodeId = new Map();
    dbg._listSig = ''; dbg._drawSig = '';
    dbg.varLastGood = {}; dbg.simTrace = []; dbg.caseReport = null;
    renderDbgVars();
    renderDbgSimPanel();
    renderDebug();
    if (r && r.ok !== false) QAPluginHost.status('已退出调试 · 已注销注册语境项并清空模拟配置');
  }

  function renderDebug() {
    const root = document.querySelector('#debug-root');
    if (!root) return;
    const cur = dbg.trace[dbg.i] || null;
    const activeStubCnt = Object.values(dbg.stubConfigs).filter((c) => c && c.enabled).length;
    const simCnt = (dbg.simTrace || []).reduce((n, t) => n + (Number(t.calls) || 0), 0);
    root.querySelector('#dbg-stat').textContent = (dbg.trace.length || dbg.loaded || dbg.caseReport)
      ? `${dbg.solution ? dbg.solution + ' · ' : ''}已完成 ${dbg.execSet.size}/${dbg.trace.length} 节点 · 第 ${dbg.step} 步（引擎 ${dbg.engineStep || 0} 轮）${dbg.finished ? ' · 已收敛' : ''} · 替换桩 ${activeStubCnt} · 模拟命中 ${simCnt}`
      : '未载入';
    root.querySelector('#dbg-cur').textContent = cur
      ? `#${cur.step} 图${cur.graph} L${cur.layer} ${cur.node} · ${cur.action}` +
        (dbg.execSet.has(cur.nodeId) ? '（已执行）' : '（静态预览 · 尚未执行至该步，点击「下一步」推进后捕获结果）') +
        `\n定义域 ${cur.domain || '—'} → 值域 ${cur.range || '—'}` +
        (dbg.blocked.length ? `\n\n阻塞：\n` + dbg.blocked.map((x) => `- ${x.label}：${x.reason}`).join('\n') : '')
      : (dbg.loaded ? '（方案已载入就绪 · 点击「下一步」逐波推进）' : '（进入调试视图自动载入方案）');
    // 同 (graph,layer) 多节点 = 并行组：加徽标标识；已执行/本波
    // 分别着 is-done/is-active（本波可多个同时点亮）。
    const layerCnt = {};
    dbg.trace.forEach((t) => { const k = t.graph + '-' + t.layer; layerCnt[k] = (layerCnt[k] || 0) + 1; });
    // 列表签名：游标/完成/波次/已执行集都没变 → 跳过整段 innerHTML 重建
    // （播放时每步重建 DOM 是主要卡顿源之一）。
    const listSig = `${dbg.i}|${dbg.finished}|${[...dbg.waveSet].join(',')}|${[...dbg.execSet].join(',')}`;
    if (dbg._listSig !== listSig) {
    dbg._listSig = listSig;
    root.querySelector('#dbg-list').innerHTML = dbg.trace.map((t, i) => {
      const par = layerCnt[t.graph + '-' + t.layer] > 1;
      const cls = dbg.execSet.has(t.nodeId)
        ? ((!dbg.finished && dbg.waveSet.has(t.nodeId)) ? ' is-done is-active' : ' is-done')
        : ((!dbg.finished && dbg.waveSet.has(t.nodeId)) ? ' is-active' : '');
      return `<div class="ide-item${cls}" data-i="${i}"><b>#${t.step}</b>` +
        `<span>${esc(t.node)} · ${esc(t.action)}${par ? ' <i class="dbg-par">并行</i>' : ''}</span></div>`;
    }).join('');
    root.querySelectorAll('#dbg-list [data-i]').forEach((d) => d.addEventListener('click', () => { dbg.i = Number(d.dataset.i); applyStep(); }));
    }
    if (window.WorkspaceStore) WorkspaceStore.set('selectedNode', (cur && !dbg.finished) ? cur.nodeId : null);
    renderDbgFlow();
  }

  /* 中栏问答流图：script-runner 带回的 {nodes,edges,graphs} 经 FlowDraw
   * 视口绘制（拖拽平移/滚轮缩放/双击复位）。执行进度着色——trace
   * 下标 ≤ dbg.i 的节点置 success（绿），当前步节点叠加琥珀高亮；
   * 当前节点滚出视口时自动回中（跟随执行）。 */
  function renderDbgFlow() {
    const canvas = document.querySelector('#dbg-flow-canvas');
    if (!canvas) return;
    const tip = document.querySelector('#dbg-flow-tip');
    const g = dbg.graph;
    if (!g || !g.nodes || !g.nodes.length || !window.FlowDraw) {
      const ctx = canvas.getContext('2d');
      const w = canvas.clientWidth || 300, h = canvas.clientHeight || 200;
      if (canvas.width !== w) canvas.width = w;
      if (canvas.height !== h) canvas.height = h;
      ctx.clearRect(0, 0, w, h);
      ctx.fillStyle = '#5c6670';
      ctx.font = '12px sans-serif';
      ctx.textAlign = 'center';
      ctx.fillText('（载入方案后显示问答流图）', w / 2, h / 2);
      if (tip) tip.style.display = 'none';
      return;
    }
    if (tip) tip.style.display = '';
    const cur = dbg.i >= 0 && dbg.i < dbg.trace.length ? dbg.trace[dbg.i] : null;
    // 真实引擎快照（qflow）：直载路径 addr=QFM槽位≈nodes 下标；
    // 启发流水线下 addr=启发引擎 QFM 槽位（与静态下标错位）——
    // 统一经 dbgNodeIdByAddr 双路解析（槽位+label 校验→标签回退）。
    // 任务模式只取主链节点：派生链同名节点不污染主图着色。
    const snapById = new Map();
    dbgMainChainNodes().forEach((n) => {
      const id = dbgNodeIdByAddr(Number(n.addr), n.label);
      if (id && !snapById.has(id)) snapById.set(id, n);
    });
    const dg = {
      nodes: g.nodes.map((n, i) => {
        const sn = snapById.get(n.id);
        if (sn) {
          const doneLike = sn.state === 'processed' || sn.state === 'success' || sn.state === 'done';
          return Object.assign({}, n, {
            state: doneLike ? 'done' : sn.state,
            stateText: doneLike ? '已完成' : sn.stateText,
          });
        }
        if (dbg.execSet.has(n.id) || dbg.doneAddr.has(n.id) || dbg.doneAddr.has(i)) {
          return Object.assign({}, n, { state: 'success', stateText: '已完成' });
        }
        return n;
      }),
      edges: g.edges || [],
      graphs: g.graphs || [],
    };
    // 跟随执行：本波（并行组）包围盒中心出视口则平移回中
    const view = canvas.__flowView;
    // 引擎完成后本波集合视为空——末节点只呈"已完成"绿态，不再琥珀高亮
    const waveIds = dbg.finished ? [] : [...dbg.waveSet];
    if (waveIds.length && view && view.pos && dbg._flowStepKey !== dbg.i) {
      let cx = 0, cy = 0, cn = 0;
      waveIds.forEach((id) => {
        const p = view.pos.get(id);
        if (p) { cx += p.x; cy += p.y; cn++; }
      });
      if (cn) {
        cx /= cn; cy /= cn;
        const vw = canvas.clientWidth || 300, vh = canvas.clientHeight || 200;
        const sx = cx * view.scale + view.tx, sy = cy * view.scale + view.ty;
        if (sx < 50 || sx > vw - 50 || sy < 36 || sy > vh - 36) {
          view.tx = vw / 2 - cx * view.scale;
          view.ty = vh / 2 - cy * view.scale;
        }
      }
    }
    dbg._flowStepKey = dbg.i;
    const refit = dbg._flowRefit;
    dbg._flowRefit = false;
    // 画布签名：节点状态/高亮未变 → 跳过重绘（每步全量重绘是卡顿源之一）
    const drawSig = dg.nodes.map((n) => n.state || '').join(',') + '|' +
      (waveIds.join(',') || '') + '|' + (cur ? cur.nodeId : '');
    if (!refit && dbg._drawSig === drawSig) return;
    dbg._drawSig = drawSig;
    window.FlowDraw.draw(canvas, dg, {
      highlightIds: waveIds.length ? waveIds : (dbg.finished ? null : (cur ? [cur.nodeId] : null)),
      height: '100%', refit,
    });
  }

  function applyStep() { renderDebug(); }

  /** 载入：编辑区 .lan/.pi → loadTask（草稿写入沙盒 KRS_Solution →
   *  inspire.start 重臂 DbgInspireLoop → task.register 注册路由 →
   *  task.post 投递 Pending 父任务）——与系统调试同一条捕获-构建-
   *  执行流水线；sandbox.step 逐轮泵出捕获/构建/执行进度与变量。
   *  + script-runner 静态推演生成步骤列表。
   *  变量显示策略：脚本变更→立即清空（旧变量已失效）；脚本未变→保留
   *  当前显示，等新捕获到达再原地刷新（重置/重部署同语义）。
   *  auto=true 为视图打开自动调用：已载入且脚本未变则跳过（保调试会话）。 */
  async function loadDebug(auto) {
    const lan = scriptEl() ? scriptEl().value : '';
    const pi = piEl() ? piEl().value : '';
    if (!lan.trim()) {
      if (!auto) QAPluginHost.status('脚本编辑区为空——先编辑或载入一个 .lan');
      return;
    }
    if (dbg.loading) return;   // 载入在飞——本次进入不重入
    const changed = dbg.lastLan !== lan || dbg.lastPi !== pi;
    if (auto && dbg.loaded && !changed) {
      // 会话在且脚本未变：不重部署——只重采样变量刷新显示
      // （sandbox.vars 只读不泵）；采样空而之前有变量 → daemon
      // 重启丢引擎 → 落到下方全量重部署。
      const rv = await safe(() => QAPluginHost.call('sandbox', 'vars',
        { id: dbg.sandboxId }), null);
      const pv = rv && rv.payload && rv.payload.vars;
      if (Array.isArray(pv) && (pv.length > 0 || dbg.vars.length === 0)) {
        if (pv.length) dbg.vars = dbgCaptureVars(pv);
        renderDbgVars();
        renderDebug();
        return;
      }
    }
    dbg.loading = true;
    try {
      dbg.playing = false;
      // 新调试会话：若脚本未变更且已有静态推演图，直接复用已有 trace/graph，省掉重复推演与目录轮询瀑布流
      const canReuseStatic = !changed && Array.isArray(dbg.trace) && dbg.trace.length > 0 && dbg.graph;
      if (!canReuseStatic) {
        dbg.trace = []; dbg.blocked = [];
      }
      dbg.i = -1;
      dbg.step = 0; dbg.engineStep = 0; dbg._chainSig = ''; dbg._changed = false;
      dbg.finished = false; dbg.loaded = false;
      dbg.simTrace = []; dbg.caseReport = null;
      dbg.execSet = new Set(); dbg.waveSet = new Set(); dbg.qflow = null; dbg.doneAddr = new Set();
      dbg._addrToNodeId = new Map();
      renderDebug();
      if (changed) {
        dbg.vars = []; dbg.solution = ''; dbg.varTypes = {}; dbg._varKeys = '';
        dbg.varLastGood = {};
        renderDbgVars();
      }
      // 单阶段并行加载：loadTask 在服务端自确保沙盒就绪、按需自动推导默认 args/stubs 并一并返回 inspection，
      // 消除旧版「list -> create -> start + debugCatalog -> loadTask」两级串行 HTTP 瀑布等待。
      const useAutoDefaults = changed || !dbg.inspection;
      const activeArgs = useAutoDefaults ? dbgParseKvPairs(dbg.extraArgsText) : dbgCollectArgs();
      const activeStubs = useAutoDefaults ? {} : dbgCollectStubs();
      QAPluginHost.status(useAutoDefaults
        ? '沙盒载入部署中…'
        : `沙盒载入部署中…（参数 ${Object.keys(activeArgs).length} 项 · 替换桩 ${Object.keys(activeStubs).length} 个）`);
      const trP = canReuseStatic
        ? Promise.resolve(null)
        : safe(() => QAPluginHost.call('script-runner', 'run', { lan }), null);
      const loadReq = {
        id: dbg.sandboxId,
        lan,
        pi,
        attach: dbg.attach,
        args: activeArgs,
        stubs: activeStubs,
        autoDefaults: useAutoDefaults,
      };
      const loadP = safe(() => QAPluginHost.call('sandbox', 'loadTask', loadReq), null);
      let [tr, r] = await Promise.all([trP, loadP]);
      if (tr) {
        dbg.trace = tr.trace; dbg.blocked = tr.blocked; dbg.i = -1; dbg._listSig = '';
        if (tr.graph) { dbg.graph = tr.graph; dbg._flowRefit = true; dbg._flowStepKey = -2; }
        renderDebug();
      }
      const timedOut = !r || (r.ok === false && /timeout|timed out|无响应/i.test(r.err || ''));
      if (timedOut) {
        QAPluginHost.status('沙盒载入无响应，重启沙盒 daemon…');
        if (await dbgRestartSandbox()) {
          r = await safe(() => QAPluginHost.call('sandbox', 'loadTask', loadReq), null);
        }
      }
      if (r && r.inspection) {
        dbgSyncInspection(r.inspection);
        renderDbgConfig();
      }
      if (!r || r.ok === false) {
        QAPluginHost.status('沙盒载入失败：' + ((r && r.err) || '无响应'));
        renderDebug(); return;
      }
      const p = r.payload || {};
      const effStubCount = Object.keys(dbgCollectStubs()).length;
      dbg.varLastGood = {};
      if (Array.isArray(p.vars)) dbg.vars = dbgCaptureVars(p.vars);
      dbg.simTrace = Array.isArray(p.simTrace) ? p.simTrace : [];
      dbg.solution = p.name || p.solution || '_debug_draft';
      dbg.step = 0; dbg.engineStep = Number(p.step) || 0;
      dbg.finished = !!p.finished;
      dbg.loaded = p.code === 1;
      dbg.execSet = new Set(); dbg.waveSet = new Set(); dbg.doneAddr = new Set();
      dbg._addrToNodeId = new Map();
      try { dbgApplyQflow(p.qflow); dbgApplyWave(p.allotted, true); } catch (e) { console.warn('[dbg] qflow apply failed', e); }
      dbg._chainSig = dbgChainSig();
      dbg._attachTried = false;
      if (dbg.loaded) { dbg.lastLan = lan; dbg.lastPi = pi; }
      try { renderDbgVars(); renderDbgSimPanel(); renderDebug(); } catch (e) { console.warn('[dbg] render failed', e); }
      const hint = p.code === 3 ? ' · 物化失败（检查 .lan/.pi 语法）'
        : (p.code === 0 ? ' · 部署失败' : '');
      QAPluginHost.status(p.code === 1
        ? `载入完成（${dbg.solution}）· 替换桩 ${effStubCount} 个 · 变量 ${dbg.vars.length}`
        : `载入失败 code=${p.code}${hint}`);
    } finally { dbg.loading = false; }
  }

  async function pullDebugOut() {
    const r = await safe(() => QAPluginHost.call('debug-console', 'tail',
      { since: dbg.outSeq, id: dbg.sandboxId }), null);
    if (!r) return;
    dbg.outSeq = r.lastSeq || 0;
    const o = document.getElementById('dbg-out');
    if (o && r.lines) { o.textContent += r.lines; o.scrollTop = o.scrollHeight; }
    const st = document.getElementById('dbg-out-stat');
    if (st) st.textContent = 'seq=' + dbg.outSeq;
  }

  async function sendDebugOut(items) {
    const outBox = document.getElementById('ide-debug-out');
    const outBtn = document.getElementById('dbg-out-toggle');
    if (outBox && outBox.classList.contains('is-collapsed')) {
      outBox.classList.remove('is-collapsed');
      if (outBtn) {
        outBtn.textContent = '▾ 调试输出';
        outBtn.classList.remove('is-folded');
        outBtn.setAttribute('aria-expanded', 'true');
      }
      if (window.QAFold) window.QAFold.set('ws.dbgOut', false);
    }
    const r = await safe(() => QAPluginHost.call('debug-console', 'output',
      { items, id: dbg.sandboxId }), null);
    if (r) { QAPluginHost.status('调试输出 seq=' + r.seq); }
    await pullDebugOut();
  }

  function ensureDebug() {
    const root = document.querySelector('#debug-root');
    if (!root) return;
    // 覆盖层兄弟视图（插件/文档/流图）每次进入调试都必须收起——不能只在首次初始化做：
    // 调试视图已初始化过、之后再打开文档/插件视图时，兄弟视图会以 flex:1 占位，
    // 把三栏挤到半高并在底部透出自己的「← 返回」工具栏按钮。
    for (const id of ['ws-plugin', 'ws-doc', 'ws-flow']) {
      const sib = document.getElementById(id);
      if (sib) sib.hidden = true;
    }
    if (!dbg.ready) {
      dbg.ready = true;
      const initLeftFold = window.QAFold ? window.QAFold.get('dbg.left', false) : false;
      const initRightFold = window.QAFold ? window.QAFold.get('dbg.right', false) : false;
      root.innerHTML =
        '<div class="plug-row">' +
        '  <span class="dbg-sep"></span>' +
        '  <button class="ws-btn ws-btn-small" id="dbg-back">← 返回</button>' +
        '  <button class="ws-btn ws-btn-small ws-btn-accent" id="dbg-next">下一步</button>' +
        '  <button class="ws-btn ws-btn-small" id="dbg-play">播放</button>' +
        '  <button class="ws-btn ws-btn-small" id="dbg-reset">重置</button>' +
        '  <button class="ws-btn ws-btn-small" id="dbg-runcase" title="调用内核 sandbox.dbg.case 对当前脚本草稿执行一键子图替换与闭环断言">断言快跑</button>' +
        '  <button class="ws-btn ws-btn-small" id="dbg-exit">退出</button>' +
        '  <span class="ide-hint" id="dbg-stat" style="margin-bottom:0">未载入</span>' +
        '  <span style="margin-left:auto;display:inline-flex;gap:6px;align-items:center">' +
        '    <button class="qa-fold-btn' + (initLeftFold ? ' is-folded' : '') + '" id="dbg-toggle-left" type="button" title="折叠或展开左侧参数与节点列表栏">' + (initLeftFold ? '» 节点栏' : '◧ 节点栏') + '</button>' +
        '    <button class="qa-fold-btn' + (initRightFold ? ' is-folded' : '') + '" id="dbg-toggle-right" type="button" title="折叠或展开右侧变量与模拟轨迹栏">' + (initRightFold ? '« 变量栏' : '◨ 变量栏') + '</button>' +
        '  </span>' +
        '</div>' +
        '<div class="dbg-main' + (initLeftFold ? ' is-left-collapsed' : '') + (initRightFold ? ' is-right-collapsed' : '') + '" id="dbg-main-grid">' +
        '  <div class="dbg-side">' +
        '    <details class="sdbg-details" open>' +
        '      <summary id="dbg-cfg-summary">沙盒参数与子图替换桩</summary>' +
        '      <div class="sdbg-details-body">' +
        '        <div class="sdbg-sec-title">输入参数（args）</div>' +
        '        <div id="dbg-args-box" class="sdbg-kv-list"></div>' +
        '        <input class="ide-input" id="dbg-extra-args" placeholder="附加槽: Slot=1">' +
        '        <div class="sdbg-sec-title">后置子图替换桩（stubs）' +
        '          <span class="sdbg-mini-ops"><a href="#" id="dbg-stubs-all">全桩</a> · <a href="#" id="dbg-stubs-none">全真</a></span>' +
        '        </div>' +
        '        <div id="dbg-stubs-box" class="sdbg-stub-list"></div>' +
        '        <input class="ide-input" id="dbg-expect" placeholder="收敛断言: Result=27">' +
        '        <div class="plug-row" style="margin-bottom:0">' +
        '          <button class="ws-btn ws-btn-small ws-btn-accent" id="dbg-apply-reload">应用并重载</button>' +
        '        </div>' +
        '      </div>' +
        '    </details>' +
        '    <details class="sdbg-details" open>' +
        '      <summary>当前节点详情</summary>' +
        '      <pre class="plug-out" id="dbg-cur" style="border:none;border-top:1px solid var(--line);border-radius:0"></pre>' +
        '    </details>' +
        '    <div class="ide-list" id="dbg-list"></div>' +
        '  </div>' +
        '  <div class="dbg-flow">' +
        '    <canvas id="dbg-flow-canvas"></canvas>' +
        '    <div class="dbg-flow-tip" id="dbg-flow-tip">拖拽平移 · 滚轮缩放 · 双击复位</div>' +
        '  </div>' +
        '  <div class="dbg-vars">' +
        '    <div id="dbg-sim-panel" class="sdbg-side-sim" hidden></div>' +
        '    <div class="dbg-vars-head">变量 <span class="ide-hint" id="dbg-vars-stat">未转储</span></div>' +
        '    <div class="dbg-vars-list" id="dbg-vars-list"></div>' +
        '  </div>' +
        '</div>';
      const dbgGrid = root.querySelector('#dbg-main-grid');
      const btnL = root.querySelector('#dbg-toggle-left');
      const btnR = root.querySelector('#dbg-toggle-right');
      if (dbgGrid && btnL) {
        btnL.addEventListener('click', () => {
          const folded = dbgGrid.classList.toggle('is-left-collapsed');
          btnL.textContent = folded ? '» 节点栏' : '◧ 节点栏';
          btnL.classList.toggle('is-folded', folded);
          if (window.QAFold) window.QAFold.set('dbg.left', folded);
          setTimeout(() => { renderDbgFlow(); window.dispatchEvent(new Event('resize')); }, 30);
        });
      }
      if (dbgGrid && btnR) {
        btnR.addEventListener('click', () => {
          const folded = dbgGrid.classList.toggle('is-right-collapsed');
          btnR.textContent = folded ? '« 变量栏' : '◨ 变量栏';
          btnR.classList.toggle('is-folded', folded);
          if (window.QAFold) window.QAFold.set('dbg.right', folded);
          setTimeout(() => { renderDbgFlow(); window.dispatchEvent(new Event('resize')); }, 30);
        });
      }
      root.querySelector('#dbg-back').addEventListener('click', () => {
        const t = document.querySelector('#ide-tabs [data-tab="script"]');
        if (t) { t.click(); return; }
        const ov = document.getElementById('ws-overlay');
        const d = document.getElementById('ws-debug');
        if (ov) ov.hidden = true; if (d) d.hidden = true;
      });
      root.querySelector('#dbg-next').addEventListener('click', dbgDoStep);
      root.querySelector('#dbg-reset').addEventListener('click', dbgDoReset);
      root.querySelector('#dbg-runcase').addEventListener('click', dbgDoRunCase);
      root.querySelector('#dbg-exit').addEventListener('click', dbgDoExit);
      root.querySelector('#dbg-apply-reload').addEventListener('click', () => loadDebug(false));
      root.querySelector('#dbg-extra-args').addEventListener('input', (e) => {
        dbg.extraArgsText = e.target.value;
      });
      root.querySelector('#dbg-expect').addEventListener('input', (e) => {
        dbg.expectText = e.target.value;
        renderDbgSimPanel();
      });
      root.querySelector('#dbg-stubs-all').addEventListener('click', (e) => {
        e.preventDefault();
        Object.values(dbg.stubConfigs).forEach((c) => { if (c) c.enabled = true; });
        renderDbgConfig();
      });
      root.querySelector('#dbg-stubs-none').addEventListener('click', (e) => {
        e.preventDefault();
        Object.values(dbg.stubConfigs).forEach((c) => { if (c) c.enabled = false; });
        renderDbgConfig();
      });
      root.querySelector('#dbg-play').addEventListener('click', (ev) => {
        if (dbg.playing) { dbg.playing = false; ev.target.textContent = '播放'; return; }
        if (!dbg.loaded) { QAPluginHost.status('尚未载入方案（进入调试视图自动加载）'); return; }
        dbg.playing = true;
        ev.target.textContent = '停止';
        // 顺序步进循环：每轮等上一次 sandbox.step 返回（含变量重采样）
        // 再紧接着下一轮——无固定间隔空转；每轮间让出 ~40ms 供 UI 重绘。
        (async () => {
          let n = 0;
          while (dbg.playing && dbg.loaded && !dbg.finished && ++n <= 500) {
            if (await dbgDoStep() === false) break;
            await new Promise((r) => setTimeout(r, 40));
          }
          dbg.playing = false;
          const b = document.querySelector('#dbg-play');
          if (b) b.textContent = '播放';
        })();
      });
      // 输出区已移出覆盖层，挂在 #ide-debug-out 底部面板（静态 DOM）
      document.getElementById('dbg-out-pull').addEventListener('click', pullDebugOut);
      document.getElementById('dbg-out-clear').addEventListener('click', () => {
        const o = document.getElementById('dbg-out'); if (o) o.textContent = '';
      });
      document.getElementById('dbg-out-auto').addEventListener('click', (ev) => {
        if (dbg.outTimer) { clearInterval(dbg.outTimer); dbg.outTimer = null; ev.target.textContent = '自动'; return; }
        dbg.outTimer = setInterval(pullDebugOut, 1500); ev.target.textContent = '停止'; pullDebugOut();
      });
      document.getElementById('dbg-out-send').addEventListener('click', async () => {
        const t = document.getElementById('dbg-out-t').value;
        const raw = document.getElementById('dbg-out-v').value;
        let v = raw;
        if (t === 'uint' || t === 'si') v = Number(raw) || 0;
        if (t === 'bool') v = /^(1|true|是|y)$/i.test(raw.trim());
        await sendDebugOut([{ t, v }]);
      });
      document.getElementById('dbg-out-demo').addEventListener('click', () => sendDebugOut([
        { t: 'str', v: 'demo' }, { t: 'uint', v: 42 }, { t: 'bool', v: true }, { t: 'si', v: 655400 },
      ]));
      renderDbgVars();
      renderDbgFlow();
      pullDebugOut();
    }
    loadDebug(true);
  }

  window.addEventListener('qa-tab-open', (e) => {
    if (e.detail === 'flow') ensureFlow();
    if (e.detail === 'debug') ensureDebug();
  });
  window.addEventListener('qa-debug-exit', () => { dbgDoExit(); });

  /* ---------- 状态栏联动 ---------- */
  function updateStatus() {
    if (!window.WorkspaceStore) return;
    const s = WorkspaceStore.get();
    const total = (s.validation || []).length;
    const errs = (s.validation || []).filter((x) => x.level === 'error').length;
    const nodes = s.flow ? s.flow.nodeCount : 0;
    if (window.Workbench) Workbench.setStatus(`流图节点 ${nodes} · 问题 ${errs}/${total} · 版本 ${s.versionCount || 0} · ${s.status || '就绪'}`);
  }

  function registerAll() {
    if (!window.Workbench || !window.QAPluginHost) return;
    Workbench.register({ id: 'files', label: '文件', icon: '🗂', panels: [filesPanel] });
    Workbench.register({ id: 'edit', label: '编辑', icon: '✎', scope: 'script', panels: [casesPanel, outlinePanel, piPanel, snippetsPanel, versionPanel, runnerPanel, quickLint, quickDocgen] });
    Workbench.register({ id: 'lib', label: '库', icon: '▤', panels: [maplibPanel, kbasePanel, demandPanel, kernelPanel, quickDep] });
    Workbench.register({ id: 'doc', label: '文档', icon: '❏', panels: [docsPanel, docMgrPanel, kwPanel, capPanel, quickSync, quickTest] });

    /** 把插件 UI 挂载到工作区覆盖层（#ws-plugin），覆盖知识库/脚本编辑区 */
    function openPluginOverlay(id, name) {
      const pan = (QAPluginHost.panels || []).find((p) => p.pluginId === id);
      const ov = document.getElementById('ws-overlay');
      const holder = document.getElementById('ws-plugin-body');
      if (!pan || !ov || !holder) return;
      const ti = document.getElementById('ws-plugin-title');
      if (ti) ti.textContent = name || pan.title || id;
      holder.innerHTML = '';
      if (pan.element) holder.appendChild(pan.element);
      document.getElementById('ws-plugin').hidden = false;
      const f = document.getElementById('ws-flow'); if (f) f.hidden = true;
      const d = document.getElementById('ws-debug'); if (d) d.hidden = true;
      const dc = document.getElementById('ws-doc'); if (dc) dc.hidden = true;
      ov.hidden = false;
    }
    window.IDEOpenPlugin = openPluginOverlay;

    // 插件面板组：直接挂插件元素到内容区（不再嵌套外层窗口），
    // 不显示每个插件的标题详情；整区滚动，顶部仅一个刷新按钮。
    // 插件列表：仅名称；点击把该插件 UI 挂载到工作区覆盖层（#ws-plugin），
    // 覆盖知识库/脚本编辑区；点标签按钮后覆盖层隐藏（workbench.selectTab 负责）。
    const pluginPanels = {
      title: '插件',
      render(content) {
        const wrap = document.createElement('div');
        wrap.innerHTML = '<div class="plug-row"><button class="ws-btn ws-btn-small" id="pb-rf">刷新</button>'
          + '<input class="plug-search" id="pb-q" placeholder="搜索插件…" style="flex:1;margin-left:6px"></div>'
          + '<div id="pb-list"></div>';
        content.appendChild(wrap);
        const avail = () => {
          const man = (window.QAPluginHost && QAPluginHost.manifests) || [];
          const pan = (window.QAPluginHost && QAPluginHost.panels) || [];
          return man.filter((m) => pan.some((p) => p.pluginId === m.id));
        };
        function renderList() {
          const q = ((wrap.querySelector('#pb-q') || {}).value || '').trim().toLowerCase();
          const lb = wrap.querySelector('#pb-list');
          const list = avail().filter((m) => !q || (m.name || m.id).toLowerCase().includes(q));
          lb.innerHTML = '';
          if (!list.length) lb.innerHTML = '<div class="ide-item ide-empty">无插件</div>';
          list.forEach((m) => {
            const it = document.createElement('div');
            it.className = 'ide-item';
            it.innerHTML = '<b>' + esc(m.name || m.id) + '</b>';
            it.addEventListener('click', () => openPluginOverlay(m.id, m.name));
            lb.appendChild(it);
          });
        }
        wrap.querySelector('#pb-rf').addEventListener('click', () => {
          if (window.QAPluginHost && QAPluginHost.load) QAPluginHost.load().then(renderList).catch(renderList);
          else renderList();
        });
        wrap.querySelector('#pb-q').addEventListener('input', renderList);
        if (window.QAPluginHost && QAPluginHost.load) QAPluginHost.load().then(renderList).catch(renderList);
        else renderList();
      }
    };
    Workbench.register({ id: 'plugins', label: '插件', icon: '◈', panels: [pluginPanels] });

    if (window.WorkspaceStore) {
      WorkspaceStore.subscribe('flow', redrawFlow);
      WorkspaceStore.subscribe('selectedNode', redrawFlow);
      WorkspaceStore.subscribe('*', updateStatus);
      updateStatus();
    }
  }

  window.IDEPanels = { registerAll };
})();
