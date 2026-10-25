# -*- coding: utf-8 -*-
p = 'D:/AGI/Q_A/AI0001/Q_A/Service_Base/h.cpp/ServiceDaemon.cpp'
d = open(p, 'rb').read().decode('utf-8')
a = 'std::cout << "service engine thread started' + chr(92) + 'n";'
assert a in d, 'anchor'
lines = [
'',
'\t\t\t\t\t// [W3DBG] UMSO 注册表项数诊断',
'\t\t\t\t\tif (UniversalMapSearcherElement.KeySpace != nullptr &&',
'\t\t\t\t\t\tGetEleOrderSize(UniversalMapSearcherElement) > 0 &&',
'\t\t\t\t\t\tElementOrderSetTest(GetEleOrder(UniversalMapSearcherElement, 0), ElementOrderSet)) {',
'\t\t\t\t\t\tElement& UmsOrd = GetEleOrder(UniversalMapSearcherElement, 0);',
'\t\t\t\t\t\tstd::cout << "[UMSO] tables=" << GetEleOrderSize(UmsOrd) << std::endl;',
'\t\t\t\t\t\tfor (unsigned int TI = 0; TI < GetEleOrderSize(UmsOrd); TI++) {',
'\t\t\t\t\t\t\tElement& T = GetEleOrder(UmsOrd, TI);',
'\t\t\t\t\t\t\tif (GetEleOrderSize(T) > 1 && ElementOrderSetTest(GetEleOrder(T, 1), ElementOrderSet)) {',
'\t\t\t\t\t\t\t\tElement& TO = GetEleOrder(T, 1);',
'\t\t\t\t\t\t\t\tstd::cout << "[UMSO] table" << TI << " keys:";',
'\t\t\t\t\t\t\t\tfor (unsigned int KI = 0; KI < GetEleOrderSize(TO); KI += 2) {',
'\t\t\t\t\t\t\t\t\tElement& KE = GetEleOrder(TO, KI);',
'\t\t\t\t\t\t\t\t\tif (KE.KeySpace != nullptr && KE.Size > 0 && KE.Size < 128) {',
'\t\t\t\t\t\t\t\t\t\tstd::cout << " [" << std::string(KE.KeySpace, KE.Size) << "]";',
'\t\t\t\t\t\t\t\t\t}',
'\t\t\t\t\t\t\t\t}',
'\t\t\t\t\t\t\t\tstd::cout << std::endl;',
'\t\t\t\t\t\t\t}',
'\t\t\t\t\t\t}',
'\t\t\t\t\t} else {',
'\t\t\t\t\t\tstd::cout << "[UMSO] empty" << std::endl;',
'\t\t\t\t\t}',
]
d = d.replace(a, a + '\r\n'.join(lines), 1)
open(p, 'wb').write(d.encode('utf-8'))
print('ok')
