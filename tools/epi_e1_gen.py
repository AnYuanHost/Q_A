# -*- coding: utf-8 -*-
"""E1 spec generator: I0/I1/I2 activity-axis libraries + clock case.

Usage:
  python -X utf8 tools/epi_e1_gen.py i0   # writes tools/epi_i0_spec.json
  python -X utf8 tools/epi_lib.py tools/epi_i0_spec.json
  python -X utf8 tools/epi_e1_gen.py i1   # reads i0 manifest, writes i1 spec
  python -X utf8 tools/epi_lib.py tools/epi_i1_spec.json
  python -X utf8 tools/epi_e1_gen.py i2
  python -X utf8 tools/epi_lib.py tools/epi_i2_spec.json

Design: Doc/项目资料/意向性认识论知识库群-扩展设计方案.md §3.2/§4.2/§4.3/§5.1
"""
import json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))

# ---- fixed upstream identities (live kbase.list, do not trust stale docs) ----
B0 = 65791   # 认识论模式知识库
B1 = 65796   # 认识论来源知识库
B3 = 65807   # 认识论论证知识库
B2 = 65913   # 认识论概念知识库

# B0 quality / enum SIs (epi_b0 manifest)
OF_TYPE, SID, ZH, EN, DOC = 786462, 786463, 786464, 786465, 786466
ORIG_TERM, IN_LANG = 786467, 786468
ORIG_TXT = 786479
REL_SUBJ, REL_PRED, REL_OBJ, REL_NOTE = 786483, 786484, 786485, 786486
HAS_STATUS, VERSION = 786487, 786492
T_SCHEMA, T_QUALITY, T_PROP, T_SET, T_ITEM = 786439, 786440, 786449, 786526, 786527
Q_FIRST, Q_VAL, Q_NEXT = 786528, 786529, 786530
ST_DRAFT, ST_VERIFIED = 786501, 786503
LANG_ZH = 786506

# B2 concept SIs usable as qualities / materials
B2_KNOWLEDGE, B2_JUSTIFICATION = 917512, 917515
B2_BELIEF, B2_PERCEPTION, B2_EVIDENCE = 917514, 917517, 917525


def O(i):
    return {"id": i, "name": i}


def P(obj, q, **kw):
    d = {"obj": obj, "q": q}
    d.update(kw)
    return d


def xref(entry, si):
    return "%d %d" % (entry, si)


def spec(lib_name, folder, offset):
    return {"lib": {"name": lib_name, "folder": folder, "offset": offset},
            "objects": [], "puts": []}


def meta(sp, i, zh, doc, oftype=None, en=None):
    """Standard object meta puts. oftype = (entry, si) xref, or str = same-lib."""
    sp["objects"].append(O(i))
    if isinstance(oftype, str):
        sp["puts"].append(P(i, OF_TYPE, dataSI=oftype))
    elif oftype:
        sp["puts"].append(P(i, OF_TYPE, dataXref=xref(*oftype)))
    sp["puts"].append(P(i, SID, data=i))
    sp["puts"].append(P(i, ZH, data=zh))
    if en:
        sp["puts"].append(P(i, EN, data=en))
    sp["puts"].append(P(i, DOC, data=doc))


def new_set(sp, host, q_si, members, zh):
    """Declare chain-set objects+puts for host --q--> {members}.
    members: list of dicts like put bodies ({'dataSI': id} or {'dataXref': 'e si'})."""
    sid = "epi:set:%s:%d" % (host, q_si)
    meta(sp, sid, zh, "多值集合：%s 的质性 %d" % (host, q_si),
         oftype=(B0, T_SET))
    prev = None
    for i, m in enumerate(members):
        mid = "%s#%d" % (sid, i)
        meta(sp, mid, "%s·成员%d" % (zh, i), "集合 %s 的成员项" % sid,
             oftype=(B0, T_ITEM))
        sp["puts"].append(P(mid, Q_VAL, **m))
        if prev:
            sp["puts"].append(P(prev, Q_NEXT, dataSI=mid))
        else:
            sp["puts"].append(P(sid, Q_FIRST, dataSI=mid))
        prev = mid
    sp["puts"].append(P(host, q_si, dataSI=sid))
    return sid


# ============================== I0 ==============================
def gen_i0():
    sp = spec("意向性模式知识库",
              "..\\..\\KRS\\Epi_IntentionalSchema_KRS", 1966080)

    TYPES = [
        ("subject",        "认识主体",   "认知活动的发起者：历史人物、案例角色或机构"),
        ("activity",       "认识活动",   "感知/记忆/推理等具意向内容的认识活动实例"),
        ("presentation",   "呈现实例",   "对象在活动中向主体呈现的方式与内容"),
        ("situation",      "情境",       "持久语义背景：时间/条件/有效范围，非运行 context"),
        ("judgment",       "判断实例",   "主体对命题的接受/拒绝/悬置及依据"),
        ("evidence-item",  "证据项",     "带来源链与核验状态的证据记录"),
        ("evidence-rel",   "证据关系实例", "证据间支持/削弱/反驳等关系实例"),
        ("assessment",     "评估实例",   "按标准对判断/证据/论证的评估"),
        ("revision",       "修正事件",   "判断的维持/修正/撤回/悬置事件"),
        ("criterion",      "评价标准",   "评估所依据的标准对象"),
        ("q-rule",         "质性使用规则", "声明某对象可作质性用于某宿主类型的规则"),
        ("attitude",       "判断态度",   "接受/拒绝/悬置枚举类型"),
        ("refstatus",      "指称状态",   "已识别/待定/假设/虚构枚举类型"),
        ("case",           "案例",       "完整案例包根对象"),
        ("referent-object","所指对象",    "呈现所指的对象物"),
        ("conflict",       "冲突实例",    "判断与证据/命题间显式记录的冲突，不覆盖任一方"),
        ("revision-kind",  "修正方式",    "维持/修正/撤回/悬置枚举类型"),
        ("trigger-role",   "触发角色",    "触发修正的证据角色：新证据/反例/冲突证据"),
        ("lineage",        "版本谱系",    "同一信念的判断版本+修正事件谱系根对象"),
        ("contract",       "问题契约",    "发布的输入/输出/兜底契约；契约名非可调用映射"),
        ("method-instance","方法实例",    "探究方法：条件/契约/实现位置/可执行状态"),
        ("inquiry-plan",   "探究计划",    "计划目标+步骤集合+适用条件"),
        ("case-package",   "案例包",      "I5 完整案例包：成员/问题入口/语境/验收/审核"),
        ("review",         "审核记录",    "人工或自动审核结论记录，非无限运行日志"),
        ("acceptance",     "验收样例",    "查询验收样例：预期与实测路径"),
        ("case-kind",      "案例性质",    "合成/实证枚举类型"),
    ]
    for k, zh, doc in TYPES:
        meta(sp, "epi:intent:type:" + k, zh, doc, oftype=(B0, T_SCHEMA))

    QUALITIES = [
        ("case-member",      "案例成员",     "案例 -> 组成对象集合"),
        ("act-subject",      "活动主体",     "认识活动 -> 主体"),
        ("act-mode",         "活动方式",     "认识活动 -> 方式（概念对象，如感知/推理）"),
        ("act-content",      "意向内容",     "认识活动 -> 命题内容"),
        ("act-presentation", "呈现实例",     "认识活动 -> 呈现实例"),
        ("act-situation",    "所处情境",     "对象 -> 情境"),
        ("at-time",          "发生时间",     "活动/判断 -> 时间标注（bytes）"),
        ("pres-content",     "呈现内容",     "呈现实例 -> 内容描述"),
        ("pres-mode",        "呈现方式",     "呈现实例 -> 感知通道/方式"),
        ("referent-status",  "指称状态",     "呈现/命题 -> 指称状态枚举"),
        ("referent",         "所指",         "呈现 -> 所指对象"),
        ("jdg-subject",      "判断主体",     "判断 -> 主体"),
        ("jdg-proposition",  "判断命题",     "判断 -> 命题"),
        ("jdg-attitude",     "判断态度",     "判断 -> 接受/拒绝/悬置"),
        ("jdg-basis",        "判断依据",     "判断 -> 证据集合"),
        ("jdg-criterion",    "判断标准",     "判断 -> 评价标准"),
        ("ev-content",       "证据内容",     "证据项 -> 内容/测量值"),
        ("ev-source",        "证据来源",     "证据项 -> 来源对象"),
        ("ev-scope",         "适用范围",     "证据项 -> 适用范围说明"),
        ("ev-status",        "核验状态",     "证据项 -> 核验状态枚举"),
        ("rel-criterion",    "关系标准",     "关系实例 -> 评价标准"),
        ("rel-situation",    "关系情境",     "关系实例 -> 适用情境"),
        ("asm-target",       "被评估对象",   "评估 -> 目标对象"),
        ("asm-criterion",    "评估标准",     "评估 -> 评价标准"),
        ("asm-evidence",     "评估证据",     "评估 -> 证据集合"),
        ("asm-conclusion",   "评估结论",     "评估 -> 结论文本"),
        ("asm-limit",        "评估限制",     "评估 -> 适用限制/未决项"),
        ("rev-before",       "修正前",       "修正事件 -> 修正前判断"),
        ("rev-after",        "修正后",       "修正事件 -> 修正后判断/悬置"),
        ("rev-trigger",      "触发证据",     "修正事件 -> 触发证据"),
        ("rev-reason",       "修正理由",     "修正事件 -> 理由说明"),
        ("rev-kind",         "修正方式",     "修正事件 -> 维持/修正/撤回/悬置"),
        ("rev-executor",     "修正执行者",   "修正事件 -> 执行修正的主体"),
        ("trigger-role",     "触发角色",     "修正事件/证据 -> 新证据/反例/冲突证据角色"),
        ("version-member",   "谱系成员",     "版本谱系 -> 判断版本/修正事件集合"),
        ("version-current",  "当前版本",     "版本谱系 -> 当前有效判断"),
        ("contract-input",   "契约输入",     "问题契约 -> 输入参数集合"),
        ("contract-output",  "契约输出",     "问题契约 -> 输出结构集合"),
        ("exe-status",       "执行状态",     "方法/契约 -> 仅描述/有实现/已归档"),
        ("m-contract",       "关联契约",     "方法/计划 -> 实现的问题契约"),
        ("m-condition",      "适用条件",     "方法/计划 -> 适用条件说明"),
        ("m-impl",           "实现位置",     "方法 -> 实现载体（REST/归档引用等）"),
        ("plan-goal",        "计划目标",     "探究计划 -> 目标说明"),
        ("plan-step",        "计划步骤",     "探究计划 -> 步骤集合"),
        ("case-question",    "问题入口",     "案例包 -> 可回答的问题对象集合"),
        ("accept-expect",    "预期结果",     "验收样例 -> 预期路径/结论"),
        ("accept-evidence",  "验收证据",     "验收样例 -> 实测观察路径记录"),
        ("review-scope",     "审核范围",     "审核记录 -> 被审核对象"),
        ("review-conclusion","审核结论",     "审核记录 -> 结论枚举/说明"),
        ("reviewer",         "审核者",       "审核记录 -> 审核主体（人或流程）"),
        ("use-context",      "应用语境",     "案例包 -> 适用语境集合"),
        ("case-kind",        "案例性质",     "案例包 -> 合成/实证标记"),
        ("pending-ref",      "待解析引用",   "对象 -> 未安装库的 stable-id 文本，非已解析SI"),
        ("rule-host-type",   "适用宿主类型", "规则 -> 宿主类型对象"),
        ("rule-quality",     "质性对象",     "规则 -> 可作质性的对象"),
        ("rule-material-type","质料类型",    "规则 -> 质料类型对象"),
        ("rule-cardinality", "基数",         "规则 -> 基数标注（bytes）"),
        ("rule-reading",     "读取含义",     "规则 -> 该质性读取含义说明"),
    ]
    for k, zh, doc in QUALITIES:
        meta(sp, "epi:intent:q:" + k, zh, doc, oftype=(B0, T_QUALITY))

    ATT = [("accept", "接受"), ("reject", "拒绝"), ("suspend", "悬置")]
    for k, zh in ATT:
        meta(sp, "epi:intent:att:" + k, zh,
             "判断态度枚举：%s" % zh, oftype="epi:intent:type:attitude")

    REF = [("identified", "已识别"), ("pending", "待定"),
           ("hypothetical", "假设"), ("fictional", "虚构")]
    for k, zh in REF:
        meta(sp, "epi:intent:ref:" + k, zh,
             "指称状态枚举：%s" % zh, oftype="epi:intent:type:refstatus")

    RVK = [("maintain", "维持"), ("revise", "修正"),
           ("withdraw", "撤回"), ("suspend", "悬置")]
    for k, zh in RVK:
        meta(sp, "epi:intent:rvk:" + k, zh,
             "修正方式枚举：%s" % zh, oftype="epi:intent:type:revision-kind")

    TRG = [("new-evidence", "新证据"), ("counterexample", "反例"),
           ("conflict-detected", "冲突证据")]
    for k, zh in TRG:
        meta(sp, "epi:intent:trg:" + k, zh,
             "触发角色枚举：%s" % zh, oftype="epi:intent:type:trigger-role")

    EXE = [("described", "仅描述"), ("implemented", "有实现未归档"),
           ("archived", "已归档可执行")]
    for k, zh in EXE:
        meta(sp, "epi:intent:exe:" + k, zh,
             "执行状态枚举：%s（未归档不得标可执行）" % zh,
             oftype=(B0, 786441))

    CK = [("synthetic", "合成案例"), ("real", "实证案例")]
    for k, zh in CK:
        meta(sp, "epi:intent:ck:" + k, zh,
             "案例性质枚举：%s" % zh, oftype="epi:intent:type:case-kind")

    # predicate usable as rel-pred material
    meta(sp, "epi:intent:pred:weakens", "削弱",
         "证据关系谓词：来源可靠性被新证据削弱",
         oftype=(B0, T_QUALITY))

    # quality-use rules (design §4.3)
    R = "epi:intent:rule:"
    meta(sp, R + "concept-knowledge", "规则·知识概念作质性",
         "概念限定用法：B2「知识」作判断实例的质性", oftype="epi:intent:type:q-rule")
    sp["puts"] += [
        P(R + "concept-knowledge", "epi:intent:q:rule-host-type",
          dataSI="epi:intent:type:judgment"),
        P(R + "concept-knowledge", "epi:intent:q:rule-quality",
          dataXref=xref(B2, B2_KNOWLEDGE)),
        P(R + "concept-knowledge", "epi:intent:q:rule-material-type",
          dataSI="epi:intent:type:assessment"),
        P(R + "concept-knowledge", "epi:intent:q:rule-cardinality", data="0..1"),
        P(R + "concept-knowledge", "epi:intent:q:rule-reading",
          data="当前判断在知识标准下的评估，而非声称该判断等于知识"),
    ]
    meta(sp, R + "concept-justification", "规则·证成概念作质性",
         "概念限定用法：B2「证成」作判断实例的质性", oftype="epi:intent:type:q-rule")
    sp["puts"] += [
        P(R + "concept-justification", "epi:intent:q:rule-host-type",
          dataSI="epi:intent:type:judgment"),
        P(R + "concept-justification", "epi:intent:q:rule-quality",
          dataXref=xref(B2, B2_JUSTIFICATION)),
        P(R + "concept-justification", "epi:intent:q:rule-material-type",
          dataSI="epi:intent:type:assessment"),
        P(R + "concept-justification", "epi:intent:q:rule-cardinality", data="0..1"),
        P(R + "concept-justification", "epi:intent:q:rule-reading",
          data="当前判断在证成标准下的评估"),
    ]
    meta(sp, R + "subject-viewpoint", "规则·主体作质性",
         "主体限定用法：主体对象在对照宿主中作质性，质料为该视角判断集合",
         oftype="epi:intent:type:q-rule")
    sp["puts"] += [
        P(R + "subject-viewpoint", "epi:intent:q:rule-host-type",
          dataXref=xref(B0, 786454)),   # B0 comparison type
        P(R + "subject-viewpoint", "epi:intent:q:rule-quality",
          dataSI="epi:intent:type:subject"),
        P(R + "subject-viewpoint", "epi:intent:q:rule-material-type",
          dataXref=xref(B0, T_SET)),
        P(R + "subject-viewpoint", "epi:intent:q:rule-cardinality", data="0..n"),
        P(R + "subject-viewpoint", "epi:intent:q:rule-reading",
          data="该主体视角下的判断集合；一主体多判断时挂集合，不重复写同一质性"),
    ]
    return sp


# ============================== I1 ==============================
def gen_i1(i0m):
    """i0m = i0 manifest {'entry':..,'si':{id:si}}"""
    I0E, I0S = i0m["entry"], i0m["si"]
    q = lambda k: I0S["epi:intent:q:" + k]
    t = lambda k: (I0E, I0S["epi:intent:type:" + k])

    sp = spec("意向性认识活动知识库",
              "..\\..\\KRS\\Epi_CognitiveActs_KRS", 2031616)
    C = "epi:case:clock:"

    meta(sp, C + "root", "钟表案例（合成）",
         "合成教学案例：观察者见钟面显示十点形成信念，后发现钟已停。"
         "不冒充哲学原例；全部对象标记合成属性。",
         oftype=t("case"))
    sp["puts"].append(P(C + "root", HAS_STATUS, dataXref=xref(B0, ST_DRAFT)))

    meta(sp, C + "subject", "观察者S",
         "合成案例角色，独立 stable-id，非历史人物。",
         oftype=t("subject"))
    meta(sp, C + "situation", "看钟情境",
         "白天光线良好，观察者距钟约一米，无其他时间来源。",
         oftype=t("situation"))
    meta(sp, C + "the-clock", "那座钟",
         "案例中的物理钟；于 T0 之前已停止走动（主体不知情）。",
         oftype=t("referent-object"))

    meta(sp, C + "pres-clockface", "呈现·钟面十点",
         "观看活动中的钟面呈现实例。", oftype=t("presentation"))
    sp["puts"] += [
        P(C + "pres-clockface", q("pres-content"), data="钟面两针指向十点位置"),
        P(C + "pres-clockface", q("pres-mode"), dataXref=xref(B2, B2_PERCEPTION)),
        P(C + "pres-clockface", q("referent-status"),
          dataXref=xref(I0E, I0S["epi:intent:ref:identified"])),
        P(C + "pres-clockface", q("referent"), dataSI=C + "the-clock"),
    ]

    meta(sp, C + "prop-time10", "命题「现在是十点」",
         "命题对象：文本非断言；同一命题可被多个判断版本引用。",
         oftype=(B0, T_PROP))
    sp["puts"] += [
        P(C + "prop-time10", ORIG_TXT, data="现在时间是十点整"),
        P(C + "prop-time10", IN_LANG, dataXref=xref(B0, LANG_ZH)),
        P(C + "prop-time10", q("referent-status"),
          dataXref=xref(I0E, I0S["epi:intent:ref:hypothetical"])),
    ]

    meta(sp, C + "act-look", "活动·观看钟面",
         "认识活动：S 于 T0 观看钟面。", oftype=t("activity"))
    sp["puts"] += [
        P(C + "act-look", q("act-subject"), dataSI=C + "subject"),
        P(C + "act-look", q("act-mode"), dataXref=xref(B2, B2_PERCEPTION)),
        P(C + "act-look", q("act-content"), dataSI=C + "prop-time10"),
        P(C + "act-look", q("act-presentation"), dataSI=C + "pres-clockface"),
        P(C + "act-look", q("act-situation"), dataSI=C + "situation"),
        P(C + "act-look", q("at-time"), data="T0（合成时刻）"),
    ]

    meta(sp, C + "pres-stopped", "呈现·秒针不动",
         "复查活动中的钟面呈现实例：秒针位置多次观察不变。",
         oftype=t("presentation"))
    sp["puts"] += [
        P(C + "pres-stopped", q("pres-content"),
          data="多次观察秒针位置不变，判定钟已停走"),
        P(C + "pres-stopped", q("pres-mode"), dataXref=xref(B2, B2_PERCEPTION)),
        P(C + "pres-stopped", q("referent-status"),
          dataXref=xref(I0E, I0S["epi:intent:ref:identified"])),
        P(C + "pres-stopped", q("referent"), dataSI=C + "the-clock"),
    ]

    meta(sp, C + "prop-stopped", "命题「钟表已停止」",
         "复查所得命题。", oftype=(B0, T_PROP))
    sp["puts"] += [
        P(C + "prop-stopped", ORIG_TXT, data="该钟表已停止走动"),
        P(C + "prop-stopped", IN_LANG, dataXref=xref(B0, LANG_ZH)),
    ]

    meta(sp, C + "act-check", "活动·复查钟",
         "认识活动：S 于 T1 复查钟面发现停走。", oftype=t("activity"))
    sp["puts"] += [
        P(C + "act-check", q("act-subject"), dataSI=C + "subject"),
        P(C + "act-check", q("act-mode"), dataXref=xref(B2, B2_PERCEPTION)),
        P(C + "act-check", q("act-content"), dataSI=C + "prop-stopped"),
        P(C + "act-check", q("act-presentation"), dataSI=C + "pres-stopped"),
        P(C + "act-check", q("act-situation"), dataSI=C + "situation"),
        P(C + "act-check", q("at-time"), data="T1（合成时刻，晚于 T0）"),
    ]

    # case member collection
    members = [{"dataSI": C + k} for k in
               ("subject", "situation", "the-clock", "act-look", "act-check",
                "pres-clockface", "pres-stopped", "prop-time10", "prop-stopped")]
    new_set(sp, C + "root", q("case-member"), members, "案例成员")

    return sp


# ============================== I2 ==============================
def gen_i2(i0m, i1m):
    I0E, I0S = i0m["entry"], i0m["si"]
    I1E, I1S = i1m["entry"], i1m["si"]
    q = lambda k: I0S["epi:intent:q:" + k]
    t = lambda k: (I0E, I0S["epi:intent:type:" + k])
    c1 = lambda k: (I1E, I1S["epi:case:clock:" + k])

    sp = spec("意向性证据判断知识库",
              "..\\..\\KRS\\Epi_EvidenceJudgment_KRS", 2097152)
    C = "epi:case:clock:"

    meta(sp, C + "e1", "证据E1·钟面读数",
         "证据项：T0 时刻钟面显示十点。", oftype=t("evidence-item"))
    sp["puts"] += [
        P(C + "e1", q("ev-content"), data="T0 时刻钟面读数为十点"),
        P(C + "e1", q("ev-source"), dataXref=xref(*c1("pres-clockface"))),
        P(C + "e1", q("ev-status"), dataXref=xref(B0, ST_VERIFIED)),
        P(C + "e1", q("ev-scope"),
          data="仅证明观察时刻的钟面读数，不证明当前真实时间"),
    ]

    meta(sp, C + "e2", "证据E2·钟表停止",
         "证据项：T1 复查发现秒针不动。", oftype=t("evidence-item"))
    sp["puts"] += [
        P(C + "e2", q("ev-content"), data="T1 复查多次观察秒针位置不变"),
        P(C + "e2", q("ev-source"), dataXref=xref(*c1("pres-stopped"))),
        P(C + "e2", q("ev-status"), dataXref=xref(B0, ST_VERIFIED)),
        P(C + "e2", q("ev-scope"),
          data="证明该钟已停止走动；不提供真实当前时间"),
    ]

    meta(sp, C + "crit-reliability", "来源可靠性标准",
         "标准：来源在相关条件下产生正确读数的可靠性。",
         oftype=t("criterion"))
    meta(sp, C + "crit-jtb", "JTB知识判准",
         "标准：知识≈真的、被相信的、有证成的信念（教学简化版，"
         "不声称覆盖全部知识分析理论）。", oftype=t("criterion"))

    # ---- J1 with object-as-quality: B2.knowledge / B2.justification as q ----
    meta(sp, C + "j1", "判断J1·接受「现在十点」",
         "判断实例：S 于 T0 接受命题「现在是十点」。"
         "知识/证成概念对象按 I0 规则作质性挂维度评估。",
         oftype=t("judgment"))
    sp["puts"] += [
        P(C + "j1", q("jdg-subject"), dataXref=xref(*c1("subject"))),
        P(C + "j1", q("jdg-proposition"), dataXref=xref(*c1("prop-time10"))),
        P(C + "j1", q("jdg-attitude"),
          dataXref=xref(I0E, I0S["epi:intent:att:accept"])),
        P(C + "j1", q("jdg-criterion"), dataSI=C + "crit-reliability"),
        P(C + "j1", q("at-time"), data="T0（合成时刻）"),
        # 对象作质性（核心验证点）：B2 概念对象在 q 位
        P(C + "j1", B2_KNOWLEDGE, dataSI=C + "asm-knowledge"),
        P(C + "j1", B2_JUSTIFICATION, dataSI=C + "asm-justification"),
    ]
    new_set(sp, C + "j1", q("jdg-basis"),
            [{"dataSI": C + "e1"}], "J1依据集合")

    meta(sp, C + "asm-knowledge", "评估·知识维度",
         "按 I0 rule:concept-knowledge 挂于 J1「知识」质性下的评估。",
         oftype=t("assessment"))
    sp["puts"] += [
        P(C + "asm-knowledge", q("asm-target"), dataSI=C + "j1"),
        P(C + "asm-knowledge", 786469, dataXref=xref(B2, B2_KNOWLEDGE)),
        P(C + "asm-knowledge", q("asm-criterion"), dataSI=C + "crit-jtb"),
        P(C + "asm-knowledge", q("asm-conclusion"),
          data="J1 不满足知识判准：证成失效且命题实为假（钟已于 T0 前停止）"),
        P(C + "asm-knowledge", q("asm-limit"),
          data="评估者视角：主体在 T0 时无 E2，不能据此责怪该判断的形成"),
    ]
    new_set(sp, C + "asm-knowledge", q("asm-evidence"),
            [{"dataSI": C + "e2"}], "知识评估证据集合")

    meta(sp, C + "asm-justification", "评估·证成维度",
         "按 I0 rule:concept-justification 挂于 J1「证成」质性下的评估。",
         oftype=t("assessment"))
    sp["puts"] += [
        P(C + "asm-justification", q("asm-target"), dataSI=C + "j1"),
        P(C + "asm-justification", 786469, dataXref=xref(B2, B2_JUSTIFICATION)),
        P(C + "asm-justification", q("asm-criterion"), dataSI=C + "crit-reliability"),
        P(C + "asm-justification", q("asm-conclusion"),
          data="E2 削弱 E1 作为当前时间依据的可靠性，J1 的证成失效"),
        P(C + "asm-justification", q("asm-limit"),
          data="仅评估 E1 作为当前时间依据的可靠性，不评价感知本身"),
    ]
    new_set(sp, C + "asm-justification", q("asm-evidence"),
            [{"dataSI": C + "e2"}], "证成评估证据集合")

    # ---- weakening relation instance ----
    meta(sp, C + "rel-weaken", "削弱关系·E2⊣E1",
         "证据关系实例：E2 削弱 E1 作为当前时间依据的可靠性。",
         oftype=t("evidence-rel"))
    sp["puts"] += [
        P(C + "rel-weaken", REL_SUBJ, dataSI=C + "e2"),
        P(C + "rel-weaken", REL_PRED,
          dataXref=xref(I0E, I0S["epi:intent:pred:weakens"])),
        P(C + "rel-weaken", REL_OBJ, dataSI=C + "e1"),
        P(C + "rel-weaken", REL_NOTE,
          data="E2 表明 E1 的读数不反映当前真实时间"),
        P(C + "rel-weaken", q("rel-criterion"), dataSI=C + "crit-reliability"),
        P(C + "rel-weaken", q("rel-situation"),
          dataXref=xref(*c1("situation"))),
    ]

    # ---- J2: same proposition, suspend attitude ----
    meta(sp, C + "j2", "判断J2·悬置「现在十点」",
         "判断实例：S 于 T2 对同一命题转悬置——命题身份不变，判断版本更新。",
         oftype=t("judgment"))
    sp["puts"] += [
        P(C + "j2", q("jdg-subject"), dataXref=xref(*c1("subject"))),
        P(C + "j2", q("jdg-proposition"), dataXref=xref(*c1("prop-time10"))),
        P(C + "j2", q("jdg-attitude"),
          dataXref=xref(I0E, I0S["epi:intent:att:suspend"])),
        P(C + "j2", q("jdg-criterion"), dataSI=C + "crit-reliability"),
        P(C + "j2", q("at-time"), data="T2（合成时刻，晚于 T1）"),
    ]
    new_set(sp, C + "j2", q("jdg-basis"),
            [{"dataSI": C + "e1"}, {"dataSI": C + "e2"}], "J2依据集合")

    # ---- revision event ----
    meta(sp, C + "rev1", "修正事件·J1→J2",
         "修正事件：J1 接受 → J2 悬置。", oftype=t("revision"))
    sp["puts"] += [
        P(C + "rev1", q("rev-before"), dataSI=C + "j1"),
        P(C + "rev1", q("rev-after"), dataSI=C + "j2"),
        P(C + "rev1", q("rev-trigger"), dataSI=C + "e2"),
        P(C + "rev1", q("rev-reason"),
          data="新证据表明钟已停止，E1 作为当前时间依据的可靠性失效"),
    ]

    return sp


# ============================== I3 ==============================
def gen_i3(i0m, i1m, i2m):
    """I3 信念修正库：冲突实例、规范修正记录、版本谱系。
    deps: I0(枚举/质性) + I1(主体/情境) + I2(判断/证据/前版修正) + B0。"""
    I0E, I0S = i0m["entry"], i0m["si"]
    I1E, I1S = i1m["entry"], i1m["si"]
    I2E, I2S = i2m["entry"], i2m["si"]
    q = lambda k: I0S["epi:intent:q:" + k]
    t = lambda k: (I0E, I0S["epi:intent:type:" + k])
    i0o = lambda k: (I0E, I0S[k])
    c1 = lambda k: (I1E, I1S["epi:case:clock:" + k])
    c2 = lambda k: (I2E, I2S["epi:case:clock:" + k])

    sp = spec("意向性信念修正知识库",
              "..\\..\\KRS\\Epi_BeliefRevision_KRS", 2162688)
    R = "epi:rev:clock:"

    # 冲突实例：J1 接受的命题 vs E2 隐含的停钟事实——显式记录而非覆盖
    meta(sp, R + "con1", "冲突·J1与E2",
         "冲突实例：J1 接受「现在十点」，E2 表明钟已停——"
         "若钟停则钟面读数不指向当前时间。冲突双方均保留，不覆盖旧立场。",
         oftype=t("conflict"))
    sp["puts"] += [
        P(R + "con1", REL_SUBJ, dataXref=xref(*c2("j1"))),
        P(R + "con1", REL_OBJ, dataXref=xref(*c2("e2"))),
        P(R + "con1", REL_PRED, dataXref=xref(B0, 786474)),   # opposes
        P(R + "con1", REL_NOTE,
          data="E2 不直接否定「十点」，而是否定「钟面读数=当前时间」的桥接假设"),
        P(R + "con1", q("rel-criterion"), dataXref=xref(*c2("crit-reliability"))),
        P(R + "con1", q("rel-situation"), dataXref=xref(*c1("situation"))),
        P(R + "con1", q("at-time"), data="T1（合成时刻，检出冲突）"),
    ]

    # 规范修正记录（I3 为修正事件的属主库；I2 rev1 为案例内摘要指针）
    meta(sp, R + "r1", "修正记录·J1撤回为悬置",
         "信念修正规范记录：新证据触发，撤回对命题的接受，转为悬置。"
         "不采用单一概率或信念修正理论；保留旧立场与理由。",
         oftype=t("revision"))
    sp["puts"] += [
        P(R + "r1", q("rev-before"), dataXref=xref(*c2("j1"))),
        P(R + "r1", q("rev-after"), dataXref=xref(*c2("j2"))),
        P(R + "r1", q("rev-trigger"), dataXref=xref(*c2("e2"))),
        P(R + "r1", q("trigger-role"),
          dataXref=xref(*i0o("epi:intent:trg:new-evidence"))),
        P(R + "r1", q("rev-kind"),
          dataXref=xref(*i0o("epi:intent:rvk:suspend"))),
        P(R + "r1", q("rev-executor"), dataXref=xref(*c1("subject"))),
        P(R + "r1", q("rev-reason"),
          data="E2 削弱 E1 作为当前时间依据的可靠性，撤回接受转悬置"),
        P(R + "r1", q("at-time"), data="T2（合成时刻）"),
        P(R + "r1", 786498, dataXref=xref(*c2("rev1"))),      # corresponds-to
    ]

    # 版本谱系：同一信念（同一命题）的判断版本与修正事件
    meta(sp, R + "lineage", "钟表信念谱系",
         "版本谱系：命题「现在是十点」的判断版本链 J1→J2 及修正记录。"
         "命题身份不变，判断版本沿修正事件推进。",
         oftype=t("lineage"))
    sp["puts"] += [
        P(R + "lineage", q("version-current"), dataXref=xref(*c2("j2"))),
    ]
    new_set(sp, R + "lineage", q("version-member"),
            [{"dataXref": xref(*c2("j1"))},
             {"dataXref": xref(*c2("j2"))},
             {"dataSI": R + "r1"}],
            "谱系成员")

    return sp


# ============================== I4 ==============================
Q0 = 65997              # 认识论问题知识库（fallback-of -> report-unresolved）
Q0_UNRESOLVED = 1048588


def gen_i4(i0m, i1m, i2m, i3m, q0m):
    """I4 探究方法库：6 个细粒度问题契约 + 3 方法实例 + 1 探究计划。
    deps: I0(schema) + I3(修正谱系样例) + Q0(兜底契约) + B0。"""
    I0E, I0S = i0m["entry"], i0m["si"]
    I3E, I3S = i3m["entry"], i3m["si"]
    q = lambda k: I0S["epi:intent:q:" + k]
    t = lambda k: (I0E, I0S["epi:intent:type:" + k])
    exe = lambda k: (I0E, I0S["epi:intent:exe:" + k])
    r3 = lambda k: (I3E, I3S["epi:rev:clock:" + k])
    Q0E, Q0S = q0m["entry"], q0m["si"]

    sp = spec("意向性探究方法知识库",
              "..\\..\\KRS\\Epi_InquiryMethods_KRS", 2228224)

    # ---- 6 个细粒度问题契约（设计 §8.1：契约名非可调用映射） ----
    CONTRACTS = [
        ("trace-intentional-act", "契约·意向活动追溯", "Epi.TraceIntentionalAct",
         ["活动根（对象引用）", "快照版本"],
         ["主体—呈现—内容—情境遍历路径"]),
        ("check-quality-use", "契约·质性使用核查", "Epi.CheckQualityUse",
         ["宿主对象", "质性对象", "质料"],
         ["类型/基数/作用域/语义合法性报告"]),
        ("trace-evidence", "契约·证据追溯", "Epi.TraceEvidence",
         ["判断或命题", "评价标准"],
         ["支持/反驳/削弱关系及来源链"]),
        ("explain-revision", "契约·修正说明", "Epi.ExplainRevision",
         ["前后判断或修正事件"],
         ["变化、触发依据、保留项与限制"]),
        ("plan-inquiry", "契约·探究规划", "Epi.PlanInquiry",
         ["问题", "已有证据", "预算"],
         ["下一步核验任务及缺失能力"]),
        ("compare-intentional-models", "契约·意向模型比较", "Epi.CompareIntentionalModels",
         ["模型/理论集合", "比较维度"],
         ["对应、差异、不对应项及来源"]),
    ]
    for k, zh, key, ins, outs in CONTRACTS:
        i = "epi:contract:" + k
        meta(sp, i, zh,
             "问题契约 %s：仅发布输入/输出/兜底语义，"
             "不是当前可调用映射或 MCP 工具。" % key, oftype=t("contract"))
        sp["puts"] += [
            P(i, q("exe-status"), dataXref=xref(*exe("described"))),
            P(i, 786494, dataXref=xref(Q0E, Q0_UNRESOLVED)),  # fallback-of
        ]
        new_set(sp, i, q("contract-input"),
                [{"data": v} for v in ins], zh + "·输入")
        new_set(sp, i, q("contract-output"),
                [{"data": v} for v in outs], zh + "·输出")

    # ---- 3 方法实例（方法描述与可执行归档分开） ----
    meta(sp, "epi:method:snapshot-walk", "方法·快照遍历",
         "以语义快照为输入的确定性遍历；对应契约 Epi.TraceIntentionalAct。"
         "实现为服务端 REST 算子，未归档 .lan 解法。",
         oftype=t("method-instance"))
    sp["puts"] += [
        P("epi:method:snapshot-walk", q("m-contract"),
          dataSI="epi:contract:trace-intentional-act"),
        P("epi:method:snapshot-walk", q("m-condition"),
          data="语义快照已就绪（/api/v1/sem completeness=complete）"),
        P("epi:method:snapshot-walk", q("m-impl"),
          data="REST 算子 /api/v1/sem/walk（服务端 semantic-snapshot.js）"),
        P("epi:method:snapshot-walk", q("exe-status"),
          dataXref=xref(*exe("implemented"))),
        P("epi:method:snapshot-walk", 786471,
          dataXref=xref(I0E, I0S["epi:intent:type:activity"])),  # applies-to
    ]
    meta(sp, "epi:method:evidence-trace", "方法·证据追溯",
         "沿证据关系实例回溯支持/反驳/削弱及来源链；尚无独立实现。",
         oftype=t("method-instance"))
    sp["puts"] += [
        P("epi:method:evidence-trace", q("m-contract"),
          dataSI="epi:contract:trace-evidence"),
        P("epi:method:evidence-trace", q("m-condition"),
          data="宿主存在证据关系实例与来源链覆盖"),
        P("epi:method:evidence-trace", q("exe-status"),
          dataXref=xref(*exe("described"))),
    ]
    meta(sp, "epi:method:revision-explain", "方法·修正说明",
         "读取修正事件与版本谱系，给出变化/触发依据/保留项；样例见钟表谱系。",
         oftype=t("method-instance"))
    sp["puts"] += [
        P("epi:method:revision-explain", q("m-contract"),
          dataSI="epi:contract:explain-revision"),
        P("epi:method:revision-explain", q("m-condition"),
          data="修正事件携带 before/after/trigger 完整槽位"),
        P("epi:method:revision-explain", q("exe-status"),
          dataXref=xref(*exe("described"))),
        P("epi:method:revision-explain", 786471,
          dataXref=xref(I0E, I0S["epi:intent:type:revision"])),
        P("epi:method:revision-explain", 786478,
          dataXref=xref(*r3("lineage"))),   # cites: 钟表谱系样例 → 登记 I3 依赖
    ]

    # ---- 探究计划示例：钟表案例下一步（不伪造正确时间来源） ----
    meta(sp, "epi:plan:clock-next", "探究计划·钟表案例后续",
         "J2 悬置后的探究计划：目标确定真实当前时间或为原命题取得新证成。"
         "停摆钟不可再作来源；无额外来源则维持悬置，不伪造正确时间。",
         oftype=t("inquiry-plan"))
    sp["puts"] += [
        P("epi:plan:clock-next", q("plan-goal"),
          data="确定真实当前时间，或为命题「现在是十点」取得新证成"),
        P("epi:plan:clock-next", q("m-contract"),
          dataSI="epi:contract:plan-inquiry"),
        P("epi:plan:clock-next", q("m-condition"),
          data="需要独立于停摆钟的可用时间来源"),
    ]
    new_set(sp, "epi:plan:clock-next", q("plan-step"),
            [{"data": "获取独立时间来源证据（停摆钟不可用作来源）"},
             {"dataXref": xref(*r3("lineage"))},
             {"data": "新证据按可靠性标准评估后形成 J3 或维持悬置"}],
            "计划步骤")

    return sp


# ============================== I5 ==============================
def gen_i5(i0m, i1m, i2m, i3m, i4m):
    """I5 案例库：钟表案例包（成员跨I1/I3/I4）+ 问题入口 + 验收样例 + 审核记录。
    deps: I0 + I1 + I3 + I4 + B0。"""
    I0E, I0S = i0m["entry"], i0m["si"]
    I1E, I1S = i1m["entry"], i1m["si"]
    I3E, I3S = i3m["entry"], i3m["si"]
    I4E, I4S = i4m["entry"], i4m["si"]
    q = lambda k: I0S["epi:intent:q:" + k]
    t = lambda k: (I0E, I0S["epi:intent:type:" + k])
    ck = lambda k: (I0E, I0S["epi:intent:ck:" + k])

    sp = spec("意向性探究案例知识库",
              "..\\..\\KRS\\Epi_InquiryCases_KRS", 2293760)
    PK = "epi:pkg:clock"

    # 三个验收问题（对应设计 §5.1 验收查询）
    QS = [
        ("q1", "主体当时相信什么、依据什么？",
         "返回 J1（接受「现在十点」）及其依据集合→E1 的遍历路径"),
        ("q2", "后来哪些依据失效？",
         "返回削弱关系实例 rel-weaken（E2⊣E1）及适用范围说明"),
        ("q3", "修正后是否仍是同一个命题？",
         "区分命题身份（同一 SI）与判断版本（J1→J2 经修正事件）"),
    ]
    for k, text, expect in QS:
        qi = "%s:%s" % (PK, k)
        meta(sp, qi, "问题·" + text[:12],
             "案例包问题入口：" + text, oftype=(B0, 786450))
        sp["puts"] += [
            P(qi, ORIG_TXT, data=text),
            P(qi, IN_LANG, dataXref=xref(B0, LANG_ZH)),
            P(qi, 786471, dataSI=PK),                          # applies-to
        ]
        ai = "epi:acc:clock:" + k
        meta(sp, ai, "验收·" + text[:10],
             "查询验收样例：epi_e1_verify.py 实测路径记录。", oftype=t("acceptance"))
        sp["puts"] += [
            P(ai, q("accept-expect"), data=expect),
            P(ai, 786476, dataSI=qi),                        # responds-to
            P(ai, HAS_STATUS, dataXref=xref(B0, ST_VERIFIED)),
        ]

    # 实测观察路径（验收证据，来自 epi_e1_verify.py 输出）
    EVID = {
        "q1": "walk(J1)→jdg-basis→集合成员→E1；jdg-proposition→SI 2031627",
        "q2": "rel-weaken: rel-subj→E2, rel-pred→削弱, rel-obj→E1, rel-note 完整",
        "q3": "J1/J2 的 jdg-proposition 同为 SI 2031627；rev1/r1 链接 before/after",
    }
    for k, _, _ in QS:
        sp["puts"].append(P("epi:acc:clock:" + k, q("accept-evidence"),
                            data=EVID[k]))

    # 案例包
    meta(sp, PK, "钟表案例包（合成）",
         "完整案例包：合成教学案例，显式标记非实证。"
         "成员跨 I1 活动层、I3 修正谱系、I4 探究计划；运行日志不入库。",
         oftype=t("case-package"))
    sp["puts"] += [
        P(PK, q("case-kind"), dataXref=xref(*ck("synthetic"))),
        P(PK, HAS_STATUS, dataXref=xref(B0, ST_VERIFIED)),
    ]
    new_set(sp, PK, q("case-member"),
            [{"dataXref": xref(I1E, I1S["epi:case:clock:root"])},
             {"dataXref": xref(I3E, I3S["epi:rev:clock:lineage"])},
             {"dataXref": xref(I4E, I4S["epi:plan:clock-next"])}],
            "案例包成员")
    new_set(sp, PK, q("case-question"),
            [{"dataSI": PK + ":q1"}, {"dataSI": PK + ":q2"},
             {"dataSI": PK + ":q3"}],
            "问题入口集合")
    new_set(sp, PK, q("use-context"),
            [{"data": "教学演示：感知-信念-证据修正闭环"},
             {"data": "意向性网络机制验收（对象作质性/集合链/版本谱系）"}],
            "应用语境集合")

    # 审核记录（自动遍历审核，非人工；如实标注）
    meta(sp, "epi:revw:clock", "审核记录·钟表案例包",
         "自动遍历审核（epi_e1_verify.py + /sem/walk 实测），非人工审核。",
         oftype=t("review"))
    sp["puts"] += [
        P("epi:revw:clock", q("reviewer"),
          data="自动遍历验收脚本 epi_e1_verify.py / 语义快照 walk"),
        P("epi:revw:clock", q("review-scope"), dataSI=PK),
        P("epi:revw:clock", q("review-conclusion"),
          dataXref=xref(B0, ST_VERIFIED)),
        P("epi:revw:clock", q("at-time"), data="E1 提交周期（构建验收）"),
    ]

    return sp


# ============================== X05 ==============================
D07 = 65973             # 认识论自然化知识库
D07_POS_NAT = 1703948   # epi:pos:naturalized
D07_SENSE_NAT = 1703943 # epi:sense:naturalized


def gen_x05(i0m):
    """X05 工程/哲学意向性比较库。deps: I0 + D07 + B0。
    T11(现象学)未建——哲学侧引用按规则4存 stable-id 待解析质料，不伪装SI。"""
    I0E, I0S = i0m["entry"], i0m["si"]
    q = lambda k: I0S["epi:intent:q:" + k]
    t = lambda k: (I0E, I0S["epi:intent:type:" + k])

    sp = spec("意向性模型比较知识库",
              "..\\..\\KRS\\Epi_CompareIntentionality_KRS", 2359296)
    C = "epi:cmp:x05:"

    def cmp_obj(i, zh, doc):
        meta(sp, i, zh, doc, oftype=(B0, 786454))   # B0 comparison
        sp["puts"].append(P(i, HAS_STATUS, dataXref=xref(B0, ST_DRAFT)))

    # ① 意向结构：工程活动 ↔ 现象学意向（T11 未装，待解析）
    cmp_obj(C + "intentional-structure", "对照·意向结构",
            "工程侧：意向性=对象以质性发起指向、质料承载内容；"
            "哲学侧：胡塞尔 noesis-noema 结构。不直接等同两套结构。")
    sp["puts"] += [
        P(C + "intentional-structure", REL_SUBJ,
          dataXref=xref(I0E, I0S["epi:intent:type:activity"])),
        P(C + "intentional-structure", q("pending-ref"),
          data="epi:t11:husserl:intentional-act（待解析：T11现象学库未安装）"),
        P(C + "intentional-structure", 786499,
          data="活动结构：质性-质料序偶槽 vs noesis(指向行为)/noema(被意指内容)"),
        P(C + "intentional-structure", REL_NOTE,
          data="粗对应：质性≈noesis 的指向功能，质料≈noema 的内容极；"
               "但系统槽位无现象学意义上的构成作用，仅作结构类比"),
    ]

    # ② 证据观：证据项 ↔ 明证 + 自然化认知（D07 真实引用）
    cmp_obj(C + "evidence-vs-evidenz", "对照·证据与明证",
            "工程证据项带来源链/核验状态；胡塞尔明证(Evidenz)是被给予性的"
            "直接充实；D07 自然化认知把认知过程当经验对象。")
    sp["puts"] += [
        P(C + "evidence-vs-evidenz", REL_SUBJ,
          dataXref=xref(I0E, I0S["epi:intent:type:evidence-item"])),
        P(C + "evidence-vs-evidenz", REL_OBJ,
          dataXref=xref(D07, D07_SENSE_NAT)),
        P(C + "evidence-vs-evidenz", q("pending-ref"),
          data="epi:t11:husserl:evidenz（待解析）"),
        P(C + "evidence-vs-evidenz", 786499,
          data="证据地位：来源链+核验状态的记录 vs 明证性体验 vs 经验研究对象"),
        P(C + "evidence-vs-evidenz", REL_NOTE,
          data="系统核验状态近似自然化立场，不等同明证概念；verified≠命题为真"),
    ]

    # ③ 自然化映射：D07 立场 ↔ 工程机制
    cmp_obj(C + "naturalized-mapping", "对照·自然化认识论",
            "Quine 自然化认识论把认知当自然现象研究；系统工程以遍历/快照/"
            "预算实现可操作化的近似。")
    sp["puts"] += [
        P(C + "naturalized-mapping", REL_SUBJ,
          dataXref=xref(D07, D07_POS_NAT)),
        P(C + "naturalized-mapping", REL_OBJ,
          dataXref=xref(I0E, I0S["epi:intent:type:activity"])),
        P(C + "naturalized-mapping", 786499,
          data="可操作化：经验研究纲领 vs 确定性遍历算子+查询预算"),
        P(C + "naturalized-mapping", 786498,
          dataXref=xref(I0E, I0S["epi:intent:type:assessment"])),  # corresponds-to
        P(C + "naturalized-mapping", REL_NOTE,
          data="对应项：评估实例≈经验评估；不对应：系统无感知-神经层面的自然化说明"),
    ]

    # ④⑤ 不对应项（显式记录，不强行映射）
    cmp_obj(C + "nc:noema-pole", "不对应·意义极区分",
            "不对应项：系统质性-质料槽不区分 noema 的对象极/意义极；"
            "呈现内容(pres-content)仅近似承载，非现象学意义结构。")
    sp["puts"] += [
        P(C + "nc:noema-pole", 786499, data="不对应项记录"),
        P(C + "nc:noema-pole", q("pending-ref"),
          data="epi:t11:husserl:noema（待解析）"),
    ]
    cmp_obj(C + "nc:epoche", "不对应·悬搁机制",
            "不对应项：系统无悬搁(epoché)方法论；判断悬置(suspend)是"
            "证据驱动的态度状态，非先验还原程序。")
    sp["puts"] += [
        P(C + "nc:epoche", 786499, data="不对应项记录"),
        P(C + "nc:epoche", REL_OBJ,
          dataXref=xref(I0E, I0S["epi:intent:att:suspend"])),
        P(C + "nc:epoche", q("pending-ref"),
          data="epi:t11:husserl:epoche（待解析）"),
    ]

    return sp


def load_manifest(name):
    return json.load(open(os.path.join(HERE, name), encoding="utf-8"))


if __name__ == "__main__":
    which = sys.argv[1]
    if which == "i0":
        sp = gen_i0()
    elif which == "i1":
        sp = gen_i1(load_manifest("epi_i0_spec.json.manifest.json"))
    elif which == "i2":
        sp = gen_i2(load_manifest("epi_i0_spec.json.manifest.json"),
                    load_manifest("epi_i1_spec.json.manifest.json"))
    elif which == "i3":
        sp = gen_i3(load_manifest("epi_i0_spec.json.manifest.json"),
                    load_manifest("epi_i1_spec.json.manifest.json"),
                    load_manifest("epi_i2_spec.json.manifest.json"))
    elif which == "i4":
        sp = gen_i4(load_manifest("epi_i0_spec.json.manifest.json"),
                    load_manifest("epi_i1_spec.json.manifest.json"),
                    load_manifest("epi_i2_spec.json.manifest.json"),
                    load_manifest("epi_i3_spec.json.manifest.json"),
                    load_manifest("epi_q0_spec.json.manifest.json"))
    elif which == "i5":
        sp = gen_i5(load_manifest("epi_i0_spec.json.manifest.json"),
                    load_manifest("epi_i1_spec.json.manifest.json"),
                    load_manifest("epi_i2_spec.json.manifest.json"),
                    load_manifest("epi_i3_spec.json.manifest.json"),
                    load_manifest("epi_i4_spec.json.manifest.json"))
    elif which == "x05":
        sp = gen_x05(load_manifest("epi_i0_spec.json.manifest.json"))
    else:
        sys.exit("usage: epi_e1_gen.py i0|i1|i2|i3|i4|i5|x05")
    out = os.path.join(HERE, "epi_%s_spec.json" % which)
    json.dump(sp, open(out, "w", encoding="utf-8"),
              ensure_ascii=False, indent=1)
    print("wrote %s objects=%d puts=%d" %
          (out, len(sp["objects"]), len(sp["puts"])))
