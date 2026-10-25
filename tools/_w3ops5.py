# -*- coding: utf-8 -*-
import re
p='Service_Base/h.cpp/ServiceDaemon.cpp'
d=open(p,'rb').read().decode('utf-8')
n=0
# 插件 Map 输出元素（DLL 堆分配）一律 Zero 不 Release——跨堆 delete 会腐化。
for name in ('Rng','PRng','LRng','GRng','DRng'):
    pat='ReleaseElementFunction(EmptyElement, '+name+');'
    c=d.count(pat)
    d=d.replace(pat,'ZeroElementFunction(EmptyElement, '+name+');')
    n+=c
    print(name, c)
open(p,'wb').write(d.encode('utf-8'))
print('total', n)
