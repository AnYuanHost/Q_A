#pragma once
#include"ElementEnvironment.h"

namespace Q_A {
#define EES_Sub_IS 10

	bool ElementEnvironmentSearcherTest(Element& Ele, Set& S);

	extern Set ElementEnvironmentSearcher;

	bool SuperIndexSearcherTestFunction(Element& Domain, Element& Range);

	extern Map SuperIndexSearcherTest;

	bool NewElementEnvironmentSearcherFunction(Element& Domain, Element& Range);

	extern Map NewElementEnvironmentSearcher;

	bool NewEES_SISParameterFunction(Element& Domain, Element& Range);

	extern Map NewEES_SISParameter;

	bool PutEESEnvironmentFunction(Element& Domain, Element& Range);

	extern Map PutEESEnvironment;

	bool GetEESEnvironmentFunction(Element& Domain, Element& Range);

	extern Map GetEESEnvironment;

	bool LoginElementEnvironmentSearcherFunction(Element& Domain, Element& Range);

	extern Map LoginElementEnvironmentSearcher;

	bool LogoutElementEnvironmentSearcherFunction(Element& Domain, Element& range);

	extern Map LogoutElementEnvironmentSearcher;

	bool LoginEES_SISFunction(Element& Domain, Element& Range);

	extern Map LoginEES_SIS;

	bool LogoutEES_SISFunction(Element& Domain, Element& Range);

	extern Map LogoutEES_SIS;

}