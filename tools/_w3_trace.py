# -*- coding: utf-8 -*-
p = 'D:/AGI/Q_A/AI0001/Q_A/Service_Base/h.cpp/ServiceDaemon.cpp'
lines = open(p, 'rb').read().decode('utf-8').split('\n')

def put_after(match_sub, insert, occurrence=1):
    cnt = 0
    for i, l in enumerate(lines):
        if match_sub in l:
            cnt += 1
            if cnt == occurrence:
                lines.insert(i + 1, insert)
                return True
    return False

def put_before(match_sub, insert, occurrence=1):
    cnt = 0
    for i, l in enumerate(lines):
        if match_sub in l:
            cnt += 1
            if cnt == occurrence:
                lines.insert(i, insert)
                return True
    return False

assert put_after('bool Mounted = KbDomainP != nullptr && CtxU != 0 &&',
    '\t\t\t\t\t\t\tstd::cout << "[WSC] mounted=" << Mounted << " ctxU=" << CtxU << std::endl;', 1)
assert put_before('unsigned int CurV = SvcWsVersionRead(LI.Folder);',
    '\t\t\t\t\t\t\tstd::cout << "[WSC] guard done writable=" << Writable << std::endl;')
assert put_before('unsigned int Applied = 0;',
    '\t\t\t\t\t\t\t\t\tstd::cout << "[WSC] snapshot done" << std::endl;')
assert put_before('if (SvcUMSCall("WorkshopObjectLogin", Dom, Rng) &&',
    '\t\t\t\t\t\t\t\t\t\t\t\t\tstd::cout << "[WSC] login call" << std::endl;')
assert put_before('bool Persisted = SvcUMSCall("WorkshopPersist", PDom, PRng) &&',
    '\t\t\t\t\t\t\t\t\t\tstd::cout << "[WSC] persist call" << std::endl;')
assert put_before('if (!Persisted) {',
    '\t\t\t\t\t\t\t\t\t\tstd::cout << "[WSC] persisted=" << Persisted << std::endl;')

open(p, 'wb').write('\n'.join(lines).encode('utf-8'))
print('traced')
