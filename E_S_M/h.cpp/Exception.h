#pragma once
#include"ESM_Base.h"

namespace Q_A {
#define ExceptionSet UniversalSet

#define ExceptionSetTest UniversalSetTest

	bool ThrowExceptionFunction(Element& Domain, Element& Range);

	extern Map ThrowException;

	namespace ExceptionCode {
#define Success 0
#define MemoryOut 1
#define MapError 2
#define RezeroElement 3
#define OrderEmpty 4
#define OrderOut 5
#define ExceptionException 6

	}

}