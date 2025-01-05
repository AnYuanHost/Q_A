#pragma once
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"

namespace Q_A {
	namespace QuestionNode_Struct {
		constexpr unsigned int AntecedentQuestionOrder		= 0;
		constexpr unsigned int PostQuestionOrder			= 1;
		constexpr unsigned int MapInformation				= 2;
		constexpr unsigned int DomainTree					= 3;
		constexpr unsigned int RangeTree					= 4;
	}

	using namespace QuestionNode_Struct;

	bool QuestionParameterNodeTest(Element& Ele, Set& S);

	extern Set QuestionParameterNode;

	bool QuestionNodeSetTest(Element& Ele, Set& S);

	extern Set QuestionNodeSet;

	bool NewQuestionNodeFunction(Element& Domain, Element& Range);

	extern Map NewQuestionNode;

	bool SetQuestionNodeAntecedentFunction(Element& Domain, Element& Range);

	extern Map SetQuestionNodeAntecedent;

	bool GetQuestionNodeAntecedentFunction(Element& Domain, Element& Range);

	extern Map GetQuestionNodeAntecedent;

	bool SetQuestionNodePostFunction(Element& Domain, Element& Range);

	extern Map SetQuestionNodePost;

	bool GetQuestionNodePostFunction(Element& Domain, Element& Range);

	extern Map GetQuestionNodePost;

	bool SetQuestionNodeMapInformationFunction(Element& Domain, Element& Range);

	extern Map SetQuestionNodeMapInformation;

	bool GetQuestionNodeDomainFunction(Element& Domain, Element& Range);

	extern Map GetQuestionNodeDomain;

	bool SetQuestionNodeDomainFunction(Element& Domain, Element& Range);

	extern Map SetQuestionNodeDomain;

	bool GetQuestionNodeRangeFunction(Element& Domain, Element& Range);

	extern Map GetQuestionNodeRange;

	bool SetQuestionNodeRangeFunction(Element& Domain, Element& Range);

	extern Map SetQuestionNodeRange;

	bool ReleaseQuestionNodeFunction(Element& Domain, Element& Range);

	extern Map ReleaseQuestionNode;
}