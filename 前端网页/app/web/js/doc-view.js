/**
 * 文档阅读器（浏览器侧）
 *
 * 两件事：
 *   1. `DocView.render(md)` —— 内置 markdown → html 渲染器（零依赖）：
 *      标题/代码块/表格/列表/引用/分割线/粗斜体/行内代码/链接。
 *   2. `DocView.open({title,file,text})` / `DocView.openById(id)` ——
 *      在 #ws-doc 覆盖层中打开文档（复用 ws-overlay 骨架，返回按钮回到编辑区）。
 *
 * 调用方：ide-panels「文档」面板、docs-index 插件 UI、及任意需要读 md 的地方。
 */
(function () {
  'use strict';

  const esc = (s) => String(s == null ? '' : s)
    .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;');

  /* ---------- 行内元素 ---------- */
  function inline(s) {
    // 先抽出行内代码，避免其中的符号被后续规则误改
    const codes = [];
    s = s.replace(/`([^`]+)`/g, (m, c) => { codes.push(c); return '\u0001' + (codes.length - 1) + '\u0002'; });
    s = esc(s);
    s = s.replace(/!\[([^\]]*)\]\([^)]*\)/g, (m, a) => `<span class="doc-img" title="图片">[图:${a || 'img'}]</span>`);
    s = s.replace(/\[([^\]]+)\]\(([^)\s]+)\)/g, (m, t, u) => {
      const safe = /^(https?:|mailto:)/i.test(u) ? u : '';
      return safe ? `<a href="${esc(u)}" target="_blank" rel="noopener">${t}</a>` : `<span class="doc-link" title="${esc(u)}">${t}</span>`;
    });
    s = s.replace(/\*\*([^*]+)\*\*/g, '<b>$1</b>').replace(/__([^_]+)__/g, '<b>$1</b>');
    s = s.replace(/(^|[^*\w])\*([^*\n]+)\*/g, '$1<i>$2</i>').replace(/(^|[^_\w])_([^_\n]+)_/g, '$1<i>$2</i>');
    s = s.replace(/~~([^~]+)~~/g, '<del>$1</del>');
    s = s.replace(/\u0001(\d+)\u0002/g, (m, i) => `<code>${esc(codes[+i])}</code>`);
    return s;
  }

  /* ---------- 块级元素 ---------- */
  function render(md) {
    const lines = String(md == null ? '' : md).replace(/\r\n?/g, '\n').split('\n');
    const out = [];
    let i = 0, para = [];

    const flushPara = () => {
      if (para.length) { out.push('<p>' + para.map(inline).join('<br>') + '</p>'); para = []; }
    };
    const isTableLine = (l) => /^\s*\|.*\|\s*$/.test(l);
    const isSepLine = (l) => /^\s*\|[\s:|-]+\|\s*$/.test(l) && /-/.test(l);

    while (i < lines.length) {
      const line = lines[i];

      // 代码块（支持 ```C++ / ```c# / ```js 等含符号语言标识）
      const fence = /^\s*```([^\s`]*)\s*$/.exec(line);
      if (fence) {
        flushPara();
        const buf = [];
        i++;
        while (i < lines.length && !/^\s*```\s*$/.test(lines[i])) buf.push(lines[i++]);
        i++; // 跳过收尾 ```
        out.push(`<pre class="doc-code"><code>${esc(buf.join('\n'))}</code></pre>`);
        continue;
      }

      // 表格：连续的 |...| 行，第二行须为分隔行
      if (isTableLine(line) && i + 1 < lines.length && isSepLine(lines[i + 1])) {
        flushPara();
        const cells = (l) => l.trim().replace(/^\||\|$/g, '').split('|').map((c) => c.trim());
        const head = cells(line);
        const aligns = cells(lines[i + 1]).map((c) => /^:-+/.test(c) ? 'left' : /-:$/.test(c) ? 'right' : 'center');
        i += 2;
        const rows = [];
        while (i < lines.length && isTableLine(lines[i])) { rows.push(cells(lines[i])); i++; }
        let h = '<table class="doc-table"><thead><tr>' + head.map((c, j) => `<th style="text-align:${aligns[j] || 'center'}">${inline(c)}</th>`).join('') + '</tr></thead><tbody>';
        for (const r of rows) h += '<tr>' + r.map((c, j) => `<td style="text-align:${aligns[j] || 'center'}">${inline(c)}</td>`).join('') + '</tr>';
        out.push(h + '</tbody></table>');
        continue;
      }

      const h = /^\s*(#{1,6})\s+(.*)$/.exec(line);
      if (h) { flushPara(); out.push(`<h${h[1].length}>${inline(h[2])}</h${h[1].length}>`); i++; continue; }
      if (/^\s*(-{3,}|\*{3,}|_{3,})\s*$/.test(line)) { flushPara(); out.push('<hr>'); i++; continue; }
      if (/^\s*>\s?/.test(line)) {
        flushPara();
        const buf = [];
        while (i < lines.length && /^\s*>\s?/.test(lines[i])) buf.push(lines[i++].replace(/^\s*>\s?/, ''));
        out.push('<blockquote>' + render(buf.join('\n')) + '</blockquote>');
        continue;
      }

      // 列表（支持缩进嵌套一层）
      const li = /^(\s*)([-*+]|\d+[.)])\s+(.*)$/.exec(line);
      if (li) {
        flushPara();
        const ordered = /\d/.test(li[2][0]);
        const tag = ordered ? 'ol' : 'ul';
        const buf = [];
        while (i < lines.length) {
          const m = /^(\s*)([-*+]|\d+[.)])\s+(.*)$/.exec(lines[i]);
          if (!m) break;
          buf.push(`<li>${inline(m[3])}</li>`);
          i++;
        }
        out.push(`<${tag}>` + buf.join('') + `</${tag}>`);
        continue;
      }

      if (!line.trim()) { flushPara(); i++; continue; }
      para.push(line);
      i++;
    }
    flushPara();
    return out.join('\n');
  }

  /* ---------- 覆盖层阅读器 ---------- */
  function open({ title, file, text }) {
    const ov = document.getElementById('ws-overlay');
    const doc = document.getElementById('ws-doc');
    if (!ov || !doc) return false;
    const tp = document.getElementById('ws-plugin'); if (tp) tp.hidden = true;
    const td = document.getElementById('ws-debug'); if (td) td.hidden = true;
    const tf = document.getElementById('ws-flow'); if (tf) tf.hidden = true;
    const t = document.getElementById('ws-doc-title');
    const m = document.getElementById('ws-doc-meta');
    const body = document.getElementById('ws-doc-body');
    if (t) t.textContent = title || '';
    if (m) m.textContent = file || '';
    if (body) { body.innerHTML = render(text); body.scrollTop = 0; }
    doc.hidden = false;
    ov.hidden = false;
    return true;
  }

  function close() {
    const doc = document.getElementById('ws-doc'); if (doc) doc.hidden = true;
    const ov = document.getElementById('ws-overlay'); if (ov) ov.hidden = true;
  }

  /** 经 docs-index 插件按 id 取全文并打开 */
  async function openById(id) {
    if (!window.QAPluginHost) throw new Error('插件宿主不可用');
    const d = await QAPluginHost.call('docs-index', 'read', { id });
    open({ title: `${d.collectionTitle ? '[' + d.collectionTitle + '] ' : ''}${d.title}`, file: d.file, text: d.text });
    return d;
  }

  document.addEventListener('DOMContentLoaded', () => {
    const b = document.getElementById('ws-doc-back');
    if (b) b.addEventListener('click', close);
  });

  window.DocView = { render, open, close, openById };
})();
