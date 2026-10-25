# -*- coding: utf-8 -*-
p = 'Intentionality/h.cpp/Intentionality_Manager.cpp'
d = open(p, 'rb').read().decode('utf-8')
NL = chr(92) + 'n'
old = '''				catch (...) {
					if (Logged) {'''
new = ('''				catch (...) {
					{ Element _dbgU; NewUIntElementFunction(EmptyElement, _dbgU); SuperIndexToUIntFunction(FirstSuperIndex, _dbgU); fprintf(stderr, "[SLOGIN] skip si=%u logged=%d''' + NL + '''", GetUIntElement(_dbgU), (int)Logged); fflush(stderr); ReleaseElementFunction(EmptyElement, _dbgU); }
					if (Logged) {''')
assert old in d, 'anchor'
d = d.replace(old, new, 1)
open(p, 'wb').write(d.encode('utf-8'))
print('ok')
