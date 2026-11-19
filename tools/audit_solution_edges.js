/** 审阅：运行界面所需方案是否齐全、是否连上（node tools/audit_solution_edges.js）。*/
const path = require('path');
const ROOT = path.join(__dirname, '..');
const APP = path.join(ROOT, '前端网页', 'app');
process.chdir(APP);
const ad = require(path.join(APP, 'server', 'kernel-adapter.js'));
const pad = (v, n) => String(v).padEnd(n, ' ');

// 运行图运行界面实际会用到的方案
const NEEDED = [
  ['UiFramePage', 'QaGui --delegate 实参：帧循环+页面渲染'],
  ['UiPageDashOne', '页面树样板（单页）'],
  ['UiPageDashboard', '页面树样板（多控件）'],
  ['UiLoopOnce', '单键自投帧循环（有界）'],
  ['ImGuiStageInit', 'ImGui 阶段：初始化'],
  ['ImGuiStageFrame', 'ImGui 阶段：帧'],
  ['ImGuiStageTeardown', 'ImGui 阶段：收尾'],
  ['ImGuiShellFrame', 'ImGui 外壳帧'],
  ['ImGuiAppDashboard', 'ImGui 应用仪表盘'],
  ['ImGuiDemoTrio', 'ImGui 三控件示例'],
  ['SolutionBootstrap', '自举总方案'],
  ['DbgInspireLoop', '沙盒启发循环'],
];

const cnt = (gr) => (gr && gr.layers ? gr.layers.reduce((a, l) => a + l.length, 0) : 0);

(async () => {
  const d = await ad.listSolutionGraphs();
  const byStem = new Map((d.items || []).map((it) => [it.stem, it]));
  const edges = d.edges || [];

  console.log('[NEED] 运行界面所需方案核对');
  console.log('[NEED] ' + pad('方案', 26) + pad('图1', 5) + pad('图2+', 6) + pad('出边', 5) + pad('入边', 5) + '说明');
  for (const [stem, why] of NEEDED) {
    const it = byStem.get(stem);
    if (!it) { console.log('[NEED] ' + pad(stem, 26) + '—— 缺失！  ' + why); continue; }
    const g = it.g;
    const g1 = g && g.graphs && g.graphs.length ? cnt(g.graphs[0]) : 0;
    const g2 = g && g.graphs ? g.graphs.slice(1).reduce((a, x) => a + cnt(x), 0) : 0;
    const out = edges.filter((e) => e.from === stem).length;
    const inn = edges.filter((e) => e.to === stem).length;
    console.log('[NEED] ' + pad(stem, 26) + pad(g1, 5) + pad(g2, 6) + pad(out, 5) + pad(inn, 5) + why);
  }

  console.log('');
  console.log('[NEED] 全部 Ui* 方案');
  for (const it of d.items || []) {
    if (!/^Ui/i.test(it.stem)) continue;
    const g = it.g;
    const g1 = g && g.graphs && g.graphs.length ? cnt(g.graphs[0]) : 0;
    const g2 = g && g.graphs ? g.graphs.slice(1).reduce((a, x) => a + cnt(x), 0) : 0;
    const out = edges.filter((e) => e.from === it.stem).length;
    const inn = edges.filter((e) => e.to === it.stem).length;
    console.log('[NEED] ' + pad(it.stem, 26) + pad('图1=' + g1, 10) + pad('图2=' + g2, 10) + pad('出=' + out, 7) + '入=' + inn);
  }

  console.log('');
  console.log('[NEED] 图1为空（不能被任务键触发）的方案');
  for (const it of d.items || []) {
    const g = it.g;
    if (!g || !g.graphs || !g.graphs.length) continue;
    if (cnt(g.graphs[0]) === 0) {
      const g2 = g.graphs.slice(1).reduce((a, x) => a + cnt(x), 0);
      console.log('[NEED] ' + pad(it.stem, 30) + '图2+=' + g2);
    }
  }
})().catch((e) => { console.error('[NEED] FAIL', e && e.stack || e); process.exit(1); });