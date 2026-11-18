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

			// ---- 表格数据 → 表格树（交互闭环的数据绑定层）----
			{
				Element D, R;
				Element U;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = 2;
				UIntNewElementOrderFunction(U, D);
				ReleaseElementFunction(EmptyElement, U);
				{
					Element N;
					NewUIntElementFunction(EmptyElement, N);
					GetUIntElement(N) = 7;
					ResizeElementFunction(N, GetEleOrder(D, 0));
					ReleaseElementFunction(EmptyElement, N);
					memcpy_s(GetEleOrder(D, 0).KeySpace, GetEleOrder(D, 0).Size, "kblist", 7);
				}
				std::string Dsv = "id" + std::string(1,(char)9) + "name" + std::string(1,(char)9) + "objects" + std::string(1,(char)10);
				Dsv += "65595" + std::string(1,(char)9) + "自举构建知识库" + std::string(1,(char)9) + "289" + std::string(1,(char)10);
				Dsv += "65623" + std::string(1,(char)9) + "服务知识库" + std::string(1,(char)9) + "165" + std::string(1,(char)10);
				{
					Element N;
					NewUIntElementFunction(EmptyElement, N);
					GetUIntElement(N) = (unsigned int)Dsv.size() + 1;
					ResizeElementFunction(N, GetEleOrder(D, 1));
					ReleaseElementFunction(EmptyElement, N);
					memcpy_s(GetEleOrder(D, 1).KeySpace, GetEleOrder(D, 1).Size,
						Dsv.c_str(), Dsv.size() + 1);
				}
				ZeroElementFunction(EmptyElement, R);
				UiFrameFromTableFunction(D, R);
				unsigned int Kind0 = 0;
				unsigned int Kids = 0;
				std::string TblId, Cols;
				if (R.KeySpace != nullptr) {
					Element& K = GetEleOrder(R, UiNode_Order::UN_Kind);
					if (K.KeySpace && K.Size >= 4) Kind0 = GetUIntElement(K);
					Element& I = GetEleOrder(R, UiNode_Order::UN_Id);
					if (I.KeySpace && I.Size > 0) TblId.assign(I.KeySpace, I.Size - 1);
					Kids = (unsigned int)GetEleOrderSize(
						GetEleOrder(R, UiNode_Order::UN_Children));
					Element& At = GetEleOrder(R, UiNode_Order::UN_Attrs);
					for (unsigned int I2 = 0; I2 < GetEleOrderSize(At); I2++) {
						Element& P = GetEleOrder(At, I2);
						Element& PK = GetEleOrder(P, UiAttr_Order::UA_Key);
						Element& PV = GetEleOrder(P, UiAttr_Order::UA_Value);
						if (PK.KeySpace && PK.Size > 0 &&
							std::string(PK.KeySpace, PK.Size - 1) == "cols" &&
							PV.KeySpace && PV.Size > 0)
							Cols.assign(PV.KeySpace, PV.Size - 1);
					}
				}
				Check("FromTable builds a Table node", Kind0 == UiKind::Table);
				Check("FromTable keeps table name", TblId == "kblist");
				Check("FromTable sets cols=3", Cols == "3");
				Check("FromTable makes one row per line", Kids == 3);
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);

				// 域不足时必须明确失败，不静默产出空树
				Element D2, R2;
				ZeroElementFunction(EmptyElement, D2);
				ZeroElementFunction(EmptyElement, R2);
				UiFrameFromTableFunction(D2, R2);
				// 可点击列：数据行命中列变 Button 并带 cmd，表头恒为 Text
				{
					Element D3, R3;
					Element U;
					NewUIntElementFunction(EmptyElement, U);
					GetUIntElement(U) = 3;
					UIntNewElementOrderFunction(U, D3);
					ReleaseElementFunction(EmptyElement, U);
					auto PutS3 = [](Element& E, const std::string& S) {
						ZeroElementFunction(EmptyElement, E);
						Element T;
						NewUIntElementFunction(EmptyElement, T);
						GetUIntElement(T) = (unsigned int)S.size() + 1;
						ResizeElementFunction(T, E);
						ReleaseElementFunction(EmptyElement, T);
						memcpy_s(E.KeySpace, E.Size, S.c_str(), S.size() + 1);
					};
					PutS3(GetEleOrder(D3, 0), "kb");
					PutS3(GetEleOrder(D3, 1), Dsv);
					PutS3(GetEleOrder(D3, 2), "name:kb.open:");
					ZeroElementFunction(EmptyElement, R3);
					UiFrameFromTableFunction(D3, R3);

					// Rows[0]=表头，Rows[1]=首数据行；列序 id,name,objects → name 是 1
					auto KindAt = [](Element& Row, unsigned int Col) -> unsigned int {
						Element& Cel = GetEleOrder(
							GetEleOrder(Row, UiNode_Order::UN_Children), Col);
						Element& K = GetEleOrder(Cel, UiNode_Order::UN_Kind);
						return (K.KeySpace && K.Size >= 4) ? GetUIntElement(K) : UINT_MAX;
					};
					unsigned int HeadKind = UINT_MAX, DataKind = UINT_MAX, ObjKind = UINT_MAX;
					std::string Cmd;
					if (R3.KeySpace != nullptr) {
						Element& Ch = GetEleOrder(R3, UiNode_Order::UN_Children);
						if (GetEleOrderSize(Ch) >= 2) {
							Element& HeadRow = GetEleOrder(Ch, 0);
							Element& DataRow = GetEleOrder(Ch, 1);
							HeadKind = KindAt(HeadRow, 1);
							DataKind = KindAt(DataRow, 1);
							ObjKind = KindAt(DataRow, 2);   // objects 列不应变按钮
							Element& Cel = GetEleOrder(
								GetEleOrder(DataRow, UiNode_Order::UN_Children), 1);
							Element& At = GetEleOrder(Cel, UiNode_Order::UN_Attrs);
							for (unsigned int A = 0; A < GetEleOrderSize(At); A++) {
								Element& P = GetEleOrder(At, A);
								Element& PK = GetEleOrder(P, UiAttr_Order::UA_Key);
								Element& PV = GetEleOrder(P, UiAttr_Order::UA_Value);
								if (PK.KeySpace && PK.Size > 0 &&
									std::string(PK.KeySpace, PK.Size - 1) == "cmd" &&
									PV.KeySpace && PV.Size > 0)
									Cmd.assign(PV.KeySpace, PV.Size - 1);
							}
						}
					}
					Check("Link col: header stays Text", HeadKind == UiKind::Text);
					Check("Link col: data cell becomes Button", DataKind == UiKind::Button);
					Check("Link col: other cols stay Text", ObjKind == UiKind::Text);
					Check("Link col: cmd carries prefix+value",
						Cmd == "引擎库" || Cmd == "kb.open:自举构建知识库");

					// 声明了不存在的列：不崩、不静默变按钮
					Element D4, R4;
					Element U2;
					NewUIntElementFunction(EmptyElement, U2);
					GetUIntElement(U2) = 3;
					UIntNewElementOrderFunction(U2, D4);
					ReleaseElementFunction(EmptyElement, U2);
					PutS3(GetEleOrder(D4, 0), "kb");
					PutS3(GetEleOrder(D4, 1), Dsv);
					PutS3(GetEleOrder(D4, 2), "nosuchcol:x:");
					ZeroElementFunction(EmptyElement, R4);
					UiFrameFromTableFunction(D4, R4);
					unsigned int BadKind = UINT_MAX;
					if (R4.KeySpace != nullptr) {
						Element& Ch = GetEleOrder(R4, UiNode_Order::UN_Children);
						if (GetEleOrderSize(Ch) >= 2) BadKind = KindAt(GetEleOrder(Ch, 1), 1);
					}
					Check("Link col: unknown col does not turn cells into buttons",
						BadKind == UiKind::Text);
					if (R4.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R4);
					ZeroElementFunction(EmptyElement, GetEleOrder(D4, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(D4, 1));
					ZeroElementFunction(EmptyElement, GetEleOrder(D4, 2));
					ReleaseElementFunction(EmptyElement, D4);
					if (R3.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R3);
					ZeroElementFunction(EmptyElement, GetEleOrder(D3, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(D3, 1));
					ZeroElementFunction(EmptyElement, GetEleOrder(D3, 2));
					ReleaseElementFunction(EmptyElement, D3);
				}

				Check("FromTable rejects empty domain", R2.KeySpace == nullptr);
				if (R2.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R2);
				ReleaseElementFunction(EmptyElement, D2);

				ZeroElementFunction(EmptyElement, GetEleOrder(D, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(D, 1));
				ReleaseElementFunction(EmptyElement, D);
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