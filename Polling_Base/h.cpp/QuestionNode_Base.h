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
		constexpr unsigned int MapActiveState				= 5;
	}

	namespace QuestionNode_StateCode {
		constexpr unsigned int Error		= 0;
		constexpr unsigned int Wait			= 1;
		constexpr unsigned int Finish		= 2;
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

	namespace QuestionNodeOrder_Struct {
		constexpr unsigned int QNO_Order		= 0;
		constexpr unsigned int QNO_Parameter	= 1;
			constexpr unsigned int QNO_PageSize		= 0;
			constexpr unsigned int QNO_First		= 1;
			constexpr unsigned int QNO_End			= 2;
			constexpr unsigned int QNO_ExpandSize	= 3;
			constexpr unsigned int QNO_RetainSize	= 4;
			constexpr unsigned int QNO_OrderSize	= 5;
	}

	using namespace QuestionNodeOrder_Struct;

	bool QuestionNodeOrderTest(Element& Ele, Set& S);

	extern Set QuestionNodeOrder;

	bool NewQuestionNodeOrderFunction(Element& Domain, Element& Range);

	extern Map NewQuestionNodeOrder;

	bool ExpandQuestionNodeOrderFunction(Element& Domain, Element& Range);

	extern Map ExpandQuestionNodeOrder;

	bool ReadQuestionNodeOrderFunction(Element& Domain, Element& Range);

	extern Map ReadQuestionNodeOrder;

	bool GetQuestionNodeOrderFunction(Element& Domain, Element& Range);

	extern Map GetQuestionNodeOrder;
	
	bool PutQuestionNodeOrderFunction(Element& Domain, Element& Range);

	extern Map PutQuestionNodeOrder;

	bool QuestionNodeOrderEmptyTestFunction(Element& Domain, Element& Range);

	extern Map QuestionNodeOrderEmptyTest;

	bool ReleaseQuestionNodeOrderFunction(Element& Domain, Element& Range);

	extern Map ReleaseQuestionNodeOrder;

	namespace QuestionMap_Struct {
		constexpr unsigned int QM_Order_Processed		= 0;
		constexpr unsigned int QM_Order_Tractable		= 1;
		constexpr unsigned int QM_Order_Pending			= 2;
		constexpr unsigned int QM_Order_Untractable		= 3;
	}

	using namespace QuestionMap_Struct;

	bool QuestionMapSetTest(Element& Ele, Set& S);

	extern Set QuestionMapSet;

	bool ResloveQuestionMapAddressFunction(Element& Domain, Element& Range);

	extern Map ResloveQuestionMapAddress;

	bool CompoundQuestionMapAddressFunction(Element& Domain, Element& Range);

	extern Map CompoundQuestionMapAddress;

	bool NewQuestionMapFunction(Element& Domain, Element& Range);

	extern Map NewQuestionMap;

	bool ReleaseQuestionMapFunction(Element& Domain, Element& Range);

	extern Map ReleaseQuestionMap;
}