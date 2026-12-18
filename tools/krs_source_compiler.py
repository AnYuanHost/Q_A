# -*- coding: utf-8 -*-
"""Lossless Q_A Intentionality Network Source Compiler (`objects.json` <-> `merged.txt`).

Enables `Q_A_KRS` Git repository (`src/<KBId>/objects/objects.json`) to store 100%
human-readable, auditable intentionality network source definitions without committing
binary `merged.txt` files to Git, while guaranteeing bit-identical deterministic
compilation back to `merged.txt` and `.krs.zip`.
"""
import argparse
import hashlib
import io
import json
import os
import struct
import zipfile

DET_ZIP_DT = (2026, 1, 1, 0, 0, 0)


def sha256_bytes(data):
    return hashlib.sha256(data).hexdigest()


def si_decode(b):
    r, base = 0, 1
    for i, x in enumerate(b):
        r += (x << ((len(b) - 1 - i) * 8)) + base - 1
        base <<= 8
    return r


def si_encode(n):
    mid = int(n)
    base = 256
    length = 1
    while mid >= base:
        mid = mid + 1 - base
        base <<= 8
        length += 1
    out = bytearray(length)
    for i in range(length):
        base >>= 8
        out[i] = (mid // base) & 0xFF
        mid %= base
    return bytes(out)


def _is_clean_printable_text(s):
    if not s:
        return False
    for ch in s:
        o = ord(ch)
        if o < 0x20 and ch not in ("\t", "\n", "\r"):
            return False
        if 0x7F <= o <= 0x9F or o == 0xFFFD:
            return False
    return True


def _encode_slot_material(q_int, raw_bytes):
    slot = {
        "q": int(q_int),
        "qHex": hex(int(q_int)),
    }
    low = int(q_int) & 0xFFFF
    # Prefer text representation only when round-trip is 100% byte-identical and human-readable
    if (
        len(raw_bytes) >= 2
        and raw_bytes.endswith(b"\x00")
        and b"\x00" not in raw_bytes[:-1]
        and low != 2
    ):
        body = raw_bytes[:-1]
        try:
            s_utf8 = body.decode("utf-8")
            if _is_clean_printable_text(s_utf8) and (s_utf8.encode("utf-8") + b"\x00") == raw_bytes:
                slot["kind"] = "utf8_z"
                slot["text"] = s_utf8
                return slot
        except UnicodeDecodeError:
            pass
        try:
            s_gbk = body.decode("gbk")
            if _is_clean_printable_text(s_gbk) and (s_gbk.encode("gbk") + b"\x00") == raw_bytes:
                slot["kind"] = "gbk_z"
                slot["text"] = s_gbk
                return slot
        except UnicodeDecodeError:
            pass

    slot["kind"] = "hex"
    slot["hex"] = raw_bytes.hex()
    if 1 <= len(raw_bytes) <= 4 and low != 4:
        cand_si = si_decode(raw_bytes)
        if si_encode(cand_si) == raw_bytes:
            slot["siHint"] = cand_si
            slot["siHintHex"] = hex(cand_si)
    return slot


def _decode_slot_material(slot):
    kind = slot.get("kind", "hex")
    if kind == "utf8_z":
        return slot["text"].encode("utf-8") + b"\x00"
    if kind == "gbk_z":
        return slot["text"].encode("gbk") + b"\x00"
    if kind == "hex":
        return bytes.fromhex(slot["hex"])
    raise ValueError(f"Unsupported slot kind: {kind}")


def decompile_merged_bytes(raw_bytes, kb_id="", isi_offset=""):
    n = len(raw_bytes)
    off = 0
    objects = []
    while off < n:
        if off + 4 > n:
            raise ValueError(f"Truncated record SI length at offset {off}")
        si_len = struct.unpack_from("<I", raw_bytes, off)[0]
        off += 4
        if si_len == 0 or si_len > 8 or off + si_len + 8 > n:
            raise ValueError(f"Invalid SI length {si_len} at offset {off - 4}")
        si_raw = raw_bytes[off : off + si_len]
        off += si_len
        si_val = si_decode(si_raw)

        cnt_len, pair_n = struct.unpack_from("<II", raw_bytes, off)
        off += 8
        if cnt_len != 4:
            raise ValueError(f"Unexpected pair count size {cnt_len} on SI {si_val}")

        slots = []
        show_name = ""
        for _ in range(pair_n):
            if off + 4 > n:
                raise ValueError(f"Truncated quality length on SI {si_val}")
            q_len = struct.unpack_from("<I", raw_bytes, off)[0]
            off += 4
            q_raw = raw_bytes[off : off + q_len]
            off += q_len
            q_val = si_decode(q_raw)

            m_len = struct.unpack_from("<I", raw_bytes, off)[0]
            off += 4
            m_raw = raw_bytes[off : off + m_len]
            off += m_len

            slot_obj = _encode_slot_material(q_val, m_raw)
            if si_encode(q_val) != q_raw:
                slot_obj["qRawHex"] = q_raw.hex()
            if (q_val & 0xFFFF) == 4 and slot_obj.get("text"):
                show_name = slot_obj["text"]
            slots.append(slot_obj)

        obj_entry = {
            "si": si_val,
            "siHex": hex(si_val),
            "showName": show_name,
            "slots": slots,
        }
        if si_encode(si_val) != si_raw:
            obj_entry["siRawHex"] = si_raw.hex()
        objects.append(obj_entry)

    doc = {
        "formatVersion": 1,
        "kbId": kb_id,
        "isiOffset": isi_offset,
        "objectCount": len(objects),
        "mergedSha256": sha256_bytes(raw_bytes),
        "objects": objects,
    }
    rebuilt = compile_objects_doc(doc)
    if rebuilt != raw_bytes:
        raise RuntimeError(
            f"Lossless round-trip check FAILED for {kb_id}: "
            f"orig={len(raw_bytes)}B ({sha256_bytes(raw_bytes)[:12]}) vs "
            f"rebuilt={len(rebuilt)}B ({sha256_bytes(rebuilt)[:12]})"
        )
    return doc


def compile_objects_doc(doc):
    parts = []
    for obj in doc.get("objects", []):
        si_raw = (
            bytes.fromhex(obj["siRawHex"])
            if "siRawHex" in obj
            else si_encode(int(obj["si"]))
        )
        slots = obj.get("slots", [])
        parts.append(struct.pack("<I", len(si_raw)))
        parts.append(si_raw)
        parts.append(struct.pack("<II", 4, len(slots)))
        for sl in slots:
            q_raw = (
                bytes.fromhex(sl["qRawHex"])
                if "qRawHex" in sl
                else si_encode(int(sl["q"]))
            )
            m_raw = _decode_slot_material(sl)
            parts.append(struct.pack("<I", len(q_raw)))
            parts.append(q_raw)
            parts.append(struct.pack("<I", len(m_raw)))
            parts.append(m_raw)
    out = b"".join(parts)
    exp_sha = doc.get("mergedSha256", "")
    if exp_sha and sha256_bytes(out) != exp_sha:
        raise RuntimeError(
            f"Compiled merged.txt SHA-256 mismatch for {doc.get('kbId')}: "
            f"got {sha256_bytes(out)} != expected {exp_sha}"
        )
    return out


def build_package_from_source_dir(src_kb_dir, out_dir, dll_binary_path=""):
    """Build `<KBId>-v<semver>-r<rev>.krs.zip` directly from a `Q_A_KRS/src/<KBId>/` source tree."""
    meta = json.load(open(os.path.join(src_kb_dir, "kb_source.json"), "r", encoding="utf-8"))
    kb_id = meta["kbId"]
    ver = meta.get("version", {})
    rev = int(ver.get("rev", 1))
    semver = ver.get("semver", "1.0.0")
    obj_doc = json.load(
        open(os.path.join(src_kb_dir, "objects", "objects.json"), "r", encoding="utf-8")
    )
    merged_bytes = compile_objects_doc(obj_doc)

    payload_items = [("krs/merged.txt", merged_bytes)]
    for top_fn in ("意向性对象手册.md", "branch_filters.txt", "README.md", "_version.txt", "kb_meta.json"):
        p = os.path.join(src_kb_dir, top_fn)
        if os.path.isfile(p):
            payload_items.append((f"krs/{top_fn}", open(p, "rb").read()))

    docs_dir = os.path.join(src_kb_dir, "docs")
    if os.path.isdir(docs_dir):
        for r, _, files in os.walk(docs_dir):
            for fn in sorted(files):
                full = os.path.join(r, fn)
                rel = os.path.relpath(full, docs_dir).replace("\\", "/")
                payload_items.append((f"krs/docs/{rel}", open(full, "rb").read()))

    sol_dir = os.path.join(src_kb_dir, "solutions")
    if os.path.isdir(sol_dir):
        for r, _, files in os.walk(sol_dir):
            for fn in sorted(files):
                if fn.endswith((".lan", ".pi")):
                    full = os.path.join(r, fn)
                    rel = os.path.relpath(full, sol_dir).replace("\\", "/")
                    payload_items.append((f"krs_solutions/{rel}", open(full, "rb").read()))

    if meta.get("hasDll") and dll_binary_path and os.path.isfile(dll_binary_path):
        payload_items.append(
            (f"bin/x64/Debug/{os.path.basename(dll_binary_path)}", open(dll_binary_path, "rb").read())
        )

    payload_items.sort(key=lambda x: x[0])
    krs_lines = [
        f"{arc_p[4:]}:{sha256_bytes(raw)}\n"
        for arc_p, raw in payload_items
        if arc_p.startswith("krs/")
    ]
    manifest_sha = sha256_bytes("".join(krs_lines).encode("utf-8"))

    pkg_manifest = {
        "packageFormatVersion": 2,
        "kbId": kb_id,
        "name": meta.get("name", kb_id),
        "anchoring": meta.get("anchoring", {}),
        "artifact": {
            "storageKind": "merged",
            "relativeEntry": "merged.txt",
            "hasDll": bool(meta.get("hasDll", False)),
            "dllPath": meta.get("dllPath", ""),
            "hasSolutions": bool(meta.get("hasSolutions", False)),
            "hasBranchFilters": bool(meta.get("hasBranchFilters", False)),
            "loadProfile": meta.get("loadProfile", "PureData"),
        },
        "dependencies": meta.get("dependencies", {}),
        "versionInfo": {"rev": rev, "semver": semver, "manifestSha256": manifest_sha},
        "evalProfile": meta.get("evalProfile", {}),
        "ownedSolutions": meta.get("ownedSolutions", []),
        "files": [
            {"path": p, "size": len(b), "sha256": sha256_bytes(b)}
            for p, b in payload_items
        ],
    }
    pkg_json_bytes = (json.dumps(pkg_manifest, ensure_ascii=False, indent=2) + "\n").encode("utf-8")

    os.makedirs(out_dir, exist_ok=True)
    asset_name = f"{kb_id}-v{semver}-r{rev}.krs.zip"
    zip_path = os.path.join(out_dir, asset_name)
    buf = io.BytesIO()
    with zipfile.ZipFile(buf, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=6) as zf:
        for arc_p, raw in [("kb_package.json", pkg_json_bytes)] + payload_items:
            zi = zipfile.ZipInfo(filename=arc_p, date_time=DET_ZIP_DT)
            zi.compress_type = zipfile.ZIP_DEFLATED
            zi.external_attr = 0o644 << 16
            zf.writestr(zi, raw)
    with open(zip_path, "wb") as f:
        f.write(buf.getvalue())
    return zip_path, manifest_sha, sha256_bytes(buf.getvalue())


def main():
    ap = argparse.ArgumentParser(description="Q_A KRS Lossless Intentionality Source Compiler")
    sub = ap.add_subparsers(dest="cmd", required=True)

    p_exp = sub.add_parser("export")
    p_exp.add_argument("--merged", required=True)
    p_exp.add_argument("--out", required=True)
    p_exp.add_argument("--kb", default="")
    p_exp.add_argument("--offset", default="")

    p_cmp = sub.add_parser("compile")
    p_cmp.add_argument("--in", dest="inp", required=True)
    p_cmp.add_argument("--out", required=True)

    p_ver = sub.add_parser("verify-all")
    p_ver.add_argument("--src-root", required=True)
    p_ver.add_argument("--krs-root", default="")

    p_pkg = sub.add_parser("build-package")
    p_pkg.add_argument("--src-kb", required=True)
    p_pkg.add_argument("--out-dir", required=True)
    p_pkg.add_argument("--dll", default="")

    args = ap.parse_args()
    if args.cmd == "export":
        raw = open(args.merged, "rb").read()
        doc = decompile_merged_bytes(raw, kb_id=args.kb, isi_offset=args.offset)
        os.makedirs(os.path.dirname(os.path.abspath(args.out)), exist_ok=True)
        with open(args.out, "wb") as f:
            f.write((json.dumps(doc, ensure_ascii=False, indent=2) + "\n").encode("utf-8"))
        print(f"[export] OK {args.kb or args.merged} -> {doc['objectCount']} objects ({doc['mergedSha256'][:12]})")
    elif args.cmd == "compile":
        doc = json.load(open(args.inp, "r", encoding="utf-8"))
        out_bytes = compile_objects_doc(doc)
        os.makedirs(os.path.dirname(os.path.abspath(args.out)), exist_ok=True)
        with open(args.out, "wb") as f:
            f.write(out_bytes)
        print(f"[compile] OK {args.inp} -> {len(out_bytes)} bytes ({sha256_bytes(out_bytes)[:12]})")
    elif args.cmd == "verify-all":
        cnt = 0
        for kb_id in sorted(os.listdir(args.src_root)):
            op = os.path.join(args.src_root, kb_id, "objects", "objects.json")
            if not os.path.isfile(op):
                continue
            doc = json.load(open(op, "r", encoding="utf-8"))
            rebuilt = compile_objects_doc(doc)
            if args.krs_root:
                mp = os.path.join(args.krs_root, kb_id, "merged.txt")
                if os.path.isfile(mp):
                    orig = open(mp, "rb").read()
                    if orig != rebuilt:
                        raise RuntimeError(f"Mismatch against {mp}")
            cnt += 1
        print(f"[verify-all] PASS: {cnt}/{cnt} KB objects.json compiled bit-identically!")
    elif args.cmd == "build-package":
        zp, msha, psha = build_package_from_source_dir(args.src_kb, args.out_dir, args.dll)
        print(f"[build-package] OK {zp} (pkgSha={psha[:12]}, manifestSha={msha[:12]})")


if __name__ == "__main__":
    main()
