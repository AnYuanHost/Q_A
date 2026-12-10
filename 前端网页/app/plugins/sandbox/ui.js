/**
 * 沙盒监视（前端侧）：沙盒列表 / 生命周期操作 / sandbox.run 轨迹 / 日志尾部
 */
(function () {
  'use strict';

  const esc = (s) => String(s == null ? '' : s).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');

  window.QAPluginHost.registerUI('sandbox', (host) => {
    const el = document.createElement('div');
    el.className = 'plug-panel';
    el.innerHTML =
      '<div class="plug-row">' +
      '  <button class="ws-btn ws-btn-small" id="sb-refresh">刷新</button>' +
      '  <button class="ws-btn ws-btn-small ws-btn-accent" id="sb-create">新建沙盒</button>' +
      '  <span class="ide-hint" id="sb-stat">—</span>' +
      '</div>' +
      '<div class="plug-list" id="sb-list"></div>' +
      '<div class="plug-row" id="sb-runrow" hidden>' +
      '  <input class="ide-input" id="sb-archive" placeholder="档案SI(如 655400) 或留空用脚本名" style="width:200px">' +
      '  <input class="ide-input" id="sb-name" placeholder="脚本/案例名(如 CalcIntAdd)" style="width:150px">' +
      '  <button class="ws-btn ws-btn-small" id="sb-run">试运行</button>' +
      '  <button class="ws-btn ws-btn-small ws-btn-accent" id="sb-dbgcase" title="按沙盒调试模式执行闭环断言">案例断言</button>' +
      '</div>' +
      '<div class="plug-out" id="sb-out" hidden></div>';

    let current = null;

    async function refresh() {
      try {
        const r = await host.call('sandbox', 'list', {});
        const items = r.sandboxes || [];
        el.querySelector('#sb-stat').textContent = items.length + ' 个沙盒';
        el.querySelector('#sb-list').innerHTML = items.length
          ? items.map((s) => {
            const st = s.running ? '运行中 pid=' + (s.pids || []).join(',') : (s.status || 'stopped');
            if (s.running && !current) { current = s.id; el.querySelector('#sb-runrow').hidden = false; }
            return '<div class="plug-item' + (current === s.id ? ' is-active' : '') + '" data-pick="' + esc(s.id) + '"><b>' + esc(s.id) + '</b><span>' + esc(st) + '</span>' +
              '<span class="plug-ops">' +
              '<a href="#" data-op="start" data-id="' + esc(s.id) + '">启动</a> ' +
              '<a href="#" data-op="stop" data-id="' + esc(s.id) + '">停止</a> ' +
              '<a href="#" data-op="reset" data-id="' + esc(s.id) + '">重置</a> ' +
              '<a href="#" data-op="inspect" data-id="' + esc(s.id) + '">状态</a> ' +
              '<a href="#" data-op="log" data-id="' + esc(s.id) + '">日志</a> ' +
              '<a href="#" data-op="destroy" data-id="' + esc(s.id) + '">销毁</a>' +
              '</span></div>';
          }).join('')
          : '<div class="plug-item plug-empty">无沙盒——点"新建沙盒"创建副本</div>';
      } catch (e) {
        el.querySelector('#sb-stat').textContent = '查询失败：' + e.message;
      }
    }

    async function op(id, name) {
      const out = el.querySelector('#sb-out');
      try {
        host.status('沙盒 ' + id + '：' + name + '…');
        const r = await host.call('sandbox', name, { id });
        out.hidden = false;
        out.textContent = JSON.stringify(r, null, 2).slice(0, 4000);
        host.status('沙盒 ' + id + '：' + name + ' 完成');
        if (name === 'start') { current = id; el.querySelector('#sb-runrow').hidden = false; }
        refresh();
      } catch (e) {
        host.status('沙盒 ' + id + '：' + name + ' 失败——' + e.message);
        out.hidden = false;
        out.textContent = String(e.message);
      }
    }

    el.querySelector('#sb-list').addEventListener('click', (ev) => {
      const a = ev.target.closest('a[data-op]');
      if (a) {
        ev.preventDefault();
        op(a.dataset.id, a.dataset.op);
        return;
      }
      const row = ev.target.closest('[data-pick]');
      if (row) {
        current = row.dataset.pick;
        el.querySelector('#sb-runrow').hidden = false;
        refresh();
      }
    });

    el.querySelector('#sb-create').addEventListener('click', async () => {
      try {
        host.status('创建沙盒（复制内核布局）…');
        const r = await host.call('sandbox', 'create', {});
        host.status('沙盒已创建：' + r.id);
        refresh();
      } catch (e) { host.status('创建失败：' + e.message); }
    });

    el.querySelector('#sb-refresh').addEventListener('click', refresh);

    el.querySelector('#sb-run').addEventListener('click', async () => {
      if (!current) return;
      const out = el.querySelector('#sb-out');
      const params = { id: current };
      const a = el.querySelector('#sb-archive').value.trim();
      const n = el.querySelector('#sb-name').value.trim();
      if (a) params.archive = Number(a);
      else if (n) params.name = n;
      else { host.status('填档案 SI 或脚本名'); return; }
      try {
        host.status('sandbox.run 中…');
        const r = await host.call('sandbox', 'run', params);
        out.hidden = false;
        const p = r.payload || {};
        const ticks = (p.trace || []).length;
        out.textContent = 'code=' + p.code + ' ticks=' + p.ticks + ' timeout=' + p.timeout +
          '\n' + (p.trace || []).map((t) => {
            const c = t.snapshot && t.snapshot.counts || [];
            return '#' + t.tick + ' ' + c.map((x) => (x.state || '?') + '=' + (x.count || 0)).join(' ');
          }).join('\n');
        host.status('sandbox.run 完成：' + ticks + ' 轮快照');
      } catch (e) { host.status('sandbox.run 失败：' + e.message); }
    });

    el.querySelector('#sb-dbgcase').addEventListener('click', async () => {
      if (!current) { host.status('请先点选运行中的沙盒（如 dbg 或 script）'); return; }
      const out = el.querySelector('#sb-out');
      const n = el.querySelector('#sb-name').value.trim();
      if (!n) { host.status('请填方案名或检验案例 id（如 CalcIntAdd 或 calc-decomp-add）'); return; }
      try {
        host.status('执行案例闭环断言…');
        const cat = await host.call('sandbox', 'debugCatalog', { stem: n });
        const hitCase = (cat && Array.isArray(cat.cases))
          ? cat.cases.find((c) => c.id === n || c.stem === n || c.name === n)
          : null;
        const req = hitCase ? {
          id: current,
          name: hitCase.name,
          stem: hitCase.stem,
          rounds: hitCase.rounds || 32,
          args: hitCase.args || {},
          stubs: hitCase.stubs || {},
          expect: hitCase.expect || {},
          expectStubs: hitCase.expectStubs || [],
        } : {
          id: current,
          name: n,
          stem: n,
          rounds: 32,
          stubs: (cat && cat.inspection && Array.isArray(cat.inspection.heuristicChildren))
            ? Object.fromEntries(cat.inspection.heuristicChildren.filter((h) => h.hasStub).map((h) => [h.taskKey, h.stubStem]))
            : {},
        };
        const r = await host.call('sandbox', 'dbgCase', req);
        const p = (r && r.payload) || {};
        out.hidden = false;
        out.textContent = `[${hitCase ? hitCase.id : n}] code=${p.code} finished=${p.finished} rounds=${p.rounds}` +
          ` passed=${p.passed || 0} failed=${p.failed || 0} stubPassed=${p.stubPassed || 0} stubFailed=${p.stubFailed || 0}\n` +
          ((p.reports || []).map((x) => `  [${x.ok ? 'OK' : 'FAIL'}] ${x.name}: expect=${x.expect} got=${x.got}`).join('\n')) +
          ((p.stubReports || []).length ? '\n' + (p.stubReports || []).map((x) => `  [${x.ok ? 'STUB' : 'MISS'}] ${x.taskKey}: calls=${x.calls}`).join('\n') : '') +
          ((p.simTrace || []).length ? '\n  simTrace: ' + (p.simTrace || []).map((t) => `${t.domainLib}:${t.taskKey}×${t.calls}(out=${t.lastOut})`).join(', ') : '');
        host.status(`案例断言完成：passed=${p.passed || 0}/${(p.passed || 0) + (p.failed || 0)} · stubPassed=${p.stubPassed || 0}`);
      } catch (e) {
        out.hidden = false;
        out.textContent = String(e.message || e);
        host.status('案例断言失败：' + e.message);
      }
    });

    host.bus.on('sandbox-trace', (p) => { if (p) refresh(); });
    refresh();
    return { title: '沙盒监视', element: el };
  });
})();
