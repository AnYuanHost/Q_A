#pragma once
#include"../../E_S_M/h.cpp/All_E_S_M.h"



namespace Q_A {
	bool QuestionFlowNodeTest(Element& Ele, Set& S);

	extern Set QuestionFlowNode;

	bool NewQuestionFlowNodeFunction(Element& Domain, Element& Range);

	extern Map NewQuestionFlowNode;

	bool ReleaseQuestionFlowNodeFunction(Element& Domain, Element& Range);

	extern Map ReleaseQuestionFlowNode;

	bool AntecedentQuestionResetSizeFunction(Element& Domain, Element& Range);

	extern Map AntecedentQuestionResetSize;

	bool AntecedentQuestionResetFunction(Element& Domain, Element& Range);

	extern Map AntecedentQuestionReset;

	bool PostQuestionResetSizeFunction(Element& Domain, Element& Range);

	extern Map PostQuestionResetSize;

	bool PostQuestionResetFunction(Element& Domain, Element& Range);

	extern Map PostQuestionReset;

	bool QuestionDomainResetSizeFunction(Element& Domain, Element& Range);

	extern Map QuestionDomainRestSize;

	bool QuestionDomainResetFunction(Element& Domain, Element& Range);

	extern Map QuestionDomainReset;

	bool QuestionRangeResetSizeFunction(Element& Domain, Element& Range);

	extern Map QuestionRangeResetSize;

	bool QuestionRangeResetFunction(Element& Domain, Element& Range);

	extern Map QuestionRangeReset;

	bool QuestionMapResetFunction(Element& Domain, Element& Range);

	extern Map QuestionMapReset;

	bool QAFlowGraphTest(Element& Ele, Set& S);

	extern Set QAFlowGraph;

	bool NewQAFlowGraphFunction(Element& Domain, Element& Range);

	extern Map NewQAFlowGraph;

	bool ReleaseQAFlowGraphFunction(Element& Domain, Element& Range);

	extern Map ReleaseQAFlowGraph;
}