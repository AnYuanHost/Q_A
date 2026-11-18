// QaGui —— 图形界面宿主程序（动态加载版）
//
// 职责：把「界面框架库 + 界面渲染库」跑成**真窗口**。
//
// 为什么用 LoadLibrary 而不是静态链接：
//   ImGuiCore / UiFrame / UiRender 在 x64 下都是 DLL（或需独立链接单元的库）。
//   静态链接会在 LNK2001 上炸一片，而且要把它们的全部静态库依赖都拖进来。
//   动态加载让本程序只依赖一个东西：**符号名**——这正好是平台既有的
//   「按名调原语」契约（daemon 走 UMS，这里走 GetProcAddress）。
//
// 与 ServiceDaemon 的分工：
//   daemon 走文件交换协议（前端网页用），无窗口；
//   QaGui 进程内直调两个界面库，开真 Win32/DX11 窗口。
// 分开的原因：daemon 是后台服务，开窗口会绑死消息循环，且 headless 环境
// （打包验证、CI）不能起窗口。

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"QaGuiSvc.h"

#include<Windows.h>
#include<cstdio>
#include<cstring>
#include<string>
#include<vector>

using namespace Q_A;

// 注入桥必须在全局作用域声明（extern "C" 不能出现在函数内）
extern "C" int GuiUmsBridge(const char* Name, void* Dom, void* Out);

namespace {

	// ===== 原语解析表 =====
	// 每条：Map 名 → 所在 DLL → 解析后的 Map 指针
	struct Resolved {
		std::string Name;
		Map* M = nullptr;
	};
	std::vector<Resolved>& Table()
	{
		static std::vector<Resolved> T;
		return T;
	}

	HMODULE LoadFromExeDir(const char* DllName)
	{
		char ExePath[MAX_PATH];
		if (!GetModuleFileNameA(nullptr, ExePath, MAX_PATH)) return nullptr;
		std::string Dir(ExePath);
		size_t Pos = Dir.find_last_of("\\/");
		if (Pos != std::string::npos) Dir.resize(Pos);

		// 依次尝试：exe 同目录、x64\Debug、x64\Release
		// exe 在 x64\Release 时，插件 DLL 在 x64\Debug —— 相对路径是 ..\Debug\。
		const char* Sub[] = { "", "..\\Debug\\", "..\\Release\\", "..\\..\\x64\\Debug\\" };
		for (const char* S : Sub) {
			std::string P = Dir + "\\" + S + DllName;
			HMODULE M = LoadLibraryA(P.c_str());
			if (M != nullptr) return M;
		}
		// 最后试裸名（依赖 PATH）
		return LoadLibraryA(DllName);
	}

	// 从某 DLL 里按名取 Map 指针。导出名必须是**裸名**（无 C++ 修饰）。
	bool ResolveOne(HMODULE M, const char* Name)
	{
		if (M == nullptr) return false;
		void* P = (void*)GetProcAddress(M, Name);
		if (P == nullptr) return false;
		Resolved R;
		R.Name = Name;
		R.M = (Map*)P;
		Table().push_back(R);
		return true;
	}

	unsigned int ResolveAll()
	{
		static const char* ImGuiNames[] = {
			"ImGuiInit", "ImGuiDestroy", "ImGuiIsValid", "ImGuiNewFrame", "ImGuiRender",
			"ImGuiBegin", "ImGuiEnd", "ImGuiSetNextSize", "ImGuiText", "ImGuiTextFmt",
			"ImGuiButton", "ImGuiInputText", "ImGuiCheckbox", "ImGuiSliderInt",
			"ImGuiSliderFloat", "ImGuiSeparator", "ImGuiSameLine", "ImGuiIndent",
			"ImGuiTree", "ImGuiTreePop", "ImGuiFrameStats",
			// 期七十七新增控件：表格/标签页/分割器/滚动区
			"ImGuiTable", "ImGuiEndTable", "ImGuiTableNextRow", "ImGuiTableNextCol",
			"ImGuiBeginTabBar", "ImGuiEndTabBar", "ImGuiBeginTabItem", "ImGuiEndTabItem",
			"ImGuiSplitter", "ImGuiBeginChild", "ImGuiEndChild",
		};
		static const char* UiFrameNames[] = {
			"UiFrameVersion", "UiFrameIde", "UiFrameFromSpec", "UiFrameValidate",
			"UiFrameFlatten", "UiFrameFind", "UiFrameInspire", "UiFrameFromTable",
		};
		static const char* UiRenderNames[] = {
			"UiRenderVersion", "UiRenderTree", "UiRenderStatus",
			"UiRenderCommands", "UiRenderClearCmds",
		};
		unsigned int N = 0;
		HMODULE MC = LoadFromExeDir("ImGuiCore_Base.dll");
		HMODULE MF = LoadFromExeDir("UiFrame_Base.dll");
		HMODULE MR = LoadFromExeDir("UiRender_Base.dll");
		fprintf(stderr, "[GUI] dll: imgui=%p frame=%p render=%p%c",
			(void*)MC, (void*)MF, (void*)MR, 10);
		for (const char* S : ImGuiNames) if (ResolveOne(MC, S)) N++;
		for (const char* S : UiFrameNames) if (ResolveOne(MF, S)) N++;
		for (const char* S : UiRenderNames) if (ResolveOne(MR, S)) N++;
		// 渲染库的注入点
		if (MR != nullptr) {
			typedef void (*SetFn)(void*);
			SetFn F = (SetFn)GetProcAddress(MR, "QaUiRenderSetUms");
			if (F != nullptr) {
				F((void*)&GuiUmsBridge);
				fprintf(stderr, "[GUI] ums injected%c", 10);
			}
		}
		fflush(stderr);
		return N;
	}

	Map* Find(const char* Name)
	{
		for (auto& R : Table()) {
			if (R.Name == Name) return R.M;
		}
		return nullptr;
	}

	bool CallUi(const char* Name, Element& Dom, Element& Out)
	{
		Map* M = Find(Name);
		if (M == nullptr || M->MapActive == nullptr) return false;
		try { return M->MapActive(Dom, Out); }
		catch (...) { return false; }
	}

	extern "C" int GuiUmsBridge(const char* Name, void* Dom, void* Out)
	{
		if (Name == nullptr || Dom == nullptr || Out == nullptr) return 0;
		return CallUi(Name, *(Element*)Dom, *(Element*)Out) ? 1 : 0;
	}

	void PutStr(const std::string& S, Element& Out)
	{
		unsigned int Len = (unsigned int)S.size() + 1;
		Element T;
		NewUIntElementFunction(EmptyElement, T);
		GetUIntElement(T) = Len;
		ResizeElementFunction(T, Out);
		ReleaseElementFunction(EmptyElement, T);
		memcpy_s(Out.KeySpace, Out.Size, S.c_str(), Len);
	}

	void Domain1(unsigned int Handle, Element& Out)
	{
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 1;
		UIntNewElementOrderFunction(U, Out);
		ReleaseElementFunction(EmptyElement, U);
		Element H;
		NewUIntElementFunction(EmptyElement, H);
		GetUIntElement(H) = Handle;
		GetEleOrder(Out, 0) &= H;
	}

	// ===== 交互闭环：daemon 数据 → 表格树 =====
	// 这一段是「GUI 不再是静态骨架」的关键：它真的去问 daemon 要数据，
	// 再把结果变成可渲染的表格节点。
	//
	// 失败必须是可见的：daemon 没起、op 不存在、载荷形状不对，都要在界面上
	// 写清楚是哪一种——静默画个空表格会让人以为是「本来就没有数据」。
	struct DataOutcome {
		bool Ok = false;
		std::string Message;	// 成功/失败的人类可读说明
		std::string Dsv;		// 成功时的二维表
		unsigned int Rows = 0;
		unsigned int Ms = 0;
	};

	DataOutcome FetchTable(const std::string& Op, const std::string& ExchangeDir)
	{
		DataOutcome Out;
		auto R = QaGuiSvc::Call(ExchangeDir, Op, {});
		Out.Ms = R.ElapsedMs;
		if (!R.Ok) {
			Out.Message = Op + " 失败：" + (R.Err.empty() ? "daemon 未响应" : R.Err);
			return Out;
		}
		std::string Dsv = QaGuiSvc::ToDsv(R.Payload);
		if (Dsv.empty()) {
			Out.Message = Op + " 返回空表（形状不是对象数组？）";
			return Out;
		}
		unsigned int Lines = 0;
		for (char C : Dsv) if (C == '\n') Lines++;
		Out.Ok = true;
		Out.Dsv = Dsv;
		Out.Rows = Lines > 0 ? Lines - 1 : 0;
		Out.Message = Op + " 共 " + std::to_string(Out.Rows) + " 行 (" +
			std::to_string(R.ElapsedMs) + "ms)";
		return Out;
	}

	// 用「状态行 + 表格」构造一个数据页（TabItem 子树）。
	// 状态行放在表格之前而不是标题栏：表格坏了的时候状态行还在，
	// 才能看出是数据问题还是渲染问题。
	bool BuildDataPage(const std::string& Id, const std::string& Title,
		const DataOutcome& D, Element& Out)
	{
		Element Panel, Status;
		ZeroElementFunction(EmptyElement, Out);
		Element Dd, Rr;
		// 直接构造面板节点：与 UiFrame 的节点结构一致（6 固定槽）
		auto NewN = [](Element& N) {
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 6;
			UIntNewElementOrderFunction(U, N);
			ReleaseElementFunction(EmptyElement, U);
			{
				Element Z;
				NewUIntElementFunction(EmptyElement, Z);
				GetUIntElement(Z) = 0;
				UIntNewElementOrderFunction(Z, GetEleOrder(N, 3));
				UIntNewElementOrderFunction(Z, GetEleOrder(N, 4));
				ReleaseElementFunction(EmptyElement, Z);
			}
			for (int S : {1, 2}) {
				Element T;
				NewUIntElementFunction(EmptyElement, T);
				GetUIntElement(T) = 1;
				ResizeElementFunction(T, GetEleOrder(N, S));
				ReleaseElementFunction(EmptyElement, T);
				GetEleOrder(N, S).KeySpace[0] = 0;
			}
			Element K, F;
			NewUIntElementFunction(EmptyElement, K);
			GetUIntElement(K) = 1;	// Panel
			GetEleOrder(N, 0) &= K;
			NewUIntElementFunction(EmptyElement, F);
			GetUIntElement(F) = 1;	// Visible
			GetEleOrder(N, 5) &= F;
		};
		auto SetS = [](Element& N, int Slot, const std::string& S) {
			Element& T = GetEleOrder(N, Slot);
			ZeroElementFunction(EmptyElement, T);
			Element L;
			NewUIntElementFunction(EmptyElement, L);
			GetUIntElement(L) = (unsigned int)S.size() + 1;
			ResizeElementFunction(L, T);
			ReleaseElementFunction(EmptyElement, L);
			memcpy_s(T.KeySpace, T.Size, S.c_str(), S.size() + 1);
		};
		auto SetK = [](Element& N, unsigned int K) {
			Element& T = GetEleOrder(N, 0);
			ZeroElementFunction(EmptyElement, T);
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = K;
			T &= U;
		};
		auto Add = [](Element& P, Element& C) {
			Element& Ch = GetEleOrder(P, 4);
			unsigned int N = (Ch.KeySpace && Ch.Size % sizeof(Element) == 0)
				? GetEleOrderSize(Ch) : 0;
			Element Next, NU;
			NewUIntElementFunction(EmptyElement, NU);
			GetUIntElement(NU) = N + 1;
			UIntNewElementOrderFunction(NU, Next);
			ReleaseElementFunction(EmptyElement, NU);
			for (unsigned int I = 0; I < N; I++) GetEleOrder(Next, I) &= GetEleOrder(Ch, I);
			GetEleOrder(Next, N) &= C;
			ReleaseElementFunction(EmptyElement, Ch);
			Ch &= Next;
		};

		NewN(Panel);
		// TabItem(25)：一页 = 一个标签。用 Panel 会让多 op 时各窗口互相盖住，
		// 用 Tabs 才能在一个窗口里切页——这才是前端「多面板」的等价物。
		SetK(Panel, 25);
		SetS(Panel, 1, Id);
		SetS(Panel, 2, Title);

		NewN(Status);
		SetK(Status, 2);	// Text
		SetS(Status, 1, Id + ".status");
		SetS(Status, 2, D.Message);
		Add(Panel, Status);

		if (D.Ok) {
			// 交给框架库的 FromTable 造表：GUI 不重复实现表格构造
			Element TD, TR, U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 2;
			UIntNewElementOrderFunction(U, TD);
			ReleaseElementFunction(EmptyElement, U);
			SetS(TD, 0, Id + ".table");
			SetS(TD, 1, D.Dsv);
			ZeroElementFunction(EmptyElement, TR);
			if (CallUi("UiFrameFromTable", TD, TR) && TR.KeySpace != nullptr) {
				Add(Panel, TR);	// Add 接管所有权
			}
			else {
				if (TR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, TR);
			}
			ZeroElementFunction(EmptyElement, GetEleOrder(TD, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(TD, 1));
			ReleaseElementFunction(EmptyElement, TD);
		}

		ZeroElementFunction(EmptyElement, Dd);
		ZeroElementFunction(EmptyElement, Rr);
		Out &= Panel;
		return true;
	}

	// 建一个空 Root 节点。ROOT 本身不产图元，只承载子节点。
	void MakeEmptyRoot(Element& Out, const std::string& Id)
	{
		ZeroElementFunction(EmptyElement, Out);
		Element U, K, F, C;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 6;
		UIntNewElementOrderFunction(U, Out);
		ReleaseElementFunction(EmptyElement, U);
		{	// 空序：Attrs(3) 与 Children(4) 必须先建成序，否则写子槽越界
			Element Z;
			NewUIntElementFunction(EmptyElement, Z);
			GetUIntElement(Z) = 0;
			UIntNewElementOrderFunction(Z, GetEleOrder(Out, 3));
			UIntNewElementOrderFunction(Z, GetEleOrder(Out, 4));
			ReleaseElementFunction(EmptyElement, Z);
		}
		NewUIntElementFunction(EmptyElement, K);
		GetUIntElement(K) = 0;	// Root
		GetEleOrder(Out, 0) &= K;
		NewUIntElementFunction(EmptyElement, F);
		GetUIntElement(F) = 1;	// Visible
		GetEleOrder(Out, 5) &= F;
		{
			Element& T = GetEleOrder(Out, 1);
			NewUIntElementFunction(EmptyElement, C);
			GetUIntElement(C) = (unsigned int)Id.size() + 1;
			ResizeElementFunction(C, T);
			ReleaseElementFunction(EmptyElement, C);
			memcpy_s(T.KeySpace, T.Size, Id.c_str(), Id.size() + 1);
			Element& T2 = GetEleOrder(Out, 2);
			NewUIntElementFunction(EmptyElement, C);
			GetUIntElement(C) = (unsigned int)Id.size() + 1;
			ResizeElementFunction(C, T2);
			ReleaseElementFunction(EmptyElement, C);
			memcpy_s(T2.KeySpace, T2.Size, Id.c_str(), Id.size() + 1);
		}
	}

	// 把子节点挂到 Root 的 Children 末尾（接管所有权）。
	void AppendToRoot(Element& Root, Element& Child)
	{
		if (Root.KeySpace == nullptr || Child.KeySpace == nullptr) return;
		Element& Ch = GetEleOrder(Root, 4);
		unsigned int N = (Ch.KeySpace && Ch.Size % sizeof(Element) == 0)
			? GetEleOrderSize(Ch) : 0;
		Element Next, NU;
		NewUIntElementFunction(EmptyElement, NU);
		GetUIntElement(NU) = N + 1;
		UIntNewElementOrderFunction(NU, Next);
		ReleaseElementFunction(EmptyElement, NU);
		// 逐项 &= 移交所有权：用 |= 只是视图，局部 Next 出作用域会
		// delete[] 掉同一块缓冲 → 悬垂（本仓库反复踩到的坑）。
		for (unsigned int I = 0; I < N; I++) GetEleOrder(Next, I) &= GetEleOrder(Ch, I);
		GetEleOrder(Next, N) &= Child;
		ReleaseElementFunction(EmptyElement, Ch);
		Ch &= Next;
	}

	// ===== 节点构造小工具 =====
	// 与 UiFrame 的 6 固定槽（Kind/Id/Title/Attrs/Children/Flags）一致。
	// 这里不 include UiFrame 的头，是因为该头带 E_S_M 全套依赖；
	// 槽位编号是跨库契约的一部分，重复声明比拉一整个依赖树更省。
	void MakeContainer(Element& Out, unsigned int Kind, const std::string& Id,
		const std::string& Title)
	{
		ZeroElementFunction(EmptyElement, Out);
		Element U, K, F, C;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 6;
		UIntNewElementOrderFunction(U, Out);
		ReleaseElementFunction(EmptyElement, U);
		{
			Element Z;
			NewUIntElementFunction(EmptyElement, Z);
			GetUIntElement(Z) = 0;
			UIntNewElementOrderFunction(Z, GetEleOrder(Out, 3));
			UIntNewElementOrderFunction(Z, GetEleOrder(Out, 4));
			ReleaseElementFunction(EmptyElement, Z);
		}
		NewUIntElementFunction(EmptyElement, K);
		GetUIntElement(K) = Kind;
		GetEleOrder(Out, 0) &= K;
		NewUIntElementFunction(EmptyElement, F);
		GetUIntElement(F) = 1;
		GetEleOrder(Out, 5) &= F;
		auto SetS = [](Element& N, int Slot, const std::string& S) {
			Element& T = GetEleOrder(N, Slot);
			ZeroElementFunction(EmptyElement, T);
			Element L;
			NewUIntElementFunction(EmptyElement, L);
			GetUIntElement(L) = (unsigned int)S.size() + 1;
			ResizeElementFunction(L, T);
			ReleaseElementFunction(EmptyElement, L);
			memcpy_s(T.KeySpace, T.Size, S.c_str(), S.size() + 1);
		};
		SetS(Out, 1, Id);
		SetS(Out, 2, Title.empty() ? Id : Title);
	}

	void SetNodeKindOf(Element& N, unsigned int Kind)
	{
		Element& T = GetEleOrder(N, 0);
		ZeroElementFunction(EmptyElement, T);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = Kind;
		T &= U;
	}

	// 追加子节点（接管所有权）。
	// 必须逐项 &=：用 |= 只是视图，局部 Next 出作用域会 delete[] 掉
	// 同一块缓冲 → 悬垂（本仓库反复踩到的坑）。
	void AppendChildNode(Element& Parent, Element& Child)
	{
		if (Parent.KeySpace == nullptr || Child.KeySpace == nullptr) return;
		Element& Ch = GetEleOrder(Parent, 4);
		unsigned int N = (Ch.KeySpace && Ch.Size % sizeof(Element) == 0)
			? GetEleOrderSize(Ch) : 0;
		Element Next, NU;
		NewUIntElementFunction(EmptyElement, NU);
		GetUIntElement(NU) = N + 1;
		UIntNewElementOrderFunction(NU, Next);
		ReleaseElementFunction(EmptyElement, NU);
		for (unsigned int I = 0; I < N; I++) GetEleOrder(Next, I) &= GetEleOrder(Ch, I);
		GetEleOrder(Next, N) &= Child;
		ReleaseElementFunction(EmptyElement, Ch);
		Ch &= Next;
	}

	// ImGuiInit 域：{width, height, title, windowFlag}
	unsigned int InitGui(unsigned int W, unsigned int H, const char* Title)
	{
		Element D, R, U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 4;
		UIntNewElementOrderFunction(U, D);
		ReleaseElementFunction(EmptyElement, U);
		auto PU = [&](unsigned int Idx, unsigned int V) {
			Element N;
			NewUIntElementFunction(EmptyElement, N);
			GetUIntElement(N) = V;
			GetEleOrder(D, Idx) &= N;
		};
		PU(0, W);
		PU(1, H);
		PutStr(Title, GetEleOrder(D, 2));
		PU(3, 1);	// 启用真窗口（失败时 ImGuiCore 自动回退 headless）
		ZeroElementFunction(EmptyElement, R);
		CallUi("ImGuiInit", D, R);
		unsigned int Ctx = 0;
		if (R.KeySpace != nullptr && R.Size == sizeof(unsigned int))
			Ctx = GetUIntElement(R);
		if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
		ZeroElementFunction(EmptyElement, GetEleOrder(D, 2));
		ReleaseElementFunction(EmptyElement, D);
		return Ctx;
	}
}

int main(int argc, char** argv)
{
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

	bool Headless = false;
	std::string SpecFile;
	std::vector<std::string> OpList;
	std::string ExchangeDir = "..\\..\\KRS\\Service_Exchange";
	for (int I = 1; I < argc; I++) {
		std::string A(argv[I]);
		if (A == "--headless") Headless = true;
		if (A == "--spec" && I + 1 < argc) SpecFile = argv[++I];
		if (A == "--op" && I + 1 < argc) OpList.push_back(argv[++I]);
		if (A == "--exchange" && I + 1 < argc) ExchangeDir = argv[++I];
	}

	printf("QaGui: 界面宿主启动%s\n", Headless ? "（headless）" : "");
	fflush(stdout);

	// 解析全部原语。少一条就说明 DLL 缺失或导出名被修饰。
	unsigned int Resolved = ResolveAll();
	printf("QaGui: resolved %u primitives\n", Resolved);
	fflush(stdout);
	if (Find("ImGuiInit") == nullptr || Find("UiFrameIde") == nullptr ||
		Find("UiRenderTree") == nullptr) {
		printf("QaGui: 缺少必要原语（检查 DLL 是否在 exe 同目录 / x64\\Debug）\n");
		fflush(stdout);
		return 1;
	}

	unsigned int Ctx = InitGui(1280, 800, "Q_A 图形界面");
	printf("QaGui: imgui ctx=%u\n", Ctx);
	fflush(stdout);
	if (Ctx == 0) return 1;

	// 建界面树：有 --spec 就从 DSL 文件构造，否则用内置 IDE 框架
	Element Tree;
	ZeroElementFunction(EmptyElement, Tree);
	{
		Element R, D;
		ZeroElementFunction(EmptyElement, R);
		ZeroElementFunction(EmptyElement, D);
		bool Ok = false;
		if (!SpecFile.empty()) {
			FILE* F = nullptr;
			fopen_s(&F, SpecFile.c_str(), "rb");
			if (F != nullptr) {
				std::string Text;
				char Buf[4096];
				size_t N;
				while ((N = fread(Buf, 1, sizeof(Buf), F)) > 0) Text.append(Buf, N);
				fclose(F);
				Element SD, U;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = 1;
				UIntNewElementOrderFunction(U, SD);
				ReleaseElementFunction(EmptyElement, U);
				PutStr(Text, GetEleOrder(SD, 0));
				CallUi("UiFrameFromSpec", SD, R);
				Ok = (R.KeySpace != nullptr);
				ZeroElementFunction(EmptyElement, GetEleOrder(SD, 0));
				ReleaseElementFunction(EmptyElement, SD);
			}
		}
		else {
			CallUi("UiFrameIde", D, R);
			Ok = (R.KeySpace != nullptr);
		}
		printf("QaGui: tree %s\n", Ok ? "built" : "FAILED");
		fflush(stdout);
		Tree |= R;
		if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
		ReleaseElementFunction(EmptyElement, D);
	}

	// ===== 交互闭环：把 daemon 的真实数据接进界面 =====
	// 有 --op 时只画数据面板（聚焦单个面板，便于验收）；
	// 否则在 IDE 骨架之外再挂一个「知识库」数据面板。
	//
	// 不做自动刷新：只查一次。定时重查必须把协议调用放到渲染之外的
	// 另一条线程——否则一次 daemon 卡顿就把窗口冻住。那是下一轮的事，
	// 这里不当成已做好。
	// 只有显式给了 --op 才查数据。默认仍画 IDE 骨架：
	// 不请自去连 daemon 会让「只想看框架」的场合依赖 daemon 存活，
	// 也让启动慢一拍（每次至少一次文件往返）。
	if (Tree.KeySpace != nullptr && !OpList.empty()) {
		std::vector<std::string> Ops = OpList;

		// 多个 op 各画一个标签页，统一装进一个 Tabs 栏。
		// 只留最后一个会让 --op A --op B 看起来像「A 没执行」——这不是省事，
		// 是把「哪个 op 没数据」这个信息丢掉。
		// 单 op 也走 Tabs：这样界面结构恒定为「一个窗口 + 一栏标签」，
		// 多 op 时不需要换布局，切换 op 的数目不会改变视觉层次。
		Element RootOut;
		ZeroElementFunction(EmptyElement, RootOut);
		MakeEmptyRoot(RootOut, "datapanel");

		Element Tabs;
		ZeroElementFunction(EmptyElement, Tabs);
		MakeContainer(Tabs, 21 /*Tabs*/, "tabs", "数据");

		// 先把所有页挂进 Tabs，最后才把 Tabs 挂进 Root。
		// 顺序反了会全丢：AppendToRoot 是「移动」语义（Ch &= Next 后
		// Tabs 自身变空），移走之后再往 Tabs 里加页什么也加不进去。
		unsigned int Pages = 0;
		for (const auto& Op : Ops) {
			DataOutcome Dt = FetchTable(Op, ExchangeDir);
			printf("QaGui: %s\n", Dt.Message.c_str());
			fflush(stdout);

			Element Page;
			ZeroElementFunction(EmptyElement, Page);
			BuildDataPage(Op, Op, Dt, Page);
			if (Page.KeySpace != nullptr) {
				AppendChildNode(Tabs, Page);
				Pages++;
			}
		}
		if (Pages > 0) AppendToRoot(RootOut, Tabs);
		else if (Tabs.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Tabs);
		// 没有一页建成时不换成空 Tabs——留着 IDE 骨架比给个空壳更有信息
		if (Pages > 0) {
			ReleaseElementFunction(EmptyElement, Tree);
			Tree &= RootOut;
		}
		else if (RootOut.KeySpace != nullptr) {
			ReleaseElementFunction(EmptyElement, RootOut);
		}
	}
	if (Tree.KeySpace == nullptr) {
		Element D2, R2;
		ZeroElementFunction(EmptyElement, D2);
		ZeroElementFunction(EmptyElement, R2);
		CallUi("ImGuiDestroy", D2, R2);
		if (R2.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R2);
		ReleaseElementFunction(EmptyElement, D2);
		return 1;
	}

	// 主循环：NewFrame → 渲染树 → Render
	// headless 跑固定帧数（供 CI/打包验证）；否则由后端窗口决定何时退出。
	const unsigned int Frames = Headless ? 5u : 0u;
	unsigned int N = 0;
	for (;;) {
		{
			Element D, R;
			Domain1(Ctx, D);
			ZeroElementFunction(EmptyElement, R);
			bool Ok = CallUi("ImGuiNewFrame", D, R);
			bool Alive = Ok && R.KeySpace != nullptr && R.Size > 0 && GetBoolElement(R);
			if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			ReleaseElementFunction(EmptyElement, D);
			if (!Alive) break;	// 窗口关闭 / headless 帧尽
		}
		{
			Element D, R, U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 2;
			UIntNewElementOrderFunction(U, D);
			ReleaseElementFunction(EmptyElement, U);
			{
				Element H;
				NewUIntElementFunction(EmptyElement, H);
				GetUIntElement(H) = Ctx;
				GetEleOrder(D, 0) &= H;
			}
			GetEleOrder(D, 1) |= Tree;
			ZeroElementFunction(EmptyElement, R);
			CallUi("UiRenderTree", D, R);
			unsigned int Drawn = 0, Skipped = 0;
			if (R.KeySpace != nullptr && GetEleOrderSize(R) >= 2) {
				Element& A = GetEleOrder(R, 0);
				if (A.KeySpace && A.Size >= 4) Drawn = GetUIntElement(A);
				Element& B = GetEleOrder(R, 1);
				if (B.KeySpace && B.Size >= 4) Skipped = GetUIntElement(B);
			}
			if (Headless || N == 0) {
				printf("QaGui: frame %u drawn=%u skipped=%u\n", N, Drawn, Skipped);
				fflush(stdout);
			}
			if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 1));
			ReleaseElementFunction(EmptyElement, D);
		}
		{
			Element D, R;
			Domain1(Ctx, D);
			ZeroElementFunction(EmptyElement, R);
			CallUi("ImGuiRender", D, R);
			if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			ReleaseElementFunction(EmptyElement, D);
		}
		N++;
		if (Headless && N >= Frames) break;
	}

	// 命令队列：GUI 侧的业务派发点（按钮点击的 cmd 在此取出）
	{
		Element D, R;
		ZeroElementFunction(EmptyElement, D);
		ZeroElementFunction(EmptyElement, R);
		CallUi("UiRenderCommands", D, R);
		unsigned int CN = GetEleOrderSize(R);
		printf("QaGui: frames=%u cmds=%u\n", N, CN);
		for (unsigned int I = 0; I < CN && I < 20; I++) {
			Element& E = GetEleOrder(R, I);
			if (E.KeySpace != nullptr && E.Size > 0)
				printf("  cmd: %.*s\n", (int)(E.Size - 1), E.KeySpace);
		}
		fflush(stdout);
		if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
		ReleaseElementFunction(EmptyElement, D);
	}

	{
		Element D, R;
		ZeroElementFunction(EmptyElement, D);
		ZeroElementFunction(EmptyElement, R);
		CallUi("ImGuiDestroy", D, R);
		if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
		ReleaseElementFunction(EmptyElement, D);
	}
	ReleaseElementFunction(EmptyElement, Tree);
	return 0;
}