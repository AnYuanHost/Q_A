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

	bool IntentionalityCMDLoginMainPrintfFunction(Element& Domain, Element& Range);

	extern Map IntentionalityCMDLoginMainPrintf;

	bool IntentionalityCMDLoginMainFunction(Element& Domain, Element& Range);

	extern Map IntentionalityCMDLoginMain;

	bool IntentionalityCMDRecursionLoginFunction(Element& Domain, Element& Range);

	extern Map IntentionalityCMDRecursionLogin;

	bool IntentionalityCMDLogoutPrintfFunction(Element& Domain, Element& Range);

	extern Map IntentionalityCMDLogoutPrintf;

	bool IntentionalityCMDLogoutMainFunction(Element& Domain, Element& Range);

	extern Map IntentionalityCMDLogoutMain;

	bool IntentionalityCMDRecursionLogoutFunction(Element& Domain, Element& Range);
		
	extern Map IntentionalityCMDRecursionLogout;

	bool IntentionalityCMDSelectFunction(Element& Domain, Element& Range);

	extern Map IntentionalityCMDSelect;

	bool IntentionalityCMDSelectPrintfFunction(Element& Domain, Element& Range);

	extern Map IntentionalityCMDSelectPrintf;

	bool IntentionalityCMDSelectFailPrintfFunction(Element& Domain, Element& Range);

	extern Map IntentionalityCMDSelectFailPrintf;

	bool IntentionalityCMDSelectMainFunction(Element& Domain, Element& Range);

	extern Map IntentionalityCMDSelectMain;

	bool IntentionalityManageMainPrintfFunction(Element& Domain, Element& Range);

	extern Map IntentionalityManageMainPrintf;

	bool IntentionalityManageMainFunction(Element& Domain, Element& Range);

	extern Map IntentionalityManageMain;

	bool IntentionalityManageLoadFunction(Element& Domain, Element& Range);

	extern Map IntentionalityManageLoad;

	bool IntentionalitySingleManageCMDShowFunction(Element& Domain, Element& Range);

	extern Map IntentionalitySingleCMDShow;

	bool IntentionalitySingleManageCMDMainPrintfFunction(Element& Domain, Element& Range);

	extern Map IntentionalitySingleManageCMDMainPrintf;

	bool IntentionalitySingleManageCMDMainFunction(Element& Domain, Element& Range);

	extern Map IntentionalitySingleManageCMDMain;
}