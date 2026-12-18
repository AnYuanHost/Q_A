/**
 * 问答流图绘制（共享库）
 * 供插件面板（flow-preview/ui.js）与工作区「问答流图」标签页共用，避免重复实现。
 * 强制口径（问答流图渲染，未获明确覆盖前不得违反）：
 *   1) 只表现"经匹配启发性节点达成的替换关系"；
 *   2) 禁止表现任务投递（含任务键 fallback）与分支候选集；
 *   3) 替换关系一律上层 → 下层（父在上、子在下），不得出现平级或反向。
 */
(function () {
  'use strict';

  /* ==========================================================================
   * 状态 -> 视觉规格（**单一事实源**）
   *
   * 设计依据（内核语义，非视觉偏好）：
   *   TraUntractable(0x7) —— PollingDriven_Zero_Base.cpp:972，节点展开时置位，
   *                          前置序已填充，只等前驱跑完。**引擎自动推进，无人需行动**。
   *   Untractable(0x4)    —— 随 inspire 位(0x100)出现，**需要外部投递启发**才能展开。
   *
   * 二者在 QuestionNode_Base.cpp:1401 同属挂起链(QFM_UntractableF..E)，
   * 排队语义同类，但**行动主体不同** —— 前端据此区分：
   *   颜色 = 类别（蓝=需行动 / 橙=纯等待），星标+文字 = 是否需要人介入。
   *
   * 每行字段（相互独立，改一个不影响其它）：
   *   color  描边/主色        fill  是否铺状态色底      fillA  铺底透明度
   *   stroke 描边宽度         badge 角标文案（★开头＝画星标）
   *
   * 两态按 5 个通道同时区分，任一通道单独看都能分辨：
   *   色相（蓝 vs 橙）、描边粗细（3.0 vs 2.0）、星标、文字、铺底色。
   * ========================================================================== */
  const STATE_STYLE = {
    zero:               { color: '#5c6670', fill: false, fillA: 0,    stroke: 1.5, badge: '' },
    processed:          { color: '#4a90d9', fill: false, fillA: 0,    stroke: 1.5, badge: '' },
    tractable:          { color: '#57c98b', fill: false, fillA: 0,    stroke: 1.5, badge: '' },
    success:            { color: '#27ae60', fill: false, fillA: 0,    stroke: 1.5, badge: '' },
    done:               { color: '#3d6e57', fill: false, fillA: 0,    stroke: 1.5, badge: '' },
    idle:               { color: '#8a939c', fill: false, fillA: 0,    stroke: 1.5, badge: '' },
    // 挂起：等待被展开的入口节点
    pending:            { color: '#2b63d9', fill: true,  fillA: 0.50, stroke: 2.5, badge: '待展开' },
    // ★ 需启发：蓝色 + 全图最粗实线 + 星标，最醒目
    untractable:        { color: '#2f8fff', fill: true,  fillA: 0.55, stroke: 3.0, badge: '★需启发' },
    // 待前驱：橙色 + 较细实线 + 无星标（用户选定：不用虚线区分）
    'tra-untractable':  { color: '#e8890c', fill: true,  fillA: 0.50, stroke: 2.0, badge: '待前驱' },
    wait:               { color: '#f2c94c', fill: false, fillA: 0,    stroke: 2.0, badge: '等待中' },
  };

  /** 卡片空底色 */
  const CARD_BG = 'rgba(16,20,26,0.95)';
  /** 选中高亮 */
  const HL_FILL = 'rgba(242,169,59,0.18)';
  const HL_STROKE = '#ffc76b';

  /** 取状态规格（未知态回落 zero，避免散落 if 链） */
  function styleOf(sk) {
    return STATE_STYLE[sk] || STATE_STYLE.zero;
  }

  /** 调色板：供其它模块/图例取色（不再各自维护第二份表） */
  const COLORS = (() => {
    const m = {};
    for (const k of Object.keys(STATE_STYLE)) m[k] = STATE_STYLE[k].color;
    m.inspire = '#b47aff';
    return m;
  })();

  /** 节点状态 -> 中文（优先服务端 stateText） */
  const STATE_TEXT = {
    zero: '零态', processed: '已处理', tractable: '可执行', pending: '挂起',
    untractable: '不可执行', wait: '等待中', success: '成功', 'tra-untractable': '待前驱',
    done: '已完成', idle: '未投递',
  };

  /** #rrggbb -> rgba 字符串（挂起家族卡片做蓝色系底色填充） */
  function hexA(hex, a) {
    const m = /^#([0-9a-fA-F]{6})$/.exec(hex || '');
    if (!m) return 'rgba(90,110,140,' + a + ')';
    const v = parseInt(m[1], 16);
    return 'rgba(' + (v >> 16 & 255) + ',' + (v >> 8 & 255) + ',' + (v & 255) + ',' + a + ')';
  }

  /** 每 canvas 的视图状态（缩放/平移/布局缓存） */
  const VIEWS = new WeakMap();

  /** 估算文本像素宽（12px 等宽字体，中文按 12、ASCII 按 7） */
  function textWidth(s, asciiPx) {
    let w = 0;
    for (const ch of String(s || '')) w += ch.charCodeAt(0) > 0x2e80 ? (asciiPx + 5) : asciiPx;
    return w;
  }

  /** 轮询机状态 -> 颜色（PDManager 在册机四态） */
  const PD_COLORS = {
    free: '#5c6670', wait: '#f2c94c', active: '#57c98b', processed: '#4a90d9',
  };

  /** 节点右侧「概述」按钮几何规格（世界坐标） */
  const OV_BTN_W = 32;
  const OV_BTN_H = 18;
  const OV_BTN_PAD_R = 6;

  /** 节点卡尺寸：宽度按映射名自适应（不截断）并预留右侧「概述」按钮槽位；
   *  高两行（名 + 状态），已分配轮询机的节点加一行机况（三行卡） */
  function nodeSize(node) {
    if (!node) return { w: 148, h: 40 };
    const lblW = textWidth(node.label, 7) + 66;
    const subW = node.stateText ? (textWidth(node.stateText, 6.2) + 48) : 0;
    const w = Math.max(148, Math.min(346, Math.max(lblW, subW)));
    return { w, h: node.machine ? 56 : 40 };
  }

  /** 状态名归一：.lan 声明态为大写（Pending/Untractable/TraUntractable），
   *  运行时快照为小写（pending/untractable/tra-untractable）——统一成小写键。 */
  function stateKey(s) {
    const t = String(s || '').toLowerCase();
    return t === 'trauntractable' ? 'tra-untractable' : t;
  }

  /** 状态中文（服务端 stateText 优先） */
  function stateTextOf(node) {
    return node.stateText || STATE_TEXT[stateKey(node.state)] || node.state || '';
  }

  /** 星标角标：画在卡片左上角。作为**独立于颜色的通道**，
   *  让小图/密集图/色觉差异下也能一眼认出「需启发」的节点。 */
  function drawBadge(ctx, cx, cy) {
    ctx.save();
    ctx.translate(cx, cy);
    ctx.beginPath();
    // 五角星：外半径 5.5、内半径 2.4，从正上方起笔
    for (let i = 0; i < 10; i++) {
      const r = (i % 2 === 0) ? 5.5 : 2.4;
      const a = -Math.PI / 2 + i * Math.PI / 5;
      const x = Math.cos(a) * r, y = Math.sin(a) * r;
      if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
    }
    ctx.closePath();
    ctx.fillStyle = '#ffd166';   // 暖黄：与蓝/橙主色都拉开，且在深底上高亮
    ctx.fill();
    ctx.restore();
  }

  /** 导出状态规格，供图例/其它视图复用（避免第二份配色表漂移） */
  function stateStyleSnapshot() {
    const out = {};
    for (const k of Object.keys(STATE_STYLE)) out[k] = Object.assign({}, STATE_STYLE[k]);
    return out;
  }

  /** 世界坐标布局：dir='lr' 从左到右按层成列；'tb' 链模式纵向主轴
   * （链向下展开、派生链向右展开）；否则通用上到下 */
  function layout(g, dir) {
    const lr = dir === 'lr', tb = dir === 'tb';
    const pos = new Map();
    const nodeById = new Map();
    let maxW = 110;
    (g.nodes || []).forEach((n) => { nodeById.set(n.id, n); maxW = Math.max(maxW, nodeSize(n).w); });
    if (lr) {
      const padX = maxW / 2 + 20, gapX = maxW + 46, gapY = 84;
      // 派生缩进：graphs[i].parent 为启发它的父链下标，每深一层右移
      // 半列——子链起始节点恒在父链起始节点右侧，且子链首节点左缘
      // 保持在父首节点中轴之右，让派生折线的水平段恒向右。
      const indent = maxW / 2 + 24;
      const depthOf = g.graphs.map((gr, i) => {
        let d = 0, p = gr.parent;
        const seen = new Set([i]);
        while (p != null && p >= 0 && p < g.graphs.length && !seen.has(p)) {
          d++; seen.add(p); p = g.graphs[p].parent;
        }
        return d;
      });
      // 锚点列定位：gr.anchor 为启发它的父链占位节点 id——
      // 子带从该占位所在列正下方展开（派生=在占位处向下展开），
      // 无锚信息时回退按派生深度右缩进。
      const anchorCol = (gr) => {
        if (gr.anchor == null || gr.parent == null) return -1;
        const pg = g.graphs[gr.parent];
        if (!pg || !pg.layers) return -1;
        for (let li = 0; li < pg.layers.length; li++) {
          if (pg.layers[li].indexOf(gr.anchor) >= 0) return li;
        }
        return -1;
      };
      const x0Of = new Array(g.graphs.length).fill(null);
      let cursorY = 40;
      g.graphs.forEach((gr, gi) => {
        let maxCol = 0;
        const col = anchorCol(gr);
        const x0 = (col >= 0 && x0Of[gr.parent] != null)
          ? x0Of[gr.parent] + col * gapX
          : padX + depthOf[gi] * indent;
        x0Of[gi] = x0;
        gr.layers.forEach((ids, li) => {
          maxCol = Math.max(maxCol, ids.length);
          const x = x0 + li * gapX;
          ids.forEach((id, i) => pos.set(id, { x, y: cursorY + i * gapY }));
        });
        cursorY += maxCol * gapY + 30;
      });
    } else if (tb) {
      // 链模式·纵向主轴：层=行（链向下展开），层内节点横排；
      // 各链带按追加顺序向右排（派生=向右衍生新链带）。
      const padY = 40, gapY = 84, gapX = 46;
      const indent = 48; // 无锚信息时按派生深度的纵向错位
      const depthOf = g.graphs.map((gr, i) => {
        let d = 0, p = gr.parent;
        const seen = new Set([i]);
        while (p != null && p >= 0 && p < g.graphs.length && !seen.has(p)) {
          d++; seen.add(p); p = g.graphs[p].parent;
        }
        return d;
      });
      // 锚点行定位：gr.anchor 为启发它的父链占位节点 id——
      // 子带从该占位所在行向右展开（子链头与占位同行）。
      const anchorRow = (gr) => {
        if (gr.anchor == null || gr.parent == null) return -1;
        const pg = g.graphs[gr.parent];
        if (!pg || !pg.layers) return -1;
        for (let li = 0; li < pg.layers.length; li++) {
          if (pg.layers[li].indexOf(gr.anchor) >= 0) return li;
        }
        return -1;
      };
      const y0Of = new Array(g.graphs.length).fill(null);
      if (g.stackRootChildren && g.graphs.length > 0 && g.graphs[0].layers) {
        // 解决方案群多问题测试模式：graphs[0] 为左侧「群测试总控链」（逐行抛出各个案例问题），
        // 每个被抛出的问题向右展开其匹配的被测父/分支方案链与 *_DbgReplace 替换桩子链；
        // 不同问题的派生子树在右侧同一组列带内按纵向依次堆叠，互不重叠且避免横向无限阶梯漂移。
        const rootGr = g.graphs[0];
        let rootBandW = 140;
        rootGr.layers.forEach((ids) => {
          let lw = 0;
          ids.forEach((id, idx) => {
            if (!nodeById.has(id)) return;
            lw += nodeSize(nodeById.get(id)).w + (idx > 0 ? gapX : 0);
          });
          rootBandW = Math.max(rootBandW, lw);
        });

        const kidsByParent = new Map();
        for (let gi = 1; gi < g.graphs.length; gi++) {
          const p = g.graphs[gi].parent;
          const pk = (p != null && p >= 0) ? p : -1;
          if (!kidsByParent.has(pk)) kidsByParent.set(pk, []);
          kidsByParent.get(pk).push(gi);
        }
        const collectSubtree = (startGi, visited) => {
          if (visited.has(startGi)) return [];
          visited.add(startGi);
          const arr = [startGi];
          (kidsByParent.get(startGi) || []).forEach((chGi) => {
            arr.push(...collectSubtree(chGi, visited));
          });
          return arr;
        };

        const placedGraphs = new Set([0]);
        let curY = padY;
        const rootX = 40;
        const subStartX = rootX + rootBandW + 56;

        rootGr.layers.forEach((ids) => {
          let rowW = 0;
          ids.forEach((id, idx) => {
            if (!nodeById.has(id)) return;
            rowW += nodeSize(nodeById.get(id)).w + (idx > 0 ? gapX : 0);
          });
          let x = rootX + Math.max(0, (rootBandW - rowW) / 2);
          ids.forEach((id) => {
            if (!nodeById.has(id)) return;
            const w = nodeSize(nodeById.get(id)).w;
            x += w / 2;
            pos.set(id, { x, y: curY });
            x += w / 2 + gapX;
          });

          const subGis = [];
          const rootKids = kidsByParent.get(0) || [];
          ids.forEach((anchorId) => {
            rootKids.forEach((kGi) => {
              if (!placedGraphs.has(kGi) && g.graphs[kGi].anchor === anchorId) {
                subGis.push(...collectSubtree(kGi, placedGraphs));
              }
            });
          });

          if (subGis.length > 0) {
            let subCursorX = subStartX;
            let subMaxY = curY;
            subGis.forEach((sGi) => {
              const sGr = g.graphs[sGi];
              let sy0 = curY;
              if (sGr.parent != null && sGr.parent !== 0 && y0Of[sGr.parent] != null) {
                const rIdx = anchorRow(sGr);
                sy0 = rIdx >= 0 ? (y0Of[sGr.parent] + rIdx * gapY) : (y0Of[sGr.parent] + indent);
              }
              y0Of[sGi] = sy0;
              let sBandW = 0;
              (sGr.layers || []).forEach((sIds, sLi) => {
                const sy = sy0 + sLi * gapY;
                subMaxY = Math.max(subMaxY, sy);
                let sx = subCursorX;
                sIds.forEach((sId) => {
                  if (!nodeById.has(sId)) return;
                  const sw = nodeSize(nodeById.get(sId)).w;
                  sx += sw / 2;
                  pos.set(sId, { x: sx, y: sy });
                  sx += sw / 2 + gapX;
                });
                sBandW = Math.max(sBandW, sx - gapX - subCursorX);
              });
              subCursorX += Math.max(sBandW, 110) + 44;
            });
            curY = Math.max(curY + gapY, subMaxY + gapY + 34);
          } else {
            curY += gapY;
          }
        });

        // 兜底放置任何未锚定到总控链的独立子图
        let orphanX = subStartX;
        for (let gi = 1; gi < g.graphs.length; gi++) {
          if (placedGraphs.has(gi)) continue;
          const gr = g.graphs[gi];
          y0Of[gi] = curY;
          let bandW = 0;
          (gr.layers || []).forEach((ids, li) => {
            const y = curY + li * gapY;
            let x = orphanX;
            ids.forEach((id) => {
              if (!nodeById.has(id)) return;
              const w = nodeSize(nodeById.get(id)).w;
              x += w / 2;
              pos.set(id, { x, y });
              x += w / 2 + gapX;
            });
            bandW = Math.max(bandW, x - gapX - orphanX);
          });
          orphanX += Math.max(bandW, 110) + 40;
        }
      } else {
        let cursorX = 40;
        g.graphs.forEach((gr, gi) => {
          const row = anchorRow(gr);
          const y0 = (row >= 0 && y0Of[gr.parent] != null)
            ? y0Of[gr.parent] + row * gapY
            : padY + depthOf[gi] * indent;
          y0Of[gi] = y0;
          let bandW = 0;
          gr.layers.forEach((ids, li) => {
            const y = y0 + li * gapY;
            // 并行层横排：左对齐，卡宽自适应累计、相邻卡留 gapX 缝。
            let x = cursorX;
            ids.forEach((id) => {
              if (!nodeById.has(id)) return;       // 缺失节点不参与布局
              const w = nodeSize(nodeById.get(id)).w;
              x += w / 2;
              pos.set(id, { x, y });
              x += w / 2 + gapX;
            });
            bandW = Math.max(bandW, x - gapX - cursorX);
          });
          cursorX += Math.max(bandW, 110) + 40;
        });
      }
    } else {
      const padY = 30, gapY = 58, gapX = 40;
      let cursorY = padY;
      g.graphs.forEach((gr) => {
        gr.layers.forEach((ids, li) => {
          const y = cursorY + li * gapY;
          const n = ids.length;
          // 并行层横排：按各节点卡实际宽度居中铺开（原固定 150px
          // 中心距在长标签下重叠），相邻卡间留 gapX 缝隙。
          const ws = ids.map((id) => (nodeById.has(id) ? nodeSize(nodeById.get(id)).w : 0));
          const total = ws.reduce((s, w) => s + w, 0) + gapX * (n - 1);
          let x = -total / 2;
          ids.forEach((id, i) => {
            x += ws[i] / 2;
            pos.set(id, { x, y });
            x += ws[i] / 2 + gapX;
          });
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

  /** 适配全图：缩放使内容完整可见并居中（可选传入预估全周期 fitBbox，或在单步初始左偏预留右侧派生空间） */
  function fitView(canvas, view, opts) {
    const { vw, vh } = viewportOf(canvas);
    const box = (opts && opts.fitBbox) || view.bbox;
    const bw = Math.max(1, box.maxX - box.minX);
    const bh = Math.max(1, box.maxY - box.minY);
    const s = Math.min(1, (vw - 16) / bw, (vh - 16) / bh);
    view.scale = s;
    const reserveRight = !!(opts && opts.reserveRightForSpawn) && !(opts && opts.fitBbox) &&
      view.tb && view.g && Array.isArray(view.g.graphs) && view.g.graphs.length <= 1 &&
      (bw * s < vw - 120);
    if (reserveRight) {
      const leftMargin = Math.max(28, Math.min((vw - bw * s) * 0.16, 110));
      view.tx = leftMargin - box.minX * s;
    } else {
      view.tx = (vw - bw * s) / 2 - box.minX * s;
    }
    view.ty = (vh - bh * s) / 2 - box.minY * s;
    view.lastVw = vw;
    view.lastVh = vh;
    if (activeDrag && activeDrag.view === view) {
      activeDrag.tx = view.tx;
      activeDrag.ty = view.ty;
    }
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
    const lr = view.lr, tb = view.tb;
    const highlightId = view.highlightId;
    const highlightIds = view.highlightIds;

    // ── 前置 / 后置问答流图的分界横线 ──
    // `.lan` 图1 = 前置问答流图（被本方案移除的父问题节点），图2 = 后置
    // 问答流图（本方案新增的子任务链）。两段在画布上纵向堆叠，这里画一条
    // 横线分开，避免整块读成一条连续链。
    // **前置图为空也要画并标注**：源头方案（图1 空）没有可分割的两段，线画在
    // 后置段顶部之上、写"前置问答流图为空"，让这件事在画面上一目了然。
    // 链式调试带（dir='tb'）没有前置/后置语义，不画。
    if (!tb && g.graphs && g.graphs.length > 1) {
      const rangeOf = (gi) => {
        const gr = g.graphs[gi];
        if (!gr || !gr.layers) return null;
        let lo = Infinity, hi = -Infinity;
        for (const ids of gr.layers) for (const id of ids) {
          const p = pos.get(id);
          if (!p) continue;
          const n = nodeById.get(id);
          const hh = (n ? nodeSize(n).h : 20) / 2;
          lo = Math.min(lo, p.y - hh);
          hi = Math.max(hi, p.y + hh);
        }
        return Number.isFinite(lo) ? { lo, hi } : null;
      };
      const r0 = rangeOf(0), r1 = rangeOf(1);
      const hasPre = !!(g.graphs[0] && g.graphs[0].layers && g.graphs[0].layers.length);
      let sep = null, label = '', below = false;
      if (hasPre && r0 && r1 && r1.lo > r0.hi) {
        sep = (r0.hi + r1.lo) / 2;
        label = '\u524d\u7f6e \u2191 / \u540e\u7f6e \u2193';
      } else if (!hasPre && r1) {
        sep = r1.lo - 14;
        label = '\u524d\u7f6e\u95ee\u7b54\u6d41\u56fe\u4e3a\u7a7a';
        below = true;
      }
      if (sep != null) {
        const x0 = view.bbox.minX + 10, x1 = view.bbox.maxX - 10;
        ctx.beginPath();
        ctx.strokeStyle = hasPre ? 'rgba(126,178,255,0.55)' : 'rgba(120,220,170,0.6)';
        ctx.lineWidth = 1.2;
        ctx.setLineDash([7, 4]);
        ctx.moveTo(x0, sep);
        ctx.lineTo(x1, sep);
        ctx.stroke();
        ctx.setLineDash([]);
        ctx.font = '10px Consolas, monospace';
        ctx.textAlign = 'left';
        ctx.fillStyle = hasPre ? 'rgba(126,178,255,0.8)' : 'rgba(120,220,170,0.9)';
        ctx.fillText(label, x0 + 4, sep + (below ? 11 : -5));
      }
    }

    // 边：kind==='replace' 为跨链派生边（父链首节点→子链入口），
    // 画「垂直下落→水平向右」紫色虚折线，直观呈现启发派生关系；
    // 普通图内边维持琥珀色贝塞尔。
    ctx.lineWidth = 1;
    for (const e of g.edges) {
      const a = pos.get(e.from), b = pos.get(e.to);
      if (!a || !b) continue;
      const rep = e.kind === 'replace';
      const na = nodeById.get(e.from), nb = nodeById.get(e.to);
      const aw2 = na ? nodeSize(na).w / 2 : 55;
      const bw2 = nb ? nodeSize(nb).w / 2 : 55;
      const ah2 = na ? nodeSize(na).h / 2 : 20;
      const bh2 = nb ? nodeSize(nb).h / 2 : 20;
      if (rep && lr) {
        // 父链启发占位底缘中点 → 垂直下落至子链头节点。
        // 锚点布局使子带起于占位所在列：水平段近似为零，箭头指入
        // 子链头顶缘/左缘，直观呈现「在占位处向下展开」。
        const ex = b.x - bw2, ey = b.y;
        ctx.strokeStyle = 'rgba(180,122,255,0.6)';
        ctx.setLineDash([6, 4]);
        ctx.beginPath();
        ctx.moveTo(a.x, a.y + ah2);
        if (Math.abs(b.x - a.x) < 4) {
          // 同列：直落子链头顶缘中点
          ctx.lineTo(b.x, b.y - bh2);
          ctx.stroke();
          ctx.setLineDash([]);
          ctx.beginPath();
          ctx.moveTo(b.x, b.y - bh2 + 1);
          ctx.lineTo(b.x - 3.6, b.y - bh2 - 7);
          ctx.lineTo(b.x + 3.6, b.y - bh2 - 7);
          ctx.closePath();
        } else {
          ctx.lineTo(a.x, ey);
          ctx.lineTo(ex, ey);
          ctx.stroke();
          ctx.setLineDash([]);
          ctx.beginPath();
          ctx.moveTo(ex + 1, ey);
          ctx.lineTo(ex - 7, ey - 3.6);
          ctx.lineTo(ex - 7, ey + 3.6);
          ctx.closePath();
        }
        ctx.fillStyle = 'rgba(180,122,255,0.7)';
        ctx.fill();
        continue;
      }
      if (rep && tb) {
        // 派生向右：父链启发占位右缘 → 水平向右进入子链头左缘。
        // 锚点行布局使子链头与占位同行：水平直线；行偏差时肘折。
        const ex = b.x - bw2;
        ctx.strokeStyle = 'rgba(180,122,255,0.6)';
        ctx.setLineDash([6, 4]);
        ctx.beginPath();
        ctx.moveTo(a.x + aw2, a.y);
        if (Math.abs(b.y - a.y) < 4) {
          ctx.lineTo(ex, b.y);
        } else {
          ctx.lineTo(ex, a.y);
          ctx.lineTo(ex, b.y);
        }
        ctx.stroke();
        ctx.setLineDash([]);
        ctx.beginPath();
        ctx.moveTo(ex + 1, b.y);
        ctx.lineTo(ex - 7, b.y - 3.6);
        ctx.lineTo(ex - 7, b.y + 3.6);
        ctx.closePath();
        ctx.fillStyle = 'rgba(180,122,255,0.7)';
        ctx.fill();
        continue;
      }
      if (e.kind === 'join' && lr) {
        // 汇聚回流：子图叶链末端顶缘 → 垂直上返至父链后继所在行 →
        // 水平进入其左/右侧缘（青色虚线，区别于紫色派生边）——
        // 呈现「子图全部解决后，原图后续节点才继续」的串行等待。
        const ey = b.y;
        const dir = a.x >= b.x ? -1 : 1;
        const ex = b.x - dir * bw2;
        ctx.strokeStyle = 'rgba(94,196,190,0.55)';
        ctx.setLineDash([5, 4]);
        ctx.beginPath();
        ctx.moveTo(a.x, a.y - ah2);
        ctx.lineTo(a.x, ey);
        ctx.lineTo(ex, ey);
        ctx.stroke();
        ctx.setLineDash([]);
        ctx.beginPath();
        ctx.moveTo(ex, ey);
        ctx.lineTo(ex - dir * 7, ey - 3.6);
        ctx.lineTo(ex - dir * 7, ey + 3.6);
        ctx.closePath();
        ctx.fillStyle = 'rgba(94,196,190,0.75)';
        ctx.fill();
        continue;
      }
      if (e.kind === 'join' && tb) {
        // 汇聚回流：子图叶链末端左缘 → 水平左返至父链后继所在列 →
        // 垂直进入其顶/底缘（青色虚线）——「子图全部解决后，原图
        // 后续节点才继续」的串行等待（纵向主轴的转置表达）。
        const dir = a.x >= b.x ? -1 : 1;   // 水平出口：朝父链一侧
        const vdir = a.y >= b.y ? 1 : -1;  // 垂直入边：a 在 b 下方→入底缘
        const sx = a.x + dir * aw2;
        const ey = b.y + vdir * bh2;
        ctx.strokeStyle = 'rgba(94,196,190,0.55)';
        ctx.setLineDash([5, 4]);
        ctx.beginPath();
        ctx.moveTo(sx, a.y);
        ctx.lineTo(b.x, a.y);
        ctx.lineTo(b.x, ey);
        ctx.stroke();
        ctx.setLineDash([]);
        ctx.beginPath();
        ctx.moveTo(b.x, ey - vdir);
        ctx.lineTo(b.x - 3.6, ey + vdir * 7);
        ctx.lineTo(b.x + 3.6, ey + vdir * 7);
        ctx.closePath();
        ctx.fillStyle = 'rgba(94,196,190,0.75)';
        ctx.fill();
        continue;
      }
      ctx.strokeStyle = rep ? 'rgba(180,122,255,0.6)' : 'rgba(242,169,59,0.35)';
      ctx.setLineDash(rep ? [6, 4] : []);
      ctx.beginPath();
      if (lr) {
        ctx.moveTo(a.x + aw2, a.y);
        ctx.bezierCurveTo(a.x + aw2 + 40, a.y, b.x - bw2 - 40, b.y, b.x - bw2, b.y);
      } else {
        // 俯视：源卡底缘 → 目标卡顶缘，S 形贝塞尔——并行兄弟边
        // 天然扇出/扇入（控制点分别锚在两端中垂线上）。
        ctx.moveTo(a.x, a.y + ah2);
        ctx.bezierCurveTo(a.x, a.y + ah2 + 26, b.x, b.y - bh2 - 26, b.x, b.y - bh2);
      }
      ctx.stroke();
      ctx.setLineDash([]);
      if (lr) {
        const ux = 1, uy = (b.y - a.y) / 40;
        const n = Math.sqrt(ux * ux + uy * uy) || 1;
        const tx = ux / n, ty = uy / n;
        ctx.beginPath();
        ctx.moveTo(b.x - bw2, b.y);
        ctx.lineTo(b.x - bw2 - tx * 7 - ty * 3.4, b.y - ty * 7 + tx * 3.4);
        ctx.lineTo(b.x - bw2 - tx * 7 + ty * 3.4, b.y - ty * 7 - tx * 3.4);
        ctx.closePath();
        ctx.fillStyle = rep ? 'rgba(180,122,255,0.7)' : 'rgba(242,169,59,0.5)';
        ctx.fill();
      } else {
        // 俯视箭头：边末端切线恒为竖直向下（控制点在目标正上方），
        // 画向下小三角即可。
        const tx = b.x, ty = b.y - bh2;
        ctx.beginPath();
        ctx.moveTo(tx, ty + 1);
        ctx.lineTo(tx - 3.6, ty - 7);
        ctx.lineTo(tx + 3.6, ty - 7);
        ctx.closePath();
        ctx.fillStyle = rep ? 'rgba(180,122,255,0.7)' : 'rgba(242,169,59,0.5)';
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
      const sk = stateKey(node.state);
      // 单一查表：所有视觉决策来自 STATE_STYLE，无散落 if 链。
      // 注意 inspire（历史标记）**不影响边框**——边框只表达「当前状态」。
      const S = styleOf(sk);
      const on = (highlightId && node.id === highlightId) ||
        (highlightIds && highlightIds.has(node.id));

      // 1) 底色：fill 通道决定是否铺状态色
      ctx.fillStyle = on ? HL_FILL
        : S.fill ? hexA(S.color, S.fillA)
        : CARD_BG;
      // 2) 边框：粗细由 stroke 通道决定（Untractable 3.0 最粗＝最醒目）
      ctx.strokeStyle = on ? HL_STROKE : S.color;
      ctx.lineWidth = on ? 2.5 : S.stroke;
      ctx.setLineDash([]);                 // 用户选定：全部实线
      if (on) { ctx.shadowColor = 'rgba(242,169,59,0.8)'; ctx.shadowBlur = 10; }
      else { ctx.shadowBlur = 0; }
      ctx.beginPath();
      if (ctx.roundRect) ctx.roundRect(p.x - w / 2, p.y - h / 2, w, h, 7);
      else ctx.rect(p.x - w / 2, p.y - h / 2, w, h);
      ctx.fill(); ctx.stroke();
      ctx.setLineDash([]);
      ctx.shadowBlur = 0;

      // 3) 星标角标：badge 以 ★ 开头时画（独立通道，色盲/小图也能一眼认出）
      if (S.badge && S.badge.charAt(0) === '\u2605') {
        drawBadge(ctx, p.x - w / 2 + 7, p.y - h / 2 + 7);
      }

      // 4) 启发占位标记：卡顶紫色条（历史标记，与当前状态解耦）
      if (node.inspire) {
        ctx.fillStyle = COLORS.inspire;
        ctx.globalAlpha = 0.55;
        ctx.fillRect(p.x - w / 2, p.y - h / 2, w, 3);
        ctx.globalAlpha = 1;
      }

      const showOvBtn = !view.disableMapOverview;
      const textX = showOvBtn ? (p.x - (OV_BTN_W + 4) / 2) : p.x;
      const mRow = !!node.machine;
      ctx.textAlign = 'center';
      ctx.font = '12px Consolas, monospace';
      // 铺底卡文字提亮保证对比；空底卡用状态色
      ctx.fillStyle = S.fill ? '#e6f1ff' : S.color;
      ctx.fillText(node.label, textX, p.y - (mRow ? 16 : 7));
      ctx.font = '10px Consolas, monospace';
      ctx.fillStyle = 'rgba(180,190,200,0.8)';
      const addr = (node.addr != null && node.addr < 0xFF000000)
        ? ` #${node.addr}` : '';
      const ins = node.inspire
        ? (sk === 'done' ? ' ·已展开' : ' ·启发') : '';
      // 状态文字：表里有 badge 用 badge，否则用中文态名
      const stx = S.badge || stateTextOf(node);
      ctx.fillText(stx + ins + addr, textX, p.y + (mRow ? -1 : 9));
      // 轮询机行：PDManager 分配的轮询机（机顶色条 + 机号/机态）
      if (mRow) {
        const mc = PD_COLORS[node.machine.state] || '#9aa3ad';
        ctx.fillStyle = mc;
        ctx.globalAlpha = 0.55;
        ctx.fillRect(p.x - w / 2, p.y - h / 2, w, 3);
        ctx.globalAlpha = 1;
        ctx.fillText(
          `PD#${node.machine.id} ${node.machine.stateText || node.machine.state}`,
          textX, p.y + 14);
      }

      // 5) 节点右侧显式「概述」胶囊按钮：一键打开该节点对应的解决方案概述或映射概述
      if (showOvBtn) {
        const bx = p.x + w / 2 - OV_BTN_W - OV_BTN_PAD_R;
        const by = p.y - OV_BTN_H / 2;
        const btnHot = view.hoverBtnId === node.id;
        ctx.beginPath();
        ctx.fillStyle = btnHot ? 'rgba(242,169,59,0.34)' : 'rgba(242,169,59,0.13)';
        ctx.strokeStyle = btnHot ? '#ffd166' : 'rgba(242,169,59,0.58)';
        ctx.lineWidth = btnHot ? 1.4 : 1.0;
        if (ctx.roundRect) ctx.roundRect(bx, by, OV_BTN_W, OV_BTN_H, 4);
        else ctx.rect(bx, by, OV_BTN_W, OV_BTN_H);
        ctx.fill();
        ctx.stroke();
        ctx.font = 'bold 10px "Microsoft YaHei", Consolas, sans-serif';
        ctx.fillStyle = btnHot ? '#fff6db' : '#ffc76b';
        ctx.fillText('\u6982\u8ff0', bx + OV_BTN_W / 2, by + OV_BTN_H / 2 + 0.5);
      }
    }

    // 图标签
    ctx.fillStyle = '#5c6670';
    ctx.textAlign = 'left';
    g.graphs.forEach((gr, i) => {
      const firstId = gr.layers[0] && gr.layers[0][0];
      const first = firstId ? pos.get(firstId) : null;
      if (first) {
        const fn = nodeById.get(firstId);
        const halfW = fn ? Math.max(60, nodeSize(fn).w / 2) : 60;
        ctx.fillText(gr.label || `图 ${i + 1}`, first.x - halfW, first.y - 34);
      }
    });
  }

  /** 当前拖拽目标（单鼠标 → 全局单例）；window 监听只注册一次，
   *  避免每次重建 canvas 都累积一对失效的 window 闭包。 */
  let activeDrag = null;
  let globalBound = false;

  /** 屏幕坐标 → 命中节点（世界坐标由 view.scale/tx/ty 反算）。
   *  布局结果（view.pos）与节点尺寸（nodeSize）在 draw() 里已存好，
   *  这里只做矩形包含判断，不重新布局。 */
  function nodeAt(view, canvas, clientX, clientY) {
    if (!view || !view.pos || !view.nodeById) return null;
    const r = canvas.getBoundingClientRect();
    const wx = (clientX - r.left - view.tx) / view.scale;
    const wy = (clientY - r.top - view.ty) / view.scale;
    for (const [id, p] of view.pos) {
      const n = view.nodeById.get(id);
      if (!n) continue;
      const { w, h } = nodeSize(n);
      if (Math.abs(wx - p.x) <= w / 2 && Math.abs(wy - p.y) <= h / 2) return n;
    }
    return null;
  }

  /** 命中节点卡右侧的「概述」按钮（适当外扩 3px 热区提升点按手感） */
  function overviewBtnNodeAt(view, canvas, clientX, clientY) {
    if (!view || view.disableMapOverview || !view.pos || !view.nodeById) return null;
    const r = canvas.getBoundingClientRect();
    const wx = (clientX - r.left - view.tx) / view.scale;
    const wy = (clientY - r.top - view.ty) / view.scale;
    for (const [id, p] of view.pos) {
      const n = view.nodeById.get(id);
      if (!n) continue;
      const { w } = nodeSize(n);
      const bx = p.x + w / 2 - OV_BTN_W - OV_BTN_PAD_R;
      const by = p.y - OV_BTN_H / 2;
      if (wx >= bx - 3 && wx <= bx + OV_BTN_W + 3 && wy >= by - 4 && wy <= by + OV_BTN_H + 4) {
        return n;
      }
    }
    return null;
  }

  /** 绑定拖动 / 滚轮缩放 / 双击复位 / 节点点击（每 canvas 一次） */
  function bind(canvas, view) {
    if (!globalBound) {
      globalBound = true;
      window.addEventListener('mousemove', (e) => {
        if (!activeDrag) return;
        const dx = e.clientX - activeDrag.x, dy = e.clientY - activeDrag.y;
        if (Math.abs(dx) + Math.abs(dy) > 6) activeDrag.moved = true;
        activeDrag.view.tx = activeDrag.tx + dx;
        activeDrag.view.ty = activeDrag.ty + dy;
        render(activeDrag.canvas, activeDrag.view);
      });
      window.addEventListener('mouseup', (e) => {
        if (!activeDrag) return;
        const drag = activeDrag;
        activeDrag = null;
        drag.canvas.style.cursor = 'grab';
        // 拖动过就不算点选（否则拖完松手会误跳到某个节点的源码）
        if (drag.moved) { drag.canvas.__dragMoved = true; return; }
        const btnN = overviewBtnNodeAt(drag.view, drag.canvas, e.clientX, e.clientY);
        const n = btnN || nodeAt(drag.view, drag.canvas, e.clientX, e.clientY);
        if (!n) return;
        const cb = drag.view.onNodeClick;
        if (typeof cb === 'function') {
          cb(n, e);
        } else if (
          !drag.view.disableMapOverview &&
          window.MapOverviewUI &&
          typeof window.MapOverviewUI.showForNode === 'function'
        ) {
          window.MapOverviewUI.showForNode(n, e, { canvasId: drag.canvas.id || '', viaOverviewBtn: !!btnN });
        }
      });
    }
    if (view.bound) return;
    view.bound = true;
    canvas.style.cursor = 'grab';
    canvas.style.touchAction = 'none';
    canvas.addEventListener('mousedown', (e) => {
      activeDrag = { canvas, view, x: e.clientX, y: e.clientY, tx: view.tx, ty: view.ty, moved: false };
      canvas.style.cursor = 'grabbing';
      e.preventDefault();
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
    // 悬停提示可点 + 「概述」按钮高亮
    canvas.addEventListener('mousemove', (e) => {
      if (activeDrag) return;
      const canClick = typeof view.onNodeClick === 'function' ||
        (!view.disableMapOverview && !!(window.MapOverviewUI && window.MapOverviewUI.showForNode));
      if (!canClick) return;
      const btnHit = overviewBtnNodeAt(view, canvas, e.clientX, e.clientY);
      const nextBtnId = btnHit ? btnHit.id : null;
      if (view.hoverBtnId !== nextBtnId) {
        view.hoverBtnId = nextBtnId;
        render(canvas, view);
      }
      canvas.style.cursor = (btnHit || nodeAt(view, canvas, e.clientX, e.clientY)) ? 'pointer' : 'grab';
    });
    canvas.addEventListener('mouseleave', () => {
      if (view.hoverBtnId != null) {
        view.hoverBtnId = null;
        render(canvas, view);
      }
    });
    canvas.addEventListener('dblclick', (e) => {
      if (overviewBtnNodeAt(view, canvas, e.clientX, e.clientY) || nodeAt(view, canvas, e.clientX, e.clientY)) return;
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
    const tb = opts && opts.dir === 'tb';
    const lay = layout(g, tb ? 'tb' : lr ? 'lr' : '');
    let view = VIEWS.get(canvas);
    if (!view) {
      // 外部可传 opts.view 恢复视图（canvas 每次重建时保持拖动/缩放状态）。
      // 恢复的视图 bound 恒为 true（旧 canvas 已绑定），而事件监听绑在具体
      // canvas 元素上——必须复位 bound，让 bind() 给新 canvas 重新挂监听。
      view = (opts && opts.view) || { scale: 1, tx: 0, ty: 0 };
      view.bound = false;
      view.inited = !!(opts && opts.view && opts.view.inited !== false);
      VIEWS.set(canvas, view);
    }
    const prevPos = view.inited ? view.pos : null;
    const doRefit = !view.inited || !!(opts && opts.refit);

    view.g = g;
    view.lr = lr;
    view.tb = tb;
    view.pos = lay.pos;
    view.nodeById = lay.nodeById;
    view.bbox = lay.bbox;
    view.highlightId = opts && opts.highlightId;
    // 集合高亮（并行波次）：opts.highlightIds 数组/Set，与单值
    // highlightId 并存——任一命中即高亮。
    view.highlightIds = (opts && opts.highlightIds)
      ? new Set(opts.highlightIds) : null;
    // 节点点击回调挂在 view 上：bind() 只在首次绑定，回调却可能每次 draw 变
    view.onNodeClick = opts && opts.onNodeClick;
    view.disableMapOverview = !!(opts && opts.disableMapOverview);
    if (!canvas.style.width) canvas.style.width = '100%';
    if (!canvas.style.height) canvas.style.height = (opts && opts.height) || '480px';
    bind(canvas, view);
    if (doRefit) {
      fitView(canvas, view, opts);
      view.inited = true;
    } else {
      const { vw, vh } = viewportOf(canvas);
      // 1) 容器折叠/展开导致视口宽高变化时，保持视口中心所关注的世界坐标原地不动，不触发强制全图重适配
      if (view.lastVw > 0 && view.lastVh > 0 && (vw !== view.lastVw || vh !== view.lastVh)) {
        const dvw = (vw - view.lastVw) / 2;
        const dvh = (vh - view.lastVh) / 2;
        view.tx += dvw;
        view.ty += dvh;
        if (activeDrag && activeDrag.view === view) {
          activeDrag.tx += dvw;
          activeDrag.ty += dvh;
        }
      }
      view.lastVw = vw;
      view.lastVh = vh;

      // 2) 焦点锚定稳定化：当上方子树展开导致下方既有节点世界坐标顺移时，
      //    锁定离当前视口中心最近的既有节点在屏幕上的像素位置不变，杜绝关注目标漂移出视野
      if ((!opts || opts.stabilizeFocus !== false) && prevPos && prevPos.size > 0 && lay.pos.size > 0) {
        const wcx = (vw / 2 - view.tx) / (view.scale || 1);
        const wcy = (vh / 2 - view.ty) / (view.scale || 1);
        let bestId = null;
        let bestD2 = Infinity;
        for (const [id, pOld] of prevPos) {
          if (!lay.pos.has(id)) continue;
          const dx = pOld.x - wcx;
          const dy = pOld.y - wcy;
          const d2 = dx * dx + dy * dy;
          if (d2 < bestD2) {
            bestD2 = d2;
            bestId = id;
          }
        }
        if (bestId != null) {
          const pOld = prevPos.get(bestId);
          const pNew = lay.pos.get(bestId);
          const shiftX = (pNew.x - pOld.x) * view.scale;
          const shiftY = (pNew.y - pOld.y) * view.scale;
          if (Math.abs(shiftX) > 0.01 || Math.abs(shiftY) > 0.01) {
            view.tx -= shiftX;
            view.ty -= shiftY;
            if (activeDrag && activeDrag.view === view) {
              activeDrag.tx -= shiftX;
              activeDrag.ty -= shiftY;
            }
          }
        }
      }
    }
    render(canvas, view);
    canvas.__flowView = view; // 供调用方持久化（重建 canvas 后传回 opts.view）
  }

  /** 计算给定流图的世界包围盒（供多帧演示首帧一次性预适配画幅，后续帧全程锁定用户视角） */
  function computeBbox(g, dir) {
    const tb = dir === 'tb';
    const lr = dir === 'lr';
    return layout(g, tb ? 'tb' : lr ? 'lr' : '').bbox;
  }

  /** 显式由用户手动触发的全图复位（按钮或双击空白处） */
  function resetView(canvas) {
    if (!canvas) return;
    const view = VIEWS.get(canvas) || canvas.__flowView;
    if (!view || !view.g) return;
    fitView(canvas, view);
    render(canvas, view);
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
    if (canvas.__fgCancel) { canvas.__fgCancel(); canvas.__fgCancel = null; }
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

    /* 椭圆软边界：超出范围的节点投影回椭圆弧面 + 削弱外法线残余速度。
     * 替代矩形钳制（clamp 会把上下边缘节点拍平成一条直线）——大图时
     * 边缘节点沿椭圆弧分布，整体轮廓圆润。 */
    const BCX = W / 2, BCY = H / 2;
    const BRX = Math.max(40, W / 2 - 26), BRY = Math.max(30, H / 2 - 26);
    function bound(n) {
      const dx = n.x - BCX, dy = n.y - BCY;
      const e2 = (dx / BRX) * (dx / BRX) + (dy / BRY) * (dy / BRY);
      if (e2 <= 1) return;
      const e = Math.sqrt(e2);
      n.x = BCX + dx / e;
      n.y = BCY + dy / e;
      // 边界阻尼：抵消沿外法线向外的速度分量，防止节点贴边抖动
      const nx = dx / (e * BRX), ny = dy / (e * BRY);
      const nl = Math.sqrt(nx * nx + ny * ny) || 1;
      const vn = (n.vx * nx + n.vy * ny) / nl;
      if (vn > 0) { n.vx -= (nx / nl) * vn; n.vy -= (ny / nl) * vn; }
    }

    /** 防重叠：小图直接两两校验；大图（N > 220）走空间网格哈希，把 O(N²) 降为 O(N) */
    const GRID_CELL = 36;
    function resolveOverlap() {
      if (N <= 220) {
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
        return;
      }
      const grid = new Map();
      for (let i = 0; i < N; i++) {
        const n = nodes[i];
        const gx = Math.floor(n.x / GRID_CELL), gy = Math.floor(n.y / GRID_CELL);
        const key = (gx << 16) ^ (gy & 0xffff);
        let bucket = grid.get(key);
        if (!bucket) { bucket = []; grid.set(key, bucket); }
        bucket.push(i);
      }
      for (let i = 0; i < N; i++) {
        const a = nodes[i];
        const gx = Math.floor(a.x / GRID_CELL), gy = Math.floor(a.y / GRID_CELL);
        for (let ox = -1; ox <= 1; ox++) {
          for (let oy = -1; oy <= 1; oy++) {
            const bucket = grid.get(((gx + ox) << 16) ^ ((gy + oy) & 0xffff));
            if (!bucket) continue;
            for (let bi = 0; bi < bucket.length; bi++) {
              const j = bucket[bi];
              if (j <= i) continue;
              const b = nodes[j];
              const need = nodeRadius(a) + nodeRadius(b) + PAD;
              let dx = b.x - a.x, dy = b.y - a.y;
              if (Math.abs(dx) >= need || Math.abs(dy) >= need) continue;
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
      }
    }

    const REP_CELL = 90;
    let stridePhase = 0;
    function tickOnce(soft) {
      const k = soft ? 0.22 : 1;
      const damp = soft ? 0.55 : DAMP;
      if (N <= 280) {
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
      } else {
        // 大图加速：近场走 3×3 空间网格精确斥力 + 远场确定性步进采样，单步耗时从数十毫秒压至 <1.5ms
        const rgrid = new Map();
        for (let i = 0; i < N; i++) {
          const n = nodes[i];
          const gx = Math.floor(n.x / REP_CELL), gy = Math.floor(n.y / REP_CELL);
          const key = (gx << 16) ^ (gy & 0xffff);
          let bucket = rgrid.get(key);
          if (!bucket) { bucket = []; rgrid.set(key, bucket); }
          bucket.push(i);
        }
        const SAMPLES = 18;
        const step = Math.max(2, Math.floor(N / SAMPLES));
        const farScale = Math.min(8, (N / SAMPLES) * 0.45);
        stridePhase = (stridePhase + 7) % step;
        for (let i = 0; i < N; i++) {
          const a = nodes[i];
          const gx = Math.floor(a.x / REP_CELL), gy = Math.floor(a.y / REP_CELL);
          for (let ox = -1; ox <= 1; ox++) {
            for (let oy = -1; oy <= 1; oy++) {
              const bucket = rgrid.get(((gx + ox) << 16) ^ ((gy + oy) & 0xffff));
              if (!bucket) continue;
              for (let bi = 0; bi < bucket.length; bi++) {
                const j = bucket[bi];
                if (j <= i) continue;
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
          }
          if (a !== pin) {
            for (let s = stridePhase; s < N; s += step) {
              if (s === i) continue;
              const b = nodes[s];
              const dx = a.x - b.x, dy = a.y - b.y;
              const d2 = dx * dx + dy * dy;
              if (d2 < REP_CELL * REP_CELL) continue; // 近场已精确计入
              const d = Math.sqrt(d2);
              const f = ((REP * k * farScale) / d2) / d;
              a.vx += dx * f; a.vy += dy * f;
            }
          }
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
        bound(n);
      }
      resolveOverlap();
      // 防重叠推挤可能把节点顶出椭圆——收尾再投影一次
      for (const n of nodes) bound(n);
    }
    // 首帧时间片预算（≤14ms）：小图一次性静态收敛，超大图（如 2000+ 节点）首帧立即出图后按 rAF 分帧平滑收敛，杜绝主线程卡死
    const targetInitTicks = N > 800 ? 130 : (N > 300 ? 180 : 240);
    const tStart = typeof performance !== 'undefined' ? performance.now() : Date.now();
    let doneInitTicks = 0;
    while (doneInitTicks < targetInitTicks) {
      tickOnce(false);
      doneInitTicks++;
      if (doneInitTicks >= 24) {
        const elapsed = (typeof performance !== 'undefined' ? performance.now() : Date.now()) - tStart;
        if (elapsed >= 14) break;
      }
    }
    let remainingHardTicks = Math.max(0, targetInitTicks - doneInitTicks);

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
     * 松手后再收敛 ~35 帧让布局重新稳定；超大图首帧剩余的硬收敛步也在 rAF 分片完成。 */
    let raf = null, settle = 0, disposed = false;
    const loop = () => {
      if (disposed) { raf = null; return; }
      if (remainingHardTicks > 0) {
        const t0 = typeof performance !== 'undefined' ? performance.now() : Date.now();
        let batch = 0;
        while (remainingHardTicks > 0 && batch < 18) {
          tickOnce(false);
          remainingHardTicks--;
          batch++;
          if (((typeof performance !== 'undefined' ? performance.now() : Date.now()) - t0) >= 8) break;
        }
      } else {
        tickOnce(true); // 拖拽/回稳全程软力度
      }
      drawAll();
      if (remainingHardTicks > 0 || (drag && drag.type === 'node') || settle-- > 0) raf = requestAnimationFrame(loop);
      else raf = null;
    };
    const kick = (frames) => {
      settle = Math.max(settle, frames);
      if (!raf && !disposed) raf = requestAnimationFrame(loop);
    };
    canvas.__fgCancel = () => {
      disposed = true;
      if (raf) { cancelAnimationFrame(raf); raf = null; }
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
    if (remainingHardTicks > 0) kick(0);
  }

  window.FlowDraw = { draw, forceGraph, stateStyleSnapshot, stateKey, computeBbox, resetView };
})();
