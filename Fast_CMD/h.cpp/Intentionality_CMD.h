#pragma once
#include"Intentionality/h.cpp/All_Intentionality.h"

namespace Q_A {
	bool InitializeIntentionalityManageFunction(Element& Domain, Element& Range);

	extern Map InitializeIntentionalityManage;

	bool IntentionalityCMDMainPrintfFunction(Element& Domain, Element& Range);

	extern Map IntentionalityCMDMainPrintf;

	bool IntentionalityCMDMainFunction(Element& Domain, Element& Range);

	extern Map IntentionalityCMDMain;
}