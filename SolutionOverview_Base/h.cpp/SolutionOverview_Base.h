#pragma once
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"OverviewPluginABI.h"
#include<string>
#include<vector>

namespace Q_A {

	struct CatalogSolutionInfo {
		std::string Stem;
		std::string LowerStem;
		std::string LanRelPath;
		std::string PiRelPath;
		std::string InferredRole;
		std::string RegistryChannels;
		bool InBootstrapDict = false;
		bool InMatchManager = false;
		bool InBranchFilter = false;
		bool InDbgRoute = false;
	};

	struct SolutionOverviewRecordView {
		bool FoundInCatalog = false;
		bool FoundInIntentionality = false;
		std::string Name;
		std::string Title;
		std::string SolutionRole;
		std::string OwnerKBId;
		std::string OwnerKBName;
		std::string OverviewKBId;
		std::string OverviewKBName;
		bool OverviewKBMounted = false;
		unsigned int SolutionEntitySI = 0;
		unsigned int OverviewEntitySI = 0;
		unsigned int ScriptEntitySI = 0;
		unsigned int RegistryInstanceSI = 0;
		unsigned int OwnerAnchorSI = 0;
		unsigned int ArchiveRootSI = 0;
		std::string RegistryChannels;
		std::string PreSignature;
		std::string InputElements;
		std::string OutputElements;
		std::string TaskSummary;
		std::string DecompositionFlow;
		std::string AtomicMaps;
		std::string SubSolutions;
		std::string DbgReplaceStem;
		std::string LanPath;
		std::string PiPath;
		std::string ManualPath;
		std::string ManualTitle;
		bool LanExistsOnDisk = false;
		bool ManualExistsOnDisk = false;
	};

	struct SolutionOverviewAuditSummary {
		bool Ok = false;
		unsigned int TotalCatalogSolutions = 0;
		unsigned int CoveredInIntentionality = 0;
		unsigned int CoveredScriptOnDisk = 0;
		unsigned int CoveredManualOnDisk = 0;
		unsigned int MissingOverviewCount = 0;
		unsigned int BrokenScriptCount = 0;
		unsigned int BrokenManualCount = 0;
		unsigned int OverviewKBCount = 0;
		unsigned int CountBootstrapDict = 0;
		unsigned int CountMatchManager = 0;
		unsigned int CountBranchFilter = 0;
		unsigned int CountDbgRoute = 0;
		std::vector<std::string> MissingSolutions;
		std::vector<std::string> BrokenSolutions;
	};

	void SolutionOverviewInvalidateCache();
	void SolutionOverviewEnumCatalog(const std::string& FilterRole, std::vector<CatalogSolutionInfo>& Out);
	bool SolutionOverviewQueryImpl(const std::string& SolutionName, SolutionOverviewRecordView& Out);
	bool SolutionOverviewAuditImpl(const std::string& ScopeFilter, SolutionOverviewAuditSummary& Out);
	std::string SolutionOverviewRecordToJson(const SolutionOverviewRecordView& R);

	bool SolutionCatalogEnumFunction(Element& Domain, Element& Range);
	bool SolutionOverviewQueryFunction(Element& Domain, Element& Range);
	bool SolutionOverviewSyncFunction(Element& Domain, Element& Range);
	bool SolutionOverviewAuditFunction(Element& Domain, Element& Range);

}

extern "C" {
	__declspec(dllexport) extern Q_A::Map SolutionCatalogEnum;
	__declspec(dllexport) extern Q_A::Map SolutionOverviewQuery;
	__declspec(dllexport) extern Q_A::Map SolutionOverviewSync;
	__declspec(dllexport) extern Q_A::Map SolutionOverviewAudit;

	__declspec(dllexport) void QaSolutionOverviewAttachHost(const QaOverviewHostApi* Api);
	__declspec(dllexport) void QaSolutionOverviewInvalidateCache(void);
	__declspec(dllexport) void QaSolutionOverviewEnumCatalogC(const char* RoleFilter, QaCatalogSolutionCb Cb, void* UserCtx);
	__declspec(dllexport) int  QaSolutionOverviewQueryC(const char* SolName, QaSolutionOverviewRecordCb Cb, void* UserCtx);
	__declspec(dllexport) int  QaSolutionOverviewAuditC(const char* Scope, QaSolutionOverviewAuditCb Cb, void* UserCtx);
}
