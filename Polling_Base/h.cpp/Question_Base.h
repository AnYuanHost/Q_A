#pragma once
#include"../../E_S_M/h.cpp/All_E_S_M.h"


namespace Q_A {
	bool QuestionFlowNodeTest(Element& Ele, Set& S);

	extern Set QuestionFlowNode;

	bool NewQuestionFlowNodeFunction(Element& Domain, Element& Range);

	extern Map NewQuestionFlowNode;

	bool ReleaseQuestionFlowNodeFunction(Element& Domain, Element& Range);

	extern Map ReleaseQuestionFlowNode;
}