# -*- coding: utf-8 -*-
"""
高精度散文检查:
A) "接受X（EN）为定义域，Y（EN）为值域" 中的英文名与签名参数比对
B) "其格式为：<a, b>" / 文中出现的英文标识符是否在源码中存在
C) 相对 .md 链接是否可解析
只报告, 不修改。
"""
import re, json
from pathlib import Path

ROOT = Path(r"D:\AGI\Q_A\AI0001\Q_A")
DOC_ROOT = ROOT / "Doc" / "MD" / "Lib_Introduce"
SRC_EXTS = {".h", ".hpp", ".cpp", ".c", ".cc"}
SKIP_DIRS = {"Doc", ".git", "x64", "Debug", "Release", "ipch"}

corpus_parts = []
for p in ROOT.rglob("*"):
    if p.suffix.lower() not in SRC_EXTS or not p.is_file():
        continue
    rel = p.relative_to(ROOT)
    if set(rel.parts) & SKIP_DIRS or ("KRS" in rel.parts and "Data" in rel.parts):
        continue
    t = re.sub(r"/\*.*?\*/", " ", p.read_text(encoding="utf-8", errors="ignore"), flags=re.S)
    t = re.sub(r"//[^\n]*", " ", t)
    corpus_parts.append(t)
CORPUS = "\n".join(corpus_parts)

CODE_BLOCK = re.compile(r"```[^\n]*\n(.*?)```", re.S)
MAP_RE = re.compile(r"\bMap\s+([A-Za-z_][A-Za-z0-9_]*)\s*\(([^;]*?)\)", re.S)
# 散文定义域/值域声明: 接受xxx（EngName）为定义域，xxx（EngName）为值域
DOM_RE = re.compile(r"接受[^，。；]*?（([A-Za-z_][A-Za-z0-9_]*)）为定义域[，,][^，。；]*?（([A-Za-z_][A-Za-z0-9_]*)）为值域")
FMT_RE = re.compile(r"格式为[：:]\s*<([^>]*)>")
LINK_RE = re.compile(r"\[[^\]]*\]\(([^)]+\.md)\)")
IDENT = re.compile(r"[A-Za-z_][A-Za-z0-9_]*")

issues_dom, issues_fmt, issues_link = [], [], []

for f in sorted(DOC_ROOT.rglob("*.md")):
    rel = str(f.relative_to(ROOT))
    text = f.read_text(encoding="utf-8", errors="ignore")

    # A) 定义域/值域声明 vs 签名
    sig_args = None
    for blk in CODE_BLOCK.findall(text):
        m = MAP_RE.search(blk)
        if m and m.group(1) == f.stem:
            sig_args = [a.strip().lstrip("&").rstrip(";") for a in m.group(2).split(",")]
    dm = DOM_RE.search(text)
    if sig_args and len(sig_args) >= 2 and dm:
        doc_dom, doc_rng = dm.group(1), dm.group(2)
        if doc_dom != sig_args[0] or doc_rng != sig_args[1]:
            issues_dom.append((rel, doc_dom, doc_rng, sig_args[0], sig_args[1]))

    # B) 格式为:<...> 内的标识符存在性
    for fm in FMT_RE.finditer(text):
        names = [t for t in IDENT.findall(fm.group(1)) if len(t) > 3]
        missing = [t for t in names if t not in CORPUS]
        if missing:
            issues_fmt.append((rel, missing, fm.group(1)))

    # C) 链接有效性
    for lm in LINK_RE.finditer(text):
        target = (f.parent / lm.group(1)).resolve()
        if not target.exists():
            issues_link.append((rel, lm.group(1)))

print("=== A) 定义域/值域声明与签名不符 ===")
for r in issues_dom:
    print(f"  {r[0]}\n    文档: {r[1]} -> {r[2]}   签名: {r[3]} -> {r[4]}")
print(f"\n=== B) 格式元���名在源码中不存在 ===")
for r in issues_fmt:
    print(f"  {r[0]}\n    缺失: {r[1]}   (格式: {r[2]})")
print(f"\n=== C) 失效链接 ===")
for r in issues_link:
    print(f"  {r[0]}  -> {r[1]}")

json.dump({"dom": issues_dom, "fmt": issues_fmt, "link": issues_link},
          open("prose_issues.json", "w", encoding="utf-8"), ensure_ascii=False, indent=1)
print(f"\n统计: 域/值域不符 {len(issues_dom)}, 格式缺失 {len(issues_fmt)}, 坏链 {len(issues_link)}")
