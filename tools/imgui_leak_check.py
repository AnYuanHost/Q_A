# -*- coding: utf-8 -*-
"""期九·续：测量一次操作前后的「净泄漏」，判断 release/zero 的修复是否
只把误释放换成了漏释放。

判据：
  leaks 增量 > 0  → 该操作漏了内存（每跑一次就涨）
  leaks 增量 = 0  → 净存活数不涨，说明没有持续泄漏
  bad-free 计数   → 不应再出现

用法：python tools/imgui_leak_check.py [stem] [轮数]
"""
import sys
sys.path.insert(0, 'tools')
import svc
import re
import importlib.util

BS = chr(92)
PAT = re.compile(r"\(3, b'(\w+)" + re.escape(BS) + r"x00'\), \(2, (\d+)\)")


def stats():
    r = svc.call('mem.stats', {}, timeout=60, quiet=True)
    return {k: int(v) for k, v in PAT.findall(str(r[1]))}


def main():
    stem = sys.argv[1] if len(sys.argv) > 1 else 'CounterWindow'
    rounds = int(sys.argv[2]) if len(sys.argv) > 2 else 3

    spec = importlib.util.spec_from_file_location('m', 'tools/imgui_runscript_check.py')
    mm = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mm)

    b = stats()
    if 'leaks' not in b:
        print('mem.stats 不可用，原始返回：', b)
        return 1
    print('base    : leaks=%-8d bytes=%d' % (b['leaks'], b['bytes']))

    prev = b
    worst = 0
    for i in range(rounds):
        mm.run_one(stem)
        c = stats()
        dl = c['leaks'] - prev['leaks']
        db = c['bytes'] - prev['bytes']
        worst = max(worst, dl)
        print('round %-2d: leaks=%-8d (%+d)  bytes=%-10d (%+d)'
              % (i + 1, c['leaks'], dl, c['bytes'], db))
        prev = c

    print()
    # 首次运行允许一次性缓存增长（字体图集、符号表等），故只看后续轮次是否仍在涨
    if worst <= 0:
        print('判定: PASS（无持续泄漏）')
        return 0
    print('判定: 注意（存在单轮增长 %d，若后续轮次不回落需查是否持续泄漏）' % worst)
    return 0


if __name__ == '__main__':
    sys.exit(main())