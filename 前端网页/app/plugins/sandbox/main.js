/**
 * 进程级副本沙盒（Node 侧）：复制内核布局 → 独立 daemon（--daemon --sandbox）
 * → 试提交（ws.commit 到副本 KRS）→ 模拟运行（sandbox.run 部署 SLM 采集轨迹）。
 *
 * 布局（与 dist 包同构，相对路径登记链天然适配）：
 *   app/data/sandbox/<id>/
 *     x64/Release/Service_Base.exe   （沙盒 daemon，独立进程）
 *     x64/Debug/*.dll                （插件库，相对登记链 ..\..\x64\Debug）
 *     KRS/**                         （知识库副本 + 独立 Service_Exchange）
 *     sandbox.json                   （元数据：id/createdAt/status）
 *     daemon.log                     （spawn stdout/stderr 落盘）
 *
 * 客户端：service-exchange createClient({dir, exePath, spawnArgs})；
 * daemonPids 按 exePath 区分主/沙盒 daemon，可并存。
 */
'use strict';

const fs = require('fs');
const path = require('path');
const { spawn } = require('child_process');
const svcExchange = require('../../server/service-exchange.js');

/** 沙盒根目录（app/data/sandbox） */
function sandboxesDir(appDir) { return path.join(appDir, 'data', 'sandbox'); }
function sandDir(appDir, id) { return path.join(sandboxesDir(appDir), String(id)); }
function metaPath(dir) { return path.join(dir, 'sandbox.json'); }
function logPath(dir) { return path.join(dir, 'daemon.log'); }
/** 内核真正的日志：daemon 自己 freopen 到 x64/Release/daemon_err.log，
 *  插件 spawn 时给的 daemon.log 几乎恒为空——两者都要能读，否则
 *  「见 daemon.log」等于让用户看空白。 */
function errLogPath(dir) { return path.join(dir, 'x64', 'Release', 'daemon_err.log'); }
function readMeta(dir) { try { return JSON.parse(fs.readFileSync(metaPath(dir), 'utf8')); } catch { return null; } }
function writeMeta(dir, m) { fs.mkdirSync(dir, { recursive: true }); fs.writeFileSync(metaPath(dir), JSON.stringify(m, null, 2), 'utf8'); }

/** 仓库根 = appDir 上两级（前端网页/app → Q_A）。
 *
 *  打包布局下这个假设不成立：包结构是
 *      <pkg>/x64/Release/Service_Base.exe
 *      <pkg>/webapp/app/          ← appDir，上两级是 <pkg>/webapp（无 x64、无 KRS）
 *  此时真正的仓库根是 appDir 上三级。判据用「x64/Release/Service_Base.exe
 *  是否存在」而不是猜层数——开发树与包结构都能一次命中。
 *
 *  这里错位的后果非常隐蔽：copyLayout 复制不到任何东西 → 沙盒没有 exe →
 *  startSandbox 抛「沙盒不存在」/ warm 静默放弃 → 前端表现为"长时间未能
 *  初始化成功"，随后启发任务自然无法替换执行。 */
function repoRoot(appDir) {
  const candidates = [
    path.resolve(appDir, '..', '..'),       // 开发树：前端网页/app → 仓库根
    path.resolve(appDir, '..', '..', '..'), // 打包：webapp/app → 包根
  ];
  for (const c of candidates) {
    if (fs.existsSync(path.join(c, 'x64', 'Release', 'Service_Base.exe'))) return c;
  }
  // 都缺 exe 时退到「有 KRS 目录」的那个，至少让 KRS 复制能成功；
  // 仍找不到则返回开发树布局（保持旧行为，由调用方报错）。
  for (const c of candidates) {
    if (fs.existsSync(path.join(c, 'KRS'))) return c;
  }
  return candidates[0];
}

/** 需复制的最小布局：daemon exe + 插件 dll + KRS 运行必需目录。
 *  排除 Obsidian（文档图谱）、Adam/Eve（测试数据）、Test_KRS——
 *  沙盒 daemon 不消费，全量约省 240M → ~55M。 */
/* Referenced-solution registration: dedupe state must be scoped to one sandbox
 * lifecycle. A module-level set survives reset/destroy/inspire.start, and the
 * kernel-side route table does not - so the second run silently skips every
 * reference and their placeholders never get captured. Keyed by the
 * sandbox-lifecycle token (see refsEpoch). */
const refsDoneByEpoch = new Map();
function refsDone(epoch) {
  let s = refsDoneByEpoch.get(epoch);
  if (!s) { s = new Set(); refsDoneByEpoch.set(epoch, s); }
  return s;
}

const KRS_EXCLUDE = new Set(['Obsidian', 'KRS_Base_Adam', 'KRS_Base_Eve', 'Test_KRS', '_snapshots', 'Service_Exchange_Test']);
// 注意：Service_Base.exe 必须放在最后原子落盘——warmSandbox/startSandbox 以 exe 是否存在作为布局完整判据
const COPY_DIRS = [
  { src: ['x64', 'Debug'], dst: ['x64', 'Debug'], filter: (n, isDir) => isDir || n.endsWith('.dll') },
  { src: ['KRS'], dst: ['KRS'], filter: (n, isDir, rel) => (isDir && rel && !rel.includes('/') && !rel.includes('\\')) ? !KRS_EXCLUDE.has(n) : true },
];
const COPY_EXE = { src: ['x64', 'Release', 'Service_Base.exe'], dst: ['x64', 'Release', 'Service_Base.exe'] };

const layoutInflight = new Map();

async function copyDirIncrementalAsync(srcRoot, dstRoot, filterFn) {
  const fsp = fs.promises;
  await fsp.mkdir(dstRoot, { recursive: true });
  const fileJobs = [];
  const walk = async (curSrc, curDst, relPrefix) => {
    let entries = [];
    try { entries = await fsp.readdir(curSrc, { withFileTypes: true }); } catch { return; }
    let mkdirDone = false;
    for (const e of entries) {
      const rel = relPrefix ? `${relPrefix}/${e.name}` : e.name;
      const isDir = e.isDirectory();
      if (filterFn && !filterFn(e.name, isDir, rel)) continue;
      const sp = path.join(curSrc, e.name);
      const dp = path.join(curDst, e.name);
      if (isDir) {
        await fsp.mkdir(dp, { recursive: true });
        await walk(sp, dp, rel);
      } else if (e.isFile()) {
        if (!mkdirDone) { await fsp.mkdir(curDst, { recursive: true }); mkdirDone = true; }
        fileJobs.push({ sp, dp });
      }
    }
  };
  await walk(srcRoot, dstRoot, '');

  let idx = 0;
  const CONCURRENCY = 8;
  const worker = async () => {
    let batch = 0;
    while (idx < fileJobs.length) {
      const { sp, dp } = fileJobs[idx++];
      try {
        const ss = await fsp.stat(sp);
        let same = false;
        try {
          const ts = await fsp.stat(dp);
          same = ts.size === ss.size;
        } catch { /* 目标不存在 -> 复制 */ }
        if (!same) await fsp.copyFile(sp, dp);
      } catch { /* 单文件跳过 */ }
      if ((++batch % 32) === 0) await new Promise((r) => setImmediate(r));
    }
  };
  await Promise.all(Array.from({ length: Math.min(CONCURRENCY, fileJobs.length || 1) }, worker));
}

function copyLayoutAsync(repo, dst) {
  const key = path.normalize(dst);
  if (layoutInflight.has(key)) return layoutInflight.get(key);
  const fsp = fs.promises;
  const p = (async () => {
    await fsp.mkdir(dst, { recursive: true });
    for (const it of COPY_DIRS) {
      const s = path.join(repo, ...it.src);
      const d = path.join(dst, ...it.dst);
      let st = null;
      try { st = await fsp.stat(s); } catch { continue; }
      if (st.isDirectory()) {
        await copyDirIncrementalAsync(s, d, it.filter);
      }
    }
    // 沙盒独立交换目录保持空，并移除源树带入的 owner.txt
    for (const sub of ['requests', 'responses']) {
      const ex = path.join(dst, 'KRS', 'Service_Exchange', sub);
      await fsp.mkdir(ex, { recursive: true });
      let names = [];
      try { names = await fsp.readdir(ex); } catch { }
      for (const n of names) { try { await fsp.unlink(path.join(ex, n)); } catch { } }
    }
    try { await fsp.unlink(path.join(dst, 'KRS', 'Service_Exchange', 'owner.txt')); } catch { }

    // 最后原子写入 Service_Base.exe 作为布局完整标志
    const exeSrc = path.join(repo, ...COPY_EXE.src);
    const exeDst = path.join(dst, ...COPY_EXE.dst);
    try {
      await fsp.stat(exeSrc);
      await fsp.mkdir(path.dirname(exeDst), { recursive: true });
      const tmpExe = exeDst + '.' + process.pid + '.tmp';
      await fsp.copyFile(exeSrc, tmpExe);
      await fsp.rename(tmpExe, exeDst);
    } catch { }
  })().finally(() => {
    layoutInflight.delete(key);
  });
  layoutInflight.set(key, p);
  return p;
}

function mkClient(dir) {
  return svcExchange.createClient({
    dir: path.join(dir, 'KRS', 'Service_Exchange'),
    exePath: path.join(dir, 'x64', 'Release', 'Service_Base.exe'),
    spawnArgs: ['--daemon', '--sandbox'],
    timeoutMs: 25000,
  });
}

/** 同步"系统调试入口字典"这一份管理面数据（构建产物）。
 *  沙盒里的 KRS 是创建时复制的，仓库侧改字典后已有沙盒不会跟随，
 *  表现为"字典改了但系统调试下拉没变"。启动时覆盖即可（单文件、幂等）。 */
function syncEntryRegistry(repo, dir) {
  try {
    if (!repo || !dir) return false;
    if (!fs.existsSync(path.join(dir, 'x64', 'Release'))) return false;
    const rel = ['KRS', 'Workshop_KRS', 'inspire_entries.txt'];
    const s = path.join(repo, ...rel);
    if (!fs.existsSync(s)) return false;
    const d = path.join(dir, ...rel);
    fs.mkdirSync(path.dirname(d), { recursive: true });
    fs.copyFileSync(s, d);
    return true;
  } catch { return false; }
}

/** 读归属公告里的 pid（沙盒 KRS\Service_Exchange\owner.txt 第一行）。 */
function readOwnerPid(dir) {
  try {
    const p = path.join(dir, 'KRS', 'Service_Exchange', 'owner.txt');
    if (!fs.existsSync(p)) return 0;
    const first = fs.readFileSync(p, 'utf8').split(/\r?\n/)[0] || '';
    const pid = Number(String(first).trim());
    return Number.isFinite(pid) && pid > 0 ? pid : 0;
  } catch { return 0; }
}

/** WMI 强杀：对内核态阻塞（卡死在锁/IO）的 daemon 有效；taskkill 与
 *  Stop-Process 在这种进程上会返回成功但进程仍在，于是互斥量继续被占。 */
function forceTerminatePid(pid) {
  if (!pid) return false;
  try {
    const { execFileSync } = require('child_process');
    execFileSync('powershell', ['-NoProfile', '-Command',
      '$p = Get-CimInstance Win32_Process -Filter "ProcessId=' + pid + '";' +
      ' if ($p) { Invoke-CimMethod -InputObject $p -MethodName Terminate | Out-Null }'],
      { timeout: 15000, stdio: 'ignore' });
    return true;
  } catch { return false; }
}

/** 同步沙盒内核二进制：reset 只重拷 KRS（不动 exe/dll），于是老沙盒会一直
 *  跑旧内核——表现为"源码改了、沙盒行为没变"，比日志缺失更难察觉。
 *  只在 daemon 未启动时调用（运行中的 exe 被占用，覆盖必失败）。 */
function syncKernelBinary(repo, dir) {
  try {
    const rel = ['x64', 'Release', 'Service_Base.exe'];
    const s = path.join(repo, ...rel);
    const d = path.join(dir, ...rel);
    if (!fs.existsSync(s) || !fs.existsSync(d)) return false;
    if (fileMd5(s) === fileMd5(d)) return false;
    fs.copyFileSync(s, d);
    return true;
  } catch { return false; }
}

/** 沙盒内核是否落后于仓库产物。用于"daemon 已经被预热拉起"的情形：
 *  start 走 ping 成功分支时不会同步 exe（运行中覆盖必失败），于是沙盒
 *  一直跑旧内核，内核侧修复看起来全部无效（实测：BCR 压缩与
 *  Untractable 链捕获两处修复都没生效，因为沙盒 exe 停在上一版）。
 *  判据用**内容哈希**：size+mtime 在增量编译后经常一样（同样的体积、
 *  甚至秒级同 mtime），于是"以为已经同步"而继续跑旧进程。 */
function fileMd5(p) {
  const crypto = require('crypto');
  return crypto.createHash('md5').update(fs.readFileSync(p)).digest('hex');
}

function kernelBinaryStale(repo, dir) {
  try {
    const rel = ['x64', 'Release', 'Service_Base.exe'];
    const s = path.join(repo, ...rel);
    const d = path.join(dir, ...rel);
    if (!fs.existsSync(s) || !fs.existsSync(d)) return false;
    return fileMd5(s) !== fileMd5(d);
  } catch { return false; }
}

/** 同步方案源码目录 `KRS/Data/KRS_Solution`（.lan/.pi）。
 *  这是"构建输入"，改动最频繁；沙盒里的副本一旦落后，部署出来的机件就是
 *  旧版——实证：老沙盒的 `DbgInspireLoop.lan` 还写着
 *  `BootstrapCatchInspire (Engine BSDM)`（档案驱动），而仓库早已改成
 *  `DbgCatchKeyedPending (Engine DbgRoutes)`（路由驱动）。于是系统调试里
 *  投递任何键都 builds=0、链只有 1 个 pending 节点，看起来"投递成功但不显示、
 *  不步进"。只覆盖仓库里存在的同名文件，不删除沙盒侧的草稿（_debug_draft）。 */
function syncSolutionSources(repo, dir) {
  let n = 0;
  try {
    const rel = ['KRS', 'Data', 'KRS_Solution'];
    const src = path.join(repo, ...rel);
    const dst = path.join(dir, ...rel);
    if (!fs.existsSync(src) || !fs.existsSync(dst)) return 0;
    for (const name of fs.readdirSync(src)) {
      if (!/\.(lan|pi)$/i.test(name)) continue;
      const s = path.join(src, name), d = path.join(dst, name);
      try {
        const ss = fs.statSync(s);
        if (fs.existsSync(d)) {
          const ds = fs.statSync(d);
          if (ds.size === ss.size && ds.mtimeMs === ss.mtimeMs) continue;
        }
        fs.copyFileSync(s, d);
        n++;
      } catch { /* 单文件失败不阻断启动 */ }
    }
  } catch { /* ignore */ }
  return n;
}

/** 读日志尾部（诊断信息随错误一起返回，避免"见 daemon.log"却无从下手） */
function readTail(p, n) {
  try {
    const sz = fs.statSync(p).size;
    const fd = fs.openSync(p, 'r');
    const buf = Buffer.alloc(Math.min(n, sz));
    fs.readSync(fd, buf, 0, buf.length, Math.max(0, sz - buf.length));
    fs.closeSync(fd);
    return buf.toString('utf8');
  } catch { return ''; }
}

/** spawn 沙盒 daemon：stdout/stderr 落 daemon.log（detached + unref） */
function spawnDaemon(dir) {
  // 预热（每 10s 的 warmSandbox）与 start 都会走到这里。预热常常先于
  // 用户的 start 跑，先前的实现只在 "ping 失败" 分支里同步 exe，
  // 于是预热拉起的永远是旧内核副本，内核侧修复全部不生效。
  // spawn 前无条件同步一次（此时还没有 daemon 占用该文件）。
  try { syncKernelBinary(repoRoot(path.resolve(dir, '..', '..', '..')), dir); } catch { }
  const exe = path.join(dir, 'x64', 'Release', 'Service_Base.exe');
  if (!fs.existsSync(exe)) throw new Error('沙盒布局缺少 Service_Base.exe：' + dir);
  const out = fs.openSync(logPath(dir), 'a');
  // 诊断开关透传：QA_SB_DIAG=1 时给沙盒内核加 QA_PERF（只输出 [STEPT]/[SCAN]/[QN]
  // 三行开销指纹）。**默认不开**，且只加窄开关 QA_PERF 而不是 QA_DIAG——
  // 后者让内核每相位都 fprintf，实测单步从 200ms 涨到 23s，沙盒会超时自行退出。
  const dbgEnv = Object.assign({}, process.env);
  if (dbgEnv.QA_SB_DIAG) { dbgEnv.QA_PERF = '1'; delete dbgEnv.QA_DIAG; }
  else { delete dbgEnv.QA_PERF; delete dbgEnv.QA_DIAG; }
  const p = spawn(exe, ['--daemon', '--sandbox'], {
    cwd: path.dirname(exe), detached: true, stdio: ['ignore', out, out],
    env: dbgEnv,
  });
  p.unref();
  fs.closeSync(out);
  if (svcExchange.invalidateDaemonList) svcExchange.invalidateDaemonList();
  if (svcExchange.noteDaemonPid) svcExchange.noteDaemonPid(exe, p.pid);
  return p.pid;
}

module.exports = {
  activate(ctx) {
    const adapter = require('../../server/kernel-adapter.js');
    const appDir = ctx.appDir;

    function listSandboxes() {
      const root = sandboxesDir(appDir);
      let names = [];
      try { names = fs.readdirSync(root); } catch { return []; }
      return names.filter((n) => {
        const d = sandDir(appDir, n);
        return fs.existsSync(metaPath(d));
      }).map((n) => {
        const d = sandDir(appDir, n);
        const meta = readMeta(d) || { id: n };
        const client = mkClient(d);
        meta.dir = d;
        meta.running = client.daemonRunning();
        meta.pids = client.daemonPids();
        return meta;
      });
    }

    async function startSandbox(id) {
      const dir = sandDir(appDir, id);
      const inf = layoutInflight.get(path.normalize(dir));
      if (inf) await inf;
      if (!fs.existsSync(path.join(dir, 'x64', 'Release', 'Service_Base.exe'))) {
        const e = new Error('沙盒不存在：' + id); e.code = 404; throw e;
      }
      const client = mkClient(dir);
      // 入口字典是"管理面数据"：它是构建产物（由 inspire_entry_gen.py 生成），
      // 沙盒里的那份是创建时的副本。仓库侧改过之后，已有沙盒不会自动跟随，
      // 表现为"改了字典、系统调试下拉还是旧的"。每次启动同步这一份小文件。
      syncEntryRegistry(repoRoot(appDir), dir);
      // 探活优先，进程枚举只当提示：枚举有缓存/降级两态，降级时
      // daemonRunning() 会保守返回 true（为防重复拉起），于是 stop-all 之后
      // start 变成空操作、后续每个 op 干等到超时。真正的判据只有一个——
      // ping 得到 pong。
      const pingOnce = async (ms) => {
        try { await client.call('service.ping', {}, { timeoutMs: ms, noSpawn: true }); return true; }
        catch { return false; }
      };
      let up = await pingOnce(2000);
      {
        // 方案源码是"构建输入"，**.lan 只在 materialize 时读**，所以即使
        // daemon 已经在跑也要同步——否则"start 是空操作"就等于永远用旧机件
        //（实测：包内老沙盒 DbgInspireLoop.lan 还是档案驱动旧版，
        //  表现为投递成功但 builds=0、链只有 1 个节点）。
        const repo = repoRoot(appDir);
        const synced = syncSolutionSources(repo, dir);
        if (synced > 0) {
          try {
            fs.appendFileSync(logPath(dir),
              '[sync] solution sources refreshed n=' + synced + '\n');
          } catch { }
        }
      }
      if (up && kernelBinaryStale(repoRoot(appDir), dir)) {
        // 内核换代：预热可能已经把旧 daemon 拉起来，ping 成功会让下面的
        // 同步分支整段跳过。这里先停掉旧 daemon，让 !up 分支完成换代。
        try {
          await stopSandbox(id);
          fs.appendFileSync(logPath(dir),
            '[sync] kernel binary refreshed (daemon stopped for upgrade)\n');
        } catch { }
        up = false;
      }
      if (!up) {
        // 未在跑：内核二进制只能这时同步（运行中的 exe 被占用，覆盖必失败）。
        syncKernelBinary(repoRoot(appDir), dir);
        // 已有 daemon 时重复 spawn 是安全的：内核单实例闸门会让新进程直接退出。
        try { spawnDaemon(dir); } catch (e) { /* 交给下面的等待与日志报错 */ }
        // 等内核初始化（冷启动 8~40s）：轮 ping 直到通，绝不中途放弃。
        const deadline = Date.now() + 90000;
        let lastErr = '';
        while (Date.now() < deadline) {
          try { await client.call('service.ping', {}, { timeoutMs: 3000, noSpawn: true }); up = true; break; }
          catch (e) { lastErr = String((e && e.message) || e); await new Promise(r => setTimeout(r, 300)); }
        }
        if (!up) {
          const tail = readTail(errLogPath(dir), 1500) || readTail(logPath(dir), 1500);
          throw new Error('沙盒 daemon 启动超时（' + lastErr + '）——内核日志尾部:\n' + tail);
        }
      }
      adapter.registerSandboxClient(String(id), client);
      const meta = readMeta(dir) || { id };
      meta.status = 'running';
      meta.startedAt = new Date().toISOString();
      writeMeta(dir, meta);
      ctx.emit('sandbox-state', { id, status: 'running' });
      return { ok: true, id, pids: client.daemonPids() };
    }

    /** 惰性取沙盒客户端：daemon 可能在本 server 启动前已存活（注册表为空），
     *  每次调用无条件重建 client 并登记，避免 adapter.svc 404。 */
    function svcFor(id) {
      const client = mkClient(sandDir(appDir, String(id)));
      adapter.registerSandboxClient(String(id), client);
      return client;
    }

    /** 方案源码图2 里被引用的方案名（只保留 KRS_Solution 里真有同名 .lan 的）。
     *  节点形态：缩进的 OpName 行，下一行 "( … )"：据此把节点名与参数/状态行分开。 */
    function referencedSolutions(solDir, stem) {
      let txt;
      try { txt = fs.readFileSync(path.join(solDir, stem + '.lan'), 'utf8'); }
      catch { return []; }
      const blocks = [];
      let depth = 0, cur = '';
      for (const ch of txt) {
        if (ch === '{') { depth++; if (depth === 1) { cur = ''; continue; } }
        else if (ch === '}') { depth--; if (depth === 0) { blocks.push(cur); continue; } }
        if (depth > 0) cur += ch;
      }
      const lines = String(blocks[1] || '')
        .split(/\r?\n/).map((s) => s.trim()).filter(Boolean);
      const out = [];
      for (let i = 0; i < lines.length - 1; i++) {
        if (!/^[A-Za-z_][A-Za-z0-9_]*$/.test(lines[i])) continue;
        if (!lines[i + 1].startsWith('(')) continue;
        if (lines[i] !== stem) out.push(lines[i]);
      }
      return out;
    }

    /** 收集"图2 里被引用、且磁盘上确有其 .lan"的方案名（含子方案自身的引用，
     *  最多两层）。这是一次纯文件读取，**不**逐条走 sandbox.task.register：
     *  每条 register 都是一次交换（~1.5s），一级链就会拖到二十秒并触发 504。
     *  refs 随 register 一起交给内核，由它在进程内批量补登记路由。 */
    function collectRefs(solDir, stem, depth, acc) {
      const out = acc || [];
      // 深度上限决定"第几层子方案的子方案"能被登记。范式案例链是
      // View→CaseRun→ParadigmSyllogismRun→SyllogismDecode→Stage1→Stage2，
      // 深度 2 只覆盖到第三层，第四层以后的占位永远 nomatch（捕获扫到却
      // 认不出、也不报错）。放宽到 6：链路再深几层也不会静默断掉，
      // 而方案数量有限，多登记几次的代价可忽略。
      if (depth > 6) return out;
      for (const nm of referencedSolutions(solDir, stem)) {
        if (out.includes(nm)) continue;
        if (!fs.existsSync(path.join(solDir, nm + '.lan'))) continue;
        out.push(nm);
        collectRefs(solDir, nm, depth + 1, out);
      }
      return out;
    }

    /* 待登记的被引用方案队列（按沙盒 id 分组）。不要一次性排空：daemon 的 op
     * 是串行的，20 条 register × 0.2~1.5s 会把队列堵满，后续 post/step 直接超时。
     * 这里每次 step 顺带登记一条，成本摊到用户的步进操作里。 */
    const refQueue = new Map();
    /* Lifecycle token: any operation that wipes the kernel-side route table
     * (inspire.start / reset / create / destroy / start-after-stop) must also
     * bump this, otherwise the "already registered" set keeps suppressing
     * registration while the kernel has nothing. */
    const refEpochCounter = new Map();
    function bumpRefEpoch(id) {
      const k = String(id);
      refEpochCounter.set(k, (refEpochCounter.get(k) || 0) + 1);
      refQueue.delete(k);
    }
    function refEpochKey(id) {
      const k = String(id);
      return k + '#' + (refEpochCounter.get(k) || 0);
    }
    async function drainOneRef(id) {
      const q = refQueue.get(refEpochKey(id));
      if (!q || !q.length) return;
      const nm = q.shift();
      try {
        await svcFor(id).call('sandbox.task.register',
          { name: nm, stem: nm }, { timeoutMs: 20000 });
      } catch { /* 单条失败不影响后续 */ }
    }
    function enqueueRefs(id, names) {
      const k = refEpochKey(id);
      const done = refsDone(k);
      const q = refQueue.get(k) || [];
      for (const nm of names || []) {
        if (!done.has(nm)) { done.add(nm); q.push(nm); }
      }
      refQueue.set(k, q);
      return q.length;
    }

    async function stopSandbox(id) {
      const dir = sandDir(appDir, id);
      const client = mkClient(dir);
      // 先记下归属 pid：shutdown 成功后 owner.txt 会被内核删掉，而"卡死的
      // daemon"根本不会响应 shutdown，只能靠这个 pid 强杀。
      const ownerPid = readOwnerPid(dir);
      // shutdown ×2：第一次引擎退出，第二次宿主退进程
      for (let i = 0; i < 2; i++) {
        try { await client.call('service.shutdown', {}, { timeoutMs: 4000, noSpawn: true }); } catch { }
        await new Promise(r => setTimeout(r, 300));
      }
      const killed = client.stopDaemon();
      // 卡死内核兜底：它持有按交换目录命名的单实例互斥量，不杀掉的话之后
      // 每次 spawn 都会 [INST] another daemon already owns -> 沙盒永久起不来。
      // taskkill/Stop-Process 对内核态阻塞的进程无效（实测返回成功但进程仍在），
      // WMI Terminate 走另一条路径，实测能杀掉。
      if (ownerPid) forceTerminatePid(ownerPid);
      adapter.unregisterSandboxClient(String(id));
      const meta = readMeta(dir) || { id };
      meta.status = 'stopped';
      writeMeta(dir, meta);
      ctx.emit('sandbox-state', { id, status: 'stopped' });
      return { ok: true, id, killed };
    }

    // 沙盒预热+保活：服务起来后后台建布局 + 拉起 daemon + 预部署启发
    // 循环——内核字典加载（~8-20s）与 DbgInspireLoop 首次冷部署在用户
    // 首次点「调试」前完成，省掉冷启动等待；之后每 10s 探活，daemon
    // 无论因何消失都在后台重拉。dbg（系统调试）与 script（单脚本调试）
    // 两个沙盒同样预热——脚本工作区的 loadTask 直接用 script 沙盒，
    // 不预热会让用户每次冷启动全额付费。失败静默：首次 ensure 仍走
    // 正常创建/启动路径兜底。重拉在 daemon.log 落 [warm] 痕迹供计数。
    const warmTargets = ['dbg', 'script'];
    const warmState = {};
    /** 用户主动操作过 → 本 daemon 生命周期内 warm 不再重臂（重臂会清链）。 */
    function markUserEngaged(id) {
      const k = String(id);
      const st = warmState[k] || (warmState[k] = { inspired: false, pid: 0, nextTry: 0 });
      st.engaged = true;
      st.inspired = true;
    }
    const warmSandbox = async (id) => {
      try {
        const dir = sandDir(appDir, id);
        const exe = path.join(dir, 'x64', 'Release', 'Service_Base.exe');
        if (!fs.existsSync(exe)) {
          try { await copyLayoutAsync(repoRoot(appDir), dir); } catch { }
        }
        if (!fs.existsSync(metaPath(dir))) {
          writeMeta(dir, { id, createdAt: new Date().toISOString(), status: 'created' });
        }
        if (!fs.existsSync(exe)) return;
        const client = mkClient(dir);
        if (!client.daemonRunning()) {
          const pid = spawnDaemon(dir);
          try {
            fs.appendFileSync(logPath(dir),
              `[warm] respawn ${id} daemon pid=${pid} ${new Date().toISOString()}\n`);
          } catch { }
          return;
        }
        // 预部署启发循环：inspire.start 会 **teardown + 再部署**（等于清空
        // 用户当前的链）。因此这里必须严格自律：
        //   · 只在"该 daemon 还没部署过"时做一次（按 pid 跟踪，换代才重做）；
        //   · 失败后退避 60s，不要每 10s 重臂一次（实测重臂风暴会把用户
        //     刚投递的链反复拆掉：日志里 step-engine bound 出现 133 次，
        //     最后引擎为空、post/step 全部失败）；
        //   · 用户一旦自己操作过（投递/步进），本次 daemon 生命周期内不再插手。
        const curPid = readOwnerPid(dir) || 0;
        const st = warmState[id] || (warmState[id] = { inspired: false, pid: 0, nextTry: 0 });
        if (curPid !== st.pid) { st.pid = curPid; st.inspired = false; st.nextTry = 0; }
        if (st.engaged) return;
        if (st.inspired || Date.now() < st.nextTry) return;
        {
          st.inspired = true;
          // script 沙盒走 attach=0（脚本调试不需要档案解法挂接，省 ~2.8s）；
          // dbg（系统调试）保留完整挂接。
          client.call('sandbox.inspire.start', { attach: id === 'script' ? 0 : 1 },
            { timeoutMs: 60000, noSpawn: true })
            .then((r) => {
              const code = r && r.payload ? Number(r.payload.code) : 0;
              if (!r.ok || code !== 1) {
                st.inspired = false;
                st.nextTry = Date.now() + 60000;
              }
            })
            .catch(() => { st.inspired = false; st.nextTry = Date.now() + 60000; });
        }
      } catch { }
    };
    let _warmRunning = false;
    const warmAll = async () => {
      if (_warmRunning) return;
      _warmRunning = true;
      try {
        for (const id of warmTargets) await warmSandbox(id);
      } finally {
        _warmRunning = false;
      }
    };
    setTimeout(() => { warmAll().catch(() => { }); }, 3000);
    setInterval(() => { warmAll().catch(() => { }); }, 10000).unref();

    return {
      commands: {
        /** 列出全部沙盒（含 running 状态） */
        async list() { return { sandboxes: listSandboxes() }; },

        /** 创建：复制布局到 app/data/sandbox/<id> */
        async create({ id } = {}) {
          const sid = String(id || ('sb' + Date.now() % 100000));
          const dir = sandDir(appDir, sid);
          if (fs.existsSync(metaPath(dir))) { const e = new Error('沙盒已存在：' + sid); e.code = 409; throw e; }
          const repo = repoRoot(appDir);
          if (!fs.existsSync(path.join(repo, 'x64', 'Release', 'Service_Base.exe'))) {
            throw new Error('找不到内核产物：' + path.join(repo, 'x64', 'Release'));
          }
          ctx.emit('sandbox-state', { id: sid, status: 'copying' });
          await copyLayoutAsync(repo, dir);
          writeMeta(dir, { id: sid, createdAt: new Date().toISOString(), status: 'created' });
          ctx.emit('sandbox-state', { id: sid, status: 'created' });
          return { ok: true, id: sid, dir };
        },

        async start({ id } = {}) { bumpRefEpoch(id); return startSandbox(id); },
        async stop({ id } = {}) { bumpRefEpoch(id); return stopSandbox(id); },

        /** 重置：停止 → 重拷 KRS（不动 exe/dll）→ 启动 */
        async reset({ id } = {}) {
          const dir = sandDir(appDir, String(id));
          if (!fs.existsSync(dir)) { const e = new Error('沙盒不存在：' + id); e.code = 404; throw e; }
          bumpRefEpoch(id);
          await stopSandbox(id);
          const repo = repoRoot(appDir);
          const krs = path.join(dir, 'KRS');
          // reset 的目标是"运行期状态归零"，不是"把 1.3GB 档案重写一遍"。
          // 早期实现整目录 rmSync 再全量 cpSync：实测 71263ms/73672ms，
          // 而其中绝大多数字段文件在两次 reset 之间根本没变。
          // 现在先只清运行期产物（交换目录、快照、沙盒内嵌副本），
          // 其余交给 copyLayout 的增量同步（同大小即跳过）。
          // 需要真正全量重灌时先 destroy 再 create（语义上等价于全新沙盒）。
          for (const sub of ['Service_Exchange', 'Service_Exchange_Test', '_snapshots']) {
            try { fs.rmSync(path.join(krs, sub), { recursive: true, force: true }); } catch { }
          }
          if (fs.existsSync(krs)) {
            for (const n of fs.readdirSync(krs)) {
              if (/^\d+\.(txt|req|resp)$/i.test(n)) {
                try { fs.unlinkSync(path.join(krs, n)); } catch { }
              }
            }
          }
          // 与 copyLayoutAsync 同规则的 KRS 异步过滤复制（增量，不阻塞 HTTP 事件循环）
          await copyLayoutAsync(repo, dir);
          return startSandbox(id);
        },

        /** 销毁：停止 + 删目录 + 注销客户端 */
        async destroy({ id } = {}) {
          await stopSandbox(id);
          const dir = sandDir(appDir, String(id));
          fs.rmSync(dir, { recursive: true, force: true });
          ctx.emit('sandbox-state', { id, status: 'destroyed' });
          return { ok: true, id };
        },

        /** 试提交：把工作区草稿以 ws.commit 递交沙盒 → 重启 → 启动验证 */
        async applyDraft({ id, context, ops, baseVersion } = {}) {
          const client = svcFor(id);
          const r = await client.call('ws.commit', { context, ops, baseVersion }, { timeoutMs: 30000 });
          await stopSandbox(id);
          await startSandbox(id);
          const verify = await svcFor(id).call('kbase.list', {}, { timeoutMs: 10000 });
          return { ok: true, commit: r.payload, verify: verify.payload };
        },

        /** 模拟运行：sandbox.run {archive|name, rounds, timeoutMs} → 逐轮快照轨迹 + 变量转储 */
        async run({ id, archive, name, rounds, timeoutMs } = {}) {
          const client = svcFor(id);
          const params = {};
          if (archive) params.archive = Number(archive);
          if (name) params.name = String(name);
          if (rounds) params.rounds = Number(rounds);
          if (timeoutMs) params.timeoutMs = Number(timeoutMs);
          const r = await client.call('sandbox.run', params, { timeoutMs: (params.timeoutMs || 15000) + 20000 });
          ctx.emit('sandbox-trace', { id, result: r.payload });
          return { ok: r.ok, payload: r.payload, err: r.err };
        },

        /** 调试载入：编辑区草稿 .lan/.pi 写入沙盒 KRS_Solution → sandbox.load
         *  部署但**不驱动**——变量绑定即"注册"，引擎留堆待 step。 */
        async load({ id, lan, pi, name, archive } = {}) {
          const dir = sandDir(appDir, String(id));
          const solName = name ? String(name) : '_debug_draft';
          if (lan != null || pi != null) {
            const solDir = path.join(dir, 'KRS', 'Data', 'KRS_Solution');
            fs.mkdirSync(solDir, { recursive: true });
            fs.writeFileSync(path.join(solDir, solName + '.lan'), String(lan || ''), 'utf8');
            fs.writeFileSync(path.join(solDir, solName + '.pi'), String(pi || ''), 'utf8');
          }
          const client = svcFor(id);
          const params = {};
          if (archive) params.archive = Number(archive);
          else params.name = solName;
          const r = await client.call('sandbox.load', params, { timeoutMs: 30000 });
          return { ok: r.ok, payload: r.payload, err: r.err };
        },

        /** 调试载入（启发流水线）：草稿 .lan/.pi 写入沙盒 KRS_Solution →
         *  inspire.start（重臂 DbgInspireLoop 引擎、清路由表与调试作用域）
         *  → task.register（stem 物化 SLM 入 DbgRoutes）→ task.post 投递
         *  Pending 父任务 → 首帧 step 快照。与系统调试同一条捕获-构建-
         *  执行流水线，取代 sandbox.load 的专用步进引擎（该路径引擎形态
         *  与启发循环不兼容，衍生启发链无法接续）。
         *  重复调用幂等：inspire.start 每次完整重臂，等同重置。 */
        async loadTask({ id, lan, pi, name, stem, attach } = {}) {
          markUserEngaged(id);
          const dir = sandDir(appDir, String(id));
          const solName = name ? String(name) : '_debug_draft';
          // stem 可与任务键不同：用"源头方案"当模板抛父问题
          // （name=父问题键、stem=<Stem>Source，图1 空）。
          const stemName = stem ? String(stem) : solName;
          if (lan != null || pi != null) {
            const solDir = path.join(dir, 'KRS', 'Data', 'KRS_Solution');
            fs.mkdirSync(solDir, { recursive: true });
            fs.writeFileSync(path.join(solDir, stemName + '.lan'), String(lan || ''), 'utf8');
            fs.writeFileSync(path.join(solDir, stemName + '.pi'), String(pi || ''), 'utf8');
          }
          const client = svcFor(id);
          // attach=0：跳过解法档案字典挂接（每次重臂 ~2.8s → ~0.05s）。
          // 脚本调试的 SLM 由 stem 物化、运算走 Math 运算字典，不依赖档案
          // 解法；若脚本引用档案解法，调用方传 attach:1 走完整挂接。
          const AttachU = (attach === undefined || attach === null) ? 0 : Number(attach);
          // 新内核单 op 合并（inspire.start+register+post+step 一次交换，
          // ~290ms → ~160ms）。旧内核回 unknown_op → 回退下方四步序列。
          const merged = await client.call('sandbox.loadTask',
            { name: solName, stem: stemName, attach: AttachU, count: 1 }, { timeoutMs: 150000 });
          if (merged && merged.ok && merged.payload && Number(merged.payload.code) === 1) {
            return { ok: true, payload: Object.assign({ name: solName }, merged.payload) };
          }
          const mergedUnknown = !merged ||
            (!merged.ok && /unknown_op/i.test(String((merged && merged.err) || '')));
          if (!mergedUnknown) {
            return { ok: false, payload: merged && merged.payload,
              err: (merged && merged.err) || 'load_task_failed' };
          }
          const insp = await client.call('sandbox.inspire.start', { attach: AttachU }, { timeoutMs: 30000 });
          const icode = insp && insp.payload ? Number(insp.payload.code) : 0;
          if (!insp.ok || icode !== 1) {
            return { ok: false, payload: insp && insp.payload, err: (insp && insp.err) || ('inspire_start_failed code=' + icode) };
          }
          const reg = await client.call('sandbox.task.register',
            { name: solName, stem: stemName }, { timeoutMs: 30000 });
          const rcode = reg && reg.payload ? Number(reg.payload.code) : 0;
          if (!reg.ok || rcode !== 1) {
            return { ok: false, payload: reg && reg.payload, err: (reg && reg.err) || ('task_register_failed code=' + rcode) };
          }
          const post = await client.call('sandbox.task.post',
            { name: solName, count: 1 }, { timeoutMs: 30000 });
          const pcode = post && post.payload ? Number(post.payload.code) : 0;
          if (!post.ok || pcode !== 1) {
            return { ok: false, payload: post && post.payload, err: (post && post.err) || ('task_post_failed code=' + pcode) };
          }
          // 首帧快照：Pending 链头已挂出（挂起态）；vars/qflow 随捕获-
          // 构建在后续 step 填充。step 失败同样回报——调用方按冻结处理。
          const snap = await client.call('sandbox.step', {}, { timeoutMs: 75000 });
          const payload = Object.assign({ code: 1, name: solName },
            snap && snap.payload ? snap.payload : {});
          return { ok: !!(snap && snap.ok), payload, err: snap && snap.err };
        },

        /** 步进：sandbox.step → 驻留引擎泵一轮四相位 + 变量活值转储 */
        async step({ id } = {}) {
          const client = svcFor(id);
          markUserEngaged(id);
          // 顺带登记一条"被引用方案"（见 refQueue）：放在 step 前，链上占位
          // 在下一轮就能被捕获；成本被摊薄到每次步进，不会堵满串行 op 队列。
          await drainOneRef(id);
          // 表单回执等待是泵内长轮询（引擎常量 164195 = 60s）：
          // step 超时必须大于该等待，否则等待表单时会被误报为超时失败。
          const r = await client.call('sandbox.step', {}, { timeoutMs: 75000 });
          return { ok: r.ok, payload: r.payload, err: r.err };
        },

        /** 系统调试：启动专用启发循环（DbgInspireLoop + DbgRoutes） */
        async inspireStart({ id } = {}) {
          const client = svcFor(id);
          markUserEngaged(id);
          // Re-arm wipes the kernel-side route table: the client-side
          // "already registered" set must be wiped with it.
          bumpRefEpoch(id);
          // 冷启动（daemon 刚拉起来、KRS 1.1G 还在装字典）时重臂要几十秒：
          // 30s 会让一次正常启动被报成 504，然后用户以为"沙盒起不来"。
          const r = await client.call('sandbox.inspire.start', {}, { timeoutMs: 90000 });
          return { ok: r.ok, payload: r.payload, err: r.err };
        },

        /** 系统调试：注册任务键 → 解法 SLM（archive SI 或脚本 stem 二选一） */
        async taskRegister({ id, name, archive, stem } = {}) {
          const client = svcFor(id);
          const params = { name: String(name || '') };
          if (archive != null && archive !== '') params.archive = Number(archive);
          if (stem != null && stem !== '') params.stem = String(stem);
          const r = await client.call('sandbox.task.register', params, { timeoutMs: 30000 });
          // 被引用方案的路由登记**不阻塞**本次调用：每条 register 都要物化一次
          // SLM（0.2~1.5s），放在同一次 HTTP 里必超时（实测 36s → 504）。
          // 后台补齐即可——链上的占位在补到之前停在 pending，补齐后自动被捕获。
          if (r && r.ok && Number((r.payload || {}).code) === 1) {
            const solDir = path.join(sandDir(appDir, String(id)), 'KRS', 'Data', 'KRS_Solution');
            enqueueRefs(id, collectRefs(solDir, params.stem || params.name, 0, []));
          }
          return { ok: r.ok, payload: r.payload, err: r.err };
        },

        /** 系统调试：入口字典（工作坊知识库登记过的顶层启发任务入口） */
        async entryList({ id } = {}) {
          const client = svcFor(id);
          const r = await client.call('sandbox.entry.list', {}, { timeoutMs: 20000 });
          return { ok: r.ok, payload: r.payload, err: r.err };
        },

        /** 系统调试：枚举可投递的任务键（内核已按入口字典过滤） */
        async taskList({ id } = {}) {
          const client = svcFor(id);
          const r = await client.call('sandbox.task.list', {}, { timeoutMs: 30000 });
          return { ok: r.ok, payload: r.payload, err: r.err };
        },

        /** 系统调试：向启发循环投递 Pending 父任务
         *
         *  投递前必须先 register。两条原因，缺任一条链都走不下去：
         *   1) register 才会把键物化进 DbgRoutes。仅靠 post，构建会回退到
         *      BSDM 字典里的旧归档（实测 params=48、零个 CalcPostKeyedTask），
         *      于是 CalculatorStart 建出没有投递节点的图，链在第一跳就停。
         *   2) register 同时播种 .pi 的 Common 字面量、Login 槽与信号量项。
         *      post 单独执行时这些都没有，下游 {ctxSI,name} 查项抛异常，
         *      节点驻留 Tractable 反复重试，表现为"启发任务无法完成替换"。
         *  注册幂等（同名 stem 重复注册只是重建条目），失败不阻断投递，
         *  以便真正缺失的服务仍按原样报错。 */
        async taskPost({ id, name, count, dup, stem, args } = {}) {
          const client = svcFor(id);
          // 用户投递后，warm 不得再重臂（重臂 teardown 会清掉这条链）。
          markUserEngaged(id);
          const key = String(name || '');
          // stem：用哪个方案物化进 DbgRoutes（= 谁回答这个问题）。
          // 注意不能用 `<key>Source` 当默认值：源头方案（图1 空、图2 单
          // Pending 节点）只**声明问题**，它把问题键注册成自己的 SLM 后，
          // 路由驱动捕获会把这条源码方案当成答案反复构建同一条单节点链
          // （实测链停在 2 节点、vars 只有 4 项）。正确答案是**签名相同的
          // 那条真方案**，所以默认用同名方案；需要显式改模板时再传 stem。
          const template = String(stem || key);
          if (key) {
            const solDir = path.join(sandDir(appDir, String(id)), 'KRS', 'Data', 'KRS_Solution');
            try {
              await client.call('sandbox.task.register',
                { name: key, stem: template }, { timeoutMs: 30000 });
              enqueueRefs(id, collectRefs(solDir, template, 0, []));
            } catch { /* 注册失败交给 post 的既有错误路径 */ }
          }
          const params = { name: key };
          if (count != null && count !== '') params.count = Number(count);
          if (dup != null && dup !== '') params.dup = Number(dup);
          // args: UInt sequence seeded into the sandbox context in .pi leaf
          // order (Domain first, then Range). Without forwarding it, a posted
          // task can only ever run with its Login literal defaults - which is
          // exactly why a fixture sequence could never be selected from the
          // outside. Array.isArray keeps a single arg from being read as a
          // count-like scalar.
          if (Array.isArray(args) && args.length) {
            params.args = args.map((x) => Number(x) >>> 0);
          }
          const r = await client.call('sandbox.task.post', params, { timeoutMs: 30000 });
          return { ok: r.ok, payload: r.payload, err: r.err };
        },

        /** 退出调试：sandbox.exit → 拆解引擎 + 注销全部注册语境项 */
        async exit({ id } = {}) {
          const client = svcFor(id);
          const r = await client.call('sandbox.exit', {}, { timeoutMs: 15000 });
          return { ok: r.ok, payload: r.payload, err: r.err };
        },

        /** 变量转储：sandbox.vars → 最近一次 run 捕获的语境项 KeySpace 数据 */
        async vars({ id } = {}) {
          const client = svcFor(id);
          const r = await client.call('sandbox.vars', {}, { timeoutMs: 10000 });
          return { ok: r.ok, payload: r.payload, err: r.err };
        },

        /** 沙盒内 inspect：status + flow + machine */
        async inspect({ id } = {}) {
          const client = svcFor(id);
          const out = { running: client.daemonRunning() };
          try { out.status = (await client.call('sandbox.status', {}, { timeoutMs: 5000 })).payload; } catch (e) { out.status = { error: e.message }; }
          try { out.flow = (await client.call('inspect.flow', {}, { timeoutMs: 8000 })).payload; } catch { }
          return out;
        },

        /** 沙盒 daemon 日志尾部 */
        async log({ id, tail } = {}) {
          const dir = sandDir(appDir, String(id));
          const lp = logPath(dir);
          const ep = errLogPath(dir);
          const n = Number(tail) || 8192;
          // 内核把自身 stderr 重定向到 daemon_err.log，daemon.log 通常为空；
          // 两份合并返回，调用方不必猜该看哪个。
          const a = readTail(lp, n);
          const b = readTail(ep, n);
          return { log: (a + b).slice(-n), path: fs.existsSync(ep) ? ep : lp,
            size: (a.length + b.length) };
        },
      },
    };
  },
};
