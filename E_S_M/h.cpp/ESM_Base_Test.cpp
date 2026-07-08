#include"ESM_Base_Test.h"
#include <Math/h.cpp/Math_Base.h>
#include"Exception.h"
#include"Test_Base.h"

namespace Q_A {
	namespace Code_Test {
		
		bool ESMbaseTotalTestFunction(Element& Domain, Element& Range)
		{	
			bool BoolState;
			BoolState = true;
			
			Element Booltest;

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

			Element ParameterPair1;
			Element ParameterPair2;

			NewOrderedPairFunction(EmptyElement, ParameterPair1);
			NewOrderedPairFunction(EmptyElement, ParameterPair2);

			NewUIntElementFunction(EmptyElement, UIntElement);
			NewUIntElementFunction(EmptyElement, midUIntElement);

			NewActiveMapFunction(EmptyElement, ActiveMapParameter);
			UIntNewElementOrderFunction(UIntElement, UIntElementOrder);
			NewPointerElementFunction(EmptyElement, PointerElement);

			BoolState = PointerSetTest(PointerElement, PointerSet) 
						&& OrderedPairTest(ParameterPair1, OrderedPairSet)
						&& OrderedPairTest(ParameterPair2, OrderedPairSet)
						&& UIntSetTest(UIntElement, UIntSet)
						&& UIntSetTest(midUIntElement, UIntSet)
						&& ActiveMapSetTest(ActiveMapParameter, ActiveMapSet)
						&& ElementOrderIndexPairSetTest(UIntElementOrder, ElementOrderIndexPairSet);;

			Element Parameter;
			GetUIntElement(UIntElement) = 1;
			GetEleOrder(ParameterPair1, 0) |= UIntElement;
			GetEleOrder(ParameterPair1, 1) |= NameTemplate;

			CopyOrderedPairFunction(ParameterPair1, ParameterPair2);
			if (ParameterPair1.Size == ParameterPair2 .Size)
			{
				BoolState = false;
			}

			NewOrderedPairFunction(EmptyElement, ParameterPair2);
			PutPairFirstElementFunction(GetEleOrder(ParameterPair1 ,0), ParameterPair2);
			PutPairSecoundElementFunction(GetEleOrder(ParameterPair1 , 1), ParameterPair2);

			if (GetUIntElement(GetEleOrder(ParameterPair1, 0)) != GetUIntElement(GetEleOrder(ParameterPair2, 0)) 
				&& GetUIntElement(GetEleOrder(ParameterPair1, 1)) != GetUIntElement(GetEleOrder(ParameterPair2,1))) {
				BoolState = false;
			}

			NewOrderedPairFunction(EmptyElement, ParameterPair2);
			GetPairFirstElementFunction(ParameterPair1, GetEleOrder(ParameterPair2, 0));
			GetPairSecoundElementFunction(ParameterPair1, GetEleOrder(ParameterPair2, 1));

			if (GetUIntElement(GetEleOrder(ParameterPair1, 0)) != GetUIntElement(GetEleOrder(ParameterPair2 ,0))&& GetUIntElement(GetEleOrder(ParameterPair1, 0)) != GetUIntElement(GetEleOrder(ParameterPair2, 1))) {
				BoolState = false;
			}

			UIntSuccessorFunction(UIntElement, midUIntElement);
			if (GetUIntElement(midUIntElement) != 2) {
				BoolState = false;
			}
			ReleaseElementFunction(EmptyElement, midUIntElement);

			ResizeElementFunction(UIntElement, midUIntElement);
			if (midUIntElement.Size != GetUIntElement(UIntElement)) {
				BoolState = false;
			}
			ReleaseElementFunction(EmptyElement, midUIntElement);

			CopyElementFunction(UIntElement, midUIntElement);
			if (GetUIntElement(midUIntElement) != GetUIntElement(UIntElement)) {
				BoolState = false;
			}

			GetUIntElement(UIntElement) = 2;
			SwapElementFunction(UIntElement, midUIntElement);
			if (GetUIntElement(midUIntElement) != 2) {
				BoolState = false;
			}

			CareElementFunction(UIntElement, midUIntElement);
			if (GetUIntElement(midUIntElement) != 1) {
				BoolState = false;
			}
			ZeroElementFunction(EmptyElement, midUIntElement);

			if (GetMapElement(GetEleOrder(ActiveMapParameter, 2)).MapActive(GetEleOrder(ActiveMapParameter, 0), GetEleOrder(ActiveMapParameter, 1)) != ActiveMapExecuteFunction(EmptyElement, ActiveMapParameter)) {
				BoolState = false;
			}

			Element charpar;
			CharZeroFunction(EmptyElement, charpar);
			if (GetMapElement(GetEleOrder(ActiveMapParameter, 2)).MapActive(GetEleOrder(ActiveMapParameter, 0), GetEleOrder(ActiveMapParameter, 1)) != ActiveMapExecuteFunction(EmptyElement, ActiveMapParameter)) {
				BoolState = false;
			}

			GetCharElement(Range) = 1;
			CharNextFunction(EmptyElement, charpar);
			if (GetCharElement(charpar) != 2) {
				BoolState = false;
			}
			ReleaseElementFunction(EmptyElement, charpar);

			ElementOrderationFunction(EmptyElement, ParameterPair2);
			if (GetUIntElement(ParameterPair2) != GetUIntElement(GetEleOrder(ParameterPair1, 0))){
				BoolState = false;
			}

			Element ElementOrder;
			unsigned int OrderSize;
			ElementOrderMergeFunction(ParameterPair1, ElementOrder);
			unsigned int midI, Index;

			OrderSize = GetEleOrder(ParameterPair1, 0).Size / sizeof(Element);
			for (midI = 0, Index = 0; midI < OrderSize; midI++, Index++) {
				if (GetUIntElement(ElementOrder, Index) != GetUIntElement(GetEleOrder(ParameterPair1, 0), midI))
					return false;
			}

			OrderSize = GetEleOrder(ParameterPair1, 1).Size / sizeof(Element);
			for (midI = 0, Index; midI < OrderSize; midI++, Index++) {
				if (GetUIntElement(ElementOrder, Index) != GetUIntElement(GetEleOrder(ParameterPair1, 1), midI))
					return false;
			}
			ReleaseElementFunction(EmptyElement, ElementOrder);

			UIntGetElementOrderFunction(ParameterPair1, UIntElementOrder);
			if (GetUIntElement(UIntElementOrder) != GetUIntElement(GetEleOrder(ParameterPair1, 0), GetUIntElement(GetEleOrder(ParameterPair1, 1)))) {
				BoolState = false;
			}

			UIntGetQuoteElementOrderFunction(ParameterPair1, UIntElementOrder);
			if (GetUIntElement(GetEleOrder(UIntElementOrder,1)) != GetUIntElement(GetEleOrder(ParameterPair1, 1))
				&& GetUIntElement(GetEleOrder(UIntElementOrder, 0)) != GetUIntElement(GetEleOrder(ParameterPair1, 0))) {
				BoolState = false;
			}

			NewOrderedPairFunction(EmptyElement, ParameterPair2);
			UIntPutElementOrderFunction(UIntElementOrder, ParameterPair2);
			if (GetUIntElement(GetEleOrder(ParameterPair2, 1)) != GetUIntElement(GetEleOrder(UIntElementOrder, 1))
				&& GetUIntElement(GetEleOrder(UIntElementOrder, 0)) != GetUIntElement(GetEleOrder(ParameterPair2, 0))) {
				BoolState = false;
			}

			unsigned int Number = ParameterPair2.Size / sizeof(Element);
			PushElementOrderFunction(UIntElement, ParameterPair2);
			if (GetUIntElement(GetEleOrder(ParameterPair2, Number)) != GetUIntElement(UIntElement)) {
				BoolState = false;
			}

			NewOrderedPairFunction(EmptyElement, ParameterPair2);
			HeadPopElementOrderFunction(ParameterPair2, UIntElement);
			if (GetUIntElement(GetEleOrder(ParameterPair2, 0)) != GetUIntElement(UIntElement)) {
				BoolState = false;
			}

			Number = ParameterPair2.Size / sizeof(Element);
			TailPopElementOrderFunction(ParameterPair2, UIntElement);
			if (GetUIntElement(GetEleOrder(ParameterPair2, Number)) != GetUIntElement(UIntElement)) {
				BoolState = false;
			}

			GetUIntElement(GetEleOrder(ParameterPair2, 1))= 0;
			GetUIntElement(GetEleOrder(ParameterPair2, 0)) =1;
			RandomPopElementOrderFunction(ParameterPair1, UIntElement);
			if (GetUIntElement(GetEleOrder(ParameterPair2, 0)) != GetUIntElement(UIntElement)) {
				BoolState = false;
			}

			ReleaseElementFunction(EmptyElement, UIntElement);

			Element PointerSUIntPair;
			GetEleOrder(PointerSUIntPair, 0) |= GetEleOrder(ParameterPair2, 1);
			GetEleOrder(PointerSUIntPair, 1) |= UIntElement;
			GetPointerSFunction(PointerSUIntPair, PointerElement);
			if (GetPointerElement(PointerElement) != GetPointerSElement(GetEleOrder(Domain, 0), GetUIntElement(GetEleOrder(Domain, 1)))) {
				BoolState = false;
			}

			ReleaseElementFunction(EmptyElement, PointerSUIntPair);
			PutPointerSFunction(PointerElement, PointerSUIntPair);
			if (GetPointerElement(PointerElement) != GetPointerSElement(GetEleOrder(Domain, 0), GetUIntElement(GetEleOrder(Domain, 1)))) {
				BoolState = false;
			}

			Element BoolTest;
			TwoCharEqualFunction(ParameterPair1, BoolTest);
			if (GetBoolElement(BoolTest) != GetCharElement(GetEleOrder(ParameterPair1, 0)) == GetCharElement(GetEleOrder(ParameterPair1, 1))) {
				BoolState = false;
			}

			ReleaseElementFunction(EmptyElement, BoolTest);

			GetUIntElement(GetEleOrder(ParameterPair2, 0)) = 0;
			ElementEqualFunction(ParameterPair2, BoolTest);
			if (GetBoolElement(BoolTest) != GetCharElement(GetEleOrder(ParameterPair1, 0)) == GetCharElement(GetEleOrder(ParameterPair1, 1))) {
				BoolState = false;
			}

			ReleaseElementFunction(EmptyElement, BoolTest);
				
			NewOrderedPairFunction(EmptyElement, ParameterPair2);
			if (PutArraySectionFunction(UIntElement, ParameterPair2) != false) {
				BoolState = false;
			}
			GetArraySectionFunction(ParameterPair1, UIntElement);
			if (UIntElement.Size != GetUIntElement(GetEleOrder(ParameterPair1, 0))
				&& UIntElement.KeySpace != GetEleOrder(ParameterPair1, 0).KeySpace + (unsigned long long)sizeof(unsigned int) + (unsigned long long)UIntElement.Size * GetUIntElement(GetEleOrder(ParameterPair1, 1))) {
				BoolState = false;
			}

			ReleaseElementFunction(EmptyElement, Parameter);

			CarePointerFunction(UIntElement, PointerElement);
			if (GetUIntElement(PointerElement) != GetUIntElement(UIntElement)) {
				BoolState = false;
			}

			NewPointerElementFunction(EmptyElement, PointerElement);
			GetElementPointerFunction(PointerElement, Parameter);
			if (GetUIntElement(PointerElement) != GetUIntElement(UIntElement)) {
				BoolState = false;
			}

			EmptyMapFunction(EmptyElement, EmptyElement);

			ReleaseElementFunction(EmptyElement, UIntElement);
			ReleaseElementFunction(EmptyElement, ActiveMapParameter);
			ReleaseElementFunction(EmptyElement, UIntElementOrder);
			ReleaseElementFunction(EmptyElement, PointerElement);
			ReleaseElementFunction(EmptyElement, NameTemplate);
		
			return BoolState;
		}

		Map ESMbaseTotalTest(&NullElementSet, &NullElementSet, ESMbaseTotalTestFunction);
	}
}