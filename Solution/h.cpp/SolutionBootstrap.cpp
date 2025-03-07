#include"SolutionBootstrap.h"

namespace Q_A {
	namespace IntentionalCreater {
		bool CreateIntentional_SBIIAOIFunction(Element& Domain, Element& Range)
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

			Element IntentionalObject;

			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + EmptyIntentional;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + SBIIAOI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalObject, 1), 0));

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

				IntentionalAsenderOrderToStreamFunction(InformationOrder, GetEleOrder(GetEleOrder(IntentionalObject, 1), 1));

				ReleaseIntentionalAsenderOrderFunction(EmptyElement, InformationOrder);
			}

			Element IntentionalFstream;
			NewFstreamFunction(EmptyElement, IntentionalFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalFstream);

			FstreamWriteIntentionalObjectFunction(IntentionalObject, IntentionalFstream);

			CloseFstreamFunction(EmptyElement, IntentionalFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalFstream);

			ReleaseIntentionalObjectFunction(EmptyElement, IntentionalObject);

			return true;
		}

		Map CreateIntentional_SBIIAOI(&NullElementSet, &NullElementSet, CreateIntentional_SBIIAOIFunction);

		bool CreateIntentional_SBCNMIFunction(Element& Domain, Element& Range)
		{
			using namespace Intentional_SuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalSuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBCNMI;
			UIntToSuperIndexFunction(UIntElement, IntentionalSuperIndex);

			Element Address;
			IntentionalSuperIndexToTxtAddressFunction(IntentionalSuperIndex, Address);

			Element IntentionalObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + EmptyIntentional;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalObject, 1), 0));

			{
				unsigned int AimSize = sizeof(unsigned int);

				unsigned int OrderSize, Offset = 0;

				Element MapName;

				Element MapSuperIndexOrder;
				
				Element MapNameAddress;
				GetUIntElement(UIntElement) = 49;
				ResizeElementFunction(UIntElement, MapNameAddress);
				strcpy_s(MapNameAddress.KeySpace, 49, (char*)"..\\Txt\\SolutionBootstrap\\BootstrapMapName.txt");

				Element MapNameFstream;
				NewFstreamFunction(EmptyElement, MapNameFstream);

				Element midString;

				OpenFstreamFunction(MapNameAddress, MapNameFstream);

				WinFileGetUIntFunction(MapNameFstream, UIntElement);
				OrderSize = GetUIntElement(UIntElement);

				UIntNewElementOrderFunction(UIntElement, MapSuperIndexOrder);

				unsigned int midI;
				for(midI = 0;midI < OrderSize;midI++){
					NewStringFunction(EmptyElement, midString);
					WinFileGetStringFunction(MapNameFstream, midString);
					StringToStreamFunction(midString, MapName);

					ElementNameToSuperIndexRQFunction(EmptyElement, GetEleOrder(MapSuperIndexOrder, midI));
					AimSize += GetEleOrder(MapSuperIndexOrder, midI).Size + sizeof(unsigned int);

					ReleaseElementFunction(EmptyElement, MapName);
					ReleaseStringFunction(EmptyElement, midString);
				}

				CloseFstreamFunction(EmptyElement, MapNameFstream);
				ReleaseFstreamFunction(EmptyElement, MapNameFstream);

				GetUIntElement(UIntElement) = AimSize;
				ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalObject, 1), 1));

				*(unsigned int*)(GetEleOrder(GetEleOrder(IntentionalObject, 1), 1).KeySpace + Offset);
				Offset = sizeof(unsigned int);

				for (midI = 0; midI < OrderSize; midI++) {
					GetUIntElement(UIntElement) = Offset;
					GetEleOrder(ParaPair, 0) = GetEleOrder(MapSuperIndexOrder, midI);
					GetEleOrder(ParaPair, 1) = UIntElement;
					StreamPutElementFunction(ParaPair, GetEleOrder(GetEleOrder(IntentionalObject, 1), 1));
					Offset += sizeof(unsigned int) + GetEleOrder(MapSuperIndexOrder, midI).Size;

					ReleaseElementFunction(EmptyElement, GetEleOrder(MapSuperIndexOrder, midI));
				}
				ReleaseElementFunction(EmptyElement, MapSuperIndexOrder);
			}

			Element IntentionalFstream;
			NewFstreamFunction(EmptyElement, IntentionalFstream);

			GetEleOrder(ParaPair, 0) |= Address;
			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalFstream);

			FstreamWriteIntentionalObjectFunction(IntentionalObject, IntentionalFstream);

			CloseFstreamFunction(EmptyElement, IntentionalFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalFstream);

			ReleaseIntentionalObjectFunction(EmptyElement, IntentionalObject);

			return true;
		}

		Map CreaterIntentional_SBCNMI(&NullElementSet, &NullElementSet, CreateIntentional_SBCNMIFunction);
	}
}