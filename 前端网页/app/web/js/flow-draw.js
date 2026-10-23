/**
 * 问答流图绘制（共享库）
 * 供插件面板（flow-preview/ui.js）与工作区「问答流图」标签页共用，避免重复实现。
 */
(function () {
  'use strict';

  const COLORS = {
    Tractable: '#57c98b',
    TraUntractable: '#f2a93b',
    Pending: '#6ea8ff',
    Untractable: '#e05d4b',
  };

  /**
   * @param {HTMLCanvasElement} canvas
   * @param {{nodes:Array,edges:Array,graphs:Array}} g  flow-preview 的 graph 结果
   */
  function draw(canvas, g, opts) {
    const highlightId = opts && opts.highlightId;
    const ctx = canvas.getContext('2d');
    // HiDPI：backing store = CSS 尺寸 × dpr，绘制在 CSS 像素空间进行（见 forceGraph）
    const dpr = Math.min(window.devicePixelRatio || 1, 2);
    const aw = canvas.width, ah = canvas.height;
    const cw = canvas.clientWidth;
    let k = 1;
    if (cw) {
      const bw = Math.round(cw * dpr), bh = Math.round(cw * dpr * ah / aw);
      if (canvas.width !== bw) { canvas.width = bw; canvas.height = bh; }
      k = dpr;
    }
    const W = canvas.width / k;
    ctx.setTransform(k, 0, 0, k, 0, 0);
    ctx.clearRect(0, 0, W, canvas.height / k);

    /* dir='lr'：从左向右单向流（层=列）；默认上向下分层 */
    const lr = opts && opts.dir === 'lr';
    const pos = new Map();
    if (lr) {
      const padX = 90, gapX = 170, gapY = 58;
      let cursorY = 40;
      g.graphs.forEach((gr) => {
        let maxCol = 0;
        gr.layers.forEach((ids, li) => {
          maxCol = Math.max(maxCol, ids.length);
          const x = padX + li * gapX;
          ids.forEach((id, i) => pos.set(id, { x, y: cursorY + i * gapY }));
        });
        cursorY += maxCol * gapY + 30; // 多图时按最长列换行
      });
    } else {
      const padY = 30, gapY = 58;
      let cursorY = padY;
      g.graphs.forEach((gr) => {
        gr.layers.forEach((ids, li) => {
          const y = cursorY + li * gapY;
          const n = ids.length;
          ids.forEach((id, i) => pos.set(id, { x: W / 2 + (i - (n - 1) / 2) * 150, y }));
        });
        cursorY += gr.layers.length * gapY + 18;
      });
    }

    ctx.strokeStyle = 'rgba(242,169,59,0.35)';
    ctx.lineWidth = 1;
    for (const e of g.edges) {
      const a = pos.get(e.from), b = pos.get(e.to);
      if (!a || !b) continue;
      ctx.beginPath();
      if (lr) { // 左→右水平贝塞尔
        ctx.moveTo(a.x + 62, a.y);
        ctx.bezierCurveTo(a.x + 104, a.y, b.x - 104, b.y, b.x - 62, b.y);
      } else {
        ctx.moveTo(a.x, a.y + 14);
        ctx.bezierCurveTo(a.x, a.y + 34, b.x, b.y - 34, b.x, b.y - 14);
      }
      ctx.stroke();
      if (lr) { // 单向流箭头：终点处小三角指示方向
        const ux = 1, uy = (b.y - a.y) / 40; // 终点近似切向（水平为主）
        const n = Math.sqrt(ux * ux + uy * uy) || 1;
        const tx = ux / n, ty = uy / n;
        ctx.beginPath();
        ctx.moveTo(b.x - 62, b.y);
        ctx.lineTo(b.x - 62 - tx * 7 - ty * 3.4, b.y - ty * 7 + tx * 3.4);
        ctx.lineTo(b.x - 62 - tx * 7 + ty * 3.4, b.y - ty * 7 - tx * 3.4);
        ctx.closePath();
        ctx.fillStyle = 'rgba(242,169,59,0.5)';
        ctx.fill();
      }
    }

    ctx.font = '12px Consolas, monospace';
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    for (const node of g.nodes) {
      const p = pos.get(node.id);
      if (!p) continue;
      const w = 124, h = 28;
      const color = COLORS[node.state] || '#5c6670';
      const on = highlightId && node.id === highlightId;
      ctx.fillStyle = on ? 'rgba(242,169,59,0.18)' : 'rgba(16,20,26,0.95)';
      ctx.strokeStyle = on ? '#ffc76b' : color;
      ctx.lineWidth = on ? 2.5 : 1.5;
      if (on) { ctx.shadowColor = 'rgba(242,169,59,0.8)'; ctx.shadowBlur = 10; }
      else { ctx.shadowBlur = 0; }
      ctx.beginPath();
      if (ctx.roundRect) ctx.roundRect(p.x - w / 2, p.y - h / 2, w, h, 7);
      else ctx.rect(p.x - w / 2, p.y - h / 2, w, h);
      ctx.fill(); ctx.stroke();
      ctx.shadowBlur = 0;
      ctx.fillStyle = color;
      ctx.fillText(node.label.length > 14 ? node.label.slice(0, 13) + '…' : node.label, p.x, p.y);
    }

    ctx.fillStyle = '#5c6670';
    ctx.textAlign = 'left';
    g.graphs.forEach((gr, i) => {
      const firstId = gr.layers[0] && gr.layers[0][0];
      const first = firstId ? pos.get(firstId) : null;
      if (first) ctx.fillText(`图 ${i + 1}`, 10, first.y - 18);
    });
  }

  /* ────────────────────────────────────────────
   * forceGraph(canvas, graph, opts)
   * 通用力导向知识图谱：节点按引用边弹性排布（斥力 + 弹簧 + 向心引力）。
   *   graph = { nodes:[{id,label,kind,entry?}], edges:[{from,to}] }
   *   opts  = { onSelect(node) }  —— 点击节点回调（node 含 entry）
   * 与 draw() 不同：无分层布局、无状态语义，服务于知识库「图谱」模式。
   * ──────────────────────────────────────────── */

  const KIND_COLORS = {
    unit: '#f2a93b',   // 未标注 KRS 单元 —— 琥珀
    known: '#57c98b',  // 已标注单元 —— 绿
    note: '#6ea8ff',   // Obsidian 笔记 —— 蓝
    script: '#ffc76b', // 解决方案脚本 —— 浅琥珀
    file: '#9aa3ad',   // 普通文件 —— 灰
    ghost: '#4a525a',  // 跨库/外部引用 —— 深灰
  };
  const kindColor = (k) => KIND_COLORS[k] || KIND_COLORS.unit;

  function forceGraph(canvas, g, opts) {
    const ctx = canvas.getContext('2d');
    /* HiDPI 适配：backing store = CSS 尺寸 × devicePixelRatio。
     * 世界坐标始终用 CSS 像素；绘制时变换矩阵带 dpr 系数——
     * 不这样做的话，980px 缓冲被 CSS 拉伸到实际窗宽会产生全图模糊。 */
    const dpr = Math.min(window.devicePixelRatio || 1, 2);
    const fit = () => {
      const cw = canvas.clientWidth || 980;
      const bw = Math.round(cw * dpr);
      const bh = Math.round(cw * (560 / 980) * dpr);
      if (canvas.width !== bw || canvas.height !== bh) { canvas.width = bw; canvas.height = bh; }
    };
    fit();
    const W = canvas.width / dpr, H = canvas.height / dpr;

    const nodes = g.nodes.map((n) => ({
      id: String(n.id), label: String(n.label || n.id), kind: n.kind || 'unit',
      entry: n.entry, x: 0, y: 0, vx: 0, vy: 0, deg: 0,
    }));
    const idx = new Map(nodes.map((n, i) => [n.id, i]));
    const edges = (g.edges || [])
      .filter((e) => idx.has(String(e.from)) && idx.has(String(e.to)))
      .map((e) => ({ a: idx.get(String(e.from)), b: idx.get(String(e.to)) }));
    edges.forEach((e) => { nodes[e.a].deg++; nodes[e.b].deg++; });

    const nodeRadius = (n) => 3.6 + Math.min(n.deg, 7) * 0.7;

    // 初始环布 + 随机抖动，加速收敛
    const N = nodes.length;
    const R0 = Math.min(W, H) / 2 - 50;
    nodes.forEach((n, i) => {
      const a = (i / Math.max(N, 1)) * Math.PI * 2;
      const r = R0 * (0.6 + Math.random() * 0.4);
      n.x = W / 2 + Math.cos(a) * r;
      n.y = H / 2 + Math.sin(a) * r;
    });

    /* 力学模拟：斥力 O(n²)（小图可接受）+ 边弹簧 + 向心引力 + 防重叠硬约束。
     * 收敛为单步 tickOnce——拖动节点时持续调用，邻居会被弹簧拉动跟随。
     * soft=true（拖拽/回稳期）：力度系数 0.22 + 强阻尼，邻居缓缓跟随而非弹飞。 */
    const REP = 4200, SPR = 0.02, REST = 95, GRAV = 0.012, DAMP = 0.82;
    const PAD = 9; // 节点最小间距
    let pin = null; // 被拖住的节点：参与推挤他人，但自身不积分

    /** 防重叠：把过近的节点对沿连线推开到 半径和+PAD */
    function resolveOverlap() {
      for (let i = 0; i < N; i++) {
        const a = nodes[i];
        for (let j = i + 1; j < N; j++) {
          const b = nodes[j];
          const need = nodeRadius(a) + nodeRadius(b) + PAD;
          let dx = b.x - a.x, dy = b.y - a.y;
          let d = Math.sqrt(dx * dx + dy * dy);
          if (d >= need) continue;
          if (d < 0.01) { dx = Math.random() - 0.5; dy = Math.random() - 0.5; d = Math.sqrt(dx * dx + dy * dy) || 1; }
          const ux = dx / d, uy = dy / d, push = need - d;
          if (a === pin) { b.x += ux * push; b.y += uy * push; }
          else if (b === pin) { a.x -= ux * push; a.y -= uy * push; }
          else {
            const h = push / 2;
            a.x -= ux * h; a.y -= uy * h;
            b.x += ux * h; b.y += uy * h;
          }
        }
      }
    }

    function tickOnce(soft) {
      const k = soft ? 0.22 : 1;
      const damp = soft ? 0.55 : DAMP;
      for (let i = 0; i < N; i++) {
        const a = nodes[i];
        for (let j = i + 1; j < N; j++) {
          const b = nodes[j];
          let dx = a.x - b.x, dy = a.y - b.y;
          let d2 = dx * dx + dy * dy;
          if (d2 < 16) { dx += (Math.random() - 0.5); dy += (Math.random() - 0.5); d2 = dx * dx + dy * dy || 16; }
          const d = Math.sqrt(d2);
          const f = (REP * k / d2) / d;
          if (a !== pin) { a.vx += dx * f; a.vy += dy * f; }
          if (b !== pin) { b.vx -= dx * f; b.vy -= dy * f; }
        }
      }
      for (const e of edges) {
        const a = nodes[e.a], b = nodes[e.b];
        const dx = b.x - a.x, dy = b.y - a.y;
        const d = Math.sqrt(dx * dx + dy * dy) || 1;
        const f = (d - REST) * SPR * k;
        if (a !== pin) { a.vx += (dx / d) * f; a.vy += (dy / d) * f; }
        if (b !== pin) { b.vx -= (dx / d) * f; b.vy -= (dy / d) * f; }
      }
      for (const n of nodes) {
        if (n === pin) { n.vx = 0; n.vy = 0; continue; }
        n.vx += (W / 2 - n.x) * GRAV * k;
        n.vy += (H / 2 - n.y) * GRAV * k;
        n.x += n.vx; n.y += n.vy;
        n.vx *= damp; n.vy *= damp;
        // 收敛在画布内，防飞出
        n.x = Math.max(20, Math.min(W - 20, n.x));
        n.y = Math.max(20, Math.min(H - 20, n.y));
      }
      resolveOverlap();
    }
    for (let t = 0; t < 280; t++) tickOnce(false); // 初始静态布局（全力度 + 无重叠）

    /* ── 视图变换与交互 ──
     * view: 世界坐标 → 屏幕坐标（screen = world * s + t）。
     * 节点布局保存在世界坐标；缩放/平移只动 view，拖动节点改 world 坐标。
     */
    const view = { s: 1, tx: 0, ty: 0 };
    const toWorld = (sx, sy) => ({ x: (sx - view.tx) / view.s, y: (sy - view.ty) / view.s });

    let hover = null;

    const drawAll = () => {
      fit(); // 窗宽变化时重配 backing store（清空会被本帧重绘覆盖）
      ctx.setTransform(1, 0, 0, 1, 0, 0);
      ctx.clearRect(0, 0, canvas.width, canvas.height);
      ctx.setTransform(view.s * dpr, 0, 0, view.s * dpr, view.tx * dpr, view.ty * dpr);

      // 有向边：源 → 被引用目标，终点带箭头（ghost 为目标时表示指向其他知识库）
      for (const e of edges) {
        const a = nodes[e.a], b = nodes[e.b];
        const hot = hover && (a === hover || b === hover);
        const dx = b.x - a.x, dy = b.y - a.y;
        const d = Math.sqrt(dx * dx + dy * dy) || 1;
        const ux = dx / d, uy = dy / d;
        const ex = b.x - ux * (nodeRadius(b) + 2); // 终点收在目标节点外缘
        const ey = b.y - uy * (nodeRadius(b) + 2);
        ctx.beginPath();
        ctx.moveTo(a.x + ux * nodeRadius(a), a.y + uy * nodeRadius(a));
        ctx.lineTo(ex, ey);
        ctx.strokeStyle = hot ? 'rgba(255,215,140,.65)' : 'rgba(242,169,59,.22)';
        ctx.lineWidth = (hot ? 1.4 : 1) / Math.sqrt(view.s);
        ctx.stroke();
        // 箭头
        const ah = 6 / Math.sqrt(view.s);
        ctx.beginPath();
        ctx.moveTo(ex, ey);
        ctx.lineTo(ex - ux * ah - uy * ah * 0.45, ey - uy * ah + ux * ah * 0.45);
        ctx.lineTo(ex - ux * ah + uy * ah * 0.45, ey - uy * ah - ux * ah * 0.45);
        ctx.closePath();
        ctx.fillStyle = hot ? 'rgba(255,215,140,.8)' : 'rgba(242,169,59,.4)';
        ctx.fill();
      }

      const showLabel = (n) => (N <= 130 || n.deg >= 4 || n === hover) && view.s > 0.35;
      const labels = [];
      for (const n of nodes) {
        const r = nodeRadius(n);
        ctx.beginPath();
        ctx.arc(n.x, n.y, n === hover ? r + 1.6 : r, 0, Math.PI * 2);
        ctx.globalAlpha = n === hover ? 1 : n.kind === 'ghost' ? 0.55 : 0.88;
        ctx.fillStyle = kindColor(n.kind);
        ctx.fill();
        if (n.kind === 'ghost') { // 跨库目标：虚线圈区分"非本库实体"
          ctx.setLineDash([3, 3]);
          ctx.strokeStyle = 'rgba(154,163,173,.6)';
          ctx.lineWidth = 1 / view.s;
          ctx.stroke();
          ctx.setLineDash([]);
        }
        if (n === hover) {
          ctx.globalAlpha = 1;
          ctx.strokeStyle = '#ffd78c'; ctx.lineWidth = 1.4 / view.s;
          ctx.stroke();
        }
        ctx.globalAlpha = 1;
        if (showLabel(n)) labels.push(n);
      }

      /* 标签在屏幕空间绘制（变换 = dpr，不随 view.s 缩放）：
       * 恒定 CSS 像素字号 → 任何缩放级别下字形都由字体引擎按原尺寸
       * 栅格化，而不是把小号位图插值放大——这是缩放时字体模糊的根源。 */
      ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
      ctx.textBaseline = 'middle';
      for (const n of labels) {
        const sx = n.x * view.s + view.tx, sy = n.y * view.s + view.ty;
        const off = nodeRadius(n) * view.s + 4;
        ctx.font = n === hover ? '600 11px "JetBrains Mono",monospace' : '10px "JetBrains Mono",monospace';
        ctx.fillStyle = n === hover ? '#ffd78c' : n.kind === 'ghost' ? 'rgba(154,163,173,.55)' : 'rgba(154,163,173,.75)';
        const s = n.label.length > 14 ? n.label.slice(0, 13) + '…' : n.label;
        ctx.fillText(s, sx + off, sy);
      }
      ctx.textBaseline = 'alphabetic';
      ctx.setTransform(1, 0, 0, 1, 0, 0);
    };

    /** 命中检测：阈值随缩放换算（保持屏幕上 ~14px 的拾取半径） */
    const nearest = (wx, wy) => {
      const lim = Math.max(14 / view.s, 6);
      let best = null, bd = lim * lim;
      for (const n of nodes) {
        const d2 = (n.x - wx) ** 2 + (n.y - wy) ** 2;
        if (d2 < bd) { bd = d2; best = n; }
      }
      return best;
    };
    /** 事件坐标 → CSS 像素（view 变换的输入空间；buffer 已按 dpr 放大，不再换算） */
    const pos = (ev) => {
      const r = canvas.getBoundingClientRect();
      return { x: ev.clientX - r.left, y: ev.clientY - r.top };
    };

    // 拖拽状态：{type:'node',node} 拖节点 | {type:'pan',lx,ly} 平移视图 | null
    let drag = null;
    let moved = false; // 区分"点击"与"拖拽"，拖拽抬起不触发 onSelect

    /* 实时模拟：拖节点期间每帧 tick，邻居被弹簧拉动跟随；
     * 松手后再收敛 ~35 帧让布局重新稳定。 */
    let raf = null, settle = 0;
    const loop = () => {
      tickOnce(true); // 拖拽/回稳全程软力度
      drawAll();
      if ((drag && drag.type === 'node') || settle-- > 0) raf = requestAnimationFrame(loop);
      else raf = null;
    };
    const kick = (frames) => {
      settle = Math.max(settle, frames);
      if (!raf) raf = requestAnimationFrame(loop);
    };

    canvas.onmousedown = (ev) => {
      const p = pos(ev);
      const w = toWorld(p.x, p.y);
      const n = nearest(w.x, w.y);
      drag = n ? { type: 'node', node: n } : { type: 'pan', lx: p.x, ly: p.y };
      moved = false;
      if (drag.type === 'node') {
        pin = n; // 钉住：参与力学但不积分自身
        hover = n;
        kick(0);
        canvas.style.cursor = 'grabbing';
      }
    };
    canvas.onmousemove = (ev) => {
      const p = pos(ev);
      const w = toWorld(p.x, p.y);
      if (drag) {
        moved = true;
        if (drag.type === 'node') {
          drag.node.x = w.x; drag.node.y = w.y; // tick 循环里邻居自动跟随
        } else {
          view.tx += p.x - drag.lx; view.ty += p.y - drag.ly;
          drag.lx = p.x; drag.ly = p.y;
          drawAll();
        }
        return;
      }
      const n = nearest(w.x, w.y);
      if (n !== hover) { hover = n; drawAll(); }
      canvas.style.cursor = n ? 'pointer' : 'grab';
    };
    const endDrag = () => {
      if (drag && drag.type === 'node') { pin = null; kick(50); }
      drag = null;
      canvas.style.cursor = 'default';
    };
    canvas.onmouseup = endDrag;
    canvas.onmouseleave = () => { endDrag(); hover = null; drawAll(); };

    // 点击（未拖动）→ 选中节点
    canvas.onclick = (ev) => {
      if (moved) return;
      const p = pos(ev);
      const w = toWorld(p.x, p.y);
      const n = nearest(w.x, w.y);
      if (n && opts && typeof opts.onSelect === 'function') opts.onSelect(n);
    };

    // 滚轮缩放（以光标为不动点）；双击空白复位视图
    canvas.onwheel = (ev) => {
      ev.preventDefault();
      const p = pos(ev);
      const w = toWorld(p.x, p.y);
      const f = ev.deltaY < 0 ? 1.15 : 1 / 1.15;
      view.s = Math.min(5, Math.max(0.25, view.s * f));
      view.tx = p.x - w.x * view.s;
      view.ty = p.y - w.y * view.s;
      drawAll();
    };
    canvas.ondblclick = (ev) => {
      const p = pos(ev);
      const w = toWorld(p.x, p.y);
      if (nearest(w.x, w.y)) return; // 双击节点不复位
      view.s = 1; view.tx = 0; view.ty = 0;
      drawAll();
    };

    drawAll();
  }

  window.FlowDraw = { draw, forceGraph };
})();
