#pragma once
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"Polling_Base/h.cpp/All_Polling_Base.h"

namespace Q_A {
	namespace SolutionFactory_Struct {
	constexpr unsigned int SolutionFactoryOrderSize = 3;
		constexpr unsigned int InformationCreater	= 0;
		constexpr unsigned int IC_LogoutEle			= 1;
		constexpr unsigned int Solution				= 2;
	}

	bool SolutionFactorySetTest(Element& Ele, Set& S);

	extern Set SolutionFactorSet;

	bool NewSolutionFactoryFunction(Element& Domain, Element& Range);

	extern Map NewSolutionFactory;

	bool ReleaseSolutionFactoryFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionFactory;

	namespace SystemSolutionOrder_Struct {
	constexpr unsigned int SystemSolutionOrderNumber = 3;
		constexpr unsigned int BaseSolutaion						= 0;
		constexpr unsigned int InformationCreaterSolution			= 1;
		constexpr unsigned int InformationCreaterRecycleSolution	= 2;
	}

	bool NewKRSSolutionOrderFunction(Element& Domain, Element& Range);

	extern Map NewKRSSolutionOrder;

	bool ReleaseKRSSolutionOrderFunction(Element& Domain, Element& Range);

	extern Map ReleaseKRSSolutionOrder;

	namespace KRSSolutionManager_Struct {
	constexpr unsigned int SolutionManagerSize		= 2;
		constexpr unsigned int SystemSolutionOrder		= 0;
		constexpr unsigned int UserSolutionOrder		= 1;
	}

	bool NewKRSSolutionManagerFunction(Element& Domain, Element& Range);

	extern Map NewKRSSolutionManager;

	bool ReleaseKRSSolutionManagerFunction(Element& Domain, Element& Range);
	
	extern Map ReleaseKRSSolutionManager;
}