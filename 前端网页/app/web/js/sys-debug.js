/**
 * 系统调试工作区（对齐 SandboxDebug_KRS + DebugSuite_KRS + 28 个 <Domain>_Debug_KRS）：
 *
 * 核心能力：
 *   1. 调试知识库 · 解决方案群全景导航（28 个专属调试库 → 解决方案群拓扑卡片 → 检验案例一键快跑/单步/真桩对比/整群回归）
 *   2. 统一八段式沙盒调试链路（布防 → 子图替换布桩/真子方案路由 → 具名绑参投递 → 单步/快跑泵进 → 流图与变量观测 → 闭环断言）
 *   3. 逐轮执行时间轴回放（断言快跑与交互步进均自动记录每一轮流图、语境变量活值与模拟原语轨迹，支持任意回退/拖动对比）
 *   4. 「全桩模拟 vs 全真子方案」一键对比运行，以及批量检验报告点击即时回放现场流图。
 */
(function () {
  'use strict';

  const esc = (s) => String(s == null ? '' : s)
    .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;');

  const st = {
    ready: false,
    sandboxId: 'dbg',
    connecting: false,
    started: false,
    playing: false,
    stepping: false,
    batchRunning: false,
    compareRunning: false,
    attach: 0,
    step: 0,
    finished: false,
    qflow: null,
    vars: [],
    varLastGood: {},
    simTrace: [],
    frames: [],        // [{ round, finished, inflight, qflow, vars, varLastGoodSnapshot, simTrace }]
    frameCursor: -1,   // -1 = 最新帧；0..frames.length-1 = 回放指定轮
    caseReport: null,
    compareReport: null, // { caseId, parentStem, stubbed: {...}, real: {...}, activeView: 'stubbed'|'real' }
    batchReport: null,
    kbPassBadges: {},  // { [kbId]: { passed, total, ok } }
    groupPassBadges: {}, // { [groupId]: { passed, total, ok } }
    solution: '',
    log: [],

    // 目录、解决方案群全景与当前目标状态
    targetMode: 'case', // 'case' | 'entry' | 'solution'
    catalogLoaded: false,
    debugLibs: [],
    debugSuites: [],   // 来自 DebugSuite_KRS / debug-suites.json 的 28 库解决方案群结构
    suiteMeta: null,
    suiteCategory: 'ALL',
    suiteSearch: '',
    activeSuiteKb: 'Calc_Debug_KRS',
    cases: [],
    stubsByTask: {},
    solutions: [],
    entries: [],
    selectedKb: 'ALL',
    selectedCaseId: '',
    selectedEntry: '',
    selectedSol: '',
    solFilter: '',
    inspection: null,

    // 当前表单配置（参数 / 子图替换桩 / 断言）
    argValues: {},
    extraArgsText: '',
    stubConfigs: {},
    expectText: '',
    rounds: 36,
  };

  const entryTargets = new Map();

  const $ = (s, r = document) => r.querySelector(s);
  const call = (cmd, args) => window.QAPluginHost.call('sandbox', cmd, args || {});
  const status = (msg) => window.QAPluginHost.status(msg);
  const root = () => $('#sysdbg-root');

  function note(msg, data) {
    const line = '[' + new Date().toLocaleTimeString() + '] ' + msg +
      (data == null ? '' : '\n' + JSON.stringify(data, null, 2));
    st.log.unshift(line);
    st.log = st.log.slice(0, 80);
    const el = $('#sysdbg-log');
    if (el) el.textContent = st.log.join('\n\n');
  }

  function isCasePayloadOk(p) {
    if (!p || typeof p !== 'object') return false;
    const okFlag = p.ok === true || (p.ok === undefined && Number(p.code) === 1);
    const converged = !!p.finished || !!p.expectSeen;
    return okFlag && converged && Number(p.failed || 0) === 0 && Number(p.stubFailed || 0) === 0;
  }

  function parseKvPairs(text) {
    const out = {};
    const raw = String(text || '').trim();
    if (!raw) return out;
    for (const part of raw.split(/[,;\n]+/)) {
      const s = part.trim();
      if (!s) continue;
      const eq = s.indexOf('=');
      if (eq <= 0) continue;
      const k = s.slice(0, eq).trim();
      const vStr = s.slice(eq + 1).trim();
      if (!k || !vStr) continue;
      if (/^(true|false)$/i.test(vStr)) out[k] = /^true$/i.test(vStr) ? 1 : 0;
      else if (/^-?\d+$/.test(vStr)) out[k] = Number(vStr) >>> 0;
    }
    return out;
  }

  function formatKvPairs(obj) {
    if (!obj || typeof obj !== 'object') return '';
    return Object.entries(obj).map(([k, v]) => `${k}=${v}`).join(', ');
  }

  function collectActiveArgs() {
    const out = {};
    const params = (st.inspection && Array.isArray(st.inspection.inputParams))
      ? st.inspection.inputParams : [];
    for (const p of params) {
      if (Object.prototype.hasOwnProperty.call(st.argValues, p.name)) {
        const v = st.argValues[p.name];
        if (v !== '' && v != null) {
          out[p.name] = p.paramKind === 'bool' ? (v ? true : false) : (Number(v) >>> 0);
        }
      }
    }
    for (const [k, v] of Object.entries(st.argValues)) {
      if (!Object.prototype.hasOwnProperty.call(out, k) && v !== '' && v != null) {
        out[k] = typeof v === 'boolean' ? v : (Number(v) >>> 0);
      }
    }
    const extra = parseKvPairs(st.extraArgsText);
    for (const [k, v] of Object.entries(extra)) out[k] = v;
    return out;
  }

  function collectActiveStubs(forceAllOff) {
    if (forceAllOff) return {};
    const out = {};
    for (const [taskKey, cfg] of Object.entries(st.stubConfigs)) {
      if (!cfg || !cfg.enabled) continue;
      const stem = (cfg.stem || (taskKey + '_DbgReplace')).trim();
      const outTrim = String(cfg.outText == null ? '' : cfg.outText).trim();
      if (outTrim !== '' && (/^-?\d+$/.test(outTrim) || /^(true|false)$/i.test(outTrim))) {
        const spec = { stem };
        if (/^(true|false)$/i.test(outTrim)) {
          spec.out = /^true$/i.test(outTrim);
          spec.isBool = 1;
        } else {
          spec.out = Number(outTrim) >>> 0;
          if (cfg.isBool) spec.isBool = 1;
        }
        if (cfg.set && typeof cfg.set === 'object' && Object.keys(cfg.set).length) {
          spec.set = cfg.set;
        }
        out[taskKey] = spec;
      } else if (cfg.set && typeof cfg.set === 'object' && Object.keys(cfg.set).length) {
        out[taskKey] = { stem, set: cfg.set };
      } else {
        out[taskKey] = stem;
      }
    }
    return out;
  }

  function resolveCurrentTarget() {
    if (st.targetMode === 'case') {
      const c = st.cases.find((x) => x.id === st.selectedCaseId);
      if (c) return { name: c.name, stem: c.stem, caseObj: c };
    } else if (st.targetMode === 'entry') {
      const raw = st.selectedEntry || '';
      const key = entryTargets.get(raw) || raw;
      const stemEl = $('#sysdbg-stem');
      const customStem = stemEl && stemEl.value ? stemEl.value.trim() : '';
      if (key) return { name: key, stem: customStem || key, caseObj: null };
    } else {
      const raw = st.selectedSol || '';
      const insp = st.inspection;
      if (raw) {
        if (insp && insp.stem === raw && insp.isSource && insp.sourceTarget) {
          return { name: insp.sourceTarget, stem: insp.answerStem || insp.sourceTarget, caseObj: null };
        }
        return { name: (insp && insp.taskName) || raw, stem: raw, caseObj: null };
      }
    }
    return { name: '', stem: '', caseObj: null };
  }

  async function ensureSandbox() {
    try {
      const r = await call('list', {});
      const one = (r.sandboxes || []).find((x) => x.id === st.sandboxId);
      if (!one) await call('create', { id: st.sandboxId });
      const now = (r.sandboxes || []).find((x) => x.id === st.sandboxId);
      if (!now || !now.running) await call('start', { id: st.sandboxId });
      return true;
    } catch (e) {
      note('sandbox ensure → fail', String(e.message || e));
      status('沙盒不可用：' + (e.message || e));
      return false;
    }
  }

  async function recycleSandboxDaemon() {
    try {
      await call('stop', { id: st.sandboxId });
      await call('start', { id: st.sandboxId });
      st.started = false;
    } catch (e) {
      note('sandbox recycle → warn', String(e.message || e));
    }
  }

  function buildFallbackSuitesFromCatalog(debugLibs, cases, stubsByTask) {
    return (debugLibs || []).map((d) => {
      const kbCases = (cases || []).filter((c) => c.owner === d.dir);
      const byStem = new Map();
      for (const c of kbCases) {
        const p = c.stem || c.name || 'Default';
        if (!byStem.has(p)) byStem.set(p, []);
        byStem.get(p).push(c);
      }
      const kbStubs = Object.values(stubsByTask || {}).filter((s) => s.debugKbDir === d.dir);
      const groups = Array.from(byStem.entries()).map(([pStem, gCases]) => {
        const stubKeys = new Set();
        gCases.forEach((c) => Object.keys(c.stubs || {}).forEach((k) => stubKeys.add(k)));
        return {
          groupId: `${d.dir}::${pStem}`,
          debugKBId: d.dir,
          debugKBName: d.name,
          title: `${pStem} 解决方案群`,
          patternTag: gCases.length > 1 ? '多分支筛选派发' : '单层父子拆分',
          entryStem: pStem,
          parentStem: pStem,
          ownerKBId: (d.targetDirs && d.targetDirs[0]) || d.dir,
          parentSolutionSI: 0,
          taskSummary: `检验 ${pStem} 父方案拆分为子任务与替换桩收敛正确性。`,
          atomicMaps: [],
          heuristicSlots: Array.from(stubKeys).map((tk) => ({
            taskKey: tk,
            state: 'Untractable',
            stubStem: (stubsByTask[tk] && stubsByTask[tk].stem) || (tk + '_DbgReplace'),
            simMap: d.simMap,
            hasStub: true,
          })),
          stubStems: Array.from(stubKeys).map((tk) => (stubsByTask[tk] && stubsByTask[tk].stem) || (tk + '_DbgReplace')),
          cases: gCases.map((c) => ({
            id: c.id,
            owner: d.dir,
            name: c.name,
            stem: c.stem,
            parentStem: pStem,
            rounds: c.rounds || 36,
            args: c.args || {},
            stubs: c.stubs || {},
            expect: c.expect || {},
            expectStubs: c.expectStubs || Object.keys(c.stubs || {}),
            argsSummary: formatKvPairs(c.args) || '默认源头常量',
            expectSummary: formatKvPairs(c.expect) || ('桩命中: ' + (c.expectStubs || []).join(', ')),
            note: c.note || '',
          })),
        };
      });
      return {
        kbId: d.dir,
        name: d.name,
        category: '专属调试库',
        simMap: d.simMap,
        targetKBs: (d.targetDirs || []).map((tk) => ({ kbId: tk, name: tk, anchorSI: 0 })),
        stubCount: kbStubs.length,
        groupCount: groups.length,
        caseCount: kbCases.length,
        groups,
      };
    });
  }

  async function loadCatalogOnce(force) {
    if (st.catalogLoaded && !force) return;
    try {
      const cat = await call('debugCatalog', {});
      if (cat && cat.ok) {
        st.debugLibs = Array.isArray(cat.debugLibs) ? cat.debugLibs : [];
        st.cases = Array.isArray(cat.cases) ? cat.cases : [];
        st.stubsByTask = (cat.stubsByTask && typeof cat.stubsByTask === 'object') ? cat.stubsByTask : {};
        st.solutions = Array.isArray(cat.solutions) ? cat.solutions : [];
        if (cat.debugSuites && Array.isArray(cat.debugSuites.suites) && cat.debugSuites.suites.length) {
          st.suiteMeta = cat.debugSuites;
          st.debugSuites = cat.debugSuites.suites;
        } else {
          try {
            const resp = await fetch('/api/v1/debug-suites');
            const dsJson = await resp.json();
            const dsPayload = (dsJson && dsJson.data) || dsJson;
            if (dsPayload && Array.isArray(dsPayload.suites) && dsPayload.suites.length) {
              st.suiteMeta = dsPayload;
              st.debugSuites = dsPayload.suites;
            }
          } catch (_) { }
        }
        if (!st.debugSuites.length) {
          st.debugSuites = buildFallbackSuitesFromCatalog(st.debugLibs, st.cases, st.stubsByTask);
        }
        if (!st.activeSuiteKb || !st.debugSuites.some((s) => s.kbId === st.activeSuiteKb)) {
          st.activeSuiteKb = st.debugSuites[0] ? st.debugSuites[0].kbId : '';
        }
        st.catalogLoaded = true;
        if (!st.selectedCaseId && st.cases.length) {
          st.selectedCaseId = st.cases[0].id;
        }
        if (!st.selectedSol && st.solutions.length) {
          const def = st.solutions.find((x) => x.stem === 'CalcIntAdd') || st.solutions[0];
          st.selectedSol = def.stem;
        }
        renderSuiteExplorer();
        renderTargetSelectors();
        await syncInspectionForSelection();
      }
    } catch (e) {
      note('debugCatalog → fail', String(e.message || e));
    }
  }

  async function syncInspectionForSelection() {
    const tgt = resolveCurrentTarget();
    if (!tgt.stem) {
      st.inspection = null;
      renderConfigForm();
      return;
    }
    try {
      const cat = await call('debugCatalog', { stem: tgt.stem, inspectOnly: true });
      st.inspection = (cat && cat.inspection) || null;
    } catch {
      st.inspection = null;
    }
    const c = tgt.caseObj;
    st.argValues = {};
    st.extraArgsText = '';
    st.stubConfigs = {};

    const inParams = (st.inspection && Array.isArray(st.inspection.inputParams))
      ? st.inspection.inputParams : [];
    const paramNames = new Set(inParams.map((p) => p.name));
    for (const p of inParams) {
      st.argValues[p.name] = p.paramKind === 'bool' ? !!p.defaultVal : (Number(p.defaultVal) >>> 0);
    }

    if (c && c.args && typeof c.args === 'object') {
      const extras = {};
      for (const [k, v] of Object.entries(c.args)) {
        if (paramNames.has(k)) st.argValues[k] = v;
        else { st.argValues[k] = v; extras[k] = v; }
      }
      st.extraArgsText = formatKvPairs(extras);
    }

    const hKids = (st.inspection && Array.isArray(st.inspection.heuristicChildren))
      ? st.inspection.heuristicChildren : [];
    const caseStubs = (c && c.stubs && typeof c.stubs === 'object') ? c.stubs : null;

    for (const h of hKids) {
      const cs = caseStubs ? caseStubs[h.taskKey] : undefined;
      if (caseStubs) {
        if (cs !== undefined) {
          const isObj = cs && typeof cs === 'object';
          st.stubConfigs[h.taskKey] = {
            enabled: true,
            stem: isObj ? (cs.stem || h.stubStem) : String(cs || h.stubStem),
            outText: (isObj && cs.out !== undefined) ? String(cs.out) : '',
            isBool: !!(isObj && cs.isBool),
            set: (isObj && cs.set) || null,
            meta: h,
          };
        } else {
          st.stubConfigs[h.taskKey] = {
            enabled: false,
            stem: h.stubStem,
            outText: '',
            isBool: false,
            set: null,
            meta: h,
          };
        }
      } else {
        st.stubConfigs[h.taskKey] = {
          enabled: !!(h.hasStub && !h.isSelfLoop && h.state === 'Untractable'),
          stem: h.stubStem,
          outText: '',
          isBool: false,
          set: null,
          meta: h,
        };
      }
    }
    if (caseStubs) {
      for (const [k, cs] of Object.entries(caseStubs)) {
        if (st.stubConfigs[k]) continue;
        const isObj = cs && typeof cs === 'object';
        const kbHit = st.stubsByTask[k] || null;
        st.stubConfigs[k] = {
          enabled: true,
          stem: isObj ? (cs.stem || (k + '_DbgReplace')) : String(cs || (k + '_DbgReplace')),
          outText: (isObj && cs.out !== undefined) ? String(cs.out) : '',
          isBool: !!(isObj && cs.isBool),
          set: (isObj && cs.set) || null,
          meta: {
            taskKey: k,
            state: 'Untractable',
            hasStub: !!kbHit,
            stubStem: kbHit ? kbHit.stem : (k + '_DbgReplace'),
            debugKbDir: kbHit ? kbHit.debugKbDir : '',
            debugKbName: kbHit ? kbHit.debugKbName : '跨层替换桩',
            simMap: kbHit ? kbHit.simMap : '',
            hasRealSolution: true,
          },
        };
      }
    }

    st.expectText = c && c.expect ? formatKvPairs(c.expect) : '';
    st.rounds = (c && Number(c.rounds) > 0) ? Number(c.rounds) : 36;
    renderConfigForm();
  }

  async function autoStart() {
    if (st.connecting) return;
    st.connecting = true;
    try {
      await loadCatalogOnce(false);
      if (!(await ensureSandbox())) return;
      try {
        const info = await call('inspect', { id: st.sandboxId });
        const pid = info && info.status && Number(info.status.pid);
        if (pid && st.pid && pid !== st.pid) st.started = false;
        if (pid) st.pid = pid;
      } catch (_) { }
      if (!st.started) {
        const p = await op('inspireStart', { attach: st.attach });
        if (p && Number(p.code) === 1) { st.started = true; st._refit = true; }
      }
      renderStat();
      if (st.started) await refreshTasks(true);
    } finally { st.connecting = false; }
  }

  function layersOf(nodes, edges) {
    const ids = new Set(nodes.map((n) => n.id));
    const es = edges.filter((e) => ids.has(e.from) && ids.has(e.to));
    const depth = new Map(nodes.map((n) => [n.id, 0]));
    for (let round = 0; round < nodes.length; round++) {
      let changed = false;
      for (const e of es) {
        const d = (depth.get(e.from) || 0) + 1;
        if (d > (depth.get(e.to) || 0)) { depth.set(e.to, d); changed = true; }
      }
      if (!changed) break;
    }
    const max = Math.max(0, ...depth.values());
    const layers = Array.from({ length: max + 1 }, () => []);
    nodes.forEach((n) => layers[depth.get(n.id) || 0].push(n.id));
    return layers;
  }

  function flowGraph(q) {
    const nodes = [], edges = [], graphs = [];
    const chains = (q && Array.isArray(q.chains) && q.chains.length)
      ? q.chains
      : [{ key: '', nodes: (q && q.nodes) || [], edges: (q && q.edges) || [] }];
    const gIdxOf = new Map();
    const chainNs = [], chainEs = [];
    chains.forEach((ch, ci) => {
      const ns = (ch.nodes || [])
        .filter((n) => n && n.id != null && n.id !== '')
        .map((n) => ({
          id: n.id, label: n.label, state: n.state, stateText: n.stateText,
          addr: n.addr, inspire: !!n.inspire,
        }));
      chainNs.push(ns);
      chainEs.push((ch.edges || []).slice());
      ns.forEach((n) => gIdxOf.set(n.id, ci));
      const isStubChain = st.stubConfigs[ch.key] && st.stubConfigs[ch.key].enabled;
      const stubBadge = isStubChain ? ' [替换桩]' : '';
      const tag = ch.state === 'done' ? ' [完成]'
        : ch.state === 'waiting' ? ' [等待启发]'
        : ch.state === 'pending' ? ' [挂起]' : '';
      graphs.push({ label: (ch.key || '') + stubBadge + tag, layers: null, parent: null, anchor: null });
    });
    const kidsOf = new Map();
    (q.links || []).forEach((l) => {
      if (!(l && l.from && l.to)) return;
      const pi = gIdxOf.get(l.from), ci = gIdxOf.get(l.to);
      if (pi == null || ci == null || pi === ci) return;
      if (graphs[ci].parent == null) graphs[ci].parent = pi;
      if (!kidsOf.has(pi)) kidsOf.set(pi, []);
      if (!kidsOf.get(pi).includes(ci)) kidsOf.get(pi).push(ci);
      graphs[ci].anchor = l.from;
      const P = chainNs[pi].find((n) => n.id === l.from);
      let headId = null;
      if (P) {
        headId = 'c' + ci + '_h' + (P.addr != null ? P.addr : l.from);
        if (!chainNs[ci].some((n) => n.id === headId)) {
          chainNs[ci].unshift(Object.assign({}, P, { id: headId, head: true }));
          chainEs[ci].push({ from: headId, to: l.to });
        }
      }
      edges.push({ from: l.from, to: headId || l.to, kind: 'replace' });
    });
    chains.forEach((ch, ci) => {
      graphs[ci].layers = layersOf(chainNs[ci], chainEs[ci]);
      nodes.push(...chainNs[ci]);
      edges.push(...chainEs[ci]);
    });
    const leafOf = (gi, seen) => {
      if (seen.has(gi)) return [];
      seen.add(gi);
      const kids = kidsOf.get(gi);
      if (!kids || !kids.length) return [gi];
      let out = [];
      kids.forEach((k) => { out = out.concat(leafOf(k, seen)); });
      return out;
    };
    const joinSeen = new Set();
    (q.links || []).forEach((l) => {
      if (!(l && l.from && l.to)) return;
      const pi = gIdxOf.get(l.from), ci = gIdxOf.get(l.to);
      if (pi == null || ci == null || pi === ci) return;
      const succ = chainEs[pi].filter((e) => e.from === l.from).map((e) => e.to);
      if (!succ.length) return;
      leafOf(ci, new Set()).forEach((leaf) => {
        const les = chainEs[leaf] || [];
        const out = new Set(les.map((e) => e.from));
        (chainNs[leaf] || []).forEach((n) => {
          if (out.has(n.id)) return;
          succ.forEach((s) => {
            const k = n.id + '>' + s;
            if (joinSeen.has(k)) return;
            joinSeen.add(k);
            edges.push({ from: n.id, to: s, kind: 'join' });
          });
        });
      });
    });
    const cat = (q && Array.isArray(q.catalog)) ? q.catalog : [];
    if (cat.length) {
      const cleanKey = (s) => String(s == null ? '' : s)
        .replace(/ \[替换桩\]/, '')
        .replace(/ \[(完成|等待启发|挂起|未投递|posted|built|idle)\]$/, '');
      const keyOfGraph = new Map();
      graphs.forEach((g, gi) => { keyOfGraph.set(cleanKey(g.label), gi); });
      const shown = new Set(Array.from(keyOfGraph.keys()));
      const anchorOf = (gi) => {
        const ns = chainNs[gi] || [];
        const poster = ns.find((n) => /PostKeyed|PostInspire|Poster/i.test(String(n.label || '')));
        if (poster) return poster.id;
        const ls = graphs[gi].layers || [];
        const last = ls.length ? ls[ls.length - 1] : [];
        return last.length ? last[last.length - 1] : (ns.length ? ns[ns.length - 1].id : null);
      };
      cat.forEach((c) => {
        if (!c || !c.key) return;
        if (shown.has(String(c.key))) return;
        shown.add(String(c.key));
        const nid = 'cat_' + c.key;
        const stt = c.state === 'idle' ? 'idle' : (c.state || 'idle');
        const nodes2 = [{
          id: nid, label: c.key, state: stt,
          stateText: stt === 'idle' ? '未投递' : stt,
          addr: null, inspire: false, catalog: true,
        }];
        nodes.push(...nodes2);
        const pi = c.parent ? keyOfGraph.get(String(c.parent)) : null;
        if (pi != null && graphs[pi] && graphs[pi].layers) {
          graphs[pi].layers.push([nid]);
          const a = anchorOf(pi);
          if (a) edges.push({ from: a, to: nid, kind: 'replace' });
          graphs[pi].candidates = (graphs[pi].candidates || 0) + 1;
          return;
        }
        const tail = c.parent ? ' ←' + c.parent
          : (stt === 'idle' ? '' : ' ←无父任务');
        graphs.push({
          label: c.key + (stt === 'idle' ? ' [未投递]' : ' [' + stt + ']') + tail,
          layers: [nodes2], parent: null, anchor: null,
        });
      });
    }
    return { nodes, edges, graphs };
  }

  function qflowCounts(q) {
    if (!q) return { nodes: 0, edges: 0, chains: 0 };
    const chains = Array.isArray(q.chains) ? q.chains : [];
    let n = (q.nodes || []).length;
    let e = (q.edges || []).length;
    chains.forEach((ch) => {
      n += (ch && ch.nodes || []).length;
      e += (ch && ch.edges || []).length;
    });
    return { nodes: n, edges: e, chains: chains.length };
  }

  function draw() {
    const cv = $('#sysdbg-canvas');
    if (!cv || !window.FlowDraw) return;
    if (!cv.clientWidth || !cv.clientHeight) { st._needDraw = true; return; }
    const cnt = qflowCounts(st.qflow);
    if (!cnt.nodes) {
      const ctx = cv.getContext('2d');
      const w = cv.clientWidth || 600, h = cv.clientHeight || 360;
      if (cv.width !== w) cv.width = w;
      if (cv.height !== h) cv.height = h;
      ctx.clearRect(0, 0, w, h);
      ctx.fillStyle = '#5c6670'; ctx.font = '12.5px sans-serif'; ctx.textAlign = 'center';
      ctx.fillText('在上方「解决方案群全景」点击任意案例的 [⚡ 快跑看图] / [👣 布桩单步]，或使用左侧控制栏运行查看父子子图替换流图', w / 2, h / 2);
      return;
    }
    const g = flowGraph(st.qflow);
    const repN = g.edges.reduce((n, e) => n + (e.kind === 'replace' || e.kind === 'join' ? 1 : 0), 0);
    const sig = g.graphs.length + ':' + g.nodes.length + ':' + repN;
    const refit = !!st._refit || sig !== st._flowSig;
    st._flowSig = sig;
    try {
      window.FlowDraw.draw(cv, g, { dir: 'tb', height: '100%', refit });
    } catch (e) {
      console.error('[sysdbg] FlowDraw.draw failed:', e);
    }
    st._refit = false;
  }

  function b64Bytes(b64) {
    try {
      const s = atob(b64 || '');
      const u = new Uint8Array(s.length);
      for (let i = 0; i < s.length; i++) u[i] = s.charCodeAt(i);
      return u;
    } catch { return new Uint8Array(0); }
  }

  function captureVars(list) {
    if (!Array.isArray(list)) return [];
    const clean = list.filter((v) => v && typeof v === 'object');
    for (const v of clean) {
      if (v.size > 0 && v.data) {
        st.varLastGood[v.name] = { data: v.data, size: v.size };
      }
    }
    return clean;
  }

  function buildLastGoodMapFromList(list, prevMap) {
    const m = Object.assign({}, prevMap || {});
    if (Array.isArray(list)) {
      for (const v of list) {
        if (v && v.name && v.size > 0 && v.data) {
          m[v.name] = { data: v.data, size: v.size };
        }
      }
    }
    return m;
  }

  function normalizeReturnedFrames(rawFrames, finalQflow, finalVars, finalLastGood, finalSimTrace, totalRounds, finishedFlag) {
    const out = [];
    let runningLastGood = {};
    if (Array.isArray(rawFrames) && rawFrames.length) {
      for (const f of rawFrames) {
        if (!f || typeof f !== 'object') continue;
        if (Array.isArray(f.lastGoodVars)) {
          runningLastGood = buildLastGoodMapFromList(f.lastGoodVars, runningLastGood);
        }
        runningLastGood = buildLastGoodMapFromList(f.vars, runningLastGood);
        out.push({
          round: Number(f.round) || (out.length + 1),
          finished: !!f.finished,
          inflight: Number(f.inflight) || 0,
          qflow: (f.qflow && typeof f.qflow === 'object') ? f.qflow : { chains: [], nodes: [], edges: [] },
          vars: Array.isArray(f.vars) ? f.vars : [],
          lastGoodMap: Object.assign({}, runningLastGood),
          simTrace: Array.isArray(f.simTrace) ? f.simTrace : [],
        });
      }
    }
    const tot = Number(totalRounds) || out.length;
    if (finalQflow && qflowCounts(finalQflow).nodes > 0 &&
        (!out.length || out[out.length - 1].round < tot)) {
      runningLastGood = buildLastGoodMapFromList(finalLastGood, runningLastGood);
      runningLastGood = buildLastGoodMapFromList(finalVars, runningLastGood);
      out.push({
        round: tot || 1,
        finished: !!finishedFlag,
        inflight: 0,
        qflow: finalQflow,
        vars: Array.isArray(finalVars) ? finalVars : [],
        lastGoodMap: Object.assign({}, runningLastGood),
        simTrace: Array.isArray(finalSimTrace) ? finalSimTrace : [],
      });
    }
    return out;
  }

  function applyFrameAt(idx) {
    if (!st.frames.length) {
      st.frameCursor = -1;
      renderTimelineBar();
      return;
    }
    const clamped = Math.max(0, Math.min(st.frames.length - 1, idx));
    st.frameCursor = clamped;
    const f = st.frames[clamped];
    st.step = f.round;
    st.finished = !!f.finished;
    st.varLastGood = Object.assign({}, f.lastGoodMap || {});
    st.vars = Array.isArray(f.vars) ? f.vars : [];
    st.simTrace = Array.isArray(f.simTrace) ? f.simTrace : [];
    st.qflow = f.qflow || { chains: [], nodes: [], edges: [] };
    renderAll();
  }

  function renderTimelineBar() {
    const bar = $('#sysdbg-timeline-bar');
    if (!bar) return;
    if (!st.frames || st.frames.length <= 1) {
      bar.hidden = true;
      return;
    }
    bar.hidden = false;
    const idx = st.frameCursor >= 0 && st.frameCursor < st.frames.length
      ? st.frameCursor : (st.frames.length - 1);
    const cur = st.frames[idx];
    const cnt = qflowCounts(cur.qflow);
    const simHits = (cur.simTrace || []).reduce((a, t) => a + (Number(t.calls) || 0), 0);
    if (!bar.dataset.tlMounted) {
      bar.dataset.tlMounted = '1';
      bar.innerHTML =
        `<span class="sdbg-tl-badge">逐轮轨迹回放</span>` +
        `<button class="ws-btn ws-btn-small" type="button" id="sysdbg-tl-prev">◀ 上一轮</button>` +
        `<input type="range" class="sdbg-tl-slider" id="sysdbg-tl-range" min="0" max="1" value="0">` +
        `<button class="ws-btn ws-btn-small" type="button" id="sysdbg-tl-next">下一轮 ▶</button>` +
        `<button class="ws-btn ws-btn-small" type="button" id="sysdbg-tl-end">⏭ 末轮</button>` +
        `<span class="sdbg-tl-info" id="sysdbg-tl-info"></span>`;
      $('#sysdbg-tl-prev', bar).addEventListener('click', () => {
        const curIdx = st.frameCursor >= 0 ? st.frameCursor : (st.frames.length - 1);
        applyFrameAt(curIdx - 1);
      });
      $('#sysdbg-tl-next', bar).addEventListener('click', () => {
        const curIdx = st.frameCursor >= 0 ? st.frameCursor : (st.frames.length - 1);
        applyFrameAt(curIdx + 1);
      });
      $('#sysdbg-tl-end', bar).addEventListener('click', () => applyFrameAt(st.frames.length - 1));
      $('#sysdbg-tl-range', bar).addEventListener('input', (ev) => applyFrameAt(Number(ev.target.value) || 0));
    }
    const prevB = $('#sysdbg-tl-prev', bar);
    const nextB = $('#sysdbg-tl-next', bar);
    const endB = $('#sysdbg-tl-end', bar);
    const rng = $('#sysdbg-tl-range', bar);
    const infoEl = $('#sysdbg-tl-info', bar);
    if (prevB) prevB.disabled = idx <= 0;
    if (nextB) nextB.disabled = idx >= st.frames.length - 1;
    if (endB) endB.disabled = idx >= st.frames.length - 1;
    if (rng) {
      rng.max = String(st.frames.length - 1);
      if (Number(rng.value) !== idx) rng.value = String(idx);
    }
    if (infoEl) {
      infoEl.innerHTML = `第 <b>${cur.round}</b> / ${st.frames[st.frames.length - 1].round} 轮 ` +
        `(${idx + 1}/${st.frames.length} 帧) · ${cnt.chains} 链 / ${cnt.nodes} 节点 · 模拟命中 ${simHits} 次` +
        `${cur.finished ? ' · <em class="is-ok">已收敛</em>' : ''}`;
    }
  }

  function varModeOf(v) {
    if (v && v.mode) return String(v.mode);
    const pv = st.inspection && st.inspection.piVars && v ? st.inspection.piVars[v.name] : null;
    return (pv && pv.mode) ? String(pv.mode) : '';
  }

  function varRoleOf(v) {
    const m = varModeOf(v);
    if (m === 'Login' || m === 'LoginOut') return '变量';
    if (m === 'Common') return '常量';
    if (m === 'Logout') return '注销';
    return '';
  }

  function varText(v) {
    let eff = v;
    let released = false;
    const mode = varModeOf(v);
    const role = varRoleOf(v);
    if ((!v || !v.size || !v.data) && v && st.varLastGood[v.name]) {
      eff = Object.assign({}, v, st.varLastGood[v.name]);
      released = true;
    }
    const u = b64Bytes(eff && eff.data);
    if (!u.length) {
      const pendingConstruct = (mode === 'Login' || mode === 'LoginOut');
      return { t: pendingConstruct ? '（待构造）' : '（空）', k: pendingConstruct ? '待构造' : '', num: null, role, released: false };
    }
    const dv = new DataView(u.buffer, u.byteOffset, u.byteLength);
    const str = (enc) => {
      try {
        let s = new TextDecoder(enc).decode(u);
        const z = s.indexOf('\0');
        return z >= 0 ? s.slice(0, z) : s;
      } catch { return '(解码失败)'; }
    };
    const hex = () => {
      const b = [];
      for (let i = 0; i < Math.min(u.length, 64); i++) b.push(u[i].toString(16).padStart(2, '0'));
      return b.join(' ') + (u.length > 64 ? ' …' : '');
    };
    const suffix = released ? '（已释放·最后有效值）' : '';
    if (u.length === 1) return { t: String(u[0] !== 0) + suffix, k: 'bool', num: u[0] !== 0 ? 1 : 0, role, released };
    if (u.length === 4) {
      const num = dv.getUint32(0, true);
      return { t: String(num) + suffix, k: 'uint', num, role, released };
    }
    const s = str('utf-8');
    if (!/\ufffd/.test(s) && /^[\x20-\x7e\u4e00-\u9fff\-—]*$/.test(s)) {
      return { t: s + suffix, k: 'str', num: null, role, released };
    }
    return { t: hex() + suffix, k: 'hex', num: null, role, released };
  }

  function evaluateLiveExpect() {
    const exp = parseKvPairs(st.expectText);
    const expKeys = Object.keys(exp);
    if (!expKeys.length || !st.vars.length) return null;
    const vMap = new Map();
    for (const v of st.vars) {
      if (v && v.name) vMap.set(v.name, varText(v));
    }
    const reports = expKeys.map((k) => {
      const want = exp[k];
      const gotObj = vMap.get(k);
      const present = !!gotObj && gotObj.num !== null;
      const got = present ? gotObj.num : null;
      return { name: k, expect: want, got: present ? got : '—', present, ok: present && got === want };
    });
    const passed = reports.filter((r) => r.ok).length;
    return {
      source: 'live',
      finished: st.finished,
      rounds: st.step,
      passed,
      failed: reports.length - passed,
      reports,
      stubReports: [],
    };
  }

  function renderVars() {
    const box = $('#sysdbg-vars');
    if (!box) return;
    box.innerHTML = st.vars.length ? st.vars.filter((v) => v && typeof v === 'object').map((v) => {
      const d = varText(v);
      const szTag = d.released ? '0B · 已释放' : `${v.size}B`;
      return `<div class="dbg-var"><div class="dv-name">${esc(v.name)}</div>` +
        `<div class="dv-meta">${d.role ? esc(d.role) + ' · ' : ''}ctx=${v.context} · si=${v.si} · ${szTag}${d.k ? ' · ' + esc(d.k) : ''}</div>` +
        `<div class="dv-data">${esc(d.t)}</div></div>`;
    }).join('')
      : '<div class="ide-item ide-empty">暂无变量快照</div>';
  }

  function applyStoredSnapshotToView(snap) {
    if (!snap) return;
    st.varLastGood = {};
    if (Array.isArray(snap.lastGoodVars)) captureVars(snap.lastGoodVars);
    st.vars = Array.isArray(snap.vars) ? captureVars(snap.vars) : [];
    st.simTrace = Array.isArray(snap.simTrace) ? snap.simTrace : [];
    st.step = Number(snap.rounds) || 0;
    st.finished = !!(snap.finished || snap.expectSeen);
    st.frames = Array.isArray(snap.framesNormalized) ? snap.framesNormalized : [];
    st.frameCursor = st.frames.length ? (st.frames.length - 1) : -1;
    st.qflow = (snap.qflow && typeof snap.qflow === 'object') ? snap.qflow
      : (st.frames.length ? st.frames[st.frames.length - 1].qflow : { chains: [], nodes: [], edges: [] });
    st.caseReport = Object.assign({ source: 'dbgCase' }, snap.rawPayload || {});
    st._refit = true;
    renderAll();
  }

  function renderSimTraceAndReport() {
    const simEl = $('#sysdbg-simtrace');
    if (simEl) {
      if (!st.simTrace || !st.simTrace.length) {
        simEl.innerHTML = '<div class="ide-hint" style="margin:0">尚无模拟原语命中记录（启用 *_DbgReplace 子图替换后步进或快跑可捕获；全真模式下走真实子方案故为 0）</div>';
      } else {
        simEl.innerHTML = st.simTrace.map((t) =>
          `<div class="sdbg-sim-row">` +
          `<span class="sdbg-badge sdbg-badge-sim">${esc(t.domainLib || 'DebugSim')}</span>` +
          `<b>${esc(t.taskKey)}</b>` +
          `<span>×${Number(t.calls) || 0}</span>` +
          `<span class="sdbg-sim-out">out=${esc(t.lastOut)}</span>` +
          `</div>`
        ).join('');
      }
    }

    const repEl = $('#sysdbg-report');
    if (!repEl) return;
    const htmlParts = [];

    // 1. 「全桩模拟 vs 全真子方案」对比报告卡
    if (st.compareReport) {
      const cr = st.compareReport;
      const sb = cr.stubbed;
      const rl = cr.real;
      const sbCnt = qflowCounts(sb && sb.qflow);
      const rlCnt = qflowCounts(rl && rl.qflow);
      const sbHits = ((sb && sb.simTrace) || []).reduce((a, x) => a + (Number(x.calls) || 0), 0);
      const rlHits = ((rl && rl.simTrace) || []).reduce((a, x) => a + (Number(x.calls) || 0), 0);
      htmlParts.push(
        `<div class="sdbg-rep-box is-ok sdbg-compare-box">` +
        `<div class="sdbg-rep-head">` +
        `<b>真/桩对比 · ${esc(cr.parentStem)} (${esc(cr.caseId)})</b>` +
        `<span class="sdbg-cmp-tabs">` +
        `<button type="button" class="ws-btn ws-btn-small${cr.activeView === 'stubbed' ? ' ws-btn-accent' : ''}" data-cmp-view="stubbed">全桩模拟流图</button>` +
        `<button type="button" class="ws-btn ws-btn-small${cr.activeView === 'real' ? ' ws-btn-accent' : ''}" data-cmp-view="real">全真展开流图</button>` +
        `</span></div>` +
        `<div class="sdbg-cmp-grid">` +
        `<div class="sdbg-cmp-col">` +
        `<div class="sdbg-cmp-title">① 全桩替换（隔离验证父拆分）</div>` +
        `<div>结果：<b class="${sb.ok ? 'is-ok' : 'is-fail'}">${sb.ok ? 'PASS' : 'FAIL'}</b> · ${sb.rounds} 轮</div>` +
        `<div>流图：<b>${sbCnt.chains}</b> 链 / <b>${sbCnt.nodes}</b> 节点</div>` +
        `<div>模拟命中：<b>${sbHits}</b> 次</div>` +
        `</div>` +
        `<div class="sdbg-cmp-col">` +
        `<div class="sdbg-cmp-title">② 全真子方案（端到端递归展开）</div>` +
        `<div>结果：<b class="${rl.ok ? 'is-ok' : 'is-fail'}">${rl.ok ? 'PASS（与桩一致）' : (rl.finished ? '已收敛（实算值≠桩注入值）' : '未收敛/需交互')}</b> · ${rl.rounds} 轮</div>` +
        `<div>流图：<b>${rlCnt.chains}</b> 链 / <b>${rlCnt.nodes}</b> 节点</div>` +
        `<div>模拟命中：<b>${rlHits}</b> 次</div>` +
        `</div>` +
        `</div></div>`
      );
    }

    // 2. 批量检验报告卡（支持点击任一行回放流图与现场变量）
    if (st.batchReport) {
      const br = st.batchReport;
      const allOk = br.failed === 0 && br.done === br.total;
      htmlParts.push(
        `<div class="sdbg-rep-box ${allOk ? 'is-ok' : (br.failed > 0 ? 'is-fail' : '')}">` +
        `<div class="sdbg-rep-head">` +
        `<b>批量检验 · ${esc(br.kbLabel)}</b>` +
        `<span>${br.passed}/${br.total} PASS${br.failed ? ' · ' + br.failed + ' FAIL' : ''}${br.running ? '（进行中…）' : ''}</span>` +
        `</div>` +
        `<div class="ide-hint" style="margin:0 0 4px;font-size:10.5px">点击任意案例行即可在中央画布回放其父子替换流图与变量</div>` +
        `<div class="sdbg-batch-list">` +
        br.items.map((it, idx) =>
          `<div class="sdbg-rep-line sdbg-batch-row ${it.ok ? 'is-ok' : 'is-fail'}${br.activeIdx === idx ? ' is-selected' : ''}" data-batch-idx="${idx}" title="点击查看 ${esc(it.id)} 的收敛流图与变量快照">` +
          `<b>${it.ok ? 'PASS' : 'FAIL'}</b> ` +
          `<span>${esc(it.id)} (${esc(it.stem)}) · ${it.rounds || 0}轮 · 槽=${it.passed}/${it.passed + it.failed} · 桩=${it.stubPassed || 0}</span>` +
          `<em class="sdbg-row-act">看图 ▸</em>` +
          `</div>`
        ).join('') +
        `</div></div>`
      );
    }

    // 3. 当前单案例闭环断言报告
    const rep = st.caseReport || (st.finished ? evaluateLiveExpect() : null);
    if (rep) {
      const converged = !!rep.finished || !!rep.expectSeen;
      const okAll = Number(rep.failed || 0) === 0 && Number(rep.stubFailed || 0) === 0 && converged;
      const tag = rep.source === 'live' ? '步进收敛校验' : 'dbg.case 闭环断言';
      htmlParts.push(
        `<div class="sdbg-rep-box ${okAll ? 'is-ok' : 'is-fail'}">` +
        `<div class="sdbg-rep-head">` +
        `<b>${esc(tag)} · ${okAll ? 'PASS' : (converged ? 'ASSERT FAIL' : '未收敛')}</b>` +
        `<span>${Number(rep.rounds) || 0} 轮 · 槽 ${rep.passed || 0}/${(rep.passed || 0) + (rep.failed || 0)}` +
        `${(rep.stubReports && rep.stubReports.length) ? ` · 桩 ${rep.stubPassed || 0}/${(rep.stubPassed || 0) + (rep.stubFailed || 0)}` : ''}</span>` +
        `</div>` +
        ((rep.reports || []).map((r) =>
          `<div class="sdbg-rep-line ${r.ok ? 'is-ok' : 'is-fail'}">` +
          `<b>${r.ok ? 'OK' : 'FAIL'}</b> <code>${esc(r.name)}</code> 期望=${esc(r.expect)} 实测=${esc(r.got)}` +
          `</div>`
        ).join('')) +
        ((rep.stubReports || []).map((sr) => {
          const sk = sr.taskKey || sr.name || '';
          return `<div class="sdbg-rep-line ${sr.ok ? 'is-ok' : 'is-fail'}">` +
            `<b>${sr.ok ? 'STUB' : 'MISS'}</b> <code>${esc(sk)}</code> 替换命中=${Number(sr.calls) || 0}次` +
            `${sr.domainLib ? ` <span class="sdbg-badge">${esc(sr.domainLib)}</span>` : ''}` +
            `</div>`;
        }).join('')) +
        `</div>`
      );
    }

    repEl.innerHTML = htmlParts.length
      ? htmlParts.join('')
      : '<div class="ide-hint" style="margin:0">在上方解决方案群卡片点击 [⚡ 快跑看图] / [▶ 运行本群] 或左侧 [断言快跑] 生成可视化闭环报告</div>';

    repEl.querySelectorAll('[data-cmp-view]').forEach((btn) => {
      btn.addEventListener('click', () => {
        if (!st.compareReport) return;
        const mode = btn.dataset.cmpView;
        st.compareReport.activeView = mode;
        applyStoredSnapshotToView(mode === 'real' ? st.compareReport.real : st.compareReport.stubbed);
      });
    });

    repEl.querySelectorAll('[data-batch-idx]').forEach((row) => {
      row.addEventListener('click', async () => {
        const idx = Number(row.dataset.batchIdx);
        if (!st.batchReport || !st.batchReport.items[idx]) return;
        st.batchReport.activeIdx = idx;
        const it = st.batchReport.items[idx];
        if (it.caseId && st.cases.some((c) => c.id === it.caseId)) {
          st.targetMode = 'case';
          st.selectedCaseId = it.caseId;
          renderTargetSelectors();
          await syncInspectionForSelection();
        }
        if (it.snapshot) {
          applyStoredSnapshotToView(it.snapshot);
        }
      });
    });
  }

  const LEGEND_ORDER = ['untractable', 'tra-untractable', 'pending', 'wait',
    'tractable', 'success', 'processed', 'done', 'zero', 'idle'];

  function renderLegend() {
    const el = $('#sysdbg-legend');
    if (!el || !window.FlowDraw || !window.FlowDraw.stateStyleSnapshot) return;
    const S = window.FlowDraw.stateStyleSnapshot();
    const keyOf = window.FlowDraw.stateKey || ((s) => String(s || '').toLowerCase());
    const cnt = new Map();
    const walk = (nodes) => (nodes || []).forEach((n) => {
      if (!n || !n.state) return;
      const k = keyOf(n.state);
      cnt.set(k, (cnt.get(k) || 0) + 1);
    });
    const q = st.qflow || {};
    (q.chains || []).forEach((ch) => walk(ch.nodes));
    walk(q.nodes);
    if (!cnt.size) { el.textContent = ''; return; }
    const parts = [];
    LEGEND_ORDER.forEach((k) => {
      const n = cnt.get(k);
      if (!n || !S[k]) return;
      const sp = S[k];
      const stroke = 'display:inline-block;width:14px;height:10px;' +
        'border:2px solid ' + sp.color + ';border-radius:2px;' +
        (sp.fill ? 'background:' + sp.color + '55;' : '') +
        'vertical-align:middle;margin-right:3px';
      const star = (sp.badge && sp.badge.charAt(0) === '\u2605')
        ? '<b style="color:#ffd166">\u2605</b>' : '';
      parts.push('<span class="sysdbg-lg" title="' + esc(k) + '">' +
        '<i style="' + stroke + '"></i>' + star +
        esc(sp.badge || k) + ' <em>' + n + '</em></span>');
    });
    el.innerHTML = parts.join('');
  }

  function renderStat() {
    const el = $('#sysdbg-stat');
    if (!el) return;
    const c = qflowCounts(st.qflow);
    const activeStubs = Object.values(st.stubConfigs).filter((x) => x && x.enabled).length;
    const simHits = (st.simTrace || []).reduce((acc, t) => acc + (Number(t.calls) || 0), 0);
    el.textContent = `沙盒=${st.sandboxId} · ${st.started ? '启发循环就绪' : '按需闭环态'} · 第 ${st.step} 轮` +
      `${st.finished ? ' · 已收敛' : ''} · ${c.chains} 链 / ${c.nodes} 节点 / ${c.edges} 边` +
      ` · 替换桩 ${activeStubs} 个 · 模拟命中 ${simHits} 次`;
    const pb = $('#sysdbg-play');
    if (pb) pb.textContent = st.playing ? '停止' : '自动步进';
    const bb = $('#sysdbg-batch');
    if (bb) bb.textContent = st.batchRunning ? '停止批量' : '批量检验本库';

    const suiteBtn = $('#sysdbg-toggle-suites');
    if (suiteBtn && st.debugSuites.length) {
      const folded = suiteBtn.classList.contains('is-folded');
      const totGrps = st.debugSuites.reduce((a, s) => a + (s.groupCount || 0), 0);
      suiteBtn.textContent = `${folded ? '▸' : '▾'} 解决方案群全景 (${st.debugSuites.length}库·${totGrps}群·${st.cases.length}例)`;
    }
  }

  function openSolutionOverviewSafe(stem) {
    if (!stem) return;
    if (window.MapOverviewUI && typeof window.MapOverviewUI.showSolutionOverview === 'function') {
      window.MapOverviewUI.showSolutionOverview(stem);
    } else if (window.MapOverviewUI && typeof window.MapOverviewUI.showForNode === 'function') {
      window.MapOverviewUI.showForNode({ label: stem });
    }
  }

  function openMapOverviewSafe(mapName) {
    if (!mapName) return;
    if (window.MapOverviewUI && typeof window.MapOverviewUI.showMapOverview === 'function') {
      window.MapOverviewUI.showMapOverview(mapName);
    } else if (window.MapOverviewUI && typeof window.MapOverviewUI.showForNode === 'function') {
      window.MapOverviewUI.showForNode({ label: mapName });
    }
  }

  function renderSuiteExplorer() {
    const box = $('#sysdbg-suite-explorer');
    if (!box) return;
    if (!st.debugSuites.length) {
      box.innerHTML = '<div class="ide-hint" style="padding:8px">正在加载 28 个专属调试知识库的解决方案群网络…</div>';
      return;
    }

    const categories = ['ALL'].concat(Array.from(new Set(st.debugSuites.map((s) => s.category).filter(Boolean))));
    const kw = st.suiteSearch.trim().toLowerCase();
    const filteredSuites = st.debugSuites.filter((s) => {
      if (st.suiteCategory !== 'ALL' && s.category !== st.suiteCategory) return false;
      if (!kw) return true;
      if (s.kbId.toLowerCase().includes(kw) || s.name.toLowerCase().includes(kw) || (s.simMap || '').toLowerCase().includes(kw)) return true;
      return (s.groups || []).some((g) =>
        (g.parentStem || '').toLowerCase().includes(kw) ||
        (g.stubStems || []).some((st2) => st2.toLowerCase().includes(kw)) ||
        (g.cases || []).some((cs) => cs.id.toLowerCase().includes(kw))
      );
    });

    if (filteredSuites.length && !filteredSuites.some((s) => s.kbId === st.activeSuiteKb)) {
      st.activeSuiteKb = filteredSuites[0].kbId;
    }
    const activeSuite = filteredSuites.find((s) => s.kbId === st.activeSuiteKb) || filteredSuites[0] || null;

    const catHtml = categories.map((cat) => {
      const label = cat === 'ALL' ? `全部 (${st.debugSuites.length})` : cat;
      return `<button type="button" class="sdbg-cat-pill${st.suiteCategory === cat ? ' is-active' : ''}" data-suite-cat="${esc(cat)}">${esc(label)}</button>`;
    }).join('');

    const kbListHtml = filteredSuites.map((s) => {
      const badge = st.kbPassBadges[s.kbId];
      const badgeHtml = badge
        ? `<span class="sdbg-pass-pill ${badge.ok ? 'is-ok' : 'is-fail'}">${badge.passed}/${badge.total}</span>`
        : `<span class="sdbg-cnt-pill">${s.groupCount}群 · ${s.caseCount}例</span>`;
      return `<div class="sdbg-kb-item${activeSuite && activeSuite.kbId === s.kbId ? ' is-active' : ''}" data-suite-kb="${esc(s.kbId)}">` +
        `<div class="sdbg-kb-row1"><b>${esc(s.name)}</b>${badgeHtml}</div>` +
        `<div class="sdbg-kb-row2"><code>${esc(s.kbId)}</code> · <span class="sdbg-sim-tag">${esc(s.simMap)}</span></div>` +
        `</div>`;
    }).join('');

    let detailHtml = '<div class="ide-hint" style="padding:12px">无匹配的调试知识库或解决方案群</div>';
    if (activeSuite) {
      const tgtLinks = (activeSuite.targetKBs || []).map((t) =>
        `<span class="sdbg-badge" title="被测本体知识库 ${esc(t.kbId)}${t.anchorSI ? ' · 锚点 SI=' + t.anchorSI : ''}">${esc(t.name || t.kbId)}</span>`
      ).join(' ');
      const kbBadge = st.kbPassBadges[activeSuite.kbId];

      const groupsHtml = (activeSuite.groups || []).map((g) => {
        const gBadge = st.groupPassBadges[g.groupId];
        const srcStep = g.entryStem && g.entryStem !== g.parentStem
          ? `<span class="sdbg-topo-node is-source" data-open-sol="${esc(g.entryStem)}" title="点击查看源头触发方案概述">源头: ${esc(g.entryStem)}</span><span class="sdbg-topo-arr">→</span>`
          : '';
        const ovStem = g.overviewStem || g.parentStem;
        const branchChips = Array.isArray(g.branchStems) && g.branchStems.length
          ? `<span class="sdbg-topo-arr">⇒ 分支候选:</span>` +
            g.branchStems.map((bst) =>
              `<span class="sdbg-topo-node" data-open-sol="${esc(bst)}" title="点击查看分支方案 ${esc(bst)} 概述">${esc(bst)}</span>`
            ).join('')
          : '';
        const mapsChips = (g.atomicMaps || []).slice(0, 5).map((m) =>
          `<span class="sdbg-chip is-map" data-open-map="${esc(m)}" title="点击查看原子映射 ${esc(m)} 概述">${esc(m)}</span>`
        ).join('');
        const moreMaps = (g.atomicMaps || []).length > 5 ? `<span class="sdbg-chip">+${g.atomicMaps.length - 5}</span>` : '';

        const stubPairsHtml = (g.heuristicSlots || []).map((h) =>
          `<div class="sdbg-pair-chip">` +
          `<span class="sdbg-pair-child" data-open-sol="${esc(h.taskKey)}" title="启发性子问题 ${esc(h.taskKey)}（点击查看真实子方案概述）">${esc(h.taskKey)}</span>` +
          `<span class="sdbg-pair-swap">⇄</span>` +
          `<span class="sdbg-pair-stub" data-open-sol="${esc(h.stubStem)}" title="专属替换方案 ${esc(h.stubStem)}（点击查看替换桩方案概述）">${esc(h.stubStem)}</span>` +
          `</div>`
        ).join('');

        const casesHtml = (g.cases || []).length
          ? `<div class="sdbg-grp-cases">` +
            g.cases.map((cs) => {
              const isSel = st.targetMode === 'case' && st.selectedCaseId === cs.id;
              const canCompare = Object.keys(cs.stubs || {}).length > 0 && Object.keys(cs.expect || {}).length > 0;
              return `<div class="sdbg-case-row${isSel ? ' is-selected' : ''}">` +
                `<div class="sdbg-case-meta" data-pick-case="${esc(cs.id)}" title="${esc(cs.note || '')}">` +
                `<b>${esc(cs.id)}</b>` +
                `<span class="sdbg-case-io">入参: <code>${esc(cs.argsSummary)}</code> → 期望: <code>${esc(cs.expectSummary)}</code></span>` +
                `</div>` +
                `<div class="sdbg-case-acts">` +
                `<button type="button" class="ws-btn ws-btn-small ws-btn-accent" data-fast-case="${esc(cs.id)}" title="一键闭环快跑并在下方画布展示父子替换流图与逐轮回放时间轴">⚡ 快跑看图</button>` +
                `<button type="button" class="ws-btn ws-btn-small" data-step-case="${esc(cs.id)}" title="布桩并投递第 1 轮，进入交互式逐轮单步观测">👣 布桩单步</button>` +
                (canCompare
                  ? `<button type="button" class="ws-btn ws-btn-small" data-cmp-case="${esc(cs.id)}" title="先后执行『全桩模拟』与『全真子方案展开』并对比流图规模与收敛结果">🔀 真/桩对比</button>`
                  : '') +
                `</div>` +
                `</div>`;
            }).join('') +
            `</div>`
          : `<div class="ide-hint" style="margin:4px 0 0;font-size:11px">以上替换桩供任意上层父方案在单步或快跑时按需勾选隔离（点击任意芯片可查看方案概述）。</div>`;

        return `<div class="sdbg-grp-card">` +
          `<div class="sdbg-grp-head">` +
          `<div class="sdbg-grp-title-wrap">` +
          `<b>${esc(g.title)}</b>` +
          `<span class="sdbg-pattern-tag">${esc(g.patternTag)}</span>` +
          (g.groupEntitySI ? `<span class="sdbg-si-tag" title="DebugSuite_KRS 解决方案群意向性对象超索引">SI #${g.groupEntitySI}</span>` : '') +
          (gBadge ? `<span class="sdbg-pass-pill ${gBadge.ok ? 'is-ok' : 'is-fail'}">${gBadge.passed}/${gBadge.total} PASS</span>` : '') +
          `</div>` +
          `<div class="sdbg-grp-head-ops">` +
          `<button type="button" class="ws-btn ws-btn-small" data-open-sol="${esc(ovStem)}">📖 方案概述</button>` +
          (g.cases && g.cases.length >= 1
            ? `<button type="button" class="ws-btn ws-btn-small" data-run-group="${esc(g.groupId)}"${st.batchRunning ? ' disabled' : ''}>▶ 运行本群 (${g.cases.length})</button>`
            : '') +
          `</div>` +
          `</div>` +
          `<div class="sdbg-grp-summary">${esc(g.taskSummary || '')}</div>` +
          `<div class="sdbg-topo-bar">` +
          srcStep +
          `<span class="sdbg-topo-node is-parent" data-open-sol="${esc(ovStem)}" title="点击查看被测父方案 ${esc(ovStem)} 概述">父方案: ${esc(g.parentStem)}</span>` +
          branchChips +
          (mapsChips ? `<span class="sdbg-topo-arr">──</span><span class="sdbg-topo-maps">原子映射: ${mapsChips}${moreMaps}</span>` : '') +
          (stubPairsHtml ? `<span class="sdbg-topo-arr">⟹</span><div class="sdbg-topo-stubs">${stubPairsHtml}</div>` : '') +
          `</div>` +
          casesHtml +
          `</div>`;
      }).join('');

      detailHtml =
        `<div class="sdbg-suite-detail-head">` +
        `<div>` +
        `<b>${esc(activeSuite.name)}</b> <code>${esc(activeSuite.kbId)}</code> ` +
        `<span class="sdbg-badge sdbg-badge-sim" data-open-map="${esc(activeSuite.simMap)}" style="cursor:pointer" title="点击查看模拟原语映射概述">${esc(activeSuite.simMap)}</span> ` +
        (activeSuite.debugKBEntitySI ? `<span class="sdbg-si-tag">DebugSuite SI #${activeSuite.debugKBEntitySI}</span> ` : '') +
        tgtLinks +
        `</div>` +
        `<div style="display:inline-flex;gap:6px;align-items:center">` +
        (kbBadge ? `<span class="sdbg-pass-pill ${kbBadge.ok ? 'is-ok' : 'is-fail'}">${kbBadge.passed}/${kbBadge.total} PASS</span>` : '') +
        `<button type="button" class="ws-btn ws-btn-small ws-btn-accent" id="sysdbg-run-active-kb"${st.batchRunning ? ' disabled' : ''}>▶ 批量检验 ${esc(activeSuite.name)} (${activeSuite.caseCount}例)</button>` +
        `</div>` +
        `</div>` +
        `<div class="sdbg-grp-list">${groupsHtml}</div>`;
    }

    box.innerHTML =
      `<div class="sdbg-suite-top">` +
      `  <div class="sdbg-cat-bar">${catHtml}</div>` +
      `  <input class="ide-input sdbg-suite-search" id="sysdbg-suite-search" placeholder="检索调试库 / 父方案 / *_DbgReplace / 案例 ID…" value="${esc(st.suiteSearch)}">` +
      `</div>` +
      `<div class="sdbg-suite-body">` +
      `  <div class="sdbg-kb-rail">${kbListHtml}</div>` +
      `  <div class="sdbg-suite-detail">${detailHtml}</div>` +
      `</div>`;

    const searchInp = $('#sysdbg-suite-search', box);
    if (searchInp) {
      searchInp.addEventListener('input', (e) => {
        const pos = e.target.selectionStart;
        st.suiteSearch = e.target.value;
        renderSuiteExplorer();
        const again = $('#sysdbg-suite-search', box);
        if (again) { again.focus(); try { again.setSelectionRange(pos, pos); } catch (_) { } }
      });
    }
    box.querySelectorAll('[data-suite-cat]').forEach((b) => {
      b.addEventListener('click', () => {
        st.suiteCategory = b.dataset.suiteCat;
        renderSuiteExplorer();
      });
    });
    box.querySelectorAll('[data-suite-kb]').forEach((el) => {
      el.addEventListener('click', async () => {
        st.activeSuiteKb = el.dataset.suiteKb;
        st.selectedKb = st.activeSuiteKb;
        renderSuiteExplorer();
        renderTargetSelectors();
        await syncInspectionForSelection();
      });
    });
    const runKbBtn = $('#sysdbg-run-active-kb', box);
    if (runKbBtn && activeSuite) {
      runKbBtn.addEventListener('click', async () => {
        st.selectedKb = activeSuite.kbId;
        renderTargetSelectors();
        await doBatchRun(activeSuite.kbId, null);
      });
    }
    box.querySelectorAll('[data-run-group]').forEach((btn) => {
      btn.addEventListener('click', async () => {
        const gid = btn.dataset.runGroup;
        if (!activeSuite) return;
        const grp = (activeSuite.groups || []).find((x) => x.groupId === gid);
        if (grp && grp.cases && grp.cases.length) {
          await doBatchRun(activeSuite.kbId, grp);
        }
      });
    });
    box.querySelectorAll('[data-open-sol]').forEach((el) => {
      el.addEventListener('click', (ev) => {
        ev.stopPropagation();
        openSolutionOverviewSafe(el.dataset.openSol);
      });
    });
    box.querySelectorAll('[data-open-map]').forEach((el) => {
      el.addEventListener('click', (ev) => {
        ev.stopPropagation();
        openMapOverviewSafe(el.dataset.openMap);
      });
    });
    box.querySelectorAll('[data-pick-case]').forEach((el) => {
      el.addEventListener('click', async () => {
        await selectCaseById(el.dataset.pickCase);
      });
    });
    box.querySelectorAll('[data-fast-case]').forEach((btn) => {
      btn.addEventListener('click', async () => {
        await selectCaseById(btn.dataset.fastCase);
        await doRunCase();
      });
    });
    box.querySelectorAll('[data-step-case]').forEach((btn) => {
      btn.addEventListener('click', async () => {
        await selectCaseById(btn.dataset.stepCase);
        await doPost();
      });
    });
    box.querySelectorAll('[data-cmp-case]').forEach((btn) => {
      btn.addEventListener('click', async () => {
        await selectCaseById(btn.dataset.cmpCase);
        await doCompareStubVsReal();
      });
    });
  }

  async function selectCaseById(caseId) {
    const c = st.cases.find((x) => x.id === caseId);
    if (!c) return;
    st.targetMode = 'case';
    if (c.owner) {
      st.selectedKb = c.owner;
      st.activeSuiteKb = c.owner;
    }
    st.selectedCaseId = c.id;
    renderTargetSelectors();
    renderSuiteExplorer();
    await syncInspectionForSelection();
  }

  function renderTargetSelectors() {
    const modeEl = $('#sysdbg-mode');
    if (modeEl) {
      const caseOpt = modeEl.querySelector('option[value="case"]');
      if (caseOpt && st.debugLibs.length) {
        caseOpt.textContent = `专属调试库检验案例（${st.debugLibs.length}库 · ${st.cases.length}例）`;
      }
      if (modeEl.value !== st.targetMode) modeEl.value = st.targetMode;
    }

    const boxCase = $('#sysdbg-box-case');
    const boxEntry = $('#sysdbg-box-entry');
    const boxSol = $('#sysdbg-box-sol');
    if (boxCase) boxCase.hidden = st.targetMode !== 'case';
    if (boxEntry) boxEntry.hidden = st.targetMode !== 'entry';
    if (boxSol) boxSol.hidden = st.targetMode !== 'solution';

    const kbSel = $('#sysdbg-kb');
    if (kbSel) {
      const opts = [`<option value="ALL">全部 ${st.debugLibs.length || 28} 个专属调试库（${st.cases.length} 条案例）</option>`]
        .concat(st.debugLibs.map((d) =>
          `<option value="${esc(d.dir)}"${d.dir === st.selectedKb ? ' selected' : ''}>` +
          `${esc(d.name)} · ${esc(d.dir)} (${d.caseCount}例/${d.stubCount}桩)</option>`));
      kbSel.innerHTML = opts.join('');
      kbSel.value = st.selectedKb;
    }

    const caseSel = $('#sysdbg-case');
    if (caseSel) {
      const filtered = st.selectedKb === 'ALL'
        ? st.cases
        : st.cases.filter((c) => c.owner === st.selectedKb);
      if (filtered.length && !filtered.some((c) => c.id === st.selectedCaseId)) {
        st.selectedCaseId = filtered[0].id;
      }
      caseSel.innerHTML = filtered.length
        ? filtered.map((c) => {
          const stCnt = c.stubs ? Object.keys(c.stubs).length : 0;
          return `<option value="${esc(c.id)}"${c.id === st.selectedCaseId ? ' selected' : ''}>` +
            `${esc(c.id)} → ${esc(c.stem)}${stCnt ? ' [' + stCnt + '桩]' : ''}</option>`;
        }).join('')
        : '<option value="">（无匹配检验案例）</option>';
    }

    const solSel = $('#sysdbg-sol');
    if (solSel) {
      const kw = st.solFilter.trim().toLowerCase();
      const filteredSols = st.solutions.filter((s) =>
        !kw || s.stem.toLowerCase().includes(kw) || (s.ownerDir || '').toLowerCase().includes(kw));
      if (filteredSols.length && !filteredSols.some((s) => s.stem === st.selectedSol)) {
        st.selectedSol = filteredSols[0].stem;
      }
      solSel.innerHTML = filteredSols.length
        ? filteredSols.map((s) => {
          const tag = s.ownerKind === 'debug' ? ` [${s.ownerDir}]`
            : (s.ownerKind === 'example' ? ' [示例]' : '');
          return `<option value="${esc(s.stem)}"${s.stem === st.selectedSol ? ' selected' : ''}>` +
            `${esc(s.stem)}${esc(tag)}</option>`;
        }).join('')
        : '<option value="">（无匹配解决方案）</option>';
    }
  }

  function renderConfigForm() {
    const argsBox = $('#sysdbg-args-box');
    const stubsBox = $('#sysdbg-stubs-box');
    const expInput = $('#sysdbg-expect');
    const extraInput = $('#sysdbg-extra-args');
    const roundsInput = $('#sysdbg-rounds');
    const targetHint = $('#sysdbg-target-meta');

    const tgt = resolveCurrentTarget();
    const insp = st.inspection;
    if (targetHint) {
      if (!tgt.name) {
        targetHint.textContent = '请选择被测目标';
      } else {
        const srcNote = (insp && insp.isSource && insp.sourceTarget)
          ? `（源头抛问题 → ${insp.sourceTarget}）` : '';
        const ovStem = (insp && insp.answerStem) || tgt.stem;
        targetHint.innerHTML = `父任务键: <code>${esc(tgt.name)}</code> · 方案: <code>${esc(tgt.stem)}</code>${esc(srcNote)} ` +
          `<a href="#" id="sysdbg-open-target-ov" style="color:var(--amber);text-decoration:none">[概述]</a>`;
        const ovA = $('#sysdbg-open-target-ov', targetHint);
        if (ovA) ovA.addEventListener('click', (e) => { e.preventDefault(); openSolutionOverviewSafe(ovStem); });
      }
    }

    if (argsBox) {
      const params = (insp && Array.isArray(insp.inputParams)) ? insp.inputParams : [];
      if (!params.length) {
        argsBox.innerHTML = '<div class="ide-hint" style="margin:0">图1 无显式数值形参（可通过下方附加参数注入共享语境槽）</div>';
      } else {
        argsBox.innerHTML = params.map((p) => {
          const curVal = Object.prototype.hasOwnProperty.call(st.argValues, p.name)
            ? st.argValues[p.name] : p.defaultVal;
          if (p.paramKind === 'bool') {
            return `<div class="sdbg-kv-row">` +
              `<span class="sdbg-kv-key" title="${esc(p.piType)}">${esc(p.name)}</span>` +
              `<label class="sdbg-chk"><input type="checkbox" data-arg-bool="${esc(p.name)}"${curVal ? ' checked' : ''}> Bool</label>` +
              `</div>`;
          }
          return `<div class="sdbg-kv-row">` +
            `<span class="sdbg-kv-key" title="${esc(p.piType)}">${esc(p.name)}</span>` +
            `<input class="ide-input sdbg-num" type="number" data-arg-uint="${esc(p.name)}" value="${esc(curVal)}">` +
            `</div>`;
        }).join('');
        argsBox.querySelectorAll('[data-arg-uint]').forEach((inp) => {
          inp.addEventListener('input', () => {
            const k = inp.dataset.argUint;
            st.argValues[k] = inp.value === '' ? '' : (Number(inp.value) >>> 0);
          });
        });
        argsBox.querySelectorAll('[data-arg-bool]').forEach((chk) => {
          chk.addEventListener('change', () => {
            st.argValues[chk.dataset.argBool] = chk.checked;
          });
        });
      }
    }

    if (extraInput && extraInput.value !== st.extraArgsText) {
      extraInput.value = st.extraArgsText;
    }

    if (stubsBox) {
      const entries = Object.entries(st.stubConfigs);
      if (!entries.length) {
        stubsBox.innerHTML = '<div class="ide-hint" style="margin:0">后置流图无 Untractable/Pending 启发性子任务（直接原语收敛方案）</div>';
      } else {
        stubsBox.innerHTML = entries.map(([taskKey, cfg]) => {
          const m = cfg.meta || {};
          const kbLabel = m.debugKbDir ? `${m.debugKbDir} · ${m.simMap || 'Sim'}` : (m.hasRealSolution ? '真实子方案可用' : '待替换');
          return `<div class="sdbg-stub-row">` +
            `<label class="sdbg-chk" title="勾选=经 SolutionReplace 替换为 ${esc(cfg.stem)}；取消=走真实子方案 ${esc(taskKey)}">` +
            `<input type="checkbox" data-stub-toggle="${esc(taskKey)}"${cfg.enabled ? ' checked' : ''}>` +
            `<b>${esc(taskKey)}</b></label>` +
            `<span class="sdbg-badge" data-stub-ov="${esc(cfg.stem)}" style="cursor:pointer" title="点击查看替换桩方案 ${esc(cfg.stem)} 概述">${esc(kbLabel)}</span>` +
            `<input class="ide-input sdbg-out-inp" type="text" data-stub-out="${esc(taskKey)}" ` +
            `placeholder="默认模拟值" title="可选：指定模拟原语写回值（UInt 或 true/false）" value="${esc(cfg.outText)}">` +
            `</div>`;
        }).join('');
        stubsBox.querySelectorAll('[data-stub-toggle]').forEach((chk) => {
          chk.addEventListener('change', () => {
            const k = chk.dataset.stubToggle;
            if (st.stubConfigs[k]) st.stubConfigs[k].enabled = chk.checked;
            renderStat();
          });
        });
        stubsBox.querySelectorAll('[data-stub-out]').forEach((inp) => {
          inp.addEventListener('input', () => {
            const k = inp.dataset.stubOut;
            if (st.stubConfigs[k]) st.stubConfigs[k].outText = inp.value;
          });
        });
        stubsBox.querySelectorAll('[data-stub-ov]').forEach((b) => {
          b.addEventListener('click', () => openSolutionOverviewSafe(b.dataset.stubOv));
        });
      }
    }

    if (expInput && expInput.value !== st.expectText) expInput.value = st.expectText;
    if (roundsInput && Number(roundsInput.value) !== st.rounds) roundsInput.value = String(st.rounds);
  }

  function renderAll() {
    renderStat();
    renderTimelineBar();
    draw();
    renderVars();
    renderLegend();
    renderSimTraceAndReport();
  }

  async function op(name, params) {
    try {
      status('系统调试：' + name + '…');
      const r = await call(name, Object.assign({ id: st.sandboxId }, params || {}));
      if (r && r.ok === false) throw new Error(r.err || ('code=' + (r.payload && r.payload.code)));
      note(name + ' → ok', r && r.payload);
      return r && r.payload;
    } catch (e) {
      note(name + ' → fail', String(e.message || e));
      status('系统调试失败：' + (e.message || e));
      return null;
    }
  }

  async function doStep() {
    if (st.stepping) return true;
    st.stepping = true;
    try {
      const p = await op('step', {});
      if (!p) { status('系统调试：沙盒无响应（可在沙盒监视面板重启 dbg）'); return false; }
      st.step = Number(p.step) || (st.step + 1);
      st.finished = !!p.finished;
      st.solution = p.solution || st.solution;
      st.vars = Array.isArray(p.vars) ? captureVars(p.vars) : [];
      if (Array.isArray(p.simTrace)) st.simTrace = p.simTrace;
      st.qflow = (p.qflow && typeof p.qflow === 'object') ? p.qflow
        : { source: '', chains: [], nodes: [], edges: [] };
      st.frames.push({
        round: st.step,
        finished: st.finished,
        inflight: Number(p.inflight) || 0,
        qflow: st.qflow,
        vars: st.vars.slice(),
        lastGoodMap: Object.assign({}, st.varLastGood),
        simTrace: (st.simTrace || []).slice(),
      });
      st.frameCursor = st.frames.length - 1;
      renderAll();
      status(`系统调试：第 ${st.step} 轮${st.finished ? ' · 已收敛' : ''} · 模拟命中 ${(st.simTrace || []).length} 项`);
      return true;
    } finally { st.stepping = false; }
  }

  async function refreshTasks(silent) {
    const sel = $('#sysdbg-task');
    let p = await op('taskList', {});
    let items = (p && Array.isArray(p.items)) ? p.items : [];
    if (!items.length && !st.started) {
      const sp = await op('inspireStart', { attach: st.attach });
      if (sp && Number(sp.code) === 1) { st.started = true; renderStat(); }
      p = await op('taskList', {});
      items = (p && Array.isArray(p.items)) ? p.items : [];
    }
    let names = items.map((t) => String(t.name || '')).filter(Boolean);
    try {
      const ep = await op('entryList', {});
      const rows = (ep && ep.items) || [];
      const extra = rows.map((t) => String(t.name || '')).filter(Boolean);
      entryTargets.clear();
      for (const t of rows) {
        const n = String(t.name || '');
        const g = String(t.target || '');
        if (n && g && g !== n) entryTargets.set(n, g);
      }
      names = [...new Set(names.concat(extra))].sort((a, b) => a.localeCompare(b, 'en'));
    } catch { }
    st.entries = names;
    if (sel) {
      const prev = st.selectedEntry || sel.value;
      sel.innerHTML = names.length
        ? names.map((n) => {
          const tgt = entryTargets.get(n);
          return `<option value="${esc(n)}">${esc(n)}${tgt ? ' → ' + esc(tgt) : ''}</option>`;
        }).join('')
        : '<option value="">（入口字典为空：未登记顶层启发任务）</option>';
      if (names.includes(prev)) { sel.value = prev; st.selectedEntry = prev; }
      else if (names.length) { st.selectedEntry = names[0]; sel.value = names[0]; }
    }
    if (!silent) note('entryList/taskList → ' + names.length + ' 个顶层启发入口');
    if (st.targetMode === 'entry') await syncInspectionForSelection();
  }

  async function doPost() {
    const tgt = resolveCurrentTarget();
    if (!tgt.name) { status('请选择要投递的调试案例或启发任务'); return false; }
    if (!(await ensureSandbox())) return false;

    const resetBeforeEl = $('#sysdbg-clean-post');
    const cleanPost = !resetBeforeEl || resetBeforeEl.checked;
    if (!st.started || cleanPost) {
      if (cleanPost) {
        await op('exit', {});
        st.started = false;
      }
      const sp = await op('inspireStart', { attach: st.attach });
      if (sp && Number(sp.code) === 1) st.started = true;
      st.step = 0;
      st.varLastGood = {};
      st.simTrace = [];
      st.frames = [];
      st.frameCursor = -1;
      st.caseReport = null;
      st.compareReport = null;
      st._refit = true;
    }

    const countEl = $('#sysdbg-count');
    const count = (countEl && Number(countEl.value) > 0) ? Number(countEl.value) : 1;
    const dupEl = $('#sysdbg-dup');
    const dup = (dupEl && dupEl.checked) || count > 1 ? 1 : 0;
    const args = collectActiveArgs();
    const stubs = collectActiveStubs(false);

    const p = await op('taskPost', {
      name: tgt.name,
      stem: tgt.stem || tgt.name,
      count,
      dup,
      args,
      stubs,
      allowAny: true,
    });
    if (!p) return false;
    st.finished = false;
    await doStep();
    return true;
  }

  async function runSingleDbgCaseWithSpec({ tgt, args, stubs, expect, expectStubs, rounds, captureFrames }) {
    const p = await op('dbgCase', {
      name: tgt.name,
      stem: tgt.stem || tgt.name,
      rounds: rounds || 36,
      attach: st.attach,
      stopOnExpect: 1,
      captureFrames: captureFrames ? 1 : 0,
      args,
      stubs,
      expect,
      expectStubs,
    });
    if (!p) return null;
    const framesNormalized = normalizeReturnedFrames(
      p.frames, p.qflow, p.vars, p.lastGoodVars, p.simTrace, p.rounds, p.finished
    );
    const effQflow = (p.qflow && qflowCounts(p.qflow).nodes > 0)
      ? p.qflow
      : (framesNormalized.length ? framesNormalized[framesNormalized.length - 1].qflow : { chains: [], nodes: [], edges: [] });
    return {
      ok: isCasePayloadOk(p),
      rounds: Number(p.rounds) || 0,
      finished: !!p.finished,
      expectSeen: !!p.expectSeen,
      qflow: effQflow,
      vars: p.vars || [],
      lastGoodVars: p.lastGoodVars || [],
      simTrace: p.simTrace || [],
      framesNormalized,
      rawPayload: p,
    };
  }

  // 展开真实子方案时，对底层长轮询阻塞型 UI 表单汇点（如 CalcResultForm/CalcResultError/KBTargetSpecifyConfirm）
  // 保留轻量非阻塞回执桩，使真实中间子方案（如 CalcIntAdd → TwoIntAdd）完整展开并自然收敛，不阻塞 60s 表单工作线程。
  const UI_BLOCKING_FORM_SINKS = {
    CalcResultForm: 'CalcResultForm_DbgReplace',
    CalcResultError: 'CalcResultError_DbgReplace',
    KBTargetSpecifyConfirm: 'KBTargetSpecifyConfirm_DbgReplace',
  };

  function buildRealExpansionStubs(primaryStubs) {
    const out = {};
    for (const [sinkKey, sinkStem] of Object.entries(UI_BLOCKING_FORM_SINKS)) {
      // 仅当该表单汇点不是当前案例唯一直接测试的桩时，才作为底层防阻塞汇点兜底；
      // 若当前案例本身（如 calc-decomp-add）直接测试的就是 CalcIntAdd -> CalcResultForm，则全真模式放开后若未收敛自动回收沙盒进程。
      if (!primaryStubs || !primaryStubs[sinkKey]) {
        out[sinkKey] = sinkStem;
      }
    }
    return out;
  }

  async function doRunCase(forceRealNoStubs) {
    const tgt = resolveCurrentTarget();
    if (!tgt.name) { status('请选择要检验的案例或方案'); return false; }
    if (!(await ensureSandbox())) return false;
    st.playing = false;
    st.compareReport = null;

    const args = collectActiveArgs();
    const baseStubs = collectActiveStubs(false);
    const stubs = forceRealNoStubs ? buildRealExpansionStubs(baseStubs) : baseStubs;
    const expect = parseKvPairs(st.expectText);
    const expectStubs = forceRealNoStubs
      ? []
      : ((tgt.caseObj && Array.isArray(tgt.caseObj.expectStubs))
          ? tgt.caseObj.expectStubs.filter((k) => stubs[k])
          : Object.keys(stubs));

    const snap = await runSingleDbgCaseWithSpec({
      tgt,
      args,
      stubs,
      expect,
      expectStubs,
      rounds: forceRealNoStubs ? Math.max(st.rounds || 36, 24) : (st.rounds || 36),
      captureFrames: true,
    });
    if (!snap) return false;

    st.started = false;
    applyStoredSnapshotToView(snap);
    if (!snap.finished) {
      await recycleSandboxDaemon();
    }
    const modeLabel = forceRealNoStubs ? '全真快跑' : '断言快跑';
    status(`${modeLabel} ${tgt.name}：${snap.ok ? 'PASS' : '已捕获展开态'} · ${snap.rounds} 轮 · 已加载 ${snap.framesNormalized.length} 帧流图轨迹`);
    return snap.ok;
  }

  async function doCompareStubVsReal() {
    if (st.compareRunning) return;
    const tgt = resolveCurrentTarget();
    if (!tgt.name) { status('请先选择一个带子图替换桩的案例或方案'); return; }
    if (!(await ensureSandbox())) return;
    st.compareRunning = true;
    st.playing = false;
    try {
      const args = collectActiveArgs();
      const stubs = collectActiveStubs(false);
      const expect = parseKvPairs(st.expectText);
      const expectStubs = (tgt.caseObj && Array.isArray(tgt.caseObj.expectStubs))
        ? tgt.caseObj.expectStubs.filter((k) => stubs[k])
        : Object.keys(stubs);

      status(`真/桩对比 [1/2] 正在执行全桩模拟：${tgt.stem}…`);
      const stubSnap = await runSingleDbgCaseWithSpec({
        tgt, args, stubs, expect, expectStubs, rounds: st.rounds || 36, captureFrames: true,
      });
      if (!stubSnap) return;
      if (!stubSnap.finished) await recycleSandboxDaemon();

      status(`真/桩对比 [2/2] 正在执行真子方案展开：${tgt.stem}…`);
      const realGuardStubs = buildRealExpansionStubs(stubs);
      const realSnap = await runSingleDbgCaseWithSpec({
        tgt, args, stubs: realGuardStubs, expect, expectStubs: [], rounds: Math.max(st.rounds || 36, 20), captureFrames: true,
      });
      if (!realSnap) return;
      if (!realSnap.finished) await recycleSandboxDaemon();

      st.started = false;
      st.compareReport = {
        caseId: (tgt.caseObj && tgt.caseObj.id) || tgt.stem,
        parentStem: (st.inspection && st.inspection.answerStem) || tgt.stem,
        stubbed: stubSnap,
        real: realSnap,
        activeView: 'real',
      };
      applyStoredSnapshotToView(realSnap);
      status(`真/桩对比完成：全桩(${stubSnap.rounds}轮/${qflowCounts(stubSnap.qflow).chains}链) vs 全真(${realSnap.rounds}轮/${qflowCounts(realSnap.qflow).chains}链)，可在右侧对比卡一键切换流图`);
    } finally {
      st.compareRunning = false;
    }
  }

  async function doBatchRun(explicitKbId, explicitGroupObj) {
    if (st.batchRunning) { st.batchRunning = false; renderStat(); return; }
    await loadCatalogOnce(false);
    const scopeKb = explicitKbId || st.selectedKb;
    let list = [];
    let kbLabel = '';
    if (explicitGroupObj && Array.isArray(explicitGroupObj.cases)) {
      list = explicitGroupObj.cases.map((gc) => st.cases.find((c) => c.id === gc.id) || gc);
      kbLabel = `${explicitGroupObj.debugKBName || scopeKb} · ${explicitGroupObj.title}`;
    } else {
      list = scopeKb === 'ALL'
        ? st.cases
        : st.cases.filter((c) => c.owner === scopeKb);
      const kbObj = st.debugLibs.find((d) => d.dir === scopeKb);
      kbLabel = scopeKb === 'ALL'
        ? `全部 ${st.debugLibs.length} 库 (${list.length}例)`
        : `${(kbObj && kbObj.name) || scopeKb} (${list.length}例)`;
    }
    if (!list.length) { status('当前筛选范围无检验案例'); return; }
    if (!(await ensureSandbox())) return;

    st.batchRunning = true;
    st.compareReport = null;
    st.batchReport = { kbLabel, total: list.length, done: 0, passed: 0, failed: 0, running: true, activeIdx: -1, items: [] };
    renderAll();
    renderSuiteExplorer();

    let runSinceRecycle = 0;
    try {
      for (let i = 0; i < list.length; i++) {
        if (!st.batchRunning) break;
        const c = list[i];
        if (runSinceRecycle >= 12) {
          await recycleSandboxDaemon();
          runSinceRecycle = 0;
        }
        status(`批量检验 [${st.batchReport.done + 1}/${list.length}] ${c.id}…`);
        const snap = await runSingleDbgCaseWithSpec({
          tgt: { name: c.name, stem: c.stem, caseObj: c },
          args: c.args || {},
          stubs: c.stubs || {},
          expect: c.expect || {},
          expectStubs: c.expectStubs || Object.keys(c.stubs || {}),
          rounds: c.rounds || 36,
          captureFrames: list.length <= 12,
        });
        runSinceRecycle++;
        const p = snap && snap.rawPayload;
        const okOne = !!(snap && snap.ok);
        st.batchReport.done++;
        if (okOne) st.batchReport.passed++;
        else st.batchReport.failed++;
        st.batchReport.items.push({
          caseId: c.id,
          id: c.id,
          stem: c.stem,
          ok: okOne,
          rounds: p ? p.rounds : 0,
          passed: p ? (p.passed || 0) : 0,
          failed: p ? (p.failed || 0) : (okOne ? 0 : 1),
          stubPassed: p ? (p.stubPassed || 0) : 0,
          snapshot: snap,
        });
        if (c.stem === 'UiAppRun' && p && !p.finished) {
          await recycleSandboxDaemon();
          runSinceRecycle = 0;
        }
        if (snap && i === list.length - 1) {
          st.batchReport.activeIdx = st.batchReport.items.length - 1;
          applyStoredSnapshotToView(snap);
        } else {
          renderSimTraceAndReport();
          renderStat();
        }
      }
      if (st.batchReport.done === st.batchReport.total) {
        const badgeObj = {
          passed: st.batchReport.passed,
          total: st.batchReport.total,
          ok: st.batchReport.failed === 0,
        };
        if (explicitGroupObj && explicitGroupObj.groupId) {
          st.groupPassBadges[explicitGroupObj.groupId] = badgeObj;
        } else if (scopeKb && scopeKb !== 'ALL') {
          st.kbPassBadges[scopeKb] = badgeObj;
        }
      }
    } finally {
      st.batchRunning = false;
      st.started = false;
      if (st.batchReport) st.batchReport.running = false;
      renderSuiteExplorer();
      renderAll();
      if (st.batchReport) {
        status(`批量检验完成（${st.batchReport.kbLabel}）：${st.batchReport.passed}/${st.batchReport.total} PASS（点击右侧任意案例行可回放其流图）`);
      }
    }
  }

  function bindOnce() {
    const r = root();
    if (!r || st.ready) return;
    st.ready = true;
    try {
      if (window.ResizeObserver) {
        const ro = new ResizeObserver(() => {
          const cv = $('#sysdbg-canvas');
          if (cv && cv.clientWidth > 0 && cv.clientHeight > 0 && st._needDraw) {
            st._needDraw = false;
            st._refit = true;
            draw();
          }
        });
        ro.observe(r);
      }
    } catch (_) { }

    const initSdbgL = window.QAFold ? window.QAFold.get('sysdbg.left', false) : false;
    const initSdbgR = window.QAFold ? window.QAFold.get('sysdbg.right', false) : false;
    const initSdbgLg = window.QAFold ? window.QAFold.get('sysdbg.legend', false) : false;
    const initSdbgSuites = window.QAFold ? window.QAFold.get('sysdbg.suites', false) : false;

    r.innerHTML =
      '<div class="plug-row sysdbg-toolbar">' +
      '  <input class="ide-input" id="sysdbg-id" value="dbg" title="沙盒ID" style="width:66px">' +
      '  <label class="sdbg-chk" title="默认按需路由(attach=0, ~50ms极速重臂)；勾选则挂载全量档案解法字典(attach=1)"><input type="checkbox" id="sysdbg-attach">挂载档案字典</label>' +
      '  <label class="sdbg-chk" title="投递前自动重臂清空旧链，保证单次父子拆分观测干净无残留"><input type="checkbox" id="sysdbg-clean-post" checked>投递前净空</label>' +
      '  <span class="ide-hint" id="sysdbg-stat" style="margin-bottom:0"></span>' +
      '  <span style="margin-left:auto;display:inline-flex;gap:6px;align-items:center">' +
      '    <button class="qa-fold-btn sdbg-suite-toggle' + (initSdbgSuites ? ' is-folded' : '') + '" id="sysdbg-toggle-suites" type="button" title="展开或收起 28 个专属调试知识库与解决方案群全景导航">' + (initSdbgSuites ? '▸ 解决方案群全景' : '▾ 解决方案群全景') + '</button>' +
      '    <button class="qa-fold-btn' + (initSdbgLg ? ' is-folded' : '') + '" id="sysdbg-toggle-legend" type="button" title="折叠或展开节点状态颜色图例">' + (initSdbgLg ? '▸ 图例' : '▾ 图例') + '</button>' +
      '    <button class="qa-fold-btn' + (initSdbgL ? ' is-folded' : '') + '" id="sysdbg-toggle-left" type="button" title="折叠或展开左侧配置与变量快照栏">' + (initSdbgL ? '» 配置栏' : '◧ 配置栏') + '</button>' +
      '    <button class="qa-fold-btn' + (initSdbgR ? ' is-folded' : '') + '" id="sysdbg-toggle-right" type="button" title="折叠或展开右侧轨迹、断言报告与日志栏">' + (initSdbgR ? '« 观测栏' : '◨ 观测栏') + '</button>' +
      '  </span>' +
      '</div>' +
      '<div class="sdbg-suite-panel' + (initSdbgSuites ? ' is-collapsed' : '') + '" id="sysdbg-suite-explorer"></div>' +
      '<div class="plug-row sysdbg-legend-row' + (initSdbgLg ? ' is-collapsed' : '') + '" id="sysdbg-legend-row"><span class="sysdbg-legend" id="sysdbg-legend"></span></div>' +
      '<div class="sysdbg-main' + (initSdbgL ? ' is-left-collapsed' : '') + (initSdbgR ? ' is-right-collapsed' : '') + '" id="sysdbg-main-grid">' +
      '  <div class="dbg-vars sdbg-left-col">' +
      '    <div class="dbg-vars-head dbg-sec-fold" data-sdbg-sec="sysdbg-sec-form"><span>沙盒调试目标与子图替换桩</span><i class="dbg-sec-caret">▸</i></div>' +
      '    <div class="sysdbg-form sdbg-scroll-form" id="sysdbg-sec-form">' +
      '      <label>目标来源<select class="ide-input" id="sysdbg-mode">' +
      '        <option value="case">专属调试库检验案例（28库 · 77例）</option>' +
      '        <option value="entry">工作坊顶层启发入口</option>' +
      '        <option value="solution">任意解决方案拆分检验</option>' +
      '      </select></label>' +
      '      <div id="sysdbg-box-case" class="sdbg-subbox">' +
      '        <label>专属调试知识库<select class="ide-input" id="sysdbg-kb"></select></label>' +
      '        <label>父子拆分检验案例<select class="ide-input" id="sysdbg-case"></select></label>' +
      '        <div class="plug-row" style="margin-bottom:0">' +
      '          <button class="ws-btn ws-btn-small" id="sysdbg-batch" title="顺序执行当前所选调试知识库的全部回归案例">批量检验本库</button>' +
      '          <button class="ws-btn ws-btn-small" id="sysdbg-compare" title="对比『全桩模拟』与『全真子方案展开』两套流图">🔀 真/桩对比</button>' +
      '        </div>' +
      '      </div>' +
      '      <div id="sysdbg-box-entry" class="sdbg-subbox" hidden>' +
      '        <label>顶层启发任务<select class="ide-input" id="sysdbg-task"></select></label>' +
      '        <label title="留空=用与任务同名的真方案；也可指定自定义方案模板">方案模板<input class="ide-input" id="sysdbg-stem" placeholder="（默认自动匹配真方案）"></label>' +
      '        <div class="plug-row" style="margin-bottom:0">' +
      '          <button class="ws-btn ws-btn-small" id="sysdbg-refresh">刷新入口</button>' +
      '        </div>' +
      '      </div>' +
      '      <div id="sysdbg-box-sol" class="sdbg-subbox" hidden>' +
      '        <label>检索解决方案<input class="ide-input" id="sysdbg-sol-filter" placeholder="输入方案名或库名过滤…"></label>' +
      '        <label>目标解决方案<select class="ide-input" id="sysdbg-sol"></select></label>' +
      '      </div>' +
      '      <div class="ide-hint" id="sysdbg-target-meta" style="margin:2px 0"></div>' +
      '      <div class="sdbg-sec-title">1. 按名输入参数（args）</div>' +
      '      <div id="sysdbg-args-box" class="sdbg-kv-list"></div>' +
      '      <input class="ide-input" id="sysdbg-extra-args" placeholder="附加槽绑定: SlotA=1, Flag=true">' +
      '      <div class="sdbg-sec-title">2. 后置启发性子任务替换布桩（stubs）' +
      '        <span class="sdbg-mini-ops"><a href="#" id="sysdbg-stubs-all">全桩</a> · <a href="#" id="sysdbg-stubs-none">全真</a></span>' +
      '      </div>' +
      '      <div id="sysdbg-stubs-box" class="sdbg-stub-list"></div>' +
      '      <div class="sdbg-sec-title">3. 收敛断言与投递控制</div>' +
      '      <input class="ide-input" id="sysdbg-expect" placeholder="期望输出断言: OperandResult=27, Done=1">' +
      '      <div class="plug-row" style="margin-bottom:2px">' +
      '        <label style="flex-direction:row;align-items:center;gap:4px">投递数<input class="ide-input" id="sysdbg-count" type="number" min="1" value="1" style="width:52px"></label>' +
      '        <label class="sysdbg-dup"><input id="sysdbg-dup" type="checkbox">重复</label>' +
      '        <label style="flex-direction:row;align-items:center;gap:4px">快跑轮数<input class="ide-input" id="sysdbg-rounds" type="number" min="4" max="200" value="36" style="width:58px"></label>' +
      '      </div>' +
      '      <div class="plug-row" style="margin-bottom:2px">' +
      '        <button class="ws-btn ws-btn-small ws-btn-accent" id="sysdbg-runcase" title="一键闭环快跑并在画布渲染父子替换流图与逐轮回放时间轴">⚡ 断言快跑看图</button>' +
      '        <button class="ws-btn ws-btn-small" id="sysdbg-runreal" title="不启用任何 *_DbgReplace 替换桩，让真实子方案递归展开执行">全真快跑</button>' +
      '      </div>' +
      '      <div class="plug-row" style="margin-bottom:0">' +
      '        <button class="ws-btn ws-btn-small" id="sysdbg-post">布桩单步</button>' +
      '        <button class="ws-btn ws-btn-small" id="sysdbg-step">步进一轮</button>' +
      '        <button class="ws-btn ws-btn-small" id="sysdbg-play">自动步进</button>' +
      '        <button class="ws-btn ws-btn-small" id="sysdbg-exit">退出</button>' +
      '      </div>' +
      '    </div>' +
      '    <div class="dbg-vars-head dbg-sec-fold" data-sdbg-sec="sysdbg-vars"><span>变量快照（含释放前最后有效值）</span><i class="dbg-sec-caret">▸</i></div>' +
      '    <div class="dbg-vars-list" id="sysdbg-vars"></div>' +
      '  </div>' +
      '  <div class="dbg-flow sysdbg-flow">' +
      '    <div class="sdbg-timeline-bar" id="sysdbg-timeline-bar" hidden></div>' +
      '    <canvas id="sysdbg-canvas"></canvas>' +
      '    <div class="dbg-flow-tip">拖拽平移 · 滚轮缩放 · 双击复位 · 点击任意流图节点或 [概述] 胶囊查看映射/方案三元概述</div>' +
      '  </div>' +
      '  <div class="dbg-vars sdbg-right-col">' +
      '    <div class="dbg-vars-head dbg-sec-fold" data-sdbg-sec="sysdbg-simtrace"><span>模拟原语轨迹（simTrace）</span><i class="dbg-sec-caret">▸</i></div>' +
      '    <div class="sdbg-sim-box" id="sysdbg-simtrace"></div>' +
      '    <div class="dbg-vars-head dbg-sec-fold" data-sdbg-sec="sysdbg-report"><span>闭环断言、真/桩对比与批量报告</span><i class="dbg-sec-caret">▸</i></div>' +
      '    <div class="sdbg-report-box" id="sysdbg-report"></div>' +
      '    <div class="dbg-vars-head dbg-sec-fold" data-sdbg-sec="sysdbg-log"><span>操作日志</span><i class="dbg-sec-caret">▸</i></div>' +
      '    <pre class="plug-out sysdbg-log" id="sysdbg-log"></pre>' +
      '  </div>' +
      '</div>';

    const sdbgGrid = $('#sysdbg-main-grid');
    const sdbgLgRow = $('#sysdbg-legend-row');
    const sdbgSuiteBox = $('#sysdbg-suite-explorer');
    const refitSysdbgCanvas = () => {
      st._refit = true;
      setTimeout(() => { try { draw(); } catch (_) { } window.dispatchEvent(new Event('resize')); }, 30);
    };
    $('#sysdbg-toggle-suites').addEventListener('click', (ev) => {
      const folded = sdbgSuiteBox.classList.toggle('is-collapsed');
      ev.currentTarget.classList.toggle('is-folded', folded);
      if (window.QAFold) window.QAFold.set('sysdbg.suites', folded);
      renderStat();
      refitSysdbgCanvas();
    });
    $('#sysdbg-toggle-left').addEventListener('click', (ev) => {
      const folded = sdbgGrid.classList.toggle('is-left-collapsed');
      ev.currentTarget.textContent = folded ? '» 配置栏' : '◧ 配置栏';
      ev.currentTarget.classList.toggle('is-folded', folded);
      if (window.QAFold) window.QAFold.set('sysdbg.left', folded);
      refitSysdbgCanvas();
    });
    $('#sysdbg-toggle-right').addEventListener('click', (ev) => {
      const folded = sdbgGrid.classList.toggle('is-right-collapsed');
      ev.currentTarget.textContent = folded ? '« 观测栏' : '◨ 观测栏';
      ev.currentTarget.classList.toggle('is-folded', folded);
      if (window.QAFold) window.QAFold.set('sysdbg.right', folded);
      refitSysdbgCanvas();
    });
    $('#sysdbg-toggle-legend').addEventListener('click', (ev) => {
      const folded = sdbgLgRow.classList.toggle('is-collapsed');
      ev.currentTarget.textContent = folded ? '▸ 图例' : '▾ 图例';
      ev.currentTarget.classList.toggle('is-folded', folded);
      if (window.QAFold) window.QAFold.set('sysdbg.legend', folded);
      refitSysdbgCanvas();
    });
    r.querySelectorAll('.dbg-sec-fold[data-sdbg-sec]').forEach((hd) => {
      const targetId = hd.dataset.sdbgSec;
      const foldKey = 'sysdbg.sec.' + targetId;
      const bodyEl = $('#' + targetId, r);
      const initFold = window.QAFold ? window.QAFold.get(foldKey, targetId === 'sysdbg-log') : false;
      if (initFold && bodyEl) {
        hd.classList.add('is-collapsed');
        bodyEl.classList.add('is-sec-hidden');
      }
      hd.addEventListener('click', () => {
        if (!bodyEl) return;
        const next = hd.classList.toggle('is-collapsed');
        bodyEl.classList.toggle('is-sec-hidden', next);
        if (window.QAFold) window.QAFold.set(foldKey, next);
      });
    });

    $('#sysdbg-id').addEventListener('change', (e) => {
      st.sandboxId = e.target.value.trim() || 'dbg';
      st.started = false;
      renderStat();
      autoStart();
    });
    $('#sysdbg-attach').addEventListener('change', (e) => {
      st.attach = e.target.checked ? 1 : 0;
      st.started = false;
      renderStat();
    });
    $('#sysdbg-mode').addEventListener('change', async (e) => {
      st.targetMode = e.target.value;
      renderTargetSelectors();
      if (st.targetMode === 'entry' && !st.entries.length) await refreshTasks(true);
      await syncInspectionForSelection();
    });
    $('#sysdbg-kb').addEventListener('change', async (e) => {
      st.selectedKb = e.target.value;
      if (st.selectedKb !== 'ALL') {
        st.activeSuiteKb = st.selectedKb;
        renderSuiteExplorer();
      }
      renderTargetSelectors();
      await syncInspectionForSelection();
    });
    $('#sysdbg-case').addEventListener('change', async (e) => {
      st.selectedCaseId = e.target.value;
      renderSuiteExplorer();
      await syncInspectionForSelection();
    });
    $('#sysdbg-task').addEventListener('change', async (e) => {
      st.selectedEntry = e.target.value;
      await syncInspectionForSelection();
    });
    $('#sysdbg-sol-filter').addEventListener('input', async (e) => {
      st.solFilter = e.target.value;
      const prev = st.selectedSol;
      renderTargetSelectors();
      if (st.selectedSol !== prev) await syncInspectionForSelection();
    });
    $('#sysdbg-sol').addEventListener('change', async (e) => {
      st.selectedSol = e.target.value;
      await syncInspectionForSelection();
    });
    $('#sysdbg-extra-args').addEventListener('input', (e) => {
      st.extraArgsText = e.target.value;
    });
    $('#sysdbg-expect').addEventListener('input', (e) => {
      st.expectText = e.target.value;
      renderSimTraceAndReport();
    });
    $('#sysdbg-rounds').addEventListener('change', (e) => {
      st.rounds = Math.max(4, Number(e.target.value) || 36);
    });
    $('#sysdbg-stubs-all').addEventListener('click', (e) => {
      e.preventDefault();
      Object.values(st.stubConfigs).forEach((c) => { if (c) c.enabled = true; });
      renderConfigForm();
      renderStat();
    });
    $('#sysdbg-stubs-none').addEventListener('click', (e) => {
      e.preventDefault();
      Object.values(st.stubConfigs).forEach((c) => { if (c) c.enabled = false; });
      renderConfigForm();
      renderStat();
    });

    $('#sysdbg-refresh').addEventListener('click', () => refreshTasks(false));
    $('#sysdbg-post').addEventListener('click', doPost);
    $('#sysdbg-runcase').addEventListener('click', () => doRunCase(false));
    $('#sysdbg-runreal').addEventListener('click', () => doRunCase(true));
    $('#sysdbg-compare').addEventListener('click', doCompareStubVsReal);
    $('#sysdbg-batch').addEventListener('click', () => doBatchRun(null, null));
    $('#sysdbg-step').addEventListener('click', doStep);
    $('#sysdbg-play').addEventListener('click', async () => {
      if (st.playing) { st.playing = false; renderStat(); return; }
      st.playing = true; renderStat();
      try {
        while (st.playing && !st.finished) {
          if (!(await doStep())) break;
          await new Promise((r2) => setTimeout(r2, 70));
        }
      } catch (e) {
        console.error('[sysdbg] auto-step stopped:', e);
        note('自动步进中断：' + (e && e.message ? e.message : String(e)));
      } finally {
        st.playing = false; renderStat();
      }
    });
    $('#sysdbg-exit').addEventListener('click', async () => {
      st.playing = false;
      st.batchRunning = false;
      await op('exit', {});
      st.started = false; st.step = 0; st.finished = false; st.qflow = null; st.vars = [];
      st.varLastGood = {}; st.simTrace = []; st.frames = []; st.frameCursor = -1;
      st.caseReport = null; st.compareReport = null;
      st._flowSig = '';
      renderAll();
    });
    renderAll();
    loadCatalogOnce(false);
  }

  window.addEventListener('qa-tab-open', (e) => {
    if (e.detail !== 'sysdbg') return;
    bindOnce();
    autoStart();
    st._refit = true;
    st._needDraw = false;
    setTimeout(() => { try { draw(); } catch (_) { } }, 0);
  });

  (function armBoot() {
    let tries = 0;
    const tick = () => {
      if (st.started || ++tries > 60) return;
      if (!window.QAPluginHost ||
          (window.DataSource && DataSource.mode && DataSource.mode !== 'live')) {
        setTimeout(tick, 3000);
        return;
      }
      bindOnce();
      autoStart();
      setTimeout(tick, 5000);
    };
    const kick = () => setTimeout(tick, 1200);
    if (document.readyState === 'loading') window.addEventListener('DOMContentLoaded', kick);
    else kick();
  })();
})();
