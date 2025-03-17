#pragma once
#include"E_S_M\h.cpp\All_E_S_M.h"
#include"Language/h.cpp/All_Language.h"

namespace Q_A {

	bool InformationToNodeDomainSubEESFunction(Element& Domain, Element& Range);

	extern Map InformationToNodeDomainSubEES;

	bool InformationToNodeDomainInformationFunction(Element& Domain, Element& Range);

	extern Map InformationToNodeDomainInformation;

	bool RecursionUIntSuperIndexInformationConstructNodeDomainFunction(Element& Domain, Element& Range);

	extern Map RecursionUIntSuperIndexInformationConstructNodeDomain;

	bool UIntSuperIndexInformationConstructNodeDomainFunction(Element& Domain, Element& Range);

	extern Map UIntSuperIndexInformationConstructNodeDomain;
}