/**
 * 问答流图节点 & 解决方案 → 映射概述 / 解决方案概述浮层检视器（MapOverviewUI）
 *
 * 职责：
 *   1. 映射概述（MapOverview_KRS + 30 个 <Provider>_MapOverview_KRS）：
 *      展示内核在册映射在哪些定义域/值域元素上操作、执行什么任务、所属映射检索器、
 *      「映射实体 ↔ 概述实体 ↔ 文档手册实体」三元超索引链及内联 Markdown 文档手册。
 *   2. 解决方案概述（SolutionOverview_KRS）：
 *      展示解决方案的角色分类（源头生产/子图替换/多分支筛选/问题键投递/调试替换/检验案例）、
 *      解决什么父问题与后置流图逐层串并行子任务拆分流程、前后置参数元素契约（含 .pi 类型与 Common/Login 模式）、
 *      所调用的可执行原子映射与派生的子方案（支持点击芯片递归联查概述）、
 *      「解决方案实体 ↔ 方案概述实体 ↔ 脚本与手册实体」三元超索引链及内联 .lan / .pi / 归属库手册阅读。
 *   3. 智能节点路由（showForNode）：
 *      点击任意流图节点或其右侧「概述」按钮时：
 *      - 若节点为启发性子问题 / 解决方案节点，自动打开【解决方案概述】；
 *      - 若节点为可执行 C++ 映射节点，自动打开【映射概述】；
 *      - 若同名同时存在解决方案与 C++ 映射，顶部提供【解决方案概述 | 映射概述】一键切换标签。
 */
(function () {
  'use strict';

  const SEARCHER_META = {
    KRSPDZ_MapSearcher: {
      short: '零轮询内建',
      full: 'KRSPollingDrivenZero_MapSearcher（零轮询调度内建检索器）',
      cls: 'mo-srch-pdz',
    },
    KRSPDZ_PMapSet: {
      short: '引擎私有 PMap',
      full: 'KRSPDZ_PMapSet（引擎实例私有映射表 · SvcPMap / Bootstrap）',
      cls: 'mo-srch-pmap',
    },
    KRSPDZ_UMapSet: {
      short: '插件通用 UMS',
      full: 'KRSPDZ_UMapSet（UniversalMapSearcher · 插件 DLL 导出检索器）',
      cls: 'mo-srch-ums',
    },
    ESM_Lib_Manage: {
      short: '内核静态库 ESMLib',
      full: 'ESM_Lib_Manage / ESM_Lib_NameOrder（内核静态基础库检索器）',
      cls: 'mo-srch-esm',
    },
    BootstrapSolutionDictMap: {
      short: '自举方案字典',
      full: 'BootstrapSolutionDictMap（启发性子问题 · 同构子图替换方案）',
      cls: 'mo-srch-bsdm',
    },
  };

  const SOL_REGISTRY_META = {
    BootstrapSolutionDictMap: {
      short: '自举方案总字典',
      full: 'BootstrapSolutionDictMap（系统自举与动态加载登记的解决方案总表）',
      cls: 'mo-srch-bsdm',
    },
    SolutionMatchInformationManagerDict: {
      short: '前置图匹配字典 SMIMD',
      full: 'SolutionMatchInformationManagerDict（按图1前置签名匹配替换 Untractable 节点）',
      cls: 'mo-srch-ums',
    },
    BranchFilterRegistry: {
      short: '分支筛选注册表 0x28102',
      full: 'BranchFilterRegistry（多候选分支专属判别筛选方案注册表）',
      cls: 'mo-srch-pmap',
    },
    SandboxDbgStubRouteTable: {
      short: '沙盒替换路由表',
      full: 'SandboxDbgStubRouteTable（隔离沙盒调试引擎 *_DbgReplace 子图替换桩路由）',
      cls: 'mo-srch-pdz',
    },
  };

  const SOL_ROLE_META = {
    Source: { label: '源头自启动方案', cls: 'is-sol-source' },
    Replace: { label: '子图替换方案', cls: 'is-sol' },
    BranchFilter: { label: '多分支筛选方案', cls: 'is-sol-filter' },
    Poster: { label: '问题键海报方案', cls: 'is-sol' },
    DbgReplace: { label: '沙盒替换模拟桩', cls: 'is-sol-dbg' },
    Case: { label: '沙盒检验案例', cls: 'is-map' },
  };

  const NODE_STATE_ZH = {
    zero: '零态 (Zero)',
    processed: '已处理 (Processed)',
    tractable: '可执行 (Tractable)',
    pending: '待展开 (Pending)',
    untractable: '★需启发 (Untractable)',
    'tra-untractable': '待前驱 (TraUntractable)',
    trauntractable: '待前驱 (TraUntractable)',
    wait: '等待中 (Wait)',
    success: '成功 (Success)',
    done: '已完成 (Done)',
    idle: '未投递 (Idle)',
  };

  const mapCache = new Map();
  const solCache = new Map();
  let rootEl = null;
  let cardEl = null;

  let currentView = null; // { mode: 'map'|'solution', node, mapData, solData, ctx }
  let navHistory = [];
  let manualOpen = false;
  let scriptOpen = false;
  let dragState = null;

  const esc = (s) => String(s == null ? '' : s)
    .replace(/&/g, '&amp;')
    .replace(/</g, '&lt;')
    .replace(/>/g, '&gt;')
    .replace(/"/g, '&quot;');

  function fmtInlineCode(s) {
    return esc(s).replace(/`([^`]+)`/g, '<code>$1</code>');
  }

  function ensureRoot() {
    if (rootEl) return rootEl;
    rootEl = document.createElement('div');
    rootEl.id = 'mapov-modal';
    rootEl.className = 'mo-backdrop';
    rootEl.hidden = true;
    rootEl.innerHTML =
      '<div class="mo-card" id="mapov-card" role="dialog" aria-modal="true" aria-labelledby="mapov-title">' +
      '  <div class="mo-head" id="mapov-drag-handle" title="按住标题栏可自由拖动位置">' +
      '    <div class="mo-head-main">' +
      '      <button class="mo-back-btn" id="mapov-back" type="button" hidden title="返回上一级概述">← 返回</button>' +
      '      <span class="mo-kind-pill" id="mapov-kind">概述</span>' +
      '      <code class="mo-map-name" id="mapov-name">—</code>' +
      '      <span class="mo-node-state" id="mapov-state" hidden></span>' +
      '      <div class="mo-mode-tabs" id="mapov-tabs" hidden>' +
      '        <button class="mo-tab-btn" data-tab="solution" type="button">解决方案概述</button>' +
      '        <button class="mo-tab-btn" data-tab="map" type="button">映射概述</button>' +
      '      </div>' +
      '    </div>' +
      '    <div class="mo-head-ops">' +
      '      <span class="mo-src-tag" id="mapov-source"></span>' +
      '      <button class="mo-close-btn" id="mapov-close" type="button" title="关闭（Esc）" aria-label="关闭">✕</button>' +
      '    </div>' +
      '  </div>' +
      '  <div class="mo-subhead" id="mapov-title">—</div>' +
      '  <div class="mo-body" id="mapov-body"></div>' +
      '  <div class="mo-foot" id="mapov-foot"></div>' +
      '</div>';
    document.body.appendChild(rootEl);
    cardEl = rootEl.querySelector('#mapov-card');

    rootEl.addEventListener('click', (e) => {
      if (e.target === rootEl) close();
    });
    rootEl.querySelector('#mapov-close').addEventListener('click', close);
    rootEl.querySelector('#mapov-back').addEventListener('click', () => {
      if (!navHistory.length) return;
      currentView = navHistory.pop();
      manualOpen = false;
      scriptOpen = false;
      renderActiveView();
    });
    rootEl.querySelector('#mapov-tabs').addEventListener('click', (e) => {
      const btn = e.target.closest('.mo-tab-btn');
      if (!btn || !currentView) return;
      const targetTab = btn.getAttribute('data-tab');
      if (targetTab && targetTab !== currentView.mode) {
        currentView.mode = targetTab;
        manualOpen = false;
        scriptOpen = false;
        renderActiveView();
      }
    });

    const handle = rootEl.querySelector('#mapov-drag-handle');
    handle.addEventListener('mousedown', (e) => {
      if (e.target.closest('button')) return;
      const r = cardEl.getBoundingClientRect();
      dragState = {
        startX: e.clientX,
        startY: e.clientY,
        origLeft: r.left,
        origTop: r.top,
      };
      cardEl.style.position = 'fixed';
      cardEl.style.left = r.left + 'px';
      cardEl.style.top = r.top + 'px';
      cardEl.style.margin = '0';
      e.preventDefault();
    });
    window.addEventListener('mousemove', (e) => {
      if (!dragState || !cardEl) return;
      const nx = Math.max(8, Math.min(window.innerWidth - 120, dragState.origLeft + (e.clientX - dragState.startX)));
      const ny = Math.max(8, Math.min(window.innerHeight - 80, dragState.origTop + (e.clientY - dragState.startY)));
      cardEl.style.left = nx + 'px';
      cardEl.style.top = ny + 'px';
    });
    window.addEventListener('mouseup', () => { dragState = null; });
    document.addEventListener('keydown', (e) => {
      if (!rootEl || rootEl.hidden) return;
      if (e.key === 'Escape') {
        e.preventDefault();
        close();
      }
    });
    return rootEl;
  }

  function close() {
    if (!rootEl) return;
    rootEl.hidden = true;
    dragState = null;
    navHistory = [];
  }

  function resetCardPosition() {
    if (!cardEl) return;
    cardEl.style.position = '';
    cardEl.style.left = '';
    cardEl.style.top = '';
    cardEl.style.margin = '';
  }

  async function apiGet(relUrl) {
    if (typeof DataSource !== 'undefined' && DataSource && typeof DataSource.get === 'function') {
      return DataSource.get(relUrl);
    }
    const r = await fetch('/api/v1' + relUrl);
    const j = await r.json();
    if (!j || !j.ok) throw new Error((j && j.error) || '请求概述接口失败');
    return j.data;
  }

  async function fetchMapOverview(mapName) {
    if (mapCache.has(mapName)) return mapCache.get(mapName);
    const data = await apiGet('/maps/overview?name=' + encodeURIComponent(mapName) + '&includeManual=1');
    if (data && (data.isRegisteredMap || data.kind === 'inspired-solution')) {
      mapCache.set(mapName, data);
    }
    return data;
  }

  async function fetchSolutionOverview(stem) {
    const clean = String(stem || '').trim().replace(/\.(lan|pi)$/i, '');
    const key = clean.toLowerCase();
    if (solCache.has(key)) return solCache.get(key);
    const data = await apiGet(
      '/solutions/overview?name=' + encodeURIComponent(clean) + '&includeSource=1&includeManual=1'
    );
    if (data && data.ok) {
      solCache.set(key, data);
    }
    return data;
  }

  function renderChannelBadges(channelsStr, metaDict, emptyText) {
    const parts = String(channelsStr || '').split('|').map((s) => s.trim()).filter(Boolean);
    if (!parts.length) {
      return `<span class="mo-badge mo-srch-none">${esc(emptyText)}</span>`;
    }
    return parts.map((ch) => {
      const m = metaDict[ch] || { short: ch, full: ch, cls: 'mo-srch-esm' };
      return `<span class="mo-badge ${m.cls}" title="${esc(m.full)}">${esc(m.short)}</span>`;
    }).join('');
  }

  function jumpToKnowledgeBase(kbId) {
    if (!kbId) return;
    close();
    window.dispatchEvent(new CustomEvent('qa-open-kbase', { detail: { kbId } }));
  }

  function jumpToSolutionByStem(stem) {
    if (!stem) return;
    const ctx = currentView && currentView.ctx;
    close();
    if (ctx && typeof ctx.onJumpSolution === 'function' && (!ctx.solutionStem || ctx.solutionStem !== stem)) {
      ctx.onJumpSolution(stem);
      return;
    }
    window.dispatchEvent(new CustomEvent('qa-open-solution', { detail: { stem } }));
  }

  function pushHistoryAndNavigate(kind, targetName) {
    if (!targetName) return;
    if (currentView) {
      navHistory.push(Object.assign({}, currentView));
    }
    manualOpen = false;
    scriptOpen = false;
    if (kind === 'solution') {
      openSolutionInternal(targetName, currentView ? currentView.ctx : null, true);
    } else {
      openMapInternal(targetName, currentView ? currentView.ctx : null, true);
    }
  }

  function syncHeaderCommon(label, node) {
    const backBtn = rootEl.querySelector('#mapov-back');
    const nameEl = rootEl.querySelector('#mapov-name');
    const stateEl = rootEl.querySelector('#mapov-state');
    const tabsEl = rootEl.querySelector('#mapov-tabs');

    backBtn.hidden = navHistory.length === 0;
    nameEl.textContent = label || '—';

    const rawState = String((node && (node.stateText || node.state)) || '').trim();
    const stateNorm = String((node && node.state) || '').toLowerCase();
    const stateLabel = NODE_STATE_ZH[stateNorm] || rawState;
    const extraNodeTags = [];
    if (stateLabel) extraNodeTags.push(stateLabel);
    if (node && node.inspire) extraNodeTags.push('启发位');
    if (node && node.addr != null && node.addr < 0xFF000000) extraNodeTags.push('#' + node.addr);
    if (node && node.machine && node.machine.id != null) {
      extraNodeTags.push(`PD#${node.machine.id} ${node.machine.stateText || node.machine.state || ''}`.trim());
    }
    if (node && node.graph != null) {
      extraNodeTags.push(node.graph === 0 ? '图1·前置匹配' : `图${node.graph + 1}·后置子任务`);
    }
    if (extraNodeTags.length) {
      stateEl.textContent = extraNodeTags.join(' · ');
      stateEl.hidden = false;
    } else {
      stateEl.hidden = true;
    }

    const hasBoth = !!(
      currentView &&
      currentView.mapData &&
      currentView.mapData.isRegisteredMap &&
      currentView.solData &&
      currentView.solData.ok
    );
    tabsEl.hidden = !hasBoth;
    if (hasBoth) {
      tabsEl.querySelectorAll('.mo-tab-btn').forEach((b) => {
        b.classList.toggle('is-active', b.getAttribute('data-tab') === currentView.mode);
      });
    }
  }

  function renderLoading(label, node, hint) {
    ensureRoot();
    syncHeaderCommon(label, node);
    const kindEl = rootEl.querySelector('#mapov-kind');
    const srcEl = rootEl.querySelector('#mapov-source');
    const titleEl = rootEl.querySelector('#mapov-title');
    const bodyEl = rootEl.querySelector('#mapov-body');
    const footEl = rootEl.querySelector('#mapov-foot');

    kindEl.textContent = '加载中';
    kindEl.className = 'mo-kind-pill';
    srcEl.textContent = '';
    titleEl.textContent = hint || '正在检索内核意向性概述网络…';
    bodyEl.innerHTML = '<div class="mo-loading">正在读取概述与三元意向性对象…</div>';
    footEl.innerHTML = '';
  }

  function renderSolutionView() {
    const { node, solData: data, ctx } = currentView;
    const label = String((data && data.name) || (node && node.label) || '—');
    syncHeaderCommon(label, node);

    const kindEl = rootEl.querySelector('#mapov-kind');
    const srcEl = rootEl.querySelector('#mapov-source');
    const titleEl = rootEl.querySelector('#mapov-title');
    const bodyEl = rootEl.querySelector('#mapov-body');
    const footEl = rootEl.querySelector('#mapov-foot');

    if (!data || !data.ok) {
      kindEl.textContent = '未登记方案';
      kindEl.className = 'mo-kind-pill is-warn';
      srcEl.textContent = '';
      titleEl.textContent = label;
      bodyEl.innerHTML =
        '<div class="mo-section"><div class="mo-task-summary">未在解决方案目录或 SolutionOverview_KRS 意向性网络中检索到该解决方案。</div></div>';
      footEl.innerHTML =
        '<span class="mo-foot-hint">解决方案概述</span>' +
        '<div class="mo-foot-btns"><button class="ws-btn ws-btn-small" id="mapov-btn-done" type="button">关闭</button></div>';
      footEl.querySelector('#mapov-btn-done').addEventListener('click', close);
      return;
    }

    const roleMeta = SOL_ROLE_META[data.solutionRole] || {
      label: data.solutionRole ? `解决方案 · ${data.solutionRole}` : '解决方案概述',
      cls: 'is-sol',
    };
    kindEl.textContent = `方案概述 · ${roleMeta.label}`;
    kindEl.className = 'mo-kind-pill ' + roleMeta.cls;

    const srcMap = {
      kernel: '实时内核 (solution.overview.get)',
      snapshot: '意向性索引快照',
      catalog: '解决方案目录索引',
      offline: '离线快照',
    };
    srcEl.textContent = srcMap[data.source] || data.source || '';
    titleEl.innerHTML = fmtInlineCode(data.title || label);

    const ownerChip = data.ownerKBId
      ? `<button class="mo-kb-chip mo-kb-btn" type="button" data-open-kb="${esc(data.ownerKBId)}" title="点击前往知识库视图查看 ${esc(data.ownerKBId)}">归属库：<b>${esc(data.ownerKBName || data.ownerKBId)}</b> <code>${esc(data.ownerKBId)}</code></button>`
      : '';
    const ovChip = data.overviewKBId
      ? `<button class="mo-kb-chip is-ov mo-kb-btn" type="button" data-open-kb="${esc(data.overviewKBId)}" title="点击查看解决方案概述知识库 (${esc(data.overviewKBId)})">概述库：<b>${esc(data.overviewKBName || data.overviewKBId)}</b> <code>${esc(data.overviewKBId)}</code></button>`
      : '';

    // Layer-by-layer decomposition steps
    const rawDecomp = String(data.decompositionFlow || '').trim();
    const decompSteps = rawDecomp ? rawDecomp.split(/\s*→\s*(?=第\s*\d+\s*层|…)/).filter(Boolean) : [];
    const decompHtml = decompSteps.length > 1
      ? '<ol class="mo-decomp-list">' +
        decompSteps.map((st) => `<li>${fmtInlineCode(st)}</li>`).join('') +
        '</ol>'
      : `<div class="mo-task-mech">${fmtInlineCode(rawDecomp || '无后置子任务拆分。')}</div>`;

    const nodeDom = node && node.domain ? String(node.domain).trim() : '';
    const nodeRng = node && node.range ? String(node.range).trim() : '';

    // Atomic maps & sub-solutions clickable chips
    const atomicList = String(data.atomicMaps || '').split('|').map((s) => s.trim()).filter(Boolean);
    const subList = String(data.subSolutions || '').split('|').map((s) => s.trim()).filter(Boolean);
    const dbgList = String(data.dbgReplaceStem || '').split('|').map((s) => s.trim()).filter(Boolean);

    let refsHtml = '';
    if (atomicList.length || subList.length || dbgList.length) {
      const atomicChips = atomicList.length
        ? atomicList.map((m) =>
            `<button class="mo-link-chip is-map" type="button" data-nav-map="${esc(m)}" title="点击查看原子映射 ${esc(m)} 的映射概述">${esc(m)}</button>`
          ).join('')
        : '<span class="mo-dim-inline">无（纯子问题委派或空图）</span>';

      const subChips = subList.length
        ? subList.map((s) =>
            `<button class="mo-link-chip is-sol" type="button" data-nav-sol="${esc(s)}" title="点击查看子方案 ${esc(s)} 的解决方案概述">${esc(s)}</button>`
          ).join('')
        : '<span class="mo-dim-inline">无（全程由可执行原子映射闭环）</span>';

      const dbgChips = dbgList.length
        ? '<div class="mo-chip-row">' +
          '<span class="mo-chip-lbl">沙盒替换桩：</span>' +
          '<div class="mo-chip-wrap">' +
          dbgList.map((d) =>
            `<button class="mo-link-chip is-dbg" type="button" data-nav-sol="${esc(d)}" title="点击查看配对方案 ${esc(d)} 的概述">${esc(d)}</button>`
          ).join('') +
          '</div></div>'
        : '';

      refsHtml =
        '<div class="mo-section">' +
        '  <div class="mo-sec-title">子任务算子与子方案联查（点击芯片可递归查看概述）</div>' +
        '  <div class="mo-chip-rows">' +
        '    <div class="mo-chip-row">' +
        `      <span class="mo-chip-lbl">原子映射 (${atomicList.length})：</span>` +
        `      <div class="mo-chip-wrap">${atomicChips}</div>` +
        '    </div>' +
        '    <div class="mo-chip-row">' +
        `      <span class="mo-chip-lbl">派生子方案 (${subList.length})：</span>` +
        `      <div class="mo-chip-wrap">${subChips}</div>` +
        '    </div>' +
             dbgChips +
        '  </div>' +
        '</div>';
    }

    let triadHtml = '';
    if (data.foundInIntentionality && data.solutionEntitySI) {
      triadHtml =
        '<div class="mo-section">' +
        '  <div class="mo-sec-title">意向性网络三元溯源（解决方案 ↔ 方案概述 ↔ 脚本与手册）</div>' +
        '  <div class="mo-triad">' +
        '    <div class="mo-triad-node">' +
        '      <span class="mo-triad-role">解决方案实体</span>' +
        `      <code>SI #${esc(data.solutionEntitySI)}</code>` +
        `      <small>sov:sol:${esc(data.name)}</small>` +
        '    </div>' +
        '    <div class="mo-triad-arrow"><span>关联概述</span><i>──▶</i></div>' +
        '    <div class="mo-triad-node is-highlight">' +
        '      <span class="mo-triad-role">方案概述实体</span>' +
        `      <code>SI #${esc(data.overviewEntitySI)}</code>` +
        `      <small>sov:ov:${esc(data.name)}</small>` +
        '    </div>' +
        '    <div class="mo-triad-arrow"><span>关联脚本手册</span><i>──▶</i></div>' +
        '    <div class="mo-triad-node">' +
        '      <span class="mo-triad-role">脚本与手册实体</span>' +
        `      <code>SI #${esc(data.scriptEntitySI)}</code>` +
        `      <small>${esc(data.lanPath || ('sov:doc:' + data.name))}</small>` +
        '    </div>' +
        '  </div>' +
        '  <div class="mo-triad-sub">' +
        (data.registryInstanceSI ? `<span>注册字典实例：<code>SI #${esc(data.registryInstanceSI)}</code></span>` : '') +
        (data.ownerAnchorSI ? `<span>归属库锚点：<code>SI #${esc(data.ownerAnchorSI)}</code></span>` : '') +
        (data.archiveRootSI ? `<span>归档根对象：<code>SI #${esc(data.archiveRootSI)}</code></span>` : '') +
        (data.overviewKBId ? `<span>所属概述库：<code>${esc(data.overviewKBId)}</code></span>` : '') +
        '  </div>' +
        '</div>';
    }

    const scriptHtml = scriptOpen && (data.lanText || data.piText)
      ? '<div class="mo-manual-drawer" id="mapov-script-drawer">' +
        '  <div class="mo-manual-head">' +
        `    <b>📜 ${esc(data.name)} 问答流图脚本 (.lan) 与参数表 (.pi)</b>` +
        `    <code>${esc(data.lanPath || '')}</code>` +
        '  </div>' +
        '  <div class="mo-script-split">' +
        (data.lanText
          ? '<div class="mo-script-col">' +
            `  <div class="mo-script-lbl">.lan 问答流图（${esc(data.lanPath || (data.name + '.lan'))}）</div>` +
            `  <pre class="mo-code-pre"><code>${esc(data.lanText)}</code></pre>` +
            '</div>'
          : '') +
        (data.piText
          ? '<div class="mo-script-col">' +
            `  <div class="mo-script-lbl">.pi 参数信息表（${esc(data.piPath || (data.name + '.pi'))}）</div>` +
            `  <pre class="mo-code-pre"><code>${esc(data.piText)}</code></pre>` +
            '</div>'
          : '') +
        '  </div>' +
        '</div>'
      : '';

    const manualHtml = manualOpen && data.manualText
      ? '<div class="mo-manual-drawer" id="mapov-manual-drawer">' +
        '  <div class="mo-manual-head">' +
        `    <b>📖 ${esc(data.manualTitle || (data.ownerKBName + ' 意向性对象手册'))}</b>` +
        `    <code>${esc(data.manualPath || '')}</code>` +
        '  </div>' +
        `  <div class="mo-manual-body doc-body">${window.DocView && typeof DocView.render === 'function' ? DocView.render(data.manualText) : '<pre>' + esc(data.manualText) + '</pre>'}</div>` +
        '</div>'
      : '';

    bodyEl.innerHTML =
      '<div class="mo-meta-strip">' +
      '  <div class="mo-searchers">' +
      '    <span class="mo-meta-lbl">登记字典通道：</span>' +
           renderChannelBadges(data.registryChannels, SOL_REGISTRY_META, '未登记至解决方案字典') +
      '  </div>' +
      '  <div class="mo-kbs">' + ownerChip + ovChip + '</div>' +
      '</div>' +

      '<div class="mo-section mo-task-sec">' +
      '  <div class="mo-sec-title">解决什么问题 & 如何拆分子任务（任务概述与分层执行流）</div>' +
      `  <div class="mo-task-summary">${fmtInlineCode(data.taskSummary || '暂无该解决方案的任务概述。')}</div>` +
      '  <div class="mo-subsec-lbl">后置问答流图（图 2）分层拆解链路：</div>' +
         decompHtml +
      '</div>' +

      '<div class="mo-section">' +
      '  <div class="mo-sec-title">在哪些参数元素上操作（前置输入参数契约 → 后置输出收敛契约）</div>' +
      (data.preSignature
        ? `<div class="mo-presig-bar"><span class="mo-meta-lbl">图1 前置匹配签名：</span><code>${esc(data.preSignature)}</code></div>`
        : '') +
      '  <div class="mo-elem-grid">' +
      '    <div class="mo-elem-card is-dom">' +
      '      <div class="mo-elem-head">' +
      '        <span class="mo-elem-role">前置输入参数槽 (Input / .pi)</span>' +
      '        <code class="mo-set-badge">图1 / 源头参数</code>' +
      '      </div>' +
      (nodeDom ? `<div class="mo-bound-slot">当前节点传入实参：<code>${esc(nodeDom)}</code></div>` : '') +
      `      <div class="mo-elem-desc">${fmtInlineCode(data.inputElements || '—')}</div>` +
      '    </div>' +
      '    <div class="mo-elem-card is-rng">' +
      '      <div class="mo-elem-head">' +
      '        <span class="mo-elem-role">后置输出收敛槽 (Output)</span>' +
      '        <code class="mo-set-badge">图2 收敛写回</code>' +
      '      </div>' +
      (nodeRng ? `<div class="mo-bound-slot">当前节点接收槽：<code>${esc(nodeRng)}</code></div>` : '') +
      `      <div class="mo-elem-desc">${fmtInlineCode(data.outputElements || '—')}</div>` +
      '    </div>' +
      '  </div>' +
      '</div>' +

      refsHtml +
      triadHtml +
      scriptHtml +
      manualHtml;

    bodyEl.querySelectorAll('[data-nav-map]').forEach((btn) => {
      btn.addEventListener('click', () => pushHistoryAndNavigate('map', btn.getAttribute('data-nav-map')));
    });
    bodyEl.querySelectorAll('[data-nav-sol]').forEach((btn) => {
      btn.addEventListener('click', () => pushHistoryAndNavigate('solution', btn.getAttribute('data-nav-sol')));
    });
    bodyEl.querySelectorAll('[data-open-kb]').forEach((btn) => {
      btn.addEventListener('click', () => jumpToKnowledgeBase(btn.getAttribute('data-open-kb')));
    });

    const btns = [];
    if (data.lanText || data.piText) {
      btns.push(
        `<button class="ws-btn ws-btn-small ws-btn-accent" id="mapov-btn-script" type="button">` +
        `${scriptOpen ? '▾ 收起 .lan/.pi 脚本' : '📜 查看 .lan/.pi 脚本'}</button>`
      );
    }
    if (data.manualText) {
      btns.push(
        `<button class="ws-btn ws-btn-small" id="mapov-btn-manual" type="button">` +
        `${manualOpen ? '▾ 收起归属库手册' : '📖 阅读归属库手册'}</button>`
      );
    }
    btns.push(
      `<button class="ws-btn ws-btn-small" id="mapov-btn-sol" type="button" title="在解决方案视图中打开 ${esc(data.name)} 的源码与流图">` +
      `⚡ 在方案视图打开 (${esc(data.name)})</button>`
    );
    if (data.overviewKBId) {
      btns.push(
        `<button class="ws-btn ws-btn-small" id="mapov-btn-ovkb" type="button" title="前往知识库视图查看 ${esc(data.overviewKBId)}">` +
        `概述知识库 (${esc(data.overviewKBId)})</button>`
      );
    }
    btns.push('<button class="ws-btn ws-btn-small" id="mapov-btn-done" type="button">关闭</button>');

    footEl.innerHTML =
      `<span class="mo-foot-hint">${ctx && ctx.solutionStem ? `上下文方案：${esc(ctx.solutionStem)}` : '点击流图节点上的「概述」按钮可随时检视方案或映射概述'}</span>` +
      `<div class="mo-foot-btns">${btns.join('')}</div>`;

    const btnScr = footEl.querySelector('#mapov-btn-script');
    if (btnScr) {
      btnScr.addEventListener('click', () => {
        scriptOpen = !scriptOpen;
        renderSolutionView();
        if (scriptOpen) {
          const dr = rootEl.querySelector('#mapov-script-drawer');
          const bdy = rootEl.querySelector('#mapov-body');
          if (dr && bdy) bdy.scrollTop = Math.max(0, dr.offsetTop - bdy.offsetTop - 8);
        }
      });
    }
    const btnMan = footEl.querySelector('#mapov-btn-manual');
    if (btnMan) {
      btnMan.addEventListener('click', () => {
        manualOpen = !manualOpen;
        renderSolutionView();
        if (manualOpen) {
          const dr = rootEl.querySelector('#mapov-manual-drawer');
          const bdy = rootEl.querySelector('#mapov-body');
          if (dr && bdy) bdy.scrollTop = Math.max(0, dr.offsetTop - bdy.offsetTop - 8);
        }
      });
    }
    const btnSol = footEl.querySelector('#mapov-btn-sol');
    if (btnSol) btnSol.addEventListener('click', () => jumpToSolutionByStem(data.name));
    const btnOv = footEl.querySelector('#mapov-btn-ovkb');
    if (btnOv) btnOv.addEventListener('click', () => jumpToKnowledgeBase(data.overviewKBId));
    const btnDone = footEl.querySelector('#mapov-btn-done');
    if (btnDone) btnDone.addEventListener('click', close);
  }

  function renderMapView() {
    const { node, mapData: data, ctx } = currentView;
    const label = String((node && node.label) || (data && data.name) || '—');
    syncHeaderCommon(label, node);

    const kindEl = rootEl.querySelector('#mapov-kind');
    const srcEl = rootEl.querySelector('#mapov-source');
    const titleEl = rootEl.querySelector('#mapov-title');
    const bodyEl = rootEl.querySelector('#mapov-body');
    const footEl = rootEl.querySelector('#mapov-foot');

    const isReg = !!(data && data.isRegisteredMap);
    const isSol = !!(data && (data.kind === 'inspired-solution' || data.solution));
    if (isReg) {
      kindEl.textContent = '映射概述 · 内核在册映射';
      kindEl.className = 'mo-kind-pill is-map';
    } else if (isSol) {
      kindEl.textContent = '启发子问题 · 方案';
      kindEl.className = 'mo-kind-pill is-sol';
    } else {
      kindEl.textContent = '未登记标识符';
      kindEl.className = 'mo-kind-pill is-warn';
    }

    const srcMap = {
      kernel: '实时内核 (map.overview.get)',
      snapshot: '意向性索引快照',
      solution: '解决方案自举索引',
      offline: '离线快照',
    };
    srcEl.textContent = (data && srcMap[data.source]) || (data && data.source) || '';
    titleEl.innerHTML = fmtInlineCode((data && data.title) || label);

    const nodeDom = node && node.domain ? String(node.domain).trim() : '';
    const nodeRng = node && node.range ? String(node.range).trim() : '';

    const provChip = data && data.providerKBId
      ? `<button class="mo-kb-chip mo-kb-btn" type="button" data-open-kb="${esc(data.providerKBId)}" title="点击查看提供该映射的知识库 ${esc(data.providerKBId)}">供给库：<b>${esc(data.providerKBName || data.providerKBId)}</b> <code>${esc(data.providerKBId)}</code></button>`
      : '';
    const ovChip = data && data.overviewKBId
      ? `<button class="mo-kb-chip is-ov mo-kb-btn" type="button" data-open-kb="${esc(data.overviewKBId)}" title="承载该映射『映射—概述—手册』意向性三元组的专属知识库">专属概述库：<b>${esc(data.overviewKBName || data.overviewKBId)}</b> <code>${esc(data.overviewKBId)}</code></button>`
      : '';

    let triadHtml = '';
    if (data && data.foundInIntentionality && data.mapEntitySI) {
      triadHtml =
        '<div class="mo-section">' +
        '  <div class="mo-sec-title">意向性网络三元溯源（映射 ↔ 概述 ↔ 文档手册）</div>' +
        '  <div class="mo-triad">' +
        '    <div class="mo-triad-node">' +
        '      <span class="mo-triad-role">映射实体</span>' +
        `      <code>SI #${esc(data.mapEntitySI)}</code>` +
        `      <small>mov:map:${esc(data.name)}</small>` +
        '    </div>' +
        '    <div class="mo-triad-arrow"><span>关联概述</span><i>──▶</i></div>' +
        '    <div class="mo-triad-node is-highlight">' +
        '      <span class="mo-triad-role">概述实体</span>' +
        `      <code>SI #${esc(data.overviewEntitySI)}</code>` +
        `      <small>mov:ov:${esc(data.name)}</small>` +
        '    </div>' +
        '    <div class="mo-triad-arrow"><span>关联手册</span><i>──▶</i></div>' +
        '    <div class="mo-triad-node">' +
        '      <span class="mo-triad-role">文档手册实体</span>' +
        `      <code>SI #${esc(data.manualEntitySI)}</code>` +
        `      <small>${esc(data.manualPath ? 'Doc/MD/' + data.manualPath : ('mov:doc:' + data.name))}</small>` +
        '    </div>' +
        '  </div>' +
        '  <div class="mo-triad-sub">' +
        (data.searcherInstanceSI ? `<span>检索器实例对象：<code>SI #${esc(data.searcherInstanceSI)}</code></span>` : '') +
        (data.providerAnchorSI ? `<span>供给库锚点对象：<code>SI #${esc(data.providerAnchorSI)}</code></span>` : '') +
        (data.overviewKBId ? `<span>所属概述库：<code>${esc(data.overviewKBId)}</code></span>` : '') +
        '  </div>' +
        '</div>';
    }

    const lanTpl = data && data.lanTemplate
      ? '<details class="mo-tpl-details">' +
        '  <summary>查看 .lan 四段节点调用模板</summary>' +
        `  <pre class="mo-code-pre"><code>${esc(data.lanTemplate)}</code></pre>` +
        '</details>'
      : '';

    const manualHtml = manualOpen && data && data.manualText
      ? '<div class="mo-manual-drawer" id="mapov-manual-drawer">' +
        '  <div class="mo-manual-head">' +
        `    <b>📖 ${esc(data.manualTitle || (data.name + ' 文档手册'))}</b>` +
        `    <code>${esc(data.manualPath ? 'Doc/MD/' + data.manualPath : (data.kbManualPath || ''))}</code>` +
        '  </div>' +
        `  <div class="mo-manual-body doc-body">${window.DocView && typeof DocView.render === 'function' ? DocView.render(data.manualText) : '<pre>' + esc(data.manualText) + '</pre>'}</div>` +
        '</div>'
      : '';

    bodyEl.innerHTML =
      '<div class="mo-meta-strip">' +
      '  <div class="mo-searchers">' +
      '    <span class="mo-meta-lbl">登记检索器：</span>' +
           renderChannelBadges(data && data.searcherChannels, SEARCHER_META, '未登记至内核映射检索器') +
      '  </div>' +
      '  <div class="mo-kbs">' + provChip + ovChip + '</div>' +
      '</div>' +

      '<div class="mo-section mo-task-sec">' +
      '  <div class="mo-sec-title">做什么任务（执行任务概述与机制）</div>' +
      `  <div class="mo-task-summary">${fmtInlineCode((data && data.taskSummary) || '暂无该标识符的任务概述信息。')}</div>` +
      (data && data.taskMechanism ? `<div class="mo-task-mech">${fmtInlineCode(data.taskMechanism)}</div>` : '') +
      '</div>' +

      '<div class="mo-section">' +
      '  <div class="mo-sec-title">在哪些元素上操作（定义域输入元素 → 值域输出元素）</div>' +
      '  <div class="mo-elem-grid">' +
      '    <div class="mo-elem-card is-dom">' +
      '      <div class="mo-elem-head">' +
      '        <span class="mo-elem-role">定义域输入 (Domain)</span>' +
      `        <code class="mo-set-badge">${esc((data && data.domainSet) || '—')}</code>` +
      '      </div>' +
      (nodeDom ? `<div class="mo-bound-slot">当前节点输入槽：<code>${esc(nodeDom)}</code></div>` : '') +
      `      <div class="mo-elem-desc">${fmtInlineCode((data && data.domainElements) || '—')}</div>` +
      '    </div>' +
      '    <div class="mo-elem-card is-rng">' +
      '      <div class="mo-elem-head">' +
      '        <span class="mo-elem-role">值域输出 (Range)</span>' +
      `        <code class="mo-set-badge">${esc((data && data.rangeSet) || '—')}</code>` +
      '      </div>' +
      (nodeRng ? `<div class="mo-bound-slot">当前节点输出槽：<code>${esc(nodeRng)}</code></div>` : '') +
      `      <div class="mo-elem-desc">${fmtInlineCode((data && data.rangeElements) || '—')}</div>` +
      '    </div>' +
      '  </div>' +
      '</div>' +

      triadHtml +
      lanTpl +
      manualHtml;

    bodyEl.querySelectorAll('[data-open-kb]').forEach((btn) => {
      btn.addEventListener('click', () => jumpToKnowledgeBase(btn.getAttribute('data-open-kb')));
    });

    const btns = [];
    if (data && data.manualText) {
      btns.push(
        `<button class="ws-btn ws-btn-small ws-btn-accent" id="mapov-btn-manual" type="button">` +
        `${manualOpen ? '▾ 收起文档手册全文' : '📖 阅读文档手册全文'}</button>`
      );
    }
    if (data && data.overviewKBId) {
      btns.push(
        `<button class="ws-btn ws-btn-small" id="mapov-btn-ovkb" type="button" title="前往知识库视图查看 ${esc(data.overviewKBId)}">` +
        `查看专属概述库 (${esc(data.overviewKBId)})</button>`
      );
    }
    if ((currentView && currentView.solData && currentView.solData.ok) || (data && data.solution)) {
      const targetStem = (currentView.solData && currentView.solData.name) || (data.solution && data.solution.stem) || label;
      btns.push(
        `<button class="ws-btn ws-btn-small" id="mapov-btn-sol" type="button" title="切换查看同名解决方案 ${esc(targetStem)} 的概述">` +
        `🧩 查看方案概述 (${esc(targetStem)})</button>`
      );
    }
    btns.push('<button class="ws-btn ws-btn-small" id="mapov-btn-done" type="button">关闭</button>');
    footEl.innerHTML =
      `<span class="mo-foot-hint">${ctx && ctx.solutionStem ? `来源方案：${esc(ctx.solutionStem)}` : '点击任意问答流图节点的「概述」按钮均可检视概述'}</span>` +
      `<div class="mo-foot-btns">${btns.join('')}</div>`;

    const btnMan = footEl.querySelector('#mapov-btn-manual');
    if (btnMan) {
      btnMan.addEventListener('click', () => {
        manualOpen = !manualOpen;
        renderMapView();
        if (manualOpen) {
          const dr = rootEl.querySelector('#mapov-manual-drawer');
          const bdy = rootEl.querySelector('#mapov-body');
          if (dr && bdy) bdy.scrollTop = Math.max(0, dr.offsetTop - bdy.offsetTop - 8);
        }
      });
    }
    const btnOv = footEl.querySelector('#mapov-btn-ovkb');
    if (btnOv) btnOv.addEventListener('click', () => jumpToKnowledgeBase(data.overviewKBId));
    const btnSol = footEl.querySelector('#mapov-btn-sol');
    if (btnSol) {
      btnSol.addEventListener('click', () => {
        if (currentView && currentView.solData && currentView.solData.ok) {
          currentView.mode = 'solution';
          manualOpen = false;
          renderActiveView();
        } else {
          const targetStem = (data && data.solution && data.solution.stem) || label;
          pushHistoryAndNavigate('solution', targetStem);
        }
      });
    }
    const btnDone = footEl.querySelector('#mapov-btn-done');
    if (btnDone) btnDone.addEventListener('click', close);
  }

  function renderActiveView() {
    if (!currentView) return;
    if (currentView.mode === 'solution') renderSolutionView();
    else renderMapView();
  }

  async function openSolutionInternal(stem, ctx, keepHistory) {
    const clean = String(stem || '').trim().replace(/\.(lan|pi)$/i, '');
    if (!clean || clean === '—') return;
    ensureRoot();
    if (!keepHistory) {
      navHistory = [];
      resetCardPosition();
    }
    manualOpen = false;
    scriptOpen = false;
    rootEl.hidden = false;
    renderLoading(clean, null, '正在检索解决方案概述意向性网络（SolutionOverview_KRS）…');

    try {
      const solData = await fetchSolutionOverview(clean);
      let mapData = null;
      if (solData && solData.hasSameNameMap) {
        try { mapData = await fetchMapOverview(solData.name || clean); } catch { }
      }
      currentView = {
        mode: 'solution',
        node: null,
        mapData,
        solData: solData || { ok: false, name: clean },
        ctx: ctx || null,
      };
      renderActiveView();
    } catch (err) {
      currentView = {
        mode: 'solution',
        node: null,
        mapData: null,
        solData: {
          ok: false,
          name: clean,
          taskSummary: '读取解决方案概述失败：' + (err && err.message ? err.message : String(err)),
        },
        ctx: ctx || null,
      };
      renderActiveView();
    }
  }

  async function openMapInternal(mapName, ctx, keepHistory) {
    const clean = String(mapName || '').trim();
    if (!clean || clean === '—') return;
    ensureRoot();
    if (!keepHistory) {
      navHistory = [];
      resetCardPosition();
    }
    manualOpen = false;
    scriptOpen = false;
    rootEl.hidden = false;
    renderLoading(clean, null, '正在检索内核映射检索器与映射概述意向性网络…');

    try {
      const mapData = await fetchMapOverview(clean);
      let solData = null;
      if (mapData && (mapData.hasSolutionOverview || !mapData.isRegisteredMap)) {
        try { solData = await fetchSolutionOverview(mapData.solutionStem || clean); } catch { }
      }
      currentView = {
        mode: (mapData && mapData.isRegisteredMap) ? 'map' : (solData && solData.ok ? 'solution' : 'map'),
        node: null,
        mapData,
        solData,
        ctx: ctx || null,
      };
      renderActiveView();
    } catch (err) {
      currentView = {
        mode: 'map',
        node: null,
        mapData: {
          name: clean,
          kind: 'unknown',
          isRegisteredMap: false,
          title: clean,
          taskSummary: '读取映射概述失败：' + (err && err.message ? err.message : String(err)),
        },
        solData: null,
        ctx: ctx || null,
      };
      renderActiveView();
    }
  }

  async function showForSolution(stem, ev, ctx) {
    return openSolutionInternal(stem, ctx, false);
  }

  async function showForMap(mapName, ev, ctx) {
    return openMapInternal(mapName, ctx, false);
  }

  async function showForNode(node, ev, ctx) {
    if (!node || (!node.label && !node.overviewTarget)) return;
    const label = String(node.overviewTarget || node.label).trim();
    if (!label || label === '—') return;
    ensureRoot();
    navHistory = [];
    manualOpen = false;
    scriptOpen = false;
    resetCardPosition();
    rootEl.hidden = false;
    renderLoading(label, node, '正在检索节点关联的解决方案概述与映射概述网络…');

    try {
      const mapData = await fetchMapOverview(label);
      let solData = null;
      const shouldTrySol = !mapData || !mapData.isRegisteredMap || mapData.hasSolutionOverview ||
        node.graph === 0 || String(node.state || '').toLowerCase() === 'untractable';
      if (shouldTrySol) {
        try {
          solData = await fetchSolutionOverview((mapData && mapData.solutionStem) || label);
        } catch { }
      }

      const isRegMap = !!(mapData && mapData.isRegisteredMap);
      const hasSol = !!(solData && solData.ok);
      let mode = 'map';
      if (hasSol && !isRegMap) {
        mode = 'solution';
      } else if (hasSol && isRegMap) {
        // 图1前置待替换问题节点或 Untractable 启发节点优先展示解决方案概述，同时顶部显示一键切换标签
        const stLow = String(node.state || '').toLowerCase();
        mode = (node.graph === 0 || stLow === 'untractable' || stLow === 'pending') ? 'solution' : 'map';
      }

      currentView = {
        mode,
        node,
        mapData: mapData || {
          name: label,
          kind: 'unknown',
          isRegisteredMap: false,
          title: label,
          taskSummary: '未在内核四类映射检索器或解决方案目录中检索到该标识符。',
        },
        solData,
        ctx: ctx || null,
      };
      renderActiveView();
    } catch (err) {
      currentView = {
        mode: 'map',
        node,
        mapData: {
          name: label,
          kind: 'unknown',
          isRegisteredMap: false,
          title: label,
          taskSummary: '读取概述信息失败：' + (err && err.message ? err.message : String(err)),
        },
        solData: null,
        ctx: ctx || null,
      };
      renderActiveView();
    }
  }

  window.MapOverviewUI = {
    showForNode,
    showForSolution,
    showForMap,
    close,
    clearCache() {
      mapCache.clear();
      solCache.clear();
    },
  };
})();
