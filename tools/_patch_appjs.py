# -*- coding: utf-8 -*-
import io

p = 'D:/AGI/Q_A/AI0001/Q_A/前端网页/app/web/js/app.js'
t = io.open(p, encoding='utf-8').read()

# 1) paintIcFlow: viewport mode (no fixed pixel canvas size)
old = '''  const adapted = adaptFlowGraph({ nodes: flow.nodes, edges: flow.edges });
  const layers = adapted.graphs[0].layers;
  const maxCol = Math.max(...layers.map((l) => l.length));
  // 节点卡按映射名自适应宽度（与 FlowDraw.nodeSize 同口径）：列距 = 最大宽 + 46
  const estW = (s) => {
    let w = 0;
    for (const ch of String(s || '')) w += ch.charCodeAt(0) > 0x2e80 ? 12 : 7;
    return w;
  };
  const maxNodeW = Math.max(110, ...(flow.nodes || []).map((n) => Math.min(300, estW(n.label) + 28)));
  const canvas = document.createElement('canvas');
  canvas.className = 'plug-canvas';
  canvas.width = Math.max(900, 110 + layers.length * (maxNodeW + 46));
  canvas.height = Math.max(180, 60 + maxCol * 62);
  body.innerHTML =
    `<p class="flow-note">来源：<b>${esc(flow.source || '内核 inspect.qflow')}</b> —— ${flow.nodes.length} 映射节点 · ${flow.edges.length} 数据流边</p>`;
  body.appendChild(canvas);
  FlowDraw.draw(canvas, adapted, { dir: 'lr' });'''
new = '''  const adapted = adaptFlowGraph({ nodes: flow.nodes, edges: flow.edges });
  const layers = adapted.graphs[0].layers;
  const maxCol = Math.max(...layers.map((l) => l.length));
  // 视口模式：canvas 固定占满容器宽，高度按最大列节点数自适应（320~640），
  // 内容超出视口时由 FlowDraw 初始 fit 缩放显示全图，支持拖动/滚轮缩放/双击复位。
  const vh = Math.max(320, Math.min(640, 60 + maxCol * 62));
  const canvas = document.createElement('canvas');
  canvas.className = 'plug-canvas';
  canvas.style.width = '100%';
  canvas.style.height = vh + 'px';
  body.innerHTML =
    `<p class="flow-note">来源：<b>${esc(flow.source || '内核 inspect.qflow')}</b> —— ${flow.nodes.length} 映射节点 · ${flow.edges.length} 数据流边` +
    ` · <span class="flow-hint">拖动平移 · 滚轮缩放 · 双击复位</span></p>`;
  body.appendChild(canvas);
  FlowDraw.draw(canvas, adapted, { dir: 'lr', height: vh + 'px' });'''
assert old in t, 'paintIcFlow anchor'
t = t.replace(old, new, 1)

# 2) counts bar chart: Chinese state text
old2 = '''  listEl.innerHTML = rows.map((x) =>
    `<div class="flow-row"><span class="flow-state">${esc(x.state)}</span>` +
    `<span class="flow-bar"><i style="width:${(x.count / max) * 100}%"></i></span>` +
    `<b class="flow-count">${x.count}</b></div>`).join('');'''
new2 = '''  listEl.innerHTML = rows.map((x) =>
    `<div class="flow-row"><span class="flow-state">${esc(x.stateText || STATE_CN[x.state] || x.state)}</span>` +
    `<span class="flow-bar"><i style="width:${(x.count / max) * 100}%"></i></span>` +
    `<b class="flow-count">${x.count}</b></div>`).join('');'''
assert old2 in t, 'paintFlowStates anchor'
t = t.replace(old2, new2, 1)

# 3) add STATE_CN + MACHINE_STATE_CN tables after API_NOTE
old3 = """const API_NOTE = '/api/v1';"""
new3 = """const API_NOTE = '/api/v1';

/** 流图节点状态中文名（服务端 stateText 缺失时兜底） */
const STATE_CN = {
  zero: '零态', processed: '已处理', tractable: '可执行', pending: '挂起',
  untractable: '不可执行', wait: '等待中', success: '成功', 'tra-untractable': '待前驱',
};

/** 轮询机状态中文名 */
const MACHINE_STATE_CN = { running: '运行中', idle: '空闲', exited: '已退出' };"""
assert old3 in t, 'API_NOTE anchor'
t = t.replace(old3, new3, 1)

# 4) paintMachines: Chinese state
old4 = '''    div.innerHTML = `<b>${esc(m.name)}</b><span>${esc(m.role)}</span><i>${esc(String(m.state || '').toUpperCase())}</i>`;'''
new4 = '''    div.innerHTML = `<b>${esc(m.name)}</b><span>${esc(m.role)}</span><i>${esc(MACHINE_STATE_CN[m.state] || String(m.state || '').toUpperCase())}</i>`;'''
assert old4 in t, 'paintMachines anchor'
t = t.replace(old4, new4, 1)

# 5) paintIcMachines meta: Chinese state
old5 = '''    meta.textContent = `状态 ${String(m0.state || '').toUpperCase()} · 轮次 ${m0.round ?? '—'} · 在飞 ${m0.inFlight ?? '—'}` +'''
new5 = '''    meta.textContent = `状态 ${MACHINE_STATE_CN[m0.state] || String(m0.state || '').toUpperCase()} · 轮次 ${m0.round ?? '—'} · 在飞 ${m0.inFlight ?? '—'}` +'''
assert old5 in t, 'paintIcMachines anchor'
t = t.replace(old5, new5, 1)

io.open(p, 'w', encoding='utf-8', newline='').write(t)
print('app.js patched ok')
