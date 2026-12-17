# -*- coding: utf-8 -*-
"""依赖判定 + 连接信息对象构建（权威磁盘档案 + 实时对象 refs + 目标映射槽）。

两类依赖（满足任一即视为依赖）：
  1. 意向性依赖：本库意向性对象的引用（refs）精确落在其他知识库独占 SI。
  2. 脚本语言依赖：本库已归档解决方案（.lan）节点映射名命中了其他库权威归属方案名
     （即使用了其他知识库提供的映射；归属裁决与前端 solutionOwnerTable 同口径）。

落位：每个库一个「连接信息」对象（ConnInfo）：
  - q=66170（意向性依赖类型）/ q=66171（脚本语言依赖类型）：质料为 Bool(true)；
    不满足则不写该槽（已有旧槽则移除）——读取时缺槽即默认 false（兼容 kb_depend_verify.py）。
  - q=IntentionalDependencyTargets / q=ScriptLanguageDependencyTargets：
    写入 UTF-8 JSON `{"<targetEntry>": count, ...}`（空则移除），使每个库的连接信息
    意向性对象直接携带完整的目标知识库依赖边与计数，前端可直接从意向性对象解析。

用法：
  python -X utf8 tools/kb_depend_audit.py            判定并打印
  python -X utf8 tools/kb_depend_audit.py --apply     同步写连接信息对象并落盘 merged.txt
"""
import collections
import contextlib
import io
import json
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KRS_DIR = os.path.join(ROOT, 'KRS')
SRC = os.path.join(KRS_DIR, 'Data', 'KRS_Solution')

T_INTENT = 66170
T_SCRIPT = 66171
Q_ZH = 786464
Q_DOC = 786466
Q_STABLE = 786463
CONN_NAME = 'ConnInfo'
CONN_ZH = '连接信息'
SID_INTENT_TARGETS = 'IntentionalDependencyTargets'
ZH_INTENT_TARGETS = '意向性依赖目标'
SID_SCRIPT_TARGETS = 'ScriptLanguageDependencyTargets'
ZH_SCRIPT_TARGETS = '脚本语言依赖目标'

STATES = ('Tractable', 'Untractable', 'TraUntractable', 'Pending', 'Wait')
MAP_RE = re.compile(r'^([A-Z][A-Za-z0-9_]+)$')

# 与 前端网页/app/server/kernel-adapter.js OWNER_LIB_RANK 严格一致
OWNER_LIB_RANK = {
    'UiFrame_KRS': 10, 'UiRender_KRS': 11, 'ImGuiWidget_KRS': 12,
    'Calc_KRS': 10, 'SubAgent_KRS': 10, 'Assist_KRS': 10, 'Filter_KRS': 10,
    'ImGuiCore_KRS': 20, 'Bootstrap_KRS': 20, 'KRS_Base': 25,
    'Workshop_KRS': 40, 'Calc_Service_KRS': 40,
    'Monitor_KRS': 45,
    'SandboxDebug_KRS': 50,
    'Calc_Debug_KRS': 55, 'Math_Debug_KRS': 55, 'LogicSyllogism_Debug_KRS': 55,
    'Paradigm_Debug_KRS': 55, 'SubAgent_Debug_KRS': 55, 'ImGui_Debug_KRS': 55,
    'Monitor_Debug_KRS': 55, 'UiFrame_Debug_KRS': 55, 'Context_Debug_KRS': 55,
    'Filter_Debug_KRS': 55, 'Assist_Debug_KRS': 55, 'Workshop_Debug_KRS': 55,
    'Service_Debug_KRS': 55, 'ZeroPolling_Debug_KRS': 55,
    'QuestionFlowMaintain_Debug_KRS': 55, 'Constant_Debug_KRS': 55,
    'CategoryService_Debug_KRS': 55,
    'KBEntry_Debug_KRS': 55, 'KBComm_Debug_KRS': 55,
    'KBSync_Debug_KRS': 55, 'KBDepend_Debug_KRS': 55,
    'KBLoadFlow_Debug_KRS': 55, 'KBUnloadFlow_Debug_KRS': 55,
    'KBVersion_Debug_KRS': 55, 'KBPublish_Debug_KRS': 55,
}


def owner_lib_rank(dir_name):
    return OWNER_LIB_RANK.get(dir_name or '', 30)


def dec_si(b):
    mul = (1, 256, 65536, 16777216)
    if not (1 <= len(b) <= 4):
        return None
    base, out = 1, 0
    for i, x in enumerate(b):
        out += x * mul[len(b) - 1 - i] + base - 1
        base *= 256
    return out


def dec_text(b):
    if not b:
        return ''
    raw = b.rstrip(b'\x00')
    try:
        return raw.decode('utf-8').strip()
    except Exception:
        return raw.decode('gbk', 'replace').strip()


def split_elems(buf):
    out, off, n = [], 0, len(buf)
    while off + 4 <= n:
        sz = struct.unpack_from('<I', buf, off)[0]
        off += 4
        if off + sz > n:
            break
        out.append(buf[off:off + sz])
        off += sz
    return out


def iter_disk_objects(kb_dir):
    """直接读取某知识库目录自身的 merged.txt + <SI>.txt（避免段重叠串库）。"""
    d = os.path.join(KRS_DIR, kb_dir)
    if not os.path.isdir(d):
        return
    seen = set()
    mp = os.path.join(d, 'merged.txt')
    if os.path.isfile(mp):
        el = split_elems(open(mp, 'rb').read())
        i = 0
        while i + 1 < len(el):
            if len(el[i + 1]) == 4 and 1 <= len(el[i]) <= 4:
                cnt = struct.unpack_from('<I', el[i + 1])[0]
                if 0 < cnt <= 100000 and i + 2 + cnt * 2 <= len(el):
                    si = dec_si(el[i])
                    pairs = [(dec_si(el[i + 2 + k]), el[i + 3 + k]) for k in range(0, cnt * 2, 2)]
                    if si:
                        seen.add(si)
                        yield si, pairs
                    i += 2 + cnt * 2
                    continue
            i += 1
    for fn in os.listdir(d):
        if fn.endswith('.txt') and fn[:-4].isdigit():
            si = int(fn[:-4])
            if si in seen:
                continue
            el = split_elems(open(os.path.join(d, fn), 'rb').read())
            if len(el) >= 3 and len(el[0]) == 4:
                cnt = struct.unpack_from('<I', el[0])[0]
                pairs = [(dec_si(el[1 + k]), el[2 + k]) for k in range(0, min(cnt * 2, len(el) - 1), 2)]
                yield si, pairs


def disk_solution_hits(kb_dir, valid_stems):
    """扫描某知识库目录自身的方案归档（0x27，优先）与描述单元（0x0c .lan/.pi）。
    返回 {stem_lower: 'archive' | 'descriptor'}。"""
    hits = {}
    for si, pairs in iter_disk_objects(kb_dir):
        if not si:
            continue
        is_archive = False
        arch_name = ''
        descs = []
        for q, m in pairs:
            if q is None:
                continue
            lo = q & 0xFFFF
            if lo == 0x27 or (0x28 <= lo <= 0x2E):
                is_archive = True
            elif lo == 4:
                t = dec_text(m)
                if t:
                    arch_name = t
            elif lo == 2 and dec_si(m) is not None and (dec_si(m) & 0xFFFF) == 0x27:
                is_archive = True
            elif lo == 0x0C:
                t = dec_text(m)
                if re.search(r'\.(lan|pi)$', t, re.I):
                    descs.append(re.sub(r'\.(lan|pi)$', '', t, flags=re.I).lower())
        if is_archive and arch_name and arch_name.lower() in valid_stems:
            hits[arch_name.lower()] = 'archive'
        for st in descs:
            if st in valid_stems and hits.get(st) != 'archive':
                hits[st] = 'descriptor'
    return hits


def parse_65558_dirs():
    """从 KRS/KRS_Base/65558.txt 的 KRIR 记录直接解析 {entry: dir}。"""
    out = {2: 'KRS_Base'}
    p = os.path.join(KRS_DIR, 'KRS_Base', '65558.txt')
    if not os.path.isfile(p):
        return out
    el = split_elems(open(p, 'rb').read())
    stream = None
    for k in range(0, len(el) - 1, 2):
        if dec_si(el[1 + k]) == 65538:
            stream = el[2 + k]
            break
    if not stream or len(stream) < 16:
        return out
    cnt = struct.unpack_from('<I', stream, 0)[0] & 0x7FFFFFFF
    off = 16
    for _ in range(cnt):
        if off + 4 > len(stream):
            break
        s_len = struct.unpack_from('<I', stream, off)[0]
        off += 4
        if off + s_len + 4 > len(stream):
            break
        ent = dec_si(stream[off:off + s_len])
        off += s_len
        k_len = struct.unpack_from('<I', stream, off)[0]
        off += 4
        if off + k_len > len(stream):
            break
        krir = stream[off:off + k_len]
        off += k_len
        if len(krir) >= 8 and krir[:4] == b'KRIR':
            fcnt = struct.unpack_from('<H', krir, 6)[0]
            ko = 8
            for _f in range(fcnt):
                if ko + 5 > len(krir):
                    break
                tag = krir[ko]
                flen = struct.unpack_from('<I', krir, ko + 1)[0]
                ko += 5
                if ko + flen > len(krir):
                    break
                if tag == 2 and ent:
                    fstr = dec_text(krir[ko:ko + flen]).replace('\\', '/').rstrip('/')
                    dname = fstr.split('/')[-1]
                    if dname:
                        out[int(ent)] = dname
                ko += flen
    cat_p = os.path.join(KRS_DIR, 'Data', 'KB_Registry', 'kb_catalog.json')
    if os.path.isfile(cat_p):
        try:
            cat_raw = json.load(open(cat_p, encoding='utf-8'))
            for item in (cat_raw.get('entries') or []):
                if not isinstance(item, dict):
                    continue
                anch = item.get('anchoring') or {}
                uid = int(anch.get('anchorUid') or item.get('anchorUid') or 0)
                art = item.get('artifact') or {}
                fstr = str(art.get('localFolder') or item.get('localFolder') or '').replace('\\', '/').rstrip('/')
                dname = fstr.split('/')[-1] if fstr else str(item.get('kbId') or '')
                if uid and dname:
                    out.setdefault(uid, dname)
        except Exception:
            pass
    return out


def libs_and_dirs():
    dir_by_entry = parse_65558_dirs()
    with contextlib.redirect_stdout(io.StringIO()):
        _, rows, _ = epi.call('kbase.list', {}, verbose=False)
        _, drows, _ = epi.call('kbase.dirs', {}, verbose=False)
    for dr in (drows or []):
        if isinstance(dr, dict) and dr.get('entry') and dr.get('dir'):
            dir_by_entry.setdefault(int(dr['entry']), str(dr['dir']))
    out = []
    for r in (rows or []):
        d = dict(r) if isinstance(r, list) else r
        if not isinstance(d, dict) or not d.get('context'):
            continue
        ent = int(d.get('id') or 0)
        d['dir'] = dir_by_entry.get(ent, '')
        out.append(d)
    return out


def objs(ctx):
    with contextlib.redirect_stdout(io.StringIO()):
        _, rows, _ = epi.call('kbase.objects', {'context': ctx}, verbose=False)
    return [dict(r) if isinstance(r, list) else r for r in (rows or [])]


def obj_detail(ctx, si):
    with contextlib.redirect_stdout(io.StringIO()):
        ok, pay, _ = epi.call('kbase.object', {'context': ctx, 'si': si}, verbose=False)
    return pay if (ok and isinstance(pay, dict)) else {}


def lan_maps(path):
    out = set()
    try:
        txt = open(path, encoding='utf-8-sig', errors='replace').read()
    except Exception:
        return out
    for ln in txt.split('\n'):
        s = ln.strip()
        if not s or s in ('{', '}', '[', ']', '][') or s.startswith('('):
            continue
        if s in STATES:
            continue
        m = MAP_RE.match(s)
        if m:
            out.add(m.group(1))
    return out


def src_maps():
    """返回 {stem_lower: (exact_stem, {映射名...})}。"""
    out = {}
    scan_dirs = [SRC, os.path.join(SRC, 'cases'), os.path.join(KRS_DIR, 'ImGui_KRS', 'examples')]
    if os.path.isdir(KRS_DIR):
        for ent in sorted(os.listdir(KRS_DIR)):
            if ent.endswith('_Debug_KRS'):
                scan_dirs.append(os.path.join(KRS_DIR, ent, 'solutions'))
    for d in scan_dirs:
        if not os.path.isdir(d):
            continue
        for f in os.listdir(d):
            if f.endswith('.lan'):
                st = os.path.splitext(f)[0]
                low = st.lower()
                if low not in out or d.startswith(SRC):
                    out[low] = (st, lan_maps(os.path.join(d, f)))
    return out


def ensure_target_qualities():
    """在系统内核知识库（context=2）确保两个依赖目标映射质性对象存在，返回 (q_intent_targets, q_script_targets)。"""
    found = {}
    for r in objs(2):
        si = r.get('si')
        nm = (r.get('name') or '').strip()
        if nm in (SID_INTENT_TARGETS, ZH_INTENT_TARGETS):
            found['intent'] = si
        elif nm in (SID_SCRIPT_TARGETS, ZH_SCRIPT_TARGETS):
            found['script'] = si
        elif si and si >= 66170:
            det = obj_detail(2, si)
            for p in (det.get('pairs') or []):
                if p.get('q') == Q_STABLE:
                    v = str((p.get('m') or {}).get('v') or '').strip()
                    if v == SID_INTENT_TARGETS:
                        found['intent'] = si
                    elif v == SID_SCRIPT_TARGETS:
                        found['script'] = si

    specs = [
        ('intent', SID_INTENT_TARGETS, ZH_INTENT_TARGETS,
         '连接信息扩展质性：记录本知识库意向性依赖的目标知识库登记项与引用次数（UTF-8 JSON {"<targetEntry>": count}）。'),
        ('script', SID_SCRIPT_TARGETS, ZH_SCRIPT_TARGETS,
         '连接信息扩展质性：记录本知识库脚本语言依赖的目标知识库登记项与映射命中次数（UTF-8 JSON {"<targetEntry>": count}）。'),
    ]
    for key, sid, zh, doc in specs:
        if key in found and found[key]:
            continue
        with contextlib.redirect_stdout(io.StringIO()):
            ok, pay, err = epi.call('kb.obj.create', {'context': 2, 'name': zh}, verbose=False)
        assert ok and isinstance(pay, dict) and pay.get('si'), 'create %s in ctx=2 failed: %s' % (sid, err)
        qsi = int(pay['si'])
        for q, v in ((65540, zh), (Q_STABLE, sid), (Q_ZH, zh), (Q_DOC, doc)):
            with contextlib.redirect_stdout(io.StringIO()):
                epi.call('kb.obj.put', {'context': 2, 'si': qsi, 'quality': q, 'data': v}, verbose=False)
        found[key] = qsi
    return found['intent'], found['script']


def apply_conn(r, cached_objs, q_intent_targets, q_script_targets):
    ctx, entry, kb_dir = r['ctx'], r['entry'], r.get('dir') or ''
    if not entry:
        return 'skip(no-entry)', False
    is_core = (entry == 2)
    lst = cached_objs if cached_objs is not None else objs(ctx)
    si = None
    for x in lst:
        if (x.get('name') or '') in (CONN_NAME, CONN_ZH):
            si = x.get('si')
            break
    new = False
    dirty = False
    if not si:
        req_c = {'context': 2, 'name': CONN_ZH} if is_core else {'entry': entry, 'name': CONN_NAME}
        with contextlib.redirect_stdout(io.StringIO()):
            rr = epi.call('kb.obj.create', req_c, verbose=False)
        if not (rr[0] and (rr[1] or {}).get('si')):
            return 'create-failed:%s' % rr[2], False
        si, new, dirty = int(rr[1]['si']), True, True
        doc = ('连接信息：记录本知识库对外依赖的判定结果。'
               '槽 66170=意向性依赖类型、66171=脚本语言依赖类型，'
               '布尔质料 true 表示满足该依赖；缺槽即不满足。'
               '扩展槽记录意向性/脚本语言依赖目标知识库 entry 与次数 JSON。')
        for q, v in ((Q_STABLE, CONN_NAME), (Q_ZH, CONN_ZH), (Q_DOC, doc),
                     ((si & 0xFFFF0000) + 4, CONN_ZH)):
            req_p = ({'context': 2, 'si': si, 'quality': q, 'data': v}
                     if is_core else {'entry': entry, 'si': si, 'quality': q, 'data': v})
            with contextlib.redirect_stdout(io.StringIO()):
                epi.call('kb.obj.put', req_p, verbose=False)

    det = obj_detail(ctx, si)
    existing_qs = {int(p['q']): p.get('m') for p in (det.get('pairs') or []) if p.get('q') is not None}

    def truthy_m(m):
        if not m:
            return False
        if m.get('t') == 'bool':
            return bool(m.get('v'))
        v = m.get('v')
        if isinstance(v, str) and len(v) == 1:
            return ord(v) != 0
        if isinstance(v, int):
            return v != 0
        return False

    w = []
    for q, ok_flag in ((T_INTENT, r['has_intent']), (T_SCRIPT, r['has_script'])):
        if ok_flag:
            w.append(str(q))
            if not truthy_m(existing_qs.get(q)):
                req_b = ({'context': 2, 'si': si, 'quality': q, 'dataBool': True}
                         if is_core else {'entry': entry, 'si': si, 'quality': q, 'dataBool': True})
                with contextlib.redirect_stdout(io.StringIO()):
                    rr = epi.call('kb.obj.put', req_b, verbose=False)
                if rr[0]:
                    dirty = True
        elif q in existing_qs:
            if is_core:
                with contextlib.redirect_stdout(io.StringIO()):
                    rr = epi.call('kb.obj.put', {'context': 2, 'si': si, 'quality': q, 'dataBool': False}, verbose=False)
                if rr[0]:
                    dirty = True
            else:
                with contextlib.redirect_stdout(io.StringIO()):
                    rr = epi.call('kb.obj.slot.remove', {'entry': entry, 'si': si, 'quality': q}, verbose=False)
                if rr[0]:
                    dirty = True

    for q_tgt, tgt_map in ((q_intent_targets, r.get('intentEntries') or {}),
                           (q_script_targets, r.get('scriptEntries') or {})):
        if not q_tgt:
            continue
        if tgt_map:
            js = json.dumps(tgt_map, ensure_ascii=False, sort_keys=True, separators=(',', ':'))
            cur_v = str((existing_qs.get(q_tgt) or {}).get('v') or '').strip()
            if cur_v != js:
                req_t = ({'context': 2, 'si': si, 'quality': q_tgt, 'data': js}
                         if is_core else {'entry': entry, 'si': si, 'quality': q_tgt, 'data': js})
                with contextlib.redirect_stdout(io.StringIO()):
                    rr = epi.call('kb.obj.put', req_t, verbose=False)
                if rr[0]:
                    dirty = True
        elif q_tgt in existing_qs:
            if is_core:
                with contextlib.redirect_stdout(io.StringIO()):
                    rr = epi.call('kb.obj.put', {'context': 2, 'si': si, 'quality': q_tgt, 'data': ''}, verbose=False)
                if rr[0]:
                    dirty = True
            else:
                with contextlib.redirect_stdout(io.StringIO()):
                    rr = epi.call('kb.obj.slot.remove', {'entry': entry, 'si': si, 'quality': q_tgt}, verbose=False)
                if rr[0]:
                    dirty = True

    # 若 Math_KRS 等库此前磁盘缺 ConnInfo，强制标记 dirty 以触发 resync + merge 落盘
    if not is_core and kb_dir:
        mp = os.path.join(KRS_DIR, kb_dir, 'merged.txt')
        if os.path.isfile(mp):
            buf = open(mp, 'rb').read()
            if b'ConnInfo' not in buf and CONN_ZH.encode('utf-8') not in buf:
                dirty = True

    return 'si=%d%s flags=%s%s' % (
        si, '(new)' if new else '', ','.join(w) or '-', ' [sync]' if dirty else ''), dirty


def main():
    apply_ = '--apply' in sys.argv
    L = libs_and_dirs()
    sm = src_maps()
    valid_stems = set(sm.keys())

    segs = []
    for d in L:
        o = objs(d['context'])
        sis = [x.get('si') for x in o if x.get('si')]
        if not sis:
            continue
        segs.append({
            'base': min(sis) & 0xFFFF0000,
            'max_si': max(sis),
            'ctx': d['context'],
            'name': d.get('name'),
            'entry': d.get('id'),
            'dir': d.get('dir') or '',
            'objs': o,
            'n': len(sis),
        })

    # 精确 SI → 库归属表（段重叠共占时取 size>0 者；仍并列判歧义不计入依赖）
    si_own = collections.defaultdict(list)
    for s in segs:
        for r in s['objs']:
            si = r.get('si')
            if si:
                si_own[si].append((s['ctx'], r.get('size') or 0))
    ctx2lib = {s['ctx']: s for s in segs}

    def owners_of(ref):
        cand = si_own.get(ref) or []
        if not cand:
            return []
        withc = [c for c, sz in cand if sz > 0]
        return list(dict.fromkeys(withc if withc else [c for c, _ in cand]))

    # 方案归属裁决（与前端 solutionOwnerTable 同口径：archive > descriptor -> OWNER_LIB_RANK -> dir 字典序）
    sol_hits_by_stem = collections.defaultdict(list)  # stem_lower -> [(via_rank, lib_rank, dir, ctx)]
    sols_in_lib = collections.defaultdict(set)        # ctx -> {stem_lower}
    for s in segs:
        kb_dir = s['dir']
        if not kb_dir:
            continue
        hits = disk_solution_hits(kb_dir, valid_stems)
        for st_low, via in hits.items():
            via_rank = 0 if via == 'archive' else 1
            sol_hits_by_stem[st_low].append((via_rank, owner_lib_rank(kb_dir), kb_dir, s['ctx']))

    authoritative_owner = {}  # stem_lower -> best_ctx
    for st_low, cands in sol_hits_by_stem.items():
        best = sorted(cands)[0]
        best_ctx = best[3]
        authoritative_owner[st_low] = best_ctx
        sols_in_lib[best_ctx].add(st_low)

    results = []
    objs_by_ctx = {s['ctx']: s['objs'] for s in segs}
    for s in sorted(segs, key=lambda x: (x['base'], x['ctx'])):
        ctx, base = s['ctx'], s['base']

        # 1. 意向性依赖：引用的 SI 精确独占归属其他库
        ih = collections.Counter()
        ih_entries = collections.Counter()
        for r in s['objs']:
            for ref in (r.get('refs') or []):
                if not isinstance(ref, int) or not ref:
                    continue
                own = owners_of(ref)
                if len(own) == 1 and own[0] != ctx:
                    tgt = ctx2lib[own[0]]
                    ih[tgt['name']] += 1
                    ih_entries[str(tgt['entry'])] += 1

        # 2. 脚本语言依赖：本库权威归属方案的 .lan 映射名命中其他库权威归属方案名
        sh = collections.Counter()
        sh_entries = collections.Counter()
        for st_low in sorted(sols_in_lib.get(ctx, ())):
            _, mps = sm.get(st_low, (st_low, set()))
            for mp in mps:
                pctx = authoritative_owner.get(mp.lower())
                if pctx is None or pctx == ctx:
                    continue
                tgt = ctx2lib.get(pctx)
                if tgt:
                    sh[tgt['name']] += 1
                    sh_entries[str(tgt['entry'])] += 1

        results.append({
            'lib': s['name'],
            'entry': s['entry'],
            'ctx': ctx,
            'dir': s['dir'],
            'base': base,
            'max_si': s['max_si'],
            'intent': dict(ih),
            'script': dict(sh),
            'intentEntries': dict(ih_entries),
            'scriptEntries': dict(sh_entries),
            'has_intent': bool(ih),
            'has_script': bool(sh),
        })

    print('%-24s %-5s %-6s %-6s %s' % ('知识库', 'ctx', '意向性', '脚本', '依赖目标'))
    print('-' * 104)
    for r in results:
        tgt = sorted(set(list(r['intent']) + list(r['script'])))
        print('%-24s %-5d %-6s %-6s %s' % (
            str(r['lib'])[:24], r['ctx'],
            'YES' if r['has_intent'] else '-',
            'YES' if r['has_script'] else '-', ', '.join(tgt)[:56]))
    print('-' * 104)
    print('库 %d：意向性 %d / 脚本 %d / 两者皆有 %d' %
          (len(results),
           sum(1 for r in results if r['has_intent']),
           sum(1 for r in results if r['has_script']),
           sum(1 for r in results if r['has_intent'] and r['has_script'])))

    # 输出快照（不含临时 max_si 字段）
    clean_results = [{k: v for k, v in r.items() if k != 'max_si'} for r in results]
    out = os.path.join(ROOT, 'tools', '_kb_depend_result.json')
    with open(out, 'wb') as f:
        f.write((json.dumps(clean_results, ensure_ascii=False, indent=1) + '\n').encode('utf-8'))
    print('结果 -> ' + out)

    pub = os.path.join(ROOT, '前端网页', 'app', 'server', 'data', 'kb_depend.json')
    if os.path.isdir(os.path.dirname(pub)):
        with open(pub, 'wb') as f:
            f.write((json.dumps(clean_results, ensure_ascii=False, indent=1) + '\n').encode('utf-8'))
        print('结果 -> ' + pub)

    if apply_:
        q_it, q_st = ensure_target_qualities()
        print('\n== 写入连接信息对象 (target qualities: intent=%d, script=%d) ==' % (q_it, q_st))
        dirty_libs = []
        for r in results:
            msg, dirty = apply_conn(r, objs_by_ctx.get(r['ctx']), q_it, q_st)
            print('  %-24s %s' % (str(r['lib'])[:24], msg))
            if dirty and r['entry'] != 2:
                dirty_libs.append(r)

        # 对连接信息有变更的库推进 ISID 末端并执行 kbase.merge，确保 ConnInfo 落盘到 merged.txt
        merged_cnt = 0
        for r in dirty_libs:
            ent = r['entry']
            cur_objs = objs(r['ctx'])
            max_si = max((x.get('si') or 0 for x in cur_objs), default=r['max_si'])
            if max_si:
                with contextlib.redirect_stdout(io.StringIO()):
                    epi.call('kb.obj.resync', {'entry': ent, 'endSI': max_si}, verbose=False)
            with contextlib.redirect_stdout(io.StringIO()):
                ok_m, _, err_m = epi.call('kbase.merge', {'entry': ent}, verbose=False)
            if ok_m:
                merged_cnt += 1
            else:
                print('  [WARN] kbase.merge entry=%s (%s) failed: %s' % (ent, r['lib'], err_m))
        print('已持久化合并 ConnInfo 变更库：%d / %d' % (merged_cnt, len(dirty_libs)))

        # 同步更新 tools/kb_conninfo_truth.json，使 kb_depend_verify.py 覆盖全量 88 库
        truth_rows = [
            {
                'lib': r['lib'],
                'ctx': r['ctx'],
                'entry': r['entry'],
                'has_intent': r['has_intent'],
                'has_script': r['has_script'],
            }
            for r in results
        ]
        truth_path = os.path.join(ROOT, 'tools', 'kb_conninfo_truth.json')
        with open(truth_path, 'wb') as f:
            f.write((json.dumps(truth_rows, ensure_ascii=False, indent=1) + '\n').encode('utf-8'))
        print('真值 -> ' + truth_path)


if __name__ == '__main__':
    main()
