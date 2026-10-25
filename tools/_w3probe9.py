# -*- coding: utf-8 -*-
p = 'Service_Base/h.cpp/Service.cpp'
lines = open(p, 'rb').read().decode('utf-8').replace('\r\n', '\n').split('\n')
BS = chr(92); NL = BS + 'n'
out = []
for l in lines:
    if 'Name = GbkToUtf8(Mat.KeySpace, Mat.Size);' in l:
        out.append(l)
        out.append('\t\t\t\tfprintf(stderr, "[KBO] gbk ok' + NL + '"); fflush(stderr);')
        continue
    if 'SvcStrPkgN("si", TP);' in l:
        out.append('\t\t\t\tfprintf(stderr, "[KBO] si branch' + NL + '"); fflush(stderr);')
        out.append(l)
        continue
    if 'SvcStrPkgN("bytes", TP);' in l:
        out.append('\t\t\t\tfprintf(stderr, "[KBO] bytes branch' + NL + '"); fflush(stderr);')
        out.append(l)
        continue
    if 'memcpy_s(C.KeySpace, C.Size, Mat.KeySpace, Mat.Size);' in l:
        out.append('\t\t\t\t\tfprintf(stderr, "[KBO] pre memcpy' + NL + '"); fflush(stderr);')
        out.append(l)
        out.append('\t\t\t\t\tfprintf(stderr, "[KBO] memcpy ok' + NL + '"); fflush(stderr);')
        continue
    if 'SvcPack(3, C, VP);' in l:
        out.append('\t\t\t\tfprintf(stderr, "[KBO] pre pack3' + NL + '"); fflush(stderr);')
        out.append(l)
        out.append('\t\t\t\tfprintf(stderr, "[KBO] pack3 ok' + NL + '"); fflush(stderr);')
        continue
    if 'SvcObjPkg({ {"q",&QP},{"m",&MP} }, It);' in l:
        out.append('\t\t\tfprintf(stderr, "[KBO] pre itpack' + NL + '"); fflush(stderr);')
        out.append(l)
        out.append('\t\t\tfprintf(stderr, "[KBO] itpack ok' + NL + '"); fflush(stderr);')
        continue
    if 'PairStore.push_back(It);' in l:
        out.append(l)
        out.append('\t\t\tfprintf(stderr, "[KBO] pushed' + NL + '"); fflush(stderr);')
        continue
    out.append(l)
open(p, 'wb').write('\n'.join(out).encode('utf-8'))
print('ok')
