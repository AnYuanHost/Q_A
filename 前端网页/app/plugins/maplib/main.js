/**
 * 映射库检索插件：索引内核 `Doc/MD` 文档中的 `Map X(D,R)` 定义，
 * 并与 `server/static-maps.json` 静态库登记表按名合并（与 lint-plus 同源 doc-index），
 * 供脚本编辑器"选映射 → 生成节点"与工作区校验的映射查询。
 */
'use strict';

const docIndex = require('../../server/doc-index.js');

let _index = null;

/** doc-index 映射条目 → maplib 检索行（无文档签名的静态条目 domain/range 置空） */
function index() {
  if (!_index) {
    _index = docIndex.index().maps.map((m) => ({
      name: m.name,
      title: m.title || m.name,
      domain: m.domain || '',
      range: m.range || '',
      file: m.file || '',
      lib: m.staticLib || m.project || '',
      inArity: m.inArity,
      outArity: m.outArity,
    }));
  }
  return _index;
}

module.exports = {
  activate() {
    return {
      commands: {
        async search({ q, limit } = {}) {
          const k = String(q || '').trim().toLowerCase();
          const all = index();
          const hits = k
            ? all.filter((x) => x.name.toLowerCase().includes(k) || x.domain.toLowerCase().includes(k)
              || x.range.toLowerCase().includes(k) || x.title.toLowerCase().includes(k) || x.lib.toLowerCase().includes(k))
            : all;
          return { results: hits.slice(0, Number(limit) || 100), total: all.length };
        },
        async node({ name } = {}) {
          // 有文档签名 → docIndex.compose 生成真实定义域/值域节点 + .pi 参数行；
          // 仅静态登记（无签名）→ 通用模板，由用户按语义补参
          try {
            const c = docIndex.compose(name);
            return { name: c.name, domain: c.domain, range: c.range, lan: c.lan, pi: c.pi, note: c.note };
          } catch (e) {
            if (e.code !== 422) throw e;
            const lan = `    ${name}\n    EmptyElement\n    ${name}_Out\n    TraUntractable\n`;
            return { name, domain: '', range: '', lan, note: `${name} 已登记（静态库）但无文档签名——请按映射语义替换 EmptyElement / *_Out（多参数用 ( A B )）` };
          }
        },
        async stats() {
          const all = index();
          const domains = new Map();
          all.forEach((x) => { if (x.domain) domains.set(x.domain, (domains.get(x.domain) || 0) + 1); });
          return { total: all.length, topDomains: [...domains.entries()].sort((a, b) => b[1] - a[1]).slice(0, 8).map(([k, v]) => ({ domain: k, count: v })) };
        },
      },
    };
  },
};
