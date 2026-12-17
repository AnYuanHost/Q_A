/**
 * 工作区外壳（Workbench）—— 工业风 IDE 骨架
 *
 * 结构：活动栏（activity）→ 侧边栏（该活动的面板）→ 标签页 + 编辑器 → 底部面板（问题/输出）。
 * 插件/内置面板通过 `Workbench.register({ id, label, icon, panels:[{title, render(el)}] })` 注册。
 * 可扩展：新增一个活动 = 一次 register；新增一个编辑标签页 = 在 HTML 里加 `.ide-editor[data-tab]`。
 */
(function () {
  'use strict';

  const activities = [];
  const rendered = new Map(); // activityId -> { nodes: [] }（缓存面板 DOM，避免切换时重复请求）
  let activeId = null;
  let curScope = 'kbase'; // 当前编辑区语境：kbase|script——共享按钮恒显，独有按钮按语境过滤

  const $ = (s, r = document) => r.querySelector(s);
  const $$ = (s, r = document) => [...r.querySelectorAll(s)];

  function register(activity) {
    if (!activity || !activity.id) return;
    if (!activities.some((a) => a.id === activity.id)) activities.push(activity);
    if (activeId === null) activeId = activity.id;
    if ($('#ide-activity')) render();
  }

  function render() {
    const bar = $('#ide-activity');
    if (!bar) return;

    // 共享（scope 未标/shared）恒显在上；独有（scope==curScope）经分隔线显示在下
    const shared = activities.filter((a) => !a.scope || a.scope === 'shared');
    const own = activities.filter((a) => a.scope === curScope);
    if (![...shared, ...own].some((a) => a.id === activeId)) activeId = (shared[0] || own[0] || {}).id;
    const btn = (a) =>
      `<button class="ide-act${a.id === activeId ? ' is-active' : ''}" data-act="${a.id}" title="${a.label}" aria-label="${a.label}">${a.icon || '•'}</button>`;
    bar.innerHTML = shared.map(btn).join('') +
      (own.length ? '<div class="ide-act-sep"></div>' + own.map(btn).join('') : '');
    $$('[data-act]', bar).forEach((b) => b.addEventListener('click', () => show(b.dataset.act)));

    const act = [...shared, ...own].find((a) => a.id === activeId);
    const titleBox = $('#ide-side-title');
    const body = $('#ide-side-body');
    if (!act) {
      if (titleBox) titleBox.textContent = '';
      body.innerHTML = '';
      return;
    }

    const buildTitleBar = () => {
      if (!titleBox) return;
      const multi = (act.panels || []).length > 1;
      titleBox.innerHTML =
        `<span>${act.label}</span>` +
        `<span class="ide-side-title-ops">` +
          (multi ? `<button class="qa-fold-btn" type="button" data-ide-act="foldall" style="padding:1px 6px;font-size:10px" title="折叠或展开当前侧栏全部子面板">收合</button>` : '') +
          `<button class="qa-fold-btn qa-fold-icon" type="button" data-ide-act="collapse" style="width:20px;height:18px;font-size:11px" title="收起工作区侧边栏">«</button>` +
        `</span>`;
      const colBtn = titleBox.querySelector('[data-ide-act="collapse"]');
      if (colBtn) {
        colBtn.addEventListener('click', () => {
          const side = document.querySelector('.ide-columns .ide-side');
          if (side) side.classList.add('collapsed');
          window.dispatchEvent(new Event('resize'));
        });
      }
      const faBtn = titleBox.querySelector('[data-ide-act="foldall"]');
      if (faBtn) {
        faBtn.addEventListener('click', () => {
          const blocks = $$('.ide-block', body);
          if (!blocks.length) return;
          const allFolded = blocks.every((b) => b.classList.contains('is-collapsed'));
          blocks.forEach((b) => {
            b.classList.toggle('is-collapsed', !allFolded);
            const k = b.dataset.foldKey;
            if (k && window.QAFold) window.QAFold.set(k, !allFolded);
          });
        });
      }
    };
    buildTitleBar();

    // 命中缓存：直接复用已渲染的 DOM，避免每次切换活动都重新调用插件
    const cached = rendered.get(activeId);
    if (cached) {
      body.replaceChildren(...cached.nodes);
      return;
    }

    body.innerHTML = '';
    const nodes = [];
    const panelList = act.panels || [];
    panelList.forEach((p, idx) => {
      const foldKey = `ide.block.${act.id}.${idx}`;
      const defFolded = panelList.length > 3 && idx >= 2;
      const initFolded = window.QAFold ? window.QAFold.get(foldKey, defFolded) : defFolded;
      const block = document.createElement('div');
      block.className = 'ide-block' + (initFolded ? ' is-collapsed' : '');
      block.dataset.foldKey = foldKey;
      const head = document.createElement('div');
      head.className = 'ide-block-head';
      head.title = '点击折叠或展开此工具面板';
      const titleSpan = document.createElement('span');
      titleSpan.textContent = p.title;
      const caret = document.createElement('i');
      caret.className = 'ide-block-caret';
      caret.textContent = '▸';
      head.append(titleSpan, caret);
      head.addEventListener('click', () => {
        const next = block.classList.toggle('is-collapsed');
        if (window.QAFold) window.QAFold.set(foldKey, next);
      });
      const content = document.createElement('div');
      content.className = 'ide-block-body';
      block.append(head, content);
      body.appendChild(block);
      nodes.push(block);
      try {
        const r = p.render(content);
        if (r && typeof r.catch === 'function') r.catch((e) => { content.textContent = '面板错误：' + e.message; });
      } catch (e) { content.textContent = '面板错误：' + e.message; }
    });
    rendered.set(activeId, { nodes });
  }

  /** 清除面板缓存（插件/数据变化后可强制重渲染） */
  function invalidate(id) {
    if (id) rendered.delete(id); else rendered.clear();
  }

  function show(id) {
    const side = document.querySelector('.ide-columns .ide-side');
    if (id === activeId && side) {
      // 已激活再点——缩回/展开侧边栏
      side.classList.toggle('collapsed');
      if (!side.classList.contains('collapsed')) render();
      else { $$('.ide-act').forEach((b) => b.classList.toggle('is-active', b.dataset.act === id)); }
      window.dispatchEvent(new Event('resize'));
      return;
    }
    activeId = id;
    if (side) side.classList.remove('collapsed');
    render();
    window.dispatchEvent(new Event('resize'));
  }

  /* ---------- 标签页 ---------- */

  function initTabs() {
    const tabs = $('#ide-tabs');
    const eds = $$('#ide-editors .ide-editor');
    if (!tabs) return;
    tabs.innerHTML = eds.map((e) =>
      `<button class="ide-tab${e.classList.contains('is-active') ? ' is-active' : ''}" data-tab="${e.dataset.tab}">${e.dataset.title || e.dataset.tab}</button>`
    ).join('');
    $$('[data-tab]', tabs).forEach((b) => b.addEventListener('click', () => {
      selectTab(b.dataset.tab);
      b.blur();
    }));
    eds.forEach((e) => { if (e.classList.contains('is-active')) e.hidden = false; });

    // 命令面板入口
    tabs.insertAdjacentHTML('beforeend', '<span class="ide-tabs-spacer"></span><button class="ide-palette-btn" id="ide-palette-btn" title="命令面板 (Ctrl/Cmd+K)">⌘K</button>');
    const pb = $('#ide-palette-btn');
    if (pb) pb.addEventListener('click', () => { if (window.CommandPalette) CommandPalette.open(); });
  }

  function setStatus(text) {
    const el = $('#ide-status');
    if (el) el.textContent = text || '';
  }

  function selectTab(id) {
    const sc = id === 'script' ? 'script' : 'kbase';
    if (sc !== curScope) { curScope = sc; render(); }
    $$('#ide-tabs [data-tab]').forEach((b) => b.classList.toggle('is-active', b.dataset.tab === id));
    const _ov = document.getElementById('ws-overlay');
    if (_ov) _ov.hidden = true; // 点标签按钮后插件/流图/调试覆盖层隐藏，回到编辑区
    $$('#ide-editors .ide-editor').forEach((e) => {
      const on = e.dataset.tab === id;
      e.hidden = !on;
      e.classList.toggle('is-active', on);
    });
    window.dispatchEvent(new CustomEvent('qa-tab-open', { detail: id }));
    if (id === 'intent') window.dispatchEvent(new CustomEvent('qa-intent-open'));
  }

  /* ---------- 底部面板 ---------- */

  function showBottom(panel) {
    // 有内容写入时自动展开收起的面板，避免新输出不可见
    const b = $('.ide-bottom');
    if (b && b.classList.contains('is-collapsed')) {
      b.classList.remove('is-collapsed');
      const close = $('#ide-bottom-close');
      if (close) close.textContent = '—';
    }
    $$('.ide-bottom-tab').forEach((b) => b.classList.toggle('is-active', b.dataset.panel === panel));
    $$('#ide-bottom-body .ide-output').forEach((x) => {
      x.hidden = x.id !== (panel === 'problems' ? 'ide-problems' : 'ide-output');
    });
  }

  function problems(text) {
    const el = $('#ide-problems');
    if (!el) return;
    el.textContent = text || '（暂无问题）';
    showBottom('problems');
  }

  function output(text, append) {
    const el = $('#ide-output');
    if (!el) return;
    el.hidden = false;
    el.textContent = append ? (el.textContent + '\n' + text) : text;
    showBottom('output');
  }

  function initBottom() {
    $$('.ide-bottom-tab').forEach((b) => b.addEventListener('click', () => showBottom(b.dataset.panel)));
    const close = $('#ide-bottom-close');
    if (close) close.addEventListener('click', () => {
      const b = $('.ide-bottom');
      if (b) b.classList.toggle('is-collapsed');
      close.textContent = b && b.classList.contains('is-collapsed') ? '+' : '—';
    });
  }

  function init() { initTabs(); initBottom(); if (activities.length) render(); }

  window.Workbench = {
    register, init, render, show, selectTab, invalidate,
    problems, output, setStatus,
    get activeId() { return activeId; },
    get activities() { return activities; },
  };
})();
