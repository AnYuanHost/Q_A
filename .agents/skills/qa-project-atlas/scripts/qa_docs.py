#!/usr/bin/env python3
"""Q_A 项目资料直读与检索工具（零第三方依赖）。

支持直接访问仓库内所有文档形态：
  - overview : 实时盘点全仓核心资料数量与可读性状态
  - toc      : 提取超长 Markdown 的标题大纲与精确行号（兼容含裸 \\x00 或 GBK 文件）
  - slice    : 按行号安全读取文本片段（自动处理 UTF-8 / UTF-8-SIG / GBK 与裸 \\x00）
  - search   : 在权威文档范围内检索正则/关键词（自动剔除沙盒副本、备份与构建产物）
  - api      : 在 815 篇逐函数手册（Doc/MD/Lib_Introduce）与 ESM 符号表中定位 C++ API
  - krs      : 查询指定知识库（意向性对象手册 + TLV 摘要）或解决方案（.lan/.pi）
  - docx     : 直接提取 Word (.docx) 段落与表格文本
  - xlsx     : 直接提取 Excel (.xlsx) 工作表与行列内容
  - drawio   : 直接提取 Draw.io (.drawio) / SVG 流程图节点文字

用法示例：
  python -X utf8 .agents/skills/qa-project-atlas/scripts/qa_docs.py overview
  python -X utf8 .agents/skills/qa-project-atlas/scripts/qa_docs.py toc AGENTS.md
  python -X utf8 .agents/skills/qa-project-atlas/scripts/qa_docs.py search "AllowLoad" --scope skills
  python -X utf8 .agents/skills/qa-project-atlas/scripts/qa_docs.py api SubEESSelect
  python -X utf8 .agents/skills/qa-project-atlas/scripts/qa_docs.py krs CalculatorStart
  python -X utf8 .agents/skills/qa-project-atlas/scripts/qa_docs.py xlsx Doc/文档一览.xlsx
  python -X utf8 .agents/skills/qa-project-atlas/scripts/qa_docs.py docx Doc/接口文档/主程序/Q_A.docx --head 60
"""

from __future__ import annotations

import argparse
import html
import pathlib
import re
import sys
import xml.etree.ElementTree as ET
import zipfile
from typing import Iterable, List, Optional, Tuple


def find_repo_root() -> pathlib.Path:
    here = pathlib.Path(__file__).resolve()
    for parent in [here] + list(here.parents):
        if (parent / "Q_A.sln").exists() or (parent / ".git").exists():
            return parent
    return pathlib.Path.cwd().resolve()


ROOT = find_repo_root()

# 检索时必须跳过的镜像副本、备份、构建中间物与第三方目录
EXCLUDED_DIR_NAMES = {
    ".git",
    ".vs",
    "__pycache__",
    "node_modules",
    "dist",
    "ThirdParty",
    "x64",
    "x86",
    "Debug",
    "Release",
    "_dbgcase",
    "_krs_bak",
    "_sbx_calc",
    "_sbx_arch",
    "_semtest",
    "_semtest2",
    "_stale_dll_bak",
    "_dll_test",
    "_dll_work",
    "_dumps",
    "_snapshots",
    "_backup",
    "_deprecated",
}


def is_excluded(path: pathlib.Path) -> bool:
    try:
        rel_parts = path.relative_to(ROOT).parts
    except ValueError:
        rel_parts = path.parts
    for part in rel_parts:
        if part in EXCLUDED_DIR_NAMES:
            return True
    rel_posix = "/".join(rel_parts)
    if "前端网页/app/data/sandbox" in rel_posix or "q_a_mcp/KRS" in rel_posix:
        return True
    return False


def read_text_safe(path: pathlib.Path) -> Tuple[str, str, int]:
    """安全读取文本，返回 (干净文本, 编码名, 裸NUL字节数)。"""
    raw = path.read_bytes()
    nul_count = raw.count(b"\x00")
    cleaned = raw.replace(b"\x00", b"\\0") if nul_count else raw
    for enc in ("utf-8-sig", "utf-8", "gb18030", "latin-1"):
        try:
            return cleaned.decode(enc), enc, nul_count
        except UnicodeDecodeError:
            continue
    return cleaned.decode("utf-8", errors="replace"), "utf-8(replace)", nul_count


def resolve_target(user_path: str) -> pathlib.Path:
    p = pathlib.Path(user_path)
    if not p.is_absolute():
        p = ROOT / p
    p = p.resolve()
    if not p.exists():
        sys.exit(f"[ERROR] 文件不存在: {user_path} (解析路径: {p})")
    return p


def rel_str(path: pathlib.Path) -> str:
    try:
        return path.relative_to(ROOT).as_posix()
    except ValueError:
        return path.as_posix()


def count_tlv_records(raw: bytes) -> int:
    i, n = 0, 0
    total = len(raw)
    while i + 6 <= total:
        if raw[i] == 0xFF:
            ln = int.from_bytes(raw[i + 2 : i + 6], "little")
            if 0 < ln and i + 6 + ln <= total:
                n += 1
                i += 6 + ln
                continue
        i += 1
    return n


# ------------------------- Subcommands -------------------------


def cmd_overview(_args: argparse.Namespace) -> None:
    print("=== Q_A 项目资料全景盘点 ===")
    print(f"仓库根目录: {ROOT.as_posix()}")

    top_docs = [ROOT / "AGENTS.md", ROOT / "README.md", ROOT / "README_DEV.md"]
    print("\n[1] 顶层规约与交接手册:")
    for d in top_docs:
        if d.exists():
            txt, enc, nuls = read_text_safe(d)
            print(f"  - {rel_str(d):20s} | {len(txt.splitlines()):6d} 行 | {d.stat().st_size:8d} B | {enc}" + (f" (含 {nuls} 个 NUL)" if nuls else ""))

    print("\n[2] 智能体规则与 Skill (.agents / .devin):")
    for folder in [ROOT / ".agents/skills", ROOT / ".devin/skills"]:
        if folder.exists():
            for sk in sorted(folder.glob("*/SKILL.md")):
                txt, enc, nuls = read_text_safe(sk)
                has_fm = txt.lstrip().startswith("---")
                flag = "OK" if (has_fm and nuls == 0) else f"WARN(frontmatter={has_fm}, nuls={nuls})"
                print(f"  - {rel_str(sk):48s} | {len(txt.splitlines()):6d} 行 | {flag}")
    for rf in sorted((ROOT / ".devin/rules").glob("*.md")) if (ROOT / ".devin/rules").exists() else []:
        txt, _, _ = read_text_safe(rf)
        print(f"  - {rel_str(rf):48s} | {len(txt.splitlines()):6d} 行 | Rule")

    boot_mds = list((ROOT / "Bootstrap_Base/MD").glob("*.md")) if (ROOT / "Bootstrap_Base/MD").exists() else []
    theory_mds = list((ROOT / "Doc/MD/TextualMaterial").rglob("*.md")) if (ROOT / "Doc/MD/TextualMaterial").exists() else []
    api_mds = list((ROOT / "Doc/MD/Lib_Introduce").rglob("*.md")) if (ROOT / "Doc/MD/Lib_Introduce").exists() else []
    proj_mds = list((ROOT / "Doc/项目资料").rglob("*.md")) if (ROOT / "Doc/项目资料").exists() else []
    docx_all = list((ROOT / "Doc").rglob("*.docx")) if (ROOT / "Doc").exists() else []
    xlsx_all = list((ROOT / "Doc").rglob("*.xlsx")) if (ROOT / "Doc").exists() else []
    drawio_all = list((ROOT / "Doc").rglob("*.drawio")) if (ROOT / "Doc").exists() else []

    print("\n[3] 技术手册与设计档案:")
    print(f"  - Bootstrap_Base/MD 自举引擎专册 : {len(boot_mds)} 篇")
    print(f"  - Doc/MD/TextualMaterial 理论文献: {len(theory_mds)} 篇")
    print(f"  - Doc/MD/Lib_Introduce 逐函数API : {len(api_mds)} 篇")
    print(f"  - Doc/项目资料 专题设计与计划附件: {len(proj_mds)} 篇 Markdown")
    print(f"  - Doc/ Office 与流程图档案       : {len(docx_all)} 篇 .docx, {len(xlsx_all)} 份 .xlsx, {len(drawio_all)} 张 .drawio")

    krs_root = ROOT / "KRS"
    kb_manuals = list(krs_root.glob("*/意向性对象手册.md")) if krs_root.exists() else []
    obs_mds = list((krs_root / "Data/Obsidian").rglob("*.md")) if (krs_root / "Data/Obsidian").exists() else []
    lans = list((krs_root / "Data/KRS_Solution").glob("*.lan")) if (krs_root / "Data/KRS_Solution").exists() else []
    pis = list((krs_root / "Data/KRS_Solution").glob("*.pi")) if (krs_root / "Data/KRS_Solution").exists() else []
    fe_mds = [p for p in (ROOT / "前端网页").rglob("*.md") if not is_excluded(p)] if (ROOT / "前端网页").exists() else []

    print("\n[4] 知识库 (KRS) 与前端文档:")
    print(f"  - KRS/*/意向性对象手册.md        : {len(kb_manuals)} 份")
    print(f"  - KRS/Data/KRS_Solution 解决方案 : {len(lans)} 个 .lan / {len(pis)} 个 .pi")
    print(f"  - KRS/Data/Obsidian 概念图谱     : {len(obs_mds)} 篇")
    print(f"  - 前端网页权威 Markdown 文档     : {len(fe_mds)} 篇（已排除沙盒副本）")


def cmd_toc(args: argparse.Namespace) -> None:
    p = resolve_target(args.path)
    text, enc, nuls = read_text_safe(p)
    lines = text.splitlines()
    print(f"=== TOC: {rel_str(p)} ({len(lines)} lines, {enc}" + (f", {nuls} NULssanitized" if nuls else "") + ") ===")
    in_fence = False
    heading_re = re.compile(r"^(#{1,6})\s+(.*)$")
    shown = 0
    for idx, line in enumerate(lines, 1):
        stripped = line.lstrip()
        if stripped.startswith("```") or stripped.startswith("~~~"):
            in_fence = not in_fence
            continue
        if in_fence:
            continue
        m = heading_re.match(line)
        if m:
            lvl = len(m.group(1))
            if lvl <= args.max_level:
                indent = "  " * (lvl - 1)
                print(f"L{idx:<6d} {indent}{m.group(1)} {m.group(2).strip()}")
                shown += 1
    if shown == 0:
        print("  (未检测到 Markdown 标题)")


def cmd_slice(args: argparse.Namespace) -> None:
    p = resolve_target(args.path)
    text, enc, nuls = read_text_safe(p)
    lines = text.splitlines()
    total = len(lines)
    start = max(1, args.start)
    end = min(total, args.end)
    print(f"=== {rel_str(p)} [L{start}..L{end} of {total}] ({enc}" + (f", {nuls} NULs->\\0" if nuls else "") + ") ===")
    for ln in range(start, end + 1):
        print(f"{ln:6d}: {lines[ln - 1]}")


def iter_scope_files(scope: str) -> Iterable[pathlib.Path]:
    targets: List[pathlib.Path] = []
    if scope in ("all", "rules"):
        for f in [ROOT / "AGENTS.md", ROOT / "README.md", ROOT / "README_DEV.md", ROOT / ".devin/DEVKIT_README.md"]:
            if f.exists():
                targets.append(f)
        for d in [ROOT / ".devin/rules", ROOT / ".devin/agents"]:
            if d.exists():
                targets.extend(sorted(d.rglob("*.md")))
    if scope in ("all", "skills"):
        for d in [ROOT / ".agents/skills", ROOT / ".devin/skills"]:
            if d.exists():
                targets.extend(sorted(d.rglob("*.md")))
    if scope in ("all", "tasks"):
        d = ROOT / ".devin/tasks"
        if d.exists():
            targets.extend(sorted(d.rglob("*.md")))
    if scope in ("all", "manuals"):
        for d in [ROOT / "Bootstrap_Base/MD", ROOT / "Doc/MD/TextualMaterial", ROOT / "MCP", ROOT / "q_a_mcp"]:
            if d.exists():
                targets.extend(sorted(p for p in d.rglob("*.md") if not is_excluded(p)))
        for f in [ROOT / "Doc/MD/MainMarkDown.md", ROOT / "Doc/MD/Review_Report.md", ROOT / "Doc/MD/Solution_Language_Manual.md"]:
            if f.exists():
                targets.append(f)
    if scope in ("all", "project"):
        d = ROOT / "Doc/项目资料"
        if d.exists():
            targets.extend(sorted(d.rglob("*.md")))
    if scope in ("all", "api"):
        d = ROOT / "Doc/MD/Lib_Introduce"
        if d.exists():
            targets.extend(sorted(d.rglob("*.md")))
    if scope in ("all", "krs"):
        d = ROOT / "KRS"
        if d.exists():
            targets.extend(sorted(d.glob("*/意向性对象手册.md")))
            obs = d / "Data/Obsidian"
            if obs.exists():
                targets.extend(sorted(obs.rglob("*.md")))
            sol = d / "Data/KRS_Solution"
            if sol.exists():
                targets.extend(sorted(sol.glob("*.lan")))
                targets.extend(sorted(sol.glob("*.pi")))
    if scope in ("all", "frontend"):
        d = ROOT / "前端网页"
        if d.exists():
            targets.extend(sorted(p for p in d.rglob("*.md") if not is_excluded(p)))

    seen = set()
    for p in targets:
        rp = p.resolve()
        if rp not in seen and not is_excluded(p):
            seen.add(rp)
            yield p


def cmd_search(args: argparse.Namespace) -> None:
    flags = 0 if args.case_sensitive else re.IGNORECASE
    rx = re.compile(args.pattern, flags) if args.regex else re.compile(re.escape(args.pattern), flags)
    hits = 0
    files_hit = 0
    for f in iter_scope_files(args.scope):
        txt, _, _ = read_text_safe(f)
        file_matched = False
        for idx, line in enumerate(txt.splitlines(), 1):
            if rx.search(line):
                if not file_matched:
                    files_hit += 1
                    file_matched = True
                hits += 1
                snippet = line.strip()
                if len(snippet) > 160:
                    snippet = snippet[:157] + "..."
                print(f"{rel_str(f)}:{idx}: {snippet}")
                if hits >= args.max:
                    print(f"\n[截断] 已达到最大显示条数 {args.max}（命中文件 >= {files_hit}）。请收窄关键词或指定 --scope。")
                    return
    print(f"\n共命中 {hits} 处（分布在 {files_hit} 个权威文件中，scope={args.scope}）。")


def cmd_api(args: argparse.Namespace) -> None:
    q = args.query.lower()
    lib_root = ROOT / "Doc/MD/Lib_Introduce"
    print(f"=== API 检索: '{args.query}' ===")
    md_matches: List[pathlib.Path] = []
    content_matches: List[Tuple[pathlib.Path, int, str]] = []
    if lib_root.exists():
        all_api_mds = sorted(lib_root.rglob("*.md"))
        for p in all_api_mds:
            rel_low = rel_str(p).lower()
            if q in rel_low:
                md_matches.append(p)
        if len(md_matches) < 10:
            matched_set = set(md_matches)
            for p in all_api_mds:
                if p in matched_set:
                    continue
                txt, _, _ = read_text_safe(p)
                for idx, ln in enumerate(txt.splitlines(), 1):
                    if q in ln.lower():
                        content_matches.append((p, idx, ln.strip()[:120]))
                        break
    print(f"\n[1] Doc/MD/Lib_Introduce 路径/函数名匹配 ({len(md_matches)} 篇):")
    for m in md_matches[:40]:
        print(f"  - {rel_str(m)}")
    if len(md_matches) > 40:
        print(f"  ... 其余 {len(md_matches) - 40} 篇已省略")
    if content_matches:
        print(f"\n[1b] Doc/MD/Lib_Introduce 正文内容匹配 ({len(content_matches)} 篇):")
        for p, idx, snip in content_matches[:20]:
            print(f"  - {rel_str(p)}:{idx}: {snip}")
        if len(content_matches) > 20:
            print(f"  ... 其余 {len(content_matches) - 20} 篇已省略")

    print("\n[2] Txt/ESM_LibManage 与 Bootstrap_LibManage 符号表匹配:")
    sym_files = [
        ROOT / "Txt/ESM_LibManage/ESM_Name.txt",
        ROOT / "Txt/ESM_LibManage/ESM_Table.txt",
        ROOT / "Txt/ESM_LibManage/ESM_Manage.txt",
        ROOT / "Txt/Bootstrap_LibManage/Bootstrap_Manage.txt",
    ]
    sym_hits = 0
    for sf in sym_files:
        if not sf.exists():
            continue
        txt, _, _ = read_text_safe(sf)
        for idx, ln in enumerate(txt.splitlines(), 1):
            if q in ln.lower():
                print(f"  - {rel_str(sf)}:{idx}: {ln.strip()}")
                sym_hits += 1
                if sym_hits >= 30:
                    print("  ... (符号表匹配已达 30 条上限)")
                    return
    if sym_hits == 0:
        print("  (静态符号表中无直接命中)")


def cmd_krs(args: argparse.Namespace) -> None:
    q = args.query
    ql = q.lower()
    krs_root = ROOT / "KRS"
    if not krs_root.exists():
        sys.exit("[ERROR] 未找到 KRS 目录")

    # 1. 匹配知识库目录
    kb_dirs = [d for d in sorted(krs_root.iterdir()) if d.is_dir() and ql in d.name.lower()]
    if kb_dirs:
        print(f"=== 匹配知识库目录 ({len(kb_dirs)}) ===")
        for d in kb_dirs:
            manual = d / "意向性对象手册.md"
            merged = d / "merged.txt"
            ver = d / "_version.txt"
            ver_str = read_text_safe(ver)[0].strip() if ver.exists() else "N/A"
            tlv_info = "无 merged.txt"
            if merged.exists():
                raw = merged.read_bytes()
                tlv_info = f"merged.txt={len(raw)} B (~{count_tlv_records(raw)} TLV records)"
            man_info = "无手册"
            if manual.exists():
                mtxt, _, _ = read_text_safe(manual)
                man_info = f"意向性对象手册.md ({len(mtxt.splitlines())} 行)"
            print(f"  * {rel_str(d)} | version={ver_str} | {man_info} | {tlv_info}")
            if manual.exists() and len(kb_dirs) == 1:
                mtxt, _, _ = read_text_safe(manual)
                print("\n  --- 手册前 35 行预览 ---")
                for ln in mtxt.splitlines()[:35]:
                    print("   ", ln)

    # 2. 匹配解决方案 (.lan / .pi)
    sol_dir = krs_root / "Data/KRS_Solution"
    if sol_dir.exists():
        lans = sorted(p for p in sol_dir.glob("*.lan") if ql in p.stem.lower())
        if lans:
            print(f"\n=== 匹配解决方案 ({len(lans)}) ===")
            for lan in lans[:20]:
                pi = lan.with_suffix(".pi")
                print(f"  * {rel_str(lan)} (+ {'.pi 存在' if pi.exists() else '缺 .pi!'})")
                if len(lans) == 1 or lan.stem.lower() == ql:
                    ltxt, _, _ = read_text_safe(lan)
                    print("    --- .lan ---")
                    for ln in ltxt.splitlines()[:40]:
                        print("     ", ln)
                    if pi.exists():
                        ptxt, _, _ = read_text_safe(pi)
                        print("    --- .pi ---")
                        for ln in ptxt.splitlines()[:40]:
                            print("     ", ln)
            if len(lans) > 20:
                print(f"  ... 其余 {len(lans) - 20} 个方案已省略")

    if not kb_dirs and (not sol_dir.exists() or not any(ql in p.stem.lower() for p in sol_dir.glob("*.lan"))):
        print(f"未在 KRS 目录名或 KRS_Solution 方案名中找到 '{q}'。可尝试 `search \"{q}\" --scope krs` 全文检索。")


def cmd_docx(args: argparse.Namespace) -> None:
    p = resolve_target(args.path)
    with zipfile.ZipFile(p) as z:
        if "word/document.xml" not in z.namelist():
            sys.exit(f"[ERROR] 不是标准 .docx 文件: {rel_str(p)}")
        root = ET.fromstring(z.read("word/document.xml"))

    ns_w = "{http://schemas.openxmlformats.org/wordprocessingml/2006/main}"
    blocks: List[str] = []
    body = root.find(f"{ns_w}body")
    elems = list(body) if body is not None else list(root)
    for el in elems:
        if el.tag == f"{ns_w}p":
            txt = "".join(t.text or "" for t in el.iter(f"{ns_w}t")).strip()
            if txt:
                blocks.append(txt)
        elif el.tag == f"{ns_w}tbl":
            for row in el.findall(f".//{ns_w}tr"):
                cells = []
                for tc in row.findall(f"./{ns_w}tc"):
                    ctxt = " ".join(
                        "".join(t.text or "" for t in par.iter(f"{ns_w}t")).strip()
                        for par in tc.findall(f".//{ns_w}p")
                    ).strip()
                    cells.append(ctxt)
                if any(cells):
                    blocks.append("[TABLE] " + " | ".join(cells))

    print(f"=== DOCX: {rel_str(p)} (共提取 {len(blocks)} 段/表行) ===")
    if args.grep:
        kw = args.grep.lower()
        matched = [(i, b) for i, b in enumerate(blocks, 1) if kw in b.lower()]
        print(f"筛选 '{args.grep}': 命中 {len(matched)} 处")
        for i, b in matched[: args.head]:
            print(f"[{i:4d}] {b}")
    else:
        for i, b in enumerate(blocks[: args.head], 1):
            print(f"[{i:4d}] {b}")
        if len(blocks) > args.head:
            print(f"\n... 其余 {len(blocks) - args.head} 段已省略（可用 --head {len(blocks)} 或 --grep <关键词>）")


def _col_index(cell_ref: str) -> int:
    letters = "".join(ch for ch in cell_ref if ch.isalpha()).upper()
    idx = 0
    for ch in letters:
        idx = idx * 26 + (ord(ch) - ord("A") + 1)
    return max(0, idx - 1)


def cmd_xlsx(args: argparse.Namespace) -> None:
    p = resolve_target(args.path)
    with zipfile.ZipFile(p) as z:
        shared: List[str] = []
        if "xl/sharedStrings.xml" in z.namelist():
            sst = ET.fromstring(z.read("xl/sharedStrings.xml"))
            for si in sst:
                shared.append("".join(t.text or "" for t in si.iter() if t.tag.endswith("}t")))

        wb = ET.fromstring(z.read("xl/workbook.xml"))
        rels_map = {}
        if "xl/_rels/workbook.xml.rels" in z.namelist():
            rels = ET.fromstring(z.read("xl/_rels/workbook.xml.rels"))
            for r in rels:
                rid = r.attrib.get("Id", "")
                tgt = r.attrib.get("Target", "").lstrip("/")
                if not tgt.startswith("xl/"):
                    tgt = "xl/" + tgt
                rels_map[rid] = tgt

        sheets: List[Tuple[str, str]] = []
        for idx, sh in enumerate([e for e in wb.iter() if e.tag.endswith("}sheet")], 1):
            name = sh.attrib.get("name", f"Sheet{idx}")
            rid = next((v for k, v in sh.attrib.items() if k.endswith("}id")), "")
            xml_path = rels_map.get(rid, f"xl/worksheets/sheet{idx}.xml")
            sheets.append((name, xml_path))

        print(f"=== XLSX: {rel_str(p)} | Sheets: {[s[0] for s in sheets]} ===")
        for name, xml_path in sheets:
            if args.sheet and args.sheet.lower() != name.lower():
                continue
            if xml_path not in z.namelist():
                continue
            st = ET.fromstring(z.read(xml_path))
            rows_out: List[Tuple[str, str]] = []
            for r in [e for e in st.iter() if e.tag.endswith("}row")]:
                rnum = r.attrib.get("r", "?")
                vals: List[str] = []
                for c in r:
                    ref = c.attrib.get("r", "")
                    cidx = _col_index(ref) if ref else len(vals)
                    while len(vals) <= cidx:
                        vals.append("")
                    ctype = c.attrib.get("t", "")
                    if ctype == "inlineStr":
                        val = "".join(t.text or "" for t in c.iter() if t.tag.endswith("}t"))
                    else:
                        v_el = next((x for x in c if x.tag.endswith("}v")), None)
                        val = v_el.text if (v_el is not None and v_el.text is not None) else ""
                        if ctype == "s" and val.isdigit() and int(val) < len(shared):
                            val = shared[int(val)]
                    vals[cidx] = val.strip()
                while vals and not vals[-1]:
                    vals.pop()
                if any(vals):
                    line = " | ".join(vals)
                    if not args.grep or args.grep.lower() in line.lower():
                        rows_out.append((rnum, line))

            print(f"\n--- Sheet [{name}] (有效命中行: {len(rows_out)}) ---")
            for rnum, line in rows_out[: args.limit]:
                print(f"R{rnum:<4s}: {line}")
            if len(rows_out) > args.limit:
                print(f"... 其余 {len(rows_out) - args.limit} 行已省略（可用 --limit {len(rows_out)} 或 --grep <关键词>）")


def _strip_html(raw: str) -> str:
    txt = html.unescape(raw)
    txt = re.sub(r"<br\s*/?>", " / ", txt, flags=re.IGNORECASE)
    txt = re.sub(r"<[^>]+>", "", txt)
    return " ".join(txt.split())


def cmd_drawio(args: argparse.Namespace) -> None:
    p = resolve_target(args.path)
    text, enc, _ = read_text_safe(p)
    root = ET.fromstring(text)
    print(f"=== DRAWIO/SVG: {rel_str(p)} ({enc}) ===")
    diagrams = [el for el in root.iter() if el.tag.endswith("diagram")]
    if diagrams:
        for d_idx, diag in enumerate(diagrams, 1):
            dname = diag.attrib.get("name", f"Page-{d_idx}")
            labels: List[str] = []
            for cell in diag.iter():
                val = cell.attrib.get("value") or cell.attrib.get("label")
                if val:
                    clean = _strip_html(val)
                    if clean:
                        labels.append(clean)
            print(f"\n--- Page [{dname}] ({len(labels)} 个文本节点) ---")
            for i, lb in enumerate(labels, 1):
                print(f"  [{i:3d}] {lb}")
    else:
        texts = []
        for el in root.iter():
            val = el.attrib.get("value") or el.attrib.get("label") or (el.text.strip() if el.text else "")
            if val:
                clean = _strip_html(val)
                if clean:
                    texts.append(clean)
        print(f"提取到 {len(texts)} 条文本标签:")
        for i, lb in enumerate(texts[:150], 1):
            print(f"  [{i:3d}] {lb}")


def build_parser() -> argparse.ArgumentParser:
    ap = argparse.ArgumentParser(description="Q_A 项目全格式资料直读与检索工具")
    sub = ap.add_subparsers(dest="cmd", required=True)

    sub.add_parser("overview", help="盘点全仓核心资料体量与可读性状态").set_defaults(func=cmd_overview)

    p_toc = sub.add_parser("toc", help="提取 Markdown 章节大纲与精确行号")
    p_toc.add_argument("path", help="相对仓库根或绝对文件路径")
    p_toc.add_argument("--max-level", type=int, default=3, help="最大标题层级（默认 3）")
    p_toc.set_defaults(func=cmd_toc)

    p_slice = sub.add_parser("slice", help="按起止行号安全读取文本片段")
    p_slice.add_argument("path", help="文件路径")
    p_slice.add_argument("start", type=int, help="起始行号（从 1 开始）")
    p_slice.add_argument("end", type=int, help="结束行号（含）")
    p_slice.set_defaults(func=cmd_slice)

    p_search = sub.add_parser("search", help="在权威资料范围内全文检索（自动跳过沙盒镜像副本）")
    p_search.add_argument("pattern", help="检索词或正则表达式")
    p_search.add_argument(
        "--scope",
        default="all",
        choices=["all", "rules", "skills", "tasks", "manuals", "project", "api", "krs", "frontend"],
        help="限定资料域（默认 all）",
    )
    p_search.add_argument("--regex", action="store_true", help="按正则表达式匹配")
    p_search.add_argument("--case-sensitive", action="store_true", help="区分大小写")
    p_search.add_argument("--max", type=int, default=50, help="最多输出命中条数（默认 50）")
    p_search.set_defaults(func=cmd_search)

    p_api = sub.add_parser("api", help="定位内核 815 篇逐函数 API 文档与 ESM 静态符号表")
    p_api.add_argument("query", help="函数名、关键字或工程目录名")
    p_api.set_defaults(func=cmd_api)

    p_krs = sub.add_parser("krs", help="查询知识库手册/TLV 摘要或 .lan/.pi 解决方案")
    p_krs.add_argument("query", help="知识库名（如 Bootstrap_KRS）或方案名（如 CalculatorStart）")
    p_krs.set_defaults(func=cmd_krs)

    p_docx = sub.add_parser("docx", help="直接读取 Word (.docx) 段落与表格")
    p_docx.add_argument("path", help=".docx 文件路径")
    p_docx.add_argument("--grep", default="", help="只显示含该关键词的段落/表行")
    p_docx.add_argument("--head", type=int, default=80, help="最多输出段数（默认 80）")
    p_docx.set_defaults(func=cmd_docx)

    p_xlsx = sub.add_parser("xlsx", help="直接读取 Excel (.xlsx) 工作表与行")
    p_xlsx.add_argument("path", help=".xlsx 文件路径")
    p_xlsx.add_argument("--sheet", default="", help="只读取指定工作表名")
    p_xlsx.add_argument("--grep", default="", help="只显示含该关键词的行")
    p_xlsx.add_argument("--limit", type=int, default=60, help="每表最多显示行数（默认 60）")
    p_xlsx.set_defaults(func=cmd_xlsx)

    p_draw = sub.add_parser("drawio", help="直接提取 .drawio / .svg 图纸节点文字")
    p_draw.add_argument("path", help=".drawio 或 .svg 文件路径")
    p_draw.set_defaults(func=cmd_drawio)

    return ap


def main() -> None:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    parser = build_parser()
    args = parser.parse_args()
    args.func(args)


if __name__ == "__main__":
    main()
