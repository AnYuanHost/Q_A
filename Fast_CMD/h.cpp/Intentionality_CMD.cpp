#include"Intentionality_CMD.h"

namespace Q_A {

	bool InitializeIntentionalityManageFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalityCreater;

		CreateSuperIndexManagerIntentionalityFunction(EmptyElement, EmptyElement);

		CreateFirstEmptyOrderIntentionalityFunction(EmptyElement, EmptyElement);

		CreateCannedDataIntentionalityObjectFunction(EmptyElement, EmptyElement);

		CreateSuperIndexIntentionalityDictionariesFunction(EmptyElement, EmptyElement);

		return true;
	}

	Map InitializeIntentionalityManage(&NullElementSet, &NullElementSet, InitializeIntentionalityManageFunction);

	bool IntentionalityCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here is the list of related operations related for intentionality.\n";

		std::cout << "1. Intentionality Manager CMD.\n";

		std::cout << "2. Return.\n";

		return true;
	}

	Map IntentionalityCMDMainPrintf(&ElementOrderSet, &NullElementSet, IntentionalityCMDMainPrintfFunction);

	bool IntentionalityCMDMainFunction(Element& Domain, Element& Range)
	{
		unsigned int SwitchIndex;

		bool WhileState = true;

		while (WhileState) {

			IntentionalityCMDMainPrintfFunction(EmptyElement, EmptyElement);

			std::cin >> SwitchIndex;

			switch (SwitchIndex) {
			case 1:
				IntentionalityManageMainFunction(Domain, EmptyElement);
				break;
			default:
				WhileState = false;
				break;
			}

		}

		return true;
	}

	Map IntentionalityCMDMain(&ElementOrderSet, &NullElementSet, IntentionalityCMDMainFunction);

	bool IntentionalityCMDLoginMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "A SuperIndex will be assigned and presented through the corresponding UInt.\n";

		return true;
	}

	Map IntentionalityCMDLoginMainPrintf(&NullElementSet, &NullElementSet, IntentionalityCMDLoginMainPrintfFunction);

	bool IntentionalityCMDLoginMainFunction(Element& Domain, Element& Range)
	{
		IntentionalityCMDLoginMainPrintfFunction(EmptyElement, EmptyElement);

		Element LoginSuperIndex;

		IntentionalityCMDRecursionLoginFunction(Domain, LoginSuperIndex);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		SuperIndexToUIntFunction(LoginSuperIndex, UIntElement);

		std::cout << "UInt: " << GetUIntElement(UIntElement);

		getchar();
		getchar();

		return true;
	}

	Map IntentionalityCMDLoginMain(&ElementOrderSet, &NullElementSet, IntentionalityCMDLoginMainFunction);

	bool IntentionalityCMDRecursionLoginFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndexManager_Struct;
		using namespace IntentionalitySuperIndexManagerLoginFeature;

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element LogoutSuperIndex;

		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);

			Element _8BitElement;
			New8BitElementFunction(EmptyElement, _8BitElement);

			Element SystemSubEESSuperIndex;
			GetUIntElement(UIntElement) = 0;
			UIntToSuperIndexFunction(UIntElement, SystemSubEESSuperIndex);

			Element IntentionalityManager;

			Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_IntentionalityAllotor;

			GetEleOrder(ParaOrder, 0) |= SystemSubEESSuperIndex;
			GetEleOrder(ParaOrder, 1) |= _8BitElement;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityManager);

			Element PageIndex;
			NewUIntElementFunction(EmptyElement, PageIndex);

			IntentionalitySuperIndexManagerWeightedScreenFunction(IntentionalityManager, PageIndex);

			Element ActivePage;
			ActivePage |= GetEleOrder(GetEleOrder(GetEleOrder(IntentionalityManager, ISIManager_PageOrder), GetUIntElement(PageIndex)), ISIMPage_Page);

			Element PageLoginIndex;
			NewUIntElementFunction(EmptyElement, PageLoginIndex);

			IntentionalityEmptyOrderWeightedScreenFunction(ActivePage, PageLoginIndex);

			Element LoginFeature;

			GetEleOrder(ParaOrder, 0) |= IntentionalityManager;
			GetEleOrder(ParaOrder, 1) |= PageIndex;
			GetEleOrder(ParaOrder, 2) |= PageLoginIndex;

			NewIntentionalitySuperIndexManagerLoginFeatureFunction(ParaOrder, LoginFeature);

			if (GetBoolElement(GetEleOrder(LoginFeature, ISIMLF_MergeOrder)) == false) {
				Element NewSuperIndex;

				if (!GetBoolElement(GetEleOrder(LoginFeature, ISIMLF_PageEnd)) &&
					GetBoolElement(GetEleOrder(LoginFeature, ISIMLF_End))) {
					SuperIndexSuccessFunction(GetEleOrder(ActivePage, GetUIntElement(PageLoginIndex)), NewSuperIndex);

					CopyElementFunction(NewSuperIndex, Range);

					ReleaseElementFunction(EmptyElement, GetEleOrder(ActivePage, GetUIntElement(PageLoginIndex)));

					Element NextPage;
					NextPage |= GetEleOrder(GetEleOrder(GetEleOrder(IntentionalityManager, ISIManager_PageOrder), GetUIntElement(PageLoginIndex)), ISIMPage_Page);

					ReleaseElementFunction(EmptyElement, GetEleOrder(NextPage, 1));
					CopyElementFunction(NewSuperIndex, GetEleOrder(NextPage, 1));

					GetEleOrder(ActivePage, GetUIntElement(PageLoginIndex)) &= NewSuperIndex;

					ZeroElementFunction(EmptyElement, NextPage);
				}
				else {
					if (GetUIntElement(PageLoginIndex) % 2 == 0) {
						SuperIndexPredecessFunction(GetEleOrder(ActivePage, GetUIntElement(PageLoginIndex)), NewSuperIndex);

						CopyElementFunction(NewSuperIndex, Range);

						ReleaseElementFunction(EmptyElement, GetEleOrder(ActivePage, GetUIntElement(PageLoginIndex)));
						GetEleOrder(ActivePage, GetUIntElement(PageLoginIndex)) &= NewSuperIndex;
					}
					else {
						SuperIndexSuccessFunction(GetEleOrder(ActivePage, GetUIntElement(PageLoginIndex)), NewSuperIndex);

						CopyElementFunction(NewSuperIndex, Range);

						ReleaseElementFunction(EmptyElement, GetEleOrder(ActivePage, GetUIntElement(PageLoginIndex)));
						GetEleOrder(ActivePage, GetUIntElement(PageLoginIndex)) &= NewSuperIndex;
					}
				}
			}
			else {
				if (GetBoolElement(GetEleOrder(LoginFeature, ISIMLF_First))) {
					GetUIntElement(PageIndex)--;

					IntentionalitySuperIndexManagerMergeOrderFunction(PageIndex, IntentionalityManager);
				}
				else if (GetBoolElement(GetEleOrder(LoginFeature, ISIMLF_End))) {

					IntentionalitySuperIndexManagerMergeOrderFunction(PageIndex, IntentionalityManager);
				}
				else {
					IntentionalityEmptyOrderMergeOrderFunction(PageLoginIndex, ActivePage);
				}


			}

			ZeroElementFunction(EmptyElement, ActivePage);
			ZeroElementFunction(EmptyElement, IntentionalityManager);

			ReleaseIntentionalitySuperIndexManagerLoginFeatureFunction(EmptyElement, LoginFeature);
		}

		if (GetBoolElement(BoolElement)) {

		}

		return true;
	}

	Map IntentionalityCMDRecursionLogin(&ElementOrderSet, &UIntSet, IntentionalityCMDRecursionLoginFunction);

	bool IntentionalityCMDLogoutPrintfFunction(Element& Domain, Element& Range)
	{
		return false;
	}

	Map IntentionalityCMDLogoutPrintf(&NullElementSet, &NullElementSet, IntentionalityCMDLogoutPrintfFunction);

	bool IntentionalityCMDLogoutMainFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element AimSuperIndex;

		

		IntentionalityCMDRecursionLogoutFunction(AimSuperIndex, Domain);

		return false;
	}

	Map IntentionalityCMDLogoutMain(&ElementOrderSet, &NullElementSet, IntentionalityCMDLogoutMainFunction);

	bool IntentionalityCMDRecursionLogoutFunction(Element& Domain, Element& Range)
	{
		return false;
	}

	Map IntentionalityCMDRecursionLogout(&SuperIndexSet, &ElementOrderSet, IntentionalityCMDRecursionLogoutFunction);

	bool IntentionalityManageMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here is the list of related operations related for intentionality management.\n";

		std::cout << "1. Initialize Intentionality Manager.\n";

		std::cout << "2. Load Intentionality Manager\n";

		std::cout << "3. Login Intentionality Manager.\n";

		std::cout << "4. Logout Intentionality Manager.\n";

		std::cout << "5. Intentionality Manager CMD.\n";

		std::cout << "6. Show Intentionality Manager.\n";

		std::cout << "7. Return.\n";

		return true;
	}

	Map IntentionalityManageMainPrintf(&NullElementSet, &NullElementSet, IntentionalityManageMainPrintfFunction);

	bool IntentionalityManageMainFunction(Element& Domain, Element& Range)
	{
		unsigned int SwitchUInt;

		bool WhileState = true;

		while (WhileState) {

			IntentionalityManageMainPrintfFunction(EmptyElement, EmptyElement);

			std::cin >> SwitchUInt;

			switch (SwitchUInt) {
			case 1:
				InitializeIntentionalityManageFunction(EmptyElement, EmptyElement);
				break;
			case 2:
				IntentionalityManageLoadFunction(Domain, EmptyElement);
				break;
			case 3:
				IntentionalityCMDLoginMainFunction(Domain, EmptyElement);
				break;
			case 4:
				break;
			case 5:
				break;
			case 6:
				break;
			default:
				WhileState = false;
				break;
			}
		}

		return true;
	}

	Map IntentionalityManageMain(&ElementOrderSet, &NullElementSet, IntentionalityManageMainFunction);

	bool IntentionalityManageLoadFunction(Element& Domain, Element& Range)
	{
		using namespace SubEES_8Bit_Code;
		using namespace IntentionalitySuperIndexManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element KRSSubEESIndex;
		New8BitElementFunction(EmptyElement, KRSSubEESIndex);
		Get8BitElement(KRSSubEESIndex) = Quote_CoreKRS;

		Element SystemSuperIndex;
		GetUIntElement(UIntElement) = 0;
		UIntToSuperIndexFunction(UIntElement, SystemSuperIndex);

		GetEleOrder(ParaOrder, 0) |= SystemSuperIndex;
		GetEleOrder(ParaOrder, 1) |= KRSSubEESIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);

		Element CoreKRSSuperIndex;
		ReadElementEnvironmentSearcherFunction(ParaOrder, CoreKRSSuperIndex);

		Element IntentionalityManagerInformationSuperIndex;
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ISIMI;
		UIntToSuperIndexFunction(UIntElement, IntentionalityManagerInformationSuperIndex);

		SuperIndexToUIntFunction(CoreKRSSuperIndex, UIntElement);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= IntentionalityManagerInformationSuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		Element IntentionalityManagerInformationObject;
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityManagerInformationObject);

		Element ConnedDataSuperIndex;
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::CannedData + IntentionalitySuperIndex::ISIOffset;
		UIntToSuperIndexFunction(UIntElement, ConnedDataSuperIndex);

		GetEleOrder(ParaOrder, 0) |= ConnedDataSuperIndex;
		GetEleOrder(ParaOrder, 1) |= IntentionalityManagerInformationObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		Element IntentionalityManagerInformation;

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityManagerInformationObject;
		ReadIntentionalityObjectFunction(ParaOrder, IntentionalityManagerInformation);

		Element IntentionalityManager;
		NewIntentionalitySuperIndexManagerFunction(EmptyElement, IntentionalityManager);

		InformationToIntentionalitySuperIndexManagerFunction(IntentionalityManagerInformation, IntentionalityManager);

		Element EmptyOrderIntentionalityObject;

		Element EmptyOrderElement;
		Element EmptyOrderInformation;

		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(IntentionalityManager, ISIManager_PageNumber)); midI++) {

			GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(IntentionalityManager, ISIManager_PageOrder), midI), ISIMPage_SuperIndex);
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, EmptyOrderIntentionalityObject);

			GetEleOrder(ParaOrder, 0) |= ConnedDataSuperIndex;
			GetEleOrder(ParaOrder, 1) |= EmptyOrderIntentionalityObject;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) |= EmptyOrderIntentionalityObject;
			ReadIntentionalityObjectFunction(ParaOrder, EmptyOrderInformation);

			NewIntentionalityEmptyOrderFunction(EmptyElement, EmptyOrderElement);

			InformationToIntentionalityEmptyOrderFunction(EmptyOrderInformation, EmptyOrderElement);

			GetEleOrder(GetEleOrder(GetEleOrder(IntentionalityManager, ISIManager_PageOrder), midI), ISIMPage_Page) &=
				EmptyOrderElement;

			ZeroElementFunction(EmptyElement, EmptyOrderIntentionalityObject);
			ZeroElementFunction(EmptyElement, EmptyOrderInformation);
		}

		Element IntentionalityManagerIndex;
		New8BitElementFunction(EmptyElement, IntentionalityManagerIndex);
		Get8BitElement(IntentionalityManagerIndex) = Quote_IntentionalityAllotor;

		GetEleOrder(ParaOrder, 0) |= SystemSuperIndex;
		GetEleOrder(ParaOrder, 1) |= IntentionalityManagerIndex;
		LoginElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Domain, Environment::EES));

		GetEleOrder(ParaOrder, 0) |= SystemSuperIndex;
		GetEleOrder(ParaOrder, 1) |= IntentionalityManagerIndex;
		GetEleOrder(ParaOrder, 2) |= IntentionalityManager;
		PutElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Domain, Environment::EES));

		IntentionalitySuperIndexManagerUpdateParameterFunction(EmptyElement, IntentionalityManager);

		ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);
		ZeroElementFunction(EmptyElement, IntentionalityManagerInformation);
		ZeroElementFunction(EmptyElement, IntentionalityManager);

		return true;
	}

	Map IntentionalityManageLoad(&ElementOrderSet, &NullElementSet, IntentionalityManageLoadFunction);
}