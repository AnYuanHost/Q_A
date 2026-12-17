# -*- coding: utf-8 -*-
"""核验全仓每一个知识库的「自身范畴认识」（CategoryInfo / 范畴信息）意向性对象与范畴界限裁决行为。

核验项：
1. 磁盘持久化核验：全仓所有已登记知识库（含 KRS_Base 与全部 merged.txt 库）磁盘上均真实存在
   CategoryInfo（范畴信息）对象，且 5 个范畴元质性槽（范畴域、概念疆界、服务能力、界限契约、核定标记）齐全非空；
2. 运行期零漂移审计：调用守护进程 `category.audit`，断言 `total == mounted_count`、`passed == total`、`drifted == 0`；
3. 三值界限裁决实证（`category.check` / `CategoryBoundaryCheck`）：
   - 范畴内受理（verdict == 1）：Service_KRS 查询 ServicePack、CategoryService_KRS 查询 CategoryProbe /
     CategoryDefinePipeline、Epi_Kant_KRS 查询「纯粹理性批判」；
   - 越界协同委派（verdict == 2）：CategoryService_Debug_KRS 查询 CategoryProbe（委派 CategoryService_KRS）、
     Calc_Debug_KRS / Calc_Service_KRS 查询 CalcParseExpr（委派 Calc_KRS）、
     UiRender_KRS 查询 UiFrameFromSpec（委派 UiFrame_KRS）；
   - 越界拒绝受理（verdict == 0）：Math_KRS 查询 ImGuiButton、Epi_Kant_KRS 查询 SubZpdCreate。
   注：UiRender_KRS 对 ImGui 原语是经 UMS 按名回调的运行期解耦调用，并非声明依赖，故其对
   ImGuiBegin 的裁决为 OutOfScope——这是边界契约的正确结果，而不是缺陷。

用法：
  python -X utf8 tools/kb_category_verify.py [--disk-only]
"""
import contextlib
import io
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)

import kb_depend_audit as kda


def verify_disk():
    meta_path = os.path.join(HERE, '_kernel_category_meta.json')
    assert os.path.isfile(meta_path), 'Missing _kernel_category_meta.json'
    meta = json.load(open(meta_path, encoding='utf-8'))
    req_quals = [
        int(meta['CategoryDomain']),
        int(meta['CategoryConceptScope']),
        int(meta['CategoryProvidedServices']),
        int(meta['CategoryBoundaryPolicy']),
        int(meta['CategoryVerifiedFlag']),
    ]

    dirs = kda.parse_65558_dirs()
    missing_disk = []
    incomplete_disk = []
    ok_disk = 0
    for ent, dname in sorted(dirs.items()):
        found_pairs = None
        found_si = None
        for si, pairs in kda.iter_disk_objects(dname):
            for q, m in pairs:
                if q is not None and ((q & 0xFFFF) == 4 or q in (786463, 786464)):
                    if kda.dec_text(m) in ('CategoryInfo', '范畴信息'):
                        found_si = si
                        found_pairs = pairs
                        break
            if found_si:
                break
        if not found_si:
            missing_disk.append((ent, dname))
            continue
        qmap = {q: m for q, m in found_pairs if q is not None}
        if not all(rq in qmap and len(qmap[rq]) > 0 for rq in req_quals):
            incomplete_disk.append((ent, dname, found_si))
            continue
        if qmap[int(meta['CategoryVerifiedFlag'])][0] == 0:
            incomplete_disk.append((ent, dname, found_si))
            continue
        ok_disk += 1

    print('[DISK-VERIFY] CategoryInfo persisted on disk: %d / %d' % (ok_disk, len(dirs)))
    if missing_disk:
        print('  MISSING on disk:', missing_disk)
    if incomplete_disk:
        print('  INCOMPLETE on disk:', incomplete_disk)
    assert not missing_disk and not incomplete_disk, 'Disk CategoryInfo verification failed!'
    return len(dirs)


CHECKS = [
    # (target_name_or_dir, query_symbol, expected_verdict, label)
    ('Service_KRS', 'ServicePack', 1, 'InScope exported map'),
    ('CategoryService_KRS', 'CategoryProbe', 1, 'InScope category primitive'),
    ('CategoryService_KRS', 'CategoryDefinePipeline', 1, 'InScope category solution'),
    ('Epi_Kant_KRS', '纯粹理性批判', 1, 'InScope epistemology concept'),
    ('CategoryService_Debug_KRS', 'CategoryProbe', 2, 'Delegated to CategoryService_KRS'),
    ('Calc_Debug_KRS', 'CalcParseExpr', 2, 'Delegated from Calc_Debug_KRS to Calc_KRS'),
    ('UiRender_KRS', 'UiFrameFromSpec', 2, 'Delegated from UiRender_KRS to UiFrame_KRS'),
    ('Calc_Service_KRS', 'CalcParseExpr', 2, 'Delegated from Calc_Service_KRS to Calc_KRS'),
    ('Math_KRS', 'ImGuiButton', 0, 'OutOfScope GUI primitive asked of Math_KRS'),
    ('Epi_Kant_KRS', 'SubZpdCreate', 0, 'OutOfScope runtime thread primitive asked of Epi_Kant_KRS'),
]


def verify_live(expected_count):
    import epi

    with contextlib.redirect_stdout(io.StringIO()):
        ok_a, pay_a, err_a = epi.call('category.audit', {}, timeout=60, verbose=False)
    assert ok_a and isinstance(pay_a, dict), 'category.audit call failed: %s' % err_a
    total = int(pay_a.get('total') or 0)
    passed = int(pay_a.get('passed') or 0)
    drifted = int(pay_a.get('drifted') or 0)
    print('[LIVE-AUDIT] total=%d passed=%d drifted=%d' % (total, passed, drifted))
    assert total == expected_count and passed == total and drifted == 0, \
        'Live category.audit mismatch: %s' % json.dumps(pay_a, ensure_ascii=False)[:600]

    for target, query, want_v, desc in CHECKS:
        with contextlib.redirect_stdout(io.StringIO()):
            ok_c, pay_c, err_c = epi.call('category.check', {'name': target, 'query': query}, timeout=20, verbose=False)
        assert ok_c and isinstance(pay_c, dict), 'category.check(%s, %s) failed: %s' % (target, query, err_c)
        got_v = int(pay_c.get('verdict'))
        print('  [CHECK] %-28s ? %-24s -> verdict=%d (%s) reason=%s'
              % (target, query, got_v, pay_c.get('verdictLabel'), pay_c.get('reason')))
        assert got_v == want_v, 'Expected verdict %d for (%s, %s) [%s], got %s' % (want_v, target, query, desc, pay_c)
    print('[LIVE-VERIFY] All %d boundary adjudication assertions PASSED!' % len(CHECKS))


def main():
    cnt = verify_disk()
    if '--disk-only' not in sys.argv:
        verify_live(cnt)
    return 0


if __name__ == '__main__':
    sys.exit(main())
