#include"SolutionMatchTest.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"Polling_Base/h.cpp/All_Polling_Base.h"
#include"Solution/h.cpp/All_Solution.h"
#include"Language/h.cpp/All_Language.h"
#include"Bootstrap_Base/h.cpp/SolutionMatch.h"
#include"Language/h.cpp/All_Language.h"

#include"SolutionMatch.h"

#include<iostream>

namespace Q_A {
	namespace Code_Test {

		bool TestResultCode = true;

		void Test_Assert(const char* TestName, bool Condition)
		{
			if (Condition) {
				std::cout << "  [PASS] " << TestName << "\n";
			}
			else {
				std::cout << "  [FAIL] " << TestName << "\n";
				TestResultCode = false;
			}
		}

		bool SolutionMatchSMIOGroupTestFunction(Element& Domain, Element& Range)
		{
			using namespace SolutionMatchInformationOrder_Struct;
			using namespace SolutionLanguageNodeOrder_Struct;
			using namespace QuestionNode_Struct;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			Element BoolElement;
			NewBoolElementFunction(EmptyElement, BoolElement);

			// 构造 5 节点 SLNO：0,1=入口 MapInfoA；2=入口 MapInfoB；3,4=非入口
			Element SLNO;
			NewSolutionLanguageNodeOrderFunction(EmptyElement, SLNO);

			Element MapInfoA;
			NewStringFunction(EmptyElement, MapInfoA);
			GetStringElement(MapInfoA) = "MapInfoA";

			Element MapInfoB;
			NewStringFunction(EmptyElement, MapInfoB);
			GetStringElement(MapInfoB) = "MapInfoB";

			unsigned int NodePageSize = GetUIntElement(GetEleOrder(GetEleOrder(SLNO, SLNO_Parameter), SLNO_PageSize));

			for (unsigned int midI = 0; midI < 5; midI++) {
				Element Addr;
				NewUIntElementFunction(EmptyElement, Addr);
				LoginSolutionLanguageNodeOrderFunction(SLNO, Addr);
				unsigned int NodeIndex = GetUIntElement(Addr);

				Element& Node = GetEleOrder(GetEleOrder(GetEleOrder(SLNO, SLNO_Order), NodeIndex / NodePageSize), NodeIndex % NodePageSize);

				if (midI < 3) {
					CopyElementFunction((midI < 2) ? MapInfoA : MapInfoB,
						GetEleOrder(Node, MapInformation));
				}
				else {
					CopyElementFunction(MapInfoA, GetEleOrder(Node, MapInformation));
					GetUIntElement(UIntElement) = 1;
					UIntNewElementOrderFunction(UIntElement, GetEleOrder(Node, AntecedentQuestionOrder));
					NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Node, AntecedentQuestionOrder), 0));
				}
			}

			Element SMIO;
			NewSolutionMatchInformationOrderFunction(EmptyElement, SMIO);
			SolutionNodeOrderCalculateMatchInformationOrderFunction(SLNO, SMIO);

			unsigned int GroupEnd = GetUIntElement(GetEleOrder(SMIO, SMIO_End));
			Test_Assert("SMIO GroupEnd == 2", GroupEnd == 2);

			// 组A 应含 2 节点 {0,1}；组B 应含 1 节点 {2}
			unsigned int GroupA = UINT_MAX, GroupB = UINT_MAX;
			for (unsigned int midI = 0; midI < GroupEnd; midI++) {
				GetEleOrder(ParaPair, 0) |= MapInfoA;
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(SMIO, SMIO_Order), midI * SMIO_OrderSize + SMIO_MapInformation);
				ElementEqualFunction(ParaPair, BoolElement);
				if (GetBoolElement(BoolElement)) GroupA = midI;
				else GroupB = midI;
			}

			Test_Assert("SMIO GroupA Number == 2",
				GroupA != UINT_MAX &&
				GetUIntElement(GetEleOrder(GetEleOrder(SMIO, SMIO_Order), GroupA * SMIO_OrderSize + SMIO_Number)) == 2);
			Test_Assert("SMIO GroupB Number == 1",
				GroupB != UINT_MAX &&
				GetUIntElement(GetEleOrder(GetEleOrder(SMIO, SMIO_Order), GroupB * SMIO_OrderSize + SMIO_Number)) == 1);

			Test_Assert("SMIO GroupA AddressOrder[0] == 0",
				GroupA != UINT_MAX &&
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(SMIO, SMIO_Order), GroupA * SMIO_OrderSize + SMIO_AddressOrder), 0)) == 0);
			Test_Assert("SMIO GroupA AddressOrder[1] == 1",
				GroupA != UINT_MAX &&
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(SMIO, SMIO_Order), GroupA * SMIO_OrderSize + SMIO_AddressOrder), 1)) == 1);
			Test_Assert("SMIO GroupB AddressOrder[0] == 2",
				GroupB != UINT_MAX &&
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(SMIO, SMIO_Order), GroupB * SMIO_OrderSize + SMIO_AddressOrder), 0)) == 2);

			ReleaseSolutionMatchInformationOrderFunction(EmptyElement, SMIO);
			ReleaseElementFunction(EmptyElement, SLNO);
			ReleaseElementFunction(EmptyElement, MapInfoA);
			ReleaseElementFunction(EmptyElement, MapInfoB);

			return true;
		}

		Map SolutionMatchSMIOGroupTest(&NullElementSet, &NullElementSet, SolutionMatchSMIOGroupTestFunction);

		bool SolutionMatchSMMAOConstructTestFunction(Element& Domain, Element& Range)
		{
			using namespace SolutionMatchInformationOrder_Struct;
			using namespace SolutionMapMatchAddressOrder_Struct;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			// 构造 2 组 SMIO：组0 Number=2, 组1 Number=3
			Element SMIO;
			NewSolutionMatchInformationOrderFunction(EmptyElement, SMIO);
			GetUIntElement(GetEleOrder(SMIO, SMIO_End)) = 2;
			GetUIntElement(UIntElement) = 2 * SMIO_OrderSize;
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(SMIO, SMIO_Order));

			const unsigned int GroupNumbers[2] = { 2, 3 };
			for (unsigned int midI = 0; midI < 2; midI++) {
				Element Key;
				NewStringFunction(EmptyElement, Key);
				GetStringElement(Key) = (midI == 0) ? "GA" : "GB";
				GetEleOrder(GetEleOrder(SMIO, SMIO_Order), midI * SMIO_OrderSize + SMIO_MapInformation) &= Key;

				NewUIntElementFunction(EmptyElement,
					GetEleOrder(GetEleOrder(SMIO, SMIO_Order), midI * SMIO_OrderSize + SMIO_Number));
				GetUIntElement(GetEleOrder(GetEleOrder(SMIO, SMIO_Order), midI * SMIO_OrderSize + SMIO_Number)) = GroupNumbers[midI];

				GetUIntElement(UIntElement) = GroupNumbers[midI];
				UIntNewElementOrderFunction(UIntElement,
					GetEleOrder(GetEleOrder(SMIO, SMIO_Order), midI * SMIO_OrderSize + SMIO_AddressOrder));
				for (unsigned int midJ = 0; midJ < GroupNumbers[midI]; midJ++) {
					NewUIntElementFunction(EmptyElement,
						GetEleOrder(GetEleOrder(GetEleOrder(SMIO, SMIO_Order), midI * SMIO_OrderSize + SMIO_AddressOrder), midJ));
				}
			}

			Element SMMAO;
			NewSolutionMapMatchAddressOrderFunction(EmptyElement, SMMAO);
			ConstructSolutionMapMatchAddressOrderFunction(SMIO, SMMAO);

			Test_Assert("SMMAO End == 2",
				GetUIntElement(GetEleOrder(SMMAO, SMMAO_End)) == 2);
			Test_Assert("SMMAO Group0 Number == 2",
				GetUIntElement(GetEleOrder(GetEleOrder(SMMAO, SMMAO_Order), 0 * SMMAO_OrderSize + SMMAO_Number)) == 2);
			Test_Assert("SMMAO Group1 Number == 3",
				GetUIntElement(GetEleOrder(GetEleOrder(SMMAO, SMMAO_Order), 1 * SMMAO_OrderSize + SMMAO_Number)) == 3);
			Test_Assert("SMMAO Group0 AddressOrder size == 2*3",
				GetEleOrderSize(GetEleOrder(GetEleOrder(SMMAO, SMMAO_Order), 0 * SMMAO_OrderSize + SMMAO_AddressOrder)) == 6);
			Test_Assert("SMMAO Group1 AddressOrder size == 3*3",
				GetEleOrderSize(GetEleOrder(GetEleOrder(SMMAO, SMMAO_Order), 1 * SMMAO_OrderSize + SMMAO_AddressOrder)) == 9);

			Element StartBool;
			NewBoolElementFunction(EmptyElement, StartBool);
			ConstructFirstSolutionMapMatchAddressOrderFunction(EmptyElement, SMMAO);
			SolutionMapMatchAddressOrderStartTestFunction(SMMAO, StartBool);
			Test_Assert("SMMAO StartTest == true", GetBoolElement(StartBool));

			ReleaseSolutionMapMatchAddressOrderFunction(EmptyElement, SMMAO);
			ReleaseSolutionMatchInformationOrderFunction(EmptyElement, SMIO);

			return true;
		}

		Map SolutionMatchSMMAOConstructTest(&NullElementSet, &NullElementSet, SolutionMatchSMMAOConstructTestFunction);

		bool SolutionMatchSMMAONextEnumTestFunction(Element& Domain, Element& Range)
		{
			using namespace SolutionMatchInformationOrder_Struct;
			using namespace SolutionMapMatchAddressOrder_Struct;
			using namespace SolutionMapMatchOrder_Struct;

			// 构造 1 组 SMIO（Number=3）+ 小 SMMO（PageSize=16, PageNumber=4，组里 4 候选）
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			Element BoolElement;
			NewBoolElementFunction(EmptyElement, BoolElement);

			Element SMIO;
			NewSolutionMatchInformationOrderFunction(EmptyElement, SMIO);
			GetUIntElement(GetEleOrder(SMIO, SMIO_End)) = 1;
			GetUIntElement(UIntElement) = SMIO_OrderSize;
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(SMIO, SMIO_Order));

			Element Key;
			NewStringFunction(EmptyElement, Key);
			GetStringElement(Key) = "K0";
			GetEleOrder(GetEleOrder(SMIO, SMIO_Order), SMIO_MapInformation) &= Key;
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(SMIO, SMIO_Order), SMIO_Number));
			GetUIntElement(GetEleOrder(GetEleOrder(SMIO, SMIO_Order), SMIO_Number)) = 3;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(SMIO, SMIO_Order), SMIO_AddressOrder));
			for (unsigned int midJ = 0; midJ < 3; midJ++)
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(SMIO, SMIO_Order), SMIO_AddressOrder), midJ));

			Element SMMO;
			NewSolutionMapMatchOrderFunction(EmptyElement, SMMO);
			GetUIntElement(GetEleOrder(GetEleOrder(SMMO, SMMO_Parameter), SMMO_PageSize)) = 16;
			GetUIntElement(GetEleOrder(GetEleOrder(SMMO, SMMO_Parameter), SMMO_HashOffset)) = 5;
			GetUIntElement(GetEleOrder(GetEleOrder(SMMO, SMMO_Parameter), SMMO_HashTestNumber)) = 4;
			GetUIntElement(GetEleOrder(GetEleOrder(SMMO, SMMO_Parameter), SMMO_PageNumber)) = 4;
			GetUIntElement(UIntElement) = 4;
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(SMMO, SMMO_Order));
			for (unsigned int midI = 0; midI < 4; midI++) {
				GetUIntElement(UIntElement) = 16 * 3;
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(SMMO, SMMO_Order), midI));
			}
			GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(SMMO, SMMO_Order), 0), 0 * 3 + SMMO_MapInformation)) |= Key;
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(SMMO, SMMO_Order), 0), 0 * 3 + SMMO_Number));
			GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(SMMO, SMMO_Order), 0), 0 * 3 + SMMO_Number)) = 4;
			GetUIntElement(UIntElement) = 4;
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(GetEleOrder(SMMO, SMMO_Order), 0), 0 * 3 + SMMO_AddressOrder));
			for (unsigned int midJ = 0; midJ < 4; midJ++) {
				NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					SMMO, SMMO_Order), 0), 0 * 3 + SMMO_AddressOrder), midJ));
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					SMMO, SMMO_Order), 0), 0 * 3 + SMMO_AddressOrder), midJ)) = midJ + 10;
			}

			Element SMMAO;
			NewSolutionMapMatchAddressOrderFunction(EmptyElement, SMMAO);
			ConstructSolutionMapMatchAddressOrderFunction(SMIO, SMMAO);
			ConstructFirstSolutionMapMatchAddressOrderFunction(EmptyElement, SMMAO);

			GetEleOrder(ParaPair, 0) |= SMIO;
			GetEleOrder(ParaPair, 1) |= SMMO;

			unsigned int Count = 0;
			unsigned int MaxIter = 100;
			while (Count < MaxIter) {
				NextSolutionMapMatchAddressOrderFunction(ParaPair, SMMAO);
				SolutionMapMatchAddressOrderStartTestFunction(SMMAO, BoolElement);
				if (GetBoolElement(BoolElement)) break;
				Count++;
			}
			// 1 组 3 槽 × 4 候选：组合 C(4,3)=4 × 排列 P(3)=6 = 24 种非初始排列
			Test_Assert("SMMAO enum count == 23 (next until wrap)", Count == 23);

			ReleaseSolutionMapMatchAddressOrderFunction(EmptyElement, SMMAO);
			ReleaseSolutionMapMatchOrderFunction(EmptyElement, SMMO);
			ReleaseSolutionMatchInformationOrderFunction(EmptyElement, SMIO);
			ReleaseElementFunction(EmptyElement, Key);

			return true;
		}

		Map SolutionMatchSMMAONextEnumTest(&NullElementSet, &NullElementSet, SolutionMatchSMMAONextEnumTestFunction);

		bool SolutionMatchRPTFLeafBindTestFunction(Element& Domain, Element& Range)
		{
			using namespace SolutionLanguageParameterDictionaries_Struct;
			using namespace SolutionMatchParameterPackage_Struct;
			using namespace SMFRMF_RPTF_Domain;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			// 构造 SLPD：1 页 4 槽，槽0=参数名 "Param"
			Element SLPD;
			NewSolutionLanguageParameterDictionariesFunction(EmptyElement, SLPD);
			GetUIntElement(GetEleOrder(GetEleOrder(SLPD, SLPD_Parameter), SLPD_PageSize)) = 4;
			GetUIntElement(GetEleOrder(GetEleOrder(SLPD, SLPD_Parameter), SLPD_End)) = 1;
			GetUIntElement(UIntElement) = 1;
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(SLPD, SLPD_Order));
			GetUIntElement(UIntElement) = 4 * SLPD_OrderSize;
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(SLPD, SLPD_Order), 0));

			Element ParamName;
			NewStringFunction(EmptyElement, ParamName);
			GetStringElement(ParamName) = "Param";
			GetEleOrder(GetEleOrder(GetEleOrder(SLPD, SLPD_Order), 0), 0 * SLPD_OrderSize + SLPD_Parameter) |= ParamName;

			// 构造 SMPP（Dictionaries 拷 SLPD 结构、Context 空、ParameterNumber 清零）
			Element SMPP;
			NewSolutionMatchParameterPackageFunction(EmptyElement, SMPP);
			ConstructSolutionMatchParameterPackageDictionariesFunction(SLPD, SMPP);

			// 构造参数树：假叶子 <ParamValue, "Param">
			Element TestTree;
			NewOrderedPairFunction(EmptyElement, TestTree);
			TestTree.Size = 0;
			NewUIntElementFunction(EmptyElement, GetEleOrder(TestTree, 0));
			GetUIntElement(GetEleOrder(TestTree, 0)) = 42;
			GetEleOrder(TestTree, 1) |= ParamName;

			Element AimTree;
			NewOrderedPairFunction(EmptyElement, AimTree);
			AimTree.Size = 0;
			NewUIntElementFunction(EmptyElement, GetEleOrder(AimTree, 0));
			GetEleOrder(AimTree, 1) |= ParamName;

			Element TestDomain;
			GetUIntElement(UIntElement) = RPTF_OrderSize;
			UIntNewElementOrderFunction(UIntElement, TestDomain);
			GetEleOrder(TestDomain, RPTF_TestOrder) |= TestTree;
			GetEleOrder(TestDomain, RPTF_AimOrder) |= AimTree;
			GetEleOrder(TestDomain, RPTF_ParameterPackage) |= SMPP;
			GetEleOrder(TestDomain, RPTF_AimParameter) |= SLPD;
			Element TestNumber;
			NewUIntElementFunction(EmptyElement, TestNumber);
			GetUIntElement(TestNumber) = 0;
			GetEleOrder(TestDomain, RPTF_TestNumber) |= TestNumber;

			Element Result;
			NewBoolElementFunction(EmptyElement, Result);
			SMFRMFRecursionParameterTestFunction(TestDomain, Result);

			Test_Assert("RPTF leaf bind Range == true", GetBoolElement(Result));
			Test_Assert("RPTF leaf bound info == 42",
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					SMPP, SMPP_Dictionaries), SLPD_Order), 0), 0 * SLPD_OrderSize + SLPD_Information)) == 42);
			Test_Assert("RPTF leaf count == 1",
				GetUIntElement(GetEleOrder(GetEleOrder(SMPP, SMPP_ParameterNumber), 0)) == 1);

			// 二次调用换值 → 应失败
			GetUIntElement(GetEleOrder(TestTree, 0)) = 99;
			GetUIntElement(TestNumber) = 0;
			SMFRMFRecursionParameterTestFunction(TestDomain, Result);
			Test_Assert("RPTF leaf rebind different value Range == false", !GetBoolElement(Result));

			// 换回 42 → 应通过且 count=2
			GetUIntElement(GetEleOrder(TestTree, 0)) = 42;
			GetUIntElement(TestNumber) = 0;
			SMFRMFRecursionParameterTestFunction(TestDomain, Result);
			Test_Assert("RPTF leaf consistent Range == true", GetBoolElement(Result));
			Test_Assert("RPTF leaf consistent count == 2",
				GetUIntElement(GetEleOrder(GetEleOrder(SMPP, SMPP_ParameterNumber), 0)) == 2);

			ReleaseSolutionMatchParameterPackageFunction(EmptyElement, SMPP);
			ReleaseSolutionLanguageParameterDictionariesFunction(EmptyElement, SLPD);
			ReleaseElementFunction(EmptyElement, TestTree);
			ReleaseElementFunction(EmptyElement, AimTree);
			ReleaseElementFunction(EmptyElement, ParamName);
			ReleaseElementFunction(EmptyElement, TestDomain);

			return true;
		}

		Map SolutionMatchRPTFLeafBindTest(&NullElementSet, &NullElementSet, SolutionMatchRPTFLeafBindTestFunction);

		bool SolutionMatchBaseTestFunction(Element& Domain, Element& Range)
		{
			TestResultCode = true;
			std::cout << "=== Bootstrap_Base / SolutionMatch tests ===\n";

			SolutionMatchSMIOGroupTestFunction(EmptyElement, EmptyElement);
			SolutionMatchSMMAOConstructTestFunction(EmptyElement, EmptyElement);
			SolutionMatchSMMAONextEnumTestFunction(EmptyElement, EmptyElement);
			SolutionMatchRPTFLeafBindTestFunction(EmptyElement, EmptyElement);

			std::cout << (TestResultCode ? "=== ALL PASS ===\n" : "=== SOME FAIL ===\n");
			return TestResultCode;
		}

		Map SolutionMatchBaseTest(&NullElementSet, &NullElementSet, SolutionMatchBaseTestFunction);
	}
}
