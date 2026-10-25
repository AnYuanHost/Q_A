const svc = require('./server/service-exchange.js');
const fs = require('fs');
const path = require('path');
const SOL = path.resolve('../../KRS/Data/KRS_Solution');
(async () => {
  const lan = fs.readFileSync(path.join(SOL, 'WorkshopDebugDemo.lan'), 'utf8');
  const pi  = fs.readFileSync(path.join(SOL, 'WorkshopDebugDemo.pi'), 'utf8');
  const c = await svc.call('ws.sol.compile', { context: 7, lan, pi });
  console.log('compile →', JSON.stringify(c.payload || c));
  if (c.ok) {
    const a = await svc.call('ws.sol.archive', { context: 7, lan, pi, name: 'WorkshopDebugDemo' });
    console.log('archive →', JSON.stringify(a.payload || a));
    if (a.ok) {
      const r = await svc.call('ws.route.register', { op: 'ws.dbgdemo', archiveSI: a.payload.archiveSI, flags: 0 });
      console.log('route →', JSON.stringify(r.payload || r));
    }
  }
  process.exit(0);
})().catch(e => { console.log('FATAL', e.message); process.exit(1); });
