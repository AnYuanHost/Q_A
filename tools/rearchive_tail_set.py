# -*- coding: utf-8 -*-
"""批量重归档 + 去重（先加后删，最后重启校验）。

流程（针对"改过源码的那批方案"）：
  1. 用 /api/v1/solutions/owners 一次性拿到每个 stem 的所属库（baseName + 归档 SI）；
     si → 段基址 OffU = (si & 0xFFFF0000) - 0x8000（DictObjSI = OffU + 0x8100）。
  2. 逐条 ws.sol.compile + ws.sol.archive（archive 是**新增**一组对象，不覆盖）。
  3. 对每个被触碰的库跑一次 ws.sol.list：同名多组的，保留最大 SI（刚归档的那组），
     其余 kb.obj.remove{entry,si} + 删 <si>.txt。
  4. 提示重启；重启后 tools/verify_archive.py 回读校验。

用法：
  python -X utf8 tools/rearchive_tail_set.py --stems-from-git <commit>
  python -X utf8 tools/rearchive_tail_set.py --stem CalcCompute
"""
import contextlib
import io
import json
import os
import re
import subprocess
import sys
import time
import urllib.request

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

SRC = r'..\..\KRS\Data\KRS_Solution'
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PORT = 3789


def quiet(op, p, timeout=240):
    with contextlib.redirect_stdout(io.StringIO()):
        return epi.call(op, p, timeout=timeout, verbose=False)


def api(path, timeout=120):
    req = urllib.request.Request('http://127.0.0.1:%d%s' % (PORT, path))
    op = urllib.request.build_opener(urllib.request.ProxyHandler({}))
    with op.open(req, timeout=timeout) as r:
        return json.loads(r.read().decode())


def norm(s):
    return re.sub(r'[^a-z0-9]', '', (s or '').lower())


def stems_of(commit):
    out = subprocess.run(['git', 'show', '--name-only', '--pretty=', commit],
                         capture_output=True, text=True).stdout
    stems = set()
    for line in out.splitlines():
        if 'KRS/Data/KRS_Solution/' not in line:
            continue
        n = os.path.basename(line.strip())
        if n.endswith('.lan') or n.endswith('.pi'):
            stems.add(n.rsplit('.', 1)[0])
    return sorted(stems)


def main():
    a = sys.argv[1:]
    stems = []
    if '--stems-from-git' in a:
        stems = stems_of(a[a.index('--stems-from-git') + 1])
    stems += [a[i + 1] for i, x in enumerate(a) if x == '--stem']
    if not stems:
        print(__doc__)
        return 2
    stems = sorted(set(stems))
    print('待处理 %d 个方案' % len(stems))

    owners = (api('/api/v1/solutions/owners').get('data') or {})
    omap = {}
    for key in ('rows', 'conflicts'):
        for it in owners.get(key) or []:
            st = it.get('stem') or ''
            ow = it.get('owner') or {}
            if st and ow:
                omap[norm(st)] = ow

    ok_kb, kbpay, _ = quiet('kbase.list', {}, timeout=180)
    lst = kbpay if isinstance(kbpay, list) else (kbpay or {}).get('kbs') or []
    id_by_name = {}
    ctx_by_id = {}
    for e in lst:
        if isinstance(e, dict):
            id_by_name[norm(e.get('name'))] = e.get('id')
            ctx_by_id[e.get('id')] = e.get('context')

    dedupe_only = '--dedupe-only' in a
    done, skip, fail = 0, [], []
    touched = {}
    for i, st in enumerate(stems, 1):
        ow = omap.get(norm(st))
        if not ow:
            skip.append((st, 'no-owner'))
            continue
        base = ow.get('baseName') or ''
        # owners 的 baseId 就是库 entry（baseName 是目录/中文名，不一定等于
        # kbase.list 里的 name，别拿它反查）
        # baseId 可能是 slug（"calc-krs"），必须落成数字 entry，否则
        # ws.sol.archive 的 ISID 扩尾被跳过 → archive_unreachable（实测
        # [ISE] gate ... entry=0）。数字优先，其次按 baseName/dirRel 反查。
        raw = ow.get('baseId')
        entry = raw if isinstance(raw, int) else None
        if entry is None:
            try:
                entry = int(str(raw))
            except (TypeError, ValueError):
                entry = id_by_name.get(norm(base)) or id_by_name.get(norm(ow.get('dirRel')))
        si = ow.get('si') or 0
        if not entry:
            skip.append((st, 'no-lib'))
            continue
        ctx = ctx_by_id.get(entry) or ctx_by_id.get(int(entry)) if entry else None
        # DictObjSI = OffU + 0x8100 → 掩掉低 16 位即段基址（0x8100 不进位到高位）
        off = (si & 0xFFFF0000) if si else 0
        prm = {'lan': SRC + '\\' + st + '.lan', 'pi': SRC + '\\' + st + '.pi',
               'name': st, 'kbFolder': '..\\..\\KRS\\' + base,
               'kbOffset': off, 'entry': entry, 'context': ctx}
        if dedupe_only:
            touched[entry] = (base, ctx)
            continue
        okc, _, errc = quiet('ws.sol.compile', prm)
        if not okc:
            fail.append((st, 'compile:' + str(errc)))
            continue
        oka, _, erra = quiet('ws.sol.archive', prm)
        if not oka:
            fail.append((st, 'archive:' + str(erra)))
            continue
        done += 1
        touched[entry] = (base, ctx)
        if i % 10 == 0:
            print('  ...归档 %d/%d' % (i, len(stems)))
        time.sleep(0.1)
    print('归档成功 %d / 失败 %d / 跳过 %d' % (done, len(fail), len(skip)))
    for n, why in fail[:8]:
        print('   FAIL %-36s %s' % (n, why))
    for n, why in skip[:8]:
        print('   SKIP %-36s %s' % (n, why))

    # ---- 去重：同名多组只留最大 SI ----
    print('== 去重（%d 个库）==' % len(touched))
    removed = 0
    for entry, (base, ctx) in touched.items():
        sols = []
        okL, payL, _ = quiet('ws.sol.list', {'context': ctx}, timeout=240)
        for s in (payL or {}).get('solutions') or []:
            nm = (s.get('name') or '').strip()
            si = s.get('archiveSI')
            if nm and si:
                sols.append((nm, si))
        groups = {}
        for nm, si in sols:
            groups.setdefault(nm, []).append(si)
        for nm, sis in groups.items():
            if len(sis) <= 1:
                continue
            sis.sort()
            for old in sis[:-1]:      # 保留最大（本次新归档）
                okr, _, errr = quiet('kb.obj.remove',
                                     {'entry': entry, 'si': old}, timeout=120)
                path = os.path.join(ROOT, 'KRS', base, '%d.txt' % old)
                try:
                    os.remove(path)
                except OSError:
                    pass
                if okr:
                    removed += 1
                else:
                    print('   remove FAIL %s si=%d %s' % (nm, old, errr))
    print('删除重复归档对象 %d 个' % removed)
    print('下一步：stop-all → start-all，然后跑 tools/verify_archive.py 校验')
    return 0


if __name__ == '__main__':
    sys.exit(main())