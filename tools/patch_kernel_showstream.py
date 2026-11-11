# -*- coding: utf-8 -*-
"""内核库 ShowStream 离线补丁：KRS/KRS_Base/<si>.txt 追加显示名槽。

内核库无 CoreKRS 字典登记项，kb.obj.* 服务映射按设计不可写它；
内核对象落盘为单文件元素流，本脚本直接向文件尾追加
{ShowStream 质性(ff 05), GBK 名流} 序偶并更新对数。

【必须在 daemon 停止时运行】——运行中的内核内存态不读盘，
且若先写内存后落盘可能覆盖。流程：停 daemon → 本脚本 → 起 daemon。

用法：python -X utf8 tools/patch_kernel_showstream.py [--dir <KRS_Base>] [--dry-run]
"""
import json, os, struct, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KRS_BASE = os.path.join(ROOT, 'KRS', 'KRS_Base')
for i, a in enumerate(sys.argv):
    if a == '--dir' and i + 1 < len(sys.argv):
        KRS_BASE = sys.argv[i + 1]
DRY = '--dry-run' in sys.argv

SHOWSTREAM_Q = b'\xff\x05'   # 紧凑超索引：ISIOffset+4


def parse(buf):
    off, elems = 0, []
    while off + 4 <= len(buf):
        sz = struct.unpack('<I', buf[off:off + 4])[0]
        off += 4
        if off + sz > len(buf):
            break
        elems.append(buf[off:off + sz])
        off += sz
    return elems


def main():
    plan = json.load(open(os.path.join(ROOT, 'tools',
                                       '_kernel_showstream_plan.json'),
                          encoding='utf-8'))
    patched, skipped, missing = 0, 0, []
    for si_s, name in sorted(plan.items(), key=lambda kv: int(kv[0])):
        si = int(si_s)
        path = os.path.join(KRS_BASE, '%d.txt' % si)
        if not os.path.exists(path):
            missing.append(si)
            continue
        buf = open(path, 'rb').read()
        elems = parse(buf)
        if len(elems) < 1 or len(elems[0]) != 4:
            print('  si=%d 结构异常，跳过' % si)
            continue
        # 已有 ShowStream 槽则跳过（幂等）
        if any(elems[i] == SHOWSTREAM_Q for i in range(1, len(elems) - 1, 2)):
            skipped += 1
            continue
        count = struct.unpack('<I', elems[0])[0]
        elems[0] = struct.pack('<I', count + 1)
        elems.append(SHOWSTREAM_Q)
        elems.append(name.encode('gbk') + b'\0')
        out = b''.join(struct.pack('<I', len(e)) + e for e in elems)
        if not DRY:
            with open(path, 'wb') as f:
                f.write(out)
        patched += 1
        print('  si=%d -> %s' % (si, name))
    print('patched=%d skipped=%d missing=%s dry=%s'
          % (patched, skipped, missing, DRY))


if __name__ == '__main__':
    main()
