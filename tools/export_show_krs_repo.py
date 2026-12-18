# -*- coding: utf-8 -*-
"""Export the complete Q_A_KRS v2.0 repository + all 120 per-KB .krs.zip Release packages
into `<ShowPkg>/Q_A_KRS/`, and configure `<ShowPkg>/KRS/Data/KB_Registry/` so `<ShowPkg>`
Both showcases 100% of Q_A + Q_A_KRS and works offline against `..\\..\\Q_A_KRS`.
"""
import argparse
import json
import os
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)

import kb_github_publisher as pub


def export_show_krs(workspace_root, pkg_root, repo_url=pub.DEFAULT_REPO_URL):
    workspace_root = os.path.abspath(workspace_root)
    pkg_root = os.path.abspath(pkg_root)
    src_data_root = os.path.join(workspace_root, "KRS")
    pkg_data_root = os.path.join(pkg_root, "KRS")
    qakrs_dir = os.path.join(pkg_root, "Q_A_KRS")
    releases_dir = os.path.join(qakrs_dir, "releases")

    if os.path.isdir(qakrs_dir):
        shutil.rmtree(qakrs_dir)
    os.makedirs(releases_dir, exist_ok=True)

    owner, repo = pub.parse_owner_repo(repo_url)
    cat_path = os.path.join(src_data_root, "Data", "KB_Registry", "kb_catalog.json")
    with open(cat_path, "r", encoding="utf-8") as f:
        cat = json.load(f)

    # 1. Standard specification & Kernel Plugin SDK + Tools
    std_doc = os.path.join(workspace_root, "Doc", "项目资料", "知识库包与远端同步发布标准.md")
    if os.path.isfile(std_doc):
        shutil.copy2(std_doc, os.path.join(qakrs_dir, "KB_PACKAGE_STANDARD.md"))
    pub.stage_krs_repo_sdk_and_tools(workspace_root, qakrs_dir)

    spec_texts = pub.build_tools_spec_index(workspace_root)
    entries = cat.get("entries", [])
    seeds = [e for e in entries if e.get("isSeed")]
    dyns = [e for e in entries if not e.get("isSeed")]

    remote_entries = []
    hcpp_cnt = 0
    docs_cnt = 0

    for e in entries:
        kid = e["kbId"]
        pkg_kb_dir = os.path.join(pkg_data_root, kid)
        if e.get("isSeed"):
            e["autoMount"] = True
            e.setdefault("artifact", {})["isLocalized"] = True
            if os.path.isdir(pkg_kb_dir):
                sha = pub.compute_dir_manifest_sha256(pkg_kb_dir)
                if sha:
                    e.setdefault("versionInfo", {})["manifestSha256"] = sha
            continue

        # Ensure docs inside packaged KRS/<KBId>/docs match source
        if os.path.isdir(pkg_kb_dir):
            pub.sync_local_kb_docs(workspace_root, pkg_data_root, kid)

        vi = e.setdefault("versionInfo", {})
        rev = int(vi.get("rev", 1))
        semver = vi.get("semver", "1.0.0")
        kb_tag = pub.per_kb_release_tag(kid, semver, rev)

        # Build deterministic `<KBId>-v<semver>-r<rev>.krs.zip` into `Q_A_KRS/releases/`
        zip_path, asset_name, pkg_sha, manifest_sha = pub.build_kb_release_zip(
            workspace_root, pkg_data_root, e, releases_dir
        )

        # Stage v2.0 `Q_A_KRS/src/<KBId>/` (objects.json, docs/, solutions/, spec/, h.cpp/)
        has_hcpp, has_docs = pub.stage_kb_source_tree(
            workspace_root,
            pkg_data_root,
            e,
            os.path.join(qakrs_dir, "src", kid),
            spec_texts,
        )
        if has_hcpp:
            hcpp_cnt += 1
        if has_docs:
            docs_cnt += 1

        dl_url = f"https://github.com/{owner}/{repo}/releases/download/{kb_tag}/{asset_name}"
        rem_e = pub.make_remote_entry(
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

        # Update packaged local kb_catalog.json entry so all 140 KBs are pre-localized & mounted
        e["autoMount"] = True
        e.setdefault("artifact", {})["isLocalized"] = True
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
    pub.write_utf8_nobom(
        os.path.join(qakrs_dir, "kb_catalog.remote.json"),
        json.dumps(remote_catalog, ensure_ascii=False, indent=2) + "\n",
    )

    readme_text = pub.generate_remote_readme(remote_entries, owner, repo)
    dyn_total = len(remote_entries)
    extra_showcase_note = (
        "\n## 本地全景展示包（`dist/Show/Q_A_KRS`）说明\n\n"
        f"- **`src/<KBId>/`**：完整收录全部 {dyn_total} 个动态知识库的无损意向性对象源码（`objects/objects.json`）、C++ 插件源码与构建工程（`h.cpp/`）、随库手册与设计文档（`docs/`）及解决方案脚本（`solutions/`）。\n"
        f"- **`releases/<KBId>-v<semver>-r<rev>.krs.zip`**：完整收录全部 {dyn_total} 个动态知识库独立编译打包好的最新版本 Release 知识库包，同时作为 `Show` 包内置离线同步源（`serverEndpoint = ..\\..\\Q_A_KRS`），在无外网环境下亦可直接演示动态卸载、版本检测与本地化热重装全链路。\n"
        "- **`sdk/` & `tools/`**：内核 21 个模块公共 C++ 头文件 SDK、第三方 `imgui` 依赖及无损源码编译器 `krs_source_compiler.py`。\n"
    )
    pub.write_utf8_nobom(
        os.path.join(qakrs_dir, "README.md"),
        readme_text + extra_showcase_note,
    )

    # Write packaged full 139-entry kb_catalog.json & dual-channel kb_sync_route.json
    pkg_reg_dir = os.path.join(pkg_data_root, "Data", "KB_Registry")
    os.makedirs(pkg_reg_dir, exist_ok=True)
    cat["packageEdition"] = "show-all"
    pub.write_utf8_nobom(
        os.path.join(pkg_reg_dir, "kb_catalog.json"),
        json.dumps(cat, ensure_ascii=False, indent=2) + "\n",
    )

    sync_route = {
        "primaryChannel": "git",
        "fallbackChannel": "server",
        "gitEnabled": True,
        "gitRepoUrl": repo_url,
        "gitBranch": "main",
        "gitRosterPath": "kb_catalog.remote.json",
        "gitPackagesPrefix": "packages",
        "serverEnabled": True,
        "serverEndpoint": "..\\..\\Q_A_KRS",
        "serverProtocol": "exchange",
        "serverRosterPath": "kb_catalog.remote.json",
        "serverPackagesPrefix": "releases",
    }
    pub.write_utf8_nobom(
        os.path.join(pkg_reg_dir, "kb_sync_route.json"),
        json.dumps(sync_route, ensure_ascii=False, indent=2) + "\n",
    )

    print(
        f"  + Q_A_KRS exported: {len(seeds)} seeds + {len(dyns)} dynamic KBs "
        f"({hcpp_cnt} with h.cpp/, {docs_cnt} with docs/, {len(remote_entries)} releases/*.krs.zip)"
    )


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", default=os.path.dirname(HERE))
    ap.add_argument("--pkg", required=True)
    ap.add_argument("--repo-url", default=pub.DEFAULT_REPO_URL)
    args = ap.parse_args()
    export_show_krs(args.root, args.pkg, args.repo_url)


if __name__ == "__main__":
    main()
