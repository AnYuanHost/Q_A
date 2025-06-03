#pragma once
#include"Intentionality/h.cpp/All_Intentionality.h"
#include"Initialize_CMD.h"

namespace Q_A {
	bool InitializeIntentionalityManageFunction(Element& Domain, Element& Range);

	extern Map InitializeIntentionalityManage;

	bool IntentionalityCMDMainPrintfFunction(Element& Domain, Element& Range);

	extern Map IntentionalityCMDMainPrintf;

	bool IntentionalityCMDMainFunction(Element& Domain, Element& Range);

	extern Map IntentionalityCMDMain;

	bool IntentionalityCMDLoginMainFunction(Element& Domain, Element& Range);

	extern Map IntentionalityCMDLoginMain;

	bool IntentionalityManageMainPrintfFunction(Element& Domain, Element& Range);

	extern Map IntentionalityManageMainPrintf;

	bool IntentionalityManageMainFunction(Element& Domain, Element& Range);

	extern Map IntentionalityManageMain;

	bool IntentionalityManageLoadFunction(Element& Domain, Element& Range);

	extern Map IntentionalityManageLoad;
}