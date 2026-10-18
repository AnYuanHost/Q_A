# -*- coding: utf-8 -*-
"""
比对每篇 API 文档中的 Map 签名与源码中实际的 Map 注册签名。
源码模式: Map Name(&DomainSet, &RangeSet, NameFunction);
文档模式: 代码块内同样形式。
输出: 签名不一致清单 (JSON + 打印), 不修改文件(由后续步骤决定修复方式)。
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

# 源码 Map 注册: Map Name(&A, &B, Fn);  (可能跨行)
MAP_RE = re.compile(r"\bMap\s+([A-Za-z_][A-Za-z0-9_]*)\s*\(([^;]*?)\)\s*;", re.S)
src_maps = {}   # name -> (args_str_normalized, file)
for p in ROOT.rglob("*"):
    if p.suffix.lower() not in SRC_EXTS or not p.is_file():
        continue
    rel = p.relative_to(ROOT)
    if set(rel.parts) & SKIP_DIRS:
        continue
    if "KRS" in rel.parts and "Data" in rel.parts:
        continue
    text = strip_comments(p.read_text(encoding="utf-8", errors="ignore"))
    for m in MAP_RE.finditer(text):
        name, args = m.group(1), re.sub(r"\s+", " ", m.group(2)).strip()
        src_maps[name] = (args, str(rel))

print(f"源码 Map 注册: {len(src_maps)} 个")

CODE_BLOCK = re.compile(r"```[^\n]*\n(.*?)```", re.S)
results = {"match": [], "sig_diff": [], "no_src_map": [], "no_doc_sig": [], "unrelated": []}

for f in sorted(DOC_ROOT.rglob("*.md")):
    stem = f.stem
    text = f.read_text(encoding="utf-8", errors="ignore")
    # 找文档中以 stem 或 h1 为名的 Map 签名
    doc_sig = None
    for blk in CODE_BLOCK.findall(text):
        for m in MAP_RE.finditer(blk):
            if m.group(1) == stem:
                doc_sig = re.sub(r"\s+", " ", m.group(2)).strip()
    if doc_sig is None:
        # 文档无 Map 签名 -> 看是否概念文档
        results["no_doc_sig"].append(stem)
        continue
    if stem not in src_maps:
        results["no_src_map"].append(stem)
        continue
    src_sig = src_maps[stem][0]
    if doc_sig == src_sig:
        results["match"].append(stem)
    else:
        results["sig_diff"].append((stem, doc_sig, src_sig, src_maps[stem][1], str(f.relative_to(ROOT))))

print(f"签名一致: {len(results['match'])}")
print(f"签名不一致: {len(results['sig_diff'])}")
print(f"源码无对应 Map: {len(results['no_src_map'])}")
print(f"文档无 Map 签名(概念页): {len(results['no_doc_sig'])}")
print("\n=== 签名不一致 ===")
for stem, ds, ss, sf, df in results["sig_diff"]:
    print(f"\n{stem}\n  doc: Map {stem}({ds})\n  src: Map {stem}({ss})   [{sf}]")

Path("sig_diff.json").write_text(json.dumps(results["sig_diff"], ensure_ascii=False, indent=1), encoding="utf-8")
