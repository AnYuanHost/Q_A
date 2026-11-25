// 回归：检索**不得妨碍视图自由活动**。
// 断言：
//   1) 输入关键词（不按回车）→ 命中高亮更新，但视口 (s,tx,ty) 一字不变；
//   2) 用户拖动/缩放后再次输入 → 视口仍不变（不被拉回第一个命中）；
//   3) 回车/↑↓ 才定位，且"当前框已完整可见"时连定位也不动视口；
//   4) 无匹配 / 清空 → 只改高亮，视口不变（不再 refit）；
//   5) 强制"移动到不可见的目标"时，视口确实会变（定位能力没被削弱）。
// 用法: node tools/test_sol_overview_viewport.mjs
import fs from 'node:fs';
import path from 'node:path';
import vm from 'node:vm';

const ROOT = path.resolve(path.dirname(new URL(import.meta.url).pathname.replace(/^\/([A-Za-z]:)/, '$1')), '..');
const code = fs.readFileSync(path.join(ROOT, '前端网页/app/web/js/solution-overview.js'), 'utf8');

// 记录最近一次 setTransform 的视口（世界→输出：x*s+tx, y*s+ty）
const rec = { s: null, tx: null, ty: null };
function mkCtx() {
  return new Proxy({}, {
    get(_t, k) {
      if (k === 'setTransform') {
        return (a, b, c, d, e, f) => { rec.s = a; rec.tx = e; rec.ty = f; };
      }
      if (k === 'measureText') return () => ({ width: 40 });
      return () => {};
    },
    set() { return true; },
  });
}
const VW = 1200, VH = 800;
const canvas = {
  clientWidth: VW, clientHeight: VH, style: {},
  getContext: () => mkCtx(),
  getBoundingClientRect: () => ({ left: 0, top: 0, width: VW, height: VH }),
  addEventListener: () => {}, removeEventListener: () => {},
};
const sb = {
  window: { addEventListener: () => {}, removeEventListener: () => {}, devicePixelRatio: 1 },
  document: { createElement: () => ({ width: 0, height: 0, getContext: () => mkCtx() }) },
  // rAF 桩必须同步执行，否则 schedule() 排的帧不跑，读不到 setTransform
  requestAnimationFrame: (fn) => { try { fn(0); } catch (e) { /* 绘制桩异常忽略 */ } return 0; },
  cancelAnimationFrame: () => {},
  devicePixelRatio: 1, console,
};
const ctxv = vm.createContext(sb);
vm.runInContext(code, ctxv);
const SO = sb.window.SolutionOverview;

async function loadData() {
  const snap = process.env.OV_SNAPSHOT;
  if (snap) return JSON.parse(fs.readFileSync(snap, 'utf8'));
  const res = await fetch(process.env.OV_URL || 'http://127.0.0.1:3789/api/v1/solutions/graphs');
  const j = await res.json();
  if (!j || j.ok === false || !j.data) throw new Error('graphs API 不可用');
  return j.data;
}
const data = await loadData();
const inst = SO.mount(canvas, data, {});

let fail = 0;
const snapView = () => ({ s: rec.s, tx: rec.tx, ty: rec.ty });
const same = (a, b) => a.s === b.s && a.tx === b.tx && a.ty === b.ty;
const check = (name, cond, extra) => {
  if (!cond) { fail++; console.error(`  [FAIL] ${name}${extra ? ' — ' + extra : ''}`); }
  else console.log(`  [PASS] ${name}`);
};

// ---- 1) 输入不移动视口 ----
inst.refit();
const v0 = snapView();
check('初始视口已渲染', v0.s != null, JSON.stringify(v0));
const r1 = inst.search('Paradigm');           // 不传 reveal
const v1 = snapView();
check('输入关键词后命中 >0', r1.total > 0, `total=${r1.total}`);
check('输入关键词**不移动视口**', same(v0, v1), `${JSON.stringify(v0)} -> ${JSON.stringify(v1)}`);
check('命中集合已更新（高亮可用）', inst.searchState().total === r1.total);

// ---- 2) 用户拖动/缩放后再输入，视口仍不动 ----
// 模拟用户拖动 + 滚轮缩放：直接经 setView 改，再输入
inst.setView(0.42, -130, -270);
const vUser = snapView();
check('用户视角已生效', Math.abs(vUser.s - 0.42) < 1e-9, JSON.stringify(vUser));
inst.search('Case');
const v2 = snapView();
check('用户拖动后继续输入**不拉回视口**', same(vUser, v2),
  `${JSON.stringify(vUser)} -> ${JSON.stringify(v2)}`);

// ---- 3) 回车定位：目标已可见时不动视口 ----
const hits = inst.search('ParadigmSyllogismCaseView', { reveal: true }).hits;
check('reveal 定位后当前项正确', inst.searchState().current === 'ParadigmSyllogismCaseView',
  String(inst.searchState().current));

// 3a) 目标**已完整可见** → onlyIfOffscreen 必须保持视口不动
const visibleNow = (it, v) => {
  const cx = it.x * v.s + v.tx, cy = it.y * v.s + v.ty;
  return cx - it.boxW * v.s / 2 >= 24 && cx + it.boxW * v.s / 2 <= VW - 24
    && cy - it.boxH * v.s / 2 >= 24 && cy + it.boxH * v.s / 2 <= VH - 24;
};
{
  const stA = inst.searchState();
  const itA = inst.scene.byStem.get(stA.current);
  const vA = snapView();
  check('前置：定位后当前框确实完整可见', visibleNow(itA, vA), JSON.stringify(vA));
  // 命中里 >=2 时，nextHit 会换框；这里把 cur 归零再问"当前框已可见时是否动视口"
  inst.gotoHit(stA.index, { onlyIfOffscreen: true });
  check('当前框已可见时 onlyIfOffscreen **不动视口**', same(vA, snapView()),
    `${JSON.stringify(vA)} -> ${JSON.stringify(snapView())}`);
}

// 3b) 目标**原本不可见** → 必须移动（定位能力不能被 onlyIfOffscreen 削弱）
{
  const stB = inst.searchState();
  if (stB.total > 1) {
    const vB = snapView();
    inst.nextHit(1, { onlyIfOffscreen: true });
    const stC = inst.searchState();
    const itC = inst.scene.byStem.get(stC.current);
    if (!visibleNow(itC, vB)) {
      check('目标原本不可见 → onlyIfOffscreen 仍会移动视口', !same(vB, snapView()),
        `${JSON.stringify(vB)} -> ${JSON.stringify(snapView())}`);
    } else {
      check('目标原本可见 → 不动视口', same(vB, snapView()), 'visible-before');
    }
  } else {
    check('单命中场景跳过 3b', true);
  }
}

// ---- 4) 无匹配 / 清空：只改高亮，视口不变 ----
const vBeforeMiss = snapView();
const rMiss = inst.search('zzz_no_such_zzz_zzz');
check('无匹配 total=0', rMiss.total === 0);
check('无匹配**不移动视口**', same(vBeforeMiss, snapView()),
  `${JSON.stringify(vBeforeMiss)} -> ${JSON.stringify(snapView())}`);
inst.clearSearch();
check('清空**不移动视口**', same(vBeforeMiss, snapView()),
  `${JSON.stringify(vBeforeMiss)} -> ${JSON.stringify(snapView())}`);

// ---- 5) 定位能力未被削弱：目标不可见时确实会移动 ----
inst.refit();
const vFit = snapView();
// 找一个离当前视口很远的框，强制 reveal 定位
inst.search('ParadigmSyllogismCaseReport', { reveal: true });
const stR = inst.searchState();
const itR = inst.scene.byStem.get(stR.current);
const vR = snapView();
check('reveal 后目标存在于场景', !!itR, String(stR.current));
const cx = itR.x * vR.s + vR.tx, cy = itR.y * vR.s + vR.ty;
check('reveal 把目标居中到画布中心',
  Math.abs(cx - VW / 2) < 2 && Math.abs(cy - VH / 2) < 2,
  `(${cx.toFixed(1)},${cy.toFixed(1)}) vs (${VW / 2},${VH / 2})`);
check('reveal 确实改变了视口（定位能力仍在）', !same(vFit, vR));

console.log(fail === 0 ? '\nSOL_OVERVIEW_VIEWPORT: PASS' : `\nSOL_OVERVIEW_VIEWPORT: FAIL (${fail})`);
process.exit(fail === 0 ? 0 : 1);