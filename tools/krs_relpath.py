# -*- coding: utf-8 -*-
"""把内核知识库登记链中的插件地址实例（文件夹 / DLL）由仓库绝对路径改写为
相对运行目录的路径（..\\..\\KRS\\<库>、..\\..\\x64\\Debug\\<X>.dll）。

背景：各插件生成器曾硬编码 D:\\AGI\\Q_A\\AI0001\\Q_A\\...，导致 dist 包与沙盒副本
实际读写仓库本体的 KRS、加载仓库 DLL，不是自包含布局。内核进程 cwd 自锚定在
x64\\<Config>（两级深），..\\..\\ 即仓库/包根。

对象文件格式：元素序列 [u32 len][bytes]；首元素为序偶数 N，其后 2N 个元素
依次为 {质性, 质料}。本脚本只替换以绝对前缀开头的质料元素并重写其长度。

用法：python tools/krs_relpath.py <KRS_Base 目录> [--dry]
"""
import os
import struct
import sys

PREFIX = b"D:\\AGI\\Q_A\\AI0001\\Q_A\\"
RELROOT = b"..\\..\\"


def parse(buf):
    elems, pos = [], 0
    while pos + 4 <= len(buf):
        (n,) = struct.unpack_from("<I", buf, pos)
        pos += 4
        elems.append(buf[pos:pos + n])
        pos += n
    if pos != len(buf):
        raise ValueError("trailing bytes / malformed object")
    return elems


def build(elems):
    return b"".join(struct.pack("<I", len(e)) + e for e in elems)


def rewrite(path, dry):
    buf = open(path, "rb").read()
    try:
        elems = parse(buf)
    except ValueError:
        return None
    changed = []
    for i, e in enumerate(elems):
        if e.startswith(PREFIX):
            ne = RELROOT + e[len(PREFIX):]
            changed.append((e.rstrip(b"\0").decode("latin1"), ne.rstrip(b"\0").decode("latin1")))
            elems[i] = ne
    if changed and not dry:
        out = build(elems)
        assert parse(out) == elems
        open(path, "wb").write(out)
    return changed


def main():
    root = sys.argv[1]
    dry = "--dry" in sys.argv
    total = 0
    for name in sorted(os.listdir(root), key=lambda s: (len(s), s)):
        if not name.endswith(".txt"):
            continue
        ch = rewrite(os.path.join(root, name), dry)
        for a, b in ch or []:
            total += 1
            print(f"{name}: {a}  ->  {b}")
    print(("[dry] " if dry else "") + f"{total} path element(s) rewritten")


if __name__ == "__main__":
    main()
