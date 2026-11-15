# -*- coding: utf-8 -*-
"""零风险摘除：只清空 L3 归档根的 ShowStream（名称槽），不删任何伴随对象。

依据：
- 根对象 pairs = [(base+4=ShowStream, name_bytes), (base+39, dictSI)]
- `SvcWsArchiveName` 读 ShowStream 得方案名；名字空 → 归档不被列出/不被挂接
- BSDM 挂接与 ws.sol.list 都按名字识别，故清名即可让该归档"退出方案集"
- 伴随对象原样保留 → 不可能造成数据丢失

用法：python -X utf8 tools/sep_rename_l3.py [--apply] [--restore]
"""
import sys, os, io, contextlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

CTX = 48
ENTRY = 66139
Q_SHOW = 917508               # base+4（917504 段基 + 4）
TARGETS = [917544, 917546]    # CalculatorStart / CalcResultForm
KEEP = 917545                 # CalcCompute（L1，保留）


def sol_list():
    with contextlib.redirect_stdout(io.StringIO()):
        ok, pay, _ = epi.call('ws.sol.list', {'context': CTX}, verbose=False)
    return [(s.get('name') or '', s.get('archiveSI')) for s in ((pay or {}).get('solutions') or [])]


def obj(si):
    with contextlib.redirect_stdout(io.StringIO()):
        ok, o, _ = epi.call('kbase.object', {'context': CTX, 'si': si}, verbose=False)
    return o if ok else None


def main():
    apply_ = '--apply' in sys.argv
    before = sol_list()
    names = [n for n, _ in before if n]
    print('前：条目 %d；CalculatorStart=%s CalcCompute=%s CalcResultForm=%s' % (
        len(before), 'CalculatorStart' in names, 'CalcCompute' in names,
        'CalcResultForm' in names))

    for si in TARGETS:
        o = obj(si)
        cur = [p for p in ((o or {}).get('pairs') or []) if p.get('q') == Q_SHOW]
        print('  si=%d 当前名称槽=%r' % (si, cur[0]['m'].get('v') if cur else None))

    if not apply_:
        print('\n(dry-run；加 --apply 执行)')
        return 0

    for si in TARGETS:
        with contextlib.redirect_stdout(io.StringIO()):
            r = epi.call('kb.obj.put',
                         {'entry': ENTRY, 'si': si, 'quality': Q_SHOW, 'data': ''},
                         verbose=False)
        print('  清名 si=%d ok=%s err=%s' % (si, r[0], r[2]))

    after = sol_list()
    an = [n for n, _ in after if n]
    print('后：条目 %d；CalculatorStart=%s CalcCompute=%s CalcResultForm=%s' % (
        len(after), 'CalculatorStart' in an, 'CalcCompute' in an, 'CalcResultForm' in an))
    # 保留方案完整性
    okc = obj(KEEP)
    print('  CalcCompute 根可读=%s name=%s' % (bool(okc), (okc or {}).get('name')))
    return 0


if __name__ == '__main__':
    sys.exit(main())