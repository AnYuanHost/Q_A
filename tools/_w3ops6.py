# -*- coding: utf-8 -*-
p='Workshop_Base/h.cpp/Workshop.cpp'
d=open(p,'rb').read().decode('utf-8')
n=0
def rep(old,new):
    global d,n
    assert old in d, 'MISSING: '+old[:70]
    d=d.replace(old,new,1); n+=1

# 1) WsISMLogin：空对象 &= 移交 ParaOrder[2] → PUT 后 Zero 槽（对象属宿主堆，
#    随 ParaOrder 释放会跨堆 delete；PUT 无论深拷/指针存储，Zero 均正确）
rep('''				GetEleOrder(ParaOrder, 2) &= IntentionalityObject;
				WSOP(Ops, WSOP_PUT).MapActive(ParaOrder, EES);
			fprintf(stderr, "[WIL] eesput done\\n");''',
'''				GetEleOrder(ParaOrder, 2) &= IntentionalityObject;
				WSOP(Ops, WSOP_PUT).MapActive(ParaOrder, EES);
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 2));
			fprintf(stderr, "[WIL] eesput done\\n");''')

# 2) WsObjectPut：同型
rep('''			GetEleOrder(ParaOrder, 2) &= NewObject;
			fprintf(stderr, "[WSP] pre eesput\\n"); fflush(stderr);
			WSOP(Ops, WSOP_PUT).MapActive(ParaOrder, EES);
			fprintf(stderr, "[WSP] eesput done\\n"); fflush(stderr);''',
'''			GetEleOrder(ParaOrder, 2) &= NewObject;
			fprintf(stderr, "[WSP] pre eesput\\n"); fflush(stderr);
			WSOP(Ops, WSOP_PUT).MapActive(ParaOrder, EES);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 2));
			fprintf(stderr, "[WSP] eesput done\\n"); fflush(stderr);''')

# 3) WsObjectReplaceCannedData：Object &= 移交 + PUT
rep('''			GetEleOrder(ParaOrder, 2) &= Object;
			WSOP(Ops, WSOP_PUT).MapActive(ParaOrder, EES);''',
'''			GetEleOrder(ParaOrder, 2) &= Object;
			WSOP(Ops, WSOP_PUT).MapActive(ParaOrder, EES);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 2));''')

# 4) OldMat 借视图：Release→Zero
rep('''				Element OldMat;
				GetIntentionalityObjectFunction(ParaPair, OldMat);
				ReleaseElementFunction(EmptyElement, OldMat);''',
'''				Element OldMat;
				GetIntentionalityObjectFunction(ParaPair, OldMat);
				ZeroElementFunction(EmptyElement, OldMat);''')

open(p,'wb').write(d.encode('utf-8'))
print('fixes:', n)
