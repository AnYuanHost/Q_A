// -*- coding: utf-8 -*-
/* 完整语义快照（设计 Doc/项目资料/意向性认识论知识库群-扩展设计方案.md §7）。
 *
 * 与 KB_SNAP 摘要快照互补：本模块把每个挂载语境的全部对象 pairs
 * 一次读入内存，之后对象详情、质性语义、反向引用、证据路径遍历全部
 * 在快照内完成，零追加内核请求。
 *
 * 结构（对齐设计 §7.2，按当前协议能力收敛）：
 *   snapshotId / createdAt / completeness(complete|partial|stale)
 *   libraries[{id,context,name,depends,objects,revision}]
 *   objects:  'entry:si' -> {si,entry,context,name,stableId,type,pairs:[{q,m:{t,v}}]}
 *   indexes:  bySi / byStableId / byType / byQuality / incoming
 *
 * 一致性说明（§7.3）：内核尚无修订号机制；daemon 单写者下构建期间发生
 * 的写入不保证纳入本轮——用 snapshotId+createdAt 标一致性边界，
 * libraryRevisions 记录 merged.txt mtime 作修订线索而非版本保证。
 * 构建为串行分页（daemon 本身串行），失败保留上一份快照并标 stale。
 */
'use strict';
const fs = require('fs');
const path = require('path');

const STABLE_ID_Q = 786463;   // B0 epi:q:stable-id
const OF_TYPE_Q = 786462;     // B0 epi:q:of-type
const BATCH = 4;              // 并发页大小（daemon 串行，小批+批间让步避免饿死前台请求）
const FAIL_ABORT = 12;        // 连续失败阈值：daemon 可能已死，放弃本轮
const REBUILD_MS = 10 * 60 * 1000;  // 常规重建间隔 10min

const SEM = {
    snap: null,          // 已发布快照
    building: null,      // 构建中 Promise
    dirty: true,         // 写入失效标记
    progress: null,      // {done,total,context,startedAt}
    lastError: null,
    lastBuildMs: 0,
};

function krsDir() {
    return process.env.KRS_DIR || path.resolve(__dirname, '..', '..', '..', 'KRS');
}

/* merged.txt mtime → 修订线索（非事务版本，仅作诊断线索） */
function libRevision(folder) {
    try {
        const p = path.join(krsDir(), path.basename(folder || ''), 'merged.txt');
        return fs.statSync(p).mtimeMs;
    } catch { return null; }
}

async function buildSemantic() {
    if (SEM.building) return SEM.building;
    SEM.building = (async () => {
        const svc = require('./service-exchange');
        const adapter = require('./kernel-adapter');
        const startedAt = Date.now();
        const lr = adapter.mode === 'service'
            ? await adapter.serviceCall('kbase.list', {})
            : await svc.call('kbase.list', {}, { timeoutMs: 8000 });
        const rows = (lr && lr.ok && lr.payload) || [];
        if (!rows.length) throw new Error('empty kbase.list');

        const libraries = [];
        const ctxEntry = {};           // context -> 登记 entry
        const todo = [];   // {entry,context,si,name,size}
        for (const b of rows) {
            if (!b.mounted || b.context == null) continue;
            ctxEntry[b.context] = b.id;
            libraries.push({
                id: b.id, context: b.context, name: b.name,
                depends: b.depends || [], objects: b.objects || 0,
                revision: libRevision(b.folder || b.path),
            });
            const r = await svc.call('kbase.objects',
                { context: Number(b.context) }, { timeoutMs: 12000 });
            const objs = (r && r.ok && r.payload) || [];
            for (const o of objs) {
                if (!o || o.si == null) continue;
                todo.push({
                    entry: b.id, context: Number(b.context),
                    si: o.si, name: o.name || null, size: o.size || 0,
                });
            }
        }

        const objects = {};
        const idx = { bySi: {}, byStableId: {}, byType: {}, byQuality: {}, incoming: {} };
        SEM.progress = { done: 0, total: todo.length, startedAt };
        let failStreak = 0;
        let read = 0;

        for (let i = 0; i < todo.length; i += BATCH) {
            const batch = todo.slice(i, i + BATCH);
            await Promise.all(batch.map(async (it) => {
                const key = it.entry + ':' + it.si;
                try {
                    // raw：bytes 质料保 Buffer → base64，与 getKBaseObject 契约一致
                    const r = await svc.call('kbase.object',
                        { context: it.context, si: it.si }, { timeoutMs: 10000, raw: true });
                    if (!r || !r.ok) throw new Error((r && r.err) || 'read_failed');
                    const pairs = Array.isArray(r.payload && r.payload.pairs)
                        ? svc.kbaseObjectToWire(r.payload).pairs : [];
                    const rec = {
                        si: it.si, entry: it.entry, context: it.context,
                        name: it.name, size: it.size, pairs,
                    };
                    objects[key] = rec;
                    idx.bySi[it.si] = key;
                    for (const p of pairs) {
                        const m = p.m || {};
                        if (!idx.byQuality[p.q]) idx.byQuality[p.q] = [];
                        idx.byQuality[p.q].push(key);
                        if (m.t === 'bytes' || m.t === 'text') {
                            if (p.q === STABLE_ID_Q && m.v) {
                                const sid = (m.t === 'bytes'
                                    ? Buffer.from(String(m.v), 'base64').toString('utf8')
                                    : String(m.v)).replace(/\0+$/, '').trim();
                                if (sid) {
                                    rec.stableId = sid;
                                    idx.byStableId[sid] = key;
                                }
                            }
                        } else if (m.t === 'si' || m.t === 'xref') {
                            if (p.q === OF_TYPE_Q) {
                                rec.type = m.v;
                                if (!idx.byType[m.v]) idx.byType[m.v] = [];
                                idx.byType[m.v].push(key);
                            }
                            if (!idx.incoming[m.v]) idx.incoming[m.v] = [];
                            idx.incoming[m.v].push({ host: key, q: p.q });
                        }
                    }
                    read++; failStreak = 0;
                } catch (e) {
                    failStreak++;
                    if (failStreak >= FAIL_ABORT) throw e;
                } finally { SEM.progress.done++; }
            }));
            if (i + BATCH < todo.length) {
                await new Promise((r) => setTimeout(r, 12));
            }
        }

        const snap = {
            schemaVersion: 1,
            snapshotId: 'sem-' + startedAt.toString(36),
            createdAt: startedAt,
            buildMs: Date.now() - startedAt,
            completeness: read >= todo.length ? 'complete' : 'partial',
            consistency: 'paged-no-txn',
            missing: todo.length - read,
            libraries,
            ctxEntry,
            objects,
            indexes: idx,
        };
        SEM.snap = snap;
        SEM.dirty = false;
        SEM.lastBuildMs = snap.buildMs;
        SEM.lastError = snap.missing ? read + '/' + todo.length : null;
        return snap;
    })().finally(() => { SEM.building = null; SEM.progress = null; });
    return SEM.building;
}

/** 需要构建/重建时启动（不等待完成） */
function ensureBuild() {
    if (SEM.building) return;
    const fresh = SEM.snap && !SEM.dirty &&
        (Date.now() - SEM.snap.createdAt) < REBUILD_MS;
    if (!fresh) buildSemantic().catch((e) => {
        SEM.lastError = String((e && e.message) || e);
        if (SEM.snap) SEM.snap.completeness = 'stale'; // 保留旧快照并标记
    });
}

function markDirty() { SEM.dirty = true; }

/** 当前已发布快照（可能为 null） */
function snap() { return SEM.snap; }

/* ---------------- 算子（§7.5） ---------------- */

function meta() {
    const s = SEM.snap;
    return {
        snapshotId: s ? s.snapshotId : null,
        createdAt: s ? s.createdAt : null,
        buildMs: s ? s.buildMs : null,
        completeness: s ? s.completeness : 'none',
        consistency: s ? s.consistency : null,
        objects: s ? Object.keys(s.objects).length : 0,
        libraries: s ? s.libraries.length : 0,
        missing: s ? s.missing : null,
        dirty: SEM.dirty,
        building: !!SEM.building,
        progress: SEM.progress,
        lastError: SEM.lastError,
    };
}

function snapOrThrow() {
    if (SEM.snap) return SEM.snap;
    const e = new Error('语义快照尚未就绪' +
        (SEM.progress ? `（构建中 ${SEM.progress.done}/${SEM.progress.total}）` : ''));
    e.code = 503;
    e.payload = meta();
    throw e;
}

function nameOf(snap, si) {
    const k = snap.indexes.bySi[si];
    const o = k && snap.objects[k];
    return (o && o.name) || null;
}

/** 对象详情：pairs + 质性/质料名解析（快照内完成） */
function objectDetail(key) {
    const snap = snapOrThrow();
    let o = snap.objects[key];
    if (!o && snap.indexes.byStableId[key]) o = snap.objects[snap.indexes.byStableId[key]];
    if (!o && snap.indexes.bySi[key]) o = snap.objects[snap.indexes.bySi[key]];
    if (!o) { const e = new Error('本快照未包含对象 ' + key); e.code = 404; throw e; }
    const pairs = o.pairs.map((p) => {
        const m = p.m || {};
        const out = { q: p.q, qualityName: nameOf(snap, p.q), m };
        if (m.t === 'si' || m.t === 'xref') {
            out.targetKey = snap.indexes.bySi[m.v] || null;
            out.targetName = nameOf(snap, m.v);
            if (!out.targetKey) out.unresolved = true;   // 引用未解析
        }
        return out;
    });
    return {
        snapshotId: snap.snapshotId, completeness: snap.completeness,
        si: o.si, entry: o.entry, context: o.context,
        name: o.name, stableId: o.stableId || null, type: o.type || null,
        pairs,
    };
}

/** findIncoming：区分质性引用（byQuality）与质料引用（incoming） */
function incoming(si) {
    const snap = snapOrThrow();
    si = Number(si);
    const mats = (snap.indexes.incoming[si] || []).map((r) => ({
        host: r.host, hostName: snap.objects[r.host] && snap.objects[r.host].name,
        q: r.q, qualityName: nameOf(snap, r.q),
    }));
    const quses = (snap.indexes.byQuality[si] || []).map((k) => ({
        host: k, hostName: snap.objects[k] && snap.objects[k].name,
    }));
    return {
        snapshotId: snap.snapshotId, si,
        name: nameOf(snap, si),
        asMaterial: mats,        // 谁把它作质料（"谁引用了它"，不推断方向语义）
        asQuality: quses,        // 谁把它作质性（对象作质性的使用点）
    };
}

/** findQualityUses：以该对象作质性的宿主清单 */
function qualityUses(q) {
    const snap = snapOrThrow();
    q = Number(q);
    return {
        snapshotId: snap.snapshotId, quality: q, qualityName: nameOf(snap, q),
        hosts: (snap.indexes.byQuality[q] || []).map((k) => ({
            key: k, name: snap.objects[k] && snap.objects[k].name,
        })),
    };
}

/** walk：按预算遍历质料引用图。集合链（首项786528/下一项786530）自然展开。 */
function walk(params) {
    const snap = snapOrThrow();
    const rootKey = params.key
        || (params.si != null && snap.indexes.bySi[params.si])
        || (params.stableId && snap.indexes.byStableId[params.stableId]);
    if (!rootKey || !snap.objects[rootKey]) {
        const e = new Error('本快照未包含遍历根 ' + (params.key || params.si || params.stableId));
        e.code = 404; throw e;
    }
    const maxDepth = Math.min(Number(params.depth) || 4, 12);
    const budget = Math.min(Number(params.budget) || 64, 512);
    const visited = new Set([rootKey]);
    const nodes = [];
    const edges = [];
    const queue = [{ k: rootKey, d: 0, path: [] }];
    let terminal = 'complete';
    while (queue.length) {
        if (nodes.length >= budget) { terminal = 'budget'; break; }
        const cur = queue.shift();
        const o = snap.objects[cur.k];
        nodes.push({
            key: cur.k, si: o.si, name: o.name,
            stableId: o.stableId || null, depth: cur.d, path: cur.path,
        });
        if (cur.d >= maxDepth) continue;
        for (const p of o.pairs) {
            const m = p.m || {};
            if (m.t !== 'si' && m.t !== 'xref') continue;
            const tk = snap.indexes.bySi[m.v];
            edges.push({
                from: cur.k, q: p.q, qualityName: nameOf(snap, p.q),
                to: tk || null, toSi: m.v, toName: nameOf(snap, m.v),
                unresolved: !tk,
            });
            if (tk && !visited.has(tk)) {
                visited.add(tk);
                queue.push({
                    k: tk, d: cur.d + 1,
                    path: cur.path.concat([{ q: p.q, si: m.v }]),
                });
            }
        }
    }
    return {
        snapshotId: snap.snapshotId, root: rootKey,
        depth: maxDepth, budget, terminal,
        nodes, edges,
        nodeCount: nodes.length, edgeCount: edges.length,
    };
}

module.exports = {
    buildSemantic, ensureBuild, markDirty, meta, snap,
    objectDetail, incoming, qualityUses, walk,
};
