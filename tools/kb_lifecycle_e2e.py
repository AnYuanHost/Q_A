# -*- coding: utf-8 -*-
"""End-to-End Verification Suite for the 8-KB Lifecycle & Ecosystem Knowledge Base Cluster.

Verifies every manuscript pipeline inside an isolated sandbox daemon:
1. Kernel 65558.txt seed decoupling (only 18 seeds in 65558.txt; 86+ dynamic KBs in kb_catalog.json;
   zero byte modification to KRS_Base/65558.txt, 65537.txt, 65539.txt across all dynamic operations).
2. KBUnloadFlow_KRS: seed protection (403), reverse-dependency block (409), and cascade unload (201).
3. KBLoadFlow_KRS + KBDepend_KRS + KBEntry_KRS: feature/LLM target specification -> DAG topological
   plan -> idempotent KBLoadOnly (100 for mounted, 101..104 for unmounted) -> custom branch filter.
4. KBComm_KRS + KBSync_KRS: real git.exe single-repo sparse-subdirectory pull, Pull-Then-Load on
   unlocalized KB, Filter 2 Priority-Inversion fallback (git fail -> server pull), and double-fail 500.
5. KBPublish_KRS + KBVersion_KRS: new KB anchor allocation / linear rev bump + hot version update
   (unload -> pull -> stamp sync -> reload) on a mounted KB.
"""
import base64
import hashlib
import json
import os
import shutil
import struct
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)

import dbg_case_run as dcr
import epi
import kb_lifecycle_suite_gen as klsg


def out(msg):
    print(msg, flush=True)


def sha256_file(path):
    return hashlib.sha256(open(path, 'rb').read()).hexdigest()


def kill_any_service_base():
    subprocess.run(
        ['powershell', '-NoProfile', '-Command',
         "Get-CimInstance Win32_Process -Filter \"Name='Service_Base.exe'\" -ErrorAction SilentlyContinue | "
         "Where-Object { $_.ExecutablePath -notlike '*\\dist\\*' } | "
         "ForEach-Object { Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue }"],
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    )


def decode_var_uint(v):
    if not isinstance(v, dict):
        return None
    if isinstance(v.get('value'), int):
        return v['value']
    b64 = v.get('data')
    if isinstance(b64, str) and b64:
        raw = base64.b64decode(b64)
        if len(raw) == 4:
            return struct.unpack('<I', raw)[0]
    return None


def sync_dir_fast(src, dst):
    if os.path.isdir(dst):
        shutil.rmtree(dst)
    shutil.copytree(src, dst)


def spawn_sandbox_daemon():
    kill_any_service_base()
    already_staged = os.path.isfile(os.path.join(dcr.SANDBOX, 'KRS', 'Data', 'KB_Registry', 'kb_catalog.json'))
    exe = dcr.stage(reset=not already_staged)
    if already_staged:
        sync_rels = [
            os.path.join('KRS', 'KRS_Base'),
            os.path.join('KRS', 'Data', 'KB_Registry'),
            os.path.join('KRS', 'Data', 'KRS_Solution'),
            os.path.join('KRS', 'Epi_Questions_KRS'),
        ]
        for cdef in klsg.SUITE_CORE_DEFS:
            sync_rels.append(os.path.join('KRS', cdef['dir']))
            sync_rels.append(os.path.join('KRS', cdef['dbg_dir']))
        for rel in sync_rels:
            sync_dir_fast(os.path.join(ROOT, rel), os.path.join(dcr.SANDBOX, rel))
    sbx_staging = os.path.join(dcr.SANDBOX, 'KRS', 'Data', 'KB_Staging')
    if os.path.isdir(sbx_staging):
        shutil.rmtree(sbx_staging, ignore_errors=True)
    cwd = os.path.dirname(exe)
    exch = dcr.EXCHANGE
    for sub in ('requests', 'responses'):
        d = os.path.join(exch, sub)
        os.makedirs(d, exist_ok=True)
        for fn in os.listdir(d):
            try:
                os.remove(os.path.join(d, fn))
            except OSError:
                pass
    own = os.path.join(exch, 'owner.txt')
    if os.path.exists(own):
        try:
            os.remove(own)
        except OSError:
            pass
    log_path = os.path.join(dcr.SANDBOX, 'kb_lifecycle_e2e.log')
    logf = open(log_path, 'wb')
    env = dict(os.environ, QI_GUI_HEADLESS='1', QA_ALLOW_ALL_POST='1')
    proc = subprocess.Popen([exe, '--daemon', '--sandbox'], cwd=cwd, env=env, stdout=logf, stderr=subprocess.STDOUT)
    os.environ['SVC_EXCHANGE_DIR'] = exch
    import svc
    svc.REQD = os.path.join(exch, 'requests')
    svc.RSPD = os.path.join(exch, 'responses')
    for _ in range(80):
        time.sleep(0.4)
        try:
            ok, _ = svc.call('service.ping', {}, timeout=3, quiet=True)
            if ok:
                return proc, logf, log_path, svc
        except Exception:
            pass
    proc.kill()
    logf.close()
    raise RuntimeError('Sandbox daemon failed to respond to ping')


def call_py(svc, op, params=None, timeout=60):
    ok, pay = svc.call(op, params or {}, timeout=timeout, quiet=True)
    return ok, (epi.to_py(pay) if ok and pay is not None else pay)


_FIRST_INSPIRE_DONE = False
_CREATED_TEMP_FILES = []
_CREATED_TEMP_DIRS = []
_CALLER_LOGIN_SEQ = [244]


def run_caller_solution(svc, caller_stem, lan_lines, pi_lines, max_steps=100, expect_code=None, timeout=120):
    global _FIRST_INSPIRE_DONE
    sol_dir = os.path.join(dcr.SANDBOX, 'KRS', 'Data', 'KRS_Solution')
    lan_p = os.path.join(sol_dir, caller_stem + '.lan')
    pi_p = os.path.join(sol_dir, caller_stem + '.pi')

    # Ensure Graph-1 header uses `( DummyIn )` so all caller Common inputs (!P.Rsv) are seeded by InitSandboxCommonVars!
    # Also ensure Graph-2 Node 1 is a `Tractable` node (`CopyElement DummyIn DummyPre Tractable`) if Node 1 was `Untractable`!
    adj_lan = list(lan_lines)
    if len(adj_lan) >= 4 and adj_lan[0].strip() == '{':
        adj_lan[2] = '\t( DummyIn )'
    close_g1 = next((i for i, ln in enumerate(adj_lan) if ln.strip() == '}'), -1)
    if close_g1 >= 0 and len(adj_lan) > close_g1 + 5 and adj_lan[close_g1 + 5].strip() != 'Tractable':
        adj_lan = (
            adj_lan[:close_g1 + 2]
            + ['\tCopyElement', '\tDummyIn', '\tDummyPre', '\tTractable']
            + adj_lan[close_g1 + 2:]
        )

    norm_pi = [
        'DummyIn String DummyVal_%s Unlimited Common' % caller_stem,
        'DummyPre String Slot_DummyPre_%s Unlimited Login' % caller_stem,
    ]
    login_uint_names = []
    for raw_ln in pi_lines:
        parts = raw_ln.strip().split()
        if len(parts) == 5 and parts[0] == 'DummyIn':
            continue
        if len(parts) == 5 and parts[3] == 'Unlimited' and parts[4] == 'Login':
            p_nm, p_ty, _, _, _ = parts
            if p_ty in ('UInt', 'String'):
                if p_ty == 'UInt':
                    login_uint_names.append(p_nm)
                norm_pi.append('%s String Slot_%s_%s Unlimited Login' % (p_nm, p_nm, caller_stem))
                continue
        norm_pi.append(raw_ln)
    # Keep EmptyElement on line 0
    empty_lns = [x for x in norm_pi if x.startswith('EmptyElement ')]
    other_lns = [x for x in norm_pi if not x.startswith('EmptyElement ')]
    norm_pi = empty_lns + other_lns

    klsg.write_no_bom(lan_p, '\n'.join(adj_lan) + '\n')
    klsg.write_no_bom(pi_p, '\n'.join(norm_pi) + '\n')
    _CREATED_TEMP_FILES.extend([lan_p, pi_p])

    attach_flag = 0 if _FIRST_INSPIRE_DONE else 1
    _FIRST_INSPIRE_DONE = True
    if expect_code is not None:
        expect_probe = {'OutCode': int(expect_code)}
        stop_flag = 1
    else:
        expect_probe = {nm: 0 for nm in (login_uint_names or ['OutCode'])}
        stop_flag = 0
    ok_c, pay_c = call_py(svc, 'sandbox.dbg.case', {
        'name': caller_stem,
        'stem': caller_stem,
        'rounds': max_steps,
        'attach': attach_flag,
        'stopOnExpect': stop_flag,
        'args': {},
        'expect': expect_probe,
        'stubs': {},
    }, timeout=timeout)
    assert ok_c and isinstance(pay_c, dict), 'sandbox.dbg.case %s failed: %s' % (caller_stem, pay_c)

    last_vars = {}
    for rep in (pay_c.get('reports') or []):
        if isinstance(rep, dict) and rep.get('name') and rep.get('present'):
            got_v = rep.get('got')
            if isinstance(got_v, int):
                last_vars[rep['name']] = {'name': rep['name'], 'value': got_v, 'size': 4}
    return last_vars, pay_c


def catalog_map(svc, reload_disk=False):
    ok, pay = call_py(svc, 'kb.catalog.list', {'reload': reload_disk})
    assert ok and isinstance(pay, dict), 'kb.catalog.list failed: %s' % (pay,)
    return {e['kbId']: e for e in (pay.get('entries') or []) if isinstance(e, dict) and e.get('kbId')}


def setup_remote_git_and_server_fixtures(sbx_krs):
    """Creates a REAL git repository (git init + commit) with single-repo sparse layout:
      kb_catalog.remote.json
      packages/Epi_Questions_KRS/merged.txt (+ _version.txt)
    outside the parent git working tree (under OS temp) so nested .git/config writes are unrestricted,
    plus a mirror Server share directory for priority-inversion fallback verification!"""
    import tempfile
    legacy_git = os.path.join(sbx_krs, 'Data', 'KB_RemoteGitRepo')
    if os.path.isdir(legacy_git):
        shutil.rmtree(legacy_git, ignore_errors=True)
    git_repo = os.path.join(tempfile.gettempdir(), 'qa_kb_e2e_remote_git_%d' % os.getpid())
    srv_share = os.path.join(tempfile.gettempdir(), 'qa_kb_e2e_remote_srv_%d' % os.getpid())
    _CREATED_TEMP_DIRS.extend([git_repo, srv_share])
    for d in (git_repo, srv_share):
        if os.path.isdir(d):
            shutil.rmtree(d)
        os.makedirs(d, exist_ok=True)

    # Use an existing pure-data KB (Form_KRS) inside sandbox as our remote-only test target:
    # Unmount Form_KRS or create RemoteDemo_KRS package using Epi_Questions_KRS payload
    # Actually, let's test with a REAL catalog KB (`Epi_Questions_KRS`):
    # In Test 4 we first unload `Epi_Questions_KRS`, delete `KRS/Epi_Questions_KRS` from local sandbox disk,
    # and pull `packages/Epi_Questions_KRS/` back from the real Git sparse repo (and Server backup)!
    src_kb_id = 'Epi_Questions_KRS'
    src_kb_dir = os.path.join(sbx_krs, src_kb_id)
    assert os.path.isdir(src_kb_dir), 'Missing %s in sandbox' % src_kb_dir

    for root_dst in (git_repo, srv_share):
        pkg_dst = os.path.join(root_dst, 'packages', src_kb_id)
        shutil.copytree(src_kb_dir, pkg_dst)

    cat_raw = json.load(open(os.path.join(sbx_krs, 'Data', 'KB_Registry', 'kb_catalog.json'), encoding='utf-8'))
    target_entry = [e for e in cat_raw['entries'] if e['kbId'] == src_kb_id][0]
    remote_roster = {
        'schemaVersion': 1,
        'entries': [target_entry],
    }
    for root_dst in (git_repo, srv_share):
        klsg.write_no_bom(os.path.join(root_dst, 'kb_catalog.remote.json'),
                          json.dumps(remote_roster, ensure_ascii=False, indent=2) + '\n')

    # Initialize real Git repository and commit (core.autocrlf=false preserves exact byte SHA-256)!
    subprocess.check_call(['git', 'init'], cwd=git_repo, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    subprocess.check_call(['git', 'config', 'core.autocrlf', 'false'], cwd=git_repo)
    subprocess.check_call(['git', 'config', 'user.email', 'qa@local.test'], cwd=git_repo)
    subprocess.check_call(['git', 'config', 'user.name', 'QA Test'], cwd=git_repo)
    subprocess.check_call(['git', 'add', '.'], cwd=git_repo)
    subprocess.check_call(['git', 'commit', '-m', 'Initial remote KB registry'], cwd=git_repo,
                          stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    return src_kb_id, git_repo, srv_share, target_entry


def main():
    # Pre-check main workspace 65558.txt seed slimming!
    _, _, main_65558_items = klsg.parse_full_65558_records(os.path.join(ROOT, 'KRS', 'KRS_Base', '65558.txt'))
    out('[CHECK 0] Main workspace 65558.txt entry count = %d (expected %d seed KBs)'
        % (len(main_65558_items), len(klsg.SEED_KB_DIRS)))
    assert len(main_65558_items) == len(klsg.SEED_KB_DIRS), (
        'Expected 65558.txt to hold exactly %d seed KBs, got %d' % (len(klsg.SEED_KB_DIRS), len(main_65558_items))
    )

    proc, logf, log_path, svc = spawn_sandbox_daemon()
    try:
        sbx_krs = os.path.join(dcr.SANDBOX, 'KRS')
        f_65558 = os.path.join(sbx_krs, 'KRS_Base', '65558.txt')
        f_65537 = os.path.join(sbx_krs, 'KRS_Base', '65537.txt')
        f_65539 = os.path.join(sbx_krs, 'KRS_Base', '65539.txt')
        sha_before = (sha256_file(f_65558), sha256_file(f_65537), sha256_file(f_65539))

        # ---------------------------------------------------------------------
        # TEST 1: Catalog Auto-Mount & Runtime Visibility
        # ---------------------------------------------------------------------
        cmap = catalog_map(svc, reload_disk=True)
        mounted_cnt = sum(1 for e in cmap.values() if e.get('isMounted'))
        out('[TEST 1] Catalog total=%d mounted=%d (Calc_KRS mounted=%s)'
            % (len(cmap), mounted_cnt, cmap['Calc_KRS']['isMounted']))
        assert len(cmap) >= 100 and cmap['Calc_KRS']['isMounted'] == 1
        assert cmap['Calc_Service_KRS']['isMounted'] == 1

        # ---------------------------------------------------------------------
        # TEST 2: KBUnloadFlow_KRS — Seed Protection (403), Reverse-Ref Block (409), Cascade Unload (201)
        # ---------------------------------------------------------------------
        # 2a) Protected seed guard -> 403
        v_seed, n_seed = run_caller_solution(svc, 'E2ECallerUnloadSeed', [
            '{', '\tE2ECallerUnloadSeed', '\t( DummyIn )', '\tOutCode', '\tPending', '}',
            '{',
            '\tKBUnloadRequest', '\t( SeedId PolZero )', '\tOutCode', '\tUntractable',
            '}',
        ], [
            'EmptyElement EmptyElement Null Unlimited Common',
            'SeedId String Service_KRS Unlimited Common',
            'PolZero String 0 Unlimited Common',
            'OutCode UInt 701 Unlimited Login',
        ], expect_code=403)
        code_seed = decode_var_uint(v_seed.get('OutCode'))
        out('[TEST 2a] Unload seed Service_KRS -> code=%s (expect 403)' % code_seed)
        if code_seed != 403:
            out('  [DIAG 2a] seen_nodes = %s' % (n_seed,))
            out('  [DIAG 2a] vars = %s' % ({k: decode_var_uint(val) or val for k, val in v_seed.items()},))
        assert code_seed == 403

        # 2b) Reverse-dependency block (Calc_KRS is referenced by Calc_Service_KRS & Calc_Debug_KRS) -> 409
        v_blk, pay_blk = run_caller_solution(svc, 'E2ECallerUnloadBlocked', [
            '{', '\tE2ECallerUnloadBlocked', '\t( DummyIn )', '\tOutCode', '\tPending', '}',
            '{',
            '\tKBUnloadRequest', '\t( CalcId PolZero )', '\tOutCode', '\tUntractable',
            '}',
        ], [
            'EmptyElement EmptyElement Null Unlimited Common',
            'CalcId String Calc_KRS Unlimited Common',
            'PolZero String 0 Unlimited Common',
            'OutCode UInt 702 Unlimited Login',
        ], expect_code=409)
        code_blk = decode_var_uint(v_blk.get('OutCode'))
        out('[TEST 2b] Unload referenced Calc_KRS (policy=0) -> code=%s (expect 409)' % code_blk)
        if code_blk != 409:
            out('  [DIAG 2b] rounds=%s finished=%s vars=%s' % (
                pay_blk.get('rounds'), pay_blk.get('finished'),
                [(x.get('name'), decode_var_uint(x), x.get('data')) for x in (pay_blk.get('vars') or [])],
            ))
        assert code_blk == 409

        # 2c) Cascade reverse-dependency unload (policy=1) -> unloads Calc_Service_KRS & Calc_Debug_KRS then Calc_KRS -> 201
        v_cas, pay_cas = run_caller_solution(svc, 'E2ECallerUnloadCascade', [
            '{', '\tE2ECallerUnloadCascade', '\t( DummyIn )', '\tOutCode', '\tPending', '}',
            '{',
            '\tKBUnloadRequest', '\t( CalcId PolCas )', '\tOutCode', '\tUntractable',
            '}',
        ], [
            'EmptyElement EmptyElement Null Unlimited Common',
            'CalcId String Calc_KRS Unlimited Common',
            'PolCas UInt 1 Unlimited Common',
            'OutCode UInt 703 Unlimited Login',
        ], max_steps=180, expect_code=201)
        code_cas = decode_var_uint(v_cas.get('OutCode'))
        cmap2 = catalog_map(svc)
        out('[TEST 2c] Cascade unload Calc_KRS (policy=1) -> code=%s Calc_KRS.mounted=%d Calc_Service_KRS.mounted=%d'
            % (code_cas, cmap2['Calc_KRS']['isMounted'], cmap2['Calc_Service_KRS']['isMounted']))
        if code_cas != 201:
            out('  [DIAG 2c] rounds=%s finished=%s reports=%s vars=%s' % (
                pay_cas.get('rounds'), pay_cas.get('finished'), pay_cas.get('reports'),
                [(x.get('name'), decode_var_uint(x), x.get('data')) for x in (pay_cas.get('vars') or [])],
            ))
        assert code_cas == 201
        assert cmap2['Calc_KRS']['isMounted'] == 0 and cmap2['Calc_Service_KRS']['isMounted'] == 0

        # ---------------------------------------------------------------------
        # TEST 3: KBTargetSpecifyAndLoad (Feature/AI Eval) + KBDepend DAG + KBLoadOnly + KBLoadFlow Filter
        # ---------------------------------------------------------------------
        v_load, nodes_load = run_caller_solution(svc, 'E2ECallerSpecifyAndLoad', [
            '{', '\tE2ECallerSpecifyAndLoad', '\t( DummyIn )', '\tOutCode', '\tPending', '}',
            '{',
            '\tKBTargetSpecifyAndLoad', '\t( FeatQuery AiMode )', '\tOutCode', '\tUntractable',
            '}',
        ], [
            'EmptyElement EmptyElement Null Unlimited Common',
            'FeatQuery String 计算器前后端服务知识库 Unlimited Common',
            'AiMode String AILlmSelect Unlimited Common',
            'OutCode UInt 704 Unlimited Login',
        ], max_steps=180, expect_code=113)
        code_load = decode_var_uint(v_load.get('OutCode'))
        cmap3 = catalog_map(svc)
        out('[TEST 3] Specify("计算器前后端服务知识库") -> DAG Load -> code=%s Calc_KRS.mounted=%d Calc_Service_KRS.mounted=%d'
            % (code_load, cmap3['Calc_KRS']['isMounted'], cmap3['Calc_Service_KRS']['isMounted']))
        if code_load != 113:
            out('  [DIAG 3] rounds=%s finished=%s vars=%s' % (
                nodes_load.get('rounds'), nodes_load.get('finished'),
                [(x.get('name'), decode_var_uint(x), x.get('data')) for x in (nodes_load.get('vars') or [])],
            ))
        assert code_load == 113  # 10 (specify confirm) + 103 (SolutionLib startup)
        assert cmap3['Calc_KRS']['isMounted'] == 1 and cmap3['Calc_Service_KRS']['isMounted'] == 1

        # ---------------------------------------------------------------------
        # TEST 4: Real Git Sparse-Subdirectory Pull, Pull-Then-Load & Priority-Inversion Fallback
        # ---------------------------------------------------------------------
        remote_kb, git_repo, srv_share, remote_entry = setup_remote_git_and_server_fixtures(sbx_krs)
        ok_rt, _ = call_py(svc, 'kb.sync.route', {
            'primaryChannel': 'git',
            'gitRepoUrl': git_repo,
            'serverEndpoint': srv_share,
            'gitEnabled': True,
            'serverEnabled': True,
        })
        assert ok_rt

        # Unload Epi_Questions_KRS (cascade=1) and delete its local folder to simulate an unlocalized remote KB!
        run_caller_solution(svc, 'E2EPrepUnloadRemoteKB', [
            '{', '\tE2EPrepUnloadRemoteKB', '\t( DummyIn )', '\tOutCode', '\tPending', '}',
            '{',
            '\tKBUnloadRequest', '\t( RId PolCas )', '\tOutCode', '\tUntractable',
            '}',
        ], [
            'EmptyElement EmptyElement Null Unlimited Common',
            'RId String %s Unlimited Common' % remote_kb,
            'PolCas UInt 1 Unlimited Common',
            'OutCode UInt 705 Unlimited Login',
        ], max_steps=130, expect_code=201)
        shutil.rmtree(os.path.join(sbx_krs, remote_kb))
        cmap4a = catalog_map(svc, reload_disk=False)
        out('[TEST 4a] Removed local %s -> isLocalized=%d isMounted=%d'
            % (remote_kb, cmap4a[remote_kb]['isLocalized'], cmap4a[remote_kb]['isMounted']))
        assert cmap4a[remote_kb]['isLocalized'] == 0 and cmap4a[remote_kb]['isMounted'] == 0

        # 4b) Run KBLoadRequest on unlocalized KB -> triggers NeedPull -> real Git sparse-checkout -> atomic localize -> mount!
        v_gitpull, _ = run_caller_solution(svc, 'E2ECallerPullThenLoadGit', [
            '{', '\tE2ECallerPullThenLoadGit', '\t( DummyIn )', '\tOutCode', '\tPending', '}',
            '{',
            '\tKBLoadRequest', '\t( RId )', '\tOutCode', '\tUntractable',
            '}',
        ], [
            'EmptyElement EmptyElement Null Unlimited Common',
            'RId String %s Unlimited Common' % remote_kb,
            'OutCode UInt 706 Unlimited Login',
        ], max_steps=180, expect_code=101)
        code_gitpull = decode_var_uint(v_gitpull.get('OutCode'))
        cmap4b = catalog_map(svc)
        out('[TEST 4b] Unlocalized KBLoadRequest(%s) via Git sparse-checkout -> code=%s isLocalized=%d isMounted=%d'
            % (remote_kb, code_gitpull, cmap4b[remote_kb]['isLocalized'], cmap4b[remote_kb]['isMounted']))
        assert code_gitpull == 101 and cmap4b[remote_kb]['isLocalized'] == 1 and cmap4b[remote_kb]['isMounted'] == 1

        # 4c) Priority-Inversion Retry (Filter 2): Break Git primary URL, keep Server backup alive!
        call_py(svc, 'kb.sync.route', {
            'primaryChannel': 'git',
            'gitRepoUrl': os.path.join(sbx_krs, 'Data', '_NonExistentBrokenGitRepo'),
            'serverEndpoint': srv_share,
            'gitEnabled': True,
            'serverEnabled': True,
        })
        v_inv, _ = run_caller_solution(svc, 'E2ECallerPriorityInvert', [
            '{', '\tE2ECallerPriorityInvert', '\t( DummyIn )', '\tOutCode', '\tPending', '}',
            '{',
            '\tKBSyncPullKB', '\t( RId )', '\tOutCode', '\tUntractable',
            '}',
        ], [
            'EmptyElement EmptyElement Null Unlimited Common',
            'RId String %s Unlimited Common' % remote_kb,
            'OutCode UInt 707 Unlimited Login',
        ], max_steps=140, expect_code=1)
        code_inv = decode_var_uint(v_inv.get('OutCode'))
        out('[TEST 4c] Git primary broken -> Filter 2 Priority Inversion to Server -> code=%s (expect 1)' % code_inv)
        assert code_inv == 1

        # 4d) Double failure (both Git & Server disabled) -> explicit terminal error 500!
        call_py(svc, 'kb.sync.route', {
            'primaryChannel': 'git',
            'gitRepoUrl': os.path.join(sbx_krs, 'Data', '_NonExistentBrokenGitRepo'),
            'serverEndpoint': os.path.join(sbx_krs, 'Data', '_NonExistentBrokenServer'),
            'gitEnabled': False,
            'serverEnabled': False,
        })
        v_err, _ = run_caller_solution(svc, 'E2ECallerSyncDoubleFail', [
            '{', '\tE2ECallerSyncDoubleFail', '\t( DummyIn )', '\tOutCode', '\tPending', '}',
            '{',
            '\tKBSyncPullKB', '\t( RId )', '\tOutCode', '\tUntractable',
            '}',
        ], [
            'EmptyElement EmptyElement Null Unlimited Common',
            'RId String %s Unlimited Common' % remote_kb,
            'OutCode UInt 708 Unlimited Login',
        ], max_steps=140, expect_code=500)
        code_err = decode_var_uint(v_err.get('OutCode'))
        out('[TEST 4d] Both channels unreachable -> explicit terminal error signal=%s (expect 500)' % code_err)
        assert code_err == 500

        # Restore healthy routes
        call_py(svc, 'kb.sync.route', {
            'primaryChannel': 'server',
            'gitRepoUrl': git_repo,
            'serverEndpoint': srv_share,
            'gitEnabled': True,
            'serverEnabled': True,
        })

        # ---------------------------------------------------------------------
        # TEST 5: KBPublish_KRS (Linear Rev Bump + Registry Export) & KBVersion_KRS Hot Update
        # ---------------------------------------------------------------------
        # 5a) Modify local Epi_Questions_KRS/_version.txt and run KBPublishRegisterKB -> rev bumps 1 -> 2!
        klsg.write_no_bom(os.path.join(sbx_krs, remote_kb, '_release_note.txt'), 'release v1.1.0\n')
        v_pub, _ = run_caller_solution(svc, 'E2ECallerPublishBump', [
            '{', '\tE2ECallerPublishBump', '\t( DummyIn )', '\tOutCode', '\tPending', '}',
            '{',
            '\tKBPublishRegisterKB', '\t( RId SemV )', '\tOutCode', '\tUntractable',
            '}',
        ], [
            'EmptyElement EmptyElement Null Unlimited Common',
            'RId String %s Unlimited Common' % remote_kb,
            'SemV String 1.1.0 Unlimited Common',
            'OutCode UInt 709 Unlimited Login',
        ], max_steps=140, expect_code=3)
        code_pub = decode_var_uint(v_pub.get('OutCode'))
        cmap5a = catalog_map(svc)
        out('[TEST 5a] KBPublishRegisterKB(%s, 1.1.0) -> PublishedCode=%s rev=%d'
            % (remote_kb, code_pub, cmap5a[remote_kb]['rev']))
        assert cmap5a[remote_kb]['rev'] == 2 and code_pub == 3  # rev(2) + exportOk(1)

        # 5b) Simulate remote v3 in Server roster + staging roster, while remote_kb is MOUNTED at rev=2 locally!
        klsg.write_no_bom(os.path.join(srv_share, 'packages', remote_kb, '_release_note.txt'), 'release v1.2.0-remote\n')
        remote_v3_sha = klsg.compute_dir_manifest_sha256(os.path.join(srv_share, 'packages', remote_kb))
        srv_roster_path = os.path.join(srv_share, 'kb_catalog.remote.json')
        r_doc = json.load(open(srv_roster_path, encoding='utf-8'))
        for re_it in r_doc['entries']:
            if re_it['kbId'] == remote_kb:
                re_it['versionInfo']['rev'] = 3
                re_it['versionInfo']['semver'] = '1.2.0'
                re_it['versionInfo']['manifestSha256'] = remote_v3_sha
        klsg.write_no_bom(srv_roster_path, json.dumps(r_doc, ensure_ascii=False, indent=2) + '\n')

        # First pull remote roster via KBSyncPullRoster so local staging knows remote rev=3
        run_caller_solution(svc, 'E2ECallerPullRosterV3', [
            '{', '\tE2ECallerPullRosterV3', '\t( DummyIn )', '\tOutCode', '\tPending', '}',
            '{',
            '\tKBSyncPullRoster', '\t( RosTag )', '\tOutCode', '\tUntractable',
            '}',
        ], [
            'EmptyElement EmptyElement Null Unlimited Common',
            'RosTag String default_roster Unlimited Common',
            'OutCode UInt 710 Unlimited Login',
        ], max_steps=140, expect_code=1)

        # Now run KBVersionCheckAndUpdate on MOUNTED remote_kb -> triggers OutdatedHot (Unload -> Pull -> SyncStamp -> Reload)!
        v_hot, _ = run_caller_solution(svc, 'E2ECallerHotVersionUpdate', [
            '{', '\tE2ECallerHotVersionUpdate', '\t( DummyIn )', '\tOutCode', '\tPending', '}',
            '{',
            '\tKBVersionCheckAndUpdate', '\t( RId )', '\tOutCode', '\tUntractable',
            '}',
        ], [
            'EmptyElement EmptyElement Null Unlimited Common',
            'RId String %s Unlimited Common' % remote_kb,
            'OutCode UInt 711 Unlimited Login',
        ], max_steps=220, expect_code=4)
        code_hot = decode_var_uint(v_hot.get('OutCode'))
        cmap5b = catalog_map(svc)
        note_after = open(os.path.join(sbx_krs, remote_kb, '_release_note.txt'), encoding='utf-8').read().strip()
        out('[TEST 5b] Hot Version Update on mounted %s -> VersionResultCode=%s localRev=%d isMounted=%d note="%s"'
            % (remote_kb, code_hot, cmap5b[remote_kb]['rev'], cmap5b[remote_kb]['isMounted'], note_after))
        assert cmap5b[remote_kb]['rev'] == 3 and cmap5b[remote_kb]['isMounted'] == 1
        assert note_after == 'release v1.2.0-remote'

        # ---------------------------------------------------------------------
        # TEST 6: Core KRS Intentionality Network Immutability Proof!
        # ---------------------------------------------------------------------
        sha_after = (sha256_file(f_65558), sha256_file(f_65537), sha256_file(f_65539))
        out('[TEST 6] Core KRS_Base 65558/65537/65539 SHA-256 unchanged = %s' % (sha_before == sha_after))
        assert sha_before == sha_after, 'KRS_Base intentionality files were mutated during dynamic lifecycle ops!'

        out('\n=== ALL 6 LIFECYCLE E2E VERIFICATION SUITES PASSED (100%) ===')
    finally:
        try:
            svc.call('service.shutdown', {}, timeout=3, quiet=True)
        except Exception:
            pass
        time.sleep(0.4)
        kill_any_service_base()
        logf.close()
        for fp in _CREATED_TEMP_FILES:
            try:
                if os.path.exists(fp):
                    os.remove(fp)
            except OSError:
                pass
        for dp in _CREATED_TEMP_DIRS:
            try:
                if os.path.isdir(dp):
                    shutil.rmtree(dp, ignore_errors=True)
            except OSError:
                pass


if __name__ == '__main__':
    main()
