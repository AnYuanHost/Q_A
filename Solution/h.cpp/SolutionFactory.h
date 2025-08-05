#pragma once
#include"Solution.h"
#include"SolutionMatch.h"
#include"AddressCreater.h"
#include"InformationCreater.h"

namespace Q_A {
	namespace SolutionFactory_Struct {
		constexpr unsigned int SF_SolutionMatch			= 0;
		constexpr unsigned int SF_AddressCreater		= 1;
		constexpr unsigned int SF_ICDictionaries		= 2;
		constexpr unsigned int SF_QuestionFlowMap		= 3;
		constexpr unsigned int SF_Solution				= 4;
		constexpr unsigned int SF_LoginSolution			= 5;
		constexpr unsigned int SF_LogoutSolution		= 6;
	}

	bool SolutionFactoryTest(Element& Ele, Set& S);

	extern Set SolutionFactory;

	bool NewSolutionFactoryFunction(Element& Domain, Element& Range);

	extern Map NewSolutionFactory;

	bool SetSolutionFactorySolutionMatchFunction(Element& Domain, Element& Range);

	extern Map SetSolutionFactorySolutionMatch;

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

	bool ConstructSolutionFactoryMapInformationFunction(Element& Domain, Element& Range);

	extern Map ConstructSolutionFactoryMapInformation;

	bool ExportSolutionFactoryMapInformationFunction(Element& Domain, Element& Range);

	extern Map ExportSolutionFactoryMapInfomration;

	bool ConstructSolutionFactoryNodeStateFunction(Element& Domain, Element& Range);

	extern Map ConstructSolutionFactoryNodeState;

	bool ExportSolutionFactoryNodeStateFunction(Element& Domain, Element& Range);

	extern Map ExportSolutionFactoryNodeState;

	bool ConstructSolutionFactoryInsideLinkFunction(Element& Domain, Element& Range);

	extern Map ConstructSolutionFactoryInsideLink;

	bool ExportSolutionFactoryInsideLinkFunction(Element& Domain, Element& Range);

	extern Map ExportSolutionFactoryInsideLink;

	bool ConstructSolutionFactoryUniversalOutsideLinkFunction(Element& Domain, Element& Range);

	extern Map ConstructSolutionFactoryUniversalOutsideLink;

	bool ConstructSolutionFactoryDomainInformationFunction(Element& Domain, Element& Range);

	extern Map ConstructSolutionFactoryDomainInformation;

	bool ConstructSolutionFactoryLoginInformationFunction(Element& Domain, Element& Range);

	extern Map ConstructSolutionFactoryLoginInformation;

	bool ConstructSolutionFactoryLogoutInformationFunction(Element& Domain, Element& Range);

	extern Map ConstructSolutionFactoryLogoutInformation;

	bool ReleaseSolutionFactoryFunction(Element& Domain, Element& Range);

	extern Map ReleaseSolutionFactory;

	bool StreamToNodeMapInformationFunction(Element& Domain, Element& Range);

	extern Map StreamToNodeMapInformation;

	bool StreamToSubEESSuperIndexByDictionariesFunction(Element& Domain, Element& Range);

	extern Map StreamToSubEESSuperIndexByDictionaries;

	bool StreamToInformationOrderFunction(Element& Domain, Element& Range);

	extern Map StreamToInformationOrder;

	bool StreamToElementOrderFunction(Element& Domain, Element& Range);

	extern Map StreamToElementOrder;

	bool ConstructSolutionFactoryLoginSolutionFunction(Element& Domain, Element& Range);

	extern Map ConstructSolutionFactoryLoginSolution;

	bool GetSolutionFactoryLoginSolutionFunction(Element& Domain, Element& Range);

	extern Map GetSolutionFactoryLoginSolution;

	bool ConstructSolutionFactoryLogoutSolutionFunction(Element& Domain, Element& Range);

	extern Map ConstructSolutionFactoryLogoutSolution;

	bool GetSolutionFactoryLogoutSolutionFunction(Element& Domain, Element& Range);

	extern Map GetSolutionFactoryLogoutSolution;
}