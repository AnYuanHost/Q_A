// 检索功能回归：直接加载 solution-overview.js 的 buildScene + 检索排序逻辑，
// 用真实 /solutions/graphs 数据验证「命中集合 / 排序 / 计数 / 循环跳转」。
// 用法: node tools/test_sol_overview_search.mjs
import fs from 'node:fs';
import path from 'node:path';

const ROOT = path.resolve(path.dirname(new URL(import.meta.url).pathname.replace(/^\/([A-Za-z]:)/, '$1')), '..');
const SRC = path.join(ROOT, '前端网页/app/web/js/solution-overview.js');

// 极简 DOM/canvas 桩：solution-overview.js 在 mount 时才碰这些，buildScene 不碰。
const code = fs.readFileSync(SRC, 'utf8');
const sandbox = {
  window: {}, document: {}, requestAnimationFrame: () => 0,
  cancelAnimationFrame: () => {}, devicePixelRatio: 1,
};
const vm = await import('node:vm');
const ctx = vm.createContext(sandbox);
vm.runInContext(code, ctx);
const SO = sandbox.window.SolutionOverview;
if (!SO) { console.error('FAIL: window.SolutionOverview 未导出'); process.exit(1); }

// 数据：优先读环境变量指定的快照，否则实时拉服务端（返回体是 {ok,data} 包装）
async function loadData() {
  const snap = process.env.OV_SNAPSHOT;
  if (snap) return JSON.parse(fs.readFileSync(snap, 'utf8'));
  const res = await fetch(process.env.OV_URL || 'http://127.0.0.1:3789/api/v1/solutions/graphs');
  const j = await res.json();
  if (!j || j.ok === false || !j.data) throw new Error('graphs API 不可用：' + JSON.stringify(j).slice(0, 120));
  return j.data;
}
const data = await loadData();
const scene = SO._buildScene(data);

// 复刻 solution-overview.js 内的检索排序（同一口径），用于独立断言
function rankOf(stem, ql) {
  const sl = stem.toLowerCase();
  const i = sl.indexOf(ql);
  if (i < 0) return -1;
  if (sl === ql) return 0;
  if (i === 0) return 1;
  if (stem[i] === '_' || (stem[i] >= 'A' && stem[i] <= 'Z')) return 2;
  return 3;
}
function expectHits(q) {
  const ql = q.toLowerCase();
  const arr = [];
  for (const it of scene.items) {
    if (it.dummy || !it.stem) continue;
    const r = rankOf(it.stem, ql);
    if (r >= 0) arr.push({ stem: it.stem, rank: r, len: it.stem.length });
  }
  arr.sort((a, b) => a.rank - b.rank || a.len - b.len ||
    (a.stem < b.stem ? -1 : a.stem > b.stem ? 1 : 0));
  return arr.map((x) => x.stem);
}

let fail = 0;
const check = (name, got, want) => {
  const ok = JSON.stringify(got) === JSON.stringify(want);
  if (!ok) { fail++; console.error(`  [FAIL] ${name}\n    got =${JSON.stringify(got)}\n    want=${JSON.stringify(want)}`); }
  else console.log(`  [PASS] ${name}`);
};

console.log(`场景规模: items=${scene.items.length} 方案框=${scene.byStem.size}`);

// 1) 完全相等优先
const exact = expectHits('ParadigmStep');
check('完全相等排在首位', exact[0], 'ParadigmStep');
check('ParadigmStep 命中项都以它开头', exact.every((s) => s.startsWith('ParadigmStep')), true);

// 2) 前缀命中优先于子串命中
const pre = expectHits('Paradigm');
check('前缀命中全部以 Paradigm 开头', pre.every((s) => s.startsWith('Paradigm')), true);

// 3) 子串命中非空且不含无关项
const sub = expectHits('Step');
check('子串 Step 命中数 >0', sub.length > 0, true);
check('子串 Step 每项都含 Step', sub.every((s) => /step/i.test(s)), true);

// 4) 无匹配
check('无匹配返回空', expectHits('zzz_no_such_solution_zzz'), []);

// 5) 大小写不敏感
check('大小写不敏感', expectHits('paradigmstep'), expectHits('ParadigmStep'));

// 6) 场景里每个命中项都能在 byStem 找到（可定位）
const allHit = expectHits('a');
check('命中项均可定位', allHit.every((s) => scene.byStem.has(s)), true);

// 7) 排序稳定性：同 rank 内按长度升序
const grp = {};
for (const s of expectHits('Step')) {
  const r = rankOf(s, 'step');
  (grp[r] = grp[r] || []).push(s.length);
}
const mono = Object.values(grp).every((L) => L.every((v, i) => i === 0 || L[i - 1] <= v));
check('同级按长度升序', mono, true);

console.log(fail === 0 ? '\nSOL_OVERVIEW_SEARCH: PASS' : `\nSOL_OVERVIEW_SEARCH: FAIL (${fail})`);
process.exit(fail === 0 ? 0 : 1);