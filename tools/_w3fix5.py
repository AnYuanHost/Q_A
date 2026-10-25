# -*- coding: utf-8 -*-
p = 'Service_Base/h.cpp/ServiceDaemon.cpp'
raw = open(p, 'rb').read().decode('utf-8')

# 定位 SvcWsReloadContext 第 2/3 步段，替换为差集重载（避开 SystemLogin 页扩容路径）
old_start = raw.find('\t// 2) 登出活对象')
old_end = raw.find('\t// params 序表（Order[N]{名值序偶包}）按键取字段值包（借用）。')
assert old_start > 0 and old_end > old_start

NL = chr(92) + 'n'
new_body = r'''	// 2) 活 ISID → SI 集合（用于差集登出）
	std::set<unsigned int> LiveSIs;
	if (HaveLive) {
		Element UIntE;
		NewUIntElementFunction(EmptyElement, UIntE);
		Element& IsidOrd = GetEleOrder(LiveIsid, ISID_Order);
		unsigned int ICnt = ElementOrderSetTest(IsidOrd, ElementOrderSet) &&
			GetEleOrderSize(IsidOrd) >= 1 ?
			GetUIntElement(GetEleOrder(IsidOrd, 0)) : 0;
		for (unsigned int I = 0; I < ICnt; I++) {
			unsigned int BIdx = (I << 1) | 0x1, EIdx = (I + 1) << 1;
			if (EIdx >= GetEleOrderSize(IsidOrd)) break;
			SuperIndexToUIntFunction(GetEleOrder(IsidOrd, BIdx), UIntE);
			unsigned int B = GetUIntElement(UIntE);
			SuperIndexToUIntFunction(GetEleOrder(IsidOrd, EIdx), UIntE);
			unsigned int E = GetUIntElement(UIntE);
			for (unsigned int U2 = B; U2 <= E && U2 - B < 0x10000u; U2++) LiveSIs.insert(U2);
		}
		ReleaseElementFunction(EmptyElement, UIntE);
	}
	ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, LiveIsid);

	// 3) 逐对象重载（不走 SystemLogin 的页扩容路径）：读文件 →
	//    已登录键 Put 覆盖；未登录 OrderOut 时 Login+Put。
	std::set<unsigned int> NewSIs;
	Element NewIsid;
	if (SvcWsIsidFromFile(Folder, Offset, NewIsid)) {
		Element UIntE;
		NewUIntElementFunction(EmptyElement, UIntE);
		Element& IsidOrd = GetEleOrder(NewIsid, ISID_Order);
		unsigned int ICnt = ElementOrderSetTest(IsidOrd, ElementOrderSet) &&
			GetEleOrderSize(IsidOrd) >= 1 ?
			GetUIntElement(GetEleOrder(IsidOrd, 0)) : 0;
		for (unsigned int I = 0; I < ICnt; I++) {
			unsigned int BIdx = (I << 1) | 0x1, EIdx = (I + 1) << 1;
			if (EIdx >= GetEleOrderSize(IsidOrd)) break;
			SuperIndexToUIntFunction(GetEleOrder(IsidOrd, BIdx), UIntE);
			unsigned int B = GetUIntElement(UIntE);
			SuperIndexToUIntFunction(GetEleOrder(IsidOrd, EIdx), UIntE);
			unsigned int E = GetUIntElement(UIntE);
			for (unsigned int U2 = B; U2 <= E && U2 - B < 0x10000u; U2++) {
				NewSIs.insert(U2);
				Element ObjEle;
				if (!SvcObjIO::ReadObjectFile(
					Folder + "\\" + std::to_string(U2) + ".txt", ObjEle)) {
					continue;	// 区间空洞/缺文件跳过
				}
				Element SIEle;
				GetUIntElement(UIntE) = U2;
				UIntToSuperIndexFunction(UIntE, SIEle);
				bool PutOk = false;
				// 先试覆盖（已登录键）
				{
					Element P3, U3, ObjCopy;
					MakeUIntE(3, U3);
					UIntNewElementOrderFunction(U3, P3);
					ReleaseElementFunction(EmptyElement, U3);
					GetEleOrder(P3, 0) |= CtxSIEle;
					GetEleOrder(P3, 1) |= SIEle;
					CopyElementFunction(ObjEle, ObjCopy);
					GetEleOrder(P3, 2) &= ObjCopy;
					try {
						PutElementEnvironmentSearcherFunction(P3, EES);
						PutOk = true;
					}
					catch (Element&) {
					}
					catch (...) {
					}
					ReleaseElementFunction(EmptyElement, P3);
				}
				// 未登录键：Login + Put
				if (!PutOk) {
					Element P2, U3;
					MakeUIntE(2, U3);
					UIntNewElementOrderFunction(U3, P2);
					ReleaseElementFunction(EmptyElement, U3);
					GetEleOrder(P2, 0) |= CtxSIEle;
					GetEleOrder(P2, 1) |= SIEle;
					bool Logged = false;
					try {
						LoginElementEnvironmentSearcherFunction(P2, EES);
						Logged = true;
					}
					catch (Element&) {
					}
					catch (...) {
					}
					ReleaseElementFunction(EmptyElement, P2);
					if (Logged) {
						Element P3, U4, ObjCopy;
						MakeUIntE(3, U4);
						UIntNewElementOrderFunction(U4, P3);
						ReleaseElementFunction(EmptyElement, U4);
						GetEleOrder(P3, 0) |= CtxSIEle;
						GetEleOrder(P3, 1) |= SIEle;
						CopyElementFunction(ObjEle, ObjCopy);
						GetEleOrder(P3, 2) &= ObjCopy;
						try {
							PutElementEnvironmentSearcherFunction(P3, EES);
						}
						catch (Element&) {
						}
						catch (...) {
						}
						ReleaseElementFunction(EmptyElement, P3);
					}
				}
				ReleaseElementFunction(EmptyElement, SIEle);
				ReleaseIntentionalityObjectFunction(EmptyElement, ObjEle);
			}
		}
		ReleaseElementFunction(EmptyElement, UIntE);
		ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, NewIsid);
	}

	// 4) 差集登出：活 ISID 有、新 ISID 没有的 SI → Logout 摘键
	for (unsigned int U2 : LiveSIs) {
		if (NewSIs.count(U2)) continue;
		Element SIEle, UIntE, P2, U3;
		NewUIntElementFunction(EmptyElement, UIntE);
		GetUIntElement(UIntE) = U2;
		UIntToSuperIndexFunction(UIntE, SIEle);
		MakeUIntE(2, U3);
		UIntNewElementOrderFunction(U3, P2);
		ReleaseElementFunction(EmptyElement, U3);
		GetEleOrder(P2, 0) |= CtxSIEle;
		GetEleOrder(P2, 1) |= SIEle;
		try {
			LogoutElementEnvironmentSearcherFunction(P2, EES);
		}
		catch (Element&) {
		}
		catch (...) {
		}
		ReleaseElementFunction(EmptyElement, P2);
		ReleaseElementFunction(EmptyElement, SIEle);
		ReleaseElementFunction(EmptyElement, UIntE);
	}
}

'''
raw = raw[:old_start] + new_body + raw[old_end:]
open(p, 'wb').write(raw.encode('utf-8'))
print('ok')
