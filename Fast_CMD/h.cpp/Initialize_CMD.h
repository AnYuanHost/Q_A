#pragma once
#include"E_S_M/h.cpp/E_S_M.h"

namespace Q_A {

	namespace Environment {
		constexpr unsigned int EnvironmentOrderLength	= 10;
		constexpr unsigned int EES						= 0;
		constexpr unsigned int KRSPDZ					= 1;
		constexpr unsigned int CoreKRSSuperIndex		= 2;
		constexpr unsigned int IntentionalityManager	= 3;
	}

	bool MainInitializeFunction(Element& Domain, Element& Range);

	extern Map MainInitialize;
}