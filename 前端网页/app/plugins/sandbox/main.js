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
// 调试沙盒（script / dbg）只读知识库目录可安全使用 Windows 目录联接（Junction），
// 将 13000+ 小文件冷创建时间从 ~50s 降至 <0.7s；以下目录会写入草稿、入口表或挂接字典，始终保留独立物理副本：
const KRS_ALWAYS_COPY = new Set(['Data', 'Workshop_KRS', 'Service_Exchange']);
const KRS_ATTACH_MUTABLE = new Set(['Math_KRS', 'MathInit_KRS', 'Calc_KRS', 'Calc_Service_KRS']);
// 注意：Service_Base.exe 必须放在最后原子落盘——warmSandbox/startSandbox 以 exe 是否存在作为布局完整判据
const COPY_DIRS = [
  { src: ['x64', 'Debug'], dst: ['x64', 'Debug'], filter: (n, isDir) => isDir || n.endsWith('.dll') },
  { src: ['KRS'], dst: ['KRS'], filter: (n, isDir, rel) => (isDir && rel && !rel.includes('/') && !rel.includes('\\')) ? !KRS_EXCLUDE.has(n) : true },
];
const COPY_EXE = { src: ['x64', 'Release', 'Service_Base.exe'], dst: ['x64', 'Release', 'Service_Base.exe'] };

const layoutInflight = new Map();
const _junctionUnsupportedRoots = new Set();

function isJunctionOrSymlinkSync(p) {
  try { return fs.lstatSync(p).isSymbolicLink(); } catch { return false; }
}

async function tryJunctionDirAsync(srcDir, dstDir) {
  const fsp = fs.promises;
  const resolvedDst = path.resolve(dstDir);
  const volRoot = path.parse(resolvedDst).root.toLowerCase();
  try {
    const lst = await fsp.lstat(resolvedDst);
    if (lst.isSymbolicLink()) return true;
    return false;
  } catch { /* 目标尚不存在，尝试建立目录联接 */ }
  if (volRoot && _junctionUnsupportedRoots.has(volRoot)) return false;
  try {
    await fsp.mkdir(path.dirname(resolvedDst), { recursive: true });
    await fsp.symlink(path.resolve(srcDir), resolvedDst, 'junction');
    return true;
  } catch (err) {
    const code = err && err.code;
    if (volRoot && (code === 'EISDIR' || code === 'ENOSYS' || code === 'ENOTSUP' || code === 'EINVAL' || code === 'EPERM')) {
      _junctionUnsupportedRoots.add(volRoot);
    }
    return false;
  }
}

function slimMergedKrsFilter(n, isDir, rel) {
  if (isDir) return true;
  if (rel && (rel.includes('/') || rel.includes('\\'))) return true;
  const m = /^(\d+)\.txt$/i.exec(n);
  if (!m) return true;
  const si = Number(m[1]);
  return !Number.isFinite(si) || (si & 0xFFFF) < 16;
}

async function copyDirIncrementalAsync(srcRoot, dstRoot, filterFn) {
  const fsp = fs.promises;
  let dstExisted = true;
  try {
    const lst = await fsp.lstat(dstRoot);
    if (lst.isSymbolicLink()) return;
  } catch {
    dstExisted = false;
  }
  await fsp.mkdir(dstRoot, { recursive: true });
  const fileJobs = [];
  const walk = async (curSrc, curDst, relPrefix, curDstKnownNew) => {
    let entries = [];
    try { entries = await fsp.readdir(curSrc, { withFileTypes: true }); } catch { return; }
    const subWalks = [];
    for (const e of entries) {
      const rel = relPrefix ? `${relPrefix}/${e.name}` : e.name;
      const isDir = e.isDirectory();
      if (filterFn && !filterFn(e.name, isDir, rel)) continue;
      const sp = path.join(curSrc, e.name);
      const dp = path.join(curDst, e.name);
      if (isDir) {
        let subNew = curDstKnownNew;
        if (!subNew) {
          try {
            const subSt = await fsp.lstat(dp);
            if (subSt.isSymbolicLink()) continue;
          } catch { subNew = true; }
        }
        await fsp.mkdir(dp, { recursive: true });
        subWalks.push(walk(sp, dp, rel, subNew));
      } else if (e.isFile()) {
        fileJobs.push({ sp, dp, knownNew: curDstKnownNew });
      }
    }
    if (subWalks.length) await Promise.all(subWalks);
  };
  await walk(srcRoot, dstRoot, '', !dstExisted);

  let idx = 0;
  const CONCURRENCY = 32;
  const worker = async () => {
    let batch = 0;
    while (idx < fileJobs.length) {
      const { sp, dp, knownNew } = fileJobs[idx++];
      try {
        let same = false;
        if (!knownNew) {
          try {
            const [ss, ts] = await Promise.all([fsp.stat(sp), fsp.stat(dp)]);
            same = ts.size === ss.size;
          } catch { /* 目标不存在 -> 复制 */ }
        }
        if (!same) await fsp.copyFile(sp, dp);
      } catch { /* 单文件跳过 */ }
      if ((++batch % 64) === 0) await new Promise((r) => setImmediate(r));
    }
  };
  await Promise.all(Array.from({ length: Math.min(CONCURRENCY, fileJobs.length || 1) }, worker));
}

function copyLayoutAsync(repo, dst, opts = {}) {
  const key = path.normalize(dst);
  if (layoutInflight.has(key)) return layoutInflight.get(key);
  const readOnlyKrs = !!opts.readOnlyKrs;
  const mutableAttachLibs = !!opts.mutableAttachLibs;
  const fsp = fs.promises;
  const p = (async () => {
    await fsp.mkdir(dst, { recursive: true });

    // 1) x64/Debug 插件 DLL 目录：只读沙盒优先使用目录联接（毫秒级），非 NTFS 自动回退增量复制
    const srcDbg = path.join(repo, 'x64', 'Debug');
    const dstDbg = path.join(dst, 'x64', 'Debug');
    let hasDbg = false;
    try { hasDbg = (await fsp.stat(srcDbg)).isDirectory(); } catch { hasDbg = false; }
    if (hasDbg) {
      let linked = false;
      if (readOnlyKrs) linked = await tryJunctionDirAsync(srcDbg, dstDbg);
      if (!linked) {
        await copyDirIncrementalAsync(srcDbg, dstDbg, (n, isDir) => isDir || n.endsWith('.dll'));
      }
    }

    // 2) KRS 目录
    const srcKrs = path.join(repo, 'KRS');
    const dstKrs = path.join(dst, 'KRS');
    let hasKrs = false;
    try { hasKrs = (await fsp.stat(srcKrs)).isDirectory(); } catch { hasKrs = false; }
    if (hasKrs) {
      if (!readOnlyKrs) {
        await copyDirIncrementalAsync(srcKrs, dstKrs, COPY_DIRS[1].filter);
      } else {
        await fsp.mkdir(dstKrs, { recursive: true });
        let entries = [];
        try { entries = await fsp.readdir(srcKrs, { withFileTypes: true }); } catch { entries = []; }
        const tasks = [];
        for (const e of entries) {
          if (e.isDirectory()) {
            if (KRS_EXCLUDE.has(e.name) || e.name === 'Service_Exchange') continue;
            const sp = path.join(srcKrs, e.name);
            const dp = path.join(dstKrs, e.name);
            const mustCopy = KRS_ALWAYS_COPY.has(e.name) ||
              (mutableAttachLibs && KRS_ATTACH_MUTABLE.has(e.name));
            tasks.push((async () => {
              if (!mustCopy) {
                const ok = await tryJunctionDirAsync(sp, dp);
                if (ok) return;
                let hasMerged = false;
                try { hasMerged = (await fsp.stat(path.join(sp, 'merged.txt'))).size > 0; } catch { hasMerged = false; }
                if (hasMerged) {
                  await copyDirIncrementalAsync(sp, dp, slimMergedKrsFilter);
                  return;
                }
              }
              await copyDirIncrementalAsync(sp, dp);
            })());
          } else if (e.isFile()) {
            const sp = path.join(srcKrs, e.name);
            const dp = path.join(dstKrs, e.name);
            tasks.push(fsp.copyFile(sp, dp).catch(() => { }));
          }
        }
        await Promise.all(tasks);
      }
    }

    // 3) 沙盒独立交换目录保持空，移除 owner.txt 并确保 allow_post.txt 就位
    const dstExBase = path.join(dst, 'KRS', 'Service_Exchange');
    for (const sub of ['requests', 'responses']) {
      const ex = path.join(dstExBase, sub);
      await fsp.mkdir(ex, { recursive: true });
      let names = [];
      try { names = await fsp.readdir(ex); } catch { }
      for (const n of names) { try { await fsp.unlink(path.join(ex, n)); } catch { } }
    }
    try { await fsp.unlink(path.join(dstExBase, 'owner.txt')); } catch { }
    const allowSrc = path.join(repo, 'KRS', 'Service_Exchange', 'allow_post.txt');
    const allowDst = path.join(dstExBase, 'allow_post.txt');
    try {
      await fsp.stat(allowSrc);
      await fsp.copyFile(allowSrc, allowDst);
    } catch { }

    // 3b) 关联 Doc 目录联接（供沙盒内 MapOverview_Base.dll / SolutionOverview_Base.dll 读取 ..\..\Doc\MD 手册）
    const srcDoc = path.join(repo, 'Doc');
    const dstDoc = path.join(dst, 'Doc');
    try {
      if ((await fsp.stat(srcDoc)).isDirectory()) {
        await tryJunctionDirAsync(srcDoc, dstDoc);
      }
    } catch { }

    // 4) 复制随附 VC++ 运行库并最后原子写入 Service_Base.exe 作为布局完整标志
    const exeSrc = path.join(repo, ...COPY_EXE.src);
    const exeDst = path.join(dst, ...COPY_EXE.dst);
    try {
      await fsp.stat(exeSrc);
      const relSrcDir = path.dirname(exeSrc);
      const relDstDir = path.dirname(exeDst);
      await fsp.mkdir(relDstDir, { recursive: true });
      for (const vcDll of ['MSVCP140.dll', 'VCRUNTIME140.dll', 'VCRUNTIME140_1.dll']) {
        try {
          const vs = path.join(relSrcDir, vcDll);
          await fsp.stat(vs);
          await fsp.copyFile(vs, path.join(relDstDir, vcDll));
        } catch { }
      }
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

async function materializeJunctionsForMutationAsync(repo, dir) {
  const fsp = fs.promises;
  const dstKrs = path.join(dir, 'KRS');
  let entries = [];
  try { entries = await fsp.readdir(dstKrs, { withFileTypes: true }); } catch { return; }
  for (const e of entries) {
    const dp = path.join(dstKrs, e.name);
    let isLink = false;
    let isDir = e.isDirectory();
    try { isLink = (await fsp.lstat(dp)).isSymbolicLink(); } catch { isLink = false; }
    if (isLink) {
      try { await fsp.rm(dp, { recursive: true, force: true }); } catch { }
      isDir = true;
    }
    if (!isDir) continue;
    const sp = path.join(repo, 'KRS', e.name);
    await copyDirIncrementalAsync(sp, dp);
  }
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

function isPidAlive(pid) {
  if (!pid || !Number.isFinite(pid) || pid <= 0) return false;
  try { process.kill(pid, 0); return true; }
  catch (e) { return !!(e && e.code === 'EPERM'); }
}

function isExeImageReleased(exePath) {
  try {
    if (!fs.existsSync(exePath)) return true;
    const fd = fs.openSync(exePath, 'r+');
    fs.closeSync(fd);
    return true;
  } catch (e) {
    return !!(e && e.code === 'ENOENT');
  }
}

/** WMI 强杀并等待内核进程对象彻底销毁：
 *  注意 Windows + libuv 的关键陷阱：一旦对进程调过 process.kill(pid)（TerminateProcess），
 *  GetExitCodeProcess 立即变为非 STILL_ACTIVE，此时 process.kill(pid, 0) 会提前报 ESRCH（误判已死），
 *  但内核进程对象与文件句柄（daemon.log / Service_Base.exe）仍可能驻留直到 WMI Terminate 完成。
 *  因此凡未通过 service.shutdown 正常自退、而走强杀分支的 pid，必须以 Get-Process 复核并执行 WMI Terminate。 */
function forceTerminatePids(pids) {
  const valid = [...new Set((pids || []).map(Number).filter((p) => Number.isFinite(p) && p > 0))];
  if (!valid.length) return false;
  try {
    const idList = valid.join(',');
    const { execFileSync } = require('child_process');
    execFileSync('powershell', ['-NoProfile', '-Command',
      `$ids = @(${idList}); ` +
      'foreach ($id in $ids) { ' +
      '  $p = Get-CimInstance Win32_Process -Filter "ProcessId=$id" -ErrorAction SilentlyContinue; ' +
      '  if ($p) { Invoke-CimMethod -InputObject $p -MethodName Terminate -Arguments @{ Reason = 0 } -ErrorAction SilentlyContinue | Out-Null } ' +
      '}; ' +
      'for ($i = 0; $i -lt 40; $i++) { ' +
      '  if (-not (Get-Process -Id $ids -ErrorAction SilentlyContinue)) { break }; ' +
      '  Start-Sleep -Milliseconds 40 ' +
      '}'],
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
const _fileMd5Cache = new Map();
function fileMd5(p) {
  const st = fs.statSync(p);
  const hit = _fileMd5Cache.get(p);
  if (hit && hit.size === st.size && Math.abs(hit.mtimeMs - st.mtimeMs) < 1) return hit.hash;
  const crypto = require('crypto');
  const hash = crypto.createHash('md5').update(fs.readFileSync(p)).digest('hex');
  _fileMd5Cache.set(p, { size: st.size, mtimeMs: st.mtimeMs, hash });
  return hash;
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
function syncFlatScripts(src, dst) {
  let n = 0;
  if (!fs.existsSync(src)) return 0;
  // 若目标目录或其父级知识库目录是目录联接（直接指向仓库源），天然实时可见且严禁反向覆写
  if (isJunctionOrSymlinkSync(dst) || isJunctionOrSymlinkSync(path.dirname(dst))) return 0;
  try {
    fs.mkdirSync(dst, { recursive: true });
    for (const name of fs.readdirSync(src)) {
      if (!/\.(lan|pi)$/i.test(name)) continue;
      const s = path.join(src, name), d = path.join(dst, name);
      try {
        const ss = fs.statSync(s);
        if (!ss.isFile()) continue;
        if (fs.existsSync(d)) {
          const ds = fs.statSync(d);
          if (ds.size === ss.size && Math.abs(ds.mtimeMs - ss.mtimeMs) < 1) continue;
        }
        fs.copyFileSync(s, d);
        n++;
      } catch { /* 单文件失败不阻断启动 */ }
    }
  } catch { /* ignore */ }
  return n;
}

const _lastSolutionSyncAt = new Map();
const SOLUTION_SYNC_TTL_MS = 5000;

function syncSolutionSources(repo, dir, force = false) {
  const key = path.normalize(dir);
  const now = Date.now();
  if (!force && now - (_lastSolutionSyncAt.get(key) || 0) < SOLUTION_SYNC_TTL_MS) return 0;
  let n = 0;
  try {
    const dstKrs = path.join(dir, 'KRS');
    if (!fs.existsSync(dstKrs)) return 0;
    _lastSolutionSyncAt.set(key, now);
    n += syncFlatScripts(
      path.join(repo, 'KRS', 'Data', 'KRS_Solution'),
      path.join(dir, 'KRS', 'Data', 'KRS_Solution'));
    n += syncFlatScripts(
      path.join(repo, 'KRS', 'Data', 'KRS_Solution', 'cases'),
      path.join(dir, 'KRS', 'Data', 'KRS_Solution', 'cases'));
    n += syncFlatScripts(
      path.join(repo, 'KRS', 'ImGui_KRS', 'examples'),
      path.join(dir, 'KRS', 'ImGui_KRS', 'examples'));
    // 增量同步 KB_Registry 名录（不含 kb_sync_route.json 以保护沙盒路由）及新增知识库目录
    try {
      const srcCat = path.join(repo, 'KRS', 'Data', 'KB_Registry', 'kb_catalog.json');
      const dstCat = path.join(dir, 'KRS', 'Data', 'KB_Registry', 'kb_catalog.json');
      if (fs.existsSync(srcCat)) {
        const ss = fs.statSync(srcCat);
        const needCat = !fs.existsSync(dstCat) || fs.statSync(dstCat).size !== ss.size;
        if (needCat) {
          fs.mkdirSync(path.dirname(dstCat), { recursive: true });
          fs.copyFileSync(srcCat, dstCat);
          n++;
        }
      }
    } catch { /* ignore */ }
    const repoKrs = path.join(repo, 'KRS');
    if (fs.existsSync(repoKrs)) {
      for (const kbName of fs.readdirSync(repoKrs)) {
        if (KRS_EXCLUDE.has(kbName) || kbName === 'Data' || kbName === 'Service_Exchange') continue;
        const srcKb = path.join(repoKrs, kbName);
        const dstKb = path.join(dstKrs, kbName);
        let isDir = false;
        try { isDir = fs.statSync(srcKb).isDirectory(); } catch { isDir = false; }
        if (!isDir) continue;
        if (!fs.existsSync(dstKb)) {
          try {
            fs.symlinkSync(path.resolve(srcKb), path.resolve(dstKb), 'junction');
            n++;
            continue;
          } catch {
            try { fs.cpSync(srcKb, dstKb, { recursive: true }); n++; continue; } catch { }
          }
        }
        if (isJunctionOrSymlinkSync(dstKb)) continue;
        const bfSrc = path.join(srcKb, 'branch_filters.txt');
        if (fs.existsSync(bfSrc)) {
          try {
            const bfDst = path.join(dstKb, 'branch_filters.txt');
            const bfs = fs.statSync(bfSrc);
            if (!fs.existsSync(bfDst) || fs.statSync(bfDst).size !== bfs.size ||
                Math.abs(fs.statSync(bfDst).mtimeMs - bfs.mtimeMs) >= 1) {
              fs.copyFileSync(bfSrc, bfDst);
              n++;
            }
          } catch { /* ignore */ }
        }
        const solSrc = path.join(srcKb, 'solutions');
        if (fs.existsSync(solSrc)) {
          n += syncFlatScripts(solSrc, path.join(dstKb, 'solutions'));
        }
      }
    }
  } catch { /* ignore */ }
  return n;
}

const DEBUG_KB_LIST = [
  { dir: 'Calc_Debug_KRS', name: '计算调试知识库', simMap: 'CalcDebugSim', targetDirs: ['Calc_KRS', 'Calc_Service_KRS'] },
  { dir: 'Math_Debug_KRS', name: '数学调试知识库', simMap: 'MathDebugSim', targetDirs: ['Math_KRS', 'MathInit_KRS'] },
  { dir: 'LogicSyllogism_Debug_KRS', name: '三段论逻辑调试知识库', simMap: 'LogicDebugSim', targetDirs: ['Logic_Syllogism_KRS', 'Logic_Term_KRS', 'Logic_Categorical_KRS', 'Logic_Deduction_KRS'] },
  { dir: 'Paradigm_Debug_KRS', name: '管理范式调试知识库', simMap: 'ParadigmDebugSim', targetDirs: ['Paradigm_Core_KRS', 'Paradigm_Registry_KRS', 'Paradigm_Dispatch_KRS', 'Paradigm_Syllogism_KRS', 'Paradigm_Conclusion_KRS', 'Paradigm_SyllogismCase_KRS', 'Paradigm_SyllogismView_KRS', 'CaseFixture_KRS'] },
  { dir: 'SubAgent_Debug_KRS', name: '子智能体调试知识库', simMap: 'SubAgentDebugSim', targetDirs: ['SubAgent_KRS', 'ZeroPollingRun_KRS'] },
  { dir: 'ImGui_Debug_KRS', name: 'ImGui调试知识库', simMap: 'ImGuiDebugSim', targetDirs: ['ImGuiCore_KRS', 'ImGuiWidget_KRS', 'ImGuiTheme_KRS'] },
  { dir: 'UiFrame_Debug_KRS', name: '界面框架调试知识库', simMap: 'UiFrameDebugSim', targetDirs: ['UiFrame_KRS', 'UiRender_KRS', 'ImGuiCore_KRS'] },
  { dir: 'Monitor_Debug_KRS', name: '监控调试知识库', simMap: 'MonitorDebugSim', targetDirs: ['Monitor_KRS'] },
  { dir: 'Context_Debug_KRS', name: '语境调试知识库', simMap: 'ContextDebugSim', targetDirs: ['Context_KRS'] },
  { dir: 'Filter_Debug_KRS', name: '筛选调试知识库', simMap: 'FilterDebugSim', targetDirs: ['Filter_KRS'] },
  { dir: 'Assist_Debug_KRS', name: '辅助调试知识库', simMap: 'AssistDebugSim', targetDirs: ['Assist_KRS'] },
  { dir: 'Workshop_Debug_KRS', name: '工作坊调试知识库', simMap: 'WorkshopDebugSim', targetDirs: ['Workshop_KRS'] },
  { dir: 'Service_Debug_KRS', name: '服务调试知识库', simMap: 'ServiceDebugSim', targetDirs: ['Service_KRS'] },
  { dir: 'ZeroPolling_Debug_KRS', name: '零轮询调试知识库', simMap: 'ZeroPollingDebugSim', targetDirs: ['ZeroPollingRun_KRS', 'ZeroPolling_KRS'] },
  { dir: 'QuestionFlowMaintain_Debug_KRS', name: '流图维护调试知识库', simMap: 'QfmDebugSim', targetDirs: ['QuestionFlowMaintain_KRS'] },
  { dir: 'Constant_Debug_KRS', name: '常量调试知识库', simMap: 'ConstantDebugSim', targetDirs: ['Constant_KRS'] },
  { dir: 'CategoryService_Debug_KRS', name: '范畴服务调试知识库', simMap: 'CategoryDebugSim', targetDirs: ['CategoryService_KRS'] },
  { dir: 'KBEntry_Debug_KRS', name: '条目维护调试知识库', simMap: 'KBEntryDebugSim', targetDirs: ['KBEntry_KRS'] },
  { dir: 'KBLoadFlow_Debug_KRS', name: '加载流程调试知识库', simMap: 'KBLoadFlowDebugSim', targetDirs: ['KBLoadFlow_KRS'] },
  { dir: 'KBDepend_Debug_KRS', name: '依赖分析调试知识库', simMap: 'KBDependDebugSim', targetDirs: ['KBDepend_KRS'] },
  { dir: 'KBComm_Debug_KRS', name: '通信协议调试知识库', simMap: 'KBCommDebugSim', targetDirs: ['KBComm_KRS'] },
  { dir: 'KBSync_Debug_KRS', name: '本地化同步调试知识库', simMap: 'KBSyncDebugSim', targetDirs: ['KBSync_KRS'] },
  { dir: 'KBVersion_Debug_KRS', name: '版本控制调试知识库', simMap: 'KBVersionDebugSim', targetDirs: ['KBVersion_KRS'] },
  { dir: 'KBPublish_Debug_KRS', name: '知识库发布调试知识库', simMap: 'KBPublishDebugSim', targetDirs: ['KBPublish_KRS'] },
  { dir: 'KBUnloadFlow_Debug_KRS', name: '卸载流程调试知识库', simMap: 'KBUnloadFlowDebugSim', targetDirs: ['KBUnloadFlow_KRS'] },
  { dir: 'MapOverview_Debug_KRS', name: '映射概述调试知识库', simMap: 'MapOverviewDebugSim', targetDirs: ['MapOverview_KRS'] },
  { dir: 'SolutionOverview_Debug_KRS', name: '解决方案概述调试知识库', simMap: 'SolutionOverviewDebugSim', targetDirs: ['SolutionOverview_KRS'] },
  { dir: 'DebugSuite_Debug_KRS', name: '调试方案群调试知识库', simMap: 'DebugSuiteDebugSim', targetDirs: ['DebugSuite_KRS'] },
  { dir: 'DemoCase_Debug_KRS', name: '演示案例调试知识库', simMap: 'DemoCaseDebugSim', targetDirs: ['DemoCase_KRS'] },
];

const LAN_STATES = new Set(['Tractable', 'Pending', 'Untractable', 'TraUntractable', 'Wait']);

function parsePiVars(piText) {
  const out = {};
  const lines = String(piText || '').replace(/^\uFEFF/, '').split(/\r?\n/);
  for (const raw of lines) {
    const s = raw.trim();
    if (!s || s.startsWith('//') || s.startsWith('#')) continue;
    const parts = s.split(/\s+/);
    if (parts.length < 2) continue;
    const name = parts[0];
    const type = parts[1] || '';
    const literal = parts[2] || '';
    const scope = parts[3] || '';
    const mode = parts[4] || '';
    const isSystemHandle = name === 'EmptyElement' || name === 'Engine' ||
      type === 'EmptyElement' || type === 'SuperIndex';
    const isBool = /^bool$/i.test(type);
    let defaultVal = 0;
    if (isBool) defaultVal = /^(1|true)$/i.test(literal) ? 1 : 0;
    else if (/^\d+$/.test(literal)) defaultVal = Number(literal) >>> 0;
    out[name] = {
      name, type, literal, scope, mode,
      isSystemHandle,
      paramKind: isBool ? 'bool' : 'uint',
      defaultVal,
    };
  }
  return out;
}

function tokenizeLanGraph(blockText) {
  const s = String(blockText || '');
  const tokens = [];
  let i = 0;
  while (i < s.length) {
    const ch = s[i];
    if (/\s/.test(ch)) { i++; continue; }
    if (s[i] === '/' && s[i + 1] === '/') {
      while (i < s.length && s[i] !== '\n') i++;
      continue;
    }
    if (s[i] === ']' && s[i + 1] === '[') { tokens.push(']['); i += 2; continue; }
    if (ch === '[' || ch === ']') { tokens.push(ch); i++; continue; }
    if (ch === '(') {
      let depth = 0, j = i;
      while (j < s.length) {
        if (s[j] === '(') depth++;
        else if (s[j] === ')') {
          depth--;
          if (depth === 0) { j++; break; }
        }
        j++;
      }
      const inner = s.slice(i + 1, Math.max(i + 1, j - 1)).trim();
      tokens.push({ tuple: inner ? inner.split(/\s+/).filter(Boolean) : [] });
      i = j;
      continue;
    }
    let j = i;
    while (j < s.length && !/[\s()[\]{}]/.test(s[j])) j++;
    if (j > i) { tokens.push(s.slice(i, j)); i = j; }
    else i++;
  }
  const nodes = [];
  let k = 0;
  while (k < tokens.length) {
    const t = tokens[k];
    if (t === '[' || t === ']' || t === '][') { k++; continue; }
    if (typeof t === 'string' && k + 3 < tokens.length &&
        typeof tokens[k + 3] === 'string' && LAN_STATES.has(tokens[k + 3])) {
      const dTok = tokens[k + 1];
      const rTok = tokens[k + 2];
      const domain = (dTok && typeof dTok === 'object' && Array.isArray(dTok.tuple))
        ? dTok.tuple
        : (typeof dTok === 'string' ? [dTok] : []);
      const range = (rTok && typeof rTok === 'object' && Array.isArray(rTok.tuple))
        ? rTok.tuple
        : (typeof rTok === 'string' ? [rTok] : []);
      nodes.push({ label: t, domain, range, state: tokens[k + 3] });
      k += 4;
      continue;
    }
    k++;
  }
  return nodes;
}

function splitLanTopBlocks(lanText) {
  const s = String(lanText || '').replace(/^\uFEFF/, '');
  const blocks = [];
  let depth = 0, cur = '';
  for (let i = 0; i < s.length; i++) {
    const ch = s[i];
    if (ch === '{') {
      depth++;
      if (depth === 1) { cur = ''; continue; }
    } else if (ch === '}') {
      depth--;
      if (depth === 0) { blocks.push(cur); continue; }
    }
    if (depth > 0) cur += ch;
  }
  return [blocks[0] || '', blocks[1] || ''];
}

let _catalogCache = { key: '', at: 0, cat: null };
const CATALOG_TTL_MS = 5000;

function buildRepoSolutionCatalog(repo, appDir) {
  const cacheKey = `${repo}|${appDir}`;
  const now = Date.now();
  if (_catalogCache.cat && _catalogCache.key === cacheKey && (now - _catalogCache.at) < CATALOG_TTL_MS) {
    return _catalogCache.cat;
  }
  const solIndex = new Map();
  const solLower = new Map();
  const stubsByTask = {};
  const dbgKbByDir = new Map(DEBUG_KB_LIST.map((d) => [d.dir, d]));

  const addDir = (dirPath, ownerKind, ownerDir) => {
    if (!fs.existsSync(dirPath)) return;
    let names = [];
    try { names = fs.readdirSync(dirPath); } catch { return; }
    for (const fn of names) {
      if (!/\.lan$/i.test(fn)) continue;
      const stem = fn.slice(0, -4);
      if (stem === '_debug_draft') continue;
      const lanPath = path.join(dirPath, stem + '.lan');
      const piPath = path.join(dirPath, stem + '.pi');
      if (!solIndex.has(stem)) {
        const entry = {
          stem,
          lanPath,
          piPath: fs.existsSync(piPath) ? piPath : '',
          ownerKind,
          ownerDir,
        };
        solIndex.set(stem, entry);
        solLower.set(stem.toLowerCase(), entry);
      }
      if (ownerKind === 'debug' && /_DbgReplace$/i.test(stem)) {
        const taskKey = stem.slice(0, -'_DbgReplace'.length);
        const kb = dbgKbByDir.get(ownerDir);
        stubsByTask[taskKey] = {
          taskKey,
          stem,
          debugKbDir: ownerDir,
          debugKbName: (kb && kb.name) || ownerDir,
          simMap: (kb && kb.simMap) || '',
        };
      }
    }
  };

  addDir(path.join(repo, 'KRS', 'Data', 'KRS_Solution'), 'formal', 'KRS_Solution');
  addDir(path.join(repo, 'KRS', 'ImGui_KRS', 'examples'), 'example', 'ImGui_KRS');
  for (const kb of DEBUG_KB_LIST) {
    addDir(path.join(repo, 'KRS', kb.dir, 'solutions'), 'debug', kb.dir);
  }
  const repoKrsAll = path.join(repo, 'KRS');
  if (fs.existsSync(repoKrsAll)) {
    try {
      for (const kbDir of fs.readdirSync(repoKrsAll)) {
        if (!/_KRS$/i.test(kbDir) || /_Debug_KRS$/i.test(kbDir)) continue;
        const solSub = path.join(repoKrsAll, kbDir, 'solutions');
        if (!fs.existsSync(solSub)) continue;
        const kind = /_Demo_KRS$/i.test(kbDir) ? 'demo' : 'formal';
        addDir(solSub, kind, kbDir);
      }
    } catch { /* ignore */ }
  }
  addDir(path.join(repo, 'KRS', 'Data', 'KRS_Solution', 'cases'), 'case', 'KRS_Solution');

  let cases = [];
  const casePaths = [
    path.join(repo, 'tools', 'dbg_cases.all.json'),
    path.join(appDir, 'server', 'data', 'dbg_cases.all.json'),
  ];
  for (const cp of casePaths) {
    if (fs.existsSync(cp)) {
      try {
        const parsed = JSON.parse(fs.readFileSync(cp, 'utf8'));
        if (parsed && Array.isArray(parsed.cases)) { cases = parsed.cases; break; }
      } catch { /* fallback next */ }
    }
  }

  const built = { solIndex, solLower, stubsByTask, cases };
  _catalogCache = { key: cacheKey, at: now, cat: built };
  return built;
}

function collectMultiRefs(cat, rootLanTextOrStem, stubbedKeysSet, maxDepth = 6) {
  const out = [];
  const visited = new Set();
  const stubSet = stubbedKeysSet instanceof Set ? stubbedKeysSet : new Set(stubbedKeysSet || []);

  const stepFromLan = (lanTxt, selfStem, depth) => {
    if (depth > maxDepth || !lanTxt) return;
    const [, b1] = splitLanTopBlocks(lanTxt);
    const nodes1 = tokenizeLanGraph(b1);
    for (const n of nodes1) {
      const nm = n.label;
      if (!nm || nm === selfStem || stubSet.has(nm) || visited.has(nm)) continue;
      const hit = cat.solIndex.get(nm) || cat.solLower.get(nm.toLowerCase());
      if (!hit) continue;
      visited.add(nm);
      let childLan = '';
      try { childLan = fs.readFileSync(hit.lanPath, 'utf8'); } catch { }
      const [cb0] = splitLanTopBlocks(childLan);
      const cNodes0 = tokenizeLanGraph(cb0);
      // 图1 为空的源头抛问题脚本（如 RealCalc.lan）不是可应答子方案；
      // 若将其加入 refs 登记到 DbgRoutes，会覆盖内核预置的多分支候选路由（RealCalc → RealCalcToIntAdd..Mod）。
      if (cNodes0.length === 0) continue;
      out.push(hit.stem);
      stepFromLan(childLan, hit.stem, depth + 1);
    }
  };

  if (typeof rootLanTextOrStem === 'string' && rootLanTextOrStem.includes('{')) {
    stepFromLan(rootLanTextOrStem, '', 0);
  } else if (rootLanTextOrStem) {
    const st = String(rootLanTextOrStem);
    const hit = cat.solIndex.get(st) || cat.solLower.get(st.toLowerCase());
    if (hit) {
      visited.add(hit.stem);
      let rootLan = '';
      try { rootLan = fs.readFileSync(hit.lanPath, 'utf8'); } catch { }
      stepFromLan(rootLan, hit.stem, 0);
    }
  }
  return out;
}

function inspectSolutionData(cat, { stem, lan, pi } = {}) {
  let effStem = stem ? String(stem) : '';
  let lanTxt = lan != null ? String(lan) : '';
  let piTxt = pi != null ? String(pi) : '';
  let ownerKind = 'draft';
  let ownerDir = '';

  if (lan == null && effStem) {
    const hit = cat.solIndex.get(effStem) || cat.solLower.get(effStem.toLowerCase());
    if (hit) {
      effStem = hit.stem;
      ownerKind = hit.ownerKind;
      ownerDir = hit.ownerDir;
      try { lanTxt = fs.readFileSync(hit.lanPath, 'utf8'); } catch { }
      if (pi == null && hit.piPath) {
        try { piTxt = fs.readFileSync(hit.piPath, 'utf8'); } catch { }
      }
    }
  }
  if (!lanTxt.trim()) return null;

  const [b0, b1] = splitLanTopBlocks(lanTxt);
  const nodes0 = tokenizeLanGraph(b0);
  const nodes1 = tokenizeLanGraph(b1);
  const piVars = parsePiVars(piTxt);

  const isSource = nodes0.length === 0 && nodes1.length === 1 && nodes1[0].state === 'Pending';
  const sourceTarget = isSource ? nodes1[0].label : '';
  let headNode = nodes0[0] || (isSource ? nodes1[0] : null);
  let targetPiVars = piVars;
  let graph2Nodes = nodes1;
  let answerStem = effStem;

  // 若当前查看的是源头方案（图1 空、图2 抛目标 Pending），同时透视目标真方案的输入参数与后置启发性子任务
  if (isSource && sourceTarget) {
    const tgt = cat.solIndex.get(sourceTarget) || cat.solLower.get(sourceTarget.toLowerCase());
    if (tgt) {
      answerStem = tgt.stem;
      try {
        const tLan = fs.readFileSync(tgt.lanPath, 'utf8');
        const tPi = tgt.piPath ? fs.readFileSync(tgt.piPath, 'utf8') : '';
        const [tb0, tb1] = splitLanTopBlocks(tLan);
        const tn0 = tokenizeLanGraph(tb0);
        const tn1 = tokenizeLanGraph(tb1);
        if (tn0[0]) headNode = tn0[0];
        targetPiVars = parsePiVars(tPi);
        graph2Nodes = tn1;
      } catch { }
    }
  }

  const taskName = (headNode && headNode.label) || effStem || '_debug_draft';
  const seenIn = new Set();
  const inputParams = [];
  for (const vName of (headNode ? headNode.domain : [])) {
    if (!vName || seenIn.has(vName)) continue;
    seenIn.add(vName);
    const pv = targetPiVars[vName] || piVars[vName];
    if (vName === 'EmptyElement' || vName === 'Engine' || (pv && pv.isSystemHandle)) continue;
    inputParams.push({
      name: vName,
      paramKind: (pv && pv.paramKind) || 'uint',
      piType: (pv && pv.type) || 'UInt',
      defaultVal: pv ? pv.defaultVal : 0,
      mode: (pv && pv.mode) || 'Login',
    });
  }

  const outputVars = [];
  const seenOut = new Set();
  for (const vName of (headNode ? headNode.range : [])) {
    if (!vName || vName === 'EmptyElement' || seenOut.has(vName)) continue;
    seenOut.add(vName);
    const pv = targetPiVars[vName] || piVars[vName];
    outputVars.push({
      name: vName,
      piType: (pv && pv.type) || 'UInt',
      defaultVal: pv ? pv.defaultVal : 0,
    });
  }

  const seenChild = new Set();
  const heuristicChildren = [];
  for (const n of graph2Nodes) {
    if (n.state !== 'Untractable' && n.state !== 'Pending') continue;
    if (seenChild.has(n.label)) continue;
    seenChild.add(n.label);
    const st = cat.stubsByTask[n.label] || null;
    const real = cat.solIndex.get(n.label) || cat.solLower.get(n.label.toLowerCase());
    heuristicChildren.push({
      taskKey: n.label,
      state: n.state,
      domain: n.domain,
      range: n.range,
      isSelfLoop: n.label === taskName,
      hasStub: !!st,
      stubStem: st ? st.stem : (n.label + '_DbgReplace'),
      debugKbDir: st ? st.debugKbDir : '',
      debugKbName: st ? st.debugKbName : '',
      simMap: st ? st.simMap : '',
      hasRealSolution: !!real,
    });
  }

  const refs = collectMultiRefs(cat, (lan != null && !isSource) ? lanTxt : (answerStem || effStem), new Set());

  return {
    stem: effStem,
    answerStem: answerStem || effStem,
    ownerKind,
    ownerDir,
    taskName,
    isSource,
    sourceTarget,
    piVars: targetPiVars,
    inputParams,
    outputVars,
    heuristicChildren,
    refs,
  };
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
        if (n.includes('._del_')) return false;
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
        const synced = syncSolutionSources(repo, dir, true);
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
      // 先记下归属 pid 与已知 daemon pid 集合：daemon 初始化期尚未写 owner.txt 时，
      // ownerPid 为 0，必须同时把 spawn 记录在 client.daemonPids() 中的进程纳入强杀兜底。
      const ownerPid = readOwnerPid(dir);
      const targetPids = new Set();
      if (ownerPid > 0) targetPids.add(ownerPid);
      for (const p of client.daemonPids()) if (p > 0) targetPids.add(p);
      const anyAlive = () => {
        for (const p of targetPids) if (isPidAlive(p)) return true;
        for (const p of client.daemonPids()) {
          if (p > 0) targetPids.add(p);
          if (isPidAlive(p)) return true;
        }
        return false;
      };
      const exeFile = path.join(dir, 'x64', 'Release', 'Service_Base.exe');
      if (anyAlive()) {
        // 仅当 owner.txt 已就位（daemon 已进入请求循环）时才发 shutdown；
        // 尚在初始化期的 daemon 不会认领交换目录，直接走 stopDaemon 避免白等 3.6s 超时。
        if (ownerPid > 0) {
          for (let i = 0; i < 2 && (anyAlive() || !isExeImageReleased(exeFile)); i++) {
            try { await client.call('service.shutdown', {}, { timeoutMs: 1500, noSpawn: true }); } catch { }
            for (let w = 0; w < 12 && (anyAlive() || !isExeImageReleased(exeFile)); w++) {
              await new Promise(r => setTimeout(r, 25));
            }
          }
        }
      }
      // 若进程仍存活或 exe 映像句柄仍被内核锁定（含 kill(pid,0)=ESRCH 但 LdrShutdownProcess 尚未释放句柄的退出死锁态），
      // 统一执行 WMI Terminate 并等待 Get-Process 彻底消失。
      const needForce = [];
      for (const p of targetPids) if (p > 0) needForce.push(p);
      for (const p of client.daemonPids()) {
        if (p > 0) {
          targetPids.add(p);
          if (!needForce.includes(p)) needForce.push(p);
        }
      }
      let killed = [];
      if (anyAlive() || !isExeImageReleased(exeFile)) {
        killed = client.stopDaemon();
        for (const p of killed) if (p > 0 && !needForce.includes(p)) needForce.push(p);
        forceTerminatePids(needForce);
      }
      adapter.unregisterSandboxClient(String(id));
      if (warmState[String(id)]) {
        warmState[String(id)].engaged = false;
        warmState[String(id)].inspired = false;
        warmState[String(id)].pid = 0;
      }
      const meta = readMeta(dir) || { id };
      meta.status = 'stopped';
      writeMeta(dir, meta);
      ctx.emit('sandbox-state', { id, status: 'stopped' });
      return { ok: true, id, killed };
    }

    function layoutOptsForId(id) {
      const sid = String(id || '');
      const isDebugSb = (sid === 'script' || sid === 'dbg');
      return { readOnlyKrs: isDebugSb, mutableAttachLibs: sid === 'dbg' };
    }

    const _ensureInflight = new Map();
    const _warmInflight = new Map();
    const _lifecycleBusy = new Set();
    const _manuallyDestroyed = new Set();
    async function waitWarmIdle(sid) {
      const w = _warmInflight.get(sid);
      if (w) { try { await w; } catch { } }
      const dir = sandDir(appDir, sid);
      const li = layoutInflight.get(path.normalize(dir));
      if (li) { try { await li; } catch { } }
    }
    async function ensureSandboxRunning(id) {
      const sid = String(id);
      _manuallyDestroyed.delete(sid);
      const dir = sandDir(appDir, sid);
      const exe = path.join(dir, 'x64', 'Release', 'Service_Base.exe');
      if (fs.existsSync(exe) && fs.existsSync(metaPath(dir))) {
        const c = mkClient(dir);
        if (c.daemonRunning()) {
          adapter.registerSandboxClient(sid, c);
          return;
        }
      }
      if (_ensureInflight.has(sid)) return _ensureInflight.get(sid);
      const p = (async () => {
        const repo = repoRoot(appDir);
        if (!fs.existsSync(exe)) {
          await copyLayoutAsync(repo, dir, layoutOptsForId(sid));
        }
        if (!fs.existsSync(metaPath(dir))) {
          writeMeta(dir, { id: sid, createdAt: new Date().toISOString(), status: 'created' });
        }
        await startSandbox(sid);
      })().finally(() => { _ensureInflight.delete(sid); });
      _ensureInflight.set(sid, p);
      return p;
    }

    // 沙盒预热+保活：优先预热 script（单脚本调试，attach=0 秒级就绪），再预热 dbg（系统调试）。
    const warmTargets = ['script', 'dbg'];
    const warmState = {};
    /** 用户主动操作过 → 本 daemon 生命周期内 warm 不再重臂（重臂会清链）。 */
    function markUserEngaged(id) {
      const k = String(id);
      const st = warmState[k] || (warmState[k] = { inspired: false, pid: 0, nextTry: 0 });
      st.engaged = true;
      st.inspired = true;
    }
    const warmInspireOnce = (id, dir, client) => {
      const sid = String(id);
      if (_lifecycleBusy.has(sid) || _manuallyDestroyed.has(sid) || _ensureInflight.has(sid)) return;
      const st = warmState[sid] || (warmState[sid] = { inspired: false, pid: 0, nextTry: 0, engaged: false });
      if (st.engaged) return;
      const curPid = readOwnerPid(dir) || 0;
      if (curPid && curPid !== st.pid) { st.pid = curPid; st.inspired = false; st.nextTry = 0; }
      if (st.inspired || Date.now() < st.nextTry) return;
      st.inspired = true;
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
    };
    const warmSandbox = async (id) => {
      const sid = String(id);
      if (_lifecycleBusy.has(sid) || _manuallyDestroyed.has(sid) || _ensureInflight.has(sid) || _warmInflight.has(sid)) return;
      const job = (async () => {
        try {
          const dir = sandDir(appDir, sid);
          const exe = path.join(dir, 'x64', 'Release', 'Service_Base.exe');
          if (!fs.existsSync(exe)) {
            try { await copyLayoutAsync(repoRoot(appDir), dir, layoutOptsForId(sid)); } catch { }
          }
          if (_lifecycleBusy.has(sid) || _manuallyDestroyed.has(sid) || _ensureInflight.has(sid)) return;
          if (!fs.existsSync(metaPath(dir))) {
            writeMeta(dir, { id: sid, createdAt: new Date().toISOString(), status: 'created' });
          }
          if (!fs.existsSync(exe)) return;
          const client = mkClient(dir);
          if (!client.daemonRunning()) {
            const repo = repoRoot(appDir);
            syncKernelBinary(repo, dir);
            syncEntryRegistry(repo, dir);
            syncSolutionSources(repo, dir, true);
            const pid = spawnDaemon(dir);
            try {
              fs.appendFileSync(logPath(dir),
                `[warm] respawn ${sid} daemon pid=${pid} ${new Date().toISOString()}\n`);
            } catch { }
            // 守护进程刚拉起后立即后台轮询 ping 并串联 inspire.start，免再等下一个 10s 周期
            (async () => {
              const deadline = Date.now() + 45000;
              while (Date.now() < deadline) {
                if (_lifecycleBusy.has(sid) || _manuallyDestroyed.has(sid)) return;
                try {
                  await client.call('service.ping', {}, { timeoutMs: 1500, noSpawn: true });
                  warmInspireOnce(sid, dir, client);
                  return;
                } catch {
                  await new Promise(r => setTimeout(r, 200));
                }
              }
            })().catch(() => { });
            return;
          }
          warmInspireOnce(sid, dir, client);
        } catch { }
      })().finally(() => { _warmInflight.delete(sid); });
      _warmInflight.set(sid, job);
      return job;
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
    // Defer initial background sandbox prewarm (layout copy + 2 sandbox daemons) until after
    // main kernel & web verify-conn startup finishes; explicit sandbox actions call ensureSandboxRunning() immediately.
    setTimeout(() => { warmAll().catch(() => { }); }, 6500).unref();
    setInterval(() => { warmAll().catch(() => { }); }, 12000).unref();
    setTimeout(async () => {
      try {
        const root = sandboxesDir(appDir);
        const names = await fs.promises.readdir(root);
        for (const n of names) {
          if (n.includes('._del_')) {
            await fs.promises.rm(path.join(root, n), { recursive: true, force: true, maxRetries: 3, retryDelay: 60 }).catch(() => { });
          }
        }
      } catch { }
    }, 5000).unref();

    // 记录每个沙盒最近一次 loadTask 会话配置，使不带 lan/pi 的重置调用沿用同一任务键、参数与替换桩
    const lastLoadSession = new Map();

    return {
      commands: {
        /** 列出全部沙盒（含 running 状态） */
        async list() { return { sandboxes: listSandboxes() }; },

        /** 创建：复制布局到 app/data/sandbox/<id> */
        async create({ id } = {}) {
          const sid = String(id || ('sb' + Date.now() % 100000));
          _manuallyDestroyed.delete(sid);
          _lifecycleBusy.add(sid);
          try {
            const dir = sandDir(appDir, sid);
            if (fs.existsSync(metaPath(dir))) { const e = new Error('沙盒已存在：' + sid); e.code = 409; throw e; }
            const repo = repoRoot(appDir);
            if (!fs.existsSync(path.join(repo, 'x64', 'Release', 'Service_Base.exe'))) {
              throw new Error('找不到内核产物：' + path.join(repo, 'x64', 'Release'));
            }
            ctx.emit('sandbox-state', { id: sid, status: 'copying' });
            await copyLayoutAsync(repo, dir, layoutOptsForId(sid));
            writeMeta(dir, { id: sid, createdAt: new Date().toISOString(), status: 'created' });
            ctx.emit('sandbox-state', { id: sid, status: 'created' });
            return { ok: true, id: sid, dir };
          } finally {
            _lifecycleBusy.delete(sid);
          }
        },

        async start({ id } = {}) {
          const sid = String(id);
          _manuallyDestroyed.delete(sid);
          _lifecycleBusy.add(sid);
          try { bumpRefEpoch(sid); return await startSandbox(sid); }
          finally { _lifecycleBusy.delete(sid); }
        },
        async stop({ id } = {}) {
          const sid = String(id);
          _lifecycleBusy.add(sid);
          try { await waitWarmIdle(sid); bumpRefEpoch(sid); return await stopSandbox(sid); }
          finally { _lifecycleBusy.delete(sid); }
        },

        /** 重置：停止 → 重拷 KRS（不动 exe/dll）→ 启动 */
        async reset({ id } = {}) {
          const sid = String(id);
          _manuallyDestroyed.delete(sid);
          _lifecycleBusy.add(sid);
          try {
            await waitWarmIdle(sid);
            const dir = sandDir(appDir, sid);
            if (!fs.existsSync(dir)) { const e = new Error('沙盒不存在：' + id); e.code = 404; throw e; }
            bumpRefEpoch(sid);
            await stopSandbox(sid);
            const repo = repoRoot(appDir);
            const krs = path.join(dir, 'KRS');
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
            _lastSolutionSyncAt.delete(path.normalize(dir));
            await copyLayoutAsync(repo, dir, layoutOptsForId(sid));
            return await startSandbox(sid);
          } finally {
            _lifecycleBusy.delete(sid);
          }
        },

        /** 销毁：停止 + 原子改名隔离并清理目录（避免 Windows DELETE_PENDING 阻塞紧随其后的 create）+ 注销客户端 */
        async destroy({ id } = {}) {
          const sid = String(id);
          _manuallyDestroyed.add(sid);
          _lifecycleBusy.add(sid);
          try {
            await waitWarmIdle(sid);
            await stopSandbox(sid);
            const dir = sandDir(appDir, sid);
            _lastSolutionSyncAt.delete(path.normalize(dir));
            if (fs.existsSync(dir)) {
              const trashDir = dir + '._del_' + Date.now() + '_' + Math.floor(Math.random() * 10000);
              let targetToRm = dir;
              for (let r = 0; r < 10; r++) {
                try {
                  fs.renameSync(dir, trashDir);
                  targetToRm = trashDir;
                  break;
                } catch {
                  await new Promise((res) => setTimeout(res, 60));
                }
              }
              if (targetToRm !== dir) {
                // 改名已释放原路径，后台异步回收大目录即可，不阻塞紧接着的 create
                fs.promises.rm(targetToRm, { recursive: true, force: true, maxRetries: 5, retryDelay: 60 }).catch(() => { });
              } else {
                await fs.promises.rm(dir, { recursive: true, force: true, maxRetries: 3, retryDelay: 50 });
              }
            }
            ctx.emit('sandbox-state', { id: sid, status: 'destroyed' });
            return { ok: true, id: sid };
          } finally {
            _lifecycleBusy.delete(sid);
          }
        },

        /** 试提交：把工作区草稿以 ws.commit 递交沙盒 → 重启 → 启动验证 */
        async applyDraft({ id, context, ops, baseVersion } = {}) {
          const dir = sandDir(appDir, String(id));
          await materializeJunctionsForMutationAsync(repoRoot(appDir), dir);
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

        /** 调试载入（沙盒调试统一流水线）：草稿 .lan/.pi 写入沙盒 KRS_Solution →
         *  重臂 DbgInspireLoop → 预注册 stubs 子图替换桩与未打桩 refs →
         *  注册父方案并注入具名 args → 投递 Pending 父任务 → 返回扁平首帧快照。 */
        async loadTask({ id, lan, pi, name, stem, attach, args, stubs, refs, autoDefaults } = {}) {
          markUserEngaged(id);
          bumpRefEpoch(id);
          const sid = String(id || 'script');
          await ensureSandboxRunning(sid);
          const dir = sandDir(appDir, sid);
          const repo = repoRoot(appDir);
          syncSolutionSources(repo, dir);
          const cat = buildRepoSolutionCatalog(repo, appDir);
          const prev = lastLoadSession.get(sid) || {};

          let solName = name ? String(name) : '';
          let stemName = stem ? String(stem) : '';
          let insp = null;

          if (lan != null || pi != null) {
            const draftStem = stemName || '_debug_draft';
            const solDir = path.join(dir, 'KRS', 'Data', 'KRS_Solution');
            fs.mkdirSync(solDir, { recursive: true });
            fs.writeFileSync(path.join(solDir, draftStem + '.lan'), String(lan || ''), 'utf8');
            fs.writeFileSync(path.join(solDir, draftStem + '.pi'), String(pi || ''), 'utf8');

            insp = inspectSolutionData(cat, { stem: draftStem, lan, pi });
            if (insp) {
              if (insp.isSource && insp.sourceTarget && insp.answerStem && insp.answerStem !== draftStem) {
                // 源头草稿（图1 空）：路由必须绑定能消费该问题的真方案，不能绑定图1为空的源头本身
                solName = solName || insp.sourceTarget;
                stemName = stem ? String(stem) : insp.answerStem;
              } else {
                solName = solName || insp.taskName || draftStem;
                stemName = draftStem;
              }
            } else {
              solName = solName || draftStem;
              stemName = draftStem;
            }
          } else {
            solName = solName || prev.solName || '_debug_draft';
            stemName = stemName || prev.stemName || solName;
            insp = inspectSolutionData(cat, { stem: stemName });
          }

          const hasDraftPayload = (lan != null || pi != null);
          const sameSessionScript = !hasDraftPayload
            ? ((!name && !stem) || (solName === prev.solName && stemName === prev.stemName))
            : (prev.solName === solName && prev.lan === String(lan || '') && prev.pi === String(pi || ''));
          let effArgs = args !== undefined ? args : (sameSessionScript ? prev.args : undefined);
          let effStubs = stubs !== undefined ? stubs : (sameSessionScript ? prev.stubs : undefined);
          if (autoDefaults && insp) {
            const autoA = {};
            for (const p of (insp.inputParams || [])) {
              autoA[p.name] = p.paramKind === 'bool' ? !!p.defaultVal : (Number(p.defaultVal) >>> 0);
            }
            if (effArgs && typeof effArgs === 'object' && !Array.isArray(effArgs)) {
              Object.assign(autoA, effArgs);
            }
            effArgs = autoA;
            if (!effStubs || (typeof effStubs === 'object' && Object.keys(effStubs).length === 0)) {
              const autoS = {};
              for (const h of (insp.heuristicChildren || [])) {
                if (h.hasStub && !h.isSelfLoop && h.state === 'Untractable') {
                  autoS[h.taskKey] = h.stubStem;
                }
              }
              effStubs = autoS;
            }
          }
          const stubKeys = new Set(effStubs && typeof effStubs === 'object' ? Object.keys(effStubs) : []);
          const effRefs = Array.isArray(refs)
            ? refs
            : (lan != null
                ? collectMultiRefs(cat, String(lan), stubKeys)
                : ((sameSessionScript && prev.refs) || collectMultiRefs(cat, stemName, stubKeys)));

          lastLoadSession.set(sid, {
            solName,
            stemName,
            lan: hasDraftPayload ? String(lan || '') : prev.lan,
            pi: hasDraftPayload ? String(pi || '') : prev.pi,
            args: effArgs,
            stubs: effStubs,
            refs: effRefs,
          });

          const client = svcFor(sid);
          const AttachU = (attach === undefined || attach === null) ? 0 : Number(attach);
          const callParams = {
            name: solName,
            stem: stemName,
            attach: AttachU,
            count: 1,
          };
          if (effArgs && typeof effArgs === 'object' &&
              (Array.isArray(effArgs) ? effArgs.length > 0 : Object.keys(effArgs).length > 0)) {
            callParams.args = effArgs;
          }
          if (effStubs && typeof effStubs === 'object' && Object.keys(effStubs).length > 0) {
            callParams.stubs = effStubs;
          }
          if (Array.isArray(effRefs) && effRefs.length > 0) {
            callParams.refs = effRefs;
          }

          const merged = await client.call('sandbox.loadTask', callParams, { timeoutMs: 150000 });
          if (merged && merged.ok && merged.payload && Number(merged.payload.code) === 1) {
            // 兼容旧版内核嵌套 payload.step 与新版扁平快照载荷
            const mp = merged.payload;
            const flat = (mp.step && typeof mp.step === 'object' && !Array.isArray(mp.step))
              ? Object.assign({ code: 1, name: mp.name || solName }, mp.step)
              : Object.assign({ name: solName }, mp);
            return { ok: true, payload: flat, inspection: insp };
          }
          const mergedUnknown = !merged ||
            (!merged.ok && /unknown_op/i.test(String((merged && merged.err) || '')));
          if (!mergedUnknown) {
            return { ok: false, payload: merged && merged.payload, inspection: insp,
              err: (merged && merged.err) || 'load_task_failed' };
          }
          const inspR = await client.call('sandbox.inspire.start', { attach: AttachU }, { timeoutMs: 30000 });
          const icode = inspR && inspR.payload ? Number(inspR.payload.code) : 0;
          if (!inspR.ok || icode !== 1) {
            return { ok: false, payload: inspR && inspR.payload, inspection: insp, err: (inspR && inspR.err) || ('inspire_start_failed code=' + icode) };
          }
          const postR = await client.call('sandbox.task.post',
            Object.assign({ allowAny: true }, callParams), { timeoutMs: 30000 });
          const pcode = postR && postR.payload ? Number(postR.payload.code) : 0;
          if (!postR.ok || pcode !== 1) {
            return { ok: false, payload: postR && postR.payload, inspection: insp, err: (postR && postR.err) || ('task_post_failed code=' + pcode) };
          }
          const snap = await client.call('sandbox.step', {}, { timeoutMs: 75000 });
          const payload = Object.assign({ code: 1, name: solName },
            snap && snap.payload ? snap.payload : {});
          return { ok: !!(snap && snap.ok), payload, inspection: insp, err: snap && snap.err };
        },

        /** 步进：sandbox.step → 驻留引擎泵一轮四相位 + 变量活值转储 + simTrace */
        async step({ id } = {}) {
          const client = svcFor(id);
          markUserEngaged(id);
          await drainOneRef(id);
          const r = await client.call('sandbox.step', {}, { timeoutMs: 75000 });
          return { ok: r.ok, payload: r.payload, err: r.err };
        },

        /** 系统调试：启动专用启发循环（DbgInspireLoop + DbgRoutes，支持 attach=0 按需路由） */
        async inspireStart({ id, attach } = {}) {
          const client = svcFor(id);
          markUserEngaged(id);
          bumpRefEpoch(id);
          const params = {};
          if (attach !== undefined && attach !== null) params.attach = Number(attach);
          const r = await client.call('sandbox.inspire.start', params, { timeoutMs: 90000 });
          return { ok: r.ok, payload: r.payload, err: r.err };
        },

        /** 系统调试：注册任务键 → 解法 SLM（archive SI 或脚本 stem 二选一） */
        async taskRegister({ id, name, archive, stem } = {}) {
          const client = svcFor(id);
          const params = { name: String(name || '') };
          if (archive != null && archive !== '') params.archive = Number(archive);
          if (stem != null && stem !== '') params.stem = String(stem);
          const r = await client.call('sandbox.task.register', params, { timeoutMs: 30000 });
          if (r && r.ok && Number((r.payload || {}).code) === 1) {
            const cat = buildRepoSolutionCatalog(repoRoot(appDir), appDir);
            enqueueRefs(id, collectMultiRefs(cat, params.stem || params.name, new Set()));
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

        /** 系统调试：向启发循环投递 Pending 父任务（支持具名 args、stubs 子图替换布桩、refs 与 allowAny） */
        async taskPost({ id, name, count, dup, stem, args, stubs, refs, allowAny } = {}) {
          const client = svcFor(id);
          markUserEngaged(id);
          const sid = String(id);
          const dir = sandDir(appDir, sid);
          const repo = repoRoot(appDir);
          syncSolutionSources(repo, dir);
          const cat = buildRepoSolutionCatalog(repo, appDir);

          let key = String(name || '');
          let template = String(stem || key);
          // 若传入的是源头方案名（图1 空），自动解析为目标问题键与目标方案模板
          const insp = inspectSolutionData(cat, { stem: template });
          if (insp && insp.isSource && insp.sourceTarget && insp.answerStem) {
            if (!stem || template === key) template = insp.answerStem;
            if (key === insp.stem) key = insp.sourceTarget;
          }

          const stubKeys = new Set(stubs && typeof stubs === 'object' ? Object.keys(stubs) : []);
          const effRefs = Array.isArray(refs) ? refs : collectMultiRefs(cat, template, stubKeys);

          const params = {
            name: key,
            stem: template,
            allowAny: allowAny === undefined ? true : !!allowAny,
          };
          if (count != null && count !== '') params.count = Number(count);
          if (dup != null && dup !== '') params.dup = Number(dup);
          if (Array.isArray(args) && args.length) {
            params.args = args.map((x) => Number(x) >>> 0);
          } else if (args && typeof args === 'object' && Object.keys(args).length) {
            const cleanArgs = {};
            for (const [ak, av] of Object.entries(args)) {
              if (!ak || av === '' || av == null) continue;
              if (typeof av === 'boolean') cleanArgs[ak] = av;
              else cleanArgs[ak] = Number(av) >>> 0;
            }
            if (Object.keys(cleanArgs).length) params.args = cleanArgs;
          }
          if (stubs && typeof stubs === 'object' && Object.keys(stubs).length) {
            params.stubs = stubs;
          }
          if (Array.isArray(effRefs) && effRefs.length) {
            params.refs = effRefs;
          }
          const r = await client.call('sandbox.task.post', params, { timeoutMs: 45000 });
          return { ok: r.ok, payload: r.payload, err: r.err };
        },

        /** 案例闭环断言：调用内核 sandbox.dbg.case 执行「布防→布桩→登记→绑参→投递→泵进→断言」一体闭环（支持 captureFrames 逐轮流图快照与未打桩 refs 路由） */
        async dbgCase({ id, lan, pi, name, stem, rounds, attach, stopOnExpect, captureFrames, args, expect, stubs, expectStubs, refs } = {}) {
          const sid = String(id || 'dbg');
          markUserEngaged(sid);
          bumpRefEpoch(sid);
          await ensureSandboxRunning(sid);
          const dir = sandDir(appDir, sid);
          const repo = repoRoot(appDir);
          syncSolutionSources(repo, dir);
          const cat = buildRepoSolutionCatalog(repo, appDir);

          let effStem = stem ? String(stem) : '';
          let effName = name ? String(name) : '';

          if (lan != null || pi != null) {
            const draftStem = effStem || '_debug_draft';
            const solDir = path.join(dir, 'KRS', 'Data', 'KRS_Solution');
            fs.mkdirSync(solDir, { recursive: true });
            fs.writeFileSync(path.join(solDir, draftStem + '.lan'), String(lan || ''), 'utf8');
            fs.writeFileSync(path.join(solDir, draftStem + '.pi'), String(pi || ''), 'utf8');
            const insp = inspectSolutionData(cat, { stem: draftStem, lan, pi });
            if (insp && insp.isSource && insp.sourceTarget && insp.answerStem && insp.answerStem !== draftStem) {
              effName = effName || insp.sourceTarget;
              effStem = stem ? String(stem) : insp.answerStem;
            } else {
              effName = effName || (insp && insp.taskName) || draftStem;
              effStem = draftStem;
            }
          } else {
            const insp = inspectSolutionData(cat, { stem: effStem || effName });
            if (insp && insp.isSource && insp.sourceTarget && insp.answerStem) {
              effName = effName || insp.sourceTarget;
              effStem = effStem || insp.answerStem;
            } else {
              effStem = effStem || effName;
              effName = effName || effStem;
            }
          }

          const stubKeys = new Set(stubs && typeof stubs === 'object' ? Object.keys(stubs) : []);
          const effRefs = Array.isArray(refs) ? refs : collectMultiRefs(cat, effStem, stubKeys);

          const params = {
            name: effName,
            stem: effStem,
            rounds: Number(rounds) > 0 ? Number(rounds) : 32,
            attach: (attach === undefined || attach === null) ? 0 : Number(attach),
            stopOnExpect: stopOnExpect === undefined ? 1 : Number(stopOnExpect),
            captureFrames: captureFrames ? 1 : 0,
          };
          if (args && typeof args === 'object' && Object.keys(args).length) {
            const cleanArgs = {};
            for (const [ak, av] of Object.entries(args)) {
              if (!ak || av === '' || av == null) continue;
              cleanArgs[ak] = typeof av === 'boolean' ? av : (Number(av) >>> 0);
            }
            if (Object.keys(cleanArgs).length) params.args = cleanArgs;
          }
          if (expect && typeof expect === 'object' && Object.keys(expect).length) {
            const cleanExp = {};
            for (const [ek, ev] of Object.entries(expect)) {
              if (!ek || ev === '' || ev == null) continue;
              cleanExp[ek] = typeof ev === 'boolean' ? (ev ? 1 : 0) : (Number(ev) >>> 0);
            }
            if (Object.keys(cleanExp).length) params.expect = cleanExp;
          }
          if (stubs && typeof stubs === 'object' && Object.keys(stubs).length) {
            params.stubs = stubs;
          }
          if (Array.isArray(expectStubs) && expectStubs.length) {
            params.expectStubs = expectStubs.map(String);
          }
          if (Array.isArray(effRefs) && effRefs.length) {
            params.refs = effRefs;
          }

          const client = svcFor(sid);
          const r = await client.call('sandbox.dbg.case', params, { timeoutMs: 180000 });
          if (r && r.payload && typeof r.payload === 'object') {
            const p = r.payload;
            const qfEmpty = !p.qflow || ((!Array.isArray(p.qflow.chains) || !p.qflow.chains.length) &&
              (!Array.isArray(p.qflow.nodes) || !p.qflow.nodes.length));
            if (qfEmpty && Array.isArray(p.frames) && p.frames.length) {
              const lastF = p.frames[p.frames.length - 1];
              if (lastF && lastF.qflow) p.qflow = lastF.qflow;
            }
          }
          return { ok: r.ok, payload: r.payload, err: r.err };
        },

        /** 调试目录与脚本静态分析：返回 16 个专属调试库、61 条拆分检验案例、全部替换桩与当前方案/草稿的参数及启发性子任务 */
        async debugCatalog({ stem, lan, pi, inspectOnly } = {}) {
          const repo = repoRoot(appDir);
          const cat = buildRepoSolutionCatalog(repo, appDir);
          const inspection = (lan != null || stem)
            ? inspectSolutionData(cat, { stem, lan, pi })
            : null;
          if (inspectOnly) {
            return { ok: true, inspection };
          }
          const caseCountByKb = {};
          for (const c of cat.cases) {
            const ow = c.owner || '';
            caseCountByKb[ow] = (caseCountByKb[ow] || 0) + 1;
          }
          const stubCountByKb = {};
          for (const s of Object.values(cat.stubsByTask)) {
            stubCountByKb[s.debugKbDir] = (stubCountByKb[s.debugKbDir] || 0) + 1;
          }
          const debugLibs = DEBUG_KB_LIST.map((d) => ({
            dir: d.dir,
            name: d.name,
            simMap: d.simMap,
            targetDirs: d.targetDirs,
            caseCount: caseCountByKb[d.dir] || 0,
            stubCount: stubCountByKb[d.dir] || 0,
          }));
          const solutions = Array.from(cat.solIndex.values())
            .map((e) => ({
              stem: e.stem,
              ownerKind: e.ownerKind,
              ownerDir: e.ownerDir,
            }))
            .sort((a, b) => a.stem.localeCompare(b.stem, 'en'));
          let debugSuites = null;
          try {
            const dsPath = path.join(appDir, 'data', 'debug-suites.json');
            if (fs.existsSync(dsPath)) {
              debugSuites = JSON.parse(fs.readFileSync(dsPath, 'utf8'));
            }
          } catch { debugSuites = null; }
          let demoCases = null;
          try {
            const dcPath = path.join(appDir, 'data', 'demo-cases.json');
            if (fs.existsSync(dcPath)) {
              demoCases = JSON.parse(fs.readFileSync(dcPath, 'utf8'));
            }
          } catch { demoCases = null; }
          return {
            ok: true,
            debugLibs,
            debugSuites,
            demoCases,
            cases: cat.cases,
            stubsByTask: cat.stubsByTask,
            solutions,
            inspection,
          };
        },

        /** 退出调试：sandbox.exit → 拆解引擎 + 注销全部注册语境项 */
        async exit({ id } = {}) {
          markUserEngaged(id);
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
