# -*- coding: utf-8 -*-
# W2 路由表化补丁：Service.cpp/.h/ServiceEngine.cpp/ServiceDaemon.cpp/
# ServiceInspireLoop.lan/.pi/SolutionBootstrap.cpp
import io, sys

ROOT = r"D:/AGI/Q_A/AI0001/Q_A"

def load(p):
    with io.open(p, 'r', encoding='utf-8-sig', newline='') as f:
        return f.read().replace(chr(13)+chr(10), chr(10))

def save(p, txt):
    txt = txt.replace(chr(10), chr(13)+chr(10))
    with io.open(p, 'w', encoding='utf-8-sig', newline='') as f:
        f.write(txt)

# ---------- Service.h ----------
p = ROOT + "/Service_Base/h.cpp/Service.h"
t = load(p)
anchor = """	// ServiceEnginePrepare：Domain = {Environment, 输出专用引擎(可空)}；"""
add = """	// ===== 服务路由表（数据驱动 op→处理方案分派）=====
	// 持久层：Service_KRS 对象 524335（档案带末槽），CannedData =
	//   [u32 N][{u32 名长(含NUL)}{op名}{u32 档案SI}{u32 标志(bit0=写)}]×N。
	// 内存路由表元素 = Order[N+2] × Order[3]{键名流, SLM, 标志 UInt}：
	//   [0] 合成 "ServiceLoop"（BuildKeyed pair0＝最后构建的循环键），
	//   [末] 合成 "ServiceDefault" 兜底键；中间为表条目。

	struct ServiceRouteEntry {
		std::string Op;
		unsigned int ArchiveSI;
		unsigned int Flags;
	};

	// 读路由表对象文件 → 条目序（只解析不写回，写路径属工坊职责）。
	bool ServiceRouteEntriesRead(std::vector<ServiceRouteEntry>& Out);

	// ServiceRouteLoad {EES} → 路由表元素 Order×{名,SLM,标志}。
	// 装填一次入 SvcRoutes 语境槽；工坊追加条目后重跑本映射即热更新。
	bool ServiceRouteLoadFunction(Element& Domain, Element& Range);

	// ServiceRouteFilter {路由表, WriteBusy} → op 名流（逗号分隔 allow 名单）。
	// 仅含可认领项；WriteBusy 真时剔除写类条目（写请求留在目录排队）。
	bool ServiceRouteFilterFunction(Element& Domain, Element& Range);

	// ServiceRouteMatch {请求包, 路由表} → 键名流。
	// 命中返回 op 名（挂起节点 MapInformation 键），未命中 "ServiceDefault"。
	bool ServiceRouteMatchFunction(Element& Domain, Element& Range);

	// ServiceRouteDomain {BCR, 路由表, Engine, ACM, [WriteBusy]} →
	// BuildKeyed 域 Order{BCR, 键,SLM ×N, Engine, ACM}（纯元素拼装）。
	bool ServiceRouteDomainFunction(Element& Domain, Element& Range);

""" + anchor
assert anchor in t
t = t.replace(anchor, add, 1)
# <string>/<vector> 头
if '#include<string>' not in t:
    t = t.replace('#include"ServiceIntentionalitySuperIndex.h"',
                  '#include"ServiceIntentionalitySuperIndex.h"\n#include<string>\n#include<vector>', 1)
# extern 声明追加
dexp = '	__declspec(dllexport) extern Q_A::Map ServiceInspectMachine;'
assert dexp in t
t = t.replace(dexp, dexp + """
	__declspec(dllexport) extern Q_A::Map ServiceRouteLoad;
	__declspec(dllexport) extern Q_A::Map ServiceRouteFilter;
	__declspec(dllexport) extern Q_A::Map ServiceRouteMatch;
	__declspec(dllexport) extern Q_A::Map ServiceRouteDomain;""", 1)
save(p, t)
print("Service.h ok")

# ---------- Service.cpp ----------
p = ROOT + "/Service_Base/h.cpp/Service.cpp"
t = load(p)

# include
inc_anchor = '#include"KRS_Base/h.cpp/All_KRS_Base.h"'
assert inc_anchor in t
t = t.replace(inc_anchor, inc_anchor + '\n#include"ServiceObjectIO.h"\n#include"Solution/h.cpp/All_Solution.h"', 1)

# 函数体插入：命名空间收尾 "\n}\nextern \"C\" {" 前
tail_anchor = '\n}\nextern "C" {'
assert tail_anchor in t
body = '''
	// ===== 服务路由表 =====
	constexpr unsigned int SvcRouteFlagWrite = 1;
	constexpr unsigned int SvcRouteFlagInfra = 2;

	// 档案 SI 段 → 库文件夹（直读通道，同 Prepare 侧 LoadPlanSLM 约定）。
	inline const char* SvcRouteLibFolder(unsigned int ArchiveSI)
	{
		switch (ArchiveSI & 0xFFFF0000) {
		case 0x20000: return "..\\\\..\\\\KRS\\\\Bootstrap_KRS\\\\";
		case 0x70000: return "..\\\\..\\\\KRS\\\\Constant_KRS\\\\";
		case 0x90000: return "..\\\\..\\\\KRS\\\\Context_KRS\\\\";
		case 0xA0000: return "..\\\\..\\\\KRS\\\\Workshop_KRS\\\\";
		}
		return "..\\\\..\\\\KRS\\\\Service_KRS\\\\";
	}

	bool ServiceRouteEntriesRead(std::vector<ServiceRouteEntry>& Out)
	{
		Element Obj;
		if (!SvcObjIO::ReadObjectFile("..\\\\..\\\\KRS\\\\Service_KRS\\\\524335.txt",
			Obj)) {
			return false;
		}
		Element Mat;
		ZeroElementFunction(EmptyElement, Mat);
		bool Found = SvcObjIO::ObjectReadSlot(Obj,
			ServiceIntentionalitySuperIndex::ISIOffset +
				ServiceIntentionalitySuperIndex::CannedData, Mat);
		ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		if (!Found || Mat.KeySpace == nullptr ||
			Mat.Size < sizeof(unsigned int)) {
			ZeroElementFunction(EmptyElement, Mat);
			return false;
		}
		char* Cur = Mat.KeySpace;
		char* End = Mat.KeySpace + Mat.Size;
		unsigned int N = *(unsigned int*)Cur; Cur += 4;
		for (unsigned int midI = 0; midI < N && Cur < End; midI++) {
			if (Cur + 4 > End) break;
			unsigned int NL = *(unsigned int*)Cur; Cur += 4;
			if (Cur + NL + 8 > End) break;
			ServiceRouteEntry E;
			E.Op.assign(Cur, NL);
			while (!E.Op.empty() && E.Op.back() == '\\0') E.Op.pop_back();
			Cur += NL;
			E.ArchiveSI = *(unsigned int*)Cur; Cur += 4;
			E.Flags = *(unsigned int*)Cur; Cur += 4;
			Out.push_back(E);
		}
		ReleaseElementFunction(EmptyElement, Mat);
		return true;
	}

	// 物化路由条目 SLM：档案直读（段→文件夹），读不到即弃条。
	static bool SvcRouteLoadSLM(unsigned int ArchiveSI, Element& SLM)
	{
		try {
			if (SolutionArchiveReadFromFolder(
				SvcRouteLibFolder(ArchiveSI), ArchiveSI & 0xFFFF0000,
				ArchiveSI, SLM)) {
				return true;
			}
		}
		catch (...) {
		}
		return false;
	}

	// 向路由序追加一项 {名, SLM, 标志}：定长序不可长，整体重建扩容。
	static void SvcRouteAppend(Element& Routes, const char* Name,
		Element& SLM, unsigned int Flags)
	{
		unsigned int OldSize = ElementOrderSetTest(Routes, ElementOrderSet) ?
			GetEleOrderSize(Routes) : 0;
		Element U;
		MakeUInt(OldSize + 1, U);
		Element NewOrder;
		UIntNewElementOrderFunction(U, NewOrder);
		ReleaseElementFunction(EmptyElement, U);
		for (unsigned int midI = 0; midI < OldSize; midI++) {
			GetEleOrder(NewOrder, midI) &= GetEleOrder(Routes, midI);
			ZeroElementFunction(EmptyElement, GetEleOrder(Routes, midI));
		}
		Routes &= NewOrder;

		Element Entry;
		MakeUInt(3, U);
		UIntNewElementOrderFunction(U, Entry);
		ReleaseElementFunction(EmptyElement, U);
		Element NameEl;
		MakeBytes(Name, (unsigned int)strlen(Name) + 1, NameEl);
		GetEleOrder(Entry, 0) &= NameEl;
		GetEleOrder(Entry, 1) &= SLM;
		Element FlagEl;
		MakeUInt(Flags, FlagEl);
		GetEleOrder(Entry, 2) &= FlagEl;
		GetEleOrder(Routes, OldSize) &= Entry;
	}

	bool ServiceRouteLoadFunction(Element& Domain, Element& Range)
	{
		(void)Domain;
		ZeroElementFunction(EmptyElement, Range);
		Element U0;
		MakeUInt(0, U0);
		UIntNewElementOrderFunction(U0, Range);
		ReleaseElementFunction(EmptyElement, U0);

		// 首项固定 ServiceLoop（pair0，BuildKeyed 最后构建）。
		{
			Element SLM;
			NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
			if (SvcRouteLoadSLM(0x80000 + 40, SLM)) {
				SvcRouteAppend(Range, "ServiceLoop", SLM, SvcRouteFlagInfra);
			}
			else {
				ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
			}
		}
		std::vector<ServiceRouteEntry> Entries;
		ServiceRouteEntriesRead(Entries);
		for (auto& E : Entries) {
			Element SLM;
			NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
			if (SvcRouteLoadSLM(E.ArchiveSI, SLM)) {
				SvcRouteAppend(Range, E.Op.c_str(), SLM, E.Flags);
			}
			else {
				ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
				fprintf(stderr, "[ROUTE] skip %s (archive %u unreadable)\\n",
					E.Op.c_str(), E.ArchiveSI);
			}
		}
		// 末项固定 ServiceDefault（未知 op 兜底）。
		{
			Element SLM;
			NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
			if (SvcRouteLoadSLM(0x80000 + 43, SLM)) {
				SvcRouteAppend(Range, "ServiceDefault", SLM, SvcRouteFlagInfra);
			}
			else {
				ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
			}
		}
		return true;
	}

	bool ServiceRouteFilterFunction(Element& Domain, Element& Range)
	{
		Element& Routes = GetEleOrder(Domain, 0);
		Element& Busy = GetEleOrder(Domain, 1);
		bool WriteBusy = Busy.KeySpace != nullptr &&
			Busy.Size == sizeof(unsigned char) && GetBoolElement(Busy);

		std::string List;
		if (ElementOrderSetTest(Routes, ElementOrderSet)) {
			for (unsigned int midI = 0; midI < GetEleOrderSize(Routes); midI++) {
				Element& E = GetEleOrder(Routes, midI);
				if (!ElementOrderSetTest(E, ElementOrderSet) ||
					GetEleOrderSize(E) < 3) {
					continue;
				}
				Element& F = GetEleOrder(E, 2);
				unsigned int Flags = F.Size == sizeof(unsigned int) ?
					GetUIntElement(F) : 0;
				if (Flags & SvcRouteFlagInfra) continue;
				if (WriteBusy && (Flags & SvcRouteFlagWrite)) continue;
				Element& Nm = GetEleOrder(E, 0);
				if (Nm.KeySpace == nullptr || Nm.Size == 0) continue;
				std::string EntryOp(Nm.KeySpace, Nm.Size);
				while (!EntryOp.empty() && EntryOp.back() == '\\0')
					EntryOp.pop_back();
				if (EntryOp.empty()) continue;
				if (!List.empty()) List += ',';
				List += EntryOp;
			}
		}
		// 空过滤语义=不过滤（见 ClaimRequestFileFiltered），必须给哨兵。
		if (List.empty()) List = "service.__none__";
		MakeBytes(List.c_str(), (unsigned int)List.size() + 1, Range);
		return true;
	}

	bool ServiceRouteMatchFunction(Element& Domain, Element& Range)
	{
		Element OpValue;
		ZeroElementFunction(EmptyElement, OpValue);
		std::string OpField = "op";
		ExtractField(GetEleOrder(Domain, 0), OpField, OpValue);
		std::string Op;
		if (OpValue.KeySpace != nullptr && OpValue.Size > 0) {
			Op.assign(OpValue.KeySpace, OpValue.Size);
			while (!Op.empty() && Op.back() == '\\0') Op.pop_back();
		}
		ReleaseElementFunction(EmptyElement, OpValue);

		Element& Routes = GetEleOrder(Domain, 1);
		std::string Hit = "ServiceDefault";
		if (ElementOrderSetTest(Routes, ElementOrderSet) && !Op.empty()) {
			for (unsigned int midI = 0; midI < GetEleOrderSize(Routes); midI++) {
				Element& E = GetEleOrder(Routes, midI);
				if (!ElementOrderSetTest(E, ElementOrderSet) ||
					GetEleOrderSize(E) < 3) {
					continue;
				}
				Element& F = GetEleOrder(E, 2);
				unsigned int Flags = F.Size == sizeof(unsigned int) ?
					GetUIntElement(F) : 0;
				if (Flags & SvcRouteFlagInfra) continue;
				Element& Nm = GetEleOrder(E, 0);
				if (Nm.KeySpace == nullptr || Nm.Size == 0) continue;
				std::string EntryOp(Nm.KeySpace, Nm.Size);
				while (!EntryOp.empty() && EntryOp.back() == '\\0')
					EntryOp.pop_back();
				if (EntryOp == Op) { Hit = EntryOp; break; }
			}
		}
		MakeBytes(Hit.c_str(), (unsigned int)Hit.size() + 1, Range);
		return true;
	}

	bool ServiceRouteDomainFunction(Element& Domain, Element& Range)
	{
		Element& Routes = GetEleOrder(Domain, 1);
		unsigned int N = ElementOrderSetTest(Routes, ElementOrderSet) ?
			GetEleOrderSize(Routes) : 0;
		Element U;
		MakeUInt(1 + N * 2 + 2, U);
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);
		GetEleOrder(Range, 0) |= GetEleOrder(Domain, 0);
		for (unsigned int midI = 0; midI < N; midI++) {
			Element& E = GetEleOrder(Routes, midI);
			if (!ElementOrderSetTest(E, ElementOrderSet) ||
				GetEleOrderSize(E) < 2) {
				continue;
			}
			GetEleOrder(Range, 1 + midI * 2) |= GetEleOrder(E, 0);
			GetEleOrder(Range, 2 + midI * 2) |= GetEleOrder(E, 1);
		}
		GetEleOrder(Range, 1 + N * 2) |= GetEleOrder(Domain, 2);
		GetEleOrder(Range, 2 + N * 2) |= GetEleOrder(Domain, 3);
		return true;
	}
'''
t = t.replace(tail_anchor, body + tail_anchor, 1)

# 导出表
exp_anchor = '''	__declspec(dllexport) Q_A::Map ServiceInspectMachine(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::ServiceInspectMachineFunction);
}'''
assert exp_anchor in t
t = t.replace(exp_anchor, '''	__declspec(dllexport) Q_A::Map ServiceInspectMachine(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::ServiceInspectMachineFunction);
	__declspec(dllexport) Q_A::Map ServiceRouteLoad(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::ServiceRouteLoadFunction);
	__declspec(dllexport) Q_A::Map ServiceRouteFilter(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ServiceRouteFilterFunction);
	__declspec(dllexport) Q_A::Map ServiceRouteMatch(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::ServiceRouteMatchFunction);
	__declspec(dllexport) Q_A::Map ServiceRouteDomain(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::ServiceRouteDomainFunction);
}''', 1)
save(p, t)
print("Service.cpp ok")

# ---------- ServiceEngine.cpp ----------
p = ROOT + "/Service_Base/h.cpp/ServiceEngine.cpp"
t = load(p)
# PMapTable += 4
pm = '		{ "ServiceInspectMachine", &ServiceInspectMachine },\n'
assert pm in t
t = t.replace(pm, pm + '''		{ "ServiceRouteLoad", &ServiceRouteLoad },
		{ "ServiceRouteFilter", &ServiceRouteFilter },
		{ "ServiceRouteMatch", &ServiceRouteMatch },
		{ "ServiceRouteDomain", &ServiceRouteDomain },
''', 1)
# SvcSlotKeys += 新槽
sk_anchor = '"PayPkg", "RespOrder", "Done", "Exited" };'
assert sk_anchor in t
t = t.replace(sk_anchor, '''"PayPkg", "RespOrder", "Done", "Exited",
			"SvcRoutes", "RouteKey", "BKDom", "WriteBusy", "SvcOpFilter" };''', 1)
save(p, t)
print("ServiceEngine.cpp ok (pmap+slotkeys)")

# ---------- ServiceInspireLoop.lan ----------
p = ROOT + "/KRS/Data/KRS_Solution/ServiceInspireLoop.lan"
save(p, '''{
}
{
	ServiceRouteFilter
	( SvcRoutes WriteBusy )
	SvcOpFilter
	Tractable

	ServiceRequestNext
	( SvcDir SvcTimeout SvcOpFilter )
	SvcNext
	TraUntractable

	ServiceOrderItem
	( SvcNext Zero )
	SvcFound
	TraUntractable

	ServiceOrderItem
	( SvcNext One )
	SvcPackage
	TraUntractable

	ServiceRouteMatch
	( SvcPackage SvcRoutes )
	RouteKey
	TraUntractable

	BootstrapPostIf
	( Engine SvcFound RouteKey )
	P1
	TraUntractable

	BootstrapPostIf
	( Engine TrueVal SvcLoopKey )
	P2
	TraUntractable

	BootstrapCatchInspire
	( Engine BSDM )
	BCR
	TraUntractable

	ServiceRouteDomain
	( BCR SvcRoutes Engine ACM WriteBusy )
	BKDom
	TraUntractable

	BootstrapBuildKeyedSolution
	BKDom
	Produced
	TraUntractable
}
''')
print("ServiceInspireLoop.lan ok")

# ---------- ServiceInspireLoop.pi ----------
p = ROOT + "/KRS/Data/KRS_Solution/ServiceInspireLoop.pi"
save(p, '''Engine SuperIndex 2 Unlimited Common
BSDM SuperIndex 1 Unlimited Common
ACM SuperIndex 3 Unlimited Common
SvcDir SuperIndex 164170 Unlimited Common
SvcTimeout SuperIndex 164171 Unlimited Common
Zero SuperIndex 164173 Unlimited Common
One SuperIndex 164174 Unlimited Common
TrueVal SuperIndex 164179 Unlimited Common
SvcLoopKey SuperIndex 164140 Unlimited Common
SvcRoutes String SvcRoutes Unlimited Common
WriteBusy String WriteBusy Unlimited Common
SvcOpFilter String SvcOpFilter Unlimited Common
SvcNext String SvcNext Unlimited Common
SvcFound String SvcFound Unlimited Common
SvcPackage String SvcPackage Unlimited Common
RouteKey String RouteKey Unlimited Common
P1 String P1S Unlimited Common
P2 String P2S Unlimited Common
BCR String BCR Unlimited Common
BKDom String BKDom Unlimited Common
Produced String Produced Unlimited Common
''')
print("ServiceInspireLoop.pi ok")

# ---------- SolutionBootstrap.cpp: BuildKeyed 单序解包守卫 ----------
p = ROOT + "/Bootstrap_Base/h.cpp/SolutionBootstrap.cpp"
t = load(p)
anchor = '''	bool BootstrapBuildKeyedSolutionFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);'''
assert anchor in t
t = t.replace(anchor, '''	bool BootstrapBuildKeyedSolutionFunction(Element& Domain, Element& Range)
	{
		// 单序包装域：脚本以单一序元素传整体域（RouteDomain 组装的
		// {BCR, 键,SLM ×N, Engine, ACM}）时解包一层。常规多参域
		// 恒 >=5 元素且 [0]=BCR 非裸序，不会误判。
		if (GetEleOrderSize(Domain) == 1 &&
			ElementOrderSetTest(GetEleOrder(Domain, 0), ElementOrderSet) &&
			GetEleOrderSize(GetEleOrder(Domain, 0)) >= 5) {
			return BootstrapBuildKeyedSolutionFunction(
				GetEleOrder(Domain, 0), Range);
		}
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);''', 1)
save(p, t)
print("SolutionBootstrap.cpp ok")

# ---------- ServiceDaemon.cpp: deny 名单由路由表生成 ----------
p = ROOT + "/Service_Base/h.cpp/ServiceDaemon.cpp"
t = load(p)
old_deny = '''			const char* HostDeny =
				"!service.ping,service.echo,service.shutdown,"
				"service.inspect.qflow,service.inspect.machine";
			MakeBytesE(HostDeny, (unsigned int)strlen(HostDeny) + 1, FilterC);'''
assert old_deny in t
t = t.replace(old_deny, '''			// deny 名单由路由表条目生成——引擎认领哪些 op，宿主就
			// 避开哪些，单源防双轨漂移。路由表读不到时回退硬编码。
			std::string DenyStr = "!";
			{
				std::vector<ServiceRouteEntry> Rt;
				if (ServiceRouteEntriesRead(Rt)) {
					bool First = true;
					for (auto& RE : Rt) {
						if (!First) DenyStr += ',';
						DenyStr += RE.Op;
						First = false;
					}
				}
				else {
					DenyStr += "service.ping,service.echo,service.shutdown,"
						"service.inspect.qflow,service.inspect.machine";
				}
			}
			MakeBytesE(DenyStr.c_str(), (unsigned int)DenyStr.size() + 1, FilterC);''', 1)
save(p, t)
print("ServiceDaemon.cpp ok")
print("ALL DONE")
