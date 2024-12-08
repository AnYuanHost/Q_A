#include"Exception.h"

namespace Q_A {

	bool ThrowExceptionFunction(Element& Domain, Element& Range)
	{
		throw Range;
	}

	Map ThrowException(&NullElementSet, &ExceptionSet, ThrowExceptionFunction);

	bool ExceptionSuccessTestFunction(Element& Domain, Element& Range)
	{
		GetBoolElement(Range) = NullElementSetTest(Domain, NullElementSet);
		return true;
	}

	Map ExceptionSuccessTest(&ExceptionSet, &BoolSet, ExceptionSuccessTestFunction);
}