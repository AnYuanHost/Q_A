#pragma once
#include"E_S_M/h.cpp/E_S_M.h"

namespace Q_A {

	namespace Environment {
		constexpr unsigned int EnvironmentOrderLength	= 10;
		constexpr unsigned int EES						= 0;
		constexpr unsigned int KRSPDZ					= 1;
		constexpr unsigned int CoreKRSSuperIndex		= 2;
		constexpr unsigned int IntentionalityManager	= 3;
		constexpr unsigned int SystemSuperIndex			= 4;
		constexpr unsigned int AddressCreater			= 5;
		constexpr unsigned int CoreKRSDictionaries		= 6;
		constexpr unsigned int CoreKRSManager			= 7;
	}

	bool InitializeStaticEnvironmentElementFunction(Element& Domain, Element& Range);

	extern Map InitializeStaticEnvironmentElement;

	bool MainInitializeFunction(Element& Domain, Element& Range);

	extern Map MainInitialize;

	bool MainRecycleFunction(Element& Domain, Element& Range);

	extern Map MainRecycle;

	bool RecycleStaticEnvironmentElementFunction(Element& Domain, Element& Range);

	extern Map RecycleStaticEnvironmentElement;
}