#pragma once
#include"I_O\h.cpp\All_I_O.h"

namespace Q_A {
	namespace Solution_Language_Struct {
		constexpr unsigned int SL_FirstMap					= 0;
		constexpr unsigned int SL_SecoundMap				= 1;
		constexpr unsigned int SL_FirstMapParameter			= 2;
		constexpr unsigned int SL_SecoundMapParameter		= 3;
	}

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
}