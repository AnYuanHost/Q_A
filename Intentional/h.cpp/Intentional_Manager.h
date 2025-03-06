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

	extern Map NewIntentionalAsender;

	bool SetIntentionalAsenderOrderFunction(Element& Domain, Element& Range);

	extern Map SetIntentionalAsenderOrder;

	bool SetIntentionalAsenderEESFunction(Element& Domain, Element& Range);

	extern Map SetIntentionalAsenderEES;

	bool SetIntentionalAsenderSubEESSuperIndexFunction(Element& Domain, Element& Range);

	extern Map SetIntentionalAsenderSubEESSuperIndex;

	bool NextIntentionalAsenderFunction(Element& Domain, Element& Range);

	extern Map NextIntentionalAsender;

	bool ZeroIntentionalAsenderFunction(Element& Domain, Element& Range);

	extern Map ZeroIntentionalAsender;

	bool ReleaseIntentionalAsenderFunction(Element& Domain, Element& Range);

	extern Map ReleaseIntentionalAsender;

	bool StreamToIntentionalAsenderOrderFunction(Element& Domain, Element& Range);

	extern Map StreamToIntentionalAsenderOrder;

	bool IntentionalAsenderOrderToStreamFunction(Element& Domain, Element& Range);

	extern Map IntentionalAsenderOrderToStream;

	bool ReleaseIntentionalAsenderOrderFunction(Element& Domain, Element& Range);

	extern Map ReleaseIntentionalAsenderOrder;

	bool IntentionalEmptyOrderTest(Element& Ele, Set& S);

	extern Set IntentionalEmptyOrder;

	bool NewIntentionalEmptyOrderFunction(Element& Domain, Element& Range);

	extern Map NewIntentionalEmptyOrder;

	bool FstreamReadIntentionalEmptyOrderFunction(Element& Domain, Element& Range);

	extern Map FstreamReadIntentionalEmptyOrder;

	bool FstreamWriteIntentionalEmptyOrderFunction(Element& Domain, Element& Range);

	extern Map FstreamWriteIntentionaEmptyOrder;

	bool LoginIntentionalEmptyOrderFunction(Element& Domain, Element& Range);

	extern Map LoginIntentionalEmptyOrder;

	bool LogoutIntentionalEmptyOrderFunction(Element& Domain, Element& Range);

	extern Map LogoutIntentionalEmptyOrder;

	bool ReleaseIntentionalEmptyOrderFunction(Element& Domain, Element& Range);

	extern Map ReleaseIntentionalEmptyOrder;

	namespace IntentionalSuperIndexManager_Struct {
		constexpr unsigned int ISIManager_PageNumber		= 0;
		constexpr unsigned int ISIManager_PageOrder			= 1;
		  constexpr unsigned int ISIManager_PageSize			= 16;
			//Index
				constexpr unsigned int ISIMPage_SuperIndex			= 0;
				constexpr unsigned int ISIMPage_End					= 1;
				constexpr unsigned int ISIMPage_EmptyNumber			= 2;
	}

	bool IntentionalSuperIndexManagerTest(Element& Ele, Set& S);

	extern Set IntentionalSuperInexManager;

	bool NewIntentionalSuperIndexManagerFunction(Element& Domain, Element& Range);

	extern Map NewIntentionalSuperIndexManager;

	bool FstreamReadIntentionalSuperIndexManagerFunction(Element& Domain, Element& Range);

	extern Map FstreamReadIntentionalSuperIndexManager;

	bool LoginIntentionalSuperIndexManagerFunction(Element& Domain, Element& Range);

	extern Map LoginIntentionalSuperIndexManager;

	bool LogoutIntentionalSuperIndexManagerFunction(Element& Domain, Element& Range);

	extern Map LogoutIntentionalSuperIndexManager;

	bool FstreamWriteIntentionalSuperIndexManagerFunction(Element& Domain, Element& Range);

	extern Map FstreamWriteIntentionalSuperIndexManager;

	bool ReleaseIntentionalSuperIndexManagerFunction(Element& Domain, Element& Range);

	extern Map ReleaseIntentionalSuperIndexManager;
}