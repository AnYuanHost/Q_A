# -*- coding: utf-8 -*-
import io

p = 'D:/AGI/Q_A/AI0001/Q_A/Service_Base/h.cpp/ServiceEngine.cpp'
raw = open(p, 'rb').read()
has_bom = raw[:3] == b'\xef\xbb\xbf'
t = raw[3:].decode('utf-8') if has_bom else raw.decode('utf-8')

# 1) Insert archive-preferring loader right after SvcKeyNames registration block
anchor = '''		// SI-keyed constant items referenced by .pi "SuperIndex <SI>" leaves.'''
assert anchor in t, 'const anchor missing'

loader = '''		// 方案 SLM 加载：优先从知识库超索引字典的 Solution Archive 读取
		// （ServiceKRSData 生成的 7 个方案对象组，档案 SI = ISIOffset+40+i），
		// 读不到时回落 .lan/.pi 文件编译。
		constexpr unsigned int SvcISIOffset = 524288;
		constexpr unsigned int SvcArchiveBase = SvcISIOffset + 40;
		Element& SvcEES = GetEleOrder(Environment, Environment::EES);
		auto LoadPlanSLM = [&](const char* Name, unsigned int PlanIndex,
			Element& SLM) -> bool {
			NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
			try {
				if (SolutionArchiveRead(SvcEES, SvcISIOffset,
					SvcArchiveBase + PlanIndex, SLM)) {
					fprintf(stderr, "[PLAN] %s loaded from KRS archive\\n", Name);
					fflush(stderr);
					return true;
				}
			}
			catch (...) {
			}
			fprintf(stderr, "[PLAN] %s archive miss; compile from files\\n", Name);
			fflush(stderr);
			ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM);

			std::string LanPath = "..\\\\..\\\\KRS\\\\Data\\\\KRS_Solution\\\\";
			std::string PiPath = LanPath;
			LanPath += Name; LanPath += ".lan";
			PiPath += Name; PiPath += ".pi";
			try {
				return ServiceEngine::CompileSolutionSLM(
					LanPath.c_str(), PiPath.c_str(), SLM);
			}
			catch (...) {
				return false;
			}
		};

'''

t = t.replace(anchor, loader + anchor, 1)

# 2) Sub-solution loop: use LoadPlanSLM (PlanIndex = midK + 1)
old_sub = '''			const char* SubNames[6] = {
				"ServicePing", "ServiceEcho", "ServiceDefault", "ServiceShutdown",
				"ServiceInspectQFlow", "ServiceInspectMachine" };
			for (unsigned int midK = 0; midK < 6; midK++) {
				std::string LanPath = "..\\\\..\\\\KRS\\\\Data\\\\KRS_Solution\\\\";
				std::string PiPath = LanPath;
				LanPath += SubNames[midK]; LanPath += ".lan";
				PiPath += SubNames[midK]; PiPath += ".pi";
				Element SubSLM;
				bool SubOk = false;
				try {
					SubOk = ServiceEngine::CompileSolutionSLM(
						LanPath.c_str(), PiPath.c_str(), SubSLM);
				}
				catch (...) {
					SubOk = false;
				}
				if (SubOk) {
					PutSvcItem(164151 + midK, SubSLM, true);
				}
				else {
					ReleaseElementFunction(EmptyElement, SubSLM);
				}
			}'''
new_sub = '''			const char* SubNames[6] = {
				"ServicePing", "ServiceEcho", "ServiceDefault", "ServiceShutdown",
				"ServiceInspectQFlow", "ServiceInspectMachine" };
			for (unsigned int midK = 0; midK < 6; midK++) {
				Element SubSLM;
				bool SubOk = LoadPlanSLM(SubNames[midK], midK + 1, SubSLM);
				if (SubOk) {
					PutSvcItem(164151 + midK, SubSLM, true);
				}
				else {
					ReleaseElementFunction(EmptyElement, SubSLM);
				}
			}'''
assert old_sub in t, 'sub loop anchor'
t = t.replace(old_sub, new_sub, 1)

# 3) Loop solution: use LoadPlanSLM (PlanIndex = 0)
old_loop = '''		Element LoopSLM;
		bool Compiled = false;
		try {
			Compiled = ServiceEngine::CompileSolutionSLM(
				"..\\\\..\\\\KRS\\\\Data\\\\KRS_Solution\\\\ServiceInspireLoop.lan",
				"..\\\\..\\\\KRS\\\\Data\\\\KRS_Solution\\\\ServiceInspireLoop.pi",
				LoopSLM);
		}
		catch (...) {
			Compiled = false;
		}'''
new_loop = '''		Element LoopSLM;
		bool Compiled = LoadPlanSLM("ServiceInspireLoop", 0, LoopSLM);'''
assert old_loop in t, 'loop anchor'
t = t.replace(old_loop, new_loop, 1)

open(p, 'wb').write((b'\xef\xbb\xbf' if has_bom else b'') + t.encode('utf-8'))
print('ServiceEngine archive loading patched')
