#include"All_ImGuiTheme_Base.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"ESM_Manage/h.cpp/EES_Base.h"
#include"Math/h.cpp/All_Math.h"
#include"I_O/h.cpp/All_I_O.h"
#include"Intentionality/h.cpp/Intentionality.h"

#include<Windows.h>
#include<iostream>
#include<string>
#include<vector>
#include<cstring>

using namespace Q_A;

namespace {
	int gPass = 0;
	int gFail = 0;

	void Check(const char* Name, bool Cond, const char* Detail = "")
	{
		if (Cond) { gPass++; std::cout << "PASS  " << Name << "\n"; }
		else {
			gFail++; std::cout << "FAIL  " << Name;
			if (Detail[0] != '\0') std::cout << "  " << Detail;
			std::cout << "\n";
		}
		std::cout.flush();
	}
}

int main()
{
	// cwd 自锚定到 exe 目录（两级深 → ..\.. 即仓库根）
	{
		char ExePath[MAX_PATH];
		if (GetModuleFileNameA(nullptr, ExePath, MAX_PATH)) {
			std::string Dir(ExePath);
			size_t Pos = Dir.find_last_of('\\/');
			if (Pos != std::string::npos) {
				Dir.resize(Pos);
				SetCurrentDirectoryA(Dir.c_str());
			}
		}
	}

	std::cout << "ImGuiTheme_Base generator/tests\n";
	std::cout.flush();

	// ===== 1. 生成器（幂等）=====
	bool GenResult = ImGuiThemeGenerateKRSDataFunction(EmptyElement, EmptyElement);
	Check("ImGuiThemeGenerateKRSData", GenResult);

	// ===== 2. 版本探针 =====
	{
		Element D, R;
		ZeroElementFunction(EmptyElement, D);
		ZeroElementFunction(EmptyElement, R);
		bool Ok = ::ImGuiThemeVersion.MapActive(D, R);
		std::string Ver;
		if (R.KeySpace != nullptr && R.Size > 0) {
			Ver.assign((const char*)R.KeySpace, R.Size);
		}
		Check("ImGuiThemeVersion", Ok && Ver.find("imgui-theme") != std::string::npos);
		if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
	}

	// ===== 3. 编码/解码往返（三个预设）=====
	for (unsigned int Preset = 0; Preset <= 2; Preset++) {
		ThemeEncoder Enc;
		ThemeFillPreset(Preset, Enc);
		const char* Name = (Preset == 0) ? "Dark" : (Preset == 1) ? "Light" : "HighContrast";

		char Buf[128];
		sprintf_s(Buf, "编码 %s 配色 10 项", Name);
		Check(Buf, Enc.ColorCount() == 10);
		sprintf_s(Buf, "编码 %s 变量 5 项", Name);
		Check(Buf, Enc.VarCount() == 5);
		sprintf_s(Buf, "编码 %s 字节数 = 4+10*8", Name);
		Check(Buf, Enc.ColorsSize() == sizeof(unsigned int) + 10 * 8);
		sprintf_s(Buf, "编码 %s 变量字节数 = 4+5*12", Name);
		Check(Buf, Enc.VarsSize() == sizeof(unsigned int) + 5 * 12);

		ThemeDecoder Dec;
		sprintf_s(Buf, "解码 %s 配色流", Name);
		Check(Buf, Dec.ParseColors(Enc.Colors(), Enc.ColorsSize()));
		sprintf_s(Buf, "解码 %s 配色数=10", Name);
		Check(Buf, Dec.ColorCount() == 10);
		sprintf_s(Buf, "解码 %s 变量流", Name);
		Check(Buf, Dec.ParseVars(Enc.Vars(), Enc.VarsSize()));
		sprintf_s(Buf, "解码 %s 变量数=5", Name);
		Check(Buf, Dec.VarCount() == 5);

		// 逐项相等（配色）
		bool AllColorsEq = true;
		for (unsigned int I = 0; I < Dec.ColorCount(); I++) {
			unsigned int Slot = 0, Argb = 0;
			if (!Dec.ColorAt(I, Slot, Argb)) { AllColorsEq = false; break; }
			if (Slot != I) { AllColorsEq = false; break; }
		}
		sprintf_s(Buf, "解码 %s 配色槽码逐项连续且同序", Name);
		Check(Buf, AllColorsEq);

		// 逐项相等（变量）
		bool AllVarsEq = true;
		for (unsigned int I = 0; I < Dec.VarCount(); I++) {
			unsigned int Code = 0; double V = 0;
			if (!Dec.VarAt(I, Code, V)) { AllVarsEq = false; break; }
			if (Code != I) { AllVarsEq = false; break; }
		}
		sprintf_s(Buf, "解码 %s 变量码逐项连续且同序", Name);
		Check(Buf, AllVarsEq);
	}

	// ===== 4. 三预设必须互不相同（否则选预设无意义）=====
	{
		ThemeEncoder Dark, Light, HC;
		ThemeFillPreset(0, Dark); ThemeFillPreset(1, Light); ThemeFillPreset(2, HC);
		unsigned int D2 = 0, L2 = 0, H2 = 0;
		ThemeDecoder DD, LD, HD;
		DD.ParseColors(Dark.Colors(), Dark.ColorsSize());
		LD.ParseColors(Light.Colors(), Light.ColorsSize());
		HD.ParseColors(HC.Colors(), HC.ColorsSize());
		unsigned int Dv = 0, Lv = 0, Hv = 0;
		DD.ColorAt(2, D2, Dv); LD.ColorAt(2, L2, Lv); HD.ColorAt(2, H2, Hv);
		Check("Dark/Light WindowBg 不同", Dv != Lv);
		Check("Dark/HighContrast WindowBg 不同", Dv != Hv);
		Check("Light/HighContrast WindowBg 不同", Lv != Hv);
		// Dark 背景应与前端一致 (#10141a)
		Check("Dark WindowBg = 0xFF10141A", Dv == 0xFF10141Au);
	}

	// ===== 5. 原语 Map 往返 =====
	{
		using namespace ImGuiThemeIntentionalitySuperIndex;
		// Domain = {预设 0}
		Element D, R;
		ZeroElementFunction(EmptyElement, D);
		ZeroElementFunction(EmptyElement, R);
		Element Cnt;
		NewUIntElementFunction(EmptyElement, Cnt);
		GetUIntElement(Cnt) = 1;
		UIntNewElementOrderFunction(Cnt, D);
		ReleaseElementFunction(EmptyElement, Cnt);
		Element P;
		NewUIntElementFunction(EmptyElement, P);
		GetUIntElement(P) = 0;   // Dark
		GetEleOrder(D, 0) |= P;

		bool Ok = ::ThemeBuildPreset.MapActive(D, R);
		unsigned int NC = 0, NV = 0, StreamSize = 0;
		if (Ok && R.KeySpace != nullptr && GetEleOrderSize(R) >= 4) {
			Element& A = GetEleOrder(R, 0);
			Element& B = GetEleOrder(R, 1);
			Element& S = GetEleOrder(R, 2);
			if (A.KeySpace != nullptr && A.Size == sizeof(unsigned int)) NC = GetUIntElement(A);
			if (B.KeySpace != nullptr && B.Size == sizeof(unsigned int)) NV = GetUIntElement(B);
			if (S.KeySpace != nullptr) StreamSize = S.Size;
		}
		Check("Map ThemeBuildPreset 配色数=10", Ok && NC == 10);
		Check("Map ThemeBuildPreset 变量数=5", NV == 5);
		Check("Map ThemeBuildPreset 配色流非空",
			StreamSize == sizeof(unsigned int) + 10 * 8);

		// ThemeLookupColor：查 Dark 的 WindowBg(槽2) 应得 0xFF10141A
		if (Ok && R.KeySpace != nullptr && GetEleOrderSize(R) >= 3) {
			Element DD, RR;
			ZeroElementFunction(EmptyElement, DD);
			ZeroElementFunction(EmptyElement, RR);
			Element C2;
			NewUIntElementFunction(EmptyElement, C2);
			GetUIntElement(C2) = 2;
			UIntNewElementOrderFunction(C2, DD);
			ReleaseElementFunction(EmptyElement, C2);

			Element StreamIn, KeyIn;
			ZeroElementFunction(EmptyElement, StreamIn);
			CopyElementFunction(GetEleOrder(R, 2), StreamIn);
			GetEleOrder(DD, 0) |= StreamIn;
			NewUIntElementFunction(EmptyElement, KeyIn);
			GetUIntElement(KeyIn) = 2;   // ImGuiCol_WindowBg
			GetEleOrder(DD, 1) |= KeyIn;

			bool Lk = ::ThemeLookupColor.MapActive(DD, RR);
			unsigned int Argb = 0;
			if (RR.KeySpace != nullptr && RR.Size == sizeof(unsigned int)) {
				Argb = GetUIntElement(RR);
			}
			Check("Map ThemeLookupColor 命中 WindowBg=0xFF10141A",
				Lk && Argb == 0xFF10141Au);
			if (RR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, RR);
			ReleaseElementFunction(EmptyElement, DD);
		}
		if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
	}

	// ===== 6. 越界与非法输入不崩 =====
	{
		ThemeDecoder Dec;
		Check("解码 空指针返回 false", Dec.ParseColors(nullptr, 0) == false);
		unsigned char Bad[4] = { 0xFF, 0xFF, 0xFF, 0x7F };	// 项数极大
		Check("解码 非法项数返回 false", Dec.ParseColors(Bad, sizeof(Bad)) == false);
		unsigned char Trunc[12] = { 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };	// 声称 2 项但不足
		Check("解码 载荷截断返回 false", Dec.ParseColors(Trunc, sizeof(Trunc)) == false);
		unsigned int S = 0, A = 0;
		Check("解码 越界索引返回 false", Dec.ColorAt(999, S, A) == false);
	}

	std::cout << "\n" << gPass << " PASS / " << gFail << " FAIL\n";
	bool Ok = (gFail == 0) && GenResult;
	std::cout << (Ok ? "Result: PASS\n" : "Result: FAIL\n");
	return Ok ? 0 : 1;
}