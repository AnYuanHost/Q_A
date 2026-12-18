#pragma once
#include"E_S_M/h.cpp/E_S_M.h"
#include <string>
#include <vector>
#include <memory>

namespace Q_A {

	/*

	namespace BootstrapCaptureDictionaries_Struct {
		constexpr unsigned int BootstrapCapture_Order			= 0;
			//Index
				constexpr unsigned int BootstrapCapture_SuperIndex		= 0;
				constexpr unsigned int BootstrapCapture_Dictionaries	= 1;
		constexpr unsigned int BootstrapCapture_Parameter		= 1;
			constexpr unsigned int BootstrapCapture_Number			= 0;
	}

	bool BootstrapCaptureDictionariesTest(Element& Ele, Set& S);

	extern Set BootstrapCaptureDictionaries;

	bool NewBootstrapCaptureDictionariesFunction(Element& Domain, Element& Range);

	extern Map NewBootstrapCaptureDictionaries;

	bool LoginBootstrapCaptureDictionariesFunction(Element& Domain, Element& Range);

	extern Map LoginBootstrapCaptureDictionaries;

	bool LogoutBootstrapCaptureDictionariesFunction(Element& Domain, Element& Range);

	extern Map LogoutBootstrapCaptureDictionaries;

	bool SelectBootstrapCaptureDictionariesFunction(Element& Domain, Element& Range);

	extern Map SelectBootstrapCaptureDictionaries;

	bool SelectAllBootstrapCaptureDictionariesFunction(Element& Domain, Element& Range);

	extern Map SelectAllBootstrapCaptureDictionaries;

	bool ReleaseBootstrapCaptureDictionariesFunction(Element& Domain, Element& Range);

	extern Map ReleaseBootstrapCaptureDictionaries;

	bool BootstrapCaptureOutTestFunction(Element& Domain, Element& Range);

	extern Map BootstrapCaptureOutTest;

	*/

	namespace BootstrapSolutionDictionariesManager_Struct {
		constexpr unsigned int BSDM_Order			= 0;
		constexpr unsigned int BSDM_Parameter		= 1;
			constexpr unsigned int BSDM_End			= 0;
			constexpr unsigned int BSDM_PageSize		= 1;
			constexpr unsigned int BSDM_ExpandSize		= 2;
			constexpr unsigned int BSDM_RetainSize		= 3;
			constexpr unsigned int BSDM_EmptyNumber	= 4;
			constexpr unsigned int BSDM_ParameterSize	= 5;

		constexpr unsigned int BSDM_OrderSize		= 3;
			constexpr unsigned int BSDM_DictionariesSuperIndex		= 0;
			constexpr unsigned int BSDM_Dictionaries				= 1;
			constexpr unsigned int BSDM_DictionariesMap			= 2;
				constexpr unsigned int BSDMDM_Read					= 0;
				constexpr unsigned int BSDMDM_NewAddress			= 1;
				constexpr unsigned int BSDMDM_NextAddress			= 2;
				constexpr unsigned int BSDMDM_ReleaseAddress		= 3;
				constexpr unsigned int BSDMDM_OutTest				= 4;
				constexpr unsigned int BSDMDM_Release				= 5;
	}

	bool BootstrapSolutionDictionariesManagerTest(Element& Ele, Set& S);

	extern Set BootstrapSolutionDictionariesManager;

	bool NewBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range);

	extern Map NewBootstrapSolutionDictionariesManager;

	bool SelectBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range);

	extern Map SelectBootstrapSolutionDictionariesManager;

	bool LoginBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range);

	extern Map LoginBootstrapSolutionDictionariesManager;

	bool LogoutBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range);

	extern Map LogoutBootstrapSolutionDictionariesManager;

	bool ReadBootstrapSolutionDictionariesManagerDictionariesFunction(Element& Domain, Element& Range);

	extern Map ReadBootstrapSolutionDictionariesManagerDictionaries;

	bool SetBootstrapSolutionDictionariesManagerDictionariesFunction(Element& Domain, Element& Range);

	extern Map SetBootstrapSolutionDictionariesManagerDictionaries;

	bool GetBootstrapSolutionDictionariesManagerDictionariesFunction(Element& Domain, Element& Range);

	extern Map GetBootstrapSolutionDictionariesManagerDictionaries;

	bool ReadBootstrapSolutionDictionariesManagerDictionariesMapFunction(Element& Domain, Element& Range);

	extern Map ReadBootstrapSolutionDictionariesManagerDictionariesMap;

	bool SetBootstrapSolutionDictionariesManagerDictionariesMapFunction(Element& Domain, Element& Range);

	extern Map SetBootstrapSolutionDictionariesManagerDictionariesMap;

	bool GetBootstrapSolutionDictionariesManagerDictionariesMapFunction(Element& Domain, Element& Range);

	extern Map GetBootstrapSolutionDictionariesManagerDictionariesMap;

	bool SortBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range);

	extern Map SortBootstrapSolutionDictionariesManager;

	bool DefragmentBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range);

	extern Map DefragmentBootstrapSolutionDictionariesManager;

	bool RetainBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range);

	extern Map RetainBootstrapSolutionDictionariesManager;

	bool ReleaseBootstrapSolutionDictionariesManagerFunction(Element& Domain, Element& Range);

	extern Map ReleaseBootstrapSolutionDictionariesManager;

	// Empty-parent-task dictionaries (BEPD): paged solution dictionary for
	// empty parent tasks. Entry = <SolutionSuperIndex, AllowLoad(Bool),
	// SolutionInformation, KeyInformation>.
	// Match semantics: an entry is a candidate iff AllowLoad == true.
	// KeyInformation null=无条件兜底(引擎自驱动页); 非空=仅命中
	// MapInformation 相等(为序则任一元素命中)的节点——发布任务键的库
	// 挂接时声明, 自举匹配按节点信息量门控, 消灭跨库无条件命中.
	namespace BootstrapEmptyParentDictionaries_Struct {
		constexpr unsigned int BEPD_Order			= 0;
		constexpr unsigned int BEPD_Parameter		= 1;
			constexpr unsigned int BEPD_PageSize			= 0;
			constexpr unsigned int BEPD_End					= 1;
			constexpr unsigned int BEPD_ExpandSize			= 2;
			constexpr unsigned int BEPD_RetainSize			= 3;
			constexpr unsigned int BEPD_EmptyNumber			= 4;

		constexpr unsigned int BEPD_OrderSize		= 4;
			constexpr unsigned int BEPD_SuperIndex				= 0;
			constexpr unsigned int BEPD_AllowLoad				= 1;
			constexpr unsigned int BEPD_SolutionInformation		= 2;
			constexpr unsigned int BEPD_KeyInformation			= 3;
	}

	bool BootstrapEmptyParentDictionariesTest(Element& Ele, Set& S);

	extern Set BootstrapEmptyParentDictionaries;

	bool NewBootstrapEmptyParentDictionariesFunction(Element& Domain, Element& Range);

	extern Map NewBootstrapEmptyParentDictionaries;

	bool LoginBootstrapEmptyParentDictionariesFunction(Element& Domain, Element& Range);

	// 安全槽访问：页号/槽号越界或任一中间层为空时返回 nullptr，
	// 而不是把 nullptr+偏移 交给调用方解引用。3.6 段的候选页注册用它
	// 取代手写的 `GetEleOrder(GetEleOrder(Dict, Order), page)`。
	Element* BepdSafeSlotAt(Element& Dict, unsigned int PageIdx, unsigned int Slot);
	Element* BepdEntrySlot(Element& Dict, unsigned int EntryIdx, unsigned int Field);

	// Login 的 SEH 壳：单次登记访问违例时返回 false 而不是让调用方崩掉。
	bool LoginBepdGuarded(Element& Domain, Element& Range);

	// BSDM 挂接的 SEH 壳：目标槽形状不受控时返回 false 而不是 AV。
	bool SetBsdmDictionariesGuarded(Element& Domain, Element& Range);
	bool SetBsdmDictionariesMapGuarded(Element& Domain, Element& Range);

	extern Map LoginBootstrapEmptyParentDictionaries;

	bool LogoutBootstrapEmptyParentDictionariesFunction(Element& Domain, Element& Range);

	extern Map LogoutBootstrapEmptyParentDictionaries;

	bool SortBootstrapEmptyParentDictionariesFunction(Element& Domain, Element& Range);

	extern Map SortBootstrapEmptyParentDictionaries;

	bool SelectBootstrapEmptyParentDictionariesFunction(Element& Domain, Element& Range);

	extern Map SelectBootstrapEmptyParentDictionaries;

	bool ReadBootstrapEmptyParentDictionariesFunction(Element& Domain, Element& Range);

	extern Map ReadBootstrapEmptyParentDictionaries;

	bool SetBootstrapEmptyParentAllowLoadFunction(Element& Domain, Element& Range);

	extern Map SetBootstrapEmptyParentAllowLoad;

	bool SetBootstrapEmptyParentKeyInformationFunction(Element& Domain, Element& Range);

	extern Map SetBootstrapEmptyParentKeyInformation;

	// 候选字典求解：Domain = {BEPD, 问题键}; Range = 命中条目序号（UINT_MAX=未命中）。
	// 只认 AllowLoad=true 且 KeyInformation 非空并等于问题键的条目。
	bool BootstrapBranchCandidateSelectFunction(Element& Domain, Element& Range);

	extern Map BootstrapBranchCandidateSelect;

	// 候选适配判据判定（匹配阶段的"筛选"）：KeyInfo 序 = {父问题键, {参数名, 期望值}…}。
	// 命中返回 true 并回填 Judged=实际判定条数；缺参数或值不等返回 false。
	bool BootstrapCandidateJudgeTestFunction(Element& KeyInfo, Element& NodeTree,
		unsigned int& Judged);

	bool ReleaseBootstrapEmptyParentDictionariesFunction(Element& Domain, Element& Range);

	extern Map ReleaseBootstrapEmptyParentDictionaries;

	// BSDMDM adapter maps: expose each dictionary class through the uniform
	// 6-slot cursor interface (Read/NewAddress/NextAddress/ReleaseAddress/OutTest/Release).
	// BEPD adapter:
	bool BEPDDMReadFunction(Element& Domain, Element& Range);
	extern Map BEPDDMRead;
	bool BEPDDMNewAddressFunction(Element& Domain, Element& Range);
	extern Map BEPDDMNewAddress;
	bool BEPDDMNextAddressFunction(Element& Domain, Element& Range);
	extern Map BEPDDMNextAddress;
	bool BEPDDMReleaseAddressFunction(Element& Domain, Element& Range);
	extern Map BEPDDMReleaseAddress;
	bool BEPDDMOutTestFunction(Element& Domain, Element& Range);
	extern Map BEPDDMOutTest;
	bool BEPDDMReleaseFunction(Element& Domain, Element& Range);
	extern Map BEPDDMRelease;

	bool GetBEPDDictionariesMapFunction(Element& Domain, Element& Range);

	extern Map GetBEPDDictionariesMap;

	// SMIMD adapter:
	bool SMIMDDMReadFunction(Element& Domain, Element& Range);
	extern Map SMIMDDMRead;
	bool SMIMDDMNewAddressFunction(Element& Domain, Element& Range);
	extern Map SMIMDDMNewAddress;
	bool SMIMDDMNextAddressFunction(Element& Domain, Element& Range);
	extern Map SMIMDDMNextAddress;
	bool SMIMDDMReleaseAddressFunction(Element& Domain, Element& Range);
	extern Map SMIMDDMReleaseAddress;
	bool SMIMDDMOutTestFunction(Element& Domain, Element& Range);
	extern Map SMIMDDMOutTest;
	bool SMIMDDMReleaseFunction(Element& Domain, Element& Range);
	extern Map SMIMDDMRelease;

	bool GetSMIMDDictionariesMapFunction(Element& Domain, Element& Range);

	extern Map GetSMIMDDictionariesMap;

	// Match-inspire domain: <QuestionFlowMap, NodeAddress, Dictionaries, DictionariesSuperIndex>
	namespace BootstrapMatchInspireDomain_Struct {
		constexpr unsigned int BMID_QuestionFlowMap			= 0;
		constexpr unsigned int BMID_NodeAddress				= 1;
		constexpr unsigned int BMID_Dictionaries			= 2;
		constexpr unsigned int BMID_DictionariesSuperIndex	= 3;

		constexpr unsigned int BMID_OrderSize				= 4;
	}

	// Match-inspire result entry: <DictionariesSuperIndex, SolutionSuperIndex, MatchPackage>
	namespace BootstrapMatchInspireResult_Struct {
		constexpr unsigned int BMIR_DictionariesSuperIndex	= 0;
		constexpr unsigned int BMIR_SolutionSuperIndex		= 1;
		constexpr unsigned int BMIR_MatchPackage			= 2;

		constexpr unsigned int BMIR_KeyScoped				= 3;

		constexpr unsigned int BMIR_OrderSize				= 4;
	}

	// Generic match-and-emit: dispatches on dictionary class.
	// BEPD -> emits one result per entry whose AllowLoad is true (MatchPackage = SolutionInformation).
	// SMIMD (single-node or complex parent dictionaries alike) -> runs the complex
	// matcher per SMIM entry; on success MatchPackage = SMRP.
	bool BootstrapMatchInspireFunction(Element& Domain, Element& Range);

	extern Map BootstrapMatchInspire;

	// Catch result entry: <NodeAddress, MatchOrder(BMIR order)>
	namespace BootstrapCatchResult_Struct {
		constexpr unsigned int BCR_NodeAddress	= 0;
		constexpr unsigned int BCR_MatchOrder	= 1;
		constexpr unsigned int BCR_MapInformation = 2;

		constexpr unsigned int BCR_OrderSize	= 3;
	}

	// ==== 自举构建专用解法字典（Inspire BSDM）提交/装载协议 ====
	// 专门提供给自举构建流程的特殊单节点父任务字典（用于替换匹配中判定、
	// 选择以及解决方案工厂二次加工等启发性任务）：依赖自举构建的 KRS 在自身
	// "知识库基础信息"实例上挂接质性 BootstrapInspireSolution
	// （BSII::ISIOffset+0x8100），质料为该库内"字典意向性对象"超索引；
	// 对象 CannedData 槽（提交方 offset+CannedData）存 SMIMD 序列化流。
	// 装载时逐库检查该质性，命中即读对象 CannedData 重建 SMIMD，并作为一页
	// （页键 = 字典对象超索引，操作表 = SMIMD 6 槽适配表）登录进自举专用 BSDM。

	// BootstrapReadInspireDictionaries：单库检查+装载。
	// Domain = {ContextSI, BaseInfoSI, EES, InspireBSDM}；
	// Range 须为预建 UInt——本次新装载条数（0=无挂接/已装载/读取失败）。
	namespace BootstrapReadInspireDictionaries_Struct {
		constexpr unsigned int BRID_ContextSuperIndex		= 0;
		constexpr unsigned int BRID_BaseInformationSI		= 1;
		constexpr unsigned int BRID_EES					= 2;
		constexpr unsigned int BRID_InspireDictionaries	= 3;

		constexpr unsigned int BRID_OrderSize				= 4;
	}

	bool BootstrapReadInspireDictionariesFunction(Element& Domain, Element& Range);

	extern Map BootstrapReadInspireDictionaries;

	// BootstrapLoadInspireDictionaries：先确保自举构建字典管理语境存在——
	// 固定语境超索引 BootstrapInspireContext::ContextSI（SuperIndexSubEES 型）
	// 下的固定项 DictionariesManagerSI 承载 Inspire BSDM 本体（幂等：
	// 已注册则直接取回复用）；随后遍历 CoreKRSDictionaries 全部登记项，
	// 对每项取 {ContextSI, BaseInfoSI} 调 BootstrapReadInspireDictionaries。
	// 内核运行时新挂载的知识库再次调用本 Map 即完成增量登记。
	// Domain = {CoreKRSDictionaries, EES}；
	// Range 须为预建 UInt——新装载总条数。
	namespace BootstrapLoadInspireDictionaries_Struct {
		constexpr unsigned int BLID_CoreKRSDictionaries	= 0;
		constexpr unsigned int BLID_EES					= 1;

		constexpr unsigned int BLID_OrderSize				= 2;
	}

	bool BootstrapLoadInspireDictionariesFunction(Element& Domain, Element& Range);
	bool BootstrapEngWatchPoll(const char* Tag);
	void BootstrapEngWatchArm(char* P);
	bool BootstrapInspireEngineShapeTest(Element& E);

	extern Map BootstrapLoadInspireDictionaries;

	// BootstrapAttachInspireDictionaries：提交方挂接工具（KRS 侧）。
	// 在给定语境中构造"字典意向性对象"（CannedData = SMIMD 序列化流）并写入
	// 语境，再把 {BootstrapInspireSolution → DictObjSI} 质性序偶挂到基础信息
	// 实例上。DictObjSI 由调用方按本库管理器预先分配；跨库质性在落盘时经
	// 质性符号表符号化（要求 DependOrder 声明自举构建知识库依赖）。
	// Domain = {ContextSI, BaseInfoSI, DictObjSI, SMIMD, EES}。
	namespace BootstrapAttachInspireDictionaries_Struct {
		constexpr unsigned int BAID_ContextSuperIndex		= 0;
		constexpr unsigned int BAID_BaseInformationSI		= 1;
		constexpr unsigned int BAID_DictionariesObjectSI	= 2;
		constexpr unsigned int BAID_Dictionaries			= 3;
		constexpr unsigned int BAID_EES					= 4;

		constexpr unsigned int BAID_OrderSize				= 5;
	}

	bool BootstrapAttachInspireDictionariesFunction(Element& Domain, Element& Range);
	bool BootstrapAttachInspireSolutionsFunction(Element& Domain, Element& Range);
	bool BootstrapDetachInspireSolutionsFunction(Element& Domain, Element& Range);
	void BootstrapInvalidateSegFolderCache(unsigned int Base = 0);

	extern Map BootstrapAttachInspireDictionaries;
	extern Map BootstrapAttachInspireSolutions;
	extern Map BootstrapDetachInspireSolutions;
	extern Map FilterApplyAllowLoad;

	// 筛选段实现本体：单元测试与内部调用直接走它（脚本侧走 Map 名）。
	// Domain = {BSDM, 字典页键|问题键名流|BEPD, Mode, 目标父问题[, 选路符号[, 选中SI]]}
	bool FilterApplyAllowLoadFunction(Element& Domain, Element& Range);

	// ==== 知识库多分支候选与问题专属筛选解决方案注册/门控机制 ====
	struct BootstrapBranchCandidateSpec {
		std::string ProblemKey;
		std::string FilterKey;      // 专属筛选解决方案键（空或 "-" 表示仅静态判据/默认首命中）
		std::string CandidateStem;  // 候选分支解决方案名（或归档方案名）
		unsigned int ArchiveSI = 0; // 可选归档对象 SI（0 表示按方案名编译/加载）
		std::string ParamName;      // 可选静态判据参数名（空表示纯分支标签 {ProblemKey, SymbolValue}）
		std::string SymbolValue;    // 分支选路符号或期望参数值
		std::string NextKey;        // 可选下游子任务键
		bool RuntimeOnly = false;   // true 表示沙盒动态注册（reset 时可清理）
	};

	typedef bool (*BootstrapBranchSlmLoaderFn)(const BootstrapBranchCandidateSpec& Spec,
		void* UserCtx, Element& OutSLM);
	typedef void (*BootstrapBranchEnsureRouteFn)(const std::string& Key, void* UserCtx);

	unsigned int BootstrapBranchFilterRegisterSpec(const BootstrapBranchCandidateSpec& Spec);
	void BootstrapBranchFilterClearRuntimeOnly();
	unsigned int BootstrapBranchFilterParseAndRegisterText(const char* Text, unsigned int Len,
		bool RuntimeOnly = false, std::vector<BootstrapBranchCandidateSpec>* OutParsed = nullptr);
	unsigned int BootstrapBranchFilterScanSingleKRS(const char* DirName,
		std::vector<BootstrapBranchCandidateSpec>* OutSpecs = nullptr);
	unsigned int BootstrapBranchFilterScanAllKRS(
		std::vector<BootstrapBranchCandidateSpec>* OutSpecs = nullptr);
	unsigned int BootstrapBranchFilterPopulateBSDM(Element& BSDM,
		BootstrapBranchSlmLoaderFn Loader = nullptr, void* UserCtx = nullptr);
	bool BootstrapBranchFilterHasProblem(const std::string& ProblemKey);
	unsigned int BootstrapBranchFilterPageSIOf(const std::string& ProblemKey);
	std::string BootstrapBranchFilterKeyOf(const std::string& ProblemKey);
	void BootstrapBranchFilterCollectProblemSpecs(const std::string& ProblemKey,
		std::vector<BootstrapBranchCandidateSpec>& OutSpecs);
	void BootstrapBranchFilterResetGates();
	void BootstrapBranchFilterNotifyNodeBuilt(unsigned int NodeAddr);
	bool BootstrapBranchFilterGateNode(Element& Engine, unsigned int NodeAddr,
		Element& NodeMI, BootstrapBranchEnsureRouteFn EnsureRouteFn = nullptr,
		void* UserCtx = nullptr);

	namespace BootstrapSDMLoginoutDictionaries_Struct {
		constexpr unsigned int BSDMLD_Order			= 0;
		constexpr unsigned int BSDMLD_Parameter		= 1;
			constexpr unsigned int BSDMLD_PageSize			= 0;
			constexpr unsigned int BSDMLD_ExpandSize		= 1;
			constexpr unsigned int BSDMLD_End				= 2;

		constexpr unsigned int BSDMLD_OrderSize		= 3;
			constexpr unsigned int BSDMLD_SuperIndex		= 0;
			constexpr unsigned int BSDMLD_Dictionaries		= 1;
			constexpr unsigned int BSDMLD_DictionariesMap	= 2;
	}

	bool BootstrapSDMLoginoutDictionariesTest(Element& Ele, Set& S);

	extern Set BootstrapSDMLoginoutDictionaries;

	bool NewBootstrapSDMLoginoutDictionariesFunction(Element& Domain, Element& Range);

	extern Map NewBootstrapSDMLoginoutDictionaries;

	bool LoginBootstrapSDMLoginoutDictionariesFunction(Element& Domain, Element& Range);

	extern Map LoginBootstrapSDMLoginoutDictionaries;

	bool ZeroBootstrapSDMLoginoutDictionariesFunction(Element& Domain, Element& Range);

	extern Map ZeroBootstrapSDMLoginoutDictionaries;

	bool ReleaseBootstrapSDMLoginoutDictionariesFunction(Element& Domain, Element& Range);

	extern Map ReleaseBootstrapSDMLoginoutDictionaries;

	bool BootstrapSDMLoginoutDictionariesLoginFunction(Element& Domain, Element& Range);

	extern Map BootstrapSDMLoginoutDictionariesLogin;

	bool BootstrapSDMLoginoutDictionariesLogoutFunction(Element& Domain, Element& Range);

	extern Map BootstrapSDMLoginoutDictionariesLogout;

	namespace BootstrapBranchControl_Code {
		constexpr unsigned int BBC_Normal			= 0;
		constexpr unsigned int BBC_Login			= 1;
		constexpr unsigned int BBC_Logout			= 2;
		constexpr unsigned int BBC_Defragment		= 3;
		constexpr unsigned int BBC_Release		= 4;
	}

	bool BootstrapBranchControlNormalTestFunction(Element& Domain, Element& Range);

	extern Map BootstrapBranchControlNormalTest;

	bool BootstrapBranchControlLoginTestFunction(Element& Domain, Element& Range);

	extern Map BootstrapBranchControlLoginTest;

	bool BootstrapBranchControlLogoutTestFunction(Element& Domain, Element& Range);

	extern Map BootstrapBranchControlLogoutTest;

	bool BootstrapBranchControlDefragmentTestFunction(Element& Domain, Element& Range);

	extern Map BootstrapBranchControlDefragmentTest;

	bool BootstrapBranchControlReleaseTestFunction(Element& Domain, Element& Range);

	extern Map BootstrapBranchControlReleaseTest;

	namespace BootstrapContext_SuperIndexCode {

	}

	extern Element BootstrapInspireMapInformation;

	bool InitializeBootstrapInspireMapInformationFunction(Element& Domain, Element& Range);

	extern Map InitializeBootstrapInspireMapInformation;

	bool ReleaseBootstrapInspireMapInformationFunction(Element& Domain, Element& Range);

	extern Map ReleaseBootstrapInspireMapInformation;

	bool BootstrapCatchInspireFunction(Element& Domain, Element& Range);

	extern Map BootstrapCatchInspire;

	// ==== 自举构建主循环：捕获→分派→再入 ====
	// BootstrapConstructSolution（分派）：把一次捕获结果（BCR 序）逐条兑现为
	// "专属解决方案工厂流程（不做二次加工参数）"产出的解决方案实例并装载进
	// 系统解决方案管理（专用引擎 KRSPDZ_SolutionManager）。
	// Domain = {CatchResult(BCR 序), KRSPDZ(专用引擎本体), AddressCreater(绑定
	// 特殊问答流图的地址生成器)}——EES 由引擎 KRSPDZ_EES 槽取得。
	// 逐 BCR 条目 {NodeAddress, MatchOrder(BMIR 序)}：逐 BMIR
	// {DictSI, SolutionSI, MatchPackage}——
	//   · 经 EES 探测字典对象 SI 所在语境 → 读解法档案对象 → 物化解释管理器
	//     （SBRQAFM/SARQAFM/SRPI/SLIPI/SLOPI/SRCI 全套，槽质性按解法对象段偏移）；
	//   · MatchPackage 为 SMRP 时（复杂匹配）把匹配期绑定的参数包并入
	//     参数字典（跳过 NormalInformation 二次加工——绑定值已就位）；
	//   · MatchPackage 为解释管理器时（BEPD 直连）直接使用；
	//   · 工厂装配（NewSolution→AskAddress→ConstructSecoundNodeOrder→
	//     ConstructLoginOut）→ Solution_RemoveNode = {节点地址}（单节点父任务）
	//     → LoginKRSSolutionManager(专用引擎)；
	// 单项失败跳过下一条；Range 为预建 UInt——成功登录的解数。
	namespace BootstrapConstructSolution_Struct {
		constexpr unsigned int BCS_CatchResult		= 0;
		constexpr unsigned int BCS_KRSPDZ			= 1;
		constexpr unsigned int BCS_AddressCreater	= 2;

		constexpr unsigned int BCS_OrderSize			= 3;
	}

	bool BootstrapConstructSolutionFunction(Element& Domain, Element& Range);

	extern Map BootstrapConstructSolution;

	// BootstrapPostInspireQuestion：向特殊问答流图登录一个挂起的启发性父问题
	// 节点（无执行映射，仅 MapInformation + 状态 Pending 的可匹配占位）。
	// Domain = {KRSPDZ(专用引擎), MapInformation}；Range = 预建 UInt——新节点地址。
	bool BootstrapPostInspireQuestionFunction(Element& Domain, Element& Range);

	extern Map BootstrapPostInspireQuestion;

	// BootstrapInspireTask：启发性父任务海报节点（InspireTaskPost 方案
	// 唯一节点）的名义映射——节点 Pending|Inspire 入图后被替换消费，
	// 此映射不执行动作。
	extern Map BootstrapInspireTask;

	// ── 流水线脚本原语（MD/09-自举构建流水线-脚本化设计）─────────────────────

	// BootstrapBuildKeyedSolution：按"节点键→解法SLM"对表部署流水线基础设施
	// 任务——扫 BCR 读节点 MapInformation 与键比对，命中则以对应 SLM 参数元素
	// 为匹配包走 BuildInspireSolution（SLM 槽经叶子 {语境,SI} 已解析为语境项）。
	// Domain = {BCR, 键A, SLM_A, 键B, SLM_B, KRSPDZ, AddressCreater}；
	// Range = 预建 UInt——成功部署数。
	bool BootstrapBuildKeyedSolutionFunction(Element& Domain, Element& Range);

	extern Map BootstrapBuildKeyedSolution;

	// BootstrapSelectCatchItem：选首个"非跳过键"BCR 项（流水线分派用）。
	// Domain = {BCR, 跳过键A, 跳过键B, KRSPDZ}；Range = {Item视图, Bool}。
	bool BootstrapSelectCatchItemFunction(Element& Domain, Element& Range);

	extern Map BootstrapSelectCatchItem;

	// BootstrapPrepareConstructItem：判定可否替换并产出构造输入——
	// 选首个 SMRP 包 BMIR（否则首个 SLM 包 BMIR），物化 SLM。
	// Domain = {Item, KRSPDZ}；Range = {NodeAddr副本, 匹配包副本(仅SMRP),
	// 物化SLM, Bool 可替换}。
	bool BootstrapPrepareConstructItemFunction(Element& Domain, Element& Range);

	extern Map BootstrapPrepareConstructItem;

	// BootstrapSFLoadParameters：参数字典装载+二次加工（SMRP 并包/
	// CopyParameterInformation+NormalInformation 双路分派）。
	// Domain = 匹配包元素（可空）；Range = 工厂元素（就地改参数字典）。
	bool BootstrapSFLoadParametersFunction(Element& Domain, Element& Range);

	extern Map BootstrapSFLoadParameters;

	// BootstrapFillInspireContext：SL_MPContext 拷贝+全参数填 Inspire 语境。
	// Domain = SLM 元素；Range = 工厂元素（就地改语境字典）。
	bool BootstrapFillInspireContextFunction(Element& Domain, Element& Range);

	extern Map BootstrapFillInspireContext;

	// BootstrapAdoptSolutionKeys：解法登录/登出键逐元素深拷贝（防 SF 释放悬空）。
	// Domain 空；Range = 解法元素。
	bool BootstrapAdoptSolutionKeysFunction(Element& Domain, Element& Range);

	extern Map BootstrapAdoptSolutionKeys;

	// BootstrapPostIf：脚本分支原语——Bool 为真时挂起一个 MapInformation=Key
	// 的挂起节点。Domain = {KRSPDZ, Bool, Key}；Range = 预建 UInt——新地址。
	bool BootstrapPostIfFunction(Element& Domain, Element& Range);

	extern Map BootstrapPostIf;

	// BootstrapInspireRearm：主循环再入门——特殊问答流图上仍存在挂起节点
	// （未处理的启发性父问题）时，以给定 MapInformation 再登录一个挂起节点
	// （主循环入口），供下一次捕获-分派迭代展开；无挂起则不再登录（图排空
	// 后专用引擎自然 PDZ_End 终止）。
	// Domain = {KRSPDZ(专用引擎), LoopNodeInformation}；Range = 预建 Bool——
	// 是否登录了再入节点。
	bool BootstrapInspireRearmFunction(Element& Domain, Element& Range);

	extern Map BootstrapInspireRearm;

	// BootstrapInspireWindDown：逐层退出第一层——特殊问答流图排空
	// （无启发性挂起、Tractable 链仅余本节点）后按 APosted/BPosted
	// 标志依次抛"收尾A/收尾B"键控节点，各自附挂循环再入节点；
	// 全毕返回假（不再抛节点），末级由注销B置引擎 Exit 标志。
	// Domain = {引擎, 循环键, 收尾A键, 收尾B键, 自身键, APosted,
	//           ADone, BPosted, BDone}；Range = Bool。
	bool BootstrapInspireWindDownFunction(Element& Domain, Element& Range);

	extern Map BootstrapInspireWindDown;

	// BootstrapWaitInspireDrain：排空门——自旋等在飞执行数降至阈值，
	// 收尾解法链首用其保证后续释放节点运行时无并发迭代存活。
	bool BootstrapWaitInspireDrainFunction(Element& Domain, Element& Range);

	extern Map BootstrapWaitInspireDrain;

	// 沙盒宿主注册 QFM 让位原语（SvcSandboxWaitYield），
	// 供等待型节点轮询间隙释放内层锁；未注册时退化为普通睡眠。
	void BootstrapWaitYieldHookSet(bool (*Fn)(void));

	// BootstrapSetEngineExit：置引擎 KRSPDZ_Exit 标志（Bool，
	// 初始为假）——标志为真时零轮询机主循环逐层退出。
	// Domain = KRSPDZ 引擎元素。
	bool BootstrapSetEngineExitFunction(Element& Domain, Element& Range);

	extern Map BootstrapSetEngineExit;

	// BootstrapSetBool：置 Bool 元素为真（收尾解法置完成标志）。
	// Domain 为 Bool 元素本体（叶子就地写）。
	bool BootstrapSetBoolFunction(Element& Domain, Element& Range);

	extern Map BootstrapSetBool;

	// BootstrapClearBool：置 Bool 为假——busy 信号量复位原语，
	// 与 BuildKeyed 锁内 CAS 配对保证共享工作槽解法串行。
	bool BootstrapClearBoolFunction(Element& Domain, Element& Range);

	extern Map BootstrapClearBool;
extern Map BootstrapSemTryAcquire;
extern Map BootstrapSemRelease;

	// 在飞信号量（按键串行化活跃链，仅沙盒 inspire.start 门控启用）：
	// 启发筛选节点命中后 Busy 检测；自举构建认领前原子 Acquire；
	// 解法链尾 BootstrapSemRelease 复位；超时未释放按看门狗清零。
	void BootstrapInspireSemGateSet(bool On);
	bool BootstrapInspireSemGateOn();
	void BootstrapInspireSemResetAll();
	// 帧数上限门控计数清零（每次 inspire.start 调用，避免跨轮计数残留
	// 导致同键方案被上轮计数立刻拦停）。
	void BootstrapPostGateReset();
	// 看门狗聚合救援：BsSem/DbgScope/HealBuilt/PosterSLM/PostSLMPrepare 五锁
	// 的孤儿（持锁线程死）与计数中毒（SEH 跳展开）复位——防分发器冻结。
	void BootstrapWatchdogRescue();
	bool BootstrapInspireSemBusyEl(Element& KeyEl);
	bool BootstrapInspireSemAcquireEl(Element& KeyEl);
	void BootstrapInspireSemReleaseEl(Element& KeyEl);
	// 链尾释放（自举负责）：构建成功登记本链节点集合，引擎泵尾统一判定
	// 「全部落定」后释放该键——方案脚本不再自带 BootstrapSemRelease 收尾。
	void BootstrapSemWatchChain(const std::string& Key, Element& AddNodes);
	void BootstrapSemWatchChain(const std::string& Key,
		const std::vector<unsigned int>& Nodes);
	void BootstrapSemSweepReleases(Element& Engine);
	void BootstrapSemWatchClear();
	// ===== 调试作用域（系统调试只关注投递任务链及其启发出的新链）=====
	// 任务键集合 + 每次构建的节点区间与参数名；sandbox.step 据此过滤
	// qflow（问答流图）与 vars（参数快照），只看本次投递任务的链。
	struct BootstrapDbgScopeNodeSnap {
		unsigned int Addr;
		std::string MI;
		std::vector<unsigned int> Ante;
		// 构建时 MapActiveState 全值（含 QN_Inspire 0x100 启发位）——
		// 前端据此把启发占位/替换点专门渲染。
		unsigned int Flags = 0;
	};
	struct BootstrapDbgScopeVarRow {
		std::string Name;
		std::shared_ptr<Element> Key;
		unsigned int Mode = 2; // DomainInformationLoginoutTypeName: 0=Login,1=Logout,2=Common,3=LoginOut
	};
	struct BootstrapDbgScopeBuildRec {
		std::string Key;
		unsigned int Start;
		unsigned int End;
		unsigned int ReplaceAddr = UINT_MAX;
		std::vector<std::string> Params;
		std::vector<BootstrapDbgScopeNodeSnap> Nodes;
		std::vector<BootstrapDbgScopeVarRow> Vars;
	};
	// 投递记录：每次 PostInspireQuestion 成功挂入的 Pending 父节点
	// （键 + 节点地址）——链渲染据此把"投递→被替换"过程画进任务链。
	struct BootstrapDbgScopePostRec {
		std::string Key;
		unsigned int Addr;
		unsigned int Tick;
		unsigned int Poster = 0;
	};
	void BootstrapDbgScopeReset();
	void BootstrapDbgScopeAddKeyEl(Element& KeyEl);
	void BootstrapDbgScopeNoteBuild(Element& KeyEl, unsigned int Start,
		unsigned int End, Element& SLM, Element& QFM,
		const std::vector<unsigned int>& Addrs,
		unsigned int ReplaceAddr = UINT_MAX);
	void BootstrapDbgScopeSnapshot(std::vector<std::string>& Keys,
		std::vector<BootstrapDbgScopeBuildRec>& Builds,
		std::vector<BootstrapDbgScopePostRec>& Posts);
	void BsDbgScopePostSetPoster(unsigned int Addr, unsigned int Poster);
	void BsDbgScopeNoteKeyedPost(const std::string& Key,
		unsigned int Addr, unsigned int Poster);

	// 串行门控：投递占位接入"投递者→后继"之间——poster.PostQuestionOrder
	// 移交占位节点、各后继 ante 槽 {poster} 改写为 {占位}。SolutionReplace
	// 摘除占位时按既有 PA 重接把后继 ante 指向子图 P 边界，父图后继从而
	// 等待子图全解（期八前：占位孤立挂载，后继在投递完成后立即推进）。
	void BsSplicePosterPlaceholder(Element& Engine,
		unsigned int PosterAddr, unsigned int PendAddr);
	bool BsSplicePosterPlaceholderGuarded(Element& Engine,
		unsigned int PosterAddr, unsigned int PendAddr);


	// BootstrapReleaseByType：按类型释放元素——收尾解法以此释放
	// 语境内积累的工作元素。已知复合类型走对应 Release*
	// （SLM/SF/Solution/SMRP）；一般元素序递归释放子元素；
	// 平铺元素直接 ReleaseElement。仅限拥有权元素，视图禁传。
	// Domain 为待释放元素本体。
	bool BootstrapReleaseByTypeFunction(Element& Domain, Element& Range);

	extern Map BootstrapReleaseByType;

	// BootstrapSettleCatchItem：分派结算——所选条目不可替换时，将其挂起
	// 节点从 Pending 链摘除、置 QN_Untractable 并挂 Untractable 链尾，
	// 使不可处理节点不再阻塞图排空/收尾推进。
	// Domain = {KRSPDZ, Buildable(Bool), NodeAddr(UInt)}。
	bool BootstrapSettleCatchItemFunction(Element& Domain, Element& Range);

	extern Map BootstrapSettleCatchItem;

	// BootstrapConstructInspireSolution：初始化用——不经捕获匹配，直接以
	// 解法档案超索引物化解释管理器并装配登录（供初始化脚本生成主循环首体）。
	// Domain = {SolutionSI, KRSPDZ(专用引擎), AddressCreater}；
	// Range = 预建 UInt——成功登录的解数（0/1）。
	namespace BootstrapConstructInspireSolution_Struct {
		constexpr unsigned int BCIS_SolutionSI			= 0;
		constexpr unsigned int BCIS_KRSPDZ				= 1;
		constexpr unsigned int BCIS_AddressCreater		= 2;

		constexpr unsigned int BCIS_OrderSize			= 3;
	}

	bool BootstrapConstructInspireSolutionFunction(Element& Domain, Element& Range);

	extern Map BootstrapConstructInspireSolution;

	// BootstrapDriveInspireEngine：驱动专用引擎递归主循环直到 PDZ_End
	// （返回后特殊问答流图已排空——主循环终止）。
	// Domain = {KRSPDZ(专用引擎)}。
	bool BootstrapDriveInspireEngineFunction(Element& Domain, Element& Range);

	extern Map BootstrapDriveInspireEngine;

	// BootstrapConstructInspireSLMSolution：初始化用变体——匹配包直接是
	// 内存中的解释管理器（脚本编译产物），不走档案物化。
	// Domain = {解释管理器, KRSPDZ, AddressCreater}；Range = 产解计数 UInt。
	bool BootstrapConstructInspireSLMSolutionFunction(Element& Domain, Element& Range);

	extern Map BootstrapConstructInspireSLMSolution;

	// 脚本名 → Map 私有检索集：编排 Map 名称未进 ESM_Lib_NameOrder
	// （编译期扁平表整体移位不可行），经 KRSPDZ 私有映射检索器
	// （KRSPDZ_PMapSet + 私有选择 Map）完成名称流 → Map 元素解析，
	// 命中优先于通用检索器/ESMLib 链。
	// BootstrapScriptMapSelect：Domain={MapInformation, PMapSet}，
	// Range=命中的 Map 元素视图。
	bool BootstrapScriptMapSelectFunction(Element& Domain, Element& Range);

	extern Map BootstrapScriptMapSelect;

	// 平铺 {名称流, Map元素}×N 序（进程级单例）。
	extern Element BootstrapScriptPMapSet;

	// BootstrapInstallScriptMapSet：在指定引擎上安装私有映射检索集
	// （Domain 空，Range=KRSPDZ；幂等——PMapSet 槽非空跳过）。
	bool BootstrapInstallScriptMapSetFunction(Element& Domain, Element& Range);

	extern Map BootstrapInstallScriptMapSet;

	namespace IntentionalityCreater {
		bool FstreamReadInformationStructInformationFunction(Element& Domain, Element& Range);

		extern Map FstreamReadInformationStructInformation;

		bool FstreamReadInformationSubEESInformationFunction(Element& Domain, Element& Range);

		extern Map FstreamReadInformationSubEESInformation;

		bool BootstrapFstreamReadInformationInformationFunction(Element& Domain, Element& Range);

		extern Map BootstrapFstreamReadInformationInformation;

		bool CreateIntentionality_SBIIAOIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBIIAOI;

		// "自举构建用解决方案"质性类型意向性对象（SI = ISIOffset+BootstrapInspireSolution）。
		// 仅写一个序偶 {ShowStream → GBK 名称流}——高区保留质性类型无需 CannedData。
		// 供自举知识库重建路径调用；已存在对象文件时调用将覆盖同名文件。
		bool CreateIntentionality_BootstrapInspireSolutionFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_BootstrapInspireSolution;

		bool CreateIntentionality_SBCNMIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBCNMI;

		bool CreateIntentionality_SBCNSIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBCNSI;

		bool CreateIntentionality_SBCNIIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBCNII;

		bool CreateIntentionality_SBCNILIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBCNILI;

		bool CreateIntentionality_SBILIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBILI;

		bool CreateIntentionality_SBIAOIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBIAOI;

		bool RecursionFstreamGetInformationStructFunction(Element& Domain, Element& Range);

		extern Map RecursionFstreamGetInformationStruct;

		bool RecursionPutInformationStructStreamFunction(Element& Domain, Element& Range);

		extern Map RecursionPutInformationStructStream;

		bool CreateIntentionality_SBCNISIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBCNISI;

		bool CreateIntentionality_SBCNISEESIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBCNISEESI;

		bool CreateIntentionality_SBCNIIIFunction(Element& Doamin, Element& Range);

		extern Map CreateIntentionality_SBCNIII;

		bool CreateIntentionality_SBILSIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBILSI;

		bool CreateIntentionality_SBILSEESIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBILSEESI;

		bool CreateIntentionality_SBILIIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBILII;

		bool CreateIntentionality_SBICNMIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBICNMI;

		bool CreateIntentionality_SBICNSIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBICNSI;

		bool CreateIntentionality_SBICNIIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBICNII;

		bool CreateIntentionality_SBICNILIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBICNILI;

		bool CreateIntentionality_SBICNISIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBICNISI;

		bool CreateIntentionality_SBICNISEESIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBICNISEESI;

		bool CreateIntentionality_SBICNIIIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBICNIII;

		bool CreateIntentionality_SBIILIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBIILI;

		bool CreateIntentionality_SBIILSIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBIILSI;

		bool CreateIntentionality_SBIILSEESIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBIILSEESI;

		bool CreateIntentionality_SBIILIIFunction(Element& Domain, Element& Range);
		
		extern Map CreateIntentionality_SBIILII;

		bool CreateIntentionality_SBRIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBRI;

		bool CreateIntentionality_SBRISIFunction(Element & Domain, Element & Range);

		extern Map CreateIntentionality_SBRISI;

		bool CreateIntentionality_SBRISEESIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBRISEESI;

		bool CreateIntentionality_SBRIIIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBRIII;

		bool CreateIntentionality_SBRLIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBRLI;

		bool CreateIntentionality_SBRLISIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBRLISI;

		bool CreateIntentionality_SBRLISEESIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBRLISEESI;

		bool CreateIntentionality_SBRLIIIFunction(Element& Domain, Element& Range);
		
		extern Map CreateIntentionality_SBRLIII;

		// Plugin-private knowledge-base object dictionary (ISID): records the plugin
		// object super-index range, persisted as the BootstrapSIID intentionality object.
		bool CreateBootstrapIntentionalitySuperIndexDictionariesFunction(Element& Domain, Element& Range);

		extern Map CreateBootstrapIntentionalitySuperIndexDictionaries;

		// Load: read the dictionary object -> ISID structure (for CoreKRSManager mount).
		bool OpenBootstrapIntentionalitySuperIndexDictionariesFunction(Element& Domain, Element& Range);

		extern Map OpenBootstrapIntentionalitySuperIndexDictionaries;
	}

	namespace IntentionalityKnowledge_Test {
		bool CreateSolutionBootstrapKnowledgeFunction(Element& Domain, Element& Range);

		extern Map CreateSolutionBootstrapKnowledge;
	}

	namespace Code_Test {
		bool SolutionBootstrapBaseTestFunction(Element& Domain, Element& Range);

		extern Map SolutionBootstrapBaseTest;
	}
}