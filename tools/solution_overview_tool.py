# -*- coding: utf-8 -*-
"""Q_A Solution Catalog Introspection & SolutionOverview Knowledge Base Builder.

Covers 100% of platform solutions across:
  1. KRS/Data/KRS_Solution/*.lan (+ branch_filters.txt / 0x28102)
  2. KRS/Data/KRS_Solution/cases/*.lan
  3. KRS/ImGui_KRS/examples/*.lan
  4. KRS/*_KRS/solutions/*.lan

Builds:
  - Central `SolutionOverview_KRS` (`0x7B0000`, 解决方案概述知识库) with 6 archived `.lan/.pi` solutions
    and `SolutionEntity ↔ SolutionOverviewEntity ↔ SolutionScriptManualEntity` triads for 100% of solutions
  - Companion `SolutionOverview_Debug_KRS` (`0x7C0000`, 解决方案概述调试知识库) with 2 `*_DbgReplace` solutions
  - Offline & API snapshot `前端网页/app/data/solution-overviews.json`

Usage:
  python -X utf8 tools/solution_overview_tool.py build-all
  python -X utf8 tools/solution_overview_tool.py audit
"""
import argparse
import collections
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
KRS_DIR = os.path.join(ROOT, "KRS")
DOC_MD_DIR = os.path.join(ROOT, "Doc", "MD")
REG_PATH = os.path.join(KRS_DIR, "Data", "KB_Registry", "kb_catalog.json")
SOL_DIR = os.path.join(KRS_DIR, "Data", "KRS_Solution")
sys.path.insert(0, HERE)

import epi
import kb_depend_audit as kda
import kb_github_publisher as pub
import krs_merged_edit as kme

Q_OF_TYPE = 786462
Q_STABLE_ID = 786463
Q_DISPLAY_ZH = 786464
Q_DOC = 786466

T_INTENT_DEP = 66170
T_SCRIPT_DEP = 66171
Q_INTENT_TARGETS = 66223
Q_SCRIPT_TARGETS = 66224

CAT_META = json.load(open(os.path.join(HERE, "_kernel_category_meta.json"), encoding="utf-8"))
Q_CAT_DOMAIN = int(CAT_META["CategoryDomain"])
Q_CAT_SCOPE = int(CAT_META["CategoryConceptScope"])
Q_CAT_SERVICES = int(CAT_META["CategoryProvidedServices"])
Q_CAT_BOUNDARY = int(CAT_META["CategoryBoundaryPolicy"])
Q_CAT_VERIFIED = int(CAT_META["CategoryVerifiedFlag"])

CENTRAL_KB_ID = "SolutionOverview_KRS"
CENTRAL_KB_NAME = "解决方案概述知识库"
CENTRAL_OFFSET = 0x7B0000
CENTRAL_DEFAULT_UID = 68132

DEBUG_KB_ID = "SolutionOverview_Debug_KRS"
DEBUG_KB_NAME = "解决方案概述调试知识库"
DEBUG_OFFSET = 0x7C0000
DEBUG_DEFAULT_UID = 68133

NODE_STATES = {"Tractable", "Pending", "Untractable", "TraUntractable"}

CENTRAL_SCHEMA_SI = {
    # Meta-types (offset + 6 .. + 9)
    "sov:type:solution-registry": (
        CENTRAL_OFFSET + 6,
        "解决方案注册表类型",
        "描述内核自举与运行期负责检索、匹配、筛选及沙盒替换解决方案的注册字典组件类型。",
    ),
    "sov:type:solution-entity": (
        CENTRAL_OFFSET + 7,
        "解决方案实体类型",
        "表示平台在册的一套由前置匹配图（图1）、后置执行图（图2）与参数表（.pi）构成的解决方案实体。",
    ),
    "sov:type:solution-overview": (
        CENTRAL_OFFSET + 8,
        "解决方案概述类型",
        "描述解决方案在哪些前后置参数元素上操作、解决什么父问题以及如何拆分为原子映射与子问题的语义概述实体。",
    ),
    "sov:type:solution-script": (
        CENTRAL_OFFSET + 9,
        "解决方案脚本与手册类型",
        "关联该解决方案的 .lan 流图脚本、.pi 参数定义表、归档根超索引与所属知识库意向性手册的文档实体。",
    ),
    # Relational edge qualities (offset + 10 .. + 15) — Object-as-Quality
    "sov:q:registered-in-dict": (
        CENTRAL_OFFSET + 10,
        "登记于解决方案注册字典",
        "关系质性：解决方案实体 -> 所属内核解决方案注册字典实例超索引。",
    ),
    "sov:q:owned-by-kb": (
        CENTRAL_OFFSET + 11,
        "归属知识库锚点",
        "关系质性：解决方案实体 -> 归属提供该方案的知识库权威锚点对象超索引。",
    ),
    "sov:q:has-overview": (
        CENTRAL_OFFSET + 12,
        "关联方案概述",
        "关系质性：解决方案实体 -> 对应的解决方案概述实体超索引。",
    ),
    "sov:q:overview-of-solution": (
        CENTRAL_OFFSET + 13,
        "概述所属方案",
        "关系质性：解决方案概述实体 -> 所描述的解决方案实体超索引。",
    ),
    "sov:q:documented-by-script": (
        CENTRAL_OFFSET + 14,
        "关联脚本与手册",
        "关系质性：解决方案概述/方案实体 -> 对应的脚本与知识库手册实体超索引。",
    ),
    "sov:q:script-covers-solution": (
        CENTRAL_OFFSET + 15,
        "脚本阐释方案",
        "关系质性：脚本与手册实体 -> 被阐释的解决方案实体超索引。",
    ),
    # Semantic payload qualities (offset + 16 .. + 32)
    "sov:q:solution-stem": (
        CENTRAL_OFFSET + 16,
        "解决方案标识名",
        "属性质性：解决方案规范标识名（Stem）。",
    ),
    "sov:q:solution-role": (
        CENTRAL_OFFSET + 17,
        "解决方案角色类别",
        "属性质性：Source（源头生产）/ Replace（子图替换）/ BranchFilter（分支筛选）/ Poster（问题键投递）/ DbgReplace（调试替换）/ Case（检验案例）。",
    ),
    "sov:q:registry-channels": (
        CENTRAL_OFFSET + 18,
        "注册字典通道集",
        "属性质性：该方案登记的内核解决方案字典通道列表（以 | 分隔）。",
    ),
    "sov:q:owner-kb-id": (
        CENTRAL_OFFSET + 19,
        "归属知识库标识",
        "属性质性：提供或归档该解决方案的知识库目录标识（如 Calc_KRS、KBLoadFlow_KRS）。",
    ),
    "sov:q:pre-signature": (
        CENTRAL_OFFSET + 20,
        "前置匹配问题签名",
        "属性质性：图1（前置问答流图）声明匹配的父问题节点签名或源头自启动声明。",
    ),
    "sov:q:input-elements": (
        CENTRAL_OFFSET + 21,
        "前置输入参数元素契约",
        "属性质性：方案接收的输入参数槽位、.pi 类型（String/UInt/SuperIndex/Bool）与生命周期模式（Common/Login）。",
    ),
    "sov:q:output-elements": (
        CENTRAL_OFFSET + 22,
        "后置输出与收敛元素契约",
        "属性质性：图2（后置问答流图）最终收敛写回的输出接收槽位与派生产出契约。",
    ),
    "sov:q:task-summary": (
        CENTRAL_OFFSET + 23,
        "核心任务概述",
        "属性质性：阐明该解决方案承接什么问题、围绕哪些语境/参数元素完成什么推理或业务编排任务。",
    ),
    "sov:q:decomposition-flow": (
        CENTRAL_OFFSET + 24,
        "后置流图子任务拆分流程",
        "属性质性：按图2分层拓扑逐层描述串行与 [] 并行节点的拆解链路与收敛机制。",
    ),
    "sov:q:atomic-maps": (
        CENTRAL_OFFSET + 25,
        "调用的原子映射集",
        "属性质性：后置流图中直接调用的可执行 C++ 原子映射列表（以 | 分隔）。",
    ),
    "sov:q:sub-solutions": (
        CENTRAL_OFFSET + 26,
        "派生的启发性子任务与候选分支",
        "属性质性：后置流图中抛出的 Untractable 启发性子问题、问题键或筛选候选方案列表（以 | 分隔）。",
    ),
    "sov:q:dbg-replace-stem": (
        CENTRAL_OFFSET + 27,
        "配对沙盒调试替换方案",
        "属性质性：对应的 *_DbgReplace 沙盒模拟桩方案名（或本桩所替换的正式目标子任务名）。",
    ),
    "sov:q:lan-path": (
        CENTRAL_OFFSET + 28,
        "流图脚本相对路径",
        "属性质性：该方案 .lan 问答流图脚本文件相对于工作区根的路径。",
    ),
    "sov:q:pi-path": (
        CENTRAL_OFFSET + 29,
        "参数表相对路径",
        "属性质性：该方案 .pi 参数信息表文件相对于工作区根的路径。",
    ),
    "sov:q:manual-path": (
        CENTRAL_OFFSET + 30,
        "归属知识库手册路径",
        "属性质性：归属知识库的《意向性对象手册.md》或专题设计文档相对路径。",
    ),
    "sov:q:manual-title": (
        CENTRAL_OFFSET + 31,
        "归属知识库手册标题",
        "属性质性：关联手册标题。",
    ),
    "sov:q:archive-root-si": (
        CENTRAL_OFFSET + 32,
        "知识库归档根对象超索引",
        "关系质性：若该方案已通过 ws.sol.archive 归档入库，指向其归档根意向性对象超索引。",
    ),
    # 4 Kernel Solution Registry Instances (offset + 33 .. + 36)
    "sov:registry:bootstrap-dict": (
        CENTRAL_OFFSET + 33,
        "自举解决方案总字典（BootstrapSolutionDictMap）",
        "承载系统自举与动态加载登记的全部可执行与可替换解决方案索引。",
    ),
    "sov:registry:match-manager": (
        CENTRAL_OFFSET + 34,
        "前置图结构匹配管理字典（SolutionMatchInformationManagerDict / SMIMD）",
        "按图1（前置问答流图）签名索引所有子图替换方案，供零轮询机捕获 Untractable 节点后匹配构建。",
    ),
    "sov:registry:branch-filter": (
        CENTRAL_OFFSET + 35,
        "多分支专属筛选方案注册表（BranchFilterRegistry / 0x28102）",
        "维护同一父问题存在多条候选替换方案时的专属判别筛选方案，动态点亮目标候选 AllowLoad 开关。",
    ),
    "sov:registry:sandbox-dbg-route": (
        CENTRAL_OFFSET + 36,
        "沙盒调试子图替换路由表（SandboxDbgStubRouteTable）",
        "仅在隔离沙盒调试引擎中激活：将父方案拆出的 Untractable 子节点定向替换为 *_DbgReplace 确定性模拟桩。",
    ),
}


def log(msg):
    print(msg, flush=True)


def write_utf8(path, text):
    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    with open(path, "wb") as f:
        f.write(text.encode("utf-8"))


def si_bytes(u):
    return kme.uint_to_si(int(u))


def len_prefixed(b):
    return struct.pack("<I", len(b)) + b


def str_z(s):
    return str(s).encode("utf-8") + b"\x00"


def encode_object_body(slot_dict):
    items = sorted((int(q), bytes(m)) for q, m in slot_dict.items() if int(q) > 0)
    parts = [struct.pack("<II", 4, len(items))]
    for q, m in items:
        qb = si_bytes(q)
        parts.append(struct.pack("<I", len(qb)))
        parts.append(qb)
        parts.append(struct.pack("<I", len(m)))
        parts.append(m)
    return b"".join(parts)


def build_clean_merged_kb_records(offset, extra_objects):
    q_canned = offset + 2
    q_show = offset + 4
    all_sis = [offset + i for i in range(6)] + [int(si) for si, _ in extra_objects]
    max_si = max(all_sis)

    b_off0 = si_bytes(offset + 0)
    b_off1 = si_bytes(offset + 1)
    b_max = si_bytes(max_si)

    isimi_canned = struct.pack("<I", 1) + len_prefixed(b_off1)
    empty_canned = (
        struct.pack("<I", 1)
        + len_prefixed(b_off1)
        + len_prefixed(b_off0)
        + len_prefixed(b_max)
    )
    siidi_canned = struct.pack("<I", 1) + len_prefixed(b_off0) + len_prefixed(b_max)

    recs = [
        (offset + 0, {q_canned: isimi_canned, q_show: str_z("启动信息记录")}),
        (offset + 1, {q_canned: empty_canned, q_show: str_z("占用区间记录")}),
        (offset + 2, {q_show: str_z("CannedData（数据质料质性）")}),
        (offset + 3, {q_canned: siidi_canned, q_show: str_z("信息链记录")}),
        (offset + 4, {q_show: str_z("ShowStream（显示名质性）")}),
        (offset + 5, {q_canned: struct.pack("<I", 0), q_show: str_z("结构对象")}),
    ]
    for si, slots in sorted(extra_objects, key=lambda x: int(x[0])):
        recs.append((int(si), slots))
    return [(si_bytes(si), encode_object_body(slots)) for si, slots in recs], max_si


# -----------------------------------------------------------------------------
# 1. Parse `.lan`, `.pi`, `branch_filters.txt` & Owner Knowledge Bases
# -----------------------------------------------------------------------------
def parse_branch_filters():
    """Returns (filter_map_by_lower_filter_stem, filter_by_problem_lower)."""
    bf_path = os.path.join(SOL_DIR, "branch_filters.txt")
    by_filter = {}
    by_prob = {}
    if not os.path.isfile(bf_path):
        return by_filter, by_prob
    for raw in open(bf_path, encoding="utf-8", errors="replace"):
        s = raw.strip()
        if not s or s.startswith("#"):
            continue
        parts = s.split()
        if len(parts) >= 3:
            prob, filt, cands = parts[0], parts[1], [c.strip() for c in parts[2].split("|") if c.strip()]
            rec = {"problem": prob, "filter": filt, "candidates": cands}
            by_filter[filt.lower()] = rec
            by_prob[prob.lower()] = rec
    return by_filter, by_prob


def parse_pi_file(pi_full_path):
    """Returns OrderedDict {param_name: dict(name, type, value, scope, mode)}."""
    params = collections.OrderedDict()
    if not pi_full_path or not os.path.isfile(pi_full_path):
        return params
    for raw in open(pi_full_path, encoding="utf-8-sig", errors="replace"):
        s = raw.strip()
        if not s or s.startswith("//") or s.startswith("#"):
            continue
        toks = s.split()
        if len(toks) >= 5:
            nm = toks[0]
            ptype = toks[1]
            mode = toks[-1]
            scope = toks[-2]
            val = " ".join(toks[2:-2])
            params[nm] = {
                "name": nm,
                "type": ptype,
                "value": val,
                "scope": scope,
                "mode": mode,
            }
        elif len(toks) >= 2:
            params[toks[0]] = {
                "name": toks[0],
                "type": toks[1],
                "value": " ".join(toks[2:]),
                "scope": "Unlimited",
                "mode": "Common",
            }
    return params


def split_tokens(seg):
    return [t for t in re.sub(r"[()]", " ", seg or "").split() if t]


def parse_lan_file(lan_full_path):
    """Parses `.lan` into {graphs: [ {layers: [ {parallel: bool, nodes: [ {op, dom, rng, state, dom_tokens, rng_tokens} ]} ]} ], consts: []}."""
    res = {"graphs": [], "consts": []}
    if not lan_full_path or not os.path.isfile(lan_full_path):
        return res
    txt = open(lan_full_path, encoding="utf-8-sig", errors="replace").read()
    cur_graph = None
    cur_par = None
    seg_buf = []

    def flush_seg():
        nonlocal seg_buf
        if not seg_buf:
            return
        if len(seg_buf) == 1 and seg_buf[0] == "-":
            seg_buf = []
            return
        if len(seg_buf) >= 4:
            op, dom, rng, st = seg_buf[0], seg_buf[1], seg_buf[2], seg_buf[3]
        elif len(seg_buf) == 3:
            op, dom, rng, st = seg_buf[0], seg_buf[1], seg_buf[2], "Tractable"
        else:
            seg_buf = []
            return
        node = {
            "op": op,
            "dom": dom,
            "rng": rng,
            "state": st,
            "dom_tokens": split_tokens(dom),
            "rng_tokens": split_tokens(rng),
        }
        if cur_par is not None:
            cur_par.append(node)
        elif cur_graph is not None:
            cur_graph["layers"].append({"parallel": False, "nodes": [node]})
        seg_buf = []

    for raw in txt.splitlines():
        s = raw.strip()
        if not s or s.startswith("//"):
            continue
        m_const = re.match(r"^const\s+([A-Za-z_]\w*)\s*=\s*(\d+)\s*;$", s)
        if m_const:
            res["consts"].append((m_const.group(1), int(m_const.group(2))))
            continue
        if s == "{":
            flush_seg()
            cur_graph = {"layers": []}
            res["graphs"].append(cur_graph)
            cur_par = None
            continue
        if s == "}":
            flush_seg()
            if cur_par:
                cur_graph["layers"].append({"parallel": len(cur_par) > 1, "nodes": cur_par})
                cur_par = None
            cur_graph = None
            continue
        compact = re.sub(r"\s+", "", s)
        if re.match(r"^[\[\]]+$", compact):
            flush_seg()
            for ch in compact:
                if ch == "[":
                    cur_par = []
                elif ch == "]" and cur_par is not None:
                    if cur_graph is not None and cur_par:
                        cur_graph["layers"].append({"parallel": True, "nodes": cur_par})
                    cur_par = None
            continue
        if s == "-":
            continue
        seg_buf.append(s)
        if s in NODE_STATES:
            flush_seg()
    flush_seg()
    return res


def query_node_solution_owners():
    """Calls `adapter.auditSolutionOwners()` via Node for 100% alignment with Web backend owner table."""
    js = (
        "const a=require('./前端网页/app/server/kernel-adapter');"
        "(async()=>{const r=await a.auditSolutionOwners();"
        "const out={};for(const x of r.rows){if(x.owner)out[x.stem]={kbId:x.owner.dirRel,kbName:x.owner.libName,si:x.owner.si||0};}"
        "process.stdout.write(JSON.stringify(out));process.exit(0);})().catch(e=>{console.error(e);process.exit(1);});"
    )
    try:
        cp = subprocess.run(
            ["node", "-e", js],
            cwd=ROOT,
            capture_output=True,
            text=True,
            encoding="utf-8",
            timeout=30,
            check=True,
        )
        return json.loads(cp.stdout)
    except Exception as ex:
        log(f"[WARN] Node owner table fallback triggered: {ex}")
        return {}


PREFIX_OWNER_RULES = [
    ("debugsuite", "DebugSuite_KRS"),
    ("solutionoverview", "SolutionOverview_KRS"),
    ("mapoverview", "MapOverview_KRS"),
    ("category", "CategoryService_KRS"),
    ("kbentry", "KBEntry_KRS"),
    ("kbload", "KBLoadFlow_KRS"),
    ("kbtarget", "KBLoadFlow_KRS"),
    ("kbdepend", "KBDepend_KRS"),
    ("kbcomm", "KBComm_KRS"),
    ("kbgit", "KBComm_KRS"),
    ("kbserver", "KBComm_KRS"),
    ("kbsync", "KBSync_KRS"),
    ("kbversion", "KBVersion_KRS"),
    ("kbpublish", "KBPublish_KRS"),
    ("kbunload", "KBUnloadFlow_KRS"),
    ("calcform", "Calc_Service_KRS"),
    ("serviceform", "Calc_Service_KRS"),
    ("calc", "Calc_KRS"),
    ("uint", "Math_KRS"),
    ("twoint", "Math_KRS"),
    ("int", "Math_KRS"),
    ("double", "Math_KRS"),
    ("bool", "Math_KRS"),
    ("math", "Math_KRS"),
    ("syllogism", "Logic_Syllogism_KRS"),
    ("logic", "Logic_Syllogism_KRS"),
    ("context", "Context_KRS"),
    ("constant", "Constant_KRS"),
    ("filter", "Filter_KRS"),
    ("assist", "Assist_KRS"),
    ("workshop", "Workshop_KRS"),
    ("questionflowmaintain", "QuestionFlowMaintain_KRS"),
    ("qfm", "QuestionFlowMaintain_KRS"),
    ("zeropolling", "ZeroPollingRun_KRS"),
    ("subagent", "SubAgent_KRS"),
    ("monitor", "Monitor_KRS"),
    ("uiframe", "UiFrame_KRS"),
    ("uirender", "UiRender_KRS"),
    ("widget", "ImGuiWidget_KRS"),
    ("theme", "ImGuiTheme_KRS"),
    ("imgui", "ImGuiCore_KRS"),
    ("bootstrap", "Bootstrap_KRS"),
    ("service", "Service_KRS"),
]


def resolve_owner_kb(stem, lan_rel, node_owners, cat_by_id):
    low = stem.lower()
    # 1) Explicit plugin directory KRS/<KB>/solutions/ or KRS/<KB>/examples/
    parts = lan_rel.replace("\\", "/").split("/")
    if len(parts) >= 3 and parts[0] == "KRS" and parts[1].endswith("_KRS"):
        kb_cand = parts[1]
        if kb_cand == "ImGui_KRS" and "ImGuiCore_KRS" in cat_by_id:
            kb_cand = "ImGuiCore_KRS"
        if kb_cand in cat_by_id:
            info = node_owners.get(low) or {}
            return kb_cand, cat_by_id[kb_cand]["name"], int(info.get("si") or 0)

    # 2) Archived solutionOwnerTable from kernel-adapter
    if low in node_owners:
        kb_id = node_owners[low]["kbId"]
        kb_nm = (cat_by_id.get(kb_id) or {}).get("name") or node_owners[low].get("kbName") or kb_id
        return kb_id, kb_nm, int(node_owners[low].get("si") or 0)

    # 3) Cases in KRS/Data/KRS_Solution/cases/ -> SandboxDebug_KRS or prefix debug KB
    if "/cases/" in lan_rel.replace("\\", "/"):
        return "SandboxDebug_KRS", (cat_by_id.get("SandboxDebug_KRS") or {}).get("name", "沙盒调试知识库"), 0

    # 4) Prefix rules
    for pfx, target_kb in PREFIX_OWNER_RULES:
        if low.startswith(pfx):
            if low.endswith("_dbgreplace"):
                dbg_cand = target_kb[:-4] + "_Debug_KRS" if target_kb.endswith("_KRS") else target_kb
                if dbg_cand in cat_by_id:
                    return dbg_cand, cat_by_id[dbg_cand]["name"], 0
            if target_kb in cat_by_id:
                return target_kb, cat_by_id[target_kb]["name"], 0

    return "Bootstrap_KRS", (cat_by_id.get("Bootstrap_KRS") or {}).get("name", "自举构建知识库"), 0


ROLE_ZH = {
    "Source": "源头自启动生产方案",
    "Replace": "子图替换拆解方案",
    "BranchFilter": "多分支专属筛选方案（0x28102）",
    "Poster": "问题键投递海报方案",
    "DbgReplace": "沙盒调试子图替换模拟桩",
    "Case": "沙盒独立检验案例方案",
}

STEM_TOKEN_ZH = [
    ("SolutionOverview", "解决方案概述"),
    ("MapOverview", "映射概述"),
    ("Category", "知识库范畴"),
    ("Boundary", "边界守卫"),
    ("Probe", "自省探测"),
    ("Audit", "完备性审计"),
    ("Maintain", "维护流水线"),
    ("Lookup", "检索溯源"),
    ("Resolve", "解析定位"),
    ("KBLoadFlow", "知识库加载流程"),
    ("KBLoadOnly", "单知识库挂载"),
    ("KBLoadMain", "知识库拓扑加载主链"),
    ("KBLoad", "知识库加载"),
    ("KBUnload", "知识库安全卸载"),
    ("KBDepend", "知识库依赖拓扑分析"),
    ("KBEntry", "知识库条目名录"),
    ("KBComm", "知识库远端通信"),
    ("KBSync", "知识库双源同步拉取"),
    ("KBVersion", "知识库版本检测更新"),
    ("KBPublish", "知识库锚定注册发布"),
    ("KBTargetSpecify", "目标知识库特征指明"),
    ("QuestionFlowMaintain", "问答流图在线碎片维护"),
    ("ZeroPolling", "零轮询机调度"),
    ("SubAgent", "子智能体委派"),
    ("Monitor", "运行态监控采样"),
    ("UiFrame", "界面窗口框架"),
    ("UiRender", "界面渲染管线"),
    ("ImGui", "ImGui 控件交互"),
    ("Widget", "控件指令编解码"),
    ("Theme", "界面主题配色"),
    ("Workshop", "知识工坊编辑归档"),
    ("Bootstrap", "自举流水线"),
    ("Context", "语境页生命周期"),
    ("Constant", "语境常量登录"),
    ("Filter", "候选分支筛选"),
    ("Assist", "辅助脚本生成"),
    ("ServiceForm", "前后端表单服务"),
    ("CalcReal", "计算器实数求值"),
    ("CalcCompute", "计算器表达式求值"),
    ("Calc", "计算器任务"),
    ("Syllogism", "三段论逻辑推理"),
    ("Paradigm", "管理范式推演"),
    ("UIntAdd", "无符号整数加法"),
    ("UIntSub", "无符号整数减法"),
    ("UIntMul", "无符号整数乘法"),
    ("UIntDiv", "无符号整数除法"),
    ("UInt", "无符号整数运算"),
    ("TwoInt", "有符号整数运算"),
    ("Double", "双精度浮点运算"),
    ("Bool", "布尔逻辑运算"),
]


def describe_param_slot(tok, pi_params):
    if tok == "EmptyElement":
        return "`EmptyElement`（空元素占位）"
    p = pi_params.get(tok)
    if not p:
        return f"`{tok}`（流图局部传递槽）"
    mode_zh = {
        "Login": "Login 运行期构造/释放槽",
        "Common": "Common 共享/常量绑定槽",
        "Logout": "Logout 运行期销毁槽",
        "LoginOut": "LoginOut 构造后自动释放槽",
    }.get(p["mode"], p["mode"])
    val = p["value"]
    if p["mode"] == "Common" and val and not val.startswith("Slot_") and val != "Null":
        return f"`{tok}`（`{p['type']}` · {mode_zh}，初值=`{val}`）"
    return f"`{tok}`（`{p['type']}` · {mode_zh}）"


def infer_solution_zh_topic(stem, owner_kb_name):
    clean = stem
    is_dbg = clean.lower().endswith("_dbgreplace")
    if is_dbg:
        clean = clean[:-11]
    is_src = clean.endswith("Source") and len(clean) > 6
    if is_src:
        clean = clean[:-6]
    is_case = clean.lower().endswith("_case")
    if is_case:
        clean = clean[:-5]

    hits = []
    rem = clean
    for tok, zh in STEM_TOKEN_ZH:
        if tok.lower() in rem.lower():
            if zh not in hits:
                hits.append(zh)
    base_topic = "·".join(hits[:2]) if hits else f"{owner_kb_name} `{clean}`"
    if is_dbg:
        return f"{base_topic}（`{clean}` 沙盒替换模拟桩）"
    if is_case:
        return f"{base_topic}（沙盒检验案例）"
    if is_src:
        return f"{base_topic}（源头驱动入口）"
    return f"{base_topic}（`{stem}`）"


def synthesize_solution_record(cat_item, known_maps, bf_by_filter, bf_by_prob, all_lower_to_stem, node_owners, cat_by_id):
    stem = cat_item["name"]
    low = stem.lower()
    lan_rel = cat_item["lanPath"].replace("\\", "/")
    pi_rel = (cat_item.get("piPath") or "").replace("\\", "/")
    lan_full = os.path.join(ROOT, lan_rel.replace("/", os.sep))
    pi_full = os.path.join(ROOT, pi_rel.replace("/", os.sep)) if pi_rel else ""
    if not pi_full or not os.path.isfile(pi_full):
        alt_pi = os.path.splitext(lan_full)[0] + ".pi"
        if os.path.isfile(alt_pi):
            pi_full = alt_pi
            pi_rel = os.path.relpath(alt_pi, ROOT).replace("\\", "/")

    owner_id, owner_name, archive_si = resolve_owner_kb(stem, lan_rel, node_owners, cat_by_id)
    parsed_lan = parse_lan_file(lan_full)
    pi_params = parse_pi_file(pi_full)

    graphs = parsed_lan["graphs"]
    g_pre = graphs[0] if len(graphs) >= 1 else {"layers": []}
    g_post = graphs[1] if len(graphs) >= 2 else (graphs[0] if len(graphs) == 1 else {"layers": []})
    if len(graphs) == 1:
        g_pre = {"layers": []}

    pre_nodes = [n for lyr in g_pre["layers"] for n in lyr["nodes"]]
    post_layers = g_post["layers"]
    post_nodes = [n for lyr in post_layers for n in lyr["nodes"]]

    # Determine exact role
    role = cat_item.get("role") or "Replace"
    post_ops = [n["op"] for n in post_nodes]
    if low.endswith("_dbgreplace"):
        role = "DbgReplace"
    elif low in bf_by_filter or "FilterApplyAllowLoad" in post_ops:
        role = "BranchFilter"
    elif "/cases/" in lan_rel or low.endswith("_case") or low.endswith("_demo") or low.endswith("_suitedemo") or "_demo_krs/" in lan_rel.lower():
        role = "Case"
    elif not pre_nodes or (
        len(pre_nodes) == 1
        and pre_nodes[0]["op"].lower() == low
        and (
            low.endswith("source")
            or any(t.lower().startswith("dummy") for t in pre_nodes[0]["dom_tokens"])
        )
    ):
        role = "Source"
    elif any(op in ("ServicePostTask", "CalcPostKeyedTask") for op in post_ops) and len(post_nodes) <= 3:
        role = "Poster"
    else:
        role = "Replace"

    # Classify post-graph operators into Atomic C++ Maps vs Sub-Solutions / Inspired Sub-tasks
    atomic_maps = []
    sub_solutions = []
    for n in post_nodes:
        op = n["op"]
        if op in known_maps:
            if op not in atomic_maps:
                atomic_maps.append(op)
            # Check if ServicePostTask / FilterApplyAllowLoad references a target problem key
            if op in ("ServicePostTask", "CalcPostKeyedTask", "FilterApplyAllowLoad"):
                for dt in n["dom_tokens"]:
                    pv = (pi_params.get(dt) or {}).get("value", "")
                    if pv and pv.lower() in all_lower_to_stem:
                        canon_sub = all_lower_to_stem[pv.lower()]
                        if canon_sub != stem and canon_sub not in sub_solutions:
                            sub_solutions.append(canon_sub)
        else:
            canon_sub = all_lower_to_stem.get(op.lower(), op)
            if canon_sub not in sub_solutions:
                sub_solutions.append(canon_sub)
            # If this sub-problem has a registered branch filter, note its candidates too!
            if op.lower() in bf_by_prob:
                bf_rec = bf_by_prob[op.lower()]
                f_canon = all_lower_to_stem.get(bf_rec["filter"].lower(), bf_rec["filter"])
                if f_canon not in sub_solutions:
                    sub_solutions.append(f_canon)
                for c_st in bf_rec["candidates"]:
                    c_canon = all_lower_to_stem.get(c_st.lower(), c_st)
                    if c_canon not in sub_solutions:
                        sub_solutions.append(c_canon)

    if low in bf_by_filter:
        for c_st in bf_by_filter[low]["candidates"]:
            c_canon = all_lower_to_stem.get(c_st.lower(), c_st)
            if c_canon not in sub_solutions:
                sub_solutions.append(c_canon)

    # Paired *_DbgReplace cross-link
    dbg_pair = ""
    if role == "DbgReplace" and low.endswith("_dbgreplace"):
        base_low = low[:-11]
        dbg_pair = all_lower_to_stem.get(base_low, stem[:-11])
    else:
        cand_dbg = low + "_dbgreplace"
        if cand_dbg in all_lower_to_stem:
            dbg_pair = all_lower_to_stem[cand_dbg]
        else:
            # Check if any post-graph sub-solution has a *_DbgReplace stub
            stub_hits = [
                all_lower_to_stem[s.lower() + "_dbgreplace"]
                for s in sub_solutions
                if (s.lower() + "_dbgreplace") in all_lower_to_stem
            ]
            if stub_hits:
                dbg_pair = "|".join(stub_hits[:4])

    # Pre-signature & Input / Output Elements
    if pre_nodes:
        head = pre_nodes[0]
        dom_disp = ", ".join(head["dom_tokens"]) if head["dom_tokens"] else "EmptyElement"
        rng_disp = ", ".join(head["rng_tokens"]) if head["rng_tokens"] else "EmptyElement"
        pre_sig = f"{head['op']}({dom_disp}) -> {rng_disp} [{head['state']}]"
        if len(pre_nodes) > 1:
            pre_sig += f"（共 {len(pre_nodes)} 个前置匹配节点）"

        in_toks = []
        for pn in pre_nodes:
            for t in pn["dom_tokens"]:
                if t not in in_toks:
                    in_toks.append(t)
        in_descs = [describe_param_slot(t, pi_params) for t in in_toks]
        # Also include Common constant inputs used in post-graph if pre-graph only has DummyIn or Engine
        common_consts = [
            f"`{nm}`=`{p['value']}`（{p['type']} 常量槽）"
            for nm, p in pi_params.items()
            if p["mode"] == "Common"
            and nm != "EmptyElement"
            and nm not in in_toks
            and p["value"]
            and not p["value"].startswith("Slot_")
        ]
        input_elements = "前置接收槽：" + ("；".join(in_descs) if in_descs else "`EmptyElement`")
        if common_consts:
            input_elements += " ｜ 绑定常量/共享槽：" + "、".join(common_consts[:6])
            if len(common_consts) > 6:
                input_elements += f" 等 {len(common_consts)} 项"

        out_toks = []
        for pn in pre_nodes:
            for t in pn["rng_tokens"]:
                if t not in out_toks:
                    out_toks.append(t)
        out_descs = [describe_param_slot(t, pi_params) for t in out_toks]
        output_elements = "收敛写回父节点值域槽：" + ("；".join(out_descs) if out_descs else "`EmptyElement`")
    else:
        pre_sig = "（无前置匹配图 · 源头自举纯生产方案）"
        common_inputs = [
            describe_param_slot(nm, pi_params)
            for nm, p in pi_params.items()
            if p["mode"] == "Common" and nm != "EmptyElement"
        ]
        login_slots = [nm for nm, p in pi_params.items() if p["mode"] in ("Login", "LoginOut")]
        input_elements = (
            "源头绑定共享/常量槽："
            + ("；".join(common_inputs[:6]) if common_inputs else "无外部输入（自包含初始化）")
            + (f"（另在运行期动态构造 {len(login_slots)} 个 Login 局部工作槽）" if login_slots else "")
        )
        if post_nodes:
            last_n = post_nodes[-1]
            last_outs = [describe_param_slot(t, pi_params) for t in last_n["rng_tokens"]]
            output_elements = f"末端节点 `{last_n['op']}` 产出槽：" + ("；".join(last_outs) if last_outs else "`EmptyElement`")
        else:
            output_elements = "无显式值域写出槽"

    # Layer-by-layer Decomposition Flow
    layer_lines = []
    for idx, lyr in enumerate(post_layers, 1):
        ns = lyr["nodes"]
        if lyr["parallel"] and len(ns) > 1:
            items_txt = " ∥ ".join(
                f"`{n['op']}`({','.join(n['dom_tokens']) or '∅'}→{','.join(n['rng_tokens']) or '∅'})[{n['state']}]"
                for n in ns[:5]
            )
            if len(ns) > 5:
                items_txt += f" 等 {len(ns)} 路并行"
            layer_lines.append(f"第 {idx} 层 [并行 {len(ns)} 路]：{items_txt}")
        else:
            n = ns[0]
            kind_tag = "原子映射" if n["op"] in known_maps else "子问题拆解"
            layer_lines.append(
                f"第 {idx} 层（{kind_tag}）：`{n['op']}`({', '.join(n['dom_tokens']) or 'EmptyElement'} → {', '.join(n['rng_tokens']) or 'EmptyElement'}) [{n['state']}]"
            )
    if not layer_lines:
        decomposition_flow = "后置图为空（仅声明占位契约）。"
    elif len(layer_lines) <= 8:
        decomposition_flow = " → ".join(layer_lines)
    else:
        decomposition_flow = (
            " → ".join(layer_lines[:4])
            + f" → …（中间共省略 {len(layer_lines) - 7} 层顺序/并行算子）… → "
            + " → ".join(layer_lines[-3:])
        )

    # Human-readable Title & Task Summary
    title = infer_solution_zh_topic(stem, owner_name)
    role_label = ROLE_ZH.get(role, role)
    par_count = sum(1 for lyr in post_layers if lyr["parallel"] and len(lyr["nodes"]) > 1)
    par_phrase = f"（含 {par_count} 个 `[]` 并行执行层）" if par_count else ""

    if role == "DbgReplace":
        target_task = pre_nodes[0]["op"] if pre_nodes else (dbg_pair or stem[:-11])
        sim_map = atomic_maps[0] if atomic_maps else "SvcDebugSimExecute"
        task_summary = (
            f"【{role_label}】归属 `{owner_id}`（{owner_name}）：在隔离沙盒调试引擎中匹配父方案拆出的启发性子任务 `{target_task}`，"
            f"将其子图替换为确定性模拟原语 `{sim_map}` 直接写出预设返回值，用于独立检验上游父方案任务拆分与结果汇聚逻辑的正确性。"
        )
    elif role == "BranchFilter":
        bf_rec = bf_by_filter.get(low)
        prob_nm = bf_rec["problem"] if bf_rec else (pre_nodes[0]["op"] if pre_nodes else stem)
        cands_txt = " / ".join(f"`{c}`" for c in (bf_rec["candidates"] if bf_rec else sub_solutions[:4]))
        task_summary = (
            f"【{role_label}】归属 `{owner_id}`（{owner_name}）：针对多分支问题 `{prob_nm}` 执行前置条件探查与判别计算（共 {len(post_layers)} 层后置流图{par_phrase}），"
            f"通过 `FilterApplyAllowLoad` 在候选分支 {cands_txt or '目标候选集'} 中精确放行唯一满足当前语境状态的解决方案分支。"
        )
    elif role == "Source":
        sub_txt = f"，向下游抛出 {', '.join(f'`{s}`' for s in sub_solutions[:4])} 子问题" if sub_solutions else ""
        map_txt = f"，直接编排 {', '.join(f'`{m}`' for m in atomic_maps[:4])} 等原子映射" if atomic_maps else ""
        task_summary = (
            f"【{role_label}】归属 `{owner_id}`（{owner_name}）：作为零前置依赖的源头入口方案初始化参数槽并启动 {len(post_layers)} 层后置问答流图{par_phrase}"
            f"{map_txt}{sub_txt}，驱动完整业务或检验链路自举运行直至末端槽收敛。"
        )
    elif role == "Case":
        task_summary = (
            f"【{role_label}】归属 `{owner_id}`（{owner_name}）：构造隔离输入参数并在 {len(post_layers)} 层后置问答流图{par_phrase}中"
            f"串联调用 {', '.join(f'`{x}`' for x in (sub_solutions + atomic_maps)[:5])}，用于端到端回归核验目标映射或子方案的执行语义与槽位生命周期。"
        )
    else:
        parent_op = pre_nodes[0]["op"] if pre_nodes else stem
        sub_txt = (
            f"并拆解派出 {', '.join(f'`{s}`' for s in sub_solutions[:4])} 等 {len(sub_solutions)} 项启发性子任务"
            if sub_solutions
            else "全程由可执行原子映射闭环求解（无未决子问题）"
        )
        map_txt = (
            f"组合调用 {', '.join(f'`{m}`' for m in atomic_maps[:4])}"
            + (f" 等 {len(atomic_maps)} 个原子映射" if len(atomic_maps) > 4 else " 原子映射")
            if atomic_maps
            else "直接委托下级子方案处理"
        )
        task_summary = (
            f"【{role_label}】归属 `{owner_id}`（{owner_name}）：捕获待解父问题 `{parent_op}` 后，将其替换为 {len(post_layers)} 层、共 {len(post_nodes)} 个节点的后置问答流图{par_phrase}；"
            f"通过 {map_txt}，{sub_txt}，最终将计算结果写回父节点输出槽。"
        )

    # Resolve authoritative manual path for the owner KB
    kb_manual_rel = f"KRS/{owner_id}/意向性对象手册.md"
    if not os.path.isfile(os.path.join(ROOT, kb_manual_rel.replace("/", os.sep))):
        fallback_doc = "Doc/项目资料/解决方案概述体系-设计方案.md"
        kb_manual_rel = fallback_doc if os.path.isfile(os.path.join(ROOT, fallback_doc.replace("/", os.sep))) else ""
    manual_title = f"{owner_name}（{owner_id}）意向性对象手册"

    return {
        "name": stem,
        "title": title,
        "solution_role": role,
        "owner_kb": owner_id,
        "owner_kb_name": owner_name,
        "archive_root_si": archive_si,
        "registry_channels": cat_item.get("registryChannels", "BootstrapSolutionDictMap"),
        "pre_signature": pre_sig,
        "input_elements": input_elements,
        "output_elements": output_elements,
        "task_summary": task_summary,
        "decomposition_flow": decomposition_flow,
        "atomic_maps": "|".join(atomic_maps),
        "sub_solutions": "|".join(sub_solutions),
        "dbg_replace_stem": dbg_pair,
        "lan_path": lan_rel,
        "pi_path": pi_rel,
        "manual_path": kb_manual_rel,
        "manual_title": manual_title,
    }


# -----------------------------------------------------------------------------
# 2. Central `SolutionOverview_KRS` & `SolutionOverview_Debug_KRS` Solutions
# -----------------------------------------------------------------------------
def write_central_and_debug_solutions():
    c_sol_dir = os.path.join(KRS_DIR, CENTRAL_KB_ID, "solutions")
    d_sol_dir = os.path.join(KRS_DIR, DEBUG_KB_ID, "solutions")
    os.makedirs(c_sol_dir, exist_ok=True)
    os.makedirs(d_sol_dir, exist_ok=True)

    central_sols = {
        "SolutionOverviewLookupSource": (
            [
                "{",
                "\tSolutionOverviewLookupSource",
                "\t( DummyIn )",
                "\tSolLookupSrcOut",
                "\tPending",
                "}",
                "{",
                "\tCopyElement",
                "\tTargetSolName",
                "\tCopySolName",
                "\tTractable",
                "\tSolutionOverviewLookup",
                "\t( CopySolName )",
                "\tSolLookupSrcOut",
                "\tUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "DummyIn String DummyVal_SolutionOverviewLookupSource Unlimited Common",
                "TargetSolName String CalcCompute Unlimited Common",
                "CopySolName String Slot_CopySolName_SolutionOverviewLookupSource Unlimited Login",
                "SolLookupSrcOut String Slot_SolLookupSrcOut_SolutionOverviewLookupSource Unlimited Login",
            ],
        ),
        "SolutionOverviewLookup": (
            [
                "{",
                "\tSolutionOverviewLookup",
                "\t( TargetSolName )",
                "\tSolLookupOkCode",
                "\tPending",
                "}",
                "{",
                "\tSolutionCatalogEnum",
                "\t( AllTagSo )",
                "\tEnumOrdSo",
                "\tTractable",
                "\tUIntFromStream",
                "\t( ZeroTxtSo )",
                "\tIdx0So",
                "\tTraUntractable",
                "\tServiceOrderItemKeep",
                "\t( EnumOrdSo Idx0So )",
                "\tEnumOkSo",
                "\tTraUntractable",
                "\tSolutionOverviewResolveStep",
                "\t( TargetSolName )",
                "\tResolveCodeSo",
                "\tUntractable",
                "\tUIntAdd",
                "\t( EnumOkSo ResolveCodeSo )",
                "\tSolLookupOkCode",
                "\tTraUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "TargetSolName String Slot_TargetSolName_SoLookup Unlimited Login",
                "AllTagSo String all Unlimited Common",
                "ZeroTxtSo String 0 Unlimited Common",
                "EnumOrdSo String Slot_EnumOrdSo_SoLookup Unlimited Login",
                "Idx0So String Slot_Idx0So_SoLookup Unlimited Login",
                "EnumOkSo String Slot_EnumOkSo_SoLookup Unlimited Login",
                "ResolveCodeSo String Slot_ResolveCodeSo_SoLookup Unlimited Login",
                "SolLookupOkCode String Slot_SolLookupOkCode_SoLookup Unlimited Login",
            ],
        ),
        "SolutionOverviewResolveStep": (
            [
                "{",
                "\tSolutionOverviewResolveStep",
                "\t( TargetSolName )",
                "\tResolveCodeSo",
                "\tPending",
                "}",
                "{",
                "\tSolutionOverviewQuery",
                "\t( TargetSolName )",
                "\tQueryOrdSo",
                "\tTractable",
                "\tUIntFromStream",
                "\t( ZeroTxtSoR )",
                "\tIdx0SoR",
                "\tTraUntractable",
                "\tServiceOrderItemKeep",
                "\t( QueryOrdSo Idx0SoR )",
                "\tResolveCodeSo",
                "\tTraUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "TargetSolName String Slot_TargetSolName_SoResolve Unlimited Login",
                "ZeroTxtSoR String 0 Unlimited Common",
                "QueryOrdSo String Slot_QueryOrdSo_SoResolve Unlimited Login",
                "Idx0SoR String Slot_Idx0SoR_SoResolve Unlimited Login",
                "ResolveCodeSo String Slot_ResolveCodeSo_SoResolve Unlimited Login",
            ],
        ),
        "SolutionOverviewMaintainSource": (
            [
                "{",
                "\tSolutionOverviewMaintainSource",
                "\t( DummyIn )",
                "\tSolMaintainSrcOut",
                "\tPending",
                "}",
                "{",
                "\tCopyElement",
                "\tScopeTagSo",
                "\tCopyScopeSo",
                "\tTractable",
                "\tSolutionOverviewMaintain",
                "\t( CopyScopeSo )",
                "\tSolMaintainSrcOut",
                "\tUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "DummyIn String DummyVal_SolutionOverviewMaintainSource Unlimited Common",
                "ScopeTagSo String all Unlimited Common",
                "CopyScopeSo String Slot_CopyScopeSo_SolutionOverviewMaintainSource Unlimited Login",
                "SolMaintainSrcOut String Slot_SolMaintainSrcOut_SolutionOverviewMaintainSource Unlimited Login",
            ],
        ),
        "SolutionOverviewMaintain": (
            [
                "{",
                "\tSolutionOverviewMaintain",
                "\t( ScopeTagSo )",
                "\tSolMaintainOkCode",
                "\tPending",
                "}",
                "{",
                "\tCopyElement",
                "\tScopeTagSo",
                "\tScopeCopySo",
                "\tTractable",
                "\tSolutionOverviewAuditStep",
                "\t( ScopeCopySo )",
                "\tAuditCodeSo",
                "\tUntractable",
                "\tCopyElement",
                "\tAuditCodeSo",
                "\tSolMaintainOkCode",
                "\tTraUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "ScopeTagSo String Slot_ScopeTagSo_SoMaintain Unlimited Login",
                "ScopeCopySo String Slot_ScopeCopySo_SoMaintain Unlimited Login",
                "AuditCodeSo String Slot_AuditCodeSo_SoMaintain Unlimited Login",
                "SolMaintainOkCode String Slot_SolMaintainOkCode_SoMaintain Unlimited Login",
            ],
        ),
        "SolutionOverviewAuditStep": (
            [
                "{",
                "\tSolutionOverviewAuditStep",
                "\t( ScopeCopySo )",
                "\tSolAuditOkOut",
                "\tPending",
                "}",
                "{",
                "\tSolutionOverviewAudit",
                "\t( ScopeCopySo )",
                "\tRawSolAuditOrd",
                "\tTractable",
                "\tUIntFromStream",
                "\t( ZeroTxtSoA )",
                "\tIdx0SoA",
                "\tTraUntractable",
                "\tServiceOrderItemKeep",
                "\t( RawSolAuditOrd Idx0SoA )",
                "\tSolAuditOkOut",
                "\tTraUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "ScopeCopySo String Slot_ScopeCopySo_SoAuditStep Unlimited Login",
                "ZeroTxtSoA String 0 Unlimited Common",
                "RawSolAuditOrd String Slot_RawSolAuditOrd_SoAuditStep Unlimited Login",
                "Idx0SoA String Slot_Idx0SoA_SoAuditStep Unlimited Login",
                "SolAuditOkOut String Slot_SolAuditOkOut_SoAuditStep Unlimited Login",
            ],
        ),
    }

    for stem, (lan_l, pi_l) in central_sols.items():
        for target_d in (c_sol_dir, SOL_DIR):
            write_utf8(os.path.join(target_d, stem + ".lan"), "\n".join(lan_l) + "\n")
            write_utf8(os.path.join(target_d, stem + ".pi"), "\n".join(pi_l) + "\n")

    debug_sols = {
        "SolutionOverviewResolveStep_DbgReplace": (
            [
                "{",
                "\tSolutionOverviewResolveStep",
                "\t( TargetSolName )",
                "\tResolveCodeSo",
                "\tPending",
                "}",
                "{",
                "\tSolutionOverviewDebugSim",
                "\t( SimKeyS SimDefaultOut )",
                "\tResolveCodeSo",
                "\tTractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "Engine SuperIndex 2 Unlimited Common",
                "TargetSolName String Slot_TargetSolName_SolutionOverviewResolveStep_DbgReplace Unlimited Login",
                "ResolveCodeSo String Slot_ResolveCodeSo_SolutionOverviewResolveStep_DbgReplace Unlimited Login",
                "SimKeyS String SolutionOverviewResolveStep Unlimited Common",
                "SimDefaultOut UInt 10 Unlimited Common",
            ],
        ),
        "SolutionOverviewAuditStep_DbgReplace": (
            [
                "{",
                "\tSolutionOverviewAuditStep",
                "\t( ScopeCopySo )",
                "\tSolAuditOkOut",
                "\tPending",
                "}",
                "{",
                "\tSolutionOverviewDebugSim",
                "\t( SimKeyS SimDefaultOut )",
                "\tSolAuditOkOut",
                "\tTractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "Engine SuperIndex 2 Unlimited Common",
                "ScopeCopySo String Slot_ScopeCopySo_SolutionOverviewAuditStep_DbgReplace Unlimited Login",
                "SolAuditOkOut String Slot_SolAuditOkOut_SolutionOverviewAuditStep_DbgReplace Unlimited Login",
                "SimKeyS String SolutionOverviewAuditStep Unlimited Common",
                "SimDefaultOut UInt 20 Unlimited Common",
            ],
        ),
    }

    for stem, (lan_l, pi_l) in debug_sols.items():
        write_utf8(os.path.join(d_sol_dir, stem + ".lan"), "\n".join(lan_l) + "\n")
        write_utf8(os.path.join(d_sol_dir, stem + ".pi"), "\n".join(pi_l) + "\n")

    return list(central_sols.keys()), list(debug_sols.keys())


def pick_registry_instance_si(channels):
    if "SandboxDbgStubRouteTable" in channels:
        return CENTRAL_SCHEMA_SI["sov:registry:sandbox-dbg-route"][0]
    if "BranchFilterRegistry" in channels:
        return CENTRAL_SCHEMA_SI["sov:registry:branch-filter"][0]
    if "SolutionMatchInformationManagerDict" in channels:
        return CENTRAL_SCHEMA_SI["sov:registry:match-manager"][0]
    return CENTRAL_SCHEMA_SI["sov:registry:bootstrap-dict"][0]


def discover_all_kb_anchors(cat_entries):
    """Maps kbId -> (entry_uid, anchor_object_si) across static seeds + dynamic catalog KBs."""
    dirs = kda.parse_65558_dirs()
    ent_by_dir = {d: ent for ent, d in dirs.items()}
    for e in cat_entries:
        kid = e.get("kbId")
        uid = int((e.get("anchoring") or {}).get("anchorUid") or 0)
        if kid and uid and kid not in ent_by_dir:
            ent_by_dir[kid] = uid

    anchor_by_id = {}
    for dname, ent in ent_by_dir.items():
        best_si = 0
        if dname == "KRS_Base":
            best_si = 65540
        else:
            kb_p = os.path.join(KRS_DIR, dname)
            if os.path.isdir(kb_p):
                for si, _ in kda.iter_disk_objects(dname):
                    if si >= 0x10000 and (si & 0xFFFF) >= 4:
                        best_si = si
                        break
        anchor_by_id[dname] = (ent, best_si)
    return anchor_by_id


def build_conn_and_category_objects(
    offset,
    kb_id,
    kb_name,
    entry_uid,
    obj_count,
    intent_target_counts,
    script_target_counts,
    domain_tag,
    service_mode,
    exported_maps,
    owned_sols,
    in_scope_text,
    out_scope_text,
    delegated_to_dict,
    conn_si,
    cat_si,
):
    q_show = offset + 4
    conn_slots = {
        q_show: str_z("连接信息"),
        Q_STABLE_ID: str_z("ConnInfo"),
        Q_DISPLAY_ZH: str_z("连接信息"),
        Q_DOC: str_z(
            "连接信息：记录本知识库对外依赖的判定结果。槽 66170=意向性依赖类型、66171=脚本语言依赖类型，布尔质料 true 表示满足该依赖；缺槽即不满足。"
        ),
    }
    if intent_target_counts:
        conn_slots[T_INTENT_DEP] = b"\x01"
        conn_slots[Q_INTENT_TARGETS] = str_z(
            json.dumps({str(k): int(v) for k, v in sorted(intent_target_counts.items())}, ensure_ascii=False)
        )
    if script_target_counts:
        conn_slots[T_SCRIPT_DEP] = b"\x01"
        conn_slots[Q_SCRIPT_TARGETS] = str_z(
            json.dumps({str(k): int(v) for k, v in sorted(script_target_counts.items())}, ensure_ascii=False)
        )

    scope_obj = {
        "kbDir": kb_id,
        "kbName": kb_name,
        "entry": entry_uid,
        "offsetHex": f"0x{offset:06X}",
        "objectCount": obj_count,
        "coreTypes": ["解决方案实体类型", "解决方案概述类型", "解决方案脚本与手册类型"],
        "coreQualities": ["关联方案概述", "关联脚本与手册", "前置输入参数元素契约", "后置输出与收敛元素契约", "后置流图子任务拆分流程"],
        "summary": f"{kb_name}管辖私域段 0x{offset:06X}，承载 {obj_count} 个意向性对象，构建解决方案-方案概述-脚本与手册三元语义网络。",
    }
    services_obj = {
        "serviceMode": service_mode,
        "exportedMaps": list(exported_maps),
        "ownedSolutions": list(owned_sols),
        "acceptedTasks": list(owned_sols),
        "conceptTopics": [kb_name, kb_id, "解决方案概述", "前后置参数契约", "子任务拆分流程"] + list(exported_maps[:8]),
    }
    boundary_obj = {
        "inScope": in_scope_text,
        "outOfScope": out_scope_text,
        "delegatedTo": delegated_to_dict,
        "rejectRule": (
            "仅在 --sandbox 隔离调试引擎中响应子图替换请求；正式生产流图一律拒绝激活。"
            if domain_tag.startswith("dom.debug")
            else "凡不属于解决方案概述元网络及已登记解决方案范畴的请求，一律判定 OutOfScope(0)。"
        ),
    }
    doc_text = (
        f"【自身范畴认识】{kb_name}（{kb_id}，范畴域 {domain_tag}）：{in_scope_text} "
        f"供给模式={service_mode}，导出原语 {len(exported_maps)} 项，归档方案 {len(owned_sols)} 套。"
    )
    cat_slots = {
        q_show: str_z("范畴信息"),
        Q_CAT_DOMAIN: str_z(domain_tag),
        Q_CAT_SCOPE: str_z(json.dumps(scope_obj, ensure_ascii=False, separators=(",", ":"))),
        Q_CAT_SERVICES: str_z(json.dumps(services_obj, ensure_ascii=False, separators=(",", ":"))),
        Q_CAT_BOUNDARY: str_z(json.dumps(boundary_obj, ensure_ascii=False, separators=(",", ":"))),
        Q_CAT_VERIFIED: b"\x01",
        Q_STABLE_ID: str_z("CategoryInfo"),
        Q_DISPLAY_ZH: str_z("范畴信息"),
        Q_DOC: str_z(doc_text),
    }
    return (conn_si, conn_slots), (cat_si, cat_slots)


def build_triad_objects_for_solutions(offset, start_si, sol_records, kb_anchors, self_anchor_si):
    q_show = offset + 4
    t_sol = CENTRAL_SCHEMA_SI["sov:type:solution-entity"][0]
    t_ov = CENTRAL_SCHEMA_SI["sov:type:solution-overview"][0]
    t_scr = CENTRAL_SCHEMA_SI["sov:type:solution-script"][0]

    q_reg = CENTRAL_SCHEMA_SI["sov:q:registered-in-dict"][0]
    q_own_kb = CENTRAL_SCHEMA_SI["sov:q:owned-by-kb"][0]
    q_has_ov = CENTRAL_SCHEMA_SI["sov:q:has-overview"][0]
    q_ov_of = CENTRAL_SCHEMA_SI["sov:q:overview-of-solution"][0]
    q_doc_scr = CENTRAL_SCHEMA_SI["sov:q:documented-by-script"][0]
    q_scr_cov = CENTRAL_SCHEMA_SI["sov:q:script-covers-solution"][0]

    q_stem = CENTRAL_SCHEMA_SI["sov:q:solution-stem"][0]
    q_role = CENTRAL_SCHEMA_SI["sov:q:solution-role"][0]
    q_rch = CENTRAL_SCHEMA_SI["sov:q:registry-channels"][0]
    q_own_id = CENTRAL_SCHEMA_SI["sov:q:owner-kb-id"][0]
    q_psig = CENTRAL_SCHEMA_SI["sov:q:pre-signature"][0]
    q_inel = CENTRAL_SCHEMA_SI["sov:q:input-elements"][0]
    q_outel = CENTRAL_SCHEMA_SI["sov:q:output-elements"][0]
    q_sum = CENTRAL_SCHEMA_SI["sov:q:task-summary"][0]
    q_dec = CENTRAL_SCHEMA_SI["sov:q:decomposition-flow"][0]
    q_maps = CENTRAL_SCHEMA_SI["sov:q:atomic-maps"][0]
    q_subs = CENTRAL_SCHEMA_SI["sov:q:sub-solutions"][0]
    q_dbg = CENTRAL_SCHEMA_SI["sov:q:dbg-replace-stem"][0]
    q_lanp = CENTRAL_SCHEMA_SI["sov:q:lan-path"][0]
    q_pip = CENTRAL_SCHEMA_SI["sov:q:pi-path"][0]
    q_manp = CENTRAL_SCHEMA_SI["sov:q:manual-path"][0]
    q_mant = CENTRAL_SCHEMA_SI["sov:q:manual-title"][0]
    q_arcsi = CENTRAL_SCHEMA_SI["sov:q:archive-root-si"][0]

    cur = start_si
    objs = []
    triad_index = []
    intent_ref_counts = collections.Counter()

    for rec in sorted(sol_records, key=lambda r: r["name"].lower()):
        si_sol, si_ov, si_scr = cur, cur + 1, cur + 2
        cur += 3
        nm = rec["name"]
        reg_si = pick_registry_instance_si(rec["registry_channels"])
        owner_id = rec["owner_kb"]
        if owner_id == CENTRAL_KB_ID:
            own_ent, own_anc_si = 0, self_anchor_si
        elif owner_id == DEBUG_KB_ID:
            own_ent, own_anc_si = 0, 0
        else:
            own_ent, own_anc_si = kb_anchors.get(owner_id, (0, 0))

        sol_slots = {
            q_show: str_z(f"方案·{nm}"),
            Q_OF_TYPE: si_bytes(t_sol),
            Q_STABLE_ID: str_z(f"sov:sol:{nm}"),
            Q_DISPLAY_ZH: str_z(f"{nm}（{rec['title']}）"),
            Q_DOC: str_z(f"平台在册解决方案 {nm}（角色：{rec['solution_role']}，归属：{owner_id}）。"),
            q_reg: si_bytes(reg_si),
            q_has_ov: si_bytes(si_ov),
            q_doc_scr: si_bytes(si_scr),
            q_stem: str_z(nm),
            q_role: str_z(rec["solution_role"]),
            q_rch: str_z(rec["registry_channels"]),
            q_own_id: str_z(owner_id),
        }
        if own_anc_si > 0:
            sol_slots[q_own_kb] = si_bytes(own_anc_si)
            if own_ent > 0 and owner_id != CENTRAL_KB_ID:
                intent_ref_counts[own_ent] += 1
        if rec["archive_root_si"] > 0:
            sol_slots[q_arcsi] = si_bytes(rec["archive_root_si"])

        ov_slots = {
            q_show: str_z(f"方案概述·{nm}"),
            Q_OF_TYPE: si_bytes(t_ov),
            Q_STABLE_ID: str_z(f"sov:ov:{nm}"),
            Q_DISPLAY_ZH: str_z(rec["title"]),
            Q_DOC: str_z(rec["task_summary"]),
            q_ov_of: si_bytes(si_sol),
            q_doc_scr: si_bytes(si_scr),
            q_psig: str_z(rec["pre_signature"]),
            q_inel: str_z(rec["input_elements"]),
            q_outel: str_z(rec["output_elements"]),
            q_sum: str_z(rec["task_summary"]),
            q_dec: str_z(rec["decomposition_flow"]),
            q_maps: str_z(rec["atomic_maps"]),
            q_subs: str_z(rec["sub_solutions"]),
            q_dbg: str_z(rec["dbg_replace_stem"]),
        }

        scr_slots = {
            q_show: str_z(f"脚本手册·{nm}"),
            Q_OF_TYPE: si_bytes(t_scr),
            Q_STABLE_ID: str_z(f"sov:doc:{nm}"),
            Q_DISPLAY_ZH: str_z(f"{nm} 脚本与手册"),
            Q_DOC: str_z(f"脚本路径：{rec['lan_path']} ｜ 归属手册：{rec['manual_path']}"),
            q_scr_cov: si_bytes(si_sol),
            q_lanp: str_z(rec["lan_path"]),
            q_pip: str_z(rec["pi_path"]),
            q_manp: str_z(rec["manual_path"]),
            q_mant: str_z(rec["manual_title"]),
        }
        if rec["archive_root_si"] > 0:
            scr_slots[q_arcsi] = si_bytes(rec["archive_root_si"])

        objs.extend([(si_sol, sol_slots), (si_ov, ov_slots), (si_scr, scr_slots)])
        triad_index.append((nm, si_sol, si_ov, si_scr, reg_si, own_anc_si))

    return objs, triad_index, cur, intent_ref_counts


def spawn_isolated_daemon(work_root, include_solution_overview=False):
    os.makedirs(os.path.join(work_root, "x64", "Release"), exist_ok=True)
    os.makedirs(os.path.join(work_root, "x64", "Debug"), exist_ok=True)
    shutil.copy2(
        os.path.join(ROOT, "x64", "Release", "Service_Base.exe"),
        os.path.join(work_root, "x64", "Release", "Service_Base.exe"),
    )
    for fn in os.listdir(os.path.join(ROOT, "x64", "Debug")):
        if fn.lower().endswith(".dll"):
            shutil.copy2(
                os.path.join(ROOT, "x64", "Debug", fn),
                os.path.join(work_root, "x64", "Debug", fn),
            )
    os.makedirs(os.path.join(work_root, "KRS", "Data"), exist_ok=True)
    os.makedirs(os.path.join(work_root, "Doc"), exist_ok=True)
    doc_md_junc = os.path.join(work_root, "Doc", "MD")
    subprocess.run(
        ["cmd", "/c", "mklink", "/J", doc_md_junc, DOC_MD_DIR],
        check=True,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    )
    proj_doc_src = os.path.join(ROOT, "Doc", "项目资料")
    if os.path.isdir(proj_doc_src):
        shutil.copytree(proj_doc_src, os.path.join(work_root, "Doc", "项目资料"))

    cat = json.load(open(REG_PATH, encoding="utf-8"))
    selected_entries = []
    # Copy ALL KRS/*_KRS directories onto work_root/KRS so solution.overview.list sees 100% of solutions & manuals!
    for fn in os.listdir(KRS_DIR):
        full_d = os.path.join(KRS_DIR, fn)
        if not os.path.isdir(full_d) or fn in ("Data", "Service_Exchange", "_snapshots"):
            continue
        if not include_solution_overview and fn in (CENTRAL_KB_ID, DEBUG_KB_ID):
            continue
        shutil.copytree(full_d, os.path.join(work_root, "KRS", fn))

    for e in cat["entries"]:
        kid = e.get("kbId", "")
        if include_solution_overview:
            if kid in (CENTRAL_KB_ID, DEBUG_KB_ID) or e.get("isSeed") or (e.get("artifact") or {}).get("hasDll"):
                selected_entries.append(e)
        else:
            if e.get("isSeed") or (e.get("artifact") or {}).get("hasDll"):
                selected_entries.append(e)

    shutil.copytree(SOL_DIR, os.path.join(work_root, "KRS", "Data", "KRS_Solution"))
    write_utf8(
        os.path.join(work_root, "KRS", "Data", "KB_Registry", "kb_catalog.json"),
        json.dumps({"schemaVersion": 1, "entries": selected_entries}, ensure_ascii=False, indent=2) + "\n",
    )
    exch = os.path.join(work_root, "KRS", "Service_Exchange")
    os.makedirs(os.path.join(exch, "requests"), exist_ok=True)
    os.makedirs(os.path.join(exch, "responses"), exist_ok=True)
    write_utf8(os.path.join(exch, "allow_post.txt"), "*\n")

    exe = os.path.join(work_root, "x64", "Release", "Service_Base.exe")
    logf = open(os.path.join(work_root, "daemon.log"), "wb")
    env = dict(os.environ, QI_GUI_HEADLESS="1", QA_ALLOW_ALL_POST="1")
    proc = subprocess.Popen(
        [exe, "--daemon", "--sandbox"],
        cwd=os.path.dirname(exe),
        env=env,
        stdout=logf,
        stderr=subprocess.STDOUT,
    )
    return proc, logf, exch, doc_md_junc


def write_solution_overview_manual(kb_dir, sol_records, triad_index, owned_sols):
    lines = [
        f"# {CENTRAL_KB_NAME}（`{CENTRAL_KB_ID}`）意向性对象手册",
        "",
        f"- **私域超索引基址**：`0x{CENTRAL_OFFSET:06X}`（`{CENTRAL_OFFSET}`）",
        f"- **收录全平台解决方案三元组数量**：**{len(sol_records)}** 套（共 {len(sol_records) * 3} 个「解决方案—方案概述—脚本手册」意向性对象）",
        f"- **归档自举解决方案**：{', '.join(f'`{s}`' for s in owned_sols)}",
        "",
        "## 1. 意向性网络结构（「解决方案 ↔ 方案概述 ↔ 脚本与手册」）",
        "",
        "1. **解决方案实体（`sov:sol:<Stem>`）**：记录方案标识名、角色分类（`Source` / `Replace` / `BranchFilter` / `Poster` / `DbgReplace` / `Case`）、所登记的四大解决方案字典实例链接（`sov:q:registered-in-dict`）、归属知识库跨库锚点（`sov:q:owned-by-kb`）与归档根对象超索引（`sov:q:archive-root-si`），并通过 `sov:q:has-overview` 指向方案概述实体。",
        "2. **解决方案概述实体（`sov:ov:<Stem>`）**：记录前置匹配问题签名、前置输入参数元素契约（含 `.pi` 类型与 `Common`/`Login` 生命周期）、后置输出收敛契约、任务概述、后置图逐层串并行拆分流程、调用的可执行原子映射（`sov:q:atomic-maps`）以及派生的启发性子任务（`sov:q:sub-solutions`）与沙盒替换桩（`sov:q:dbg-replace-stem`）。",
        "3. **脚本与手册实体（`sov:doc:<Stem>`）**：记录 `.lan` 问答流图路径、`.pi` 参数表路径及归属知识库《意向性对象手册.md》路径，并通过 `sov:q:script-covers-solution` 闭环回指解决方案实体。",
        "",
        "## 2. 解决方案—概述—脚本超索引总表（前 200 项摘录）",
        "",
        "| # | 方案标识名 | 角色 | 归属知识库 | 方案SI → 概述SI → 脚本SI | 核心任务与子任务拆分概述 |",
        "|---|---|---|---|---|---|",
    ]
    by_low = {r["name"].lower(): r for r in sol_records}
    for idx, (nm, s_sol, s_ov, s_scr, _, _) in enumerate(triad_index[:200], 1):
        r = by_low[nm.lower()]
        sum_short = r["task_summary"].replace("|", "\\|").replace("\n", " ")
        if len(sum_short) > 74:
            sum_short = sum_short[:72] + "…"
        lines.append(
            f"| {idx} | `{nm}` | `{r['solution_role']}` | `{r['owner_kb']}` "
            f"| `{s_sol}` → `{s_ov}` → `{s_scr}` | {sum_short} |"
        )
    if len(triad_index) > 200:
        lines.append(
            f"| … | 其余 {len(triad_index) - 200} 套方案 | 完整三元组均持久化于同目录 `merged.txt` | — | — | 可通过 `SolutionOverviewQuery` 或前端流图节点 `[概述]` 按钮实时查看 |"
        )
    lines.append("")
    write_utf8(os.path.join(kb_dir, "意向性对象手册.md"), "\n".join(lines))


def make_catalog_entry(
    kb_id,
    name,
    uid,
    offset,
    depends,
    depend_ids,
    has_solutions,
    load_profile,
    sha,
    domain,
    summary,
    keywords,
    has_dll=False,
    dll_path="",
    prev_version_info=None,
):
    vi = dict(prev_version_info) if isinstance(prev_version_info, dict) else {}
    vi.setdefault("rev", 2)
    vi.setdefault("semver", "1.1.0")
    vi["manifestSha256"] = sha
    vi.setdefault("originChannel", "local")
    return {
        "kbId": kb_id,
        "name": name,
        "isSeed": False,
        "autoMount": True,
        "anchoring": {
            "anchorUid": int(uid),
            "isiOffset": f"0x{offset:06X}",
            "dictSI": int(offset + 3),
        },
        "artifact": {
            "storageKind": "merged",
            "localFolder": f"..\\..\\KRS\\{kb_id}",
            "relativeEntry": "merged.txt",
            "hasDll": bool(has_dll),
            "dllPath": dll_path if has_dll else "",
            "hasSolutions": bool(has_solutions),
            "hasBranchFilters": False,
            "isLocalized": True,
            "loadProfile": load_profile,
        },
        "dependencies": {
            "depends": [int(x) for x in depends],
            "dependKBIds": list(depend_ids),
        },
        "versionInfo": vi,
        "evalProfile": {
            "domain": domain,
            "summary": summary,
            "keywordsText": keywords,
        },
    }


def update_dbg_cases_all_json():
    new_cases = [
        {
            "id": "solov_lookup_split",
            "owner": DEBUG_KB_ID,
            "targetKb": CENTRAL_KB_ID,
            "name": "SolutionOverviewLookupSource",
            "stem": "SolutionOverviewLookupSource",
            "rounds": 160,
            "args": {},
            "stubs": {
                "SolutionOverviewResolveStep": {
                    "stem": "SolutionOverviewResolveStep_DbgReplace",
                    "out": 10,
                }
            },
            "expect": {"SolLookupSrcOut": 11},
            "expectStubs": ["SolutionOverviewResolveStep"],
            "note": "检验解决方案概述知识库 SolutionOverviewLookup 枚举全量方案名录后拆分为 SolutionOverviewResolveStep 三元溯源子任务并汇聚（1+10=11）。",
        },
        {
            "id": "solov_maintain_split",
            "owner": DEBUG_KB_ID,
            "targetKb": CENTRAL_KB_ID,
            "name": "SolutionOverviewMaintainSource",
            "stem": "SolutionOverviewMaintainSource",
            "rounds": 160,
            "args": {},
            "stubs": {
                "SolutionOverviewAuditStep": {
                    "stem": "SolutionOverviewAuditStep_DbgReplace",
                    "out": 20,
                }
            },
            "expect": {"SolMaintainSrcOut": 20},
            "expectStubs": ["SolutionOverviewAuditStep"],
            "note": "检验解决方案概述知识库 SolutionOverviewMaintain 拆分为 SolutionOverviewAuditStep 全量解决方案概述与脚本手册完备性审计子任务并收敛。",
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
            if c.get("debugKB") != DEBUG_KB_ID and c.get("owner") != DEBUG_KB_ID
        ]
        cases.extend(new_cases)
        doc["cases"] = cases
        doc["count"] = len(cases)
        write_utf8(cases_path, json.dumps(doc, ensure_ascii=False, indent=2) + "\n")


def run_live_audit_check():
    import svc

    work_root = os.path.join(tempfile.gettempdir(), f"qa_sol_ov_audit_{os.getpid()}")
    if os.path.isdir(work_root):
        shutil.rmtree(work_root, ignore_errors=True)
    proc, logf, exch, doc_md_junc = spawn_isolated_daemon(work_root, include_solution_overview=True)
    old_reqd, old_rspd = svc.REQD, svc.RSPD
    prev_exch = os.environ.get("SVC_EXCHANGE_DIR")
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
        assert ready, "Audit daemon failed to start"

        ok_a, pay_a = svc.call("solution.overview.audit", {"scope": "all"}, timeout=30, quiet=True)
        assert ok_a, f"solution.overview.audit failed: {pay_a}"
        aud = epi.to_py(pay_a)
        log(
            f"[LIVE-AUDIT] ok={aud.get('ok')} totalCatalogSolutions={aud.get('totalCatalogSolutions')} "
            f"coveredInIntentionality={aud.get('coveredInIntentionality')} "
            f"coveredScriptOnDisk={aud.get('coveredScriptOnDisk')} "
            f"coveredManualOnDisk={aud.get('coveredManualOnDisk')} "
            f"missing={aud.get('missingOverviewCount')} "
            f"brokenScript={aud.get('brokenScriptCount')} brokenManual={aud.get('brokenManualCount')}"
        )
        assert int(aud.get("ok") or 0) == 1, f"Live solution.overview.audit did not pass 100%: {aud}"

        for probe_stem in ["CalcCompute", "CalcIntAdd", "BootstrapInspireLoop", "SolutionOverviewLookup"]:
            ok_g, pay_g = svc.call("solution.overview.get", {"name": probe_stem}, timeout=15, quiet=True)
            assert ok_g, f"solution.overview.get({probe_stem}) failed"
            g_py = epi.to_py(pay_g)
            assert int(g_py.get("foundInIntentionality") or 0) == 1, f"{probe_stem} missing in intentionality: {g_py}"
            log(
                f"  [SAMPLE] {g_py['name']:24s} role={g_py['solutionRole']:12s} owner={g_py['ownerKBId']:20s} "
                f"SI=({g_py['solutionEntitySI']}->{g_py['overviewEntitySI']}->{g_py['scriptEntitySI']})"
            )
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


def cmd_build_all(_args):
    import svc

    # 1) Write `.lan/.pi` solutions for SolutionOverview_KRS and SolutionOverview_Debug_KRS FIRST
    #    so they are discovered by `solution.overview.list` and 100% covered by triads!
    central_sol_stems, debug_sol_stems = write_central_and_debug_solutions()

    # Create placeholder manuals for SolutionOverview_KRS & SolutionOverview_Debug_KRS before owner scan
    os.makedirs(os.path.join(KRS_DIR, CENTRAL_KB_ID), exist_ok=True)
    os.makedirs(os.path.join(KRS_DIR, DEBUG_KB_ID), exist_ok=True)
    for d_id, d_nm in [(CENTRAL_KB_ID, CENTRAL_KB_NAME), (DEBUG_KB_ID, DEBUG_KB_NAME)]:
        mp = os.path.join(KRS_DIR, d_id, "意向性对象手册.md")
        if not os.path.isfile(mp):
            write_utf8(mp, f"# {d_nm}（`{d_id}`）意向性对象手册\n")

    # Load known registered C++ maps from map-overviews.json
    map_ov_json = os.path.join(ROOT, "前端网页", "app", "data", "map-overviews.json")
    known_maps = set()
    if os.path.isfile(map_ov_json):
        known_maps = set((json.load(open(map_ov_json, encoding="utf-8")).get("maps") or {}).keys())
    known_maps.update(
        {
            "SolutionCatalogEnum",
            "SolutionOverviewQuery",
            "SolutionOverviewSync",
            "SolutionOverviewAudit",
            "SolutionOverviewDebugSim",
        }
    )

    bf_by_filter, bf_by_prob = parse_branch_filters()
    node_owners = query_node_solution_owners()

    # 2) Boot isolated builder daemon to enumerate live solution catalog AND archive the 6 + 2 solutions
    work_root = os.path.join(tempfile.gettempdir(), f"qa_sol_ov_builder_{os.getpid()}")
    if os.path.isdir(work_root):
        shutil.rmtree(work_root, ignore_errors=True)
    proc, logf, exch, doc_md_junc = spawn_isolated_daemon(work_root, include_solution_overview=True)
    old_reqd, old_rspd = svc.REQD, svc.RSPD
    prev_exch = os.environ.get("SVC_EXCHANGE_DIR")
    central_arch_scatter = {}
    debug_arch_scatter = {}
    central_arch_roots = {}
    debug_arch_roots = {}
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
        assert ready, "Builder daemon failed to start"

        ok_ls, pay_ls = svc.call("solution.overview.list", {"role": "all"}, timeout=30, quiet=True)
        assert ok_ls, f"solution.overview.list failed: {pay_ls}"
        live_items = epi.to_py(pay_ls).get("items") or []
        log(f"[LIVE-ENUM] Kernel SolutionOverviewEnumCatalog returned {len(live_items)} unique solutions!")

        archived_dirs = {}
        for kb_id, kb_nm, kb_off, stems, root_dict in [
            (CENTRAL_KB_ID, CENTRAL_KB_NAME, CENTRAL_OFFSET, central_sol_stems, central_arch_roots),
            (DEBUG_KB_ID, DEBUG_KB_NAME, DEBUG_OFFSET, debug_sol_stems, debug_arch_roots),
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
                ar_py = epi.to_py(pay_ar)
                if isinstance(ar_py, dict) and ar_py.get("rootSI"):
                    root_dict[st.lower()] = int(ar_py["rootSI"])
            archived_dirs[kb_id] = b_kb_dir

        for kb_id, target_dict in [(CENTRAL_KB_ID, central_arch_scatter), (DEBUG_KB_ID, debug_arch_scatter)]:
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

    # 3) Resolve catalog metadata & synthesize semantic records for 100% of solutions
    cat_doc = json.load(open(REG_PATH, encoding="utf-8"))
    old_entries = [
        e for e in cat_doc["entries"] if e.get("kbId") not in (CENTRAL_KB_ID, DEBUG_KB_ID)
    ]
    existing_uid_by_id = {
        e.get("kbId"): int((e.get("anchoring") or {}).get("anchorUid") or 0)
        for e in cat_doc["entries"]
        if e.get("kbId")
    }
    used_uids = {int((e.get("anchoring") or {}).get("anchorUid") or 0) for e in old_entries}

    central_uid = existing_uid_by_id.get(CENTRAL_KB_ID) or CENTRAL_DEFAULT_UID
    if central_uid in used_uids:
        central_uid = max(used_uids) + 1
    used_uids.add(central_uid)

    debug_uid = existing_uid_by_id.get(DEBUG_KB_ID) or DEBUG_DEFAULT_UID
    if debug_uid in used_uids:
        debug_uid = max(used_uids) + 1
    used_uids.add(debug_uid)

    cat_by_id = {"KRS_Base": {"name": "系统内核知识库"}}
    for uid_s, dname in kda.parse_65558_dirs().items():
        if dname not in cat_by_id:
            cat_by_id[dname] = {"name": dname}
    for e in old_entries:
        cat_by_id[e["kbId"]] = e
    cat_by_id[CENTRAL_KB_ID] = {"name": CENTRAL_KB_NAME}
    cat_by_id[DEBUG_KB_ID] = {"name": DEBUG_KB_NAME}

    for st_low, rsi in central_arch_roots.items():
        node_owners[st_low] = {"kbId": CENTRAL_KB_ID, "kbName": CENTRAL_KB_NAME, "si": rsi}
    for st_low, rsi in debug_arch_roots.items():
        node_owners[st_low] = {"kbId": DEBUG_KB_ID, "kbName": DEBUG_KB_NAME, "si": rsi}

    all_lower_to_stem = {it["name"].lower(): it["name"] for it in live_items}
    sol_records = []
    role_counts = collections.Counter()
    for it in live_items:
        rec = synthesize_solution_record(
            it, known_maps, bf_by_filter, bf_by_prob, all_lower_to_stem, node_owners, cat_by_id
        )
        sol_records.append(rec)
        role_counts[rec["solution_role"]] += 1

    log(f"[SYNTH] Synthesized {len(sol_records)} solution overview records: {dict(role_counts)}")

    # 4) Build `SolutionOverview_KRS` (`0x7B0000`) merged.txt
    kb_anchors = discover_all_kb_anchors(old_entries)
    svc_ent, svc_anc = kb_anchors.get("Service_KRS", (65623, 0))
    cat_ent, cat_anc = kb_anchors.get("CategoryService_KRS", (66231, 0))
    mov_ent, mov_anc = kb_anchors.get("MapOverview_KRS", (68100, 0x5F0006))

    c_dir = os.path.join(KRS_DIR, CENTRAL_KB_ID)
    os.makedirs(c_dir, exist_ok=True)
    c_extra = []
    q_c_show = CENTRAL_OFFSET + 4
    for sid, (si_u, zh_nm, doc_s) in CENTRAL_SCHEMA_SI.items():
        slots = {
            q_c_show: str_z(zh_nm),
            Q_STABLE_ID: str_z(sid),
            Q_DISPLAY_ZH: str_z(zh_nm),
            Q_DOC: str_z(doc_s),
        }
        if sid.startswith("sov:registry:"):
            slots[Q_OF_TYPE] = si_bytes(CENTRAL_SCHEMA_SI["sov:type:solution-registry"][0])
        c_extra.append((si_u, slots))

    self_anchor_si = CENTRAL_OFFSET + 37
    anchor_slots = {
        q_c_show: str_z("宿主服务与映射概述协同锚点"),
        Q_STABLE_ID: str_z("sov:anchor:service-mapoverview"),
        Q_DISPLAY_ZH: str_z("宿主服务与映射概述协同锚点"),
        Q_DOC: str_z("显式锚定 Service_KRS、CategoryService_KRS 与 MapOverview_KRS 上游能力对象。"),
    }
    if svc_anc:
        anchor_slots[CENTRAL_SCHEMA_SI["sov:q:owned-by-kb"][0]] = si_bytes(svc_anc)
    if cat_anc:
        anchor_slots[CENTRAL_OFFSET + 2] = si_bytes(cat_anc)
    if mov_anc:
        anchor_slots[CENTRAL_SCHEMA_SI["sov:q:registered-in-dict"][0]] = si_bytes(mov_anc)
    c_extra.append((self_anchor_si, anchor_slots))

    max_c_arch = max(central_arch_scatter.keys()) if central_arch_scatter else (CENTRAL_OFFSET + 200)
    triad_start = max(max_c_arch + 1, CENTRAL_OFFSET + 0x400)
    triad_objs, triad_idx, c_after, triad_intent_refs = build_triad_objects_for_solutions(
        CENTRAL_OFFSET, triad_start, sol_records, kb_anchors, self_anchor_si
    )
    c_extra.extend(triad_objs)

    intent_counts = collections.Counter(triad_intent_refs)
    if svc_ent:
        intent_counts[svc_ent] += 1
    if cat_ent:
        intent_counts[cat_ent] += 1
    if mov_ent:
        intent_counts[mov_ent] += 1

    c_conn_obj, c_cat_obj = build_conn_and_category_objects(
        CENTRAL_OFFSET,
        CENTRAL_KB_ID,
        CENTRAL_KB_NAME,
        central_uid,
        6 + len(c_extra) + len(central_arch_scatter) + 2,
        intent_target_counts=dict(intent_counts),
        script_target_counts={2: 2, svc_ent: 2, 65595: 1},
        domain_tag="dom.service|解决方案注册字典内省与概述元网络|primitive+solution",
        service_mode="PrimitiveAndSolution",
        exported_maps=["SolutionCatalogEnum", "SolutionOverviewQuery", "SolutionOverviewSync", "SolutionOverviewAudit"],
        owned_sols=central_sol_stems,
        in_scope_text=(
            f"定义四大内核解决方案注册字典实例及『解决方案—方案概述—脚本与手册』三元关系词表，"
            f"收录全平台 {len(sol_records)} 套解决方案的前后置参数元素契约、任务概述与分层子任务拆分流程。"
        ),
        out_scope_text="不替代各业务知识库自身的解决方案执行实现；原子映射级契约委托 MapOverview_KRS 协同展示。",
        delegated_to_dict={
            "Service_KRS": "服务知识库：提供 SolutionOverview* 底层自省与 TLV 服务交换原语",
            "MapOverview_KRS": "映射概述知识库：提供后置图中所调用原子映射的逐槽元素契约与手册溯源",
            "CategoryService_KRS": "范畴服务知识库：知识库范畴边界核定协同",
        },
        conn_si=c_after,
        cat_si=c_after + 1,
    )
    c_extra.extend([c_conn_obj, c_cat_obj])

    c_base_recs, _ = build_clean_merged_kb_records(CENTRAL_OFFSET, c_extra)
    c_map_raw = {kme.si_to_uint(s): b for s, b in c_base_recs}
    for asi, abody in central_arch_scatter.items():
        c_map_raw[asi] = abody
    c_max_si = max(c_map_raw.keys())
    c_map_raw[CENTRAL_OFFSET + 1] = encode_object_body(
        {
            CENTRAL_OFFSET + 2: struct.pack("<I", 1)
            + len_prefixed(si_bytes(CENTRAL_OFFSET + 1))
            + len_prefixed(si_bytes(CENTRAL_OFFSET + 0))
            + len_prefixed(si_bytes(c_max_si)),
            CENTRAL_OFFSET + 4: str_z("占用区间记录"),
        }
    )
    c_map_raw[CENTRAL_OFFSET + 3] = encode_object_body(
        {
            CENTRAL_OFFSET + 2: struct.pack("<I", 1)
            + len_prefixed(si_bytes(CENTRAL_OFFSET + 0))
            + len_prefixed(si_bytes(c_max_si)),
            CENTRAL_OFFSET + 4: str_z("信息链记录"),
        }
    )
    kme.write_records(
        os.path.join(c_dir, "merged.txt"),
        [(si_bytes(k), c_map_raw[k]) for k in sorted(c_map_raw.keys())],
    )
    write_utf8(os.path.join(c_dir, "_version.txt"), "version=1.0.0\n")
    write_solution_overview_manual(c_dir, sol_records, triad_idx, central_sol_stems)

    # 5) Build `SolutionOverview_Debug_KRS` (`0x7C0000`) merged.txt
    d_dir = os.path.join(KRS_DIR, DEBUG_KB_ID)
    os.makedirs(d_dir, exist_ok=True)
    sbx_dbg_ent, sbx_dbg_anc = kb_anchors.get("SandboxDebug_KRS", (66121, 0))
    max_d_arch = max(debug_arch_scatter.keys()) if debug_arch_scatter else (DEBUG_OFFSET + 80)
    d_cur = max(max_d_arch + 1, DEBUG_OFFSET + 100)
    d_extra = [
        (
            DEBUG_OFFSET + 6,
            {
                DEBUG_OFFSET + 4: str_z("解决方案概述沙盒替换锚点"),
                Q_STABLE_ID: str_z("sovdbg:anchor:targets"),
                Q_DISPLAY_ZH: str_z("解决方案概述沙盒替换锚点"),
                Q_DOC: str_z("锚定 SolutionOverview_KRS 与 SandboxDebug_KRS 以验证父子拆分子图替换。"),
                CENTRAL_SCHEMA_SI["sov:q:registered-in-dict"][0]: si_bytes(
                    CENTRAL_SCHEMA_SI["sov:registry:sandbox-dbg-route"][0]
                ),
                CENTRAL_SCHEMA_SI["sov:q:owned-by-kb"][0]: si_bytes(sbx_dbg_anc or self_anchor_si),
            },
        )
    ]
    d_conn, d_cat = build_conn_and_category_objects(
        DEBUG_OFFSET,
        DEBUG_KB_ID,
        DEBUG_KB_NAME,
        debug_uid,
        6 + len(d_extra) + len(debug_arch_scatter) + 2,
        intent_target_counts={central_uid: 1, sbx_dbg_ent: 1},
        script_target_counts={2: 2, central_uid: 2, sbx_dbg_ent: 2},
        domain_tag="dom.debug|解决方案概述子图替换检验|debug_sim",
        service_mode="DebugSimulation",
        exported_maps=["SolutionOverviewDebugSim"],
        owned_sols=debug_sol_stems,
        in_scope_text="在隔离沙盒中提供 SolutionOverviewResolveStep_DbgReplace 与 SolutionOverviewAuditStep_DbgReplace，检验 SolutionOverviewLookup 与 SolutionOverviewMaintain 父方案拆分正确性。",
        out_scope_text="不参与正式生产问答流图匹配。",
        delegated_to_dict={
            CENTRAL_KB_ID: f"{CENTRAL_KB_NAME}：提供被测父方案与解决方案概述契约",
            "SandboxDebug_KRS": "沙盒调试知识库：驱动子图替换与模拟计数校验",
        },
        conn_si=d_cur,
        cat_si=d_cur + 1,
    )
    d_extra.extend([d_conn, d_cat])
    d_base_recs, _ = build_clean_merged_kb_records(DEBUG_OFFSET, d_extra)
    d_map_raw = {kme.si_to_uint(s): b for s, b in d_base_recs}
    for asi, abody in debug_arch_scatter.items():
        d_map_raw[asi] = abody
    d_max_si = max(d_map_raw.keys())
    d_map_raw[DEBUG_OFFSET + 1] = encode_object_body(
        {
            DEBUG_OFFSET + 2: struct.pack("<I", 1)
            + len_prefixed(si_bytes(DEBUG_OFFSET + 1))
            + len_prefixed(si_bytes(DEBUG_OFFSET + 0))
            + len_prefixed(si_bytes(d_max_si)),
            DEBUG_OFFSET + 4: str_z("占用区间记录"),
        }
    )
    d_map_raw[DEBUG_OFFSET + 3] = encode_object_body(
        {
            DEBUG_OFFSET + 2: struct.pack("<I", 1)
            + len_prefixed(si_bytes(DEBUG_OFFSET + 0))
            + len_prefixed(si_bytes(d_max_si)),
            DEBUG_OFFSET + 4: str_z("信息链记录"),
        }
    )
    kme.write_records(
        os.path.join(d_dir, "merged.txt"),
        [(si_bytes(k), d_map_raw[k]) for k in sorted(d_map_raw.keys())],
    )
    write_utf8(os.path.join(d_dir, "_version.txt"), "version=1.0.0\n")
    write_utf8(
        os.path.join(d_dir, "意向性对象手册.md"),
        "\n".join(
            [
                f"# {DEBUG_KB_NAME}（`{DEBUG_KB_ID}`）意向性对象手册",
                "",
                f"- **私域超索引基址**：`0x{DEBUG_OFFSET:06X}`",
                f"- **依赖知识库**：`{CENTRAL_KB_ID}`、`SandboxDebug_KRS`",
                f"- **归档调试替换方案**：`SolutionOverviewResolveStep_DbgReplace`、`SolutionOverviewAuditStep_DbgReplace`",
                f"- **专属模拟原语**：`SolutionOverviewDebugSim`",
                "",
            ]
        ),
    )

    # 6) Update `kb_catalog.json`, `kb_conninfo_truth.json`, `dbg_cases.all.json`, and `前端网页/app/data/solution-overviews.json`
    prev_vi_by_id = {
        e.get("kbId"): dict(e.get("versionInfo") or {})
        for e in cat_doc["entries"]
        if e.get("kbId") in (CENTRAL_KB_ID, DEBUG_KB_ID)
    }
    c_sha = pub.compute_dir_manifest_sha256(c_dir)
    d_sha = pub.compute_dir_manifest_sha256(d_dir)
    new_entries = [
        make_catalog_entry(
            CENTRAL_KB_ID,
            CENTRAL_KB_NAME,
            central_uid,
            CENTRAL_OFFSET,
            depends=[65595, 65618, 65623, 65638, 65633, 66231, mov_ent],
            depend_ids=[
                "Bootstrap_KRS",
                "Constant_KRS",
                "Service_KRS",
                "Assist_KRS",
                "Workshop_KRS",
                "CategoryService_KRS",
                "MapOverview_KRS",
            ],
            has_solutions=True,
            load_profile="FullFeatured",
            sha=c_sha,
            domain="dom.service",
            summary=f"{CENTRAL_KB_NAME}：构建全平台 {len(sol_records)} 套解决方案的『方案实体-方案概述-脚本手册』意向性元网络及全覆盖审计解决方案。",
            keywords=f"{CENTRAL_KB_ID} {CENTRAL_KB_NAME} SolutionCatalogEnum SolutionOverviewQuery SolutionOverviewSync SolutionOverviewAudit 解决方案概述 方案概述 子任务拆分",
            has_dll=True,
            dll_path="..\\..\\x64\\Debug\\SolutionOverview_Base.dll",
            prev_version_info=prev_vi_by_id.get(CENTRAL_KB_ID),
        ),
        make_catalog_entry(
            DEBUG_KB_ID,
            DEBUG_KB_NAME,
            debug_uid,
            DEBUG_OFFSET,
            depends=[central_uid, sbx_dbg_ent],
            depend_ids=[CENTRAL_KB_ID, "SandboxDebug_KRS"],
            has_solutions=True,
            load_profile="SolutionLib",
            sha=d_sha,
            domain="dom.debug",
            summary=f"{DEBUG_KB_NAME}：提供 SolutionOverviewDebugSim 与子图替换方案检验解决方案概述父子拆分流程。",
            keywords=f"{DEBUG_KB_ID} {DEBUG_KB_NAME} SolutionOverviewDebugSim 调试 替换",
            has_dll=False,
            dll_path="",
            prev_version_info=prev_vi_by_id.get(DEBUG_KB_ID),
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
    truth_rows = [r for r in truth_rows if r.get("lib") not in (CENTRAL_KB_NAME, DEBUG_KB_NAME)]
    truth_rows.append({"lib": CENTRAL_KB_NAME, "has_intent": True, "has_script": True})
    truth_rows.append({"lib": DEBUG_KB_NAME, "has_intent": True, "has_script": True})
    write_utf8(truth_path, json.dumps(truth_rows, ensure_ascii=False, indent=1) + "\n")

    update_dbg_cases_all_json()

    by_low_rec = {r["name"].lower(): r for r in sol_records}
    fe_solutions = {}
    for nm, s_sol, s_ov, s_scr, s_reg, s_anc in triad_idx:
        r = by_low_rec[nm.lower()]
        fe_solutions[nm] = {
            "name": r["name"],
            "title": r["title"],
            "solutionRole": r["solution_role"],
            "ownerKBId": r["owner_kb"],
            "ownerKBName": r["owner_kb_name"],
            "overviewKBId": CENTRAL_KB_ID,
            "overviewKBName": CENTRAL_KB_NAME,
            "solutionEntitySI": s_sol,
            "overviewEntitySI": s_ov,
            "scriptEntitySI": s_scr,
            "registryInstanceSI": s_reg,
            "ownerAnchorSI": s_anc,
            "archiveRootSI": r["archive_root_si"],
            "registryChannels": r["registry_channels"],
            "preSignature": r["pre_signature"],
            "inputElements": r["input_elements"],
            "outputElements": r["output_elements"],
            "taskSummary": r["task_summary"],
            "decompositionFlow": r["decomposition_flow"],
            "atomicMaps": r["atomic_maps"],
            "subSolutions": r["sub_solutions"],
            "dbgReplaceStem": r["dbg_replace_stem"],
            "lanPath": r["lan_path"],
            "piPath": r["pi_path"],
            "manualPath": r["manual_path"],
            "manualTitle": r["manual_title"],
        }

    fe_ov_path = os.path.join(ROOT, "前端网页", "app", "data", "solution-overviews.json")
    write_utf8(
        fe_ov_path,
        json.dumps(
            {
                "schemaVersion": 1,
                "centralKBId": CENTRAL_KB_ID,
                "overviewKBCount": 1,
                "totalSolutions": len(fe_solutions),
                "byRole": dict(role_counts),
                "solutions": dict(sorted(fe_solutions.items(), key=lambda kv: kv[0].lower())),
            },
            ensure_ascii=False,
            indent=1,
        )
        + "\n",
    )
    log(
        f"[BUILT] {CENTRAL_KB_ID} uid={central_uid} off=0x{CENTRAL_OFFSET:06X} "
        f"solutions={len(fe_solutions)} objects={len(c_map_raw)} -> {fe_ov_path}"
    )

    # 7) Live Kernel Audit Proof (`solution.overview.audit` == 100% covered!)
    run_live_audit_check()


def cmd_audit(_args):
    run_live_audit_check()


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("build-all")
    sub.add_parser("audit")
    args = ap.parse_args()
    if args.cmd == "build-all":
        cmd_build_all(args)
    elif args.cmd == "audit":
        cmd_audit(args)


if __name__ == "__main__":
    main()
