# -*- coding: utf-8 -*-
p = 'Service_Base/h.cpp/Service.cpp'
lines = open(p, 'rb').read().decode('utf-8').replace('\r\n', '\n').split('\n')
BS = chr(92); NL = BS + 'n'
out = []
for l in lines:
    if 'SvcUIntPkg(Q, QP);' in l:
        out.append('\t\t\tfprintf(stderr, "[KBO] pre uintpkg' + NL + '"); fflush(stderr);')
        out.append(l)
        out.append('\t\t\tfprintf(stderr, "[KBO] uintpkg ok' + NL + '"); fflush(stderr);')
        continue
    if 'SuperIndexToUIntFunction(Mat, TU);' in l:
        out.append('\t\t\t\tfprintf(stderr, "[KBO] pre m2u msz=%u mk=%d' + NL + '", Mat.Size, Mat.KeySpace != nullptr); fflush(stderr);')
        out.append(l)
        out.append('\t\t\t\tfprintf(stderr, "[KBO] m2u ok' + NL + '"); fflush(stderr);')
        continue
    out.append(l)
open(p, 'wb').write('\n'.join(out).encode('utf-8'))
print('ok')
