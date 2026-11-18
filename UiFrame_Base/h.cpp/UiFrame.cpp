#include"All_UiFrame_Base.h"



#include"E_S_M/h.cpp/All_E_S_M.h"



#include<Windows.h>

#include<cstdio>

#include<cstring>

#include<string>

#include<vector>



namespace Q_A {

	namespace {

		unsigned int& LastErr()

		{

			static unsigned int E = UiFrameError::Ok;

			return E;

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



		void PutUInt(unsigned int V, Element& Out)

		{

			Element T;

			NewUIntElementFunction(EmptyElement, T);

			GetUIntElement(T) = V;

			ZeroElementFunction(EmptyElement, Out);

			Out &= T;

		}



		// 建 6 槽节点

		void NewNode(Element& Out)

		{

			Element U;

			NewUIntElementFunction(EmptyElement, U);

			GetUIntElement(U) = UiNode_Order::UN_OrderNumber;

			UIntNewElementOrderFunction(U, Out);

			ReleaseElementFunction(EmptyElement, U);

			// Attrs / Children 必须建成序，否则写子槽越界

			{

				Element Z;

				NewUIntElementFunction(EmptyElement, Z);

				GetUIntElement(Z) = 0;

				UIntNewElementOrderFunction(Z, GetEleOrder(Out, UiNode_Order::UN_Attrs));

				UIntNewElementOrderFunction(Z, GetEleOrder(Out, UiNode_Order::UN_Children));

				ReleaseElementFunction(EmptyElement, Z);

			}

			PutStr("", GetEleOrder(Out, UiNode_Order::UN_Id));

			PutStr("", GetEleOrder(Out, UiNode_Order::UN_Title));

			PutUInt(UiKind::Root, GetEleOrder(Out, UiNode_Order::UN_Kind));

			PutUInt(UiFlags::Visible, GetEleOrder(Out, UiNode_Order::UN_Flags));

		}



		unsigned int GetNodeKind(Element& Node)

		{

			if (Node.KeySpace == nullptr ||

				GetEleOrderSize(Node) <= UiNode_Order::UN_Kind) return UINT_MAX;

			Element& K = GetEleOrder(Node, UiNode_Order::UN_Kind);

			return (K.KeySpace != nullptr && K.Size >= sizeof(unsigned int))

				? GetUIntElement(K) : UINT_MAX;

		}



		void SetNodeKind(Element& Node, unsigned int K)

		{

			if (Node.KeySpace == nullptr) return;

			PutUInt(K, GetEleOrder(Node, UiNode_Order::UN_Kind));

		}



		void SetNodeId(Element& Node, const std::string& S)

		{

			if (Node.KeySpace == nullptr) return;

			ZeroElementFunction(EmptyElement, GetEleOrder(Node, UiNode_Order::UN_Id));

			PutStr(S, GetEleOrder(Node, UiNode_Order::UN_Id));

		}



		void SetNodeTitle(Element& Node, const std::string& S)

		{

			if (Node.KeySpace == nullptr) return;

			ZeroElementFunction(EmptyElement, GetEleOrder(Node, UiNode_Order::UN_Title));

			PutStr(S, GetEleOrder(Node, UiNode_Order::UN_Title));

		}



		// 追加属性 key=value（重建 Attrs 序，旧项按视图搬运）

		void AddAttr(Element& Node, const std::string& K, const std::string& V)

		{

			if (Node.KeySpace == nullptr) return;

			Element& Attrs = GetEleOrder(Node, UiNode_Order::UN_Attrs);

			unsigned int N = (Attrs.KeySpace != nullptr &&

				Attrs.Size % sizeof(Element) == 0) ? GetEleOrderSize(Attrs) : 0;

			Element Next, NU;

			NewUIntElementFunction(EmptyElement, NU);

			GetUIntElement(NU) = N + 1;

			UIntNewElementOrderFunction(NU, Next);

			ReleaseElementFunction(EmptyElement, NU);

			// **必须 &= 移交所有权**：用 |= 只是视图，Next 出作用域析构时

			// 会 delete[] 掉同一块缓冲，Attrs 立刻悬垂（实测 segfault）。

			for (unsigned int I = 0; I < N; I++)

				GetEleOrder(Next, I) &= GetEleOrder(Attrs, I);

			Element& Slot = GetEleOrder(Next, N);

			{

				Element PU;

				NewUIntElementFunction(EmptyElement, PU);

				GetUIntElement(PU) = UiAttr_Order::UA_OrderNumber;

				UIntNewElementOrderFunction(PU, Slot);

				ReleaseElementFunction(EmptyElement, PU);

			}

			PutStr(K, GetEleOrder(Slot, UiAttr_Order::UA_Key));

			PutStr(V, GetEleOrder(Slot, UiAttr_Order::UA_Value));

			// 旧数组缓冲由 Release 释放（子项已被移走，不会被连带释放）

			ReleaseElementFunction(EmptyElement, Attrs);

			Attrs &= Next;	// 移交：Next 变空，不再二次释放

		}



		// 追加子节点（接管所有权）

		void AppendChild(Element& Parent, Element& Child)

		{

			if (Parent.KeySpace == nullptr) {

				ReleaseElementFunction(EmptyElement, Child);

				return;

			}

			Element& Ch = GetEleOrder(Parent, UiNode_Order::UN_Children);

			unsigned int N = (Ch.KeySpace != nullptr &&

				Ch.Size % sizeof(Element) == 0) ? GetEleOrderSize(Ch) : 0;

			Element Next, NU;

			NewUIntElementFunction(EmptyElement, NU);

			GetUIntElement(NU) = N + 1;

			UIntNewElementOrderFunction(NU, Next);

			ReleaseElementFunction(EmptyElement, NU);

			// 同 AddAttr：逐项 &= 移交所有权，否则旧子项会被二次释放

			for (unsigned int I = 0; I < N; I++)

				GetEleOrder(Next, I) &= GetEleOrder(Ch, I);

			GetEleOrder(Next, N) &= Child;	// 接管

			ReleaseElementFunction(EmptyElement, Ch);	// 只放旧数组缓冲

			Ch &= Next;	// 移交：Next 变空，不再二次释放

		}



		unsigned int ChildCount(Element& Node)

		{

			if (Node.KeySpace == nullptr) return 0;

			Element& Ch = GetEleOrder(Node, UiNode_Order::UN_Children);

			return (Ch.KeySpace != nullptr && Ch.Size % sizeof(Element) == 0)

				? GetEleOrderSize(Ch) : 0;

		}



		struct FlatItem {

			unsigned int Kind;

			std::string Id;

			unsigned int Depth;

			std::string Path;

		};



		void FlattenInto(Element& Node, unsigned int Depth, const std::string& Prefix,

			std::vector<FlatItem>& Out, unsigned int Limit)

		{

			if (Out.size() >= Limit || Node.KeySpace == nullptr) return;

			FlatItem It;

			It.Kind = GetNodeKind(Node);

			It.Id = EleStr(GetEleOrder(Node, UiNode_Order::UN_Id));

			It.Depth = Depth;

			It.Path = Prefix.empty() ? It.Id : (Prefix + "/" + It.Id);

			Out.push_back(It);

			Element& Ch = GetEleOrder(Node, UiNode_Order::UN_Children);

			unsigned int N = ChildCount(Node);

			for (unsigned int I = 0; I < N; I++)

				FlattenInto(GetEleOrder(Ch, I), Depth + 1, It.Path, Out, Limit);

		}



		struct ValidateState {

			unsigned int Nodes = 0;

			std::vector<std::string> Errors;

			std::vector<std::string> SeenIds;

			unsigned int MaxNodes = 4096;

		};



		void ValidateNode(Element& Node, const std::string& Path, ValidateState& St)

		{

			if (St.Nodes >= St.MaxNodes || Node.KeySpace == nullptr) return;

			St.Nodes++;

			unsigned int K = GetNodeKind(Node);

			if (K == UINT_MAX) St.Errors.push_back("kind/missing @" + Path);

			else if (UiKindName(K) == nullptr)

				St.Errors.push_back("kind/unknown(" + std::to_string(K) + ") @" + Path);

			std::string Id = EleStr(GetEleOrder(Node, UiNode_Order::UN_Id));

			if (Id.empty()) St.Errors.push_back("id/empty @" + Path);

			else {

				bool Dup = false;

				for (const auto& S : St.SeenIds) { if (S == Id) { Dup = true; break; } }

				if (Dup) St.Errors.push_back("id/duplicate(" + Id + ") @" + Path);

				else St.SeenIds.push_back(Id);

			}

			Element& Ch = GetEleOrder(Node, UiNode_Order::UN_Children);

			unsigned int N = ChildCount(Node);

			for (unsigned int I = 0; I < N; I++)

				ValidateNode(GetEleOrder(Ch, I), Path + "/" + std::to_string(I), St);

		}



		struct DslLine {

			unsigned int Indent;

			std::string Kind;

			std::string Id;

			std::string Title;

			std::vector<std::pair<std::string, std::string>> Attrs;

		};



		bool ParseDsl(const std::string& Text, std::vector<DslLine>& Out, std::string& Why)

		{

			unsigned int Ln = 0;

			size_t Pos = 0;

			while (Pos <= Text.size()) {

				size_t End = Text.find('\n', Pos);

				if (End == std::string::npos) End = Text.size();

				std::string Raw = Text.substr(Pos, End - Pos);

				Pos = End + 1;

				Ln++;

				if (!Raw.empty() && Raw.back() == '\r') Raw.pop_back();

				unsigned int Ind = 0;

				size_t P = 0;

				while (P < Raw.size()) {

					if (Raw[P] == '\t') { Ind++; P++; }

					else if (Raw[P] == ' ' && P + 1 < Raw.size() && Raw[P + 1] == ' ') {

						Ind++; P += 2;

					}

					else break;

				}

				std::string Body = Raw.substr(P);

				size_t Hash = Body.find('#');

				if (Hash != std::string::npos) Body = Body.substr(0, Hash);

				while (!Body.empty() && (Body.back() == ' ' || Body.back() == '\t'))

					Body.pop_back();

				if (Body.empty()) continue;



				std::vector<std::string> Tok;

				{

					std::string Cur;

					for (char C : Body) {

						if (C == ' ' || C == '\t') {

							if (!Cur.empty()) { Tok.push_back(Cur); Cur.clear(); }

						}

						else Cur.push_back(C);

					}

					if (!Cur.empty()) Tok.push_back(Cur);

				}

				if (Tok.size() < 2) {

					Why = "line " + std::to_string(Ln) + ": need <Kind> <Id>";

					return false;

				}

				DslLine L;

				L.Indent = Ind;

				L.Kind = Tok[0];

				L.Id = Tok[1];

				for (size_t I = 2; I < Tok.size(); I++) {

					size_t Eq = Tok[I].find('=');

					if (Eq != std::string::npos)

						L.Attrs.push_back({ Tok[I].substr(0, Eq), Tok[I].substr(Eq + 1) });

					else if (L.Title.empty()) L.Title = Tok[I];

				}

				Out.push_back(L);

			}

			if (Out.empty()) {

				Why = "empty spec";

				return false;

			}

			return true;

		}

	}



	// ===== 版本 =====

	bool UiFrameVersionFunction(Element& Domain, Element& Range)

	{

		(void)Domain;

		PutStr("ui-frame/1.0", Range);

		return true;

	}



	// ===== 表格数据 → 表格树 =====
	// 这是「交互闭环」的数据绑定层：任何 op 返回的二维表（知识库列表、
	// 对象列表、上下文列表）都能走这里变成可渲染的表格树，不必为每个
	// 面板单写一份构造代码。
	//
	// Domain = {表名流, DSV 文本流, [可点击列声明流]}；Range = Table 节点树。
	// DSV 约定：行用 '\n'（容忍 '\r'），字段用 '\t'。首行为表头。
	// 字段内的 '\t' 已被上游转义掉——本层不做转义，避免两处规则。
	//
	// 可点击列声明：`列名:命令前缀`（如 `name:kb.open:`）。
	// 命中的那列单元格变 Button 而非 Text，点击产生 cmd=`前缀+单元格值`。
	// 为什么是「声明列」而不是「所有单元格都可点」：表格里多数列是数字或
	// 说明，全都变成按钮会让整张表看着像一堆控件，也把可点击的地方稀释掉。
	bool UiFrameFromTableFunction(Element& Domain, Element& Range)

	{

		LastErr() = UiFrameError::Ok;

		if (GetEleOrderSize(Domain) < 2) {

			LastErr() = UiFrameError::BadDomain;

			return true;

		}

		std::string TableName = EleStr(GetEleOrder(Domain, 0));

		std::string Text = EleStr(GetEleOrder(Domain, 1));

		// 可点击列：LinkCol 是列序号（UINT_MAX=无），LinkPrefix 是命令前缀
		std::string LinkColName, LinkPrefix;
		if (GetEleOrderSize(Domain) >= 3) {
			std::string Spec = EleStr(GetEleOrder(Domain, 2));
			size_t Colon = Spec.find(':');
			if (Colon != std::string::npos) {
				LinkColName = Spec.substr(0, Colon);
				LinkPrefix = Spec.substr(Colon + 1);
			}
			else if (!Spec.empty()) {
				LinkColName = Spec;
				LinkPrefix = "link:";
			}
		}

		if (TableName.empty()) TableName = "table";

		// 切行
		std::vector<std::vector<std::string>> Rows;

		{

			std::vector<std::string> Cur;

			std::string Fld;

			for (size_t I = 0; I < Text.size(); I++) {

				char C = Text[I];

				if (C == '\t') {

					Cur.push_back(Fld);

					Fld.clear();

				}

				else if (C == '\n') {

					Cur.push_back(Fld);

					Fld.clear();

					if (!(Cur.size() == 1 && Cur[0].empty())) Rows.push_back(Cur);

					Cur.clear();

				}

				else if (C == '\r') {

					// 忽略

				}

				else {

					Fld.push_back(C);

				}

			}

			if (!Fld.empty() || !Cur.empty()) {

				Cur.push_back(Fld);

				if (!(Cur.size() == 1 && Cur[0].empty())) Rows.push_back(Cur);

			}

		}

		if (Rows.empty()) {

			LastErr() = UiFrameError::BadSpec;

			return true;

		}

		unsigned int Cols = (unsigned int)Rows[0].size();

		if (Cols == 0) Cols = 1;

		// Table 容器

		Element Table;

		NewNode(Table);

		SetNodeKind(Table, UiKind::Table);

		SetNodeId(Table, TableName);

		SetNodeTitle(Table, TableName);

		AddAttr(Table, "cols", std::to_string(Cols));

		// 可点击列在表头里定位：用表头名而不是列序号，
		// 这样上游 op 增删列时不会悄悄点到错的列。
		unsigned int LinkCol = UINT_MAX;
		if (!LinkColName.empty()) {
			for (unsigned int C = 0; C < Rows[0].size(); C++) {
				if (Rows[0][C] == LinkColName) { LinkCol = C; break; }
			}
			if (LinkCol == UINT_MAX) {
				// 声明了列却找不到：不静默当普通文本——那会让「点了没反应」
				// 变成查不出的问题。降级为普通文本但记一条诊断。
				fprintf(stderr, "[UIF] link col not found: %s%c",
					LinkColName.c_str(), 10);
				fflush(stderr);
			}
		}

		// 行数上限：ImGui 的表格在单个子区里塞 124 行会超出可视高度，
		// 而表格自己不加 ScrollY（加了会被 IsClippedEx 判裁剪而整表失败）。
		// 所以这里限制行数，超出部分明确写出来——
		// 「只显示前 60 行」比「整表在某帧突然消失」好得多。
		const unsigned int MaxRows = 60;
		unsigned int RowLimit = (unsigned int)Rows.size();
		bool Truncated = false;
		if (RowLimit > MaxRows + 1) { RowLimit = MaxRows + 1; Truncated = true; }
		for (unsigned int RI = 0; RI < RowLimit; RI++) {

			Element Row;

			NewNode(Row);

			SetNodeKind(Row, UiKind::TableRow);

			SetNodeId(Row, "row" + std::to_string(RI));

			SetNodeTitle(Row, "");

			if (RI == 0) AddAttr(Row, "header", "1");

			for (unsigned int CI = 0; CI < Rows[RI].size(); CI++) {

				Element Cell;

				NewNode(Cell);

				// 表头恒为文本（点表头没有语义）；数据行里命中的列变按钮
				bool IsLink = (RI > 0 && CI == LinkCol && !Rows[RI][CI].empty());

				SetNodeKind(Cell, IsLink ? UiKind::Button : UiKind::Text);

				SetNodeId(Cell, "c" + std::to_string(RI) + "_" + std::to_string(CI));

				SetNodeTitle(Cell, Rows[RI][CI]);

				if (IsLink) AddAttr(Cell, "cmd", LinkPrefix + Rows[RI][CI]);

				AppendChild(Row, Cell);

			}

			AppendChild(Table, Row);

		}

		if (Truncated) {
			Element Tr;
			NewNode(Tr);
			SetNodeKind(Tr, UiKind::Text);
			SetNodeId(Tr, "trunc");
			SetNodeTitle(Tr, "…共 " + std::to_string(Rows.size() - 1) +
				" 行，已显示前 " + std::to_string(RowLimit - 1) + " 行");
			AppendChild(Table, Tr);
		}

		Range &= Table;	// 接管

		return true;

	}



	// ===== 标准 IDE 框架 =====

	bool UiFrameIdeFunction(Element& Domain, Element& Range)

	{

		(void)Domain;

		NewNode(Range);

		SetNodeKind(Range, UiKind::Root);

		SetNodeId(Range, "ide");

		SetNodeTitle(Range, "Q_A IDE");

		AddAttr(Range, "preset", "default");



		{	// 活动栏

			Element Bar;

			NewNode(Bar);

			SetNodeKind(Bar, UiKind::Panel);

			SetNodeId(Bar, "activity");

			SetNodeTitle(Bar, "活动栏");

			AddAttr(Bar, "w", "48");

			const struct { const char* id; const char* t; const char* c; } Acts[] = {

				{ "act.files", "文件", "ui.show.files" },

				{ "act.kb", "知识库", "ui.show.kb" },

				{ "act.debug", "调试", "ui.show.debug" },

			};

			for (const auto& A : Acts) {

				Element B;

				NewNode(B);

				SetNodeKind(B, UiKind::Button);

				SetNodeId(B, A.id);

				SetNodeTitle(B, A.t);

				AddAttr(B, "cmd", A.c);

				AppendChild(Bar, B);

			}

			AppendChild(Range, Bar);

		}

		{	// 侧栏

			Element Side;

			NewNode(Side);

			SetNodeKind(Side, UiKind::Panel);

			SetNodeId(Side, "sidebar");

			SetNodeTitle(Side, "资源管理器");

			AddAttr(Side, "w", "280");

			{

				Element T;

				NewNode(T);

				SetNodeKind(T, UiKind::Tree);

				SetNodeId(T, "tree.kbase");

				SetNodeTitle(T, "知识库");

				{

					Element X;

					NewNode(X);

					SetNodeKind(X, UiKind::Text);

					SetNodeId(X, "kb.hint");

					SetNodeTitle(X, "共 57 个库");

					AddAttr(X, "color", "muted");

					AppendChild(T, X);

				}

				{

					Element B;

					NewNode(B);

					SetNodeKind(B, UiKind::Button);

					SetNodeId(B, "kb.reload");

					SetNodeTitle(B, "刷新");

					AddAttr(B, "cmd", "kb.reload");

					AppendChild(T, B);

				}

				AppendChild(Side, T);

			}

			{

				Element T;

				NewNode(T);

				SetNodeKind(T, UiKind::Tree);

				SetNodeId(T, "tree.plugins");

				SetNodeTitle(T, "插件");

				AppendChild(Side, T);

			}

			AppendChild(Range, Side);

		}

		{	// 编辑区

			Element Ed;

			NewNode(Ed);

			SetNodeKind(Ed, UiKind::Panel);

			SetNodeId(Ed, "editor");

			SetNodeTitle(Ed, "编辑区");

			{

				Element R;

				NewNode(R);

				SetNodeKind(R, UiKind::Row);

				SetNodeId(R, "editor.toolbar");

				{

					Element B;

					NewNode(B);

					SetNodeKind(B, UiKind::Button);

					SetNodeId(B, "editor.save");

					SetNodeTitle(B, "保存");

					AddAttr(B, "cmd", "editor.save");

					AppendChild(R, B);

				}

				{

					Element B;

					NewNode(B);

					SetNodeKind(B, UiKind::Button);

					SetNodeId(B, "editor.run");

					SetNodeTitle(B, "运行");

					AddAttr(B, "cmd", "editor.run");

					AppendChild(R, B);

				}

				AppendChild(Ed, R);

			}

			{

				Element S;

				NewNode(S);

				SetNodeKind(S, UiKind::Separator);

				SetNodeId(S, "editor.sep");

				AppendChild(Ed, S);

			}

			{

				Element T;

				NewNode(T);

				SetNodeKind(T, UiKind::Text);

				SetNodeId(T, "editor.body");

				SetNodeTitle(T, "（未打开文件）");

				AppendChild(Ed, T);

			}

			AppendChild(Range, Ed);

		}

		{	// 底部面板

			Element Bot;

			NewNode(Bot);

			SetNodeKind(Bot, UiKind::Panel);

			SetNodeId(Bot, "bottom");

			SetNodeTitle(Bot, "输出");

			AddAttr(Bot, "h", "160");

			{

				Element T;

				NewNode(T);

				SetNodeKind(T, UiKind::Text);

				SetNodeId(T, "bottom.text");

				SetNodeTitle(T, "就绪");

				AppendChild(Bot, T);

			}

			AppendChild(Range, Bot);

		}

		return true;

	}



	// ===== DSL 构造 =====

	bool UiFrameFromSpecFunction(Element& Domain, Element& Range)

	{

		LastErr() = UiFrameError::Ok;

		if (GetEleOrderSize(Domain) < 1) {

			LastErr() = UiFrameError::BadDomain;

			return true;

		}

		// 去掉尾部 NUL：不去的话最后一行会变成 ""，

		// 非空但切词为 0，被误报成语法错误（实测踩到）。

		std::string Text = EleStr(GetEleOrder(Domain, 0), true);

		if (Text.empty()) {

			LastErr() = UiFrameError::BadSpec;

			return true;

		}

		std::vector<DslLine> Lines;

		std::string Why;

		if (!ParseDsl(Text, Lines, Why)) {

			LastErr() = UiFrameError::BadSpec;

			fprintf(stderr, "[UIF] dsl: %s%c", Why.c_str(), 10);

			fflush(stderr);

			return true;

		}



		// 按缩进还原层级：用「每层当前节点」数组，避免栈语义混乱

		// **按路径定位，不缓存地址**：AppendChild 会重建 Children 数组，

		// 子项物理位置随之搬走；缓存的 Element* 会立刻悬垂（实测 segfault）。

		// 故每层只记「索引路径」，用时从 Root 沿路径重新走一遍。

		std::vector<unsigned int> Path;	// Path[i] = 第 i 层在父节点 Children 中的下标

		Element Root;

		ZeroElementFunction(EmptyElement, Root);

		bool HaveRoot = false;



		auto NodeAt = [&](const std::vector<unsigned int>& P) -> Element* {

			// 沿路径走；任一步失败返回 nullptr

			Element* Cur = &Root;

			if (Cur->KeySpace == nullptr) return nullptr;

			for (unsigned int I = 0; I < P.size(); I++) {

				unsigned int CN = ChildCount(*Cur);

				if (P[I] >= CN) return nullptr;

				Cur = &GetEleOrder(GetEleOrder(*Cur, UiNode_Order::UN_Children), P[I]);

				if (Cur->KeySpace == nullptr) return nullptr;

			}

			return Cur;

		};



		for (const auto& L : Lines) {

			unsigned int K = UiKindFromName(L.Kind);

			bool Unknown = (K == UINT_MAX);

			if (Unknown) K = UiKind::Text;



			Element N;

			NewNode(N);

			SetNodeKind(N, K);

			SetNodeId(N, L.Id);

			if (!L.Title.empty()) SetNodeTitle(N, L.Title);

			else if (Unknown) SetNodeTitle(N, "<unknown:" + L.Kind + ">");

			for (const auto& A : L.Attrs) AddAttr(N, A.first, A.second);



			if (!HaveRoot) {

				Root &= N;	// 接管

				HaveRoot = true;

				Path.clear();

				continue;

			}



			// 父路径长度 = Indent-1（Root 本身占路径长度 0）。

			// 判据必须是 Path.size() >= ParentLen，不是 >= Indent：

			// 写成后者会让「缩进 1 的第一行」被当成跳级而整行丢弃

			// （实测：tree 及其子树全被跳过，展平只得 3 项）。

			std::vector<unsigned int> ParentPath;

			unsigned int ParentLen = (L.Indent == 0) ? 0 : (L.Indent - 1);

			if (Path.size() < ParentLen) continue;	// 缩进跳级，忽略该行

			ParentPath.assign(Path.begin(), Path.begin() + ParentLen);



			Element* Parent = NodeAt(ParentPath);

			if (Parent == nullptr) continue;

			unsigned int CN = ChildCount(*Parent);

			AppendChild(*Parent, N);	// N 被接管

			// 新节点的路径 = 父路径 + 新下标

			Path = ParentPath;

			Path.push_back(CN);

		}



		if (!HaveRoot) {

			LastErr() = UiFrameError::BadSpec;

			return true;

		}



		// 根必须 Root 类型，否则包一层

		if (GetNodeKind(Root) != UiKind::Root) {

			Element Wrap;

			NewNode(Wrap);

			SetNodeKind(Wrap, UiKind::Root);

			SetNodeId(Wrap, "root");

			AppendChild(Wrap, Root);	// Root 被接管

			Range &= Wrap;				// 移交

		}

		else {

			Range &= Root;				// 移交

		}

		return true;

	}



	// ===== 校验 =====

	bool UiFrameValidateFunction(Element& Domain, Element& Range)

	{

		Element U;

		NewUIntElementFunction(EmptyElement, U);

		GetUIntElement(U) = 3;

		UIntNewElementOrderFunction(U, Range);

		ReleaseElementFunction(EmptyElement, U);



		ValidateState St;

		if (GetEleOrderSize(Domain) >= 1) {

			Element& Root = GetEleOrder(Domain, 0);

			if (Root.KeySpace != nullptr) ValidateNode(Root, "root", St);

			else St.Errors.push_back("root/empty");

		}

		else St.Errors.push_back("domain/empty");



		{

			Element B;

			NewBoolElementFunction(EmptyElement, B);

			GetBoolElement(B) = St.Errors.empty();

			GetEleOrder(Range, 0) &= B;

		}

		{

			Element N;

			NewUIntElementFunction(EmptyElement, N);

			GetUIntElement(N) = St.Nodes;

			GetEleOrder(Range, 1) &= N;

		}

		{

			Element& Errs = GetEleOrder(Range, 2);

			Element N;

			NewUIntElementFunction(EmptyElement, N);

			GetUIntElement(N) = (unsigned int)St.Errors.size();

			UIntNewElementOrderFunction(N, Errs);

			ReleaseElementFunction(EmptyElement, N);

			for (unsigned int I = 0; I < St.Errors.size(); I++)

				PutStr(St.Errors[I], GetEleOrder(Errs, I));

		}

		return true;

	}



	// ===== 展平 =====

	bool UiFrameFlattenFunction(Element& Domain, Element& Range)

	{

		std::vector<FlatItem> Items;

		if (GetEleOrderSize(Domain) >= 1) {

			Element& Root = GetEleOrder(Domain, 0);

			if (Root.KeySpace != nullptr) FlattenInto(Root, 0, "", Items, 4096);

		}

		Element U;

		NewUIntElementFunction(EmptyElement, U);

		GetUIntElement(U) = (unsigned int)Items.size();

		UIntNewElementOrderFunction(U, Range);

		ReleaseElementFunction(EmptyElement, U);

		for (unsigned int I = 0; I < Items.size(); I++) {

			Element& Slot = GetEleOrder(Range, I);

			{

				Element NU;

				NewUIntElementFunction(EmptyElement, NU);

				GetUIntElement(NU) = 4;

				UIntNewElementOrderFunction(NU, Slot);

				ReleaseElementFunction(EmptyElement, NU);

			}

			PutUInt(Items[I].Kind, GetEleOrder(Slot, 0));

			PutStr(Items[I].Id, GetEleOrder(Slot, 1));

			PutUInt(Items[I].Depth, GetEleOrder(Slot, 2));

			PutStr(Items[I].Path, GetEleOrder(Slot, 3));

		}

		return true;

	}



	// ===== 按 Id 查找 =====

	bool UiFrameFindFunction(Element& Domain, Element& Range)

	{

		Element U;

		NewUIntElementFunction(EmptyElement, U);

		GetUIntElement(U) = 2;

		UIntNewElementOrderFunction(U, Range);

		ReleaseElementFunction(EmptyElement, U);

		{

			Element B;

			NewBoolElementFunction(EmptyElement, B);

			GetBoolElement(B) = false;

			GetEleOrder(Range, 0) &= B;

		}

		if (GetEleOrderSize(Domain) < 2) return true;

		std::string Want = EleStr(GetEleOrder(Domain, 1));

		if (Want.empty()) return true;



		std::vector<Element*> Stack;

		if (GetEleOrder(Domain, 0).KeySpace != nullptr)

			Stack.push_back(&GetEleOrder(Domain, 0));

		while (!Stack.empty()) {

			Element* N = Stack.back();

			Stack.pop_back();

			if (N == nullptr || N->KeySpace == nullptr) continue;

			{

				std::string Hav = EleStr(GetEleOrder(*N, UiNode_Order::UN_Id));

				if (Hav == Want) {

				Element B;

				NewBoolElementFunction(EmptyElement, B);

				GetBoolElement(B) = true;

				GetEleOrder(Range, 0) &= B;

					GetEleOrder(Range, 1) |= *N;

					return true;

				}

			}

			Element& Ch = GetEleOrder(*N, UiNode_Order::UN_Children);

			unsigned int CN = ChildCount(*N);

			for (unsigned int I = 0; I < CN; I++) Stack.push_back(&GetEleOrder(Ch, I));

		}

		return true;

	}



	// ===== 产出启发键（框架库不碰引擎）=====

	// Domain = {节点树}；Range = Order<字节流>，每条一个待投递键

	//

	// 为什么只产出键、不直接投递：投递要调 BootstrapPostInspireQuestion，

	// 那是引擎侧能力。框架库若直接调，就绑死在内核上——既带来链接依赖，

	// 也违背「框架只声明、执行交给别人」的分层。改为产出键列表，由调用方

	// （daemon / 捕获链）投递：同一份框架描述可以被 ImGui 渲染，也可以只做

	// 结构校验，都不需要引擎在场。

	bool UiFrameInspireFunction(Element& Domain, Element& Range)

	{

		LastErr() = UiFrameError::Ok;

		Element U;

		NewUIntElementFunction(EmptyElement, U);

		GetUIntElement(U) = 0;

		UIntNewElementOrderFunction(U, Range);

		ReleaseElementFunction(EmptyElement, U);



		if (GetEleOrderSize(Domain) < 1) {

			LastErr() = UiFrameError::BadDomain;

			return true;

		}

		Element& Root = GetEleOrder(Domain, 0);

		if (Root.KeySpace == nullptr) {

			LastErr() = UiFrameError::BadDomain;

			return true;

		}



		std::vector<std::string> Keys;

		std::vector<Element*> Stack;

		Stack.push_back(&Root);

		while (!Stack.empty()) {

			Element* N = Stack.back();

			Stack.pop_back();

			if (N == nullptr || N->KeySpace == nullptr) continue;

			unsigned int K = GetNodeKind(*N);

			std::string Id = EleStr(GetEleOrder(*N, UiNode_Order::UN_Id));

			// Root 不投递：它只承载子节点，不产生渲染工作

			if (K != UiKind::Root && !Id.empty()) {

				const char* KN = UiKindName(K);

				Keys.push_back(std::string("ui/") + (KN ? KN : "?") + "/" + Id);

			}

			Element& Ch = GetEleOrder(*N, UiNode_Order::UN_Children);

			unsigned int CN = ChildCount(*N);

			for (unsigned int I = 0; I < CN; I++) Stack.push_back(&GetEleOrder(Ch, I));

		}

		if (Keys.empty()) return true;



		Element KU;

		NewUIntElementFunction(EmptyElement, KU);

		GetUIntElement(KU) = (unsigned int)Keys.size();

		UIntNewElementOrderFunction(KU, Range);

		ReleaseElementFunction(EmptyElement, KU);

		for (unsigned int I = 0; I < Keys.size(); I++)

			PutStr(Keys[I], GetEleOrder(Range, I));

		return true;

	}



// ===== 导出（必须在 namespace 之外 + extern "C"）=====
// MSVC 对命名空间内的 C++ 全局对象做名字修饰，导出名会变成
// ?UiFrameVersion@Q_A@@3UMap@1@A；而内核按裸名 GetProcAddress 取不到，
// UMS 桥接随即静默失败（probe 的 found 恒为 0）。
// 放进 extern "C" 且置于 namespace 之外后才得到裸名（与 Monitor 库同构）。


}  // namespace Q_A

extern "C" {

	__declspec(dllexport) Q_A::Map UiFrameVersion(

		&Q_A::NullElementSet, &Q_A::NullElementSet, Q_A::UiFrameVersionFunction);

	__declspec(dllexport) Q_A::Map UiFrameIde(

		&Q_A::NullElementSet, &Q_A::ElementOrderSet, Q_A::UiFrameIdeFunction);

	__declspec(dllexport) Q_A::Map UiFrameFromSpec(

		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::UiFrameFromSpecFunction);

	__declspec(dllexport) Q_A::Map UiFrameFromTable(

		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::UiFrameFromTableFunction);

	__declspec(dllexport) Q_A::Map UiFrameValidate(

		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::UiFrameValidateFunction);

	__declspec(dllexport) Q_A::Map UiFrameFlatten(

		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::UiFrameFlattenFunction);

	__declspec(dllexport) Q_A::Map UiFrameFind(

		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::UiFrameFindFunction);

	__declspec(dllexport) Q_A::Map UiFrameInspire(

		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::UiFrameInspireFunction);

}
