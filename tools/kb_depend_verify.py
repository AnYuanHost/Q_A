# -*- coding: utf-8 -*-
"""验证连接信息对象：每个库的 ConnInfo 存在、类型槽布尔质料可读，
并确认「未检出类型则不写槽，读取视为 false」的语义。

用法：python -X utf8 tools/kb_depend_verify.py
"""
import sys, os, io, json, contextlib, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

T_INTENT = 66170
T_SCRIPT = 66171
CONN = ('ConnInfo', '连接信息')


def libs():
    with contextlib.redirect_stdout(io.StringIO()):
        ok, rows, _ = epi.call('kbase.list', {}, verbose=False)
    return [dict(r) if isinstance(r, list) else r for r in (rows or [])
            if (dict(r) if isinstance(r, list) else r).get('context')]


def objs(ctx):
    with contextlib.redirect_stdout(io.StringIO()):
        ok, rows, _ = epi.call('kbase.objects', {'context': ctx}, verbose=False)
    return [dict(r) if isinstance(r, list) else r for r in (rows or [])]


def alive():
    try:
        with contextlib.redirect_stdout(io.StringIO()):
            ok, _, _ = epi.call('service.ping', {}, timeout=8, verbose=False)
        return bool(ok)
    except Exception:
        return False


def objs_retry(ctx, tries=2):
    """枚举对象，失败重试。

    校验跑满 71 个库时，`kbase.objects` + `kbase.object` 累计约 140 次
    调用，足以把内核推到不可应答（实测最后一个库必然读不到，
    于是它被误报成 MISSING —— 那是校验器自己把内核耗死，不是数据缺失）。
    这里失败先探活、再重试；仍失败才认为真的读不到。
    """
    last = None
    for _ in range(tries):
        r = objs(ctx)
        if r:
            return r
        last = r
        if not alive():
            # 内核不在了，重试也没意义——让调用方看到"未判定"而不是"缺失"
            break
    return last


def obj_of(ctx, si):
    with contextlib.redirect_stdout(io.StringIO()):
        ok, o, _ = epi.call('kbase.object', {'context': ctx, 'si': si}, verbose=False)
    return o if ok else None


def read_flags(ctx, si):
    """返回 (has_intent, has_script)。

    语义：槽存在且布尔质料为真才算满足；缺槽 = 不满足（默认 false）。
    布尔质料在存储层是 1 字节 0/1；kbase.object 的读取路径只有 si/bytes
    两分类，故这里按「1 字节且首字节非 0」判真，同时兼容 bool 标签。
    """
    o = obj_of(ctx, si)

    def truthy(m):
        if not m:
            return False
        if m.get('t') == 'bool':
            return bool(m.get('v'))
        v = m.get('v')
        if isinstance(v, str) and len(v) == 1:
            return ord(v) != 0
        if isinstance(v, int):
            return v != 0
        return False

    hi = hs = False
    for p in ((o or {}).get('pairs') or []):
        q = p.get('q')
        qk = p.get('qKrs')
        qt = p.get('qTarget')
        if q == T_INTENT or (qk == 65536 and qt == T_INTENT):
            hi = truthy(p.get('m'))
        elif q == T_SCRIPT or (qk == 65536 and qt == T_SCRIPT):
            hs = truthy(p.get('m'))
    return hi, hs


def load_expect():
    """写入真值基准。

    优先 `kb_conninfo_truth.json`——它是 `kb_conninfo_fill.py` 每次实际
    写入时落盘的，覆盖全部库。**不能只认 `_kb_depend_result.json`**：
    那份是 11 月的全量判定快照，不含后来新增的库，拿它当基准会让新补的
    布尔槽一律判成"判定与读取不一致"（实测 8 个库全红，而槽里读回的就是
    刚写进去的 \\x01）。
    """
    here = os.path.dirname(os.path.abspath(__file__))
    out = {}
    legacy = os.path.join(here, '_kb_depend_result.json')
    if os.path.exists(legacy):
        for r in json.load(open(legacy, encoding='utf-8')):
            out[r['lib']] = (bool(r.get('has_intent')), bool(r.get('has_script')))
    truth = os.path.join(here, 'kb_conninfo_truth.json')
    if os.path.exists(truth):
        for r in json.load(open(truth, encoding='utf-8')):
            out[r['lib']] = (bool(r.get('has_intent')), bool(r.get('has_script')))
    return out


def main():
    expect = load_expect()

    print('%-24s %-6s %-9s %-11s %-11s %s' %
          ('知识库', 'ctx', 'ConnInfo', '意向性(判定/读)', '脚本(判定/读)', '一致'))
    print('-' * 96)
    bad = 0
    missing = []
    unknown = []
    for d in libs():
        ctx, nm = d['context'], d.get('name')
        lst = objs_retry(ctx)
        si = None
        for x in (lst or []):
            if (x.get('name') or '') in CONN:
                si = x.get('si')
                break
        if not si:
            # 区分两种情况，别把"内核读不到"当成"库里没有"：
            # 后者要补对象，前者只需重启内核再跑一次校验。
            if not lst:
                unknown.append(nm)
                print('%-24s %-6d %-9s %-11s %-11s %s' %
                      (str(nm)[:24], ctx, 'UNREAD', '-', '-', '内核不可应答'))
                continue
            missing.append(nm)
            print('%-24s %-6d %-9s %-11s %-11s %s' %
                  (str(nm)[:24], ctx, 'MISSING', '-', '-', 'NG'))
            bad += 1
            continue
        hi, hs = read_flags(ctx, si)
        ei, es = expect.get(nm, (False, False))
        ok = (hi == ei) and (hs == es)
        if not ok:
            bad += 1
        print('%-24s %-6d %-9d %-11s %-11s %s' %
              (str(nm)[:24], ctx, si,
               '%s/%s' % ('Y' if ei else '-', 'Y' if hi else '-'),
               '%s/%s' % ('Y' if es else '-', 'Y' if hs else '-'),
               'OK' if ok else 'NG'))
    print('-' * 96)
    print('库 %d，缺失 ConnInfo %d，判定与读取不一致 %d%s'
          % (len(libs()), len(missing), bad,
             ('，内核不可应答 %d' % len(unknown)) if unknown else ''))
    if missing:
        print('缺失:', missing)
    if unknown:
        print('未判定（重启内核后重跑本校验即可）:', unknown)
    return 0 if (not missing and bad == 0 and not unknown) else 1


if __name__ == '__main__':
    sys.exit(main())