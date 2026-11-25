// 回归：孤岛方案（无替换关系）也必须可检索、可定位。
//
// 背景：早期实现把孤岛只计入 hiddenCount 而从不给坐标，于是
//   · 检索能"命中"（在 scene.items 里）却定位不了（x/y 是 undefined）；
//   · 画面上完全不存在（192 个方案里 70 个受影响，含自指的
//     ServiceInspectContexts）。
// 现在孤岛在依赖图下方排成网格带：真实绘制、可点击、可检索定位。
//
// 用法: node tools/test_sol_overview_isolated.mjs
import fs from 'node:fs';
import path from 'node:path';
import vm from 'node:vm';

const ROOT = path.resolve(path.dirname(new URL(import.meta.url).pathname.replace(/^\/([A-Za-z]:)/, '$1')), '..');
const code = fs.readFileSync(path.join(ROOT, '前端网页/app/web/js/solution-overview.js'), 'utf8');

const rec = { s: null, tx: null, ty: null };
function mkCtx() {
  return new Proxy({}, {
    get(_t, k) {
      if (k === 'setTransform') return (a, b, c, d, e, f) => { rec.s = a; rec.tx = e; rec.ty = f; };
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
  requestAnimationFrame: (fn) => { try { fn(0); } catch (e) {} return 0; },
  cancelAnimationFrame: () => {}, devicePixelRatio: 1, console,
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
const scene = inst.scene;

let fail = 0;
const check = (name, cond, extra) => {
  if (!cond) { fail++; console.error(`  [FAIL] ${name}${extra ? ' — ' + extra : ''}`); }
  else console.log(`  [PASS] ${name}`);
};

// 1) 每个方案都有可用坐标（这是"能画、能定位"的前提）
const noPos = scene.items.filter((it) => typeof it.x !== 'number' || typeof it.y !== 'number'
  || !Number.isFinite(it.x) || !Number.isFinite(it.y));
check('所有方案都有有限坐标', noPos.length === 0,
  noPos.length ? `${noPos.length} 个无坐标：${noPos.slice(0, 5).map((x) => x.stem)}` : '');
check('方案总数与 API 一致', scene.items.length === (data.items || []).length,
  `${scene.items.length} vs ${(data.items || []).length}`);

// 2) 孤岛带：数量、标记、位置在依赖图下方
const aloneItems = scene.items.filter((it) => it.alone);
check('存在孤岛方案', aloneItems.length > 0, `alone=${aloneItems.length}`);
check('孤岛计数与 core.aloneCount 一致', aloneItems.length === scene.core.aloneCount,
  `${aloneItems.length} vs ${scene.core.aloneCount}`);
check('孤岛有分界线', scene.dividerY != null, String(scene.dividerY));
check('hiddenCount 归零（口径：孤岛已画出，不再算隐藏）', scene.hiddenCount === 0,
  String(scene.hiddenCount));
const aboveDivider = aloneItems.every((it) => it.y - it.boxH / 2 > scene.dividerY);
check('孤岛全部排在分界线下方（不压依赖图）', aboveDivider);
const linkedBelow = scene.items.filter((it) => !it.alone).every((it) => it.y + it.boxH / 2 < scene.dividerY);
check('依赖图方案全部在分界线上方', linkedBelow);

// 3) 孤岛之间不重叠（网格排布正确）
{
  let overlap = null;
  for (let i = 0; i < aloneItems.length && !overlap; i++) {
    for (let j = i + 1; j < aloneItems.length; j++) {
      const a = aloneItems[i], b = aloneItems[j];
      const ox = Math.abs(a.x - b.x) < (a.boxW + b.boxW) / 2 - 1;
      const oy = Math.abs(a.y - b.y) < (a.boxH + b.boxH) / 2 - 1;
      if (ox && oy) { overlap = [a.stem, b.stem]; break; }
    }
  }
  check('孤岛之间互不重叠', overlap === null, overlap ? overlap.join(' / ') : '');
}

// 4) 关键：**每一个**孤岛都要可命中且可定位（不写死具体方案名）
//    早期这里断言 ServiceInspectContexts，但那是孤儿脚本，已按审阅结论删除
//    （对应功能由 C++ Map inspect.contexts 直连实现）。改成从场景动态取第一个
//    孤岛，避免测试与具体方案名耦合——否则删/改任一方案就会误报失败。
{
  const sample = aloneItems[0];
  check('存在可用于定位断言的孤岛样例', !!sample);
  if (sample) {
    const r = inst.search(sample.stem);
    check(`${sample.stem} 可被检索命中`, r.total >= 1, `total=${r.total}`);
    check(`${sample.stem} 是当前命中项`, inst.searchState().current === sample.stem,
      String(inst.searchState().current));
    inst.search(sample.stem, { reveal: true });
    const it = scene.byStem.get(sample.stem);
    const cx = it.x * rec.s + rec.tx, cy = it.y * rec.s + rec.ty;
    check(`${sample.stem} 定位后精确居中`,
      Math.abs(cx - VW / 2) < 2 && Math.abs(cy - VH / 2) < 2,
      `(${cx.toFixed(1)},${cy.toFixed(1)}) vs (${VW / 2},${VH / 2})`);
  }
}

// 5) 每一个孤岛都可检索命中（不是个别能、别的不能）
{
  const missed = [];
  for (const it of aloneItems) {
    const r = inst.search(it.stem);
    if (r.total === 0 || !r.hits.includes(it.stem)) missed.push(it.stem);
  }
  check('全部孤岛方案均可检索命中', missed.length === 0,
    missed.length ? `${missed.length} 个漏检：${missed.slice(0, 5)}` : '');
}

// 6) 孤岛不被画关系线（口径：它们没有任何关系）
{
  const aloneSet = new Set(aloneItems.map((x) => x.stem));
  const touched = [];
  for (const e of (scene.edges || [])) {
    if (aloneSet.has(e.from) || aloneSet.has(e.to)) touched.push(`${e.from}->${e.to}`);
  }
  check('孤岛不参与任何关系线', touched.length === 0,
    touched.length ? touched.slice(0, 3).join(',') : '');
}

console.log(fail === 0 ? '\nSOL_OVERVIEW_ISOLATED: PASS' : `\nSOL_OVERVIEW_ISOLATED: FAIL (${fail})`);
process.exit(fail === 0 ? 0 : 1);