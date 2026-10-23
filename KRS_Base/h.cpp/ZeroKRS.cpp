#include"ZeroKRS.h"

#include"KRS_PollingDrivenZero.h"
#include"Solution/h.cpp/All_Solution.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"Polling_Base/h.cpp/All_Polling_Base.h"
#include"Language/h.cpp/All_Language.h"
#include"MapSearcher/h.cpp/All_MapSearcher.h"
#include"Math/h.cpp/All_Math.h"

namespace Q_A{
	namespace Code_Test {
		bool KRSPollingDrivenZeroTotalTestFunction(Element& Domain, Element& Range)
		{
			using namespace QuestionFlowMap_Struct;
			using namespace QuestionNode_Struct;
			using namespace KRSPollingDrivenZero_Struct;
			using namespace QuestionNode_StateCode;

			InitializeESMLibOrderFunction(EmptyElement, EmptyElement);
			InitializeESMLibNameOrderFunction(EmptyElement, EmptyElement);
			InitializeRecursionSuperIndexFunction(EmptyElement, EmptyElement);
			InitializeKRSPollingDrivenZero_MapSearcherFunction(EmptyElement, EmptyElement);
			InitializePollingDrivenZeroZeroMapSuperIndexFunction(EmptyElement, EmptyElement);
			NewUniversalMapSearcherOrderFunction(EmptyElement, UniversalMapSearcherElement);

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);

			Element KRSPDZ;
			NewKRSPollingDrivenZeroFunction(EmptyElement, KRSPDZ);

			Element QuestionFlowMap;
			NewQuestionFlowMapFunction(EmptyElement, QuestionFlowMap);
			SetKRSPollingDrivenZeroQuestionMapFunction(QuestionFlowMap, KRSPDZ);

			SetKRSPollingDrivenZeroUniversalMapSearcherFunction(UniversalMapSearcherElement, KRSPDZ);

			Element RecursionMap;
			NewQuestionFlowMapFunction(EmptyElement, RecursionMap);

			Element RecursionNode;
			NewQuestionNodeFunction(EmptyElement, RecursionNode);

			CopyElementFunction(RecursionMapSuperIndex, GetEleOrder(RecursionNode, MapInformation));
			GetUIntElement(GetEleOrder(RecursionNode, MapActiveState)) = QN_Pending;

			ExpandQuestionFlowMapFunction(RecursionMap, UIntElement);

			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) &= RecursionNode;
			PutQuestionFlowMapFunction(ParaOrder, RecursionMap);

			GetUIntElement(GetEleOrder(GetEleOrder(RecursionMap, QFM_FEAddress), QFM_PendingE))
				= GetUIntElement(GetEleOrder(GetEleOrder(RecursionMap, QFM_FEAddress), QFM_PendingF))
				= GetUIntElement(UIntElement);

			SetKRSPollingDrivenZeroRecursionMapFunction(RecursionMap, KRSPDZ);

			GetUIntElement(GetEleOrder(GetEleOrder(KRSPDZ, KRSPDZ_RecursionOrder), KRSPDZ_RecursionState)) = PDZRecursionStateCode::PDZ_AskReplace;

			Element EES;
			NewElementEnvironmentSearcherFunction(EmptyElement, EES);

			Element _8BitSubEES;
			New8BitSearcherFunction(EmptyElement, _8BitSubEES);

			Element _8BitSubEESSuperIndex;
			GetUIntElement(UIntElement) = 0;
			UIntToSuperIndexFunction(UIntElement, _8BitSubEESSuperIndex);

			Element LexOrderSubEES;
			NewLexOrderEESFunction(EmptyElement, LexOrderSubEES);

			Element LexOrderSubEESSuperIndex;
			GetUIntElement(UIntElement) = 1;
			UIntToSuperIndexFunction(UIntElement, LexOrderSubEES);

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
			
			try {
				KRSPollingDrivenZeroRecursionMainFunction(EmptyElement, KRSPDZ);
			}
			catch (...) {
				fprintf(stderr, "[ZK] outer RecursionMain threw | "); fflush(stderr);
				throw;
			}
			fprintf(stderr, "[ZK] outer RecursionMain returned | "); fflush(stderr);

			ReleaseUniversalMapSearcherOrderFunction(EmptyElement, UniversalMapSearcherElement);
			ReleaseRecursionSuperIndexFunction(EmptyElement, EmptyElement);
			ReleaseKRSPollingDrivenZero_MapSearcherFunction(EmptyElement, EmptyElement);
			ReleasePollingDrivenZeroZeroMapSuperIndexFunction(EmptyElement, EmptyElement);
			ReleaseESMLibOrderFunction(EmptyElement, EmptyElement);
			ReleaseESMLibNameOrderFunction(EmptyElement, EmptyElement);

			return true;
		}

		Map KRSPollingDrivenZeroTotalTest(&NullElementSet, &NullElementSet, KRSPollingDrivenZeroTotalTestFunction);
	}
}