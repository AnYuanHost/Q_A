#include"Dictionaries_CMD.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Intentionality/h.cpp/All_Intentionality.h"
#include"Initialize_CMD.h"
#include"Math/h.cpp/All_Math.h"
#include"I_O/h.cpp/All_I_O.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"

#include<iostream>

namespace Q_A {

	bool OpenIntentionalitySuperIndexDictionariesFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element DictionariesSuperIndex;
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SIIDI;
		UIntToSuperIndexFunction(UIntElement, DictionariesSuperIndex);

		Element FstreamAddress;
		IntentionalitySuperIndexToTxtAddressFunction(DictionariesSuperIndex, FstreamAddress);

		Element Fstream;
		NewFstreamFunction(EmptyElement, Fstream);

		OpenFstreamFunction(FstreamAddress, Fstream);

		Element DictionariesObject;
		FstreamReadIntentionalityObjectFunction(Fstream, DictionariesObject);

		CloseFstreamFunction(EmptyElement, Fstream);
		ReleaseFstreamFunction(EmptyElement, Fstream);

		Element CannedDataSuperIndex;
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
		UIntToSuperIndexFunction(UIntElement, CannedDataSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
		GetEleOrder(ParaOrder, 1) |= DictionariesObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		Element DictionariesInformation;

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= DictionariesObject;
		ReadIntentionalityObjectFunction(ParaOrder, DictionariesInformation);

		Element Dictionaries;
		NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, Dictionaries);

		InformationToIntentionalitySuperIndexDictionariesFunction(DictionariesInformation, Dictionaries);

		ReleaseIntentionalityObjectFunction(EmptyElement, DictionariesObject);

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);
		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRSSuperIndex;

		Element _8BitSubEESSuperIndex;
		GetUIntElement(UIntElement) = 0;
		UIntToSuperIndexFunction(UIntElement, _8BitSubEESSuperIndex);

		GetEleOrder(ParaOrder, 0) |= _8BitSubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		LoginElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Domain, Environment::EES));

		SortElementEnvironmentSearcherFunction(EmptyElement, GetEleOrder(Domain, Environment::EES));

		Element KRSSuperIndex;
		GetUIntElement(UIntElement) = 1;
		UIntToSuperIndexFunction(UIntElement, KRSSuperIndex);

		GetEleOrder(ParaOrder, 0) |= _8BitSubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		CopyElementFunction(KRSSuperIndex, GetEleOrder(ParaOrder, 2));
		PutElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Domain, Environment::EES));

		Element SuperIndexSubEESParameter;
		NewSuperIndexSubEESDefaultParameterFunction(EmptyElement, SuperIndexSubEESParameter);

		Element SuperIndexSubEESElement;
		NewSuperIndexSubEESFunction(SuperIndexSubEESParameter, SuperIndexSubEESElement);

		GetEleOrder(ParaOrder, 0) |= KRSSuperIndex;
		GetEleOrder(ParaOrder, 1) &= SuperIndexSubEESElement;
		LoginSuperIndexSubEESMapSetFunction(EmptyElement, GetEleOrder(ParaOrder, 2));

		LoginSubEESEESFunction(ParaOrder, GetEleOrder(Domain, Environment::EES));

		GetEleOrder(ParaOrder, 0) |= KRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= Dictionaries;

		SystemLoginIntentionalitySuperIndexDictionariesFunction(ParaOrder, GetEleOrder(Domain, Environment::EES));

		ZeroElementFunction(EmptyElement, DictionariesInformation);

		return true;
	}

	Map OpenIntentionalitySuperIndexDictionaries(&ElementOrderSet, &NullElementSet, OpenIntentionalitySuperIndexDictionariesFunction);

	bool UpdateIntentionalitySuperIndexDictionariesFunction(Element& Domain, Element& Range)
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

		Element CoreKRSSuperIndex;

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 0) |= SystemSubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, CoreKRSSuperIndex);

		Element IntentionalitySuperIndex;
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SIIDI;
		UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

		Element DictionariesIntentionality;

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, DictionariesIntentionality);

		Element IntentionalityManage;

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_IntentionalityAllotor;
		GetEleOrder(ParaOrder, 0) |= SystemSubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityManage);

		Element DictionariesElement;
		NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, DictionariesElement);

		IntentionalitySuperIndexManagerToDictionariesFunction(IntentionalityManage, DictionariesElement);

		Element InformationElement;

		IntentionalitySuperIndexDictionariesToInformationFunction(DictionariesElement, InformationElement);

		ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);

		ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
		UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

		Element ZeroElement;

		GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
		GetEleOrder(ParaOrder, 1) |= DictionariesIntentionality;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= DictionariesIntentionality;
		GetIntentionalityObjectFunction(ParaOrder, ZeroElement);

		ReleaseElementFunction(EmptyElement, ZeroElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) &= InformationElement;
		PutIntentionalityObjectFunction(ParaOrder, DictionariesIntentionality);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= DictionariesElement;
		FstreamPutIntentionalitySuperIndexDictionariesFunction(ParaOrder, GetEleOrder(Domain, Environment::EES));

		ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, DictionariesElement);

		ZeroElementFunction(EmptyElement, DictionariesIntentionality);
		ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);
		ZeroElementFunction(EmptyElement, IntentionalityManage);

		return true;
	}

	Map UpdateIntentionalitySuperIndexDictionaries(&ElementOrderSet, &NullElementSet, UpdateIntentionalitySuperIndexDictionariesFunction);

	bool DictionariesCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here is the list of relevant operations for Dictionaries CMD.\n";

		std::cout << "1. Load Intentionality Super Index Dictionaries.\n";

		std::cout << "2. Update Intentionality Super Index Dictionaries.\n";

		std::cout << "3. Return.\n";

		return false;
	}

	Map DictionariesCMDMainPrintf(&NullElementSet, &NullElementSet, DictionariesCMDMainPrintfFunction);

	bool DictionariesCMDMainFunction(Element& Domain, Element& Range)
	{
		unsigned int SwitchUInt;

		bool WhileState;

		WhileState = true;
		while (WhileState) {
			
			DictionariesCMDMainPrintfFunction(EmptyElement, EmptyElement);

			std::cin >> SwitchUInt;
			switch (SwitchUInt) {
			case 1:
				OpenIntentionalitySuperIndexDictionariesFunction(Domain, EmptyElement);
				break;
			case 2:
				UpdateIntentionalitySuperIndexDictionariesFunction(Domain, EmptyElement);
				break;
			default:
				WhileState = false;
				break;
			}
		}

		return true;
	}

	Map DictionariesCMDMain(&ElementOrderSet, &NullElementSet, DictionariesCMDMainFunction);
}