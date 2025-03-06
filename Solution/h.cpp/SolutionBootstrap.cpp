#include"SolutionBootstrap.h"

namespace Q_A {
	namespace IntentionalCreater {
		bool CreaterIntentional_SBIIAOIFunction(Element& Domain, Element& Range)
		{
			using namespace Intentional_SuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalSuperIndex;
			GetUIntElement(UIntElement) = SBIIAOI;
			UIntToSuperIndexFunction(UIntElement, IntentionalSuperIndex);

			Element Address;
			IntentionalSuperIndexToTxtAddressFunction(IntentionalSuperIndex, Address);

			Element IntentionalFstream;
			NewFstreamFunction(EmptyElement, IntentionalFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalFstream);

			Element IntentionalObject;

			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, IntentionalObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + EmptyIntentional;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + EmptyIntentional;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalObject, 1), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalObject, 1), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalObject, 2));
			GetUIntElement(UIntElement) = ISIOffset + SBIIAOI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalObject, 2), 0));

			FstreamWriteIntentionalObjectFunction(IntentionalObject, IntentionalFstream);

			CloseFstreamFunction(EmptyElement, IntentionalFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalFstream);

			ReleaseIntentionalObjectFunction(EmptyElement, IntentionalObject);

			return true;
		}

		Map CreaterIntentional_SBIIAOI(&NullElementSet, &NullElementSet, CreaterIntentional_SBIIAOIFunction);
	}
}