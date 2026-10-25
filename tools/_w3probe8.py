# -*- coding: utf-8 -*-
p = 'Service_Base/h.cpp/Service.cpp'
lines = open(p, 'rb').read().decode('utf-8').replace('\r\n', '\n').split('\n')
lines = [l for l in lines if '[KBO]' not in l]
BS = chr(92); NL = BS + 'n'

# 找 ServiceKBaseObjectFunction 体范围
start = next(i for i, l in enumerate(lines) if 'bool ServiceKBaseObjectFunction' in l)
end = next(i for i in range(start, len(lines)) if 'bool ServiceInspectContextsFunction' in lines[i])
out = []
for i in range(start):
    out.append(lines[i])
for i in range(start, end):
    l = lines[i]
    if 'ReadElementEnvironmentSearcherFunction(Para3, ObjEle);' in l:
        out.append('\t\tfprintf(stderr, "[KBO] pre read' + NL + '"); fflush(stderr);')
        out.append(l)
        out.append('\t\tfprintf(stderr, "[KBO] read done' + NL + '"); fflush(stderr);')
        continue
    if 'unsigned int ObjSize = ObjEle.Size;' in l:
        out.append(l)
        out.append('\t\tfprintf(stderr, "[KBO] enter pairs' + NL + '"); fflush(stderr);')
        continue
    if 'Element& Pr = GetEleOrder(PairTable, P);' in l:
        out.append('\t\t\tfprintf(stderr, "[KBO] pair %u' + NL + '", P); fflush(stderr);')
        out.append(l)
        continue
    if 'if (Q == (ObjUInt & 0xFFFF0000u)' in l:
        out.append('\t\t\tfprintf(stderr, "[KBO] q=%u' + NL + '", Q); fflush(stderr);')
        out.append(l)
        continue
    if 'Element SiP, NmP, SzP, PsP;' in l:
        out.append('\t\tfprintf(stderr, "[KBO] pre pack n=%u' + NL + '", (unsigned int)PairStore.size()); fflush(stderr);')
        out.append(l)
        continue
    if 'ZeroElementFunction(EmptyElement, ObjEle);	// ' in l or ('ZeroElementFunction(EmptyElement, ObjEle);' in l and 'catch' not in ''.join(lines[max(0,i-2):i])):
        out.append('\t\tfprintf(stderr, "[KBO] pack done' + NL + '"); fflush(stderr);')
        out.append(l)
        continue
    out.append(l)
for i in range(end, len(lines)):
    out.append(lines[i])
open(p, 'wb').write('\n'.join(out).encode('utf-8'))
print('ok')
