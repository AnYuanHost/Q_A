#include"Exception.h"

namespace Q_A {

	bool ThrowExceptionFunction(Element& Domain, Element& Range)
	{
		throw Range;
	}

	Map ThrowException(&NullElementSet, &ExceptionSet, ThrowExceptionFunction);

	bool ThrowSuccessFunction(Element& Domain, Element& Range)
	{
		ThrowSuccessFunction(EmptyElement, EmptyElement);
	}

	Map ThrowSuccess(&NullElementSet, &NullElementSet, ThrowSuccessFunction);

	bool ExceptionSuccessTestFunction(Element& Domain, Element& Range)
	{
		GetBoolElement(Range) = NullElementSetTest(Domain, NullElementSet);
		return true;
	}

	Map ExceptionSuccessTest(&ExceptionSet, &BoolSet, ExceptionSuccessTestFunction);
}