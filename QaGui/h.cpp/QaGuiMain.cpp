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







#include"QaGuiTheme.h"















#include<Windows.h>







#include<cstdio>







#include<cstring>







#include<string>







#include<vector>

#include<map>

#include<set>

#include<algorithm>

#include<cmath>















using namespace Q_A;
// delegate 头用到 Element/GetEleOrder 等 Q_A 名字（宏展开里是裸 Element），
// 必须在 using namespace Q_A 之后 include。
#include"QaGuiDelegate.h"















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







			"ImGuiItemRect", "ImGuiInjectClick", "ImGuiInjectRelease", "ImGuiInjectWheel",







			"ImGuiSetStyleColor", "ImGuiSetStyleVar",

			"ImGuiTextSized", "ImGuiTextWrapped", "ImGuiSelectable",

			"ImGuiDummy", "ImGuiSeparatorText",
			"ImGuiDrawLayer", "ImGuiDrawLine", "ImGuiDrawCircle", "ImGuiDrawText",
			"ImGuiDrawTriangle",
			"ImGuiCanvasInput",
			"ImGuiInputTextMultiline",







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















	// 追加 key=value 属性（Attrs = Order of Order{Key,Value}）。







	// 与 UiFrame 的 AddAttr 同构：逐项 &= 移交所有权，







	// 用 |= 会让局部对象析构时 delete[] 掉同一块缓冲 → 悬垂。







	void AddNodeAttr(Element& N, const std::string& Key, const std::string& Val)







	{







		if (N.KeySpace == nullptr) return;







		Element& Attrs = GetEleOrder(N, 3);







		unsigned int AN = (Attrs.KeySpace && Attrs.Size % sizeof(Element) == 0)







			? GetEleOrderSize(Attrs) : 0;







		Element Next, NU;







		NewUIntElementFunction(EmptyElement, NU);







		GetUIntElement(NU) = AN + 1;







		UIntNewElementOrderFunction(NU, Next);







		ReleaseElementFunction(EmptyElement, NU);







		for (unsigned int I = 0; I < AN; I++) GetEleOrder(Next, I) &= GetEleOrder(Attrs, I);







		{







			Element Pair, U;







			NewUIntElementFunction(EmptyElement, U);







			GetUIntElement(U) = 2;







			UIntNewElementOrderFunction(U, Pair);







			ReleaseElementFunction(EmptyElement, U);







			auto SetS = [](Element& E, const std::string& S) {







				ZeroElementFunction(EmptyElement, E);







				Element L;







				NewUIntElementFunction(EmptyElement, L);







				GetUIntElement(L) = (unsigned int)S.size() + 1;







				ResizeElementFunction(L, E);







				ReleaseElementFunction(EmptyElement, L);







				memcpy_s(E.KeySpace, E.Size, S.c_str(), S.size() + 1);







			};







			SetS(GetEleOrder(Pair, 0), Key);







			SetS(GetEleOrder(Pair, 1), Val);







			GetEleOrder(Next, AN) &= Pair;







		}







		ReleaseElementFunction(EmptyElement, Attrs);







		Attrs &= Next;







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















	// 把前端视觉应用到 ImGui 上下文。







	// 必须在 CreateContext 之后、第一帧 NewFrame 之前调用：







	// ImGui 的样式在渲染时读取，建上下文之前的设置会被默认样式覆盖。







	int ApplyFrontendTheme(unsigned int Ctx)







	{







		unsigned int N = 0;







		const auto* Cs = QaGuiTheme::Colors(N);







		int ColorOk = 0, ColorBad = 0;







		for (unsigned int I = 0; I < N; I++) {







			Element D, R, U;







			NewUIntElementFunction(EmptyElement, U);







			GetUIntElement(U) = 3;







			UIntNewElementOrderFunction(U, D);







			ReleaseElementFunction(EmptyElement, U);







			auto PU = [&](unsigned int Idx, unsigned int V) {







				Element X;







				NewUIntElementFunction(EmptyElement, X);







				GetUIntElement(X) = V;







				GetEleOrder(D, Idx) &= X;







			};







			PU(0, Ctx);







			PU(1, Cs[I].Slot);







			PU(2, Cs[I].Argb);







			ZeroElementFunction(EmptyElement, R);







			bool Ok = CallUi("ImGuiSetStyleColor", D, R);







			bool Applied = Ok && R.KeySpace != nullptr && R.Size > 0 && GetBoolElement(R);







			if (Applied) ColorOk++; else ColorBad++;







			if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);







			ReleaseElementFunction(EmptyElement, D);







		}















		unsigned int M = 0;







		const auto* Vs = QaGuiTheme::Vars(M);







		int VarOk = 0, VarBad = 0;







		for (unsigned int I = 0; I < M; I++) {







			Element D, R, U;







			NewUIntElementFunction(EmptyElement, U);







			GetUIntElement(U) = 3;







			UIntNewElementOrderFunction(U, D);







			ReleaseElementFunction(EmptyElement, U);







			{







				Element X;







				NewUIntElementFunction(EmptyElement, X);







				GetUIntElement(X) = Ctx;







				GetEleOrder(D, 0) &= X;







				NewUIntElementFunction(EmptyElement, X);







				GetUIntElement(X) = Vs[I].Code;







				GetEleOrder(D, 1) &= X;







				// 槽 2 是 Double：Resize 到 8 字节再 memcpy







				NewUIntElementFunction(EmptyElement, X);







				GetUIntElement(X) = (unsigned int)sizeof(double);







				ResizeElementFunction(X, GetEleOrder(D, 2));







				ReleaseElementFunction(EmptyElement, X);







				double V = Vs[I].Value;







				memcpy_s(GetEleOrder(D, 2).KeySpace, sizeof(double), &V, sizeof(double));







			}







			ZeroElementFunction(EmptyElement, R);







			bool Ok = CallUi("ImGuiSetStyleVar", D, R);







			bool Applied = Ok && R.KeySpace != nullptr && R.Size > 0 && GetBoolElement(R);







			if (Applied) VarOk++; else VarBad++;







			if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);







			ZeroElementFunction(EmptyElement, GetEleOrder(D, 2));







			ReleaseElementFunction(EmptyElement, D);







		}















		printf("QaGui: theme colors=%d/%d vars=%d/%d\n",







			ColorOk, ColorOk + ColorBad, VarOk, VarOk + VarBad);







		fflush(stdout);







		// 一条都没应用上就说明原语没解析到或被 Context 拒绝——







		// 这时界面会退回 ImGui 默认灰，必须让人看见是「没应用」而不是「样式就这样」







		if (ColorOk == 0 && VarOk == 0) {







			printf("QaGui: 警告：主题完全未应用（检查 ImGuiSetStyleColor/Var 是否解析到）\n");







			fflush(stdout);







		}







		return ColorOk + VarOk;







	}























	// ===== Kind 编号（与 UI 两库对齐）=====







	namespace K {







		constexpr unsigned int Root = 0;







		constexpr unsigned int Panel = 1;







		constexpr unsigned int Text = 2;







		constexpr unsigned int Button = 3;







		constexpr unsigned int Separator = 8;







		constexpr unsigned int Row = 9;







		constexpr unsigned int Table = 20;







		constexpr unsigned int TableRow = 24;

		constexpr unsigned int ScrollRegion = 23;







		constexpr unsigned int TextSized = 26;







		constexpr unsigned int TextWrapped = 27;







		constexpr unsigned int Selectable = 28;







		constexpr unsigned int Dummy = 29;







		constexpr unsigned int SeparatorText = 30;
		constexpr unsigned int InputMultiline = 31;
		constexpr unsigned int Canvas = 32;
		constexpr unsigned int DrawLine = 33;
		constexpr unsigned int DrawCircle = 34;
		constexpr unsigned int DrawText = 35;
		constexpr unsigned int DrawTriangle = 36;	// 边方向箭头







	}















	// ===== 仪表盘数据 =====







	struct DashData {







		bool Linked = false;			// daemon 是否连通







		std::string LinkMsg;			// 连通说明（异常时是原因）







		std::string Endpoint = "file-exchange";







		unsigned int KbCount = 0;		// 已登记知识库数







		unsigned int KbMounted = 0;		// 其中已挂载数







		unsigned int ObjTotal = 0;		// 对象总数







		unsigned int SysCtx = 0;		// 系统内核语境 SI







		std::string SysName;			// 系统内核知识库名







	};















	// 从 kbase.list 的 DSV 里统计。







	// 逐列按表头名定位：上游列序一变，按下标取就会静默取错列







	// （那类 bug 表现是「数字对但意义错」，比取不到更难查）。







	void ParseDash(const std::string& Dsv, DashData& D)







	{







		std::vector<std::vector<std::string>> Rows;







		std::vector<std::string> Cur;







		std::string Fld;







		auto Flush = [&]() { Cur.push_back(Fld); Fld.clear(); };







		for (size_t I = 0; I < Dsv.size(); I++) {







			char C = Dsv[I];







			if (C == '	') Flush();







			else if (C == '\n') { Flush(); Rows.push_back(Cur); Cur.clear(); }







			else if (C != '\r') Fld.push_back(C);







		}







		if (!Fld.empty() || !Cur.empty()) { Flush(); Rows.push_back(Cur); }







		if (Rows.size() < 2) return;















		unsigned int NameCol = UINT_MAX, CtxCol = UINT_MAX;







		unsigned int ObjCol = UINT_MAX, MntCol = UINT_MAX, SysCol = UINT_MAX;







		for (unsigned int C = 0; C < Rows[0].size(); C++) {







			const std::string& H = Rows[0][C];







			if (H == "name") NameCol = C;







			else if (H == "context") CtxCol = C;







			else if (H == "objects") ObjCol = C;







			else if (H == "mounted") MntCol = C;







			else if (H == "system") SysCol = C;







		}















		D.KbCount = (unsigned int)Rows.size() - 1;







		for (unsigned int R = 1; R < Rows.size(); R++) {







			auto At = [&](unsigned int Col) -> std::string {







				return (Col < Rows[R].size()) ? Rows[R][Col] : std::string();







			};







			if (ObjCol != UINT_MAX) D.ObjTotal += (unsigned int)atoi(At(ObjCol).c_str());







			if (MntCol != UINT_MAX && (At(MntCol) == "是" || At(MntCol) == "1")) D.KbMounted++;







			// 系统内核知识库：前端把 context=2 的那个叫「系统内核」







			if (SysCol != UINT_MAX && (At(SysCol) == "是")) {







				if (D.SysName.empty() && NameCol != UINT_MAX) D.SysName = At(NameCol);







				if (D.SysCtx == 0 && CtxCol != UINT_MAX)







					D.SysCtx = (unsigned int)atoi(At(CtxCol).c_str());







			}







		}







		// 兜底：没有 system 标记时取 context 最小的那个







		if (D.SysCtx == 0 && CtxCol != UINT_MAX && Rows.size() > 1) {







			D.SysCtx = (unsigned int)atoi(Rows[1][CtxCol].c_str());







			if (NameCol != UINT_MAX) D.SysName = Rows[1][NameCol];







		}







	}















	// ===== 侧栏导航（前端 .nav 的 5 项）=====







	// 只画「当前在哪一页」这一件事：点其他项暂不切页（其余页面还没迁），







	// 但必须**看起来**是完整导航，否则用户以为界面残缺。







	struct NavItem { const char* Index; const char* Label; const char* Cmd; };







	const NavItem* NavItems(unsigned int& N)







	{







		static const NavItem Items[] = {







			{ "01", "仪表盘", "nav.dashboard" },







			{ "02", "知识库", "nav.kbase" },







			{ "03", "解决方案", "nav.solutions" },







			{ "04", "内核快照", "nav.cases" },







			{ "05", "工作区", "nav.workspace" },







		};







		N = 5;







		return Items;







	}















	// ===== 构建仪表盘界面树 =====







	// 对齐 index.html #view-dashboard + .sidebar + .topbar 三段。







	// ===== 共享：侧栏（5 页通用）=====

	// 前端侧栏在所有视图里都在，所以抽出来。选中项由 State.Page 决定。

	void BuildSidebar(const DashData& D, QaGuiApp::State& St,
		const std::string& ExchangeDir, Element& Win)

	{

		Element Side;

		MakeContainer(Side, K::ScrollRegion, "side", "");

		AddNodeAttr(Side, "w", "264");

		AddNodeAttr(Side, "h", "740");

		AddNodeAttr(Side, "same", "1");



		Element Gap;

		MakeContainer(Gap, K::Dummy, "side.top", "");

		AddNodeAttr(Gap, "w", "0");

		AddNodeAttr(Gap, "h", "10");

		AppendChildNode(Side, Gap);



		Element Brand;

		MakeContainer(Brand, K::TextSized, "brand", "庞杂系统");

		AddNodeAttr(Brand, "size", "20");

		AddNodeAttr(Brand, "accent", "1");

		AppendChildNode(Side, Brand);



		Element Sub;

		MakeContainer(Sub, K::Text, "brand.sub", "NON-AXIOMATIC KERNEL");

		AppendChildNode(Side, Sub);



		Element G1;

		MakeContainer(G1, K::Dummy, "brand.gap", "");

		AddNodeAttr(G1, "w", "0");

		AddNodeAttr(G1, "h", "12");

		AppendChildNode(Side, G1);



		Element Sep0;

		MakeContainer(Sep0, K::Separator, "brand.sep", "");

		AppendChildNode(Side, Sep0);



		// 5 项导航：选中项高亮（active=1），点击产生 nav.<key>

		static const struct { const char* Key; const char* Index; const char* Label; } Nav[] = {

			{ "dashboard", "01", "仪表盘" },

			{ "kbase",     "02", "知识库" },

			{ "solutions", "03", "解决方案" },

			{ "cases",     "04", "内核快照" },

			{ "workspace", "05", "工作区" },

		};

		for (const auto& N : Nav) {

			Element It;

			std::string Label = std::string(N.Index) + "   " + N.Label;

			MakeContainer(It, K::Selectable, std::string("nav.") + N.Key, Label);

			AddNodeAttr(It, "cmd", std::string("nav.") + N.Key);

			AddNodeAttr(It, "active", (St.Page == N.Key) ? "1" : "0");

			AppendChildNode(Side, It);

		}


		// ===== 侧栏上下文区：按当前页面变化 =====
		// 用户要求：
		//   - 仪表盘页不显示库列表（只有页面导航）
		//   - 02 知识库页 → 显示知识库列表，并有独立滚动条
		//   - 03 解决方案页 → 显示解决方案条目（按库分组）
		// 独立滚动条：用嵌套 ScrollRegion 且给**确定高度**，
		// 而不是把列表直接铺在侧栏里——铺进去会让整个侧栏随列表变长，
		// 页面导航被挤出视野。
		{
			std::string CtxTitle;
			// 侧栏上下文区高度：侧栏 740 减去品牌/导航/底部的固定占用
			const char* CtxH = "380";

			if (St.Page == "kbase") {
				CtxTitle = "知识库 (" + std::to_string(St.KbIndex.size()) + ")";
			}
			else if (St.Page == "solutions") {
				CtxTitle = "解决方案";
			}

			if (!CtxTitle.empty()) {
				Element Cg;
				MakeContainer(Cg, K::Dummy, "side.ctxgap", "");
				AddNodeAttr(Cg, "w", "0");
				AddNodeAttr(Cg, "h", "12");
				AppendChildNode(Side, Cg);

				Element Cl;
				MakeContainer(Cl, K::Separator, "side.ctxsep", "");
				AppendChildNode(Side, Cl);

				Element Ch;
				MakeContainer(Ch, K::Text, "side.ctxhead", CtxTitle);
				AddNodeAttr(Ch, "accent", "1");
				AppendChildNode(Side, Ch);

				// 独立滚动区：height 确定，内容超出时本区自己滚，
				// 不影响侧栏其余部分。
				Element Box;
				MakeContainer(Box, K::ScrollRegion, "side.ctx", "");
				AddNodeAttr(Box, "w", "230");
				AddNodeAttr(Box, "h", CtxH);

				if (St.Page == "kbase") {
					// 知识库列表：列出全部（滚动区能容纳更多），不再硬截 40。
					unsigned int Shown = 0;
					for (const auto& KV : St.KbIndex) {
						if (Shown >= 200) break;
						char Cmd[64];
						snprintf(Cmd, 64, "kb.sel:%u", KV.second);
						Element It;
						MakeContainer(It, K::Selectable,
							std::string("side.kb.") + std::to_string(KV.second),
							KV.first);
						AddNodeAttr(It, "cmd", Cmd);
						AddNodeAttr(It, "active", (KV.second == St.KbCtx) ? "1" : "0");
						AppendChildNode(Box, It);
						Shown++;
					}
					if (St.KbIndex.size() > Shown) {
						Element Tr;
						MakeContainer(Tr, K::Text, "side.kbtrunc",
							"…还有 " + std::to_string(St.KbIndex.size() - Shown) + " 个");
						AppendChildNode(Box, Tr);
					}
				}
				else if (St.Page == "solutions") {
					// 侧栏：目录扫描出的方案清单（对齐前端 /solutions）。
					// 不再用 ws.sol.list —— 那个 op 枚举归档对象，
					// context=3 返回 277 条且混入大量非方案对象，又慢又不准。
					std::vector<QaGuiApp::SolutionItem> Sols =
						QaGuiApp::ScanSolutions("..\\..\\KRS\\Data\\KRS_Solution");

					Element Hd;
					MakeContainer(Hd, K::Text, "side.solhead",
						"方案 (" + std::to_string(Sols.size()) + ")");
					AddNodeAttr(Hd, "accent", "1");
					AppendChildNode(Box, Hd);

					if (Sols.size() > St.SolSel) {
						// 滚动区里列出全部，选中项高亮。
						// 用 Selectable 而非 Text：侧栏是导航，必须可点。
						for (size_t I = 0; I < Sols.size(); I++) {
							char Cmd[64];
							snprintf(Cmd, 64, "sol.sel:%u", (unsigned int)I);
							Element It;
							MakeContainer(It, K::Selectable,
								"side.sol." + std::to_string(I), Sols[I].Stem);
							AddNodeAttr(It, "cmd", Cmd);
							AddNodeAttr(It, "active", (I == St.SolSel) ? "1" : "0");
							AppendChildNode(Box, It);
						}
					}
					else if (Sols.empty()) {
						Element Em;
						MakeContainer(Em, K::TextWrapped, "side.solempty",
							"未发现 .lan/.pi 脚本");
						AppendChildNode(Box, Em);
					}
				}
				AppendChildNode(Side, Box);
			}
		}





		Element G2;

		MakeContainer(G2, K::Dummy, "side.gap2", "");

		AddNodeAttr(G2, "w", "0");

		AddNodeAttr(G2, "h", "18");

		AppendChildNode(Side, G2);



		Element Sep;

		MakeContainer(Sep, K::Separator, "side.sep", "");

		AppendChildNode(Side, Sep);



		Element LinkSt;

		MakeContainer(LinkSt, K::Text, "side.link",

			D.Linked ? "● LIVE  已连接" : "● OFFLINE  未连接");

		if (D.Linked) AddNodeAttr(LinkSt, "accent", "1");

		AppendChildNode(Side, LinkSt);



		Element Ep;

		MakeContainer(Ep, K::Text, "side.endpoint", D.Endpoint);

		AppendChildNode(Side, Ep);



		AppendChildNode(Win, Side);

	}



	// ===== 共享：顶栏（面包屑 + 模式胶囊）=====

	void BuildTopbar(const DashData& D, QaGuiApp::State& St, Element& Main)

	{

		Element Crumb;

		MakeContainer(Crumb, K::Text, "crumb",

			std::string("Q_A   /   ") + QaGuiApp::PageLabel(St.Page));

		AppendChildNode(Main, Crumb);



		Element Pill;

		MakeContainer(Pill, K::Text, "pill",

			D.Linked ? "MODE: LIVE" : "MODE: OFFLINE");

		if (D.Linked) AddNodeAttr(Pill, "accent", "1");

		AppendChildNode(Main, Pill);



		Element G;

		MakeContainer(G, K::Dummy, "top.gap", "");

		AddNodeAttr(G, "w", "0");

		AddNodeAttr(G, "h", "6");

		AppendChildNode(Main, G);



		Element Sep;

		MakeContainer(Sep, K::Separator, "top.sep", "");

		AppendChildNode(Main, Sep);

	}



	// ===== 页面外壳：一个全屏窗口 + 侧栏 + 主区 =====

	// 每个页面都走它，保证 5 页的骨架完全一致（前端也共用一个 .shell）。

	void BeginPage(const DashData& D, QaGuiApp::State& St,
		const std::string& ExchangeDir, const char* Title, Element& Out)
	{
		// **必须用临时 Root，不能直接写 Out**：
		// 调用方传进来的 Out 与这里的 Root 是同一个 Element。
		// 若先 ZeroElementFunction(Out) 再 Out &= Root，
		// 就是「把自己清零、再把空的自己移交给自己」——结果永远是空树，
		// 而返回值仍然可以是 true，外部看到 "tree built" 却什么也没有。
		// （实测就是这个：BuildPage 返回 ok=1 而 R.KeySpace=0。）
		// Root 必须是建成的节点，不能只是 Zero 出来的空对象：
		// AppendChildNode 会先判 Parent.KeySpace，空对象直接 return，
		// 于是「挂进去」静默失败，最终移交出去的是空树。
		Element Root;
		MakeContainer(Root, K::Root, "app.root", "");
		Element Win;
		MakeContainer(Win, K::Panel, "app", Title);
		AddNodeAttr(Win, "full", "1");
		AddNodeAttr(Win, "w", "1280");
		AddNodeAttr(Win, "h", "800");
		BuildSidebar(D, St, ExchangeDir, Win);
		Element Main;
		MakeContainer(Main, K::ScrollRegion, "main", "");
		AddNodeAttr(Main, "w", "940");
		// 高度必须给确定值。h=0 在 ImGui 里表示「占满剩余高度」，
		// 而嵌套子区第二帧算剩余高度会得到 0 → 整块内容被判裁剪
		// （实测页面从 578 节点塌到 27）。
		AddNodeAttr(Main, "h", "740");
		BuildTopbar(D, St, Main);
		AppendChildNode(Win, Main);
		AppendChildNode(Root, Win);

		ZeroElementFunction(EmptyElement, Out);
		Out &= Root;	// 移交（Root 变空）
	}



	// 取主区节点（BeginPage 之后 Win→Main 是固定两层）

	Element* PageMain(Element& Root)

	{

		if (Root.KeySpace == nullptr) return nullptr;

		Element& Ch = GetEleOrder(Root, 4);

		if (!Ch.KeySpace || GetEleOrderSize(Ch) < 1) return nullptr;

		Element& Win = GetEleOrder(Ch, 0);

		Element& WCh = GetEleOrder(Win, 4);

		if (!WCh.KeySpace || GetEleOrderSize(WCh) < 2) return nullptr;

		return &GetEleOrder(WCh, 1);

	}





	bool BuildDashboard(const DashData& D, QaGuiApp::State& St,
		const std::string& ExchangeDir, Element& Out)

	{

		ZeroElementFunction(EmptyElement, Out);



		// 结构：一个全屏主窗口（Panel + full=1）→ 内部两个并排子区。

		//

		// **为什么不能把侧栏和主区各写成一个 Panel**：

		// Panel 在 ImGui 里就是 ImGui::Begin()，也就是一个独立的浮动窗口。

		// 多个 Panel 而都不定位，它们会各自开窗并叠在同一处——

		// 用户看到的就是「只有一个默认窗口、没有任何布局」。

		// 正确做法是：一个应用主窗口铺满屏幕，内部分栏用子区（ScrollRegion）。

		Element Root;

		MakeContainer(Root, K::Root, "dashboard", "庞杂系统");



		Element Win;

		MakeContainer(Win, K::Panel, "app", "庞杂系统 · 内核控制台");

		AddNodeAttr(Win, "full", "1");

		AddNodeAttr(Win, "w", "1280");

		AddNodeAttr(Win, "h", "800");



		// ---------- 侧栏 264px（与前端 .shell grid-template-columns 一致）----------

		{

			BuildSidebar(D, St, ExchangeDir, Win);

		}



		// ---------- 主区（剩余宽度）----------

		{

			Element Main;

			MakeContainer(Main, K::ScrollRegion, "main", "");

			// w=0 → 占满剩余宽度（ImGui BeginChild 的语义）。

			// 写死 1000 会在窗口变窄时把子区挤出可视区，

			// 里面的表格直接 BeginTable 失败 → 整张表被跳过。

			AddNodeAttr(Main, "w", "940");

			// 高度必须给确定值。h=0 在 ImGui 里表示「占满剩余高度」，
		// 而嵌套子区第二帧算剩余高度会得到 0 → 整块内容被判裁剪
		// （实测页面从 578 节点塌到 27）。
		AddNodeAttr(Main, "h", "740");



			// 顶栏：面包屑 + 状态胶囊

			{

				Element Crumb;

				MakeContainer(Crumb, K::Text, "crumb", "Q_A   /   仪表盘");

				AppendChildNode(Main, Crumb);

				Element Pill;

				MakeContainer(Pill, K::Text, "pill",

					D.Linked ? "MODE: LIVE" : "MODE: OFFLINE");

				if (D.Linked) AddNodeAttr(Pill, "accent", "1");

				AppendChildNode(Main, Pill);

			}



			Element G0;

			MakeContainer(G0, K::Dummy, "main.g0", "");

			AddNodeAttr(G0, "w", "0");

			AddNodeAttr(G0, "h", "6");

			AppendChildNode(Main, G0);



			Element SepTop;

			MakeContainer(SepTop, K::Separator, "main.sep", "");

			AppendChildNode(Main, SepTop);



			Element G1;

			MakeContainer(G1, K::Dummy, "main.g1", "");

			AddNodeAttr(G1, "w", "0");

			AddNodeAttr(G1, "h", "16");

			AppendChildNode(Main, G1);



			// Hero

			{

				Element Kicker;

				MakeContainer(Kicker, K::Text, "hero.kicker", "▚ KERNEL CONSOLE / 内核控制台");

				AddNodeAttr(Kicker, "accent", "1");

				AppendChildNode(Main, Kicker);



				Element H1;

				MakeContainer(H1, K::TextSized, "hero.h1", "问答流图正在");

				AddNodeAttr(H1, "size", "40");

				AppendChildNode(Main, H1);



				Element H2;

				MakeContainer(H2, K::TextSized, "hero.h2", "等待你的问题");

				AddNodeAttr(H2, "size", "40");

				AddNodeAttr(H2, "accent", "1");

				AppendChildNode(Main, H2);



				Element HeroSub;

				MakeContainer(HeroSub, K::TextWrapped, "hero.sub",

					D.Linked

					? "已连接内核服务，数据实时反映内核知识库与轮询机状态。"

					: "未连接到内核服务：请先启动 Service_Base.exe --daemon。");

				AppendChildNode(Main, HeroSub);

			}



			Element G2;

			MakeContainer(G2, K::Dummy, "main.g2", "");

			AddNodeAttr(G2, "w", "0");

			AddNodeAttr(G2, "h", "16");

			AppendChildNode(Main, G2);



			// 统计卡：4 列。

			// 不用 Table —— 前端本来也不是 <table>，而是 grid 卡片。

			// 而在子区里 BeginTable 会因父窗口内容区无界而失败，

			// 整张表连同行内文字一起被跳过（实测 skipped 一直消不掉）。

			// 改用 Row + 固定宽子区，语义与前端一致，也不再依赖表格上下文。

			{

				const char* Head[4] = { "接口模式", "知识库", "对象单元", "系统语境" };

				char Buf[4][32];

				snprintf(Buf[0], 32, "%s", D.Linked ? "LIVE" : "OFFLINE");

				snprintf(Buf[1], 32, "%u", D.KbCount);

				snprintf(Buf[2], 32, "%u", D.ObjTotal);

				snprintf(Buf[3], 32, "%u", D.SysCtx);



				Element HdrRow;

				MakeContainer(HdrRow, K::Row, "stats.hdr", "");

				for (int C = 0; C < 4; C++) {

					Element Cell;

					MakeContainer(Cell, K::Text, std::string("stats.h") + std::to_string(C),

						std::string(Head[C]) + "   ");

					AppendChildNode(HdrRow, Cell);

				}

				AppendChildNode(Main, HdrRow);



				Element ValRow;

				MakeContainer(ValRow, K::Row, "stats.val", "");

				for (int C = 0; C < 4; C++) {

					Element Cell;

					MakeContainer(Cell, K::TextSized,

						std::string("stats.v") + std::to_string(C),

						std::string(Buf[C]) + "        ");

					AddNodeAttr(Cell, "size", "24");

					AddNodeAttr(Cell, "accent", "1");

					AppendChildNode(ValRow, Cell);

				}

				AppendChildNode(Main, ValRow);

			}



			Element G3;

			MakeContainer(G3, K::Dummy, "main.g3", "");

			AddNodeAttr(G3, "w", "0");

			AddNodeAttr(G3, "h", "16");

			AppendChildNode(Main, G3);



			// 内核状态面板：用带边框的子区，而不是再开一个 ImGui 窗口

			{

				Element Pn;

				MakeContainer(Pn, K::ScrollRegion, "panel.status", "");

				AddNodeAttr(Pn, "w", "0");

				AddNodeAttr(Pn, "h", "0");



				Element Head;

				MakeContainer(Head, K::SeparatorText, "panel.status.head", "// 内核状态");

				AppendChildNode(Pn, Head);



				struct { const char* K; std::string V; } Rows[] = {

					{ "系统",           D.SysName.empty() ? std::string("—") : D.SysName },

					{ "内核连通",       D.Linked ? std::string("在线") : std::string("无响应") },

					{ "已登记知识库",   std::to_string(D.KbCount) },

					{ "已挂载",         std::to_string(D.KbMounted) },

					{ "对象单元合计",   std::to_string(D.ObjTotal) },

					{ "系统内核语境",   std::to_string(D.SysCtx) },

					{ "接口端点",       D.Endpoint },

					{ "备注",           D.LinkMsg },

				};

				unsigned int RI = 0;

				for (const auto& Rr : Rows) {

					Element Tr;

					MakeContainer(Tr, K::Row, "kv.r" + std::to_string(RI), "");

					Element C1;

					// 键名固定占位对齐（前端是独立 dt 列）

					MakeContainer(C1, K::Text, "kv.k" + std::to_string(RI),

						std::string(Rr.K) + "：  ");

					AppendChildNode(Tr, C1);

					Element C2;

					MakeContainer(C2, K::Text, "kv.v" + std::to_string(RI), Rr.V);

					AppendChildNode(Tr, C2);

					AppendChildNode(Pn, Tr);

					RI++;

				}

				AppendChildNode(Main, Pn);

			}



			AppendChildNode(Win, Main);

		}



		AppendChildNode(Root, Win);

		Out &= Root;	// 移交

		return true;

	}















	// ===== 02 知识库页 =====

	// 对齐前端 #view-kbase：左侧「已加载知识库」列表 + 右侧单元表。

	// 数据：kbase.list（库列表）+ kbase.objects{context}（某库的对象）。

	bool BuildKbasePage(const DashData& D, QaGuiApp::State& St,

		const std::string& ExchangeDir, Element& Out)

	{

		BeginPage(D, St, ExchangeDir, "知识库 · 内核控制台", Out);

		if (PageMain(Out) == nullptr) return true;

		// **每次追加子节点都重新取主区**，不能缓存引用：

		// AppendChildNode 会重建 Children 数组，缓存的 Element* / Element&

		// 立刻悬垂（本仓库反复踩到的坑，这里又踩了一次）。

		// 用 lambda 每次从 Root 沿固定路径重走，永远拿到当前有效的节点。

		auto Main = [&Out]() -> Element& { return *PageMain(Out); };



		// 库列表取自启动时已同步的 KbIndex。

		// 若为空（daemon 未连），明确写出来——空列表会让人以为「没有知识库」。

		if (St.KbIndex.empty()) {

			Element Warn;

			MakeContainer(Warn, K::Text, "kb.warn", "未能读取知识库列表（daemon 未连接？）");

			AddNodeAttr(Warn, "accent", "1");

			AppendChildNode(Main(), Warn);



			return true;

		}



		// 未选中任何库时，默认选第一个

		if (St.KbCtx == 0) St.KbCtx = St.KbIndex[0].second;



		// 当前库名

		std::string CurName;

		for (const auto& KV : St.KbIndex) {

			if (KV.second == St.KbCtx) { CurName = KV.first; break; }

		}



		// 页内不再单列知识库侧栏：它已并入应用侧边栏（BuildSidebar），
		// 所有页面共用同一处导航。这里只保留「当前库 + 视图切换 + 内容」。



		// 标题行：库名 + 视图切换（表格/图谱）

		{

			Element Head;

			MakeContainer(Head, K::TextSized, "kb.title",

				CurName.empty() ? std::string("—") : CurName);

			AddNodeAttr(Head, "size", "20");

			AddNodeAttr(Head, "accent", "1");

			AppendChildNode(Main(), Head);



			Element G;

			MakeContainer(G, K::Dummy, "kb.g1", "");

			AddNodeAttr(G, "w", "0");

			AddNodeAttr(G, "h", "10");

			AppendChildNode(Main(), G);



			// 视图切换按钮（.kb-mode）

			Element RowBtns;

			MakeContainer(RowBtns, K::Row, "kb.modes", "");

			{

				Element B1;

				MakeContainer(B1, K::Button, "kb.mode.table",

					(St.KbMode == "table") ? "单元表 ●" : "单元表");

				AddNodeAttr(B1, "cmd", "kb.mode.table");

				AppendChildNode(RowBtns, B1);

				Element B2;

				MakeContainer(B2, K::Button, "kb.mode.graph",

					(St.KbMode == "graph") ? "图谱 ●" : "图谱");

				AddNodeAttr(B2, "cmd", "kb.mode.graph");

				AppendChildNode(RowBtns, B2);

			}

			AppendChildNode(Main(), RowBtns);



			Element G2;

			MakeContainer(G2, K::Dummy, "kb.g2", "");

			AddNodeAttr(G2, "w", "0");

			AddNodeAttr(G2, "h", "10");

			AppendChildNode(Main(), G2);

		}



		if (St.KbMode == "graph") {
			// ===== 库内对象引用图：力导向 + 交互（对齐前端 drawKbGraph）=====
			// **数据按 context 缓存**：图谱页必须逐帧重建（见主循环注释），
			// 而 kbase.objects 是一次 daemon 文件交换、实测 172ms。
			// 每帧都调会把帧率钉在 ~6fps——这就是卡顿的根因。
			// 数据只在换库/显式刷新时变，所以缓存解析结果即可。
			using GNode = QaGuiApp::State::GraphNode;
			if (St.GraphDataCtx != St.KbCtx || !St.GraphDataLoaded) {
				St.GraphDataCtx = St.KbCtx;
				St.GraphDataLoaded = true;
				St.GraphNodes.clear();
				St.GraphEdgeList.clear();

				std::vector<QaGuiSvc::Node> GP;
				GP.push_back(QaGuiSvc::MkOrder({
					QaGuiSvc::MkStr("context"), QaGuiSvc::MkUInt(St.KbCtx) }));
				QaGuiSvc::Result GR = QaGuiSvc::Call(ExchangeDir, "kbase.objects", GP);

				std::map<unsigned int, size_t> Idx;
				auto AddNode = [&](unsigned int Si, const std::string& Nm, bool Ghost) {
					auto It = Idx.find(Si);
					if (It != Idx.end()) {
						// 已存在时不能说「什么都不做」：被引用时先以 ghost 身份
						// 加入（名字是 "#65560"），等轮到它自己被遍历时如果
						// 直接 return，名字就永远停在 "#65560"——实测 65560 /
						// 65575 / 65588 正是这样，它们是本库实体却显示成 #数字。
						// 所以实体化时要覆盖名字并清掉 ghost 标记。
						if (!Ghost && St.GraphNodes[It->second].Ghost) {
							St.GraphNodes[It->second].Ghost = false;
							St.GraphNodes[It->second].Name = Nm;
						}
						else if (!Ghost && !Nm.empty() &&
							St.GraphNodes[It->second].Name.empty()) {
							St.GraphNodes[It->second].Name = Nm;
						}
						return;
					}
					GNode G;
					G.Si = Si;
					G.Name = Nm;
					G.Ghost = Ghost;
					St.GraphNodes.push_back(G);
					Idx[Si] = St.GraphNodes.size() - 1;
				};

				if (GR.Ok && GR.Payload.Tag == QaGuiSvc::TagOrder) {
					for (const auto& Obj : GR.Payload.Kids) {
						if (Obj.Tag != QaGuiSvc::TagOrder) continue;
						unsigned int Si = 0;
						std::string Nm;
						std::vector<unsigned int> Refs;
						for (const auto& F : Obj.Kids) {
							if (F.Tag != QaGuiSvc::TagOrder || F.Kids.size() < 2) continue;
							if (F.Kids[0].Tag != QaGuiSvc::TagStream) continue;
							std::string K(F.Kids[0].Stream.c_str());
							const QaGuiSvc::Node& V = F.Kids[1];
							if (K == "si" && V.Tag == QaGuiSvc::TagUInt) Si = V.UInt;
							else if (K == "name" && V.Tag == QaGuiSvc::TagStream)
								Nm.assign(V.Stream.c_str());
							else if (K == "refs" && V.Tag == QaGuiSvc::TagOrder) {
								for (const auto& R2 : V.Kids)
									if (R2.Tag == QaGuiSvc::TagUInt) Refs.push_back(R2.UInt);
							}
						}
						if (Si == 0) continue;
						AddNode(Si, Nm.empty() ? std::to_string(Si) : Nm, false);
						for (unsigned int T : Refs) {
							if (T == Si) continue;
							AddNode(T, "#" + std::to_string(T), true);
							St.GraphEdgeList.push_back({ Si, T });
						}
					}
				}
				printf("QaGui: graph data loaded ctx=%u nodes=%u edges=%u%c",
					St.KbCtx, (unsigned)St.GraphNodes.size(),
					(unsigned)St.GraphEdgeList.size(), 10);
				fflush(stdout);
			}

			// 逐帧重建只读缓存（下面所有逻辑都不再访问 daemon）
			std::vector<GNode>& Nodes = St.GraphNodes;
			std::vector<std::pair<unsigned int, unsigned int>>& Edges = St.GraphEdgeList;
			std::map<unsigned int, size_t> NodeIdx;
			for (size_t I = 0; I < Nodes.size(); I++) NodeIdx[Nodes[I].Si] = I;

			// 画布范围约束：前端画布是按容器宽度自适应（capped），不是铺满。
			// 之前固定 900×640 会把整块区域画满，节点被椭圆铺开显得稀而散。
			// 收敛到 820×520（比例 1.577）：整图更紧凑，留出右侧空白给选中详情。
			// 画布高度从 520 压到 420：主区只有 740px，画布 520 + 状态行 +
			// 提示 + 详情表放不下，序偶多于约 7 条就被挤出可视区。
			// 布局域按比例推导（LH = LW * H/W），所以压高度不会让椭圆变形。
			// 画布高度与「详情区」是一组预算：主区只有 740px，
			// 顶栏 56 + 画布 H + 状态 28 + 提示 44 + 按钮 36 + 详情（分隔 30
			// + 标题 24 + 滚动区 H2）必须装得下。H=300 时详情可留 260，
			// 正好放得下约 10 行；H 取 420 时详情只剩 142，滚动区底部
			// 会被窗口下沿截掉（实测滚动区被裁到看不见）。
			const double W = 820.0, H = 300.0;
			const double Cx = W * 0.5, Cy = H * 0.5;

			// 换库或首次进入 → 重置布局状态
			if (St.GraphCtx != St.KbCtx) {
				St.GraphCtx = St.KbCtx;
				St.GraphPos.clear();
				St.GraphIters = 0;
				St.GraphPanX = 0.0;
				St.GraphPanY = 0.0;
				St.GraphZoom = 1.0;
				St.GraphSelSi = 0;
				St.GraphDragNode = -1;
				St.GraphNamedCtx = 0;	// 换库后允许重新补名
			}

			// --zoom 只在进入图谱页时应用一次（状态已被上面的重置归 1）


			// ===== 力导向布局：移植前端 FlowDraw.forceGraph 的力学模型 =====
			// 前端（flow-draw.js forceGraph）用的**不是** FR 温度退火，而是
			// 「速度积分 + 阻尼」的弹簧模型：
			//   REP=4200 斥力 / SPR=0.02 弹簧 / REST=95 静息边长 /
			//   GRAV=0.012 向心 / DAMP=0.82 阻尼 / PAD=9 防重叠间距
			// 并且边界是**椭圆软投影**而不是矩形钳制。
			//
			// 我原先用 FR（k²/d 斥力 + d²/k 引力 + 温度截断 + 矩形收拢），
			// 三个偏差叠加成「节点堆积在矩形边缘」：
			//   1) 矩形收拢会把越界节点压向四条边，越过越压 → 贴边成排；
			//   2) 位移按温度 T 截断，T 随迭代衰减到 0.5 后再也走不动，
			//      被压到边上的节点永远回不来；
			//   3) 有向边是无向处理的（A↔B 对称施力），孤立子图靠 0.02 弱
			//      向心拉，拉不过斥力，最终停在边界。
			// 前端的椭圆投影是「投到弧面 + 抵消外法线速度」，节点会沿弧面
			// 滑回去继续参与排布，所以大图外侧轮廓是圆润的而不是方框。
			//
			// 力常数按前端 CSS 像素尺度标定（前端画布 980×560）。本画布更大，
			// 但**保持同一套弹性尺度**才能得到同样的疏密观感：直接放大 W/H
			// 而不动 REST，节点间距会显得过密。所以布局在一个「布局域」
			// 里做（LW×LH），绘制时再等比映射到画布。
			// 布局域宽取前端的 980（弹性常数按这个尺度标定），
			// 高按**画布比例**推导，而不是照抄前端的 560。
			// 照抄 560 时布局域比例 1.75、画布 1.41（900×640），
			// 等比映射后椭圆被压扁：纵向先撑满、横向留白，
			// 节点于是堆在上下两条弧上（实测 edge=38.4%）。
			const double LW = 980.0;
			const double LH = LW * (300.0 / 820.0);
			const double LCx = LW * 0.5, LCy = LH * 0.5;

			const int MaxIters = 300;
			size_t N = Nodes.size();
			if (N > 0) {
				// 位置用**布局域坐标**存储（跨帧保持），换库时已清空
				for (size_t I = 0; I < N; I++) {
					if (St.GraphPos.count(Nodes[I].Si)) continue;
					// 初始环布 + 确定性抖动（前端用 Math.random，这里用下标
					// 派生的固定值：同一份数据每次进图谱布局一致，便于回归比对）
					double Ang = 2.0 * 3.14159265358979 * (double)I / (double)N;
					double Jit = 0.6 + 0.4 * ((double)((I * 37u) % 100u) / 100.0);
					double Rad = (LW < LH ? LW : LH) * 0.5 - 50.0;
					Rad *= Jit;
					St.GraphPos[Nodes[I].Si] = {
						LCx + cos(Ang) * Rad, LCy + sin(Ang) * Rad };
				}

				if (St.GraphIters < MaxIters) {
					const double REP = 4200.0;
					const double SPR = 0.02;
					const double REST = 95.0;
					const double GRAV = 0.012;
					const double DAMP = 0.82;
					const double PAD = 9.0;

					// 节点半径：前端 nodeRadius = 3.6 + min(deg,7)*0.7
					std::vector<double> Deg(N, 0.0);
					for (const auto& E : Edges) {
						auto IA = NodeIdx.find(E.first);
						auto IB = NodeIdx.find(E.second);
						if (IA == NodeIdx.end() || IB == NodeIdx.end()) continue;
						Deg[IA->second] += 1.0;
						Deg[IB->second] += 1.0;
					}
					std::vector<double> Rad(N);
					for (size_t I = 0; I < N; I++)
						Rad[I] = 3.6 + (Deg[I] < 7.0 ? Deg[I] : 7.0) * 0.7;

					// 速度（跨迭代保持，这才是「积分」而不是「位移叠加」）
					std::vector<double> VX(N, 0.0), VY(N, 0.0);

					const double BRX = (LW * 0.5 - 26.0 > 40.0) ? LW * 0.5 - 26.0 : 40.0;
					const double BRY = (LH * 0.5 - 26.0 > 30.0) ? LH * 0.5 - 26.0 : 30.0;
					// 边界内侧收缩系数：投影到 0.94 处而不是精确贴弧面。
					// 精确投影会让节点滞留在边界壳层——Bound 抵消了向外的
					// 法线速度，却没有向内的力，节点就粘在弧上不动了，
					// 图上表现为一圈贴边的散点。往里收 6% 留出回流余量。
					const double BNDK = 0.94;
					const double BND2 = BNDK * BNDK;

					// 椭圆软边界：投影到弧面 + 抵消外法线速度
					auto Bound = [&](double& X, double& Y, double& Vx, double& Vy) {
						double Dx = X - LCx, Dy = Y - LCy;
						double E2 = (Dx / BRX) * (Dx / BRX) + (Dy / BRY) * (Dy / BRY);
						if (E2 <= BND2) return;
						double Ey = sqrt(E2);
						X = LCx + Dx / Ey * BNDK;
						Y = LCy + Dy / Ey * BNDK;
						double Nx = Dx / (Ey * BRX), Ny = Dy / (Ey * BRY);
						double NL = sqrt(Nx * Nx + Ny * Ny);
						if (NL < 1e-12) return;
						double Vn = (Vx * Nx + Vy * Ny) / NL;
						if (Vn > 0.0) {
							Vx -= (Nx / NL) * Vn;
							Vy -= (Ny / NL) * Vn;
						}
					};

					for (int It = 0; It < MaxIters && St.GraphIters < MaxIters; It++) {
						St.GraphIters++;

						// 1) 斥力：f = REP / d²（沿连线单位向量，实际是 REP/d² ÷ d）
						//
						// **按度缩放斥力**。本库 71% 的节点是孤立/叶子
						// （实测 deg=0 有 35 个、deg=1 有 54 个）。若一视同仁，
						// 这批节点彼此相斥、又几乎没有弹簧拉动，只能一起退到
						// 边界壳层，形成「外围一圈散点」。
						// hub 保留全斥力（需要撑开空间），叶子减半，孤立节点
						// 降到 1/4：它们本来就该被收进主体，而不是去占外围。
						for (size_t A = 0; A < N; A++) {
							double Ax = St.GraphPos[Nodes[A].Si].first;
							double Ay = St.GraphPos[Nodes[A].Si].second;
							double WA = (Deg[A] < 0.5) ? 0.25 : (Deg[A] < 1.5 ? 0.5 : 1.0);
							for (size_t B = A + 1; B < N; B++) {
								double Bx = St.GraphPos[Nodes[B].Si].first;
								double By = St.GraphPos[Nodes[B].Si].second;
								double Dx = Ax - Bx, Dy = Ay - By;
								double D2 = Dx * Dx + Dy * Dy;
								if (D2 < 16.0) {
									// 近重合抖动：用下标派生，保持确定性
									Dx += 0.5 * ((double)((B * 17u) % 10u) / 10.0 - 0.5);
									Dy += 0.5 * ((double)((B * 29u) % 10u) / 10.0 - 0.5);
									D2 = Dx * Dx + Dy * Dy;
									if (D2 < 16.0) D2 = 16.0;
								}
								double Dd = sqrt(D2);
								double WB = (Deg[B] < 0.5) ? 0.25 : (Deg[B] < 1.5 ? 0.5 : 1.0);
								double F = (REP / D2) / Dd;
								VX[A] += Dx * F * WA; VY[A] += Dy * F * WA;
								VX[B] -= Dx * F * WB; VY[B] -= Dy * F * WB;
							}
						}

						// 2) 弹簧：f = (d - REST) * SPR（只沿边，静息长度 REST）
						for (const auto& E : Edges) {
							auto IA = NodeIdx.find(E.first);
							auto IB = NodeIdx.find(E.second);
							if (IA == NodeIdx.end() || IB == NodeIdx.end()) continue;
							size_t A = IA->second, B = IB->second;
							double Ax = St.GraphPos[Nodes[A].Si].first;
							double Ay = St.GraphPos[Nodes[A].Si].second;
							double Bx = St.GraphPos[Nodes[B].Si].first;
							double By = St.GraphPos[Nodes[B].Si].second;
							double Dx = Bx - Ax, Dy = By - Ay;
							double Dd = sqrt(Dx * Dx + Dy * Dy);
							if (Dd < 1e-6) Dd = 1.0;
							double F = (Dd - REST) * SPR;
							VX[A] += (Dx / Dd) * F; VY[A] += (Dy / Dd) * F;
							VX[B] -= (Dx / Dd) * F; VY[B] -= (Dy / Dd) * F;
						}

						// 3) 向心 + 积分 + 阻尼 + 椭圆边界
						//
						// **向心力按度加权**，这是对前端算法的关键修正。
						// 本库 125 节点的度分布实测：deg=0 有 35 个、deg=1 有 54 个，
						// 也就是 **71% 的节点没有弹簧提供向心约束**。它们只受
						// 斥力 + 极弱的 GRAV(0.012)，必然被推到椭圆边缘：
						// 实测孤立节点平均椭圆半径 0.76、叶子 0.78，而 hub 只有 0.55
						// —— 图上就是「中心一团结、四周一圈散点」。
						// 前端同算法在这份稀疏数据上也是这个形态，所以不能只照抄。
						//
						// 加权方式：无连接节点给 4 倍重力把它们收进主体，
						// 叶子 2 倍，有 2 条以上边的节点保持原值（它们的弹簧
						// 已经在负责定位，不再额外拉）。
						for (size_t I = 0; I < N; I++) {
							auto& P = St.GraphPos[Nodes[I].Si];
							double GW = (Deg[I] < 0.5) ? 4.0 : (Deg[I] < 1.5 ? 2.0 : 1.0);
							VX[I] += (LCx - P.first) * GRAV * GW;
							VY[I] += (LCy - P.second) * GRAV * GW;
							P.first += VX[I];
							P.second += VY[I];
							VX[I] *= DAMP; VY[I] *= DAMP;
							Bound(P.first, P.second, VX[I], VY[I]);
						}

						// 4) 防重叠：过近的节点对沿连线推到 半径和 + PAD
						//    前端每轮都做；不做的后果是节点挤成一坨，
						//    看着像「布局没收敛」。
						//
						//    **强度随迭代衰减**（1 → 0.25）。前端不做衰减是对的：
						//    它的图小、几轮就静止。但这里 300 轮、节点多，
						//    全强度抗重叠会在末轮持续互相推挤——实测 vavg 在
						//    第 200 轮已降到 0.11（基本静止），到第 300 轮
						//    vmax 反而反弹到 3.4，把一群节点推到边界上，
						//    形成图上那撮贴边的「尾巴」。
						//    前期需要它打散重叠，后期只需维持，不需要继续用力。
						double OvlK = 1.0 - 0.75 * ((double)It / (double)MaxIters);
						for (size_t A = 0; A < N; A++) {
							for (size_t B = A + 1; B < N; B++) {
								auto& PA = St.GraphPos[Nodes[A].Si];
								auto& PB = St.GraphPos[Nodes[B].Si];
								double Need = Rad[A] + Rad[B] + PAD;
								double Dx = PB.first - PA.first;
								double Dy = PB.second - PA.second;
								double Dd = sqrt(Dx * Dx + Dy * Dy);
								if (Dd >= Need) continue;
								if (Dd < 0.01) {
									Dx = 0.5 * ((double)((B * 13u) % 10u) / 10.0 - 0.5) + 0.01;
									Dy = 0.5 * ((double)((B * 41u) % 10u) / 10.0 - 0.5) + 0.01;
									Dd = sqrt(Dx * Dx + Dy * Dy);
									if (Dd < 0.01) Dd = 0.01;
								}
								double Ux = Dx / Dd, Uy = Dy / Dd;
								double Push = (Need - Dd) * 0.5 * OvlK;
								PA.first -= Ux * Push; PA.second -= Uy * Push;
								PB.first += Ux * Push; PB.second += Uy * Push;
							}
						}

						// 5) 防重叠可能把节点顶出椭圆 → 收尾再投影一次
						for (size_t I = 0; I < N; I++) {
							auto& P = St.GraphPos[Nodes[I].Si];
							Bound(P.first, P.second, VX[I], VY[I]);
						}

					}
				}
			}

			// 圆点半径：节点多时缩小，避免密集处粘成一片。
			// 必须在映射之前定下——内缩边距要按它算。
			bool Dense = Nodes.size() > 60;
			double NodeR = Dense ? 3.5 : 6.0;

			// 布局域 → 画布坐标的等比映射。
			// 布局在 LW×LH（前端的 980 尺度）里做，但画布是 W×H。
			//
			// 必须留**内缩边距**：节点圆点在布局里是有半径的，中心落在
			// 映射后的画布边界上时，圆点会跨出边界被裁掉一半
			// （画面上就是「边缘有半截节点」）。椭圆边界 0.94 的收缩
			// 是在布局域里做的，映射后仍有残余——这里再统一内缩。
			// 内缩量按最大圆点半径（选中时 NodeR+4）留，保证完整可见。
			const double Inset = (Dense ? NodeR + 4.0 : NodeR + 6.0) + 4.0;
			const double AvailW = W - Inset * 2.0;
			const double AvailH = H - Inset * 2.0;
			const double LayoutScale = (AvailW / LW < AvailH / LH)
				? (AvailW / LW) : (AvailH / LH);
			const double OffX = Inset + (AvailW - LW * LayoutScale) * 0.5;
			const double OffY = Inset + (AvailH - LH * LayoutScale) * 0.5;
			auto LayoutToCanvas = [&](double X, double Y) -> std::pair<double, double> {
				return { OffX + X * LayoutScale, OffY + Y * LayoutScale };
			};
			// 存下映射参数：主循环每帧要用它把鼠标坐标换算到节点同域。
			// 布局不随鼠标变化，所以「上一次建树时的映射」始终有效。
			St.GraphLayoutScale = LayoutScale;
			St.GraphOffX = OffX;
			St.GraphOffY = OffY;
			St.GraphNodeR = NodeR;

			// ===== ghost 节点补名（只在数据加载那一帧做）=====
			// ghost 是「被引用但不在本库列表里」的对象（本库 125 节点里有 51 个），
			// 不补名就显示成 #131149。`kbase.object{context, si}` 能查到名字。
			//
			// **性能约束**：单次查询实测 172ms。图谱页要逐帧重建（60fps），
			// 所以这段绝不能每帧跑——8 个/帧实测 550ms/帧（掉到 2fps）。
			// 改为只在数据刚加载时补一批（预算 6，约 1 秒），其余留 SI 兜底。
			// 补名只影响可读性，不影响布局与交互，不值得为它牺牲帧率。
			if (St.GraphNamedCtx != St.KbCtx) {
				St.GraphNamedCtx = St.KbCtx;
				unsigned int Budget = 6;
				unsigned int Resolved = 0;
				for (auto& G : Nodes) {
					if (!G.Ghost) continue;
					if (St.GhostTried.count(G.Si)) continue;
					if (Budget == 0) break;
					Budget--;
					std::vector<QaGuiSvc::Node> OP;
					OP.push_back(QaGuiSvc::MkOrder({
						QaGuiSvc::MkStr("context"), QaGuiSvc::MkUInt(St.KbCtx) }));
					OP.push_back(QaGuiSvc::MkOrder({
						QaGuiSvc::MkStr("si"), QaGuiSvc::MkUInt(G.Si) }));
					St.GhostTried.insert(G.Si);	// 查过就记，失败也不再重试
					QaGuiSvc::Result OR = QaGuiSvc::Call(ExchangeDir, "kbase.object", OP, 3000);
					if (!OR.Ok) continue;
					for (const auto& F : OR.Payload.Kids) {
						if (F.Tag != QaGuiSvc::TagOrder || F.Kids.size() < 2) continue;
						if (F.Kids[0].Tag != QaGuiSvc::TagStream) continue;
						if (std::string(F.Kids[0].Stream.c_str()) != "name") continue;
						if (F.Kids[1].Tag != QaGuiSvc::TagStream) continue;
						std::string Nm(F.Kids[1].Stream.c_str());
						if (!Nm.empty()) {
							G.Name = Nm;	// G 是 State 缓存的引用，直接生效
							St.GhostNames[G.Si] = Nm;
							Resolved++;
						}
						break;
					}
				}
				if (Resolved) {
					printf("QaGui: ghost named %u%c", Resolved, 10);
					fflush(stdout);
				}
			}

			// 分布质量探针（QA_GRAPH_DIST=1 生效）。
			// 「节点堆积在边缘」不能靠肉眼判断，必须量化：
			//   edge%   = 落在椭圆外圈 8% 环带内的节点占比（堆积度）
			//   fill    = 节点包围盒 / 椭圆直径（<0.4 说明缩在一角）
			//   minDist = 最近节点对距离（小于半径和即重叠）
			// 前端同算法在 980×560/125 节点下的基线：
			//   edge≈35%、fill≈0.9×1.0、minDist≈28
			// 所以 edge 在 20~35% 属正常（椭圆边界的固有形态），
			// 关键看 fill 是否接近 1（铺开）与 overlap 是否为 0。
			{
				char DistEnv[8] = { 0 };
				GetEnvironmentVariableA("QA_GRAPH_DIST", DistEnv, (DWORD)sizeof(DistEnv));
				if (DistEnv[0] == '1' && !Nodes.empty()) {
					double Bx = LW * 0.5 - 26.0, By = LH * 0.5 - 26.0;
					size_t EdgeCnt = 0;
					double MinX = 1e9, MaxX = -1e9, MinY = 1e9, MaxY = -1e9;
					for (size_t I = 0; I < Nodes.size(); I++) {
						auto P = St.GraphPos[Nodes[I].Si];
						double Rr = sqrt(((P.first - LCx) / Bx) * ((P.first - LCx) / Bx) +
							((P.second - LCy) / By) * ((P.second - LCy) / By));
						if (Rr > 0.92) EdgeCnt++;
						if (P.first < MinX) MinX = P.first;
						if (P.first > MaxX) MaxX = P.first;
						if (P.second < MinY) MinY = P.second;
						if (P.second > MaxY) MaxY = P.second;
					}
					double MinD = 1e18;
					size_t Ov = 0;
					for (size_t A = 0; A < Nodes.size(); A++) {
						for (size_t B = A + 1; B < Nodes.size(); B++) {
							auto PA = St.GraphPos[Nodes[A].Si];
							auto PB = St.GraphPos[Nodes[B].Si];
							double Dx = PA.first - PB.first;
							double Dy = PA.second - PB.second;
							double Dd = sqrt(Dx * Dx + Dy * Dy);
							if (Dd < MinD) MinD = Dd;
							if (Dd < 7.2) Ov++;
						}
					}
					fprintf(stderr,
						"[DIST] n=%u edge=%u(%.1f%%) fill=%.2fx%.2f minDist=%.1f overlap=%u%c",
						(unsigned)Nodes.size(), (unsigned)EdgeCnt,
						100.0 * EdgeCnt / Nodes.size(),
						(MaxX - MinX) / (2.0 * Bx), (MaxY - MinY) / (2.0 * By),
						MinD, (unsigned)Ov, 10);
					fflush(stderr);
					// QA_GRAPH_DUMP=<path>：导出坐标做离屏渲染。
					// 指标好不代表形态好（两团分布也能让 fill 接近 1），
					// 所以分布必须**看图**确认，不能只看数字。
					char DumpEnv[260] = { 0 };
					GetEnvironmentVariableA("QA_GRAPH_DUMP", DumpEnv, (DWORD)sizeof(DumpEnv));
					if (DumpEnv[0] != 0) {
						FILE* Df = nullptr;
						if (fopen_s(&Df, DumpEnv, "w") == 0 && Df != nullptr) {
							fprintf(Df, "LW %.2f %.2f\n", LW, LH);
							for (size_t I = 0; I < Nodes.size(); I++) {
								fprintf(Df, "N %.2f %.2f %d\n",
									St.GraphPos[Nodes[I].Si].first,
									St.GraphPos[Nodes[I].Si].second,
									Nodes[I].Ghost ? 1 : 0);
							}
							for (const auto& E : Edges) {
								auto IA2 = NodeIdx.find(E.first);
								auto IB2 = NodeIdx.find(E.second);
								if (IA2 == NodeIdx.end() || IB2 == NodeIdx.end()) continue;
								fprintf(Df, "E %.2f %.2f %.2f %.2f\n",
									St.GraphPos[Nodes[IA2->second].Si].first,
									St.GraphPos[Nodes[IA2->second].Si].second,
									St.GraphPos[Nodes[IB2->second].Si].first,
									St.GraphPos[Nodes[IB2->second].Si].second);
							}
							fclose(Df);
						}
					}
				}
			}

			// ===== 交互区 =====
			// 画布是 InvisibleButton，DrawLayer 之后调 CanvasInput 取本帧输入。
			// 变换：屏幕 = 画布中心 + (节点位置 - 中心) * zoom + pan
			auto ToScreen = [&](double X, double Y) -> std::pair<double, double> {
				auto C = LayoutToCanvas(X, Y);
				return { Cx + (C.first - Cx) * St.GraphZoom + St.GraphPanX,
						Cy + (C.second - Cy) * St.GraphZoom + St.GraphPanY };
			};

			{
				auto P0 = St.GraphPos[Nodes[0].Si];
				printf("QaGui: graph iters=%d n0=(%.1f,%.1f) zoom=%.2f%c",
					St.GraphIters, P0.first, P0.second, St.GraphZoom, 10);
				fflush(stdout);
			}

			// ===== 绘制：视口裁剪 + 标签避让 + 文字阈值 =====
			//
			// 三条约束都是「画布内」概念，所以先统一算出屏幕坐标与可见性。
			// 超出画布的图元**不生成节点**：既省渲染开销，也避免
			// ImGui 在裁剪区外做无用的排版与字形加载
			// （缩放/平移到边界时尤其明显）。
			//
			// 裁剪余量分两套，**用途必须分开**：
			// NodePad —— 判定「节点是否要画」，只留圆点半径的余量；
			// 之前把 260 的标签余量用在节点判定上，于是 x=-200 的节点
			// 仍被判为可见并照旧绘制——这就是「画布外还在渲染」的根因。
			// 标签不走这个余量：它按标签自身矩形与画布求交，见 PlaceLabel。
			const double NodePad = 10.0;		// 圆点半径 6 + 抗锯齿
			std::vector<std::pair<double, double>> Scr(Nodes.size());
			std::vector<char> Vis(Nodes.size(), 0);
			size_t VisCount = 0;
			for (size_t I = 0; I < Nodes.size(); I++) {
				auto P = ToScreen(St.GraphPos[Nodes[I].Si].first,
					St.GraphPos[Nodes[I].Si].second);
				Scr[I] = P;
				bool In = (P.first >= -NodePad && P.first <= W + NodePad &&
					P.second >= -NodePad && P.second <= H + NodePad);
				Vis[I] = In ? 1 : 0;
				if (In) VisCount++;
			}
			// 线段与画布矩形相交才画。用 Liang-Barsky 的简化版：
			// 先把线裁剪到矩形内，再判断裁剪后的参数区间是否有效。
			// 只判「包围盒相交」不够——斜穿角落的长线包围盒很大但根本不进画布，
			// 会白白生成图元。
			auto SegVisible = [&](double X1, double Y1, double X2, double Y2) {
				double Dx = X2 - X1, Dy = Y2 - Y1;
				double T0 = 0.0, T1 = 1.0;
				double P[4] = { -Dx, Dx, -Dy, Dy };
				double Q[4] = { X1 - 0.0, (W)-X1, Y1 - 0.0, (H)-Y1 };
				for (int K = 0; K < 4; K++) {
					if (P[K] == 0.0) {
						if (Q[K] < 0.0) return false;	// 平行且在界外
						continue;
					}
					double R = Q[K] / P[K];
					if (P[K] < 0.0) {
						if (R > T1) return false;
						if (R > T0) T0 = R;
					}
					else {
						if (R < T0) return false;
						if (R < T1) T1 = R;
					}
				}
				return T0 <= T1;
			};

			Element Cv;
			MakeContainer(Cv, K::Canvas, "kb.graph.canvas", "");
			AddNodeAttr(Cv, "w", std::to_string((int)W));
			AddNodeAttr(Cv, "h", std::to_string((int)H));

			// 先画边（= 意向性对象之间的**质性指向**）。
			//
			// 边的来源是 `kbase.objects` 的 `refs`：服务端逐条遍历对象的
			// 质性序偶表（PairTable），当某序偶的**质料**能解码成一个
			// 已挂载的真实对象 SI 时才算一条指向（见 Service.cpp 的
			// MatIsSI / MatRef 判定）。所以这里画的每条线都对应一个
			// 真实的质性指向，不是名字相似之类的启发式关联。
			//
			// 渲染成**有向**箭头，对齐前端 flow-draw.js：
			//   起点收在源节点外缘（a + u*ra）
			//   终点收在目标节点外缘（b - u*(rb+2)）
			//   终点画三角箭头（长 ah、半宽 ah*0.45）
			// 之前只画直线、不画箭头，「有向引用」在界面上退化成无向连线，
			// 方向信息完全丢失——这是本轮审阅发现的主要缺陷。
			//
			// 出界规则：**任一端点出画布就不画**。若允许「一端在内一端在外」，
			// 会得到一条从画布内伸出去、半空戛然而止的线，末端悬空指向
			// 看不见的节点，比不画更乱。
			for (const auto& E : Edges) {
				auto IA = NodeIdx.find(E.first);
				auto IB = NodeIdx.find(E.second);
				if (IA == NodeIdx.end() || IB == NodeIdx.end()) continue;
				if (!Vis[IA->second] || !Vis[IB->second]) continue;
				auto A = Scr[IA->second];
				auto B = Scr[IB->second];
				if (!SegVisible(A.first, A.second, B.first, B.second)) continue;

				double Dx = B.first - A.first;
				double Dy = B.second - A.second;
				double Dd = sqrt(Dx * Dx + Dy * Dy);
				if (Dd < 1e-6) continue;	// 两节点重合，方向无意义
				double Ux = Dx / Dd, Uy = Dy / Dd;
				double Ra = (Nodes[IA->second].Si == St.GraphSelSi) ? NodeR + 4 : NodeR;
				double Rb = (Nodes[IB->second].Si == St.GraphSelSi) ? NodeR + 4 : NodeR;
				// 收缩到圆点外缘，箭头才不会被目标节点盖住
				double Sx = A.first + Ux * Ra;
				double Sy = A.second + Uy * Ra;
				double Ex = B.first - Ux * (Rb + 2.0);
				double Ey = B.second - Uy * (Rb + 2.0);
				// 线段过短（节点几乎贴在一起）时只剩箭头，甚至反向：跳过
				if ((Ex - Sx) * Ux + (Ey - Sy) * Uy <= 1.0) continue;

				bool ToGhost = Nodes[IB->second].Ghost;
				bool Sel = (Nodes[IA->second].Si == St.GraphSelSi ||
					Nodes[IB->second].Si == St.GraphSelSi);
				const char* LineArgb = Sel ? "FFFFD78C" : (ToGhost ? "FF242C36" : "FF3A4552");
				const char* HeadArgb = Sel ? "FFFFD78C" : (ToGhost ? "FF3A4552" : "FFF2A93B");

				Element Ln;
				MakeContainer(Ln, K::DrawLine, "kb.ge." + std::to_string(E.first) +
					"_" + std::to_string(E.second), "");
				AddNodeAttr(Ln, "x1", std::to_string((int)Sx));
				AddNodeAttr(Ln, "y1", std::to_string((int)Sy));
				AddNodeAttr(Ln, "x2", std::to_string((int)Ex));
				AddNodeAttr(Ln, "y2", std::to_string((int)Ey));
				AddNodeAttr(Ln, "argb", LineArgb);
				AddNodeAttr(Ln, "thick", Sel ? "2" : "1");
				AppendChildNode(Cv, Ln);

				// 箭头：尖端在 Ex,Ey，两条后边沿反方向展开
				double Ah = Sel ? 9.0 : 7.0;	// 箭头长
				double Aw = Ah * 0.45;		// 箭头半宽
				double Bx = Ex - Ux * Ah, By = Ey - Uy * Ah;
				Element Ar;
				MakeContainer(Ar, K::DrawTriangle, "kb.ga." + std::to_string(E.first) +
					"_" + std::to_string(E.second), "");
				AddNodeAttr(Ar, "x1", std::to_string((int)Ex));
				AddNodeAttr(Ar, "y1", std::to_string((int)Ey));
				AddNodeAttr(Ar, "x2", std::to_string((int)(Bx - Uy * Aw)));
				AddNodeAttr(Ar, "y2", std::to_string((int)(By + Ux * Aw)));
				AddNodeAttr(Ar, "x3", std::to_string((int)(Bx + Uy * Aw)));
				AddNodeAttr(Ar, "y3", std::to_string((int)(By - Ux * Aw)));
				AddNodeAttr(Ar, "argb", HeadArgb);
				AppendChildNode(Cv, Ar);
			}

			// 再画节点（选中项更大更亮；画布外的不生成）
			for (size_t I = 0; I < Nodes.size(); I++) {
				if (!Vis[I]) continue;
				auto P = Scr[I];
				bool Sel = (Nodes[I].Si == St.GraphSelSi);
				Element Cc;
				MakeContainer(Cc, K::DrawCircle, "kb.gn." + std::to_string(Nodes[I].Si), "");
				AddNodeAttr(Cc, "cx", std::to_string((int)P.first));
				AddNodeAttr(Cc, "cy", std::to_string((int)P.second));
				AddNodeAttr(Cc, "r", std::to_string((int)(Sel ? NodeR + 4 : NodeR)));
				AddNodeAttr(Cc, "argb",
					Sel ? "FFFFC76B" : (Nodes[I].Ghost ? "FF5C6670" : "FFF2A93B"));
				AddNodeAttr(Cc, "fill", "1");
				AppendChildNode(Cv, Cc);
			}

			// ===== 标签：只在画布内节点少于 30 时渲染 =====
			// 为什么用「画布内节点数」而不是总节点数：缩放/平移后实际可见的
			// 可能只有几个，此时正需要标签；反之放大到局部但仍有几十个重叠，
			// 标了也是一团糊。判据必须跟着视口走，而不是跟着数据量走。
			//
			// 阈值 30（原 20）：20 偏保守，稍放大一点就整片标签消失，
			// 中文名很难看到。30 让「放大到约 2 倍可见」就能显示，
			// 同时仍避开 125 节点全览时的噪声。密集区靠下面的避让过滤。
			// 选中项**例外**——用户主动点选的必须有标签。
			const size_t TextLimit = 30;
			bool ShowText = (VisCount < TextLimit);

			// 标签避让：已占用的矩形列表，新标签与之相交则跳过。
			// 不做避让时密集区的标签会叠成一团，比不标更难读。
			// 估算宽高即可（get 字形度量要额外原语，且中文是等宽方块）：
			//   CJK 按字号宽、ASCII 按半宽。
			struct LabelBox { double X1, Y1, X2, Y2; };
			std::vector<LabelBox> Taken;
			const double FontPx = 16.0;
			const double LineH = FontPx + 3.0;
			auto LabelWidth = [&](const std::string& T) -> double {
				double Wd = 0.0;
				for (size_t K = 0; K < T.size(); ) {
					unsigned char B = (unsigned char)T[K];
					if (B < 0x80) { Wd += FontPx * 0.5; K += 1; }
					else if ((B >> 5) == 6) { Wd += FontPx; K += 2; }
					else if ((B >> 4) == 14) { Wd += FontPx; K += 3; }
					else { Wd += FontPx; K += 4; }
				}
				return Wd;
			};
			auto TruncLabel = [&](const std::string& T) -> std::string {
				// 与前端一致：最长 14 个字符，超出截断加省略号。
				// 按字符（非字节）计数，否则中文会被切碎成半个码点。
				size_t Chars = 0, Pos = 0;
				for (; Pos < T.size(); ) {
					unsigned char B = (unsigned char)T[Pos];
					size_t N = (B < 0x80) ? 1 : ((B >> 5) == 6 ? 2 : ((B >> 4) == 14 ? 3 : 4));
					Chars++;
					Pos += N;
					if (Chars == 14 && Pos < T.size()) break;
				}
				if (Pos >= T.size()) return T;
				return T.substr(0, Pos) + "\xE2\x80\xA6";
			};

			// 先放选中项（优先级最高），再放其余
			auto PlaceLabel = [&](size_t I) -> bool {
				bool Sel = (Nodes[I].Si == St.GraphSelSi);
				auto P = Scr[I];
				double OffX = (Sel ? NodeR + 4 : NodeR + 4);
				std::string Txt = TruncLabel(Nodes[I].Name);
				double Lw = LabelWidth(Txt);
				LabelBox Bx;
				Bx.X1 = P.first + OffX;
				Bx.Y1 = P.second - LineH * 0.5;
				Bx.X2 = Bx.X1 + Lw;
				Bx.Y2 = Bx.Y1 + LineH;
				// 完全出画布的不标
				if (Bx.X2 < 0.0 || Bx.X1 > W || Bx.Y2 < 0.0 || Bx.Y1 > H) return false;
				for (const auto& T2 : Taken) {
					if (Bx.X1 < T2.X2 && Bx.X2 > T2.X1 &&
						Bx.Y1 < T2.Y2 && Bx.Y2 > T2.Y1) return false;
				}
				Taken.push_back(Bx);
				Element Tx;
				MakeContainer(Tx, K::DrawText, "kb.gt." + std::to_string(Nodes[I].Si),
					Txt);
				AddNodeAttr(Tx, "x", std::to_string((int)Bx.X1));
				AddNodeAttr(Tx, "y", std::to_string((int)(P.second - 7)));
				AddNodeAttr(Tx, "argb",
					Sel ? "FFFFC76B" : (Nodes[I].Ghost ? "FF5C6670" : "FFE8E4DB"));
				AppendChildNode(Cv, Tx);
				return true;
			};

			size_t LabelDrawn = 0;
			if (St.GraphSelSi != 0) {
				for (size_t I = 0; I < Nodes.size(); I++) {
					if (Nodes[I].Si == St.GraphSelSi && Vis[I]) {
						if (PlaceLabel(I)) LabelDrawn++;
						break;
					}
				}
			}
			if (ShowText) {
				for (size_t I = 0; I < Nodes.size(); I++) {
					if (!Vis[I]) continue;
					if (Nodes[I].Si == St.GraphSelSi) continue;
					if (PlaceLabel(I)) LabelDrawn++;
				}
			}

			// 画布输入由主循环的 ProcessGraphInput 每帧处理（见那里的说明）。
			// 建树只在交互状态变化时发生，避免每帧重建 338 个树节点的开销。
			AppendChildNode(Main(), Cv);

			// 统计与操作提示
			// 裁剪与文字阈值的判据（QA_GRAPH_DIST=1）。
			// 只放在状态行里看不出来，必须能直接读到数值才能验证。
			{
				char DbgEnv[8] = { 0 };
				GetEnvironmentVariableA("QA_GRAPH_DIST", DbgEnv, (DWORD)sizeof(DbgEnv));
				if (DbgEnv[0] == '1') {
					fprintf(stderr, "[VIEW] total=%u visible=%u labels=%u text=%d zoom=%.2f%c",
						(unsigned)Nodes.size(), (unsigned)VisCount, (unsigned)LabelDrawn,
						ShowText ? 1 : 0, St.GraphZoom, 10);
					fflush(stderr);
				}
			}
			Element St1;
			MakeContainer(St1, K::Text, "kb.graph.stat",
				std::to_string(Nodes.size()) + " 节点 · " +
				std::to_string(Edges.size()) + " 引用边 · 缩放 " +
				std::to_string((int)(St.GraphZoom * 100)) + "%" +
				// 可见数与标签数直接放进状态行：裁剪和文字阈值生效与否
				// 必须一眼能看出来，否则「怎么没标签了」无法判断是阈值
				// 还是避让把全部挤掉了。
				" · 可见 " + std::to_string(VisCount) +
				" · 标签 " + std::to_string(LabelDrawn) +
				(ShowText ? "" : "（仅选中项）") +
				(St.GraphIters < MaxIters ? "  （布局收敛中）" : ""));
			AppendChildNode(Main(), St1);

			Element Tip;
			MakeContainer(Tip, K::TextWrapped, "kb.graph.tip",
				"操作：滚轮缩放 · 拖动平移 · 点击节点选中/取消（灰点＝跨库引用）。");
			AppendChildNode(Main(), Tip);

			Element Rst;
			MakeContainer(Rst, K::Button, "kb.graph.reset", "复位视图");
			AddNodeAttr(Rst, "cmd", "graph.reset");
			AppendChildNode(Main(), Rst);

			// ===== 选中节点的详情：按条目展示「质性 → 质料」 =====
			// 一个意向性对象就是一个质性序偶集合。`kbase.object` 返回
			// pairs = [[{q:质性码},{m:质料}], ...]，质料有两种：
			//   t="si"    质料本身是对象超索引 → 该质性指向另一个对象
			//   t="bytes" 原始字节 → 名字/描述/结构化数据
			// 所以这里逐条列出，而不是只给出向引用的名字列表——
			// 名字列表丢掉了「靠哪个质性指向」这一层信息。
			if (St.GraphSelSi != 0) {
				Element Dg;
				MakeContainer(Dg, K::Dummy, "kb.gselgap", "");
				AddNodeAttr(Dg, "w", "0");
				AddNodeAttr(Dg, "h", "10");
				AppendChildNode(Main(), Dg);

				auto It = NodeIdx.find(St.GraphSelSi);
				std::string Nm = (It != NodeIdx.end()) ? Nodes[It->second].Name
					: ("#" + std::to_string(St.GraphSelSi));
				Element Sh;
				MakeContainer(Sh, K::SeparatorText, "kb.gsel.head",
					"// 选中： " + Nm + "  (si=" + std::to_string(St.GraphSelSi) + ")");
				AppendChildNode(Main(), Sh);

				// 拉质性序偶（按 SI+context 缓存：单次约 160ms，不能每帧查）
				if (St.SelPairsSi != St.GraphSelSi || St.SelPairsCtx != St.KbCtx) {
					St.SelPairsSi = St.GraphSelSi;
					St.SelPairsCtx = St.KbCtx;
					St.SelPairs.clear();
					std::vector<QaGuiSvc::Node> OP;
					OP.push_back(QaGuiSvc::MkOrder({
						QaGuiSvc::MkStr("context"), QaGuiSvc::MkUInt(St.KbCtx) }));
					OP.push_back(QaGuiSvc::MkOrder({
						QaGuiSvc::MkStr("si"), QaGuiSvc::MkUInt(St.GraphSelSi) }));
					QaGuiSvc::Result OR2 = QaGuiSvc::Call(ExchangeDir, "kbase.object", OP, 3000);
					if (OR2.Ok && OR2.Payload.Tag == QaGuiSvc::TagOrder) {
						for (const auto& F : OR2.Payload.Kids) {
							if (F.Tag != QaGuiSvc::TagOrder || F.Kids.size() < 2) continue;
							if (F.Kids[0].Tag != QaGuiSvc::TagStream) continue;
							if (std::string(F.Kids[0].Stream.c_str()) != "pairs") continue;
							const QaGuiSvc::Node& Pairs = F.Kids[1];
							if (Pairs.Tag != QaGuiSvc::TagOrder) continue;
							for (const auto& P1 : Pairs.Kids) {
								if (P1.Tag != QaGuiSvc::TagOrder) continue;
								QaGuiApp::State::QualityPair QP;
								bool HaveQ = false, HaveM = false;
								for (const auto& KV : P1.Kids) {
									if (KV.Tag != QaGuiSvc::TagOrder || KV.Kids.size() < 2) continue;
									if (KV.Kids[0].Tag != QaGuiSvc::TagStream) continue;
									std::string K(KV.Kids[0].Stream.c_str());
									const QaGuiSvc::Node& V = KV.Kids[1];
									if (K == "q" && V.Tag == QaGuiSvc::TagUInt) {
										QP.Q = V.UInt; HaveQ = true;
									}
									else if (K == "m" && V.Tag == QaGuiSvc::TagOrder) {
										// 质料 = {t:"si"|"bytes", v:UInt|Stream}
										std::string T;
										for (const auto& MV : V.Kids) {
											if (MV.Tag != QaGuiSvc::TagOrder || MV.Kids.size() < 2) continue;
											if (MV.Kids[0].Tag != QaGuiSvc::TagStream) continue;
											std::string MK(MV.Kids[0].Stream.c_str());
											const QaGuiSvc::Node& MVv = MV.Kids[1];
											if (MK == "t" && MVv.Tag == QaGuiSvc::TagStream)
												T.assign(MVv.Stream.c_str());
											else if (MK == "v") {
												if (MVv.Tag == QaGuiSvc::TagUInt)
													QP.TargetSi = MVv.UInt;
												else if (MVv.Tag == QaGuiSvc::TagStream)
													QP.BytesText = MVv.Stream;
											}
										}
										QP.IsSI = (T == "si");
										HaveM = true;
									}
								}
								if (HaveQ && HaveM) {
									// si 型质料：解析目标的 ShowStream。
									// 三级回退（用户要求）：
									//   1. 本库节点表里已有该对象 → 直接用它的名字
									//      （kbase.objects 的 name 就是 ShowStream）
									//   2. 否则调 kbase.object{si} 取它的 pairs 里
									//      q&0xFFFF==ShowStream(4) 的 bytes 质料
									//   3. 都取不到 → 输出 SuperIndex 的 UInt
									if (QP.IsSI && QP.TargetSi != 0) {
										auto TN = NodeIdx.find(QP.TargetSi);
										if (TN != NodeIdx.end()) {
											QP.TargetName = Nodes[TN->second].Name;
										}
										else {
											// 一级缓存：查过的 si 直接复用（含「查过但没有
											// ShowStream」的空结果），避免每次点选重复请求。
											auto CacheIt = St.SiShowNames.find(QP.TargetSi);
											if (CacheIt != St.SiShowNames.end()) {
												QP.TargetName = CacheIt->second;
												St.SelPairs.push_back(QP);
												continue;
											}
											std::vector<QaGuiSvc::Node> OP2;
											OP2.push_back(QaGuiSvc::MkOrder({
												QaGuiSvc::MkStr("context"),
												QaGuiSvc::MkUInt(St.KbCtx) }));
											OP2.push_back(QaGuiSvc::MkOrder({
												QaGuiSvc::MkStr("si"),
												QaGuiSvc::MkUInt(QP.TargetSi) }));
											QaGuiSvc::Result OR3 = QaGuiSvc::Call(
												ExchangeDir, "kbase.object", OP2, 3000);
											if (OR3.Ok &&
												OR3.Payload.Tag == QaGuiSvc::TagOrder) {
												// name 字段即 ShowStream，优先用它
												std::string Nm2;
												for (const auto& NF : OR3.Payload.Kids) {
													if (NF.Tag != QaGuiSvc::TagOrder ||
														NF.Kids.size() < 2) continue;
													if (NF.Kids[0].Tag != QaGuiSvc::TagStream) continue;
													if (std::string(NF.Kids[0].Stream.c_str()) != "name") continue;
													if (NF.Kids[1].Tag == QaGuiSvc::TagStream)
														Nm2.assign(NF.Kids[1].Stream.c_str());
													break;
												}
												QP.TargetName = Nm2;
												// 空串也写缓存：表示该 si 没有 ShowStream，
												// 下次直接回落成 UInt，不再重查。
												St.SiShowNames[QP.TargetSi] = Nm2;
											}
											else {
												St.SiShowNames[QP.TargetSi] = std::string();
											}
										}
									}
									St.SelPairs.push_back(QP);
								}
							}
						}
					}
					printf("QaGui: sel pairs si=%u n=%u%c", St.GraphSelSi,
						(unsigned)St.SelPairs.size(), 10);
					fflush(stdout);
				}

				// 按条目渲染：每条 = 质性（名+码）→ 质料
				if (St.SelPairs.empty()) {
					Element Em;
					MakeContainer(Em, K::TextWrapped, "kb.gsel.empty",
						"（该对象没有质性序偶，或读取失败）");
					AppendChildNode(Main(), Em);
				}
				else {
					Element Hd;
					MakeContainer(Hd, K::Text, "kb.gsel.pairshead",
						"质性序偶 " + std::to_string(St.SelPairs.size()) + " 条");
					AppendChildNode(Main(), Hd);

					// 条目列表放进**独立滚动区**：序偶条数不固定（实测 1~10 条，
					// 其他库可能更多）。若直接铺在主区里，条目一多就会把画布与
					// 状态行挤走，或被主区底部裁掉。给定高度 + 自身滚动后，
					// 无论多少条都在这个框内翻，页面其余部分位置稳定。
					Element Scr;
					MakeContainer(Scr, K::ScrollRegion, "kb.gsel.scroll", "");
					AddNodeAttr(Scr, "w", "780");
					// 高度：约 10 行（每行 26px 含间距）。序偶更多时本区自己滚动，
					// 不会把画布与状态行挤走。实测当前数据最多 10 条，
					// 260px 刚好装下（maxY=0）；条目更多时 maxY>0 即可滚。
					AddNodeAttr(Scr, "h", "260");

					// **逐条渲染，不用 Table 容器**。
					// Table 有固定 Outer 高度且不能开 ScrollY（开 ScrollY 会让
					// BeginTable 第二帧返回 false，整页塌掉，这是踩过的坑；
					// 而外部 ScrollRegion 又只能裁不能滚表格内部），
					// 结果就是序偶一多，后面的条目被静默裁掉——用户看到的
					// 「选中节点不显示所有条目」正是这个。
					// 改成每条一行文本：主区的 ScrollRegion 会正常滚动，
					// 条目再多也不会丢。
					for (size_t I = 0; I < St.SelPairs.size(); I++) {
						const auto& QP = St.SelPairs[I];
						const char* Qn = QaGuiApp::QualityName(QP.Q);
						char QHex[24];
						snprintf(QHex, sizeof(QHex), "0x%X", QP.Q);
						// 序号 + 质性（名/码）+ 质料类型 + 质料，单行紧凑排列
						std::string Line = std::to_string(I + 1) + ". ";
						Line += Qn ? Qn : "(未知)";
						Line += "  [";
						Line += QHex;
						Line += "]  →  ";
						if (QP.IsSI) {
							// 有 ShowStream 输出它，没有则输出 SuperIndex 的 UInt
							if (QP.TargetName.empty()) {
								Line += "si  SuperIndex=" + std::to_string(QP.TargetSi);
							}
							else {
								Line += "si  " + QP.TargetName + "  (SuperIndex=" +
									std::to_string(QP.TargetSi) + ")";
							}
						}
						else {
							Line += "bytes  " + QaGuiApp::MaterialText(QP.BytesText);
						}
						Element Ln2;
						MakeContainer(Ln2, K::TextWrapped,
							"kb.gsel.p" + std::to_string(I), Line);
						AppendChildNode(Scr, Ln2);
					}
					AppendChildNode(Main(), Scr);
				}
			}

			if (Dense) {
				Element Tl;
				MakeContainer(Tl, K::Text, "kb.graph.dense",
					"（节点较多时不标注；缩放或平移后可见节点少于 30 个才显示标签）");
				AppendChildNode(Main(), Tl);
			}

			return true;
		}



		// 单元表：kbase.objects{context}

		{

			std::vector<QaGuiSvc::Node> Params;

			Params.push_back(QaGuiSvc::MkOrder({

				QaGuiSvc::MkStr("context"), QaGuiSvc::MkUInt(St.KbCtx) }));

			DataOutcome Dt = FetchTable("kbase.objects", ExchangeDir, Params);

			printf("QaGui: %s (context=%u)\n", Dt.Message.c_str(), St.KbCtx);

			fflush(stdout);



			Element St1;

			MakeContainer(St1, K::Text, "kb.count", Dt.Message);

			AppendChildNode(Main(), St1);



			if (Dt.Ok) {

				// 对象表：si / name / size。name 列可点（打开对象详情，后续接）

				Element TD, TR, U;

				NewUIntElementFunction(EmptyElement, U);

				GetUIntElement(U) = 3;

				UIntNewElementOrderFunction(U, TD);

				ReleaseElementFunction(EmptyElement, U);

				{

					auto SetS = [](Element& E, const std::string& S) {

						ZeroElementFunction(EmptyElement, E);

						Element L;

						NewUIntElementFunction(EmptyElement, L);

						GetUIntElement(L) = (unsigned int)S.size() + 1;

						ResizeElementFunction(L, E);

						ReleaseElementFunction(EmptyElement, L);

						memcpy_s(E.KeySpace, E.Size, S.c_str(), S.size() + 1);

					};

					SetS(GetEleOrder(TD, 0), "kb.objects.table");

					SetS(GetEleOrder(TD, 1), Dt.Dsv);

					// 第三槽=可点击列。点 name 产生 kb.objname:<名字>，
					// 由 ApplyCommand 按名字回查 si（cmd 里带不了 si：FromTable 只拼值）。
					SetS(GetEleOrder(TD, 2), "name:kb.objname:");

				}

				ZeroElementFunction(EmptyElement, TR);

				if (CallUi("UiFrameFromTable", TD, TR) && TR.KeySpace != nullptr) {

					AppendChildNode(Main(), TR);

				}

				else if (TR.KeySpace != nullptr) {

					ReleaseElementFunction(EmptyElement, TR);

				}

				for (int S = 0; S < 3; S++)

					ZeroElementFunction(EmptyElement, GetEleOrder(TD, S));

				ReleaseElementFunction(EmptyElement, TD);

			}

		}

		// ---------- 对象详情（下钻）----------
		// 选中对象后展示它的「全表」：si / name / size + 所有质性槽。
		// 数据来自 kbase.object{context,si}，返回
		// {si,name,size,pairs:[{q,m:{t,v}}]} —— pairs 是两层嵌套，
		// 直接摊成表会得到 m 一列，读不出「质性码 → 值」，
		// 所以这里手工摊平成「质性码 / 类型 / 值」三列。
		if (St.KbObj != 0) {
			Element Dg;
			MakeContainer(Dg, K::Dummy, "kb.d1", "");
			AddNodeAttr(Dg, "w", "0");
			AddNodeAttr(Dg, "h", "12");
			AppendChildNode(Main(), Dg);

			Element DHead;
			MakeContainer(DHead, K::SeparatorText, "kb.detail.head",
				"// 对象详情 si=" + std::to_string(St.KbObj));
			AppendChildNode(Main(), DHead);

			std::vector<QaGuiSvc::Node> DP;
			DP.push_back(QaGuiSvc::MkOrder({
				QaGuiSvc::MkStr("context"), QaGuiSvc::MkUInt(St.KbCtx) }));
			DP.push_back(QaGuiSvc::MkOrder({
				QaGuiSvc::MkStr("si"), QaGuiSvc::MkUInt(St.KbObj) }));
			QaGuiSvc::Result R = QaGuiSvc::Call(ExchangeDir, "kbase.object", DP);
			printf("QaGui: kbase.object(si=%u) ok=%d %s\n",
				St.KbObj, (int)R.Ok, R.Err.c_str());
			fflush(stdout);

			if (!R.Ok) {
				Element Er;
				MakeContainer(Er, K::TextWrapped, "kb.detail.err",
					"读取对象失败：" + (R.Err.empty() ? std::string("无响应") : R.Err));
				AddNodeAttr(Er, "accent", "1");
				AppendChildNode(Main(), Er);
			}
			else {
				// 从载荷里取 name / size / pairs
				std::string Name, Size, PairsDsv;
				for (const auto& P : R.Payload.Kids) {
					if (P.Tag != QaGuiSvc::TagOrder || P.Kids.size() < 2) continue;
					if (P.Kids[0].Tag != QaGuiSvc::TagStream) continue;
					std::string K(P.Kids[0].Stream.c_str());
					const QaGuiSvc::Node& V = P.Kids[1];
					if (K == "name") {
						if (V.Tag == QaGuiSvc::TagStream) Name.assign(V.Stream.c_str());
					}
					else if (K == "size") {
						if (V.Tag == QaGuiSvc::TagUInt) Size = std::to_string(V.UInt);
					}
					else if (K == "pairs" && V.Tag == QaGuiSvc::TagOrder) {
						// pairs: [ {q, m:{t,v}}, ... ] → 三列 DSV
						PairsDsv = "质性码\t类型\t值\n";
						for (const auto& One : V.Kids) {
							if (One.Tag != QaGuiSvc::TagOrder) continue;
							std::string Q, T, Val;
							for (const auto& F : One.Kids) {
								if (F.Tag != QaGuiSvc::TagOrder || F.Kids.size() < 2) continue;
								if (F.Kids[0].Tag != QaGuiSvc::TagStream) continue;
								std::string FK(F.Kids[0].Stream.c_str());
								const QaGuiSvc::Node& FV = F.Kids[1];
								if (FK == "q") {
									if (FV.Tag == QaGuiSvc::TagUInt) Q = std::to_string(FV.UInt);
								}
								else if (FK == "m" && FV.Tag == QaGuiSvc::TagOrder) {
									for (const auto& MF : FV.Kids) {
										if (MF.Tag != QaGuiSvc::TagOrder || MF.Kids.size() < 2) continue;
										if (MF.Kids[0].Tag != QaGuiSvc::TagStream) continue;
										std::string MK(MF.Kids[0].Stream.c_str());
										const QaGuiSvc::Node& MV = MF.Kids[1];
										if (MK == "t") {
											if (MV.Tag == QaGuiSvc::TagStream) T.assign(MV.Stream.c_str());
										}
										else if (MK == "v") {
											if (MV.Tag == QaGuiSvc::TagStream) Val.assign(MV.Stream.c_str());
											else if (MV.Tag == QaGuiSvc::TagUInt) Val = std::to_string(MV.UInt);
											else if (MV.Tag == QaGuiSvc::TagBool) Val = MV.Bool ? "true" : "false";
										}
									}
								}
							}
							if (Q.empty() && T.empty()) continue;
							PairsDsv += QaGuiSvc::Escape(Q) + "\t" +
								QaGuiSvc::Escape(T) + "\t" +
								QaGuiSvc::Escape(Val) + "\n";
						}
					}
				}

				if (!Name.empty()) {
					Element NmE;
					MakeContainer(NmE, K::TextSized, "kb.detail.name", Name);
					AddNodeAttr(NmE, "size", "18");
					AddNodeAttr(NmE, "accent", "1");
					AppendChildNode(Main(), NmE);
				}
				Element SzE;
				MakeContainer(SzE, K::Text, "kb.detail.size",
					"si=" + std::to_string(St.KbObj) +
					"   size=" + (Size.empty() ? std::string("—") : Size));
				AppendChildNode(Main(), SzE);

				if (PairsDsv.size() > 16) {
					Element TD2, TR2, U2;
					NewUIntElementFunction(EmptyElement, U2);
					GetUIntElement(U2) = 3;
					UIntNewElementOrderFunction(U2, TD2);
					ReleaseElementFunction(EmptyElement, U2);
					{
						auto SetS2 = [](Element& E, const std::string& S) {
							ZeroElementFunction(EmptyElement, E);
							Element L;
							NewUIntElementFunction(EmptyElement, L);
							GetUIntElement(L) = (unsigned int)S.size() + 1;
							ResizeElementFunction(L, E);
							ReleaseElementFunction(EmptyElement, L);
							memcpy_s(E.KeySpace, E.Size, S.c_str(), S.size() + 1);
						};
						SetS2(GetEleOrder(TD2, 0), "kb.detail.table");
						SetS2(GetEleOrder(TD2, 1), PairsDsv);
						SetS2(GetEleOrder(TD2, 2), "");
					}
					ZeroElementFunction(EmptyElement, TR2);
					if (CallUi("UiFrameFromTable", TD2, TR2) && TR2.KeySpace != nullptr) {
						AppendChildNode(Main(), TR2);
					}
					else if (TR2.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, TR2);
					for (int S2 = 0; S2 < 3; S2++)
						ZeroElementFunction(EmptyElement, GetEleOrder(TD2, S2));
					ReleaseElementFunction(EmptyElement, TD2);
				}
				else {
					Element NoP;
					MakeContainer(NoP, K::Text, "kb.detail.nop", "该对象没有可展示的质性槽。");
					AppendChildNode(Main(), NoP);
				}
			}
		}
		return true;

	}



	// ===== 04 内核快照页 =====
	// 对齐前端 #view-cases：顶部概览 + 语境列表 + 问答流图节点。
	// 数据来自 inspect.snapshot（一次性拿全部：uptime/served/contexts/…），
	// 比分别调 inspect.contexts + inspect.flow 少一次往返，
	// 也避免两次采样之间状态不一致。
	bool BuildCasesPage(const DashData& D, QaGuiApp::State& St,
		const std::string& ExchangeDir, Element& Out)
	{
		BeginPage(D, St, ExchangeDir, "内核快照 · 内核控制台", Out);
		if (PageMain(Out) == nullptr) return true;
		auto Main = [&Out]() -> Element& { return *PageMain(Out); };

		Element H;
		MakeContainer(H, K::TextSized, "cases.title", "内核快照");
		AddNodeAttr(H, "size", "28");
		AddNodeAttr(H, "accent", "1");
		AppendChildNode(Main(), H);

		Element Note;
		MakeContainer(Note, K::Text, "cases.note",
			"来源：inspect.snapshot（内核服务实时数据）");
		AppendChildNode(Main(), Note);

		Element G0;
		MakeContainer(G0, K::Dummy, "cases.g0", "");
		AddNodeAttr(G0, "w", "0");
		AddNodeAttr(G0, "h", "12");
		AppendChildNode(Main(), G0);

		// **不用 inspect.snapshot**：实测它会把 daemon 拖死——
		// 该 op 返回 ~148KB 载荷，生成期间请求队列不响应，
		// 连 service.ping 都超时（daemon 假死，只能重启）。
		// 这是 daemon 侧的性能问题，不该由界面层绕过而假装没发生，
		// 所以这里改用 inspect.contexts（14.4KB，稳定），
		// 并在界面与日志里都说明来源差异。
		Element Warn;
		MakeContainer(Warn, K::TextWrapped, "cases.snapnote",
			"注意：inspect.snapshot 会拖死 daemon（148KB 载荷），"
			"本页改用 inspect.contexts。运行状态字段暂缺。");
		AppendChildNode(Main(), Warn);

		Element G1;
		MakeContainer(G1, K::Dummy, "cases.g1", "");
		AddNodeAttr(G1, "w", "0");
		AddNodeAttr(G1, "h", "10");
		AppendChildNode(Main(), G1);

		// 语境表单独取（inspect.contexts 返回数组，适合表格）
		{
			Element G;
			MakeContainer(G, K::Dummy, "cases.g1", "");
			AddNodeAttr(G, "w", "0");
			AddNodeAttr(G, "h", "12");
			AppendChildNode(Main(), G);

			Element Head;
			MakeContainer(Head, K::SeparatorText, "cases.ctx.head", "// 语境");
			AppendChildNode(Main(), Head);

			DataOutcome Cx = FetchTable("inspect.contexts", ExchangeDir);
			printf("QaGui: %s\n", Cx.Message.c_str());
			fflush(stdout);
			Element St1;
			MakeContainer(St1, K::Text, "cases.ctx.count", Cx.Message);
			AppendChildNode(Main(), St1);
			if (Cx.Ok) {
				Element TD, TR, U;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = 3;
				UIntNewElementOrderFunction(U, TD);
				ReleaseElementFunction(EmptyElement, U);
				{
					auto SetS = [](Element& E, const std::string& S) {
						ZeroElementFunction(EmptyElement, E);
						Element L;
						NewUIntElementFunction(EmptyElement, L);
						GetUIntElement(L) = (unsigned int)S.size() + 1;
						ResizeElementFunction(L, E);
						ReleaseElementFunction(EmptyElement, L);
						memcpy_s(E.KeySpace, E.Size, S.c_str(), S.size() + 1);
					};
					SetS(GetEleOrder(TD, 0), "cases.ctx.table");
					SetS(GetEleOrder(TD, 1), Cx.Dsv);
					SetS(GetEleOrder(TD, 2), "");
				}
				ZeroElementFunction(EmptyElement, TR);
				if (CallUi("UiFrameFromTable", TD, TR) && TR.KeySpace != nullptr) {
					AppendChildNode(Main(), TR);
				}
				else if (TR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, TR);
				for (int S2 = 0; S2 < 3; S2++)
					ZeroElementFunction(EmptyElement, GetEleOrder(TD, S2));
				ReleaseElementFunction(EmptyElement, TD);
			}
		}
		return true;
	}

	// ===== 03 解决方案页 =====
	// 对齐前端 #view-solutions：左侧方案库 + 右侧 .lan 源码。
	// 数据：ws.sol.list{context} —— 无 context 时返回空，所以先取一个可用语境。
	bool BuildSolutionsPage(const DashData& D, QaGuiApp::State& St,
		const std::string& ExchangeDir, Element& Out)
	{
		BeginPage(D, St, ExchangeDir, "解决方案 · 内核控制台", Out);
		if (PageMain(Out) == nullptr) return true;
		auto Main = [&Out]() -> Element& { return *PageMain(Out); };

		// 数据源对齐前端：直接扫 KRS/Data/KRS_Solution 下的 .lan/.pi。
		// 不用 ws.sol.list —— 那个 op 枚举的是**归档对象**，实测 context=3
		// 返回 277 条且混入大量非方案对象，既慢（每次 200~470ms）又不准。
		// 目录里实际是 90 份方案（180 个 .lan/.pi 文件），与前端同源。
		std::vector<QaGuiApp::SolutionItem> Sols =
			QaGuiApp::ScanSolutions("..\\..\\KRS\\Data\\KRS_Solution");
		printf("QaGui: solutions scanned=%u\n", (unsigned int)Sols.size());
		fflush(stdout);

		Element H;
		MakeContainer(H, K::TextSized, "sol.title", "解决方案");
		AddNodeAttr(H, "size", "28");
		AddNodeAttr(H, "accent", "1");
		AppendChildNode(Main(), H);

		Element Note;
		MakeContainer(Note, K::TextWrapped, "sol.note",
			"来源：KRS/Data/KRS_Solution 目录（与前端 /solutions 同源）。"
			"同名 .lan + .pi 归并为一份方案。");
		AppendChildNode(Main(), Note);

		Element G0;
		MakeContainer(G0, K::Dummy, "sol.g0", "");
		AddNodeAttr(G0, "w", "0");
		AddNodeAttr(G0, "h", "10");
		AppendChildNode(Main(), G0);

		Element St1;
		MakeContainer(St1, K::Text, "sol.count",
			"共 " + std::to_string(Sols.size()) + " 份方案");
		AppendChildNode(Main(), St1);

		if (Sols.empty()) {
			Element Em;
			MakeContainer(Em, K::TextWrapped, "sol.empty",
				"未在 KRS/Data/KRS_Solution 下发现 .lan/.pi 脚本。");
			AppendChildNode(Main(), Em);
			return true;
		}

		// 选中项：St.SolSel 是下标，越界则回到 0
		if (St.SolSel >= Sols.size()) St.SolSel = 0;

		// 工作区主体：**直接显示选中方案的 .lan 内容**。
		// 原先右侧先放一整张 90 行的方案表，把源码挤到很下面，
		// 用户看不到「选中方案的 .lan」——那正是本页的主要用途。
		// 现在方案清单只在左侧栏（那是导航），右侧就是源码。
		{
			const QaGuiApp::SolutionItem& Cur = Sols[St.SolSel];

			// 头部：方案名 + 组成 + 大小
			Element Dh;
			MakeContainer(Dh, K::TextSized, "sol.dhead", Cur.Stem);
			AddNodeAttr(Dh, "size", "22");
			AddNodeAttr(Dh, "accent", "1");
			AppendChildNode(Main(), Dh);

			std::string Meta = "   ";
			if (!Cur.LanPath.empty()) Meta += ".lan";
			if (!Cur.PiPath.empty()) {
				if (!Cur.LanPath.empty()) Meta += " + ";
				Meta += ".pi";
			}
			Meta += "   " + std::to_string(Cur.Size) + " B";
			Meta += "   第 " + std::to_string(St.SolSel + 1) + "/" +
				std::to_string(Sols.size()) + " 份";
			Element Me;
			MakeContainer(Me, K::Text, "sol.dmeta", Meta);
			AppendChildNode(Main(), Me);

			Element Dg;
			MakeContainer(Dg, K::Dummy, "sol.dg", "");
			AddNodeAttr(Dg, "w", "0");
			AddNodeAttr(Dg, "h", "8");
			AppendChildNode(Main(), Dg);

			// .lan 源码：优先 lan，没有则退回 pi，两者都没有才报缺
			std::string Path = !Cur.LanPath.empty() ? Cur.LanPath : Cur.PiPath;
			std::string Src = QaGuiApp::ReadWholeFile(Path);
			if (Src.empty()) {
				Element Em;
				MakeContainer(Em, K::TextWrapped, "sol.dempty",
					"该方案没有 .lan 内容（或读取失败）：" + Path);
				AddNodeAttr(Em, "accent", "1");
				AppendChildNode(Main(), Em);
			}
			else {
				Element Cap2;
				MakeContainer(Cap2, K::Text, "sol.dcaption",
					std::string(Cur.LanPath.empty() ? "// .pi 内容" : "// .lan 内容") +
					"   " + std::to_string(Src.size()) + " 字节");
				AppendChildNode(Main(), Cap2);

				// 上限 60000 字符：多行框是只读展示，太长会拖慢每帧渲染。
				const size_t Cap = 60000;
				if (Src.size() > Cap) {
					Src.resize(Cap);
					Src += "\n…（已截断，完整内容请查看源文件）";
				}
				Element Ed;
				MakeContainer(Ed, K::InputMultiline, "sol.dsrc", Src);
				AddNodeAttr(Ed, "w", "900");
				AddNodeAttr(Ed, "h", "520");
				AddNodeAttr(Ed, "cap", "131072");
				AppendChildNode(Main(), Ed);
			}
		}
		return true;
	}

	// ===== 05 工作区页 =====
	// 对齐前端 #view-workspace：活动栏 + 编辑器 + 底部面板。
	// 编辑器要多行输入框（ImGui::InputTextMultiline），本轮尚未补该原语，
	// 所以先给「只读展示 + 明确的待办说明」，不假装可编辑。
	bool BuildWorkspacePage(const DashData& D, QaGuiApp::State& St,
		const std::string& ExchangeDir, Element& Out)
	{
		BeginPage(D, St, ExchangeDir, "工作区 · 内核控制台", Out);
		if (PageMain(Out) == nullptr) return true;
		auto Main = [&Out]() -> Element& { return *PageMain(Out); };

		Element H;
		MakeContainer(H, K::TextSized, "ws.title", "工作区");
		AddNodeAttr(H, "size", "28");
		AddNodeAttr(H, "accent", "1");
		AppendChildNode(Main(), H);

		Element G0;
		MakeContainer(G0, K::Dummy, "ws.g0", "");
		AddNodeAttr(G0, "w", "0");
		AddNodeAttr(G0, "h", "10");
		AppendChildNode(Main(), G0);

		// 快照列表：ws.snapshots 是只读数据，直接列出来
		{
			Element Head;
			MakeContainer(Head, K::SeparatorText, "ws.snap.head", "// 工作区快照");
			AppendChildNode(Main(), Head);

			DataOutcome Dt = FetchTable("ws.snapshots", ExchangeDir);
			printf("QaGui: %s\n", Dt.Message.c_str());
			fflush(stdout);
			Element St1;
			MakeContainer(St1, K::Text, "ws.snap.count", Dt.Message);
			AppendChildNode(Main(), St1);
			if (Dt.Ok) {
				Element TD, TR, U;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = 3;
				UIntNewElementOrderFunction(U, TD);
				ReleaseElementFunction(EmptyElement, U);
				{
					auto SetS = [](Element& E, const std::string& S) {
						ZeroElementFunction(EmptyElement, E);
						Element L;
						NewUIntElementFunction(EmptyElement, L);
						GetUIntElement(L) = (unsigned int)S.size() + 1;
						ResizeElementFunction(L, E);
						ReleaseElementFunction(EmptyElement, L);
						memcpy_s(E.KeySpace, E.Size, S.c_str(), S.size() + 1);
					};
					SetS(GetEleOrder(TD, 0), "ws.snap.table");
					SetS(GetEleOrder(TD, 1), Dt.Dsv);
					SetS(GetEleOrder(TD, 2), "");
				}
				ZeroElementFunction(EmptyElement, TR);
				if (CallUi("UiFrameFromTable", TD, TR) && TR.KeySpace != nullptr) {
					AppendChildNode(Main(), TR);
				}
				else if (TR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, TR);
				for (int S2 = 0; S2 < 3; S2++)
					ZeroElementFunction(EmptyElement, GetEleOrder(TD, S2));
				ReleaseElementFunction(EmptyElement, TD);
			}
		}

		Element G1;
		MakeContainer(G1, K::Dummy, "ws.g1", "");
		AddNodeAttr(G1, "w", "0");
		AddNodeAttr(G1, "h", "14");
		AppendChildNode(Main(), G1);

		// 脚本编辑器：尚未移植，明确说明缺什么能力
		{
			Element Head;
			MakeContainer(Head, K::SeparatorText, "ws.editor.head", "// 脚本编辑器");
			AppendChildNode(Main(), Head);

			Element N;
			MakeContainer(N, K::TextWrapped, "ws.editor.note",
				"脚本编辑器尚未移植：需要多行文本输入原语（InputTextMultiline）"
				"与语法高亮。当前只读展示工作区快照。");
			AppendChildNode(Main(), N);
		}
		return true;
	}

	// ===== 未移植页面的占位 =====

	// 明确写出「这一页还没做」以及它原本是什么，

	// 比画一个空白页更诚实——空白页会让人以为「加载失败」。

	bool BuildStubPage(const DashData& D, QaGuiApp::State& St,
		const std::string& ExchangeDir,
		const char* Key, const char* Title, const char* Note, Element& Out)

	{

		BeginPage(D, St, ExchangeDir, Title, Out);

		if (PageMain(Out) == nullptr) return false;

		auto Main = [&Out]() -> Element& { return *PageMain(Out); };



		Element H;

		MakeContainer(H, K::TextSized, std::string(Key) + ".title", Title);

		AddNodeAttr(H, "size", "28");

		AddNodeAttr(H, "accent", "1");

		AppendChildNode(Main(), H);



		Element G;

		MakeContainer(G, K::Dummy, std::string(Key) + ".g", "");

		AddNodeAttr(G, "w", "0");

		AddNodeAttr(G, "h", "12");

		AppendChildNode(Main(), G);



		Element N;

		MakeContainer(N, K::TextWrapped, std::string(Key) + ".note", Note);

		AppendChildNode(Main(), N);



		Element G2;

		MakeContainer(G2, K::Dummy, std::string(Key) + ".g2", "");

		AddNodeAttr(G2, "w", "0");

		AddNodeAttr(G2, "h", "10");

		AppendChildNode(Main(), G2);



		Element W;

		MakeContainer(W, K::TextWrapped, std::string(Key) + ".todo",

			"这一页尚未移植。已可用的页面：仪表盘（01）、知识库（02）。");

		AppendChildNode(Main(), W);

		return true;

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















	// ===== 统一的页面构造入口 =====

	// 初始启动与「点击后重建」必须走同一个函数：

	// 两条路径各写一份的话，切换页面时用到的数据/高亮必然与首次打开不一致，

	// 而且这种偏差只在实际点击时才暴露。

	//

	// 返回 false 表示页面没能建成（保留旧树）。

	// 处理图谱页的画布交互（缩放/平移/点选）。
	// 返回 true 表示交互状态变了、需要重建树。
	//
	// **为什么独立出来**：图谱页原本每帧重建树来读画布输入，但重建 338 个
	// 树节点要 70~104ms（约 2570 次 Element 分配，AddNodeAttr 每次新建
	// 整个 Attrs 数组并拷贝已有元素，是 O(n)），帧率掉到 10fps。
	// 而输入本身**不改变树的内容**——它只改 GraphZoom/Pan/SelSi 这几个
	// 状态值，状态的消费方是下一帧的绘制。所以把这段挪到主循环每帧跑，
	// 建树只在状态真的变化时才做。
	bool ProcessGraphInput(QaGuiApp::State& St, bool (*CallUi)(const char*, Element&, Element&))
	{
		if (St.Page != "kbase" || St.KbMode != "graph" || St.ImCtx == 0) return false;
		if (St.GraphPos.empty()) return false;

		Element ID, IR;
		ZeroElementFunction(EmptyElement, ID);
		ZeroElementFunction(EmptyElement, IR);
		{
			Element X;
			NewUIntElementFunction(EmptyElement, X);
			GetUIntElement(X) = 1;
			UIntNewElementOrderFunction(X, ID);
			ReleaseElementFunction(EmptyElement, X);
		}
		{
			Element X;
			NewUIntElementFunction(EmptyElement, X);
			GetUIntElement(X) = St.ImCtx;
			GetEleOrder(ID, 0) &= X;
		}

		bool Changed = false;
		if (CallUi("ImGuiCanvasInput", ID, IR) && IR.KeySpace != nullptr &&
			GetEleOrderSize(IR) >= 7) {
			Element& B0 = GetEleOrder(IR, 0);
			bool Hovered = (B0.KeySpace && B0.Size > 0 && GetBoolElement(B0));
			double V[5] = { 0, 0, 0, 0, 0 };
			for (int K = 0; K < 5; K++) {
				Element& E2 = GetEleOrder(IR, K + 1);
				if (E2.KeySpace && E2.Size == sizeof(double))
					memcpy(&V[K], E2.KeySpace, sizeof(double));
			}
			Element& C0 = GetEleOrder(IR, 6);
			bool Clicked = (C0.KeySpace && C0.Size >= 4 && GetUIntElement(C0) != 0);
			double MX = V[0], MY = V[1], DX = V[2], DY = V[3], Wh = V[4];
			double NodeR = St.GraphNodeR;

			// 与绘制用的 ToScreen 保持完全一致的变换，否则命中会偏。
			auto ToScreen = [&](double X, double Y) -> std::pair<double, double> {
				double Cxd = 410.0, Cyd = 260.0;	// 画布中心（820×520 / 2）
				double Lx = St.GraphOffX + X * St.GraphLayoutScale;
				double Ly = St.GraphOffY + Y * St.GraphLayoutScale;
				return { Cxd + (Lx - Cxd) * St.GraphZoom + St.GraphPanX,
						Cyd + (Ly - Cyd) * St.GraphZoom + St.GraphPanY };
			};

			if (Hovered && Wh != 0.0) {
				double Old = St.GraphZoom;
				St.GraphZoom *= (Wh > 0 ? 1.1 : 0.9);
				if (St.GraphZoom < 0.2) St.GraphZoom = 0.2;
				if (St.GraphZoom > 5.0) St.GraphZoom = 5.0;
				if (St.GraphZoom != Old) Changed = true;
			}
			if (Hovered && Clicked) {
				double Best = 1e18;
				unsigned int BestSi = 0;
				double Thr = (NodeR + 14.0) * (St.GraphZoom < 1 ? 1.0 : St.GraphZoom);
				for (auto& KV : St.GraphPos) {
					auto P = ToScreen(KV.second.first, KV.second.second);
					double Ex = P.first - MX, Ey = P.second - MY;
					double Dd = sqrt(Ex * Ex + Ey * Ey);
					if (Dd < Thr && Dd < Best) { Best = Dd; BestSi = KV.first; }
				}
				if (BestSi != 0) {
					St.GraphSelSi = (St.GraphSelSi == BestSi) ? 0 : BestSi;
					Changed = true;
				}
			}
			if (Hovered && (DX != 0.0 || DY != 0.0)) {
				St.GraphPanX += DX;
				St.GraphPanY += DY;
				Changed = true;
			}
		}
		ZeroElementFunction(EmptyElement, GetEleOrder(ID, 0));
		ReleaseElementFunction(EmptyElement, ID);
		if (IR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, IR);
		// 交互状态变化才打印（回归判据）
		{
			static double Lz = -1.0, Lx = 0.0, Ly = 0.0;
			static unsigned int Ls = 0xFFFFFFFFu;
			if (St.GraphZoom != Lz || St.GraphPanX != Lx || St.GraphPanY != Ly ||
				St.GraphSelSi != Ls) {
				Lz = St.GraphZoom; Lx = St.GraphPanX; Ly = St.GraphPanY;
				Ls = St.GraphSelSi;
				fprintf(stderr, "[GIN] zoom=%.2f pan=(%.1f,%.1f) sel=%u%c",
					St.GraphZoom, St.GraphPanX, St.GraphPanY, St.GraphSelSi, 10);
				fflush(stderr);
			}
		}
		return Changed;
	}

	bool BuildPage(QaGuiApp::State& St, const std::string& ExchangeDir,

		const std::vector<std::string>& OpList, Element& Out)

	{

		if (!OpList.empty()) {

			// --op 模式：纯数据页（调试/验收用），不套页面外壳

			Element RootOut;

			ZeroElementFunction(EmptyElement, RootOut);

			MakeEmptyRoot(RootOut, "datapanel");

			Element Tabs;

			ZeroElementFunction(EmptyElement, Tabs);

			MakeContainer(Tabs, 21 /*Tabs*/, "tabs", "数据");

			unsigned int Pages = 0;

			for (const auto& Op : OpList) {

				std::string LinkSpec;

				if (Op == "kbase.list") LinkSpec = "name:kb.open:";

				DataOutcome Dt = FetchTable(Op, ExchangeDir);

				if (!LinkSpec.empty()) Dt.LinkSpec = LinkSpec;

				printf("QaGui: %s\n", Dt.Message.c_str());

				fflush(stdout);

				Element Page;

				ZeroElementFunction(EmptyElement, Page);

				BuildDataPage(Op, Op, Dt, Page);

				if (Page.KeySpace != nullptr) { AppendChildNode(Tabs, Page); Pages++; }

			}

			if (Pages == 0) {

				if (Tabs.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Tabs);

				ReleaseElementFunction(EmptyElement, RootOut);

				return false;

			}

			Element Panel;

			ZeroElementFunction(EmptyElement, Panel);

			MakeContainer(Panel, 1 /*Panel*/, "data.panel", "Q_A 数据");

			AppendChildNode(Panel, Tabs);

			AppendToRoot(RootOut, Panel);

			Out &= RootOut;

			return true;

		}



		// 取一次 daemon 数据：仪表盘与知识库页都要用它

		DashData Dd;

		{

			DataOutcome Ping = FetchTable("kbase.list", ExchangeDir);

			Dd.Linked = Ping.Ok;

			Dd.LinkMsg = Ping.Ok ? ("数据取自 " + ExchangeDir) : Ping.Message;

			Dd.Endpoint = "KRS/Service_Exchange";

			if (Ping.Ok) {

				ParseDash(Ping.Dsv, Dd);

				St.KbIndex = QaGuiApp::ParseKbIndex(Ping.Dsv);

			}

		}

		printf("QaGui: page=%s linked=%d kb=%u obj=%u\n",

			St.Page.c_str(), (int)Dd.Linked, Dd.KbCount, Dd.ObjTotal);

		fflush(stdout);




		bool Ok = false;

		if (St.Page == "kbase") {

			Ok = BuildKbasePage(Dd, St, ExchangeDir, Out);

		}

		else if (St.Page == "solutions") {

			Ok = BuildSolutionsPage(Dd, St, ExchangeDir, Out);

		}

		else if (St.Page == "cases") {

			Ok = BuildCasesPage(Dd, St, ExchangeDir, Out);

		}

		else if (St.Page == "workspace") {

			Ok = BuildWorkspacePage(Dd, St, ExchangeDir, Out);

		}

		else {

			Ok = BuildDashboard(Dd, St, ExchangeDir, Out);

		}

		return Ok;

	}





int main(int argc, char** argv)







{
	// 控制台按 UTF-8 输出。宿主与应用全程用 UTF-8（源码 /utf-8、KRS 归档已归一化），
	// 但控制台默认代码页是 936(GBK)，把 UTF-8 字节当 GBK 解释就成了乱码。
	// 必须在第一行 printf 之前设置，否则首行仍会乱。
	SetConsoleOutputCP(CP_UTF8);
	SetConsoleCP(CP_UTF8);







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

	// --wheel <dx>:<dy>@<frame>：指定帧注入一次滚轮，用于自动验证画布缩放。
	// 缩放是画布交互里唯一「只看 State 数值就能判定」的量，用它做回归探针。
	double WheelDy = 0.0;
	unsigned int WheelFrame = 0;
	double WheelMx = 700.0;
	double WheelMy = 450.0;
	// --drag x1,y1>x2,y2@frame：按住并移动，验证平移与点选。
	double DragX1 = 0.0, DragY1 = 0.0, DragX2 = 0.0, DragY2 = 0.0;
	unsigned int DragFrame = 0xFFFFFFFFu;
	bool DragOn = false;







	std::string ExchangeDir = "..\\..\\KRS\\Service_Exchange";
	// --delegate <key>：界面由内核脚本构造（页面树脚本化后的目标路径）。
	// 不给则沿用 C++ 建树；--build-cpp 可显式钉住旧路径作回退。
	std::string DelegateKey;
	bool ForceCppBuild = false;
	// 泵的轮数上限与最小间隔：轮数给泵一个确定终止条件（与方案侧帧数门控同构）。
	unsigned int PumpRounds = 400;
	unsigned int PumpIntervalMs = 30;
	// --frames：headless 下的帧数（默认 5）。委托模式要留足泵推进的时间。
	unsigned int HeadlessFrames = 0;
	// --frame-sleep：headless 每帧后的休眠毫秒数。headless 没有 vsync，
	// 不给间隔时 300 帧不到 200ms 就跑完，后台泵根本来不及推进。
	unsigned int HeadlessFrameSleepMs = 0;







	for (int I = 1; I < argc; I++) {







		std::string A(argv[I]);







		if (A == "--headless") Headless = true;







		if (A == "--spec" && I + 1 < argc) SpecFile = argv[++I];







		if (A == "--op" && I + 1 < argc) OpList.push_back(argv[++I]);







		if (A == "--exchange" && I + 1 < argc) ExchangeDir = argv[++I];
		if (A == "--delegate" && I + 1 < argc) DelegateKey = argv[++I];
		if (A == "--build-cpp") ForceCppBuild = true;
		if (A == "--pump-rounds" && I + 1 < argc) PumpRounds = (unsigned int)atoi(argv[++I]);
		if (A == "--pump-interval" && I + 1 < argc) PumpIntervalMs = (unsigned int)atoi(argv[++I]);
		if (A == "--frames" && I + 1 < argc) HeadlessFrames = (unsigned int)atoi(argv[++I]);
		if (A == "--frame-sleep" && I + 1 < argc) HeadlessFrameSleepMs = (unsigned int)atoi(argv[++I]);







		if (A == "--link" && I + 1 < argc) LinkCmds.push_back(argv[++I]);







		if (A == "--click" && I + 1 < argc) ClickAt = argv[++I];







		if (A == "--click-id" && I + 1 < argc) ClickId = argv[++I];

		if (A == "--drag" && I + 1 < argc) {
			double X1 = 0, Y1 = 0, X2 = 0, Y2 = 0;
			unsigned int Fr = 0;
			if (sscanf_s(argv[++I], "%lf,%lf>%lf,%lf@%u", &X1, &Y1, &X2, &Y2, &Fr) == 5) {
				DragX1 = X1; DragY1 = Y1; DragX2 = X2; DragY2 = Y2;
				DragFrame = Fr; DragOn = true;
			}
		}
		if (A == "--wheel" && I + 1 < argc) {
			double Dy = 0.0;
			unsigned int Fr = 0;
			if (sscanf_s(argv[++I], "%lf@%u", &Dy, &Fr) == 2) {
				WheelDy = Dy;
				WheelFrame = Fr;
			}
			double Mx = 0.0, My = 0.0;
			if (sscanf_s(argv[I], "%*[^@]@%*u@%lf@%lf", &Mx, &My) == 2) {
				WheelMx = Mx;
				WheelMy = My;
			}
		}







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















	// 界面状态在这里声明：页面构造（BuildDashboard/BuildKbasePage…）要用它，

	// 位置必须早于建上下文之后的那一段。

	QaGuiApp::State AppState;



	unsigned int Ctx = InitGui(1280, 800, "Q_A 图形界面");







	printf("QaGui: imgui ctx=%u\n", Ctx);







	fflush(stdout);







	if (Ctx == 0) return 1;















	// 复刻前端视觉：建上下文之后、第一帧之前应用配色与间距。







	// 顺序不能反——ImGui 在渲染时才读这些值，







	// 建上下文之前的设置会被默认样式覆盖。







	ApplyFrontendTheme(Ctx);
	AppState.ImCtx = Ctx;















	// 预置命令在建树之前应用：--link 的语义就是「启动时就在这一页」，

	// 若放在建树之后，首次渲染仍是旧页，--link 等于没生效。

	for (const auto& Cmd : LinkCmds) {

		if (!QaGuiApp::ApplyCommand(AppState, Cmd)) {

			printf("QaGui: 预置命令未生效：%s\n", Cmd.c_str());

			fflush(stdout);

		}

	}



	// 建界面树：有 --spec 就从 DSL 文件构造，否则用内置 IDE 框架







	// ===== 内核委托：递交任务 + 后台泵 =====
	// 页面树脚本化后界面由内核方案构造，QaGui 只递交与渲染。
	// 泵在后台线程：sandbox.step 单次约 164ms，放进渲染帧会把帧率钉死在 6FPS。
	bool DelegateOn = !DelegateKey.empty() && !ForceCppBuild;
	QaGuiDelegate::Pump DelegatePump;
	// 初值取 0xFFFFFFFF：泵的第一轮是 1，用 0 做初值会让「首帧不重建」，
	// 界面停在「等待方案展开」直到第二轮（实测就是这个：drawn=5 恒定）。
	unsigned int DelegateRound = 0xFFFFFFFFu;
	// 由泵快照生成界面树；返回 false 表示这一屏还画不出来。
	auto BuildDelegateTree = [&](Element& Out) -> bool {
		return QaGuiDelegate::BuildTreeFromSnapshot(CallUi, PutStr, DelegatePump.Get(), DelegateKey, Out);
	};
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







			// 默认页 = 复刻前端的「01 仪表盘」。







			// 之前默认画 UiFrameIde 骨架（4 个重叠窗口、面板全折叠），







			// 双击启动只看到一片空白——那不是「骨架」，是没画东西。







			// 现在先取一次 daemon 数据（取不到也照样画，只是显示 OFFLINE），







			// 因为仪表盘的核心信息就是「连没连上、有多少东西」。







			if (DelegateOn) Ok = BuildDelegateTree(R);
		else Ok = BuildPage(AppState, ExchangeDir, OpList, R);







		}







		printf("QaGui: tree %s\n", Ok ? "built" : "FAILED");







		fflush(stdout);







		// **必须 &= 移交，不能 |=**



		// |= 只是视图（浅绑定），下一行 Release(R) 会释放同一块缓冲，



		// Tree 立刻悬垂——之后第一次真正读它就 segfault。



		// 这正是本仓库反复踩到的坑（见 AGENTS.md「元素所有权」）：



		// --spec 分支一直没崩，是因为 headless 下 drawn=0 从未解引用那块内存，



		// 属于「碰巧没崩」，不是「没问题」。



		Tree &= R;	// 移交：R 变空，不再二次释放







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













	// 委托模式：递交任务并起泵。必须早于建首棵树，否则首帧只能显示「等待展开」。
	if (DelegateOn) {
		QaGuiSvc::Call(ExchangeDir, "sandbox.inspire.start", {}, 30000);
		bool Posted = false;
		if (!DelegatePump.Post(ExchangeDir, DelegateKey, Posted)) {
			printf("QaGui: 委托投递失败（键未注册？先 sandbox.task.register %s）\n",
			DelegateKey.c_str());
			fflush(stdout);
		}
		else {
			DelegatePump.Start(ExchangeDir, DelegateKey, PumpRounds, PumpIntervalMs);
		}
	}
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







	const unsigned int Frames = Headless
		? (HeadlessFrames > 0 ? HeadlessFrames : (ClickAt.empty() && ClickId.empty() ? 5u : 10u)) : 0u;







	unsigned int N = 0;







	for (;;) {







		{

			Element D, R;







			// 滚轮与光标注入必须在 NewFrame 之前排队（--wheel dy@frame）。
			// 画布缩放需要一个「能自动判定的观测量」，滚轮是唯一入口。
			// 注意：Domain 必须先用 UIntNewElementOrderFunction 建足槽数，
			// 再逐槽填充；只建 1 槽然后往 [1]/[2] 写是越界（读到 0）。
			// 拖拽注入：N==DragFrame 在起点按下，N==DragFrame+1 移到终点。
			// 平移量来自 MouseDelta，所以必须两帧：按下 + 移动。
			if (DragOn && (N == DragFrame || N == DragFrame + 1 || N == DragFrame + 2)) {
				// 三帧：按下 → 移到终点 → 松开。
				// 点击判定已改为「松开时比总位移」，只发按下+移动**永远不会**
				// 触发选中——前两帧不会有任何点击被识别。
				double Px = (N == DragFrame) ? DragX1 : DragX2;
				double Py = (N == DragFrame) ? DragY1 : DragY2;
				Element DD2, DR2;
				ZeroElementFunction(EmptyElement, DR2);
				{
					Element MU2;
					NewUIntElementFunction(EmptyElement, MU2);
					GetUIntElement(MU2) = 3;
					UIntNewElementOrderFunction(MU2, DD2);
					ReleaseElementFunction(EmptyElement, MU2);
				}
				{
					Element H2;
					NewUIntElementFunction(EmptyElement, H2);
					GetUIntElement(H2) = Ctx;
					GetEleOrder(DD2, 0) &= H2;
				}
				{
					double V2[2] = { Px, Py };
					for (int I2 = 0; I2 < 2; I2++) {
						Element X2;
						NewUIntElementFunction(EmptyElement, X2);
						GetUIntElement(X2) = (unsigned int)sizeof(double);
						ResizeElementFunction(X2, GetEleOrder(DD2, I2 + 1));
						ReleaseElementFunction(EmptyElement, X2);
						memcpy_s(GetEleOrder(DD2, I2 + 1).KeySpace, sizeof(double), &V2[I2], sizeof(double));
					}
				}
				if (N == DragFrame + 2) CallUi("ImGuiInjectRelease", DD2, DR2);
				else CallUi("ImGuiInjectClick", DD2, DR2);
				ZeroElementFunction(EmptyElement, GetEleOrder(DD2, 1));
				ZeroElementFunction(EmptyElement, GetEleOrder(DD2, 2));
				ReleaseElementFunction(EmptyElement, DD2);
				if (DR2.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, DR2);
				fprintf(stderr, "[DRG] frame=%u pos=(%.0f,%.0f)%c", N, Px, Py, 10);
				fflush(stderr);
			}

			if (WheelDy != 0.0 && N == WheelFrame) {
				Element WD, WR;
				ZeroElementFunction(EmptyElement, WR);
				{
					Element MU;
					NewUIntElementFunction(EmptyElement, MU);
					GetUIntElement(MU) = 2;
					UIntNewElementOrderFunction(MU, WD);
					ReleaseElementFunction(EmptyElement, MU);
				}
				{
					Element H;
					NewUIntElementFunction(EmptyElement, H);
					GetUIntElement(H) = Ctx;
					GetEleOrder(WD, 0) &= H;
				}
				{
					Element XW;
					NewUIntElementFunction(EmptyElement, XW);
					GetUIntElement(XW) = (unsigned int)sizeof(double);
					ResizeElementFunction(XW, GetEleOrder(WD, 1));
					ReleaseElementFunction(EmptyElement, XW);
					memcpy_s(GetEleOrder(WD, 1).KeySpace, sizeof(double), &WheelDy, sizeof(double));
				}
				CallUi("ImGuiInjectWheel", WD, WR);
				ZeroElementFunction(EmptyElement, GetEleOrder(WD, 1));
				ReleaseElementFunction(EmptyElement, WD);
				if (WR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, WR);

				// 光标必须落在画布内，否则 IsItemHovered() 为假，滚轮不生效。
				Element MD, MR;
				ZeroElementFunction(EmptyElement, MR);
				{
					Element MU;
					NewUIntElementFunction(EmptyElement, MU);
					GetUIntElement(MU) = 3;
					UIntNewElementOrderFunction(MU, MD);
					ReleaseElementFunction(EmptyElement, MU);
				}
				{
					Element H;
					NewUIntElementFunction(EmptyElement, H);
					GetUIntElement(H) = Ctx;
					GetEleOrder(MD, 0) &= H;
				}
				{
					double V[2] = { WheelMx, WheelMy };
					for (int I = 0; I < 2; I++) {
						Element X;
						NewUIntElementFunction(EmptyElement, X);
						GetUIntElement(X) = (unsigned int)sizeof(double);
						ResizeElementFunction(X, GetEleOrder(MD, I + 1));
						ReleaseElementFunction(EmptyElement, X);
						memcpy_s(GetEleOrder(MD, I + 1).KeySpace, sizeof(double), &V[I], sizeof(double));
					}
				}
				CallUi("ImGuiInjectClick", MD, MR);
				ZeroElementFunction(EmptyElement, GetEleOrder(MD, 1));
				ZeroElementFunction(EmptyElement, GetEleOrder(MD, 2));
				ReleaseElementFunction(EmptyElement, MD);
				if (MR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, MR);
				fprintf(stderr, "[WHL] frame=%u dy=%.2f at=(%.0f,%.0f)%c",
					N, WheelDy, WheelMx, WheelMy, 10);
				fflush(stderr);
			}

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







			// 渲染耗时探针（QA_FRAME_TIME=1）。
			// 「卡顿」要拆开看：建树（含 daemon 调用）/ 渲染 / Present 三段，
			// 哪段慢决定了修法完全不同。只看总帧率无法定位。
			LARGE_INTEGER TF; QueryPerformanceFrequency(&TF);
			LARGE_INTEGER TR0; QueryPerformanceCounter(&TR0);
			CallUi("UiRenderTree", D, R);
			LARGE_INTEGER TR1; QueryPerformanceCounter(&TR1);
			{
				char FT[8] = { 0 };
				GetEnvironmentVariableA("QA_FRAME_TIME", FT, (DWORD)sizeof(FT));
				if (FT[0] == '1') {
					static LARGE_INTEGER LastT = { 0 };
					double RenderMs = (double)(TR1.QuadPart - TR0.QuadPart) * 1000.0 / (double)TF.QuadPart;
				double FrameMs = LastT.QuadPart ? ((double)(TR1.QuadPart - LastT.QuadPart) * 1000.0 / (double)TF.QuadPart) : 0.0;
					LastT = TR1;
					fprintf(stderr, "[FT] frame=%.1fms render=%.1fms%c", FrameMs, RenderMs, 10);
					fflush(stderr);
				}
			}







			unsigned int Drawn = 0, Skipped = 0;







			if (R.KeySpace != nullptr && GetEleOrderSize(R) >= 2) {







				Element& A = GetEleOrder(R, 0);







				if (A.KeySpace && A.Size >= 4) Drawn = GetUIntElement(A);







				Element& B = GetEleOrder(R, 1);







				if (B.KeySpace && B.Size >= 4) Skipped = GetUIntElement(B);







			}







			if (Headless || N == 0) {







				printf("QaGui: frame %u drawn=%u skipped=%u\n", N, Drawn, Skipped);









				// 逐条列出被跳过的 Kind 名：只说「跳了 N 个」等于没说——



				// 必须知道跳的是哪几种，才能判断是「不支持的控件」还是「布局折叠」



				if (Skipped > 0 && R.KeySpace != nullptr && GetEleOrderSize(R) >= 3) {



					Element& SK2 = GetEleOrder(R, 2);



					unsigned int SN = (SK2.KeySpace && SK2.Size % sizeof(Element) == 0)



						? GetEleOrderSize(SK2) : 0;



					printf("QaGui:   skipped kinds:");



					for (unsigned int SI = 0; SI < SN; SI++) {



						Element& SKE = GetEleOrder(SK2, SI);



						if (SKE.KeySpace != nullptr && SKE.Size > 0)



							printf(" %.*s", (int)(SKE.Size - 1), SKE.KeySpace);



					}



					printf("\n");



				}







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







		// 帧内命令处理：任何页面都要处理（导航点击也要生效）。

		// 早先这里套了 if (DataMode)，导致 --op 之外的模式点击导航毫无反应。

		{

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



			// **图谱页必须逐帧重建**。
			// 原因：画布交互（缩放/平移/点选）与字形按需加载都发生在
			// 「渲染树」这一步里；而树只在 Changed 时重建，等于交互永远
			// 只被读一次（首帧），之后鼠标怎么动都没人读——实测滚轮缩放
			// 与拖动平移完全无效。
			// 逐帧重建的代价：125 节点约 338 个节点/帧，可接受；
			// 换来的是真实的交互与字形按需加载。
			// **不再逐帧重建**。逐帧重建的初衷是「让画布输入被读到」，
			// 但输入已缓存在 ContextEntry 里（见 ImGuiCanvasInput 的注释），
			// 建树阶段读到的是上一帧快照——够用，因为交互只改变
			// GraphZoom/Pan/SelSi 这几个状态，而状态的消费方是下一帧的绘制。
			//
			// 代价对比（实测）：338 个树节点每帧重建要 70~104ms，
			// 其中约 2570 次 Element 分配/拷贝/释放（AddNodeAttr 每次
			// 都新建整个 Attrs 数组并拷贝已有元素，O(n)）。
			// 改成「仅状态变化时重建」后，静止时 frame 降到 ~5ms。
			bool GraphLive = false;	// 保留为诊断开关，默认关闭
			// 画布交互每帧处理：它只改 GraphZoom/Pan/SelSi，开销是
			// 「读缓存 + 可能的命中测试」，与树大小无关。
			if (ProcessGraphInput(AppState, CallUi)) Changed = true;
			// 委托模式：泵在后台推进，轮次变了就重建这一屏。
		// 判据取「轮次」而不是逐字段比链：轮次单调，比链内容便宜且不抖动。
		if (DelegateOn) {
			QaGuiDelegate::Snapshot S = DelegatePump.Get();
			if (S.Round != DelegateRound) {
				DelegateRound = S.Round;
				Element NewTree;
				ZeroElementFunction(EmptyElement, NewTree);
				if (BuildDelegateTree(NewTree)) {
					ReleaseElementFunction(EmptyElement, Tree);
					Tree &= NewTree;
				}
				else if (NewTree.KeySpace != nullptr) {
					ReleaseElementFunction(EmptyElement, NewTree);
				}
			}
		}
		if (Changed || GraphLive) {

				Element NewTree;

				ZeroElementFunction(EmptyElement, NewTree);

				if (BuildPage(AppState, ExchangeDir, OpList, NewTree)) {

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
		if (DelegateOn && HeadlessFrameSleepMs > 0) Sleep(HeadlessFrameSleepMs);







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