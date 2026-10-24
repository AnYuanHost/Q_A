#pragma once
#include"E_S_M/h.cpp/E_S_M.h"
#include"Solution/h.cpp/Solution_Language.h"
#include<string>

namespace Q_A {
	// 解决方案知识化（Solution Archive）：把脚本语言解释管理器（SLM）序列化为
	// 知识库意向性对象组并登记进超索引字典，加载时反向物化——结构照内核启动
	// 解决方案先例（Solution/KRS_Base 65576）：
	//
	//   档案对象 { ShowStream, SolutionInformationManager(39) → InfoSI }
	//   Info 对象 { ShowStream, SBRQAFM(9) → 图SI,
	//               SRPI(11)/SLIPI(13)/SLOPI(25)/SRCI(15) → 参数字典对象SI }
	//   图对象   { ShowStream, QAFMSMI(5)/QAFMSNSI(6)/QAFMSILI(7)/QAFMSDI(8)
	//              → 四件套 CannedData 对象SI }
	//   数据对象 { CannedData(2) → 序列化流 }
	//
	// 每个解决方案 = 1 档案 + 1 Info + 1 图 + 4 四件套 + 4 参数字典 = 11 对象。
	namespace SolutionArchive_Struct {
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

		// 内核先例的质性槽偏移（ISIOffset 相对值）
		constexpr unsigned int SA_SolutionInformationManager	= 39;
		constexpr unsigned int SA_SBRQAFM						= 9;
		constexpr unsigned int SA_SARQAFM						= 10;
		constexpr unsigned int SA_QAFMSMI						= 5;
		constexpr unsigned int SA_QAFMSNSI						= 6;
		constexpr unsigned int SA_QAFMSILI						= 7;
		constexpr unsigned int SA_QAFMSDI						= 8;
		constexpr unsigned int SA_SRPI							= 11;
		constexpr unsigned int SA_SLIPI						= 13;
		constexpr unsigned int SA_SLOPI						= 25;
		constexpr unsigned int SA_SRCI							= 15;
	}

	// SLM → 8 个序列化流（流元素由调用方 ReleaseElementFunction）。
	bool SolutionArchiveSerializeSLMFunction(Element& Domain, Element& Range);

	extern Map SolutionArchiveSerializeSLM;

	// 8 个序列化流 → SLM（Range 为已 New 的 SLM；流不取得所有权）。
	bool SolutionArchiveDeserializeSLMFunction(Element& Domain, Element& Range);

	extern Map SolutionArchiveDeserializeSLM;

	// 写一个解决方案的 11 个对象到知识库文件夹。
	// Domain = {UInt(ISIOffset), UInt(ArchiveSI), UInt&(CursorSI 进/出), SLM,
	//           Stream(名称流)}；Range = Bool（成功）。
	// 其余 10 对象从 CursorSI 起顺序分配（跳过 ArchiveSI 与档案槽段），
	// 完成后 CursorSI 更新为下一个可用 SI。
	bool SolutionArchiveWriteObjectsFunction(Element& Domain, Element& Range);

	extern Map SolutionArchiveWriteObjects;

	// 从知识库语境读档案对象组 → SLM。
	// Domain = {EES, UInt(ISIOffset), UInt(ArchiveSI)}；Range = 已 New 的 SLM。
	// 返回 Bool（Range 复用：失败时置 false 由调用方判断——改为 Bool 输出序偶）。
	bool SolutionArchiveLoadSLMFunction(Element& Domain, Element& Range);

	extern Map SolutionArchiveLoadSLM;

	// 读档案对象并物化 SLM；成功返回 true。Domain = {EES, ISIOffset, ArchiveSI}，
	// SLM 为输出参数（已 New 的 SLM，失败时保持空）。
	bool SolutionArchiveRead(Element& EES, unsigned int ISIOffset,
		unsigned int ArchiveSI, Element& SLM);

	// 从库文件夹直读档案对象组 → SLM（不经 EES 语境物化）。
	bool SolutionArchiveReadFromFolder(const std::string& Folder, unsigned int ISIOffset,
		unsigned int ArchiveSI, Element& SLM);
}
