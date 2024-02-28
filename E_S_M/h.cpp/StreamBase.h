#pragma once
#include"ESM_Base.h"

namespace Q_A {
#define StreamSet UniversalSet

	bool CharStreamGetParameterTest(Element& Ele, Set& S);

	extern Set CharStreamGetParameterSet;

	bool CharStreamGetFunction(Element& Domain, Element& Range);

	extern Map CharStreamGet;
}