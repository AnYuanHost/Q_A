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

/** 类型包 → JS 值（尽力还原） */
function toJs(pkg) {
  switch (pkg.tag) {
    case T_EMPTY: return null;
    case T_BOOL: return pkg.content;
    case T_UINT: return pkg.content;
    case T_STREAM: return pkg.content.toString('utf8').replace(/\0+$/, '');
    case T_ORDER: return pkg.content.map(toJs);
    default: return null;
  }
}

/* ---------- 文件交换 ---------- */

let nextSeq = Date.now() % 100000;

async function call(op, params = {}, opts = {}) {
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

  const deadline = Date.now() + (opts.timeoutMs || timeoutMs);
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

module.exports = { call, configure, exchangeDir: () => exchangeDir, encodeRequest, decodeResponse, MAGIC_REQ, MAGIC_RSP };
