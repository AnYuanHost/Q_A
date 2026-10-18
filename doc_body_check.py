# -*- coding: utf-8 -*-
"""
语义核对: 对每篇带 Map 签名的文档, 找到对应 XFunction 的实现体,
提取函数体中引用的键名/集合名, 与文档正文提到的名称比对。
输出可疑差异清单供人工修正。
"""
import re, json
from pathlib import Path

ROOT = Path(r"D:\AGI\Q_A\AI0001\Q_A")
DOC_ROOT = ROOT / "Doc" / "MD" / "Lib_Introduce"
SRC_EXTS = {".h", ".hpp", ".cpp", ".c", ".cc"}
SKIP_DIRS = {"Doc", ".git", "x64", "Debug", "Release", "ipch"}

def strip_comments(t):
    t = re.sub(r"/\*.*?\*/", " ", t, flags=re.S)
    t = re.sub(r"//[^\n]*", " ", t)
    return t

# ---- 收集所有源码文本 ----
src_texts = {}
for p in ROOT.rglob("*"):
    if p.suffix.lower() not in SRC_EXTS or not p.is_file():
        continue
    rel = p.relative_to(ROOT)
    if set(rel.parts) & SKIP_DIRS or ("KRS" in rel.parts and "Data" in rel.parts):
        continue
    src_texts[str(rel)] = strip_comments(p.read_text(encoding="utf-8", errors="ignore"))

ALL = "\n".join(src_texts.values())

# ---- 一次性提取所有函数体 ----
FUNC_RE = re.compile(
    r"([A-Za-z_][A-Za-z0-9_:~]*\s+)?([A-Za-z_][A-Za-z0-9_]*)\s*"
    r"\(\s*Element\s*&\s*\w+\s*,\s*Element\s*&\s*\w+\s*\)\s*\{", re.S)

FUNC_BODIES = {}  # name -> (body, file)
for rel, text in src_texts.items():
    for m in FUNC_RE.finditer(text):
        name = m.group(2)
        if name in FUNC_BODIES:
            continue
        i = m.end() - 1
        depth, j = 0, i
        n = len(text)
        while j < n:
            c = text[j]
            if c == "{": depth += 1
            elif c == "}":
                depth -= 1
                if depth == 0:
                    FUNC_BODIES[name] = (text[i:j+1], rel)
                    break
            j += 1

def find_func_body(name):
    return FUNC_BODIES.get(name, (None, None))

# ---- 文档遍历 ----
MAP_RE = re.compile(r"\bMap\s+([A-Za-z_][A-Za-z0-9_]*)\s*\(([^;]*?)\)", re.S)
CODE_BLOCK = re.compile(r"```[^\n]*\n(.*?)```", re.S)
IDENT = re.compile(r"[A-Za-z_][A-Za-z0-9_]*")
GENERIC = {"Element","Domain","Range","Map","Function","NullElement","EmptyElement",
           "UInt","bool","true","false","return","if","else","for","while","CopyElement",
           "GetEleOrder","GetEleMap","PutEleMap","ReleaseElementFunction","CopyElementFunction"}

report = []
checked = 0
for f in sorted(DOC_ROOT.rglob("*.md")):
    stem = f.stem
    text = f.read_text(encoding="utf-8", errors="ignore")
    # 找函数名: 签名第三参数 或 stem+Function
    fn = None
    for blk in CODE_BLOCK.findall(text):
        for m in MAP_RE.finditer(blk):
            if m.group(1) == stem:
                args = [a.strip().lstrip("&") for a in m.group(2).split(",")]
                if len(args) >= 3:
                    fn = args[-1].rstrip(";")
    if not fn:
        fn = stem + "Function"
    body, src = find_func_body(fn)
    if not body:
        # 试试名字不带 Function
        body, src = find_func_body(stem + "Function")
        fn = stem + "Function"
    if not body:
        continue
    checked += 1
    body_ids = {t for t in IDENT.findall(body)
                if len(t) > 4 and t not in GENERIC and not t.endswith("Function")}
    # 文档正文(去代码块)中的标识符
    prose = CODE_BLOCK.sub(" ", text)
    doc_ids = set(IDENT.findall(prose))
    missing_in_doc = sorted(t for t in body_ids if t not in doc_ids and t not in text)
    # 文档描述里的键名但函数体没有 -> 也可能漂移(噪音大, 仅记录 Set 结尾的)
    doc_sets = {t for t in doc_ids if t.endswith("Set") and len(t) > 6}
    unused_sets = sorted(t for t in doc_sets if t not in body)
    if missing_in_doc or unused_sets:
        report.append({
            "doc": str(f.relative_to(ROOT)), "stem": stem, "func": fn,
            "src": src,
            "body_keys_not_in_doc": missing_in_doc,
            "doc_sets_not_in_body": unused_sets,
        })

print(f"核对函数体: {checked} 篇, 可疑: {len(report)} 篇\n")
for r in report:
    print(f"== {r['stem']}  [{r['src']}]")
    print(f"   函数体用到但文档未提: {r['body_keys_not_in_doc'][:8]}")
    print(f"   文档提到但函数体未用: {r['doc_sets_not_in_body'][:8]}")
Path("body_diff.json").write_text(json.dumps(report, ensure_ascii=False, indent=1), encoding="utf-8")
