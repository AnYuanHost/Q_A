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

const STABLE_ID_Q = 786463;   // Legacy 0xC001F; 0-based Epi_Concepts_KRS (65791) SI = 31
const OF_TYPE_Q = 786462;     // Legacy 0xC001E; 0-based Epi_Concepts_KRS (65791) SI = 30
const EPI_CONCEPTS_UID = 65791;
const KRS_BASE_UID = 65536;

function isStableIdPair(rec, p) {
    if (!p) return false;
    if (p.q === STABLE_ID_Q) return true;
    if (Number(p.qKrs) === EPI_CONCEPTS_UID && Number(p.qTarget) === 31) return true;
    if (Number(rec && rec.entry) === EPI_CONCEPTS_UID && p.q === 31) return true;
    return false;
}

function isOfTypePair(rec, p) {
    if (!p) return false;
    if (p.q === OF_TYPE_Q) return true;
    if (Number(p.qKrs) === EPI_CONCEPTS_UID && Number(p.qTarget) === 30) return true;
    if (Number(rec && rec.entry) === EPI_CONCEPTS_UID && p.q === 30) return true;
    return false;
}

function canonicalQualKey(hostEntry, p) {
    if (p && p.qKrs != null && p.qTarget != null) {
        const qe = Number(p.qKrs) === KRS_BASE_UID ? '2' : String(p.qKrs);
        return qe + ':' + p.qTarget;
    }
    if (p && Number(p.q) >= 0x10000) return '2:' + p.q;
    return String(hostEntry) + ':' + (p ? p.q : 0);
}

function canonicalMatTarget(hostEntry, m) {
    if (m && m.refKrs != null && m.refSi != null) {
        const te = Number(m.refKrs) === KRS_BASE_UID ? '2' : String(m.refKrs);
        return { key: te + ':' + m.refSi, si: Number(m.refSi), entry: te };
    }
    const v = m ? Number(m.v) : 0;
    if (v >= 0x10000) return { key: '2:' + v, si: v, entry: '2' };
    return { key: String(hostEntry) + ':' + v, si: v, entry: String(hostEntry) };
}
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
        const objects = {};
        const idx = { bySi: {}, byStableId: {}, byType: {}, byQuality: {}, incoming: {} };
        const indexRec = (key, rec) => {
            objects[key] = rec;
            if (rec.si >= 0x10000 || !idx.bySi[rec.si]) {
                idx.bySi[rec.si] = key;
            }
            for (const p of (rec.pairs || [])) {
                const m = p.m || {};
                const qKey = canonicalQualKey(rec.entry, p);
                if (!idx.byQuality[qKey]) idx.byQuality[qKey] = [];
                idx.byQuality[qKey].push(key);
                const legacyQ = (p.qKrs != null && Number(p.qKrs) === KRS_BASE_UID) ? p.qTarget : p.q;
                if (legacyQ != null && String(legacyQ) !== qKey) {
                    if (!idx.byQuality[legacyQ]) idx.byQuality[legacyQ] = [];
                    idx.byQuality[legacyQ].push(key);
                }
                if (m.t === 'bytes' || m.t === 'text') {
                    if (isStableIdPair(rec, p) && m.v) {
                        const sid = (m.t === 'bytes'
                            ? Buffer.from(String(m.v), 'base64').toString('utf8')
                            : String(m.v)).replace(/\0+$/, '').trim();
                        if (sid) {
                            rec.stableId = sid;
                            idx.byStableId[sid] = key;
                        }
                    }
                } else if (m.t === 'si' || m.t === 'xref') {
                    const tgt = canonicalMatTarget(rec.entry, m);
                    if (isOfTypePair(rec, p)) {
                        rec.type = tgt.si;
                        rec.typeKey = tgt.key;
                        if (!idx.byType[tgt.key]) idx.byType[tgt.key] = [];
                        idx.byType[tgt.key].push(key);
                        if (!idx.byType[tgt.si]) idx.byType[tgt.si] = [];
                        idx.byType[tgt.si].push(key);
                    }
                    if (!idx.incoming[tgt.key]) idx.incoming[tgt.key] = [];
                    idx.incoming[tgt.key].push({ host: key, q: p.q, qKey });
                    if (String(tgt.si) !== tgt.key) {
                        if (!idx.incoming[tgt.si]) idx.incoming[tgt.si] = [];
                        idx.incoming[tgt.si].push({ host: key, q: p.q, qKey });
                    }
                }
            }
        };

        // 优先直接从磁盘 merged.txt/<SI>.txt 索引构建（~200ms 零 IPC 阻塞），
        // 仅对无本地目录的挂载库回退 kbase.objects / kbase.object IPC。
        const diskIdx = typeof adapter._ensureDiskSiIndex === 'function'
            ? await adapter._ensureDiskSiIndex() : null;
        const dirsMap = typeof adapter._getKbaseDirsMap === 'function'
            ? await adapter._getKbaseDirsMap() : new Map();

        const todo = [];   // {entry,context,si,name,size} — 仅磁盘未命中的兜底队列
        let read = 0;
        let expectedTotal = 0;
        for (const b of rows) {
            if (!b.mounted || b.context == null) continue;
            ctxEntry[b.context] = b.id;
            const dir = b.dir || dirsMap.get(Number(b.id)) || (Number(b.id) === 2 ? 'KRS_Base' : path.basename(b.folder || b.path || ''));
            libraries.push({
                id: b.id, context: b.context, name: b.name,
                depends: b.depends || [], objects: b.objects || 0,
                revision: libRevision(dir || b.folder || b.path),
            });
            const diskObjs = (diskIdx && dir && typeof adapter._buildDiskSemanticRecords === 'function')
                ? await adapter._buildDiskSemanticRecords(dir, Number(b.context), b.id)
                : null;
            if (diskObjs && diskObjs.length > 0) {
                expectedTotal += diskObjs.length;
                for (const rec of diskObjs) {
                    indexRec(b.id + ':' + rec.si, rec);
                    read++;
                }
                continue;
            }
            const r = await svc.call('kbase.objects',
                { context: Number(b.context) }, { timeoutMs: 12000 });
            const objs = (r && r.ok && r.payload) || [];
            for (const o of objs) {
                if (!o || o.si == null) continue;
                expectedTotal++;
                todo.push({
                    entry: b.id, context: Number(b.context),
                    si: o.si, name: o.name || null, size: o.size || 0,
                });
            }
        }

        SEM.progress = { done: read, total: expectedTotal, startedAt };
        let failStreak = 0;

        for (let i = 0; i < todo.length; i += BATCH) {
            const batch = todo.slice(i, i + BATCH);
            await Promise.all(batch.map(async (it) => {
                const key = it.entry + ':' + it.si;
                try {
                    const r = await svc.call('kbase.object',
                        { context: it.context, si: it.si }, { timeoutMs: 10000, raw: true });
                    if (!r || !r.ok) throw new Error((r && r.err) || 'read_failed');
                    const pairs = Array.isArray(r.payload && r.payload.pairs)
                        ? svc.kbaseObjectToWire(r.payload).pairs : [];
                    indexRec(key, {
                        si: it.si, entry: it.entry, context: it.context,
                        name: it.name, size: it.size, pairs,
                    });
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
            completeness: read >= expectedTotal ? 'complete' : 'partial',
            consistency: 'paged-no-txn',
            missing: Math.max(0, expectedTotal - read),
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
    ensureBuild();
    const e = new Error('语义快照尚未就绪' +
        (SEM.progress ? `（构建中 ${SEM.progress.done}/${SEM.progress.total}）` : ''));
    e.code = 503;
    e.payload = meta();
    throw e;
}

function nameOf(snap, siOrKey) {
    if (siOrKey != null && snap.objects[siOrKey]) {
        return snap.objects[siOrKey].name || null;
    }
    const k = snap.indexes.bySi[siOrKey];
    const o = k && snap.objects[k];
    return (o && o.name) || null;
}

function resolveTargetKey(snap, hostEntry, m) {
    const tgt = canonicalMatTarget(hostEntry, m);
    if (snap.objects[tgt.key]) return tgt.key;
    return snap.indexes.bySi[tgt.si] || null;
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
        const qKey = canonicalQualKey(o.entry, p);
        const out = { q: p.q, qKey, qualityName: nameOf(snap, qKey) || nameOf(snap, p.q), m };
        if (p.qKrs != null) { out.qKrs = p.qKrs; out.qTarget = p.qTarget; }
        if (m.t === 'si' || m.t === 'xref') {
            out.targetKey = resolveTargetKey(snap, o.entry, m);
            out.targetName = (out.targetKey && nameOf(snap, out.targetKey)) || nameOf(snap, m.v);
            if (!out.targetKey) out.unresolved = true;   // 引用未解析
        }
        return out;
    });
    return {
        snapshotId: snap.snapshotId, completeness: snap.completeness,
        si: o.si, entry: o.entry, context: o.context,
        name: o.name, stableId: o.stableId || null, type: o.type || null,
        typeKey: o.typeKey || null,
        pairs,
    };
}

/** findIncoming：区分质性引用（byQuality）与质料引用（incoming） */
function incoming(si) {
    const snap = snapOrThrow();
    const lookup = String(si).includes(':') ? String(si) : Number(si);
    const mats = (snap.indexes.incoming[lookup] || []).map((r) => ({
        host: r.host, hostName: snap.objects[r.host] && snap.objects[r.host].name,
        q: r.q, qualityName: nameOf(snap, r.qKey || r.q),
    }));
    const quses = (snap.indexes.byQuality[lookup] || []).map((k) => ({
        host: k, hostName: snap.objects[k] && snap.objects[k].name,
    }));
    return {
        snapshotId: snap.snapshotId, si: lookup,
        name: nameOf(snap, lookup),
        asMaterial: mats,        // 谁把它作质料（"谁引用了它"，不推断方向语义）
        asQuality: quses,        // 谁把它作质性（对象作质性的使用点）
    };
}

/** findQualityUses：以该对象作质性的宿主清单 */
function qualityUses(q) {
    const snap = snapOrThrow();
    const lookup = String(q).includes(':') ? String(q) : Number(q);
    return {
        snapshotId: snap.snapshotId, quality: lookup, qualityName: nameOf(snap, lookup),
        hosts: (snap.indexes.byQuality[lookup] || []).map((k) => ({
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
            key: cur.k, si: o.si, entry: o.entry, name: o.name,
            stableId: o.stableId || null, depth: cur.d, path: cur.path,
        });
        if (cur.d >= maxDepth) continue;
        for (const p of o.pairs) {
            const m = p.m || {};
            if (m.t !== 'si' && m.t !== 'xref') continue;
            const tk = resolveTargetKey(snap, o.entry, m);
            const qKey = canonicalQualKey(o.entry, p);
            const toSi = m.refSi != null ? m.refSi : m.v;
            edges.push({
                from: cur.k, q: p.q, qualityName: nameOf(snap, qKey) || nameOf(snap, p.q),
                to: tk || null, toSi, toName: (tk && nameOf(snap, tk)) || nameOf(snap, toSi),
                unresolved: !tk,
            });
            if (tk && !visited.has(tk)) {
                visited.add(tk);
                queue.push({
                    k: tk, d: cur.d + 1,
                    path: cur.path.concat([{ q: p.q, si: toSi, to: tk }]),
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
