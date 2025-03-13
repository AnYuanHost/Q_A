#include"ZeroKRS.h"

namespace Q_A{
	namespace Code_Test {
		bool KRSPollingDrivenTotalTestFunction(Element& Domain, Element& Range)
		{
			InitializeESMLibOrderFunction(EmptyElement, EmptyElement);
			InitializeESMLibNameOrderFunction(EmptyElement, EmptyElement);
			InitializeRecursionSuperIndexFunction(EmptyElement, EmptyElement);
			InitializePollingDrivenZero_MapSearcherFunction(EmptyElement, EmptyElement);
			InitializePollingDrivenZeroZeroMapSuperIndexFunction(EmptyElement, EmptyElement);
			NewUniversalMapSearcherOrderFunction(EmptyElement, UniversalMapSearcherElement);

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);

			Element KRSPDZ;
			NewKRSPollingDrivenZeroFunction(EmptyElement, KRSPDZ);

			Element EES;
			NewElementEnvironmentSearcherFunction(EmptyElement, EES);

			Element _8BitSubEES;
			New8BitSearcherFunction(EmptyElement, _8BitSubEES);

			Element _8BitSubEESSuperIndex;
			GetUIntElement(UIntElement) = 0;
			UIntToSuperIndexFunction(UIntElement, _8BitSubEESSuperIndex);

			Element ElementEnvironment;
			NewElementEnvironmentFunction(EmptyElement, ElementEnvironment);

			Element MapAddressCreaterManager;
			NewAddressCreaterManagerFunction(EmptyElement, MapAddressCreaterManager);

			GetEleOrder(ParaOrder, 0) |= ElementEnvironment;
			ElementEnvironmentLoginMapFunction(EmptyElement, GetEleOrder(ParaOrder, 1));

			PutEESEnvironmentFunction(ParaOrder, EES);

			Element ZeroElement;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ZeroElement);

			CopyElementFunction(_8BitSubEESSuperIndex, GetEleOrder(ZeroElement, 0));
			GetEleOrder(ZeroElement, 1) |= _8BitSubEES;
			LoginMap8BitSearcherFunction(EmptyElement, GetEleOrder(ZeroElement, 2));

			LoginSubEESEESFunction(ZeroElement, EES);

			GetEleOrder(ParaOrder, 0) |= EES;
			LoginEESMapFunction(EmptyElement, GetEleOrder(ParaOrder, 1));
			SetKRSPollingDrivenZeroEESFunction(ParaOrder, KRSPDZ);

			Element _8BitElement;
			New8BitElementFunction(EmptyElement, _8BitElement);

			Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_ElementEnvironmentSearcher;
			GetEleOrder(ParaOrder, 0) |= _8BitSubEESSuperIndex;
			GetEleOrder(ParaOrder, 1) |= _8BitElement;

			LoginElementEnvironmentSearcherFunction(ParaOrder, EES);

			GetEleOrder(ParaOrder, 0) |= _8BitSubEESSuperIndex;
			GetEleOrder(ParaOrder, 1) |= _8BitElement;
			GetEleOrder(ParaOrder, 2) |= EES;

			PutElementEnvironmentSearcherFunction(ParaOrder, EES);

			Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_ElementEnvironment;
			GetEleOrder(ParaOrder, 0) |= _8BitSubEESSuperIndex;
			GetEleOrder(ParaOrder, 1) |= _8BitElement;

			LoginElementEnvironmentSearcherFunction(ParaOrder, EES);

			GetEleOrder(ParaOrder, 0) |= _8BitSubEESSuperIndex;
			GetEleOrder(ParaOrder, 1) |= _8BitElement;
			GetEleOrder(ParaOrder, 2) |= ElementEnvironment;

			PutElementEnvironmentSearcherFunction(ParaOrder, EES);

			Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_PollingDrivenZero;
			GetEleOrder(ParaOrder, 0) |= _8BitSubEESSuperIndex;
			GetEleOrder(ParaOrder, 1) |= _8BitElement;

			LoginElementEnvironmentSearcherFunction(ParaOrder, EES);

			GetEleOrder(ParaOrder, 0) |= _8BitSubEESSuperIndex;
			GetEleOrder(ParaOrder, 1) |= _8BitElement;
			GetEleOrder(ParaOrder, 2) |= KRSPDZ;

			PutElementEnvironmentSearcherFunction(ParaOrder, EES);

			Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_SolutionManager;
			GetEleOrder(ParaOrder, 0) |= _8BitSubEESSuperIndex;
			GetEleOrder(ParaOrder, 1) |= _8BitElement;

			LoginElementEnvironmentSearcherFunction(ParaOrder, EES);

			GetEleOrder(ParaOrder, 0) |= _8BitSubEESSuperIndex;
			GetEleOrder(ParaOrder, 1) |= _8BitElement;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(KRSPDZ, KRSPollingDrivenZero_Struct::KRSPDZ_SolutionManager);

			PutElementEnvironmentSearcherFunction(ParaOrder, EES);

			Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_AddressCreaterManager;
			GetEleOrder(ParaOrder, 0) |= _8BitSubEESSuperIndex;
			GetEleOrder(ParaOrder, 1) |= _8BitElement;

			LoginElementEnvironmentSearcherFunction(ParaOrder, EES);

			GetEleOrder(ParaOrder, 0) |= _8BitSubEESSuperIndex;
			GetEleOrder(ParaOrder, 1) |= _8BitElement;
			GetEleOrder(ParaOrder, 2) |= MapAddressCreaterManager;

			PutElementEnvironmentSearcherFunction(ParaOrder, EES);
			
			KRSPollingDrivenZeroRecursionMainFunction(EmptyElement, KRSPDZ);

			ReleaseUniversalMapSearcherOrderFunction(EmptyElement, UniversalMapSearcherElement);
			ReleaseRecursionSuperIndexFunction(EmptyElement, EmptyElement);
			ReleasePollingDrivenZero_MapSearcherFunction(EmptyElement, EmptyElement);
			ReleasePollingDrivenZeroZeroMapSuperIndexFunction(EmptyElement, EmptyElement);
			ReleaseESMLibOrderFunction(EmptyElement, EmptyElement);
			ReleaseESMLibNameOrderFunction(EmptyElement, EmptyElement);

			return true;
		}

		Map KRSPollingDrivenTotalTest(&NullElementSet, &NullElementSet, KRSPollingDrivenTotalTestFunction);
	}
}