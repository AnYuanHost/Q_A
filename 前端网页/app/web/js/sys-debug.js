/**
 * 系统调试工作区：向沙盒启发循环投递 Pending 父任务，并逐轮观察 QFM 替换。
 *
 * 后端链路：
 *   sandbox.inspire.start → sandbox.task.register → sandbox.task.post → sandbox.step
 * step 返回的 qflow 直接作为流图数据源；DbgLoop 自投节点保留在图中，
 * 便于观察“父任务被替换为哪些子任务”。
 */
(function () {
  'use strict';

  const esc = (s) => String(s == null ? '' : s)
    .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');

  const st = {
    ready: false,
    sandboxId: 'dbg',
    connecting: false,
    started: false,
    playing: false,
    stepping: false,
    step: 0,
    finished: false,
    qflow: null,
    vars: [],
    solution: '',
    log: [],
  };

  const $ = (s, r = document) => r.querySelector(s);
  const call = (cmd, args) => window.QAPluginHost.call('sandbox', cmd, args || {});
  const status = (msg) => window.QAPluginHost.status(msg);
  const root = () => $('#sysdbg-root');

  function note(msg, data) {
    const line = '[' + new Date().toLocaleTimeString() + '] ' + msg +
      (data == null ? '' : '\n' + JSON.stringify(data, null, 2));
    st.log.unshift(line);
    st.log = st.log.slice(0, 80);
    const el = $('#sysdbg-log');
    if (el) el.textContent = st.log.join('\n\n');
  }

  async function ensureSandbox() {
    try {
      const r = await call('list', {});
      const one = (r.sandboxes || []).find((x) => x.id === st.sandboxId);
      if (!one) await call('create', { id: st.sandboxId });
      const now = (r.sandboxes || []).find((x) => x.id === st.sandboxId);
      if (!now || !now.running) await call('start', { id: st.sandboxId });
      return true;
    } catch (e) {
      note('sandbox ensure → fail', String(e.message || e));
      status('沙盒不可用：' + (e.message || e));
      return false;
    }
  }

  async function autoStart() {
    if (st.connecting) return;
    st.connecting = true;
    try {
      if (!(await ensureSandbox())) return;
      // daemon 换代对账：inspire BSDM/循环是进程内存结构——
      // 沙盒 daemon 重生（warm respawn）后 st.started 为陈旧真值，
      // 用 inspect 的 pid 与上次记录比对，不同即视为未启动。
      try {
        const info = await call('inspect', { id: st.sandboxId });
        const pid = info && info.status && Number(info.status.pid);
        if (pid && st.pid && pid !== st.pid) st.started = false;
        if (pid) st.pid = pid;
      } catch (_) { }
      if (!st.started) {
        const p = await op('inspireStart', {});
        if (p && Number(p.code) === 1) { st.started = true; st._refit = true; }
      }
      renderStat();
      if (st.started) await refreshTasks();
    } finally { st.connecting = false; }
  }

  /* 链式流图（对齐脚本调试工序）：step 返回的 qflow.chains 为
   * 任务链表——每条被捕获构建的链一张图（key=任务键，state=
   * running|pending），无存活节点的链已由后端剔除。
   * 每条链独立分层成一带（FlowDraw 按 graphs 顺序纵向排带）；
   * 旧格式（无 chains 字段）回退为单一合并图。 */
  function layersOf(nodes, edges) {
    const ids = new Set(nodes.map((n) => n.id));
    const es = edges.filter((e) => ids.has(e.from) && ids.has(e.to));
    const indeg = new Map(nodes.map((n) => [n.id, 0]));
    es.forEach((e) => indeg.set(e.to, (indeg.get(e.to) || 0) + 1));
    const depth = new Map(nodes.map((n) => [n.id, 0]));
    for (let round = 0; round < nodes.length; round++) {
      let changed = false;
      for (const e of es) {
        const d = (depth.get(e.from) || 0) + 1;
        if (d > (depth.get(e.to) || 0)) { depth.set(e.to, d); changed = true; }
      }
      if (!changed) break;
    }
    const max = Math.max(0, ...depth.values());
    const layers = Array.from({ length: max + 1 }, () => []);
    nodes.forEach((n) => layers[depth.get(n.id) || 0].push(n.id));
    return layers;
  }

  function flowGraph(q) {
    const nodes = [], edges = [], graphs = [];
    const chains = (q && Array.isArray(q.chains) && q.chains.length)
      ? q.chains
      : [{ key: '', nodes: (q && q.nodes) || [], edges: (q && q.edges) || [] }];
    const gIdxOf = new Map(); // node.id -> 所属链(graph)下标，供 links 解析父子
    chains.forEach((ch, ci) => {
      const ns = (ch.nodes || []).map((n) => ({
        id: n.id, label: n.label, state: n.state, stateText: n.stateText,
        addr: n.addr, inspire: !!n.inspire,
      }));
      const es = ch.edges || [];
      ns.forEach((n) => gIdxOf.set(n.id, ci));
      nodes.push(...ns); edges.push(...es);
      // 完成的解决方案不撤带：标签加后缀，新链永远追加在既有带之下。
      const tag = ch.state === 'done' ? ' [完成]'
        : ch.state === 'waiting' ? ' [等待启发]'
        : ch.state === 'pending' ? ' [挂起]' : '';
      graphs.push({ label: (ch.key || '') + tag, layers: layersOf(ns, es), parent: null });
    });
    // 跨链派生边：父链首节点 -> 子链入口。graphs[子].parent 记父链
    // 下标驱动右缩进；渲染侧画「垂直下落→水平向右」虚折线，
    // 启发占位节点本身的紫色虚线框继续标明替换发生点。
    (q.links || []).forEach((l) => {
      if (!(l && l.from && l.to)) return;
      const pi = gIdxOf.get(l.from), ci = gIdxOf.get(l.to);
      if (pi == null || ci == null || pi === ci) return;
      if (graphs[ci].parent == null) graphs[ci].parent = pi;
      const first = graphs[pi].layers[0] && graphs[pi].layers[0][0];
      edges.push({ from: first || l.from, to: l.to, kind: 'replace' });
    });
    return { nodes, edges, graphs };
  }

  function draw() {
    const cv = $('#sysdbg-canvas');
    if (!cv || !window.FlowDraw) return;
    if (!st.qflow || !(st.qflow.nodes || []).length) {
      const ctx = cv.getContext('2d');
      const w = cv.clientWidth || 600, h = cv.clientHeight || 360;
      if (cv.width !== w) cv.width = w;
      if (cv.height !== h) cv.height = h;
      ctx.clearRect(0, 0, w, h);
      ctx.fillStyle = '#5c6670'; ctx.font = '12px sans-serif'; ctx.textAlign = 'center';
      ctx.fillText('（投递任务后显示 QFM 流图）', w / 2, h / 2);
      return;
    }
    const g = flowGraph(st.qflow);
    // 结构增长重适配：链纵向追加、派生链向右缩进，视野只在首次
    // 绘制时按当时小图定标——不随图增长重适配的话，新链、派生
    // 折线和底部链的节点会落到视口外（看似新渲染未生效）。
    const repN = g.edges.reduce((n, e) => n + (e.kind === 'replace' ? 1 : 0), 0);
    const sig = g.graphs.length + ':' + g.nodes.length + ':' + repN;
    const refit = !!st._refit || sig !== st._flowSig;
    st._flowSig = sig;
    window.FlowDraw.draw(cv, g, { dir: 'lr', height: '100%', refit });
    st._refit = false;
  }

  function renderVars() {
    const box = $('#sysdbg-vars');
    if (!box) return;
    box.innerHTML = st.vars.length ? st.vars.map((v) =>
      `<div class="dbg-var"><div class="dv-name">${esc(v.name)}</div>` +
      `<div class="dv-meta">ctx=${v.context} · si=${v.si} · ${v.size}B</div>` +
      `<div class="dv-data">${esc(v.data || '')}</div></div>`).join('')
      : '<div class="ide-item ide-empty">暂无变量快照</div>';
  }

  function renderStat() {
    const el = $('#sysdbg-stat');
    if (!el) return;
    const n = (st.qflow && st.qflow.nodes || []).length;
    const e = (st.qflow && st.qflow.edges || []).length;
    const cn = (st.qflow && Array.isArray(st.qflow.chains)) ? st.qflow.chains.length : 0;
    el.textContent = `sandbox=${st.sandboxId} · ${st.started ? '循环已启动' : '循环未启动'} · 第 ${st.step} 轮` +
      `${st.finished ? ' · 本轮已收敛' : ''} · ${cn} 链 · 节点 ${n} · 边 ${e}`;
    const pb = $('#sysdbg-play');
    if (pb) pb.textContent = st.playing ? '停止' : '自动步进';
  }

  function renderAll() { renderStat(); draw(); renderVars(); }

  async function op(name, params) {
    try {
      status('系统调试：' + name + '…');
      const r = await call(name, Object.assign({ id: st.sandboxId }, params || {}));
      if (r && r.ok === false) throw new Error(r.err || ('code=' + (r.payload && r.payload.code)));
      note(name + ' → ok', r && r.payload);
      return r && r.payload;
    } catch (e) {
      note(name + ' → fail', String(e.message || e));
      status('系统调试失败：' + (e.message || e));
      return null;
    }
  }

  async function doStep() {
    if (st.stepping) return true;
    st.stepping = true;
    try {
      const p = await op('step', {});
      if (!p) { status('系统调试：沙盒无响应（引擎可能已冻结，可在沙盒面板重启 dbg）'); return false; }
      st.step = Number(p.step) || st.step;
      st.finished = !!p.finished;
      st.solution = p.solution || st.solution;
      // 恒赋值：qflow/vars 缺省或为空序（[]）时清空旧值——
      // 引擎拆除/daemon 冻结时旧帧必须消失，不能残留显示。
      st.vars = Array.isArray(p.vars) ? p.vars : [];
      st.qflow = (p.qflow && Array.isArray(p.qflow.nodes)) ? p.qflow
        : { source: '', chains: [], nodes: [], edges: [] };
      renderAll();
      status(`系统调试：第 ${st.step} 轮${st.finished ? ' · 已收敛' : ''}`);
      return true;
    } finally { st.stepping = false; }
  }

  async function refreshTasks() {
    const sel = $('#sysdbg-task');
    if (!sel) return;
    let p = await op('taskList', {});
    let items = (p && Array.isArray(p.items)) ? p.items : [];
    // BSDM 字典是 inspire.start 时装入的内存结构——daemon 换代/未启动
    // 循环时列表恒空。空结果即幂等重跑 inspireStart（重新确保
    // 0xFF00 语境+BSDM+启发循环并重灌字典），再取一次。
    if (!items.length) {
      const sp = await op('inspireStart', {});
      if (sp && Number(sp.code) === 1) { st.started = true; renderStat(); }
      p = await op('taskList', {});
      items = (p && Array.isArray(p.items)) ? p.items : [];
    }
    const prev = sel.value;
    sel.innerHTML = items.length
      ? items.map((t) => `<option value="${esc(t.name)}">${esc(t.name)}</option>`).join('')
      : '<option value="">（字典无可用任务）</option>';
    if (items.some((t) => t.name === prev)) sel.value = prev;
    note('taskList → ' + items.length + ' 个任务键');
  }

  async function doPost() {
    const sel = $('#sysdbg-task');
    const name = sel && sel.value ? sel.value.trim() : '';
    if (!name) { status('请选择要投递的启发任务'); return false; }
    const count = Number($('#sysdbg-count').value) || 1;
    const dupEl = $('#sysdbg-dup');
    const dup = (dupEl && dupEl.checked) || count > 1 ? 1 : 0;
    const p = await op('taskPost', { name, count, dup });
    if (!p) return false;
    st.finished = false;
    await doStep();
    return true;
  }

  function bindOnce() {
    const r = root();
    if (!r || st.ready) return;
    st.ready = true;
    r.innerHTML =
      '<div class="plug-row sysdbg-toolbar">' +
      '  <input class="ide-input" id="sysdbg-id" value="dbg" title="沙盒ID" style="width:80px">' +
      '  <span class="ide-hint" id="sysdbg-stat"></span>' +
      '</div>' +
      '<div class="sysdbg-main">' +
      '  <div class="dbg-vars">' +
      '    <div class="dbg-vars-head">启发任务</div>' +
      '    <div class="sysdbg-form">' +
      '      <label>启发任务<select class="ide-input" id="sysdbg-task"></select></label>' +
      '      <label>投递数<input class="ide-input" id="sysdbg-count" type="number" min="1" value="1"></label>' +
      '      <label class="sysdbg-dup"><input id="sysdbg-dup" type="checkbox">重复投递</label>' +
      '      <div class="plug-row">' +
      '        <button class="ws-btn ws-btn-small" id="sysdbg-refresh">刷新任务</button>' +
      '        <button class="ws-btn ws-btn-small ws-btn-accent" id="sysdbg-post">投递 Pending</button>' +
      '      </div>' +
      '      <div class="plug-row">' +
      '        <button class="ws-btn ws-btn-small" id="sysdbg-step">步进一轮</button>' +
      '        <button class="ws-btn ws-btn-small" id="sysdbg-play">自动步进</button>' +
      '        <button class="ws-btn ws-btn-small" id="sysdbg-exit">退出调试</button>' +
      '      </div>' +
      '      <div class="ide-hint">任务取自各解法字典，投递后由自举构建统一匹配解法。' +
      '勾选「重复投递」或投递数&gt;1 时跳过同名去重，同键可挂多个 Pending。</div>' +
      '    </div>' +
      '    <div class="dbg-vars-head">变量快照</div>' +
      '    <div class="dbg-vars-list" id="sysdbg-vars"></div>' +
      '  </div>' +
      '  <div class="dbg-flow sysdbg-flow"><canvas id="sysdbg-canvas"></canvas>' +
      '    <div class="dbg-flow-tip">拖拽平移 · 滚轮缩放 · 双击复位</div></div>' +
      '  <div class="dbg-vars"><div class="dbg-vars-head">操作日志</div>' +
      '    <pre class="plug-out sysdbg-log" id="sysdbg-log"></pre></div>' +
      '</div>';

    $('#sysdbg-id').addEventListener('change', (e) => {
      st.sandboxId = e.target.value.trim() || 'dbg';
      st.started = false;
      renderStat();
      autoStart();
    });
    $('#sysdbg-refresh').addEventListener('click', refreshTasks);
    $('#sysdbg-post').addEventListener('click', doPost);
    $('#sysdbg-step').addEventListener('click', doStep);
    $('#sysdbg-play').addEventListener('click', async () => {
      if (st.playing) { st.playing = false; renderStat(); return; }
      st.playing = true; renderStat();
      while (st.playing && !st.finished) {
        if (!(await doStep())) break;
        await new Promise((r2) => setTimeout(r2, 80));
      }
      st.playing = false; renderStat();
    });
    $('#sysdbg-exit').addEventListener('click', async () => {
      st.playing = false;
      await op('exit', {});
      st.started = false; st.step = 0; st.finished = false; st.qflow = null; st.vars = [];
      st._flowSig = '';
      renderAll();
    });
    renderAll();
  }

  window.addEventListener('qa-tab-open', (e) => {
    if (e.detail !== 'sysdbg') return;
    bindOnce();
    autoStart();
  });
})();
