'use strict';
const fs = require('fs');
const path = require('path');

const dir = process.argv[2] || path.join(process.env.TEMP || '/tmp', 'prof3');
const files = fs.readdirSync(dir).filter((x) => x.endsWith('.cpuprofile'));
const p = JSON.parse(fs.readFileSync(path.join(dir, files[0]), 'utf8'));

const byId = new Map(p.nodes.map((n) => [n.id, n]));
const parent = new Map();
for (const n of p.nodes) for (const c of n.children || []) parent.set(c, n.id);

const self = new Map();
for (let i = 0; i < p.samples.length; i++) {
  const id = p.samples[i];
  self.set(id, (self.get(id) || 0) + (p.timeDeltas[i] || 0));
}

/** 自底向上聚合：每个节点的 total = 自身 + 子树 */
const total = new Map();
for (const [id, t] of self) {
  let cur = id;
  const seen = new Set();
  while (cur != null && !seen.has(cur)) {
    seen.add(cur);
    total.set(cur, (total.get(cur) || 0) + t);
    cur = parent.get(cur);
  }
}

const label = (n) => {
  const cf = n.callFrame || {};
  return (cf.functionName || '(anon)') + ' @' + String(cf.url || '').split(/[\\/]/).pop() + ':' + cf.lineNumber;
};

const rows = [...total.entries()]
  .map(([id, t]) => ({ t: t / 1000, label: label(byId.get(id) || {}) , id}))
  .filter((r) => !/^\((root|program|idle|garbage collector|\(anon\))\)/.test(r.label))
  .sort((a, b) => b.t - a.t);

console.log('=== 按累计时间(含子树) Top 25 ===');
for (const r of rows.slice(0, 25)) console.log(String(Math.round(r.t)).padStart(7) + 'ms  ' + r.label);

/* 追 walk 的祖先链，确认是谁发起扫描 */
const walkIds = [...total.keys()].filter((id) => (byId.get(id).callFrame || {}).functionName === 'walk');
if (walkIds.length) {
  const id = walkIds.sort((a, b) => (total.get(b) || 0) - (total.get(a) || 0))[0];
  console.log('\n=== 最重的 walk 的祖先链（自顶向下）===');
  const chain = [];
  let cur = id;
  while (cur != null) { chain.push(label(byId.get(cur) || {})); cur = parent.get(cur); }
  chain.reverse().forEach((s, i) => console.log('  ' + '  '.repeat(i) + s)); 
}