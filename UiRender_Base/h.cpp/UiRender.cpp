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
		// 26..29：前端排版（大标题/换行/可选中/间隔），与框架库编号对齐
		constexpr unsigned int TextSized = 26;
		constexpr unsigned int TextWrapped = 27;
		constexpr unsigned int Selectable = 28;
		constexpr unsigned int Dummy = 29;
		constexpr unsigned int SeparatorText = 30;
		// 31：多行文本编辑（工作区脚本编辑器）
		constexpr unsigned int InputMultiline = 31;
		// 32..35：画布绘图（图谱）
		constexpr unsigned int Canvas = 32;
		constexpr unsigned int DrawLine = 33;
		constexpr unsigned int DrawCircle = 34;
		constexpr unsigned int DrawText = 35;
		constexpr unsigned int DrawTriangle = 36;	// 边方向箭头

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
			case 26: return "TextSized";
			case 27: return "TextWrapped";
			case 28: return "Selectable";
			case 29: return "Dummy";
			case 30: return "SeparatorText";
			case 31: return "InputMultiline";
			case 32: return "Canvas";
			case 33: return "DrawLine";
			case 34: return "DrawCircle";
			case 35: return "DrawText";
			case 36: return "DrawTriangle";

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

		// 前向声明：Attr/CaptureRect 都用到 EleStr，而 EleStr 定义在本块靠后。
		// 默认参数只能出现在一处（定义处），声明里不能再写。
		std::string EleStr(Element& E, bool TrimNul = true);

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

		// 控件矩形采集：Id → {x0,y0,x1,y1}。
		// 每帧渲染时重填（控件可能移动/消失），查询前必须已渲染过一帧。
		struct ItemRect { double X0, Y0, X1, Y1; };
		std::vector<std::pair<std::string, ItemRect>>& RectTable()
		{
			static std::vector<std::pair<std::string, ItemRect>> T;
			return T;
		}

		// 取上一个控件的矩形并记到表里。
		// 采集失败不算渲染失败——矩形只服务自动化点击，
		// 拿不到最多是「点不到」，不该把控件判成没画出来。
		void CaptureRect(const char* ImGuiFn, unsigned int Handle, const std::string& Id)
		{
			if (Id.empty()) return;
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
			bool Ok = CallImGui(ImGuiFn, D, R);
			if (Ok && R.KeySpace != nullptr && GetEleOrderSize(R) == 4) {
				double V[4] = { 0, 0, 0, 0 };
				bool Good = true;
				for (int I = 0; I < 4; I++) {
					Element& E = GetEleOrder(R, I);
					if (E.KeySpace == nullptr || E.Size != sizeof(double)) { Good = false; break; }
					memcpy(&V[I], E.KeySpace, sizeof(double));
				}
				if (Good) {
					ItemRect IR{ V[0], V[1], V[2], V[3] };
					bool Replaced = false;
					for (auto& KV : RectTable()) {
						if (KV.first == Id) { KV.second = IR; Replaced = true; break; }
					}
					if (!Replaced) RectTable().push_back({ Id, IR });
				}
			}
			if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 0));
			ReleaseElementFunction(EmptyElement, D);
		}



		std::string EleStr(Element& E, bool TrimNul)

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

		// 与 Call2 同为 {handle, text} 域，但返回「调用是否成功」而不是
		// 「控件返回值是否为真」。
		// 为什么需要它：Button/TreeNode 这类控件的 bool 返回是**交互态**
		// （被点了吗 / 展开了吗），不是渲染成败。用 Call2 判它们会把
		// 「这一帧没点」当成「画不出来」——一张 61 行可点表格会稳定报
		// skipped=61，看着像 61 个控件坏掉。
		bool Call2Raw(const char* Name, unsigned int Handle, const std::string& Text)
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
			bool Alive = Ok && R.KeySpace != nullptr && R.Size > 0;
			if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 1));
			ReleaseElementFunction(EmptyElement, D);
			return Alive;
		}

		// 需要同时知道两件事时用它：调用成功了吗（画出来了）+ 控件返回了什么
		// （展开/选中/被点）。TreeNode 正是这种：返回值是「是否展开」，
		// 折叠时返回 false——既不等于失败，也不能据此当失败计数。
		// 不能调用两次：TreeNode 每调一次就产生一个节点。
		bool Call2Both(const char* Name, unsigned int Handle, const std::string& Text,
			bool& Returned)
		{
			Returned = false;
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
			bool Alive = Ok && R.KeySpace != nullptr && R.Size > 0;
			if (Alive) Returned = GetBoolElement(R);
			if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 1));
			ReleaseElementFunction(EmptyElement, D);
			return Alive;
		}

		// 全屏固定主窗口：{handle, 标题, flags=1(全屏), x, y, w, h}
		// flags bit0=1 时 ImGuiCore 会走「无标题栏/不可移动/不可缩放/内边距 0」分支。
		bool CallBeginFull(unsigned int Handle, const std::string& Title)
		{
			Element D, R, U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 7;
			UIntNewElementOrderFunction(U, D);
			ReleaseElementFunction(EmptyElement, U);
			auto PU = [&](unsigned int Idx, unsigned int V) {
				Element X;
				NewUIntElementFunction(EmptyElement, X);
				GetUIntElement(X) = V;
				GetEleOrder(D, Idx) &= X;
			};
			PU(0, Handle);
			PutStr(Title, GetEleOrder(D, 1));
			PU(2, 1);			// flags: 全屏固定
			PU(3, 0);			// x
			PU(4, 0);			// y
			PU(5, 0);			// w=0 → 取 DisplaySize
			PU(6, 0);			// h=0 → 取 DisplaySize
			ZeroElementFunction(EmptyElement, R);
			bool Ok = CallImGui("ImGuiBegin", D, R);
			bool Visible = Ok && R.KeySpace != nullptr && R.Size > 0 && GetBoolElement(R);
			if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 1));
			ReleaseElementFunction(EmptyElement, D);
			return Visible;
		}

		// 带颜色的文字：{handle, 文本, ARGB}
		// 单独一个原语而不是「先设色再画」：ImGui 的 PushStyleColor 必须
		// 与 PopStyleColor 严格配对，暴露成两条原语的话，脚本少写一条就会
		// 把后续所有文字染色（而且很难看出是哪一处漏了）。
		bool Call2Colored(unsigned int Handle, const std::string& Text, unsigned int Argb)
		{
			Element D, R, U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 3;
			UIntNewElementOrderFunction(U, D);
			ReleaseElementFunction(EmptyElement, U);
			{
				Element X;
				NewUIntElementFunction(EmptyElement, X);
				GetUIntElement(X) = Handle;
				GetEleOrder(D, 0) &= X;
			}
			PutStr(Text, GetEleOrder(D, 1));
			{
				Element X;
				NewUIntElementFunction(EmptyElement, X);
				GetUIntElement(X) = Argb;
				GetEleOrder(D, 2) &= X;
			}
			ZeroElementFunction(EmptyElement, R);
			bool Ok = CallImGui("ImGuiTextColored", D, R);
			bool Alive = Ok && R.KeySpace != nullptr && R.Size > 0;
			if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 1));
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 2));
			ReleaseElementFunction(EmptyElement, D);
			return Alive;
		}

		// TextSized：{handle, 文本, 字号 Double}
		bool CallTextSized(unsigned int Handle, const std::string& Text, double Size)
		{
			Element D, R, U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 3;
			UIntNewElementOrderFunction(U, D);
			ReleaseElementFunction(EmptyElement, U);
			{
				Element H;
				NewUIntElementFunction(EmptyElement, H);
				GetUIntElement(H) = Handle;
				GetEleOrder(D, 0) &= H;
			}
			PutStr(Text, GetEleOrder(D, 1));
			{
				Element X;
				NewUIntElementFunction(EmptyElement, X);
				GetUIntElement(X) = (unsigned int)sizeof(double);
				ResizeElementFunction(X, GetEleOrder(D, 2));
				ReleaseElementFunction(EmptyElement, X);
				memcpy_s(GetEleOrder(D, 2).KeySpace, sizeof(double), &Size, sizeof(double));
			}
			ZeroElementFunction(EmptyElement, R);
			bool Ok = CallImGui("ImGuiTextSized", D, R);
			bool Alive = Ok && R.KeySpace != nullptr && R.Size > 0;
			if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 1));
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 2));
			ReleaseElementFunction(EmptyElement, D);
			return Alive;
		}

		// Selectable：{handle, 标签, 选中 UInt} → 是否被点
		bool CallSelectable(unsigned int Handle, const std::string& Text,
			bool Selected, bool& Clicked)
		{
			Clicked = false;
			Element D, R, U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 3;
			UIntNewElementOrderFunction(U, D);
			ReleaseElementFunction(EmptyElement, U);
			{
				Element H;
				NewUIntElementFunction(EmptyElement, H);
				GetUIntElement(H) = Handle;
				GetEleOrder(D, 0) &= H;
			}
			PutStr(Text, GetEleOrder(D, 1));
			{
				Element X;
				NewUIntElementFunction(EmptyElement, X);
				GetUIntElement(X) = Selected ? 1u : 0u;
				GetEleOrder(D, 2) &= X;
			}
			ZeroElementFunction(EmptyElement, R);
			bool Ok = CallImGui("ImGuiSelectable", D, R);
			bool Alive = Ok && R.KeySpace != nullptr && R.Size > 0;
			if (Alive) Clicked = GetBoolElement(R);
			if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 1));
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 2));
			ReleaseElementFunction(EmptyElement, D);
			return Alive;
		}

		// Dummy：{handle, 宽 Double, 高 Double}
		bool CallDummy(unsigned int Handle, double W, double H)
		{
			Element D, R, U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 3;
			UIntNewElementOrderFunction(U, D);
			ReleaseElementFunction(EmptyElement, U);
			{
				Element X;
				NewUIntElementFunction(EmptyElement, X);
				GetUIntElement(X) = Handle;
				GetEleOrder(D, 0) &= X;
			}
			double Vals[2] = { W, H };
			for (int I = 0; I < 2; I++) {
				Element X;
				NewUIntElementFunction(EmptyElement, X);
				GetUIntElement(X) = (unsigned int)sizeof(double);
				ResizeElementFunction(X, GetEleOrder(D, I + 1));
				ReleaseElementFunction(EmptyElement, X);
				memcpy_s(GetEleOrder(D, I + 1).KeySpace, sizeof(double), &Vals[I], sizeof(double));
			}
			ZeroElementFunction(EmptyElement, R);
			bool Ok = CallImGui("ImGuiDummy", D, R);
			bool Alive = Ok && R.KeySpace != nullptr && R.Size > 0;
			if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 1));
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 2));
			ReleaseElementFunction(EmptyElement, D);
			return Alive;
		}

		// InputMultiline：{handle, 标签, 初始内容, 容量, 宽, 高}
		bool CallInputMultiline(unsigned int Handle, const std::string& Init,
			unsigned int Cap, double W, double H)
		{
			Element D, R, U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 6;
			UIntNewElementOrderFunction(U, D);
			ReleaseElementFunction(EmptyElement, U);
			{
				Element X;
				NewUIntElementFunction(EmptyElement, X);
				GetUIntElement(X) = Handle;
				GetEleOrder(D, 0) &= X;
			}
			PutStr("##ws_editor", GetEleOrder(D, 1));
			PutStr(Init, GetEleOrder(D, 2));
			{
				Element X;
				NewUIntElementFunction(EmptyElement, X);
				GetUIntElement(X) = Cap;
				GetEleOrder(D, 3) &= X;
				NewUIntElementFunction(EmptyElement, X);
				GetUIntElement(X) = (unsigned int)W;
				GetEleOrder(D, 4) &= X;
				NewUIntElementFunction(EmptyElement, X);
				GetUIntElement(X) = (unsigned int)H;
				GetEleOrder(D, 5) &= X;
			}
			ZeroElementFunction(EmptyElement, R);
			bool Ok = CallImGui("ImGuiInputTextMultiline", D, R);
			bool Alive = Ok && R.KeySpace != nullptr;
			if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 1));
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 2));
			ReleaseElementFunction(EmptyElement, D);
			return Alive;
		}

		// DrawLine：域是 {handle, x1,y1,x2,y2(Double), argb(UInt), thick(Double)}
		// 交错类型只能逐槽写——通用辅助按类型分组会打乱顺序，
		// 而 ImGui 侧按索引取值，顺序错就等于传错参数（画出来的线位置/颜色全乱）。
		bool CallDrawLine(unsigned int Handle, double X1, double Y1,
			double X2, double Y2, unsigned int Argb, double Thick)
		{
			Element D, R, U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 7;
			UIntNewElementOrderFunction(U, D);
			ReleaseElementFunction(EmptyElement, U);
			auto PU = [&](unsigned int Idx, unsigned int V) {
				Element X;
				NewUIntElementFunction(EmptyElement, X);
				GetUIntElement(X) = V;
				GetEleOrder(D, Idx) &= X;
			};
			auto PD = [&](unsigned int Idx, double V) {
				Element X;
				NewUIntElementFunction(EmptyElement, X);
				GetUIntElement(X) = (unsigned int)sizeof(double);
				ResizeElementFunction(X, GetEleOrder(D, Idx));
				ReleaseElementFunction(EmptyElement, X);
				memcpy_s(GetEleOrder(D, Idx).KeySpace, sizeof(double), &V, sizeof(double));
			};
			PU(0, Handle);
			PD(1, X1); PD(2, Y1); PD(3, X2); PD(4, Y2);
			PU(5, Argb);
			PD(6, Thick);
			ZeroElementFunction(EmptyElement, R);
			bool Ok = CallImGui("ImGuiDrawLine", D, R);
			bool Alive = Ok && R.KeySpace != nullptr && R.Size > 0;
			if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			for (unsigned int K = 1; K <= 6; K++)
				ZeroElementFunction(EmptyElement, GetEleOrder(D, K));
			ReleaseElementFunction(EmptyElement, D);
			return Alive;
		}

		// 画布文字：域 {handle, x,y Double, 文本, ARGB UInt}。
		// **必须显式按索引拼**：CallCanvasOp 的约定是「Doubles → UInts → Text」，
		// 拼出来是 {handle,x,y,argb,text}，与 ImGuiDrawText 的
		// {handle,x,y,text,argb} 槽位相反。混用会让文字槽读到颜色
		// （0xFFE8E4DB 的字节 DB E4 E8 FF）→ 画出来是乱码/空白，
		// 且颜色槽读到字符串指针，不崩但显示异常。
		bool CallDrawText(unsigned int Handle, double X, double Y,
			const std::string& Text, unsigned int Argb)
		{
			Element D, R, U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 5;
			UIntNewElementOrderFunction(U, D);
			ReleaseElementFunction(EmptyElement, U);
			{
				Element X1;
				NewUIntElementFunction(EmptyElement, X1);
				GetUIntElement(X1) = Handle;
				GetEleOrder(D, 0) &= X1;
			}
			auto PD = [&](unsigned int Idx, double V) {
				Element X2;
				NewUIntElementFunction(EmptyElement, X2);
				GetUIntElement(X2) = (unsigned int)sizeof(double);
				ResizeElementFunction(X2, GetEleOrder(D, Idx));
				ReleaseElementFunction(EmptyElement, X2);
				memcpy_s(GetEleOrder(D, Idx).KeySpace, sizeof(double), &V, sizeof(double));
			};
			PD(1, X); PD(2, Y);
			PutStr(Text, GetEleOrder(D, 3));
			{
				Element X3;
				NewUIntElementFunction(EmptyElement, X3);
				GetUIntElement(X3) = Argb;
				GetEleOrder(D, 4) &= X3;
			}
			ZeroElementFunction(EmptyElement, R);
			bool Ok = CallImGui("ImGuiDrawText", D, R);
			bool Alive = Ok && R.KeySpace != nullptr && R.Size > 0;
			if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			for (unsigned int K = 1; K <= 4; K++)
				ZeroElementFunction(EmptyElement, GetEleOrder(D, K));
			ReleaseElementFunction(EmptyElement, D);
			return Alive;
		}

		// 画布绘制辅助：{handle, 若干 Double/UInt/文本} → 调用同名 ImGui 原语。
		// 统一用「按索引拼域」而不是每个原语写一遍，减少这类样板出错的机会。
		bool CallCanvasOp(const char* Name, unsigned int Handle,
			const std::vector<double>& Doubles, const std::vector<unsigned int>& UInts,
			const std::string& Text)
		{
			Element D, R, U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 1 + (unsigned int)Doubles.size() +
				(unsigned int)UInts.size() + (Text.empty() ? 0u : 1u);
			UIntNewElementOrderFunction(U, D);
			ReleaseElementFunction(EmptyElement, U);
			unsigned int Idx = 0;
			{
				Element X;
				NewUIntElementFunction(EmptyElement, X);
				GetUIntElement(X) = Handle;
				GetEleOrder(D, Idx++) &= X;
			}
			for (double V : Doubles) {
				Element X;
				NewUIntElementFunction(EmptyElement, X);
				GetUIntElement(X) = (unsigned int)sizeof(double);
				ResizeElementFunction(X, GetEleOrder(D, Idx));
				ReleaseElementFunction(EmptyElement, X);
				memcpy_s(GetEleOrder(D, Idx).KeySpace, sizeof(double), &V, sizeof(double));
				Idx++;
			}
			for (unsigned int V : UInts) {
				Element X;
				NewUIntElementFunction(EmptyElement, X);
				GetUIntElement(X) = V;
				GetEleOrder(D, Idx++) &= X;
			}
			if (!Text.empty()) PutStr(Text, GetEleOrder(D, Idx++));
			ZeroElementFunction(EmptyElement, R);
			bool Ok = CallImGui(Name, D, R);
			bool Alive = Ok && R.KeySpace != nullptr && R.Size > 0;
			if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			for (unsigned int K = 1; K < GetEleOrderSize(D); K++)
				ZeroElementFunction(EmptyElement, GetEleOrder(D, K));
			ReleaseElementFunction(EmptyElement, D);
			return Alive;
		}

		// Table：{handle, 表名, 列数, flags}
		bool CallTable(unsigned int Handle, const std::string& Id, unsigned int Cols,
			double Height = 0.0)
		{
			Element D, R, U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 5;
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
			// 期望高度（0=占满剩余）。表格自身不会滚动，超出会被裁掉，
			// 所以行数多的表必须给出足够高度。
			{
				Element N;
				NewUIntElementFunction(EmptyElement, N);
				GetUIntElement(N) = (unsigned int)sizeof(double);
				ResizeElementFunction(N, GetEleOrder(D, 4));
				ReleaseElementFunction(EmptyElement, N);
				memcpy_s(GetEleOrder(D, 4).KeySpace, sizeof(double), &Height, sizeof(double));
			}
			PU(3, 3);	// 边框 + 行条纹
			ZeroElementFunction(EmptyElement, R);
			bool Ok = CallImGui("ImGuiTable", D, R);
			bool Res = Ok && R.KeySpace != nullptr && R.Size > 0 && GetBoolElement(R);
			// begin=false 时后续所有单元格被静默丢弃（Container=Ok 使子节点跳过），
			// 表现为「表格不出来」而 drawn 数看起来还算正常。必须能看见。
			fprintf(stderr, "[TB] begin=%d ok=%d id=%s cols=%u%c",
				Res ? 1 : 0, Ok ? 1 : 0, Id.c_str(), Cols, 10);
			fflush(stderr);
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
		bool CallScroll(unsigned int Handle, double W, double H,
			const std::string& SubId = std::string())
		{
			Element D, R, U;
			NewUIntElementFunction(EmptyElement, U);
			// 5 槽：{handle, W, H, flags, 子区ID}
			// 子区 ID 必须唯一，否则同一窗口里多个子区会被 ImGui 认成同一个，
			// 表现是第二个子区的内容画进第一个（侧栏与主区并排立刻暴露）。
			GetUIntElement(U) = 5;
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
			PutStr(SubId.empty() ? std::string("##sub") : ("##" + SubId),
				GetEleOrder(D, 4));
			ZeroElementFunction(EmptyElement, R);
			bool Ok = CallImGui("ImGuiBeginChild", D, R);
			bool Res = Ok && R.KeySpace != nullptr && R.Size > 0 && GetBoolElement(R);
			if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 1));
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 2));
			ZeroElementFunction(EmptyElement, GetEleOrder(D, 4));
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

			case UiKindLocal::Panel: {
				// Panel = ImGui::Begin() = 一个独立窗口。
				// full=1 时转成「铺满屏幕的固定窗口」：
				//   无标题栏/不可移动/不可缩放/内边距归零。
				// 这是复刻前端「一个应用外壳」的关键——
				// 多个 Panel 都不定位会各自开窗叠在一起，
				// 用户看到的就只有「一个默认窗口」，布局完全不可见。
				bool Full = (Attr(N, "full") == "1");
				if (Full) {
					Ok = CallBeginFull(Handle, Title);
				}
				else {
					ApplySize(N, Handle);
					Ok = Call2("ImGuiBegin", Handle, Title);
				}
				Container = Ok;
				break;
			}

			case UiKindLocal::Text:

				// accent=1 → 用琥珀色画（前端 var(--amber) / --amber-hot）。
				// 前端的强调色只给「当前项 / 数字 / 品牌」，普通文字仍是暖白；
				// 若把所有文字都染成琥珀，整屏发橙反而没有焦点。
				if (Attr(N, "accent") == "1") {
					Ok = Call2Colored(Handle, Title, 0xFFF2A93B);
				}
				else {
					Ok = Call2("ImGuiText", Handle, Title);
				}

				// 文本也采集：状态行与表头常被用来核对「画的是不是这一行」
				if (Ok) CaptureRect("ImGuiItemRect", Handle,
					EleStr(GetEleOrder(N, UiNodeSlot::Id)));

				break;

			case UiKindLocal::Button: {

				// 注意：ImGuiButton 返回的是「是否被点击」，不是「是否画成功」。
				// 未被点击返回 false —— 那是绝大多数帧的正常情况。
				// 早先把 false 当成渲染失败计入 Skipped，一张 61 行的可点表格
				// 会稳定报 skipped=61，看着像「有 61 个控件画不出来」。
				// 两件事必须分开拿：Alive=画出来了（计 Drawn），
				// Clicked=是否被点（决定入不入队）。
				bool Clicked = false;
				Ok = Call2Both("ImGuiButton", Handle, Title, Clicked);
				// 采集矩形：仅对本节点有 Id 的按钮（数据表格的单元格都有 Id，
				// 正好是自动化点击要定位的那批）
				if (Ok) CaptureRect("ImGuiItemRect", Handle,
					EleStr(GetEleOrder(N, UiNodeSlot::Id)));
				if (Clicked) {

					// 只入队，不执行——见 CmdQueue 注释

					std::string Cmd = Attr(N, "cmd");

					if (!Cmd.empty()) {

						CmdQueue().push_back(Cmd);

						St.Cmds++;

					}

				}

				break;
			}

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

			case UiKindLocal::Tree: {

				// 同 Button：TreeNode 的返回值是「是否展开」，不是渲染成败。
				// 折叠是正常界面，不该计 skipped；但折叠时也不能画子树。
				// 两件事分开：Alive=画出来了（计 Drawn），Open=展开（画子树）。
				bool Open = false;
				Ok = Call2Both("ImGuiTree", Handle, Title, Open);
				Container = Ok && Open;

				break;
			}

			case UiKindLocal::Table: {
				// 列数从属性 cols 取（缺省 1）
				unsigned int Cols = 1;
				{
					std::string C = Attr(N, "cols");
					if (!C.empty()) Cols = (unsigned int)atoi(C.c_str());
				}
				if (Cols == 0) Cols = 1;
				if (Cols > 64) Cols = 64;
				// 表格高度：h 属性给出时按确定值（行数已知的表必须够高，
				// 否则超出的行被静默裁掉）；未给出则占满剩余。
				double H2 = 0.0;
				{
					std::string S2 = Attr(N, "h");
					if (!S2.empty()) H2 = atof(S2.c_str());
				}
				Ok = CallTable(Handle, Title, Cols, H2);
				Container = Ok;
				TableCols = Cols;
				break;
			}

			case UiKindLocal::TableRow: {
				// **不调用 ImGuiTableNextRow**。
				// 实测它在我们的表格上下文里会段错误（BeginTable 成功、
				// 但 TableNextRow 内部崩），而 ImGui 的 TableNextColumn
				// 在「行未开」时会自动开新行——正好是我们需要的语义。
				// 所以行只作为「单元格容器」存在：不主动开行，
				// 由每个单元格的 TableNextColumn 驱动。
				// 第一列的 TableNextColumn 会开新行，后续列进同一行。
				Ok = true;
				Container = true;
				break;
			}

			case UiKindLocal::Tabs:
				Ok = Call2("ImGuiBeginTabBar", Handle, Title);
				// 同 Table：BeginTabBar 已压栈，失败也要配对 End
				if (Ok) Container = true;
				else { Call1("ImGuiEndTabBar", Handle); St.Drawn++; }
				break;

			case UiKindLocal::TabItem:

				// 单页：BeginTabItem 返回 true 表示该页被选中，才画子树。
				// 与 Button 同理，返回值是交互态不是渲染成败，用 Call2Both 分开拿。
				{
					bool Open = false;
					Ok = Call2Both("ImGuiBeginTabItem", Handle, Title, Open);
					Container = Ok && Open;
				}

				break;

			// ===== 排版类（复刻前端所需）=====
			case UiKindLocal::TextSized: {
				// 字号从属性 size 取（缺省 16）
				double Size = 16.0;
				{
					std::string S = Attr(N, "size");
					if (!S.empty()) Size = atof(S.c_str());
				}
				Ok = CallTextSized(Handle, Title, Size);
				break;
			}

			case UiKindLocal::TextWrapped:

				Ok = Call2("ImGuiTextWrapped", Handle, Title);

				break;

			case UiKindLocal::Selectable: {
				// 选中态从属性 active 取；点击后产生 cmd（与 Button 同一队列）
				bool Sel = (Attr(N, "active") == "1");
				bool Clicked = false;
				Ok = CallSelectable(Handle, Title, Sel, Clicked);
				if (Ok) CaptureRect("ImGuiItemRect", Handle,
					EleStr(GetEleOrder(N, UiNodeSlot::Id)));
				if (Clicked) {
					std::string Cmd = Attr(N, "cmd");
					if (!Cmd.empty()) {
						CmdQueue().push_back(Cmd);
						St.Cmds++;
					}
				}
				break;
			}

			case UiKindLocal::Dummy: {
				double W = 0.0, H = 0.0;
				{
					std::string S = Attr(N, "w");
					if (!S.empty()) W = atof(S.c_str());
					S = Attr(N, "h");
					if (!S.empty()) H = atof(S.c_str());
				}
				Ok = CallDummy(Handle, W, H);
				break;
			}

			case UiKindLocal::SeparatorText:

				Ok = Call2("ImGuiSeparatorText", Handle, Title);

				break;
			case UiKindLocal::InputMultiline: {
				// 多行编辑：w/h 取自属性，内容取自 Title（初始化文本）。
				// 编辑结果回传后由调用方决定怎么存——渲染库不碰业务存储。
				unsigned int Cap = 8192;
				{
					std::string S = Attr(N, "cap");
					if (!S.empty()) Cap = (unsigned int)atoi(S.c_str());
				}
				double W = 800.0, H = 360.0;
				{
					std::string S = Attr(N, "w");
					if (!S.empty()) W = atof(S.c_str());
					S = Attr(N, "h");
					if (!S.empty()) H = atof(S.c_str());
				}
				Ok = CallInputMultiline(Handle, Title, Cap, W, H);
				break;
			}

			// ===== 画布绘图（图谱）=====
			case UiKindLocal::Canvas: {
				double W = 400.0, H = 300.0;
				{
					std::string S = Attr(N, "w");
					if (!S.empty()) W = atof(S.c_str());
					S = Attr(N, "h");
					if (!S.empty()) H = atof(S.c_str());
				}
				Ok = CallCanvasOp("ImGuiDrawLayer", Handle, { W, H }, {}, "");
				Container = Ok;	// 画布是容器：子节点是绘制指令
				break;
			}

			case UiKindLocal::DrawLine: {
				double X1 = 0, Y1 = 0, X2 = 0, Y2 = 0, Thick = 1.0;
				auto Num = [&](const char* K, double& Out) {
					std::string S = Attr(N, K);
					if (!S.empty()) Out = atof(S.c_str());
				};
				Num("x1", X1); Num("y1", Y1); Num("x2", X2); Num("y2", Y2);
				Num("thick", Thick);
				unsigned int Argb = 0xFF3A4552;
				{
					std::string S = Attr(N, "argb");
					if (!S.empty()) Argb = (unsigned int)strtoul(S.c_str(), nullptr, 16);
				}
				// DrawLine 的域是 {handle, x1,y1,x2,y2(Double), argb(UInt), thick(Double)}
				// —— Double 与 UInt 交错，不能用「先 Double 再 UInt」的通用辅助，
				// 必须按签名逐槽拼。
				Ok = CallDrawLine(Handle, X1, Y1, X2, Y2, Argb, Thick);
				break;
			}

			case UiKindLocal::DrawCircle: {
				double Cx = 0, Cy = 0, R = 6.0;
				auto Num = [&](const char* K, double& Out) {
					std::string S = Attr(N, K);
					if (!S.empty()) Out = atof(S.c_str());
				};
				Num("cx", Cx); Num("cy", Cy); Num("r", R);
				unsigned int Argb = 0xFFF2A93B, Fill = 1;
				{
					std::string S = Attr(N, "argb");
					if (!S.empty()) Argb = (unsigned int)strtoul(S.c_str(), nullptr, 16);
					S = Attr(N, "fill");
					if (!S.empty()) Fill = (unsigned int)atoi(S.c_str());
				}
				Ok = CallCanvasOp("ImGuiDrawCircle", Handle,
					{ Cx, Cy, R }, { Argb, Fill }, std::string());
				break;
			}

			case UiKindLocal::DrawText: {
				double X = 0, Y = 0;
				auto Num = [&](const char* K, double& Out) {
					std::string S = Attr(N, K);
					if (!S.empty()) Out = atof(S.c_str());
				};
				Num("x", X); Num("y", Y);
				unsigned int Argb = 0xFFE8E4DB;
				{
					std::string S = Attr(N, "argb");
					if (!S.empty()) Argb = (unsigned int)strtoul(S.c_str(), nullptr, 16);
				}
				Ok = CallDrawText(Handle, X, Y, Title, Argb);
				break;
			}

			// 三角形：边方向箭头。三个顶点 (x1,y1)(x2,y2)(x3,y3) + argb
			case UiKindLocal::DrawTriangle: {
				double P[6] = { 0, 0, 0, 0, 0, 0 };
				auto Num2 = [&](const char* K, double& Out) {
					std::string S = Attr(N, K);
					if (!S.empty()) Out = atof(S.c_str());
				};
				Num2("x1", P[0]); Num2("y1", P[1]);
				Num2("x2", P[2]); Num2("y2", P[3]);
				Num2("x3", P[4]); Num2("y3", P[5]);
				unsigned int Argb2 = 0xFFF2A93B;
				{
					std::string S = Attr(N, "argb");
					if (!S.empty()) Argb2 = (unsigned int)strtoul(S.c_str(), nullptr, 16);
				}
				// 域顺序必须与 ImGuiDrawTriangle 的读取一致：
				// {handle, x1,y1,x2,y2,x3,y3 (Double), argb (UInt)}
				Element TD, TR, TU;
				NewUIntElementFunction(EmptyElement, TU);
				GetUIntElement(TU) = 8;
				UIntNewElementOrderFunction(TU, TD);
				ReleaseElementFunction(EmptyElement, TU);
				{
					Element H;
					NewUIntElementFunction(EmptyElement, H);
					GetUIntElement(H) = Handle;
					GetEleOrder(TD, 0) &= H;
				}
				for (int K2 = 0; K2 < 6; K2++) {
					Element D2;
					NewUIntElementFunction(EmptyElement, D2);
					GetUIntElement(D2) = (unsigned int)sizeof(double);
					ResizeElementFunction(D2, GetEleOrder(TD, K2 + 1));
					ReleaseElementFunction(EmptyElement, D2);
					memcpy_s(GetEleOrder(TD, K2 + 1).KeySpace, sizeof(double),
						&P[K2], sizeof(double));
				}
				{
					Element A2;
					NewUIntElementFunction(EmptyElement, A2);
					GetUIntElement(A2) = Argb2;
					GetEleOrder(TD, 7) &= A2;
				}
				{
					Element R2;
					ZeroElementFunction(EmptyElement, R2);
					bool Ok2 = CallImGui("ImGuiDrawTriangle", TD, R2);
					Ok = Ok2 && R2.KeySpace != nullptr && R2.Size > 0;
					if (R2.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R2);
				}
				for (unsigned int K2 = 1; K2 <= 7; K2++)
					ZeroElementFunction(EmptyElement, GetEleOrder(TD, K2));
				ReleaseElementFunction(EmptyElement, TD);
				break;
			}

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
				double W = 0.0;
				std::string S = Attr(N, "w");
				if (!S.empty()) W = atof(S.c_str());
				// 高度：**必须给确定值**。h=0 在 ImGui 里表示「占满剩余高度」，
				// 而嵌套子区到第二帧算剩余高度会得到 0，内容超高即被判裁剪
				// （window->SkipItems），内部表格直接不画 —— 实测整页从
				// 578 节点塌到 27。缺省时给一个足够大的确定高度。
				double H = 720.0;
				S = Attr(N, "h");
				if (!S.empty()) {
					H = atof(S.c_str());
					if (H <= 0.0) H = 720.0;
				}
				// 子区 ID 取节点 Id：同窗口里多个子区必须各自唯一，
				// 否则 ImGui 会把它们当成同一个子窗口（内容画到一起去）。
				Ok = CallScroll(Handle, W, H, EleStr(GetEleOrder(N, UiNodeSlot::Id)));
				// **BeginChild 返回 false 只表示「内容被裁剪」，不是「画不出来」**。
				// 它仍然开了一个子窗口，必须在收尾时 EndChild。
				Container = true;
				Ok = true;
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
				// 表格列推进的规则（踩过才知道）：
				//   Table 的子节点是 TableRow  → **不能**推列，
				//     否则游标进到单元格里，TableRow 再 TableNextRow
				//     就成了「在单元格里开新行」，直接踩坏表格栈（实测段错误）。
				//   TableRow 的子节点才是单元格 → 每个前推一列。
				bool IsCellParent = (K == UiKindLocal::TableRow);

				for (unsigned int I = 0; I < CN; I++) {

					if (K == UiKindLocal::Row && I > 0) Call1("ImGuiSameLine", Handle);

					if (IsCellParent) Call1("ImGuiTableNextCol", Handle);

					RenderNode(GetEleOrder(Ch, I), Handle, St, Depth + 1);

				}

				// 收尾

				if (K == UiKindLocal::Panel) Call1("ImGuiEnd", Handle);

				else if (K == UiKindLocal::Indent) Call1("ImGuiEnd", Handle);

				else if (K == UiKindLocal::Tree) Call1("ImGuiTreePop", Handle);

				else if (K == UiKindLocal::Table) Call1("ImGuiEndTable", Handle);

				else if (K == UiKindLocal::TabItem) Call1("ImGuiEndTabItem", Handle);

				else if (K == UiKindLocal::Tabs) Call1("ImGuiEndTabBar", Handle);

				else if (K == UiKindLocal::ScrollRegion) {
					Call1("ImGuiEndChild", Handle);
					// EndChild 之后「上一个项」就是这个子区本身，
					// 在这里采集矩形才能得到子区的真实屏幕位置——
					// 用来数值验证「侧栏与主区是否并排」，不必靠肉眼。
					CaptureRect("ImGuiItemRect", Handle,
						EleStr(GetEleOrder(N, UiNodeSlot::Id)));
					// **SameLine 必须发在 EndChild 之后**。
					// 发在 BeginChild 之后（仍在子区内）时，它作用于子区内部
					// 的光标，对兄弟节点毫无影响——于是侧栏与主区仍各占一行，
					// 表现为「主区掉到侧栏下面」而不是并排。
					// 这正是用户报的「后续界面显示在下面而不是右侧」的根因。
					if (Attr(N, "same") == "1") Call1("ImGuiSameLine", Handle);
				}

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

	// 取控件矩形：Domain = {控件 Id 流}；Range = {found:Bool, x0,y0,x1,y1:Double}
	// 矩形在渲染时采集（CaptureRect），所以调用方必须先渲染过一帧。
	// 找不到时 found=false 且 LastErr 仍为 Ok——「这个控件不在画面上」
	// 是正常查询结果，不是错误。
	bool UiRenderItemRectFunction(Element& Domain, Element& Range)

	{

		LastErr() = UiRenderError::Ok;

		NewBoolElementFunction(EmptyElement, Range);
		GetBoolElement(Range) = false;

		if (GetEleOrderSize(Domain) < 1) {
			LastErr() = UiRenderError::BadDomain;
			return true;
		}
		Element& IdE = GetEleOrder(Domain, 0);
		std::string Want;
		if (IdE.KeySpace != nullptr && IdE.Size > 0)
			Want.assign(IdE.KeySpace,
				(IdE.KeySpace[IdE.Size - 1] == '\0') ? IdE.Size - 1 : IdE.Size);
		if (Want.empty()) {
			LastErr() = UiRenderError::BadDomain;
			return true;
		}

		for (const auto& KV : RectTable()) {
			if (KV.first != Want) continue;
			GetBoolElement(Range) = true;
			// 追加四个 Double 槽（Range 原本只有 found 一个 Bool 槽）
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 5;
			Element NewRange;
			UIntNewElementOrderFunction(U, NewRange);
			ReleaseElementFunction(EmptyElement, U);
			{
				Element B;
				NewBoolElementFunction(EmptyElement, B);
				GetBoolElement(B) = true;
				GetEleOrder(NewRange, 0) &= B;
			}
			double Vals[4] = { KV.second.X0, KV.second.Y0, KV.second.X1, KV.second.Y1 };
			for (int I = 0; I < 4; I++) {
				Element V;
				NewUIntElementFunction(EmptyElement, V);
				GetUIntElement(V) = (unsigned int)sizeof(double);
				ResizeElementFunction(V, GetEleOrder(NewRange, I + 1));
				ReleaseElementFunction(EmptyElement, V);
				memcpy_s(GetEleOrder(NewRange, I + 1).KeySpace, sizeof(double),
					&Vals[I], sizeof(double));
			}
			ReleaseElementFunction(EmptyElement, Range);
			Range &= NewRange;	// 移交
			return true;
		}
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

	__declspec(dllexport) Q_A::Map UiRenderItemRect(

		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::UiRenderItemRectFunction);

}
