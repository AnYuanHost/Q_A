#include"CMD.h"
using namespace std;


namespace Q_A {

	bool CMDGetStringLineFunction(Element& Domain, Element& Range)
	{
		cout << "1" << endl;
		std::string st;
		NewStringFunction(EmptyElement, Range);
		if (!StringSetTest(Range, StringSet)) {
			throw Q_A::ExceptionCode::MapError;
		}
		std::cin >> st;
		GetStringElement(Range) = st;

		return true;
	}

	Map CMDGetStringLine(&NullElementSet, &StringSet, CopyOrderedPairFunction);

	bool CMDPutStringLineFunction(Element& Domain, Element& Range)
	{
		if (Domain.KeySpace == nullptr) {
			throw Q_A::ExceptionCode::OrderEmpty;
		}
		cout << GetStringElement(Domain) << endl;
		return true;
	}

	Map CMDPutStringLine(&StringSet, &NullElementSet, CopyOrderedPairFunction);

	bool CMDcommandFunction(Element& Domain, Element& Range)
	{
		Element command;
		NewStringFunction(EmptyElement, command);

		cout << "CMD is ready" << endl;

		while (true)
		{
			cout << "Q_A/User";
			CMDGetLineFunction(EmptyElement, command);

		}
	}

	Map CMDcommand(&NullElementSet, &NullElementSet, CopyOrderedPairFunction);
}
