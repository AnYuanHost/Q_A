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

	extern Map NewElementEnvironmentNode;

	bool AddSubEnvironmentFunction(Element& Domain, Element& Range);

	extern Map AddSubEnvironment;

	bool AddSubEnvironmentToRootFunction(Element& Domain, Element& Range);

	extern Map AddSubEnvironmentToRoot;

	bool SubElementEnvironmentSearcherSetTest(Element& Ele, Set& S);

	extern Set SubElementEnvironmentSearcherSet;

	bool ElementEnvironmentSearcherSetTest(Element& Ele, Set& S);

	extern Set ElementEnvironmentSearcherSet;

	bool NewElementEnvironmentSearcherFunction(Element& Domain, Element& Range);

	extern Map NewElementEnvironmentSearcher;

	bool NewSubElementEnvironmentSearcherFunction(Element& Domain, Element& Range);

	extern Map NewSubElementEnvironmentSearcher;

	bool SubElementEnvironmentSearcherToWholeFunction(Element& Domain, Element& Range);

	extern Map SubElementEnvironmentSearcherToWhole;

	bool DeleteSubEESFromEESFunction(Element& Domain, Element& Range);

	extern Map DeleteSubEESFromEES;

	bool DeleteSubEENodeFromEENodeFunction(Element& Domain, Element& Range);

	extern Map DeleteSubEENodeFromEENode;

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

	bool DefragmentElementEnvironmentNodeFunction(Element& Domain, Element& Range);

	extern Map DefragmentElementEnvironmentNode;

	bool GetElementEnvironmentNodeFunction(Element& Domain, Element& Range);

	extern Map GetElementEnvironmentNode;

	bool PutElementEnvironmentNodeFunction(Element& Domain, Element& Range);

	extern Map PutElementEnvironmentNode;

	bool SelectElementEnvironmentFunction(Element& Domain, Element& Range);

	extern Map SelectElementEnvironment;

	bool SelectSubEESFromEnvironmentFunction(Element& Domain, Element& Range);

	extern Map SelectSubEESFromEnvironment;

	bool SelectQuoteEESOrderInEENodeFunction(Element& Domain, Element& Range);

	extern Map SelectQuoteEESOrderInEENode;
}