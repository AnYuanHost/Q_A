# -*- coding: utf-8 -*-
"""构建知识库动态加卸载与生态管理知识库群（8 个核心库 0x570000..0x5E0000 + 8 个配套调试库 0x710000..0x780000），
并生成 KRS/Data/KB_Registry/kb_catalog.json 与精简 KRS_Base/65558.txt 种子登记表。

用法：
  1. 在独占 Service_Base.exe --daemon 下构建并归档 16 个知识库：
     python -X utf8 tools/kb_lifecycle_suite_gen.py --build-kbs
  2. 在 daemon 停止状态下生成 kb_catalog.json + kb_sync_route.json 并精简 65558.txt 仅保留种子库：
     python -X utf8 tools/kb_lifecycle_suite_gen.py --migrate-catalog
"""
import collections
import contextlib
import hashlib
import io
import json
import os
import shutil
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
KRS_DIR = os.path.join(ROOT, 'KRS')
SOL_DIR = os.path.join(KRS_DIR, 'Data', 'KRS_Solution')
REG_DIR = os.path.join(KRS_DIR, 'Data', 'KB_Registry')
sys.path.insert(0, HERE)

Q_OF_TYPE, Q_STABLE_ID, Q_DISPLAY_ZH, Q_DOC = 786462, 786463, 786464, 786466

BOOTSTRAP_ENTRY = 65595
CONSTANT_ENTRY = 65618
SERVICE_ENTRY = 65623
CONTEXT_ENTRY = 65628
WORKSHOP_ENTRY = 65633
ASSIST_ENTRY = 65638
MATERIAL_ENTRY = 65756
FILTER_ENTRY = 66050
QFM_ENTRY = 66204
SANDBOX_DEBUG_ENTRY = 66206
CATEGORY_ENTRY = 66231

# 静态保留在内核的 19 个基础设施、算术基础与生命周期管理种子库目录名
SEED_KB_DIRS = {
    'Bootstrap_KRS',
    'Constant_KRS',
    'Service_KRS',
    'Context_KRS',
    'Workshop_KRS',
    'Assist_KRS',
    'MaterialType_KRS',
    'Filter_KRS',
    'QuestionFlowMaintain_KRS',
    'CategoryService_KRS',
    'Math_KRS',
    'KBEntry_KRS',
    'KBLoadFlow_KRS',
    'KBDepend_KRS',
    'KBComm_KRS',
    'KBSync_KRS',
    'KBVersion_KRS',
    'KBPublish_KRS',
    'KBUnloadFlow_KRS',
}

SUITE_CORE_DEFS = [
    {
        'key': 'kbentry',
        'dir': 'KBEntry_KRS',
        'name': '条目维护知识库',
        'offset': 0x570000,
        'pfx': 'kbe',
        'dbg_dir': 'KBEntry_Debug_KRS',
        'dbg_name': '条目维护调试知识库',
        'dbg_offset': 0x710000,
        'dbg_pfx': 'kbedbg',
        'sim_map': 'KBEntryDebugSim',
        'sim_sid': 'p08:c:sim-kbentry',
        'base_deps': [BOOTSTRAP_ENTRY, CONSTANT_ENTRY, SERVICE_ENTRY, CONTEXT_ENTRY, CATEGORY_ENTRY],
        'suite_deps': [],
    },
    {
        'key': 'kbcomm',
        'dir': 'KBComm_KRS',
        'name': '通信知识库',
        'offset': 0x5A0000,
        'pfx': 'kbcm',
        'dbg_dir': 'KBComm_Debug_KRS',
        'dbg_name': '通信调试知识库',
        'dbg_offset': 0x740000,
        'dbg_pfx': 'kbcmdbg',
        'sim_map': 'KBCommDebugSim',
        'sim_sid': 'p08:c:sim-kbcomm',
        'base_deps': [BOOTSTRAP_ENTRY, CONSTANT_ENTRY, SERVICE_ENTRY, CONTEXT_ENTRY, CATEGORY_ENTRY],
        'suite_deps': [],
    },
    {
        'key': 'kbsync',
        'dir': 'KBSync_KRS',
        'name': '本地化与同步知识库',
        'offset': 0x5B0000,
        'pfx': 'kbsy',
        'dbg_dir': 'KBSync_Debug_KRS',
        'dbg_name': '本地化与同步调试知识库',
        'dbg_offset': 0x750000,
        'dbg_pfx': 'kbsydbg',
        'sim_map': 'KBSyncDebugSim',
        'sim_sid': 'p08:c:sim-kbsync',
        'base_deps': [BOOTSTRAP_ENTRY, CONSTANT_ENTRY, SERVICE_ENTRY, FILTER_ENTRY, CATEGORY_ENTRY],
        'suite_deps': ['KBEntry_KRS', 'KBComm_KRS'],
    },
    {
        'key': 'kbdepend',
        'dir': 'KBDepend_KRS',
        'name': '知识库依赖分析知识库',
        'offset': 0x590000,
        'pfx': 'kbdp',
        'dbg_dir': 'KBDepend_Debug_KRS',
        'dbg_name': '知识库依赖分析调试知识库',
        'dbg_offset': 0x730000,
        'dbg_pfx': 'kbdpdbg',
        'sim_map': 'KBDependDebugSim',
        'sim_sid': 'p08:c:sim-kbdepend',
        'base_deps': [BOOTSTRAP_ENTRY, CONSTANT_ENTRY, SERVICE_ENTRY, FILTER_ENTRY, CATEGORY_ENTRY],
        'suite_deps': ['KBEntry_KRS'],
    },
    {
        'key': 'kbloadflow',
        'dir': 'KBLoadFlow_KRS',
        'name': '加载流程知识库',
        'offset': 0x580000,
        'pfx': 'kblf',
        'dbg_dir': 'KBLoadFlow_Debug_KRS',
        'dbg_name': '加载流程调试知识库',
        'dbg_offset': 0x720000,
        'dbg_pfx': 'kblfdbg',
        'sim_map': 'KBLoadFlowDebugSim',
        'sim_sid': 'p08:c:sim-kbloadflow',
        'base_deps': [BOOTSTRAP_ENTRY, CONSTANT_ENTRY, SERVICE_ENTRY, FILTER_ENTRY, CATEGORY_ENTRY],
        'suite_deps': ['KBEntry_KRS', 'KBDepend_KRS', 'KBSync_KRS'],
    },
    {
        'key': 'kbunloadflow',
        'dir': 'KBUnloadFlow_KRS',
        'name': '卸载流程知识库',
        'offset': 0x5E0000,
        'pfx': 'kbuf',
        'dbg_dir': 'KBUnloadFlow_Debug_KRS',
        'dbg_name': '卸载流程调试知识库',
        'dbg_offset': 0x780000,
        'dbg_pfx': 'kbufdbg',
        'sim_map': 'KBUnloadFlowDebugSim',
        'sim_sid': 'p08:c:sim-kbunloadflow',
        'base_deps': [BOOTSTRAP_ENTRY, CONSTANT_ENTRY, SERVICE_ENTRY, FILTER_ENTRY, CATEGORY_ENTRY],
        'suite_deps': ['KBEntry_KRS', 'KBDepend_KRS'],
    },
    {
        'key': 'kbversion',
        'dir': 'KBVersion_KRS',
        'name': '版本控制知识库',
        'offset': 0x5C0000,
        'pfx': 'kbvr',
        'dbg_dir': 'KBVersion_Debug_KRS',
        'dbg_name': '版本控制调试知识库',
        'dbg_offset': 0x760000,
        'dbg_pfx': 'kbvrdbg',
        'sim_map': 'KBVersionDebugSim',
        'sim_sid': 'p08:c:sim-kbversion',
        'base_deps': [BOOTSTRAP_ENTRY, CONSTANT_ENTRY, SERVICE_ENTRY, FILTER_ENTRY, CATEGORY_ENTRY],
        'suite_deps': ['KBEntry_KRS', 'KBSync_KRS', 'KBLoadFlow_KRS', 'KBUnloadFlow_KRS'],
    },
    {
        'key': 'kbpublish',
        'dir': 'KBPublish_KRS',
        'name': '发布知识库',
        'offset': 0x5D0000,
        'pfx': 'kbpb',
        'dbg_dir': 'KBPublish_Debug_KRS',
        'dbg_name': '发布调试知识库',
        'dbg_offset': 0x770000,
        'dbg_pfx': 'kbpbdbg',
        'sim_map': 'KBPublishDebugSim',
        'sim_sid': 'p08:c:sim-kbpublish',
        'base_deps': [BOOTSTRAP_ENTRY, CONSTANT_ENTRY, SERVICE_ENTRY, CATEGORY_ENTRY],
        'suite_deps': ['KBEntry_KRS', 'KBSync_KRS', 'KBVersion_KRS'],
    },
]


def write_no_bom(path, text):
    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(text.replace('\r\n', '\n').encode('utf-8'))


def compute_dir_manifest_sha256(dir_path):
    if not os.path.isdir(dir_path):
        return ''
    has_merged = os.path.isfile(os.path.join(dir_path, 'merged.txt'))
    rels = []
    for root, dirs, files in os.walk(dir_path):
        dirs[:] = [d for d in dirs if d != '.git']
        is_top = os.path.abspath(root) == os.path.abspath(dir_path)
        for fn in files:
            if has_merged and is_top and fn.endswith('.txt') and fn[:-4].isdigit():
                continue
            full = os.path.join(root, fn)
            rel = os.path.relpath(full, dir_path).replace('\\', '/')
            rels.append((rel, full))
    rels.sort(key=lambda x: x[0])
    if not rels:
        return ''
    root_h = hashlib.sha256()
    for rel, full in rels:
        fh = hashlib.sha256(open(full, 'rb').read()).hexdigest()
        root_h.update(('%s:%s\n' % (rel, fh)).encode('utf-8'))
    return root_h.hexdigest()


# =============================================================================
# 1. Generate all formal .lan / .pi solutions & branch_filters.txt for 8 KBs
# =============================================================================
def generate_all_formal_solutions():
    """Writes all .lan/.pi solutions (both into KRS/Data/KRS_Solution/ and KRS/<KB>/solutions/)
    plus branch_filters.txt for multi-branch KBs. Returns {kb_dir: [solution_stems]}."""
    by_kb = collections.defaultdict(list)
    reserved_u_consts = {0, 1, 2, 3, 4, 5, 10, 20, 50, 100, 101, 102, 103, 104, 113, 200, 201}
    free_1byte_pool = [k for k in range(15, 245) if k not in reserved_u_consts]
    login_u_idx = [0]
    top_level_common_stems = set()

    def next_1byte_login_u():
        idx = login_u_idx[0]
        login_u_idx[0] += 1
        return free_1byte_pool[idx % len(free_1byte_pool)]

    def emit(kb_dir, stem, lan_lines, pi_lines):
        adj_lan = list(lan_lines)
        adj_pi = list(pi_lines)
        if stem.endswith('Source') and len(adj_lan) >= 4 and adj_lan[0].strip() == '{':
            adj_lan[2] = '\t( DummyIn )'
            adj_pi = (
                [x for x in adj_pi if x.startswith('EmptyElement ')]
                + ['DummyIn String DummyVal_%s Unlimited Common' % stem]
                + [x for x in adj_pi if not x.startswith('EmptyElement ') and not x.startswith('DummyIn ')]
            )

        # Grammar invariant: Graph 2 first bare node MUST have state Tractable!
        close_g1 = next((i for i, ln in enumerate(adj_lan) if ln.strip() == '}'), -1)
        assert close_g1 >= 0 and len(adj_lan) > close_g1 + 5, 'Invalid .lan structure in %s' % stem
        first_g2_state = adj_lan[close_g1 + 5].strip()
        assert first_g2_state == 'Tractable', (
            'Grammar violation in %s: Graph-2 first node state is %r (MUST be Tractable!)' % (stem, first_g2_state)
        )

        # Extract Graph-1 formal input parameters from line 2: `\t( Param1 Param2 )`
        hdr_params = set()
        if len(adj_lan) >= 4:
            raw_dom = adj_lan[2].strip()
            if raw_dom.startswith('(') and raw_dom.endswith(')'):
                hdr_params = {tok for tok in raw_dom[1:-1].split() if tok}
            elif raw_dom and raw_dom != 'EmptyElement':
                hdr_params = {raw_dom}
        force_hdr_login = (not stem.endswith('Source')) and (stem not in top_level_common_stems)

        norm_pi = []
        for raw_ln in adj_pi:
            parts = raw_ln.strip().split()
            if len(parts) == 5 and parts[3] == 'Unlimited':
                p_nm, p_ty, p_val, p_ctx, p_md = parts
                if force_hdr_login and p_nm in hdr_params and p_nm not in ('EmptyElement', 'Engine', 'BSDM'):
                    norm_pi.append('%s String Slot_%s_%s Unlimited Login' % (p_nm, p_nm, stem))
                    continue
                if p_md == 'Login':
                    if p_ty in ('UInt', 'String'):
                        norm_pi.append('%s String Slot_%s_%s Unlimited Login' % (p_nm, p_nm, stem))
                    else:
                        norm_pi.append(raw_ln)
                    continue
            norm_pi.append(raw_ln)

        lan_txt = '\n'.join(adj_lan) + '\n'
        pi_txt = '\n'.join(norm_pi) + '\n'
        write_no_bom(os.path.join(SOL_DIR, stem + '.lan'), lan_txt)
        write_no_bom(os.path.join(SOL_DIR, stem + '.pi'), pi_txt)
        kb_sol = os.path.join(KRS_DIR, kb_dir, 'solutions')
        write_no_bom(os.path.join(kb_sol, stem + '.lan'), lan_txt)
        write_no_bom(os.path.join(kb_sol, stem + '.pi'), pi_txt)
        by_kb[kb_dir].append(stem)

    # -------------------------------------------------------------------------
    # (1) KBEntry_KRS (0x570000): Catalog Check + 4 Startup Flows + 1 Shutdown Flow
    # -------------------------------------------------------------------------
    emit('KBEntry_KRS', 'KBEntryCatalogCheckSource', [
        '{', '\tKBEntryCatalogCheckSource', '\t( TargetKBId )', '\tSrcOut', '\tPending', '}',
        '{',
        '\tKBEntryReloadCatalog', '\t( OneFlagE )', '\tReloadOrdE', '\tTractable',
        '\tKBEntryCatalogCheck', '\t( TargetKBId )', '\tSrcOut', '\tUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String Service_KRS Unlimited Common',
        'OneFlagE String 1 Unlimited Common',
        'ReloadOrdE String ReloadOrdE Unlimited Login',
        'SrcOut UInt 310 Unlimited Login',
    ])

    emit('KBEntry_KRS', 'KBEntryCatalogCheck', [
        '{', '\tKBEntryCatalogCheck', '\t( TargetKBId )', '\tEntryCheckCode', '\tPending', '}',
        '{',
        '\tKBEntryQueryRecord', '\t( TargetKBId )', '\tRecOrdE', '\tTractable',
        '\tUIntFromStream', '\t( ZeroTxtE )', '\tIdxZeroE', '\tTraUntractable',
        '\tServiceOrderItemKeep', '\t( RecOrdE IdxZeroE )', '\tExistsFlag', '\tTraUntractable',
        '\tKBEntryAuditStep', '\t( TargetKBId ExistsFlag )', '\tAuditCode', '\tUntractable',
        '\tUIntAdd', '\t( ExistsFlag AuditCode )', '\tEntryCheckCode', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String Service_KRS Unlimited Common',
        'ZeroTxtE String 0 Unlimited Common',
        'RecOrdE String RecOrdE Unlimited Login',
        'IdxZeroE UInt 311 Unlimited Login',
        'ExistsFlag UInt 312 Unlimited Login',
        'AuditCode UInt 313 Unlimited Login',
        'EntryCheckCode UInt 314 Unlimited Login',
    ])

    emit('KBEntry_KRS', 'KBEntryAuditStep', [
        '{', '\tKBEntryAuditStep', '\t( TargetKBId ExistsFlag )', '\tAuditCode', '\tPending', '}',
        '{',
        '\tUIntAdd', '\t( ExistsFlag TenBaseE )', '\tAuditCode', '\tTractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String Service_KRS Unlimited Common',
        'ExistsFlag UInt 1 Unlimited Common',
        'TenBaseE UInt 10 Unlimited Common',
        'AuditCode UInt 315 Unlimited Login',
    ])

    # 4 Startup Candidate Flows for KBLoadExecute (filtered by KBLoadFlow_KRS)
    emit('KBEntry_KRS', 'KBEntryStartupPureData', [
        '{', '\tKBLoadExecute', '\t( TargetKBId )', '\tLoadExecCode', '\tPending', '}',
        '{',
        '\tKBEntryAllocContext', '\t( TargetKBId )', '\tAllocOrdP', '\tTractable',
        '\tKBEntryLoadIntentionality', '\t( TargetKBId )', '\tLoadIntOrdP', '\tTraUntractable',
        '\tKBEntryUpsertState', '\t( TargetKBId OneLocP OneMntP ZeroRevP )', '\tUpsertOrdP', '\tTraUntractable',
        '\tCopyElement', '\tCode101P', '\tLoadExecCode', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String Epi_Concepts_KRS Unlimited Common',
        'OneLocP String 1 Unlimited Common',
        'OneMntP String 1 Unlimited Common',
        'ZeroRevP String 0 Unlimited Common',
        'Code101P UInt 101 Unlimited Common',
        'AllocOrdP String AllocOrdP Unlimited Login',
        'LoadIntOrdP String LoadIntOrdP Unlimited Login',
        'UpsertOrdP String UpsertOrdP Unlimited Login',
        'LoadExecCode UInt 316 Unlimited Login',
    ])

    emit('KBEntry_KRS', 'KBEntryStartupPluginDll', [
        '{', '\tKBLoadExecute', '\t( TargetKBId )', '\tLoadExecCode', '\tPending', '}',
        '{',
        '\tKBEntryAllocContext', '\t( TargetKBId )', '\tAllocOrdD', '\tTractable',
        '\tKBEntryLoadIntentionality', '\t( TargetKBId )', '\tLoadIntOrdD', '\tTraUntractable',
        '\tKBEntryLoadPluginDll', '\t( TargetKBId )', '\tLoadDllOrdD', '\tTraUntractable',
        '\tKBEntryUpsertState', '\t( TargetKBId OneLocD OneMntD ZeroRevD )', '\tUpsertOrdD', '\tTraUntractable',
        '\tCopyElement', '\tCode102D', '\tLoadExecCode', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String Monitor_KRS Unlimited Common',
        'OneLocD String 1 Unlimited Common',
        'OneMntD String 1 Unlimited Common',
        'ZeroRevD String 0 Unlimited Common',
        'Code102D UInt 102 Unlimited Common',
        'AllocOrdD String AllocOrdD Unlimited Login',
        'LoadIntOrdD String LoadIntOrdD Unlimited Login',
        'LoadDllOrdD String LoadDllOrdD Unlimited Login',
        'UpsertOrdD String UpsertOrdD Unlimited Login',
        'LoadExecCode UInt 317 Unlimited Login',
    ])

    emit('KBEntry_KRS', 'KBEntryStartupSolutionLib', [
        '{', '\tKBLoadExecute', '\t( TargetKBId )', '\tLoadExecCode', '\tPending', '}',
        '{',
        '\tKBEntryAllocContext', '\t( TargetKBId )', '\tAllocOrdS', '\tTractable',
        '\tKBEntryLoadIntentionality', '\t( TargetKBId )', '\tLoadIntOrdS', '\tTraUntractable',
        '\tKBEntryRegisterSolutions', '\t( Engine TargetKBId )', '\tRegSolOrdS', '\tTraUntractable',
        '\tKBEntryUpsertState', '\t( TargetKBId OneLocS OneMntS ZeroRevS )', '\tUpsertOrdS', '\tTraUntractable',
        '\tCopyElement', '\tCode103S', '\tLoadExecCode', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'Engine SuperIndex 2 Unlimited Common',
        'TargetKBId String Calc_KRS Unlimited Common',
        'OneLocS String 1 Unlimited Common',
        'OneMntS String 1 Unlimited Common',
        'ZeroRevS String 0 Unlimited Common',
        'Code103S UInt 103 Unlimited Common',
        'AllocOrdS String AllocOrdS Unlimited Login',
        'LoadIntOrdS String LoadIntOrdS Unlimited Login',
        'RegSolOrdS String RegSolOrdS Unlimited Login',
        'UpsertOrdS String UpsertOrdS Unlimited Login',
        'LoadExecCode UInt 318 Unlimited Login',
    ])

    emit('KBEntry_KRS', 'KBEntryStartupFull', [
        '{', '\tKBLoadExecute', '\t( TargetKBId )', '\tLoadExecCode', '\tPending', '}',
        '{',
        '\tKBEntryAllocContext', '\t( TargetKBId )', '\tAllocOrdF', '\tTractable',
        '\tKBEntryLoadIntentionality', '\t( TargetKBId )', '\tLoadIntOrdF', '\tTraUntractable',
        '\tKBEntryLoadPluginDll', '\t( TargetKBId )', '\tLoadDllOrdF', '\tTraUntractable',
        '\tKBEntryRegisterSolutions', '\t( Engine TargetKBId )', '\tRegSolOrdF', '\tTraUntractable',
        '\tKBEntryUpsertState', '\t( TargetKBId OneLocF OneMntF ZeroRevF )', '\tUpsertOrdF', '\tTraUntractable',
        '\tCopyElement', '\tCode104F', '\tLoadExecCode', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'Engine SuperIndex 2 Unlimited Common',
        'TargetKBId String ZeroPollingRun_KRS Unlimited Common',
        'OneLocF String 1 Unlimited Common',
        'OneMntF String 1 Unlimited Common',
        'ZeroRevF String 0 Unlimited Common',
        'Code104F UInt 104 Unlimited Common',
        'AllocOrdF String AllocOrdF Unlimited Login',
        'LoadIntOrdF String LoadIntOrdF Unlimited Login',
        'LoadDllOrdF String LoadDllOrdF Unlimited Login',
        'RegSolOrdF String RegSolOrdF Unlimited Login',
        'UpsertOrdF String UpsertOrdF Unlimited Login',
        'LoadExecCode UInt 319 Unlimited Login',
    ])

    # Concrete Shutdown Flows (for KBUnloadExecute & non-recursive cascade leaf/target steps)
    for sh_stem, sh_prob, has_pol in [
        ('KBEntryShutdownFull', 'KBUnloadExecute', True),
        ('KBEntryShutdownLeaf', 'KBEntryShutdownLeaf', False),
        ('KBEntryShutdownTarget', 'KBEntryShutdownTarget', False),
    ]:
        sh_hdr = '( TargetKBId PolicyCode )' if has_pol else '( TargetKBId )'
        sh_pi = [
            'EmptyElement EmptyElement Null Unlimited Common',
            'Engine SuperIndex 2 Unlimited Common',
            'TargetKBId String Calc_Debug_KRS Unlimited Common',
        ]
        if has_pol:
            sh_pi.append('PolicyCode UInt 0 Unlimited Common')
        sh_pi += [
            'OneLocU String 1 Unlimited Common',
            'ZeroMntU String 0 Unlimited Common',
            'ZeroRevU String 0 Unlimited Common',
            'Code201U UInt 201 Unlimited Common',
            'UnregOrdU String UnregOrdU Unlimited Login',
            'UnldDllOkU UInt 320 Unlimited Login',
            'RelCtxOkU UInt 321 Unlimited Login',
            'UpsertOrdU String UpsertOrdU Unlimited Login',
            'UnloadExecCode UInt 322 Unlimited Login',
        ]
        emit('KBEntry_KRS', sh_stem, [
            '{', '\t' + sh_prob, '\t' + sh_hdr, '\tUnloadExecCode', '\tPending', '}',
            '{',
            '\tKBEntryUnregisterSolutions', '\t( Engine TargetKBId )', '\tUnregOrdU', '\tTractable',
            '\tKBEntryUnloadPluginDll', '\t( TargetKBId )', '\tUnldDllOkU', '\tTraUntractable',
            '\tKBEntryReleaseContext', '\t( TargetKBId )', '\tRelCtxOkU', '\tTraUntractable',
            '\tKBEntryUpsertState', '\t( TargetKBId OneLocU ZeroMntU ZeroRevU )', '\tUpsertOrdU', '\tTraUntractable',
            '\tCopyElement', '\tCode201U', '\tUnloadExecCode', '\tTraUntractable',
            '}',
        ], sh_pi)

    # Post-pull startup candidates for KBLoadAfterPull (eliminates KBLoadExecute -> KBLoadExecute self-semaphore cycle)
    emit('KBEntry_KRS', 'KBEntryStartupPureDataPost', [
        '{', '\tKBLoadAfterPull', '\t( TargetKBId )', '\tLoadExecCode', '\tPending', '}',
        '{',
        '\tKBEntryAllocContext', '\t( TargetKBId )', '\tAllocOrdPP', '\tTractable',
        '\tKBEntryLoadIntentionality', '\t( TargetKBId )', '\tLoadIntOrdPP', '\tTraUntractable',
        '\tKBEntryUpsertState', '\t( TargetKBId OneLocPP OneMntPP ZeroRevPP )', '\tUpsertOrdPP', '\tTraUntractable',
        '\tCopyElement', '\tCode101PP', '\tLoadExecCode', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String Epi_Concepts_KRS Unlimited Common',
        'OneLocPP String 1 Unlimited Common',
        'OneMntPP String 1 Unlimited Common',
        'ZeroRevPP String 0 Unlimited Common',
        'Code101PP UInt 101 Unlimited Common',
        'AllocOrdPP String AllocOrdPP Unlimited Login',
        'LoadIntOrdPP String LoadIntOrdPP Unlimited Login',
        'UpsertOrdPP String UpsertOrdPP Unlimited Login',
        'LoadExecCode UInt 323 Unlimited Login',
    ])

    emit('KBEntry_KRS', 'KBEntryStartupPluginDllPost', [
        '{', '\tKBLoadAfterPull', '\t( TargetKBId )', '\tLoadExecCode', '\tPending', '}',
        '{',
        '\tKBEntryAllocContext', '\t( TargetKBId )', '\tAllocOrdDP', '\tTractable',
        '\tKBEntryLoadIntentionality', '\t( TargetKBId )', '\tLoadIntOrdDP', '\tTraUntractable',
        '\tKBEntryLoadPluginDll', '\t( TargetKBId )', '\tLoadDllOrdDP', '\tTraUntractable',
        '\tKBEntryUpsertState', '\t( TargetKBId OneLocDP OneMntDP ZeroRevDP )', '\tUpsertOrdDP', '\tTraUntractable',
        '\tCopyElement', '\tCode102DP', '\tLoadExecCode', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String Monitor_KRS Unlimited Common',
        'OneLocDP String 1 Unlimited Common',
        'OneMntDP String 1 Unlimited Common',
        'ZeroRevDP String 0 Unlimited Common',
        'Code102DP UInt 102 Unlimited Common',
        'AllocOrdDP String AllocOrdDP Unlimited Login',
        'LoadIntOrdDP String LoadIntOrdDP Unlimited Login',
        'LoadDllOrdDP String LoadDllOrdDP Unlimited Login',
        'UpsertOrdDP String UpsertOrdDP Unlimited Login',
        'LoadExecCode UInt 324 Unlimited Login',
    ])

    emit('KBEntry_KRS', 'KBEntryStartupSolutionLibPost', [
        '{', '\tKBLoadAfterPull', '\t( TargetKBId )', '\tLoadExecCode', '\tPending', '}',
        '{',
        '\tKBEntryAllocContext', '\t( TargetKBId )', '\tAllocOrdSP', '\tTractable',
        '\tKBEntryLoadIntentionality', '\t( TargetKBId )', '\tLoadIntOrdSP', '\tTraUntractable',
        '\tKBEntryRegisterSolutions', '\t( Engine TargetKBId )', '\tRegSolOrdSP', '\tTraUntractable',
        '\tKBEntryUpsertState', '\t( TargetKBId OneLocSP OneMntSP ZeroRevSP )', '\tUpsertOrdSP', '\tTraUntractable',
        '\tCopyElement', '\tCode103SP', '\tLoadExecCode', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'Engine SuperIndex 2 Unlimited Common',
        'TargetKBId String Calc_KRS Unlimited Common',
        'OneLocSP String 1 Unlimited Common',
        'OneMntSP String 1 Unlimited Common',
        'ZeroRevSP String 0 Unlimited Common',
        'Code103SP UInt 103 Unlimited Common',
        'AllocOrdSP String AllocOrdSP Unlimited Login',
        'LoadIntOrdSP String LoadIntOrdSP Unlimited Login',
        'RegSolOrdSP String RegSolOrdSP Unlimited Login',
        'UpsertOrdSP String UpsertOrdSP Unlimited Login',
        'LoadExecCode UInt 325 Unlimited Login',
    ])

    emit('KBEntry_KRS', 'KBEntryStartupFullPost', [
        '{', '\tKBLoadAfterPull', '\t( TargetKBId )', '\tLoadExecCode', '\tPending', '}',
        '{',
        '\tKBEntryAllocContext', '\t( TargetKBId )', '\tAllocOrdFP', '\tTractable',
        '\tKBEntryLoadIntentionality', '\t( TargetKBId )', '\tLoadIntOrdFP', '\tTraUntractable',
        '\tKBEntryLoadPluginDll', '\t( TargetKBId )', '\tLoadDllOrdFP', '\tTraUntractable',
        '\tKBEntryRegisterSolutions', '\t( Engine TargetKBId )', '\tRegSolOrdFP', '\tTraUntractable',
        '\tKBEntryUpsertState', '\t( TargetKBId OneLocFP OneMntFP ZeroRevFP )', '\tUpsertOrdFP', '\tTraUntractable',
        '\tCopyElement', '\tCode104FP', '\tLoadExecCode', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'Engine SuperIndex 2 Unlimited Common',
        'TargetKBId String ZeroPollingRun_KRS Unlimited Common',
        'OneLocFP String 1 Unlimited Common',
        'OneMntFP String 1 Unlimited Common',
        'ZeroRevFP String 0 Unlimited Common',
        'Code104FP UInt 104 Unlimited Common',
        'AllocOrdFP String AllocOrdFP Unlimited Login',
        'LoadIntOrdFP String LoadIntOrdFP Unlimited Login',
        'LoadDllOrdFP String LoadDllOrdFP Unlimited Login',
        'RegSolOrdFP String RegSolOrdFP Unlimited Login',
        'UpsertOrdFP String UpsertOrdFP Unlimited Login',
        'LoadExecCode UInt 326 Unlimited Login',
    ])

    # -------------------------------------------------------------------------
    # (2) KBDepend_KRS (0x590000): KBLoadRequest -> Traverse X rounds -> KBLoadOnly
    # -------------------------------------------------------------------------
    write_no_bom(os.path.join(KRS_DIR, 'KBDepend_KRS', 'branch_filters.txt'), '\n'.join([
        '# KBDepend_KRS 依赖拓扑遍历收尾判定与单库幂等加载守卫分支表',
        'KBDependTraverseStep\tKBDependTailFilter\tKBDependStepMore\t-\tMoreDeps\tKBLoadOnly',
        'KBDependTraverseStep\tKBDependTailFilter\tKBDependStepTail\t-\tTailSelf\tKBLoadOnly',
        'KBLoadOnly\tKBDependOnlyFilter\tKBLoadOnlySkipMounted\t-\t1\t-',
        'KBLoadOnly\tKBDependOnlyFilter\tKBLoadOnlyDispatch\t-\t0\tKBLoadExecute',
    ]) + '\n')

    emit('KBDepend_KRS', 'KBLoadRequestSource', [
        '{', '\tKBLoadRequestSource', '\t( TargetKBId )', '\tLoadSrcOut', '\tPending', '}',
        '{',
        '\tCopyElement', '\tTargetKBId', '\tTargetCopyD', '\tTractable',
        '\tKBLoadRequest', '\t( TargetCopyD )', '\tLoadSrcOut', '\tUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String Calc_KRS Unlimited Common',
        'TargetCopyD String TargetCopyD Unlimited Login',
        'LoadSrcOut UInt 330 Unlimited Login',
    ])

    emit('KBDepend_KRS', 'KBLoadRequest', [
        '{', '\tKBLoadRequest', '\t( TargetKBId )', '\tLoadResultCode', '\tPending', '}',
        '{',
        '\tKBDependBuildTopoPlan', '\t( TargetKBId )', '\tPlanOrd', '\tTractable',
        '\tUIntFromStream', '\t( OneTxtDp )', '\tIdxOneDp', '\tTraUntractable',
        '\tServiceOrderItemKeep', '\t( PlanOrd IdxOneDp )', '\tPlanId', '\tTraUntractable',
        '\tUIntFromStream', '\t( ZeroTxtDp )', '\tZeroCursor', '\tTraUntractable',
        '\tKBDependTraverseStep', '\t( PlanId ZeroCursor )', '\tTravCode', '\tUntractable',
        '\tKBDependReleasePlan', '\t( PlanId )', '\tRelPlanOk', '\tTraUntractable',
        '\tCopyElement', '\tTravCode', '\tLoadResultCode', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String Calc_KRS Unlimited Common',
        'OneTxtDp String 1 Unlimited Common',
        'ZeroTxtDp String 0 Unlimited Common',
        'PlanOrd String PlanOrd Unlimited Login',
        'IdxOneDp UInt 331 Unlimited Login',
        'PlanId UInt 332 Unlimited Login',
        'ZeroCursor UInt 333 Unlimited Login',
        'TravCode UInt 334 Unlimited Login',
        'RelPlanOk UInt 335 Unlimited Login',
        'LoadResultCode UInt 336 Unlimited Login',
    ])

    emit('KBDepend_KRS', 'KBDependTailFilter', [
        '{', '\tKBDependTailFilter', '\t( PlanId Cursor )', '\tFilterOpened', '\tPending', '}',
        '{',
        '\tKBDependPlanNext', '\t( PlanId Cursor )', '\tNextStepOrdF', '\tTractable',
        '\tUIntFromStream', '\t( FourTxtDp )', '\tIdxFourDp', '\tTraUntractable',
        '\tServiceOrderItemKeep', '\t( NextStepOrdF IdxFourDp )', '\tTailTag', '\tTraUntractable',
        '\tFilterApplyAllowLoad', '\t( BSDM TravProbKeyS Mode4Dp TravProbKeyS TailTag )', '\tFilterOpened', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'BSDM SuperIndex 1 Unlimited Common',
        'PlanId String PlanId Unlimited Login',
        'Cursor String Cursor Unlimited Login',
        'FourTxtDp String 4 Unlimited Common',
        'IdxFourDp String IdxFourDp Unlimited Login',
        'NextStepOrdF String NextStepOrdF Unlimited Login',
        'TailTag String TailTag Unlimited Login',
        'TravProbKeyS String KBDependTraverseStep Unlimited Common',
        'Mode4Dp UInt 4 Unlimited Common',
        'FilterOpened String FilterOpened Unlimited Login',
    ])

    emit('KBDepend_KRS', 'KBDependStepMore', [
        '{', '\tKBDependTraverseStep', '\t( PlanId Cursor )', '\tTravCode', '\tPending', '}',
        '{',
        '\tKBDependPlanNext', '\t( PlanId Cursor )', '\tNextOrdM', '\tTractable',
        '\tUIntFromStream', '\t( OneTxtM )', '\tIdxOneM', '\tTraUntractable',
        '\tServiceOrderItemKeep', '\t( NextOrdM IdxOneM )', '\tCurKBIdM', '\tTraUntractable',
        '\tKBLoadOnly', '\t( CurKBIdM )', '\tDepOnlyCode', '\tUntractable',
        '\tKBDependDrainMidPrereqs', '\t( Engine PlanId )', '\tMidDrainedM', '\tTraUntractable',
        '\tUIntFromStream', '\t( TailSentinelTxt )', '\tTailCursorM', '\tTraUntractable',
        '\tKBDependTailMount', '\t( PlanId TailCursorM )', '\tRestTravCode', '\tUntractable',
        '\tCopyElement', '\tRestTravCode', '\tTravCode', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'Engine SuperIndex 2 Unlimited Common',
        'PlanId UInt 1 Unlimited Common',
        'Cursor UInt 0 Unlimited Common',
        'OneTxtM String 1 Unlimited Common',
        'TailSentinelTxt String 9999 Unlimited Common',
        'NextOrdM String NextOrdM Unlimited Login',
        'IdxOneM UInt 337 Unlimited Login',
        'CurKBIdM String CurKBIdM Unlimited Login',
        'MidDrainedM UInt 338 Unlimited Login',
        'TailCursorM UInt 339 Unlimited Login',
        'DepOnlyCode UInt 340 Unlimited Login',
        'RestTravCode UInt 341 Unlimited Login',
        'TravCode UInt 342 Unlimited Login',
    ])

    emit('KBDepend_KRS', 'KBDependTailMount', [
        '{', '\tKBDependTailMount', '\t( PlanId Cursor )', '\tTravCode', '\tPending', '}',
        '{',
        '\tKBDependPlanNext', '\t( PlanId Cursor )', '\tNextOrdTM', '\tTractable',
        '\tUIntFromStream', '\t( OneTxtTM )', '\tIdxOneTM', '\tTraUntractable',
        '\tServiceOrderItemKeep', '\t( NextOrdTM IdxOneTM )', '\tCurKBIdTM', '\tTraUntractable',
        '\tKBLoadOnly', '\t( CurKBIdTM )', '\tTailOnlyCodeTM', '\tUntractable',
        '\tCopyElement', '\tTailOnlyCodeTM', '\tTravCode', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'PlanId UInt 1 Unlimited Common',
        'Cursor UInt 9999 Unlimited Common',
        'OneTxtTM String 1 Unlimited Common',
        'NextOrdTM String NextOrdTM Unlimited Login',
        'IdxOneTM UInt 343 Unlimited Login',
        'CurKBIdTM String CurKBIdTM Unlimited Login',
        'TailOnlyCodeTM UInt 344 Unlimited Login',
        'TravCode UInt 345 Unlimited Login',
    ])

    emit('KBDepend_KRS', 'KBDependStepTail', [
        '{', '\tKBDependTraverseStep', '\t( PlanId Cursor )', '\tTravCode', '\tPending', '}',
        '{',
        '\tKBDependPlanNext', '\t( PlanId Cursor )', '\tNextOrdT', '\tTractable',
        '\tUIntFromStream', '\t( OneTxtT )', '\tIdxOneT', '\tTraUntractable',
        '\tServiceOrderItemKeep', '\t( NextOrdT IdxOneT )', '\tCurKBIdT', '\tTraUntractable',
        '\tKBLoadOnly', '\t( CurKBIdT )', '\tTailOnlyCode', '\tUntractable',
        '\tCopyElement', '\tTailOnlyCode', '\tTravCode', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'PlanId UInt 1 Unlimited Common',
        'Cursor UInt 0 Unlimited Common',
        'OneTxtT String 1 Unlimited Common',
        'NextOrdT String NextOrdT Unlimited Login',
        'IdxOneT UInt 343 Unlimited Login',
        'CurKBIdT String CurKBIdT Unlimited Login',
        'TailOnlyCode UInt 344 Unlimited Login',
        'TravCode UInt 345 Unlimited Login',
    ])

    emit('KBDepend_KRS', 'KBDependOnlyFilter', [
        '{', '\tKBDependOnlyFilter', '\t( TargetKBId )', '\tFilterOpened', '\tPending', '}',
        '{',
        '\tKBEntryQueryRecord', '\t( TargetKBId )', '\tQRecOrdO', '\tTractable',
        '\tUIntFromStream', '\t( FourTxtO )', '\tIdxFourO', '\tTraUntractable',
        '\tServiceOrderItemKeep', '\t( QRecOrdO IdxFourO )', '\tIsMountedU', '\tTraUntractable',
        '\tCalcUIntStr', '\t( IsMountedU )', '\tMountedTag', '\tTraUntractable',
        '\tFilterApplyAllowLoad', '\t( BSDM OnlyProbKeyS Mode4O OnlyProbKeyS MountedTag )', '\tFilterOpened', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'BSDM SuperIndex 1 Unlimited Common',
        'TargetKBId String TargetKBId Unlimited Login',
        'FourTxtO String 4 Unlimited Common',
        'IdxFourO String IdxFourO Unlimited Login',
        'QRecOrdO String QRecOrdO Unlimited Login',
        'IsMountedU String IsMountedU Unlimited Login',
        'MountedTag String MountedTag Unlimited Login',
        'OnlyProbKeyS String KBLoadOnly Unlimited Common',
        'Mode4O UInt 4 Unlimited Common',
        'FilterOpened String FilterOpened Unlimited Login',
    ])

    emit('KBDepend_KRS', 'KBLoadOnlySkipMounted', [
        '{', '\tKBLoadOnly', '\t( TargetKBId )', '\tOnlyLoadCode', '\tPending', '}',
        '{',
        '\tCopyElement', '\tAlreadyCode100', '\tOnlyLoadCode', '\tTractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String Service_KRS Unlimited Common',
        'AlreadyCode100 UInt 100 Unlimited Common',
        'OnlyLoadCode UInt 346 Unlimited Login',
    ])

    emit('KBDepend_KRS', 'KBLoadOnlyDispatch', [
        '{', '\tKBLoadOnly', '\t( TargetKBId )', '\tOnlyLoadCode', '\tPending', '}',
        '{',
        '\tKBEntryTryLock', '\t( TargetKBId )', '\tLockFlagO', '\tTractable',
        '\tKBLoadExecute', '\t( TargetKBId )', '\tActualExecCode', '\tUntractable',
        '\tKBEntryUnlock', '\t( TargetKBId )', '\tUnlockFlagO', '\tTraUntractable',
        '\tCopyElement', '\tActualExecCode', '\tOnlyLoadCode', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String Calc_Debug_KRS Unlimited Common',
        'LockFlagO UInt 347 Unlimited Login',
        'ActualExecCode UInt 348 Unlimited Login',
        'UnlockFlagO UInt 349 Unlimited Login',
        'OnlyLoadCode UInt 350 Unlimited Login',
    ])

    # -------------------------------------------------------------------------
    # (3) KBLoadFlow_KRS (0x580000): Loop + Specify + KBLoadExecuteFilter + PullThenLoad
    # -------------------------------------------------------------------------
    write_no_bom(os.path.join(KRS_DIR, 'KBLoadFlow_KRS', 'branch_filters.txt'), '\n'.join([
        '# KBLoadFlow_KRS 单库实际加载匹配与专属筛选解决方案声明表',
        'KBLoadExecute\tKBLoadExecuteFilter\tKBEntryStartupPureData\t-\tPureData\t-',
        'KBLoadExecute\tKBLoadExecuteFilter\tKBEntryStartupPluginDll\t-\tPluginDll\t-',
        'KBLoadExecute\tKBLoadExecuteFilter\tKBEntryStartupSolutionLib\t-\tSolutionLib\t-',
        'KBLoadExecute\tKBLoadExecuteFilter\tKBEntryStartupFull\t-\tFullFeatured\t-',
        'KBLoadExecute\tKBLoadExecuteFilter\tKBLoadFlowPullThenLoad\t-\tNeedPull\tKBSyncPullKB',
        'KBLoadExecute\tKBLoadExecuteFilter\tKBLoadFlowNotInCatalog\t-\tNotInCatalog\t-',
        'KBLoadAfterPull\tKBLoadAfterPullFilter\tKBEntryStartupPureDataPost\t-\tPureData\t-',
        'KBLoadAfterPull\tKBLoadAfterPullFilter\tKBEntryStartupPluginDllPost\t-\tPluginDll\t-',
        'KBLoadAfterPull\tKBLoadAfterPullFilter\tKBEntryStartupSolutionLibPost\t-\tSolutionLib\t-',
        'KBLoadAfterPull\tKBLoadAfterPullFilter\tKBEntryStartupFullPost\t-\tFullFeatured\t-',
        'KBLoadAfterPull\tKBLoadAfterPullFilter\tKBLoadAfterPullFail\t-\tNeedPull\t-',
        'KBLoadAfterPull\tKBLoadAfterPullFilter\tKBLoadAfterPullFail\t-\tNotInCatalog\t-',
    ]) + '\n')

    emit('KBLoadFlow_KRS', 'KBTargetSpecifyAndLoadSource', [
        '{', '\tKBTargetSpecifyAndLoadSource', '\t( RawTarget SpecifyMode )', '\tSpecSrcOut', '\tPending', '}',
        '{',
        '\tCopyElement', '\tRawTarget', '\tRawCopyLf', '\tTractable',
        '\tKBTargetSpecifyAndLoad', '\t( RawCopyLf SpecifyMode )', '\tSpecSrcOut', '\tUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'RawTarget String Service_KRS Unlimited Common',
        'SpecifyMode String DirectId Unlimited Common',
        'RawCopyLf String RawCopyLf Unlimited Login',
        'SpecSrcOut UInt 351 Unlimited Login',
    ])

    emit('KBLoadFlow_KRS', 'KBTargetSpecifyAndLoad', [
        '{', '\tKBTargetSpecifyAndLoad', '\t( RawTarget SpecifyMode )', '\tFinalLoadCode', '\tPending', '}',
        '{',
        '\tKBTargetSpecifyResolve', '\t( RawTarget SpecifyMode )', '\tSpecOrd', '\tTractable',
        '\tUIntFromStream', '\t( ZeroTxtLf )', '\tIdxZeroLf', '\tTraUntractable',
        '\tServiceOrderItemKeep', '\t( SpecOrd IdxZeroLf )', '\tSpecOk', '\tTraUntractable',
        '\tUIntFromStream', '\t( OneTxtLf )', '\tIdxOneLf', '\tTraUntractable',
        '\tServiceOrderItemKeep', '\t( SpecOrd IdxOneLf )', '\tResolvedKBId', '\tTraUntractable',
        '\tKBTargetSpecifyConfirm', '\t( ResolvedKBId SpecOk )', '\tConfirmCode', '\tUntractable',
        '\tKBLoadRequest', '\t( ResolvedKBId )', '\tDepLoadCode', '\tUntractable',
        '\tUIntAdd', '\t( ConfirmCode DepLoadCode )', '\tFinalLoadCode', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'RawTarget String Service_KRS Unlimited Common',
        'SpecifyMode String DirectId Unlimited Common',
        'ZeroTxtLf String 0 Unlimited Common',
        'OneTxtLf String 1 Unlimited Common',
        'SpecOrd String SpecOrd Unlimited Login',
        'IdxZeroLf UInt 352 Unlimited Login',
        'SpecOk UInt 353 Unlimited Login',
        'IdxOneLf UInt 354 Unlimited Login',
        'ResolvedKBId String ResolvedKBId Unlimited Login',
        'ConfirmCode UInt 355 Unlimited Login',
        'DepLoadCode UInt 356 Unlimited Login',
        'FinalLoadCode UInt 357 Unlimited Login',
    ])

    emit('KBLoadFlow_KRS', 'KBTargetSpecifyConfirm', [
        '{', '\tKBTargetSpecifyConfirm', '\t( ResolvedKBId SpecOk )', '\tConfirmCode', '\tPending', '}',
        '{',
        '\tUIntMul', '\t( SpecOk TenMulLf )', '\tConfirmCode', '\tTractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'ResolvedKBId String Service_KRS Unlimited Common',
        'SpecOk UInt 1 Unlimited Common',
        'TenMulLf UInt 10 Unlimited Common',
        'ConfirmCode UInt 358 Unlimited Login',
    ])

    emit('KBLoadFlow_KRS', 'KBLifecycleServiceLoopSource', [
        '{', '\tKBLifecycleServiceLoopSource', '\t( PollBudget )', '\tLoopSrcCode', '\tPending', '}',
        '{',
        '\tCopyElement', '\tPollBudget', '\tBudgetCopyLf', '\tTractable',
        '\tKBLifecycleServiceLoop', '\t( BudgetCopyLf )', '\tLoopSrcCode', '\tUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'PollBudget UInt 1 Unlimited Common',
        'BudgetCopyLf UInt 359 Unlimited Login',
        'LoopSrcCode UInt 360 Unlimited Login',
    ])

    emit('KBLoadFlow_KRS', 'KBLifecycleServiceLoop', [
        '{', '\tKBLifecycleServiceLoop', '\t( PollBudget )', '\tLoopHandledCode', '\tPending', '}',
        '{',
        '\tKBLifecycleQueuePoll', '\t( PollBudget )', '\tPollOrd', '\tTractable',
        '\tUIntFromStream', '\t( ZeroTxtLp )', '\tIdxZeroLp', '\tTraUntractable',
        '\tServiceOrderItemKeep', '\t( PollOrd IdxZeroLp )', '\tLoopHandledCode', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'PollBudget UInt 1 Unlimited Common',
        'ZeroTxtLp String 0 Unlimited Common',
        'PollOrd String PollOrd Unlimited Login',
        'IdxZeroLp UInt 361 Unlimited Login',
        'LoopHandledCode UInt 362 Unlimited Login',
    ])

    emit('KBLoadFlow_KRS', 'KBLoadExecuteFilter', [
        '{', '\tKBLoadExecuteFilter', '\t( TargetKBId )', '\tFilterOpened', '\tPending', '}',
        '{',
        '\tKBLoadFlowEvalCandidate', '\t( TargetKBId )', '\tProfileTagLf', '\tTractable',
        '\tFilterApplyAllowLoad', '\t( BSDM LoadExecProbS Mode4Lf LoadExecProbS ProfileTagLf )', '\tFilterOpened', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'BSDM SuperIndex 1 Unlimited Common',
        'TargetKBId String TargetKBId Unlimited Login',
        'ProfileTagLf String ProfileTagLf Unlimited Login',
        'LoadExecProbS String KBLoadExecute Unlimited Common',
        'Mode4Lf UInt 4 Unlimited Common',
        'FilterOpened String FilterOpened Unlimited Login',
    ])

    emit('KBLoadFlow_KRS', 'KBLoadFlowPullThenLoad', [
        '{', '\tKBLoadExecute', '\t( TargetKBId )', '\tLoadExecCode', '\tPending', '}',
        '{',
        '\tCopyElement', '\tTargetKBId', '\tTargetCopyPl', '\tTractable',
        '\tKBSyncPullKB', '\t( TargetCopyPl )', '\tPulledSyncCode', '\tUntractable',
        '\tKBLoadAfterPull', '\t( TargetCopyPl )', '\tReloadExecCode', '\tUntractable',
        '\tCopyElement', '\tReloadExecCode', '\tLoadExecCode', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String RemoteDemo_KRS Unlimited Common',
        'TargetCopyPl String TargetCopyPl Unlimited Login',
        'PulledSyncCode UInt 363 Unlimited Login',
        'ReloadExecCode UInt 364 Unlimited Login',
        'LoadExecCode UInt 365 Unlimited Login',
    ])

    emit('KBLoadFlow_KRS', 'KBLoadAfterPullFilter', [
        '{', '\tKBLoadAfterPullFilter', '\t( TargetKBId )', '\tFilterOpened', '\tPending', '}',
        '{',
        '\tKBLoadFlowEvalCandidate', '\t( TargetKBId )', '\tProfileTagAp', '\tTractable',
        '\tFilterApplyAllowLoad', '\t( BSDM AfterPullProbS Mode4Ap AfterPullProbS ProfileTagAp )', '\tFilterOpened', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'BSDM SuperIndex 1 Unlimited Common',
        'TargetKBId String TargetKBId Unlimited Login',
        'ProfileTagAp String ProfileTagAp Unlimited Login',
        'AfterPullProbS String KBLoadAfterPull Unlimited Common',
        'Mode4Ap UInt 4 Unlimited Common',
        'FilterOpened String FilterOpened Unlimited Login',
    ])

    emit('KBLoadFlow_KRS', 'KBLoadAfterPullFail', [
        '{', '\tKBLoadAfterPull', '\t( TargetKBId )', '\tLoadExecCode', '\tPending', '}',
        '{',
        '\tUIntFromStream', '\t( Err500ApTxt )', '\tLoadExecCode', '\tTractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String Unknown_KRS Unlimited Common',
        'Err500ApTxt String 500 Unlimited Common',
        'LoadExecCode UInt 367 Unlimited Login',
    ])

    emit('KBLoadFlow_KRS', 'KBLoadFlowNotInCatalog', [
        '{', '\tKBLoadExecute', '\t( TargetKBId )', '\tLoadExecCode', '\tPending', '}',
        '{',
        '\tUIntFromStream', '\t( Err404Txt )', '\tLoadExecCode', '\tTractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String Unknown_KRS Unlimited Common',
        'Err404Txt String 404 Unlimited Common',
        'LoadExecCode UInt 366 Unlimited Login',
    ])

    # -------------------------------------------------------------------------
    # (4) KBUnloadFlow_KRS (0x5E0000): Independent Unload Flow & Reverse-Ref Guard
    # -------------------------------------------------------------------------
    write_no_bom(os.path.join(KRS_DIR, 'KBUnloadFlow_KRS', 'branch_filters.txt'), '\n'.join([
        '# KBUnloadFlow_KRS 知识库安全卸载与逆依赖级联分支筛选声明表',
        'KBUnloadExecute\tKBUnloadExecuteFilter\tKBEntryShutdownFull\t-\tCanUnload\t-',
        'KBUnloadExecute\tKBUnloadExecuteFilter\tKBUnloadAlreadyNoop\t-\tAlreadyUnmounted\t-',
        'KBUnloadExecute\tKBUnloadExecuteFilter\tKBUnloadBlockedErr\t-\tBlockedByDependents\t-',
        'KBUnloadExecute\tKBUnloadExecuteFilter\tKBUnloadProtectedErr\t-\tProtectedOrMissing\t-',
        'KBUnloadExecute\tKBUnloadExecuteFilter\tKBUnloadCascadeStep\t-\tCascadeDependents\tKBEntryShutdownLeaf',
    ]) + '\n')

    emit('KBUnloadFlow_KRS', 'KBUnloadRequestSource', [
        '{', '\tKBUnloadRequestSource', '\t( TargetKBId PolicyCode )', '\tUnldSrcOut', '\tPending', '}',
        '{',
        '\tCopyElement', '\tTargetKBId', '\tTargetCopyUf', '\tTractable',
        '\tKBUnloadRequest', '\t( TargetCopyUf PolicyCode )', '\tUnldSrcOut', '\tUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String Calc_Debug_KRS Unlimited Common',
        'PolicyCode UInt 0 Unlimited Common',
        'TargetCopyUf String TargetCopyUf Unlimited Login',
        'UnldSrcOut UInt 370 Unlimited Login',
    ])

    emit('KBUnloadFlow_KRS', 'KBUnloadRequest', [
        '{', '\tKBUnloadRequest', '\t( TargetKBId PolicyCode )', '\tUnloadResultCode', '\tPending', '}',
        '{',
        '\tKBEntryTryLock', '\t( TargetKBId )', '\tLockUf', '\tTractable',
        '\tKBUnloadExecute', '\t( TargetKBId PolicyCode )', '\tUnldExecRes', '\tUntractable',
        '\tKBEntryUnlock', '\t( TargetKBId )', '\tUnlockUf', '\tTraUntractable',
        '\tCopyElement', '\tUnldExecRes', '\tUnloadResultCode', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String Calc_Debug_KRS Unlimited Common',
        'PolicyCode UInt 0 Unlimited Common',
        'LockUf UInt 371 Unlimited Login',
        'UnldExecRes UInt 372 Unlimited Login',
        'UnlockUf UInt 373 Unlimited Login',
        'UnloadResultCode UInt 374 Unlimited Login',
    ])

    emit('KBUnloadFlow_KRS', 'KBUnloadExecuteFilter', [
        '{', '\tKBUnloadExecuteFilter', '\t( TargetKBId PolicyCode )', '\tFilterOpened', '\tPending', '}',
        '{',
        '\tKBUnloadFlowEvalCandidate', '\t( TargetKBId PolicyCode )', '\tUnloadTagUf', '\tTractable',
        '\tFilterApplyAllowLoad', '\t( BSDM UnloadProbS Mode4Uf UnloadProbS UnloadTagUf )', '\tFilterOpened', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'BSDM SuperIndex 1 Unlimited Common',
        'TargetKBId String TargetKBId Unlimited Login',
        'PolicyCode String PolicyCode Unlimited Login',
        'UnloadTagUf String UnloadTagUf Unlimited Login',
        'UnloadProbS String KBUnloadExecute Unlimited Common',
        'Mode4Uf UInt 4 Unlimited Common',
        'FilterOpened String FilterOpened Unlimited Login',
    ])

    emit('KBUnloadFlow_KRS', 'KBUnloadAlreadyNoop', [
        '{', '\tKBUnloadExecute', '\t( TargetKBId PolicyCode )', '\tUnloadExecCode', '\tPending', '}',
        '{',
        '\tCopyElement', '\tNoop200Uf', '\tUnloadExecCode', '\tTractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String Calc_Debug_KRS Unlimited Common',
        'PolicyCode UInt 0 Unlimited Common',
        'Noop200Uf UInt 200 Unlimited Common',
        'UnloadExecCode UInt 375 Unlimited Login',
    ])

    emit('KBUnloadFlow_KRS', 'KBUnloadBlockedErr', [
        '{', '\tKBUnloadExecute', '\t( TargetKBId PolicyCode )', '\tUnloadExecCode', '\tPending', '}',
        '{',
        '\tUIntFromStream', '\t( Block409Txt )', '\tUnloadExecCode', '\tTractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String Calc_KRS Unlimited Common',
        'PolicyCode UInt 0 Unlimited Common',
        'Block409Txt String 409 Unlimited Common',
        'UnloadExecCode UInt 376 Unlimited Login',
    ])

    emit('KBUnloadFlow_KRS', 'KBUnloadProtectedErr', [
        '{', '\tKBUnloadExecute', '\t( TargetKBId PolicyCode )', '\tUnloadExecCode', '\tPending', '}',
        '{',
        '\tUIntFromStream', '\t( Prot403Txt )', '\tUnloadExecCode', '\tTractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String Service_KRS Unlimited Common',
        'PolicyCode UInt 0 Unlimited Common',
        'Prot403Txt String 403 Unlimited Common',
        'UnloadExecCode UInt 377 Unlimited Login',
    ])

    emit('KBUnloadFlow_KRS', 'KBUnloadCascadeStep', [
        '{', '\tKBUnloadExecute', '\t( TargetKBId PolicyCode )', '\tUnloadExecCode', '\tPending', '}',
        '{',
        '\tKBUnloadFirstDependent', '\t( TargetKBId )', '\tDepKBIdUf', '\tTractable',
        '\tKBEntryShutdownLeaf', '\t( DepKBIdUf )', '\tDepUnldCode', '\tUntractable',
        '\tKBUnloadDrainRemainingDeps', '\t( Engine TargetKBId )', '\tDrainedRemUf', '\tTraUntractable',
        '\tKBEntryShutdownTarget', '\t( TargetKBId )', '\tSelfUnldCode', '\tUntractable',
        '\tCopyElement', '\tSelfUnldCode', '\tUnloadExecCode', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'Engine SuperIndex 2 Unlimited Common',
        'TargetKBId String Calc_KRS Unlimited Common',
        'PolicyCode UInt 1 Unlimited Common',
        'DepKBIdUf String DepKBIdUf Unlimited Login',
        'DepUnldCode UInt 378 Unlimited Login',
        'DrainedRemUf UInt 379 Unlimited Login',
        'SelfUnldCode UInt 380 Unlimited Login',
        'UnloadExecCode UInt 381 Unlimited Login',
    ])

    # -------------------------------------------------------------------------
    # (5) KBComm_KRS (0x5A0000): 5-Step Git & Server Pull Pipelines (ping->pull->verify)
    # -------------------------------------------------------------------------
    emit('KBComm_KRS', 'KBCommChannelCheckSource', [
        '{', '\tKBCommChannelCheckSource', '\t( ChannelEndpoint )', '\tCommSrcOut', '\tPending', '}',
        '{',
        '\tCopyElement', '\tChannelEndpoint', '\tEpCopyCm', '\tTractable',
        '\tKBCommChannelCheck', '\t( EpCopyCm )', '\tCommSrcOut', '\tUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'ChannelEndpoint String git Unlimited Common',
        'EpCopyCm String EpCopyCm Unlimited Login',
        'CommSrcOut UInt 390 Unlimited Login',
    ])

    emit('KBComm_KRS', 'KBCommChannelCheck', [
        '{', '\tKBCommChannelCheck', '\t( ChannelEndpoint )', '\tCommReadyCode', '\tPending', '}',
        '{',
        '\tKBGitPing', '\t( ChannelEndpoint )', '\tGitAlive', '\tTractable',
        '\tKBCommHandshakeStep', '\t( ChannelEndpoint GitAlive )', '\tHandshakeScore', '\tUntractable',
        '\tUIntAdd', '\t( GitAlive HandshakeScore )', '\tCommReadyCode', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'ChannelEndpoint String git Unlimited Common',
        'GitAlive UInt 391 Unlimited Login',
        'HandshakeScore UInt 392 Unlimited Login',
        'CommReadyCode UInt 393 Unlimited Login',
    ])

    emit('KBComm_KRS', 'KBCommHandshakeStep', [
        '{', '\tKBCommHandshakeStep', '\t( ChannelEndpoint GitAlive )', '\tHandshakeScore', '\tPending', '}',
        '{',
        '\tKBServerPing', '\t( ChannelEndpoint )', '\tSrvAlive', '\tTractable',
        '\tUIntAdd', '\t( GitAlive SrvAlive )', '\tHandshakeScore', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'ChannelEndpoint String server Unlimited Common',
        'GitAlive UInt 1 Unlimited Common',
        'SrvAlive UInt 394 Unlimited Login',
        'HandshakeScore UInt 395 Unlimited Login',
    ])

    # Standard 5-step pull solutions: ping -> transfer -> verify -> finish
    for stem, prob, arg_nm, ping_map, xfer_map, base_u in [
        ('KBGitPullSingleKB', 'KBGitPullSingleKB', 'TargetKBId', 'KBGitPing', 'KBGitTransferSingleKB', 400),
        ('KBServerPullSingleKB', 'KBServerPullSingleKB', 'TargetKBId', 'KBServerPing', 'KBServerTransferSingleKB', 410),
        ('KBGitPullRoster', 'KBGitPullRoster', 'RosterTag', 'KBGitPing', 'KBGitTransferRoster', 420),
        ('KBServerPullRoster', 'KBServerPullRoster', 'RosterTag', 'KBServerPing', 'KBServerTransferRoster', 430),
    ]:
        emit('KBComm_KRS', stem, [
            '{', '\t' + prob, '\t( ' + arg_nm + ' )', '\tPullVerifyOk', '\tPending', '}',
            '{',
            '\t' + ping_map, '\t( ' + arg_nm + ' )', '\tPingOkC', '\tTractable',
            '\t' + xfer_map, '\t( ' + arg_nm + ' )', '\tXferOrdC', '\tTraUntractable',
            '\tUIntFromStream', '\t( ZeroTxtCm )', '\tIdx0Cm', '\tTraUntractable',
            '\tServiceOrderItemKeep', '\t( XferOrdC Idx0Cm )', '\tXferOkC', '\tTraUntractable',
            '\tUIntFromStream', '\t( OneTxtCm )', '\tIdx1Cm', '\tTraUntractable',
            '\tServiceOrderItemKeep', '\t( XferOrdC Idx1Cm )', '\tStagePathC', '\tTraUntractable',
            '\tUIntFromStream', '\t( TwoTxtCm )', '\tIdx2Cm', '\tTraUntractable',
            '\tServiceOrderItemKeep', '\t( XferOrdC Idx2Cm )', '\tExpectShaC', '\tTraUntractable',
            '\tKBCommPackVerify', '\t( StagePathC ExpectShaC )', '\tVerOrdC', '\tTraUntractable',
            '\tServiceOrderItemKeep', '\t( VerOrdC Idx0Cm )', '\tVerOkC', '\tTraUntractable',
            '\tUIntMul', '\t( XferOkC VerOkC )', '\tPullVerifyOk', '\tTraUntractable',
            '}',
        ], [
            'EmptyElement EmptyElement Null Unlimited Common',
            arg_nm + ' String RemoteDemo_KRS Unlimited Common',
            'ZeroTxtCm String 0 Unlimited Common',
            'OneTxtCm String 1 Unlimited Common',
            'TwoTxtCm String 2 Unlimited Common',
            'PingOkC UInt %d Unlimited Login' % (base_u + 1),
            'XferOrdC String XferOrdC_%s Unlimited Login' % stem,
            'Idx0Cm UInt %d Unlimited Login' % (base_u + 2),
            'XferOkC UInt %d Unlimited Login' % (base_u + 3),
            'Idx1Cm UInt %d Unlimited Login' % (base_u + 4),
            'StagePathC String StagePathC_%s Unlimited Login' % stem,
            'Idx2Cm UInt %d Unlimited Login' % (base_u + 5),
            'ExpectShaC String ExpectShaC_%s Unlimited Login' % stem,
            'VerOrdC String VerOrdC_%s Unlimited Login' % stem,
            'VerOkC UInt %d Unlimited Login' % (base_u + 6),
            'PullVerifyOk UInt %d Unlimited Login' % (base_u + 7),
        ])

    # -------------------------------------------------------------------------
    # (6) KBSync_KRS (0x5B0000): Filter 1 (Primary) -> Filter 2 (Priority Inversion) -> Atomic Replace
    # -------------------------------------------------------------------------
    write_no_bom(os.path.join(KRS_DIR, 'KBSync_KRS', 'branch_filters.txt'), '\n'.join([
        '# KBSync_KRS 双通道拉取首选筛选 1 与失败重试优先级反转筛选 2 声明表',
        'KBSyncPullKBPrimary\tKBSyncPrimaryFilter\tKBSyncPrimaryGitKB\t-\tgit\tKBGitPullSingleKB',
        'KBSyncPullKBPrimary\tKBSyncPrimaryFilter\tKBSyncPrimaryServerKB\t-\tserver\tKBServerPullSingleKB',
        'KBSyncPullKBPrimary\tKBSyncPrimaryFilter\tKBSyncPrimaryFailKB\t-\tprimary_fail\t-',
        'KBSyncPullKBRetry\tKBSyncRetryInvertFilter\tKBSyncRetryPassKB\t-\tskip_ok\t-',
        'KBSyncPullKBRetry\tKBSyncRetryInvertFilter\tKBSyncRetryGitKB\t-\tgit\tKBGitPullSingleKB',
        'KBSyncPullKBRetry\tKBSyncRetryInvertFilter\tKBSyncRetryServerKB\t-\tserver\tKBServerPullSingleKB',
        'KBSyncPullKBRetry\tKBSyncRetryInvertFilter\tKBSyncTerminalErrKB\t-\tterminal_error\t-',
        'KBSyncPullRosterPrimary\tKBSyncRosterPrimaryFilter\tKBSyncPrimaryGitRoster\t-\tgit\tKBGitPullRoster',
        'KBSyncPullRosterPrimary\tKBSyncRosterPrimaryFilter\tKBSyncPrimaryServerRoster\t-\tserver\tKBServerPullRoster',
        'KBSyncPullRosterPrimary\tKBSyncRosterPrimaryFilter\tKBSyncPrimaryFailRoster\t-\tprimary_fail\t-',
        'KBSyncPullRosterRetry\tKBSyncRosterInvertFilter\tKBSyncRetryPassRoster\t-\tskip_ok\t-',
        'KBSyncPullRosterRetry\tKBSyncRosterInvertFilter\tKBSyncRetryGitRoster\t-\tgit\tKBGitPullRoster',
        'KBSyncPullRosterRetry\tKBSyncRosterInvertFilter\tKBSyncRetryServerRoster\t-\tserver\tKBServerPullRoster',
        'KBSyncPullRosterRetry\tKBSyncRosterInvertFilter\tKBSyncTerminalErrRoster\t-\tterminal_error\t-',
    ]) + '\n')

    emit('KBSync_KRS', 'KBSyncPullKBSource', [
        '{', '\tKBSyncPullKBSource', '\t( TargetKBId )', '\tSyncSrcOut', '\tPending', '}',
        '{',
        '\tCopyElement', '\tTargetKBId', '\tSyncCopyId', '\tTractable',
        '\tKBSyncPullKB', '\t( SyncCopyId )', '\tSyncSrcOut', '\tUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String RemoteDemo_KRS Unlimited Common',
        'SyncCopyId String SyncCopyId Unlimited Login',
        'SyncSrcOut UInt 440 Unlimited Login',
    ])

    emit('KBSync_KRS', 'KBSyncPullKB', [
        '{', '\tKBSyncPullKB', '\t( TargetKBId )', '\tSyncResultCode', '\tPending', '}',
        '{',
        '\tCopyElement', '\tTargetKBId', '\tSyncIdCopy', '\tTractable',
        '\tKBSyncPullKBPrimary', '\t( SyncIdCopy )', '\tPrimaryOk', '\tUntractable',
        '\tKBSyncPullKBRetry', '\t( SyncIdCopy PrimaryOk )', '\tFinalPullOk', '\tUntractable',
        '\tKBSyncAtomicCommitKB', '\t( SyncIdCopy FinalPullOk )', '\tSyncResultCode', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String RemoteDemo_KRS Unlimited Common',
        'SyncIdCopy String SyncIdCopy Unlimited Login',
        'PrimaryOk UInt 441 Unlimited Login',
        'FinalPullOk UInt 442 Unlimited Login',
        'SyncResultCode UInt 443 Unlimited Login',
    ])

    emit('KBSync_KRS', 'KBSyncPrimaryFilter', [
        '{', '\tKBSyncPrimaryFilter', '\t( TargetKBId )', '\tFilterOpened', '\tPending', '}',
        '{',
        '\tKBSyncEvalPrimaryRoute', '\t( TargetKBId )', '\tRouteTag1', '\tTractable',
        '\tFilterApplyAllowLoad', '\t( BSDM SyncPriProbS Mode4Sy1 SyncPriProbS RouteTag1 )', '\tFilterOpened', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'BSDM SuperIndex 1 Unlimited Common',
        'TargetKBId String TargetKBId Unlimited Login',
        'RouteTag1 String RouteTag1 Unlimited Login',
        'SyncPriProbS String KBSyncPullKBPrimary Unlimited Common',
        'Mode4Sy1 UInt 4 Unlimited Common',
        'FilterOpened String FilterOpened Unlimited Login',
    ])

    emit('KBSync_KRS', 'KBSyncRetryInvertFilter', [
        '{', '\tKBSyncRetryInvertFilter', '\t( TargetKBId PrimaryOk )', '\tFilterOpened', '\tPending', '}',
        '{',
        '\tKBSyncEvalInvertedRoute', '\t( TargetKBId PrimaryOk )', '\tRouteTag2', '\tTractable',
        '\tFilterApplyAllowLoad', '\t( BSDM SyncRetProbS Mode4Sy2 SyncRetProbS RouteTag2 )', '\tFilterOpened', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'BSDM SuperIndex 1 Unlimited Common',
        'TargetKBId String TargetKBId Unlimited Login',
        'PrimaryOk String PrimaryOk Unlimited Login',
        'RouteTag2 String RouteTag2 Unlimited Login',
        'SyncRetProbS String KBSyncPullKBRetry Unlimited Common',
        'Mode4Sy2 UInt 4 Unlimited Common',
        'FilterOpened String FilterOpened Unlimited Login',
    ])

    for stem, prob, params, delegate_task, const_val, u_seed in [
        ('KBSyncPrimaryGitKB', 'KBSyncPullKBPrimary', ['TargetKBId'], 'KBGitPullSingleKB', None, 445),
        ('KBSyncPrimaryServerKB', 'KBSyncPullKBPrimary', ['TargetKBId'], 'KBServerPullSingleKB', None, 447),
        ('KBSyncPrimaryFailKB', 'KBSyncPullKBPrimary', ['TargetKBId'], None, 0, 449),
        ('KBSyncRetryPassKB', 'KBSyncPullKBRetry', ['TargetKBId', 'PrimaryOk'], None, 1, 451),
        ('KBSyncRetryGitKB', 'KBSyncPullKBRetry', ['TargetKBId', 'PrimaryOk'], 'KBGitPullSingleKB', None, 453),
        ('KBSyncRetryServerKB', 'KBSyncPullKBRetry', ['TargetKBId', 'PrimaryOk'], 'KBServerPullSingleKB', None, 455),
        ('KBSyncTerminalErrKB', 'KBSyncPullKBRetry', ['TargetKBId', 'PrimaryOk'], None, 0, 457),
    ]:
        p_str = '( %s )' % ' '.join(params)
        pi_l = ['EmptyElement EmptyElement Null Unlimited Common',
                'TargetKBId String RemoteDemo_KRS Unlimited Common']
        if 'PrimaryOk' in params:
            pi_l.append('PrimaryOk UInt 0 Unlimited Common')
        if delegate_task:
            lan_l = [
                '{', '\t' + prob, '\t' + p_str, '\tBranchPullOk', '\tPending', '}',
                '{',
                '\tCopyElement', '\tTargetKBId', '\tTargetCopyBr', '\tTractable',
                '\t' + delegate_task, '\t( TargetCopyBr )', '\tBranchPullOk', '\tUntractable',
                '}',
            ]
            pi_l += ['TargetCopyBr String TargetCopyBr Unlimited Login',
                     'BranchPullOk UInt %d Unlimited Login' % u_seed]
        else:
            cname = 'ConstTxt_%s' % stem
            lan_l = [
                '{', '\t' + prob, '\t' + p_str, '\tBranchPullOk', '\tPending', '}',
                '{',
                '\tUIntFromStream', '\t( ' + cname + ' )', '\tBranchPullOk', '\tTractable',
                '}',
            ]
            pi_l += ['%s String %d Unlimited Common' % (cname, const_val),
                     'BranchPullOk UInt %d Unlimited Login' % u_seed]
        emit('KBSync_KRS', stem, lan_l, pi_l)

    # Roster sync equivalents
    emit('KBSync_KRS', 'KBSyncPullRosterSource', [
        '{', '\tKBSyncPullRosterSource', '\t( RosterTag )', '\tRosSrcOut', '\tPending', '}',
        '{',
        '\tCopyElement', '\tRosterTag', '\tRosTagCopy', '\tTractable',
        '\tKBSyncPullRoster', '\t( RosTagCopy )', '\tRosSrcOut', '\tUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'RosterTag String default_roster Unlimited Common',
        'RosTagCopy String RosTagCopy Unlimited Login',
        'RosSrcOut UInt 460 Unlimited Login',
    ])

    emit('KBSync_KRS', 'KBSyncPullRoster', [
        '{', '\tKBSyncPullRoster', '\t( RosterTag )', '\tRosterSyncCode', '\tPending', '}',
        '{',
        '\tCopyElement', '\tRosterTag', '\tRosTagCp', '\tTractable',
        '\tKBSyncPullRosterPrimary', '\t( RosTagCp )', '\tRosPriOk', '\tUntractable',
        '\tKBSyncPullRosterRetry', '\t( RosTagCp RosPriOk )', '\tRosFinalOk', '\tUntractable',
        '\tKBSyncCommitRoster', '\t( RosFinalOk )', '\tRosterSyncCode', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'RosterTag String default_roster Unlimited Common',
        'RosTagCp String RosTagCp Unlimited Login',
        'RosPriOk UInt 461 Unlimited Login',
        'RosFinalOk UInt 462 Unlimited Login',
        'RosterSyncCode UInt 463 Unlimited Login',
    ])

    emit('KBSync_KRS', 'KBSyncRosterPrimaryFilter', [
        '{', '\tKBSyncRosterPrimaryFilter', '\t( RosterTag )', '\tFilterOpened', '\tPending', '}',
        '{',
        '\tKBSyncEvalPrimaryRoute', '\t( RosterTag )', '\tRosRoute1', '\tTractable',
        '\tFilterApplyAllowLoad', '\t( BSDM RosPriProbS Mode4Ros1 RosPriProbS RosRoute1 )', '\tFilterOpened', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'BSDM SuperIndex 1 Unlimited Common',
        'RosterTag String RosterTag Unlimited Login',
        'RosRoute1 String RosRoute1 Unlimited Login',
        'RosPriProbS String KBSyncPullRosterPrimary Unlimited Common',
        'Mode4Ros1 UInt 4 Unlimited Common',
        'FilterOpened String FilterOpened Unlimited Login',
    ])

    emit('KBSync_KRS', 'KBSyncRosterInvertFilter', [
        '{', '\tKBSyncRosterInvertFilter', '\t( RosterTag RosPriOk )', '\tFilterOpened', '\tPending', '}',
        '{',
        '\tKBSyncEvalInvertedRoute', '\t( RosterTag RosPriOk )', '\tRosRoute2', '\tTractable',
        '\tFilterApplyAllowLoad', '\t( BSDM RosRetProbS Mode4Ros2 RosRetProbS RosRoute2 )', '\tFilterOpened', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'BSDM SuperIndex 1 Unlimited Common',
        'RosterTag String RosterTag Unlimited Login',
        'RosPriOk String RosPriOk Unlimited Login',
        'RosRoute2 String RosRoute2 Unlimited Login',
        'RosRetProbS String KBSyncPullRosterRetry Unlimited Common',
        'Mode4Ros2 UInt 4 Unlimited Common',
        'FilterOpened String FilterOpened Unlimited Login',
    ])

    for stem, prob, params, delegate_task, const_val, u_seed in [
        ('KBSyncPrimaryGitRoster', 'KBSyncPullRosterPrimary', ['RosterTag'], 'KBGitPullRoster', None, 465),
        ('KBSyncPrimaryServerRoster', 'KBSyncPullRosterPrimary', ['RosterTag'], 'KBServerPullRoster', None, 467),
        ('KBSyncPrimaryFailRoster', 'KBSyncPullRosterPrimary', ['RosterTag'], None, 0, 469),
        ('KBSyncRetryPassRoster', 'KBSyncPullRosterRetry', ['RosterTag', 'RosPriOk'], None, 1, 471),
        ('KBSyncRetryGitRoster', 'KBSyncPullRosterRetry', ['RosterTag', 'RosPriOk'], 'KBGitPullRoster', None, 473),
        ('KBSyncRetryServerRoster', 'KBSyncPullRosterRetry', ['RosterTag', 'RosPriOk'], 'KBServerPullRoster', None, 475),
        ('KBSyncTerminalErrRoster', 'KBSyncPullRosterRetry', ['RosterTag', 'RosPriOk'], None, 0, 477),
    ]:
        p_str = '( %s )' % ' '.join(params)
        pi_l = ['EmptyElement EmptyElement Null Unlimited Common',
                'RosterTag String default_roster Unlimited Common']
        if 'RosPriOk' in params:
            pi_l.append('RosPriOk UInt 0 Unlimited Common')
        if delegate_task:
            lan_l = [
                '{', '\t' + prob, '\t' + p_str, '\tRosBranchOk', '\tPending', '}',
                '{',
                '\tCopyElement', '\tRosterTag', '\tRosTagBr', '\tTractable',
                '\t' + delegate_task, '\t( RosTagBr )', '\tRosBranchOk', '\tUntractable',
                '}',
            ]
            pi_l += ['RosTagBr String RosTagBr Unlimited Login',
                     'RosBranchOk UInt %d Unlimited Login' % u_seed]
        else:
            rcname = 'RosConstTxt_%s' % stem
            lan_l = [
                '{', '\t' + prob, '\t' + p_str, '\tRosBranchOk', '\tPending', '}',
                '{',
                '\tUIntFromStream', '\t( ' + rcname + ' )', '\tRosBranchOk', '\tTractable',
                '}',
            ]
            pi_l += ['%s String %d Unlimited Common' % (rcname, const_val),
                     'RosBranchOk UInt %d Unlimited Login' % u_seed]
        emit('KBSync_KRS', stem, lan_l, pi_l)

    # -------------------------------------------------------------------------
    # (7) KBVersion_KRS (0x5C0000): Version Compare & Cold/Hot Update Pipeline
    # -------------------------------------------------------------------------
    write_no_bom(os.path.join(KRS_DIR, 'KBVersion_KRS', 'branch_filters.txt'), '\n'.join([
        '# KBVersion_KRS 版本判定与冷/热增量更新分支筛选声明表',
        'KBVersionDispatchUpdate\tKBVersionActionFilter\tKBVersionNoopUpToDate\t-\tUpToDate\t-',
        'KBVersionDispatchUpdate\tKBVersionActionFilter\tKBVersionUpdateCold\t-\tOutdatedCold\tKBSyncPullKB',
        'KBVersionDispatchUpdate\tKBVersionActionFilter\tKBVersionUpdateHot\t-\tOutdatedHot\tKBUnloadRequest',
    ]) + '\n')

    emit('KBVersion_KRS', 'KBVersionCheckAndUpdateSource', [
        '{', '\tKBVersionCheckAndUpdateSource', '\t( TargetKBId )', '\tVerSrcOut', '\tPending', '}',
        '{',
        '\tCopyElement', '\tTargetKBId', '\tVerTargetCopy', '\tTractable',
        '\tKBVersionCheckAndUpdate', '\t( VerTargetCopy )', '\tVerSrcOut', '\tUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String Service_KRS Unlimited Common',
        'VerTargetCopy String VerTargetCopy Unlimited Login',
        'VerSrcOut UInt 480 Unlimited Login',
    ])

    emit('KBVersion_KRS', 'KBVersionCheckAndUpdate', [
        '{', '\tKBVersionCheckAndUpdate', '\t( TargetKBId )', '\tVersionResultCode', '\tPending', '}',
        '{',
        '\tKBVersionCompareTarget', '\t( TargetKBId )', '\tCmpOrdV', '\tTractable',
        '\tUIntFromStream', '\t( ZeroTxtVr )', '\tIdx0Vr', '\tTraUntractable',
        '\tServiceOrderItemKeep', '\t( CmpOrdV Idx0Vr )', '\tDiffVerdict', '\tTraUntractable',
        '\tKBVersionDispatchUpdate', '\t( TargetKBId )', '\tUpdateActCode', '\tUntractable',
        '\tUIntAdd', '\t( DiffVerdict UpdateActCode )', '\tVersionResultCode', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String Service_KRS Unlimited Common',
        'ZeroTxtVr String 0 Unlimited Common',
        'CmpOrdV String CmpOrdV Unlimited Login',
        'Idx0Vr UInt 481 Unlimited Login',
        'DiffVerdict UInt 482 Unlimited Login',
        'UpdateActCode UInt 483 Unlimited Login',
        'VersionResultCode UInt 484 Unlimited Login',
    ])

    emit('KBVersion_KRS', 'KBVersionActionFilter', [
        '{', '\tKBVersionActionFilter', '\t( TargetKBId )', '\tFilterOpened', '\tPending', '}',
        '{',
        '\tKBVersionCompareTarget', '\t( TargetKBId )', '\tCmpOrdVf', '\tTractable',
        '\tUIntFromStream', '\t( FourTxtVf )', '\tIdx4Vf', '\tTraUntractable',
        '\tServiceOrderItemKeep', '\t( CmpOrdVf Idx4Vf )', '\tActTagVf', '\tTraUntractable',
        '\tFilterApplyAllowLoad', '\t( BSDM VerProbS Mode4Vf VerProbS ActTagVf )', '\tFilterOpened', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'BSDM SuperIndex 1 Unlimited Common',
        'TargetKBId String TargetKBId Unlimited Login',
        'FourTxtVf String 4 Unlimited Common',
        'Idx4Vf String Idx4Vf Unlimited Login',
        'CmpOrdVf String CmpOrdVf Unlimited Login',
        'ActTagVf String ActTagVf Unlimited Login',
        'VerProbS String KBVersionDispatchUpdate Unlimited Common',
        'Mode4Vf UInt 4 Unlimited Common',
        'FilterOpened String FilterOpened Unlimited Login',
    ])

    emit('KBVersion_KRS', 'KBVersionNoopUpToDate', [
        '{', '\tKBVersionDispatchUpdate', '\t( TargetKBId )', '\tUpdateActCode', '\tPending', '}',
        '{',
        '\tUIntFromStream', '\t( Code300Txt )', '\tUpdateActCode', '\tTractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String Service_KRS Unlimited Common',
        'Code300Txt String 300 Unlimited Common',
        'UpdateActCode UInt 485 Unlimited Login',
    ])

    emit('KBVersion_KRS', 'KBVersionUpdateCold', [
        '{', '\tKBVersionDispatchUpdate', '\t( TargetKBId )', '\tUpdateActCode', '\tPending', '}',
        '{',
        '\tCopyElement', '\tTargetKBId', '\tColdIdCopy', '\tTractable',
        '\tKBSyncPullKB', '\t( ColdIdCopy )', '\tColdPullRes', '\tUntractable',
        '\tKBVersionSyncLocalStamp', '\t( ColdIdCopy )', '\tUpdateActCode', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String RemoteDemo_KRS Unlimited Common',
        'ColdIdCopy String ColdIdCopy Unlimited Login',
        'ColdPullRes UInt 486 Unlimited Login',
        'UpdateActCode UInt 487 Unlimited Login',
    ])

    emit('KBVersion_KRS', 'KBVersionUpdateHot', [
        '{', '\tKBVersionDispatchUpdate', '\t( TargetKBId )', '\tUpdateActCode', '\tPending', '}',
        '{',
        '\tCopyElement', '\tTargetKBId', '\tHotIdCopy', '\tTractable',
        '\tKBUnloadRequest', '\t( HotIdCopy OnePolVr )', '\tHotUnldCode', '\tUntractable',
        '\tKBSyncPullKB', '\t( HotIdCopy )', '\tHotPullCode', '\tUntractable',
        '\tKBVersionSyncLocalStamp', '\t( HotIdCopy )', '\tSyncedRevVr', '\tTraUntractable',
        '\tKBLoadRequest', '\t( HotIdCopy )', '\tHotReloadCode', '\tUntractable',
        '\tCopyElement', '\tSyncedRevVr', '\tUpdateActCode', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String RemoteDemo_KRS Unlimited Common',
        'HotIdCopy String HotIdCopy Unlimited Login',
        'OnePolVr String 1 Unlimited Common',
        'HotUnldCode UInt 488 Unlimited Login',
        'HotPullCode UInt 489 Unlimited Login',
        'SyncedRevVr UInt 490 Unlimited Login',
        'HotReloadCode UInt 491 Unlimited Login',
        'UpdateActCode UInt 492 Unlimited Login',
    ])

    # -------------------------------------------------------------------------
    # (8) KBPublish_KRS (0x5D0000): Validate -> Allocate Anchor/Bump Rev -> Export
    # -------------------------------------------------------------------------
    emit('KBPublish_KRS', 'KBPublishRegisterKBSource', [
        '{', '\tKBPublishRegisterKBSource', '\t( TargetKBId SemverHint )', '\tPubSrcOut', '\tPending', '}',
        '{',
        '\tCopyElement', '\tTargetKBId', '\tPubCopyId', '\tTractable',
        '\tKBPublishRegisterKB', '\t( PubCopyId SemverHint )', '\tPubSrcOut', '\tUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String CategoryService_KRS Unlimited Common',
        'SemverHint String 1.0.0 Unlimited Common',
        'PubCopyId String PubCopyId Unlimited Login',
        'PubSrcOut UInt 495 Unlimited Login',
    ])

    emit('KBPublish_KRS', 'KBPublishRegisterKB', [
        '{', '\tKBPublishRegisterKB', '\t( TargetKBId SemverHint )', '\tPublishedCode', '\tPending', '}',
        '{',
        '\tKBPublishValidateLocal', '\t( TargetKBId )', '\tValOrdPb', '\tTractable',
        '\tUIntFromStream', '\t( ZeroTxtPb )', '\tIdx0Pb', '\tTraUntractable',
        '\tServiceOrderItemKeep', '\t( ValOrdPb Idx0Pb )', '\tValidOkPb', '\tTraUntractable',
        '\tKBPublishAllocateStep', '\t( TargetKBId SemverHint )', '\tAllocRevPb', '\tUntractable',
        '\tKBPublishExportStep', '\t( TargetKBId AllocRevPb )', '\tExportOkPb', '\tUntractable',
        '\tUIntAdd', '\t( AllocRevPb ExportOkPb )', '\tPublishedCode', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String CategoryService_KRS Unlimited Common',
        'SemverHint String 1.0.0 Unlimited Common',
        'ZeroTxtPb String 0 Unlimited Common',
        'ValOrdPb String ValOrdPb Unlimited Login',
        'Idx0Pb UInt 496 Unlimited Login',
        'ValidOkPb UInt 497 Unlimited Login',
        'AllocRevPb UInt 498 Unlimited Login',
        'ExportOkPb UInt 499 Unlimited Login',
        'PublishedCode UInt 500 Unlimited Login',
    ])

    emit('KBPublish_KRS', 'KBPublishAllocateStep', [
        '{', '\tKBPublishAllocateStep', '\t( TargetKBId SemverHint )', '\tAllocRevPb', '\tPending', '}',
        '{',
        '\tKBPublishAllocOrBumpAnchor', '\t( TargetKBId SemverHint )', '\tAllocOrdPb', '\tTractable',
        '\tUIntFromStream', '\t( ThreeTxtPb )', '\tIdx3Pb', '\tTraUntractable',
        '\tServiceOrderItemKeep', '\t( AllocOrdPb Idx3Pb )', '\tAllocRevPb', '\tTraUntractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String CategoryService_KRS Unlimited Common',
        'SemverHint String 1.0.0 Unlimited Common',
        'ThreeTxtPb String 3 Unlimited Common',
        'AllocOrdPb String AllocOrdPb Unlimited Login',
        'Idx3Pb UInt 501 Unlimited Login',
        'AllocRevPb UInt 502 Unlimited Login',
    ])

    emit('KBPublish_KRS', 'KBPublishExportStep', [
        '{', '\tKBPublishExportStep', '\t( TargetKBId AllocRevPb )', '\tExportOkPb', '\tPending', '}',
        '{',
        '\tKBPublishExportToRegistry', '\t( TargetKBId )', '\tExportOkPb', '\tTractable',
        '}',
    ], [
        'EmptyElement EmptyElement Null Unlimited Common',
        'TargetKBId String CategoryService_KRS Unlimited Common',
        'AllocRevPb UInt 1 Unlimited Common',
        'ExportOkPb UInt 503 Unlimited Login',
    ])

    return by_kb


# =============================================================================
# 2. Generate 8 *_Debug_KRS replacement solutions & 8 decomposition test cases
# =============================================================================
SUITE_DBG_SPECS = [
    {
        'dbg_dir': 'KBEntry_Debug_KRS',
        'target_kb': 'KBEntry_KRS',
        'sim_map': 'KBEntryDebugSim',
        'replacements': [
            ('KBEntryAuditStep', ['TargetKBId', 'ExistsFlag'], 'AuditCode', 9310),
        ],
        'case': {
            'id': 'kbentry_catalog_check_decomp',
            'owner': 'KBEntry_Debug_KRS',
            'targetKb': 'KBEntry_KRS',
            'name': 'KBEntryCatalogCheckSource',
            'stem': 'KBEntryCatalogCheckSource',
            'rounds': 160,
            'args': {},
            'stubs': {
                'KBEntryAuditStep': {'stem': 'KBEntryAuditStep_DbgReplace', 'out': 20},
            },
            'expect': {'SrcOut': 21},
            'expectStubs': ['KBEntryAuditStep'],
            'note': '检验条目维护知识库 KBEntryCatalogCheck 查询本地条目字典后拆分为 KBEntryAuditStep 启发性子任务并完成收敛（1+20=21）。',
        },
    },
    {
        'dbg_dir': 'KBLoadFlow_Debug_KRS',
        'target_kb': 'KBLoadFlow_KRS',
        'sim_map': 'KBLoadFlowDebugSim',
        'replacements': [
            ('KBTargetSpecifyConfirm', ['ResolvedKBId', 'SpecOk'], 'ConfirmCode', 9320),
            ('KBLoadRequest', ['ResolvedKBId'], 'DepLoadCode', 9321),
        ],
        'case': {
            'id': 'kbloadflow_specify_and_load_decomp',
            'owner': 'KBLoadFlow_Debug_KRS',
            'targetKb': 'KBLoadFlow_KRS',
            'name': 'KBTargetSpecifyAndLoadSource',
            'stem': 'KBTargetSpecifyAndLoadSource',
            'rounds': 180,
            'args': {},
            'stubs': {
                'KBTargetSpecifyConfirm': {'stem': 'KBTargetSpecifyConfirm_DbgReplace', 'out': 10},
                'KBLoadRequest': {'stem': 'KBLoadRequest_DbgReplace', 'out': 103},
            },
            'expect': {'SpecSrcOut': 113},
            'expectStubs': ['KBTargetSpecifyConfirm', 'KBLoadRequest'],
            'note': '检验加载流程知识库 KBTargetSpecifyAndLoad 完成目标指明后拆分为 KBTargetSpecifyConfirm 与 KBLoadRequest 两个子任务并汇聚（10+103=113）。',
        },
    },
    {
        'dbg_dir': 'KBDepend_Debug_KRS',
        'target_kb': 'KBDepend_KRS',
        'sim_map': 'KBDependDebugSim',
        'replacements': [
            ('KBDependTraverseStep', ['PlanId', 'ZeroCursor'], 'TravCode', 9330),
        ],
        'case': {
            'id': 'kbdepend_load_request_decomp',
            'owner': 'KBDepend_Debug_KRS',
            'targetKb': 'KBDepend_KRS',
            'name': 'KBLoadRequestSource',
            'stem': 'KBLoadRequestSource',
            'rounds': 160,
            'args': {},
            'stubs': {
                'KBDependTraverseStep': {'stem': 'KBDependTraverseStep_DbgReplace', 'out': 104},
            },
            'expect': {'LoadSrcOut': 104},
            'expectStubs': ['KBDependTraverseStep'],
            'note': '检验依赖分析知识库 KBLoadRequest 初始化拓扑计划表单后拆分为 KBDependTraverseStep 遍历子任务并在收尾释放计划表单。',
        },
    },
    {
        'dbg_dir': 'KBComm_Debug_KRS',
        'target_kb': 'KBComm_KRS',
        'sim_map': 'KBCommDebugSim',
        'replacements': [
            ('KBCommHandshakeStep', ['ChannelEndpoint', 'GitAlive'], 'HandshakeScore', 9340),
        ],
        'case': {
            'id': 'kbcomm_channel_check_decomp',
            'owner': 'KBComm_Debug_KRS',
            'targetKb': 'KBComm_KRS',
            'name': 'KBCommChannelCheckSource',
            'stem': 'KBCommChannelCheckSource',
            'rounds': 160,
            'args': {},
            'stubs': {
                'KBCommHandshakeStep': {'stem': 'KBCommHandshakeStep_DbgReplace', 'out': 50},
            },
            'expect': {'CommSrcOut': 50},
            'expectStubs': ['KBCommHandshakeStep'],
            'note': '检验通信知识库 KBCommChannelCheck 执行连通性探活后拆分为 KBCommHandshakeStep 协议握手子任务并收敛。',
        },
    },
    {
        'dbg_dir': 'KBSync_Debug_KRS',
        'target_kb': 'KBSync_KRS',
        'sim_map': 'KBSyncDebugSim',
        'replacements': [
            ('KBSyncPullKBPrimary', ['TargetKBId'], 'PrimaryOk', 9350),
            ('KBSyncPullKBRetry', ['TargetKBId', 'PrimaryOk'], 'FinalPullOk', 9351),
        ],
        'case': {
            'id': 'kbsync_pull_kb_decomp',
            'owner': 'KBSync_Debug_KRS',
            'targetKb': 'KBSync_KRS',
            'name': 'KBSyncPullKBSource',
            'stem': 'KBSyncPullKBSource',
            'rounds': 180,
            'args': {},
            'stubs': {
                'KBSyncPullKBPrimary': {'stem': 'KBSyncPullKBPrimary_DbgReplace', 'out': 0},
                'KBSyncPullKBRetry': {'stem': 'KBSyncPullKBRetry_DbgReplace', 'out': 0},
            },
            'expect': {'SyncSrcOut': 500},
            'expectStubs': ['KBSyncPullKBPrimary', 'KBSyncPullKBRetry'],
            'note': '检验本地化/同步知识库 KBSyncPullKB 依次拆分为首选通道拉取 KBSyncPullKBPrimary 与优先级反转重试 KBSyncPullKBRetry，双双失败时显式产出错误信号 500。',
        },
    },
    {
        'dbg_dir': 'KBUnloadFlow_Debug_KRS',
        'target_kb': 'KBUnloadFlow_KRS',
        'sim_map': 'KBUnloadFlowDebugSim',
        'replacements': [
            ('KBUnloadExecute', ['TargetKBId', 'PolicyCode'], 'UnldExecRes', 9360),
        ],
        'case': {
            'id': 'kbunloadflow_request_decomp',
            'owner': 'KBUnloadFlow_Debug_KRS',
            'targetKb': 'KBUnloadFlow_KRS',
            'name': 'KBUnloadRequestSource',
            'stem': 'KBUnloadRequestSource',
            'rounds': 160,
            'args': {},
            'stubs': {
                'KBUnloadExecute': {'stem': 'KBUnloadExecute_DbgReplace', 'out': 201},
            },
            'expect': {'UnldSrcOut': 201},
            'expectStubs': ['KBUnloadExecute'],
            'note': '检验卸载流程知识库 KBUnloadRequest 加防重锁后拆分为 KBUnloadExecute 启发性子任务并在完成后解锁返回 201。',
        },
    },
    {
        'dbg_dir': 'KBVersion_Debug_KRS',
        'target_kb': 'KBVersion_KRS',
        'sim_map': 'KBVersionDebugSim',
        'replacements': [
            ('KBVersionDispatchUpdate', ['TargetKBId'], 'UpdateActCode', 9370),
        ],
        'case': {
            'id': 'kbversion_check_update_decomp',
            'owner': 'KBVersion_Debug_KRS',
            'targetKb': 'KBVersion_KRS',
            'name': 'KBVersionCheckAndUpdateSource',
            'stem': 'KBVersionCheckAndUpdateSource',
            'rounds': 160,
            'args': {},
            'stubs': {
                'KBVersionDispatchUpdate': {'stem': 'KBVersionDispatchUpdate_DbgReplace', 'out': 300},
            },
            'expect': {'VerSrcOut': 300},
            'expectStubs': ['KBVersionDispatchUpdate'],
            'note': '检验版本控制知识库 KBVersionCheckAndUpdate 执行线性版本戳比对后拆分为 KBVersionDispatchUpdate 更新分派子任务并收敛。',
        },
    },
    {
        'dbg_dir': 'KBPublish_Debug_KRS',
        'target_kb': 'KBPublish_KRS',
        'sim_map': 'KBPublishDebugSim',
        'replacements': [
            ('KBPublishAllocateStep', ['TargetKBId', 'SemverHint'], 'AllocRevPb', 9380),
            ('KBPublishExportStep', ['TargetKBId', 'AllocRevPb'], 'ExportOkPb', 9381),
        ],
        'case': {
            'id': 'kbpublish_register_kb_decomp',
            'owner': 'KBPublish_Debug_KRS',
            'targetKb': 'KBPublish_KRS',
            'name': 'KBPublishRegisterKBSource',
            'stem': 'KBPublishRegisterKBSource',
            'rounds': 180,
            'args': {},
            'stubs': {
                'KBPublishAllocateStep': {'stem': 'KBPublishAllocateStep_DbgReplace', 'out': 2},
                'KBPublishExportStep': {'stem': 'KBPublishExportStep_DbgReplace', 'out': 1},
            },
            'expect': {'PubSrcOut': 3},
            'expectStubs': ['KBPublishAllocateStep', 'KBPublishExportStep'],
            'note': '检验发布知识库 KBPublishRegisterKB 核验本地知识库后依次拆分为锚定/版本分配 KBPublishAllocateStep 与注册表导出 KBPublishExportStep（2+1=3）。',
        },
    },
]


def generate_all_debug_solutions():
    """Generates *_DbgReplace.{lan,pi} in KRS/<DbgKB>/solutions/ for all 8 debug KBs."""
    out_map = {}
    u_counter = 230
    for dspec in SUITE_DBG_SPECS:
        dbg_dir = dspec['dbg_dir']
        sim_map = dspec['sim_map']
        sol_out = os.path.join(KRS_DIR, dbg_dir, 'solutions')
        stems = []
        for task_nm, params, out_var, def_val in dspec['replacements']:
            stem = task_nm + '_DbgReplace'
            dom_str = '( %s )' % (' '.join(params))
            lan_txt = (
                '{\n'
                '\t%s\n'
                '\t%s\n'
                '\t%s\n'
                '\tPending\n'
                '}\n'
                '{\n'
                '\t%s\n'
                '\t( SimKeyS SimDefaultOut )\n'
                '\t%s\n'
                '\tTractable\n'
                '}\n'
            ) % (task_nm, dom_str, out_var, sim_map, out_var)

            pi_lines = [
                'EmptyElement EmptyElement Null Unlimited Common',
                'Engine SuperIndex 2 Unlimited Common',
            ]
            for idx, p in enumerate(params):
                pi_lines.append('%s String Slot_%s_%s Unlimited Login' % (p, p, stem))
            u_counter += 1
            pi_lines.append('%s String Slot_%s_%s Unlimited Login' % (out_var, out_var, stem))
            pi_lines.append('SimKeyS String %s Unlimited Common' % task_nm)
            pi_lines.append('SimDefaultOut UInt %d Unlimited Common' % (def_val if def_val < 250 else (def_val % 200 + 10)))
            write_no_bom(os.path.join(sol_out, stem + '.lan'), lan_txt)
            write_no_bom(os.path.join(sol_out, stem + '.pi'), '\n'.join(pi_lines) + '\n')
            stems.append(stem)
        out_map[dbg_dir] = stems
    return out_map


def update_dbg_cases_json():
    suite_owners = {d['dbg_dir'] for d in SUITE_DBG_SPECS}
    new_cases = [d['case'] for d in SUITE_DBG_SPECS]
    for path in (
        os.path.join(HERE, 'dbg_cases.all.json'),
        os.path.join(ROOT, '前端网页', 'app', 'server', 'data', 'dbg_cases.all.json'),
    ):
        if not os.path.isfile(path):
            continue
        raw = json.load(open(path, encoding='utf-8'))
        cases = [c for c in (raw.get('cases') or []) if c.get('owner') not in suite_owners]
        cases.extend(new_cases)
        write_no_bom(path, json.dumps({'cases': cases}, ensure_ascii=False, indent=2) + '\n')
        print('[CASES] Updated %s (total=%d)' % (path, len(cases)))


# =============================================================================
# 3. Build rich intentionality object specs for each of the 8 Core + 8 Debug KBs
# =============================================================================
KB_ONTOLOGY_DETAILS = {
    'KBEntry_KRS': {
        'role_doc': '条目维护知识库：维护外部持久化条目字典配置（kb_catalog.json）、运行期挂载状态表、细粒度防重锁与逆依赖活跃引用计数，向上提供单库四步原子挂载与三步逆序卸载原语及候选启动/关闭解决方案。',
        'concepts': [
            ('catalog-mirror', '运行期条目字典镜像', '持有 kb_catalog.json 全量条目索引、本地化状态、挂载语境 ContextSI 与逆向活跃引用计数。'),
            ('profile-pure-data', '纯意向性数据装载形态（PureData）', '仅包含 merged.txt 或散文件意向性对象，执行分配语境 + 注入意向性网络两步启动。'),
            ('profile-plugin-dll', '插件动态库装载形态（PluginDll）', '包含意向性对象与插件 DLL，执行分配语境 + 注入网络 + 装载 DLL 并桥接共享 UMS 三步启动。'),
            ('profile-solution-lib', '解决方案归档装载形态（SolutionLib）', '包含意向性对象、0x27 归档解决方案及可选 branch_filters.txt，执行分配语境 + 注入网络 + 注册自举 BSDM 三步启动。'),
            ('profile-full-featured', '全功能复合装载形态（FullFeatured）', '同时具备意向性网络、插件 DLL 与自举解决方案，完整执行四步原子装载与三步逆序卸载。'),
            ('core-decouple-invariant', '内核零改写解耦不变量', '动态知识库的登记、加载、卸载与更新仅同步 kb_catalog.json 与内存字典，绝不改写 KRS_Base/65558.txt 意向性网络。'),
        ],
    },
    'KBLoadFlow_KRS': {
        'role_doc': '加载流程知识库：维护加卸载请求消费服务循环、人/AI 大模型目标指明前置接口（KBTargetSpecify）以及针对单库实际加载问题（KBLoadExecute）的专属分支筛选解决方案。',
        'concepts': [
            ('service-loop', '知识库加卸载请求捕获循环', '按需或常驻消费外部投递的加载/卸载服务请求，避免并发重复开销。'),
            ('specify-direct', '精确标识直通指明模式（DirectId）', '默认流程直接接收精确知识库标识 kbId 并透传进入依赖分析与加载流水线。'),
            ('specify-ai-eval', '人/大模型特征筛选指明模式（AILlmSelect）', '结合母问题特征与 kb_catalog.json 中的 evalProfile 范畴评估摘要完成候选库筛选指明。'),
            ('filter-load-execute', '单库实际加载专属筛选器（KBLoadExecuteFilter）', '查询目标库是否在字典中、是否已本地化及载体形态，通过 FilterApplyAllowLoad 打开唯一匹配分支。'),
        ],
    },
    'KBDepend_KRS': {
        'role_doc': '知识库依赖分析知识库：读取条目字典前置冗余依赖表构建有向无环图拓扑加载计划，完成从“加载 A”到拓扑序“只加载 X”的循环遍历投递与已挂载幂等守卫。',
        'concepts': [
            ('redundant-dep-table', '条目字典前置冗余依赖表', '在 kb_catalog.json 中冗余记录各库意向性与脚本依赖列表，无需先下载或挂载目标库即可前置算出完整拓扑序。'),
            ('topo-traversal-plan', '依赖拓扑计划表单', '按被依赖者先行、根请求库收尾排列的单次分析会话表单，遍历结束后显式析构释放。'),
            ('load-only-guard', '单库“只加载”幂等守卫（KBLoadOnly）', '检测目标库是否已处于 Mounted 状态：已挂载则空操作直达收尾，未挂载则加防重锁并抛出实际加载任务 KBLoadExecute。'),
        ],
    },
    'KBComm_KRS': {
        'role_doc': '通信知识库：封装统一协议封包/解析、SHA-256 完整性纠错与连通性探活（ping），下设 Git 通信族（单仓稀疏子目录拉取名单与单库）与知识库服务器通信族。',
        'concepts': [
            ('comm-root-protocol', '顶层统一通信协议概念', '规范通信帧头、载荷摘要核验与归一化状态码，隔离传输介质差异。'),
            ('git-comm-family', 'Git 稀疏检出通信族', '基于单一注册表仓库根目录 kb_catalog.remote.json 与 packages/<KBId>/ 稀疏子目录执行低开销拉取。'),
            ('server-comm-family', '知识库服务器通信族', '面向知识库服务器长连、SSH 与智能体共享交换目录提供名单与单库归档包拉取能力。'),
            ('five-step-pull-contract', '五步标准拉取契约', '所有通信拉取方案统一遵循：拉取启发任务 -> ping 探活 -> 传输至暂存区 -> SHA-256 完整性检查 -> 完成。'),
        ],
    },
    'KBSync_KRS': {
        'role_doc': '本地化与同步知识库：协调 Git 体系与知识库服务器体系的路由差异，通过首选筛选 1 与失败重试优先级反转筛选 2 实现双源容错拉取及暂存区原子替换落盘。',
        'concepts': [
            ('route-git-primary', '一期 Git 优先服务器备用策略', '支持先以 Git 稀疏仓库作为首选源完成端到端闭环验证，服务器源作为反转备选。'),
            ('route-server-primary', '远期服务器优先 Git 备用策略', '生产态以知识库服务器长连为主通道、Git 注册表仓库为高可用灾备通道。'),
            ('filter1-primary-probe', '首选路由筛选器（筛选 1）', '检测首选通道连通性、远端知识库存在性与配置优先级，选定首选拉取方案。'),
            ('filter2-priority-invert', '失败重试优先级反转筛选器（筛选 2）', '当首选拉取失败进入重试子问题时自动反转主备优先级切换至另一通道；若双通道均不可达则显式抛出错误码 500。'),
            ('atomic-staging-replace', '暂存区原子落盘替换', '校验 KB_Staging/<KBId> 完整性通过后备份旧目录并原子替换至 KRS/<KBId>，失败自动回滚。'),
        ],
    },
    'KBUnloadFlow_KRS': {
        'role_doc': '卸载流程知识库（独立拆库）：专职维护知识库卸载请求门控、内核种子保护、逆依赖活跃引用计数检查（默认拒绝阻塞与可选级联逆拓扑卸载）及 KBUnloadExecute 专属分支筛选方案。',
        'concepts': [
            ('seed-unload-guard', '内核种子库防卸载保护', '对 KRS_Base 及 18 个静态种子库执行硬保护，拒绝运行期误卸载（状态码 403）。'),
            ('reverse-ref-reject', '逆依赖活跃引用默认阻塞策略', '当目标库正被其他已挂载上游库依赖（ActiveRefCount > 0）且策略为默认模式时拒绝卸载并返回 409。'),
            ('reverse-ref-cascade', '逆依赖级联逆拓扑卸载策略', '当显式指定级联策略（PolicyCode=1）时递归先行卸载全部活跃上游依赖库，归零后再卸载目标库本体。'),
        ],
    },
    'KBVersion_KRS': {
        'role_doc': '版本控制知识库：采用轻量级线性版本戳（rev + semver + manifestSha256）比对本地条目与远端总名单版本一致性，编排未挂载冷更新或已挂载“卸载 -> 拉取 -> 重挂载”热更新。',
        'concepts': [
            ('linear-version-stamp', '轻量级线性版本戳三元组', '以单调递增修订号 rev、语义化版本号 semver 与确定性目录摘要 manifestSha256 完成 O(1) 版本一致性判定。'),
            ('cold-update-flow', '未挂载库冷更新流水线', '目标库未挂载且远端版本较新时，直接投递 KBSyncPullKB 拉取替换并同步本地条目字典版本戳。'),
            ('hot-update-flow', '已挂载库热更新流水线', '目标库已挂载且远端版本较新时，串联 KBUnloadRequest 安全卸载 -> KBSyncPullKB 拉取新版 -> 刷新版本戳 -> KBLoadRequest 重挂载。'),
        ],
    },
    'KBPublish_KRS': {
        'role_doc': '发布知识库：核验新研发或修改后知识库的合并存储与范畴声明完整性，为新库分配全局唯一锚定信息（anchorUid >= 68000 与无冲突段基址），为既有库推进线性版本号并导出至注册表仓库。',
        'concepts': [
            ('anchor-allocation-rule', '全局唯一锚定信息分配规则', '新发布业务库在 >= 68000 独立区间分配永久不变的 anchorUid 并校验私域 ISIOffset 零冲突，彻底隔离内核分配器。'),
            ('manifest-fingerprint-bump', '内容指纹驱动修订号推进', '当待重发知识库的目录 manifestSha256 发生变化时自动推进线性修订号 rev+1，内容未变则幂等保持原版本。'),
            ('sparse-package-export', '单仓稀疏包与远端名单导出', '将核验通过的知识库导出至注册表仓库 packages/<KBId>/ 子目录并原子更新 kb_catalog.remote.json。'),
        ],
    },
}


def build_core_kb_spec(cdef, dep_entries, anchor_by_dir, formal_stems):
    import kb_category_fill as kcf
    kb_dir = cdef['dir']
    pfx = cdef['pfx']
    det = KB_ONTOLOGY_DETAILS[kb_dir]
    exported_maps = kcf.EXPORTED_MAPS_BY_DIR.get(kb_dir, [])

    spec = {
        'lib': {
            'name': cdef['name'],
            'folder': '..\\..\\KRS\\' + kb_dir,
            'offset': cdef['offset'],
            'depends': dep_entries,
        },
        'objects': [],
        'puts': [],
    }

    def std(n, zh, doc, t):
        return [
            {'obj': n, 'q': Q_OF_TYPE, 'dataSI': t},
            {'obj': n, 'q': Q_DISPLAY_ZH, 'data': zh},
            {'obj': n, 'q': Q_DOC, 'data': doc},
            {'obj': n, 'q': Q_STABLE_ID, 'data': n},
        ]

    root_type = '%s:type:lifecycle-type' % pfx
    for tid, zh, doc in [
        ('lifecycle-type', cdef['name'] + '元类型', det['role_doc']),
        ('concept-spec-type', '核心概念与不变量类型', '定义本知识库范畴内的核心理论概念、状态机与边界不变量。'),
        ('primitive-spec-type', '导出C++原语规格类型', '登记本知识库最小完备公开映射（Map）的符号名与契约说明。'),
        ('workflow-spec-type', '归档解决方案规格类型', '登记本知识库归档的 .lan/.pi 问答流图解决方案与专属筛选方案。'),
        ('anchor-ref-type', '上游依赖协同锚点类型', '显式指向本库所依赖上游知识库权威对象的跨库意向性引用锚点。'),
    ]:
        n = '%s:type:%s' % (pfx, tid)
        spec['objects'].append({'id': tid, 'name': n})
        spec['puts'] += std(n, zh, doc, root_type)

    for qid, zh, doc in [
        ('map-symbol', '原语映射符号', '注册于引擎映射表的公开 C++ Map 符号名。'),
        ('sol-stem', '解决方案脚本名', '本库归档或提供给分支筛选器的 .lan/.pi 解决方案名称。'),
        ('concept-code', '概念标识码', '本库范畴内的稳定概念短码。'),
        ('upstream-dir', '上游知识库目录', '被依赖上游知识库的标准目录标识。'),
        ('upstream-anchor', '上游跨库对象锚点', '指向上游知识库独占意向性对象的超索引引用。'),
    ]:
        n = '%s:q:%s' % (pfx, qid)
        spec['objects'].append({'id': qid, 'name': n})
        spec['puts'] += std(n, zh, doc, root_type)

    for cid, zh, doc in det['concepts']:
        n = '%s:c:%s' % (pfx, cid)
        spec['objects'].append({'id': cid, 'name': n})
        spec['puts'] += std(n, zh, doc, '%s:type:concept-spec-type' % pfx)
        spec['puts'].append({'obj': n, 'q': '%s:q:concept-code' % pfx, 'data': cid})

    for msym in exported_maps:
        oid = 'prim-' + msym.lower()
        n = '%s:c:%s' % (pfx, oid)
        spec['objects'].append({'id': oid, 'name': n})
        spec['puts'] += std(n, '原语规格·' + msym,
                            '%s 导出的最小完备 C++ 原子映射 %s。' % (cdef['name'], msym),
                            '%s:type:primitive-spec-type' % pfx)
        spec['puts'].append({'obj': n, 'q': '%s:q:map-symbol' % pfx, 'data': msym})

    for st in formal_stems:
        oid = 'sol-' + st.lower()
        n = '%s:c:%s' % (pfx, oid)
        spec['objects'].append({'id': oid, 'name': n})
        spec['puts'] += std(n, '方案规格·' + st,
                            '%s 归档的问答流图解决方案 %s。' % (cdef['name'], st),
                            '%s:type:workflow-spec-type' % pfx)
        spec['puts'].append({'obj': n, 'q': '%s:q:sol-stem' % pfx, 'data': st})

    # Upstream cross-KB intentionality anchors so ConnInfo / kb_depend_verify sees real object edges
    dep_dirs = ['Bootstrap_KRS', 'Constant_KRS', 'Service_KRS', 'CategoryService_KRS']
    if CONTEXT_ENTRY in dep_entries:
        dep_dirs.append('Context_KRS')
    if FILTER_ENTRY in dep_entries:
        dep_dirs.append('Filter_KRS')
    dep_dirs.extend(cdef['suite_deps'])

    seen_d = set()
    for ddir in dep_dirs:
        if ddir in seen_d:
            continue
        seen_d.add(ddir)
        asi = anchor_by_dir.get(ddir, 0)
        oid = 'anchor-' + ddir.lower().replace('_krs', '')
        n = '%s:c:%s' % (pfx, oid)
        spec['objects'].append({'id': oid, 'name': n})
        spec['puts'] += std(n, '上游协同锚点·' + ddir,
                            '显式绑定上游依赖知识库 %s 的权威意向性对象锚点。' % ddir,
                            '%s:type:anchor-ref-type' % pfx)
        spec['puts'].append({'obj': n, 'q': '%s:q:upstream-dir' % pfx, 'data': ddir})
        if asi:
            spec['puts'].append({'obj': n, 'q': '%s:q:upstream-anchor' % pfx, 'dataSI': int(asi)})

    return spec


def build_debug_kb_spec(cdef, target_entry, target_anchor_si, p08_sim_si, dbg_stems, case_obj):
    pfx = cdef['dbg_pfx']
    spec = {
        'lib': {
            'name': cdef['dbg_name'],
            'folder': '..\\..\\KRS\\' + cdef['dbg_dir'],
            'offset': cdef['dbg_offset'],
            'depends': [target_entry, SANDBOX_DEBUG_ENTRY],
        },
        'objects': [],
        'puts': [],
    }

    def std(n, zh, doc, t):
        return [
            {'obj': n, 'q': Q_OF_TYPE, 'dataSI': t},
            {'obj': n, 'q': Q_DISPLAY_ZH, 'data': zh},
            {'obj': n, 'q': Q_DOC, 'data': doc},
            {'obj': n, 'q': Q_STABLE_ID, 'data': n},
        ]

    root_t = '%s:type:debug-type' % pfx
    for tid, zh, doc in [
        ('debug-type', '专属调试元类型', cdef['dbg_name'] + '顶层调试对象类型。'),
        ('sim-prim-type', '模拟原语类型', '提供给沙盒调试引擎执行子图替换闭环的确定性模拟原语。'),
        ('target-bind-type', '被测本体绑定类型', '指向被测本体知识库权威对象的跨库意向性锚点。'),
        ('replace-sol-type', '子图替换方案类型', '替换父解决方案后置流图中 Untractable 启发性子任务的模拟方案。'),
        ('decomp-case-type', '拆分检验案例类型', '检验父解决方案拆分为子任务后完整收敛的声明式回归案例。'),
    ]:
        n = '%s:type:%s' % (pfx, tid)
        spec['objects'].append({'id': tid, 'name': n})
        spec['puts'] += std(n, zh, doc, root_t)

    for qid, zh, doc in [
        ('sim-symbol', '模拟映射符号', 'C++ 导出的模拟原语 Map 符号名。'),
        ('sandbox-sim-ref', '沙盒调试原语引用', '指向 SandboxDebug_KRS 对应模拟原语登记对象的超索引引用。'),
        ('target-anchor-ref', '被测库对象锚点引用', '指向被测本体知识库独占对象的超索引引用。'),
        ('replace-stem', '替换方案脚本名', '本调试库归档的 *_DbgReplace 替换脚本名称。'),
        ('case-parent', '被测父方案', '案例检验其子任务拆分正确性的父方案名。'),
    ]:
        n = '%s:q:%s' % (pfx, qid)
        spec['objects'].append({'id': qid, 'name': n})
        spec['puts'] += std(n, zh, doc, root_t)

    n_sim = '%s:c:sim-primitive' % pfx
    spec['objects'].append({'id': 'sim-primitive', 'name': n_sim})
    spec['puts'] += std(n_sim, '调试模拟原语·' + cdef['sim_map'],
                        '为 %s 的启发性子任务提供类型保持模拟输出与轨迹记录。' % cdef['dir'],
                        '%s:type:sim-prim-type' % pfx)
    spec['puts'].append({'obj': n_sim, 'q': '%s:q:sim-symbol' % pfx, 'data': cdef['sim_map']})
    if p08_sim_si:
        spec['puts'].append({'obj': n_sim, 'q': '%s:q:sandbox-sim-ref' % pfx, 'dataSI': int(p08_sim_si)})

    n_tgt = '%s:c:target-kb-0' % pfx
    spec['objects'].append({'id': 'target-kb-0', 'name': n_tgt})
    spec['puts'] += std(n_tgt, '被测本体锚点·' + cdef['dir'],
                        '显式绑定被测本体知识库 %s 的权威意向性对象锚点。' % cdef['dir'],
                        '%s:type:target-bind-type' % pfx)
    if target_anchor_si:
        spec['puts'].append({'obj': n_tgt, 'q': '%s:q:target-anchor-ref' % pfx, 'dataSI': int(target_anchor_si)})

    for st in dbg_stems:
        oid = 'rep-' + st.lower()
        n_rep = '%s:c:%s' % (pfx, oid)
        spec['objects'].append({'id': oid, 'name': n_rep})
        spec['puts'] += std(n_rep, '替换方案·' + st,
                            '经 SolutionReplace 替换被测父方案抛出的启发性子任务并调用 %s。' % cdef['sim_map'],
                            '%s:type:replace-sol-type' % pfx)
        spec['puts'].append({'obj': n_rep, 'q': '%s:q:replace-stem' % pfx, 'data': st})

    cid = 'case-' + case_obj['id']
    n_cs = '%s:c:%s' % (pfx, cid)
    spec['objects'].append({'id': cid, 'name': n_cs})
    spec['puts'] += std(n_cs, '拆分检验·' + case_obj['id'], case_obj['note'], '%s:type:decomp-case-type' % pfx)
    spec['puts'].append({'obj': n_cs, 'q': '%s:q:case-parent' % pfx, 'data': case_obj['stem']})
    return spec


# =============================================================================
# 4. Live KB Creation, Solution Archiving & Merging (against running daemon)
# =============================================================================
def adopt_and_merge_kb(kb_dir, entry, context):
    import epi
    d = os.path.join(KRS_DIR, kb_dir)
    with contextlib.redirect_stdout(io.StringIO()):
        _, cur_ob, _ = epi.call('kbase.objects', {'context': context}, verbose=False)
    in_mem = {int(x['si']) for x in (cur_ob or []) if isinstance(x, dict) and x.get('si')}
    loose_sis = []
    if os.path.isdir(d):
        loose_sis = sorted(
            int(fn[:-4]) for fn in os.listdir(d)
            if fn.endswith('.txt') and fn[:-4].isdigit() and int(fn[:-4]) >= 0x10000
        )
    for si in loose_sis:
        if si not in in_mem:
            with contextlib.redirect_stdout(io.StringIO()):
                ok_ad, _, _ = epi.call('kb.obj.adopt', {'entry': entry, 'si': si}, verbose=False)
            if ok_ad:
                in_mem.add(si)
    max_si = max(in_mem) if in_mem else (max(loose_sis) if loose_sis else 0)
    if max_si:
        with contextlib.redirect_stdout(io.StringIO()):
            epi.call('kb.obj.resync', {'entry': entry, 'endSI': max_si}, verbose=False)
    with contextlib.redirect_stdout(io.StringIO()):
        ok_m, pay_m, err_m = epi.call('kbase.merge', {'entry': entry}, verbose=False)
    assert ok_m, 'kbase.merge %s (entry=%d) failed: %s (%s)' % (kb_dir, entry, err_m, pay_m)
    return max_si


def archive_solutions_into_kb(kb_dir, kb_offset, entry, context, sol_pairs, force=False):
    import epi
    import kb_depend_audit as kda
    existing = set() if force else set(
        st for st, via in kda.disk_solution_hits(kb_dir, {s.lower() for s, _, _ in sol_pairs}).items()
        if via == 'archive'
    )
    archived_new = 0
    for stem, lan_abs, pi_abs in sol_pairs:
        if stem.lower() in existing:
            continue
        assert os.path.isfile(lan_abs) and os.path.isfile(pi_abs), 'Missing solution file for %s' % stem
        with contextlib.redirect_stdout(io.StringIO()):
            ok_a, pay_a, err_a = epi.call('ws.sol.archive', {
                'context': context,
                'entry': entry,
                'kbFolder': '..\\..\\KRS\\' + kb_dir,
                'kbOffset': kb_offset,
                'name': stem,
                'lan': lan_abs,
                'pi': pi_abs,
            }, verbose=False)
        assert ok_a, 'ws.sol.archive %s -> %s failed: %s (%s)' % (stem, kb_dir, err_a, pay_a)
        existing.add(stem.lower())
        archived_new += 1
        print('[ARCHIVE] %-36s -> %s' % (stem, kb_dir))
    return archived_new


def run_epi_lib_preserving_aux_files(kb_dir, kb_name, spec_path):
    """epi_lib.run calls workshop.kb.create which refuses if KRS/<kb_dir> already exists
    when the KB is not yet registered. Preserve solutions/ and branch_filters.txt across creation."""
    import epi_lib
    disk_dir = os.path.join(KRS_DIR, kb_dir)
    stage_dir = os.path.join(HERE, '_debug_kb_specs', '_stage_aux_' + kb_dir)
    if os.path.isdir(stage_dir):
        shutil.rmtree(stage_dir)
    staged = False
    if epi_lib.find_entry(kb_name) is None and os.path.isdir(disk_dir) and not os.path.isfile(os.path.join(disk_dir, 'merged.txt')):
        os.makedirs(stage_dir, exist_ok=True)
        for item in os.listdir(disk_dir):
            shutil.move(os.path.join(disk_dir, item), os.path.join(stage_dir, item))
        os.rmdir(disk_dir)
        staged = True
    try:
        epi_lib.run(spec_path)
    finally:
        if staged and os.path.isdir(stage_dir):
            os.makedirs(disk_dir, exist_ok=True)
            for item in os.listdir(stage_dir):
                dst = os.path.join(disk_dir, item)
                if os.path.isdir(dst):
                    shutil.rmtree(dst)
                elif os.path.isfile(dst):
                    os.remove(dst)
                shutil.move(os.path.join(stage_dir, item), dst)
            shutil.rmtree(stage_dir)


def build_all_kbs_live():
    import epi
    import epi_lib
    import kb_depend_audit as kda

    formal_by_kb = generate_all_formal_solutions()
    dbg_by_kb = generate_all_debug_solutions()
    force_arch = '--rearchive' in sys.argv

    # 1. Update SandboxDebug_KRS so all 8 new sim-* objects exist
    subprocess.check_call([sys.executable, '-X', 'utf8', os.path.join(HERE, 'sandbox_debug_kb_gen.py'), '--write'])
    p08_row = epi_lib.find_entry('沙盒调试知识库')
    assert p08_row, 'SandboxDebug_KRS not mounted'
    adopt_and_merge_kb('SandboxDebug_KRS', p08_row['id'], p08_row['context'])
    p08_sids = epi_lib.list_objects(p08_row['context'], by_sid=True)

    # 2. Discover unique upstream anchor SIs for base dependencies
    dir_by_ent = kda.parse_65558_dirs()
    with contextlib.redirect_stdout(io.StringIO()):
        _, all_rows, _ = epi.call('kbase.list', {}, verbose=False)
    si_owners = collections.defaultdict(list)
    objs_by_ent = {}
    ctx_by_ent = {}
    ent_by_dir = {}
    for r in (all_rows or []):
        if not isinstance(r, dict) or not r.get('context'):
            continue
        ent, ctx = int(r['id']), int(r['context'])
        ctx_by_ent[ent] = ctx
        dnm = dir_by_ent.get(ent, '')
        if dnm:
            ent_by_dir[dnm] = ent
        with contextlib.redirect_stdout(io.StringIO()):
            _, ob, _ = epi.call('kbase.objects', {'context': ctx}, verbose=False)
        ob = [x for x in (ob or []) if isinstance(x, dict) and x.get('si')]
        objs_by_ent[ent] = ob
        for x in ob:
            si_owners[int(x['si'])].append((ctx, x.get('size') or 0))

    def pick_unique_anchor(ent):
        ctx = ctx_by_ent.get(ent, 0)
        for ob in reversed(objs_by_ent.get(ent, [])):
            si = int(ob['si'])
            if (ob.get('size') or 0) <= 0:
                continue
            cand = si_owners.get(si) or []
            withc = [c for c, sz in cand if sz > 0]
            eff = list(set(withc if withc else [c for c, _ in cand]))
            if len(eff) == 1 and eff[0] == ctx:
                return si
        return 0

    anchor_by_dir = {}
    for dnm in ('Bootstrap_KRS', 'Constant_KRS', 'Service_KRS', 'Context_KRS', 'Filter_KRS', 'CategoryService_KRS'):
        if dnm in ent_by_dir:
            anchor_by_dir[dnm] = pick_unique_anchor(ent_by_dir[dnm])
    print('[BASE-ANCHORS]', anchor_by_dir)

    spec_dir = os.path.join(HERE, '_debug_kb_specs')
    os.makedirs(spec_dir, exist_ok=True)

    # 3. Build & archive all 8 Core Lifecycle KBs in topological order (marking each as seed!)
    suite_entries = {}
    for cdef in SUITE_CORE_DEFS:
        kb_dir = cdef['dir']
        dep_entries = list(cdef['base_deps']) + [suite_entries[sd] for sd in cdef['suite_deps']]
        stems = formal_by_kb[kb_dir]
        spec = build_core_kb_spec(cdef, dep_entries, anchor_by_dir, stems)
        spec_path = os.path.join(spec_dir, kb_dir + '.spec.json')
        write_no_bom(spec_path, json.dumps(spec, ensure_ascii=False, indent=1) + '\n')

        run_epi_lib_preserving_aux_files(kb_dir, cdef['name'], spec_path)
        row = epi_lib.find_entry(cdef['name'])
        assert row, '%s missing after epi_lib.run' % kb_dir
        ent_id, ctx_id = int(row['id']), int(row['context'])
        suite_entries[kb_dir] = ent_id

        # Mark as kernel seed before persisting depends so 65558.txt retains this core lifecycle seed KB
        with contextlib.redirect_stdout(io.StringIO()):
            epi.call('kb.seed.mark', {'entry': ent_id, 'isSeed': True}, verbose=False)
            ok_dep, _, err_dep = epi.call('assist.kb.depend', {'entry': ent_id, 'depends': dep_entries}, verbose=False)
        assert ok_dep, 'assist.kb.depend %s failed: %s' % (kb_dir, err_dep)

        # Archive up to first 8 core solutions into archive slots (+40..+47); additional branch helpers also live in solutions/
        arch_stems = stems[:8]
        sol_pairs = [
            (st, os.path.abspath(os.path.join(KRS_DIR, kb_dir, 'solutions', st + '.lan')),
             os.path.abspath(os.path.join(KRS_DIR, kb_dir, 'solutions', st + '.pi')))
            for st in arch_stems
        ]
        archive_solutions_into_kb(kb_dir, cdef['offset'], ent_id, ctx_id, sol_pairs, force=force_arch)
        adopt_and_merge_kb(kb_dir, ent_id, ctx_id)
        sids = epi_lib.list_objects(ctx_id, by_sid=True)
        anchor_by_dir[kb_dir] = max(sids.values()) if sids else (cdef['offset'] + 10)
        print('[CORE-KB] %-20s entry=%d ctx=%d archived=%d/%d'
              % (kb_dir, ent_id, ctx_id, len(arch_stems), len(stems)))

    # 4. Build & archive all 8 Companion *_Debug_KRS KBs (NOT marked as seed -> will migrate to kb_catalog.json!)
    case_by_dbg = {d['dbg_dir']: d['case'] for d in SUITE_DBG_SPECS}
    for cdef in SUITE_CORE_DEFS:
        dbg_dir = cdef['dbg_dir']
        target_ent = suite_entries[cdef['dir']]
        target_anc = anchor_by_dir[cdef['dir']]
        p08_sim_si = p08_sids.get(cdef['sim_sid'], 0)
        dbg_stems = dbg_by_kb[dbg_dir]
        dspec = build_debug_kb_spec(cdef, target_ent, target_anc, p08_sim_si, dbg_stems, case_by_dbg[dbg_dir])
        dspec_path = os.path.join(spec_dir, dbg_dir + '.spec.json')
        write_no_bom(dspec_path, json.dumps(dspec, ensure_ascii=False, indent=1) + '\n')

        run_epi_lib_preserving_aux_files(dbg_dir, cdef['dbg_name'], dspec_path)
        drow = epi_lib.find_entry(cdef['dbg_name'])
        assert drow, '%s missing after epi_lib.run' % dbg_dir
        dent_id, dctx_id = int(drow['id']), int(drow['context'])

        with contextlib.redirect_stdout(io.StringIO()):
            ok_d2, _, err_d2 = epi.call('assist.kb.depend', {
                'entry': dent_id,
                'depends': [target_ent, SANDBOX_DEBUG_ENTRY],
            }, verbose=False)
        assert ok_d2, 'assist.kb.depend %s failed: %s' % (dbg_dir, err_d2)

        d_pairs = [
            (st, os.path.abspath(os.path.join(KRS_DIR, dbg_dir, 'solutions', st + '.lan')),
             os.path.abspath(os.path.join(KRS_DIR, dbg_dir, 'solutions', st + '.pi')))
            for st in dbg_stems
        ]
        archive_solutions_into_kb(dbg_dir, cdef['dbg_offset'], dent_id, dctx_id, d_pairs, force=force_arch)
        adopt_and_merge_kb(dbg_dir, dent_id, dctx_id)
        print('[DEBUG-KB] %-24s entry=%d ctx=%d' % (dbg_dir, dent_id, dctx_id))

    # 5. Populate ConnInfo (66170/66171) & CategoryInfo across all KBs, update dbg_cases.all.json, and generate manuals
    update_dbg_cases_json()
    subprocess.check_call([sys.executable, '-X', 'utf8', os.path.join(HERE, 'kb_conninfo_fill.py'), '--apply'])
    subprocess.check_call([sys.executable, '-X', 'utf8', os.path.join(HERE, 'kb_category_fill.py'), '--apply'])
    manual_targets = ['SandboxDebug_KRS'] + [c['dir'] for c in SUITE_CORE_DEFS] + [c['dbg_dir'] for c in SUITE_CORE_DEFS]
    for dname in manual_targets:
        subprocess.check_call([sys.executable, '-X', 'utf8', os.path.join(HERE, 'krs_manual_gen.py'), '--lib', dname])
    print('[LIVE-BUILD-DONE] All 8 Core Lifecycle KBs + 8 Debug KBs built, categorized, and documented!')


# =============================================================================
# 5. Offline Catalog Migration & KRS_Base/65558.txt Seed Slimming (daemon stopped!)
# =============================================================================
def parse_full_65558_records(dict_obj_path):
    import kb_depend_audit as kda
    raw = open(dict_obj_path, 'rb').read()
    el = kda.split_elems(raw)
    pairs = []
    canned_stream = None
    for k in range(0, len(el) - 1, 2):
        q_b, m_b = el[1 + k], el[2 + k]
        pairs.append((q_b, m_b))
        if kda.dec_si(q_b) == 65538:
            canned_stream = m_b
    assert canned_stream and len(canned_stream) >= 16, 'Invalid 65558.txt CannedData'
    raw_cnt, page, exp, ret = struct.unpack_from('<IIII', canned_stream, 0)
    cnt = raw_cnt & 0x7FFFFFFF
    off = 16
    items = []
    for _ in range(cnt):
        sl = struct.unpack_from('<I', canned_stream, off)[0]
        off += 4
        si_bytes = canned_stream[off:off + sl]
        ent_u = kda.dec_si(si_bytes)
        off += sl
        kl = struct.unpack_from('<I', canned_stream, off)[0]
        off += 4
        krir = canned_stream[off:off + kl]
        off += kl

        fields = {}
        if len(krir) >= 8 and krir[:4] == b'KRIR':
            fcnt = struct.unpack_from('<H', krir, 6)[0]
            ko = 8
            for _f in range(fcnt):
                if ko + 5 > len(krir):
                    break
                tag = krir[ko]
                flen = struct.unpack_from('<I', krir, ko + 1)[0]
                ko += 5
                fields[tag] = krir[ko:ko + flen]
                ko += flen

        name = kda.dec_text(fields.get(1, b''))
        folder = kda.dec_text(fields.get(2, b''))
        relative = kda.dec_text(fields.get(3, b''))
        dict_si = kda.dec_si(fields[4]) if 4 in fields and fields[4] else 0
        dll_path = kda.dec_text(fields.get(5, b''))

        deps = []
        dep_blob = fields.get(6, b'')
        if len(dep_blob) >= 4:
            dn = struct.unpack_from('<I', dep_blob, 0)[0]
            doff = 4
            for _d in range(dn):
                if doff + 4 > len(dep_blob):
                    break
                dl = struct.unpack_from('<I', dep_blob, doff)[0]
                doff += 4
                if doff + dl <= len(dep_blob):
                    du = kda.dec_si(dep_blob[doff:doff + dl])
                    if du:
                        deps.append(int(du))
                doff += dl

        items.append({
            'entry_u': int(ent_u),
            'si_bytes': si_bytes,
            'krir': krir,
            'name': name,
            'folder': folder,
            'relative': relative,
            'dict_si': int(dict_si),
            'dll_path': dll_path,
            'depends': deps,
        })
    return pairs, (page, exp, ret), items


def detect_kb_offset_and_features(kb_dir, rec_dict_si):
    import krs_merged_edit as kme
    dpath = os.path.join(KRS_DIR, kb_dir)
    offset = (rec_dict_si & 0xFFFF0000) if rec_dict_si >= 0x10000 else 0
    storage_kind = 'scatter'
    has_solutions = False
    mp = os.path.join(dpath, 'merged.txt')
    if os.path.isfile(mp):
        storage_kind = 'merged'
        recs = kme.parse_records(open(mp, 'rb').read())
        if recs:
            sis = [kme.si_to_uint(s) for s, _ in recs]
            if offset == 0:
                offset = min(sis) & 0xFFFF0000
            if any((offset + 40) <= u <= (offset + 47) for u in sis):
                has_solutions = True
    if os.path.isdir(dpath):
        for fn in os.listdir(dpath):
            if fn.endswith('.txt') and fn[:-4].isdigit():
                v = int(fn[:-4])
                if offset == 0 and v >= 0x10000:
                    offset = v & 0xFFFF0000
                if offset and (offset + 40) <= v <= (offset + 47):
                    has_solutions = True
    if os.path.isdir(os.path.join(dpath, 'solutions')):
        has_solutions = True
    has_bf = os.path.isfile(os.path.join(dpath, 'branch_filters.txt'))
    if has_bf:
        has_solutions = True
    return offset, storage_kind, has_solutions, has_bf


def migrate_catalog_and_slim_65558():
    import kb_category_fill as kcf
    dict_path = os.path.join(KRS_DIR, 'KRS_Base', '65558.txt')
    orig_pairs, (page, exp, ret), items = parse_full_65558_records(dict_path)

    # Also merge any existing non-65558 entries if kb_catalog.json was already partially migrated
    existing_cat_path = os.path.join(REG_DIR, 'kb_catalog.json')
    existing_by_id = {}
    if os.path.isfile(existing_cat_path):
        try:
            for e in (json.load(open(existing_cat_path, encoding='utf-8')).get('entries') or []):
                if isinstance(e, dict) and e.get('kbId'):
                    existing_by_id[e['kbId']] = e
        except Exception:
            pass

    uid_to_kbid = {2: 'KRS_Base'}
    for it in items:
        dname = it['folder'].replace('\\', '/').rstrip('/').split('/')[-1]
        if dname:
            uid_to_kbid[it['entry_u']] = dname
    for kbid, e in existing_by_id.items():
        uid = int((e.get('anchoring') or {}).get('anchorUid') or 0)
        if uid:
            uid_to_kbid.setdefault(uid, kbid)

    catalog_entries = []
    seen_kbids = set()

    for it in items:
        kb_id = it['folder'].replace('\\', '/').rstrip('/').split('/')[-1]
        if not kb_id:
            continue
        seen_kbids.add(kb_id)
        dpath = os.path.join(KRS_DIR, kb_id)
        offset, skind, has_sol, has_bf = detect_kb_offset_and_features(kb_id, it['dict_si'])
        dict_si = it['dict_si'] if it['dict_si'] else (offset + 3 if offset else 0)
        rel_entry = 'merged.txt' if skind == 'merged' else (it['relative'] or ('%d.txt' % dict_si))
        has_dll = bool(it['dll_path'])
        if has_dll and has_sol:
            lprof = 'FullFeatured'
        elif has_sol:
            lprof = 'SolutionLib'
        elif has_dll:
            lprof = 'PluginDll'
        else:
            lprof = 'PureData'

        is_seed = kb_id in SEED_KB_DIRS
        sha = compute_dir_manifest_sha256(dpath)

        # Extract evalProfile from kb_category_fill profiles
        dom_code = 'dom.debug' if kb_id.endswith('_Debug_KRS') else 'dom.domain'
        summary = it['name'] or kb_id
        if kb_id in kcf.SPECIFIC_PROFILES:
            dom_code, _, summary, _ = kcf.SPECIFIC_PROFILES[kb_id]
        elif kb_id in kcf.EPI_PROFILES:
            dom_code = 'dom.epistemology'
            _, summary, _ = kcf.EPI_PROFILES[kb_id]
        elif kb_id in kcf.DOC_PROFILES:
            dom_code = 'dom.paradigm_doc'
            _, summary, _ = kcf.DOC_PROFILES[kb_id]

        exp_maps = kcf.EXPORTED_MAPS_BY_DIR.get(kb_id, [])
        kw_tokens = [kb_id, it['name'], dom_code] + list(exp_maps)
        dep_ids = [uid_to_kbid[d] for d in it['depends'] if d in uid_to_kbid]

        catalog_entries.append({
            'kbId': kb_id,
            'name': it['name'] or kb_id,
            'isSeed': is_seed,
            'autoMount': True,
            'anchoring': {
                'anchorUid': it['entry_u'],
                'isiOffset': '0x%06X' % offset,
                'dictSI': dict_si,
            },
            'artifact': {
                'storageKind': skind,
                'localFolder': it['folder'] or ('..\\..\\KRS\\' + kb_id),
                'relativeEntry': rel_entry,
                'hasDll': has_dll,
                'dllPath': it['dll_path'],
                'hasSolutions': has_sol,
                'hasBranchFilters': has_bf,
                'isLocalized': os.path.isdir(dpath),
                'loadProfile': lprof,
            },
            'dependencies': {
                'depends': it['depends'],
                'dependKBIds': dep_ids,
            },
            'versionInfo': {
                'rev': 1,
                'semver': '1.0.0',
                'manifestSha256': sha,
                'originChannel': 'local',
            },
            'evalProfile': {
                'domain': dom_code,
                'summary': summary,
                'keywordsText': ' '.join(x for x in kw_tokens if x),
            },
        })

    # Preserve any previously migrated non-seed entries that were already removed from 65558.txt
    for kbid, prev in existing_by_id.items():
        if kbid not in seen_kbids:
            dpath = os.path.join(KRS_DIR, kbid)
            if os.path.isdir(dpath):
                prev.setdefault('versionInfo', {})['manifestSha256'] = compute_dir_manifest_sha256(dpath)
            catalog_entries.append(prev)

    catalog_entries.sort(key=lambda e: int((e.get('anchoring') or {}).get('anchorUid') or 0))
    os.makedirs(REG_DIR, exist_ok=True)
    write_no_bom(existing_cat_path, json.dumps({
        'schemaVersion': 1,
        'entries': catalog_entries,
    }, ensure_ascii=False, indent=2) + '\n')

    route_path = os.path.join(REG_DIR, 'kb_sync_route.json')
    if not os.path.isfile(route_path):
        write_no_bom(route_path, json.dumps({
            'primaryChannel': 'git',
            'fallbackChannel': 'server',
            'gitEnabled': True,
            'gitRepoUrl': '..\\..\\KRS\\Data\\KB_RemoteGitRepo',
            'gitBranch': 'master',
            'gitRosterPath': 'kb_catalog.remote.json',
            'gitPackagesPrefix': 'packages',
            'serverEnabled': True,
            'serverEndpoint': '..\\..\\KRS\\Data\\KB_RemoteServerShare',
            'serverProtocol': 'exchange',
            'serverRosterPath': 'kb_catalog.remote.json',
            'serverPackagesPrefix': 'packages',
        }, ensure_ascii=False, indent=2) + '\n')

    # Slim KRS_Base/65558.txt down to ONLY the 18 SEED_KB_DIRS!
    bak_dir = os.path.join(HERE, '_backup', 'KRS_Base_pre_lifecycle_decouple')
    if not os.path.isdir(bak_dir):
        os.makedirs(bak_dir, exist_ok=True)
        shutil.copy2(dict_path, os.path.join(bak_dir, '65558.txt'))
        print('[BACKUP] Saved pre-decouple 65558.txt -> %s' % bak_dir)

    seed_items = []
    for it in items:
        kb_id = it['folder'].replace('\\', '/').rstrip('/').split('/')[-1]
        if kb_id in SEED_KB_DIRS:
            seed_items.append(it)

    out_stream = bytearray()
    out_stream += struct.pack('<I', len(seed_items) | 0x80000000)
    out_stream += struct.pack('<III', page, exp, ret)
    for it in seed_items:
        sib = it['si_bytes']
        kr = it['krir']
        out_stream += struct.pack('<I', len(sib)) + sib
        out_stream += struct.pack('<I', len(kr)) + kr

    new_pairs = []
    for q_b, m_b in orig_pairs:
        if q_b == b'\xff\x03':
            new_pairs.append((q_b, bytes(out_stream)))
        else:
            new_pairs.append((q_b, m_b))
    new_pairs.sort(key=lambda p: p[0])

    elems = [struct.pack('<I', len(new_pairs))]
    for q_b, m_b in new_pairs:
        elems.append(q_b)
        elems.append(m_b)
    buf = b''.join(struct.pack('<I', len(e)) + e for e in elems)
    with open(dict_path, 'wb') as f:
        f.write(buf)

    non_seed_cnt = sum(1 for e in catalog_entries if not e.get('isSeed'))
    print('[MIGRATE-DONE] kb_catalog.json total=%d (seeds=%d, dynamic_catalog=%d); 65558.txt slimmed to %d seed entries!'
          % (len(catalog_entries), len(seed_items), non_seed_cnt, len(seed_items)))


def rearchive_suite_solutions_live():
    import epi
    import epi_lib
    import krs_merged_edit as kme

    formal_by_kb = generate_all_formal_solutions()
    dbg_by_kb = generate_all_debug_solutions()
    update_dbg_cases_json()

    all_targets = []
    for cdef in SUITE_CORE_DEFS:
        row = epi_lib.find_entry(cdef['name'])
        assert row, 'Missing core KB %s' % cdef['dir']
        stems = formal_by_kb[cdef['dir']][:8]
        all_targets.append((cdef['dir'], cdef['offset'], int(row['id']), int(row['context']), stems))
    for cdef in SUITE_CORE_DEFS:
        row = epi_lib.find_entry(cdef['dbg_name'])
        assert row, 'Missing debug KB %s' % cdef['dbg_dir']
        stems = dbg_by_kb[cdef['dbg_dir']]
        all_targets.append((cdef['dbg_dir'], cdef['dbg_offset'], int(row['id']), int(row['context']), stems))

    for kb_dir, kb_off, ent_id, ctx_id, stems in all_targets:
        sol_pairs = [
            (st, os.path.abspath(os.path.join(KRS_DIR, kb_dir, 'solutions', st + '.lan')),
             os.path.abspath(os.path.join(KRS_DIR, kb_dir, 'solutions', st + '.pi')))
            for st in stems
        ]
        archive_solutions_into_kb(kb_dir, kb_off, ent_id, ctx_id, sol_pairs, force=True)
        adopt_and_merge_kb(kb_dir, ent_id, ctx_id)
        print('[REARCHIVED] %-24s entry=%d count=%d' % (kb_dir, ent_id, len(stems)))


def fold_loose_and_refresh_catalog_sha():
    import krs_merged_edit as kme
    target_dirs = [c['dir'] for c in SUITE_CORE_DEFS] + [c['dbg_dir'] for c in SUITE_CORE_DEFS]
    for dnm in target_dirs:
        dpath = os.path.join(KRS_DIR, dnm)
        if os.path.isfile(os.path.join(dpath, 'merged.txt')):
            kme.cmd_fold(dpath, False)

    cat_path = os.path.join(REG_DIR, 'kb_catalog.json')
    if os.path.isfile(cat_path):
        doc = json.load(open(cat_path, encoding='utf-8'))
        for e in (doc.get('entries') or []):
            kbid = e.get('kbId', '')
            dp = os.path.join(KRS_DIR, kbid)
            if os.path.isdir(dp):
                e.setdefault('versionInfo', {})['manifestSha256'] = compute_dir_manifest_sha256(dp)
        write_no_bom(cat_path, json.dumps(doc, ensure_ascii=False, indent=2) + '\n')
        print('[SHA-SYNC] Refreshed manifestSha256 across %d catalog entries' % len(doc.get('entries') or []))


if __name__ == '__main__':
    if '--build-kbs' in sys.argv:
        build_all_kbs_live()
    elif '--rearchive-live' in sys.argv:
        rearchive_suite_solutions_live()
    elif '--fold-and-sha' in sys.argv:
        fold_loose_and_refresh_catalog_sha()
    elif '--migrate-catalog' in sys.argv:
        migrate_catalog_and_slim_65558()
    elif '--gen-scripts-only' in sys.argv:
        fb = generate_all_formal_solutions()
        db = generate_all_debug_solutions()
        update_dbg_cases_json()
        print('[SCRIPTS] formal=%d debug=%d' % (sum(len(v) for v in fb.values()), sum(len(v) for v in db.values())))
    else:
        print('Usage: python -X utf8 tools/kb_lifecycle_suite_gen.py [--build-kbs | --rearchive-live | --fold-and-sha | --migrate-catalog | --gen-scripts-only]')
