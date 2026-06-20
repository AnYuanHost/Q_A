#include"PDZ_KRS_Pipe.h"
#include"E_S_M\h.cpp\All_E_S_M.h"
#include"QuestionNode_Base.h"

namespace Q_A {
	using namespace PDZ_KRS_Pipe_Struct;

	bool PDZ_KRS_PipeTest(Element& Ele, Set& Set)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				return true;
			}
		}
		return false;
	}

	Set PDZ_KRS_Pipe(EmptyElement, PDZ_KRS_PipeTest);

	bool NewPDZ_KRS_PipeFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);
		return true;
	}

	Map NewPDZ_KRS_Pipe(&NullElementSet, &NullElementSet, NewPDZ_KRS_PipeFunction);

	bool ReleasePDZ_KRS_PipeFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleasePDZ_KRS_Pipe(&NullElementSet, &PDZ_KRS_Pipe, ReleasePDZ_KRS_PipeFunction);
}