/**
 * 脚本库（前端侧）—— 已加载方案浏览 → 执行 → 源编辑 → 编译归档注册 → 打包。
 */
(function () {
  'use strict';

  const esc = (s) => String(s == null ? '' : s)
    .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;');

  window.QAPluginHost.registerUI('script-library', (host) => {
    const el = document.createElement('div');
    el.className = 'plug-panel';
    el.innerHTML =
      '<div class="plug-row">' +
      '  <input class="plug-input" id="sl-ctx" placeholder="语境SI(默认7)" style="width:110px" />' +
      '  <button class="ws-btn ws-btn-small" id="sl-refresh">刷新</button>' +
      '  <button class="ws-btn ws-btn-small" id="sl-packall">打包全部</button>' +
      '  <button class="ws-btn ws-btn-small" id="sl-new">新建</button>' +
      '</div>' +
      '<div class="plug-stat" id="sl-stat"></div>' +
      '<div class="plug-list" id="sl-list"></div>' +
      '<div id="sl-editor" style="display:none">' +
      '  <input class="plug-input" id="sl-name" placeholder="方案名" style="width:100%" />' +
      '  <textarea id="sl-lan" style="width:100%;height:120px;font-family:monospace" placeholder=".lan"></textarea>' +
      '  <textarea id="sl-pi" style="width:100%;height:80px;font-family:monospace" placeholder=".pi"></textarea>' +
      '  <div class="plug-row">' +
      '    <input class="plug-input" id="sl-op" placeholder="路由op(如 ws.mydemo)" style="width:150px" />' +
      '    <button class="ws-btn ws-btn-small" id="sl-save">保存</button>' +
      '    <button class="ws-btn ws-btn-small" id="sl-deploy">编译+归档+注册</button>' +
      '  </div></div>' +
      '<pre class="plug-item" id="sl-out" style="max-height:200px;overflow:auto;white-space:pre;display:none"></pre>';

    const listEl = el.querySelector('#sl-list');
    const statEl = el.querySelector('#sl-stat');
    const outEl = el.querySelector('#sl-out');
    const edEl = el.querySelector('#sl-editor');
    const ctxInput = el.querySelector('#sl-ctx');
    const C = (cmd, args) => host.call('script-library', cmd, args);
    const ctx = () => Number(ctxInput.value) || 7;
    let routes = [];

    function out(t) { outEl.style.display = 'block'; outEl.textContent = t; }
    function b64ToBlob(b64) {
      const bin = atob(b64); const bytes = new Uint8Array(bin.length);
      for (let i = 0; i < bin.length; i++) bytes[i] = bin.charCodeAt(i);
      return new Blob([bytes], { type: 'application/zip' });
    }
    function download(name, b64) {
      const a = document.createElement('a');
      a.href = URL.createObjectURL(b64ToBlob(b64)); a.download = name; a.click();
      setTimeout(() => URL.revokeObjectURL(a.href), 3000);
    }
    function opOf(si) { const r = routes.find(x => x.archiveSI === si); return r ? r.op : null; }

    async function refresh() {
      statEl.textContent = '加载中…';
      try {
        const [l, rt] = await Promise.all([
          C('list', { context: ctx() }), C('routes', {})]);
        routes = (rt && rt.routes) || [];
        const sols = (l && l.solutions) || [];
        statEl.textContent = `${sols.length} 方案 · ${routes.length} 路由`;
        listEl.innerHTML = sols.length ? '' : '<div class="plug-item plug-empty">无归档方案</div>';
        sols.forEach((s) => {
          const op = opOf(s.archiveSI);
          const d = document.createElement('div');
          d.className = 'plug-item';
          d.innerHTML =
            `<b>${esc(s.name)}</b> <span>SI=${esc(s.archiveSI)}${op ? ' → <b>' + esc(op) + '</b>' : ''}</span>` +
            `<div style="float:right">` +
            (op ? `<button class="ws-btn ws-btn-small" data-a="run">执行</button>` : '') +
            `<button class="ws-btn ws-btn-small" data-a="src">源</button>` +
            `<button class="ws-btn ws-btn-small" data-a="zip">打包</button></div>`;
          const runBtn = d.querySelector('[data-a="run"]');
          if (runBtn) runBtn.addEventListener('click', async () => {
            out(`调用 ${op} …`);
            try {
              const r = await C('call', { op, params: {} });
              const t = await C('tail', { since: 0 });
              out(`${op} →\n${JSON.stringify(r, null, 1)}\n\n` +
                  `tail(lastSeq=${t.lastSeq}):\n${t.lines || '(无)'}`);
            } catch (e) { out(`${op} 失败：${e.message}`); }
          });
          d.querySelector('[data-a="src"]').addEventListener('click', async () => {
            const r = await C('source', { name: s.name });
            edEl.style.display = 'block';
            el.querySelector('#sl-name').value = s.name;
            el.querySelector('#sl-op').value = op || '';
            el.querySelector('#sl-lan').value = r.lan || '';
            el.querySelector('#sl-pi').value = r.pi || '';
            out(`已加载 ${s.name} 源到编辑器`);
          });
          d.querySelector('[data-a="zip"]').addEventListener('click', async () => {
            const r = await C('pack', { context: ctx(), archiveSI: s.archiveSI });
            download((r.name || s.name) + '.zip', r.zip_b64);
          });
          listEl.appendChild(d);
        });
      } catch (e) { statEl.textContent = '失败：' + e.message; }
    }

    el.querySelector('#sl-refresh').addEventListener('click', refresh);
    el.querySelector('#sl-packall').addEventListener('click', async () => {
      const r = await C('pack', { context: ctx() });
      download((r.name || 'solutions') + '.zip', r.zip_b64);
    });
    el.querySelector('#sl-new').addEventListener('click', () => {
      edEl.style.display = edEl.style.display === 'none' ? 'block' : 'none';
    });
    el.querySelector('#sl-save').addEventListener('click', async () => {
      const name = el.querySelector('#sl-name').value.trim();
      if (!name) return out('方案名必填');
      await C('save', { name, lan: el.querySelector('#sl-lan').value,
        pi: el.querySelector('#sl-pi').value });
      out(`已保存 ${name}.lan/.pi`);
    });
    el.querySelector('#sl-deploy').addEventListener('click', async () => {
      const name = el.querySelector('#sl-name').value.trim();
      const op = el.querySelector('#sl-op').value.trim();
      const lan = el.querySelector('#sl-lan').value;
      const pi = el.querySelector('#sl-pi').value;
      if (!name || !op) return out('方案名与路由 op 必填');
      out(`部署 ${name} → ${op} …`);
      try {
        await C('save', { name, lan, pi });
        const c = await C('compile', { context: ctx(), lan, pi });
        const a = await C('archive', { context: ctx(), lan, pi, name });
        await C('registerRoute', { op, archiveSI: a.archiveSI });
        out(`编译:${c.secondNodes}节点 → 归档:${a.archiveSI} → 路由:${op}\n` +
            `请重启 daemon 使路由生效`);
      } catch (e) { out(`部署失败：${e.message}`); }
    });

    refresh();
    return { title: '脚本库', element: el };
  });
})();
