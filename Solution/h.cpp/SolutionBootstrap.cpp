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

			{
				unsigned int midI;
				Element InformationOrder;

				GetUIntElement(UIntElement) = 6;
				UIntNewElementOrderFunction(UIntElement, InformationOrder);

				for (midI = 0; midI < 6; midI++) {
					NewOrderedPairFunction(EmptyElement, GetEleOrder(InformationOrder, midI));
					
					GetUIntElement(UIntElement) = ISIOffset + CannedData;
					UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(InformationOrder, midI), 1));
				}

				GetUIntElement(UIntElement) = ISIOffset + SBIAOI;
				UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(InformationOrder, 0), 0));
				GetUIntElement(UIntElement) = ISIOffset + SBCNMI;
				UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(InformationOrder, 1), 0));
				GetUIntElement(UIntElement) = ISIOffset + SBCNSI;
				UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(InformationOrder, 2), 0));
				GetUIntElement(UIntElement) = ISIOffset + SBCNII;
				UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(InformationOrder, 3), 0));
				GetUIntElement(UIntElement) = ISIOffset + SBCNILI;
				UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(InformationOrder, 4), 0));
				GetUIntElement(UIntElement) = ISIOffset + SBILI;
				UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(InformationOrder, 5), 0));

				IntentionalAsenderOrderToStreamFunction(InformationOrder, GetEleOrder(GetEleOrder(IntentionalObject, 2), 1));

				ReleaseIntentionalAsenderOrderFunction(EmptyElement, InformationOrder);
			}

			FstreamWriteIntentionalObjectFunction(IntentionalObject, IntentionalFstream);

			CloseFstreamFunction(EmptyElement, IntentionalFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalFstream);

			ReleaseIntentionalObjectFunction(EmptyElement, IntentionalObject);

			return true;
		}

		Map CreaterIntentional_SBIIAOI(&NullElementSet, &NullElementSet, CreaterIntentional_SBIIAOIFunction);
	}
}