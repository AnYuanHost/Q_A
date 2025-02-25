#pragma once
#include"Intentional.h"
#include"I_O/h.cpp/All_I_O.h"
#include"ESM_Manage/h.cpp/ElementEnvironment.h"

namespace Q_A{
	bool IntentionalSuperIndexToTxtAddressFunction(Element& Domain, Element& Range);

	extern Map IntentionalSuperIndexToTxtAddress;

	bool FstreamReadIntentionalObjectFunction(Element& Domain, Element& Range);

	extern Map FstreamReadIntentionalObject;

	bool FstreamWriteIntentionalObjectFunction(Element& Domain, Element& Range);

	extern Map FstreamWriteIntentionalObject;

	namespace IntentionalAsender_Struct {
		constexpr unsigned int IA_Order_Size		= 0;
		constexpr unsigned int IA_Order_Index		= 1;
		constexpr unsigned int IA_Order				= 2;
		constexpr unsigned int IA_EES				= 3;
		constexpr unsigned int IA_SubEES_SuperIndex = 4;
	}

	bool IntentionalAsenderTest(Element& Ele, Set& S);

	extern Set IntentionalAsender;

	bool NewIntentionalAsenderFunction(Element& Domain, Element& Range);

	extern Map NewIntentionalasender;

	bool SetIntentionalAsenderOrderFunction(Element& Domain, Element& Range);

	extern Map SetIntentionalAsenderOrder;

	bool SetIntentionalAsenderOrderEESFunction(Element& Domain, Element& Range);

	extern Map SetIntentionalAsenderOrderEES;

	bool SetIntentionalAsenderOrderSubEESSuperIndexFunction(Element& Domain, Element& Range);

	extern Map SetIntentionalAsenderOrderSubEESSuperIndex;

	bool NextIntentionalAsenderFunction(Element& Domain, Element& Range);

	extern Map NextIntentionalAsender;

	bool ReleaseIntentionalAsenderFunction(Element& Domain, Element& Range);

	extern Map ReleaseIntentionalAsender;
}