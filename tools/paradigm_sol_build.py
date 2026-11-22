# -*- coding: utf-8 -*-
"""管理范式知识库群（P01–P03）解法构建：编译 → 归档 → 回读验收。

用法：
  python -X utf8 tools/paradigm_sol_build.py --compile        # 只编译
  python -X utf8 tools/paradigm_sol_build.py --archive        # 只归档
  python -X utf8 tools/paradigm_sol_build.py                  # 编译 + 归档 + 验收
  python -X utf8 tools/paradigm_sol_build.py --check          # 只验收

归档要点（踩过的坑）：
  · 必须显式给 kbFolder + kbOffset，只给 folder 会 archive_unreachable；
  · merged 库的 ISID 末端扩展是静默 no-op，归档后要立刻在**同一实例**内
    用 ws.sol.list {context} 验 hasLan/hasPi；
  · 连续归档十几个后 daemon 会卡，分批 + 中途 service.ping。
"""
import io, json, os, sys, contextlib, time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

SRC = r'..\..\KRS\Data\KRS_Solution'
LIBS = {
    'p01': (66197, '..\\..\\KRS\\Paradigm_Core_KRS', 0x3E0000, 63),
    'p02': (66198, '..\\..\\KRS\\Paradigm_Registry_KRS', 0x3F0000, 64),
    'p03': (66199, '..\\..\\KRS\\Paradigm_Dispatch_KRS', 0x400000, 65),
}

JOBS = [
    ('ParadigmWellFormed', 'p01'),
    ('ParadigmRegister', 'p02'),
    ('ParadigmMatch', 'p02'),
    ('ParadigmRetire', 'p02'),
    ('ParadigmStep', 'p03'),
    ('ParadigmTrace', 'p03'),
    ('ParadigmInspire', 'p03'),
    ('ParadigmArithStep', 'p03'),
    # 默认空方案（兜底）：外部占位无人接时由它们收尾，见 paradigm_fallback_gen.py
    ('ParadigmEmptyClose', 'p03'),
    ('ParadigmEmptyMathUIntAdd', 'p03'),
]


def params(name, lib):
    entry, folder, off, ctx = LIBS[lib]
    # entry / attachNow 必须显式给：归档后要扩 ISID 末端（merged 库扩尾否则静默
    # no-op）；entry 缺失会退化成"按文件夹名反查"（新库恒为 0）→ archive_unreachable。
    return {'lan': SRC + '\\' + name + '.lan', 'pi': SRC + '\\' + name + '.pi',
            'name': name, 'kbFolder': folder, 'kbOffset': off,
            'entry': entry, 'attachNow': 1}


def call_quiet(op, p, timeout=180):
    with contextlib.redirect_stdout(io.StringIO()):
        return epi.call(op, p, timeout=timeout, verbose=False)


def compile_one(name, lib):
    ok, pay, err = call_quiet('ws.sol.compile', params(name, lib))
    return ok, err


def archive_one(name, lib):
    ok, pay, err = call_quiet('ws.sol.archive', params(name, lib))
    return ok, err


def check():
    bad = 0
    # 兜底配对检查：范式图2 的每个外部占位都必须有同签名空方案
    try:
        import paradigm_fallback_gen as FB
        import contextlib as _c
        with _c.redirect_stdout(io.StringIO()):
            miss = [1 for label, _p, _o in FB.want_pairs()
                    if not os.path.exists(os.path.join('KRS', 'Data', 'KRS_Solution',
                                                       'ParadigmEmpty' + label + '.lan'))]
        if miss:
            print('兜底缺失 %d 个：跑 tools/paradigm_fallback_gen.py --gen' % len(miss))
            bad += len(miss)
        else:
            print('兜底配对：全部占位都有同签名空方案')
    except Exception as e:
        print('兜底检查跳过：%s' % e)
    for lib, (entry, folder, off, ctx) in LIBS.items():
        ok, pay, err = call_quiet('ws.sol.list', {'context': ctx})
        sols = {}
        for s in ((pay or {}).get('solutions') or []):
            nm = (s.get('name') or '').strip()
            if nm:
                sols[nm] = (s.get('hasLan'), s.get('hasPi'))
        names = [n for n, _ in JOBS if _ == lib] if False else \
            [n for n, l in JOBS if l == lib]
        print('%s entry=%s ctx=%s 在库方案=%d' % (lib, entry, ctx, len(sols)))
        for n in names:
            hit = sols.get(n)
            mark = 'OK' if hit and hit[0] and hit[1] else ('MISS' if not hit else 'PART')
            if mark != 'OK':
                bad += 1
            print('   %-20s %-4s %s' % (n, mark, hit))
    return bad


def main():
    do_c = '--compile' in sys.argv or not ('--archive' in sys.argv or '--check' in sys.argv)
    do_a = '--archive' in sys.argv or not ('--compile' in sys.argv or '--check' in sys.argv)
    if '--check' in sys.argv:
        return 1 if check() else 0

    if do_c:
        print('== 编译 ==')
        for name, lib in JOBS:
            ok, err = compile_one(name, lib)
            print('  %-20s ok=%s %s' % (name, ok, err))
            time.sleep(0.3)

    if do_a:
        print('== 归档 ==')
        for i, (name, lib) in enumerate(JOBS, 1):
            ok, err = archive_one(name, lib)
            print('  %-20s ok=%s %s' % (name, ok, err))
            time.sleep(0.5)
            if i % 3 == 0:
                call_quiet('service.ping', {}, timeout=20)

    print('== 验收 ==')
    return 1 if check() else 0


if __name__ == '__main__':
    sys.exit(main())