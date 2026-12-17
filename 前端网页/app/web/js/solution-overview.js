/**
 * 全部解决方案视图演示 —— 单画布世界坐标渲染
 *
 * 数据：GET /api/v1/solutions/graphs → {items:[{stem,base,g,parentSigs}], edges:[{from,to,nodes,rel,check}]}
 *
 * 连接关系（强制口径，禁止违反；2026-11-22 修订）：
 *   本视图渲染两类关系：
 *     ① `rel='branch'` —— 分支候选：候选方案图1 的启发性节点与父方案待消费的
 *        占位节点**同构**（如 RealCalcToInt* 的图1 都是同一个 `RealCalc`），
 *        运行时按符号择一构建，因此候选必须被父方案指向，不能当成孤立顶层；
 *     ② `rel='placeholder'` —— 父方案实现图里 label==子方案名 的启发占位节点，
 *        构建期由匹配替换。
 *   以下两类**一律不渲染**，也不得在此视图中恢复：
 *     `rel='post'`   —— 任务投递（运行时抛任务键另起一条链，不是子图关系）
 *     `rel='task'`   —— 任务字典键投递（目标不是方案）
 *   且所有关系必须**上层指向下层**（layer(t) -> layer(t+1)），
 *   反层/同层的关系一律不进入布局。
 *
 * 布局（依赖分层，Sugiyama 式）：
 *   1) 先把强连通分量折叠（UiFrameA↔B 这类互指对），分量图层 = max(父分量层)+1，
 *      迭代松弛到不动点——保证**每条边都从第 t 层指向第 t+1 层**（同分量内的互指边
 *      走同层拱线）。
 *   2) 跨多层的边在中间层插入**哑节点**（窄条），把长边拆成逐层短段。
 *      这是"连线不再穿过别人的框"的关键：逐层段只在行间隙里横走，
 *      垂直段落在哑节点的窄槽里。
 *   3) 层内顺序用重心法（barycenter）上下各扫若干轮，减少交叉。
 *   4) 没有任何边的方案（孤岛）不参与分层，统一放在底部的网格带里，
 *      与依赖图明确分开。
 *   5) 指向不存在方案的边**不丢弃**：画成红色断头 + ⚠ 缺失目标名（服务端刻意保留，
 *      那是真实的 .pi 绑定错误）。
 *
 * 边样式：电路板式正交走线——出入点沿框缘散开、垂直出框 →
 *   间隙通道内横走 → 垂直入框；行间隙按过线数动态预留通道空间。
 * 渲染优化：
 *   - 世界坐标 + 视口剔除（视口外整框跳过，边亦然）；
 *   - LOD：缩放 < LOD_DETAIL 时框内改贴一次性栅格化的缩略图位图
 *     （懒生成缓存于 it.thumb，drawImage 按 scrollY 取源矩形），
 *     缩放 < LOD_LABEL 时不画边标签；
 *   - 初始适配只看**依赖图部分**（scene.core），孤岛带在下方，不拉低初始缩放；
 *   - 按需重绘（交互事件驱动，无轮询）。
 */
(function () {
  'use strict';

  /* 状态色/中文。**优先复用 flow-draw.js 的单一事实源**
   * （FlowDraw.stateStyleSnapshot），仅在它未加载时回退到本地副本，
   * 避免两处配色表各自漂移。 */
  const COLORS_FALLBACK = {
    zero: '#5c6670', processed: '#4a90d9', tractable: '#57c98b', pending: '#2b63d9',
    untractable: '#2f8fff', wait: '#f2c94c', success: '#27ae60', 'tra-untractable': '#e8890c',
  };
  const COLORS = (() => {
    const fd = window.FlowDraw;
    if (fd && typeof fd.stateStyleSnapshot === 'function') {
      const snap = fd.stateStyleSnapshot();
      const m = {};
      for (const k of Object.keys(snap)) m[k] = snap[k].color;
      return m;
    }
    return COLORS_FALLBACK;
  })();
  const STATE_TEXT = {
    zero: '零态', processed: '已处理', tractable: '可执行', pending: '挂起',
    untractable: '不可执行', wait: '等待中', success: '成功', 'tra-untractable': '待前驱',
  };
  /** 状态名归一：.lan 声明态为大写，运行时快照为小写——统一成小写键 */
  const stateKey = (s) => {
    const t = String(s || '').toLowerCase();
    return t === 'trauntractable' ? 'tra-untractable' : t;
  };

  /* 布局常量（与 FlowDraw 上→下布局同口径，整体紧凑化） */
  const TITLE_H = 34;      // 框标题栏高
  const BOX_BTN_W = 38;    // 方案框右上角「概述」按钮宽
  const BOX_BTN_H = 20;    // 方案框右上角「概述」按钮高
  const INNER_BTN_W = 30;  // 框内流图节点右侧「概述」按钮宽
  const INNER_BTN_H = 17;  // 框内流图节点右侧「概述」按钮高
  const NODE_H = 40;       // 节点卡高
  const GAP_Y = 50;        // 层距
  const GAP_X = 30;        // 同层节点间距
  const PAD_Y = 24;        // 图内首层顶距
  const GRAPH_GAP = 12;    // 相邻图块间距
  const COL_GAP = 54;      // 同层框间距
  const ROW_GAP = 66;      // 层间行距（走线通道按过线数在其上追加）
  const BOX_PAD = 22;      // 框内容左右留白
  const BOX_MAX_H = 560;   // 框高上限：超出部分经框内上下滚动条查看
  const SCROLL_W = 8;      // 框内滚动条宽（世界单位）
  const LOD_DETAIL = 0.42; // 低于此缩放不画框内节点（改贴缩略图）
  const LOD_LABEL = 0.6;   // 低于此缩放不画边标签
  const THUMB_W = 340;     // 缩略图位图宽上限（px）
  const THUMB_H = 480;     // 缩略图位图高上限（px）
  const DUMMY_W = 16;      // 哑节点（跨层边的中间承载体）窄槽宽
  const DUMMY_GAP = 14;    // 哑节点与相邻框的间距
  const LANE = 11;         // 走线通道间距
  const BARY_PASSES = 4;   // 重心法上下扫描轮数

  function textWidth(s, asciiPx) {
    let w = 0;
    for (const ch of String(s || '')) w += ch.charCodeAt(0) > 0x2e80 ? asciiPx + 5 : asciiPx;
    return w;
  }
  function nodeSize(n) {
    return { w: Math.max(146, Math.min(340, textWidth(n.label, 7) + 64)), h: NODE_H };
  }

  /** 方案内节点：上→下分层布局（与 FlowDraw.layout tb 同构），返回 {pos, w, h} */
  function layoutInner(g) {
    const pos = new Map();
    const byId = new Map();
    let maxW = 110;
    (g.nodes || []).forEach((n) => { byId.set(n.id, n); maxW = Math.max(maxW, nodeSize(n).w); });
    let cursorY = PAD_Y, innerW = maxW;
    (g.graphs || []).forEach((gr, gi) => {
      gr.layers.forEach((ids, li) => {
        const y = cursorY + li * GAP_Y;
        const ws = ids.map((id) => nodeSize(byId.get(id) || { label: '' }).w);
        const total = ws.reduce((s, w) => s + w, 0) + GAP_X * (ids.length - 1);
        innerW = Math.max(innerW, total);
        let x = -total / 2;
        ids.forEach((id, i) => {
          x += ws[i] / 2;
          pos.set(id, { x, y, gi });
          x += ws[i] / 2 + GAP_X;
        });
      });
      cursorY += gr.layers.length * GAP_Y + GRAPH_GAP;
    });
    return { pos, byId, w: innerW, h: Math.max(60, cursorY - GRAPH_GAP + 10) };
  }

  /** 电路板式正交折线路径：逐拐角 arcTo 圆角，短段自动收缩半径 */
  function pcbPath(ctx, pts, r) {
    ctx.moveTo(pts[0].x, pts[0].y);
    for (let i = 1; i < pts.length - 1; i++) {
      const p0 = pts[i - 1], p1 = pts[i], p2 = pts[i + 1];
      const d1 = Math.hypot(p1.x - p0.x, p1.y - p0.y);
      const d2 = Math.hypot(p2.x - p1.x, p2.y - p1.y);
      const rr = Math.min(r, d1 / 2, d2 / 2);
      if (!d1 || !d2 || rr <= 0.5) { ctx.lineTo(p1.x, p1.y); continue; }
      ctx.lineTo(p1.x - (p1.x - p0.x) / d1 * rr, p1.y - (p1.y - p0.y) / d1 * rr);
      ctx.arcTo(p1.x, p1.y,
        p1.x + (p2.x - p1.x) / d2 * rr, p1.y + (p2.y - p1.y) / d2 * rr, rr);
    }
    ctx.lineTo(pts[pts.length - 1].x, pts[pts.length - 1].y);
  }

  /** 框内流图绘制：实时渲染与缩略图栅格化共用。
   *  c2 目标上下文（已含世界→输出变换）；x,y 为框左上世界坐标；
   *  scrollY 内容滚动偏移；clipH 裁剪高度（实时=可视区高，缩略图=全内容高）。 */
  function paintInner(c2, it, x, y, scrollY, clipH) {
    const ox = it.x, oy = y + TITLE_H - scrollY;
    c2.save();
    c2.beginPath();
    c2.rect(x, y + TITLE_H, it.boxW, clipH);
    c2.clip();
    // ── 前置 / 后置问答流图的分界横线 ──
    // `.lan` 第一个 `{}` = 前置问答流图（被本方案移除的父问题节点），
    // 第二个 `{}` = 后置问答流图（本方案新增的子任务链）。两段在图里
    // 纵向堆叠，这里用一条横线把它们分开，避免"整块图"读成一条连续链。
    //
    // **前置图为空也要画线并明确标注**：源头方案（`<Stem>Source`）图1 是空的，
    // 它没有可分割的两段——这条线画在后置段顶部之上，文字写明"前置问答流图为空"，
    // 让"没有前置可移除"成为画面上的一等事实，而不是靠读者猜。
    const preG = it.g.graphs && it.g.graphs[0];
    const postG = it.g.graphs && it.g.graphs[1];
    const hasPre = !!(preG && preG.layers.length);
    const hasPost = !!(postG && postG.layers.length);
    if (hasPost) {
      let preBottom = -Infinity, postTop = Infinity;
      for (const n of it.g.nodes) {
        const p = it.lay.pos.get(n.id);
        if (!p) continue;
        if (n.graph === 0) preBottom = Math.max(preBottom, p.y + nodeSize(n).h / 2);
        else if (n.graph === 1) postTop = Math.min(postTop, p.y - nodeSize(n).h / 2);
      }
      let sep = null, label = '', labelBelow = false;
      if (hasPre && Number.isFinite(preBottom) && Number.isFinite(postTop) && postTop > preBottom) {
        sep = (preBottom + postTop) / 2;
        label = '\u524d\u7f6e \u2191 / \u540e\u7f6e \u2193';
      } else if (!hasPre && Number.isFinite(postTop)) {
        // 源头框的内容顶部只有 PAD_Y+GRAPH_GAP 的空白：线贴到后置段上方 14px、
        // 标签紧贴线下 9px，既不压到首行节点卡，也不会被 clip 裁掉。
        sep = Math.max(6, postTop - 14);
        label = '\u524d\u7f6e\u95ee\u7b54\u6d41\u56fe\u4e3a\u7a7a';
        labelBelow = true;
      }
      if (sep != null) {
        const halfW = it.boxW / 2 - 10;
        c2.beginPath();
        c2.strokeStyle = hasPre ? 'rgba(126,178,255,0.55)' : 'rgba(120,220,170,0.6)';
        c2.lineWidth = 1.2;
        c2.setLineDash([7, 4]);
        c2.moveTo(ox - halfW, oy + sep);
        c2.lineTo(ox + halfW, oy + sep);
        c2.stroke();
        c2.setLineDash([]);
        c2.font = '9.5px Consolas, monospace';
        c2.textAlign = 'left';
        c2.fillStyle = hasPre ? 'rgba(126,178,255,0.8)' : 'rgba(120,220,170,0.9)';
        c2.fillText(label, ox - halfW + 4, oy + sep + (labelBelow ? 9 : -4));
      }
    }
    // 内边
    c2.strokeStyle = 'rgba(242,169,59,0.22)';
    c2.lineWidth = 1;
    for (const e of it.g.edges) {
      const pa = it.lay.pos.get(e.from), pb = it.lay.pos.get(e.to);
      if (!pa || !pb) continue;
      c2.beginPath();
      c2.moveTo(ox + pa.x, oy + pa.y + NODE_H / 2);
      c2.bezierCurveTo(ox + pa.x, oy + pa.y + NODE_H / 2 + 22, ox + pb.x, oy + pb.y - NODE_H / 2 - 22, ox + pb.x, oy + pb.y - NODE_H / 2);
      c2.stroke();
    }
    // 节点卡
    c2.textAlign = 'center';
    for (const n of it.g.nodes) {
      const p = it.lay.pos.get(n.id);
      if (!p) continue;
      const sz = nodeSize(n);
      // 挂起/占位家族蓝色系：Pending=深蓝、Untractable=浅蓝，按声明态着色
      const sk = stateKey(n.state);
      const c = COLORS[sk] || '#5c6670';
      const nx = ox + p.x - sz.w / 2, ny = oy + p.y - sz.h / 2;
      c2.beginPath();
      c2.fillStyle = 'rgba(16,20,26,0.95)';
      c2.strokeStyle = c; c2.lineWidth = 1.2;
      if (c2.roundRect) c2.roundRect(nx, ny, sz.w, sz.h, 7);
      else c2.rect(nx, ny, sz.w, sz.h);
      c2.fill(); c2.stroke();
      const textX = ox + p.x - (INNER_BTN_W + 4) / 2;
      c2.font = '11px Consolas, monospace';
      c2.fillStyle = c;
      c2.fillText(n.label, textX, oy + p.y - 6);
      c2.font = '9.5px Consolas, monospace';
      c2.fillStyle = 'rgba(180,190,200,0.7)';
      c2.fillText(STATE_TEXT[sk] || n.state || '', textX, oy + p.y + 9);
      // 框内流图节点右侧「概述」按钮
      const ibx = nx + sz.w - INNER_BTN_W - 5;
      const iby = ny + (sz.h - INNER_BTN_H) / 2;
      c2.beginPath();
      c2.fillStyle = 'rgba(242,169,59,0.14)';
      c2.strokeStyle = 'rgba(242,169,59,0.58)';
      c2.lineWidth = 1;
      if (c2.roundRect) c2.roundRect(ibx, iby, INNER_BTN_W, INNER_BTN_H, 4);
      else c2.rect(ibx, iby, INNER_BTN_W, INNER_BTN_H);
      c2.fill();
      c2.stroke();
      c2.font = 'bold 9.5px "Microsoft YaHei", Consolas, sans-serif';
      c2.fillStyle = '#ffc76b';
      c2.fillText('\u6982\u8ff0', ibx + INNER_BTN_W / 2, iby + INNER_BTN_H / 2 + 0.5);
    }
    c2.restore();
  }

  /** 缩略图：把方案流图整体栅格化到上限 THUMB_W×THUMB_H 的位图，
   *  低缩放时按源矩形（含 scrollY）贴入框内可视区。懒生成并缓存于 it.thumb。 */
  function makeThumb(it, x, y) {
    if (typeof document === 'undefined') return null;
    const contentH = it.boxH - TITLE_H + it.maxScrollY; // 全内容高（含滚动超出部分）
    const ts = Math.min(THUMB_W / it.boxW, THUMB_H / contentH);
    const cv = document.createElement('canvas');
    cv.width = Math.max(2, Math.ceil(it.boxW * ts));
    cv.height = Math.max(2, Math.ceil(contentH * ts));
    const c2 = cv.getContext('2d');
    c2.setTransform(ts, 0, 0, ts, -x * ts, -(y + TITLE_H) * ts);
    paintInner(c2, it, x, y, 0, contentH);
    return cv;
  }

  const cellW = (c) => c.boxW;
  const gapBetween = (a, b) => (a.dummy || b.dummy ? DUMMY_GAP : COL_GAP);
  const rowWidth = (cells) => {
    let w = 0;
    for (let i = 0; i < cells.length; i++) w += cellW(cells[i]) + (i ? gapBetween(cells[i - 1], cells[i]) : 0);
    return w;
  };

  /** DFS 三色法找出"指向栈中祖先"的边（回边）。
   *  真实循环（自举 Loop↔Build 这类）不能靠 SCC 折叠成一层——那样"底出→顶入"
   *  的回环就没有高低差可画。回边单独摘出来走外圈，其余边构成 DAG 用于分层。
   *  自环（from===to）由调用方单独处理，这里跳过。 */
  function findBackEdges(stems, edges) {
    const adj = new Map(stems.map((s) => [s, []]));
    for (const e of edges) {
      if (e.from === e.to) continue;
      if (adj.has(e.from)) adj.get(e.from).push(e);
    }
    const state = new Map(); // 1=栈中 2=完成
    const back = new Set();
    const dfs = (v) => {
      state.set(v, 1);
      for (const e of adj.get(v) || []) {
        const w = e.to;
        if (!adj.has(w)) continue;
        const st = state.get(w) || 0;
        if (st === 1) back.add(e);
        else if (st === 0) dfs(w);
      }
      state.set(v, 2);
    };
    for (const st of stems) if (!(state.get(st) || 0)) dfs(st);
    return back;
  }

  /** 强连通分量（Tarjan）。返回 {compOf:Map, comps:[[]]} */
  function scc(nodes, edges) {
    const adj = new Map(nodes.map((n) => [n, []]));
    for (const e of edges) if (adj.has(e.from) && adj.has(e.to)) adj.get(e.from).push(e.to);
    let idx = 0;
    const index = new Map(), low = new Map(), on = new Set(), stk = [], compOf = new Map(), comps = [];
    const strong = (v) => {
      index.set(v, idx); low.set(v, idx); idx++;
      stk.push(v); on.add(v);
      for (const w of adj.get(v) || []) {
        if (!index.has(w)) { strong(w); low.set(v, Math.min(low.get(v), low.get(w))); }
        else if (on.has(w)) low.set(v, Math.min(low.get(v), index.get(w)));
      }
      if (low.get(v) === index.get(v)) {
        const c = []; let w;
        do { w = stk.pop(); on.delete(w); compOf.set(w, comps.length); c.push(w); } while (w !== v);
        comps.push(c);
      }
    };
    for (const n of nodes) if (!index.has(n)) strong(n);
    return { compOf, comps };
  }

  /** 场景构建：分层 + 哑节点 + 层内排序 + 定位 + 走线段表 */
  function buildScene(data) {
    const items = (((data && data.items) || [])).map((x) => Object.assign({}, x));
    const rawEdges = (data && data.edges) || [];
    const byStem = new Map(items.map((it) => [it.stem, it]));

    // ── ① 框尺寸（标题栏预留方案名 + 归属库名 + 右上角「概述」按钮空间） ──
    for (const it of items) {
      it.badCount = 0;
      it.dummy = false;
      const minTitleW = textWidth(it.stem, 8) + textWidth((it.base && it.base.baseName) || '', 6.5) + BOX_BTN_W + 62;
      if (it.g && it.g.nodes && it.g.nodes.length) {
        it.lay = layoutInner(it.g);
        it.boxW = Math.max(248, minTitleW, it.lay.w + BOX_PAD * 2);
        it.boxH = Math.min(BOX_MAX_H, TITLE_H + it.lay.h + 24);
        it.scrollY = 0;
        it.maxScrollY = Math.max(0, TITLE_H + it.lay.h + 24 - it.boxH);
      } else {
        it.lay = null;
        it.boxW = Math.max(248, minTitleW); it.boxH = TITLE_H + 66;
      }
    }

    // ── ② 边分类：**替换关系 + 分支候选**（其余一律不进入本视图） ──
    // 强制口径（2026-11-22 修订，用户明确覆盖旧口径）：
    //   允许 `placeholder` —— 图2 里 label==子方案名 的启发占位节点，构建期匹配替换；
    //   允许 `branch`      —— 分支候选：候选方案图1 的**启发性节点与父方案待消费的
    //                         占位节点同构**（如 RealCalcToInt* 的图1 全是
    //                         `RealCalc ( AInS BInS OpInS ) ComputeDone Pending`），
    //                         运行时按符号择一构建，所以这些候选应当被父方案指向。
    //   允许 `inspire`      —— **启发声明**：`.pi` 的 `InspireNext*KeyS` 里写明的
    //                         "本方案推进到 <下一阶段方案>"。自举构建流水线
    //                         （BootstrapInspire*）过去只把阶段推进藏在 C++ 与
    //                         语境键里，脚本层看不见；现在它是脚本声明，可画。
    //   仍禁止：`post`（任务投递，运行期抛键另起一条链）、`task`（任务字典键）、
    //           以及断头边（目标方案不存在，无法构成任何关系）。
    const REL_SHOWN = new Set(['placeholder', 'branch', 'inspire', 'self']);
    const edges = [];
    const seen = new Set();
    for (const e of rawEdges) {
      const rel = e.rel || 'placeholder';
      if (!REL_SHOWN.has(rel)) continue;
      const k = e.from + '|' + e.to + '|' + rel;
      if (seen.has(k)) continue;
      seen.add(k);
      if (!byStem.has(e.from)) continue;
      if (!byStem.has(e.to)) continue;        // 断头边不画（非替换关系）
      // 自环（自我投递 / 自指）**保留**：它不是"没有关系"，而是
      // "把任务再抛给自己一次"，视图上要画成一个自指环（见 ⑧c）。
      edges.push(e);
    }
    for (const e of edges) {
      if (e.check && e.check.ok === false) {
        byStem.get(e.from).badCount++;
        byStem.get(e.to).badCount++;
      }
    }

    // ── ③ 连通度：孤岛不参与分层（否则一堆无边方案会被摊成几十个"层"） ──
    const degree = new Map(items.map((it) => [it.stem, 0]));
    for (const e of edges) { degree.set(e.from, degree.get(e.from) + 1); degree.set(e.to, degree.get(e.to) + 1); }
    const linked = items.filter((it) => degree.get(it.stem) > 0);
    const alone = items.filter((it) => degree.get(it.stem) === 0);

    // ── ③b 顶层合规（生产-消费不变式） ──
    // 顶层 = 没有任何替换关系指向它。顶层必须同时满足"前置流图为空"：
    //   · 图1 空（isSource）= **纯生产者**，它抛出的后置节点就是"最开始那个
    //     启发性问题"，不存在凭空消费；
    //   · 无入边但图1 非空 = "候选入口"：它的前置问题由投递/分支候选供给，
    //     而这两类关系本视图**按强制口径不画**，所以它在画面上看起来也没有
    //     上游。单独计数并标注，避免被误读成合法顶层。
    const indegOf = new Map(items.map((it) => [it.stem, 0]));
    for (const e of edges) indegOf.set(e.to, (indegOf.get(e.to) || 0) + 1);
    // 海报方案（图1 空 + 后置图只声明内建算子）不是替换链的一环，它是
    // "按名解析某个父问题键"的入口，**允许**被指向（父方案抛出的就是这个问题
    // 的名字）。它不参与"顶层"判定，也不该被标成源头。
    const tops = linked.filter((it) => (indegOf.get(it.stem) || 0) === 0 && !it.isPoster);
    const topSources = tops.filter((it) => it.isSource);
    const topEntries = tops.filter((it) => !it.isSource);
    for (const it of tops) it.topEntry = !it.isSource;
    const posterCount = linked.filter((it) => it.isPoster).length;

    // ── ④ 回边分离 + 节点级分层 ──
    // 真实循环保留分层：不把整个环折叠成一层（否则"底出→顶入"没有高低差），
    // 而是把"指向栈中祖先"的边标成回边，其余边跑最长路径分层。回边在 ⑩ 里
    // 单独走"底出 → 外圈 → 顶入"的大圈，仍然按最小拐点数走线。
    const linkedStems = linked.map((it) => it.stem);
    const selfEdges = edges.filter((e) => e.from === e.to);
    const backEdges = findBackEdges(linkedStems, edges);
    for (const e of selfEdges) backEdges.delete(e);
    const dagEdges = edges.filter((e) => !backEdges.has(e) && e.from !== e.to);
    const layerOfMap = new Map(linkedStems.map((st) => [st, 0]));
    for (let pass = 0; pass < linkedStems.length + 2; pass++) {
      let changed = false;
      for (const e of dagEdges) {
        const need = (layerOfMap.get(e.from) || 0) + 1;
        if ((layerOfMap.get(e.to) || 0) < need) { layerOfMap.set(e.to, need); changed = true; }
      }
      if (!changed) break;
    }
    const layerOf = (stem) => layerOfMap.get(stem) || 0;
    let maxLayer = 0;
    for (const it of linked) maxLayer = Math.max(maxLayer, layerOf(it.stem));

    // ── ⑤ 承载单元：第 L 层的框 + 跨层边在中间层插入的哑节点 ──
    const layers = [];
    for (let L = 0; L <= maxLayer; L++) layers.push([]);
    for (const it of linked) { it.layer = layerOf(it.stem); layers[it.layer].push(it); }
    const dummies = [];
    // 逻辑边 → 承载单元链；跨多层的边在每层插一个哑节点，把长边拆成逐层短段
    const links = [];   // {edge, chain:[cell...]}
    let dummySeq = 0;
    for (const e of dagEdges) {
      const a = byStem.get(e.from), b = byStem.get(e.to);
      const la = layerOf(e.from), lb = layerOf(e.to);
      // 回边已被摘走；DAG 上按最长路径分层后必然 lb > la
      if (lb <= la) continue;
      // 最小拐点：**不再插哑节点**。跨多层时整条边只用"子层上方那一个通道"
      // 横走一次——父框底部下行（可穿过中间层的框；按分层口径它在框后面）
      // → 通道内横走 → 子框顶部进入。拐点数恒为 0（端口对齐）或 2。
      // 旧做法每层插一个哑节点、每层两个拐点，长边会绕成一串折线。
      const chain = [a, b];
      links.push({ edge: e, chain, arch: false });
    }

    // ── ⑥ 层内排序：重心法上下扫描（哑节点参与，长边自然被拉直） ──
    for (const L of layers) L.sort((a, b) => String(a.stem).localeCompare(String(b.stem), 'zh'));
    const idxOf = new Map();
    const reindex = () => layers.forEach((L) => L.forEach((c, i) => idxOf.set(c, i)));
    reindex();
    // 相邻层邻居（由承载链自然给出：链上相邻两单元互为邻居）
    const prevOf = new Map(), nextOf = new Map();
    for (const lk of links) {
      for (let i = 0; i < lk.chain.length - 1; i++) {
        const a = lk.chain[i], b = lk.chain[i + 1];
        if (a.layer === b.layer) continue;
        if (!nextOf.has(a)) nextOf.set(a, []);
        if (!prevOf.has(b)) prevOf.set(b, []);
        nextOf.get(a).push(b); prevOf.get(b).push(a);
      }
    }
    const meanIdx = (cell, nb) => {
      const arr = nb.get(cell);
      if (!arr || !arr.length) return idxOf.has(cell) ? idxOf.get(cell) : 0;
      let s = 0, n = 0;
      for (const x of arr) { if (idxOf.has(x)) { s += idxOf.get(x); n++; } }
      return n ? s / n : (idxOf.get(cell) || 0);
    };
    for (let pass = 0; pass < BARY_PASSES; pass++) {
      for (let L = 1; L < layers.length; L++) {
        layers[L].sort((a, b) => meanIdx(a, prevOf) - meanIdx(b, prevOf) || String(a.stem).localeCompare(String(b.stem), 'zh'));
        reindex();
      }
      for (let L = layers.length - 2; L >= 0; L--) {
        layers[L].sort((a, b) => meanIdx(a, nextOf) - meanIdx(b, nextOf) || String(a.stem).localeCompare(String(b.stem), 'zh'));
        reindex();
      }
    }

    // ── ⑦ 行：只按替换关系的依赖层逐行（强制口径）──
    // 不参与任何替换关系的方案**不渲染**：它们不构成"匹配替换"，画出来
    // 只会摊成一堵与层次无关的墙、把上→下的层级读法冲淡。只把条数带出去
    // 供统计（scene.core.aloneCount / hiddenCount）。
    const rows = layers.map((cells, L) => ({ cells, layer: L, kind: 'layer' }));
    const coreRows = rows.length;
    let sceneW = Math.max(400, Math.max.apply(null, rows.map((r) => rowWidth(r.cells)).concat([0])));

    // ── ⑧ 走线段：承载链相邻两单元之间一段；同层（分量内互指）走拱线 ──
    const segs = [];
    for (const lk of links) {
      const { chain, edge } = lk;
      for (let i = 0; i < chain.length - 1; i++) {
        const a = chain[i], b = chain[i + 1];
        segs.push({
          a, b, edge,
          kind: a.row === b.row ? 'arch' : 'down',
          last: i === chain.length - 2,
        });
      }
    }

    // ── ⑨ 定位（走线重写：几何端口 + 左边缘通道复用）──
    //
    // 旧实现的两个硬伤：
    //   ① 每条跨层段独占一条通道（lane 只增不复用）→ 层间被撑成巨缝、
    //      几十条长平行线，视觉上全是交叉；
    //   ② 出/入点按"插入顺序"编号（不按对端几何位置）→ 同框多线在框缘
    //      就互相穿插；端口间距固定 14px 且被钳制后还会重叠。
    // 现在：
    //   A. 端口按**对端中心 x** 升序编号（左侧边去左边、右侧边去右边），
    //      间距按可用宽度自适应，绝不重叠、出框不交叉；
    //   B. 每个层间隙用**左边缘算法**（按横向跨度左端点排序、复用最早空闲
    //      通道）做区间着色 —— 不重叠的跨度共用一条通道，通道数与"最大
    //      同时在跑的线数"同阶，且同通道内必不重叠。
    //   C. 先按基准行距摆一遍拿到 x，再算端口/通道，最后按通道数确定行距
    //      重摆 y —— x 与 y 互不影响，两遍收敛且结果确定。

    const archLanes = new Map();  // 同层拱线（当前无同层边，保留兼容）

    const placeRows = (gapFn) => {
      let yy = 0;
      for (let ri = 0; ri < rows.length; ri++) {
        const row = rows[ri];
        const cells = row.cells;
        let rowH = TITLE_H + 40;
        for (const c of cells) if (!c.dummy) rowH = Math.max(rowH, c.boxH);
        for (const c of cells) {
          c.row = ri;
          if (c.dummy) c.boxH = rowH;
        }
        const pad = archPad(ri) + (ri === 0 ? 30 : 0);
        row.top = yy + pad;
        row.h = rowH;
        row.bottom = row.top + rowH;
        const rw = rowWidth(cells);
        let x = (sceneW - rw) / 2;
        for (let i = 0; i < cells.length; i++) {
          const c = cells[i];
          if (i) x += gapBetween(cells[i - 1], c);
          c.x = x + c.boxW / 2;
          c.y = row.top + rowH / 2;
          x += c.boxW;
        }
        yy = row.bottom + (ri + 1 < rows.length ? gapFn(ri + 1) : 0);
      }
      return yy;
    };
    const archPad = (L) => (archLanes.get(L) || 0) * LANE + ((archLanes.get(L) || 0) ? 22 : 0);

    // 第一遍：基准行距（只为拿到确定的 x）
    placeRows(() => ROW_GAP);

    // A. 端口：按对端中心 x 排序后编号（保证出框顺序与去向顺序一致）
    {
      const outs = new Map(), ins = new Map();
      for (const sg of segs) {
        if (!outs.has(sg.a)) outs.set(sg.a, []);
        if (!ins.has(sg.b)) ins.set(sg.b, []);
        outs.get(sg.a).push(sg);
        ins.get(sg.b).push(sg);
      }
      const portX = (c, i, n) => {
        if (n <= 1) return c.x;
        const usable = Math.max(24, c.boxW - 28);
        const step = Math.min(18, usable / (n - 1));
        return c.x - (n - 1) * step / 2 + i * step;
      };
      outs.forEach((arr, c) => {
        arr.sort((p, q) => (p.b.x - q.b.x) || (p.b.y - q.b.y) || 0);
        arr.forEach((sg, i) => { sg.px1 = portX(c, i, arr.length); });
      });
      ins.forEach((arr, c) => {
        arr.sort((p, q) => (p.a.x - q.a.x) || (p.a.y - q.a.y) || 0);
        arr.forEach((sg, i) => { sg.px2 = portX(c, i, arr.length); });
      });
    }

    // B. 每个层间隙：左边缘通道着色（跨度不重叠即可复用同一通道）
    const gapLanes = new Map();   // gapIndex -> 通道数
    {
      const byGap = new Map();
      for (const sg of segs) {
        // 行号在 placeRows 之后才有值——这里重判 kind，避免"全是拱线"的死症。
        sg.kind = (sg.a.row === sg.b.row) ? 'arch' : 'down';
        if (sg.kind !== 'down') continue;
        const g = sg.b.row;   // 横走通道落在"子层上方"这一间隙
        if (!byGap.has(g)) byGap.set(g, []);
        const x1 = sg.px1 == null ? sg.a.x : sg.px1;
        const x2 = sg.px2 == null ? sg.b.x : sg.px2;
        sg.spanL = Math.min(x1, x2);
        sg.spanR = Math.max(x1, x2);
        byGap.get(g).push(sg);
      }
      const CLEAR = 8;
      byGap.forEach((arr, g) => {
        arr.sort((p, q) => (p.spanL - q.spanL) || (p.spanR - q.spanR) || 0);
        const laneEnd = [];   // lane -> 该通道已占用到的最右 x
        arr.forEach((sg) => {
          let lane = -1;
          for (let i = 0; i < laneEnd.length; i++) {
            if (laneEnd[i] + CLEAR <= sg.spanL) { lane = i; break; }
          }
          if (lane < 0) { lane = laneEnd.length; laneEnd.push(-Infinity); }
          laneEnd[lane] = sg.spanR;
          sg.lane = lane;
        });
        // 按跨度宽度重排通道号：lane 0 贴子层（窄跨度），宽跨度往上叠。
        // 这样"宽跨度的竖线"不会横穿一堆窄跨度的横线。
        const widthOf = new Map();
        arr.forEach((sg) => {
          const w = sg.spanR - sg.spanL;
          widthOf.set(sg.lane, Math.max(widthOf.get(sg.lane) || 0, w));
        });
        const order = [...widthOf.keys()].sort((p, q) => widthOf.get(p) - widthOf.get(q));
        const remap = new Map();
        order.forEach((ln, idx) => remap.set(ln, idx));
        arr.forEach((sg) => { sg.lane = remap.get(sg.lane); });
        gapLanes.set(g, laneEnd.length);
      });
      // 同层拱线（若将来出现同层边）保持旧口径
      for (const sg of segs) {
        if (sg.kind === 'down') continue;
        sg.lane = archLanes.get(sg.a.row) || 0;
        archLanes.set(sg.a.row, sg.lane + 1);
      }
    }

    const gapH = (g) => ROW_GAP + Math.min(600, (gapLanes.get(g) || 0) * LANE);

    // 第二遍：按真实通道数确定行距重摆（x 不变，y 重算）
    const y = placeRows(gapH);

    // 走线锚点（行定位后才能确定通道纵坐标）
    for (const sg of segs) {
      if (sg.kind === 'down') {
        // 横走段放在子层顶部之上：父框底部垂直下行 → 通道内横走 → 子框顶入，
        // 且离子层越远通道号越大（宽跨度在上），竖线不横穿他人横线。
        sg.chanY = rows[sg.b.row].top - 20 - (sg.lane || 0) * LANE;
      } else {
        sg.archY = rows[sg.a.row].top - 16 - (sg.lane || 0) * LANE;
      }
    }

    // ── ⑩ 回边与自指环的走线 ──
    // 真实循环仍分层，但允许"最底层节点向上指"：必须从该框**底部**指出，
    // 绕到循环顶部节点的**顶部**向下指入；允许绕大圈，拐点仍取最小
    // （底出 → 下 → 侧向 → 上 → 回横 → 下入 = 4 个圆角拐点）。
    // 自指环（自我投递）走框右侧的小环，同样 4 个圆角拐点。
    let boxL = Infinity, boxR = -Infinity;
    for (const c of linked) {
      if (c.dummy) continue;
      boxL = Math.min(boxL, c.x - c.boxW / 2);
      boxR = Math.max(boxR, c.x + c.boxW / 2);
    }
    if (!Number.isFinite(boxL)) { boxL = 0; boxR = 0; }
    const backSegs = [];
    let loopSeq = 0;
    for (const e of backEdges) {
      const a = byStem.get(e.from), b = byStem.get(e.to);
      if (!a || !b || a.row == null || b.row == null) continue;
      const below = rows[Math.max(a.row, b.row)].bottom + 18 + loopSeq * 10;
      const above = rows[Math.min(a.row, b.row)].top - 18 - loopSeq * 10;
      const useRight = (a.x + b.x) / 2 > (boxL + boxR) / 2;
      const edgeR = Math.max(a.x + a.boxW / 2, b.x + b.boxW / 2);
      const edgeL = Math.min(a.x - a.boxW / 2, b.x - b.boxW / 2);
      const sideX = useRight ? edgeR + 26 + loopSeq * 12 : edgeL - 26 - loopSeq * 12;
      backSegs.push({
        edge: e, a, b, kind: 'loop',
        pts: [
          { x: a.x, y: a.y + a.boxH / 2 },
          { x: a.x, y: below },
          { x: sideX, y: below },
          { x: sideX, y: above },
          { x: b.x, y: above },
          { x: b.x, y: b.y - b.boxH / 2 },
        ],
      });
      loopSeq++;
    }
    const selfSegs = [];
    let selfSeq = 0;
    for (const e of selfEdges) {
      const a = byStem.get(e.from);
      if (!a || a.row == null) continue;
      const r = a.x + a.boxW / 2;
      const outY = a.y + 10;
      const w = 24 + selfSeq * 11;
      selfSegs.push({
        edge: e, a, b: a, kind: 'self',
        pts: [
          { x: r, y: outY },
          { x: r + w, y: outY },
          { x: r + w, y: a.y - a.boxH / 2 - 20 },
          { x: a.x + 18, y: a.y - a.boxH / 2 - 20 },
          { x: a.x + 18, y: a.y - a.boxH / 2 },
        ],
      });
      selfSeq++;
    }
    // 回边/自环会绕到方案框外侧（右/左外圈），场景宽度与高度要把它们包进来，
    // 否则 fit() 之后外圈被裁在视口外。
    for (const sg of backSegs.concat(selfSegs)) {
      for (const p of sg.pts) sceneW = Math.max(sceneW, p.x + 140);
    }

    const coreBottom = coreRows > 0 ? rows[Math.min(coreRows, rows.length) - 1].bottom : Math.max(120, y);

    // ── ⑪ 孤岛带：无替换关系的方案也要有坐标 ──
    // 早期实现把孤岛只计入 hiddenCount 而**从不给坐标**，于是它们：
    //   · 检索能命中（在 scene.items 里）却定位不了（x/y 是 undefined）；
    //   · 画面上完全不存在，用户不知道该方案去哪了。
    // 实测 192 个方案里有 70 个落在这类（36%），包括自指的
    // ServiceInspectContexts —— 正是需要审阅的那一批。
    // 现在在依赖图下方排一条网格带：不参与分层、不画任何关系线，
    // 但真实绘制、可点击、可检索定位，并保留分界线与计数标注。
    const maxBoxHIn = (arr) => arr.reduce((m, it) => Math.max(m, it.boxH), 0);
    const ALONE_GAP_X = 18;     // 孤岛网格列间距
    const ALONE_GAP_Y = 18;     // 孤岛网格行间距
    const ALONE_BAND_TOP_GAP = 56;  // 依赖图底 → 分界线的距离（留出标注文字）
    let dividerY = null;
    let aloneBottom = coreBottom;
    if (alone.length > 0) {
      dividerY = coreBottom + ALONE_BAND_TOP_GAP;
      // 列宽取该带里最宽的框，保证网格整齐不重叠
      let colW = 0;
      for (const it of alone) colW = Math.max(colW, it.boxW);
      // 以视口宽度为一行能放几个：sceneW 至少覆盖依赖图宽度
      const availW = Math.max(sceneW, 900);
      const perRow = Math.max(1, Math.floor((availW + ALONE_GAP_X) / (colW + ALONE_GAP_X)));
      const rowH = maxBoxHIn(alone) + ALONE_GAP_Y;
      for (let i = 0; i < alone.length; i++) {
        const it = alone[i];
        const col = i % perRow, row = Math.floor(i / perRow);
        it.x = col * (colW + ALONE_GAP_X) + colW / 2;
        it.y = dividerY + 24 + row * rowH + it.boxH / 2;
        it.row = null;          // 不属于任何依赖层
        it.alone = true;        // 标记：孤岛带成员（不画关系线）
        aloneBottom = Math.max(aloneBottom, it.y + it.boxH / 2);
      }
      sceneW = Math.max(sceneW, perRow * colW + (perRow - 1) * ALONE_GAP_X);
    }

    // 预构建邻接表：避免在 60fps draw() 悬停/平移重绘里每帧全量遍历 edges
    const byFrom = new Map();
    const byTo = new Map();
    const hasIn = new Set();
    for (const e of edges) {
      if (!byFrom.has(e.from)) byFrom.set(e.from, []);
      byFrom.get(e.from).push(e);
      if (!byTo.has(e.to)) byTo.set(e.to, []);
      byTo.get(e.to).push(e);
      hasIn.add(e.to);
    }

    return {
      items, cells: items.concat(dummies), edges, segs, backSegs, selfSegs, byStem,
      byFrom, byTo, hasIn,
      w: sceneW, h: Math.max(120, aloneBottom + 20),
      // 初始适配范围：只框住依赖图（层行）；孤岛带在下方，不参与 fit
      rows,
      core: {
        w: sceneW, h: Math.max(120, coreBottom), aloneCount: alone.length, coreRows,
        // 顶层合规计数（供标题栏统计与自检）：顶层总数 / 合法源头 / 候选入口
        topCount: tops.length,
        topSourceCount: topSources.length,
        topEntryCount: topEntries.length,
        sourceCount: items.filter((it) => it.isSource).length,
        posterCount,
      },
      // 孤岛带分界线（孤岛 >0 时才有；见 ⑪）
      dividerY,
      // 口径：孤岛现在**也画出来**（在下方网格带里），所以不再算"隐藏"；
      // 保留字段供旧调用方读取，值恒为 0，避免文案与画面不一致。
      hiddenCount: 0,
    };
  }

  /** 挂载到 canvas：data=服务端 /solutions/graphs，opts.onPick(stem) 点击框回调 */
  function mount(canvas, data, opts) {
    const scene = buildScene(data);
    const ctx = canvas.getContext('2d');
    const view = { s: 1, tx: 0, ty: 0 };
    const hover = { it: null, boxBtnStem: null };
    let selStem = null; // 单击选中的方案框（高亮，不关闭视图）
    let raf = 0;
    /* 检索状态：query 为已提交的关键词（小写化），hits 为命中的方案 stem 集合，
     * hitList 为按匹配优先级排好序的列表（供上一个/下一个跳转），
     * cur 为当前定位到 hitList 的下标。
     * 与 selStem 分开：检索高亮要**同时亮多个**，而 selStem 只亮一个。 */
    const search = { query: '', hits: new Set(), hitList: [], cur: -1 };

    const vw = () => canvas.clientWidth || 800;
    const vh = () => canvas.clientHeight || 480;
    const dpr = () => Math.min(window.devicePixelRatio || 1, 2);

    function fit() {
      const fw = scene.core ? scene.core.w : scene.w;
      const fh = scene.core ? scene.core.h : scene.h;
      const s = Math.min(1, (vw() - 30) / fw, (vh() - 30) / fh);
      view.s = Math.max(0.06, s);
      view.tx = (vw() - fw * view.s) / 2;
      view.ty = (vh() - fh * view.s) / 2;
    }
    function visible(it) {
      const x0 = -view.tx / view.s, y0 = -view.ty / view.s;
      const x1 = (vw() - view.tx) / view.s, y1 = (vh() - view.ty) / view.s;
      return it.x + it.boxW / 2 > x0 && it.x - it.boxW / 2 < x1 &&
             it.y + it.boxH / 2 > y0 && it.y - it.boxH / 2 < y1;
    }

    /** 线段可见性：按**走线包围盒**判断。
     *  旧实现用 `visible(a) || visible(b)`——长边两端框都在视口外时整条边被剔掉，
     *  但它中段明明横穿屏幕（放大/平移后尤其明显），表现为"该亮的线没亮/没画"。 */
    function segVisible(sg) {
      const x0 = -view.tx / view.s, y0 = -view.ty / view.s;
      const x1 = (vw() - view.tx) / view.s, y1 = (vh() - view.ty) / view.s;
      if ((sg.kind === 'loop' || sg.kind === 'self') && sg.pts) {
        let l = Infinity, r = -Infinity, t = Infinity, b = -Infinity;
        for (const p of sg.pts) {
          l = Math.min(l, p.x); r = Math.max(r, p.x);
          t = Math.min(t, p.y); b = Math.max(b, p.y);
        }
        return r > x0 && l < x1 && b > y0 && t < y1;
      }
      const ax = sg.px1 != null ? sg.px1 : sg.a.x;
      const bx = sg.px2 != null ? sg.px2 : sg.b.x;
      const ay = sg.kind === 'down' ? sg.a.y + sg.a.boxH / 2 : sg.a.y - sg.a.boxH / 2;
      const by = sg.b.y - sg.b.boxH / 2;
      const ly = sg.kind === 'down' ? sg.chanY : sg.archY;
      const minX = Math.min(ax, bx), maxX = Math.max(ax, bx);
      const minY = Math.min(ay, by, ly), maxY = Math.max(ay, by, ly);
      return maxX > x0 && minX < x1 && maxY > y0 && minY < y1;
    }

    /** 走线锚点：沿框缘散开并钳制在框内 */
    function anchorX(c, idx, count) {
      const spread = 14;
      return Math.max(c.x - c.boxW / 2 + 14, Math.min(c.x + c.boxW / 2 - 14,
        c.x + ((idx || 0) - ((count || 1) - 1) / 2) * spread));
    }

    /** 电路板式正交逐层段：垂直出框 → 通道横走 → 垂直入框，拐角圆角
     *
     * 本视图只有两种关系线（2026-11-22 口径）：
     *   · 占位替换（`placeholder`）—— 蓝色实线；
     *   · 分支候选（`branch`）—— 琥珀色虚线 + 符号（+ - * / %）。
     * 任务投递（`post`）与任务键投递（`task`）**连渲染路径都已删除**：
     * 它们在数据侧仍真实存在，但本视图只用"占位替换 + 分支候选"表达问答
     * 流图结构，不画投递线、也不画断头短杆。 */
    function paintSeg(sg, strong) {
      const a = sg.a, b = sg.b;
      // 回边 / 自指环：按预计算点序列画（底出 → 外圈 → 顶入），
      // 配色与普通段一致（按 rel），箭头落到框顶缘，拐点由 pcbPath 圆角化。
      if ((sg.kind === 'loop' || sg.kind === 'self') && sg.pts) {
        const relK = sg.edge ? sg.edge.rel : '';
        const isSelf = sg.kind === 'self';
        // **自指环一律占位蓝**（不看 rel/via）：自指已全部改为占位替换，
        // 颜色不跟随关系类型——否则任何残留的 inspire/post 自指都会画成绿色，
        // 与"用占位替换代替投递"的口径冲突。
        const isBr = !isSelf && relK === 'branch';
        const isIns = !isSelf && relK === 'inspire';
        const isBad = sg.edge && sg.edge.check && sg.edge.check.ok === false;
        const col = strong
          ? (isBad ? 'rgba(255,96,96,0.95)' : isBr ? 'rgba(255,214,140,0.98)'
            : isIns ? 'rgba(150,240,200,0.98)' : 'rgba(160,205,255,0.95)')
          : (isBad ? 'rgba(255,96,96,0.6)' : isBr ? 'rgba(255,196,90,0.5)'
            : isIns ? 'rgba(110,226,170,0.5)' : 'rgba(110,168,255,0.4)');
        ctx.beginPath();
        ctx.strokeStyle = col;
        ctx.lineWidth = strong ? 2.4 : 1.5;
        if (!strong) ctx.setLineDash([5, 4]);
        pcbPath(ctx, sg.pts, 10);
        ctx.stroke();
        ctx.setLineDash([]);
        const lastP = sg.pts[sg.pts.length - 1];
        const prevP = sg.pts[sg.pts.length - 2];
        const dx = lastP.x - prevP.x, dy = lastP.y - prevP.y;
        const len = Math.hypot(dx, dy) || 1;
        const ux = dx / len, uy = dy / len, px = -uy, py = ux;
        ctx.beginPath();
        ctx.moveTo(lastP.x, lastP.y);
        ctx.lineTo(lastP.x - ux * 10 + px * 4.6, lastP.y - uy * 10 + py * 4.6);
        ctx.lineTo(lastP.x - ux * 10 - px * 4.6, lastP.y - uy * 10 - py * 4.6);
        ctx.closePath();
        ctx.fillStyle = col;
        ctx.fill();
        if (view.s >= LOD_LABEL) {
          ctx.font = '11px Consolas, monospace';
          ctx.textAlign = 'center'; ctx.textBaseline = 'bottom';
          ctx.fillStyle = col;
          const tag = sg.kind === 'self' ? '\u21ba \u81ea\u6307' : '\u21ba \u56de\u8def';
          ctx.fillText(tag, sg.pts[1].x, sg.pts[1].y - 4);
        }
        return;
      }
      const isBranch = sg.edge && sg.edge.rel === 'branch';
      // 启发声明：自举构建流水线"本方案推进到下一阶段"的静态声明
      const isInspire = sg.edge && sg.edge.rel === 'inspire';
      const bad = sg.edge && sg.edge.check && sg.edge.check.ok === false;
      const base = bad ? [255, 96, 96] : isBranch ? [255, 196, 90]
        : isInspire ? [110, 226, 170] : [110, 168, 255];
      const glow = bad ? 'rgba(255,96,96,0.8)'
        : isBranch ? 'rgba(255,214,140,0.98)'
          : isInspire ? 'rgba(150,240,200,0.98)' : 'rgba(160,205,255,0.95)';

      // 端口坐标已在布局阶段按"对端几何位置"算好（sg.px1/px2）：
      // 同框多线出/入顺序与去向左右一致，框缘不再互相穿插。
      const x1 = sg.px1 != null ? sg.px1 : a.x;
      const x2 = sg.px2 != null ? sg.px2 : b.x;
      const ly = sg.kind === 'down' ? sg.chanY : sg.archY;
      ctx.beginPath();
      ctx.strokeStyle = strong ? glow : bad ? 'rgba(255,96,96,0.8)'
        : isBranch ? 'rgba(255,196,90,0.55)'
          : isInspire ? 'rgba(110,226,170,0.5)' : 'rgba(110,168,255,0.4)';
      ctx.lineWidth = strong ? 2.4 : 1.5;
      if (bad && !strong) ctx.setLineDash([7, 4]);
      else if (isBranch && !strong) ctx.setLineDash([9, 3]);
      else if (isInspire && !strong) ctx.setLineDash([3, 4]);
      // 拐点最少的走线：父框**底部**出 → 子框**顶部**入。
      // 端口 x 相同（或几乎相同）时直接一条竖线，零拐点；否则
      // 「下行 → 通道内横走 → 下行」两个圆角拐点（pcbPath 出圆角）。
      const y0 = sg.kind === 'down' ? a.y + a.boxH / 2 : a.y - a.boxH / 2;
      const y3 = b.y - b.boxH / 2;
      if (Math.abs(x1 - x2) < 1.5) {
        ctx.beginPath();
        ctx.moveTo(x1, y0);
        ctx.lineTo(x1, y3);
        ctx.stroke();
      } else {
        pcbPath(ctx, [
          { x: x1, y: y0 }, { x: x1, y: ly }, { x: x2, y: ly }, { x: x2, y: y3 },
        ], 8);
        ctx.stroke();
      }
      ctx.setLineDash([]);
      // 箭头只画在最后一段（进入真实方案框）；进入哑节点的那段不画
      if (sg.last) {
        ctx.beginPath();
        ctx.moveTo(x2, y3 + 1);
        ctx.lineTo(x2 - 4.4, y3 - 9);
        ctx.lineTo(x2 + 4.4, y3 - 9);
        ctx.closePath();
        ctx.fillStyle = strong ? glow : bad ? 'rgba(255,96,96,0.8)'
          : isBranch ? 'rgba(255,196,90,0.75)'
            : isInspire ? 'rgba(110,226,170,0.8)' : 'rgba(110,168,255,0.6)';
        ctx.fill();
      }
      // 边标签：命中的启发性父节点名（挂在最后一段横走段上方）。
      // 同层互指边（SCC 内 A↔B）的拱线只隔 11px，非悬停时不画标签——
      // 否则十几个标签会叠成一团；悬停高亮时再补上，信息不丢。
      const showLabel = sg.last && view.s >= LOD_LABEL
        && (sg.kind !== 'arch' || strong);
      if (showLabel && sg.edge && sg.edge.rel === 'inspire') {
        // 启发声明：标出"这一步推进到哪个阶段"，比只有一条线更能读懂自举流水线
        ctx.font = '11px Consolas, monospace';
        ctx.textAlign = 'center'; ctx.textBaseline = 'bottom';
        ctx.fillStyle = bad ? 'rgba(255,120,120,0.9)'
          : strong ? 'rgba(160,245,205,0.98)' : 'rgba(110,226,170,0.85)';
        ctx.fillText('⇢ 启发' + (strong ? ' ' + (sg.edge.to || '') : ''),
          (x1 + x2) / 2, ly - 3);
      } else if (showLabel && sg.edge && sg.edge.rel === 'branch') {
        // 分支边的标签就是它的输入符号（+ - * / %）——分支控制靠它选路。
        ctx.font = '11px Consolas, monospace';
        ctx.textAlign = 'center'; ctx.textBaseline = 'bottom';
        ctx.fillStyle = bad ? 'rgba(255,120,120,0.9)'
          : strong ? 'rgba(255,222,160,0.98)' : 'rgba(255,196,90,0.85)';
        ctx.fillText((bad ? '\u26a0 ' : '\u25c7 ') + (sg.edge.symbol || '?')
          + (strong ? ' \u2192 ' + (sg.edge.to || '?') : ''), (x1 + x2) / 2, ly - 3);
        if (strong && bad && sg.edge.check && sg.edge.check.problems && sg.edge.check.problems.length) {
          ctx.fillStyle = 'rgba(255,140,140,0.95)';
          ctx.fillText('\u26a0 ' + String(sg.edge.check.problems[0]).slice(0, 60), (x1 + x2) / 2, ly - 16);
        }
      } else if (showLabel && sg.edge && sg.edge.nodes && sg.edge.nodes.length) {
        ctx.font = '11px Consolas, monospace';
        ctx.textAlign = 'center'; ctx.textBaseline = 'bottom';
        ctx.fillStyle = strong ? 'rgba(175,215,255,0.95)'
          : bad ? 'rgba(255,120,120,0.9)' : 'rgba(110,168,255,0.75)';
        const condTag = sg.edge.cond ? '\u29d6 ' : '';
        ctx.fillText((bad ? '\u26a0 ' : '') + condTag + sg.edge.nodes.join('\u3001'), (x1 + x2) / 2, ly - 3);
        if (strong && bad && sg.edge.check && sg.edge.check.problems && sg.edge.check.problems.length) {
          ctx.fillStyle = 'rgba(255,140,140,0.95)';
          ctx.fillText('\u26a0 ' + String(sg.edge.check.problems[0]).slice(0, 60), (x1 + x2) / 2, ly - 16);
        }
      }
    }

    /** 哑节点：跨层边的中间承载体——只在窄槽里画一条竖线，把上下两段连起来 */
    function paintDummy(it) {
      if (!visible(it)) return;
      ctx.beginPath();
      ctx.strokeStyle = it.bad ? 'rgba(255,96,96,0.6)'
        : it.rel === 'post' ? 'rgba(90,220,190,0.45)'
        : it.rel === 'branch' ? 'rgba(255,196,90,0.5)' : 'rgba(110,168,255,0.38)';
      ctx.lineWidth = 1.6;
      ctx.moveTo(it.x, it.y - it.boxH / 2);
      ctx.lineTo(it.x, it.y + it.boxH / 2);
      ctx.stroke();
      ctx.beginPath();
      ctx.fillStyle = 'rgba(110,168,255,0.5)';
      ctx.arc(it.x, it.y, 2.4, 0, Math.PI * 2);
      ctx.fill();
    }

    /** 方案框 + 框内流图；spotlight=蒙版之上重绘（附加辉光外廓） */
    function paintBox(it, spotlight) {
      if (it.dummy) { paintDummy(it); return; }
      // 检索命中：所有命中项常亮青色描边；当前定位项再加一层金色外廓。
      const isHit = search.hits.size > 0 && search.hits.has(it.stem);
      const isCur = isHit && search.cur >= 0 && search.hitList[search.cur] === it.stem;
      const on = spotlight || hover.it === it || selStem === it.stem || isHit;
      const detail = view.s >= LOD_DETAIL;
      const x = it.x - it.boxW / 2, y = it.y - it.boxH / 2;
      // spotlight 辉光外廓
      if (spotlight) {
        ctx.beginPath();
        ctx.strokeStyle = 'rgba(150,200,255,0.5)';
        ctx.lineWidth = 6;
        if (ctx.roundRect) ctx.roundRect(x - 3, y - 3, it.boxW + 6, it.boxH + 6, 13);
        else ctx.rect(x - 3, y - 3, it.boxW + 6, it.boxH + 6);
        ctx.stroke();
      }
      // 检索当前定位项：金色外廓 + 脉冲感（用固定宽度双描边，无动画开销）
      if (isCur) {
        ctx.beginPath();
        ctx.strokeStyle = 'rgba(255,199,107,0.95)';
        ctx.lineWidth = 3.4;
        if (ctx.roundRect) ctx.roundRect(x - 5, y - 5, it.boxW + 10, it.boxH + 10, 14);
        else ctx.rect(x - 5, y - 5, it.boxW + 10, it.boxH + 10);
        ctx.stroke();
      }
      // 检索命中（非当前）：青色细外廓，保证"全部命中一眼可见"
      if (isHit && !isCur) {
        ctx.beginPath();
        ctx.strokeStyle = 'rgba(120,210,255,0.55)';
        ctx.lineWidth = 2;
        if (ctx.roundRect) ctx.roundRect(x - 3, y - 3, it.boxW + 6, it.boxH + 6, 12);
        else ctx.rect(x - 3, y - 3, it.boxW + 6, it.boxH + 6);
        ctx.stroke();
      }
      // 框体
      ctx.beginPath();
      // 框体不透明度要足够高：常态线画在框下层（穿框即被遮住），
      // 0.92 会让线透出来像"压在框上"，改成 0.985 才读得出层次。
      ctx.fillStyle = spotlight ? 'rgba(30,44,66,0.985)'
        : isCur ? 'rgba(52,44,20,0.985)'
        : isHit ? 'rgba(26,40,52,0.985)'
        : on ? 'rgba(46,38,20,0.985)' : 'rgba(16,20,26,0.985)';
      ctx.strokeStyle = spotlight ? '#9cc8ff'
        : isCur ? '#ffc76b'
        : isHit ? '#78d2ff'
        : selStem === it.stem ? '#ffc76b' : on ? '#ffc76b' : it.lay ? 'rgba(242,169,59,0.45)' : 'rgba(92,102,112,0.6)';
      ctx.lineWidth = isCur ? 2.8 : on ? 2.2 : 1.4;
      if (ctx.roundRect) ctx.roundRect(x, y, it.boxW, it.boxH, 10);
      else ctx.rect(x, y, it.boxW, it.boxH);
      ctx.fill(); ctx.stroke();
      // 标题栏：stem + 归属库名 + 显式「概述」胶囊按钮
      const rightMetaX = x + it.boxW - BOX_BTN_W - 16;
      const hasRoleTag = !!(it.isSource || it.topEntry || it.isPoster);
      ctx.textAlign = 'left'; ctx.textBaseline = 'middle';
      ctx.font = 'bold 13px Consolas, monospace';
      ctx.fillStyle = '#f2a93b';
      ctx.fillText(it.stem + (it.badCount ? '  \u26a0' + it.badCount : ''), x + 14, y + TITLE_H / 2);
      if (it.base && it.base.baseName) {
        ctx.font = '10.5px Consolas, monospace';
        ctx.fillStyle = 'rgba(154,163,173,0.78)';
        ctx.textAlign = 'right';
        ctx.fillText(it.base.baseName, rightMetaX, y + TITLE_H / 2 - (hasRoleTag ? 5.5 : 0));
        ctx.textAlign = 'left';
      }
      if (hasRoleTag) {
        ctx.font = 'bold 10px Consolas, monospace';
        ctx.textAlign = 'right';
        ctx.fillStyle = it.isSource ? 'rgba(120,220,170,0.9)'
          : it.isPoster ? 'rgba(150,178,214,0.85)' : 'rgba(214,178,110,0.85)';
        ctx.fillText(it.isSource ? '\u25c9 源头'
          : it.isPoster ? '\u25c7 问题键海报' : '\u25c7 候选入口',
          rightMetaX, y + TITLE_H / 2 + (it.base && it.base.baseName ? 6.5 : 0));
        ctx.textAlign = 'left';
      }
      // 方案节点右上角「概述」按钮：点击打开该解决方案的概述浮层
      const bx = x + it.boxW - BOX_BTN_W - 8;
      const by = y + (TITLE_H - BOX_BTN_H) / 2;
      const btnHot = hover.boxBtnStem === it.stem;
      ctx.beginPath();
      ctx.fillStyle = btnHot ? 'rgba(242,169,59,0.36)' : 'rgba(47,143,255,0.20)';
      ctx.strokeStyle = btnHot ? '#ffd166' : 'rgba(130,191,255,0.72)';
      ctx.lineWidth = btnHot ? 1.5 : 1.1;
      if (ctx.roundRect) ctx.roundRect(bx, by, BOX_BTN_W, BOX_BTN_H, 5);
      else ctx.rect(bx, by, BOX_BTN_W, BOX_BTN_H);
      ctx.fill();
      ctx.stroke();
      ctx.font = 'bold 10.5px "Microsoft YaHei", Consolas, sans-serif';
      ctx.textAlign = 'center';
      ctx.fillStyle = btnHot ? '#fff6db' : '#b8dcff';
      ctx.fillText('\u6982\u8ff0', bx + BOX_BTN_W / 2, by + BOX_BTN_H / 2 + 0.5);
      ctx.textAlign = 'left';
      ctx.strokeStyle = 'rgba(92,102,112,0.35)';
      ctx.lineWidth = 1;
      ctx.beginPath(); ctx.moveTo(x, y + TITLE_H); ctx.lineTo(x + it.boxW, y + TITLE_H); ctx.stroke();
      // 自指标记：实现图含自身图1问题（自问自答）——电路板式自指回路：
      // 右缘横出 → 上拐贴框上行 → 顶缘外横走 → 下拐垂入顶缘，拐角圆角。
      // 自指不再在这里画：历史实现是"框上方绕一个小回路"，加上 ⑧c 的
      // selfSegs 会**重复成两个环**。现在统一由 selfSegs 画（框右侧、按
      // via 配色、带「↺ 自指」标注），此处只保留"失配红框"的提示能力——
      // 失配时 selfSegs 的 edge.check.ok=false 会让环画成红色。
      // 框内流图：无图 → 说明文字；低缩放 → 缩略图贴图；细节缩放 → 实时绘制
      if (!it.lay) {
        ctx.font = '11px Consolas, monospace';
        ctx.fillStyle = 'rgba(154,163,173,0.6)';
        ctx.fillText('\u65e0 .lan \u6d41\u56fe', x + 14, y + TITLE_H + 30);
        return;
      }
      if (!detail) {
        const th = it.thumb || (it.thumb = makeThumb(it, x, y));
        if (th) {
          const visH = it.boxH - TITLE_H;
          const k = th.width / it.boxW;
          const sy = Math.min(th.height - visH * k, (it.scrollY || 0) * k);
          ctx.drawImage(th, 0, Math.max(0, sy), th.width, visH * k,
            x, y + TITLE_H, it.boxW, visH);
        }
        return;
      }
      paintInner(ctx, it, x, y, it.scrollY || 0, it.boxH - TITLE_H);
      // 内置上下滚动条：框高超限时右缘轨道 + 拇指（世界坐标，随缩放）
      if (it.maxScrollY > 0) {
        const trackX = x + it.boxW - SCROLL_W - 4;
        const trackY = y + TITLE_H + 6;
        const trackH = it.boxH - TITLE_H - 12;
        const visH = it.boxH - TITLE_H - 24;
        const thumbH = Math.max(24, trackH * visH / (visH + it.maxScrollY));
        const thumbY = trackY + (trackH - thumbH) * (it.scrollY / it.maxScrollY);
        ctx.beginPath();
        ctx.fillStyle = 'rgba(92,102,112,0.35)';
        if (ctx.roundRect) ctx.roundRect(trackX, trackY, SCROLL_W, trackH, 4);
        else ctx.rect(trackX, trackY, SCROLL_W, trackH);
        ctx.fill();
        ctx.beginPath();
        ctx.fillStyle = hover.it === it ? 'rgba(110,168,255,0.7)' : 'rgba(110,168,255,0.45)';
        if (ctx.roundRect) ctx.roundRect(trackX, thumbY, SCROLL_W, thumbH, 4);
        else ctx.rect(trackX, thumbY, SCROLL_W, thumbH);
        ctx.fill();
      }
    }

    function draw() {
      raf = 0;
      const W = Math.round(vw() * dpr()), H = Math.round(vh() * dpr());
      if (canvas.width !== W) canvas.width = W;
      if (canvas.height !== H) canvas.height = H;
      ctx.setTransform(1, 0, 0, 1, 0, 0);
      ctx.clearRect(0, 0, canvas.width, canvas.height);
      ctx.setTransform(dpr() * view.s, 0, 0, dpr() * view.s, dpr() * view.tx, dpr() * view.ty);
      const detail = view.s >= LOD_DETAIL;

      // ── 高亮集合：**渲染期动态计算**（每帧按当前 hover/选中与场景重算）──
      //
      // 不做任何缓存：集合由 hover.it / selStem 与 scene 现场推导，因此
      // 数据、视图、选中/悬停任一变化都会在同一帧反映到画面上。
      //
      // 口径（2026-11-22 修订）：
      //   · **顶层焦点**（没有任何关系指向它）→ 沿替换关系向下取整棵子树
      //     （任意深度，直到叶子）——这样"最终指向的叶子方案框"必然在内；
      //   · **中间层焦点** → 只取一圈直连：焦点 + 直接父 + 直接子 + 直连边，
      //     **不再向下扩散**。向整棵树扩散会把兄弟分支、下游无关方案一起点亮，
      //     表现为"悬停 SubAgentDispatchTask 却亮到别的方案"。
      const focusStems = new Set();
      if (hover.it) focusStems.add(hover.it.stem);
      if (selStem) focusStems.add(selStem);

      const hiBoxes = new Set();
      const hiEdges = new Set();
      if (focusStems.size) {
        const byFrom = scene.byFrom;
        const byTo = scene.byTo;
        const hasIn = scene.hasIn;
        focusStems.forEach((st) => {
          hiBoxes.add(st);
          if (hasIn.has(st)) {
            // 中间层：只点亮这一圈直连关系（父 / 子 / 直连边）
            for (const e of (byFrom.get(st) || [])) { hiEdges.add(e); hiBoxes.add(e.to); }
            for (const e of (byTo.get(st) || [])) { hiEdges.add(e); hiBoxes.add(e.from); }
            return;
          }
          // 顶层：向下整棵子树（BFS，任意深度）
          const q = [st];
          const seen = new Set([st]);
          while (q.length) {
            const cur = q.shift();
            for (const e of (byFrom.get(cur) || [])) {
              hiEdges.add(e);
              if (!seen.has(e.to)) { seen.add(e.to); hiBoxes.add(e.to); q.push(e.to); }
            }
          }
        });
      }
      // 焦点是否为顶层（无入边）：顶层时整棵树额外加底衬，便于识别范围
      const focusIsRoot = focusStems.size > 0 &&
        [...focusStems].every((st) => !scene.hasIn.has(st));

      // ── 跨方案走线（逐层段）──
      // 绘制层次（强制口径）：
      //   ① 常态：所有线段**先画**，方案框后画压在线上——线允许穿过其它
      //      方案框，但穿入时被框遮住，视觉上"从框后面过"；
      //   ② 选中/悬停：把与该方案相关的线段**再画一遍在框之上**，
      //      让它在任何框之上可见（见下方的 top 一遍）。
      ctx.lineJoin = 'round';
      for (const sg of scene.segs) {
        if (!segVisible(sg)) continue;
        paintSeg(sg, false);
      }
      // 回边（真实循环的底出→顶入大圈）与自指环：常态与普通线同层（在框下）
      for (const sg of (scene.backSegs || [])) {
        if (segVisible(sg)) paintSeg(sg, false);
      }
      for (const sg of (scene.selfSegs || [])) {
        if (segVisible(sg)) paintSeg(sg, false);
      }

      // ── 依赖图 / 未连接方案 的分界标记 ──
      if (scene.dividerY != null) {
        ctx.beginPath();
        ctx.strokeStyle = 'rgba(120,132,148,0.35)';
        ctx.lineWidth = 1;
        ctx.setLineDash([10, 8]);
        ctx.moveTo(0, scene.dividerY);
        ctx.lineTo(scene.w, scene.dividerY);
        ctx.stroke();
        ctx.setLineDash([]);
        if (view.s >= LOD_LABEL * 0.7) {
          ctx.font = 'bold 13px Consolas, monospace';
          ctx.textAlign = 'center'; ctx.textBaseline = 'bottom';
          ctx.fillStyle = 'rgba(154,163,173,0.85)';
          ctx.fillText('未与其他方案连接（' + scene.core.aloneCount
            + ' 个 · 下方网格，无替换关系）', scene.w / 2, scene.dividerY - 8);
          ctx.textAlign = 'left';
        }
      }

      // ── 层级标注：强制口径"上层→下层"，让层次在画面上显式可读 ──
      // 每层左侧写"第 N 层"，层与层之间画一条向下的箭头（父在上、子在下）。
      if (view.s >= LOD_LABEL * 0.55 && scene.rows && scene.rows.length > 1) {
        ctx.save();
        ctx.font = 'bold 12px Consolas, monospace';
        ctx.textAlign = 'left';
        ctx.textBaseline = 'middle';
        for (let ri = 0; ri < scene.rows.length; ri++) {
          const row = scene.rows[ri];
          if (!row || row.kind !== 'layer') continue;
          const label = '第 ' + ri + ' 层' + (ri === 0 ? ' · 上层' : '');
          ctx.fillStyle = 'rgba(126,178,255,0.9)';
          ctx.fillText(label, 8, row.top - 10);
          if (ri + 1 < scene.rows.length) {
            const nxt = scene.rows[ri + 1];
            const yA = row.top + row.h + 6;
            const yB = (nxt && nxt.top ? nxt.top : row.bottom + 24) - 8;
            if (yB > yA + 8) {
              const ax = 14;
              ctx.strokeStyle = 'rgba(126,178,255,0.55)';
              ctx.beginPath();
              ctx.moveTo(ax, yA); ctx.lineTo(ax, yB);
              ctx.lineTo(ax - 5, yB - 7); ctx.moveTo(ax, yB);
              ctx.lineTo(ax + 5, yB - 7);
              ctx.stroke();
            }
          }
        }
        ctx.restore();
      }

      // ── 方案框 + 框内流图（哑节点画成窄槽竖线）──
      for (const it of scene.cells) {
        if (!visible(it)) continue;
        paintBox(it, false);
      }

      // ── 高亮渲染（逐框压暗 + 画序保证）──
      // 集合 hiBoxes / hiEdges 已在本次 draw 开头按当前 hover/选中动态算出，
      // 因此任何改动（数据、选中、悬停、视图）在同一帧即生效。
      if (focusStems.size) {
        // ① 压暗非高亮框（只压框，不动连线与标签）
        for (const it of scene.cells) {
          if (it.dummy || !visible(it)) continue;
          if (hiBoxes.has(it.stem)) continue;
          const x = it.x - it.boxW / 2, y = it.y - it.boxH / 2;
          ctx.beginPath();
          ctx.fillStyle = 'rgba(5,7,11,0.68)';
          if (ctx.roundRect) ctx.roundRect(x, y, it.boxW, it.boxH, 10);
          else ctx.rect(x, y, it.boxW, it.boxH);
          ctx.fill();
        }
        // ② 高亮框重绘（压暗之上，辉光描边）——叶子框同样在这里重绘
        for (const st of hiBoxes) {
          const it = scene.byStem.get(st);
          if (it && visible(it)) paintBox(it, true);
        }
        // 顶层焦点：整棵子树加一层淡蓝底衬，标明高亮范围
        if (focusIsRoot && hiBoxes.size > 1) {
          for (const st of hiBoxes) {
            const it = scene.byStem.get(st);
            if (!it || !visible(it)) continue;
            const x = it.x - it.boxW / 2 - 4, y = it.y - it.boxH / 2 - 4;
            ctx.beginPath();
            ctx.fillStyle = 'rgba(120,180,255,0.06)';
            if (ctx.roundRect) ctx.roundRect(x, y, it.boxW + 8, it.boxH + 8, 12);
            else ctx.rect(x, y, it.boxW + 8, it.boxH + 8);
            ctx.fill();
          }
        }
        // ③ 高亮连线最后画（压在框之上，跨层不截断）
        for (const sg of scene.segs) {
          if (!sg.edge || !hiEdges.has(sg.edge)) continue;
          if (segVisible(sg)) paintSeg(sg, true);
        }
        for (const sg of (scene.backSegs || [])) {
          if (!sg.edge || !hiEdges.has(sg.edge)) continue;
          if (segVisible(sg)) paintSeg(sg, true);
        }
        for (const sg of (scene.selfSegs || [])) {
          if (!sg.edge || !hiEdges.has(sg.edge)) continue;
          if (segVisible(sg)) paintSeg(sg, true);
        }
      }
    }
    const schedule = () => { if (!raf) raf = requestAnimationFrame(draw); };

    // ── 交互：拖动平移 / 滚轮缩放（指针锚定）/ 双击复位 ──
    // 单击框 = 选中高亮（不关闭）；双击框 = 回跳该方案详情；
    // 双击空白 = 适配全图。微拖动不再触发"跳回详情"，杜绝误触关闭。
    let drag = null;
    const worldPos = (e) => {
      const r = canvas.getBoundingClientRect();
      return {
        x: (e.clientX - r.left - view.tx) / view.s,
        y: (e.clientY - r.top - view.ty) / view.s,
        mx: e.clientX - r.left, my: e.clientY - r.top,
      };
    };
    const pickable = scene.items.filter((it) => !it.dummy);
    const hitBox = (wx, wy) => pickable.find((it) =>
      Math.abs(wx - it.x) <= it.boxW / 2 && Math.abs(wy - it.y) <= it.boxH / 2) || null;
    // 命中框内滚动条轨道（右缘）→ 返回 {it} 供拖拽滚动
    const hitScroll = (wx, wy) => pickable.find((it) => {
      if (!(it.maxScrollY > 0)) return false;
      const x = it.x - it.boxW / 2, y = it.y - it.boxH / 2;
      return wx >= x + it.boxW - SCROLL_W - 8 && wx <= x + it.boxW &&
        wy >= y + TITLE_H && wy <= y + it.boxH;
    }) || null;
    // 命中方案框标题栏右上角的「概述」按钮 → 点击直接打开该解决方案的概述信息
    const hitBoxOverviewBtn = (it, wx, wy) => {
      if (!it || it.dummy) return false;
      const x = it.x - it.boxW / 2, y = it.y - it.boxH / 2;
      const bx = x + it.boxW - BOX_BTN_W - 8;
      const by = y + (TITLE_H - BOX_BTN_H) / 2;
      return wx >= bx - 3 && wx <= bx + BOX_BTN_W + 3 && wy >= by - 3 && wy <= by + BOX_BTN_H + 3;
    };
    // 命中方案框内的具体问答流图节点卡 → 点击弹出该节点所使用方案或映射的概述信息
    const hitInnerNode = (it, wx, wy) => {
      if (!it || !it.lay || !it.g || !Array.isArray(it.g.nodes)) return null;
      const x = it.x - it.boxW / 2, y = it.y - it.boxH / 2;
      if (wx < x || wx > x + it.boxW || wy < y + TITLE_H || wy > y + it.boxH) return null;
      if (it.maxScrollY > 0 && wx >= x + it.boxW - SCROLL_W - 8) return null;
      const ox = it.x, oy = y + TITLE_H - (it.scrollY || 0);
      for (const n of it.g.nodes) {
        const p = it.lay.pos.get(n.id);
        if (!p) continue;
        const sz = nodeSize(n);
        if (Math.abs(wx - (ox + p.x)) <= sz.w / 2 && Math.abs(wy - (oy + p.y)) <= sz.h / 2) {
          return n;
        }
      }
      return null;
    };

    const onWinMove = (e) => {
      if (!drag) return;
      if (drag.scroll) {
        // 滚动条拖拽：像素位移按轨道/内容比例折算为内容滚动量
        const it = drag.scroll;
        const trackH = it.boxH - TITLE_H - 12;
        const visH = it.boxH - TITLE_H - 24;
        const dScroll = (e.clientY - drag.y) / view.s / trackH * (visH + it.maxScrollY);
        it.scrollY = Math.max(0, Math.min(it.maxScrollY, drag.scrollY0 + dScroll));
        schedule();
        return;
      }
      const dx = e.clientX - drag.x, dy = e.clientY - drag.y;
      if (Math.abs(dx) + Math.abs(dy) > 4) drag.moved = true;
      view.tx = drag.tx + dx; view.ty = drag.ty + dy;
      schedule();
    };
    const onWinUp = (e) => {
      if (!drag) return;
      canvas.style.cursor = 'grab';
      const wasDrag = drag.moved, wasScroll = drag.scroll;
      drag = null;
      if (!wasDrag && !wasScroll) {
        const { x: wx, y: wy } = worldPos(e);
        const hit = hitBox(wx, wy);
        selStem = hit ? hit.stem : null;
        schedule();
        if (hit) {
          if (hitBoxOverviewBtn(hit, wx, wy) &&
            window.MapOverviewUI &&
            typeof window.MapOverviewUI.showForSolution === 'function') {
            window.MapOverviewUI.showForSolution(hit.stem, e, {
              canvasId: canvas.id || 'sol-ov-canvas',
              fromPanorama: true,
            });
            return;
          }
          const innerN = hitInnerNode(hit, wx, wy);
          if (innerN && window.MapOverviewUI && typeof window.MapOverviewUI.showForNode === 'function') {
            window.MapOverviewUI.showForNode(innerN, e, {
              canvasId: canvas.id || 'sol-ov-canvas',
              solutionStem: hit.stem,
            });
          }
        }
      }
    };

    /** 框是否已完整落在可视区内（含少量边距）。
     *  检索"下一个"用它判断要不要动视口——已经看得见就别抢用户的浏览位置。 */
    const isBoxVisible = (it) => {
      const m = 24;
      const x0 = it.x * view.s + view.tx;
      const y0 = it.y * view.s + view.ty;
      const hw = it.boxW * view.s / 2, hh = it.boxH * view.s / 2;
      return x0 - hw >= m && y0 - hh >= m &&
        x0 + hw <= vw() - m && y0 + hh <= vh() - m;
    };
    const onDown = (e) => {
      const { x: wx, y: wy } = worldPos(e);
      // 低缩放下滚动条在屏幕上近乎不可见——不拦截，保证拖动一律为平移
      const sb = view.s >= LOD_DETAIL ? hitScroll(wx, wy) : null;
      drag = sb
        ? { scroll: sb, x: e.clientX, y: e.clientY, scrollY0: sb.scrollY, moved: false }
        : { x: e.clientX, y: e.clientY, tx: view.tx, ty: view.ty, moved: false };
      canvas.style.cursor = 'grabbing';
      e.preventDefault();
    };
    canvas.addEventListener('mousedown', onDown);
    window.addEventListener('mousemove', onWinMove);
    window.addEventListener('mouseup', onWinUp);
    // 悬停只记录"当前指向哪个框"；高亮集合一律在 draw() 里按当前状态
    // 动态推导（不在事件里缓存），保证任何改动都即时反映到画面。
    const setHover = (it, btnStem) => {
      if (hover.it === it && hover.boxBtnStem === btnStem) return;
      hover.it = it;
      hover.boxBtnStem = btnStem || null;
      canvas.style.cursor = it ? 'pointer' : 'grab';
      schedule();
    };
    const onHoverMove = (e) => {
      if (drag) return;
      const { x: wx, y: wy } = worldPos(e);
      const hb = hitBox(wx, wy);
      setHover(hb, (hb && hitBoxOverviewBtn(hb, wx, wy)) ? hb.stem : null);
    };
    const onLeave = () => setHover(null, null);
    canvas.addEventListener('mousemove', onHoverMove);
    canvas.addEventListener('mouseleave', onLeave);
    const onWheel = (e) => {
      e.preventDefault();
      const { x: wx, y: wy, mx, my } = worldPos(e);
      // 悬停框可滚（且细节可见、该方向未到端头）→ 滚动框内流图；
      // 否则放行到整图缩放——避免滚轮被悬停框"吞掉"或滚到端头后缩放卡死。
      const over = hitBox(wx, wy);
      if (over && over.maxScrollY > 0 && view.s >= LOD_DETAIL) {
        const canUp = over.scrollY > 0, canDown = over.scrollY < over.maxScrollY;
        if ((e.deltaY < 0 && canUp) || (e.deltaY > 0 && canDown)) {
          // 世界位移随缩放换算并钳制，防止低缩放下 deltaY/view.s 放大成巨量跳变
          const d = e.deltaY * 0.8 / Math.max(view.s, 0.5);
          over.scrollY = Math.max(0, Math.min(over.maxScrollY, over.scrollY + d));
          schedule();
          return;
        }
      }
      const f = e.deltaY < 0 ? 1.12 : 1 / 1.12;
      const s2 = Math.max(0.06, Math.min(4, view.s * f));
      const k = s2 / view.s;
      view.tx = mx - (mx - view.tx) * k;
      view.ty = my - (my - view.ty) * k;
      view.s = s2;
      schedule();
    };
    canvas.addEventListener('wheel', onWheel, { passive: false });
    const onDbl = (e) => {
      const { x: wx, y: wy } = worldPos(e);
      const hit = hitBox(wx, wy);
      if (hit && opts && opts.onPick) { selStem = hit.stem; opts.onPick(hit.stem); }
      else { fit(); schedule(); }
    };
    canvas.addEventListener('dblclick', onDbl);
    window.addEventListener('resize', schedule);

    fit();
    if (opts && opts.view) {
      view.s = opts.view.s || view.s;
      if (opts.view.tx != null) view.tx = opts.view.tx;
      if (opts.view.ty != null) view.ty = opts.view.ty;
    }
    draw();
    return {
      scene, refit() { fit(); schedule(); },
      /** 直接设置视口（世界→输出）：深链/定位到某个方案框时用得上 */
      setView(s, tx, ty) {
        if (s) view.s = s;
        if (tx != null) view.tx = tx;
        if (ty != null) view.ty = ty;
        schedule();
      },
      /** 居中到某个方案框并按 maxScale 放大 */
      focus(stem, maxScale) {
        const it = scene.byStem.get(stem);
        if (!it) return false;
        const s2 = Math.max(0.06, Math.min(maxScale || 1, (vw() - 60) / it.boxW, (vh() - 60) / it.boxH));
        view.s = s2;
        view.tx = vw() / 2 - it.x * s2;
        view.ty = vh() / 2 - it.y * s2;
        selStem = stem;
        schedule();
        return true;
      },
      /**
       * 检索：按关键子在方案名里做子串匹配（不区分大小写）。
       *
       * **口径：检索默认只改高亮，绝不移动视口。**
       * 早期实现每次 search 都 `gotoHit(0)` 并把 scale 钉成 0.75，于是
       * 用户正在拖动/缩放时只要继续键入、改词、甚至清空，视口就被强行
       * 拉回第一个命中——表现为"搜索后下方视图无法自由活动"。
       * 现在改为：
       *   · 单纯输入（opt.reveal 不为真）→ 只更新命中集合与高亮；
       *   · opt.reveal 为真（回车/↑↓/按钮）→ 才定位到当前项。
       * 返回 {total, hits, matched}，matched 表示命中集合是否变化
       * （调用方据此决定是否把命中下标重置到 0）。
       */
      search(raw, opt) {
        const q = String(raw == null ? '' : raw).trim();
        search.query = q.toLowerCase();
        const prevKey = search.hitList.join('\u0000');
        search.hits = new Set();
        search.hitList = [];
        if (search.query) {
          const ql = search.query;
          const scored = [];
          for (const it of scene.items) {
            if (it.dummy || !it.stem) continue;
            const s = it.stem;
            const sl = s.toLowerCase();
            const i = sl.indexOf(ql);
            if (i < 0) continue;
            let rank;
            if (sl === ql) rank = 0;
            else if (i === 0) rank = 1;
            else if (s[i] === '_' || (s[i] >= 'A' && s[i] <= 'Z')) rank = 2;
            else rank = 3;
            scored.push({ stem: s, rank, len: s.length });
          }
          scored.sort((a, b) => a.rank - b.rank || a.len - b.len ||
            (a.stem < b.stem ? -1 : a.stem > b.stem ? 1 : 0));
          search.hitList = scored.map((x) => x.stem);
          search.hits = new Set(search.hitList);
        }
        const matched = prevKey !== search.hitList.join('\u0000');
        // 命中集合变了才重置下标；沿用同一批命中时保留用户已选的位置
        if (matched) search.cur = search.hitList.length > 0 ? 0 : -1;
        // 只有显式要求定位时才动视口
        if (opt && opt.reveal && search.hitList.length > 0) {
          this.gotoHit(search.cur < 0 ? 0 : search.cur, opt);
        }
        else {
          schedule();
        }
        return { total: search.hitList.length, hits: search.hitList.slice(), matched };
      },
      /** 定位到第 idx 个命中项（循环）。返回该 stem 或 null */
      gotoHit(idx, opt) {
        const n = search.hitList.length;
        if (n === 0) return null;
        let k = Number(idx);
        k = isFinite(k) ? ((k % n) + n) % n : 0;
        search.cur = k;
        const stem = search.hitList[k];
        const it = scene.byStem.get(stem);
        if (it) {
          selStem = stem;
          // 已在视口内可见就不动视口——避免"翻到下一个"把用户的浏览位置
          // 整个抹掉。只有当前框跑出可视区（或太小时）才重新居中。
          if (!(opt && opt.onlyIfOffscreen) || !isBoxVisible(it)) {
            const maxS = (opt && opt.maxScale) || 0.75;
            const s2 = Math.max(0.06, Math.min(maxS, (vw() - 120) / it.boxW, (vh() - 120) / it.boxH));
            view.s = s2;
            view.tx = vw() / 2 - it.x * s2;
            view.ty = vh() / 2 - it.y * s2;
          }
        }
        schedule();
        return stem;
      },
      /** 下一个/上一个命中项 */
      nextHit(step, opt) {
        const n = search.hitList.length;
        if (n === 0) return null;
        return this.gotoHit((search.cur + (step || 1) + n) % n, opt);
      },
      /** 当前检索状态快照（计数显示用） */
      searchState() {
        return {
          query: search.query, total: search.hitList.length,
          index: search.cur, current: search.cur >= 0 ? search.hitList[search.cur] : null,
        };
      },
      /** 清空检索高亮（不改变视口） */
      clearSearch() {
        search.query = ''; search.hits = new Set(); search.hitList = []; search.cur = -1;
        schedule();
      },
      dispose() {
        window.removeEventListener('resize', schedule);
        window.removeEventListener('mousemove', onWinMove);
        window.removeEventListener('mouseup', onWinUp);
        canvas.removeEventListener('mousedown', onDown);
        canvas.removeEventListener('mousemove', onHoverMove);
        canvas.removeEventListener('mouseleave', onLeave);
        canvas.removeEventListener('wheel', onWheel);
        canvas.removeEventListener('dblclick', onDbl);
        if (raf) cancelAnimationFrame(raf);
      },
    };
  }

  window.SolutionOverview = { mount, _buildScene: buildScene };
})();