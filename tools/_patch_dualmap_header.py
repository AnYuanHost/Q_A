# -*- coding: utf-8 -*-
import io

p = 'D:/AGI/Q_A/AI0001/Q_A/Solution/h.cpp/SolutionArchive.h'
raw = open(p, 'rb').read()
has_bom = raw[:3] == b'\xef\xbb\xbf'
t = raw[3:].decode('utf-8') if has_bom else raw.decode('utf-8')

old = '''	namespace SolutionArchive_Struct {
		constexpr unsigned int StreamCount = 8;
		constexpr unsigned int ArchiveObjectCount = 11;

		// 8 个序列化流的槽序（与 SerializeSolutionSLM 输出顺序一致）
		constexpr unsigned int Stream_MapInformation	= 0;	// 节点映射信息
		constexpr unsigned int Stream_State				= 1;	// 节点状态
		constexpr unsigned int Stream_InsideLink		= 2;	// 节点内链
		constexpr unsigned int Stream_DomainParameter	= 3;	// 节点定义域参数
		constexpr unsigned int Stream_Parameter			= 4;	// 参数字典
		constexpr unsigned int Stream_Login				= 5;	// 登录信息字典
		constexpr unsigned int Stream_Logout			= 6;	// 登出信息字典
		constexpr unsigned int Stream_Context			= 7;	// 语境信息字典
'''
new = '''	namespace SolutionArchive_Struct {
		// 双图结构（照内核启动方案先例）：SBRQAFM(前图,SL_FirstMap) +
		// SARQAFM(后图,SL_SecoundMap) 各 4 件套，加 4 个参数字典。
		// 注意：SolutionFactory 实际执行的是 SL_SecoundMap（后图）——
		// 只序列化 SL_FirstMap 会导致加载后节点为 0。
		constexpr unsigned int StreamCount = 12;
		constexpr unsigned int ArchiveObjectCount = 16;

		// 12 个序列化流的槽序（与 SerializeSolutionSLM 输出顺序一致）
		constexpr unsigned int Stream_MapInformation	= 0;	// 前图 节点映射信息
		constexpr unsigned int Stream_State				= 1;	// 前图 节点状态
		constexpr unsigned int Stream_InsideLink		= 2;	// 前图 节点内链
		constexpr unsigned int Stream_DomainParameter	= 3;	// 前图 节点定义域参数
		constexpr unsigned int Stream_S_MapInformation	= 4;	// 后图 节点映射信息
		constexpr unsigned int Stream_S_State			= 5;	// 后图 节点状态
		constexpr unsigned int Stream_S_InsideLink		= 6;	// 后图 节点内链
		constexpr unsigned int Stream_S_DomainParameter	= 7;	// 后图 节点定义域参数
		constexpr unsigned int Stream_Parameter			= 8;	// 参数字典
		constexpr unsigned int Stream_Login				= 9;	// 登录信息字典
		constexpr unsigned int Stream_Logout			= 10;	// 登出信息字典
		constexpr unsigned int Stream_Context			= 11;	// 语境信息字典
'''
assert old in t, 'struct anchor'
t = t.replace(old, new, 1)

old2 = '''		constexpr unsigned int SA_SBRQAFM						= 9;'''
new2 = '''		constexpr unsigned int SA_SBRQAFM						= 9;
		constexpr unsigned int SA_SARQAFM						= 10;'''
assert old2 in t
t = t.replace(old2, new2, 1)

io.open(p, 'w', encoding='utf-8', newline='').write((('\ufeff' if has_bom else '')) + t)
print('header updated: 12 streams / 16 objects')
