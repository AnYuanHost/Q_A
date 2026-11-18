#include"All_UiFrame_Base.h"

#include"E_S_M/h.cpp/All_E_S_M.h"

#include<cstdio>
#include<cstring>
#include<string>

namespace Q_A {
	namespace Code_Test {

		bool UiFrameSelfTestFunction(Element& Domain, Element& Range)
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

			// ---- 版本 ----
			{
				Element R;
				ZeroElementFunction(EmptyElement, R);
				UiFrameVersionFunction(EmptyElement, R);
				bool Ok = R.KeySpace != nullptr && R.Size > 1 &&
					strncmp(R.KeySpace, "ui-frame/", 9) == 0;
				Check("Version returns ui-frame/ prefix", Ok);
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			}

			// ---- IDE 框架 ----
			Element Ide;
			ZeroElementFunction(EmptyElement, Ide);
			UiFrameIdeFunction(EmptyElement, Ide);
			Check("Ide returns non-empty tree", Ide.KeySpace != nullptr);

			// 校验
			{
				Element D, R;
				Element U;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = 1;
				UIntNewElementOrderFunction(U, D);
				ReleaseElementFunction(EmptyElement, U);
				GetEleOrder(D, 0) |= Ide;
				ZeroElementFunction(EmptyElement, R);
				UiFrameValidateFunction(D, R);
				bool Ok = false;
				unsigned int Nodes = 0;
				if (R.KeySpace != nullptr && GetEleOrderSize(R) >= 2) {
					Element& B = GetEleOrder(R, 0);
					Ok = (B.KeySpace != nullptr && B.Size > 0 && GetBoolElement(B));
					Element& N = GetEleOrder(R, 1);
					if (N.KeySpace != nullptr && N.Size >= sizeof(unsigned int))
						Nodes = GetUIntElement(N);
				}
				Check("Ide validates clean", Ok);
				Check("Ide has >= 15 nodes", Nodes >= 15);
				if (!Ok && R.KeySpace != nullptr && GetEleOrderSize(R) >= 3) {
					Element& Errs = GetEleOrder(R, 2);
					unsigned int EN = (Errs.KeySpace != nullptr &&
						Errs.Size % sizeof(Element) == 0) ? GetEleOrderSize(Errs) : 0;
					for (unsigned int I = 0; I < EN && I < 5; I++) {
						Element& E = GetEleOrder(Errs, I);
						if (E.KeySpace != nullptr && E.Size > 0)
							printf("       err: %.*s\n", (int)(E.Size - 1), E.KeySpace);
					}
				}
				ZeroElementFunction(EmptyElement, GetEleOrder(D, 0));
				ReleaseElementFunction(EmptyElement, D);
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			}

			// ---- 展平 ----
			{
				Element D, R;
				Element U;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = 1;
				UIntNewElementOrderFunction(U, D);
				ReleaseElementFunction(EmptyElement, U);
				GetEleOrder(D, 0) |= Ide;
				ZeroElementFunction(EmptyElement, R);
				UiFrameFlattenFunction(D, R);
				unsigned int N = GetEleOrderSize(R);
				Check("Flatten returns >= 15 items", N >= 15);
				// 首项应为根 ide
				std::string Id0;
				if (N >= 1) {
					Element& It = GetEleOrder(R, 0);
					Element& IE = GetEleOrder(It, 1);
					if (IE.KeySpace != nullptr && IE.Size > 0)
						Id0.assign(IE.KeySpace, IE.Size - 1);
				}
				Check("Flatten first id is ide", Id0 == "ide");
				ZeroElementFunction(EmptyElement, GetEleOrder(D, 0));
				ReleaseElementFunction(EmptyElement, D);
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			}

			// ---- 按 Id 查找 ----
			{
				Element D, R;
				Element U;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = 2;
				UIntNewElementOrderFunction(U, D);
				ReleaseElementFunction(EmptyElement, U);
				GetEleOrder(D, 0) |= Ide;
				// 找 tree.kbase
				{
					const char* Want = "tree.kbase";
					unsigned int Len = (unsigned int)strlen(Want) + 1;
					Element T, N;
					NewUIntElementFunction(EmptyElement, T);
					GetUIntElement(T) = Len;
					ResizeElementFunction(T, N);
					ReleaseElementFunction(EmptyElement, T);
					memcpy_s(N.KeySpace, N.Size, Want, Len);
					GetEleOrder(D, 1) &= N;
				}
				ZeroElementFunction(EmptyElement, R);
				UiFrameFindFunction(D, R);
				bool Found = false;
				if (R.KeySpace != nullptr && GetEleOrderSize(R) >= 1) {
					Element& B = GetEleOrder(R, 0);
					Found = (B.KeySpace != nullptr && B.Size > 0 && GetBoolElement(B));
				}
				Check("Find locates tree.kbase", Found);
				// 未命中
				{
					ZeroElementFunction(EmptyElement, GetEleOrder(D, 1));
					const char* Want = "no.such.node";
					unsigned int Len = (unsigned int)strlen(Want) + 1;
					Element T, N;
					NewUIntElementFunction(EmptyElement, T);
					GetUIntElement(T) = Len;
					ResizeElementFunction(T, N);
					ReleaseElementFunction(EmptyElement, T);
					memcpy_s(N.KeySpace, N.Size, Want, Len);
					GetEleOrder(D, 1) &= N;
					Element R2;
					ZeroElementFunction(EmptyElement, R2);
					UiFrameFindFunction(D, R2);
					bool F2 = true;
					if (R2.KeySpace != nullptr && GetEleOrderSize(R2) >= 1) {
						Element& B = GetEleOrder(R2, 0);
						F2 = (B.KeySpace != nullptr && B.Size > 0 && GetBoolElement(B));
					}
					Check("Find misses unknown id", !F2);
					ZeroElementFunction(EmptyElement, GetEleOrder(D, 1));
					if (R2.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R2);
				}
				ZeroElementFunction(EmptyElement, GetEleOrder(D, 0));
				ReleaseElementFunction(EmptyElement, D);
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			}

			// ---- DSL ----
			{
				const char* Spec =
					"panel explorer 资源管理器 w=280\n"
					"  tree kbase 知识库\n"
					"    text hint 共 57 个库 color=muted\n"
					"    button reload 刷新 cmd=kb.reload\n"
					"text status 就绪\n";
				Element D, R, N;
				Element U;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = 1;
				UIntNewElementOrderFunction(U, D);
				ReleaseElementFunction(EmptyElement, U);
				{
					unsigned int Len = (unsigned int)strlen(Spec) + 1;
					Element T;
					NewUIntElementFunction(EmptyElement, T);
					GetUIntElement(T) = Len;
					ResizeElementFunction(T, N);
					ReleaseElementFunction(EmptyElement, T);
					memcpy_s(N.KeySpace, N.Size, Spec, Len);
				}
				// **必须 &= 移交**：用 |= 只是视图，随后 ReleaseElementFunction(N)
				// 会把 D[0] 指向的缓冲真释放掉 → 悬垂（实测 segfault）。
				GetEleOrder(D, 0) &= N;
				ZeroElementFunction(EmptyElement, R);
				UiFrameFromSpecFunction(D, R);
				bool Tree = R.KeySpace != nullptr;
				Check("FromSpec builds a tree", Tree);

				if (Tree) {
					// 展平看条数与层级
					Element FD, FR;
					Element FU;
					NewUIntElementFunction(EmptyElement, FU);
					GetUIntElement(FU) = 1;
					UIntNewElementOrderFunction(FU, FD);
					ReleaseElementFunction(EmptyElement, FU);
					GetEleOrder(FD, 0) |= R;
					ZeroElementFunction(EmptyElement, FR);
					UiFrameFlattenFunction(FD, FR);
					unsigned int FN = GetEleOrderSize(FR);
					// 根 + panel + tree + 2 子 + text = 6
					Check("DSL flattens to 6 nodes", FN == 6);
					// 第 2 项应是 panel explorer
					std::string Id1;
					if (FN >= 2) {
						Element& It = GetEleOrder(FR, 1);
						Element& IE = GetEleOrder(It, 1);
						if (IE.KeySpace != nullptr && IE.Size > 0)
							Id1.assign(IE.KeySpace, IE.Size - 1);
					}
					Check("DSL second node is explorer", Id1 == "explorer");

					// 校验
					Element VD, VR;
					Element VU;
					NewUIntElementFunction(EmptyElement, VU);
					GetUIntElement(VU) = 1;
					UIntNewElementOrderFunction(VU, VD);
					ReleaseElementFunction(EmptyElement, VU);
					GetEleOrder(VD, 0) |= R;
					ZeroElementFunction(EmptyElement, VR);
					UiFrameValidateFunction(VD, VR);
					bool VOk = false;
					if (VR.KeySpace != nullptr && GetEleOrderSize(VR) >= 1) {
						Element& B = GetEleOrder(VR, 0);
						VOk = (B.KeySpace != nullptr && B.Size > 0 && GetBoolElement(B));
					}
					Check("DSL tree validates clean", VOk);
					ZeroElementFunction(EmptyElement, GetEleOrder(VD, 0));
					ReleaseElementFunction(EmptyElement, VD);
					if (VR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, VR);
					ZeroElementFunction(EmptyElement, GetEleOrder(FD, 0));
					ReleaseElementFunction(EmptyElement, FD);
					if (FR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, FR);
				}
				ZeroElementFunction(EmptyElement, GetEleOrder(D, 0));
				ReleaseElementFunction(EmptyElement, D);
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			}

			// ---- 无域时的明确失败（不静默）----
			{
				Element D, R;
				ZeroElementFunction(EmptyElement, D);
				ZeroElementFunction(EmptyElement, R);
				UiFrameFromSpecFunction(D, R);
				Check("FromSpec rejects empty domain", R.KeySpace == nullptr);
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			}

			ReleaseElementFunction(EmptyElement, Ide);

			printf("UiFrameSelfTest: %s (%d fail)\n",
				Fail == 0 ? "PASS" : "FAIL", Fail);
			fflush(stdout);
			GetBoolElement(Range) = (Fail == 0);
			return Fail == 0;
		}

		Map UiFrameSelfTest(&NullElementSet, &NullElementSet, UiFrameSelfTestFunction);
	}
}