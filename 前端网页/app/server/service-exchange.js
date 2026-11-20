/**
 * Q_A 内核服务交换桥（前端侧）
 * 协议权威定义见仓库 skill：.devin/skills/kernel-service-protocol/SKILL.md
 * 内核侧实现：Service_Base/h.cpp/Service.cpp
 *
 * 用法：
 *   const svc = require('./service-exchange');
 *   const r = await svc.call('service.ping', {});          // → { ok, payload, err, seq }
 *   svc.configure({ dir: 'K:/.../Service_Exchange' });     // 覆盖默认目录
 *
 * 环境变量：
 *   SERVICE_EXCHANGE_DIR  交换目录（默认 <repo>/KRS/Service_Exchange）
 *   SERVICE_TIMEOUT_MS    等待响应超时（默认 5000）
 */

const fs = require('fs');
const path = require('path');

const REPO_ROOT = path.resolve(__dirname, '..', '..', '..');
// 交换目录解析：仓库布局（app/server→repo）与交付包布局（webapp/app/server→包根）
// 逐级向上找第一个含 KRS/Service_Exchange 的目录，避免 dist 包内误建 webapp/KRS。
const _dirCandidates = [
  path.join(REPO_ROOT, 'KRS', 'Service_Exchange'),                                    // 仓库：Q_A/KRS/...
  path.resolve(__dirname, '..', '..', '..', '..', 'KRS', 'Service_Exchange'),         // 包：dist/PKG/KRS/...
  path.resolve(__dirname, '..', '..', 'KRS', 'Service_Exchange'),                     // 兜底：app/KRS/...
];
const DEFAULT_DIR = _dirCandidates.find((d) => fs.existsSync(d)) || _dirCandidates[0];

const MAGIC_REQ = 0x51535251; // "QSRQ"
const MAGIC_RSP = 0x51535250; // "QSRP"
const VERSION = 1;

// TLV Tag
const T_EMPTY = 0, T_BOOL = 1, T_UINT = 2, T_STREAM = 3, T_ORDER = 4;

/* ---------- TLV 编码 ---------- */

function pack(tag, content) { return { tag, content }; }

function streamOf(str) { return pack(T_STREAM, Buffer.from(str + '\0', 'utf8')); }
function uintOf(n) { return pack(T_UINT, n >>> 0); }
function boolOf(b) { return pack(T_BOOL, !!b); }
function orderOf(children) { return pack(T_ORDER, children); }
function emptyOf() { return pack(T_EMPTY, null); }

/** 任意 JS 值 → 类型包（用于 params 值） */
function toPkg(v) {
  if (v === null || v === undefined) return emptyOf();
  if (typeof v === 'boolean') return boolOf(v);
  if (typeof v === 'number') return Number.isInteger(v) ? uintOf(v) : streamOf(String(v));
  if (typeof v === 'string') return streamOf(v);
  if (Buffer.isBuffer(v)) return pack(T_STREAM, v);
  if (Array.isArray(v)) return orderOf(v.map(toPkg));
  if (typeof v === 'object') {
    // 对象 → 序偶包序 {TagOrder[ {TagOrder[名包,值包]}×N ]}
    return orderOf(Object.keys(v).map(k => orderOf([streamOf(k), toPkg(v[k])])));
  }
  return streamOf(String(v));
}

function encodePkg(pkg, out) {
  out.push(Buffer.from([pkg.tag]));
  switch (pkg.tag) {
    case T_EMPTY: break;
    case T_BOOL: out.push(Buffer.from([pkg.content ? 1 : 0])); break;
    case T_UINT: {
      const b = Buffer.alloc(4); b.writeUInt32LE(pkg.content); out.push(b); break;
    }
    case T_STREAM: {
      const b = Buffer.isBuffer(pkg.content) ? pkg.content : Buffer.from(String(pkg.content) + '\0', 'utf8');
      const len = Buffer.alloc(4); len.writeUInt32LE(b.length);
      out.push(len, b); break;
    }
    case T_ORDER: {
      const len = Buffer.alloc(4); len.writeUInt32LE(pkg.content.length);
      out.push(len);
      for (const c of pkg.content) encodePkg(c, out);
      break;
    }
    default: throw new Error('unknown TLV tag ' + pkg.tag);
  }
}

function encodeRequest(seq, op, params) {
  const root = orderOf([
    uintOf(seq),
    streamOf(op),
    orderOf(Object.keys(params || {}).map(k => orderOf([streamOf(k), toPkg(params[k])]))),
  ]);
  const parts = [Buffer.alloc(8)];
  parts[0].writeUInt32LE(MAGIC_REQ, 0);
  parts[0].writeUInt32LE(VERSION, 4);
  encodePkg(root, parts);
  return Buffer.concat(parts);
}

/* ---------- TLV 解码 ---------- */

function decodePkg(buf, pos) {
  if (pos >= buf.length) throw new Error('TLV truncated');
  const tag = buf[pos++];
  switch (tag) {
    case T_EMPTY: return [{ tag, content: null }, pos];
    case T_BOOL: return [{ tag, content: buf[pos] !== 0 }, pos + 1];
    case T_UINT: return [{ tag, content: buf.readUInt32LE(pos) }, pos + 4];
    case T_STREAM: {
      const len = buf.readUInt32LE(pos); pos += 4;
      return [{ tag, content: buf.subarray(pos, pos + len) }, pos + len];
    }
    case T_ORDER: {
      const n = buf.readUInt32LE(pos); pos += 4;
      const children = [];
      for (let i = 0; i < n; i++) { const r = decodePkg(buf, pos); children.push(r[0]); pos = r[1]; }
      return [{ tag, content: children }, pos];
    }
    default: throw new Error('TLV bad tag ' + tag);
  }
}

function decodeResponse(buf, raw) {
  if (buf.length < 8) throw new Error('response too short');
  if (buf.readUInt32LE(0) !== MAGIC_RSP) throw new Error('bad response magic');
  if (buf.readUInt32LE(4) !== VERSION) throw new Error('bad response version');
  const [root] = decodePkg(buf, 8);
  if (root.tag !== T_ORDER || root.content.length < 4) throw new Error('response shape');
  const [seqP, okP, payP, errP] = root.content;
  const strip = s => Buffer.isBuffer(s) ? s.toString('utf8').replace(/\0+$/, '') : s;
  return {
    seq: seqP.content,
    ok: okP.tag === T_BOOL ? okP.content : true,
    // raw=true：T_STREAM 保留 Buffer（二进制质料零损失），由调用方自行还原
    payload: raw ? toJsRaw(payP) : toJs(payP),
    err: strip(errP.content) || '',
  };
}

/** 序偶判定：Order[2]{名流, 值包} */
function isPair(pkg) {
  return pkg.tag === T_ORDER && pkg.content.length === 2 && pkg.content[0].tag === T_STREAM;
}

/** toJs 的 raw 变体：T_STREAM 保留 Buffer 原值（kbase.object 等含二进制质料的 op 用）。
 *  序偶键仍为 utf8 字符串。 */
function toJsRaw(pkg) {
  switch (pkg.tag) {
    case T_EMPTY: return null;
    case T_BOOL: return pkg.content;
    case T_UINT: return pkg.content;
    case T_STREAM: return pkg.content;
    case T_ORDER: {
      const ch = pkg.content;
      if (ch.length > 0 && ch.every(isPair)) {
        const o = {};
        for (const p of ch) o[p.content[0].content.toString('utf8').replace(/\0+$/, '')] = toJsRaw(p.content[1]);
        return o;
      }
      return ch.map(toJsRaw);
    }
    default: return null;
  }
}

/** kbase.object raw 载荷 → 线上 JSON 契约：{si,name,size,pairs:[{q,m:{t,v}}]}
 *  name/t 为 utf8 文本；bytes 质料 v 转 base64（前端 slotText 走 atob 还原原始字节，
 *  再按 UTF-8/GBK 自判显示——旧路径 toJs 把二进制直接 utf8-mangle，前端全量显示
 *  「质料信息非标准格式」/乱码的根因）。 */
function kbaseObjectToWire(p) {
  if (!p || typeof p !== 'object') return p;
  const s = (x) => Buffer.isBuffer(x) ? x.toString('utf8').replace(/\0+$/, '') : x;
  p.name = s(p.name);
  const pairs = Array.isArray(p.pairs) ? p.pairs : [];
  for (const pr of pairs) {
    if (!pr || typeof pr !== 'object' || !pr.m || typeof pr.m !== 'object') continue;
    pr.m.t = s(pr.m.t);
    if (Buffer.isBuffer(pr.m.v)) {
      pr.m.v = pr.m.t === 'bytes'
        ? pr.m.v.toString('base64')
        : pr.m.v.toString('utf8').replace(/\0+$/, '');
    }
  }
  return p;
}

/** 类型包 → JS 值：全部子项为序偶的序还原为对象（协议的对象编码约定），其余序还原为数组 */
function toJs(pkg) {
  switch (pkg.tag) {
    case T_EMPTY: return null;
    case T_BOOL: return pkg.content;
    case T_UINT: return pkg.content;
    case T_STREAM: return pkg.content.toString('utf8').replace(/\0+$/, '');
    case T_ORDER: {
      const ch = pkg.content;
      if (ch.length > 0 && ch.every(isPair)) {
        const o = {};
        for (const p of ch) o[p.content[0].content.toString('utf8').replace(/\0+$/, '')] = toJs(p.content[1]);
        return o;
      }
      return ch.map(toJs);
    }
    default: return null;
  }
}

/* ---------- 文件交换：客户端工厂 ----------
 * 每个客户端绑定一个交换目录与一个 daemon 可执行文件：
 *   main    —— 仓库/包布局下的主 daemon（<root>/KRS/Service_Exchange ↔ <root>/x64/Release/Service_Base.exe）
 *   沙盒    —— 进程级副本（app/data/sandbox/<id>/ 同构布局），由 sandbox 插件 createClient 创建
 * daemon 按 exe 绝对路径区分，多实例可并存、互不认领对方交换目录。 */

/** 列出在跑的 Service_Base.exe：[{pid, path, startMs}]。
 *
 * 性能约束（不是优化项，是可用性红线）：进程枚举要起 powershell，**同步**调用
 * 会阻塞整个事件循环。实测空闲 1.4-1.7s，stop-all 刚杀掉一批进程、磁盘繁忙时
 * 可达 20s；这段时间内 HTTP 一律无响应，后端自带的 /api/v1/health 也答不出，
 * 前端 2s 探活必然超时 → 页面判 OFFLINE（症状是"前端连不上后端"，实际后端
 * 正常，只是没机会回话）。
 *
 * 因此分两条路：
 *   - 异步刷新（主路）：execFile 后台枚举，结果写缓存，模块加载后立即刷一次，
 *     之后每 DAEMON_LIST_REFRESH_MS 一次。零阻塞。
 *   - 同步兜底（冷启动首次/缓存空）：execFileSync + 3s 超时。宁可"不知道"，
 *     也不能无限期堵住事件循环。超时置 _enumDegraded，让存活判定取保守值。 */
let _daemonListCache = { at: 0, list: [] };
const DAEMON_LIST_TTL_MS = 800;
const DAEMON_LIST_REFRESH_MS = 8000;
const DAEMON_ENUM_TIMEOUT_MS = 3000;
/* 枚举超时/失败：存活判定必须取"在跑"这一侧。误判"没在跑"会让 ensureDaemon
 * 重复拉起，双 daemon 竞争同一交换目录（请求被随机认领、串包）——比漏判严重得多。 */
let _enumDegraded = false;
let _enumDegradedAt = 0;
function invalidateDaemonList() { _daemonListCache.at = 0; }

/** 枚举在跑的 Service_Base（同步，带超时）。返回 null 表示"没拿到答案"。 */
function _enumerateDaemonsSync() {
  try {
    // execFileSync 直接调 powershell（不经 cmd.exe，避免 $()/引号被 cmd 改写）。
    // OutputEncoding 切 UTF-8：进程路径含非 ASCII（前端网页）时按系统 GBK 输出
    // 会让 node utf8 解码乱码，路径比较失配 → daemonPids 漏报、stopDaemon 失效。
    // 第三列带进程启动时间（.NET ticks）：外部拉起的 daemon（start-kernel.cmd
    // 窗口）也纳入 60s 启动宽限——否则内核初始化期请求超时，hungStrikes
    // 会误杀正在装载字典的健康 daemon 并重置初始化时钟。
    const out = require('child_process').execFileSync('powershell', ['-NoProfile', '-Command',
      "[Console]::OutputEncoding=[Text.Encoding]::UTF8; " +
      "Get-Process -Name Service_Base -ErrorAction SilentlyContinue | " +
      "ForEach-Object { '{0}|{1}|{2}' -f $_.Id, $_.Path, $_.StartTime.Ticks }"],
    { encoding: 'utf8', windowsHide: true, timeout: DAEMON_ENUM_TIMEOUT_MS, killSignal: 'SIGKILL' });
    const list = out.split(/\r?\n/).map((l) => l.trim()).filter(Boolean).map((l) => {
      const parts = l.split('|');
      // ticks(ms since 0001) → unix ms
      const ticks = Number(parts[2] || 0);
      return {
        pid: Number(parts[0]), path: parts[1] || '',
        startMs: ticks ? Math.round((ticks - 621355968000000000) / 10000) : 0,
      };
    });
    _enumDegraded = false;
    _daemonListCache = { at: Date.now(), list };
    return list;
  } catch {
    _enumDegraded = true;
    _enumDegradedAt = Date.now();
    return null;
  }
}

let _enumInFlight = false;
/** 异步刷新（主路）：不阻塞事件循环，完成后写缓存。 */
function refreshDaemonList() {
  if (_enumInFlight) return;
  _enumInFlight = true;
  const done = (err, stdout) => {
    _enumInFlight = false;
    if (err) {
      // 超时同样视为"不知道"：不覆盖既有缓存，标记降级供存活判定取保守值
      _enumDegraded = true;
      _enumDegradedAt = Date.now();
      return;
    }
    const list = String(stdout || '').split(/\r?\n/).map((l) => l.trim()).filter(Boolean).map((l) => {
      const parts = l.split('|');
      const ticks = Number(parts[2] || 0);
      return {
        pid: Number(parts[0]), path: parts[1] || '',
        startMs: ticks ? Math.round((ticks - 621355968000000000) / 10000) : 0,
      };
    });
    _enumDegraded = false;
    _daemonListCache = { at: Date.now(), list };
  };
  try {
    require('child_process').execFile('powershell', ['-NoProfile', '-Command',
      "[Console]::OutputEncoding=[Text.Encoding]::UTF8; " +
      "Get-Process -Name Service_Base -ErrorAction SilentlyContinue | " +
      "ForEach-Object { '{0}|{1}|{2}' -f $_.Id, $_.Path, $_.StartTime.Ticks }"],
    { encoding: 'utf8', windowsHide: true, timeout: DAEMON_ENUM_TIMEOUT_MS, killSignal: 'SIGKILL' }, done);
  } catch { _enumInFlight = false; }
}

/** 本进程拉起的 daemon：exePath.toLowerCase() -> Set<pid>。
 *  已知 pid 用 kill(pid,0) 探活（微秒级），免每次 PowerShell 进程枚举；
 *  仅当无存活已知 pid 时才回退到 listDaemons 全量枚举（外来 daemon 兜底）。 */
const _knownDaemonPids = new Map();
/* 每 exePath 的全量枚举节流：已知 pid 存活时 30s 内不重复起 powershell。
 * 模块级（非 client 闭包）——svcFor 每次新建 client 也共享节流。 */
const _lastEnumAt = new Map();
const ENUM_INTERVAL_MS = 30000;
/* exePath.toLowerCase() -> 外部 daemon 最早启动时刻（unix ms）。
 * spawnedAt 只覆盖本进程拉起的实例；外部 daemon 的启动宽限靠它补。 */
const _exeStartMs = new Map();
function noteDaemonPid(exePath, pid) {
  const k = String(exePath).toLowerCase();
  if (!_knownDaemonPids.has(k)) _knownDaemonPids.set(k, new Set());
  _knownDaemonPids.get(k).add(pid);
}
function _liveKnownPids(exePath) {
  const set = _knownDaemonPids.get(String(exePath).toLowerCase());
  if (!set) return [];
  const out = [];
  for (const p of set) {
    try { process.kill(p, 0); out.push(p); }
    catch (e) { if (e && e.code === 'EPERM') out.push(p); else set.delete(p); }
  }
  return out;
}

function listDaemons() {
  if (Date.now() - _daemonListCache.at < DAEMON_LIST_TTL_MS) return _daemonListCache.list;
  // 缓存已过期：先让异步刷新接手，同时做一次带上限的同步枚举兜底。
  // 同步那次有 3s 上限（见 DAEMON_ENUM_TIMEOUT_MS），不会再出现 20s 级阻塞。
  refreshDaemonList();
  const r = _enumerateDaemonsSync();
  return r === null ? _daemonListCache.list : r;
}

/** 枚举是否处于"没拿到答案"的降级态（近期超时/失败）。 */
function enumDegraded() {
  return _enumDegraded && Date.now() - _enumDegradedAt < DAEMON_LIST_REFRESH_MS * 2;
}

function createClient(opts = {}) {
  let exchangeDir = opts.dir || DEFAULT_DIR;
  // 引擎脚本 op 走问答流逐轮调度，单个请求可能排队数轮（实测 >5s）；
  // 宿主直答 op 毫秒级。默认 20s 覆盖慢路径，可按调用单独收紧。
  let timeoutMs = opts.timeoutMs || 20000;
  // 客户端建立时清扫陈旧交换文件（上次会话遗留的孤儿 .req/.rsp），防 seq 碰撞串包
  gcStale(exchangeDir);
  let gcAt = Date.now();

  function gcStale(dir) {
    const cut = Date.now() - 60000;
    // 沙盒的 svcFor 每次调用都新建 client，也就每次都走这里；交换目录若积压
    // 上万条陈旧 .req/.rsp，逐个 statSync/unlinkSync 同样会堵事件循环。
    // 封顶一批，剩下的留给下次——回收不追求一次清空。
    let budget = 400;
    for (const sub of ['requests', 'responses']) {
      const d = path.join(dir, sub);
      let names;
      try { names = fs.readdirSync(d); } catch { continue; }
      for (const n of names) {
        if (budget <= 0) return;
        if (!/^\d+\.(req|rsp)$/.test(n)) continue;
        budget--;
        const p = path.join(d, n);
        try { if (fs.statSync(p).mtimeMs < cut) fs.unlinkSync(p); } catch { }
      }
    }
  }
  const fixedExe = opts.exePath || null;
  const spawnArgs = opts.spawnArgs || ['--daemon'];
  // seq 单调递增；daemon 取最小 seq 认领，各客户端交换目录独立故不互相影响
  let nextSeq = Date.now() % 100000;

  /** 交换目录两级上溯 = 布局根 → x64\Release\Service_Base.exe */
  const exePath = () => fixedExe || path.resolve(exchangeDir, '..', '..', 'x64', 'Release', 'Service_Base.exe');

  /* 枚举发现的 pid 同样回填 _knownDaemonPids：否则外部拉起的 daemon
   * （start-kernel.cmd 窗口）永远不在已知集里，daemonRunning 每次都
   * 同步起 powershell 枚举——看门狗 8s、warmDbg 10s、/status、daemonAlive
   * 层层叠加是页面卡顿主因。
   * 已知 pid 存活时用 kill(0) 探活（µs）；兜底每 30s 枚举一次，
   * 保留外来 daemon/双 daemon 竞争的发现能力。 */
  function daemonPids() {
    const want = exePath();
    const known = _liveKnownPids(want);
    const ek = want.toLowerCase();
    if (known.length && Date.now() - (_lastEnumAt.get(ek) || 0) < ENUM_INTERVAL_MS) return known;
    const foundD = listDaemons().filter((d) => d.path.toLowerCase() === ek);
    _lastEnumAt.set(ek, Date.now());
    const starts = foundD.map((d) => d.startMs).filter(Boolean);
    if (starts.length) _exeStartMs.set(ek, Math.min(...starts));
    const found = foundD.map((d) => d.pid);
    for (const p of found) noteDaemonPid(want, p);
    return found.length ? found : known;
  }
  /* 存活判定：真实 pid 优先；枚举降级（超时/失败）时保守取 true。
   * 误判"没在跑"会诱使 ensureDaemon 重复拉起 → 双 daemon 抢同一交换目录，
   * 比漏判（请求超时、用户重试）严重得多。注意不要给 daemonPids 造哨兵 pid：
   * 它的返回值会被 stopDaemon 拿去 kill。 */
  const daemonRunning = () => daemonPids().length > 0 || enumDegraded();
  // 存活判定缓存：listDaemons 每次要起 powershell（~300ms），等待中的
  // 并发请求共享 1s 内的同一结果，防 N 个等待请求各起一次进程枚举。
  let liveCache = { at: 0, alive: true };
  function daemonAlive() {
    if (Date.now() - liveCache.at < 1000) return liveCache.alive;
    liveCache = { at: Date.now(), alive: daemonRunning() };
    return liveCache.alive;
  }
  let lastOkAt = 0;   // 最近一次应答时刻：看门狗只在静默期主动探测

  /* daemon 自拉起：请求超时且本布局 daemon 不在运行 → spawn 并等待内核初始化（~20s）。
   * 在跑的 daemon 绝不重复拉起（双 daemon 会竞争认领同一交换目录）。 */
  function ensureDaemon() {
    const exe = exePath();
    // 拉起锁：spawn 后进程对 Get-CimInstance 有数秒可见性滞后，
    // 并发 ensureDaemon 可能双双看到 0 实例而重复拉起——10s 内已拉起即跳过。
    if (Date.now() - spawnedAt < 10000) return false;
    const pids = daemonPids();
    if (pids.length > 1) {
      // 已有多个 daemon 竞争同一交换目录：只留最早启动的，其余结束
      for (const pid of pids.slice(1)) { try { process.kill(pid); } catch { } }
      return false;
    }
    if (pids.length === 1) return false;
    // 枚举降级（powershell 超时）时看不见 ≠ 不存在：宁可让本次请求失败，
    // 也不重复拉起第二个 daemon 去抢同一交换目录。
    if (enumDegraded()) return false;
    if (!fs.existsSync(exe)) return false;
    try {
      const { spawn } = require('child_process');
      const p = spawn(exe, spawnArgs, { cwd: path.dirname(exe), detached: true, stdio: 'ignore' });
      p.unref();
      spawnedAt = Date.now();
      noteDaemonPid(exe, p.pid);
      invalidateDaemonList();
      return true;
    } catch { return false; }
  }

  /** 结束本布局下的 daemon（沙盒 stop/reset 用）；返回被结束的 pid 列表 */
  function stopDaemon() {
    const pids = daemonPids();
    for (const pid of pids) {
      try { process.kill(pid); } catch { /* 已退出 */ }
    }
    invalidateDaemonList();
    return pids;
  }

  /* 僵死守护进程回收：daemon 因解法槽竞态等内部原因挂死时进程仍在，
   * ensureDaemon 只会按"未运行"判定从而永不重启——此时连续超时即应回收。
   * 规则：
   *   - 仅统计快 op（timeoutMs≤10s）超时；慢 op（ws.commit 90s 等）占用期间不计
   *   - 重 op 在飞时 daemon 合法繁忙，不累计、不回收（防杀到 commit 中途）
   *   - 连续 3 次快 op 超时 → stopDaemon + ensureDaemon + 等内核就绪（≤45s）
   *   - recycling 串行化：并发超时的调用共享同一次回收，防重复拉起双 daemon */
  let hungStrikes = 0;
  let heavyInFlight = 0;
  let recycling = null;
  let spawnedAt = 0;   // 最近一次拉起时刻：内核初始化 ~15-40s，宽限期内不计僵死
  /** daemon 最近启动时刻（本进程拉起 + 外部拉起取大者）——60s 启动宽限的统一口径 */
  const bootedAt = () => Math.max(spawnedAt, _exeStartMs.get(exePath().toLowerCase()) || 0);
  let watchdog = null;

  /* 看门狗：daemon 崩溃若在"用户下一次请求"时才被发现，该请求要陪跑整个
   * 内核初始化（15-40s）。周期性探测进程存在性、缺失即预拉起（受 60s 启动
   * 宽限约束防崩溃循环），让询问落到已就绪的 daemon 上。 */
  function startWatchdog(intervalMs = 8000) {
    if (watchdog) return;
    watchdog = setInterval(async () => {
      try {
        if (!daemonRunning()) {
          if (Date.now() - bootedAt() > 60000) ensureDaemon();
          return;
        }
        // 静默期主动探活：进程在跑≠在服务——挂死 daemon 先于用户请求被回收。
        // 条件：过了启动宽限 + 无重 op 在飞 + 无回收进行中 + 近期无成功应答
        if (Date.now() - bootedAt() <= 60000 || heavyInFlight > 0 || recycling) return;
        if (Date.now() - lastOkAt < intervalMs * 2) return;
        // 单 tick 内定罪：ping 超时且活动指纹静止 → 再探一次；
        // 连续两次静止（≈6-9s daemon 零活动）即回收，检测 ≤8s+~7s。
        // 指纹变化或任一 pong 即判「忙」退出——批量 op 排队不误杀。
        let frozen = 0;
        for (let i = 0; i < 2; i++) {
          const before = activitySig();
          try { await requestOnce('service.ping', {}, 3000); return; }   // pong → 健康
          catch { }
          if (activitySig() !== before || Date.now() - lastOkAt < 4000) return;
          frozen++;
        }
        if (frozen >= 2) await recycleDaemon();
      } catch { }
    }, intervalMs);
    if (watchdog.unref) watchdog.unref();
  }

  /** 交换目录活动指纹：文件被认领/应答即变化——区分「忙」与「挂死」 */
  function activitySig() {
    let s = '';
    for (const sub of ['requests', 'responses']) {
      const d = path.join(exchangeDir, sub);
      try { for (const n of fs.readdirSync(d)) {
        try { s += n + ':' + fs.statSync(path.join(d, n)).mtimeMs + ';'; } catch { }
      } } catch { }
    }
    return s;
  }

  async function recycleDaemon() {
    if (recycling) return recycling;
    recycling = (async () => {
      try {
        stopDaemon();
        if (!ensureDaemon()) return false;
        const bootDeadline = Date.now() + 45000;
        while (Date.now() < bootDeadline) {
          // 就绪轮询 1.5s 粒度：实测就绪 ~1.5-8s，细粒度早拿到首个 pong
          try { await requestOnce('service.ping', {}, 1500); return true; }
          catch (_) {
            if (!daemonRunning()) break;
            await new Promise(r => setTimeout(r, 300));
          }
        }
        return false;
      } finally {
        hungStrikes = 0;
        recycling = null;
      }
    })();
    return recycling;
  }

  async function requestOnce(op, params, timeout, raw) {
    const reqDir = path.join(exchangeDir, 'requests');
    const rspDir = path.join(exchangeDir, 'responses');
    fs.mkdirSync(reqDir, { recursive: true });
    fs.mkdirSync(rspDir, { recursive: true });
    if (Date.now() - gcAt > 60000) { gcStale(exchangeDir); gcAt = Date.now(); }

    const seq = nextSeq++;
    const reqPath = path.join(reqDir, seq + '.req');
    const rspPath = path.join(rspDir, seq + '.rsp');

    // 原子发布请求：先写 .tmp 再改名
    fs.writeFileSync(reqPath + '.tmp', encodeRequest(seq, op, params));
    fs.renameSync(reqPath + '.tmp', reqPath);

    const deadline = Date.now() + timeout;
    const startAt = Date.now();
    while (Date.now() < deadline) {
      if (fs.existsSync(rspPath)) {
        const buf = fs.readFileSync(rspPath);
        try { fs.unlinkSync(rspPath); } catch { }
        lastOkAt = Date.now();
        return decodeResponse(buf, raw);
      }
      // 进程已死 → 立即失败而非陪跑完整超时。首次探测推迟 ~2.5s：
      // daemonAlive 要同步起 powershell（~300ms），快 op 不应为存活
      // 探测付出一个往返级的尖刺延迟；慢 op 2.5s 后才需要死检测。
      if (Date.now() - startAt > 2500 && !daemonAlive()) {
        try { fs.unlinkSync(reqPath); } catch { }
        const e = new Error(`daemon exited during ${op} (seq=${seq})`);
        e.code = 502;
        throw e;
      }
      await new Promise(r => setTimeout(r, 10));
    }
    // 超时：尝试撤回尚未被认领的请求。若 daemon 已读入（ClaimRequestFile 先读再删），
    // 删除失败无副作用——daemon 完成后的孤儿 .rsp 由 gcStale 回收。
    try { fs.unlinkSync(reqPath); } catch { }
    const e = new Error(`service timeout: ${op} (seq=${seq})`);
    e.code = 504;
    throw e;
  }

  async function call(op, params = {}, callOpts = {}) {
    const timeout = callOpts.timeoutMs || timeoutMs;
    const heavy = timeout > 30000;
    const raw = !!callOpts.raw;
    if (heavy) heavyInFlight++;
    try {
      const r = await requestOnce(op, params, timeout, raw);
      hungStrikes = 0;
      return r;
    } catch (e) {
      // 回收进行中 → 等回收完成后直接重试原请求，不各自陪跑超时
      if (recycling && await recycling) {
        return await requestOnce(op, params, timeout, raw);
      }
      if (daemonRunning()) {
        // daemon 在跑但不应答：累计僵死计数，达阈回收后原请求重试一次；
        // 拉起后 60s 为内核初始化宽限期——此时不认领属正常，不计僵死防误杀
        if (!heavy && heavyInFlight === 0 && Date.now() - bootedAt() > 60000) hungStrikes++;
        if (hungStrikes >= 3 && !callOpts.noSpawn && await recycleDaemon()) {
          return await requestOnce(op, params, timeout, raw);
        }
        throw e;
      }
      // daemon 未运行 → 拉起并等待内核初始化
      if (callOpts.noSpawn || !ensureDaemon()) throw e;
      const bootDeadline = Date.now() + (callOpts.bootTimeoutMs || 45000);
      let last = e;
      while (Date.now() < bootDeadline) {
        try {
          return await requestOnce(op, params, Math.min(timeout, 3000), raw);
        } catch (e2) {
          last = e2;
          if (!daemonRunning()) break;   // 拉起的进程已退出 → 不再等
        }
        await new Promise(r => setTimeout(r, 400));
      }
      throw last;
    } finally {
      if (heavy) heavyInFlight--;
    }
  }

  function configure(o = {}) {
    if (o.dir) exchangeDir = o.dir;
    if (o.timeoutMs) timeoutMs = o.timeoutMs;
  }

  /** 降级状态诊断：/api/v1/status 透出回收进度供前端区分「慢」与「恢复中」 */
  function degraded() {
    return {
      alive: daemonRunning(),
      hungStrikes,
      recycling: !!recycling,
      spawnedAt: bootedAt(), lastOkAt,
    };
  }

  return {
    call, requestOnce, configure, ensureDaemon, stopDaemon, daemonRunning, daemonPids, startWatchdog, degraded,
    get exchangeDir() { return exchangeDir; },
    get exePath() { return exePath(); },
  };
}

/** 主客户端：仓库/包布局的主 daemon（保持既有 svc.call 用法不变） */
const main = createClient({
  dir: process.env.SERVICE_EXCHANGE_DIR || DEFAULT_DIR,
  timeoutMs: Number(process.env.SERVICE_TIMEOUT_MS || 5000),
});
// 主 daemon 默认开启看门狗（SERVICE_WATCHDOG=off 关闭；沙盒客户端不随主看门狗）
if (process.env.SERVICE_WATCHDOG !== 'off') main.startWatchdog();

/* 进程枚举的异步刷新节拍：模块加载即刷一次（把冷启动首次枚举从请求路径上
 * 挪走），此后每 DAEMON_LIST_REFRESH_MS 刷新。同步路径只在缓存过期时兜底
 * 一次，且被 3s 超时封顶——事件循环不再出现 20s 级空窗。 */
refreshDaemonList();
setInterval(refreshDaemonList, DAEMON_LIST_REFRESH_MS).unref();

module.exports = {
  call: main.call,
  configure: main.configure,
  exchangeDir: () => main.exchangeDir,
  main, createClient, listDaemons, invalidateDaemonList, noteDaemonPid,
  refreshDaemonList, enumDegraded,
  encodeRequest, decodeResponse, kbaseObjectToWire, MAGIC_REQ, MAGIC_RSP,
};
