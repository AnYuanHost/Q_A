#pragma once
#include"ESM_Manage.h"
#include"../../Question_Answer/h.cpp/All_Q_A.h"


namespace Q_A {
	extern Element EE_OrderTreeRoot;

	bool ElementEnvironmentNodeTest(Element& Ele, Set& S);

	extern Set ElementEnvironmentNode;

constexpr auto EnvironmentElementOrderStep = 64;

constexpr auto EnvironmentSubEnvironmentStep = 16;

constexpr auto SubEnvironmentSearchStep = 16;
	
	bool EEOrderTreeRootInitializeFunction(Element& Domain, Element& Range);

	extern Map EEOrderTreeRootInitialize;

	bool NewElementEnvironmentNodeFunction(Element& Domain, Element& Range);

	extern Map NewElementEnvironment;

	bool AddSubEnvironmentFunction(Element& Domain, Element& Range);

	extern Map AddSubEnvironment;

	bool AddSubEnvironmentToRootFunction(Element& Domain, Element& Range);

	extern Map AddSubEnvironmentToRoot;

	bool SubElementEnvironmentSearcherSetTest(Element& Ele, Set& S);

	extern Set SubElementEnvironmentSearcherSet;

	bool ElementEnvironmentSearcherSetTest(Element& Ele, Set& S);

	extern Set ElementEnvironmentSearcherSet;

	bool NewElementEnvironmentSearchFunction(Element& Domain, Element& Range);

	extern Map NewElementEnvironmentSearch;

	bool NewSubElementEnvironmentSearcherFunction(Element& Domain, Element& Range);

	extern Map NewSubElementEnvironmentSearcher;

	bool SubElementEnvironmentSearcherToWholeFunction(Element& Domain, Element& Range);

	extern Map SubElementEnvironmentSearcherToWhole;

	bool AddElementEnvironmentSearcherToEnvironmentNodeFunction(Element& Domain, Element& Range);

	extern Map AddElementEnvironmentSearcherToEnvironmentNode;

	bool DeleteSubEESFromEESFunction(Element& Domain, Element& Range);

	extern Map DeleteSubEESFromEES;

	bool SelectElementIndexInSubElementEnvironmentFunction(Element& Domain, Element& Range);

	extern Map SelectElementIndexInSubElementEnvironment;

	bool SelectElementIndexInElementEnvironmentFunction(Element& Domain, Element& Range);

	extern Map SelectElementIndexInElementEnvironment;

	bool LoginElementIndexInElementEnvironmentFunction(Element& Domain, Element& Range);

	extern Map LoginElementIndexInElementEnvironment;

	bool LogoutElementIndexInElementEnvironmentFunction(Element& Domain, Element& Range);

	extern Map LogoutElementIndexInElementEnvironment;

	bool SortElementEnvironmentNodeFunction(Element& Domain, Element& Range);

	extern Map SortElementEnvironmentNode;
}