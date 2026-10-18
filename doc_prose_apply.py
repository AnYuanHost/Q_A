# -*- coding: utf-8 -*-
"""
综合修复:
A) 散文 定义域/值域 声明 -> 对齐源码签名(含中文名)
B) 格式名错别字 -> 替换为源码中真实标识符
C) 失效相对链接 -> 重定位到实际文件
"""
import re, json
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(r"D:\AGI\Q_A\AI0001\Q_A")
DOC_ROOT = ROOT / "Doc" / "MD" / "Lib_Introduce"
issues = json.loads(Path("prose_issues.json").read_text(encoding="utf-8"))

# ---------- 中文名映射 ----------
MANUAL_CN = {
    "ElementOrderIndexPairSet": "元素序列索引序偶集合",
    "TwoUIntPairSet": "双无符号整型序偶集合",
    "OpenFstreamParameterPair": "文件流打开参数序偶",
    "OrderedPairSet": "元素序偶集合",
}
PAIR = re.compile(r"([一-鿿][一-鿿A-Za-z_0-9]*?)（([A-Za-z_][A-Za-z0-9_]*)）")
cn_map = defaultdict(Counter)
for f in DOC_ROOT.rglob("*.md"):
    text = f.read_text(encoding="utf-8", errors="ignore")
    for m in PAIR.finditer(text):
        cn, en = m.group(1), m.group(2)
        if len(en) > 4 and len(cn) <= 15:
            cn_map[en][cn] += 1
for k, v in MANUAL_CN.items():
    cn_map[k] = Counter({v: 999})

def cn(en):
    c = cn_map.get(en)
    return c.most_common(1)[0][0] if c else None

# ---------- A) 域/值域声明修复 ----------
# 接受DESC（EN）为定义域，DESC（EN）为值域
DECL = re.compile(
    r"(接受)([^，（\n]{0,20})（([A-Za-z_][A-Za-z0-9_]*)）为定义域([，,])\s*"
    r"([^，（\n]{0,20})（([A-Za-z_][A-Za-z0-9_]*)）为值域")

log = {"dom_fixed": [], "dom_skip": [], "fmt_fixed": [], "link_fixed": [], "link_fail": []}

by_file = defaultdict(list)
for rel, dd, dr, sd, sr in issues["dom"]:
    by_file[rel].append((dd, dr, sd, sr))

for rel, lst in by_file.items():
    p = ROOT / rel
    text = p.read_text(encoding="utf-8")
    for dd, dr, sd, sr in lst:
        def repl(m, sd=sd, sr=sr, dd=dd, dr=dr):
            if m.group(3) != dd or m.group(6) != dr:
                return m.group(0)
            cn_d, cn_r = cn(sd), cn(sr)
            if not cn_d or not cn_r:
                return None
            return f"{m.group(1)}{cn_d}（{sd}）为定义域{m.group(4)}{cn_r}（{sr}）为值域"
        new_text, n = DECL.subn(lambda m: (repl(m) or m.group(0)), text, count=1)
        if new_text != text:
            text = new_text
            log["dom_fixed"].append((rel, dd, dr, sd, sr))
        else:
            log["dom_skip"].append((rel, dd, dr, sd, sr))
    p.write_text(text, encoding="utf-8")

# ---------- B) 格式名错别字 ----------
FIX_MAP = {
    "ElementEnvironemntSearcher": "ElementEnvironmentSearcher",
    "ElementEnvironemntSet": "ElementEnvironmentSet",
    "LexOrderSearcher": "LexOrderEES",
    "SuperIdnexSubEES": "SuperIndexSubEES",
    "SueprIdnexSubEES": "SuperIndexSubEES",
    "QuestionTreeNodeSet": "QuestionTreeNode",
}
fmt_files = defaultdict(set)
for rel, missing, fmt in issues["fmt"]:
    for name in missing:
        fmt_files[rel].add(name)
for rel, names in fmt_files.items():
    p = ROOT / rel
    text = p.read_text(encoding="utf-8")
    for name in names:
        tgt = FIX_MAP.get(name)
        if tgt and name in text:
            text = text.replace(name, tgt)
            log["fmt_fixed"].append((rel, name, tgt))
    p.write_text(text, encoding="utf-8")

# ---------- C) 失效链接 ----------
md_index = defaultdict(list)
for f in DOC_ROOT.rglob("*.md"):
    md_index[f.name].append(f)
LINK_RE = re.compile(r"(\[[^\]]*\]\()([^)]+\.md)(\))")
link_files = defaultdict(list)
for rel, target in issues["link"]:
    link_files[rel].append(target)
for rel, targets in link_files.items():
    p = ROOT / rel
    text = p.read_text(encoding="utf-8")
    changed = False
    for t in set(targets):
        base = Path(t).name
        cands = md_index.get(base, [])
        if len(cands) == 1:
            new_rel = Path(cands[0]).relative_to(p.parent)
            new_t = "/".join(new_rel.parts)
            text = text.replace(f"({t})", f"({new_t})")
            log["link_fixed"].append((rel, t, new_t))
            changed = True
        else:
            log["link_fail"].append((rel, t, len(cands)))
    if changed:
        p.write_text(text, encoding="utf-8")

print(f"A) 域/值域声明修复: {len(log['dom_fixed'])}, 跳过(缺中文映射): {len(log['dom_skip'])}")
for r in log["dom_skip"]:
    print("   skip:", r)
print(f"B) 格式名修复: {len(log['fmt_fixed'])}")
print(f"C) 链接修复: {len(log['link_fixed'])}, 无法定位: {len(log['link_fail'])}")
for r in log["link_fail"]:
    print("   fail:", r)
json.dump(log, open("fix_log.json", "w", encoding="utf-8"), ensure_ascii=False, indent=1)
