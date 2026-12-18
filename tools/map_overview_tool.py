# -*- coding: utf-8 -*-
"""Q_A Kernel MapSearcher Introspection, Manual Completion & MapOverview Knowledge Base Builder.

Covers 100% of maps registered across all 4 kernel MapSearchers:
  1. KRSPollingDrivenZero_MapSearcher (5 built-in zero-polling phase maps)
  2. KRSPDZ_PMapSet (Service_Base SvcPMapTable/SvcUmsFwdTable & BootstrapScriptMapTable)
  3. KRSPDZ_UMapSet (UniversalMapSearcherElement — 12 plugin DLL UMS map tables)
  4. ESM_Lib_Manage / ESM_Lib_NameOrder (714 static kernel ESM maps)

Builds:
  - Missing Markdown manuals under `Doc/MD/Lib_Introduce/<Project>-Project/<Module>/<Map>.md`
  - Central `MapOverview_KRS` (`0x5F0000`, 映射概述知识库) with archived `.lan/.pi` solutions
  - Companion `MapOverview_Debug_KRS` (`0x7A0000`, 映射概述调试知识库) with `*_DbgReplace` solutions
  - 30 dedicated `<Provider>_MapOverview_KRS` (`0x800000 .. 0x9D0000`), one for every
    map-providing knowledge base, expressing `映射 ↔ 概述 ↔ 文档手册` via the intentionality network!

Usage:
  python -X utf8 tools/map_overview_tool.py build-all
  python -X utf8 tools/map_overview_tool.py audit
"""
import argparse
import collections
import hashlib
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
import map_overview_curated as moc

Q_OF_TYPE = 786462
Q_STABLE_ID = 786463
Q_DISPLAY_ZH = 786464
Q_DOC = 786466

T_INTENT_DEP = 66170
T_SCRIPT_DEP = 66171
Q_INTENT_TARGETS = 66223
Q_SCRIPT_TARGETS = 66224

CAT_META = json.load(open(os.path.join(HERE, "_kernel_category_meta.json"), encoding="utf-8"))
Q_CAT_TYPE = int(CAT_META["CategoryInfoType"])
Q_CAT_DOMAIN = int(CAT_META["CategoryDomain"])
Q_CAT_SCOPE = int(CAT_META["CategoryConceptScope"])
Q_CAT_SERVICES = int(CAT_META["CategoryProvidedServices"])
Q_CAT_BOUNDARY = int(CAT_META["CategoryBoundaryPolicy"])
Q_CAT_VERIFIED = int(CAT_META["CategoryVerifiedFlag"])

CENTRAL_KB_ID = "MapOverview_KRS"
CENTRAL_KB_NAME = "映射概述知识库"
CENTRAL_OFFSET = 0x5F0000

DEBUG_KB_ID = "MapOverview_Debug_KRS"
DEBUG_KB_NAME = "映射概述调试知识库"
DEBUG_OFFSET = 0x7A0000

# 30 Dedicated Per-Provider MapOverview Knowledge Bases (0x800000 .. 0x9D0000)
PROVIDER_OVERVIEW_DEFS = [
    ("KRS_Base", "KRS_Base_MapOverview_KRS", "系统内核映射概述知识库", 0x800000, "系统内核知识库"),
    ("Bootstrap_KRS", "Bootstrap_MapOverview_KRS", "自举构建映射概述知识库", 0x810000, "自举构建知识库"),
    ("Constant_KRS", "Constant_MapOverview_KRS", "常量映射概述知识库", 0x820000, "常量知识库"),
    ("Service_KRS", "Service_MapOverview_KRS", "服务映射概述知识库", 0x830000, "服务知识库"),
    ("Context_KRS", "Context_MapOverview_KRS", "语境映射概述知识库", 0x840000, "语境知识库"),
    ("Workshop_KRS", "Workshop_MapOverview_KRS", "工作坊映射概述知识库", 0x850000, "工作坊知识库"),
    ("Assist_KRS", "Assist_MapOverview_KRS", "辅助映射概述知识库", 0x860000, "辅助知识库"),
    ("Filter_KRS", "Filter_MapOverview_KRS", "筛选映射概述知识库", 0x870000, "筛选知识库"),
    ("QuestionFlowMaintain_KRS", "QuestionFlowMaintain_MapOverview_KRS", "流图维护映射概述知识库", 0x880000, "流图维护知识库"),
    ("CategoryService_KRS", "CategoryService_MapOverview_KRS", "范畴服务映射概述知识库", 0x890000, "范畴服务知识库"),
    ("KBEntry_KRS", "KBEntry_MapOverview_KRS", "条目维护映射概述知识库", 0x8A0000, "条目维护知识库"),
    ("KBLoadFlow_KRS", "KBLoadFlow_MapOverview_KRS", "加载流程映射概述知识库", 0x8B0000, "加载流程知识库"),
    ("KBDepend_KRS", "KBDepend_MapOverview_KRS", "知识库依赖分析映射概述知识库", 0x8C0000, "知识库依赖分析知识库"),
    ("KBComm_KRS", "KBComm_MapOverview_KRS", "通信映射概述知识库", 0x8D0000, "通信知识库"),
    ("KBSync_KRS", "KBSync_MapOverview_KRS", "本地化与同步映射概述知识库", 0x8E0000, "本地化与同步知识库"),
    ("KBVersion_KRS", "KBVersion_MapOverview_KRS", "版本控制映射概述知识库", 0x8F0000, "版本控制知识库"),
    ("KBPublish_KRS", "KBPublish_MapOverview_KRS", "发布映射概述知识库", 0x900000, "发布知识库"),
    ("KBUnloadFlow_KRS", "KBUnloadFlow_MapOverview_KRS", "卸载流程映射概述知识库", 0x910000, "卸载流程知识库"),
    ("Math_KRS", "Math_MapOverview_KRS", "数学映射概述知识库", 0x920000, "数学知识库"),
    ("Calc_KRS", "Calc_MapOverview_KRS", "计算器核心映射概述知识库", 0x930000, "计算器核心知识库"),
    ("Calc_Service_KRS", "Calc_Service_MapOverview_KRS", "计算器前后端服务映射概述知识库", 0x940000, "计算器前后端服务知识库"),
    ("ImGuiCore_KRS", "ImGuiCore_MapOverview_KRS", "ImGui核心映射概述知识库", 0x950000, "ImGui核心知识库"),
    ("ImGuiWidget_KRS", "ImGuiWidget_MapOverview_KRS", "ImGui控件指令映射概述知识库", 0x960000, "ImGui控件指令知识库"),
    ("ImGuiTheme_KRS", "ImGuiTheme_MapOverview_KRS", "ImGui主题映射概述知识库", 0x970000, "ImGui主题知识库"),
    ("ZeroPollingRun_KRS", "ZeroPollingRun_MapOverview_KRS", "零轮询机运行映射概述知识库", 0x980000, "零轮询机运行知识库"),
    ("SubAgent_KRS", "SubAgent_MapOverview_KRS", "子智能体映射概述知识库", 0x990000, "子智能体知识库"),
    ("Monitor_KRS", "Monitor_MapOverview_KRS", "监控映射概述知识库", 0x9A0000, "监控知识库"),
    ("UiFrame_KRS", "UiFrame_MapOverview_KRS", "界面框架映射概述知识库", 0x9B0000, "界面框架知识库"),
    ("UiRender_KRS", "UiRender_MapOverview_KRS", "界面渲染映射概述知识库", 0x9C0000, "界面渲染知识库"),
    ("SandboxDebug_KRS", "SandboxDebug_MapOverview_KRS", "沙盒调试映射概述知识库", 0x9D0000, "沙盒调试知识库"),
    ("DemoCase_KRS", "DemoCase_MapOverview_KRS", "演示案例映射概述知识库", 0xA60000, "演示案例知识库"),
]

PROVIDER_TO_OV_DEF = {p: (ov_id, ov_nm, off, p_nm) for p, ov_id, ov_nm, off, p_nm in PROVIDER_OVERVIEW_DEFS}


def log(msg):
    print(msg, flush=True)


def write_utf8(path, text):
    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    data = text.encode("utf-8")
    for attempt in range(8):
        try:
            with open(path, "wb") as f:
                f.write(data)
            return
        except OSError:
            if attempt == 7:
                raise
            time.sleep(0.15)


# -----------------------------------------------------------------------------
# 1. Binary Bijective-256 & Single-File `merged.txt` Record Builder
# -----------------------------------------------------------------------------
def si_bytes(u):
    return kme.uint_to_si(int(u))


def len_prefixed(b):
    return struct.pack("<I", len(b)) + b


def str_z(s):
    return s.encode("utf-8") + b"\x00"


def encode_object_body(slot_dict):
    """slot_dict: {int_quality_si: bytes_material} -> sorted ascending by quality SI!"""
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
    """Builds complete contiguous [offset+0 .. max_si] records for a pure-intentionality KB:
      offset+0: ISIMI
      offset+1: One_SuperIndex (EmptyOrder covering [offset+0, max_si])
      offset+2: CannedData
      offset+3: SIIDI (ISID covering [offset+0, max_si])
      offset+4: ShowStream
      offset+5: BaseInformation (empty u32 0)
      offset+6..max_si: extra_objects [(si_int, {q_int: mat_bytes}), ...]
    """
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
    siidi_canned = (
        struct.pack("<I", 1) + len_prefixed(b_off0) + len_prefixed(b_max)
    )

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
# 2. C++ Source & Existing Doc/MD Scanner
# -----------------------------------------------------------------------------
def scan_cpp_map_definitions():
    """Returns {map_name: dict(file, project, module, domain_set, range_set, func_name, comment, slots_in, slots_out)}."""
    func_bodies = {}
    func_comments = {}
    map_defs = {}

    skip_dirs = {
        ".git", "dist", "_dbgcase", "node_modules", "x64", ".vs", "前端网页",
        "_backup", "logs", "Txt", "Doc", "KRS",
    }

    cpp_files = []
    for root, dirs, files in os.walk(ROOT):
        dirs[:] = [d for d in dirs if d not in skip_dirs and not d.startswith("_")]
        for fn in files:
            if fn.endswith((".cpp", ".h", ".hpp")):
                cpp_files.append(os.path.join(root, fn))

    map_re = re.compile(
        r"(?:__declspec\s*\(\s*dllexport\s*\)\s*)?(?:Q_A::)?Map\s+([A-Za-z_]\w*)\s*\(\s*&?(?:Q_A::)?([A-Za-z_]\w*)\s*,\s*&?(?:Q_A::)?([A-Za-z_]\w*)\s*,\s*&?(?:Q_A::)?([A-Za-z_]\w*)\s*\)\s*;"
    )
    fn_re = re.compile(
        r"((?://[^\n]*\n|\s*/\*[\s\S]*?\*/\s*)*)\s*(?:static\s+|inline\s+|__declspec\([^)]*\)\s+)*bool\s+([A-Za-z_]\w*Function)\s*\(\s*(?:Q_A::)?Element\s*&\s*\w+\s*,\s*(?:Q_A::)?Element\s*&\s*\w+\s*\)\s*\{",
        re.M,
    )

    for fp in cpp_files:
        rel = os.path.relpath(fp, ROOT).replace("\\", "/")
        parts = rel.split("/")
        proj = parts[0] if len(parts) > 1 else "KRS_Base"
        mod = os.path.splitext(os.path.basename(fp))[0]
        try:
            txt = open(fp, encoding="utf-8", errors="replace").read()
        except Exception:
            continue

        for fm in fn_re.finditer(txt):
            raw_cmt = fm.group(1) or ""
            fn_name = fm.group(2)
            body_snip = txt[fm.end() : fm.end() + 2600]
            # Extract clean comment lines
            cmt_lines = []
            for ln in raw_cmt.splitlines():
                s = ln.strip().lstrip("/*").rstrip("*/").strip()
                if s.startswith("//"):
                    s = s[2:].strip()
                if s and not s.startswith("===") and not s.startswith("---"):
                    cmt_lines.append(s)
            if cmt_lines and fn_name not in func_comments:
                func_comments[fn_name] = " ".join(cmt_lines[-4:])
            if fn_name not in func_bodies:
                func_bodies[fn_name] = body_snip

        for mm in map_re.finditer(txt):
            mname, dom_s, rng_s, fn_nm = mm.group(1), mm.group(2), mm.group(3), mm.group(4)
            # Prefer .cpp over .h
            prev = map_defs.get(mname)
            if prev and prev["file"].endswith(".cpp") and not rel.endswith(".cpp"):
                continue
            map_defs[mname] = {
                "file": rel,
                "project": proj,
                "module": mod,
                "domain_set": dom_s,
                "range_set": rng_s,
                "func_name": fn_nm,
            }

    for mname, info in map_defs.items():
        fn = info["func_name"]
        info["comment"] = func_comments.get(fn, "")
        body = func_bodies.get(fn, "")
        # Detect input slot indices referenced on Domain
        in_idxs = sorted(
            {
                int(x)
                for x in re.findall(
                    r"(?:GetEleOrder|LcArgAt|MoArgAt)\s*\(\s*Domain\s*,\s*(?:LcSlot_|MoSlot_|CatSlot_)?(\d+)\s*\)",
                    body,
                )
            }
        )
        out_ord = re.findall(r"GetUIntElement\s*\(\s*\w+\s*\)\s*=\s*(\d+)u?\s*;\s*UIntNewElementOrderFunction\s*\(\s*\w+\s*,\s*Range\s*\)", body)
        info["in_slots"] = in_idxs
        info["out_arity"] = int(out_ord[0]) if out_ord else 0

    return map_defs


def scan_existing_doc_manuals():
    """Scans `Doc/MD` for existing Markdown files containing `Map <Name>(&Dom, &Rng, ...)`."""
    manuals = {}
    map_hdr_re = re.compile(
        r"^\s*Map\s+([A-Za-z_]\w*)\s*\(\s*&?\s*(?:Q_A::)?([A-Za-z_]\w*)\s*,\s*&?\s*(?:Q_A::)?([A-Za-z_]\w*)",
        re.M,
    )
    for root, _, files in os.walk(DOC_MD_DIR):
        for fn in sorted(files):
            if not fn.endswith(".md"):
                continue
            fp = os.path.join(root, fn)
            rel = os.path.relpath(fp, DOC_MD_DIR).replace("\\", "/")
            try:
                txt = open(fp, encoding="utf-8", errors="replace").read()
            except Exception:
                continue
            mm = map_hdr_re.search(txt)
            if not mm:
                continue
            mname, dom_s, rng_s = mm.group(1), mm.group(2), mm.group(3)
            base = os.path.splitext(fn)[0]
            prev = manuals.get(mname)
            if prev and os.path.splitext(os.path.basename(prev["rel_path"]))[0] == mname and base != mname:
                continue

            # Parse title, functional summary, domain/range prose, mechanism, and lan sample
            lines = [ln.strip() for ln in txt.splitlines()]
            h1 = next((ln.lstrip("#").strip() for ln in lines if ln.startswith("#")), mname)

            bullet_sum = ""
            bullet_dom = ""
            bullet_rng = ""
            mech_para = ""
            prose_paras = []

            in_code = False
            sec = ""
            for raw_ln in txt.splitlines():
                s = raw_ln.strip()
                if s.startswith("```"):
                    in_code = not in_code
                    continue
                if in_code or not s or s == "***" or s == "---":
                    continue
                if s.startswith("#"):
                    sec = s.lstrip("#").strip()
                    continue
                if "**功能概述**" in s:
                    bullet_sum = re.sub(r"^-\s*\*\*功能概述\*\*[：:]\s*", "", s).strip()
                elif "槽位结构**" in s or s.startswith("[0]"):
                    if "槽位结构**" in s:
                        val = s.split("：", 1)[-1].strip() if "：" in s else ""
                        if val:
                            bullet_dom = val
                    elif not bullet_dom and sec.startswith("定义域"):
                        bullet_dom = s
                elif "输出结构**" in s:
                    val = s.split("：", 1)[-1].strip() if "：" in s else ""
                    if val:
                        bullet_rng = val
                elif bullet_dom == "" and prev_was_dom_bullet(txt, s):
                    bullet_dom = s
                elif sec.startswith("映射特点"):
                    if not mech_para:
                        mech_para = s
                elif not s.startswith("- **") and not s.startswith("|"):
                    if not sec.startswith("案例"):
                        prose_paras.append(s)

            # Handle two-line bullet format in ConstantLoginString.md style:
            m_dom_blk = re.search(r"-\s*\*\*定义域[^*]*\*\*[：:]?\s*\n\s*([^\n]+)", txt)
            if m_dom_blk and not bullet_dom:
                bullet_dom = m_dom_blk.group(1).strip()
            m_rng_blk = re.search(r"-\s*\*\*值域[^*]*\*\*[：:]?\s*\n\s*([^\n]+)", txt)
            if m_rng_blk and not bullet_rng:
                bullet_rng = m_rng_blk.group(1).strip()

            # Classic kernel manual prose (e.g., SelectIntentionalityObject.md):
            # prose_paras[0] = "映射X接受...为定义域，...为值域，定义为："
            # prose_paras[1] = "<中文映射名>（X）分析定义域...，其结构为：<...>，其信息为：<...>。..."
            zh_title = h1
            classic_sum = ""
            classic_dom = ""
            classic_rng = ""
            for p in prose_paras:
                if "接受" in p and "定义域" in p and p.endswith(("定义为：", "如下：")):
                    continue
                m_zh = re.match(r"^([^\s（(]{2,28})[（(]" + re.escape(mname) + r"[)）]", p)
                if m_zh and zh_title == mname:
                    zh_title = m_zh.group(1)
                if not classic_sum:
                    classic_sum = p
                else:
                    mech_para = (mech_para + " " + p).strip() if mech_para else p
                m_struct = re.search(r"其结构为[：:]\s*<([^>]+)>", p)
                m_info = re.search(r"其信息为[：:]\s*<([^>]+)>", p)
                if m_struct and m_info:
                    st_parts = [x.strip() for x in m_struct.group(1).split("，") if x.strip()]
                    if len(st_parts) == 1 and "," in st_parts[0]:
                        st_parts = [x.strip() for x in st_parts[0].split(",") if x.strip()]
                    in_parts = [x.strip() for x in re.split(r"[，,]", m_info.group(1)) if x.strip()]
                    paired = []
                    for idx_p in range(max(len(st_parts), len(in_parts))):
                         sp = st_parts[idx_p] if idx_p < len(st_parts) else "Element"
                         ip = in_parts[idx_p] if idx_p < len(in_parts) else f"分量{idx_p}"
                         paired.append(f"[{idx_p}] {ip}（{sp}）")
                    classic_dom = "；".join(paired)
                elif m_info:
                    classic_dom = m_info.group(1).strip()

            # Extract lan code block if present
            lan_sample = ""
            m_lan = re.search(r"```lan\s*\n([\s\S]*?)```", txt)
            if m_lan:
                lan_sample = m_lan.group(1).strip()

            manuals[mname] = {
                "rel_path": rel,
                "title": zh_title if zh_title != mname else h1,
                "domain_set": dom_s,
                "range_set": rng_s,
                "summary": bullet_sum or classic_sum,
                "domain_elems": bullet_dom or classic_dom,
                "range_elems": bullet_rng or classic_rng,
                "mechanism": mech_para,
                "lan_template": lan_sample,
            }
    return manuals


def prev_was_dom_bullet(txt, line):
    return False


# -----------------------------------------------------------------------------
# 3. Provider Knowledge Base Classifier & Semantic Synthesizer
# -----------------------------------------------------------------------------
MATH_EXACT_PREFIXES = (
    "UIntAdd", "UIntSub", "UIntMul", "UIntDiv", "UIntMod", "UIntPow",
    "TwoIntAdd", "TwoIntSub", "TwoIntMul", "TwoIntDiv", "IntMod", "IntPow",
    "DoubleAdd", "DoubleSub", "DoubleMul", "DoubleDiv", "DoublePow", "DoubleMod",
    "BoolAnd", "BoolOr", "BoolNot", "BoolXOR",
)

VERB_ZH = [
    ("Initialize", "初始化"),
    ("Construct", "构造装配"),
    ("Destruct", "解构拆解"),
    ("Defragment", "碎片压实整理"),
    ("Translate", "跨语境转译"),
    ("Transform", "结构转换"),
    ("Serialize", "序列化"),
    ("FstreamWrite", "向文件流持久化写入"),
    ("FstreamRead", "从文件流反序列化读取"),
    ("FstreamPut", "向文件流输出落盘"),
    ("FstreamGet", "从文件流提取"),
    ("FstreamStruct", "从文件流解析构造"),
    ("FstreamConstruct", "从文件流编译构造"),
    ("RecursionLogin", "递归分配登录"),
    ("RecursionLogout", "递归回收注销"),
    ("Login", "登录注册"),
    ("Logout", "注销移除"),
    ("Select", "按条件检索定位"),
    ("Release", "释放回收"),
    ("Remove", "摘除移除"),
    ("Delete", "删除清理"),
    ("Expand", "扩容分配"),
    ("Resize", "重设字节容量"),
    ("Merge", "区间归并"),
    ("Sort", "有序化重排"),
    ("Update", "同步刷新参数"),
    ("Active", "激活执行"),
    ("Execute", "解释执行"),
    ("Check", "校验核对"),
    ("Verify", "完整性核验"),
    ("InTest", "成员隶属判定"),
    ("OutTest", "越界/未占用判定"),
    ("Equal", "逐字节相等判定"),
    ("Copy", "深拷贝复制"),
    ("Care", "指针所有权直转"),
    ("Zero", "清零解绑视图"),
    ("Swap", "双元素原位交换"),
    ("New", "新建初始化"),
    ("Add", "追加插入"),
    ("Put", "写入存放"),
    ("Get", "移出提取"),
    ("Read", "只读借用读取"),
    ("Set", "设置属性槽"),
    ("Open", "打开加载"),
    ("Close", "关闭句柄"),
    ("Clear", "清空复位"),
    ("Cut", "按区间切片截取"),
    ("Apply", "申请分配"),
    ("Allot", "派单分配"),
    ("BackPush", "就绪后推晋升"),
    ("PushBack", "尾部推入"),
    ("OrderAdd", "链表有序挂入"),
]

NOUN_ZH = [
    ("IntentionalitySuperIndexDictionaries", "意向性超索引区间字典（ISID）"),
    ("IntentionalitySuperIndexManager", "意向性超索引分页分配管理器（ISM）"),
    ("IntentionalityEmptyOrder", "意向性存储页空闲区间表"),
    ("IntentionalityObject", "意向性对象（<质性,质料>序偶表）"),
    ("IntentionalioyObject", "意向性对象（<质性,质料>序偶表）"),
    ("IntentioanlityObject", "意向性对象（<质性,质料>序偶表）"),
    ("ElementEnvironmentSearcher", "总环境检索器（EES）"),
    ("ElementEnvironment", "底层元素存储环境池"),
    ("SuperIndexSubEES", "超索引子环境检索器（语境页）"),
    ("LexOrderEES", "字典序子环境检索器"),
    ("_8BitSearcher", "系统 8Bit 引用子检索器"),
    ("UniversalMapSearcherOrder", "全局插件通用映射检索器总表（UMSO）"),
    ("UniversalMapSearcher", "通用映射检索表（UMS）"),
    ("KRSPollingDrivenZero", "KRS 零轮询机主引擎"),
    ("PollingDrivenManager", "轮询驱动工作单元池（PDManager）"),
    ("PollingDriven_Zero", "零号轮询驱动单元"),
    ("QuestionFlowMap", "问答流图容器（QFM）"),
    ("QuestionNode", "问答流图节点"),
    ("SolutionLanguageExplainManager", "脚本语言解释管理器（SLM）"),
    ("SolutionLanguageParameterDictionaries", "脚本语言参数字典（SLPD）"),
    ("SolutionLanguageContextDictionaries", "脚本语言语境指派字典（SLCD）"),
    ("LoginOutInformationDictionaries", "登录登出生命周期字典"),
    ("SolutionFactory", "解决方案装配工厂"),
    ("SolutionManager", "活动解决方案管理器"),
    ("Solution", "解决方案实例"),
    ("CoreKRSDictionaries", "内核知识库登记字典"),
    ("CoreKRSManager", "内核知识库模块管理器"),
    ("DllElementManager", "动态链接库导出符号管理器（DEM）"),
    ("AddressCreaterManager", "节点地址生成分配器（ACM）"),
    ("ElementOrder", "元素序列（ElementOrder）"),
    ("OrderedPair", "二元有序对（OrderedPair）"),
    ("SuperIndex", "Bijective-256 超索引"),
    ("Fstream", "文件流（Fstream）"),
    ("WinDll", "Windows 动态库句柄"),
    ("Stream", "字节流"),
    ("String", "字符串"),
    ("Matrix", "矩阵"),
    ("Vector", "向量"),
    ("UInt", "无符号整数（UInt）"),
    ("Bool", "布尔值（Bool）"),
    ("Element", "基础元素（Element）"),
]


def classify_provider_kb(map_name, cpp_info):
    if map_name in moc.CURATED_MAP_SPECS:
        return moc.CURATED_MAP_SPECS[map_name]["provider"]
    if map_name.endswith("DebugSim"):
        return "SandboxDebug_KRS"
    if map_name in ("MapSearcherEnum", "MapOverviewQuery", "MapOverviewSync", "MapOverviewAudit"):
        return "MapOverview_KRS"
    if map_name in ("DemoStageBegin", "DemoThrowPrepare", "DemoSolveVerify", "DemoStageFinalize", "DemoCaseCatalogQuery"):
        return "DemoCase_KRS"
    if map_name.startswith("ConstantLogin"):
        return "Constant_KRS"
    if map_name in (
        "ContextApply", "ContextEnsure", "ContextLogout",
        "ContextNew", "ContextSelect", "ContextAssign", "ContextInherit", "ContextAssignUnset",
    ):
        return "Context_KRS"
    if map_name.startswith("Workshop"):
        return "Workshop_KRS"
    if map_name in ("AssistKBOpCall", "AssistGenerateKRSData", "AssistEcho", "AssistKBOp"):
        return "Assist_KRS"
    if map_name in ("FilterApplyAllowLoad", "SetBootstrapEmptyParentAllowLoad", "GetBEPDDictionariesMap", "GetSMIMDDictionariesMap") or map_name.startswith("Filter"):
        return "Filter_KRS"
    if map_name == "ServiceQuestionFlowMaintain":
        return "QuestionFlowMaintain_KRS"
    if map_name.startswith("Category"):
        return "CategoryService_KRS"
    if map_name.startswith("KBEntry"):
        return "KBEntry_KRS"
    if map_name.startswith(("KBLoadFlow", "KBTargetSpecify", "KBLifecycleQueue")):
        return "KBLoadFlow_KRS"
    if map_name.startswith("KBDepend"):
        return "KBDepend_KRS"
    if map_name.startswith(("KBComm", "KBGit", "KBServer")):
        return "KBComm_KRS"
    if map_name.startswith("KBSync"):
        return "KBSync_KRS"
    if map_name.startswith("KBVersion"):
        return "KBVersion_KRS"
    if map_name.startswith("KBPublish"):
        return "KBPublish_KRS"
    if map_name.startswith("KBUnload"):
        return "KBUnloadFlow_KRS"
    if map_name in ("WidgetEncodeCmd", "WidgetDecodeCmd", "ImGuiWidgetVersion"):
        return "ImGuiWidget_KRS"
    if map_name in ("ThemePresetApply", "ThemeColorLookup", "ImGuiThemeVersion"):
        return "ImGuiTheme_KRS"
    if map_name.startswith("ImGui"):
        return "ImGuiCore_KRS"
    if map_name == "ZeroPollingAttachHost" or map_name.startswith("SubZpd"):
        return "ZeroPollingRun_KRS"
    if map_name.startswith("SubAgent"):
        return "SubAgent_KRS"
    if map_name.startswith("Monitor"):
        return "Monitor_KRS"
    if map_name.startswith("UiFrame"):
        return "UiFrame_KRS"
    if map_name.startswith("UiRender"):
        return "UiRender_KRS"
    if map_name in ("ServiceFormSubmit", "ServiceFormReceipt"):
        return "Calc_Service_KRS"
    if map_name.startswith("Calc") or map_name in ("UIntFromStream", "IntFromStream", "DoubleFromStream", "IntIsZero"):
        return "Calc_KRS"
    if map_name.startswith(("Service", "KBOp")) or map_name == "UiDataFetch":
        return "Service_KRS"
    if map_name.startswith("Bootstrap"):
        return "Bootstrap_KRS"
    proj = (cpp_info or {}).get("project", "")
    if map_name.startswith(MATH_EXACT_PREFIXES) or proj == "Math":
        return "Math_KRS"
    return "KRS_Base"


def infer_zh_action_and_subject(map_name):
    act = "执行映射变换"
    for pfx, zh in VERB_ZH:
        if map_name.startswith(pfx) or pfx in map_name:
            act = zh
            break
    subj = ""
    for tok, zh in NOUN_ZH:
        if tok in map_name:
            subj = zh
            break
    if not subj:
        if map_name.startswith("ImGui"):
            subj = f"ImGui 即时界面 `{map_name[5:]}` 组件/状态"
        elif map_name.startswith("Service"):
            subj = f"服务宿主 `{map_name[7:]}` 数据包/状态"
        elif map_name.startswith("Bootstrap"):
            subj = f"自举流水线 `{map_name[9:]}` 结构"
        elif map_name.endswith("CMDMain") or "CMD" in map_name:
            subj = f"内核命令行交互管理流程 `{map_name}`"
        else:
            subj = f"`{map_name}` 目标数据元素"
    return act, subj


def default_lan_template(map_name, dom_set, rng_set, in_slots):
    if dom_set == "NullElementSet":
        dom_expr = "EmptyElement"
    elif dom_set == "OrderedPairSet" or dom_set.endswith("PairSet"):
        dom_expr = "( ArgFirst ArgSecond )"
    elif in_slots and len(in_slots) >= 2:
        args = " ".join(f"Arg{i}" for i in range(max(in_slots) + 1))
        dom_expr = f"( {args} )"
    elif dom_set == "ElementOrderSet":
        dom_expr = "( Arg0 Arg1 )"
    else:
        dom_expr = "InElem"

    rng_expr = "OutElem" if rng_set != "NullElementSet" else "OutTarget"
    return f"{map_name}\n{dom_expr}\n{rng_expr}\nTractable"


def synthesize_complete_record(reg_item, cpp_defs, doc_manuals):
    mname = reg_item["name"]
    cpp = cpp_defs.get(mname, {})
    doc = doc_manuals.get(mname, {})
    cur = moc.CURATED_MAP_SPECS.get(mname, {})

    dom_set = (
        cur.get("domain_set")
        or cpp.get("domain_set")
        or doc.get("domain_set")
        or reg_item.get("domainSet")
        or "UniversalSet"
    )
    rng_set = (
        cur.get("range_set")
        or cpp.get("range_set")
        or doc.get("range_set")
        or reg_item.get("rangeSet")
        or "UniversalSet"
    )
    # If live lookup saw UniversalSet because of SvcUmsFwd wrapper, prefer C++ / Doc declaration
    if reg_item.get("domainSet") and reg_item["domainSet"] != "UniversalSet" and dom_set == "UniversalSet":
        dom_set = reg_item["domainSet"]
    if reg_item.get("rangeSet") and reg_item["rangeSet"] != "UniversalSet" and rng_set == "UniversalSet":
        rng_set = reg_item["rangeSet"]

    provider_kb = classify_provider_kb(mname, cpp)
    act_zh, subj_zh = infer_zh_action_and_subject(mname)

    title = cur.get("title") or doc.get("title") or ""
    if not title or title == mname:
        title = f"{subj_zh}·{act_zh}映射"

    # Domain elements description
    dom_elems = cur.get("domain_elems") or doc.get("domain_elems") or ""
    if dom_elems and (dom_elems in (dom_set, "Bool", "UInt", "Stream", "Element") or len(dom_elems) < 12):
        dom_elems = f"{dom_elems} —— {moc.describe_set_zh(dom_set)}"
    if not dom_elems:
        base_dom_desc = moc.describe_set_zh(dom_set)
        in_slots = cpp.get("in_slots") or []
        if dom_set == "NullElementSet":
            dom_elems = "EmptyElement（空元素，无需外部输入参数，直接触发内部状态构造或全局设施操作）"
        elif len(in_slots) >= 2:
            slot_str = "；".join(f"[{i}] 第 {i} 槽输入子元素" for i in range(max(in_slots) + 1))
            dom_elems = f"{base_dom_desc} —— 共读取 {max(in_slots) + 1} 个槽位：{slot_str}（作用于 {subj_zh}）"
        elif dom_set == "OrderedPairSet" or dom_set.endswith("PairSet"):
            dom_elems = f"{base_dom_desc} —— [0] 第一输入分量元素；[1] 第二输入分量元素（共同指定 {subj_zh} 的操作目标与参数）"
        else:
            dom_elems = f"{base_dom_desc} —— 承载待执行「{act_zh}」操作的 {subj_zh} 输入载荷"

    # Range elements description
    rng_elems = cur.get("range_elems") or doc.get("range_elems") or ""
    if rng_elems and (rng_elems in (rng_set, "Bool", "BoolSet", "UInt", "UIntSet", "Stream") or len(rng_elems) < 12):
        rng_elems = f"{rng_elems} —— {moc.describe_set_zh(rng_set)}（执行「{act_zh}」后的写出结果）"
    if not rng_elems:
        base_rng_desc = moc.describe_set_zh(rng_set)
        out_arity = cpp.get("out_arity") or 0
        if out_arity >= 2:
            rng_elems = f"{out_arity} 槽 ElementOrder 元素序列（写入 {subj_zh} 执行「{act_zh}」后的状态码与结果分量）"
        elif rng_set == "NullElementSet":
            if mname.startswith(("Release", "Zero", "Clear", "Close", "Delete")):
                rng_elems = "目标被释放/清零的接收元素（原地回收其 KeySpace 缓冲区并复位 Size=0）"
            elif mname.startswith(("New", "Initialize", "Construct", "Read", "Get", "Copy")):
                rng_elems = f"接收构造或写出结果的空目标元素（执行后装载 {subj_zh} 实例或视图）"
            else:
                rng_elems = f"EmptyElement 或目标接收元素（完成 {subj_zh} 的就地状态更新）"
        elif rng_set == "BoolSet":
            rng_elems = f"1 字节 Bool 元素（true=成功完成/满足 {subj_zh} 判定条件，false=未命中或不满足）"
        elif rng_set == "UIntSet":
            rng_elems = f"4 字节 UInt 元素（返回 {subj_zh} 的检索下标、计数值或状态码；检索未命中通常置 UINT_MAX 或 0）"
        else:
            rng_elems = f"{base_rng_desc} —— 产出经「{act_zh}」处理后的 {subj_zh} 结果元素"

    # Task summary
    summary = cur.get("summary") or doc.get("summary") or ""
    if not summary:
        cmt = cpp.get("comment", "")
        if cmt and any("\u4e00" <= ch <= "\u9fff" for ch in cmt):
            summary = f"在 `{dom_set}` 输入元素上对 {subj_zh} 执行「{act_zh}」任务，向 `{rng_set}` 输出结果。源码说明：{cmt[:180]}"
        else:
            summary = f"接收 `{dom_set}` 定义域元素，围绕 {subj_zh} 执行「{act_zh}」核心原语任务，并将产出写回 `{rng_set}` 值域元素。"

    # Task mechanism & ownership
    mechanism = cur.get("mechanism") or doc.get("mechanism") or ""
    if not mechanism:
        if mname.startswith("Read"):
            mechanism = "采用 `|=` 只读共享视图语义：不复制底层缓冲区，调用方使用完毕须调 `ZeroElement` 解绑而非 `ReleaseElement`。"
        elif mname.startswith("Get"):
            mechanism = "采用 `&=` 所有权移交语义：将容器内目标槽元素移交至值域元素并清空原槽，调用方负责后续生命周期释放。"
        elif mname.startswith("Put"):
            mechanism = "向目标容器/对象指定槽位写入元素载荷，覆盖前妥善处理旧槽资源并保持结构不变量。"
        elif mname.startswith("Release"):
            mechanism = "递归或按结构释放目标元素持有的堆内存（KeySpace），防止运行期内存泄漏；严禁对借用视图重复调用。"
        elif mname.startswith("Copy"):
            mechanism = "执行独立内存深拷贝（Deep Copy）：源元素与目标元素缓冲区完全隔离，互不共享生命周期。"
        else:
            proj = cpp.get("project") or "KRS_Base"
            frel = cpp.get("file") or ""
            mechanism = f"C++ 实现位于 `{frel or proj}`（函数 `{cpp.get('func_name', mname + 'Function')}`），经内核映射检索器 `{reg_item.get('searcherChannels', '')}` 解析激活。"

    lan_tpl = doc.get("lan_template") or default_lan_template(
        mname, dom_set, rng_set, cpp.get("in_slots") or []
    )

    # Determine authoritative Markdown manual relative path (under Doc/MD/)
    if doc.get("rel_path"):
        manual_rel = doc["rel_path"]
        need_write_manual = False
    else:
        proj = cpp.get("project") or "Service_Base"
        mod = cpp.get("module") or proj
        proj_dir_name = f"{proj}-Project"
        if not os.path.isdir(os.path.join(DOC_MD_DIR, "Lib_Introduce", proj_dir_name)):
            if provider_kb == "Bootstrap_KRS":
                proj_dir_name, mod = "Bootstrap_Base-Project", "SolutionBootstrap"
            elif provider_kb == "KRS_Base":
                proj_dir_name, mod = "KRS_Base-Project", mod or "KRS_Base"
            else:
                proj_dir_name = "Service_Base-Project"
        manual_rel = f"Lib_Introduce/{proj_dir_name}/{mod}/{mname}.md"
        need_write_manual = True

    return {
        "name": mname,
        "title": title,
        "provider_kb": provider_kb,
        "searcher_channels": reg_item.get("searcherChannels", ""),
        "domain_set": dom_set,
        "range_set": rng_set,
        "domain_elements": dom_elems,
        "range_elements": rng_elems,
        "task_summary": summary,
        "task_mechanism": mechanism,
        "lan_template": lan_tpl,
        "manual_path": manual_rel,
        "manual_title": f"{mname} —— {title}",
        "need_write_manual": need_write_manual,
        "func_name": cpp.get("func_name") or (mname + "Function"),
    }


def author_missing_manual_file(rec, provider_zh):
    full_p = os.path.join(DOC_MD_DIR, rec["manual_path"].replace("/", os.sep))
    if os.path.isfile(full_p):
        return False
    md = "\n".join(
        [
            f"# {rec['name']}",
            "",
            "***",
            "",
            f"映射 `{rec['name']}` 接受 `{rec['domain_set']}` 为定义域，`{rec['range_set']}` 为值域，C++ 原型定义如下：",
            "",
            "```C++",
            f"Map {rec['name']}(&{rec['domain_set']}, &{rec['range_set']}, {rec['func_name']});",
            "```",
            "",
            f"- **功能概述**：{rec['task_summary']}",
            f"- **归属知识库**：{rec['provider_kb']}（{provider_zh}）",
            f"- **登记映射检索器**：`{rec['searcher_channels']}`",
            "",
            "***",
            "",
            "## 定义域与值域元素契约",
            "",
            f"- **定义域（`{rec['domain_set']}`）作用输入元素**：",
            f"  {rec['domain_elements']}",
            f"- **值域（`{rec['range_set']}`）产出输出元素**：",
            f"  {rec['range_elements']}",
            "",
            "## 映射执行机制与所有权语义",
            "",
            rec["task_mechanism"],
            "",
            "***",
            "",
            "## 案例（`.lan` 问答流图节点模板）",
            "",
            "```lan",
            rec["lan_template"],
            "```",
            "",
        ]
    )
    write_utf8(full_p, md)
    return True


# -----------------------------------------------------------------------------
# 4. Central `MapOverview_KRS` (0x5F0000), `MapOverview_Debug_KRS` (0x7A0000)
#    & 30 `<Provider>_MapOverview_KRS` (0x800000 .. 0x9D0000) Builders
# -----------------------------------------------------------------------------
CENTRAL_SCHEMA_SI = {
    # Meta-types (offset + 6 .. + 9)
    "mov:type:map-searcher": (CENTRAL_OFFSET + 6, "映射检索器类型", "描述内核中负责按符号解析可执行 Q_A::Map 的检索器组件类型。"),
    "mov:type:map-entity": (CENTRAL_OFFSET + 7, "内核映射实体类型", "表示登记在内核映射检索器中的一个具体可执行 Q_A::Map 原语实体。"),
    "mov:type:map-overview": (CENTRAL_OFFSET + 8, "映射任务概述类型", "描述映射在哪些定义域元素上执行什么具体任务并产出哪些值域元素的语义概述实体。"),
    "mov:type:map-manual": (CENTRAL_OFFSET + 9, "映射文档手册类型", "关联阐释该映射逐槽契约、所有权语义与脚本案例的权威 Markdown 手册实体。"),
    # Relational edge qualities (offset + 10 .. + 15) — Object-as-Quality!
    "mov:q:registered-in-searcher": (CENTRAL_OFFSET + 10, "登记于映射检索器", "关系质性：映射实体 -> 所属内核映射检索器实例超索引。"),
    "mov:q:provided-by-kb": (CENTRAL_OFFSET + 11, "所属供给知识库锚点", "关系质性：映射实体 -> 提供该映射的本体知识库权威锚点对象超索引。"),
    "mov:q:has-overview": (CENTRAL_OFFSET + 12, "关联映射概述", "关系质性：映射实体 -> 对应的映射任务概述实体超索引。"),
    "mov:q:overview-of-map": (CENTRAL_OFFSET + 13, "概述所属映射", "关系质性：映射任务概述实体 -> 所描述的映射实体超索引。"),
    "mov:q:documented-by-manual": (CENTRAL_OFFSET + 14, "关联文档手册", "关系质性：映射任务概述实体/映射实体 -> 对应的文档手册实体超索引。"),
    "mov:q:manual-covers-map": (CENTRAL_OFFSET + 15, "手册阐释映射", "关系质性：文档手册实体 -> 被阐释的映射实体超索引。"),
    # Semantic payload qualities (offset + 16 .. + 26)
    "mov:q:map-symbol": (CENTRAL_OFFSET + 16, "映射符号名", "属性质性：映射在检索器与 .lan 脚本节点中的精确符号名流。"),
    "mov:q:searcher-channels": (CENTRAL_OFFSET + 17, "检索器通道集", "属性质性：映射同时登记的检索器通道列表（以 | 分隔）。"),
    "mov:q:domain-set": (CENTRAL_OFFSET + 18, "定义域集合", "属性质性：C++ Map.Domain 指向的元素集合符号名。"),
    "mov:q:range-set": (CENTRAL_OFFSET + 19, "值域集合", "属性质性：C++ Map.Range 指向的元素集合符号名。"),
    "mov:q:domain-elements": (CENTRAL_OFFSET + 20, "作用输入元素契约", "属性质性：映射作用的定义域输入元素结构与逐槽角色说明。"),
    "mov:q:range-elements": (CENTRAL_OFFSET + 21, "产出输出元素契约", "属性质性：映射向值域产出的输出元素结构、返回值与写回说明。"),
    "mov:q:task-summary": (CENTRAL_OFFSET + 22, "执行任务概述", "属性质性：直白说明该映射在输入元素上执行什么具体任务。"),
    "mov:q:task-mechanism": (CENTRAL_OFFSET + 23, "执行机制与所有权语义", "属性质性：内存深拷贝/借用视图/所有权移交及线程与边界约束。"),
    "mov:q:lan-template": (CENTRAL_OFFSET + 24, "脚本节点调用模板", "属性质性：该映射在 .lan 问答流图中的标准四段节点模板。"),
    "mov:q:manual-path": (CENTRAL_OFFSET + 25, "文档手册相对路径", "属性质性：相对于 Doc/MD/ 的权威 Markdown 手册路径。"),
    "mov:q:manual-title": (CENTRAL_OFFSET + 26, "文档手册标题", "属性质性：关联文档手册标题。"),
    # 4 Kernel Map Searcher instances (offset + 27 .. + 30)
    "mov:searcher:krspdz-builtin": (
        CENTRAL_OFFSET + 27,
        "零轮询机内建编排映射检索器（KRSPDZ_MapSearcher）",
        "驻留 KRS_Base，管理零轮询机递归主循环五阶段内建编排映射（Replace/RecyclePD/AllotPD/PushBack/Recycle）。",
    ),
    "mov:searcher:pmapset": (
        CENTRAL_OFFSET + 28,
        "引擎私有与宿主同模块映射检索器（KRSPDZ_PMapSet）",
        "最高优先级脚本映射检索器：承载 Service_Base SvcPMapTable/SvcUmsFwdTable 与 BootstrapScriptMapTable。",
    ),
    "mov:searcher:umapset": (
        CENTRAL_OFFSET + 29,
        "插件通用映射检索器（KRSPDZ_UMapSet / UniversalMapSearcher）",
        "第二优先级检索器：汇总全部已挂载插件知识库由 CoreKRSMapTable 与 DLL 导出符号桥接构建的 UMS 映射表。",
    ),
    "mov:searcher:esmlib": (
        CENTRAL_OFFSET + 30,
        "内核静态 ESM 符号映射检索器（ESM_Lib_Manage）",
        "内核基础检索器：按符号名检索静态编译进内核的 714 个基础元素/集合/意向性/流图/解决方案/算术映射。",
    ),
}


def pick_searcher_instance_si(channels):
    if "KRSPDZ_MapSearcher" in channels:
        return CENTRAL_SCHEMA_SI["mov:searcher:krspdz-builtin"][0]
    if "KRSPDZ_UMapSet" in channels:
        return CENTRAL_SCHEMA_SI["mov:searcher:umapset"][0]
    if "KRSPDZ_PMapSet" in channels:
        return CENTRAL_SCHEMA_SI["mov:searcher:pmapset"][0]
    return CENTRAL_SCHEMA_SI["mov:searcher:esmlib"][0]


def discover_provider_anchors():
    """Finds a real, unique intentionality object SI inside each provider KB so
    `<Provider>_MapOverview_KRS -> <Provider>_KRS` forms a genuine 66170 intentional dependency!"""
    dirs = kda.parse_65558_dirs()
    ent_by_dir = {d: ent for ent, d in dirs.items()}
    anchor_si_by_dir = {}
    for dname, ent in ent_by_dir.items():
        best_si = 0
        for si, _ in kda.iter_disk_objects(dname):
            if dname == "KRS_Base":
                if si == 65540:  # ShowStream in KRS_Base
                    best_si = si
                    break
            elif si >= 0x10000 and (si & 0xFFFF) >= 4:
                best_si = si
        if best_si == 0 and dname == "KRS_Base":
            best_si = 65540
        anchor_si_by_dir[dname] = (ent, best_si)
    return anchor_si_by_dir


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
        "coreTypes": ["内核映射实体类型", "映射任务概述类型", "映射文档手册类型"],
        "coreQualities": ["关联映射概述", "关联文档手册", "作用输入元素契约", "产出输出元素契约", "执行任务概述"],
        "summary": f"{kb_name}管辖私域段 0x{offset:06X}，承载 {obj_count} 个意向性对象，构建映射-概述-文档手册三元语义网络。",
    }
    services_obj = {
        "serviceMode": service_mode,
        "exportedMaps": list(exported_maps),
        "ownedSolutions": list(owned_sols),
        "acceptedTasks": list(owned_sols),
        "conceptTopics": [kb_name, kb_id, "映射概述", "作用元素契约", "文档手册关联"] + list(exported_maps[:8]),
    }
    boundary_obj = {
        "inScope": in_scope_text,
        "outOfScope": out_scope_text,
        "delegatedTo": delegated_to_dict,
        "rejectRule": (
            "仅在 --sandbox 隔离调试引擎中响应子图替换请求；正式生产流图一律拒绝激活。"
            if domain_tag.startswith("dom.debug")
            else "凡不属于本概述库管辖映射集合且不在 delegatedTo 协同委派范围内的请求，一律判定 OutOfScope(0)。"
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


def build_triad_objects_for_maps(offset, start_si, map_records, provider_anchor_si):
    """Creates 3 linked objects per map:
      si_map : MapEntity      -> links to SearcherInstance, ProviderAnchor, si_ov, si_man
      si_ov  : OverviewEntity -> links to si_map, si_man + holds domain/range elements & task summary
      si_man : ManualEntity   -> links to si_map + holds manual path, title & lan template
    """
    q_show = offset + 4
    t_map = CENTRAL_SCHEMA_SI["mov:type:map-entity"][0]
    t_ov = CENTRAL_SCHEMA_SI["mov:type:map-overview"][0]
    t_man = CENTRAL_SCHEMA_SI["mov:type:map-manual"][0]

    q_reg_srch = CENTRAL_SCHEMA_SI["mov:q:registered-in-searcher"][0]
    q_prov_kb = CENTRAL_SCHEMA_SI["mov:q:provided-by-kb"][0]
    q_has_ov = CENTRAL_SCHEMA_SI["mov:q:has-overview"][0]
    q_ov_of = CENTRAL_SCHEMA_SI["mov:q:overview-of-map"][0]
    q_doc_man = CENTRAL_SCHEMA_SI["mov:q:documented-by-manual"][0]
    q_man_cov = CENTRAL_SCHEMA_SI["mov:q:manual-covers-map"][0]

    q_sym = CENTRAL_SCHEMA_SI["mov:q:map-symbol"][0]
    q_ch = CENTRAL_SCHEMA_SI["mov:q:searcher-channels"][0]
    q_dset = CENTRAL_SCHEMA_SI["mov:q:domain-set"][0]
    q_rset = CENTRAL_SCHEMA_SI["mov:q:range-set"][0]
    q_delems = CENTRAL_SCHEMA_SI["mov:q:domain-elements"][0]
    q_relems = CENTRAL_SCHEMA_SI["mov:q:range-elements"][0]
    q_sum = CENTRAL_SCHEMA_SI["mov:q:task-summary"][0]
    q_mech = CENTRAL_SCHEMA_SI["mov:q:task-mechanism"][0]
    q_lan = CENTRAL_SCHEMA_SI["mov:q:lan-template"][0]
    q_mpath = CENTRAL_SCHEMA_SI["mov:q:manual-path"][0]
    q_mtitle = CENTRAL_SCHEMA_SI["mov:q:manual-title"][0]

    cur = start_si
    objs = []
    triad_index = []
    for rec in sorted(map_records, key=lambda r: r["name"]):
        si_map, si_ov, si_man = cur, cur + 1, cur + 2
        cur += 3
        nm = rec["name"]
        srch_si = pick_searcher_instance_si(rec["searcher_channels"])

        map_slots = {
            q_show: str_z(f"映射·{nm}"),
            Q_OF_TYPE: si_bytes(t_map),
            Q_STABLE_ID: str_z(f"mov:map:{nm}"),
            Q_DISPLAY_ZH: str_z(f"{nm}（{rec['title']}）"),
            Q_DOC: str_z(f"内核在册映射 {nm}：定义域 {rec['domain_set']} -> 值域 {rec['range_set']}。"),
            q_reg_srch: si_bytes(srch_si),
            q_has_ov: si_bytes(si_ov),
            q_doc_man: si_bytes(si_man),
            q_sym: str_z(nm),
            q_ch: str_z(rec["searcher_channels"]),
            q_dset: str_z(rec["domain_set"]),
            q_rset: str_z(rec["range_set"]),
        }
        if provider_anchor_si:
            map_slots[q_prov_kb] = si_bytes(provider_anchor_si)

        ov_slots = {
            q_show: str_z(f"概述·{nm}"),
            Q_OF_TYPE: si_bytes(t_ov),
            Q_STABLE_ID: str_z(f"mov:ov:{nm}"),
            Q_DISPLAY_ZH: str_z(rec["title"]),
            Q_DOC: str_z(rec["task_summary"]),
            q_ov_of: si_bytes(si_map),
            q_doc_man: si_bytes(si_man),
            q_delems: str_z(rec["domain_elements"]),
            q_relems: str_z(rec["range_elements"]),
            q_sum: str_z(rec["task_summary"]),
            q_mech: str_z(rec["task_mechanism"]),
            q_lan: str_z(rec["lan_template"]),
        }

        man_slots = {
            q_show: str_z(f"手册·{nm}"),
            Q_OF_TYPE: si_bytes(t_man),
            Q_STABLE_ID: str_z(f"mov:doc:{nm}"),
            Q_DISPLAY_ZH: str_z(f"{nm} 文档手册"),
            Q_DOC: str_z(f"权威手册路径：Doc/MD/{rec['manual_path']}"),
            q_man_cov: si_bytes(si_map),
            q_lan: str_z(rec["lan_template"]),
            q_mpath: str_z(rec["manual_path"]),
            q_mtitle: str_z(rec["manual_title"]),
        }

        objs.extend([(si_map, map_slots), (si_ov, ov_slots), (si_man, man_slots)])
        triad_index.append((nm, si_map, si_ov, si_man, srch_si))
    return objs, triad_index, cur


def write_overview_manual_md(kb_dir, kb_id, kb_name, offset, provider_id, provider_zh, map_records, triad_index, owned_sols=None):
    lines = [
        f"# {kb_name}（`{kb_id}`）意向性对象手册",
        "",
        f"- **私域超索引基址**：`0x{offset:06X}`（`{offset}`）",
        f"- **对应映射供给知识库**：`{provider_id}`（{provider_zh}）",
        f"- **依赖知识库**：`{provider_id}`、`{CENTRAL_KB_ID}`（{CENTRAL_KB_NAME}）",
        f"- **收录映射三元组数量**：**{len(map_records)}** 套（共 {len(map_records) * 3} 个「映射—概述—文档手册」意向性对象）",
    ]
    if owned_sols:
        lines.append(f"- **归档解决方案**：{', '.join(f'`{s}`' for s in owned_sols)}")
    lines.extend(
        [
            "",
            "## 1. 意向性网络结构（「映射 ↔ 概述 ↔ 文档手册」）",
            "",
            "本知识库通过 `MapOverview_KRS`（`0x5F0000`）定义的关系质性超索引，为所辖每一个映射构建三元互链意向性子图：",
            "1. **映射实体（`mov:map:<Name>`）**：记录映射符号名、C++ `DomainSet`/`RangeSet`、所属检索器实例链接（`mov:q:registered-in-searcher`）与供给库锚点链接（`mov:q:provided-by-kb`），并发起 `mov:q:has-overview` 指向概述实体；",
            "2. **映射概述实体（`mov:ov:<Name>`）**：记录该映射作用在哪些定义域输入元素上、产出哪些值域输出元素、执行什么核心任务及所有权机制，并发起 `mov:q:documented-by-manual` 指向手册实体；",
            "3. **文档手册实体（`mov:doc:<Name>`）**：记录 `Doc/MD/` 下的权威 Markdown 手册路径、手册标题与标准 `.lan` 四段节点调用模板，并发起 `mov:q:manual-covers-map` 回指映射实体。",
            "",
            "## 2. 映射—概述—手册超索引总表",
            "",
            "| # | 映射符号名 | 中文定位 | 映射SI → 概述SI → 手册SI | 定义域 → 值域 | 核心任务概述 | 文档手册 |",
            "|---|---|---|---|---|---|---|",
        ]
    )
    by_nm = {r["name"]: r for r in map_records}
    for idx, (nm, s_m, s_o, s_d, _) in enumerate(triad_index[:250], 1):
        r = by_nm[nm]
        sum_short = r["task_summary"].replace("|", "\\|").replace("\n", " ")
        if len(sum_short) > 72:
            sum_short = sum_short[:70] + "…"
        lines.append(
            f"| {idx} | `{nm}` | {r['title']} | `{s_m}` → `{s_o}` → `{s_d}` "
            f"| `{r['domain_set']}` → `{r['range_set']}` | {sum_short} | `Doc/MD/{r['manual_path']}` |"
        )
    if len(triad_index) > 250:
        lines.append(
            f"| … | 其余 {len(triad_index) - 250} 个映射 | 完整三元组均已持久化于同目录 `merged.txt` | — | — | 可通过 `MapOverviewQuery` / 前端点击流图节点实时检索 | — |"
        )
    lines.append("")
    write_utf8(os.path.join(kb_dir, "意向性对象手册.md"), "\n".join(lines))


def write_central_and_debug_solutions():
    """Writes `.lan/.pi` solutions for `MapOverview_KRS` and `MapOverview_Debug_KRS`."""
    c_sol_dir = os.path.join(KRS_DIR, CENTRAL_KB_ID, "solutions")
    d_sol_dir = os.path.join(KRS_DIR, DEBUG_KB_ID, "solutions")
    os.makedirs(c_sol_dir, exist_ok=True)
    os.makedirs(d_sol_dir, exist_ok=True)

    central_sols = {
        "MapOverviewLookupSource": (
            [
                "{",
                "\tMapOverviewLookupSource",
                "\t( DummyIn )",
                "\tLookupSrcOut",
                "\tPending",
                "}",
                "{",
                "\tCopyElement",
                "\tTargetMapName",
                "\tCopyMapName",
                "\tTractable",
                "\tMapOverviewLookup",
                "\t( CopyMapName )",
                "\tLookupSrcOut",
                "\tUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "DummyIn String DummyVal_MapOverviewLookupSource Unlimited Common",
                "TargetMapName String UIntAdd Unlimited Common",
                "CopyMapName String Slot_CopyMapName_MapOverviewLookupSource Unlimited Login",
                "LookupSrcOut String Slot_LookupSrcOut_MapOverviewLookupSource Unlimited Login",
            ],
        ),
        "MapOverviewLookup": (
            [
                "{",
                "\tMapOverviewLookup",
                "\t( TargetMapName )",
                "\tLookupOkCode",
                "\tPending",
                "}",
                "{",
                "\tMapSearcherEnum",
                "\t( AllTagMo )",
                "\tEnumOrdMo",
                "\tTractable",
                "\tUIntFromStream",
                "\t( ZeroTxtMo )",
                "\tIdx0Mo",
                "\tTraUntractable",
                "\tServiceOrderItemKeep",
                "\t( EnumOrdMo Idx0Mo )",
                "\tEnumOkMo",
                "\tTraUntractable",
                "\tMapOverviewResolveStep",
                "\t( TargetMapName )",
                "\tResolveCodeMo",
                "\tUntractable",
                "\tUIntAdd",
                "\t( EnumOkMo ResolveCodeMo )",
                "\tLookupOkCode",
                "\tTraUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "TargetMapName String Slot_TargetMapName_MoLookup Unlimited Login",
                "AllTagMo String all Unlimited Common",
                "ZeroTxtMo String 0 Unlimited Common",
                "EnumOrdMo String Slot_EnumOrdMo_MoLookup Unlimited Login",
                "Idx0Mo String Slot_Idx0Mo_MoLookup Unlimited Login",
                "EnumOkMo String Slot_EnumOkMo_MoLookup Unlimited Login",
                "ResolveCodeMo String Slot_ResolveCodeMo_MoLookup Unlimited Login",
                "LookupOkCode String Slot_LookupOkCode_MoLookup Unlimited Login",
            ],
        ),
        "MapOverviewResolveStep": (
            [
                "{",
                "\tMapOverviewResolveStep",
                "\t( TargetMapName )",
                "\tResolveCodeMo",
                "\tPending",
                "}",
                "{",
                "\tMapOverviewQuery",
                "\t( TargetMapName )",
                "\tQueryOrdMo",
                "\tTractable",
                "\tUIntFromStream",
                "\t( ZeroTxtMoR )",
                "\tIdx0MoR",
                "\tTraUntractable",
                "\tServiceOrderItemKeep",
                "\t( QueryOrdMo Idx0MoR )",
                "\tResolveCodeMo",
                "\tTraUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "TargetMapName String Slot_TargetMapName_MoResolve Unlimited Login",
                "ZeroTxtMoR String 0 Unlimited Common",
                "QueryOrdMo String Slot_QueryOrdMo_MoResolve Unlimited Login",
                "Idx0MoR String Slot_Idx0MoR_MoResolve Unlimited Login",
                "ResolveCodeMo String Slot_ResolveCodeMo_MoResolve Unlimited Login",
            ],
        ),
        "MapOverviewMaintainSource": (
            [
                "{",
                "\tMapOverviewMaintainSource",
                "\t( DummyIn )",
                "\tMaintainSrcOut",
                "\tPending",
                "}",
                "{",
                "\tCopyElement",
                "\tScopeTagMo",
                "\tCopyScopeMo",
                "\tTractable",
                "\tMapOverviewMaintain",
                "\t( CopyScopeMo )",
                "\tMaintainSrcOut",
                "\tUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "DummyIn String DummyVal_MapOverviewMaintainSource Unlimited Common",
                "ScopeTagMo String all Unlimited Common",
                "CopyScopeMo String Slot_CopyScopeMo_MapOverviewMaintainSource Unlimited Login",
                "MaintainSrcOut String Slot_MaintainSrcOut_MapOverviewMaintainSource Unlimited Login",
            ],
        ),
        "MapOverviewMaintain": (
            [
                "{",
                "\tMapOverviewMaintain",
                "\t( ScopeTagMo )",
                "\tMaintainOkCode",
                "\tPending",
                "}",
                "{",
                "\tCopyElement",
                "\tScopeTagMo",
                "\tScopeCopyMo",
                "\tTractable",
                "\tMapOverviewAuditStep",
                "\t( ScopeCopyMo )",
                "\tAuditCodeMo",
                "\tUntractable",
                "\tCopyElement",
                "\tAuditCodeMo",
                "\tMaintainOkCode",
                "\tTraUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "ScopeTagMo String Slot_ScopeTagMo_MoMaintain Unlimited Login",
                "ScopeCopyMo String Slot_ScopeCopyMo_MoMaintain Unlimited Login",
                "AuditCodeMo String Slot_AuditCodeMo_MoMaintain Unlimited Login",
                "MaintainOkCode String Slot_MaintainOkCode_MoMaintain Unlimited Login",
            ],
        ),
        "MapOverviewAuditStep": (
            [
                "{",
                "\tMapOverviewAuditStep",
                "\t( ScopeCopyMo )",
                "\tAuditOkOut",
                "\tPending",
                "}",
                "{",
                "\tMapOverviewAudit",
                "\t( ScopeCopyMo )",
                "\tRawAuditOrd",
                "\tTractable",
                "\tUIntFromStream",
                "\t( ZeroTxtMoA )",
                "\tIdx0MoA",
                "\tTraUntractable",
                "\tServiceOrderItemKeep",
                "\t( RawAuditOrd Idx0MoA )",
                "\tAuditOkOut",
                "\tTraUntractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "ScopeCopyMo String Slot_ScopeCopyMo_MoAuditStep Unlimited Login",
                "ZeroTxtMoA String 0 Unlimited Common",
                "RawAuditOrd String Slot_RawAuditOrd_MoAuditStep Unlimited Login",
                "Idx0MoA String Slot_Idx0MoA_MoAuditStep Unlimited Login",
                "AuditOkOut String Slot_AuditOkOut_MoAuditStep Unlimited Login",
            ],
        ),
    }

    for stem, (lan_l, pi_l) in central_sols.items():
        for target_d in (c_sol_dir, SOL_DIR):
            write_utf8(os.path.join(target_d, stem + ".lan"), "\n".join(lan_l) + "\n")
            write_utf8(os.path.join(target_d, stem + ".pi"), "\n".join(pi_l) + "\n")

    debug_sols = {
        "MapOverviewResolveStep_DbgReplace": (
            [
                "{",
                "\tMapOverviewResolveStep",
                "\t( TargetMapName )",
                "\tResolveCodeMo",
                "\tPending",
                "}",
                "{",
                "\tMapOverviewDebugSim",
                "\t( SimKeyS SimDefaultOut )",
                "\tResolveCodeMo",
                "\tTractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "Engine SuperIndex 2 Unlimited Common",
                "TargetMapName String Slot_TargetMapName_MapOverviewResolveStep_DbgReplace Unlimited Login",
                "ResolveCodeMo String Slot_ResolveCodeMo_MapOverviewResolveStep_DbgReplace Unlimited Login",
                "SimKeyS String MapOverviewResolveStep Unlimited Common",
                "SimDefaultOut UInt 10 Unlimited Common",
            ],
        ),
        "MapOverviewAuditStep_DbgReplace": (
            [
                "{",
                "\tMapOverviewAuditStep",
                "\t( ScopeCopyMo )",
                "\tAuditOkOut",
                "\tPending",
                "}",
                "{",
                "\tMapOverviewDebugSim",
                "\t( SimKeyS SimDefaultOut )",
                "\tAuditOkOut",
                "\tTractable",
                "}",
            ],
            [
                "EmptyElement EmptyElement Null Unlimited Common",
                "Engine SuperIndex 2 Unlimited Common",
                "ScopeCopyMo String Slot_ScopeCopyMo_MapOverviewAuditStep_DbgReplace Unlimited Login",
                "AuditOkOut String Slot_AuditOkOut_MapOverviewAuditStep_DbgReplace Unlimited Login",
                "SimKeyS String MapOverviewAuditStep Unlimited Common",
                "SimDefaultOut UInt 20 Unlimited Common",
            ],
        ),
    }

    for stem, (lan_l, pi_l) in debug_sols.items():
        write_utf8(os.path.join(d_sol_dir, stem + ".lan"), "\n".join(lan_l) + "\n")
        write_utf8(os.path.join(d_sol_dir, stem + ".pi"), "\n".join(pi_l) + "\n")

    return list(central_sols.keys()), list(debug_sols.keys())


def spawn_isolated_daemon(work_root, include_all_catalog=True):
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
    # Copy KRS_Base + 18 seeds + plugin DLL KBs so UMS is 100% populated!
    cat = json.load(open(REG_PATH, encoding="utf-8"))
    needed_dirs = {"KRS_Base"}
    selected_entries = []
    for e in cat["entries"]:
        if include_all_catalog:
            if not e["kbId"].endswith("_MapOverview_KRS") and e["kbId"] not in (CENTRAL_KB_ID, DEBUG_KB_ID):
                needed_dirs.add(e["kbId"])
                selected_entries.append(e)
        else:
            if e.get("isSeed") or (e.get("artifact") or {}).get("hasDll"):
                needed_dirs.add(e["kbId"])
                selected_entries.append(e)
    for d in needed_dirs:
        sd = os.path.join(KRS_DIR, d)
        if os.path.isdir(sd):
            shutil.copytree(sd, os.path.join(work_root, "KRS", d))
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
    return proc, logf, exch


def fold_archive_scatter_into_merged(kb_dir):
    import krs_fold_si as kf

    mp = os.path.join(kb_dir, "merged.txt")
    recs = kf.merged_records(mp) if os.path.isfile(mp) else []
    mrec = {si: body for si, body in recs}
    rem_scatter = sorted(
        (int(fn[:-4]), fn)
        for fn in os.listdir(kb_dir)
        if fn.endswith(".txt") and fn[:-4].isdigit()
    )
    for si, fn in rem_scatter:
        mrec[si] = open(os.path.join(kb_dir, fn), "rb").read()
    # Update SIIDI (offset+3) and One_SuperIndex (offset+1) max_si so archived 0x27 slots are inside ISID!
    all_sis = sorted(mrec.keys())
    offset = all_sis[0] & 0xFFFF0000
    max_si = all_sis[-1]
    q_canned = offset + 2
    q_show = offset + 4
    b_off0 = si_bytes(offset + 0)
    b_off1 = si_bytes(offset + 1)
    b_max = si_bytes(max_si)
    mrec[offset + 1] = encode_object_body(
        {
            q_canned: struct.pack("<I", 1) + len_prefixed(b_off1) + len_prefixed(b_off0) + len_prefixed(b_max),
            q_show: str_z("占用区间记录"),
        }
    )
    mrec[offset + 3] = encode_object_body(
        {
            q_canned: struct.pack("<I", 1) + len_prefixed(b_off0) + len_prefixed(b_max),
            q_show: str_z("信息链记录"),
        }
    )
    kf.write_merged(mp, [(si, mrec[si]) for si in sorted(mrec.keys())])
    for _, fn in rem_scatter:
        os.remove(os.path.join(kb_dir, fn))


def cmd_build_all(_args):
    import svc

    cpp_defs = scan_cpp_map_definitions()
    doc_manuals = scan_existing_doc_manuals()
    log(f"[SCAN] Parsed {len(cpp_defs)} C++ Map definitions and {len(doc_manuals)} existing Doc/MD map manuals.")

    # Step 1: Boot isolated builder daemon with all seed + DLL KBs mounted to introspect live 4 MapSearchers
    work_root = os.path.join(tempfile.gettempdir(), f"qa_map_ov_builder_{os.getpid()}")
    if os.path.isdir(work_root):
        shutil.rmtree(work_root, ignore_errors=True)
    proc, logf, exch = spawn_isolated_daemon(work_root, include_all_catalog=False)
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
        assert ready, "Builder daemon failed to start"

        ok_enum, pay_enum = svc.call("map.searcher.list", {"searcher": "all"}, timeout=30, quiet=True)
        assert ok_enum, f"map.searcher.list failed: {pay_enum}"
        enum_py = epi.to_py(pay_enum)
        live_items = enum_py.get("items") or []
        log(f"[LIVE-ENUM] Kernel 4 MapSearchers returned {len(live_items)} unique registered Maps!")

        # Synthesize complete semantic records & write any missing Markdown manuals
        all_records = []
        by_provider = collections.defaultdict(list)
        provider_zh_map = {p: p_nm for p, _, _, _, p_nm in PROVIDER_OVERVIEW_DEFS}
        provider_zh_map[CENTRAL_KB_ID] = CENTRAL_KB_NAME

        created_manuals = 0
        for item in live_items:
            rec = synthesize_complete_record(item, cpp_defs, doc_manuals)
            all_records.append(rec)
            by_provider[rec["provider_kb"]].append(rec)
            if author_missing_manual_file(rec, provider_zh_map.get(rec["provider_kb"], rec["provider_kb"])):
                created_manuals += 1
        log(f"[MANUALS] Verified 100% Doc/MD manuals on disk (newly authored {created_manuals} missing manuals).")

        # Verify every provider bucket has a dedicated overview KB (or CENTRAL_KB_ID)
        for prov_k in sorted(by_provider.keys()):
            assert prov_k == CENTRAL_KB_ID or prov_k in PROVIDER_TO_OV_DEF, f"Unmapped provider {prov_k}"
            log(f"  Provider {prov_k:28s} -> {len(by_provider[prov_k]):3d} maps")

        # Write `.lan/.pi` solutions for MapOverview_KRS and MapOverview_Debug_KRS
        central_sol_stems, debug_sol_stems = write_central_and_debug_solutions()

        # Archive `.lan/.pi` solutions for MapOverview_KRS and MapOverview_Debug_KRS in builder daemon!
        archived_dirs = {}
        ok_kl0, kl_raw0 = svc.call("kbase.list", {}, timeout=20, quiet=True)
        mounted_by_nm = {r.get("name"): int(r.get("id") or 0) for r in (epi.to_py(kl_raw0) if ok_kl0 else []) if isinstance(r, dict)}
        for kb_id, kb_nm, kb_off, stems in [
            (CENTRAL_KB_ID, CENTRAL_KB_NAME, CENTRAL_OFFSET, central_sol_stems),
            (DEBUG_KB_ID, DEBUG_KB_NAME, DEBUG_OFFSET, debug_sol_stems),
        ]:
            if mounted_by_nm.get(kb_nm):
                svc.call("assist.kb.unregister", {"entry": mounted_by_nm[kb_nm]}, timeout=15, quiet=True)
            b_kb_dir = os.path.join(work_root, "KRS", kb_id)
            if os.path.isdir(b_kb_dir):
                shutil.rmtree(b_kb_dir, ignore_errors=True)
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
                ok_ls, ls_raw = svc.call("kbase.list", {}, timeout=20, quiet=True)
                assert ok_ls
                hit = [r for r in epi.to_py(ls_raw) if r.get("name") == kb_nm][0]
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
            archived_dirs[kb_id] = os.path.join(work_root, "KRS", kb_id)

        try:
            svc.call("service.shutdown", {}, timeout=3, quiet=True)
        except Exception:
            pass
        time.sleep(0.3)
        proc.kill()
        logf.close()

        # Copy archived scatter objects (> offset + 39) from builder for MapOverview_KRS & MapOverview_Debug_KRS
        central_arch_scatter = {}
        debug_arch_scatter = {}
        for kb_id, target_dict in [(CENTRAL_KB_ID, central_arch_scatter), (DEBUG_KB_ID, debug_arch_scatter)]:
            bdir = archived_dirs[kb_id]
            for fn in os.listdir(bdir):
                if fn.endswith(".txt") and fn[:-4].isdigit():
                    si_v = int(fn[:-4])
                    if (si_v & 0xFFFF) >= 40:
                        target_dict[si_v] = open(os.path.join(bdir, fn), "rb").read()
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
        svc.REQD, svc.RSPD = old_reqd, old_rspd
        try:
            if os.path.lexists(doc_md_junc):
                os.rmdir(doc_md_junc)
        except Exception:
            pass
        shutil.rmtree(work_root, ignore_errors=True)

    # Step 2: Discover existing catalog UIDs & provider intentionality anchor SIs
    cat_doc = json.load(open(REG_PATH, encoding="utf-8"))
    existing_uid_by_id = {
        e.get("kbId"): int((e.get("anchoring") or {}).get("anchorUid") or 0)
        for e in cat_doc["entries"]
        if e.get("kbId")
    }
    old_entries = [
        e
        for e in cat_doc["entries"]
        if e.get("kbId") not in (CENTRAL_KB_ID, DEBUG_KB_ID)
        and not str(e.get("kbId", "")).endswith("_MapOverview_KRS")
    ]
    used_uids = {int((e.get("anchoring") or {}).get("anchorUid") or 0) for e in old_entries}
    next_uid = 68100

    def alloc_stable_uid(kb_id):
        nonlocal next_uid
        prev = existing_uid_by_id.get(kb_id, 0)
        if prev >= 68100 and prev not in used_uids:
            used_uids.add(prev)
            return prev
        while next_uid in used_uids:
            next_uid += 1
        u = next_uid
        used_uids.add(u)
        next_uid += 1
        return u

    central_uid = alloc_stable_uid(CENTRAL_KB_ID)
    debug_uid = alloc_stable_uid(DEBUG_KB_ID)
    ov_uids = {}
    for prov_id, ov_id, _, _, _ in PROVIDER_OVERVIEW_DEFS:
        ov_uids[ov_id] = alloc_stable_uid(ov_id)

    provider_anchors = discover_provider_anchors()
    new_catalog_entries = []
    frontend_json_map = {}

    # --- A) Build Central `MapOverview_KRS` (0x5F0000) ---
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
        if sid.startswith("mov:searcher:"):
            slots[Q_OF_TYPE] = si_bytes(CENTRAL_SCHEMA_SI["mov:type:map-searcher"][0])
        c_extra.append((si_u, slots))

    # Add upstream anchor reference to Service_KRS & CategoryService_KRS so ConnInfo 66170 is 100% real
    svc_ent, svc_anc = provider_anchors["Service_KRS"]
    cat_ent, cat_anc = provider_anchors["CategoryService_KRS"]
    c_extra.append(
        (
            CENTRAL_OFFSET + 31,
            {
                q_c_show: str_z("宿主服务与范畴协同锚点"),
                Q_STABLE_ID: str_z("mov:anchor:service-category"),
                Q_DISPLAY_ZH: str_z("宿主服务与范畴协同锚点"),
                Q_DOC: str_z("显式锚定 Service_KRS 与 CategoryService_KRS 上游能力对象。"),
                CENTRAL_SCHEMA_SI["mov:q:provided-by-kb"][0]: si_bytes(svc_anc),
                CENTRAL_OFFSET + 2: si_bytes(cat_anc),
            },
        )
    )
    # Build triads for MapOverview_KRS's own 4 primitives starting after max archive SI (e.g. +120)
    max_c_arch = max(central_arch_scatter.keys()) if central_arch_scatter else (CENTRAL_OFFSET + 80)
    c_triad_start = max(max_c_arch + 1, CENTRAL_OFFSET + 120)
    c_own_maps = by_provider.get(CENTRAL_KB_ID, [])
    c_triads, c_triad_idx, c_after = build_triad_objects_for_maps(
        CENTRAL_OFFSET, c_triad_start, c_own_maps, CENTRAL_OFFSET + 31
    )
    c_extra.extend(c_triads)
    c_conn_obj, c_cat_obj = build_conn_and_category_objects(
        CENTRAL_OFFSET,
        CENTRAL_KB_ID,
        CENTRAL_KB_NAME,
        central_uid,
        6 + len(c_extra) + len(central_arch_scatter) + 2,
        intent_target_counts={svc_ent: 1, cat_ent: 1},
        script_target_counts={2: 2, svc_ent: 2, 65595: 1},
        domain_tag="dom.service|映射检索器内省与概述元网络|primitive+solution",
        service_mode="PrimitiveAndSolution",
        exported_maps=["MapSearcherEnum", "MapOverviewQuery", "MapOverviewSync", "MapOverviewAudit"],
        owned_sols=central_sol_stems,
        in_scope_text="定义四大内核映射检索器实例及『映射—概述—文档手册』三元关系词表，提供检索器实时内省、三元链检索、同步与全覆盖审计原语及解决方案。",
        out_scope_text="不替代各业务知识库自身的算子执行实现；各供给库映射的具体概述条目分载于对应 <Provider>_MapOverview_KRS。",
        delegated_to_dict={
            "Service_KRS": "服务知识库：TLV 服务交换与序列取值协同",
            "CategoryService_KRS": "范畴服务知识库：知识库范畴边界核定协同",
            "KRS_Base": "系统内核知识库：基础元素拷贝与算术原语协同",
        },
        conn_si=c_after,
        cat_si=c_after + 1,
    )
    c_extra.extend([c_conn_obj, c_cat_obj])

    # Assemble MapOverview_KRS merged.txt including archived solution scatter records!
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
    write_overview_manual_md(
        c_dir, CENTRAL_KB_ID, CENTRAL_KB_NAME, CENTRAL_OFFSET,
        CENTRAL_KB_ID, CENTRAL_KB_NAME, c_own_maps, c_triad_idx, central_sol_stems,
    )
    for nm, s_m, s_o, s_d, s_srch in c_triad_idx:
        r = next(x for x in c_own_maps if x["name"] == nm)
        frontend_json_map[nm] = format_frontend_entry(
            r, CENTRAL_KB_ID, CENTRAL_KB_NAME, CENTRAL_KB_ID, CENTRAL_KB_NAME, s_m, s_o, s_d, s_srch, CENTRAL_OFFSET + 31
        )

    c_sha = pub.compute_dir_manifest_sha256(c_dir)
    new_catalog_entries.append(
        make_catalog_entry(
            CENTRAL_KB_ID, CENTRAL_KB_NAME, central_uid, CENTRAL_OFFSET,
            depends=[65595, 65618, 65623, 65638, 65633, 66231],
            depend_ids=["Bootstrap_KRS", "Constant_KRS", "Service_KRS", "Assist_KRS", "Workshop_KRS", "CategoryService_KRS"],
            has_solutions=True, load_profile="SolutionLib", sha=c_sha,
            domain="dom.service",
            summary="映射概述中心知识库：构建内核四大映射检索器与『映射-概述-文档手册』意向性元网络及全覆盖审计解决方案。",
            keywords=f"{CENTRAL_KB_ID} {CENTRAL_KB_NAME} MapSearcherEnum MapOverviewQuery MapOverviewSync MapOverviewAudit 映射概述 映射检索器 文档手册",
        )
    )

    # --- B) Build Companion `MapOverview_Debug_KRS` (0x7A0000) ---
    d_dir = os.path.join(KRS_DIR, DEBUG_KB_ID)
    os.makedirs(d_dir, exist_ok=True)
    sbx_dbg_ent, sbx_dbg_anc = provider_anchors["SandboxDebug_KRS"]
    max_d_arch = max(debug_arch_scatter.keys()) if debug_arch_scatter else (DEBUG_OFFSET + 80)
    d_cur = max(max_d_arch + 1, DEBUG_OFFSET + 100)
    d_extra = [
        (
            DEBUG_OFFSET + 6,
            {
                DEBUG_OFFSET + 4: str_z("映射概述沙盒替换锚点"),
                Q_STABLE_ID: str_z("movdbg:anchor:targets"),
                Q_DISPLAY_ZH: str_z("映射概述沙盒替换锚点"),
                Q_DOC: str_z("锚定 MapOverview_KRS 与 SandboxDebug_KRS 以验证父子拆分子图替换。"),
                CENTRAL_SCHEMA_SI["mov:q:registered-in-searcher"][0]: si_bytes(CENTRAL_SCHEMA_SI["mov:searcher:pmapset"][0]),
                CENTRAL_SCHEMA_SI["mov:q:provided-by-kb"][0]: si_bytes(sbx_dbg_anc),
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
        domain_tag="dom.debug|映射概述子图替换检验|debug_sim",
        service_mode="DebugSimulation",
        exported_maps=["MapOverviewDebugSim"],
        owned_sols=debug_sol_stems,
        in_scope_text="在隔离沙盒中提供 MapOverviewResolveStep_DbgReplace 与 MapOverviewAuditStep_DbgReplace，检验 MapOverviewLookup 与 MapOverviewMaintain 父方案拆分正确性。",
        out_scope_text="不参与正式生产问答流图匹配。",
        delegated_to_dict={
            CENTRAL_KB_ID: f"{CENTRAL_KB_NAME}：提供被测父方案与映射概述契约",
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
                f"- **归档调试替换方案**：`MapOverviewResolveStep_DbgReplace`、`MapOverviewAuditStep_DbgReplace`",
                f"- **专属模拟原语**：`MapOverviewDebugSim`",
                "",
            ]
        ),
    )
    d_sha = pub.compute_dir_manifest_sha256(d_dir)
    new_catalog_entries.append(
        make_catalog_entry(
            DEBUG_KB_ID, DEBUG_KB_NAME, debug_uid, DEBUG_OFFSET,
            depends=[central_uid, sbx_dbg_ent],
            depend_ids=[CENTRAL_KB_ID, "SandboxDebug_KRS"],
            has_solutions=True, load_profile="SolutionLib", sha=d_sha,
            domain="dom.debug",
            summary=f"{DEBUG_KB_NAME}：提供 MapOverviewDebugSim 与子图替换方案检验映射概述父子拆分流程。",
            keywords=f"{DEBUG_KB_ID} {DEBUG_KB_NAME} MapOverviewDebugSim 调试 替换",
        )
    )

    # --- C) Build All 30 Dedicated `<Provider>_MapOverview_KRS` (0x800000 .. 0x9D0000) ---
    for prov_id, ov_id, ov_name, ov_off, prov_zh in PROVIDER_OVERVIEW_DEFS:
        ov_uid = ov_uids[ov_id]
        prov_ent, prov_anc_si = provider_anchors.get(prov_id, (2, 65540))
        prov_maps = by_provider.get(prov_id, [])
        assert len(prov_maps) > 0, f"Provider {prov_id} has 0 maps assigned!"

        ov_dir = os.path.join(KRS_DIR, ov_id)
        if os.path.isdir(ov_dir):
            shutil.rmtree(ov_dir)
        os.makedirs(ov_dir, exist_ok=True)

        triad_objs, triad_idx, next_si = build_triad_objects_for_maps(
            ov_off, ov_off + 6, prov_maps, prov_anc_si
        )
        # Intentional dependency targets: every MapEntity points to MapOverview_KRS (central_uid) AND <Provider>_KRS (prov_ent)
        intent_counts = {central_uid: len(prov_maps), prov_ent: len(prov_maps)}
        conn_obj, cat_obj = build_conn_and_category_objects(
            ov_off,
            ov_id,
            ov_name,
            ov_uid,
            6 + len(triad_objs) + 2,
            intent_target_counts=intent_counts,
            script_target_counts={},
            domain_tag="dom.paradigm_doc|专属映射概述网络|concept",
            service_mode="ConceptGraph",
            exported_maps=[],
            owned_sols=[],
            in_scope_text=f"专职维护 {prov_zh}（{prov_id}）对外提供的 {len(prov_maps)} 个映射的『映射实体—任务概述—文档手册』三元意向性网络。",
            out_scope_text=f"不重复实现 {prov_id} 的底层 C++ 算子逻辑，亦不跨越管辖其他知识库的私有映射。",
            delegated_to_dict={
                prov_id: f"{prov_zh}：提供被描述的 {len(prov_maps)} 个可执行映射本体",
                CENTRAL_KB_ID: f"{CENTRAL_KB_NAME}：提供四大映射检索器实例、三元关系质性词表与统一查询/审计原语",
            },
            conn_si=next_si,
            cat_si=next_si + 1,
        )
        all_ov_extra = triad_objs + [conn_obj, cat_obj]
        ov_recs, _ = build_clean_merged_kb_records(ov_off, all_ov_extra)
        kme.write_records(os.path.join(ov_dir, "merged.txt"), ov_recs)
        write_utf8(os.path.join(ov_dir, "_version.txt"), "version=1.0.0\n")
        write_overview_manual_md(
            ov_dir, ov_id, ov_name, ov_off, prov_id, prov_zh, prov_maps, triad_idx
        )

        for nm, s_m, s_o, s_d, s_srch in triad_idx:
            r = next(x for x in prov_maps if x["name"] == nm)
            frontend_json_map[nm] = format_frontend_entry(
                r, prov_id, prov_zh, ov_id, ov_name, s_m, s_o, s_d, s_srch, prov_anc_si
            )

        dep_uids = [central_uid] if prov_id == "KRS_Base" else [prov_ent, central_uid]
        dep_ids = [CENTRAL_KB_ID] if prov_id == "KRS_Base" else [prov_id, CENTRAL_KB_ID]
        sample_kw = " ".join(x["name"] for x in prov_maps[:18])
        ov_sha = pub.compute_dir_manifest_sha256(ov_dir)
        new_catalog_entries.append(
            make_catalog_entry(
                ov_id, ov_name, ov_uid, ov_off,
                depends=dep_uids,
                depend_ids=dep_ids,
                has_solutions=False, load_profile="PureData", sha=ov_sha,
                domain="dom.map_overview",
                summary=f"{ov_name}：通过意向性网络维护 {prov_zh}（{prov_id}）全部 {len(prov_maps)} 个映射的作用元素契约、任务概述与文档手册关联。",
                keywords=f"{ov_id} {ov_name} {prov_id} {prov_zh} 映射概述 {sample_kw}",
            )
        )
        log(f"  [BUILT] {ov_id:38s} uid={ov_uid} off=0x{ov_off:06X} maps={len(prov_maps):3d} objects={len(ov_recs):4d}")

    # Step 3: Update `kb_catalog.json`, `kb_conninfo_truth.json`, `dbg_cases.all.json`, and `前端网页/app/data/map-overviews.json`
    merged_entries = old_entries + new_catalog_entries
    merged_entries.sort(key=lambda e: int((e.get("anchoring") or {}).get("anchorUid") or 0))
    write_utf8(
        REG_PATH,
        json.dumps({"schemaVersion": 1, "entries": merged_entries}, ensure_ascii=False, indent=2) + "\n",
    )

    truth_path = os.path.join(HERE, "kb_conninfo_truth.json")
    truth_rows = json.load(open(truth_path, encoding="utf-8")) if os.path.isfile(truth_path) else []
    new_names = {CENTRAL_KB_NAME, DEBUG_KB_NAME} | {ov_nm for _, _, ov_nm, _, _ in PROVIDER_OVERVIEW_DEFS}
    truth_rows = [r for r in truth_rows if r.get("lib") not in new_names]
    truth_rows.append({"lib": CENTRAL_KB_NAME, "has_intent": True, "has_script": True})
    truth_rows.append({"lib": DEBUG_KB_NAME, "has_intent": True, "has_script": True})
    for _, _, ov_nm, _, _ in PROVIDER_OVERVIEW_DEFS:
        truth_rows.append({"lib": ov_nm, "has_intent": True, "has_script": False})
    write_utf8(truth_path, json.dumps(truth_rows, ensure_ascii=False, indent=1) + "\n")

    update_dbg_cases_all_json()

    fe_ov_path = os.path.join(ROOT, "前端网页", "app", "data", "map-overviews.json")
    write_utf8(
        fe_ov_path,
        json.dumps(
            {
                "schemaVersion": 1,
                "centralKBId": CENTRAL_KB_ID,
                "overviewKBCount": 1 + len(PROVIDER_OVERVIEW_DEFS),
                "totalMaps": len(frontend_json_map),
                "maps": dict(sorted(frontend_json_map.items())),
            },
            ensure_ascii=False,
            indent=1,
        )
        + "\n",
    )
    log(f"[FRONTEND-INDEX] Wrote {len(frontend_json_map)} map overviews -> {fe_ov_path}")

    # Step 4: Live Kernel Audit Proof (`map.overview.audit` == 100% covered, 0 missing, 0 broken manuals!)
    run_live_audit_check()


def format_frontend_entry(r, prov_id, prov_zh, ov_id, ov_nm, s_m, s_o, s_d, s_srch, prov_anc):
    return {
        "name": r["name"],
        "title": r["title"],
        "providerKBId": prov_id,
        "providerKBName": prov_zh,
        "overviewKBId": ov_id,
        "overviewKBName": ov_nm,
        "mapEntitySI": s_m,
        "overviewEntitySI": s_o,
        "manualEntitySI": s_d,
        "searcherInstanceSI": s_srch,
        "providerAnchorSI": prov_anc,
        "searcherChannels": r["searcher_channels"],
        "domainSet": r["domain_set"],
        "rangeSet": r["range_set"],
        "domainElements": r["domain_elements"],
        "rangeElements": r["range_elements"],
        "taskSummary": r["task_summary"],
        "taskMechanism": r["task_mechanism"],
        "lanTemplate": r["lan_template"],
        "manualPath": r["manual_path"],
        "manualTitle": r["manual_title"],
    }


def make_catalog_entry(
    kb_id, name, uid, offset, depends, depend_ids, has_solutions, load_profile, sha, domain, summary, keywords
):
    prev_e = {}
    if os.path.isfile(REG_PATH):
        try:
            with open(REG_PATH, encoding="utf-8") as _rf:
                for it in json.load(_rf).get("entries", []):
                    if it.get("kbId") == kb_id:
                        prev_e = it
                        break
        except Exception:
            prev_e = {}
    prev_art = dict(prev_e.get("artifact") or {})
    prev_vi = dict(prev_e.get("versionInfo") or {})
    is_central_dll = kb_id == CENTRAL_KB_ID or bool(prev_art.get("hasDll"))
    dll_path = prev_art.get("dllPath") or ("..\\..\\x64\\Debug\\MapOverview_Base.dll" if kb_id == CENTRAL_KB_ID else "")
    eff_profile = "FullFeatured" if is_central_dll else load_profile
    prev_vi.setdefault("rev", 2)
    prev_vi.setdefault("semver", "1.1.0")
    prev_vi["manifestSha256"] = sha
    prev_vi.setdefault("originChannel", "local")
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
            "hasDll": bool(is_central_dll),
            "dllPath": dll_path if is_central_dll else "",
            "hasSolutions": bool(has_solutions),
            "hasBranchFilters": False,
            "isLocalized": True,
            "loadProfile": eff_profile,
        },
        "dependencies": {
            "depends": [int(x) for x in depends],
            "dependKBIds": list(depend_ids),
        },
        "versionInfo": prev_vi,
        "evalProfile": {
            "domain": domain,
            "summary": summary,
            "keywordsText": keywords,
        },
    }


def update_dbg_cases_all_json():
    cases_path = os.path.join(HERE, "dbg_cases.all.json")
    if not os.path.isfile(cases_path):
        return
    doc = json.load(open(cases_path, encoding="utf-8"))
    cases = [
        c
        for c in doc.get("cases", [])
        if c.get("debugKB") != DEBUG_KB_ID and c.get("owner") != DEBUG_KB_ID
    ]
    cases.extend(
        [
            {
                "id": "mapov_lookup_split",
                "owner": DEBUG_KB_ID,
                "targetKb": CENTRAL_KB_ID,
                "name": "MapOverviewLookupSource",
                "stem": "MapOverviewLookupSource",
                "rounds": 160,
                "args": {},
                "stubs": {
                    "MapOverviewResolveStep": {
                        "stem": "MapOverviewResolveStep_DbgReplace",
                        "out": 10,
                    }
                },
                "expect": {"LookupSrcOut": 11},
                "expectStubs": ["MapOverviewResolveStep"],
                "note": "检验映射概述知识库 MapOverviewLookup 枚举四类检索器后拆分为 MapOverviewResolveStep 三元溯源子任务并汇聚（1+10=11）。",
            },
            {
                "id": "mapov_maintain_split",
                "owner": DEBUG_KB_ID,
                "targetKb": CENTRAL_KB_ID,
                "name": "MapOverviewMaintainSource",
                "stem": "MapOverviewMaintainSource",
                "rounds": 160,
                "args": {},
                "stubs": {
                    "MapOverviewAuditStep": {
                        "stem": "MapOverviewAuditStep_DbgReplace",
                        "out": 20,
                    }
                },
                "expect": {"MaintainSrcOut": 20},
                "expectStubs": ["MapOverviewAuditStep"],
                "note": "检验映射概述知识库 MapOverviewMaintain 拆分为 MapOverviewAuditStep 全量映射概述与手册完备性审计子任务并收敛。",
            },
        ]
    )
    doc["cases"] = cases
    out_txt = json.dumps(doc, ensure_ascii=False, indent=2) + "\n"
    write_utf8(cases_path, out_txt)
    mirror_cases = os.path.join(ROOT, "前端网页", "app", "server", "data", "dbg_cases.all.json")
    if os.path.isdir(os.path.dirname(mirror_cases)):
        write_utf8(mirror_cases, out_txt)


def run_live_audit_check():
    import svc
    import kb_lifecycle_e2e as kle

    kle.kill_any_service_base()
    work_root = os.path.join(tempfile.gettempdir(), f"qa_map_ov_audit_{os.getpid()}")
    if os.path.isdir(work_root):
        shutil.rmtree(work_root, ignore_errors=True)
    # Minimal fast audit sandbox with all new *_MapOverview_KRS + seeds + plugin DLL KBs!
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
    cat = json.load(open(REG_PATH, encoding="utf-8"))
    keep_entries = []
    keep_dirs = {"KRS_Base"}
    for e in cat["entries"]:
        kid = e["kbId"]
        if (
            e.get("isSeed")
            or (e.get("artifact") or {}).get("hasDll")
            or kid in (CENTRAL_KB_ID, DEBUG_KB_ID, "SandboxDebug_KRS", "Math_KRS", "Calc_KRS", "Calc_Service_KRS")
            or kid.endswith("_MapOverview_KRS")
        ):
            keep_entries.append(e)
            keep_dirs.add(kid)
    for d in keep_dirs:
        sd = os.path.join(KRS_DIR, d)
        if os.path.isdir(sd):
            shutil.copytree(sd, os.path.join(work_root, "KRS", d))
    shutil.copytree(SOL_DIR, os.path.join(work_root, "KRS", "Data", "KRS_Solution"))
    write_utf8(
        os.path.join(work_root, "KRS", "Data", "KB_Registry", "kb_catalog.json"),
        json.dumps({"schemaVersion": 1, "entries": keep_entries}, ensure_ascii=False, indent=2) + "\n",
    )
    exch = os.path.join(work_root, "KRS", "Service_Exchange")
    os.makedirs(os.path.join(exch, "requests"), exist_ok=True)
    os.makedirs(os.path.join(exch, "responses"), exist_ok=True)
    write_utf8(os.path.join(exch, "allow_post.txt"), "*\n")

    exe = os.path.join(work_root, "x64", "Release", "Service_Base.exe")
    logf = open(os.path.join(work_root, "audit.log"), "wb")
    proc = subprocess.Popen(
        [exe, "--daemon", "--sandbox"],
        cwd=os.path.dirname(exe),
        env=dict(os.environ, QI_GUI_HEADLESS="1", QA_ALLOW_ALL_POST="1"),
        stdout=logf,
        stderr=subprocess.STDOUT,
    )
    old_reqd, old_rspd = svc.REQD, svc.RSPD
    prev_exch = os.environ.get("SVC_EXCHANGE_DIR")
    try:
        os.environ["SVC_EXCHANGE_DIR"] = exch
        svc.REQD = os.path.join(exch, "requests")
        svc.RSPD = os.path.join(exch, "responses")
        ready = False
        for _ in range(90):
            time.sleep(0.35)
            try:
                ok, _ = svc.call("service.ping", {}, timeout=3, quiet=True)
                if ok:
                    ready = True
                    break
            except Exception:
                pass
        assert ready, "Audit daemon failed to start"

        ok_a, pay_a = svc.call("map.overview.audit", {"scope": "all"}, timeout=30, quiet=True)
        assert ok_a, f"map.overview.audit failed: {pay_a}"
        aud = epi.to_py(pay_a)
        log(f"[LIVE-AUDIT] {json.dumps(aud, ensure_ascii=False)}")
        assert aud.get("ok") == 1, f"Audit not 100% ok: {aud}"
        assert aud.get("missingOverviewCount") == 0 and aud.get("brokenManualCount") == 0

        for sample_map in ("UIntAdd", "SelectIntentionalityObject", "KRSPollingDrivenZeroAllotPD", "KBGitTransferSingleKB", "MapOverviewQuery"):
            ok_g, pay_g = svc.call("map.overview.get", {"name": sample_map}, timeout=15, quiet=True)
            assert ok_g
            g = epi.to_py(pay_g)
            log(
                f"  [SAMPLE] {sample_map:30s} -> ovKB={g.get('overviewKBId')} "
                f"triad=({g.get('mapEntitySI')}->{g.get('overviewEntitySI')}->{g.get('manualEntitySI')}) "
                f"dom={g.get('domainSet')} rng={g.get('rangeSet')} manual={g.get('manualPath')}"
            )
            assert g.get("ok") == 1 and g.get("foundInSearchers") == 1 and g.get("foundInIntentionality") == 1 and g.get("manualExistsOnDisk") == 1
    finally:
        try:
            svc.call("service.shutdown", {}, timeout=3, quiet=True)
        except Exception:
            pass
        time.sleep(0.3)
        proc.kill()
        logf.close()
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


def main():
    ap = argparse.ArgumentParser(description="Q_A MapOverview Toolchain")
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("build-all", help="Introspect all 4 kernel MapSearchers, author missing manuals, and build MapOverview_KRS + 30 <Provider>_MapOverview_KRS")
    sub.add_parser("audit", help="Run live kernel map.overview.audit coverage verification")
    args = ap.parse_args()
    if args.cmd == "build-all":
        cmd_build_all(args)
    elif args.cmd == "audit":
        run_live_audit_check()


if __name__ == "__main__":
    main()
