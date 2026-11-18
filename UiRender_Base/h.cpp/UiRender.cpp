#include"All_UiRender_Base.h"



#include"E_S_M/h.cpp/All_E_S_M.h"



#include<Windows.h>

#include<cstdio>

#include<cstring>

#include<string>

#include<vector>



namespace Q_A {



	// 节点槽位（与 UiFrame 库约定一致；这里重声明避免跨库头依赖）

	namespace UiNodeSlot {

		constexpr unsigned int Kind = 0;

		constexpr unsigned int Id = 1;

		constexpr unsigned int Title = 2;

		constexpr unsigned int Attrs = 3;

		constexpr unsigned int Children = 4;

		constexpr unsigned int Flags = 5;

		constexpr unsigned int OrderNumber = 6;

	}



	namespace UiKindLocal {

		constexpr unsigned int Root = 0;

		constexpr unsigned int Panel = 1;

		constexpr unsigned int Text = 2;

		constexpr unsigned int Button = 3;

		constexpr unsigned int InputText = 4;

		constexpr unsigned int Checkbox = 5;

		constexpr unsigned int SliderInt = 6;

		constexpr unsigned int SliderFloat = 7;

		constexpr unsigned int Separator = 8;

		constexpr unsigned int Row = 9;

		constexpr unsigned int Indent = 10;

		constexpr unsigned int Tree = 11;

		// 期七十七新增：这四个是前端迁移的硬门槛。
		// Table 对应 workspace-browse / kbase.objects 的列表，
		// Tabs 对应插件面板，Splitter 对应 IDE 三栏，ScrollRegion 对应长列表。
		constexpr unsigned int Table = 20;

		constexpr unsigned int Tabs = 21;

		constexpr unsigned int Splitter = 22;

		constexpr unsigned int ScrollRegion = 23;

		// 表格行与标签页：没有这两个，Table 与 Tabs 只能全画在一个格/一页里。
		constexpr unsigned int TableRow = 24;

		constexpr unsigned int TabItem = 25;

	}



	namespace {

		const char* KindName(unsigned int K)

		{

			switch (K) {

			case 0: return "Root";

			case 1: return "Panel";

			case 2: return "Text";

			case 3: return "Button";

			case 4: return "InputText";

			case 5: return "Checkbox";

			case 6: return "SliderInt";

			case 7: return "SliderFloat";

			case 8: return "Separator";

			case 9: return "Row";

			case 10: return "Indent";

			case 11: return "Tree";

			case 20: return "Table";

			case 21: return "Tabs";

			case 22: return "Splitter";

			case 23: return "ScrollRegion";

			case 24: return "TableRow";

			case 25: return "TabItem";

			default: return nullptr;

			}

		}



		unsigned int& LastErr()

		{

			static unsigned int E = UiRenderError::Ok;

			return E;

		}



		unsigned int& TotalRenders()

		{

			static unsigned int N = 0;

			return N;

		}

		unsigned int& TotalDrawn()

		{

			static unsigned int N = 0;

			return N;

		}

		unsigned int& TotalSkipped()

		{

			static unsigned int N = 0;

			return N;

		}



		// 交互命令队列：渲染只入队，不执行业务。

		// 在渲染循环里直接执行会造成递归与状态撕裂。

		std::vector<std::string>& CmdQueue()

		{

			static std::vector<std::string> Q;

			return Q;

		}



		std::string EleStr(Element& E, bool TrimNul = true)

		{

			if (E.KeySpace == nullptr || E.Size == 0) return std::string();

			unsigned int N = E.Size;

			if (TrimNul && N > 0 && E.KeySpace[N - 1] == '\0') N--;

			return std::string(E.KeySpace, N);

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



		unsigned int NodeKind(Element& N)

		{

			if (N.KeySpace == nullptr || GetEleOrderSize(N) <= UiNodeSlot::Kind)

				return UINT_MAX;

			Element& K = GetEleOrder(N, UiNodeSlot::Kind);

			return (K.KeySpace != nullptr && K.Size >= sizeof(unsigned int))

				? GetUIntElement(K) : UINT_MAX;

		}



		unsigned int ChildCount(Element& N)

		{

			if (N.KeySpace == nullptr) return 0;

			Element& Ch = GetEleOrder(N, UiNodeSlot::Children);

			return (Ch.KeySpace != nullptr && Ch.Size % sizeof(Element) == 0)

				? GetEleOrderSize(Ch) : 0;

		}



		// 从 Attrs 取属性值（未命中返回空串）

		std::string Attr(Element& N, const char* Want)

		{

			if (N.KeySpace == nullptr) return std::string();

			Element& A = GetEleOrder(N, UiNodeSlot::Attrs);

			unsigned int AN = (A.KeySpace != nullptr &&

				A.Size % sizeof(Element) == 0) ? GetEleOrderSize(A) : 0;

			for (unsigned int I = 0; I < AN; I++) {

				Element& It = GetEleOrder(A, I);

				if (GetEleOrderSize(It) < 2) continue;

				if (EleStr(GetEleOrder(It, 0)) == Want)

					return EleStr(GetEleOrder(It, 1));

			}

			return std::string();

		}



		// ===== 与 ImGui 原语对接 =====

		// 通过 UMS 按名调用，避免本库直接链接 ImGuiCore。

		// 依赖方向：本库 → UMS（运行期解析），不是静态链接。

		typedef bool (*UmsCallFn)(const char* Name, Element& Domain, Element& Range);

		UmsCallFn gUmsCall = nullptr;



		bool CallImGui(const char* Name, Element& Domain, Element& Range)

		{

			if (gUmsCall == nullptr) return false;

			return gUmsCall(Name, Domain, Range);

		}



		// 构造 {handle, text} 域并调用

		bool Call2(const char* Name, unsigned int Handle, const std::string& Text)

		{

			Element D, R, U;

			NewUIntElementFunction(EmptyElement, U);

			GetUIntElement(U) = 2;

			UIntNewElementOrderFunction(U, D);

			ReleaseElementFunction(EmptyElement, U);

			{

				Element H;

				NewUIntElementFunction(EmptyElement, H);

				GetUIntElement(H) = Handle;

				GetEleOrder(D, 0) &= H;

			}

			PutStr(Text, GetEleOrder(D, 1));

			ZeroElementFunction(EmptyElement, R);

			bool Ok = CallImGui(Name, D, R);

			bool Res = Ok && R.KeySpace != nullptr && R.Size > 0 && GetBoolElement(R);

			if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);

			ZeroElementFunction(EmptyElement, GetEleOrder(D, 0));

			ZeroElementFunction(EmptyElement, GetEleOrder(D, 1));

			ReleaseElementFunction(EmptyElement, D);

			return Res;

		}



		// 构造 {handle} 单槽域

		bool Call1(const char* Name, unsigned int Handle)

		{

			Element D, R, U;

			NewUIntElementFunction(EmptyElement, U);

			GetUIntElement(U) = 1;

			UIntNewElementOrderFunction(U, D);

			ReleaseElementFunction(EmptyElement, U);

			{

				Element H;

				NewUIntElementFunction(EmptyElement, H);

				GetUIntElement(H) = Handle;

				GetEleOrder(D, 0) &= H;

			}

			ZeroElementFunction(EmptyElement, R);

			bool Ok = CallImGui(Name, D, R);

			bool Res = Ok && R.KeySpace != nullptr && R.Size > 0 && GetBoolElement(R);

			if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);

			ZeroElementFunction(EmptyElement, GetEleOrder(D, 0));

			ReleaseElementFunction(EmptyElement, D);

			return Res;

		}

		// Table：{handle, 表名, 列数, flags}
		bool CallTable(unsigned int Handle, const std::string& Id, unsigned int Cols)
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
			PU(0, Handle);
			PutStr(Id.empty() ? std::string("##tbl") : Id, GetEleOrder(D, 1));
			PU(2, Cols);
			PU(3, 3);	// 边框 + 行条纹
			ZeroElementFunction(EmptyElement, R);
			bool Ok = CallImGui("ImGuiTable", D, R);
			bool Res = Ok && R.KeySpace != nullptr && R.Size > 0 && GetBoolElement(R);
			if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 1));
			ReleaseElementFunction(EmptyElement, D);
			return Res;
		}

		// Splitter：{handle, 轴, 厚度, 长度}
		bool CallSplitter(unsigned int Handle, unsigned int Axis, double Thick)
		{
			Element D, R, U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 4;
			UIntNewElementOrderFunction(U, D);
			ReleaseElementFunction(EmptyElement, U);
			{
				Element N;
				NewUIntElementFunction(EmptyElement, N);
				GetUIntElement(N) = Handle;
				GetEleOrder(D, 0) &= N;
				NewUIntElementFunction(EmptyElement, N);
				GetUIntElement(N) = Axis;
				GetEleOrder(D, 1) &= N;
			}
			auto PD = [&](unsigned int Idx, double V) {
				Element N;
				NewUIntElementFunction(EmptyElement, N);
				GetUIntElement(N) = (unsigned int)sizeof(double);
				ResizeElementFunction(N, GetEleOrder(D, Idx));
				ReleaseElementFunction(EmptyElement, N);
				memcpy_s(GetEleOrder(D, Idx).KeySpace, sizeof(double), &V, sizeof(double));
			};
			PD(2, Thick);
			PD(3, 0.0);
			ZeroElementFunction(EmptyElement, R);
			bool Ok = CallImGui("ImGuiSplitter", D, R);
			bool Res = Ok && R.KeySpace != nullptr && R.Size > 0;
			if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 2));
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 3));
			ReleaseElementFunction(EmptyElement, D);
			return Res;
		}

		// ScrollRegion：{handle, 宽, 高, flags}
		bool CallScroll(unsigned int Handle, double W, double H)
		{
			Element D, R, U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 4;
			UIntNewElementOrderFunction(U, D);
			ReleaseElementFunction(EmptyElement, U);
			{
				Element N;
				NewUIntElementFunction(EmptyElement, N);
				GetUIntElement(N) = Handle;
				GetEleOrder(D, 0) &= N;
			}
			auto PD = [&](unsigned int Idx, double V) {
				Element N;
				NewUIntElementFunction(EmptyElement, N);
				GetUIntElement(N) = (unsigned int)sizeof(double);
				ResizeElementFunction(N, GetEleOrder(D, Idx));
				ReleaseElementFunction(EmptyElement, N);
				memcpy_s(GetEleOrder(D, Idx).KeySpace, sizeof(double), &V, sizeof(double));
			};
			PD(1, W);
			PD(2, H);
			{
				Element N;
				NewUIntElementFunction(EmptyElement, N);
				GetUIntElement(N) = 0;
				GetEleOrder(D, 3) &= N;
			}
			ZeroElementFunction(EmptyElement, R);
			bool Ok = CallImGui("ImGuiBeginChild", D, R);
			bool Res = Ok && R.KeySpace != nullptr && R.Size > 0 && GetBoolElement(R);
			if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 1));
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 2));
			ReleaseElementFunction(EmptyElement, D);
			return Res;
		}




		// 布局：按 w/h 属性设置下一个窗口尺寸。
		// 属性缺省或非正数时该项不动（交给 ImGui 默认行为）——把 0 当成
		// 「设成 0 宽」会让窗口缩成一条线，那是最难查的一类「界面空白」。
		// w 与 h 独立判定：IDE 侧栏只声明 w（280px）、底部面板只声明 h（160px），
		// 要求两者齐全等于把这几处声明全部作废。
		void ApplySize(Element& N, unsigned int Handle)
		{
			unsigned int W = 0, H = 0;
			{
				std::string S = Attr(N, "w");
				if (!S.empty()) W = (unsigned int)atoi(S.c_str());
				S = Attr(N, "h");
				if (!S.empty()) H = (unsigned int)atoi(S.c_str());
			}
			if (W == 0 && H == 0) return;
			Element D, R, U, N1, N2;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 3;
			UIntNewElementOrderFunction(U, D);
			ReleaseElementFunction(EmptyElement, U);
			{
				Element H1;
				NewUIntElementFunction(EmptyElement, H1);
				GetUIntElement(H1) = Handle;
				GetEleOrder(D, 0) &= H1;
			}
			NewUIntElementFunction(EmptyElement, N1);
			GetUIntElement(N1) = W;
			GetEleOrder(D, 1) &= N1;
			NewUIntElementFunction(EmptyElement, N2);
			GetUIntElement(N2) = H;
			GetEleOrder(D, 2) &= N2;
			ZeroElementFunction(EmptyElement, R);
			CallImGui("ImGuiSetNextSize", D, R);
			if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 0));
			ReleaseElementFunction(EmptyElement, D);
		}

		struct RenderStat {

			unsigned int Drawn = 0;

			unsigned int Skipped = 0;

			std::vector<std::string> SkippedKinds;

			unsigned int Cmds = 0;

		};



		// 递归渲染。返回 false 表示该子树未渲染。

		bool RenderNode(Element& N, unsigned int Handle, RenderStat& St, unsigned int Depth)

		{

			if (N.KeySpace == nullptr || Depth > 16) return false;

			unsigned int K = NodeKind(N);

			const char* KN = KindName(K);

			std::string Title = EleStr(GetEleOrder(N, UiNodeSlot::Title));

			if (Title.empty()) Title = EleStr(GetEleOrder(N, UiNodeSlot::Id));



			bool Container = false;

			bool Ok = true;

			// 表格列数：只在 Table 容器里有意义，供子节点逐个推进单元格用。

			unsigned int TableCols = 0;

			switch (K) {

			case UiKindLocal::Root:

				// 根只承载子节点，本身不产出图元 —— 不计入 Drawn。

				Container = true;

				break;

			case UiKindLocal::Panel:

				// 布局：w/h 属性 → SetNextWindowSize。
				// 只做「固定像素 + 首次生效」，不做自适应/锚点——
				// 但没有这一步的话，所有面板都是 ImGui 的默认 60% 窗口，
				// 侧栏固定 280px 这类声明就完全落空，界面看着像没排版。
				ApplySize(N, Handle);
				Ok = Call2("ImGuiBegin", Handle, Title);

				Container = Ok;

				break;

			case UiKindLocal::Text:

				Ok = Call2("ImGuiText", Handle, Title);

				break;

			case UiKindLocal::Button:

				Ok = Call2("ImGuiButton", Handle, Title);

				if (Ok) {

					// 只入队，不执行——见 CmdQueue 注释

					std::string Cmd = Attr(N, "cmd");

					if (!Cmd.empty()) {

						CmdQueue().push_back(Cmd);

						St.Cmds++;

					}

				}

				break;

			case UiKindLocal::InputText:

				Ok = Call2("ImGuiInputText", Handle, Title);

				break;

			case UiKindLocal::Checkbox:

				Ok = Call2("ImGuiCheckbox", Handle, Title);

				break;

			case UiKindLocal::SliderInt:

				Ok = Call2("ImGuiSliderInt", Handle, Title);

				break;

			case UiKindLocal::SliderFloat:

				Ok = Call2("ImGuiSliderFloat", Handle, Title);

				break;

			case UiKindLocal::Separator:

				Ok = Call1("ImGuiSeparator", Handle);

				break;

			case UiKindLocal::Row:

				// 水平容器：子节点之间插 SameLine。本身不产图元，不计 Drawn。

				Container = true;

				break;

			case UiKindLocal::Indent:

				Ok = Call1("ImGuiIndent", Handle);

				Container = Ok;

				break;

			case UiKindLocal::Tree:

				Ok = Call2("ImGuiTree", Handle, Title);

				Container = Ok;	// TreeNode 返回 true 才展开子节点

				break;

			case UiKindLocal::Table: {
				// 列数从属性 cols 取（缺省 1）
				unsigned int Cols = 1;
				{
					std::string C = Attr(N, "cols");
					if (!C.empty()) Cols = (unsigned int)atoi(C.c_str());
				}
				if (Cols == 0) Cols = 1;
				if (Cols > 64) Cols = 64;
				Ok = CallTable(Handle, Title, Cols);
				Container = Ok;	// BeginTable 返回 true 才能写行
				TableCols = Cols;
				break;
			}

			case UiKindLocal::TableRow: {
				// 显式行：自己开一行，子节点各占一个单元格。
				Ok = Call1("ImGuiTableNextRow", Handle);
				Container = Ok;
				TableCols = 1;
				break;
			}

			case UiKindLocal::Tabs:

				Ok = Call2("ImGuiBeginTabBar", Handle, Title);

				Container = Ok;

				break;

			case UiKindLocal::TabItem:

				// 单页：BeginTabItem 返回 true 表示该页被选中，才画子树。
				Ok = Call2("ImGuiBeginTabItem", Handle, Title);

				Container = Ok;

				break;

			case UiKindLocal::Splitter: {
				unsigned int Axis = 0;
				{
					std::string A = Attr(N, "axis");
					if (A == "v" || A == "1") Axis = 1;
				}
				double Thick = 4.0;
				{
					std::string T = Attr(N, "thick");
					if (!T.empty()) Thick = atof(T.c_str());
				}
				Ok = CallSplitter(Handle, Axis, Thick);
				break;
			}

			case UiKindLocal::ScrollRegion: {
				double W = 0.0, H = 0.0;
				{
					std::string S = Attr(N, "w");
					if (!S.empty()) W = atof(S.c_str());
					S = Attr(N, "h");
					if (!S.empty()) H = atof(S.c_str());
				}
				Ok = CallScroll(Handle, W, H);
				Container = Ok;
				break;
			}

			default: {

				// 未知/未支持：计入跳过并记录名称，绝不静默丢

				St.Skipped++;

				std::string Tag = KN ? std::string(KN)

					: ("kind#" + std::to_string(K));

				bool Dup = false;

				for (const auto& S : St.SkippedKinds) { if (S == Tag) { Dup = true; break; } }

				if (!Dup) St.SkippedKinds.push_back(Tag);

				return false;

			}

			}



			if (!Ok) {

				St.Skipped++;

				std::string Tag = KN ? std::string(KN) : ("kind#" + std::to_string(K));

				bool Dup = false;

				for (const auto& S : St.SkippedKinds) { if (S == Tag) { Dup = true; break; } }

				if (!Dup) St.SkippedKinds.push_back(Tag);

				return false;

			}

			if (K != UiKindLocal::Root && K != UiKindLocal::Row) St.Drawn++;



			if (Container) {

				Element& Ch = GetEleOrder(N, UiNodeSlot::Children);

				unsigned int CN = ChildCount(N);

				// 表格：每个子节点占一个单元格。ImGui 的 TableNextColumn 在
				// 行未开时自动开新行，所以只需逐个推进即可自动换行——
				// 不必自己算列序（自己算会与 ImGui 内部列游标不一致）。
				bool InTable = (K == UiKindLocal::Table || K == UiKindLocal::TableRow);

				for (unsigned int I = 0; I < CN; I++) {

					if (K == UiKindLocal::Row && I > 0) Call1("ImGuiSameLine", Handle);

					if (InTable) Call1("ImGuiTableNextCol", Handle);

					RenderNode(GetEleOrder(Ch, I), Handle, St, Depth + 1);

				}

				// 收尾

				if (K == UiKindLocal::Panel) Call1("ImGuiEnd", Handle);

				else if (K == UiKindLocal::Indent) Call1("ImGuiEnd", Handle);

				else if (K == UiKindLocal::Tree) Call1("ImGuiTreePop", Handle);

				else if (K == UiKindLocal::Table) Call1("ImGuiEndTable", Handle);

				else if (K == UiKindLocal::TabItem) Call1("ImGuiEndTabItem", Handle);

				else if (K == UiKindLocal::Tabs) Call1("ImGuiEndTabBar", Handle);

				else if (K == UiKindLocal::ScrollRegion) Call1("ImGuiEndChild", Handle);

			}

			return true;

		}

	}



	// ===== 外部注入 UMS 调用器 =====

	// 为什么要注入而不是本库直接 include ImGuiCore：渲染库只应依赖

	// 「按名调 ImGui 原语」这一契约，不应静态链接具体实现。

	// 注入让渲染库可以脱离 ImGui 单测（用桩函数）。

	extern "C" __declspec(dllexport) void QaUiRenderSetUms(void* Fn)

	{

		gUmsCall = (UmsCallFn)Fn;

	}



	// ===== 版本 =====

	bool UiRenderVersionFunction(Element& Domain, Element& Range)

	{

		(void)Domain;

		PutStr("ui-render/1.0", Range);

		return true;

	}



	// ===== 渲染树 =====

	bool UiRenderTreeFunction(Element& Domain, Element& Range)

	{

		LastErr() = UiRenderError::Ok;



		Element U;

		NewUIntElementFunction(EmptyElement, U);

		GetUIntElement(U) = UiReport_Order::UR_OrderNumber;

		UIntNewElementOrderFunction(U, Range);

		ReleaseElementFunction(EmptyElement, U);

		{

			Element N;

			NewUIntElementFunction(EmptyElement, N);

			GetUIntElement(N) = 0;

			GetEleOrder(Range, UiReport_Order::UR_Drawn) &= N;

			NewUIntElementFunction(EmptyElement, GetEleOrder(Range, UiReport_Order::UR_Skipped));

			ReleaseElementFunction(EmptyElement, N);

		}

		{

			Element N;

			NewUIntElementFunction(EmptyElement, N);

			GetUIntElement(N) = 0;

			UIntNewElementOrderFunction(N,

				GetEleOrder(Range, UiReport_Order::UR_SkippedKinds));

			ReleaseElementFunction(EmptyElement, N);

		}

		{

			Element N;

			NewUIntElementFunction(EmptyElement, N);

			GetUIntElement(N) = 0;

			GetEleOrder(Range, UiReport_Order::UR_Cmds) &= N;

		}



		if (GetEleOrderSize(Domain) < 2) {

			LastErr() = UiRenderError::BadDomain;

			return true;

		}

		Element& HE = GetEleOrder(Domain, 0);

		unsigned int Handle = (HE.KeySpace != nullptr && HE.Size >= sizeof(unsigned int))

			? GetUIntElement(HE) : 0;

		Element& Root = GetEleOrder(Domain, 1);

		if (Root.KeySpace == nullptr) {

			LastErr() = UiRenderError::BadDomain;

			return true;

		}

		if (gUmsCall == nullptr) {

			LastErr() = UiRenderError::NoContext;

			return true;

		}



		RenderStat St;

		try {

			RenderNode(Root, Handle, St, 0);

		}

		catch (...) {

			LastErr() = UiRenderError::Throw;

		}



		{

			Element N;

			NewUIntElementFunction(EmptyElement, N);

			GetUIntElement(N) = St.Drawn;

			ZeroElementFunction(EmptyElement, GetEleOrder(Range, UiReport_Order::UR_Drawn));

			GetEleOrder(Range, UiReport_Order::UR_Drawn) &= N;

			NewUIntElementFunction(EmptyElement, N);

			GetUIntElement(N) = St.Skipped;

			ZeroElementFunction(EmptyElement, GetEleOrder(Range, UiReport_Order::UR_Skipped));

			GetEleOrder(Range, UiReport_Order::UR_Skipped) &= N;

			NewUIntElementFunction(EmptyElement, N);

			GetUIntElement(N) = St.Cmds;

			ZeroElementFunction(EmptyElement, GetEleOrder(Range, UiReport_Order::UR_Cmds));

			GetEleOrder(Range, UiReport_Order::UR_Cmds) &= N;

		}

		{

			Element& SK = GetEleOrder(Range, UiReport_Order::UR_SkippedKinds);

			Element N;

			NewUIntElementFunction(EmptyElement, N);

			GetUIntElement(N) = (unsigned int)St.SkippedKinds.size();

			UIntNewElementOrderFunction(N, SK);

			ReleaseElementFunction(EmptyElement, N);

			for (unsigned int I = 0; I < St.SkippedKinds.size(); I++)

				PutStr(St.SkippedKinds[I], GetEleOrder(SK, I));

		}



		TotalRenders()++;

		TotalDrawn() += St.Drawn;

		TotalSkipped() += St.Skipped;

		return true;

	}



	// ===== 状态 =====

	bool UiRenderStatusFunction(Element& Domain, Element& Range)

	{

		(void)Domain;

		Element U;

		NewUIntElementFunction(EmptyElement, U);

		GetUIntElement(U) = UiStatus_Order::US_OrderNumber;

		UIntNewElementOrderFunction(U, Range);

		ReleaseElementFunction(EmptyElement, U);

		auto PU = [&](unsigned int Idx, unsigned int V) {

			Element N;

			NewUIntElementFunction(EmptyElement, N);

			GetUIntElement(N) = V;

			GetEleOrder(Range, Idx) &= N;

		};

		PU(UiStatus_Order::US_Renders, TotalRenders());

		PU(UiStatus_Order::US_Drawn, TotalDrawn());

		PU(UiStatus_Order::US_Skipped, TotalSkipped());

		PU(UiStatus_Order::US_Cmds, (unsigned int)CmdQueue().size());

		PU(UiStatus_Order::US_LastError, LastErr());

		return true;

	}



	// ===== 取命令队列 =====

	bool UiRenderCommandsFunction(Element& Domain, Element& Range)

	{

		(void)Domain;

		std::vector<std::string> Q = CmdQueue();

		Element U;

		NewUIntElementFunction(EmptyElement, U);

		GetUIntElement(U) = (unsigned int)Q.size();

		UIntNewElementOrderFunction(U, Range);

		ReleaseElementFunction(EmptyElement, U);

		for (unsigned int I = 0; I < Q.size(); I++)

			PutStr(Q[I], GetEleOrder(Range, I));

		return true;

	}



	// ===== 清空命令队列 =====

	bool UiRenderClearCmdsFunction(Element& Domain, Element& Range)

	{

		(void)Domain;

		CmdQueue().clear();

		NewBoolElementFunction(EmptyElement, Range);

		GetBoolElement(Range) = true;

		return true;

	}



// ===== 导出（必须在 namespace 之外 + extern "C"）=====
// MSVC 对命名空间内的 C++ 全局对象做名字修饰，导出名会变成
// ?UiFrameVersion@Q_A@@3UMap@1@A；而内核按裸名 GetProcAddress 取不到，
// UMS 桥接随即静默失败（probe 的 found 恒为 0）。
// 放进 extern "C" 且置于 namespace 之外后才得到裸名（与 Monitor 库同构）。


}  // namespace Q_A

extern "C" {

	__declspec(dllexport) Q_A::Map UiRenderVersion(

		&Q_A::NullElementSet, &Q_A::NullElementSet, Q_A::UiRenderVersionFunction);

	__declspec(dllexport) Q_A::Map UiRenderTree(

		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::UiRenderTreeFunction);

	__declspec(dllexport) Q_A::Map UiRenderStatus(

		&Q_A::NullElementSet, &Q_A::ElementOrderSet, Q_A::UiRenderStatusFunction);

	__declspec(dllexport) Q_A::Map UiRenderCommands(

		&Q_A::NullElementSet, &Q_A::ElementOrderSet, Q_A::UiRenderCommandsFunction);

	__declspec(dllexport) Q_A::Map UiRenderClearCmds(

		&Q_A::NullElementSet, &Q_A::BoolSet, Q_A::UiRenderClearCmdsFunction);

}
