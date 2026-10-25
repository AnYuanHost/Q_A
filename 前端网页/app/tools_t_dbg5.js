const fs=require('fs');
const svc=require('./server/service-exchange.js');
const DIR='D:/AGI/Q_A/AI0001/Q_A/KRS/Data/KRS_Solution';
(async()=>{
  const lan=fs.readFileSync(DIR+'/WorkshopDebugDemo.lan');
  const pi=fs.readFileSync(DIR+'/WorkshopDebugDemo.pi');
  const c=await svc.call('ws.sol.compile',{context:7,lan,pi},{timeoutMs:20000}).catch(e=>({err:e.message}));
  console.log('compile →',JSON.stringify(c.payload||c));
  const a=await svc.call('ws.sol.archive',{context:7,name:'WorkshopDebugDemo',folder:'KRS/Data/Workshop_KRS',offset:655360,archiveSI:655402,lan,pi},{timeoutMs:20000}).catch(e=>({err:e.message}));
  console.log('archive →',JSON.stringify(a.payload||a));
  const r=await svc.call('ws.route.register',{op:'ws.dbgdemo',archiveSI:655402,flags:0},{timeoutMs:10000}).catch(e=>({err:e.message}));
  console.log('route →',JSON.stringify(r.payload||r));
  process.exit(0);
})();
