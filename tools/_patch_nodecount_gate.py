# -*- coding: utf-8 -*-
import io

p = 'D:/AGI/Q_A/AI0001/Q_A/Service_Base/h.cpp/ServiceEngine.cpp'
raw = open(p, 'rb').read()
has_bom = raw[:3] == b'\xef\xbb\xbf'
t = raw[3:].decode('utf-8') if has_bom else raw.decode('utf-8')
BS = chr(92)

# Add node-count validation helper + gate both archive channels.
anchor = '''		auto LoadPlanSLM = [&](const char* Name, unsigned int PlanIndex,
			Element& SLM) -> bool {
			NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);'''
assert anchor in t, 'lambda anchor'

new_anchor = '''		// SLM 节点数（archive 往返完整性校验：节点为 0 视为加载失败）。
		auto PlanNodeCount = [&](Element& SLM) -> unsigned int {
			using namespace SolutionLanguageExplainManager_Struct;
			using namespace SolutionLanguageNodeOrder_Struct;
			try {
				Element& FM = GetEleOrder(SLM, SL_FirstMap);
				if (!ElementOrderSetTest(FM, ElementOrderSet) ||
					GetEleOrderSize(FM) <= SLNO_Parameter) {
					return 0;
				}
				Element& Prm = GetEleOrder(FM, SLNO_Parameter);
				if (!ElementOrderSetTest(Prm, ElementOrderSet) ||
					GetEleOrderSize(Prm) <= SLNO_End) {
					return 0;
				}
				return GetUIntElement(GetEleOrder(Prm, SLNO_End));
			}
			catch (...) {
				return 0;
			}
		};

		auto LoadPlanSLM = [&](const char* Name, unsigned int PlanIndex,
			Element& SLM) -> bool {
			NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);'''

t = t.replace(anchor, new_anchor, 1)

# Gate EES channel: verify node count
old_ees = '''				if (SolutionArchiveRead(SvcEES, SvcISIOffset,
					SvcArchiveBase + PlanIndex, SLM)) {
					{
						using namespace SolutionLanguageExplainManager_Struct;
						using namespace SolutionLanguageNodeOrder_Struct;
						unsigned int NEnd = 0, PEnd = 0;
						try {
							Element& FM = GetEleOrder(SLM, SL_FirstMap);
							if (GetEleOrderSize(FM) > SLNO_Parameter)
								NEnd = GetUIntElement(GetEleOrder(GetEleOrder(FM, SLNO_Parameter), SLNO_End));
							Element& MP = GetEleOrder(SLM, SL_MapParameter);
							PEnd = GetEleOrderSize(MP);
						} catch (...) {}
						fprintf(stderr, "[PLAN] %s nodes=%u paramslots=%u\\n", Name, NEnd, PEnd);
						fflush(stderr);
					}
					fprintf(stderr, "[PLAN] %s loaded from KRS archive\\n", Name);
					fflush(stderr);
					return true;
				}'''
new_ees = '''				if (SolutionArchiveRead(SvcEES, SvcISIOffset,
					SvcArchiveBase + PlanIndex, SLM) &&
					PlanNodeCount(SLM) > 0) {
					fprintf(stderr, "[PLAN] %s loaded from KRS archive nodes=%u\\n",
						Name, PlanNodeCount(SLM));
					fflush(stderr);
					return true;
				}'''
assert old_ees in t, 'ees gate anchor'
t = t.replace(old_ees, new_ees, 1)

# Gate folder channel
old_folder = '''				if (SolutionArchiveReadFromFolder("..\\\\..\\\\KRS\\\\Service_KRS\\\\",
					SvcISIOffset, SvcArchiveBase + PlanIndex, SLM)) {
					fprintf(stderr, "[PLAN] %s loaded from KRS folder\\n", Name);
					fflush(stderr);
					return true;
				}'''
new_folder = '''				if (SolutionArchiveReadFromFolder("..\\\\..\\\\KRS\\\\Service_KRS\\\\",
					SvcISIOffset, SvcArchiveBase + PlanIndex, SLM) &&
					PlanNodeCount(SLM) > 0) {
					fprintf(stderr, "[PLAN] %s loaded from KRS folder nodes=%u\\n",
						Name, PlanNodeCount(SLM));
					fflush(stderr);
					return true;
				}'''
assert old_folder in t, 'folder gate anchor'
t = t.replace(old_folder, new_folder, 1)

open(p, 'wb').write((b'\xef\xbb\xbf' if has_bom else b'') + t.encode('utf-8'))
print('node-count gate added')
