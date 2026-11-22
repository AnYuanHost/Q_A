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
const { kbDepGraphSVG, KB_DEP_COLOR } = new Function('esc',
  `${src.slice(start, end)}; return { kbDepGraphSVG, KB_DEP_COLOR };`)(esc);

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
];
const edges = [
  { from: 1, to: 2, kinds: ['intent', 'script'], intentCount: 3, scriptCount: 2, registered: true },
  { from: 2, to: 3, kinds: ['intent'], intentCount: 5, scriptCount: 0, registered: false },
  { from: 3, to: 3, kinds: ['script'], intentCount: 0, scriptCount: 1, registered: false },
  { from: 4, to: 2, kinds: [], intentCount: 0, scriptCount: 0, registered: true },
];
const svg = kbDepGraphSVG({ items, edges, available: true, stats: {}, basis: {} });
const count = (re) => (svg.match(re) || []).length;

console.log('合成用例');
ok(count(/class="kb-de"/g) === 5, 'both 边画两条 path，其余各一条（共 5）');
ok(count(/stroke-dashoffset="8"/g) === 2, 'both 边 + both 库 各有 1 处相位错开（共 2）');
ok(svg.includes(`stroke="${KB_DEP_COLOR.intent}"`) && svg.includes(`stroke="${KB_DEP_COLOR.script}"`),
  '两类条件各用自己的颜色');
ok(count(/stroke-dasharray="3 4"/g) === 1, '仅登记依赖 → 灰虚线（1 条）');
ok(svg.includes(`data-c="${KB_DEP_COLOR.registered}"`), '仅登记边带原色标记（悬停可恢复）');
ok(count(/kb-arw-[isr]\b/g) >= 3, '三种箭头 marker 均已定义并被引用');

// ---- 真实接口（可选）----
const argv = process.argv.slice(2);
const li = argv.indexOf('--live');
if (li >= 0) {
  const port = Number(argv[li + 1] || 3790);
  http.get({ host: 'localhost', port, path: '/api/v1/kbases/depend' }, (res) => {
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
      ok(c2(/class="kb-de"/g) === d.edges.length,
        `每条边各一条 path（${d.edges.length}）`);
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
  }).on('error', (e) => { ok(false, '接口不可达：' + e.message); finish(); });
} else {
  finish();
}

function finish() {
  console.log(fail ? `\nFAIL ${fail} 项` : '\n全部通过');
  process.exit(fail ? 1 : 0);
}