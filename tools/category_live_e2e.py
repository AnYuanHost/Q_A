# -*- coding: utf-8 -*-
"""双环境在线实测：经前端 HTTP 接口验证范畴服务（需已 start-all.ps1 -NoBrowser 启动）。

用法：python -X utf8 tools/category_live_e2e.py [--port 3789]
"""
import json
import sys
import urllib.parse
import urllib.request

PORT = 3789
if '--port' in sys.argv:
    PORT = int(sys.argv[sys.argv.index('--port') + 1])
BASE = 'http://127.0.0.1:%d/api/v1' % PORT


def get(path, timeout=60):
    with urllib.request.urlopen(BASE + path, timeout=timeout) as r:
        j = json.loads(r.read().decode('utf-8'))
    assert j.get('ok'), '%s -> %s' % (path, j)
    return j['data']


def main():
    cats = get('/kbases/categories')
    print('[E2E] categories source=%s total=%s categorized=%s'
          % (cats.get('source'), cats.get('total'), cats.get('categorized')))
    assert cats['total'] == cats['categorized'] and cats['total'] >= 89, 'not all KBs categorized'
    checks = [
        ('Service_KRS', 'ServicePack', 1),
        ('CategoryService_Debug_KRS', 'CategoryProbe', 2),
        ('Math_KRS', 'ImGuiButton', 0),
    ]
    for nm, q, want in checks:
        r = get('/kbases/category-check?name=%s&query=%s' % (urllib.parse.quote(nm), urllib.parse.quote(q)))
        print('[E2E] %-26s ? %-14s -> %s (%s)' % (nm, q, r.get('verdict'), r.get('reason')))
        assert int(r['verdict']) == want
    dep = get('/kbases/depend')
    print('[E2E] depend libs=%s edges=%s connInfo=%s'
          % (dep['stats']['libs'], dep['stats']['edges'], dep['basis'].get('connInfoObjects')))
    assert dep['stats']['libs'] >= 89
    print('[E2E] PASS')
    return 0


if __name__ == '__main__':
    sys.exit(main())
