#include"Exception.h"

namespace Q_A {

	bool ThrowExceptionFunction(Element& Domain, Element& Range)
	{
		throw Range;
	}

	Map ThrowException(&NullElementSet, &ExceptionSet, ThrowExceptionFunction);
}