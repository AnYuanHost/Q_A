# -*- coding: utf-8 -*-
"""Materialize the Pure-Seed Kernel KRS layout for `package-service.ps1`.

Copies strictly:
  - `KRS/KRS_Base` + all `isSeed == True` KBs (19 Seed KBs including `Math_KRS`)
  - Seed-owned `.lan`/`.pi` solutions in `KRS/Data/KRS_Solution/` (excluding all dynamic KB scripts)
  - Clean 19-seed `KRS/Data/KB_Registry/kb_catalog.json` & `kb_sync_route.json` pointing to `AnYuanHost/Q_A_KRS`
  - Core/Seed `Doc/MD` manuals (excluding dynamic plugin `Lib_Introduce` folders that travel inside `.krs.zip`)
"""
import argparse
import json
import os
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import kb_github_publisher as pub

CORE_BOOTSTRAP_UNARCHIVED_STEMS = {
    "CleanupAPost",
    "ConstructPost",
    "ContextConstructPost",
    "DbgInspireLoop",
    "HeuristicAPost",
    "HeuristicBPost",
    "InspireTaskConsumer",
    "LoopPost",
    "QuestionFlowMaintain",
    "QuestionFlowMaintainSource",
    "ServicePost",
    "SolutionBootstrap",
}

DYNAMIC_DOC_SUBDIRS = {
    os.path.normcase(os.path.join("Lib_Introduce", "ImGuiCore_Base-Project")),
    os.path.normcase(os.path.join("Lib_Introduce", "ImGuiWidget_Base-Project")),
    os.path.normcase(os.path.join("Lib_Introduce", "ImGuiTheme_Base-Project")),
    os.path.normcase(os.path.join("Lib_Introduce", "ZeroPollingRun_Base-Project")),
    os.path.normcase(os.path.join("Lib_Introduce", "SubAgent_Base-Project")),
    os.path.normcase(os.path.join("Lib_Introduce", "Monitor_Base-Project")),
    os.path.normcase(os.path.join("Lib_Introduce", "UiFrame_Base-Project")),
    os.path.normcase(os.path.join("Lib_Introduce", "UiRender_Base-Project")),
    os.path.normcase(os.path.join("Lib_Introduce", "Service_Base-Project", "MapOverview_Base")),
    os.path.normcase(os.path.join("Lib_Introduce", "Service_Base-Project", "SolutionOverview_Base")),
}


def copy_clean_krs_dir(src_dir, dst_dir):
    os.makedirs(dst_dir, exist_ok=True)
    for r, dirs, files in os.walk(src_dir):
        dirs[:] = [d for d in dirs if d not in (".git", "h.cpp", "objects", "spec")]
        rel_r = os.path.relpath(r, src_dir)
        out_r = dst_dir if rel_r == "." else os.path.join(dst_dir, rel_r)
        os.makedirs(out_r, exist_ok=True)
        for fn in files:
            shutil.copy2(os.path.join(r, fn), os.path.join(out_r, fn))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", default=ROOT)
    ap.add_argument("--pkg", required=True)
    args = ap.parse_args()

    src_root = os.path.abspath(args.root)
    pkg_root = os.path.abspath(args.pkg)
    src_krs = os.path.join(src_root, "KRS")
    dst_krs = os.path.join(pkg_root, "KRS")

    cat_path = os.path.join(src_krs, "Data", "KB_Registry", "kb_catalog.json")
    cat = json.load(open(cat_path, "r", encoding="utf-8"))
    kernel_entries = [json.loads(json.dumps(e)) for e in cat.get("entries", []) if e.get("kbId") == "KRS_Base" or e.get("isKernel")]
    seed_entries = [
        json.loads(json.dumps(e))
        for e in cat.get("entries", [])
        if e.get("isSeed") and not e.get("isKernel") and e.get("kbId") != "KRS_Base"
    ]
    seed_ids = [e["kbId"] for e in seed_entries]

    # 1. Copy KRS_Base + 19 Seed KBs
    copy_clean_krs_dir(os.path.join(src_krs, "KRS_Base"), os.path.join(dst_krs, "KRS_Base"))
    print(f"  + KRS\\KRS_Base")
    for e in seed_entries:
        kid = e["kbId"]
        sdir = os.path.join(src_krs, kid)
        ddir = os.path.join(dst_krs, kid)
        copy_clean_krs_dir(sdir, ddir)
        sha = pub.compute_dir_manifest_sha256(ddir)
        e["isSeed"] = True
        e["autoMount"] = True
        e.setdefault("artifact", {})["isLocalized"] = True
        vi = e.setdefault("versionInfo", {})
        vi["manifestSha256"] = sha
        vi["originChannel"] = "seed"
        for k in (
            "packageSha256",
            "releaseTag",
            "releaseAssetName",
            "releaseAssetUrl",
            "sourcePath",
            "objectsSourcePath",
            "cppSourcePath",
            "docsPath",
        ):
            vi.pop(k, None)
        print(f"  + KRS\\{kid} (seed)")

    # 2. Copy strictly seed-owned .lan / .pi solutions into KRS/Data/KRS_Solution
    seed_stems = set(CORE_BOOTSTRAP_UNARCHIVED_STEMS)
    for kid in ["KRS_Base"] + seed_ids:
        stems, _, _ = pub.collect_owned_solutions(src_krs, kid)
        seed_stems.update(stems)

    src_sol_dir = os.path.join(src_krs, "Data", "KRS_Solution")
    dst_sol_dir = os.path.join(dst_krs, "Data", "KRS_Solution")
    os.makedirs(dst_sol_dir, exist_ok=True)
    os.makedirs(os.path.join(dst_sol_dir, "cases"), exist_ok=True)

    copied_sol_files = 0
    for stem in sorted(seed_stems):
        for ext in (".lan", ".pi"):
            sp = os.path.join(src_sol_dir, stem + ext)
            if os.path.isfile(sp):
                shutil.copy2(sp, os.path.join(dst_sol_dir, stem + ext))
                copied_sol_files += 1
    print(f"  + KRS\\Data\\KRS_Solution ({copied_sol_files} seed script files across {len(seed_stems)} stems)")

    # 3. Write clean 19-seed kb_catalog.json & kb_sync_route.json
    dst_reg_dir = os.path.join(dst_krs, "Data", "KB_Registry")
    os.makedirs(dst_reg_dir, exist_ok=True)
    seed_catalog = {
        "schemaVersion": 1,
        "packageMode": "pure-seed",
        "entries": kernel_entries + seed_entries,
    }
    pub.write_utf8_nobom(
        os.path.join(dst_reg_dir, "kb_catalog.json"),
        json.dumps(seed_catalog, ensure_ascii=False, indent=2) + "\n",
    )
    route_cfg = {
        "primaryChannel": "git",
        "fallbackChannel": "server",
        "gitEnabled": True,
        "gitRepoUrl": "https://github.com/AnYuanHost/Q_A_KRS.git",
        "gitBranch": "main",
        "gitRosterPath": "kb_catalog.remote.json",
        "gitPackagesPrefix": "packages",
        "serverEnabled": True,
        "serverEndpoint": "..\\..\\KRS\\Data\\KB_RemoteServerShare",
        "serverProtocol": "exchange",
        "serverRosterPath": "kb_catalog.remote.json",
        "serverPackagesPrefix": "packages",
    }
    pub.write_utf8_nobom(
        os.path.join(dst_reg_dir, "kb_sync_route.json"),
        json.dumps(route_cfg, ensure_ascii=False, indent=2) + "\n",
    )
    print(f"  + KRS\\Data\\KB_Registry\\kb_catalog.json ({len(seed_entries)} seed KBs) + kb_sync_route.json")

    # 4. Copy Core/Seed Doc\MD (excluding dynamic plugin Lib_Introduce subtrees)
    src_doc_md = os.path.join(src_root, "Doc", "MD")
    dst_doc_md = os.path.join(pkg_root, "Doc", "MD")
    if os.path.isdir(src_doc_md):
        copied_docs = 0
        for r, dirs, files in os.walk(src_doc_md):
            rel_r = os.path.relpath(r, src_doc_md)
            norm_rel = os.path.normcase("" if rel_r == "." else rel_r)
            if any(
                norm_rel == ex or norm_rel.startswith(ex + os.sep)
                for ex in DYNAMIC_DOC_SUBDIRS
            ):
                dirs[:] = []
                continue
            out_r = dst_doc_md if rel_r == "." else os.path.join(dst_doc_md, rel_r)
            os.makedirs(out_r, exist_ok=True)
            for fn in files:
                shutil.copy2(os.path.join(r, fn), os.path.join(out_r, fn))
                copied_docs += 1
        print(f"  + Doc\\MD ({copied_docs} core/seed manual files)")


if __name__ == "__main__":
    main()
