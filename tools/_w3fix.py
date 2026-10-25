# -*- coding: utf-8 -*-
import sys
BS = chr(92)

def sub(path, old, new, count=1):
    d = open(path, 'rb').read().decode('utf-8')
    assert old in d, 'MISSING in %s: %r' % (path, old[:60])
    d = d.replace(old, new, count)
    open(path, 'wb').write(d.encode('utf-8'))
    print(path, ':', old.strip()[:50], '-> ok')

W = 'Workshop_Base/h.cpp/Workshop.cpp'
S = 'Service_Base/h.cpp/ServiceDaemon.cpp'

# ---- 1) ServiceDaemon.cpp: SvcWsCopy Map + Ops 扩到 10 ----
sub(S,
'''	// 宿主能力表：域末传给插件写原语的 Map 元素序（WSOP_* 索引与
	// Workshop_Base WsDetail 约定一致）。元素 KeySpace 直持宿主 Map 地址——
	// 插件侧经 GetMapElement 调回宿主函数，使元素分配/释放全部发生在宿主
	// CRT 堆内（直接调 EES/对象函数会因跨模块堆混用在写路径上腐化）。
	Element& SvcWsOps()''',
'''	// 宿主侧深拷贝能力：插件经此在宿主 CRT 堆内复制元素，
	// 使转移进宿主对象（PutIntentionalityObject &=）的材质归宿主所有。
	bool SvcWsCopyFunction(Element& Domain, Element& Range)
	{
		CopyElementFunction(Domain, Range);
		return true;
	}
	Map SvcWsCopy(&NullElementSet, &NullElementSet, SvcWsCopyFunction);

	// 宿主能力表：域末传给插件写原语的 Map 元素序（WSOP_* 索引与
	// Workshop_Base WsDetail 约定一致）。元素 KeySpace 直持宿主 Map 地址——
	// 插件侧经 GetMapElement 调回宿主函数，使元素分配/释放全部发生在宿主
	// CRT 堆内（直接调 EES/对象函数会因跨模块堆混用在写路径上腐化）。
	Element& SvcWsOps()''')

sub(S,
'''		static const Map* M[9] = {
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
		MakeUIntE(9, U);''',
'''		static const Map* M[10] = {
			&ReadElementEnvironmentSearcher,      // 0 READ
			&LoginElementEnvironmentSearcher,     // 1 LOGIN
			&PutElementEnvironmentSearcher,       // 2 PUT
			&GetElementEnvironmentSearcher,       // 3 GET
			&LogoutElementEnvironmentSearcher,    // 4 LOGOUT
			&NewIntentionalityObject,             // 5 NEWOBJ
			&ReleaseIntentionalityObject,         // 6 RELOBJ
			&AddIntentionalityObject,             // 7 ADD
			&PutIntentionalityObject,             // 8 PUTMAT
			&SvcWsCopy                            // 9 COPY
		};
		Element U;
		MakeUIntE(10, U);''')

sub(S, '		for (unsigned int I = 0; I < 9; I++) {',
       '		for (unsigned int I = 0; I < 10; I++) {')

# ---- 2) Workshop.cpp: WSOP_COPY 常量 ----
sub(W, 'constexpr unsigned int WSOP_PUTMAT  = 8;',
       'constexpr unsigned int WSOP_PUTMAT  = 8;\n\t\tconstexpr unsigned int WSOP_COPY    = 9;')

# ---- 3) WsObjectPut: OldObject 外壳清零（宿主 RELOBJ 后外壳仍持宿主指针）----
sub(W,
'''			WSOP(Ops, WSOP_RELOBJ).MapActive(EmptyElement, OldObject);
			fprintf(stderr, "[WSP] rel done\\n"); fflush(stderr);''',
'''			WSOP(Ops, WSOP_RELOBJ).MapActive(EmptyElement, OldObject);
			ZeroElementFunction(EmptyElement, OldObject);	// 外壳为宿主堆，RELOBJ 后禁 DLL 析构
			fprintf(stderr, "[WSP] rel done\\n"); fflush(stderr);''')

# ---- 4) WsObjectPut: 材质副本改宿主侧深拷贝 ----
sub(W, '			CopyElementFunction(GetEleOrder(Pair, 1), GetEleOrder(ParaPair, 1));',
       '			WSOP(Ops, WSOP_COPY).MapActive(GetEleOrder(Pair, 1), GetEleOrder(ParaPair, 1));')

# ---- 5) WsISMLogout: IntentionalityObject 外壳清零 ----
sub(W,
'''				WSOP(Ops, WSOP_RELOBJ).MapActive(EmptyElement, IntentionalityObject);''',
'''				WSOP(Ops, WSOP_RELOBJ).MapActive(EmptyElement, IntentionalityObject);
				ZeroElementFunction(EmptyElement, IntentionalityObject);	// 外壳为宿主堆''')

# ---- 6) WsObjectReplaceCannedData: Material 改宿主侧拷贝（&= 会把 DLL 堆转移进宿主对象）----
sub(W,
'''			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) &= Material;
			WSOP(Ops, WSOP_PUTMAT).MapActive(ParaPair, Object);''',
'''			GetEleOrder(ParaPair, 0) |= UIntElement;
			WSOP(Ops, WSOP_COPY).MapActive(Material, GetEleOrder(ParaPair, 1));
			WSOP(Ops, WSOP_PUTMAT).MapActive(ParaPair, Object);''')

# ---- 7) WsWriteObjectFile: 删除悬空 Address（析构 delete[] c_str()）----
sub(W,
'''			Element Address;
			Address.Size = (unsigned int)Path.size() + 1;
			Address.KeySpace = (char*)Path.c_str();

			Element Fstream;''',
'''			Element Fstream;''')

print('ALL DONE')
