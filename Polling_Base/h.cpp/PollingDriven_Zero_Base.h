#pragma once
#include"PollingDriven_Base.h"
#include"QuestionNode_Base.h"
#include"Question_Answer/h.cpp/All_Q_A.h"

namespace Q_A {
	namespace PollingDriven_Zero_Struct {
		constexpr unsigned int PDZ_QuestionMap		= 0;
		constexpr unsigned int PDZ_EES				= 1;
		constexpr unsigned int PDZ_PDOrder			= 2;
		constexpr unsigned int PDZ_ActiveMap		= 3;
		constexpr unsigned int PDZ_UMapSet			= 4;
		constexpr unsigned int PDZ_PMapSet			= 5;
		constexpr unsigned int PDZ_Parameter		= 6;
			constexpr unsigned int PDZ_RecursionGraph		= 0;
			constexpr unsigned int PDZ_RecursionMap			= 1;
				constexpr unsigned int PDZ_RecursionEnd				= 0;
				constexpr unsigned int PDZ_RecursionRelease			= 1;
			constexpr unsigned int PDZ_RecursionState		= 2;
			constexpr unsigned int PDZ_RecursionSuperIndex	= 3;
				constexpr unsigned int PDZ_RSI_PushBase				= 0;
		constexpr unsigned int PDZ_Map				= 7;
			constexpr unsigned int PDZ_QM_Map				= 0;
				constexpr unsigned int PDZ_QM_BackPush				= 0;
			constexpr unsigned int PDZ_EES_Map				= 1;
				constexpr unsigned int PDZ_EES_Get					= 0;
				constexpr unsigned int PDZ_EES_Put					= 1;
				constexpr unsigned int PDZ_EES_Occupy				= 2;
				constexpr unsigned int PDZ_EES_RelieveOccupy		= 3;
			constexpr unsigned int PDZ_PMapSet_Map			= 2;
				constexpr unsigned int PDZ_PMapSet_Select			= 0;
	}

	namespace PDZRecursionStateCode {
		constexpr unsigned int PDZ_Recursion	= 0;
		constexpr unsigned int PDZ_End			= 1;
	}

	bool PollingDrivenZeroTest(Element& Ele, Set& S);

	extern Set PollingDrivenZero;

	bool NewPollingDrivenZeroFunction(Element& Domain, Element& Range);

	extern Map NewPollingDrivenZero;

	bool SetPollingDrivenZeroQuestionMapFunction(Element& Domain, Element& Range);

	extern Map SetPollingDrivenZeroQuestionMap;

	bool SetPollingDrivenZeroEESFunction(Element& Domain, Element& Range);

	extern Map SetPollingDrivenZeroEES;

	bool SetPollingDrivenZeroParaQuestionMapFunction(Element& Domain, Element& Range);

	extern Map SetPollingDrivenZeroParaQuestionMap;

	bool SetPollingDrivenZeroParaRecursionMapFunction(Element& Domain, Element& Range);

	extern Map SetPollingDrivenZeroParaRecursionMap;

	bool InitializePollingDrivenRecursionMapFunction(Element& Domain, Element& Range);
	
	extern Map InitializePollingDrivenRecurstionMap;

	extern Map RecursionPollingDrivenMap;

	bool ReleasePollingDrivenDecursionMapFunction(Element& Domain, Element& Range);

	extern Map ReleasePollingDrivenDecursionMap;

	bool PDZConstructMapDomainFunction(Element& Domain, Element& Range);

	extern Map PDZConstructMapDomain;

	bool PDZSelectMapFunction(Element& Domain, Element& Range);

	extern Map PDZSelectMap;

	bool PDZDestructMapDomainFunction(Element& Domain, Element& Range);

	extern Map PDZDestructMapDomin;

	bool PollingDrivenZeroActiveFunction(Element& Domain, Element& Range);
	
	extern Map PollingDrivenZeroActive;

	bool PollingDrivenZeroReplacePendingFunction(Element& Domain, Element& Range);

	extern Map PollingDrivenZeroReplacePending;

	bool PollingDrivenZeroPushFunction(Element& Domain, Element& Range);

	extern Map PollingDrivenZeroPush;

	bool PollingDrivenZeroMainFunction(Element& Domain, Element& Range);

	extern Map PollingDrivenZeroMain;

	bool ReleasePollingDrivenZeroFunction(Element& Domain, Element& Range);

	extern Map ReleasePollingDrivenZero;
}