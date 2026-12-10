/**
 * 表单通道（核心服务端）：托管内核 ServiceFormSubmit / ServiceFormReceipt 的
 * 文件契约，向核心前端直接提供"弹窗表单"所需的列表/提交/取消能力。
 *
 * 契约（与内核 C++ 原语一致，二进制帧不变）：
 *   表单 forms/<seq>.form = QFRM | version | { Order[2|3]{ title{3},
 *        field{4,{name{3}, label{3}}} 或 {4,{name{3},{4,{label{3},val{3}}}}},
 *        kind{3,可选} } }
 *   回执 receipts/<seq>.rcpt = QCRP | version | Order[2]{ seq{2}, val{3} }
 *
 * 种类（kind）推断：显式第三子元素优先；缺省时——字段带 val 为 result，
 * 有字段为 input，无字段为 confirm。旧解法（两子元素）仍然兼容。
 *
 * 通道目录：主交换目录 + app/data/sandbox/<id>/KRS/Service_Exchange 全部纳入，
 * 每个表单带 dirKey（main / sandbox:<id>），提交时写回对应目录。
 */
'use strict';

const fs = require('fs');
const path = require('path');
const { EventEmitter } = require('events');

const MAGIC_FORM = 0x5146524D;    // "QFRM"
const MAGIC_RCPT = 0x51435250;    // "QCRP"
const VERSION = 1;
const T_EMPTY = 0, T_BOOL = 1, T_UINT = 2, T_STREAM = 3, T_ORDER = 4;
const SCAN_MS = 800;

/* ── TLV 编解码 ── */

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
      const ch = [];
      for (let i = 0; i < n; i++) { const r = decodePkg(buf, pos); ch.push(r[0]); pos = r[1]; }
      return [{ tag, content: ch }, pos];
    }
    default: throw new Error('TLV bad tag ' + tag);
  }
}

function encodePkg(pkg, out) {
  out.push(Buffer.from([pkg.tag]));
  switch (pkg.tag) {
    case T_EMPTY: break;
    case T_BOOL: out.push(Buffer.from([pkg.content ? 1 : 0])); break;
    case T_UINT: { const b = Buffer.alloc(4); b.writeUInt32LE(pkg.content >>> 0); out.push(b); break; }
    case T_STREAM: {
      const s = Buffer.from(String(pkg.content ?? ''), 'utf8');
      const b = Buffer.alloc(4); b.writeUInt32LE(s.length); out.push(b, s); break;
    }
    case T_ORDER: {
      const b = Buffer.alloc(4); b.writeUInt32LE(pkg.content.length); out.push(b);
      for (const c of pkg.content) encodePkg(c, out); break;
    }
  }
}

const strPkg = (s) => ({ tag: T_STREAM, content: s });
const uintPkg = (u) => ({ tag: T_UINT, content: u });
const ordPkg = (ch) => ({ tag: T_ORDER, content: ch });
const strip = (s) => (Buffer.isBuffer(s) ? s.toString('utf8').replace(/\0+$/, '') : '');

/* ── 表单包解析 ── */

function parseField(fp) {
  if (!fp || fp.tag !== T_ORDER) return null;
  const c = fp.content;
  const f = { name: strip(c[0] && c[0].content), label: '', type: 'text', value: '' };
  const m = c[1];
  if (!m) return f;
  if (m.tag === T_STREAM) f.label = strip(m.content);
  else if (m.tag === T_ORDER) {
    if (m.content[0] && m.content[0].tag === T_STREAM) f.label = strip(m.content[0].content);
    if (m.content[1] && m.content[1].tag === T_STREAM) f.value = strip(m.content[1].content);
    else if (m.content[1] && m.content[1].tag === T_UINT) f.value = String(m.content[1].content);
  }
  if (f.value !== '') f.type = 'static';
  if (!f.label) f.label = f.name;
  return f;
}

function parseFormFile(buf) {
  if (buf.length < 8 || buf.readUInt32LE(0) !== MAGIC_FORM) throw new Error('bad form magic');
  const [root] = decodePkg(buf, 8);
  if (root.tag !== T_ORDER || !root.content) throw new Error('form not order');
  const body = root.content;
  const form = { title: '', fields: [], kind: '' };
  if (body[0] && body[0].tag === T_STREAM) form.title = strip(body[0].content);
  // body[1] 兼容两种形态：
  //   ① 单个 field —— {4,{name,label}} 或 {4,{name,{4,{label,val}}}}（CalcResultForm 等）
  //   ② field 的序 —— {4,{ {4,{name,label}}, {4,{name,{4,{label,val}}}}, ... }}
  //      方案图2 用 NewOrderedPair+PutPairFirst/Second 拼多字段时就是这种
  //      （ParadigmStageForm 的 Fields = {StageFieldPkg, BodyFieldPkg}）。
  // 判别：field 的 c[0] 一定是 STREAM（name）；若 c[0] 是 ORDER，说明
  // body[1] 是字段序，需逐项解析。
  if (body[1]) {
    const one = body[1];
    const isFieldSeq = one.tag === T_ORDER && one.content &&
      one.content[0] && one.content[0].tag === T_ORDER;
    if (isFieldSeq) {
      for (const fp of one.content) {
        const f = parseField(fp);
        if (f) form.fields.push(f);
      }
    } else {
      const f = parseField(one);
      if (f) form.fields.push(f);
    }
  }
  if (body[2] && body[2].tag === T_STREAM) form.kind = strip(body[2].content).toLowerCase();
  if (!form.kind) {
    if (form.fields.some((f) => f.type === 'static')) form.kind = 'result';
    else if (form.fields.length) form.kind = 'input';
    else form.kind = 'confirm';
  }
  if (!form.title) form.title = form.kind === 'result' ? '结果' : '表单';
  return form;
}

/* ── 通道目录 ── */

function exchangeDirs(appDir) {
  const dirs = new Map();
  const put = (key, dir) => { if (fs.existsSync(dir)) dirs.set(key, dir); };
  const root = path.resolve(appDir, '..', '..');
  put('main', path.join(root, 'KRS', 'Service_Exchange'));
  const sb = path.join(appDir, 'data', 'sandbox');
  try {
    for (const id of fs.readdirSync(sb)) {
      put('sandbox:' + id, path.join(sb, id, 'KRS', 'Service_Exchange'));
    }
  } catch (_) { /* 无沙盒目录 */ }
  return dirs;
}

function writeReceipt(dir, seq, value) {
  const rdir = path.join(dir, 'receipts');
  fs.mkdirSync(rdir, { recursive: true });
  const root = ordPkg([uintPkg(seq), strPkg(String(value ?? ''))]);
  const parts = [Buffer.alloc(8)];
  parts[0].writeUInt32LE(MAGIC_RCPT, 0);
  parts[0].writeUInt32LE(VERSION, 4);
  encodePkg(root, parts);
  const target = path.join(rdir, seq + '.rcpt');
  const tmp = target + '.tmp';
  fs.writeFileSync(tmp, Buffer.concat(parts));
  fs.renameSync(tmp, target);
}

/**
 * @param {string} appDir 前端应用目录（…/前端网页/app）
 * @param {{log?:Function}} [opts]
 */
function createForms(appDir, opts = {}) {
  const bus = new EventEmitter();
  const log = (opts.log || (() => {}));
  const pending = new Map();   // `${dirKey}/${seq}.form` -> form
  const seen = new Map();      // `${dirKey}/${seq}.form` -> mtimeMs（防已提交但尚未被内核删掉的旧文件重入）
  let timer = null;

  function scanDir(dirKey, dir) {
    const fdir = path.join(dir, 'forms');
    let names = [];
    try { names = fs.readdirSync(fdir); } catch (_) { return; }
    const alive = new Set();
    for (const n of names) {
      if (!/^\d+\.form$/.test(n)) continue;
      const p = path.join(fdir, n);
      const key = dirKey + '/' + n;
      alive.add(key);
      try {
        const st = fs.statSync(p);
        const cached = pending.get(key);
        if (cached && cached.mtimeMs === st.mtimeMs) continue;
        if (!cached && seen.get(key) === st.mtimeMs) continue;
        seen.set(key, st.mtimeMs);
        const form = parseFormFile(fs.readFileSync(p));
        form.dirKey = dirKey;
        form.seq = parseInt(n, 10);
        form.path = p;
        form.mtimeMs = st.mtimeMs;
        form.dir = dir;
        pending.set(key, form);
        bus.emit('incoming', publicForm(form));
      } catch (e) {
        log('form parse failed: ' + p + ' ' + e.message);
      }
    }
    // 内核/外部删除的表单同步移出待填队列与已见集合（允许沙盒重置后同 seq 重发）
    for (const key of [...pending.keys()]) {
      if (key.startsWith(dirKey + '/') && !alive.has(key)) pending.delete(key);
    }
    for (const key of [...seen.keys()]) {
      if (key.startsWith(dirKey + '/') && !alive.has(key)) seen.delete(key);
    }
  }

  function publicForm(f) {
    return {
      dirKey: f.dirKey, seq: f.seq, title: f.title, kind: f.kind,
      fields: f.fields.map((x) => ({ name: x.name, label: x.label, type: x.type, value: x.value })),
    };
  }

  function scan() {
    for (const [k, d] of exchangeDirs(appDir)) scanDir(k, d);
  }

  function sorted() {
    return [...pending.values()]
      .sort((a, b) => (a.dirKey === b.dirKey ? a.seq - b.seq : a.dirKey.localeCompare(b.dirKey)))
      .map(publicForm);
  }

  function start() {
    if (timer) return;
    scan();
    timer = setInterval(scan, SCAN_MS);
    if (timer.unref) timer.unref();
  }

  function stop() {
    if (timer) { clearInterval(timer); timer = null; }
  }

  function find(dirKey, seq) {
    return pending.get((dirKey || 'main') + '/' + seq + '.form');
  }

  return {
    start,
    stop,
    on: (fn) => bus.on('incoming', fn),
    off: (fn) => bus.off('incoming', fn),

    /** 待填表单（按通道 + seq 排序；先同步扫一遍保证即时性） */
    list() {
      scan();
      return { forms: sorted() };
    },

    /** 提交回执：value 或多字段 values → receipts/<seq>.rcpt */
    submit({ dirKey, seq, value, values } = {}) {
      const key = dirKey || 'main';
      const f = find(key, seq);
      const dir = exchangeDirs(appDir).get(key);
      if (!dir) return { ok: false, error: 'unknown_dir' };
      const v = value != null ? String(value)
        : (Array.isArray(values)
          ? (values.length <= 1 ? String(values[0] ?? '') : values.map((x) => String(x ?? '')).join('\n'))
          : '');
      try {
        writeReceipt(dir, Number(seq), v);
        pending.delete(key + '/' + seq + '.form');
        return { ok: true, seq: Number(seq), value: v, values: Array.isArray(values) ? values.map((x) => String(x ?? '')) : [v], title: f && f.title, kind: f && f.kind };
      } catch (e) {
        return { ok: false, error: e.message };
      }
    },

    /** 取消：写空回执解除内核等待（内核按空值继续，不再挂等到超时） */
    cancel({ dirKey, seq } = {}) {
      const key = dirKey || 'main';
      const dir = exchangeDirs(appDir).get(key);
      if (!dir) return { ok: false, error: 'unknown_dir' };
      try {
        writeReceipt(dir, Number(seq), '');
        pending.delete(key + '/' + seq + '.form');
        return { ok: true, cancelled: true, seq: Number(seq) };
      } catch (e) {
        return { ok: false, error: e.message };
      }
    },

    /** 关闭（结果表单）：只移出队列，不写回执 */
    dismiss({ dirKey, seq } = {}) {
      pending.delete((dirKey || 'main') + '/' + seq + '.form');
      return { ok: true };
    },
  };
}

module.exports = { createForms, exchangeDirs, parseFormFile };
