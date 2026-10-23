#include"Initialize_CMD.h"

#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"Math/h.cpp/All_Math.h"
#include"KRS_Base/h.cpp/All_KRS_Base.h"
#include"KRS_Lib/h.cpp/All_KRS_Lib.h"
#include"Polling_Base/h.cpp/All_Polling_Base.h"
#include"MapSearcher/h.cpp/All_MapSearcher.h"
#include"Solution/h.cpp/All_Solution.h"

namespace Q_A {

	bool InitializeStaticEnvironmentElementFunction(Element& Domain, Element& Range)
	{
		InitializeESMLibOrderFunction(EmptyElement, EmptyElement);
		InitializeESMLibNameOrderFunction(EmptyElement, EmptyElement);
		InitializeRecursionSuperIndexFunction(EmptyElement, EmptyElement);
		InitializeKRSPollingDrivenZero_MapSearcherFunction(EmptyElement, EmptyElement);
		InitializePollingDrivenZeroZeroMapSuperIndexFunction(EmptyElement, EmptyElement);
		NewUniversalMapSearcherOrderFunction(EmptyElement, UniversalMapSearcherElement);
		InitializeEmptyElementNameFunction(EmptyElement, EmptyElement);

		return true;
	}

	Map InitializeStaticEnvironmentElement(&NullElementSet, &NullElementSet, InitializeStaticEnvironmentElementFunction);

	bool MainInitializeFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> QFMLock(QuestionFlowMapMutex);
		using namespace Environment;

		using namespace QuestionFlowMap_Struct;
		using namespace QuestionNode_Struct;
		using namespace KRSPollingDrivenZero_Struct;
		using namespace QuestionNode_StateCode;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element ZeroElement;

		GetUIntElement(UIntElement) = EnvironmentOrderLength;
		UIntNewElementOrderFunction(UIntElement, Range);

		Element KRSPDZElement;
		NewKRSPollingDrivenZeroFunction(EmptyElement, KRSPDZElement);

		ConstructKRSPollingDrivenZeroThreadMapFunction(EmptyElement, ZeroElement);
		SetKRSPollingDrivenZeroThreadMapFunction(ZeroElement, KRSPDZElement);

		Element QuestionMap;
		NewQuestionFlowMapFunction(EmptyElement, QuestionMap);
		SetKRSPollingDrivenZeroQuestionMapFunction(QuestionMap, KRSPDZElement);

		SetKRSPollingDrivenZeroUniversalMapSearcherFunction(UniversalMapSearcherElement, KRSPDZElement);

		Element RecursionMap;
		NewQuestionFlowMapFunction(EmptyElement, RecursionMap);

		Element RecursionNode;

		Element AddressCreater;
		NewAddressCreaterManagerFunction(EmptyElement, AddressCreater);

		ExpandQuestionFlowMapFunction(RecursionMap, UIntElement);
		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= RecursionMap;
		ReadQuestionFlowMapFunction(ParaOrder, RecursionNode);

		GetUIntElement(GetEleOrder(GetEleOrder(RecursionMap, QFM_FEAddress), QFM_PendingE))
			= GetUIntElement(GetEleOrder(GetEleOrder(RecursionMap, QFM_FEAddress), QFM_PendingF))
			= GetUIntElement(UIntElement);

		CopyElementFunction(RecursionMapSuperIndex, GetEleOrder(RecursionNode, MapInformation));
		GetUIntElement(GetEleOrder(RecursionNode, MapActiveState)) = QN_Pending;

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(RecursionNode, AntecedentQuestionOrder));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(RecursionNode, AntecedentQuestionOrder), 0));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(RecursionNode, AntecedentQuestionOrder), 1));

		ZeroElementFunction(EmptyElement, RecursionNode);

		SetKRSPollingDrivenZeroRecursionMapFunction(RecursionMap, KRSPDZElement);

		GetUIntElement(GetEleOrder(GetEleOrder(KRSPDZElement, KRSPDZ_RecursionOrder), KRSPDZ_RecursionState)) = PDZRecursionStateCode::PDZ_AskReplace;

		Element EnvironmentElement;
		NewElementEnvironmentFunction(EmptyElement, EnvironmentElement);

		NewElementEnvironmentSearcherFunction(EmptyElement, GetEleOrder(Range, EES));

		GetEleOrder(ParaOrder, 0) |= EnvironmentElement;
		ElementEnvironmentLoginMapFunction(EmptyElement, GetEleOrder(ParaOrder, 1));

		PutEESEnvironmentFunction(ParaOrder, GetEleOrder(Range, EES));

		Element _8BitSubEES;
		New8BitSearcherFunction(EmptyElement, _8BitSubEES);

		LoginMap8BitSearcherFunction(EmptyElement, GetEleOrder(ParaOrder, 2));

		GetUIntElement(UIntElement) = SubEES_8Bit_Code::System_SuperIndex;
		UIntToSuperIndexFunction(UIntElement, GetEleOrder(ParaOrder, 0));

		GetEleOrder(ParaOrder, 1) |= _8BitSubEES;

		LoginSubEESEESFunction(ParaOrder, GetEleOrder(Range, EES));

		ReleaseElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));

		Element LexSubEES;
		NewLexOrderEESDefaultParameterFunction(EmptyElement, ZeroElement);
		NewLexOrderEESFunction(ZeroElement, LexSubEES);

		Element LexSubEESSuperIndex;
		ApplySubEESSuperIndexFunction(GetEleOrder(Range, EES), LexSubEESSuperIndex);

		GetEleOrder(ParaOrder, 0) |= LexSubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) &= LexSubEES;
		LoginLexOrderEESMapSetFunction(EmptyElement, GetEleOrder(ParaOrder, 2));

		LoginSubEESEESFunction(ParaOrder, GetEleOrder(Range, EES));

		Element _8BitSuperIndex;
		GetUIntElement(UIntElement) = 0;
		UIntToSuperIndexFunction(UIntElement, _8BitSuperIndex);

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_SystemSubEESSuperIndex;
		GetEleOrder(ParaOrder, 0) |= _8BitSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		LoginElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, EES));

		GetEleOrder(ParaOrder, 0) |= _8BitSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= _8BitSuperIndex;
		PutElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, EES));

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

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Range, EES);
		ConstructKRSPollingDrivenZeroEESMapFunction(EmptyElement, GetEleOrder(ParaOrder, 1));
		SetKRSPollingDrivenZeroEESFunction(ParaOrder, KRSPDZElement);

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_PollingDrivenZero;
		GetEleOrder(ParaOrder, 0) |= _8BitSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		LoginElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, EES));

		SetAddressCreaterManagerMapFunction(GetEleOrder(KRSPDZElement, KRSPDZ_QuestionMap), AddressCreater);

		GetEleOrder(ParaOrder, 0) |= _8BitSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) &= KRSPDZElement;
		PutElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, EES));

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_AddressCreaterManager;
		GetEleOrder(ParaOrder, 0) |= _8BitSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		LoginElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, EES));

		GetEleOrder(ParaOrder, 0) |= _8BitSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) &= AddressCreater;
		PutElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, EES));

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_FirstContextSuperIndex;
		GetEleOrder(ParaOrder, 0) |= _8BitSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		LoginElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, EES));

		GetEleOrder(ParaOrder, 0) |= _8BitSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) &= LexSubEESSuperIndex;
		PutElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, EES));

		ZeroElementFunction(EmptyElement, _8BitSuperIndex);
		ZeroElementFunction(EmptyElement, _8BitSubEES);
		ZeroElementFunction(EmptyElement, EnvironmentElement);

		return true;
	}

	Map MainInitialize(&NullElementSet, &NullElementSet, MainInitializeFunction);

	bool MainRecycleFunction(Element& Domain, Element& Range)
	{
		using namespace Environment;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);

		Element KRSPDZElement;

		Element _8BitSearcher;
		Element SuperIndexSearcher;
		Element EESElement;
		Element Environment;

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_PollingDrivenZero;

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Range, SystemSuperIndex);
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, EES);
		GetElementEnvironmentSearcherFunction(ParaOrder, KRSPDZElement);

		ReleaseKRSPollingDrivenZeroFunction(EmptyElement, KRSPDZElement);

		// 内核知识库管理释放：字典/管理元素本体在系统语境
		// （Initiator 阶段注册到 Quote_CoreKRSDictionaries/Quote_CoreKRSManager），
		// 环境槽仅固化视图——经系统语境 Get 取回本体后释放并 Logout 摘键。
		Element ZeroSI;
		GetUIntElement(UIntElement) = SubEES_8Bit_Code::System_SuperIndex;
		UIntToSuperIndexFunction(UIntElement, ZeroSI);

		Element CoreKRSManagerElement;
		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRSManager;
		GetEleOrder(ParaOrder, 0) |= ZeroSI;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, EES);
		GetElementEnvironmentSearcherFunction(ParaOrder, CoreKRSManagerElement);
		GetEleOrder(ParaOrder, 0) |= ZeroSI;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		LogoutElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, EES));
		ReleaseCoreKRSManagerFunction(EmptyElement, CoreKRSManagerElement);

		Element CoreKRSDictionariesElement;
		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRSDictionaries;
		GetEleOrder(ParaOrder, 0) |= ZeroSI;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, EES);
		GetElementEnvironmentSearcherFunction(ParaOrder, CoreKRSDictionariesElement);
		GetEleOrder(ParaOrder, 0) |= ZeroSI;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		LogoutElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Range, EES));
		ReleaseCoreKRSDictionariesFunction(EmptyElement, CoreKRSDictionariesElement);

		ReleaseElementFunction(EmptyElement, ZeroSI);

		return true;
	}

	Map MainRecycle(&NullElementSet, &ElementOrderSet, MainRecycleFunction);

	bool RecycleStaticEnvironmentElementFunction(Element& Domain, Element& Range)
	{
		ReleaseUniversalMapSearcherOrderFunction(EmptyElement, UniversalMapSearcherElement);
		ReleaseRecursionSuperIndexFunction(EmptyElement, EmptyElement);
		ReleaseKRSPollingDrivenZero_MapSearcherFunction(EmptyElement, EmptyElement);
		ReleasePollingDrivenZeroZeroMapSuperIndexFunction(EmptyElement, EmptyElement);
		ReleaseESMLibOrderFunction(EmptyElement, EmptyElement);
		ReleaseESMLibNameOrderFunction(EmptyElement, EmptyElement);

		return true;
	}

	Map RecycleStaticEnvironmentElement(&NullElementSet, &NullElementSet, RecycleStaticEnvironmentElementFunction);
}