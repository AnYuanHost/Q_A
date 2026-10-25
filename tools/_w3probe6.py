# -*- coding: utf-8 -*-
p = 'Service_Base/h.cpp/ServiceDaemon.cpp'
lines = open(p, 'rb').read().decode('utf-8').replace('\r\n', '\n').split('\n')
BS = chr(92); NL = BS + 'n'
out = []
n = 0
for l in lines:
    out.append(l)
    if 'unsigned int NSI = GetUIntElement(UIntE);' in l and n == 0:
        out.append('\t\t\t\t\t\t\t\t\t\tfprintf(stderr, "[WSC] login nsi=%u' + NL + '", NSI); fflush(stderr);')
        n += 1
assert n == 1
open(p, 'wb').write('\n'.join(out).encode('utf-8'))
print('ok')
