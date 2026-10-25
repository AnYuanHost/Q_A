# -*- coding: utf-8 -*-
# 收尾补丁：
# 1) RouteFilter 直读 C++ 原子门闩（Domain[1] 兼容位保留忽略）
# 2) 清理全部调试埋点 fprintf（[RNQ]/[OIT]/[GATE]/[RTF]/[RTM]/[RTD]）
import re
p = 'D:/AGI/Q_A/AI0001/Q_A/Service_Base/h.cpp/Service.cpp'
data = open(p, 'rb').read()

old = ('\t\tElement& Routes = GetEleOrder(Domain, 0);\r\n'
       '\t\tElement& Busy = GetEleOrder(Domain, 1);\r\n'
       '\t\tbool WriteBusy = Busy.KeySpace != nullptr &&\r\n'
       '\t\t\tBusy.Size == sizeof(unsigned char) && GetBoolElement(Busy);\r\n'
       '\t\t// 门闩占用 → 哨兵过滤，本轮全部 op 拒绝（请求留在目录）。\r\n'
       '\t\tif (WriteBusy) {\r\n'
       '\t\t\tMakeBytes("service.__none__", 19, Range);\r\n'
       '\t\t\treturn true;\r\n'
       '\t\t}')
new = ('\t\tElement& Routes = GetEleOrder(Domain, 0);\r\n'
       '\t\t// Domain[1] 兼容位（.lan 仍传 WriteBusy 槽）已弃用——门闩直接读\r\n'
       '\t\t// C++ 原子量：槽往返会被并发节点的槽写撕读（Common 槽非锁保护）。\r\n'
       '\t\tbool WriteBusy = SvcRequestBusyUntil.load() > GetTickCount64();\r\n'
       '\t\t// 门闩占用 → 哨兵过滤，本轮全部 op 拒绝（请求留在目录）。\r\n'
       '\t\tif (WriteBusy) {\r\n'
       '\t\t\tMakeBytes("service.__none__", 19, Range);\r\n'
       '\t\t\treturn true;\r\n'
       '\t\t}')
if old.encode('utf-8') in data:
    data = data.replace(old.encode('utf-8'), new.encode('utf-8'), 1)
    print('rtf gate patched')
else:
    print('rtf anchor not found (already patched?)')

for tag in [rb'\[RTF\]', rb'\[RTM\]', rb'\[RTD\]', rb'\[GATE\]', rb'\[RNQ\]', rb'\[OIT\]']:
    before = len(data)
    data = re.sub(rb'[ \t]*fprintf\(stderr, "' + tag + rb'[^\n]*\r?\n', b'', data)
    if len(data) != before:
        print('removed', tag)
# OIT 内 Src 拆分还原
data = re.sub(rb'[ \t]*Element& Src = GetEleOrder\(Order, Idx\);\r?\n', b'', data)
data = data.replace(b'CopyElementFunction(Src, Range);',
                    b'CopyElementFunction(GetEleOrder(Order, Idx), Range);')

open(p, 'wb').write(data)
print('written')
