#include"Solution_CMD.h"

namespace Q_A {

	namespace CMD_Main {

		using namespace Environment;

		bool SolutionManageMainInitializeFunction(Element& Domain, Element& Range)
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

		Map SolutionManageMainInitialize(&NullElementSet, &NullElementSet, SolutionManageMainInitializeFunction);

		bool SolutionManageMainFunction(Element& Domain, Element& Range)
		{
			unsigned int InInt;
			char IntChar;

			unsigned int MenuIndex = 0;

			unsigned int SwitchIndex;

			Element SolutionManage;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			Element ParaOrder;
			GetUIntElement(UIntElement) = 5;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);

			Element ManageEnvironment;
			SolutionManageMainInitializeFunction(EmptyElement, ManageEnvironment);

			while (1) {

				switch (MenuIndex) {
				case 0:

					PrintfSolutionManageMenu_1Function(EmptyElement, EmptyElement);

					scanf_s("%d", &SwitchIndex);

					switch (SwitchIndex) {

					case 1:
						ImportSolutionManageMainFunction(ManageEnvironment, SolutionManage);
						if (!NullElementSetTest(SolutionManage, NullElementSet)) {
							MenuIndex = 1;
						}
						break;
					case 2:
						NewSolutionManageMainFunction(ManageEnvironment, SolutionManage);
						if (!NullElementSetTest(SolutionManage, NullElementSet)) {
							MenuIndex = 1;
						}
						break;
					case 3:
						return true;
					default:
						break;
					}
					break;
				case 1:
					break;

				}

			}

			return true;
		}

		Map SolutionManageMain(&NullElementSet, &NullElementSet, SolutionManageMainFunction);

		bool PrintfSolutionManageMenu_1Function(Element& Domain, Element& Range)
		{
			system("cls");

			printf("You Must Either Import a Solution or Create One\n");

			printf("1. Import\n");

			printf("2. Create\n");

			printf("3. Return\n");

			return true;
		}

		Map PrintSolutionMangeMenu_1(&NullElementSet, &NullElementSet, PrintfSolutionManageMenu_1Function);

		bool ImportSolutionManageMainFunction(Element& Domain, Element& Range)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			Element ManageSuperIndex;

			PrintfImportSolutionManageMainFunction(EmptyElement, EmptyElement);

			scanf_s("%d", &GetUIntElement(UIntElement));

			UIntToSuperIndexFunction(UIntElement, ManageSuperIndex);

			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			GetEleOrder(ParaPair, 0) |= ManageSuperIndex;
			GetEleOrder(ParaPair, 1) |= Domain;

			ImportSolutionManageFunction(ParaPair, Range);

			return true;
		}

		Map ImportSolutionManageMain(&ElementOrderSet, &NullElementSet, ImportSolutionManageMainFunction);

		bool PrintfImportSolutionManageMainFunction(Element& Domain, Element& Range)
		{
			system("cls");

			printf("Type an unsigned integer, convert it to the corresponding hyperindex, and expand the search from the hyperindex according to the format until the load is complete.\n");

			return true;
		}

		Map PrintfImportSolutionManageMain(&NullElementSet, &NullElementSet, PrintfImportSolutionManageMainFunction);

		bool ImportSolutionManageFunction(Element& Domain, Element& Range)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(Domain, 1), Environment::SubEES);
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 0);
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(GetEleOrder(Domain, 1), Environment::EES);

			ImportStructSolutionFunction(ParaOrder, Range);

			return true;
		}

		Map ImportSolutionManage(&OrderedPairSet, &NullElementSet, ImportSolutionManageFunction);

		bool NewSolutionManageMainFunction(Element& Domain, Element& Range)
		{
			return true;
		}

		Map NewSolutionManageMain(&NullElementSet, &NullElementSet, NewSolutionManageMainFunction);
	}
}