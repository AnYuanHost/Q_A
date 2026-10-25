# -*- coding: utf-8 -*-
p='Service_Base/h.cpp/ServiceDaemon.cpp'
d=open(p,'rb').read().decode('utf-8')
n=0
def rep(old,new,cnt=0):
    global d,n
    assert old in d, 'MISSING: '+old[:80]
    d=d.replace(old,new) if cnt==0 else d.replace(old,new,cnt); n+=1

rep('''									if (SvcUMSCall("WorkshopObjectLogin", Dom, Rng) &&
										SuperIndexSetTest(Rng, SuperIndexSet)) {''',
'''									std::cout << "[WSC] login ret" << std::endl;
									if (SvcUMSCall("WorkshopObjectLogin", Dom, Rng) &&
										SuperIndexSetTest(Rng, SuperIndexSet)) {
										std::cout << "[WSC] login si ok" << std::endl;''')

rep('''										Element* Pk = ObjField(It, "pairs");
										if (Pk != nullptr) {
											Element PairsEl;
											SvcWsPairs(*Pk, PairsEl);''',
'''										Element* Pk = ObjField(It, "pairs");
										std::cout << "[WSC] pk=" << (Pk!=nullptr) << std::endl;
										if (Pk != nullptr) {
											Element PairsEl;
											SvcWsPairs(*Pk, PairsEl);
											std::cout << "[WSC] pairs built" << std::endl;''')

rep('''											if (!SvcUMSCall("WorkshopObjectPut", PDom, PRng)) {
												ApplyErr = "put_failed";
												Fatal = true;
											}''',
'''											std::cout << "[WSC] put call" << std::endl;
											if (!SvcUMSCall("WorkshopObjectPut", PDom, PRng)) {
												ApplyErr = "put_failed";
												Fatal = true;
											}
											std::cout << "[WSC] put ret" << std::endl;''')

open(p,'wb').write(d.encode('utf-8'))
print('probes:', n)
