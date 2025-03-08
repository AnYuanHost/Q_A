#pragma once
#include"SolutionFactory.h"
#include"Intentionality/h.cpp/Intentionality_Manager.h"
#include"Intentionality/h.cpp/Intentionality_SuperIndex.h"
#include"I_O/h.cpp/All_I_O.h"

namespace Q_A {

	namespace IntentionalityCreater {
		bool CreateIntentionality_SBIIAOIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBIIAOI;

		bool CreateIntentionality_SBCNMIFunction(Element& Domain, Element& Range);

		extern Map CreateInetntional_SBCNMI;

		bool CreateIntentionality_SBCNSIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBCNSI;

		bool CreateIntentionality_SBCNIIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBCNII;

		bool CreateIntentionality_SBCNILIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBCILI;

		bool CreateIntentionality_SBILIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBILI;

		bool CreateIntentionality_SBIAOIFunction(Element& Domain, Element& Range);

		extern Map CreateIntentionality_SBIAOI;
	}

	namespace Code_Test {
		bool CreateSolutionBootstrapKnowledgeFunction(Element& Domain, Element& Range);

		extern Map CreateSolutionBootstrapKnowledge;
	}
}