#pragma once
#include"ESM_Base.h"

namespace Q_A {
#define ExceptionSet UniversalSet

#define ExceptionSetTest UniversalSetTest

	bool ThrowExceptionFunction(Element& Domain, Element& Range);

	extern Map ThrowException;

}