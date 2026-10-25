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

# ---- Workshop.cpp: WorkshopObjectPutFunction ----
T = '\t\t'
patch_lines('Workshop_Base/h.cpp/Workshop.cpp', [
    ('put_call',
     lambda l, i: 'bool Ok = WsDetail::WsObjectPut(' in l,
     [T + 'fprintf(stderr, "[WOP] call put' + NL + '"); fflush(stderr);'], True),
    ('put_wsbool',
     lambda l, i: 'WsDetail::WsBool(Ok, Range);' in l and i > 795 and i < 815,
     [T + 'fprintf(stderr, "[WOP] put ret' + NL + '"); fflush(stderr);'], True),
    ('put_ret',
     lambda l, i: l.strip() == 'return true;' and i > 797 and i < 815,
     [T + 'fprintf(stderr, "[WOP] wsbool done' + NL + '"); fflush(stderr);'], True),
])

# ---- ServiceDaemon.cpp: SvcUMSCall ----
D = '\t\t\t'
patch_lines('Service_Base/h.cpp/ServiceDaemon.cpp', [
    ('ums_call',
     lambda l, i: 'Ok = M.MapActive != nullptr && M.MapActive(Dom, Out);' in l,
     [D + 'fprintf(stderr, "[UMS] %s pre-call' + NL + '", Name); fflush(stderr);'],
     True),
    ('ums_post',
     lambda l, i: 'Ok = M.MapActive != nullptr && M.MapActive(Dom, Out);' in l,
     [D + 'fprintf(stderr, "[UMS] %s post-call' + NL + '", Name); fflush(stderr);'],
     False),
])
