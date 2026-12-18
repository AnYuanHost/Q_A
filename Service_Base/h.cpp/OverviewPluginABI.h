#pragma once

#ifdef __cplusplus
extern "C" {
#endif

struct QaOverviewCatalogItemC {
	const char* KBId;
	const char* Name;
	int IsSeed;
	int IsLocalized;
	int IsMounted;
};

struct QaOverviewRegisteredMapC {
	const char* Name;
	const char* DomainSet;
	const char* RangeSet;
	const char* SearcherChannels;
	int InKRSPDZBuiltin;
	int InPMapSet;
	int InUMapSet;
	int InESMLib;
	unsigned int ESMSlot;
	unsigned int UMSTableSI;
};

struct QaMapOverviewRecordC {
	int FoundInSearchers;
	int FoundInIntentionality;
	const char* Name;
	const char* Title;
	const char* ProviderKBId;
	const char* ProviderKBName;
	const char* OverviewKBId;
	const char* OverviewKBName;
	int OverviewKBMounted;
	unsigned int MapEntitySI;
	unsigned int OverviewEntitySI;
	unsigned int ManualEntitySI;
	unsigned int SearcherInstanceSI;
	unsigned int ProviderAnchorSI;
	const char* SearcherChannels;
	const char* DomainSet;
	const char* RangeSet;
	const char* DomainElements;
	const char* RangeElements;
	const char* TaskSummary;
	const char* TaskMechanism;
	const char* LanTemplate;
	const char* ManualPath;
	const char* ManualTitle;
	int ManualExistsOnDisk;
};

struct QaMapOverviewAuditC {
	int Ok;
	unsigned int TotalRegisteredMaps;
	unsigned int CoveredInIntentionality;
	unsigned int CoveredManualOnDisk;
	unsigned int MissingOverviewCount;
	unsigned int BrokenManualCount;
	unsigned int CountKRSPDZBuiltin;
	unsigned int CountPMapSet;
	unsigned int CountUMapSet;
	unsigned int CountESMLib;
	unsigned int OverviewKBCount;
	unsigned int MissingSampleCount;
	const char* const* MissingSample;
	unsigned int BrokenManualSampleCount;
	const char* const* BrokenManualSample;
};

struct QaCatalogSolutionC {
	const char* Stem;
	const char* InferredRole;
	const char* LanRelPath;
	const char* PiRelPath;
	const char* RegistryChannels;
};

struct QaSolutionOverviewRecordC {
	int FoundInCatalog;
	int FoundInIntentionality;
	const char* Name;
	const char* Title;
	const char* SolutionRole;
	const char* OwnerKBId;
	const char* OwnerKBName;
	const char* OverviewKBId;
	const char* OverviewKBName;
	int OverviewKBMounted;
	unsigned int SolutionEntitySI;
	unsigned int OverviewEntitySI;
	unsigned int ScriptEntitySI;
	unsigned int RegistryInstanceSI;
	unsigned int OwnerAnchorSI;
	unsigned int ArchiveRootSI;
	const char* RegistryChannels;
	const char* PreSignature;
	const char* InputElements;
	const char* OutputElements;
	const char* TaskSummary;
	const char* DecompositionFlow;
	const char* AtomicMaps;
	const char* SubSolutions;
	const char* DbgReplaceStem;
	const char* LanPath;
	const char* PiPath;
	const char* ManualPath;
	const char* ManualTitle;
	int LanExistsOnDisk;
	int ManualExistsOnDisk;
};

struct QaSolutionOverviewAuditC {
	int Ok;
	unsigned int TotalCatalogSolutions;
	unsigned int CoveredInIntentionality;
	unsigned int CoveredScriptOnDisk;
	unsigned int CoveredManualOnDisk;
	unsigned int MissingOverviewCount;
	unsigned int BrokenScriptCount;
	unsigned int BrokenManualCount;
	unsigned int OverviewKBCount;
	unsigned int CountBootstrapDict;
	unsigned int CountMatchManager;
	unsigned int CountBranchFilter;
	unsigned int CountDbgRoute;
	unsigned int MissingSampleCount;
	const char* const* MissingSample;
	unsigned int BrokenSampleCount;
	const char* const* BrokenSample;
};

typedef void (*QaOverviewEnumCatalogCb)(const QaOverviewCatalogItemC* Item, void* UserCtx);
typedef void (*QaOverviewEnumHostMapsCb)(const QaOverviewRegisteredMapC* Item, void* UserCtx);
typedef void (*QaMapOverviewRecordCb)(const QaMapOverviewRecordC* Rec, void* UserCtx);
typedef void (*QaMapOverviewAuditCb)(const QaMapOverviewAuditC* Sum, void* UserCtx);
typedef void (*QaCatalogSolutionCb)(const QaCatalogSolutionC* Item, void* UserCtx);
typedef void (*QaSolutionOverviewRecordCb)(const QaSolutionOverviewRecordC* Rec, void* UserCtx);
typedef void (*QaSolutionOverviewAuditCb)(const QaSolutionOverviewAuditC* Sum, void* UserCtx);

struct QaOverviewHostApi {
	unsigned int StructSize;
	void (*EnumCatalog)(QaOverviewEnumCatalogCb Cb, void* UserCtx);
	void (*EnumHostMaps)(const char* FilterSearcher, QaOverviewEnumHostMapsCb Cb, void* UserCtx);
};

// Exported C-ABI function pointer types for GetProcAddress lookup
typedef void (*QaOverviewAttachHostFn)(const QaOverviewHostApi* Api);
typedef void (*QaOverviewInvalidateCacheFn)(void);
typedef void (*QaMapOverviewEnumSearchersFn)(const char* Filter, QaOverviewEnumHostMapsCb Cb, void* UserCtx);
typedef int  (*QaMapOverviewQueryFn)(const char* MapName, QaMapOverviewRecordCb Cb, void* UserCtx);
typedef int  (*QaMapOverviewAuditFn)(const char* Scope, QaMapOverviewAuditCb Cb, void* UserCtx);

typedef void (*QaSolutionOverviewEnumCatalogFn)(const char* RoleFilter, QaCatalogSolutionCb Cb, void* UserCtx);
typedef int  (*QaSolutionOverviewQueryFn)(const char* SolName, QaSolutionOverviewRecordCb Cb, void* UserCtx);
typedef int  (*QaSolutionOverviewAuditFn)(const char* Scope, QaSolutionOverviewAuditCb Cb, void* UserCtx);

#ifdef __cplusplus
}
#endif
