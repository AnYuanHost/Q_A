/**
 * 前后端连通性端到端判定。
 *
 * 判据不是「端口能连」，而是「前端首屏那串请求在探活超时内都能拿到 200」——
 * 后端活着但答不出话与后端没在跑，对用户是同一个现象（页面 OFFLINE），
 * 必须用同一条路径验证。
 *
 * 用法：node tools/verify_frontend_backend.js [端口]
 * 退出码：0 全部通过；1 有失败项。
 */
'use strict';
const http = require('http');

const port = Number(process.argv[2] || 3789);
/** 与 web/js/data-source.js 的 PROBE_TIMEOUT_MS 保持一致 */
const PROBE_TIMEOUT_MS = 6000;

function req(pathname, timeoutMs) {
  return new Promise((resolve) => {
    const t0 = Date.now();
    const r = http.get({ host: '127.0.0.1', port, path: pathname, timeout: timeoutMs }, (res) => {
      let body = '';
      res.setEncoding('utf8');
      res.on('data', (c) => { body += c; });
      res.on('end', () => resolve({ code: res.statusCode, ms: Date.now() - t0, body }));
    });
    r.on('timeout', () => { r.destroy(); resolve({ code: 'timeout', ms: Date.now() - t0, body: '' }); });
    r.on('error', (e) => resolve({ code: 'connfail', ms: Date.now() - t0, body: e.code || '' }));
  });
}

/** 前端首屏实际会打的接口（见 web/js/app.js 的 refreshStatus / KB / solutions 路径） */
const CHECKS = [
  ['/api/v1/health', '探活（决定 LIVE/OFFLINE 的唯一依据）'],
  ['/api/v1/status', '顶栏状态 + kernelAlive'],
  ['/api/v1/kbases', '知识库列表'],
  ['/api/v1/superindex?limit=50', '超索引首页'],
  ['/api/v1/solutions', '方案列表'],
  ['/api/v1/solutions/graphs', '方案依赖图'],
  ['/api/v1/names', '全局名字表'],
  ['/api/v1/plugins', '插件清单'],
  ['/api/v1/forms', '表单通道'],
  ['/', '页面本体'],
  ['/js/data-source.js', '数据源层'],
];

(async () => {
  let bad = 0;
  console.log(`── 前后端连通性判定 @ 127.0.0.1:${port} ──`);
  for (const [p, why] of CHECKS) {
    const r = await req(p, PROBE_TIMEOUT_MS);
    const ok = r.code === 200;
    // 探活之外再验业务载荷：HTTP 200 但 {ok:false} 同样等于前端拿不到数据
    let biz = '';
    if (ok && p.startsWith('/api/')) {
      try {
        const j = JSON.parse(r.body);
        biz = j && j.ok === true ? '' : '  ← 载荷 ok!==true';
        if (biz) bad++;
      } catch { biz = '  ← 非 JSON'; bad++; }
    }
    if (!ok) bad++;
    const slow = r.ms > PROBE_TIMEOUT_MS ? ' ← 超探活阈值' : '';
    console.log(`${ok ? 'PASS' : 'FAIL'}  ${String(r.code).padEnd(8)} ${String(r.ms + 'ms').padEnd(8)} ${p}  (${why})${biz}${slow}`);
  }
  console.log(bad === 0 ? '\n结果：PASS —— 前端可得 LIVE，所有首屏接口正常' : `\n结果：FAIL —— ${bad} 项异常，前端会判 OFFLINE 或拿不到数据`);
  process.exit(bad === 0 ? 0 : 1);
})();