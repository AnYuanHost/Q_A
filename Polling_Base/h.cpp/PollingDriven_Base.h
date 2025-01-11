#pragma once
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"QuestionNode_Base.h"
#include"MapSearcher/h.cpp/UniversalMapSearcher.h"

namespace Q_A {

	extern Element PollingDrivenZero_MapSearcher;

	namespace PDZ_MS_Parameter {
		constexpr unsigned int PDZ_MS_MapNumber = 6;
	}

	bool InitializePollingDrivenZero_MapSearcherFunction(Element& Domain, Element& Range);

	extern Map InitializePollingDrivenZero_MapSearcher;

	bool SelectPollingDrivenZero_MapSearcherFunction(Element& Domain, Element& Range);

	extern Map SelectPollingDrivenZero_MapSearcher;

	bool InTestPollingDrivenZero_MapSearcherFunction(Element& Domain, Element& Range);

	extern Map InTestPollingDrivenZero_MapSearcher;

	bool ReleasePollingDrivenZero_MapSearcherFunction(Element& Domain, Element& Range);

	extern Map ReleasePollingDrivenZero_MapSearcher;

	namespace PollingDriven_Struct {
		constexpr unsigned int PD_SuperIndex	= 0;
		constexpr unsigned int PD_EES			= 1;
		constexpr unsigned int PD_State			= 2;
		constexpr unsigned int PD_MapElement	= 3;
			constexpr unsigned int PD_Map_Domain		= 0;
			constexpr unsigned int PD_Map_Range			= 1;
			constexpr unsigned int PD_Map_Map			= 2;
		constexpr unsigned int PD_QuestionNode	= 4;
		constexpr unsigned int PD_UMapSet		= 5;
		constexpr unsigned int PD_PMapSet		= 6;
		constexpr unsigned int PD_Parameter		= 7;
			constexpr unsigned int PD_Thread			= 0;
		constexpr unsigned int PD_Map			= 8;
			constexpr unsigned int PD_EES_Map			= 0;
				constexpr unsigned int PD_EES_Occupy			= 0; 
				constexpr unsigned int PD_EES_RelieveOccupy		= 1;
				constexpr unsigned int PD_EES_Get				= 2;
				constexpr unsigned int PD_EES_Put				= 3;
			constexpr unsigned int PD_Ele_Map			= 1;
				constexpr unsigned int PD_Ele_MapActie			= 0;
			constexpr unsigned int PD_PMapSet_Map		= 2;
				constexpr unsigned int PD_PMapSet_Select		= 0;
	}

	bool PollingDrivenSetTest(Element& Ele, Set& S);

	extern Set PollingDrivenSet;

	bool NewPollingDrivenFunction(Element& Domain, Element& Range);

	extern Map NewPollingDriven;

	bool SetSuperIndexPollingDrivenFunction(Element& Domain, Element& Range);

	extern Map SetSuperIndexPollingDriven;

	bool GetSuperIndexPollingDrivenFunction(Element& Domain, Element& Range);

	extern Map GetSuperIndexPollingDriven;

	bool SetEESPollingDrivenFunction(Element& Domain, Element& Range);

	extern Map SetEESPollingDriven;

	bool GetEESPollingDrivenFunction(Element& Domain, Element& Range);

	extern Map GetEESPollingDriven;

	bool SetStatePollingDrivenFunction(Element& Domain, Element& Range);

	extern Map SetStatePollingDriven;

	bool GetStatePollingDrivenFunction(Element& Domain, Element& Range);

	extern Map GetStatePollingDriven;

	bool SetQuestionNodePollingDrivenFunction(Element& Domain, Element& Range);

	extern Map SetQuestionNodePollingDriven;

	bool GetQuestionNodePollingDrivenFunction(Element& Domain, Element& Range);

	extern Map GetQuestionNodePollingDriven;

	bool QuestionNodeConstructMapPollingDrivenFunction(Element& Domain, Element& Range);

	extern Map QuestionNodeConstructMapPollingDriven;

	bool QuestionNodeDestructMapPollingDrivenFunction(Element& Domain, Element& Range);

	extern Map QuestionNodeDestructMapPollingDriven;

	bool QuestionNodeConstructMapMapPollingDrivenFunction(Element& Domain, Element& Range);

	extern Map QuestionNodeConstructMapMapPollingDriven;

	namespace RQNCMDPD_Domain {
		constexpr unsigned int QuestionTreeNode			= 0;
		constexpr unsigned int EES						= 1;
		constexpr unsigned int DomainUInt				= 2;
		constexpr unsigned int EESParameter				= 3;
		constexpr unsigned int EESGetMap				= 4;
		constexpr unsigned int EESOccupyMap				= 5;
	}

	bool QuestionNodeConstructMapDomainPollingDrivenFunction(Element& Domain, Element& Range);

	extern Map QeustionNodeConstructMapDomainPollingDriven;

	bool RecursionQuestionNodeConstructMapDomainPollingDrivenFunction(Element& Domain, Element& Range);

	extern Map RecursionQuestionNodeConstructMapDomainPollingDriven;

	bool QuestionNodeDestructMapDomainPollingDrivenFunction(Element& Domain, Element& Range);

	extern Map QuestionNodeDestructMapDomainPollingDirven;

	bool RecursionQuestionNodeDestructMapDomainPollingDrivenFunction(Element& Domain, Element& Range);

	extern Map RecursionQuestionNodeDestructMapDomainPollingDriven;

	bool ReleasePollingDrivenFunction(Element& Domain, Element& Range);

	extern Map ReleasePollingDriven;

}