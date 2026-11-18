#include"All_UiRender_Base.h"
#include"E_S_M/h.cpp/All_E_S_M.h"
#include<cstdio>
#include<cstring>
#include<string>
#include<vector>

namespace Q_A {
	// 测试桩：不依赖 ImGui 上下文，验证「树 → 原语调用序列」这段逻辑。
	// 这正是注入式设计（QaUiRenderSetUms）的好处：渲染库可以脱离 ImGui 单测。
	extern "C" void QaUiRenderSetUms(void* Fn);

	namespace Code_Test {
		namespace {
			std::vector<std::string>& Calls()
			{
				static std::vector<std::string> C;
				return C;
			}
			// 桩：记录调用名；ImGuiButton 返回 true 模拟「被点击」
			bool StubUms(const char* Name, Element& Domain, Element& Range)
			{
				(void)Domain;
				Calls().push_back(std::string(Name));
				NewBoolElementFunction(EmptyElement, Range);
				// 一律返回 true：ImGuiBegin 返回 false 会被当成"渲染失败"，
				// 而 ImGuiButton 返回 true 正好模拟"被点击"，两者都要。
				GetBoolElement(Range) = true;
				return true;
			}

			// 建节点：{Kind, Id, Title, Attrs, Children, Flags}
			void Node(Element& Out, unsigned int K, const char* Id, const char* Title)
			{
				Element U;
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
				auto PStr = [&](const char* S, Element& Dst) {
					unsigned int L = (unsigned int)strlen(S) + 1;
					Element T;
					NewUIntElementFunction(EmptyElement, T);
					GetUIntElement(T) = L;
					ResizeElementFunction(T, Dst);
					ReleaseElementFunction(EmptyElement, T);
					memcpy_s(Dst.KeySpace, Dst.Size, S, L);
				};
				auto PU = [&](unsigned int Idx, unsigned int V) {
					Element N;
					NewUIntElementFunction(EmptyElement, N);
					GetUIntElement(N) = V;
					GetEleOrder(Out, Idx) &= N;
				};
				PU(0, K);
				PStr(Id, GetEleOrder(Out, 1));
				PStr(Title, GetEleOrder(Out, 2));
				PU(5, 1);
			}

			void AddAttr(Element& N, const char* K, const char* V)
			{
				Element& A = GetEleOrder(N, 3);
				unsigned int AN = (A.KeySpace && A.Size % sizeof(Element) == 0)
					? GetEleOrderSize(A) : 0;
				Element Next, NU;
				NewUIntElementFunction(EmptyElement, NU);
				GetUIntElement(NU) = AN + 1;
				UIntNewElementOrderFunction(NU, Next);
				ReleaseElementFunction(EmptyElement, NU);
				for (unsigned int I = 0; I < AN; I++)
					GetEleOrder(Next, I) &= GetEleOrder(A, I);
				Element& Slot = GetEleOrder(Next, AN);
				{
					Element PU;
					NewUIntElementFunction(EmptyElement, PU);
					GetUIntElement(PU) = 2;
					UIntNewElementOrderFunction(PU, Slot);
					ReleaseElementFunction(EmptyElement, PU);
				}
				auto PStr = [&](const char* S, Element& Dst) {
					unsigned int L = (unsigned int)strlen(S) + 1;
					Element T;
					NewUIntElementFunction(EmptyElement, T);
					GetUIntElement(T) = L;
					ResizeElementFunction(T, Dst);
					ReleaseElementFunction(EmptyElement, T);
					memcpy_s(Dst.KeySpace, Dst.Size, S, L);
				};
				PStr(K, GetEleOrder(Slot, 0));
				PStr(V, GetEleOrder(Slot, 1));
				ReleaseElementFunction(EmptyElement, A);
				A &= Next;
			}

			void Append(Element& Parent, Element& Child)
			{
				Element& Ch = GetEleOrder(Parent, 4);
				unsigned int CN = (Ch.KeySpace && Ch.Size % sizeof(Element) == 0)
					? GetEleOrderSize(Ch) : 0;
				Element Next, NU;
				NewUIntElementFunction(EmptyElement, NU);
				GetUIntElement(NU) = CN + 1;
				UIntNewElementOrderFunction(NU, Next);
				ReleaseElementFunction(EmptyElement, NU);
				for (unsigned int I = 0; I < CN; I++)
					GetEleOrder(Next, I) &= GetEleOrder(Ch, I);
				GetEleOrder(Next, CN) &= Child;
				ReleaseElementFunction(EmptyElement, Ch);
				Ch &= Next;
			}
		}

		bool UiRenderSelfTestFunction(Element& Domain, Element& Range)
		{
			(void)Domain;
			NewBoolElementFunction(EmptyElement, Range);
			GetBoolElement(Range) = false;

			int Fail = 0;
			auto Check = [&](const char* Name, bool Cond) {
				printf("%s  %s\n", Cond ? "PASS" : "FAIL", Name);
				fflush(stdout);
				if (!Cond) Fail++;
			};

			QaUiRenderSetUms((void*)&StubUms);
			UiRenderClearCmdsFunction(EmptyElement, EmptyElement);

			// ---- 版本 ----
			{
				Element R;
				ZeroElementFunction(EmptyElement, R);
				UiRenderVersionFunction(EmptyElement, R);
				Check("Version returns ui-render/ prefix",
					R.KeySpace != nullptr && R.Size > 1 &&
					strncmp(R.KeySpace, "ui-render/", 10) == 0);
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			}

			// ---- 已知 Kind 全渲染，无跳过 ----
			{
				Element Root;
				Node(Root, 0, "root", "R");	// Root
				Element P;
				Node(P, 1, "p1", "面板");	// Panel
				Element T;
				Node(T, 2, "t1", "文本");	// Text
				Append(P, T);
				Element B;
				Node(B, 3, "b1", "按钮");	// Button
				AddAttr(B, "cmd", "test.ping");
				Append(P, B);
				Append(Root, P);

				Calls().clear();
				Element D, R;
				Element U;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = 2;
				UIntNewElementOrderFunction(U, D);
				ReleaseElementFunction(EmptyElement, U);
				{
					Element H;
					NewUIntElementFunction(EmptyElement, H);
					GetUIntElement(H) = 7;	// 假句柄
					GetEleOrder(D, 0) &= H;
				}
				GetEleOrder(D, 1) |= Root;
				ZeroElementFunction(EmptyElement, R);
				UiRenderTreeFunction(D, R);

				unsigned int Drawn = 0, Skipped = 0, Cmds = 0;
				if (R.KeySpace != nullptr && GetEleOrderSize(R) >= 4) {
					Element& A = GetEleOrder(R, 0);
					if (A.KeySpace && A.Size >= 4) Drawn = GetUIntElement(A);
					Element& Bk = GetEleOrder(R, 1);
					if (Bk.KeySpace && Bk.Size >= 4) Skipped = GetUIntElement(Bk);
					Element& C = GetEleOrder(R, 3);
					if (C.KeySpace && C.Size >= 4) Cmds = GetUIntElement(C);
				}
				Check("Render draws known kinds, skips none", Skipped == 0);
				Check("Render counted 3 drawn (panel/text/button)", Drawn == 3);
				Check("Button cmd queued (1)", Cmds == 1);

				// 调用序列应含 Begin/Text/Button/End
				bool HasBegin = false, HasText = false, HasBtn = false, HasEnd = false;
				for (const auto& S : Calls()) {
					if (S == "ImGuiBegin") HasBegin = true;
					if (S == "ImGuiText") HasText = true;
					if (S == "ImGuiButton") HasBtn = true;
					if (S == "ImGuiEnd") HasEnd = true;
				}
				Check("Called ImGuiBegin", HasBegin);
				Check("Called ImGuiText", HasText);
				Check("Called ImGuiButton", HasBtn);
				Check("Called ImGuiEnd", HasEnd);

				// 命令队列
				Element CR;
				ZeroElementFunction(EmptyElement, CR);
				UiRenderCommandsFunction(EmptyElement, CR);
				bool CmdOk = false;
				if (GetEleOrderSize(CR) >= 1) {
					Element& C0 = GetEleOrder(CR, 0);
					CmdOk = (C0.KeySpace != nullptr && C0.Size > 0 &&
						strncmp(C0.KeySpace, "test.ping", 9) == 0);
				}
				Check("Command queue holds test.ping", CmdOk);
				if (CR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, CR);

				UiRenderClearCmdsFunction(EmptyElement, EmptyElement);
				ZeroElementFunction(EmptyElement, CR);
				UiRenderCommandsFunction(EmptyElement, CR);
				Check("ClearCmds empties queue", GetEleOrderSize(CR) == 0);
				if (CR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, CR);

				ZeroElementFunction(EmptyElement, GetEleOrder(D, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(D, 1));
				ReleaseElementFunction(EmptyElement, D);
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
				ReleaseElementFunction(EmptyElement, Root);
			}

			// ---- 未知 Kind 必须可见 ----
			{
				Element Root;
				Node(Root, 0, "root", "R");
				Element TB;
				Node(TB, 99, "tbl", "未知件");	// Kind 99：本库与框架库都没有
				Append(Root, TB);

				Calls().clear();
				Element D, R, U;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = 2;
				UIntNewElementOrderFunction(U, D);
				ReleaseElementFunction(EmptyElement, U);
				{
					Element H;
					NewUIntElementFunction(EmptyElement, H);
					GetUIntElement(H) = 7;
					GetEleOrder(D, 0) &= H;
				}
				GetEleOrder(D, 1) |= Root;
				ZeroElementFunction(EmptyElement, R);
				UiRenderTreeFunction(D, R);

				unsigned int Skipped = 0;
				std::string SkName;
				if (R.KeySpace != nullptr && GetEleOrderSize(R) >= 3) {
					Element& Bk = GetEleOrder(R, 1);
					if (Bk.KeySpace && Bk.Size >= 4) Skipped = GetUIntElement(Bk);
					Element& SK = GetEleOrder(R, 2);
					if (SK.KeySpace && SK.Size % sizeof(Element) == 0 &&
						GetEleOrderSize(SK) >= 1) {
						Element& E0 = GetEleOrder(SK, 0);
						if (E0.KeySpace && E0.Size > 0)
							SkName.assign(E0.KeySpace, E0.Size - 1);
					}
				}
				Check("Unknown kind counted as skipped (1)", Skipped == 1);
				Check("SkippedKinds names kind#99", SkName == "kind#99");

				ZeroElementFunction(EmptyElement, GetEleOrder(D, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(D, 1));
				ReleaseElementFunction(EmptyElement, D);
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
				ReleaseElementFunction(EmptyElement, Root);
			}

			// ---- 无注入时明确失败（不静默）----
			{
				QaUiRenderSetUms(nullptr);
				Element Root;
				Node(Root, 0, "root", "R");
				Element D, R, U;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = 2;
				UIntNewElementOrderFunction(U, D);
				ReleaseElementFunction(EmptyElement, U);
				{
					Element H;
					NewUIntElementFunction(EmptyElement, H);
					GetUIntElement(H) = 7;
					GetEleOrder(D, 0) &= H;
				}
				GetEleOrder(D, 1) |= Root;
				ZeroElementFunction(EmptyElement, R);
				UiRenderTreeFunction(D, R);
				// 状态里应有 NoContext
				Element SR;
				ZeroElementFunction(EmptyElement, SR);
				UiRenderStatusFunction(EmptyElement, SR);
				unsigned int LE = 99;
				if (SR.KeySpace != nullptr && GetEleOrderSize(SR) > 4) {
					Element& E = GetEleOrder(SR, 4);
					if (E.KeySpace && E.Size >= 4) LE = GetUIntElement(E);
				}
				Check("Render without UMS sets NoContext", LE == UiRenderError::NoContext);
				if (SR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, SR);
				ZeroElementFunction(EmptyElement, GetEleOrder(D, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(D, 1));
				ReleaseElementFunction(EmptyElement, D);
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
				ReleaseElementFunction(EmptyElement, Root);
				QaUiRenderSetUms((void*)&StubUms);
			}

			// ---- 状态槽数 ----
			{
				Element SR;
				ZeroElementFunction(EmptyElement, SR);
				UiRenderStatusFunction(EmptyElement, SR);
				Check("Status slot count",
					GetEleOrderSize(SR) == UiStatus_Order::US_OrderNumber);
				if (SR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, SR);
			}

			// ---- 布局：w 属性必须真的传到 ImGuiSetNextSize ----
			// 只断言「没崩」是不够的：属性没被读到时渲染照样成功，
			// 只是界面全用 ImGui 默认尺寸——那正是「看着有界面但没排版」。
			{
				Element Root;
				Node(Root, 0, "root", "R");
				Element PL;
				Node(PL, 1, "side", "侧栏");
				{
					// Attrs 追加 side=280
					Element& At = GetEleOrder(PL, 3);
					Element Pair, U2;
					NewUIntElementFunction(EmptyElement, U2);
					GetUIntElement(U2) = 1;
					UIntNewElementOrderFunction(U2, At);
					ReleaseElementFunction(EmptyElement, U2);
					NewUIntElementFunction(EmptyElement, U2);
					GetUIntElement(U2) = 2;
					UIntNewElementOrderFunction(U2, Pair);
					ReleaseElementFunction(EmptyElement, U2);
					auto PutS2 = [](Element& E, const char* S) {
						Element T;
						NewUIntElementFunction(EmptyElement, T);
						GetUIntElement(T) = (unsigned int)strlen(S) + 1;
						ResizeElementFunction(T, E);
						ReleaseElementFunction(EmptyElement, T);
						memcpy_s(E.KeySpace, E.Size, S, strlen(S) + 1);
					};
					PutS2(GetEleOrder(Pair, 0), "w");
					PutS2(GetEleOrder(Pair, 1), "280");
					GetEleOrder(At, 0) &= Pair;
				}
				Append(Root, PL);

				Calls().clear();
				Element D, R;
				Element U;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = 2;
				UIntNewElementOrderFunction(U, D);
				ReleaseElementFunction(EmptyElement, U);
				{
					Element H;
					NewUIntElementFunction(EmptyElement, H);
					GetUIntElement(H) = 3;
					GetEleOrder(D, 0) &= H;
				}
				GetEleOrder(D, 1) |= Root;
				ZeroElementFunction(EmptyElement, R);
				UiRenderTreeFunction(D, R);

				bool SawSize = false;
				for (const auto& C : Calls()) if (C == "ImGuiSetNextSize") SawSize = true;
				Check("Panel w attr reaches ImGuiSetNextSize", SawSize);

				ZeroElementFunction(EmptyElement, GetEleOrder(D, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(D, 1));
				ReleaseElementFunction(EmptyElement, D);
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
				ReleaseElementFunction(EmptyElement, Root);
			}

			printf("UiRenderSelfTest: %s (%d fail)\n",
				Fail == 0 ? "PASS" : "FAIL", Fail);
			fflush(stdout);
			GetBoolElement(Range) = (Fail == 0);
			return Fail == 0;
		}

		Map UiRenderSelfTest(&NullElementSet, &NullElementSet, UiRenderSelfTestFunction);
	}
}