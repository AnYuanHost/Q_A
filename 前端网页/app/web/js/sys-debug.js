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

  // 入口名 → 实际投递键。下拉里显示的是**顶层方案名**（例如
  // `ParadigmSyllogismCaseViewSource`），它抛出的问句键是另一个名字
  // （`ParadigmSyllogismCaseView`）。投递必须用后者：链里等待的是那个占位，
  // 用方案名当键会抛出一个没人认领的节点。内核侧同样按字典做这层解析，
  // 这里是让 register 的模板也指向真方案。
  const entryTargets = new Map();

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
   * 每条链独立分层成一带（FlowDraw tb 模式按 graphs 顺序向右排带、
   * 链内向下展开、派生链从锚点行向右衍生）；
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
    const chainNs = [], chainEs = [];
    chains.forEach((ch, ci) => {
      // 过滤掉 id 缺失的脏节点：它们会进 layers 却查不到 nodes 表，
      // 布局阶段 nodeSize(undefined) 直接抛错，把整张图和自动步进一起打断。
      const ns = (ch.nodes || [])
        .filter((n) => n && n.id != null && n.id !== '')
        .map((n) => ({
          id: n.id, label: n.label, state: n.state, stateText: n.stateText,
          addr: n.addr, inspire: !!n.inspire,
        }));
      chainNs.push(ns);
      chainEs.push((ch.edges || []).slice());
      ns.forEach((n) => gIdxOf.set(n.id, ci));
      // 完成的解决方案不撤带：标签加后缀，新链永远追加在既有带之下。
      const tag = ch.state === 'done' ? ' [完成]'
        : ch.state === 'waiting' ? ' [等待启发]'
        : ch.state === 'pending' ? ' [挂起]' : '';
      graphs.push({ label: (ch.key || '') + tag, layers: null, parent: null, anchor: null });
    });
    // 跨链派生：links[] = {from=父链启发占位, to=子链入口}。
    // 启发占位本身就是子链的「投递 Pending」链头——克隆进子带
    // （镜像实时 state/inspire：挂起期即呈蓝色 Pending 卡），
    // 使每条衍生链都显示自己的挂起头节点。
    const kidsOf = new Map(); // 父链下标 -> [子链下标]
    (q.links || []).forEach((l) => {
      if (!(l && l.from && l.to)) return;
      const pi = gIdxOf.get(l.from), ci = gIdxOf.get(l.to);
      if (pi == null || ci == null || pi === ci) return;
      if (graphs[ci].parent == null) graphs[ci].parent = pi;
      if (!kidsOf.has(pi)) kidsOf.set(pi, []);
      if (!kidsOf.get(pi).includes(ci)) kidsOf.get(pi).push(ci);
      graphs[ci].anchor = l.from; // 布局锚：子带从占位所在行向右展开
      const P = chainNs[pi].find((n) => n.id === l.from);
      let headId = null;
      if (P) {
        headId = 'c' + ci + '_h' + (P.addr != null ? P.addr : l.from);
        if (!chainNs[ci].some((n) => n.id === headId)) {
          chainNs[ci].unshift(Object.assign({}, P, { id: headId, head: true }));
          chainEs[ci].push({ from: headId, to: l.to });
        }
      }
      // replace 边：真实占位 -> 子链头节点（水平向右展开），
      // 不再从父链首节点出发（那是视觉近似，替换点其实在占位处）。
      edges.push({ from: l.from, to: headId || l.to, kind: 'replace' });
    });
    chains.forEach((ch, ci) => {
      graphs[ci].layers = layersOf(chainNs[ci], chainEs[ci]);
      nodes.push(...chainNs[ci]);
      edges.push(...chainEs[ci]);
    });
    // join 汇聚边：子图叶子链的末端节点 -> 占位在父链内的直接后继。
    // 子图替换后原图后续节点要等「子图内全部解决」才继续——
    // 汇聚源取子孙子树中的叶链（无下游派生的链）末端，逐条落回。
    const leafOf = (gi, seen) => {
      if (seen.has(gi)) return [];
      seen.add(gi);
      const kids = kidsOf.get(gi);
      if (!kids || !kids.length) return [gi];
      let out = [];
      kids.forEach((k) => { out = out.concat(leafOf(k, seen)); });
      return out;
    };
    const joinSeen = new Set();
    (q.links || []).forEach((l) => {
      if (!(l && l.from && l.to)) return;
      const pi = gIdxOf.get(l.from), ci = gIdxOf.get(l.to);
      if (pi == null || ci == null || pi === ci) return;
      // 占位在父链内的直接后继（它们是被子图结果闸住的节点）
      const succ = chainEs[pi].filter((e) => e.from === l.from).map((e) => e.to);
      if (!succ.length) return;
      leafOf(ci, new Set()).forEach((leaf) => {
        const les = chainEs[leaf] || [];
        const out = new Set(les.map((e) => e.from));
        (chainNs[leaf] || []).forEach((n) => {
          if (out.has(n.id)) return;
          succ.forEach((s) => {
            const k = n.id + '>' + s;
            if (joinSeen.has(k)) return;
            joinSeen.add(k);
            edges.push({ from: n.id, to: s, kind: 'join' });
          });
        });
      });
    });
    // catalog：把「可投递但本轮未投递」的方案也画出来（灰色 idle 节点），
    // 每个方案单独一条带，独占一格图例，避免被误读成"该方案不存在"。
    //
    // 但「单独一条带」会让候选节点变成无父孤岛——分支控制的语义是
    // 「一个（或一组固定）节点有多个匹配任务，候选的父任务与该节点同构」，
    // 所以候选必须挂到它声明/被推导出的父任务带里，否则调试图上就只剩
    // 一堆「没人指向的节点」。catalog[].parent 由后端投递归属解析给出。
    const cat = (q && Array.isArray(q.catalog)) ? q.catalog : [];
    if (cat.length) {
      const cleanKey = (s) => String(s == null ? '' : s)
        .replace(/ \[(完成|等待启发|挂起|未投递|posted|built|idle)\]$/, '');
      const keyOfGraph = new Map();
      graphs.forEach((g, gi) => { keyOfGraph.set(cleanKey(g.label), gi); });
      const shown = new Set(Array.from(keyOfGraph.keys()));
      // 分支锚点：首选投递器节点（真正的派生发生处），否则取该带末层末节点。
      const anchorOf = (gi) => {
        const ns = chainNs[gi] || [];
        const poster = ns.find((n) => /PostKeyed|PostInspire|Poster/i.test(String(n.label || '')));
        if (poster) return poster.id;
        const ls = graphs[gi].layers || [];
        const last = ls.length ? ls[ls.length - 1] : [];
        return last.length ? last[last.length - 1] : (ns.length ? ns[ns.length - 1].id : null);
      };
      cat.forEach((c) => {
        if (!c || !c.key) return;
        if (shown.has(String(c.key))) return;
        shown.add(String(c.key));
        const nid = 'cat_' + c.key;
        const stt = c.state === 'idle' ? 'idle' : (c.state || 'idle');
        const nodes2 = [{
          id: nid, label: c.key, state: stt,
          stateText: stt === 'idle' ? '未投递' : stt,
          addr: null, inspire: false, catalog: true,
        }];
        nodes.push(...nodes2);
        const pi = c.parent ? keyOfGraph.get(String(c.parent)) : null;
        if (pi != null && graphs[pi] && graphs[pi].layers) {
          // 归入父任务带：追加一层，并从分支锚点引一条 replace 边。
          graphs[pi].layers.push([nid]);
          const a = anchorOf(pi);
          if (a) edges.push({ from: a, to: nid, kind: 'replace' });
          graphs[pi].candidates = (graphs[pi].candidates || 0) + 1;
          return;
        }
        // idle = 本轮从未投递，本来就不可能有父任务；只有真跑过（posted/built）
        // 却没有父的才是值得报警的「悬空父任务」。
        const tail = c.parent ? ' ←' + c.parent
          : (stt === 'idle' ? '' : ' ←无父任务');
        graphs.push({
          label: c.key + (stt === 'idle' ? ' [未投递]' : ' [' + stt + ']') + tail,
          layers: [nodes2], parent: null, anchor: null,
        });
      });
    }
    return { nodes, edges, graphs };
  }

  /* 节点/边总量：后端新格式把存活节点放在 chains[] 内，顶层 nodes/edges
   * 为空（链式流图）。只判顶层会误判成"无图"——早期版本因此投递成功却
   * 一直显示占位文字。统一走这个汇总口径。 */
  function qflowCounts(q) {
    if (!q) return { nodes: 0, edges: 0, chains: 0 };
    const chains = Array.isArray(q.chains) ? q.chains : [];
    let n = (q.nodes || []).length;
    let e = (q.edges || []).length;
    chains.forEach((ch) => {
      n += (ch && ch.nodes || []).length;
      e += (ch && ch.edges || []).length;
    });
    return { nodes: n, edges: e, chains: chains.length };
  }

  function draw() {
    const cv = $('#sysdbg-canvas');
    if (!cv || !window.FlowDraw) return;
    // 面板默认 hidden（#sysdbg-root 在 data-tab="sysdbg" 的隐藏容器里）。
    // 隐藏时 clientWidth=0，绘制会落到 0 宽画布上——切到面板后看起来就是
    // "什么都没有"。这里记一个待绘标记，由 ResizeObserver 在面板首次可见
    // （尺寸从 0 变为非 0）时补绘一次。
    if (!cv.clientWidth || !cv.clientHeight) { st._needDraw = true; return; }
    const cnt = qflowCounts(st.qflow);
    if (!cnt.nodes) {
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
    const repN = g.edges.reduce((n, e) => n + (e.kind === 'replace' || e.kind === 'join' ? 1 : 0), 0);
    const sig = g.graphs.length + ':' + g.nodes.length + ':' + repN;
    const refit = !!st._refit || sig !== st._flowSig;
    st._flowSig = sig;
    try {
      window.FlowDraw.draw(cv, g, { dir: 'tb', height: '100%', refit });
    } catch (e) {
      // 单次绘制失败不许打断调用方（自动步进循环/变量刷新都走这里）。
      console.error('[sysdbg] FlowDraw.draw failed:', e);
    }
    st._refit = false;
  }

  /* 变量快照：服务端以 base64 编码 KeySpace 原始字节（SvcWsB64），
   * 直接显示是一串编码文本。按长度/内容猜类型解出可读值——与脚本调试
   * （ide-panels.js 的 dbgVarParse）同一口径，避免两个工作区显示不一致。 */
  function b64Bytes(b64) {
    try {
      const s = atob(b64 || '');
      const u = new Uint8Array(s.length);
      for (let i = 0; i < s.length; i++) u[i] = s.charCodeAt(i);
      return u;
    } catch { return new Uint8Array(0); }
  }

  function varText(v) {
    const u = b64Bytes(v && v.data);
    if (!u.length) return { t: '（空）', k: '' };
    const dv = new DataView(u.buffer, u.byteOffset, u.byteLength);
    const str = (enc) => {
      try {
        let s = new TextDecoder(enc).decode(u);
        const z = s.indexOf('\0');
        return z >= 0 ? s.slice(0, z) : s;
      } catch { return '(解码失败)'; }
    };
    const hex = () => {
      const b = [];
      for (let i = 0; i < Math.min(u.length, 64); i++) b.push(u[i].toString(16).padStart(2, '0'));
      return b.join(' ') + (u.length > 64 ? ' …' : '');
    };
    if (u.length === 1) return { t: String(u[0] !== 0), k: 'bool' };
    if (u.length === 4) return { t: String(dv.getUint32(0, true)), k: 'uint' };
    const s = str('utf-8');
    if (!/\ufffd/.test(s) && /^[\x20-\x7e\u4e00-\u9fff\-—]*$/.test(s)) {
      return { t: s, k: 'str' };
    }
    return { t: hex(), k: 'hex' };
  }

  function renderVars() {
    const box = $('#sysdbg-vars');
    if (!box) return;
    box.innerHTML = st.vars.length ? st.vars.filter((v) => v && typeof v === 'object').map((v) => {
      const d = varText(v);
      return `<div class="dbg-var"><div class="dv-name">${esc(v.name)}</div>` +
        `<div class="dv-meta">ctx=${v.context} · si=${v.si} · ${v.size}B${d.k ? ' · ' + d.k : ''}</div>` +
        `<div class="dv-data">${esc(d.t)}</div></div>`;
    }).join('')
      : '<div class="ide-item ide-empty">暂无变量快照</div>';
  }

  /* 图例：从 FlowDraw.stateStyleSnapshot() **自动生成**，不手写颜色，
   * 避免「图例与渲染不一致」这类漂移。只列当前图里实际出现的状态，
   * 按数量降序 —— 8 态全列会造成噪音。 */
  const LEGEND_ORDER = ['untractable', 'tra-untractable', 'pending', 'wait',
    'tractable', 'success', 'processed', 'done', 'zero', 'idle'];

  function renderLegend() {
    const el = $('#sysdbg-legend');
    if (!el || !window.FlowDraw || !window.FlowDraw.stateStyleSnapshot) return;
    const S = window.FlowDraw.stateStyleSnapshot();
    const keyOf = window.FlowDraw.stateKey || ((s) => String(s || '').toLowerCase());
    // 统计当前 qflow 里各状态数量
    const cnt = new Map();
    const walk = (nodes) => (nodes || []).forEach((n) => {
      if (!n || !n.state) return;
      const k = keyOf(n.state);
      cnt.set(k, (cnt.get(k) || 0) + 1);
    });
    const q = st.qflow || {};
    (q.chains || []).forEach((ch) => walk(ch.nodes));
    walk(q.nodes);
    if (!cnt.size) { el.textContent = ''; return; }
    const parts = [];
    LEGEND_ORDER.forEach((k) => {
      const n = cnt.get(k);
      if (!n || !S[k]) return;
      const sp = S[k];
      const stroke = 'display:inline-block;width:14px;height:10px;' +
        'border:2px solid ' + sp.color + ';border-radius:2px;' +
        (sp.fill ? 'background:' + sp.color + '55;' : '') +
        'vertical-align:middle;margin-right:3px';
      const star = (sp.badge && sp.badge.charAt(0) === '\u2605')
        ? '<b style="color:#ffd166">\u2605</b>' : '';
      parts.push('<span class="sysdbg-lg" title="' + esc(k) + '">' +
        '<i style="' + stroke + '"></i>' + star +
        esc(sp.badge || k) + ' <em>' + n + '</em></span>');
    });
    el.innerHTML = parts.join('');
  }

  function renderStat() {
    const el = $('#sysdbg-stat');
    if (!el) return;
    const c = qflowCounts(st.qflow);
    el.textContent = `sandbox=${st.sandboxId} · ${st.started ? '循环已启动' : '循环未启动'} · 第 ${st.step} 轮` +
      `${st.finished ? ' · 本轮已收敛' : ''} · ${c.chains} 链 · 节点 ${c.nodes} · 边 ${c.edges}`;
    const pb = $('#sysdbg-play');
    if (pb) pb.textContent = st.playing ? '停止' : '自动步进';
  }

  function renderAll() { renderStat(); draw(); renderVars(); renderLegend(); }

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
      // 注意不能用 Array.isArray(qflow.nodes) 判"有图"：链式流图把存活节点
      // 放在 chains[] 内，顶层 nodes 为空序时后端会整个省略该键——
      // 早期版本因此每帧都判失败、把 qflow 换成空结构，表现为"投递成功
      // 但图始终空白、轮次也不涨"。
      st.vars = Array.isArray(p.vars) ? p.vars : [];
      st.qflow = (p.qflow && typeof p.qflow === 'object') ? p.qflow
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
    let names = items.map((t) => String(t.name || '')).filter(Boolean);
    // 入口字典（工作坊知识库）为准：即使引擎刚起、BSDM 还没装载，字典里的
    // 入口也要出现在下拉里；两者取并集，去重后排序。
    try {
      const ep = await op('entryList', {});
      const rows = (ep && ep.items) || [];
      const extra = rows.map((t) => String(t.name || '')).filter(Boolean);
      entryTargets.clear();
      for (const t of rows) {
        const n = String(t.name || '');
        const g = String(t.target || '');
        if (n && g && g !== n) entryTargets.set(n, g);
      }
      names = [...new Set(names.concat(extra))].sort((a, b) => a.localeCompare(b, 'en'));
    } catch { /* 字典读不到就只用 taskList */ }
    const fallback = false;
    // 不再按"全部方案名"兜底：系统调试的启发任务必须是**问答流图视图顶层的
    // 入口节点**，且登记在工作坊知识库的入口字典里；task.list 已按该字典
    // 过滤。列表为空说明"还没登记任何入口"，应当如实显示，而不是把 300+
    // 个方案名铺进下拉（那样投递必然被内核以 entry_not_registered 拒绝）。
    const prev = sel.value;
    sel.innerHTML = names.length
      ? names.map((n) => `<option value="${esc(n)}">${esc(n)}</option>`).join('')
      : '<option value="">（入口字典为空：未登记任何顶层启发任务）</option>';
    if (names.includes(prev)) sel.value = prev;
    note('taskList → ' + items.length + ' 个已登记入口' +
      (names.length ? '' : '；请到工作坊知识库登记入口（inspire.entry）'));
  }

  async function doPost() {
    const sel = $('#sysdbg-task');
    const name = sel && sel.value ? sel.value.trim() : '';
    if (!name) { status('请选择要投递的启发任务'); return false; }
    const count = Number($('#sysdbg-count').value) || 1;
    const dupEl = $('#sysdbg-dup');
    const dup = (dupEl && dupEl.checked) || count > 1 ? 1 : 0;
    // 可选方案模板：留空 = 与任务键同名（旧行为）；
    // 填 <Stem>Source = 由"源头方案"（图1 空、图2 单节点）抛出该问题，
    // 即生产-消费不变式里的纯生产者。
    const stemEl = $('#sysdbg-stem');
    const stem = stemEl && stemEl.value ? stemEl.value.trim() : '';
    // 入口名 → 投递键：下拉显示顶层方案名，实际投递用字典里的 target。
    const key = entryTargets.get(name) || name;
    const p = await op('taskPost', { name: key, count, dup, stem: stem || key });
    if (!p) return false;
    st.finished = false;
    await doStep();
    return true;
  }

  function bindOnce() {
    const r = root();
    if (!r || st.ready) return;
    st.ready = true;
    // 面板可见性观察：canvas 尺寸从 0 变非 0（切到"系统调试"页签）时补绘，
    // 否则隐藏期间的绘制结果不可见，用户会以为"视图里没有问答流图"。
    try {
      if (window.ResizeObserver) {
        const ro = new ResizeObserver(() => {
          const cv = $('#sysdbg-canvas');
          if (cv && cv.clientWidth > 0 && cv.clientHeight > 0 && st._needDraw) {
            st._needDraw = false;
            st._refit = true;
            draw();
          }
        });
        ro.observe(r);
      }
    } catch (_) { /* ignore */ }
    r.innerHTML =
      '<div class="plug-row sysdbg-toolbar">' +
      '  <input class="ide-input" id="sysdbg-id" value="dbg" title="沙盒ID" style="width:80px">' +
      '  <span class="ide-hint" id="sysdbg-stat"></span>' +
      '</div>' +
      '<div class="plug-row sysdbg-legend-row"><span class="sysdbg-legend" id="sysdbg-legend"></span></div>' +
      '<div class="sysdbg-main">' +
      '  <div class="dbg-vars">' +
      '    <div class="dbg-vars-head">启发任务</div>' +
      '    <div class="sysdbg-form">' +
      '      <label>启发任务<select class="ide-input" id="sysdbg-task"></select></label>' +
      '      <label>投递数<input class="ide-input" id="sysdbg-count" type="number" min="1" value="1"></label>' +
      '      <label class="sysdbg-dup"><input id="sysdbg-dup" type="checkbox">重复投递</label>' +
      '      <label title="留空=用与任务同名的方案；填 &lt;Stem&gt;Source 则由源头方案（图1 空）抛出该问题">' +
      '        方案模板<input class="ide-input" id="sysdbg-stem" placeholder="（默认同名）" style="width:150px"></label>' +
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
      try {
        while (st.playing && !st.finished) {
          if (!(await doStep())) break;
          await new Promise((r2) => setTimeout(r2, 80));
        }
      } catch (e) {
        console.error('[sysdbg] auto-step stopped:', e);
        note('自动步进中断：' + (e && e.message ? e.message : String(e)));
      } finally {
        st.playing = false; renderStat();
      }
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
    // 页签刚显示：容器尺寸此刻才非 0，强制重适配 + 补绘一次
    //（否则隐藏期间那次绘制落在 0 宽画布上，看起来"视图里没有流图"）。
    st._refit = true;
    st._needDraw = false;
    setTimeout(() => { try { draw(); } catch (_) { /* ignore */ } }, 0);
  });

  /* 前端启动即连接 dbg 沙盒——不再等进入系统调试页签：live 模式就绪后
   * 幂等执行 autoStart（ensureSandbox → inspect 对账 → inspireStart →
   * refreshTasks 与页签内同一条连接序列）。插件宿主未就绪/离线模式/
   * daemon 仍在冷启动时按保活同节奏重试，成功一次即停（daemon 换代
   * 由页签内 pid 对账在下次 autoStart 时兜底）。 */
  (function armBoot() {
    let tries = 0;
    const tick = () => {
      if (st.started || ++tries > 60) return;
      if (!window.QAPluginHost ||
          (window.DataSource && DataSource.mode && DataSource.mode !== 'live')) {
        setTimeout(tick, 3000);
        return;
      }
      bindOnce();
      autoStart();
      setTimeout(tick, 5000);
    };
    const kick = () => setTimeout(tick, 1200);
    if (document.readyState === 'loading') window.addEventListener('DOMContentLoaded', kick);
    else kick();
  })();
})();
