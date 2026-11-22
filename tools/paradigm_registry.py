# -*- coding: utf-8 -*-
"""范式登记表管理（P02 对象 = 事实来源）。

为什么在工具侧而不是脚本侧：脚本语言没有集合/字符串，无法在引擎内维护
"范式表"。所以登记表以 **意向性对象** 落盘（P02 的 registry-table 契约），
本工具经 `kb.obj.create` / `kb.obj.put` 读写；引擎内的匹配判据由脚本
`ParadigmMatch` / `ParadigmRegister` 计算。

用法：
  python -X utf8 tools/paradigm_registry.py --list
  python -X utf8 tools/paradigm_registry.py --register 范式名 --goal 164000 --priority 0 [--state 1] [--lib 66199]
  python -X utf8 tools/paradigm_registry.py --retire 范式名
"""
import io, json, os, sys, contextlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MANIFEST = os.path.join(ROOT, 'tools', 'paradigm_p02_spec.json.manifest.json')
ENTRY = 66198
CTX = 64
Q_GOAL = 'goal-key'
Q_PRIO = 'priority'
Q_STATE = 'lifecycle-state'
Q_REG = 'registered-as'
Q_LIB = 'paradigm-of-lib'


def quiet(op, p, timeout=120):
    with contextlib.redirect_stdout(io.StringIO()):
        return epi.call(op, p, timeout=timeout, verbose=False)


def si_of():
    return json.load(open(MANIFEST, encoding='utf-8'))['si']


def objects():
    ok, objs, _ = quiet('kbase.objects', {'context': CTX})
    return [o for o in (objs or []) if isinstance(o, dict) and o.get('si')]


def pairs_of(si):
    ok, obj, _ = quiet('kbase.object', {'context': CTX, 'si': si})
    out = {}
    for pr in (obj or {}).get('pairs', []):
        m = pr.get('m') or {}
        out[pr.get('q')] = m.get('v')
    return out


def as_uint(v):
    """数值质料按 4 字节小端流落盘（宿主侧 dataUInt 被前缀匹配吃掉，
    见 plugin-development「新建知识库群」坑），这里按同一口径解码显示。"""
    if v is None:
        return '-'
    if isinstance(v, int):
        return v
    if isinstance(v, str) and v.startswith('hex:'):
        return int.from_bytes(bytes.fromhex(v[4:]), 'little')
    if isinstance(v, bytes):
        return int.from_bytes(v, 'little')
    if isinstance(v, str):
        return int.from_bytes(v.encode('latin-1'), 'little') if v else 0
    return v


def put(si, q, value, kind='str'):
    p = {'entry': ENTRY, 'si': si, 'quality': q}
    if kind == 'uint':
        p['dataUInt'] = value
    else:
        p['data'] = value
    ok, _, err = quiet('kb.obj.put', p)
    if not ok:
        raise SystemExit('put si=%s q=%s 失败: %s' % (si, q, err))


def find_paradigm(name):
    for o in objects():
        if o.get('name') == name:
            return o['si']
    return None


def cmd_list():
    s = si_of()
    print('%-24s %-10s %-8s %-6s' % ('范式', '目标键', '优先级', '状态'))
    rows = []
    for o in objects():
        if not o.get('name') or o['name'].startswith('p02:'):
            continue
        pr = pairs_of(o['si'])
        g = pr.get(s[Q_GOAL])
        # 只认本工具写的登记项：必须同时有 registered-as（字符串名）。
        # 归档伴随对象与域对象共用同一段 SI 空间，单看 goal-key 会误收。
        if g is None or pr.get(s[Q_REG]) != o['name']:
            continue
        rows.append((o['name'], as_uint(g), as_uint(pr.get(s[Q_PRIO])),
                     as_uint(pr.get(s[Q_STATE]))))
    for r in sorted(rows, key=lambda x: (str(x[1]), str(x[2]))):
        print('%-24s %-10s %-8s %-6s' % r)
    print('共 %d 条登记' % len(rows))
    return 0


def cmd_register(name, goal, priority, state, lib):
    s = si_of()
    si = find_paradigm(name)
    if si is None:
        ok, pay, err = quiet('kb.obj.create', {'entry': ENTRY, 'name': name})
        if not ok:
            raise SystemExit('create 失败: %s' % err)
        si = pay['si']
        print('新建登记项 %s si=%s' % (name, si))
    else:
        print('覆盖登记项 %s si=%s' % (name, si))
    put(si, s[Q_GOAL], int(goal), 'uint')
    put(si, s[Q_PRIO], int(priority), 'uint')
    put(si, s[Q_STATE], int(state), 'uint')
    put(si, s[Q_REG], name)
    put(si, s[Q_LIB], int(lib), 'uint')
    print('登记完成：goal=%s priority=%s state=%s lib=%s' % (goal, priority, state, lib))
    return 0


def cmd_retire(name):
    s = si_of()
    si = find_paradigm(name)
    if si is None:
        raise SystemExit('登记项不存在：%s' % name)
    put(si, s[Q_STATE], 3, 'uint')
    print('已退役 %s（si=%s，对象保留可回读）' % (name, si))
    return 0


def main():
    a = sys.argv[1:]
    if not a or '--list' in a:
        return cmd_list()
    if '--register' in a:
        name = a[a.index('--register') + 1]
        goal = a[a.index('--goal') + 1] if '--goal' in a else '0'
        prio = a[a.index('--priority') + 1] if '--priority' in a else '0'
        state = a[a.index('--state') + 1] if '--state' in a else '1'
        lib = a[a.index('--lib') + 1] if '--lib' in a else '0'
        return cmd_register(name, goal, prio, state, lib)
    if '--retire' in a:
        return cmd_retire(a[a.index('--retire') + 1])
    print(__doc__)
    return 2


if __name__ == '__main__':
    sys.exit(main())