#include"Intentionality_CMD.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Intentionality/h.cpp/All_Intentionality.h"
#include"Initialize_CMD.h"
#include"ESM_Manage\h.cpp\All_ESM_Manage.h"
#include"Language/h.cpp/All_Language.h"
#include"Math/h.cpp/All_Math.h"

#include"Dictionaries_CMD.h"

#ifdef _DEBUG
#include"DebugTool\h.cpp\Debug_BaseTool.h"
#endif

#include<iostream>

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

			Element PageInsideIndex;
			NewUIntElementFunction(EmptyElement, PageInsideIndex);

			IntentionalityEmptyOrderWeightedScreenFunction(ActivePage, PageInsideIndex);

			Element LoginFeature;

			GetEleOrder(ParaOrder, 0) |= IntentionalityManager;
			GetEleOrder(ParaOrder, 1) |= PageIndex;
			GetEleOrder(ParaOrder, 2) |= PageInsideIndex;

			NewIntentionalitySuperIndexManagerLoginFeatureFunction(ParaOrder, LoginFeature);

			if (GetBoolElement(GetEleOrder(LoginFeature, ISIMLF_MergeOrder)) == false) {
				Element NewSuperIndex;

				if (!GetBoolElement(GetEleOrder(LoginFeature, ISIMLF_PageEnd)) &&
					GetBoolElement(GetEleOrder(LoginFeature, ISIMLF_End))) {
					SuperIndexSuccessFunction(GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)), NewSuperIndex);

					CopyElementFunction(NewSuperIndex, Range);

					ReleaseElementFunction(EmptyElement, GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)));

					Element NextPage;
					NextPage |= GetEleOrder(GetEleOrder(GetEleOrder(IntentionalityManager, ISIManager_PageOrder), GetUIntElement(PageIndex) + 1), ISIMPage_Page);

					ReleaseElementFunction(EmptyElement, GetEleOrder(NextPage, 1));
					CopyElementFunction(NewSuperIndex, GetEleOrder(NextPage, 1));

					GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)) &= NewSuperIndex;

					ZeroElementFunction(EmptyElement, NextPage);
				}
				else {
					if (GetUIntElement(PageInsideIndex) % 2 == 0) {
						SuperIndexPrecursorFunction(GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)), NewSuperIndex);

						CopyElementFunction(NewSuperIndex, Range);

						ReleaseElementFunction(EmptyElement, GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)));
						GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)) &= NewSuperIndex;
					}
					else {
						{
							unsigned int UIntTest;
							UIntTest = GetUIntElement(PageIndex);
							SuperIndexToUIntFunction(GetEleOrder(ActivePage, 1), UIntElement);
							UIntTest = GetUIntElement(UIntElement);
							SuperIndexToUIntFunction(GetEleOrder(ActivePage, 2), UIntElement);
							UIntTest = GetUIntElement(UIntElement);
							SuperIndexToUIntFunction(GetEleOrder(ActivePage, 3), UIntElement);
							UIntTest = GetUIntElement(UIntElement);
							UIntTest = UIntTest;
						}

						SuperIndexSuccessFunction(GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)), NewSuperIndex);

						CopyElementFunction(NewSuperIndex, Range);

						ReleaseElementFunction(EmptyElement, GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)));
						GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)) &= NewSuperIndex;
					}
				}
			}
			else {
				if (GetUIntElement(PageInsideIndex) % 2 == 0) {
					SuperIndexPrecursorFunction(GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)), Range);
				}
				else {
					SuperIndexSuccessFunction(GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)), Range);
				}

				if (GetBoolElement(GetEleOrder(LoginFeature, ISIMLF_First))) {
					GetUIntElement(PageIndex)--;

					IntentionalitySuperIndexManagerMergeOrderFunction(PageIndex, IntentionalityManager);
				}
				else if (GetBoolElement(GetEleOrder(LoginFeature, ISIMLF_End))) {
					IntentionalitySuperIndexManagerMergeOrderFunction(PageIndex, IntentionalityManager);
				}
				else {
					IntentionalityEmptyOrderMergeOrderFunction(PageInsideIndex, ActivePage);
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
							IntentionalityManager, ISIManager_PageOrder),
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

						CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(IntentionalityManager, ISIManager_PageOrder),
							GetUIntElement(PageIndex) + 1 - (unsigned int)GetBoolElement(GetEleOrder(_1_2_MergeOrderFeature, ISIMF_Last))), ISIMPage_SuperIndex), LogoutSuperIndex);
						GetBoolElement(LogoutState) = true;

						GetEleOrder(ParaOrder, 0) |= PageIndex;
						GetEleOrder(ParaOrder, 1) |= GetEleOrder(_1_2_MergeOrderFeature, ISIMF_Last);
						IntentionalitySuperIndexManagerMergePageFunction(ParaOrder, IntentionalityManager);

					}
				}

				ReleaseIntentionalitySuperIndex_1_2_MergeFeatureFunction(EmptyElement, _1_2_MergeOrderFeature);
			}

			IntentionalitySuperIndexManagerUpdateParameterFunction(EmptyElement, IntentionalityManager);

			/*
			if (GetUIntElement(GetEleOrder(IntentionalityManager, ISIManager_PageNumber)) > 2) {
				if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(IntentionalityManager, ISIManager_PageOrder), 2), ISIMPage_EmptyNumber)) > 10000) {
					UIntElement |= UIntElement;
				}
			}
			*/

			ZeroElementFunction(EmptyElement, ActivePage);
			ZeroElementFunction(EmptyElement, IntentionalityManager);

			ReleaseIntentionalitySuperIndexManagerLoginFeatureFunction(EmptyElement, LoginFeature);

			Element CoreKRSSuperIndex;

			Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRSSuperIndex;
			GetEleOrder(ParaOrder, 0) |= SystemSubEESSuperIndex;
			GetEleOrder(ParaOrder, 1) |= _8BitElement;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);

			ReadElementEnvironmentSearcherFunction(ParaOrder, CoreKRSSuperIndex);

			///*
			{
				Element UIntElement;
				NewUIntElementFunction(EmptyElement, UIntElement);
				SuperIndexToUIntFunction(CoreKRSSuperIndex, UIntElement);

				unsigned int midI = GetUIntElement(UIntElement);
				midI = midI;
			}
			//*/

			GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
			GetEleOrder(ParaOrder, 1) |= Range;

			/*
			{
				SuperIndexToUIntFunction(Range, UIntElement);
				unsigned int UIntTest = GetUIntElement(UIntElement) - IntentionalitySuperIndex::ISIOffset;
				std::cout << "Login: " << UIntTest << std::endl;
				if (UIntTest == 280) {
					UIntTest = UIntTest;
				}
			}
			*/

			LoginElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Domain, Environment::EES));

			Element IntentionalityObject;
			NewIntentionalityObjectFunction(EmptyElement, IntentionalityObject);
			
			GetEleOrder(ParaOrder, 2) &= IntentionalityObject;
			PutElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Domain, Environment::EES));

			ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);
		}

		if (GetBoolElement(LogoutState)) {
			IntentionalityCMDRecursionLogoutFunction(LogoutSuperIndex, Domain);
		}

		return true;
	}

	Map IntentionalityCMDRecursionLogin(&ElementOrderSet, &NullElementSet, IntentionalityCMDRecursionLoginFunction);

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

			SuperIndexToUIntFunction(Domain, UIntElement);
			unsigned int UIntTest = GetUIntElement(UIntElement) - KRSIntentionalityISIOffset;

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
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityManager);

			GetEleOrder(ParaOrder, 0) |= Domain;
			GetEleOrder(ParaOrder, 1) |= IntentionalityManager;
			GetEleOrder(ResultPair, 0) |= PageIndex;
			GetEleOrder(ResultPair, 1) |= PageInsideIndex;
			IntentionalitySuperIndexManagerSelectFunction(ParaOrder, ResultPair);

			if (GetUIntElement(PageIndex) == UINT_MAX) {
				IntentionalityCMDSelectFailPrintfFunction(EmptyElement, EmptyElement);

				getchar();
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
				ActivePage |= GetEleOrder(GetEleOrder(GetEleOrder(IntentionalityManager, ISIManager_PageOrder), GetUIntElement(PageIndex)), ISIMPage_Page);

				if (GetBoolElement(GetEleOrder(LogoutFeature, ISIMLF_Merge))) {
					IntentionalityEmptyOrderLogoutMergeFunction(PageInsideIndex, ActivePage);

					if (GetBoolElement(GetEleOrder(LogoutFeature, ISIMLF_End))) {
						Element NextPage;
						NextPage |= GetEleOrder(GetEleOrder(IntentionalityManager, ISIManager_PageOrder), GetUIntElement(PageIndex) + 1);

						ReleaseElementFunction(EmptyElement, GetEleOrder(NextPage, 1));

						CopyElementFunction(GetEleOrder(ActivePage, ((GetUIntElement(GetEleOrder(ActivePage, 0)) + 1) << 1) | 0x1),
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
					GetEleOrder(ParaOrder, 1) |= PageInsideIndex;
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
					if (GetBoolElement(GetEleOrder(LogoutFeature, ISIMLF_Side)) == true) {
						Element SuccessSuperIndex;
						SuperIndexSuccessFunction(GetEleOrder(ActivePage, (GetUIntElement(PageInsideIndex) + 1) << 1), SuccessSuperIndex);

						ReleaseElementFunction(EmptyElement, GetEleOrder(ActivePage, (GetUIntElement(PageInsideIndex) + 1) << 1));
						GetEleOrder(ActivePage, (GetUIntElement(PageInsideIndex) + 1) << 1) &= SuccessSuperIndex;
					}
					else {
						Element PrecursorSuperIndex;
						SuperIndexPrecursorFunction(GetEleOrder(ActivePage, ((GetUIntElement(PageInsideIndex) + 1) << 1) | 0x1), PrecursorSuperIndex);

						ReleaseElementFunction(EmptyElement, GetEleOrder(ActivePage, ((GetUIntElement(PageInsideIndex) + 1) << 1) | 0x1));

						if (GetBoolElement(GetEleOrder(LogoutFeature, ISIMLF_End)) && !GetBoolElement(GetEleOrder(LogoutFeature, ISIMLF_Last))) {
							Element NextPage;
							NextPage |= GetEleOrder(GetEleOrder(GetEleOrder(IntentionalityManager, ISIManager_PageOrder), GetUIntElement(PageIndex) + 1), ISIMPage_Page);

							ReleaseElementFunction(EmptyElement, GetEleOrder(NextPage, 1));
							CopyElementFunction(PrecursorSuperIndex, GetEleOrder(NextPage, 1));

							ZeroElementFunction(EmptyElement, NextPage);
						}

						GetEleOrder(ActivePage, ((GetUIntElement(PageInsideIndex) + 1) << 1) | 0x1) &= PrecursorSuperIndex;
					}
				}

				ZeroElementFunction(EmptyElement, ActivePage);

				ReleaseIntentionalitySuperIndexManagerLogoutFeatureFunction(EmptyElement, LogoutFeature);

				Element CoreKRSSuperIndex;

				Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRSSuperIndex;
				GetEleOrder(ParaOrder, 0) |= SystemSubEESSuperIndex;
				GetEleOrder(ParaOrder, 1) |= _8BitElement;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, Environment::EES);

				ReadElementEnvironmentSearcherFunction(ParaOrder, CoreKRSSuperIndex);

				Element IntentionalityObject;

				/*
				{
					Element UIntElement;
					NewUIntElementFunction(EmptyElement, UIntElement);

					SuperIndexToUIntFunction(CoreKRSSuperIndex, UIntElement);

					unsigned int midI = GetUIntElement(UIntElement);
					midI = midI;
				}
				//*/

				GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
				GetEleOrder(ParaOrder, 1) |= Domain;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, Environment::EES);
				GetElementEnvironmentSearcherFunction(ParaOrder, IntentionalityObject);

				ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

				GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
				GetEleOrder(ParaOrder, 1) |= Domain;
				LogoutElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, Environment::EES));

				ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);
			}
		}

		IntentionalitySuperIndexManagerUpdateParameterFunction(EmptyElement, IntentionalityManager);
		
		if (GetBoolElement(LoginState)) {
			IntentionalityCMDRecursionLoginFunction(Range, OperateSuperIndex);

			/*
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			SuperIndexToUIntFunction(OperateSuperIndex, UIntElement);

			unsigned int UIntTest = GetUIntElement(LoginPageIndex);
			UIntTest = GetUIntElement(UIntElement) - IntentionalitySuperIndex::ISIOffset;
			*/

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

		std::cout << "Press any key to continue.\n";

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

	bool IntentionalityCMDUpdateMainFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndexManager_Struct;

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

		Element CoreKRSSuperIndex;

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 0) |= SystemSubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, CoreKRSSuperIndex);

		Element IntentionalityManage;

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_IntentionalityAllotor;
		GetEleOrder(ParaOrder, 0) |= SystemSubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityManage);

		Element CannedDataSuperIndex;
		GetUIntElement(UIntElement) = KRSIntentionalityISIOffset + IntentionalitySuperIndex::CannedData;
		UIntToSuperIndexFunction(UIntElement, CannedDataSuperIndex);

		Element IntentionalityObject;
		Element IntentionalitySuperIndex;

		Element Information;

		GetUIntElement(UIntElement) = KRSIntentionalityISIOffset + IntentionalitySuperIndex::ISIMI;
		UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityObject);

		GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
		GetEleOrder(ParaOrder, 1) |= IntentionalityObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityObject;
		GetIntentionalityObjectFunction(ParaOrder, Information);

		ReleaseElementFunction(EmptyElement, Information);

		IntentionalitySuperIndexManagerToInformationFunction(IntentionalityManage, Information);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) &= Information;
		PutIntentionalityObjectFunction(ParaOrder, IntentionalityObject);

		ZeroElementFunction(EmptyElement, IntentionalityObject);
		ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);

		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(IntentionalityManage, ISIManager_PageNumber)); midI++) {
			GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(IntentionalityManage, ISIManager_PageOrder), midI), ISIMPage_SuperIndex);
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityObject);

			GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
			GetEleOrder(ParaOrder, 1) |= IntentionalityObject;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityObject;
			GetIntentionalityObjectFunction(ParaOrder, Information);

			ReleaseElementFunction(EmptyElement, Information);

			IntentionalityEmptyOrderToInformationFunction(GetEleOrder(GetEleOrder(GetEleOrder(
			IntentionalityManage, ISIManager_PageOrder), midI), ISIMPage_Page), Information);

			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) &= Information;
			PutIntentionalityObjectFunction(ParaOrder, IntentionalityObject);

			ZeroElementFunction(EmptyElement, IntentionalityObject);

		}

		ZeroElementFunction(EmptyElement, IntentionalityManage);
		ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);

		return true;
	}

	Map IntentionalityCMDUpdateMain(&ElementOrderSet, &NullElementSet, IntentionalityCMDUpdateMainFunction);

	bool IntentionalityCMDShowAllIntentionalityMainFunction(Element& Domain, Element& Range)
	{
		system("cls");

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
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

		Element IntentionalitySuperIndex;
		Element NextSuperIndex;

		Element IntentionalityObject;

		unsigned int midI;

		midI = 0;

		FirstSuperIndexIntentionalitySuperIndexManagerFunction(IntentionalityManager, IntentionalitySuperIndex);

		while (1) {
			GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
			GetEleOrder(ParaOrder, 1) |= IntentionalityManager;
			OutTestIntentionalitySuperIndexManagerFunction(ParaOrder, BoolElement);

			if (GetBoolElement(BoolElement)) {
				break;
			}

			if (midI % 100 == 0) {

				getchar();

				system("cls");
			}

			midI++;

			GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
			GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityObject);

			SuperIndexToUIntFunction(IntentionalitySuperIndex, UIntElement);

			std::cout << GetUIntElement(UIntElement);

			std::cout << '\t';

			IntentionalitySingleManageCMDShowFunction(IntentionalityObject, EmptyElement);

			ZeroElementFunction(EmptyElement, IntentionalityObject);

			GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
			GetEleOrder(ParaOrder, 1) |= IntentionalityManager;
			NextSuperIndexIntentionalitySuperIndexManagerFunction(ParaOrder, NextSuperIndex);

			ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);
			IntentionalitySuperIndex &= NextSuperIndex;
		}

		getchar();

		ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);
		ZeroElementFunction(EmptyElement, IntentionalityManager);

		return true;
	}

	Map IntentionalityCMDShowAllIntentionalityMain(&ElementOrderSet, &NullElementSet, IntentionalityCMDShowAllIntentionalityMainFunction);

	bool IntentionalityManageMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here is the list of related operations related for intentionality management.\n";

		std::cout << "1. Login Intentionality Manager.\n";

		std::cout << "2. Logout Intentionality Manager.\n";

		std::cout << "3. Select Intentionality Manager & CMD.\n";

		std::cout << "4. Update Intentionality Manager Information.\n";

		std::cout << "5. Show All Intentionality.\n";

		std::cout << "6. Return.\n";

		return true;
	}

	Map IntentionalityManageMainPrintf(&NullElementSet, &NullElementSet, IntentionalityManageMainPrintfFunction);

	bool IntentionalityManageMainFunction(Element& Domain, Element& Range)
	{
		unsigned int SwitchUInt;

		bool WhileState = true;

		while (WhileState) {

			IntentionalityManageMainPrintfFunction(EmptyElement, EmptyElement);

			if (!(std::cin >> SwitchUInt)) SwitchUInt = 0;

			switch (SwitchUInt) {
			case 1:
				IntentionalityCMDLoginMainFunction(Domain, EmptyElement);
				break;
			case 2:
				IntentionalityCMDLogoutMainFunction(Domain, EmptyElement);
				break;
			case 3:
				IntentionalityCMDSelectMainFunction(Domain, EmptyElement);
				break;
			case 4:
				IntentionalityCMDUpdateMainFunction(Domain, EmptyElement);
				break;
			case 5:
				IntentionalityCMDShowAllIntentionalityMainFunction(Domain, EmptyElement);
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
		Get8BitElement(KRSSubEESIndex) = Quote_CoreKRSSuperIndex;

		Element SystemSuperIndex;
		GetUIntElement(UIntElement) = 0;
		UIntToSuperIndexFunction(UIntElement, SystemSuperIndex);

		Element CoreKRSSuperIndex;

		GetEleOrder(ParaOrder, 0) |= SystemSuperIndex;
		GetEleOrder(ParaOrder, 1) |= KRSSubEESIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, CoreKRSSuperIndex);

		Element IntentionalityManagerInformationSuperIndex;
		GetUIntElement(UIntElement) = KRSIntentionalityISIOffset + IntentionalitySuperIndex::ISIMI;
		UIntToSuperIndexFunction(UIntElement, IntentionalityManagerInformationSuperIndex);

		SuperIndexToUIntFunction(CoreKRSSuperIndex, UIntElement);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= IntentionalityManagerInformationSuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		Element IntentionalityManagerInformationObject;
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityManagerInformationObject);

		Element ConnedDataSuperIndex;
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::CannedData + KRSIntentionalityISIOffset;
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

		ZeroElementFunction(EmptyElement, IntentionalityManagerInformationObject);

		return true;
	}

	Map IntentionalityManageLoad(&ElementOrderSet, &NullElementSet, IntentionalityManageLoadFunction);

	bool IntentionalitySingleManageCMDAddIntentionalityRepeatPrintfFunction(Element& Domain, Element& Range)
	{
		std::cout << "A corresponding SuperIndexndex already exists. Cannot register again.\n";

		return true;
	}

	Map IntentionalitySingleManageCMDAddIntentionalityRepeatPrintf(&NullElementSet, &NullElementSet, IntentionalitySingleManageCMDAddIntentionalityRepeatPrintfFunction);

	bool IntentionalitySingleManageCMDAddIntentionalityMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Enter the UInt value corresponding to the intentionality SuperIndex that is to be added.\n";

		std::cout << "Value:\t";

		return true;
	}

	Map IntentionalitySingleManageCMDAddIntentionalityMainPrintf(&NullElementSet, &NullElementSet, IntentionalitySingleManageCMDAddIntentionalityMainPrintfFunction);

	bool IntentionalitySingleManageCMDAddIntentionalityMainFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		IntentionalitySingleManageCMDAddIntentionalityMainPrintfFunction(EmptyElement, EmptyElement);

		std::cin >> GetUIntElement(UIntElement);

		Element AttentionSuperIndex;
		UIntToSuperIndexFunction(UIntElement, AttentionSuperIndex);

		GetEleOrder(ParaOrder, 0) |= AttentionSuperIndex;
		GetEleOrder(ParaOrder, 1) |= Range;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {

			Element ResultPair;
			NewOrderedPairFunction(EmptyElement, ResultPair);

			Element PageIndex;
			NewUIntElementFunction(EmptyElement, PageIndex);
			Element PageInsideIndex;
			NewUIntElementFunction(EmptyElement, PageInsideIndex);

			GetEleOrder(ParaOrder, 0) |= AttentionSuperIndex;
			GetEleOrder(ParaOrder, 1) |= Domain;
			GetEleOrder(ResultPair, 0) |= PageIndex;
			GetEleOrder(ResultPair, 1) |= PageInsideIndex;
			IntentionalityCMDSelectFunction(ParaOrder, ResultPair);

			if (GetUIntElement(PageIndex) == UINT_MAX) {
				// 本库管理器未分配该超索引 → 三级语境查询：
				// 自身语境 → 系统内核知识库语境 → 自身依赖知识库语境。
				// 命中外部登记库时该调用同时登记运行时依赖（菜单退出持久化）。
				Element QualityDomain;
				NewOrderedPairFunction(EmptyElement, QualityDomain);
				GetEleOrder(QualityDomain, 0) |= Domain;
				GetEleOrder(QualityDomain, 1) |= AttentionSuperIndex;
				Element QualityResult;
				NewUIntElementFunction(EmptyElement, QualityResult);
				CoreKRSQualitySelectCMDFunction(QualityDomain, QualityResult);
				ReleaseElementFunction(EmptyElement, QualityDomain);

				if (GetUIntElement(QualityResult) == 0) {
					ReleaseElementFunction(EmptyElement, QualityResult);
					IntentionalityCMDSelectFailPrintfFunction(EmptyElement, EmptyElement);

					getchar();
				}
				else {
					ReleaseElementFunction(EmptyElement, QualityResult);
					AddIntentionalityObjectFunction(AttentionSuperIndex, Range);
				}
			}
			else {
				AddIntentionalityObjectFunction(AttentionSuperIndex, Range);
			}
		}
		else {
			IntentionalitySingleManageCMDAddIntentionalityRepeatPrintfFunction(EmptyElement, EmptyElement);
		}

		return true;
	}

	Map IntentionalitySingleManageCMDAddIntentionalityMain(&ElementOrderSet, &IntentionalityObjectSet, IntentionalitySingleManageCMDAddIntentionalityMainFunction);

	bool IntentionalitySingleManageCMDDeleteIntentionalityMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Enter the UInt value corresponding to the intentional SuperIndex that you intend to delete.\n";

		std::cout << "Value:\t";

		return true;
	}

	Map IntentionalitySingleManageCMDDeleteIntentionalityMainPrintf(&NullElementSet, &NullElementSet, IntentionalitySingleManageCMDDeleteIntentionalityMainPrintfFunction);

	bool IntentionalitySingleManageCMDDeleteIntentionalityMainFunction(Element& Domain, Element& Range)
	{
		IntentionalitySingleManageCMDDeleteIntentionalityMainPrintfFunction(EmptyElement, EmptyElement);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element DeleteSuperIndex;
		
		std::cin >> GetUIntElement(UIntElement);

		UIntToSuperIndexFunction(UIntElement, DeleteSuperIndex);

		GetEleOrder(ParaPair, 0) |= DeleteSuperIndex;
		GetEleOrder(ParaPair, 1) |= Range;
		SelectIntentionalityObjectFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			IntentionalityCMDSelectFailPrintfFunction(EmptyElement, EmptyElement);

			getchar();
		}
		else {
			RemoveIntentionalityObjectFunction(UIntElement, Range);
		}

		return true;
	}

	Map IntentionalitySingleManageCMDDeleteIntentionalityMain(&NullElementSet, &IntentionalityObjectSet, IntentionalitySingleManageCMDDeleteIntentionalityMainFunction);

	bool IntentionalitySingleManageCMDShowIntentionalityMainFunction(Element& Domain, Element& Range)
	{
		system("cls");

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, 0)); midI++) {
			SuperIndexToUIntFunction(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), midI), 0), UIntElement);

			std::cout << GetUIntElement(UIntElement) << std::endl;
		}

		getchar();
		getchar();

		return true;
	}

	Map IntentionalitySingleManageCMDShowIntentionalityMain(&IntentionalityObjectSet, &NullElementSet, IntentionalitySingleManageCMDShowIntentionalityMainFunction);

	bool IntentionalitySingleManageCMDReconstructInformationPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Entry the UInt ccalue for the Intentionality SuperIndex you want to operate.\n";

		std::cout << "Value:\t";

		return true;
	}

	Map IntentionalitySingleManageCMDReconstructInformationPrintf(&NullElementSet, &NullElementSet, IntentionalitySingleManageCMDReconstructInformationPrintfFunction);

	bool IntentionalitySingleManageCMDReconstructInformationPrintf_1_Function(Element& Domain, Element& Range)
	{
		std::cout << "Here is the list about Informtaion type.\n";

		std::cout << "1. Stream Type.\n";

		std::cout << "2. Super Index.\n";

		std::cout << "3. Super Index Order.\n";

		std::cout << "4. Return.\n";

		return true;
	}

	Map IntentionalitySingleManageCMDReconstructInformationPrintf_1(&NullElementSet, &NullElementSet, IntentionalitySingleManageCMDReconstructInformationPrintf_1_Function);

	bool IntentionalitySingleManageCMDReconstructStreamPrintfFunction(Element& Domain, Element& Range)
	{
		std::cout << "Entry A Stirng:\n";

		return true;
	}

	Map IntentionalitySingleManageCMDReconstructStreamPrintf(&NullElementSet, &NullElementSet, IntentionalitySingleManageCMDReconstructStreamPrintfFunction);

	bool IntentionalitySingleManageCMDReconstructStreamFunction(Element& Domain, Element& Range)
	{
		Element StreamElement;
		
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= Range;
		GetIntentionalityObjectFunction(ParaPair, StreamElement);

		ReleaseElementFunction(EmptyElement, StreamElement);

		Element StringElement;
		NewStringFunction(EmptyElement, StringElement);

		IntentionalitySingleManageCMDReconstructStreamPrintfFunction(EmptyElement, EmptyElement);

		std::cin >> GetStringElement(StringElement);

		StringToStreamFunction(StringElement, StreamElement);

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) &= StreamElement;
		PutIntentionalityObjectFunction(ParaPair, Range);

		ReleaseStringFunction(EmptyElement, StringElement);

		return true;
	}

	Map IntentionalitySingleManageCMDReconstructStream(&UIntSet, &IntentionalityObjectSet, IntentionalitySingleManageCMDReconstructStreamFunction);

	bool IntentionalitySingleManageCMDReconstructSuperIndexPrintfFunction(Element& Domain, Element& Range)
	{
		std::cout << "Entry A UInt:\n";

		return true;
	}

	Map IntentionalitySingleManageCMDReconstructSuperIndexPrintf(&NullElementSet, &NullElementSet, IntentionalitySingleManageCMDReconstructSuperIndexPrintfFunction);

	bool IntentionalitySingleManageCMDReconstructSuperIndexFunction(Element& Domain, Element& Range)
	{
		Element SuperIndexElement;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= Range;
		GetIntentionalityObjectFunction(ParaPair, SuperIndexElement);

		ReleaseElementFunction(EmptyElement, SuperIndexElement);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		IntentionalitySingleManageCMDReconstructSuperIndexPrintfFunction(EmptyElement, EmptyElement);

		std::cin >> GetUIntElement(UIntElement);

		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) &= SuperIndexElement;
		PutIntentionalityObjectFunction(ParaPair, Range);

		return true;
	}

	Map IntentionalitySingleManageCMDReconstructSuperIndex(&UIntSet, &IntentionalityObjectSet, IntentionalitySingleManageCMDReconstructSuperIndexFunction);

	bool IntentionalitySingleManageCMDReconstructSuperIndexOrderPrintfFunction(Element& Domain, Element& Range)
	{
		std::cout << "Enter the number of Super Index.\n";

		std::cout << "Enter A UInt:\t";

		return true;
	}

	Map IntentionalitySingleManageCMDReconstructSuperIndexOrderPrintf(&NullElementSet, &NullElementSet, IntentionalitySingleManageCMDReconstructSuperIndexOrderPrintfFunction);

	bool IntentionalitySingleManageCMDReconstructSuperIndexOrderFunction(Element& Domain, Element& Range)
	{
		Element InformationElement;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element NewOrder;

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= Range;
		GetIntentionalityObjectFunction(ParaPair, InformationElement);

		ReleaseElementFunction(EmptyElement, InformationElement);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		IntentionalitySingleManageCMDReconstructSuperIndexOrderPrintfFunction(EmptyElement, EmptyElement);

		std::cin >> GetUIntElement(UIntElement);

		UIntNewElementOrderFunction(UIntElement, NewOrder);

		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(NewOrder); midI++) {
			std::cout << "Entry A UInt:\t";

			std::cin >> GetUIntElement(UIntElement);
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(NewOrder, midI));
		}

		StreamOrderToStreamFunction(NewOrder, InformationElement);

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) &= InformationElement;
		PutIntentionalityObjectFunction(ParaPair, Range);

		for (midI = 0; midI < GetEleOrderSize(NewOrder); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(NewOrder, midI));
		}

		return true;
	}

	Map IntentionalitySingleManageCMDReconstructSuperIndexOrder(&UIntSet, &IntentionalityObjectSet, IntentionalitySingleManageCMDReconstructSuperIndexOrderFunction);

	bool IntentionalitySingleManageCMDReconstructInformationMainFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element OperateSuperIndex;

		IntentionalitySingleManageCMDReconstructInformationPrintfFunction(EmptyElement, EmptyElement);

		std::cin >> GetUIntElement(UIntElement);

		UIntToSuperIndexFunction(UIntElement, OperateSuperIndex);

		GetEleOrder(ParaPair, 0) |= OperateSuperIndex;
		GetEleOrder(ParaPair, 1) |= Range;
		SelectIntentionalityObjectFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			IntentionalityCMDSelectFailPrintfFunction(EmptyElement, EmptyElement);

			getchar();
		}
		else {
			unsigned int SwitchIndex;

			IntentionalitySingleManageCMDReconstructInformationPrintf_1_Function(EmptyElement, EmptyElement);

			std::cin >> SwitchIndex;

			switch (SwitchIndex) {
			case 1:
				IntentionalitySingleManageCMDReconstructStreamFunction(UIntElement, Range);
				break;
			case 2:
				IntentionalitySingleManageCMDReconstructSuperIndexFunction(UIntElement, Range);
				break;
			case 3:
				IntentionalitySingleManageCMDReconstructSuperIndexOrderFunction(UIntElement, Range);
			default:
				break;
			}

		}

		return true;
	}

	Map IntentionalitySingleManageCMDReconstructInformationMain(&NullElementSet, &IntentionalityObjectSet, IntentionalitySingleManageCMDReconstructInformationMainFunction);

	bool IntentionalitySingleManageCMDShowFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element ShowSuperIndex;
		GetUIntElement(UIntElement) = KRSIntentionalityISIOffset + IntentionalitySuperIndex::ShowStream;
		UIntToSuperIndexFunction(UIntElement, ShowSuperIndex);

		GetEleOrder(ParaPair, 0) |= ShowSuperIndex;
		GetEleOrder(ParaPair, 1) |= Domain;
		SelectIntentionalityObjectFunction(ParaPair, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			std::cout << "The Intentionality Object didn't have Show Stream Intentionality.\n";
		}
		else {
			Element Information;

			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= Domain;
			ReadIntentionalityObjectFunction(ParaPair, Information);

			if (NullElementSetTest(Information, NullElementSet)) {
				std::cout << "The Intentionality Object didn't have Show Stream Intentionality.\n";
			}
			else {
				std::cout << "Show:\t" << Information.KeySpace << std::endl;
			}

			ZeroElementFunction(EmptyElement, Information);
		}

		return true;
	}

	Map IntentionalitySingleManageCMDShow(&IntentionalityObjectSet, &NullElementSet, IntentionalitySingleManageCMDShowFunction);

	bool IntentionalitySingleManageCMDReconstructFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(Range); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, midI), 0));
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, midI), 1));
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, midI));
		}

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map IntentionalitySingleManageCMDReconstruct(&NullElementSet, &IntentionalityObjectSet, IntentionalitySingleManageCMDReconstructFunction);

	bool IntentionalitySingleManageCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here is a list of single intentionality object manager.\n";

		std::cout << "Here is the Intentionality Object CMD Shoud:\n";

		IntentionalitySingleManageCMDShowFunction(Domain, EmptyElement);

		std::cout << std::endl;

		std::cout << "1. Add Intentionality.\n";

		std::cout << "2. Delete Intentionality.\n";

		std::cout << "3. Reconstruct Intentionality Information.\n";

		std::cout << "4. Show All Intentionality.\n";

		std::cout << "5. Return.\n";

		std::cout << "10001. Reconstruct.\n";

		return true;
	}

	Map IntentionalitySingleManageCMDMainPrintf(&IntentionalityObjectSet, &NullElementSet, IntentionalitySingleManageCMDMainPrintfFunction);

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

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRSSuperIndex;

		Element SubEESSuperIndex;
		GetUIntElement(UIntElement) = 0;
		UIntToSuperIndexFunction(UIntElement, SubEESSuperIndex);

		Element ZeroElement;

		GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, ZeroElement);

		ReleaseElementFunction(EmptyElement, SubEESSuperIndex);
		CopyElementFunction(ZeroElement, SubEESSuperIndex);
		ZeroElementFunction(EmptyElement, ZeroElement);
		
		Element IntentionalityObject;

		GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= Range;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		
		GetElementEnvironmentSearcherFunction(ParaOrder, IntentionalityObject);

		while (WhileState) {
			IntentionalitySingleManageCMDMainPrintfFunction(IntentionalityObject, EmptyElement);

			if (!(std::cin >> SwitchIndex)) SwitchIndex = 0;

			switch (SwitchIndex) {
			case 1:
				IntentionalitySingleManageCMDAddIntentionalityMainFunction(Domain, IntentionalityObject);
				break;
			case 2:
				IntentionalitySingleManageCMDDeleteIntentionalityMainFunction(EmptyElement, IntentionalityObject);
				break;
			case 3:
				IntentionalitySingleManageCMDReconstructInformationMainFunction(EmptyElement, IntentionalityObject);
				break;
			case 4:
				IntentionalitySingleManageCMDShowIntentionalityMainFunction(IntentionalityObject, EmptyElement);
				break;
			case 10001:
				IntentionalitySingleManageCMDReconstructFunction(EmptyElement, IntentionalityObject);
				break;
			default:
				WhileState = false;
				break;
			}
		}

		GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= Range;
		GetEleOrder(ParaOrder, 2) &= IntentionalityObject;
		PutElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Domain, Environment::EES));

		return true;
	}

	Map IntentionalitySingleManageCMDMain(&ElementOrderSet, &OrderedPairSet, IntentionalitySingleManageCMDMainFunction);
}