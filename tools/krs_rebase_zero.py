# -*- coding: utf-8 -*-
"""Rebase all 177 non-kernel KRS knowledge bases to 0-based compacted SuperIndexes
and synchronously construct/update <LocalSymSI> -> <KRS_SuperIndex, TargetObjectSI>
cross-KB symbol tables while keeping KRS_Base at 0x10000 (anchorUid=65536).

Usage:
  python -X utf8 tools/krs_rebase_zero.py --dry-run
  python -X utf8 tools/krs_rebase_zero.py --apply
  python -X utf8 tools/krs_rebase_zero.py --verify
"""
import argparse
import hashlib
import json
import os
import re
import shutil
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KRS_ROOT = os.path.join(ROOT, "KRS")
CATALOG_PATH = os.path.join(KRS_ROOT, "Data", "KB_Registry", "kb_catalog.json")
DICT_65558_PATH = os.path.join(KRS_ROOT, "KRS_Base", "65558.txt")

KRS_BASE_UID = 65536
KRS_BASE_OFFSET = 0x10000
CROSS_SYM_BASE = 0x01800000
CROSS_SYM_END = 0x01820000
CROSS_SYM_HOOK_Q = 0x8100  # Hook quality on Object 4 (BaseInformation) -> SI(SymTabObjSI)

# Structural relative quality codes used by C++ kernel (IntentionalitySuperIndex / SolutionArchive)
STRUCTURAL_REL_QUALITIES = {
    0, 1, 2, 3, 4,
    5, 6, 7, 8, 9, 10, 11, 12, 13, 15, 19, 21, 22, 25,
    34, 35, 36, 38, 39, 41, 44, 55, 64, 75, 76, 77, 78,
    0x8100, 0x8101, 0x8102,
}

# Known non-SI material qualities in KRS_Base & Epi_Schema_KRS (bool / text / u32 / stream)
NON_SI_GLOBAL_QUALITIES = {
    65538,   # KRS_Base CannedData
    65540,   # KRS_Base ShowStream
    66170,   # T_INTENT (Bool)
    66171,   # T_SCRIPT (Bool)
    66226,   # CategoryDomain (Text)
    66227,   # CategoryConceptScope (JSON Text)
    66228,   # CategoryProvidedServices (JSON Text)
    66229,   # CategoryBoundaryPolicy (JSON Text)
    66230,   # CategoryVerifiedFlag (Bool)
    66232,   # ConnIntentTargets (JSON Text)
    66233,   # ConnScriptTargets (JSON Text)
    786463,  # Epi_Schema StableId (Text)
    786464,  # Epi_Schema DisplayZh (Text)
    786465,  # Epi_Schema DisplayEn (Text)
    786466,  # Epi_Schema Doc / Summary (Text)
}


def si_dec(b: bytes) -> int:
    r, base = 0, 1
    n = len(b)
    for i, byte in enumerate(b):
        r += (byte << ((n - 1 - i) * 8)) + base - 1
        base <<= 8
    return r


def si_enc(n: int) -> bytes:
    mid = int(n)
    if mid < 0:
        raise ValueError(f"Negative SuperIndex: {n}")
    base = 256
    length = 1
    while mid >= base:
        mid = mid + 1 - base
        base <<= 8
        length += 1
    out = bytearray(length)
    for i in range(length):
        base >>= 8
        out[i] = (mid // base) & 0xFF
        mid %= base
    return bytes(out)


def tlv_elem(payload: bytes) -> bytes:
    return struct.pack("<I", len(payload)) + payload


def parse_tlv_elems(buf: bytes):
    off, elems = 0, []
    n = len(buf)
    while off + 4 <= n:
        sz = struct.unpack_from("<I", buf, off)[0]
        off += 4
        if off + sz > n:
            break
        elems.append(buf[off : off + sz])
        off += sz
    return elems


def parse_scatter_obj(path: str):
    elems = parse_tlv_elems(open(path, "rb").read())
    if not elems or len(elems[0]) != 4:
        return []
    cnt = struct.unpack("<I", elems[0])[0]
    return [(elems[i], elems[i + 1]) for i in range(1, min(len(elems) - 1, cnt * 2), 2)]


def serialize_scatter_obj(pairs) -> bytes:
    # Sort pairs strictly by SuperIndex integer value (== SuperIndexLess order!)
    sorted_pairs = sorted(pairs, key=lambda pm: si_dec(pm[0]))
    dedup = []
    for qb, mb in sorted_pairs:
        if dedup and dedup[-1][0] == qb:
            dedup[-1] = (qb, mb)
        else:
            dedup.append((qb, mb))
    chunks = [tlv_elem(struct.pack("<I", len(dedup)))]
    for qb, mb in dedup:
        chunks.append(tlv_elem(qb))
        chunks.append(tlv_elem(mb))
    return b"".join(chunks)


def parse_merged_file(path: str):
    buf = open(path, "rb").read()
    out = {}
    pos = 0
    n = len(buf)
    if n >= 8 and buf[:4] == b"KRSM":
        pos = 8
    while pos + 8 <= n:
        si_sz = struct.unpack_from("<I", buf, pos)[0]
        pos += 4
        if si_sz == 0 or si_sz > 8 or pos + si_sz + 8 > n:
            break
        si_b = buf[pos : pos + si_sz]
        pos += si_sz
        cnt_sz, pair_n = struct.unpack_from("<II", buf, pos)
        if cnt_sz != 4:
            break
        pos += 8
        pairs = []
        ok = True
        for _ in range(pair_n):
            if pos + 4 > n:
                ok = False
                break
            q_sz = struct.unpack_from("<I", buf, pos)[0]
            pos += 4
            if pos + q_sz + 4 > n:
                ok = False
                break
            qb = buf[pos : pos + q_sz]
            pos += q_sz
            m_sz = struct.unpack_from("<I", buf, pos)[0]
            pos += 4
            if pos + m_sz > n:
                ok = False
                break
            mb = buf[pos : pos + m_sz]
            pos += m_sz
            pairs.append((qb, mb))
        if not ok:
            break
        out[si_dec(si_b)] = pairs
    return out


def serialize_merged_objects(obj_map: dict) -> bytes:
    recs = []
    for si in sorted(obj_map.keys()):
        si_b = si_enc(si)
        recs.append(tlv_elem(si_b))
        recs.append(serialize_scatter_obj(obj_map[si]))
    return b"".join(recs)


def encode_sym_target(krs_uid: int, target_obj_si: int) -> bytes:
    """Encode <KRS_SuperIndex, IntentionalityObject_KRS> as standard TLV pair of 2 SuperIndexes."""
    b1 = si_enc(krs_uid)
    b2 = si_enc(target_obj_si)
    return tlv_elem(b1) + tlv_elem(b2)


def decode_sym_target(raw: bytes):
    if len(raw) < 10:
        return None
    l1 = struct.unpack_from("<I", raw, 0)[0]
    if 4 + l1 + 4 > len(raw) or l1 == 0 or l1 > 4:
        return None
    u1 = si_dec(raw[4 : 4 + l1])
    l2 = struct.unpack_from("<I", raw, 4 + l1)[0]
    if 4 + l1 + 4 + l2 != len(raw) or l2 == 0 or l2 > 4:
        return None
    u2 = si_dec(raw[8 + l1 : 8 + l1 + l2])
    return (u1, u2)


def build_isim_canned(page1_si: int = 1) -> bytes:
    return struct.pack("<I", 1) + tlv_elem(si_enc(page1_si))


def build_page1_canned(end_si: int, page1_si: int = 1) -> bytes:
    return (
        struct.pack("<I", 1)
        + tlv_elem(si_enc(page1_si))
        + tlv_elem(si_enc(0))
        + tlv_elem(si_enc(end_si))
    )


def build_isid_canned(end_si: int) -> bytes:
    return struct.pack("<I", 1) + tlv_elem(si_enc(0)) + tlv_elem(si_enc(end_si))


def is_likely_nul_text(mb: bytes) -> bool:
    if len(mb) >= 2 and mb[-1] == 0 and b"\x00" not in mb[:-1]:
        body = mb[:-1]
        if all(0x20 <= c < 0x7F for c in body):
            return True
        for enc in ("utf-8", "gbk"):
            try:
                s = body.decode(enc)
                if s and all(ord(ch) >= 0x20 or ch in "\t\n\r" for ch in s):
                    # Note: 2 or 3 random bytes could accidentally decode as GBK!
                    # Only treat short <=3-byte NUL-ending blobs as text if pure ASCII!
                    if len(mb) <= 4:
                        return False
                    return True
            except UnicodeDecodeError:
                pass
    return False


def load_all_state(backup_dir: str = None):
    use_bak = bool(backup_dir and os.path.isfile(os.path.join(backup_dir, "_backup_complete.json")))
    cat_p = os.path.join(backup_dir, "kb_catalog.json") if use_bak else CATALOG_PATH
    cat = json.load(open(cat_p, encoding="utf-8"))
    entries = [e for e in cat["entries"] if e["kbId"] != "KRS_Base"]
    cat_by_id = {e["kbId"]: e for e in entries}

    krs_base_objs = {}
    kbase_dir = os.path.join(KRS_ROOT, "KRS_Base")
    for fn in sorted(os.listdir(kbase_dir)):
        if fn.endswith(".txt") and fn[:-4].isdigit():
            si_num = int(fn[:-4])
            fp = os.path.join(backup_dir, "65558.txt") if (use_bak and si_num == 65558) else os.path.join(kbase_dir, fn)
            krs_base_objs[si_num] = parse_scatter_obj(fp)

    plugin_objs = {}
    for kid in sorted(cat_by_id.keys()):
        mp = os.path.join(backup_dir, "KRS", kid, "merged.txt") if use_bak else os.path.join(KRS_ROOT, kid, "merged.txt")
        plugin_objs[kid] = parse_merged_file(mp)

    return cat, cat_by_id, krs_base_objs, plugin_objs


def compute_migration_plan(cat_by_id, krs_base_objs, plugin_objs):
    # 1. Verify / build unified KRS_SuperIndex ID map across all 178 KBs
    kb_uid = {"KRS_Base": KRS_BASE_UID}
    uid_kb = {KRS_BASE_UID: "KRS_Base"}
    old_offsets = {"KRS_Base": KRS_BASE_OFFSET}

    for kid, e in sorted(cat_by_id.items()):
        uid = int(e["anchoring"]["anchorUid"])
        if uid in uid_kb:
            raise RuntimeError(f"Duplicate anchorUid {uid}: {uid_kb[uid]} vs {kid}")
        kb_uid[kid] = uid
        uid_kb[uid] = kid
        off_raw = e["anchoring"]["isiOffset"]
        old_offsets[kid] = int(off_raw, 16) if isinstance(off_raw, str) else int(off_raw)

    # Pre-materialize 7 unmaterialized C++ plugin local quality objects so every local quality has a dense compacted object
    UNMAT_PLUGIN_QUALITIES = {
        "ZeroPolling_KRS": {
            100: "概念序号",
            101: "概念说明",
            102: "相位码",
            103: "状态码",
            106: "结构槽下标",
            107: "只读标记",
        },
        "UiRender_KRS": {
            104: "说明",
        },
    }
    for kid_u, qmap in UNMAT_PLUGIN_QUALITIES.items():
        if kid_u in plugin_objs:
            u_off = int(cat_by_id[kid_u]["anchoring"]["isiOffset"], 16)
            for q_rel, q_zh in qmap.items():
                if (u_off + q_rel) not in plugin_objs[kid_u]:
                    plugin_objs[kid_u][u_off + q_rel] = [
                        (si_enc(u_off + 4), q_zh.encode("gbk") + b"\x00")
                    ]

    # 2. Global old_si -> list of owner KBs
    si_owners = {}
    for si in krs_base_objs:
        si_owners.setdefault(si, []).append("KRS_Base")
    for kid, objs in plugin_objs.items():
        for si in objs:
            si_owners.setdefault(si, []).append(kid)

    # 3. Build per-KB old_si -> new_local_si compaction mapping (preserving 0..4 fixed header slots!)
    old_to_new = {"KRS_Base": {si: si for si in krs_base_objs}}
    synthesized_slot2 = set()

    for kid, objs in sorted(plugin_objs.items()):
        off = old_offsets[kid]
        mapping = {}
        # Slots 0..4 fixed at 0..4
        for r in range(5):
            old_s = off + r
            if old_s in objs:
                mapping[old_s] = r
            elif r == 2:
                synthesized_slot2.add(kid)
                mapping[old_s] = 2
            else:
                raise RuntimeError(f"{kid} missing mandatory header object slot +{r} ({old_s})")

        # All remaining objects sorted by old_si -> compacted continuously starting at 5!
        rem_old = sorted(si for si in objs.keys() if si not in mapping)
        next_si = 5
        for old_s in rem_old:
            mapping[old_s] = next_si
            next_si += 1
        old_to_new[kid] = mapping

    # Pre-identify schema string/u32/si qualities in MapOverview_KRS, SolutionOverview_KRS, DocManage_KRS, etc.
    # Let's inspect which qualities in ALL KBs actually carry non-SI values (text / u32 / bool) vs SI values!
    # Wait: even better, check MaterialType annotations OR exact quality roles!
    non_si_qualities = set(NON_SI_GLOBAL_QUALITIES)
    for kid, objs in plugin_objs.items():
        off = old_offsets[kid]
        # CannedData (+2) and ShowStream (+4) in every KB are NEVER SI materials
        non_si_qualities.add(off + 2)
        non_si_qualities.add(off + 4)
        for si, pairs in objs.items():
            pm = {si_dec(q): m for q, m in pairs}
            sid = pm.get(786463, b"").rstrip(b"\x00").decode("utf-8", "replace")
            # Identify text/numeric qualities in MapOverview / SolutionOverview / DebugSuite / DemoCase / Epi / DocManage
            if sid in (
                "mov:q:map-symbol", "mov:q:searcher-channels", "mov:q:domain-set", "mov:q:range-set",
                "mov:q:domain-elements", "mov:q:range-elements", "mov:q:task-summary", "mov:q:task-mechanism",
                "mov:q:lan-template", "mov:q:manual-path", "mov:q:manual-title",
                "sov:q:solution-stem", "sov:q:solution-role", "sov:q:registry-channels", "sov:q:owner-kb-id",
                "sov:q:pre-signature", "sov:q:input-elements", "sov:q:output-elements", "sov:q:task-summary",
                "sov:q:decomposition-flow", "sov:q:atomic-maps", "sov:q:sub-solutions", "sov:q:dbg-replace-stem",
                "sov:q:lan-path", "sov:q:pi-path", "sov:q:manual-path", "sov:q:manual-title",
            ):
                non_si_qualities.add(si)

    # Helper to extract context hint KB on an object (for SolutionOverview_KRS / DebugSuite_KRS disambiguation)
    # Find OwnerKBId quality in SolutionOverview_KRS & TargetKBId quality in DebugSuite_KRS
    hint_kb_qualities = set()
    for kid in ("SolutionOverview_KRS", "DebugSuite_KRS", "DemoCase_KRS"):
        if kid not in plugin_objs:
            continue
        for si, pairs in plugin_objs[kid].items():
            pm = {si_dec(q): m for q, m in pairs}
            sid = pm.get(786463, b"").rstrip(b"\x00").decode("utf-8", "replace")
            if "kb-id" in sid or "owner-kb" in sid or "target-kb" in sid:
                hint_kb_qualities.add(si)

    # 4. Transform all 177 plugin KBs + build per-KB Cross-KB Symbol Tables!
    new_plugin_objs = {}
    new_sym_tables = {}  # kid -> { localSymSI: (targetUid, targetNewSI) }
    stats = {
        "local_q": 0,
        "cross_q": 0,
        "local_m": 0,
        "cross_m": 0,
        "kbs_with_symtab": 0,
        "total_sym_entries": 0,
    }

    for kid, objs in sorted(plugin_objs.items()):
        off = old_offsets[kid]
        my_map = old_to_new[kid]
        local_old_set = set(objs.keys())
        decl_deps = set(cat_by_id[kid]["dependencies"].get("dependKBIds", []))

        # Intern table for this KB: (targetUid, targetNewSI) -> localSymSI
        sym_intern = {}

        def intern_cross(target_kid: str, target_old_si: int) -> int:
            t_uid = kb_uid[target_kid]
            t_new_si = old_to_new[target_kid][target_old_si]
            key = (t_uid, t_new_si)
            if key not in sym_intern:
                sym_intern[key] = CROSS_SYM_BASE + len(sym_intern)
            return sym_intern[key]

        def resolve_owner(val: int, obj_hints=(), obj_texts=()) -> str:
            owners = [o for o in si_owners.get(val, []) if o != kid]
            if not owners:
                return ""
            if len(owners) == 1:
                return owners[0]
            for h in obj_hints:
                if h in owners:
                    return h
                bh = h.replace("_Debug_KRS", "_KRS").replace("_Demo_KRS", "_KRS").replace("_MapOverview_KRS", "_KRS")
                if bh in owners:
                    return bh
            # Match target object's ShowStream name against this object's text fields (e.g. ScrObj LanPath/Title matching ArchiveRoot ShowStream!)
            if obj_texts:
                joined = " ".join(obj_texts)
                matched_owners = []
                for cand in owners:
                    cand_objs = krs_base_objs if cand == "KRS_Base" else plugin_objs[cand]
                    cand_off = old_offsets[cand]
                    c_pm = {si_dec(q): m for q, m in cand_objs.get(val, [])}
                    c_nm = (c_pm.get(cand_off + 4) or c_pm.get(65540) or b"").rstrip(b"\x00").decode("utf-8", "replace")
                    if c_nm and len(c_nm) >= 3 and c_nm in joined:
                        matched_owners.append(cand)
                if len(matched_owners) == 1:
                    return matched_owners[0]
            in_dep = [o for o in owners if o in decl_deps]
            if len(in_dep) == 1:
                return in_dep[0]
            if "Epi_Concepts_KRS" in owners and kid.startswith("Epi_"):
                return "Epi_Concepts_KRS"
            if "Calc_KRS" in owners and not kid.startswith("Epi_"):
                return "Calc_KRS"
            raise RuntimeError(f"Ambiguous cross-KB SI {val} in {kid} (hints={obj_hints}, texts={obj_texts[:3]}): owners={owners}")

        # Prepare working object dict (including synthesized slot 2 if needed)
        work_objs = dict(objs)
        if kid in synthesized_slot2:
            work_objs[off + 2] = [(si_enc(off + 4), "包含信息".encode("gbk") + b"\x00")]

        # Pre-detect BaseInformation objects and SolutionArchive member roles so structural qualities
        # (38/75/76/77/78 on BaseInfo; 5..39 on SolutionArchive roots/info/graphs) NEVER shift via my_map!
        baseinfo_old_sis = set()
        archive_root_sis = set()
        archive_info_sis = set()
        archive_graph_sis = set()
        for osi0, prs0 in work_objs.items():
            pm0 = {si_dec(q): m for q, m in prs0}
            if (off + 38) in pm0 and 1 <= len(pm0[off + 38]) <= 4 and si_dec(pm0[off + 38]) in (off + 77, off + 0, 65613, 65536):
                if osi0 == off + 4 or (off + 75) in pm0 or (off + 76) in pm0 or (off + 78) in pm0:
                    baseinfo_old_sis.add(osi0)
            if (off + 39) in pm0 and 1 <= len(pm0[off + 39]) <= 4:
                info_si = si_dec(pm0[off + 39])
                if info_si in work_objs:
                    archive_root_sis.add(osi0)
                    archive_info_sis.add(info_si)
                    ipm = {si_dec(q): m for q, m in work_objs[info_si]}
                    for gq in (off + 9, off + 10):
                        if gq in ipm and 1 <= len(ipm[gq]) <= 4:
                            gsi = si_dec(ipm[gq])
                            if gsi in work_objs:
                                archive_graph_sis.add(gsi)

        rebuilt = {}
        for old_si, pairs in sorted(work_objs.items()):
            new_si = my_map[old_si]
            is_baseinfo = (old_si in baseinfo_old_sis) or (new_si == 4)
            fixed_rel_qs = {2, 4}
            if is_baseinfo:
                fixed_rel_qs |= {38, 75, 76, 77, 78}
            if old_si in archive_root_sis:
                fixed_rel_qs |= {39}
            if old_si in archive_info_sis:
                fixed_rel_qs |= {9, 10, 11, 13, 15, 25}
            if old_si in archive_graph_sis:
                fixed_rel_qs |= {5, 6, 7, 8}

            # Check if this object carries any explicit owner/target KB hint strings (including KRS/<KBId>/ in paths or solution stem matching!)
            obj_hints = []
            obj_texts = []
            for qb, mb in pairs:
                if len(mb) >= 2 and mb.endswith(b"\x00"):
                    s = mb.rstrip(b"\x00").decode("utf-8", "replace").strip()
                    obj_texts.append(s)
                    if s in kb_uid and s not in obj_hints:
                        obj_hints.append(s)
                    for m_kb in re.findall(r"([A-Za-z0-9_]+_KRS)\b", s):
                        if m_kb in kb_uid and m_kb not in obj_hints:
                            obj_hints.append(m_kb)

            new_pairs = []
            for qb, mb in pairs:
                qu = si_dec(qb)
                # --- A. Remap Quality ---
                if off <= qu < off + 0x10000 and (qu - off) in fixed_rel_qs:
                    new_q = qu - off
                    stats["local_q"] += 1
                elif qu in my_map:
                    new_q = my_map[qu]
                    stats["local_q"] += 1
                elif off <= qu < off + 0x10000 and (qu - off) in STRUCTURAL_REL_QUALITIES:
                    new_q = qu - off
                    stats["local_q"] += 1
                elif qu == 0 and kid == "Assist_KRS":
                    # Legacy Assist_KRS test object 721034 had raw q=0
                    new_q = 0
                    stats["local_q"] += 1
                else:
                    owner_kb = resolve_owner(qu, obj_hints, obj_texts)
                    if not owner_kb:
                        raise RuntimeError(f"Unresolved quality SI {qu} ({hex(qu)}) on {kid} old_si={old_si}")
                    new_q = intern_cross(owner_kb, qu)
                    stats["cross_q"] += 1

                # --- B. Remap Material ---
                new_m = mb
                if new_si in (0, 1, 3) and new_q == 2:
                    # Rebuilt below after N is finalized!
                    new_m = mb
                elif kid == "Service_KRS" and old_si == (0x80000 + 47) and new_q == 2:
                    # Service_KRS Route Table CannedData -> SVRT v2 with (TargetAnchorUid, TargetLocalArchiveSI)!
                    cnt = struct.unpack_from("<I", mb, 0)[0]
                    rpos = 4
                    out_chunks = [b"SVRT", struct.pack("<II", 2, cnt)]
                    for _ in range(cnt):
                        nl = struct.unpack_from("<I", mb, rpos)[0]
                        rpos += 4
                        op_b = mb[rpos : rpos + nl]
                        rpos += nl
                        old_arch_si, flg = struct.unpack_from("<II", mb, rpos)
                        rpos += 8
                        arch_seg = old_arch_si & 0xFFFF0000
                        arch_kb = None
                        for cand_kid, cand_off in old_offsets.items():
                            if cand_off == arch_seg and old_arch_si in old_to_new[cand_kid]:
                                arch_kb = cand_kid
                                break
                        if not arch_kb:
                            raise RuntimeError(f"Unresolved route archiveSI {old_arch_si} in Service_KRS")
                        out_chunks.append(struct.pack("<I", nl))
                        out_chunks.append(op_b)
                        out_chunks.append(struct.pack("<III", kb_uid[arch_kb], old_to_new[arch_kb][old_arch_si], flg))
                    new_m = b"".join(out_chunks)
                elif new_q == 38 and 1 <= len(mb) <= 4:
                    # E_Belong_S on BaseInformation or typed object
                    mu = si_dec(mb)
                    if is_baseinfo and mu == off + 77:
                        new_m = si_enc(77)
                        stats["local_m"] += 1
                    elif is_baseinfo and mu == off + 0:
                        new_m = si_enc(0)
                        stats["local_m"] += 1
                    elif mu in my_map:
                        new_m = si_enc(my_map[mu])
                        stats["local_m"] += 1
                    elif off <= mu < off + 0x10000 and (mu - off) in STRUCTURAL_REL_QUALITIES:
                        new_m = si_enc(mu - off)
                        stats["local_m"] += 1
                    elif mu in si_owners:
                        owner_kb = resolve_owner(mu, obj_hints, obj_texts)
                        new_m = si_enc(intern_cross(owner_kb, mu))
                        stats["cross_m"] += 1
                elif qu not in non_si_qualities and new_q not in (2, 4) and 1 <= len(mb) <= 4:
                    if not is_likely_nul_text(mb):
                        mu = si_dec(mb)
                        if mu in my_map and mu not in (off + 0, off + 1):
                            # Verify exact bijective encoding (rejects 4-byte little-endian UInt like 0x01000000!)
                            if si_enc(mu) == mb:
                                new_m = si_enc(my_map[mu])
                                stats["local_m"] += 1
                        elif mu >= 0x10000 and mu in si_owners and si_enc(mu) == mb:
                            owner_kb = resolve_owner(mu, obj_hints, obj_texts)
                            if owner_kb:
                                new_m = si_enc(intern_cross(owner_kb, mu))
                                stats["cross_m"] += 1

                new_pairs.append((si_enc(new_q), new_m))

            rebuilt[new_si] = new_pairs

        # Finalize Cross-KB Symbol Table Object if sym_intern is non-empty!
        n_base = len(rebuilt)
        assert sorted(rebuilt.keys()) == list(range(n_base)), f"{kid} keys not dense 0..{n_base-1}!"

        sym_by_local = {}
        if sym_intern:
            # Re-sort symbol entries deterministically by (targetUid, targetNewSI)
            # Wait: sym_intern already assigned localSymSI = 0x4000 + idx during traversal!
            # Keep exact assigned localSymSI -> (targetUid, targetNewSI)
            sym_tab_si = n_base
            sym_pairs = [
                (si_enc(4), "跨知识库意向性引用符号表".encode("gbk") + b"\x00"),
            ]
            for (t_uid, t_si), l_sym in sorted(sym_intern.items(), key=lambda kv: kv[1]):
                sym_by_local[l_sym] = (t_uid, t_si)
                sym_pairs.append((si_enc(l_sym), encode_sym_target(t_uid, t_si)))
            rebuilt[sym_tab_si] = sym_pairs

            # Hook SymTabObjSI onto Object 4 (BaseInformation) under reserved quality 0x8100!
            obj4_pairs = [p for p in rebuilt[4] if si_dec(p[0]) != CROSS_SYM_HOOK_Q]
            obj4_pairs.append((si_enc(CROSS_SYM_HOOK_Q), si_enc(sym_tab_si)))
            rebuilt[4] = obj4_pairs

            stats["kbs_with_symtab"] += 1
            stats["total_sym_entries"] += len(sym_by_local)

        total_n = len(rebuilt)
        end_si = total_n - 1

        # Rebuild CannedData (q=2) on header objects 0 (ISIMI), 1 (One_SuperIndex), 3 (SIIDI)
        for hdr_si, builder in (
            (0, lambda: build_isim_canned(1)),
            (1, lambda: build_page1_canned(end_si, 1)),
            (3, lambda: build_isid_canned(end_si)),
        ):
            hpairs = [p for p in rebuilt[hdr_si] if si_dec(p[0]) != 2]
            hpairs.append((si_enc(2), builder()))
            rebuilt[hdr_si] = hpairs

        new_plugin_objs[kid] = rebuilt
        new_sym_tables[kid] = sym_by_local

    return {
        "kb_uid": kb_uid,
        "uid_kb": uid_kb,
        "old_offsets": old_offsets,
        "old_to_new": old_to_new,
        "new_plugin_objs": new_plugin_objs,
        "new_sym_tables": new_sym_tables,
        "stats": stats,
    }


def print_plan_summary(plan, plugin_objs):
    stats = plan["stats"]
    print("=== 0-Based SuperIndex & Cross-KB Symbol Table Migration Plan ===")
    print(f"Total Unified Knowledge Bases (with KRS_Base=65536): {len(plan['kb_uid'])}")
    print(f"Plugin KBs Rebased to 0: {len(plan['new_plugin_objs'])}")
    print(f"Stats: {json.dumps(stats, ensure_ascii=False)}")

    # Print key C++ anchor KBs post-compaction archive & special object SIs!
    for kid in ("Bootstrap_KRS", "Context_KRS", "Service_KRS", "Workshop_KRS", "Assist_KRS", "Filter_KRS", "Math_KRS", "Epi_Schema_KRS", "MapOverview_KRS", "SolutionOverview_KRS"):
        rebuilt = plan["new_plugin_objs"][kid]
        omap = plan["old_to_new"][kid]
        off = plan["old_offsets"][kid]
        print(f"\n--- {kid} (uid={plan['kb_uid'][kid]}, oldOff={hex(off)} -> 0x0, count={len(rebuilt)}) ---")
        # Find archive roots (objects having quality 39 = SA_SolutionInformationManager)
        archs = []
        specials = []
        for si, pairs in sorted(rebuilt.items()):
            pm = {si_dec(q): m for q, m in pairs}
            nm = ""
            if 4 in pm:
                try:
                    nm = pm[4].rstrip(b"\x00").decode("utf-8")
                except UnicodeDecodeError:
                    nm = pm[4].rstrip(b"\x00").decode("gbk", "replace")
            if 39 in pm:
                archs.append((si, nm))
            if si == 4 or CROSS_SYM_HOOK_Q in pm or "路由" in nm or "符号表" in nm or "自举构建用解决方案" in nm:
                specials.append((si, nm))
        if kid == "Service_KRS":
            r47_new = omap.get(0x80000 + 47)
            print(f"  ServiceRouteTable old=524335 (0x8002f) -> new={r47_new}")
        if kid == "Bootstrap_KRS":
            print(f"  BootstrapInspireSolution old=164096 (0x28100) -> new={omap.get(164096)}")
        print(f"  Archive roots ({len(archs)}): {archs[:12]}")
        if specials:
            print(f"  Specials: {specials[:8]}")


def rewrite_65558_krir_object(raw_pairs):
    """Strip stray test slots from 65558.txt and update all 18 seed KRIR records to DictSI=3, Relative='merged.txt'."""
    out_pairs = []
    updated_entries = 0
    for qb, mb in raw_pairs:
        qu = si_dec(qb)
        if qu == 65540:
            out_pairs.append((qb, mb))
        elif qu == 65538:
            if len(mb) < 16:
                raise RuntimeError("65558.txt CannedData < 16 bytes")
            hdr0 = struct.unpack_from("<I", mb, 0)[0]
            expected_cnt = (hdr0 & 0x7FFFFFFF) if (hdr0 & 0x80000000) != 0 else (hdr0 // 2)
            entry_chunks = []
            off = 16
            while off < len(mb):
                sl = struct.unpack_from("<I", mb, off)[0]
                off += 4
                entry_si_b = mb[off : off + sl]
                off += sl
                rl = struct.unpack_from("<I", mb, off)[0]
                off += 4
                rec = mb[off : off + rl]
                off += rl
                if len(rec) < 8 or rec[:4] != b"KRIR":
                    raise RuntimeError(f"Invalid KRIR record in 65558.txt for entry {si_dec(entry_si_b)}")
                fcnt = struct.unpack_from("<H", rec, 6)[0]
                foff = 8
                body_parts = []
                for _f in range(fcnt):
                    tag = rec[foff]
                    flen = struct.unpack_from("<I", rec, foff + 1)[0]
                    foff += 5
                    fval = rec[foff : foff + flen]
                    foff += flen
                    if tag == 0x03:
                        fval = b"merged.txt\x00"
                    elif tag == 0x04:
                        fval = si_enc(3)
                    body_parts.append(struct.pack("<BI", tag, len(fval)) + fval)
                new_rec = rec[:6] + struct.pack("<H", len(body_parts)) + b"".join(body_parts)
                entry_chunks.append(tlv_elem(entry_si_b))
                entry_chunks.append(tlv_elem(new_rec))
                updated_entries += 1
            if updated_entries != expected_cnt:
                raise RuntimeError(f"65558.txt entry count mismatch: parsed {updated_entries} != expected {expected_cnt}")
            v2_hdr = struct.pack("<I", updated_entries | 0x80000000) + mb[4:16]
            out_pairs.append((qb, v2_hdr + b"".join(entry_chunks)))
    if updated_entries == 0:
        raise RuntimeError("65558.txt yielded 0 KRIR entries")
    return serialize_scatter_obj(out_pairs), updated_entries


def decode_obj_show_name(pairs) -> str:
    for qb, mb in pairs:
        if si_dec(qb) == 4:
            raw = mb.rstrip(b"\x00")
            try:
                return raw.decode("utf-8").strip()
            except UnicodeDecodeError:
                return raw.decode("gbk", "replace").strip()
    return ""


def update_kb_manual(kid: str, uid: int, rebuilt: dict, omap: dict, sym_tab: dict, backup_dir: str = None):
    manual_p = os.path.join(KRS_ROOT, kid, "意向性对象手册.md")
    bak_manual_p = os.path.join(backup_dir, "KRS", kid, "意向性对象手册.md") if backup_dir else None
    src_manual_p = bak_manual_p if (bak_manual_p and os.path.isfile(bak_manual_p)) else manual_p
    if not os.path.isfile(src_manual_p):
        return False
    old_text = open(src_manual_p, "r", encoding="utf-8", errors="replace").read()
    row_re = re.compile(r"^\|\s*(\d+)\s*\|([^|]*)\|([^|]*)\|\s*$")
    old_rows = {}
    header_title = f"# {kid} · 意向性对象手册"
    for line in old_text.splitlines():
        if line.startswith("# "):
            header_title = line.strip()
        m = row_re.match(line.strip())
        if m:
            osi = int(m.group(1))
            old_rows[osi] = (m.group(2).strip(), m.group(3).strip())

    inv_map = {nsi: osi for osi, nsi in omap.items()}
    named_cnt = 0
    table_lines = []
    for nsi in sorted(rebuilt.keys()):
        nm = decode_obj_show_name(rebuilt[nsi])
        if nm:
            named_cnt += 1
        osi = inv_map.get(nsi)
        old_nm, old_desc = old_rows.get(osi, ("", "")) if osi is not None else ("", "")
        disp_nm = nm or old_nm or f"对象 {nsi}"
        if osi is not None and disp_nm == f"结构对象 {osi}":
            disp_nm = f"结构对象 {nsi}"
        elif osi is not None and disp_nm == f"数据记录 {osi}":
            disp_nm = f"数据记录 {nsi}"

        if sym_tab and nsi == len(rebuilt) - 1 and nm == "跨知识库意向性引用符号表":
            desc = f"统一跨知识库意向性引用符号表：记录 `<LocalSymSI>` -> `<KRS_SuperIndex, IntentionalityObject_KRS>` 映射（共 {len(sym_tab)} 条跨库引用）。"
        elif old_desc:
            desc = old_desc
            if osi is not None:
                desc = desc.replace(str(osi), str(nsi))
        else:
            desc = f"意向性对象：{disp_nm}。"
        table_lines.append(f"| {nsi} | {disp_nm} | {desc} |")

    total_cnt = len(rebuilt)
    unnamed_cnt = total_cnt - named_cnt
    out_md = "\n".join([
        header_title,
        "",
        f"- 库目录：`KRS/{kid}`",
        f"- 统一管理超索引（KRS_SuperIndex）：`{uid}` · 库内超索引起始地址：`0`（紧凑区间 `0..{total_cnt - 1}`）",
        f"- 对象数：{total_cnt}（命名 {named_cnt} / 未命名 {unnamed_cnt}）",
        "",
        "> 维护约定：本表与库内 0 起始意向性对象一一对应；跨知识库引用统一登记于对象 `4` 槽 `0x8100` 挂接的符号表对象。**人工修订描述时请在描述前加 `*`**。",
        "",
        "| SI | 名称 | 描述 |",
        "|---|---|---|",
        *table_lines,
        "",
    ])
    tmp_p = manual_p + ".tmp"
    with open(tmp_p, "w", encoding="utf-8", newline="\n") as f:
        f.write(out_md)
    os.replace(tmp_p, manual_p)
    return True


def atomic_write_bytes(path: str, data: bytes):
    tmp = path + ".tmp"
    with open(tmp, "wb") as f:
        f.write(data)
    os.replace(tmp, path)


def apply_migration(cat: dict, plan: dict, backup_dir: str):
    os.makedirs(backup_dir, exist_ok=True)
    sentinel = os.path.join(backup_dir, "_backup_complete.json")
    if not os.path.isfile(sentinel):
        print(f"[Backup] Saving pre-migration snapshot to {backup_dir} ...")
        shutil.copy2(DICT_65558_PATH, os.path.join(backup_dir, "65558.txt"))
        shutil.copy2(CATALOG_PATH, os.path.join(backup_dir, "kb_catalog.json"))
        kb_bak_root = os.path.join(backup_dir, "KRS")
        for kid in sorted(plan["new_plugin_objs"].keys()):
            src_d = os.path.join(KRS_ROOT, kid)
            dst_d = os.path.join(kb_bak_root, kid)
            os.makedirs(dst_d, exist_ok=True)
            for fn in ("merged.txt", "意向性对象手册.md"):
                sp = os.path.join(src_d, fn)
                if os.path.isfile(sp):
                    shutil.copy2(sp, os.path.join(dst_d, fn))
        with open(sentinel, "w", encoding="utf-8") as f:
            json.dump({"kbs": len(plan["new_plugin_objs"])}, f)
        print("[Backup] Snapshot saved.")

    # 1. Write all 177 merged.txt files, remove stale numeric <oldSI>.txt files, and update manuals
    sha_by_kb = {}
    removed_scatter = 0
    manuals_updated = 0
    for kid, rebuilt in sorted(plan["new_plugin_objs"].items()):
        kb_dir = os.path.join(KRS_ROOT, kid)
        raw_merged = serialize_merged_objects(rebuilt)
        atomic_write_bytes(os.path.join(kb_dir, "merged.txt"), raw_merged)
        sha_by_kb[kid] = hashlib.sha256(raw_merged).hexdigest()

        for fn in os.listdir(kb_dir):
            if re.fullmatch(r"\d+\.txt", fn):
                os.remove(os.path.join(kb_dir, fn))
                removed_scatter += 1

        if update_kb_manual(
            kid,
            plan["kb_uid"][kid],
            rebuilt,
            plan["old_to_new"][kid],
            plan["new_sym_tables"][kid],
            backup_dir=backup_dir,
        ):
            manuals_updated += 1

    # 2. Rewrite KRS/KRS_Base/65558.txt
    src_65558 = os.path.join(backup_dir, "65558.txt") if os.path.isfile(os.path.join(backup_dir, "65558.txt")) else DICT_65558_PATH
    raw_65558 = parse_scatter_obj(src_65558)
    new_65558_bytes, krir_cnt = rewrite_65558_krir_object(raw_65558)
    atomic_write_bytes(DICT_65558_PATH, new_65558_bytes)

    # 3. Update KRS/Data/KB_Registry/kb_catalog.json (prepend KRS_Base=65536 + rebase all 177 entries to 0/3)
    entries = list(cat.get("entries", []))
    has_krs_base = any(e.get("kbId") == "KRS_Base" for e in entries)
    new_entries = []
    if not has_krs_base:
        new_entries.append({
            "kbId": "KRS_Base",
            "name": "系统内核知识库",
            "isKernel": True,
            "isSeed": True,
            "autoMount": True,
            "anchoring": {
                "anchorUid": KRS_BASE_UID,
                "isiOffset": "0x010000",
                "dictSI": 65539,
            },
            "artifact": {
                "storageKind": "scatter",
                "localFolder": "..\\..\\KRS\\KRS_Base",
                "relativeEntry": "65539.txt",
                "hasDll": False,
                "dllPath": "",
                "hasSolutions": False,
                "hasBranchFilters": False,
                "isLocalized": True,
                "loadProfile": "PureData",
            },
            "dependencies": {
                "depends": [],
                "dependKBIds": [],
            },
            "versionInfo": {
                "rev": 1,
                "semver": "1.0.0",
                "manifestSha256": hashlib.sha256(new_65558_bytes).hexdigest(),
                "originChannel": "seed",
            },
            "evalProfile": {
                "domain": "dom.kernel.core",
                "summary": "Q_A 系统内核知识库（固定超索引起始段 0x10000，统一管理超索引 ID 65536）。",
                "keywordsText": "KRS_Base 系统内核知识库 65536 0x10000",
            },
        })
    for e in entries:
        kid = e.get("kbId")
        if kid == "KRS_Base":
            e["isKernel"] = True
            e["isSeed"] = True
            e.setdefault("anchoring", {})["anchorUid"] = KRS_BASE_UID
            e["anchoring"]["isiOffset"] = "0x010000"
            e["anchoring"]["dictSI"] = 65539
            new_entries.append(e)
            continue
        if kid in sha_by_kb:
            e.setdefault("anchoring", {})["isiOffset"] = "0x000000"
            e["anchoring"]["dictSI"] = 3
            e.setdefault("artifact", {})["storageKind"] = "merged"
            e["artifact"]["relativeEntry"] = "merged.txt"
            if "versionInfo" in e and isinstance(e["versionInfo"], dict):
                e["versionInfo"]["manifestSha256"] = sha_by_kb[kid]
        new_entries.append(e)

    new_cat = dict(cat)
    new_cat["entries"] = new_entries
    cat_bytes = (json.dumps(new_cat, ensure_ascii=False, indent=2) + "\n").encode("utf-8")
    atomic_write_bytes(CATALOG_PATH, cat_bytes)

    # 4. Sync sandbox KRS copies (dbg, script, _dbgcase)
    sb_synced = 0
    for sb_rel in (
        os.path.join("前端网页", "app", "data", "sandbox", "dbg", "KRS"),
        os.path.join("前端网页", "app", "data", "sandbox", "script", "KRS"),
        os.path.join("_dbgcase", "KRS"),
    ):
        sb_krs = os.path.join(ROOT, sb_rel)
        if not os.path.isdir(sb_krs):
            continue
        sb_65558 = os.path.join(sb_krs, "KRS_Base", "65558.txt")
        if os.path.isdir(os.path.dirname(sb_65558)):
            atomic_write_bytes(sb_65558, new_65558_bytes)
        sb_cat = os.path.join(sb_krs, "Data", "KB_Registry", "kb_catalog.json")
        if os.path.isdir(os.path.dirname(sb_cat)):
            atomic_write_bytes(sb_cat, cat_bytes)
        for kid in sorted(plan["new_plugin_objs"].keys()):
            sb_kd = os.path.join(sb_krs, kid)
            if not os.path.isdir(sb_kd):
                continue
            shutil.copy2(os.path.join(KRS_ROOT, kid, "merged.txt"), os.path.join(sb_kd, "merged.txt"))
            mp_src = os.path.join(KRS_ROOT, kid, "意向性对象手册.md")
            if os.path.isfile(mp_src):
                shutil.copy2(mp_src, os.path.join(sb_kd, "意向性对象手册.md"))
            for fn in os.listdir(sb_kd):
                if re.fullmatch(r"\d+\.txt", fn):
                    os.remove(os.path.join(sb_kd, fn))
            sb_synced += 1

    print(
        f"[Apply] DONE: 177 plugin merged.txt written, {removed_scatter} stale scatter .txt removed, "
        f"{manuals_updated} manuals updated, 65558.txt ({krir_cnt} seed KRIRs) updated, "
        f"kb_catalog.json ({len(new_entries)} KBs) updated, {sb_synced} sandbox KB folders synced."
    )


def verify_on_disk():
    cat = json.load(open(CATALOG_PATH, "r", encoding="utf-8"))
    uid_to_kid = {}
    kid_to_uid = {}
    for e in cat["entries"]:
        kid = e["kbId"]
        uid = int(e["anchoring"]["anchorUid"])
        off = int(str(e["anchoring"]["isiOffset"]), 16)
        dsi = int(e["anchoring"]["dictSI"])
        if uid in uid_to_kid:
            raise AssertionError(f"Duplicate anchorUid {uid}: {uid_to_kid[uid]} vs {kid}")
        uid_to_kid[uid] = kid
        kid_to_uid[kid] = uid
        if kid == "KRS_Base":
            assert uid == 65536 and off == 0x10000 and dsi == 65539, f"Bad KRS_Base catalog entry: {e}"
        else:
            assert off == 0 and dsi == 3, f"Non-zero plugin catalog entry {kid}: off={off} dsi={dsi}"

    # Load all disk objects across KRS_Base + 177 plugin KBs
    disk_objs = {}
    krs_base_dir = os.path.join(KRS_ROOT, "KRS_Base")
    kb_base_map = {}
    for fn in os.listdir(krs_base_dir):
        if re.fullmatch(r"\d+\.txt", fn):
            kb_base_map[int(fn[:-4])] = parse_scatter_obj(os.path.join(krs_base_dir, fn))
    disk_objs["KRS_Base"] = kb_base_map

    for kid in kid_to_uid:
        if kid == "KRS_Base":
            continue
        kdir = os.path.join(KRS_ROOT, kid)
        stray = [fn for fn in os.listdir(kdir) if re.fullmatch(r"\d+\.txt", fn)]
        assert not stray, f"{kid} still has stray numeric scatter files: {stray[:5]}"
        objs = parse_merged_file(os.path.join(kdir, "merged.txt"))
        keys = sorted(objs.keys())
        assert keys == list(range(len(objs))), f"{kid} keys not dense 0..{len(objs)-1}: head={keys[:8]} tail={keys[-5:]}"
        assert len(objs) >= 5, f"{kid} has < 5 objects"
        disk_objs[kid] = objs

    # Verify every cross-KB symbol table entry across all 177 plugin KBs points to a REAL object in TargetKRS!
    total_syms = 0
    total_cross_refs_verified = 0
    for kid, objs in sorted(disk_objs.items()):
        if kid == "KRS_Base":
            continue
        p4 = {si_dec(q): m for q, m in objs[4]}
        sym_map = {}
        sym_si = None
        if CROSS_SYM_HOOK_Q in p4:
            sym_si = si_dec(p4[CROSS_SYM_HOOK_Q])
            assert sym_si in objs, f"{kid} hook 0x8100 points to missing SymTab object {sym_si}"
            for qb, mb in objs[sym_si]:
                sq = si_dec(qb)
                if sq == 4:
                    continue
                assert CROSS_SYM_BASE <= sq < CROSS_SYM_END, f"{kid} SymTab key {hex(sq)} outside [0x02000000, 0x03000000)"
                tgt = decode_sym_target(mb)
                assert tgt is not None, f"{kid} invalid SymTab target payload for {hex(sq)}"
                t_uid, t_obj = tgt
                assert t_uid in uid_to_kid, f"{kid} SymTab target KRS uid {t_uid} not in catalog!"
                t_kid = uid_to_kid[t_uid]
                if t_obj not in disk_objs[t_kid]:
                    # Structural relative code check (only if any)
                    raise AssertionError(f"Dangling cross-KB symbol in {kid}: {hex(sq)} -> <{t_uid} ({t_kid}), {t_obj}> not found!")
                sym_map[sq] = (t_uid, t_obj)
                total_syms += 1

        # Verify every quality in every object is either local (0..N-1 or structural) or in sym_map!
        for osi, pairs in objs.items():
            if osi == sym_si:
                continue
            prev_q = -1
            for qb, mb in pairs:
                qu = si_dec(qb)
                assert qu > prev_q or (qu == 0 and prev_q == -1), f"{kid} obj {osi} qualities not strictly ascending: {prev_q} -> {qu}"
                prev_q = qu
                if qu >= CROSS_SYM_BASE:
                    assert qu in sym_map, f"{kid} obj {osi} uses unmapped cross-KB quality {hex(qu)}"
                    total_cross_refs_verified += 1
                else:
                    assert qu in objs or qu in STRUCTURAL_REL_QUALITIES, f"{kid} obj {osi} uses unknown local quality {qu}"
                if 1 <= len(mb) <= 4 and qu not in (2, 4, 9, 10, 11, 25):
                    mu = si_dec(mb)
                    if CROSS_SYM_BASE <= mu < CROSS_SYM_END and si_enc(mu) == mb:
                        assert mu in sym_map, f"{kid} obj {osi} q={qu} uses unmapped cross-KB material {hex(mu)}"
                        total_cross_refs_verified += 1

    print(
        f"[Verify] 100% PASS across {len(uid_to_kid)} KBs: all 177 plugin KBs are 0-based dense [0..N-1], "
        f"{total_syms} symbol table entries & {total_cross_refs_verified} cross-KB references verified with 0 dangling links!"
    )


def refresh_frontend_snapshots(plan: dict):
    """Rebase all pre-rebase SuperIndexes and offsets in static frontend JSON snapshots to 0-based SIs."""
    old_to_new = plan["old_to_new"]

    def map_si(kb_id: str, old_si):
        if not old_si or not isinstance(old_si, int):
            return old_si
        if kb_id and kb_id in old_to_new and old_si in old_to_new[kb_id]:
            return old_to_new[kb_id][old_si]
        if 0x10000 <= old_si < 0x20000:
            return old_si
        return old_si

    # 1. map-overviews.json
    mo_p = os.path.join(ROOT, "前端网页", "app", "data", "map-overviews.json")
    if os.path.isfile(mo_p):
        mo = json.load(open(mo_p, encoding="utf-8"))
        for m in (mo.get("maps") or {}).values():
            ov_kb = m.get("overviewKBId", "")
            pr_kb = m.get("providerKBId", "")
            m["mapEntitySI"] = map_si(ov_kb, m.get("mapEntitySI"))
            m["overviewEntitySI"] = map_si(ov_kb, m.get("overviewEntitySI"))
            m["manualEntitySI"] = map_si(ov_kb, m.get("manualEntitySI"))
            m["searcherInstanceSI"] = map_si("MapOverview_KRS", m.get("searcherInstanceSI"))
            m["providerAnchorSI"] = map_si(pr_kb, m.get("providerAnchorSI"))
        atomic_write_bytes(mo_p, (json.dumps(mo, ensure_ascii=False, indent=2) + "\n").encode("utf-8"))

    # 2. solution-overviews.json
    so_p = os.path.join(ROOT, "前端网页", "app", "data", "solution-overviews.json")
    if os.path.isfile(so_p):
        so = json.load(open(so_p, encoding="utf-8"))
        for s in (so.get("solutions") or {}).values():
            ov_kb = s.get("overviewKBId", "SolutionOverview_KRS")
            ow_kb = s.get("ownerKBId", "")
            s["solutionEntitySI"] = map_si(ov_kb, s.get("solutionEntitySI"))
            s["overviewEntitySI"] = map_si(ov_kb, s.get("overviewEntitySI"))
            s["scriptEntitySI"] = map_si(ov_kb, s.get("scriptEntitySI"))
            s["registryInstanceSI"] = map_si("SolutionOverview_KRS", s.get("registryInstanceSI"))
            s["ownerAnchorSI"] = map_si(ow_kb, s.get("ownerAnchorSI"))
            s["archiveRootSI"] = map_si(ow_kb, s.get("archiveRootSI"))
        atomic_write_bytes(so_p, (json.dumps(so, ensure_ascii=False, indent=2) + "\n").encode("utf-8"))

    # 3. demo-cases.json
    dc_p = os.path.join(ROOT, "前端网页", "app", "data", "demo-cases.json")
    if os.path.isfile(dc_p):
        dc = json.load(open(dc_p, encoding="utf-8"))
        dc["baseOffsetHex"] = "0x000000"
        for dk in dc.get("demoKBs") or []:
            demo_kb = dk.get("demoKBId", "")
            dk["offset"] = 0
            dk["offsetHex"] = "0x000000"
            if "anchorEntitySI" in dk:
                dk["anchorEntitySI"] = map_si(demo_kb, dk.get("anchorEntitySI"))
            if "debugKBEntitySI" in dk:
                dk["debugKBEntitySI"] = map_si("DebugSuite_KRS", dk.get("debugKBEntitySI"))
            for tk in dk.get("targetKBs") or []:
                tk["anchorSI"] = map_si(tk.get("kbId", ""), tk.get("anchorSI"))
            for c in dk.get("demoCases") or []:
                c["demoCaseEntitySI"] = map_si(demo_kb, c.get("demoCaseEntitySI"))
                c["groupEntitySI"] = map_si("DebugSuite_KRS", c.get("groupEntitySI"))
                for st in c.get("steps") or []:
                    st["stepEntitySI"] = map_si(demo_kb, st.get("stepEntitySI"))
        atomic_write_bytes(dc_p, (json.dumps(dc, ensure_ascii=False, indent=2) + "\n").encode("utf-8"))

    # 4. debug-suites.json
    ds_p = os.path.join(ROOT, "前端网页", "app", "data", "debug-suites.json")
    if os.path.isfile(ds_p):
        ds = json.load(open(ds_p, encoding="utf-8"))
        ds["suiteOffsetHex"] = "0x000000"
        for su in ds.get("suites") or []:
            dbg_kb = su.get("kbId", "")
            demo_kb = dbg_kb.replace("_Debug_KRS", "_Demo_KRS")
            su["debugKBEntitySI"] = map_si("DebugSuite_KRS", su.get("debugKBEntitySI"))
            if "boundDemoKBOffsetHex" in su:
                su["boundDemoKBOffsetHex"] = "0x000000"
            if "boundDemoKBAnchorSI" in su:
                su["boundDemoKBAnchorSI"] = map_si(demo_kb, su.get("boundDemoKBAnchorSI"))
            for tk in su.get("targetKBs") or []:
                tk["anchorSI"] = map_si(tk.get("kbId", ""), tk.get("anchorSI"))

            def rebase_demo_obj(dobj):
                if not isinstance(dobj, dict):
                    return
                dobj["demoCaseEntitySI"] = map_si(demo_kb, dobj.get("demoCaseEntitySI"))
                dobj["groupEntitySI"] = map_si("DebugSuite_KRS", dobj.get("groupEntitySI"))
                for st in dobj.get("steps") or []:
                    st["stepEntitySI"] = map_si(demo_kb, st.get("stepEntitySI"))

            for dc_item in su.get("demoCases") or []:
                rebase_demo_obj(dc_item)
            rebase_demo_obj(su.get("libraryDemoCase"))
            for grp in su.get("groups") or []:
                grp["groupEntitySI"] = map_si("DebugSuite_KRS", grp.get("groupEntitySI"))
                grp["parentOverviewSI"] = map_si("SolutionOverview_KRS", grp.get("parentOverviewSI"))
                ps_old = grp.get("parentSolutionSI")
                if isinstance(ps_old, int) and ps_old > 0:
                    mapped_ps = ps_old
                    for tk in su.get("targetKBs") or []:
                        tk_id = tk.get("kbId", "")
                        if tk_id in old_to_new and ps_old in old_to_new[tk_id]:
                            mapped_ps = old_to_new[tk_id][ps_old]
                            break
                    if mapped_ps == ps_old and dbg_kb in old_to_new and ps_old in old_to_new[dbg_kb]:
                        mapped_ps = old_to_new[dbg_kb][ps_old]
                    grp["parentSolutionSI"] = mapped_ps
                for hs in grp.get("heuristicSlots") or []:
                    hs["stubSolutionSI"] = map_si(dbg_kb, hs.get("stubSolutionSI"))
                for cs in grp.get("cases") or []:
                    cs["caseEntitySI"] = map_si("DebugSuite_KRS", cs.get("caseEntitySI"))
                rebase_demo_obj(grp.get("demoCase"))
        atomic_write_bytes(ds_p, (json.dumps(ds, ensure_ascii=False, indent=2) + "\n").encode("utf-8"))

    # 5. kb_categories.json & kb_depend.json
    kc_p = os.path.join(ROOT, "前端网页", "app", "server", "data", "kb_categories.json")
    if os.path.isfile(kc_p):
        kc = json.load(open(kc_p, encoding="utf-8"))
        for it in kc.get("items") or []:
            d = it.get("dir", "")
            it["offset"] = 0x10000 if d == "KRS_Base" else 0
            it["categorySI"] = map_si(d, it.get("categorySI"))
            if d and d != "KRS_Base" and d in plan["new_plugin_objs"]:
                it["objects"] = len(plan["new_plugin_objs"][d])
        atomic_write_bytes(kc_p, (json.dumps(kc, ensure_ascii=False, indent=2) + "\n").encode("utf-8"))

    kd_p = os.path.join(ROOT, "前端网页", "app", "server", "data", "kb_depend.json")
    if os.path.isfile(kd_p):
        kd = json.load(open(kd_p, encoding="utf-8"))
        for it in kd:
            d = it.get("dir", "")
            it["base"] = 0x10000 if d == "KRS_Base" else 0
        atomic_write_bytes(kd_p, (json.dumps(kd, ensure_ascii=False, indent=2) + "\n").encode("utf-8"))

    print("[Snapshots] Refreshed map-overviews.json, solution-overviews.json, demo-cases.json, debug-suites.json, kb_categories.json, kb_depend.json to 0-based SIs!")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--apply", action="store_true")
    ap.add_argument("--refresh-snapshots", action="store_true")
    ap.add_argument("--verify", action="store_true")
    ap.add_argument(
        "--backup-dir",
        default=r"C:\Users\AnYuanHost\.gemini\antigravity\brain\4126749e-2cc0-43a2-8e6e-d11ab7771151\scratch\pre_zero_rebase_backup",
    )
    args = ap.parse_args()

    if args.verify and not args.apply and not args.dry_run and not args.refresh_snapshots:
        verify_on_disk()
        return

    cat, cat_by_id, krs_base_objs, plugin_objs = load_all_state(backup_dir=args.backup_dir)
    plan = compute_migration_plan(cat_by_id, krs_base_objs, plugin_objs)
    if args.dry_run or not (args.apply or args.verify or args.refresh_snapshots):
        print_plan_summary(plan, plugin_objs)
    if args.apply:
        apply_migration(cat, plan, args.backup_dir)
    if args.refresh_snapshots:
        refresh_frontend_snapshots(plan)
    if args.verify:
        verify_on_disk()


if __name__ == "__main__":
    main()
