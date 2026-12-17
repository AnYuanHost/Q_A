# -*- coding: utf-8 -*-
"""Comprehensive end-to-end verification of Bootstrap Matching & Custom KB Branch Filtering."""
import base64
import os
import struct
import subprocess
import sys
import time

ROOT = r"d:\AGI\Q_A\AI0001\Q_A"
TOOLS = os.path.join(ROOT, "tools")
sys.path.insert(0, TOOLS)

import dbg_case_run as dcr
import epi


def out(msg):
    print(msg, flush=True)


def kill_any_service_base():
    subprocess.run(
        ["powershell", "-NoProfile", "-Command",
         "Get-CimInstance Win32_Process -Filter \"Name='Service_Base.exe'\" -ErrorAction SilentlyContinue | "
         "Where-Object { $_.ExecutablePath -notlike '*\\dist\\*' } | "
         "ForEach-Object { Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue }"],
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    )


def decode_var_uint(v):
    if not isinstance(v, dict):
        return None
    if isinstance(v.get("value"), int):
        return v["value"]
    b64 = v.get("data")
    if isinstance(b64, str) and b64:
        raw = base64.b64decode(b64)
        if len(raw) == 4:
            return struct.unpack("<I", raw)[0]
    return None


def decode_var_str(v):
    if not isinstance(v, dict):
        return None
    b64 = v.get("data")
    if isinstance(b64, str) and b64:
        raw = base64.b64decode(b64)
        return raw.rstrip(b"\x00").decode("utf-8", errors="replace")
    return None


def spawn_daemon():
    kill_any_service_base()
    exe = dcr.stage(reset=False)
    cwd = os.path.dirname(exe)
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
    log_path = os.path.join(dcr.SANDBOX, "verify_fix.out")
    logf = open(log_path, "wb")
    env = dict(os.environ, QI_GUI_HEADLESS="1", QA_ALLOW_ALL_POST="1")
    proc = subprocess.Popen([exe, "--daemon", "--sandbox"], cwd=cwd, env=env, stdout=logf, stderr=subprocess.STDOUT)
    os.environ["SVC_EXCHANGE_DIR"] = exch
    import svc
    svc.REQD = os.path.join(exch, "requests")
    svc.RSPD = os.path.join(exch, "responses")
    for _ in range(60):
        time.sleep(0.4)
        try:
            ok, _ = svc.call("service.ping", {}, timeout=3, quiet=True)
            if ok:
                return proc, logf, log_path, svc
        except Exception:
            pass
    proc.kill()
    logf.close()
    raise RuntimeError("Daemon failed to respond to ping")


def call_py(svc, op, params=None, timeout=60):
    ok, pay = svc.call(op, params or {}, timeout=timeout, quiet=True)
    return ok, epi.to_py(pay)


def pump_until_done(svc, max_steps=45):
    seen_nodes = []
    last_good_vars = {}
    st = {}
    for _ in range(max_steps):
        ok, cur = call_py(svc, "sandbox.step", {})
        if not ok or not isinstance(cur, dict):
            break
        st = cur
        qf = st.get("qflow")
        if isinstance(qf, dict):
            for ch in (qf.get("chains") or []):
                if not isinstance(ch, dict):
                    continue
                ck = ch.get("key") or ""
                if ck and ck not in seen_nodes:
                    seen_nodes.append(ck)
                for nd in (ch.get("nodes") or []):
                    if isinstance(nd, dict):
                        nm = nd.get("label") or nd.get("mi") or nd.get("map") or nd.get("name") or ""
                        if nm and nm not in seen_nodes:
                            seen_nodes.append(nm)
        for v in (st.get("vars") or []):
            if isinstance(v, dict) and v.get("name"):
                u = decode_var_uint(v)
                if u not in (None, 0xDEADBEEF, 0xFEEEFEEE) or (v.get("size") or 0) > 0:
                    if u not in (0xDEADBEEF, 0xFEEEFEEE):
                        last_good_vars[v["name"]] = v
        if st.get("finished"):
            break
    vars_by_name = dict(last_good_vars)
    for v in (st.get("vars") or []):
        if isinstance(v, dict) and "name" in v:
            u = decode_var_uint(v)
            if u not in (0xDEADBEEF, 0xFEEEFEEE) and (v.get("size") or 0) > 0:
                vars_by_name[v["name"]] = v
    return st, vars_by_name, seen_nodes


def write_temp_Probe_scripts(sol_dir):
    files = {}
    # Caller for RealCalc 5-operator live verification (NO stub on RealCalc!)
    for tag, op_ch in [("Add", "+"), ("Sub", "-"), ("Mul", "*"), ("Div", "/"), ("Mod", "%")]:
        stem = f"_VerifyRealCalc_{tag}"
        files[f"{stem}.lan"] = f"""{{
\t{stem}
\t( DummyIn )
\tOperandResult
\tPending
}}
{{
\tCopyElement
\tALit
\tAInS
\tTractable

\tCopyElement
\tALit
\tOperandA
\tTractable

\tCopyElement
\tBLit
\tBInS
\tTraUntractable

\tCopyElement
\tBLit
\tOperandB
\tTraUntractable

\tCopyElement
\tOpLit
\tOpInS
\tTraUntractable

\tRealCalc
\t( AInS BInS OpInS )
\tRealDone
\tUntractable
}}
"""
        files[f"{stem}.pi"] = f"""EmptyElement EmptyElement Null Unlimited Common
DummyIn UInt 1 Unlimited Common
ALit UInt 15 Unlimited Common
BLit UInt 4 Unlimited Common
OpLit String {op_ch} Unlimited Common
AInS SuperIndex 917520 Unlimited Login
BInS SuperIndex 917521 Unlimited Login
OpInS SuperIndex 917522 Unlimited Login
OperandA String OperandA Unlimited Login
OperandB String OperandB Unlimited Login
OperandResult String OperandResult Unlimited Login
RealDone String RealDone Unlimited Login
"""

    # CategoryRouteCaller variants with in-scope ("ServicePack" in 65623) vs out-of-scope ("UIntAdd" in 65623)
    files["_VerifyCatInScope.lan"] = """{
\t_VerifyCatInScope
\t( TargetEntry )
\tFinalCode
\tPending
}
{
\tCategoryRouteDispatch
\t( TargetEntry SymInScope )
\tFinalCode
\tUntractable
}
"""
    files["_VerifyCatInScope.pi"] = """EmptyElement EmptyElement Null Unlimited Common
TargetEntry UInt 65623 Unlimited Common
SymInScope String ServicePack Unlimited Common
FinalCode String FinalCode Unlimited Login
"""

    files["_VerifyCatOutScope.lan"] = """{
\t_VerifyCatOutScope
\t( TargetEntry )
\tFinalCode
\tPending
}
{
\tCategoryRouteDispatch
\t( TargetEntry SymOutScope )
\tFinalCode
\tUntractable
}
"""
    files["_VerifyCatOutScope.pi"] = """EmptyElement EmptyElement Null Unlimited Common
TargetEntry UInt 65623 Unlimited Common
SymOutScope String UIntAdd Unlimited Common
FinalCode String FinalCode Unlimited Login
"""

    # Brand-new KB dynamic threshold filter (`XVal / 10`: 0 -> Low XVal+1, 1 -> High XVal+100)
    files["_NewKBCallerLow.lan"] = """{
\t_NewKBCallerLow
\t( XVal )
\tFinalOut
\tPending
}
{
\t_NewKBThresholdProb
\t( XVal )
\tProbOut
\tUntractable

\tCopyElement
\tProbOut
\tFinalOut
\tTraUntractable
}
"""
    files["_NewKBCallerLow.pi"] = """EmptyElement EmptyElement Null Unlimited Common
XVal UInt 5 Unlimited Common
ProbOut String ProbOut Unlimited Login
FinalOut String FinalOut Unlimited Login
"""

    files["_NewKBCallerHigh.lan"] = """{
\t_NewKBCallerHigh
\t( XVal )
\tFinalOut
\tPending
}
{
\t_NewKBThresholdProb
\t( XVal )
\tProbOut
\tUntractable

\tCopyElement
\tProbOut
\tFinalOut
\tTraUntractable
}
"""
    files["_NewKBCallerHigh.pi"] = """EmptyElement EmptyElement Null Unlimited Common
XVal UInt 15 Unlimited Common
ProbOut String ProbOut Unlimited Login
FinalOut String FinalOut Unlimited Login
"""

    files["_NewKBThresholdFilter.lan"] = """{
\t_NewKBThresholdFilter
\t( FilterX )
\tOpenedN
\tPending
}
{
\tUIntDiv
\t( FilterX TenDiv )
\tQuotient
\tTractable

\tCalcUIntStr
\t( Quotient )
\tQuotTag
\tTraUntractable

\tFilterApplyAllowLoad
\t( BSDM NewProbKeyS Mode4N NewProbKeyS QuotTag )
\tOpenedN
\tTraUntractable
}
"""
    files["_NewKBThresholdFilter.pi"] = """EmptyElement EmptyElement Null Unlimited Common
BSDM SuperIndex 1 Unlimited Common
FilterX String FilterX Unlimited Login
TenDiv UInt 10 Unlimited Common
Quotient String Quotient Unlimited Login
QuotTag String QuotTag Unlimited Login
NewProbKeyS String _NewKBThresholdProb Unlimited Common
Mode4N UInt 4 Unlimited Common
OpenedN String OpenedN Unlimited Login
"""

    files["_NewKBLowBranch.lan"] = """{
\t_NewKBThresholdProb
\t( BranchX )
\tBranchOut
\tPending
}
{
\tUIntAdd
\t( BranchX OneC )
\tBranchOut
\tTractable
}
"""
    files["_NewKBLowBranch.pi"] = """EmptyElement EmptyElement Null Unlimited Common
BranchX String BranchX Unlimited Login
OneC UInt 1 Unlimited Common
BranchOut String BranchOut Unlimited Login
"""

    files["_NewKBHighBranch.lan"] = """{
\t_NewKBThresholdProb
\t( BranchX )
\tBranchOut
\tPending
}
{
\tUIntAdd
\t( BranchX HundredC )
\tBranchOut
\tTractable
}
"""
    files["_NewKBHighBranch.pi"] = """EmptyElement EmptyElement Null Unlimited Common
BranchX String BranchX Unlimited Login
HundredC UInt 100 Unlimited Common
BranchOut String BranchOut Unlimited Login
"""

    created = []
    for fn, content in files.items():
        p = os.path.join(sol_dir, fn)
        with open(p, "w", encoding="utf-8", newline="\n") as f:
            f.write(content)
        created.append(p)
    return created


def main():
    sol_dir = os.path.join(dcr.SANDBOX, "KRS", "Data", "KRS_Solution")
    dcr.stage(reset=False)
    created = write_temp_Probe_scripts(sol_dir)
    proc, logf, log_path, svc = spawn_daemon()
    failures = []
    try:
        out("=== TEST 1: Calc_KRS 5-branch RealCalc via CalcRealCalcFilter (attach=1, NO RealCalc stub!) ===")
        call_py(svc, "sandbox.inspire.start", {"attach": 1})
        expected_calc = [
            ("Add", 19, "TwoIntAdd"),
            ("Sub", 11, "TwoIntSub"),
            ("Mul", 60, "TwoIntMul"),
            ("Div", 3, "TwoIntDiv"),
            ("Mod", 3, "IntMod"),
        ]
        for tag, exp_val, exp_prim in expected_calc:
            stem = f"_VerifyRealCalc_{tag}"
            # Stub ONLY the interactive GUI popup CalcResultForm; RealCalc itself is unstubbed!
            call_py(svc, "sandbox.task.register", {"name": "CalcResultForm", "stem": "CalcResultForm_DbgReplace"})
            ok_p, _ = call_py(svc, "sandbox.task.post", {"name": stem, "stem": stem})
            st, vmap, nodes = pump_until_done(svc, max_steps=45)
            got_val = decode_var_uint(vmap.get("OperandResult"))
            flt_ran = "FilterApplyAllowLoad" in nodes
            prim_ran = exp_prim in nodes
            out(f"  [{tag}] expect={exp_val} got={got_val!r} filterInQFM={flt_ran} {exp_prim}={prim_ran} finished={st.get('finished')}")
            if got_val != exp_val or not flt_ran or not prim_ran:
                failures.append(f"RealCalc_{tag}: expect={exp_val}, got={got_val!r}, filterInQFM={flt_ran}, {exp_prim}={prim_ran}, nodes={nodes}")

        out("\n=== TEST 2: CategoryService_KRS domain-computed custom filter CategoryRouteFilter ===")
        call_py(svc, "sandbox.inspire.start", {"attach": 0})
        call_py(svc, "sandbox.task.post", {"name": "_VerifyCatInScope", "stem": "_VerifyCatInScope", "args": {"TargetEntry": 65623}})
        st_in, v_in, n_in = pump_until_done(svc, max_steps=35)
        got_in = decode_var_uint(v_in.get("FinalCode"))
        out(f"  [InScope  ServicePack@65623] expect=111 got={got_in} CategoryBoundaryCheck_in_QFM={'CategoryBoundaryCheck' in n_in}")
        if got_in != 111 or "CategoryBoundaryCheck" not in n_in:
            failures.append(f"CategoryInScope: got={got_in}, nodes={n_in}")

        call_py(svc, "sandbox.inspire.start", {"attach": 0})
        call_py(svc, "sandbox.task.post", {"name": "_VerifyCatOutScope", "stem": "_VerifyCatOutScope", "args": {"TargetEntry": 65623}})
        st_out, v_out, n_out = pump_until_done(svc, max_steps=35)
        got_out = decode_var_uint(v_out.get("FinalCode"))
        out(f"  [OutScope UIntAdd@65623    ] expect=222 got={got_out} CategoryBoundaryCheck_in_QFM={'CategoryBoundaryCheck' in n_out}")
        if got_out != 222 or "CategoryBoundaryCheck" not in n_out:
            failures.append(f"CategoryOutScope: got={got_out}, nodes={n_out}")

        out("\n=== TEST 3: Brand-new KB dynamic registration via sandbox.branch.register (range threshold filter) ===")
        call_py(svc, "sandbox.inspire.start", {"attach": 0})
        r1 = call_py(svc, "sandbox.branch.register", {
            "problem": "_NewKBThresholdProb",
            "filter": "_NewKBThresholdFilter",
            "candidate": "_NewKBLowBranch",
            "symbol": "0",
        })
        r2 = call_py(svc, "sandbox.branch.register", {
            "problem": "_NewKBThresholdProb",
            "filter": "_NewKBThresholdFilter",
            "candidate": "_NewKBHighBranch",
            "symbol": "1",
        })
        out(f"  branch.register Low : {r1}")
        out(f"  branch.register High: {r2}")

        call_py(svc, "sandbox.task.post", {"name": "_NewKBCallerLow", "stem": "_NewKBCallerLow"})
        _, v_low, n_low = pump_until_done(svc, max_steps=30)
        got_low = decode_var_uint(v_low.get("FinalOut"))
        out(f"  [XVal=5  -> 5/10=0 -> LowBranch ] expect=6   got={got_low} UIntDiv_in_QFM={'UIntDiv' in n_low}")
        if got_low != 6 or "UIntDiv" not in n_low:
            failures.append(f"NewKBLow: expect=6, got={got_low}, nodes={n_low}")

        call_py(svc, "sandbox.task.post", {"name": "_NewKBCallerHigh", "stem": "_NewKBCallerHigh"})
        _, v_high, n_high = pump_until_done(svc, max_steps=30)
        got_high = decode_var_uint(v_high.get("FinalOut"))
        out(f"  [XVal=15 -> 15/10=1 -> HighBranch] expect=115 got={got_high} UIntDiv_in_QFM={'UIntDiv' in n_high}")
        if got_high != 115 or "UIntDiv" not in n_high:
            failures.append(f"NewKBHigh: expect=115, got={got_high}, nodes={n_high}")

        call_py(svc, "sandbox.branch.clear", {})
    finally:
        try:
            svc.call("service.shutdown", {}, timeout=3, quiet=True)
        except Exception:
            pass
        try:
            proc.wait(timeout=3)
        except Exception:
            proc.kill()
        logf.close()
        kill_any_service_base()
        for p in created:
            try:
                if os.path.exists(p):
                    os.remove(p)
            except OSError:
                pass

    if failures:
        out("\nFAILURES:")
        for f in failures:
            out("  - " + f)
        sys.exit(1)
    out("\nALL BRANCH & CUSTOM FILTER E2E TESTS PASSED!")


if __name__ == "__main__":
    main()
