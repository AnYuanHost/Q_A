'use strict';
/**
 * 诊断：KRS 目录树异步预热期间，主线程事件循环是否被阻塞。
 *
 * 用法：node tools/diag_scan_block.js <appDir>
 * 输出：预热耗时、期间最大事件循环延迟、延迟采样分布。
 *
 * 判读：
 *   maxLag 与预热耗时同量级 → 主线程被同步代码占住（要找同步源）
 *   maxLag 很小（几十 ms）    → 主线程没被堵，探活超时另有原因（线程池饥饿等）
 */
const path = require('path');

const appDir = path.resolve(process.argv[2] || '前端网页/app');
process.env.KERNEL_MODE = process.env.KERNEL_MODE || 'service';

const t0 = Date.now();
let last = Date.now();
let maxLag = 0;
const lagSamples = [];
const timer = setInterval(() => {
  const now = Date.now();
  const lag = Math.max(0, now - last - 50);
  if (lag > 100) lagSamples.push({ at: now - t0, lag });
  maxLag = Math.max(maxLag, lag);
  last = now;
}, 50);

const adapter = require(path.join(appDir, 'server', 'kernel-adapter.js'));

(async () => {
  // 等预热：直接调一个会 await ensureKrsScan 的对外接口
  const tSol = Date.now();
  const sols = await adapter.listSolutions();
  const solMs = Date.now() - tSol;
  console.log('listSolutions(首次)', solMs + 'ms  条数', sols.length);
  console.log('预热期间最大事件循环延迟', maxLag + 'ms');
  console.log('>100ms 延迟样本数', lagSamples.length, lagSamples.slice(0, 12));
  console.log('总耗时', Date.now() - t0 + 'ms');
  clearInterval(timer);
  process.exit(0);
})();