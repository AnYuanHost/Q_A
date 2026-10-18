# -*- coding: utf-8 -*-
"""将文档中不一致的 Map 签名修正为源码中的真实签名。"""
import re, json
from pathlib import Path

ROOT = Path(r"D:\AGI\Q_A\AI0001\Q_A")
diffs = json.loads(Path("sig_diff.json").read_text(encoding="utf-8"))

fixed, failed = [], []
for stem, doc_sig, src_sig, src_file, doc_file in diffs:
    p = ROOT / doc_file
    text = p.read_text(encoding="utf-8")
    # 匹配文档中的 Map stem(...) (允许全角逗号、任意空白)
    pat = re.compile(r"Map\s+" + re.escape(stem) + r"\s*\([^)\n]*\)")
    m = pat.search(text)
    if not m:
        failed.append((stem, doc_file)); continue
    new_sig = f"Map {stem}({src_sig})".rstrip(";").rstrip()
    text = text[:m.start()] + new_sig + text[m.end():]
    p.write_text(text, encoding="utf-8")
    fixed.append(stem)

print(f"已修正: {len(fixed)}")
print(f"未找到签名: {len(failed)}")
for s, d in failed:
    print("  ", s, d)
