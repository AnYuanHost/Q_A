# -*- coding: utf-8 -*-
"""Live End-to-End Verification of a Pure 19-Seed Kernel Package (`Q_A_Service_W*`).

Unpacks a freshly built pure-seed `Q_A_Service_W*.zip` into an isolated temporary directory
(where ZERO dynamic KBs, ZERO `MapOverview_Base.dll`, and ZERO `SolutionOverview_Base.dll`
exist initially!) and verifies against LIVE GitHub `https://github.com/AnYuanHost/Q_A_KRS`:

  1. [PURE-SEED BOOT] Only `KRS_Base` + 19 Seed KBs (including `Math_KRS` as `isSeed=true`)
     exist on disk; `Math_KRS` (`66055`) is mounted at boot and protected from unloading;
     `MapOverview_Base.dll` and `SolutionOverview_Base.dll` do NOT exist in `x64/Debug/`.
  2. [MAP OVERVIEW AUTO-LOCALIZE & DLL HOT-LOAD] Calling `map.overview.get("MonitorSample")`
     (a dynamic plugin map whose manual is NOT in pure-seed `Doc/MD`!) automatically:
       - syncs `kb_catalog.remote.json` (120 dynamic KBs) from `AnYuanHost/Q_A_KRS`,
       - downloads & localizes `MapOverview_KRS` (`MapOverview_Base.dll`) + `Monitor_MapOverview_KRS` (`docs/maps/`),
       - dynamically loads `MapOverview_Base.dll` into `Service_Base.exe`,
       - returns `foundInIntentionality == 1` and `manualExistsOnDisk == 1` (`KRS/Monitor_MapOverview_KRS/docs/maps/...`)!
  3. [SOLUTION OVERVIEW AUTO-LOCALIZE & DLL HOT-LOAD] Calling `solution.overview.get("SolutionBootstrap")`
     and `solution.overview.audit` automatically:
       - downloads & localizes `SolutionOverview_KRS` (`SolutionOverview_Base.dll`) from `AnYuanHost/Q_A_KRS`,
       - dynamically loads `SolutionOverview_Base.dll`,
       - returns `foundInIntentionality == 1` and passes `solution.overview.audit` (`ok == 1`)!
  4. [DYNAMIC KB ON-DEMAND LOCALIZATION] Calling `kb.lifecycle.load` for `Calc_Service_KRS`
     automatically pulls `Calc_KRS` (including `CalcRealCalcFilter.{lan,pi}`) + `Calc_Service_KRS`
     from `AnYuanHost/Q_A_KRS` Releases and mounts both cleanly!
"""
import argparse
import json
import os
import shutil
import subprocess
import sys
import tempfile
import time
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)

import kb_lifecycle_e2e as kle
import svc


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--zip", required=True, help="Path to pure-seed Q_A_Service_W*.zip")
    args = ap.parse_args()

    zip_path = os.path.abspath(args.zip)
    assert os.path.isfile(zip_path), f"Zip missing: {zip_path}"

    tmp_base = os.path.join(tempfile.gettempdir(), f"qa_pure_seed_e2e_{os.getpid()}")
    if os.path.isdir(tmp_base):
        shutil.rmtree(tmp_base, ignore_errors=True)
    os.makedirs(tmp_base, exist_ok=True)

    print(f"[1/5] Extracting pure-seed package {os.path.basename(zip_path)} -> {tmp_base}")
    with zipfile.ZipFile(zip_path, "r") as zf:
        zf.extractall(tmp_base)

    sub_dirs = [
        os.path.join(tmp_base, d)
        for d in os.listdir(tmp_base)
        if os.path.isdir(os.path.join(tmp_base, d)) and d.startswith("Q_A_Service_")
    ]
    pkg_dir = sub_dirs[0] if sub_dirs else tmp_base

    krs_dirs_before = sorted(
        d
        for d in os.listdir(os.path.join(pkg_dir, "KRS"))
        if os.path.isdir(os.path.join(pkg_dir, "KRS", d))
        and d not in ("Data", "Service_Exchange")
    )
    assert len(krs_dirs_before) == 20, f"Expected 20 KRS dirs (KRS_Base + 19 seeds), got {len(krs_dirs_before)}: {krs_dirs_before}"
    assert "Math_KRS" in krs_dirs_before, "Math_KRS missing from pure-seed KRS/"
    assert not os.path.isfile(os.path.join(pkg_dir, "x64", "Debug", "MapOverview_Base.dll"))
    assert not os.path.isfile(os.path.join(pkg_dir, "x64", "Debug", "SolutionOverview_Base.dll"))
    print(f"  PASS: Pure-seed layout verified (20 KRS dirs including Math_KRS; 0 dynamic plugin DLLs pre-bundled).")

    # Disable local server fallback so 100% of localization MUST come live from GitHub Q_A_KRS!
    route_p = os.path.join(pkg_dir, "KRS", "Data", "KB_Registry", "kb_sync_route.json")
    rcfg = json.load(open(route_p, "r", encoding="utf-8"))
    rcfg["serverEnabled"] = False
    with open(route_p, "wb") as f:
        f.write((json.dumps(rcfg, ensure_ascii=False, indent=2) + "\n").encode("utf-8"))

    exe = os.path.join(pkg_dir, "x64", "Release", "Service_Base.exe")
    exch = os.path.join(pkg_dir, "KRS", "Service_Exchange")
    log_p = os.path.join(pkg_dir, "pure_seed_daemon.log")
    logf = open(log_p, "wb")
    env = dict(os.environ, QI_GUI_HEADLESS="1", QA_ALLOW_ALL_POST="1")
    proc = subprocess.Popen(
        [exe, "--daemon"],
        cwd=os.path.dirname(exe),
        env=env,
        stdout=logf,
        stderr=subprocess.STDOUT,
    )

    old_reqd, old_rspd = svc.REQD, svc.RSPD
    try:
        os.environ["SVC_EXCHANGE_DIR"] = exch
        os.environ["QA_EXCHANGE_DIR"] = exch
        svc.REQD = os.path.join(exch, "requests")
        svc.RSPD = os.path.join(exch, "responses")

        ready = False
        for _ in range(80):
            time.sleep(0.3)
            try:
                ok, _ = svc.call("service.ping", {}, timeout=2, quiet=True)
                if ok:
                    ready = True
                    break
            except Exception:
                pass
        assert ready, "Pure-seed daemon failed to start"

        print("[2/5] Verifying Math_KRS is mounted as protected seed KB...")
        ok_cat, cat_pay = kle.call_py(svc, "kb.catalog.list", {"reload": True})
        assert ok_cat and cat_pay.get("total") == 19, f"Expected 19 seed catalog entries at boot, got {cat_pay}"
        items_list = cat_pay.get("items") or cat_pay.get("entries") or []
        math_row = [r for r in items_list if r["kbId"] == "Math_KRS"][0]
        assert math_row["isSeed"] == 1 and math_row["isMounted"] == 1, f"Math_KRS not mounted as seed: {math_row}"
        ok_un, un_pay = kle.call_py(svc, "kb.lifecycle.unload", {"kbId": "Math_KRS", "cascade": False})
        assert ok_un and un_pay.get("ok") == 0, f"Math_KRS seed protection failed: {un_pay}"
        print("  PASS: Math_KRS mounted as protected seed KB (19/19 seeds active at boot).")

        print("[3/5] Triggering on-demand MapOverview auto-localization & MapOverview_Base.dll hot-load via map.overview.get('MonitorSample')...")
        ok_mo, mo_pay = kle.call_py(svc, "map.overview.get", {"name": "MonitorSample"}, timeout=120)
        assert ok_mo and mo_pay.get("ok") == 1, f"map.overview.get failed: {mo_pay}"
        assert mo_pay.get("foundInIntentionality") == 1, f"Expected foundInIntentionality=1, got {mo_pay}"
        assert mo_pay.get("manualExistsOnDisk") == 1, f"Expected manualExistsOnDisk=1 via localized docs/maps/, got {mo_pay}"
        assert os.path.isfile(os.path.join(pkg_dir, "x64", "Debug", "MapOverview_Base.dll")), "MapOverview_Base.dll was not localized!"
        print(
            f"  PASS: MapOverview_KRS + Monitor_MapOverview_KRS localized from GitHub, MapOverview_Base.dll loaded, manualPath={mo_pay.get('manualPath')}"
        )

        print("[4/5] Triggering on-demand SolutionOverview auto-localization & SolutionOverview_Base.dll hot-load...")
        ok_so, so_pay = kle.call_py(svc, "solution.overview.get", {"name": "SolutionBootstrap"}, timeout=120)
        assert ok_so and so_pay.get("ok") == 1 and so_pay.get("foundInIntentionality") == 1, f"solution.overview.get failed: {so_pay}"
        assert os.path.isfile(os.path.join(pkg_dir, "x64", "Debug", "SolutionOverview_Base.dll")), "SolutionOverview_Base.dll was not localized!"
        ok_sa, sa_pay = kle.call_py(svc, "solution.overview.audit", {"scope": "all"}, timeout=120)
        assert ok_sa and sa_pay.get("ok") == 1, f"solution.overview.audit failed in pure-seed package: {sa_pay}"
        print(
            f"  PASS: SolutionOverview_KRS localized from GitHub, SolutionOverview_Base.dll loaded, audit ok=1 ({sa_pay.get('coveredInIntentionality')}/{sa_pay.get('totalCatalogSolutions')} installed solutions covered)."
        )

        print("[5/5] Triggering on-demand topological pull & mount of Calc_Service_KRS (pulls Calc_KRS + CalcRealCalcFilter)...")
        ok_ld, ld_pay = kle.call_py(svc, "kb.lifecycle.load", {"kbId": "Calc_Service_KRS", "mode": "StrictId"}, timeout=120)
        assert ok_ld and ld_pay.get("ok") == 1, f"Calc_Service_KRS load failed: {ld_pay}"
        assert os.path.isfile(os.path.join(pkg_dir, "KRS", "Data", "KRS_Solution", "CalcRealCalcFilter.lan")), "CalcRealCalcFilter.lan not localized with Calc_KRS!"
        assert os.path.isfile(os.path.join(pkg_dir, "KRS", "Data", "KRS_Solution", "CalculatorStart.lan")), "CalculatorStart.lan not localized with Calc_Service_KRS!"
        print(f"  PASS: Calc_Service_KRS + Calc_KRS localized & mounted ({ld_pay.get('loadedKBs')}), including CalcRealCalcFilter.lan!")

        print("\n=== ALL 5 PURE-SEED LIVE GITHUB ON-DEMAND LOCALIZATION GATES PASSED (100%) ===")
    finally:
        try:
            svc.call("service.shutdown", {}, timeout=3, quiet=True)
        except Exception:
            pass
        time.sleep(0.5)
        if proc.poll() is None:
            proc.terminate()
            try:
                proc.wait(timeout=5)
            except Exception:
                proc.kill()
        logf.close()
        svc.REQD, svc.RSPD = old_reqd, old_rspd
        shutil.rmtree(tmp_base, ignore_errors=True)


if __name__ == "__main__":
    main()
