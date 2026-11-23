# -*- coding: utf-8 -*-
"""把"剥离了收尾节点"的方案批量重新编译归档（按 owners 表定位所属库）。

为什么需要：源码（KRS/Data/KRS_Solution/*.lan|.pi）改了之后，归档副本还是旧图；
前端的"在库方案"与 BSDM 挂接读的是归档。这里按 `/api/v1/solutions/owners`
给出的 owner（baseName + archive SI）反推库的 entry/offset，再逐条重编归档，
最后用 ws.sol.list 回读 hasLan/hasPi。

用法：
  python -X utf8 tools/rearchive_semrelease_set.py            # 全量
  python -X utf8 tools/rearchive_semrelease_set.py --limit 10 # 只做前 N 个（试跑）
"""
import contextlib
import io
import json
import os
import re
import sys
import time
import urllib.request

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi

SRC = r'..\..\KRS\Data\KRS_Solution'
PORT = 3789


def api(path):
    req = urllib.request.Request('http://127.0.0.1:%d%s' % (PORT, path))
    op = urllib.request.build_opener(urllib.request.ProxyHandler({}))
    with op.open(req, timeout=60) as r:
        return json.loads(r.read().decode())


def quiet(op, p, timeout=180):
    with contextlib.redirect_stdout(io.StringIO()):
        return epi.call(op, p, timeout=timeout, verbose=False)


def changed_stems():
    import subprocess
    out = subprocess.run(['git', 'diff', '--name-only', 'HEAD', '--',
                          'KRS/Data/KRS_Solution'],
                         capture_output=True, text=True).stdout
    stems = set()
    for line in out.splitlines():
        n = os.path.basename(line.strip())
        if n.endswith('.lan') or n.endswith('.pi'):
            stems.add(n.rsplit('.', 1)[0])
    return sorted(stems)


def main():
    limit = 0
    if '--limit' in sys.argv:
        limit = int(sys.argv[sys.argv.index('--limit') + 1])
    stems = changed_stems()
    if limit:
        stems = stems[:limit]
    print('待重归档 %d 个方案' % len(stems))

    owners = (api('/api/v1/solutions/owners').get('data') or {})
    # stem(小写去分隔) -> owner
    omap = {}
    for key in ('rows', 'conflicts'):
        for it in owners.get(key) or []:
            st = (it.get('stem') or '').strip()
            ow = it.get('owner') or {}
            if st and ow:
                # owners 的 stem 做了归一化（小写+去分隔），这里同口径比对
                omap[re.sub(r'[^a-z0-9]', '', st.lower())] = ow
    kb = (api('/api/v1/kbase/list').get('data') or {}) if False else None
    ok_kb, kbpay, _ = quiet('kbase.list', {}, timeout=120)
    ctx_by_name, id_by_name, ctx_by_id = {}, {}, {}
    lst = kbpay if isinstance(kbpay, list) else (kbpay or {}).get('kbs') or []
    for e in lst:
        if not isinstance(e, dict):
            continue
        nm = e.get('name') or ''
        ctx_by_name[nm] = e.get('context')
        id_by_name[nm] = e.get('id')
        id_by_name[nm.lower()] = e.get('id')
        ctx_by_id[e.get('id')] = e.get('context')

    done, fail, skip = 0, [], []
    for st in stems:
        ow = omap.get(re.sub(r'[^a-z0-9]', '', st.lower()))
        if not ow:
            skip.append((st, 'no-owner'))
            continue
        base = ow.get('baseName') or ''
        si = ow.get('si') or 0
        entry = id_by_name.get(base) or id_by_name.get(str(base).lower())
        if not entry and ow.get('dirRel'):
            entry = id_by_name.get(ow.get('dirRel')) or id_by_name.get(
                str(ow.get('dirRel')).lower())
        if not base or not si or not entry:
            skip.append((st, 'no-lib entry=%s si=%s' % (entry, si)))
            continue
        off = si - 0x8100
        folder = '..\\..\\KRS\\%s' % base
        # 归档名用磁盘上的原始大小写
        name = st
        p = {'lan': SRC + '\\' + name + '.lan', 'pi': SRC + '\\' + name + '.pi',
             'name': name, 'kbFolder': folder, 'kbOffset': off,
             'entry': entry, 'context': ctx_by_id.get(entry) or ctx_by_name.get(base),
             'attachNow': 1}
        okc, _, errc = quiet('ws.sol.compile', p)
        if not okc:
            fail.append((name, 'compile:' + str(errc)))
            continue
        oka, _, erra = quiet('ws.sol.archive', p)
        if not oka:
            fail.append((name, 'archive:' + str(erra)))
            continue
        done += 1
        if done % 10 == 0:
            print('  ...已归档 %d' % done)
        time.sleep(0.15)
    print('\n成功 %d / 失败 %d / 跳过 %d' % (done, len(fail), len(skip)))
    for n, why in fail[:12]:
        print('   FAIL %-38s %s' % (n, why))
    for n, why in skip[:12]:
        print('   SKIP %-38s %s' % (n, why))
    return 0 if not fail else 1


if __name__ == '__main__':
    sys.exit(main())