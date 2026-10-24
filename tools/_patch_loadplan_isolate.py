# -*- coding: utf-8 -*-
import io

p = 'D:/AGI/Q_A/AI0001/Q_A/Service_Base/h.cpp/ServiceEngine.cpp'
raw = open(p, 'rb').read()
has_bom = raw[:3] == b'\xef\xbb\xbf'
t = raw[3:].decode('utf-8') if has_bom else raw.decode('utf-8')
BS = chr(92)

start = t.find('\t\tauto LoadPlanSLM = [&](const char* Name, unsigned int PlanIndex,')
assert start > 0, 'lambda start'
# find the end of the lambda: the line '		};' after it
end_marker = '\t\t};\n'
end = t.find(end_marker, start)
assert end > start, 'lambda end'
old_lambda = t[start:end + len(end_marker)]

new_lambda = '''		auto LoadPlanSLM = [&](const char* Name, unsigned int PlanIndex,
			Element& SLM) -> bool {
			// 1) 知识库档案通道（EES 语境 → 库文件夹直读）：
			//    用独立临时 SLM，成功（且节点完整）才转移给输出——
			//    避免对"部分填充"的 SLM 释放后重建导致的堆损坏。
			{
				Element Tmp;
				NewSolutionLanguageExplainManagerFunction(EmptyElement, Tmp);
				bool Ok = false;
				try {
					Ok = SolutionArchiveRead(SvcEES, SvcISIOffset,
						SvcArchiveBase + PlanIndex, Tmp) && PlanNodeCount(Tmp) > 0;
					if (Ok) {
						fprintf(stderr, "[PLAN] %s loaded from KRS archive nodes=%u''' + BS + '''n",
							Name, PlanNodeCount(Tmp));
						fflush(stderr);
					}
				}
				catch (...) {
					Ok = false;
				}
				if (!Ok) {
					try {
						Ok = SolutionArchiveReadFromFolder("..''' + BS + BS + '''..''' + BS + BS + '''KRS''' + BS + BS + '''Service_KRS''' + BS + BS + '''",
							SvcISIOffset, SvcArchiveBase + PlanIndex, Tmp) &&
							PlanNodeCount(Tmp) > 0;
						if (Ok) {
							fprintf(stderr, "[PLAN] %s loaded from KRS folder nodes=%u''' + BS + '''n",
								Name, PlanNodeCount(Tmp));
							fflush(stderr);
						}
					}
					catch (...) {
						Ok = false;
					}
				}
				if (Ok) {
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
			try {
				return ServiceEngine::CompileSolutionSLM(
					LanPath.c_str(), PiPath.c_str(), SLM);
			}
			catch (...) {
				return false;
			}
		};
'''

t = t[:start] + new_lambda + t[end + len(end_marker):]
open(p, 'wb').write((b'\xef\xbb\xbf' if has_bom else b'') + t.encode('utf-8'))
print('LoadPlanSLM rewritten with isolated temp SLM')
