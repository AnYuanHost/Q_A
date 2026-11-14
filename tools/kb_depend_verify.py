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
        if q == T_INTENT:
            hi = truthy(p.get('m'))
        elif q == T_SCRIPT:
            hs = truthy(p.get('m'))
    return hi, hs


def main():
    res = json.load(open(os.path.join(
        os.path.dirname(os.path.abspath(__file__)), '_kb_depend_result.json'),
        encoding='utf-8'))
    expect = {r['lib']: (r['has_intent'], r['has_script']) for r in res}

    print('%-24s %-6s %-9s %-11s %-11s %s' %
          ('知识库', 'ctx', 'ConnInfo', '意向性(判定/读)', '脚本(判定/读)', '一致'))
    print('-' * 96)
    bad = 0
    missing = []
    for d in libs():
        ctx, nm = d['context'], d.get('name')
        si = None
        for x in objs(ctx):
            if (x.get('name') or '') in CONN:
                si = x.get('si')
                break
        if not si:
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
    print('库 %d，缺失 ConnInfo %d，判定与读取不一致 %d'
          % (len(libs()), len(missing), bad))
    if missing:
        print('缺失:', missing)
    return 0 if (not missing and bad == 0) else 1


if __name__ == '__main__':
    sys.exit(main())