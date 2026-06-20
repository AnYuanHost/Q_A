#include"ESM_Parameter.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Question_Answer/h.cpp/All_Q_A.h"
#include"ElementEnvironment.h"

namespace Q_A {
	bool StringPairOrderSetTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if ((Ele.Size / sizeof(Element)) % 2 == 0) {
				return true;
			}
		}
		return false;
	}

	Set StringPairOrderSet(EmptyElement, StringPairOrderSetTest);

	bool StringPairOrderSelectSubEESFunction(Element& Domain, Element& Range)
	{
		unsigned int OrderLength = Domain.Size / sizeof(Element) / 2;
		Range.Size = sizeof(Element) * 2 * OrderLength;
		Range.KeySpace = new char[Range.Size];
		if (Range.KeySpace == nullptr) {
			return false;
		}
		for (unsigned int midI = 0; midI < OrderLength; midI++) {
			ElementNameToSuperIndexRQFunction(GetEleOrder(Domain, midI << 1), GetEleOrder(Range, midI << 1));
			CopyElementFunction(GetEleOrder(Domain, (midI << 1) + 1), GetEleOrder(Range, (midI << 1) + 1));
		}
		return true;
	}

	Map StringPairOrderSelectSubEES(&ElementOrderSet, &NullElementSet, StringPairOrderSelectSubEESFunction);

	bool StringPairOrderSelectElementFunction(Element& Domain, Element& Range)
	{
		unsigned int OrderLength = GetEleOrder(Domain, 1).Size / sizeof(Element) / 2;
		Range.Size = sizeof(Element) * OrderLength;
		Range.KeySpace = new char[Range.Size];
		Element EleParameter(sizeof(Element) * 3, new char[sizeof(Element) * 3]);
		Element UIntElement(sizeof(unsigned int), new char[sizeof(unsigned int)]);
		GetEleOrder(EleParameter, 0) |= GetEleOrder(Domain, 0);
		for (unsigned int midI = 0; midI < OrderLength; midI++) {
			GetEleOrder(EleParameter, 1) |= GetEleOrder(GetEleOrder(Domain, 1), midI << 1);
			GetEleOrder(EleParameter, 2) |= GetEleOrder(GetEleOrder(Domain, 1), (midI << 1) + 1);
#ifdef _DEBUG
			Element* EleTest1 = &GetEleOrder(EleParameter, 1);
			Element* EleTest2 = &GetEleOrder(EleParameter, 2);
#endif
			/*
			if (!SelectElementEnvironmentFunction(EleParameter, UIntElement)) {
				return false;
			}
			*/
			GetEleOrder(Range, midI) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), 0), GetUIntElement(UIntElement));
		}
		return true;
	}

	Map StringPairOrderSelectElement(&OrderedPairSet, &NullElementSet, StringPairOrderSelectElementFunction);
}