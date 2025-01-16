#pragma once
#include"PollingDriven_Zero_Base.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"

namespace Q_A {

	bool LoginEESMapFunction(Element& Domain, Element& Range);

	extern Map LoginEESMap;

	bool NewZeroPollingDrivenZeroFunction(Element& Domain, Element& Range);

	extern Map NewZeroPollingDrivenZero;

	namespace Code_Test {
		bool ZeroPollingDrivenZeroTotalTestFunction(Element& Domain, Element& Range);

		extern Map ZeroPollingDrivenZeroTotalTest;
	}
}