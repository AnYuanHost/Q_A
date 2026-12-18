#pragma once
#include"E_S_M/h.cpp/E_S_M.h"
#include<string>
#include<vector>

namespace Q_A {
	bool OpenIntentionalitySuperIndexDictionariesFunction(Element& Domain, Element& Range);

	extern Map OpenIntentionalitySuperIndexDictionaries;

	bool UpdateIntentionalitySuperIndexDictionariesFunction(Element& Domain, Element& Range);

	extern Map UpdateIntentionalitySuperIndexDictionaries;

	bool CoreKRSDictionariesSingleCMDMainPrintfFunction(Element& Domain, Element& Range);

	extern Map CoreKRSDictionariesSingleCMDMainPrintf;

	bool CoreKRSDictionariesSingleCMDMainFunction(Element& Domain, Element& Range);

	extern Map CoreKRSDictionariesSingleCMDMain;

	bool CoreKRSQualitySelectCMDFunction(Element& Domain, Element& Range);

	extern Map CoreKRSQualitySelectCMD;

	// 标准启动流程：定位启动解决方案意向性对象（内核基础信息实例
	// CoreKRSStartupSolution 槽的质料）。Domain = Environment；
	// Range 得解决方案超索引独立副本，未配置则为空元素。
	bool CoreKRSReadStartupSolutionFunction(Element& Domain, Element& Range);

	extern Map CoreKRSReadStartupSolution;

	// 标准启动流程的卸载阶段：逐登记项持久化运行时依赖序并卸载各
	// 知识库语境（内核语境跳过）。Domain = Environment。
	bool CoreKRSUnloadDictionariesFunction(Element& Domain, Element& Range);

	extern Map CoreKRSUnloadDictionaries;

	// 内核知识库管理启动：构造字典与管理元素本体并注册进系统语境
	// （8Bit 引用 Quote_CoreKRSDictionaries / Quote_CoreKRSManager，
	// 本体移交系统语境）。Domain = Environment，Initiator 阶段调用。
	bool CoreKRSInitializeManagementFunction(Element& Domain, Element& Range);

	extern Map CoreKRSInitializeManagement;

	// 内核知识库管理装载：组装 {字典超索引, 字典, 管理元素}（环境槽视图）
	// 调 LoadCoreKRSDictionariesCMD。Domain = Environment。
	bool LoadCoreKRSManagementFunction(Element& Domain, Element& Range);

	extern Map LoadCoreKRSManagement;

	// 自举构建字典管理装载分派：经 ESMLib 名称序把插件编排 Map
	// "BootstrapLoadInspireDictionaries" 解析为元素并激活——
	// 插件内部确保固定语境（BootstrapInspireContext::ContextSI）与
	// Inspire BSDM 注册存在，并遍历 CoreKRSDictionaries 装载各库
	// 挂接的特殊解决方案字典。名称未解析/指针槽未桥接时静默跳过
	// （DLL 符号表桥接就位后自动生效），不视为主流程失败。
	// Domain = Environment。Range 预建 UInt = 新装载条数（跳过时为 0）。
	bool BootstrapInspireDictionariesDispatchFunction(Element& Domain, Element& Range);

	// 内核知识库管理落盘：组装同上调 UpdateCoreKRSDictionariesCMD。
	// Domain = Environment。
	bool UpdateCoreKRSManagementFunction(Element& Domain, Element& Range);

	extern Map UpdateCoreKRSManagement;

	bool CoreKRSIntentionalityCMDMainFunction(Element& Domain, Element& Range);

	extern Map CoreKRSIntentionalityCMDMain;

	bool LoadCoreKRSDictionariesCMDFunction(Element& Domain, Element& Range);

	extern Map LoadCoreKRSDictionariesCMD;

	bool ShowCoreKRSDictionariesCMDFunction(Element& Domain, Element& Range);

	extern Map ShowCoreKRSDictionariesCMD;

	bool LoginCoreKRSDictionariesCMDFunction(Element& Domain, Element& Range);

	extern Map LoginCoreKRSDictionariesCMD;

	bool InitializeNewCoreKRSIntentionalityCMDFunction(Element& Domain, Element& Range);

	extern Map InitializeNewCoreKRSIntentionalityCMD;

	bool LogoutCoreKRSDictionariesCMDFunction(Element& Domain, Element& Range);

	extern Map LogoutCoreKRSDictionariesCMD;

	bool SelectCoreKRSDictionariesCMDFunction(Element& Domain, Element& Range);

	extern Map SelectCoreKRSDictionariesCMD;

	bool UpdateCoreKRSDictionariesCMDFunction(Element& Domain, Element& Range);

	extern Map UpdateCoreKRSDictionariesCMD;

	bool ReconstructCoreKRSDictionariesCMDFunction(Element& Domain, Element& Range);

	extern Map ReconstructCoreKRSDictionariesCMD;

	// 非交互式内核知识库登记（服务宿主链路用）：等价
	// LoginCoreKRSDictionariesCMD 的 New 分支（免 std::cin）。
	// Domain = Environment；Range = {登记名流, 文件夹地址流,
	// 相对地址流, Dll地址流, 回填UInt}。完成：分配登记项SI →
	// 字典/管理器登记 → 建入口对象+启动信息链 → 依赖优先挂载语境 →
	// 语境记录刷新 → 字典落盘。Range[4] 回填登记项超索引的 UInt。
	bool CoreKRSRegisterServiceFunction(Element& Domain, Element& Range);

	// 非交互式内核知识库注销：等价 LogoutCoreKRSDictionariesCMD
	// （免 std::cin）。Domain = Environment；
	// Range = {登记项超索引(UInt), 回填Bool}。完成：运行时语境卸载 →
	// 入口链递归注销 → 字典/管理器摘除 → 字典落盘。库文件夹保留不删。
	bool CoreKRSUnregisterServiceFunction(Element& Domain, Element& Range);
	bool CoreKRSEnsureContextServiceFunction(Element& Domain, Element& Range);

	// 非交互式内核知识库挂载：Range = {登记项超索引(UInt), 回填Bool}。
	// 登记未挂载项执行依赖优先挂载 + 语境记录刷新 + 字典落盘。
	bool CoreKRSMountServiceFunction(Element& Domain, Element& Range);

	// 非交互式库语境意向性对象操作：
	// Range = {Op UInt, EntrySI UInt, ObjSI UInt, QualitySI UInt, Data流, Out UInt}
	//   Op1 新建对象(ISID顶+1分配,Data非空写ShowStream,Out回填新SI)
	//   Op2 删除对象   Op3 置槽材料   Op4 删槽
	bool CoreKRSObjectOpServiceFunction(Element& Domain, Element& Range);
	bool CoreKRSUnmountSingleServiceFunction(Element& Domain, Element& Range);

	// 跨库质性引用：Range={当前库登记项SI, 目标库指示SI, 目标对象SI}
	// → Range[3] 回填本库符号 SI（表单初始化/依赖补登/符号注册一体）。
	bool CoreKRSQualityXrefServiceFunction(Element& Domain, Element& Range);

	bool CoreKRSMaterialTypeQueryServiceFunction(Element& Domain, Element& Range);


	// 非交互式登记项信息查询：Range = {EntrySI UInt, 文件夹流(回填),
	// 名流(回填), 挂载Bool(回填)}。
	bool CoreKRSEntryInfoServiceFunction(Element& Domain, Element& Range);

	// 登记项是否合并存储：Range = {EntrySI UInt, 回填Bool}。
	bool CoreKRSIsMergedEntryServiceFunction(Element& Domain, Element& Range);

	// 多文件库 → 合并单文件转换：Range = {EntrySI UInt, 回填Bool done}。
	bool CoreKRSMergeKRSStorageFunction(Element& Domain, Element& Range);

	// 非交互式知识库依赖声明写入并持久化：Domain = Environment；
	// Range = {EntrySI UInt, DepUIntOrder ElementOrder[UInt]}。
	bool CoreKRSSetDependServiceFunction(Element& Domain, Element& Range);

	// ===== 外部条目字典配置（kb_catalog.json）与内核 65558 种子解耦接口 =====
	void CoreKRSMarkEntryAsSeed(unsigned int EntryU, bool IsSeed);
	bool CoreKRSIsEntrySeed(unsigned int EntryU);
	void CoreKRSSetDeferNonSeedCatalogMount(bool Defer);
	unsigned int CoreKRSMountAutoCatalogEntries(Element& Domain);
	unsigned int CoreKRSMountDeferredCatalogEntries(Element& Domain,
		const volatile bool* AbortFlag = nullptr, unsigned int YieldEveryN = 2);
	bool CoreKRSCatalogEnsureInMemoryEntry(Element& Domain, unsigned int EntryU,
		const std::string& NameUtf8, const std::string& Folder,
		const std::string& Relative, unsigned int DictSIU,
		const std::string& DllAddr, const std::vector<unsigned int>& Depends);
	bool CoreKRSCatalogMountContextOnly(Element& Domain, unsigned int EntryU,
		unsigned int& OutContextU, unsigned int& OutOffsetU);
	bool CoreKRSCatalogBridgeDllOnly(Element& Domain, unsigned int EntryU,
		unsigned int KRSOffset, bool& OutDllLoaded);
	bool CoreKRSCatalogUnbridgeDllOnly(Element& Domain, unsigned int EntryU);
	bool CoreKRSCatalogUnmountContextOnly(Element& Domain, unsigned int EntryU,
		bool RemoveFromInMemoryDict = false);

	// ===== 0基知识库统一跨库引用符号表解析与驻留接口 =====
	// 格式：<SI(LocalSymU)> -> <[u32 len1][SI(TargetKRSU)][u32 len2][SI(TargetObjU)]>，
	// 符号表实例对象挂接在各库对象 4（BaseInformation）质性 CoreKRSCrossSymbolHook (0x8100) 槽上。
	bool CoreKRSResolveCrossSymbolInContext(Element& EES, unsigned int ContextU,
		unsigned int LocalSymU, unsigned int& OutTargetKRSU, unsigned int& OutTargetObjU);
	bool CoreKRSFindLocalSymbolForTargetInContext(Element& EES, unsigned int ContextU,
		unsigned int TargetKRSU, unsigned int TargetObjU, unsigned int& OutLocalSymU);
	bool CoreKRSResolveKRSContextUInt(Element& Domain, unsigned int TargetKRSU,
		unsigned int& OutContextU);
	bool CoreKRSInternCrossSymbolInEntry(Element& Domain, unsigned int EntryU,
		unsigned int TargetKRSU, unsigned int TargetObjU, unsigned int& OutLocalSymU);

	bool CoreKRSManagerCMDMainPrintfFunction(Element& Domain, Element& Range);

	extern Map CoreKRSManagerCMDMainPrintf;

	bool CoreKRSManagerCMDMainFunction(Element& Domain, Element& Range);

	extern Map CoreKRSManagerCMDMain;

	bool DictionariesCMDMainPrintfFunction(Element& Domain, Element& Range);

	extern Map DictionariesCMDMainPrintf;

	bool DictionariesCMDMainFunction(Element& Domain, Element& Range);

	extern Map DictionariesCMDMain;
}