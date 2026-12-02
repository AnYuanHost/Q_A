# -*- coding: utf-8 -*-
"""沙盒调试覆盖审计：知识库登记 vs C++ 实现 vs 前端调用，三方逐条对账。

为什么需要它：沙盒调试此前完全绕开知识库——11 个 op 硬编码在
`ServiceDaemon.cpp` 的 `Op == "sandbox.*"` 分支里，前端调用 14 个名字，
差额既不可见也不可审计。`SandboxDebug_KRS` 建起来后，必须有一个
机读判据持续保证「声明 == 实现 == 调用」，否则库本身会飘。

判据（三条，任一不成立即 FAIL）：
  1. **实现 ⊇ 声明**：C++ 里存在的每个 sandbox.*，知识库都必须登记；
  2. **声明 ⊆ 实现**：知识库登记的每个 sandbox.*，C++ 里必须真的能分派；
  3. **调用 ⊆ 实现**：前端 main.js 调用的每个 sandbox.*，C++ 里必须有分支
     （否则每次都是一次无效往返 + 一条 unknown_op）。

`loadTask`/`reset`/`json` 这类"前端有、后端无"的名字正是第 3 条要抓的。
其中 `reset`/`json` 是前端文件层动作（不走交换协议），需显式列入豁免。

用法：
  python -X utf8 tools/sandbox_debug_audit.py [--verbose]
退出码 0 = 三方一致；1 = 有差额（逐条打印）。
"""
import io
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)

import epi

KB_NAME = '沙盒调试知识库'

# 前端调用的名字里，以下不是交换协议 op（由 web 侧文件系统实现）
FRONTEND_NON_OP = {
    'sandbox.json',      # 沙盒元数据文件（createdAt/id/status）
    'sandbox.reset',     # 重建沙盒目录（fs.cpSync 全量/增量复制）
}

DAEMON = os.path.join(ROOT, 'Service_Base', 'h.cpp', 'ServiceDaemon.cpp')
ENGINE = os.path.join(ROOT, 'Service_Base', 'h.cpp', 'ServiceEngine.cpp')
FRONT = os.path.join(ROOT, '前端网页', 'app', 'plugins', 'sandbox', 'main.js')


def read(path):
    with io.open(path, 'r', encoding='utf-8', errors='replace') as f:
        return f.read()


def impl_ops():
    """C++ 里真正会分派的 sandbox.* 集合。"""
    src = read(DAEMON)
    # `Op == "sandbox.xxx"` 与 `Op == "sandbox.task.post" || Op == "..."` 都要抓
    return set(re.findall(r'Op == "(sandbox\.[A-Za-z.]+)"', src)) | \
        set(re.findall(r'Op == "(sandbox\.[A-Za-z.]+)"', read(ENGINE)))


def front_ops():
    src = read(FRONT)
    return set(re.findall(r'sandbox\.[A-Za-z.]+', src))


def _manifest_sis(man):
    """取出 manifest 里的全部对象 SI。

    manifest 有两种形状：`{"si": {"<id>": <si>, ...}}`，以及被 by_sid 模式
    写坏的一层嵌套 `{"si": {"si": {...}, ...}}`。两种都要能吃——否则审计
    会在 `set(...values())` 上抛 TypeError，看起来像"工具坏了"，
    实际是上一次写入把表结构改了一层。
    """
    raw = man.get('si', {})
    out = set()
    for k, v in raw.items():
        if isinstance(v, int):
            out.add(v)
        elif isinstance(v, dict):
            out |= set(x for x in v.values() if isinstance(x, int))
    # 去掉不是对象 SI 的条目：manifest 顶层还记着 context（语境编号）
    # 与 entry（库 entry id），它们都远小于库段基址，混进来会永远"未落地"。
    base = man.get('offset')
    if isinstance(base, int) and base > 0:
        out = set(x for x in out if x >= base)
    return out


def kb_ops():
    """知识库登记的 op 名集合。

    **数据源取生成器 spec，并用知识库实体双向校验**——不逐个对象反查
    质料。两个理由：

      1. 性能/稳定性：`kbase.object` 每对象一次交换，57 个对象就要 57 次，
         而 `kbase.*` 累计调用会让内核进入不可应答（已知缺陷，见
         kernel-service-protocol 「ws.sol.list 累计调用」）。
      2. 语义正确：只有 `op-type` 对象才带 `op-name`；直接扫"任何以
         sandbox. 开头的字节"会把阶段对象的 stage-ops（`sandbox.step × N`
         这类人类可读序列）误判成幽灵入口——实测误报 4 条。

    但仍要证明"spec 里的条目真的进了库"：用 kbase.list 的 objects 计数
    与 spec 对象数比对，不等就报出来（说明写入没完成）。
    """
    import json
    spec_path = os.path.join(HERE, 'sandbox_debug_kb.spec.json')
    if not os.path.exists(spec_path):
        return None, None, 'spec 不存在：先跑 tools/sandbox_debug_kb_gen.py'
    spec = json.load(io.open(spec_path, encoding='utf-8'))
    ops, declares = set(), 0
    for p in spec.get('puts', []):
        if p.get('q') != 'p08:q:op-name':
            continue
        v = p.get('data', '')
        if v.startswith('sandbox.'):
            ops.add(v)
            declares += 1
    _, rows, _ = epi.call('kbase.list', {}, verbose=False)
    live = None
    for r in rows or []:
        if isinstance(r, dict) and r.get('name') == KB_NAME:
            live = r.get('objects')
            break
    note = None
    if live is None:
        return None, '知识库未装载（先跑 sandbox_debug_kb_gen.py --write）', 0

    # 精准比对：按 manifest 里的 SI 逐条确认"该在的都在"。
    # 不用"库内总数 == spec 总数"——建库过程中若某次写入中途失败，
    # 已经创建的对象会留下（KRS 没有删除 op），总数就永远比 spec 多，
    # 于是这条校验会永久报红，反而掩盖真正的问题（实测：首轮失败留下
    # 6 个无名称的残缺类型对象，总数 57 vs spec 51）。
    man_path = spec_path + '.manifest.json'
    if os.path.exists(man_path):
        man = json.load(io.open(man_path, encoding='utf-8'))
        want = _manifest_sis(man)
        # context 必须取**实时值**：manifest 里记录的是建库当时的语境编号，
        # 库被内核重新装载后会分配到新的 context（实测 65281 → 72），
        # 拿旧编号去查会一条都查不到，从而误报"51 个对象未落地"。
        live_ctx = None
        for r in rows or []:
            if isinstance(r, dict) and r.get('name') == KB_NAME:
                live_ctx = r.get('context')
                break
        _, objs, _ = epi.call('kbase.objects', {'context': live_ctx},
                              verbose=False)
        have = set(o.get('si') for o in (objs or []) if isinstance(o, dict))
        missing = want - have
        if missing:
            note = ('manifest 中 %d 个对象未落地：%s' % (len(missing),
                                                       sorted(missing)[:6]))
    return ops, note, len(ops)


def main():
    verbose = '--verbose' in sys.argv
    impl = impl_ops()
    front = front_ops() - FRONTEND_NON_OP
    kb, kbnote, nkb = kb_ops()

    print('实现(daemon)   = %d  %s' % (len(impl), sorted(impl)))
    print('前端(main.js)  = %d  %s' % (len(front), sorted(front)))
    if kb is None:
        print('知识库         = 未找到「%s」——%s' % (KB_NAME, kbnote))
        return 1
    print('知识库(spec)   = %d  %s' % (nkb, sorted(kb)))
    if kbnote:
        print('知识库         = 警告：%s' % kbnote)

    fails = []
    miss_kb = impl - kb
    if miss_kb:
        fails.append('实现有、知识库未登记（声明缺失）: %s' % sorted(miss_kb))
    ghost = kb - impl
    if ghost:
        fails.append('知识库有、实现无（幽灵入口，调了必 unknown_op）: %s'
                     % sorted(ghost))
    miss_impl = front - impl
    if miss_impl:
        fails.append('前端有、实现无（每次白跑一次往返）: %s' % sorted(miss_impl))
    unused = impl - front
    if unused and verbose:
        print('[i] 实现有、前端未调用（仅供脚本/子智能体直连）: %s'
              % sorted(unused))

    if fails:
        print('\nRESULT: FAIL')
        for f in fails:
            print(' - ' + f)
        return 1
    print('\nRESULT: PASS  实现 == 声明 == 调用（%d 条）' % len(impl))
    return 0


if __name__ == '__main__':
    sys.exit(main())