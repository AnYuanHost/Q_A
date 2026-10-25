# -*- coding: utf-8 -*-
p = 'Intentionality/h.cpp/Intentionality_Manager.cpp'
raw = open(p, 'rb').read().decode('utf-8')
NL = chr(92) + 'n'
old = '\t\t\t\tcatch (...) {\r\n\t\t\t\t\tif (Logged) {'
if old not in raw:
    old = '\t\t\t\tcatch (...) {\n\t\t\t\t\tif (Logged) {'
new = ('\t\t\t\tcatch (...) {\r\n\t\t\t\t\t{ Element _dbgU; NewUIntElementFunction(EmptyElement, _dbgU); '
       'SuperIndexToUIntFunction(FirstSuperIndex, _dbgU); fprintf(stderr, "[SLOGIN] skip si=%u logged=%d' + NL +
       '", GetUIntElement(_dbgU), (int)Logged); fflush(stderr); ReleaseElementFunction(EmptyElement, _dbgU); }\r\n'
       '\t\t\t\t\tif (Logged) {')
assert old in raw, 'anchor'
raw = raw.replace(old, new, 1)
open(p, 'wb').write(raw.encode('utf-8'))
print('ok')
