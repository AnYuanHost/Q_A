'use strict';
const fs = require('fs');
const path = require('path');

const dir = process.argv[2] || path.join(process.env.TEMP || '/tmp', 'prof3');
const files = fs.readdirSync(dir).filter((x) => x.endsWith('.cpuprofile'));
if (!files.length) { console.log('没有 profile：' + dir); process.exit(1); }
const p = JSON.parse(fs.readFileSync(path.join(dir, files[0]), 'utf8'));
const byId = new Map(p.nodes.map((n) => [n.id, n]));
const self = new Map();
for (let i = 0; i < p.samples.length; i++) {
  const id = p.samples[i];
  self.set(id, (self.get(id) || 0) + (p.timeDeltas[i] || 0));
}
const rows = [...self.entries()].map(([id, t]) => {
  const n = byId.get(id) || { callFrame: {} };
  const cf = n.callFrame || {};
  return {
    t: t / 1000,
    fn: cf.functionName || '(anon)',
    url: String(cf.url || '').split(/[\\/]/).pop() + ':' + cf.lineNumber,
  };
});
rows.sort((a, b) => b.t - a.t);
const total = p.timeDeltas.reduce((a, b) => a + b, 0) / 1000;
console.log('profile 总时长', total.toFixed(0) + 'ms  （采样 ' + p.samples.length + '）');
for (const r of rows.slice(0, 20)) {
  console.log(String(Math.round(r.t)).padStart(7) + 'ms  ' + r.fn.padEnd(36) + ' @ ' + r.url);
}