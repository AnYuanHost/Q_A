# -*- coding: utf-8 -*-
import io

p = 'D:/AGI/Q_A/AI0001/Q_A/Service_Base/h.cpp/ServiceEngine.cpp'
raw = open(p, 'rb').read()
has_bom = raw[:3] == b'\xef\xbb\xbf'
t = raw[3:].decode('utf-8') if has_bom else raw.decode('utf-8')
BS = chr(92)

start = t.find('\t\tauto LoadPlanSLM = [&](const char* Name, unsigned int PlanIndex,')
assert start > 0
end_marker = '\t\t};\n'
end = t.find(end_marker, start)
assert end > start

new_lambda = '''		auto LoadPlanSLM = [&](const char* Name, unsigned int PlanIndex,
			Element& SLM) -> bool {
			(void)PlanIndex;
			// 知识化档案通道当前禁用：Solution Archive 反序列化往返会丢节点
			// （nodes=0，见 skill 遗留条目），启用后改用 SolutionArchiveRead*
			// 优先读档案、文件编译作回落。当前直接文件编译保证功能。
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
print('LoadPlanSLM reverted to file-compile only')
