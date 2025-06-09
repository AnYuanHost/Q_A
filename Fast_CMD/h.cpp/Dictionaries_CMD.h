#pragma once
#include"Intentionality/h.cpp/All_Intentionality.h"
#include"Initialize_CMD.h"

namespace Q_A {
	bool OpenIntentionalitySuperIndexDictionariesFunction(Element& Domain, Element& Range);

	extern Map OpenIntentionalitySuperIndexDictionaries;

	bool UpdateIntentionalitySuperIndexDictionariesFunction(Element& Domain, Element& Range);

	extern Map UpdateIntentionalitySuperIndexDictionaries;

	bool DictionariesCMDMainPrintfFunction(Element& Domain, Element& Range);

	extern Map DictionariesCMDMainPrintf;

	bool DictionariesCMDMainFunction(Element& Domain, Element& Range);

	extern Map DictionariesCMDMain;
}