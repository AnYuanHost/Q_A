# -*- coding: utf-8 -*-
"""Q_A Knowledge Base Packager, Authoritative v2.0 Q_A_KRS Sync & Release Publisher.

Implements the Q_A Knowledge Base Package & Dual-End Sync Standard (v2.0):
  1. Complete Self-Contained Source & Docs in `Q_A_KRS` Git (`main`):
     - `sdk/`  : Kernel plugin public headers (`include/<Module>/h.cpp/*.h`) & vendored third-party sources (`imgui`)
     - `tools/`: Standalone lossless intentionality compiler (`krs_source_compiler.py`) & publisher
     - `src/<KBId>/`:
         * `kb_source.json`
         * `意向性对象手册.md`
         * `objects/objects.json` (100% lossless human-readable intentionality network source -> `merged.txt`)
         * `docs/` (`docs/maps/*.md`, `docs/design/*.md`, `docs/examples/*`)
         * `solutions/` (all owned `.lan`/`.pi` including `branch_filters.txt` solutions & `cases/`)
         * `spec/` (all declarative specs & generators without truncation)
         * `h.cpp/` (C++ Element/Set/Map DLL sources + `.vcxproj` + standalone `CMakeLists.txt`)
  2. Per-KB Latest Release Package (`kb-<KBId>-v<semver>-r<rev>`):
     - Each dynamically loadable KB (120 KBs; `Math_KRS` is now a core `Q_A` seed KB) has its own
       dedicated latest-version Release carrying `<KBId>-v<semver>-r<rev>.krs.zip` (with `krs/docs/`
       and `bin/x64/Debug/<Plugin>.dll` including `MapOverview_Base.dll` & `SolutionOverview_Base.dll`).
     - Superseded older Releases/tags and KBs promoted to core seeds (`Math_KRS`) are automatically pruned.
  3. Main `Q_A` Repository Service Release (`publish-service`).
"""
import argparse
import concurrent.futures
import glob
import hashlib
import io
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import threading
import time
import urllib.error
import urllib.parse
import urllib.request
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import krs_source_compiler as ksc

DEFAULT_REPO_URL = "https://github.com/AnYuanHost/Q_A_KRS.git"
DEFAULT_MAIN_REPO_URL = "https://github.com/AnYuanHost/Q_A.git"
DET_ZIP_DT = (2026, 1, 1, 0, 0, 0)

# 11 dynamically loadable KBs with C++ Element/Set/Map implementations (Math_KRS is now a core Q_A seed KB)
EXPLICIT_KB_HCPP_PROJECTS = {
    "ImGuiCore_KRS": "ImGuiCore_Base",
    "ImGuiWidget_KRS": "ImGuiWidget_Base",
    "ImGuiTheme_KRS": "ImGuiTheme_Base",
    "ZeroPollingRun_KRS": "ZeroPollingRun_Base",
    "ZeroPolling_KRS": "ZeroPolling_Base",
    "SubAgent_KRS": "SubAgent_Base",
    "Monitor_KRS": "Monitor_Base",
    "UiFrame_KRS": "UiFrame_Base",
    "UiRender_KRS": "UiRender_Base",
    "MapOverview_KRS": "MapOverview_Base",
    "SolutionOverview_KRS": "SolutionOverview_Base",
}

SDK_KERNEL_MODULES = [
    "Bootstrap_Base",
    "DL_KRS",
    "DebugTool",
    "ESM_Manage",
    "E_S_M",
    "Expression_Win",
    "Fast_CMD",
    "I_O",
    "Intentionality",
    "KRSGen_Shared",
    "KRS_Base",
    "KRS_Lib",
    "Language",
    "Language_IO",
    "MapSearcher",
    "Math",
    "Monitor_Shared",
    "Polling_Base",
    "Question_Answer",
    "Solution",
    "Thread_Base",
]

KB_MAP_PROJECT_DOCS = {
    "ImGuiCore_KRS": [os.path.join("Doc", "MD", "Lib_Introduce", "ImGuiCore_Base-Project")],
    "ImGuiCore_MapOverview_KRS": [os.path.join("Doc", "MD", "Lib_Introduce", "ImGuiCore_Base-Project")],
    "ImGuiWidget_KRS": [os.path.join("Doc", "MD", "Lib_Introduce", "ImGuiWidget_Base-Project")],
    "ImGuiWidget_MapOverview_KRS": [os.path.join("Doc", "MD", "Lib_Introduce", "ImGuiWidget_Base-Project")],
    "ImGuiTheme_KRS": [os.path.join("Doc", "MD", "Lib_Introduce", "ImGuiTheme_Base-Project")],
    "ImGuiTheme_MapOverview_KRS": [os.path.join("Doc", "MD", "Lib_Introduce", "ImGuiTheme_Base-Project")],
    "ZeroPollingRun_KRS": [os.path.join("Doc", "MD", "Lib_Introduce", "ZeroPollingRun_Base-Project")],
    "ZeroPollingRun_MapOverview_KRS": [os.path.join("Doc", "MD", "Lib_Introduce", "ZeroPollingRun_Base-Project")],
    "SubAgent_KRS": [os.path.join("Doc", "MD", "Lib_Introduce", "SubAgent_Base-Project")],
    "SubAgent_MapOverview_KRS": [os.path.join("Doc", "MD", "Lib_Introduce", "SubAgent_Base-Project")],
    "Monitor_KRS": [os.path.join("Doc", "MD", "Lib_Introduce", "Monitor_Base-Project")],
    "Monitor_MapOverview_KRS": [os.path.join("Doc", "MD", "Lib_Introduce", "Monitor_Base-Project")],
    "UiFrame_KRS": [os.path.join("Doc", "MD", "Lib_Introduce", "UiFrame_Base-Project")],
    "UiRender_KRS": [os.path.join("Doc", "MD", "Lib_Introduce", "UiRender_Base-Project")],
    "UiFrame_MapOverview_KRS": [os.path.join("Doc", "MD", "Lib_Introduce", "UiFrame_Base-Project")],
    "UiRender_MapOverview_KRS": [os.path.join("Doc", "MD", "Lib_Introduce", "UiRender_Base-Project")],
    "MapOverview_KRS": [
        os.path.join("Doc", "MD", "Lib_Introduce", "Service_Base-Project", "MapOverview_Base")
    ],
    "SolutionOverview_KRS": [
        os.path.join("Doc", "MD", "Lib_Introduce", "Service_Base-Project", "SolutionOverview_Base")
    ],
}

KB_DESIGN_DOCS = {
    "Epi_Schema_KRS": [
        os.path.join("Doc", "项目资料", "认识论知识库群-建设计划.md"),
        os.path.join("Doc", "项目资料", "意向性认识论知识库群-扩展设计方案.md"),
    ],
    "Epi_IntentionalSchema_KRS": [
        os.path.join("Doc", "项目资料", "意向性认识论知识库群-扩展设计方案.md"),
    ],
    "Logic_Propositional_KRS": [
        os.path.join("Doc", "项目资料", "演绎推理知识库群-设计方案.md"),
    ],
    "Paradigm_Core_KRS": [
        os.path.join("Doc", "项目资料", "管理范式知识库群-设计方案.md"),
    ],
    "ImGuiCore_KRS": [
        os.path.join("Doc", "项目资料", "imgui知识库设计方案.md"),
    ],
    "ZeroPolling_KRS": [
        os.path.join("Doc", "项目资料", "零轮询机知识库群-设计方案.md"),
        os.path.join("Doc", "项目资料", "零轮询机知识库群-交付报告.md"),
    ],
    "ZeroPollingRun_KRS": [
        os.path.join("Doc", "项目资料", "零轮询机知识库群-设计方案.md"),
        os.path.join("Doc", "项目资料", "零轮询机知识库群-交付报告.md"),
    ],
    "SubAgent_KRS": [
        os.path.join("Doc", "项目资料", "零轮询机知识库群-设计增补案一-子智能体独立性.md"),
    ],
    "Monitor_KRS": [
        os.path.join("Doc", "项目资料", "Daemon监控智能体-设计方案.md"),
    ],
    "UiFrame_KRS": [
        os.path.join("Doc", "项目资料", "界面知识库群-设计方案.md"),
    ],
    "UiRender_KRS": [
        os.path.join("Doc", "项目资料", "界面知识库群-设计方案.md"),
    ],
    "MapOverview_KRS": [
        os.path.join("Doc", "项目资料", "映射概述知识库群-设计方案.md"),
    ],
    "SolutionOverview_KRS": [
        os.path.join("Doc", "项目资料", "解决方案概述体系-设计方案.md"),
    ],
}

SKIP_RUNTIME_KRS_DIRS = (".git", "h.cpp", "objects", "spec")


def log(msg):
    try:
        print(msg, flush=True)
    except OSError:
        pass


def write_utf8_nobom(path, text):
    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    with open(path, "wb") as f:
        f.write(text.encode("utf-8"))


def sha256_bytes(data):
    return hashlib.sha256(data).hexdigest()


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        while True:
            chunk = f.read(65536)
            if not chunk:
                break
            h.update(chunk)
    return h.hexdigest()


def compute_dir_manifest_sha256(dir_path):
    """Bit-identical to C++ KBLifecycleComputeDirManifestSha256."""
    if not os.path.isdir(dir_path):
        return ""
    has_merged = os.path.isfile(os.path.join(dir_path, "merged.txt"))
    rels = []
    abs_top = os.path.abspath(dir_path)
    for root, dirs, files in os.walk(dir_path):
        dirs[:] = [d for d in dirs if d not in (".git", "h.cpp")]
        is_top = os.path.abspath(root) == abs_top
        for fn in files:
            if has_merged and is_top and fn.endswith(".txt") and fn[:-4].isdigit():
                continue
            full = os.path.join(root, fn)
            rel = os.path.relpath(full, dir_path).replace("\\", "/")
            rels.append((rel, full))
    rels.sort(key=lambda x: x[0])
    if not rels:
        return ""
    h = hashlib.sha256()
    for rel, full in rels:
        h.update(f"{rel}:{sha256_file(full)}\n".encode("utf-8"))
    return h.hexdigest()


def per_kb_release_tag(kb_id, semver, rev):
    return f"kb-{kb_id}-v{semver}-r{int(rev)}"


def is_release_tag_for_kb(tag_name, kb_id):
    return tag_name == f"kb-{kb_id}" or tag_name.startswith(f"kb-{kb_id}-v")


# -----------------------------------------------------------------------------
# Bijective-256 TLV merged.txt parser
# -----------------------------------------------------------------------------
def parse_tlv_elems(buf):
    off, n, out = 0, len(buf), []
    while off + 4 <= n:
        sz = struct.unpack_from("<I", buf, off)[0]
        off += 4
        if off + sz > n:
            break
        out.append(buf[off : off + sz])
        off += sz
    return out


def si_decode(b):
    r, base = 0, 1
    for i, x in enumerate(b):
        r += (x << ((len(b) - 1 - i) * 8)) + base - 1
        base <<= 8
    return r


def extract_archived_solution_roots(merged_path):
    if not os.path.isfile(merged_path):
        return []
    es = parse_tlv_elems(open(merged_path, "rb").read())
    roots = set()
    i = 0
    while i + 1 < len(es):
        si_e, cnt_e = es[i], es[i + 1]
        if len(cnt_e) != 4 or not (1 <= len(si_e) <= 4):
            i += 1
            continue
        pair_n = struct.unpack_from("<I", cnt_e, 0)[0]
        if pair_n == 0 or pair_n > 100000 or i + 2 + pair_n * 2 > len(es):
            i += 1
            continue
        has_sim = False
        show_name = None
        for k in range(0, pair_n * 2, 2):
            q, m = es[i + 2 + k], es[i + 3 + k]
            if 1 <= len(q) <= 4:
                qsi = si_decode(q)
                low = qsi & 0xFFFF
                if low == 0x27:
                    has_sim = True
                elif low == 4:
                    raw = m.rstrip(b"\x00")
                    if raw:
                        try:
                            show_name = raw.decode("utf-8")
                        except UnicodeDecodeError:
                            show_name = raw.decode("gbk", errors="replace")
        if has_sim and show_name and re.fullmatch(r"[\w\u4e00-\u9fa5.\-]{2,96}", show_name):
            roots.add(show_name)
        i += 2 + pair_n * 2
    return sorted(roots)


def extract_branch_filter_stems(kb_dir):
    bf_path = os.path.join(kb_dir, "branch_filters.txt")
    if not os.path.isfile(bf_path):
        return []
    stems = set()
    for ln in open(bf_path, "r", encoding="utf-8", errors="ignore").read().splitlines():
        s = ln.strip()
        if not s or s.startswith("#"):
            continue
        cols = s.split()
        if len(cols) >= 2 and cols[1] != "-":
            stems.add(cols[1])
        if len(cols) >= 3 and cols[2] != "-":
            stems.add(cols[2])
    return sorted(stems)


def extract_referenced_manual_relpaths(merged_path):
    """Scan `merged.txt` for any slot storing a relative Markdown manual path (`Lib_Introduce/.../*.md` or `Doc/MD/.../*.md`)."""
    if not os.path.isfile(merged_path):
        return []
    es = parse_tlv_elems(open(merged_path, "rb").read())
    paths = set()
    for elem in es:
        if 8 <= len(elem) <= 260 and elem.endswith(b".md\x00"):
            try:
                s = elem[:-1].decode("utf-8").replace("\\", "/").lstrip("/")
            except UnicodeDecodeError:
                continue
            if "Lib_Introduce/" in s or s.startswith("Doc/MD/"):
                paths.add(s)
    return sorted(paths)


def parse_owner_repo(repo_url):
    u = repo_url.strip().rstrip("/")
    if u.endswith(".git"):
        u = u[:-4]
    m = re.search(r"github\.com[:/]([^/]+)/([^/]+)$", u)
    if not m:
        raise ValueError(f"Cannot parse GitHub owner/repo from URL: {repo_url}")
    return m.group(1), m.group(2)


# -----------------------------------------------------------------------------
# GitHub Credential & HTTP API Helper (honors system HTTP_PROXY / HTTPS_PROXY)
# -----------------------------------------------------------------------------
def get_github_token():
    env_tok = os.environ.get("GITHUB_TOKEN") or os.environ.get("GH_TOKEN")
    if env_tok:
        return env_tok.strip()
    proc = subprocess.run(
        ["git", "credential", "fill"],
        input="protocol=https\nhost=github.com\n\n",
        capture_output=True,
        text=True,
        check=True,
    )
    for line in proc.stdout.splitlines():
        if line.startswith("password="):
            return line.split("=", 1)[1].strip()
    raise RuntimeError("No GitHub credential token found via git credential fill")


def make_opener():
    proxy = os.environ.get("HTTPS_PROXY") or os.environ.get("HTTP_PROXY")
    if not proxy:
        try:
            p = subprocess.run(
                ["git", "config", "--get", "https.proxy"],
                capture_output=True,
                text=True,
            ).stdout.strip()
            if p:
                proxy = p
        except Exception:
            pass
    if proxy:
        return urllib.request.build_opener(
            urllib.request.ProxyHandler({"http": proxy, "https": proxy})
        )
    return urllib.request.build_opener()


def gh_api_json(opener, token, method, url, payload=None, extra_headers=None, retries=5):
    body = json.dumps(payload).encode("utf-8") if payload is not None else None
    headers = {
        "Authorization": f"Bearer {token}",
        "Accept": "application/vnd.github+json",
        "User-Agent": "Q_A_KRS_Publisher/2.0",
        "X-GitHub-Api-Version": "2022-11-28",
    }
    if body is not None:
        headers["Content-Type"] = "application/json; charset=utf-8"
    if extra_headers:
        headers.update(extra_headers)

    last_err = None
    for attempt in range(retries):
        req = urllib.request.Request(url, data=body, headers=headers, method=method)
        try:
            with opener.open(req, timeout=60) as resp:
                raw = resp.read()
                return json.loads(raw.decode("utf-8")) if raw else {}
        except urllib.error.HTTPError as e:
            err_body = ""
            try:
                err_body = e.read().decode("utf-8", errors="replace")
            except Exception:
                pass
            if e.code in (404, 422):
                raise RuntimeError(f"HTTP {e.code} on {method} {url}: {err_body}") from e
            if e.code in (403, 429):
                retry_after = e.headers.get("Retry-After") if e.headers else None
                wait_s = (
                    float(retry_after)
                    if (retry_after and str(retry_after).isdigit())
                    else (6.0 * (attempt + 1))
                )
                last_err = f"HTTP {e.code} (rate-limit wait {wait_s}s): {err_body}"
                time.sleep(min(wait_s, 65.0))
                continue
            last_err = f"HTTP {e.code}: {err_body}"
        except Exception as e:
            last_err = str(e)
        time.sleep(1.5 * (attempt + 1))
    raise RuntimeError(f"GitHub API {method} {url} failed after {retries} retries: {last_err}")


def list_all_repo_releases(opener, token, owner, repo):
    api_base = f"https://api.github.com/repos/{owner}/{repo}"
    by_tag = {}
    page = 1
    while page <= 15:
        batch = gh_api_json(
            opener, token, "GET", f"{api_base}/releases?per_page=100&page={page}"
        )
        if not isinstance(batch, list) or not batch:
            break
        for rel in batch:
            t = rel.get("tag_name")
            if t:
                by_tag[t] = rel
        if len(batch) < 100:
            break
        page += 1
    return by_tag


def delete_release_and_tag(opener, token, owner, repo, release_obj):
    api_base = f"https://api.github.com/repos/{owner}/{repo}"
    rel_id = release_obj.get("id")
    tag_name = release_obj.get("tag_name", "")
    if rel_id:
        try:
            gh_api_json(opener, token, "DELETE", f"{api_base}/releases/{rel_id}")
        except RuntimeError as e:
            if "HTTP 404" not in str(e):
                raise
    if tag_name:
        try:
            gh_api_json(
                opener,
                token,
                "DELETE",
                f"{api_base}/git/refs/tags/{urllib.parse.quote(tag_name)}",
            )
        except RuntimeError as e:
            if "HTTP 404" not in str(e) and "HTTP 422" not in str(e):
                raise


def ensure_github_release(
    opener, token, owner, repo, tag, title, notes, target_branch="main", cached_rel=None
):
    if cached_rel and cached_rel.get("id"):
        return cached_rel
    api_base = f"https://api.github.com/repos/{owner}/{repo}"
    try:
        rel = gh_api_json(
            opener, token, "GET", f"{api_base}/releases/tags/{urllib.parse.quote(tag)}"
        )
        if rel and rel.get("id"):
            return rel
    except RuntimeError as e:
        if "HTTP 404" not in str(e):
            raise
    try:
        return gh_api_json(
            opener,
            token,
            "POST",
            f"{api_base}/releases",
            payload={
                "tag_name": tag,
                "target_commitish": target_branch,
                "name": title,
                "body": notes,
                "draft": False,
                "prerelease": False,
            },
        )
    except RuntimeError as e:
        if "HTTP 422" in str(e):
            return gh_api_json(
                opener, token, "GET", f"{api_base}/releases/tags/{urllib.parse.quote(tag)}"
            )
        raise


def list_all_release_assets(opener, token, owner, repo, release_obj):
    inline_assets = release_obj.get("assets")
    if isinstance(inline_assets, list) and len(inline_assets) < 100:
        return {a["name"]: a for a in inline_assets if a.get("name")}
    api_base = f"https://api.github.com/repos/{owner}/{repo}"
    release_id = release_obj["id"]
    all_assets = {}
    page = 1
    while page <= 10:
        batch = gh_api_json(
            opener,
            token,
            "GET",
            f"{api_base}/releases/{release_id}/assets?per_page=100&page={page}",
        )
        if not isinstance(batch, list) or not batch:
            break
        for a in batch:
            if a.get("name"):
                all_assets[a["name"]] = a
        if len(batch) < 100:
            break
        page += 1
    return all_assets


def upload_release_asset(
    opener,
    token,
    owner,
    repo,
    release_obj,
    asset_path,
    existing_assets_by_name,
    prune_other_assets=False,
):
    asset_name = os.path.basename(asset_path)
    data = open(asset_path, "rb").read()
    data_sha = sha256_bytes(data)

    if prune_other_assets:
        for other_nm, other_obj in list(existing_assets_by_name.items()):
            if other_nm != asset_name and other_obj.get("id"):
                del_other = f"https://api.github.com/repos/{owner}/{repo}/releases/assets/{other_obj['id']}"
                try:
                    gh_api_json(opener, token, "DELETE", del_other)
                except RuntimeError:
                    pass

    if asset_name in existing_assets_by_name:
        old = existing_assets_by_name[asset_name]
        old_digest = str(old.get("digest") or "")
        if old_digest == f"sha256:{data_sha}" or (not old_digest and old.get("size") == len(data)):
            return old.get("browser_download_url")
        del_url = f"https://api.github.com/repos/{owner}/{repo}/releases/assets/{old['id']}"
        gh_api_json(opener, token, "DELETE", del_url)

    rel_id = release_obj["id"]
    up_url = (
        f"https://uploads.github.com/repos/{owner}/{repo}/releases/{rel_id}/assets"
        f"?name={urllib.parse.quote(asset_name)}"
    )
    headers = {
        "Authorization": f"Bearer {token}",
        "Accept": "application/vnd.github+json",
        "Content-Type": "application/zip",
        "Content-Length": str(len(data)),
        "User-Agent": "Q_A_KRS_Publisher/2.0",
    }
    last_err = None
    for attempt in range(5):
        req = urllib.request.Request(up_url, data=data, headers=headers, method="POST")
        try:
            with opener.open(req, timeout=300) as resp:
                res = json.loads(resp.read().decode("utf-8"))
                return res.get("browser_download_url")
        except Exception as e:
            last_err = str(e)
            time.sleep(2.0 * (attempt + 1))
    raise RuntimeError(f"Failed uploading asset {asset_name}: {last_err}")


# -----------------------------------------------------------------------------
# Spec, Docs, SDK & `h.cpp/` Collectors (v2.0)
# -----------------------------------------------------------------------------
def build_tools_spec_index(workspace_root):
    tools_dir = os.path.join(workspace_root, "tools")
    idx = []
    if not os.path.isdir(tools_dir):
        return idx
    candidates = (
        glob.glob(os.path.join(tools_dir, "*spec*.json"))
        + glob.glob(os.path.join(tools_dir, "*_gen.py"))
        + glob.glob(os.path.join(tools_dir, "mk_*.py"))
        + glob.glob(os.path.join(tools_dir, "gen_*.py"))
        + glob.glob(os.path.join(tools_dir, "*_tool.py"))
        + glob.glob(os.path.join(tools_dir, "map_overview_*.py"))
        + glob.glob(os.path.join(tools_dir, "solution_overview_*.py"))
    )
    for p in sorted(set(candidates)):
        bn = os.path.basename(p)
        if bn.startswith("_"):
            continue
        try:
            txt = open(p, "r", encoding="utf-8", errors="ignore").read()
            idx.append((p, txt))
        except OSError:
            pass
    return idx


def find_specs_for_kb(kb_id, file_texts):
    hits = []
    needle = f'"{kb_id}"'
    needle2 = f"'{kb_id}'"
    for p, txt in file_texts:
        if needle in txt or needle2 in txt or f"/{kb_id}" in txt or f"\\{kb_id}" in txt:
            hits.append(p)
    return hits


def resolve_dll_binary_and_project(workspace_root, data_root, dll_rel_path):
    if not dll_rel_path:
        return None, None
    dll_name = os.path.basename(dll_rel_path.replace("\\", "/"))
    proj_name = os.path.splitext(dll_name)[0]

    dll_candidates = [
        os.path.join(os.path.dirname(os.path.abspath(data_root)), "x64", "Debug", dll_name),
        os.path.join(workspace_root, "x64", "Debug", dll_name),
        os.path.join(workspace_root, proj_name, "x64", "Debug", dll_name),
    ]
    dll_bin = next((p for p in dll_candidates if os.path.isfile(p)), None)
    proj_dir = os.path.join(workspace_root, proj_name)
    if not os.path.isdir(proj_dir):
        proj_dir = None
    return dll_bin, proj_dir


def generate_plugin_cmake(kb_id, proj_name, cpp_rel_files):
    needs_imgui = kb_id == "ImGuiCore_KRS"
    srcs = [
        f
        for f in cpp_rel_files
        if f.endswith((".cpp", ".c")) and not f.lower().endswith("testmain.cpp")
    ]
    src_lines = "\n    ".join(srcs) if srcs else "# header-only"
    extra_inc = (
        "\n    \"${CMAKE_CURRENT_LIST_DIR}/../../../sdk/third_party/imgui\""
        "\n    \"${CMAKE_CURRENT_LIST_DIR}/../../../sdk/third_party/imgui/backends\""
        "\n    \"${CMAKE_CURRENT_LIST_DIR}/../../../sdk/third_party/imgui/misc/cpp\""
        if needs_imgui
        else ""
    )
    extra_srcs = (
        "\nfile(GLOB IMGUI_VENDORED_SRCS \"${CMAKE_CURRENT_LIST_DIR}/../../../sdk/third_party/imgui/*.cpp\")\n"
        "list(APPEND PLUGIN_SRCS ${IMGUI_VENDORED_SRCS})\n"
        if needs_imgui
        else ""
    )
    return (
        f"# Standalone CMake build descriptor for {kb_id} ({proj_name}.dll)\n"
        f"cmake_minimum_required(VERSION 3.20)\n"
        f"project({proj_name} LANGUAGES CXX)\n"
        f"set(CMAKE_CXX_STANDARD 20)\n"
        f"set(CMAKE_CXX_STANDARD_REQUIRED ON)\n\n"
        f"set(QA_SDK_INCLUDE \"${{CMAKE_CURRENT_LIST_DIR}}/../../../sdk/include\" CACHE PATH \"Q_A Kernel Plugin SDK include root\")\n"
        f"set(QA_KERNEL_LIB_DIR \"${{CMAKE_CURRENT_LIST_DIR}}/../../../../Q_A/x64/Debug\" CACHE PATH \"Directory containing compiled Q_A kernel .lib import libraries\")\n\n"
        f"set(PLUGIN_SRCS\n    {src_lines}\n)\n"
        f"{extra_srcs}\n"
        f"add_library({proj_name} SHARED ${{PLUGIN_SRCS}})\n"
        f"target_include_directories({proj_name} PRIVATE\n"
        f"    \"${{CMAKE_CURRENT_LIST_DIR}}\"\n"
        f"    \"${{QA_SDK_INCLUDE}}\"{extra_inc}\n"
        f")\n"
        f"target_link_directories({proj_name} PRIVATE \"${{QA_KERNEL_LIB_DIR}}\")\n"
    )


def collect_kb_hcpp_sources(workspace_root, data_root, entry):
    """Collect C++ Element/Set/Map source files + build configs for `src/<KBId>/h.cpp/`."""
    kb_id = entry["kbId"]
    kb_dir = os.path.join(data_root, kb_id)
    art = entry.get("artifact", {})
    collected = {}  # rel_under_hcpp -> ("file", abs_path) or ("bytes", raw_bytes)
    origin_label = ""
    proj_name = EXPLICIT_KB_HCPP_PROJECTS.get(kb_id, "")

    if not proj_name and art.get("hasDll"):
        _, pdir = resolve_dll_binary_and_project(
            workspace_root, data_root, art.get("dllPath", "")
        )
        if pdir:
            proj_name = os.path.basename(pdir)

    def _scan_dir_into(src_dir):
        for r, dirs, files in os.walk(src_dir):
            dirs[:] = [
                d
                for d in dirs
                if d.lower() not in ("x64", "debug", "release", ".vs", "obj", "bin")
            ]
            for fn in sorted(files):
                if fn.endswith((".h", ".hpp", ".c", ".cpp", ".vcxproj", ".cmake")):
                    full = os.path.join(r, fn)
                    rel = os.path.relpath(full, src_dir).replace("\\", "/")
                    collected[rel] = ("file", full)

    if proj_name:
        proj_dir = os.path.join(workspace_root, proj_name)
        hcpp_dir = os.path.join(proj_dir, "h.cpp")
        if os.path.isdir(hcpp_dir):
            _scan_dir_into(hcpp_dir)
            origin_label = f"{proj_name}/h.cpp"
        vcx = os.path.join(proj_dir, f"{proj_name}.vcxproj")
        if os.path.isfile(vcx):
            collected[f"{proj_name}.vcxproj"] = ("file", vcx)

    local_hcpp = os.path.join(kb_dir, "h.cpp")
    if os.path.isdir(local_hcpp):
        _scan_dir_into(local_hcpp)
        if not origin_label:
            origin_label = f"KRS/{kb_id}/h.cpp"

    if collected and "CMakeLists.txt" not in collected:
        cmake_txt = generate_plugin_cmake(
            kb_id, proj_name or kb_id.replace("_KRS", "_Base"), sorted(collected.keys())
        )
        collected["CMakeLists.txt"] = ("bytes", cmake_txt.encode("utf-8"))

    return origin_label, collected


def collect_kb_docs(workspace_root, data_root, kb_id):
    """Collect all Markdown map manuals, design documents, and examples owned by `kb_id`.
    Returns dict {rel_under_docs: abs_file_path}.
    """
    docs = {}
    kb_dir = os.path.join(data_root, kb_id)

    # 1) Existing local `KRS/<KBId>/docs/` files
    local_docs = os.path.join(kb_dir, "docs")
    if os.path.isdir(local_docs):
        for r, _, files in os.walk(local_docs):
            for fn in sorted(files):
                full = os.path.join(r, fn)
                rel = os.path.relpath(full, local_docs).replace("\\", "/")
                docs[rel] = full

    # 2) Project-level `Doc/MD/Lib_Introduce/<Project>/` map manuals
    for rel_proj in KB_MAP_PROJECT_DOCS.get(kb_id, []):
        abs_proj = os.path.join(workspace_root, rel_proj)
        if os.path.isdir(abs_proj):
            for r, _, files in os.walk(abs_proj):
                for fn in sorted(files):
                    if fn.endswith(".md"):
                        full = os.path.join(r, fn)
                        rel = os.path.relpath(full, abs_proj).replace("\\", "/")
                        docs[f"maps/{rel}"] = full

    # 3) Exact manual paths referenced inside `<KBId>/merged.txt` (e.g. all 31 `*_MapOverview_KRS` + `MapOverview_KRS`)
    mp = os.path.join(kb_dir, "merged.txt")
    for ref_rel in extract_referenced_manual_relpaths(mp):
        cands = [
            os.path.join(workspace_root, "Doc", "MD", ref_rel.replace("/", os.sep)),
            os.path.join(workspace_root, ref_rel.replace("/", os.sep)),
        ]
        hit = next((c for c in cands if os.path.isfile(c)), None)
        if hit:
            m = re.search(r"-Project/(.+)$", ref_rel)
            tail = m.group(1) if m else os.path.basename(ref_rel)
            docs.setdefault(f"maps/{tail}", hit)

    # 4) Topic design docs in `Doc/项目资料/`
    for rel_doc in KB_DESIGN_DOCS.get(kb_id, []):
        abs_doc = os.path.join(workspace_root, rel_doc)
        if os.path.isfile(abs_doc):
            docs[f"design/{os.path.basename(abs_doc)}"] = abs_doc

    # 5) `KRS/ImGui_KRS/examples/` -> `ImGuiCore_KRS/docs/examples/`
    if kb_id == "ImGuiCore_KRS":
        ex_dir = os.path.join(data_root, "ImGui_KRS", "examples")
        if os.path.isdir(ex_dir):
            for r, _, files in os.walk(ex_dir):
                for fn in sorted(files):
                    full = os.path.join(r, fn)
                    rel = os.path.relpath(full, ex_dir).replace("\\", "/")
                    docs[f"examples/{rel}"] = full

    return docs


def sync_local_kb_docs(workspace_root, data_root, kb_id):
    """Ensure local `KRS/<KBId>/docs/` carries the KB's collected docs so local & packaged manifestSha256 match 100%."""
    docs = collect_kb_docs(workspace_root, data_root, kb_id)
    if not docs:
        return {}
    dst_docs = os.path.join(data_root, kb_id, "docs")
    for rel, src_full in sorted(docs.items()):
        out_p = os.path.join(dst_docs, rel.replace("/", os.sep))
        if os.path.abspath(src_full) == os.path.abspath(out_p):
            continue
        os.makedirs(os.path.dirname(out_p), exist_ok=True)
        if not os.path.isfile(out_p) or sha256_file(src_full) != sha256_file(out_p):
            shutil.copy2(src_full, out_p)
    return docs


def collect_owned_solutions(data_root, kb_id):
    kb_dir = os.path.join(data_root, kb_id)
    mp = os.path.join(kb_dir, "merged.txt")
    roots = set(extract_archived_solution_roots(mp))
    roots.update(extract_branch_filter_stems(kb_dir))

    local_sols = {}
    sol_sub = os.path.join(kb_dir, "solutions")
    if os.path.isdir(sol_sub):
        for r, _, files in os.walk(sol_sub):
            for fn in sorted(files):
                if fn.endswith((".lan", ".pi")):
                    full = os.path.join(r, fn)
                    rel = os.path.relpath(full, sol_sub).replace("\\", "/")
                    local_sols[rel] = full

    global_sol_dir = os.path.join(data_root, "Data", "KRS_Solution")
    global_sols = {}
    all_stems = roots | {
        os.path.splitext(os.path.basename(k))[0] for k in local_sols
    }
    for stem in sorted(all_stems):
        for ext in (".lan", ".pi"):
            gp = os.path.join(global_sol_dir, stem + ext)
            if os.path.isfile(gp):
                global_sols[stem + ext] = gp
            cp = os.path.join(global_sol_dir, "cases", stem + ext)
            if os.path.isfile(cp):
                global_sols["cases/" + stem + ext] = cp

    return sorted(all_stems), local_sols, global_sols


def stage_krs_repo_sdk_and_tools(workspace_root, work_dir):
    """Export Q_A Kernel Plugin SDK (`sdk/`) and standalone compiler/publisher tools (`tools/`) into Q_A_KRS."""
    sdk_dir = os.path.join(work_dir, "sdk")
    if os.path.isdir(sdk_dir):
        shutil.rmtree(sdk_dir)
    inc_root = os.path.join(sdk_dir, "include")
    exported_headers = []
    for mod in SDK_KERNEL_MODULES:
        src_h = os.path.join(workspace_root, mod, "h.cpp")
        if not os.path.isdir(src_h):
            continue
        for r, _, files in os.walk(src_h):
            for fn in sorted(files):
                if fn.endswith((".h", ".hpp")):
                    full = os.path.join(r, fn)
                    rel = os.path.relpath(full, src_h).replace("\\", "/")
                    dst_p = os.path.join(inc_root, mod, "h.cpp", rel.replace("/", os.sep))
                    os.makedirs(os.path.dirname(dst_p), exist_ok=True)
                    shutil.copy2(full, dst_p)
                    exported_headers.append(f"include/{mod}/h.cpp/{rel}")

    imgui_src = os.path.join(workspace_root, "ThirdParty", "imgui")
    imgui_files = []
    if os.path.isdir(imgui_src):
        for r, dirs, files in os.walk(imgui_src):
            dirs[:] = [
                d for d in dirs if d.lower() not in ("x64", "debug", "release", ".vs", "examples")
            ]
            for fn in sorted(files):
                if fn.endswith((".h", ".hpp", ".cpp", ".txt", ".md")):
                    full = os.path.join(r, fn)
                    rel = os.path.relpath(full, imgui_src).replace("\\", "/")
                    dst_p = os.path.join(
                        sdk_dir, "third_party", "imgui", rel.replace("/", os.sep)
                    )
                    os.makedirs(os.path.dirname(dst_p), exist_ok=True)
                    shutil.copy2(full, dst_p)
                    imgui_files.append(f"third_party/imgui/{rel}")

    write_utf8_nobom(
        os.path.join(sdk_dir, "sdk_manifest.json"),
        json.dumps(
            {
                "sdkVersion": "2.0",
                "kernelModules": SDK_KERNEL_MODULES,
                "headerCount": len(exported_headers),
                "thirdPartyImGuiFileCount": len(imgui_files),
            },
            ensure_ascii=False,
            indent=2,
        )
        + "\n",
    )

    tools_dst = os.path.join(work_dir, "tools")
    os.makedirs(tools_dst, exist_ok=True)
    for t_fn in ("krs_source_compiler.py", "kb_github_publisher.py"):
        sp = os.path.join(HERE, t_fn)
        if os.path.isfile(sp):
            shutil.copy2(sp, os.path.join(tools_dst, t_fn))


def stage_kb_source_tree(workspace_root, data_root, entry, dst_src_kb_dir, spec_texts):
    """Populate v2.0 `src/<KBId>/` in the Q_A_KRS Git working tree."""
    if os.path.isdir(dst_src_kb_dir):
        shutil.rmtree(dst_src_kb_dir)
    os.makedirs(dst_src_kb_dir, exist_ok=True)

    kb_id = entry["kbId"]
    kb_dir = os.path.join(data_root, kb_id)
    art = entry.get("artifact", {})

    # 1. Manual, branch_filters.txt, README.md & extra non-binary metadata files (e.g. kb_meta.json)
    for fn in sorted(os.listdir(kb_dir)):
        full = os.path.join(kb_dir, fn)
        if not os.path.isfile(full):
            continue
        if fn == "merged.txt" or (fn.endswith(".txt") and fn[:-4].isdigit()):
            continue
        shutil.copy2(full, os.path.join(dst_src_kb_dir, fn))

    # 2. Lossless human-readable intentionality network source (`objects/objects.json`)
    merged_path = os.path.join(kb_dir, "merged.txt")
    raw_merged = open(merged_path, "rb").read()
    obj_doc = ksc.decompile_merged_bytes(
        raw_merged,
        kb_id=kb_id,
        isi_offset=entry.get("anchoring", {}).get("isiOffset", ""),
    )
    write_utf8_nobom(
        os.path.join(dst_src_kb_dir, "objects", "objects.json"),
        json.dumps(obj_doc, ensure_ascii=False, indent=2) + "\n",
    )

    # 3. Full KB documentation (`docs/maps/`, `docs/design/`, `docs/examples/`)
    docs_map = sync_local_kb_docs(workspace_root, data_root, kb_id)
    copied_docs = []
    for rel, full in sorted(docs_map.items()):
        out_p = os.path.join(dst_src_kb_dir, "docs", rel.replace("/", os.sep))
        os.makedirs(os.path.dirname(out_p), exist_ok=True)
        shutil.copy2(full, out_p)
        copied_docs.append(f"docs/{rel}")

    # 4. Embedded & discovered declarative specs / generator scripts (no truncation)
    copied_specs = []
    for custom_sub in ("spec", "src"):
        custom_src = os.path.join(kb_dir, custom_sub)
        if os.path.isdir(custom_src):
            for r, _, files in os.walk(custom_src):
                for fn in sorted(files):
                    full = os.path.join(r, fn)
                    rel = os.path.relpath(full, custom_src).replace("\\", "/")
                    out_p = os.path.join(dst_src_kb_dir, "spec", rel.replace("/", os.sep))
                    os.makedirs(os.path.dirname(out_p), exist_ok=True)
                    shutil.copy2(full, out_p)
                    copied_specs.append(f"spec/{rel}")

    for sp in find_specs_for_kb(kb_id, spec_texts):
        bn = os.path.basename(sp)
        rel_tag = f"spec/{bn}"
        if rel_tag not in copied_specs:
            out_p = os.path.join(dst_src_kb_dir, "spec", bn)
            os.makedirs(os.path.dirname(out_p), exist_ok=True)
            shutil.copy2(sp, out_p)
            copied_specs.append(rel_tag)

    # 5. Owned .lan / .pi solutions (including branch_filters.txt scripts & cases/)
    owned_stems, local_sols, global_sols = collect_owned_solutions(data_root, kb_id)
    merged_sols = dict(global_sols)
    merged_sols.update(local_sols)
    for rel, full in sorted(merged_sols.items()):
        out_p = os.path.join(dst_src_kb_dir, "solutions", rel.replace("/", os.sep))
        os.makedirs(os.path.dirname(out_p), exist_ok=True)
        shutil.copy2(full, out_p)

    # 6. C++ Element/Set/Map DLL sources & build files -> directly under `src/<KBId>/h.cpp/`
    cpp_origin, hcpp_files = collect_kb_hcpp_sources(workspace_root, data_root, entry)
    copied_hcpp = []
    if hcpp_files:
        dst_hcpp_dir = os.path.join(dst_src_kb_dir, "h.cpp")
        for rel, (kind, val) in sorted(hcpp_files.items()):
            out_p = os.path.join(dst_hcpp_dir, rel.replace("/", os.sep))
            os.makedirs(os.path.dirname(out_p), exist_ok=True)
            if kind == "file":
                shutil.copy2(val, out_p)
            else:
                with open(out_p, "wb") as f:
                    f.write(val)
            copied_hcpp.append(f"h.cpp/{rel}")

    # 7. kb_source.json v3 manifest
    kb_source_manifest = {
        "sourceFormatVersion": 3,
        "kbId": kb_id,
        "name": entry.get("name", kb_id),
        "anchoring": entry.get("anchoring", {}),
        "dependencies": entry.get("dependencies", {}),
        "loadProfile": art.get("loadProfile", "PureData"),
        "hasDll": bool(art.get("hasDll", False)),
        "dllPath": art.get("dllPath", ""),
        "objectsSource": "objects/objects.json",
        "objectCount": obj_doc["objectCount"],
        "mergedSha256": obj_doc["mergedSha256"],
        "cppSourceDir": "h.cpp" if copied_hcpp else "",
        "cppOrigin": cpp_origin,
        "cppFiles": copied_hcpp,
        "docFiles": copied_docs,
        "hasSolutions": bool(art.get("hasSolutions", False) or merged_sols),
        "hasBranchFilters": bool(art.get("hasBranchFilters", False)),
        "ownedSolutions": owned_stems,
        "specFiles": copied_specs,
        "version": {
            "rev": entry.get("versionInfo", {}).get("rev", 1),
            "semver": entry.get("versionInfo", {}).get("semver", "1.0.0"),
        },
        "evalProfile": entry.get("evalProfile", {}),
    }
    write_utf8_nobom(
        os.path.join(dst_src_kb_dir, "kb_source.json"),
        json.dumps(kb_source_manifest, ensure_ascii=False, indent=2) + "\n",
    )
    return bool(copied_hcpp), bool(copied_docs)


def build_kb_release_zip(workspace_root, data_root, entry, out_zip_dir):
    """Build deterministic `<KBId>-v<semver>-r<rev>.krs.zip` Release package."""
    kb_id = entry["kbId"]
    kb_dir = os.path.join(data_root, kb_id)
    if not os.path.isfile(os.path.join(kb_dir, "merged.txt")):
        raise FileNotFoundError(f"Missing merged.txt in {kb_dir}")

    sync_local_kb_docs(workspace_root, data_root, kb_id)

    vinfo = entry.get("versionInfo", {})
    rev = int(vinfo.get("rev", 1))
    semver = vinfo.get("semver", "1.0.0")
    asset_name = f"{kb_id}-v{semver}-r{rev}.krs.zip"
    os.makedirs(out_zip_dir, exist_ok=True)
    zip_path = os.path.join(out_zip_dir, asset_name)

    art = entry.get("artifact", {})
    owned_stems, _, global_sols = collect_owned_solutions(data_root, kb_id)

    payload_items = []

    # 1. krs/ (exact runtime files of KRS/<KBId>/ including docs/, skipping top-level <digits>.txt, .git, and h.cpp)
    abs_top = os.path.abspath(kb_dir)
    for root, dirs, files in os.walk(kb_dir):
        dirs[:] = [d for d in dirs if d not in (".git", "h.cpp")]
        is_top = os.path.abspath(root) == abs_top
        for fn in files:
            if is_top and fn.endswith(".txt") and fn[:-4].isdigit():
                continue
            full = os.path.join(root, fn)
            rel = os.path.relpath(full, kb_dir).replace("\\", "/")
            payload_items.append((f"krs/{rel}", open(full, "rb").read()))

    krs_lines = []
    for arc_p, raw in sorted(payload_items, key=lambda x: x[0]):
        if arc_p.startswith("krs/"):
            sub_rel = arc_p[4:]
            krs_lines.append(f"{sub_rel}:{sha256_bytes(raw)}\n")
    manifest_sha = sha256_bytes("".join(krs_lines).encode("utf-8"))

    # 2. krs_solutions/
    for rel, full in sorted(global_sols.items()):
        payload_items.append((f"krs_solutions/{rel}", open(full, "rb").read()))

    # 3. bin/x64/Debug/<Plugin>.dll (when hasDll == True)
    if art.get("hasDll"):
        dll_bin, _ = resolve_dll_binary_and_project(
            workspace_root, data_root, art.get("dllPath", "")
        )
        if not dll_bin:
            raise FileNotFoundError(
                f"DLL binary missing for {kb_id}: {art.get('dllPath')}"
            )
        dll_name = os.path.basename(dll_bin)
        payload_items.append((f"bin/x64/Debug/{dll_name}", open(dll_bin, "rb").read()))

    payload_items.sort(key=lambda x: x[0])

    files_table = [
        {"path": arc_p, "size": len(raw), "sha256": sha256_bytes(raw)}
        for arc_p, raw in payload_items
    ]
    pkg_manifest = {
        "packageFormatVersion": 2,
        "kbId": kb_id,
        "name": entry.get("name", kb_id),
        "anchoring": entry.get("anchoring", {}),
        "artifact": {
            "storageKind": art.get("storageKind", "merged"),
            "relativeEntry": art.get("relativeEntry", "merged.txt"),
            "hasDll": bool(art.get("hasDll", False)),
            "dllPath": art.get("dllPath", ""),
            "hasSolutions": bool(art.get("hasSolutions", False) or global_sols),
            "hasBranchFilters": bool(art.get("hasBranchFilters", False)),
            "loadProfile": art.get("loadProfile", "PureData"),
        },
        "dependencies": entry.get("dependencies", {}),
        "versionInfo": {
            "rev": rev,
            "semver": semver,
            "manifestSha256": manifest_sha,
        },
        "evalProfile": entry.get("evalProfile", {}),
        "ownedSolutions": owned_stems,
        "files": files_table,
    }
    pkg_json_bytes = (
        json.dumps(pkg_manifest, ensure_ascii=False, indent=2) + "\n"
    ).encode("utf-8")

    all_entries = [("kb_package.json", pkg_json_bytes)] + payload_items
    buf = io.BytesIO()
    with zipfile.ZipFile(buf, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=6) as zf:
        for arc_p, raw in all_entries:
            zi = zipfile.ZipInfo(filename=arc_p, date_time=DET_ZIP_DT)
            zi.compress_type = zipfile.ZIP_DEFLATED
            zi.external_attr = 0o644 << 16
            zf.writestr(zi, raw)

    zip_bytes = buf.getvalue()
    with open(zip_path, "wb") as f:
        f.write(zip_bytes)

    pkg_sha = sha256_bytes(zip_bytes)
    return zip_path, asset_name, pkg_sha, manifest_sha


def make_remote_entry(
    entry, release_tag, asset_name, asset_url, pkg_sha, manifest_sha, has_hcpp=False, has_docs=False
):
    re_copy = json.loads(json.dumps(entry))
    re_copy["isSeed"] = False
    re_copy["autoMount"] = False
    re_copy.setdefault("artifact", {})["isLocalized"] = False
    vi = re_copy.setdefault("versionInfo", {})
    vi["manifestSha256"] = manifest_sha
    vi["packageSha256"] = pkg_sha
    vi["releaseTag"] = release_tag
    vi["releaseAssetName"] = asset_name
    vi["releaseAssetUrl"] = asset_url
    vi["sourcePath"] = f"src/{entry['kbId']}"
    vi["objectsSourcePath"] = f"src/{entry['kbId']}/objects/objects.json"
    if has_hcpp:
        vi["cppSourcePath"] = f"src/{entry['kbId']}/h.cpp"
    else:
        vi.pop("cppSourcePath", None)
    if has_docs:
        vi["docsPath"] = f"src/{entry['kbId']}/docs"
    else:
        vi.pop("docsPath", None)
    vi["originChannel"] = "github"
    return re_copy


def generate_remote_readme(remote_entries, owner, repo):
    total = len(remote_entries)
    dll_cnt = sum(1 for e in remote_entries if e.get("artifact", {}).get("hasDll"))
    hcpp_cnt = sum(
        1
        for e in remote_entries
        if e.get("versionInfo", {}).get("cppSourcePath") or e.get("artifact", {}).get("hasDll")
    )
    docs_cnt = sum(1 for e in remote_entries if e.get("versionInfo", {}).get("docsPath"))
    sol_cnt = sum(1 for e in remote_entries if e.get("artifact", {}).get("hasSolutions"))
    dbg_cnt = sum(1 for e in remote_entries if e["kbId"].endswith("_Debug_KRS"))

    lines = [
        f"# {repo} — Q_A 平台远端动态知识库权威源码、文档与包注册中心（v2.0）",
        "",
        "本仓库遵循 **《Q_A 知识库包与 GitHub / 服务器端同步发布标准（v2.0）》**（详见 [`KB_PACKAGE_STANDARD.md`](./KB_PACKAGE_STANDARD.md)），完整承载全部可动态加载知识库的 **无损意向性对象源码（`objects/objects.json`）、C++ 插件源码与构建工程（`h.cpp/` + `sdk/`）、完整文档手册（`意向性对象手册.md` + `docs/`）、解决方案脚本（`solutions/`）及每库独立最新版本 GitHub Release 包**：",
        "",
        f"- **远端主名录**：[`kb_catalog.remote.json`](./kb_catalog.remote.json)（共 **{total}** 个可动态加载知识库；`Math_KRS` 已划归 `Q_A` 内核静态种子库。其中含 **{total - dbg_cnt}** 个领域/服务/界面/概述/范式知识库与 **{dbg_cnt}** 个配套调试库；**{dll_cnt}** 个携带插件 DLL——含独立抽离的 `MapOverview_Base.dll` 与 `SolutionOverview_Base.dll`、**{hcpp_cnt}** 个含 `h.cpp/` C++ 源码与构建配置、**{docs_cnt}** 个含 `docs/` 映射手册/设计文档、**{sol_cnt}** 个含解决方案脚本）",
        "- **内核插件编译 SDK 与自包含工具链**：[`sdk/`](./sdk/)（内核公共头文件与第三方 vendored 依赖）与 [`tools/krs_source_compiler.py`](./tools/krs_source_compiler.py)（支持从 `src/<KBId>/objects/objects.json` 100% 字节级确定性编译生成 `merged.txt` 与 `.krs.zip`）",
        f"- **每库独立最新版本知识库包（`kb-<KBId>-v<semver>-r<rev>`）**：发布于 [**GitHub Releases**](https://github.com/{owner}/{repo}/releases)，供 `Q_A_Service` 纯净内核包在运行期按需自动拉取本地化与热装载",
        "",
        "## 已发布动态知识库清单（v2.0 完整结构 + 每库独立最新版本 Release）",
        "",
        "| # | 知识库 ID (`kbId`) | 中文名称 | 锚定 `entry` | 段基址 | 装载档位 | C++ `h.cpp` | 随库 `docs` | 最新版本 | 源码目录 | 独立 Release 包 |",
        "| :---: | :--- | :--- | :---: | :---: | :---: | :---: | :---: | :---: | :--- | :--- |",
    ]
    for idx, e in enumerate(remote_entries, 1):
        kid = e["kbId"]
        nm = e.get("name", kid)
        anc = e.get("anchoring", {})
        art = e.get("artifact", {})
        vi = e.get("versionInfo", {})
        r_tag = vi.get("releaseTag", "")
        r_url = vi.get("releaseAssetUrl", "")
        r_name = vi.get("releaseAssetName", "")
        hcpp_rel = vi.get("cppSourcePath", "")
        docs_rel = vi.get("docsPath", "")
        hcpp_cell = f"[`h.cpp`](./{hcpp_rel})" if hcpp_rel else "—"
        docs_cell = f"[`docs`](./{docs_rel})" if docs_rel else "手册"
        rel_page = f"https://github.com/{owner}/{repo}/releases/tag/{r_tag}" if r_tag else r_url
        pkg_link = f"[`{r_tag}`]({rel_page}) ([zip]({r_url}))" if r_url else f"`{r_name}`"
        lines.append(
            f"| {idx} | `{kid}` | {nm} | `{anc.get('anchorUid')}` | `{anc.get('isiOffset')}` "
            f"| `{art.get('loadProfile')}` | {hcpp_cell} | {docs_cell} | `v{vi.get('semver')}` (`r{vi.get('rev')}`) "
            f"| [`src/{kid}`](./src/{kid}) | {pkg_link} |"
        )
    lines.append("")
    return "\n".join(lines)


def prepare_git_worktree(repo_url, sparse_kb_id=None):
    work_dir = os.path.join(
        tempfile.gettempdir(), f"qa_krs_pub_git_{os.getpid()}_{int(time.time())}"
    )
    if os.path.isdir(work_dir):
        shutil.rmtree(work_dir, ignore_errors=True)
    os.makedirs(work_dir, exist_ok=True)

    ls = subprocess.run(
        ["git", "ls-remote", "--heads", repo_url, "main"],
        stdin=subprocess.DEVNULL,
        capture_output=True,
        text=True,
    )
    has_main = (ls.returncode == 0) and bool(ls.stdout.strip())
    if has_main:
        if sparse_kb_id:
            subprocess.run(
                [
                    "git",
                    "-c",
                    "core.autocrlf=false",
                    "clone",
                    "--depth",
                    "1",
                    "--filter=blob:none",
                    "--no-checkout",
                    "--branch",
                    "main",
                    repo_url,
                    work_dir,
                ],
                stdin=subprocess.DEVNULL,
                capture_output=True,
                text=True,
                check=True,
            )
            subprocess.run(
                [
                    "git",
                    "sparse-checkout",
                    "set",
                    "--no-cone",
                    "/kb_catalog.remote.json",
                    "/KB_PACKAGE_STANDARD.md",
                    "/README.md",
                    f"/src/{sparse_kb_id}/**",
                ],
                cwd=work_dir,
                stdin=subprocess.DEVNULL,
                capture_output=True,
                text=True,
                check=True,
            )
            subprocess.run(
                ["git", "checkout", "main"],
                cwd=work_dir,
                stdin=subprocess.DEVNULL,
                capture_output=True,
                text=True,
                check=True,
            )
        else:
            subprocess.run(
                [
                    "git",
                    "-c",
                    "core.autocrlf=false",
                    "clone",
                    "--depth",
                    "1",
                    "--branch",
                    "main",
                    repo_url,
                    work_dir,
                ],
                stdin=subprocess.DEVNULL,
                capture_output=True,
                text=True,
                check=True,
            )
    else:
        subprocess.run(
            ["git", "init", "-b", "main"],
            cwd=work_dir,
            stdin=subprocess.DEVNULL,
            capture_output=True,
            text=True,
            check=True,
        )
        subprocess.run(
            ["git", "remote", "add", "origin", repo_url],
            cwd=work_dir,
            stdin=subprocess.DEVNULL,
            capture_output=True,
            text=True,
            check=True,
        )

    for cfg_k, cfg_v in [
        ("core.autocrlf", "false"),
        ("user.name", "AnYuanHost"),
        ("user.email", "AnYuanHost@users.noreply.github.com"),
    ]:
        subprocess.run(
            ["git", "config", cfg_k, cfg_v],
            cwd=work_dir,
            stdin=subprocess.DEVNULL,
            capture_output=True,
            text=True,
            check=True,
        )
    return work_dir


def commit_and_push_worktree(work_dir, commit_msg):
    subprocess.run(
        ["git", "add", "-A"],
        cwd=work_dir,
        stdin=subprocess.DEVNULL,
        capture_output=True,
        text=True,
        check=True,
    )
    st = subprocess.run(
        ["git", "status", "--porcelain"],
        cwd=work_dir,
        stdin=subprocess.DEVNULL,
        capture_output=True,
        text=True,
    )
    if st.stdout.strip():
        subprocess.run(
            ["git", "commit", "-m", commit_msg],
            cwd=work_dir,
            stdin=subprocess.DEVNULL,
            capture_output=True,
            text=True,
            check=True,
        )
        subprocess.run(
            ["git", "push", "-u", "origin", "main"],
            cwd=work_dir,
            stdin=subprocess.DEVNULL,
            capture_output=True,
            text=True,
            check=True,
        )
        return True
    return False


# -----------------------------------------------------------------------------
# Commands
# -----------------------------------------------------------------------------
def cmd_sync_local_sha(args):
    data_root = os.path.abspath(args.data_root)
    cat_path = os.path.join(data_root, "Data", "KB_Registry", "kb_catalog.json")
    cat = json.load(open(cat_path, "r", encoding="utf-8"))
    changed = 0
    for e in cat.get("entries", []):
        kid = e["kbId"]
        kb_dir = os.path.join(data_root, kid)
        if os.path.isdir(kb_dir):
            if not e.get("isSeed"):
                sync_local_kb_docs(ROOT, data_root, kid)
            sha = compute_dir_manifest_sha256(kb_dir)
            if sha and e.setdefault("versionInfo", {}).get("manifestSha256") != sha:
                e["versionInfo"]["manifestSha256"] = sha
                changed += 1
    write_utf8_nobom(cat_path, json.dumps(cat, ensure_ascii=False, indent=2) + "\n")
    log(f"[sync-local-sha] Updated manifestSha256 on {changed} entries in {cat_path}")


def cmd_publish_all(args):
    data_root = os.path.abspath(args.data_root)
    repo_url = args.repo_url
    owner, repo = parse_owner_repo(repo_url)
    token = get_github_token()
    opener = make_opener()

    cat_path = os.path.join(data_root, "Data", "KB_Registry", "kb_catalog.json")
    cat = json.load(open(cat_path, "r", encoding="utf-8"))

    for e in cat.get("entries", []):
        kb_dir = os.path.join(data_root, e["kbId"])
        if os.path.isdir(kb_dir):
            if not e.get("isSeed"):
                sync_local_kb_docs(ROOT, data_root, e["kbId"])
            sha = compute_dir_manifest_sha256(kb_dir)
            if sha:
                e.setdefault("versionInfo", {})["manifestSha256"] = sha

    dyns = [e for e in cat.get("entries", []) if not e.get("isSeed")]
    log(
        f"[publish-all] Preparing {len(dyns)} dynamically loadable KBs (v2.0 objects/docs/sdk/h.cpp + per-KB latest Release) for {owner}/{repo}..."
    )

    spec_texts = build_tools_spec_index(ROOT)
    work_dir = prepare_git_worktree(repo_url)
    pkg_out_dir = os.path.join(tempfile.gettempdir(), f"qa_krs_pub_pkgs_{os.getpid()}")
    if os.path.isdir(pkg_out_dir):
        shutil.rmtree(pkg_out_dir, ignore_errors=True)
    os.makedirs(pkg_out_dir, exist_ok=True)

    try:
        std_doc = os.path.join(ROOT, "Doc", "项目资料", "知识库包与远端同步发布标准.md")
        if os.path.isfile(std_doc):
            shutil.copy2(std_doc, os.path.join(work_dir, "KB_PACKAGE_STANDARD.md"))

        stage_krs_repo_sdk_and_tools(ROOT, work_dir)

        # Clean out removed/promoted-to-seed KBs (e.g. Math_KRS) under work_dir/src/
        src_root = os.path.join(work_dir, "src")
        active_ids = {e["kbId"] for e in dyns}
        if os.path.isdir(src_root):
            for fn in os.listdir(src_root):
                if fn not in active_ids:
                    log(f"[publish-all] Removing non-dynamic KB from Q_A_KRS src/: {fn}")
                    shutil.rmtree(os.path.join(src_root, fn), ignore_errors=True)

        remote_entries = []
        built_assets = []
        hcpp_kb_count = 0
        docs_kb_count = 0

        for e in dyns:
            kid = e["kbId"]
            knm = e.get("name", kid)
            vi = e.setdefault("versionInfo", {})
            prev_manifest_sha = vi.get("manifestSha256", "")
            prev_pkg_sha = vi.get("packageSha256", "")

            # Build zip first to check if runtime/docs/dll payload changed; auto-bump rev if payload changed while tag was still old
            zip_path, asset_name, pkg_sha, manifest_sha = build_kb_release_zip(
                ROOT, data_root, e, pkg_out_dir
            )
            rev = int(vi.get("rev", 1))
            semver = vi.get("semver", "1.0.0")
            old_tag = vi.get("releaseTag", "")
            cand_tag = per_kb_release_tag(kid, semver, rev)
            if prev_pkg_sha and pkg_sha != prev_pkg_sha and old_tag == cand_tag:
                rev += 1
                parts = semver.split(".")
                if len(parts) == 3 and parts[1].isdigit():
                    semver = f"{parts[0]}.{int(parts[1]) + 1}.0"
                vi["rev"] = rev
                vi["semver"] = semver
                os.remove(zip_path)
                zip_path, asset_name, pkg_sha, manifest_sha = build_kb_release_zip(
                    ROOT, data_root, e, pkg_out_dir
                )

            kb_tag = per_kb_release_tag(kid, semver, rev)
            has_hcpp, has_docs = stage_kb_source_tree(
                ROOT, data_root, e, os.path.join(work_dir, "src", kid), spec_texts
            )
            if has_hcpp:
                hcpp_kb_count += 1
            if has_docs:
                docs_kb_count += 1

            dl_url = f"https://github.com/{owner}/{repo}/releases/download/{kb_tag}/{asset_name}"
            rem_e = make_remote_entry(
                e,
                kb_tag,
                asset_name,
                dl_url,
                pkg_sha,
                manifest_sha,
                has_hcpp=has_hcpp,
                has_docs=has_docs,
            )
            remote_entries.append(rem_e)
            built_assets.append(
                (
                    e,
                    kid,
                    knm,
                    kb_tag,
                    semver,
                    rev,
                    zip_path,
                    asset_name,
                    dl_url,
                    pkg_sha,
                    manifest_sha,
                    has_hcpp,
                )
            )

            vi["manifestSha256"] = manifest_sha
            vi["packageSha256"] = pkg_sha
            vi["releaseTag"] = kb_tag
            vi["releaseAssetName"] = asset_name
            vi["releaseAssetUrl"] = dl_url
            vi["sourcePath"] = f"src/{kid}"
            vi["objectsSourcePath"] = f"src/{kid}/objects/objects.json"
            if has_hcpp:
                vi["cppSourcePath"] = f"src/{kid}/h.cpp"
            else:
                vi.pop("cppSourcePath", None)
            if has_docs:
                vi["docsPath"] = f"src/{kid}/docs"
            else:
                vi.pop("docsPath", None)

        remote_catalog = {
            "schemaVersion": 1,
            "repository": f"https://github.com/{owner}/{repo}",
            "packageStandardVersion": "2.0",
            "releaseMode": "per-kb-latest",
            "entries": remote_entries,
        }
        write_utf8_nobom(
            os.path.join(work_dir, "kb_catalog.remote.json"),
            json.dumps(remote_catalog, ensure_ascii=False, indent=2) + "\n",
        )
        write_utf8_nobom(
            os.path.join(work_dir, "README.md"),
            generate_remote_readme(remote_entries, owner, repo),
        )

        log(
            f"[publish-all] Staged {len(dyns)} KB v2.0 trees ({hcpp_kb_count} with h.cpp/, {docs_kb_count} with docs/, 100% with objects.json + sdk/ + tools/). Pushing Git main..."
        )
        pushed = commit_and_push_worktree(
            work_dir,
            f"Upgrade Q_A_KRS to v2.0 ({len(dyns)} dynamic KBs: objects.json, docs/, sdk/, standalone MapOverview/SolutionOverview DLLs)",
        )
        log(f"[publish-all] Git push done (changed={pushed}). Querying existing GitHub Releases...")

        existing_releases = list_all_repo_releases(opener, token, owner, repo)
        log(f"[publish-all] Found {len(existing_releases)} existing Releases on {owner}/{repo}.")

        active_tags = set()
        create_lock = threading.Lock()
        last_create_ts = [0.0]

        def _publish_one_kb_release(item):
            _, kid, knm, kb_tag, semver, rev, zpath, aname, dl_url, pkg_sha, manifest_sha, _ = item
            t_op = make_opener()
            cached = existing_releases.get(kb_tag)
            if cached is None:
                with create_lock:
                    dt = time.time() - last_create_ts[0]
                    if dt < 0.85:
                        time.sleep(0.85 - dt)
                    last_create_ts[0] = time.time()
            rel_obj = ensure_github_release(
                t_op,
                token,
                owner,
                repo,
                kb_tag,
                f"{kid} v{semver} (r{rev}) — {knm}",
                (
                    f"Q_A 动态知识库 **`{kid}`**（{knm}）当前最新版本编译包（v2.0）：\n\n"
                    f"- **包文件**：`{aname}`\n"
                    f"- **版本**：`v{semver}`（线性修订戳 `rev={rev}`）\n"
                    f"- **`packageSha256`**：`{pkg_sha}`\n"
                    f"- **`manifestSha256`**：`{manifest_sha}`\n"
                    f"- **源码与文档目录**：[`src/{kid}`](https://github.com/{owner}/{repo}/tree/main/src/{kid})\n"
                ),
                cached_rel=cached,
            )
            existing_assets = list_all_release_assets(t_op, token, owner, repo, rel_obj)
            url = upload_release_asset(
                t_op,
                token,
                owner,
                repo,
                rel_obj,
                zpath,
                existing_assets,
                prune_other_assets=True,
            )
            return kid, kb_tag, aname, (url or dl_url)

        published_cnt = 0
        with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:
            futs = [pool.submit(_publish_one_kb_release, it) for it in built_assets]
            for fut in concurrent.futures.as_completed(futs):
                kid, kb_tag, aname, url = fut.result()
                active_tags.add(kb_tag)
                published_cnt += 1
                if published_cnt % 15 == 0 or published_cnt == len(built_assets):
                    log(f"  [{published_cnt}/{len(built_assets)}] Per-KB Release ready: {kb_tag} -> {aname}")

        all_after = list_all_repo_releases(opener, token, owner, repo)
        stale_rels = [
            rel
            for t, rel in all_after.items()
            if t not in active_tags and (t.startswith("kb-bundle-") or t.startswith("kb-"))
        ]
        if stale_rels:
            log(f"[publish-all] Pruning {len(stale_rels)} superseded/seed Releases...")
            for rel in stale_rels:
                t_old = rel.get("tag_name")
                delete_release_and_tag(opener, token, owner, repo, rel)
                log(f"  - Pruned Release & tag: {t_old}")

        write_utf8_nobom(cat_path, json.dumps(cat, ensure_ascii=False, indent=2) + "\n")
        log(
            f"[publish-all] SUCCESS: Published {len(dyns)} v2.0 KB trees + {published_cnt} latest-version Releases!"
        )
    finally:
        shutil.rmtree(work_dir, ignore_errors=True)
        shutil.rmtree(pkg_out_dir, ignore_errors=True)


def cmd_publish_one(args):
    data_root = os.path.abspath(args.data_root)
    repo_url = args.repo_url
    kb_id = args.kb
    owner, repo = parse_owner_repo(repo_url)
    token = get_github_token()
    opener = make_opener()

    cat_path = os.path.join(data_root, "Data", "KB_Registry", "kb_catalog.json")
    cat = json.load(open(cat_path, "r", encoding="utf-8"))
    matches = [e for e in cat.get("entries", []) if e.get("kbId") == kb_id]
    if not matches:
        raise RuntimeError(f"KBId {kb_id} not found in {cat_path}")
    entry = matches[0]
    if entry.get("isSeed"):
        raise RuntimeError(f"Refusing to publish static seed KB {kb_id}")

    vi = entry.setdefault("versionInfo", {})
    rev = int(vi.get("rev", 1))
    semver = vi.get("semver", "1.0.0")
    knm = entry.get("name", kb_id)
    tag = args.tag or per_kb_release_tag(kb_id, semver, rev)

    kb_local_dir = os.path.join(data_root, kb_id)
    has_embedded_spec = os.path.isdir(os.path.join(kb_local_dir, "spec")) or os.path.isdir(
        os.path.join(kb_local_dir, "src")
    )
    spec_texts = [] if has_embedded_spec else build_tools_spec_index(ROOT)
    work_dir = prepare_git_worktree(repo_url, sparse_kb_id=kb_id)
    pkg_out_dir = os.path.join(
        tempfile.gettempdir(), f"qa_krs_pub_one_{os.getpid()}_{kb_id}"
    )
    if os.path.isdir(pkg_out_dir):
        shutil.rmtree(pkg_out_dir, ignore_errors=True)
    os.makedirs(pkg_out_dir, exist_ok=True)

    try:
        has_hcpp, has_docs = stage_kb_source_tree(
            ROOT, data_root, entry, os.path.join(work_dir, "src", kb_id), spec_texts
        )
        zip_path, asset_name, pkg_sha, manifest_sha = build_kb_release_zip(
            ROOT, data_root, entry, pkg_out_dir
        )
        dl_url = f"https://github.com/{owner}/{repo}/releases/download/{tag}/{asset_name}"
        rem_e = make_remote_entry(
            entry,
            tag,
            asset_name,
            dl_url,
            pkg_sha,
            manifest_sha,
            has_hcpp=has_hcpp,
            has_docs=has_docs,
        )

        rem_cat_path = os.path.join(work_dir, "kb_catalog.remote.json")
        if os.path.isfile(rem_cat_path):
            rem_cat = json.load(open(rem_cat_path, "r", encoding="utf-8"))
        else:
            rem_cat = {
                "schemaVersion": 1,
                "repository": f"https://github.com/{owner}/{repo}",
                "packageStandardVersion": "2.0",
                "releaseMode": "per-kb-latest",
                "entries": [],
            }
        rem_cat["packageStandardVersion"] = "2.0"
        rem_cat["releaseMode"] = "per-kb-latest"

        rem_list = rem_cat.setdefault("entries", [])
        replaced = False
        for i, old_e in enumerate(rem_list):
            if old_e.get("kbId") == kb_id:
                rem_list[i] = rem_e
                replaced = True
                break
        if not replaced:
            rem_list.append(rem_e)

        write_utf8_nobom(
            rem_cat_path, json.dumps(rem_cat, ensure_ascii=False, indent=2) + "\n"
        )
        write_utf8_nobom(
            os.path.join(work_dir, "README.md"),
            generate_remote_readme(rem_list, owner, repo),
        )

        commit_and_push_worktree(
            work_dir, f"Publish {kb_id} v{semver} (r{rev}) v2.0 source & latest Release index"
        )

        rel_obj = ensure_github_release(
            opener,
            token,
            owner,
            repo,
            tag,
            f"{kb_id} v{semver} (r{rev}) — {knm}",
            (
                f"Q_A 动态知识库 **`{kb_id}`**（{knm}）当前最新版本编译包（v2.0）：\n\n"
                f"- **包文件**：`{asset_name}`\n"
                f"- **版本**：`v{semver}`（线性修订戳 `rev={rev}`）\n"
                f"- **`packageSha256`**：`{pkg_sha}`\n"
                f"- **`manifestSha256`**：`{manifest_sha}`\n"
                f"- **源码与文档目录**：[`src/{kb_id}`](https://github.com/{owner}/{repo}/tree/main/src/{kb_id})\n"
            ),
        )
        existing_assets = list_all_release_assets(opener, token, owner, repo, rel_obj)
        actual_url = upload_release_asset(
            opener,
            token,
            owner,
            repo,
            rel_obj,
            zip_path,
            existing_assets,
            prune_other_assets=True,
        )

        all_rels = list_all_repo_releases(opener, token, owner, repo)
        for old_tag, old_rel in all_rels.items():
            if old_tag != tag and is_release_tag_for_kb(old_tag, kb_id):
                delete_release_and_tag(opener, token, owner, repo, old_rel)
                log(f"[publish-one] Pruned superseded Release & tag for {kb_id}: {old_tag}")

        vi["manifestSha256"] = manifest_sha
        vi["packageSha256"] = pkg_sha
        vi["releaseTag"] = tag
        vi["releaseAssetName"] = asset_name
        vi["releaseAssetUrl"] = actual_url or dl_url
        vi["sourcePath"] = f"src/{kb_id}"
        vi["objectsSourcePath"] = f"src/{kb_id}/objects/objects.json"
        if has_hcpp:
            vi["cppSourcePath"] = f"src/{kb_id}/h.cpp"
        if has_docs:
            vi["docsPath"] = f"src/{kb_id}/docs"
        write_utf8_nobom(cat_path, json.dumps(cat, ensure_ascii=False, indent=2) + "\n")
        log(f"[publish-one] SUCCESS: {kb_id} v{semver} (r{rev}) -> {actual_url or dl_url}")
    finally:
        shutil.rmtree(work_dir, ignore_errors=True)
        shutil.rmtree(pkg_out_dir, ignore_errors=True)


def cmd_publish_service(args):
    """Publish the latest Q_A_Service zip package as a GitHub Release on `AnYuanHost/Q_A`."""
    zip_path = os.path.abspath(args.zip)
    if not os.path.isfile(zip_path):
        raise FileNotFoundError(f"Service zip not found: {zip_path}")

    owner, repo = parse_owner_repo(args.repo_url)
    token = get_github_token()
    opener = make_opener()

    ver = args.ver.strip()
    if not ver:
        m = re.search(r"Q_A_Service_(W[\d.]+)", os.path.basename(zip_path))
        ver = m.group(1) if m else "W6.47"

    tag = args.tag.strip() or f"Q_A_Service_{ver}"
    zip_sha = sha256_file(zip_path)
    zip_mb = round(os.path.getsize(zip_path) / (1024.0 * 1024.0), 2)
    asset_name = os.path.basename(zip_path)

    title = args.title.strip() or f"Q_A Service {ver} — 纯净 19 种子库演绎问答内核与按需云端同步分发包"
    notes = (
        f"## Q_A Service `{ver}` 纯净内核运行分发包\n\n"
        f"- **发布资产**：`{asset_name}`（`{zip_mb} MB`）\n"
        f"- **`SHA-256`**：`{zip_sha}`\n"
        f"- **架构特性（纯净内核包 + 按需在线拉取本地化）**：\n"
        f"  1. 仅内置 `KRS_Base` 与 **19 个内核种子库**（`Bootstrap_KRS`、`Constant_KRS`、`Service_KRS`、`Context_KRS`、`Workshop_KRS`、`Assist_KRS`、`MaterialType_KRS`、`Filter_KRS`、`QuestionFlowMaintain_KRS`、`CategoryService_KRS`、`Math_KRS` 及 8 个知识库生命周期种子库）；\n"
        f"  2. 全部 **120 个动态扩展知识库**（含抽离为独立插件 DLL 的 `MapOverview_KRS` / `MapOverview_Base.dll` 与 `SolutionOverview_KRS` / `SolutionOverview_Base.dll`）托管于远端知识库中心 `https://github.com/AnYuanHost/Q_A_KRS`；\n"
        f"  3. 首次点击映射/解决方案概述或请求加载任意动态知识库时，自动从 `Q_A_KRS` 在线同步名录、下载对应每库最新 `.krs.zip` Release 包完成本地化与插件 DLL 热装载。\n\n"
        f"### 快速启动\n"
        f"解压后运行 `scripts\\start-all.cmd` 即可自动启动内核守护进程与 Web 控制台（`http://localhost:3789`）。\n"
    )

    rel_obj = ensure_github_release(
        opener,
        token,
        owner,
        repo,
        tag,
        title,
        notes,
        target_branch=args.target_branch,
    )
    existing_assets = list_all_release_assets(opener, token, owner, repo, rel_obj)
    dl_url = upload_release_asset(
        opener,
        token,
        owner,
        repo,
        rel_obj,
        zip_path,
        existing_assets,
        prune_other_assets=True,
    )
    log(
        f"[publish-service] SUCCESS: Published {owner}/{repo} Release tag={tag} "
        f"asset={asset_name} ({zip_mb} MB, sha256={zip_sha}) -> {dl_url}"
    )


def main():
    ap = argparse.ArgumentParser(description="Q_A KB Packager & GitHub Publisher v2.0")
    ap.add_argument("--log-file", default="", help="Optional UTF-8 log output file")
    sub = ap.add_subparsers(dest="cmd", required=True)

    p_sha = sub.add_parser("sync-local-sha")
    p_sha.add_argument("--data-root", default=os.path.join(ROOT, "KRS"))
    p_sha.set_defaults(func=cmd_sync_local_sha)

    p_all = sub.add_parser("publish-all")
    p_all.add_argument("--repo-url", default=DEFAULT_REPO_URL)
    p_all.add_argument("--data-root", default=os.path.join(ROOT, "KRS"))
    p_all.set_defaults(func=cmd_publish_all)

    p_one = sub.add_parser("publish-one")
    p_one.add_argument("--kb", required=True)
    p_one.add_argument("--repo-url", default=DEFAULT_REPO_URL)
    p_one.add_argument("--data-root", default=os.path.join(ROOT, "KRS"))
    p_one.add_argument("--tag", default="")
    p_one.set_defaults(func=cmd_publish_one)

    p_svc = sub.add_parser("publish-service")
    p_svc.add_argument("--zip", required=True, help="Path to dist/Q_A_Service_W*.zip")
    p_svc.add_argument("--ver", default="", help="Version label e.g. W6.47")
    p_svc.add_argument("--tag", default="", help="Release tag override")
    p_svc.add_argument("--title", default="", help="Release title override")
    p_svc.add_argument("--repo-url", default=DEFAULT_MAIN_REPO_URL)
    p_svc.add_argument("--target-branch", default="master")
    p_svc.set_defaults(func=cmd_publish_service)

    args = ap.parse_args()
    log_fh = None
    if args.log_file:
        os.makedirs(os.path.dirname(os.path.abspath(args.log_file)), exist_ok=True)
        log_fh = open(args.log_file, "w", encoding="utf-8")
        sys.stdout = log_fh
        sys.stderr = log_fh
    try:
        args.func(args)
    finally:
        if log_fh is not None:
            log_fh.flush()
            log_fh.close()


if __name__ == "__main__":
    main()
