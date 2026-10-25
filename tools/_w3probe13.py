# -*- coding: utf-8 -*-
p = 'Intentionality/h.cpp/Intentionality_Manager.cpp'
raw = open(p, 'rb').read().decode('utf-8')
NL = chr(92) + 'n'
# SystemLogin 循环内：Txt/OpenFstream/FstreamRead/Login/Sort/Put 各点
rules = [
    ('\t\t\t\t\tIntentionalitySuperIndexToTxtAddressFunction(FirstSuperIndex, FstreamAddress);',
     'PRE', '[SLG] pre txt'),
    ('\t\t\t\t\tOpenFstreamFunction(FstreamAddress, Fstream);',
     'PRE', '[SLG] pre fopen'),
    ('\t\t\t\t\tFstreamReadIntentionalityObjectFunction(Fstream, IntentionalityObject);',
     'BOTH', '[SLG] pre fread', '[SLG] fread ok'),
    ('\t\t\t\t\tSortElementEnvironmentSearcherFunction(EmptyElement, Range);',
     'BOTH', '[SLG] pre sort', '[SLG] sort ok'),
    ('\t\t\t\t\tPutElementEnvironmentSearcherFunction(ParaOrder, Range);',
     'BOTH', '[SLG] pre put', '[SLG] put ok'),
]
n = 0
for anchor, mode, *probes in rules:
    if anchor not in raw:
        print('MISS', anchor[:60]); continue
    ind = anchor[:len(anchor) - len(anchor.lstrip())]
    if mode == 'PRE':
        rep = ind + 'fprintf(stderr, "' + probes[0] + NL + '"); fflush(stderr);\r\n' + anchor
    else:
        rep = (ind + 'fprintf(stderr, "' + probes[0] + NL + '"); fflush(stderr);\r\n' + anchor +
               '\r\n' + ind + 'fprintf(stderr, "' + probes[1] + NL + '"); fflush(stderr);')
    raw = raw.replace(anchor, rep, 1)
    n += 1
open(p, 'wb').write(raw.encode('utf-8'))
print('ok', n)
