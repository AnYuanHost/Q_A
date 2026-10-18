#pragma once
#include"E_S_M/h.cpp/E_S_M.h"

namespace Q_A {
	namespace Code_Test {
		bool SolutionMatchSMIOGroupTestFunction(Element& Domain, Element& Range);
		extern Map SolutionMatchSMIOGroupTest;

		bool SolutionMatchSMMAOConstructTestFunction(Element& Domain, Element& Range);
		extern Map SolutionMatchSMMAOConstructTest;

		bool SolutionMatchSMMAONextEnumTestFunction(Element& Domain, Element& Range);
		extern Map SolutionMatchSMMAONextEnumTest;

		bool SolutionMatchRPTFLeafBindTestFunction(Element& Domain, Element& Range);
		extern Map SolutionMatchRPTFLeafBindTest;

		bool SolutionMatchBaseTestFunction(Element& Domain, Element& Range);
		extern Map SolutionMatchBaseTest;
	}
}
