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
const DEFAULT_DIR = path.join(REPO_ROOT, 'KRS', 'Service_Exchange');

const MAGIC_REQ = 0x51535251; // "QSRQ"
const MAGIC_RSP = 0x51535250; // "QSRP"
const VERSION = 1;

// TLV Tag
const T_EMPTY = 0, T_BOOL = 1, T_UINT = 2, T_STREAM = 3, T_ORDER = 4;

let exchangeDir = process.env.SERVICE_EXCHANGE_DIR || DEFAULT_DIR;
let timeoutMs = Number(process.env.SERVICE_TIMEOUT_MS || 5000);

function configure(opts = {}) {
  if (opts.dir) exchangeDir = opts.dir;
  if (opts.timeoutMs) timeoutMs = opts.timeoutMs;
}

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

function decodeResponse(buf) {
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
    payload: toJs(payP),
    err: strip(errP.content) || '',
  };
}

/** 序偶判定：Order[2]{名流, 值包} */
function isPair(pkg) {
  return pkg.tag === T_ORDER && pkg.content.length === 2 && pkg.content[0].tag === T_STREAM;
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

/* ---------- 文件交换 ---------- */

let nextSeq = Date.now() % 100000;

/* daemon 自拉起：请求超时且 Service_Base.exe 不在运行 → spawn --daemon
 * 并轮询等待其内核初始化完成（~20s）。在跑的 daemon 绝不重复拉起
 * （双 daemon 会竞争认领同一交换目录）。 */
let daemonSpawned = false;

function daemonExePath() {
  // 交换目录两级上溯 = 仓库/包根 → x64\Release\Service_Base.exe
  return path.resolve(exchangeDir, '..', '..', 'x64', 'Release', 'Service_Base.exe');
}

function daemonRunning(exe) {
  // 仅本布局下的 daemon 算数——dist 包的同名进程监听的是它自己的交换目录
  try {
    const out = require('child_process').execSync(
      'powershell -NoProfile -Command "Get-CimInstance Win32_Process -Filter \\"Name=\'Service_Base.exe\'\\" | Select-Object -ExpandProperty ExecutablePath"',
      { encoding: 'utf8' });
    const want = (exe || daemonExePath()).toLowerCase();
    return out.split(/\r?\n/).some((p) => p.trim().toLowerCase() === want);
  } catch { return false; }
}

function ensureDaemon() {
  const exe = daemonExePath();
  if (daemonRunning(exe)) return false;
  if (!fs.existsSync(exe)) return false;
  try {
    const { spawn } = require('child_process');
    const p = spawn(exe, ['--daemon'], {
      cwd: path.dirname(exe), detached: true, stdio: 'ignore',
    });
    p.unref();
    daemonSpawned = true;
    return true;
  } catch { return false; }
}

async function requestOnce(op, params, timeout) {
  const reqDir = path.join(exchangeDir, 'requests');
  const rspDir = path.join(exchangeDir, 'responses');
  fs.mkdirSync(reqDir, { recursive: true });
  fs.mkdirSync(rspDir, { recursive: true });

  const seq = nextSeq++;
  const reqPath = path.join(reqDir, seq + '.req');
  const rspPath = path.join(rspDir, seq + '.rsp');

  // 原子发布请求：先写 .tmp 再改名
  fs.writeFileSync(reqPath + '.tmp', encodeRequest(seq, op, params));
  fs.renameSync(reqPath + '.tmp', reqPath);

  const deadline = Date.now() + timeout;
  while (Date.now() < deadline) {
    if (fs.existsSync(rspPath)) {
      const buf = fs.readFileSync(rspPath);
      try { fs.unlinkSync(rspPath); } catch { }
      return decodeResponse(buf);
    }
    await new Promise(r => setTimeout(r, 50));
  }
  const e = new Error(`service timeout: ${op} (seq=${seq})`);
  e.code = 504;
  throw e;
}

async function call(op, params = {}, opts = {}) {
  const timeout = opts.timeoutMs || timeoutMs;
  try {
    return await requestOnce(op, params, timeout);
  } catch (e) {
    // daemon 未运行 → 拉起并等待内核初始化；在跑则按原超时抛错
    if (!ensureDaemon()) throw e;
    const bootDeadline = Date.now() + (opts.bootTimeoutMs || 45000);
    let last = e;
    while (Date.now() < bootDeadline) {
      try {
        return await requestOnce(op, params, Math.min(timeout, 3000));
      } catch (e2) {
        last = e2;
        if (!daemonRunning()) break;   // 拉起的进程已退出 → 不再等
      }
      await new Promise(r => setTimeout(r, 400));
    }
    throw last;
  }
}

module.exports = { call, configure, exchangeDir: () => exchangeDir, encodeRequest, decodeResponse, MAGIC_REQ, MAGIC_RSP };
