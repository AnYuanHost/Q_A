/**
 * 前后端连通性端到端判定。
 *
 * 判据分两类，不能混为一谈：
 *   - **硬失败**：连接不上 / 非 200 / 载荷 ok!==true —— 前端真的拿不到数据。
 *   - **慢**：接口要几秒到几十秒（首次冷缓存、daemon 串行）。前端对这些请求
 *     没有超时，慢只是转圈，不等于「访问不到后端」；只有探活（health）有
 *     超时，慢就会直接判 OFFLINE。
 *
 * 所以核心判据是第三段「重活期间探活」：在 /solutions 这种最重的请求在飞时，
 * health 仍必须在探活阈值内返回。后端活着但答不出话，与后端没在跑，对用户
 * 是同一个现象，必须用同一条路径验。
 *
 * 用法：node tools/verify_frontend_backend.js [端口]
 * 退出码：0 通过；1 有硬失败或重活期间探活超时。
 */
'use strict';
const http = require('http');

const port = Number(process.argv[2] || 3789);
/** 与 web/js/data-source.js 的 PROBE_TIMEOUT_MS / PROBE_RETRY_DELAYS 保持一致 */
const PROBE_TIMEOUT_MS = 6000;
const PROBE_RETRY_DELAYS = [400, 1200];
/** 数据接口的宽松上限：超过只记「慢」，不判失败 */
const SLOW_WARN_MS = 6000;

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

/** 与前端 probeWithRetry 同构：首次失败后按退避重试，任意一次成功即算在线 */
async function probeLikeFrontend() {
  const tries = [];
  let r = await req('/api/v1/health', PROBE_TIMEOUT_MS);
  tries.push(r);
  if (r.code === 200) return { ok: true, tries };
  for (const d of PROBE_RETRY_DELAYS) {
    await new Promise((res) => setTimeout(res, d));
    r = await req('/api/v1/health', PROBE_TIMEOUT_MS);
    tries.push(r);
    if (r.code === 200) return { ok: true, tries };
  }
  return { ok: false, tries };
}

/** 前端首屏实际会打的接口（见 web/js/app.js 的 refreshStatus / KB / solutions 路径） */
const CHECKS = [
  ['/api/v1/health', '探活（决定 LIVE/OFFLINE 的唯一依据）', true],
  ['/api/v1/status', '顶栏状态 + kernelAlive', false],
  ['/api/v1/kbases', '知识库列表', false],
  ['/api/v1/superindex?limit=50', '超索引首页', false],
  ['/api/v1/solutions', '方案列表（最重）', false],
  ['/api/v1/solutions/graphs', '方案依赖图', false],
  ['/api/v1/names', '全局名字表', false],
  ['/api/v1/plugins', '插件清单', false],
  ['/api/v1/forms', '表单通道', false],
  ['/', '页面本体', false],
  ['/js/data-source.js', '数据源层', false],
];

(async () => {
  let hard = 0;
  const slow = [];

  /* 重活期间探活：**放在最前**，这样 /solutions 处于冷缓存，是真压力。
   * 放在巡检之后会被前面的请求填好缓存，重活只剩几毫秒，等于没测。 */
  console.log(`── 前端可达性判定 @ 127.0.0.1:${port} ──`);
  console.log('── 重活期间探活（冷缓存并发 /api/v1/solutions）──');
  const heavy = req('/api/v1/solutions', 120000);
  const probes = [];
  // 探活按前端逻辑判（6s 超时 × 最重 3 次），单次超时不等于前端会 OFFLINE
  for (let i = 0; i < 5; i++) {
    const pr = await probeLikeFrontend();
    probes.push(pr);
    await new Promise((r) => setTimeout(r, 300));
  }
  const hv = await heavy;
  const worst = Math.max(...probes.flatMap((p) => p.tries.map((x) => x.ms)));
  const offline = probes.filter((p) => !p.ok).length;
  console.log(`重活耗时 ${hv.ms}ms（${hv.code}）；期间前端式探活 5 轮，最差单次 ${worst}ms，判 OFFLINE 的轮次 ${offline}/5`);
  console.log(offline === 0
    ? 'PASS  重活期间探活（含前端重试）全部成功——前端会保持 LIVE'
    : `FAIL  有 ${offline} 轮探活连重试都失败——前端会掉 OFFLINE`);
  if (offline) hard++;

  console.log('\n── 首屏接口巡检 ──');
  for (const [p, why, isProbe] of CHECKS) {
    const r = await req(p, 120000);
    let bad = '';
    if (r.code !== 200) { bad = '  ← 硬失败'; hard++; }
    if (!bad && p.startsWith('/api/')) {
      try {
        const j = JSON.parse(r.body);
        if (!j || j.ok !== true) { bad = '  ← 载荷 ok!==true'; hard++; }
      } catch { bad = '  ← 非 JSON'; hard++; }
    }
    if (isProbe && r.ms >= PROBE_TIMEOUT_MS) { bad += '  ← 超探活阈值，前端必判 OFFLINE'; hard++; }
    else if (!isProbe && r.ms >= SLOW_WARN_MS) slow.push(`${p} ${r.ms}ms`);
    console.log(`${bad ? 'FAIL' : 'PASS'}  ${String(r.code).padEnd(8)} ${String(r.ms + 'ms').padEnd(9)} ${p}  (${why})${bad}`);
  }

  /* 重活段已前置，这里不再重复施压 */
  if (slow.length) console.log('\n慢接口（不判失败，但影响首屏体验）：' + slow.join('、'));
  console.log(hard === 0
    ? '\n结果：PASS —— 前端可得 LIVE，探活不会因后端忙而失败'
    : `\n结果：FAIL —— ${hard} 项硬失败/探活超时`);
  process.exit(hard === 0 ? 0 : 1);
})();