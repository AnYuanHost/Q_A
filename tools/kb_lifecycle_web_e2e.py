# -*- coding: utf-8 -*-
"""知识库生命周期 Web 前后端 + 内核守护进程全栈 HTTP E2E 验证。

特点：
  - 使用独立沙盒副本（_dbgcase）启动 Service_Base.exe --daemon 与独立端口（默认 3889）的 Node server.js，
    绝不干扰主工作区交换目录或正在运行的 dist/Q_A_Service_* 实例；
  - 逐一实测 GET /api/v1/kbases/lifecycle 与 POST /api/v1/kbases/lifecycle 的全部核心能力：
    1) 104 条扩展名录与 18 种子边界读取（source == 'kernel'）；
    2) 自然语言特征指明（specify："计算器前后端服务知识库" -> Calc_Service_KRS）；
    3) 静态种子防卸载（Service_KRS -> code 403）与被依赖拦截（Calc_KRS -> code 409）；
    4) 级联逆拓扑卸载（Calc_KRS cascade=true -> code 201）；
    5) 拓扑依赖规划加载（load query="计算器前后端服务知识库" -> Calc_KRS + Calc_Service_KRS 重新挂载，code 103）；
    6) 双源同步路由更新与读取（route primaryChannel='server' <-> 'git'）；
    7) 版本检测（version -> UpToDate / localAhead）与发布登记（publish -> 递增线性版本 rev）。
"""
import json
import os
import shutil
import subprocess
import sys
import time
import urllib.error
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)

import dbg_case_run as dcr
import kb_lifecycle_e2e as kle
import kb_lifecycle_suite_gen as klsg


def http_json(base_url, method, path, body=None, timeout=45):
    data = None
    headers = {}
    if body is not None:
        data = json.dumps(body, ensure_ascii=False).encode('utf-8')
        headers['Content-Type'] = 'application/json; charset=utf-8'
    req = urllib.request.Request(base_url + path, data=data, headers=headers, method=method)
    with urllib.request.urlopen(req, timeout=timeout) as r:
        raw = r.read().decode('utf-8')
    j = json.loads(raw)
    assert j.get('ok'), '%s %s failed: %s' % (method, path, j)
    return j['data']


def main():
    port = 3889
    base_url = 'http://127.0.0.1:%d/api/v1' % port

    # 1. 准备独立沙盒目录并拉起内核 daemon
    kle.kill_any_service_base()
    already_staged = os.path.isfile(os.path.join(dcr.SANDBOX, 'KRS', 'Data', 'KB_Registry', 'kb_catalog.json'))
    exe_p = dcr.stage(reset=not already_staged)
    shutil.copy2(os.path.join(ROOT, 'x64', 'Release', 'Service_Base.exe'), exe_p)
    shutil.copy2(os.path.join(ROOT, 'x64', 'Debug', 'Service_Base.dll'),
                 os.path.join(dcr.SANDBOX, 'x64', 'Debug', 'Service_Base.dll'))
    kle.sync_dir_fast(os.path.join(ROOT, 'KRS', 'Data', 'KB_Registry'),
                      os.path.join(dcr.SANDBOX, 'KRS', 'Data', 'KB_Registry'))
    kle.sync_dir_fast(os.path.join(ROOT, 'KRS', 'Epi_Questions_KRS'),
                      os.path.join(dcr.SANDBOX, 'KRS', 'Epi_Questions_KRS'))
    sbx_krs = os.path.join(dcr.SANDBOX, 'KRS')
    ex_dir = os.path.join(sbx_krs, 'Service_Exchange')
    os.makedirs(os.path.join(ex_dir, 'requests'), exist_ok=True)
    os.makedirs(os.path.join(ex_dir, 'responses'), exist_ok=True)

    daemon_log = open(os.path.join(dcr.SANDBOX, 'web_e2e_daemon.log'), 'wb')
    daemon_proc = subprocess.Popen(
        [exe_p, '--daemon'],
        cwd=os.path.dirname(exe_p),
        stdout=daemon_log,
        stderr=subprocess.STDOUT,
    )

    node_log = open(os.path.join(dcr.SANDBOX, 'web_e2e_node.log'), 'wb')
    node_env = os.environ.copy()
    node_env['PORT'] = str(port)
    node_env['KERNEL_MODE'] = 'service'
    node_env['KRS_DIR'] = sbx_krs
    node_env['SERVICE_EXCHANGE_DIR'] = ex_dir
    node_env['QA_NO_SANDBOX_WARM'] = '1'
    server_js = os.path.join(ROOT, '前端网页', 'app', 'server', 'server.js')
    node_proc = subprocess.Popen(
        ['node', server_js],
        cwd=os.path.dirname(server_js),
        env=node_env,
        stdout=node_log,
        stderr=subprocess.STDOUT,
    )

    try:
        # 等待 Web 与内核双向握手就绪
        ready = False
        for _ in range(90):
            try:
                st = http_json(base_url, 'GET', '/status', timeout=5)
                if st.get('mode') == 'service' and st.get('kernelAlive'):
                    ready = True
                    break
            except Exception:
                pass
            time.sleep(0.5)
        assert ready, 'Web server + sandbox kernel daemon failed to reach kernelAlive=true'
        print('[WEB-E2E 0] /api/v1/status mode=service kernelAlive=True on port %d' % port)

        # 1) GET /kbases/lifecycle
        cat = http_json(base_url, 'GET', '/kbases/lifecycle?reload=1')
        print('[WEB-E2E 1] GET /kbases/lifecycle -> source=%s total=%d seeds=%d mounted=%d'
              % (cat.get('source'), cat.get('total'), cat.get('seeds'), cat.get('mounted')))
        assert cat.get('source') == 'kernel'
        assert cat.get('total') >= 104 and cat.get('seeds') == 18

        # 2) POST specify (自然语言特征评分)
        spec = http_json(base_url, 'POST', '/kbases/lifecycle', {
            'action': 'specify',
            'query': '计算器前后端服务知识库',
            'mode': 'AILlmSelect',
        })
        print('[WEB-E2E 2] POST specify("计算器前后端服务知识库") -> kbId=%s score=%s'
              % (spec.get('kbId'), spec.get('score')))
        assert spec.get('ok') and spec.get('kbId') == 'Calc_Service_KRS'

        # 3) POST unload (403 seed protection & 409 reverse-dependency block & 201 cascade unload)
        u_seed = http_json(base_url, 'POST', '/kbases/lifecycle', {
            'action': 'unload',
            'kbId': 'Service_KRS',
            'cascade': False,
        })
        print('[WEB-E2E 3a] POST unload seed Service_KRS -> code=%s summary=%s'
              % (u_seed.get('code'), u_seed.get('summary')))
        assert u_seed.get('code') == 403

        u_blk = http_json(base_url, 'POST', '/kbases/lifecycle', {
            'action': 'unload',
            'kbId': 'Calc_KRS',
            'cascade': False,
        })
        print('[WEB-E2E 3b] POST unload referenced Calc_KRS (cascade=false) -> code=%s firstDep=%s'
              % (u_blk.get('code'), u_blk.get('firstDependent')))
        assert u_blk.get('code') == 409 and u_blk.get('firstDependent')

        u_cas = http_json(base_url, 'POST', '/kbases/lifecycle', {
            'action': 'unload',
            'kbId': 'Calc_KRS',
            'cascade': True,
        })
        print('[WEB-E2E 3c] POST unload Calc_KRS (cascade=true) -> code=%s unloadedCount=%s'
              % (u_cas.get('code'), u_cas.get('unloadedCount')))
        assert u_cas.get('code') == 201 and u_cas.get('unloadedCount') >= 2

        # 4) POST load (自然语言指明 -> DAG 拓扑重挂载 Calc_KRS + Calc_Service_KRS)
        ld = http_json(base_url, 'POST', '/kbases/lifecycle', {
            'action': 'load',
            'query': '计算器前后端服务知识库',
            'mode': 'AILlmSelect',
        })
        print('[WEB-E2E 4] POST load("计算器前后端服务知识库") -> code=%s kbId=%s loaded=%s'
              % (ld.get('code'), ld.get('kbId'), ld.get('loadedKBs')))
        assert ld.get('ok') and ld.get('code') == 103
        assert 'Calc_KRS' in (ld.get('loadedKBs') or []) and 'Calc_Service_KRS' in (ld.get('loadedKBs') or [])

        # 5) POST route + version + publish
        rt = http_json(base_url, 'POST', '/kbases/lifecycle', {
            'action': 'route',
            'primaryChannel': 'server',
            'gitEnabled': True,
            'serverEnabled': True,
        })
        print('[WEB-E2E 5a] POST route -> primary=%s fallback=%s'
              % (rt.get('primaryChannel'), rt.get('fallbackChannel')))
        assert rt.get('primaryChannel') == 'server' and rt.get('fallbackChannel') == 'git'

        vc = http_json(base_url, 'POST', '/kbases/lifecycle', {
            'action': 'version',
            'kbId': 'Epi_Questions_KRS',
            'applyUpdate': False,
        })
        print('[WEB-E2E 5b] POST version(Epi_Questions_KRS) -> localRev=%s action=%s'
              % (vc.get('localRev'), vc.get('action')))
        assert vc.get('ok') and vc.get('localRev') >= 1

        klsg.write_no_bom(os.path.join(sbx_krs, 'Epi_Questions_KRS', '_web_pub_note.txt'), 'web publish v1.1.0\n')
        pub = http_json(base_url, 'POST', '/kbases/lifecycle', {
            'action': 'publish',
            'kbId': 'Epi_Questions_KRS',
            'semver': '1.1.0',
            'exportRemote': False,
        })
        print('[WEB-E2E 5c] POST publish(Epi_Questions_KRS, 1.1.0) -> rev=%s semver=%s'
              % (pub.get('rev'), pub.get('semver')))
        assert pub.get('ok') and pub.get('rev') == 2 and pub.get('semver') == '1.1.0'

        print('=================================================================')
        print('ALL WEB FRONTEND <-> NODE <-> KERNEL LIFECYCLE E2E CHECKS PASSED!')
        print('=================================================================')
        return 0
    finally:
        for p in (node_proc, daemon_proc):
            try:
                p.terminate()
                p.wait(timeout=5)
            except Exception:
                try:
                    p.kill()
                except Exception:
                    pass
        daemon_log.close()
        node_log.close()
        kle.kill_any_service_base()


if __name__ == '__main__':
    sys.exit(main())
