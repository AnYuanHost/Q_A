# -*- coding: utf-8 -*-
"""ShowStream 中文化填充：为缺显示名的意向性对象补写中文 ShowStream。

依据《意向性认识论知识库群-扩展设计方案》§4.1：ShowStream = 中文名称，
"不改动脚本需要的既有符号名"——本工具只补 unnamed 对象，不改已有名
（MaterialType/UInt/方案档案名/doc:*/epi:set:* 等均为按名匹配的键）。

命名规则：
  A. 库基址管理对象 base+0..5（WorkshopKRSCreate 生成的无 DLL 数据库）
  B. 内核库：65558=字典加载信息；登记项尾对象按前文名推导
  C. 数学库：档案根(low0x27→SIM) 遍历出 SRPI/SLIPI/SRCI/SLOPI 与
     前/后图的 QAFMS* 部件，名 = 「<方案名>·<角色>」
  D. 兜底：引用者名+角色低字；无引用者 → 「<库名>·数据对象 <si>」
同名消歧：同库内计划名冲突时追加 [<si低字hex>]。

用法：
  python -X utf8 tools/showstream_fill.py [--dry-run] [--dump] [--only <库名>]
"""
import json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

DRY = '--dry-run' in sys.argv
ONLY = None
for i, a in enumerate(sys.argv):
    if a == '--only' and i + 1 < len(sys.argv):
        ONLY = sys.argv[i + 1]

# 档案 SA_* 低字 → 角色名
SA_ROLE = {
    0x5: '图映射信息流', 0x6: '图节点状态信息流',
    0x7: '图内连接信息流', 0x8: '图节点域信息流',
    0x9: '解决方案前问题流图', 0xa: '解决方案后问题流图',
    0xb: '前置参数信息', 0xd: '注册参数信息',
    0xf: '语境信息', 0x19: '注销参数信息',
    0x27: '解决方案信息字典信息集合',
}
# 库基址管理对象惯例名（参照 数学/服务/工作坊 既有命名）
MGMT_NAME = {
    0: '%s管理者', 1: '%s第一存储页', 2: 'CannedData（数据质料质性）',
    3: '%s意向性管理者字典', 4: '%s基础信息', 5: '%s依赖信息实例',
}
# 内核登记项内回走时要跳过的后缀名
ENTRY_SUFFIXES = ('相对地址', '文件夹地址', '启动信息', '字典意向性对象超索引',
                  '动态链接库信息', '依赖信息', '挂载信息')


def objects(context, retries=2):
    for _ in range(retries):
        ok, rows, _ = epi.call('kbase.objects', {'context': context}, verbose=False)
        if ok:
            return {r['si']: r.get('name') or ''
                    for r in (rows or []) if isinstance(r, dict)}
    return {}


def obj_pairs(context, si, retries=2):
    for _ in range(retries):
        ok, o, _ = epi.call('kbase.object', {'context': context, 'si': si},
                            verbose=False)
        if ok:
            return (o or {}).get('pairs', [])
    return []


def plan_kernel(name_of):
    """内核库命名计划：返回 {si: 名称}"""
    out = {}
    todo = [si for si, n in sorted(name_of.items()) if not n.strip()]
    named = {si: n for si, n in name_of.items() if n.strip()}

    def prev_named(si):
        s = si - 1
        while s > 0 and s not in named:
            s -= 1
        return s

    used = set()
    for si in todo:
        if si == 65558:
            out[si] = '系统内核用知识库意向性字典加载信息'
            used.add(out[si])
            continue
        p = prev_named(si)
        pn = named.get(p, '')
        entry = None
        nm = None
        if pn.endswith('相对地址'):
            entry = pn[:-4]
            nm = entry + '字典意向性对象超索引'
        elif pn.endswith('字典意向性对象超索引'):
            prefix = pn[:-len('字典意向性对象超索引')]
            if prefix:
                entry = prefix
            else:
                s = prev_named(p)
                while s > 0 and named.get(s, '').endswith(ENTRY_SUFFIXES):
                    s = prev_named(s)
                entry = named.get(s)
            if entry:
                nm = entry + '依赖信息'
        elif pn.endswith('启动信息'):
            entry = pn[:-4]
            nm = entry + '依赖信息'
        if nm is None:
            nm = '结构对象 %d' % si
        if nm in used:
            nm = (entry or '知识库') + '挂载信息'
        if nm in used:
            nm = '结构对象 %d' % si
        used.add(nm)
        out[si] = nm
    return out


def plan_math(name_of):
    """数学库：档案部件按 SA_* 角色命名。"""
    out = {}
    unnamed = {si for si, n in name_of.items() if not n.strip()}
    roots = []  # (archiveSI, 方案名, simSI)
    for si, nm in sorted(name_of.items()):
        if not nm.strip():
            continue
        sim = None
        for p in obj_pairs(36, si):
            if (p.get('q', 0) & 0xffff) == 0x27 \
                    and (p.get('m') or {}).get('t') == 'si':
                sim = (p['m'] or {}).get('v')
        if sim:
            roots.append((si, nm, sim))
    # 同名档案根消歧：追加档案槽位标识
    from collections import Counter
    cnt = Counter(nm for _, nm, _ in roots)
    for root, nm, sim in roots:
        tag = nm if cnt[nm] == 1 else '%s[%x]' % (nm, root & 0xffff)
        graphs = {}
        for p in obj_pairs(36, sim):
            m = p.get('m') or {}
            if m.get('t') != 'si':
                continue
            low = p.get('q', 0) & 0xffff
            tgt = m.get('v')
            if low in (0x9, 0xa):
                graphs[tgt] = '前图' if low == 0x9 else '后图'
            elif low in SA_ROLE and tgt in unnamed:
                out[tgt] = '%s·%s' % (tag, SA_ROLE[low])
        for g, gname in graphs.items():
            for p in obj_pairs(36, g):
                m = p.get('m') or {}
                if m.get('t') != 'si':
                    continue
                low = p.get('q', 0) & 0xffff
                tgt = m.get('v')
                if low in (0x5, 0x6, 0x7, 0x8) and tgt in unnamed:
                    out[tgt] = '%s·%s·%s' % (tag, gname, SA_ROLE[low])
    return out


def referrer_names(context, name_of, unnamed_left, libname):
    """兜底：引用者(名)+槽低字角色。"""
    ref = {}
    for si in sorted(name_of):
        for p in obj_pairs(context, si):
            m = p.get('m') or {}
            if m.get('t') == 'si' and m.get('v') in unnamed_left:
                ref.setdefault(m['v'], []).append((si, p.get('q', 0) & 0xffff))
    out = {}
    for si in sorted(unnamed_left):
        rs = ref.get(si)
        if rs:
            r, low = rs[0]
            rn = name_of.get(r) or ''
            role = SA_ROLE.get(low)
            if rn and role:
                out[si] = '%s[%x]·%s' % (rn, r & 0xffff, role)
            elif rn:
                out[si] = '%s[%x]·关联对象' % (rn, r & 0xffff)
            else:
                out[si] = '%s·%s（引用自 0x%x）' % (libname, role or '关联对象', r)
        else:
            out[si] = '%s·数据对象 %d' % (libname, si)
    return out


def dedup(lib_plan):
    """同库内计划名消歧：冲突名追加 [<si低字hex>]。"""
    from collections import Counter
    cnt = Counter(lib_plan.values())
    for si, nm in list(lib_plan.items()):
        if cnt[nm] > 1:
            lib_plan[si] = '%s[%x]' % (nm, si & 0xffff)
    return lib_plan


def main():
    ok, kbs, _ = epi.call('kbase.list', {}, verbose=False)
    plan = {}   # (entry,si) -> 名称
    stats = {}
    for k in kbs or []:
        lname, ctx, entry = k.get('name'), k.get('context'), k.get('id')
        if ONLY and lname != ONLY:
            continue
        name_of = objects(ctx)
        unnamed = [si for si, n in name_of.items() if not n.strip()]
        if not unnamed:
            continue
        lib_plan = {}
        base = min(name_of) & 0xFFFF0000
        for si in unnamed:
            off = si - base
            if 0 <= off <= 5:
                lib_plan[si] = MGMT_NAME[off] % lname if '%s' in MGMT_NAME[off] \
                    else MGMT_NAME[off]
        rest = [si for si in unnamed if si not in lib_plan]
        if ctx == 2:
            kp = plan_kernel(name_of)
            for si in rest:
                lib_plan[si] = kp[si]
            rest = []
        elif ctx == 36:
            mp = plan_math(name_of)
            still = []
            for si in rest:
                if si in mp:
                    lib_plan[si] = mp[si]
                else:
                    still.append(si)
            rest = still
        if rest:
            lib_plan.update(referrer_names(ctx, name_of, set(rest), lname))
        lib_plan = dedup(lib_plan)
        for si, nm in lib_plan.items():
            plan[(entry, si)] = nm
        stats[lname] = (len(unnamed), len(lib_plan))

    # 内核库（ctx=2）无字典登记项，kb.obj.* 按设计不可写；
    # 拆出为离线补丁计划（patch_kernel_showstream.py 落盘 GBK）
    kernel_plan = {si: nm for (entry, si), nm in plan.items() if entry == 2}
    for (entry, si) in [k for k in plan if k[0] == 2]:
        del plan[(entry, si)]

    for lname, (u, p) in stats.items():
        print('%-22s unnamed=%d planned=%d' % (lname, u, p))
    print('total planned=%d dry=%s' % (len(plan), DRY))
    if '--dump' in sys.argv:
        json.dump({'%s:%s' % k: v for k, v in plan.items()},
                  open('tools/_showstream_plan.json', 'w', encoding='utf-8'),
                  ensure_ascii=False, indent=1)
    json.dump({str(si): nm for si, nm in kernel_plan.items()},
              open('tools/_kernel_showstream_plan.json', 'w', encoding='utf-8'),
              ensure_ascii=False, indent=1)
    print('kernel_plan=%d -> tools/_kernel_showstream_plan.json' % len(kernel_plan))
    wrote = 0
    for (entry, si), nm in sorted(plan.items()):
        if DRY:
            continue
        ok, _, err = epi.call('kb.obj.put', {
            'entry': entry, 'si': si,
            'quality': (si & 0xFFFF0000) + 4, 'data': nm}, verbose=False)
        if not ok:
            print('  FAIL si=%s %s: %s' % (si, nm, err))
        else:
            wrote += 1
    print('wrote=%d' % wrote)


if __name__ == '__main__':
    main()
