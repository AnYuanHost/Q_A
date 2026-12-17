# -*- coding: utf-8 -*-
"""Q_A Knowledge Base Packager & GitHub Dual-Carrier Publisher.

Implements the Q_A Knowledge Base Package & Dual-End Sync Standard (v1.0):
  1. Direct Source Code Publication -> Git branch `main` (`src/<KBId>/` + `kb_catalog.remote.json`)
  2. Compiled & Packaged KB Bundle  -> GitHub Releases (`<KBId>-v<semver>-r<rev>.krs.zip`)

Subcommands:
  python -X utf8 tools/kb_github_publisher.py sync-local-sha
  python -X utf8 tools/kb_github_publisher.py publish-all [--tag kb-bundle-v1.0.0]
  python -X utf8 tools/kb_github_publisher.py publish-one --kb <KBId> [--repo-url ...] [--data-root ...]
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
import time
import urllib.error
import urllib.parse
import urllib.request
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
DEFAULT_REPO_URL = "https://github.com/AnYuanHost/Q_A_KRS.git"
DEFAULT_BUNDLE_TAG = "kb-bundle-v1.0.0"
DET_ZIP_DT = (2026, 1, 1, 0, 0, 0)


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
        dirs[:] = [d for d in dirs if d != ".git"]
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


# -----------------------------------------------------------------------------
# Bijective-256 TLV merged.txt parser (safe for zero-length elements & all SIs)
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
    """Extract sorted list of archived solution root names (0x27 + 0x04 ShowStream) from merged.txt."""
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


def gh_api_json(opener, token, method, url, payload=None, extra_headers=None, retries=3):
    body = json.dumps(payload).encode("utf-8") if payload is not None else None
    headers = {
        "Authorization": f"Bearer {token}",
        "Accept": "application/vnd.github+json",
        "User-Agent": "Q_A_KRS_Publisher/1.0",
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
            with opener.open(req, timeout=45) as resp:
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
            last_err = f"HTTP {e.code}: {err_body}"
        except Exception as e:
            last_err = str(e)
        time.sleep(1.2 * (attempt + 1))
    raise RuntimeError(f"GitHub API {method} {url} failed after {retries} retries: {last_err}")


def ensure_github_release(opener, token, owner, repo, tag, title, notes):
    api_base = f"https://api.github.com/repos/{owner}/{repo}"
    try:
        rel = gh_api_json(opener, token, "GET", f"{api_base}/releases/tags/{urllib.parse.quote(tag)}")
        if rel and rel.get("id"):
            return rel
    except RuntimeError as e:
        if "HTTP 404" not in str(e):
            raise
    return gh_api_json(
        opener,
        token,
        "POST",
        f"{api_base}/releases",
        payload={
            "tag_name": tag,
            "target_commitish": "main",
            "name": title,
            "body": notes,
            "draft": False,
            "prerelease": False,
        },
    )


def list_all_release_assets(opener, token, owner, repo, release_id):
    api_base = f"https://api.github.com/repos/{owner}/{repo}"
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


def upload_release_asset(opener, token, owner, repo, release_obj, asset_path, existing_assets_by_name):
    asset_name = os.path.basename(asset_path)
    data = open(asset_path, "rb").read()
    data_sha = sha256_bytes(data)
    # Delete existing asset if digest/size differs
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
        "User-Agent": "Q_A_KRS_Publisher/1.0",
    }
    last_err = None
    for attempt in range(4):
        req = urllib.request.Request(up_url, data=data, headers=headers, method="POST")
        try:
            with opener.open(req, timeout=120) as resp:
                res = json.loads(resp.read().decode("utf-8"))
                return res.get("browser_download_url")
        except Exception as e:
            last_err = str(e)
            time.sleep(1.5 * (attempt + 1))
    raise RuntimeError(f"Failed uploading asset {asset_name}: {last_err}")


# -----------------------------------------------------------------------------
# Spec/Generator Discovery & Source / Package Builder
# -----------------------------------------------------------------------------
def build_tools_spec_index(workspace_root):
    """Map KBId -> list of generator / spec files in tools/ that mention it."""
    tools_dir = os.path.join(workspace_root, "tools")
    idx = {}
    if not os.path.isdir(tools_dir):
        return idx
    candidates = (
        glob.glob(os.path.join(tools_dir, "*spec*.json"))
        + glob.glob(os.path.join(tools_dir, "*_gen.py"))
        + glob.glob(os.path.join(tools_dir, "mk_*_krs.py"))
        + glob.glob(os.path.join(tools_dir, "map_overview_*.py"))
    )
    file_texts = []
    for p in sorted(set(candidates)):
        bn = os.path.basename(p)
        if bn.startswith("_"):
            continue
        try:
            txt = open(p, "r", encoding="utf-8", errors="ignore").read()
            file_texts.append((p, txt))
        except OSError:
            pass
    return file_texts


def find_specs_for_kb(kb_id, file_texts):
    hits = []
    needle = f'"{kb_id}"'
    needle2 = f"'{kb_id}'"
    for p, txt in file_texts:
        if needle in txt or needle2 in txt or f"/{kb_id}" in txt or f"\\{kb_id}" in txt:
            hits.append(p)
    return hits


def resolve_dll_binary_and_project(workspace_root, data_root, dll_rel_path):
    """Locate compiled <Name>.dll and C++ project source folder <Name>/."""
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


def collect_owned_solutions(data_root, kb_id):
    """Return (roots, local_sol_files, global_sol_files) for KBId.
    local_sol_files: dict rel_under_solutions -> abs_path (from KRS/<KBId>/solutions/)
    global_sol_files: dict rel_under_krs_solutions -> abs_path (from KRS/Data/KRS_Solution/)
    """
    kb_dir = os.path.join(data_root, kb_id)
    mp = os.path.join(kb_dir, "merged.txt")
    roots = extract_archived_solution_roots(mp)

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
    all_stems = set(roots) | {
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


def stage_kb_source_tree(workspace_root, data_root, entry, dst_src_kb_dir, spec_texts):
    """Populate `src/<KBId>/` in the Q_A_KRS Git working tree (`代码直接发布`)."""
    if os.path.isdir(dst_src_kb_dir):
        shutil.rmtree(dst_src_kb_dir)
    os.makedirs(dst_src_kb_dir, exist_ok=True)

    kb_id = entry["kbId"]
    kb_dir = os.path.join(data_root, kb_id)
    art = entry.get("artifact", {})

    # 1. Manual & branch_filters.txt & custom source files inside KRS/<KBId>/src (if developer placed any)
    for doc_fn in ("意向性对象手册.md", "branch_filters.txt", "README.md"):
        sp = os.path.join(kb_dir, doc_fn)
        if os.path.isfile(sp):
            shutil.copy2(sp, os.path.join(dst_src_kb_dir, doc_fn))

    for custom_sub in ("spec", "src"):
        custom_src = os.path.join(kb_dir, custom_sub)
        if os.path.isdir(custom_src):
            for r, _, files in os.walk(custom_src):
                for fn in sorted(files):
                    full = os.path.join(r, fn)
                    rel = os.path.relpath(full, custom_src)
                    out_p = os.path.join(dst_src_kb_dir, "spec", rel)
                    os.makedirs(os.path.dirname(out_p), exist_ok=True)
                    shutil.copy2(full, out_p)

    # 2. Owned .lan / .pi solutions
    owned_stems, local_sols, global_sols = collect_owned_solutions(data_root, kb_id)
    merged_sols = dict(global_sols)
    merged_sols.update(local_sols)
    for rel, full in sorted(merged_sols.items()):
        out_p = os.path.join(dst_src_kb_dir, "solutions", rel.replace("/", os.sep))
        os.makedirs(os.path.dirname(out_p), exist_ok=True)
        shutil.copy2(full, out_p)

    # 3. Declarative .spec.json & generator scripts
    spec_hits = find_specs_for_kb(kb_id, spec_texts)
    copied_specs = []
    for sp in spec_hits[:6]:
        bn = os.path.basename(sp)
        out_p = os.path.join(dst_src_kb_dir, "spec", bn)
        os.makedirs(os.path.dirname(out_p), exist_ok=True)
        shutil.copy2(sp, out_p)
        copied_specs.append(f"spec/{bn}")

    # 4. C++ Plugin Project source code (when hasDll == True)
    cpp_proj_recorded = None
    if art.get("hasDll"):
        _, proj_dir = resolve_dll_binary_and_project(
            workspace_root, data_root, art.get("dllPath", "")
        )
        if proj_dir and os.path.isdir(proj_dir):
            proj_name = os.path.basename(proj_dir)
            cpp_proj_recorded = proj_name
            dst_proj = os.path.join(dst_src_kb_dir, "cpp", proj_name)
            for r, dirs, files in os.walk(proj_dir):
                dirs[:] = [
                    d
                    for d in dirs
                    if d.lower() not in ("x64", "debug", "release", ".vs", "obj", "bin")
                ]
                for fn in sorted(files):
                    if fn.endswith((".h", ".hpp", ".c", ".cpp", ".vcxproj", ".vcxproj.filters", ".md")):
                        full = os.path.join(r, fn)
                        rel = os.path.relpath(full, proj_dir)
                        out_p = os.path.join(dst_proj, rel)
                        os.makedirs(os.path.dirname(out_p), exist_ok=True)
                        shutil.copy2(full, out_p)

    # 5. kb_source.json source manifest
    kb_source_manifest = {
        "sourceFormatVersion": 1,
        "kbId": kb_id,
        "name": entry.get("name", kb_id),
        "anchoring": entry.get("anchoring", {}),
        "dependencies": entry.get("dependencies", {}),
        "loadProfile": art.get("loadProfile", "PureData"),
        "hasDll": bool(art.get("hasDll", False)),
        "cppPluginProject": cpp_proj_recorded or "",
        "hasSolutions": bool(art.get("hasSolutions", False)),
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


def build_kb_release_zip(workspace_root, data_root, entry, out_zip_dir):
    """Build deterministic `<KBId>-v<semver>-r<rev>.krs.zip` Release package (`知识库包发布为Release`).
    Returns (zip_path, asset_name, package_sha256, manifest_sha256).
    """
    kb_id = entry["kbId"]
    kb_dir = os.path.join(data_root, kb_id)
    if not os.path.isfile(os.path.join(kb_dir, "merged.txt")):
        raise FileNotFoundError(f"Missing merged.txt in {kb_dir}")

    vinfo = entry.get("versionInfo", {})
    rev = int(vinfo.get("rev", 1))
    semver = vinfo.get("semver", "1.0.0")
    asset_name = f"{kb_id}-v{semver}-r{rev}.krs.zip"
    os.makedirs(out_zip_dir, exist_ok=True)
    zip_path = os.path.join(out_zip_dir, asset_name)

    manifest_sha = compute_dir_manifest_sha256(kb_dir)
    art = entry.get("artifact", {})
    owned_stems, _, global_sols = collect_owned_solutions(data_root, kb_id)

    # Collect archive payload entries: list of (arc_posix_path, raw_bytes)
    payload_items = []

    # 1. krs/ (exact runtime files of KRS/<KBId>/, skipping top-level <digits>.txt & .git)
    abs_top = os.path.abspath(kb_dir)
    for root, dirs, files in os.walk(kb_dir):
        dirs[:] = [d for d in dirs if d != ".git"]
        is_top = os.path.abspath(root) == abs_top
        for fn in files:
            if is_top and fn.endswith(".txt") and fn[:-4].isdigit():
                continue
            full = os.path.join(root, fn)
            rel = os.path.relpath(full, kb_dir).replace("\\", "/")
            payload_items.append((f"krs/{rel}", open(full, "rb").read()))

    # Verify krs/ files match compute_dir_manifest_sha256 if custom `src/` dir was present
    krs_lines = []
    for arc_p, raw in sorted(payload_items, key=lambda x: x[0]):
        if arc_p.startswith("krs/"):
            sub_rel = arc_p[4:]
            krs_lines.append(f"{sub_rel}:{sha256_bytes(raw)}\n")
    manifest_sha = sha256_bytes("".join(krs_lines).encode("utf-8"))

    # 2. krs_solutions/ (owned global scripts for KRS/Data/KRS_Solution/)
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
        "packageFormatVersion": 1,
        "kbId": kb_id,
        "name": entry.get("name", kb_id),
        "anchoring": entry.get("anchoring", {}),
        "artifact": {
            "storageKind": art.get("storageKind", "merged"),
            "relativeEntry": art.get("relativeEntry", "merged.txt"),
            "hasDll": bool(art.get("hasDll", False)),
            "dllPath": art.get("dllPath", ""),
            "hasSolutions": bool(art.get("hasSolutions", False)),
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


def make_remote_entry(entry, release_tag, asset_name, asset_url, pkg_sha, manifest_sha):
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
    vi["originChannel"] = "github"
    return re_copy


def generate_remote_readme(remote_entries, owner, repo):
    total = len(remote_entries)
    dll_cnt = sum(1 for e in remote_entries if e.get("artifact", {}).get("hasDll"))
    sol_cnt = sum(1 for e in remote_entries if e.get("artifact", {}).get("hasSolutions"))
    dbg_cnt = sum(1 for e in remote_entries if e["kbId"].endswith("_Debug_KRS"))

    lines = [
        f"# {repo} — Q_A 平台远端动态知识库注册中心与源码仓库",
        "",
        "本仓库遵循 **《Q_A 知识库包与 GitHub / 服务器端同步发布标准（v1.0）》**（详见 [`KB_PACKAGE_STANDARD.md`](./KB_PACKAGE_STANDARD.md)），采用 **「源码直接入仓、编译态知识库包发布为 GitHub Release、主名录统一索引」** 的双载体架构：",
        "",
        f"- **远端主名录**：[`kb_catalog.remote.json`](./kb_catalog.remote.json)（共 **{total}** 个可动态加载知识库：含 **{total - dbg_cnt}** 个领域/服务/界面/范式知识库与 **{dbg_cnt}** 个配套调试知识库；其中 **{dll_cnt}** 个含 C++ 插件 DLL、**{sol_cnt}** 个含归档解决方案）",
        "- **直接发布的知识库源码**：[`src/<KBId>/`](./src/)（含 `kb_source.json`、`意向性对象手册.md`、`.lan`/`.pi` 解决方案脚本、声明式建库规范 `spec/` 及 C++ 插件工程源码 `cpp/`）",
        f"- **编译打包好的知识库包（`.krs.zip`）**：发布于 [**GitHub Releases**](https://github.com/{owner}/{repo}/releases)，供 `KBComm_KRS` / `KBSync_KRS` / `KBLoadFlow_KRS` / `KBVersion_KRS` 按需同步、双重 SHA-256 校验与动态热装载",
        "",
        "## 已发布动态知识库清单",
        "",
        "| # | 知识库 ID (`kbId`) | 中文名称 | 锚定 `entry` | 段基址 | 装载档位 | 版本 (`semver` / `rev`) | 源码目录 | Release 包 |",
        "| :---: | :--- | :--- | :---: | :---: | :---: | :---: | :--- | :--- |",
    ]
    for idx, e in enumerate(remote_entries, 1):
        kid = e["kbId"]
        nm = e.get("name", kid)
        anc = e.get("anchoring", {})
        art = e.get("artifact", {})
        vi = e.get("versionInfo", {})
        r_url = vi.get("releaseAssetUrl", "")
        r_name = vi.get("releaseAssetName", "")
        pkg_link = f"[`{r_name}`]({r_url})" if r_url else f"`{r_name}`"
        lines.append(
            f"| {idx} | `{kid}` | {nm} | `{anc.get('anchorUid')}` | `{anc.get('isiOffset')}` "
            f"| `{art.get('loadProfile')}` | `v{vi.get('semver')}` (`r{vi.get('rev')}`) "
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

    subprocess.run(
        ["git", "config", "core.autocrlf", "false"],
        cwd=work_dir,
        stdin=subprocess.DEVNULL,
        capture_output=True,
        text=True,
        check=True,
    )
    subprocess.run(
        ["git", "config", "user.name", "AnYuanHost"],
        cwd=work_dir,
        stdin=subprocess.DEVNULL,
        capture_output=True,
        text=True,
        check=True,
    )
    subprocess.run(
        ["git", "config", "user.email", "AnYuanHost@users.noreply.github.com"],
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
        kb_dir = os.path.join(data_root, e["kbId"])
        if os.path.isdir(kb_dir):
            sha = compute_dir_manifest_sha256(kb_dir)
            if sha and e.setdefault("versionInfo", {}).get("manifestSha256") != sha:
                e["versionInfo"]["manifestSha256"] = sha
                changed += 1
    write_utf8_nobom(cat_path, json.dumps(cat, ensure_ascii=False, indent=2) + "\n")
    log(f"[sync-local-sha] Updated manifestSha256 on {changed} entries in {cat_path}")


def cmd_publish_all(args):
    data_root = os.path.abspath(args.data_root)
    repo_url = args.repo_url
    tag = args.tag
    owner, repo = parse_owner_repo(repo_url)
    token = get_github_token()
    opener = make_opener()

    cat_path = os.path.join(data_root, "Data", "KB_Registry", "kb_catalog.json")
    cat = json.load(open(cat_path, "r", encoding="utf-8"))

    # First ensure all local manifestSha256 values are fresh
    for e in cat.get("entries", []):
        kb_dir = os.path.join(data_root, e["kbId"])
        if os.path.isdir(kb_dir):
            sha = compute_dir_manifest_sha256(kb_dir)
            if sha:
                e.setdefault("versionInfo", {})["manifestSha256"] = sha

    dyns = [e for e in cat.get("entries", []) if not e.get("isSeed")]
    log(f"[publish-all] Preparing {len(dyns)} dynamically loadable KBs for {owner}/{repo} (tag={tag})...")

    spec_texts = build_tools_spec_index(ROOT)
    work_dir = prepare_git_worktree(repo_url)
    pkg_out_dir = os.path.join(
        tempfile.gettempdir(), f"qa_krs_pub_pkgs_{os.getpid()}"
    )
    if os.path.isdir(pkg_out_dir):
        shutil.rmtree(pkg_out_dir, ignore_errors=True)
    os.makedirs(pkg_out_dir, exist_ok=True)

    try:
        # Copy KB_PACKAGE_STANDARD.md
        std_doc = os.path.join(ROOT, "Doc", "项目资料", "知识库包与远端同步发布标准.md")
        if os.path.isfile(std_doc):
            shutil.copy2(std_doc, os.path.join(work_dir, "KB_PACKAGE_STANDARD.md"))

        remote_entries = []
        built_assets = []  # (kb_id, zip_path, asset_name, pkg_sha, manifest_sha)

        for e in dyns:
            kid = e["kbId"]
            stage_kb_source_tree(
                ROOT, data_root, e, os.path.join(work_dir, "src", kid), spec_texts
            )
            zip_path, asset_name, pkg_sha, manifest_sha = build_kb_release_zip(
                ROOT, data_root, e, pkg_out_dir
            )
            dl_url = f"https://github.com/{owner}/{repo}/releases/download/{tag}/{asset_name}"
            rem_e = make_remote_entry(e, tag, asset_name, dl_url, pkg_sha, manifest_sha)
            remote_entries.append(rem_e)
            built_assets.append((kid, zip_path, asset_name, dl_url, pkg_sha, manifest_sha))

            # Update local catalog metadata
            vi = e.setdefault("versionInfo", {})
            vi["manifestSha256"] = manifest_sha
            vi["packageSha256"] = pkg_sha
            vi["releaseTag"] = tag
            vi["releaseAssetName"] = asset_name
            vi["releaseAssetUrl"] = dl_url
            vi["sourcePath"] = f"src/{kid}"

        remote_catalog = {
            "schemaVersion": 1,
            "repository": f"https://github.com/{owner}/{repo}",
            "packageStandardVersion": "1.0",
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

        log(f"[publish-all] Committing & pushing {len(dyns)} KB source trees + kb_catalog.remote.json to {repo_url}...")
        pushed = commit_and_push_worktree(
            work_dir,
            f"Publish {len(dyns)} Q_A dynamic knowledge base sources & remote catalog ({tag})",
        )
        log(f"[publish-all] Git push done (changed={pushed}). Ensuring GitHub Release {tag}...")

        rel_obj = ensure_github_release(
            opener,
            token,
            owner,
            repo,
            tag,
            f"Q_A Dynamic Knowledge Base Packages ({tag})",
            f"Compiled `.krs.zip` packages for all {len(dyns)} dynamically loadable Q_A knowledge bases (Package Standard v1.0).",
        )
        existing_by_name = list_all_release_assets(
            opener, token, owner, repo, rel_obj["id"]
        )
        log(
            f"[publish-all] Uploading {len(built_assets)} .krs.zip Release assets to Release id={rel_obj['id']} "
            f"(already present={len(existing_by_name)})..."
        )

        def _upload_one(item):
            kid, zpath, aname, _, _, _ = item
            t_op = make_opener()
            url = upload_release_asset(
                t_op, token, owner, repo, rel_obj, zpath, existing_by_name
            )
            return kid, aname, url

        uploaded = 0
        with concurrent.futures.ThreadPoolExecutor(max_workers=6) as pool:
            futs = [pool.submit(_upload_one, it) for it in built_assets]
            for fut in concurrent.futures.as_completed(futs):
                kid, aname, url = fut.result()
                uploaded += 1
                if uploaded % 10 == 0 or uploaded == len(built_assets):
                    log(f"  [{uploaded}/{len(built_assets)}] Uploaded {aname} -> {url}")

        # Persist updated local kb_catalog.json
        write_utf8_nobom(cat_path, json.dumps(cat, ensure_ascii=False, indent=2) + "\n")
        log(f"[publish-all] SUCCESS: Published {len(dyns)} KB source trees + {uploaded} Release assets!")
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
    tag = args.tag or f"kb-{kb_id}-v{semver}-r{rev}"

    kb_local_dir = os.path.join(data_root, kb_id)
    has_embedded_spec = os.path.isdir(os.path.join(kb_local_dir, "spec")) or os.path.isdir(
        os.path.join(kb_local_dir, "src")
    )
    spec_texts = {} if has_embedded_spec else build_tools_spec_index(ROOT)
    work_dir = prepare_git_worktree(repo_url, sparse_kb_id=kb_id)
    pkg_out_dir = os.path.join(
        tempfile.gettempdir(), f"qa_krs_pub_one_{os.getpid()}_{kb_id}"
    )
    if os.path.isdir(pkg_out_dir):
        shutil.rmtree(pkg_out_dir, ignore_errors=True)
    os.makedirs(pkg_out_dir, exist_ok=True)

    try:
        stage_kb_source_tree(
            ROOT, data_root, entry, os.path.join(work_dir, "src", kb_id), spec_texts
        )
        zip_path, asset_name, pkg_sha, manifest_sha = build_kb_release_zip(
            ROOT, data_root, entry, pkg_out_dir
        )
        dl_url = f"https://github.com/{owner}/{repo}/releases/download/{tag}/{asset_name}"
        rem_e = make_remote_entry(entry, tag, asset_name, dl_url, pkg_sha, manifest_sha)

        rem_cat_path = os.path.join(work_dir, "kb_catalog.remote.json")
        if os.path.isfile(rem_cat_path):
            rem_cat = json.load(open(rem_cat_path, "r", encoding="utf-8"))
        else:
            rem_cat = {
                "schemaVersion": 1,
                "repository": f"https://github.com/{owner}/{repo}",
                "packageStandardVersion": "1.0",
                "entries": [],
            }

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
            work_dir, f"Publish {kb_id} v{semver} (r{rev}) source & catalog entry"
        )

        rel_obj = ensure_github_release(
            opener,
            token,
            owner,
            repo,
            tag,
            f"{kb_id} v{semver} (rev {rev})",
            f"Compiled Q_A Knowledge Base Release Package `{asset_name}` (`manifestSha256={manifest_sha}`, `packageSha256={pkg_sha}`).",
        )
        existing_by_name = list_all_release_assets(
            opener, token, owner, repo, rel_obj["id"]
        )
        actual_url = upload_release_asset(
            opener, token, owner, repo, rel_obj, zip_path, existing_by_name
        )

        vi["manifestSha256"] = manifest_sha
        vi["packageSha256"] = pkg_sha
        vi["releaseTag"] = tag
        vi["releaseAssetName"] = asset_name
        vi["releaseAssetUrl"] = actual_url or dl_url
        vi["sourcePath"] = f"src/{kb_id}"
        write_utf8_nobom(cat_path, json.dumps(cat, ensure_ascii=False, indent=2) + "\n")
        log(f"[publish-one] SUCCESS: {kb_id} v{semver} (r{rev}) -> {actual_url or dl_url}")
    finally:
        shutil.rmtree(work_dir, ignore_errors=True)
        shutil.rmtree(pkg_out_dir, ignore_errors=True)


def main():
    ap = argparse.ArgumentParser(description="Q_A KB Packager & GitHub Publisher")
    ap.add_argument("--log-file", default="", help="Optional UTF-8 log output file for headless callers")
    sub = ap.add_subparsers(dest="cmd", required=True)

    p_sha = sub.add_parser("sync-local-sha")
    p_sha.add_argument("--data-root", default=os.path.join(ROOT, "KRS"))
    p_sha.set_defaults(func=cmd_sync_local_sha)

    p_all = sub.add_parser("publish-all")
    p_all.add_argument("--repo-url", default=DEFAULT_REPO_URL)
    p_all.add_argument("--data-root", default=os.path.join(ROOT, "KRS"))
    p_all.add_argument("--tag", default=DEFAULT_BUNDLE_TAG)
    p_all.set_defaults(func=cmd_publish_all)

    p_one = sub.add_parser("publish-one")
    p_one.add_argument("--kb", required=True)
    p_one.add_argument("--repo-url", default=DEFAULT_REPO_URL)
    p_one.add_argument("--data-root", default=os.path.join(ROOT, "KRS"))
    p_one.add_argument("--tag", default="")
    p_one.set_defaults(func=cmd_publish_one)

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
