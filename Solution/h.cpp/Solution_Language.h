#pragma once
#include"I_O\h.cpp\All_I_O.h"

namespace Q_A {

	bool FstreamSolutionLanguageTestFunction(Element& Domain, Element& Range);

	extern Map FstreamSolutionLanguageTest;

	bool FstreamSolutionLanguageJumpSpaceFunction(Element& Domain, Element& Range);

	extern Map FstreamSolutionLanguageJumpSpace;

	bool FstreamSolutionLanguageEOFTestFunction(Element& Domain, Element& Range);

	extern Map FstreamSolutionLanguageEOFTest;

	bool FstreamSolutionLanguageMapTestFunction(Element& Domain, Element& Range);

	extern Map FstreamSolutionLanguageMapTest;

	bool FstreamSolutionLanguageMapEndTestFunction(Element& Domain, Element& Range);

	extern Map FstreamSolutionLanguageMapEndTest;

	namespace Serial_Parallel_State {
		constexpr bool Serial_State = true;
		constexpr bool Parallel_State = false;
	}

	bool FstreamSolutionLanguageSerialParallelTestFunction(Element& Domain, Element& Range);

	extern Map FstreamSolutionLanguageSerialParallelTest;

	bool FstreamSolutionLanguageRecursionInformationTestFunction(Element& Domain, Element& Range);

	extern Map FstreamSolutionLanguageRecursionInformationTest;

	namespace Node_State {
		extern const char* NE_Tractable_Name;
		extern const char* NE_Pending_Name;
		extern const char* NE_Untractable_Name;
		extern const char* NE_TraUntractable_Name;
	}

	bool FstreamSolutionLanguageNodeStateTestFunction(Element& Domain, Element& Range);

	extern Map FstreamSolutionLanguageNodeStateTest;

	bool FstreamSolutionLanguageSerialTestFunction(Element& Domain, Element& Range);

	extern Map FstreamSolutionLanguageSerialTest;

	bool FstreamSolutionLanguageParallelTestFunction(Element& Domain, Element& Range);

	extern Map FstreamSolutionLanguageParallelTest;

	bool FstreamSolutionLanguageParallelEndTestFunction(Element& Domain, Element& Range);

	extern Map FstreamSolutionLanguageParallelEndTest;

	namespace SolutionLanguageParameterDictionaries_Strcut {
		constexpr unsigned int SLPD_Order			= 0;
		constexpr unsigned int SLPD_Parameter		= 1;
			constexpr unsigned int SLPD_PageSize		= 0;
			constexpr unsigned int SLPD_End				= 1;
			constexpr unsigned int SLPD_EmptySize		= 2;
			constexpr unsigned int SLPD_ExpandSize		= 3;
			constexpr unsigned int SLPD_RetainSize		= 4;
	}

	namespace SolutionLanguageExplanManager_Struct {
	constexpr unsigned int SL_OrderSize = 4;
		constexpr unsigned int SL_FirstMap				= 0;
		constexpr unsigned int SL_SecoundMap			= 1;
		constexpr unsigned int SL_FirstMapParameter		= 2;
		constexpr unsigned int SL_SecoundMapParameter	= 3;
	}

	bool SolutionLanguageExplanManagerSetTest(Element& Ele, Set& S);

	extern Set SolutionLanguageExplanManagerSet;

	bool NewSolutionLanguageExplanManagerFunction(Element& Domain, Element& Range);

	extern Map NewSolutionLanguageExplanManager;

	bool FstreamStructSolutionMapFunction(Element& Domain, Element& Range);

	extern Map FstreamStructSolutionMap;

	bool FstreamStructSolutionRecursionInformationFunction(Element& Domain, Element& Range);

	extern Map FstreamStructSolutionRecursionInformation;

	bool FstreamStructSolutionSerialFunction(Element& Domain, Element& Range);

	extern Map FstreamStructSolutionSerial;

	bool FstreamStructSolutionParallelFunction(Element& Domain, Element& Range);

	extern Map FstreamStructSolutionParallel;

	bool FstreamStructSolutionMapLanguageManagerFunction(Element& Domain, Element& Range);

	extern Map FstreamStructSolutionManLanguageManager;

	bool ReleaseSolutionLanguageExplanManagerFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionLanguageExplanManager;
}