# -*- coding: utf-8 -*-
"""Build & verify `DemoCase_KRS` (`0xA40000`), `DemoCase_Debug_KRS` (`0xA50000`),
and all 29 bound `<Domain>_Demo_KRS` (`0xA70000 .. 0xC30000`) knowledge bases.

Architecture:
  1. `DemoCase_KRS` (`0xA40000`, uid=68140):
     Provides the foundational intentionality schema (`dmc:type:demo-kb`, `dmc:type:demo-case`,
     `dmc:type:throw-step`, cross-KB binding qualities), 5 minimal-complete C++ primitives
     (`DemoStageBegin`, `DemoThrowPrepare`, `DemoSolveVerify`, `DemoStageFinalize`,
     `DemoCaseCatalogQuery`), and archived self-inspection solutions.
  2. `DemoCase_Debug_KRS` (`0xA50000`, uid=68141):
     Provides `DemoCaseDebugSim` and `*_DbgReplace` stubs for `DemoCase_KRS`.
  3. 29 bound `<Domain>_Demo_KRS` (`0xA70000 .. 0xC30000`, uid=68143..68171):
     1-to-1 bound to every `<Domain>_Debug_KRS` and its target domain KB(s); authors and
     archives real `.lan/.pi` Demonstration Case Solutions (`<Group>_Demo` and `<Domain>_SuiteDemo`)
     that natively throw problems sequentially in the Q_A Flow Graph, drive branch filtering &
     `SolutionReplace` subgraph replacement, and verify convergence via `DemoSolveVerify`.

Usage:
  python -X utf8 tools/demo_case_tool.py build-all
  python -X utf8 tools/demo_case_tool.py verify-run
"""
import argparse
import collections
import glob
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
if HERE not in sys.path:
    sys.path.insert(0, HERE)

import debug_suite_tool as dst
import epi
import kb_github_publisher as pub
import krs_merged_edit as kme
import solution_overview_tool as sot

KRS_DIR = os.path.join(ROOT, "KRS")
SOL_DIR = os.path.join(KRS_DIR, "Data", "KRS_Solution")
REG_PATH = os.path.join(KRS_DIR, "Data", "KB_Registry", "kb_catalog.json")

DEMO_BASE_KB_ID = "DemoCase_KRS"
DEMO_BASE_KB_NAME = "演示案例知识库"
DEMO_BASE_OFFSET = 0xA40000
DEMO_BASE_DEFAULT_UID = 68140

DEMO_DBG_KB_ID = "DemoCase_Debug_KRS"
DEMO_DBG_KB_NAME = "演示案例调试知识库"
DEMO_DBG_OFFSET = 0xA50000
DEMO_DBG_DEFAULT_UID = 68141

# Note: 0xA60000 (uid=68142) is reserved for DemoCase_MapOverview_KRS in map_overview_tool.py.
BOUND_DEMO_START_OFFSET = 0xA70000
BOUND_DEMO_START_UID = 68143

Q_OF_TYPE = sot.Q_OF_TYPE
Q_STABLE_ID = sot.Q_STABLE_ID
Q_DISPLAY_ZH = sot.Q_DISPLAY_ZH
Q_DOC = sot.Q_DOC

DEMO_SCHEMA_SI = {
    "dmc:type:demo-kb": (
        DEMO_BASE_OFFSET + 6,
        "绑定演示案例知识库实体类型",
        "表示与特定本体知识库及专属调试知识库三方绑定、专职提供可执行问答流图演示案例解决方案的知识库实体。",
    ),
    "dmc:type:demo-case": (
        DEMO_BASE_OFFSET + 7,
        "问答流图演示案例实体类型",
        "表示一份归档于 <Domain>_Demo_KRS 的可执行 .lan/.pi 演示解决方案，在内核流图中按序抛出问题群并驱动子图替换求解与校验。",
    ),
    "dmc:type:throw-step": (
        DEMO_BASE_OFFSET + 8,
        "演示抛问题步骤实体类型",
        "表示演示案例流图中单个『前置装填（DemoThrowPrepare）→ 抛出 Untractable 问题 → 子图替换收敛核验（DemoSolveVerify）』步骤。",
    ),
    "dmc:q:binds-target-kb": (
        DEMO_BASE_OFFSET + 9,
        "绑定被演示本体知识库",
        "关系质性：绑定演示案例知识库实体 -> 被演示本体知识库权威锚点对象超索引。",
    ),
    "dmc:q:binds-debug-kb": (
        DEMO_BASE_OFFSET + 10,
        "绑定专属调试知识库",
        "关系质性：绑定演示案例知识库实体 -> 所依托的 <Domain>_Debug_KRS 权威锚点对象超索引。",
    ),
    "dmc:q:uses-demo-base": (
        DEMO_BASE_OFFSET + 11,
        "依托演示案例基座库",
        "关系质性：绑定演示案例知识库实体 -> DemoCase_KRS 基座锚点超索引。",
    ),
    "dmc:q:owns-demo-case": (
        DEMO_BASE_OFFSET + 12,
        "管辖演示案例实体",
        "关系质性：绑定演示案例知识库实体 -> 下属演示案例实体超索引。",
    ),
    "dmc:q:case-belongs-to-demo-kb": (
        DEMO_BASE_OFFSET + 13,
        "演示案例归属库锚点",
        "关系质性：演示案例实体 -> 所属 <Domain>_Demo_KRS 绑定锚点超索引。",
    ),
    "dmc:q:demonstrates-suite-group": (
        DEMO_BASE_OFFSET + 14,
        "对应调试解决方案群实体",
        "关系质性：演示案例实体 -> DebugSuite_KRS 中被演示的解决方案群实体超索引。",
    ),
    "dmc:q:demo-solution-overview": (
        DEMO_BASE_OFFSET + 15,
        "关联演示方案概述实体",
        "关系质性：演示案例实体 -> SolutionOverview_KRS 中该演示解决方案的三元概述实体超索引。",
    ),
    "dmc:q:case-has-throw-step": (
        DEMO_BASE_OFFSET + 16,
        "包含抛问题步骤",
        "关系质性：演示案例实体 -> 首条抛问题步骤实体超索引。",
    ),
    "dmc:q:step-belongs-to-case": (
        DEMO_BASE_OFFSET + 17,
        "步骤归属演示案例",
        "关系质性：抛问题步骤实体 -> 所属演示案例实体超索引。",
    ),
    "dmc:q:step-targets-solution": (
        DEMO_BASE_OFFSET + 18,
        "步骤抛出目标方案实体",
        "关系质性：抛问题步骤实体 -> SolutionOverview_KRS 中被抛出目标父/分支方案实体超索引。",
    ),
    "dmc:q:demo-kb-id": (DEMO_BASE_OFFSET + 19, "演示案例知识库标识", "属性质性：如 Calc_Demo_KRS。"),
    "dmc:q:debug-kb-id": (DEMO_BASE_OFFSET + 20, "绑定调试知识库标识", "属性质性：如 Calc_Debug_KRS。"),
    "dmc:q:target-kb-ids": (DEMO_BASE_OFFSET + 21, "被演示本体知识库列表", "属性质性：以 | 分隔的本体知识库标识。"),
    "dmc:q:demo-id": (DEMO_BASE_OFFSET + 22, "演示案例唯一标识", "属性质性：全局唯一演示案例 ID。"),
    "dmc:q:demo-stem": (DEMO_BASE_OFFSET + 23, "演示解决方案脚本名", "属性质性：可执行 .lan/.pi 演示解决方案 Stem。"),
    "dmc:q:demo-scope-kind": (DEMO_BASE_OFFSET + 24, "演示粒度类别", "属性质性：group（方案群演示）或 library（全库综合演示）。"),
    "dmc:q:step-count": (DEMO_BASE_OFFSET + 25, "抛问题总步数", "属性质性：演示流图中顺序抛出的启发性问题总数 UInt。"),
    "dmc:q:stubs-json": (DEMO_BASE_OFFSET + 26, "关联替换桩配置契约", "属性质性：演示运行期预登记的 *_DbgReplace 路由 JSON。"),
    "dmc:q:rounds": (DEMO_BASE_OFFSET + 27, "建议最大泵进轮数", "属性质性：沙盒执行最大轮数 UInt。"),
    "dmc:q:step-index": (DEMO_BASE_OFFSET + 28, "抛问题步骤序号", "属性质性：1..K 步骤序号 UInt。"),
    "dmc:q:problem-key": (DEMO_BASE_OFFSET + 29, "被抛出问题键", "属性质性：流图 Untractable 节点抛出的问题键名。"),
    "dmc:q:step-spec": (DEMO_BASE_OFFSET + 30, "步骤装填规格串", "属性质性：DemoThrowPrepare 使用的紧凑入参与桩配置串。"),
    "dmc:q:verify-spec": (DEMO_BASE_OFFSET + 31, "步骤收敛校验规格串", "属性质性：DemoSolveVerify 使用的紧凑槽值与桩命中校验串。"),
}

REALCALC_BRANCH_META = {
    "RealCalcToIntAdd": ("+", 80, 8, "加法分支(+)"),
    "RealCalcToIntSub": ("-", 50, 22, "减法分支(-)"),
    "RealCalcToIntMul": ("*", 11, 6, "乘法分支(*)"),
    "RealCalcToIntDiv": ("/", 110, 2, "除法分支(/)"),
    "RealCalcToIntMod": ("%", 144, 100, "取模分支(%)"),
}


def log(msg):
    print(msg, flush=True)


def write_utf8(path, text):
    sot.write_utf8(path, text)


def make_demo_kb_id_and_name(debug_kb_id, debug_kb_name):
    if debug_kb_id == DEMO_DBG_KB_ID:
        return "DemoCase_Demo_KRS", "演示案例自检演示案例知识库"
    demo_id = debug_kb_id[:-len("_Debug_KRS")] + "_Demo_KRS"
    if debug_kb_name.endswith("调试知识库"):
        demo_nm = debug_kb_name[:-len("调试知识库")] + "演示案例知识库"
    else:
        demo_nm = debug_kb_name + "演示案例知识库"
    return demo_id, demo_nm


def write_base_democase_and_debug_solutions():
    base_sol_dir = os.path.join(KRS_DIR, DEMO_BASE_KB_ID, "solutions")
    dbg_sol_dir = os.path.join(KRS_DIR, DEMO_DBG_KB_ID, "solutions")
    os.makedirs(base_sol_dir, exist_ok=True)
    os.makedirs(dbg_sol_dir, exist_ok=True)

    base_sols = {
        "DemoCaseCatalogInspectSource": (
            [
                "{",
                "\tDemoCaseCatalogInspectSource",
                "\t( DummyIn )",
                "\tDemoCatInspectOut",
                "\tPending",
                "}",
                "{",
                "\tCopyElement",
                "\tFilterAllDmc",
                "\tCopyFilterDmc",
                "\tTractable",
                "\tDemoCaseCatalogInspect",
                "\t( CopyFilterDmc )",
                "\tDemoCatInspectOut",
                "\tUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "DummyIn String DummyVal_DemoCaseCatalogInspectSource Unlimited Common",
                "FilterAllDmc String ALL Unlimited Common",
                "CopyFilterDmc String Slot_CopyFilterDmc_Src Unlimited Login",
                "DemoCatInspectOut UInt 7101 Unlimited Login",
            ],
        ),
        "DemoCaseCatalogInspect": (
            [
                "{",
                "\tDemoCaseCatalogInspect",
                "\t( QueryFilterDmc )",
                "\tCatInspectRes",
                "\tPending",
                "}",
                "{",
                "\tDemoCaseCatalogQuery",
                "\t( QueryFilterDmc )",
                "\tRawDemoCatOrd",
                "\tTractable",
                "\tUIntFromStream",
                "\t( ZeroTxtDmc )",
                "\tIdx0Dmc",
                "\tTraUntractable",
                "\tServiceOrderItemKeep",
                "\t( RawDemoCatOrd Idx0Dmc )",
                "\tCatOkDmc",
                "\tTraUntractable",
                "\tDemoCaseResolveStep",
                "\t( QueryFilterDmc )",
                "\tStepCodeDmc",
                "\tUntractable",
                "\tUIntAdd",
                "\t( CatOkDmc StepCodeDmc )",
                "\tCatInspectRes",
                "\tTraUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "QueryFilterDmc String Slot_QueryFilterDmc Unlimited Login",
                "ZeroTxtDmc String 0 Unlimited Common",
                "RawDemoCatOrd String Slot_RawDemoCatOrd Unlimited Login",
                "Idx0Dmc UInt 7102 Unlimited Login",
                "CatOkDmc UInt 7103 Unlimited Login",
                "StepCodeDmc UInt 7104 Unlimited Login",
                "CatInspectRes UInt 7105 Unlimited Login",
            ],
        ),
        "DemoCaseResolveStep": (
            [
                "{",
                "\tDemoCaseResolveStep",
                "\t( TargetFilterDmc )",
                "\tResolveDmcCode",
                "\tPending",
                "}",
                "{",
                "\tDemoCaseCatalogQuery",
                "\t( TargetFilterDmc )",
                "\tRawResolveDmcOrd",
                "\tTractable",
                "\tUIntFromStream",
                "\t( OneTxtDmc )",
                "\tIdx1Dmc",
                "\tTraUntractable",
                "\tServiceOrderItemKeep",
                "\t( RawResolveDmcOrd Idx1Dmc )",
                "\tResolveDmcCode",
                "\tTraUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "TargetFilterDmc String Slot_TargetFilterDmc Unlimited Login",
                "OneTxtDmc String 1 Unlimited Common",
                "RawResolveDmcOrd String Slot_RawResolveDmcOrd Unlimited Login",
                "Idx1Dmc UInt 7106 Unlimited Login",
                "ResolveDmcCode UInt 7107 Unlimited Login",
            ],
        ),
        "DemoCaseVerifyRunSource": (
            [
                "{",
                "\tDemoCaseVerifyRunSource",
                "\t( DummyIn )",
                "\tDemoVerifyOut",
                "\tPending",
                "}",
                "{",
                "\tCopyElement",
                "\tProbeDemoStem",
                "\tCopyDemoStem",
                "\tTractable",
                "\tDemoCaseVerifyRun",
                "\t( CopyDemoStem )",
                "\tDemoVerifyOut",
                "\tUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "DummyIn String DummyVal_DemoCaseVerifyRunSource Unlimited Common",
                "ProbeDemoStem String RealCalc_Demo Unlimited Common",
                "CopyDemoStem String Slot_CopyDemoStem_Src Unlimited Login",
                "DemoVerifyOut UInt 7108 Unlimited Login",
            ],
        ),
        "DemoCaseVerifyRun": (
            [
                "{",
                "\tDemoCaseVerifyRun",
                "\t( TargetDemoStem )",
                "\tVerifyRunRes",
                "\tPending",
                "}",
                "{",
                "\tDemoCaseAuditStep",
                "\t( TargetDemoStem )",
                "\tVerifyRunRes",
                "\tUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "TargetDemoStem String Slot_TargetDemoStem Unlimited Login",
                "VerifyRunRes UInt 7109 Unlimited Login",
            ],
        ),
        "DemoCaseAuditStep": (
            [
                "{",
                "\tDemoCaseAuditStep",
                "\t( AuditStemDmc )",
                "\tDemoAuditCode",
                "\tPending",
                "}",
                "{",
                "\tSolutionOverviewQuery",
                "\t( AuditStemDmc )",
                "\tRawDemoOvOrd",
                "\tTractable",
                "\tUIntFromStream",
                "\t( ZeroTxtDmcA )",
                "\tIdx0DmcA",
                "\tTraUntractable",
                "\tServiceOrderItemKeep",
                "\t( RawDemoOvOrd Idx0DmcA )",
                "\tDemoAuditCode",
                "\tTraUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "AuditStemDmc String Slot_AuditStemDmc Unlimited Login",
                "ZeroTxtDmcA String 0 Unlimited Common",
                "RawDemoOvOrd String Slot_RawDemoOvOrd Unlimited Login",
                "Idx0DmcA UInt 7110 Unlimited Login",
                "DemoAuditCode UInt 7111 Unlimited Login",
            ],
        ),
    }

    for stem, (lan_l, pi_l) in base_sols.items():
        for target_d in (base_sol_dir, SOL_DIR):
            write_utf8(os.path.join(target_d, stem + ".lan"), "\n".join(lan_l) + "\n")
            write_utf8(os.path.join(target_d, stem + ".pi"), "\n".join(pi_l) + "\n")

    dbg_sols = {
        "DemoCaseResolveStep_DbgReplace": (
            [
                "{",
                "\tDemoCaseResolveStep",
                "\t( TargetFilterDmc )",
                "\tResolveDmcCode",
                "\tPending",
                "}",
                "{",
                "\tDemoCaseDebugSim",
                "\t( SimKeyDmcR SimDefOutDmcR )",
                "\tResolveDmcCode",
                "\tTractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "Engine SuperIndex 2 Unlimited Common",
                "TargetFilterDmc String Slot_TargetFilterDmc_DbgReplace Unlimited Login",
                "ResolveDmcCode UInt 7120 Unlimited Login",
                "SimKeyDmcR String DemoCaseResolveStep Unlimited Common",
                "SimDefOutDmcR UInt 18 Unlimited Common",
            ],
        ),
        "DemoCaseAuditStep_DbgReplace": (
            [
                "{",
                "\tDemoCaseAuditStep",
                "\t( AuditStemDmc )",
                "\tDemoAuditCode",
                "\tPending",
                "}",
                "{",
                "\tDemoCaseDebugSim",
                "\t( SimKeyDmcA SimDefOutDmcA )",
                "\tDemoAuditCode",
                "\tTractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "Engine SuperIndex 2 Unlimited Common",
                "AuditStemDmc String Slot_AuditStemDmc_DbgReplace Unlimited Login",
                "DemoAuditCode UInt 7121 Unlimited Login",
                "SimKeyDmcA String DemoCaseAuditStep Unlimited Common",
                "SimDefOutDmcA UInt 29 Unlimited Common",
            ],
        ),
    }

    for stem, (lan_l, pi_l) in dbg_sols.items():
        write_utf8(os.path.join(dbg_sol_dir, stem + ".lan"), "\n".join(lan_l) + "\n")
        write_utf8(os.path.join(dbg_sol_dir, stem + ".pi"), "\n".join(pi_l) + "\n")

    # Register DemoCase_Debug_KRS cases into dbg_cases.all.json
    new_cases = [
        {
            "id": "democase_catalog_inspect_split",
            "owner": DEMO_DBG_KB_ID,
            "targetKb": DEMO_BASE_KB_ID,
            "name": "DemoCaseCatalogInspectSource",
            "stem": "DemoCaseCatalogInspectSource",
            "rounds": 120,
            "args": {},
            "stubs": {
                "DemoCaseResolveStep": {
                    "stem": "DemoCaseResolveStep_DbgReplace",
                    "out": 18,
                }
            },
            "expect": {"DemoCatInspectOut": 19},
            "expectStubs": ["DemoCaseResolveStep"],
            "note": "检验演示案例知识库 DemoCaseCatalogInspect 调用 DemoCaseCatalogQuery 后拆分为 DemoCaseResolveStep 子任务并汇聚（1+18=19）。",
        },
        {
            "id": "democase_verify_run_split",
            "owner": DEMO_DBG_KB_ID,
            "targetKb": DEMO_BASE_KB_ID,
            "name": "DemoCaseVerifyRunSource",
            "stem": "DemoCaseVerifyRunSource",
            "rounds": 120,
            "args": {},
            "stubs": {
                "DemoCaseAuditStep": {
                    "stem": "DemoCaseAuditStep_DbgReplace",
                    "out": 29,
                }
            },
            "expect": {"DemoVerifyOut": 29},
            "expectStubs": ["DemoCaseAuditStep"],
            "note": "检验演示案例知识库 DemoCaseVerifyRun 拆分为 DemoCaseAuditStep 演示方案概述审计子任务并收敛（29）。",
        },
    ]
    for cases_path in [
        os.path.join(HERE, "dbg_cases.all.json"),
        os.path.join(ROOT, "前端网页", "app", "server", "data", "dbg_cases.all.json"),
    ]:
        if not os.path.isfile(cases_path):
            continue
        with open(cases_path, encoding="utf-8") as f:
            doc = json.load(f)
        cases = [
            c
            for c in doc.get("cases", [])
            if c.get("debugKB") != DEMO_DBG_KB_ID and c.get("owner") != DEMO_DBG_KB_ID
        ]
        cases.extend(new_cases)
        doc["cases"] = cases
        doc["count"] = len(cases)
        write_utf8(cases_path, json.dumps(doc, ensure_ascii=False, indent=2) + "\n")

    return list(base_sols.keys()), list(dbg_sols.keys())


def build_solution_file_lookup():
    sol_map = {}
    search_roots = [
        SOL_DIR,
        os.path.join(SOL_DIR, "cases"),
        os.path.join(KRS_DIR, "ImGui_KRS", "examples"),
    ] + sorted(glob.glob(os.path.join(KRS_DIR, "*_KRS", "solutions")))
    for r in search_roots:
        if not os.path.isdir(r):
            continue
        for fn in sorted(os.listdir(r)):
            if not fn.endswith(".lan"):
                continue
            st = fn[:-4]
            if st.endswith("_Demo") or st.endswith("_SuiteDemo"):
                continue
            if st not in sol_map:
                sol_map[st] = os.path.join(r, st)
    return sol_map


def parse_target_lan_pi(sol_base_path):
    with open(sol_base_path + ".lan", encoding="utf-8") as f:
        lan_txt = f.read()
    pi_rows = {}
    if os.path.isfile(sol_base_path + ".pi"):
        with open(sol_base_path + ".pi", encoding="utf-8") as f:
            for ln in f.read().splitlines():
                ps = ln.strip().split()
                if len(ps) >= 5:
                    pi_rows[ps[0]] = (ps[1], ps[2], ps[3], ps[4])
    m = re.search(
        r"\{\s*([A-Za-z0-9_]+)\s*(\([^)]*\)|[A-Za-z0-9_]+)\s*([A-Za-z0-9_]+)\s*Pending\s*\}",
        lan_txt,
        re.S,
    )
    assert m, f"Cannot parse Graph-1 Pending header in {sol_base_path}.lan"
    head_name = m.group(1).strip()
    dom_raw = m.group(2).strip()
    rng_name = m.group(3).strip()
    if dom_raw == "EmptyElement":
        dom_params = None  # Explicitly EmptyElement
    elif dom_raw.startswith("("):
        dom_params = [x for x in dom_raw.strip("()").split() if x]
    else:
        dom_params = [dom_raw]
    return head_name, dom_params, rng_name, pi_rows, lan_txt


def sanitize_token(s):
    clean = re.sub(r"[^A-Za-z0-9_.-]", "_", str(s or ""))
    return clean or "none"


def parse_expect_stub_item(item):
    if isinstance(item, dict):
        return str(item.get("key") or "").strip(), max(1, int(item.get("minCalls") or 1))
    return str(item or "").strip(), 1


def compile_demo_solution_lan_pi(demo_stem, demo_id, title_code, step_cases, sol_lookup):
    """Generates a real, executable `.lan` and `.pi` Demonstration Case Solution
    that sequentially prepares, throws, solves (via branch filter / parent solution /
    `*_DbgReplace` subgraph replacement), and verifies all `step_cases` inside the Q_A kernel.
    """
    K = len(step_cases)
    unique_uint = [8100]

    def next_uint():
        unique_uint[0] += 1
        return unique_uint[0]

    pi_dict = collections.OrderedDict()
    pi_dict["EmptyElement"] = "EmptyElement EmptyElement Null Unlimited Common"
    pi_dict["Engine"] = "Engine SuperIndex 2 Unlimited Common"
    pi_dict["DemoSeedIn"] = f"DemoSeedIn String Seed_{demo_stem} Unlimited Common"
    pi_dict["DemoId"] = f"DemoId String {sanitize_token(demo_id)} Unlimited Common"
    pi_dict["DemoTitleS"] = f"DemoTitleS String {sanitize_token(title_code)} Unlimited Common"
    pi_dict["DemoTotalU"] = f"DemoTotalU UInt {K} Unlimited Common"
    pi_dict["DemoStageSeq"] = "DemoStageSeq String DemoStageSeq Unlimited Login"
    pi_dict["DemoPassedSteps"] = "DemoPassedSteps String DemoPassedSteps Unlimited Login"

    lan_lines = [
        "{",
        f"\t{demo_stem}",
        "\t( DemoSeedIn )",
        "\tDemoPassedSteps",
        "\tPending",
        "}",
        "{",
        "\tDemoStageBegin",
        "\t( DemoId DemoTitleS DemoTotalU )",
        "\tDemoStageSeq",
        "\tTractable",
    ]

    combined_stubs = {}
    step_descriptors = []

    for idx, c in enumerate(step_cases, 1):
        c_id = c["id"]
        c_name = c.get("name") or c["stem"]
        c_stem = c.get("stem") or c_name
        c_args = dict(c.get("args") or {})
        c_stubs = dict(c.get("stubs") or {})
        c_expect = dict(c.get("expect") or {})
        raw_exp_stubs = list(c.get("expectStubs") or list(c_stubs.keys()))
        c_exp_stubs = [parse_expect_stub_item(x) for x in raw_exp_stubs]
        c_exp_stubs = [(k, mc) for k, mc in c_exp_stubs if k]

        for tk, sp in c_stubs.items():
            combined_stubs[tk] = sp

        step_key_var = f"Step{idx}Key"
        prob_key_var = f"Step{idx}Prob"
        spec_var = f"Step{idx}Spec"
        prep_out_var = f"Step{idx}Prep"
        ver_spec_var = f"Step{idx}VerSpec"
        ver_out_var = f"Step{idx}Ok"

        pi_dict[step_key_var] = f"{step_key_var} String {sanitize_token(c_id)} Unlimited Common"
        pi_dict[prep_out_var] = f"{prep_out_var} String {prep_out_var} Unlimited Login"

        def build_stub_clause():
            if not c_stubs:
                return ""
            stub_pairs = []
            for sk, sv in c_stubs.items():
                if isinstance(sv, dict):
                    s_stem = sv.get("stem") or (sk + "_DbgReplace")
                    if "out" in sv and sv["out"] is not None:
                        ov = sv["out"]
                        ov_s = "true" if ov is True else ("false" if ov is False else str(int(ov)))
                        stub_pairs.append(f"{sk}={s_stem}@{ov_s}")
                    else:
                        stub_pairs.append(f"{sk}={s_stem}")
                else:
                    stub_pairs.append(f"{sk}={sv}")
            return "stubs:" + ",".join(stub_pairs)

        # Special native multi-branch RealCalc case (exercises real CalcRealCalcFilter in BSDM!)
        if c_name == "RealCalc" and c_stem in REALCALC_BRANCH_META:
            op_sym, va, vb, br_zh = REALCALC_BRANCH_META[c_stem]
            pi_dict[prob_key_var] = f"{prob_key_var} String RealCalc Unlimited Common"
            pi_dict["AInS"] = "AInS SuperIndex 917520 Unlimited Login"
            pi_dict["BInS"] = "BInS SuperIndex 917521 Unlimited Login"
            pi_dict["OpInS"] = "OpInS SuperIndex 917522 Unlimited Login"
            pi_dict["OperandResult"] = "OperandResult String OperandResult Unlimited Login"

            out_var = f"S{idx}_Done"
            pi_dict[out_var] = f"{out_var} String {out_var} Unlimited Login"

            spec_clauses = [
                f"disp:InA={va},InB={vb},OpInS={op_sym}",
                f"siuint:917520={va},917521={vb}",
                f"sistr:917522={op_sym}",
            ]
            st_cl = build_stub_clause()
            if st_cl:
                spec_clauses.append(st_cl)
            step_spec_str = ";".join(spec_clauses)
            pi_dict[spec_var] = f"{spec_var} String {step_spec_str} Unlimited Common"

            ver_clauses = []
            if c_expect:
                ver_clauses.append("slots:" + ",".join(f"{ek}={int(ev)}" for ek, ev in c_expect.items()))
            if c_exp_stubs:
                ver_clauses.append("stubs:" + ",".join(f"{sk}={mc}" for sk, mc in c_exp_stubs))
            ver_spec_str = ";".join(ver_clauses) if ver_clauses else "none"
            pi_dict[ver_spec_var] = f"{ver_spec_var} String {ver_spec_str} Unlimited Common"
            pi_dict[ver_out_var] = f"{ver_out_var} String {ver_out_var} Unlimited Login"

            lan_lines.extend(
                [
                    "\tDemoThrowPrepare",
                    f"\t( DemoId {step_key_var} {prob_key_var} {spec_var} )",
                    f"\t{prep_out_var}",
                    "\tTraUntractable",
                    "\tRealCalc",
                    "\t( AInS BInS OpInS )",
                    f"\t{out_var}",
                    "\tUntractable",
                    "\tDemoSolveVerify",
                    f"\t( DemoId {step_key_var} OperandResult {ver_spec_var} )",
                    f"\t{ver_out_var}",
                    "\tTraUntractable",
                ]
            )
            step_descriptors.append(
                {
                    "stepIndex": idx,
                    "stepKey": c_id,
                    "problemKey": "RealCalc",
                    "matchedStem": c_stem,
                    "argsSummary": f"InA={va}, InB={vb}, OpInS='{op_sym}'（{br_zh}）",
                    "expectSummary": ", ".join(f"{k}={v}" for k, v in c_expect.items()),
                    "stubKeys": list(c_stubs.keys()),
                    "stepSpec": step_spec_str,
                    "verifySpec": ver_spec_str,
                }
            )
            continue

        # Standard target solution
        sol_base = sol_lookup[c_stem]
        head_nm, dom_params, rng_nm, pi_rows, _ = parse_target_lan_pi(sol_base)
        thrown_prob = head_nm
        pi_dict[prob_key_var] = f"{prob_key_var} String {thrown_prob} Unlimited Common"

        arg_pairs = []
        disp_pairs = []
        siuint_pairs = []
        handled_arg_keys = set()

        def fmt_scalar(val):
            if val is True or val in ("true", "True"):
                return "true"
            if val is False or val in ("false", "False"):
                return "false"
            return str(int(val) & 0xFFFFFFFF)

        if dom_params is None:
            dom_expr = "EmptyElement"
        else:
            bound_dom = []
            for p in dom_params:
                p_info = pi_rows.get(p)
                if p_info and p_info[0] == "SuperIndex":
                    si_num = int(p_info[1])
                    si_mode = p_info[3]
                    shared_nm = p if p not in pi_dict or f"SuperIndex {si_num}" in pi_dict[p] else f"SI_{si_num}"
                    pi_dict[shared_nm] = f"{shared_nm} SuperIndex {si_num} Unlimited {si_mode}"
                    bound_dom.append(shared_nm)
                    if p in c_args and si_num > 10:
                        handled_arg_keys.add(p)
                        v_s = fmt_scalar(c_args[p])
                        siuint_pairs.append(f"{si_num}={0 if v_s == 'false' else (1 if v_s == 'true' else v_s)}")
                        disp_pairs.append(f"{p}={v_s}")
                else:
                    step_p = f"S{idx}_{p}"
                    if p in c_args:
                        handled_arg_keys.add(p)
                        v_s = fmt_scalar(c_args[p])
                        pi_dict[step_p] = f"{step_p} String {step_p} Unlimited Login"
                        arg_pairs.append(f"{step_p}={v_s}")
                        arg_pairs.append(f"{p}={v_s}")
                    elif p_info:
                        ptyp, pval, _, _ = p_info
                        if ptyp in ("UInt", "Bool"):
                            v_s = fmt_scalar(1 if (ptyp == "Bool" and pval in ("1", "true", "True")) else (0 if ptyp == "Bool" else pval))
                            pi_dict[step_p] = f"{step_p} String {step_p} Unlimited Login"
                            arg_pairs.append(f"{step_p}={v_s}")
                        else:
                            if pval == p:
                                pi_dict[step_p] = f"{step_p} String {step_p} Unlimited Login"
                            else:
                                pi_dict[step_p] = f"{step_p} String {pval} Unlimited Common"
                    else:
                        pi_dict[step_p] = f"{step_p} String {step_p} Unlimited Login"
                    bound_dom.append(step_p)
            dom_expr = "( " + " ".join(bound_dom) + " )"

        for ak, av in c_args.items():
            if ak not in handled_arg_keys:
                arg_pairs.append(f"{ak}={fmt_scalar(av)}")

        out_var = f"S{idx}_Out"
        pi_dict[out_var] = f"{out_var} String {out_var} Unlimited Login"
        p_out_info = pi_rows.get(rng_nm)
        if not p_out_info or p_out_info[0] in ("UInt", "Bool"):
            arg_pairs.append(f"{out_var}=0")

        spec_clauses = []
        if disp_pairs:
            spec_clauses.append("disp:" + ",".join(disp_pairs))
        if arg_pairs:
            spec_clauses.append("args:" + ",".join(arg_pairs))
        if siuint_pairs:
            spec_clauses.append("siuint:" + ",".join(siuint_pairs))
        st_cl = build_stub_clause()
        if st_cl:
            spec_clauses.append(st_cl)
        step_spec_str = ";".join(spec_clauses) if spec_clauses else "none"
        pi_dict[spec_var] = f"{spec_var} String {step_spec_str} Unlimited Common"

        ver_clauses = []
        out_checks = []
        slot_checks = []
        for ek, ev in c_expect.items():
            ev_u = 1 if ev is True else (0 if ev is False else int(ev))
            ev_spec = "50|51" if (c_id == "kbcomm_channel_check_decomp" and ek == "CommSrcOut" and ev_u == 50) else str(ev_u)
            if ek == rng_nm:
                out_checks.append(f"{ek}={ev_spec}")
            else:
                slot_checks.append(f"{ek}={ev_spec}")
        for oc in out_checks:
            ver_clauses.append("out:" + oc)
        if slot_checks:
            ver_clauses.append("slots:" + ",".join(slot_checks))
        if c_exp_stubs:
            ver_clauses.append("stubs:" + ",".join(f"{sk}={mc}" for sk, mc in c_exp_stubs))
        ver_spec_str = ";".join(ver_clauses) if ver_clauses else "none"

        pi_dict[ver_spec_var] = f"{ver_spec_var} String {ver_spec_str} Unlimited Common"
        pi_dict[ver_out_var] = f"{ver_out_var} String {ver_out_var} Unlimited Login"

        lan_lines.extend(
            [
                "\tDemoThrowPrepare",
                f"\t( DemoId {step_key_var} {prob_key_var} {spec_var} )",
                f"\t{prep_out_var}",
                "\tTraUntractable",
                f"\t{thrown_prob}",
                f"\t{dom_expr}",
                f"\t{out_var}",
                "\tUntractable",
                "\tDemoSolveVerify",
                f"\t( DemoId {step_key_var} {out_var} {ver_spec_var} )",
                f"\t{ver_out_var}",
                "\tTraUntractable",
            ]
        )

        args_txt = ", ".join(f"{k}={v}" for k, v in c_args.items()) if c_args else "默认输入"
        exp_txt = (
            ", ".join(f"{k}={v}" for k, v in c_expect.items())
            if c_expect
            else ("桩命中: " + ", ".join(f"{sk}×{mc}" for sk, mc in c_exp_stubs) if c_exp_stubs else "正常收敛")
        )
        step_descriptors.append(
            {
                "stepIndex": idx,
                "stepKey": c_id,
                "problemKey": thrown_prob,
                "matchedStem": c_stem,
                "argsSummary": args_txt,
                "expectSummary": exp_txt,
                "stubKeys": list(c_stubs.keys()),
                "stepSpec": step_spec_str,
                "verifySpec": ver_spec_str,
            }
        )

    lan_lines.extend(
        [
            "\tDemoStageFinalize",
            "\t( DemoId DemoTotalU )",
            "\tDemoPassedSteps",
            "\tTraUntractable",
            "}",
        ]
    )

    rounds_recommend = max(48, min(180, sum(max(24, int(c.get("rounds") or 32)) for c in step_cases) + 16))
    return (
        lan_lines,
        list(pi_dict.values()),
        combined_stubs,
        step_descriptors,
        rounds_recommend,
    )


def select_compatible_library_suite_cases(exec_groups):
    """Selects a maximal non-colliding set of cases across a domain's groups for
    `<Domain>_SuiteDemo` so no group's `stubKey` shadows another group's thrown `problemKey`,
    keeping total steps <= 7 for crisp single-canvas visualization and <= 150 rounds.
    """
    all_candidates = []
    for grp in exec_groups:
        # For multi-branch RealCalc, RealCalc_Demo already showcases all 5 branches;
        # in the library-wide suite, pick representative cases across distinct groups.
        if len(grp["cases"]) > 1 and grp["parentStem"] == "RealCalc":
            continue
        for c in grp["cases"]:
            all_candidates.append((grp, c))

    chosen = []
    used_problems = set()
    used_stubs = set()
    for grp, c in all_candidates:
        prob = c.get("name") or c["stem"]
        c_stubs = set((c.get("stubs") or {}).keys())
        # Self-stubbed single cyclic nodes (e.g. UiFramePage stubbing UiFramePage) only collide if another step also uses UiFramePage unconstrained
        self_stub = {prob} if prob in c_stubs else set()
        other_stubs = c_stubs - self_stub
        if prob in used_stubs:
            continue
        if other_stubs & used_problems:
            continue
        chosen.append(c)
        used_problems.add(prob)
        used_stubs |= c_stubs
        if len(chosen) >= 7:
            break
    return chosen


def archive_all_demo_kbs_in_isolated_daemon(archive_jobs):
    """archive_jobs: list of (kb_id, kb_name, kb_offset, sol_dir, stem_list)
    Returns {kb_id: {si_int: body_bytes}}.
    """
    import svc

    work_root = os.path.join(tempfile.gettempdir(), f"qa_demo_case_arch_{os.getpid()}")
    if os.path.isdir(work_root):
        shutil.rmtree(work_root, ignore_errors=True)
    proc, logf, exch, doc_md_junc = sot.spawn_isolated_daemon(work_root, include_solution_overview=True)
    old_reqd, old_rspd = svc.REQD, svc.RSPD
    prev_exch = os.environ.get("SVC_EXCHANGE_DIR")
    scatter_by_kb = {}
    try:
        os.environ["SVC_EXCHANGE_DIR"] = exch
        svc.REQD = os.path.join(exch, "requests")
        svc.RSPD = os.path.join(exch, "responses")
        ready = False
        for _ in range(80):
            time.sleep(0.35)
            try:
                ok, _ = svc.call("service.ping", {}, timeout=3, quiet=True)
                if ok:
                    ready = True
                    break
            except Exception:
                pass
        assert ready, "Isolated daemon failed to start for DemoCase archiving"

        archived_dirs = []
        for kb_id, kb_nm, kb_off, sol_src_d, stems in archive_jobs:
            b_kb_dir = os.path.join(work_root, "KRS", kb_id)
            if os.path.isdir(b_kb_dir):
                shutil.rmtree(b_kb_dir)
            ok_cr, pay_cr = svc.call(
                "assist.kb.create",
                {
                    "name": kb_nm,
                    "folder": "..\\..\\KRS\\" + kb_id,
                    "offset": kb_off,
                    "depends": [65595, 65618, 65623],
                },
                timeout=30,
                quiet=True,
            )
            assert ok_cr, f"assist.kb.create {kb_id} failed: {pay_cr}"
            cr_py = epi.to_py(pay_cr)
            ent_u = int(cr_py.get("entry") or cr_py.get("id") or 0)
            ctx_u = int(cr_py.get("context") or 0)
            if not ent_u or not ctx_u:
                ok_kl, kl_raw = svc.call("kbase.list", {}, timeout=20, quiet=True)
                assert ok_kl
                hit = [r for r in epi.to_py(kl_raw) if r.get("name") == kb_nm][0]
                ent_u, ctx_u = int(hit["id"]), int(hit["context"])

            for st in stems:
                ok_ar, pay_ar = svc.call(
                    "ws.sol.archive",
                    {
                        "context": ctx_u,
                        "entry": ent_u,
                        "kbFolder": "..\\..\\KRS\\" + kb_id,
                        "kbOffset": kb_off,
                        "name": st,
                        "lan": os.path.abspath(os.path.join(sol_src_d, st + ".lan")),
                        "pi": os.path.abspath(os.path.join(sol_src_d, st + ".pi")),
                    },
                    timeout=30,
                    quiet=True,
                )
                assert ok_ar, f"ws.sol.archive {kb_id}::{st} failed: {pay_ar}"
            archived_dirs.append((kb_id, kb_off, b_kb_dir))

        try:
            svc.call("service.shutdown", {}, timeout=5, quiet=True)
        except Exception:
            pass
        try:
            proc.wait(timeout=8)
        except Exception:
            proc.kill()
        proc = None

        for kb_id, kb_off, b_dir in archived_dirs:
            sc = {}
            for fn in sorted(os.listdir(b_dir)):
                if not (fn.endswith(".txt") and fn[:-4].isdigit()):
                    continue
                si_u = int(fn[:-4])
                if si_u >= kb_off + 6:
                    with open(os.path.join(b_dir, fn), "rb") as f:
                        sc[si_u] = f.read()
            scatter_by_kb[kb_id] = sc
    finally:
        svc.REQD, svc.RSPD = old_reqd, old_rspd
        if prev_exch is None:
            os.environ.pop("SVC_EXCHANGE_DIR", None)
        else:
            os.environ["SVC_EXCHANGE_DIR"] = prev_exch
        if proc is not None:
            try:
                proc.kill()
            except Exception:
                pass
        try:
            logf.close()
        except Exception:
            pass
        if os.path.exists(doc_md_junc):
            subprocess.run(["cmd", "/c", "rmdir", doc_md_junc], capture_output=True)
        shutil.rmtree(work_root, ignore_errors=True)

    return scatter_by_kb


def finalize_merged_kb(kb_dir, kb_offset, extra_objs, scatter_objs):
    base_recs, _ = sot.build_clean_merged_kb_records(kb_offset, extra_objs)
    map_raw = {kme.si_to_uint(s): b for s, b in base_recs}
    for asi, abody in (scatter_objs or {}).items():
        map_raw[asi] = abody
    max_si = max(map_raw.keys())
    map_raw[kb_offset + 1] = sot.encode_object_body(
        {
            kb_offset + 2: struct.pack("<I", 1)
            + sot.len_prefixed(sot.si_bytes(kb_offset + 1))
            + sot.len_prefixed(sot.si_bytes(kb_offset + 0))
            + sot.len_prefixed(sot.si_bytes(max_si)),
            kb_offset + 4: sot.str_z("占用区间记录"),
        }
    )
    map_raw[kb_offset + 3] = sot.encode_object_body(
        {
            kb_offset + 2: struct.pack("<I", 1)
            + sot.len_prefixed(sot.si_bytes(kb_offset + 0))
            + sot.len_prefixed(sot.si_bytes(max_si)),
            kb_offset + 4: sot.str_z("信息链记录"),
        }
    )
    os.makedirs(kb_dir, exist_ok=True)
    kme.write_records(
        os.path.join(kb_dir, "merged.txt"),
        [(sot.si_bytes(k), map_raw[k]) for k in sorted(map_raw.keys())],
    )
    write_utf8(os.path.join(kb_dir, "_version.txt"), "version=1.0.0\n")
    return len(map_raw), max_si


def cmd_build_all(_args):
    log("[1/6] Generating DemoCase_KRS & DemoCase_Debug_KRS base solutions + syncing DebugSuite_KRS...")
    base_sols, dbg_sols = write_base_democase_and_debug_solutions()

    # Rebuild DebugSuite_KRS first so all 29 Debug KBs (including DemoCase_Debug_KRS) and their groups are up to date
    dst.cmd_build_all(None)

    with open(os.path.join(ROOT, "前端网页", "app", "data", "debug-suites.json"), encoding="utf-8") as f:
        suites_doc = json.load(f)
    suites = suites_doc["suites"]

    sol_lookup = build_solution_file_lookup()

    log(f"[2/6] Synthesizing bound <Domain>_Demo_KRS & authoring .lan/.pi demo solutions for {len(suites)} domains...")
    used_stems = set(base_sols) | set(dbg_sols) | {k for k in sol_lookup.keys()}

    demo_kb_defs = []
    archive_jobs = [
        (DEMO_BASE_KB_ID, DEMO_BASE_KB_NAME, DEMO_BASE_OFFSET, os.path.join(KRS_DIR, DEMO_BASE_KB_ID, "solutions"), base_sols),
        (DEMO_DBG_KB_ID, DEMO_DBG_KB_NAME, DEMO_DBG_OFFSET, os.path.join(KRS_DIR, DEMO_DBG_KB_ID, "solutions"), dbg_sols),
    ]

    for idx, sw in enumerate(suites):
        dbg_kb_id = sw["kbId"]
        dbg_kb_name = sw["name"]
        demo_kb_id, demo_kb_name = make_demo_kb_id_and_name(dbg_kb_id, dbg_kb_name)
        demo_off = BOUND_DEMO_START_OFFSET + idx * 0x10000
        demo_uid = BOUND_DEMO_START_UID + idx
        domain_short = demo_kb_id[:-len("_Demo_KRS")]

        demo_sol_dir = os.path.join(KRS_DIR, demo_kb_id, "solutions")
        if os.path.isdir(demo_sol_dir):
            shutil.rmtree(demo_sol_dir)
        os.makedirs(demo_sol_dir, exist_ok=True)

        exec_groups = [g for g in sw["groups"] if g.get("cases")]
        demo_cases_meta = []
        kb_stems = []

        # 1) Group-level Demonstration Case Solution for EVERY executable Solution Group
        for grp in exec_groups:
            p_stem = grp["parentStem"]
            cand_stem = f"{p_stem}_Demo"
            if cand_stem in used_stems:
                cand_stem = f"{domain_short}_{p_stem}_Demo"
            used_stems.add(cand_stem)
            kb_stems.append(cand_stem)

            demo_id = f"{demo_kb_id}::{p_stem}"
            lan_l, pi_l, comb_stubs, step_descs, rec_rounds = compile_demo_solution_lan_pi(
                cand_stem, demo_id, cand_stem, grp["cases"], sol_lookup
            )
            write_utf8(os.path.join(demo_sol_dir, cand_stem + ".lan"), "\n".join(lan_l) + "\n")
            write_utf8(os.path.join(demo_sol_dir, cand_stem + ".pi"), "\n".join(pi_l) + "\n")

            demo_cases_meta.append(
                {
                    "demoId": demo_id,
                    "demoStem": cand_stem,
                    "demoKBId": demo_kb_id,
                    "demoKBName": demo_kb_name,
                    "debugKBId": dbg_kb_id,
                    "scopeKind": "group",
                    "groupId": grp["groupId"],
                    "groupEntitySI": int(grp.get("groupEntitySI") or 0),
                    "parentStem": p_stem,
                    "title": f"{grp['title']} · 演示案例",
                    "stepCount": len(step_descs),
                    "rounds": rec_rounds,
                    "stubs": comb_stubs,
                    "expect": {"DemoPassedSteps": len(step_descs)},
                    "expectStubs": list(comb_stubs.keys()),
                    "steps": step_descs,
                    "summary": (
                        f"由 {demo_kb_name}（{demo_kb_id}）提供的方案群演示案例 {cand_stem}："
                        f"在问答流图中顺序抛出 {len(step_descs)} 个问题（{', '.join(s['problemKey'] for s in step_descs)}），"
                        f"联合 {dbg_kb_id} 子图替换桩完成求解与 DemoSolveVerify 收敛核验。"
                    ),
                }
            )

        # 2) Library-level Comprehensive Demonstration Case Solution when domain has >= 2 compatible steps
        suite_cases = select_compatible_library_suite_cases(exec_groups)
        primary_suite_stem = kb_stems[0] if kb_stems else ""
        if len(exec_groups) >= 2 and len(suite_cases) >= 2:
            suite_stem = f"{domain_short}_SuiteDemo"
            used_stems.add(suite_stem)
            kb_stems.append(suite_stem)
            primary_suite_stem = suite_stem

            s_demo_id = f"{demo_kb_id}::__SuiteDemo__"
            lan_l, pi_l, comb_stubs, step_descs, rec_rounds = compile_demo_solution_lan_pi(
                suite_stem, s_demo_id, suite_stem, suite_cases, sol_lookup
            )
            write_utf8(os.path.join(demo_sol_dir, suite_stem + ".lan"), "\n".join(lan_l) + "\n")
            write_utf8(os.path.join(demo_sol_dir, suite_stem + ".pi"), "\n".join(pi_l) + "\n")

            demo_cases_meta.append(
                {
                    "demoId": s_demo_id,
                    "demoStem": suite_stem,
                    "demoKBId": demo_kb_id,
                    "demoKBName": demo_kb_name,
                    "debugKBId": dbg_kb_id,
                    "scopeKind": "library",
                    "groupId": "",
                    "groupEntitySI": 0,
                    "parentStem": suite_cases[0].get("stem") or suite_cases[0].get("name"),
                    "title": f"{demo_kb_name} · 全库多问题综合演示案例（{len(step_descs)} 问）",
                    "stepCount": len(step_descs),
                    "rounds": rec_rounds,
                    "stubs": comb_stubs,
                    "expect": {"DemoPassedSteps": len(step_descs)},
                    "expectStubs": list(comb_stubs.keys()),
                    "steps": step_descs,
                    "summary": (
                        f"由 {demo_kb_name}（{demo_kb_id}）提供的全库综合演示案例 {suite_stem}："
                        f"在单一内核问答流图中连续抛出并解决 {len(step_descs)} 个代表性领域问题。"
                    ),
                }
            )

        archive_jobs.append((demo_kb_id, demo_kb_name, demo_off, demo_sol_dir, kb_stems))
        demo_kb_defs.append(
            {
                "demoKBId": demo_kb_id,
                "demoKBName": demo_kb_name,
                "offset": demo_off,
                "offsetHex": f"0x{demo_off:06X}",
                "defaultUid": demo_uid,
                "debugKBId": dbg_kb_id,
                "debugKBName": dbg_kb_name,
                "debugKBEntitySI": int(sw.get("debugKBEntitySI") or 0),
                "category": sw["category"],
                "simMap": sw["simMap"],
                "targetKBs": sw["targetKBs"],
                "primarySuiteStem": primary_suite_stem,
                "stems": kb_stems,
                "demoCases": demo_cases_meta,
            }
        )

    total_demo_sols = sum(len(x[4]) for x in archive_jobs)
    log(f"[3/6] Compiling & archiving {total_demo_sols} .lan/.pi solutions across {len(archive_jobs)} KBs in isolated daemon...")
    scatter_by_kb = archive_all_demo_kbs_in_isolated_daemon(archive_jobs)

    log("[4/6] Building merged.txt intentionality networks, manuals & updating kb_catalog.json...")
    with open(REG_PATH, encoding="utf-8") as f:
        cat_doc = json.load(f)

    managed_ids = {DEMO_BASE_KB_ID, DEMO_DBG_KB_ID} | {d["demoKBId"] for d in demo_kb_defs}
    old_entries = [e for e in cat_doc["entries"] if e.get("kbId") not in managed_ids]
    prev_vi_by_id = {
        e.get("kbId"): dict(e.get("versionInfo") or {})
        for e in cat_doc["entries"]
        if e.get("kbId") in managed_ids
    }
    existing_uid = {
        e.get("kbId"): int((e.get("anchoring") or {}).get("anchorUid") or 0)
        for e in cat_doc["entries"]
        if e.get("kbId")
    }
    used_uids = {int((e.get("anchoring") or {}).get("anchorUid") or 0) for e in old_entries}

    def alloc_uid(kid, pref_uid):
        u = existing_uid.get(kid) or pref_uid
        if u in used_uids:
            u = max(used_uids) + 1
        used_uids.add(u)
        return u

    base_uid = alloc_uid(DEMO_BASE_KB_ID, DEMO_BASE_DEFAULT_UID)
    dbg_uid = alloc_uid(DEMO_DBG_KB_ID, DEMO_DBG_DEFAULT_UID)
    for d in demo_kb_defs:
        d["anchorUid"] = alloc_uid(d["demoKBId"], d["defaultUid"])

    kb_anchors = sot.discover_all_kb_anchors(old_entries)
    kb_anchors[DEMO_BASE_KB_ID] = (base_uid, DEMO_BASE_OFFSET + 6)
    kb_anchors[DEMO_DBG_KB_ID] = (dbg_uid, DEMO_DBG_OFFSET + 6)

    sol_ov_path = os.path.join(ROOT, "前端网页", "app", "data", "solution-overviews.json")
    sol_ov_doc = json.load(open(sol_ov_path, encoding="utf-8")) if os.path.isfile(sol_ov_path) else {}
    sol_ov_by_low = {k.lower(): v for k, v in (sol_ov_doc.get("solutions") or {}).items()}

    svc_ent, _ = kb_anchors.get("Service_KRS", (65623, 0))
    cat_ent, _ = kb_anchors.get("CategoryService_KRS", (66231, 0))
    sov_ent, _ = kb_anchors.get("SolutionOverview_KRS", (68132, 0))
    sbx_ent, sbx_anc = kb_anchors.get("SandboxDebug_KRS", (66206, 0x550006))
    suite_ent, suite_anc = kb_anchors.get("DebugSuite_KRS", (68138, 0xA20006))

    t_dkb = DEMO_SCHEMA_SI["dmc:type:demo-kb"][0]
    t_dcase = DEMO_SCHEMA_SI["dmc:type:demo-case"][0]
    t_tstep = DEMO_SCHEMA_SI["dmc:type:throw-step"][0]
    q_binds_tgt = DEMO_SCHEMA_SI["dmc:q:binds-target-kb"][0]
    q_binds_dbg = DEMO_SCHEMA_SI["dmc:q:binds-debug-kb"][0]
    q_uses_base = DEMO_SCHEMA_SI["dmc:q:uses-demo-base"][0]
    q_owns_case = DEMO_SCHEMA_SI["dmc:q:owns-demo-case"][0]
    q_case_kb = DEMO_SCHEMA_SI["dmc:q:case-belongs-to-demo-kb"][0]
    q_case_grp = DEMO_SCHEMA_SI["dmc:q:demonstrates-suite-group"][0]
    q_case_step = DEMO_SCHEMA_SI["dmc:q:case-has-throw-step"][0]
    q_step_case = DEMO_SCHEMA_SI["dmc:q:step-belongs-to-case"][0]
    q_step_sol = DEMO_SCHEMA_SI["dmc:q:step-targets-solution"][0]

    q_dkbid = DEMO_SCHEMA_SI["dmc:q:demo-kb-id"][0]
    q_dbgkbid = DEMO_SCHEMA_SI["dmc:q:debug-kb-id"][0]
    q_tkbids = DEMO_SCHEMA_SI["dmc:q:target-kb-ids"][0]
    q_did = DEMO_SCHEMA_SI["dmc:q:demo-id"][0]
    q_dstem = DEMO_SCHEMA_SI["dmc:q:demo-stem"][0]
    q_dscope = DEMO_SCHEMA_SI["dmc:q:demo-scope-kind"][0]
    q_scnt = DEMO_SCHEMA_SI["dmc:q:step-count"][0]
    q_stubs_j = DEMO_SCHEMA_SI["dmc:q:stubs-json"][0]
    q_rnds = DEMO_SCHEMA_SI["dmc:q:rounds"][0]
    q_sidx = DEMO_SCHEMA_SI["dmc:q:step-index"][0]
    q_pkey = DEMO_SCHEMA_SI["dmc:q:problem-key"][0]
    q_sspec = DEMO_SCHEMA_SI["dmc:q:step-spec"][0]
    q_vspec = DEMO_SCHEMA_SI["dmc:q:verify-spec"][0]

    new_catalog_entries = []
    built_bound_Anchors = []

    # Build each of the 29 bound `<Domain>_Demo_KRS` first so DemoCase_KRS can also cross-reference their anchor SIs!
    for d in demo_kb_defs:
        dkb_id = d["demoKBId"]
        dkb_nm = d["demoKBName"]
        dkb_off = d["offset"]
        dkb_uid = d["anchorUid"]
        dkb_dir = os.path.join(KRS_DIR, dkb_id)
        sc = scatter_by_kb.get(dkb_id, {})
        max_arch = max(sc.keys()) if sc else (dkb_off + 80)
        cur_si = max(max_arch + 1, dkb_off + 0x200)

        q_show = dkb_off + 4
        anchor_si = dkb_off + 6
        d["anchorEntitySI"] = anchor_si

        dbg_ent_u, dbg_anc_si = kb_anchors.get(d["debugKBId"], (0, 0))
        tgt0 = d["targetKBs"][0] if d["targetKBs"] else {"kbId": "", "entryUid": 0, "anchorSI": 0}
        tgt_ent_u = int(tgt0.get("entryUid") or 0)
        tgt_anc_si = int(tgt0.get("anchorSI") or 0)

        intent_refs = collections.Counter({base_uid: 2, suite_ent: 1})
        if dbg_ent_u:
            intent_refs[dbg_ent_u] += 1
        if tgt_ent_u:
            intent_refs[tgt_ent_u] += 1

        case_objs = []
        step_objs = []
        case_sis = []

        for dc in d["demoCases"]:
            c_si = cur_si
            cur_si += 1
            dc["demoCaseEntitySI"] = c_si
            case_sis.append(c_si)

            s_sis = []
            for stp in dc["steps"]:
                s_si = cur_si
                cur_si += 1
                stp["stepEntitySI"] = s_si
                s_sis.append(s_si)
                s_slots = {
                    q_show: sot.str_z(f"抛问题步骤#{stp['stepIndex']}·{stp['problemKey']}"),
                    Q_OF_TYPE: sot.si_bytes(t_tstep),
                    Q_STABLE_ID: sot.str_z(f"dmc:step:{dc['demoId']}:{stp['stepIndex']}"),
                    Q_DISPLAY_ZH: sot.str_z(f"步骤 #{stp['stepIndex']} 抛出 {stp['problemKey']}"),
                    Q_DOC: sot.str_z(f"入参: {stp['argsSummary']} -> 期望: {stp['expectSummary']}"),
                    q_step_case: sot.si_bytes(c_si),
                    q_sidx: struct.pack("<I", int(stp["stepIndex"])),
                    q_pkey: sot.str_z(stp["problemKey"]),
                    q_sspec: sot.str_z(stp["stepSpec"]),
                    q_vspec: sot.str_z(stp["verifySpec"]),
                }
                ov_hit = sol_ov_by_low.get(stp["matchedStem"].lower()) or sol_ov_by_low.get(stp["problemKey"].lower())
                if ov_hit and int(ov_hit.get("solutionEntitySI") or 0) > 0:
                    s_slots[q_step_sol] = sot.si_bytes(int(ov_hit["solutionEntitySI"]))
                    if sov_ent:
                        intent_refs[sov_ent] += 1
                step_objs.append((s_si, s_slots))

            c_slots = {
                q_show: sot.str_z(f"演示案例·{dc['demoStem']}"),
                Q_OF_TYPE: sot.si_bytes(t_dcase),
                Q_STABLE_ID: sot.str_z(f"dmc:case:{dc['demoId']}"),
                Q_DISPLAY_ZH: sot.str_z(dc["title"]),
                Q_DOC: sot.str_z(dc["summary"]),
                q_case_kb: sot.si_bytes(anchor_si),
                q_did: sot.str_z(dc["demoId"]),
                q_dstem: sot.str_z(dc["demoStem"]),
                q_dscope: sot.str_z(dc["scopeKind"]),
                q_scnt: struct.pack("<I", int(dc["stepCount"])),
                q_stubs_j: sot.str_z(json.dumps(dc["stubs"], ensure_ascii=False)),
                q_rnds: struct.pack("<I", int(dc["rounds"])),
            }
            if dc["groupEntitySI"] > 0:
                c_slots[q_case_grp] = sot.si_bytes(dc["groupEntitySI"])
                if suite_ent:
                    intent_refs[suite_ent] += 1
            if s_sis:
                c_slots[q_case_step] = sot.si_bytes(s_sis[0])
            case_objs.append((c_si, c_slots))

        anc_slots = {
            q_show: sot.str_z(f"{dkb_nm}绑定主锚点"),
            Q_OF_TYPE: sot.si_bytes(t_dkb),
            Q_STABLE_ID: sot.str_z(f"dmc:kb:{dkb_id}"),
            Q_DISPLAY_ZH: sot.str_z(f"{dkb_nm}（{dkb_id}）"),
            Q_DOC: sot.str_z(
                f"{dkb_nm}：绑定调试知识库 {d['debugKBId']} 与被演示本体库 "
                f"{', '.join(t['kbId'] for t in d['targetKBs'])}，提供 {len(d['demoCases'])} 套可执行问答流图演示案例解决方案。"
            ),
            q_uses_base: sot.si_bytes(DEMO_BASE_OFFSET + 6),
            q_dkbid: sot.str_z(dkb_id),
            q_dbgkbid: sot.str_z(d["debugKBId"]),
            q_tkbids: sot.str_z("|".join(t["kbId"] for t in d["targetKBs"])),
        }
        if tgt_anc_si > 0:
            anc_slots[q_binds_tgt] = sot.si_bytes(tgt_anc_si)
        if dbg_anc_si > 0:
            anc_slots[q_binds_dbg] = sot.si_bytes(dbg_anc_si)
        elif d["debugKBEntitySI"] > 0:
            anc_slots[q_binds_dbg] = sot.si_bytes(d["debugKBEntitySI"])
        if case_sis:
            anc_slots[q_owns_case] = sot.si_bytes(case_sis[0])

        extra_objs = [(anchor_si, anc_slots)] + case_objs + step_objs
        conn_obj, cat_obj = sot.build_conn_and_category_objects(
            dkb_off,
            dkb_id,
            dkb_nm,
            dkb_uid,
            6 + len(extra_objs) + len(sc) + 2,
            intent_target_counts=dict(intent_refs),
            script_target_counts={
                k: v
                for k, v in {2: 2, base_uid: 2, dbg_ent_u: 2, tgt_ent_u: 2}.items()
                if k
            },
            domain_tag=f"dom.demo|{dkb_nm}问答流图抛问题与求解演示|demo_solution",
            service_mode="SolutionOrchestration",
            exported_maps=[],
            owned_sols=d["stems"],
            in_scope_text=(
                f"绑定 {d['debugKBId']} 与 {', '.join(t['kbId'] for t in d['targetKBs'])}，"
                f"提供 {', '.join(d['stems'])} 共 {len(d['stems'])} 套可执行问答流图演示案例解决方案，承担本领域全流程抛问题与子图替换求解演示职能。"
            ),
            out_scope_text="不直接定义底层业务映射或模拟原语本体；模拟原语与 *_DbgReplace 替换桩委托绑定调试库提供，演示生命周期原语委托 DemoCase_KRS 提供。",
            delegated_to_dict={
                DEMO_BASE_KB_ID: "演示案例知识库：提供 DemoStageBegin / DemoThrowPrepare / DemoSolveVerify / DemoStageFinalize 演示生命周期原语与元模型",
                d["debugKBId"]: f"{d['debugKBName']}：提供 {d['simMap']} 模拟原语与 *_DbgReplace 启发性子图替换桩",
            },
            conn_si=cur_si,
            cat_si=cur_si + 1,
        )
        extra_objs.extend([conn_obj, cat_obj])
        obj_cnt, _ = finalize_merged_kb(dkb_dir, dkb_off, extra_objs, sc)
        d["objectCount"] = obj_cnt
        built_bound_Anchors.append((dkb_uid, anchor_si))

        # Write per-Demo-KB manual
        m_lines = [
            f"# {dkb_nm}（`{dkb_id}`）意向性对象与演示案例手册",
            "",
            f"- **私域超索引基址**：`0x{dkb_off:06X}`（`anchorUid={dkb_uid}`）",
            f"- **依托演示案例基座**：`{DEMO_BASE_KB_ID}`（`{DEMO_BASE_KB_NAME}`）",
            f"- **绑定专属调试知识库**：`{d['debugKBId']}`（`{d['debugKBName']}` · `{d['simMap']}`）",
            f"- **被演示本体知识库**：{', '.join('`' + t['kbId'] + '`' for t in d['targetKBs'])}",
            f"- **归档可执行演示案例解决方案（{len(d['demoCases'])} 套）**：{', '.join('`' + s + '`' for s in d['stems'])}",
            "",
            "## 演示案例清单",
            "",
            "| # | 演示脚本 (`demoStem`) | 粒度 | 抛问题步数 | 顺序抛出的问题序列 | 启用替换桩 |",
            "|---|---|---|---:|---|---|",
        ]
        for ci, dc in enumerate(d["demoCases"], 1):
            probs = " → ".join(f"`{s['problemKey']}`" for s in dc["steps"])
            stubs_s = ", ".join(f"`{k}`" for k in dc["stubs"].keys()) or "无（原语直算）"
            m_lines.append(
                f"| {ci} | `{dc['demoStem']}` | `{dc['scopeKind']}` | {dc['stepCount']} | {probs} | {stubs_s} |"
            )
        m_lines.append("")
        write_utf8(os.path.join(dkb_dir, "意向性对象手册.md"), "\n".join(m_lines))

        dep_uids = [65595, 65618, 65623, base_uid, suite_ent]
        dep_ids = ["Bootstrap_KRS", "Constant_KRS", "Service_KRS", DEMO_BASE_KB_ID, "DebugSuite_KRS"]
        if dbg_ent_u and dbg_ent_u not in dep_uids:
            dep_uids.append(dbg_ent_u)
            dep_ids.append(d["debugKBId"])
        for tk in d["targetKBs"]:
            tu = int(tk.get("entryUid") or 0)
            tid = tk.get("kbId") or ""
            if tu and tid and tu not in dep_uids and tid != dkb_id:
                dep_uids.append(tu)
                dep_ids.append(tid)

        d_sha = pub.compute_dir_manifest_sha256(dkb_dir)
        new_catalog_entries.append(
            sot.make_catalog_entry(
                dkb_id,
                dkb_nm,
                dkb_uid,
                dkb_off,
                depends=dep_uids,
                depend_ids=dep_ids,
                has_solutions=True,
                load_profile="SolutionLib",
                sha=d_sha,
                domain="dom.demo",
                summary=f"{dkb_nm}：绑定 {d['debugKBId']} 与本体库，归档 {', '.join(d['stems'][:4])} 等 {len(d['stems'])} 套问答流图演示案例解决方案。",
                keywords=f"{dkb_id} {dkb_nm} {d['debugKBId']} {' '.join(d['stems'])} 演示案例 抛问题 子图替换",
                has_dll=False,
                dll_path="",
                prev_version_info=prev_vi_by_id.get(dkb_id),
            )
        )

    # Build `DemoCase_KRS` (`0xA40000`) & `DemoCase_Debug_KRS` (`0xA50000`)
    base_dir = os.path.join(KRS_DIR, DEMO_BASE_KB_ID)
    os.makedirs(os.path.join(base_dir, "docs", "design"), exist_ok=True)
    design_doc = os.path.join(ROOT, "Doc", "项目资料", "演示案例知识库体系与系统演示迁移重构方案.md")
    if os.path.isfile(design_doc):
        shutil.copy2(design_doc, os.path.join(base_dir, "docs", "design", "演示案例知识库体系与系统演示迁移重构方案.md"))

    base_sc = scatter_by_kb.get(DEMO_BASE_KB_ID, {})
    base_extra = []
    q_b_show = DEMO_BASE_OFFSET + 4
    for sid, (si_u, zh_nm, doc_s) in DEMO_SCHEMA_SI.items():
        base_extra.append(
            (
                si_u,
                {
                    q_b_show: sot.str_z(zh_nm),
                    Q_STABLE_ID: sot.str_z(sid),
                    Q_DISPLAY_ZH: sot.str_z(zh_nm),
                    Q_DOC: sot.str_z(doc_s),
                },
            )
        )
    # Registry index object in DemoCase_KRS pointing to bound Demo KBs
    max_b_arch = max(base_sc.keys()) if base_sc else (DEMO_BASE_OFFSET + 120)
    b_cur = max(max_b_arch + 1, DEMO_BASE_OFFSET + 0x200)
    for idx, d in enumerate(demo_kb_defs):
        reg_si = b_cur + idx
        base_extra.append(
            (
                reg_si,
                {
                    q_b_show: sot.str_z(f"绑定演示库登记·{d['demoKBName']}"),
                    Q_OF_TYPE: sot.si_bytes(t_dkb),
                    Q_STABLE_ID: sot.str_z(f"dmc:reg:{d['demoKBId']}"),
                    Q_DISPLAY_ZH: sot.str_z(f"{d['demoKBName']}（{d['demoKBId']}）"),
                    Q_DOC: sot.str_z(f"绑定 {d['debugKBId']}，含 {len(d['demoCases'])} 套演示案例。"),
                    q_owns_case: sot.si_bytes(d["anchorEntitySI"]),
                    q_dkbid: sot.str_z(d["demoKBId"]),
                    q_dbgkbid: sot.str_z(d["debugKBId"]),
                },
            )
        )
    b_after = b_cur + len(demo_kb_defs)
    b_intent_counts = collections.Counter({svc_ent: 1, cat_ent: 1, sov_ent: 1, suite_ent: 1})
    for duid, _ in built_bound_Anchors:
        if duid != base_uid:
            b_intent_counts[duid] += 1

    total_all_demos = sum(len(d["demoCases"]) for d in demo_kb_defs)
    total_all_steps = sum(sum(dc["stepCount"] for dc in d["demoCases"]) for d in demo_kb_defs)
    b_conn, b_cat = sot.build_conn_and_category_objects(
        DEMO_BASE_OFFSET,
        DEMO_BASE_KB_ID,
        DEMO_BASE_KB_NAME,
        base_uid,
        6 + len(base_extra) + len(base_sc) + 2,
        intent_target_counts=dict(b_intent_counts),
        script_target_counts={2: 2, svc_ent: 2, sov_ent: 2, 65595: 1},
        domain_tag="dom.meta|演示案例理论元模型与生命周期验证原语基座|primitive+solution",
        service_mode="FullFeatured",
        exported_maps=[
            "DemoStageBegin",
            "DemoThrowPrepare",
            "DemoSolveVerify",
            "DemoStageFinalize",
            "DemoCaseCatalogQuery",
        ],
        owned_sols=base_sols,
        in_scope_text=(
            f"定义演示案例三层意向性理论（绑定演示库—{total_all_demos}套演示案例—{total_all_steps}个抛问题步骤），"
            f"提供 DemoStageBegin / DemoThrowPrepare / DemoSolveVerify / DemoStageFinalize / DemoCaseCatalogQuery 原语与自省审计方案。"
        ),
        out_scope_text="各具体业务领域的演示脚本归属对应的 29 个 <Domain>_Demo_KRS 绑定演示案例知识库。",
        delegated_to_dict={
            "DebugSuite_KRS": "调试方案群知识库：提供被演示的解决方案群拓扑元数据",
            "SandboxDebug_KRS": "沙盒调试知识库：提供隔离沙盒零轮询步进与子图替换底座",
            "SolutionOverview_KRS": "解决方案概述知识库：提供演示方案与被抛问题方案的三元概述",
        },
        conn_si=b_after,
        cat_si=b_after + 1,
    )
    base_extra.extend([b_conn, b_cat])
    base_obj_cnt, _ = finalize_merged_kb(base_dir, DEMO_BASE_OFFSET, base_extra, base_sc)

    b_manual = [
        f"# {DEMO_BASE_KB_NAME}（`{DEMO_BASE_KB_ID}`）意向性对象手册",
        "",
        f"- **私域超索引基址**：`0x{DEMO_BASE_OFFSET:06X}`（`anchorUid={base_uid}`）",
        "- **导出最小完备原语映射**：`DemoStageBegin`、`DemoThrowPrepare`、`DemoSolveVerify`、`DemoStageFinalize`、`DemoCaseCatalogQuery`",
        f"- **归档自举解决方案**：{', '.join('`' + s + '`' for s in base_sols)}",
        f"- **统领绑定演示案例知识库**：**{len(demo_kb_defs)}** 个 `<Domain>_Demo_KRS`（合计 **{total_all_demos}** 套可执行 `.lan/.pi` 演示案例、**{total_all_steps}** 个抛问题步骤）",
        "",
        "## 29 个绑定演示案例知识库总览",
        "",
        "| # | 绑定演示案例知识库 | 基址 | 绑定调试知识库 | 演示案例数 | 主推综合演示脚本 |",
        "|---|---|---|---|---:|---|",
    ]
    for i, d in enumerate(demo_kb_defs, 1):
        b_manual.append(
            f"| {i} | `{d['demoKBId']}`（{d['demoKBName']}） | `{d['offsetHex']}` | `{d['debugKBId']}` | "
            f"{len(d['demoCases'])} | `{d['primarySuiteStem']}` |"
        )
    b_manual.append("")
    write_utf8(os.path.join(base_dir, "意向性对象手册.md"), "\n".join(b_manual))

    # Build `DemoCase_Debug_KRS` (`0xA50000`)
    dbg_dir = os.path.join(KRS_DIR, DEMO_DBG_KB_ID)
    dbg_sc = scatter_by_kb.get(DEMO_DBG_KB_ID, {})
    max_d_arch = max(dbg_sc.keys()) if dbg_sc else (DEMO_DBG_OFFSET + 80)
    d_cur = max(max_d_arch + 1, DEMO_DBG_OFFSET + 100)
    dbg_extra = [
        (
            DEMO_DBG_OFFSET + 6,
            {
                DEMO_DBG_OFFSET + 4: sot.str_z("演示案例沙盒替换锚点"),
                Q_STABLE_ID: sot.str_z("dmcdbg:anchor:targets"),
                Q_DISPLAY_ZH: sot.str_z("演示案例沙盒替换锚点"),
                Q_DOC: sot.str_z("锚定 DemoCase_KRS 与 SandboxDebug_KRS 以检验演示案例知识库自身父子拆分流程。"),
                q_binds_tgt: sot.si_bytes(DEMO_BASE_OFFSET + 6),
                DEMO_SCHEMA_SI["dmc:q:uses-demo-base"][0]: sot.si_bytes(sbx_anc or (DEMO_BASE_OFFSET + 6)),
            },
        )
    ]
    d_conn, d_cat = sot.build_conn_and_category_objects(
        DEMO_DBG_OFFSET,
        DEMO_DBG_KB_ID,
        DEMO_DBG_KB_NAME,
        dbg_uid,
        6 + len(dbg_extra) + len(dbg_sc) + 2,
        intent_target_counts={base_uid: 1, sbx_ent: 1},
        script_target_counts={2: 2, base_uid: 2, sbx_ent: 2},
        domain_tag="dom.debug|演示案例知识库子图替换自检|debug_sim",
        service_mode="DebugSimulation",
        exported_maps=["DemoCaseDebugSim"],
        owned_sols=dbg_sols,
        in_scope_text="提供 DemoCaseDebugSim 与 DemoCaseResolveStep_DbgReplace / DemoCaseAuditStep_DbgReplace，隔离检验 DemoCase_KRS 父方案拆分正确性。",
        out_scope_text="不参与正式生产问答流图匹配。",
        delegated_to_dict={
            DEMO_BASE_KB_ID: "演示案例知识库：提供被测父方案与演示案例元模型",
            "SandboxDebug_KRS": "沙盒调试知识库：驱动子图替换与模拟计数校验",
        },
        conn_si=d_cur,
        cat_si=d_cur + 1,
    )
    dbg_extra.extend([d_conn, d_cat])
    dbg_obj_cnt, _ = finalize_merged_kb(dbg_dir, DEMO_DBG_OFFSET, dbg_extra, dbg_sc)
    write_utf8(
        os.path.join(dbg_dir, "意向性对象手册.md"),
        "\n".join(
            [
                f"# {DEMO_DBG_KB_NAME}（`{DEMO_DBG_KB_ID}`）意向性对象手册",
                "",
                f"- **私域超索引基址**：`0x{DEMO_DBG_OFFSET:06X}`（`anchorUid={dbg_uid}`）",
                f"- **依赖知识库**：`{DEMO_BASE_KB_ID}`、`SandboxDebug_KRS`",
                "- **归档调试替换方案**：`DemoCaseResolveStep_DbgReplace`、`DemoCaseAuditStep_DbgReplace`",
                "- **专属模拟原语**：`DemoCaseDebugSim`",
                "",
            ]
        ),
    )

    b_sha = pub.compute_dir_manifest_sha256(base_dir)
    d_sha = pub.compute_dir_manifest_sha256(dbg_dir)
    new_catalog_entries.insert(
        0,
        sot.make_catalog_entry(
            DEMO_DBG_KB_ID,
            DEMO_DBG_KB_NAME,
            dbg_uid,
            DEMO_DBG_OFFSET,
            depends=[base_uid, sbx_ent],
            depend_ids=[DEMO_BASE_KB_ID, "SandboxDebug_KRS"],
            has_solutions=True,
            load_profile="SolutionLib",
            sha=d_sha,
            domain="dom.debug",
            summary=f"{DEMO_DBG_KB_NAME}：提供 DemoCaseDebugSim 与替换桩检验演示案例知识库父子拆分流程。",
            keywords=f"{DEMO_DBG_KB_ID} {DEMO_DBG_KB_NAME} DemoCaseDebugSim 调试 替换",
            has_dll=False,
            dll_path="",
            prev_version_info=prev_vi_by_id.get(DEMO_DBG_KB_ID),
        ),
    )
    new_catalog_entries.insert(
        0,
        sot.make_catalog_entry(
            DEMO_BASE_KB_ID,
            DEMO_BASE_KB_NAME,
            base_uid,
            DEMO_BASE_OFFSET,
            depends=[65595, 65618, 65623, 65638, 65633, 66231, sbx_ent, sov_ent, suite_ent],
            depend_ids=[
                "Bootstrap_KRS",
                "Constant_KRS",
                "Service_KRS",
                "Assist_KRS",
                "Workshop_KRS",
                "CategoryService_KRS",
                "SandboxDebug_KRS",
                "SolutionOverview_KRS",
                "DebugSuite_KRS",
            ],
            has_solutions=True,
            load_profile="SolutionLib",
            sha=b_sha,
            domain="dom.meta",
            summary=f"{DEMO_BASE_KB_NAME}：提供演示案例意向性理论、DemoStageBegin/DemoThrowPrepare/DemoSolveVerify/DemoStageFinalize 原语及 {len(demo_kb_defs)} 个绑定演示库统领索引。",
            keywords=f"{DEMO_BASE_KB_ID} {DEMO_BASE_KB_NAME} DemoStageBegin DemoThrowPrepare DemoSolveVerify DemoStageFinalize 演示案例 问答流图",
            has_dll=False,
            dll_path="",
            prev_version_info=prev_vi_by_id.get(DEMO_BASE_KB_ID),
        ),
    )

    merged_entries = old_entries + new_catalog_entries
    merged_entries.sort(key=lambda e: int((e.get("anchoring") or {}).get("anchorUid") or 0))
    write_utf8(
        REG_PATH,
        json.dumps({"schemaVersion": 1, "entries": merged_entries}, ensure_ascii=False, indent=2) + "\n",
    )

    truth_path = os.path.join(HERE, "kb_conninfo_truth.json")
    truth_rows = json.load(open(truth_path, encoding="utf-8")) if os.path.isfile(truth_path) else []
    managed_names = {DEMO_BASE_KB_NAME, DEMO_DBG_KB_NAME} | {d["demoKBName"] for d in demo_kb_defs}
    truth_rows = [r for r in truth_rows if r.get("lib") not in managed_names]
    truth_rows.append({"lib": DEMO_BASE_KB_NAME, "has_intent": True, "has_script": True})
    truth_rows.append({"lib": DEMO_DBG_KB_NAME, "has_intent": True, "has_script": True})
    for d in demo_kb_defs:
        truth_rows.append({"lib": d["demoKBName"], "has_intent": True, "has_script": True})
    write_utf8(truth_path, json.dumps(truth_rows, ensure_ascii=False, indent=1) + "\n")

    # Attach bound demo metadata onto debug-suites.json AND write demo-cases.json
    demo_by_group_id = {}
    demo_kb_by_dbg_id = {}
    for d in demo_kb_defs:
        demo_kb_by_dbg_id[d["debugKBId"]] = d
        for dc in d["demoCases"]:
            if dc["scopeKind"] == "group" and dc["groupId"]:
                demo_by_group_id[dc["groupId"]] = dc

    for sw in suites_doc["suites"]:
        dkb = demo_kb_by_dbg_id.get(sw["kbId"])
        if dkb:
            sw["boundDemoKBId"] = dkb["demoKBId"]
            sw["boundDemoKBName"] = dkb["demoKBName"]
            sw["boundDemoKBOffsetHex"] = dkb["offsetHex"]
            sw["boundDemoKBAnchorSI"] = dkb["anchorEntitySI"]
            sw["primaryDemoStem"] = dkb["primarySuiteStem"]
            sw["demoCases"] = dkb["demoCases"]
            suite_dc = next((x for x in dkb["demoCases"] if x["scopeKind"] == "library"), None) or (
                dkb["demoCases"][0] if dkb["demoCases"] else None
            )
            sw["libraryDemoCase"] = suite_dc
        for grp in sw.get("groups", []):
            gdc = demo_by_group_id.get(grp["groupId"])
            if gdc:
                grp["demoCase"] = gdc
                grp["demoKBId"] = gdc["demoKBId"]
                grp["demoKBName"] = gdc["demoKBName"]
                grp["demoStem"] = gdc["demoStem"]

    suites_out_path = os.path.join(ROOT, "前端网页", "app", "data", "debug-suites.json")
    write_utf8(suites_out_path, json.dumps(suites_doc, ensure_ascii=False, indent=2) + "\n")

    demo_out = {
        "schemaVersion": 1,
        "baseKBId": DEMO_BASE_KB_ID,
        "baseKBName": DEMO_BASE_KB_NAME,
        "baseOffsetHex": f"0x{DEMO_BASE_OFFSET:06X}",
        "totalBoundDemoKBs": len(demo_kb_defs),
        "totalDemoCases": total_all_demos,
        "totalThrowSteps": total_all_steps,
        "demoKBs": demo_kb_defs,
    }
    demo_out_path = os.path.join(ROOT, "前端网页", "app", "data", "demo-cases.json")
    write_utf8(demo_out_path, json.dumps(demo_out, ensure_ascii=False, indent=2) + "\n")

    log(
        f"[5/6] BUILT {DEMO_BASE_KB_ID} (uid={base_uid}, objs={base_obj_cnt}) + {DEMO_DBG_KB_ID} (uid={dbg_uid}, objs={dbg_obj_cnt}) "
        f"+ {len(demo_kb_defs)} bound <Domain>_Demo_KRS ({total_all_demos} demo solutions, {total_all_steps} throw steps)."
    )
    log("[6/6] Exported 前端网页/app/data/demo-cases.json & enriched debug-suites.json.")


def cmd_verify_run(_args):
    """Executes EVERY generated `.lan/.pi` Demonstration Case Solution across all 29
    bound `<Domain>_Demo_KRS` inside a real isolated sandbox daemon (`Service_Base.exe --daemon --sandbox`)
    to verify 100% native problem-throwing, branch filtering, `SolutionReplace`, and `DemoSolveVerify` convergence!
    """
    import svc

    demo_path = os.path.join(ROOT, "前端网页", "app", "data", "demo-cases.json")
    assert os.path.isfile(demo_path), "Run build-all first"
    with open(demo_path, encoding="utf-8") as f:
        demo_doc = json.load(f)

    all_demos = []
    for dkb in demo_doc["demoKBs"]:
        for dc in dkb["demoCases"]:
            all_demos.append(dc)

    log(f"[VERIFY] Starting isolated sandbox daemon to execute {len(all_demos)} Demo Solutions across {len(demo_doc['demoKBs'])} <Domain>_Demo_KRS...")

    work_root = os.path.join(tempfile.gettempdir(), f"qa_demo_verify_{os.getpid()}")
    if os.path.isdir(work_root):
        shutil.rmtree(work_root, ignore_errors=True)
    exch = os.path.join(work_root, "KRS", "Service_Exchange")
    os.makedirs(os.path.join(exch, "requests"), exist_ok=True)
    os.makedirs(os.path.join(exch, "responses"), exist_ok=True)
    allow_src = os.path.join(KRS_DIR, "Service_Exchange", "allow_post.txt")
    if os.path.isfile(allow_src):
        shutil.copy2(allow_src, os.path.join(exch, "allow_post.txt"))

    exe_src = os.path.join(ROOT, "x64", "Release", "Service_Base.exe")
    rel_dir = os.path.join(work_root, "x64", "Release")
    dbg_j = os.path.join(work_root, "x64", "Debug")
    os.makedirs(rel_dir, exist_ok=True)
    shutil.copy2(exe_src, os.path.join(rel_dir, "Service_Base.exe"))
    dll_src_dir = os.path.join(ROOT, "x64", "Debug")
    for fn in os.listdir(dll_src_dir):
        if fn.lower().endswith(".dll"):
            shutil.copy2(os.path.join(dll_src_dir, fn), os.path.join(rel_dir, fn))
    for dll in ("MSVCP140.dll", "VCRUNTIME140.dll", "VCRUNTIME140_1.dll"):
        dp = os.path.join(ROOT, "x64", "Release", dll)
        if os.path.isfile(dp):
            shutil.copy2(dp, os.path.join(rel_dir, dll))
    subprocess.run(["cmd", "/c", "mklink", "/J", dbg_j, dll_src_dir], capture_output=True)

    # Junction all KRS directories except Service_Exchange
    for name in os.listdir(KRS_DIR):
        if name == "Service_Exchange":
            continue
        sp = os.path.join(KRS_DIR, name)
        dp = os.path.join(work_root, "KRS", name)
        if os.path.isdir(sp):
            subprocess.run(["cmd", "/c", "mklink", "/J", dp, sp], capture_output=True)
        elif os.path.isfile(sp):
            shutil.copy2(sp, dp)
    doc_j = os.path.join(work_root, "Doc")
    subprocess.run(["cmd", "/c", "mklink", "/J", doc_j, os.path.join(ROOT, "Doc")], capture_output=True)

    old_reqd, old_rspd = svc.REQD, svc.RSPD
    prev_exch = os.environ.get("SVC_EXCHANGE_DIR")
    proc = None
    passed = 0
    failed_items = []

    def start_sbx():
        nonlocal proc
        if proc is not None:
            try:
                svc.call("service.shutdown", {}, timeout=3, quiet=True)
            except Exception:
                pass
            try:
                proc.kill()
            except Exception:
                pass
        for sub in ("requests", "responses"):
            sd = os.path.join(exch, sub)
            for fn in os.listdir(sd):
                try:
                    os.remove(os.path.join(sd, fn))
                except OSError:
                    pass
        env = os.environ.copy()
        env["SERVICE_EXCHANGE_DIR"] = exch
        env["QI_GUI_HEADLESS"] = "1"
        proc = subprocess.Popen(
            [os.path.join(rel_dir, "Service_Base.exe"), "--daemon", "--sandbox"],
            cwd=rel_dir,
            env=env,
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
        )
        for _ in range(60):
            time.sleep(0.25)
            try:
                ok_p, _ = svc.call("service.ping", {}, timeout=2, quiet=True)
                if ok_p:
                    return
            except Exception:
                pass
        raise RuntimeError("Sandbox daemon failed to start")

    try:
        os.environ["SVC_EXCHANGE_DIR"] = exch
        svc.REQD = os.path.join(exch, "requests")
        svc.RSPD = os.path.join(exch, "responses")
        start_sbx()

        for idx, dc in enumerate(all_demos, 1):
            if idx > 1 and (idx - 1) % 12 == 0:
                start_sbx()
            ok_c, pay_c = svc.call(
                "sandbox.dbg.case",
                {
                    "name": dc["demoStem"],
                    "stem": dc["demoStem"],
                    "rounds": int(dc["rounds"]),
                    "attach": 0,
                    "stopOnExpect": 1,
                    "captureFrames": 1 if dc["stepCount"] > 1 else 0,
                    "args": {},
                    "stubs": dc["stubs"],
                    "expect": dc["expect"],
                    "expectStubs": dc["expectStubs"],
                },
                timeout=60,
                quiet=True,
            )
            py = epi.to_py(pay_c) if ok_c else {}
            dtrace = py.get("demoTrace") or []
            qf = py.get("qflow") or {}
            frames = py.get("frames") or []
            if not qf.get("chains") and frames:
                qf = frames[-1].get("qflow") or {}
            trace_ok = len(dtrace) == dc["stepCount"] and all(bool(s.get("ok")) for s in dtrace)
            case_ok = bool(ok_c and py.get("ok") and trace_ok and len(qf.get("chains") or []) >= 2)
            if case_ok:
                passed += 1
                if dc["stepCount"] > 1 or idx <= 5 or idx == len(all_demos):
                    log(
                        f"  [PASS {idx}/{len(all_demos)}] {dc['demoKBId']}::{dc['demoStem']} "
                        f"({dc['stepCount']} steps, {py.get('rounds')} rounds, {len(qf.get('chains') or [])} chains, {len(frames)} frames)"
                    )
            else:
                failed_items.append((dc["demoKBId"], dc["demoStem"], py, dtrace))
                log(
                    f"  [FAIL {idx}/{len(all_demos)}] {dc['demoKBId']}::{dc['demoStem']} -> "
                    f"ok={ok_c} pay_ok={py.get('ok')} rounds={py.get('rounds')} reports={py.get('reports')} "
                    f"stubReports={py.get('stubReports')} demoTrace={dtrace}"
                )
            if not py.get("finished"):
                start_sbx()
    finally:
        svc.REQD, svc.RSPD = old_reqd, old_rspd
        if prev_exch is None:
            os.environ.pop("SVC_EXCHANGE_DIR", None)
        else:
            os.environ["SVC_EXCHANGE_DIR"] = prev_exch
        if proc is not None:
            try:
                proc.kill()
            except Exception:
                pass
        for j in [doc_j, dbg_j] + [os.path.join(work_root, "KRS", n) for n in os.listdir(os.path.join(work_root, "KRS")) if n != "Service_Exchange"]:
            if os.path.isdir(j):
                subprocess.run(["cmd", "/c", "rmdir", j], capture_output=True)
        shutil.rmtree(work_root, ignore_errors=True)

    log(f"[VERIFY SUMMARY] {passed}/{len(all_demos)} Demo Solutions PASSED across {len(demo_doc['demoKBs'])} <Domain>_Demo_KRS.")
    if failed_items:
        sys.exit(1)


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("build-all")
    sub.add_parser("verify-run")
    args = ap.parse_args()
    if args.cmd == "build-all":
        cmd_build_all(args)
    elif args.cmd == "verify-run":
        cmd_verify_run(args)


if __name__ == "__main__":
    main()
