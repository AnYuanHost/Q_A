#pragma once
#include"E_S_M/h.cpp/All_E_S_M.h"
#include<string>
#include<vector>

namespace Q_A {

	struct KBCatalogEntryView {
		std::string KBId;
		std::string Name;
		bool IsSeed = false;
		bool AutoMount = true;
		unsigned int AnchorUid = 0;
		unsigned int ISIOffset = 0;
		unsigned int DictSI = 0;
		std::string StorageKind = "merged";
		std::string LocalFolder;
		std::string RelativeEntry = "merged.txt";
		bool HasDll = false;
		std::string DllPath;
		bool HasSolutions = false;
		bool HasBranchFilters = false;
		bool IsLocalized = false;
		std::string LoadProfile = "PureData"; // PureData | PluginDll | SolutionLib | FullFeatured
		std::vector<unsigned int> Depends;
		std::vector<std::string> DependKBIds;
		unsigned int Rev = 1;
		std::string Semver = "1.0.0";
		std::string ManifestSha256;
		std::string PackageSha256;
		std::string ReleaseTag;
		std::string ReleaseAssetName;
		std::string ReleaseAssetUrl;
		std::string SourcePath;
		std::string OriginChannel = "local";
		std::string EvalDomain;
		std::string EvalSummary;
		std::string EvalKeywords;
		// Runtime transient state
		bool IsMounted = false;
		unsigned int RuntimeContextSI = 0;
		unsigned int ActiveRefCount = 0;
	};

	struct KBSyncRouteConfigView {
		std::string PrimaryChannel = "git";
		std::string FallbackChannel = "server";
		std::string GitRepoUrl;
		std::string ServerEndpoint;
		bool GitEnabled = true;
		bool ServerEnabled = true;
	};

	struct KBHostSpecifyResult {
		bool Ok = false;
		std::string KBId;
		std::string Name;
		unsigned int Score = 0;
		bool IsSeed = false;
		bool IsLocalized = false;
		bool IsMounted = false;
		std::string LoadProfile;
	};

	struct KBHostLoadResult {
		bool Ok = false;
		unsigned int Code = 0;
		std::string KBId;
		std::string Name;
		std::string LoadProfile;
		unsigned int Score = 0;
		unsigned int ContextSI = 0;
		std::vector<std::string> PlanOrder;
		std::vector<std::string> LoadedKBs;
		std::string Summary;
	};

	struct KBHostUnloadResult {
		bool Ok = false;
		unsigned int Code = 0;
		std::string KBId;
		unsigned int UnloadedCount = 0;
		unsigned int ActiveRefCount = 0;
		std::string FirstDependent;
		std::vector<std::string> UnloadedKBs;
		std::string Summary;
	};

	struct KBHostSyncResult {
		bool Ok = false;
		unsigned int Code = 0;
		std::string KBId;
		bool RosterOnly = false;
		std::string ChannelUsed;
		bool PriorityInverted = false;
		unsigned int Rev = 0;
		std::string Semver;
		std::string ManifestSha256;
		std::string Summary;
	};

	struct KBHostVersionResult {
		bool Ok = false;
		unsigned int Code = 0;
		std::string KBId;
		unsigned int Verdict = 0; // 0=UpToDate, 1=OutdatedNeedPull, 2=MissingLocal, 3=LocalAhead
		std::string Action;
		bool Updated = false;
		bool IsMounted = false;
		unsigned int LocalRev = 0;
		unsigned int RemoteRev = 0;
		std::string Semver;
		std::string ManifestSha256;
		std::string Summary;
	};

	struct KBHostPublishResult {
		bool Ok = false;
		unsigned int Code = 0;
		std::string KBId;
		unsigned int AnchorUid = 0;
		unsigned int ISIOffset = 0;
		unsigned int Rev = 0;
		std::string Semver;
		bool Exported = false;
		std::string ManifestSha256;
		std::string PackageSha256;
		std::string ReleaseTag;
		std::string ReleaseAssetUrl;
		std::string Summary;
	};

	// Host daemon/sandbox integration hooks
	void KBLifecycleBindEnvironment(Element* EnvPtr, Element* SvcEnginePtr);
	void KBLifecycleSetSandboxClearMissFn(void (*ClearFn)());
	bool KBLifecycleReloadCatalogImpl(bool ForceDiskReload, unsigned int& OutTotal, unsigned int& OutMounted);
	bool KBLifecycleListCatalogImpl(std::vector<KBCatalogEntryView>& OutEntries);
	bool KBLifecycleQueryEntryImpl(const std::string& KBIdOrUid, KBCatalogEntryView& OutEntry);
	void KBLifecycleGetRouteConfigImpl(KBSyncRouteConfigView& OutCfg);
	bool KBLifecycleSetRouteConfigImpl(const std::string& PrimaryChannel,
		const std::string& GitRepoUrl, const std::string& ServerEndpoint,
		bool GitEnabled, bool ServerEnabled);
	std::string KBLifecycleComputeDirManifestSha256(const std::string& DirPath);

	bool KBLifecycleHostSpecifyImpl(const std::string& Query, const std::string& Mode, KBHostSpecifyResult& Out);
	bool KBLifecycleHostLoadImpl(const std::string& KBIdOrQuery, const std::string& Mode, KBHostLoadResult& Out);
	bool KBLifecycleHostUnloadImpl(const std::string& KBId, bool Cascade, KBHostUnloadResult& Out);
	bool KBLifecycleHostSyncPullImpl(const std::string& KBId, bool RosterOnly, KBHostSyncResult& Out);
	bool KBLifecycleHostVersionCheckImpl(const std::string& KBId, bool ApplyUpdate, KBHostVersionResult& Out);
	bool KBLifecycleHostPublishImpl(const std::string& KBId, const std::string& Semver, bool ExportRemote, KBHostPublishResult& Out);

	// 1. KBEntry_KRS (0x570000) primitives
	bool KBEntryReloadCatalogFunction(Element& Domain, Element& Range);
	bool KBEntryQueryRecordFunction(Element& Domain, Element& Range);
	bool KBEntryUpsertStateFunction(Element& Domain, Element& Range);
	bool KBEntryTryLockFunction(Element& Domain, Element& Range);
	bool KBEntryUnlockFunction(Element& Domain, Element& Range);
	bool KBEntryAllocContextFunction(Element& Domain, Element& Range);
	bool KBEntryLoadIntentionalityFunction(Element& Domain, Element& Range);
	bool KBEntryLoadPluginDllFunction(Element& Domain, Element& Range);
	bool KBEntryRegisterSolutionsFunction(Element& Domain, Element& Range);
	bool KBEntryUnregisterSolutionsFunction(Element& Domain, Element& Range);
	bool KBEntryUnloadPluginDllFunction(Element& Domain, Element& Range);
	bool KBEntryReleaseContextFunction(Element& Domain, Element& Range);

	// 2. KBLoadFlow_KRS (0x580000) primitives
	bool KBLoadFlowEvalCandidateFunction(Element& Domain, Element& Range);
	bool KBTargetSpecifyResolveFunction(Element& Domain, Element& Range);
	bool KBLifecycleQueuePushFunction(Element& Domain, Element& Range);
	bool KBLifecycleQueuePollFunction(Element& Domain, Element& Range);

	// 3. KBDepend_KRS (0x590000) primitives
	bool KBDependBuildTopoPlanFunction(Element& Domain, Element& Range);
	bool KBDependPlanNextFunction(Element& Domain, Element& Range);
	bool KBDependCheckReverseRefsFunction(Element& Domain, Element& Range);
	bool KBDependReleasePlanFunction(Element& Domain, Element& Range);
	bool KBDependDrainMidPrereqsFunction(Element& Domain, Element& Range);

	// 4. KBComm_KRS (0x5A0000) primitives
	bool KBCommPackVerifyFunction(Element& Domain, Element& Range);
	bool KBGitPingFunction(Element& Domain, Element& Range);
	bool KBGitTransferRosterFunction(Element& Domain, Element& Range);
	bool KBGitTransferSingleKBFunction(Element& Domain, Element& Range);
	bool KBServerPingFunction(Element& Domain, Element& Range);
	bool KBServerTransferRosterFunction(Element& Domain, Element& Range);
	bool KBServerTransferSingleKBFunction(Element& Domain, Element& Range);

	// 5. KBSync_KRS (0x5B0000) primitives
	bool KBSyncEvalPrimaryRouteFunction(Element& Domain, Element& Range);
	bool KBSyncEvalInvertedRouteFunction(Element& Domain, Element& Range);
	bool KBSyncAtomicCommitKBFunction(Element& Domain, Element& Range);
	bool KBSyncCommitRosterFunction(Element& Domain, Element& Range);

	// 6. KBVersion_KRS (0x5C0000) primitives
	bool KBVersionCompareTargetFunction(Element& Domain, Element& Range);
	bool KBVersionNextInstalledFunction(Element& Domain, Element& Range);
	bool KBVersionSyncLocalStampFunction(Element& Domain, Element& Range);

	// 7. KBPublish_KRS (0x5D0000) primitives
	bool KBPublishValidateLocalFunction(Element& Domain, Element& Range);
	bool KBPublishAllocOrBumpAnchorFunction(Element& Domain, Element& Range);
	bool KBPublishExportToRegistryFunction(Element& Domain, Element& Range);

	// 8. KBUnloadFlow_KRS (0x5E0000) primitives
	bool KBUnloadFlowEvalCandidateFunction(Element& Domain, Element& Range);
	bool KBUnloadFirstDependentFunction(Element& Domain, Element& Range);
	bool KBUnloadDrainRemainingDepsFunction(Element& Domain, Element& Range);
}

extern "C" {
	// KBEntry_KRS
	__declspec(dllexport) extern Q_A::Map KBEntryReloadCatalog;
	__declspec(dllexport) extern Q_A::Map KBEntryQueryRecord;
	__declspec(dllexport) extern Q_A::Map KBEntryUpsertState;
	__declspec(dllexport) extern Q_A::Map KBEntryTryLock;
	__declspec(dllexport) extern Q_A::Map KBEntryUnlock;
	__declspec(dllexport) extern Q_A::Map KBEntryAllocContext;
	__declspec(dllexport) extern Q_A::Map KBEntryLoadIntentionality;
	__declspec(dllexport) extern Q_A::Map KBEntryLoadPluginDll;
	__declspec(dllexport) extern Q_A::Map KBEntryRegisterSolutions;
	__declspec(dllexport) extern Q_A::Map KBEntryUnregisterSolutions;
	__declspec(dllexport) extern Q_A::Map KBEntryUnloadPluginDll;
	__declspec(dllexport) extern Q_A::Map KBEntryReleaseContext;

	// KBLoadFlow_KRS
	__declspec(dllexport) extern Q_A::Map KBLoadFlowEvalCandidate;
	__declspec(dllexport) extern Q_A::Map KBTargetSpecifyResolve;
	__declspec(dllexport) extern Q_A::Map KBLifecycleQueuePush;
	__declspec(dllexport) extern Q_A::Map KBLifecycleQueuePoll;

	// KBDepend_KRS
	__declspec(dllexport) extern Q_A::Map KBDependBuildTopoPlan;
	__declspec(dllexport) extern Q_A::Map KBDependPlanNext;
	__declspec(dllexport) extern Q_A::Map KBDependCheckReverseRefs;
	__declspec(dllexport) extern Q_A::Map KBDependReleasePlan;
	__declspec(dllexport) extern Q_A::Map KBDependDrainMidPrereqs;

	// KBComm_KRS
	__declspec(dllexport) extern Q_A::Map KBCommPackVerify;
	__declspec(dllexport) extern Q_A::Map KBGitPing;
	__declspec(dllexport) extern Q_A::Map KBGitTransferRoster;
	__declspec(dllexport) extern Q_A::Map KBGitTransferSingleKB;
	__declspec(dllexport) extern Q_A::Map KBServerPing;
	__declspec(dllexport) extern Q_A::Map KBServerTransferRoster;
	__declspec(dllexport) extern Q_A::Map KBServerTransferSingleKB;

	// KBSync_KRS
	__declspec(dllexport) extern Q_A::Map KBSyncEvalPrimaryRoute;
	__declspec(dllexport) extern Q_A::Map KBSyncEvalInvertedRoute;
	__declspec(dllexport) extern Q_A::Map KBSyncAtomicCommitKB;
	__declspec(dllexport) extern Q_A::Map KBSyncCommitRoster;

	// KBVersion_KRS
	__declspec(dllexport) extern Q_A::Map KBVersionCompareTarget;
	__declspec(dllexport) extern Q_A::Map KBVersionNextInstalled;
	__declspec(dllexport) extern Q_A::Map KBVersionSyncLocalStamp;

	// KBPublish_KRS
	__declspec(dllexport) extern Q_A::Map KBPublishValidateLocal;
	__declspec(dllexport) extern Q_A::Map KBPublishAllocOrBumpAnchor;
	__declspec(dllexport) extern Q_A::Map KBPublishExportToRegistry;

	// KBUnloadFlow_KRS
	__declspec(dllexport) extern Q_A::Map KBUnloadFlowEvalCandidate;
	__declspec(dllexport) extern Q_A::Map KBUnloadFirstDependent;
	__declspec(dllexport) extern Q_A::Map KBUnloadDrainRemainingDeps;

	// Dedicated *_Debug_KRS simulation maps
	__declspec(dllexport) extern Q_A::Map KBEntryDebugSim;
	__declspec(dllexport) extern Q_A::Map KBLoadFlowDebugSim;
	__declspec(dllexport) extern Q_A::Map KBDependDebugSim;
	__declspec(dllexport) extern Q_A::Map KBCommDebugSim;
	__declspec(dllexport) extern Q_A::Map KBSyncDebugSim;
	__declspec(dllexport) extern Q_A::Map KBVersionDebugSim;
	__declspec(dllexport) extern Q_A::Map KBPublishDebugSim;
	__declspec(dllexport) extern Q_A::Map KBUnloadFlowDebugSim;
}
