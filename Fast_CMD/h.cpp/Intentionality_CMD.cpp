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
		using namespace IntentionalitySuperIndex_1_2_MergeFeature;

		Element LogoutState;
		NewBoolElementFunction(EmptyElement, LogoutState);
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
						SuperIndexPrecursorFunction(GetEleOrder(ActivePage, GetUIntElement(PageLoginIndex)), NewSuperIndex);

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

				Element _1_2_MergeOrderFeature;

				GetEleOrder(ParaOrder, 0) |= IntentionalityManager;
				GetEleOrder(ParaOrder, 1) |= PageIndex;
				NewIntentionalitySuperIndex_1_2_MergeFeatureFunction(ParaOrder, _1_2_MergeOrderFeature);

				if (GetBoolElement(GetEleOrder(_1_2_MergeOrderFeature, ISIMF_Zero))) {
					CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(IntentionalityManager, ISIManager_PageOrder),
						GetUIntElement(PageIndex)), ISIMPage_SuperIndex), LogoutSuperIndex);
					GetBoolElement(LogoutState) = true;

					if (GetBoolElement(GetEleOrder(_1_2_MergeOrderFeature, ISIMF_Next)) == false) {

						LogoutPageIntentionalitySuperIndexManagerFunction(PageIndex, IntentionalityManager);
					}
					else {
						Element NextPage;
						NextPage |= GetEleOrder(GetEleOrder(GetEleOrder(
							Range, ISIManager_PageOrder),
							GetUIntElement(PageIndex) + 1),
							ISIMPage_Page);

						ReleaseElementFunction(EmptyElement, GetEleOrder(NextPage, 1));

						ActivePage |= GetEleOrder(GetEleOrder(GetEleOrder(IntentionalityManager, ISIManager_PageOrder), GetUIntElement(PageIndex)), ISIMPage_Page);
						CopyElementFunction(GetEleOrder(ActivePage, 0), GetEleOrder(NextPage, 1));

						ZeroElementFunction(EmptyElement, NextPage);
					}
				}
				else {
					if (GetBoolElement(GetEleOrder(_1_2_MergeOrderFeature, ISIMF_Merge))) {
						GetEleOrder(ParaOrder, 0) |= PageIndex;
						GetEleOrder(ParaOrder, 1) |= GetEleOrder(_1_2_MergeOrderFeature, ISIMF_Last);
						IntentionalitySuperIndexManagerMergePageFunction(ParaOrder, IntentionalityManager);

						CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(IntentionalityManager, ISIManager_PageOrder),
							GetUIntElement(PageIndex)), ISIMPage_SuperIndex), LogoutSuperIndex);
						GetBoolElement(LogoutState) = true;

						LogoutPageIntentionalitySuperIndexManagerFunction(PageIndex, IntentionalityManager);
					}
				}

				ReleaseIntentionalitySuperIndex_1_2_MergeFeatureFunction(EmptyElement, _1_2_MergeOrderFeature);
			}

			IntentionalitySuperIndexManagerUpdateParameterFunction(EmptyElement, IntentionalityManager);

			ZeroElementFunction(EmptyElement, ActivePage);
			ZeroElementFunction(EmptyElement, IntentionalityManager);

			ReleaseIntentionalitySuperIndexManagerLoginFeatureFunction(EmptyElement, LoginFeature);
		}

		if (GetBoolElement(LogoutState)) {
			IntentionalityCMDRecursionLogoutFunction(LogoutSuperIndex, Domain);
		}

		return true;
	}

	Map IntentionalityCMDRecursionLogin(&ElementOrderSet, &UIntSet, IntentionalityCMDRecursionLoginFunction);

	bool IntentionalityCMDLogoutPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Input an UInt. Unregister the knowledge corresponding to its corresponding SuperIndex.\n";

		std::cout << "In:\t";

		return true;
	}

	Map IntentionalityCMDLogoutPrintf(&NullElementSet, &NullElementSet, IntentionalityCMDLogoutPrintfFunction);

	bool IntentionalityCMDLogoutMainFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element AimSuperIndex;

		IntentionalityCMDLogoutPrintfFunction(EmptyElement, EmptyElement);

		std::cin >> GetUIntElement(UIntElement);

		UIntToSuperIndexFunction(UIntElement, AimSuperIndex);

		IntentionalityCMDRecursionLogoutFunction(AimSuperIndex, Domain);

		return true;
	}

	Map IntentionalityCMDLogoutMain(&ElementOrderSet, &NullElementSet, IntentionalityCMDLogoutMainFunction);

	bool IntentionalityCMDRecursionLogoutFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndexManager_Struct;
		using namespace IntentionalitySuperIndexManagerLogoutFeature;
		using namespace IntentionalitySuperIndex_1_2_MergeFeature;

		Element LoginState;
		NewBoolElementFunction(EmptyElement, LoginState);
		Element LogoutState;
		NewBoolElementFunction(EmptyElement, LogoutState);
		Element LoginPageIndex;
		NewUIntElementFunction(EmptyElement, LoginPageIndex);

		Element IntentionalityManager;

		Element OperateSuperIndex;

		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 4;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);
			Element ResultPair;
			NewOrderedPairFunction(EmptyElement, ResultPair);

			Element PageIndex;
			NewUIntElementFunction(EmptyElement, PageIndex);
			Element PageInsideIndex;
			NewUIntElementFunction(EmptyElement, PageInsideIndex);

			Element SystemSubEESSuperIndex;
			GetUIntElement(UIntElement) = 0;
			UIntToSuperIndexFunction(UIntElement, SystemSubEESSuperIndex);

			Element _8BitElement;
			New8BitElementFunction(EmptyElement, _8BitElement);
			Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_IntentionalityAllotor;

			GetEleOrder(ParaOrder, 0) |= SystemSubEESSuperIndex;
			GetEleOrder(ParaOrder, 1) |= _8BitElement;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityManager);

			GetEleOrder(ParaOrder, 0) |= Domain;
			GetEleOrder(ParaOrder, 1) |= IntentionalityManager;
			GetEleOrder(ResultPair, 0) |= PageIndex;
			GetEleOrder(ResultPair, 1) |= PageInsideIndex;
			IntentionalitySuperIndexManagerSelectFunction(ParaOrder, ResultPair);

			if (GetUIntElement(PageIndex) == UINT_MAX) {
				IntentionalityCMDSelectFailPrintfFunction(EmptyElement, EmptyElement);

				getchar();
			}
			else {
				Element LogoutFeature;

				GetEleOrder(ParaOrder, 0) |= Domain;
				GetEleOrder(ParaOrder, 1) |= PageIndex;
				GetEleOrder(ParaOrder, 2) |= PageInsideIndex;
				GetEleOrder(ParaOrder, 3) |= IntentionalityManager;
				NewIntentionalitySuperIndexManagerLogoutFeatureFunction(ParaOrder, LogoutFeature);

				Element ActivePage;
				ActivePage |= GetEleOrder(GetEleOrder(IntentionalityManager, ISIManager_PageOrder), GetUIntElement(PageIndex));

				if (GetBoolElement(GetEleOrder(LogoutFeature, ISIMLF_Merge))) {
					IntentionalityEmptyOrderLogoutMergeFunction(PageInsideIndex, ActivePage);

					if (GetBoolElement(GetEleOrder(LogoutFeature, ISIMLF_End))) {
						Element NextPage;
						NextPage |= GetEleOrder(GetEleOrder(IntentionalityManager, ISIManager_PageOrder), GetUIntElement(PageIndex) + 1);

						ReleaseElementFunction(EmptyElement, GetEleOrder(NextPage, 1));

						CopyElementFunction(GetEleOrder(ActivePage, (((GetUIntElement(GetEleOrder(ActivePage, 0)) + 1) << 1) | 0x1)),
							GetEleOrder(NextPage, 1));
					}

					Element _1_2_MergeOrderFeature;

					GetEleOrder(ParaOrder, 0) |= IntentionalityManager;
					GetEleOrder(ParaOrder, 1) |= PageIndex;
					NewIntentionalitySuperIndex_1_2_MergeFeatureFunction(ParaOrder, _1_2_MergeOrderFeature);

					if (GetBoolElement(GetEleOrder(_1_2_MergeOrderFeature, ISIMF_Zero))) {
						CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(IntentionalityManager, ISIManager_PageOrder),
							GetUIntElement(PageIndex)), ISIMPage_SuperIndex), OperateSuperIndex);
						GetBoolElement(LogoutState) = true;

						if (GetBoolElement(GetEleOrder(_1_2_MergeOrderFeature, ISIMF_Next)) == false) {

							LogoutPageIntentionalitySuperIndexManagerFunction(PageIndex, IntentionalityManager);
						}
						else {
							Element NextPage;
							NextPage |= GetEleOrder(GetEleOrder(GetEleOrder(
								Range, ISIManager_PageOrder),
								GetUIntElement(PageIndex) + 1),
								ISIMPage_Page);

							ReleaseElementFunction(EmptyElement, GetEleOrder(NextPage, 1));

							ActivePage |= GetEleOrder(GetEleOrder(GetEleOrder(IntentionalityManager, ISIManager_PageOrder), GetUIntElement(PageIndex)), ISIMPage_Page);
							CopyElementFunction(GetEleOrder(ActivePage, 0), GetEleOrder(NextPage, 1));

							ZeroElementFunction(EmptyElement, NextPage);
						}
					}
					else {
						if (GetBoolElement(GetEleOrder(_1_2_MergeOrderFeature, ISIMF_Merge))) {
							GetEleOrder(ParaOrder, 0) |= PageIndex;
							GetEleOrder(ParaOrder, 1) |= GetEleOrder(_1_2_MergeOrderFeature, ISIMF_Last);
							IntentionalitySuperIndexManagerMergePageFunction(ParaOrder, IntentionalityManager);

							CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(IntentionalityManager, ISIManager_PageOrder),
								GetUIntElement(PageIndex)), ISIMPage_SuperIndex), OperateSuperIndex);
							GetBoolElement(LogoutState) = true;

							LogoutPageIntentionalitySuperIndexManagerFunction(PageIndex, IntentionalityManager);
						}
					}

					ReleaseIntentionalitySuperIndex_1_2_MergeFeatureFunction(EmptyElement, _1_2_MergeOrderFeature);
				}
				else if (GetBoolElement(GetEleOrder(LogoutFeature, ISIMLF_Subsection))) {
					GetEleOrder(ParaOrder, 0) |= Domain;
					GetEleOrder(ParaOrder, 1) |= ActivePage;
					IntentionalityEmptyOrderSubsectionFunction(ParaOrder, ActivePage);

					Element SubsectionFeature;

					NewIntentionalityEmptyOrderSubsectionFeatureFunction(ActivePage, SubsectionFeature);

					if (GetBoolElement(SubsectionFeature)) {
						PageIntentionalitySuperIndexManagerSubsectionFunction(PageIndex, IntentionalityManager);

						GetBoolElement(LoginState) = true;
						GetUIntElement(LoginPageIndex) = GetUIntElement(PageIndex) + 1;
					}

					ReleaseElementFunction(EmptyElement, SubsectionFeature);
				}
				else {
					if (GetBoolElement(GetEleOrder(LogoutFeature, ISIMLF_Last))) {
						Element SuccessSuperIndex;
						SuperIndexSuccessFunction(GetEleOrder(ActivePage, (GetUIntElement(PageInsideIndex) + 1) << 1), SuccessSuperIndex);

						ReleaseElementFunction(EmptyElement, GetEleOrder(ActivePage, (GetUIntElement(PageInsideIndex) + 1) << 1));
					
						GetEleOrder(ActivePage, (GetUIntElement(PageInsideIndex) + 1) << 1) &= SuccessSuperIndex;
					}
					else {
						if (GetBoolElement(GetEleOrder(LogoutFeature, ISIMLF_End))) {
							Element PrecursorSuperIndex;
							SuperIndexPrecursorFunction(GetEleOrder(ActivePage, ((GetUIntElement(PageInsideIndex) + 1) << 1) | 0x1), PrecursorSuperIndex);

							ReleaseElementFunction(EmptyElement, GetEleOrder(ActivePage, ((GetUIntElement(PageInsideIndex) + 1) << 1) | 0x1));

							GetEleOrder(ActivePage, ((GetUIntElement(PageInsideIndex) + 1) << 1) | 0x1) &= PrecursorSuperIndex;
						}
						else {
							Element NextPage;
							NextPage |= GetEleOrder(GetEleOrder(GetEleOrder(
								IntentionalityManager, ISIManager_PageOrder), GetUIntElement(PageIndex) + 1), ISIMPage_Page);

							ReleaseElementFunction(EmptyElement, GetEleOrder(NextPage, 1));

							Element PrecursorSuperIndex;
							SuperIndexPrecursorFunction(GetEleOrder(ActivePage, ((GetUIntElement(PageInsideIndex) + 1) << 1) | 0x1), PrecursorSuperIndex);

							CopyElementFunction(PrecursorSuperIndex, GetEleOrder(NextPage, 1));

							ReleaseElementFunction(EmptyElement, GetEleOrder(ActivePage, ((GetUIntElement(PageInsideIndex) + 1) << 1) | 0x1));

							GetEleOrder(ActivePage, ((GetUIntElement(PageInsideIndex) + 1) << 1) | 0x1) &= PrecursorSuperIndex;

							ZeroElementFunction(EmptyElement, NextPage);
						}
					}
				}

				ZeroElementFunction(EmptyElement, ActivePage);

				ReleaseIntentionalitySuperIndexManagerLogoutFeatureFunction(EmptyElement, LogoutFeature);
			}
		}
		
		if (GetBoolElement(LoginState)) {
			IntentionalityCMDRecursionLoginFunction(Range, OperateSuperIndex);

			CopyElementFunction(OperateSuperIndex, GetEleOrder(GetEleOrder(GetEleOrder(
				IntentionalityManager,
				ISIManager_PageOrder),
					GetUIntElement(LoginPageIndex)),
				ISIMPage_SuperIndex));
		}
		if (GetBoolElement(LogoutState)) {
			IntentionalityCMDRecursionLogoutFunction(OperateSuperIndex, Range);
		}

		ZeroElementFunction(EmptyElement, IntentionalityManager);

		return true;
	}

	Map IntentionalityCMDRecursionLogout(&SuperIndexSet, &ElementOrderSet, IntentionalityCMDRecursionLogoutFunction);

	bool IntentionalityCMDSelectFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element SystemSubEESSuperIndex;
		GetUIntElement(UIntElement) = 0;
		UIntToSuperIndexFunction(UIntElement, SystemSubEESSuperIndex);

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_IntentionalityAllotor;

		Element IntentionalityManager;

		GetEleOrder(ParaOrder, 0) |= SystemSubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(GetEleOrder(Domain, 1), Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityManager);

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaOrder, 1) |= IntentionalityManager;
		IntentionalitySuperIndexManagerSelectFunction(ParaOrder, Range);
		
		ZeroElementFunction(EmptyElement, IntentionalityManager);

		return true;
	}

	Map IntentionalityCMDSelect(&OrderedPairSet, &OrderedPairSet, IntentionalityCMDSelectFunction);

	bool IntentionalityCMDSelectPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Input an UInt. Select and manipulate the corresponding knowledge of its SuperIndex.\n";

		std::cout << "In:\t";

		return true;
	}

	Map IntentionalityCMDSelectPrintf(&NullElementSet, &NullElementSet, IntentionalityCMDSelectPrintfFunction);

	bool IntentionalityCMDSelectFailPrintfFunction(Element& Domain, Element& Range)
	{
		std::cout << "Select Failed.\n";

		return true;
	}

	Map IntentionalityCMDSelectFailPrintf(&NullElementSet, &NullElementSet, IntentionalityCMDSelectFailPrintfFunction);

	bool IntentionalityCMDSelectMainFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element PageIndex;
		NewUIntElementFunction(EmptyElement, PageIndex);
		Element PageInsideIndex;
		NewUIntElementFunction(EmptyElement, PageInsideIndex);
		
		Element SelectSuperIndex;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element ResultPair;
		NewOrderedPairFunction(EmptyElement, ResultPair);

		IntentionalityCMDSelectPrintfFunction(EmptyElement, EmptyElement);

		std::cin >> GetUIntElement(UIntElement);

		UIntToSuperIndexFunction(UIntElement, SelectSuperIndex);

		GetEleOrder(ParaPair, 0) |= SelectSuperIndex;
		GetEleOrder(ParaPair, 1) |= Domain;
		GetEleOrder(ResultPair, 0) |= PageIndex;
		GetEleOrder(ResultPair, 1) |= PageInsideIndex;
		IntentionalityCMDSelectFunction(ParaPair, ResultPair);

		if (GetUIntElement(PageIndex) == UINT_MAX) {
			IntentionalityCMDSelectFailPrintfFunction(EmptyElement, EmptyElement);

			getchar();
			getchar();
		}
		else {
			//std::cout << "UInt Address 1:\t" << GetUIntElement(PageIndex) << "\n";
			//std::cout << "UInt Address 2:\t" << GetUIntElement(PageInsideIndex) << "\n";

			IntentionalitySingleManageCMDMainFunction(Domain, SelectSuperIndex);
		}

		return true;
	}

	Map IntentionalityCMDSelectMain(&ElementOrderSet, &NullElementSet, IntentionalityCMDSelectMainFunction);

	bool IntentionalityManageMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here is the list of related operations related for intentionality management.\n";

		std::cout << "1. Initialize Intentionality Manager.\n";

		std::cout << "2. Load Intentionality Manager\n";

		std::cout << "3. Login Intentionality Manager.\n";

		std::cout << "4. Logout Intentionality Manager.\n";

		std::cout << "5. Select Intentionality Manager & CMD.\n";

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
				IntentionalityCMDLogoutMainFunction(Domain, EmptyElement);
				break;
			case 5:
				IntentionalityCMDSelectMainFunction(Domain, EmptyElement);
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

	bool IntentionalitySingleManageCMDShowFunction(Element& Domain, Element& Range)
	{
		return true;
	}

	Map IntentionalitySingleManageCMDShow(&NullElementSet, &IntentionalityObjectSet, IntentionalitySingleManageCMDShowFunction);

	bool IntentionalitySingleManageCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		return true;
	}

	Map IntentionalitySingleManageCMDMainPrintf(&NullElementSet, &NullElementSet, IntentionalitySingleManageCMDMainPrintfFunction);

	bool IntentionalitySingleManageCMDMainFunction(Element& Domain, Element& Range)
	{
		unsigned int SwitchIndex;

		bool WhileState;
		WhileState = true;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRS;

		Element SubEESSuperIndex;
		GetUIntElement(UIntElement) = 0;
		UIntToSuperIndexFunction(UIntElement, SubEESSuperIndex);

		GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);


		while (WhileState) {
			IntentionalitySingleManageCMDMainPrintfFunction(EmptyElement, EmptyElement);

			std::cin >> SwitchIndex;

			switch (SwitchIndex) {
			default:
				WhileState = false;
				break;
			}
		}

		return true;
	}

	Map IntentionalitySingleManageCMDMain(&ElementOrderSet, &OrderedPairSet, IntentionalitySingleManageCMDMainFunction);
}