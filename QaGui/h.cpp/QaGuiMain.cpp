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
#include"QaGuiApp.h"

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
			"ImGuiItemRect", "ImGuiInjectClick", "ImGuiInjectRelease",
		};
		static const char* UiFrameNames[] = {
			"UiFrameVersion", "UiFrameIde", "UiFrameFromSpec", "UiFrameValidate",
			"UiFrameFlatten", "UiFrameFind", "UiFrameInspire", "UiFrameFromTable",
		};
		static const char* UiRenderNames[] = {
			"UiRenderVersion", "UiRenderTree", "UiRenderStatus",
			"UiRenderCommands", "UiRenderClearCmds", "UiRenderItemRect",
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
		std::string LinkSpec;	// 可点击列声明（列名:命令前缀），空=全表只读
		unsigned int Rows = 0;
		unsigned int Ms = 0;
	};

	DataOutcome FetchTable(const std::string& Op, const std::string& ExchangeDir,
		const std::vector<QaGuiSvc::Node>& Params = {})
	{
		DataOutcome Out;
		auto R = QaGuiSvc::Call(ExchangeDir, Op, Params);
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
			// 交给框架库的 FromTable 造表：GUI 不重复实现表格构造。
			// 第三槽是「可点击列声明」——漏传它，表格就退化成全只读，
			// 界面上看不出任何异常（照样画得很好），只是点了没反应。
			Element TD, TR, U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 3;
			UIntNewElementOrderFunction(U, TD);
			ReleaseElementFunction(EmptyElement, U);
			SetS(TD, 0, Id + ".table");
			SetS(TD, 1, D.Dsv);
			SetS(TD, 2, D.LinkSpec);
			ZeroElementFunction(EmptyElement, TR);
			if (CallUi("UiFrameFromTable", TD, TR) && TR.KeySpace != nullptr) {
				Add(Panel, TR);	// Add 接管所有权
			}
			else {
				if (TR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, TR);
			}
			for (int S = 0; S < 3; S++) ZeroElementFunction(EmptyElement, GetEleOrder(TD, S));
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
	// --link：预置一条联动命令（与鼠标点击产生的命令同形）。
	// 存在的意义是让 headless 验收能精确指定「点了哪一行」，
	// 不依赖鼠标坐标——坐标随字体/边距/DPI 变化，
	// 拿坐标写验收等于写一个每天都会坏的测试。
	std::vector<std::string> LinkCmds;
	// --click X,Y：在指定坐标注入一次真实鼠标点击（按下 + 松开跨帧）。
	// 与 --link 的区别：--link 直接给命令（等价于「逻辑上点了」），
	// --click 走完整的输入路径（命中测试 + 按钮判定）。
	// 两者都要有：--link 验业务链，--click 验「按钮真的可点」。
	// 坐标会随字体/DPI 变化，所以 --click 只用于人工/本机验收，
	// 自动化断言仍以 --link 为主。
	std::string ClickAt;
	// --click-id <控件Id>：先渲染一帧查出该控件的屏幕矩形，再点其中心。
	// 比 --click X,Y 稳：坐标由布局算出，换字体/DPI 也不会点偏。
	std::string ClickId;
	std::string ExchangeDir = "..\\..\\KRS\\Service_Exchange";
	for (int I = 1; I < argc; I++) {
		std::string A(argv[I]);
		if (A == "--headless") Headless = true;
		if (A == "--spec" && I + 1 < argc) SpecFile = argv[++I];
		if (A == "--op" && I + 1 < argc) OpList.push_back(argv[++I]);
		if (A == "--exchange" && I + 1 < argc) ExchangeDir = argv[++I];
		if (A == "--link" && I + 1 < argc) LinkCmds.push_back(argv[++I]);
		if (A == "--click" && I + 1 < argc) ClickAt = argv[++I];
		if (A == "--click-id" && I + 1 < argc) ClickId = argv[++I];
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
	// 设计：State 是纯数据，BuildTree(State) 每次从头建一棵新树。
	// 点击命令只改 State，下一帧重建——这样任意次点击都能自然生效，
	// 不必在帧内就地改 Element 树（Element 是移动语义，
	// 就地改错一步就整棵悬垂，本仓库反复踩过）。
	//
	// 只有显式给了 --op 才查数据。默认仍画 IDE 骨架：
	// 不请自去连 daemon 会让「只想看框架」的场合依赖 daemon 存活，
	// 也让启动慢一拍（每次至少一次文件往返）。
	QaGuiApp::State AppState;
	bool DataMode = false;
	if (!OpList.empty()) {
		DataMode = true;
		for (const auto& Op : OpList) {
			QaGuiApp::PageReq R;
			R.Op = Op;
			R.Id = Op;
			R.Title = Op;
			// kbase.list 的 name 列可点：点了打开该库的对象列表。
			// 其他 op 不设 LinkSpec（全表只读）——多数 op 没有「点开」语义，
			// 硬给个可点列只会让人点了没反应。
			if (Op == "kbase.list") R.LinkSpec = "name:kb.open:";
			AppState.Pages.push_back(R);
		}
		// 先把 kbase.list 查一次，建立 名字→context 索引供联动回查。
		// 回查一次是一次文件往返，换来 cmd 里带可读名字而不是裸数字。
		for (const auto& P : AppState.Pages) {
			if (P.Op != "kbase.list") continue;
			DataOutcome Dt = FetchTable(P.Op, ExchangeDir, P.Params);
			if (Dt.Ok) AppState.KbIndex = QaGuiApp::ParseKbIndex(Dt.Dsv);
			break;
		}
		// 预置的 --link 命令：与鼠标点击走同一个 ApplyCommand
		for (const auto& Cmd : LinkCmds) {
			if (!QaGuiApp::ApplyCommand(AppState, Cmd)) {
				printf("QaGui: 预置命令未生效：%s\n", Cmd.c_str());
				fflush(stdout);
			}
		}
	}

	// 建树：以 State 为唯一输入。每次调用产出一棵全新树，
	// 调用方负责释放旧树。返回 false 表示一页都没建成（保留 IDE 骨架）。
	auto BuildTree = [&](Element& Out) -> bool {
		if (!DataMode || AppState.Pages.empty()) return false;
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
		for (const auto& Req : AppState.Pages) {
			DataOutcome Dt = FetchTable(Req.Op, ExchangeDir, Req.Params);
			printf("QaGui: %s\n", Dt.Message.c_str());
			fflush(stdout);
			// 联动页的取数结果里没有 LinkSpec（对象列表里没有可点列）
			if (!Req.LinkSpec.empty()) Dt.LinkSpec = Req.LinkSpec;
			Element Page;
			ZeroElementFunction(EmptyElement, Page);
			BuildDataPage(Req.Id, Req.Title, Dt, Page);
			if (Page.KeySpace != nullptr) {
				AppendChildNode(Tabs, Page);
				Pages++;
			}
		}
		if (Pages == 0) {
			if (Tabs.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Tabs);
			ReleaseElementFunction(EmptyElement, RootOut);
			return false;
		}
		// Tabs 必须包在 Panel 里。没有 Panel 就没有 ImGui 窗口，
		// 控件无处可画、鼠标命中测试也没有窗口可落在——实测表现为
		// 「表格能画出来（drawn 正常）但点不动」，因为 ImGui 的
		// BeginTabBar 之外没有 Begin/Begin 的窗口栈。
		Element Panel;
		ZeroElementFunction(EmptyElement, Panel);
		MakeContainer(Panel, 1 /*Panel*/, "data.panel", "Q_A 数据");
		AppendChildNode(Panel, Tabs);
		AppendToRoot(RootOut, Panel);
		Out &= RootOut;	// 移交
		return true;
	};

	if (DataMode) {
		Element NewTree;
		ZeroElementFunction(EmptyElement, NewTree);
		if (BuildTree(NewTree)) {
			ReleaseElementFunction(EmptyElement, Tree);
			Tree &= NewTree;
		}
		else if (NewTree.KeySpace != nullptr) {
			// 一页都没建成：留着 IDE 骨架比给个空壳更有信息
			ReleaseElementFunction(EmptyElement, NewTree);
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
	const unsigned int Frames = Headless ? (ClickAt.empty() && ClickId.empty() ? 5u : 10u) : 0u;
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

		// 注入点击：ImGui 的「点击」= 上一帧按下 + 本帧松开，
		// 所以一次完整点击必须跨两帧，且要在 NewFrame 之后、控件调用之前注入。
		//
		// --click-id 需要先有一帧的渲染来采集控件矩形（CaptureRect 在渲染时
		// 记下 GetItemRectMin/Max），所以时序是：
		//   帧0：渲染（采集矩形）
		//   帧1：NewFrame 之前查矩形 + 入队按下 → 本帧分派按下
		//   帧2：NewFrame 之前入队松开 → 本帧分派「上帧按下、本帧松开」= 点击
		// 关键：事件必须在 NewFrame **之前**入队。AddMouseButtonEvent 只是
		// 排队，真正分派发生在下一次 NewFrame；在 NewFrame 之后注入的
		// 事件要等到下一帧才生效，那样「按下」与「松开」会挤进同一次分派
		// 并被 FindLatestInputEvent 去重，永远判不成点击。
		// 跨帧保持：坐标在帧1 算出，帧2 还要用。
		// 用 static 而不是每帧重算，是因为矩形只在帧0 采集过，
		// 帧1 之后控件可能已经因重建而移位——重算会点到别的地方。
		static double InjectX = 0, InjectY = 0;
		static bool HaveInject = false;
		if (!ClickAt.empty()) {
			if (sscanf_s(ClickAt.c_str(), "%lf,%lf", &InjectX, &InjectY) == 2) HaveInject = true;
		}
		if (!ClickId.empty() && N == 1) {
			// 查控件矩形：Domain = {控件 Id}
			Element QD, QR;
			ZeroElementFunction(EmptyElement, QD);
			ZeroElementFunction(EmptyElement, QR);
			{
				Element X;
				NewUIntElementFunction(EmptyElement, X);
				GetUIntElement(X) = 1;
				UIntNewElementOrderFunction(X, QD);
				ReleaseElementFunction(EmptyElement, X);
			}
			PutStr(ClickId, GetEleOrder(QD, 0));
			if (CallUi("UiRenderItemRect", QD, QR) && QR.KeySpace != nullptr &&
				GetEleOrderSize(QR) >= 5) {
				Element& F = GetEleOrder(QR, 0);
				bool Found = (F.KeySpace && F.Size > 0 && GetBoolElement(F));
				double V[4] = { 0, 0, 0, 0 };
				for (int I = 0; I < 4; I++) {
					Element& E2 = GetEleOrder(QR, I + 1);
					if (E2.KeySpace && E2.Size == sizeof(double)) memcpy(&V[I], E2.KeySpace, sizeof(double));
				}
				if (Found) {
					InjectX = (V[0] + V[2]) * 0.5;
					InjectY = (V[1] + V[3]) * 0.5;
					HaveInject = true;
					printf("QaGui: 控件 %s 矩形 (%.1f,%.1f)-(%.1f,%.1f) 中心 (%.1f,%.1f)\n",
						ClickId.c_str(), V[0], V[1], V[2], V[3], InjectX, InjectY);
				}
				else {
					printf("QaGui: 找不到控件 %s 的矩形（Id 写错？或该控件这一帧没画）\n",
						ClickId.c_str());
				}
				fflush(stdout);
			}
			ZeroElementFunction(EmptyElement, GetEleOrder(QD, 0));
			ReleaseElementFunction(EmptyElement, QD);
			if (QR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, QR);
		}
		// 三帧时序：ImGui 的 HoveredId 是**上一帧**鼠标位置算出来的。
		// 只做「移动+按下」两帧时，按下那一帧 HoveredId 还指向上帧位置
		// （不在按钮上），ButtonBehavior 判定 hovered=false，点击丢失。
		// 所以必须：帧1 只移动 → 帧2 按下（此时 HoveredId 已是按钮）→ 帧3 松开。
		// 这就是 AGENTS.md 记的「位置对但没按下」，本轮又踩了一次。
		if (HaveInject && N >= 1 && N <= 4) {
			Element D, R, U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 3;
			UIntNewElementOrderFunction(U, D);
			ReleaseElementFunction(EmptyElement, U);
			{
				Element H;
				NewUIntElementFunction(EmptyElement, H);
				GetUIntElement(H) = Ctx;
				GetEleOrder(D, 0) &= H;
			}
			auto PD = [&](unsigned int Idx, double V) {
				Element X;
				NewUIntElementFunction(EmptyElement, X);
				GetUIntElement(X) = (unsigned int)sizeof(double);
				ResizeElementFunction(X, GetEleOrder(D, Idx));
				ReleaseElementFunction(EmptyElement, X);
				memcpy_s(GetEleOrder(D, Idx).KeySpace, sizeof(double), &V, sizeof(double));
			};
			PD(1, InjectX);
			PD(2, InjectY);
			ZeroElementFunction(EmptyElement, R);
			if (N == 1) {
				// 帧1：只移动鼠标，不按下。
				// ImGui 的 HoveredId 是用**上一帧**的 MousePos 算出来的，
				// 所以必须让位置先稳定一帧，下一帧按下时 hovered 才为真。
				// 直接「移动+按下」同帧注入，按下那一帧 hovered 仍指向前一位置，
				// ButtonBehavior 判 hovered=false，点击丢失——这就是
				// AGENTS.md 里记的「位置对但没按下」。
				Element MD, MR, MU;
				NewUIntElementFunction(EmptyElement, MU);
				GetUIntElement(MU) = 4;
				UIntNewElementOrderFunction(MU, MD);
				ReleaseElementFunction(EmptyElement, MU);
				{
					Element H;
					NewUIntElementFunction(EmptyElement, H);
					GetUIntElement(H) = Ctx;
					GetEleOrder(MD, 0) &= H;
				}
				{
					double V[2] = { InjectX, InjectY };
					for (int I = 0; I < 2; I++) {
						Element X;
						NewUIntElementFunction(EmptyElement, X);
						GetUIntElement(X) = (unsigned int)sizeof(double);
						ResizeElementFunction(X, GetEleOrder(MD, I + 1));
						ReleaseElementFunction(EmptyElement, X);
						memcpy_s(GetEleOrder(MD, I + 1).KeySpace, sizeof(double),
							&V[I], sizeof(double));
					}
				}
				{
					Element X;
					NewUIntElementFunction(EmptyElement, X);
					GetUIntElement(X) = 0;
					GetEleOrder(MD, 3) &= X;
				}
				ZeroElementFunction(EmptyElement, MR);
				CallUi("ImGuiInjectMouse", MD, MR);
				printf("QaGui: 注入移动 (%.1f,%.1f)\n", InjectX, InjectY);
				if (MR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, MR);
				ZeroElementFunction(EmptyElement, GetEleOrder(MD, 1));
				ZeroElementFunction(EmptyElement, GetEleOrder(MD, 2));
				ReleaseElementFunction(EmptyElement, MD);
			}
			else if (N == 2) {
				CallUi("ImGuiInjectClick", D, R);
				printf("QaGui: 注入按下 (%.1f,%.1f)\n", InjectX, InjectY);
			}
			else if (N == 3) {
				CallUi("ImGuiInjectRelease", D, R);
				printf("QaGui: 注入松开 (%.1f,%.1f)\n", InjectX, InjectY);
			}
			// N==4：不再注入。让这一帧的 NewFrame 分派「上帧按下、本帧松开」，
			// 并在 RenderTree 里判定为点击。事件在 NewFrame 分派，
			// 判定发生在分派之后的控件调用里，所以必须多留一帧。
			fflush(stdout);
			if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 1));
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 2));
			ReleaseElementFunction(EmptyElement, D);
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

		// ===== 帧内命令处理：点击 → 改状态 → 重建树 =====
		// 必须在 Render 之后：ImGui 不允许帧中改窗口栈，
		// 而重建树会改变窗口结构。顺序固定为
		//   NewFrame → RenderTree → Render → 取命令 → 改状态 → 重建 → 下一帧
		// 在循环结束后才取命令的话，点击永远影响不了这一轮的画面，
		// 用户看到的是「点了一直没反应，退出时才打印」。
		if (DataMode) {
			Element CD, CR;
			ZeroElementFunction(EmptyElement, CD);
			ZeroElementFunction(EmptyElement, CR);
			CallUi("UiRenderCommands", CD, CR);
			unsigned int CN = GetEleOrderSize(CR);
			bool Changed = false;
			for (unsigned int I = 0; I < CN; I++) {
				Element& E = GetEleOrder(CR, I);
				if (E.KeySpace == nullptr || E.Size == 0) continue;
				std::string Cmd(E.KeySpace, E.Size - 1);
				printf("QaGui: 点击产生命令 %s\n", Cmd.c_str());
				fflush(stdout);
				if (QaGuiApp::ApplyCommand(AppState, Cmd)) Changed = true;
			}
			if (CN > 0) {
				Element ZD, ZR;
				ZeroElementFunction(EmptyElement, ZD);
				ZeroElementFunction(EmptyElement, ZR);
				CallUi("UiRenderClearCmds", ZD, ZR);
				if (ZR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, ZR);
				ReleaseElementFunction(EmptyElement, ZD);
			}
			if (CR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, CR);
			ReleaseElementFunction(EmptyElement, CD);

			if (Changed) {
				Element NewTree;
				ZeroElementFunction(EmptyElement, NewTree);
				if (BuildTree(NewTree)) {
					ReleaseElementFunction(EmptyElement, Tree);
					Tree &= NewTree;
					printf("QaGui: 树已按新状态重建\n");
					fflush(stdout);
				}
				else if (NewTree.KeySpace != nullptr) {
					ReleaseElementFunction(EmptyElement, NewTree);
				}
			}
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