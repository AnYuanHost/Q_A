/**
 * 事件循环阻塞探针：对运行中的后端高频打 /api/v1/health，统计慢响应尖峰。
 * 用途：证明「同步 execFileSync(powershell) 阻塞事件循环」会打穿前端 2s 探活。
 *
 * 用法：node tools/probe_eventloop_lag.js [端口] [持续秒数]
 */
'use strict';
const http = require('http');

const port = Number(process.argv[2] || 3789);
const secs = Number(process.argv[3] || 60);

function probe() {
  return new Promise((resolve) => {
    const t0 = Date.now();
    const req = http.get({ host: '127.0.0.1', port, path: '/api/v1/health', timeout: 20000 }, (res) => {
      res.resume();
      res.on('end', () => resolve(Date.now() - t0));
    });
    req.on('timeout', () => { req.destroy(); resolve(Date.now() - t0); });
    req.on('error', () => resolve(Date.now() - t0));
  });
}

(async () => {
  const t0 = Date.now();
  const samples = [];
  while (Date.now() - t0 < secs * 1000) {
    const ms = await probe();
    samples.push({ at: Math.round((Date.now() - t0) / 100) / 10, ms });
    await new Promise((r) => setTimeout(r, 100));
  }
  const over = (n) => samples.filter((s) => s.ms >= n);
  const buckets = {};
  for (const s of samples) {
    const b = s.ms < 100 ? '<100ms' : s.ms < 500 ? '100-500' : s.ms < 1000 ? '500-1s' : s.ms < 2000 ? '1-2s' : '>=2s';
    buckets[b] = (buckets[b] || 0) + 1;
  }
  console.log('样本数', samples.length, '分布', JSON.stringify(buckets));
  console.log('max:', Math.max(...samples.map((s) => s.ms)) + 'ms');
  const bad = over(1500);
  console.log('>=1500ms 次数:', bad.length);
  for (const b of bad.slice(0, 20)) console.log(`  t=${b.at}s ${b.ms}ms`);
  const dead = over(2000);
  console.log('>=2000ms（会打穿前端 2s 探活）次数:', dead.length);
})();