/**
 * 庞杂系统 · 内核控制台 后端服务（零依赖 Node.js）
 *
 * 职责：
 *  1. 托管 web/ 静态前端
 *  2. 提供 /api/v1/* REST 接口
 *  3. 通过 kernel-adapter 访问内核数据 —— 当前为 mock 模式，
 *     将来 AnYuanHost 的内核插件接口就绪后，只需切换 adapter（见 README.md）
 *
 * 启动：node server/server.js   （默认端口 3789，可用环境变量 PORT 覆盖）
 */
'use strict';

const http = require('http');
const fs = require('fs');
const path = require('path');
const zlib = require('zlib');

const adapter = require('./kernel-adapter');
const host = require('./plugin-host');
const files = require('./files');
const { createForms } = require('./forms');

// 表单通道（核心服务端托管，不经插件）：内核写 forms/*.form，
// 前端弹窗提交后本服务直接写 receipts/*.rcpt。
const formsSvc = createForms(path.resolve(__dirname, '..'),
  { log: (m) => console.warn('[forms]', m) });
formsSvc.start();

const PORT = Number(process.env.PORT || 3789);
const WEB_ROOT = path.join(__dirname, '..', 'web');

const MIME = {
  '.html': 'text/html; charset=utf-8',
  '.css': 'text/css; charset=utf-8',
  '.js': 'text/javascript; charset=utf-8',
  '.json': 'application/json; charset=utf-8',
  '.svg': 'image/svg+xml',
  '.png': 'image/png',
  '.ico': 'image/x-icon',
  '.woff2': 'font/woff2',
};

function acceptsGzip(req) {
  if (!req || !req.headers) return false;
  const ae = req.headers['accept-encoding'];
  return typeof ae === 'string' && /\bgzip\b/i.test(ae);
}

function sendJSON(res, code, obj, isHead, req) {
  const raw = Buffer.from(JSON.stringify(obj), 'utf8');
  if (res.writableEnded) return;
  const headers = {
    'Content-Type': 'application/json; charset=utf-8',
    'Cache-Control': 'no-store',
    'Access-Control-Allow-Origin': '*',
    'Vary': 'Accept-Encoding',
  };
  let out = raw;
  if (raw.length >= 1024 && acceptsGzip(req)) {
    try {
      out = zlib.gzipSync(raw, { level: 4 });
      headers['Content-Encoding'] = 'gzip';
    } catch { out = raw; }
  }
  headers['Content-Length'] = out.length;
  try { res.writeHead(code, headers); } catch { return; }
  try { res.end(isHead ? undefined : out); } catch { }
}

// 请求体上限：工作区提交批量对象/整份脚本，需大于原 64 KB
const BODY_LIMIT = 2 * 1024 * 1024;

function readBody(req) {
  return new Promise((resolve, reject) => {
    const chunks = [];
    let bytes = 0;
    let failed = false;
    req.on('data', (c) => {
      if (failed) return;
      const buf = Buffer.isBuffer(c) ? c : Buffer.from(c);
      bytes += buf.length;
      if (bytes > BODY_LIMIT) {
        failed = true;
        const err = new Error('body too large');
        err.code = 413;
        reject(err);
        try { req.destroy(); } catch { }
        return;
      }
      chunks.push(buf);
    });
    req.on('end', () => { if (!failed) resolve(Buffer.concat(chunks).toString('utf8')); });
    req.on('error', (err) => { if (!failed) reject(err); });
  });
}

/** /api/v1 路由表 —— 每个 handler 对应内核的一种能力 */
const routes = {
  async GET(target) {
    const [pathname, search = ''] = target.split('?');
    const seg = pathname.split('/').filter(Boolean); // ['api','v1',...]
    const rest = seg.slice(2);

    if (rest[0] === 'health') return adapter.getHealth();
    if (rest.length === 0 || rest[0] === 'status') return adapter.getStatus();

    if (rest[0] === 'superindex' && rest.length === 1) {
      const limit = Number(/(?:^|[?&])limit=(\d+)/.exec(search)?.[1] || 50);
      return adapter.listSuperIndex(limit);
    }
    if (rest[0] === 'superindex' && rest.length === 2) {
      return adapter.getSuperIndex(Number(rest[1]));
    }
    if (rest[0] === 'solutions' && rest[1] === 'graphs') return adapter.listSolutionGraphs();
    if (rest[0] === 'solutions' && rest[1] === 'source') {
      const q = new URLSearchParams(search);
      return adapter.getSolutionSource(q.get('stem') || q.get('name') || '');
    }
    // 归属审阅：每个方案在哪些库被声明/归档、最终裁决与冲突（维护用）
    if (rest[0] === 'solutions' && rest[1] === 'owners') return adapter.auditSolutionOwners();
    if (rest[0] === 'solutions' && rest[1] === 'overview') {
      const q = new URLSearchParams(search);
      return adapter.getSolutionOverview({
        name: q.get('name') || '',
        includeSource: q.get('includeSource') !== '0',
        includeManual: q.get('includeManual') !== '0',
      });
    }
    if (rest[0] === 'solutions' && rest[1] === 'registries') {
      return adapter.getSolutionRegistries();
    }
    if (rest[0] === 'solutions' && rest[1] === 'overviews') {
      return adapter.getSolutionOverviewsSnapshot();
    }
    if (rest[0] === 'solutions') return adapter.listSolutions();
    if (rest[0] === 'domains') return adapter.listDomains();
    if (rest[0] === 'kbases' && rest[1] === 'object') {
      const q = new URLSearchParams(search);
      return adapter.getKBaseObject(q.get('context'), q.get('si'));
    }
    if (rest[0] === 'kbases' && rest[1] === 'locate') {
      const q = new URLSearchParams(search);
      return adapter.locateSuperIndex(
        q.get('si'),
        q.get('withObject') === '1',
        q.get('context') || q.get('dir') || null
      );
    }
    // 依赖图、范畴服务与生命周期名录——必须在 kbases/:id 之前，否则被当成库 id
    if (rest[0] === 'kbases' && rest[1] === 'depend' && rest.length === 2) return adapter.kbDependGraph();
    if (rest[0] === 'kbases' && rest[1] === 'categories' && rest.length === 2) return adapter.kbCategories();
    if (rest[0] === 'kbases' && rest[1] === 'lifecycle' && rest.length === 2) {
      const q = new URLSearchParams(search);
      return adapter.kbLifecycleCatalog({ reload: q.get('reload') === '1' });
    }
    if (rest[0] === 'kbases' && rest[1] === 'category-check' && rest.length === 2) {
      const q = new URLSearchParams(search);
      return adapter.kbCategoryCheck({
        entry: q.get('entry') ? Number(q.get('entry')) : null,
        name: q.get('name') || '',
        query: q.get('query') || '',
      });
    }
    if (rest[0] === 'kbases' && rest.length === 1) return adapter.listKnowledgeBases();
    if (rest[0] === 'kbases' && rest.length === 2) return adapter.getKnowledgeBase(decodeURIComponent(rest[1]));
    if (rest[0] === 'names') return adapter.getGlobalNames();
    // E2 完整语义快照：详情/反查/遍历全部在快照内完成，零追加 svc 请求
    if (rest[0] === 'sem') {
      const q = new URLSearchParams(search);
      if (rest.length === 1) return adapter.getSemMeta();
      if (rest[1] === 'object') return adapter.getSemObject(q.get('key') || q.get('si') || '');
      if (rest[1] === 'incoming') return adapter.getSemIncoming(q.get('si'));
      if (rest[1] === 'uses') return adapter.getSemQualityUses(q.get('q'));
      if (rest[1] === 'walk') {
        return adapter.semWalk({
          key: q.get('key'), si: q.get('si') != null ? Number(q.get('si')) : null,
          stableId: q.get('stableId'),
          depth: q.get('depth'), budget: q.get('budget'),
        });
      }
    }
    if (rest[0] === 'ws' && rest[1] === 'version') {
      const q = new URLSearchParams(search);
      return adapter.getWsVersion(q.get('context'));
    }
    if (rest[0] === 'ws' && rest[1] === 'snapshots') {
      const q = new URLSearchParams(search);
      return adapter.listWsSnapshots(q.get('context'));
    }
    if (rest[0] === 'polling') return adapter.getPollingState();
    if (rest[0] === 'inspect') return adapter.getInspect();
    if (rest[0] === 'cases') return adapter.getKernelCases();
    if (rest[0] === 'issues') return adapter.getIssues();
    if (rest[0] === 'plugins' && rest.length === 1) return host.list();
    if (rest[0] === 'forms' && rest.length === 1) return formsSvc.list();
    if (rest[0] === 'files' && rest[1] === 'tree') {
      const q = new URLSearchParams(search);
      return files.tree(q.get('scope') || 'repo', q.get('path') || '', q.get('depth') || 3);
    }
    if (rest[0] === 'files' && rest[1] === 'read') {
      const q = new URLSearchParams(search);
      return files.read(q.get('scope') || 'repo', q.get('path') || '');
    }
    if (rest[0] === 'kernel' && rest[1] === 'plugins') return adapter.listKernelPlugins();
    if (rest[0] === 'maps' && rest[1] === 'overview') {
      const q = new URLSearchParams(search);
      return adapter.getMapOverview({
        name: q.get('name') || '',
        includeManual: q.get('includeManual') !== '0',
      });
    }
    if (rest[0] === 'maps' && rest[1] === 'searchers') {
      return adapter.getMapSearchers();
    }
    if (rest[0] === 'maps' && rest.length === 1) {
      return adapter.getMapOverviewsSnapshot();
    }
    if (rest[0] === 'debug-suites') {
      const dsFile = path.join(__dirname, '..', 'data', 'debug-suites.json');
      if (fs.existsSync(dsFile)) {
        return JSON.parse(fs.readFileSync(dsFile, 'utf8'));
      }
      return { schemaVersion: 1, suites: [] };
    }
    if (rest[0] === 'demo-cases') {
      const dcFile = path.join(__dirname, '..', 'data', 'demo-cases.json');
      if (fs.existsSync(dcFile)) {
        return JSON.parse(fs.readFileSync(dcFile, 'utf8'));
      }
      return { schemaVersion: 1, demoKBs: [] };
    }

    const err = new Error('not found');
    err.code = 404;
    throw err;
  },
  async POST(target, payload) {
    const [pathname] = target.split('?');
    const seg = pathname.split('/').filter(Boolean);
    const rest = seg.slice(2);
    if (rest[0] === 'question') return adapter.askQuestion(payload);
    if (rest[0] === 'kbases' && rest[1] === 'lifecycle' && rest.length === 2) {
      return adapter.kbLifecycleAction(payload || {});
    }
    if (rest[0] === 'kernel' && rest[1] === 'plugin') return adapter.invokeKernelPlugin(payload);
    if (rest[0] === 'ws' && rest[1] === 'commit') return adapter.wsCommit(payload);
    if (rest[0] === 'ws' && rest[1] === 'snapshot' && rest[2] === 'restore') return adapter.wsSnapshotRestore(payload);
    // 通用服务 op 桥：POST /api/v1/svc {op, params} —— 前端发起、后端捕获处理
    // （含 assist.kb.create / assist.kb.unregister 知识库生命周期操作）。
    if (rest[0] === 'svc') {
      const op = payload && payload.op;
      if (typeof op !== 'string' || !op) { const e = new Error('bad params: op'); e.code = 400; throw e; }
      return adapter.serviceCall(op, payload.params || {});
    }
    // 表单通道：弹窗直接提交/取消/关闭（不经插件）
    if (rest[0] === 'forms' && rest.length === 2) {
      const act = rest[1];
      if (act === 'submit') {
        const r = formsSvc.submit(payload || {});
        if (!r.ok) { const e = new Error(r.error || 'submit failed'); e.code = 400; throw e; }
        return r;
      }
      if (act === 'cancel') {
        const r = formsSvc.cancel(payload || {});
        if (!r.ok) { const e = new Error(r.error || 'cancel failed'); e.code = 400; throw e; }
        return r;
      }
      if (act === 'dismiss') return formsSvc.dismiss(payload || {});
    }
    // 插件命令 / 激活：POST /api/v1/plugins/:id/:action
    if (rest[0] === 'plugins' && rest.length === 3) {
      const id = decodeURIComponent(rest[1]);
      if (rest[2] === 'activate') return host.activate(id).manifest;
      if (rest[2] === 'command') return host.invoke(id, payload.command, payload.args);
    }
    const err = new Error('not found');
    err.code = 404;
    throw err;
  },
};

/* ── 插件资源与事件（不走 JSON 封装） ── */

/** 生成轻量弱 ETag：配合 Cache-Control: no-cache, must-revalidate，
 *  每次刷新必向服务端校验（升级包后立即拿到新文件），未变更时直接 304 免传正文。 */
function makeEtag(st) {
  return `W/"${st.size.toString(16)}-${Math.floor(st.mtimeMs).toString(16)}"`;
}

/** 读插件目录内的文件（防路径穿越 + ETag 协商缓存） */
function servePluginFile(req, res, id, sub) {
  const base = path.join(host.PLUGIN_DIR, id);
  const file = path.normalize(path.join(base, sub));
  if (file !== base && !file.startsWith(base + path.sep)) { res.writeHead(403); res.end('forbidden'); return; }
  fs.stat(file, (stErr, st) => {
    if (stErr || !st.isFile()) { res.writeHead(404); res.end('not found'); return; }
    const etag = makeEtag(st);
    const headers = {
      'Content-Type': MIME[path.extname(file)] || 'text/javascript; charset=utf-8',
      'Cache-Control': 'no-cache, must-revalidate',
      'ETag': etag,
    };
    if (req.headers['if-none-match'] === etag) { res.writeHead(304, headers); res.end(); return; }
    fs.readFile(file, (err, buf) => {
      if (err) { res.writeHead(404); res.end('not found'); return; }
      res.writeHead(200, headers);
      res.end(req.method === 'HEAD' ? undefined : buf);
    });
  });
}

/** 插件 → 前端 的事件流（SSE） */
function servePluginEvents(req, res) {
  res.writeHead(200, { 'Content-Type': 'text/event-stream; charset=utf-8', 'Cache-Control': 'no-cache', 'Connection': 'keep-alive', 'Access-Control-Allow-Origin': '*' });
  res.write(': connected\n\n');
  const onEvent = (e) => { try { res.write(`data: ${JSON.stringify(e)}\n\n`); } catch { /* ignore */ } };
  host.bus.on('event', onEvent);
  const ping = setInterval(() => { try { res.write(': ping\n\n'); } catch { /* ignore */ } }, 20000);
  req.on('close', () => { host.bus.off('event', onEvent); clearInterval(ping); });
}

/** 表单 → 前端 的事件流（SSE）：新表单到达即推 form-incoming */
function serveFormEvents(req, res) {
  res.writeHead(200, {
    'Content-Type': 'text/event-stream; charset=utf-8',
    'Cache-Control': 'no-cache', 'Connection': 'keep-alive',
    'Access-Control-Allow-Origin': '*',
  });
  res.write(': connected\n\n');
  const onForm = (f) => { try { res.write(`data: ${JSON.stringify(f)}\n\n`); } catch { /* ignore */ } };
  formsSvc.on(onForm);
  const ping = setInterval(() => { try { res.write(': ping\n\n'); } catch { /* ignore */ } }, 20000);
  req.on('close', () => { formsSvc.off(onForm); clearInterval(ping); });
}

const LOG = process.env.QA_LOG === '1';

// 进程级兜底：Node 15+ 对未捕获的 Promise 拒绝默认直接退出——本地工具
// 服务被一个插件/SSE/请求路径的异步异常静默杀死后，前端转离线，调试
// 面板「无法推进、取不到变量」，且无任何日志线索。这里改为记录+存活。
const ERR_LOG = path.join(__dirname, '..', 'data', 'server-error.log');
function logFatal(kind, err) {
  const line = `[${new Date().toISOString()}] ${kind}: ${err && err.stack ? err.stack : err}
`;
  try { fs.appendFileSync(ERR_LOG, line); } catch { }
  console.error(line.trim());
}
process.on('unhandledRejection', (reason) => logFatal('unhandledRejection', reason));
process.on('uncaughtException', (err) => logFatal('uncaughtException', err));

const server = http.createServer(async (req, res) => {
  const startedAt = Date.now();
  if (LOG) res.on('finish', () => console.log(`[Q_A] ${req.method} ${req.url} → ${res.statusCode} (${Date.now() - startedAt}ms)`));

  const url = new URL(req.url, `http://${req.headers.host || 'localhost'}`);
  const pathname = decodeURIComponent(url.pathname);

  // ---- 插件事件流（SSE）与资源 ----
  if (pathname === '/api/v1/plugins/events') { servePluginEvents(req, res); return; }
  if (pathname === '/api/v1/forms/events') { serveFormEvents(req, res); return; }
  let pm = /^\/api\/v1\/plugins\/assets\/([^/]+)\/(.+)$/.exec(pathname);
  if (pm) { servePluginFile(req, res, decodeURIComponent(pm[1]), pm[2]); return; }

  // ---- CORS 预检 ----
  if (req.method === 'OPTIONS') {
    res.writeHead(204, {
      'Access-Control-Allow-Origin': '*',
      'Access-Control-Allow-Methods': 'GET, HEAD, POST, OPTIONS',
      'Access-Control-Allow-Headers': 'Content-Type, Accept',
      'Access-Control-Max-Age': '86400',
    });
    res.end();
    return;
  }

  // ---- API ----
  if (pathname.startsWith('/api/')) {
    const isHead = req.method === 'HEAD';
    if (req.method !== 'GET' && !isHead && req.method !== 'POST') {
      sendJSON(res, 405, { ok: false, error: 'method not allowed' }, false, req);
      return;
    }
    try {
      let result;
      if (req.method === 'POST') {
        const body = await readBody(req);
        let payload = {};
        try { payload = body ? JSON.parse(body) : {}; } catch { payload = { text: body }; }
        result = await routes.POST(pathname + url.search, payload);
      } else {
        result = await routes.GET(pathname + url.search);
      }
      sendJSON(res, 200, { ok: true, data: result }, isHead, req);
    } catch (e) {
      const code = (typeof e.code === 'number' && e.code >= 400 && e.code < 600) ? e.code : 500;
      sendJSON(res, code, { ok: false, error: e.message || 'internal error', payload: e.payload }, isHead, req);
    }
    return;
  }

  // ---- 静态文件 ----
  // 归一化后限定在 WEB_ROOT 之内（带分隔符匹配，避免 web-evil 之类的前缀绕过）
  const filePath = path.normalize(path.join(WEB_ROOT, pathname === '/' ? 'index.html' : pathname));
  if (filePath !== WEB_ROOT && !filePath.startsWith(WEB_ROOT + path.sep)) {
    res.writeHead(403); res.end('forbidden'); return;
  }
  fs.stat(filePath, (stErr, st) => {
    if (stErr || !st.isFile()) {
      // SPA 回退
      const idxPath = path.join(WEB_ROOT, 'index.html');
      fs.readFile(idxPath, (e2, b2) => {
        if (e2) { res.writeHead(404); res.end('not found'); return; }
        res.writeHead(200, { 'Content-Type': MIME['.html'], 'Cache-Control': 'no-cache, must-revalidate' });
        res.end(req.method === 'HEAD' ? undefined : b2);
      });
      return;
    }
    // 本地工具禁止浏览器启发式缓存：no-cache + must-revalidate + ETag，
    // 升级包后必校验并立即拿到新 JS/CSS，未变更时走 304 省去重复读盘与传输。
    const etag = makeEtag(st);
    const ext = path.extname(filePath);
    const headers = {
      'Content-Type': MIME[ext] || 'application/octet-stream',
      'Cache-Control': 'no-cache, must-revalidate',
      'ETag': etag,
      'Vary': 'Accept-Encoding',
    };
    if (req.headers['if-none-match'] === etag) { res.writeHead(304, headers); res.end(); return; }
    fs.readFile(filePath, (err, buf) => {
      if (err) { res.writeHead(404); res.end('not found'); return; }
      let out = buf;
      if (buf.length >= 2048 && acceptsGzip(req) && /^(\.js|\.css|\.html|\.json|\.svg)$/i.test(ext)) {
        try {
          out = zlib.gzipSync(buf, { level: 4 });
          headers['Content-Encoding'] = 'gzip';
        } catch { out = buf; }
      }
      headers['Content-Length'] = out.length;
      res.writeHead(200, headers);
      res.end(req.method === 'HEAD' ? undefined : out);
    });
  });
});

// 动态端口：显式 PORT 严格绑定；未设时从 3789 起顺延探测空闲端口（最多 +20）。
// 实际端口写入 data/server-port.txt 供启动脚本/外部工具读取。
const PORT_FILE = path.join(__dirname, '..', 'data', 'server-port.txt');
const PID_FILE = path.join(__dirname, '..', 'data', 'server-pid.txt');
const STRICT_PORT = !!process.env.PORT;
let attempt = 0;
server.once('listening', () => {
  const bound = server.address().port;
  console.log(`[Q_A Console] server listening on http://localhost:${bound}`);
  console.log(`[Q_A Console] kernel mode: ${adapter.mode}${LOG ? ' · request log on' : ''}`);
  try { fs.mkdirSync(path.dirname(PORT_FILE), { recursive: true }); fs.writeFileSync(PORT_FILE, String(bound)); } catch { }
  try { fs.writeFileSync(PID_FILE, String(process.pid)); } catch { }
  // 沙盒插件惰性激活——此处主动激活，使其内部的 dbg daemon 预热/保活定时器
  // 在服务启动时即开始跑，而非等用户首次调用。
  // 必须 setImmediate：activate 会 require 插件、读沙盒元数据（同步 fs），
  // 放在 listening 回调里执行会把「端口已可连」到「真能应答」之间拉出空窗，
  // 前端探活正好落进去就判 OFFLINE。让 HTTP 先能服务，再激活。
  setImmediate(() => {
    try { host.activate('sandbox'); } catch (e) { console.log('[Q_A Console] sandbox prewarm unavailable:', e.message); }
    // 内核预热：kbase.list 是首屏唯一要被内核"真算"一次的清单接口（冷实例
    // 上要扫全部 KRS 单元）。以前它由用户第一次点「知识库」触发，于是首屏
    // 那一跳承担了全部冷成本，看起来就是「后端卡住、取不到数据」。
    // 这里在端口已可连之后延迟 2s 发一次：既不影响首屏自己的请求（交换目录
    // 是串行认领的），又能让后续轮询命中已热的缓存。失败静默。
    setTimeout(() => {
      if (adapter.mode !== 'service') return;
      adapter.serviceCall('kbase.list', {})
        .then((r) => {
          console.log('[Q_A Console] kbase.list warm: ok=%s', !!(r && r.ok));
          if (typeof adapter._getKbaseDirsMap === 'function') adapter._getKbaseDirsMap().catch(() => { });
        })
        .catch(() => { });
    }, 350).unref();
  });
});
function listen() {
  const p = PORT + attempt;
  server.once('error', (e) => {
    if (e.code === 'EADDRINUSE' && !STRICT_PORT && attempt < 20) {
      console.log(`[Q_A Console] port ${p} in use, trying ${p + 1}…`);
      attempt++; listen();
    } else { throw e; }
  });
  server.listen(p);
}
listen();

// 优雅关闭（Ctrl+C 时释放端口，避免下次启动 EADDRINUSE）
for (const sig of ['SIGINT', 'SIGTERM']) {
  process.on(sig, () => {
    console.log(`\n[Q_A Console] ${sig} 收到，正在关闭…`);
    server.close(() => process.exit(0));
    setTimeout(() => process.exit(0), 1500).unref();
  });
}
