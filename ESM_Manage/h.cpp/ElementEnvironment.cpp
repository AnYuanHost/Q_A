#include"ElementEnvironment.h"

namespace Q_A {
	Element ESM_Manange_OrderTreeHead(0, nullptr);

	bool ElementEnvironmentNodeTest(Element& Ele, Set& S)
	{
		return false;
	}

	Set ElementEnvironmentNode(EmptyElement, ElementEnvironmentNodeTest);
}