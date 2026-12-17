/**
 * 问答流图节点点击 → 映射概述浮层检视器（MapOverviewUI）
 *
 * 职责：
 *   在前端任意以图样式展示的问答流图（解决方案流图、全部解决方案全景视图框内流图、
 *   内核快照实时问答流图、IDE 工作台问答流图、flow-preview 插件流图、脚本语言调试流图、
 *   系统调试父子替换流图）中，点击任意节点即刻弹出该节点所使用映射的概述信息：
 *     1. 在哪些元素上操作：定义域输入元素（DomainSet & 逐槽结构 + 当前节点绑定输入槽）
 *        → 值域输出元素（RangeSet & 输出结构 + 当前节点绑定输出槽）；
 *     2. 执行什么任务：核心任务概述 + 运行机制/所有权约定；
 *     3. 内核映射检索器归属：KRSPollingDrivenZero_MapSearcher / KRSPDZ_PMapSet /
 *        KRSPDZ_UMapSet (UniversalMapSearcher) / ESM_Lib_Manage / 自举方案字典；
 *     4. 意向性网络三元溯源：映射实体 SI ──[关联概述]──▶ 概述实体 SI ──[关联手册]──▶ 手册实体 SI
 *        及供给知识库 ↔ 专属映射概述知识库（*_MapOverview_KRS）；
 *     5. 一键内联展开阅读完整 Markdown 文档手册，或跳转至专属概述知识库 / 子方案源码。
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

  const cache = new Map();
  let rootEl = null;
  let cardEl = null;
  let currentData = null;
  let currentCtx = null;
  let manualOpen = false;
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
      '      <span class="mo-kind-pill" id="mapov-kind">映射概述</span>' +
      '      <code class="mo-map-name" id="mapov-name">—</code>' +
      '      <span class="mo-node-state" id="mapov-state" hidden></span>' +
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
  }

  function resetCardPosition() {
    if (!cardEl) return;
    cardEl.style.position = '';
    cardEl.style.left = '';
    cardEl.style.top = '';
    cardEl.style.margin = '';
  }

  async function fetchOverview(mapName) {
    if (cache.has(mapName)) return cache.get(mapName);
    const q = '/maps/overview?name=' + encodeURIComponent(mapName) + '&includeManual=1';
    let data = null;
    if (typeof DataSource !== 'undefined' && DataSource && typeof DataSource.get === 'function') {
      data = await DataSource.get(q);
    } else {
      const r = await fetch('/api/v1' + q);
      const j = await r.json();
      if (!j || !j.ok) throw new Error((j && j.error) || '获取映射概述失败');
      data = j.data;
    }
    if (data && (data.isRegisteredMap || data.kind === 'inspired-solution')) {
      cache.set(mapName, data);
    }
    return data;
  }

  function renderSearcherBadges(channelsStr) {
    const parts = String(channelsStr || '').split('|').map((s) => s.trim()).filter(Boolean);
    if (!parts.length) {
      return '<span class="mo-badge mo-srch-none">未登记至内核映射检索器</span>';
    }
    return parts.map((ch) => {
      const m = SEARCHER_META[ch] || { short: ch, full: ch, cls: 'mo-srch-esm' };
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
    close();
    if (currentCtx && typeof currentCtx.onJumpSolution === 'function') {
      currentCtx.onJumpSolution(stem);
      return;
    }
    window.dispatchEvent(new CustomEvent('qa-open-solution', { detail: { stem } }));
  }

  function renderCardContent(node, data, ctx) {
    ensureRoot();
    const nameEl = rootEl.querySelector('#mapov-name');
    const kindEl = rootEl.querySelector('#mapov-kind');
    const stateEl = rootEl.querySelector('#mapov-state');
    const srcEl = rootEl.querySelector('#mapov-source');
    const titleEl = rootEl.querySelector('#mapov-title');
    const bodyEl = rootEl.querySelector('#mapov-body');
    const footEl = rootEl.querySelector('#mapov-foot');

    const label = String((node && node.label) || (data && data.name) || '—');
    nameEl.textContent = label;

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
      extraNodeTags.push(node.graph === 0 ? '图1·前置待移除' : `图${node.graph + 1}·后置子任务`);
    }
    if (extraNodeTags.length) {
      stateEl.textContent = extraNodeTags.join(' · ');
      stateEl.hidden = false;
    } else {
      stateEl.hidden = true;
    }

    if (!data) {
      kindEl.textContent = '加载中';
      kindEl.className = 'mo-kind-pill';
      srcEl.textContent = '';
      titleEl.textContent = '正在检索内核映射检索器与映射概述意向性网络…';
      bodyEl.innerHTML = '<div class="mo-loading">正在读取映射概述与三元意向性对象…</div>';
      footEl.innerHTML = '';
      return;
    }

    const isReg = !!data.isRegisteredMap;
    const isSol = data.kind === 'inspired-solution' || !!data.solution;
    if (isReg) {
      kindEl.textContent = '内核在册映射';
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
    srcEl.textContent = srcMap[data.source] || data.source || '';
    titleEl.innerHTML = fmtInlineCode(data.title || label);

    const nodeDom = node && node.domain ? String(node.domain).trim() : '';
    const nodeRng = node && node.range ? String(node.range).trim() : '';

    const provChip = data.providerKBId
      ? `<span class="mo-kb-chip" title="提供该映射/方案的知识库">供给库：<b>${esc(data.providerKBName || data.providerKBId)}</b> <code>${esc(data.providerKBId)}</code></span>`
      : '';
    const ovChip = data.overviewKBId
      ? `<span class="mo-kb-chip is-ov" title="承载该映射『映射—概述—手册』意向性三元组的专属知识库">专属概述库：<b>${esc(data.overviewKBName || data.overviewKBId)}</b> <code>${esc(data.overviewKBId)}</code></span>`
      : '';

    let triadHtml = '';
    if (data.foundInIntentionality && data.mapEntitySI) {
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

    let solHtml = '';
    if (data.solution) {
      const s = data.solution;
      const childPreview = (s.childMaps || []).slice(0, 10).map((m) => `<code>${esc(m)}</code>`).join(' → ');
      solHtml =
        '<div class="mo-section mo-sol-box">' +
        `  <div class="mo-sec-title">关联解决方案子图替换信息（${esc(s.stem)}.lan）</div>` +
        '  <div class="mo-sol-meta">' +
        `    <div><b>归属知识库：</b>${esc(s.ownerKBName || s.ownerKBId || 'KRS_Solution')} ${s.ownerKBId ? `<code>${esc(s.ownerKBId)}</code>` : ''}</div>` +
        `    <div><b>后置拆分（${esc(s.childNodeCount || 0)} 节点）：</b>${childPreview || '—'}</div>` +
        (s.dbgReplaceStem ? `<div><b>专属调试替换桩：</b><code>${esc(s.dbgReplaceStem)}</code>（${esc(s.dbgReplaceOwner || '调试知识库')}）</div>` : '') +
        '  </div>' +
        '</div>';
    }

    const lanTpl = data.lanTemplate
      ? '<details class="mo-tpl-details">' +
        '  <summary>查看 .lan 四段节点调用模板</summary>' +
        `  <pre class="mo-code-pre"><code>${esc(data.lanTemplate)}</code></pre>` +
        '</details>'
      : '';

    const manualHtml = manualOpen && data.manualText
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
           renderSearcherBadges(data.searcherChannels) +
      '  </div>' +
      '  <div class="mo-kbs">' + provChip + ovChip + '</div>' +
      '</div>' +

      '<div class="mo-section mo-task-sec">' +
      '  <div class="mo-sec-title">做什么任务（执行任务概述与机制）</div>' +
      `  <div class="mo-task-summary">${fmtInlineCode(data.taskSummary || '暂无该标识符的任务概述信息。')}</div>` +
      (data.taskMechanism ? `<div class="mo-task-mech">${fmtInlineCode(data.taskMechanism)}</div>` : '') +
      '</div>' +

      '<div class="mo-section">' +
      '  <div class="mo-sec-title">在哪些元素上操作（定义域输入元素 → 值域输出元素）</div>' +
      '  <div class="mo-elem-grid">' +
      '    <div class="mo-elem-card is-dom">' +
      '      <div class="mo-elem-head">' +
      '        <span class="mo-elem-role">定义域输入 (Domain)</span>' +
      `        <code class="mo-set-badge">${esc(data.domainSet || '—')}</code>` +
      '      </div>' +
      (nodeDom ? `<div class="mo-bound-slot">当前节点输入槽：<code>${esc(nodeDom)}</code></div>` : '') +
      `      <div class="mo-elem-desc">${fmtInlineCode(data.domainElements || '—')}</div>` +
      '    </div>' +
      '    <div class="mo-elem-card is-rng">' +
      '      <div class="mo-elem-head">' +
      '        <span class="mo-elem-role">值域输出 (Range)</span>' +
      `        <code class="mo-set-badge">${esc(data.rangeSet || '—')}</code>` +
      '      </div>' +
      (nodeRng ? `<div class="mo-bound-slot">当前节点输出槽：<code>${esc(nodeRng)}</code></div>` : '') +
      `      <div class="mo-elem-desc">${fmtInlineCode(data.rangeElements || '—')}</div>` +
      '    </div>' +
      '  </div>' +
      '</div>' +

      triadHtml +
      solHtml +
      lanTpl +
      manualHtml;

    const btns = [];
    if (data.manualText) {
      btns.push(
        `<button class="ws-btn ws-btn-small ws-btn-accent" id="mapov-btn-manual" type="button">` +
        `${manualOpen ? '▾ 收起文档手册全文' : '📖 阅读文档手册全文'}</button>`
      );
    }
    if (data.overviewKBId) {
      btns.push(
        `<button class="ws-btn ws-btn-small" id="mapov-btn-ovkb" type="button" title="前往知识库视图查看 ${esc(data.overviewKBId)}">` +
        `查看专属概述库 (${esc(data.overviewKBId)})</button>`
      );
    }
    if (data.solution || (ctx && typeof ctx.onJumpSolution === 'function' && ctx.hasMatchingSolution)) {
      const targetStem = (data.solution && data.solution.stem) || label;
      btns.push(
        `<button class="ws-btn ws-btn-small" id="mapov-btn-sol" type="button" title="打开解决方案 ${esc(targetStem)}.lan 的源码与问答流图">` +
        `⚡ 打开子方案源码与流图 (${esc(targetStem)})</button>`
      );
    }
    btns.push('<button class="ws-btn ws-btn-small" id="mapov-btn-done" type="button">关闭</button>');
    footEl.innerHTML =
      `<span class="mo-foot-hint">${ctx && ctx.solutionStem ? `来源方案：${esc(ctx.solutionStem)}` : '点击任意问答流图节点均可检视映射概述'}</span>` +
      `<div class="mo-foot-btns">${btns.join('')}</div>`;

    const btnMan = footEl.querySelector('#mapov-btn-manual');
    if (btnMan) {
      btnMan.addEventListener('click', () => {
        manualOpen = !manualOpen;
        renderCardContent(node, currentData, currentCtx);
        if (manualOpen) {
          const dr = rootEl.querySelector('#mapov-manual-drawer');
          const bdy = rootEl.querySelector('#mapov-body');
          if (dr && bdy) {
            bdy.scrollTop = Math.max(0, dr.offsetTop - bdy.offsetTop - 8);
          }
        }
      });
    }
    const btnOv = footEl.querySelector('#mapov-btn-ovkb');
    if (btnOv) {
      btnOv.addEventListener('click', () => jumpToKnowledgeBase(data.overviewKBId));
    }
    const btnSol = footEl.querySelector('#mapov-btn-sol');
    if (btnSol) {
      const targetStem = (data.solution && data.solution.stem) || label;
      btnSol.addEventListener('click', () => jumpToSolutionByStem(targetStem));
    }
    const btnDone = footEl.querySelector('#mapov-btn-done');
    if (btnDone) btnDone.addEventListener('click', close);
  }

  async function showForNode(node, ev, ctx) {
    if (!node || !node.label) return;
    const label = String(node.label).trim();
    if (!label || label === '—') return;
    ensureRoot();
    manualOpen = false;
    currentCtx = ctx || null;
    currentData = null;
    resetCardPosition();
    rootEl.hidden = false;
    renderCardContent(node, null, currentCtx);

    try {
      const data = await fetchOverview(label);
      currentData = data || {
        name: label,
        kind: 'unknown',
        isRegisteredMap: false,
        title: label,
        taskSummary: '未在内核四类映射检索器或解决方案目录中检索到该标识符。',
      };
      renderCardContent(node, currentData, currentCtx);
    } catch (err) {
      currentData = {
        name: label,
        kind: 'unknown',
        isRegisteredMap: false,
        title: label,
        taskSummary: '读取映射概述失败：' + (err && err.message ? err.message : String(err)),
      };
      renderCardContent(node, currentData, currentCtx);
    }
  }

  window.MapOverviewUI = {
    showForNode,
    close,
    clearCache() { cache.clear(); },
  };
})();
