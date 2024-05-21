#include "Expression_Base.h"

namespace Q_A {
	bool ExpressionSetTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (ActiveMapSetTest(GetEleOrder(Ele, 1), ActiveMapSet) &&
				ElementOrderSetTest(GetEleOrder(Ele,0),ElementOrderSet) &&
				BoolSetTest(GetEleOrder(Ele,2), BoolSet)) {
				unsigned int Number = GetEleOrder(Ele, 1).Size / sizeof(Element);
				for (unsigned int midI = 0; midI < Number; midI++) {
					if (!ExpressionSetTest(GetEleOrder(GetEleOrder(Ele, 0), midI), ExpressionSet)) {
						return false;
					}
				}
				return true;
			}
		}
		return false;
	}

	Set ExpressionSet(EmptyElement, ExpressionSetTest);

	bool ConstExpressionAssigningFunction(Element& Domain, Element& Range)
	{
		Range |= Domain;
		return true;
	}

	Map ConstExpressionAssigning(&UniversalSet, &UniversalSet, ConstExpressionAssigningFunction);

	bool ConstExpressionDomainAssigningFunction(Element& Domain, Element& Range)
	{
		GetEleOrder(GetEleOrder(Range, 1), 0) &= Domain;
		return true;
	}

	Map ConstExpressionDomainAssigning(&UniversalSet, &ExpressionSet, ConstExpressionDomainAssigningFunction);

	bool ExpressionDomainQuoteFunction(Element& Domain, Element& Range)
	{
		GetEleOrder(GetEleOrder(Range, 1), 0) |= Domain;
		return true;
	}

	Map ExpressionDomainQuote(&UniversalSet, &ExpressionSet, ExpressionDomainQuoteFunction);

	bool GetExpressionValueFunction(Element& Domain, Element& Range)
	{
		if (GetBoolElement(GetEleOrder(Range, 2))) {
			return true;
		}
		unsigned int Number = GetEleOrder(Range, 0).Size / sizeof(Element);
		bool Statues = true;
		if (Number == 1) {
			GetExpressionValueFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 0), 0));
			GetEleOrder(GetEleOrder(Range, 1), 0) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), 0),1),1);
			if (NullElementSetTest(GetEleOrder(GetEleOrder(Range, 1), 0), NullElementSet)) {
				Statues = false;
			}
		}
		else {
			for (unsigned int midI = 0; midI < Number; midI++) {
				GetExpressionValueFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 0), Number));
				GetEleOrder(GetEleOrder(GetEleOrder(Range, 1), 0), Number) |=
					GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), Number), 1), 1);
				if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, 1), 0), Number), NullElementSet)) {
					Statues = false;
				}
			}
		}
		if (Statues) {

#ifdef _DEBUG
			Element Test;
			Test |= GetEleOrder(GetEleOrder(Range, 1), 0);
			Test |= GetEleOrder(GetEleOrder(Range, 1), 1);
			Test |= GetEleOrder(GetEleOrder(Range, 1), 2);
			Test |= EmptyElement;
#endif

			ActiveMapExecuteFunction(EmptyElement, GetEleOrder(Range, 1));

#ifdef _DEBUG
			Test |= GetEleOrder(GetEleOrder(Range, 1), 0);
			Test |= GetEleOrder(GetEleOrder(Range, 1), 1);
			Test |= GetEleOrder(GetEleOrder(Range, 1), 2);
			Test |= EmptyElement;
#endif
		}
		return true;
	}

	Map GetExpressionValue(&NullElementSet, &ExpressionSet, GetExpressionValueFunction);

	bool ReleaseExpressionDomainFunction(Element& Domain, Element& Range)
	{
		if (GetEleOrder(GetEleOrder(Range, 1), 0).Size == 0) {
			return true;
		}
		Element midActiveMap(sizeof(Element) * 3, (char*) new Element[3]);
		GetEleOrder(midActiveMap, 0) = EmptyElement;
		GetEleOrder(midActiveMap, 1) |= GetEleOrder(GetEleOrder(Range, 1), 0);
		GetEleOrder(midActiveMap, 2) |= Domain;
		if (!ActiveMapExecuteFunction(EmptyElement, midActiveMap)) {
			return false;
		}
		GetEleOrder(GetEleOrder(Range, 1), 0) |= EmptyElement;
		return true;
	}

	Map ReleaseExpressionDomain(&MapSet, &ExpressionSet, ReleaseExpressionDomainFunction);

	bool ReleaseExpressionRangeFunction(Element& Domain, Element& Range)
	{
		if (GetEleOrder(GetEleOrder(Range, 1), 1).Size == 0) {
			return true;
		}
		Element midActiveMap(sizeof(Element) * 3, (char*) new Element[3]);
		GetEleOrder(midActiveMap, 0) = EmptyElement;
		GetEleOrder(midActiveMap, 1) |= GetEleOrder(GetEleOrder(Range, 1), 1);
		GetEleOrder(midActiveMap, 2) |= Domain;
		if (!ActiveMapExecuteFunction(EmptyElement, midActiveMap)) {
			return false;
		}
		GetEleOrder(GetEleOrder(Range, 1), 1) |= EmptyElement;
		return true;
	}

	Map ReleaseExpressionRange(&MapSet, &ExpressionSet, ReleaseExpressionRangeFunction);

	bool ExpressionIndexPairTest(Element& Ele, Set& S)
	{
		if (OrderedPairTest(Ele, OrderedPairSet)) {
			if (ExpressionSetTest(GetEleOrder(Ele, 0), ExpressionSet) &&
				UIntSetTest(GetEleOrder(Ele, 1), UIntSet)) {
				if(GetUIntElement(GetEleOrder(Ele,1)) < GetEleOrder(GetEleOrder(Ele,0),0).Size / sizeof(Element))
					return true;
			}
		}
		return false;
	}

	Set ExpressionIndexPair(EmptyElement, ExpressionIndexPairTest);

	bool ShallowGetSubExpressionFunction(Element& Domain, Element& Range)
	{
		Range |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), 0), GetUIntElement(GetEleOrder(Domain, 1)));
		return true;
	}

	Map ShallowGetSubExpression(&ExpressionIndexPair, &NullElementSet, ShallowGetSubExpressionFunction);

	bool GetSubExpressionFunction(Element& Domain, Element& Range)
	{
		Range &= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), 0), GetUIntElement(GetEleOrder(Domain, 1)));
		return true;
	}

	Map GetSubExpression(&ExpressionIndexPair, &NullElementSet, GetSubExpressionFunction);

	bool PutSubExpressionFunction(Element& Domain, Element& Range)
	{
		GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), 0), GetUIntElement(GetEleOrder(Range, 1))) &= Domain;
		return true;
	}

	Map PutSubExpression(&ExpressionSet, &ExpressionIndexPair, PutSubExpressionFunction);

	bool NewExpressionFunction(Element& Domain, Element& Range)
	{
		Range.Size = sizeof(Element) * 3;
		Range.KeySpace = new char[Range.Size];
		if (Range.KeySpace == nullptr) {
			return false;
		}

		NewUIntElementOrderFunction(Domain, GetEleOrder(Range, 0));

		GetEleOrder(Range, 1).Size = sizeof(Element) * 3;
		GetEleOrder(Range, 1).KeySpace = new char[GetEleOrder(Range, 1).Size];

		GetEleOrder(GetEleOrder(Range, 1), 0) |= EmptyElement;
		GetEleOrder(GetEleOrder(Range, 1), 1) |= EmptyElement;
		GetEleOrder(GetEleOrder(Range, 1), 2) |= EmptyElement;

		if (GetEleOrder(Range, 0).KeySpace == nullptr ||
			GetEleOrder(Range, 1).KeySpace == nullptr) {
			return false;
		}

		if (GetUIntElement(Domain) > 1) {
			GetEleOrder(GetEleOrder(Range, 1), 0).Size = sizeof(Element) * GetUIntElement(Domain);
			GetEleOrder(GetEleOrder(Range, 1), 0).KeySpace = new char[GetEleOrder(GetEleOrder(Range, 1), 0).Size];
			if (GetEleOrder(GetEleOrder(Range, 1), 0).KeySpace == nullptr) {
				return false;
			}
		}

		GetEleOrder(Range, 2).Size = sizeof(bool);
		GetEleOrder(Range, 2).KeySpace = new char[GetEleOrder(Range, 2).Size];

		if (GetEleOrder(Range, 2).KeySpace == nullptr) {
			return false;
		}

		return true;
	}


	Map NewExpression(&UIntSet, &NullElementSet, &NewExpressionFunction);

	bool ReleaseExpressionFunction(Element& Domain, Element& Range)
	{
		unsigned int SubExpressionNumber = GetEleOrder(Range, 0).Size / sizeof(Element);
		for (unsigned int midI = 0; midI < SubExpressionNumber; midI++) {
			if (!ReleaseExpressionFunction(EmptyElement,GetEleOrder(GetEleOrder(Range,0),midI))) {
				return false;
			}
		}
		if (
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 0)) &&
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 1)) &&
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 2)) &&
			ReleaseElementFunction(EmptyElement, Range)) {
			return true;
		}
		return false;
	}

	Map ReleaseExpression(&NullElementSet, &ExpressionSet, ReleaseExpressionFunction);

	bool GetExpressionRangeFunction(Element& Domain, Element& Range)
	{
		Range &= GetEleOrder(GetEleOrder(Domain, 1), 1);
		return true;
	}

	Map GetExpressionRange(&ExpressionSet, &NullElementSet, GetExpressionRangeFunction);

	bool PutExpressionRangeFunction(Element& Domain, Element& Range)
	{
		GetEleOrder(GetEleOrder(Range, 1), 1) &= Domain;
		return true;
	}

	Map PutExpressionRange(&UniversalSet, &ExpressionSet, PutExpressionRangeFunction);

	bool SetExpressionMapFunction(Element& Domain, Element& Range)
	{
		GetEleOrder(GetEleOrder(Range, 1), 2) |= Domain;
		return true;
	}

	Map SetExpressionMap(&MapSet, &ExpressionSet, SetExpressionMapFunction);

	bool ExpressionSuperIndexNodeTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (ElementOrderSetTest(GetEleOrder(Ele, 0), ElementOrderSet) &&
				SuperIndexSetTest(GetEleOrder(Ele, 1),SuperIndexSet) &&
				SuperIndexSetTest(GetEleOrder(Ele, 2), SuperIndexSet)) {
				unsigned int SubExpressionNumber = GetEleOrder(Ele, 0).Size / sizeof(Element);
				for (unsigned int midI = 0; midI < SubExpressionNumber; midI++) {
					if (!(ExpressionSuperIndexNodeTest(GetEleOrder(GetEleOrder(Ele, 0), midI), ExpressionSuperIndexNode))) {
						return false;
					}
				}
				return true;
			}
		}
		return false;
	}

	Set ExpressionSuperIndexNode(EmptyElement, ExpressionSuperIndexNodeTest);

	bool ExpressionSuperIndexNodeToExpressionFunction(Element& Domain, Element& Range)
	{
		Element midUInt(sizeof(unsigned int), new char[sizeof(unsigned int)]);
		Element midMapElement;
		GetUIntElement(midUInt) = GetEleOrder(Domain, 0).Size / sizeof(Element);
		NewExpressionFunction(midUInt, Range);
		SuperIndexToElementRQFunction(GetEleOrder(Domain, 1), midMapElement);
		SetExpressionMapFunction(midMapElement, Range);
		if (GetEleOrder(Domain, 2).Size != 0) {
			Element midMap(sizeof(Element) * 3, new char[sizeof(Element) * 3]);
			if (midMap.KeySpace == nullptr) {
				return false;
			}
			GetEleOrder(midMap, 0) |= EmptyElement;
			GetEleOrder(midMap, 1) |= EmptyElement;
			SuperIndexToElementRQFunction(GetEleOrder(Domain, 2), GetEleOrder(midMap, 2));
			if (!ActiveMapExecuteFunction(EmptyElement, midMap)) {
				return false;
			}
			PutExpressionRangeFunction(GetEleOrder(midMap, 2), Domain);
		}
		for (unsigned midI = 0; midI < GetUIntElement(midUInt); midI++) {
			ExpressionSuperIndexNodeToExpressionFunction(GetEleOrder(GetEleOrder(Domain, 0), midI), GetEleOrder(GetEleOrder(Range, 0), midI));
		}

		midMapElement |= EmptyElement;
		return true;
	}

	Map ExpressionSuperIndexNodeToExpression(&ExpressionSuperIndexNode, &NullElementSet, ExpressionSuperIndexNodeToExpressionFunction);

	bool NewExpressionSuperIndexNodeFunction(Element& Domain, Element& Range)
	{
		Range.Size = sizeof(Element) * 3;
		Range.KeySpace = new char[Range.Size];
		if (Range.KeySpace == nullptr) {
			return false;
		}

		NewUIntElementOrderFunction(Domain, GetEleOrder(Range, 0));

		GetEleOrder(Range, 1) |= EmptyElement;
		GetEleOrder(Range, 2) |= EmptyElement;

		return true;
	}

	Map NewExpressionSuperIndexNode(&UIntSet, &NullElementSet, NewExpressionSuperIndexNodeFunction);

	bool ExpressionStreamNodeTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			unsigned int NodeLength = 1;
			unsigned int OrderLength = Ele.Size / sizeof(Element);
			for (unsigned int midI = 0; midI < OrderLength; midI++) {
				if (!(UIntSetTest(GetEleOrder(GetEleOrder(Ele, OrderLength), 0), UIntSet) &&
					SuperIndexSetTest(GetEleOrder(GetEleOrder(Ele,OrderLength),1),SuperIndexSet) &&
					SuperIndexSetTest(GetEleOrder(GetEleOrder(Ele,OrderLength),2),SuperIndexSet))){
					return false;
				}
				NodeLength += GetUIntElement(GetEleOrder(GetEleOrder(Ele, OrderLength), 0));
			}
			if (NodeLength == OrderLength) {
				return true;
			}
			else {
				return false;
			}

		}
		return false;
	}

	Set ExpressionStreamNode(EmptyElement, ExpressionStreamNodeTest);

	bool ExpressionStreamNodeToSuperIndexNodeFunction(Element& Domain, Element& Range)
	{
		unsigned int SubExpressionLength;
		Element midUInt;
		NewUIntElementFunction(EmptyElement, midUInt);

		GetUIntElement(midUInt) = SubExpressionLength = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), 0), 0));

		NewExpressionSuperIndexNodeFunction(midUInt, Range);

		ElementNameToSuperIndexRQFunction(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), 0), 1), GetEleOrder(Range, 1));
		ElementNameToSuperIndexRQFunction(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), 0), 2), GetEleOrder(Range, 2));

		GetUIntElement(GetEleOrder(Domain, 1))++;

		for (unsigned int midI = 0; midI < SubExpressionLength; midI++){
			ExpressionStreamNodeToSuperIndexNodeFunction(Domain, GetEleOrder(Range, midI));
		}
		return true;
	}

	Map ExpressionStreamNodeToSuperIndexNode(&OrderedPairSet, &NullElementSet, ExpressionStreamNodeToSuperIndexNodeFunctuion);
}
