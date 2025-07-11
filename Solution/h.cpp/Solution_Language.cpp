#include"Solution_Language.h"

namespace Q_A {
	using namespace Solution_Language_Struct;

	using namespace Serial_Parallel_State;

	bool FstreamSolutionLanguageTestFunction(Element& Domain, Element& Range)
	{
		FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

		FstreamSolutionLanguageMapTestFunction(Domain, Range);

		if (!GetBoolElement(Range)) {
			return true;
		}

		FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

		FstreamSolutionLanguageMapTestFunction(Domain, Range);

		return true;
	}

	Map FstreanSolutionLanguageTest(&FstreamSet, &BoolSet, FstreamSolutionLanguageTestFunction);

	bool FstreamSolutionLanguageJumpSpaceFunction(Element& Domain, Element& Range)
	{
		bool WhileState;

		char FstreamIn;

		WhileState = true;

		while (WhileState) {
			FstreamSolutionLanguageEOFTestFunction(Domain, Range);

			if (GetBoolElement(Range)) {
				GetBoolElement(Range) = false;
				return true;
			}

			FstreamIn = GetFstreamElement(Domain).peek();

			switch (FstreamIn) {
			case '\n':
			case ' ':
			case '\t':
				FstreamIn = GetFstreamElement(Range).get();
				break;
			default:
				WhileState = false;
				break;
			}
		}

		return true;
	}

	Map FstreamSolutionLanguageJumpSpace(&NullElementSet, &FstreamSet, FstreamSolutionLanguageJumpSpaceFunction);

	bool FstreamSolutionLanguageEOFTestFunction(Element& Domain, Element& Range)
	{
		if (GetFstreamElement(Domain).peek() == EOF) {
			GetBoolElement(Range) = true;
		}
		else {
			GetBoolElement(Range) = false;
		}

		return true;
	}

	Map FstreamSolutionLanguageEOFTest(&FstreamSet, &BoolSet, FstreamSolutionLanguageEOFTestFunction);

	bool FstreamSolutionLanguageMapTestFunction(Element& Domain, Element& Range)
	{
		char InChar;

		InChar = GetFstreamElement(Domain).peek();

		if (InChar == EOF) {
			GetBoolElement(Range) = false;
			return true;
		}

		switch (InChar) {
		case '{':
			break;
		default:
			GetBoolElement(Range) = false;
			return true;
		}

		InChar = GetFstreamElement(Domain).get();

		FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

		bool WhileState = true;

		while (WhileState) {
			FstreamSolutionLanguageEOFTestFunction(Domain, Range);

			if (GetBoolElement(Range)) {
				GetBoolElement(Range) = false;
				return true;
			}

			FstreamSolutionLanguageMapEndTestFunction(Domain, Range);

			if (GetBoolElement(Range)) {
				GetBoolElement(Range) = true;
				break;
			}

			FstreamSolutionLanguageSerialParallelTestFunction(Domain, Range);

			if (GetBoolElement(Range) == Serial_State) {
				FstreamSolutionLanguageSerialTestFunction(Domain, Range);
			}
			else {
				FstreamSolutionLanguageParallelTestFunction(Domain, Range);
			}

			if (GetBoolElement(Range) == false) {
				GetBoolElement(Range) = false;
			}
			else {
				GetBoolElement(Range) = true;
			}
		}

		return true;
	}

	Map FstreamSolutionLanguageMapTest(&FstreamSet, &BoolSet, FstreamSolutionLanguageMapTestFunction);

	bool FstreamSolutionLanguageMapEndTestFunction(Element& Domain, Element& Range)
	{
		char InChar;

		InChar = GetFstreamElement(Domain).peek();

		if (InChar == '}') {
			InChar = GetFstreamElement(Domain).get();
			GetBoolElement(Range) = true;
		}
		else {
			GetBoolElement(Range) = false;
		}

		return true;
	}

	Map FstreamSolutionLanguageMapEndTest(&FstreamSet, &BoolSet, FstreamSolutionLanguageMapEndTestFunction);

	bool FstreamSolutionLanguageSerialParallelTestFunction(Element& Domain, Element& Range)
	{
		char InChar;

		InChar = GetFstreamElement(Domain).peek();

		if (InChar != '[') {
			InChar = GetFstreamElement(Domain).get();
			GetBoolElement(Range) = Serial_State;
		}
		else {
			GetBoolElement(Range) = Parallel_State;
		}

		return true;
	}

	Map FstreamSolutionLanguageSerialParallelTest(&FstreamSet, &BoolSet, FstreamSolutionLanguageSerialParallelTestFunction);

	bool FstreamSolutionLanguageRecursionInformationTestFunction(Element& Domain, Element& Range)
	{
		char InChar;

		InChar = GetFstreamElement(Domain).peek();

		if (InChar == '(') {
			InChar = GetFstreamElement(Domain).get();

			FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

			FstreamSolutionLanguageEOFTestFunction(Domain, Range);
			
			if (GetBoolElement(Range) == true) {
				GetBoolElement(Range) = false;
				return true;
			}

			FstreamSolutionLanguageRecursionInformationTestFunction(Domain, Range);

			if (GetBoolElement(Range) == false) {
				GetBoolElement(Range) = false;
				return true;
			}

			FstreamSolutionLanguageJumpSpaceFunction(Domain, Range);

			FstreamSolutionLanguageEOFTestFunction(Domain, Range);

			if (GetBoolElement(Range) == true) {
				GetBoolElement(Range) = false;
				return true;
			}


		}

		return true;
	}

	Map FstreamSolutionLanguageRecursionInformationTest(&FstreamSet, &BoolSet, FstreamSolutionLanguageRecursionInformationTestFunction);

	bool FstreamSolutionLanguageNodeStateTestFunction(Element& Domain, Element& Range)
	{
		return true;
	}

	Map FstreamSolutionLanguageNodeStateTest(&FstreamSet, &BoolSet, FstreamSolutionLanguageNodeStateTestFunction);

	bool FstreamSolutionLanguageSerialTestFunction(Element& Domain, Element& Range)
	{
		Element StringElement;
		NewStringFunction(EmptyElement, StringElement);

		GetFstreamElement(Domain) >> GetStringElement(StringElement);

		ReleaseStringFunction(EmptyElement, StringElement);

		FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

		FstreamSolutionLanguageRecursionInformationTestFunction(Domain, Range);

		if (GetBoolElement(Range) == false) {
			GetBoolElement(Range) = false;
			return true;
		}

		FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

		FstreamSolutionLanguageRecursionInformationTestFunction(Domain, Range);

		if (GetBoolElement(Range) == false) {
			GetBoolElement(Range) = false;
			return true;
		}

		FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

		FstreamSolutionLanguageNodeStateTestFunction(Domain, Range);

		if (GetBoolElement(Range) == false) {
			GetBoolElement(Range) = false;
		}
		else {
			GetBoolElement(Range) = true;
		}

		return true;
	}

	Map FstreamSolutionLanguageSerialTest(&FstreamSet, &BoolSet, FstreamSolutionLanguageSerialTestFunction);

	bool FstreamSolutionLanguageParallelTestFunction(Element& Domain, Element& Range)
	{
		bool WhileState = true;

		while (WhileState) {
			FstreamSolutionLanguageJumpSpaceFunction(EmptyElement, Domain);

			FstreamSolutionLanguageEOFTestFunction(Domain, Range);

			if (GetBoolElement(Range) == true) {
				GetBoolElement(Range) = false;
				return false;
			}

			FstreamSolutionLanguageParallelEndTestFunction(Domain, Range);

			if (GetBoolElement(Range)) {
				WhileState = false;
				break;
			}

			FstreamSolutionLanguageSerialParallelTestFunction(Domain, Range);

			if (GetBoolElement(Range) == Serial_State) {
				FstreamSolutionLanguageSerialTestFunction(Domain, Range);
			}
			else {
				FstreamSolutionLanguageParallelTestFunction(Domain, Range);
			}

			if (GetBoolElement(Range) == false) {
				GetBoolElement(Range) = false;
				WhileState = false;
				break;
			}
			else {
				GetBoolElement(Range) = true;
			}
		}

		return false;
	}

	Map FstreamSolutionLanguageParallelTest(&FstreamSet, &BoolSet, FstreamSolutionLanguageParallelTestFunction);

	bool FstreamSolutionLanguageParallelEndTestFunction(Element& Domain, Element& Range)
	{
		char InChar;
		
		InChar = GetFstreamElement(Domain).peek();

		if (InChar == ']') {
			InChar = GetFstreamElement(Domain).get();
			GetBoolElement(Range) = true;
		}
		else {
			GetBoolElement(Range) = false;
		}

		return false;
	}

	Map FstreamSolutionLanguageParallelEndTest(&FstreamSet, &BoolSet, FstreamSolutionLanguageParallelEndTestFunction);
}