# -*- coding: utf-8 -*-
"""建「计算器前后端服务知识库」并挂载。"""
import sys, os, io, contextlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import epi


def main():
    name = '计算器前后端服务知识库'
    with contextlib.redirect_stdout(io.StringIO()):
        ok, rows, _ = epi.call('kbase.list', {}, verbose=False)
    for r in (rows or []):
        d = dict(r)
        if d.get('name') == name:
            print('exists entry=%s ctx=%s objs=%s dep=%s' %
                  (d['id'], d.get('context'), d.get('objects'), d.get('depends')))
            return 0
    params = {
        'name': name,
        'folder': '..' + chr(92) + '..' + chr(92) + 'KRS' + chr(92) + 'Calc_Service_KRS',
        'offset': 0x340000,
        'depends': [66139, 65623],
    }
    with contextlib.redirect_stdout(io.StringIO()):
        r = epi.call('assist.kb.create', params, verbose=False)
    print('create ok=%s err=%s pay=%s' % (r[0], r[2], str(r[1])[:120]))
    with contextlib.redirect_stdout(io.StringIO()):
        ok, rows, _ = epi.call('kbase.list', {}, verbose=False)
    for rr in (rows or []):
        d = dict(rr)
        if d.get('name') == name:
            print('created entry=%s ctx=%s objs=%s dep=%s' %
                  (d['id'], d.get('context'), d.get('objects'), d.get('depends')))
    return 0


if __name__ == '__main__':
    sys.exit(main())