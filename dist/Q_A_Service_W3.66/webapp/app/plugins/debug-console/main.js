/**
 * 调试输出（Node 侧）：桥接 daemon ws.debug.* 到工作区调试标签页。
 *   output({items:[{t,v}...]}) → ws.debug.output → {seq,line}
 *   tail({since})             → ws.debug.tail   → {lastSeq,lines}
 * items 项类型 t：uint | bool | str | bytes | si | order（与 SvcWsMaterial 一致）。
 */
'use strict';

const svc = require('../../server/service-exchange.js');

module.exports = {
  activate() {
    return {
      commands: {
        async output({ items } = {}) {
          if (!Array.isArray(items) || !items.length) {
            const e = new Error('items 不能为空'); e.code = 400; throw e;
          }
          const r = await svc.call('ws.debug.output', { items });
          if (!r.ok) { const e = new Error(r.err || 'ws.debug.output 失败'); e.code = 502; throw e; }
          return r.payload;
        },
        async tail({ since } = {}) {
          const r = await svc.call('ws.debug.tail', { since: Number(since) || 0 });
          if (!r.ok) { const e = new Error(r.err || 'ws.debug.tail 失败'); e.code = 502; throw e; }
          return r.payload;
        },
      },
    };
  },
};
