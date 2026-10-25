// W3 提交链 e2e：ws.version / kbase.object / ws.commit / ws.snapshots / ws.snapshot.restore
'use strict';
const path = require('path');
process.env.SERVICE_EXCHANGE_DIR = process.env.SERVICE_EXCHANGE_DIR
  || 'D:/AGI/Q_A/AI0001/Q_A/KRS/Service_Exchange';
const svc = require('./service-exchange');

const rid = () => 'w3-' + Date.now() + '-' + Math.floor(Math.random() * 1e6);

async function main() {
  // 1) kbase.list 找一个已挂载的非内核语境（Workshop 语境最适合写测试）
  const lr = await svc.call('kbase.list', {}, { timeoutMs: 8000 });
  if (!lr || !lr.ok) { console.log('kbase.list FAIL', lr); return; }
  console.log('kbases:', lr.payload.map(b => `${b.id}:${b.name}(ctx=${b.context},mounted=${b.mounted})`).join(' '));
  const ws = lr.payload.find(b => b.mounted && b.context != null && /Workshop|工作坊/i.test(b.name || ''));
  if (!ws) { console.log('no workshop ctx; available:', lr.payload.filter(b => b.mounted).map(b => `${b.name} ctx=${b.context}`)); return; }
  const CTX = ws.context;
  console.log('target ctx =', CTX, ws.name);

  // 2) ws.version
  const v0 = await svc.call('ws.version', { context: CTX }, { timeoutMs: 8000 });
  console.log('ws.version =>', JSON.stringify(v0));
  if (!v0 || !v0.ok) { console.log('FAIL ws.version'); return; }

  // 3) ws.commit：login 一个新对象（带 ShowStream 名 + CannedData 质料）
  const rid1 = rid();
  const commit1 = await svc.call('ws.commit', {
    context: CTX,
    baseVersion: v0.payload.version,
    requestId: rid1,
    ops: [{
      kind: 'login',
      pairs: [
        { q: 0xA0004, t: 'bytes', v: 'w3-test-object' },   // ShowStream = offset+4
        { q: 0xA0002, t: 'bytes', v: 'W3TESTPAYLOAD' },    // CannedData = offset+2
      ],
    }],
  }, { timeoutMs: 90000 });
  console.log('commit1 =>', JSON.stringify(commit1));
  if (!commit1 || !commit1.ok) { console.log('FAIL commit1'); return; }
  const newSI = commit1.payload.si[0];
  console.log('new object SI =', newSI, ' version', commit1.payload.version);

  // 4) kbase.object 读回验证
  const obj = await svc.call('kbase.object', { context: CTX, si: newSI }, { timeoutMs: 10000 });
  console.log('kbase.object =>', JSON.stringify(obj).slice(0, 400));

  // 5) 幂等回放：同 requestId 再提交 → replayed
  const replay = await svc.call('ws.commit', {
    context: CTX, baseVersion: 999999, requestId: rid1, ops: [],
  }, { timeoutMs: 30000 });
  console.log('replay =>', JSON.stringify(replay));

  // 6) 版本冲突：陈旧 baseVersion → conflict
  const conflict = await svc.call('ws.commit', {
    context: CTX, baseVersion: 0, requestId: rid(), ops: [],
  }, { timeoutMs: 30000 });
  console.log('conflict =>', JSON.stringify(conflict));

  // 7) put 更新对象
  const put = await svc.call('ws.commit', {
    context: CTX,
    baseVersion: commit1.payload.version,
    requestId: rid(),
    ops: [{
      kind: 'put', si: newSI,
      pairs: [
        { q: 0xA0004, t: 'bytes', v: 'w3-test-object-v2' },
        { q: 0xA0002, t: 'bytes', v: 'W3TESTPAYLOAD-V2' },
      ],
    }],
  }, { timeoutMs: 90000 });
  console.log('put =>', JSON.stringify(put));

  // 8) 文件落盘验证：对象文件应已写入 Workshop_KRS
  const fs = require('fs');
  const f = 'D:/AGI/Q_A/AI0001/Q_A/KRS/Workshop_KRS/' + newSI + '.txt';
  console.log('file exists:', fs.existsSync(f), f);

  // 9) ws.snapshots
  const snaps = await svc.call('ws.snapshots', { context: CTX }, { timeoutMs: 8000 });
  console.log('snapshots =>', JSON.stringify(snaps));

  // 10) 清理：logout 测试对象
  const del = await svc.call('ws.commit', {
    context: CTX,
    baseVersion: put && put.ok ? put.payload.version : undefined,
    requestId: rid(),
    ops: [{ kind: 'logout', si: newSI }],
  }, { timeoutMs: 90000 });
  console.log('logout =>', JSON.stringify(del));

  // 11) 快照回滚恢复删除（如果 logout 后快照还在，restore 最早快照会恢复对象文件；
  //     这里只验证 op 可用——选择 v0 快照）
  if (snaps && snaps.ok && snaps.payload.length) {
    const first = snaps.payload[0].id;
    const rst = await svc.call('ws.snapshot.restore', { context: CTX, snapshot: first }, { timeoutMs: 60000 });
    console.log('restore =>', JSON.stringify(rst));
    const v2 = await svc.call('ws.version', { context: CTX }, { timeoutMs: 8000 });
    console.log('ws.version after restore =>', JSON.stringify(v2));
  }
  console.log('DONE');
}

main().catch(e => { console.log('EX', e); });
