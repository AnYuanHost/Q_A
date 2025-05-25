#include"Initialize_CMD.h"

namespace Q_A {

	using namespace Environment;

	bool MainInitializeFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		GetUIntElement(UIntElement) = EnvironmentOrderLength;
		UIntNewElementOrderFunction(UIntElement, Range);

		Element EnvironmentElement;
		NewElementEnvironmentFunction(EmptyElement, EnvironmentElement);

		NewElementEnvironmentSearcherFunction(EmptyElement, GetEleOrder(Range, EES));

		GetEleOrder(ParaOrder, 0) |= EnvironmentElement;
		ElementEnvironmentLoginMapFunction(EmptyElement, GetEleOrder(ParaOrder, 1));

		PutEESEnvironmentFunction(ParaOrder, GetEleOrder(Range, EES));

		Element _8BitSubEES;
		New8BitSearcherFunction(EmptyElement, _8BitSubEES);

		LoginMap8BitSearcherFunction(EmptyElement, GetEleOrder(ParaOrder, 2));

		GetUIntElement(UIntElement) = 0;
		UIntToSuperIndexFunction(UIntElement, GetEleOrder(ParaOrder, 0));

		GetEleOrder(ParaOrder, 1) |= _8BitSubEES;

		LoginSubEESEESFunction(ParaOrder, GetEleOrder(Range, EES));

		ReleaseElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));

		Element SuperIndexSubEES;
		NewSuperIndexSubEESFunction(EmptyElement, SuperIndexSubEES);

		LoginSuperIndexSubEESMapSetFunction(EmptyElement, GetEleOrder(ParaOrder, 2));

		GetUIntElement(UIntElement) = 1;
		UIntToSuperIndexFunction(UIntElement, GetEleOrder(ParaOrder, 0));

		GetEleOrder(ParaOrder, 1) |= SuperIndexSubEES;

		LoginSubEESEESFunction(ParaOrder, GetEleOrder(Range, EES));

		ReleaseElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));

		Element LexOrderSubEES;
		NewLexOrderEESFunction(EmptyElement, LexOrderSubEES);

		LoginLexOrderEESMapSetFunction(EmptyElement, GetEleOrder(ParaOrder, 2));

		GetUIntElement(UIntElement) = 2;
		UIntToSuperIndexFunction(UIntElement, GetEleOrder(ParaOrder, 0));

		GetEleOrder(ParaOrder, 1) |= LexOrderSubEES;

		LoginSubEESEESFunction(ParaOrder, GetEleOrder(Range, EES));

		ReleaseElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));

		Element _8BitSuperIndex;
		GetUIntElement(UIntElement) = 0;
		UIntToSuperIndexFunction(UIntElement, _8BitSuperIndex);

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_ElementEnvironmentSearcher;
		GetEleOrder(ParaOrder, 0) |= _8BitSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		LoginElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, EES));

		GetEleOrder(ParaOrder, 0) |= _8BitSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, EES);
		PutElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, EES));

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_ElementEnvironment;
		GetEleOrder(ParaOrder, 0) |= _8BitSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		LoginElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, EES));

		GetEleOrder(ParaOrder, 0) |= _8BitSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= EnvironmentElement;
		PutElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, EES));

		GetUIntElement(UIntElement) = 1;
		UIntToSuperIndexFunction(UIntElement, GetEleOrder(Range, SubEES));

		Element IntentionalityAllocator;
		NewIntentionalitySuperIndexManagerFunction(EmptyElement, IntentionalityAllocator);



		ZeroElementFunction(EmptyElement, _8BitSubEES);
		ZeroElementFunction(EmptyElement, EnvironmentElement);

		return true;
	}

	Map MainInitialize(&NullElementSet, &NullElementSet, MainInitializeFunction);
}