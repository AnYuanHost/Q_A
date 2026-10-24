# -*- coding: utf-8 -*-
import io

p = 'D:/AGI/Q_A/AI0001/Q_A/Solution/h.cpp/SolutionArchive.cpp'
raw = open(p, 'rb').read()
has_bom = raw[:3] == b'\xef\xbb\xbf'
t = raw[3:].decode('utf-8') if has_bom else raw.decode('utf-8')
BS = chr(92)

# 1) signature + ctx-hint fast path
old = '''		// 从 EES 读意向性对象：域必须是 3 元 {语境SI, 对象SI, EES}。
		// 对象所在语境未知时遍历 EES 的 SubEES 列表逐个试读（不存在的语境/项
		// 会抛异常，被捕获后继续下一个）。
		bool ReadObjectFromEES(Element& EES, unsigned int SIUInt, Element& Object)
		{'''
new = '''		// 从 EES 读意向性对象：域必须是 3 元 {语境SI, 对象SI, EES}。
		// CtxHint 为语境 SI 缓存：已知时直接读（不遍历 EES，避免读取成功后
		// EES 索引被重排导致 SubEES 视图失效）；未知（UINT_MAX）时遍历
		// SubEES 列表逐个试读，成功后写回 CtxHint。
		bool ReadObjectFromEES(Element& EES, unsigned int SIUInt, Element& Object,
			unsigned int& CtxHint)
		{'''
assert old in t, 'sig anchor'
t = t.replace(old, new, 1)

# 2) fast path before traversal
old2 = '''			bool Ok = false;
			Element& SubEESList = GetEleOrder(EES, EESSubEES);'''
new2 = '''			bool Ok = false;

			// 已知语境：直接 3 元读。
			if (CtxHint != UINT_MAX) {
				Element CU, CtxSI;
				NewUIntElementFunction(EmptyElement, CU);
				GetUIntElement(CU) = CtxHint;
				UIntToSuperIndexFunction(CU, CtxSI);
				ReleaseElementFunction(EmptyElement, CU);
				try {
					GetEleOrder(ParaOrder, 0) |= CtxSI;
					GetEleOrder(ParaOrder, 1) |= ObjSI;
					GetEleOrder(ParaOrder, 2) |= EES;
					ReadElementEnvironmentSearcherFunction(ParaOrder, Object);
					Ok = !NullElementSetTest(Object, NullElementSet) &&
						GetEleOrderSize(Object) > 0;
				}
				catch (...) {
					Ok = false;
				}
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 1));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 2));
				ReleaseElementFunction(EmptyElement, CtxSI);
				if (Ok) {
					ReleaseElementFunction(EmptyElement, ParaOrder);
					ReleaseElementFunction(EmptyElement, ObjSI);
					return true;
				}
			}

			Element& SubEESList = GetEleOrder(EES, EESSubEES);'''
assert old2 in t, 'fastpath anchor'
t = t.replace(old2, new2, 1)

# 3) on success in traversal, write back CtxHint
old3 = '''						Ok = !NullElementSetTest(Object, NullElementSet) &&
							GetEleOrderSize(Object) > 0;
					}
					catch (...) {
						Ok = false;
					}'''
new3 = '''						Ok = !NullElementSetTest(Object, NullElementSet) &&
							GetEleOrderSize(Object) > 0;
						if (Ok) {
							unsigned int CtxVal = 0;
							try {
								Element CU;
								NewUIntElementFunction(EmptyElement, CU);
								SuperIndexToUIntFunction(CtxSI, CU);
								CtxVal = GetUIntElement(CU);
								ReleaseElementFunction(EmptyElement, CU);
							}
							catch (...) {
							}
							CtxHint = CtxVal;
						}
					}
					catch (...) {
						Ok = false;
					}'''
assert old3 in t, 'writeback anchor'
t = t.replace(old3, new3, 1)

# 4) update all call sites in SolutionArchiveRead
t = t.replace('if (!ReadObjectFromEES(EES, ArchiveSI, Archive)) {',
              'unsigned int CtxHint = UINT_MAX;\n\t\tif (!ReadObjectFromEES(EES, ArchiveSI, Archive, CtxHint)) {', 1)
t = t.replace('if (!ReadObjectFromEES(EES, InfoSI, Info)) {',
              'if (!ReadObjectFromEES(EES, InfoSI, Info, CtxHint)) {', 1)
t = t.replace('if (!ReadObjectFromEES(EES, MapSI, MapObj)) {',
              'if (!ReadObjectFromEES(EES, MapSI, MapObj, CtxHint)) {', 1)
t = t.replace('if (!ReadObjectFromEES(EES, MISI[i], Obj)) {',
              'if (!ReadObjectFromEES(EES, MISI[i], Obj, CtxHint)) {', 1)
t = t.replace('if (!ReadObjectFromEES(EES, PrmSI[i], Obj)) {',
              'if (!ReadObjectFromEES(EES, PrmSI[i], Obj, CtxHint)) {', 1)

open(p, 'wb').write((b'\xef\xbb\xbf' if has_bom else b'') + t.encode('utf-8'))
print('ctx hint implemented')
