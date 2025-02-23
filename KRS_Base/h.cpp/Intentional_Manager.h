#pragma once
#include"Intentional.h"
#include"I_O/h.cpp/All_I_O.h"

namespace Q_A{
	bool IntentionalSuperIndexToTxtAddressFunction(Element& Domain, Element& Range);

	extern Map IntentionalSuperIndexToTxtAddress;

	bool FstreamReadIntentionalObjectFunction(Element& Domain, Element& Range);

	extern Map FstreamReadIntentionalObject;

	bool FstreamWriteIntentionalObjectFunction(Element& Domain, Element& Range);

	extern Map FstreamWriteIntentionalObject;
}