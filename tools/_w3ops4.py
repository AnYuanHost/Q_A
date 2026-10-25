# -*- coding: utf-8 -*-
p='Service_Base/h.cpp/ServiceDaemon.cpp'
d=open(p,'rb').read().decode('utf-8')
n=0
def rep(old,new,cnt=0):
    global d,n
    assert old in d, 'MISSING: '+old[:80]
    d=d.replace(old,new) if cnt==0 else d.replace(old,new,cnt); n+=1

# ---- 1) SvcWsOps 助手：9 槽宿主能力表（静态，进程级复用；元素 KeySpace=Map*）----
anchor='	// 全局 UMSO 上按符号名调插件 Map（dll 经符号表桥接已注册）。'
helper='''	// 宿主能力表：域末传给插件写原语的 Map 元素序（WSOP_* 索引与
	// Workshop_Base WsDetail 约定一致）。元素 KeySpace 直持宿主 Map 地址——
	// 插件侧经 GetMapElement 调回宿主函数，使元素分配/释放全部发生在宿主
	// CRT 堆内（直接调 EES/对象函数会因跨模块堆混用在写路径上腐化）。
	Element& SvcWsOps()
	{
		static Element Ops;
		static bool Built = false;
		if (Built) {
			return Ops;
		}
		static const Map* M[9] = {
			&ReadElementEnvironmentSearcher,      // 0 READ
			&LoginElementEnvironmentSearcher,     // 1 LOGIN
			&PutElementEnvironmentSearcher,       // 2 PUT
			&GetElementEnvironmentSearcher,       // 3 GET
			&LogoutElementEnvironmentSearcher,    // 4 LOGOUT
			&NewIntentionalityObject,             // 5 NEWOBJ
			&ReleaseIntentionalityObject,         // 6 RELOBJ
			&AddIntentionalityObject,             // 7 ADD
			&PutIntentionalityObject              // 8 PUTMAT
		};
		Element U;
		MakeUIntE(9, U);
		UIntNewElementOrderFunction(U, Ops);
		ReleaseElementFunction(EmptyElement, U);
		for (unsigned int I = 0; I < 9; I++) {
			GetEleOrder(Ops, I).KeySpace = (char*)M[I];
			GetEleOrder(Ops, I).Size = sizeof(Map);
		}
		Built = true;
		return Ops;
	}

'''
rep(anchor, helper+anchor)

# ---- 2) WorkshopObjectLogin 域 3→4 ----
rep('''									Element Dom, Rng, U;
									MakeUIntE(3, U);
									UIntNewElementOrderFunction(U, Dom);
									ReleaseElementFunction(EmptyElement, U);
									GetEleOrder(Dom, 0) |= CtxSI;
									MakeUIntE(LI.Offset, GetEleOrder(Dom, 1));
									GetEleOrder(Dom, 2) |= EES;
									ZeroElementFunction(EmptyElement, Rng);''',
'''									Element Dom, Rng, U;
									MakeUIntE(4, U);
									UIntNewElementOrderFunction(U, Dom);
									ReleaseElementFunction(EmptyElement, U);
									GetEleOrder(Dom, 0) |= CtxSI;
									MakeUIntE(LI.Offset, GetEleOrder(Dom, 1));
									GetEleOrder(Dom, 2) |= EES;
									GetEleOrder(Dom, 3) |= SvcWsOps();
									ZeroElementFunction(EmptyElement, Rng);''')

# ---- 3) WorkshopObjectPut 域 4→5（两处：login 内联 put 与独立 put）----
old_put='''											Element PDom, PRng, U2;
											MakeUIntE(4, U2);
											UIntNewElementOrderFunction(U2, PDom);
											ReleaseElementFunction(EmptyElement, U2);
											GetEleOrder(PDom, 0) |= CtxSI;
											GetEleOrder(PDom, 1) |= Rng;
											GetEleOrder(PDom, 2) |= PairsEl;
											GetEleOrder(PDom, 3) |= EES;'''
new_put='''											Element PDom, PRng, U2;
											MakeUIntE(5, U2);
											UIntNewElementOrderFunction(U2, PDom);
											ReleaseElementFunction(EmptyElement, U2);
											GetEleOrder(PDom, 0) |= CtxSI;
											GetEleOrder(PDom, 1) |= Rng;
											GetEleOrder(PDom, 2) |= PairsEl;
											GetEleOrder(PDom, 3) |= EES;
											GetEleOrder(PDom, 4) |= SvcWsOps();'''
rep(old_put,new_put)

old_put2='''									Element PDom, PRng, U2;
									MakeUIntE(4, U2);
									UIntNewElementOrderFunction(U2, PDom);
									ReleaseElementFunction(EmptyElement, U2);
									GetEleOrder(PDom, 0) |= CtxSI;
									{
										Element UE2;
										MakeUIntE(SI, UE2);
										UIntToSuperIndexFunction(UE2, GetEleOrder(PDom, 1));
										ReleaseElementFunction(EmptyElement, UE2);
									}
									GetEleOrder(PDom, 2) |= PairsEl;
									GetEleOrder(PDom, 3) |= EES;'''
new_put2='''									Element PDom, PRng, U2;
									MakeUIntE(5, U2);
									UIntNewElementOrderFunction(U2, PDom);
									ReleaseElementFunction(EmptyElement, U2);
									GetEleOrder(PDom, 0) |= CtxSI;
									{
										Element UE2;
										MakeUIntE(SI, UE2);
										UIntToSuperIndexFunction(UE2, GetEleOrder(PDom, 1));
										ReleaseElementFunction(EmptyElement, UE2);
									}
									GetEleOrder(PDom, 2) |= PairsEl;
									GetEleOrder(PDom, 3) |= EES;
									GetEleOrder(PDom, 4) |= SvcWsOps();'''
rep(old_put2,new_put2)

# ---- 4) WorkshopObjectLogout 域 4→5 ----
rep('''									Element LDom, LRng, U2;
									MakeUIntE(4, U2);
									UIntNewElementOrderFunction(U2, LDom);
									ReleaseElementFunction(EmptyElement, U2);
									GetEleOrder(LDom, 0) |= CtxSI;
									{
										Element UE2;
										MakeUIntE(SI, UE2);
										UIntToSuperIndexFunction(UE2, GetEleOrder(LDom, 1));
										ReleaseElementFunction(EmptyElement, UE2);
									}
									MakeUIntE(LI.Offset, GetEleOrder(LDom, 2));
									GetEleOrder(LDom, 3) |= EES;''',
'''									Element LDom, LRng, U2;
									MakeUIntE(5, U2);
									UIntNewElementOrderFunction(U2, LDom);
									ReleaseElementFunction(EmptyElement, U2);
									GetEleOrder(LDom, 0) |= CtxSI;
									{
										Element UE2;
										MakeUIntE(SI, UE2);
										UIntToSuperIndexFunction(UE2, GetEleOrder(LDom, 1));
										ReleaseElementFunction(EmptyElement, UE2);
									}
									MakeUIntE(LI.Offset, GetEleOrder(LDom, 2));
									GetEleOrder(LDom, 3) |= EES;
									GetEleOrder(LDom, 4) |= SvcWsOps();''')

# ---- 5) WorkshopPersist 域 4→5 ----
rep('''							GetEleOrder(PDom, 3) |= EES;
							ZeroElementFunction(EmptyElement, PRng);
										std::cout << "[WSC] persist call" << std::endl;''',
'''							GetEleOrder(PDom, 3) |= EES;
							GetEleOrder(PDom, 4) |= SvcWsOps();
							ZeroElementFunction(EmptyElement, PRng);
										std::cout << "[WSC] persist call" << std::endl;''')
# persist 的 U3 尺寸 4→5
rep('''							Element PDom, PRng, U3;
							MakeUIntE(4, U3);
							UIntNewElementOrderFunction(U3, PDom);''',
'''							Element PDom, PRng, U3;
							MakeUIntE(5, U3);
							UIntNewElementOrderFunction(U3, PDom);''')

open(p,'wb').write(d.encode('utf-8'))
print('daemon replacements:', n)
