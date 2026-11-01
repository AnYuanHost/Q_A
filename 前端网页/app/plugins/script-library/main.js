/**
 * 脚本库（Node 侧）：已归档方案浏览/执行/重载/打包。
 *   list({context})                 → ws.sol.list
 *   routes()                        → ws.route.list     → {routes:[{op,archiveSI,flags}]}
 *   call({op,params})               → 通用 svc.call     → 执行路由解法
 *   tail({since})                   → ws.debug.tail     → 调试区增量
 *   compile({context,lan,pi})       → ws.sol.compile
 *   archive({context,lan,pi,name})  → ws.sol.archive
 *   registerRoute({op,archiveSI})   → ws.route.register
 *   source({name})                  → 读 KRS_Solution/<name>.lan/.pi
 *   save({name,lan,pi})             → 写回源文件（LF/无BOM）
 *   pack({context,archiveSI})       → ws.sol.pack
 */
'use strict';

const fs = require('fs');
const path = require('path');
const svc = require('../../server/service-exchange.js');

const SRC_DIR = path.join(__dirname, '..', '..', '..', '..', 'KRS', 'Data', 'KRS_Solution');

function readSrc(name, ext) {
  try { return fs.readFileSync(path.join(SRC_DIR, name + ext), 'utf8'); }
  catch { return ''; }
}
function writeSrc(name, ext, text) {
  // LF + 无 BOM（与 .lan/.pi 编译约定一致）
  const t = String(text || '').replace(/\r\n/g, '\n').replace(/^﻿/, '');
  fs.writeFileSync(path.join(SRC_DIR, name + ext), t, 'utf8');
}
async function callWs(op, params) {
  const r = await svc.call(op, params);
  if (!r.ok) { const e = new Error(r.err || op + ' 失败'); e.code = 502; throw e; }
  return r.payload;
}

module.exports = {
  activate() {
    return {
      commands: {
        async list({ context } = {}) {
          return callWs('ws.sol.list', { context: Number(context) || 7 });
        },
        async routes() { return callWs('ws.route.list', {}); },
        async call({ op, params } = {}) {
          if (!op) { const e = new Error('op 不能为空'); e.code = 400; throw e; }
          const r = await svc.call(op, params || {}, { timeoutMs: 60000 });
          return r.payload;
        },
        async tail({ since } = {}) {
          return callWs('ws.debug.tail', { since: Number(since) || 0 });
        },
        async compile({ context, lan, pi } = {}) {
          return callWs('ws.sol.compile', { context: Number(context) || 7, lan, pi });
        },
        async archive({ context, lan, pi, name } = {}) {
          if (!name) { const e = new Error('name 不能为空'); e.code = 400; throw e; }
          return callWs('ws.sol.archive', {
            context: Number(context) || 7, lan, pi, name });
        },
        async registerRoute({ op, archiveSI } = {}) {
          if (!op || !archiveSI) { const e = new Error('op/archiveSI 必填'); e.code = 400; throw e; }
          return callWs('ws.route.register', {
            op, archiveSI: Number(archiveSI), flags: 0 });
        },
        async source({ name } = {}) {
          if (!name) { const e = new Error('name 不能为空'); e.code = 400; throw e; }
          return { lan: readSrc(name, '.lan'), pi: readSrc(name, '.pi') };
        },
        async save({ name, lan, pi } = {}) {
          if (!name) { const e = new Error('name 不能为空'); e.code = 400; throw e; }
          writeSrc(name, '.lan', lan);
          writeSrc(name, '.pi', pi);
          return { saved: true, name };
        },
        async pack({ context, archiveSI } = {}) {
          const params = { context: Number(context) || 7 };
          if (archiveSI) params.archiveSI = Number(archiveSI);
          return callWs('ws.sol.pack', params);
        },
      },
    };
  },
};
