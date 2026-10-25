# -*- coding: utf-8 -*-
p='Workshop_Base/h.cpp/Workshop.cpp'
d=open(p,'rb').read().decode('utf-8')
n=0
def rep(old,new):
    global d,n
    assert old in d, 'MISSING: '+old[:70]
    d=d.replace(old,new,1); n+=1

# WsObjectPut 收尾段
rep('''			fprintf(stderr, "[WSP] eesput done\\n"); fflush(stderr);
			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, ParaPair);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return true;''',
'''			fprintf(stderr, "[WSP] eesput done\\n"); fflush(stderr);
			ReleaseElementFunction(EmptyElement, ParaOrder);
			fprintf(stderr, "[WSP] rel1\\n"); fflush(stderr);
			ReleaseElementFunction(EmptyElement, ParaPair);
			fprintf(stderr, "[WSP] rel2\\n"); fflush(stderr);
			ReleaseElementFunction(EmptyElement, UIntElement);
			fprintf(stderr, "[WSP] rel3 ret\\n"); fflush(stderr);
			return true;''')

open(p,'wb').write(d.encode('utf-8'))
print('ok', n)
