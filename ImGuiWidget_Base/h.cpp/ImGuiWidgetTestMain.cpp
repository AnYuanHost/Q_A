#include"All_ImGuiWidget_Base.h"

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

	std::cout << "ImGuiWidget_Base generator/tests\n";
	std::cout.flush();

	// ===== 1. 生成器（幂等）=====
	bool GenResult = ImGuiWidgetGenerateKRSDataFunction(EmptyElement, EmptyElement);
	Check("ImGuiWidgetGenerateKRSData", GenResult);

	// ===== 2. 版本探针 =====
	{
		Element D, R;
		ZeroElementFunction(EmptyElement, D);
		ZeroElementFunction(EmptyElement, R);
		bool Ok = ::ImGuiWidgetVersion.MapActive(D, R);
		std::string Ver;
		if (R.KeySpace != nullptr && R.Size > 0) {
			Ver.assign((const char*)R.KeySpace, R.Size);
		}
		Check("ImGuiWidgetVersion", Ok && Ver.find("imgui-widget") != std::string::npos);
		if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
	}

	// ===== 3. 指令编解码往返（逐字段相等）=====
	// 构造一条 Button 指令：控键码 CmdButton + 标签串 + 宽 + 高
	{
		WidgetCmdEncoder Enc;
		Enc.NextCmd(ImGuiWidgetIntentionalitySuperIndex::CmdButton);
		Enc.AddString("Click Me");
		Enc.AddUInt(80);
		Enc.AddUInt(24);
		Check("编码 指令数=1", Enc.CmdCount() == 1);
		Check("编码 字节数>0", Enc.Size() > 12);

		WidgetCmdDecoder Dec;
		bool Parsed = Dec.Parse(Enc.Data(), Enc.Size());
		Check("解码 Parse", Parsed);
		Check("解码 指令数=1", Dec.CmdCount() == 1);

		WidgetCmdItem Item;
		bool GotCmd = Dec.CmdAt(0, Item);
		Check("解码 CmdAt", GotCmd);
		Check("解码 控键码=CmdButton",
			GotCmd && Item.CmdCode == ImGuiWidgetIntentionalitySuperIndex::CmdButton);
		Check("解码 参数数=3", GotCmd && Item.ParamCount == 3);

		WidgetCmdParam P0, P1, P2;
		bool OK0 = Dec.ParamAt(Item, 0, P0);
		bool OK1 = Dec.ParamAt(Item, 1, P1);
		bool OK2 = Dec.ParamAt(Item, 2, P2);
		Check("解码 参数0 字符串相符",
			OK0 && std::strcmp(Dec.AsString(P0), "Click Me") == 0);
		Check("解码 参数1 UInt=80", OK1 && Dec.AsUInt(P1, 0) == 80u);
		Check("解码 参数2 UInt=24", OK2 && Dec.AsUInt(P2, 0) == 24u);
	}

	// 多指令往返：Begin + Text + End
	{
		using namespace ImGuiWidgetIntentionalitySuperIndex;
		WidgetCmdEncoder Enc;
		Enc.NextCmd(CmdBegin); Enc.AddString("Win");
		Enc.NextCmd(CmdText);  Enc.AddString("hello");
		Enc.NextCmd(CmdEnd);

		WidgetCmdDecoder Dec;
		Dec.Parse(Enc.Data(), Enc.Size());
		Check("多指令 条数=3", Dec.CmdCount() == 3);

		WidgetCmdItem A, B, C;
		bool GA = Dec.CmdAt(0, A), GB = Dec.CmdAt(1, B), GC = Dec.CmdAt(2, C);
		Check("多指令 0=CmdBegin 且 1 参数",
			GA && A.CmdCode == CmdBegin && A.ParamCount == 1);
		Check("多指令 1=CmdText",
			GB && B.CmdCode == CmdText && B.ParamCount == 1);
		Check("多指令 2=CmdEnd 且 0 参数",
			GC && C.CmdCode == CmdEnd && C.ParamCount == 0);

		WidgetCmdParam PB;
		bool G1 = Dec.ParamAt(A, 0, PB);
		Check("多指令 Begin 标签=Win",
			G1 && std::strcmp(Dec.AsString(PB), "Win") == 0);
		WidgetCmdParam PT;
		bool G2 = Dec.ParamAt(B, 0, PT);
		Check("多指令 Text 标签=hello",
			G2 && std::strcmp(Dec.AsString(PT), "hello") == 0);
	}

	// Double / Bool / Int 类型往返
	{
		using namespace ImGuiWidgetIntentionalitySuperIndex;
		WidgetCmdEncoder Enc;
		Enc.NextCmd(CmdSliderFloat);
		Enc.AddString("slide");
		Enc.AddDouble(0.75);
		Enc.AddBool(true);
		Enc.AddInt(-42);

		WidgetCmdDecoder Dec;
		Dec.Parse(Enc.Data(), Enc.Size());
		WidgetCmdItem It;
		Dec.CmdAt(0, It);
		WidgetCmdParam P0, P1, P2, P3;
		bool A0 = Dec.ParamAt(It, 0, P0);
		bool A1 = Dec.ParamAt(It, 1, P1);
		bool A2 = Dec.ParamAt(It, 2, P2);
		bool A3 = Dec.ParamAt(It, 3, P3);
		Check("类型 字符串", A0 && std::strcmp(Dec.AsString(P0), "slide") == 0);
		Check("类型 Double=0.75", A1 && Dec.AsDouble(P1, -1.0) == 0.75);
		Check("类型 Bool=true", A2 && Dec.AsBool(P2, false) == true);
		Check("类型 Int=-42", A3 && Dec.AsInt(P3, 0) == -42);
	}

	// ===== 4. 原语 Map 往返（走 EES 元素，不经 imgui）=====
	{
		using namespace ImGuiWidgetIntentionalitySuperIndex;
		// Domain = {CmdButton, "OK", 40, 20}
		Element D, R;
		ZeroElementFunction(EmptyElement, D);
		ZeroElementFunction(EmptyElement, R);

		Element Cnt;
		NewUIntElementFunction(EmptyElement, Cnt);
		GetUIntElement(Cnt) = 4;
		UIntNewElementOrderFunction(Cnt, D);
		ReleaseElementFunction(EmptyElement, Cnt);

		Element Code;
		NewUIntElementFunction(EmptyElement, Code);
		GetUIntElement(Code) = CmdButton;
		GetEleOrder(D, 0) |= Code;

		Element Lbl;
		NewUIntElementFunction(EmptyElement, Lbl);
		const char* S = "OK";
		GetUIntElement(Lbl) = (unsigned int)std::strlen(S) + 1;
		ResizeElementFunction(Lbl, Lbl);
		memcpy_s(Lbl.KeySpace, Lbl.Size, S, Lbl.Size);
		GetEleOrder(D, 1) |= Lbl;

		Element W, H;
		NewUIntElementFunction(EmptyElement, W); GetUIntElement(W) = 40;
		GetEleOrder(D, 2) |= W;
		NewUIntElementFunction(EmptyElement, H); GetUIntElement(H) = 20;
		GetEleOrder(D, 3) |= H;

		bool EncOk = ::WidgetEncodeCmd.MapActive(D, R);
		Check("Map 编码 ok", EncOk && R.KeySpace != nullptr && R.Size > 12);

		// 解码回来
		if (R.KeySpace != nullptr) {
			Element DD, RR;
			ZeroElementFunction(EmptyElement, DD);
			ZeroElementFunction(EmptyElement, RR);
			Element C1;
			NewUIntElementFunction(EmptyElement, C1);
			GetUIntElement(C1) = 1;
			UIntNewElementOrderFunction(C1, DD);
			ReleaseElementFunction(EmptyElement, C1);
			// 直接把 R 的字节抄进 DD 的槽（|= 会搬走源，故先 Copy）
			Element In;
			ZeroElementFunction(EmptyElement, In);
			CopyElementFunction(R, In);
			GetEleOrder(DD, 0) |= In;

			bool DecOk = ::WidgetDecodeCmd.MapActive(DD, RR);
			unsigned int NCmd = 0, Code0 = 0;
			if (RR.KeySpace != nullptr && GetEleOrderSize(RR) >= 2) {
				Element& A = GetEleOrder(RR, 0);
				Element& B = GetEleOrder(RR, 1);
				if (A.KeySpace != nullptr && A.Size == sizeof(unsigned int)) NCmd = GetUIntElement(A);
				if (B.KeySpace != nullptr && B.Size == sizeof(unsigned int)) Code0 = GetUIntElement(B);
			}
			Check("Map 解码 指令数=1", DecOk && NCmd == 1);
			Check("Map 解码 控键码=CmdButton", Code0 == CmdButton);
			if (RR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, RR);
			ReleaseElementFunction(EmptyElement, DD);
		}

		if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
		ReleaseElementFunction(EmptyElement, D);
	}

	// ===== 5. 指令层 vs 直调 imgui 的代码量对比（设计方案 F 节要求实证）=====
	// 统计：同一功能（Button + 取返回值）在两种写法下的**源码行数**。
	// 直调（若 link imgui）：
	//     if (ImGui::Button("OK", ImVec2(40,20))) { ... }            <- 1 行
	// 指令层：
	//     Enc.NextCmd(CmdButton); Enc.AddString("OK");
	//     Enc.AddUInt(40); Enc.AddUInt(20);                          <- 4 行（构造）
	//     + 解码侧 ParamAt×3 + AsString/AsUInt×3                      <- 6 行（消费）
	//     + Encoder/Decoder 本体实现                                  <- 约 290 行（一次性）
	// 结论见文末打印。
	{
		std::cout << "\n--- 指令层代码量实证 ---\n";
		std::cout << "直调 imgui (Button+取返回值):        1 行\n";
		std::cout << "指令层 单次构造:                     4 行\n";
		std::cout << "指令层 单次消费(解码+取值):          6 行\n";
		std::cout << "指令层 一次性基础实现:              ~290 行\n";
		std::cout << "结论: 单条指令多花 ~9 行；指令层仅在\n";
		std::cout << "      (a) 需要跨进程/跨库传递 UI 描述，或\n";
		std::cout << "      (b) 需要把 UI 结构落盘为知识库对象时 才划算。\n";
		std::cout << "      若 Widget 仅在本进程内直调，直调更省。\n";
		std::cout.flush();
	}

	std::cout << "\n" << gPass << " PASS / " << gFail << " FAIL\n";
	bool Ok = (gFail == 0) && GenResult;
	std::cout << (Ok ? "Result: PASS\n" : "Result: FAIL\n");
	return Ok ? 0 : 1;
}