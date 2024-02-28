#pragma once
#include"../../E_S_M/h.cpp/ESM_Base.h"

namespace Q_A {
	bool MapActiveOrderSetTest(Element& Ele, Set& S);

	extern Set MapActiveOrderSet;

	bool MapActiveOrderActiveFunction(Element& Domain, Element& Range);

	extern Map MapActiveOrderActive;

	bool MapActiveOrderActiveTestParameterFunction(Element& Domain, Element& Range);

	extern Map MapActiveOrderActiveTestParameter;

	bool MapActiveOrderIndexPairSetTest(Element& Ele, Set& S);

	extern Set MapActiveOrderIndexPairSet;

	bool PutADomainEleMapActiveOrderFunction(Element& Domain, Element& Range);

	extern Map PutADomainEleMapActiveOrder;

	bool PutARangeEleMapActiveOrderFunction(Element& Domain, Element& Range);

	extern Map PutARangeEleMapActiveOrder;

	bool GetADomainEleMapActiveOrderFunction(Element& Domain, Element& Range);

	extern Map GetADomainEleMapActiveOrder;

	bool GetARangeEleMapActiveOrderFunction(Element& Domain, Element& Range);

	extern Map GetARangeEleMapActiveOrder;

	bool BoolUIntPairSetTest(Element& Ele, Set& S);

	extern Set BoolUIntPairSet;

	bool MapActiveOrderIfJumpFunction(Element& Domain, Element& Range);

	extern Map MapActiveOrderIfJump;

	bool MapActiveOrderJumpFunction(Element& Domain, Element& Range);

	extern Map MapActiveOrderJump;
}