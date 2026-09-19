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

		std::cout << "3. Solution Single Manage.\n";

		std::cout << "4. Return.\n";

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
				break;

			case 3:
				SolutionSingleCMDMainFunction(Domain, EmptyElement);
				break;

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

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRSSuperIndex;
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

				ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SRBPI;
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

				ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SRAPI;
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

				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SRACI;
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

				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SRBCI;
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

		std::cout << "Super Index Intentionality Is Illegal.\n";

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

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRSSuperIndex;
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
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SRBPI;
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
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SRAPI;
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
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SRBCI;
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

		ReleaseElementFunction(EmptyElement, ActiveSuperIndex);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SRACI;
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

		ZeroElementFunction(EmptyElement, SolutionObject);

		ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);

		return true;
	}

	Map SolutionLanguageCMDUpdateSolutionMain(&ElementOrderSet, &OrderedPairSet, SolutionLanguageCMDUpdateSolutionMainFunction);

	bool SolutionDictionariesManagerExistFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Solution Dictionary Manager Already Exists.\n";

		getchar();
		getchar();

		return true;
	}

	Map SolutionDictionariesManagerExist(&NullElementSet, &NullElementSet, SolutionDictionariesManagerExistFunction);

	bool SolutionDictionariesManagerNotExistFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Solution Dictionaries Manager Not Exist.\n";

		getchar();
		getchar();

		return true;
	}

	Map SolutionDictionariesManagerNotExist(&NullElementSet, &NullElementSet, SolutionDictionariesManagerNotExistFunction);

	bool NewSolutionDictionariesManagerCMDMainSuccessPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		SuperIndexToUIntFunction(Domain, UIntElement);

		std::cout << "Login Super Index: " << GetUIntElement(UIntElement) << std::endl;

		getchar();

		return true;
	}

	Map NewSolutionDictionariesManagerCMDMainSuccessPrintf(&SuperIndexSet, &NullElementSet, NewSolutionDictionariesManagerCMDMainSuccessPrintfFunction);

	bool NewSolutionDictionariesManagerCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionDictionariesManager_Struct;

		if (!NullElementSetTest(GetEleOrder(Range, 1), NullElementSet)) {
			SolutionDictionariesManagerExistFunction(EmptyElement, EmptyElement);
			return true;
		}

		Element AimIntentionality;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element SuperIndexElement;
		Element StreamElement;

		Element Address;
		NewUIntElementFunction(EmptyElement, Address);

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);
		Element SubEESSuperIndex;

		Element CoreKRSSuperIndex;

		IntentionalityCMDRecursionLoginFunction(Domain, GetEleOrder(Range, 1));

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 1);
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, AimIntentionality);

		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), SDM_Parameter), SDM_PageSize)) = 64;
		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), SDM_Parameter), SDM_End)) = 0;
		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), SDM_Parameter), SDM_ExpandSize)) = 3;
		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), SDM_Parameter), SDM_RetainSize)) = 2;
		GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), SDM_Parameter), SDM_EmptyNumber)) = 0;

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);
		AddIntentionalityObjectFunction(SuperIndexElement, AimIntentionality);

		GetEleOrder(ParaPair, 0) |= SuperIndexElement;
		GetEleOrder(ParaPair, 1) |= AimIntentionality;
		SelectIntentionalityObjectFunction(ParaPair, UIntElement);

		IntentionalitySingleManageCMDReconstructStreamFunction(UIntElement, AimIntentionality);

		ReleaseElementFunction(EmptyElement, SuperIndexElement);

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);
		AddIntentionalityObjectFunction(SuperIndexElement, AimIntentionality);

		GetEleOrder(ParaPair, 0) |= SuperIndexElement;
		GetEleOrder(ParaPair, 1) |= AimIntentionality;
		SelectIntentionalityObjectFunction(ParaPair, Address);

		ReleaseElementFunction(EmptyElement, SuperIndexElement);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SDMS;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaPair, 0) |= Address;
		GetEleOrder(ParaPair, 1) &= SuperIndexElement;
		PutIntentionalityObjectFunction(ParaPair, AimIntentionality);

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);
		AddIntentionalityObjectFunction(SuperIndexElement, AimIntentionality);

		GetEleOrder(ParaPair, 0) |= SuperIndexElement;
		GetEleOrder(ParaPair, 1) |= AimIntentionality;
		SelectIntentionalityObjectFunction(ParaPair, UIntElement);

		SolutionDictionariesManagerToDataFunction(GetEleOrder(Range, 0), StreamElement);

		GetEleOrder(ParaPair, 0) |= UIntElement;
		GetEleOrder(ParaPair, 1) &= StreamElement;
		PutIntentionalityObjectFunction(ParaPair, AimIntentionality);

		GetUIntElement(UIntElement) = 0;
		UIntToSuperIndexFunction(UIntElement, SubEESSuperIndex);

		ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);
		ZeroElementFunction(EmptyElement, AimIntentionality);

		return true;
	}

	Map NewSolutionDictionariesManagerCMDMain(&ElementOrderSet, &OrderedPairSet, &NewSolutionDictionariesManagerCMDMainFunction);

	bool LoadSolutionDictionariesManagerCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Entry Super Index: ";

		return true;
	}

	Map LoadSolutionDictionariesManagerCMDMainPrintf(&NullElementSet, &NullElementSet, LoadSolutionDictionariesManagerCMDMainPrintfFunction);

	bool LoadSolutionDictionariesManagerCMDOutPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Intentionality Element Not Found.\n";

		getchar();

		return true;
	}

	Map LoadSolutionDictionariesManagerCMDOutPrintf(&NullElementSet, &NullElementSet, LoadSolutionDictionariesManagerCMDOutPrintfFunction);

	bool LoadSolutionDictionariesManagerCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionDictionariesManager_Struct;

		if (!NullElementSetTest(GetEleOrder(Range, 1), NullElementSet)) {
			SolutionDictionariesManagerExistFunction(EmptyElement, EmptyElement);
			return true;
		}

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element SubEESSuperIndex;
		Element CoreKRSSuperIndex;
		Element SuperIndexElement;

		Element SuperIndexElement1;
		Element SuperIndexElement2;

		Element IntentionalityManager;
		Element IntentionalityElement;

		Element StreamElement;

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);

		LoadSolutionDictionariesManagerCMDMainPrintfFunction(EmptyElement, EmptyElement);

		std::cin >> GetUIntElement(UIntElement);

		UIntToSuperIndexFunction(UIntElement, GetEleOrder(Range, 1));

		GetUIntElement(UIntElement) = SubEES_8Bit_Code::System_SuperIndex;
		UIntToSuperIndexFunction(UIntElement, SubEESSuperIndex);

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_IntentionalityAllotor;

		GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityManager);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Range, 1);
		GetEleOrder(ParaPair, 1) |= IntentionalityManager;
		OutTestIntentionalitySuperIndexManagerFunction(ParaPair, BoolElement);

		if (GetBoolElement(BoolElement)) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 1));
			LoadSolutionDictionariesManagerCMDOutPrintfFunction(EmptyElement, EmptyElement);

			return true;
		}

		ZeroElementFunction(EmptyElement, IntentionalityManager);

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRSSuperIndex;

		GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, CoreKRSSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 1);
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaPair, 0) |= SuperIndexElement;
		GetEleOrder(ParaPair, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaPair, UIntElement);

		GetEleOrder(ParaPair, 0) |= UIntElement;
		GetEleOrder(ParaPair, 1) |= IntentionalityElement;
		ReadIntentionalityObjectFunction(ParaPair, SuperIndexElement1);

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SDMS;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement2);

		GetEleOrder(ParaPair, 0) |= SuperIndexElement1;
		GetEleOrder(ParaPair, 1) |= SuperIndexElement2;
		ElementEqualFunction(ParaPair, BoolElement);

		if (GetBoolElement(BoolElement) == false) {
			std::cout << "Belong Set Mismatch.\n";

			getchar();
			getchar();

			ZeroElementFunction(EmptyElement, SuperIndexElement1);
			ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);
			ZeroElementFunction(EmptyElement, IntentionalityElement);
		}

		ZeroElementFunction(EmptyElement, SuperIndexElement1);

		ReleaseElementFunction(EmptyElement, SuperIndexElement);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaPair, 0) |= SuperIndexElement;
		GetEleOrder(ParaPair, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaPair, UIntElement);

		GetEleOrder(ParaPair, 0) |= UIntElement;
		GetEleOrder(ParaPair, 1) |= IntentionalityElement;
		ReadIntentionalityObjectFunction(ParaPair, StreamElement);

		DataToSolutionDictionariesManagerFunction(StreamElement, GetEleOrder(Range, 0));

		ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);
		ZeroElementFunction(EmptyElement, IntentionalityElement);
		ZeroElementFunction(EmptyElement, StreamElement);

		return true;
	}

	Map LoadSolutionDictionariesManagerCMDMain(&ElementOrderSet, &OrderedPairSet, LoadSolutionDictionariesManagerCMDMainFunction);

	bool ShowSolutionDictionariesManagerCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionDictionariesManager_Struct;

		if (NullElementSetTest(GetEleOrder(Range, 1), NullElementSet)) {
			SolutionDictionariesManagerNotExistFunction(EmptyElement, EmptyElement);
			return true;
		}

		getchar();
		
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);

		Element SubEESSuperIndex;
		Element CoreKRSSuperIndex;
		Element SuperIndexElement;

		Element StreamElement1;
		Element StreamElement2;

		Element IntentionalityElement;

		GetUIntElement(UIntElement) = SubEES_8Bit_Code::System_SuperIndex;
		UIntToSuperIndexFunction(UIntElement, SubEESSuperIndex);

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRSSuperIndex;

		GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, CoreKRSSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 1);
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			StreamElement1 |= EmptyElement;
		}
		else {
			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			ReadIntentionalityObjectFunction(ParaOrder, StreamElement1);
		}

		ZeroElementFunction(EmptyElement, IntentionalityElement);

		unsigned int midI, midJ;

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), SDM_Parameter), SDM_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), SDM_Parameter), SDM_PageSize));
		unsigned int EmptyNumber = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), SDM_Parameter), SDM_EmptyNumber));

		system("cls");

		std::cout << "Manager Show: " << StreamElement1.KeySpace << " 0/" << End - EmptyNumber << std::endl;

		for (midI = 0, midJ = 0; midI < End; midI++, midJ++) {

			if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Range, 0), SDM_Order), midI / PageSize), (midI % PageSize) * SDM_OrderSize + SDM_SuperIndex), NullElementSet)) {
				continue;
			}

			SuperIndexToUIntFunction(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Range, 0), SDM_Order), midI / PageSize), (midI % PageSize) * SDM_OrderSize + SDM_SuperIndex),
				UIntElement);
			std::cout << "Super Index: " << GetUIntElement(UIntElement) << " Show: ";

			GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Range, 0), SDM_Order), midI / PageSize), (midI % PageSize) * SDM_OrderSize + SDM_SuperIndex);
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			if (GetUIntElement(UIntElement) == UINT_MAX) {
				std::cout << "The Intentionality Object didn't have Show Stream Intentionality.";
			}
			else {
				GetEleOrder(ParaOrder, 0) |= UIntElement;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				ReadIntentionalityObjectFunction(ParaOrder, StreamElement2);

				std::cout << StreamElement2.KeySpace;
			}

			std::cout << std::endl;

			ZeroElementFunction(EmptyElement, IntentionalityElement);
			ZeroElementFunction(EmptyElement, StreamElement2);

			if ((midJ + 1) % PageSize == 0 && (midI + 1) != End) {
				getchar();

				system("cls");

				std::cout << "Manager Show: " << StreamElement1.KeySpace << " " << midI << "/" << End - EmptyNumber << std::endl;
			}
		}

		getchar();

		ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);
		ZeroElementFunction(EmptyElement, StreamElement1);

		return true;
	}

	Map ShowSolutionDictionariesManagerCMDMain(&ElementOrderSet, &OrderedPairSet, ShowSolutionDictionariesManagerCMDMainFunction);

	bool AddSolutionDictionariesManagerCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionDictionariesManager_Struct;

		if (NullElementSetTest(GetEleOrder(Range, 1), NullElementSet)) {
			SolutionDictionariesManagerNotExistFunction(EmptyElement, EmptyElement);
			return true;
		}

		system("cls");

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element Address;
		NewUIntElementFunction(EmptyElement, Address);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element SubEESSuperIndex;
		Element CoreKRSSuperIndex;
		Element SuperIndexElement;

		Element SolutionDictionaries;

		Element IntentionalityElement;

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);

		Element SolutionDictionariesElement;
		NewSolutionInformationDictionariesFunction(EmptyElement, SolutionDictionariesElement);

		Element StreamElement;

		IntentionalityCMDRecursionLoginFunction(Domain, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
		GetEleOrder(ParaOrder, 1) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		IntentionalitySingleManageCMDReconstructStreamFunction(UIntElement, IntentionalityElement);

		ReleaseElementFunction(EmptyElement, SuperIndexElement);

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaOrder, Address);

		ReleaseElementFunction(EmptyElement, SuperIndexElement);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SDS;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= Address;
		GetEleOrder(ParaOrder, 1) &= SuperIndexElement;
		PutIntentionalityObjectFunction(ParaOrder, IntentionalityElement);

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		SolutionInformationDictionariesToDataFunction(SolutionDictionariesElement, StreamElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) &= StreamElement;
		PutIntentionalityObjectFunction(ParaOrder, IntentionalityElement);

		ReleaseElementFunction(EmptyElement, SuperIndexElement);

		ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);
		ZeroElementFunction(EmptyElement, IntentionalityElement);

		LoginSolutionDictionariesManagerFunction(SuperIndexElement, GetEleOrder(Range, 0));

		ReleaseSolutionInformationDictionariesFunction(EmptyElement, SolutionDictionariesElement);

		return true;
	}

	Map AddSolutionDictionariesManagerCMDMain(&ElementOrderSet, &OrderedPairSet, AddSolutionDictionariesManagerCMDMainFunction);

	bool LoginSolutionDictionariesManagerCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Entry Super Index: ";

		return true;
	}
	
	Map LoginSolutionDictionariesManagerCMDMainPrintf(&NullElementSet, &NullElementSet, LoginSolutionDictionariesManagerCMDMainPrintfFunction);

	bool LoginSolutionDictionariesManagerCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionDictionariesManager_Struct;

		if (NullElementSetTest(GetEleOrder(Range, 1), NullElementSet)) {
			SolutionDictionariesManagerNotExistFunction(EmptyElement, EmptyElement);
			return true;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element SubEESSuperIndex;

		Element SuperIndexElement;
		Element IntentionalitySuperIndex;

		Element SuperIndexElement1;
		Element SuperIndexElement2;
		
		Element CoreKRSSuperIndex;
		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);

		Element IntentionalityElement;
		Element IntentionalityManager;

		LoginSolutionDictionariesManagerCMDMainPrintfFunction(EmptyElement, EmptyElement);

		std::cin >> GetUIntElement(UIntElement);
		UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

		GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 0);
		SelectSolutionDictionariesManagerFunction(ParaOrder, UIntElement);

		if (GetUIntElement(UIntElement) != UINT_MAX) {
			std::cout << "Solution Dictionaries Exist.\n";

			getchar();
			getchar();

			return true;
		}

		GetUIntElement(UIntElement) = SubEES_8Bit_Code::System_SuperIndex;
		UIntToSuperIndexFunction(UIntElement, SubEESSuperIndex);
		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_IntentionalityAllotor;

		GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityManager);

		GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
		GetEleOrder(ParaOrder, 1) |= IntentionalityManager;
		OutTestIntentionalitySuperIndexManagerFunction(ParaOrder, BoolElement);

		ZeroElementFunction(EmptyElement, IntentionalityManager);

		if (GetBoolElement(BoolElement)) {
			std::cout << "Intentionality Element Not Found.\n";

			getchar();
			getchar();
			
			return true;
		}

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRSSuperIndex;

		GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, CoreKRSSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
		ReadIntentionalityObjectFunction(ParaOrder, SuperIndexElement1);

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SDS;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement2);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement1;
		GetEleOrder(ParaOrder, 1) |= SuperIndexElement2;
		ElementEqualFunction(ParaOrder, BoolElement);

		ZeroElementFunction(EmptyElement, SuperIndexElement1);

		if (GetBoolElement(BoolElement) == false) {
			std::cout << "Belong Set Mismatch.\n";

			getchar();
			getchar();

			ZeroElementFunction(EmptyElement, IntentionalityElement);
			ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);

			return true;
		}

		LoginSolutionDictionariesManagerFunction(IntentionalitySuperIndex, GetEleOrder(Range, 0));

		ZeroElementFunction(EmptyElement, IntentionalityElement);
		ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);

		return true;
	}

	Map LoginSolutionDictionariesManagerCMDMain(&ElementOrderSet, &OrderedPairSet, LoginSolutionDictionariesManagerCMDMainFunction);

	bool LogoutSolutionDictionariesManagerCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionDictionariesManager_Struct;

		if (NullElementSetTest(GetEleOrder(Range, 1), NullElementSet)) {
			SolutionDictionariesManagerNotExistFunction(EmptyElement, EmptyElement);
			return true;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(UIntElement, ParaPair);

		Element SuperIndexElement;

		system("cls");

		std::cout << "Put Logout Intentionality Super Index: ";

		std::cin >> GetUIntElement(UIntElement);

		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaPair, 0) |= SuperIndexElement;
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, 0);
		SelectSolutionDictionariesManagerFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			std::cout << "Intentionality Super Index Not Exist.\n";

			getchar();
			getchar();

			return true;
		}

		LogoutSolutionDictionariesManagerFunction(SuperIndexElement, GetEleOrder(Range, 0));

		return true;
	}

	Map LogoutSolutionDictionariesManagerCMDMain(&ElementOrderSet, &OrderedPairSet, LogoutSolutionDictionariesManagerCMDMainFunction);

	bool UpdateSolutionDictionariesManagerCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionDictionariesManager_Struct;

		if (NullElementSetTest(GetEleOrder(Range, 1), NullElementSet)) {
			SolutionDictionariesManagerNotExistFunction(EmptyElement, EmptyElement);
			return true;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element StreamElement;
		Element SuperIndexElement;

		SortSolutionDictionariesManagerFunction(EmptyElement, GetEleOrder(Range, 0));

		DefragmentSolutionDictionariesManagerFunction(EmptyElement, GetEleOrder(Range, 0));

		RetainSolutionDictionariesManagerFunction(EmptyElement, GetEleOrder(Range, 0));

		SolutionDictionariesManagerToDataFunction(GetEleOrder(Range, 0), StreamElement);

		Element SubEESSuperIndex;
		Element CoreKRSSuperIndex;

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);

		Element IntentionalityElement;
		Element ZeroElement;

		GetUIntElement(UIntElement) = SubEES_8Bit_Code::System_SuperIndex;
		UIntToSuperIndexFunction(UIntElement, SubEESSuperIndex);

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRSSuperIndex;

		GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, CoreKRSSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 1);
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		GetElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		GetIntentionalityObjectFunction(ParaOrder, ZeroElement);

		ReleaseElementFunction(EmptyElement, ZeroElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) &= StreamElement;
		PutIntentionalityObjectFunction(ParaOrder, IntentionalityElement);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 1);
		GetEleOrder(ParaOrder, 2) &= IntentionalityElement;
		PutElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Domain, Environment::EES));

		ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);

		return true;
	}

	bool SolutionDictionariesManagerCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here is list about Solution Dictionaries Manager CMD.\n";

		std::cout << "1. New Solution Dictionaries Manager.\n";

		std::cout << "2. Load Solution Dictionaries Manager.\n";

		std::cout << "3. Show Solution Dictionaries Manager.\n";

		std::cout << "4. Add Solution Dictionaries.\n";

		std::cout << "5. Login Solution Dictionaries.\n";

		std::cout << "6. Logout Solution Dictionaries.\n";

		std::cout << "7. Update Solution Dictionaries Manager.\n";

		std::cout << "8. Return.\n";

		return true;
	}

	Map SolutionDictionariesManagerCMDMainPrintf(&ElementOrderSet, &NullElementSet, SolutionDictionariesManagerCMDMainPrintfFunction);

	bool SolutionDictionariesManagerCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionDictionariesManager_Struct;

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
				GetEleOrder(ParaPair, 0) &= SDMElement;
				GetEleOrder(ParaPair, 1) &= IntentionalitySuperIndex;

				LoadSolutionDictionariesManagerCMDMainFunction(Domain, ParaPair);

				SDMElement &= GetEleOrder(ParaPair, 0);
				IntentionalitySuperIndex &= GetEleOrder(ParaPair, 1);

				break;

			case 3:
				GetEleOrder(ParaPair, 0) &= SDMElement;
				GetEleOrder(ParaPair, 1) &= IntentionalitySuperIndex;

				ShowSolutionDictionariesManagerCMDMainFunction(Domain, ParaPair);

				SDMElement &= GetEleOrder(ParaPair, 0);
				IntentionalitySuperIndex &= GetEleOrder(ParaPair, 1);

				break;

			case 4:
				GetEleOrder(ParaPair, 0) &= SDMElement;
				GetEleOrder(ParaPair, 1) &= IntentionalitySuperIndex;
				
				AddSolutionDictionariesManagerCMDMainFunction(Domain, ParaPair);

				SDMElement &= GetEleOrder(ParaPair, 0);
				IntentionalitySuperIndex &= GetEleOrder(ParaPair, 1);

				break;

			case 5:
				GetEleOrder(ParaPair, 0) &= SDMElement;
				GetEleOrder(ParaPair, 1) &= IntentionalitySuperIndex;

				LoginSolutionDictionariesManagerCMDMainFunction(Domain, ParaPair);

				SDMElement &= GetEleOrder(ParaPair, 0);
				IntentionalitySuperIndex &= GetEleOrder(ParaPair, 1);

				break;

			case 6:
				GetEleOrder(ParaPair, 0) &= SDMElement;
				GetEleOrder(ParaPair, 1) &= IntentionalitySuperIndex;

				LogoutSolutionDictionariesManagerCMDMainFunction(Domain, ParaPair);

				SDMElement &= GetEleOrder(ParaPair, 0);
				IntentionalitySuperIndex &= GetEleOrder(ParaPair, 1);

				break;

			case 7:
				GetEleOrder(ParaPair, 0) &= SDMElement;
				GetEleOrder(ParaPair, 1) &= IntentionalitySuperIndex;

				UpdateSolutionDictionariesManagerCMDMainFunction(Domain, ParaPair);

				SDMElement &= GetEleOrder(ParaPair, 0);
				IntentionalitySuperIndex &= GetEleOrder(ParaPair, 1);

				break;

			default:
				WhileState = false;
				break;
			}
		}

		if (!NullElementSetTest(IntentionalitySuperIndex, NullElementSet)) {
			system("cls");

			std::cout << "Update Solution Dictionaries Manager?\n";

			std::cout << "1. Yes.\n";

			std::cout << "2. No.\n";

			std::cin >> SwitchUInt;

			if (SwitchUInt == 1) {
				GetEleOrder(ParaPair, 0) &= SDMElement;
				GetEleOrder(ParaPair, 1) &= IntentionalitySuperIndex;

				UpdateSolutionDictionariesManagerCMDMainFunction(Domain, ParaPair);

				SDMElement &= GetEleOrder(ParaPair, 0);
				IntentionalitySuperIndex &= GetEleOrder(ParaPair, 1);
			}
		}

		ReleaseSolutionDictionariesManagerFunction(EmptyElement, SDMElement);

		return true;
	}

	Map SolutionDictionariesManagerCMDMain(&ElementOrderSet, &NullElementSet, SolutionDictionariesManagerCMDMainFunction);

	bool SolutionDictionariesManagerCMDExistFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Solution Dictionaries Already Exist.\n";

		return true;
	}

	Map SolutionDictionariesManagerCMDExist(&NullElementSet, &NullElementSet, SolutionDictionariesManagerCMDExistFunction);

	bool SolutionDictionariesManagerCMDNotExistFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Solution Dictionaries Not Exist.\n";

		return true;
	}

	Map SolutionDictionariesManagerCMDNotExist(&NullElementSet, &NullElementSet, SolutionDictionariesManagerCMDNotExistFunction);

	bool LoadSolutionSingleDictionariesCMDMainFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, 0), NullElementSet)) {
			SolutionDictionariesManagerCMDNotExistFunction(EmptyElement, EmptyElement);

			getchar();
			getchar();

			return true;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element SuperIndexElement1;
		Element SuperIndexElement2;

		Element SubEESSuperIndex;
		Element CoreKRSSuperIndex;

		Element SuperIndexElement;
		Element IntentionalitySuperIndex;

		Element IntentionalityManager;
		Element IntentionalityElement;

		Element StreamElement;

		system("cls");

		std::cout << "Entry Super Index: ";

		std::cin >> GetUIntElement(UIntElement);

		UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);

		GetUIntElement(UIntElement) = SubEES_8Bit_Code::System_SuperIndex;
		UIntToSuperIndexFunction(UIntElement, SubEESSuperIndex);

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_IntentionalityAllotor;

		GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityManager);

		GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
		GetEleOrder(ParaOrder, 1) |= IntentionalityManager;
		OutTestIntentionalitySuperIndexManagerFunction(ParaOrder, BoolElement);

		if (GetBoolElement(BoolElement)) {
			std::cout << "Intentionality Element Not Found.\n";

			getchar();
			getchar();

			ZeroElementFunction(EmptyElement, IntentionalityManager);

			return true;
		}

		ZeroElementFunction(EmptyElement, IntentionalityManager);

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRSSuperIndex;

		GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, CoreKRSSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		ReadIntentionalityObjectFunction(ParaOrder, SuperIndexElement1);

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SDS;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement2);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement1;
		GetEleOrder(ParaOrder, 1) |= SuperIndexElement2;
		ElementEqualFunction(ParaOrder, BoolElement);

		ZeroElementFunction(EmptyElement, SuperIndexElement1);

		if (GetBoolElement(BoolElement) = false) {
			std::cout << "Belong Set Mismatch.\n";

			getchar();
			getchar();

			ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);
			ZeroElementFunction(EmptyElement, IntentionalityElement);

			return true;
		}

		ReleaseElementFunction(EmptyElement, SuperIndexElement);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		ReadIntentionalityObjectFunction(ParaOrder, StreamElement);

		CopyElementFunction(IntentionalitySuperIndex, GetEleOrder(Range, 0));

		DataConstructSolutionInformationDictionariesFunction(StreamElement, GetEleOrder(Range, 1));

		ZeroElementFunction(EmptyElement, IntentionalityElement);
		ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);
		ZeroElementFunction(EmptyElement, StreamElement);

		return true;
	}

	Map LoadSolutionSingleDictionariesCMDMain(&ElementOrderSet, &ElementOrderSet, LoadSolutionSingleDictionariesCMDMainFunction);

	bool ShowSolutionSingleDictionariesCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationDictionaries_Struct;
		using namespace SolutionInformationManager_Struct;

		if (NullElementSetTest(GetEleOrder(Range, 0), NullElementSet)) {
			SolutionDictionariesManagerCMDNotExistFunction(EmptyElement, EmptyElement);

			getchar();
			getchar();

			return true;
		}

		getchar();

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);

		Element SubEESSuperIndex;
		Element CoreKRSSuperIndex;

		Element IntentionalitySuperIndex;
		Element IntentionalityElement;

		Element SuperIndexElement;

		Element StreamElement1;
		Element StreamElement2;

		unsigned int midI, midJ;

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 1), SID_Parameter), SID_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 1), SID_Parameter), SID_PageSize));
		unsigned int EmptyNumber = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 1), SID_Parameter), SID_EmptyNumber));

		GetUIntElement(UIntElement) = SubEES_8Bit_Code::System_SuperIndex;
		UIntToSuperIndexFunction(UIntElement, SubEESSuperIndex);

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRSSuperIndex;

		GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, CoreKRSSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 0);
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		if (GetUIntElement(UIntElement) != UINT_MAX) {
			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			ReadIntentionalityObjectFunction(ParaOrder, StreamElement1);
		}

		ZeroElementFunction(EmptyElement, IntentionalityElement);

		system("cls");

		std::cout << "Manager Show: " << StreamElement1.KeySpace << " 0/" << End - EmptyNumber << std::endl;

		for (midI = 0, midJ = 0; midI < End; midI++, midJ++) {

			if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Range, 1), SID_Order), midI / PageSize), (midI % PageSize) * SID_OrderSize + SID_Information),
				NullElementSet)) {

				continue;
			}

			SuperIndexToUIntFunction(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Range, 1), SID_Order), midI / PageSize), (midI % PageSize) * SID_OrderSize + SID_Information), SIM_SuperIndex),
				UIntElement);
			std::cout << "Super Index: " << GetUIntElement(UIntElement) << " Show: ";

			GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Range, 1), SID_Order), midI / PageSize), (midI % PageSize) * SID_OrderSize + SID_Information), SIM_SuperIndex);
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			if (GetUIntElement(UIntElement) == UINT_MAX) {
				std::cout << "The Intentionality Object didn't have Show Stream Intentionality.";
			}
			else {
				GetEleOrder(ParaOrder, 0) |= UIntElement;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				ReadIntentionalityObjectFunction(ParaOrder, StreamElement2);

				std::cout << StreamElement2.KeySpace;
			}

			std::cout << std::endl;

			ZeroElementFunction(EmptyElement, IntentionalityElement);
			ZeroElementFunction(EmptyElement, StreamElement2);

			if ((midJ + 1) % PageSize == 0 && (midI + 1) != End) {
				getchar();

				system("cls");

				std::cout << "Dictionaries Show: " << StreamElement1.KeySpace << " " << midI << "/" << End - EmptyNumber << std::endl;
			}
		}

		getchar();

		ZeroElementFunction(EmptyElement, StreamElement1);
		ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);

		return true;
	}

	Map ShowSolutionSingleDictionariesCMDMain(&ElementOrderSet, &ElementOrderSet, ShowSolutionSingleDictionariesCMDMainFunction);

	bool AddSolutionSingleDictionariesCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationDictionaries_Struct;

		if (NullElementSetTest(GetEleOrder(Range, 0), NullElementSet)) {
			SolutionDictionariesManagerCMDNotExistFunction(EmptyElement, EmptyElement);

			getchar();
			getchar();

			return true;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element Address;
		NewUIntElementFunction(EmptyElement, Address);

		Element SubEESSuperIndex;
		Element CoreKRSSuperIndex;

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);

		Element IntentionalityElement;

		Element SuperIndexElement;

		IntentionalityCMDRecursionLoginFunction(Domain, SuperIndexElement);

		LoginSolutionInformationDictionariesFunction(SuperIndexElement, GetEleOrder(Range, 1));

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
		GetEleOrder(ParaOrder, 1) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		IntentionalitySingleManageCMDReconstructStreamFunction(UIntElement, IntentionalityElement);

		ReleaseElementFunction(EmptyElement, SuperIndexElement);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaOrder, Address);

		ReleaseElementFunction(EmptyElement, SuperIndexElement);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SolutionSet;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= Address;
		GetEleOrder(ParaOrder, 1) &= SuperIndexElement;
		PutIntentionalityObjectFunction(ParaOrder, IntentionalityElement);

		ReleaseElementFunction(EmptyElement, SuperIndexElement);

		ZeroElementFunction(EmptyElement, IntentionalityElement);

		return true;
	}
	Map AddSolutionSingleDictionariesCMDMain(&ElementOrderSet, &ElementOrderSet, AddSolutionSingleDictionariesCMDMainFunction);

	bool LoginSolutionSingleDictionariesCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationDictionaries_Struct;
		using namespace SolutionInformationManager_Struct;

		if (NullElementSetTest(GetEleOrder(Range, 0), NullElementSet)) {
			SolutionDictionariesManagerCMDNotExistFunction(EmptyElement, EmptyElement);

			getchar();
			getchar();

			return true;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element SubEESSuperIndex;
		Element CoreKRSSuperIndex;
		Element IntentionalitySuperIndex;

		Element SuperIndexElement;
		Element SuperIndexElement1;
		Element SuperIndexElement2;

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);

		Element IntentionalityElement;
		Element IntentionalityManager;

		system("cls");

		std::cout << "Entry Super Index: ";

		std::cin >> GetUIntElement(UIntElement);
		UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

		GetUIntElement(UIntElement) = SubEES_8Bit_Code::System_SuperIndex;
		UIntToSuperIndexFunction(UIntElement, SubEESSuperIndex);

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_IntentionalityAllotor;

		GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityManager);

		GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
		GetEleOrder(ParaOrder, 1) |= IntentionalityManager;
		OutTestIntentionalitySuperIndexManagerFunction(ParaOrder, BoolElement);

		if (GetBoolElement(BoolElement)) {
			std::cout << "Intentionality Element Not Exist.\n";

			getchar();
			getchar();

			ZeroElementFunction(EmptyElement, IntentionalityManager);

			return true;
		}

		ZeroElementFunction(EmptyElement, IntentionalityManager);

		GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 1);
		SelectSolutionInformationDictionariesFunction(ParaOrder, UIntElement);

		if (GetUIntElement(UIntElement) != UINT_MAX) {
			std::cout << "Intentionality Element Registered.\n";

			getchar();
			getchar();

			return true;
		}

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRSSuperIndex;

		GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, CoreKRSSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			std::cout << "Intentionality Element Don't Have E_Belong_S Intentionality.\n";

			getchar();
			getchar();

			ZeroElementFunction(EmptyElement, IntentionalityElement);
			ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);

			return true;
		}

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		ReadIntentionalityObjectFunction(ParaOrder, SuperIndexElement1);

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SolutionSet;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement2);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement1;
		GetEleOrder(ParaOrder, 1) |= SuperIndexElement2;
		ElementEqualFunction(ParaOrder, BoolElement);

		ZeroElementFunction(EmptyElement, SuperIndexElement1);

		if (GetBoolElement(BoolElement) == false) {
			std::cout << "Belong Set Mismatch.\n";

			getchar();
			getchar();

			ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);
			ZeroElementFunction(EmptyElement, IntentionalityElement);

			return true;
		}

		LoginSolutionInformationDictionariesFunction(IntentionalitySuperIndex, GetEleOrder(Range, 1));

		ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);
		ZeroElementFunction(EmptyElement, IntentionalityElement);

		return true;
	}

	Map LoginSolutionSingleDictionariesCMDMain(&ElementOrderSet, &ElementOrderSet, LoginSolutionSingleDictionariesCMDMainFunction);

	bool LogoutSolutionSingleDictionariesCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationDictionaries_Struct;
		using namespace SolutionInformationManager_Struct;

		if (NullElementSetTest(GetEleOrder(Range, 0), NullElementSet)) {
			SolutionDictionariesManagerCMDNotExistFunction(EmptyElement, EmptyElement);

			getchar();
			getchar();

			return true;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element SuperIndexElement;

		system("cls");

		std::cout << "Entry Super Index: ";

		std::cin >> GetUIntElement(UIntElement);

		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaPair, 0) |= SuperIndexElement;
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, 1);
		SelectSolutionInformationDictionariesFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			std::cout << "Intentionality Element Not Exists.\n";

			getchar();
			getchar();

			return true;
		}

		LogoutSolutionInformationDictionariesFunction(SuperIndexElement, GetEleOrder(Range, 1));

		return true;
	}

	Map LogoutSolutionSingleDictionariesCMDMain(&ElementOrderSet, &ElementOrderSet, LogoutSolutionSingleDictionariesCMDMainFunction);

	bool UpdateSolutionSingleDictionariesCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationDictionaries_Struct;
		using namespace SolutionInformationManager_Struct;

		if (NullElementSetTest(GetEleOrder(Range, 0), NullElementSet)) {
			SolutionDictionariesManagerCMDNotExistFunction(EmptyElement, EmptyElement);

			getchar();
			getchar();

			return true;
		}

		Element ZeroElement;
		Element StreamElement;

		SortSolutionInformationDictionariesFunction(EmptyElement, GetEleOrder(Range, 1));

		RetainSolutionInformationDictionariesFunction(EmptyElement, GetEleOrder(Range, 1));

		SolutionInformationDictionariesToDataFunction(GetEleOrder(Range, 1), StreamElement);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element SubEESSuperIndex;
		Element CoreKRSSuperIndex;

		Element IntentionalitySuperIndex;
		Element IntentionalityElement;

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);

		GetUIntElement(UIntElement) = SubEES_8Bit_Code::System_SuperIndex;
		UIntToSuperIndexFunction(UIntElement, SubEESSuperIndex);

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRSSuperIndex;

		GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, CoreKRSSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 0);
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
		UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

		GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		GetIntentionalityObjectFunction(ParaOrder, ZeroElement);

		ReleaseElementFunction(EmptyElement, ZeroElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) &= StreamElement;
		PutIntentionalityObjectFunction(ParaOrder, IntentionalityElement);

		ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);
		ZeroElementFunction(EmptyElement, IntentionalityElement);

		return true;
	}

	Map UpdateSolutionSingleDictionariesCMDMain(&ElementOrderSet, &ElementOrderSet, UpdateSolutionSingleDictionariesCMDMainFunction);

	bool SolutionSingleDictionariesCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here is the list of Solution Single Dictionaries for CMD.\n";

		std::cout << "1. Load Solution Dictionaries.\n";

		std::cout << "2. Show Solution.\n";

		std::cout << "3. Add Solution.\n";

		std::cout << "4. Login Solution.\n";

		std::cout << "5. Logout Solution.\n";

		std::cout << "6. Update Solution.\n";

		std::cout << "7. Return.\n";

		return true;
	}

	Map SolutionSingleDictionariesCMDMainPrintf(&NullElementSet, &NullElementSet, SolutionSingleDictionariesCMDMainPrintfFunction);

	bool SolutionSingleDictionariesCMDMainFunction(Element& Domain, Element& Range)
	{
		unsigned int SwitchUInt;

		bool WhileState = true;

		Element DictionariesSuperIndex;
		Element DictionariesElement;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		NewSolutionInformationDictionariesFunction(EmptyElement, DictionariesElement);

		while (WhileState) {

			SolutionSingleDictionariesCMDMainPrintfFunction(EmptyElement, EmptyElement);

			std::cin >> SwitchUInt;

			switch (SwitchUInt) {
			case 1:
				GetEleOrder(ParaPair, 0) &= DictionariesSuperIndex;
				GetEleOrder(ParaPair, 1) &= DictionariesElement;

				LoadSolutionSingleDictionariesCMDMainFunction(Domain, ParaPair);

				DictionariesSuperIndex &= GetEleOrder(ParaPair, 0);
				DictionariesElement &= GetEleOrder(ParaPair, 1);

				break;

			case 2:
				GetEleOrder(ParaPair, 0) &= DictionariesSuperIndex;
				GetEleOrder(ParaPair, 1) &= DictionariesElement;

				ShowSolutionSingleDictionariesCMDMainFunction(Domain, ParaPair);

				DictionariesSuperIndex &= GetEleOrder(ParaPair, 0);
				DictionariesElement &= GetEleOrder(ParaPair, 1);

				break;

			case 3:
				GetEleOrder(ParaPair, 0) &= DictionariesSuperIndex;
				GetEleOrder(ParaPair, 1) &= DictionariesElement;

				AddSolutionSingleDictionariesCMDMainFunction(Domain, ParaPair);

				DictionariesSuperIndex &= GetEleOrder(ParaPair, 0);
				DictionariesElement &= GetEleOrder(ParaPair, 1);

				break;

			case 4:
				GetEleOrder(ParaPair, 0) &= DictionariesSuperIndex;
				GetEleOrder(ParaPair, 1) &= DictionariesElement;

				LoginSolutionSingleDictionariesCMDMainFunction(Domain, ParaPair);

				DictionariesSuperIndex &= GetEleOrder(ParaPair, 0);
				DictionariesElement &= GetEleOrder(ParaPair, 1);

				break;

			case 5:
				GetEleOrder(ParaPair, 0) &= DictionariesSuperIndex;
				GetEleOrder(ParaPair, 1) &= DictionariesElement;

				LogoutSolutionSingleDictionariesCMDMainFunction(Domain, ParaPair);

				DictionariesSuperIndex &= GetEleOrder(ParaPair, 0);
				DictionariesElement &= GetEleOrder(ParaPair, 1);

				break;

			case 6:
				GetEleOrder(ParaPair, 0) &= DictionariesSuperIndex;
				GetEleOrder(ParaPair, 1) &= DictionariesElement;

				UpdateSolutionSingleDictionariesCMDMainFunction(Domain, ParaPair);

				DictionariesSuperIndex &= GetEleOrder(ParaPair, 0);
				DictionariesElement &= GetEleOrder(ParaPair, 1);

				break;

			default:
				WhileState = false;
				break;
			}
		}

		if (!NullElementSetTest(DictionariesSuperIndex, NullElementSet)) {
			std::cout << "Update Solution Dictionaries?\n";

			std::cout << "1. Yes.\n";

			std::cout << "2. No.\n";

			std::cin >> SwitchUInt;

			if (SwitchUInt == 1) {
				GetEleOrder(ParaPair, 0) &= DictionariesSuperIndex;
				GetEleOrder(ParaPair, 1) &= DictionariesElement;

				UpdateSolutionSingleDictionariesCMDMainFunction(Domain, ParaPair);

				DictionariesSuperIndex &= GetEleOrder(ParaPair, 0);
				DictionariesElement &= GetEleOrder(ParaPair, 1);
			}
		}

		ReleaseSolutionInformationDictionariesFunction(EmptyElement, DictionariesElement);

		return true;
	}

	Map SolutionSingleDictionariesCMDMain(&ElementOrderSet, &NullElementSet, SolutionSingleDictionariesCMDMainFunction);

	bool SolutionDictionariesCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here is the list of Solution Dictionaries for CMD.\n";

		std::cout << "1. Solution Dictionaries Manage CMD.\n";

		std::cout << "2. Solution Dictionaries CMD.\n";

		std::cout << "3. Return.\n";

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

			case 2:
				SolutionSingleDictionariesCMDMainFunction(Domain, EmptyElement);
				break;

			default:
				WhileState = false;
				break;
			}

		}

		return true;
	}

	Map SolutionDictionariesCMDMain(&ElementOrderSet, &NullElementSet, SolutionDictionariesCMDMainFunction);

	bool LoadSolutionSingleCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionSingleCMDMainRange_Code;

		if (!NullElementSetTest(GetEleOrder(Range, SS_SuperIndex), NullElementSet)) {
			system("cls");

			std::cout << "Solution Has Been Loaded.\n";

			getchar();
			getchar();

			return true;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);

		Element SubEESSuperIndex;
		Element CoreKRSSuperIndex;

		Element SuperIndexElement;

		Element SuperIndexElement1;
		Element SuperIndexElement2;

		Element SolutionSuperIndex;
		Element IntentionalityElement;
		Element IntentionalityManager;

		std::cout << "Entry Super Index: ";

		std::cin >> GetUIntElement(UIntElement);

		UIntToSuperIndexFunction(UIntElement, SolutionSuperIndex);

		GetUIntElement(UIntElement) = SubEES_8Bit_Code::System_SuperIndex;
		UIntToSuperIndexFunction(UIntElement, SubEESSuperIndex);

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_IntentionalityAllotor;

		GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityManager);

		GetEleOrder(ParaOrder, 0) |= SolutionSuperIndex;
		GetEleOrder(ParaOrder, 1) |= IntentionalityManager;
		OutTestIntentionalitySuperIndexManagerFunction(ParaOrder, BoolElement);

		if (GetBoolElement(BoolElement) == true) {

			std::cout << "Intentionality Element Not Found.\n";

			getchar();
			getchar();

			ZeroElementFunction(EmptyElement, IntentionalityManager);

			return true;
		}

		ZeroElementFunction(EmptyElement, IntentionalityManager);

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRSSuperIndex;

		GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, CoreKRSSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= SolutionSuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			std::cout << "Intentionality Element Don't Have E_Belong_S Intentionality.\n";

			getchar();
			getchar();

			ZeroElementFunction(EmptyElement, SuperIndexElement1);
			ZeroElementFunction(EmptyElement, IntentionalityElement);
			ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);

			return true;
		}

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		ReadIntentionalityObjectFunction(ParaOrder, SuperIndexElement1);

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SolutionSet;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement2);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement1;
		GetEleOrder(ParaOrder, 1) |= SuperIndexElement2;
		ElementEqualFunction(ParaOrder, BoolElement);

		ZeroElementFunction(EmptyElement, SuperIndexElement1);

		if (GetBoolElement(BoolElement) == false) {
			std::cout << "Belong Set Mismatch.\n";

			getchar();
			getchar();

			ZeroElementFunction(EmptyElement, IntentionalityElement);
			ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);

			return true;
		}

		CopyElementFunction(SolutionSuperIndex, GetEleOrder(Range, SS_SuperIndex));

		GetEleOrder(Range, SS_Element) |= IntentionalityElement;

		ReleaseElementFunction(EmptyElement, SuperIndexElement);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SolutionInformationManager;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			std::cout << "Solution Intentionality Don't Have Information Intentionality.\n";

			getchar();
			getchar();

			ZeroElementFunction(EmptyElement, IntentionalityElement);
			ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);

			return true;
		}

		ReleaseElementFunction(EmptyElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		ReadIntentionalityObjectFunction(ParaOrder, SuperIndexElement);

		CopyElementFunction(SuperIndexElement, GetEleOrder(Range, SSI_SuperIndex));
		ZeroElementFunction(EmptyElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_SuperIndex);
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, SSI_Element));

		ZeroElementFunction(EmptyElement, IntentionalityElement);
		ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);

		return true;
	}

	Map LoadSolutionSingleCMDMain(&ElementOrderSet, &ElementOrderSet, LoadSolutionSingleCMDMainFunction);

	bool SolutionSingleTestCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionSingleCMDMainRange_Code;

		system("cls");

		if (NullElementSetTest(GetEleOrder(Range, SS_SuperIndex), NullElementSet)) {
			std::cout << "Solution Not Loaded.\n";

			getchar();
			getchar();

			return true;
		}

		if (NullElementSetTest(GetEleOrder(Range, SSI_SuperIndex), NullElementSet)) {
			std::cout << "Solution Information Not Loaded.\n";

			getchar();
			getchar();

			return true;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element Address;
		NewUIntElementFunction(EmptyElement, Address);

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);

		Element SubEESSuperIndex;
		Element CoreKRSSuperIndex;

		Element SuperIndexElement;
		Element SuperIndexElement1;
		Element SuperIndexElement2;

		Element IntentionalityElement;

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SBRQAFM;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement2);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement2;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			std::cout << "Information Don't Include Before Map.\n";

			getchar();
			getchar();

			return true;
		}

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
		ReadIntentionalityObjectFunction(ParaOrder, SuperIndexElement);

		if (NullElementSetTest(SuperIndexElement, NullElementSet)) {
			std::cout << "Intentionality Not Found.\n";

			getchar();
			getchar();

			return true;
		}

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

		ZeroElementFunction(EmptyElement, SuperIndexElement);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaOrder, Address);

		if (GetUIntElement(Address) == UINT_MAX) {
			std::cout << "Belong Set Not Found.\n";

			getchar();
			getchar();

			ZeroElementFunction(EmptyElement, IntentionalityElement);

			return true;
		}

		GetEleOrder(ParaOrder, 0) |= Address;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		ReadIntentionalityObjectFunction(ParaOrder, SuperIndexElement1);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement1;
		GetEleOrder(ParaOrder, 1) |= SuperIndexElement2;
		ElementEqualFunction(ParaOrder, BoolElement);

		ZeroElementFunction(EmptyElement, SuperIndexElement1);
		ZeroElementFunction(EmptyElement, IntentionalityElement);

		if (GetBoolElement(BoolElement) == false) {
			std::cout << "Belong Set Mismatch.\n";

			getchar();
			getchar();

			return true;
		}

		ReleaseElementFunction(EmptyElement, SuperIndexElement2);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SBRQAFM;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement2);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement2;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			std::cout << "Intentionality Element Don't Have After Map.\n";

			getchar();
			getchar();

			return true;
		}

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
		ReadIntentionalityObjectFunction(ParaOrder, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

		ZeroElementFunction(EmptyElement, SuperIndexElement);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaOrder, Address);

		if (GetUIntElement(Address) == UINT_MAX) {
			std::cout << "Belong Set Not Found.\n";

			getchar();
			getchar();

			ZeroElementFunction(EmptyElement, IntentionalityElement);

			return true;
		}

		GetEleOrder(ParaOrder, 0) |= Address;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		ReadIntentionalityObjectFunction(ParaOrder, SuperIndexElement1);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement1;
		GetEleOrder(ParaOrder, 1) |= SuperIndexElement2;
		ElementEqualFunction(ParaOrder, BoolElement);

		ZeroElementFunction(EmptyElement, SuperIndexElement1);
		ZeroElementFunction(EmptyElement, IntentionalityElement);

		if (GetBoolElement(BoolElement) == false) {
			std::cout << "Belong Set Mismatch.\n";

			getchar();
			getchar();

			return true;
		}

		std::cout << "Solution Intentionality Format Is Correct.\n";

		getchar();
		getchar();

		return true;
	}

	Map SolutionSingleTestCMDMain(&ElementOrderSet, &ElementOrderSet, SolutionSingleTestCMDMainFunction);

	bool AddSolutionSingleInformationCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionSingleCMDMainRange_Code;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element Address;
		NewUIntElementFunction(EmptyElement, Address);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element SubEESSuperIndex;
		Element CoreKRSSuperIndex;

		Element SuperIndexElement;

		Element IntentionalitySuperIndex;
		Element IntentionalityElement;

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);

		unsigned int UInt;

		IntentionalityCMDLoginMainFunction(Domain, IntentionalitySuperIndex);

		GetUIntElement(UIntElement) = SubEES_8Bit_Code::System_SuperIndex;
		UIntToSuperIndexFunction(UIntElement, SubEESSuperIndex);

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRSSuperIndex;

		GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, CoreKRSSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		IntentionalitySingleManageCMDReconstructStreamFunction(UIntElement, IntentionalityElement);

		ReleaseElementFunction(EmptyElement, SuperIndexElement);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaOrder, Address);

		ReleaseElementFunction(EmptyElement, SuperIndexElement);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SolutionInformationManager;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= Address;
		GetEleOrder(ParaOrder, 1) &= SuperIndexElement;
		PutIntentionalityObjectFunction(ParaOrder, IntentionalityElement);

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SBRQAFM;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaOrder, Address);

		std::cout << "Before Map Intentionality, Load Or New?";

		std::cout << "1. Load.\n";

		std::cout << "2. New.\n";

		std::cin >> UInt;

		if (UInt == 1) {
			Element SuperIndexElement;
			Element IntentionalityManager;

			std::cout << "Entry Super Index: ";

			std::cin >> GetUIntElement(UIntElement);

			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_IntentionalityAllotor;

			GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
			GetEleOrder(ParaOrder, 1) |= _8BitElement;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityManager);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityManager;
			OutTestIntentionalitySuperIndexManagerFunction(ParaOrder, BoolElement);

			if (GetBoolElement(BoolElement) == true) {
				std::cout << "Intentionality Not Found.\n";

				getchar();
				getchar();
			}
			else {
				GetEleOrder(ParaOrder, 0) |= Address;
				GetEleOrder(ParaOrder, 1) &= SuperIndexElement;
				PutIntentionalityObjectFunction(ParaOrder, IntentionalityElement);
			}

			ZeroElementFunction(EmptyElement, IntentionalityManager);
		}
		else {
			ReleaseElementFunction(EmptyElement, SuperIndexElement);

			AddSolutionSingleMapInformationCMDMainFunction(Domain, SuperIndexElement);

			GetEleOrder(ParaOrder, 0) |= Address;
			GetEleOrder(ParaOrder, 1) &= SuperIndexElement;
			PutIntentionalityObjectFunction(ParaOrder, IntentionalityElement);
		}

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SARQAFM;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaOrder, Address);

		std::cout << "Before Map Intentionality, Load Or New?";

		std::cout << "1. Load.\n";

		std::cout << "2. New.\n";

		std::cin >> UInt;

		if (UInt == 1) {
			Element SuperIndexElement;
			Element IntentionalityManager;

			std::cout << "Entry Super Index: ";

			std::cin >> GetUIntElement(UIntElement);

			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_IntentionalityAllotor;

			GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
			GetEleOrder(ParaOrder, 1) |= _8BitElement;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityManager);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityManager;
			OutTestIntentionalitySuperIndexManagerFunction(ParaOrder, BoolElement);

			if (GetBoolElement(BoolElement) == true) {
				std::cout << "Intentionality Not Found.\n";

				getchar();
				getchar();
			}
			else {
				GetEleOrder(ParaOrder, 0) |= Address;
				GetEleOrder(ParaOrder, 1) &= SuperIndexElement;
				PutIntentionalityObjectFunction(ParaOrder, IntentionalityElement);
			}

			ZeroElementFunction(EmptyElement, IntentionalityManager);
		}
		else {
			ReleaseElementFunction(EmptyElement, SuperIndexElement);

			AddSolutionSingleMapInformationCMDMainFunction(Domain, SuperIndexElement);

			GetEleOrder(ParaOrder, 0) |= Address;
			GetEleOrder(ParaOrder, 1) &= SuperIndexElement;
			PutIntentionalityObjectFunction(ParaOrder, IntentionalityElement);
		}
		
		ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);
		ZeroElementFunction(EmptyElement, IntentionalityElement);

		return true;
	}

	Map AddSolutionSingleInformationCMDMain(&ElementOrderSet, &ElementOrderSet, AddSolutionSingleInformationCMDMainFunction);

	bool AddSolutionSingleMapInformationCMDMainFunction(Element& Domain, Element& Range)
	{
		unsigned int UInt;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element Address;
		NewUIntElementFunction(EmptyElement, Address);

		Element SuperIndexElement;

		Element IntentionalitySuperIndex;
		Element IntentionalityElement;

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		std::cout << "Solution Map Information Load Or New?\n";

		std::cout << "1. Load.\n";

		std::cout << "2. New.\n";

		std::cin >> UInt;

		if (UInt == 1) {
			std::cout << "Entry Super Index: ";

			std::cin >> GetUIntElement(UIntElement);

			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, Environment::IntentionalityManager);
			OutTestIntentionalitySuperIndexManagerFunction(ParaOrder, BoolElement);

			if (GetBoolElement(BoolElement) == true) {
				std::cout << "Intentionality Not Found.\n";

				getchar();
				getchar();

				return true;
			}

			CopyElementFunction(IntentionalitySuperIndex, Range);

			ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);
		}
		else {

			IntentionalityCMDRecursionLoginFunction(Domain, IntentionalitySuperIndex);

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
			GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			IntentionalitySingleManageCMDReconstructStreamFunction(UIntElement, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, Address);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SLEMMapInformation;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) &= SuperIndexElement;
			PutElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSMI;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSNSI;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSILI;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSDI;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			CopyElementFunction(IntentionalitySuperIndex, Range);

			ZeroElementFunction(EmptyElement, IntentionalityElement);
		}

		return true;
	}

	Map AddSolutionSingleMapInformationCMDMain(&ElementOrderSet, &NullElementSet, AddSolutionSingleMapInformationCMDMainFunction);

	bool ReconstructSolutionSingleCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionSingleCMDMainRange_Code;

		system("cls");

		if (NullElementSetTest(GetEleOrder(Range, SS_SuperIndex), NullElementSet)) {

			std::cout << "Solution Not Found.\n";

			getchar();
			getchar();

			return true;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element Address;
		NewUIntElementFunction(EmptyElement, Address);

		Element SubEESSuperIndex;

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);

		Element SuperIndexElement;

		Element IntentionalityElement;

		unsigned int UInt;

		if (!NullElementSetTest(GetEleOrder(Range, SSI_SuperIndex), NullElementSet)) {

			std::cout << "Reconstruct Solution Information?\n";

			std::cout << "1. Yes.\n";

			std::cout << "2. No.\n";

			std::cin >> UInt;

			if (UInt == 1) {
				Element ZeroElement;

				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SolutionInformationManager;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SS_Element);
				SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

				GetEleOrder(ParaOrder, 0) |= UIntElement;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SS_Element);
				GetIntentionalityObjectFunction(ParaOrder, ZeroElement);

				ReleaseElementFunction(EmptyElement, ZeroElement);
			}
			else {
				return true;
			}
		}

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SolutionInformationManager;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);
		
		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SS_Element);
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			AddIntentionalityObjectFunction(SuperIndexElement, GetEleOrder(Range, SS_Element));
		}

		ReleaseElementFunction(EmptyElement, SuperIndexElement);
		
		std::cout << "Load Or New\n";

		std::cout << "1. Load.\n";

		std::cout << "2. New.\n";

		std::cin >> UInt;

		if (UInt == 1) {
			std::cout << "Entry Super Index: ";

			std::cin >> GetUIntElement(UIntElement);
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, Environment::IntentionalityManager);
			OutTestIntentionalitySuperIndexManagerFunction(ParaOrder, BoolElement);

			if (GetBoolElement(BoolElement) == true) {
				std::cout << "Intentionality Not Found.\n";

				getchar();
				getchar();

				return true;
			}
			else {
				ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SSI_SuperIndex));
				ZeroElementFunction(EmptyElement, GetEleOrder(Range, SSI_Element));

				CopyElementFunction(SuperIndexElement, GetEleOrder(Range, SSI_SuperIndex));

				GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_SuperIndex);
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				ReadElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, SSI_Element));
			}
		}
		else {
			Element IntentionalitySuperIndex;
			Element IntentionalityElement;

			IntentionalityCMDRecursionLoginFunction(Domain, IntentionalitySuperIndex);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			IntentionalitySingleManageCMDReconstructStreamFunction(UIntElement, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, Address);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SolutionInformationManager;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			GetEleOrder(ParaOrder, 0) |= Address;
			GetEleOrder(ParaOrder, 1) &= SuperIndexElement;
			PutIntentionalityObjectFunction(ParaOrder, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SBRQAFM;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SARQAFM;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SRBPI;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SRAPI;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SLIPI;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SLOPI;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SRBCI;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SRACI;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			CopyElementFunction(IntentionalitySuperIndex, GetEleOrder(Range, SSI_SuperIndex));

			GetEleOrder(Range, SSI_Element) |= IntentionalityElement;

			ZeroElementFunction(EmptyElement, IntentionalityElement);
		}

		ReleaseElementFunction(EmptyElement, SuperIndexElement);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SolutionInformationManager;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SS_Element);
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		ReleaseElementFunction(EmptyElement, SuperIndexElement);
		CopyElementFunction(GetEleOrder(Range, SSI_SuperIndex), SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) &= SuperIndexElement;
		PutIntentionalityObjectFunction(ParaOrder, GetEleOrder(Range, SS_Element));

		return true;
	}

	Map ReconstructSolutionSingleCMDMain(&ElementOrderSet, &ElementOrderSet, ReconstructSolutionSingleCMDMainFunction);

	bool SolutionSingleSelectMapCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionSingleCMDMainRange_Code;

		if (NullElementSetTest(GetEleOrder(Range, SSI_SuperIndex), NullElementSet)) {
			system("cls");

			std::cout << "Solution Information Not Load.\n";

			getchar();
			getchar();

			return true;
		}

		unsigned int UInt;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element Address;
		NewUIntElementFunction(EmptyElement, Address);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element SuperIndexElement;
		Element MapSuperIndex;

		if (GetBoolElement(GetEleOrder(Range, FirstMapSelect)) == true) {
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SBRQAFM;
		}
		else {
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SARQAFM;
		}

		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaPair, 0) |= SuperIndexElement;
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SSI_Element);
		SelectIntentionalityObjectFunction(ParaPair, Address);

		if (GetUIntElement(Address) == UINT_MAX) {
			std::cout << "Map Intentionality Not Found.\n";

			getchar();
			getchar();

			return true;
		}

		ReleaseElementFunction(EmptyElement, SuperIndexElement);

		GetEleOrder(ParaPair, 0) |= Address;
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, SSI_Element);
		ReadIntentionalityObjectFunction(ParaPair, SuperIndexElement);

		GetEleOrder(ParaPair, 0) |= SuperIndexElement;
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, Environment::IntentionalityManager);
		OutTestIntentionalitySuperIndexManagerFunction(ParaPair, BoolElement);

		if (GetBoolElement(BoolElement) == true) {

			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);
			Element BoolElement;
			NewBoolElementFunction(EmptyElement, BoolElement);
			Element Address1;
			NewUIntElementFunction(EmptyElement, Address1);

			Element SuperIndexElement1;
			Element SuperIndexElement2;

			Element IntentionalitySuperIndex;
			Element IntentionalityElement;

			std::cout << "Map Intentionality Not Found, Login Or New?\n";

			std::cout << "1. Login.\n";

			std::cout << "2. New.\n";

			std::cin >> UInt;

			if (UInt == 1) {
				std::cout << "Entry Super Index: ";

				std::cin >> GetUIntElement(UIntElement);

				UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, Environment::IntentionalityManager);
				OutTestIntentionalitySuperIndexManagerFunction(ParaOrder, BoolElement);

				if (GetBoolElement(BoolElement)) {
					std::cout << "Intentionality Not Found.\n";

					getchar();
					getchar();

					ZeroElementFunction(EmptyElement, SuperIndexElement);

					return true;
				}

				GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
				GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement1);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement1;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				SelectIntentionalityObjectFunction(ParaOrder, Address1);

				if (GetUIntElement(Address1) == UINT_MAX) {
					std::cout << "Belong Set Intentionality Not Found.\n";

					getchar();
					getchar();

					ZeroElementFunction(EmptyElement, IntentionalityElement);
					ZeroElementFunction(EmptyElement, SuperIndexElement);

					return true;
				}

				ReleaseElementFunction(EmptyElement, SuperIndexElement1);

				GetEleOrder(ParaOrder, 0) |= Address1;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				ReadIntentionalityObjectFunction(ParaOrder, SuperIndexElement1);

				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SBRQAFM;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement2);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement1;
				GetEleOrder(ParaOrder, 1) |= SuperIndexElement2;
				ElementEqualFunction(ParaOrder, BoolElement);

				ZeroElementFunction(EmptyElement, SuperIndexElement1);

				if (GetBoolElement(BoolElement) == false) {
					std::cout << "Belong Set Mismatch.\n";

					getchar();
					getchar();

					ZeroElementFunction(EmptyElement, IntentionalityElement);
					ZeroElementFunction(EmptyElement, SuperIndexElement);
				}

				ZeroElementFunction(EmptyElement, SuperIndexElement);

				GetEleOrder(ParaOrder, 0) |= Address;
				GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
				PutIntentionalityObjectFunction(ParaOrder, GetEleOrder(Range, SSI_Element));

				GetEleOrder(ParaOrder, 0) |= Address;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
				ReadIntentionalityObjectFunction(ParaOrder, SuperIndexElement);

				ZeroElementFunction(EmptyElement, IntentionalityElement);
			}
			else {
				IntentionalityCMDRecursionLoginFunction(Domain, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
				GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement1);

				AddIntentionalityObjectFunction(SuperIndexElement1, IntentionalityElement);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement1;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

				IntentionalitySingleManageCMDReconstructStreamFunction(UIntElement, IntentionalityElement);

				ReleaseElementFunction(EmptyElement, SuperIndexElement1);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement1);

				AddIntentionalityObjectFunction(SuperIndexElement1, IntentionalityElement);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement1;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				SelectIntentionalityObjectFunction(ParaOrder, Address1);

				ReleaseElementFunction(EmptyElement, SuperIndexElement1);

				if (GetBoolElement(GetEleOrder(Range, FirstMapSelect)) == true) {
					GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SBRQAFM;
				}
				else {
					GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SARQAFM;
				}

				UIntToSuperIndexFunction(UIntElement, SuperIndexElement1);

				GetEleOrder(ParaOrder, 0) |= Address1;
				GetEleOrder(ParaOrder, 1) &= SuperIndexElement1;
				PutIntentionalityObjectFunction(ParaOrder, IntentionalityElement);

				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSMI;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement1);

				AddIntentionalityObjectFunction(SuperIndexElement1, IntentionalityElement);

				ReleaseElementFunction(EmptyElement, SuperIndexElement1);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSNSI;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement1);

				AddIntentionalityObjectFunction(SuperIndexElement1, IntentionalityElement);

				ReleaseElementFunction(EmptyElement, SuperIndexElement1);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSILI;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement1);

				AddIntentionalityObjectFunction(SuperIndexElement1, IntentionalityElement);

				ReleaseElementFunction(EmptyElement, SuperIndexElement1);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSDI;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement1);

				AddIntentionalityObjectFunction(SuperIndexElement1, IntentionalityElement);

				ZeroElementFunction(EmptyElement, SuperIndexElement);

				GetEleOrder(ParaOrder, 0) |= Address;
				GetEleOrder(ParaOrder, 1) &= IntentionalitySuperIndex;
				PutIntentionalityObjectFunction(ParaOrder, GetEleOrder(Range, SSI_Element));

				GetEleOrder(ParaOrder, 0) |= Address;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
				ReadIntentionalityObjectFunction(ParaOrder, SuperIndexElement);

				ZeroElementFunction(EmptyElement, IntentionalityElement);
			}
		}

		SolutionSingleMapCMDMainFunction(Domain, SuperIndexElement);

		ZeroElementFunction(EmptyElement, SuperIndexElement);

		return true;
	}

	Map SolutionSingleSelectMapCMDMain(&ElementOrderSet, &ElementOrderSet, SolutionSingleSelectMapCMDMainFunction);

	bool ReconstructSolutionSingleBeforeParameterCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionSingleCMDMainRange_Code;

		system("cls");

		if (NullElementSetTest(GetEleOrder(Range, SSI_SuperIndex), NullElementSet)) {
			std::cout << "Map Information Inntentionality Not Loaded.\n";

			getchar();
			getchar();

			return true;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element Address;
		NewUIntElementFunction(EmptyElement, Address);

		Element OperateAddress;
		NewUIntElementFunction(EmptyElement, OperateAddress);

		Element SuperIndexElement;

		Element IntentionalitySuperIndex;
		Element IntentionalityElement;

		Element SuperIndexElement1;
		Element SuperIndexElement2;

		unsigned int UInt;

		std::cout << "Load And Add, Or Return?\n";

		std::cout << "1. Load.\n";

		std::cout << "2. Add.\n";

		std::cout << "3. Return.\n";

		std::cin >> UInt;

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SRBPI;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
		SelectIntentionalityObjectFunction(ParaOrder, OperateAddress);

		if (UInt == 1 || UInt == 2) {
			if (GetUIntElement(OperateAddress) == UINT_MAX) {
				AddIntentionalityObjectFunction(SuperIndexElement, GetEleOrder(Range, SSI_Element));

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
				SelectIntentionalityObjectFunction(ParaOrder, OperateAddress);
			}
			else {
				GetEleOrder(ParaOrder, 0) |= OperateAddress;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
				GetIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

				ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);
			}
		}
		else {
			return true;
		}

		bool SuccessState = true;

		if (UInt == 1) {
			do {
				std::cout << "Entry Super Index: ";

				std::cin >> GetUIntElement(UIntElement);

				UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, Environment::IntentionalityManager);
				OutTestIntentionalitySuperIndexManagerFunction(ParaOrder, BoolElement);

				if (GetBoolElement(BoolElement) == true) {
					std::cout << "Intentionality Not Found.\n";

					getchar();
					getchar();

					SuccessState = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
				GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

				ReleaseElementFunction(EmptyElement, SuperIndexElement);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				SelectIntentionalityObjectFunction(ParaOrder, Address);

				if (GetUIntElement(Address) == UINT_MAX) {
					std::cout << "Intentionality E_Belong_S Not Found.\n";

					getchar();
					getchar();

					ZeroElementFunction(EmptyElement, IntentionalityElement);

					SuccessState = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= Address;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				ReadIntentionalityObjectFunction(ParaOrder, SuperIndexElement1);

				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SRBPI;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement2);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement1;
				GetEleOrder(ParaOrder, 1) |= SuperIndexElement2;
				ElementEqualFunction(ParaOrder, BoolElement);

				ZeroElementFunction(EmptyElement, SuperIndexElement1);

				if (GetBoolElement(BoolElement) == false) {
					std::cout << "E_Belong_S Intentionality Mismatch.\n";

					getchar();
					getchar();

					ZeroElementFunction(EmptyElement, IntentionalityElement);

					SuccessState = false;

					break;
				}

				ZeroElementFunction(EmptyElement, IntentionalityElement);

			} while (0);
		}
		else {
			IntentionalityCMDRecursionLoginFunction(Domain, IntentionalitySuperIndex);

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
			GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			IntentionalitySingleManageCMDReconstructStreamFunction(UIntElement, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, Address);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SRBPI;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			GetEleOrder(ParaOrder, 0) |= Address;
			GetEleOrder(ParaOrder, 1) &= SuperIndexElement;
			PutIntentionalityObjectFunction(ParaOrder, IntentionalityElement);

			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			ZeroElementFunction(EmptyElement, IntentionalityElement);
		}

		if (SuccessState == false) {
			return true;
		}

		GetEleOrder(ParaOrder, 0) |= OperateAddress;
		GetEleOrder(ParaOrder, 1) &= IntentionalitySuperIndex;
		PutIntentionalityObjectFunction(ParaOrder, GetEleOrder(Range, SSI_Element));

		return true;
	}

	Map ReconstructSolutionSingleBeforeParameterCMDMain(&ElementOrderSet, &ElementOrderSet, ReconstructSolutionSingleBeforeContextCMDMainFunction);

	bool ReconstructSolutionSingleAfterParameterCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionSingleCMDMainRange_Code;

		system("cls");

		if (NullElementSetTest(GetEleOrder(Range, SSI_SuperIndex), NullElementSet)) {
			std::cout << "Map Information Inntentionality Not Loaded.\n";

			getchar();
			getchar();

			return true;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element Address;
		NewUIntElementFunction(EmptyElement, Address);

		Element OperateAddress;
		NewUIntElementFunction(EmptyElement, OperateAddress);

		Element SuperIndexElement;

		Element IntentionalitySuperIndex;
		Element IntentionalityElement;

		Element SuperIndexElement1;
		Element SuperIndexElement2;

		unsigned int UInt;

		std::cout << "Load And Add, Or Return?\n";

		std::cout << "1. Load.\n";

		std::cout << "2. Add.\n";

		std::cout << "3. Return.\n";

		std::cin >> UInt;

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SRAPI;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
		SelectIntentionalityObjectFunction(ParaOrder, OperateAddress);

		if (UInt == 1 || UInt == 2) {
			if (GetUIntElement(OperateAddress) == UINT_MAX) {
				AddIntentionalityObjectFunction(SuperIndexElement, GetEleOrder(Range, SSI_Element));

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
				SelectIntentionalityObjectFunction(ParaOrder, OperateAddress);
			}
			else {
				GetEleOrder(ParaOrder, 0) |= OperateAddress;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
				GetIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

				ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);
			}
		}
		else {
			return true;
		}

		bool SuccessState = true;

		if (UInt == 1) {
			do {
				std::cout << "Entry Super Index: ";

				std::cin >> GetUIntElement(UIntElement);

				UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, Environment::IntentionalityManager);
				OutTestIntentionalitySuperIndexManagerFunction(ParaOrder, BoolElement);

				if (GetBoolElement(BoolElement) == true) {
					std::cout << "Intentionality Not Found.\n";

					getchar();
					getchar();

					SuccessState = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
				GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

				ReleaseElementFunction(EmptyElement, SuperIndexElement);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				SelectIntentionalityObjectFunction(ParaOrder, Address);

				if (GetUIntElement(Address) == UINT_MAX) {
					std::cout << "Intentionality E_Belong_S Not Found.\n";

					getchar();
					getchar();

					ZeroElementFunction(EmptyElement, IntentionalityElement);

					SuccessState = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= Address;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				ReadIntentionalityObjectFunction(ParaOrder, SuperIndexElement1);

				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SRAPI;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement2);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement1;
				GetEleOrder(ParaOrder, 1) |= SuperIndexElement2;
				ElementEqualFunction(ParaOrder, BoolElement);

				ZeroElementFunction(EmptyElement, SuperIndexElement1);

				if (GetBoolElement(BoolElement) == false) {
					std::cout << "E_Belong_S Intentionality Mismatch.\n";

					getchar();
					getchar();

					ZeroElementFunction(EmptyElement, IntentionalityElement);

					SuccessState = false;

					break;
				}

				ZeroElementFunction(EmptyElement, IntentionalityElement);

			} while (0);
		}
		else {
			IntentionalityCMDRecursionLoginFunction(Domain, IntentionalitySuperIndex);

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
			GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			IntentionalitySingleManageCMDReconstructStreamFunction(UIntElement, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, Address);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SRAPI;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			GetEleOrder(ParaOrder, 0) |= Address;
			GetEleOrder(ParaOrder, 1) &= SuperIndexElement;
			PutIntentionalityObjectFunction(ParaOrder, IntentionalityElement);

			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			ZeroElementFunction(EmptyElement, IntentionalityElement);
		}

		if (SuccessState == false) {
			return true;
		}

		GetEleOrder(ParaOrder, 0) |= OperateAddress;
		GetEleOrder(ParaOrder, 1) &= IntentionalitySuperIndex;
		PutIntentionalityObjectFunction(ParaOrder, GetEleOrder(Range, SSI_Element));

		return true;
	}

	Map ReconstructSolutionSingleAfterParameterCMDMain(&ElementOrderSet, &ElementOrderSet, ReconstructSolutionSingleAfterParameterCMDMainFunction);

	bool ReconstructSolutionSingleLoginParameterCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionSingleCMDMainRange_Code;

		system("cls");

		if (NullElementSetTest(GetEleOrder(Range, SSI_SuperIndex), NullElementSet)) {
			std::cout << "Map Information Inntentionality Not Loaded.\n";

			getchar();
			getchar();

			return true;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element Address;
		NewUIntElementFunction(EmptyElement, Address);

		Element OperateAddress;
		NewUIntElementFunction(EmptyElement, OperateAddress);

		Element SuperIndexElement;

		Element IntentionalitySuperIndex;
		Element IntentionalityElement;

		Element SuperIndexElement1;
		Element SuperIndexElement2;

		unsigned int UInt;

		std::cout << "Load And Add, Or Return?\n";

		std::cout << "1. Load.\n";

		std::cout << "2. Add.\n";

		std::cout << "3. Return.\n";

		std::cin >> UInt;

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SLIPI;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
		SelectIntentionalityObjectFunction(ParaOrder, OperateAddress);

		if (UInt == 1 || UInt == 2) {
			if (GetUIntElement(OperateAddress) == UINT_MAX) {
				AddIntentionalityObjectFunction(SuperIndexElement, GetEleOrder(Range, SSI_Element));

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
				SelectIntentionalityObjectFunction(ParaOrder, OperateAddress);
			}
			else {
				GetEleOrder(ParaOrder, 0) |= OperateAddress;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
				GetIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

				ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);
			}
		}
		else {
			return true;
		}

		bool SuccessState = true;

		if (UInt == 1) {
			do {
				std::cout << "Entry Super Index: ";

				std::cin >> GetUIntElement(UIntElement);

				UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, Environment::IntentionalityManager);
				OutTestIntentionalitySuperIndexManagerFunction(ParaOrder, BoolElement);

				if (GetBoolElement(BoolElement) == true) {
					std::cout << "Intentionality Not Found.\n";

					getchar();
					getchar();

					SuccessState = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
				GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

				ReleaseElementFunction(EmptyElement, SuperIndexElement);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				SelectIntentionalityObjectFunction(ParaOrder, Address);

				if (GetUIntElement(Address) == UINT_MAX) {
					std::cout << "Intentionality E_Belong_S Not Found.\n";

					getchar();
					getchar();

					ZeroElementFunction(EmptyElement, IntentionalityElement);

					SuccessState = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= Address;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				ReadIntentionalityObjectFunction(ParaOrder, SuperIndexElement1);

				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SLIPI;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement2);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement1;
				GetEleOrder(ParaOrder, 1) |= SuperIndexElement2;
				ElementEqualFunction(ParaOrder, BoolElement); 

				ZeroElementFunction(EmptyElement, SuperIndexElement1);

				if (GetBoolElement(BoolElement) == false) {
					std::cout << "E_Belong_S Intentionality Mismatch.\n";

					getchar();
					getchar();

					ZeroElementFunction(EmptyElement, IntentionalityElement);

					SuccessState = false;

					break;
				}

				ZeroElementFunction(EmptyElement, IntentionalityElement);

			} while (0);
		}
		else {
			IntentionalityCMDRecursionLoginFunction(Domain, IntentionalitySuperIndex);

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
			GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			IntentionalitySingleManageCMDReconstructStreamFunction(UIntElement, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, Address);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SLIPI;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			GetEleOrder(ParaOrder, 0) |= Address;
			GetEleOrder(ParaOrder, 1) &= SuperIndexElement;
			PutIntentionalityObjectFunction(ParaOrder, IntentionalityElement);

			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			ZeroElementFunction(EmptyElement, IntentionalityElement);
		}

		if (SuccessState == false) {
			return true;
		}

		GetEleOrder(ParaOrder, 0) |= OperateAddress;
		GetEleOrder(ParaOrder, 1) &= IntentionalitySuperIndex;
		PutIntentionalityObjectFunction(ParaOrder, GetEleOrder(Range, SSI_Element));

		return true;
	}

	Map ReconstructSolutionSingleLoginParameterCMDMain(&ElementOrderSet, &ElementOrderSet, ReconstructSolutionSingleLoginParameterCMDMainFunction);

	bool ReconstructSolutionSingleLogoutParameterCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionSingleCMDMainRange_Code;

		system("cls");

		if (NullElementSetTest(GetEleOrder(Range, SSI_SuperIndex), NullElementSet)) {
			std::cout << "Map Information Inntentionality Not Loaded.\n";

			getchar();
			getchar();

			return true;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element Address;
		NewUIntElementFunction(EmptyElement, Address);

		Element OperateAddress;
		NewUIntElementFunction(EmptyElement, OperateAddress);

		Element SuperIndexElement;

		Element IntentionalitySuperIndex;
		Element IntentionalityElement;

		Element SuperIndexElement1;
		Element SuperIndexElement2;

		unsigned int UInt;

		std::cout << "Load And Add, Or Return?\n";

		std::cout << "1. Load.\n";

		std::cout << "2. Add.\n";

		std::cout << "3. Return.\n";

		std::cin >> UInt;

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SLOPI;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
		SelectIntentionalityObjectFunction(ParaOrder, OperateAddress);

		if (UInt == 1 || UInt == 2) {
			if (GetUIntElement(OperateAddress) == UINT_MAX) {
				AddIntentionalityObjectFunction(SuperIndexElement, GetEleOrder(Range, SSI_Element));

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
				SelectIntentionalityObjectFunction(ParaOrder, OperateAddress);
			}
			else {
				GetEleOrder(ParaOrder, 0) |= OperateAddress;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
				GetIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

				ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);
			}
		}
		else {
			return true;
		}

		bool SuccessState = true;

		if (UInt == 1) {
			do {
				std::cout << "Entry Super Index: ";

				std::cin >> GetUIntElement(UIntElement);

				UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, Environment::IntentionalityManager);
				OutTestIntentionalitySuperIndexManagerFunction(ParaOrder, BoolElement);

				if (GetBoolElement(BoolElement) == true) {
					std::cout << "Intentionality Not Found.\n";

					getchar();
					getchar();

					SuccessState = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
				GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

				ReleaseElementFunction(EmptyElement, SuperIndexElement);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				SelectIntentionalityObjectFunction(ParaOrder, Address);

				if (GetUIntElement(Address) == UINT_MAX) {
					std::cout << "Intentionality E_Belong_S Not Found.\n";

					getchar();
					getchar();

					ZeroElementFunction(EmptyElement, IntentionalityElement);

					SuccessState = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= Address;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				ReadIntentionalityObjectFunction(ParaOrder, SuperIndexElement1);

				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SLOPI;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement2);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement1;
				GetEleOrder(ParaOrder, 1) |= SuperIndexElement2;
				ElementEqualFunction(ParaOrder, BoolElement);

				ZeroElementFunction(EmptyElement, SuperIndexElement1);

				if (GetBoolElement(BoolElement) == false) {
					std::cout << "E_Belong_S Intentionality Mismatch.\n";

					getchar();
					getchar();

					ZeroElementFunction(EmptyElement, IntentionalityElement);

					SuccessState = false;

					break;
				}

				ZeroElementFunction(EmptyElement, IntentionalityElement);

			} while (0);
		}
		else {
			IntentionalityCMDRecursionLoginFunction(Domain, IntentionalitySuperIndex);

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
			GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			IntentionalitySingleManageCMDReconstructStreamFunction(UIntElement, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, Address);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SLOPI;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			GetEleOrder(ParaOrder, 0) |= Address;
			GetEleOrder(ParaOrder, 1) &= SuperIndexElement;
			PutIntentionalityObjectFunction(ParaOrder, IntentionalityElement);

			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			ZeroElementFunction(EmptyElement, IntentionalityElement);
		}

		if (SuccessState == false) {
			return true;
		}

		GetEleOrder(ParaOrder, 0) |= OperateAddress;
		GetEleOrder(ParaOrder, 1) &= IntentionalitySuperIndex;
		PutIntentionalityObjectFunction(ParaOrder, GetEleOrder(Range, SSI_Element));

		return true;
	}

	Map ReconstructSolutionSingleLogoutParameterCMDMain(&ElementOrderSet, &ElementOrderSet, ReconstructSolutionSingleLogoutParameterCMDMainFunction);

	bool ReconstructSolutionSingleBeforeContextCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionSingleCMDMainRange_Code;

		system("cls");

		if (NullElementSetTest(GetEleOrder(Range, SSI_SuperIndex), NullElementSet)) {
			std::cout << "Map Information Inntentionality Not Loaded.\n";

			getchar();
			getchar();

			return true;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element Address;
		NewUIntElementFunction(EmptyElement, Address);

		Element OperateAddress;
		NewUIntElementFunction(EmptyElement, OperateAddress);

		Element SuperIndexElement;

		Element IntentionalitySuperIndex;
		Element IntentionalityElement;

		Element SuperIndexElement1;
		Element SuperIndexElement2;

		unsigned int UInt;

		std::cout << "Load And Add, Or Return?\n";

		std::cout << "1. Load.\n";

		std::cout << "2. Add.\n";

		std::cout << "3. Return.\n";

		std::cin >> UInt;

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SRBCI;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
		SelectIntentionalityObjectFunction(ParaOrder, OperateAddress);

		if (UInt == 1 || UInt == 2) {
			if (GetUIntElement(OperateAddress) == UINT_MAX) {
				AddIntentionalityObjectFunction(SuperIndexElement, GetEleOrder(Range, SSI_Element));

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
				SelectIntentionalityObjectFunction(ParaOrder, OperateAddress);
			}
			else {
				GetEleOrder(ParaOrder, 0) |= OperateAddress;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
				GetIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

				ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);
			}
		}
		else {
			return true;
		}

		bool SuccessState = true;

		if (UInt == 1) {
			do {
				std::cout << "Entry Super Index: ";

				std::cin >> GetUIntElement(UIntElement);

				UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, Environment::IntentionalityManager);
				OutTestIntentionalitySuperIndexManagerFunction(ParaOrder, BoolElement);

				if (GetBoolElement(BoolElement) == true) {
					std::cout << "Intentionality Not Found.\n";

					getchar();
					getchar();

					SuccessState = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
				GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

				ReleaseElementFunction(EmptyElement, SuperIndexElement);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				SelectIntentionalityObjectFunction(ParaOrder, Address);

				if (GetUIntElement(Address) == UINT_MAX) {
					std::cout << "Intentionality E_Belong_S Not Found.\n";

					getchar();
					getchar();

					ZeroElementFunction(EmptyElement, IntentionalityElement);

					SuccessState = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= Address;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				ReadIntentionalityObjectFunction(ParaOrder, SuperIndexElement1);

				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SRBCI;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement2);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement1;
				GetEleOrder(ParaOrder, 1) |= SuperIndexElement2;
				ElementEqualFunction(ParaOrder, BoolElement);

				ZeroElementFunction(EmptyElement, SuperIndexElement1);

				if (GetBoolElement(BoolElement) == false) {
					std::cout << "E_Belong_S Intentionality Mismatch.\n";

					getchar();
					getchar();

					ZeroElementFunction(EmptyElement, IntentionalityElement);

					SuccessState = false;

					break;
				}

				ZeroElementFunction(EmptyElement, IntentionalityElement);

			} while (0);
		}
		else {
			IntentionalityCMDRecursionLoginFunction(Domain, IntentionalitySuperIndex);

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
			GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			IntentionalitySingleManageCMDReconstructStreamFunction(UIntElement, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, Address);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SRBCI;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			GetEleOrder(ParaOrder, 0) |= Address;
			GetEleOrder(ParaOrder, 1) &= SuperIndexElement;
			PutIntentionalityObjectFunction(ParaOrder, IntentionalityElement);

			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			ZeroElementFunction(EmptyElement, IntentionalityElement);
		}

		if (SuccessState == false) {
			return true;
		}

		GetEleOrder(ParaOrder, 0) |= OperateAddress;
		GetEleOrder(ParaOrder, 1) &= IntentionalitySuperIndex;
		PutIntentionalityObjectFunction(ParaOrder, GetEleOrder(Range, SSI_Element));

		return true;
	}

	Map ReconstructSolutionSingleBeforeContextCMDMain(&ElementOrderSet, &ElementOrderSet, ReconstructSolutionSingleBeforeContextCMDMainFunction);

	bool ReconstructSolutionSingleAfterContextCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionSingleCMDMainRange_Code;

		system("cls");

		if (NullElementSetTest(GetEleOrder(Range, SSI_SuperIndex), NullElementSet)) {
			std::cout << "Map Information Inntentionality Not Loaded.\n";

			getchar();
			getchar();

			return true;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element Address;
		NewUIntElementFunction(EmptyElement, Address);

		Element OperateAddress;
		NewUIntElementFunction(EmptyElement, OperateAddress);

		Element SuperIndexElement;

		Element IntentionalitySuperIndex;
		Element IntentionalityElement;

		Element SuperIndexElement1;
		Element SuperIndexElement2;

		unsigned int UInt;

		std::cout << "Load And Add, Or Return?\n";

		std::cout << "1. Load.\n";

		std::cout << "2. Add.\n";

		std::cout << "3. Return.\n";

		std::cin >> UInt;

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SRACI;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
		SelectIntentionalityObjectFunction(ParaOrder, OperateAddress);

		if (UInt == 1 || UInt == 2) {
			if (GetUIntElement(OperateAddress) == UINT_MAX) {
				AddIntentionalityObjectFunction(SuperIndexElement, GetEleOrder(Range, SSI_Element));

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
				SelectIntentionalityObjectFunction(ParaOrder, OperateAddress);
			}
			else {
				GetEleOrder(ParaOrder, 0) |= OperateAddress;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
				GetIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

				ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);
			}
		}
		else {
			return true;
		}

		bool SuccessState = true;

		if (UInt == 1) {
			do {
				std::cout << "Entry Super Index: ";

				std::cin >> GetUIntElement(UIntElement);

				UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, Environment::IntentionalityManager);
				OutTestIntentionalitySuperIndexManagerFunction(ParaOrder, BoolElement);

				if (GetBoolElement(BoolElement) == true) {
					std::cout << "Intentionality Not Found.\n";

					getchar();
					getchar();

					SuccessState = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
				GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

				ReleaseElementFunction(EmptyElement, SuperIndexElement);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				SelectIntentionalityObjectFunction(ParaOrder, Address);

				if (GetUIntElement(Address) == UINT_MAX) {
					std::cout << "Intentionality E_Belong_S Not Found.\n";

					getchar();
					getchar();

					ZeroElementFunction(EmptyElement, IntentionalityElement);

					SuccessState = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= Address;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				ReadIntentionalityObjectFunction(ParaOrder, SuperIndexElement1);

				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SRACI;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement2);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement1;
				GetEleOrder(ParaOrder, 1) |= SuperIndexElement2;
				ElementEqualFunction(ParaOrder, BoolElement);

				ZeroElementFunction(EmptyElement, SuperIndexElement1);

				if (GetBoolElement(BoolElement) == false) {
					std::cout << "E_Belong_S Intentionality Mismatch.\n";

					getchar();
					getchar();

					ZeroElementFunction(EmptyElement, IntentionalityElement);

					SuccessState = false;

					break;
				}

				ZeroElementFunction(EmptyElement, IntentionalityElement);

			} while (0);
		}
		else {
			IntentionalityCMDRecursionLoginFunction(Domain, IntentionalitySuperIndex);

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
			GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			IntentionalitySingleManageCMDReconstructStreamFunction(UIntElement, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, Address);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SRACI;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			GetEleOrder(ParaOrder, 0) |= Address;
			GetEleOrder(ParaOrder, 1) &= SuperIndexElement;
			PutIntentionalityObjectFunction(ParaOrder, IntentionalityElement);

			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			ZeroElementFunction(EmptyElement, IntentionalityElement);
		}

		if (SuccessState == false) {
			return true;
		}

		GetEleOrder(ParaOrder, 0) |= OperateAddress;
		GetEleOrder(ParaOrder, 1) &= IntentionalitySuperIndex;
		PutIntentionalityObjectFunction(ParaOrder, GetEleOrder(Range, SSI_Element));

		return true;
	}

	Map ReconstructSolutionSingleAfterContextCMDMain(&ElementOrderSet, &ElementOrderSet, ReconstructSolutionSingleAfterContextCMDMainFunction);

	bool ReconstructSolutionSingleLanguageFileCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionSingleCMDMainRange_Code;

		system("cls");

		if (NullElementSetTest(GetEleOrder(Range, SSI_SuperIndex), NullElementSet)) {
			std::cout << "Solution Information Intentionality Not Loaded.\n";

			getchar();
			getchar();

			return true;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element Address;
		NewUIntElementFunction(EmptyElement, Address);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element IntentionalitySuperIndex;
		Element IntentionalityElement;

		Element SuperIndexElement;

		Element ZeroElement;

		unsigned int UInt;

		bool ReconstructState = false;

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::LanguageFile;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
		SelectIntentionalityObjectFunction(ParaOrder, Address);

		if (GetUIntElement(Address) == UINT_MAX) {
			AddIntentionalityObjectFunction(SuperIndexElement, GetEleOrder(Range, SSI_Element));

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
			SelectIntentionalityObjectFunction(ParaOrder, Address);
		}

		GetEleOrder(ParaOrder, 0) |= Address;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
		ReadIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

		if (NullElementSetTest(IntentionalitySuperIndex, NullElementSet)) {
			std::cout << "Language File Address Intentionality Not Found.\n";

			ReconstructState = true;
		}
		else {
			std::cout << "Reconstruct Intentionality?\n";

			std::cout << "1. Yes.\n";

			std::cout << "2. No.\n";

			std::cin >> UInt;

			if (UInt == 0) {
				ReconstructState = true;
			}
		}

		if (ReconstructState == true) {

			if (!NullElementSetTest(IntentionalitySuperIndex, NullElementSet)) {
				GetEleOrder(ParaOrder, 0) |= Address;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
				GetIntentionalityObjectFunction(ParaOrder, ZeroElement);

				ReleaseElementFunction(EmptyElement, ZeroElement);
			}

			ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);

			std::cout << "Load Or New?\n";

			std::cout << "1. Load.\n";

			std::cout << "2. New.\n";

			std::cin >> UInt;

			if (UInt == 1) {
				std::cout << "Entry Super Index: ";

				std::cin >> GetUIntElement(UIntElement);

				UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, Environment::IntentionalityManager);
				OutTestIntentionalitySuperIndexManagerFunction(ParaOrder, BoolElement);

				if (GetBoolElement(BoolElement) == true) {
					std::cout << "Intentionality Not Found.\n";

					getchar();
					getchar();

					return true;
				}

				GetEleOrder(ParaOrder, 0) |= Address;
				GetEleOrder(ParaOrder, 1) &= IntentionalitySuperIndex;
				PutIntentionalityObjectFunction(ParaOrder, GetEleOrder(Range, SSI_Element));
			}
			else {
				IntentionalityCMDRecursionLoginFunction(Domain, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
				GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

				ReleaseElementFunction(EmptyElement, SuperIndexElement);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

				AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

				IntentionalitySingleManageCMDReconstructStreamFunction(UIntElement, IntentionalityElement);

				ReleaseElementFunction(EmptyElement, SuperIndexElement);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::FileAddress;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

				AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

				GetEleOrder(ParaOrder, 0) |= Address;
				GetEleOrder(ParaOrder, 1) &= IntentionalitySuperIndex;
				PutIntentionalityObjectFunction(ParaOrder, GetEleOrder(Range, SSI_Element));

				ZeroElementFunction(EmptyElement, IntentionalityElement);
			}
		}

		std::cout << "Reconstruct File Address?\n";

		std::cout << "1. Yes.\n";

		std::cout << "2. No.\n";

		std::cin >> UInt;

		if (UInt == 1) {
			Element FileAddress;
			Element StringElement;
			NewStringFunction(EmptyElement, StringElement);

			Element FstreamElement;
			NewFstreamFunction(EmptyElement, FstreamElement);

			GetEleOrder(ParaOrder, 0) |= Address;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
			ReadIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
			GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::FileAddress;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			std::cout << "Entry Address:\n";

			std::cin >> GetStringElement(StringElement);
			StringToStreamFunction(StringElement, FileAddress);

			OpenFstreamFunction(FileAddress, FstreamElement);

			FstreamSolutionLanguageTestFunction(FstreamElement, BoolElement);

			if (GetBoolElement(BoolElement)) {
				SolutionLanguageCMDTestTruePrintfFunction(EmptyElement, EmptyElement);

				GetEleOrder(ParaOrder, 0) |= UIntElement;
				GetEleOrder(ParaOrder, 1) &= FileAddress;
				PutIntentionalityObjectFunction(ParaOrder, IntentionalityElement);
			}
			else {
				SolutionLanguageCMDTestFalsePrintfFunction(EmptyElement, EmptyElement);
			}

			CloseFstreamFunction(EmptyElement, FstreamElement);

			ReleaseElementFunction(EmptyElement, StringElement);
			ReleaseElementFunction(EmptyElement, FstreamElement);

			ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);
			ZeroElementFunction(EmptyElement, IntentionalityElement);
		}

		ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);

		return true;
	}

	Map ReconstructSolutionSingleLangaugeFileCMDMain(&ElementOrderSet, &ElementOrderSet, ReconstructSolutionSingleLanguageFileCMDMainFunction);

	bool ReconstructSolutionSingleParameterFileCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionSingleCMDMainRange_Code;

		system("cls");

		if (NullElementSetTest(GetEleOrder(Range, SSI_SuperIndex), NullElementSet)) {
			std::cout << "Solution Information Intentionality Not Loaded.\n";

			getchar();
			getchar();

			return true;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element Address;
		NewUIntElementFunction(EmptyElement, Address);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element IntentionalitySuperIndex;
		Element IntentionalityElement;

		Element SuperIndexElement;

		Element ZeroElement;

		unsigned int UInt;

		bool ReconstructState = false;

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ParameterFile;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
		SelectIntentionalityObjectFunction(ParaOrder, Address);

		if (GetUIntElement(Address) == UINT_MAX) {
			AddIntentionalityObjectFunction(SuperIndexElement, GetEleOrder(Range, SSI_Element));

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
			SelectIntentionalityObjectFunction(ParaOrder, Address);
		}

		GetEleOrder(ParaOrder, 0) |= Address;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
		ReadIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

		if (NullElementSetTest(IntentionalitySuperIndex, NullElementSet)) {
			std::cout << "Parameter File Address Intentionality Not Found.\n";

			ReconstructState = true;
		}
		else {
			std::cout << "Reconstruct Intentionality?\n";

			std::cout << "1. Yes.\n";

			std::cout << "2. No.\n";

			std::cin >> UInt;

			if (UInt == 0) {
				ReconstructState = true;
			}
		}

		if (ReconstructState == true) {

			if (!NullElementSetTest(IntentionalitySuperIndex, NullElementSet)) {
				GetEleOrder(ParaOrder, 0) |= Address;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
				GetIntentionalityObjectFunction(ParaOrder, ZeroElement);

				ReleaseElementFunction(EmptyElement, ZeroElement);
			}

			ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);

			std::cout << "Load Or New?\n";

			std::cout << "1. Load.\n";

			std::cout << "2. New.\n";

			std::cin >> UInt;

			if (UInt == 1) {
				std::cout << "Entry Super Index: ";

				std::cin >> GetUIntElement(UIntElement);

				UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, Environment::IntentionalityManager);
				OutTestIntentionalitySuperIndexManagerFunction(ParaOrder, BoolElement);

				if (GetBoolElement(BoolElement) == true) {
					std::cout << "Intentionality Not Found.\n";

					getchar();
					getchar();

					return true;
				}

				GetEleOrder(ParaOrder, 0) |= Address;
				GetEleOrder(ParaOrder, 1) &= IntentionalitySuperIndex;
				PutIntentionalityObjectFunction(ParaOrder, GetEleOrder(Range, SSI_Element));
			}
			else {
				IntentionalityCMDRecursionLoginFunction(Domain, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
				GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

				ReleaseElementFunction(EmptyElement, SuperIndexElement);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

				AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

				IntentionalitySingleManageCMDReconstructStreamFunction(UIntElement, IntentionalityElement);

				ReleaseElementFunction(EmptyElement, SuperIndexElement);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::FileAddress;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

				AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

				GetEleOrder(ParaOrder, 0) |= Address;
				GetEleOrder(ParaOrder, 1) &= IntentionalitySuperIndex;
				PutIntentionalityObjectFunction(ParaOrder, GetEleOrder(Range, SSI_Element));

				ZeroElementFunction(EmptyElement, IntentionalityElement);
			}
		}

		std::cout << "Reconstruct File Address?\n";

		std::cout << "1. Yes.\n";

		std::cout << "2. No.\n";

		std::cin >> UInt;

		if (UInt == 1) {
			Element FileAddress;
			Element StringElement;
			NewStringFunction(EmptyElement, StringElement);

			GetEleOrder(ParaOrder, 0) |= Address;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
			ReadIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
			GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::FileAddress;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			std::cout << "Entry Address:\n";

			std::cin >> GetStringElement(StringElement);
			StringToStreamFunction(StringElement, FileAddress);

			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) &= FileAddress;
			PutIntentionalityObjectFunction(ParaOrder, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, StringElement);

			ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);
			ZeroElementFunction(EmptyElement, IntentionalityElement);
		}

		ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);

		return true;
	}

	Map ReconstructSolutionSingleParameterFileCMDMain(&ElementOrderSet, &ElementOrderSet, ReconstructSolutionSingleParameterFileCMDMainFunction);

	bool ReconstructSolutionSingleContextFileCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionSingleCMDMainRange_Code;

		system("cls");

		if (NullElementSetTest(GetEleOrder(Range, SSI_SuperIndex), NullElementSet)) {
			std::cout << "Solution Information Intentionality Not Loaded.\n";

			getchar();
			getchar();

			return true;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element Address;
		NewUIntElementFunction(EmptyElement, Address);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element IntentionalitySuperIndex;
		Element IntentionalityElement;

		Element SuperIndexElement;

		Element ZeroElement;

		unsigned int UInt;

		bool ReconstructState = false;

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ContextFile;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
		SelectIntentionalityObjectFunction(ParaOrder, Address);

		if (GetUIntElement(Address) == UINT_MAX) {
			AddIntentionalityObjectFunction(SuperIndexElement, GetEleOrder(Range, SSI_Element));

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
			SelectIntentionalityObjectFunction(ParaOrder, Address);
		}

		GetEleOrder(ParaOrder, 0) |= Address;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
		ReadIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

		if (NullElementSetTest(IntentionalitySuperIndex, NullElementSet)) {
			std::cout << "Language File Address Intentionality Not Found.\n";

			ReconstructState = true;
		}
		else {
			std::cout << "Reconstruct Intentionality?\n";

			std::cout << "1. Yes.\n";

			std::cout << "2. No.\n";

			std::cin >> UInt;

			if (UInt == 0) {
				ReconstructState = true;
			}
		}

		if (ReconstructState == true) {

			if (!NullElementSetTest(IntentionalitySuperIndex, NullElementSet)) {
				GetEleOrder(ParaOrder, 0) |= Address;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
				GetIntentionalityObjectFunction(ParaOrder, ZeroElement);

				ReleaseElementFunction(EmptyElement, ZeroElement);
			}

			ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);

			std::cout << "Load Or New?\n";

			std::cout << "1. Load.\n";

			std::cout << "2. New.\n";

			std::cin >> UInt;

			if (UInt == 1) {
				std::cout << "Entry Super Index: ";

				std::cin >> GetUIntElement(UIntElement);

				UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, Environment::IntentionalityManager);
				OutTestIntentionalitySuperIndexManagerFunction(ParaOrder, BoolElement);

				if (GetBoolElement(BoolElement) == true) {
					std::cout << "Intentionality Not Found.\n";

					getchar();
					getchar();

					return true;
				}

				GetEleOrder(ParaOrder, 0) |= Address;
				GetEleOrder(ParaOrder, 1) &= IntentionalitySuperIndex;
				PutIntentionalityObjectFunction(ParaOrder, GetEleOrder(Range, SSI_Element));
			}
			else {
				IntentionalityCMDRecursionLoginFunction(Domain, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
				GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

				ReleaseElementFunction(EmptyElement, SuperIndexElement);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

				AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

				IntentionalitySingleManageCMDReconstructStreamFunction(UIntElement, IntentionalityElement);

				ReleaseElementFunction(EmptyElement, SuperIndexElement);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::FileAddress;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

				AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

				GetEleOrder(ParaOrder, 0) |= Address;
				GetEleOrder(ParaOrder, 1) &= IntentionalitySuperIndex;
				PutIntentionalityObjectFunction(ParaOrder, GetEleOrder(Range, SSI_Element));

				ZeroElementFunction(EmptyElement, IntentionalityElement);
			}
		}

		std::cout << "Reconstruct File Address?\n";

		std::cout << "1. Yes.\n";

		std::cout << "2. No.\n";

		std::cin >> UInt;

		if (UInt == 1) {
			Element FileAddress;
			Element StringElement;
			NewStringFunction(EmptyElement, StringElement);

			GetEleOrder(ParaOrder, 0) |= Address;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
			ReadIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
			GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::FileAddress;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			std::cout << "Entry Address:\n";

			std::cin >> GetStringElement(StringElement);
			StringToStreamFunction(StringElement, FileAddress);

			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) &= FileAddress;
			PutIntentionalityObjectFunction(ParaOrder, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, StringElement);

			ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);
			ZeroElementFunction(EmptyElement, IntentionalityElement);
		}

		ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);

		return true;
	}

	Map ReconstructSolutionSingleContextFileCMDMain(&ElementOrderSet, &ElementOrderSet, ReconstructSolutionSingleContextFileCMDMainFunction);

	bool SolutionSingleCompileCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionSingleCMDMainRange_Code;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = UINT_MAX;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element SuperIndexElement;

		Element StreamElement;

		Element FstreamElement;
		NewFstreamFunction(EmptyElement, FstreamElement);

		Element IntentionalitySuperIndex;
		Element IntentionalityElement;

		Element SolutionExplain;

		Element CannedSuperIndex;
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
		UIntToSuperIndexFunction(UIntElement, CannedSuperIndex);

		Element AddressSuperIndex;
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::FileAddress;
		UIntToSuperIndexFunction(UIntElement, AddressSuperIndex);

		NewSolutionLanguageExplainManagerFunction(EmptyElement, SolutionExplain);

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::LanguageFile;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		ReleaseElementFunction(EmptyElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
		ReadIntentionalityObjectFunction(ParaOrder, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
		GetEleOrder(ParaOrder, 1) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

		ZeroElementFunction(EmptyElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= AddressSuperIndex;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		ReadIntentionalityObjectFunction(ParaOrder, StreamElement);

		OpenFstreamFunction(StreamElement, FstreamElement);

		ZeroElementFunction(EmptyElement, StreamElement);

		ZeroElementFunction(EmptyElement, IntentionalityElement);

		FstreamConstructSolutionLanguageExplainManagerMapFunction(FstreamElement, SolutionExplain);

		CloseFstreamFunction(EmptyElement, FstreamElement);

		ReleaseElementFunction(EmptyElement, SuperIndexElement);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ParameterFile;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		ReleaseElementFunction(EmptyElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
		ReadIntentionalityObjectFunction(ParaOrder, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
		GetEleOrder(ParaOrder, 1) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

		ZeroElementFunction(EmptyElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= AddressSuperIndex;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		ReadIntentionalityObjectFunction(ParaOrder, StreamElement);

		OpenFstreamFunction(StreamElement, FstreamElement);

		FstreamConstructSolutionInformationFunction(FstreamElement, SolutionExplain);

		CloseFstreamFunction(EmptyElement, FstreamElement);

		ZeroElementFunction(EmptyElement, StreamElement);

		ZeroElementFunction(EmptyElement, IntentionalityElement);

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ContextFile;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		ReleaseElementFunction(EmptyElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
		ReadIntentionalityObjectFunction(ParaOrder, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
		GetEleOrder(ParaOrder, 1) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

		ZeroElementFunction(EmptyElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= AddressSuperIndex;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		ReadIntentionalityObjectFunction(ParaOrder, StreamElement);

		ZeroElementFunction(EmptyElement, IntentionalityElement);

		OpenFstreamFunction(StreamElement, FstreamElement);

		FstreamReadSolutionLanguageContextDictionariesFunction(FstreamElement, SolutionExplain);

		CloseFstreamFunction(EmptyElement, FstreamElement);

		ZeroElementFunction(EmptyElement, StreamElement);

		ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SolutionExplain);

		return true;
	}

	Map SolutionSingleCompileCMDMain(&ElementOrderSet, &ElementOrderSet, SolutionSingleCompileCMDMainFunction);

	bool SolutionSingleShowCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionSingleCMDMainRange_Code;

		system("cls");

		if (NullElementSetTest(GetEleOrder(Range, SS_SuperIndex), NullElementSet)) {
			std::cout << "Solutio Not Load.\n";

			getchar();
			getchar();

			return true;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element SuperIndexElement;

		Element IntentionalitySuperIndex;
		Element IntentionalityElement;

		Element ShowSuperIndex;
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
		UIntToSuperIndexFunction(UIntElement, ShowSuperIndex);

		Element StreamElement;

		const char* ShowTitle[8] = {
			"Before/First Map:\n",
			"After/Secound Map:\n",
			"Before Parameter:\n",
			"After Parameter:\n",
			"Login Parameter:\n",
			"Logout Parameter:\n",
			"Before Context:\n",
			"After Context:\n"
		};

		unsigned int IntentionalityIndex[8] = {
			IntentionalitySuperIndex::SBRQAFM,
			IntentionalitySuperIndex::SARQAFM,
			IntentionalitySuperIndex::SRBPI,
			IntentionalitySuperIndex::SRAPI,
			IntentionalitySuperIndex::SLIPI,
			IntentionalitySuperIndex::SLOPI,
			IntentionalitySuperIndex::SRBCI,
			IntentionalitySuperIndex::SRACI
		};

		const char* ShowTitle2[3] = {
			"Language File Intentionality:\n",
			"Parameter File Intentionality:\n",
			"Context File Intentionality:\n"
		};

		unsigned int IntentionalityIndex2[3] = {
			IntentionalitySuperIndex::LanguageFile,
			IntentionalitySuperIndex::ParameterFile,
			IntentionalitySuperIndex::ContextFile
		};

		std::cout << "Solution Intentionality:\n";

		SuperIndexToUIntFunction(GetEleOrder(Range, SS_SuperIndex), UIntElement);

		std::cout << "Super Index: " << GetUIntElement(UIntElement) << " ";

		GetEleOrder(ParaOrder, 0) |= ShowSuperIndex;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SS_Element);
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SS_Element);
		ReadIntentionalityObjectFunction(ParaOrder, StreamElement);

		if (NullElementSetTest(StreamElement, NullElementSet)) {
			std::cout << "Show: The Intentionality Object didn't have Show Stream Intentionality.\n";
		}
		else {
			std::cout << "Show: " << StreamElement.KeySpace << std::endl;
		}

		std::cout << std::endl;

		ZeroElementFunction(EmptyElement, StreamElement);

		std::cout << "Solution Information Intentionality:\n";

		if (NullElementSetTest(GetEleOrder(Range, SSI_SuperIndex), NullElementSet)) {
			std::cout << "Solution Information Intentionality Not Found.\n";

			getchar();
			getchar();

			return true;
		}

		SuperIndexToUIntFunction(GetEleOrder(Range, SSI_SuperIndex), UIntElement);

		std::cout << "Super Index: " << GetUIntElement(UIntElement) << " ";

		GetEleOrder(ParaOrder, 0) |= ShowSuperIndex;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
		ReadIntentionalityObjectFunction(ParaOrder, StreamElement);

		if (NullElementSetTest(StreamElement, NullElementSet)) {
			std::cout << "Show: The Intentionality Object didn't have Show Stream Intentionality.\n";
		}
		else {
			std::cout << "Show: " << StreamElement.KeySpace << std::endl;
		}

		ZeroElementFunction(EmptyElement, StreamElement);

		std::cout << std::endl << std::endl;

		unsigned int midI;

		for (midI = 0; midI < 8; midI++) {

			std::cout << ShowTitle[midI];

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalityIndex[midI];
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			Element* EleTest = &GetEleOrder(Range, SSI_Element);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			if (GetUIntElement(UIntElement) == UINT_MAX) {
				std::cout << "\tIntentionality Not Found.\n\n";

				continue;
			}

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
			ReadIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

			if (IntentionalitySuperIndex.Size == 0) {

				std::cout << "\tIntentionality Not Found.\n\n";

				continue;
			}

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
			GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

			SuperIndexToUIntFunction(IntentionalitySuperIndex, UIntElement);

			std::cout << "\tSuper Index: " << GetUIntElement(UIntElement) << " ";

			GetEleOrder(ParaOrder, 0) |= ShowSuperIndex;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			ReadIntentionalityObjectFunction(ParaOrder, StreamElement);

			if (NullElementSetTest(StreamElement, NullElementSet)) {
				std::cout << "Show: The Intentionality Object didn't have Show Stream Intentionality.\n";
			}
			else {
				std::cout << "Show: " << StreamElement.KeySpace << std::endl;
			}

			ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);
			ZeroElementFunction(EmptyElement, IntentionalityElement);
			ZeroElementFunction(EmptyElement, StreamElement);

			std::cout << std::endl;
		}

		for (midI = 0; midI < 3; midI++) {

			std::cout << ShowTitle2[midI];

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalityIndex2[midI];
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			if (GetUIntElement(UIntElement) == UINT_MAX) {
				std::cout << "\tIntentionality Not Found.\n\n";

				continue;
			}

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, SSI_Element);
			ReadIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

			if (IntentionalitySuperIndex.Size == 0) {

				std::cout << "\tIntentionality Not Found.\n\n";

				continue;
			}

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
			GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

			SuperIndexToUIntFunction(IntentionalitySuperIndex, UIntElement);

			std::cout << "\tSuper Index: " << GetUIntElement(UIntElement) << " ";

			GetEleOrder(ParaOrder, 0) |= ShowSuperIndex;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			ReadIntentionalityObjectFunction(ParaOrder, StreamElement);

			if (NullElementSetTest(StreamElement, NullElementSet)) {
				std::cout << "Show: The Intentionality Object didn't have Show Stream Intentionality.\n";
			}
			else {
				std::cout << "Show: " << StreamElement.KeySpace << std::endl;
			}

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::FileAddress;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			ReadIntentionalityObjectFunction(ParaOrder, StreamElement);

			if (NullElementSetTest(StreamElement, NullElementSet)) {
				std::cout << "\tAddress File Empty.\n";
			}
			else {
				std::cout << "\tAddress: " << StreamElement.KeySpace << std::endl;
			}

			ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);
			ZeroElementFunction(EmptyElement, IntentionalityElement);
			ZeroElementFunction(EmptyElement, StreamElement);

			std::cout << std::endl;
		}

		getchar();
		getchar();

		return true;
	}

	Map SolutionSingleShowCMDMain(&ElementOrderSet, &ElementOrderSet, SolutionSingleShowCMDMainFunction);

	bool SolutionSingleCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here Is The List About Single Solution Element.\n";

		std::cout << " 1. Load Solution Element.\n";

		std::cout << " 2. Solution Element Intentionality Test.\n";

		std::cout << " 3. Reconstruct Solution Element Main Intentionality.\n";

		std::cout << " 4. Opreate Solution Element First Map.\n";

		std::cout << " 5. Opreate Solution Element Secound Map.\n";

		std::cout << " 6. Reconstruct Solution Before Parameter Intentionality.\n";

		std::cout << " 7. Reconstruct Solution After Parameter Intentionality.\n";

		std::cout << " 8. Reconstruct Solution Login Parameter Intentionality.\n";

		std::cout << " 9. Reconstruct Solution Logout Parameter Intentionality.\n";

		std::cout << "10. Reconstruct Solution Before Context Intentionality.\n";

		std::cout << "11. Reconstruct Solution After Context Intentionality.\n";

		std::cout << "12. Reconstruct Solution Language File.\n";

		std::cout << "13. Reconstruct Solution Parameter File.\n";

		std::cout << "14. Reconstruct Solution Context File.\n";

		std::cout << "15. Show Solution Element Intentionality.\n";

		std::cout << "16. Compile Solution Intentionality.\n";

		std::cout << "17. Return.\n";

		return true;
	}

	Map SolutionSingleCMDMainPrintf(&NullElementSet, &NullElementSet, SolutionSingleCMDMainPrintfFunction);

	bool SolutionSingleCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionSingleCMDMainRange_Code;

		unsigned int SwitchUInt;
		
		bool WhileState = true;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 5;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		NewBoolElementFunction(EmptyElement, GetEleOrder(ParaOrder, FirstMapSelect));

		while (WhileState) {
			SolutionSingleCMDMainPrintfFunction(EmptyElement, EmptyElement);

			std::cin >> SwitchUInt;

			switch (SwitchUInt) {
			case 1:

				LoadSolutionSingleCMDMainFunction(Domain, ParaOrder);

				break;

			case 2:

				SolutionSingleTestCMDMainFunction(Domain, ParaOrder);

				break;

			case 3:

				ReconstructSolutionSingleCMDMainFunction(Domain, ParaOrder);

				break;

			case 4:
				
				GetBoolElement(GetEleOrder(ParaOrder, FirstMapSelect)) = true;

				SolutionSingleSelectMapCMDMainFunction(Domain, ParaOrder);

				break;

			case 5:

				GetBoolElement(GetEleOrder(ParaOrder, FirstMapSelect)) = false;

				SolutionSingleSelectMapCMDMainFunction(Domain, ParaOrder);

				break;

			case 6:

				ReconstructSolutionSingleBeforeParameterCMDMainFunction(Domain, ParaOrder);

				break;

			case 7:

				ReconstructSolutionSingleAfterParameterCMDMainFunction(Domain, ParaOrder);

				break;

			case 8:

				ReconstructSolutionSingleLoginParameterCMDMainFunction(Domain, ParaOrder);

				break;

			case 9:

				ReconstructSolutionSingleLogoutParameterCMDMainFunction(Domain, ParaOrder);

				break;

			case 10:

				ReconstructSolutionSingleBeforeContextCMDMainFunction(Domain, ParaOrder);

				break;

			case 11:

				ReconstructSolutionSingleAfterContextCMDMainFunction(Domain, ParaOrder);

				break;

			case 12:

				ReconstructSolutionSingleLanguageFileCMDMainFunction(Domain, ParaOrder);

				break;

			case 13:

				ReconstructSolutionSingleParameterFileCMDMainFunction(Domain, ParaOrder);

				break;

			case 14:

				ReconstructSolutionSingleContextFileCMDMainFunction(Domain, ParaOrder);

				break;

			case 15:

				SolutionSingleShowCMDMainFunction(Domain, ParaOrder);

				break;

			default:

				WhileState = false;

				break;
			}
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(ParaOrder, SS_SuperIndex));
		ReleaseElementFunction(EmptyElement, GetEleOrder(ParaOrder, SSI_SuperIndex));

		ReleaseElementFunction(EmptyElement, GetEleOrder(ParaOrder, FirstMapSelect));

		return true;
	}

	Map SolutionSingleCMDMain(&ElementOrderSet, &NullElementSet, SolutionSingleCMDMainFunction);

	bool SolutionSingleMapShowCMDMainFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element SuperIndexElement;
		Element StreamElement;

		Element IntentionalitySuperIndex;
		Element IntentionalityElement;

		Element ShowSuperIndex;
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
		UIntToSuperIndexFunction(UIntElement, ShowSuperIndex);

		const char* ShowTitle[4] = {
			"Map Information:\n",
			"State Information:\n",
			"Inlink Information:\n",
			"Parameter Information:\n"
		};

		unsigned int IntentionalityIndex[4] = {
			IntentionalitySuperIndex::QAFMSMI,
			IntentionalitySuperIndex::QAFMSNSI,
			IntentionalitySuperIndex::QAFMSILI,
			IntentionalitySuperIndex::QAFMSDI
		};

		system("cls");

		SuperIndexToUIntFunction(GetEleOrder(Range, 0), UIntElement);
		std::cout << "Super Index: " << GetUIntElement(UIntElement) << " Show: ";

		GetEleOrder(ParaOrder, 0) |= ShowSuperIndex;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 1);
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 1);
		ReadIntentionalityObjectFunction(ParaOrder, StreamElement);

		std::cout << StreamElement.KeySpace << std::endl;

		std::cout << std::endl;

		ZeroElementFunction(EmptyElement, StreamElement);

		for (unsigned int midI = 0; midI < 4; midI++) {

			std::cout << ShowTitle[midI];

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalityIndex[midI];
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 1);
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			if (GetUIntElement(UIntElement) == UINT_MAX) {
				std::cout << "\tIntentionality Not Found.\n\n";

				continue;
			}

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 1);
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 1);
			ReadIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

			if (IntentionalitySuperIndex.Size == 0) {

				std::cout << "\tIntentionality Not Found.\n\n";

				continue;
			}

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
			GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

			SuperIndexToUIntFunction(IntentionalitySuperIndex, UIntElement);

			std::cout << "\tSuper Index: " << GetUIntElement(UIntElement) << " ";

			GetEleOrder(ParaOrder, 0) |= ShowSuperIndex;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			ReadIntentionalityObjectFunction(ParaOrder, StreamElement);

			if (NullElementSetTest(StreamElement, NullElementSet)) {
				std::cout << "Show: The Intentionality Object didn't have Show Stream Intentionality.\n";
			}
			else {
				std::cout << "Show: " << StreamElement.KeySpace << std::endl;
			}

			ZeroElementFunction(EmptyElement, IntentionalitySuperIndex);
			ZeroElementFunction(EmptyElement, IntentionalityElement);
			ZeroElementFunction(EmptyElement, StreamElement);

			std::cout << std::endl;
		}

		getchar();
		getchar();

		return true;
	}

	bool ReconstructSolutionSingleMapMapInformationCMDMainFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element Address;
		NewUIntElementFunction(EmptyElement, Address);

		Element OperateAddress;
		NewUIntElementFunction(EmptyElement, OperateAddress);

		Element SuperIndexElement;

		Element IntentionalitySuperIndex;
		Element IntentionalityElement;

		Element SuperIndexElement1;
		Element SuperIndexElement2;

		unsigned int UInt;

		std::cout << "Load And Add, Or Return?\n";

		std::cout << "1. Load.\n";

		std::cout << "2. Add.\n";

		std::cout << "3. Return.\n";

		std::cin >> UInt;

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSMI;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 1);
		SelectIntentionalityObjectFunction(ParaOrder, OperateAddress);

		if (UInt == 1 || UInt == 2) {
			if (GetUIntElement(OperateAddress) == UINT_MAX) {
				AddIntentionalityObjectFunction(SuperIndexElement, GetEleOrder(Range, 1));

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 1);
				SelectIntentionalityObjectFunction(ParaOrder, OperateAddress);
			}
			else {
				GetEleOrder(ParaOrder, 0) |= OperateAddress;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 1);
				GetIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

				ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);
			}
		}
		else {
			return true;
		}

		bool SuccessState = true;

		if (UInt == 1) {
			do {
				std::cout << "Entry Super Index: ";

				std::cin >> GetUIntElement(UIntElement);

				UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, Environment::IntentionalityManager);
				OutTestIntentionalitySuperIndexManagerFunction(ParaOrder, BoolElement);

				if (GetBoolElement(BoolElement) == true) {
					std::cout << "Intentionality Not Found.\n";

					getchar();
					getchar();

					SuccessState = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
				GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

				ReleaseElementFunction(EmptyElement, SuperIndexElement);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				SelectIntentionalityObjectFunction(ParaOrder, Address);

				if (GetUIntElement(Address) == UINT_MAX) {
					std::cout << "Intentionality E_Belong_S Not Found.\n";

					getchar();
					getchar();

					ZeroElementFunction(EmptyElement, IntentionalityElement);

					SuccessState = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= Address;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				ReadIntentionalityObjectFunction(ParaOrder, SuperIndexElement1);

				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSMI;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement2);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement1;
				GetEleOrder(ParaOrder, 1) |= SuperIndexElement2;
				ElementEqualFunction(ParaOrder, BoolElement);

				ZeroElementFunction(EmptyElement, SuperIndexElement1);

				if (GetBoolElement(BoolElement) == false) {
					std::cout << "E_Belong_S Intentionality Mismatch.\n";

					getchar();
					getchar();

					ZeroElementFunction(EmptyElement, IntentionalityElement);

					SuccessState = false;

					break;
				}

				ZeroElementFunction(EmptyElement, IntentionalityElement);

			} while (0);
		}
		else {
			IntentionalityCMDRecursionLoginFunction(Domain, IntentionalitySuperIndex);

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
			GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			IntentionalitySingleManageCMDReconstructStreamFunction(UIntElement, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, Address);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSMI;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			GetEleOrder(ParaOrder, 0) |= Address;
			GetEleOrder(ParaOrder, 1) &= SuperIndexElement;
			PutIntentionalityObjectFunction(ParaOrder, IntentionalityElement);

			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			ZeroElementFunction(EmptyElement, IntentionalityElement);
		}

		if (SuccessState == false) {
			return true;
		}

		GetEleOrder(ParaOrder, 0) |= OperateAddress;
		GetEleOrder(ParaOrder, 1) &= IntentionalitySuperIndex;
		PutIntentionalityObjectFunction(ParaOrder, GetEleOrder(Range, 1));

		return true;
	}

	bool ReconstructSolutionSingleMapStateInformationCMDMainFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element Address;
		NewUIntElementFunction(EmptyElement, Address);

		Element OperateAddress;
		NewUIntElementFunction(EmptyElement, OperateAddress);

		Element SuperIndexElement;

		Element IntentionalitySuperIndex;
		Element IntentionalityElement;

		Element SuperIndexElement1;
		Element SuperIndexElement2;

		unsigned int UInt;

		std::cout << "Load And Add, Or Return?\n";

		std::cout << "1. Load.\n";

		std::cout << "2. Add.\n";

		std::cout << "3. Return.\n";

		std::cin >> UInt;

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSNSI;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 1);
		SelectIntentionalityObjectFunction(ParaOrder, OperateAddress);

		if (UInt == 1 || UInt == 2) {
			if (GetUIntElement(OperateAddress) == UINT_MAX) {
				AddIntentionalityObjectFunction(SuperIndexElement, GetEleOrder(Range, 1));

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 1);
				SelectIntentionalityObjectFunction(ParaOrder, OperateAddress);
			}
			else {
				GetEleOrder(ParaOrder, 0) |= OperateAddress;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 1);
				GetIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

				ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);
			}
		}
		else {
			return true;
		}

		bool SuccessState = true;

		if (UInt == 1) {
			do {
				std::cout << "Entry Super Index: ";

				std::cin >> GetUIntElement(UIntElement);

				UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, Environment::IntentionalityManager);
				OutTestIntentionalitySuperIndexManagerFunction(ParaOrder, BoolElement);

				if (GetBoolElement(BoolElement) == true) {
					std::cout << "Intentionality Not Found.\n";

					getchar();
					getchar();

					SuccessState = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
				GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

				ReleaseElementFunction(EmptyElement, SuperIndexElement);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				SelectIntentionalityObjectFunction(ParaOrder, Address);

				if (GetUIntElement(Address) == UINT_MAX) {
					std::cout << "Intentionality E_Belong_S Not Found.\n";

					getchar();
					getchar();

					ZeroElementFunction(EmptyElement, IntentionalityElement);

					SuccessState = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= Address;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				ReadIntentionalityObjectFunction(ParaOrder, SuperIndexElement1);

				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSNSI;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement2);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement1;
				GetEleOrder(ParaOrder, 1) |= SuperIndexElement2;
				ElementEqualFunction(ParaOrder, BoolElement);

				ZeroElementFunction(EmptyElement, SuperIndexElement1);

				if (GetBoolElement(BoolElement) == false) {
					std::cout << "E_Belong_S Intentionality Mismatch.\n";

					getchar();
					getchar();

					ZeroElementFunction(EmptyElement, IntentionalityElement);

					SuccessState = false;

					break;
				}

				ZeroElementFunction(EmptyElement, IntentionalityElement);

			} while (0);
		}
		else {
			IntentionalityCMDRecursionLoginFunction(Domain, IntentionalitySuperIndex);

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
			GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			IntentionalitySingleManageCMDReconstructStreamFunction(UIntElement, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, Address);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSNSI;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			GetEleOrder(ParaOrder, 0) |= Address;
			GetEleOrder(ParaOrder, 1) &= SuperIndexElement;
			PutIntentionalityObjectFunction(ParaOrder, IntentionalityElement);

			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			ZeroElementFunction(EmptyElement, IntentionalityElement);
		}

		if (SuccessState == false) {
			return true;
		}

		GetEleOrder(ParaOrder, 0) |= OperateAddress;
		GetEleOrder(ParaOrder, 1) &= IntentionalitySuperIndex;
		PutIntentionalityObjectFunction(ParaOrder, GetEleOrder(Range, 1));

		return true;
	}

	bool ReconstructSolutionSingleMapInlinkInformationCMDMainFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element Address;
		NewUIntElementFunction(EmptyElement, Address);

		Element OperateAddress;
		NewUIntElementFunction(EmptyElement, OperateAddress);

		Element SuperIndexElement;

		Element IntentionalitySuperIndex;
		Element IntentionalityElement;

		Element SuperIndexElement1;
		Element SuperIndexElement2;

		unsigned int UInt;

		std::cout << "Load And Add, Or Return?\n";

		std::cout << "1. Load.\n";

		std::cout << "2. Add.\n";

		std::cout << "3. Return.\n";

		std::cin >> UInt;

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSILI;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 1);
		SelectIntentionalityObjectFunction(ParaOrder, OperateAddress);

		if (UInt == 1 || UInt == 2) {
			if (GetUIntElement(OperateAddress) == UINT_MAX) {
				AddIntentionalityObjectFunction(SuperIndexElement, GetEleOrder(Range, 1));

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 1);
				SelectIntentionalityObjectFunction(ParaOrder, OperateAddress);
			}
			else {
				GetEleOrder(ParaOrder, 0) |= OperateAddress;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 1);
				GetIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

				ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);
			}
		}
		else {
			return true;
		}

		bool SuccessState = true;

		if (UInt == 1) {
			do {
				std::cout << "Entry Super Index: ";

				std::cin >> GetUIntElement(UIntElement);

				UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, Environment::IntentionalityManager);
				OutTestIntentionalitySuperIndexManagerFunction(ParaOrder, BoolElement);

				if (GetBoolElement(BoolElement) == true) {
					std::cout << "Intentionality Not Found.\n";

					getchar();
					getchar();

					SuccessState = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
				GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

				ReleaseElementFunction(EmptyElement, SuperIndexElement);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				SelectIntentionalityObjectFunction(ParaOrder, Address);

				if (GetUIntElement(Address) == UINT_MAX) {
					std::cout << "Intentionality E_Belong_S Not Found.\n";

					getchar();
					getchar();

					ZeroElementFunction(EmptyElement, IntentionalityElement);

					SuccessState = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= Address;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				ReadIntentionalityObjectFunction(ParaOrder, SuperIndexElement1);

				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSILI;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement2);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement1;
				GetEleOrder(ParaOrder, 1) |= SuperIndexElement2;
				ElementEqualFunction(ParaOrder, BoolElement);

				ZeroElementFunction(EmptyElement, SuperIndexElement1);

				if (GetBoolElement(BoolElement) == false) {
					std::cout << "E_Belong_S Intentionality Mismatch.\n";

					getchar();
					getchar();

					ZeroElementFunction(EmptyElement, IntentionalityElement);

					SuccessState = false;

					break;
				}

				ZeroElementFunction(EmptyElement, IntentionalityElement);

			} while (0);
		}
		else {
			IntentionalityCMDRecursionLoginFunction(Domain, IntentionalitySuperIndex);

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
			GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			IntentionalitySingleManageCMDReconstructStreamFunction(UIntElement, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, Address);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSILI;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			GetEleOrder(ParaOrder, 0) |= Address;
			GetEleOrder(ParaOrder, 1) &= SuperIndexElement;
			PutIntentionalityObjectFunction(ParaOrder, IntentionalityElement);

			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			ZeroElementFunction(EmptyElement, IntentionalityElement);
		}

		if (SuccessState == false) {
			return true;
		}

		GetEleOrder(ParaOrder, 0) |= OperateAddress;
		GetEleOrder(ParaOrder, 1) &= IntentionalitySuperIndex;
		PutIntentionalityObjectFunction(ParaOrder, GetEleOrder(Range, 1));

		return true;
	}

	bool ReconstructSolutionSingleMapParameterInformationCMDMainFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element Address;
		NewUIntElementFunction(EmptyElement, Address);

		Element OperateAddress;
		NewUIntElementFunction(EmptyElement, OperateAddress);

		Element SuperIndexElement;

		Element IntentionalitySuperIndex;
		Element IntentionalityElement;

		Element SuperIndexElement1;
		Element SuperIndexElement2;

		unsigned int UInt;

		std::cout << "Load And Add, Or Return?\n";

		std::cout << "1. Load.\n";

		std::cout << "2. Add.\n";

		std::cout << "3. Return.\n";

		std::cin >> UInt;

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSDI;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 1);
		SelectIntentionalityObjectFunction(ParaOrder, OperateAddress);

		if (UInt == 1 || UInt == 2) {
			if (GetUIntElement(OperateAddress) == UINT_MAX) {
				AddIntentionalityObjectFunction(SuperIndexElement, GetEleOrder(Range, 1));

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 1);
				SelectIntentionalityObjectFunction(ParaOrder, OperateAddress);
			}
			else {
				GetEleOrder(ParaOrder, 0) |= OperateAddress;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 1);
				GetIntentionalityObjectFunction(ParaOrder, IntentionalitySuperIndex);

				ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);
			}
		}
		else {
			return true;
		}

		bool SuccessState = true;

		if (UInt == 1) {
			do {
				std::cout << "Entry Super Index: ";

				std::cin >> GetUIntElement(UIntElement);

				UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

				GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, Environment::IntentionalityManager);
				OutTestIntentionalitySuperIndexManagerFunction(ParaOrder, BoolElement);

				if (GetBoolElement(BoolElement) == true) {
					std::cout << "Intentionality Not Found.\n";

					getchar();
					getchar();

					SuccessState = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
				GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

				ReleaseElementFunction(EmptyElement, SuperIndexElement);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				SelectIntentionalityObjectFunction(ParaOrder, Address);

				if (GetUIntElement(Address) == UINT_MAX) {
					std::cout << "Intentionality E_Belong_S Not Found.\n";

					getchar();
					getchar();

					ZeroElementFunction(EmptyElement, IntentionalityElement);

					SuccessState = false;

					break;
				}

				GetEleOrder(ParaOrder, 0) |= Address;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				ReadIntentionalityObjectFunction(ParaOrder, SuperIndexElement1);

				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSDI;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement2);

				GetEleOrder(ParaOrder, 0) |= SuperIndexElement1;
				GetEleOrder(ParaOrder, 1) |= SuperIndexElement2;
				ElementEqualFunction(ParaOrder, BoolElement);

				ZeroElementFunction(EmptyElement, SuperIndexElement1);

				if (GetBoolElement(BoolElement) == false) {
					std::cout << "E_Belong_S Intentionality Mismatch.\n";

					getchar();
					getchar();

					ZeroElementFunction(EmptyElement, IntentionalityElement);

					SuccessState = false;

					break;
				}

				ZeroElementFunction(EmptyElement, IntentionalityElement);

			} while (0);
		}
		else {
			IntentionalityCMDRecursionLoginFunction(Domain, IntentionalitySuperIndex);

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
			GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			IntentionalitySingleManageCMDReconstructStreamFunction(UIntElement, IntentionalityElement);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::E_Belong_S;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, Address);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::QAFMSDI;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			GetEleOrder(ParaOrder, 0) |= Address;
			GetEleOrder(ParaOrder, 1) &= SuperIndexElement;
			PutIntentionalityObjectFunction(ParaOrder, IntentionalityElement);

			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityElement);

			ZeroElementFunction(EmptyElement, IntentionalityElement);
		}

		if (SuccessState == false) {
			return true;
		}

		GetEleOrder(ParaOrder, 0) |= OperateAddress;
		GetEleOrder(ParaOrder, 1) &= IntentionalitySuperIndex;
		PutIntentionalityObjectFunction(ParaOrder, GetEleOrder(Range, 1));

		return true;
	}

	bool SolutionSingleMapCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here Is The List Of Solution Single Map.\n";

		std::cout << "1. Show Solution Single Map.\n";

		std::cout << "2. Update Solution Struct Map Information Intentionality.\n";

		std::cout << "3. Update Solution Struct Node State Intentionality.\n";

		std::cout << "4. Update Solution Struct Inside Link Intentionality.\n";

		std::cout << "5. Update Solution Struct Node Domain Intentionality.\n";

		std::cout << "6. Return.\n";

		return true;
	}

	Map SolutionSingleMapCMDMainPrintf(&NullElementSet, &NullElementSet, SolutionSingleMapCMDMainPrintfFunction);

	bool SolutionSingleMapCMDMainFunction(Element& Domain, Element& Range)
	{
		unsigned int SwitchUInt;
		
		bool WhileState = true;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element RangePair;
		NewOrderedPairFunction(EmptyElement, RangePair);

		GetEleOrder(RangePair, 0) |= Range;

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
		GetEleOrder(ParaOrder, 1) |= Range;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(RangePair, 1));

		while (WhileState) {
			
			SolutionSingleMapCMDMainPrintfFunction(EmptyElement, EmptyElement);

			std::cin >> SwitchUInt;

			switch (SwitchUInt) {

			case 1:

				SolutionSingleMapShowCMDMainFunction(Domain, RangePair);

				break;

			case 2:

				ReconstructSolutionSingleMapMapInformationCMDMainFunction(Domain, RangePair);

				break;

			case 3:

				ReconstructSolutionSingleMapStateInformationCMDMainFunction(Domain, RangePair);

				break;

			case 4:

				ReconstructSolutionSingleMapInlinkInformationCMDMainFunction(Domain, RangePair);

				break;

			case 5:

				ReconstructSolutionSingleMapParameterInformationCMDMainFunction(Domain, RangePair);

				break;

			default:

				WhileState = false;

				break;
			}
		}

		return true;
	}

	Map SolutionSingleMapCMDMain(&ElementOrderSet, &SuperIndexSet, SolutionSingleMapCMDMainFunction);
}