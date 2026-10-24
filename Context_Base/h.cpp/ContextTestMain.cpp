#include"All_Context_Base.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"ESM_Manage/h.cpp/EES_Base.h"
#include"ESM_Manage/h.cpp/SubEES_SuperIndex.h"
#include"Math/h.cpp/All_Math.h"
#include"I_O/h.cpp/All_I_O.h"
#include"Intentionality/h.cpp/Intentionality.h"
#include"Solution/h.cpp/Solution_Language.h"

#include<Windows.h>
#include<iostream>
#include<string>

using namespace Q_A;

static void MakeSIElement(unsigned int Value, Element& Out)
{
	Element U;
	NewUIntElementFunction(EmptyElement, U);
	GetUIntElement(U) = Value;
	UIntToSuperIndexFunction(U, Out);
	ReleaseElementFunction(EmptyElement, U);
}

static void MakeStreamElement(const char* Text, Element& Out)
{
	Element U;
	NewUIntElementFunction(EmptyElement, U);
	GetUIntElement(U) = (unsigned int)strlen(Text) + 1;
	ResizeElementFunction(U, Out);
	memcpy_s(Out.KeySpace, Out.Size, Text, Out.Size);
	ReleaseElementFunction(EmptyElement, U);
}

int main()
{
	// cwd 自锚定到 exe 目录（两级深 → ..\.. 即仓库根），与 Test/Q_A_MCP 同款。
	{
		char ExePath[MAX_PATH];
		if (GetModuleFileNameA(nullptr, ExePath, MAX_PATH)) {
			std::string Dir(ExePath);
			size_t Pos = Dir.find_last_of("\\/");
			if (Pos != std::string::npos) {
				Dir.resize(Pos);
				SetCurrentDirectoryA(Dir.c_str());
			}
		}
	}

	std::cout << "Context_Base generator/tests\n";
	int Failures = 0;
	auto Check = [&Failures](const char* Name, bool Ok) {
		std::cout << Name << ": " << (Ok ? "PASS" : "FAIL") << "\n";
		if (!Ok) Failures++;
	};

	// 1. KRS 数据生成（幂等）。
	Check("ContextGenerateKRSData",
		ContextGenerateKRSDataFunction(EmptyElement, EmptyElement));

	// 1b. 方案知识化：ContextConstructAssign 编译为意向性档案对象写入 Context_KRS（并扩 ISID/页区间）。
	Check("ContextGenerateSolutionArchive",
		ContextGenerateSolutionArchiveFunction(EmptyElement, EmptyElement));

	// 2. 语境生命周期：独立 EES 上 Apply/Ensure/Logout。
	{
		Element EES;
		NewElementEnvironmentSearcherFunction(EmptyElement, EES);

		Element NewSI;
		Check("ContextApply", ContextApplyFunction(EES, NewSI) &&
			!NullElementSetTest(NewSI, NullElementSet));

		Element U;
		NewUIntElementFunction(EmptyElement, U);
		SuperIndexToUIntFunction(NewSI, U);
		std::cout << "  applied context SI uint=" << GetUIntElement(U) << "\n";

		// Apply 之后再 Ensure 同一 SI → 已注册幂等 true。
		Element Domain;
		GetUIntElement(U) = 2;
		UIntNewElementOrderFunction(U, Domain);
		GetEleOrder(Domain, 0) |= NewSI;
		GetEleOrder(Domain, 1) |= EES;
		Element BoolR;
		Check("ContextEnsure-existing",
			ContextEnsureFunction(Domain, BoolR) && GetBoolElement(BoolR));
		ReleaseElementFunction(EmptyElement, BoolR);

		// 固定语境 Ensure（0xFF00 先例路径）：未注册 → 直登构造。
		Element FixedSI;
		MakeSIElement(0xABCD, FixedSI);
		GetEleOrder(Domain, 0) |= FixedSI;
		Check("ContextEnsure-fixed",
			ContextEnsureFunction(Domain, BoolR) && GetBoolElement(BoolR));
		ReleaseElementFunction(EmptyElement, BoolR);
		Check("ContextEnsure-fixed-idempotent",
			ContextEnsureFunction(Domain, BoolR) && GetBoolElement(BoolR));
		ReleaseElementFunction(EmptyElement, BoolR);

		// Logout 新申请语境。
		GetEleOrder(Domain, 0) |= NewSI;
		Check("ContextLogout",
			ContextLogoutFunction(Domain, BoolR) && GetBoolElement(BoolR));
		ReleaseElementFunction(EmptyElement, BoolR);

		ZeroElementFunction(EmptyElement, GetEleOrder(Domain, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(Domain, 1));
		ReleaseElementFunction(EmptyElement, Domain);
		ReleaseElementFunction(EmptyElement, NewSI);
		ReleaseElementFunction(EmptyElement, FixedSI);
		ReleaseElementFunction(EmptyElement, U);
		ReleaseElementEnvironmentSearcherFunction(EmptyElement, EES);
	}

	// 3. SLCD 语境信息：New/Assign/Select/AssignUnset/Inherit。
	{
		Element Dict;
		ContextNewFunction(EmptyElement, Dict);

		Element KeyA, KeyB;
		MakeStreamElement("ParamA", KeyA);
		MakeStreamElement("ParamB", KeyB);
		LoginSolutionLanguageContextDictionariesFunction(KeyA, Dict);
		LoginSolutionLanguageContextDictionariesFunction(KeyB, Dict);

		Element Ctx1, Ctx2;
		MakeSIElement(0xFF00, Ctx1);
		MakeSIElement(0xFF01, Ctx2);

		Element Domain;
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 3;
		UIntNewElementOrderFunction(U, Domain);
		GetEleOrder(Domain, 0) |= Dict;
		GetEleOrder(Domain, 1) |= KeyA;
		GetEleOrder(Domain, 2) |= Ctx1;
		Element BoolR;
		Check("ContextAssign", ContextAssignFunction(Domain, BoolR) &&
			GetBoolElement(BoolR));
		ReleaseElementFunction(EmptyElement, BoolR);
		ReleaseElementFunction(EmptyElement, Domain);

		GetUIntElement(U) = 2;
		UIntNewElementOrderFunction(U, Domain);
		GetEleOrder(Domain, 0) |= Dict;
		GetEleOrder(Domain, 1) |= KeyA;
		Element SelR;
		ZeroElementFunction(EmptyElement, SelR);
		ContextSelectFunction(Domain, SelR);
		bool SelOK = !NullElementSetTest(SelR, NullElementSet);
		if (SelOK) {
			Element Eq;
			NewOrderedPairFunction(EmptyElement, Eq);
			GetEleOrder(Eq, 0) |= SelR;
			GetEleOrder(Eq, 1) |= Ctx1;
			Element B;
			NewBoolElementFunction(EmptyElement, B);
			ElementEqualFunction(Eq, B);
			SelOK = GetBoolElement(B);
			ReleaseElementFunction(EmptyElement, B);
			ReleaseElementFunction(EmptyElement, Eq);
		}
		Check("ContextSelect", SelOK);
		ReleaseElementFunction(EmptyElement, SelR);

		// AssignUnset：KeyA 已指派不覆盖，KeyB 得 Ctx2。
		GetEleOrder(Domain, 1) |= Ctx2;
		Element UIntR;
		Check("ContextAssignUnset",
			ContextAssignUnsetFunction(Domain, UIntR) &&
			GetUIntElement(UIntR) == 1);
		ReleaseElementFunction(EmptyElement, UIntR);
		ReleaseElementFunction(EmptyElement, Domain);

		// Inherit：源 SLCD 含 ParamB/ParamC→Ctx1，目标两键均登录未指派
		// → 全部继承（count=2）。已指派条目不覆盖见 AssignUnset 用例。
		Element SrcDict;
		ContextNewFunction(EmptyElement, SrcDict);
		Element KeyC;
		MakeStreamElement("ParamC", KeyC);
		LoginSolutionLanguageContextDictionariesFunction(KeyB, SrcDict);
		{
			// 源 ParamB 指派 Ctx1——复制 KeyB 后 Login（Login 拷贝键，
			// 原 KeyB 仍可用于后续）。
			Element SDomain;
			GetUIntElement(U) = 3;
			UIntNewElementOrderFunction(U, SDomain);
			GetEleOrder(SDomain, 0) |= SrcDict;
			GetEleOrder(SDomain, 1) |= KeyB;
			GetEleOrder(SDomain, 2) |= Ctx1;
			Element B2;
			ContextAssignFunction(SDomain, B2);
			ReleaseElementFunction(EmptyElement, B2);
			ReleaseElementFunction(EmptyElement, SDomain);
		}
		LoginSolutionLanguageContextDictionariesFunction(KeyC, SrcDict);
		{
			Element SDomain;
			GetUIntElement(U) = 3;
			UIntNewElementOrderFunction(U, SDomain);
			GetEleOrder(SDomain, 0) |= SrcDict;
			GetEleOrder(SDomain, 1) |= KeyC;
			GetEleOrder(SDomain, 2) |= Ctx1;
			Element B2;
			ContextAssignFunction(SDomain, B2);
			ReleaseElementFunction(EmptyElement, B2);
			ReleaseElementFunction(EmptyElement, SDomain);
		}

		Element DstDict;
		ContextNewFunction(EmptyElement, DstDict);
		LoginSolutionLanguageContextDictionariesFunction(KeyB, DstDict);
		LoginSolutionLanguageContextDictionariesFunction(KeyC, DstDict);
		{
			Element IDomain;
			GetUIntElement(U) = 2;
			UIntNewElementOrderFunction(U, IDomain);
			GetEleOrder(IDomain, 0) |= SrcDict;
			GetEleOrder(IDomain, 1) |= DstDict;
			Element IR;
			Check("ContextInherit",
				ContextInheritFunction(IDomain, IR) &&
				GetUIntElement(IR) == 2);
			ReleaseElementFunction(EmptyElement, IR);
			ReleaseElementFunction(EmptyElement, IDomain);
		}

		ReleaseSolutionLanguageContextDictionariesFunction(EmptyElement, Dict);
		ReleaseSolutionLanguageContextDictionariesFunction(EmptyElement, SrcDict);
		ReleaseSolutionLanguageContextDictionariesFunction(EmptyElement, DstDict);
		ReleaseElementFunction(EmptyElement, KeyA);
		ReleaseElementFunction(EmptyElement, KeyB);
		ReleaseElementFunction(EmptyElement, KeyC);
		ReleaseElementFunction(EmptyElement, Ctx1);
		ReleaseElementFunction(EmptyElement, Ctx2);
		ReleaseElementFunction(EmptyElement, U);
	}

	std::cout << (Failures == 0 ? "Result: PASS\n" : "Result: FAIL\n");
	return Failures == 0 ? 0 : 1;
}
