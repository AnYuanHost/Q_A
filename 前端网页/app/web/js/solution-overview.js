/**
 * 全部解决方案视图演示 —— 单画布世界坐标渲染
 *
 * 数据：GET /api/v1/solutions/graphs → {items:[{stem,base,g,parentSigs}], edges:[{from,to,nodes}]}
 * 布局（按"替换关系"分层）：
 *   - 图1为空（无启发性父节点）的方案置于最顶层；
 *   - 逐层下放：图1签名命中已布置方案实现图的 → 置于父层之下，
 *     层深 = max(已定位父层) + 1（多父只画一次，各父各自引线）；
 *   - 父任务非空但始终未被启发的 → 最底部行（超宽自动换行）。
 * 边样式：电路板式正交走线——出入点沿框缘散开、垂直出框 →
 *   间隙通道内横走 → 垂直入框；行间隙按过线数动态预留通道空间。
 * 渲染优化：
 *   - 世界坐标 + 视口剔除（视口外整框跳过，边亦然）；
 *   - LOD：缩放 < LOD_DETAIL 时框内改贴一次性栅格化的缩略图位图
 *     （懒生成缓存于 it.thumb，drawImage 按 scrollY 取源矩形），
 *     缩放 < LOD_LABEL 时不画边标签；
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
  const TITLE_H = 30;      // 框标题栏高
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

  function textWidth(s, asciiPx) {
    let w = 0;
    for (const ch of String(s || '')) w += ch.charCodeAt(0) > 0x2e80 ? asciiPx + 5 : asciiPx;
    return w;
  }
  function nodeSize(n) {
    return { w: Math.max(110, Math.min(300, textWidth(n.label, 7) + 28)), h: NODE_H };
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
      c2.font = '11px Consolas, monospace';
      c2.fillStyle = c;
      c2.fillText(n.label, ox + p.x, oy + p.y - 6);
      c2.font = '9.5px Consolas, monospace';
      c2.fillStyle = 'rgba(180,190,200,0.7)';
      c2.fillText(STATE_TEXT[sk] || n.state || '', ox + p.x, oy + p.y + 9);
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

  /** 场景构建：分层 + 定位 + 边表 */
  function buildScene(data) {
    const items = (data && data.items) || [];
    const edges = (data && data.edges) || [];
    const byStem = new Map();

    // ① 框尺寸（按各方案流图大小）
    for (const it of items) {
      byStem.set(it.stem, it);
      if (it.g && it.g.nodes.length) {
        it.lay = layoutInner(it.g);
        it.boxW = Math.max(200, it.lay.w + BOX_PAD * 2);
        it.boxH = Math.min(BOX_MAX_H, TITLE_H + it.lay.h + 24);
        it.scrollY = 0;
        it.maxScrollY = Math.max(0, TITLE_H + it.lay.h + 24 - it.boxH);
      } else {
        it.lay = null;
        it.boxW = 220; it.boxH = TITLE_H + 66;
      }
    }

    // ② 分层：图1为空 → 层0；启发性父节点命中已定位方案 → max(父层)+1
    const parentsOf = new Map(); // stem -> [parentStem]
    const dedupEdges = [];
    const seen = new Set();
    for (const e of edges) {
      // 去重键要带 rel：同一对方案可能同时存在占位边与投递边，
      // 只按 from|to 去重会把其中一条吞掉（两类关系语义不同，都要画）。
      const k = e.from + '|' + e.to + '|' + (e.rel || 'placeholder');
      if (seen.has(k) || !byStem.has(e.from) || !byStem.has(e.to)) continue;
      seen.add(k); dedupEdges.push(e);
      if (!parentsOf.has(e.to)) parentsOf.set(e.to, []);
      parentsOf.get(e.to).push(e.from);
    }
    // 结构失配计数：服务端 check.ok===false 的边，两端方案框标题各计一次
    for (const it of items) it.badCount = 0;
    for (const e of dedupEdges) {
      if (e.check && e.check.ok === false) {
        byStem.get(e.from).badCount++;
        byStem.get(e.to).badCount++;
      }
    }
    const tierOf = new Map();
    for (const it of items) if (!(it.parentSigs && it.parentSigs.length)) tierOf.set(it.stem, 0);
    let guard = 0, changed = true;
    while (changed && guard++ < items.length + 2) {
      changed = false;
      for (const it of items) {
        if (tierOf.has(it.stem)) continue;
        const ps = (parentsOf.get(it.stem) || []).filter((p) => tierOf.has(p));
        if (ps.length) {
          tierOf.set(it.stem, Math.max.apply(null, ps.map((p) => tierOf.get(p))) + 1);
          changed = true;
        }
      }
    }
    const maxTier = tierOf.size ? Math.max.apply(null, [...tierOf.values()]) : 0;
    const tiers = [];
    for (let t = 0; t <= maxTier; t++) tiers.push(items.filter((it) => tierOf.get(it.stem) === t));
    const orphans = items.filter((it) => !tierOf.has(it.stem));

    // ③ 层内排序：按已定位父框的平均 x（barycenter）减少跨线
    for (let t = 1; t < tiers.length; t++) {
      tiers[t].sort((a, b) => {
        const avg = (it) => {
          const ps = (parentsOf.get(it.stem) || []).filter((p) => byStem.get(p) && byStem.get(p).x != null);
          return ps.length ? ps.reduce((s, p) => s + byStem.get(p).x, 0) / ps.length : 0;
        };
        return avg(a) - avg(b) || a.stem.localeCompare(b.stem);
      });
    }

    // ④ 底部带：父任务非空但未被启发（含兄弟互指环）的方案。
    //    孤儿内部再分深度：被其他孤儿引用的排在上面、其下的被推后——
    //    兄弟簇保持"承载者在上、被启发者在下"的读序；无父孤儿列首行。
    const oDepth = new Map(orphans.map((it) => [it.stem, 0]));
    for (let pass = 0; pass < 6; pass++) {
      for (const it of orphans) {
        const ps = (parentsOf.get(it.stem) || []).filter((p) => oDepth.has(p));
        if (!ps.length) continue;
        const d = Math.max.apply(null, ps.map((p) => oDepth.get(p))) + 1;
        if (d > oDepth.get(it.stem)) oDepth.set(it.stem, d);
      }
    }
    const oTiers = [];
    for (const it of orphans) {
      const d = oDepth.get(it.stem);
      (oTiers[d] = oTiers[d] || []).push(it);
    }

    // 底部行宽上限 = 上层最宽行；每个孤儿深度段按上限自动换行
    const upperWidths = tiers.map((r) => r.reduce((s, it) => s + it.boxW, 0) + COL_GAP * Math.max(0, r.length - 1));
    const limit = Math.max(600, Math.max.apply(null, upperWidths.concat([0])));
    const bottomRows = [];
    for (const seg of oTiers) {
      if (!seg) continue;
      let cur = [], curW = 0;
      for (const it of seg) {
        if (cur.length && curW + COL_GAP + it.boxW > limit) { bottomRows.push(cur); cur = []; curW = 0; }
        cur.push(it); curW += it.boxW + COL_GAP;
      }
      if (cur.length) bottomRows.push(cur);
    }
    for (const r of bottomRows) {
      upperWidths.push(r.reduce((s, it) => s + it.boxW, 0) + COL_GAP * Math.max(0, r.length - 1));
    }
    const sceneW = Math.max.apply(null, upperWidths.concat([400]));

    // ⑤ 逐行定位 + 电路板式正交走线规划
    const rows = tiers.concat(bottomRows);
    rows.forEach((row, ri) => row.forEach((it) => { it.row = ri; }));
    const LANE = 11;                       // 走线通道间距
    const gapsCross = new Array(rows.length).fill(0); // 间隙 i（row i-1 与 row i 之间）穿过的线数
    const archCount = new Map();           // row -> 拱线数（同级/回指边绕顶）
    for (const e of dedupEdges) {
      const a = byStem.get(e.from), b = byStem.get(e.to);
      e.ar = a.row; e.br = b.row;
      if (e.br > e.ar) {
        e.kind = 'down';
        for (let i = e.ar + 1; i <= e.br; i++) gapsCross[i]++;
      } else {
        e.kind = 'arch';
        archCount.set(e.ar, (archCount.get(e.ar) || 0) + 1);
        if (e.ar > 0) gapsCross[e.ar]++;   // 拱线借用该行之上间隙的通道
      }
    }
    // 通道号：down 边在父行下侧首条间隙内分配；arch 边在行内分配
    const gapLane = new Array(rows.length).fill(0);
    const archLaneIdx = new Map();
    for (const e of dedupEdges) {
      if (e.kind === 'down') e.lane = gapLane[e.ar + 1]++;
      else { const k = e.ar; e.lane = archLaneIdx.get(k) || 0; archLaneIdx.set(k, e.lane + 1); }
    }
    // 出入点在框缘散开（出点底缘 / 入点顶缘），避免多线重叠一处
    for (const it of items) { it.outN = 0; it.inN = 0; }
    for (const e of dedupEdges) { byStem.get(e.from).outN++; byStem.get(e.to).inN++; }
    {
      const o = new Map(), i2 = new Map();
      for (const e of dedupEdges) {
        e.ox = o.get(e.from) || 0; o.set(e.from, e.ox + 1);
        e.ix = i2.get(e.to) || 0; i2.set(e.to, e.ix + 1);
      }
    }
    // 间隙高度：基础行距 + 按过线数预留走线通道空间
    const gapH = (i) => ROW_GAP + Math.min(260, gapsCross[i] * LANE);
    const topPad = (archCount.get(0) || 0) * LANE + 30; // row0 拱线占用场景顶缘外空间
    let y = topPad;
    for (let ri = 0; ri < rows.length; ri++) {
      const row = rows[ri];
      const rowH = Math.max.apply(null, row.map((it) => it.boxH));
      const rowW = row.reduce((s, it) => s + it.boxW, 0) + COL_GAP * Math.max(0, row.length - 1);
      let x = (sceneW - rowW) / 2;
      for (const it of row) {
        it.x = x + it.boxW / 2; it.y = y + rowH / 2;
        x += it.boxW + COL_GAP;
      }
      y += rowH + (ri + 1 < rows.length ? gapH(ri + 1) : 0);
    }
    // 边走线锚点（通道纵坐标在行定位后才能确定）
    for (const e of dedupEdges) {
      const a = byStem.get(e.from), b = byStem.get(e.to);
      e.chanY = a.y + a.boxH / 2 + 16 + e.lane * LANE;
      e.archY = Math.min(a.y - a.boxH / 2, b.y - b.boxH / 2) - 14 - e.lane * LANE;
    }

    return { items, edges: dedupEdges, byStem, parentsOf, w: sceneW, h: Math.max(120, y) };
  }

  /** 挂载到 canvas：data=服务端 /solutions/graphs，opts.onPick(stem) 点击框回调 */
  function mount(canvas, data, opts) {
    const scene = buildScene(data);
    const ctx = canvas.getContext('2d');
    const view = { s: 1, tx: 0, ty: 0 };
    const hover = { it: null };
    let selStem = null; // 单击选中的方案框（高亮，不关闭视图）
    let relSet = null;   // 悬停关联方案集合（指向与被指向邻居）
    let maskCv = null;   // 蒙版离屏画布（懒建，复用）
    let raf = 0;

    const vw = () => canvas.clientWidth || 800;
    const vh = () => canvas.clientHeight || 480;
    const dpr = () => Math.min(window.devicePixelRatio || 1, 2);

    function fit() {
      const s = Math.min(1, (vw() - 30) / scene.w, (vh() - 30) / scene.h);
      view.s = Math.max(0.06, s);
      view.tx = (vw() - scene.w * view.s) / 2;
      view.ty = (vh() - scene.h * view.s) / 2;
    }
    function visible(it) {
      const x0 = -view.tx / view.s, y0 = -view.ty / view.s;
      const x1 = (vw() - view.tx) / view.s, y1 = (vh() - view.ty) / view.s;
      return it.x + it.boxW / 2 > x0 && it.x - it.boxW / 2 < x1 &&
             it.y + it.boxH / 2 > y0 && it.y - it.boxH / 2 < y1;
    }

    /** 电路板式正交启发边：出入点沿框缘散开、垂直出框 → 通道横走 →
        垂直入框，拐角圆角；strong=悬停关联高亮 */
    function paintEdge(e, strong) {
      const a = scene.byStem.get(e.from), b = scene.byStem.get(e.to);
      if (!a || !b) return;
      const spread = 14;
      const x1 = Math.max(a.x - a.boxW / 2 + 14, Math.min(a.x + a.boxW / 2 - 14, a.x + (e.ox - (a.outN - 1) / 2) * spread));
      const x2 = Math.max(b.x - b.boxW / 2 + 14, Math.min(b.x + b.boxW / 2 - 14, b.x + (e.ix - (b.inN - 1) / 2) * spread));
      const ly = e.kind === 'down' ? e.chanY : e.archY;
      // 结构失配边（服务端 check.ok===false）：红色虚线 + ⚠ 标签
      const bad = e.check && e.check.ok === false;
      // 两类关系视觉分开：占位边=蓝实线（构建期替换），
      // 投递边=青虚线（运行时抛任务键，捕获链另起一条链）。
      const isPost = e.rel === 'post';
      ctx.beginPath();
      ctx.strokeStyle = strong ? (isPost ? 'rgba(140,240,220,0.98)' : 'rgba(160,205,255,0.95)')
        : bad ? 'rgba(255,96,96,0.8)'
          : isPost ? 'rgba(90,220,190,0.5)' : 'rgba(110,168,255,0.4)';
      ctx.lineWidth = strong ? 2.4 : 1.5;
      if (bad && !strong) ctx.setLineDash([7, 4]);
      else if (isPost && !strong) ctx.setLineDash([2, 5]);
      const y0 = e.kind === 'down' ? a.y + a.boxH / 2 : a.y - a.boxH / 2;
      const y3 = b.y - b.boxH / 2;
      pcbPath(ctx, [
        { x: x1, y: y0 }, { x: x1, y: ly }, { x: x2, y: ly }, { x: x2, y: y3 },
      ], 7);
      ctx.stroke();
      ctx.setLineDash([]);
      // 箭头：垂直指入目标顶缘
      ctx.beginPath();
      ctx.moveTo(x2, y3 + 1);
      ctx.lineTo(x2 - 4.4, y3 - 9);
      ctx.lineTo(x2 + 4.4, y3 - 9);
      ctx.closePath();
      ctx.fillStyle = strong ? (isPost ? 'rgba(140,240,220,0.98)' : 'rgba(160,205,255,0.95)')
        : bad ? 'rgba(255,96,96,0.8)'
          : isPost ? 'rgba(90,220,190,0.7)' : 'rgba(110,168,255,0.6)';
      ctx.fill();
      // 边标签：命中的启发性父节点名（挂在横走段上方，缩放足够时才画）
      if (view.s >= LOD_LABEL && e.nodes && e.nodes.length) {
        ctx.font = '11px Consolas, monospace';
        ctx.textAlign = 'center'; ctx.textBaseline = 'bottom';
        ctx.fillStyle = strong ? 'rgba(175,215,255,0.95)'
          : bad ? 'rgba(255,120,120,0.9)' : 'rgba(110,168,255,0.75)';
        ctx.fillText((bad ? '\u26a0 ' : '') + (isPost ? '\u293b ' : '') + e.nodes.join('\u3001'), (x1 + x2) / 2, ly - 3);
        if (strong && bad && e.check.problems && e.check.problems.length) {
          ctx.fillStyle = 'rgba(255,140,140,0.95)';
          ctx.fillText('\u26a0 ' + String(e.check.problems[0]).slice(0, 60), (x1 + x2) / 2, ly - 16);
        }
      }
    }

    /** 方案框 + 框内流图；spotlight=蒙版之上重绘（附加辉光外廓） */
    function paintBox(it, spotlight) {
      const on = spotlight || hover.it === it || selStem === it.stem;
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
      // 框体
      ctx.beginPath();
      ctx.fillStyle = spotlight ? 'rgba(110,168,255,0.10)' : on ? 'rgba(242,169,59,0.10)' : 'rgba(16,20,26,0.92)';
      ctx.strokeStyle = spotlight ? '#9cc8ff' : selStem === it.stem ? '#ffc76b' : on ? '#ffc76b' : it.lay ? 'rgba(242,169,59,0.45)' : 'rgba(92,102,112,0.6)';
      ctx.lineWidth = on ? 2.2 : 1.4;
      if (ctx.roundRect) ctx.roundRect(x, y, it.boxW, it.boxH, 10);
      else ctx.rect(x, y, it.boxW, it.boxH);
      ctx.fill(); ctx.stroke();
      // 标题栏：stem + 归属库名
      ctx.textAlign = 'left'; ctx.textBaseline = 'middle';
      ctx.font = 'bold 13px Consolas, monospace';
      ctx.fillStyle = '#f2a93b';
      ctx.fillText(it.stem + (it.badCount ? '  ⚠' + it.badCount : ''), x + 14, y + TITLE_H / 2);
      if (it.base && it.base.baseName) {
        ctx.font = '10.5px Consolas, monospace';
        ctx.fillStyle = 'rgba(154,163,173,0.75)';
        ctx.textAlign = 'right';
        ctx.fillText(it.base.baseName, x + it.boxW - 12, y + TITLE_H / 2);
        ctx.textAlign = 'left';
      }
      ctx.strokeStyle = 'rgba(92,102,112,0.35)';
      ctx.lineWidth = 1;
      ctx.beginPath(); ctx.moveTo(x, y + TITLE_H); ctx.lineTo(x + it.boxW, y + TITLE_H); ctx.stroke();
      // 自指标记：实现图含自身图1问题（自问自答）——电路板式自指回路：
      // 右缘横出 → 上拐贴框上行 → 顶缘外横走 → 下拐垂入顶缘，拐角圆角。
      if (it.selfRef) {
        // 自指结构失配：红色虚线回路
        const selfBad = it.selfRefCheck && it.selfRefCheck.ok === false;
        const rx = x + it.boxW, ty = y;
        const ex = rx - 50, hy = ty - 22;
        ctx.beginPath();
        ctx.strokeStyle = selfBad ? 'rgba(255,96,96,0.8)' : 'rgba(110,168,255,0.6)';
        ctx.lineWidth = 1.4;
        if (selfBad) ctx.setLineDash([7, 4]);
        pcbPath(ctx, [
          { x: rx, y: y + TITLE_H + 10 }, { x: rx + 22, y: y + TITLE_H + 10 },
          { x: rx + 22, y: hy }, { x: ex, y: hy }, { x: ex, y: ty },
        ], 8);
        ctx.stroke();
        ctx.setLineDash([]);
        ctx.beginPath();
        ctx.moveTo(ex, ty + 1);
        ctx.lineTo(ex - 4.4, ty - 9);
        ctx.lineTo(ex + 4.4, ty - 9);
        ctx.closePath();
        ctx.fillStyle = selfBad ? 'rgba(255,96,96,0.8)' : 'rgba(110,168,255,0.6)';
        ctx.fill();
        // 自指投递键：让"它投递给谁"看得见（否则自指只是一个无信息的回环）
        const selfKeys = (it.selfRefCheck && it.selfRefCheck.keys) || [];
        if (selfKeys.length && view.s >= LOD_LABEL) {
          ctx.font = '10px Consolas, monospace';
          ctx.textAlign = 'right'; ctx.textBaseline = 'bottom';
          ctx.fillStyle = selfBad ? 'rgba(255,140,140,0.95)' : 'rgba(140,200,255,0.85)';
          ctx.fillText('↺ ' + selfKeys.join('、'), ex - 4, hy - 3);
          ctx.textAlign = 'left';
        }
      }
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

      // ── 跨方案边 ──
      ctx.lineJoin = 'round';
      for (const e of scene.edges) {
        const a = scene.byStem.get(e.from), b = scene.byStem.get(e.to);
        if (!a || !b) continue;
        if (!visible(a) && !visible(b)) continue;
        paintEdge(e, false);
      }

      // ── 方案框 + 框内流图 ──
      for (const it of scene.items) {
        if (!visible(it)) continue;
        paintBox(it, false);
      }

      // ── 悬停关联高亮：羽化蒙版压暗其余，相关框/边重绘 ──
      if (hover.it && relSet && typeof document !== 'undefined') {
        if (!maskCv) maskCv = document.createElement('canvas');
        const mw = canvas.width, mh = canvas.height, d = dpr();
        if (maskCv.width !== mw) maskCv.width = mw;
        if (maskCv.height !== mh) maskCv.height = mh;
        const mc = maskCv.getContext('2d');
        mc.setTransform(1, 0, 0, 1, 0, 0);
        mc.clearRect(0, 0, mw, mh);
        mc.fillStyle = 'rgba(5,7,11,0.60)';
        mc.fillRect(0, 0, mw, mh);
        // destination-out 开孔 + shadowBlur 羽化孔缘 → 模糊蒙版观感
        mc.globalCompositeOperation = 'destination-out';
        mc.fillStyle = '#000';
        mc.shadowColor = 'rgba(0,0,0,1)';
        mc.shadowBlur = 22 * d;
        const pad = 14 * view.s * d;
        for (const st of relSet) {
          const it = scene.byStem.get(st);
          if (!it || !visible(it)) continue;
          const sx = (it.x - it.boxW / 2) * view.s + view.tx;
          const sy = (it.y - it.boxH / 2) * view.s + view.ty;
          mc.fillRect(sx * d - pad, sy * d - pad,
            it.boxW * view.s * d + pad * 2, it.boxH * view.s * d + pad * 2);
        }
        mc.globalCompositeOperation = 'source-over';
        mc.shadowBlur = 0;
        ctx.save();
        ctx.setTransform(1, 0, 0, 1, 0, 0);
        ctx.drawImage(maskCv, 0, 0);
        ctx.restore();
        // 关联边与相关框重绘于蒙版之上
        for (const e of scene.edges) {
          if (e.from !== hover.it.stem && e.to !== hover.it.stem) continue;
          const a = scene.byStem.get(e.from), b = scene.byStem.get(e.to);
          if (a && b && (visible(a) || visible(b))) paintEdge(e, true);
        }
        for (const st of relSet) {
          const it = scene.byStem.get(st);
          if (it && visible(it)) paintBox(it, true);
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
    const hitBox = (wx, wy) => scene.items.find((it) =>
      Math.abs(wx - it.x) <= it.boxW / 2 && Math.abs(wy - it.y) <= it.boxH / 2) || null;
    // 命中框内滚动条轨道（右缘）→ 返回 {it} 供拖拽滚动
    const hitScroll = (wx, wy) => scene.items.find((it) => {
      if (!(it.maxScrollY > 0)) return false;
      const x = it.x - it.boxW / 2, y = it.y - it.boxH / 2;
      return wx >= x + it.boxW - SCROLL_W - 8 && wx <= x + it.boxW &&
        wy >= y + TITLE_H && wy <= y + it.boxH;
    }) || null;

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
      }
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
    const setHover = (it) => {
      if (hover.it === it) return;
      hover.it = it;
      if (!it) { relSet = null; }
      else {
        relSet = new Set([it.stem]);
        for (const e of scene.edges) {
          if (e.from === it.stem) relSet.add(e.to);   // 指向
          if (e.to === it.stem) relSet.add(e.from);   // 被指向
        }
      }
      canvas.style.cursor = it ? 'pointer' : 'grab';
      schedule();
    };
    const onHoverMove = (e) => {
      if (drag) return;
      const { x: wx, y: wy } = worldPos(e);
      setHover(hitBox(wx, wy));
    };
    const onLeave = () => setHover(null);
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
    draw();
    return {
      scene, refit() { fit(); schedule(); },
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
