# -*- coding: utf-8 -*-
BS = chr(92)
NL = BS + 'n'

def patch_lines(path, rules):
    raw = open(path, 'rb').read().decode('utf-8')
    lines = raw.replace('\r\n', '\n').split('\n')
    out = []
    used = set()
    for idx, l in enumerate(lines):
        done = False
        for name, match, inject, before in rules:
            if name in used:
                continue
            if match(l, idx):
                if before:
                    out.extend(inject)
                out.append(l)
                if not before:
                    out.extend(inject)
                used.add(name)
                done = True
                break
        if not done:
            out.append(l)
    missing = [r[0] for r in rules if r[0] not in used]
    assert not missing, 'MISSING: ' + str(missing)
    open(path, 'wb').write('\n'.join(out).encode('utf-8'))
    print(path, 'ok', len(used))

W = 'Workshop_Base/h.cpp/Workshop.cpp'
T3 = '\t\t\t'
T2 = '\t\t'

patch_lines(W, [
    # WsObjectReplaceCannedData 内部分段（行号锚在 695-744 函数体区间）
    ('rcd_get',
     lambda l, i: 'WSOP(Ops, WSOP_GET).MapActive(ParaOrder, Object);' in l,
     [T3 + 'fprintf(stderr, "[RCD] get done' + NL + '"); fflush(stderr);'], False),
    ('rcd_sel',
     lambda l, i: 'SelectIntentionalityObjectFunction(ParaPair, UIntElement);' in l and i > 715,
     [T3 + 'fprintf(stderr, "[RCD] sel done' + NL + '"); fflush(stderr);'], False),
    ('rcd_putmat',
     lambda l, i: 'WSOP(Ops, WSOP_PUTMAT).MapActive(ParaPair, Object);' in l,
     [T3 + 'fprintf(stderr, "[RCD] putmat done' + NL + '"); fflush(stderr);'], False),
    ('rcd_eesput',
     lambda l, i: 'WSOP(Ops, WSOP_PUT).MapActive(ParaOrder, EES);' in l and i > 730,
     [T3 + 'fprintf(stderr, "[RCD] eesput done' + NL + '"); fflush(stderr);'], False),
    # WorkshopPersistFunction 阶段
    ('per_mgr',
     lambda l, i: 'IntentionalitySuperIndexManagerUpdateParameterFunction(EmptyElement, ISM);' in l,
     [T2 + 'fprintf(stderr, "[PER] manager ok' + NL + '"); fflush(stderr);'], True),
    ('per_rcd1',
     lambda l, i: 'WsDetail::WsObjectReplaceCannedData(CtxSI, SI, CannedQ, Info, EES, Ops);' in l and i < 880,
     [T3 + 'fprintf(stderr, "[PER] rcd isimi done' + NL + '"); fflush(stderr);'], False),
    ('per_dict',
     lambda l, i: 'IntentionalitySuperIndexManagerToDictionariesFunction(ISM, DictionariesElement);' in l,
     [T2 + 'fprintf(stderr, "[PER] dict done' + NL + '"); fflush(stderr);'], False),
    ('per_rcd3',
     lambda l, i: 'WsDetail::WsObjectReplaceCannedData(CtxSI, SI, CannedQ, Info, EES, Ops);' in l and i > 880,
     [T3 + 'fprintf(stderr, "[PER] rcd siid done' + NL + '"); fflush(stderr);'], False),
    ('per_loop',
     lambda l, i: 'unsigned int IntervalNumber = GetUIntElement' in l,
     [T3 + 'fprintf(stderr, "[PER] file loop enter' + NL + '"); fflush(stderr);'], True),
    ('per_write',
     lambda l, i: 'WsDetail::WsWriteObjectFile(' in l,
     [T3 + 'fprintf(stderr, "[PER] write %u' + NL + '", Cur); fflush(stderr);'], True),
    ('per_end',
     lambda l, i: 'WsDetail::WsBool(true, Range);' in l and i > 900,
     [T2 + 'fprintf(stderr, "[PER] done' + NL + '"); fflush(stderr);'], True),
])
