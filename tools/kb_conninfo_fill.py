# -*- coding: utf-8 -*-
"""为缺失 ConnInfo 的知识库补齐「连接信息」对象。

## 为什么单独写这个工具，而不是直接跑 kb_depend_audit.py --apply

`kb_depend_audit.py` 要对**全部** 71 个库调 `ws.sol.list` 做脚本依赖判定，
而 `ws.sol.list` 的累计调用约 70 次就会把内核推到不可应答（本仓库已记录
两次实测事故）。为 25 个库补一个对象却要全量扫描，代价与收益完全不对等：
实测它跑 280 秒超时、并把内核跑死，只能 `stop-all` 重启。

本工具因此只做**补齐 ConnInfo 这一件事**：

  1. 依赖判定复用 `kb_depend_audit.py` 落盘的缓存（`_kb_depend_result.json`）；
     缓存里没有的库，用 `kbase.objects` 的 `refs` 字段单独判定意向性依赖
     （这一步不需要 `ws.sol.list`，代价只有一次枚举）。
  2. 脚本依赖用 `ws.sol.list` 单库查，但**每库查完即探活**，
     内核不再应答就停下来，让调用方重启后续跑（幂等，可断点续传）。
  3. 写到一半中断是安全的：ConnInfo 按名匹配，已存在就复用。

## 语义（与 kb_depend_audit.py 一致）

- 槽 `66170` = 意向性依赖，槽 `66171` = 脚本语言依赖；
- 满足则写 Bool(true)，**不满足则不写槽**——读取时未见即 false。
  这一点很关键：写 false 与不写，在 `kbase.object` 里都表现为
  「1 字节且首字节为 0」，但语义上"没有这项依赖"应该是缺槽，
  这样 `verify` 才能把"没判定过"与"判定为否"区分开。
"""
import contextlib
import io
import json
import os
import re
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CACHE = os.path.join(ROOT, 'tools', '_kb_depend_result.json')
SRC = os.path.join(ROOT, 'KRS', 'Data', 'KRS_Solution')

# `.lan` 里的节点行与状态词——与 kb_depend_audit.py 同一口径，
# 两处不一致会让"脚本依赖"判定出两个答案。
STATES = ('Tractable', 'Untractable', 'TraUntractable', 'Pending', 'Wait')
MAP_RE = re.compile(r'^([A-Z][A-Za-z0-9_]+)$')

_SRC_MAPS = None


def lan_maps(path):
    out = set()
    try:
        txt = open(path, encoding='utf-8', errors='replace').read()
    except Exception:
        return out
    for ln in txt.split('\n'):
        s = ln.strip()
        if not s or s in ('{', '}', '[', ']', '][') or s.startswith('('):
            continue
        if s in STATES:
            continue
        m = MAP_RE.match(s)
        if m:
            out.add(m.group(1))
    return out


def src_maps():
    """{方案名: {映射名...}}，从 `.lan` 本地解析，只做一次。"""
    global _SRC_MAPS
    if _SRC_MAPS is not None:
        return _SRC_MAPS
    out = {}
    for d in (SRC, os.path.join(SRC, 'cases')):
        if not os.path.isdir(d):
            continue
        for f in os.listdir(d):
            if f.endswith('.lan'):
                out[os.path.splitext(f)[0]] = lan_maps(os.path.join(d, f))
    _SRC_MAPS = out
    return out

T_INTENT = 66170
T_SCRIPT = 66171
Q_ZH = 786464
Q_DOC = 786466
Q_STABLE = 786463
CONN_NAME = 'ConnInfo'
CONN_ZH = '连接信息'
# 每批查多少个库的 `ws.sol.list`。20 是实测安全值：整轮约 70 次会把内核
# 推到不可应答，留出余量给补齐动作自己的 kbase.* 调用。
PROV_BATCH = 20
CONN_DOC = ('连接信息：记录本知识库对外依赖的判定结果。'
            '槽 66170=意向性依赖类型、66171=脚本语言依赖类型，'
            '布尔质料 true 表示满足该依赖；缺槽即不满足。')


def call(op, params=None, timeout=60):
    """静默调用；返回 (ok, payload, err)。"""
    with contextlib.redirect_stdout(io.StringIO()):
        return epi.call(op, params, timeout=timeout, verbose=False)


def alive():
    try:
        ok, pay, _ = call('service.ping', {}, timeout=8)
        return bool(ok)
    except Exception:
        return False


def libs():
    ok, rows, _ = call('kbase.list', {}, timeout=60)
    return [r for r in (rows or []) if isinstance(r, dict) and r.get('context')]


def objs(ctx):
    ok, rows, _ = call('kbase.objects', {'context': ctx}, timeout=90)
    return [r for r in (rows or []) if isinstance(r, dict)]


_CONN_STATE = None
_CONN_STATE_PATH = None


def conn_state():
    """{库ctx: ConnInfo si 或 0}，落盘缓存。

    每个库查一次 `kbase.objects` 是 71 次调用，与 `ws.sol.list` 叠加足以
    把内核拖死。ConnInfo 一旦建好就不会消失，所以查过的直接记住；
    `--recheck` 时不看这个缓存（要重判布尔槽）。
    """
    global _CONN_STATE, _CONN_STATE_PATH
    if _CONN_STATE is None:
        _CONN_STATE_PATH = os.path.join(ROOT, 'tools', '_kb_conn_state.json')
        _CONN_STATE = {}
        if os.path.exists(_CONN_STATE_PATH):
            try:
                _CONN_STATE = {int(k): v for k, v in
                               json.load(open(_CONN_STATE_PATH,
                                              encoding='utf-8')).items()}
            except Exception:
                _CONN_STATE = {}
    return _CONN_STATE


def save_conn_state():
    st = conn_state()
    json.dump({str(k): v for k, v in st.items()},
              open(_CONN_STATE_PATH, 'w', encoding='utf-8'), ensure_ascii=False)


def has_conn(ctx, fresh=False):
    st = conn_state()
    if not fresh and ctx in st:
        return st[ctx] or None
    si = None
    for r in objs(ctx):
        if (r.get('name') or '') in (CONN_NAME, CONN_ZH):
            si = r.get('si')
            break
    st[ctx] = si or 0
    save_conn_state()
    return si


def intent_dep(ctx, seg_index):
    """意向性依赖：本库对象的 refs 落到其他库的 SI。

    seg_index = {si: ctx}，`refs` 已含跨库引用，不必逐对象查详情。
    """
    hit = False
    for r in objs(ctx):
        for ref in (r.get('refs') or []):
            if not isinstance(ref, int) or not ref:
                continue
            own = seg_index.get(ref)
            if own is not None and own != ctx:
                hit = True
                break
        if hit:
            break
    return hit


def script_dep(ctx, prov_by_ctx):
    """脚本语言依赖：本库已归档方案里用到的映射名，命中**其他库**的方案名。

    全部本地计算——`prov_by_ctx` 已经由 `build_prov` 落盘缓存
    （`{库ctx: {方案名}}`），映射名从 `.lan` 文本抽，
    **不再调 `ws.sol.list`**。这一点很关键：每库一次 `ws.sol.list`
    在 71 个库上是必然超时的量级（实测累计 39 次就把内核拖死）。
    """
    prov = {}
    for c, names in prov_by_ctx.items():
        for nm in names:
            prov.setdefault(nm, set()).add(c)
    for nm in prov_by_ctx.get(ctx, ()):
        for mp in src_maps().get(nm, ()):
            for pctx in prov.get(mp, ()):
                if pctx != ctx:
                    return True
    return False


def load_prov_by_ctx():
    """从缓存反查 `{库ctx: {方案名}}`；缓存不存在返回 None。"""
    cachep = os.path.join(ROOT, 'tools', '_kb_prov_cache.json')
    if not os.path.exists(cachep):
        return None
    raw = json.load(open(cachep, encoding='utf-8'))
    rev = {}
    for nm, ctxs in (raw.get('prov') or {}).items():
        for c in ctxs:
            rev.setdefault(c, set()).add(nm)
    for c in (raw.get('seen') or []):
        rev.setdefault(c, set())
    return rev


def build_index(L, skip_ctx=None):
    """精确 SI → 库 ctx，结果落盘缓存（`_kb_si_index.json`）。

    段会重叠（Form_KRS 与 Epi_Schema 同为 0xC0000），共占时以
    "该库此 SI 有内容"者为准；仍并列则登记为歧义（不放进索引）。

    为什么要缓存：这一步每库一次 `kbase.objects`，71 个库就是 71 次调用，
    实测足以把内核拖到不可应答。而 SI 归属是**存储布局**，只要库没重建
    就不会变——缓存它是安全的，重建库时删掉缓存文件即可。
    """
    cachep = os.path.join(ROOT, 'tools', '_kb_si_index.json')
    if os.path.exists(cachep):
        try:
            raw = json.load(open(cachep, encoding='utf-8'))
            return {int(k): v for k, v in raw.items()}
        except Exception:
            pass
    own = {}
    for d in L:
        ctx = d['context']
        for r in objs(ctx):
            si = r.get('si')
            if not si:
                continue
            sz = r.get('size') or 0
            prev = own.get(si)
            if prev is None:
                own[si] = (ctx, sz)
            elif prev[0] != ctx:
                # 共占：谁有内容算谁；都有内容则歧义
                if sz > 0 and prev[1] > 0:
                    own[si] = (None, 0)
                elif sz > 0:
                    own[si] = (ctx, sz)
    idx = {si: v[0] for si, v in own.items() if v[0] is not None}
    json.dump({str(k): v for k, v in idx.items()},
              open(cachep, 'w', encoding='utf-8'), ensure_ascii=False)
    return idx


def ensure_conn(entry, ctx, want_intent, want_script, recheck=False):
    si = has_conn(ctx, fresh=recheck)
    new = False
    if not si:
        ok, pay, err = call('kb.obj.create',
                            {'entry': entry, 'name': CONN_NAME}, timeout=60)
        if not (ok and isinstance(pay, dict) and pay.get('si')):
            return 'create-failed:%s' % err
        si, new = pay['si'], True
        for q, v in ((Q_STABLE, CONN_NAME), (Q_ZH, CONN_ZH),
                     (Q_DOC, CONN_DOC), ((si & 0xFFFF0000) + 4, CONN_ZH)):
            call('kb.obj.put', {'entry': entry, 'si': si,
                                'quality': q, 'data': v}, timeout=60)
    elif not recheck:
        return 'si=%d(keep)' % si

    wrote = []
    for q, want in ((T_INTENT, want_intent), (T_SCRIPT, want_script)):
        if not want:
            continue
        ok, pay, err = call('kb.obj.put', {'entry': entry, 'si': si,
                                           'quality': q, 'dataBool': True},
                            timeout=60)
        if ok:
            wrote.append(str(q))
    return 'si=%d%s flags=%s' % (si, '(new)' if new else '(chk)',
                                 ','.join(wrote) or '-')


def build_prov(L, limit=0):
    """{方案名: {提供它的库 ctx}}；结果落盘，支持断点续建。

    每库一次 `ws.sol.list`。实测累计约 70 次就会让内核不可应答，
    而全库正好 71 个——所以这个函数**必然**会被打断，必须能续：
      * `limit>0` 时每批只查这么多个库，查完就落盘退出；
      * 下次调用从缓存里跳过已查过的库继续。
    调用方负责在批次之间重启内核。
    """
    cachep = os.path.join(ROOT, 'tools', '_kb_prov_cache.json')
    prov = {}
    seen = set()
    if os.path.exists(cachep):
        raw = json.load(open(cachep, encoding='utf-8'))
        prov = {k: set(v) for k, v in raw.get('prov', {}).items()}
        seen = set(raw.get('seen', []))
    todo = [d for d in L if d['context'] not in seen]
    if limit > 0:
        todo = todo[:limit]
    for d in todo:
        ctx = d['context']
        if not alive():
            print('!! 建方案表时内核不再应答，停在 ctx=%s（已查 %d 库）'
                  % (ctx, len(seen)))
            json.dump({'prov': {k: sorted(v) for k, v in prov.items()},
                       'seen': sorted(seen)},
                      open(cachep, 'w', encoding='utf-8'),
                      ensure_ascii=False, indent=1)
            return None
        ok, pay, _ = call('ws.sol.list', {'context': ctx}, timeout=90)
        sols = (pay or {}).get('solutions') if isinstance(pay, dict) else None
        for s in (sols or []):
            nm = (s.get('name') or '').strip()
            if nm:
                prov.setdefault(nm, set()).add(ctx)
        seen.add(ctx)
        print('  prov %-24s ctx=%-4d sols=%d (累计 %d/%d)'
              % (d.get('name'), ctx, len(sols or []) if sols else 0,
                 len(seen), len(L)))
    json.dump({'prov': {k: sorted(v) for k, v in prov.items()},
               'seen': sorted(seen)},
              open(cachep, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
    todo2 = [d for d in L if d['context'] not in seen]
    print('方案表：已查 %d/%d 库，剩 %d' % (len(seen), len(L), len(todo2)))
    return prov if not todo2 else None


def main():
    only = [a for a in sys.argv[1:] if not a.startswith('-')]
    with_script = '--script' in sys.argv
    recheck = '--recheck' in sys.argv
    cache = {}
    if os.path.exists(CACHE):
        for x in json.load(open(CACHE, encoding='utf-8')):
            cache[x['lib']] = x

    L = libs()
    idx = build_index(L)
    prov_by_ctx = None
    if with_script:
        prov_by_ctx = load_prov_by_ctx()
        if prov_by_ctx is None:
            build_prov(L, limit=PROV_BATCH)
            prov_by_ctx = load_prov_by_ctx()
        if prov_by_ctx is None:
            print('方案表缺失，先跑一次建表（`build_prov`）。')
            return 3



    targets = []
    for d in L:
        nm = d.get('name')
        if only and nm not in only:
            continue
        targets.append(d)

    print('库 %d，待检查 %d（脚本依赖%s，索引 %d 条）'
          % (len(L), len(targets), '开' if with_script else '关', len(idx)))
    truth = {}
    done = 0
    for d in targets:
        nm, ctx, entry = d.get('name'), d.get('context'), d.get('id')
        if not alive():
            print('!! 内核不再应答，停在 %s。重启后续跑（幂等）。' % nm)
            return 2
        si = has_conn(ctx, fresh=recheck)
        if si and not recheck:
            print('%-24s ctx=%-4d 已有 ConnInfo si=%s' % (nm, ctx, si))
            continue
        c = cache.get(nm)
        if c is not None:
            wi = bool(c.get('has_intent'))
            src = 'cache'
        else:
            wi = intent_dep(ctx, idx)
            src = 'refs'
        ws = script_dep(ctx, prov_by_ctx) if with_script else False
        r = ensure_conn(entry, ctx, wi, ws, recheck=recheck)
        print('%-24s ctx=%-4d intent=%-5s script=%-5s [%s] %s'
              % (nm, ctx, wi, ws, src, r))
        truth[nm] = {'lib': nm, 'ctx': ctx, 'entry': entry,
                     'has_intent': wi, 'has_script': ws}
        done += 1
        time.sleep(0.1)
    # 落盘"本次写入的真值"，供 kb_depend_verify.py 对照。
    # 不能沿用 `_kb_depend_result.json`：那是 11 月的全量判定快照，
    # 没有覆盖后来新增的库，拿它当基准会让新补的槽永远判成"不一致"。
    if truth:
        outp = os.path.join(ROOT, 'tools', 'kb_conninfo_truth.json')
        old = {}
        if os.path.exists(outp):
            try:
                for x in json.load(open(outp, encoding='utf-8')):
                    old[x['lib']] = x
            except Exception:
                old = {}
        old.update(truth)
        json.dump(list(old.values()), open(outp, 'w', encoding='utf-8'),
                  ensure_ascii=False, indent=1)
        print('真值 -> tools\\kb_conninfo_truth.json（本次 %d 条，累计 %d 条）'
              % (len(truth), len(old)))
    print('补齐尝试 %d 个' % done)
    return 0


if __name__ == '__main__':
    sys.exit(main())