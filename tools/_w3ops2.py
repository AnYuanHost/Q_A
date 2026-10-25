# -*- coding: utf-8 -*-
p='Workshop_Base/h.cpp/Workshop.cpp'
d=open(p,'rb').read().decode('utf-8')
n=0
def rep(old,new,cnt=0):
    global d,n
    assert old in d, 'MISSING: '+old[:70]
    d=d.replace(old,new) if cnt==0 else d.replace(old,new,cnt); n+=1

# WsObjectReplaceCannedData 内部
rep('\t\t\tGetElementEnvironmentSearcherFunction(ParaOrder, Object);',
    '\t\t\tWSOP(Ops, WSOP_GET).MapActive(ParaOrder, Object);')
rep('\t\t\t\tAddIntentionalityObjectFunction(CannedQ, Object);',
    '\t\t\t\tWSOP(Ops, WSOP_ADD).MapActive(CannedQ, Object);')
rep('\t\t\tPutIntentionalityObjectFunction(ParaPair, Object);',
    '\t\t\tWSOP(Ops, WSOP_PUTMAT).MapActive(ParaPair, Object);')
rep('\t\t\tPutElementEnvironmentSearcherFunction(ParaOrder, EES);',
    '\t\t\tWSOP(Ops, WSOP_PUT).MapActive(ParaOrder, EES);')

# Persist 内对象遍历
rep('\t\t\t\t\t\tReadElementEnvironmentSearcherFunction(ParaOrder, Obj);',
    '\t\t\t\t\t\tWSOP(Ops, WSOP_READ).MapActive(ParaOrder, Obj);')

# WorkshopObjectLogin：Domain[3]=Ops
rep('''		Element& CtxSI = GetEleOrder(Domain, 0);
		unsigned int Offset = GetUIntElement(GetEleOrder(Domain, 1));
		Element& EES = GetEleOrder(Domain, 2);

		fprintf(stderr, "[WOL] pre manager\\n");
		Element& ISM = WsDetail::WsManager(CtxSI, Offset, EES);
		fprintf(stderr, "[WOL] manager ok\\n");
		if (NullElementSetTest(ISM, NullElementSet)) {
			ZeroElementFunction(EmptyElement, Range);
			return true;
		}
		WsDetail::WsISMLogin(ISM, CtxSI, EES, Range);''',
'''		Element& CtxSI = GetEleOrder(Domain, 0);
		unsigned int Offset = GetUIntElement(GetEleOrder(Domain, 1));
		Element& EES = GetEleOrder(Domain, 2);
		Element& Ops = GetEleOrder(Domain, 3);

		fprintf(stderr, "[WOL] pre manager\\n");
		Element& ISM = WsDetail::WsManager(CtxSI, Offset, EES, Ops);
		fprintf(stderr, "[WOL] manager ok\\n");
		if (NullElementSetTest(ISM, NullElementSet)) {
			ZeroElementFunction(EmptyElement, Range);
			return true;
		}
		WsDetail::WsISMLogin(ISM, CtxSI, EES, Ops, Range);''')

open(p,'wb').write(d.encode('utf-8'))
print('phase2a replacements:', n)
