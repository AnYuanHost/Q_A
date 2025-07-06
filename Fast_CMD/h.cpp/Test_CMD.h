#pragma once
#include"Dictionaries_CMD.h"
#include"Intentionality_CMD.h"
#include"Solution_CMD.h"

namespace Q_A {

	bool PressureTestIntentionalityManageFunction(Element& Domain, Element& Range);

	extern Map PressureTestIntentionalityManage;

	bool TestCMDMainPrintfFunction(Element& Domain, Element& Range);

	extern Map TestCMDMainPrintf;

	bool TestCMDMainFunction(Element& Domain, Element& Range);

	extern Map TestCMDMain;
}