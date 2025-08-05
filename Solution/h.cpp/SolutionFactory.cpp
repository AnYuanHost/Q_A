#include"SolutionFactory.h"

namespace Q_A {

	using namespace SolutionFactory_Struct;

	bool SolutionFactoryTest(Element& Ele, Set& S)
	{
		return true;
	}

	Set SolutionFactory(EmptyElement, SolutionFactoryTest);

	bool NewSolutionFactoryFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 4;
		UIntNewElementOrderFunction(UIntElement, Range);

		return true;
	}

	Map NewSolutionFactory(&NullElementSet, &NullElementSet, NewSolutionFactoryFunction);

	bool SetSolutionFactorySolutionMatchFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, SF_SolutionMatch), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, SF_SolutionMatch) |= Domain;

		return true;
	}

	Map SetSolutionFactorySolutionMatch(&SolutionMatch, &SolutionFactory, SetSolutionFactorySolutionMatchFunction);

	bool SetSolutionFactoryAddressCreaterFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, SF_AddressCreater), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, SF_AddressCreater) |= Domain;

		return true;
	}

	Map SetSolutionFactoryAddressCreater(&ElementOrderSet, &SolutionFactory, SetSolutionFactoryAddressCreaterFunction);

	bool SetSolutionFactoryQuestionFlowMapFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, SF_QuestionFlowMap), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, SF_QuestionFlowMap) |= Domain;

		return true;
	}

	Map SetSolutionFactoryQuestionFlowMap(&QuestionFlowMap, &SolutionFactory, SetSolutionFactoryQuestionFlowMapFunction);

	bool GetSolutionFactorySolutionFunction(Element& Domain, Element& Range)
	{
		Range &= GetEleOrder(Domain, SF_Solution);

		return true;
	}

	Map GetSolutionFactorySolution(&SolutionFactory, &NullElementSet, GetSolutionFactorySolutionFunction);

	bool PutSolutionFactorySolutionFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, SF_Solution), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, SF_Solution) &= Domain;

		return true;
	}

	Map PutSolutionFactorySolution(&SolutionSet, &SolutionFactory, PutSolutionFactorySolutionFunction);

	bool NewSolutionFactorySolutionFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, SF_Solution), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		NewSolutionFunction(EmptyElement, GetEleOrder(Range, SF_Solution));

		return true;
	}

	Map NewSolutionFactorySolution(&NullElementSet, &SolutionFactory, NewSolutionFactorySolutionFunction);

	bool ConstructRemoveSolutionFunction(Element& Domain, Element& Range)
	{
		using namespace Solution_Struct;
		using namespace SolutionMatch_Struct;

		unsigned int midI;

		UIntNewElementOrderFunction(GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_SolutionMatch), SM_Parameter), SM_ExistNumber),
			GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_RemoveNode));

		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_SolutionMatch), SM_Parameter), SM_ExistNumber)); midI++) {
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_RemoveNode), midI));
			GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_RemoveNode), midI))
				= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SF_SolutionMatch), SM_Order), midI), SM_Information));
		}

		return true;
	}

	Map ConstructRemoveSolution(&NullElementSet, &SolutionFactory, ConstructRemoveSolutionFunction);

	bool ConstructSolutionFactoryMapInformationFunction(Element& Domain, Element& Range)
	{
		using namespace Solution_Struct;
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = GetEleOrderSize(Domain);

		UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_AddNode));

		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(UIntElement); midI++) {
			NewQuestionNodeFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_AddNode), midI));
			CopyElementFunction(GetEleOrder(Domain, midI), GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SF_Solution), Solution_AddNode), midI), MapInformation));
		}

		return true;
	}

	Map ConstructSolutionFactoryMapInformation(&ElementOrderSet, &SolutionFactory, ConstructSolutionFactoryMapInformationFunction);

	bool ExportSolutionFactoryMapInformationFunction(Element& Domain, Element& Range)
	{
		using namespace Solution_Struct;
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);   

		unsigned int InformationLength;
		unsigned int midI;
		unsigned int OrderLength = GetEleOrderSize(GetEleOrder(Domain, Solution_AddNode));

		InformationLength = sizeof(unsigned int);
		for (midI = 0; midI < OrderLength; midI++) {
			InformationLength += sizeof(unsigned int) + GetEleOrder(GetEleOrder(GetEleOrder(Domain, Solution_AddNode), midI), MapInformation).Size;
		}

		GetUIntElement(UIntElement) = InformationLength;
		ResizeElementFunction(UIntElement, Range);

		*(unsigned int*)Range.KeySpace = OrderLength;

		GetUIntElement(UIntElement) = sizeof(unsigned int);
		for (midI = 0; midI < OrderLength; midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, Solution_AddNode), midI), MapInformation);
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamPutElementFunction(ParaPair, Range);

			GetUIntElement(UIntElement) += sizeof(unsigned int) + GetEleOrder(GetEleOrder(GetEleOrder(Domain, Solution_AddNode), midI), MapInformation).Size;
		}

		return true;
	}

	Map ExportSolutionFactoryMapInformation(&SolutionSet, &NullElementSet, ExportSolutionFactoryMapInformationFunction);

	bool ConstructSolutionFactoryNodeStateFunction(Element& Domain, Element& Range)
	{
		using namespace Solution_Struct;
		using namespace QuestionNode_Struct;

		unsigned int* UIntStream = (unsigned int*)Domain.KeySpace;
		unsigned int UIntIndex = 0;

		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_AddNode)); midI++) {
			GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_AddNode), midI), MapActiveState))
				= UIntStream[UIntIndex++];
		}

		return true;
	}

	Map ConstructSolutionFactoryNodeState(&StreamSet, &SolutionFactory, ConstructSolutionFactoryNodeStateFunction);

	bool ExportSolutionFactoryNodeStateFunction(Element& Domain, Element& Range)
	{
		using namespace Solution_Struct;
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		
		unsigned int* UIntStream;
		unsigned int UIntIndex;
		unsigned int Length = GetEleOrderSize(GetEleOrder(Domain, Solution_AddNode));

		GetUIntElement(UIntElement) = Length * sizeof(unsigned int);
		ResizeElementFunction(UIntElement, Range);

		UIntStream = (unsigned int*)Range.KeySpace;

		unsigned int midI;
		for (midI = 0; midI < Length; midI++) {
			UIntStream[midI] = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, Solution_AddNode), midI), MapActiveState));
		}

		return true;
	}

	Map ExportSolutionFactoryNodeState(&SolutionSet, &NullElementSet, ExportSolutionFactoryNodeStateFunction);

	bool ConstructSolutionFactoryInsideLinkFunction(Element& Domain, Element& Range)
	{
		using namespace Solution_Struct;
		using namespace QuestionNode_Struct;

		unsigned int* UIntPointer = (unsigned int *)Domain.KeySpace;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element* NodeOrder = &GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_AddNode);

		unsigned int NodeOrderSize = UIntPointer[0];
		unsigned int PointerOffset = 1;

		unsigned int QuestionOrderSize;

		unsigned int midI, midJ;
		for (midI = 0; midI < NodeOrderSize; midI++) {
			QuestionOrderSize = UIntPointer[PointerOffset++];

			GetUIntElement(UIntElement) = QuestionOrderSize << 1;
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(*NodeOrder, midI), AntecedentQuestionOrder));

			for (midJ = 0; midJ < QuestionOrderSize; midJ++) {
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(*NodeOrder, midI), AntecedentQuestionOrder), midJ << 1));
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(*NodeOrder, midI), AntecedentQuestionOrder), (midJ << 1) | 0x1));
				
				GetUIntElement(UIntElement) = UIntPointer[PointerOffset++];
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SF_AddressCreater);
				AddressCreaterTransformFunction(ParaPair, GetEleOrder(GetEleOrder(GetEleOrder(
					*NodeOrder, midI), AntecedentQuestionOrder), midJ << 1));

				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(*NodeOrder, midI), AntecedentQuestionOrder), (midJ << 1) | 0x1))
					= UIntPointer[PointerOffset++];
			}

			QuestionOrderSize = UIntPointer[PointerOffset++];

			GetUIntElement(UIntElement) = QuestionOrderSize << 1;
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(*NodeOrder, midI), PostQuestionOrder));

			for (midJ = 0; midJ < QuestionOrderSize; midJ++) {
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(*NodeOrder, midI), PostQuestionOrder), midJ << 1));
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(*NodeOrder, midI), PostQuestionOrder), (midJ << 1) | 0x1));

				GetUIntElement(UIntElement) = UIntPointer[PointerOffset++];
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SF_AddressCreater);
				AddressCreaterTransformFunction(ParaPair, GetEleOrder(GetEleOrder(GetEleOrder(
					*NodeOrder, midI), PostQuestionOrder), midJ << 1));

				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(*NodeOrder, midI), PostQuestionOrder), (midJ << 1) | 0x1))
					= UIntPointer[PointerOffset++];
			}
		}

		return true;
	}

	Map ConstructSolutionFactoryInsideLink(&StreamSet, &SolutionFactory, ConstructSolutionFactoryInsideLinkFunction);

	bool ExportSolutionFactoryInsideLinkFunction(Element& Domain, Element& Range)
	{
		using namespace Solution_Struct;
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		unsigned int UIntNumber;
		unsigned int UIntOffset;

		UIntNumber = 1;

		unsigned int midI, midJ;
		unsigned int NodeNumber = GetEleOrderSize(GetEleOrder(Domain, Solution_AddNode));

		unsigned int QuestionNodeNumber;

		for (midI = 0; midI < NodeNumber; midI++) {
			UIntNumber += GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(Domain, Solution_AddNode), midI), AntecedentQuestionOrder)) +
				GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(Domain, Solution_AddNode), midI), PostQuestionOrder));
		}

		GetUIntElement(UIntElement) = UIntNumber * sizeof(unsigned int);
		ResizeElementFunction(UIntElement, Range);

		unsigned int* UIntOrder = (unsigned int*)Range.KeySpace;

		UIntOrder[0] = NodeNumber;
		
		UIntOffset = 1;
		for (midI = 0; midI < NodeNumber; midI++) {
			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(Domain, Solution_AddNode), midI), AntecedentQuestionOrder)); midJ++) {
				UIntOrder[UIntOffset] = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, Solution_AddNode), midI), AntecedentQuestionOrder), midJ));
				UIntOffset++;
			}
			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(GetEleOrder(GetEleOrder(Domain, Solution_AddNode), midI), PostQuestionOrder)); midJ++) {
				UIntOrder[UIntOffset] = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, Solution_AddNode), midI), PostQuestionOrder), midJ));
				UIntOffset++;
			}
		}

		return true;
	}

	Map ExportSolutionFactoryInsideLink(&SolutionSet, &NullElementSet, ExportSolutionFactoryInsideLinkFunction);

	bool ConstructSolutionFactoryUniversalOutsideLinkFunction(Element& Domain, Element& Range)
	{
		using namespace Solution_Struct;
		using namespace SolutionMatch_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		
		Element Node;
		Element ZeroElement;
		Element* NodeOrder;

		unsigned int midI, midJ, midK, midL;
		
		unsigned int* UIntStream = (unsigned int*)GetEleOrder(Domain, 0).KeySpace;
		unsigned int UIntIndex = 0;

		unsigned int InSideNumber = UIntStream[UIntIndex++];
		unsigned int* InSideOrder = new unsigned int [InSideNumber];

		for (midI = 0; midI < InSideNumber; midI++) {
			InSideOrder[midI] = UIntStream[UIntIndex++];
		}

		unsigned int AimInSideNumber = UIntStream[UIntIndex++];
		unsigned int* AimInSideOrder = new unsigned int[AimInSideNumber];

		for (midI = 0; midI < AimInSideNumber; midI++) {
			AimInSideOrder[midI] = UIntStream[UIntIndex++];
		}

		unsigned int PageSize = 16;
		unsigned int AntecedentNumber = 0;
		unsigned int** Antecedent = new unsigned int* [0];

		NodeOrder = &GetEleOrder(GetEleOrder(Range, SF_SolutionMatch), SM_Order);
		for (midI = 0; midI < InSideNumber; midI++) {
			GetUIntElement(UIntElement) = InSideOrder[midI];
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 1);
			ReadQuestionFlowMapFunction(ParaPair, Node);
			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(Node, AntecedentQuestionOrder)); midJ += 2) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(Node, AntecedentQuestionOrder), midJ), NullElementSet)) {
					continue;
				}
				for (midK = 0; midK < AntecedentNumber; midK++) {
					if (GetUIntElement(GetEleOrder(GetEleOrder(Node, AntecedentQuestionOrder), midJ)) == Antecedent[midK / PageSize][midK % PageSize]) {
						break;
					}
				}
				if (midK == AntecedentNumber) {
					if (AntecedentNumber % PageSize == 0) {
						unsigned int** midUIntOrder = new unsigned int* [AntecedentNumber / PageSize + 1];
						for (midL = 0; midL < AntecedentNumber / PageSize; midL++) {
							midUIntOrder[midL] = Antecedent[midL];
						}
						midUIntOrder[midL] = new unsigned int[PageSize];
						delete[] Antecedent;
						Antecedent = midUIntOrder;
					}
					Antecedent[AntecedentNumber / PageSize][AntecedentNumber % PageSize]
						= GetUIntElement(GetEleOrder(GetEleOrder(Node, AntecedentQuestionOrder), midJ));
					AntecedentNumber++;
				}
			}
			ZeroElementFunction(EmptyElement, Node);
		}

		for (midI = 0; midI < AimInSideNumber; midI++) {
			GetUIntElement(UIntElement) = AntecedentNumber << 1;
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SF_Solution), Solution_AddNode), midI), AntecedentQuestionOrder));

			for (midJ = 0; midJ < AntecedentNumber; midJ++) {
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SF_Solution), Solution_AddNode), midI), AntecedentQuestionOrder), midJ << 1));
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SF_Solution), Solution_AddNode), midI), AntecedentQuestionOrder), (midJ << 1) | 0x1));
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SF_Solution), Solution_AddNode), midI), AntecedentQuestionOrder), midJ << 1))
					= Antecedent[midJ / PageSize][midJ % PageSize];
			}
		}

		GetUIntElement(UIntElement) = AntecedentNumber;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_ResetANP));

		unsigned int RemoveNumber;

		for (midI = 0; midI < AntecedentNumber; midI++) {
			GetUIntElement(UIntElement) = Antecedent[midI / PageSize][midI % PageSize];
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 1);
			ReadQuestionFlowMapFunction(ParaPair, Node);

			RemoveNumber = 0;
			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(Node, PostQuestionOrder)); midJ += 2) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(Node, PostQuestionOrder), midJ), NullElementSet)) {
					continue;
				}

				for (midK = 0; midK < InSideNumber; midK++) {
					if (GetUIntElement(GetEleOrder(GetEleOrder(Node, PostQuestionOrder), midJ)) == InSideOrder[midK]) {
						GetUIntElement(GetEleOrder(GetEleOrder(Node, PostQuestionOrder), midJ)) = UINT_MAX;
						RemoveNumber++;
						break;
					}
				}
			}

			Element EleOrder;
			if (AimInSideNumber > RemoveNumber) {
				GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(Node, PostQuestionOrder)) + ((AimInSideNumber - RemoveNumber) << 1);
			}
			else {
				GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(Node, PostQuestionOrder));
			}
			UIntNewElementOrderFunction(UIntElement, EleOrder);

			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(Node, PostQuestionOrder)); midJ++) {
				CopyElementFunction(GetEleOrder(GetEleOrder(Node, PostQuestionOrder), midJ), GetEleOrder(EleOrder, midJ));
			}
			for (midJ; midJ < GetUIntElement(UIntElement); midJ++) {
				NewUIntElementFunction(EmptyElement, GetEleOrder(EleOrder, midJ));
				GetUIntElement(GetEleOrder(EleOrder, midJ)) = UINT_MAX;
			}

			ZeroElementFunction(EmptyElement, Node);

			for (midJ = 0, midK = 0; midJ < GetEleOrderSize(EleOrder) && midK < AimInSideNumber; midJ += 2) {
				if (NullElementSetTest(GetEleOrder(EleOrder, midJ), NullElementSet)) {
					continue;
				}
				if (GetUIntElement(GetEleOrder(EleOrder, midJ)) != UINT_MAX) {
					continue;
				}
				else {
					GetUIntElement(GetEleOrder(EleOrder, midJ)) = AimInSideOrder[midK++];
					GetUIntElement(GetEleOrder(EleOrder, midJ | 0x1)) = midI;
					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, SF_Solution), Solution_AddNode), midI), AntecedentQuestionOrder), (midK << 1) | 0x1)) = midJ >> 1;
				}
			}
			for (midJ; midJ < GetEleOrderSize(EleOrder); midJ += 2) {
				if (NullElementSetTest(GetEleOrder(EleOrder, midJ), NullElementSet)) {
					continue;
				}
				if (GetUIntElement(GetEleOrder(GetEleOrder(Node, PostQuestionOrder), midJ)) == UINT_MAX) {
					ReleaseElementFunction(EmptyElement, GetEleOrder(EleOrder, midJ));
					ReleaseElementFunction(EmptyElement, GetEleOrder(EleOrder, midJ | 0x1));
				}
			}

			NewOrderedPairFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_ResetANP), midI));
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_ResetANP), midI), 0));
			GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_ResetANP), midI), 0)) = Antecedent[midI / PageSize][midI % PageSize];
			GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_ResetANP), midI), 1) &= EleOrder;
		}

		for (midI = 0; midI < AntecedentNumber / PageSize; midI++) {
			delete[] Antecedent[midI];
		}
		delete[] Antecedent;

		delete[] InSideOrder;
		delete[] AimInSideOrder;

		InSideNumber = UIntStream[UIntIndex++];
		InSideOrder = new unsigned int[InSideNumber];

		for (midI = 0; midI < InSideNumber; midI++) {
			InSideOrder[midI] = UIntStream[UIntIndex++];
		}

		AimInSideNumber = UIntStream[UIntIndex++];
		AimInSideOrder = new unsigned int[AimInSideNumber];

		for (midI = 0; midI < AimInSideNumber; midI++) {
			AimInSideOrder[midI] = UIntStream[UIntIndex++];
		}

		NodeOrder = &GetEleOrder(GetEleOrder(Range, SF_SolutionMatch), SM_Order);
		AntecedentNumber = 0;
		Antecedent = new unsigned int* [0];
		for (midI = 0; midI < InSideNumber; midI++) {
			GetUIntElement(UIntElement) = InSideOrder[midI];
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 1);
			ReadQuestionFlowMapFunction(ParaPair, Node);
			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(Node, PostQuestionOrder)); midJ += 2) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(Node, PostQuestionOrder), midJ), NullElementSet)) {
					continue;
				}
				for (midK = 0; midK < AntecedentNumber; midK++) {
					if (GetUIntElement(GetEleOrder(GetEleOrder(Node, PostQuestionOrder), midJ)) == Antecedent[midK / PageSize][midK % PageSize]) {
						break;
					}
				}
				if (midK == AntecedentNumber) {
					if (AntecedentNumber % PageSize == 0) {
						unsigned int** midUIntOrder = new unsigned int* [AntecedentNumber / PageSize + 1];
						for (midL = 0; midL < AntecedentNumber / PageSize; midL++) {
							midUIntOrder[midL] = Antecedent[midL];
						}
						midUIntOrder[midL] = new unsigned int[PageSize];
						delete[] Antecedent;
						Antecedent = midUIntOrder;
					}
					Antecedent[AntecedentNumber / PageSize][AntecedentNumber % PageSize]
						= GetUIntElement(GetEleOrder(GetEleOrder(Node, PostQuestionOrder), midJ));
					AntecedentNumber++;
				}
			}
			ZeroElementFunction(EmptyElement, Node);
		}

		for (midI = 0; midI < AimInSideNumber; midI++) {
			GetUIntElement(UIntElement) = AntecedentNumber << 1;
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Range, SF_Solution), Solution_AddNode), midI), PostQuestionOrder));

			for (midJ = 0; midJ < AntecedentNumber; midJ++) {
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SF_Solution), Solution_AddNode), midI), PostQuestionOrder), midJ << 1));
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SF_Solution), Solution_AddNode), midI), PostQuestionOrder), (midJ << 1) | 0x1));
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Range, SF_Solution), Solution_AddNode), midI), PostQuestionOrder), midJ << 1))
					= Antecedent[midJ / PageSize][midJ % PageSize];
			}
		}

		GetUIntElement(UIntElement) = AntecedentNumber;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_ResetPNA));

		for (midI = 0; midI < AntecedentNumber; midI++) {
			GetUIntElement(UIntElement) = Antecedent[midI / PageSize][midI % PageSize];
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 1);
			ReadQuestionFlowMapFunction(ParaPair, Node);

			RemoveNumber = 0;
			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(Node, AntecedentQuestionOrder)); midJ += 2) {
				if (NullElementSetTest(GetEleOrder(GetEleOrder(Node, AntecedentQuestionOrder), midJ), NullElementSet)) {
					continue;
				}

				for (midK = 0; midK < InSideNumber; midK++) {
					if (GetUIntElement(GetEleOrder(GetEleOrder(Node, AntecedentQuestionOrder), midJ)) == InSideOrder[midK]) {
						GetUIntElement(GetEleOrder(GetEleOrder(Node, AntecedentQuestionOrder), midJ)) = UINT_MAX;
						RemoveNumber++;
						break;
					}
				}
			}

			Element EleOrder;
			if (AimInSideNumber > RemoveNumber) {
				GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(Node, AntecedentQuestionOrder)) + ((AimInSideNumber - RemoveNumber) << 1);
			}
			else {
				GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(Node, AntecedentQuestionOrder));
			}
			UIntNewElementOrderFunction(UIntElement, EleOrder);

			for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(Node, AntecedentQuestionOrder)); midJ++) {
				CopyElementFunction(GetEleOrder(GetEleOrder(Node, AntecedentQuestionOrder), midJ), GetEleOrder(EleOrder, midJ));
			}
			for (midJ; midJ < GetUIntElement(UIntElement); midJ++) {
				NewUIntElementFunction(EmptyElement, GetEleOrder(EleOrder, midJ));
				GetUIntElement(GetEleOrder(EleOrder, midJ)) = UINT_MAX;
			}

			ZeroElementFunction(EmptyElement, Node);

			for (midJ = 0, midK = 0; midJ < GetEleOrderSize(EleOrder) && midK < AimInSideNumber; midJ += 2) {
				if (NullElementSetTest(GetEleOrder(EleOrder, midJ), NullElementSet)) {
					continue;
				}
				if (GetUIntElement(GetEleOrder(EleOrder, midJ)) != UINT_MAX) {
					continue;
				}
				else {
					GetUIntElement(GetEleOrder(EleOrder, midJ)) = AimInSideOrder[midK++];
					GetUIntElement(GetEleOrder(EleOrder, midJ | 0x1)) = midI;
					GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
						Range, SF_Solution), Solution_AddNode), midI), AntecedentQuestionOrder), (midK << 1) | 0x1)) = midJ >> 1;
				}
			}
			for (midJ; midJ < GetEleOrderSize(EleOrder); midJ += 2) {
				if (NullElementSetTest(GetEleOrder(EleOrder, midJ), NullElementSet)) {
					continue;
				}
				if (GetUIntElement(GetEleOrder(GetEleOrder(Node, AntecedentQuestionOrder), midJ)) == UINT_MAX) {
					ReleaseElementFunction(EmptyElement, GetEleOrder(EleOrder, midJ));
					ReleaseElementFunction(EmptyElement, GetEleOrder(EleOrder, midJ | 0x1));
				}
			}

			NewOrderedPairFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_ResetPNA), midI));
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_ResetPNA), midI), 0));
			GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_ResetPNA), midI), 0)) = Antecedent[midI / PageSize][midI % PageSize];
			GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_ResetPNA), midI), 1) &= EleOrder;
		}

		for (midI = 0; midI < AntecedentNumber / PageSize; midI++) {
			delete[] Antecedent[midI];
		}
		delete[] Antecedent;

		delete[] InSideOrder;
		delete[] AimInSideOrder;

		return true;
	}

	Map ConstructSolutionFactoryUniversalOutsideLink(&OrderedPairSet, &SolutionFactory, ConstructSolutionFactoryUniversalOutsideLinkFunction);

	bool ConstructSolutionFactoryDomainInformationFunction(Element& Domain, Element& Range)
	{
		using namespace Solution_Struct;
		using namespace QuestionNode_Struct;

		unsigned int midI, midJ;
		for (midI = 0, midJ = 0; midI < GetEleOrderSize(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_AddNode)); midI++) {
			GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_AddNode), midI), DomainTree)
				&= GetEleOrder(Domain, midJ++);
			GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_AddNode), midI), RangeTree)
				&= GetEleOrder(Domain, midJ++);
		}

		return true;
	}

	Map ConstructSolutionFactoryDomainInformation(&ElementOrderSet, &SolutionFactory, ConstructSolutionFactoryDomainInformationFunction);

	bool ConstructSolutionFactoryLoginInformationFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionFactory_Struct;
		using namespace Solution_Struct;

		if (!NullElementSetTest(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_LoginElement), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_LoginElement) &= Domain; 

		return true;
	}

	Map ConstructSolutionFactoryLoginInformation(&ElementOrderSet, &SolutionFactory, ConstructSolutionFactoryLoginInformationFunction);

	bool ConstructSolutionFactoryLogoutInformationFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionFactory_Struct;
		using namespace Solution_Struct;

		if (!NullElementSetTest(GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_LogoutElement), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(GetEleOrder(Range, SF_Solution), Solution_LogoutElement) &= Domain;

		return true;
	}

	Map ConstructSolutionFactoryLogoutInformation(&ElementOrderSet, &SolutionFactory, ConstructSolutionFactoryLogoutInformationFunction);

	bool ReleaseSolutionFactoryFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionFactory(&NullElementSet, &SolutionFactory, ReleaseSolutionFactoryFunction);

	bool StreamToNodeMapInformationFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element EleOrder;

		Element StreamPointer;

		unsigned int Offset = 0;
		unsigned int AimStreamSize = 0;
		unsigned int midI;

		GetUIntElement(UIntElement) = *(unsigned int*)(Domain.KeySpace + Offset);
		Offset += sizeof(unsigned int);
		AimStreamSize += sizeof(unsigned int);
		UIntNewElementOrderFunction(UIntElement, EleOrder);

		for (midI = 0; midI < GetEleOrderSize(EleOrder); midI++) {
			GetUIntElement(UIntElement) = *(unsigned int*)(Domain.KeySpace + Offset);
			Offset += sizeof(unsigned int);
			ResizeElementFunction(UIntElement, StreamPointer);
			StreamPointer.KeySpace = Domain.KeySpace + Offset;
			Offset += GetUIntElement(UIntElement);

			ElementNameToSuperIndexRQFunction(StreamPointer, GetEleOrder(EleOrder, midI));

			AimStreamSize += GetEleOrder(EleOrder, midI).Size;

			ZeroElementFunction(EmptyElement, StreamPointer);
		}

		GetUIntElement(UIntElement) = AimStreamSize;
		ResizeElementFunction(UIntElement, Range);

		Offset = 0;
		*(unsigned int*)(Range.KeySpace + Offset) = GetEleOrderSize(EleOrder);
		Offset += sizeof(unsigned int);

		for (midI = 0; midI < GetEleOrderSize(EleOrder); midI++) {
			GetUIntElement(UIntElement) = Offset;
			GetEleOrder(ParaPair, 0) |= GetEleOrder(EleOrder, midI);
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamPutElementFunction(ParaPair, Range);

			Offset += sizeof(unsigned int) + GetEleOrder(EleOrder, midI).Size;

			ReleaseElementFunction(EmptyElement, GetEleOrder(EleOrder, midI));
		}

		ReleaseElementFunction(EmptyElement, EleOrder);

		return true;
	}

	Map StreamToNodeMapInformation(&StreamSet, &NullElementSet, StreamToNodeMapInformationFunction);

	bool StreamToSubEESSuperIndexByDictionariesFunction(Element& Domain, Element& Range)
	{
		unsigned int Offset = 1;
		unsigned int OrderSize = *(unsigned int*)(GetEleOrder(Domain, 0).KeySpace);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		GetUIntElement(UIntElement) = OrderSize;
		UIntNewElementOrderFunction(UIntElement, Range);

		unsigned int midI;
		for (midI = 0; midI < OrderSize; midI++) {
			GetUIntElement(UIntElement) = *((unsigned int*)GetEleOrder(Domain, 0).KeySpace + Offset);
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 1);
			GetSuperIndexDictionariesFunction(ParaPair, GetEleOrder(Range, midI));
			Offset++;
		}

		return true;
	}

	Map StreamToSubEESSuperIndexByDictionaries(&OrderedPairSet, &NullElementSet, StreamToSubEESSuperIndexByDictionariesFunction);

	bool StreamToInformationOrderFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		GetUIntElement(UIntElement) = *(unsigned int*)(Domain.KeySpace);
		UIntNewElementOrderFunction(UIntElement, Range);
		
		unsigned int OrderSize = GetUIntElement(UIntElement);
		unsigned int Offset = sizeof(unsigned int);

		unsigned int midI;
		for (midI = 0; midI < OrderSize; midI++) {
			GetUIntElement(UIntElement) = Offset;
			GetEleOrder(ParaPair, 0) |= Domain;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamGetElementFunction(ParaPair, GetEleOrder(Range, midI));
			Offset += GetEleOrder(Range, midI).Size + sizeof(unsigned int);
		}

		return true;
	}

	Map StreamToInformationOrder(&StreamSet, &NullElementSet, StreamToInformationOrderFunction);

	bool StreamToElementOrderFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element ZeroElement;

		unsigned int OrderSize = *(unsigned int*)Domain.KeySpace;

		GetUIntElement(UIntElement) = OrderSize;
		UIntNewElementOrderFunction(UIntElement, Range);

		unsigned int midI;
		GetUIntElement(UIntElement) = sizeof(unsigned int);
		for (midI = 0; midI < OrderSize; midI++) {
			GetEleOrder(ParaPair, 0) |= Domain;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamReadElementFunction(ParaPair, ZeroElement);

			CopyElementFunction(ZeroElement, GetEleOrder(Range, midI));

			GetUIntElement(UIntElement) += GetEleOrder(Range, midI).Size + sizeof(unsigned int);
		}

		return true;
	}

	Map StreamToElementOrder(&StreamSet, &NullElementSet, StreamToElementOrderFunction);

	bool ConstructSolutionFactoryLoginSolutionFunction(Element& Domain, Element& Range)
	{
		return false;
	}

	Map ConstructSolutionFactoryLoginSolution(&SolutionFactory, &BoolSet, ConstructSolutionFactoryLoginSolutionFunction);

	bool GetSolutionFactoryLoginSolutionFunction(Element& Domain, Element& Range)
	{
		return false;
	}

	Map GetSolutionFactoryLoginSolution(&SolutionFactory, &BoolSet, GetSolutionFactoryLoginSolutionFunction);

	bool ConstructSolutionFactoryLogoutSolutionFunction(Element& Domain, Element& Range)
	{
		return false;
	}

	Map ConstructSolutionFactoryLogoutSolution(&SolutionFactory, &BoolSet, ConstructSolutionFactoryLogoutSolutionFunction);

	bool GetSolutionFactoryLogoutSolutionFunction(Element& Domain, Element& Range)
	{
		return false;
	}

	Map GetSolutionFactoryLogoutSolution(&SolutionFactory, &BoolSet, GetSolutionFactoryLogoutSolutionFunction);

}