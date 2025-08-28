#include"Solution_Manager.h"
#include"Language/h.cpp/Stream_Base.h"
#include"ESM_Manage/h.cpp/SubEES_8Bit.h"

namespace Q_A {
	bool SolutionInformationManagerTest(Element& Ele, Set& S)
	{
		return false;
	}

	Set SolutionInformationManager(EmptyElement, SolutionInformationManagerTest);

	bool NewSolutionInformationManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = SIM_OrderSize;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewSolutionLanguageExplanManagerFunction(EmptyElement, GetEleOrder(Range, SIM_SolutionLanguageManager));

		return true;
	}

	Map NewSolutionInformationManager(&NullElementSet, &NullElementSet, NewSolutionInformationManagerFunction);

	bool SetSolutionInformationManagerSuperIndexFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationManager_Struct;

		if (!NullElementSetTest(GetEleOrder(Range, SIM_SuperIndex), NullElementSet)) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SIM_SuperIndex));
		}

		CopyElementFunction(Domain, GetEleOrder(Range, SIM_SuperIndex));

		return true;
	}

	Map SetSolutionInformationManagerSuperIndex(&SuperIndexSet, &SolutionInformationManager, SetSolutionInformationManagerSuperIndexFunction);

	bool GetSolutionInformationManagerSuperIndexFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationManager_Struct;

		CopyElementFunction(GetEleOrder(Domain, SIM_SuperIndex), Range);

		return true;
	}

	Map GetSolutionInformationManagerSuperIndex(&SolutionInformationManager, &NullElementSet, GetSolutionInformationManagerSuperIndexFunction);

	bool UpdateSolutionInformationManagerLanguageManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 4;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);

		Element SystemSuperIndex;
		GetUIntElement(UIntElement) = 0;
		UIntToSuperIndexFunction(UIntElement, SystemSuperIndex);

		Element CoreKRSSuperIndex;

		GetEleOrder(ParaOrder, 0) |= SystemSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= Domain;
		ReadElementEnvironmentSearcherFunction(ParaOrder, CoreKRSSuperIndex);

		Element ActiveSuperIndex;

		

		ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);

		return true;
	}

	Map UpdateSolutionInformationManagerLanguageManager(&ElementEnvironmentSearcher, &SolutionInformationManager, UpdateSolutionInformationManagerLanguageManagerFunction);

	bool ReleaseSolutionInformationManagerFunction(Element& Domain, Element& Range)
	{
		using namespace SolutionInformationManager_Struct;

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, SIM_SuperIndex));

		ReleaseSolutionLanguageExplanManagerFunction(EmptyElement, GetEleOrder(Range, SIM_SolutionLanguageManager));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseSolutionInformationManager(&NullElement, &SolutionInformationManager, ReleaseSolutionInformationManagerFunction);
}