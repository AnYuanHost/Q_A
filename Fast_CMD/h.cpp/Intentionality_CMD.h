#pragma once
#include"Intentionality/h.cpp/All_Intentionality.h"

namespace Q_A {
	bool InitializeIntentionalityManageFunction(Element& Domain, Element& Range);

	extern Map InitializeIntentionalityManage;

	bool IntentionalityCMDMainPrintfFunction(Element& Domain, Element& Range);

	extern Map IntentionalityCMDMainPrintf;

	bool IntentionalityCMDMainFunction(Element& Domain, Element& Range);

	extern Map IntentionalityCMDMain;

	bool IntentionalityManageMainPrintfFunction(Element& Domain, Element& Range);

	extern Map IntentionalityManageMainPrintf;

	bool IntentionalityManageMainFunction(Element& Domain, Element& Range);

	extern Map IntentionalityManageMain;
}