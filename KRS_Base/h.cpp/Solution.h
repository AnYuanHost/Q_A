#pragma once
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"Polling_Base/h.cpp/All_Polling_Base.h"

namespace Q_A {
	namespace Solution_Struct {
	constexpr unsigned int SolutionOrderSize = 3;
		constexpr unsigned int InformationCreater	= 0;
		constexpr unsigned int IC_LogoutEle			= 1;
		constexpr unsigned int Solution				= 2;
	}

	bool SolutionSetTest(Element& Ele, Set& S);

	extern Set SolutionSet;

	bool NewSolutionFunction(Element& Domain, Element& Range);

	extern Map NewSolution;

	bool ReleaseSolutionFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolution;
}