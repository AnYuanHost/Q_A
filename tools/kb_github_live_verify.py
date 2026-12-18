# -*- coding: utf-8 -*-
"""Live End-to-End Verification Suite for Q_A_KRS GitHub Sync, Per-KB Release Packages,
Version Detection, and Complex Multi-Layer Dependency Network Publish / Top-Down Cascade Load /
Bottom-Up Reverse-Topological Cascade Unload / Bottom-Layer Hot Upgrade.

Target Repository: https://github.com/AnYuanHost/Q_A_KRS

Dependency Network Topology Tested (5 KBs, 4 Layers, 7 Inter-KB Edges: Diamond + 2 Cross-Layer Skip Edges):

                       [GitHubNetTop_KRS] (L3, 0xA10000: GitHubNetTopSolve)
                        /        |        \\
                       v         |         v
      [GitHubNetLeft_KRS]        |   [GitHubNetRight_KRS] (L2, 0x9F0000 / 0xA00000)
               \\                 v         /       |
                \\-----> [GitHubNetHub_KRS] <-------/  (L1, 0x9E0000: GitHubNetHubCompute)
                                 |                 |
                                 v                 v
                       [GitHubSyncDemo_KRS] <------/  (L0, 0x790000: GitHubDemoCompute)
                                 |
                                 v
                  (Bootstrap_KRS 65595, Constant_KRS 65618)

Suites:
  [SUITE 1] Live Roster Pull from GitHub (`KBSyncPullRoster`).
  [SUITE 2] Live GitHub Release Package Sync & Mount across 3 Profiles (`PureData`, `SolutionLib`, `PluginDll`).
  [SUITE 3] Baseline Version Detection (`KBVersion_KRS`).
  [SUITE 4] 5-KB Complex Dependency Network Rapid Build, GitHub Publication (`KBPublishRegisterKB`),
            & Clean-Machine Top-Down Cascade Download + Load (loading ONLY `GitHubNetTop_KRS` triggers
            downloading & mounting all 5 KBs in topological order + 4-layer `GitHubNetTopSolve` execution).
  [SUITE 5] Reverse-Dependency Rejection Guard (`cascade=False` -> `409`), Mid-Layer Partial Subgraph
            Cascade Unload (`GitHubNetLeft_KRS` -> unloads `Top + Left`, keeps `Right + Hub + Base` live),
            Incremental Top Reload, & Bottom-Layer Full 5-KB Reverse-Topological Cascade Unload
            (unloading `GitHubSyncDemo_KRS` -> unloads `Top -> Left/Right -> Hub -> Base` via both
            `kb.lifecycle.unload` and Q&A `.lan` `KBUnloadRequest`).
  [SUITE 6] Bottom-Layer Hot Version Upgrade (`GitHubSyncDemo_KRS` +1000 -> +2001 on GitHub) with
            Automatic Cascade Unload, Release Pull & Full 5-KB Forward-Topological Re-Mount.
  [SUITE 7] Core `KRS_Base` (`65558.txt` / `65537.txt` / `65539.txt`) Zero-Pollution Invariant.
"""
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)

import dbg_case_run as dcr
import kb_github_publisher as pub
import kb_lifecycle_e2e as kle
import kb_lifecycle_suite_gen as klsg
import krs_fold_si as kf

GITHUB_REPO_URL = "https://github.com/AnYuanHost/Q_A_KRS.git"

# 5-KB Complex Dependency DAG Specification (ordered bottom-up L0 -> L3)
NET_KBS = [
    {
        "kbId": "GitHubSyncDemo_KRS",
        "name": "GitHub远端同步演示知识库",
        "layer": "L0",
        "offset": 0x790000,
        "solStem": "GitHubDemoCompute",
        "constVal": 1000,
        "subCall": None,
        "postAdd": None,
        "depKBIds": ["Bootstrap_KRS", "Constant_KRS"],
        "netParents": [],
        "conceptTitle": "远端知识包网络底层基石契约",
        "domainTag": "dom.github.net.base",
    },
    {
        "kbId": "GitHubNetHub_KRS",
        "name": "GitHub网络中枢枢纽知识库",
        "layer": "L1",
        "offset": 0x9E0000,
        "solStem": "GitHubNetHubCompute",
        "constVal": 20,
        "subCall": "GitHubDemoCompute",
        "postAdd": None,
        "depKBIds": ["Bootstrap_KRS", "Constant_KRS", "GitHubSyncDemo_KRS"],
        "netParents": ["GitHubSyncDemo_KRS"],
        "conceptTitle": "远端知识包网络中枢汇聚协议",
        "domainTag": "dom.github.net.hub",
    },
    {
        "kbId": "GitHubNetLeft_KRS",
        "name": "GitHub网络左翼推演知识库",
        "layer": "L2-Left",
        "offset": 0x9F0000,
        "solStem": "GitHubNetLeftCompute",
        "constVal": 300,
        "subCall": "GitHubNetHubCompute",
        "postAdd": None,
        "depKBIds": ["Bootstrap_KRS", "Constant_KRS", "GitHubNetHub_KRS"],
        "netParents": ["GitHubNetHub_KRS"],
        "conceptTitle": "远端知识包网络左翼推演分支",
        "domainTag": "dom.github.net.left",
    },
    {
        "kbId": "GitHubNetRight_KRS",
        "name": "GitHub网络右翼校验知识库",
        "layer": "L2-Right",
        "offset": 0xA00000,
        "solStem": "GitHubNetRightCompute",
        "constVal": 4000,
        "subCall": None,  # Composes cleanly on top of Left/standalone input while holding L2->L1 & L2->L0 DAG edges
        "postAdd": None,
        "depKBIds": ["Bootstrap_KRS", "Constant_KRS", "GitHubNetHub_KRS", "GitHubSyncDemo_KRS"],
        "netParents": ["GitHubNetHub_KRS", "GitHubSyncDemo_KRS"],
        "conceptTitle": "远端知识包网络右翼跨层校验分支",
        "domainTag": "dom.github.net.right",
    },
    {
        "kbId": "GitHubNetTop_KRS",
        "name": "GitHub网络顶层编排知识库",
        "layer": "L3-Top",
        "offset": 0xA10000,
        "solStem": "GitHubNetTopSolve",
        "constVal": 50000,
        "subCall": "GitHubNetLeftCompute",
        "postAdd": "GitHubNetRightCompute",
        "depKBIds": [
            "Bootstrap_KRS",
            "Constant_KRS",
            "GitHubNetLeft_KRS",
            "GitHubNetRight_KRS",
            "GitHubNetHub_KRS",
        ],
        "netParents": ["GitHubNetLeft_KRS", "GitHubNetRight_KRS", "GitHubNetHub_KRS"],
        "conceptTitle": "远端知识包网络顶层多路编排总纲",
        "domainTag": "dom.github.net.top",
    },
]

NET_KB_IDS = [s["kbId"] for s in NET_KBS]
BASE_KB_ID = "GitHubSyncDemo_KRS"
HUB_KB_ID = "GitHubNetHub_KRS"
LEFT_KB_ID = "GitHubNetLeft_KRS"
RIGHT_KB_ID = "GitHubNetRight_KRS"
TOP_KB_ID = "GitHubNetTop_KRS"
TOP_KB_NAME = "GitHub网络顶层编排知识库"
TOP_SOL_STEM = "GitHubNetTopSolve"

# Directed dependency edges (Child depends on Parent -> Parent must load BEFORE Child, Child must unload BEFORE Parent)
DAG_EDGES = [
    (HUB_KB_ID, BASE_KB_ID),
    (LEFT_KB_ID, HUB_KB_ID),
    (RIGHT_KB_ID, HUB_KB_ID),
    (RIGHT_KB_ID, BASE_KB_ID),
    (TOP_KB_ID, LEFT_KB_ID),
    (TOP_KB_ID, RIGHT_KB_ID),
    (TOP_KB_ID, HUB_KB_ID),
]


def out(msg):
    print(msg, flush=True)


def sha256_file(path):
    return hashlib.sha256(open(path, "rb").read()).hexdigest()


def expected_top_result(in_val, base_const):
    # Base(in_val) = in_val + base_const
    # Hub(in_val)  = Base(in_val) + 20
    # Left(in_val) = Hub(in_val) + 300
    # Right(Left)  = Left + 4000
    # Top(in_val)  = Right(Left(in_val)) + 50000
    return (((in_val + base_const) + 20) + 300) + 4000 + 50000


def render_kb_solution_files(spec, const_val):
    stem = spec["solStem"]
    sub1 = spec["subCall"]
    sub2 = spec["postAdd"]

    if sub1 is None and sub2 is None:
        lan_lines = [
            "{",
            f"\t{stem}",
            "\t( InVal )",
            "\tOutVal",
            "\tPending",
            "}",
            "{",
            "\tUIntFromStream",
            "\t( AddendTxt )",
            "\tAddendU",
            "\tTractable",
            "\tUIntAdd",
            "\t( InVal AddendU )",
            "\tOutVal",
            "\tTraUntractable",
            "}",
            "",
        ]
        pi_lines = [
            "EmptyElement EmptyElement Null Unlimited Common",
            f"InVal String Slot_InVal_{stem} Unlimited Login",
            f"AddendTxt String {int(const_val)} Unlimited Common",
            f"AddendU String Slot_AddendU_{stem} Unlimited Login",
            f"OutVal String Slot_OutVal_{stem} Unlimited Login",
            "",
        ]
    elif sub1 is not None and sub2 is None:
        lan_lines = [
            "{",
            f"\t{stem}",
            "\t( InVal )",
            "\tOutVal",
            "\tPending",
            "}",
            "{",
            "\tUIntFromStream",
            "\t( AddendTxt )",
            "\tAddendU",
            "\tTractable",
            f"\t{sub1}",
            "\t( InVal )",
            "\tSubRes1",
            "\tUntractable",
            "\tUIntAdd",
            "\t( SubRes1 AddendU )",
            "\tOutVal",
            "\tTraUntractable",
            "}",
            "",
        ]
        pi_lines = [
            "EmptyElement EmptyElement Null Unlimited Common",
            f"InVal String Slot_InVal_{stem} Unlimited Login",
            f"AddendTxt String {int(const_val)} Unlimited Common",
            f"AddendU String Slot_AddendU_{stem} Unlimited Login",
            f"SubRes1 String Slot_SubRes1_{stem} Unlimited Login",
            f"OutVal String Slot_OutVal_{stem} Unlimited Login",
            "",
        ]
    else:
        lan_lines = [
            "{",
            f"\t{stem}",
            "\t( InVal )",
            "\tOutVal",
            "\tPending",
            "}",
            "{",
            "\tUIntFromStream",
            "\t( AddendTxt )",
            "\tAddendU",
            "\tTractable",
            f"\t{sub1}",
            "\t( InVal )",
            "\tSubRes1",
            "\tUntractable",
            f"\t{sub2}",
            "\t( SubRes1 )",
            "\tSubRes2",
            "\tUntractable",
            "\tUIntAdd",
            "\t( SubRes2 AddendU )",
            "\tOutVal",
            "\tTraUntractable",
            "}",
            "",
        ]
        pi_lines = [
            "EmptyElement EmptyElement Null Unlimited Common",
            f"InVal String Slot_InVal_{stem} Unlimited Login",
            f"AddendTxt String {int(const_val)} Unlimited Common",
            f"AddendU String Slot_AddendU_{stem} Unlimited Login",
            f"SubRes1 String Slot_SubRes1_{stem} Unlimited Login",
            f"SubRes2 String Slot_SubRes2_{stem} Unlimited Login",
            f"OutVal String Slot_OutVal_{stem} Unlimited Login",
            "",
        ]
    return "\n".join(lan_lines), "\n".join(pi_lines)


def build_network_kbs_in_isolated_builder(semver, base_addend_const, only_base=False):
    """Rapidly build/compile all 5 KBs of the complex dependency network (or just updated L0 Base
    when `only_base=True`) inside an isolated builder workspace so main KRS_Base 65558.txt is untouched.
    Returns dict `{kbId: staged_dir_path}`.
    """
    builder_root = os.path.join(
        tempfile.gettempdir(), f"qa_net_kb_builder_{os.getpid()}_{int(time.time()*1000)%100000}"
    )
    if os.path.isdir(builder_root):
        shutil.rmtree(builder_root, ignore_errors=True)

    os.makedirs(os.path.join(builder_root, "x64", "Release"), exist_ok=True)
    os.makedirs(os.path.join(builder_root, "x64", "Debug"), exist_ok=True)
    for exe_nm in ("Service_Base.exe", "Bootstrap_Base.exe"):
        sp = os.path.join(ROOT, "x64", "Release", exe_nm)
        if os.path.isfile(sp):
            shutil.copy2(sp, os.path.join(builder_root, "x64", "Release", exe_nm))
    for dll_nm in (
        "Service_Base.dll",
        "Bootstrap_Base.dll",
        "Constant_Base.dll",
        "Context_Base.dll",
        "Workshop_Base.dll",
    ):
        sp = os.path.join(ROOT, "x64", "Debug", dll_nm)
        if os.path.isfile(sp):
            shutil.copy2(sp, os.path.join(builder_root, "x64", "Debug", dll_nm))
    os.makedirs(os.path.join(builder_root, "KRS", "Data"), exist_ok=True)
    for seed_dir in klsg.SEED_KB_DIRS | {"KRS_Base"}:
        src_d = os.path.join(ROOT, "KRS", seed_dir)
        if os.path.isdir(src_d):
            shutil.copytree(src_d, os.path.join(builder_root, "KRS", seed_dir))
    shutil.copytree(
        os.path.join(ROOT, "KRS", "Data", "KRS_Solution"),
        os.path.join(builder_root, "KRS", "Data", "KRS_Solution"),
    )
    main_cat = json.load(
        open(
            os.path.join(ROOT, "KRS", "Data", "KB_Registry", "kb_catalog.json"),
            encoding="utf-8",
        )
    )
    seed_only_cat = {
        "schemaVersion": 1,
        "entries": [e for e in main_cat["entries"] if e.get("isSeed")],
    }
    pub.write_utf8_nobom(
        os.path.join(builder_root, "KRS", "Data", "KB_Registry", "kb_catalog.json"),
        json.dumps(seed_only_cat, ensure_ascii=False, indent=2) + "\n",
    )
    exch = os.path.join(builder_root, "KRS", "Service_Exchange")
    os.makedirs(os.path.join(exch, "requests"), exist_ok=True)
    os.makedirs(os.path.join(exch, "responses"), exist_ok=True)
    pub.write_utf8_nobom(os.path.join(exch, "allow_post.txt"), "*\n")

    exe = os.path.join(builder_root, "x64", "Release", "Service_Base.exe")
    log_p = os.path.join(builder_root, "builder.log")
    logf = open(log_p, "wb")
    env = dict(os.environ, QI_GUI_HEADLESS="1", QA_ALLOW_ALL_POST="1")
    proc = subprocess.Popen(
        [exe, "--daemon", "--sandbox"],
        cwd=os.path.dirname(exe),
        env=env,
        stdout=logf,
        stderr=subprocess.STDOUT,
    )

    prev_exch = os.environ.get("SVC_EXCHANGE_DIR")
    prev_qa_exch = os.environ.get("QA_EXCHANGE_DIR")
    import svc

    old_reqd, old_rspd = svc.REQD, svc.RSPD
    target_specs = [NET_KBS[0]] if only_base else NET_KBS
    built_Info = {}  # kbId -> {ent_id, ctx_id, concept_si, dir}
    staged_outputs = {}

    try:
        os.environ["SVC_EXCHANGE_DIR"] = exch
        os.environ["QA_EXCHANGE_DIR"] = exch
        svc.REQD = os.path.join(exch, "requests")
        svc.RSPD = os.path.join(exch, "responses")
        ready = False
        for _ in range(60):
            time.sleep(0.2)
            try:
                ok, _ = svc.call("service.ping", {}, timeout=2, quiet=True)
                if ok:
                    ready = True
                    break
            except Exception:
                pass
        assert ready, "Builder daemon failed to start"

        for spec in target_specs:
            kb_id = spec["kbId"]
            kb_name = spec["name"]
            off = spec["offset"]
            sol_stem = spec["solStem"]
            cval = int(base_addend_const) if kb_id == BASE_KB_ID else int(spec["constVal"])

            dep_entries = [65595, 65618]
            for p_kb in spec["netParents"]:
                if p_kb in built_Info:
                    dep_entries.append(built_Info[p_kb]["ent_id"])

            ok_cr, pay_cr = kle.call_py(
                svc,
                "assist.kb.create",
                {
                    "name": kb_name,
                    "folder": "..\\..\\KRS\\" + kb_id,
                    "offset": off,
                    "depends": dep_entries,
                },
            )
            assert ok_cr and isinstance(pay_cr, dict), f"assist.kb.create({kb_id}) failed: {pay_cr}"
            ent_id = int(pay_cr.get("entry") or pay_cr.get("id") or 0)
            ctx_id = int(pay_cr.get("context") or 0)
            if not ent_id or not ctx_id:
                ok_ls, rows = kle.call_py(svc, "kbase.list", {})
                assert ok_ls
                hit = [r for r in rows if r.get("name") == kb_name][0]
                ent_id, ctx_id = int(hit["id"]), int(hit["context"])

            # Create primary domain concept + solution contract objects
            ok_c1, pay_c1 = kle.call_py(
                svc, "kb.obj.create", {"entry": ent_id, "name": spec["conceptTitle"]}
            )
            assert ok_c1 and isinstance(pay_c1, dict)
            concept_si = int(pay_c1.get("si") or 0)
            kle.call_py(
                svc,
                "kb.obj.put",
                {
                    "entry": ent_id,
                    "si": concept_si,
                    "quality": off + 2,
                    "text": f"{kb_name} ({spec['layer']}, v{semver}): parents={spec['netParents']}",
                },
            )
            # Link cross-KB intentionality references to each parent KB's primary concept object!
            for idx_p, p_kb in enumerate(spec["netParents"]):
                if p_kb in built_Info and built_Info[p_kb]["concept_si"]:
                    kle.call_py(
                        svc,
                        "kb.obj.put",
                        {
                            "entry": ent_id,
                            "si": concept_si,
                            "quality": off + 10 + idx_p,
                            "dataSI": built_Info[p_kb]["concept_si"],
                        },
                    )

            ok_c2, pay_c2 = kle.call_py(
                svc, "kb.obj.create", {"entry": ent_id, "name": f"{sol_stem}方案契约"}
            )
            assert ok_c2 and isinstance(pay_c2, dict)
            sol_concept_si = int(pay_c2.get("si") or 0)
            kle.call_py(
                svc,
                "kb.obj.put",
                {
                    "entry": ent_id,
                    "si": sol_concept_si,
                    "quality": off + 2,
                    "text": f"{sol_stem}: layer={spec['layer']} const={cval} sub={spec['subCall']} post={spec['postAdd']}",
                },
            )

            # Write & archive `.lan` / `.pi` solution
            kb_dir = os.path.join(builder_root, "KRS", kb_id)
            sol_sub = os.path.join(kb_dir, "solutions")
            os.makedirs(sol_sub, exist_ok=True)
            lan_text, pi_text = render_kb_solution_files(spec, cval)
            lan_p = os.path.join(sol_sub, sol_stem + ".lan")
            pi_p = os.path.join(sol_sub, sol_stem + ".pi")
            pub.write_utf8_nobom(lan_p, lan_text)
            pub.write_utf8_nobom(pi_p, pi_text)

            ok_ar, pay_ar = kle.call_py(
                svc,
                "ws.sol.archive",
                {
                    "context": ctx_id,
                    "entry": ent_id,
                    "kbFolder": "..\\..\\KRS\\" + kb_id,
                    "kbOffset": off,
                    "name": sol_stem,
                    "lan": os.path.abspath(lan_p),
                    "pi": os.path.abspath(pi_p),
                },
            )
            assert ok_ar, f"ws.sol.archive({kb_id}/{sol_stem}) failed: {pay_ar}"

            # ConnInfo (`66170` intentionality dep when netParents non-empty, `66171` script dep = True)
            has_intent_dep = len(spec["netParents"]) > 0
            ok_ci, pay_ci = kle.call_py(
                svc, "kb.obj.create", {"entry": ent_id, "name": "ConnInfo"}
            )
            assert ok_ci and isinstance(pay_ci, dict) and pay_ci.get("si")
            conn_si = int(pay_ci["si"])
            conn_map = {"2": 1}
            for p_kb in spec["netParents"]:
                if p_kb in built_Info:
                    conn_map[str(built_Info[p_kb]["ent_id"])] = 3
            for q_ci, v_ci in [
                (786463, "ConnInfo"),
                (786464, "连接信息"),
                (
                    786466,
                    "连接信息：记录本知识库对外依赖的判定结果。槽 66170=意向性依赖类型、66171=脚本语言依赖类型，布尔质料 true 表示满足该依赖；缺槽即不满足。",
                ),
                (off + 4, "连接信息"),
                (66224, json.dumps(conn_map)),
            ]:
                kle.call_py(
                    svc,
                    "kb.obj.put",
                    {"entry": ent_id, "si": conn_si, "quality": q_ci, "data": v_ci},
                )
            if has_intent_dep:
                kle.call_py(
                    svc,
                    "kb.obj.put",
                    {"entry": ent_id, "si": conn_si, "quality": 66170, "dataBool": True},
                )
            kle.call_py(
                svc,
                "kb.obj.put",
                {"entry": ent_id, "si": conn_si, "quality": 66171, "dataBool": True},
            )

            # CategoryInfo
            delegated = {
                "KRS_Base": "系统内核知识库：基础算术映射协同(UIntAdd/UIntFromStream)",
                "Bootstrap_KRS": "引导知识库：自举启发替换协同",
                "Constant_KRS": "常量加载知识库：常量流解析协同",
            }
            for p_kb in spec["netParents"]:
                p_nm = [x["name"] for x in NET_KBS if x["kbId"] == p_kb][0]
                delegated[p_kb] = f"{p_nm}：跨层依赖子任务与概念协同"

            scope_json = json.dumps(
                {
                    "kbDir": kb_id,
                    "kbName": kb_name,
                    "entry": ent_id,
                    "offsetHex": f"0x{off:06X}",
                    "objectCount": 8,
                    "coreTypes": [spec["conceptTitle"], f"{sol_stem}方案契约"],
                    "coreQualities": ["CannedData", "ShowStream"],
                    "summary": f"{kb_name}（{spec['layer']}，私域段 0x{off:06X}），验证复杂依赖网络远端同步、拓扑加载与逆拓扑级联卸载。",
                },
                ensure_ascii=False,
                separators=(",", ":"),
            )
            services_json = json.dumps(
                {
                    "serviceMode": "SolutionLibrary",
                    "exportedMaps": [],
                    "ownedSolutions": [sol_stem],
                    "acceptedTasks": [sol_stem],
                    "conceptTopics": [kb_name, kb_id, sol_stem, spec["layer"], "GitHub复杂依赖网络同步"],
                },
                ensure_ascii=False,
                separators=(",", ":"),
            )
            boundary_json = json.dumps(
                {
                    "inScope": f"受理 {sol_stem}（{spec['layer']} 层，v{semver}）网络协同计算与依赖治理验证请求。",
                    "outOfScope": "不直接承载底层 C++ 算术原语或静态内核种子管理职责。",
                    "delegatedTo": delegated,
                    "rejectRule": "凡不命中本库归档方案与概念主题，且不属于 delegatedTo 协同委派目标的请求，一律判定 OutOfScope(0)。",
                },
                ensure_ascii=False,
                separators=(",", ":"),
            )
            ok_cat_reg, pay_cat_reg = kle.call_py(
                svc,
                "category.register",
                {
                    "entry": ent_id,
                    "domain": f"dom.domain|{kb_name}({spec['layer']})",
                    "conceptScope": scope_json,
                    "providedServices": services_json,
                    "boundaryPolicy": boundary_json,
                    "doc": f"【自身范畴认识】{kb_name}（{kb_id}，{spec['layer']}，v{semver}）：归档方案 {sol_stem}，上游依赖 {spec['depKBIds']}。",
                    "merge": True,
                },
            )
            assert ok_cat_reg and isinstance(pay_cat_reg, dict), f"category.register({kb_id}) failed: {pay_cat_reg}"

            # Adopt loose <SI>.txt, resync ISID, and merge into single-file merged.txt
            ok_ob, cur_ob = kle.call_py(svc, "kbase.objects", {"context": ctx_id})
            in_mem = {
                int(x["si"])
                for x in (cur_ob or [])
                if isinstance(x, dict) and x.get("si")
            }
            loose_sis = sorted(
                int(fn[:-4])
                for fn in os.listdir(kb_dir)
                if fn.endswith(".txt") and fn[:-4].isdigit() and int(fn[:-4]) >= 0x10000
            )
            for si in loose_sis:
                if si not in in_mem:
                    kle.call_py(svc, "kb.obj.adopt", {"entry": ent_id, "si": si})
                    in_mem.add(si)
            max_si = max(in_mem | set(loose_sis))
            kle.call_py(svc, "kb.obj.resync", {"entry": ent_id, "endSI": max_si})
            ok_mg, pay_mg = kle.call_py(svc, "kbase.merge", {"entry": ent_id})
            assert ok_mg, f"kbase.merge({kb_id}) failed: {pay_mg}"

            built_Info[kb_id] = {
                "ent_id": ent_id,
                "ctx_id": ctx_id,
                "concept_si": concept_si,
                "dir": kb_dir,
                "cval": cval,
            }

        # Cleanly shut down builder daemon before folding scatter files & writing manuals
        try:
            svc.call("service.shutdown", {}, timeout=3, quiet=True)
        except Exception:
            pass
        time.sleep(0.3)
        proc.kill()
        logf.close()

        for spec in target_specs:
            kb_id = spec["kbId"]
            kb_name = spec["name"]
            off = spec["offset"]
            sol_stem = spec["solStem"]
            info = built_Info[kb_id]
            kb_dir = info["dir"]
            cval = info["cval"]

            mp = os.path.join(kb_dir, "merged.txt")
            recs = kf.merged_records(mp)
            mrec = {si: body for si, body in recs}
            rem_scatter = [
                fn for fn in os.listdir(kb_dir) if fn.endswith(".txt") and fn[:-4].isdigit()
            ]
            folds = {}
            for fn in rem_scatter:
                si = int(fn[:-4])
                fp = os.path.join(kb_dir, fn)
                body = open(fp, "rb").read()
                if si not in mrec or mrec[si] != body:
                    folds[si] = body
            if folds:
                seen = set()
                new_recs = []
                for si, body in recs:
                    new_recs.append((si, folds.pop(si, body)))
                    seen.add(si)
                for si in sorted(folds):
                    if si not in seen:
                        new_recs.append((si, folds[si]))
                kf.write_merged(mp, new_recs)
            for fn in rem_scatter:
                os.remove(os.path.join(kb_dir, fn))

            pub.write_utf8_nobom(os.path.join(kb_dir, "_version.txt"), f"version={semver}\n")
            kb_meta = {
                "kbId": kb_id,
                "name": kb_name,
                "depends": [65595, 65618],  # Dynamic network KB UIDs auto-resolved from dependKBIds by KBPublishAllocOrBumpAnchor!
                "dependKBIds": spec["depKBIds"],
                "domain": spec["domainTag"],
                "summary": (
                    f"{kb_name}（{spec['layer']}，v{semver}）：5库4层菱形+跨层跳边依赖网络节点，"
                    f"归档方案 {sol_stem}，上游依赖 {spec['depKBIds']}。"
                ),
                "keywordsText": f"{kb_id} {kb_name} {sol_stem} {spec['layer']} GitHub Release 复杂依赖网络 拓扑加载 级联卸载",
            }
            pub.write_utf8_nobom(
                os.path.join(kb_dir, "kb_meta.json"),
                json.dumps(kb_meta, ensure_ascii=False, indent=2) + "\n",
            )
            manual_md = "\n".join(
                [
                    f"# {kb_name}（`{kb_id}`）意向性对象手册",
                    "",
                    f"- **网络层级**：`{spec['layer']}`",
                    f"- **私有段基址**：`0x{off:06X}`",
                    f"- **当前语义版本**：`v{semver}`",
                    f"- **前置依赖知识库**：`{', '.join(spec['depKBIds'])}`",
                    f"- **归档可执行解决方案**：`{sol_stem}`（本层常量 `{cval}`，子调用 `{spec['subCall'] or '无'}` / `{spec['postAdd'] or '无'}`）",
                    "",
                    "## 核心意向性对象与归档方案",
                    "",
                    "| 超索引段偏移 | 角色 | 说明 |",
                    "|---|---|---|",
                    f"| `0x{off:06X}` .. `0x{off + 3:06X}` | 基础管理四元组 | `ISIMI` / `One_SuperIndex` / `CannedData` / `SIIDI` |",
                    f"| 领域概念对象 | {spec['conceptTitle']} | 承载跨库意向性依赖边与本层网络协议描述 |",
                    f"| 方案归档根 (`+0x28`) | `{sol_stem}` | 参与 4 层 5 库协同演绎求解与热更新验证 |",
                    "",
                ]
            )
            pub.write_utf8_nobom(os.path.join(kb_dir, "意向性对象手册.md"), manual_md)
            pub.write_utf8_nobom(
                os.path.join(kb_dir, "spec", "network_node_spec.json"),
                json.dumps(
                    {
                        "kbId": kb_id,
                        "name": kb_name,
                        "layer": spec["layer"],
                        "offset": f"0x{off:06X}",
                        "semver": semver,
                        "solution": sol_stem,
                        "constVal": cval,
                        "dependKBIds": spec["depKBIds"],
                    },
                    ensure_ascii=False,
                    indent=2,
                )
                + "\n",
            )

            out_stage = os.path.join(
                tempfile.gettempdir(), f"qa_built_{kb_id}_{semver}_{os.getpid()}"
            )
            if os.path.isdir(out_stage):
                shutil.rmtree(out_stage)
            shutil.copytree(kb_dir, out_stage)
            staged_outputs[kb_id] = out_stage

        return staged_outputs
    finally:
        try:
            proc.kill()
        except Exception:
            pass
        try:
            logf.close()
        except Exception:
            pass
        if prev_exch is not None:
            os.environ["SVC_EXCHANGE_DIR"] = prev_exch
        else:
            os.environ.pop("SVC_EXCHANGE_DIR", None)
        if prev_qa_exch is not None:
            os.environ["QA_EXCHANGE_DIR"] = prev_qa_exch
        else:
            os.environ.pop("QA_EXCHANGE_DIR", None)
        svc.REQD, svc.RSPD = old_reqd, old_rspd
        shutil.rmtree(builder_root, ignore_errors=True)


def assert_topological_load_order(order_list):
    pos = {kb: idx for idx, kb in enumerate(order_list)}
    missing = [kb for kb in NET_KB_IDS if kb not in pos]
    assert not missing, f"Missing KBs in topological load list {order_list}: {missing}"
    for child_kb, parent_kb in DAG_EDGES:
        assert pos[parent_kb] < pos[child_kb], (
            f"Topological load order violated for edge {child_kb} -> {parent_kb}: "
            f"idx({parent_kb})={pos[parent_kb]} >= idx({child_kb})={pos[child_kb]} in {order_list}"
        )


def assert_reverse_topological_unload_order(unload_list):
    pos = {kb: idx for idx, kb in enumerate(unload_list)}
    missing = [kb for kb in NET_KB_IDS if kb not in pos]
    assert not missing, f"Missing KBs in cascade unload list {unload_list}: {missing}"
    for child_kb, parent_kb in DAG_EDGES:
        assert pos[child_kb] < pos[parent_kb], (
            f"Reverse-topological unload order violated for edge {child_kb} -> {parent_kb}: "
            f"dependent {child_kb} (idx={pos[child_kb]}) was NOT unloaded before {parent_kb} (idx={pos[parent_kb]}) in {unload_list}"
        )


def main():
    kle.kill_any_service_base()
    need_full_reset = not os.path.isdir(os.path.join(dcr.SANDBOX, "KRS", "KRS_Base"))
    exe = dcr.stage(reset=need_full_reset)
    if not need_full_reset:
        for rel_f in [
            os.path.join("x64", "Release", "Service_Base.exe"),
            os.path.join("x64", "Debug", "Service_Base.dll"),
            os.path.join("x64", "Release", "Bootstrap_Base.exe"),
            os.path.join("x64", "Debug", "Bootstrap_Base.dll"),
            os.path.join("KRS", "Data", "KRS_Solution", "CalculatorStart.lan"),
            os.path.join("KRS", "Data", "KRS_Solution", "CalculatorStart.pi"),
        ]:
            sp = os.path.join(ROOT, rel_f)
            dp = os.path.join(dcr.SANDBOX, rel_f)
            if os.path.isfile(sp):
                os.makedirs(os.path.dirname(dp), exist_ok=True)
                shutil.copy2(sp, dp)
        sync_dirs = [
            os.path.join("KRS", "KRS_Base"),
            os.path.join("KRS", "Data", "KB_Registry"),
            os.path.join("KRS", "Data", "KRS_Solution"),
            os.path.join("KRS", "Epi_Questions_KRS"),
            os.path.join("KRS", "Calc_Service_KRS"),
        ]
        for cdef in klsg.SUITE_CORE_DEFS:
            sync_dirs.append(os.path.join("KRS", cdef["dir"]))
            sync_dirs.append(os.path.join("KRS", cdef["dbg_dir"]))
        for rel_d in sync_dirs:
            kle.sync_dir_fast(os.path.join(ROOT, rel_d), os.path.join(dcr.SANDBOX, rel_d))

    sbx_zpr_dir_pre = os.path.join(dcr.SANDBOX, "KRS", "ZeroPollingRun_KRS")
    sbx_zpr_dll_pre = os.path.join(dcr.SANDBOX, "x64", "Debug", "ZeroPollingRun_Base.dll")
    if os.path.isdir(sbx_zpr_dir_pre):
        shutil.rmtree(sbx_zpr_dir_pre)
    if os.path.isfile(sbx_zpr_dll_pre):
        os.remove(sbx_zpr_dll_pre)

    sbx_krs = os.path.join(dcr.SANDBOX, "KRS")
    for kid in NET_KB_IDS:
        p_kid = os.path.join(sbx_krs, kid)
        if os.path.isdir(p_kid):
            shutil.rmtree(p_kid)
    sbx_staging = os.path.join(sbx_krs, "Data", "KB_Staging")
    if os.path.isdir(sbx_staging):
        shutil.rmtree(sbx_staging, ignore_errors=True)

    exch = dcr.EXCHANGE
    for sub in ("requests", "responses"):
        d = os.path.join(exch, sub)
        os.makedirs(d, exist_ok=True)
        for fn in os.listdir(d):
            try:
                os.remove(os.path.join(d, fn))
            except OSError:
                pass
    own = os.path.join(exch, "owner.txt")
    if os.path.exists(own):
        try:
            os.remove(own)
        except OSError:
            pass

    built_temp_dirs = []
    log_path = os.path.join(dcr.SANDBOX, "kb_github_live_verify.log")
    logf = open(log_path, "wb")
    env = dict(os.environ, QI_GUI_HEADLESS="1", QA_ALLOW_ALL_POST="1")
    proc = subprocess.Popen(
        [exe, "--daemon", "--sandbox"],
        cwd=os.path.dirname(exe),
        env=env,
        stdout=logf,
        stderr=subprocess.STDOUT,
    )
    os.environ["SVC_EXCHANGE_DIR"] = exch
    import svc

    svc.REQD = os.path.join(exch, "requests")
    svc.RSPD = os.path.join(exch, "responses")
    booted = False
    for _ in range(80):
        time.sleep(0.3)
        try:
            ok_p, _ = svc.call("service.ping", {}, timeout=3, quiet=True)
            if ok_p:
                booted = True
                break
        except Exception:
            pass
    if not booted:
        proc.kill()
        logf.close()
        raise RuntimeError("Sandbox daemon failed to boot for kb_github_live_verify")

    try:
        f_65558 = os.path.join(sbx_krs, "KRS_Base", "65558.txt")
        f_65537 = os.path.join(sbx_krs, "KRS_Base", "65537.txt")
        f_65539 = os.path.join(sbx_krs, "KRS_Base", "65539.txt")
        sha_core_before = (
            sha256_file(f_65558),
            sha256_file(f_65537),
            sha256_file(f_65539),
        )

        # Force 100% live GitHub route (Server fallback DISABLED!)
        ok_rt, pay_rt = kle.call_py(
            svc,
            "kb.sync.route",
            {
                "primaryChannel": "git",
                "gitRepoUrl": GITHUB_REPO_URL,
                "serverEndpoint": os.path.join(sbx_krs, "Data", "_DisabledServer"),
                "gitEnabled": True,
                "serverEnabled": False,
            },
        )
        assert ok_rt, f"kb.sync.route failed: {pay_rt}"
        out(f"[INIT] Configured sandbox sync route -> Git ONLY ({GITHUB_REPO_URL}), Server=DISABLED")

        # =====================================================================
        # SUITE 1: Pull Remote Knowledge Base Roster Live from GitHub (`KBSyncPullRoster`)
        # =====================================================================
        v_ros, _ = kle.run_caller_solution(
            svc,
            "LiveGH_PullRoster1",
            [
                "{", "\tLiveGH_PullRoster1", "\t( DummyIn )", "\tOutCode", "\tPending", "}",
                "{", "\tKBSyncPullRoster", "\t( RosTag )", "\tOutCode", "\tUntractable", "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "RosTag String default_roster Unlimited Common",
                "OutCode UInt 801 Unlimited Login",
            ],
            max_steps=150,
            expect_code=1,
        )
        code_ros = kle.decode_var_uint(v_ros.get("OutCode"))
        staged_roster_p = os.path.join(sbx_krs, "Data", "KB_Staging", "kb_catalog.remote.json")
        assert code_ros == 1 and os.path.isfile(staged_roster_p), f"Roster pull failed: code={code_ros}"
        rem_doc = json.load(open(staged_roster_p, encoding="utf-8"))
        rem_entries = rem_doc.get("entries", [])
        out(
            f"[SUITE 1 PASS] Pulled kb_catalog.remote.json live from GitHub: "
            f"{len(rem_entries)} dynamic KBs indexed (sample releaseUrl={rem_entries[0]['versionInfo'].get('releaseAssetUrl')})"
        )
        assert len(rem_entries) >= 120

        # =====================================================================
        # SUITE 2: Live GitHub Release Download, Verification & Mount (3 Profiles!)
        # =====================================================================
        kle.call_py(svc, "kb.lifecycle.unload", {"kbId": "Epi_Questions_KRS", "cascade": True})
        shutil.rmtree(os.path.join(sbx_krs, "Epi_Questions_KRS"))
        cmap = kle.catalog_map(svc)
        assert cmap["Epi_Questions_KRS"]["isLocalized"] == 0 and cmap["Epi_Questions_KRS"]["isMounted"] == 0

        v_2a, _ = kle.run_caller_solution(
            svc,
            "LiveGH_LoadPureData",
            [
                "{", "\tLiveGH_LoadPureData", "\t( DummyIn )", "\tOutCode", "\tPending", "}",
                "{", "\tKBLoadRequest", "\t( TargetId )", "\tOutCode", "\tUntractable", "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "TargetId String Epi_Questions_KRS Unlimited Common",
                "OutCode UInt 802 Unlimited Login",
            ],
            max_steps=200,
            expect_code=101,
        )
        code_2a = kle.decode_var_uint(v_2a.get("OutCode"))
        cmap = kle.catalog_map(svc)
        out(
            f"[SUITE 2A PASS] PureData GitHub Release sync+mount Epi_Questions_KRS -> "
            f"code={code_2a} isLocalized={cmap['Epi_Questions_KRS']['isLocalized']} isMounted={cmap['Epi_Questions_KRS']['isMounted']}"
        )
        assert code_2a == 101 and cmap["Epi_Questions_KRS"]["isMounted"] == 1

        kle.call_py(svc, "kb.lifecycle.unload", {"kbId": "Calc_Service_KRS", "cascade": True})
        shutil.rmtree(os.path.join(sbx_krs, "Calc_Service_KRS"))
        calc_start_lan = os.path.join(sbx_krs, "Data", "KRS_Solution", "CalculatorStart.lan")
        if os.path.isfile(calc_start_lan):
            os.remove(calc_start_lan)

        v_2b, _ = kle.run_caller_solution(
            svc,
            "LiveGH_SpecifyLoadSolLib",
            [
                "{", "\tLiveGH_SpecifyLoadSolLib", "\t( DummyIn )", "\tOutCode", "\tPending", "}",
                "{", "\tKBTargetSpecifyAndLoad", "\t( QueryStr ModeStr )", "\tOutCode", "\tUntractable", "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "QueryStr String 计算器前后端服务知识库 Unlimited Common",
                "ModeStr String AILlmSelect Unlimited Common",
                "OutCode UInt 803 Unlimited Login",
            ],
            max_steps=220,
            expect_code=113,
        )
        code_2b = kle.decode_var_uint(v_2b.get("OutCode"))
        cmap = kle.catalog_map(svc)
        restored_global_lan = os.path.isfile(calc_start_lan)
        out(
            f"[SUITE 2B PASS] SolutionLib GitHub Release sync+mount Calc_Service_KRS -> "
            f"code={code_2b} isMounted={cmap['Calc_Service_KRS']['isMounted']} restored_CalculatorStart.lan={restored_global_lan}"
        )
        assert code_2b == 113 and cmap["Calc_Service_KRS"]["isMounted"] == 1 and restored_global_lan

        sbx_zpr_dll = os.path.join(dcr.SANDBOX, "x64", "Debug", "ZeroPollingRun_Base.dll")
        cmap_pre_2c = kle.catalog_map(svc)
        assert (
            not os.path.isfile(sbx_zpr_dll)
            and cmap_pre_2c["ZeroPollingRun_KRS"]["isLocalized"] == 0
            and cmap_pre_2c["ZeroPollingRun_KRS"]["isMounted"] == 0
        )

        v_2c, _ = kle.run_caller_solution(
            svc,
            "LiveGH_LoadPluginDll",
            [
                "{", "\tLiveGH_LoadPluginDll", "\t( DummyIn )", "\tOutCode", "\tPending", "}",
                "{", "\tKBLoadRequest", "\t( TargetId )", "\tOutCode", "\tUntractable", "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "TargetId String ZeroPollingRun_KRS Unlimited Common",
                "OutCode UInt 804 Unlimited Login",
            ],
            max_steps=200,
            expect_code=102,
        )
        code_2c = kle.decode_var_uint(v_2c.get("OutCode"))
        cmap = kle.catalog_map(svc)
        dll_restored = os.path.isfile(sbx_zpr_dll)
        out(
            f"[SUITE 2C PASS] PluginDll GitHub Release sync+mount ZeroPollingRun_KRS -> "
            f"code={code_2c} isMounted={cmap['ZeroPollingRun_KRS']['isMounted']} restored_ZeroPollingRun_Base.dll={dll_restored}"
        )
        assert code_2c == 102 and cmap["ZeroPollingRun_KRS"]["isMounted"] == 1 and dll_restored

        # =====================================================================
        # SUITE 3: Baseline Version Detection (`KBVersion_KRS`)
        # =====================================================================
        ok_vc, pay_vc = kle.call_py(
            svc, "kb.version.check", {"kbId": "Calc_Service_KRS", "applyUpdate": False}
        )
        assert ok_vc and pay_vc.get("verdict") == 0
        out(
            f"[SUITE 3 PASS] Baseline version check on Calc_Service_KRS: "
            f"verdict={pay_vc['verdict']} ({pay_vc['summary']}) localRev={pay_vc['localRev']} remoteRev={pay_vc['remoteRev']}"
        )

        # =====================================================================
        # SUITE 4: Build 5-KB Complex Dependency Network (4 Layers, Diamond + 2 Skip Edges),
        #          Publish All 5 KBs via `KBPublishRegisterKB` to GitHub, Wipe All 5 Locally,
        #          and Trigger Full Network Download + Topological Load via Top-Layer KB Only!
        # =====================================================================
        exp_top_v1 = expected_top_result(1, 1000)  # 55321
        out(
            f"[SUITE 4A] Building 5-KB 4-layer diamond+skip-edge dependency network "
            f"({NET_KB_IDS}, expected GitHubNetTopSolve(1)={exp_top_v1})..."
        )
        built_net_v1 = build_network_kbs_in_isolated_builder("1.3.0", 1000, only_base=False)
        built_temp_dirs.extend(built_net_v1.values())

        for kid, stg_dir in built_net_v1.items():
            dst_d = os.path.join(sbx_krs, kid)
            if os.path.isdir(dst_d):
                shutil.rmtree(dst_d)
            shutil.copytree(stg_dir, dst_d)

        published_revs_v1 = {}
        for idx_k, spec in enumerate(NET_KBS):
            kid = spec["kbId"]
            cmap_pre_p = kle.catalog_map(svc, reload_disk=True)
            v_pub, _ = kle.run_caller_solution(
                svc,
                f"LiveGH_PubNetV1_{idx_k}",
                [
                    "{", f"\tLiveGH_PubNetV1_{idx_k}", "\t( DummyIn )", "\tOutCode", "\tPending", "}",
                    "{", "\tKBPublishRegisterKB", "\t( TargetId SemVer )", "\tOutCode", "\tUntractable", "}",
                ],
                [
                    "EmptyElement EmptyElement Null Unlimited Common",
                    f"TargetId String {kid} Unlimited Common",
                    "SemVer String 1.3.0 Unlimited Common",
                    f"OutCode UInt {810 + idx_k} Unlimited Login",
                ],
                max_steps=600,
                timeout=240,
            )
            code_pub = kle.decode_var_uint(v_pub.get("OutCode"))
            cmap_post_p = kle.catalog_map(svc, reload_disk=True)
            assert kid in cmap_post_p, f"{kid} missing from catalog after KBPublishRegisterKB"
            act_rev = int(cmap_post_p[kid]["rev"])
            rel_url = cmap_post_p[kid].get("releaseAssetUrl", "")
            assert code_pub == act_rev + 1 and f"-r{act_rev}.krs.zip" in rel_url, (
                f"Publish {kid} mismatch: code={code_pub}, rev={act_rev}, url={rel_url}"
            )
            published_revs_v1[kid] = act_rev
            out(
                f"  [4B-{idx_k+1}/5] Published {kid} ({spec['layer']}, uid={cmap_post_p[kid]['anchorUid']}, "
                f"rev={act_rev}, deps={cmap_post_p[kid].get('dependKBIds')}) -> {rel_url}"
            )

        producer_cat_path = os.path.join(sbx_krs, "Data", "KB_Registry", "kb_catalog.json")
        producer_cat_v1 = json.load(open(producer_cat_path, encoding="utf-8"))

        # --- 4C: Wipe ALL 5 KBs from disk AND local catalog to simulate a brand-new clean consumer! ---
        def wipe_network_kbs_to_clean_consumer(remove_from_catalog=True):
            for kid in NET_KB_IDS:
                kle.call_py(svc, "kb.lifecycle.unload", {"kbId": kid, "cascade": True})
                p_kid = os.path.join(sbx_krs, kid)
                if os.path.isdir(p_kid):
                    shutil.rmtree(p_kid)
            stg_c = os.path.join(sbx_krs, "Data", "KB_Staging")
            if os.path.isdir(stg_c):
                shutil.rmtree(stg_c)
            if remove_from_catalog:
                cur_doc = json.load(open(producer_cat_path, encoding="utf-8"))
                cur_doc["entries"] = [
                    e for e in cur_doc["entries"] if e.get("kbId") not in NET_KB_IDS
                ]
                pub.write_utf8_nobom(
                    producer_cat_path,
                    json.dumps(cur_doc, ensure_ascii=False, indent=2) + "\n",
                )
            return kle.catalog_map(svc, reload_disk=True)

        cmap_clean = wipe_network_kbs_to_clean_consumer(remove_from_catalog=True)
        for kid in NET_KB_IDS:
            assert kid not in cmap_clean and not os.path.isdir(os.path.join(sbx_krs, kid))
        out(f"[SUITE 4C-prep] Brand-new consumer simulated: all 5 network KBs ({NET_KB_IDS}) absent from disk & catalog.")

        # 1) Pull remote roster from GitHub -> discovers all 5 unlocalized network KBs
        v_ros_net, _ = kle.run_caller_solution(
            svc,
            "LiveGH_NetPullRosterV1",
            [
                "{", "\tLiveGH_NetPullRosterV1", "\t( DummyIn )", "\tOutCode", "\tPending", "}",
                "{", "\tKBSyncPullRoster", "\t( RosTag )", "\tOutCode", "\tUntractable", "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "RosTag String default_roster Unlimited Common",
                "OutCode UInt 820 Unlimited Login",
            ],
            max_steps=150,
            expect_code=1,
        )
        assert kle.decode_var_uint(v_ros_net.get("OutCode")) == 1
        cmap_disc = kle.catalog_map(svc)
        for kid in NET_KB_IDS:
            assert kid in cmap_disc and cmap_disc[kid]["isLocalized"] == 0 and cmap_disc[kid]["isMounted"] == 0

        # 2) Request ONLY the top-layer KB (`GitHubNetTop_KRS`) via Q&A `.lan` `KBTargetSpecifyAndLoad`!
        #    This MUST cascade-download and mount all 4 lower-layer dependencies (`Base`, `Hub`, `Left`, `Right`) first!
        v_load_top_qa, _ = kle.run_caller_solution(
            svc,
            "LiveGH_NetLoadTopQA",
            [
                "{", "\tLiveGH_NetLoadTopQA", "\t( DummyIn )", "\tOutCode", "\tPending", "}",
                "{", "\tKBTargetSpecifyAndLoad", "\t( TopQuery AiMode )", "\tOutCode", "\tUntractable", "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                f"TopQuery String {TOP_KB_NAME} Unlimited Common",
                "AiMode String AILlmSelect Unlimited Common",
                "OutCode UInt 821 Unlimited Login",
            ],
            max_steps=450,
            expect_code=113,  # 10 (specify) + 103 (SolutionLib)
            timeout=240,
        )
        code_top_qa = kle.decode_var_uint(v_load_top_qa.get("OutCode"))
        cmap_qa_mounted = kle.catalog_map(svc)
        for kid in NET_KB_IDS:
            assert (
                cmap_qa_mounted[kid]["isLocalized"] == 1
                and cmap_qa_mounted[kid]["isMounted"] == 1
                and os.path.isfile(os.path.join(sbx_krs, kid, "merged.txt"))
            ), f"Q&A cascade load of {TOP_KB_ID} failed to download/mount dependency {kid}: {cmap_qa_mounted.get(kid)}"
        assert code_top_qa == 113

        # 3) Execute top-level 4-layer orchestration solution `GitHubNetTopSolve(1)` -> expect `55321`!
        v_exec_top1, _ = kle.run_caller_solution(
            svc,
            "LiveGH_ExecNetTopV1",
            [
                "{", "\tLiveGH_ExecNetTopV1", "\t( DummyIn )", "\tOutCode", "\tPending", "}",
                "{", f"\t{TOP_SOL_STEM}", "\t( ArgOne )", "\tOutCode", "\tUntractable", "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "ArgOne UInt 1 Unlimited Common",
                "OutCode UInt 822 Unlimited Login",
            ],
            max_steps=350,
            expect_code=exp_top_v1,
        )
        got_top_v1 = kle.decode_var_uint(v_exec_top1.get("OutCode"))
        out(
            f"[SUITE 4C PASS] Loading ONLY top-layer {TOP_KB_ID} via Q&A flow downloaded & mounted ALL 5 DAG KBs "
            f"from GitHub Releases, and 4-layer {TOP_SOL_STEM}(1) returned {got_top_v1} (expected {exp_top_v1})!"
        )
        assert got_top_v1 == exp_top_v1

        # --- 4D: Wipe all 5 local directories again & verify exact topological load sequence via `kb.lifecycle.load` ---
        cmap_unloc = wipe_network_kbs_to_clean_consumer(remove_from_catalog=False)
        for kid in NET_KB_IDS:
            assert cmap_unloc[kid]["isLocalized"] == 0 and cmap_unloc[kid]["isMounted"] == 0

        ok_ld_host, pay_ld_host = kle.call_py(
            svc, "kb.lifecycle.load", {"kbId": TOP_KB_ID, "mode": "DirectId"}, timeout=240
        )
        assert ok_ld_host and pay_ld_host.get("ok") == 1, f"Host DAG load failed: {pay_ld_host}"
        loaded_seq = pay_ld_host.get("loadedKBs") or []
        assert_topological_load_order(loaded_seq)
        out(
            f"[SUITE 4D PASS] Host topological cascade download+load of {TOP_KB_ID} verified all 7 DAG precedence edges! "
            f"loadedKBs={loaded_seq}"
        )

        # =====================================================================
        # SUITE 5: Reverse-Dependency Rejection Guard, Mid-Layer Partial Subgraph Cascade Unload,
        #          Incremental Top Reload, & Bottom-Layer Full 5-KB Reverse-Topological Cascade Unload!
        # =====================================================================
        # --- 5A: Non-cascade unload of bottom-layer `GitHubSyncDemo_KRS` & mid-layer `GitHubNetHub_KRS` MUST reject (409) ---
        ok_rej_base, pay_rej_base = kle.call_py(
            svc, "kb.lifecycle.unload", {"kbId": BASE_KB_ID, "cascade": False}
        )
        assert (
            ok_rej_base
            and pay_rej_base.get("ok") == 0
            and pay_rej_base.get("code") == 409
            and int(pay_rej_base.get("activeRefCount", 0)) == 2
        ), f"Expected 409 with activeRefCount=2 (Hub + Right skip-edge) on {BASE_KB_ID}, got: {pay_rej_base}"

        ok_rej_hub, pay_rej_hub = kle.call_py(
            svc, "kb.lifecycle.unload", {"kbId": HUB_KB_ID, "cascade": False}
        )
        assert (
            ok_rej_hub
            and pay_rej_hub.get("ok") == 0
            and pay_rej_hub.get("code") == 409
            and int(pay_rej_hub.get("activeRefCount", 0)) == 3
        ), f"Expected 409 with activeRefCount=3 (Left + Right + Top skip-edge) on {HUB_KB_ID}, got: {pay_rej_hub}"

        v_rej_qa, _ = kle.run_caller_solution(
            svc,
            "LiveGH_NetUnloadRejectQA",
            [
                "{", "\tLiveGH_NetUnloadRejectQA", "\t( DummyIn )", "\tOutCode", "\tPending", "}",
                "{", "\tKBUnloadRequest", "\t( BaseId ZeroPol )", "\tOutCode", "\tUntractable", "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                f"BaseId String {BASE_KB_ID} Unlimited Common",
                "ZeroPol UInt 0 Unlimited Common",
                "OutCode UInt 823 Unlimited Login",
            ],
            max_steps=160,
            expect_code=409,
        )
        assert kle.decode_var_uint(v_rej_qa.get("OutCode")) == 409
        out(
            f"[SUITE 5A PASS] Non-cascade unload guard verified: {BASE_KB_ID} blocked (activeRefCount=2: Hub+Right), "
            f"{HUB_KB_ID} blocked (activeRefCount=3: Left+Right+Top), Q&A KBUnloadRequest(policy=0) -> 409."
        )

        # --- 5B: Partial Subgraph Cascade Unload on Mid-Layer `GitHubNetLeft_KRS` ---
        ok_ul_left, pay_ul_left = kle.call_py(
            svc, "kb.lifecycle.unload", {"kbId": LEFT_KB_ID, "cascade": True}
        )
        assert ok_ul_left and pay_ul_left.get("ok") == 1 and pay_ul_left.get("code") == 201
        unld_left_seq = pay_ul_left.get("unloadedKBs") or []
        assert unld_left_seq == [TOP_KB_ID, LEFT_KB_ID], (
            f"Expected partial cascade unload [{TOP_KB_ID}, {LEFT_KB_ID}], got {unld_left_seq}"
        )
        cmap_part = kle.catalog_map(svc)
        assert cmap_part[TOP_KB_ID]["isMounted"] == 0 and cmap_part[LEFT_KB_ID]["isMounted"] == 0
        assert (
            cmap_part[RIGHT_KB_ID]["isMounted"] == 1
            and cmap_part[HUB_KB_ID]["isMounted"] == 1
            and cmap_part[BASE_KB_ID]["isMounted"] == 1
        )

        # Verify surviving sibling branch (`GitHubNetRight_KRS`) & hub (`GitHubNetHub_KRS` -> `GitHubSyncDemo_KRS`) still execute!
        v_surv_right, _ = kle.run_caller_solution(
            svc,
            "LiveGH_ExecSurvivingRight",
            [
                "{", "\tLiveGH_ExecSurvivingRight", "\t( DummyIn )", "\tOutCode", "\tPending", "}",
                "{", "\tGitHubNetRightCompute", "\t( ArgOne )", "\tOutCode", "\tUntractable", "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "ArgOne UInt 1 Unlimited Common",
                "OutCode UInt 824 Unlimited Login",
            ],
            max_steps=160,
            expect_code=4001,
        )
        v_surv_hub, _ = kle.run_caller_solution(
            svc,
            "LiveGH_ExecSurvivingHub",
            [
                "{", "\tLiveGH_ExecSurvivingHub", "\t( DummyIn )", "\tOutCode", "\tPending", "}",
                "{", "\tGitHubNetHubCompute", "\t( ArgOne )", "\tOutCode", "\tUntractable", "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "ArgOne UInt 1 Unlimited Common",
                "OutCode UInt 825 Unlimited Login",
            ],
            max_steps=220,
            expect_code=1021,
        )
        assert kle.decode_var_uint(v_surv_right.get("OutCode")) == 4001
        assert kle.decode_var_uint(v_surv_hub.get("OutCode")) == 1021

        # Incremental reload of `GitHubNetTop_KRS` -> must mount ONLY `[GitHubNetLeft_KRS, GitHubNetTop_KRS]`!
        ok_inc, pay_inc = kle.call_py(
            svc, "kb.lifecycle.load", {"kbId": TOP_KB_ID, "mode": "DirectId"}
        )
        assert ok_inc and pay_inc.get("ok") == 1
        assert pay_inc.get("loadedKBs") == [LEFT_KB_ID, TOP_KB_ID], (
            f"Expected incremental reload [{LEFT_KB_ID}, {TOP_KB_ID}], got {pay_inc.get('loadedKBs')}"
        )
        out(
            f"[SUITE 5B PASS] Partial mid-layer cascade unload of {LEFT_KB_ID} unmounted {unld_left_seq}, "
            f"kept Right(4001) & Hub->Base(1021) alive, and incrementally reloaded {pay_inc.get('loadedKBs')}!"
        )

        # --- 5C: Full 5-KB Bottom-Up Cascade Unload from Bottom-Layer `GitHubSyncDemo_KRS`! ---
        ok_ul_base, pay_ul_base = kle.call_py(
            svc, "kb.lifecycle.unload", {"kbId": BASE_KB_ID, "cascade": True}
        )
        assert (
            ok_ul_base
            and pay_ul_base.get("ok") == 1
            and pay_ul_base.get("code") == 201
            and int(pay_ul_base.get("unloadedCount", 0)) == 5
        ), f"Full cascade unload of {BASE_KB_ID} failed: {pay_ul_base}"
        unld_all_seq = pay_ul_base.get("unloadedKBs") or []
        assert_reverse_topological_unload_order(unld_all_seq)
        cmap_after_ul1 = kle.catalog_map(svc)
        for kid in NET_KB_IDS:
            assert cmap_after_ul1[kid]["isMounted"] == 0

        # Re-mount all 5 KBs via Q&A `KBLoadRequest(TOP_KB_ID)` and test Q&A `.lan` `KBUnloadRequest(BASE_KB_ID, 1)`!
        v_re_qa, _ = kle.run_caller_solution(
            svc,
            "LiveGH_NetReloadForQAUnload",
            [
                "{", "\tLiveGH_NetReloadForQAUnload", "\t( DummyIn )", "\tOutCode", "\tPending", "}",
                "{", "\tKBLoadRequest", "\t( TopId )", "\tOutCode", "\tUntractable", "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                f"TopId String {TOP_KB_ID} Unlimited Common",
                "OutCode UInt 826 Unlimited Login",
            ],
            max_steps=300,
            expect_code=103,
        )
        assert kle.decode_var_uint(v_re_qa.get("OutCode")) == 103
        cmap_remounted = kle.catalog_map(svc)
        for kid in NET_KB_IDS:
            assert cmap_remounted[kid]["isMounted"] == 1

        v_ul_qa, _ = kle.run_caller_solution(
            svc,
            "LiveGH_NetCascadeUnloadBaseQA",
            [
                "{", "\tLiveGH_NetCascadeUnloadBaseQA", "\t( DummyIn )", "\tOutCode", "\tPending", "}",
                "{", "\tKBUnloadRequest", "\t( BaseId OnePol )", "\tOutCode", "\tUntractable", "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                f"BaseId String {BASE_KB_ID} Unlimited Common",
                "OnePol UInt 1 Unlimited Common",
                "OutCode UInt 827 Unlimited Login",
            ],
            max_steps=300,
            expect_code=201,
        )
        assert kle.decode_var_uint(v_ul_qa.get("OutCode")) == 201
        cmap_after_ul2 = kle.catalog_map(svc)
        for kid in NET_KB_IDS:
            assert cmap_after_ul2[kid]["isMounted"] == 0, f"Q&A cascade unload left {kid} mounted!"
        out(
            f"[SUITE 5C PASS] Unloading bottom-layer {BASE_KB_ID} cascade-unloaded ALL 5 network KBs in strict "
            f"reverse-topological order {unld_all_seq} (verified via BOTH host facade & Q&A KBUnloadRequest)!"
        )

        # =====================================================================
        # SUITE 6: Bottom-Layer Hot Version Upgrade (`GitHubSyncDemo_KRS` +1000 -> +2001)
        #          While Entire 5-KB Network Is Mounted -> Cascade Hot Unload + Pull + Full Re-Mount!
        # =====================================================================
        # First mount all 5 KBs at v1.3.0
        ok_m5, _ = kle.call_py(svc, "kb.lifecycle.load", {"kbId": TOP_KB_ID, "mode": "DirectId"})
        assert ok_m5

        exp_top_v2 = expected_top_result(1, 2001)  # 56322
        actual_base_rev1 = published_revs_v1[BASE_KB_ID]
        expected_base_rev2 = actual_base_rev1 + 1
        out(
            f"[SUITE 6A] Upgrading bottom-layer {BASE_KB_ID} to v1.4.0 (rev={expected_base_rev2}, "
            f"addend=2001 -> expected 4-layer {TOP_SOL_STEM}(1)={exp_top_v2}) & publishing to GitHub..."
        )
        built_base_v2 = build_network_kbs_in_isolated_builder("1.4.0", 2001, only_base=True)[BASE_KB_ID]
        built_temp_dirs.append(built_base_v2)

        prod_v2_root = os.path.join(
            tempfile.gettempdir(), f"qa_prod_net_v2_root_{os.getpid()}"
        )
        built_temp_dirs.append(prod_v2_root)
        os.makedirs(os.path.join(prod_v2_root, "Data", "KB_Registry"), exist_ok=True)
        os.makedirs(os.path.join(prod_v2_root, "Data", "KRS_Solution"), exist_ok=True)
        shutil.copytree(built_base_v2, os.path.join(prod_v2_root, BASE_KB_ID))

        prod_cat_doc = json.load(open(producer_cat_path, encoding="utf-8"))
        for pe in prod_cat_doc["entries"]:
            if pe["kbId"] == BASE_KB_ID:
                pe["versionInfo"]["rev"] = expected_base_rev2
                pe["versionInfo"]["semver"] = "1.4.0"
                pe["versionInfo"]["manifestSha256"] = pub.compute_dir_manifest_sha256(
                    os.path.join(prod_v2_root, BASE_KB_ID)
                )
        pub.write_utf8_nobom(
            os.path.join(prod_v2_root, "Data", "KB_Registry", "kb_catalog.json"),
            json.dumps(prod_cat_doc, ensure_ascii=False, indent=2) + "\n",
        )
        subprocess.check_call(
            [
                sys.executable,
                "-X",
                "utf8",
                os.path.join(HERE, "kb_github_publisher.py"),
                "publish-one",
                "--kb",
                BASE_KB_ID,
                "--repo-url",
                GITHUB_REPO_URL,
                "--data-root",
                prod_v2_root,
            ]
        )

        # Pull updated remote roster while all 5 KBs are STILL mounted!
        v_ros_v2, _ = kle.run_caller_solution(
            svc,
            "LiveGH_NetPullRosterV2",
            [
                "{", "\tLiveGH_NetPullRosterV2", "\t( DummyIn )", "\tOutCode", "\tPending", "}",
                "{", "\tKBSyncPullRoster", "\t( RosTag )", "\tOutCode", "\tUntractable", "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "RosTag String default_roster Unlimited Common",
                "OutCode UInt 828 Unlimited Login",
            ],
            max_steps=150,
            expect_code=1,
        )
        assert kle.decode_var_uint(v_ros_v2.get("OutCode")) == 1

        ok_det, pay_det = kle.call_py(
            svc, "kb.version.check", {"kbId": BASE_KB_ID, "applyUpdate": False}
        )
        assert (
            ok_det
            and pay_det.get("verdict") == 1
            and pay_det.get("action") == "OutdatedHot"
            and pay_det.get("localRev") == actual_base_rev1
            and pay_det.get("remoteRev") == expected_base_rev2
        ), f"Unexpected version check on {BASE_KB_ID}: {pay_det}"

        # Run Q&A `.lan` `KBVersionCheckAndUpdate(BASE_KB_ID)` -> cascade-unloads all 5 KBs, pulls new Base Release,
        # and automatically re-mounts Base + Hub + Left + Right + Top in forward topological order!
        expected_hot_code = 1 + expected_base_rev2
        v_hot, _ = kle.run_caller_solution(
            svc,
            "LiveGH_NetHotUpdateBaseV2",
            [
                "{", "\tLiveGH_NetHotUpdateBaseV2", "\t( DummyIn )", "\tOutCode", "\tPending", "}",
                "{", "\tKBVersionCheckAndUpdate", "\t( BaseId )", "\tOutCode", "\tUntractable", "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                f"BaseId String {BASE_KB_ID} Unlimited Common",
                "OutCode UInt 829 Unlimited Login",
            ],
            max_steps=500,
            expect_code=expected_hot_code,
            timeout=240,
        )
        code_hot = kle.decode_var_uint(v_hot.get("OutCode"))
        cmap_v2 = kle.catalog_map(svc)
        assert code_hot == expected_hot_code and cmap_v2[BASE_KB_ID]["rev"] == expected_base_rev2
        for kid in NET_KB_IDS:
            assert cmap_v2[kid]["isMounted"] == 1, (
                f"Dependent {kid} was NOT restored after bottom-layer hot update of {BASE_KB_ID}!"
            )

        # Execute top-level `GitHubNetTopSolve(1)` again -> must immediately reflect L0 upgrade (`56322`)!
        v_exec_top2, _ = kle.run_caller_solution(
            svc,
            "LiveGH_ExecNetTopV2",
            [
                "{", "\tLiveGH_ExecNetTopV2", "\t( DummyIn )", "\tOutCode", "\tPending", "}",
                "{", f"\t{TOP_SOL_STEM}", "\t( ArgOne )", "\tOutCode", "\tUntractable", "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "ArgOne UInt 1 Unlimited Common",
                "OutCode UInt 830 Unlimited Login",
            ],
            max_steps=350,
            expect_code=exp_top_v2,
        )
        got_top_v2 = kle.decode_var_uint(v_exec_top2.get("OutCode"))
        out(
            f"[SUITE 6B PASS] Hot-upgraded bottom-layer {BASE_KB_ID} (rev={expected_base_rev2}) while 5-KB DAG was mounted: "
            f"all 5 KBs cascade-unloaded, updated from GitHub Release & topologically re-mounted; "
            f"top-level {TOP_SOL_STEM}(1) -> {got_top_v2} (expected {exp_top_v2})!"
        )
        assert got_top_v2 == exp_top_v2

        # Sync all 5 published network KBs & catalog entries into main workspace KRS!
        sbx_final_cat = json.load(open(producer_cat_path, encoding="utf-8"))
        main_cat_path = os.path.join(ROOT, "KRS", "Data", "KB_Registry", "kb_catalog.json")
        main_cat_doc = json.load(open(main_cat_path, encoding="utf-8"))
        main_entries = [
            e for e in main_cat_doc["entries"] if e.get("kbId") not in NET_KB_IDS
        ]
        for kid in NET_KB_IDS:
            main_kb_dir = os.path.join(ROOT, "KRS", kid)
            if os.path.isdir(main_kb_dir):
                shutil.rmtree(main_kb_dir)
            shutil.copytree(os.path.join(sbx_krs, kid), main_kb_dir)
            net_entry = [
                e for e in sbx_final_cat["entries"] if e.get("kbId") == kid
            ][0]
            net_entry["autoMount"] = False
            net_entry.setdefault("artifact", {})["isLocalized"] = True
            main_entries.append(net_entry)
        main_cat_doc["entries"] = main_entries
        pub.write_utf8_nobom(
            main_cat_path, json.dumps(main_cat_doc, ensure_ascii=False, indent=2) + "\n"
        )

        truth_path = os.path.join(HERE, "kb_conninfo_truth.json")
        if os.path.isfile(truth_path):
            t_rows = json.load(open(truth_path, encoding="utf-8"))
            net_names = {s["name"] for s in NET_KBS}
            t_rows = [r for r in t_rows if r.get("lib") not in net_names]
            for spec in NET_KBS:
                t_rows.append(
                    {
                        "lib": spec["name"],
                        "has_intent": len(spec["netParents"]) > 0,
                        "has_script": True,
                    }
                )
            pub.write_utf8_nobom(
                truth_path, json.dumps(t_rows, ensure_ascii=False, indent=1) + "\n"
            )

        # =====================================================================
        # SUITE 7: Core KRS_Base Intentionality Network Zero-Pollution Invariant
        # =====================================================================
        sha_core_after = (
            sha256_file(f_65558),
            sha256_file(f_65537),
            sha256_file(f_65539),
        )
        out(
            f"[SUITE 7 PASS] Core KRS_Base (65558/65537/65539) zero-byte mutation verified = "
            f"{sha_core_before == sha_core_after}"
        )
        assert sha_core_before == sha_core_after

        out("\n=== ALL 7 LIVE GITHUB COMPLEX DEPENDENCY NETWORK LIFECYCLE SUITES PASSED (100%) ===")
    finally:
        try:
            svc.call("service.shutdown", {}, timeout=3, quiet=True)
        except Exception:
            pass
        time.sleep(0.4)
        kle.kill_any_service_base()
        logf.close()
        for fp in list(kle._CREATED_TEMP_FILES):
            try:
                if os.path.exists(fp):
                    os.remove(fp)
            except OSError:
                pass
        for dp in built_temp_dirs:
            shutil.rmtree(dp, ignore_errors=True)


if __name__ == "__main__":
    main()
