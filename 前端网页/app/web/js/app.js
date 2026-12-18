/**
 * 庞杂系统 · 内核控制台 — 应用逻辑
 *
 * ── 文件结构 ──────────────────────────────────────────────
 *   1. 常量与视图表
 *   2. DOM / 格式化工具
 *   3. 启动引导动画（boot sequence）
 *   4. 视图切换
 *   5. 各视图渲染器（每个视图一个独立 render 函数，惰性加载 + 只加载一次）
 *   6. 初始化
 *
 * ── 视图（4 个，全部只读）─────────────────────────────────
 *   dashboard  仪表盘    —— 内核状态 / 轮询机拓扑 / 流图状态摘要
 *   kbase      知识库    —— 已加载知识域 + 超索引知识单元（搜索/筛选/排序/详情）
 *   solutions  解决方案  —— 后端知识库中的 .lan/.pi 脚本（只读查看）
 *   cases      内核快照  —— 语境注册表 / 问答流图 / 轮询机（支持持续刷新）
 *
 * ── 数据流 ────────────────────────────────────────────────
 *   所有数据访问走 DataSource（data-source.js）：
 *     live 模式    → /api/v1/*（后端实时扫描 / 未来内核插件）
 *     offline 模式 → offline-data.js 内嵌快照（file:// 直开可用）
 *   本文件不直接 fetch，不感知模式差异。
 *
 * ── 新增视图的步骤 ────────────────────────────────────────
 *   ① index.html 加 <section class="view" id="view-XXX"> 与导航按钮
 *   ② 本文件加 renderXXX() 惰性渲染函数
 *   ③ VIEW_TITLES 登记标题；导航按钮 data-view="XXX" 对应即可
 */
'use strict';

/* ══════════════════════ 1. 常量与视图表 ══════════════════════ */

const API_NOTE = '/api/v1';

/** 流图节点状态中文名（服务端 stateText 缺失时兜底） */
const STATE_CN = {
  zero: '零态', processed: '已处理', tractable: '可执行', pending: '挂起',
  untractable: '不可执行', wait: '等待中', success: '成功', 'tra-untractable': '待前驱',
};

/** 轮询机状态中文名（引擎态 + PDManager 在册轮询机四态） */
const MACHINE_STATE_CN = {
  running: '运行中', idle: '空闲', exited: '已退出',
  free: '空闲', wait: '等待', active: '执行中', processed: '已完成',
};

/** 视图 id → 中文标题（导航、面包屑共用） */
const VIEW_TITLES = {
  dashboard: '仪表盘',
  kbase: '知识库',
  solutions: '解决方案',
  cases: '内核快照',
  workspace: '工作区',
};

/** 已完成首次加载的视图（避免重复请求） */
const loadedViews = new Set();

/* ══════════════════════ 2. DOM / 格式化工具 ══════════════════════ */

const $ = (sel, root = document) => root.querySelector(sel);
const $$ = (sel, root = document) => [...root.querySelectorAll(sel)];

/** HTML 转义（插入外部文本前必过） */
const esc = (s) => String(s == null ? '' : s).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');

/** 字节数 → 人类可读 */
function fmtSize(n) {
  if (n == null) return '—';
  if (n < 1024) return `${n} B`;
  if (n < 1024 * 1024) return `${(n / 1024).toFixed(1)} KB`;
  return `${(n / 1024 / 1024).toFixed(1)} MB`;
}

/** ISO 时间 → 本地化时间串 */
function fmtTime(iso) {
  if (!iso) return '—';
  const d = new Date(iso);
  return Number.isNaN(d.getTime()) ? '—' : d.toLocaleString('zh-CN', { hour12: false });
}

/** 构建 <dl> 键值对 */
function renderKV(container, rows) {
  container.innerHTML = '';
  for (const [k, v] of rows) {
    const dt = document.createElement('dt'); dt.textContent = k;
    const dd = document.createElement('dd'); dd.innerHTML = v;
    container.append(dt, dd);
  }
}

/* ══════════════════════ 3. 启动引导动画 ══════════════════════ */

const BOOT_LINES = [
  ['> 初始化问答流图 QuestionFlowMap ......... ', 'ok', 'OK'],
  ['> 挂载知识表示系统 KRS ................... ', 'ok', 'OK'],
  ['> 扫描超索引 SuperIndex 空间 ............. ', 'ok', 'OK'],
  ['> 探测接口适配层 kernel-adapter ......... ', 'amber', '···'],
  ['> 零轮询机 KRSPollingDrivenZero ......... ', 'ok', 'READY'],
];

function runBoot() {
  const bootEl = $('#boot');
  const shellEl = $('#shell');
  const log = $('#boot-log');
  const bar = $('#boot-bar-fill');
  const hashView = (location.hash || '').replace(/^#/, '');
  let alreadyBooted = false;
  try { alreadyBooted = sessionStorage.getItem('qa_booted') === '1'; } catch { }
  // 深链直达（#kbase / #solutions / #workspace 等）或同会话二次刷新：零等待直入主界面
  if (alreadyBooted || (hashView && hashView !== 'dashboard')) {
    if (bar) bar.style.width = '100%';
    if (bootEl) bootEl.classList.add('is-done');
    if (shellEl) shellEl.classList.add('is-on');
    try { sessionStorage.setItem('qa_booted', '1'); } catch { }
    return;
  }
  try { sessionStorage.setItem('qa_booted', '1'); } catch { }
  let i = 0;
  const step = () => {
    if (i >= BOOT_LINES.length) {
      setTimeout(() => {
        bootEl.classList.add('is-done');
        shellEl.classList.add('is-on');
      }, 45);
      return;
    }
    const [text, cls, tag] = BOOT_LINES[i];
    log.insertAdjacentHTML('beforeend', `${text}<span class="${cls}">[${tag}]</span>\n`);
    bar.style.width = `${((i + 1) / BOOT_LINES.length) * 100}%`;
    i += 1;
    setTimeout(step, 22);
  };
  step();
}

/* ══════════════════════ 4. 视图切换 ══════════════════════ */

const VIEW_RENDERERS = {
  dashboard: renderDashboard,
  kbase: renderKBase,
  solutions: renderSolutions,
  cases: renderKernelCases,
  workspace: renderWorkspace,
};

/* ══════════════════════ 5.5 工作区（IDE 骨架） ══════════════════════ */

let workspaceReady = false;

/** 工作区视图初始化：装配 Workbench 骨架、插件宿主、面板与命令（只跑一次） */
function renderWorkspace() {
  if (workspaceReady) { if (window.WorkspaceBrowse) WorkspaceBrowse.load(); return; }
  workspaceReady = true;

  // 骨架：面板注册 → 工作台初始化（标签页/底部面板）
  if (window.IDEPanels) IDEPanels.registerAll();
  if (window.Workbench) Workbench.init();

  // 知识库只读浏览（W1-3：库/对象/脚本）
  if (window.WorkspaceBrowse) WorkspaceBrowse.init();

  // 脚本页工具栏 → WorkspaceActions
  const wire = (id, fn) => { const b = $(id); if (b && window.WorkspaceActions) b.addEventListener('click', fn); };
  wire('#ws-btn-validate', () => WorkspaceActions.validate());
  wire('#ws-btn-complete', () => WorkspaceActions.completeScript().catch(() => { }));
  wire('#ws-btn-draft-save', () => WorkspaceActions.saveDraft());
  wire('#ws-btn-draft-load', () => WorkspaceActions.restoreDraft());

  // .lan 实时语法高亮：透明 textarea + LanToolkit.highlight 背板
  (function initLanHl() {
    const ta = document.getElementById('ws-lan');
    if (!ta || ta.dataset.hl) return; ta.dataset.hl = '1';
    const back = document.createElement('pre');
    back.className = 'hl-back';
    // 背板只覆盖编辑区本身：单独包一层相对容器，避免 inset:0
    // 罩住整个 .ws-pane 导致高亮文本压到「脚本 .lan」标题上。
    const wrap = document.createElement('div');
    wrap.className = 'hl-wrap';
    ta.parentElement.insertBefore(wrap, ta);
    wrap.appendChild(back);
    wrap.appendChild(ta);
    const sync = () => {
      back.innerHTML = (window.LanToolkit ? LanToolkit.highlight(ta.value) : ta.value) + '\n';
      back.scrollTop = ta.scrollTop; back.scrollLeft = ta.scrollLeft;
    };
    ta.addEventListener('input', sync);
    ta.addEventListener('scroll', sync);
    sync();
  })();

  // .lan/.pi 编辑区缩进支持：
  //  .lan 结构感知——按 {} / [] 嵌套深度计算应有制表符数：Tab 把触及的
  //    每一行前导规范化到结构深度（}、]、][ 行自动少一层；空行=插入计算
  //    出的 N 个 tab；跨行选区=整段结构化重排）；Enter 新行自动带入深度
  //    缩进（{ [ 后 +1，} ] 后回退）；Shift+Tab 手动减一层。
  //  .pi 无嵌套 → 纯 Tab 插入/减缩进。execCommand 保撤销栈。
  (function wireEditorTabs() {
    // pos 之前文本的结构深度：{ [ 各加一层，} ] 各减一层（][ 净零）。
    const depthAt = (v, pos) => {
      let d = 0;
      for (const ch of v.slice(0, pos)) {
        if (ch === '{' || ch === '[') d++;
        else if (ch === '}' || ch === ']') d = Math.max(0, d - 1);
      }
      return d;
    };
    // 某行应有 tab 数：行首闭合符（} ] ][）比同处内容行少一层。
    const lineIndent = (v, ls, content) => {
      const d = depthAt(v, ls);
      return /^[\}\]]/.test(content) ? Math.max(0, d - 1) : d;
    };
    const fire = (ta) => ta.dispatchEvent(new Event('input', { bubbles: true }));
    const insert = (ta, t) => {
      if (!document.execCommand || !document.execCommand('insertText', false, t))
        ta.setRangeText(t, ta.selectionStart, ta.selectionEnd, 'end');
    };
    const wire = (ta, structural) => {
      if (!ta || ta.dataset.tab) return;
      ta.dataset.tab = '1';
      ta.addEventListener('keydown', (e) => {
        const v = ta.value, s = ta.selectionStart, en = ta.selectionEnd;
        const ls = s === 0 ? 0 : v.lastIndexOf('\n', s - 1) + 1;  // 选区首行行首
        const le = v.indexOf('\n', en);                           // 选区末行行尾
        const end = le < 0 ? v.length : le;
        if (structural && e.key === 'Enter') {
          e.preventDefault();
          insert(ta, '\n' + '\t'.repeat(depthAt(v, s)));
          fire(ta);
          return;
        }
        if (e.key !== 'Tab') return;
        e.preventDefault();
        if (!e.shiftKey && structural) {
          // 结构规范化：触及每行重算缩进——串行同级统一，{} / [] 各加一层。
          // 空行保持为空（分隔行不留尾随空白）；唯光标在空行上按 Tab
          // 时视为"需要插入的制表符"——按计算深度插入。
          const single = s === en;
          const lines = v.slice(ls, end).split('\n');
          let base = ls;
          const out = lines.map((l, i) => {
            const content = l.replace(/^[ \t]+/, '');
            const n = lineIndent(v, base, content);
            base += l.length + 1;
            if (content === '') return single ? '\t'.repeat(n) : '';
            return '\t'.repeat(n) + content;
          });
          const joined = out.join('\n');
          ta.setRangeText(joined, ls, end, 'start');
          if (s === en) {
            const ind = (out[0].match(/^\t*/) || [''])[0].length;
            ta.setSelectionRange(ls + ind, ls + ind);
          }
          else ta.setSelectionRange(ls, ls + joined.length);
          fire(ta);
          return;
        }
        if (!e.shiftKey) {
          if (s === en) insert(ta, '\t');
          else {
            // 选区跨行：触及的每一行行首加 \t
            const lines = v.slice(ls, end).split('\n');
            ta.setRangeText(lines.map((l) => '\t' + l).join('\n'), ls, end, 'start');
            ta.setSelectionRange(s + 1, en + lines.length);
          }
        }
        else {
          // Shift+Tab：触及的每一行去一层前导缩进（\t 或 ≤4 空格）
          const lines = v.slice(ls, end).split('\n');
          let removed = 0, firstCut = 0;
          const seg = lines.map((l, i) => {
            const m = l.match(/^\t|^( {1,4})/);
            const cut = m ? m[0].length : 0;
            if (i === 0) firstCut = cut;
            removed += cut;
            return l.slice(cut);
          }).join('\n');
          ta.setRangeText(seg, ls, end, 'start');
          ta.setSelectionRange(Math.max(ls, s - firstCut), Math.max(ls, en - removed));
        }
        fire(ta);
      });
    };
    wire(document.getElementById('ws-lan'), true);
    wire(document.getElementById('ws-pi'), false);
  })();

  // 脚本视图切换：编辑器内嵌 编辑/流图/调试 三态（qa-tab-open 复用懒渲染）
  function wsView(mode) {
    // 覆盖层切换：debug/插件视图（流图界面已移除）
    const ov = document.getElementById('ws-overlay');
    const dbg = document.getElementById('ws-debug');
    // 离开调试视图 → 退出调试（内核注销全部注册语境项，下次进入重新注册）
    if (mode !== 'debug' && dbg && !dbg.hidden) {
      window.dispatchEvent(new CustomEvent('qa-debug-exit'));
    }
    if (ov) ov.hidden = mode === 'edit';
    if (dbg) dbg.hidden = mode !== 'debug';
    // 覆盖层同一时刻只显示一个子视图：切换时收起残留的插件/文档层，
    // 否则它们会以 flex:1 继续占位（挤掉调试三栏高度，露出其工具栏按钮）。
    const wp = document.getElementById('ws-plugin'); if (wp) wp.hidden = true;
    const wd = document.getElementById('ws-doc'); if (wd) wd.hidden = true;
    if (mode !== 'edit') {
      window.dispatchEvent(new CustomEvent('qa-tab-open', { detail: mode }));
    }
  }
  let wsMode = 'edit';
  const _vd = document.getElementById('ws-view-debug');
  if (_vd) _vd.addEventListener('click', () => { wsMode = 'debug'; wsView(wsMode); });
  const _pb = document.getElementById('ws-plugin-back');
  if (_pb) _pb.addEventListener('click', () => {
    const ov = document.getElementById('ws-overlay'); if (ov) ov.hidden = true;
    const wp = document.getElementById('ws-plugin'); if (wp) wp.hidden = true;
  });
  // 调试视图无返回按钮——点编辑器标签（脚本/知识库/系统调试）即隐藏覆盖层退出

  // 插件宿主（live 后端时拉取插件清单；离线/内核直连时跳过）
  if (window.QAPluginHost && window.DataSource && DataSource.mode === 'live') {
    QAPluginHost.load().catch(() => { });
  }

  // 状态提示 → 状态栏
  window.addEventListener('qa-status', (e) => {
    if (window.Workbench) Workbench.setStatus(e.detail);
  });

  // 命令面板登记（跨插件动作）
  if (window.CommandPalette && window.WorkspaceActions) {
    CommandPalette.register({ id: 'ws.validate', title: '脚本：校验', hint: '校验当前 .lan/.pi', run: () => WorkspaceActions.validate() });
    CommandPalette.register({ id: 'ws.complete', title: '脚本：一键整理', hint: '展开常数+补参数+格式化', run: () => WorkspaceActions.completeScript() });
    CommandPalette.register({ id: 'ws.draft.save', title: '草稿：保存', run: () => WorkspaceActions.saveDraft() });
    CommandPalette.register({ id: 'ws.draft.load', title: '草稿：恢复', run: () => WorkspaceActions.restoreDraft() });
    CommandPalette.register({ id: 'ws.browse.reload', title: '知识库：重新加载', run: () => { if (window.WorkspaceBrowse) WorkspaceBrowse.load(); } });
  }
}

function switchView(name) {
  if (!VIEW_TITLES[name]) name = 'dashboard';
  $$('.nav-item').forEach((b) => b.classList.toggle('is-active', b.dataset.view === name));
  $$('.view').forEach((v) => v.classList.toggle('is-active', v.id === `view-${name}`));
  $('#crumb').textContent = VIEW_TITLES[name] || name;
  // URL 深链：把当前视图写进 hash（replaceState 不污染历史）
  if (location.hash !== `#${name}`) history.replaceState(null, '', `#${name}`);

  // 离开内核快照视图 → 停掉持续刷新定时器，避免后台空转请求
  if (name !== 'cases' && typeof IC !== 'undefined' && IC.timer) stopIcAuto();

  if (!loadedViews.has(name)) {
    VIEW_RENDERERS[name]();
    loadedViews.add(name);
  }
}

/* ══════════════════════ 5. 各视图渲染器 ══════════════════════ */

/** 数据源徽标：live=绿 / offline=琥珀虚线 */
function paintSourceBadge(mode) {
  const box = $('#link-state');
  box.classList.remove('is-live', 'is-mock', 'is-down');
  box.classList.add(mode === 'live' ? 'is-live' : 'is-mock');
  $('#link-mode').textContent = mode === 'live' ? 'LIVE API' : 'OFFLINE SNAPSHOT';
  $('#link-endpoint').textContent = mode === 'live' ? API_NOTE : 'offline-data.js';
  $('#mode-pill').textContent = mode === 'live' ? 'MODE: LIVE' : 'MODE: OFFLINE';
}

/** ── 01 仪表盘 ── */
async function renderDashboard() {
  try {
    const st = await DataSource.get('/status');
    paintSourceBadge(DataSource.mode);

    $('#hero-sub').textContent = DataSource.mode === 'live'
      ? '已连接后端接口，数据实时反映内核知识库与轮询机状态；内核插件接口就绪后一键切换，页面零改动。'
      : '当前为离线快照模式（数据来自真实 KRS 目录的自动生成快照）；启动 node server/server.js 即可切回实时模式。';

    $('#stat-mode').textContent = DataSource.mode.toUpperCase();
    $('#status-tag').textContent = DataSource.mode === 'live' ? 'LIVE' : 'SNAPSHOT';

    renderKV($('#status-kv'), [
      ['系统', st.system],
      ['数据快照', st.snapshot],
      ['内核连通', st.kernelAlive == null ? '—'
        : (st.kernelAlive ? `<b style="color:var(--ok)">在线${st.kernelReply ? '（' + esc(st.kernelReply) + '）' : ''}</b>`
          : `<b style="color:var(--danger)">无响应${st.kernelReply ? '：' + esc(String(st.kernelReply)) : ''}</b>`)],
      ['超索引单元', `<b>${st.superIndexCount}</b>`],
      ['运行时数据', st.runtimeData && st.runtimeData.present
        ? `${st.runtimeData.fileCount} 文件 · 最后写入 ${fmtTime(st.runtimeData.lastWrite)}` : '未发现'],
      ['接口端点', st.kernelLink || `${API_NOTE}（${DataSource.mode}）`],
      ['备注', (st.notes || []).join('；')],
    ]);
  } catch (e) {
    // 真实断连（已降级 offline）才标红；业务错误（如某次服务超时）
    // 保持按实际模式重绘，避免"快照可用但徽标常红"的假象。
    paintSourceBadge(DataSource.mode);
    if (DataSource.mode !== 'live') $('#link-state').classList.add('is-down');
    $('#hero-sub').textContent = `⚠ 数据加载失败：${e.message}`;
  }
}

/** ── 02 知识库（左侧已加载知识库侧栏 + 右侧图谱/单元表） ── */

const KB = {
  bases: [],          // /kbases 清单
  current: null,      // 当前选中的知识库 id
  detail: null,       // 当前知识库详情 {entries,...}
  entries: [],        // 当前条目
  mode: 'graph',      // 'graph' 图谱 | 'table' 单元表
  cache: new Map(),   // id -> Promise<detail>
  depView: false,     // 依赖视图开关（侧栏标题栏「视图」按钮开合）
  depRows: null,      // 依赖图数据：/kbases/depend（两类判定）或降级的 kbase.list 行
  lifecycle: null,    // 生命周期名录数据：/kbases/lifecycle
  lcSelected: '',     // 生命周期面板当前选中 kbId
  lcBound: false,     // 生命周期面板静态控件事件是否已绑定
  uiBound: false,     // 主面板静态控件委托事件是否已绑定
  listQuery: '',      // 左侧知识库筛选词
  tableRows: [],      // 当前过滤后的单元表条目
  tableShown: 0,      // 当前已渐进渲染到 DOM 的行数
};

/** 服务 op 桥（与 workspace-browse 同协议）：POST /api/v1/svc
 *  粘性熔断：daemon 僵死时每个请求都要干等 5s 网关超时——
 *  连续 3 次失败即开闸 60s，期间所有调用瞬时失败（UI 不再被串行超时拖死）；
 *  到点自动半开重试，daemon 恢复即复位。 */
const KB_SVC = { fails: 0, downUntil: 0 };
async function kbSvcCall(op, params) {
  if (Date.now() < KB_SVC.downUntil) throw new Error('svc circuit open');
  try {
    const r = await fetch('/api/v1/svc', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ op, params: params || {} }),
    });
    const j = await r.json().catch(() => ({ ok: false, error: 'bad json' }));
    if (!r.ok || !j.ok) throw new Error(j.error || 'HTTP ' + r.status);
    if (j.data && j.data.ok === false) throw new Error(j.data.err || op + ' failed');
    KB_SVC.fails = 0;
    return j.data || {};
  } catch (e) {
    KB_SVC.fails += 1;
    if (KB_SVC.fails >= 3) KB_SVC.downUntil = Date.now() + 60000;
    throw e;
  }
}

/** 跨库 SI 名称解析：段(高16位)→语境缓存 + 逐库 kbase.object 兜底。
 *  后端 unitNameMap 仅覆盖本库对象，跨库引用由前端经 svc 桥补名。 */
const KB_SI_NAME_CACHE = new Map();   // si → 名称（''=未解析）
const KB_SEG_CTX = new Map();         // 段 → 语境 SI
let KB_CTXS = null;                   // 已挂载语境清单（懒取）

/** 全库名表：一次 HTTP 请求取回全部已挂载库的 SI→名 映射（server 侧缓存 60s）。
 *  共享在飞 Promise——并行 ghost 解析只触发一次服务端汇总，
 *  替代原先逐 ghost 逐语境 probing（单次点击曾产生数百个 svc 请求压死队列）。 */
let KB_NAMES_REQ = null;
async function kbFetchNameMap() {
  if (!KB_NAMES_REQ) {
    KB_NAMES_REQ = fetch('/api/v1/names')
      .then((r) => r.json())
      .then((j) => {
        const m = (j && j.data && j.data.names) || {};
        for (const [si, nm] of Object.entries(m))
          if (nm && !KB_SI_NAME_CACHE.has(Number(si))) KB_SI_NAME_CACHE.set(Number(si), nm);
        return m;
      })
      .catch(() => null)
      .finally(() => { KB_NAMES_REQ = null; });
  }
  return KB_NAMES_REQ;
}

async function kbResolveSiName(si) {
  si = Number(si);
  if (!Number.isFinite(si) || si < 0) return '';
  // 1. 优先命中当前知识库详情已裁剪好的 0 基局部名表与跨库符号表映射名
  if (KB.detail && KB.detail.names && KB.detail.names[String(si)]) {
    return KB.detail.names[String(si)];
  }
  const hostCtx = KB.detail && (KB.detail.context != null ? KB.detail.context : (KB.detail.dir || ''));
  const isGlobalKernelSi = si >= 0x10000 && si < 0x01800000;
  const cacheKey = isGlobalKernelSi ? String(si) : `${hostCtx}:${si}`;
  if (KB_SI_NAME_CACHE.has(cacheKey)) return KB_SI_NAME_CACHE.get(cacheKey);
  if (Date.now() < KB_SVC.downUntil) return '';

  // 2. 内核段（0x10000..）走全库名表 O(1) 查询
  if (isGlobalKernelSi) {
    const map = await kbFetchNameMap();
    if (map && Object.keys(map).length) {
      const nm = map[String(si)] || '';
      KB_SI_NAME_CACHE.set(cacheKey, nm);
      return nm;
    }
  }

  // 3. 0 基局部 SI 或 0x01800000 跨库代理符号走 /api/v1/kbases/locate?context=... O(1) 定位
  try {
    const ctxQ = hostCtx !== '' && hostCtx != null ? `&context=${encodeURIComponent(hostCtx)}` : '';
    const r = await fetch(`/api/v1/kbases/locate?si=${si}${ctxQ}`).then((x) => x.json());
    if (r && r.ok && r.data) {
      const nm = r.data.name || '';
      KB_SI_NAME_CACHE.set(cacheKey, nm);
      return nm;
    }
  } catch (_) { /* ignore */ }
  return '';
}

/** 序偶跨库补名：qName/m.name 缺名者按 SI 解析 ShowStream */
async function kbEnrichPairs(pairs) {
  if (!pairs || !pairs.length) return;
  const jobs = [];
  for (const p of pairs) {
    if (p.qSI != null && !p.qName)
      jobs.push(kbResolveSiName(p.qSI).then((n) => { if (n) p.qName = n; }));
    if (p.m && p.m.type === 'si' && !p.m.name)
      jobs.push(kbResolveSiName(p.m.si).then((n) => { if (n) p.m.name = n; }));
  }
  await Promise.all(jobs);
}

/** 依赖关系配色：两类判定各一色；两者兼有 → 间隔双色。
 *  颜色只在这里定义一次：连线、图例、悬停高亮三处都从它取，避免三处漂移。
 *  `registered`（仅登记依赖）**已从语义里移除**：登记表只是行政声明，两类判定
 *  都没命中就不构成依赖，服务端也不再下发这类边（见 kernel-adapter.kbDependGraph）。 */
const KB_DEP_COLOR = {
  intent: '#5aa9ff',      // 意向性依赖（对象引用）
  script: '#ffb454',      // 脚本语言依赖（方案映射）
};
const KB_DEP_LABEL = { intent: '意向性依赖', script: '脚本语言依赖' };

/** 知识库节点的绿色系配色：**统一色**，不随依赖类型/判定结果/高亮变化。
 *  依赖信息只由连线表达（单条件一色、多条件间隔双色），节点不再承担分类职责——
 *  以前按 hasIntent/hasScript 给框描蓝/琥珀，同一张图上"框的颜色"和"线的关系"
 *  两套语言混着用，看图的人会把框色误读成依赖类型。 */
const KB_NODE_FILL = '#25463a';        // 普通库：深绿
const KB_NODE_FILL_SYS = '#1d3a2f';    // 系统库：同色系更深一档（只区别类别，不看依赖）
const KB_NODE_STROKE = '#4aa578';      // 绿色系描边（所有库一致）

/** 依赖视图：SVG 分层图（拓扑深度；贝塞尔曲线边；箭头指向被依赖库；
 *  悬停高亮依赖与被依赖邻居；拖拽平移 / 滚轮缩放 / 双击复位）。
 *  边的颜色按判定条件取：单条件各自一色，**同时满足两类条件的边画成间隔
 *  双色**（同路径画两遍、dash 相位错开半个周期，严格交替）。
 *  「仅登记依赖」不再画：登记表只是行政声明，两类判定都没命中就不是依赖。
 *  入参为新接口 {items,edges,basis}；传 kbase.list 行数组时只画节点（旧服务端
 *  没有判定能力，画不出任何判定边，宁可不画也不画"仅登记"的灰线）。 */
function kbDepGraphSVG(data) {
  const payload = Array.isArray(data) ? null : (data || {});
  const items = Array.isArray(data) ? data : (payload.items || []);
  if (!items.length) return '<p class="flow-note" style="padding:14px">无已登记知识库</p>';
  const key = (x) => String(x.id);
  const byKey = new Map(items.map((b) => [key(b), b]));

// 边：只有判定边（intent / script）。旧接口只有 depends（登记声明），不画。
  const rawEdges = Array.isArray(data) ? [] : (payload.edges || []);

  // 双向依赖合并：A→B 与 B→A 同时存在时，两条曲线会横跨整幅图互相压线
  //（一条从左指右、一条从右指左，跨度都在两层以上，视觉上非常难看）。
  // 合并成**一条、两端各一个箭头**即可准确表达"互为依赖"；两类条件与计数取并集
  //（两类都有 → 间隔双色 + 双箭头，一端一色）。合并后反向边消失，分层也更稳。
  const sigOf = (a, b) => String(a) + '>' + String(b);
  const idxOf = new Map();
  rawEdges.forEach((e, i) => idxOf.set(sigOf(e.from, e.to), i));
  const taken = new Set();
  const edges = [];
  rawEdges.forEach((e, i) => {
    if (taken.has(i)) return;
    const j = idxOf.get(sigOf(e.to, e.from));
    const r = (j != null && j !== i && !taken.has(j)) ? rawEdges[j] : null;
    if (!r) { taken.add(i); edges.push(e); return; }
    taken.add(i); taken.add(j);
    const kinds = ['intent', 'script'].filter((k) =>
      (e.kinds || []).includes(k) || (r.kinds || []).includes(k));
    if (!kinds.length) return;
    edges.push({
      from: e.from, to: e.to, kinds, mutual: true,
      intentCount: (e.intentCount || 0) + (r.intentCount || 0),
      scriptCount: (e.scriptCount || 0) + (r.scriptCount || 0),
    });
  });
  const outAdj = new Map();
  edges.forEach((e) => {
    if (!outAdj.has(String(e.from))) outAdj.set(String(e.from), []);
    outAdj.get(String(e.from)).push(String(e.to));
  });

  const memo = new Map();
  const depth = (id, path) => {
    if (memo.has(id)) return memo.get(id);
    if (path.has(id)) return 0;               // 依赖图允许成环：就地截断
    path.add(id);
    const outs = (outAdj.get(id) || []).filter((x) => byKey.has(x));
    const d = outs.length ? 1 + Math.max(...outs.map((x) => depth(x, path))) : 0;
    path.delete(id);
    memo.set(id, d);
    return d;
  };
  items.forEach((b) => depth(key(b), new Set()));

  const layers = new Map();
  items.forEach((b) => {
    const d = memo.get(key(b));
    if (!layers.has(d)) layers.set(d, []);
    layers.get(d).push(b);
  });
  const W = 150, H = 30, GX = 46, GY = 14, PAD = 20;
  const maxDepth = Math.max(...layers.keys());
  const maxRows = Math.max(...[...layers.values()].map((l) => l.length));
  const pos = new Map();
  [...layers.entries()].forEach(([d, arr]) => {
    arr.sort((a, b2) => String(a.name || '').localeCompare(String(b2.name || ''), 'zh'));
    arr.forEach((b, i) => pos.set(key(b), {
      x: PAD + d * (W + GX), y: PAD + i * (H + GY) + (maxRows - arr.length) * (H + GY) / 2 }));
  });
  const svgW = PAD * 2 + (maxDepth + 1) * (W + GX);
  const svgH = PAD * 2 + maxRows * (H + GY);

  const marker = (id, color) => `<marker id="${id}" viewBox="0 0 10 10" refX="9" refY="5"` +
    ` markerWidth="7" markerHeight="7" orient="auto-start-reverse">` +
    `<path d="M0,0 L10,5 L0,10 z" fill="${color}"/></marker>`;
  let out = `<svg width="100%" height="100%" viewBox="0 0 ${svgW} ${svgH}"` +
    ' style="display:block;cursor:grab;touch-action:none">' +
    '<defs>' + marker('kb-arw-i', KB_DEP_COLOR.intent) +
    marker('kb-arw-s', KB_DEP_COLOR.script) +
    '</defs><g id="kb-dv-vp">';

  // 边：水平三次贝塞尔（出/入控制点同 X 偏移，弧度随纵向落差自然变化）
  edges.forEach((e) => {
    const pf = pos.get(String(e.from)), pt = pos.get(String(e.to));
    if (!pf || !pt) return;
    const kinds = (e.kinds || []).filter((k) => KB_DEP_COLOR[k]);
    // 没有判定条件就不是依赖：登记声明不再是一条线（服务端也不下发这类边，
    // 这里再挡一次，避免旧接口/手工构造的数据画出"仅登记"的灰线）。
    if (!kinds.length) return;
    const cond = kinds.map((k) => KB_DEP_LABEL[k] +
      (k === 'intent' && e.intentCount ? ` ×${e.intentCount}` : '') +
      (k === 'script' && e.scriptCount ? ` ×${e.scriptCount}` : '')).join(' · ');
    const title = (e.mutual ? '⇄ 相互依赖 · ' : '') + cond;
    const attrs = `class="kb-de" data-f="${e.from}" data-t="${e.to}"` +
      ` data-kinds="${kinds.join(',')}"${e.mutual ? ' data-mutual="1"' : ''}`;
    // data-sw = 该 path 的基础线宽。悬停高亮只在这个宽度上放大、复原时按它还原，
    // 不得对全图写死一个宽度（否则第一次悬停之后"单条件(1.4)/多条件(1.8)/相互依赖(1.6)"
    // 的粗细差别就被抹平，线宽这一层语义丢失）。
    const mk = (k) => (k === 'intent' ? 'kb-arw-i' : 'kb-arw-s');
    const arrowEnd = (k) => ` marker-end="url(#${mk(k)})"`;
    const arrowStart = (k) => ` marker-start="url(#${mk(k)})"`;

    // 多条件（两类判定同时成立）：**同一条路径画多遍**，每遍只画自己的颜色，
    // dash 相位依次错开一个周期 → 视觉上严格交替的多色，而不是混色/覆盖色。
    // 每条 path 各带自己的 data-c 与 data-both（悬停按自己的原色复原）。
    // 箭头落点分两种：
    //   相互依赖 → 首条 marker-end + 次条 marker-start（一端一色，仍是双向箭头）；
    //   单向依赖 → 只有首条 marker-end（**第二条绝不加 marker-start**，
    //   否则会被读成"反向也依赖"，那是把语义画错了）。
    const paintMulti = (d, w, mutual) => kinds.map((k, i) =>
      `<path ${attrs} data-c="${KB_DEP_COLOR[k]}" data-sw="${w}" data-both="1" d="${d}"` +
      ` fill="none" stroke="${KB_DEP_COLOR[k]}" stroke-width="${w}" stroke-dasharray="9 9"` +
      (i ? ` stroke-dashoffset="${i * 9}"` : '') +
      (i === 0 ? arrowEnd(k) : (mutual && i === 1 ? arrowStart(k) : '')) +
      `><title>${esc(title)}</title></path>`).join('');

    // 相互依赖单独走一种几何：**只在这一对之间**画一条「左库右缘 → 右库左缘」
    // 的短连线，两端各一个箭头。其余依赖一律保持原有画法（左缘出、右缘进、
    // 只在末端一个箭头），不因为存在相互依赖就把整张图的连线方向改掉。
    if (e.mutual) {
      const L = pf.x <= pt.x ? pf : pt;
      const R = L === pf ? pt : pf;
      const x1 = L.x + W, y1 = L.y + H / 2, x2 = R.x, y2 = R.y + H / 2;
      const c = Math.min(34, Math.max(12, Math.abs(x2 - x1) * 0.45));
      const d = `M${x1} ${y1} C ${x1 + c} ${y1}, ${x2 - c} ${y2}, ${x2} ${y2}`;
      if (kinds.length >= 2) {
        out += paintMulti(d, 1.8, true);
      } else {
        const col = KB_DEP_COLOR[kinds[0]];
        out += `<path ${attrs} data-c="${col}" data-sw="1.6" d="${d}" fill="none"` +
          ` stroke="${col}" stroke-width="1.6"` +
          `${arrowStart(kinds[0])}${arrowEnd(kinds[0])}>` +
          `<title>${esc(title)}</title></path>`;
      }
      return;
    }

    // 单向依赖：保持原画法（跨度大也照旧，箭头只在末端）
    const x1 = pf.x, y1 = pf.y + H / 2, x2 = pt.x + W, y2 = pt.y + H / 2;
    const c = Math.max(30, Math.abs(x2 - x1) * 0.45);
    const d = `M${x1} ${y1} C ${x1 - c} ${y1}, ${x2 + c} ${y2}, ${x2} ${y2}`;
    if (kinds.length >= 2) {
      out += paintMulti(d, 1.8, false);
    } else {
      const col = KB_DEP_COLOR[kinds[0]];
      out += `<path ${attrs} data-c="${col}" data-sw="1.4" d="${d}" fill="none"` +
        ` stroke="${col}" stroke-width="1.4"${arrowEnd(kinds[0])}>` +
        `<title>${esc(title)}</title></path>`;
    }
  });

  items.forEach((b) => {
    const p = pos.get(key(b));
    const op = b.mounted ? '1' : '0.45';
    const nm = String(b.name || b.id);
    const tags = [];
    if (b.hasIntent) tags.push(KB_DEP_LABEL.intent);
    if (b.hasScript) tags.push(KB_DEP_LABEL.script);
    const tip = nm + ' (entry ' + b.id + (b.mounted ? '' : '，未挂载') + ')' +
      (tags.length ? '\n' + tags.join(' + ')
        : (b.judged === false ? '\n未判定（判定快照未覆盖）' : ''));
    // 节点：**统一绿色系**，不描依赖色、不按依赖类型/判定结果改颜色。
    // 依赖只由连线表达——这样"框的颜色"永远只说明"这是一个知识库"，
    // 不会和"线的关系"混成两套语言（以前框上还叠过蓝/琥珀双色描边）。
    const box = `x="${p.x}" y="${p.y}" width="${W}" height="${H}" rx="6"`;
    out += `<g class="kb-dn" data-n="${b.id}" data-mounted="${b.mounted ? 1 : 0}" opacity="${op}" style="cursor:pointer">` +
      `<rect ${box} fill="${b.system ? KB_NODE_FILL_SYS : KB_NODE_FILL}"` +
      ` stroke="${KB_NODE_STROKE}" stroke-width="1.2" data-c="${KB_NODE_STROKE}" data-sw="1.2"/>` +
      `<text x="${p.x + W / 2}" y="${p.y + H / 2 + 4}" fill="#e6f2ea" font-size="11"` +
      ` text-anchor="middle" pointer-events="none">${esc(nm.length > 11 ? nm.slice(0, 10) + '…' : nm)}` +
      `<title>${esc(tip)}</title></text></g>`;
  });
  return out + '</g></svg>';
}

/** 依赖图图例：与连线同源取色（KB_DEP_COLOR），并附判定覆盖统计。
 *  多条件示例用 repeating-linear-gradient 画成真实"间隔双色"，不是单一混合色。
 *  兼有边数写进图例：若为 0，图上没有双色线是**数据事实**（没有一条边同时满足
 *  两类判定），不是渲染失效——把这件事显式化，免得再被当成 bug 排查一遍。 */
function paintKbDepLegend(data) {
  const el = $('#kb-dep-legend');
  if (!el) return;
  const sw = (bg) => `<i class="kb-dep-sw" style="background:${bg}"></i>`;
  const alt = `repeating-linear-gradient(90deg, ${KB_DEP_COLOR.intent} 0 5px,` +
    ` ${KB_DEP_COLOR.script} 5px 10px)`;
  const st = (data && data.stats) || null;
  const at = (data && data.basis && data.basis.at) || null;
  const bothEdges = st && st.bothEdges != null ? st.bothEdges : null;
  const bothLibs = st && st.both != null ? st.both : null;
  const parts = [
    `<span class="kb-dep-lg">${sw(KB_DEP_COLOR.intent)}${KB_DEP_LABEL.intent}</span>`,
    `<span class="kb-dep-lg">${sw(KB_DEP_COLOR.script)}${KB_DEP_LABEL.script}</span>`,
    `<span class="kb-dep-lg">${sw(alt)}两类兼有 → 间隔双色` +
    (bothEdges != null ? `（边 ${bothEdges} / 库 ${bothLibs == null ? '-' : bothLibs}）` : '') +
    `</span>`,
  ];
  if (st) {
    parts.push(`<span class="kb-dep-stat">判定 ${st.judged}/${st.libs} 库 · 意向性 ${st.intent}` +
      ` · 脚本 ${st.script} · 兼有 ${st.both} · 依赖边 ${st.edges}` +
      (at ? ' · ' + at.slice(0, 16).replace('T', ' ') : '') + '</span>');
  }
  if (data && data.available === false) {
    parts.push(`<span class="kb-dep-stat" style="color:var(--danger)">判定快照缺失：暂无可画的依赖边` +
      `${data.basis && data.basis.error ? '（' + esc(data.basis.error) + '）' : ''}</span>`);
  }
  el.innerHTML = parts.join('');
}

/** 依赖图悬停高亮：只叠加"强调"，绝不改动依赖语义。
 *
 *  语义在渲染期就定死了——stroke 颜色（意向性蓝 / 脚本语言琥珀）、
 *  `marker-start`（只有相互依赖才有反向箭头）、`marker-end`、`stroke-dasharray`
 *  （多条件间隔双色的相位）、`data-c/data-sw/data-mutual/data-both`。这些一律不碰，
 *  否则会出现"双向线被染成单向""双色被压成一色""单箭头被加上反向箭头"这类
 *  语义丢失（本项目返工过一次：把命中线整体重染、把非命中线统一线宽）。
 *
 *  这里允许动的只有 presentation-only 的三样：
 *    - `opacity`（焦点/邻居 1，无关 0.3 的弱化，仍看得见箭头方向）
 *    - `stroke-width`（在渲染期记下的 `data-sw` 上等比放大，保留 1.4/1.6/1.8 的粗细差别）
 *    - `filter: drop-shadow` 光晕（不改自身颜色）
 *
 *  焦点邻居取"双向"：出边目标与被依赖的入边来源都算，相互依赖的另一端自然在内。
 *  提成顶层纯函数是为了能在 Node 里用假 SVG 断言（tools/tests/kb-dep-graph.test.js）。 */
function kbDepHighlight(svg, nid, on) {
  if (!svg) return;
  const glow = 'drop-shadow(0 0 3px rgba(242,169,59,.95))';
  const dim = '0.3';
  const nb = new Set([nid]);
  [...svg.querySelectorAll('path.kb-de')].forEach((p) => {
    const hit = p.dataset.f === nid || p.dataset.t === nid;
    if (hit) { nb.add(p.dataset.f); nb.add(p.dataset.t); }
    const sw = Number(p.dataset.sw) || 1.4;
    p.setAttribute('stroke-width', String(on && hit ? +(sw * 1.8).toFixed(2) : sw));
    p.setAttribute('opacity', on ? (hit ? '1' : dim) : '1');
    p.style.filter = on && hit ? glow : '';
  });
  [...svg.querySelectorAll('g.kb-dn')].forEach((g) => {
    const hit = nb.has(g.dataset.n);
    g.setAttribute('opacity', on
      ? (hit ? '1' : dim)
      : (g.dataset.mounted === '1' ? '1' : '0.45'));
    g.style.filter = on && hit ? glow : '';
  });
}

/** 依赖图交互绑定：拖拽平移 / 滚轮缩放 / 双击复位 / 悬停高亮上下游 */
function bindKbDepView(body) {
  const svg = body.querySelector('svg');
  const vp = body.querySelector('#kb-dv-vp');
  if (!svg || !vp) return;
  let scale = 1, tx = 0, ty = 0, drag = null;
  const apply = () => vp.setAttribute('transform', `translate(${tx} ${ty}) scale(${scale})`);
  svg.addEventListener('wheel', (e) => {
    e.preventDefault();
    const m = svg.getScreenCTM();
    if (!m) return;
    const pt = new DOMPoint(e.clientX, e.clientY).matrixTransform(m.inverse());
    const k = e.deltaY < 0 ? 1.15 : 1 / 1.15;
    const ns = Math.min(4, Math.max(0.2, scale * k));
    tx = pt.x - (pt.x - tx) * (ns / scale);
    ty = pt.y - (pt.y - ty) * (ns / scale);
    scale = ns;
    apply();
  }, { passive: false });
  svg.addEventListener('pointerdown', (e) => {
    drag = { x: e.clientX, y: e.clientY, tx, ty };
    svg.setPointerCapture(e.pointerId);
    svg.style.cursor = 'grabbing';
  });
  svg.addEventListener('pointermove', (e) => {
    if (!drag) return;
    tx = drag.tx + (e.clientX - drag.x);
    ty = drag.ty + (e.clientY - drag.y);
    apply();
  });
  const endDrag = () => { drag = null; svg.style.cursor = 'grab'; };
  svg.addEventListener('pointerup', endDrag);
  svg.addEventListener('pointercancel', endDrag);
  svg.addEventListener('dblclick', () => { scale = 1; tx = 0; ty = 0; apply(); });

  // 悬停高亮：该库的依赖（出边目标）与被依赖（入边来源）双向邻居。
  // 语义（颜色/箭头/虚线/双色）一律不动，只叠加强调，实现见 kbDepHighlight。
  const setHl = (nid, on) => kbDepHighlight(svg, nid, on);
  [...svg.querySelectorAll('g.kb-dn')].forEach((g) => {
    g.addEventListener('pointerenter', () => setHl(g.dataset.n, true));
    g.addEventListener('pointerleave', () => setHl(g.dataset.n, false));
  });
}

async function paintKbDepView() {
  const body = $('#kb-depview-body');
  if (!body) return;
  if (!KB.depRows) {
    body.innerHTML = '<p class="flow-note" style="padding:14px">依赖判定加载中……</p>';
    try {
      // 判定在服务端读快照（与 tools/kb_depend_audit.py 同口径），毫秒级返回
      const j = await fetch('/api/v1/kbases/depend').then((x) => x.json());
      if (!j || !j.ok || !j.data) throw new Error((j && j.error) || 'HTTP error');
      KB.depRows = j.data;
    } catch (e) {
      // 旧服务端没有该接口：只剩库清单，画节点、不画线（登记声明不是依赖）
      try {
        const r = await kbSvcCall('kbase.list', {});
        KB.depRows = (r.payload || []).filter((x) => typeof x === 'object' && x.id != null);
      } catch (e2) {
        body.innerHTML = `<p class="flow-note" style="padding:14px;color:var(--danger)">依赖数据加载失败：${esc(e2.message)}</p>`;
        return;
      }
    }
  }
  paintKbDepLegend(KB.depRows);
  body.innerHTML = kbDepGraphSVG(KB.depRows);
  bindKbDepView(body);
}

/** 加载知识库详情（按 id 缓存，切换不重复请求） */
function loadKbDetail(id) {
  const key = String(id);
  if (!KB.cache.has(key)) {
    const p = DataSource.get('/kbases/' + encodeURIComponent(key)).catch((err) => {
      KB.cache.delete(key);
      throw err;
    });
    KB.cache.set(key, p);
  }
  return KB.cache.get(key);
}

function bindKbUiOnce() {
  if (KB.uiBound) return;
  KB.uiBound = true;

  $$('#kb-modes .kb-mode').forEach((b) => b.addEventListener('click', () => {
    KB.mode = b.dataset.kmode;
    $$('#kb-modes .kb-mode').forEach((x) => x.classList.toggle('is-active', x === b));
    paintKbMain();
  }));

  let searchTimer = 0;
  $('#kb-search').addEventListener('input', () => {
    clearTimeout(searchTimer);
    searchTimer = setTimeout(paintKbTable, 80);
  });

  const listQ = $('#kb-list-q');
  if (listQ) {
    let listTimer = 0;
    listQ.addEventListener('input', () => {
      clearTimeout(listTimer);
      listTimer = setTimeout(() => {
        KB.listQuery = (listQ.value || '').trim().toLowerCase();
        paintKbList();
      }, 50);
    });
  }

  $('#kb-depview').onclick = () => {
    KB.depView = !KB.depView;
    $('#kb-depview').classList.toggle('is-active', KB.depView);
    paintKbMain();
  };

  // 侧栏单容器事件委托 + 悬停预取（消除 191 节点重复绑定与全列表重绘）
  const kbListEl = $('#kb-list');
  kbListEl.addEventListener('click', (ev) => {
    const item = ev.target.closest('.kb-item[data-id]');
    if (item && item.dataset.id) selectKb(item.dataset.id);
  });
  let hoverTimer = 0;
  kbListEl.addEventListener('pointerover', (ev) => {
    const item = ev.target.closest('.kb-item[data-id]');
    if (!item || !item.dataset.id) return;
    const tid = item.dataset.id;
    if (KB.cache.has(String(tid))) return;
    clearTimeout(hoverTimer);
    hoverTimer = setTimeout(() => { loadKbDetail(tid).catch(() => { }); }, 90);
  });

  // 单元表事件委托 + 滚动触底自动续载
  const tbl = $('#kb-table');
  tbl.addEventListener('click', (ev) => {
    const more = ev.target.closest('tr.kb-table-more');
    if (more) { appendKbTableChunk(); return; }
    const tr = ev.target.closest('tr[data-ridx]');
    if (!tr) return;
    const e = KB.tableRows[Number(tr.dataset.ridx)];
    if (e) showKbDetail(e);
  });
  const tblPane = $('#kb-table-pane');
  tblPane.addEventListener('scroll', () => {
    if (KB.tableShown >= KB.tableRows.length) return;
    if (tblPane.scrollTop + tblPane.clientHeight >= tblPane.scrollHeight - 160) {
      appendKbTableChunk();
    }
  });
}

async function renderKBase(forceReload) {
  bindKbUiOnce();
  const list = $('#kb-list');
  if (forceReload || !KB.bases.length) {
    try {
      KB.bases = await DataSource.get('/kbases');
    } catch (e) {
      list.innerHTML = `<p class="flow-note" style="padding:14px;color:var(--danger)">${esc(e.message)}</p>`;
      return;
    }
  }
  if (!KB.bases.length) {
    list.innerHTML = '<p class="flow-note" style="padding:14px">未发现知识库</p>';
    return;
  }

  const pickId = (KB.current && KB.bases.some((b) => String(b.id) === String(KB.current)))
    ? KB.current : KB.bases[0].id;
  KB.current = pickId;
  // 先立即渲染左侧知识库列表，再异步加载右侧单库详情
  paintKbList();
  await selectKb(pickId);
}

/** 侧栏知识库清单（支持即时过滤，切换选中仅 O(1) 切换 class 不重建列表） */
function paintKbList() {
  const KIND_LABEL = { units: '单元库', solution: '方案库', obsidian: '知识域', files: '文件' };
  const q = KB.listQuery || '';
  const shown = q
    ? KB.bases.filter((b) => String(b.name || '').toLowerCase().includes(q)
      || String(b.id || '').toLowerCase().includes(q)
      || String(b.dir || '').toLowerCase().includes(q))
    : KB.bases;
  if (!shown.length) {
    $('#kb-list').innerHTML = '<p class="flow-note" style="padding:14px">无匹配知识库</p>';
    return;
  }
  $('#kb-list').innerHTML = shown.map((b) =>
    `<div class="kb-item${String(b.id) === String(KB.current) ? ' is-active' : ''}" data-id="${esc(b.id)}">` +
    `<b>${esc(b.name)}</b><span>${b.unitCount} 项 · ${fmtSize(b.totalSize)}</span>` +
    `<i>${KIND_LABEL[b.kind] || esc(b.kind)}</i></div>`).join('');
}

function syncKbListActive(id) {
  const box = $('#kb-list');
  if (!box) return;
  const cur = String(id);
  box.querySelectorAll('.kb-item.is-active').forEach((el) => {
    if (el.dataset.id !== cur) el.classList.remove('is-active');
  });
  const target = [...box.querySelectorAll('.kb-item[data-id]')].find((el) => el.dataset.id === cur);
  if (target) target.classList.add('is-active');
}

/** 选中知识库 → 拉详情 → 按当前模式渲染右侧 */
async function selectKb(id) {
  KB.current = id;
  syncKbListActive(id);
  $('#kb-title').textContent = '加载中……';
  try {
    const d = await loadKbDetail(id);
    if (String(KB.current) !== String(id)) return; // 快速连点时丢弃过期响应
    KB.detail = d;
    KB.entries = d.entries || [];
    if (d.names) for (const [si, nm] of Object.entries(d.names))
      if (nm && !KB_SI_NAME_CACHE.has(Number(si))) KB_SI_NAME_CACHE.set(Number(si), nm);
    if (d.stale) setTimeout(() => { if (String(KB.current) === String(id)) { KB.cache.delete(String(id)); selectKb(id); } }, 15000);
    const edgeNote = d.stats && d.stats.edges ? ` · ${d.stats.edges} 条引用` : '';
    $('#kb-title').textContent = `${d.name} — ${KB.entries.length} 项${edgeNote}`;
  } catch (e) {
    KB.detail = null;
    KB.entries = [];
    $('#kb-title').textContent = '加载失败：' + e.message;
  }
  paintKbMain();
}

function paintKbMain() {
  const dep = !!KB.depView;
  $('#kb-depview-pane').hidden = !dep;
  const isGraph = !dep && KB.mode === 'graph';
  const isCat = !dep && KB.mode === 'category';
  const isLc = !dep && KB.mode === 'lifecycle';
  $('#kb-graph-pane').hidden = !isGraph;
  const catPane = $('#kb-category-pane');
  if (catPane) catPane.hidden = !isCat;
  const lcPane = $('#kb-lifecycle-pane');
  if (lcPane) lcPane.hidden = !isLc;
  $('#kb-table-pane').hidden = dep || isGraph || isCat || isLc;
  $('#kb-detail').hidden = true;
  if (dep) { paintKbDepView(); return; }
  if (isCat) { paintKbCategory(); return; }
  if (isLc) { paintKbLifecycle(); return; }
  if (isGraph) paintKbGraph(); else paintKbTable();
}

/** 范畴视图：直读各库 CategoryInfo（/kbases/categories），并支持在线界限裁决 */
async function paintKbCategory() {
  const body = $('#kb-category-body');
  if (!body) return;
  if (!KB.categories) {
    body.innerHTML = '<p class="flow-note" style="padding:14px">范畴信息加载中……</p>';
    try {
      KB.categories = await DataSource.get('/kbases/categories');
    } catch (e) {
      body.innerHTML = `<p class="flow-note" style="padding:14px;color:var(--danger)">范畴信息加载失败：${esc(e.message)}</p>`;
      return;
    }
  }
  const items = (KB.categories && KB.categories.items) || [];
  const cur = KB.bases.find((b) => String(b.id) === String(KB.current)) || {};
  const det = KB.detail || {};
  const keys = [cur.id, cur.name, det.name, det.dir, cur.dir].filter((x) => x != null).map(String);
  const it = items.find((x) => keys.includes(String(x.entry)) || keys.includes(x.name) || keys.includes(x.dir));
  if (!it || !it.categorySI) {
    KB.catEntry = null;
    body.innerHTML = `<p class="flow-note" style="padding:14px">本库尚未建立自身范畴认识（全仓已建立 ${KB.categories.categorized || 0} / ${KB.categories.total || items.length}）</p>`;
    return;
  }
  const sv = it.providedServices || {}, bp = it.boundaryPolicy || {}, sc = it.conceptScope || {};
  const chips = (arr) => (arr || []).map((s) => `<code style="margin:2px">${esc(s)}</code>`).join(' ') || '<i>无</i>';
  const del = Object.entries(bp.delegatedTo || {}).map(([k, v]) => `<li><b>${esc(k)}</b> — ${esc(v)}</li>`).join('') || '<li><i>无</i></li>';
  body.innerHTML = `
    <div class="detail-panel" style="position:static;display:block">
      <h3>${esc(it.name)} <small>(${esc(it.dir)} · entry ${it.entry} · CategoryInfo SI ${it.categorySI}${it.verified ? ' · ✅ 已核定' : ' · ⚠ 未核定'})</small></h3>
      <p><b>范畴域：</b><code>${esc(it.domain)}</code></p>
      <p>${esc(it.doc)}</p>
      <p><b>概念疆界：</b>${esc(sc.summary || '')}</p>
      <p><b>核心类型：</b>${chips(sc.coreTypes)}</p>
      <p><b>核心质性：</b>${chips(sc.coreQualities)}</p>
      <p><b>供给模式：</b><code>${esc(sv.serviceMode || '')}</code></p>
      <p><b>导出原语：</b>${chips(sv.exportedMaps)}</p>
      <p><b>归档方案：</b>${chips(sv.ownedSolutions)}</p>
      <p><b>受理判据：</b>${esc(bp.inScope || '')}</p>
      <p><b>越界排除：</b>${chips(bp.outOfScope)}</p>
      <p><b>协同委派：</b></p><ul>${del}</ul>
      <p><b>拒绝规则：</b>${esc(bp.rejectRule || '')}</p>
    </div>`;
  KB.catEntry = it.entry;
  $('#kb-cat-verdict').textContent = '';
  $('#kb-cat-check').onclick = async () => {
    const q = ($('#kb-cat-q').value || '').trim();
    if (!q || !KB.catEntry) return;
    const out = $('#kb-cat-verdict');
    out.textContent = '裁决中……';
    try {
      const r = await DataSource.get(`/kbases/category-check?entry=${KB.catEntry}&query=${encodeURIComponent(q)}`);
      const lbl = { 1: '✅ 范畴内受理', 2: '↪ 越界协同委派', 0: '⛔ 越界拒绝' }[r.verdict];
      out.textContent = `${lbl || r.verdictLabel}（verdict=${r.verdict}${r.delegateEntry ? '，委派 entry=' + r.delegateEntry : ''}）· ${r.reason || ''}`;
    } catch (e) { out.textContent = '裁决失败：' + e.message; }
  };
}

/** 知识库生命周期与扩展名录管理面板（对接 8 大生命周期核心库与 /kbases/lifecycle） */
function setKbLcMsg(text, isErr) {
  const el = $('#kb-lc-msg');
  if (!el) return;
  el.style.color = isErr ? 'var(--danger)' : '';
  el.textContent = text || '';
}

function syncKbLcSelectedBadge() {
  const badge = $('#kb-lc-cur-badge');
  if (!badge) return;
  const entries = (KB.lifecycle && KB.lifecycle.entries) || [];
  const hit = entries.find((x) => x.kbId === KB.lcSelected);
  if (!hit) {
    badge.textContent = '未选中条目';
    return;
  }
  badge.textContent = `${hit.kbId} · ${hit.name} (${hit.isSeed ? '种子' : '动态'} · ${hit.isMounted ? '已挂载' : '未挂载'} · rev ${hit.rev})`;
}

function paintKbLifecycleRows() {
  const tbl = $('#kb-lc-table');
  if (!tbl || !KB.lifecycle) return;
  const tbody = tbl.querySelector('tbody');
  if (!tbody) return;
  const q = (($('#kb-lc-filter') && $('#kb-lc-filter').value) || '').trim().toLowerCase();
  const scope = ($('#kb-lc-scope') && $('#kb-lc-scope').value) || 'all';
  const all = KB.lifecycle.entries || [];
  const filtered = all.filter((e) => {
    if (scope === 'seed' && !e.isSeed) return false;
    if (scope === 'dynamic' && e.isSeed) return false;
    if (scope === 'mounted' && !e.isMounted) return false;
    if (scope === 'unmounted' && e.isMounted) return false;
    if (scope === 'unlocalized' && e.isLocalized) return false;
    if (!q) return true;
    return e.kbId.toLowerCase().includes(q)
      || e.name.toLowerCase().includes(q)
      || String(e.anchorUid).includes(q)
      || (e.evalDomain || '').toLowerCase().includes(q)
      || (e.evalKeywords || '').toLowerCase().includes(q)
      || (e.evalSummary || '').toLowerCase().includes(q);
  });
  const cntEl = $('#kb-lc-count');
  if (cntEl) cntEl.textContent = `${filtered.length} / ${all.length} 库`;

  tbody.innerHTML = filtered.map((e) => {
    const active = e.kbId === KB.lcSelected ? ' style="background:rgba(242,169,59,0.09)"' : '';
    const seedTag = e.isSeed
      ? '<span class="pill pill-accent" title="驻留 KRS_Base/65558.txt 静态种子，受卸载保护">静态种子</span>'
      : '<span class="pill" title="驻留 kb_catalog.json 动态扩展名录">动态扩展</span>';
    const stateTag = !e.isLocalized
      ? '<span style="color:var(--amber)">⬇ 未本地化</span>'
      : (e.isMounted
        ? `<span style="color:#69db7c">● 已挂载${e.contextSI ? ' ctx=' + e.contextSI : ''}</span>`
        : '<span style="opacity:.7">○ 已卸载</span>');
    const shaShort = e.manifestSha256 ? e.manifestSha256.slice(0, 10) : '—';
    const depNote = `${(e.dependKBIds || []).length} 依赖 / ${e.activeRefCount || 0} 被引`;
    const loadBtn = e.isMounted ? '' : `<button class="ws-btn ws-btn-small" type="button" data-lc-act="load" data-kbid="${esc(e.kbId)}">加载</button> `;
    const unloadBtn = (!e.isSeed && e.isMounted)
      ? `<button class="ws-btn ws-btn-small" type="button" data-lc-act="unload" data-kbid="${esc(e.kbId)}">卸载</button> `
      : '';
    const verBtn = `<button class="ws-btn ws-btn-small" type="button" data-lc-act="version" data-kbid="${esc(e.kbId)}">版本</button>`;
    return `<tr data-kbid="${esc(e.kbId)}"${active}>`
      + `<td><b>${esc(e.kbId)}</b><br><small style="opacity:.78">${esc(e.name)} · uid ${e.anchorUid} · ${esc(e.isiOffsetHex || '')}</small></td>`
      + `<td>${seedTag}</td>`
      + `<td><code>${esc(e.loadProfile)}</code></td>`
      + `<td>${stateTag}</td>`
      + `<td><code>r${e.rev}</code> · ${esc(e.semver)}<br><small style="opacity:.65" title="${esc(e.manifestSha256)}">${esc(shaShort)}</small></td>`
      + `<td title="${esc((e.dependKBIds || []).join(', ') || '无上游依赖')}">${esc(depNote)}</td>`
      + `<td style="white-space:nowrap">${loadBtn}${unloadBtn}${verBtn}</td>`
      + '</tr>';
  }).join('');
}

async function refreshKbLifecycleAndSidebar(forceReload) {
  KB.lifecycle = await DataSource.get('/kbases/lifecycle' + (forceReload ? '?reload=1' : ''));
  try {
    KB.bases = await DataSource.get('/kbases');
    KB.depRows = null;
    paintKbList();
  } catch { /* 侧栏刷新失败不阻塞面板渲染 */ }
}

async function runKbLifecycleAction(body, formatMsg) {
  setKbLcMsg('正在执行 ' + (body.action || '') + ' ……', false);
  try {
    const r = await DataSource.post('/kbases/lifecycle', body);
    if (body.action !== 'specify' && body.action !== 'route') {
      await refreshKbLifecycleAndSidebar(true);
    } else if (body.action === 'route') {
      KB.lifecycle = await DataSource.get('/kbases/lifecycle');
    }
    paintKbLifecycleView();
    const isBizErr = (r && r.ok === 0) || (r && r.ok === false);
    setKbLcMsg(formatMsg ? formatMsg(r) : JSON.stringify(r), isBizErr);
  } catch (e) {
    setKbLcMsg('操作失败：' + e.message, true);
  }
}

function bindKbLifecycleOnce() {
  if (KB.lcBound) return;
  KB.lcBound = true;

  $('#kb-lc-refresh').onclick = async () => {
    setKbLcMsg('正在刷新名录……', false);
    try {
      await refreshKbLifecycleAndSidebar(true);
      paintKbLifecycleView();
      setKbLcMsg('名录已同步刷新。', false);
    } catch (e) { setKbLcMsg('刷新失败：' + e.message, true); }
  };

  $('#kb-lc-filter').addEventListener('input', paintKbLifecycleRows);
  $('#kb-lc-scope').addEventListener('change', paintKbLifecycleRows);

  $('#kb-lc-spec-btn').onclick = () => {
    const q = ($('#kb-lc-spec-q').value || '').trim();
    if (!q) { setKbLcMsg('请输入待指明的知识库 ID、名称或特征描述', true); return; }
    runKbLifecycleAction({ action: 'specify', query: q, mode: 'AILlmSelect' }, (r) => {
      if (r.ok && r.kbId) {
        KB.lcSelected = r.kbId;
        syncKbLcSelectedBadge();
        paintKbLifecycleRows();
        return `指明命中：${r.kbId}（${r.name}）· 评分=${r.score} · 档位=${r.loadProfile} · ${r.isMounted ? '已挂载' : '未挂载'}`;
      }
      return `未匹配到候选知识库（输入：${q}）`;
    });
  };

  $('#kb-lc-load-btn').onclick = () => {
    const q = ($('#kb-lc-spec-q').value || '').trim() || KB.lcSelected;
    if (!q) { setKbLcMsg('请输入目标描述或先在表中选中一个知识库', true); return; }
    runKbLifecycleAction({ action: 'load', query: q, mode: 'AILlmSelect' }, (r) => {
      if (r.kbId) KB.lcSelected = r.kbId;
      syncKbLcSelectedBadge();
      paintKbLifecycleRows();
      const plan = (r.planOrder || []).join(' → ');
      const loaded = (r.loadedKBs || []).length ? `新挂载 [${r.loadedKBs.join(', ')}]` : '已在挂载态（幂等跳过）';
      return `[code=${r.code}] 目标 ${r.kbId}（${r.loadProfile || ''}）· ${loaded}${plan ? ' · 拓扑序：' + plan : ''} · ${r.summary || ''}`;
    });
  };

  $('#kb-lc-route-save').onclick = () => {
    runKbLifecycleAction({
      action: 'route',
      primaryChannel: $('#kb-lc-primary').value,
      gitRepoUrl: ($('#kb-lc-git-url').value || '').trim(),
      serverEndpoint: ($('#kb-lc-srv-ep').value || '').trim(),
      gitEnabled: $('#kb-lc-git-en').checked,
      serverEnabled: $('#kb-lc-srv-en').checked,
    }, (r) => `双源路由已保存：主源=${r.primaryChannel}，备源=${r.fallbackChannel}（Git=${r.gitEnabled ? '开' : '关'}，服务器=${r.serverEnabled ? '开' : '关'}）`);
  };

  $('#kb-lc-pull-roster').onclick = () => {
    runKbLifecycleAction({ action: 'pull', rosterOnly: true }, (r) =>
      `[code=${r.code}] 远端名录同步：通道=${r.channelUsed || '无'}${r.priorityInverted ? '（触发优先级反转切备源）' : ''} · ${r.summary || ''}`);
  };

  $('#kb-lc-cur-load').onclick = () => {
    if (!KB.lcSelected) { setKbLcMsg('请先在下方名录表中点击选择一个知识库', true); return; }
    runKbLifecycleAction({ action: 'load', kbId: KB.lcSelected, mode: 'DirectId' }, (r) =>
      `[code=${r.code}] 加载 ${r.kbId}：${(r.loadedKBs || []).length ? '新挂载 ' + r.loadedKBs.join(', ') : '已挂载'} · ${r.summary || ''}`);
  };

  $('#kb-lc-cur-unload').onclick = () => {
    if (!KB.lcSelected) { setKbLcMsg('请先在下方名录表中点击选择一个知识库', true); return; }
    const cascade = $('#kb-lc-cascade').checked;
    runKbLifecycleAction({ action: 'unload', kbId: KB.lcSelected, cascade }, (r) => {
      if (r.code === 403) return `[403 静态种子保护] ${r.kbId} 属于内核静态种子库（65558.txt），禁止运行期卸载`;
      if (r.code === 409) return `[409 被依赖拦截] ${r.kbId} 当前被 ${r.activeRefCount} 个已挂载库引用（如 ${r.firstDependent}），勾选「级联卸载」可逆序一并卸载`;
      return `[code=${r.code}] 卸载 ${r.kbId} 完成：共卸载 ${r.unloadedCount || 0} 个库 · ${r.summary || ''}`;
    });
  };

  $('#kb-lc-cur-pull').onclick = () => {
    if (!KB.lcSelected) { setKbLcMsg('请先在下方名录表中点击选择一个知识库', true); return; }
    runKbLifecycleAction({ action: 'pull', kbId: KB.lcSelected, rosterOnly: false }, (r) =>
      `[code=${r.code}] 单库拉取 ${r.kbId}：通道=${r.channelUsed || '无'}${r.priorityInverted ? '（优先级反转）' : ''} · rev=${r.rev || 0} · ${r.summary || ''}`);
  };

  $('#kb-lc-cur-vercheck').onclick = () => {
    if (!KB.lcSelected) { setKbLcMsg('请先在下方名录表中点击选择一个知识库', true); return; }
    runKbLifecycleAction({ action: 'version', kbId: KB.lcSelected, applyUpdate: false }, (r) =>
      `[版本检测] ${r.kbId}：localRev=${r.localRev} vs remoteRev=${r.remoteRev} · 判定=${r.action || r.summary}（${r.summary || ''}）`);
  };

  $('#kb-lc-cur-verupd').onclick = () => {
    if (!KB.lcSelected) { setKbLcMsg('请先在下方名录表中点击选择一个知识库', true); return; }
    runKbLifecycleAction({ action: 'version', kbId: KB.lcSelected, applyUpdate: true }, (r) =>
      `[code=${r.code}] 版本更新 ${r.kbId}：updated=${r.updated ? '是' : '否'} · 当前 rev=${r.localRev}（${r.semver || ''}）· ${r.summary || ''}`);
  };

  $('#kb-lc-pub-btn').onclick = () => {
    if (!KB.lcSelected) { setKbLcMsg('请先在下方名录表中点击选择一个知识库', true); return; }
    const semver = ($('#kb-lc-semver').value || '').trim();
    runKbLifecycleAction({ action: 'publish', kbId: KB.lcSelected, semver, exportRemote: true }, (r) =>
      `[code=${r.code}] 发布登记 ${r.kbId}：uid=${r.anchorUid} · rev=${r.rev} · semver=${r.semver} · 远端导出=${r.exported ? '成功' : '跳过'} · sha=${(r.manifestSha256 || '').slice(0, 12)}`);
  };

  $('#kb-lc-table').addEventListener('click', (ev) => {
    const btn = ev.target.closest('button[data-lc-act]');
    const tr = ev.target.closest('tr[data-kbid]');
    if (tr && tr.dataset.kbid) {
      KB.lcSelected = tr.dataset.kbid;
      syncKbLcSelectedBadge();
      paintKbLifecycleRows();
    }
    if (!btn) return;
    ev.stopPropagation();
    const act = btn.dataset.lcAct;
    const kbId = btn.dataset.kbid;
    KB.lcSelected = kbId;
    syncKbLcSelectedBadge();
    if (act === 'load') $('#kb-lc-cur-load').click();
    else if (act === 'unload') $('#kb-lc-cur-unload').click();
    else if (act === 'version') $('#kb-lc-cur-vercheck').click();
  });
}

function paintKbLifecycleView() {
  const lc = KB.lifecycle;
  if (!lc) return;
  const entries = lc.entries || [];
  const dynCnt = Math.max(0, (lc.total || entries.length) - (lc.seeds || 0));
  $('#kb-lc-summary').textContent =
    `数据源：${lc.source || 'unknown'} · 总名录 ${lc.total || entries.length} 库（静态种子 ${lc.seeds || 0} + 动态扩展 ${dynCnt}）· 已本地化 ${lc.localized || 0} · 当前挂载 ${lc.mounted || 0}`;
  const rc = lc.routeConfig || {};
  if (rc.primaryChannel) $('#kb-lc-primary').value = rc.primaryChannel === 'server' ? 'server' : 'git';
  if (rc.gitRepoUrl != null && !$('#kb-lc-git-url').value) $('#kb-lc-git-url').value = rc.gitRepoUrl;
  if (rc.serverEndpoint != null && !$('#kb-lc-srv-ep').value) $('#kb-lc-srv-ep').value = rc.serverEndpoint;
  if (rc.gitEnabled != null) $('#kb-lc-git-en').checked = !!rc.gitEnabled;
  if (rc.serverEnabled != null) $('#kb-lc-srv-en').checked = !!rc.serverEnabled;

  // 若尚未选中条目，优先对齐左侧当前选中的知识库
  if (!KB.lcSelected && entries.length) {
    const cur = KB.bases.find((b) => String(b.id) === String(KB.current)) || {};
    const det = KB.detail || {};
    const keys = [cur.id, cur.name, det.name, det.dir, cur.dir].filter((x) => x != null).map(String);
    const match = entries.find((x) => keys.includes(x.kbId) || keys.includes(x.name) || keys.includes(String(x.anchorUid)));
    KB.lcSelected = match ? match.kbId : entries[0].kbId;
  }
  syncKbLcSelectedBadge();
  paintKbLifecycleRows();
}

async function paintKbLifecycle() {
  bindKbLifecycleOnce();
  if (!KB.lifecycle) {
    setKbLcMsg('正在加载知识库生命周期名录……', false);
    try {
      KB.lifecycle = await DataSource.get('/kbases/lifecycle');
      setKbLcMsg('', false);
    } catch (e) {
      setKbLcMsg('生命周期名录加载失败：' + e.message, true);
      return;
    }
  }
  paintKbLifecycleView();
}

/** 手册描述 → 图谱短标签：剥 `*` 锁标记，取首个分句，≤14 字 */
function kbDescShort(d) {
  if (!d) return '';
  let s = String(d).replace(/^\*\s*/, '').trim();
  const cut = s.search(/[：:，,。；;]/);
  if (cut > 0) s = s.slice(0, cut);
  return s.length > 14 ? s.slice(0, 13) + '…' : s;
}

/** 条目 + refs → 图谱节点/边；指向库外（或不存在的）引用落成 ghost 节点（跨库引用）。
 *  节点标签规则：ShowStream 意向性质料（显示名）优先；无名 → 手册描述短签；再兜底超索引。 */
function buildKbGraph(entries) {
  const names = (KB.detail && KB.detail.names) || {};
  const gdescs = (KB.detail && KB.detail.descs) || {};
  const nodes = entries.map((e) => ({
    id: String(e.id),
    label: e.name || kbDescShort(e.desc) ||
      (e.si != null ? String(e.si) : String(e.label || e.id)),
    kind: e.kind || 'unit',
    entry: e,
  }));
  const byId = new Map(nodes.map((n) => [n.id, n]));
  const edges = [];
  for (const e of entries) {
    for (const r of e.refs || []) {
      const t = String(r);
      if (t === String(e.id)) continue;
      if (!byId.has(t)) {
        const gname = names[t] || KB_SI_NAME_CACHE.get(Number(t)) || null;
        const gdesc = gdescs[t] || null;
        const ghost = {
          id: t, label: gname || kbDescShort(gdesc) || t, kind: 'ghost',
          // 数字引用仍可点出详情（跨库超索引）
          entry: { id: t, label: gname || t, name: gname, desc: gdesc, si: /^\d+$/.test(t) ? Number(t) : null, sub: '跨库引用' },
        };
        byId.set(t, ghost);
        nodes.push(ghost);
      }
      edges.push({ from: String(e.id), to: t });
    }
  }
  return { nodes, edges };
}

/** 图谱模式：力导向知识图谱（FlowDraw.forceGraph）
 *  跨库 ghost 节点名异步补——先按 SI 立即绘制，解析完成再重绘带名；
 *  svc 失败/超时绝不能让整张图谱画不出来（504 曾一度致全空）。 */
function drawKbGraph(canvas, note) {
  const ctx = canvas.getContext('2d');
  const { nodes, edges } = buildKbGraph(KB.entries);
  if (!nodes.length) {
    ctx.clearRect(0, 0, canvas.width, canvas.height);
    note.textContent = '该知识库暂无条目。';
    return;
  }
  note.textContent =
    `${nodes.length} 节点 · ${edges.length} 引用边 —— 边方向：本库单元 → 被引用单元；` +
    '虚线灰点＝指向其他知识库的目标（只显示出向引用）。拖动节点邻居跟随，拖拽平移 / 滚轮缩放，双击空白复位。';
  FlowDraw.forceGraph(canvas, { nodes, edges }, {
    onSelect: (n) => showKbDetail(n.entry || { id: n.id, label: n.label }),
  });
}

function paintKbGraph() {
  const canvas = $('#kb-canvas');
  const note = $('#kb-graph-note');
  drawKbGraph(canvas, note);
  const detNames = (KB.detail && KB.detail.names) || {};
  const detDescs = (KB.detail && KB.detail.descs) || {};
  const ghosts = new Set();
  const ids = new Set(KB.entries.map((e) => String(e.id)));
  for (const e of KB.entries) {
    for (const r of e.refs || []) {
      const k = String(r);
      if (!ids.has(k) && /^\d+$/.test(k)) {
        const si = Number(k);
        // 服务端按需详情已携带跨库 ghost 的名称或手册短签时，无需额外发请求或二次重绘
        if (!detNames[k] && !detDescs[k] && !KB_SI_NAME_CACHE.has(si)) ghosts.add(si);
      }
    }
  }
  if (!ghosts.size) return;
  Promise.allSettled([...ghosts].map((si) => kbResolveSiName(si)))
    .then(() => { if (!canvas.closest('body')) return; drawKbGraph(canvas, note); })
    .catch(() => { });
}

const KB_TABLE_CHUNK = 160;
function kbTableRowHtml(e, idx) {
  const nm = e.name || kbDescShort(e.desc) || e.label;
  return `<tr data-ridx="${idx}">` +
    `<td${nm !== e.label ? ` title="${esc(e.label)}"` : ''}>${esc(nm)}</td>` +
    `<td class="${e.kind === 'known' ? 'tag-known' : ''}"${e.desc ? ` title="${esc(e.desc)}"` : ''}>${esc(e.desc || e.sub || '—')}</td>` +
    `<td>${fmtSize(e.size)}</td>` +
    `<td>${esc(e.path || '—')}</td></tr>`;
}

function appendKbTableChunk() {
  const tbody = $('#kb-table tbody');
  if (!tbody) return;
  const moreRow = tbody.querySelector('tr.kb-table-more');
  if (moreRow) moreRow.remove();
  const start = KB.tableShown;
  const end = Math.min(KB.tableRows.length, start + KB_TABLE_CHUNK);
  if (start < end) {
    let html = '';
    for (let i = start; i < end; i++) html += kbTableRowHtml(KB.tableRows[i], i);
    tbody.insertAdjacentHTML('beforeend', html);
    KB.tableShown = end;
  }
  if (KB.tableShown < KB.tableRows.length) {
    const rem = KB.tableRows.length - KB.tableShown;
    tbody.insertAdjacentHTML('beforeend',
      `<tr class="kb-table-more"><td colspan="4">↓ 滚动或点击继续加载剩余 ${rem} 条（已渲染 ${KB.tableShown} / ${KB.tableRows.length}）</td></tr>`);
  }
}

/** 单元表模式：名称/说明/大小/路径，搜索过滤 + 渐进分块渲染（2000+ 条目 <3ms 首屏上屏） */
function paintKbTable() {
  const q = ($('#kb-search').value || '').trim().toLowerCase();
  const rows = !q ? KB.entries : KB.entries.filter((e) =>
    String(e.label).toLowerCase().includes(q)
    || String(e.id).toLowerCase().includes(q)
    || String(e.name || '').toLowerCase().includes(q)
    || String(e.desc || '').toLowerCase().includes(q)
    || String(e.sub || '').toLowerCase().includes(q)
    || String(e.path || '').toLowerCase().includes(q));

  KB.tableRows = rows;
  KB.tableShown = 0;
  const tbody = $('#kb-table tbody');
  tbody.innerHTML = '';
  if (!rows.length) {
    tbody.innerHTML = '<tr><td colspan="4">无匹配条目</td></tr>';
  } else {
    appendKbTableChunk();
  }
  $('#kb-count').textContent = `显示 ${rows.length} / 共 ${KB.entries.length}`;
}

/** 质料值 → 展示文本：SI 引用解名 / GBK 文本 / 空元素 / 原始字节十六进制 */
function materialText(m) {
  if (!m) return '—';
  if (m.type === 'empty') return '∅ 空元素';
  if (m.type === 'si') return `→ SI ${m.si}${m.name ? ` · ${m.name}` : ''}`;
  if (m.type === 'text') return m.text;
  if (m.type === 'raw') return `[${m.size}B] ${m.hex}`;
  return m.hex || '—';
}

/** 意向性序偶表格：质性（SI/名称）→ 质料 */
function pairsTable(pairs) {
  if (!pairs || !pairs.length) return '<p class="hexline" style="margin-top:8px;color:var(--ink-faint)">未解析到意向性序偶</p>';
  return '<table class="kb-pairs"><tbody>' + pairs.map((p) => {
    const q = p.qSI != null
      ? `<b>${esc(p.qName || '')}</b><i>${p.qSI}</i>`
      : `<b class="hexline">${esc(p.qHex)}</b><i>原始</i>`;
    const mt = materialText(p.m);
    const isText = p.m && p.m.type === 'text';
    return `<tr><td class="kp-q">${q}</td><td class="kp-m${isText ? '' : ' hexline'}">${esc(mt)}</td></tr>`;
  }).join('') + '</tbody></table>';
}

/** kbase.object 线协议 pairs → 展示序偶：bytes 质料 v 为 base64（还原字节后 UTF-8/GBK 自判） */
const kbUtf8s = typeof TextDecoder !== 'undefined' ? new TextDecoder('utf-8', { fatal: true }) : null;
const kbGbk = typeof TextDecoder !== 'undefined' ? new TextDecoder('gbk') : null;
function kbDecodeBytes(b64) {
  const u8 = Uint8Array.from(atob(b64 || ''), (c) => c.charCodeAt(0));
  if (!u8.length) return { type: 'empty' };
  const printable = [...u8].every((x) => x === 0 || x >= 0x20);
  if (printable) {
    let t = '';
    try { t = kbUtf8s.decode(u8); } catch { t = kbGbk ? kbGbk.decode(u8) : ''; }
    t = t.replace(/\0+$/, '');
    if (t.trim()) return { type: 'text', text: t };
  }
  return {
    type: 'raw', size: u8.length,
    hex: [...u8.subarray(0, 48)].map((x) => x.toString(16).padStart(2, '0')).join('') + (u8.length > 48 ? '…' : ''),
  };
}
function kbAdaptPairs(pairs) {
  return (pairs || []).map((p) => {
    const m = p.m || {};
    return {
      qSI: p.q != null ? Number(p.q) : null, qName: null,
      m: m.t === 'si' ? { type: 'si', si: Number(m.v) }
        : m.t === 'bytes' ? kbDecodeBytes(m.v)
        : m.v ? { type: 'text', text: String(m.v) } : { type: 'empty' },
    };
  });
}

/** 详情面板：显示由该节点发起的所有意向性（质性→质料序偶），支持一键折叠与关闭 */
async function showKbDetail(e) {
  const box = $('#kb-detail');
  box.hidden = false;
  box.classList.remove('is-collapsed');
  if (!e) { box.innerHTML = '<h3>无条目信息</h3>'; return; }

  // 超索引单元：优先用条目内嵌 pairs；service 模式走 kbase.object 实时读
  // （bytes 质料零损失还原）；兜底 /superindex/:id 静态文件解析。
  let pairs = e.pairs;
  let name = e.name;
  const desc = e.desc || ((KB.detail && KB.detail.descs) || {})[String(e.si != null ? e.si : e.id)] || null;
  let meta = e.path ? `路径 <b>${esc(e.path)}</b>` : '跨库引用';
  const ctx = KB.detail && KB.detail.context != null ? Number(KB.detail.context) : null;
  if (e.si != null && (!pairs || pairs.length === 0)) {
    box.innerHTML = '<h3>读取中……</h3>';
    if (ctx != null) {
      try {
        const d = await DataSource.get(`/kbases/object?context=${ctx}&si=${e.si}`);
        pairs = kbAdaptPairs(d.pairs);
        name = name || d.name;
        meta = `路径 <b>context:${ctx}</b> ｜ 大小 ${fmtSize(d.size)}`;
      } catch { /* svc 失败 → 文件解析兜底 */ }
    }
    if (!pairs) {
      try {
        const d = await DataSource.get(`/superindex/${e.si}`);
        pairs = d.pairs;
        name = name || d.name;
        meta = `路径 <b>${esc(d.path)}</b> ｜ 大小 ${fmtSize(d.size)}`;
      } catch { /* 落到现有信息展示 */ }
    }
  }
  await kbEnrichPairs(pairs);          // 跨库引用补 ShowStream 名
  const siTxt = e.si != null ? `SI ${e.si}` : esc(e.id);
  box.innerHTML =
    `<div class="kb-detail-head">` +
      `<h3>${siTxt}${name ? ` · ${esc(name)}` : ''}</h3>` +
      `<span class="panel-head-actions">` +
        `<button class="qa-fold-btn" type="button" data-kb-det-act="fold" aria-expanded="true">▾ 收起详情</button>` +
        `<button class="qa-fold-btn qa-fold-icon" type="button" data-kb-det-act="close" title="关闭详情栏">✕</button>` +
      `</span>` +
    `</div>` +
    `<div class="kb-detail-body">` +
      `<p class="hexline">${meta} ｜ 意向性序偶 ${(pairs || []).length} 对</p>` +
      (desc ? `<p class="kb-desc">${esc(desc)}</p>` : '') +
      pairsTable(pairs) +
    `</div>`;
  const foldBtn = box.querySelector('[data-kb-det-act="fold"]');
  const closeBtn = box.querySelector('[data-kb-det-act="close"]');
  if (foldBtn) {
    foldBtn.onclick = () => {
      const folded = box.classList.toggle('is-collapsed');
      foldBtn.textContent = folded ? '▸ 展开详情' : '▾ 收起详情';
      foldBtn.classList.toggle('is-folded', folded);
      foldBtn.setAttribute('aria-expanded', String(!folded));
      window.dispatchEvent(new Event('resize'));
    };
  }
  if (closeBtn) {
    closeBtn.onclick = () => {
      box.hidden = true;
      box.classList.remove('is-collapsed');
      window.dispatchEvent(new Event('resize'));
    };
  }
}

/** ── 03 解决方案（侧栏方案库 + 右侧 .lan 源码 / 底部浮动 .pi 参数表） ── */

const SOL = {
  libs: [],           // [{id,name,open,stems:[]}]
  current: null,      // {libId, stem}
  curPi: null,        // 当前方案的参数表 {file, rows[][]}
  piOpen: false,      // 底部浮动参数表展开状态
  open: new Map(),    // libId -> 展开态（跨 renderSolutions 刷新记忆）
  uiBound: false,     // 侧栏委托与筛选事件是否已绑定
  query: '',          // 方案/知识库检索词
  expandAll: false,   // 全展/全收切换态
  pairInflight: new Map(), // stemLower -> Promise<{lan,pi}>
};

function syncSolFoldBtn() {
  const btn = $('#sol-fold-all');
  if (!btn) return;
  const anyClosed = SOL.libs.some((l) => !l.open);
  SOL.expandAll = !anyClosed;
  btn.textContent = SOL.expandAll ? '全收' : '全展';
}

function bindSolUiOnce() {
  if (SOL.uiBound) return;
  SOL.uiBound = true;

  const qInput = $('#sol-filter-q');
  if (qInput) {
    let qTimer = 0;
    qInput.addEventListener('input', () => {
      clearTimeout(qTimer);
      qTimer = setTimeout(() => {
        SOL.query = (qInput.value || '').trim().toLowerCase();
        paintSolList();
      }, 60);
    });
  }

  const foldBtn = $('#sol-fold-all');
  if (foldBtn) {
    foldBtn.addEventListener('click', () => {
      const nextOpen = !SOL.expandAll;
      SOL.expandAll = nextOpen;
      for (const lib of SOL.libs) {
        lib.open = nextOpen;
        SOL.open.set(lib.id, nextOpen);
      }
      paintSolList();
    });
  }

  // 侧栏单容器事件委托：展开单个库只局部懒渲染该库子项，点选方案只切换 .is-active 不整表重绘
  const listEl = $('#sol-list');
  listEl.addEventListener('click', (ev) => {
    const head = ev.target.closest('.sol-lib-head[data-li]');
    if (head) {
      ev.stopPropagation();
      toggleSolLib(Number(head.dataset.li), head.closest('.sol-lib'));
      return;
    }
    const item = ev.target.closest('.sol-item[data-li][data-si]');
    if (item) {
      selectSolution(Number(item.dataset.li), Number(item.dataset.si));
    }
  });

  let hoverTimer = 0;
  listEl.addEventListener('pointerover', (ev) => {
    const item = ev.target.closest('.sol-item[data-li][data-si]');
    if (!item) return;
    const lib = SOL.libs[Number(item.dataset.li)];
    const g = lib && lib.stems[Number(item.dataset.si)];
    if (!g || ((g.lan == null || g.lan.source != null) && (g.pi == null || g.pi.source != null))) return;
    clearTimeout(hoverTimer);
    hoverTimer = setTimeout(() => { loadSolPair(g).catch(() => { }); }, 80);
  });
}

/** /solutions 平铺清单 → 按"归属知识库"分组，默认仅展开当前选中组（懒加载其余组 DOM） */
async function renderSolutions(forceReload) {
  bindSolUiOnce();
  const list = $('#sol-list');
  if (!forceReload && SOL.libs.length && !SOL.libs.some((l) => l.id === '_pending')) {
    paintSolList();
    return;
  }
  try {
    const sols = await DataSource.get('/solutions');
    const stems = new Map();
    for (const s of sols) {
      const m = /^(.*)\.(lan|pi)$/i.exec(s.file);
      const stem = m ? m[1] : s.file;
      const ext = m ? m[2].toLowerCase() : '';
      if (!stems.has(stem)) stems.set(stem, { stem, lan: null, pi: null, modified: s.modified });
      const g = stems.get(stem);
      if (ext === 'lan') g.lan = s;
      else if (ext === 'pi') g.pi = s;
      if (s.modified) g.modified = s.modified;
    }
    const libs = new Map();
    for (const g of stems.values()) {
      const src = (g.pi && g.pi.base ? g.pi : g.lan) || null;
      const base = (g.pi && g.pi.base) || (g.lan && g.lan.base) || null;
      const ownerState = (src && src.ownerState) || 'ok';
      const dirTag = (g.lan && g.lan.dir) || (g.pi && g.pi.dir) || '.';
      const isCase = dirTag === 'cases' || dirTag.startsWith('cases/');
      const id = base ? base.baseId
        : isCase ? '_cases'
          : ownerState === 'pending' ? '_pending' : '_none';
      if (!libs.has(id)) {
        libs.set(id, {
          id,
          name: base ? base.baseName
            : isCase ? '用例脚本（未入库）'
              : ownerState === 'pending' ? '归属加载中…' : '未登记归属',
          open: SOL.open.has(id) ? SOL.open.get(id) : false,
          stems: [],
        });
      }
      libs.get(id).stems.push(g);
    }
    SOL.libs = [...libs.values()]
      .sort((a, b) => ((a.id === '_none' || a.id === '_pending') ? 1 : 0)
        - ((b.id === '_none' || b.id === '_pending') ? 1 : 0)
        || a.name.localeCompare(b.name, 'zh'));
    if (!SOL.libs.length) {
      list.innerHTML = '<p class="flow-note" style="padding:14px">未发现解决方案脚本</p>';
      return;
    }
    let pick = [0, 0];
    if (SOL.current) {
      const li = SOL.libs.findIndex((l) => l.id === SOL.current.libId);
      const si = li >= 0 ? SOL.libs[li].stems.findIndex((x) => x.stem === SOL.current.stem) : -1;
      if (si >= 0) pick = [li, si];
    }
    // 默认仅展开当前选中组（首屏侧栏 DOM 从 ~635 节点降至 ~100 节点，按需展开即刻填充）
    if (!SOL.open.has(SOL.libs[pick[0]].id)) {
      SOL.libs[pick[0]].open = true;
      SOL.open.set(SOL.libs[pick[0]].id, true);
    }
    paintSolList();
    if (libs.has('_pending') && !SOL._pendingTimer) {
      SOL._pendingTimer = setTimeout(() => {
        SOL._pendingTimer = null;
        renderSolutions(true);
      }, 2500);
    }
    await selectSolution(pick[0], pick[1]);
  } catch (e) {
    list.innerHTML = `<p class="flow-note" style="padding:14px;color:var(--danger)">${esc(e.message)}</p>`;
  }
}

function renderSolLibItemsHtml(lib, li, q) {
  const out = [];
  for (let si = 0; si < lib.stems.length; si++) {
    const g = lib.stems[si];
    if (q && !g.stem.toLowerCase().includes(q) && !lib.name.toLowerCase().includes(q)) continue;
    const tags = [g.lan ? '.lan' : null, g.pi ? '.pi' : null].filter(Boolean).join('+') || '文件';
    const on = SOL.current && SOL.current.libId === lib.id && SOL.current.stem === g.stem;
    const conf = (g.pi && g.pi.ownerConflicts) || (g.lan && g.lan.ownerConflicts) || null;
    const warn = conf && conf.length
      ? `<i style="color:var(--warn,#e8890c);font-style:normal;margin-left:4px" title="另有 ${conf.map((c) => `${c.baseName}（${c.via === 'archive' ? '档案' : '描述'}${c.inMerged ? '·合并存储' : ''}）`).join('、')} 也登记了该方案；归属按 archive > 描述 > 库角色优先级裁决">⚠${conf.length}</i>`
      : '';
    out.push(`<div class="sol-item${on ? ' is-active' : ''}" data-li="${li}" data-si="${si}">` +
      `<b>${esc(g.stem)}</b>${warn}<span>${tags}</span></div>`);
  }
  return out;
}

function toggleSolLib(li, libEl) {
  const lib = SOL.libs[li];
  if (!lib) return;
  lib.open = !lib.open;
  SOL.open.set(lib.id, lib.open);
  syncSolFoldBtn();
  if (!libEl) { paintSolList(); return; }
  const expBtn = libEl.querySelector('.sol-exp');
  const itemsEl = libEl.querySelector('.sol-lib-items');
  if (expBtn) expBtn.classList.toggle('is-open', lib.open);
  if (itemsEl) {
    if (lib.open && !itemsEl.dataset.rendered) {
      itemsEl.innerHTML = renderSolLibItemsHtml(lib, li, SOL.query).join('');
      itemsEl.dataset.rendered = '1';
    }
    itemsEl.hidden = !lib.open;
  }
}

function paintSolList() {
  const q = SOL.query || '';
  const blocks = [];
  for (let li = 0; li < SOL.libs.length; li++) {
    const lib = SOL.libs[li];
    const libNameHit = q ? lib.name.toLowerCase().includes(q) : false;
    let itemHtmlArr = null;
    if (q) {
      itemHtmlArr = renderSolLibItemsHtml(lib, li, libNameHit ? '' : q);
      if (!itemHtmlArr.length && !libNameHit) continue;
    }
    const isOpen = q ? true : !!lib.open;
    if (isOpen && !itemHtmlArr) itemHtmlArr = renderSolLibItemsHtml(lib, li, '');
    const countLabel = q && itemHtmlArr ? `${itemHtmlArr.length}/${lib.stems.length} 方案` : `${lib.stems.length} 方案`;
    blocks.push(
      `<div class="sol-lib" data-li="${li}">` +
      `<div class="sol-lib-head" data-li="${li}">` +
      `<button class="sol-exp${isOpen ? ' is-open' : ''}" type="button" aria-label="展开/收缩">▸</button>` +
      `<b>${esc(lib.name)}</b><span>${countLabel}</span></div>` +
      `<div class="sol-lib-items"${isOpen ? ' data-rendered="1"' : ' hidden'}>${isOpen ? itemHtmlArr.join('') : ''}</div></div>`
    );
  }
  $('#sol-list').innerHTML = blocks.length
    ? blocks.join('')
    : '<p class="flow-note" style="padding:14px">无匹配解决方案</p>';
  syncSolFoldBtn();
}

function syncSolListActive(li, si) {
  const listEl = $('#sol-list');
  if (!listEl) return;
  const lib = SOL.libs[li];
  if (!lib) return;
  let libEl = listEl.querySelector(`.sol-lib[data-li="${li}"]`);
  if (libEl && !lib.open) {
    lib.open = true;
    SOL.open.set(lib.id, true);
    const expBtn = libEl.querySelector('.sol-exp');
    const itemsEl = libEl.querySelector('.sol-lib-items');
    if (expBtn) expBtn.classList.add('is-open');
    if (itemsEl) {
      if (!itemsEl.dataset.rendered) {
        itemsEl.innerHTML = renderSolLibItemsHtml(lib, li, SOL.query).join('');
        itemsEl.dataset.rendered = '1';
      }
      itemsEl.hidden = false;
    }
    syncSolFoldBtn();
  }
  listEl.querySelectorAll('.sol-item.is-active').forEach((el) => el.classList.remove('is-active'));
  const target = listEl.querySelector(`.sol-item[data-li="${li}"][data-si="${si}"]`);
  if (target) target.classList.add('is-active');
}

/** 参数表源码 → 行数组（.pi 格式：名 类型 值 语境 登录态） */
function parsePiRows(src) {
  return src.split(/\r?\n/).map((l) => l.trim()).filter(Boolean)
    .map((l) => l.split(/\s+/));
}

/** 单次往返合并加载 .lan + .pi 源码（优先走 /solutions/source 内存缓存直出，兜底并发 /files/read） */
async function loadSolPair(g) {
  if (!g) return { lan: null, pi: null };
  const hasLanReady = !g.lan || g.lan.source != null;
  const hasPiReady = !g.pi || g.pi.source != null;
  if (hasLanReady && hasPiReady) {
    return { lan: g.lan ? g.lan.source : null, pi: g.pi ? g.pi.source : null };
  }
  const key = String(g.stem || '').toLowerCase();
  if (SOL.pairInflight.has(key)) return SOL.pairInflight.get(key);
  const p = (async () => {
    try {
      const d = await DataSource.get('/solutions/source?stem=' + encodeURIComponent(g.stem));
      if (d && (d.hasLan || d.hasPi)) {
        if (g.lan && d.lan != null) g.lan.source = d.lan;
        if (g.pi && d.pi != null) g.pi.source = d.pi;
        return { lan: g.lan ? g.lan.source : d.lan, pi: g.pi ? g.pi.source : d.pi };
      }
    } catch { /* 回退单文件并发读取 */ }
    const [lan, pi] = await Promise.all([solSourceOf(g, '.lan'), solSourceOf(g, '.pi')]);
    return { lan, pi };
  })().finally(() => { SOL.pairInflight.delete(key); });
  SOL.pairInflight.set(key, p);
  return p;
}

async function solSourceOf(g, ext) {
  const part = ext === '.lan' ? g && g.lan : g && g.pi;
  if (!part) return null;
  if (part.source != null) return part.source;
  const pair = await loadSolPair(g).catch(() => null);
  if (pair) {
    const picked = ext === '.lan' ? pair.lan : pair.pi;
    if (picked != null) return picked;
  }
  const dir = part.dir && part.dir !== '.' ? String(part.dir).replace(/\\/g, '/') + '/' : '';
  const rel = part.krsRel
    ? String(part.krsRel).replace(/\\/g, '/')
    : ((dir && !dir.startsWith('cases') && dir.includes('/'))
      ? dir + part.file
      : 'Data/KRS_Solution/' + dir + part.file);
  try {
    const d = await DataSource.get('/files/read?scope=krs&path=' + encodeURIComponent(rel));
    if (d && d.text != null) { part.source = d.text; return part.source; }
  } catch { /* 读不到按无源码处理 */ }
  return null;
}

async function selectSolution(li, si) {
  const lib = SOL.libs[li];
  const g = lib && lib.stems[si];
  if (!g) return;
  SOL.current = { libId: lib.id, stem: g.stem };
  syncSolListActive(li, si);

  const tags = [g.lan ? `.lan ${fmtSize(g.lan.size)}` : null, g.pi ? `.pi ${fmtSize(g.pi.size)}` : null]
    .filter(Boolean).join(' · ');
  $('#sol-title').textContent = `${g.stem} — ${tags} · ${fmtTime(g.modified)}`;

  const pane = $('#sol-pane');
  const alreadyCached = (!g.lan || g.lan.source != null) && (!g.pi || g.pi.source != null);
  if (!alreadyCached) {
    pane.innerHTML = '<p class="flow-note" style="padding:14px">加载脚本源码…</p>';
  }
  const { lan: lanSrc, pi: piSrc } = await loadSolPair(g);
  if (!SOL.current || SOL.current.stem !== g.stem) return;
  pane.innerHTML = lanSrc != null
    ? `<div class="sol-source hl">${LanToolkit.highlight(lanSrc)}</div>`
    : '<p class="flow-note" style="padding:14px">该方案无 .lan 脚本源码。</p>';

  const f = $('#sol-pi-float');
  if (piSrc != null && g.pi) {
    f.hidden = false;
    SOL.curPi = { file: g.pi.file, rows: parsePiRows(piSrc) };
    SOL.piOpen = false;
    paintPiFloat();
    $('#sol-pi-toggle').onclick = () => { SOL.piOpen = !SOL.piOpen; paintPiFloat(); };
  } else {
    SOL.curPi = null;
    f.hidden = true;
  }

  // 方案概述按钮 & 流图按钮：选中方案后显示
  const ob = $('#sol-overview-btn');
  if (ob) {
    ob.hidden = !g.stem;
    ob.onclick = (ev) => {
      if (window.MapOverviewUI && typeof window.MapOverviewUI.showForSolution === 'function') {
        window.MapOverviewUI.showForSolution(g.stem, ev, { solutionStem: g.stem });
      }
    };
  }
  const fob = $('#sol-flow-ov-btn');
  if (fob) {
    fob.onclick = (ev) => {
      const curStem = (SOL.current && SOL.current.stem) || g.stem;
      if (curStem && window.MapOverviewUI && typeof window.MapOverviewUI.showForSolution === 'function') {
        window.MapOverviewUI.showForSolution(curStem, ev, { solutionStem: curStem });
      }
    };
  }

  // 流图按钮：选中带 .lan 的方案后显示，点击展开/收起右侧流图抽屉
  const fb = $('#sol-flow-btn');
  if (fb) {
    fb.hidden = !(g.lan && lanSrc != null);
    fb.onclick = () => toggleSolFlow(g.stem, lanSrc);
  }

  const fc = $('#sol-flow-close');
  if (fc) fc.onclick = () => { $('#sol-flow-side').hidden = true; };
}

/** 全部解决方案视图演示：拉取 /solutions/graphs，覆盖层平铺全部流图+替换关系 */
let _ovRetry = 0;
async function openSolOverview() {
  const ov = $('#sol-ov');
  const stat = $('#sol-ov-stat');
  ov.hidden = false;
  if (ov._inst) { ov._inst.dispose(); ov._inst = null; }
  stat.textContent = '构建中…';
  try {
    const d = await DataSource.get('/solutions/graphs');
    const inst = window.SolutionOverview.mount($('#sol-ov-canvas'), d, {
      onPick(stem) {
        // 点击方案框 → 返回并在侧栏选中该方案
        ov.hidden = true;
        for (let li = 0; li < SOL.libs.length; li++) {
          const si = SOL.libs[li].stems.findIndex((x) => x.stem === stem);
          if (si >= 0) { selectSolution(li, si); return; }
        }
      },
    });
    const nItems = (d.items || []).length;
    // 口径：视图画"匹配启发性节点的替换关系"（rel='placeholder'）**与**
    // 分支候选（rel='branch'）——候选方案的前置启发性节点与父方案待消费的
    // 占位节点同构，所以它们应当被父方案指向（2026-11-22 用户口径）。
    // 仍不画：post（任务投递）、task（任务键），统计必须与画面同口径。
    const allEdges = d.edges || [];
    const nEdges = allEdges.filter((e) => (e.rel || 'placeholder') === 'placeholder').length;
    const nBranch = allEdges.filter((e) => e.rel === 'branch').length;
    // 启发声明（自举流水线的阶段推进）：脚本里显式声明，视图可画
    const nInspire = allEdges.filter((e) => e.rel === 'inspire').length;
    const nHidden = allEdges.length - nEdges - nBranch - nInspire;
    const nBad = allEdges.filter((e) => e.check && e.check.ok === false
      && e.rel !== 'task' && e.rel !== 'branch').length;
    const alone = (inst.scene && inst.scene.core && inst.scene.core.aloneCount) || 0;
    // 生产-消费口径：顶层（无入边）必须同时是"源头方案"（图1 空）。
    // 无入边但图1 非空的是候选入口（前置由投递/分支供给，本视图不画那两类边）。
    const core = (inst.scene && inst.scene.core) || {};
    const topAll = core.topCount || 0;
    const topSrc = core.topSourceCount || 0;
    const topEntry = core.topEntryCount || 0;
    const poster = core.posterCount || 0;
    // 同口径：只画替换关系（上层→下层）+ 分支候选 + 启发声明；
    // 投递/任务边不画，因此如实报"隐藏了多少条投递"。
    // 无替换关系的方案（孤岛）现在**也画**——在依赖图下方的网格带里
    // 真实绘制、可点击、可检索定位，所以不再计入"隐藏"，改报"未连接"。
    const shown = nItems;
    stat.textContent = `${shown} 方案 · ${nEdges} 条替换关系`
      + (nBranch ? ` · ${nBranch} 条分支候选` : '')
      + (nInspire ? ` · ${nInspire} 条启发声明` : '')
      + (topAll ? ` · 顶层 ${topSrc}/${topAll} 为源头` : '')
      + (topEntry ? ` · ${topEntry} 个候选入口` : '')
      + (poster ? ` · ${poster} 个问题键海报` : '')
      + (nHidden ? ` · 隐藏 ${nHidden} 条任务投递` : '')
      + (alone ? ` · ${alone} 个未连接（下方网格带）` : '')
      + (nBad ? ` · ${nBad} 处结构不符` : '');
    // 标题栏只显示一行（超长省略），完整口径挂在 title 上
    stat.title = stat.textContent;
    ov._inst = inst;
    bindSolOverviewSearch(inst);
    // 源码还没预热完 → 服务端会如实标 degraded（边会缺），稍后自动重取一次；
    // 连试 3 次仍缺就停手，避免拿不到源码时无限自我刷新。
    if (d.degraded) {
      _ovRetry++;
      if (_ovRetry <= 3) {
        stat.textContent += ` · 源码预热中，${_ovRetry} 次重试…`;
        setTimeout(() => { if (!ov.hidden) openSolOverview(); }, 3000);
      } else {
        stat.textContent += ' · 源码读取失败，请稍后刷新';
      }
    } else {
      _ovRetry = 0;
    }
  } catch (e) {
    stat.textContent = '加载失败：' + e.message;
  }
}

function bindSolOverview() {
  const btn = $('#sol-allview-btn');
  if (btn) btn.onclick = openSolOverview;
  const close = $('#sol-ov-close');
  if (close) close.onclick = () => {
    const ov = $('#sol-ov');
    ov.hidden = true;
    if (ov._inst) { ov._inst.dispose(); ov._inst = null; }
  };
}

/**
 * 全部解决方案视图的检索框：在问答流图上直接定位方案框。
 *
 * 口径（**检索不得妨碍视图自由活动**）：
 *   · 单纯键入 / 删除 / 改词 → **只更新命中高亮**，视口一律不动。
 *     早期实现每次 search 都 gotoHit(0) 并把 scale 钉成 0.75，用户正在
 *     拖动或缩放时继续输入就会把视图强行拉回第一个命中，表现成"搜索后
 *     下方视图不能自由活动"。
 *   · 只有显式动作才定位：回车/↓ 下一个、Shift+回车/↑ 上一个、点 ↑↓。
 *     且定位前先判"当前框是否已完整可见"——看得见就不动视口。
 *   · Esc / ✕ 清空关键词并**只清高亮**，不 refit（保留用户当前视角）。
 *   · 无匹配时不清空输入框、不动视口，只把计数标红。
 */
function bindSolOverviewSearch(inst) {
  const q = $('#sol-ov-q');
  const st = $('#sol-ov-qstat');
  if (!q || !st || !inst) return;

  const paintStat = () => {
    const s = inst.searchState();
    st.classList.remove('hit', 'miss');
    if (!s.query) { st.textContent = '—'; st.title = '输入方案名子串进行检索'; return; }
    if (s.total === 0) {
      st.textContent = '无匹配';
      st.classList.add('miss');
      st.title = `没有方案名包含「${s.query}」`;
      return;
    }
    st.textContent = `${s.index + 1}/${s.total}`;
    st.classList.add('hit');
    st.title = s.current ? `${s.total} 个匹配 · 当前 ${s.current}` : `${s.total} 个匹配`;
  };

  // 防抖：连续输入只在停顿后重算命中集合（**不移动视口**）
  let timer = 0;
  const recompute = (reveal) => {
    const r = inst.search(q.value, reveal ? { reveal: true } : {});
    paintStat();
    return r;
  };
  /** 跳到相邻命中：先确保命中集合是最新的，再定位 */
  const jump = (step) => {
    const cur = inst.searchState();
    if (cur.query !== q.value.trim().toLowerCase() || cur.total === 0) {
      inst.search(q.value, {});
    }
    if (inst.searchState().total === 0) { paintStat(); return; }
    inst.nextHit(step, { onlyIfOffscreen: true });
    paintStat();
  };

  q.addEventListener('input', () => {
    clearTimeout(timer);
    timer = setTimeout(() => recompute(false), 150);
  });
  q.addEventListener('keydown', (e) => {
    if (e.key === 'Enter') {
      e.preventDefault();
      clearTimeout(timer);
      jump(e.shiftKey ? -1 : 1);
    } else if (e.key === 'ArrowDown') {
      e.preventDefault();
      clearTimeout(timer);
      jump(1);
    } else if (e.key === 'ArrowUp') {
      e.preventDefault();
      clearTimeout(timer);
      jump(-1);
    } else if (e.key === 'Escape') {
      e.preventDefault();
      clearTimeout(timer);
      q.value = '';
      inst.clearSearch();
      // 只清高亮，不 refit——用户可能正看着某处细节
      paintStat();
    }
  });

  const prev = $('#sol-ov-qprev');
  if (prev) prev.onclick = () => { jump(-1); q.focus(); };
  const next = $('#sol-ov-qnext');
  if (next) next.onclick = () => { jump(1); q.focus(); };
  const clr = $('#sol-ov-qclear');
  if (clr) clr.onclick = () => {
    clearTimeout(timer);
    q.value = '';
    inst.clearSearch();
    paintStat();
    q.focus();
  };

  // 每次打开视图都重置检索状态（视图重建后旧命中集已失效）
  q.value = '';
  inst.clearSearch();
  paintStat();
}

/** 问答流图抽屉：选中 .lan 方案后可展开/收起，右侧侧栏渲染流图 */
async function toggleSolFlow(stem, lan) {
  const side = $('#sol-flow-side');
  if (!side) return;
  const opening = side.hidden;
  side.hidden = !side.hidden;
  if (!opening || !lan) return;
  await drawSolFlow(stem, lan);
}

/** 按 stem 跨库定位方案 → [li, si]；找不到返回 null。
 *  流图节点 label 是映射名，只有等同某个方案名时才有源码可看。 */
function findSolution(stem) {
  const k = String(stem || '').toLowerCase();
  if (!k) return null;
  for (let li = 0; li < SOL.libs.length; li++) {
    const si = SOL.libs[li].stems.findIndex((x) => String(x.stem).toLowerCase() === k);
    if (si >= 0) return [li, si];
  }
  return null;
}

/** 渲染流图（可重入：点击节点跳过去后这里再画一次） */
async function drawSolFlow(stem, lan) {
  $('#sol-flow-title').textContent = stem + ' 问答流图';
  const stat = $('#sol-flow-stat');
  stat.textContent = '解析中…';
  try {
    const g = (window.LanToolkit && typeof LanToolkit.buildFlow === 'function')
      ? LanToolkit.buildFlow(lan)
      : await QAPluginHost.call('flow-preview', 'graph', { lan });
    const canvas = $('#sol-flow-canvas');
    const layers = g.graphs.reduce((s, x) => s + x.layers.length, 0);
    canvas.height = Math.max(300, 60 + layers * 58);
    const shouldRefit = SOL._lastFlowStem !== stem;
    SOL._lastFlowStem = stem;
    FlowDraw.draw(canvas, g, {
      refit: shouldRefit,
      // 点击节点 → 弹出该节点所使用映射的概述信息（若该节点亦为子方案名，概述卡内提供一键打开该子方案流图按钮）
      onNodeClick(node, ev) { onFlowNodePick(node, stat, ev, stem); },
    });
    stat.textContent = `${g.graphs.length}图·${g.nodeCount}节点·${g.edgeCount}边`;
  } catch (e) { stat.textContent = '解析失败：' + e.message; }
}

/** 流图节点点击：弹出节点所使用映射的概述卡片；若同时命中子方案，则在卡内提供一键跳转按钮 */
async function onFlowNodePick(node, stat, ev, curStem) {
  const label = node && node.label;
  if (!label) return;
  const hit = findSolution(label);
  const jumpFn = hit ? async () => {
    const g = SOL.libs[hit[0]].stems[hit[1]];
    await selectSolution(hit[0], hit[1]);
    const lan = await solSourceOf(g, '.lan');
    if (lan != null) await drawSolFlow(g.stem, lan);
  } : null;

  if (window.MapOverviewUI && typeof window.MapOverviewUI.showForNode === 'function') {
    if (stat) stat.textContent = `检视节点映射：${label}`;
    window.MapOverviewUI.showForNode(node, ev, {
      canvasId: 'sol-flow-canvas',
      solutionStem: curStem || '',
      hasMatchingSolution: !!hit,
      onJumpSolution: jumpFn,
    });
    return;
  }
  if (!hit) {
    if (stat) stat.textContent = `${label}：引擎映射，无对应方案源码`;
    return;
  }
  await jumpFn();
}

// 全局跨视图定位监听器：供 MapOverviewUI 从任意问答流图跳转至目标方案或专属映射概述知识库
window.addEventListener('qa-open-solution', async (e) => {
  const stem = e && e.detail && e.detail.stem;
  if (!stem) return;
  const navBtn = document.querySelector('.nav-item[data-view="solutions"], [data-view="solutions"]');
  if (navBtn) navBtn.click();
  await renderSolutions();
  const ov = $('#sol-ov');
  if (ov && !ov.hidden) ov.hidden = true;
  const hit = findSolution(stem);
  if (!hit) return;
  const g = SOL.libs[hit[0]].stems[hit[1]];
  await selectSolution(hit[0], hit[1]);
  const side = $('#sol-flow-side');
  if (side) side.hidden = false;
  const lan = await solSourceOf(g, '.lan');
  if (lan != null) await drawSolFlow(g.stem, lan);
});

window.addEventListener('qa-open-kbase', async (e) => {
  const kbId = e && e.detail && e.detail.kbId;
  if (!kbId) return;
  const navBtn = document.querySelector('.nav-item[data-view="kbase"], [data-view="kbase"]');
  if (navBtn) navBtn.click();
  if (!KB.bases.length) await renderKBase();
  const mountedHit = (KB.bases || []).find((b) => String(b.id) === kbId || String(b.dir || '') === kbId || String(b.name || '') === kbId);
  if (mountedHit) {
    await selectKb(mountedHit.id);
    return;
  }
  // 动态扩展映射概述库若当前未挂载，自动切到「生命周期」标签并过滤选中该库
  const lcTab = document.querySelector('[data-kmode="lifecycle"]');
  if (lcTab) lcTab.click();
  KB.lcSelected = kbId;
  const flt = $('#kb-lc-filter');
  if (flt) {
    flt.value = kbId;
    flt.dispatchEvent(new Event('input', { bubbles: true }));
  }
});

/** 浮动参数表：展开时渲染为参数表（名/类型/值/语境/登录态），非原始文本 */
function paintPiFloat() {
  const pi = SOL.curPi;
  if (!pi) return;
  $('#sol-pi-toggle').innerHTML =
    `<i class="sol-exp${SOL.piOpen ? ' is-open' : ''}">▸</i> 参数表 ${esc(pi.file)} · ${pi.rows.length} 参数`;
  const body = $('#sol-pi-body');
  body.hidden = !SOL.piOpen;
  if (SOL.piOpen) {
    body.innerHTML = '<table class="pi-table"><thead><tr>' +
      '<th>名称</th><th>类型</th><th>值</th><th>语境</th><th>登录态</th>' +
      '</tr></thead><tbody>' +
      pi.rows.map((c) => '<tr>' + [0, 1, 2, 3, 4].map((i) => `<td>${esc(c[i] || '')}</td>`).join('') + '</tr>').join('') +
      '</tbody></table>';
  }
}

/** ── 04 内核快照（概览小窗口 → 点击展开详情 + 返回；手动/持续刷新） ── */

const IC = { data: null, open: null, timer: null, inflight: false, auto: false, foldedCtxs: new Set() };

const IC_REFRESH_MS = 200;    // 持续刷新频率：每 0.2s 提交一次 inspect.snapshot 请求

const IC_CARDS = [
  { id: 'contexts', title: '语境注册表', sub: 'EES · 登记语境与参数' },
  { id: 'flow', title: '问答流图 · 轮询机', sub: '从左向右单向流 · 节点标注已分配轮询机' },
];

/** 单次拉取内核快照并重绘（inflight 守卫防止请求重叠） */
async function refreshIc() {
  if (IC.inflight) return;
  IC.inflight = true;
  try {
    IC.data = await DataSource.get('/inspect').catch(() => null);
    paintIcOverview();
    $$('#ic-overview .ic-card').forEach((c) =>
      c.addEventListener('click', () => openIc(c.dataset.ic)));
    if (IC.open) {
      const body = $('#ic-body');
      if (IC.open !== 'flow') body.innerHTML = '';
      paintIcDetail(IC.open, body);
    }
    const tick = $('#ic-tick');
    if (tick) {
      tick.textContent = `已刷新 ${new Date().toLocaleTimeString()} · 每 ${IC_REFRESH_MS}ms 拉取一次`;
    }
  } finally {
    IC.inflight = false;
  }
}

function startIcAuto() {
  IC.auto = true;
  const btn = $('#ic-auto');
  if (btn) { btn.classList.add('is-on'); btn.setAttribute('aria-pressed', 'true'); btn.textContent = '持续刷新 · 开启'; }
  if (IC.timer) clearInterval(IC.timer);
  IC.timer = setInterval(refreshIc, IC_REFRESH_MS);
  refreshIc();
}

function stopIcAuto() {
  IC.auto = false;
  if (IC.timer) { clearInterval(IC.timer); IC.timer = null; }
  const btn = $('#ic-auto');
  if (btn) { btn.classList.remove('is-on'); btn.setAttribute('aria-pressed', 'false'); btn.textContent = '持续刷新'; }
  const tick = $('#ic-tick');
  if (tick) tick.textContent = `每 ${IC_REFRESH_MS}ms 拉取一次内核快照`;
}

async function renderKernelCases() {
  const ov = $('#ic-overview');
  try {
    await refreshIc();
    $('#ic-back').onclick = () => {
      IC.open = null;
      $('#ic-detail').hidden = true;
      ov.hidden = false;
    };
    const rBtn = $('#ic-refresh');
    if (rBtn) rBtn.onclick = () => refreshIc();
    const aBtn = $('#ic-auto');
    if (aBtn) aBtn.onclick = () => (IC.auto ? stopIcAuto() : startIcAuto());
  } catch (e) {
    ov.innerHTML = `<p class="flow-note" style="color:var(--danger)">${esc(e.message)}</p>`;
  }
}

/** 概览小窗口：每类数据一张卡，显示关键计数 */
function paintIcOverview() {
  const d = IC.data || {};
  const stats = {
    contexts: d.contexts
      ? `${d.contexts.length} 语境 · ${d.contexts.reduce((s, x) => s + (x.objects || x.count || 0), 0)} 对象` : '无数据',
    flow: d.flow && d.flow.nodes
      ? `${d.flow.nodes.length} 节点 · ${d.flow.edges.length} 边` +
        (d.machines && d.machines[0] && d.machines[0].units
          ? ` · ${d.machines[0].units.length} 台轮询机` : '')
      : '无数据',
  };
  $('#ic-overview').innerHTML = IC_CARDS.map((c) =>
    `<div class="ic-card" data-ic="${c.id}">` +
    `<b>${c.title}</b><i>${c.sub}</i>` +
    `<span>${stats[c.id]}</span></div>`).join('') +
    (d.source ? `<p class="flow-note ic-source">数据源：${d.source === 'kernel' ? '内核服务（inspect.snapshot）' : 'KRS 静态快照'}${d.note ? ' —— ' + esc(d.note) : ''}</p>` : '');
}

/** 详情分派（openIc 与持续刷新重绘共用） */
function paintIcDetail(kind, body) {
  if (kind === 'contexts') paintIcContexts(body);
  else paintIcFlow(body);
}

/** 展开详情窗格 */
function openIc(kind) {
  IC.open = kind;
  $('#ic-overview').hidden = true;
  const det = $('#ic-detail');
  det.hidden = false;
  const meta = IC_CARDS.find((c) => c.id === kind);
  $('#ic-title').textContent = meta.title;
  $('#ic-sub').textContent = meta.sub;
  const caBtn = $('#ic-collapse-all');
  if (caBtn) caBtn.hidden = kind !== 'contexts';
  const body = $('#ic-body');
  body.innerHTML = '';
  paintIcDetail(kind, body);
}

/** 语境注册表：每个语境一卡——支持按语境折叠/展开并在持续刷新中保持折叠状态
 *  inspect.contexts 真实数据形状：{si,name,type,count,objects,totalSize,system,params[]} */
function syncIcCollapseAllBtn(ctxs) {
  const caBtn = $('#ic-collapse-all');
  if (!caBtn) return;
  const list = ctxs || (IC.data && IC.data.contexts) || [];
  if (!list.length) { caBtn.hidden = true; return; }
  const allFolded = list.every((c, idx) => IC.foldedCtxs.has(String(c.si != null ? c.si : idx)));
  caBtn.textContent = allFolded ? '▸ 展开全部语境' : '▾ 折叠全部语境';
  caBtn.classList.toggle('is-folded', allFolded);
}

function paintIcContexts(body) {
  const ctxs = (IC.data && IC.data.contexts) || [];
  if (!ctxs.length) { body.innerHTML = '<p class="flow-note">无语境数据</p>'; return; }
  body.innerHTML = ctxs.map((c, idx) => {
    const ctxKey = String(c.si != null ? c.si : idx);
    const isFolded = IC.foldedCtxs.has(ctxKey);
    const typePills = Object.entries(c.types || (c.params || []).reduce((m, p) => {
      m[p.type] = (m[p.type] || 0) + 1; return m;
    }, {}))
      .map(([t, n]) => `<span class="pill">${esc(t)} ×${n}</span>`).join('');
    const rows = (c.params || []).map((p) =>
      `<tr><td>${esc(p.name)}</td><td>${esc(p.type)}</td><td>${esc(p.value)}</td>` +
      `<td>${esc(p.context)}</td><td>${esc(p.from)}</td></tr>`).join('');
    const meta = [c.desc,
      c.objects != null ? `${c.objects} 对象` : null,
      c.totalSize != null ? `${c.totalSize} B` : null,
      c.si != null ? `SI ${c.si}` : null,
    ].filter(Boolean).join(' · ');
    return `<div class="ic-ctx${isFolded ? ' is-collapsed' : ''}" data-ctx-key="${esc(ctxKey)}">` +
      `<div class="ic-ctx-head" title="点击折叠或展开该语境参数表"><i class="ic-ctx-caret">▸</i><b>${esc(c.name)}</b>` +
      (c.system ? '<span class="pill pill-accent">系统</span>' : '') +
      `<span>${c.count != null ? c.count : (c.params || []).length} 参数</span>${typePills}</div>` +
      (meta ? `<div class="ic-ctx-desc">${esc(meta)}</div>` : '') +
      `<table class="pi-table ic-ctx-table"><thead><tr>` +
      `<th>参数名</th><th>类型</th><th>值</th><th>语境</th><th>登记方案</th>` +
      `</tr></thead><tbody>${rows}</tbody></table></div>`;
  }).join('');
  syncIcCollapseAllBtn(ctxs);

  body.querySelectorAll('.ic-ctx-head').forEach((hd) => {
    hd.addEventListener('click', () => {
      const card = hd.closest('.ic-ctx');
      if (!card) return;
      const key = card.dataset.ctxKey;
      const nowFolded = card.classList.toggle('is-collapsed');
      if (nowFolded) IC.foldedCtxs.add(key);
      else IC.foldedCtxs.delete(key);
      syncIcCollapseAllBtn(ctxs);
    });
  });
}

/** 问答流图：从左向右单向流（FlowDraw.draw dir:'lr'） */
function paintIcFlow(body) {
  const flow = IC.data && IC.data.flow;
  const m0 = ((IC.data && IC.data.machines) || [])[0];
  const driven = !!(m0 && m0.driven);
  if (!flow || !flow.nodes || !flow.nodes.length) {
    body.innerHTML = '<p class="flow-note">问答流图为空' +
      (driven ? '（引擎已驱动但当前无挂起节点）'
        : ' —— 零轮询机尚未被驱动：服务请求目前由 ServiceDaemon 宿主循环处理' +
          '（与 ServiceInspireLoop.lan 同构的 C++ 实现），因此问答流图没有常驻节点') +
      '</p>';
    return;
  }
  const adapted = adaptFlowGraph({ nodes: flow.nodes, edges: flow.edges });
  // 轮询机合并：PDManager 在册轮询机按绑定节点地址挂到流图节点上
  const units = (m0 && m0.units) || [];
  const unitByNode = new Map();
  for (const u of units) {
    if (u.node != null && u.node !== 0xFFFFFFFF) unitByNode.set(u.node, u);
  }
  for (const n of adapted.nodes) {
    const u = unitByNode.get(n.addr);
    if (u) n.machine = u;
  }
  const layers = adapted.graphs[0].layers;
  const maxCol = Math.max(...layers.map((l) => l.length));
  // 视口模式：canvas 固定占满容器宽，高度按最大列节点数自适应（320~680），
  // 内容超出视口时由 FlowDraw 初始 fit 缩放显示全图，支持拖动/滚轮缩放/双击复位。
  // 行距 84 = 节点卡高（带轮询机行 56）+ 间距。
  const vh = Math.max(320, Math.min(680, 60 + maxCol * 84));
  // canvas 原地复用：持续刷新时不销毁 DOM 节点，保证拖拽平移与当前缩放关注位置不被打断或重置
  let noteEl = body.querySelector('p.ic-flow-head');
  let canvas = body.querySelector('canvas.qa-flow');
  const poolText = m0 && m0.poolEnd != null
    ? ` · 轮询机池 ${m0.poolLive ?? '—'}/${m0.poolEnd} 在册（空位 ${m0.poolEmpty ?? '—'}）` +
      ` · 引擎 ${MACHINE_STATE_CN[m0.state] || m0.state} · 在飞 ${m0.inFlight ?? '—'}`
    : '';
  const noteHtml =
    `来源：<b>${esc(flow.source || '内核 inspect.qflow')}</b> —— ${flow.nodes.length} 映射节点 · ${flow.edges.length} 数据流边` +
    esc(poolText) +
    ` · <span class="flow-hint">拖动平移 · 滚轮缩放 · 双击空白复位</span>`;
  if (!canvas || !noteEl) {
    body.innerHTML = '';
    noteEl = document.createElement('p');
    noteEl.className = 'flow-note ic-flow-head';
    canvas = document.createElement('canvas');
    canvas.className = 'plug-canvas qa-flow';
    canvas.style.width = '100%';
    body.appendChild(noteEl);
    body.appendChild(canvas);
  }
  noteEl.innerHTML = noteHtml;
  canvas.style.height = vh + 'px';
  FlowDraw.draw(canvas, adapted, { dir: 'lr', height: vh + 'px', view: IC.flowView });
  IC.flowView = canvas.__flowView;
}

/** ── 05 流图适配（内核快照 · 当前问答流图详情用） ── */

/**
 * 把后端上报的流图数据适配为 FlowDraw 需要的分层图结构：
 *   ① 内核直接上报 pol.flowGraph = {graphs:[{layers:[[id]]}], nodes, edges} → 原样使用
 *   ② 上报扁平 pol.nodes/pol.edges → 按 node.layer/depth 或 BFS 深度分层
 *   ③ 只有状态计数（当前 mock / 离线快照）→ 返回 null，界面显示占位说明
 */
function adaptFlowGraph(pol) {
  if (pol.flowGraph && pol.flowGraph.graphs) return pol.flowGraph;
  if (!Array.isArray(pol.nodes) || !pol.nodes.length) return null;

  const raw = pol.nodes;
  const nodes = raw.map((n, i) => ({
    id: n.id != null ? n.id : `n${i}`,
    label: String(n.label || n.name || n.id || `节点${i}`),
    state: n.state || '',
    stateText: n.stateText,
    addr: n.addr,   // QFM 节点地址——轮询机按此键绑定回节点
  }));
  const edges = (pol.edges || []).map((e) => ({ from: e.from, to: e.to }));

  // 分层：优先 node.layer/depth，否则从入度 0 节点 BFS 求深度
  const depth = new Map();
  const idset = new Set(nodes.map((n) => n.id));
  raw.forEach((n, i) => {
    const L = n.layer != null ? n.layer : n.depth;
    if (L != null) depth.set(nodes[i].id, Number(L));
  });
  if (depth.size !== nodes.length) {
    const indeg = new Map(nodes.map((n) => [n.id, 0]));
    const adj = new Map(nodes.map((n) => [n.id, []]));
    edges.forEach((e) => {
      if (indeg.has(e.to)) indeg.set(e.to, indeg.get(e.to) + 1);
      if (adj.has(e.from) && idset.has(e.to)) adj.get(e.from).push(e.to);
    });
    const queue = nodes.filter((n) => indeg.get(n.id) === 0).map((n) => n.id);
    queue.forEach((id) => { if (!depth.has(id)) depth.set(id, 0); });
    for (let h = 0; h < queue.length; h++) {
      for (const v of adj.get(queue[h])) {
        const d = depth.get(queue[h]) + 1;
        if (!depth.has(v) || depth.get(v) < d) { depth.set(v, d); queue.push(v); }
      }
    }
    nodes.forEach((n) => { if (!depth.has(n.id)) depth.set(n.id, 0); });
  }

  const layers = [];
  nodes.forEach((n) => { const d = depth.get(n.id); (layers[d] = layers[d] || []).push(n.id); });
  return {
    graphs: [{ layers: layers.filter(Boolean) }],
    nodes,
    edges,
    nodeCount: nodes.length,
    edgeCount: edges.length,
  };
}

/* ══════════════════════ 6. 初始化 ══════════════════════ */

document.addEventListener('DOMContentLoaded', async () => {
  runBoot();

  // 数据源探测（live/offline），完成后进入首个视图（支持 #hash 深链）
  await DataSource.init();
  paintSourceBadge(DataSource.mode);

  // 断连降级 / 自动回升：重绘连接徽标并以新数据源重渲当前视图
  // （DataSource 后台探活只在内部翻转 mode，UI 须订阅后才同步）。
  DataSource.onModeChange(() => {
    paintSourceBadge(DataSource.mode);
    // 回升 live 且工作区已初始化 → 重载插件清单（离线期未拉到的 Node 插件）
    if (DataSource.mode === 'live' && workspaceReady && window.QAPluginHost) {
      QAPluginHost.load().catch(() => { });
    }
    // 模式切换后所有已渲染视图的数据都已过期：清空渲染记录，
    // 再次切入时按新数据源重渲；当前视图立即重渲。
    loadedViews.clear();
    const cur = document.querySelector('.view.is-active');
    const name = cur && cur.id.replace(/^view-/, '');
    if (name && VIEW_RENDERERS[name]) {
      loadedViews.add(name);
      VIEW_RENDERERS[name]();
    }
  });

  const initial = (location.hash || '').replace(/^#/, '');
  switchView(VIEW_TITLES[initial] ? initial : 'dashboard');

  // 定时刷新：仪表盘 30s 反映数据变化
  setInterval(() => { if ($('#view-dashboard').classList.contains('is-active')) renderDashboard(); }, 30000);

  // 导航与全局板块折叠控制
  $$('.nav-item').forEach((b) => b.addEventListener('click', () => switchView(b.dataset.view)));
  bindSolOverview();
  initCollapsiblePanels();

  // 浏览器前进/后退切换视图
  window.addEventListener('hashchange', () => {
    const n = (location.hash || '').replace(/^#/, '');
    if (VIEW_TITLES[n]) switchView(n);
  });

  // 数字快捷键 1..N 切视图（输入框内不触发）；Ctrl/Cmd+B 折叠主导航侧栏
  document.addEventListener('keydown', (e) => {
    if ((e.ctrlKey || e.metaKey) && !e.altKey && (e.key === 'b' || e.key === 'B')) {
      if (!/^(INPUT|TEXTAREA|SELECT)$/.test(e.target.tagName || '')) {
        e.preventDefault();
        const sbBtn = $('#sidebar-toggle');
        if (sbBtn) sbBtn.click();
        return;
      }
    }
    if (e.ctrlKey || e.metaKey || e.altKey) return;
    if (/^(INPUT|TEXTAREA|SELECT)$/.test(e.target.tagName || '')) return;
    const k = Number(e.key);
    const ids = Object.keys(VIEW_TITLES);
    if (k >= 1 && k <= ids.length) switchView(ids[k - 1]);
  });

  // 顶栏时钟
  const clock = () => { $('#clock').textContent = new Date().toLocaleTimeString('zh-CN', { hour12: false }); };
  clock();
  setInterval(clock, 1000);
});

/* ══════════════════════ 6. 全局折叠/展开状态管理器 ══════════════════════ */
const FOLD_STORE_KEY = 'qa_ui_folds_v1';
function readFoldStore() {
  try { return JSON.parse(localStorage.getItem(FOLD_STORE_KEY) || '{}') || {}; } catch { return {}; }
}
function writeFoldState(key, folded) {
  try {
    const cur = readFoldStore();
    cur[key] = !!folded;
    localStorage.setItem(FOLD_STORE_KEY, JSON.stringify(cur));
  } catch { /* file:// 或隐私模式下忽略存储异常 */ }
}
function getFoldState(key, defFolded) {
  const cur = readFoldStore();
  return Object.prototype.hasOwnProperty.call(cur, key) ? !!cur[key] : !!defFolded;
}
function notifyLayoutResize(afterFn) {
  setTimeout(() => {
    window.dispatchEvent(new Event('resize'));
    if (typeof afterFn === 'function') { try { afterFn(); } catch { } }
  }, 30);
}
window.QAFold = { get: getFoldState, set: writeFoldState, notifyResize: notifyLayoutResize };

function initCollapsiblePanels() {
  // 1) 顶层主导航侧栏（264px ⇄ 64px）与侧栏底注
  const shellEl = $('#shell');
  const sbBtn = $('#sidebar-toggle');
  if (shellEl && sbBtn) {
    const applyNav = (folded) => {
      shellEl.classList.toggle('is-nav-collapsed', folded);
      sbBtn.textContent = folded ? '»' : '«';
      sbBtn.classList.toggle('is-folded', folded);
      sbBtn.setAttribute('aria-expanded', String(!folded));
      notifyLayoutResize(() => { if ($('#view-kbase').classList.contains('is-active') && KB.mode === 'graph' && !KB.depView) paintKbGraph(); });
    };
    applyNav(getFoldState('shell.nav', false));
    sbBtn.onclick = () => {
      const next = !shellEl.classList.contains('is-nav-collapsed');
      writeFoldState('shell.nav', next);
      applyNav(next);
    };
  }

  const noteWrap = $('#sidebar-note-wrap');
  const noteBtn = $('#sidebar-note-toggle');
  if (noteWrap && noteBtn) {
    const applyNote = (folded) => {
      noteWrap.classList.toggle('is-collapsed', folded);
      noteBtn.textContent = folded ? '展开' : '收起';
      noteBtn.classList.toggle('is-folded', folded);
      noteBtn.setAttribute('aria-expanded', String(!folded));
    };
    applyNote(getFoldState('shell.note', false));
    noteBtn.onclick = () => {
      const next = !noteWrap.classList.contains('is-collapsed');
      writeFoldState('shell.note', next);
      applyNote(next);
    };
  }

  // 2) 01 仪表盘：欢迎横幅（Hero）与内核状态详情卡
  const bindSimpleFold = (storeKey, boxEl, btnEl, openLabel, foldedLabel, defFolded, onResize) => {
    if (!boxEl || !btnEl) return;
    const apply = (folded) => {
      boxEl.classList.toggle('is-collapsed', folded);
      btnEl.textContent = folded ? foldedLabel : openLabel;
      btnEl.classList.toggle('is-folded', folded);
      btnEl.setAttribute('aria-expanded', String(!folded));
      if (onResize) notifyLayoutResize(onResize);
    };
    apply(getFoldState(storeKey, defFolded));
    btnEl.onclick = () => {
      const next = !boxEl.classList.contains('is-collapsed');
      writeFoldState(storeKey, next);
      apply(next);
    };
  };

  bindSimpleFold('dash.hero', $('#dash-hero'), $('#hero-toggle'), '▾ 收起横幅', '▸ 展开横幅', false);
  bindSimpleFold('dash.status', $('#dash-status-panel'), $('#status-panel-toggle'), '▾ 收起', '▸ 展开', false);

  // 3) 02 知识库：左侧列表栏、依赖图例栏、范畴裁决栏、生命周期运维控制栏
  const kbLayout = $('#kb-layout');
  const kbSideBtn = $('#kb-side-toggle');
  const kbSideExp = $('#kb-side-expand');
  if (kbLayout && kbSideBtn && kbSideExp) {
    const applyKbSide = (folded) => {
      kbLayout.classList.toggle('is-side-collapsed', folded);
      kbSideExp.hidden = !folded;
      kbSideBtn.setAttribute('aria-expanded', String(!folded));
      notifyLayoutResize(() => { if (!KB.depView && KB.mode === 'graph' && KB.entries.length) paintKbGraph(); });
    };
    applyKbSide(getFoldState('kb.side', false));
    kbSideBtn.onclick = () => { writeFoldState('kb.side', true); applyKbSide(true); };
    kbSideExp.onclick = () => { writeFoldState('kb.side', false); applyKbSide(false); };
  }

  bindSimpleFold('kb.depMeta', $('#kb-dep-meta'), $('#kb-dep-meta-toggle'), '▾ 收起图例', '▸ 展开图例', false);
  bindSimpleFold('kb.catJudge', $('#kb-cat-judge-box'), $('#kb-cat-judge-toggle'), '▾ 收起裁决栏', '▸ 展开裁决栏', false);
  bindSimpleFold('kb.lcOps', $('#kb-lc-ops-box'), $('#kb-lc-ops-toggle'), '▾ 收起运维栏', '▸ 展开运维栏', false);

  // 4) 03 解决方案：左侧方案目录栏（含全局视图内联动开关）与全部方案图例栏
  const solLayout = $('#sol-layout');
  const solSideBtn = $('#sol-side-toggle');
  const solSideExp = $('#sol-side-expand');
  const solOvSideBtn = $('#sol-ov-side-toggle');
  if (solLayout && solSideBtn && solSideExp) {
    const applySolSide = (folded) => {
      solLayout.classList.toggle('is-side-collapsed', folded);
      solSideExp.hidden = !folded;
      solSideBtn.setAttribute('aria-expanded', String(!folded));
      if (solOvSideBtn) {
        solOvSideBtn.textContent = folded ? '» 展开侧栏' : '◧ 收起侧栏';
        solOvSideBtn.classList.toggle('is-folded', folded);
      }
      notifyLayoutResize();
    };
    applySolSide(getFoldState('sol.side', false));
    solSideBtn.onclick = () => { writeFoldState('sol.side', true); applySolSide(true); };
    solSideExp.onclick = () => { writeFoldState('sol.side', false); applySolSide(false); };
    if (solOvSideBtn) {
      solOvSideBtn.onclick = () => {
        const next = !solLayout.classList.contains('is-side-collapsed');
        writeFoldState('sol.side', next);
        applySolSide(next);
      };
    }
  }
  bindSimpleFold('sol.ovLegend', $('#sol-ov-legend-box'), $('#sol-ov-legend-toggle'), '▾ 图例', '▸ 图例', false, () => {});

  // 5) 04 内核快照：语境注册表一键全部折叠/展开
  const icAllBtn = $('#ic-collapse-all');
  if (icAllBtn) {
    icAllBtn.onclick = () => {
      const ctxs = (IC.data && IC.data.contexts) || [];
      if (!ctxs.length) return;
      const allFolded = ctxs.every((c, idx) => IC.foldedCtxs.has(String(c.si != null ? c.si : idx)));
      if (allFolded) IC.foldedCtxs.clear();
      else ctxs.forEach((c, idx) => IC.foldedCtxs.add(String(c.si != null ? c.si : idx)));
      const body = $('#ic-body');
      if (body && IC.open === 'contexts') paintIcContexts(body);
    };
  }

  // 6) 05 工作区 · 脚本编辑：参数表 .pi 右栏与校验问题列表收折，以及底部调试输出台收折
  const wsGrid = $('#ws-script-grid');
  const wsPiFold = $('#ws-pi-fold');
  const wsPiReopen = $('#ws-pi-reopen');
  if (wsGrid && wsPiFold && wsPiReopen) {
    const applyPiPane = (folded) => {
      wsGrid.classList.toggle('is-pi-collapsed', folded);
      wsPiReopen.hidden = !folded;
      wsPiFold.setAttribute('aria-expanded', String(!folded));
    };
    applyPiPane(getFoldState('ws.piPane', false));
    wsPiFold.onclick = () => { writeFoldState('ws.piPane', true); applyPiPane(true); };
    wsPiReopen.onclick = () => { writeFoldState('ws.piPane', false); applyPiPane(false); };
  }
  bindSimpleFold('ws.issues', $('#ws-issues-box'), $('#ws-issues-fold'), '▾ 问题列表', '▸ 问题列表', false);

  const dbgOutBox = $('#ide-debug-out');
  const dbgOutBtn = $('#dbg-out-toggle');
  if (dbgOutBox && dbgOutBtn) {
    const applyDbgOut = (folded) => {
      dbgOutBox.classList.toggle('is-collapsed', folded);
      dbgOutBtn.textContent = folded ? '▸ 调试输出' : '▾ 调试输出';
      dbgOutBtn.classList.toggle('is-folded', folded);
      dbgOutBtn.setAttribute('aria-expanded', String(!folded));
      notifyLayoutResize();
    };
    applyDbgOut(getFoldState('ws.dbgOut', true));
    dbgOutBtn.onclick = () => {
      const next = !dbgOutBox.classList.contains('is-collapsed');
      writeFoldState('ws.dbgOut', next);
      applyDbgOut(next);
    };
  }
}
