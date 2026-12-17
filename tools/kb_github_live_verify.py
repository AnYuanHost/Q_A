# -*- coding: utf-8 -*-
"""Live End-to-End Verification Suite for Q_A_KRS GitHub Sync, Release Packages,
Version Detection, and Rapid New Test Knowledge Base Development & Publication.

Target Repository: https://github.com/AnYuanHost/Q_A_KRS

Verifies the complete lifecycle chain against REAL GitHub + GitHub Releases
(with Server fallback explicitly DISABLED so 100% of sync goes via GitHub!):
  [SUITE 1] Live Roster Pull from GitHub (`KBSyncPullRoster` Q&A flow):
            Pulls `kb_catalog.remote.json` from `AnYuanHost/Q_A_KRS` (`main`) and verifies
            86+ dynamic KBs with valid GitHub Release `.krs.zip` URLs & SHA-256 digests.
  [SUITE 2] Live GitHub Release Package Sync & Dynamic Mounting across All 3 Profiles:
            - 2A (`PureData`): Unmount & delete local `Epi_Questions_KRS` -> `KBLoadRequest`
              downloads `Epi_Questions_KRS-v1.0.0-r1.krs.zip` from GitHub Releases -> mounts (`101`).
            - 2B (`SolutionLib`): Unmount & delete local `Calc_Service_KRS` + global `CalculatorStart.{lan,pi}`
              -> `KBTargetSpecifyAndLoad("计算器前后端服务知识库")` downloads Release `.krs.zip`,
              restores `KRS/Calc_Service_KRS` AND `KRS/Data/KRS_Solution/CalculatorStart.{lan,pi}`,
              and mounts (`113`).
            - 2C (`PluginDll`): Unmount & delete local `ZeroPollingRun_KRS` + `x64/Debug/ZeroPollingRun_Base.dll`
              -> `KBLoadRequest` downloads Release `.krs.zip`, restores DLL, bridges C++ exports,
              and mounts (`102`).
  [SUITE 3] Live Version Detection (`KBVersion_KRS`):
            Verifies `KBVersionCheckAndUpdate` / `kb.version.check` reports `UpToDate` (`verdict=0`)
            on synchronized KBs.
  [SUITE 4] Rapid Test KB Development (`GitHubSyncDemo_KRS`), Release Publication & Consumer Execution:
            - 4A (Develop & Compile v1.0.0): Rapidly builds a brand-new dynamic KB `GitHubSyncDemo_KRS`
              (`GitHub远端同步演示知识库`, private SI segment `0x790000`) with intentionality concepts,
              `意向性对象手册.md`, `kb_meta.json`, and compiled archived `.lan/.pi` solution
              `GitHubDemoCompute` (computing `Input + 1000` -> `1 + 1000 = 1001` in v1.0.0).
            - 4B (Publish v1.0.0 via `KBPublishRegisterKB` Q&A flow): Allocates anchor `rev=1`,
              pushes `src/GitHubSyncDemo_KRS/` + `kb_catalog.remote.json` to GitHub `main`, and
              uploads `GitHubSyncDemo_KRS-v1.0.0-r1.krs.zip` to GitHub Releases!
            - 4C (Clean Consumer Pull, Natural-Language Load & Execute): Wipes `GitHubSyncDemo_KRS`
              from disk & local catalog to simulate a brand-new machine -> runs `KBSyncPullRoster`
              -> runs `KBTargetSpecifyAndLoad("GitHub远端同步演示知识库")` -> downloads Release `r1`,
              mounts `GitHubSyncDemo_KRS`, and executes `GitHubDemoCompute(1)` -> verifies `OutVal == 1001`!
  [SUITE 5] Hot Version Bump (`v1.1.0`, `rev=2`), GitHub Release Update & Hot Reload Execution:
            - 5A (Develop & Publish v1.1.0 / `rev=2`): Updates `GitHubDemoCompute` in producer workspace
              to compute `Input + 2001` (`1 + 2001 = 2002`) and publishes `v1.1.0` (`rev=2`) to GitHub!
            - 5B (Consumer Hot Version Detection & Hot Reload): With `GitHubSyncDemo_KRS` STILL MOUNTED
              at `rev=1`, consumer pulls updated GitHub roster -> detects `OutdatedHot` (`localRev=1 < remoteRev=2`)
              -> runs `KBVersionCheckAndUpdate("GitHubSyncDemo_KRS")` (`code=4`: hot unload -> download
              Release `r2.krs.zip` -> stamp sync -> reload) -> executes `GitHubDemoCompute(1)` again
              and verifies `OutVal == 2002`!
  [SUITE 6] Core KRS Intentionality Network Zero-Pollution Invariant:
            Verifies `KRS_Base/65558.txt`, `65537.txt`, and `65539.txt` SHA-256 hashes are 100% unchanged!
"""
import base64
import hashlib
import json
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)

import dbg_case_run as dcr
import epi
import kb_github_publisher as pub
import kb_lifecycle_e2e as kle
import kb_lifecycle_suite_gen as klsg
import krs_fold_si as kf

GITHUB_REPO_URL = "https://github.com/AnYuanHost/Q_A_KRS.git"
DEMO_KB_ID = "GitHubSyncDemo_KRS"
DEMO_KB_NAME = "GitHub远端同步演示知识库"
DEMO_OFFSET = 0x790000
DEMO_SOL_STEM = "GitHubDemoCompute"


def out(msg):
    print(msg, flush=True)


def sha256_file(path):
    return hashlib.sha256(open(path, "rb").read()).hexdigest()


def build_demo_kb_in_isolated_builder(semver, addend_const):
    """Rapidly build/compile `GitHubSyncDemo_KRS` (segment 0x790000) with archived solution
    `GitHubDemoCompute` (OutVal = UIntAdd(InVal, addend_const)) inside a temporary isolated
    builder directory so neither main KRS_Base nor consumer sandbox 65558.txt is ever touched!
    Returns path to the compiled `GitHubSyncDemo_KRS` directory.
    """
    builder_root = os.path.join(
        tempfile.gettempdir(), f"qa_demo_kb_builder_{os.getpid()}"
    )
    if os.path.isdir(builder_root):
        shutil.rmtree(builder_root, ignore_errors=True)

    # Seed minimal builder layout directly from ROOT binaries (never touch running dcr.SANDBOX!)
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
    # Minimal catalog with just the 18 seeds so builder boots in <2 seconds!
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
        os.path.join(
            builder_root, "KRS", "Data", "KB_Registry", "kb_catalog.json"
        ),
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
    try:
        os.environ["SVC_EXCHANGE_DIR"] = exch
        os.environ["QA_EXCHANGE_DIR"] = exch
        svc.REQD = os.path.join(exch, "requests")
        svc.RSPD = os.path.join(exch, "responses")
        ready = False
        for _ in range(60):
            time.sleep(0.3)
            try:
                ok, _ = svc.call("service.ping", {}, timeout=2, quiet=True)
                if ok:
                    ready = True
                    break
            except Exception:
                pass
        assert ready, "Builder daemon failed to start"

        # 1. Create GitHubSyncDemo_KRS at 0x790000 via workshop.kb.create + intentionality objects
        ok_cr, pay_cr = kle.call_py(
            svc,
            "assist.kb.create",
            {
                "name": DEMO_KB_NAME,
                "folder": "..\\..\\KRS\\" + DEMO_KB_ID,
                "offset": DEMO_OFFSET,
                "depends": [65595, 65618],  # Bootstrap_KRS, Constant_KRS
            },
        )
        assert ok_cr and isinstance(pay_cr, dict), f"assist.kb.create failed: {pay_cr}"
        ent_id = int(pay_cr.get("entry") or pay_cr.get("id") or 0)
        ctx_id = int(pay_cr.get("context") or 0)
        if not ent_id or not ctx_id:
            ok_ls, rows = kle.call_py(svc, "kbase.list", {})
            assert ok_ls
            hit = [r for r in rows if r.get("name") == DEMO_KB_NAME][0]
            ent_id, ctx_id = int(hit["id"]), int(hit["context"])

        # Add domain intentionality objects (ShowStream = 65540, CannedData = DEMO_OFFSET + 2)
        for obj_title, obj_note in [
            ("远端知识包同步协议概念", f"GitHub Release .krs.zip 双重 SHA-256 同步契约 (v{semver})"),
            ("GitHub同步演示计算契约", f"GitHubDemoCompute: 输入 UInt + {addend_const} -> 输出版本特征值"),
        ]:
            ok_n, pay_n = kle.call_py(
                svc, "kb.obj.create", {"entry": ent_id, "name": obj_title}
            )
            assert ok_n and isinstance(pay_n, dict), f"kb.obj.create failed: {pay_n}"
            osi = int(pay_n.get("si") or 0)
            if osi:
                kle.call_py(
                    svc,
                    "kb.obj.put",
                    {
                        "entry": ent_id,
                        "si": osi,
                        "quality": DEMO_OFFSET + 2,
                        "text": obj_note,
                    },
                )

        # 2. Write & archive executable solution `GitHubDemoCompute` (`UIntAdd(InVal, ConstAddend) -> OutVal`)
        demo_dir = os.path.join(builder_root, "KRS", DEMO_KB_ID)
        sol_sub = os.path.join(demo_dir, "solutions")
        os.makedirs(sol_sub, exist_ok=True)
        lan_text = "\n".join(
            [
                "{",
                f"\t{DEMO_SOL_STEM}",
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
        )
        pi_text = "\n".join(
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                f"InVal String Slot_InVal_{DEMO_SOL_STEM} Unlimited Login",
                f"AddendTxt String {int(addend_const)} Unlimited Common",
                f"AddendU String Slot_AddendU_{DEMO_SOL_STEM} Unlimited Login",
                f"OutVal String Slot_OutVal_{DEMO_SOL_STEM} Unlimited Login",
                "",
            ]
        )
        lan_p = os.path.join(sol_sub, DEMO_SOL_STEM + ".lan")
        pi_p = os.path.join(sol_sub, DEMO_SOL_STEM + ".pi")
        pub.write_utf8_nobom(lan_p, lan_text)
        pub.write_utf8_nobom(pi_p, pi_text)

        ok_ar, pay_ar = kle.call_py(
            svc,
            "ws.sol.archive",
            {
                "context": ctx_id,
                "entry": ent_id,
                "kbFolder": "..\\..\\KRS\\" + DEMO_KB_ID,
                "kbOffset": DEMO_OFFSET,
                "name": DEMO_SOL_STEM,
                "lan": os.path.abspath(lan_p),
                "pi": os.path.abspath(pi_p),
            },
        )
        assert ok_ar, f"ws.sol.archive failed: {pay_ar}"

        # 3. Populate standard `ConnInfo` (连接信息: 66171=ScriptLanguageDependency on KRS_Base UIntAdd)
        #    and `CategoryInfo` (范畴信息: via category.register) so GitHubSyncDemo_KRS passes 100% of
        #    kb_depend_verify / kb_category_verify / check-all.js platform audits!
        ok_ci, pay_ci = kle.call_py(
            svc, "kb.obj.create", {"entry": ent_id, "name": "ConnInfo"}
        )
        assert ok_ci and isinstance(pay_ci, dict) and pay_ci.get("si"), f"ConnInfo create failed: {pay_ci}"
        conn_si = int(pay_ci["si"])
        for q_ci, v_ci in [
            (786463, "ConnInfo"),
            (786464, "连接信息"),
            (
                786466,
                "连接信息：记录本知识库对外依赖的判定结果。槽 66170=意向性依赖类型、66171=脚本语言依赖类型，布尔质料 true 表示满足该依赖；缺槽即不满足。",
            ),
            (DEMO_OFFSET + 4, "连接信息"),
            (66224, '{"2": 1}'),
        ]:
            kle.call_py(
                svc,
                "kb.obj.put",
                {"entry": ent_id, "si": conn_si, "quality": q_ci, "data": v_ci},
            )
        kle.call_py(
            svc,
            "kb.obj.put",
            {"entry": ent_id, "si": conn_si, "quality": 66171, "dataBool": True},
        )

        scope_json = json.dumps(
            {
                "kbDir": DEMO_KB_ID,
                "kbName": DEMO_KB_NAME,
                "entry": ent_id,
                "offsetHex": f"0x{DEMO_OFFSET:06X}",
                "objectCount": 8,
                "coreTypes": ["远端知识包同步协议概念", "GitHub同步演示计算契约"],
                "coreQualities": ["CannedData", "ShowStream"],
                "summary": f"{DEMO_KB_NAME}管辖私域段 0x{DEMO_OFFSET:06X}，验证 GitHub 源码与 Release 双轨发布及在线热更新。",
            },
            ensure_ascii=False,
            separators=(",", ":"),
        )
        services_json = json.dumps(
            {
                "serviceMode": "SolutionLibrary",
                "exportedMaps": [],
                "ownedSolutions": [DEMO_SOL_STEM],
                "acceptedTasks": [DEMO_SOL_STEM],
                "conceptTopics": [DEMO_KB_NAME, DEMO_KB_ID, DEMO_SOL_STEM, "GitHub Release 远端同步"],
            },
            ensure_ascii=False,
            separators=(",", ":"),
        )
        boundary_json = json.dumps(
            {
                "inScope": f"受理 {DEMO_SOL_STEM} 远端同步与版本热更新计算验证请求（v{semver}）。",
                "outOfScope": "不直接承载底层算术 C++ 原语、GUI 渲染或内核静态种子登记职责。",
                "delegatedTo": {
                    "KRS_Base": "系统内核知识库：脚本子任务/映射协同(UIntAdd)",
                    "Bootstrap_KRS": "引导知识库：挂载期声明协同依赖",
                    "Constant_KRS": "常量加载知识库：挂载期声明协同依赖",
                },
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
                "domain": "dom.domain|远端知识包同步与热更新演示",
                "conceptScope": scope_json,
                "providedServices": services_json,
                "boundaryPolicy": boundary_json,
                "doc": f"【自身范畴认识】{DEMO_KB_NAME}（{DEMO_KB_ID}，v{semver}）：供给模式=SolutionLibrary，归档方案 1 套（{DEMO_SOL_STEM}）。",
                "merge": True,
            },
        )
        assert ok_cat_reg and isinstance(pay_cat_reg, dict), f"category.register failed: {pay_cat_reg}"

        # Adopt any loose <SI>.txt, resync ISID, and merge into single-file merged.txt
        ok_ob, cur_ob = kle.call_py(svc, "kbase.objects", {"context": ctx_id})
        in_mem = {
            int(x["si"])
            for x in (cur_ob or [])
            if isinstance(x, dict) and x.get("si")
        }
        loose_sis = sorted(
            int(fn[:-4])
            for fn in os.listdir(demo_dir)
            if fn.endswith(".txt") and fn[:-4].isdigit() and int(fn[:-4]) >= 0x10000
        )
        for si in loose_sis:
            if si not in in_mem:
                kle.call_py(svc, "kb.obj.adopt", {"entry": ent_id, "si": si})
                in_mem.add(si)
        max_si = max(in_mem | set(loose_sis))
        kle.call_py(svc, "kb.obj.resync", {"entry": ent_id, "endSI": max_si})
        ok_mg, pay_mg = kle.call_py(svc, "kbase.merge", {"entry": ent_id})
        assert ok_mg, f"kbase.merge failed: {pay_mg}"

        # Shutdown builder daemon cleanly before folding any remaining scatter files
        try:
            svc.call("service.shutdown", {}, timeout=3, quiet=True)
        except Exception:
            pass
        time.sleep(0.4)
        proc.kill()
        logf.close()

        # Fold any remaining <SI>.txt (e.g. archive slots outside ISID) into merged.txt & delete scatter
        mp = os.path.join(demo_dir, "merged.txt")
        recs = kf.merged_records(mp)
        mrec = {si: body for si, body in recs}
        rem_scatter = [
            fn
            for fn in os.listdir(demo_dir)
            if fn.endswith(".txt") and fn[:-4].isdigit()
        ]
        folds = {}
        for fn in rem_scatter:
            si = int(fn[:-4])
            fp = os.path.join(demo_dir, fn)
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
            os.remove(os.path.join(demo_dir, fn))

        # Author `_version.txt`, `kb_meta.json`, `意向性对象手册.md`, and `src/demo_spec.json`
        pub.write_utf8_nobom(
            os.path.join(demo_dir, "_version.txt"), f"version={semver}\n"
        )
        kb_meta = {
            "kbId": DEMO_KB_ID,
            "name": DEMO_KB_NAME,
            "depends": [65595, 65618],
            "dependKBIds": ["Bootstrap_KRS", "Constant_KRS"],
            "domain": "dom.github.sync.demo",
            "summary": f"{DEMO_KB_NAME}（v{semver}）：验证从快速建库、方案归档、GitHub 源码与 Release 包双轨发布到远端拉取加载及在线热更新的完整闭环。",
            "keywordsText": f"{DEMO_KB_ID} {DEMO_KB_NAME} {DEMO_SOL_STEM} GitHub Release 远端同步 热更新 演示测试知识库",
        }
        pub.write_utf8_nobom(
            os.path.join(demo_dir, "kb_meta.json"),
            json.dumps(kb_meta, ensure_ascii=False, indent=2) + "\n",
        )
        manual_md = "\n".join(
            [
                f"# {DEMO_KB_NAME}（`{DEMO_KB_ID}`）意向性对象手册",
                "",
                f"- **私有段基址**：`0x{DEMO_OFFSET:06X}`",
                f"- **当前语义版本**：`v{semver}`",
                f"- **前置依赖知识库**：`Bootstrap_KRS` (`65595`), `Constant_KRS` (`65618`)",
                f"- **归档可执行解决方案**：`{DEMO_SOL_STEM}`（计算 `UIntAdd(InVal, {addend_const}) -> OutVal`）",
                "",
                "## 核心意向性对象与归档方案",
                "",
                "| 超索引段偏移 | 角色 | 说明 |",
                "|---|---|---|",
                f"| `0x{DEMO_OFFSET:06X}` .. `0x{DEMO_OFFSET + 3:06X}` | 基础管理四元组 | `ISIMI` / `One_SuperIndex` / `CannedData` / `SIIDI` |",
                "| 领域概念对象 | 远端知识包同步协议概念 | 描述 `.krs.zip` 双重 SHA-256 同步校验契约 |",
                f"| 方案归档根 (`+0x29`) | `{DEMO_SOL_STEM}` | 返回 `InVal + {addend_const}`，用于端到端执行与热更新前后行为验证 |",
                "",
            ]
        )
        pub.write_utf8_nobom(os.path.join(demo_dir, "意向性对象手册.md"), manual_md)
        pub.write_utf8_nobom(
            os.path.join(demo_dir, "spec", "demo_build_spec.json"),
            json.dumps(
                {
                    "kbId": DEMO_KB_ID,
                    "name": DEMO_KB_NAME,
                    "offset": f"0x{DEMO_OFFSET:06X}",
                    "semver": semver,
                    "solution": DEMO_SOL_STEM,
                    "addendConst": int(addend_const),
                },
                ensure_ascii=False,
                indent=2,
            )
            + "\n",
        )

        # Copy built folder out to a stable temp output path before cleaning builder_root
        out_stage = os.path.join(
            tempfile.gettempdir(), f"qa_built_{DEMO_KB_ID}_{semver}"
        )
        if os.path.isdir(out_stage):
            shutil.rmtree(out_stage)
        shutil.copytree(demo_dir, out_stage)
        return out_stage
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


def main():
    kle.kill_any_service_base()
    # Fast-sync freshly compiled binaries + baseline test target directories into _dbgcase!
    need_full_reset = not os.path.isdir(os.path.join(dcr.SANDBOX, "KRS", "KRS_Base"))
    exe = dcr.stage(reset=need_full_reset)
    if not need_full_reset:
        for rel_f in [
            os.path.join("x64", "Release", "Service_Base.exe"),
            os.path.join("x64", "Debug", "Service_Base.dll"),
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

    # Pre-clean ZeroPollingRun_KRS + ZeroPollingRun_Base.dll BEFORE daemon boot so SUITE 2C tests
    # genuine first-time DLL download from GitHub Releases + fresh Win32 LoadLibrary symbol bridging!
    sbx_zpr_dir_pre = os.path.join(dcr.SANDBOX, "KRS", "ZeroPollingRun_KRS")
    sbx_zpr_dll_pre = os.path.join(dcr.SANDBOX, "x64", "Debug", "ZeroPollingRun_Base.dll")
    if os.path.isdir(sbx_zpr_dir_pre):
        shutil.rmtree(sbx_zpr_dir_pre)
    if os.path.isfile(sbx_zpr_dll_pre):
        os.remove(sbx_zpr_dll_pre)

    # Ensure sandbox does NOT pre-contain GitHubSyncDemo_KRS before test starts
    sbx_krs = os.path.join(dcr.SANDBOX, "KRS")
    sbx_demo_dir = os.path.join(sbx_krs, DEMO_KB_ID)
    if os.path.isdir(sbx_demo_dir):
        shutil.rmtree(sbx_demo_dir)
    sbx_staging = os.path.join(sbx_krs, "Data", "KB_Staging")
    if os.path.isdir(sbx_staging):
        shutil.rmtree(sbx_staging, ignore_errors=True)

    # Clean exchange & spawn sandbox daemon directly (without re-running dcr.stage!)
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
        time.sleep(0.4)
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
                "{",
                "\tKBSyncPullRoster", "\t( RosTag )", "\tOutCode", "\tUntractable",
                "}",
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
        assert len(rem_entries) >= 86

        # =====================================================================
        # SUITE 2: Live GitHub Release Download, Verification & Mount (3 Profiles!)
        # =====================================================================
        # --- 2A: PureData KB (`Epi_Questions_KRS`) ---
        kle.call_py(svc, "kb.lifecycle.unload", {"kbId": "Epi_Questions_KRS", "cascade": True})
        shutil.rmtree(os.path.join(sbx_krs, "Epi_Questions_KRS"))
        cmap = kle.catalog_map(svc)
        assert cmap["Epi_Questions_KRS"]["isLocalized"] == 0 and cmap["Epi_Questions_KRS"]["isMounted"] == 0

        v_2a, _ = kle.run_caller_solution(
            svc,
            "LiveGH_LoadPureData",
            [
                "{", "\tLiveGH_LoadPureData", "\t( DummyIn )", "\tOutCode", "\tPending", "}",
                "{",
                "\tKBLoadRequest", "\t( TargetId )", "\tOutCode", "\tUntractable",
                "}",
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

        # --- 2B: SolutionLib KB (`Calc_Service_KRS`) + Natural Language Specify + Global KRS_Solution Restore ---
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
                "{",
                "\tKBTargetSpecifyAndLoad", "\t( QueryStr ModeStr )", "\tOutCode", "\tUntractable",
                "}",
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

        # --- 2C: PluginDll KB (`ZeroPollingRun_KRS`) + Fresh C++ Binary DLL Download & Symbol Bridge ---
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
                "{",
                "\tKBLoadRequest", "\t( TargetId )", "\tOutCode", "\tUntractable",
                "}",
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
        # SUITE 4: Rapidly Develop `GitHubSyncDemo_KRS` v1.0.0, Publish via `KBPublish_KRS`,
        #          Wipe Local Copy, Pull Roster & Release from GitHub, Load & Execute!
        # =====================================================================
        out(f"[SUITE 4A] Rapidly building brand-new test KB {DEMO_KB_ID} v1.0.0 (addend=1000 -> 1+1000=1001)...")
        built_v1 = build_demo_kb_in_isolated_builder("1.0.0", 1000)
        built_temp_dirs.append(built_v1)

        # Place compiled v1.0.0 into producer sandbox KRS/GitHubSyncDemo_KRS and publish via `KBPublishRegisterKB`!
        if os.path.isdir(sbx_demo_dir):
            shutil.rmtree(sbx_demo_dir)
        shutil.copytree(built_v1, sbx_demo_dir)

        cmap_pre_pub1 = kle.catalog_map(svc, reload_disk=True)
        expected_rev1 = (int(cmap_pre_pub1[DEMO_KB_ID]["rev"]) + 1) if DEMO_KB_ID in cmap_pre_pub1 else 1
        expected_pub1_code = expected_rev1 + 1  # AllocRev + ExportOk(1)

        v_pub1, _ = kle.run_caller_solution(
            svc,
            "LiveGH_PublishDemoV1",
            [
                "{", "\tLiveGH_PublishDemoV1", "\t( DummyIn )", "\tOutCode", "\tPending", "}",
                "{",
                "\tKBPublishRegisterKB", "\t( DemoId SemV1 )", "\tOutCode", "\tUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                f"DemoId String {DEMO_KB_ID} Unlimited Common",
                "SemV1 String 1.0.0 Unlimited Common",
                "OutCode UInt 805 Unlimited Login",
            ],
            max_steps=600,
            expect_code=expected_pub1_code,
            timeout=240,
        )
        code_pub1 = kle.decode_var_uint(v_pub1.get("OutCode"))
        cmap_pub1 = kle.catalog_map(svc, reload_disk=True)
        assert code_pub1 == expected_pub1_code and DEMO_KB_ID in cmap_pub1, (
            f"Expected pub1 code={expected_pub1_code}, got={code_pub1}, entry={cmap_pub1.get(DEMO_KB_ID)}"
        )
        actual_rev1 = int(cmap_pub1[DEMO_KB_ID]["rev"])
        demo_rel_url_v1 = cmap_pub1[DEMO_KB_ID].get("releaseAssetUrl", "")
        out(
            f"[SUITE 4B PASS] Published {DEMO_KB_ID} v1.0.0 (rev={actual_rev1}) "
            f"code+Release to GitHub via KBPublishRegisterKB! Release URL: {demo_rel_url_v1}"
        )
        assert f"-r{actual_rev1}.krs.zip" in demo_rel_url_v1

        # Also save a copy of the published v1 entry & folder into main workspace KRS so main workspace stays synced
        producer_cat_path = os.path.join(sbx_krs, "Data", "KB_Registry", "kb_catalog.json")
        producer_cat_v1 = json.load(open(producer_cat_path, encoding="utf-8"))

        # --- Simulate a BRAND-NEW CLEAN CONSUMER MACHINE that has NEVER heard of GitHubSyncDemo_KRS! ---
        shutil.rmtree(sbx_demo_dir)
        staged_dir_clean = os.path.join(sbx_krs, "Data", "KB_Staging")
        if os.path.isdir(staged_dir_clean):
            shutil.rmtree(staged_dir_clean)
        clean_cat = {
            "schemaVersion": 1,
            "entries": [
                e for e in producer_cat_v1["entries"] if e.get("kbId") != DEMO_KB_ID
            ],
        }
        pub.write_utf8_nobom(
            producer_cat_path,
            json.dumps(clean_cat, ensure_ascii=False, indent=2) + "\n",
        )
        cmap_clean = kle.catalog_map(svc, reload_disk=True)
        assert DEMO_KB_ID not in cmap_clean and not os.path.isdir(sbx_demo_dir)
        out(f"[SUITE 4C-prep] Clean consumer state verified: {DEMO_KB_ID} absent from both disk and local catalog.")

        # 1) Pull updated roster from GitHub -> discovers GitHubSyncDemo_KRS!
        v_ros2, _ = kle.run_caller_solution(
            svc,
            "LiveGH_ConsumerPullRosterV1",
            [
                "{", "\tLiveGH_ConsumerPullRosterV1", "\t( DummyIn )", "\tOutCode", "\tPending", "}",
                "{",
                "\tKBSyncPullRoster", "\t( RosTag )", "\tOutCode", "\tUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "RosTag String default_roster Unlimited Common",
                "OutCode UInt 806 Unlimited Login",
            ],
            max_steps=150,
            expect_code=1,
        )
        assert kle.decode_var_uint(v_ros2.get("OutCode")) == 1
        cmap_disc = kle.catalog_map(svc)
        assert DEMO_KB_ID in cmap_disc and cmap_disc[DEMO_KB_ID]["isLocalized"] == 0

        # 2) Specify by Chinese natural-language query & dynamically download Release r1 + mount!
        v_load_demo, _ = kle.run_caller_solution(
            svc,
            "LiveGH_ConsumerLoadDemoV1",
            [
                "{", "\tLiveGH_ConsumerLoadDemoV1", "\t( DummyIn )", "\tOutCode", "\tPending", "}",
                "{",
                "\tKBTargetSpecifyAndLoad", "\t( DemoQuery AiMode )", "\tOutCode", "\tUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                f"DemoQuery String {DEMO_KB_NAME} Unlimited Common",
                "AiMode String AILlmSelect Unlimited Common",
                "OutCode UInt 807 Unlimited Login",
            ],
            max_steps=220,
            expect_code=113,  # 10 (specify) + 103 (SolutionLib)
        )
        code_load_demo = kle.decode_var_uint(v_load_demo.get("OutCode"))
        cmap_loaded = kle.catalog_map(svc)
        assert code_load_demo == 113 and cmap_loaded[DEMO_KB_ID]["isMounted"] == 1

        # 3) Execute `GitHubDemoCompute(1)` via Q&A inspiration -> expect `1001`!
        v_exec1, _ = kle.run_caller_solution(
            svc,
            "LiveGH_ExecDemoV1",
            [
                "{", "\tLiveGH_ExecDemoV1", "\t( DummyIn )", "\tOutCode", "\tPending", "}",
                "{",
                f"\t{DEMO_SOL_STEM}", "\t( ArgOne )", "\tOutCode", "\tUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "ArgOne UInt 1 Unlimited Common",
                "OutCode UInt 808 Unlimited Login",
            ],
            max_steps=140,
            expect_code=1001,
        )
        val_v1 = kle.decode_var_uint(v_exec1.get("OutCode"))
        out(
            f"[SUITE 4C PASS] Clean consumer discovered {DEMO_KB_ID} from GitHub, downloaded Release r1, "
            f"mounted (ctx={cmap_loaded[DEMO_KB_ID]['contextSI']}), and executed {DEMO_SOL_STEM}(1) -> {val_v1} (expected 1001)!"
        )
        assert val_v1 == 1001

        # =====================================================================
        # SUITE 5: Bump `GitHubSyncDemo_KRS` to v1.1.0 (`rev=2`, result `2002`) in Separate
        #          Producer Workspace, Publish to GitHub, and Hot-Update Mounted Consumer!
        # =====================================================================
        out(f"[SUITE 5A] Developing {DEMO_KB_ID} v1.1.0 (rev=2, addend=2001 -> 1+2001=2002) & publishing to GitHub...")
        built_v2 = build_demo_kb_in_isolated_builder("1.1.0", 2001)
        built_temp_dirs.append(built_v2)

        # Stage an isolated producer data-root to publish v1.1.0 (rev=2) while consumer sandbox stays mounted at rev=1!
        prod_v2_root = os.path.join(
            tempfile.gettempdir(), f"qa_prod_v2_root_{os.getpid()}"
        )
        built_temp_dirs.append(prod_v2_root)
        os.makedirs(os.path.join(prod_v2_root, "Data", "KB_Registry"), exist_ok=True)
        os.makedirs(os.path.join(prod_v2_root, "Data", "KRS_Solution"), exist_ok=True)
        shutil.copytree(built_v2, os.path.join(prod_v2_root, DEMO_KB_ID))

        # Copy current entry at rev=actual_rev1+1 into producer's kb_catalog.json and run kb_github_publisher.py publish-one
        expected_rev2 = actual_rev1 + 1
        prod_cat_doc = json.load(open(producer_cat_path, encoding="utf-8"))
        for pe in prod_cat_doc["entries"]:
            if pe["kbId"] == DEMO_KB_ID:
                pe["versionInfo"]["rev"] = expected_rev2
                pe["versionInfo"]["semver"] = "1.1.0"
                pe["versionInfo"]["manifestSha256"] = pub.compute_dir_manifest_sha256(
                    os.path.join(prod_v2_root, DEMO_KB_ID)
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
                DEMO_KB_ID,
                "--repo-url",
                GITHUB_REPO_URL,
                "--data-root",
                prod_v2_root,
            ]
        )

        # Consumer is STILL mounted at rev=1! Pull updated roster from GitHub:
        v_ros3, _ = kle.run_caller_solution(
            svc,
            "LiveGH_ConsumerPullRosterV2",
            [
                "{", "\tLiveGH_ConsumerPullRosterV2", "\t( DummyIn )", "\tOutCode", "\tPending", "}",
                "{",
                "\tKBSyncPullRoster", "\t( RosTag )", "\tOutCode", "\tUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "RosTag String default_roster Unlimited Common",
                "OutCode UInt 809 Unlimited Login",
            ],
            max_steps=150,
            expect_code=1,
        )
        assert kle.decode_var_uint(v_ros3.get("OutCode")) == 1

        # Verify version detection sees OutdatedHot (`localRev=1 < remoteRev=2`) BEFORE applying update!
        ok_det, pay_det = kle.call_py(
            svc, "kb.version.check", {"kbId": DEMO_KB_ID, "applyUpdate": False}
        )
        out(
            f"[SUITE 5B-detect] Version check on mounted {DEMO_KB_ID}: "
            f"verdict={pay_det.get('verdict')} action={pay_det.get('action')} "
            f"localRev={pay_det.get('localRev')} remoteRev={pay_det.get('remoteRev')}"
        )
        assert (
            ok_det
            and pay_det.get("verdict") == 1
            and pay_det.get("action") == "OutdatedHot"
            and pay_det.get("localRev") == actual_rev1
            and pay_det.get("remoteRev") == expected_rev2
        )

        # Execute `KBVersionCheckAndUpdate` Q&A solution -> hot unloads rev1, downloads Release rev2 from GitHub, reloads rev2!
        # Note: `KBVersionCheckAndUpdate` returns `DiffVerdict (1) + SyncedRev (expected_rev2) = 1 + expected_rev2`!
        expected_hot_code = 1 + expected_rev2
        v_hot, _ = kle.run_caller_solution(
            svc,
            "LiveGH_ConsumerHotUpdateV2",
            [
                "{", "\tLiveGH_ConsumerHotUpdateV2", "\t( DummyIn )", "\tOutCode", "\tPending", "}",
                "{",
                "\tKBVersionCheckAndUpdate", "\t( DemoId )", "\tOutCode", "\tUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                f"DemoId String {DEMO_KB_ID} Unlimited Common",
                "OutCode UInt 810 Unlimited Login",
            ],
            max_steps=450,
            expect_code=expected_hot_code,
            timeout=180,
        )
        code_hot = kle.decode_var_uint(v_hot.get("OutCode"))
        cmap_v2 = kle.catalog_map(svc)
        assert (
            code_hot == expected_hot_code
            and cmap_v2[DEMO_KB_ID]["rev"] == expected_rev2
            and cmap_v2[DEMO_KB_ID]["isMounted"] == 1
        ), f"Expected hot code={expected_hot_code}, got={code_hot}, entry={cmap_v2.get(DEMO_KB_ID)}"

        # Execute `GitHubDemoCompute(1)` again on hot-reloaded rev=2 -> expect `2002`!
        v_exec2, _ = kle.run_caller_solution(
            svc,
            "LiveGH_ExecDemoV2",
            [
                "{", "\tLiveGH_ExecDemoV2", "\t( DummyIn )", "\tOutCode", "\tPending", "}",
                "{",
                f"\t{DEMO_SOL_STEM}", "\t( ArgOne )", "\tOutCode", "\tUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "ArgOne UInt 1 Unlimited Common",
                "OutCode UInt 811 Unlimited Login",
            ],
            max_steps=140,
            expect_code=2002,
        )
        val_v2 = kle.decode_var_uint(v_exec2.get("OutCode"))
        out(
            f"[SUITE 5B PASS] Hot-updated {DEMO_KB_ID} live from GitHub Release r2 (rev={cmap_v2[DEMO_KB_ID]['rev']}, "
            f"semver={cmap_v2[DEMO_KB_ID]['semver']}) & executed {DEMO_SOL_STEM}(1) -> {val_v2} (expected 2002)!"
        )
        assert val_v2 == 2002

        # Sync the final published `GitHubSyncDemo_KRS` v1.1.0 (rev=2) folder & catalog entry into main workspace KRS!
        main_demo_dir = os.path.join(ROOT, "KRS", DEMO_KB_ID)
        if os.path.isdir(main_demo_dir):
            shutil.rmtree(main_demo_dir)
        shutil.copytree(os.path.join(sbx_krs, DEMO_KB_ID), main_demo_dir)

        sbx_final_cat = json.load(open(producer_cat_path, encoding="utf-8"))
        demo_final_entry = [
            e for e in sbx_final_cat["entries"] if e.get("kbId") == DEMO_KB_ID
        ][0]
        demo_final_entry["autoMount"] = False
        main_cat_path = os.path.join(ROOT, "KRS", "Data", "KB_Registry", "kb_catalog.json")
        main_cat_doc = json.load(open(main_cat_path, encoding="utf-8"))
        main_entries = [
            e for e in main_cat_doc["entries"] if e.get("kbId") != DEMO_KB_ID
        ]
        main_entries.append(demo_final_entry)
        main_cat_doc["entries"] = main_entries
        pub.write_utf8_nobom(
            main_cat_path, json.dumps(main_cat_doc, ensure_ascii=False, indent=2) + "\n"
        )

        # Also update tools/kb_conninfo_truth.json so kb_depend_verify.py knows GitHubSyncDemo_KRS truth (False, True)
        truth_path = os.path.join(HERE, "kb_conninfo_truth.json")
        if os.path.isfile(truth_path):
            t_rows = json.load(open(truth_path, encoding="utf-8"))
            t_rows = [r for r in t_rows if r.get("lib") != DEMO_KB_NAME]
            t_rows.append({"lib": DEMO_KB_NAME, "has_intent": False, "has_script": True})
            pub.write_utf8_nobom(
                truth_path, json.dumps(t_rows, ensure_ascii=False, indent=1) + "\n"
            )

        # =====================================================================
        # SUITE 6: Core KRS_Base Intentionality Network Zero-Pollution Invariant
        # =====================================================================
        sha_core_after = (
            sha256_file(f_65558),
            sha256_file(f_65537),
            sha256_file(f_65539),
        )
        out(
            f"[SUITE 6 PASS] Core KRS_Base (65558/65537/65539) zero-byte mutation verified = "
            f"{sha_core_before == sha_core_after}"
        )
        assert sha_core_before == sha_core_after

        out("\n=== ALL 6 LIVE GITHUB & RELEASE LIFECYCLE VERIFICATION SUITES PASSED (100%) ===")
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
