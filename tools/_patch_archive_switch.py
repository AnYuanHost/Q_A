# -*- coding: utf-8 -*-
import io

p = 'D:/AGI/Q_A/AI0001/Q_A/Service_Base/h.cpp/ServiceKRSData.cpp'
raw = open(p, 'rb').read()
has_bom = raw[:3] == b'\xef\xbb\xbf'
t = raw[3:].decode('utf-8') if has_bom else raw.decode('utf-8')

# 1) gate the archive block behind a switch (default off: roundtrip/挂载稳定性待修)
old = '''		unsigned int LibEndSI = ISIOffset + ObjectEnd;
		{
			const char* PlanNames[7] = {'''
new = '''		// 知识化开关：Solution Archive 对象组生成已实现（结构照内核启动方案），
		// 但反序列化往返（节点丢失）与 83 对象挂载稳定性仍在修，默认关闭——
		// 开启后区间扩到方案对象段，加载侧经 SolutionArchiveRead* 优先读档案。
		constexpr bool EnableSolutionArchive = false;
		unsigned int LibEndSI = ISIOffset + ObjectEnd;
		if (EnableSolutionArchive) {
			const char* PlanNames[7] = {'''
assert old in t, 'switch anchor'
t = t.replace(old, new, 1)

# 2) silence hex print of SIID (Mat transferred -> always empty)
old2 = '''			{
				std::cout << "  [archive] SIID mat hex:";
				for (unsigned int bi = 0; bi < Mat.Size && bi < 48; bi++) {
					char hx[8];
					_snprintf_s(hx, sizeof(hx), _TRUNCATE, " %02x",
						(unsigned char)Mat.KeySpace[bi]);
					std::cout << hx;
				}
				std::cout << std::endl;
			}
'''
if old2 in t:
    t = t.replace(old2, '', 1)

# 3) LibEndSI print -> only when enabled
old3 = '''		std::cout << "  [archive] LibEndSI=" << LibEndSI << std::endl;
'''
new3 = '''		if (EnableSolutionArchive) {
			std::cout << "  [archive] LibEndSI=" << LibEndSI << std::endl;
		}
'''
assert old3 in t
t = t.replace(old3, new3, 1)

open(p, 'wb').write((b'\xef\xbb\xbf' if has_bom else b'') + t.encode('utf-8'))
print('archive switch added (default off)')
