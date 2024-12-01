#pragma once
#include"ESM_Base.h"

namespace Q_A {
#define ExceptionSet UniversalSet

#define ExceptionSetTest UniversalSetTest

	bool ThrowExceptionFunction(Element& Domain, Element& Range);

	extern Map ThrowException;

	namespace ExceptionCode {
constexpr unsigned int Success =				0;
constexpr unsigned int MemoryOut =				1;
constexpr unsigned int MapError =				2;
constexpr unsigned int RezeroElement =			3;
constexpr unsigned int OrderEmpty =				4;
constexpr unsigned int OrderOut =				5;
constexpr unsigned int ExceptionException =		6;

	}

}