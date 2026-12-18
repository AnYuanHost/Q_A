# -*- coding: utf-8 -*-
"""Build & verify `DebugSuite_KRS` (`0xA20000`) + `DebugSuite_Debug_KRS` (`0xA30000`),
organizing all 28 `<Domain>_Debug_KRS` knowledge bases into a 3-tier intentionality network:
  `DebugKB Entity` <-> `SolutionGroup Entity` <-> `DebugCase Entity`
cross-linked to `SolutionOverview_KRS`, `SandboxDebug_KRS`, and target domain KB anchors,
and exporting `前端网页/app/data/debug-suites.json` for the System Debugging Workbench.
"""
import argparse
import collections
import glob
import json
import os
import shutil
import struct
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
if HERE not in sys.path:
    sys.path.insert(0, HERE)

import epi
import kb_depend_audit as kda
import kb_github_publisher as pub
import krs_merged_edit as kme
import solution_overview_tool as sot

KRS_DIR = os.path.join(ROOT, "KRS")
SOL_DIR = os.path.join(KRS_DIR, "Data", "KRS_Solution")
REG_PATH = os.path.join(KRS_DIR, "Data", "KB_Registry", "kb_catalog.json")

SUITE_KB_ID = "DebugSuite_KRS"
SUITE_KB_NAME = "调试方案群知识库"
SUITE_OFFSET = 0xA20000
SUITE_DEFAULT_UID = 68138

SUITE_DBG_KB_ID = "DebugSuite_Debug_KRS"
SUITE_DBG_KB_NAME = "调试方案群调试知识库"
SUITE_DBG_OFFSET = 0xA30000
SUITE_DBG_DEFAULT_UID = 68139

Q_OF_TYPE = sot.Q_OF_TYPE
Q_STABLE_ID = sot.Q_STABLE_ID
Q_DISPLAY_ZH = sot.Q_DISPLAY_ZH
Q_DOC = sot.Q_DOC

SUITE_SCHEMA_SI = {
    "dbs:type:debug-kb": (
        SUITE_OFFSET + 6,
        "专属调试知识库实体类型",
        "表示一个面向特定业务知识库群提供模拟原语、子图替换方案与回归案例的专属调试知识库。",
    ),
    "dbs:type:solution-group": (
        SUITE_OFFSET + 7,
        "调试解决方案群类型",
        "表示围绕同一被测父方案（或源头触发链）组织的『父方案 + 启发性子任务 + *_DbgReplace 替换方案集 + 模拟原语』协作群。",
    ),
    "dbs:type:debug-case": (
        SUITE_OFFSET + 8,
        "父子拆分检验案例类型",
        "表示对某调试解决方案群注入具名参数、启用替换桩并校验收敛输出槽与桩命中次数的可执行检验契约。",
    ),
    "dbs:q:targets-domain-kb": (
        SUITE_OFFSET + 9,
        "被测本体知识库锚点",
        "关系质性：专属调试知识库实体 -> 所检验的本体知识库权威锚点对象超索引。",
    ),
    "dbs:q:uses-sandbox-base": (
        SUITE_OFFSET + 10,
        "依托沙盒调试基座",
        "关系质性：专属调试知识库实体 -> SandboxDebug_KRS 基座锚点超索引。",
    ),
    "dbs:q:owns-solution-group": (
        SUITE_OFFSET + 11,
        "管辖调试解决方案群",
        "关系质性：专属调试知识库实体 -> 下属调试解决方案群实体超索引。",
    ),
    "dbs:q:group-belongs-to-kb": (
        SUITE_OFFSET + 12,
        "方案群归属调试库",
        "关系质性：调试解决方案群实体 -> 所属专属调试知识库实体超索引。",
    ),
    "dbs:q:group-parent-solution": (
        SUITE_OFFSET + 13,
        "被测父方案概述实体",
        "关系质性：调试解决方案群实体 -> SolutionOverview_KRS 中被测父方案实体超索引。",
    ),
    "dbs:q:group-stub-solution": (
        SUITE_OFFSET + 14,
        "关联子图替换桩方案实体",
        "关系质性：调试解决方案群实体 -> SolutionOverview_KRS 中 *_DbgReplace 替换方案实体超索引。",
    ),
    "dbs:q:group-has-case": (
        SUITE_OFFSET + 15,
        "包含拆分检验案例",
        "关系质性：调试解决方案群实体 -> 检验案例实体超索引。",
    ),
    "dbs:q:case-verifies-group": (
        SUITE_OFFSET + 16,
        "案例检验目标方案群",
        "关系质性：检验案例实体 -> 被检验的调试解决方案群实体超索引。",
    ),
    "dbs:q:kb-id": (SUITE_OFFSET + 17, "调试知识库目录标识", "属性质性：如 Calc_Debug_KRS。"),
    "dbs:q:kb-category": (SUITE_OFFSET + 18, "调试领域分组", "属性质性：算术与形式推理 / 智能体与界面交互 / 内核基础与工作坊 / 知识库动态生命周期 / 元模型与概述自省。"),
    "dbs:q:sim-map": (SUITE_OFFSET + 19, "领域模拟原语符号", "属性质性：如 CalcDebugSim、DebugSuiteDebugSim。"),
    "dbs:q:target-kb-ids": (SUITE_OFFSET + 20, "被测本体知识库列表", "属性质性：以 | 分隔的被测本体知识库 ID 列表。"),
    "dbs:q:group-id": (SUITE_OFFSET + 21, "解决方案群标识", "属性质性：全局唯一方案群 ID（<DebugKBId>::<ParentStem>）。"),
    "dbs:q:pattern-tag": (SUITE_OFFSET + 22, "拆分验证模式类别", "属性质性：单层父子拆分 / 多分支筛选派发 / 源头自举触发 / 有界循环推进 / 跨层替换支撑。"),
    "dbs:q:parent-stem": (SUITE_OFFSET + 23, "被测父解决方案名", "属性质性：方案群核心被测父解决方案 Stem。"),
    "dbs:q:entry-stem": (SUITE_OFFSET + 24, "投递入口方案名", "属性质性：直接投递方案或源头触发方案 Stem。"),
    "dbs:q:stub-stems": (SUITE_OFFSET + 25, "群内替换桩方案集", "属性质性：以 | 分隔的 *_DbgReplace 方案名列表。"),
    "dbs:q:atomic-maps": (SUITE_OFFSET + 26, "父方案原子映射集", "属性质性：父方案后置图中直接调用的 C++ 原子映射列表。"),
    "dbs:q:case-id": (SUITE_OFFSET + 27, "检验案例标识", "属性质性：dbg_cases.all.json 中的案例唯一 ID。"),
    "dbs:q:case-args-json": (SUITE_OFFSET + 28, "具名输入参数契约", "属性质性：案例 args JSON 序列化。"),
    "dbs:q:case-stubs-json": (SUITE_OFFSET + 29, "子图替换布桩契约", "属性质性：案例 stubs JSON 序列化。"),
    "dbs:q:case-expect-json": (SUITE_OFFSET + 30, "收敛期望断言契约", "属性质性：案例 expect 与 expectStubs JSON 序列化。"),
    "dbs:q:case-rounds": (SUITE_OFFSET + 31, "最大泵进轮数上限", "属性质性：案例最大执行轮数 UInt。"),
}

DEBUG_KB_SPECS = [
    ("Calc_Debug_KRS", "计算调试知识库", "CalcDebugSim", "算术与形式推理", ["Calc_KRS", "Calc_Service_KRS"]),
    ("Math_Debug_KRS", "数学调试知识库", "MathDebugSim", "算术与形式推理", ["Math_KRS", "MathInit_KRS"]),
    ("LogicSyllogism_Debug_KRS", "三段论逻辑调试知识库", "LogicDebugSim", "算术与形式推理", ["Logic_Syllogism_KRS", "Logic_Term_KRS", "Logic_Categorical_KRS", "Logic_Deduction_KRS"]),
    ("Paradigm_Debug_KRS", "管理范式调试知识库", "ParadigmDebugSim", "算术与形式推理", ["Paradigm_Core_KRS", "Paradigm_Registry_KRS", "Paradigm_Dispatch_KRS", "Paradigm_Syllogism_KRS", "Paradigm_Conclusion_KRS", "Paradigm_SyllogismCase_KRS", "Paradigm_SyllogismView_KRS", "CaseFixture_KRS"]),
    ("SubAgent_Debug_KRS", "子智能体调试知识库", "SubAgentDebugSim", "智能体与界面交互", ["SubAgent_KRS", "ZeroPollingRun_KRS"]),
    ("ImGui_Debug_KRS", "ImGui调试知识库", "ImGuiDebugSim", "智能体与界面交互", ["ImGuiCore_KRS", "ImGuiWidget_KRS", "ImGuiTheme_KRS"]),
    ("UiFrame_Debug_KRS", "界面框架调试知识库", "UiFrameDebugSim", "智能体与界面交互", ["UiFrame_KRS", "UiRender_KRS", "ImGuiCore_KRS"]),
    ("Monitor_Debug_KRS", "监控调试知识库", "MonitorDebugSim", "智能体与界面交互", ["Monitor_KRS"]),
    ("ZeroPolling_Debug_KRS", "零轮询调试知识库", "ZeroPollingDebugSim", "智能体与界面交互", ["ZeroPollingRun_KRS", "ZeroPolling_KRS"]),
    ("Context_Debug_KRS", "语境调试知识库", "ContextDebugSim", "内核基础与工作坊", ["Context_KRS"]),
    ("Filter_Debug_KRS", "筛选调试知识库", "FilterDebugSim", "内核基础与工作坊", ["Filter_KRS"]),
    ("Assist_Debug_KRS", "辅助调试知识库", "AssistDebugSim", "内核基础与工作坊", ["Assist_KRS"]),
    ("Workshop_Debug_KRS", "工作坊调试知识库", "WorkshopDebugSim", "内核基础与工作坊", ["Workshop_KRS"]),
    ("Service_Debug_KRS", "服务调试知识库", "ServiceDebugSim", "内核基础与工作坊", ["Service_KRS"]),
    ("QuestionFlowMaintain_Debug_KRS", "流图维护调试知识库", "QfmDebugSim", "内核基础与工作坊", ["QuestionFlowMaintain_KRS"]),
    ("Constant_Debug_KRS", "常量调试知识库", "ConstantDebugSim", "内核基础与工作坊", ["Constant_KRS"]),
    ("KBEntry_Debug_KRS", "条目维护调试知识库", "KBEntryDebugSim", "知识库动态生命周期", ["KBEntry_KRS"]),
    ("KBLoadFlow_Debug_KRS", "加载流程调试知识库", "KBLoadFlowDebugSim", "知识库动态生命周期", ["KBLoadFlow_KRS"]),
    ("KBDepend_Debug_KRS", "依赖分析调试知识库", "KBDependDebugSim", "知识库动态生命周期", ["KBDepend_KRS"]),
    ("KBComm_Debug_KRS", "通信协议调试知识库", "KBCommDebugSim", "知识库动态生命周期", ["KBComm_KRS"]),
    ("KBSync_Debug_KRS", "本地化同步调试知识库", "KBSyncDebugSim", "知识库动态生命周期", ["KBSync_KRS"]),
    ("KBVersion_Debug_KRS", "版本控制调试知识库", "KBVersionDebugSim", "知识库动态生命周期", ["KBVersion_KRS"]),
    ("KBPublish_Debug_KRS", "知识库发布调试知识库", "KBPublishDebugSim", "知识库动态生命周期", ["KBPublish_KRS"]),
    ("KBUnloadFlow_Debug_KRS", "卸载流程调试知识库", "KBUnloadFlowDebugSim", "知识库动态生命周期", ["KBUnloadFlow_KRS"]),
    ("CategoryService_Debug_KRS", "范畴服务调试知识库", "CategoryDebugSim", "元模型与概述自省", ["CategoryService_KRS"]),
    ("MapOverview_Debug_KRS", "映射概述调试知识库", "MapOverviewDebugSim", "元模型与概述自省", ["MapOverview_KRS"]),
    ("SolutionOverview_Debug_KRS", "解决方案概述调试知识库", "SolutionOverviewDebugSim", "元模型与概述自省", ["SolutionOverview_KRS"]),
    ("DebugSuite_Debug_KRS", "调试方案群调试知识库", "DebugSuiteDebugSim", "元模型与概述自省", ["DebugSuite_KRS"]),
    ("DemoCase_Debug_KRS", "演示案例调试知识库", "DemoCaseDebugSim", "元模型与概述自省", ["DemoCase_KRS"]),
]


def log(msg):
    print(msg, flush=True)


def write_utf8(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)


def write_suite_and_debug_solutions():
    c_sol_dir = os.path.join(KRS_DIR, SUITE_KB_ID, "solutions")
    d_sol_dir = os.path.join(KRS_DIR, SUITE_DBG_KB_ID, "solutions")
    os.makedirs(c_sol_dir, exist_ok=True)
    os.makedirs(d_sol_dir, exist_ok=True)

    suite_sols = {
        "DebugSuiteGroupInspectSource": (
            [
                "{",
                "\tDebugSuiteGroupInspectSource",
                "\t( DummyIn )",
                "\tSuiteGroupOut",
                "\tPending",
                "}",
                "{",
                "\tCopyElement",
                "\tProbeParentStem",
                "\tCopyParentStem",
                "\tTractable",
                "\tDebugSuiteGroupInspect",
                "\t( CopyParentStem )",
                "\tSuiteGroupOut",
                "\tUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "DummyIn String DummyVal_DebugSuiteGroupInspectSource Unlimited Common",
                "ProbeParentStem String CalcIntAdd Unlimited Common",
                "CopyParentStem String Slot_CopyParentStem_DbsGrpSrc Unlimited Login",
                "SuiteGroupOut String Slot_SuiteGroupOut_DbsGrpSrc Unlimited Login",
            ],
        ),
        "DebugSuiteGroupInspect": (
            [
                "{",
                "\tDebugSuiteGroupInspect",
                "\t( QueryParentStem )",
                "\tGroupInspectRes",
                "\tPending",
                "}",
                "{",
                "\tSolutionCatalogEnum",
                "\t( RoleFilterDbs )",
                "\tRawDbgSolOrd",
                "\tTractable",
                "\tUIntFromStream",
                "\t( ZeroTxtDbs )",
                "\tIdx0Dbs",
                "\tTraUntractable",
                "\tServiceOrderItemKeep",
                "\t( RawDbgSolOrd Idx0Dbs )",
                "\tCatOkDbs",
                "\tTraUntractable",
                "\tDebugSuiteResolveGroupStep",
                "\t( QueryParentStem )",
                "\tStepCodeDbs",
                "\tUntractable",
                "\tUIntAdd",
                "\t( CatOkDbs StepCodeDbs )",
                "\tGroupInspectRes",
                "\tTraUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "QueryParentStem String Slot_QueryParentStem_DbsGrpInsp Unlimited Login",
                "RoleFilterDbs String DbgReplace Unlimited Common",
                "ZeroTxtDbs String 0 Unlimited Common",
                "RawDbgSolOrd String Slot_RawDbgSolOrd_DbsGrpInsp Unlimited Login",
                "Idx0Dbs String Slot_Idx0Dbs_DbsGrpInsp Unlimited Login",
                "CatOkDbs String Slot_CatOkDbs_DbsGrpInsp Unlimited Login",
                "StepCodeDbs String Slot_StepCodeDbs_DbsGrpInsp Unlimited Login",
                "GroupInspectRes String Slot_GroupInspectRes_DbsGrpInsp Unlimited Login",
            ],
        ),
        "DebugSuiteResolveGroupStep": (
            [
                "{",
                "\tDebugSuiteResolveGroupStep",
                "\t( TargetParentStem )",
                "\tResolveGroupCode",
                "\tPending",
                "}",
                "{",
                "\tSolutionOverviewQuery",
                "\t( TargetParentStem )",
                "\tRawParentOvOrd",
                "\tTractable",
                "\tUIntFromStream",
                "\t( ZeroTxtDbsR )",
                "\tIdx0DbsR",
                "\tTraUntractable",
                "\tServiceOrderItemKeep",
                "\t( RawParentOvOrd Idx0DbsR )",
                "\tResolveGroupCode",
                "\tTraUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "TargetParentStem String Slot_TargetParentStem_DbsResStep Unlimited Login",
                "ZeroTxtDbsR String 0 Unlimited Common",
                "RawParentOvOrd String Slot_RawParentOvOrd_DbsResStep Unlimited Login",
                "Idx0DbsR String Slot_Idx0DbsR_DbsResStep Unlimited Login",
                "ResolveGroupCode String Slot_ResolveGroupCode_DbsResStep Unlimited Login",
            ],
        ),
        "DebugSuiteCaseVerifySource": (
            [
                "{",
                "\tDebugSuiteCaseVerifySource",
                "\t( DummyIn )",
                "\tSuiteVerifyOut",
                "\tPending",
                "}",
                "{",
                "\tCopyElement",
                "\tVerifyScopeDbs",
                "\tCopyScopeDbsSrc",
                "\tTractable",
                "\tDebugSuiteCaseVerify",
                "\t( CopyScopeDbsSrc )",
                "\tSuiteVerifyOut",
                "\tUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "DummyIn String DummyVal_DebugSuiteCaseVerifySource Unlimited Common",
                "VerifyScopeDbs String all Unlimited Common",
                "CopyScopeDbsSrc String Slot_CopyScopeDbsSrc_DbsVerSrc Unlimited Login",
                "SuiteVerifyOut String Slot_SuiteVerifyOut_DbsVerSrc Unlimited Login",
            ],
        ),
        "DebugSuiteCaseVerify": (
            [
                "{",
                "\tDebugSuiteCaseVerify",
                "\t( ScopeInDbs )",
                "\tVerifyResDbs",
                "\tPending",
                "}",
                "{",
                "\tCopyElement",
                "\t( ScopeInDbs )",
                "\tScopeCopyDbs",
                "\tTractable",
                "\tDebugSuiteAuditStep",
                "\t( ScopeCopyDbs )",
                "\tVerifyResDbs",
                "\tUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "ScopeInDbs String Slot_ScopeInDbs_DbsCaseVer Unlimited Login",
                "ScopeCopyDbs String Slot_ScopeCopyDbs_DbsCaseVer Unlimited Login",
                "VerifyResDbs String Slot_VerifyResDbs_DbsCaseVer Unlimited Login",
            ],
        ),
        "DebugSuiteAuditStep": (
            [
                "{",
                "\tDebugSuiteAuditStep",
                "\t( ScopeCopyDbs )",
                "\tSuiteAuditOkOut",
                "\tPending",
                "}",
                "{",
                "\tSolutionOverviewAudit",
                "\t( ScopeCopyDbs )",
                "\tRawSuiteAuditOrd",
                "\tTractable",
                "\tUIntFromStream",
                "\t( ZeroTxtDbsA )",
                "\tIdx0DbsA",
                "\tTraUntractable",
                "\tServiceOrderItemKeep",
                "\t( RawSuiteAuditOrd Idx0DbsA )",
                "\tSuiteAuditOkOut",
                "\tTraUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "ScopeCopyDbs String Slot_ScopeCopyDbs_DbsAudStep Unlimited Login",
                "ZeroTxtDbsA String 0 Unlimited Common",
                "RawSuiteAuditOrd String Slot_RawSuiteAuditOrd_DbsAudStep Unlimited Login",
                "Idx0DbsA String Slot_Idx0DbsA_DbsAudStep Unlimited Login",
                "SuiteAuditOkOut String Slot_SuiteAuditOkOut_DbsAudStep Unlimited Login",
            ],
        ),
    }

    for stem, (lan_l, pi_l) in suite_sols.items():
        for target_d in (c_sol_dir, SOL_DIR):
            write_utf8(os.path.join(target_d, stem + ".lan"), "\n".join(lan_l) + "\n")
            write_utf8(os.path.join(target_d, stem + ".pi"), "\n".join(pi_l) + "\n")

    dbg_sols = {
        "DebugSuiteResolveGroupStep_DbgReplace": (
            [
                "{",
                "\tDebugSuiteResolveGroupStep",
                "\t( TargetParentStem )",
                "\tResolveGroupCode",
                "\tPending",
                "}",
                "{",
                "\tDebugSuiteDebugSim",
                "\t( SimKeyDbs SimDefaultOutDbs )",
                "\tResolveGroupCode",
                "\tTractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "Engine SuperIndex 2 Unlimited Common",
                "TargetParentStem String Slot_TargetParentStem_DbsRes_DbgReplace Unlimited Login",
                "ResolveGroupCode String Slot_ResolveGroupCode_DbsRes_DbgReplace Unlimited Login",
                "SimKeyDbs String DebugSuiteResolveGroupStep Unlimited Common",
                "SimDefaultOutDbs UInt 15 Unlimited Common",
            ],
        ),
        "DebugSuiteAuditStep_DbgReplace": (
            [
                "{",
                "\tDebugSuiteAuditStep",
                "\t( ScopeCopyDbs )",
                "\tSuiteAuditOkOut",
                "\tPending",
                "}",
                "{",
                "\tDebugSuiteDebugSim",
                "\t( SimKeyDbsA SimDefaultOutDbsA )",
                "\tSuiteAuditOkOut",
                "\tTractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "Engine SuperIndex 2 Unlimited Common",
                "ScopeCopyDbs String Slot_ScopeCopyDbs_DbsAud_DbgReplace Unlimited Login",
                "SuiteAuditOkOut String Slot_SuiteAuditOkOut_DbsAud_DbgReplace Unlimited Login",
                "SimKeyDbsA String DebugSuiteAuditStep Unlimited Common",
                "SimDefaultOutDbsA UInt 25 Unlimited Common",
            ],
        ),
    }

    for stem, (lan_l, pi_l) in dbg_sols.items():
        write_utf8(os.path.join(d_sol_dir, stem + ".lan"), "\n".join(lan_l) + "\n")
        write_utf8(os.path.join(d_sol_dir, stem + ".pi"), "\n".join(pi_l) + "\n")

    return list(suite_sols.keys()), list(dbg_sols.keys())


def update_dbg_cases_all_json():
    new_cases = [
        {
            "id": "dbgsuite_group_inspect_split",
            "owner": SUITE_DBG_KB_ID,
            "targetKb": SUITE_KB_ID,
            "name": "DebugSuiteGroupInspectSource",
            "stem": "DebugSuiteGroupInspectSource",
            "rounds": 160,
            "args": {},
            "stubs": {
                "DebugSuiteResolveGroupStep": {
                    "stem": "DebugSuiteResolveGroupStep_DbgReplace",
                    "out": 15,
                }
            },
            "expect": {"SuiteGroupOut": 16},
            "expectStubs": ["DebugSuiteResolveGroupStep"],
            "note": "检验调试方案群知识库 DebugSuiteGroupInspect 枚举全部 DbgReplace 替换桩名录后拆分为 DebugSuiteResolveGroupStep 父方案契约联查子任务并汇聚（1+15=16）。",
        },
        {
            "id": "dbgsuite_case_verify_split",
            "owner": SUITE_DBG_KB_ID,
            "targetKb": SUITE_KB_ID,
            "name": "DebugSuiteCaseVerifySource",
            "stem": "DebugSuiteCaseVerifySource",
            "rounds": 160,
            "args": {},
            "stubs": {
                "DebugSuiteAuditStep": {
                    "stem": "DebugSuiteAuditStep_DbgReplace",
                    "out": 25,
                }
            },
            "expect": {"SuiteVerifyOut": 25},
            "expectStubs": ["DebugSuiteAuditStep"],
            "note": "检验调试方案群知识库 DebugSuiteCaseVerify 拆分为 DebugSuiteAuditStep 解决方案群与手册完备性审计子任务并收敛。",
        },
    ]
    for cases_path in [
        os.path.join(HERE, "dbg_cases.all.json"),
        os.path.join(ROOT, "前端网页", "app", "server", "data", "dbg_cases.all.json"),
    ]:
        if not os.path.isfile(cases_path):
            continue
        doc = json.load(open(cases_path, encoding="utf-8"))
        cases = [
            c
            for c in doc.get("cases", [])
            if c.get("debugKB") != SUITE_DBG_KB_ID and c.get("owner") != SUITE_DBG_KB_ID
        ]
        cases.extend(new_cases)
        doc["cases"] = cases
        doc["count"] = len(cases)
        write_utf8(cases_path, json.dumps(doc, ensure_ascii=False, indent=2) + "\n")


def archive_solutions_in_isolated_daemon(suite_sol_stems, dbg_sol_stems):
    import svc

    work_root = os.path.join(tempfile.gettempdir(), f"qa_dbg_suite_arch_{os.getpid()}")
    if os.path.isdir(work_root):
        shutil.rmtree(work_root, ignore_errors=True)
    proc, logf, exch, doc_md_junc = sot.spawn_isolated_daemon(work_root, include_solution_overview=True)
    old_reqd, old_rspd = svc.REQD, svc.RSPD
    prev_exch = os.environ.get("SVC_EXCHANGE_DIR")
    suite_scatter = {}
    dbg_scatter = {}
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
        assert ready, "Isolated daemon failed to start for DebugSuite archiving"

        archived_dirs = {}
        for kb_id, kb_nm, kb_off, stems in [
            (SUITE_KB_ID, SUITE_KB_NAME, SUITE_OFFSET, suite_sol_stems),
            (SUITE_DBG_KB_ID, SUITE_DBG_KB_NAME, SUITE_DBG_OFFSET, dbg_sol_stems),
        ]:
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

            sol_src_d = os.path.join(KRS_DIR, kb_id, "solutions")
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
                assert ok_ar, f"ws.sol.archive {kb_id}/{st} failed: {pay_ar}"
            archived_dirs[kb_id] = b_kb_dir

        for kb_id, target_dict in [(SUITE_KB_ID, suite_scatter), (SUITE_DBG_KB_ID, dbg_scatter)]:
            bdir = archived_dirs[kb_id]
            for fn in os.listdir(bdir):
                if fn.endswith(".txt") and fn[:-4].isdigit():
                    si_v = int(fn[:-4])
                    if (si_v & 0xFFFF) >= 40:
                        target_dict[si_v] = open(os.path.join(bdir, fn), "rb").read()
    finally:
        try:
            svc.call("service.shutdown", {}, timeout=3, quiet=True)
        except Exception:
            pass
        time.sleep(0.25)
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
        svc.REQD, svc.RSPD = old_reqd, old_rspd
        try:
            if os.path.lexists(doc_md_junc):
                os.rmdir(doc_md_junc)
        except Exception:
            pass
        shutil.rmtree(work_root, ignore_errors=True)
    return suite_scatter, dbg_scatter


def load_all_solution_files():
    """Index all .lan/.pi scripts across KRS_Solution, cases, ImGui examples, and KRS/*_KRS/solutions."""
    sol_by_low = {}

    def scan_dir(dpath, owner_kb):
        if not os.path.isdir(dpath):
            return
        for lp in sorted(glob.glob(os.path.join(dpath, "*.lan"))):
            stem = os.path.basename(lp)[:-4]
            if stem == "_debug_draft":
                continue
            low = stem.lower()
            if low in sol_by_low:
                continue
            pp = lp[:-4] + ".pi"
            sol_by_low[low] = {
                "stem": stem,
                "lanPath": lp,
                "piPath": pp if os.path.isfile(pp) else "",
                "ownerHint": owner_kb,
            }

    for fn in sorted(os.listdir(KRS_DIR)):
        sol_d = os.path.join(KRS_DIR, fn, "solutions")
        if os.path.isdir(sol_d):
            scan_dir(sol_d, fn)
    scan_dir(SOL_DIR, "KRS_Solution")
    scan_dir(os.path.join(SOL_DIR, "cases"), "KRS_Solution")
    scan_dir(os.path.join(KRS_DIR, "ImGui_KRS", "examples"), "ImGui_KRS")
    return sol_by_low


def infer_group_pattern(entry_stem, parent_stem, cases, sol_ov_rec):
    if entry_stem != parent_stem:
        return "源头自举触发"
    if any(not (c.get("expect") or {}) and (c.get("expectStubs") or []) for c in cases):
        return "有界循环推进"
    if len(cases) >= 2 and len({json.dumps(c.get("stubs") or {}, sort_keys=True) for c in cases}) >= 2:
        return "多分支筛选派发"
    role = (sol_ov_rec or {}).get("solutionRole", "")
    if role == "BranchFilter":
        return "多分支筛选派发"
    return "单层父子拆分"


def synthesize_debug_suites(sol_ov_by_low, kb_anchors, cat_by_id):
    sol_files = load_all_solution_files()
    cases_doc = json.load(open(os.path.join(HERE, "dbg_cases.all.json"), encoding="utf-8"))
    all_cases = cases_doc.get("cases", [])

    # Build global taskKey -> stub metadata map
    stubs_by_task = {}
    stubs_by_kb = collections.defaultdict(list)
    aux_sols_by_kb = collections.defaultdict(list)

    for kb_id, kb_name, sim_map, category, _ in DEBUG_KB_SPECS:
        sol_d = os.path.join(KRS_DIR, kb_id, "solutions")
        if not os.path.isdir(sol_d):
            continue
        for lp in sorted(glob.glob(os.path.join(sol_d, "*.lan"))):
            stem = os.path.basename(lp)[:-4]
            if stem.endswith("_DbgReplace"):
                tkey = stem[:-11]
                st_info = {
                    "taskKey": tkey,
                    "stubStem": stem,
                    "debugKBId": kb_id,
                    "debugKBName": kb_name,
                    "simMap": sim_map,
                    "solutionSI": int((sol_ov_by_low.get(stem.lower()) or {}).get("solutionEntitySI") or 0),
                }
                stubs_by_task[tkey] = st_info
                stubs_by_kb[kb_id].append(st_info)
            else:
                aux_sols_by_kb[kb_id].append(stem)

    def split_pipe_list(val):
        if isinstance(val, list):
            return [str(x).strip() for x in val if str(x).strip()]
        if isinstance(val, str):
            return [x.strip() for x in val.split("|") if x.strip()]
        return []

    def resolve_case_group_parent(c):
        raw_name = c.get("name") or ""
        raw_stem = c.get("stem") or raw_name
        # Multi-branch dispatch group: e.g. name="RealCalc", stem="RealCalcToIntAdd/Sub/Mul/Div/Mod"
        if raw_name and raw_stem and raw_name != raw_stem:
            hit_nm = sol_files.get(raw_name.lower())
            return (hit_nm["stem"] if hit_nm else raw_name), raw_stem, False, True

        rec = sol_files.get(raw_stem.lower())
        if not rec:
            return raw_stem, raw_stem, False, False
        parsed = sot.parse_lan_file(rec["lanPath"])
        graphs = parsed.get("graphs") or []
        g0_nodes = [n for ly in (graphs[0]["layers"] if len(graphs) > 0 else []) for n in ly["nodes"]]
        g1_nodes = [n for ly in (graphs[1]["layers"] if len(graphs) > 1 else []) for n in ly["nodes"]]
        # Pure empty-Graph1 source
        if len(g0_nodes) == 0 and len(g1_nodes) == 1 and g1_nodes[0]["state"] in ("Pending", "Untractable"):
            tgt = g1_nodes[0]["op"]
            hit = sol_files.get(tgt.lower())
            return (hit["stem"] if hit else tgt), rec["stem"], True, False
        # `*Source` wrapper (Graph1 has `<Parent>Source(DummyIn)`, Graph2 copies constants & throws `<Parent>` Untractable)
        if rec["stem"].endswith("Source") and g1_nodes and g1_nodes[-1]["state"] in ("Untractable", "Pending"):
            tgt = g1_nodes[-1]["op"]
            if tgt != rec["stem"]:
                hit = sol_files.get(tgt.lower())
                return (hit["stem"] if hit else tgt), rec["stem"], True, False
        return rec["stem"], rec["stem"], False, False

    suites = []
    for kb_id, kb_name, sim_map, category, target_kbs in DEBUG_KB_SPECS:
        kb_cases = [c for c in all_cases if (c.get("owner") or c.get("debugKB")) == kb_id]
        grouped_cases = collections.OrderedDict()
        entry_by_parent = {}
        branches_by_parent = collections.defaultdict(list)
        has_src_by_parent = {}
        for c in kb_cases:
            parent_st, entry_st, is_src, is_branch = resolve_case_group_parent(c)
            grouped_cases.setdefault(parent_st, []).append(c)
            if is_src:
                has_src_by_parent[parent_st] = True
                entry_by_parent[parent_st] = entry_st
            elif parent_st not in entry_by_parent:
                entry_by_parent[parent_st] = entry_st
            if is_branch and entry_st not in branches_by_parent[parent_st]:
                branches_by_parent[parent_st].append(entry_st)

        used_stub_stems = set()
        groups = []

        for parent_st, g_cases in grouped_cases.items():
            entry_st = entry_by_parent.get(parent_st, parent_st)
            branch_stems = branches_by_parent.get(parent_st, [])
            ov = sol_ov_by_low.get(parent_st.lower()) or sol_ov_by_low.get(entry_st.lower()) or {}
            if not ov and branch_stems:
                ov = sol_ov_by_low.get(branch_stems[0].lower()) or {}
            p_file = sol_files.get(parent_st.lower())
            atomic_maps = split_pipe_list(ov.get("atomicMaps"))
            sub_sols = split_pipe_list(ov.get("subSolutions"))
            if branch_stems and not atomic_maps:
                seen_am = []
                for bst in branch_stems:
                    for m in split_pipe_list((sol_ov_by_low.get(bst.lower()) or {}).get("atomicMaps")):
                        if m not in seen_am:
                            seen_am.append(m)
                atomic_maps = seen_am

            # Inspect Graph-2 heuristic nodes + case stubs
            heur_order = []
            heur_map = {}
            if p_file:
                parsed = sot.parse_lan_file(p_file["lanPath"])
                graphs = parsed.get("graphs") or []
                g1_nodes = [n for ly in (graphs[1]["layers"] if len(graphs) > 1 else []) for n in ly["nodes"]]
                for n in g1_nodes:
                    if n["state"] in ("Untractable", "Pending") and n["op"] not in heur_map:
                        tkey = n["op"]
                        st_hit = stubs_by_task.get(tkey)
                        real_hit = sol_ov_by_low.get(tkey.lower())
                        heur_map[tkey] = {
                            "taskKey": tkey,
                            "state": n["state"],
                            "domain": n["dom_tokens"],
                            "range": n["rng_tokens"],
                            "stubStem": st_hit["stubStem"] if st_hit else (tkey + "_DbgReplace"),
                            "hasStub": bool(st_hit),
                            "stubDebugKBId": st_hit["debugKBId"] if st_hit else "",
                            "simMap": st_hit["simMap"] if st_hit else "",
                            "stubSolutionSI": st_hit["solutionSI"] if st_hit else 0,
                            "hasRealSolution": bool(real_hit or sol_files.get(tkey.lower())),
                            "realOwnerKBId": (real_hit or {}).get("ownerKBId", ""),
                            "isCrossLayer": False,
                        }
                        heur_order.append(tkey)
                        if st_hit and st_hit["debugKBId"] == kb_id:
                            used_stub_stems.add(st_hit["stubStem"])

            for c in g_cases:
                for tkey, spec in (c.get("stubs") or {}).items():
                    st_stem = spec.get("stem") if isinstance(spec, dict) else str(spec or "")
                    if not st_stem:
                        st_stem = tkey + "_DbgReplace"
                    st_hit = stubs_by_task.get(tkey)
                    if st_hit and st_hit["debugKBId"] == kb_id:
                        used_stub_stems.add(st_hit["stubStem"])
                    used_stub_stems.add(st_stem)
                    if tkey not in heur_map:
                        real_hit = sol_ov_by_low.get(tkey.lower())
                        heur_map[tkey] = {
                            "taskKey": tkey,
                            "state": "Untractable",
                            "domain": [],
                            "range": [],
                            "stubStem": st_stem,
                            "hasStub": True,
                            "stubDebugKBId": st_hit["debugKBId"] if st_hit else kb_id,
                            "simMap": st_hit["simMap"] if st_hit else sim_map,
                            "stubSolutionSI": int((sol_ov_by_low.get(st_stem.lower()) or {}).get("solutionEntitySI") or 0),
                            "hasRealSolution": bool(real_hit or sol_files.get(tkey.lower())),
                            "realOwnerKBId": (real_hit or {}).get("ownerKBId", ""),
                            "isCrossLayer": True,
                        }
                        heur_order.append(tkey)

            heuristic_slots = [heur_map[k] for k in heur_order]
            pattern_tag = (
                "多分支筛选派发"
                if branch_stems
                else infer_group_pattern(entry_st if has_src_by_parent.get(parent_st) else parent_st, parent_st, g_cases, ov)
            )
            overview_target_stem = branch_stems[0] if (branch_stems and not sol_ov_by_low.get(parent_st.lower())) else parent_st

            case_items = []
            for c in g_cases:
                args_d = c.get("args") or {}
                exp_d = c.get("expect") or {}
                stubs_d = c.get("stubs") or {}
                exp_stubs = c.get("expectStubs") or list(stubs_d.keys())
                args_txt = ", ".join(f"{k}={v}" for k, v in args_d.items()) if args_d else "默认源头常量"
                exp_txt = ", ".join(f"{k}={v}" for k, v in exp_d.items()) if exp_d else (
                    "桩命中: " + ", ".join(str(x) for x in exp_stubs)
                )
                case_items.append(
                    {
                        "id": c["id"],
                        "owner": kb_id,
                        "name": c.get("name") or entry_st,
                        "stem": c.get("stem") or entry_st,
                        "parentStem": parent_st,
                        "rounds": int(c.get("rounds") or 36),
                        "args": args_d,
                        "stubs": stubs_d,
                        "expect": exp_d,
                        "expectStubs": exp_stubs,
                        "argsSummary": args_txt,
                        "expectSummary": exp_txt,
                        "note": c.get("note") or f"验证父方案 {parent_st} 在输入 ({args_txt}) 下经子图替换收敛至 ({exp_txt})。",
                    }
                )

            groups.append(
                {
                    "groupId": f"{kb_id}::{parent_st}",
                    "debugKBId": kb_id,
                    "debugKBName": kb_name,
                    "title": (
                        f"{parent_st} 多分支解决方案群（{len(branch_stems)} 分支）"
                        if branch_stems
                        else f"{parent_st} 解决方案群"
                    ),
                    "patternTag": pattern_tag,
                    "entryStem": entry_st if has_src_by_parent.get(parent_st) else parent_st,
                    "parentStem": parent_st,
                    "overviewStem": overview_target_stem,
                    "branchStems": branch_stems,
                    "ownerKBId": ov.get("ownerKBId") or (target_kbs[0] if target_kbs else kb_id),
                    "ownerKBName": ov.get("ownerKBName") or "",
                    "parentSolutionSI": int(ov.get("solutionEntitySI") or 0),
                    "parentOverviewSI": int(ov.get("overviewEntitySI") or 0),
                    "preSignature": ov.get("preSignature") or f"{parent_st}(...)",
                    "inputElements": ov.get("inputElements") or "",
                    "outputElements": ov.get("outputElements") or "",
                    "taskSummary": ov.get("taskSummary") or f"检验 {parent_st} 父任务拆分为子任务与模拟桩收敛的正确性。",
                    "decompositionFlow": ov.get("decompositionFlow") or "",
                    "atomicMaps": atomic_maps,
                    "subSolutions": sub_sols,
                    "heuristicSlots": heuristic_slots,
                    "stubStems": [h["stubStem"] for h in heuristic_slots if h.get("stubStem")],
                    "cases": case_items,
                }
            )

        # Any extra `*_DbgReplace` stubs in this KB not directly referenced by this KB's own cases
        # (used as cross-KB / interactive subgraph replacement support stubs)
        extra_stubs = [s for s in stubs_by_kb[kb_id] if s["stubStem"] not in used_stub_stems]
        if extra_stubs:
            groups.append(
                {
                    "groupId": f"{kb_id}::__SupportStubs__",
                    "debugKBId": kb_id,
                    "debugKBName": kb_name,
                    "title": f"{kb_name} · 跨层与交互式替换桩群（{len(extra_stubs)} 项）",
                    "patternTag": "跨层替换支撑",
                    "entryStem": extra_stubs[0]["taskKey"],
                    "parentStem": extra_stubs[0]["taskKey"],
                    "ownerKBId": target_kbs[0] if target_kbs else kb_id,
                    "ownerKBName": "",
                    "parentSolutionSI": 0,
                    "parentOverviewSI": 0,
                    "preSignature": f"支撑 {len(extra_stubs)} 个启发性子任务的交互式子图替换模拟",
                    "inputElements": "随父方案调用位点动态绑定",
                    "outputElements": f"由模拟原语 `{sim_map}` 写回默认或自定义 UInt/Bool 结果并记录 simTrace",
                    "taskSummary": f"提供 {', '.join(s['stubStem'] for s in extra_stubs[:6])}{' 等' if len(extra_stubs) > 6 else ''} 子图替换方案，供任意上层方案在单步或快跑调试中按需勾选隔离。",
                    "decompositionFlow": "任意上层方案抛出对应 Untractable 子问题时，经 SandboxDbgStubRouteTable 路由至 *_DbgReplace 并执行模拟原语。",
                    "atomicMaps": [sim_map],
                    "subSolutions": [s["taskKey"] for s in extra_stubs],
                    "heuristicSlots": [
                        {
                            "taskKey": s["taskKey"],
                            "state": "Untractable",
                            "domain": [],
                            "range": [],
                            "stubStem": s["stubStem"],
                            "hasStub": True,
                            "stubDebugKBId": kb_id,
                            "simMap": sim_map,
                            "stubSolutionSI": s["solutionSI"],
                            "hasRealSolution": bool(sol_ov_by_low.get(s["taskKey"].lower()) or sol_files.get(s["taskKey"].lower())),
                            "realOwnerKBId": (sol_ov_by_low.get(s["taskKey"].lower()) or {}).get("ownerKBId", ""),
                            "isCrossLayer": True,
                        }
                        for s in extra_stubs
                    ],
                    "stubStems": [s["stubStem"] for s in extra_stubs],
                    "cases": [],
                }
            )

        target_kb_meta = []
        for tk in target_kbs:
            ent_u, anc_si = kb_anchors.get(tk, (0, 0))
            tk_nm = (cat_by_id.get(tk) or {}).get("name") or tk
            target_kb_meta.append({"kbId": tk, "name": tk_nm, "entryUid": ent_u, "anchorSI": anc_si})

        suites.append(
            {
                "kbId": kb_id,
                "name": kb_name,
                "category": category,
                "simMap": sim_map,
                "targetKBs": target_kb_meta,
                "stubCount": len(stubs_by_kb[kb_id]),
                "auxSolutions": aux_sols_by_kb[kb_id],
                "groupCount": len(groups),
                "caseCount": len(kb_cases),
                "groups": groups,
            }
        )

    return suites


def build_intentionality_objects(suites, kb_anchors):
    q_show = SUITE_OFFSET + 4
    t_kb = SUITE_SCHEMA_SI["dbs:type:debug-kb"][0]
    t_grp = SUITE_SCHEMA_SI["dbs:type:solution-group"][0]
    t_case = SUITE_SCHEMA_SI["dbs:type:debug-case"][0]

    q_tgt_kb = SUITE_SCHEMA_SI["dbs:q:targets-domain-kb"][0]
    q_sbx = SUITE_SCHEMA_SI["dbs:q:uses-sandbox-base"][0]
    q_owns_grp = SUITE_SCHEMA_SI["dbs:q:owns-solution-group"][0]
    q_grp_kb = SUITE_SCHEMA_SI["dbs:q:group-belongs-to-kb"][0]
    q_grp_parent = SUITE_SCHEMA_SI["dbs:q:group-parent-solution"][0]
    q_grp_stub = SUITE_SCHEMA_SI["dbs:q:group-stub-solution"][0]
    q_grp_case = SUITE_SCHEMA_SI["dbs:q:group-has-case"][0]
    q_case_grp = SUITE_SCHEMA_SI["dbs:q:case-verifies-group"][0]

    q_kbid = SUITE_SCHEMA_SI["dbs:q:kb-id"][0]
    q_kbcat = SUITE_SCHEMA_SI["dbs:q:kb-category"][0]
    q_sim = SUITE_SCHEMA_SI["dbs:q:sim-map"][0]
    q_tkbids = SUITE_SCHEMA_SI["dbs:q:target-kb-ids"][0]
    q_gid = SUITE_SCHEMA_SI["dbs:q:group-id"][0]
    q_ptag = SUITE_SCHEMA_SI["dbs:q:pattern-tag"][0]
    q_pstem = SUITE_SCHEMA_SI["dbs:q:parent-stem"][0]
    q_estem = SUITE_SCHEMA_SI["dbs:q:entry-stem"][0]
    q_sstems = SUITE_SCHEMA_SI["dbs:q:stub-stems"][0]
    q_amaps = SUITE_SCHEMA_SI["dbs:q:atomic-maps"][0]
    q_cid = SUITE_SCHEMA_SI["dbs:q:case-id"][0]
    q_cargs = SUITE_SCHEMA_SI["dbs:q:case-args-json"][0]
    q_cstubs = SUITE_SCHEMA_SI["dbs:q:case-stubs-json"][0]
    q_cexp = SUITE_SCHEMA_SI["dbs:q:case-expect-json"][0]
    q_crnds = SUITE_SCHEMA_SI["dbs:q:case-rounds"][0]

    sbx_ent, sbx_anc = kb_anchors.get("SandboxDebug_KRS", (66206, 0x550006))
    sov_ent, _ = kb_anchors.get("SolutionOverview_KRS", (68132, 0x7B0006))

    objs = []
    intent_refs = collections.Counter()
    cur = SUITE_OFFSET + 0x300

    for sw in suites:
        kb_si = cur
        cur += 1
        sw["debugKBEntitySI"] = kb_si

        group_sis = []
        case_objs_pending = []
        grp_objs_pending = []

        for grp in sw["groups"]:
            grp_si = cur
            cur += 1
            grp["groupEntitySI"] = grp_si
            group_sis.append(grp_si)

            case_sis = []
            for cs in grp["cases"]:
                cs_si = cur
                cur += 1
                cs["caseEntitySI"] = cs_si
                case_sis.append(cs_si)
                cs_slots = {
                    q_show: sot.str_z(f"检验案例·{cs['id']}"),
                    Q_OF_TYPE: sot.si_bytes(t_case),
                    Q_STABLE_ID: sot.str_z(f"dbs:case:{cs['id']}"),
                    Q_DISPLAY_ZH: sot.str_z(f"{cs['id']}（{grp['parentStem']}）"),
                    Q_DOC: sot.str_z(cs["note"]),
                    q_case_grp: sot.si_bytes(grp_si),
                    q_cid: sot.str_z(cs["id"]),
                    q_cargs: sot.str_z(json.dumps(cs["args"], ensure_ascii=False)),
                    q_cstubs: sot.str_z(json.dumps(cs["stubs"], ensure_ascii=False)),
                    q_cexp: sot.str_z(
                        json.dumps({"expect": cs["expect"], "expectStubs": cs["expectStubs"]}, ensure_ascii=False)
                    ),
                    q_crnds: struct.pack("<I", int(cs["rounds"])),
                }
                case_objs_pending.append((cs_si, cs_slots))

            grp_slots = {
                q_show: sot.str_z(f"方案群·{sw['kbId']}::{grp['parentStem']}"),
                Q_OF_TYPE: sot.si_bytes(t_grp),
                Q_STABLE_ID: sot.str_z(f"dbs:grp:{grp['groupId']}"),
                Q_DISPLAY_ZH: sot.str_z(f"{sw['name']}·{grp['title']}"),
                Q_DOC: sot.str_z(grp["taskSummary"]),
                q_grp_kb: sot.si_bytes(kb_si),
                q_gid: sot.str_z(grp["groupId"]),
                q_ptag: sot.str_z(grp["patternTag"]),
                q_pstem: sot.str_z(grp["parentStem"]),
                q_estem: sot.str_z(grp["entryStem"]),
                q_sstems: sot.str_z("|".join(grp["stubStems"])),
                q_amaps: sot.str_z("|".join(grp["atomicMaps"])),
            }
            if grp["parentSolutionSI"] > 0:
                grp_slots[q_grp_parent] = sot.si_bytes(grp["parentSolutionSI"])
                if sov_ent:
                    intent_refs[sov_ent] += 1
            first_stub_si = next((h["stubSolutionSI"] for h in grp["heuristicSlots"] if h.get("stubSolutionSI")), 0)
            if first_stub_si > 0:
                grp_slots[q_grp_stub] = sot.si_bytes(first_stub_si)
                if sov_ent:
                    intent_refs[sov_ent] += 1
            if case_sis:
                grp_slots[q_grp_case] = sot.si_bytes(case_sis[0])
            grp_objs_pending.append((grp_si, grp_slots))

        kb_slots = {
            q_show: sot.str_z(f"调试库·{sw['name']}"),
            Q_OF_TYPE: sot.si_bytes(t_kb),
            Q_STABLE_ID: sot.str_z(f"dbs:kb:{sw['kbId']}"),
            Q_DISPLAY_ZH: sot.str_z(f"{sw['name']}（{sw['kbId']}）"),
            Q_DOC: sot.str_z(
                f"{sw['name']}（领域：{sw['category']}，模拟原语：{sw['simMap']}）："
                f"管辖 {sw['groupCount']} 个调试解决方案群、{sw['stubCount']} 个子图替换桩与 {sw['caseCount']} 条检验案例。"
            ),
            q_kbid: sot.str_z(sw["kbId"]),
            q_kbcat: sot.str_z(sw["category"]),
            q_sim: sot.str_z(sw["simMap"]),
            q_tkbids: sot.str_z("|".join(t["kbId"] for t in sw["targetKBs"])),
        }
        if sbx_anc:
            kb_slots[q_sbx] = sot.si_bytes(sbx_anc)
            if sbx_ent:
                intent_refs[sbx_ent] += 1
        if sw["targetKBs"] and sw["targetKBs"][0]["anchorSI"] > 0:
            tk0 = sw["targetKBs"][0]
            kb_slots[q_tgt_kb] = sot.si_bytes(tk0["anchorSI"])
            if tk0["entryUid"] > 0 and tk0["kbId"] != SUITE_KB_ID:
                intent_refs[tk0["entryUid"]] += 1
        if group_sis:
            kb_slots[q_owns_grp] = sot.si_bytes(group_sis[0])

        objs.append((kb_si, kb_slots))
        objs.extend(grp_objs_pending)
        objs.extend(case_objs_pending)

    return objs, cur, intent_refs


def write_suite_manual(kb_dir, suites, owned_sols):
    total_groups = sum(s["groupCount"] for s in suites)
    total_cases = sum(s["caseCount"] for s in suites)
    total_stubs = sum(s["stubCount"] for s in suites)
    lines = [
        f"# {SUITE_KB_NAME}（`{SUITE_KB_ID}`）意向性对象手册",
        "",
        f"- **私域超索引基址**：`0x{SUITE_OFFSET:06X}`（`{SUITE_OFFSET}`）",
        f"- **纳管专属调试知识库**：**{len(suites)}** 个（覆盖 **{total_groups}** 个调试解决方案群、**{total_stubs}** 个 `*_DbgReplace` 替换方案、**{total_cases}** 条父子拆分检验案例）",
        f"- **归档自举解决方案**：{', '.join(f'`{s}`' for s in owned_sols)}",
        "",
        "## 1. 意向性网络结构（「专属调试知识库 ↔ 调试解决方案群 ↔ 拆分检验案例」）",
        "",
        "1. **专属调试知识库实体（`dbs:kb:<DebugKBId>`）**：记录领域分类、模拟原语 `*DebugSim`、被测本体知识库跨库锚点（`dbs:q:targets-domain-kb`）、沙盒调试基座锚点（`dbs:q:uses-sandbox-base`）及下属解决方案群超索引。",
        "2. **调试解决方案群实体（`dbs:grp:<DebugKBId>::<ParentStem>`）**：围绕被测父方案组织其后置流图的原子映射集、启发性子任务与 `*_DbgReplace` 子图替换桩方案，并通过跨库超索引指向 `SolutionOverview_KRS` 中的被测父方案实体与替换桩方案实体。",
        "3. **父子拆分检验案例实体（`dbs:case:<CaseId>`）**：持久化具名输入参数（`args`）、子图替换布桩配置（`stubs`）、期望输出槽断言（`expect`）与期望替换桩命中计数（`expectStubs`）。",
        "",
        "## 2. 全平台 28 个专属调试知识库解决方案群总览表",
        "",
        "| # | 调试知识库 | 领域分类 | 模拟原语 | 实体 SI | 方案群数 | 替换桩数 | 案例数 | 代表解决方案群 |",
        "|---|---|---|---|---:|---:|---:|---:|---|",
    ]
    for idx, sw in enumerate(suites, 1):
        rep_grps = "、".join(f"`{g['parentStem']}`" for g in sw["groups"][:3])
        if len(sw["groups"]) > 3:
            rep_grps += f" 等 {len(sw['groups'])} 群"
        lines.append(
            f"| {idx} | `{sw['kbId']}`（{sw['name']}） | {sw['category']} | `{sw['simMap']}` | "
            f"`{sw['debugKBEntitySI']}` | {sw['groupCount']} | {sw['stubCount']} | {sw['caseCount']} | {rep_grps} |"
        )
    lines.append("")
    write_utf8(os.path.join(kb_dir, "意向性对象手册.md"), "\n".join(lines))


def cmd_build_all(_args):
    suite_sols, dbg_sols = write_suite_and_debug_solutions()
    os.makedirs(os.path.join(KRS_DIR, SUITE_KB_ID, "docs", "design"), exist_ok=True)
    os.makedirs(os.path.join(KRS_DIR, SUITE_DBG_KB_ID), exist_ok=True)
    design_src = os.path.join(ROOT, "Doc", "项目资料", "调试方案群知识库与系统调试流程优化方案.md")
    if os.path.isfile(design_src):
        shutil.copy2(
            design_src,
            os.path.join(KRS_DIR, SUITE_KB_ID, "docs", "design", "调试方案群知识库与系统调试流程优化方案.md"),
        )
    for kid, knm in [(SUITE_KB_ID, SUITE_KB_NAME), (SUITE_DBG_KB_ID, SUITE_DBG_KB_NAME)]:
        mp = os.path.join(KRS_DIR, kid, "意向性对象手册.md")
        if not os.path.isfile(mp):
            write_utf8(mp, f"# {knm}（`{kid}`）意向性对象手册\n")

    update_dbg_cases_all_json()

    log("[1/4] Archiving DebugSuite_KRS (6 solutions) & DebugSuite_Debug_KRS (2 solutions) via isolated daemon...")
    suite_scatter, dbg_scatter = archive_solutions_in_isolated_daemon(suite_sols, dbg_sols)

    cat_doc = json.load(open(REG_PATH, encoding="utf-8"))
    old_entries = [e for e in cat_doc["entries"] if e.get("kbId") not in (SUITE_KB_ID, SUITE_DBG_KB_ID)]
    prev_vi_by_id = {
        e.get("kbId"): dict(e.get("versionInfo") or {})
        for e in cat_doc["entries"]
        if e.get("kbId") in (SUITE_KB_ID, SUITE_DBG_KB_ID)
    }
    existing_uid = {
        e.get("kbId"): int((e.get("anchoring") or {}).get("anchorUid") or 0)
        for e in cat_doc["entries"]
        if e.get("kbId")
    }
    used_uids = {int((e.get("anchoring") or {}).get("anchorUid") or 0) for e in old_entries}

    suite_uid = existing_uid.get(SUITE_KB_ID) or SUITE_DEFAULT_UID
    if suite_uid in used_uids:
        suite_uid = max(used_uids) + 1
    used_uids.add(suite_uid)

    dbg_uid = existing_uid.get(SUITE_DBG_KB_ID) or SUITE_DBG_DEFAULT_UID
    if dbg_uid in used_uids:
        dbg_uid = max(used_uids) + 1
    used_uids.add(dbg_uid)

    cat_by_id = {e["kbId"]: e for e in old_entries}
    cat_by_id[SUITE_KB_ID] = {"name": SUITE_KB_NAME}
    cat_by_id[SUITE_DBG_KB_ID] = {"name": SUITE_DBG_NAME if hasattr(sot, "SUITE_DBG_NAME") else SUITE_DBG_KB_NAME}

    sol_ov_path = os.path.join(ROOT, "前端网页", "app", "data", "solution-overviews.json")
    sol_ov_doc = json.load(open(sol_ov_path, encoding="utf-8")) if os.path.isfile(sol_ov_path) else {}
    sol_ov_by_low = {k.lower(): v for k, v in (sol_ov_doc.get("solutions") or {}).items()}

    kb_anchors = sot.discover_all_kb_anchors(old_entries)
    kb_anchors[SUITE_KB_ID] = (suite_uid, SUITE_OFFSET + 6)

    log("[2/4] Synthesizing 28 Debug KBs -> Solution Groups -> Cases intentionality network...")
    suites = synthesize_debug_suites(sol_ov_by_low, kb_anchors, cat_by_id)
    net_objs, c_after, intent_refs = build_intentionality_objects(suites, kb_anchors)

    c_dir = os.path.join(KRS_DIR, SUITE_KB_ID)
    c_extra = []
    q_c_show = SUITE_OFFSET + 4
    for sid, (si_u, zh_nm, doc_s) in SUITE_SCHEMA_SI.items():
        c_extra.append(
            (
                si_u,
                {
                    q_c_show: sot.str_z(zh_nm),
                    Q_STABLE_ID: sot.str_z(sid),
                    Q_DISPLAY_ZH: sot.str_z(zh_nm),
                    Q_DOC: sot.str_z(doc_s),
                },
            )
        )
    c_extra.extend(net_objs)

    svc_ent, _ = kb_anchors.get("Service_KRS", (65623, 0))
    cat_ent, _ = kb_anchors.get("CategoryService_KRS", (66231, 0))
    sov_ent, _ = kb_anchors.get("SolutionOverview_KRS", (68132, 0))
    sbx_ent, sbx_anc = kb_anchors.get("SandboxDebug_KRS", (66206, 0x550006))

    intent_counts = collections.Counter(intent_refs)
    for eu in (svc_ent, cat_ent, sov_ent, sbx_ent):
        if eu:
            intent_counts[eu] += 1

    total_groups = sum(s["groupCount"] for s in suites)
    total_cases = sum(s["caseCount"] for s in suites)

    c_conn, c_cat = sot.build_conn_and_category_objects(
        SUITE_OFFSET,
        SUITE_KB_ID,
        SUITE_KB_NAME,
        suite_uid,
        6 + len(c_extra) + len(suite_scatter) + 2,
        intent_target_counts=dict(intent_counts),
        script_target_counts={2: 2, svc_ent: 2, sov_ent: 2, 65595: 1},
        domain_tag="dom.service|调试知识库解决方案群与案例契约元网络|solution_only",
        service_mode="SolutionOrchestration",
        exported_maps=[],
        owned_sols=suite_sols,
        in_scope_text=(
            f"构建全平台 {len(suites)} 个专属调试知识库的『调试库—解决方案群（{total_groups} 群）—检验案例（{total_cases} 例）』"
            f"三层意向性网络，跨库关联 SolutionOverview_KRS 方案实体与 SandboxDebug_KRS 模拟基座。"
        ),
        out_scope_text="不替代隔离沙盒零轮询调度引擎本体；单个通用解决方案说明委托 SolutionOverview_KRS 协同提供。",
        delegated_to_dict={
            "SandboxDebug_KRS": "沙盒调试知识库：提供沙盒调试阶段与子图替换路由基座",
            "SolutionOverview_KRS": "解决方案概述知识库：提供被测父方案与 *_DbgReplace 替换方案的三元概述及完备性审计原语",
            "CategoryService_KRS": "范畴服务知识库：知识库范畴边界核定协同",
        },
        conn_si=c_after,
        cat_si=c_after + 1,
    )
    c_extra.extend([c_conn, c_cat])

    c_base_recs, _ = sot.build_clean_merged_kb_records(SUITE_OFFSET, c_extra)
    c_map_raw = {kme.si_to_uint(s): b for s, b in c_base_recs}
    for asi, abody in suite_scatter.items():
        c_map_raw[asi] = abody
    c_max_si = max(c_map_raw.keys())
    c_map_raw[SUITE_OFFSET + 1] = sot.encode_object_body(
        {
            SUITE_OFFSET + 2: struct.pack("<I", 1)
            + sot.len_prefixed(sot.si_bytes(SUITE_OFFSET + 1))
            + sot.len_prefixed(sot.si_bytes(SUITE_OFFSET + 0))
            + sot.len_prefixed(sot.si_bytes(c_max_si)),
            SUITE_OFFSET + 4: sot.str_z("占用区间记录"),
        }
    )
    c_map_raw[SUITE_OFFSET + 3] = sot.encode_object_body(
        {
            SUITE_OFFSET + 2: struct.pack("<I", 1)
            + sot.len_prefixed(sot.si_bytes(SUITE_OFFSET + 0))
            + sot.len_prefixed(sot.si_bytes(c_max_si)),
            SUITE_OFFSET + 4: sot.str_z("信息链记录"),
        }
    )
    kme.write_records(
        os.path.join(c_dir, "merged.txt"),
        [(sot.si_bytes(k), c_map_raw[k]) for k in sorted(c_map_raw.keys())],
    )
    write_utf8(os.path.join(c_dir, "_version.txt"), "version=1.0.0\n")
    write_suite_manual(c_dir, suites, suite_sols)

    # Build `DebugSuite_Debug_KRS` (`0xA30000`)
    d_dir = os.path.join(KRS_DIR, SUITE_DBG_KB_ID)
    max_d_arch = max(dbg_scatter.keys()) if dbg_scatter else (SUITE_DBG_OFFSET + 80)
    d_cur = max(max_d_arch + 1, SUITE_DBG_OFFSET + 100)
    d_extra = [
        (
            SUITE_DBG_OFFSET + 6,
            {
                SUITE_DBG_OFFSET + 4: sot.str_z("调试方案群沙盒替换锚点"),
                Q_STABLE_ID: sot.str_z("dbsdbg:anchor:targets"),
                Q_DISPLAY_ZH: sot.str_z("调试方案群沙盒替换锚点"),
                Q_DOC: sot.str_z("锚定 DebugSuite_KRS 与 SandboxDebug_KRS 以验证调试方案群检视与审计父子拆分流程。"),
                SUITE_SCHEMA_SI["dbs:q:targets-domain-kb"][0]: sot.si_bytes(SUITE_OFFSET + 6),
                SUITE_SCHEMA_SI["dbs:q:uses-sandbox-base"][0]: sot.si_bytes(sbx_anc or (SUITE_OFFSET + 6)),
            },
        )
    ]
    d_conn, d_cat = sot.build_conn_and_category_objects(
        SUITE_DBG_OFFSET,
        SUITE_DBG_KB_ID,
        SUITE_DBG_KB_NAME,
        dbg_uid,
        6 + len(d_extra) + len(dbg_scatter) + 2,
        intent_target_counts={suite_uid: 1, sbx_ent: 1},
        script_target_counts={2: 2, suite_uid: 2, sbx_ent: 2},
        domain_tag="dom.debug|调试方案群子图替换检验|debug_sim",
        service_mode="DebugSimulation",
        exported_maps=["DebugSuiteDebugSim"],
        owned_sols=dbg_sols,
        in_scope_text="在隔离沙盒中提供 DebugSuiteResolveGroupStep_DbgReplace 与 DebugSuiteAuditStep_DbgReplace，检验 DebugSuiteGroupInspect 与 DebugSuiteCaseVerify 父方案拆分正确性。",
        out_scope_text="不参与正式生产问答流图匹配。",
        delegated_to_dict={
            SUITE_KB_ID: f"{SUITE_KB_NAME}：提供被测父方案与调试解决方案群元网络",
            "SandboxDebug_KRS": "沙盒调试知识库：驱动子图替换与模拟计数校验",
        },
        conn_si=d_cur,
        cat_si=d_cur + 1,
    )
    d_extra.extend([d_conn, d_cat])
    d_base_recs, _ = sot.build_clean_merged_kb_records(SUITE_DBG_OFFSET, d_extra)
    d_map_raw = {kme.si_to_uint(s): b for s, b in d_base_recs}
    for asi, abody in dbg_scatter.items():
        d_map_raw[asi] = abody
    d_max_si = max(d_map_raw.keys())
    d_map_raw[SUITE_DBG_OFFSET + 1] = sot.encode_object_body(
        {
            SUITE_DBG_OFFSET + 2: struct.pack("<I", 1)
            + sot.len_prefixed(sot.si_bytes(SUITE_DBG_OFFSET + 1))
            + sot.len_prefixed(sot.si_bytes(SUITE_DBG_OFFSET + 0))
            + sot.len_prefixed(sot.si_bytes(d_max_si)),
            SUITE_DBG_OFFSET + 4: sot.str_z("占用区间记录"),
        }
    )
    d_map_raw[SUITE_DBG_OFFSET + 3] = sot.encode_object_body(
        {
            SUITE_DBG_OFFSET + 2: struct.pack("<I", 1)
            + sot.len_prefixed(sot.si_bytes(SUITE_DBG_OFFSET + 0))
            + sot.len_prefixed(sot.si_bytes(d_max_si)),
            SUITE_DBG_OFFSET + 4: sot.str_z("信息链记录"),
        }
    )
    kme.write_records(
        os.path.join(d_dir, "merged.txt"),
        [(sot.si_bytes(k), d_map_raw[k]) for k in sorted(d_map_raw.keys())],
    )
    write_utf8(os.path.join(d_dir, "_version.txt"), "version=1.0.0\n")
    write_utf8(
        os.path.join(d_dir, "意向性对象手册.md"),
        "\n".join(
            [
                f"# {SUITE_DBG_KB_NAME}（`{SUITE_DBG_KB_ID}`）意向性对象手册",
                "",
                f"- **私域超索引基址**：`0x{SUITE_DBG_OFFSET:06X}`",
                f"- **依赖知识库**：`{SUITE_KB_ID}`、`SandboxDebug_KRS`",
                f"- **归档调试替换方案**：`DebugSuiteResolveGroupStep_DbgReplace`、`DebugSuiteAuditStep_DbgReplace`",
                f"- **专属模拟原语**：`DebugSuiteDebugSim`",
                "",
            ]
        ),
    )

    log("[3/4] Updating kb_catalog.json, kb_conninfo_truth.json & 前端网页/app/data/debug-suites.json...")
    c_sha = pub.compute_dir_manifest_sha256(c_dir)
    d_sha = pub.compute_dir_manifest_sha256(d_dir)
    new_entries = [
        sot.make_catalog_entry(
            SUITE_KB_ID,
            SUITE_KB_NAME,
            suite_uid,
            SUITE_OFFSET,
            depends=[65595, 65618, 65623, 65638, 65633, 66231, sbx_ent, sov_ent],
            depend_ids=[
                "Bootstrap_KRS",
                "Constant_KRS",
                "Service_KRS",
                "Assist_KRS",
                "Workshop_KRS",
                "CategoryService_KRS",
                "SandboxDebug_KRS",
                "SolutionOverview_KRS",
            ],
            has_solutions=True,
            load_profile="SolutionLib",
            sha=c_sha,
            domain="dom.service",
            summary=f"{SUITE_KB_NAME}：构建全平台 {len(suites)} 个专属调试知识库的『调试库-{total_groups}个解决方案群-{total_cases}条检验案例』意向性元网络。",
            keywords=f"{SUITE_KB_ID} {SUITE_KB_NAME} DebugSuiteGroupInspect DebugSuiteCaseVerify 调试方案群 子图替换 系统调试",
            has_dll=False,
            dll_path="",
            prev_version_info=prev_vi_by_id.get(SUITE_KB_ID),
        ),
        sot.make_catalog_entry(
            SUITE_DBG_KB_ID,
            SUITE_DBG_KB_NAME,
            dbg_uid,
            SUITE_DBG_OFFSET,
            depends=[suite_uid, sbx_ent],
            depend_ids=[SUITE_KB_ID, "SandboxDebug_KRS"],
            has_solutions=True,
            load_profile="SolutionLib",
            sha=d_sha,
            domain="dom.debug",
            summary=f"{SUITE_DBG_KB_NAME}：提供 DebugSuiteDebugSim 与子图替换方案检验调试方案群知识库父子拆分流程。",
            keywords=f"{SUITE_DBG_KB_ID} {SUITE_DBG_KB_NAME} DebugSuiteDebugSim 调试 替换",
            has_dll=False,
            dll_path="",
            prev_version_info=prev_vi_by_id.get(SUITE_DBG_KB_ID),
        ),
    ]
    merged_entries = old_entries + new_entries
    merged_entries.sort(key=lambda e: int((e.get("anchoring") or {}).get("anchorUid") or 0))
    write_utf8(
        REG_PATH,
        json.dumps({"schemaVersion": 1, "entries": merged_entries}, ensure_ascii=False, indent=2) + "\n",
    )

    truth_path = os.path.join(HERE, "kb_conninfo_truth.json")
    truth_rows = json.load(open(truth_path, encoding="utf-8")) if os.path.isfile(truth_path) else []
    truth_rows = [r for r in truth_rows if r.get("lib") not in (SUITE_KB_NAME, SUITE_DBG_KB_NAME)]
    truth_rows.append({"lib": SUITE_KB_NAME, "has_intent": True, "has_script": True})
    truth_rows.append({"lib": SUITE_DBG_KB_NAME, "has_intent": True, "has_script": True})
    write_utf8(truth_path, json.dumps(truth_rows, ensure_ascii=False, indent=1) + "\n")

    fe_out = {
        "schemaVersion": 1,
        "suiteKBId": SUITE_KB_ID,
        "suiteKBName": SUITE_KB_NAME,
        "suiteOffsetHex": f"0x{SUITE_OFFSET:06X}",
        "totalDebugKBs": len(suites),
        "totalSolutionGroups": total_groups,
        "totalStubs": sum(s["stubCount"] for s in suites),
        "totalCases": total_cases,
        "categories": list(dict.fromkeys(s["category"] for s in suites)),
        "suites": suites,
    }
    fe_path = os.path.join(ROOT, "前端网页", "app", "data", "debug-suites.json")
    write_utf8(fe_path, json.dumps(fe_out, ensure_ascii=False, indent=2) + "\n")
    log(
        f"[4/4] BUILT {SUITE_KB_ID} (uid={suite_uid}, objects={len(c_map_raw)}) + {SUITE_DBG_KB_ID} (uid={dbg_uid}, objects={len(d_map_raw)}) "
        f"-> {len(suites)} Debug KBs / {total_groups} Solution Groups / {total_cases} Cases -> {fe_path}"
    )


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("build-all")
    args = ap.parse_args()
    if args.cmd == "build-all":
        cmd_build_all(args)


if __name__ == "__main__":
    main()
