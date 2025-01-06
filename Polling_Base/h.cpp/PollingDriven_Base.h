#pragma once
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"QuestionNode_Base.h"

namespace Q_A {
	namespace PollingDriven_Struct {
		constexpr unsigned int PD_SuperIndex	= 0;
		constexpr unsigned int PD_EES			= 1;
		constexpr unsigned int PD_State			= 2;
		constexpr unsigned int PD_MapElement	= 3;
			constexpr unsigned int PD_Map_Domain		= 0;
			constexpr unsigned int PD_Map_Range			= 1;
			constexpr unsigned int PD_Map_Map			= 2;
		constexpr unsigned int PD_QuestionNode	= 4;
		constexpr unsigned int PD_Parameter		= 5;
		constexpr unsigned int PD_Map			= 6;
			constexpr unsigned int PD_EES_Map			= 1;
				constexpr unsigned int PD_EES_Occupy			= 0;
				constexpr unsigned int PD_EES_RelieveOccupy		= 1;
				constexpr unsigned int PD_EES_Get				= 2;
				constexpr unsigned int PD_EES_Put				= 3;
	}

	using namespace PollingDriven_Struct;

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

	bool ReleasePollingDrivenFunction(Element& Domain, Element& Range);

	extern Map ReleasePollingDriven;

}