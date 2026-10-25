# -*- coding: utf-8 -*-
p='Workshop_Base/h.cpp/Workshop.cpp'
d=open(p,'rb').read().decode('utf-8')
n=0
def rep(old,new,cnt=0):
    global d,n
    assert old in d, 'MISSING: '+old[:70]
    d=d.replace(old,new) if cnt==0 else d.replace(old,new,cnt); n+=1

# WorkshopObjectPut: {ctxSI, si, pairs, EES, Ops}
rep('''		bool Ok = WsDetail::WsObjectPut(GetEleOrder(Domain, 0), GetEleOrder(Domain, 1),
			GetEleOrder(Domain, 2), GetEleOrder(Domain, 3));''',
'''		bool Ok = WsDetail::WsObjectPut(GetEleOrder(Domain, 0), GetEleOrder(Domain, 1),
			GetEleOrder(Domain, 2), GetEleOrder(Domain, 3), GetEleOrder(Domain, 4));''')

# WorkshopObjectLogout: {ctxSI, si, offset, EES, Ops}
rep('''		Element& SI = GetEleOrder(Domain, 1);
		unsigned int Offset = GetUIntElement(GetEleOrder(Domain, 2));
		Element& EES = GetEleOrder(Domain, 3);

		Element& ISM = WsDetail::WsManager(CtxSI, Offset, EES);
		bool Ok = !NullElementSetTest(ISM, NullElementSet);
		if (Ok) {
			WsDetail::WsISMLogout(SI, ISM, CtxSI, EES);
		}''',
'''		Element& SI = GetEleOrder(Domain, 1);
		unsigned int Offset = GetUIntElement(GetEleOrder(Domain, 2));
		Element& EES = GetEleOrder(Domain, 3);
		Element& Ops = GetEleOrder(Domain, 4);

		Element& ISM = WsDetail::WsManager(CtxSI, Offset, EES, Ops);
		bool Ok = !NullElementSetTest(ISM, NullElementSet);
		if (Ok) {
			WsDetail::WsISMLogout(SI, ISM, CtxSI, EES, Ops);
		}''')

# WorkshopPersist: {ctxSI, offset, folder, EES, Ops}
rep('''		Element& Folder = GetEleOrder(Domain, 2);
		Element& EES = GetEleOrder(Domain, 3);''',
'''		Element& Folder = GetEleOrder(Domain, 2);
		Element& EES = GetEleOrder(Domain, 3);
		Element& Ops = GetEleOrder(Domain, 4);''')
rep('''		Element& ISM = WsDetail::WsManager(CtxSI, Offset, EES);
		bool Ok = !NullElementSetTest(ISM, NullElementSet) && !FolderPath.empty();''',
'''		Element& ISM = WsDetail::WsManager(CtxSI, Offset, EES, Ops);
		bool Ok = !NullElementSetTest(ISM, NullElementSet) && !FolderPath.empty();''')
rep('WsDetail::WsObjectReplaceCannedData(CtxSI, SI, CannedQ, Info, EES);',
    'WsDetail::WsObjectReplaceCannedData(CtxSI, SI, CannedQ, Info, EES, Ops);',2)
rep('''WsDetail::WsObjectReplaceCannedData(CtxSI,
				GetEleOrder(PageItem, ISIMPage_SuperIndex), CannedQ, Info, EES);''',
'''WsDetail::WsObjectReplaceCannedData(CtxSI,
				GetEleOrder(PageItem, ISIMPage_SuperIndex), CannedQ, Info, EES, Ops);''')

open(p,'wb').write(d.encode('utf-8'))
print('phase2b replacements:', n)
