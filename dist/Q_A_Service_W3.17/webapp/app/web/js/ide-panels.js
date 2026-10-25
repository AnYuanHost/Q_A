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
  const esc = (s) => String(s == null ? '' : s).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');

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
          ? r.nodes.map((n) => `<div class="ide-item" data-line="${n.line}"><b>${n.name || '—'}</b><span>${n.state} · L${n.line}</span></div>`).join('')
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
          ...r.missing.map((p) => `<div class="ide-item"><b>${p}</b><span>缺失</span></div>`),
          ...r.unused.map((p) => `<div class="ide-item"><b>${p}</b><span>未使用</span></div>`),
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
        box.innerHTML = r.snippets.map((s) => `<div class="ide-item" data-id="${s.id}"><b>${s.title}</b><span>${s.desc}</span></div>`).join('');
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
          ? r.snapshots.map((s) => `<div class="ide-item" data-id="${s.id}"><b>${esc(s.name)}</b><span>${s.lanLines} 行</span></div>`).join('')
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
          ? r.results.map((x) => `<div class="ide-item" data-name="${x.name}"><b>${x.name}</b><span>${x.domain} → ${x.range}</span></div>`).join('')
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
          ? r.results.map((x) => `<div class="ide-item"><b>${x.title}</b><span>${x.snippet || x.file}</span></div>`).join('')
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
        '<div class="plug-row"><input class="plug-input" id="ide-doc-q" placeholder="搜索内核文档（标题/正文）" /><button class="ws-btn ws-btn-small" id="ide-doc-go">搜</button></div>' +
        '<div class="ide-list" id="ide-doc-list"></div>';
      const list = el.querySelector('#ide-doc-list');
      const run = async () => {
        const q = el.querySelector('#ide-doc-q').value.trim();
        const r = await safe(() => QAPluginHost.call('docs-index', 'search', { q, limit: 40 }), null);
        if (!r) { list.innerHTML = '<div class="ide-item ide-empty">插件不可用</div>'; return; }
        list.innerHTML = r.results.length
          ? r.results.map((x) => `<div class="ide-item"><b>${x.title}</b><span>${x.file}</span></div>`).join('')
          : '<div class="ide-item ide-empty">无匹配</div>';
      };
      el.querySelector('#ide-doc-go').addEventListener('click', run);
      el.querySelector('#ide-doc-q').addEventListener('keydown', (e) => { if (e.key === 'Enter') run(); });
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

  const filesPanel = {
    title: '资源管理器',
    scope: 'repo',
    render(el) {
      el.innerHTML =
        '<div class="plug-row"><select class="filter-select" id="ide-fs-scope"><option value="repo">内核仓库</option><option value="app">生态侧 app</option></select>' +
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

  /* ---------- 工作区标签页：调试 ---------- */
  const dbg = { trace: [], blocked: [], i: -1, timer: null, ready: false, outSeq: 0, outTimer: null };

  function renderDebug() {
    const root = document.querySelector('#debug-root');
    if (!root) return;
    const cur = dbg.trace[dbg.i] || null;
    root.querySelector('#dbg-stat').textContent = dbg.trace.length
      ? `第 ${dbg.i + 1}/${dbg.trace.length} 步 · 阻塞 ${dbg.blocked.length}`
      : '未载入';
    root.querySelector('#dbg-cur').textContent = cur
      ? `#${cur.step} 图${cur.graph} L${cur.layer} ${cur.node} · ${cur.action}\n定义域 ${cur.domain || '—'} → 值域 ${cur.range || '—'}` +
        (dbg.blocked.length ? `\n\n阻塞：\n` + dbg.blocked.map((x) => `- ${x.label}：${x.reason}`).join('\n') : '')
      : '（点「载入」开始）';
    root.querySelector('#dbg-list').innerHTML = dbg.trace.map((t, i) =>
      `<div class="ide-item${i === dbg.i ? ' is-active' : ''}" data-i="${i}"><b>#${t.step}</b><span>${esc(t.node)} · ${esc(t.action)}</span></div>`
    ).join('');
    root.querySelectorAll('#dbg-list [data-i]').forEach((d) => d.addEventListener('click', () => { dbg.i = Number(d.dataset.i); applyStep(); }));
    if (window.WorkspaceStore) WorkspaceStore.set('selectedNode', cur ? cur.nodeId : null);
  }

  function applyStep() { renderDebug(); }

  async function loadDebug() {
    const r = await safe(() => QAPluginHost.call('script-runner', 'run', { lan: scriptEl() ? scriptEl().value : '' }), null);
    if (!r) return;
    dbg.trace = r.trace; dbg.blocked = r.blocked; dbg.i = -1;
    renderDebug();
    QAPluginHost.status(`已载入：${r.trace.length} 步 / 阻塞 ${r.blocked.length}`);
  }

  async function pullDebugOut() {
    const root = document.querySelector('#debug-root');
    if (!root) return;
    const r = await safe(() => QAPluginHost.call('debug-console', 'tail', { since: dbg.outSeq }), null);
    if (!r) return;
    dbg.outSeq = r.lastSeq || 0;
    const o = root.querySelector('#dbg-out');
    if (o && r.lines) { o.textContent += r.lines; o.scrollTop = o.scrollHeight; }
    const st = root.querySelector('#dbg-out-stat');
    if (st) st.textContent = 'seq=' + dbg.outSeq;
  }

  async function sendDebugOut(items) {
    const r = await safe(() => QAPluginHost.call('debug-console', 'output', { items }), null);
    if (r) { QAPluginHost.status('调试输出 seq=' + r.seq); }
    await pullDebugOut();
  }

  function ensureDebug() {
    const root = document.querySelector('#debug-root');
    if (!root) return;
    if (!dbg.ready) {
      dbg.ready = true;
      root.innerHTML =
        '<div class="plug-row">' +
        '  <button class="ws-btn ws-btn-small" id="dbg-load">载入</button>' +
        '  <button class="ws-btn ws-btn-small" id="dbg-prev">上一步</button>' +
        '  <button class="ws-btn ws-btn-small ws-btn-accent" id="dbg-next">下一步</button>' +
        '  <button class="ws-btn ws-btn-small" id="dbg-play">播放</button>' +
        '  <button class="ws-btn ws-btn-small" id="dbg-reset">重置</button>' +
        '  <span class="ide-hint" id="dbg-stat">未载入</span>' +
        '</div>' +
        '<div class="dbg-grid">' +
        '  <pre class="plug-out" id="dbg-cur"></pre>' +
        '  <div class="ide-list" id="dbg-list"></div>' +
        '</div>' +
        '<div class="dbg-out-head">输出' +
        '  <button class="ws-btn ws-btn-small" id="dbg-out-pull">拉取</button>' +
        '  <button class="ws-btn ws-btn-small" id="dbg-out-auto">自动</button>' +
        '  <button class="ws-btn ws-btn-small" id="dbg-out-clear">清空</button>' +
        '  <select class="ide-input" id="dbg-out-t" style="width:80px">' +
        '    <option value="str">str</option><option value="uint">uint</option>' +
        '    <option value="bool">bool</option><option value="si">si</option></select>' +
        '  <input class="ide-input" id="dbg-out-v" placeholder="值（如 42 / true / 文本）" style="width:200px">' +
        '  <button class="ws-btn ws-btn-small ws-btn-accent" id="dbg-out-send">发送</button>' +
        '  <button class="ws-btn ws-btn-small" id="dbg-out-demo">示例</button>' +
        '  <span class="ide-hint" id="dbg-out-stat"></span>' +
        '</div>' +
        '<pre class="plug-out" id="dbg-out"></pre>';
      root.querySelector('#dbg-load').addEventListener('click', loadDebug);
      root.querySelector('#dbg-prev').addEventListener('click', () => { if (dbg.i > 0) { dbg.i--; applyStep(); } });
      root.querySelector('#dbg-next').addEventListener('click', () => { if (dbg.i < dbg.trace.length - 1) { dbg.i++; applyStep(); } });
      root.querySelector('#dbg-reset').addEventListener('click', () => { dbg.i = -1; applyStep(); });
      root.querySelector('#dbg-play').addEventListener('click', () => {
        if (dbg.timer) { clearInterval(dbg.timer); dbg.timer = null; return; }
        dbg.timer = setInterval(() => {
          if (dbg.i < dbg.trace.length - 1) { dbg.i++; applyStep(); }
          else { clearInterval(dbg.timer); dbg.timer = null; }
        }, 700);
      });
      root.querySelector('#dbg-out-pull').addEventListener('click', pullDebugOut);
      root.querySelector('#dbg-out-clear').addEventListener('click', () => {
        const o = root.querySelector('#dbg-out'); if (o) o.textContent = '';
      });
      root.querySelector('#dbg-out-auto').addEventListener('click', (ev) => {
        if (dbg.outTimer) { clearInterval(dbg.outTimer); dbg.outTimer = null; ev.target.textContent = '自动'; return; }
        dbg.outTimer = setInterval(pullDebugOut, 1500); ev.target.textContent = '停止'; pullDebugOut();
      });
      root.querySelector('#dbg-out-send').addEventListener('click', async () => {
        const t = root.querySelector('#dbg-out-t').value;
        const raw = root.querySelector('#dbg-out-v').value;
        let v = raw;
        if (t === 'uint' || t === 'si') v = Number(raw) || 0;
        if (t === 'bool') v = /^(1|true|是|y)$/i.test(raw.trim());
        await sendDebugOut([{ t, v }]);
      });
      root.querySelector('#dbg-out-demo').addEventListener('click', () => sendDebugOut([
        { t: 'str', v: 'demo' }, { t: 'uint', v: 42 }, { t: 'bool', v: true }, { t: 'si', v: 655400 },
      ]));
      pullDebugOut();
    }
    loadDebug();
  }

  window.addEventListener('qa-tab-open', (e) => {
    if (e.detail === 'flow') ensureFlow();
    if (e.detail === 'debug') ensureDebug();
  });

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
    Workbench.register({ id: 'edit', label: '编辑', icon: '✎', scope: 'script', panels: [outlinePanel, piPanel, snippetsPanel, versionPanel, runnerPanel, quickLint, quickDocgen] });
    Workbench.register({ id: 'lib', label: '库', icon: '▤', panels: [maplibPanel, kbasePanel, demandPanel, kernelPanel, quickDep] });
    Workbench.register({ id: 'doc', label: '文档', icon: '❏', panels: [docsPanel, kwPanel, capPanel, quickSync, quickTest] });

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
        function openPlugin(id, name) {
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
          ov.hidden = false;
        }
        function renderList() {
          const q = ((wrap.querySelector('#pb-q') || {}).value || '').trim().toLowerCase();
          const lb = wrap.querySelector('#pb-list');
          const list = avail().filter((m) => !q || (m.name || m.id).toLowerCase().includes(q));
          lb.innerHTML = '';
          if (!list.length) lb.innerHTML = '<div class="ide-item ide-empty">无插件</div>';
          list.forEach((m) => {
            const it = document.createElement('div');
            it.className = 'ide-item';
            it.innerHTML = '<b>' + (m.name || m.id) + '</b>';
            it.addEventListener('click', () => openPlugin(m.id, m.name));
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
