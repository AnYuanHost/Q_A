# -*- coding: utf-8 -*-
"""
审查 Doc/MD/Lib_Introduce 下的 API 文档是否与源代码一致。
判定规则:
  - 主题标识符(文件名 stem)存在于源码 -> 有效
  - 主题标识符不存在且形似 API 名 -> 已过时
  - 主题存在但引用了已不存在的"被文档化的 API" -> 部分过时
  - 概念/概述文档无法自动判定 -> 未判定
输出:
  - 对过时/部分过时文档顶部插入横幅
  - 生成 Doc/MD/Review_Report.md 汇总报告
"""
import re
import sys
import json
import difflib
from pathlib import Path
from datetime import date

ROOT = Path(r"D:\AGI\Q_A\AI0001\Q_A")
DOC_ROOT = ROOT / "Doc" / "MD" / "Lib_Introduce"
REPORT = ROOT / "Doc" / "MD" / "Review_Report.md"
TODAY = "2026-10-18"

SRC_EXTS = {".h", ".hpp", ".cpp", ".c", ".cc"}
SKIP_DIRS = {"Doc", ".git", "x64", "Debug", "Release", "ipch"}
# KRS/Data 下是数据文件, 排除
def in_skip(p: Path) -> bool:
    parts = set(p.parts)
    if parts & SKIP_DIRS:
        return True
    if "KRS" in p.parts and "Data" in p.parts:
        return True
    return False

IDENT = re.compile(r"[A-Za-z_][A-Za-z0-9_]*")
CPP_KEYWORDS = {
    "int","char","short","long","float","double","void","bool","signed","unsigned",
    "const","static","extern","inline","virtual","friend","class","struct","union",
    "enum","typedef","namespace","using","template","typename","return","if","else",
    "for","while","do","switch","case","default","break","continue","goto","new",
    "delete","this","sizeof","public","private","protected","operator","try","catch",
    "throw","auto","nullptr","true","false","and","or","not","wchar_t","include",
    "define","ifdef","ifndef","endif","pragma","once","elif","undef","error","line",
    "volatile","mutable","explicit","register","restrict","constexpr","noexcept",
    "decltype","static_assert","alignof","alignas","concept","requires","export",
    "import","module","asm","main","std","string","vector","map","set","list",
    "cout","cin","endl","NULL",
}

def strip_comments(text: str, keep_strings: bool = False) -> str:
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    text = re.sub(r"//[^\n]*", " ", text)
    if not keep_strings:
        text = re.sub(r'"(\\.|[^"\\])*"', '""', text)
        text = re.sub(r"'(\\.|[^'\\])*'", "''", text)
    return text

# ---------- 1. 构建全局源码标识符索引 ----------
print("扫描源代码 ...", flush=True)
src_index = {}          # ident -> set(proj)
src_files = []
for p in ROOT.rglob("*"):
    if p.suffix.lower() in SRC_EXTS and p.is_file() and not in_skip(p.relative_to(ROOT)):
        src_files.append(p)

corpus_parts = []
for p in src_files:
    rel = p.relative_to(ROOT)
    proj = rel.parts[0] if len(rel.parts) > 1 else "(root)"
    try:
        text = p.read_text(encoding="utf-8", errors="ignore")
    except Exception:
        continue
    text = strip_comments(text)
    corpus_parts.append(strip_comments(p.read_text(encoding="utf-8", errors="ignore"),
                                     keep_strings=True))
    for tok in IDENT.findall(text):
        if len(tok) >= 3 and tok not in CPP_KEYWORDS:
            src_index.setdefault(tok, set()).add(proj)

CORPUS = "\n".join(corpus_parts)   # 用于子串级存在性检查
ALL_IDENTS = set(src_index)
print(f"源码文件 {len(src_files)} 个, 标识符 {len(ALL_IDENTS)} 个", flush=True)

# ---------- 2. 遍历文档 ----------
md_files = sorted(DOC_ROOT.rglob("*.md"))
print(f"文档 {len(md_files)} 篇", flush=True)

stems = {f.stem for f in md_files}
CODE_BLOCK = re.compile(r"```[^\n]*\n(.*?)```", re.S)
H1 = re.compile(r"^#\s+(.+)$", re.M)
# 概述/概念类文件名模式: 非 API 文档
OVERVIEW = re.compile(
    r"(?i)(^-Project$|_Project$|-Project$|_Case$|Case$|Catalogue|Readme|"
    r"Introduce|_Struct$|_Code$|Namespace$|_Interface$|Interface$|_Manager$|_Set$|_Base$|_Test$|Test$|_List$|_Table$|MainMarkDown|"
    r"_hcpp$|_MD$|_Domain$|_Syntax$|_And_)"
)
SRC_PROJECT_DIRS = {p.name for p in ROOT.iterdir() if p.is_dir()}

def code_idents(text: str):
    ids = set()
    for blk in CODE_BLOCK.findall(text):
        blk = strip_comments(blk)
        for tok in IDENT.findall(blk):
            if len(tok) >= 3 and tok not in CPP_KEYWORDS:
                ids.add(tok)
    return ids

def is_ident_like(s: str) -> bool:
    return bool(re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", s))

BANNER_OUT = (
    "> [!WARNING]\n"
    "> **已过时(Outdated)** - 经 {date} 源码审查, 本文档主题标识符 `{name}` "
    "未在当前源代码中找到实现, 文档内容很可能已不再适用。\n\n"
)
BANNER_PART = (
    "> [!CAUTION]\n"
    "> **部分过时** - 经 {date} 源码审查, 本文档引用的以下 API 已不在源代码中实现: {names}。"
    " 相关内容可能已失效。\n\n"
)
BANNER_MIS = (
    "> [!NOTE]\n"
    "> **名称存疑** - 经 {date} 源码审查, 本文档标题 `{name}` 未在源代码中找到, "
    "最接近的实现标识符为 `{match}`, 可能是文档命名错别字。\n\n"
)

results = []  # (path, stem, status, missing_main, missing_refs)

# 第一遍: 找出"被文档化但源码中不存在"的 API 集合
doc_stem_missing = {s for s in stems if s not in ALL_IDENTS}

BANNER_RE = re.compile(r"\A> \[!(?:WARNING|CAUTION|NOTE)\]\n> [^\n]*\n\n")

changed = []
for f in md_files:
    rel = f.relative_to(ROOT)
    text = f.read_text(encoding="utf-8", errors="ignore")
    # 清除上次运行插入的横幅, 保证幂等
    text = BANNER_RE.sub("", text, count=1)
    f.write_text(text, encoding="utf-8")
    stem = f.stem
    m = H1.search(text)
    h1 = m.group(1).strip().strip("`") if m else ""
    refs = code_idents(text) & stems          # 只统计"被文档化的 API"引用
    refs.discard(stem)
    missing_refs = sorted(r for r in refs if r not in ALL_IDENTS)

    stem_ok = stem in ALL_IDENTS
    h1_ok = is_ident_like(h1) and h1 in ALL_IDENTS
    main_exists = stem_ok or h1_ok
    # 子串级存在性: 标识符不存在但源码中仍出现该名称(模块/文件/命名空间)
    substring_hit = not main_exists and (stem in CORPUS or (h1 and h1 in CORPUS))
    # 文件名等于源码项目目录名或上级文档目录名 -> 模块概述页
    is_module_doc = stem in SRC_PROJECT_DIRS or stem == f.parent.name

    close = []
    if not main_exists and not substring_hit and not is_module_doc and not OVERVIEW.search(stem):
        cand = h1 if is_ident_like(h1) else stem
        close = difflib.get_close_matches(cand, list(ALL_IDENTS), n=2, cutoff=0.90)
        if not close and is_ident_like(stem):
            close = difflib.get_close_matches(stem, list(ALL_IDENTS), n=2, cutoff=0.90)
        status = "MISMATCH" if close else "OUTDATED"
    elif missing_refs:
        status = "PARTIAL"
    elif main_exists:
        status = "VALID"
    else:
        # 概述/概念类文档(模块名以子串形式存在, 或纯概念页)
        status = "UNVERIFIED"

    results.append((rel, stem, status, h1, missing_refs, close))

    if status in ("OUTDATED", "PARTIAL", "MISMATCH"):
        if status == "OUTDATED":
            banner = BANNER_OUT.format(date=TODAY, name=stem)
        elif status == "MISMATCH":
            banner = BANNER_MIS.format(date=TODAY, name=h1 or stem,
                                       match="`, `".join(close))
        else:
            names = ", ".join(f"`{n}`" for n in missing_refs)
            banner = BANNER_PART.format(date=TODAY, names=names)
        f.write_text(banner + text, encoding="utf-8")
        changed.append(str(rel))

# ---------- 3. 汇总报告 ----------
cnt = {"OUTDATED": 0, "PARTIAL": 0, "VALID": 0, "UNVERIFIED": 0, "MISMATCH": 0}
by_status = {"OUTDATED": [], "PARTIAL": [], "UNVERIFIED": [], "MISMATCH": []}
for rel, stem, status, h1, mr, close in results:
    cnt[status] += 1
    if status in by_status:
        by_status[status].append((rel, stem, h1, mr, close))

lines = []
lines.append("# Lib_Introduce 文档源码一致性审查报告\n")
lines.append(f"- 审查日期: {TODAY}")
lines.append(f"- 源码文件: {len(src_files)} 个; 文档: {len(md_files)} 篇")
lines.append(f"- ✅ 有效: {cnt['VALID']} | ⚠️ 部分过时: {cnt['PARTIAL']} | "
             f"❌ 已过时: {cnt['OUTDATED']} | ✏️ 名称存疑: {cnt['MISMATCH']} | "
             f"❔ 未判定: {cnt['UNVERIFIED']}\n")
lines.append("已在过时/部分过时/名称存疑文档顶部插入标记横幅。\n")

lines.append("## ❌ 已过时(主题标识符在源码中不存在)\n")
if not by_status["OUTDATED"]:
    lines.append("无\n")
for rel, stem, h1, mr, close in by_status["OUTDATED"]:
    lines.append(f"- `{stem}` — [{rel.name}]({rel.as_posix()})")
lines.append("")

lines.append("## ✏️ 名称存疑(标题与源码标识符不符, 疑似错别字或已改名)\n")
if not by_status["MISMATCH"]:
    lines.append("无\n")
for rel, stem, h1, mr, close in by_status["MISMATCH"]:
    lines.append(f"- `{stem}`(标题 `{h1}`) — [{rel.name}]({rel.as_posix()}) "
                 f"— 疑似对应: {', '.join(f'`{c}`' for c in close)}")
lines.append("")

lines.append("## ⚠️ 部分过时(引用了已不存在的 API)\n")
if not by_status["PARTIAL"]:
    lines.append("无\n")
for rel, stem, h1, mr, close in by_status["PARTIAL"]:
    lines.append(f"- `{stem}` — [{rel.name}]({rel.as_posix()}) — 缺失: "
                 + ", ".join(f"`{x}`" for x in mr))
lines.append("")

lines.append("## ❔ 未判定(概念/概述文档, 需人工确认)\n")
if not by_status["UNVERIFIED"]:
    lines.append("无\n")
for rel, stem, h1, mr, close in by_status["UNVERIFIED"]:
    lines.append(f"- `{stem}` — [{rel.name}]({rel.as_posix()})")
lines.append("")

REPORT.write_text("\n".join(lines), encoding="utf-8")

print("\n=== 结果 ===")
print(json.dumps(cnt, ensure_ascii=False, indent=2))
print(f"已标记文件数: {len(changed)}")
print("OUTDATED 清单:")
for rel, stem, h1, mr, close in by_status["OUTDATED"]:
    print("  ", stem, "->", rel.as_posix())
print("MISMATCH 清单:")
for rel, stem, h1, mr, close in by_status["MISMATCH"]:
    print("  ", stem, f"(h1={h1})", "疑似:", ", ".join(close))
print("PARTIAL 清单:")
for rel, stem, h1, mr, close in by_status["PARTIAL"]:
    print("  ", stem, "缺失:", ", ".join(mr))
