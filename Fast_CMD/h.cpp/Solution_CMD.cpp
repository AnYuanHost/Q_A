#include"Solution_CMD.h"

#include"Solution/h.cpp/All_Solution.h"
#include"Initialize_CMD.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"Intentionality/h.cpp/All_Intentionality.h"
#include"I_O/h.cpp/All_I_O.h"
#include"Language/h.cpp/All_Language.h"
#include"Math/h.cpp/All_Math.h"

#include"Intentionality_CMD.h"

#include<iostream>

namespace Q_A {
	bool SolutionCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here is the list about Solution CMD.\n";

		std::cout << "1. Solution Language Manage.\n";

		std::cout << "2. Solution KRS Manage.\n";

		std::cout << "3. Return.\n";

		return true;
	}

	Map SolutionCMDMainPrintf(&NullElementSet, &NullElementSet, SolutionCMDMainPrintfFunction);

	bool SolutionCMDMainFunction(Element& Domain, Element& Range)
	{
		unsigned int SwitchUInt;

		bool WhileState;

		WhileState = true;

		while (WhileState) {

			SolutionCMDMainPrintfFunction(EmptyElement, EmptyElement);

			std::cin >> SwitchUInt;

			switch (SwitchUInt) {
			case 1:
				SolutionLanguageCMDMainFunction(Domain, EmptyElement);
				break;
			case 2:
				SolutionDictionariesCMDMainFunction(Domain, EmptyElement);
			default:
				WhileState = false;
				break;
			}

		}

		return true;
	}

	Map SolutionManageMain(&ElementOrderSet, &NullElementSet, SolutionCMDMainFunction);

	bool SolutionLanguageCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here is list about Solution Language CMD.\n";

		std::cout << "1. Solution Language Test.\n";

		std::cout << "2. Load Solution Language Manager.\n";

		std::cout << "3. Load Solution Language Information.\n";

		std::cout << "4. Load Solution Language Context.\n";

		std::cout << "5. Update Solution Manager.\n";

		std::cout << "6. Select Solution Intentionality.\n";

		std::cout << "7. Update Solution Intentionality.\n";

		std::cout << "8. Return.\n";

		return true;
	}

	Map SolutionLanguageCMDMainPrintf(&NullElementSet, &NullElementSet, SolutionLanguageCMDMainPrintfFunction);

	bool SolutionLanguageCMDMainFunction(Element& Domain, Element& Range)
	{
		unsigned int SwitchUInt;

		bool WhileState;

		WhileState = true;

		Element SolutionLanguageManager;

		Element ActiveSolutionLanguageSuperIndex;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		while (WhileState) {

			SolutionLanguageCMDMainPrintfFunction(EmptyElement, EmptyElement);

			std::cin >> SwitchUInt;

			switch (SwitchUInt) {
			case 1:
				SolutionLanguageCMDTestMainFunction(EmptyElement, EmptyElement);
				break;
			case 2:
				SolutionLanguageCMDLoadMainFunction(Domain, SolutionLanguageManager);
				break;
			case 3:
				SolutionLanguageCMDLoadParameterMainFunction(Domain, SolutionLanguageManager);
				break;
			case 4:
				SolutionLanguageCMDLoadContextMainFunction(Domain, SolutionLanguageManager);
				break;
			case 5:
				SolutionLanguageCMDUpdateManagerFunction(EmptyElement, SolutionLanguageManager);
			case 6:
				SolutionLanguageCMDLoadSolutionMainFunction(Domain, ActiveSolutionLanguageSuperIndex);
				break;
			case 7:
				GetEleOrder(ParaPair, 0) |= SolutionLanguageManager;
				GetEleOrder(ParaPair, 1) |= ActiveSolutionLanguageSuperIndex;
				SolutionLanguageCMDUpdateSolutionMainFunction(Domain, ParaPair);
				break;
			default:
				WhileState = false;
				break;
			}
		}

		return true;
	}

	Map SolutionLanguageCMDMain(&ElementOrderSet, &NullElementSet, SolutionLanguageCMDMainFunction);

	bool SolutionLanguageCMDUpdateManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageExplainManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		//SolutionLanguageExplainManagerConstructContextDictionariesFunction(EmptyElement, Range);

		SolutionLanguageExplainManagerConstructLoginOutDictionariesFunction(EmptyElement, Range);

		return true;
	}

	Map SolutionLanguageCMDUpdateManager(&NullElementSet, &SolutionLanguageExplainManagerSet, SolutionLanguageCMDUpdateManagerFunction);

	bool SolutionLanguageCMDTestTruePrintfFunction(Element& Domain, Element& Range)
	{
		std::cout << "Format compliant with standards.\n";

		getchar();
		getchar();

		return true;
	}

	Map SolutionLanguageCMDTestTruePrintf(&NullElementSet, &NullElementSet, SolutionLanguageCMDTestTruePrintfFunction);

	bool SolutionLanguageCMDTestFalsePrintfFunction(Element& Domain, Element& Range)
	{
		std::cout << "The format is not up to standard.\n";

		getchar();
		getchar();

		return true;
	}

	Map SolutionLanguageCMDTestFalsePrintf(&NullElementSet, &NullElementSet, SolutionLanguageCMDTestFalsePrintfFunction);

	bool SolutionLanguageCMDTestMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Entry the Solution Language txt address.\n";

		std::cout << "Address:\t";

		return true;
	}

	Map SolutionLanguageCMDTestMainPrintf(&NullElementSet, &NullElementSet, SolutionLanguageCMDTestMainPrintfFunction);

	bool SolutionLanguageCMDTestMainFunction(Element& Domain, Element& Range)
	{
		Element Address;

		Element StringElement;
		NewStringFunction(EmptyElement, StringElement);

		Element FstreamElement;
		NewFstreamFunction(EmptyElement, FstreamElement);

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		SolutionLanguageCMDTestMainPrintfFunction(EmptyElement, EmptyElement);

		std::cin >> GetStringElement(StringElement);

		StringToStreamFunction(StringElement, Address);

		OpenFstreamFunction(Address, FstreamElement);

		FstreamSolutionLanguageTestFunction(FstreamElement, BoolElement);

		if (GetBoolElement(BoolElement)) {
			SolutionLanguageCMDTestTruePrintfFunction(EmptyElement, EmptyElement);
		}
		else {
			SolutionLanguageCMDTestFalsePrintfFunction(EmptyElement, EmptyElement);
		}

		CloseFstreamFunction(EmptyElement, FstreamElement);

		ReleaseStringFunction(EmptyElement, StringElement);
		ReleaseFstreamFunction(EmptyElement, FstreamElement);

		return true;
	}

	Map SolutionLanguageCMDTestMain(&ElementOrderSet, &NullElementSet, SolutionLanguageCMDTestMainFunction);

	bool SolutionLanguageCMDLoadPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Type the Address of the Solution language you want to import.\n";

		std::cout << "Address:\t";

		return true;
	}

	Map SolutionLanguageCMDLoadPrintf(&NullElementSet, &NullElementSet, SolutionLanguageCMDLoadPrintfFunction);

	bool SolutionLanguageCMDReLoadPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Repeatedly Load the Solution Language.\n";

		return true;
	}

	Map SolutionLanguageCMDReLoadPrintf(&NullElementSet, &NullElementSet, SolutionLanguageCMDReLoadPrintfFunction);

	bool SolutionLanguageCMDLoadMainFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(Range, NullElementSet)) {
			SolutionLanguageCMDReLoadPrintfFunction(EmptyElement, EmptyElement);

			getchar();
			getchar();

			return true;
		}

		Element StringElement;
		NewStringFunction(EmptyElement, StringElement);

		Element Address;

		Element FstreamElement;
		NewFstreamFunction(EmptyElement, FstreamElement);

		SolutionLanguageCMDLoadPrintfFunction(EmptyElement, EmptyElement);
		
		std::cin >> GetStringElement(StringElement);
		StringToStreamFunction(StringElement, Address);

		OpenFstreamFunction(Address, FstreamElement);

		NewSolutionLanguageExplainManagerDictionariesFunction(EmptyElement, Range);

		FstreamConstructSolutionLanguageExplainManagerMapFunction(FstreamElement, Range);

		ReleaseStringFunction(EmptyElement, StringElement);

		CloseFstreamFunction(EmptyElement, FstreamElement);
		ReleaseFstreamFunction(EmptyElement, FstreamElement);

		return true;
	}

	Map SolutionLanguageCMDLoadMain(&ElementOrderSet, &UniversalSet, SolutionLanguageCMDLoadMainFunction);

	bool SolutionLanguageCMDLoadParameterPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Type the Address of Solution Language Parameter to import.\n";

		std::cout << "Address:\t";

		return true;
	}

	Map SolutionLanguageCMDLoadParameterPrintf(&NullElementSet, &NullElementSet, SolutionLanguageCMDLoadParameterPrintfFunction);

	bool SolutionLanguageCMDLoadParameterMainFunction(Element& Domain, Element& Range)
	{
		Element StringElement;
		NewStringFunction(EmptyElement, StringElement);

		Element Address;

		Element FstreamElement;
		NewFstreamFunction(EmptyElement, FstreamElement);

		SolutionLanguageCMDLoadParameterPrintfFunction(EmptyElement, EmptyElement);

		std::cin >> GetStringElement(StringElement);

		StringToStreamFunction(StringElement, Address);

		OpenFstreamFunction(Address, FstreamElement);

		FstreamConstructSolutionInformationFunction(FstreamElement, Range);

		TransformSolutionParameterInformationFunction(EmptyElement, Range);

		ReleaseStringFunction(EmptyElement, StringElement);

		CloseFstreamFunction(EmptyElement, FstreamElement);
		ReleaseFstreamFunction(EmptyElement, FstreamElement);

		return true;
	}

	Map SolutionLanguageCMDLoadParameterMain(&ElementOrderSet, &SolutionLanguageExplainManagerSet, SolutionLanguageCMDLoadParameterMainFunction);

	bool SolutionLanguageCMDLoadContextMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Type the Address of Solution Language Context to import.\n";

		std::cout << "Address:\t";

		return true;
	}

	Map SolutionLanguageCMDLoadContextMainPrintf(&NullElementSet, &NullElementSet, SolutionLanguageCMDLoadContextMainPrintfFunction);

	bool SolutionLanguageCMDLoadContextMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageExplainManager_Struct;

		Element StringElement;
		NewStringFunction(EmptyElement, StringElement);

		Element Address;

		Element FstreamElement;
		NewFstreamFunction(EmptyElement, FstreamElement);

		SolutionLanguageCMDLoadContextMainPrintfFunction(EmptyElement, EmptyElement);

		std::cin >> GetStringElement(StringElement);

		StringToStreamFunction(StringElement, Address);

		OpenFstreamFunction(Address, FstreamElement);

		FstreamReadSolutionLanguageContextDictionariesFunction(FstreamElement, GetEleOrder(Range, SL_FMPContext));

		CloseFstreamFunction(EmptyElement, FstreamElement);

		ReleaseStringFunction(EmptyElement, StringElement);
		ReleaseFstreamFunction(EmptyElement, FstreamElement);

		return true;
	}

	Map SolutionLanguageCMDLoadContextMain(&ElementOrderSet, &SolutionLanguageExplainManagerSet, SolutionLanguageCMDLoadContextMainFunction);

	bool SolutionLanguageCMDLoadSolutionMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Entry the UInt corresponding to the import Intentionality Super Index.\n";

		std::cout << "Entry A UInt:\t";

		return true;
	}

	Map SolutionLanguageCMDLoadSolutionMainPrintf(&NullElementSet, &NullElementSet, SolutionLanguageCMDLoadSolutionMainPrintfFunction);

	bool SolutionLanguageCMDLoadSolutionTruePrintfFunction(Element& Domain, Element& Range)
	{
		std::cout << "The Super Index that satisfies the format.\n";

		getchar();
		getchar();

		return true;
	}

	Map SolutionLanguageCMDLoadSolutionTruePrintf(&NullElementSet, &NullElementSet, SolutionLanguageCMDLoadSolutionTruePrintfFunction);

	bool SolutionLanguageCMDLoadSolutionFalsePrintfFunction(Element& Domain, Element& Range)
	{
		std::cout << "The Super Index that does not satisfies the format.\n";

		getchar();
		getchar();

		return true;
	}

	Map SolutionLanguageCMDLoadSolutionFalsePrintf(&NullElementSet, &NullElementSet, SolutionLanguageCMDLoadSolutionFalsePrintfFunction);

	bool SolutionLanguageQuestionFlowMapIntentionalityTestFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element ResultIndex;
		NewUIntElementFunction(EmptyElement, ResultIndex);
		Element ResultPageIndex;
		NewUIntElementFunction(EmptyElement, ResultPageIndex);
		Element ResultPair;
		NewOrderedPairFunction(EmptyElement, ResultPair);

		GetEleOrder(ResultPair, 0) |= ResultIndex;
		GetEleOrder(ResultPair, 1) |= ResultPageIndex;

		Element IntentionalityObject;

		Element IntentionalitySuperIndex;

		Element CannedDataSuperIndex;
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
		UIntToSuperIndexFunction(UIntElement, CannedDataSuperIndex);

		unsigned int IntentionalityUInt[4] = {
			IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSMI,
			IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSNSI,
			IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSILI,
			IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSDI
		};

		unsigned int midI;
		for (midI = 0; midI < 4; midI++) {
			GetUIntElement(UIntElement) = IntentionalityUInt[midI];
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);
			GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 3);
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			if (GetUIntElement(UIntElement) == UINT_MAX) {
				ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);
				break;
			}

			ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);

			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 3);
			ReadIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

			GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 2);
			IntentionalitySuperIndexManagerSelectFunction(ParaOrder, ResultPair);

			if (GetUIntElement(ResultIndex) == UINT_MAX) {
				ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);
				break;
			}

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 1);
			GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(GetEleOrder(Domain, 0), Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityObject);

			ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);

			GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
			GetEleOrder(ParaOrder, 1) |= IntentionalityObject;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			if (GetUIntElement(UIntElement) == UINT_MAX) {
				ZeroElementFunction(EmptyElement, IntentionalityObject);
				break;
			}

			ZeroElementFunction(EmptyElement, IntentionalityObject);
		}

		if (midI == 4) {
			GetBoolElement(Range) = true;
		}
		else {
			GetBoolElement(Range) = false;
		}

		return true;
	}

	Map SoluionLanguageQuestionFlowMapIntentionalityTest(&ElementOrderSet, &BoolSet, SolutionLanguageQuestionFlowMapIntentionalityTestFunction);

	bool SolutionLanguageCannedDataIntentionalityTestFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element CannedDataSuperIndex;
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
		UIntToSuperIndexFunction(UIntElement, CannedDataSuperIndex);

		GetEleOrder(ParaPair, 0) |= CannedDataSuperIndex;
		GetEleOrder(ParaPair, 1) |= Domain;
		SelectIntentionalityObjectFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			GetBoolElement(Range) = false;
		}
		else {
			GetBoolElement(Range) = true;
		}

		return true;
	}

	Map SolutionLangugaeCannedDataIntentionalityTest(&IntentionalityObjectSet, &BoolSet, SolutionLanguageCannedDataIntentionalityTestFunction);

	bool SolutionLanguageCMDLoadSolutionMainFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 4;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);

		Element SystemSuperIndex;
		GetUIntElement(UIntElement) = 0;
		UIntToSuperIndexFunction(UIntElement, SystemSuperIndex);

		Element CoreKRSSuperIndex;

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRS;
		GetEleOrder(ParaOrder, 0) |= SystemSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, CoreKRSSuperIndex);

		Element IntentionalityManager;

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_IntentionalityAllotor;
		GetEleOrder(ParaOrder, 0) |= SystemSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityManager);

		Element ResultIndex;
		NewUIntElementFunction(EmptyElement, ResultIndex);
		Element ResultInsideIndex;
		NewUIntElementFunction(EmptyElement, ResultInsideIndex);

		Element ResultPair;
		NewOrderedPairFunction(EmptyElement, ResultPair);

		GetEleOrder(ResultPair, 0) |= ResultIndex;
		GetEleOrder(ResultPair, 1) |= ResultInsideIndex;

		SolutionLanguageCMDLoadSolutionMainPrintfFunction(EmptyElement, EmptyElement);

		std::cin >> GetUIntElement(UIntElement);
		UIntToSuperIndexFunction(UIntElement, Range);

		GetEleOrder(ParaOrder, 0) |= Range;
		GetEleOrder(ParaOrder, 1) |= IntentionalityManager;
		IntentionalitySuperIndexManagerSelectFunction(ParaOrder, ResultPair);

		bool SolutionTest = true;

		if (GetUIntElement(ResultIndex) == UINT_MAX) {
			SolutionTest = false;
		}
		else {
			do {
				Element SolutionObject;
				Element MapObject;
				Element CannedDataObject;

				GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
				GetEleOrder(ParaOrder, 1) |= Range;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				ReadElementEnvironmentSearcherFunction(ParaOrder, SolutionObject);

				Element QFMIParameter;
				GetUIntElement(UIntElement) = 4;
				UIntNewElementOrderFunction(UIntElement, QFMIParameter);

				Element IntentionalitySuperIndex;

				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SBRQAFM;
				UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= SolutionObject;
				SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

				ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= UIntElement;
				GetEleOrder(ParaOrder, 1) |= SolutionObject;
				ReadIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= IntentionalityManager;
				IntentionalitySuperIndexManagerSelectFunction(ParaOrder, ResultPair);

				if (GetUIntElement(ResultIndex) == UINT_MAX) {
					ZeroElementFunction(EmptyElement, SolutionObject);
					ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);

					SolutionTest = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
				GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				ReadElementEnvironmentSearcherFunction(ParaOrder, MapObject);

				ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= Domain;
				GetEleOrder(ParaOrder, 1) |= CoreKRSSuperIndex;
				GetEleOrder(ParaOrder, 2) |= IntentionalityManager;
				GetEleOrder(ParaOrder, 3) |= MapObject;
				SolutionLanguageQuestionFlowMapIntentionalityTestFunction(ParaOrder, BoolElement);

				if (GetBoolElement(BoolElement) == false) {
					ZeroElementFunction(EmptyElement, MapObject);
					ZeroElementFunction(EmptyElement, SolutionObject);

					SolutionTest = false;

					break;
				}

				ZeroElementFunction(EmptyElement, MapObject);

				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SARQAFM;
				UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= SolutionObject;
				SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

				ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= UIntElement;
				GetEleOrder(ParaOrder, 1) |= SolutionObject;
				ReadIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= IntentionalityManager;
				IntentionalitySuperIndexManagerSelectFunction(ParaOrder, ResultPair);

				if (GetUIntElement(ResultIndex) == UINT_MAX) {
					ZeroElementFunction(EmptyElement, SolutionObject);
					ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);

					SolutionTest = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
				GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				ReadElementEnvironmentSearcherFunction(ParaOrder, MapObject);

				ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= Domain;
				GetEleOrder(ParaOrder, 1) |= CoreKRSSuperIndex;
				GetEleOrder(ParaOrder, 2) |= IntentionalityManager;
				GetEleOrder(ParaOrder, 3) |= MapObject;
				SolutionLanguageQuestionFlowMapIntentionalityTestFunction(ParaOrder, BoolElement);

				if (GetBoolElement(BoolElement) == false) {
					ZeroElementFunction(EmptyElement, MapObject);
					ZeroElementFunction(EmptyElement, SolutionObject);

					SolutionTest = false;

					break;
				}

				ZeroElementFunction(EmptyElement, MapObject);

				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SBRPI;
				UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= SolutionObject;
				SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

				if (GetUIntElement(UIntElement) == UINT_MAX) {
					ZeroElementFunction(EmptyElement, SolutionObject);

					SolutionTest = false;

					break;
				}

				ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= UIntElement;
				GetEleOrder(ParaOrder, 1) |= SolutionObject;
				ReadIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= IntentionalityManager;
				IntentionalitySuperIndexManagerSelectFunction(ParaOrder, ResultPair);
				
				if (GetUIntElement(UIntElement) == UINT_MAX) {
					ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);
					ZeroElementFunction(EmptyElement, SolutionObject);

					SolutionTest = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
				GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				ReadElementEnvironmentSearcherFunction(ParaOrder, CannedDataObject);

				ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);

				SolutionLanguageCannedDataIntentionalityTestFunction(CannedDataObject, BoolElement);

				ZeroElementFunction(EmptyElement, CannedDataObject);

				if (GetBoolElement(BoolElement) == false) {
					ZeroElementFunction(EmptyElement, SolutionObject);

					SolutionTest = false;

					break;
				}

				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SARPI;
				UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= SolutionObject;
				SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

				if (GetUIntElement(UIntElement) == UINT_MAX) {
					ZeroElementFunction(EmptyElement, SolutionObject);

					SolutionTest = false;

					break;
				}

				ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= UIntElement;
				GetEleOrder(ParaOrder, 1) |= SolutionObject;
				ReadIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= IntentionalityManager;
				IntentionalitySuperIndexManagerSelectFunction(ParaOrder, ResultPair);

				if (GetUIntElement(UIntElement) == UINT_MAX) {
					ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);
					ZeroElementFunction(EmptyElement, SolutionObject);

					SolutionTest = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
				GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				ReadElementEnvironmentSearcherFunction(ParaOrder, CannedDataObject);

				ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);

				SolutionLanguageCannedDataIntentionalityTestFunction(CannedDataObject, BoolElement);

				ZeroElementFunction(EmptyElement, CannedDataObject);

				if (GetBoolElement(BoolElement) == false) {
					ZeroElementFunction(EmptyElement, SolutionObject);

					SolutionTest = false;

					break;
				}

				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SLIPI;
				UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= SolutionObject;
				SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

				if (GetUIntElement(UIntElement) == UINT_MAX) {
					ZeroElementFunction(EmptyElement, SolutionObject);

					SolutionTest = false;

					break;
				}

				ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= UIntElement;
				GetEleOrder(ParaOrder, 1) |= SolutionObject;
				ReadIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= IntentionalityManager;
				IntentionalitySuperIndexManagerSelectFunction(ParaOrder, ResultPair);

				if (GetUIntElement(UIntElement) == UINT_MAX) {
					ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);
					ZeroElementFunction(EmptyElement, SolutionObject);

					SolutionTest = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
				GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				ReadElementEnvironmentSearcherFunction(ParaOrder, CannedDataObject);

				ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);

				SolutionLanguageCannedDataIntentionalityTestFunction(CannedDataObject, BoolElement);

				ZeroElementFunction(EmptyElement, CannedDataObject);

				if (GetBoolElement(BoolElement) == false) {
					ZeroElementFunction(EmptyElement, SolutionObject);

					SolutionTest = false;

					break;
				}

				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SLOPI;
				UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= SolutionObject;
				SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

				if (GetUIntElement(UIntElement) == UINT_MAX) {
					ZeroElementFunction(EmptyElement, SolutionObject);

					SolutionTest = false;

					break;
				}

				ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= UIntElement;
				GetEleOrder(ParaOrder, 1) |= SolutionObject;
				ReadIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= IntentionalityManager;
				IntentionalitySuperIndexManagerSelectFunction(ParaOrder, ResultPair);

				if (GetUIntElement(UIntElement) == UINT_MAX) {
					ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);
					ZeroElementFunction(EmptyElement, SolutionObject);

					SolutionTest = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
				GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				ReadElementEnvironmentSearcherFunction(ParaOrder, CannedDataObject);

				ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);

				SolutionLanguageCannedDataIntentionalityTestFunction(CannedDataObject, BoolElement);

				ZeroElementFunction(EmptyElement, CannedDataObject);

				if (GetBoolElement(BoolElement) == false) {
					ZeroElementFunction(EmptyElement, SolutionObject);

					SolutionTest = false;

					break;
				}

				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SBRCI;
				UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= SolutionObject;
				SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

				if (GetUIntElement(UIntElement) == UINT_MAX) {
					ZeroElementFunction(EmptyElement, SolutionObject);

					SolutionTest = false;

					break;
				}

				ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= UIntElement;
				GetEleOrder(ParaOrder, 1) |= SolutionObject;
				ReadIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= IntentionalityManager;
				IntentionalitySuperIndexManagerSelectFunction(ParaOrder, ResultPair);

				if (GetUIntElement(UIntElement) == UINT_MAX) {
					ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);
					ZeroElementFunction(EmptyElement, SolutionObject);

					SolutionTest = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
				GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				ReadElementEnvironmentSearcherFunction(ParaOrder, CannedDataObject);

				ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);

				SolutionLanguageCannedDataIntentionalityTestFunction(CannedDataObject, BoolElement);

				ZeroElementFunction(EmptyElement, CannedDataObject);

				if (GetBoolElement(BoolElement) == false) {
					ZeroElementFunction(EmptyElement, SolutionObject);

					SolutionTest = false;

					break;
				}

				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SARCI;
				UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= SolutionObject;
				SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

				if (GetUIntElement(UIntElement) == UINT_MAX) {
					ZeroElementFunction(EmptyElement, SolutionObject);

					SolutionTest = false;

					break;
				}

				ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= UIntElement;
				GetEleOrder(ParaOrder, 1) |= SolutionObject;
				ReadIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= IntentionalityManager;
				IntentionalitySuperIndexManagerSelectFunction(ParaOrder, ResultPair);

				if (GetUIntElement(UIntElement) == UINT_MAX) {
					ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);
					ZeroElementFunction(EmptyElement, SolutionObject);

					SolutionTest = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
				GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				ReadElementEnvironmentSearcherFunction(ParaOrder, CannedDataObject);

				ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);

				SolutionLanguageCannedDataIntentionalityTestFunction(CannedDataObject, BoolElement);

				ZeroElementFunction(EmptyElement, CannedDataObject);

				if (GetBoolElement(BoolElement) == false) {
					ZeroElementFunction(EmptyElement, SolutionObject);

					SolutionTest = false;

					break;
				}

				ZeroElementFunction(EmptyElement, SolutionObject);

			} while (0);
		}

		if (SolutionTest == false) {
			ReleaseElementFunction(EmptyElement, Range);

			SolutionLanguageCMDLoadSolutionFalsePrintfFunction(EmptyElement, EmptyElement);
		}
		else {
			SolutionLanguageCMDLoadSolutionTruePrintfFunction(EmptyElement, EmptyElement);
		}
		
		ZeroElementFunction(EmptyElement, IntentionalityManager);
		ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);

		return true;
	}

	Map SolutionLanguageCMDLoadSolutionMain(&ElementOrderSet, &NullElementSet, SolutionLanguageCMDLoadSolutionMainFunction);

	bool SolutionLanguageCMDUpdateSolutionMainFailPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Super Index Intentionality is illegal.\n";

		getchar();

		return true;
	}

	Map SolutionLanguageCMDUpdateSolutionMainFailPrintf(&NullElementSet, &NullElementSet, SolutionLanguageCMDUpdateSolutionMainFailPrintfFunction);

	bool SolutionLanguageCMDUpdateSolutionMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionLanguageExplainManager_Struct;

		if (NullElementSetTest(GetEleOrder(Range, 1), NullElementSet)) {
			SolutionLanguageCMDUpdateSolutionMainFailPrintfFunction(EmptyElement, EmptyElement);
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);

		Element SystemSuperIndex;
		GetUIntElement(UIntElement) = 0;
		UIntToSuperIndexFunction(UIntElement, SystemSuperIndex);

		Element CoreKRSSuperIndex;

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRS;
		GetEleOrder(ParaOrder, 0) |= SystemSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, CoreKRSSuperIndex);

		Element ActiveSuperIndex;
		Element ReadSuperIndex;

		Element SolutionObject;
		Element MapObject;
		Element StreamObject;

		Element Information;

		Element CannedDataSuperIndex;
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
		UIntToSuperIndexFunction(UIntElement, CannedDataSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 1);
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, SolutionObject);

		ReleaseElementFunction(EmptyElement, ActiveSuperIndex);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SBRQAFM;
		UIntToSuperIndexFunction(UIntElement, ActiveSuperIndex);
		GetEleOrder(ParaOrder, 0) |= ActiveSuperIndex;
		GetEleOrder(ParaOrder, 1) |= SolutionObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= SolutionObject;
		ReadIntentionalityObjectFunction(ParaOrder, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= ReadSuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, MapObject);

		ZeroElementFunction(EmptyElement, ReadSuperIndex);

		ReleaseElementFunction(EmptyElement, ActiveSuperIndex);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSMI;
		UIntToSuperIndexFunction(UIntElement, ActiveSuperIndex);
		GetEleOrder(ParaOrder, 0) |= ActiveSuperIndex;
		GetEleOrder(ParaOrder, 1) |= MapObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= MapObject;
		ReadIntentionalityObjectFunction(ParaOrder, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= ReadSuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, StreamObject);

		ZeroElementFunction(EmptyElement, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
		GetEleOrder(ParaOrder, 1) |= StreamObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= StreamObject;
		GetIntentionalityObjectFunction(ParaOrder, Information);

		ReleaseElementFunction(EmptyElement, Information);

		SolutionLanguageNodeOrderMapInformationToDataFunction(GetEleOrder(GetEleOrder(Range, 0), SL_FirstMap), Information);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) &= Information;
		PutIntentionalityObjectFunction(ParaOrder, StreamObject);

		ZeroElementFunction(EmptyElement, StreamObject);

		ReleaseElementFunction(EmptyElement, ActiveSuperIndex);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSNSI;
		UIntToSuperIndexFunction(UIntElement, ActiveSuperIndex);
		GetEleOrder(ParaOrder, 0) |= ActiveSuperIndex;
		GetEleOrder(ParaOrder, 1) |= MapObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= MapObject;
		ReadIntentionalityObjectFunction(ParaOrder, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= ReadSuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, StreamObject);

		ZeroElementFunction(EmptyElement, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
		GetEleOrder(ParaOrder, 1) |= StreamObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= StreamObject;
		GetIntentionalityObjectFunction(ParaOrder, Information);

		ReleaseElementFunction(EmptyElement, Information);

		SolutionLanguageNodeOrderStateToDataFunction(GetEleOrder(GetEleOrder(Range, 0), SL_FirstMap), Information);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) &= Information;
		PutIntentionalityObjectFunction(ParaOrder, StreamObject);

		ZeroElementFunction(EmptyElement, StreamObject);

		ReleaseElementFunction(EmptyElement, ActiveSuperIndex);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSILI;
		UIntToSuperIndexFunction(UIntElement, ActiveSuperIndex);
		GetEleOrder(ParaOrder, 0) |= ActiveSuperIndex;
		GetEleOrder(ParaOrder, 1) |= MapObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= MapObject;
		ReadIntentionalityObjectFunction(ParaOrder, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= ReadSuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, StreamObject);

		GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
		GetEleOrder(ParaOrder, 1) |= StreamObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= StreamObject;
		GetIntentionalityObjectFunction(ParaOrder, Information);

		ReleaseElementFunction(EmptyElement, Information);

		SolutionLanguageNodeOrderInsideLinkToDataFunction(GetEleOrder(GetEleOrder(Range, 0), SL_FirstMap), Information);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) &= Information;
		PutIntentionalityObjectFunction(ParaOrder, StreamObject);

		ZeroElementFunction(EmptyElement, StreamObject);

		ReleaseElementFunction(EmptyElement, ActiveSuperIndex);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSDI;
		UIntToSuperIndexFunction(UIntElement, ActiveSuperIndex);
		GetEleOrder(ParaOrder, 0) |= ActiveSuperIndex;
		GetEleOrder(ParaOrder, 1) |= MapObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= MapObject;
		ReadIntentionalityObjectFunction(ParaOrder, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= ReadSuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, StreamObject);

		ZeroElementFunction(EmptyElement, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
		GetEleOrder(ParaOrder, 1) |= StreamObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= StreamObject;
		GetIntentionalityObjectFunction(ParaOrder, Information);

		ReleaseElementFunction(EmptyElement, Information);

		SolutionLanguageNodeOrderDomainParameterToDataFunction(GetEleOrder(GetEleOrder(Range, 0), SL_FirstMap), Information);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) &= Information;
		PutIntentionalityObjectFunction(ParaOrder, StreamObject);

		ZeroElementFunction(EmptyElement, StreamObject);

		ZeroElementFunction(EmptyElement, MapObject);

		ReleaseElementFunction(EmptyElement, ActiveSuperIndex);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SARQAFM;
		UIntToSuperIndexFunction(UIntElement, ActiveSuperIndex);
		GetEleOrder(ParaOrder, 0) |= ActiveSuperIndex;
		GetEleOrder(ParaOrder, 1) |= SolutionObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= SolutionObject;
		ReadIntentionalityObjectFunction(ParaOrder, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= ReadSuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, MapObject);

		ZeroElementFunction(EmptyElement, ReadSuperIndex);

		ReleaseElementFunction(EmptyElement, ActiveSuperIndex);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSMI;
		UIntToSuperIndexFunction(UIntElement, ActiveSuperIndex);
		GetEleOrder(ParaOrder, 0) |= ActiveSuperIndex;
		GetEleOrder(ParaOrder, 1) |= MapObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= MapObject;
		ReadIntentionalityObjectFunction(ParaOrder, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= ReadSuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, StreamObject);

		ZeroElementFunction(EmptyElement, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
		GetEleOrder(ParaOrder, 1) |= StreamObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= StreamObject;
		GetIntentionalityObjectFunction(ParaOrder, Information);

		ReleaseElementFunction(EmptyElement, Information);

		SolutionLanguageNodeOrderMapInformationToDataFunction(GetEleOrder(GetEleOrder(Range, 0), SL_SecoundMap), Information);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) &= Information;
		PutIntentionalityObjectFunction(ParaOrder, StreamObject);

		ZeroElementFunction(EmptyElement, StreamObject);

		ReleaseElementFunction(EmptyElement, ActiveSuperIndex);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSNSI;
		UIntToSuperIndexFunction(UIntElement, ActiveSuperIndex);
		GetEleOrder(ParaOrder, 0) |= ActiveSuperIndex;
		GetEleOrder(ParaOrder, 1) |= MapObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= MapObject;
		ReadIntentionalityObjectFunction(ParaOrder, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= ReadSuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, StreamObject);

		ZeroElementFunction(EmptyElement, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
		GetEleOrder(ParaOrder, 1) |= StreamObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= StreamObject;
		GetIntentionalityObjectFunction(ParaOrder, Information);

		ReleaseElementFunction(EmptyElement, Information);

		SolutionLanguageNodeOrderStateToDataFunction(GetEleOrder(GetEleOrder(Range, 0), SL_SecoundMap), Information);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) &= Information;
		PutIntentionalityObjectFunction(ParaOrder, StreamObject);

		ZeroElementFunction(EmptyElement, StreamObject);

		ReleaseElementFunction(EmptyElement, ActiveSuperIndex);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSILI;
		UIntToSuperIndexFunction(UIntElement, ActiveSuperIndex);
		GetEleOrder(ParaOrder, 0) |= ActiveSuperIndex;
		GetEleOrder(ParaOrder, 1) |= MapObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= MapObject;
		ReadIntentionalityObjectFunction(ParaOrder, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= ReadSuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, StreamObject);

		GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
		GetEleOrder(ParaOrder, 1) |= StreamObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= StreamObject;
		GetIntentionalityObjectFunction(ParaOrder, Information);

		ReleaseElementFunction(EmptyElement, Information);

		SolutionLanguageNodeOrderInsideLinkToDataFunction(GetEleOrder(GetEleOrder(Range, 0), SL_SecoundMap), Information);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) &= Information;
		PutIntentionalityObjectFunction(ParaOrder, StreamObject);

		ZeroElementFunction(EmptyElement, StreamObject);

		ReleaseElementFunction(EmptyElement, ActiveSuperIndex);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSDI;
		UIntToSuperIndexFunction(UIntElement, ActiveSuperIndex);
		GetEleOrder(ParaOrder, 0) |= ActiveSuperIndex;
		GetEleOrder(ParaOrder, 1) |= MapObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= MapObject;
		ReadIntentionalityObjectFunction(ParaOrder, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= ReadSuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, StreamObject);

		ZeroElementFunction(EmptyElement, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
		GetEleOrder(ParaOrder, 1) |= StreamObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= StreamObject;
		GetIntentionalityObjectFunction(ParaOrder, Information);

		ReleaseElementFunction(EmptyElement, Information);

		SolutionLanguageNodeOrderDomainParameterToDataFunction(GetEleOrder(GetEleOrder(Range, 0), SL_SecoundMap), Information);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) &= Information;
		PutIntentionalityObjectFunction(ParaOrder, StreamObject);

		ZeroElementFunction(EmptyElement, StreamObject);

		ReleaseElementFunction(EmptyElement, ActiveSuperIndex);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SBRPI;
		UIntToSuperIndexFunction(UIntElement, ActiveSuperIndex);

		GetEleOrder(ParaOrder, 0) |= ActiveSuperIndex;
		GetEleOrder(ParaOrder, 1) |= SolutionObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= SolutionObject;
		ReadIntentionalityObjectFunction(ParaOrder, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= ReadSuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, StreamObject);

		ZeroElementFunction(EmptyElement, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
		GetEleOrder(ParaOrder, 1) |= StreamObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= StreamObject;
		GetIntentionalityObjectFunction(ParaOrder, Information);

		ReleaseElementFunction(EmptyElement, Information);

		SolutionLanguageParameterDictionariesToDataFunction(GetEleOrder(GetEleOrder(Range, 0), SL_FirstMapParameter), Information);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) &= Information;
		PutIntentionalityObjectFunction(ParaOrder, StreamObject);

		ZeroElementFunction(EmptyElement, StreamObject);

		ReleaseElementFunction(EmptyElement, ActiveSuperIndex);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SARPI;
		UIntToSuperIndexFunction(UIntElement, ActiveSuperIndex);

		GetEleOrder(ParaOrder, 0) |= ActiveSuperIndex;
		GetEleOrder(ParaOrder, 1) |= SolutionObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= SolutionObject;
		ReadIntentionalityObjectFunction(ParaOrder, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;;
		GetEleOrder(ParaOrder, 1) |= ReadSuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, StreamObject);

		ZeroElementFunction(EmptyElement, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
		GetEleOrder(ParaOrder, 1) |= StreamObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= StreamObject;
		GetIntentionalityObjectFunction(ParaOrder, Information);

		ReleaseElementFunction(EmptyElement, Information);

		SolutionLanguageParameterDictionariesToDataFunction(GetEleOrder(GetEleOrder(Range, 0), SL_SecoundMapParameter), Information);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) &= Information;
		PutIntentionalityObjectFunction(ParaOrder, StreamObject);

		ZeroElementFunction(EmptyElement, StreamObject);

		ReleaseElementFunction(EmptyElement, ActiveSuperIndex);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SLIPI;
		UIntToSuperIndexFunction(UIntElement, ActiveSuperIndex);

		GetEleOrder(ParaOrder, 0) |= ActiveSuperIndex;
		GetEleOrder(ParaOrder, 1) |= SolutionObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= SolutionObject;
		ReadIntentionalityObjectFunction(ParaOrder, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= ReadSuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, StreamObject);

		ZeroElementFunction(EmptyElement, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
		GetEleOrder(ParaOrder, 1) |= StreamObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= StreamObject;
		GetIntentionalityObjectFunction(ParaOrder, Information);

		ReleaseElementFunction(EmptyElement, Information);

		LoginOutInformationDictionariesConstructInformationFunction(GetEleOrder(GetEleOrder(Range, 0), SL_LoginInformation), Information);
		
		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) &= Information;
		PutIntentionalityObjectFunction(ParaOrder, StreamObject);

		ZeroElementFunction(EmptyElement, StreamObject);

		ReleaseElementFunction(EmptyElement, ActiveSuperIndex);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SLOPI;
		UIntToSuperIndexFunction(UIntElement, ActiveSuperIndex);

		GetEleOrder(ParaOrder, 0) |= ActiveSuperIndex;
		GetEleOrder(ParaOrder, 1) |= SolutionObject;
		SelectIntentionalityObjectFunction(EmptyElement, SolutionObject);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= SolutionObject;
		ReadIntentionalityObjectFunction(EmptyElement, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= ReadSuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, StreamObject);

		ZeroElementFunction(EmptyElement, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
		GetEleOrder(ParaOrder, 1) |= StreamObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= StreamObject;
		GetIntentionalityObjectFunction(ParaOrder, Information);

		ReleaseElementFunction(EmptyElement, Information);

		LoginOutInformationDictionariesConstructInformationFunction(GetEleOrder(GetEleOrder(Range, 0), SL_LogoutInformation), Information);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) &= Information;
		PutIntentionalityObjectFunction(ParaOrder, StreamObject);

		ZeroElementFunction(EmptyElement, StreamObject);

		ReleaseElementFunction(EmptyElement, ActiveSuperIndex);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SBRCI;
		UIntToSuperIndexFunction(UIntElement, ActiveSuperIndex);

		GetEleOrder(ParaOrder, 0) |= ActiveSuperIndex;
		GetEleOrder(ParaOrder, 1) |= SolutionObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= SolutionObject;
		ReadIntentionalityObjectFunction(ParaOrder, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= ReadSuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, StreamObject);

		ZeroElementFunction(EmptyElement, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
		GetEleOrder(ParaOrder, 1) |= StreamObject;
		SelectIntentionalityObjectFunction(ParaOrder, Information);

		ReleaseElementFunction(EmptyElement, Information);

		SolutionLanguageExplainManagerConstructContextDictionariesFunction(GetEleOrder(GetEleOrder(Range, 0), SL_FMPContext), Information);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) &= Information;
		PutIntentionalityObjectFunction(ParaOrder, StreamObject);

		ZeroElementFunction(EmptyElement, StreamObject);

		ReleaseElementFunction(EmptyElement, ActiveSuperIndex);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SARCI;
		UIntToSuperIndexFunction(UIntElement, ActiveSuperIndex);

		GetEleOrder(ParaOrder, 0) |= ActiveSuperIndex;
		GetEleOrder(ParaOrder, 1) |= SolutionObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= SolutionObject;
		ReadIntentionalityObjectFunction(ParaOrder, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= ReadSuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, StreamObject);

		ZeroElementFunction(EmptyElement, ReadSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
		GetEleOrder(ParaOrder, 1) |= StreamObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= StreamObject;
		GetIntentionalityObjectFunction(ParaOrder, Information);

		ReleaseElementFunction(EmptyElement, Information);

		SolutionLanguageExplainManagerConstructContextDictionariesFunction(GetEleOrder(GetEleOrder(Range, 0), SL_SMPContext), Information);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) &= Information;
		PutIntentionalityObjectFunction(ParaOrder, StreamObject);

		ZeroElementFunction(EmptyElement, StreamObject);

		ZeroElementFunction(EmptyElement, SolutionObject);

		ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);

		return true;
	}

	Map SolutionLanguageCMDUpdateSolutionMain(&ElementOrderSet, &OrderedPairSet, SolutionLanguageCMDUpdateSolutionMainFunction);

	bool SolutionKRSCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here is list about Solution KRS CMD.\n";

		std::cout << "1. Solution Manager.\n";

		std::cout << "2. Single Solution KRS Test.\n";

		std::cout << "3. Return.\n";

		return true;
	}

	Map SolutionKRSCMDMainPrintf(&NullElementSet, &NullElementSet, SolutionKRSCMDMainPrintfFunction);

	bool SolutionKRSCMDMainFunction(Element& Domain, Element& Range)
	{
		unsigned int SwitchIndex;

		bool WhileState;
		WhileState = true;

		while (1) {
			SolutionKRSCMDMainPrintfFunction(EmptyElement, EmptyElement);

			std::cin >> SwitchIndex;

			switch (SwitchIndex) {
			case 2:
				SolutionKRSCMDZeroSolutionTestMainFunction(Domain, EmptyElement);
				break;
			default:
				WhileState = false;
				break;
			}
		}

		return true;
	}

	Map SolutionKRSCMDMain(&ElementOrderSet, &NullElementSet, SolutionKRSCMDMainFunction);

	bool SolutionManagerCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here is list about Solution KRS Manager CMD.\n";

		std::cout << "1. Solution Dictionaries Manager.\n";

		std::cout << "2. Return.\n";

		return true;
	}

	Map SolutionManagerCMDMainPrintf(&NullElementSet, &NullElementSet, SolutionManagerCMDMainPrintfFunction);

	bool SolutionManagerCMDMainFunction(Element& Domain, Element& Range)
	{
		bool WhileState = true;

		unsigned int SwitchUInt;

		while (WhileState) {
			SolutionManagerCMDMainPrintfFunction(EmptyElement, EmptyElement);

			std::cin >> SwitchUInt;

			switch (SwitchUInt) {
			case 1:
				SolutionDictionariesManagerCMDMainFunction(Domain, EmptyElement);
				break;
			default:
				WhileState = false;
				break;
			}
		}

		return true;
	}

	Map SolutionManagerCMDMain(&ElementOrderSet, &NullElementSet, SolutionManagerCMDMainFunction);

	bool SolutionDictionariesManagerExistFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Solution Dictionary Manager Already Exists.\n";

		getchar();

		return true;
	}

	Map SolutionDictionariesManagerExist(&NullElementSet, &NullElementSet, SolutionDictionariesManagerExistFunction);

	bool NewSolutionDictionariesManagerCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionDictionariesManager_Struct;

		if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), SDM_Parameter), SDM_PageSize)) != 0 ||
			!NullElementSetTest(GetEleOrder(Range, 1), NullElementSet)) {
			SolutionDictionariesManagerExistFunction(EmptyElement, EmptyElement);
			return true;
		}

		Element AimIntentionality;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element SuperIndexElement;
		Element StreamElement;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		IntentionalityCMDRecursionLoginFunction(Domain, GetEleOrder(Range, 1));

		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), SDM_Parameter), SDM_PageSize)) = 64;
		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), SDM_Parameter), SDM_End)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), SDM_Parameter), SDM_ExpandSize)) = 3;
		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), SDM_Parameter), SDM_RetainSize)) = 2;
		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), SDM_Parameter), SDM_EmptyNumber)) = 0;

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ShowStream;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);
		AddIntentionalityObjectFunction(SuperIndexElement, AimIntentionality);

		GetEleOrder(ParaPair, 0) |= SuperIndexElement;
		GetEleOrder(ParaPair, 1) |= AimIntentionality;
		SelectIntentionalityObjectFunction(ParaPair, UIntElement);

		IntentionalitySingleManageCMDReconstructStreamFunction(UIntElement, AimIntentionality);

		ReleaseElementFunction(EmptyElement, SuperIndexElement);

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::SDMI;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);
		AddIntentionalityObjectFunction(SuperIndexElement, AimIntentionality);

		GetEleOrder(ParaPair, 0) |= SuperIndexElement;
		GetEleOrder(ParaPair, 1) |= AimIntentionality;
		SelectIntentionalityObjectFunction(ParaPair, UIntElement);

		

		return true;
	}

	Map NewSolutionDictionariesManagerCMDMain(&ElementOrderSet, &OrderedPairSet, &NewSolutionDictionariesManagerCMDMainFunction);

	bool LoadSolutionDictionariesManagerCMDMainFunction(Element& Domain, Element& Range)
	{
		return true;
	}

	Map LoadSolutionDictionariesManagerCMDMain(&ElementOrderSet, &SolutionDictionariesManager, LoadSolutionDictionariesManagerCMDMainFunction);

	bool SolutionDictionariesManagerCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here is list about Solution Dictionaries Manager CMD.\n";

		std::cout << "1. New Solution Dictionaries Manager.\n";

		std::cout << "2. Load  Solution Dictionaries Manager.\n";

		std::cout << "3. Show Solution Dictionaries Manager.\n";

		std::cout << "4. New Solution Dictionaries.\n";

		std::cout << "5. Login Solution Dictionaries.\n";

		std::cout << "6. Logout Solution Dictionaries.\n";

		std::cout << "7. Update Solution Dictionaries Manager.\n";

		std::cout << "8. Return.\n";

		return true;
	}

	Map SolutionDictionariesManagerCMDMainPrintf(&ElementOrderSet, &NullElementSet, SolutionDictionariesManagerCMDMainPrintfFunction);

	bool SolutionDictionariesManagerCMDMainFunction(Element& Domain, Element& Range)
	{
		bool WhileState = true;

		unsigned int SwitchUInt;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element SDMElement;
		NewSolutionDictionariesManagerFunction(EmptyElement, SDMElement);

		Element IntentionalitySuperIndex;

		while (WhileState) {
			SolutionDictionariesManagerCMDMainPrintfFunction(EmptyElement, EmptyElement);

			std::cin >> SwitchUInt;

			switch (SwitchUInt) {
			case 1:
				GetEleOrder(ParaPair, 0) &= SDMElement;
				GetEleOrder(ParaPair, 1) &= IntentionalitySuperIndex;

				NewSolutionDictionariesManagerCMDMainFunction(Domain, ParaPair);

				SDMElement &= GetEleOrder(ParaPair, 0);
				IntentionalitySuperIndex &= GetEleOrder(ParaPair, 1);

				break;
			case 2:
				break;
			case 3:
				break;
			case 4:
				break;
			case 5:
				break;
			case 6:
				break;
			case 7:
				break;
			case 8:
				break;
			default:
				WhileState = false;
				break;
			}
		}

		ReleaseSolutionDictionariesManagerFunction(EmptyElement, SDMElement);

		return true;
	}

	Map SolutionDictionariesManagerCMDMain(&ElementOrderSet, &NullElementSet, SolutionDictionariesManagerCMDMainFunction);

	bool SolutionKRSCMDZeroSolutionTestMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Entry The Solution Super Index.\n";

		std::cout << "Entry A UInt:\t";

		return true;
	}

	Map SolutionKRSCMDZeroSolutionTestMainPrintf(&NullElementSet, &NullElementSet, SolutionKRSCMDZeroSolutionTestMainFunction);

	bool SolutionKRSCMDZeroSolutionTestMainFunction(Element& Domain, Element& Range)
	{
		return true;
	}

	Map SolutionKRSCMDZeroSolutionTestMain(&ElementOrderSet, &NullElementSet, SolutionKRSCMDZeroSolutionTestMainFunction);

	bool SolutionDictionariesCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here is the list of Solution Dictionaries for CMD.\n";

		std::cout << "1. Solution Dictionaries Manage CMD.\n";

		std::cout << "2. Solution Dictionaries CMD.\n";

		std::cout << "2. Return.\n";

		return true;
	}

	Map SolutionDictionariesCMDMainPrintf(&NullElementSet, &NullElementSet, SolutionDictionariesCMDMainPrintfFunction);

	bool SolutionDictionariesCMDMainFunction(Element& Domain, Element& Range)
	{
		unsigned int SwitchUInt;

		bool WhileState = true;

		while(WhileState){

			SolutionDictionariesCMDMainPrintfFunction(EmptyElement, EmptyElement);

			std::cin >> SwitchUInt;

			switch (SwitchUInt) {
			case 1:
				SolutionDictionariesManagerCMDMainFunction(Domain, EmptyElement);
				break;
			default:
				WhileState = false;
				break;
			}

		}

		return true;
	}

	Map SolutionExecuteCMDMain(&ElementOrderSet, &NullElementSet, SolutionDictionariesCMDMainFunction);
}