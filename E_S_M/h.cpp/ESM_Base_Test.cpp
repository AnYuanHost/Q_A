#include"ESM_Base_Test.h"

namespace Q_A {
	namespace Code_Test {
		bool ESMbaseTotalTestFunction(Element& Domain, Element& Range)
		{
			Element ParameterPair;
			Element UIntElement;
			Element ActiveMapParameter;
			Element UIntElementOrder;
			Element PointerElement;
			Element ArrayElement;

			Element sign;

			NewOrderedPairFunction(EmptyElement, ParameterPair);
			NewUIntElementFunction(EmptyElement, UIntElement);
			NewActiveMapFunction(EmptyElement, ActiveMapParameter);
			UIntNewElementOrderFunction(ParameterPair, UIntElementOrder);
			NewPointerElementFunction(EmptyElement, PointerElement);

			Element Parameter;
			CopyOrderedPairFunction(ParameterPair, Parameter);
			GetPairFirstElementFunction(Parameter, ParameterPair);
			GetPairSecoundElementFunction(Parameter, ParameterPair);
			PutPairFirstElementFunction(ParameterPair, Parameter);
			PutPairSecoundElementFunction(ParameterPair, Parameter);

			UIntSuccessFunction(UIntElement, ParameterPair);
			ResizeElementFunction(GetEleOrder(ParameterPair, 1), UIntElement);

			CopyElementFunction(UIntElement, ParameterPair);
			SwapElementFunction(UIntElement, ParameterPair);
			ReleaseElementFunction(EmptyElement, ParameterPair);

			CareElementFunction(UIntElement, ParameterPair);
			ZeroElementFunction(EmptyElement, ParameterPair);

			ActiveMapExecuteFunction(EmptyElement, ActiveMapParameter);

			CharZeroFunction(EmptyElement, ParameterPair);
			CharNextFunction(EmptyElement, ParameterPair);
			ReleaseElementFunction(EmptyElement, ParameterPair);

			ElementOrderationFunction(EmptyElement, ParameterPair);
			ElementOrderMergeFunction(UIntElement, ParameterPair);
			ReleaseElementFunction(EmptyElement, ParameterPair);

			UIntGetElementOrderFunction(UIntElementOrder, ParameterPair);
			UIntGetQuoteElementOrderFunction(UIntElementOrder, ParameterPair);
			PushElementOrderFunction(UIntElementOrder, ParameterPair);
			ReleaseElementFunction(EmptyElement, ParameterPair);

			HeadPopElementOrderFunction(UIntElementOrder, ParameterPair);
			TailPopElementOrderFunction(UIntElementOrder, ParameterPair);
			RandomPopElementOrderFunction(UIntElementOrder, ParameterPair);
			ReleaseElementFunction(EmptyElement, ParameterPair);

			GetPointerSFunction(PointerElement, ParameterPair);
			PutPointerSFunction(PointerElement, ParameterPair);

			TwoCharEqualFunction(EmptyElement, ParameterPair);

			ElementEqualFunction(ParameterPair, sign);
			ReleaseElementFunction(EmptyElement, ParameterPair);

			GetArraySectionFunction(ArrayElement, ParameterPair);
			PutArraySectionFunction(ArrayElement, ParameterPair);
			GetElementPointerFunction(ArrayElement, ParameterPair);
			CopySetElementFunction(ArrayElement, ParameterPair);
			ReleaseElementFunction(EmptyElement, ParameterPair);

			SetSetParameterFunction(Parameter, ParameterPair);
			GetSetParameterFunction(Parameter, ParameterPair);

			CarePointerFunction(Parameter, ParameterPair);

			EmptyMapFunction(EmptyElement, EmptyElement);
			return true;
		}

		Map ESMbaseTotalTest(&NullElementSet, &NullElementSet, ESMbaseTotalTestFunction);
	}
}