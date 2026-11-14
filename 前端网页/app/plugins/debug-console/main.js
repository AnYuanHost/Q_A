/**
 * 调试输出（Node 侧）：桥接 daemon ws.debug.* 到工作区调试标签页。
 *   output({items:[{t,v}...], id?}) → ws.debug.output → {seq,line}
 *   tail({since, id?})             → ws.debug.tail   → {lastSeq,lines}
 * items 项类型 t：uint | bool | str | bytes | si | order（与 SvcWsMaterial 一致）。
 * id 为空 → 主 daemon；指定沙盒 id → 该沙盒 daemon（脚本调试的草稿在沙盒
 * 引擎内执行，WorkshopDebugOutput 写的是沙盒进程内的输出环——必须读同一
 * daemon 才拿得到）。沙盒路径不自动拉起 daemon（noSpawn）：环是内存态，
 * daemon 没跑读了也是空，且不应为看一眼输出白起一个完整内核。
 */
'use strict';

const fs = require('fs');
const path = require('path');
const svc = require('../../server/service-exchange.js');

module.exports = {
  activate(ctx) {
    const appDir = ctx && ctx.appDir;
    /** id → 沙盒服务客户端：优先用 sandbox 插件注册的 client，
     *  未注册（插件重载/先调输出后 ensure）按目录约定自建。 */
    function svcFor(id) {
      if (!id) return null;
      try {
        const adapter = require('../../server/kernel-adapter.js');
        return adapter.svc(String(id));
      } catch { }
      if (!appDir) return null;
      const sdir = path.join(appDir, 'data', 'sandbox', String(id));
      const exe = path.join(sdir, 'x64', 'Release', 'Service_Base.exe');
      if (!fs.existsSync(exe)) return null;
      return svc.createClient({
        dir: path.join(sdir, 'KRS', 'Service_Exchange'),
        exePath: exe,
        spawnArgs: ['--daemon', '--sandbox'],
      });
    }
    return {
      commands: {
        async output({ items, id } = {}) {
          if (!Array.isArray(items) || !items.length) {
            const e = new Error('items 不能为空'); e.code = 400; throw e;
          }
          const r = id
            ? await (() => {
                const c = svcFor(id);
                if (!c) return { ok: false, err: '沙盒不存在或未启动：' + id };
                return c.call('ws.debug.output', { items }, { noSpawn: true, timeoutMs: 8000 });
              })()
            : await svc.call('ws.debug.output', { items });
          if (!r.ok) { const e = new Error(r.err || 'ws.debug.output 失败'); e.code = 502; throw e; }
          return r.payload;
        },
        async tail({ since, id } = {}) {
          const sinceN = Number(since) || 0;
          const r = id
            ? await (() => {
                const c = svcFor(id);
                if (!c) return { ok: true, payload: { lastSeq: sinceN, lines: '' } };
                return c.call('ws.debug.tail', { since: sinceN }, { noSpawn: true, timeoutMs: 8000 })
                  .catch(() => ({ ok: true, payload: { lastSeq: sinceN, lines: '' } }));
              })()
            : await svc.call('ws.debug.tail', { since: sinceN });
          if (!r.ok) { const e = new Error(r.err || 'ws.debug.tail 失败'); e.code = 502; throw e; }
          return r.payload;
        },
      },
    };
  },
};
