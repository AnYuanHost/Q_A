#pragma once
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"OverviewPluginABI.h"
#include<string>
#include<vector>

namespace Q_A {

	struct KernelRegisteredMapInfo {
		std::string Name;
		std::string DomainSet;
		std::string RangeSet;
		bool InKRSPDZBuiltin = false;
		bool InPMapSet = false;
		bool InUMapSet = false;
		bool InESMLib = false;
		unsigned int ESMSlot = 0xFFFFFFFFu;
		unsigned int UMSTableSI = 0u;
		std::string SearcherChannels;
	};

	struct MapOverviewRecordView {
		bool FoundInSearchers = false;
		bool FoundInIntentionality = false;
		std::string Name;
		std::string Title;
		std::string ProviderKBId;
		std::string ProviderKBName;
		std::string OverviewKBId;
		std::string OverviewKBName;
		bool OverviewKBMounted = false;
		unsigned int MapEntitySI = 0;
		unsigned int OverviewEntitySI = 0;
		unsigned int ManualEntitySI = 0;
		unsigned int SearcherInstanceSI = 0;
		unsigned int ProviderAnchorSI = 0;
		std::string SearcherChannels;
		std::string DomainSet;
		std::string RangeSet;
		std::string DomainElements;
		std::string RangeElements;
		std::string TaskSummary;
		std::string TaskMechanism;
		std::string LanTemplate;
		std::string ManualPath;
		std::string ManualTitle;
		bool ManualExistsOnDisk = false;
	};

	struct MapOverviewAuditSummary {
		bool Ok = false;
		unsigned int TotalRegisteredMaps = 0;
		unsigned int CoveredInIntentionality = 0;
		unsigned int CoveredManualOnDisk = 0;
		unsigned int MissingOverviewCount = 0;
		unsigned int BrokenManualCount = 0;
		unsigned int CountKRSPDZBuiltin = 0;
		unsigned int CountPMapSet = 0;
		unsigned int CountUMapSet = 0;
		unsigned int CountESMLib = 0;
		unsigned int OverviewKBCount = 0;
		std::vector<std::string> MissingMaps;
		std::vector<std::string> BrokenManualMaps;
	};

	void MapOverviewInvalidateCache();
	void MapOverviewEnumKernelSearchers(const std::string& FilterSearcher, std::vector<KernelRegisteredMapInfo>& Out);
	bool MapOverviewQueryImpl(const std::string& MapName, MapOverviewRecordView& Out);
	bool MapOverviewAuditImpl(const std::string& ScopeFilter, MapOverviewAuditSummary& Out);
	std::string MapOverviewRecordToJson(const MapOverviewRecordView& R);

	// Q_A Map Primitives for MapOverview_KRS (0x5F0000)
	bool MapSearcherEnumFunction(Element& Domain, Element& Range);
	bool MapOverviewQueryFunction(Element& Domain, Element& Range);
	bool MapOverviewSyncFunction(Element& Domain, Element& Range);
	bool MapOverviewAuditFunction(Element& Domain, Element& Range);

}

extern "C" {
	__declspec(dllexport) extern Q_A::Map MapSearcherEnum;
	__declspec(dllexport) extern Q_A::Map MapOverviewQuery;
	__declspec(dllexport) extern Q_A::Map MapOverviewSync;
	__declspec(dllexport) extern Q_A::Map MapOverviewAudit;

	__declspec(dllexport) void QaMapOverviewAttachHost(const QaOverviewHostApi* Api);
	__declspec(dllexport) void QaMapOverviewInvalidateCache(void);
	__declspec(dllexport) void QaMapOverviewEnumSearchersC(const char* Filter, QaOverviewEnumHostMapsCb Cb, void* UserCtx);
	__declspec(dllexport) int  QaMapOverviewQueryC(const char* MapName, QaMapOverviewRecordCb Cb, void* UserCtx);
	__declspec(dllexport) int  QaMapOverviewAuditC(const char* Scope, QaMapOverviewAuditCb Cb, void* UserCtx);
}
