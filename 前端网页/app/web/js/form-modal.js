/**
 * 表单弹窗（核心前端）：直接消费服务端 /api/v1/forms 通道，取代 form-bridge 插件面板。
 *
 * 链路：
 *   内核 ServiceFormSubmit → forms/<seq>.form（QFRM）
 *   → 服务端 forms.js 解析（含 kind 推断）→ SSE /api/v1/forms/events
 *   → 本模块弹窗渲染 → 用户填写 → POST /api/v1/forms/submit
 *   → 服务端写 receipts/<seq>.rcpt → 内核 ServiceFormReceipt 取回执继续
 *
 * 三种形态：
 *   input   —— 可填写 + 提交 / 取消（取消写空回执，解除内核等待）
 *   result  —— 只读值 + 关闭（不写回执）
 *   confirm —— 无字段 + 确定（写空回执放行）
 */
(function () {
  'use strict';

  const POLL_MS = 2000;
  const st = {
    ready: false,
    queue: [],
    shown: new Set(),      // `${dirKey}/${seq}` 已展示过（防重复弹）
    done: new Set(),       // 已提交/取消/关闭
    current: null,
    timer: null,
    es: null,
  };

  const $ = (s, r = document) => r.querySelector(s);
  const esc = (s) => String(s == null ? '' : s)
    .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;')
    .replace(/"/g, '&quot;');

  function api(path, body) {
    return fetch('/api/v1' + path, body === undefined ? {} : {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify(body || {}),
    }).then((r) => r.json()).then((j) => {
      if (!j || j.ok !== true) throw new Error((j && j.error) || 'request failed');
      return j.data;
    });
  }

  function status(msg) {
    try { window.dispatchEvent(new CustomEvent('qa-status', { detail: msg })); } catch (_) { /* ignore */ }
  }

  /* ── DOM ── */

  function ensureRoot() {
    let el = $('#form-modal');
    if (el) return el;
    el = document.createElement('div');
    el.id = 'form-modal';
    el.className = 'fm';
    el.hidden = true;
    el.innerHTML = `
      <div class="fm-card" role="dialog" aria-modal="true" aria-labelledby="fm-title">
        <div class="fm-head">
          <span class="fm-kind" id="fm-kind"></span>
          <b id="fm-title">表单</b>
          <span class="fm-seq" id="fm-seq"></span>
        </div>
        <div class="fm-body" id="fm-body"></div>
        <div class="fm-hint" id="fm-hint"></div>
        <div class="fm-foot">
          <span class="fm-queue" id="fm-queue"></span>
          <button class="fm-btn fm-btn-ghost" id="fm-cancel" type="button">取消</button>
          <button class="fm-btn fm-btn-primary" id="fm-ok" type="button">提交</button>
        </div>
      </div>`;
    document.body.appendChild(el);

    el.addEventListener('click', (e) => { if (e.target === el) onSecondary(); });
    $('#fm-ok', el).addEventListener('click', onSubmit);
    $('#fm-cancel', el).addEventListener('click', onSecondary);
    document.addEventListener('keydown', (e) => {
      if (el.hidden) return;
      if (e.key === 'Escape') { e.preventDefault(); onSecondary(); }
    });
    return el;
  }

  /* ── 渲染 ── */

  function kindText(k) {
    return k === 'result' ? '结果' : (k === 'confirm' ? '确认' : '输入');
  }

  function render(form) {
    const el = ensureRoot();
    st.current = form;
    $('#fm-kind', el).textContent = kindText(form.kind);
    $('#fm-kind', el).className = 'fm-kind fm-kind-' + (form.kind || 'input');
    $('#fm-title', el).textContent = form.title || '表单';
    $('#fm-seq', el).textContent = (form.dirKey || 'main') + ' #' + form.seq;

    const body = $('#fm-body', el);
    body.innerHTML = '';
    if (!form.fields.length) {
      body.innerHTML = '<div class="fm-static">（无字段）</div>';
    }
    for (const f of form.fields) {
      const wrap = document.createElement('div');
      wrap.className = 'fm-field';
      const lb = document.createElement('label');
      lb.className = 'fm-label';
      lb.textContent = f.label || f.name;
      lb.htmlFor = 'fm-in-' + f.name;
      wrap.appendChild(lb);
      if (f.type === 'static') {
        const v = document.createElement('div');
        v.className = 'fm-static';
        v.textContent = f.value == null || f.value === '' ? '（空）' : String(f.value);
        wrap.appendChild(v);
      } else {
        const inp = document.createElement('input');
        inp.className = 'fm-input';
        inp.id = 'fm-in-' + f.name;
        inp.dataset.name = f.name;
        inp.value = f.value || '';
        inp.spellcheck = false;
        inp.autocomplete = 'off';
        inp.addEventListener('keydown', (e) => {
          if (e.key === 'Enter') { e.preventDefault(); onSubmit(); }
        });
        wrap.appendChild(inp);
      }
      body.appendChild(wrap);
    }

    const isResult = form.kind === 'result';
    const okBtn = $('#fm-ok', el);
    okBtn.disabled = false;   // 上一张表单提交时置过 disabled，重开必须复位
    okBtn.textContent = isResult ? '关闭' : (form.kind === 'confirm' ? '确定' : '提交');
    $('#fm-cancel', el).hidden = isResult;
    const hintEl = $('#fm-hint', el);
    hintEl.classList.remove('fm-err');
    hintEl.textContent = isResult
      ? '结果表单：读取后关闭即可。'
      : (form.kind === 'confirm'
        ? '确认后回执内核继续执行。'
        : '回车提交 · Esc 取消（取消会以空值回执内核，不再挂等超时）');

    const q = st.queue.length;
    $('#fm-queue', el).textContent = q ? `另有 ${q} 个待填表单` : '';
    el.hidden = false;

    const first = body.querySelector('.fm-input');
    if (first) setTimeout(() => { try { first.focus(); first.select(); } catch (_) { /* ignore */ } }, 0);
  }

  function close() {
    const el = $('#form-modal');
    if (el) el.hidden = true;
    st.current = null;
    next();
  }

  function next() {
    if (st.current) return;
    while (st.queue.length) {
      const f = st.queue.shift();
      const key = (f.dirKey || 'main') + '/' + f.seq;
      if (st.done.has(key)) continue;
      render(f);
      return;
    }
    const el = $('#form-modal');
    if (el) el.hidden = true;
  }

  function keyOf(f) { return (f.dirKey || 'main') + '/' + f.seq; }

  function enqueue(list) {
    for (const f of list) {
      const key = keyOf(f);
      if (st.done.has(key)) continue;
      if (st.current && keyOf(st.current) === key) continue;
      if (st.queue.some((x) => keyOf(x) === key)) continue;
      if (st.shown.has(key)) continue;
      st.shown.add(key);
      st.queue.push(f);
    }
    if (!st.current) next();
    else {
      const q = $('#fm-queue');
      if (q) q.textContent = st.queue.length ? `另有 ${st.queue.length} 个待填表单` : '';
    }
  }

  /* ── 动作 ── */

  async function onSubmit() {
    const f = st.current;
    if (!f) return;
    const el = $('#form-modal');
    const btn = $('#fm-ok', el);
    if (btn.disabled) return;
    btn.disabled = true;
    try {
      if (f.kind === 'result') {
        await api('/forms/dismiss', { dirKey: f.dirKey, seq: f.seq });
        st.done.add(keyOf(f));
        status('结果表单已关闭');
      } else if (f.kind === 'confirm') {
        await api('/forms/submit', { dirKey: f.dirKey, seq: f.seq, value: '' });
        st.done.add(keyOf(f));
        status('确认已回执');
      } else {
        const inputs = [...el.querySelectorAll('.fm-input')];
        const values = inputs.map((inp) => String(inp.value || ''));
        if (inputs.length && values.every((v) => !v.trim())) {
          const hint = $('#fm-hint', el);
          if (hint) { hint.textContent = '请先填写内容再提交（或点取消）。'; hint.classList.add('fm-err'); }
          btn.disabled = false;
          if (inputs[0]) inputs[0].focus();
          return;
        }
        const value = values.length <= 1 ? (values[0] || '') : values.join('\n');
        await api('/forms/submit', { dirKey: f.dirKey, seq: f.seq, value, values });
        st.done.add(keyOf(f));
        status('表单已提交：' + (f.title || '') + ' → ' + value.replace(/\n/g, ' / '));
      }
      close();
    } catch (e) {
      const hint = $('#fm-hint', el);
      if (hint) { hint.textContent = '操作失败：' + (e.message || e); hint.classList.add('fm-err'); }
      btn.disabled = false;
    }
  }

  async function onSecondary() {
    const f = st.current;
    if (!f) return;
    if (f.kind === 'result') return;
    try {
      await api('/forms/cancel', { dirKey: f.dirKey, seq: f.seq });
      st.done.add(keyOf(f));
      status('表单已取消（空值回执）');
    } catch (e) {
      status('取消失败：' + (e.message || e));
    }
    close();
  }

  /* ── 数据源：SSE + 轮询兜底 ── */

  async function refresh() {
    try {
      const d = await api('/forms');
      if (d && Array.isArray(d.forms)) enqueue(d.forms);
    } catch (_) { /* 服务未就绪时静默 */ }
  }

  function subscribe() {
    try {
      if (st.es) st.es.close();
      const es = new EventSource('/api/v1/forms/events');
      es.onmessage = (e) => {
        try { enqueue([JSON.parse(e.data)]); } catch (_) { /* ignore */ }
      };
      es.onerror = () => { /* EventSource 自动重连 */ };
      st.es = es;
    } catch (_) { /* 不支持 SSE 时靠轮询 */ }
  }

  function start() {
    if (st.ready) return;
    st.ready = true;
    ensureRoot();
    refresh();
    subscribe();
    st.timer = setInterval(refresh, POLL_MS);
  }

  window.addEventListener('DOMContentLoaded', start);
  if (document.readyState !== 'loading') start();

  window.FormModal = { refresh, close, get pending() { return st.queue.length + (st.current ? 1 : 0); } };
})();
