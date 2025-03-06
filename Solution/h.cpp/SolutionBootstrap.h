#pragma once
#include"SolutionFactory.h"
#include"Intentional/h.cpp/Intentional_Manager.h"
#include"Intentional/h.cpp/Intentional_SuperIndex.h"
#include"I_O/h.cpp/All_I_O.h"

namespace Q_A {
	namespace IntentionalCreater {
		bool CreaterIntentional_SBIIAOIFunction(Element& Domain, Element& Range);

		extern Map CreaterIntentional_SBIIAOI;
	}
}