# -*- coding: utf-8 -*-
p = 'Service_Base/h.cpp/ServiceDaemon.cpp'
raw = open(p, 'rb').read().decode('utf-8')

old = '''			for (unsigned int U2 = B; U2 <= E && U2 - B < 0x10000u; U2++) {
				NewSIs.insert(U2);
				Element ObjEle;'''
new = '''			for (unsigned int U2 = B; U2 <= E && U2 - B < 0x10000u; U2++) {
				NewSIs.insert(U2);
				if (U2 == Offset + 5) {
					// 符号表=能力声明而非用户数据：restore 不得回退。
					// 语境内仍持运行版对象——直接写回文件，防下次重启
					// UMS 桥接丢失写原语。
					Element TabObj, P3T, U3T, SIT;
					MakeUIntE(3, U3T);
					UIntNewElementOrderFunction(U3T, P3T);
					ReleaseElementFunction(EmptyElement, U3T);
					GetUIntElement(UIntE) = U2;
					UIntToSuperIndexFunction(UIntE, SIT);
					GetEleOrder(P3T, 0) |= CtxSIEle;
					GetEleOrder(P3T, 1) |= SIT;
					GetEleOrder(P3T, 2) |= EES;
					ZeroElementFunction(EmptyElement, TabObj);
					try {
						ReadElementEnvironmentSearcherFunction(P3T, TabObj);
						if (TabObj.KeySpace != nullptr) {
							SvcObjIO::WriteObjectFile(
								Folder + "\\\\" + std::to_string(U2) + ".txt", TabObj);
						}
					}
					catch (Element&) {
					}
					catch (...) {
					}
					ZeroElementFunction(EmptyElement, TabObj);
					ReleaseElementFunction(EmptyElement, SIT);
					ReleaseElementFunction(EmptyElement, P3T);
					continue;
				}
				Element ObjEle;'''
assert old in raw, 'anchor'
raw = raw.replace(old, new, 1)
open(p, 'wb').write(raw.encode('utf-8'))
print('ok')
