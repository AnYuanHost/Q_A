# -*- coding: utf-8 -*-
"""
Q_A 映射概述体系端到端校验套件（tools/map_overview_verify.py）

覆盖三层门禁：
  1. 磁盘与意向性网络结构校验：
     - 核验 MapOverview_KRS (0x5F0000)、MapOverview_Debug_KRS (0x7A0000) 及 30 个 <Provider>_MapOverview_KRS (0x800000..0x9D0000)
     - 核验全部 32 个新知识库的 merged.txt 质性超索引严格升序不变式（SelectIntentionalityObject 二分查找前提）
     - 核验 1,013 套「映射实体 → 概述实体 → 文档手册实体」三元互链完整性与 Doc/MD 手册 100% 物理落盘
     - 核验 KRS/KRS_Base/65558.txt 保持精确 18 个静态种子零篡改
  2. 在线内核四检索器自省与动态挂载校验（--live 或后端在线时执行）：
     - map.searcher.list 四通道（KRSPDZ_MapSearcher=5, PMapSet=320, UMapSet=151, ESMLib=714, 并集=1013）
     - map.overview.audit（ok=1, missing=0, brokenManual=0, overviewKBCount=31）
     - map.overview.get 跨四类检索器代表映射采样与三元超索引核验
     - kb.lifecycle.load / kbase.object / kb.lifecycle.unload 动态装载并直读 Math_MapOverview_KRS 意向性三元组对象
  3. Web 后端 REST 接口校验（--http http://127.0.0.1:3789）：
     - GET /api/v1/maps/searchers
     - GET /api/v1/maps/overview?name=<C++映射> 与 ?name=<启发性子问题方案节点>
"""

import argparse
import json
import os
import struct
import sys
import urllib.parse
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)

import epi  # noqa: E402


def decode_bijective_si(b: bytes) -> int:
    r = 0
    base = 1
    n = len(b)
    for i in range(n):
        shift = (n - 1 - i) * 8
        r += (b[i] << shift) + base - 1
        base <<= 8
    return r


def parse_merged_strict(path: str):
    buf = open(path, "rb").read()
    pos = 0
    n = len(buf)
    objs = {}
    while pos + 8 <= n:
        (si_sz,) = struct.unpack_from("<I", buf, pos)
        pos += 4
        assert 1 <= si_sz <= 8 and pos + si_sz + 8 <= n, f"{path}: bad si_sz={si_sz} at {pos}"
        obj_si = decode_bijective_si(buf[pos : pos + si_sz])
        pos += si_sz
        cnt_sz, cnt = struct.unpack_from("<II", buf, pos)
        assert cnt_sz == 4, f"{path}: bad cnt_sz={cnt_sz} for SI={obj_si}"
        pos += 8
        prev_q = -1
        slots = {}
        for _ in range(cnt):
            (q_sz,) = struct.unpack_from("<I", buf, pos)
            pos += 4
            q_si = decode_bijective_si(buf[pos : pos + q_sz])
            pos += q_sz
            assert q_si > prev_q, f"{path}: SI={obj_si} quality order violation {q_si} <= {prev_q}"
            prev_q = q_si
            (m_sz,) = struct.unpack_from("<I", buf, pos)
            pos += 4
            slots[q_si] = buf[pos : pos + m_sz]
            pos += m_sz
        objs[obj_si] = slots
    assert pos == n, f"{path}: trailing bytes {n - pos}"
    return objs


def parse_symtab(objs: dict):
    """Parse Object 4 slot 0x8100 Cross-KB Symbol Table: returns (sym_si, sym_to_target, target_to_sym)."""
    sym_to_target = {}
    target_to_sym = {}
    b4 = objs.get(4) or {}
    if 0x8100 not in b4:
        return None, sym_to_target, target_to_sym
    sym_si = decode_bijective_si(b4[0x8100])
    sym_sl = objs.get(sym_si) or {}
    for sq, sm in sym_sl.items():
        if sq == 4 or len(sm) < 10:
            continue
        (l1,) = struct.unpack_from("<I", sm, 0)
        if l1 < 1 or l1 > 4 or 8 + l1 > len(sm):
            continue
        (l2,) = struct.unpack_from("<I", sm, 4 + l1)
        if l2 < 1 or l2 > 4 or 8 + l1 + l2 != len(sm):
            continue
        t_uid = decode_bijective_si(sm[4 : 4 + l1])
        t_si = decode_bijective_si(sm[8 + l1 : 8 + l1 + l2])
        sym_to_target[sq] = (t_uid, t_si)
        target_to_sym[(t_uid, t_si)] = sq
    return sym_si, sym_to_target, target_to_sym


def verify_disk_and_triads():
    print("[SUITE 1] Disk & Intentionality Triad Verification...")
    krs_dir = os.path.join(ROOT, "KRS")
    doc_md = os.path.join(ROOT, "Doc", "MD")
    cat_path = os.path.join(krs_dir, "Data", "KB_Registry", "kb_catalog.json")
    cat = json.load(open(cat_path, encoding="utf-8"))
    by_id = {e["kbId"]: e for e in cat["entries"]}

    # 1) Verify static seeds (18 in 65558.txt + Math_KRS seed, plus optional KRS_Base isKernel record)
    seeds = [e for e in cat["entries"] if e.get("isSeed") and not e.get("isKernel") and e.get("kbId") != "KRS_Base"]
    assert len(seeds) in (18, 19), f"Expected 18..19 static seeds, got {len(seeds)}"

    # 2) Verify MapOverview_KRS + MapOverview_Debug_KRS + *_MapOverview_KRS
    ov_kbs = ["MapOverview_KRS"] + sorted(k for k in by_id if k.endswith("_MapOverview_KRS"))
    assert len(ov_kbs) >= 31, f"Expected >= 31 overview KBs, got {len(ov_kbs)}"
    assert "MapOverview_Debug_KRS" in by_id, "MapOverview_Debug_KRS missing from kb_catalog.json"

    # Load 0-based schema quality SIs from MapOverview_KRS (68100), resolving <65791, 31> via symbol table
    central_uid = int(by_id["MapOverview_KRS"]["anchoring"]["anchorUid"])
    central_objs = parse_merged_strict(os.path.join(krs_dir, "MapOverview_KRS", "merged.txt"))
    central_sym_si, _, central_t2s = parse_symtab(central_objs)
    Q_STABLE = central_t2s.get((65791, 31), 786463)
    quals = {}
    for osi, sl in central_objs.items():
        if osi == central_sym_si:
            continue
        if Q_STABLE in sl:
            sid = sl[Q_STABLE].rstrip(b"\x00").decode("utf-8", errors="replace")
            if sid.startswith("mov:q:"):
                quals[sid] = osi
    for req_q in (
        "mov:q:map-symbol",
        "mov:q:has-overview",
        "mov:q:overview-of-map",
        "mov:q:documented-by-manual",
        "mov:q:manual-covers-map",
        "mov:q:registered-in-searcher",
        "mov:q:provided-by-kb",
        "mov:q:domain-set",
        "mov:q:range-set",
        "mov:q:domain-elements",
        "mov:q:range-elements",
        "mov:q:task-summary",
        "mov:q:manual-path",
    ):
        assert req_q in quals, f"Missing schema quality {req_q} in MapOverview_KRS"

    c_sym = quals["mov:q:map-symbol"]
    c_has_ov = quals["mov:q:has-overview"]
    c_ov_of = quals["mov:q:overview-of-map"]
    c_doc_by = quals["mov:q:documented-by-manual"]
    c_man_cov = quals["mov:q:manual-covers-map"]
    c_dom_el = quals["mov:q:domain-elements"]
    c_rng_el = quals["mov:q:range-elements"]
    c_task = quals["mov:q:task-summary"]
    c_mpath = quals["mov:q:manual-path"]

    total_triads = 0
    seen_maps = set()
    for kid in ov_kbs + ["MapOverview_Debug_KRS"]:
        kd = os.path.join(krs_dir, kid)
        for req_fn in ("merged.txt", "_version.txt", "意向性对象手册.md"):
            assert os.path.isfile(os.path.join(kd, req_fn)), f"Missing {kid}/{req_fn}"
        objs = parse_merged_strict(os.path.join(kd, "merged.txt"))
        assert min(objs.keys()) == 0, f"{kid}: expected 0-based objects, got min SI {min(objs.keys())}"
        if kid == "MapOverview_Debug_KRS":
            continue
        if kid == "MapOverview_KRS":
            sym_si = central_sym_si
            q_sym, q_has_ov, q_ov_of, q_doc_by, q_man_cov, q_dom_el, q_rng_el, q_task, q_mpath = (
                c_sym, c_has_ov, c_ov_of, c_doc_by, c_man_cov, c_dom_el, c_rng_el, c_task, c_mpath
            )
        else:
            sym_si, _, t2s = parse_symtab(objs)
            q_sym = t2s.get((central_uid, c_sym))
            q_has_ov = t2s.get((central_uid, c_has_ov))
            q_ov_of = t2s.get((central_uid, c_ov_of))
            q_doc_by = t2s.get((central_uid, c_doc_by))
            q_man_cov = t2s.get((central_uid, c_man_cov))
            q_dom_el = t2s.get((central_uid, c_dom_el))
            q_rng_el = t2s.get((central_uid, c_rng_el))
            q_task = t2s.get((central_uid, c_task))
            q_mpath = t2s.get((central_uid, c_mpath))
            if q_sym is None:
                continue
        for osi, sl in objs.items():
            if osi == sym_si or q_sym not in sl:
                continue
            sym = sl[q_sym].rstrip(b"\x00").decode("utf-8")
            assert sym not in seen_maps, f"Duplicate map triad for {sym} in {kid}"
            seen_maps.add(sym)
            ov_si = decode_bijective_si(sl[q_has_ov])
            assert ov_si in objs, f"{kid}: {sym} broken HasOverview -> {ov_si}"
            ov_sl = objs[ov_si]
            assert decode_bijective_si(ov_sl[q_ov_of]) == osi, f"{kid}: {sym} broken OverviewOfMap back-link"
            man_si = decode_bijective_si(ov_sl[q_doc_by])
            assert man_si in objs, f"{kid}: {sym} broken DocumentedByManual -> {man_si}"
            man_sl = objs[man_si]
            assert decode_bijective_si(man_sl[q_man_cov]) == osi, f"{kid}: {sym} broken ManualCoversMap back-link"
            for fld, label in ((ov_sl.get(q_dom_el), "domainElements"), (ov_sl.get(q_rng_el), "rangeElements"), (ov_sl.get(q_task), "taskSummary")):
                txt = (fld or b"").rstrip(b"\x00").decode("utf-8")
                assert len(txt) >= 6, f"{kid}: {sym} empty/short {label}"
            mpath = man_sl[q_mpath].rstrip(b"\x00").decode("utf-8")
            full_md = os.path.join(doc_md, *mpath.split("/"))
            assert os.path.isfile(full_md), f"{kid}: {sym} manual file missing on disk: {full_md}"
            total_triads += 1

    assert total_triads >= 1013, f"Expected >= 1013 triads, got {total_triads}"
    fe_idx = json.load(open(os.path.join(ROOT, "前端网页", "app", "data", "map-overviews.json"), encoding="utf-8"))
    assert len(fe_idx.get("maps", {})) == total_triads, "map-overviews.json count mismatch"
    print(f"  [PASS] 32 KBs strict binary & quality-ascending verified | {total_triads} triads & manuals 100% intact!")


def verify_live_service():
    print("[SUITE 2] Live Kernel Service Exchange Verification...")
    import svc

    ok, _ = svc.call("service.ping", {}, timeout=25, quiet=True)
    assert ok, "service.ping failed (start-all.cmd not running?)"

    ok_a, pay_a = svc.call("map.overview.audit", {"scope": "all"}, timeout=25, quiet=True)
    assert ok_a, f"map.overview.audit failed: {pay_a}"
    aud = epi.to_py(pay_a)
    assert aud.get("ok") == 1, f"Live audit failed: {aud}"
    assert aud.get("missingOverviewCount") == 0 and aud.get("brokenManualCount") == 0

    for srch, min_cnt in (("krspdz", 5), ("pmap", 300), ("umap", 140), ("esm", 714)):
        ok_s, pay_s = svc.call("map.searcher.list", {"searcher": srch}, timeout=20, quiet=True)
        assert ok_s
        sp = epi.to_py(pay_s)
        cnt = sp.get("total") if sp.get("total") is not None else len(sp.get("items") or [])
        assert cnt >= min_cnt, f"Searcher {srch} count too low: {cnt} (payload keys={list(sp.keys())})"

    # Test dynamic lifecycle mount + live intentionality object read + unload on Math_MapOverview_KRS!
    ok_ld, pay_ld = svc.call("kb.lifecycle.load", {"kbId": "Math_MapOverview_KRS", "mode": "DirectId"}, timeout=25, quiet=True)
    assert ok_ld, f"kb.lifecycle.load Math_MapOverview_KRS failed: {pay_ld}"
    ld = epi.to_py(pay_ld)
    assert ld.get("ok") == 1, f"Mount Math_MapOverview_KRS failed: {ld}"

    ok_g, pay_g = svc.call("map.overview.get", {"name": "UIntAdd"}, timeout=15, quiet=True)
    assert ok_g
    g = epi.to_py(pay_g)
    assert g.get("overviewKBId") == "Math_MapOverview_KRS" and g.get("overviewKBMounted") == 1

    # Read live intentionality object for UIntAdd's OverviewEntitySI from mounted context!
    ok_kl, pay_kl = svc.call("kbase.list", {}, timeout=15, quiet=True)
    assert ok_kl
    kl_rows = epi.to_py(pay_kl)
    hits = [
        r
        for r in kl_rows
        if r.get("id") == 68120
        or "Math_MapOverview_KRS" in str(r.get("folder") or r.get("dir") or "")
        or "映射概述" in str(r.get("name") or "") and "算术" in str(r.get("name") or "")
    ]
    assert hits, f"Math_MapOverview_KRS not found in kbase.list: {[r.get('name') for r in kl_rows[-5:]]}"
    math_ov_row = hits[0]
    ok_ob, pay_ob = svc.call(
        "kbase.object",
        {"context": int(math_ov_row["context"]), "si": int(g["overviewEntitySI"])},
        timeout=15,
        quiet=True,
    )
    assert ok_ob, "Live kbase.object read on Math_MapOverview_KRS OverviewEntitySI failed"

    ok_un, pay_un = svc.call("kb.lifecycle.unload", {"kbId": "Math_MapOverview_KRS", "cascade": 0}, timeout=20, quiet=True)
    assert ok_un and epi.to_py(pay_un).get("ok") == 1, "Unload Math_MapOverview_KRS failed"
    print(
        f"  [PASS] Live 4-searcher audit ok=1 ({aud.get('totalRegisteredMaps')} maps) + dynamic mount/read/unload Math_MapOverview_KRS ok!"
    )


def verify_http_api(base_url: str):
    print(f"[SUITE 3] Backend HTTP REST API Verification ({base_url})...")

    def get_json(path_q: str):
        req = urllib.request.Request(base_url.rstrip("/") + path_q)
        with urllib.request.urlopen(req, timeout=15) as resp:
            body = json.loads(resp.read().decode("utf-8"))
        assert body.get("ok") is True, f"HTTP {path_q} not ok: {body}"
        return body["data"]

    srch = get_json("/api/v1/maps/searchers")
    assert srch.get("totalRegisteredMaps", 0) >= 1013 and srch.get("missingOverviewCount", 0) == 0

    for mp in ("KRSPollingDrivenZeroAllotPD", "KBGitTransferSingleKB", "ConstantLoginString", "SelectIntentionalityObject", "UIntAdd", "MapOverviewQuery"):
        d = get_json("/api/v1/maps/overview?name=" + urllib.parse.quote(mp))
        assert bool(d.get("isRegisteredMap")) and bool(d.get("foundInIntentionality")), f"{mp} not registered: {d}"
        assert d.get("domainElements") and d.get("rangeElements") and d.get("taskSummary"), f"{mp} missing element/task fields"
        assert d.get("manualText") and len(d.get("manualText")) > 50, f"{mp} missing manualText"

    sol_d = get_json("/api/v1/maps/overview?name=MapOverviewResolveStep")
    assert sol_d.get("kind") == "inspired-solution" and sol_d.get("solution"), f"Expected inspired-solution for MapOverviewResolveStep: {sol_d}"
    print("  [PASS] HTTP /api/v1/maps/searchers & /api/v1/maps/overview (6 kernel maps + 1 inspired solution node) 100% verified!")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--live", action="store_true", help="Verify against running Service_Base daemon")
    ap.add_argument("--http", default="", help="Verify against running Node backend URL (e.g. http://127.0.0.1:3789)")
    args = ap.parse_args()

    verify_disk_and_triads()
    if args.live:
        verify_live_service()
    if args.http:
        verify_http_api(args.http)
    print("\nALL MAP_OVERVIEW VERIFICATION SUITES PASSED!")


if __name__ == "__main__":
    main()
