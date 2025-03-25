#include"ESM_Base_Test.h"

namespace Q_A {
	namespace Code_Test {
		bool ESMbaseTotalTestFunction(Element& Domain, Element& Range)
		{	
			bool BoolState;
			BoolState = true;
			try {
				Element ParameterPair;
				Element UIntElement;
				Element ActiveMapParameter;
				Element UIntElementOrder;
				Element PointerElement;

				Element midUIntElement;

				Element NameTemplate;
				NameTemplate.Size = 7;
				NameTemplate.KeySpace = new char[7];
				NameTemplate.KeySpace[0] = 'N';
				NameTemplate.KeySpace[1] = 'a';
				NameTemplate.KeySpace[2] = 'm';
				NameTemplate.KeySpace[3] = 'e';
				NameTemplate.KeySpace[4] = '0';
				NameTemplate.KeySpace[5] = '0';
				NameTemplate.KeySpace[6] = '\0';


				NewOrderedPairFunction(EmptyElement, ParameterPair);
				NewUIntElementFunction(EmptyElement, UIntElement);
				NewActiveMapFunction(EmptyElement, ActiveMapParameter);

				GetUIntElement(UIntElement) = 3;
				UIntNewElementOrderFunction(UIntElement, UIntElementOrder);
				NewPointerElementFunction(EmptyElement, PointerElement);

				Element Parameter;
				GetUIntElement(UIntElement) = 1;
				GetEleOrder(ParameterPair, 0) |= UIntElement;
				GetEleOrder(ParameterPair, 1) |= NameTemplate;

				CopyOrderedPairFunction(ParameterPair, Parameter);
				GetPairFirstElementFunction(UIntElement, Parameter);
				GetPairSecoundElementFunction(UIntElement, Parameter);
				PutPairFirstElementFunction(UIntElement, Parameter);
				PutPairSecoundElementFunction(UIntElement, Parameter);

				UIntSuccessFunction(Parameter, midUIntElement);
				ResizeElementFunction(UIntElement, midUIntElement);

				GetUIntElement(UIntElement) = 2;
				CopyElementFunction(UIntElement, midUIntElement);
				SwapElementFunction(UIntElement, midUIntElement);

				ReleaseElementFunction(EmptyElement, midUIntElement);

				CareElementFunction(UIntElement, midUIntElement);
				ZeroElementFunction(EmptyElement, midUIntElement);

				ActiveMapExecuteFunction(EmptyElement, ActiveMapParameter);

				Element charpar;

				CharZeroFunction(EmptyElement, charpar);
				CharNextFunction(EmptyElement, charpar);
				ReleaseElementFunction(EmptyElement, charpar);

				ElementOrderationFunction(EmptyElement, midUIntElement);
				ElementOrderMergeFunction(EmptyElement, midUIntElement);
				ReleaseElementFunction(EmptyElement, midUIntElement);

				GetEleOrder(ParameterPair, 0) |= UIntElement;
				GetEleOrder(ParameterPair, 1) |= NameTemplate;
				UIntGetElementOrderFunction(ParameterPair, UIntElementOrder);
				UIntGetQuoteElementOrderFunction(ParameterPair, UIntElementOrder);
				UIntPutElementOrderFunction(UIntElementOrder, Parameter);
				PushElementOrderFunction(UIntElement, UIntElementOrder);
				ReleaseElementFunction(EmptyElement, ParameterPair);

				GetEleOrder(ParameterPair, 0) |= UIntElement;
				GetEleOrder(ParameterPair, 1) |= NameTemplate;
				HeadPopElementOrderFunction(UIntElementOrder, ParameterPair);
				TailPopElementOrderFunction(UIntElementOrder, ParameterPair);
				RandomPopElementOrderFunction(UIntElementOrder, ParameterPair);
				ReleaseElementFunction(EmptyElement, ParameterPair);

				Element PointerSUIntPair;
				GetPointerSFunction(PointerSUIntPair, PointerElement);
				PutPointerSFunction(PointerElement, PointerSUIntPair);

				Element BoolTest;
				TwoCharEqualFunction(ParameterPair, BoolTest);

				ElementEqualFunction(ParameterPair, BoolTest);
				ReleaseElementFunction(EmptyElement, BoolTest);

				Element ArrayElement;
				PutArraySectionFunction(GetEleOrder(ParameterPair, 1), ArrayElement);
				GetArraySectionFunction(ArrayElement, Parameter);
				ReleaseElementFunction(EmptyElement, Parameter);

				GetElementPointerFunction(PointerElement, Parameter);

				CopySetElementFunction(ParameterPair, Parameter);
				ReleaseElementFunction(EmptyElement, Parameter);

				SetSetParameterFunction(Parameter, ParameterPair);
				GetSetParameterFunction(UIntElement, Parameter);

				CarePointerFunction(UIntElement, Parameter);

				EmptyMapFunction(EmptyElement, EmptyElement);

				ReleaseElementFunction(EmptyElement, UIntElement);
				ReleaseElementFunction(EmptyElement, ActiveMapParameter);
				ReleaseElementFunction(EmptyElement, UIntElementOrder);
				ReleaseElementFunction(EmptyElement, PointerElement);
				ReleaseElementFunction(EmptyElement, NameTemplate);
			}
			catch (Element& ExceptionElement) {
				BoolState = false;
			}
			
			return BoolState;
		}

		Map ESMbaseTotalTest(&NullElementSet, &NullElementSet, ESMbaseTotalTestFunction);
	}
}