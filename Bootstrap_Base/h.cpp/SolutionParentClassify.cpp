#include"SolutionParentClassify.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Solution/h.cpp/All_Solution.h"
#include"Math/h.cpp/All_Math.h"
#include <iostream>

namespace Q_A {

	using namespace SolutionInformationDictionaries_Struct;
	using namespace SolutionInformationManager_Struct;
	using namespace SolutionLanguageExplainManagerDictionaries_Struct;
	using namespace SolutionLanguageExplainManager_Struct;
	using namespace SolutionLanguageNodeOrder_Struct;
	using namespace BootstrapSolutionParentClassify_Struct;
	using namespace BootstrapSolutionParentClassifyResult_Struct;

	bool NewBootstrapSolutionParentDictionariesFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewSolutionInformationDictionariesFunction(EmptyElement, GetEleOrder(Range, 0));
		NewSolutionInformationDictionariesFunction(EmptyElement, GetEleOrder(Range, 1));
		NewSolutionInformationDictionariesFunction(EmptyElement, GetEleOrder(Range, 2));

		return true;
	}

	Map NewBootstrapSolutionParentDictionaries(&NullElementSet, &ElementOrderSet, NewBootstrapSolutionParentDictionariesFunction);

	bool BootstrapParentTaskNodeNumberFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element IndexElement;
		NewUIntElementFunction(EmptyElement, IndexElement);

		// SLEMD is kept sorted by super-index; Select is binary search. It does
		// NOT write Range when the key is missing, so preset UINT_MAX = "not found".
		GetUIntElement(IndexElement) = UINT_MAX;

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 1);
		SelectSolutionLanguageExplainManagerDictionariesFunction(ParaPair, IndexElement);

		if (GetUIntElement(IndexElement) == UINT_MAX) {
			GetUIntElement(Range) = UINT_MAX;
			return true;
		}

		// Read (|=, shallow bind) the SLM; zero it afterwards (no delete) to
		// avoid a double free of the dictionary-owned manager element.
		Element SLMElement;
		GetEleOrder(ParaPair, 0) |= IndexElement;
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 1);
		ReadSolutionLanguageExplainManagerDictionariesFunction(ParaPair, SLMElement);

		GetUIntElement(Range) = 0;

		if (ElementOrderSetTest(GetEleOrder(SLMElement, SL_FirstMap), ElementOrderSet) &&
			GetEleOrderSize(GetEleOrder(SLMElement, SL_FirstMap)) > SLNO_Parameter &&
			ElementOrderSetTest(GetEleOrder(GetEleOrder(SLMElement, SL_FirstMap), SLNO_Parameter), ElementOrderSet) &&
			GetEleOrderSize(GetEleOrder(GetEleOrder(SLMElement, SL_FirstMap), SLNO_Parameter)) > SLNO_End &&
			UIntSetTest(GetEleOrder(GetEleOrder(GetEleOrder(SLMElement, SL_FirstMap), SLNO_Parameter), SLNO_End), UIntSet)) {

			GetUIntElement(Range) = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(
				SLMElement, SL_FirstMap), SLNO_Parameter), SLNO_End));
		}

		ZeroElementFunction(EmptyElement, SLMElement);

		return true;
	}

	Map BootstrapParentTaskNodeNumber(&OrderedPairSet, &UIntSet, BootstrapParentTaskNodeNumberFunction);

	bool BootstrapSolutionParentClassifyFunction(Element& Domain, Element& Range)
	{
		Element& Source = GetEleOrder(Domain, BSPC_SourceDictionaries);
		Element& SLEMD = GetEleOrder(Domain, BSPC_ExplainDictionaries);
		Element& Empty = GetEleOrder(Domain, BSPC_EmptyDictionaries);
		Element& Single = GetEleOrder(Domain, BSPC_SingleDictionaries);
		Element& Multi = GetEleOrder(Domain, BSPC_MultiDictionaries);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element NodeNumber;
		NewUIntElementFunction(EmptyElement, NodeNumber);

		GetUIntElement(UIntElement) = BSPCR_OrderSize;
		UIntNewElementOrderFunction(UIntElement, Range);
		for (unsigned int midR = 0; midR < BSPCR_OrderSize; midR++) {
			NewUIntElementFunction(EmptyElement, GetEleOrder(Range, midR));
			GetUIntElement(GetEleOrder(Range, midR)) = 0;
		}

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Source, SID_Parameter), SID_PageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Source, SID_Parameter), SID_End));

		if (End == 0) {
			return true;
		}

		unsigned int midI;

		for (midI = 0; midI < End; midI++) {
			Element& SIM = GetEleOrder(GetEleOrder(GetEleOrder(Source, SID_Order), midI / PageSize),
				(midI % PageSize) * SID_OrderSize + SID_Information);

			if (NullElementSetTest(SIM, NullElementSet)) {
				continue;
			}

			if (NullElementSetTest(GetEleOrder(SIM, SIM_SuperIndex), NullElementSet)) {
				GetUIntElement(GetEleOrder(Range, BSPCR_Missing))++;
				continue;
			}

			GetEleOrder(ParaPair, 0) |= GetEleOrder(SIM, SIM_SuperIndex);
			GetEleOrder(ParaPair, 1) |= SLEMD;
			BootstrapParentTaskNodeNumberFunction(ParaPair, NodeNumber);

			Element* Target;
			unsigned int TargetCountSlot;

			if (GetUIntElement(NodeNumber) == UINT_MAX) {
				Target = nullptr;
				TargetCountSlot = BSPCR_Missing;
			}
			else if (GetUIntElement(NodeNumber) == 0) {
				Target = &Empty;
				TargetCountSlot = BSPCR_Empty;
			}
			else if (GetUIntElement(NodeNumber) == 1) {
				Target = &Single;
				TargetCountSlot = BSPCR_Single;
			}
			else {
				Target = &Multi;
				TargetCountSlot = BSPCR_Multi;
			}

			if (Target == nullptr) {
				GetUIntElement(GetEleOrder(Range, TargetCountSlot))++;
				continue;
			}

			LoginSolutionInformationDictionariesFunction(GetEleOrder(SIM, SIM_SuperIndex), *Target);

			GetUIntElement(GetEleOrder(Range, TargetCountSlot))++;
		}

		return true;
	}

	Map BootstrapSolutionParentClassify(&ElementOrderSet, &ElementOrderSet, BootstrapSolutionParentClassifyFunction);

	bool ReleaseBootstrapSolutionParentDictionariesFunction(Element& Domain, Element& Range)
	{
		ReleaseSolutionInformationDictionariesFunction(EmptyElement, GetEleOrder(Domain, 0));
		ReleaseSolutionInformationDictionariesFunction(EmptyElement, GetEleOrder(Domain, 1));
		ReleaseSolutionInformationDictionariesFunction(EmptyElement, GetEleOrder(Domain, 2));

		return true;
	}

	Map ReleaseBootstrapSolutionParentDictionaries(&ElementOrderSet, &NullElementSet, ReleaseBootstrapSolutionParentDictionariesFunction);

	namespace Code_Test {
		bool SolutionParentClassifyBaseTestFunction(Element& Domain, Element& Range)
		{
			using namespace SolutionInformationDictionaries_Struct;
			using namespace SolutionInformationManager_Struct;
			using namespace SolutionLanguageExplainManagerDictionaries_Struct;
			using namespace SolutionLanguageExplainManager_Struct;
			using namespace SolutionLanguageNodeOrder_Struct;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element IndexElement;
			NewUIntElementFunction(EmptyElement, IndexElement);
			Element SuperIndexElement;
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			// 1. Three SLMs whose front graphs have 0 / 1 / 3 nodes.
			Element SLM0, SLM1, SLM2;
			NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM0);
			NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM1);
			NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM2);
			GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(SLM0, SL_FirstMap), SLNO_Parameter), SLNO_End)) = 0;
			GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(SLM1, SL_FirstMap), SLNO_Parameter), SLNO_End)) = 1;
			GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(SLM2, SL_FirstMap), SLNO_Parameter), SLNO_End)) = 3;

			// 2. Source SID: login solution super indexes 100 / 101 / 102.
			Element SourceSID;
			NewSolutionInformationDictionariesFunction(EmptyElement, SourceSID);
			for (unsigned int i = 0; i < 3; i++) {
				GetUIntElement(UIntElement) = 100 + i;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement);
				LoginSolutionInformationDictionariesFunction(SuperIndexElement, SourceSID);
				ReleaseElementFunction(EmptyElement, SuperIndexElement);
			}

			// 3. SLEMD: construct keys (super indexes) then put the three SLMs.
			Element SLEMD;
			NewSolutionLanguageExplainManagerDictionariesFunction(EmptyElement, SLEMD);
			ConstructSolutionLanguageExplainManagerDictionariesFunction(SourceSID, SLEMD);

			for (unsigned int i = 0; i < 3; i++) {
				GetUIntElement(IndexElement) = i;
				GetEleOrder(ParaPair, 0) |= IndexElement;
				if (i == 0) GetEleOrder(ParaPair, 1) &= SLM0;
				else if (i == 1) GetEleOrder(ParaPair, 1) &= SLM1;
				else GetEleOrder(ParaPair, 1) &= SLM2;
				PutSolutionLanguageExplainManagerDictionariesFunction(ParaPair, SLEMD);
			}

			// 4. Three target classification SIDs.
			Element Targets;
			NewBootstrapSolutionParentDictionariesFunction(EmptyElement, Targets);

			// 5. Classify.
			Element ClassDomain;
			GetUIntElement(UIntElement) = BSPC_OrderSize;
			UIntNewElementOrderFunction(UIntElement, ClassDomain);
			GetEleOrder(ClassDomain, BSPC_SourceDictionaries) |= SourceSID;
			GetEleOrder(ClassDomain, BSPC_ExplainDictionaries) |= SLEMD;
			GetEleOrder(ClassDomain, BSPC_EmptyDictionaries) |= GetEleOrder(Targets, 0);
			GetEleOrder(ClassDomain, BSPC_SingleDictionaries) |= GetEleOrder(Targets, 1);
			GetEleOrder(ClassDomain, BSPC_MultiDictionaries) |= GetEleOrder(Targets, 2);

			Element Stat;
			BootstrapSolutionParentClassifyFunction(ClassDomain, Stat);

			// 6. Report: expect empty=1 single=1 multi=1 missing=0.
			std::cout << "[SolutionParentClassify] empty=" << GetUIntElement(GetEleOrder(Stat, BSPCR_Empty))
				<< " single=" << GetUIntElement(GetEleOrder(Stat, BSPCR_Single))
				<< " multi=" << GetUIntElement(GetEleOrder(Stat, BSPCR_Multi))
				<< " missing=" << GetUIntElement(GetEleOrder(Stat, BSPCR_Missing)) << std::endl;

			// 7. Release (top-level only; slot UInts are minor and reclaimed on exit).
			ReleaseElementFunction(EmptyElement, Stat);
			ReleaseElementFunction(EmptyElement, ClassDomain);
			ReleaseBootstrapSolutionParentDictionariesFunction(Targets, EmptyElement);
			ReleaseElementFunction(EmptyElement, Targets);
			ReleaseSolutionLanguageExplainManagerDictionariesFunction(EmptyElement, SLEMD);
			ReleaseSolutionInformationDictionariesFunction(EmptyElement, SourceSID);
			ReleaseElementFunction(EmptyElement, ParaPair);
			ReleaseElementFunction(EmptyElement, IndexElement);
			ReleaseElementFunction(EmptyElement, UIntElement);

			return true;
		}

		Map SolutionParentClassifyBaseTest(&NullElementSet, &NullElementSet, SolutionParentClassifyBaseTestFunction);
	}
}