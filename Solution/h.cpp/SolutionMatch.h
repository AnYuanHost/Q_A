#pragma once
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"

namespace Q_A {
	namespace SolutionMatch_Pattern {
		constexpr unsigned int SMP_Exist		= 0;
		constexpr unsigned int SMP_Preorder		= 1;
	}

	namespace SolutionMatch_Struct {
		constexpr unsigned int SM_SuperIndex	= 0;
		constexpr unsigned int SM_Order			= 1;
			//Index
				constexpr unsigned int SM_Pattern			= 0;
				constexpr unsigned int SM_PatternParameter	= 1;
				constexpr unsigned int SM_Information		= 2;
		constexpr unsigned int SM_Parameter		= 2;
			constexpr unsigned int SM_ExistNumber		= 0;
			constexpr unsigned int SM_PreorderNumber	= 1;
	}

	bool SolutionMatchTest(Element& Ele, Set& S);

	extern Set SolutionMatch;

	bool SolutionMatchEntryExistFunction(Element& Domain, Element& Range);

	extern Map SolutionMatchEntryExist;

	bool SolutionMatchEntryExistTestFunction(Element& Domain, Element& Range);

	extern Map SolutionMatchEntryExistTest;

	bool SolutionMatchExistFunction(Element& Domain, Element& Range);

	extern Map SolutionMatchExist;

	bool SolutionMatchPreorderFunction(Element& Domain, Element& Range);

	extern Map SolutionMatchPreorder;

	bool SolutionMatchSatisfyTestFunction(Element& Domain, Element& Range);

	extern Map SolutionMatchSatisfyTest;

	bool SolutionMatchSatisfyReificationFunction(Element& Domain, Element& Range);

	extern Map SolutionMatchSatisfyReification;
}