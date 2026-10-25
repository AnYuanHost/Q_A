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
      '  <input class="ide-input" id="sb-archive" placeholder="档案SI(如 655400) 或留空用脚本名" style="width:220px">' +
      '  <input class="ide-input" id="sb-name" placeholder="脚本名(如 ServicePing)" style="width:140px">' +
      '  <button class="ws-btn ws-btn-small" id="sb-run">试运行</button>' +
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
            return '<div class="plug-item"><b>' + esc(s.id) + '</b><span>' + esc(st) + '</span>' +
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
      if (!a) return;
      ev.preventDefault();
      op(a.dataset.id, a.dataset.op);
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

    host.bus.on('sandbox-trace', (p) => { if (p) refresh(); });
    refresh();
    return { title: '沙盒监视', element: el };
  });
})();
