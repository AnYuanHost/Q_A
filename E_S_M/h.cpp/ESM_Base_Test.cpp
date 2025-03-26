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

				Element ESMException;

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

				GetUIntElement(UIntElement) = 0;
				GetUIntElement(ESMException) = GetUIntElement(UIntElement);

				UIntNewElementOrderFunction(UIntElement, UIntElementOrder);
				NewPointerElementFunction(EmptyElement, PointerElement);

				Element Parameter;
				GetUIntElement(UIntElement) = 1;
				GetEleOrder(ParameterPair, 0) |= UIntElement;
				GetEleOrder(ParameterPair, 1) |= NameTemplate;

				Element first, second;
				CopyOrderedPairFunction(ParameterPair, Parameter);
				GetPairFirstElementFunction(first, Parameter);
				GetPairSecoundElementFunction(second, Parameter);

				if (GetUIntElement(first) != GetUIntElement(UIntElement) && GetUIntElement(second) != GetUIntElement(NameTemplate)) {
					BoolState = false;
					GetUIntElement(ESMException) = GetUIntElement(UIntElement);
					throw ESMException;
				}

				PutPairFirstElementFunction(Parameter, first);
				PutPairSecoundElementFunction(Parameter, second);

				if (GetUIntElement(first) != GetUIntElement(UIntElement) && GetUIntElement(second) != GetUIntElement(NameTemplate)) {
					BoolState = false;
					throw ESMException;
				}

				UIntSuccessFunction(Parameter, midUIntElement);
				ResizeElementFunction(UIntElement, midUIntElement);

				CopyElementFunction(UIntElement, midUIntElement);
				GetUIntElement(UIntElement) = 2;
				SwapElementFunction(UIntElement, midUIntElement);
				CareElementFunction(UIntElement, midUIntElement);

				if (GetUIntElement(midUIntElement) != 2) {
					BoolState = false;
					GetUIntElement(ESMException) = GetUIntElement(UIntElement);
					throw ESMException;
				}

				ReleaseElementFunction(EmptyElement, midUIntElement);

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

				if (UIntElementOrder.KeySpace[7] != 2) {
					BoolState = false;
					throw ESMException;
				}

				ReleaseElementFunction(EmptyElement, ParameterPair);

				GetEleOrder(ParameterPair, 0) |= UIntElement;
				GetEleOrder(ParameterPair, 1) |= NameTemplate;
				HeadPopElementOrderFunction(ParameterPair, first);
				TailPopElementOrderFunction(ParameterPair, second);
				RandomPopElementOrderFunction(ParameterPair, UIntElement);

				ReleaseElementFunction(EmptyElement, UIntElement);

				Element PointerSUIntPair;
				GetEleOrder(PointerSUIntPair, 0) |= NameTemplate;
				GetEleOrder(PointerSUIntPair, 1) |= UIntElement;
				GetPointerSFunction(PointerSUIntPair, PointerElement);
				ReleaseElementFunction(EmptyElement, PointerSUIntPair);
				PutPointerSFunction(PointerElement, PointerSUIntPair);


				Element BoolTest;
				TwoCharEqualFunction(ParameterPair, BoolTest);

				if (GetBoolElement(BoolTest) == false) {
					BoolState = false;
					throw ESMException;
				}
				ReleaseElementFunction(EmptyElement, BoolTest);

				ElementEqualFunction(ParameterPair, BoolTest);

				if (GetBoolElement(BoolTest) == false) {
					BoolState = false;
					throw ESMException;
				}

				ReleaseElementFunction(EmptyElement, BoolTest);
				
				Element ArrayElement;
				PutArraySectionFunction(GetEleOrder(ParameterPair, 1), ArrayElement);
				GetArraySectionFunction(ArrayElement, UIntElement);
				if (UIntElement.KeySpace != GetEleOrder(ParameterPair, 1).KeySpace + (unsigned long long)sizeof(unsigned int) + (unsigned long long)UIntElement.Size * GetUIntElement(GetEleOrder(ParameterPair, 1))) {
					BoolState = false;
					throw ESMException;
				}

				ReleaseElementFunction(EmptyElement, Parameter);

				GetUIntElement(UIntElement) = 3;
				CarePointerFunction(UIntElement, PointerElement);
				GetElementPointerFunction(PointerElement, Parameter);
				if (GetUIntElement(Parameter) != 3) {
					BoolState = false;
					GetUIntElement(ESMException) = GetUIntElement(UIntElement);
					throw ESMException;
				}
				ReleaseElementFunction(EmptyElement, Parameter);

				GetUIntElement(UIntElement) = 3;
				Element settest;
				Element setcopy;
				SetSetParameterFunction(UIntElement, settest);
				ReleaseElementFunction(EmptyElement, UIntElement);
				CopySetElementFunction(settest, setcopy);
				GetSetParameterFunction(setcopy, UIntElement);
				if (GetUIntElement(UIntElement) != 3) {
					BoolState = false;
					throw ESMException;
				}

				EmptyMapFunction(EmptyElement, EmptyElement);

				ReleaseElementFunction(EmptyElement, settest);
				ReleaseElementFunction(EmptyElement, UIntElement);
				ReleaseElementFunction(EmptyElement, ActiveMapParameter);
				ReleaseElementFunction(EmptyElement, UIntElementOrder);
				ReleaseElementFunction(EmptyElement, PointerElement);
				ReleaseElementFunction(EmptyElement, NameTemplate);
			}
			catch (...) {
				BoolState = false;
			}
			return BoolState;
		}

		Map ESMbaseTotalTest(&NullElementSet, &NullElementSet, ESMbaseTotalTestFunction);
	}
}