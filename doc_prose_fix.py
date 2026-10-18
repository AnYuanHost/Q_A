# -*- coding: utf-8 -*-
"""建立 英文名->中文名 映射, 预览可修复的定义域/值域声明。"""
import re, json
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(r"D:\AGI\Q_A\AI0001\Q_A")
DOC_ROOT = ROOT / "Doc" / "MD" / "Lib_Introduce"

# 中文（Eng） -> Eng: 中文名
PAIR = re.compile(r"([一-鿿][一-鿿A-Za-z_0-9]*?)（([A-Za-z_][A-Za-z0-9_]*)）")
cn_map = defaultdict(Counter)
for f in DOC_ROOT.rglob("*.md"):
    text = f.read_text(encoding="utf-8", errors="ignore")
    for m in PAIR.finditer(text):
        cn, en = m.group(1), m.group(2)
        if len(en) > 4 and len(cn) <= 20:
            cn_map[en][cn] += 1

need = set()
issues = json.loads(Path("prose_issues.json").read_text(encoding="utf-8"))
for rel, dd, dr, sd, sr in issues["dom"]:
    need.update([sd, sr])

print("需要修复的签名集合名及其中文映射:")
for n in sorted(need):
    c = cn_map.get(n)
    print(f"  {n:50s} -> {c.most_common(1)[0] if c else '无映射!'}")
