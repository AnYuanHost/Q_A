/**
 * 知识库依赖图渲染断言（纯函数，不需要浏览器）
 *
 * 为什么能这么测：`kbDepGraphSVG()` 只依赖 `esc()` 与配色常量，不碰 DOM，
 * 所以可以在 Node 里把 app.js 的这一段切出来直接调用——比起浏览器快，
 * 也不会因为「浏览器缓存旧 JS」而误判（本项目踩过两次）。
 *
 * 覆盖的口径：
 *   1. 单条件（意向性 / 脚本语言）各自一种颜色；
 *   2. **同时满足两类条件 → 同一条边画两遍、dash 相位错开 → 间隔双色**；
 *   3. 仅登记依赖 → 灰虚线；
 *   4. 库本身两类都满足 → 双色描边（与边的语言一致）；
 *   5. 接口数据自洽：edges 数 == path 数、颜色只出现约定值。
 *
 * 用法：
 *   node tools/tests/kb-dep-graph.test.js             只跑合成用例
 *   node tools/tests/kb-dep-graph.test.js --live 3790 另外校验真实接口数据
 */
'use strict';
const fs = require('fs');
const path = require('path');
const http = require('http');

const APP = path.join(__dirname, '..', '..', 'web', 'js', 'app.js');
const src = fs.readFileSync(APP, 'utf8');
const start = src.indexOf('/** 依赖关系配色');
const end = src.indexOf('/** 加载知识库详情');
if (start < 0 || end < 0) throw new Error('app.js 结构变了：找不到依赖图函数块');
const esc = (s) => String(s == null ? '' : s)
  .replace(/[&<>"]/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));
const { kbDepGraphSVG, KB_DEP_COLOR, kbDepHighlight } = new Function('esc',
  `${src.slice(start, end)}; return { kbDepGraphSVG, KB_DEP_COLOR, kbDepHighlight };`)(esc);

let fail = 0;
const ok = (cond, msg) => {
  console.log((cond ? '  PASS ' : '  FAIL ') + msg);
  if (!cond) fail += 1;
};

// ---- 合成用例：四种条件各一条边 ----
const items = [
  { id: 1, name: 'A_lib', mounted: true, system: false, hasIntent: true, hasScript: true, judged: true, depends: [] },
  { id: 2, name: 'B_lib', mounted: true, system: false, hasIntent: false, hasScript: false, judged: true, depends: [] },
  { id: 3, name: 'C_lib', mounted: true, system: false, hasIntent: false, hasScript: false, judged: true, depends: [] },
  { id: 4, name: 'D_lib', mounted: false, system: false, hasIntent: false, hasScript: false, judged: false, depends: [] },
  { id: 5, name: 'E_lib', mounted: true, system: false, hasIntent: false, hasScript: false, judged: true, depends: [] },
  { id: 6, name: 'F_lib', mounted: true, system: false, hasIntent: false, hasScript: false, judged: true, depends: [] },
];
const edges = [
  { from: 1, to: 2, kinds: ['intent', 'script'], intentCount: 3, scriptCount: 2, registered: true },
  { from: 2, to: 3, kinds: ['intent'], intentCount: 5, scriptCount: 0, registered: false },
  { from: 3, to: 3, kinds: ['script'], intentCount: 0, scriptCount: 1, registered: false },
  { from: 4, to: 2, kinds: [], intentCount: 0, scriptCount: 0, registered: true },
  // 相互依赖：E→F 意向性、F→E 脚本语言 → 合并成一条、两端各一个箭头、间隔双色
  { from: 5, to: 6, kinds: ['intent'], intentCount: 2, scriptCount: 0, registered: false },
  { from: 6, to: 5, kinds: ['script'], intentCount: 0, scriptCount: 1, registered: false },
];
const svg = kbDepGraphSVG({ items, edges, available: true, stats: {}, basis: {} });
const count = (re) => (svg.match(re) || []).length;

console.log('合成用例');
ok(count(/class="kb-de"/g) === 7, 'both 边两条 path + 其余各一条 + 相互依赖边两条（共 7）');
ok(count(/stroke-dashoffset="8"/g) === 3,
  '相位错开：both 边 1 + 相互依赖边 1 + both 库描边 1（共 3）');
const mutPaths = svg.split('<path ').filter((x) => x.includes('data-mutual="1"'));
ok(mutPaths.length === 2, '相互依赖合并成一条边（双色两条 path 共享 data-mutual）');
ok(mutPaths.some((x) => x.includes('marker-end=')), '相互依赖边有正向箭头');
ok(mutPaths.some((x) => x.includes('marker-start=')), '相互依赖边有反向箭头（双向箭头）');
ok(!mutPaths.some((x) => x.includes('data-t="1" data-kinds="intent,script" data-mutual')),
  '合并后的相互依赖边只画一条，不再有反向的第二条');
const singlePaths = svg.split('<path ').filter((x) => x.includes('data-kinds') &&
  !x.includes('data-mutual'));
ok(singlePaths.length > 0 && singlePaths.every((x) => !x.includes('marker-start=')),
  '单向依赖仍按原画法：只有末端箭头，不反向绘制');
ok(svg.includes(`stroke="${KB_DEP_COLOR.intent}"`) && svg.includes(`stroke="${KB_DEP_COLOR.script}"`),
  '两类条件各用自己的颜色');
ok(count(/stroke-dasharray="3 4"/g) === 1, '仅登记依赖 → 灰虚线（1 条）');
ok(svg.includes(`data-c="${KB_DEP_COLOR.registered}"`), '仅登记边带原色标记（悬停可恢复）');
ok(count(/kb-arw-[isr]\b/g) >= 3, '三种箭头 marker 均已定义并被引用');

// ---- 悬停高亮：只叠加视觉强调，不得改动任何依赖语义 ----
// 为什么要测这段：高亮是唯一会在“已画好的图”上二次修改属性的地方，
// 一旦它按全局宽度/统一颜色改写，相互依赖的双向箭头、多条件的交替色、
// 仅登记的灰虚线就会在悬停后失效——画面看起来还在，语义已经错了。
const fakeSVG = (markup) => {
  const mkEl = (tag) => {
    const el = { tag, dataset: {}, style: {}, attrs: {} };
    const re = /([\w-]+)="([^"]*)"/g;
    let m;
    while ((m = re.exec(tag))) {
      el.attrs[m[1]] = m[2];
      if (m[1].startsWith('data-')) {
        el.dataset[m[1].slice(5).replace(/-([a-z])/g, (_, c) => c.toUpperCase())] = m[2];
      }
    }
    el.setAttribute = (k, v) => { el.attrs[k] = String(v); };
    el.getAttribute = (k) => (k in el.attrs ? el.attrs[k] : null);
    return el;
  };
  const openTag = (chunk) => chunk.slice(0, chunk.indexOf('>'));
  // 只收依赖线：`<defs>` 里箭头 marker 也是 <path>，误收会让"非命中线"断言拿到
  // 没有 opacity/stroke-width 的元素（曾在 3 条断言上误报）。
  const paths = markup.split('<path ').slice(1).map((x) => mkEl(openTag(x)))
    .filter((el) => el.attrs.class === 'kb-de');
  const nodes = markup.split('<g class="kb-dn"').slice(1).map((x) => mkEl(openTag(x)));
  return {
    paths,
    nodes,
    querySelectorAll(sel) {
      if (sel === 'path.kb-de') return paths.filter((p) => p.attrs.class === 'kb-de');
      if (sel === 'g.kb-dn') return nodes;
      return [];
    },
  };
};
const semantic = (el) => ['stroke', 'marker-start', 'marker-end', 'stroke-dasharray',
  'stroke-dashoffset', 'data-c', 'data-kinds', 'data-sw', 'data-mutual', 'data-f', 'data-t']
  .map((k) => `${k}=${el.getAttribute(k)}`).join('|');

const dom = fakeSVG(svg);
const base = new Map(dom.paths.map((p) => [p, semantic(p)]));
const before = new Map(dom.paths.map((p) => [p, p.getAttribute('stroke-width')]));
const mutDom = dom.paths.filter((p) => p.dataset.mutual === '1');

console.log('悬停高亮（语义不变，只叠加强调）');
kbDepHighlight(dom, '5', true);
ok(mutDom.length === 2 && mutDom.every((p) => p.getAttribute('opacity') === '1'),
  '悬停相互依赖的一端 → 整条双向连线都高亮（两条 path 全部命中）');
// 双色相互依赖是"一条 marker-end、一条 marker-start"（一端一色），
// 两端箭头按**整对**保证，不能要求单条 path 同时具备两端箭头。
ok(mutDom.some((p) => p.getAttribute('marker-end')) &&
  mutDom.some((p) => p.getAttribute('marker-start')), '高亮后相互依赖仍保留两端箭头');
ok(mutDom.every((p) => p.getAttribute('stroke-width') === '2.88'),
  '高亮宽度按各自 data-sw 放大（1.6×1.8=2.88），不是全局统一值');
const mutColors = new Set(mutDom.map((p) => p.getAttribute('stroke')));
ok(mutColors.size === 2, '高亮后两条 path 仍各是各的颜色（双色未被重染成一色）');
ok([...dom.paths].every((p) => semantic(p) === base.get(p)),
  '路径语义属性逐项未变：stroke / 箭头 / dash / data-c / data-kinds / data-sw / data-mutual / 端点');
const others = dom.paths.filter((p) => p.dataset.f !== '5' && p.dataset.t !== '5' && !mutDom.includes(p));
ok(others.length > 0 && others.every((p) => p.getAttribute('stroke-width') === before.get(p)),
  '非命中线宽度保持各自基线（不是统一成 1.2）');
ok(others.every((p) => p.getAttribute('opacity') === '0.3'), '非命中线只降透明度做弱化');
const nodeOf = (id) => dom.nodes.find((g) => g.dataset.n === id);
ok(nodeOf('5').getAttribute('opacity') === '1' && nodeOf('6').getAttribute('opacity') === '1',
  '相互依赖的两端库都被点亮（不在焦点上的另一端也算命中）');
ok(nodeOf('3').getAttribute('opacity') === '0.3' && nodeOf('4').getAttribute('opacity') === '0.3',
  '无直连关系的库被弱化');
kbDepHighlight(dom, '5', false);
ok([...dom.paths].every((p) => p.getAttribute('stroke-width') === p.dataset.sw),
  '取消高亮后每条线回到自己的 data-sw（反复悬停不会抹掉线宽差异）');
ok([...dom.paths].every((p) => p.getAttribute('opacity') === '1'), '取消高亮后线条透明度复位');
ok(nodeOf('4').getAttribute('opacity') === '0.45' && nodeOf('1').getAttribute('opacity') === '1',
  '取消高亮后节点回到各自的挂载态（未挂载仍 0.45）');
kbDepHighlight(dom, '2', true);
const both = dom.paths.filter((p) => p.dataset.f === '2' || p.dataset.t === '2');
ok(both.some((p) => p.dataset.f === '2') && both.some((p) => p.dataset.t === '2') &&
  both.every((p) => p.getAttribute('opacity') === '1'),
  '悬停中间库 → 入边与出边同时高亮（上游、下游各一轮，不向下扩散）');
ok(nodeOf('1').getAttribute('opacity') === '1' && nodeOf('3').getAttribute('opacity') === '1' &&
  nodeOf('5').getAttribute('opacity') === '0.3',
  '命中的只有直连邻居，无关库保持弱化');
kbDepHighlight(dom, '2', false);
ok(dom.paths.every((p) => !p.dataset.mutual && !p.getAttribute('marker-start'))
  || dom.paths.filter((p) => !p.dataset.mutual).every((p) => !p.getAttribute('marker-start')),
  '单向依赖在任何高亮状态下都不会凭空长出 marker-start');

// ---- 真实接口（可选）----
const argv = process.argv.slice(2);
const li = argv.indexOf('--live');
if (li >= 0) {
  const port = Number(argv[li + 1] || 3790);
  // Node 17+ 把 localhost 优先解析成 ::1，而服务只监听 IPv4 时会 ECONNREFUSED，
  // 因此先试 127.0.0.1，失败再回退 ::1。
  const live = (host, retry) => http.get({ host, port, path: '/api/v1/kbases/depend' }, (res) => {
    let buf = '';
    res.on('data', (d) => { buf += d; });
    res.on('end', () => {
      console.log(`真实接口 :${port}/api/v1/kbases/depend`);
      let j = null;
      try { j = JSON.parse(buf); } catch { /* 下面报失败 */ }
      ok(!!(j && j.ok && j.data), '接口返回 ok');
      if (!j || !j.ok || !j.data) { process.exit(1); }
      const d = j.data;
      const out = kbDepGraphSVG(d);
      const c2 = (re) => (out.match(re) || []).length;
      // 互为反向的边会被合并成一条（双向箭头），path 数因此少于 edges 数
      const seen = new Set(), mutPairs = new Set();
      for (const e of d.edges) {
        const k = [String(e.from), String(e.to)].sort().join('<>');
        if (seen.has(k)) mutPairs.add(k); else seen.add(k);
      }
      const multi = d.edges.filter((e) => e.kinds.length >= 2).length;
      ok(c2(/class="kb-de"/g) === d.edges.length - mutPairs.size + multi,
        `path 数 = 边数 - 相互依赖对数 + 多条件附加条（${d.edges.length} - ${mutPairs.size} + ${multi}）`);
      ok(c2(/data-mutual="1"/g) > 0 ? true : mutPairs.size === 0,
        '相互依赖边带 data-mutual');
      ok(c2(/marker-start="url\(#kb-arw-/g) >= mutPairs.size,
        `相互依赖各自带反向箭头（≥${mutPairs.size}）`);
      ok(c2(/class="kb-dn"/g) === d.items.length,
        `每个库各一个节点（${d.items.length}）`);
      const bothEdges = d.edges.filter((e) => e.kinds.length >= 2).length;
      const bothLibs = d.items.filter((i) => i.hasIntent && i.hasScript).length;
      ok(c2(/stroke-dashoffset="8"/g) === bothEdges + bothLibs,
        `相位错开数 == both 边(${bothEdges}) + both 库(${bothLibs})`);
      const known = new Set(Object.values(KB_DEP_COLOR));
      const used = new Set((out.match(/stroke="#[0-9a-f]{6}"/g) || [])
        .map((x) => x.slice(8, 15)));
      ok([...used].every((c) => known.has(c) || c === '#567' || c === '#f2a93b'),
        '只用约定色（+ 默认边框 #567）');
      console.log(`  统计：${JSON.stringify(d.stats)}`);
      console.log(`  判定时间：${(d.basis && d.basis.at) || '-'}  快照：${(d.basis && d.basis.file) || '-'}`);
      finish();
    });
  }).on('error', (e) => {
    if (retry) return live('::1', false);
    ok(false, '接口不可达：' + e.message); finish();
  });
  live('127.0.0.1', true);
} else {
  finish();
}

function finish() {
  console.log(fail ? `\nFAIL ${fail} 项` : '\n全部通过');
  process.exit(fail ? 1 : 0);
}