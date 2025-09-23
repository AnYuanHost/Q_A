#pragma once
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"

namespace Q_A {

	namespace Environment {
		constexpr unsigned int EnvironmentOrderLength	= 10;
		constexpr unsigned int EES						= 0;
		constexpr unsigned int KRSPDZ					= 1;
	}

	bool MainInitializeFunction(Element& Domain, Element& Range);

	extern Map MainInitialize;
}