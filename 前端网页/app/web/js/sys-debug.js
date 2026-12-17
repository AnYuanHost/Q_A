/**
 * 系统调试工作区（对齐沙盒调试模式 SandboxDebug_KRS + 16 个 <Domain>_Debug_KRS）：
 *
 * 统一八段式链路：
 *   1.自检(status) → 2.布防(inspire.start) → 3.子图替换布桩(stubs: Child -> *_DbgReplace)
 *   → 4.登记路由(task.register + 未打桩 refs) → 5.按名绑参投递(task.post + named args)
 *   → 6.逐轮泵进(step × N, 原生 SolutionReplace 子图替换) → 7.观测断言(qflow + vars + simTrace + expect)
 *   → 8.收场(exit)
 *
 * 同时支持一键闭环断言（sandbox.dbg.case）与按专属调试知识库批量回归检验。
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
    attach: 0,
    step: 0,
    finished: false,
    qflow: null,
    vars: [],
    varLastGood: {},
    simTrace: [],
    caseReport: null,
    batchReport: null,
    solution: '',
    log: [],

    // 目录与当前目标状态
    targetMode: 'case', // 'case' | 'entry' | 'solution'
    catalogLoaded: false,
    debugLibs: [],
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
    argValues: {},      // { ParamName: number | boolean }
    extraArgsText: '',  // "Key=Val, ..."
    stubConfigs: {},    // { TaskKey: { enabled: bool, stem: string, outText: string, isBool: bool } }
    expectText: '',     // "OutSlot=Val, ..."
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
    // 合并案例或附加参数框中的键值
    for (const [k, v] of Object.entries(st.argValues)) {
      if (!Object.prototype.hasOwnProperty.call(out, k) && v !== '' && v != null) {
        out[k] = typeof v === 'boolean' ? v : (Number(v) >>> 0);
      }
    }
    const extra = parseKvPairs(st.extraArgsText);
    for (const [k, v] of Object.entries(extra)) out[k] = v;
    return out;
  }

  function collectActiveStubs() {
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

  async function loadCatalogOnce(force) {
    if (st.catalogLoaded && !force) return;
    try {
      const cat = await call('debugCatalog', {});
      if (cat && cat.ok) {
        st.debugLibs = Array.isArray(cat.debugLibs) ? cat.debugLibs : [];
        st.cases = Array.isArray(cat.cases) ? cat.cases : [];
        st.stubsByTask = (cat.stubsByTask && typeof cat.stubsByTask === 'object') ? cat.stubsByTask : {};
        st.solutions = Array.isArray(cat.solutions) ? cat.solutions : [];
        st.catalogLoaded = true;
        if (!st.selectedCaseId && st.cases.length) {
          st.selectedCaseId = st.cases[0].id;
        }
        if (!st.selectedSol && st.solutions.length) {
          const def = st.solutions.find((x) => x.stem === 'CalcIntAdd') || st.solutions[0];
          st.selectedSol = def.stem;
        }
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
      const cat = await call('debugCatalog', { stem: tgt.stem });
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
        // 非案例模式：默认对存在专属调试库 *_DbgReplace 且非自环的 Untractable 子任务开启子图替换桩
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
    // 案例里声明了孙层/跨层替换桩（不在父图2 直接子节点中）也一并纳入展示与开关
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
      ctx.fillStyle = '#5c6670'; ctx.font = '12px sans-serif'; ctx.textAlign = 'center';
      ctx.fillText('（选择调试案例或方案 → 点击「布桩并投递」观察父子子图替换）', w / 2, h / 2);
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

  function renderSimTraceAndReport() {
    const simEl = $('#sysdbg-simtrace');
    if (simEl) {
      if (!st.simTrace || !st.simTrace.length) {
        simEl.innerHTML = '<div class="ide-hint" style="margin:0">尚无模拟原语命中记录（启用 *_DbgReplace 子图替换后步进或快跑可捕获）</div>';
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

    if (st.batchReport) {
      const br = st.batchReport;
      const allOk = br.failed === 0 && br.done === br.total;
      htmlParts.push(
        `<div class="sdbg-rep-box ${allOk ? 'is-ok' : (br.failed > 0 ? 'is-fail' : '')}">` +
        `<div class="sdbg-rep-head">` +
        `<b>批量检验 · ${esc(br.kbLabel)}</b>` +
        `<span>${br.passed}/${br.total} PASS${br.failed ? ' · ' + br.failed + ' FAIL' : ''}${br.running ? '（进行中…）' : ''}</span>` +
        `</div>` +
        `<div class="sdbg-batch-list">` +
        br.items.map((it) =>
          `<div class="sdbg-rep-line ${it.ok ? 'is-ok' : 'is-fail'}">` +
          `<b>${it.ok ? 'PASS' : 'FAIL'}</b> ` +
          `<span>${esc(it.id)} (${esc(it.stem)}) · ${it.rounds || 0}轮 · 槽=${it.passed}/${it.passed + it.failed} · 桩=${it.stubPassed || 0}</span>` +
          `</div>`
        ).join('') +
        `</div></div>`
      );
    }

    const rep = st.caseReport || (st.finished ? evaluateLiveExpect() : null);
    if (rep) {
      const okAll = Number(rep.failed || 0) === 0 && Number(rep.stubFailed || 0) === 0 && !!rep.finished;
      const tag = rep.source === 'live' ? '步进收敛校验' : 'dbg.case 闭环断言';
      htmlParts.push(
        `<div class="sdbg-rep-box ${okAll ? 'is-ok' : 'is-fail'}">` +
        `<div class="sdbg-rep-head">` +
        `<b>${esc(tag)} · ${okAll ? 'PASS' : (rep.finished ? 'ASSERT FAIL' : '未收敛')}</b>` +
        `<span>${Number(rep.rounds) || 0} 轮 · 槽 ${rep.passed || 0}/${(rep.passed || 0) + (rep.failed || 0)}` +
        `${(rep.stubReports && rep.stubReports.length) ? ` · 桩 ${rep.stubPassed || 0}/${(rep.stubPassed || 0) + (rep.stubFailed || 0)}` : ''}</span>` +
        `</div>` +
        ((rep.reports || []).map((r) =>
          `<div class="sdbg-rep-line ${r.ok ? 'is-ok' : 'is-fail'}">` +
          `<b>${r.ok ? 'OK' : 'FAIL'}</b> <code>${esc(r.name)}</code> 期望=${esc(r.expect)} 实测=${esc(r.got)}` +
          `</div>`
        ).join('')) +
        ((rep.stubReports || []).map((sr) =>
          `<div class="sdbg-rep-line ${sr.ok ? 'is-ok' : 'is-fail'}">` +
          `<b>${sr.ok ? 'STUB' : 'MISS'}</b> <code>${esc(sr.taskKey)}</code> 替换命中=${Number(sr.calls) || 0}次` +
          `</div>`
        ).join('')) +
        `</div>`
      );
    }

    repEl.innerHTML = htmlParts.length
      ? htmlParts.join('')
      : '<div class="ide-hint" style="margin:0">配置收敛期望或选择专属调试库案例后，点击「断言快跑」生成闭环校验报告</div>';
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
    el.textContent = `沙盒=${st.sandboxId} · ${st.started ? '启发循环就绪' : '待启动'} · 第 ${st.step} 轮` +
      `${st.finished ? ' · 已收敛' : ''} · ${c.chains} 链 / ${c.nodes} 节点 / ${c.edges} 边` +
      ` · 替换桩 ${activeStubs} 个 · 模拟命中 ${simHits} 次`;
    const pb = $('#sysdbg-play');
    if (pb) pb.textContent = st.playing ? '停止' : '自动步进';
    const bb = $('#sysdbg-batch');
    if (bb) bb.textContent = st.batchRunning ? '停止批量' : '批量检验本库';
  }

  function renderTargetSelectors() {
    const modeEl = $('#sysdbg-mode');
    if (modeEl && modeEl.value !== st.targetMode) modeEl.value = st.targetMode;

    const boxCase = $('#sysdbg-box-case');
    const boxEntry = $('#sysdbg-box-entry');
    const boxSol = $('#sysdbg-box-sol');
    if (boxCase) boxCase.hidden = st.targetMode !== 'case';
    if (boxEntry) boxEntry.hidden = st.targetMode !== 'entry';
    if (boxSol) boxSol.hidden = st.targetMode !== 'solution';

    const kbSel = $('#sysdbg-kb');
    if (kbSel) {
      const opts = [`<option value="ALL">全部 16 个专属调试库（${st.cases.length} 条案例）</option>`]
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
        targetHint.textContent = `父任务键: ${tgt.name} · 方案: ${tgt.stem}${srcNote}`;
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
            `<span class="sdbg-badge">${esc(kbLabel)}</span>` +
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
      }
    }

    if (expInput && expInput.value !== st.expectText) expInput.value = st.expectText;
    if (roundsInput && Number(roundsInput.value) !== st.rounds) roundsInput.value = String(st.rounds);
  }

  function renderAll() {
    renderStat();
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
      st.step = Number(p.step) || st.step;
      st.finished = !!p.finished;
      st.solution = p.solution || st.solution;
      st.vars = Array.isArray(p.vars) ? captureVars(p.vars) : [];
      if (Array.isArray(p.simTrace)) st.simTrace = p.simTrace;
      st.qflow = (p.qflow && typeof p.qflow === 'object') ? p.qflow
        : { source: '', chains: [], nodes: [], edges: [] };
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
      st.caseReport = null;
      st._refit = true;
    }

    const countEl = $('#sysdbg-count');
    const count = (countEl && Number(countEl.value) > 0) ? Number(countEl.value) : 1;
    const dupEl = $('#sysdbg-dup');
    const dup = (dupEl && dupEl.checked) || count > 1 ? 1 : 0;
    const args = collectActiveArgs();
    const stubs = collectActiveStubs();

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

  async function doRunCase() {
    const tgt = resolveCurrentTarget();
    if (!tgt.name) { status('请选择要检验的案例或方案'); return false; }
    if (!(await ensureSandbox())) return false;
    st.playing = false;

    const args = collectActiveArgs();
    const stubs = collectActiveStubs();
    const expect = parseKvPairs(st.expectText);
    const expectStubs = (tgt.caseObj && Array.isArray(tgt.caseObj.expectStubs))
      ? tgt.caseObj.expectStubs.filter((k) => stubs[k])
      : Object.keys(stubs);

    const p = await op('dbgCase', {
      name: tgt.name,
      stem: tgt.stem || tgt.name,
      rounds: st.rounds || 36,
      attach: st.attach,
      stopOnExpect: 1,
      args,
      stubs,
      expect,
      expectStubs,
    });
    if (!p) return false;

    st.started = false; // dbg.case 收尾自带 clean exit
    st.step = Number(p.rounds) || 0;
    st.finished = !!p.finished;
    st.varLastGood = {};
    if (Array.isArray(p.lastGoodVars)) captureVars(p.lastGoodVars);
    st.vars = Array.isArray(p.vars) ? captureVars(p.vars) : [];
    st.simTrace = Array.isArray(p.simTrace) ? p.simTrace : [];
    st.caseReport = Object.assign({ source: 'dbgCase' }, p);
    renderAll();
    const okAll = Number(p.failed || 0) === 0 && Number(p.stubFailed || 0) === 0 && !!p.finished;
    status(`断言快跑 ${tgt.name}：${okAll ? 'PASS' : 'FAIL'} · ${st.step} 轮 · 槽 ${p.passed || 0}/${(p.passed || 0) + (p.failed || 0)} · 桩 ${p.stubPassed || 0}`);
    return okAll;
  }

  async function doBatchRun() {
    if (st.batchRunning) { st.batchRunning = false; renderStat(); return; }
    await loadCatalogOnce(false);
    const list = st.selectedKb === 'ALL'
      ? st.cases
      : st.cases.filter((c) => c.owner === st.selectedKb);
    if (!list.length) { status('当前筛选范围无检验案例'); return; }
    if (!(await ensureSandbox())) return;

    const kbObj = st.debugLibs.find((d) => d.dir === st.selectedKb);
    const kbLabel = st.selectedKb === 'ALL' ? `全部16库 (${list.length}例)` : ((kbObj && kbObj.name) || st.selectedKb);

    st.batchRunning = true;
    st.batchReport = { kbLabel, total: list.length, done: 0, passed: 0, failed: 0, running: true, items: [] };
    renderAll();

    try {
      for (const c of list) {
        if (!st.batchRunning) break;
        status(`批量检验 [${st.batchReport.done + 1}/${list.length}] ${c.id}…`);
        const p = await op('dbgCase', {
          name: c.name,
          stem: c.stem,
          rounds: c.rounds || 36,
          attach: 0,
          stopOnExpect: 1,
          args: c.args || {},
          stubs: c.stubs || {},
          expect: c.expect || {},
          expectStubs: c.expectStubs || [],
        });
        const okOne = !!(p && Number(p.code) === 1 && p.finished &&
          Number(p.failed || 0) === 0 && Number(p.stubFailed || 0) === 0);
        st.batchReport.done++;
        if (okOne) st.batchReport.passed++;
        else st.batchReport.failed++;
        st.batchReport.items.push({
          id: c.id,
          stem: c.stem,
          ok: okOne,
          rounds: p ? p.rounds : 0,
          passed: p ? (p.passed || 0) : 0,
          failed: p ? (p.failed || 0) : 1,
          stubPassed: p ? (p.stubPassed || 0) : 0,
        });
        if (p && Array.isArray(p.simTrace)) st.simTrace = p.simTrace;
        renderSimTraceAndReport();
        renderStat();
      }
    } finally {
      st.batchRunning = false;
      st.started = false;
      if (st.batchReport) st.batchReport.running = false;
      renderAll();
      if (st.batchReport) {
        status(`批量检验完成（${st.batchReport.kbLabel}）：${st.batchReport.passed}/${st.batchReport.total} PASS`);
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

    r.innerHTML =
      '<div class="plug-row sysdbg-toolbar">' +
      '  <input class="ide-input" id="sysdbg-id" value="dbg" title="沙盒ID" style="width:72px">' +
      '  <label class="sdbg-chk" title="默认按需路由(attach=0, ~50ms极速重臂)；勾选则挂载全量档案解法字典(attach=1)"><input type="checkbox" id="sysdbg-attach">挂载档案字典</label>' +
      '  <label class="sdbg-chk" title="投递前自动重臂清空旧链，保证单次父子拆分观测干净无残留"><input type="checkbox" id="sysdbg-clean-post" checked>投递前净空重臂</label>' +
      '  <span class="ide-hint" id="sysdbg-stat" style="margin-bottom:0"></span>' +
      '  <span style="margin-left:auto;display:inline-flex;gap:6px;align-items:center">' +
      '    <button class="qa-fold-btn' + (initSdbgLg ? ' is-folded' : '') + '" id="sysdbg-toggle-legend" type="button" title="折叠或展开节点状态颜色图例">' + (initSdbgLg ? '▸ 图例' : '▾ 图例') + '</button>' +
      '    <button class="qa-fold-btn' + (initSdbgL ? ' is-folded' : '') + '" id="sysdbg-toggle-left" type="button" title="折叠或展开左侧配置与变量快照栏">' + (initSdbgL ? '» 配置栏' : '◧ 配置栏') + '</button>' +
      '    <button class="qa-fold-btn' + (initSdbgR ? ' is-folded' : '') + '" id="sysdbg-toggle-right" type="button" title="折叠或展开右侧轨迹、断言报告与日志栏">' + (initSdbgR ? '« 观测栏' : '◨ 观测栏') + '</button>' +
      '  </span>' +
      '</div>' +
      '<div class="plug-row sysdbg-legend-row' + (initSdbgLg ? ' is-collapsed' : '') + '" id="sysdbg-legend-row"><span class="sysdbg-legend" id="sysdbg-legend"></span></div>' +
      '<div class="sysdbg-main' + (initSdbgL ? ' is-left-collapsed' : '') + (initSdbgR ? ' is-right-collapsed' : '') + '" id="sysdbg-main-grid">' +
      '  <div class="dbg-vars sdbg-left-col">' +
      '    <div class="dbg-vars-head dbg-sec-fold" data-sdbg-sec="sysdbg-sec-form"><span>沙盒调试目标与子图替换桩</span><i class="dbg-sec-caret">▸</i></div>' +
      '    <div class="sysdbg-form sdbg-scroll-form" id="sysdbg-sec-form">' +
      '      <label>目标来源<select class="ide-input" id="sysdbg-mode">' +
      '        <option value="case">专属调试库检验案例（25库 · 71例）</option>' +
      '        <option value="entry">工作坊顶层启发入口</option>' +
      '        <option value="solution">任意解决方案拆分检验</option>' +
      '      </select></label>' +
      '      <div id="sysdbg-box-case" class="sdbg-subbox">' +
      '        <label>专属调试知识库<select class="ide-input" id="sysdbg-kb"></select></label>' +
      '        <label>父子拆分检验案例<select class="ide-input" id="sysdbg-case"></select></label>' +
      '        <div class="plug-row" style="margin-bottom:0">' +
      '          <button class="ws-btn ws-btn-small" id="sysdbg-batch" title="顺序执行当前所选调试知识库的全部回归案例">批量检验本库</button>' +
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
      '        <button class="ws-btn ws-btn-small ws-btn-accent" id="sysdbg-post">布桩并投递</button>' +
      '        <button class="ws-btn ws-btn-small" id="sysdbg-runcase" title="调用内核 sandbox.dbg.case 一键完成布防→布桩→绑参→泵进→断言">断言快跑</button>' +
      '      </div>' +
      '      <div class="plug-row" style="margin-bottom:0">' +
      '        <button class="ws-btn ws-btn-small" id="sysdbg-step">步进一轮</button>' +
      '        <button class="ws-btn ws-btn-small" id="sysdbg-play">自动步进</button>' +
      '        <button class="ws-btn ws-btn-small" id="sysdbg-rearm">重臂</button>' +
      '        <button class="ws-btn ws-btn-small" id="sysdbg-exit">退出</button>' +
      '      </div>' +
      '    </div>' +
      '    <div class="dbg-vars-head dbg-sec-fold" data-sdbg-sec="sysdbg-vars"><span>变量快照（含释放前最后有效值）</span><i class="dbg-sec-caret">▸</i></div>' +
      '    <div class="dbg-vars-list" id="sysdbg-vars"></div>' +
      '  </div>' +
      '  <div class="dbg-flow sysdbg-flow"><canvas id="sysdbg-canvas"></canvas>' +
      '    <div class="dbg-flow-tip">拖拽平移 · 滚轮缩放 · 双击复位（父链向右展开 SolutionReplace 子图替换链）</div></div>' +
      '  <div class="dbg-vars sdbg-right-col">' +
      '    <div class="dbg-vars-head dbg-sec-fold" data-sdbg-sec="sysdbg-simtrace"><span>模拟原语轨迹（simTrace）</span><i class="dbg-sec-caret">▸</i></div>' +
      '    <div class="sdbg-sim-box" id="sysdbg-simtrace"></div>' +
      '    <div class="dbg-vars-head dbg-sec-fold" data-sdbg-sec="sysdbg-report"><span>闭环断言与批量检验报告</span><i class="dbg-sec-caret">▸</i></div>' +
      '    <div class="sdbg-report-box" id="sysdbg-report"></div>' +
      '    <div class="dbg-vars-head dbg-sec-fold" data-sdbg-sec="sysdbg-log"><span>操作日志</span><i class="dbg-sec-caret">▸</i></div>' +
      '    <pre class="plug-out sysdbg-log" id="sysdbg-log"></pre>' +
      '  </div>' +
      '</div>';

    const sdbgGrid = $('#sysdbg-main-grid');
    const sdbgLgRow = $('#sysdbg-legend-row');
    const refitSysdbgCanvas = () => {
      st._refit = true;
      setTimeout(() => { try { draw(); } catch (_) { } window.dispatchEvent(new Event('resize')); }, 30);
    };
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
      renderTargetSelectors();
      await syncInspectionForSelection();
    });
    $('#sysdbg-case').addEventListener('change', async (e) => {
      st.selectedCaseId = e.target.value;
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
    $('#sysdbg-runcase').addEventListener('click', doRunCase);
    $('#sysdbg-batch').addEventListener('click', doBatchRun);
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
    $('#sysdbg-rearm').addEventListener('click', async () => {
      st.playing = false;
      const p = await op('inspireStart', { attach: st.attach });
      if (p && Number(p.code) === 1) st.started = true;
      st.step = 0; st.finished = false; st.qflow = null; st.vars = [];
      st.varLastGood = {}; st.simTrace = []; st.caseReport = null;
      st._flowSig = '';
      renderAll();
    });
    $('#sysdbg-exit').addEventListener('click', async () => {
      st.playing = false;
      st.batchRunning = false;
      await op('exit', {});
      st.started = false; st.step = 0; st.finished = false; st.qflow = null; st.vars = [];
      st.varLastGood = {}; st.simTrace = []; st.caseReport = null;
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
