#pragma once
#include"E_S_M/h.cpp/E_S_M.h"

namespace Q_A {

	/*
	SolutionParentClassify: analyze a SolutionInformationDictionaries (SID) and
	split its solutions into three target SIDs by the "parent task" size of each
	solution. The parent task is the solution's front question-flow graph
	(SL_FirstMap); its size is the total node count stored in
	SL_FirstMap.SLNO_Parameter.SLNO_End:

	    0 nodes  -> empty parent task      (no front constraint)
	    1 node   -> single-node parent task
	    >=2      -> multi-node parent task

	The front graph is resolved from each SIM (SolutionInformationManager) via
	its SIM_SuperIndex through a SolutionLanguageExplainManagerDictionaries
	(SLEMD, super-index -> SLM) lookup in memory. The SLEMD key is the solution
	super-index (ConstructSolutionLanguageExplainManagerDictionaries copies each
	SIM_SuperIndex into SLEMD_SuperIndex). Each classified SIM is logged into
	one of the three target SIDs (reusing the SID structure).
	*/

	namespace BootstrapSolutionParentClassify_Struct {
		constexpr unsigned int BSPC_SourceDictionaries	= 0;
		constexpr unsigned int BSPC_ExplainDictionaries	= 1;
		constexpr unsigned int BSPC_EmptyDictionaries		= 2;
		constexpr unsigned int BSPC_SingleDictionaries	= 3;
		constexpr unsigned int BSPC_MultiDictionaries		= 4;
		constexpr unsigned int BSPC_OrderSize			= 5;
	}

	namespace BootstrapSolutionParentClassifyResult_Struct {
		constexpr unsigned int BSPCR_Empty		= 0;
		constexpr unsigned int BSPCR_Single		= 1;
		constexpr unsigned int BSPCR_Multi		= 2;
		constexpr unsigned int BSPCR_Missing	= 3;
		constexpr unsigned int BSPCR_OrderSize	= 4;
	}

	// Build the three (empty) classification SIDs.
	// Range = {EmptySID, SingleSID, MultiSID}.
	bool NewBootstrapSolutionParentDictionariesFunction(Element& Domain, Element& Range);
	extern Map NewBootstrapSolutionParentDictionaries;

	// Resolve one solution super-index to its front-graph node count.
	// Domain = {SolutionSuperIndex, SLEMD}; Range = UInt node count (UINT_MAX = lookup miss).
	bool BootstrapParentTaskNodeNumberFunction(Element& Domain, Element& Range);
	extern Map BootstrapParentTaskNodeNumber;

	// Classify the source SID into the three target SIDs.
	// Domain = {SourceSID, SLEMD, EmptySID, SingleSID, MultiSID}.
	// Range  = {EmptyCount, SingleCount, MultiCount, MissingCount}.
	bool BootstrapSolutionParentClassifyFunction(Element& Domain, Element& Range);
	extern Map BootstrapSolutionParentClassify;

	// Release the three classification SIDs.
	// Domain = {EmptySID, SingleSID, MultiSID}.
	bool ReleaseBootstrapSolutionParentDictionariesFunction(Element& Domain, Element& Range);
	extern Map ReleaseBootstrapSolutionParentDictionaries;

	namespace Code_Test {
		bool SolutionParentClassifyBaseTestFunction(Element& Domain, Element& Range);
		extern Map SolutionParentClassifyBaseTest;
	}
}