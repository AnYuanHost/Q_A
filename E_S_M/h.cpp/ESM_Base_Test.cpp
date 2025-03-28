#include"ESM_Base_Test.h"
#include <Math/h.cpp/Math_Base.h>

namespace Q_A {
	namespace Code_Test {
		bool NewOrderedPairTestFunction(Element& Domain, Element& Range)
		{
			bool BoolState;

			bool MapState;
			bool TestState;

			Element ExceptionPair;

			Element ParameterPair;
			
			Element  BoolElement;

			try {
				NewOrderedPairFunction(EmptyElement, Range);
			}
			catch (Element& MapException) {
				try {
					ExceptionSuccessTestFunction(MapException, BoolElement);
					MapState = GetBoolElement(BoolElement);
					if (!MapState) {
						if (Range.Size == sizeof(Element) * 2) {
							BoolState = OrderedPairTest(Range, OrderedPairSet);
						}
						else {
							BoolState = false;
						}
						GetBoolElement(BoolElement) = true;
					}
					else {
						GetBoolElement(BoolElement) = false;
					}

					BoolAddTestScorePairFunction(BoolElement, GetEleOrder(Range, 1));

					ThrowSuccessFunction(EmptyElement, EmptyElement);
					}
					catch (Element& TestException) {
						ExceptionSuccessTestFunction(TestException, BoolElement);
						TestState = GetBoolElement(BoolElement);

						if (!MapState && TestState) {
							GetEleOrder(ExceptionPair, 0) |= Element(ExceptionCode::Success, nullptr);
						}
						else {
							GetEleOrder(ExceptionPair, 0) &= MapException;
							GetEleOrder(ExceptionPair, 1) &= TestException;
						}
					}
				}
			throw ExceptionPair;
			return true;
		}
		Map NewOrderedPairTest(&NullElementSet, &NullElementSet, NewOrderedPairTestFunction);

		bool ESMbaseNew1TestFunction(Element& Domain, Element& Range)
		{
			bool BoolState;

			bool MapState;
			bool TestState;

			Element UIntElement;

			Element BoolElement;

			Element ExceptionPair;

			try {
				NewBoolElementFunction(EmptyElement, BoolElement);

				NewOrderedPairFunction(EmptyElement, GetEleOrder(Range, 1));
				NewTestScorePairFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 1), 0));
				NewTestScorePairFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 1), 1));

				NewOrderedPairFunction(EmptyElement, ExceptionPair);

			}
			catch (Element& InitException) {
				try {
					BoolState = false;
					Element InitPair;
					NewOrderedPairFunction(EmptyElement, InitPair);
					GetEleOrder(InitPair, 0) |= Element(ExceptionCode::InitException, nullptr);
					GetEleOrder(InitPair, 1) &= InitException;
					BoolState = true;
					throw InitException;
				}
				catch (Element& ExcProException) {
					if (BoolState) {
						throw ExcProException;
					}
					else {
						try {
							BoolState = false;
							Element ExcProPair;
							NewOrderedPairFunction(EmptyElement, ExcProPair);
							GetEleOrder(ExcProPair, 0) |= Element(ExceptionCode::ExcProException, nullptr);
							GetEleOrder(ExcProPair, 1) &= ExcProException;
							BoolState = true;
							throw ExcProException;
						}
						catch (Element& ExcException) {
							if (BoolState) {
								throw ExcException;
							}
							else {
								throw Element(ExceptionCode::ExceptionException, nullptr);
							}
						}

					}
				}
			}

			try {
				NewUIntElementFunction(EmptyElement, UIntElement);
			}
			catch (Element& MapException) {
				try {
					ExceptionSuccessTestFunction(MapException, BoolElement);
					MapState = GetBoolElement(BoolElement);

					if (!MapState) {
						if (BoolElement.Size = sizeof(Element)) {
							BoolState = UIntSetTest(UIntElement, UIntSet);
						}
						else {
							BoolState = false;
						}
						GetBoolElement(BoolElement) = true;
					}
					else {
						GetBoolElement(BoolElement) = false;
					}

					BoolAddTestScorePairFunction(BoolElement, GetEleOrder(GetEleOrder(Range, 1), 1));

					ThrowSuccessFunction(EmptyElement, EmptyElement);
				}
				catch (Element& TestException) {
					try {
						ExceptionSuccessTestFunction(TestException, BoolElement);
						TestState = GetBoolElement(BoolElement);

						if (!MapState && TestState) {
							GetEleOrder(ExceptionPair, 0) |= Element(ExceptionCode::Success, nullptr);
						}
						else {
							NewOrderedPairFunction(EmptyElement, GetEleOrder(ExceptionPair, 0));
							GetEleOrder(GetEleOrder(ExceptionPair, 0), 0) &= MapException;
							GetEleOrder(GetEleOrder(ExceptionPair, 0), 1) &= TestException;
						}
					}
					catch (Element& ExcProException) {
						try {
							NewOrderedPairFunction(EmptyElement, GetEleOrder(ExceptionPair, 0));
							GetEleOrder(GetEleOrder(ExceptionPair, 0), 0) |= Element(ExceptionCode::ExcProException, nullptr);
							GetEleOrder(GetEleOrder(ExceptionPair, 0), 1) &= ExcProException;
						}
						catch (...) {
							GetEleOrder(ExceptionPair, 0) |= Element(ExceptionCode::ExceptionException, nullptr);
						}
					}
				}
			}

			Element ActiveMapParameter;

			try {
				NewActiveMapFunction(EmptyElement, ActiveMapParameter);
			}
			catch (Element& MapException) {
				try {
					ExceptionSuccessTestFunction(MapException, BoolElement);
					MapState = GetBoolElement(BoolElement);

					if (!MapState) {
						GetBoolElement(BoolElement) = ActiveMapSetTest(ActiveMapParameter, ActiveMapSet);
					}
					else {
						GetBoolElement(BoolElement) = false;
					}

					BoolAddTestScorePairFunction(BoolElement, GetEleOrder(GetEleOrder(Range, 1), 1));

					ThrowSuccessFunction(EmptyElement, EmptyElement);
				}
				catch (Element& TestException) {
					try {
						ExceptionSuccessTestFunction(TestException, BoolElement);
						TestState = GetBoolElement(BoolElement);

						if (!MapState && TestState) {
							GetEleOrder(ExceptionPair, 1) |= Element(ExceptionCode::Success, nullptr);
						}
						else {
							NewOrderedPairFunction(EmptyElement, GetEleOrder(ExceptionPair, 1));
							GetEleOrder(GetEleOrder(ExceptionPair, 1), 0) &= MapException;
							GetEleOrder(GetEleOrder(ExceptionPair, 1), 1) &= TestException;
						}
					}
					catch (Element& ExcProElement) {
						try {
							NewOrderedPairFunction(EmptyElement, GetEleOrder(ExceptionPair, 1));
							GetEleOrder(GetEleOrder(ExceptionPair, 1), 0) |= Element(ExceptionCode::ExcProException, nullptr);
							GetEleOrder(GetEleOrder(ExceptionPair, 1), 1) &= ExcProElement;
						}
						catch (...) {
							GetEleOrder(ExceptionPair, 1) |= Element(ExceptionCode::ExceptionException, nullptr);
						}
					}
				}
			}

			throw ExceptionPair;

			return true;
		}
		Map ESMbaseNew1Test(&NullElementSet, &OrderedPairSet, ESMbaseNew1TestFunction);

		bool ESMbaseNew2TestFunction(Element& Domain, Element& Range)
		{
			bool BoolState;

			bool MapState;
			bool TestState;

			Element UIntElement;

			Element BoolElement;

			Element ExceptionPair;

			try {
				NewBoolElementFunction(EmptyElement, BoolElement);
				NewUIntElementFunction(EmptyElement, UIntElement);

				NewOrderedPairFunction(EmptyElement, GetEleOrder(Range, 1));
				NewTestScorePairFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 1), 0));
				NewTestScorePairFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 1), 1));

				NewOrderedPairFunction(EmptyElement, ExceptionPair);

			}
			catch (Element& InitException) {
				try {
					BoolState = false;
					Element InitPair;
					NewOrderedPairFunction(EmptyElement, InitPair);
					GetEleOrder(InitPair, 0) |= Element(ExceptionCode::InitException, nullptr);
					GetEleOrder(InitPair, 1) &= InitException;
					BoolState = true;
					throw InitException;
				}
				catch (Element& ExcProException) {
					if (BoolState) {
						throw ExcProException;
					}
					else {
						try {
							BoolState = false;
							Element ExcProPair;
							NewOrderedPairFunction(EmptyElement, ExcProPair);
							GetEleOrder(ExcProPair, 0) |= Element(ExceptionCode::ExcProException, nullptr);
							GetEleOrder(ExcProPair, 1) &= ExcProException;
							BoolState = true;
							throw ExcProException;
						}
						catch (Element& ExcException) {
							if (BoolState) {
								throw ExcException;
							}
							else {
								throw Element(ExceptionCode::ExceptionException, nullptr);
							}
						}

					}
				}
			}

			Element UIntNewElementOrder;

			try {
				UIntNewElementOrderFunction(UIntElement, UIntNewElementOrder);
			}
			catch (Element& MapException) {
				try {
					ExceptionSuccessTestFunction(MapException, BoolElement);
					MapState = GetBoolElement(BoolElement);

					if (!MapState) {
						if (UIntNewElementOrder.Size = sizeof(Element) * GetUIntElement(Domain)) {
							BoolState = ElementOrderIndexPairSetTest(UIntNewElementOrder, ElementOrderIndexPairSet);
						}
						else {
							BoolState = false;
						}
						GetBoolElement(BoolElement) = true;
					}
					else {
						GetBoolElement(BoolElement) = false;
					}

					BoolAddTestScorePairFunction(BoolElement, GetEleOrder(GetEleOrder(Range, 1), 1));

					ThrowSuccessFunction(EmptyElement, EmptyElement);
				}
				catch (Element& TestException) {
					try {
						ExceptionSuccessTestFunction(TestException, BoolElement);
						TestState = GetBoolElement(BoolElement);

						if (!MapState && TestState) {
							GetEleOrder(ExceptionPair, 0) |= Element(ExceptionCode::Success, nullptr);
						}
						else {
							NewOrderedPairFunction(EmptyElement, GetEleOrder(ExceptionPair, 0));
							GetEleOrder(GetEleOrder(ExceptionPair, 0), 0) &= MapException;
							GetEleOrder(GetEleOrder(ExceptionPair, 0), 1) &= TestException;
						}
					}
					catch (Element& ExcProException) {
						try {
							NewOrderedPairFunction(EmptyElement, GetEleOrder(ExceptionPair, 0));
							GetEleOrder(GetEleOrder(ExceptionPair, 0), 0) |= Element(ExceptionCode::ExcProException, nullptr);
							GetEleOrder(GetEleOrder(ExceptionPair, 0), 1) &= ExcProException;
						}
						catch (...) {
							GetEleOrder(ExceptionPair, 0) |= Element(ExceptionCode::ExceptionException, nullptr);
						}
					}
				}
			}

			Element PointerElement;

			try {
				NewPointerElementFunction(EmptyElement, PointerElement);
			}
			catch (Element& MapException) {
				try {
					ExceptionSuccessTestFunction(MapException, BoolElement);
					MapState = GetBoolElement(BoolElement);

					if (!MapState) {
						GetBoolElement(BoolElement) = PointerSetTest(PointerElement, PointerSet);
					}
					else {
						GetBoolElement(BoolElement) = false;
					}

					BoolAddTestScorePairFunction(BoolElement, GetEleOrder(GetEleOrder(Range, 1), 1));

					ThrowSuccessFunction(EmptyElement, EmptyElement);
				}
				catch (Element& TestException) {
					try {
						ExceptionSuccessTestFunction(TestException, BoolElement);
						TestState = GetBoolElement(BoolElement);

						if (!MapState && TestState) {
							GetEleOrder(ExceptionPair, 1) |= Element(ExceptionCode::Success, nullptr);
						}
						else {
							NewOrderedPairFunction(EmptyElement, GetEleOrder(ExceptionPair, 1));
							GetEleOrder(GetEleOrder(ExceptionPair, 1), 0) &= MapException;
							GetEleOrder(GetEleOrder(ExceptionPair, 1), 1) &= TestException;
						}
					}
					catch (Element& ExcProElement) {
						try {
							NewOrderedPairFunction(EmptyElement, GetEleOrder(ExceptionPair, 1));
							GetEleOrder(GetEleOrder(ExceptionPair, 1), 0) |= Element(ExceptionCode::ExcProException, nullptr);
							GetEleOrder(GetEleOrder(ExceptionPair, 1), 1) &= ExcProElement;
						}
						catch (...) {
							GetEleOrder(ExceptionPair, 1) |= Element(ExceptionCode::ExceptionException, nullptr);
						}
					}
				}
			}

			throw ExceptionPair;

			return true;
		}
		Map ESMbaseNewTest(&NullElementSet, &OrderedPairSet, ESMbaseNew2TestFunction);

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