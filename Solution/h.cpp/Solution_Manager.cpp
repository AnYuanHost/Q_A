#include"Solution_Manager.h"

namespace Q_A {

	namespace CMD_Main {

		bool SolutionManageMainFunction(Element& Domain, Element& Range)
		{
			unsigned int InInt;
			char IntChar;

			unsigned int MenuIndex = 0;

			unsigned int SwitchIndex;

			Element ManageSolution;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			Element EESElement;
			NewElementEnvironmentSearcherFunction(EmptyElement, EESElement);

			Element SubEESElement;
			NewSuperIndexSubEESFunction(EmptyElement, SubEESElement);

			Element SubEESSuperIndex;
			GetUIntElement(UIntElement) = 1;
			UIntToSuperIndexFunction(UIntElement, SubEESSuperIndex);

			Element ParaOrder;
			GetUIntElement(UIntElement) = 5;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);

			GetEleOrder(ParaOrder, 0) |= SubEESSuperIndex;
			GetEleOrder(ParaOrder, 1) |= SubEESElement;
			LoginSuperIndexSubEESMapSetFunction(EmptyElement, GetEleOrder(ParaOrder, 2));

			LoginSubEESEESFunction(ParaOrder, EESElement);

			Element ManageEnvironment;
			GetUIntElement(UIntElement) = 10;
			UIntNewElementOrderFunction(UIntElement, ManageEnvironment);

			GetEleOrder(ManageEnvironment, 0) |= EESElement;
			GetEleOrder(ManageEnvironment, 1) |= SubEESSuperIndex;
			GetEleOrder(ManageEnvironment, 2) |= SubEESElement;

			while (1) {

				switch (MenuIndex) {
				case 0:

					PrintfSolutionManageMenu_1Function(EmptyElement, EmptyElement);

					scanf_s("%d", &SwitchIndex);

					switch (SwitchIndex) {

					case 1:
						ImportSolutionManageMainFunction(ManageEnvironment, ManageSolution);
						if (!NullElementSetTest(ManageSolution, NullElementSet)) {
							MenuIndex = 1;
						}
						break;
					case 2:
						NewSolutionManageMainFunction(ManageEnvironment, ManageSolution);
						if (!NullElementSetTest(ManageSolution, NullElementSet)) {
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