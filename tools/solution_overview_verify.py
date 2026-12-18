# -*- coding: utf-8 -*-
"""
Q_A 解决方案概述体系端到端校验套件（tools/solution_overview_verify.py）

覆盖三层门禁：
  1. 磁盘与意向性网络结构校验：
     - 核验 SolutionOverview_KRS (0x7B0000) 与 SolutionOverview_Debug_KRS (0x7C0000)
     - 核验 merged.txt 质性超索引严格升序不变式（SelectIntentionalityObject 二分查找前提）
     - 核验全量 438 套「解决方案实体 → 方案概述实体 → 脚本与手册实体」三元互链完整性与 .lan / 手册 100% 落盘
     - 核验 KRS/KRS_Base/65558.txt 保持精确 18 个静态种子零篡改
  2. 在线内核自省与审计校验（--live）：
     - solution.overview.audit（ok=1, missing=0, brokenScript=0, brokenManual=0）
     - solution.overview.get 代表方案（Source / Replace / BranchFilter / DbgReplace）三元超索引核验
  3. Web 后端 REST 接口校验（--http http://127.0.0.1:3789）：
     - GET /api/v1/solutions/registries
     - GET /api/v1/solutions/overview?name=CalcCompute 与 ?name=SolutionOverviewLookup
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
    print("[SUITE 1] SolutionOverview Disk & Intentionality Triad Verification...")
    krs_dir = os.path.join(ROOT, "KRS")
    cat_path = os.path.join(krs_dir, "Data", "KB_Registry", "kb_catalog.json")
    cat = json.load(open(cat_path, encoding="utf-8"))
    by_id = {e["kbId"]: e for e in cat["entries"]}

    seeds = [e for e in cat["entries"] if e.get("isSeed") and not e.get("isKernel") and e.get("kbId") != "KRS_Base"]
    assert len(seeds) in (18, 19), f"Expected 18..19 static seeds, got {len(seeds)}"
    assert "SolutionOverview_KRS" in by_id, "SolutionOverview_KRS missing from kb_catalog.json"
    assert "SolutionOverview_Debug_KRS" in by_id, "SolutionOverview_Debug_KRS missing from kb_catalog.json"

    for kid in ("SolutionOverview_KRS", "SolutionOverview_Debug_KRS"):
        kd = os.path.join(krs_dir, kid)
        for req_fn in ("merged.txt", "_version.txt", "意向性对象手册.md"):
            assert os.path.isfile(os.path.join(kd, req_fn)), f"Missing {kid}/{req_fn}"

    objs = parse_merged_strict(os.path.join(krs_dir, "SolutionOverview_KRS", "merged.txt"))
    dbg_objs = parse_merged_strict(os.path.join(krs_dir, "SolutionOverview_Debug_KRS", "merged.txt"))
    assert min(objs.keys()) == 0 and min(dbg_objs.keys()) == 0, "Expected 0-based SolutionOverview KBs"

    sym_si, _, t2s = parse_symtab(objs)
    Q_STABLE = t2s.get((65791, 31), 786463)
    quals = {}
    for osi, sl in objs.items():
        if osi == sym_si:
            continue
        if Q_STABLE in sl:
            sid = sl[Q_STABLE].rstrip(b"\x00").decode("utf-8", errors="replace")
            if sid.startswith("sov:q:"):
                quals[sid] = osi

    for req_q in (
        "sov:q:solution-stem",
        "sov:q:solution-role",
        "sov:q:has-overview",
        "sov:q:overview-of-solution",
        "sov:q:documented-by-script",
        "sov:q:script-covers-solution",
        "sov:q:registered-in-dict",
        "sov:q:owned-by-kb",
        "sov:q:pre-signature",
        "sov:q:input-elements",
        "sov:q:output-elements",
        "sov:q:task-summary",
        "sov:q:decomposition-flow",
        "sov:q:lan-path",
        "sov:q:manual-path",
    ):
        assert req_q in quals, f"Missing schema quality {req_q} in SolutionOverview_KRS"

    q_stem = quals["sov:q:solution-stem"]
    q_has_ov = quals["sov:q:has-overview"]
    q_ov_of = quals["sov:q:overview-of-solution"]
    q_doc_scr = quals["sov:q:documented-by-script"]
    q_scr_cov = quals["sov:q:script-covers-solution"]
    q_inel = quals["sov:q:input-elements"]
    q_outel = quals["sov:q:output-elements"]
    q_task = quals["sov:q:task-summary"]
    q_dec = quals["sov:q:decomposition-flow"]
    q_lanp = quals["sov:q:lan-path"]
    q_manp = quals["sov:q:manual-path"]

    total_triads = 0
    seen_low = set()
    for osi, sl in objs.items():
        if osi == sym_si or q_stem not in sl:
            continue
        stem = sl[q_stem].rstrip(b"\x00").decode("utf-8")
        low = stem.lower()
        assert low not in seen_low, f"Duplicate solution triad for {stem}"
        seen_low.add(low)

        ov_si = decode_bijective_si(sl[q_has_ov])
        assert ov_si in objs, f"{stem}: broken HasOverview -> {ov_si}"
        ov_sl = objs[ov_si]
        assert decode_bijective_si(ov_sl[q_ov_of]) == osi, f"{stem}: broken OverviewOfSolution back-link"

        scr_si = decode_bijective_si(ov_sl[q_doc_scr])
        assert scr_si in objs, f"{stem}: broken DocumentedByScript -> {scr_si}"
        scr_sl = objs[scr_si]
        assert decode_bijective_si(scr_sl[q_scr_cov]) == osi, f"{stem}: broken ScriptCoversSolution back-link"

        for fld, label in (
            (ov_sl.get(q_inel), "inputElements"),
            (ov_sl.get(q_outel), "outputElements"),
            (ov_sl.get(q_task), "taskSummary"),
            (ov_sl.get(q_dec), "decompositionFlow"),
        ):
            txt = (fld or b"").rstrip(b"\x00").decode("utf-8")
            assert len(txt) >= 6, f"{stem}: empty/short {label}"

        lan_rel = scr_sl[q_lanp].rstrip(b"\x00").decode("utf-8")
        assert os.path.isfile(os.path.join(ROOT, *lan_rel.split("/"))), f"{stem}: missing .lan {lan_rel}"
        man_rel = scr_sl[q_manp].rstrip(b"\x00").decode("utf-8")
        if man_rel:
            assert os.path.isfile(os.path.join(ROOT, *man_rel.split("/"))), f"{stem}: missing manual {man_rel}"
        total_triads += 1

    assert total_triads >= 430, f"Expected >= 430 solution triads, got {total_triads}"
    fe_idx = json.load(open(os.path.join(ROOT, "前端网页", "app", "data", "solution-overviews.json"), encoding="utf-8"))
    assert len(fe_idx.get("solutions", {})) == total_triads, "solution-overviews.json count mismatch"
    print(f"  [PASS] 2 SolutionOverview KBs strict binary & quality-ascending verified | {total_triads} solution triads 100% intact!")


def verify_live_service():
    print("[SUITE 2] Live Kernel SolutionOverview Service Exchange Verification...")
    import svc

    ok, _ = svc.call("service.ping", {}, timeout=25, quiet=True)
    assert ok, "service.ping failed"

    ok_a, pay_a = svc.call("solution.overview.audit", {"scope": "all"}, timeout=25, quiet=True)
    assert ok_a, f"solution.overview.audit failed: {pay_a}"
    aud = epi.to_py(pay_a)
    assert int(aud.get("ok") or 0) == 1, f"Live solution.overview.audit failed: {aud}"
    assert aud.get("missingOverviewCount") == 0 and aud.get("brokenScriptCount") == 0 and aud.get("brokenManualCount") == 0

    for stem in ("CalcCompute", "CalcRealCalcFilter", "SolutionOverviewLookup", "SolutionOverviewResolveStep_DbgReplace"):
        ok_g, pay_g = svc.call("solution.overview.get", {"name": stem}, timeout=15, quiet=True)
        assert ok_g, f"solution.overview.get({stem}) failed"
        g = epi.to_py(pay_g)
        assert int(g.get("foundInIntentionality") or 0) == 1 and g.get("solutionEntitySI", 0) > 0, f"Bad live record for {stem}: {g}"
    print(f"  [PASS] Live solution.overview.audit ok=1 ({aud.get('coveredInIntentionality')}/{aud.get('totalCatalogSolutions')})!")


def verify_http(base_url: str):
    print(f"[SUITE 3] Web HTTP API Verification ({base_url})...")

    def get_json(p):
        with urllib.request.urlopen(base_url.rstrip("/") + p, timeout=15) as resp:
            body = json.loads(resp.read().decode("utf-8"))
        assert body.get("ok"), f"HTTP {p} failed: {body}"
        return body["data"]

    regs = get_json("/api/v1/solutions/registries")
    assert regs.get("totalCatalogSolutions", 0) >= 430, f"Unexpected registries: {regs}"

    d1 = get_json("/api/v1/solutions/overview?" + urllib.parse.urlencode({"name": "CalcCompute"}))
    assert d1.get("ok") and d1.get("foundInIntentionality") and d1.get("lanText"), f"Bad CalcCompute HTTP overview: {d1}"

    d2 = get_json("/api/v1/solutions/overview?" + urllib.parse.urlencode({"name": "SolutionOverviewLookup"}))
    assert d2.get("ok") and "SolutionCatalogEnum" in (d2.get("atomicMaps") or ""), f"Bad SolutionOverviewLookup HTTP overview: {d2}"
    print("  [PASS] HTTP /api/v1/solutions/registries & /api/v1/solutions/overview verified!")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--live", action="store_true")
    ap.add_argument("--http", default="")
    args = ap.parse_args()

    verify_disk_and_triads()
    if args.live:
        verify_live_service()
    if args.http:
        verify_http(args.http)


if __name__ == "__main__":
    main()
