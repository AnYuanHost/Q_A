# -*- coding: utf-8 -*-
import io

p = 'D:/AGI/Q_A/AI0001/Q_A/Service_Base/h.cpp/ServiceEngine.cpp'
raw = open(p, 'rb').read()
has_bom = raw[:3] == b'\xef\xbb\xbf'
t = raw[3:].decode('utf-8') if has_bom else raw.decode('utf-8')
BS = chr(92)

start = t.find('\t\tauto LoadPlanSLM = [&](const char* Name, unsigned int PlanIndex,')
assert start > 0, 'lambda start'
end_marker = '\t\t};\n'
end = t.find(end_marker, start)
assert end > start, 'lambda end'

new_lambda = '''		auto LoadPlanSLM = [&](const char* Name, unsigned int PlanIndex,
			Element& SLM) -> bool {
			// 1) 知识库档案通道（EES 语境 → 库文件夹直读），双图 16 对象结构。
			//    用独立临时 SLM，成功（后图节点完整）才转移给输出。
			{
				Element Tmp;
				NewSolutionLanguageExplainManagerFunction(EmptyElement, Tmp);
				bool Ok = false;
				try {
					Ok = SolutionArchiveRead(SvcEES, SvcISIOffset,
						SvcArchiveBase + PlanIndex, Tmp) && PlanNodeCount(Tmp) > 0;
				}
				catch (...) {
					Ok = false;
				}
				if (!Ok) {
					try {
						Ok = SolutionArchiveReadFromFolder("..''' + BS + BS + '''..''' + BS + BS + '''KRS''' + BS + BS + '''Service_KRS''' + BS + BS + '''",
							SvcISIOffset, SvcArchiveBase + PlanIndex, Tmp) &&
							PlanNodeCount(Tmp) > 0;
					}
					catch (...) {
						Ok = false;
					}
				}
				if (Ok) {
					fprintf(stderr, "[PLAN] %s loaded from KRS archive nodes=%u''' + BS + '''n",
						Name, PlanNodeCount(Tmp));
					fflush(stderr);
					SLM &= Tmp;	// 所有权转移（Tmp 不释放）
					return true;
				}
				ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, Tmp);
			}

			// 2) 回落 .lan/.pi 文件编译。
			fprintf(stderr, "[PLAN] %s archive miss; compile from files''' + BS + '''n", Name);
			fflush(stderr);
			std::string LanPath = "..''' + BS + BS + '''..''' + BS + BS + '''KRS''' + BS + BS + '''Data''' + BS + BS + '''KRS_Solution''' + BS + BS + '''";
			std::string PiPath = LanPath;
			LanPath += Name; LanPath += ".lan";
			PiPath += Name; PiPath += ".pi";
			bool Ok = false;
			try {
				Ok = ServiceEngine::CompileSolutionSLM(
					LanPath.c_str(), PiPath.c_str(), SLM);
			}
			catch (...) {
				Ok = false;
			}
			fprintf(stderr, "[PLAN] %s file-compiled nodes=%u ok=%d''' + BS + '''n",
				Name, PlanNodeCount(SLM), (int)Ok);
			fflush(stderr);
			return Ok;
		};
'''

t = t[:start] + new_lambda + t[end + len(end_marker):]
open(p, 'wb').write((b'\xef\xbb\xbf' if has_bom else b'') + t.encode('utf-8'))
print('archive channel re-wired (dual map)')
