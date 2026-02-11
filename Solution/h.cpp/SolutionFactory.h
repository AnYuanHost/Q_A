#pragma once
#include"Solution.h"
#include"SolutionMatch.h"
#include"AddressCreater.h"
#include"InformationCreater.h"
#include"Solution_Language.h"

namespace Q_A {
	namespace SolutionFactory_Struct {
		constexpr unsigned int SF_SolutionInformation			= 0;
		constexpr unsigned int SF_MatchMap						= 1;
		constexpr unsigned int SF_ParameterInformation			= 2;
		constexpr unsigned int SF_Solution						= 3;
		constexpr unsigned int SF_InformationCreaterSuperIndex	= 4;
	}

	bool SolutionFactoryTest(Element& Ele, Set& S);

	extern Set SolutionFactory;

	bool NewSolutionFactoryFunction(Element& Domain, Element& Range);

	extern Map NewSolutionFactory;

	bool SetSolutionFactorySolutionInformationFunction(Element& Domain, Element& Range);

	extern Map SetSolutionFactorySolutionInformation;

	bool SetSolutionFactoryMatchMapFunction(Element& Domain, Element& Range);

	extern Map SetSolutionFactoryMatchMap;

	bool GetSolutionFactoryMatchMapFunction(Element& Domain, Element& Range);

	extern Map GetSolutionFactoryMatchMap;

	bool SetSolutionFactoryInformationCreaterSuperIndexFunction(Element& Domain, Element& Range);

	extern Map SetSolutionFactoryInformationCreaterSuperIndex;

	bool SolutionFactoryCopyInformationFunction(Element& Domain, Element& Range);

	extern Map SolutionFactoryCopyInformation;

	namespace RSFCRIF_Parameter {
		constexpr unsigned int Domain_QuestionNodeOrder			= 0;
		constexpr unsigned int Domain_LanguageNodeOrder			= 1;
		constexpr unsigned int Domain_ParaPair					= 2;
		constexpr unsigned int Domain_UIntElement				= 3;
		constexpr unsigned int Domain_ZeroElement				= 4;

		constexpr unsigned int Range_SolutionParameterDictionaries		= 0;
		constexpr unsigned int Range_SolutionContextDictionaries		= 1;
	}

	bool RecursionSolutionFactoryConstructRealityInformationFunction(Element& Domain, Element& Range);

	extern Map RecursionSolutionFactoryConstructRealityInformation;

	bool SolutionFactoryConstructRealityInformationFunction(Element& Domain, Element& Range);
	
	extern Map SolutionFactoryConstructRealityInformation;

	bool ReleaseSolutionFactoryFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionFactory;
}