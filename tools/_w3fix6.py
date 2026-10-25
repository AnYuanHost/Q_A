# -*- coding: utf-8 -*-
p = 'Service_Base/h.cpp/ServiceDaemon.cpp'
d = open(p, 'rb').read().decode('utf-8')
d = d.replace('#include<iostream>', '#include<eh.h>\n#include<iostream>', 1)
old = '\tint ServiceDaemonMain()\r\n\t{\r\n\t\tconst std::string ExchangeDir'
if old not in d:
    old = '\tint ServiceDaemonMain()\n\t{\n\t\tconst std::string ExchangeDir'
new = ('\tint ServiceDaemonMain()\r\n\t{\r\n'
       '\t\t// SEH→C++ 异常翻译：插件/对象读路径的访问冲突收敛到既有 catch(...)，\r\n'
       '\t\t// 不再穿透杀进程。引擎线程自有 SEH 钩子不受影响（线程局部优先）。\r\n'
       '\t\t_set_se_translator([](unsigned int, EXCEPTION_POINTERS*) {\r\n'
       '\t\t\tthrow std::runtime_error("SEH in service op");\r\n'
       '\t\t});\r\n'
       '\t\tconst std::string ExchangeDir')
assert old in d, 'anchor'
d = d.replace(old, new, 1)
open(p, 'wb').write(d.encode('utf-8'))
print('ok')
