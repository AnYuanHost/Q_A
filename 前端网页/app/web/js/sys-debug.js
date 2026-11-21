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
      const ns = (ch.nodes || []).map((n) => ({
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
    const keepChain = new Set();   // 参与"匹配替换"的链（端点）
    const keptLinks = [];
    // 强制口径：只有"父侧节点是**启发占位节点**（inspire）"的派生才算
    // 匹配替换关系；投递器（PostKeyed/PostInspire/Poster）与任务键投递
    // 产生的派生一律不画，也不参与分层。
    const isReplaceLink = (l) => {
      if (!(l && l.from && l.to)) return false;
      const pi = gIdxOf.get(l.from);
      if (pi == null) return false;
      const P = (chainNs[pi] || []).find((n) => n.id === l.from);
      return !!(P && P.inspire);
    };
    (q.links || []).forEach((l) => {
      if (!(l && l.from && l.to)) return;
      if (!isReplaceLink(l)) return;
      const pi = gIdxOf.get(l.from), ci = gIdxOf.get(l.to);
      if (pi == null || ci == null || pi === ci) return;
      if (graphs[ci].parent == null) graphs[ci].parent = pi;
      keepChain.add(pi); keepChain.add(ci); keptLinks.push(l);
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
    // 强制口径：只保留"参与匹配替换"的链——替换链的两端，或自身持有
    // 启发占位节点的链（那是替换发生的上层）。**纯投递链一律不画**。
    const hasInspire = (ci) => (chainNs[ci] || []).some((n) => n.inspire);
    const keepAll = new Set();
    chains.forEach((ch, ci) => {
      if (keepChain.has(ci) || hasInspire(ci)) keepAll.add(ci);
    });
    let hiddenChains = 0;
    chains.forEach((ch, ci) => {
      if (!keepAll.has(ci)) { hiddenChains++; return; }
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
    // 强制口径：汇聚边是"子图结果闸住父链后继"，方向由下回上，
    // 不属于"上层→下层"的替换关系，一律不画。
    const SHOW_JOIN = false;
    (SHOW_JOIN ? (q.links || []) : []).forEach((l) => {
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
    // 强制口径：**不画分支候选**。catalog 里那些"可投递但本轮未投递"的
    // 候选（含 Op<符号>KeyS 声明的候选集）是分支/投递语义，不是匹配替换
    // 关系，本视图一律不呈现，只把条数记进图注以便排查。
    const allCat = (q && Array.isArray(q.catalog)) ? q.catalog : [];
    let hiddenCandidates = allCat.length;
    const cat = [];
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
        // 强制口径：分支候选不渲染（见上），这里只保留计数，不再产出节点。
        if (c && c.state !== 'idle') hiddenCandidates++;
        return;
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
    // 被隐藏链的带剔除（保留顺序与 parent 下标引用不受影响：parent 只引用保留者）
    for (let i = 0; i < graphs.length; i++) {
      if (!keepAll.has(i)) graphs[i].hidden = true;
    }
    return { nodes, edges, graphs, hiddenChains, hiddenCandidates };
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
    // 强制口径：被隐藏的带（纯投递链）不进入绘制数据
    const shownGraphs = g.graphs.filter((x) => !x.hidden);
    const shownIds = new Set();
    shownGraphs.forEach((x) => (x.layers || []).forEach((L) => L.forEach((id) => shownIds.add(id))));
    const drawG = {
      nodes: g.nodes.filter((n) => shownIds.has(n.id)),
      edges: g.edges.filter((e) => shownIds.has(e.from) && shownIds.has(e.to)),
      graphs: shownGraphs,
    };
    const repN = drawG.edges.reduce((n, e) => n + (e.kind === 'replace' ? 1 : 0), 0);
    const sig = drawG.graphs.length + ':' + drawG.nodes.length + ':' + repN;
    const refit = !!st._refit || sig !== st._flowSig;
    st._flowSig = sig;
    window.FlowDraw.draw(cv, drawG, { dir: 'tb', height: '100%', refit });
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
    // 绘制口径：只画"经匹配启发性节点达成的替换关系"，其余（投递链/分支候选）
    // 一律隐藏并在此如实计数——避免"统计说很多条、图上只有几条"的误读。
    const g = flowGraph(st.qflow);
    const shownChains = g.graphs.filter((x) => !x.hidden).length;
    const shownRepl = g.edges.filter((e) => e.kind === 'replace').length;
    el.textContent = `sandbox=${st.sandboxId} · ${st.started ? '循环已启动' : '循环未启动'} · 第 ${st.step} 轮` +
      `${st.finished ? ' · 本轮已收敛' : ''} · ${c.chains} 链 · 节点 ${c.nodes} · 边 ${c.edges}` +
      ` · 替换关系 ${shownRepl}（显示 ${shownChains} 链` +
      (g.hiddenChains ? ` · 隐藏 ${g.hiddenChains} 条投递链` : '') +
      (g.hiddenCandidates ? ` · 隐藏 ${g.hiddenCandidates} 条分支候选` : '') + '）';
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
      '<div class="plug-row sysdbg-legend-row"><span class="sysdbg-legend" id="sysdbg-legend"></span></div>' +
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
