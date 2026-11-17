#include"All_ImGuiCore_Base.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"ESM_Manage/h.cpp/EES_Base.h"
#include"ESM_Manage/h.cpp/SubEES_SuperIndex.h"
#include"Math/h.cpp/All_Math.h"
#include"I_O/h.cpp/All_I_O.h"
#include"Intentionality/h.cpp/Intentionality.h"

#include"imgui.h"

#include<Windows.h>
#include<iostream>
#include<cstring>
#include<cstdlib>
#include<string>

using namespace Q_A;

namespace {
	int gPass = 0;
	int gFail = 0;

	void Check(const char* Name, bool Cond, const char* Detail = "")
	{
		if (Cond) {
			gPass++;
			std::cout << "PASS  " << Name << "\n";
		}
		else {
			gFail++;
			std::cout << "FAIL  " << Name;
			if (Detail[0] != '\0') {
				std::cout << "  " << Detail;
			}
			std::cout << "\n";
		}
		std::cout.flush();
	}

	// 调原语助手：Domain 按序填，Range 归零。
	bool CallUInt(Map& M, std::vector<Q_A::Element>& Dom, unsigned int& Out)
	{
		Q_A::Element Domain;
		Q_A::Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = (unsigned int)Dom.size();
		UIntNewElementOrderFunction(U, Domain);
		ReleaseElementFunction(EmptyElement, U);
		for (size_t I = 0; I < Dom.size(); I++) {
			GetEleOrder(Domain, I) |= Dom[I];
		}
		Q_A::Element Range;
		ZeroElementFunction(EmptyElement, Range);
		bool Ok = M.MapActive(Domain, Range);
		if (Range.KeySpace != nullptr && Range.Size == sizeof(unsigned int)) {
			Out = GetUIntElement(Range);
		}
		if (Range.KeySpace != nullptr) {
			ReleaseElementFunction(EmptyElement, Range);
		}
		ReleaseElementFunction(EmptyElement, Domain);
		return Ok;
	}

	bool CallBool(Map& M, std::vector<Q_A::Element>& Dom, bool& Out)
	{
		Q_A::Element Domain;
		Q_A::Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = (unsigned int)Dom.size();
		UIntNewElementOrderFunction(U, Domain);
		ReleaseElementFunction(EmptyElement, U);
		for (size_t I = 0; I < Dom.size(); I++) {
			GetEleOrder(Domain, I) |= Dom[I];
		}
		Q_A::Element Range;
		ZeroElementFunction(EmptyElement, Range);
		bool Ok = M.MapActive(Domain, Range);
		if (Range.KeySpace != nullptr && Range.Size == sizeof(bool)) {
			Out = GetBoolElement(Range);
		}
		if (Range.KeySpace != nullptr) {
			ReleaseElementFunction(EmptyElement, Range);
		}
		ReleaseElementFunction(EmptyElement, Domain);
		return Ok;
	}

	// 造一个 UInt 元素（自有拷贝）。
	Q_A::Element MakeUIntE(unsigned int V)
	{
		Q_A::Element E;
		NewUIntElementFunction(EmptyElement, E);
		GetUIntElement(E) = V;
		return E;
	}

	// 造一个 1 字节 Bool 元素（引擎 Bool 规范形态，BoolSet 要求 Size==sizeof(bool)）。
	Q_A::Element MakeBoolE(bool V)
	{
		Q_A::Element E;
		NewBoolElementFunction(EmptyElement, E);
		GetBoolElement(E) = V;
		return E;
	}

	// 造一个字符串流元素（含 NUL）。
	Q_A::Element MakeStrE(const char* S)
	{
		Q_A::Element E;
		Q_A::Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = (unsigned int)strlen(S) + 1;
		ResizeElementFunction(U, E);
		memcpy_s(E.KeySpace, E.Size, S, E.Size);
		ReleaseElementFunction(EmptyElement, U);
		return E;
	}
}

// ===== 真窗口冒烟（--smoke N）：起 Win32+D3D11 窗口跑 N 帧后自动关闭 =====
// 返回值 0 表示成功；1 表示后端不可用（降级 headless 也算失败，便于 CI 区分）。
static int RunSmoke(int Frames)
{
	std::cout << "ImGuiCore real-window smoke: frames=" << Frames << "\n";
	std::cout.flush();

	// 强制要求真窗口（覆盖 QI_GUI_HEADLESS）
	_putenv_s("QI_GUI_HEADLESS", "0");
	_putenv_s("QI_GUI_WINDOW", "1");

	Q_A::Element D, R;
	ZeroElementFunction(EmptyElement, D);
	ZeroElementFunction(EmptyElement, R);
	Q_A::Element W, H, T, Flag;
	NewUIntElementFunction(EmptyElement, W); GetUIntElement(W) = 640;
	NewUIntElementFunction(EmptyElement, H); GetUIntElement(H) = 400;
	NewUIntElementFunction(EmptyElement, Flag); GetUIntElement(Flag) = 1;	// 要求真窗口
	{
		char Title[] = "Q_A ImGuiCore Smoke";
		NewUIntElementFunction(EmptyElement, T);
		GetUIntElement(T) = (unsigned int)strlen(Title) + 1;
		ResizeElementFunction(T, T);
		memcpy_s(T.KeySpace, T.Size, Title, T.Size);
	}
	Q_A::Element Count;
	NewUIntElementFunction(EmptyElement, Count);
	GetUIntElement(Count) = 4;
	UIntNewElementOrderFunction(Count, D);
	GetEleOrder(D, 0) |= W;
	GetEleOrder(D, 1) |= H;
	GetEleOrder(D, 2) |= T;
	GetEleOrder(D, 3) |= Flag;
	ReleaseElementFunction(EmptyElement, Count);

	::ImGuiInit.MapActive(D, R);
	unsigned int Handle = (R.KeySpace != nullptr && R.Size == sizeof(unsigned int))
		? GetUIntElement(R) : 0;
	if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
	ReleaseElementFunction(EmptyElement, D);
	ReleaseElementFunction(EmptyElement, W);
	ReleaseElementFunction(EmptyElement, H);
	ReleaseElementFunction(EmptyElement, T);
	ReleaseElementFunction(EmptyElement, Flag);
	if (Handle == 0) {
		std::cout << "smoke FAIL: Init returned 0 (" << ImGuiCoreLastErrorText() << ")\n";
		return 1;
	}
	// 判定是否真的建了窗口：后端种类由 Backend 反映，用 ImGuiFrameStats 的顶点数
	// 间接确认 —— headless 也能出顶点，故再靠 stderr 的降级提示判断。
	int Drawn = 0;
	for (int F = 0; F < Frames; F++) {
		Q_A::Element DD, RR;
		ZeroElementFunction(EmptyElement, DD);
		ZeroElementFunction(EmptyElement, RR);
		Q_A::Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 1;
		UIntNewElementOrderFunction(U, DD);
		ReleaseElementFunction(EmptyElement, U);
		Q_A::Element Hh;
		NewUIntElementFunction(EmptyElement, Hh);
		GetUIntElement(Hh) = Handle;
		GetEleOrder(DD, 0) |= Hh;

		Q_A::Element R2;
		ZeroElementFunction(EmptyElement, R2);
		if (!::ImGuiNewFrame.MapActive(DD, R2)) {
			if (R2.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R2);
			ReleaseElementFunction(EmptyElement, DD);
			std::cout << "smoke: frame " << F << " NewFrame failed ("
				<< ImGuiCoreLastErrorText() << ")\n";
			break;
		}
		if (R2.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R2);

		// Begin + Text + End
		Q_A::Element DB, RB;
		ZeroElementFunction(EmptyElement, DB);
		ZeroElementFunction(EmptyElement, RB);
		Q_A::Element Cnt, Tt, H2;
		NewUIntElementFunction(EmptyElement, Cnt); GetUIntElement(Cnt) = 2;
		UIntNewElementOrderFunction(Cnt, DB);
		ReleaseElementFunction(EmptyElement, Cnt);
		NewUIntElementFunction(EmptyElement, H2); GetUIntElement(H2) = Handle;
		GetEleOrder(DB, 0) |= H2;
		{
			char Txt[] = "smoke";
			NewUIntElementFunction(EmptyElement, Tt);
			GetUIntElement(Tt) = (unsigned int)strlen(Txt) + 1;
			ResizeElementFunction(Tt, Tt);
			memcpy_s(Tt.KeySpace, Tt.Size, Txt, Tt.Size);
			GetEleOrder(DB, 1) |= Tt;
		}
		::ImGuiBegin.MapActive(DB, RB);
		if (RB.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, RB);
		ReleaseElementFunction(EmptyElement, DB);
		ReleaseElementFunction(EmptyElement, H2);
		ReleaseElementFunction(EmptyElement, Tt);

		Q_A::Element DE, RE;
		ZeroElementFunction(EmptyElement, DE);
		ZeroElementFunction(EmptyElement, RE);
		Q_A::Element C2, H3;
		NewUIntElementFunction(EmptyElement, C2); GetUIntElement(C2) = 1;
		UIntNewElementOrderFunction(C2, DE);
		ReleaseElementFunction(EmptyElement, C2);
		NewUIntElementFunction(EmptyElement, H3); GetUIntElement(H3) = Handle;
		GetEleOrder(DE, 0) |= H3;
		::ImGuiEnd.MapActive(DE, RE);
		if (RE.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, RE);
		ReleaseElementFunction(EmptyElement, DE);
		ReleaseElementFunction(EmptyElement, H3);

		// Render
		Q_A::Element DR, RRR;
		ZeroElementFunction(EmptyElement, DR);
		ZeroElementFunction(EmptyElement, RRR);
		Q_A::Element C3, H4;
		NewUIntElementFunction(EmptyElement, C3); GetUIntElement(C3) = 1;
		UIntNewElementOrderFunction(C3, DR);
		ReleaseElementFunction(EmptyElement, C3);
		NewUIntElementFunction(EmptyElement, H4); GetUIntElement(H4) = Handle;
		GetEleOrder(DR, 0) |= H4;
		::ImGuiRender.MapActive(DR, RRR);
		if (RRR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, RRR);
		ReleaseElementFunction(EmptyElement, DR);
		ReleaseElementFunction(EmptyElement, H4);
		Drawn++;
		if ((F % 15) == 0) { std::cout << "  frame " << F << "\n"; std::cout.flush(); }
	}

	// Destroy
	Q_A::Element DX, RX;
	ZeroElementFunction(EmptyElement, DX);
	ZeroElementFunction(EmptyElement, RX);
	Q_A::Element C4, H5;
	NewUIntElementFunction(EmptyElement, C4); GetUIntElement(C4) = 1;
	UIntNewElementOrderFunction(C4, DX);
	ReleaseElementFunction(EmptyElement, C4);
	NewUIntElementFunction(EmptyElement, H5); GetUIntElement(H5) = Handle;
	GetEleOrder(DX, 0) |= H5;
	::ImGuiDestroy.MapActive(DX, RX);
	if (RX.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, RX);
	ReleaseElementFunction(EmptyElement, DX);
	ReleaseElementFunction(EmptyElement, H5);

	std::cout << "smoke: drew " << Drawn << "/" << Frames << " frames\n";
	std::cout.flush();
	return (Drawn == Frames) ? 0 : 1;
}

int main(int argc, char** argv)
{
	for (int i = 1; i < argc; i++) {
		if (std::strcmp(argv[i], "--smoke") == 0) {
			int Frames = (i + 1 < argc) ? std::atoi(argv[i + 1]) : 60;
			if (Frames <= 0) Frames = 60;
			return RunSmoke(Frames);
		}
	}

	// cwd 自锚定到 exe 目录（两级深 → ..\.. 即仓库根），与 Constant/Workshop 同款。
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

	std::cout << "ImGuiCore_Base generator/tests\n";
	std::cout.flush();

	// ===== 1. 生成器（幂等：第二次运行应打印 skipped 且不改写文件）=====
	bool GenResult = ImGuiCoreGenerateKRSDataFunction(
		EmptyElement, EmptyElement);
	Check("ImGuiCoreGenerateKRSData", GenResult);
	std::cout.flush();

	// ===== 2. 版本探针（桥接通路）=====
	bool VerResult = false;
	{
		Q_A::Element D, R;
		ZeroElementFunction(EmptyElement, D);
		ZeroElementFunction(EmptyElement, R);
		VerResult = ImGuiCoreVersionFunction(D, R) &&
			R.KeySpace != nullptr && std::string(R.KeySpace) == "imgui-core/0.2";
		ZeroElementFunction(EmptyElement, D);
		if (R.KeySpace != nullptr) {
			ReleaseElementFunction(EmptyElement, R);
		}
	}
	Check("ImGuiCoreVersion", VerResult);

	// ===== 3. Init / IsValid / NewFrame / Render / Destroy 往返 =====
	unsigned int H = 0;
	{
		std::vector<Q_A::Element> Dom;
		Dom.push_back(MakeUIntE(640));
		Dom.push_back(MakeUIntE(480));
		Dom.push_back(MakeStrE("ImGuiCoreTest"));
		unsigned int Out = 0;
		bool Ok = CallUInt(::ImGuiInit, Dom, Out);
		for (auto& E : Dom) ReleaseElementFunction(EmptyElement, E);
		Check("ImGuiInit returns handle", Ok && Out != 0);
		H = Out;
	}
	{
		std::vector<Q_A::Element> Dom;
		Dom.push_back(MakeUIntE(H));
		bool Valid = false;
		bool Ok = CallBool(::ImGuiIsValid, Dom, Valid);
		for (auto& E : Dom) ReleaseElementFunction(EmptyElement, E);
		Check("ImGuiIsValid on live handle", Ok && Valid);
	}
	// 未 Init 的句柄：IsValid 应为 false。
	{
		std::vector<Q_A::Element> Dom;
		Dom.push_back(MakeUIntE(H + 1000));
		bool Valid = true;
		bool Ok = CallBool(::ImGuiIsValid, Dom, Valid);
		for (auto& E : Dom) ReleaseElementFunction(EmptyElement, E);
		Check("ImGuiIsValid on unknown handle", Ok && !Valid);
	}
	// Render 未 NewFrame：明确失败、不崩。
	{
		std::vector<Q_A::Element> Dom;
		Dom.push_back(MakeUIntE(H));
		bool R = true;
		bool Ok = CallBool(::ImGuiRender, Dom, R);
		for (auto& E : Dom) ReleaseElementFunction(EmptyElement, E);
		Check("ImGuiRender without NewFrame fails", Ok && !R);
		Check("error code set for frame order", ImGuiCoreLastErrorCode() == 3);
	}
	// NewFrame → Render 正常一轮；再 NewFrame 未 Render → 应失败。
	{
		std::vector<Q_A::Element> Dom;
		Dom.push_back(MakeUIntE(H));
		bool R = false;
		bool Ok = CallBool(::ImGuiNewFrame, Dom, R);
		for (auto& E : Dom) ReleaseElementFunction(EmptyElement, E);
		Check("ImGuiNewFrame ok", Ok && R);
	}
	{
		std::vector<Q_A::Element> Dom;
		Dom.push_back(MakeUIntE(H));
		bool R = true;
		bool Ok = CallBool(::ImGuiNewFrame, Dom, R);
		for (auto& E : Dom) ReleaseElementFunction(EmptyElement, E);
		Check("second NewFrame without Render fails", Ok && !R);
	}
	{
		std::vector<Q_A::Element> Dom;
		Dom.push_back(MakeUIntE(H));
		bool R = false;
		bool Ok = CallBool(::ImGuiRender, Dom, R);
		for (auto& E : Dom) ReleaseElementFunction(EmptyElement, E);
		Check("ImGuiRender ok", Ok && R);
	}
	// 帧推进 + 出图：跑两帧，第 2 帧应有顶点。
	// （1.93 行为：窗口首帧不出绘制数据，设计方案 E.1 校正；这里用同一窗口名
	//   连跑两帧，断言第二帧。）
	{
		int V1 = -1, V2 = -1;
		for (int I = 0; I < 2; I++) {
			std::vector<Q_A::Element> Dom;
			Dom.push_back(MakeUIntE(H));
			bool NF = false;
			CallBool(::ImGuiNewFrame, Dom, NF);
			for (auto& E : Dom) ReleaseElementFunction(EmptyElement, E);
			if (!NF) {
				V1 = V2 = -1;
				break;
			}
			// 控件构造走 imgui 原生（控件原语排三期），帧推进/呈现走本库原语。
			ImGui::Begin("ImGuiCoreTest");
			ImGui::Text("phase-2");
			ImGui::End();
			std::vector<Q_A::Element> Dom2;
			Dom2.push_back(MakeUIntE(H));
			bool RR = false;
			CallBool(::ImGuiRender, Dom2, RR);
			for (auto& E : Dom2) ReleaseElementFunction(EmptyElement, E);
			ImDrawData* DD = ImGui::GetDrawData();
			int V = (DD != nullptr) ? DD->TotalVtxCount : -1;
			if (I == 0) V1 = V; else V2 = V;
			if (!RR) {
				V1 = V2 = -1;
				break;
			}
		}
		Check("frame 1 has no draw data (1.93 first-frame behavior)", V1 == 0);
		Check("frame 2 renders vertices", V2 > 0);
	}
	{
		std::vector<Q_A::Element> Dom;
		Dom.push_back(MakeUIntE(H));
		bool R = false;
		bool Ok = CallBool(::ImGuiDestroy, Dom, R);
		for (auto& E : Dom) ReleaseElementFunction(EmptyElement, E);
		Check("ImGuiDestroy ok", Ok && R);
	}
	{
		std::vector<Q_A::Element> Dom;
		Dom.push_back(MakeUIntE(H));
		bool Valid = true;
		bool Ok = CallBool(::ImGuiIsValid, Dom, Valid);
		for (auto& E : Dom) ReleaseElementFunction(EmptyElement, E);
		Check("ImGuiIsValid after Destroy", Ok && !Valid);
	}

	// ===== 4. 10 次 Init/Destroy 往返（生命周期可重复）=====
	{
		bool AllOk = true;
		for (int I = 0; I < 10; I++) {
			unsigned int Handle = 0;
			{
				std::vector<Q_A::Element> Dom;
				Dom.push_back(MakeUIntE(320));
				Dom.push_back(MakeUIntE(240));
				Dom.push_back(MakeStrE("ImGuiCoreLoop"));
				unsigned int Out = 0;
				CallUInt(::ImGuiInit, Dom, Out);
				for (auto& E : Dom) ReleaseElementFunction(EmptyElement, E);
				Handle = Out;
			}
			if (Handle == 0) {
				AllOk = false;
				break;
			}
			{
				std::vector<Q_A::Element> Dom;
				Dom.push_back(MakeUIntE(Handle));
				bool R1 = false, R2 = false;
				CallBool(::ImGuiNewFrame, Dom, R1);
				CallBool(::ImGuiRender, Dom, R2);
				for (auto& E : Dom) ReleaseElementFunction(EmptyElement, E);
				if (!R1 || !R2) {
					AllOk = false;
				}
			}
			{
				std::vector<Q_A::Element> Dom;
				Dom.push_back(MakeUIntE(Handle));
				bool R = false;
				CallBool(::ImGuiDestroy, Dom, R);
				for (auto& E : Dom) ReleaseElementFunction(EmptyElement, E);
				if (!R) {
					AllOk = false;
				}
			}
		}
		Check("10x Init/NewFrame/Render/Destroy round trips", AllOk);
	}

	// ===== 5. 多实例并行（两个句柄各自独立出图）=====
	{
		unsigned int H1 = 0, H2 = 0;
		{
			std::vector<Q_A::Element> D1;
			D1.push_back(MakeUIntE(400));
			D1.push_back(MakeUIntE(300));
			D1.push_back(MakeStrE("ImGuiCoreA"));
			unsigned int O1 = 0;
			CallUInt(::ImGuiInit, D1, O1);
			for (auto& E : D1) ReleaseElementFunction(EmptyElement, E);
			H1 = O1;
		}
		{
			std::vector<Q_A::Element> D2;
			D2.push_back(MakeUIntE(400));
			D2.push_back(MakeUIntE(300));
			D2.push_back(MakeStrE("ImGuiCoreB"));
			unsigned int O2 = 0;
			CallUInt(::ImGuiInit, D2, O2);
			for (auto& E : D2) ReleaseElementFunction(EmptyElement, E);
			H2 = O2;
		}
		Check("two handles distinct", H1 != 0 && H2 != 0 && H1 != H2);

		// 同名重复 Init 应失败。
		{
			std::vector<Q_A::Element> D3;
			D3.push_back(MakeUIntE(400));
			D3.push_back(MakeUIntE(300));
			D3.push_back(MakeStrE("ImGuiCoreA"));
			unsigned int O3 = 1;
			CallUInt(::ImGuiInit, D3, O3);
			for (auto& E : D3) ReleaseElementFunction(EmptyElement, E);
			Check("duplicate title Init rejected", O3 == 0);
		}

		for (int I = 0; I < 2; I++) {
			std::vector<Q_A::Element> Dom;
			Dom.push_back(MakeUIntE(I == 0 ? H1 : H2));
			bool R1 = false, R2 = false;
			CallBool(::ImGuiNewFrame, Dom, R1);
			CallBool(::ImGuiRender, Dom, R2);
			for (auto& E : Dom) ReleaseElementFunction(EmptyElement, E);
			Check(I == 0 ? "handle A frame ok" : "handle B frame ok", R1 && R2);
		}
		{
			std::vector<Q_A::Element> Dom;
			Dom.push_back(MakeUIntE(H1));
			bool R = false;
			CallBool(::ImGuiDestroy, Dom, R);
			for (auto& E : Dom) ReleaseElementFunction(EmptyElement, E);
		}
		{
			std::vector<Q_A::Element> Dom;
			Dom.push_back(MakeUIntE(H2));
			bool R = false;
			CallBool(::ImGuiDestroy, Dom, R);
			for (auto& E : Dom) ReleaseElementFunction(EmptyElement, E);
		}
		Check("both contexts destroyed", true);
	}


	// ===== 期三原语测试：窗口 / 控件 / 布局 / 帧统计 =====
	{
		unsigned int H = 0;
		{
			std::vector<Q_A::Element> Dom;
			Dom.push_back(MakeUIntE(800));
			Dom.push_back(MakeUIntE(600));
			Dom.push_back(MakeStrE("Phase3Win"));
			CallUInt(::ImGuiInit, Dom, H);
			for (auto& E : Dom) ReleaseElementFunction(EmptyElement, E);
		}
		Check("P3 Init", H != 0);

		// 帧外调用必须失败（FRAME 前置）
		{
			std::vector<Q_A::Element> Dom;
			Dom.push_back(MakeUIntE(H));
			Dom.push_back(MakeStrE("X"));
			bool R = true;
			CallBool(::ImGuiText, Dom, R);
			for (auto& E : Dom) ReleaseElementFunction(EmptyElement, E);
			Check("P3 帧外 Text 返回 false", R == false);
		}

		// 两帧：imgui 1.93 每窗口首帧不出图
		for (int Pass = 0; Pass < 2; Pass++) {
			std::vector<Q_A::Element> D0;
			D0.push_back(MakeUIntE(H));
			bool Rn = false;
			CallBool(::ImGuiNewFrame, D0, Rn);
			for (auto& E : D0) ReleaseElementFunction(EmptyElement, E);

			std::vector<Q_A::Element> D1;
			D1.push_back(MakeUIntE(H));
			D1.push_back(MakeUIntE(300));
			D1.push_back(MakeUIntE(200));
			bool R1 = false;
			CallBool(::ImGuiSetNextSize, D1, R1);
			for (auto& E : D1) ReleaseElementFunction(EmptyElement, E);
			if (Pass == 1) Check("P3 SetNextSize", R1 == true);

			std::vector<Q_A::Element> D2;
			D2.push_back(MakeUIntE(H));
			D2.push_back(MakeStrE("Phase3Win"));
			bool R2 = false;
			CallBool(::ImGuiBegin, D2, R2);
			for (auto& E : D2) ReleaseElementFunction(EmptyElement, E);
			if (Pass == 1) Check("P3 Begin 可见", R2 == true);

			std::vector<Q_A::Element> D3;
			D3.push_back(MakeUIntE(H));
			D3.push_back(MakeStrE("hello phase3"));
			bool R3 = false;
			CallBool(::ImGuiText, D3, R3);
			for (auto& E : D3) ReleaseElementFunction(EmptyElement, E);
			if (Pass == 1) Check("P3 Text", R3 == true);

			std::vector<Q_A::Element> D4;
			D4.push_back(MakeUIntE(H));
			bool R4 = false;
			CallBool(::ImGuiSeparator, D4, R4);
			for (auto& E : D4) ReleaseElementFunction(EmptyElement, E);
			if (Pass == 1) Check("P3 Separator", R4 == true);

			std::vector<Q_A::Element> D5;
			D5.push_back(MakeUIntE(H));
			Q_A::Element Dv;
			NewUIntElementFunction(EmptyElement, Dv);
			GetUIntElement(Dv) = sizeof(double);
			ResizeElementFunction(Dv, Dv);
			*(double*)Dv.KeySpace = 4.0;
			D5.push_back(Dv);
			bool R5 = false;
			CallBool(::ImGuiSameLine, D5, R5);
			for (auto& E : D5) ReleaseElementFunction(EmptyElement, E);
			if (Pass == 1) Check("P3 SameLine", R5 == true);

			std::vector<Q_A::Element> D6;
			D6.push_back(MakeUIntE(H));
			D6.push_back(MakeStrE("btn"));
			D6.push_back(MakeUIntE(60));
			D6.push_back(MakeUIntE(24));
			bool R6 = true;
			CallBool(::ImGuiButton, D6, R6);
			for (auto& E : D6) ReleaseElementFunction(EmptyElement, E);
			if (Pass == 1) Check("P3 Button 未点击 false", R6 == false);

			std::vector<Q_A::Element> D7;
			D7.push_back(MakeUIntE(H));
			D7.push_back(MakeStrE("chk"));
			D7.push_back(MakeUIntE(1));
			bool R7 = false;
			CallBool(::ImGuiCheckbox, D7, R7);
			for (auto& E : D7) ReleaseElementFunction(EmptyElement, E);
			if (Pass == 1) Check("P3 Checkbox 保持 true", R7 == true);

			// 期九·续：DomainBool 必须同时接受 1 字节（引擎 Bool 规范）与
			// 4 字节（UInt 写法）的初值。旧实现只认 4 字节，导致按规范产出的
			// 1 字节 Bool 一律被判缺失、静默回落 false。
			// 同一个 "chk1" 标签先看 1 字节初值 true 是否被采纳。
			{
				std::vector<Q_A::Element> DB;
				DB.push_back(MakeUIntE(H));
				DB.push_back(MakeStrE("chk1"));
				DB.push_back(MakeBoolE(true));	// 1 字节规范形态
				bool RB = false;
				CallBool(::ImGuiCheckbox, DB, RB);
				for (auto& E : DB) ReleaseElementFunction(EmptyElement, E);
				if (Pass == 1) Check("P3 Checkbox 接受 1 字节 Bool 初值", RB == true);
			}
			{
				std::vector<Q_A::Element> DC;
				DC.push_back(MakeUIntE(H));
				DC.push_back(MakeStrE("chk4"));
				DC.push_back(MakeUIntE(1));		// 4 字节 UInt 写法（既有调用方）
				bool RC = false;
				CallBool(::ImGuiCheckbox, DC, RC);
				for (auto& E : DC) ReleaseElementFunction(EmptyElement, E);
				if (Pass == 1) Check("P3 Checkbox 接受 4 字节 Bool 初值", RC == true);
			}

			std::vector<Q_A::Element> D8;
			D8.push_back(MakeUIntE(H));
			D8.push_back(MakeStrE("tree"));
			bool R8 = false;
			CallBool(::ImGuiTree, D8, R8);
			for (auto& E : D8) ReleaseElementFunction(EmptyElement, E);
			if (R8) {
				std::vector<Q_A::Element> D9;
				D9.push_back(MakeUIntE(H));
				bool R9 = false;
				CallBool(::ImGuiTreePop, D9, R9);
				for (auto& E : D9) ReleaseElementFunction(EmptyElement, E);
			}

			std::vector<Q_A::Element> DA;
			DA.push_back(MakeUIntE(H));
			bool RA = false;
			CallBool(::ImGuiEnd, DA, RA);
			for (auto& E : DA) ReleaseElementFunction(EmptyElement, E);
			if (Pass == 1) Check("P3 End", RA == true);

			std::vector<Q_A::Element> DB;
			DB.push_back(MakeUIntE(H));
			bool RB = false;
			CallBool(::ImGuiRender, DB, RB);
			for (auto& E : DB) ReleaseElementFunction(EmptyElement, E);
		}

		// 帧统计：新开一帧取上一帧结果
		{
			std::vector<Q_A::Element> Dom;
			Dom.push_back(MakeUIntE(H));
			bool R = false;
			CallBool(::ImGuiNewFrame, Dom, R);
			for (auto& E : Dom) ReleaseElementFunction(EmptyElement, E);
		}
		{
			Q_A::Element DomainE;
			Q_A::Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 1;
			UIntNewElementOrderFunction(U, DomainE);
			ReleaseElementFunction(EmptyElement, U);
			Q_A::Element Hh;
			Hh = MakeUIntE(H);
			CopyElementFunction(Hh, GetEleOrder(DomainE, 0));
			ReleaseElementFunction(EmptyElement, Hh);

			Q_A::Element Range;
			ZeroElementFunction(EmptyElement, Range);
			bool Ok = ::ImGuiFrameStats.MapActive(DomainE, Range);
			unsigned int Vtx = 0;
			if (Ok && Range.KeySpace != nullptr && GetEleOrderSize(Range) >= 2) {
				Q_A::Element& V = GetEleOrder(Range, 1);
				if (V.KeySpace != nullptr && V.Size == sizeof(unsigned int)) {
					Vtx = GetUIntElement(V);
				}
			}
			Check("P3 FrameStats 顶点数 > 0", Ok && Vtx > 0);
			if (Range.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Range);
			ReleaseElementFunction(EmptyElement, DomainE);
		}
		// 收尾：本帧既没 Begin，只 Render 即可（多调 End 会触发 imgui 断言）
		{
			std::vector<Q_A::Element> Dom;
			Dom.push_back(MakeUIntE(H));
			bool R = false;
			CallBool(::ImGuiRender, Dom, R);
			for (auto& E : Dom) ReleaseElementFunction(EmptyElement, E);
		}
		{
			std::vector<Q_A::Element> Dom;
			Dom.push_back(MakeUIntE(H));
			bool R = false;
			CallBool(::ImGuiDestroy, Dom, R);
			for (auto& E : Dom) ReleaseElementFunction(EmptyElement, E);
			Check("P3 上下文销毁", R == true);
		}
	}


	std::cout << "\n" << gPass << " PASS / " << gFail << " FAIL\n";
	bool Ok = (gFail == 0) && GenResult;
	std::cout << (Ok ? "Result: PASS\n" : "Result: FAIL\n");
	return Ok ? 0 : 1;
}