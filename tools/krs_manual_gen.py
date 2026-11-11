# -*- coding: utf-8 -*-
"""KRS 意向性对象手册生成器

用法：
    python tools/krs_manual_gen.py [--lib <dir>] [--offline]

- 在线（默认）：经 tools/svc.py 调 daemon `kbase.list`/`kbase.objects`
  枚举全部已挂载知识库及其意向性对象，为每个库生成
  `KRS/<dir>/意向性对象手册.md`（`--lib` 限定单库）。
- 离线：`--offline` 直接读 tools/_krs_objects.json（调试/CI 用）。

重生成策略：手册中已存在的 SI 行若描述被人工修改过则**原样保留**；
新增对象自动补行，消失对象移入「已注销」附注区。

手册行格式（前端 workspace-browse.js 解析同一格式）：
    | <SI> | <名称> | <描述> |
"""
import io
import json
import os
import re
import sys
import time

sys.stdout = io.TextIOWrapper(sys.stdout.buffer, encoding="utf-8")

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KRS = os.path.join(ROOT, "KRS")
MANUAL_NAME = "意向性对象手册.md"
DATA = os.path.join(ROOT, "tools", "_krs_objects.json")

ROW_RE = re.compile(r"^\|\s*(\d+)\s*\|([^|]*)\|([^|]*)\|\s*$")

# ── 描述规则：按优先级匹配（名称正则 → 描述模板，{m}=命中组） ──
NAME_RULES = [
    (r"^默认意向性知识库管理者$|^.*知识库管理者$",
     "本库意向性对象管理器本体（KRS Manager）：持有存储页与管理者字典，负责意向性对象的登记、存取与持久化。"),
    (r"^.*第一存储页$",
     "本库第一个对象存储页：SubEES 页结构首页，承载低段超索引对象。"),
    (r"^(默认)?意向性管理者字典$|^.*意向性管理者字典$",
     "意向性管理者字典（ISID）：记录本库已注册意向性对象的超索引占用区间，挂载时据此物化对象。"),
    (r"^.*知识库基础信息$|^内核用知识库基础信息$",
     "知识库基础信息（CoreKRSBaseInformation）：登记本库文件夹地址、动态链接库信息与符号表引用。"),
    (r"^.*通用映射(检索)?符号表$",
     "通用映射符号表：登记本库映射（Map）名→符号项，供 DLL 符号解析。"),
    (r"^.*动态链接库符号表$",
     "动态链接库符号表：插件 DLL 导出 Map 的符号清单。"),
    (r"^启动信息记录$", "启动信息记录：本库挂载/初始化记录对象（库前言槽位）。"),
    (r"^占用区间记录$", "占用区间记录：本库超索引占用区间（已注册 SI 范围）记录。"),
    (r"^CannedData（数据质料质性）$",
     "质性类型对象：CannedData——数据质料质性，标注对象内嵌序列化数据槽。"),
    (r"^ShowStream（显示名质性）$",
     "质性类型对象：ShowStream——显示名质性，对象名称所在槽的质性。"),
    (r"^信息链记录( \d+)?$",
     "信息链记录：管理器内部对象信息链（依赖/引用链）维护记录。"),
    (r"^结构对象( \d+)?$", "库结构对象：管理器结构信息载体。"),
    (r"^数据记录( \d+)?$",
     "数据记录：CannedData 槽序列化数据载体对象（图数据/参数字典等持久化内容）。"),
    (r"^记录:(.+)$",
     "参数登录记录：解决方案部署期把参数「{m[0]}」登录为语境项的记录对象。"),
    (r"^.*知识库启动信息$", "知识库启动信息：{{DLL 信息, 文件夹地址, 相对地址, 管理者}} 四槽登记。"),
    (r"^DllInfo$|^.*动态链接库(地址)?信息$", "启动信息槽：插件动态链接库名/地址信息。"),
    (r"^FolderInfo$|^.*文件夹地址信息$", "启动信息槽：库文件夹相对地址信息。"),
    (r"^RelInfo$|^.*相对地址信息$", "启动信息槽：库相对地址/段偏移信息。"),
    (r"^.*依赖信息$", "知识库依赖信息：本库挂载依赖链声明（DependOrder）。"),
    (r"^.*解决方案脚本文件$", "脚本源文件记录对象：记录 .lan 解决方案源文件地址。"),
    (r"^.*参数表文件$", "脚本源文件记录对象：记录 .pi 参数表源文件地址。"),
    (r"^.*操作路由表$", "服务操作路由表：op 名→解决方案档案 SI 的路由登记，daemon 启动时加载。"),
    (r"^Empty$", "空元素常量对象。"),
    (r"^包含信息$", "E_Belong_S 包含关系质性对应对象。"),
    (r"^CMD描述信息展示$", "CMD 界面描述信息展示对象。"),
    (r"^.*(前问题流图|替换前问答流图|前置问答流图).*$",
     "解决方案前置问答流图（前图 SL_FirstMap）：替换拼接的源图对象。"),
    (r"^.*(后问题流图|替换后问答流图|后置问答流图).*$",
     "解决方案后置问答流图（后图 SL_SecoundMap）：引擎实际执行的子图对象。"),
    (r"^.*信息字典信息集合$",
     "解决方案信息字典信息集合：归档对象组（档案+Info+双图+图数据+参数字典，共 16 对象）的管理字典。"),
    (r"^.*问答流图结构.*信息流$", "问答流图结构字段信息流对象（结构映射/节点状态/内连接/节点域）。"),
    (r"^.*文件地址$|^.*文件夹地址$", "文件/文件夹地址信息对象。"),
    (r"^.*(质性|类型).*$", "质性/类型字典条目对象：作为其他对象槽的质性或类型标注引用。"),
    (r"^.*知识库$", "知识库登记项：内核字典中的注册行，引用本库启动信息。"),
]

# 仅系统/插件库适用的兜底：这些词在 Epi 领域名中是普通词素
SYS_NAME_RULES = [
    (r"^.*(参数|语境|内连接|状态|映射|管理|注册|字典|集合|语言|表达|链接库|符号|区间|地址|存储|检索|序偶|序|信息|记录|表|项).*$",
     "内核/基础设施构件对象：{n}。"),
]
SYS_DIRS = {"KRS_Base", "Bootstrap_KRS", "Constant_KRS", "Service_KRS",
            "Context_KRS", "Workshop_KRS", "Assist_KRS", "MaterialType_KRS",
            "Math_KRS", "Filter_KRS"}

ARCH_PREFIX = [
    ("Bootstrap", "自举流水线解决方案归档对象：{n}。"),
    ("Service", "服务解决方案归档对象：{n}——daemon 路由表可路由的服务 op 解法。"),
    ("Workshop", "工作坊解决方案归档对象：{n}。"),
    ("Assist", "辅助函数解决方案归档对象：{n}——前端经 Assist_* 委托执行的知识库操作解法。"),
    ("Math", "数学映射解决方案归档对象：{n}——数学库算术映射的脚本解法归档。"),
    ("Context", "语境构造解决方案归档对象：{n}。"),
]

MT_KRS_DESC = {
    "MaterialType": "质料类型标注根对象：质性→质料类型码登记的入口，供前端解码槽位显示。",
    "UInt": "质料类型标注：UInt——标注质性槽质料为无符号整数。",
    "SuperIndex": "质料类型标注：SuperIndex——标注质性槽质料为超索引引用。",
    "Bool": "质料类型标注：Bool——标注质性槽质料为布尔。",
    "TextStream": "质料类型标注：TextStream——标注质性槽质料为文本流。",
}

# Filter_KRS 全未命名前言槽位（按 SI 序对位标准库前言）
PREAMBLE_SLOTS = [
    "库前言槽位·管理者：本库意向性对象管理器本体。",
    "库前言槽位·第一存储页：SubEES 页结构首页。",
    "库前言槽位·占用区间页对象：ISID 页对象/占用区间记录载体。",
    "库前言槽位·意向性管理者字典（ISID）：对象超索引占用区间登记。",
    "库前言槽位·基础信息：文件夹地址/DLL/符号表引用登记。",
    "库前言槽位·通用映射符号表：Map 名→符号项登记。",
]


def describe(si, name, refs, si2name, arch_owner, preamble_idx, lib_dir="", doc=""):
    """生成单对象描述。arch_owner=所属归档组名（回溯识别），preamble_idx=前言槽位。
    doc 非空（对象自带 doc 质性 786466）时优先采用领域作者写的描述。"""
    if doc:
        return doc
    if name in MT_KRS_DESC:
        return MT_KRS_DESC[name]
    if not name:
        if preamble_idx is not None and preamble_idx < len(PREAMBLE_SLOTS):
            return PREAMBLE_SLOTS[preamble_idx]
        if arch_owner:
            return f"解决方案「{arch_owner}」归档伴随对象：前/后图节点数据或参数字典槽位。"
        if not refs:
            return "预留槽/未命名对象：区间占位或归档伴随槽位，当前无显示名与引用。"
        return "基础设施对象（未命名）：字典/页/归档伴随槽位之一，关联见引用列。"
    for pat, tpl in NAME_RULES:
        m = re.match(pat, name)
        if m:
            return tpl.format(m=m.groups(), n=name)
    if lib_dir in SYS_DIRS:
        for pat, tpl in SYS_NAME_RULES:
            m = re.match(pat, name)
            if m:
                return tpl.format(m=m.groups(), n=name)
    for prefix, tpl in ARCH_PREFIX:
        if name.startswith(prefix):
            return tpl.format(n=name)
    for tail in ("Post",):
        if name.endswith(tail):
            return f"父任务海报解决方案归档对象：{name}。"
    # 领域对象：用首个引用的类型名做标注
    if refs:
        tname = si2name.get(refs[0])
        if tname:
            return f"领域意向性对象：{name}（类型：{tname}）。"
    return f"领域意向性对象：{name}。"


def parse_manual(text):
    """解析既有手册 → {si: (name, desc, locked)}
    描述以 `*` 开头 = 人工锁定行：重生成时原样保留（输出时保留 `*` 标记）。"""
    out = {}
    for line in text.splitlines():
        m = ROW_RE.match(line.strip())
        if m:
            desc = m.group(3).strip()
            locked = desc.startswith("*")
            out[int(m.group(1))] = (m.group(2).strip(), desc.lstrip("*").strip(), locked)
    return out


def arch_owner_map(objs):
    """回溯识别：未命名对象归属最近前向的归档对象。
    归档对象 = ASCII 标识符名且 refs[0] 指向「解决方案信息字典信息集合」；
    归档组 = 档案名 → 图数据/参数字典等伴随槽位（至下一个归档名止）。"""
    by_si = {o["si"]: (o.get("name") or "") for o in objs}
    owner = {}
    last_arch = None
    for o in sorted(objs, key=lambda x: x["si"]):
        nm = o.get("name") or ""
        refs = o.get("refs") or []
        is_arch = (bool(nm) and re.match(r"^[A-Za-z][A-Za-z0-9_\-]*$", nm)
                   and bool(refs) and "信息字典信息集合" in by_si.get(refs[0], ""))
        if is_arch:
            last_arch = nm
        elif nm:
            last_arch = None
        elif last_arch:
            owner[o["si"]] = last_arch
    return owner


def is_preamble_lib(objs):
    """全对象未命名且 ≤8 个 → 纯前言库（如 Filter_KRS），按槽位描述。"""
    return len(objs) <= 8 and all(not o.get("name") for o in objs)


def gen_manual(lib, objs, si2name, old):
    owners = arch_owner_map(objs)
    preamble = is_preamble_lib(objs)
    named = sum(1 for o in objs if o.get("name"))
    removed = [si for si in old if si not in {o["si"] for o in objs}]
    lines = []
    lines.append(f"# {lib['name']} · 意向性对象手册")
    lines.append("")
    lines.append(f"- 库目录：`KRS/{lib['dir']}`")
    lines.append(f"- 登记 SI：{lib['id']} · 语境 SI：{lib['context']}")
    lines.append(f"- 对象数：{len(objs)}（命名 {named} / 未命名 {len(objs) - named}）")
    lines.append(f"- 生成时间：{time.strftime('%Y-%m-%d %H:%M:%S')}（tools/krs_manual_gen.py）")
    lines.append("")
    lines.append("> 维护约定：本表与库内意向性对象一一对应；对象的注册/注销/改名必须同批更新本手册"
                 "（可重跑 `python tools/krs_manual_gen.py --lib " + lib["dir"] + "` 重新对齐）。"
                 "**人工修订描述时请在描述前加 `*`**——未加 `*` 的行视为自动行，重生成时会被规则刷新。")
    lines.append("")
    lines.append("| SI | 名称 | 描述 |")
    lines.append("|---|---|---|")
    for i, o in enumerate(sorted(objs, key=lambda x: x["si"])):
        si, nm = o["si"], (o.get("name") or "")
        if si in old and old[si][2]:
            desc = "*" + old[si][1]  # 人工锁定行原样保留
        else:
            desc = describe(si, nm, o.get("refs") or [], si2name,
                            owners.get(si), i if preamble else None, lib["dir"],
                            o.get("doc") or "")
        lines.append(f"| {si} | {nm or '—'} | {desc} |")
    if removed:
        lines.append("")
        lines.append("## 已注销（历史对象，当前枚举不存在）")
        lines.append("")
        for si in removed:
            lines.append(f"- SI {si}：{old[si][0] or '—'}（{old[si][1]}）")
    lines.append("")
    return "\n".join(lines)


DOC_QUALITY = 786466  # 领域 doc 质性（Epi_Schema 稳定 SI）


def _tlv(v):
    """svc 原始载荷解包：(tag, content) → Python 值。"""
    if not isinstance(v, tuple) or len(v) != 2:
        return v
    tag, c = v
    if tag == 2:
        return c
    if tag == 3:
        return bytes(c).rstrip(b"\0").decode("utf-8", "replace") if isinstance(c, (bytes, bytearray)) else c
    if tag == 4:
        return [_tlv(x) for x in c]
    if tag == 1:
        return c
    return c


def fetch_docs(objects):
    """为命名对象补 doc 槽文本（--docs）。逐对象 kbase.object 读取 q=786466 质料。"""
    sys.path.insert(0, os.path.join(ROOT, "tools"))
    import svc
    n = 0
    for ctx, objs in objects.items():
        for o in objs:
            if not o.get("name"):
                continue
            try:
                ok, pay = svc.call("kbase.object",
                                   {"context": int(ctx), "si": o["si"]},
                                   timeout=30, quiet=True)
            except Exception:
                continue
            if not ok or not isinstance(pay, tuple):
                continue
            try:
                rows = _tlv(pay)
                kv = {}
                for row in rows:
                    if isinstance(row, list) and len(row) == 2:
                        kv[row[0]] = row[1]
                for pair in kv.get("pairs") or []:
                    pd = {}
                    for p in pair:
                        if isinstance(p, list) and len(p) == 2:
                            pd[p[0]] = p[1]
                    if pd.get("q") != DOC_QUALITY:
                        continue
                    mv = None
                    for p in pd.get("m") or []:
                        if isinstance(p, list) and len(p) == 2 and p[0] == "v":
                            mv = p[1]
                    if mv:
                        o["doc"] = str(mv)
                        n += 1
            except Exception:
                continue
    print(f"docs: {n} objects")


def collect(offline):
    if offline:
        d = json.load(open(DATA, encoding="utf-8"))
        return d["index"], d["objects"]
    sys.path.insert(0, os.path.join(ROOT, "tools"))
    import svc

    def s(x):
        if isinstance(x, (bytes, bytearray)):
            b = bytes(x).rstrip(b"\0")
            for enc in ("utf-8", "gbk"):
                try:
                    return b.decode(enc)
                except Exception:
                    pass
            return "hex:" + b[:32].hex()
        return x

    def obj(p):
        tag, c = p
        return [obj(x) for x in c] if tag == 4 else s(c)

    def kvlist(p):
        out = []
        for row in p[1]:
            d = {}
            for kv in row[1]:
                d[s(kv[1][0][1])] = obj(kv[1][1])
            out.append(d)
        return out

    ok, pay = svc.call("kbase.list", {})
    klist = kvlist(pay)
    ok2, pay2 = svc.call("kbase.dirs", {})
    dirs = kvlist(pay2)
    dir_by_entry = {d["entry"]: d["dir"] for d in dirs}
    dir_by_entry[2] = "KRS_Base"
    idx, objects = [], {}
    for r in klist:
        rec = {"id": r["id"], "name": r["name"], "context": r["context"],
               "objects": r["objects"], "system": r.get("system", False),
               "dir": dir_by_entry.get(r["id"])}
        idx.append(rec)
        ok3, pay3 = svc.call("kbase.objects", {"context": r["context"]}, timeout=30)
        objects[str(r["context"])] = kvlist(pay3) if ok3 else []
    json.dump({"index": idx, "objects": objects},
              open(DATA, "w", encoding="utf-8"), ensure_ascii=False, indent=0)
    if "--docs" in sys.argv:
        # 仅对 --lib 指定的库抓 doc（全库抓取会退化为数千次对象读取）
        only_dir = None
        if "--lib" in sys.argv:
            only_dir = sys.argv[sys.argv.index("--lib") + 1]
        if only_dir:
            keep = {str(l["context"]) for l in idx if l["dir"] == only_dir}
            sub = {k: v for k, v in objects.items() if k in keep}
            fetch_docs(sub)
            for k, v in sub.items():
                objects[k] = v
        else:
            fetch_docs(objects)
    return idx, objects


def main():
    only = None
    offline = "--offline" in sys.argv
    if "--lib" in sys.argv:
        only = sys.argv[sys.argv.index("--lib") + 1]
    idx, objects = collect(offline)
    si2name = {}
    for objs in objects.values():
        for o in objs:
            if o.get("name"):
                si2name[o["si"]] = o["name"]
    total = 0
    for lib in idx:
        if only and lib["dir"] != only:
            continue
        objs = objects.get(str(lib["context"])) or []
        path = os.path.join(KRS, lib["dir"], MANUAL_NAME)
        old = {}
        if os.path.exists(path):
            old = parse_manual(open(path, encoding="utf-8").read())
        text = gen_manual(lib, objs, si2name, old)
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
        total += 1
        print(f"{lib['dir']}: {len(objs)} objs -> {MANUAL_NAME}")
    print(f"done: {total} manuals")


if __name__ == "__main__":
    main()
