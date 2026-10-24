# -*- coding: utf-8 -*-
import io

p = 'D:/AGI/Q_A/AI0001/Q_A/前端网页/app/web/js/flow-draw.js'
t = io.open(p, encoding='utf-8').read()
start = t.find('  const COLORS = {')
end = t.find('  /* \u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\u2500\n   * forceGraph(canvas, graph, opts)')
assert start > 0 and end > start, (start, end)

new = r'''  /** 节点状态 -> 颜色（8 态全覆盖；未知态回落灰） */
  const COLORS = {
    zero: '#5c6670',
    processed: '#4a90d9',
    tractable: '#57c98b',
    pending: '#6ea8ff',
    untractable: '#e05d4b',
    wait: '#f2c94c',
    success: '#27ae60',
    'tra-untractable': '#f2a93b',
  };

  /** 节点状态 -> 中文（优先服务端 stateText） */
  const STATE_TEXT = {
    zero: '零态', processed: '已处理', tractable: '可执行', pending: '挂起',
    untractable: '不可执行', wait: '等待中', success: '成功', 'tra-untractable': '待前驱',
  };

  /** 每 canvas 的视图状态（缩放/平移/布局缓存） */
  const VIEWS = new WeakMap();

  /** 估算文本像素宽（12px 等宽字体，中文按 12、ASCII 按 7） */
  function textWidth(s, asciiPx) {
    let w = 0;
    for (const ch of String(s || '')) w += ch.charCodeAt(0) > 0x2e80 ? (asciiPx + 5) : asciiPx;
    return w;
  }

  /** 节点卡尺寸：宽度按映射名自适应（不截断），高度两行（名 + 状态） */
  function nodeSize(node) {
    const w = Math.max(110, Math.min(300, textWidth(node.label, 7) + 28));
    return { w, h: 40 };
  }

  /** 状态中文（服务端 stateText 优先） */
  function stateTextOf(node) {
    return node.stateText || STATE_TEXT[node.state] || node.state || '';
  }

  /** 世界坐标布局：lr=从左到右按层成列；否则上到下 */
  function layout(g, lr) {
    const pos = new Map();
    const nodeById = new Map();
    let maxW = 110;
    (g.nodes || []).forEach((n) => { nodeById.set(n.id, n); maxW = Math.max(maxW, nodeSize(n).w); });
    if (lr) {
      const padX = maxW / 2 + 20, gapX = maxW + 46, gapY = 62;
      let cursorY = 40;
      g.graphs.forEach((gr) => {
        let maxCol = 0;
        gr.layers.forEach((ids, li) => {
          maxCol = Math.max(maxCol, ids.length);
          const x = padX + li * gapX;
          ids.forEach((id, i) => pos.set(id, { x, y: cursorY + i * gapY }));
        });
        cursorY += maxCol * gapY + 30;
      });
    } else {
      const padY = 30, gapY = 58;
      let cursorY = padY;
      g.graphs.forEach((gr) => {
        gr.layers.forEach((ids, li) => {
          const y = cursorY + li * gapY;
          const n = ids.length;
          ids.forEach((id, i) => pos.set(id, { x: (i - (n - 1) / 2) * 150, y }));
        });
        cursorY += gr.layers.length * gapY + 18;
      });
    }
    let minX = Infinity, minY = Infinity, maxX = -Infinity, maxY = -Infinity;
    pos.forEach((p, id) => {
      const n = nodeById.get(id);
      const sz = nodeSize(n || { label: '' });
      minX = Math.min(minX, p.x - sz.w / 2); maxX = Math.max(maxX, p.x + sz.w / 2);
      minY = Math.min(minY, p.y - sz.h / 2); maxY = Math.max(maxY, p.y + sz.h / 2);
    });
    if (!pos.size) { minX = 0; minY = 0; maxX = 100; maxY = 60; }
    return { pos, nodeById, bbox: { minX: minX - 24, minY: minY - 30, maxX: maxX + 24, maxY: maxY + 24 } };
  }

  /** 视口 CSS 尺寸（未布局时给兜底值） */
  function viewportOf(canvas) {
    const vw = canvas.clientWidth || (canvas.parentElement && canvas.parentElement.clientWidth) || 900;
    const vh = canvas.clientHeight || 480;
    return { vw, vh };
  }

  /** 适配全图：缩放使内容完整可见并居中 */
  function fitView(canvas, view) {
    const { vw, vh } = viewportOf(canvas);
    const bw = Math.max(1, view.bbox.maxX - view.bbox.minX);
    const bh = Math.max(1, view.bbox.maxY - view.bbox.minY);
    const s = Math.min(1, (vw - 16) / bw, (vh - 16) / bh);
    view.scale = s;
    view.tx = (vw - bw * s) / 2 - view.bbox.minX * s;
    view.ty = (vh - bh * s) / 2 - view.bbox.minY * s;
  }

  /** 重绘（世界坐标 -> 视口变换） */
  function render(canvas, view) {
    const ctx = canvas.getContext('2d');
    const { vw, vh } = viewportOf(canvas);
    const dpr = Math.min(window.devicePixelRatio || 1, 2);
    const bw = Math.round(vw * dpr), bh = Math.round(vh * dpr);
    if (canvas.width !== bw) canvas.width = bw;
    if (canvas.height !== bh) canvas.height = bh;
    ctx.setTransform(1, 0, 0, 1, 0, 0);
    ctx.clearRect(0, 0, canvas.width, canvas.height);
    ctx.setTransform(dpr * view.scale, 0, 0, dpr * view.scale, dpr * view.tx, dpr * view.ty);

    const g = view.g, pos = view.pos, nodeById = view.nodeById;
    const lr = view.lr;
    const highlightId = view.highlightId;

    // 边
    ctx.strokeStyle = 'rgba(242,169,59,0.35)';
    ctx.lineWidth = 1;
    for (const e of g.edges) {
      const a = pos.get(e.from), b = pos.get(e.to);
      if (!a || !b) continue;
      const na = nodeById.get(e.from), nb = nodeById.get(e.to);
      const aw2 = na ? nodeSize(na).w / 2 : 55;
      const bw2 = nb ? nodeSize(nb).w / 2 : 55;
      ctx.beginPath();
      if (lr) {
        ctx.moveTo(a.x + aw2, a.y);
        ctx.bezierCurveTo(a.x + aw2 + 40, a.y, b.x - bw2 - 40, b.y, b.x - bw2, b.y);
      } else {
        ctx.moveTo(a.x, a.y + 20);
        ctx.bezierCurveTo(a.x, a.y + 40, b.x, b.y - 40, b.x, b.y - 20);
      }
      ctx.stroke();
      if (lr) {
        const ux = 1, uy = (b.y - a.y) / 40;
        const n = Math.sqrt(ux * ux + uy * uy) || 1;
        const tx = ux / n, ty = uy / n;
        ctx.beginPath();
        ctx.moveTo(b.x - bw2, b.y);
        ctx.lineTo(b.x - bw2 - tx * 7 - ty * 3.4, b.y - ty * 7 + tx * 3.4);
        ctx.lineTo(b.x - bw2 - tx * 7 + ty * 3.4, b.y - ty * 7 - tx * 3.4);
        ctx.closePath();
        ctx.fillStyle = 'rgba(242,169,59,0.5)';
        ctx.fill();
      }
    }

    // 节点卡：映射名（完整）+ 中文状态 + 地址；边框/文字按状态着色
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    for (const node of g.nodes) {
      const p = pos.get(node.id);
      if (!p) continue;
      const { w, h } = nodeSize(node);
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
      ctx.font = '12px Consolas, monospace';
      ctx.fillStyle = color;
      ctx.fillText(node.label, p.x, p.y - 7);
      ctx.font = '10px Consolas, monospace';
      ctx.fillStyle = 'rgba(180,190,200,0.8)';
      const addr = node.addr != null ? ` #${node.addr}` : '';
      ctx.fillText(stateTextOf(node) + addr, p.x, p.y + 9);
    }

    // 图标签
    ctx.fillStyle = '#5c6670';
    ctx.textAlign = 'left';
    g.graphs.forEach((gr, i) => {
      const firstId = gr.layers[0] && gr.layers[0][0];
      const first = firstId ? pos.get(firstId) : null;
      if (first) ctx.fillText(`图 ${i + 1}`, first.x - 60, first.y - 34);
    });
  }

  /** 绑定拖动 / 滚轮缩放 / 双击复位（每 canvas 一次） */
  function bind(canvas, view) {
    if (view.bound) return;
    view.bound = true;
    canvas.style.cursor = 'grab';
    canvas.style.touchAction = 'none';
    let drag = null;
    canvas.addEventListener('mousedown', (e) => {
      drag = { x: e.clientX, y: e.clientY, tx: view.tx, ty: view.ty };
      canvas.style.cursor = 'grabbing';
      e.preventDefault();
    });
    window.addEventListener('mousemove', (e) => {
      if (!drag) return;
      view.tx = drag.tx + (e.clientX - drag.x);
      view.ty = drag.ty + (e.clientY - drag.y);
      render(canvas, view);
    });
    window.addEventListener('mouseup', () => {
      if (!drag) return;
      drag = null;
      canvas.style.cursor = 'grab';
    });
    canvas.addEventListener('wheel', (e) => {
      e.preventDefault();
      const r = canvas.getBoundingClientRect();
      const mx = e.clientX - r.left, my = e.clientY - r.top;
      const factor = e.deltaY < 0 ? 1.12 : 1 / 1.12;
      const s2 = Math.max(0.2, Math.min(3, view.scale * factor));
      const k2 = s2 / view.scale;
      view.tx = mx - (mx - view.tx) * k2;
      view.ty = my - (my - view.ty) * k2;
      view.scale = s2;
      render(canvas, view);
    }, { passive: false });
    canvas.addEventListener('dblclick', () => {
      fitView(canvas, view);
      render(canvas, view);
    });
  }

  /**
   * 问答流图绘制（视口模式：canvas 为固定视口，内容可拖动/缩放；
   * 首次绘制自动适配全图，双击复位）。
   * @param {HTMLCanvasElement} canvas
   * @param {{nodes:Array,edges:Array,graphs:Array}} g  flow-preview 的 graph 结果
   * @param {{dir?:string, highlightId?:string, height?:string, refit?:boolean}} opts
   */
  function draw(canvas, g, opts) {
    const lr = opts && opts.dir === 'lr';
    const lay = layout(g, lr);
    let view = VIEWS.get(canvas);
    if (!view) { view = { scale: 1, tx: 0, ty: 0, bound: false, inited: false }; VIEWS.set(canvas, view); }
    view.g = g;
    view.lr = lr;
    view.pos = lay.pos;
    view.nodeById = lay.nodeById;
    view.bbox = lay.bbox;
    view.highlightId = opts && opts.highlightId;
    if (!canvas.style.width) canvas.style.width = '100%';
    if (!canvas.style.height) canvas.style.height = (opts && opts.height) || '480px';
    bind(canvas, view);
    if (!view.inited || (opts && opts.refit)) {
      fitView(canvas, view);
      view.inited = true;
    }
    render(canvas, view);
  }

'''

t = t[:start] + new + t[end:]
io.open(p, 'w', encoding='utf-8', newline='').write(t)
print('flow-draw rewritten ok')
