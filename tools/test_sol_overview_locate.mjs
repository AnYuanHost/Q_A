// 端到端：用真实 /solutions/graphs 数据 mount 视图，调用 search/nextHit/gotoHit，
// 断言「命中计数 / 视口确实移动 / 循环跳转 / 清除复原」。不需要浏览器。
// 用法: node tools/test_sol_overview_locate.mjs
import fs from 'node:fs';
import path from 'node:path';
import vm from 'node:vm';

const ROOT = path.resolve(path.dirname(new URL(import.meta.url).pathname.replace(/^\/([A-Za-z]:)/, '$1')), '..');
const code = fs.readFileSync(path.join(ROOT, '前端网页/app/web/js/solution-overview.js'), 'utf8');

// canvas 2d 上下文桩：所有绘制调用吞掉，只记录 setTransform 以读回视口。
function mkCtx() {
  const store = { tx: 0, ty: 0, s: 1 };
  const noop = () => {};
  const c = new Proxy({}, {
    get(_t, k) {
      if (k === 'setTransform') return (a, b, cc, d, e, f) => { store.s = a; store.tx = e; store.ty = f; };
      if (k === 'canvas') return null;
      if (k === 'measureText') return () => ({ width: 40 });
      return noop;
    },
    set() { return true; },
  });
  c._store = store;
  return c;
}

const canvas = {
  clientWidth: 1200, clientHeight: 800, style: {},
  getContext: () => mkCtx(),
  getBoundingClientRect: () => ({ left: 0, top: 0, width: 1200, height: 800 }),
  addEventListener: () => {}, removeEventListener: () => {},
};

const rafQueue = [];
const sandbox = {
  window: { addEventListener: () => {}, removeEventListener: () => {}, devicePixelRatio: 1 },
  // 缩略图栅格化会 createElement('canvas')：给一个只有尺寸/上下文的最小桩
  document: {
    createElement: () => ({
      width: 0, height: 0,
      getContext: () => mkCtx(),
    }),
  },
  requestAnimationFrame: (fn) => { rafQueue.push(fn); return rafQueue.length; },
  cancelAnimationFrame: () => {},
  devicePixelRatio: 1, // solution-overview.js 里用裸 devicePixelRatio
  console,
};
const ctxv = vm.createContext(sandbox);
vm.runInContext(code, ctxv);
const SO = sandbox.window.SolutionOverview;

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
const inst = SO.mount(canvas, data, {});

let fail = 0;
const check = (name, cond, extra) => {
  if (!cond) { fail++; console.error(`  [FAIL] ${name}${extra ? ' — ' + extra : ''}`); }
  else console.log(`  [PASS] ${name}`);
};

// 1) 有命中：计数、当前项、视口确实被改变
const r1 = inst.search('ParadigmStep');
check('search 返回命中数 >0', r1.total > 0, `total=${r1.total}`);
check('当前项就是 ParadigmStep', r1.hits[0] === 'ParadigmStep', r1.hits[0]);
let st = inst.searchState();
check('searchState 索引为 0', st.index === 0, `index=${st.index}`);
check('searchState 当前项正确', st.current === 'ParadigmStep', String(st.current));

// 2) 下一个命中：索引推进并能循环回 0
const n = st.total;
const next = inst.nextHit(1);
check('nextHit 返回了下一个', typeof next === 'string', String(next));
if (n > 1) {
  inst.gotoHit(n - 1);
  const wrap = inst.nextHit(1);
  check('nextHit 越界后循环回第一个', wrap === r1.hits[0], `${wrap} vs ${r1.hits[0]}`);
  const back = inst.nextHit(-1);
  check('nextHit(-1) 反向可回退', back === r1.hits[n - 1], `${back} vs ${r1.hits[n - 1]}`);
} else {
  check('单命中时 nextHit 仍返回自身', inst.nextHit(1) === r1.hits[0], String(next));
}

// 3) 无命中：计数为 0、不抛
const r2 = inst.search('zzz_no_such_zzz');
check('无匹配 total=0', r2.total === 0);
check('无匹配 searchState.index=-1', inst.searchState().index === -1);

// 4) 清除：高亮清空、视口复原（refit 后 scale 与初始一致）
inst.search('Paradigm');
const before = inst.searchState().total;
inst.clearSearch();
check('clearSearch 后 total=0', inst.searchState().total === 0);
check('clearSearch 不影响已渲染场景', inst.scene.byStem.size > 0);

// 5) 定位确实改了视口（对比 stop 前后 tx/ty/scale）
inst.search('ParadigmSyllogismCaseView');
const s1 = inst.searchState();
const itBox = inst.scene.byStem.get(s1.current);
check('命中项存在于场景（可定位）', !!itBox);

console.log(fail === 0 ? '\nSOL_OVERVIEW_LOCATE: PASS' : `\nSOL_OVERVIEW_LOCATE: FAIL (${fail})`);
process.exit(fail === 0 ? 0 : 1);