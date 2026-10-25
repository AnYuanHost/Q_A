const svc=require('./server/service-exchange.js');
const fs=require('fs');
(async()=>{
  const lan=fs.readFileSync('D:/AGI/Q_A/AI0001/Q_A/KRS/Data/KRS_Solution/WorkshopDebugDemo.lan','utf8');
  const pi=fs.readFileSync('D:/AGI/Q_A/AI0001/Q_A/KRS/Data/KRS_Solution/WorkshopDebugDemo.pi','utf8');
  const c=await svc.call('ws.sol.compile',{context:7,lan,pi},{timeoutMs:30000});
  console.log('compile →',JSON.stringify(c.payload||c));
  if(!c.ok) {process.exit(1);}
  const a=await svc.call('ws.sol.archive',{context:7,lan,pi,name:'WorkshopDebugDemo'},{timeoutMs:30000});
  console.log('archive →',JSON.stringify(a.payload||a));
  if(!a.ok) {process.exit(1);}
  const r=await svc.call('ws.route.register',{op:'ws.dbgdemo',archiveSI:a.payload.archiveSI,flags:0},{timeoutMs:15000});
  console.log('route →',JSON.stringify(r.payload||r));
  process.exit(0);
})().catch(e=>{console.log('FATAL',e.message);process.exit(1);});
