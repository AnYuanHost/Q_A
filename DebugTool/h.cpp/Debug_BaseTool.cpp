#include"Debug_BaseTool.h"

namespace Q_A {
	bool DebugTestCodeFunction(Element& Domain, Element& Range)
	{
		Element EleTest;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element SystemSuperIndex;
		GetUIntElement(UIntElement) = 0;
		UIntToSuperIndexFunction(UIntElement, SystemSuperIndex);

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);

		Element CoreKRSSuperIndex;

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRS;
		GetEleOrder(ParaOrder, 0) |= SystemSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, CoreKRSSuperIndex);

		Element IntentionalitySuperIndex;

		Element IntentionalityObject;

		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ISIMI;
		UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityObject);

		EleTest |= GetEleOrder(IntentionalityObject, 0);
		EleTest |= GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0);

		ZeroElementFunction(EmptyElement, IntentionalityObject);

		ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);
		ZeroElementFunction(EmptyElement, EleTest);

		return true;
	}

	Map DebugTestCode(&UniversalSet, &UniversalSet, DebugTestCodeFunction);
}