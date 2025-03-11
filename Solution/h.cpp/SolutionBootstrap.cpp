#include"SolutionBootstrap.h"

namespace Q_A {
	namespace IntentionalityCreater {
		bool CreateIntentionality_SBIIAOIFunction(Element& Domain, Element& Range)
		{
			using namespace Intentionality_SuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBIIAOI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;

			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + EmptyIntentionality;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + SBIIAOI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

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

				IntentionalityAscenderOrderToStreamFunction(InformationOrder, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));

				ReleaseIntentionalityAscenderOrderFunction(EmptyElement, InformationOrder);
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBIIAOI(&NullElementSet, &NullElementSet, CreateIntentionality_SBIIAOIFunction);

		bool CreateIntentionality_SBCNMIFunction(Element& Domain, Element& Range)
		{
			using namespace Intentionality_SuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBCNMI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + EmptyIntentionality;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{
				unsigned int AimSize = sizeof(unsigned int);

				unsigned int OrderSize, Offset = 0;

				Element MapName;

				Element MapSuperIndexOrder;
				
				Element MapNameAddress;
				GetUIntElement(UIntElement) = 49;
				ResizeElementFunction(UIntElement, MapNameAddress);
				memcpy_s(MapNameAddress.KeySpace, 49,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapMapName.txt", 49);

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
					const char* CharTest = GetStringElement(midString).c_str();
					StringToStreamFunction(midString, MapName);

					ElementNameToSuperIndexRQFunction(EmptyElement, GetEleOrder(MapSuperIndexOrder, midI));
					AimSize += GetEleOrder(MapSuperIndexOrder, midI).Size + sizeof(unsigned int);

					ReleaseElementFunction(EmptyElement, MapName);
					ReleaseStringFunction(EmptyElement, midString);
				}

				CloseFstreamFunction(EmptyElement, MapNameFstream);
				ReleaseFstreamFunction(EmptyElement, MapNameFstream);

				GetUIntElement(UIntElement) = AimSize;
				ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));

				*((unsigned int*)(GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1).KeySpace + Offset)) = OrderSize;
				Offset = sizeof(unsigned int);

				for (midI = 0; midI < OrderSize; midI++) {
					GetUIntElement(UIntElement) = Offset;
					GetEleOrder(ParaPair, 0) = GetEleOrder(MapSuperIndexOrder, midI);
					GetEleOrder(ParaPair, 1) = UIntElement;
					StreamPutElementFunction(ParaPair, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));
					Offset += sizeof(unsigned int) + GetEleOrder(MapSuperIndexOrder, midI).Size;

					ReleaseElementFunction(EmptyElement, GetEleOrder(MapSuperIndexOrder, midI));
				}
				ReleaseElementFunction(EmptyElement, MapSuperIndexOrder);
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetEleOrder(ParaPair, 0) |= Address;
			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreaterIntentionality_SBCNMI(&NullElementSet, &NullElementSet, CreateIntentionality_SBCNMIFunction);

		bool CreateIntentionality_SBCNSIFunction(Element& Domain, Element& Range)
		{
			using namespace Intentionality_SuperIndex;
			using namespace QuestionNode_StateCode;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBCNSI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + EmptyIntentionality;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{
				GetUIntElement(UIntElement) = sizeof(unsigned int) * 12;
				ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));

				unsigned int Offset;
				unsigned int* UIntOrder = (unsigned int*)GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1).KeySpace;

				Offset = 0;
				UIntOrder[Offset] = QN_Tractable;
				for (Offset = 1; Offset < 12; Offset++) {
					UIntOrder[Offset] = QN_TraUntractable;
				}
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetEleOrder(ParaPair, 0) |= Address;
			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBCNSI(&NullElementSet, &NullElementSet, CreateIntentionality_SBCNSIFunction);

		bool CreateIntentionality_SBCNIIFunction(Element& Domain, Element& Range)
		{
			using namespace Intentionality_SuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBCNII;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + EmptyIntentionality;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{

			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetEleOrder(ParaPair, 0) |= Address;
			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBCNII(&NullElementSet, &NullElementSet, CreateIntentionality_SBCNIIFunction);

		bool CreateIntentionality_SBCNILIFunction(Element& Domain, Element& Range)
		{
			using namespace Intentionality_SuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBCNILI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + EmptyIntentionality;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{
				Element NameAddress;
				GetUIntElement(UIntElement) = 52;
				ResizeElementFunction(UIntElement, NameAddress);
				memcpy_s(NameAddress.KeySpace, 52,
					(char*)"..\\Txt\\SolutionBootstrap\\BootstrapNodeInLink.txt", 52);

				Element UIntFstream;
				NewFstreamFunction(EmptyElement, UIntFstream);

				OpenFstreamFunction(NameAddress, UIntFstream);

				WinFileGetUIntFunction(UIntFstream, UIntElement);
				unsigned int OrderSize = GetUIntElement(UIntElement) << 1;
				GetUIntElement(UIntElement) = OrderSize;
				unsigned int UIntNumber = 1;

				unsigned int UIntLength;

				Element UIntOrder;
				UIntNewElementOrderFunction(UIntElement, UIntOrder);

				unsigned int midI, midJ;
				for (midI = 0; midI < OrderSize; midI++) {
					WinFileGetUIntFunction(UIntFstream, UIntElement);
					UIntNumber++;
					
					GetUIntElement(UIntElement) = GetUIntElement(UIntElement) << 1;
					UIntLength = GetUIntElement(UIntElement);
					UIntNewElementOrderFunction(UIntElement, GetEleOrder(UIntOrder, midI));

					for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(UIntOrder, midI)); midJ++) {
						NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(UIntOrder, midI), midJ));
						WinFileGetUIntFunction(UIntFstream, GetEleOrder(GetEleOrder(UIntOrder, midI), midJ));
						UIntNumber++;
					}
				}

				GetUIntElement(UIntElement) = UIntNumber * sizeof(unsigned int);

				ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1));

				UIntNumber = 0;
				*((unsigned int*)GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1).KeySpace + UIntNumber) = OrderSize >> 1;
				UIntNumber++;

				for (midI = 0; midI < OrderSize; midI++) {
					*((unsigned int*)GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1).KeySpace + UIntNumber)
						= GetEleOrderSize(GetEleOrder(UIntOrder, midI)) >> 1;
					UIntNumber++;

					for (midJ = 0; midJ < GetEleOrderSize(GetEleOrder(UIntOrder, midI)); midJ++) {
						*((unsigned int*)GetEleOrder(GetEleOrder(IntentionalityObject, 1), 1).KeySpace + UIntNumber)
							= GetUIntElement(GetEleOrder(GetEleOrder(UIntOrder, midI), midJ));
						UIntNumber++;

						ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(UIntOrder, midI), midJ));
					}
					ReleaseElementFunction(EmptyElement, GetEleOrder(UIntOrder, midI));
				}
				ReleaseElementFunction(EmptyElement, UIntOrder);

				CloseFstreamFunction(EmptyElement, UIntFstream);
				ReleaseFstreamFunction(EmptyElement, UIntFstream);
			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetEleOrder(ParaPair, 0) |= Address;
			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBCNILI(&NullElementSet, &NullElementSet, CreateIntentionality_SBCNILIFunction);

		bool CreateIntentionality_SBILIFunction(Element& Domain, Element& Range)
		{
			using namespace Intentionality_SuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBILI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + EmptyIntentionality;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{

			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetEleOrder(ParaPair, 0) |= Address;
			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBILI(&NullElementSet, &NullElementSet, CreateIntentionality_SBILIFunction);

		bool CreateIntentionality_SBIAOIFunction(Element& Domain, Element& Range)
		{
			using namespace Intentionality_SuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBIAOI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + EmptyIntentionality;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetEleOrder(ParaPair, 0) |= Address;
			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBIAOI(&NullElementSet, &NullElementSet, CreateIntentionality_SBIAOIFunction);

		bool CreateIntentionality_SBCNISIFunction(Element& Domain, Element& Range)
		{
			using namespace Intentionality_SuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBCNISI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + EmptyIntentionality;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			{

			}

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetEleOrder(ParaPair, 0) |= Address;
			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBCNISI(&NullElementSet, &NullElementSet, CreateIntentionality_SBCNISIFunction);

		bool CreateIntentionality_SBCNISEESIFunction(Element& Domain, Element& Range)
		{
			using namespace Intentionality_SuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBCNISEESI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + EmptyIntentionality;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetEleOrder(ParaPair, 0) |= Address;
			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBCNISEESI(&NullElementSet, &NullElementSet, CreateIntentionality_SBCNISEESIFunction);

		bool CreateIntentionality_SBCNIIIFunction(Element& Doamin, Element& Range)
		{
			using namespace Intentionality_SuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBCNIII;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + EmptyIntentionality;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetEleOrder(ParaPair, 0) |= Address;
			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBCNIII(&NullElementSet, &NullElementSet, CreateIntentionality_SBCNIIIFunction);

		bool CreateIntentionality_SBILSIFunction(Element& Domain, Element& Range)
		{
			using namespace Intentionality_SuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBILSI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + EmptyIntentionality;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetEleOrder(ParaPair, 0) |= Address;
			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBILSI(&NullElementSet, &NullElementSet, CreateIntentionality_SBILSIFunction);

		bool CreateIntentionality_SBILSEESIFunction(Element& Domain, Element& Range)
		{
			using namespace Intentionality_SuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBILSEESI;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + EmptyIntentionality;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetEleOrder(ParaPair, 0) |= Address;
			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBILSEESI(&NullElementSet, &NullElementSet, CreateIntentionality_SBILSEESIFunction);

		bool CreateIntentionality_SBILIIFunction(Element& Domain, Element& Range)
		{
			using namespace Intentionality_SuperIndex;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalitySuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + SBILII;
			UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(IntentionalitySuperIndex, Address);

			Element IntentionalityObject;
			GetUIntElement(UIntElement) = 2;
			UIntNewElementOrderFunction(UIntElement, IntentionalityObject);

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 0));
			GetUIntElement(UIntElement) = ISIOffset + EmptyIntentionality;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(GetEleOrder(IntentionalityObject, 0), 1));

			NewOrderedPairFunction(EmptyElement, GetEleOrder(IntentionalityObject, 1));
			GetUIntElement(UIntElement) = ISIOffset + CannedData;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(IntentionalityObject, 1), 0));

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetEleOrder(ParaPair, 0) |= Address;
			GetUIntElement(UIntElement) = std::ios::trunc | std::ios::out;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateIntentionality_SBILII(&NullElementSet, &NullElementSet, CreateIntentionality_SBILIIFunction);
	}

	namespace Code_Test {
		bool CreateSolutionBootstrapKnowledgeFunction(Element& Domain, Element& Range)
		{
			using namespace IntentionalityCreater;

			CreateIntentionality_SBIIAOIFunction(EmptyElement, EmptyElement);
			//CreateIntentionality_SBCNMIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBCNSIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBCNIIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBCNILIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBILIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBIAOIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBCNISIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBCNISEESIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBCNIIIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBILSIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBILSEESIFunction(EmptyElement, EmptyElement);
			CreateIntentionality_SBILIIFunction(EmptyElement, EmptyElement);

			return true;
		}

		Map CtreatSolutionBootstrapKnowledge(&NullElementSet, &NullElementSet, CreateSolutionBootstrapKnowledgeFunction);
	}
}
