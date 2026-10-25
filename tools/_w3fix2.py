# -*- coding: utf-8 -*-
p = 'Service_Base/h.cpp/ServiceDaemon.cpp'
lines = open(p, 'rb').read().decode('utf-8').replace('\r\n', '\n').split('\n')
BS = chr(92)
out = []
i = 0
n = 0
while i < len(lines):
    l = lines[i]
    if 'fprintf(stderr, "[WSV] ctx=' in l:
        out.append('\t\t\t\tfprintf(stderr, "[WSV] ctx=%u kbd=%d mounted=%d off=%x folder=%d' + BS + 'n",')
        i += 1
        assert l.strip() == '"' or lines[i].strip() == '",', lines[i]
        if lines[i].strip() == '",':
            i += 1
        n += 1
        continue
    out.append(l)
    i += 1
assert n == 1, n
open(p, 'wb').write('\n'.join(out).encode('utf-8'))
print('fixed')
