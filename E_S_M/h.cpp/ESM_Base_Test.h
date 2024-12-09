#pragma once
#include"ESM_Base.h"
#include"Exception.h"
#include"Test_Base.h"

namespace Q_A {
	namespace Code_Test{
		bool NewOrderedPairTestFunction(Element& Domain, Element& Range);

		extern Map NewOrderedPairTest;

		bool CopyElementPairTestFunction(Element& Domain, Element& Range);

		extern Map CopyElementPairTest;

		bool GetPairFirstElementTestFunction(Element& Domain, Element& Range);

		extern Map GetPairFirstElementTest;

		bool GetPairSecoundElementTestFunction(Element& Domain, Element& Range);

		extern Map GetPairSecoundElementTest;

		bool PutPairFirstElementTestFunction(Element& Domain, Element& Range);

		extern Map PutPairFirstElementTest;

		bool PutPairSecoundElementTestFunction(Element& Domain, Element& Range);

		extern Map PutPairSecoundElementTest;
	}
}