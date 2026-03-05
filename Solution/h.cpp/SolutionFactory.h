#pragma once
#include"Solution.h"
#include"SolutionMatch.h"
#include"AddressCreater.h"
#include"InformationCreater.h"
#include"Solution_Language.h"

namespace Q_A {
	namespace SolutionFactory_Struct {
		constexpr unsigned int SF_OrderSize = 7;

		constexpr unsigned int SF_SolutionInformation			= 0;
		constexpr unsigned int SF_QuestionFlowMap				= 1;
		constexpr unsigned int SF_MatchMap						= 2;
		constexpr unsigned int SF_ParameterInformation			= 3;
		constexpr unsigned int SF_Solution						= 4;
		constexpr unsigned int SF_InformationCreaterSuperIndex	= 5;
		constexpr unsigned int SF_AddressOrder					= 6;
	}

	bool SolutionFactoryTest(Element& Ele, Set& S);

	extern Set SolutionFactory;

	bool NewSolutionFactoryFunction(Element& Domain, Element& Range);

	extern Map NewSolutionFactory;

	bool SetSolutionFactorySolutionInformationFunction(Element& Domain, Element& Range);

	extern Map SetSolutionFactorySolutionInformation;

	bool SetSolutionFactoryQuestionFlowMapFunction(Element& Domain, Element& Range);

	extern Map SetSolutionFactoryQuestionFlowMap;

	bool SetSolutionFactoryMatchMapFunction(Element& Domain, Element& Range);

	extern Map SetSolutionFactoryMatchMap;

	bool GetSolutionFactoryMatchMapFunction(Element& Domain, Element& Range);

	extern Map GetSolutionFactoryMatchMap;

	bool SetSolutionFactoryInformationCreaterSuperIndexFunction(Element& Domain, Element& Range);

	extern Map SetSolutionFactoryInformationCreaterSuperIndex;

	bool SetSolutionFactoryAddressOrderFunction(Element& Domain, Element& Range);

	extern Map SetSolutionFactoryAddressOrder;

	bool SolutionFactoryCopyInformationFunction(Element& Domain, Element& Range);

	extern Map SolutionFactoryCopyInformation;

	namespace RSFCRIF_Parameter {
		constexpr unsigned int Domain_NodeParameter		= 0;
		constexpr unsigned int Domain_Depth				= 1;
		constexpr unsigned int Domain_UInt				= 2;
		constexpr unsigned int Domain_Address			= 3;
	}

	bool RecursionSolutionFactoryConstructRealityInformationFunction(Element& Domain, Element& Range);

	extern Map RecursionSolutionFactoryConstructRealityInformation;

	bool SolutionFactoryConstructRealityInformationFunction(Element& Domain, Element& Range);
	
	extern Map SolutionFactoryConstructRealityInformation;

	bool SolutionFactoryConstructRealityNodeFunction(Element& Domain, Element& Range);

	extern Map SolutionFactoryConstructRealityNode;

	bool SolutionFactoryConstructSecoundNodeOrderFunction(Element& Domain, Element& Range);

	extern Map SolutionFactoryConstructSecoundNodeOrder;

	bool SolutionFactorySecoundNodeOrderInlinkConstructFunction(Element& Domain, Element& Range);

	extern Map SolutionFactorySecoundNodeOrderAddressCreater;

	bool SolutionFactorySecoundNodeOrderAPLinkConstructFunction(Element& Domain, Element& Range);

	extern Map SolutionFactorySecoundNodeOrderAPLinkConstruct;

	bool ReleaseSolutionFactoryFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionFactory;
}