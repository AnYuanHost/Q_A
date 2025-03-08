#pragma once
#include"Solution.h"
#include"SolutionMatch.h"
#include"AddressCreater.h"

namespace Q_A {
	namespace SolutionFactory_Struct {
		constexpr unsigned int SF_SolutionMatch			= 0;
		constexpr unsigned int SF_AddressCreater		= 1;
		constexpr unsigned int SF_QuestionFlowMap		= 2;
		constexpr unsigned int SF_Solution				= 3;
	}

	bool SolutionFactoryTest(Element& Ele, Set& S);

	extern Set SolutionFactory;

	bool NewSolutionFactoryFunction(Element& Domain, Element& Range);

	extern Map NewSolutionFactory;

	bool SetSolutionFactorySolutionMatchFunction(Element& Domain, Element& Range);

	extern Map SetSolutionFatorySolutionMarch;

	bool SetSolutionFactoryAddressCreaterFunction(Element& Domain, Element& Range);

	extern Map SetSolutionFactoryAddressCreater;

	bool SetSolutionFactoryQuestionFlowMapFunction(Element& Domain, Element& Range);

	extern Map SetSolutionFactoryQuestionFlowMap;

	bool GetSolutionFactorySolutionFunction(Element& Domain, Element& Range);

	extern Map GetSolutionFactorySolution;

	bool PutSolutionFactorySolutionFunction(Element& Domain, Element& Range);

	extern Map PutSolutionFactorySolution;

	bool NewSolutionFactorySolutionFunction(Element& Domain, Element& Range);

	extern Map NewSolutionFactorySolution;

	bool ConstructRemoveSolutionFunction(Element& Domain, Element& Range);
	
	extern Map ConstructRemoveSolution;

	bool RequestAddressCreaterSolutionFactoryFunction(Element& Domain, Element& Range);

	extern Map RequestAddressCreaterSolutionFactory;

	bool ConstructSolutionFactoryMapInformationFunction(Element& Domain, Element& Range);

	extern Map ConstructSolutionFactoryMapInformation;

	bool ConstructSolutionFactoryNodeStateFunction(Element& Domain, Element& Range);

	extern Map ConstructSolutionFactoryNodeState;

	bool ConstructSolutionFactoryInsideLinkFunction(Element& Domain, Element& Range);

	extern Map ConstructSolutionFactoryInsideLink;

	bool ConstructSolutionFactoryUniversalOutsideLinkFunction(Element& Domain, Element& Range);

	extern Map ConstructSolutionFactoryUniversalOutsideLink;

	bool ConstructSolutionFactoryDomainInformationFunction(Element& Domain, Element& Range);

	extern Map ConstructSolutionFactoryDomainInformation;

	bool ReleaseSolutionFactoryFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionFactory;

	bool StreamToNodeMapInformationFunction(Element& Domain, Element& Range);

	extern Map StreamToNodeMapInformation;

	bool CreateSameSubEESInformationFunction(Element& Domain, Element& Range);

	extern Map CreateSameSubEESInformation;

	bool RecursionCreateSameSubEESInformationFunction(Element& Domain, Element& Range);

	extern Map RecursionCreateSameSubEESInformation;

	bool ConstructInformationTreeOrderFromStreamFunction(Element& Domain, Element& Range);

	extern Map ConstructInformationtreeOrderFromStream;

	bool RecursionConstructInformationTreeOrderFromStreamFunction(Element& Domain, Element& Range);

	extern Map RecursionConstructInformationTreeOrderFromStream;
}