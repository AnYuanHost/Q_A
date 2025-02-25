#pragma once
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"

namespace Q_A {
	bool IntentionalObjectSetTest(Element& Ele, Set& S);

	extern Set IntentionalObjectSet;

	bool NewIntentionalObjectFunction(Element& Domain, Element& Range);

	extern Map NewIntentionalObject;

	bool ReleaseIntentionalObjectFunction(Element& Domain, Element& Range);

	extern Map ReleaseIntentionalObject;

	bool SelectIntentionalObjectFunction(Element& Domain, Element& Range);

	extern Map SelectIntentionalObject;

	bool AddIntentionalObjectFunction(Element& Domain, Element& Range);

	extern Map AddIntentionalObject;

	bool RemoveIntentionalObjectFunction(Element& Domain, Element& Range);

	extern Map RemoveIntentionalObject;

	bool ReadIntentionalObjectFunction(Element& Domain, Element& Range);

	extern Map ReadIntentionalObject;

	bool GetIntentionalObjectFunction(Element& Domain, Element& Range);

	extern Map GetIntentionalObject;

	bool PutIntentionalObjectFunction(Element& Domain, Element& Range);

	extern Map PutIntentionalObject;
}