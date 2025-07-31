#pragma once
#include"E_S_M\h.cpp\All_E_S_M.h"
#include"Language/h.cpp/All_Language.h"

namespace Q_A {

	namespace InformationCreaterDictionaries_Struct {
		constexpr unsigned int ICD_Number		= 0;
		constexpr unsigned int ICD_Order		= 1;
	}

	bool InformationCreaterDictionariesTest(Element& Ele, Set& S);

	extern Set InformationCreaterDictionaries;

	bool NewInformationCreaterDictionariesFunction(Element& Domain, Element& Range);

	extern Map NewInformationCreaterDictionaries;

	bool InformationConstructInformationCreaterDictionariesFunction(Element& Domain, Element& Range);

	extern Map InformationConstructInformationCreaterDictionaries;

	bool SortInformationCreaterDictionariesFunction(Element& Domain, Element& Range);

	extern Map SortInformationCreaterDictionaries;

	bool SelectInformationCreaterDictionariesFunction(Element& Domain, Element& Range);

	extern Map SelectInformationCreaterDictionaries;

	bool ReadInformationCreaterDictionariesFunction(Element& Domain, Element& Range);

	extern Map ReadInformationCreaterDictionaries;

	bool GetInformationCreaterDictionariesFunction(Element& Domain, Element& Range);

	extern Map GetInformationCreaterDictionaries;

	bool PutInformationCreaterDictionariesFunction(Element& Domain, Element& Range);

	extern Map PutInformationCreaterDcitionaries;

	bool ReleaseInformationCreaterDictionariesFunction(Element& Domain, Element& Range);

	extern Map ReleaseInformationCreaterDictionaries;

	bool CopyConstructInformationCreaterDictionariesFunction(Element& Domain, Element& Range);

	extern Map CopyConstructInformationCreaterDictionaries;

	bool InformationToNodeDomainSubEESFunction(Element& Domain, Element& Range);

	extern Map InformationToNodeDomainSubEES;

	bool InformationToNodeDomainInformationFunction(Element& Domain, Element& Range);

	extern Map InformationToNodeDomainInformation;

	bool RecursionUIntSuperIndexInformationConstructNodeDomainFunction(Element& Domain, Element& Range);

	extern Map RecursionUIntSuperIndexInformationConstructNodeDomain;

	bool UIntSuperIndexInformationConstructNodeDomainFunction(Element& Domain, Element& Range);

	extern Map UIntSuperIndexInformationConstructNodeDomain;
}