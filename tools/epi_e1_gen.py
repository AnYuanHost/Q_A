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
    else:
        sys.exit("usage: epi_e1_gen.py i0|i1|i2")
    out = os.path.join(HERE, "epi_%s_spec.json" % which)
    json.dump(sp, open(out, "w", encoding="utf-8"),
              ensure_ascii=False, indent=1)
    print("wrote %s objects=%d puts=%d" %
          (out, len(sp["objects"]), len(sp["puts"])))
