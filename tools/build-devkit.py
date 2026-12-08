#!/usr/bin/env python3
"""构建 Q_A 开发知识包（Q_A_DevKit_<ver>）。

来源全部取自仓库当前工作区，产物写入 dist/Q_A_DevKit_<ver>/ 并打 zip。

安全约定（强制）：
  * `.devin/*.local.json` 属本机配置，一律**不打包**；
  * `config/mcp_config.json` 里的绝对路径替换为占位符 `<Q_A_ROOT>`；
  * exe/dll/pdb 等二进制不入包（保持既有瘦身口径）。
"""
import os
import re
import shutil
import sys
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VER = sys.argv[1] if len(sys.argv) > 1 else "0.0.1"
OUT = os.path.join(ROOT, "dist", "Q_A_DevKit_" + VER)

SKIP_EXT = {".exe", ".dll", ".pdb", ".ilk", ".obj", ".lib", ".exp", ".zip",
            ".png", ".jpg", ".jpeg", ".gif", ".ico", ".svgz",
            # MSVC 构建中间物（MCP 目录里约 70MB，全部是这两类）
            ".iobj", ".ipdb", ".idb", ".tlog", ".recipe", ".lastbuildstate",
            ".log", ".bin", ".res", ".sbr", ".bsc",
            # 手册目录里的大体积二进制/存档
            ".pdf", ".docx", ".rar", ".7z", ".tmp"}
SKIP_NAME = {"merged.txt.bak", "FileListAbsolute.txt"}
# MSVC 的中间产物目录：扩展名黑名单拦不住 `*.obj.dt.d.json` 这类（后缀正好是 .json），
# 只能按目录整段剪掉。x64/x86 是 MSBuild 的平台输出根，仓库源码里没有同名目录。
SKIP_DIR = {".git", "__pycache__", ".vs", "x64", "x86"}

# 文本类文件需要把仓库绝对路径脱敏成 <Q_A_ROOT>，否则包里会泄漏本机路径
TEXT_EXT = {".md", ".json", ".yaml", ".yml", ".lan", ".pi", ".py", ".txt",
            ".cpp", ".h", ".hpp", ".cs", ".js", ".css", ".html", ".vcxproj",
            ".filters", ".sln", ".props", ".bat", ".sh", ".ps1", ".cmake"}
PLACEHOLDER = "<Q_A_ROOT>"
HOME_PLACEHOLDER = "<USER_HOME>"
ABS_ROOT = ROOT.replace("/", "\\")


def _root_pattern():
    """仓库绝对路径的全部写法：盘符反斜杠、盘符正斜杠、Git Bash 的 /d/...。

    盘符不写死：同一个仓库在不同机器/不同脚本里出现过 `D:`、`f:` 等写法，
    只按本机盘符匹配必然漏，所以盘符部分用 `[A-Za-z]:`（以及 `/x/`）通配。
    """
    _, tail = os.path.splitdrive(ROOT)
    segs = [s for s in re.split(r"[\\/]+", tail) if s]
    # 段不能是省略号本身，否则截断写法里的 `...` 会被当成子路径吞进来
    seg = r"(?!\.\.\.)[^\\/\s`\"'<>|]+"
    # 子路径单独成组：替换时只换根前缀，`<Q_A_ROOT>/x64/Release` 的后半段必须留下。
    # 把整条路径一起换成占位符会让示例命令失效（`cd <Q_A_ROOT>` 丢掉目录）。
    rest = r"(?P<rest>(?:[\\/]" + seg + r")*)"

    def drive(pre):
        return r"(?:[A-Za-z]:[\\/]" + pre + r"|/[A-Za-z]/" + pre + r")"

    # 完整根优先（长匹配在前，正则分支按顺序尝试）；
    # 文档里也常把路径截断写成 `D:\AGI\Q_A\AI0001\...`，
    # 要求匹配完整根就会漏掉这类残留，所以再按段长递减补上"后面紧跟省略号"的分支。
    alts = [drive(r"[\\/]".join(re.escape(s) for s in segs))]
    for k in range(len(segs) - 1, 1, -1):
        pre = r"[\\/]".join(re.escape(s) for s in segs[:k])
        # 截断写法里的 `\...` 直接吃掉：留着会替换成 `<Q_A_ROOT>\...`
        alts.append(drive(pre) + r"(?:[\\/]\.\.\.)")
    # 终止符约束：根后面不能紧跟名字字符，否则 `...\Q_A_logs` 会被当成仓库根
    return re.compile(r"(?:" + "|".join(alts) + r")(?!\w)" + rest, re.IGNORECASE)


ROOT_RE = _root_pattern()


def _home_pattern():
    """用户目录写法：`C:/Users/<name>/...`、`C:\\Users\\<name>\\...`、`/c/Users/<name>/...`。

    文档里的示例命令常带本机用户名（如 `cd C:/Users/xxx/AppData/.../logs`），
    对读包的人没意义，且暴露工作站信息，一并泛化成 <USER_HOME>。
    短名形式（`ANYUAN~1`）也属于同一用户目录，故用户名段用通用字符类。
    """
    seg = r"[^\\/\s`\"'<>|]+"
    rest = r"(?P<rest>(?:[\\/]" + seg + r")*)"
    prefix = r"(?:[A-Za-z]:[\\/]Users[\\/]" + seg + r"|/[A-Za-z]/Users/" + seg + r")"
    return re.compile(prefix + rest, re.IGNORECASE)


HOME_RE = _home_pattern()


def _sub_text(txt):
    # 替换用函数：re.sub 的替换串会再解析一层反斜杠（曾产生非法 JSON 的 \x64）
    # 只换根前缀，rest 组（`/x64/Release`、`/logs` 等子路径）原样保留。
    txt = ROOT_RE.sub(lambda m: PLACEHOLDER + m.group("rest"), txt)
    return HOME_RE.sub(lambda m: HOME_PLACEHOLDER + m.group("rest"), txt)


def sanitize_tlv(raw):
    """KRS 存储是 GBK + TLV：`ff <tag> <len:4 LE> <payload> 00`，len 含结尾 00。

    整文件按文本重写会破坏长度前缀（存储读出来会截断），所以必须逐记录
    替换负载并重算 len。没有任何记录命中时返回 None，交给文本分支处理。
    """
    out = bytearray()
    i, changed = 0, False
    while i < len(raw):
        if raw[i] == 0xFF and i + 6 <= len(raw):
            ln = int.from_bytes(raw[i + 2:i + 6], "little")
            start, end = i + 6, i + 6 + ln
            if 0 < ln and end <= len(raw) and raw[end - 1] == 0:
                payload = raw[start:end - 1]
                newp = payload
                for enc in ("gbk", "utf-8"):
                    try:
                        s = payload.decode(enc)
                    except UnicodeDecodeError:
                        continue
                    if _sub_text(s) != s:
                        newp = _sub_text(s).encode(enc)
                        changed = True
                    break
                nb = newp + b"\x00"
                out += bytes((0xFF, raw[i + 1])) + len(nb).to_bytes(4, "little") + nb
                i = end
                continue
        out.append(raw[i])
        i += 1
    return bytes(out) if changed else None


def sanitize_paths(path):
    """把文件里的仓库绝对路径替换为 <Q_A_ROOT>。

    顺序不能反：KRS 的 .txt 是「整体也能按 GBK 解码」的二进制，
    先走文本分支会把长度前缀改坏，所以先做 TLV 结构替换。
    """
    try:
        raw = open(path, "rb").read()
    except OSError:
        return
    new = sanitize_tlv(raw)
    if new is None:
        for enc in ("utf-8", "gbk"):
            try:
                txt = raw.decode(enc)
            except UnicodeDecodeError:
                continue
            s = _sub_text(txt)
            new = s.encode(enc) if s != txt else None
            break
    if new is not None and new != raw:
        open(path, "wb").write(new)


def copy_tree(src, dst, skip_ext=None):
    if not os.path.isdir(src):
        print("  [skip] 缺目录", src)
        return 0
    n = 0
    for base, dirs, files in os.walk(src):
        dirs[:] = [d for d in dirs if d not in SKIP_DIR]
        rel = os.path.relpath(base, src)
        tgt = dst if rel == "." else os.path.join(dst, rel)
        os.makedirs(tgt, exist_ok=True)
        for f in files:
            if f in SKIP_NAME:
                continue
            ext = os.path.splitext(f)[1].lower()
            if skip_ext and ext in skip_ext:
                continue
            p = os.path.join(tgt, f)
            shutil.copy2(os.path.join(base, f), p)
            if ext in TEXT_EXT:
                sanitize_paths(p)
            n += 1
    return n


def copy_file(src, dst):
    if not os.path.isfile(src):
        print("  [skip] 缺文件", src)
        return 0
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    shutil.copy2(src, dst)
    if os.path.splitext(dst)[1].lower() in TEXT_EXT:
        sanitize_paths(dst)
    return 1


def main():
    if os.path.isdir(OUT):
        shutil.rmtree(OUT)
    os.makedirs(OUT)
    total = 0

    print("[1/7] skills/  <- .devin/skills")
    total += copy_tree(os.path.join(ROOT, ".devin", "skills"),
                       os.path.join(OUT, "skills"))

    print("[2/7] agents/  <- .devin/agents + AGENTS.md")
    total += copy_tree(os.path.join(ROOT, ".devin", "agents"),
                       os.path.join(OUT, "agents"))
    total += copy_file(os.path.join(ROOT, "AGENTS.md"),
                       os.path.join(OUT, "agents", "AGENTS.md"))

    print("[3/7] rules/   <- .devin/rules")
    total += copy_tree(os.path.join(ROOT, ".devin", "rules"),
                       os.path.join(OUT, "rules"))

    print("[4/7] tasks/   <- .devin/tasks")
    total += copy_tree(os.path.join(ROOT, ".devin", "tasks"),
                       os.path.join(OUT, "tasks"))

    print("[5/7] config/  <- .devin/mcp_config.json（脱敏）")
    os.makedirs(os.path.join(OUT, "config"), exist_ok=True)
    src = os.path.join(ROOT, ".devin", "mcp_config.json")
    if os.path.isfile(src):
        txt = open(src, encoding="utf-8").read()
        txt = re.sub(r'[A-Za-z]:\\\\[^"]*?Q_A_MCP\.exe',
                     lambda m: r'<Q_A_ROOT>\\x64\\MCPRun\\Q_A_MCP.exe', txt)
        open(os.path.join(OUT, "config", "mcp_config.json"), "w",
             encoding="utf-8", newline="\n").write(txt)
        total += 1

    print("[6/7] mcp/     <- MCP + q_a_mcp")
    total += copy_tree(os.path.join(ROOT, "MCP"),
                       os.path.join(OUT, "mcp", "Q_A_MCP_src"), SKIP_EXT)
    total += copy_tree(os.path.join(ROOT, "q_a_mcp"),
                       os.path.join(OUT, "mcp", "q_a_mcp"), SKIP_EXT)

    print("[7/7] manuals/")
    total += copy_tree(os.path.join(ROOT, "Bootstrap_Base", "MD"),
                       os.path.join(OUT, "manuals", "Bootstrap_MD"), SKIP_EXT)
    total += copy_tree(os.path.join(ROOT, "Doc", "MD"),
                       os.path.join(OUT, "manuals", "Doc_MD"), SKIP_EXT)
    total += copy_tree(os.path.join(ROOT, "前端网页", "app", "docs"),
                       os.path.join(OUT, "manuals", "frontend_docs"), SKIP_EXT)
    total += copy_file(os.path.join(ROOT, "前端网页", "项目手册.md"),
                       os.path.join(OUT, "manuals", "项目手册.md"))
    total += copy_file(os.path.join(ROOT, "README.md"),
                       os.path.join(OUT, "manuals", "README.md"))

    total += copy_file(os.path.join(ROOT, ".devin", "DEVKIT_README.md"),
                       os.path.join(OUT, "README.md"))

    zp = OUT + ".zip"
    if os.path.isfile(zp):
        os.remove(zp)
    with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for base, dirs, files in os.walk(OUT):
            for f in files:
                p = os.path.join(base, f)
                z.write(p, os.path.join("Q_A_DevKit_" + VER,
                                        os.path.relpath(p, OUT)))
    print("\n文件 %d 个" % total)
    print("目录", OUT)
    print("压缩", zp, "%.1f MB" % (os.path.getsize(zp) / 1048576.0))


if __name__ == "__main__":
    main()