#include"ESM_Exception.h"

namespace Q_A {
	bool NewException_ESMDefaultFunction(Element& Domain, Element& Range)
	{
		Range.Size = 1;
		Range.KeySpace = new char[1];
		if (Range.KeySpace == nullptr) {
			throw Element(ExceptionCode::MemoryOut, nullptr);
		}
		GetCharElement(Range) = 0;
		return true;
	}

	Map NewException_ESMDefault(&NullElementSet, &NullElementSet, NewException_ESMDefaultFunction);

}