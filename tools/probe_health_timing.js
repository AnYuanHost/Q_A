/**
 * 冷启动探活计时探针：起后端 → 立刻每 200ms 打 /api/v1/health，记录每次耗时。
 * 用途：复现「前端 2s 探活超时 → 判定 OFFLINE」的后端启动期阻塞。
 *
 * 用法：node tools/probe_health_timing.js <appDir> <端口> [采样次数]
 */
'use strict';
const { spawn } = require('child_process');
const http = require('http');
const path = require('path');

const appDir = path.resolve(process.argv[2] || '前端网页/app');
const port = Number(process.argv[3] || 3789);
const N = Number(process.argv[4] || 40);

const env = Object.assign({}, process.env, { PORT: String(port), KERNEL_MODE: 'service' });
const srv = spawn(process.execPath, ['server/server.js'], { cwd: appDir, env, stdio: ['ignore', 'pipe', 'pipe'] });
let srvOut = '';
srv.stdout.on('data', (d) => { srvOut += d; });
srv.stderr.on('data', (d) => { srvOut += d; });

function probe() {
  return new Promise((resolve) => {
    const t0 = Date.now();
    const req = http.get({ host: '127.0.0.1', port, path: '/api/v1/health', timeout: 30000 }, (res) => {
      res.resume();
      res.on('end', () => resolve({ ms: Date.now() - t0, code: res.statusCode }));
    });
    req.on('timeout', () => { req.destroy(); resolve({ ms: Date.now() - t0, code: 'timeout' }); });
    req.on('error', () => resolve({ ms: Date.now() - t0, code: 'connfail' }));
  });
}

(async () => {
  const samples = [];
  for (let i = 0; i < N; i++) {
    const r = await probe();
    samples.push(Object.assign({ i, at: 0 }, r));
    await new Promise((r2) => setTimeout(r2, 200));
    if (i === 0 && r.code === 'connfail') { /* server 仍在启动，继续重试 */ }
  }
  srv.kill();
  const slow = samples.filter((s) => s.ms >= 2000);
  console.log('samples(ms):', samples.map((s) => s.ms).join(' '));
  console.log('>=2000ms 的次数:', slow.length, slow.length ? JSON.stringify(slow) : '');
  console.log('max:', Math.max(...samples.map((s) => s.ms)));
  if (srvOut.trim()) console.log('--- server 输出 ---\n' + srvOut.trim());
})();