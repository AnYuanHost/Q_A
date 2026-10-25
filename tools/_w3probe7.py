# -*- coding: utf-8 -*-
p = 'Service_Base/h.cpp/Service.cpp'
lines = open(p, 'rb').read().decode('utf-8').replace('\r\n', '\n').split('\n')
BS = chr(92); NL = BS + 'n'
out = []
n = 0
for l in lines:
    if 'ReadElementEnvironmentSearcherFunction(Para3, ObjEle);' in l:
        out.append('\t\tfprintf(stderr, "[KBO] pre read' + NL + '"); fflush(stderr);')
        out.append(l)
        out.append('\t\tfprintf(stderr, "[KBO] read done sz=%u ks=%d' + NL + '", ObjEle.Size, ObjEle.KeySpace != nullptr); fflush(stderr);')
        n += 1
        continue
    if 'std::string Name;' in l and 'unsigned int ObjSize' in ''.join(lines[max(0,lines.index(l)-1):lines.index(l)+2]):
        pass
    if 'unsigned int ObjSize = ObjEle.Size;' in l:
        out.append(l)
        out.append('\t\tfprintf(stderr, "[KBO] enter pairs obj=%u' + NL + '", ObjUInt); fflush(stderr);')
        n += 1
        continue
    if 'Element& Pr = GetEleOrder(PairTable, P);' in l:
        out.append('\t\t\tfprintf(stderr, "[KBO] pair %u' + NL + '", P); fflush(stderr);')
        out.append(l)
        n += 1
        continue
    if 'Element SiP, NmP, SzP, PsP;' in l:
        out.append('\t\tfprintf(stderr, "[KBO] pre pack store=%u' + NL + '", (unsigned int)PairStore.size()); fflush(stderr);')
        out.append(l)
        n += 1
        continue
    if 'return true;' in l and n >= 5:
        out.append('\t\tfprintf(stderr, "[KBO] ret' + NL + '"); fflush(stderr);')
        out.append(l)
        n += 1
        continue
    out.append(l)
print('inserted', n)
open(p, 'wb').write('\n'.join(out).encode('utf-8'))
