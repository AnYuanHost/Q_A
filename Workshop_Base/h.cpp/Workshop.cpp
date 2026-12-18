#include"Workshop.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"ESM_Manage/h.cpp/EES_Base.h"
#include"ESM_Manage/h.cpp/SubEES_SuperIndex.h"
#include"Intentionality/h.cpp/Intentionality.h"
#include"Intentionality/h.cpp/Intentionality_Manager.h"
#include"I_O/h.cpp/All_I_O.h"
#include"Language/h.cpp/All_Language.h"
#include"Solution/h.cpp/All_Solution.h"

#include<Windows.h>
#include<cstdio>
#include<cstring>
#include<map>
#include<mutex>
#include<deque>
#include<fstream>
#include <excpt.h>
#include<string>

namespace Q_A {

	namespace WsDetail {
		using namespace IntentionalitySuperIndexManager_Struct;

		// ===== 宿主能力表（Ops 序，域末传入的 Map 元素序）=====
		// 触碰宿主元素的操作一律经宿主 Map 执行——分配/释放须与宿主同 CRT 堆。
		constexpr unsigned int WSOP_READ    = 0;
		constexpr unsigned int WSOP_LOGIN   = 1;
		constexpr unsigned int WSOP_PUT     = 2;
		constexpr unsigned int WSOP_GET     = 3;
		constexpr unsigned int WSOP_LOGOUT  = 4;
		constexpr unsigned int WSOP_NEWOBJ  = 5;
		constexpr unsigned int WSOP_RELOBJ  = 6;
		constexpr unsigned int WSOP_ADD     = 7;
		constexpr unsigned int WSOP_PUTMAT  = 8;
		constexpr unsigned int WSOP_COPY    = 9;
#define WSOP(Ops_, Idx_) GetMapElement(GetEleOrder(Ops_, Idx_))

		// ===== 每语境 ISM 缓存 =====
		// 物化一次、跨 Map 调用复用；WorkshopPersist 序列化写回对象。
		// 缓存项是自有元素（视图已全部物化为深拷贝），ctx 卸载/还原时经
		// WorkshopISMDrop 显式作废。
		struct WsLib {
			unsigned int Offset;
			Element Manager;
		};
		std::map<unsigned int, WsLib> gWsLibs;

		void WsBool(bool V, Element& Out)
		{
			NewBoolElementFunction(EmptyElement, Out);
			GetBoolElement(Out) = V;
		}

		bool WsEqual(Element& A, Element& B)
		{
			Element Pair, B_;
			NewOrderedPairFunction(EmptyElement, Pair);
			NewBoolElementFunction(EmptyElement, B_);
			GetEleOrder(Pair, 0) |= A;
			GetEleOrder(Pair, 1) |= B;
			ElementEqualFunction(Pair, B_);
			bool R = GetBoolElement(B_);
			ReleaseElementFunction(EmptyElement, Pair);
			ReleaseElementFunction(EmptyElement, B_);
			return R;
		}

		bool WsCtxUInt(Element& CtxSI, unsigned int& Out)
		{
			if (!SuperIndexSetTest(CtxSI, SuperIndexSet)) {
				return false;
			}
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			SuperIndexToUIntFunction(CtxSI, U);
			Out = GetUIntElement(U);
			ReleaseElementFunction(EmptyElement, U);
			return true;
		}

		// 物化本库 ISM：语境读 ISIMI 对象 → CannedData → InformationToISM，
		// 再逐页读页对象 CannedData → InformationToEmptyOrder 装填页序。
		// 移植自 Fast_CMD CoreKRSReadKRSManager，域改为显式 {CtxSI, Offset, EES}。
		bool WsReadManager(Element& CtxSI, unsigned int Offset, Element& EES, Element& Ops, Element& Manager)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);

			Element ObjectSuperIndex;
			GetUIntElement(UIntElement) = Offset + WorkshopIntentionalitySuperIndex::ISIMI;
			UIntToSuperIndexFunction(UIntElement, ObjectSuperIndex);

			Element ManagerInfoObject;
			GetEleOrder(ParaOrder, 0) |= CtxSI;
			GetEleOrder(ParaOrder, 1) |= ObjectSuperIndex;
			GetEleOrder(ParaOrder, 2) |= EES;
			WSOP(Ops, WSOP_READ).MapActive(ParaOrder, ManagerInfoObject);
			if (NullElementSetTest(ManagerInfoObject, NullElementSet)) {
				ReleaseElementFunction(EmptyElement, ParaOrder);
				ReleaseElementFunction(EmptyElement, ObjectSuperIndex);
				ReleaseElementFunction(EmptyElement, UIntElement);
				return false;
			}

			Element CannedSuperIndex;
			GetUIntElement(UIntElement) = Offset + WorkshopIntentionalitySuperIndex::CannedData;
			UIntToSuperIndexFunction(UIntElement, CannedSuperIndex);

			GetEleOrder(ParaOrder, 0) |= CannedSuperIndex;
			GetEleOrder(ParaOrder, 1) |= ManagerInfoObject;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);
			if (GetUIntElement(UIntElement) == UINT_MAX) {
				// 旧版对象无 CannedData 序偶——物化失败早退，
				// 防止 Read 越界读垃圾流进入 ISM 解析死循环。
				ReleaseElementFunction(EmptyElement, ParaOrder);
				ReleaseElementFunction(EmptyElement, ObjectSuperIndex);
				ReleaseElementFunction(EmptyElement, CannedSuperIndex);
				ReleaseElementFunction(EmptyElement, UIntElement);
				ZeroElementFunction(EmptyElement, ManagerInfoObject);
				return false;
			}

			Element ManagerInformation;
			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) |= ManagerInfoObject;
			ReadIntentionalityObjectFunction(ParaOrder, ManagerInformation);

			NewIntentionalitySuperIndexManagerFunction(EmptyElement, Manager);
			InformationToIntentionalitySuperIndexManagerFunction(ManagerInformation, Manager);

			Element PageObject;
			Element PageInformation;
			Element PageElement;
			for (unsigned int midI = 0;
				midI < GetUIntElement(GetEleOrder(Manager, ISIManager_PageNumber)); midI++) {
				GetEleOrder(ParaOrder, 0) |= CtxSI;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(GetEleOrder(
					GetEleOrder(Manager, ISIManager_PageOrder), midI), ISIMPage_SuperIndex);
				GetEleOrder(ParaOrder, 2) |= EES;
				WSOP(Ops, WSOP_READ).MapActive(ParaOrder, PageObject);

				GetEleOrder(ParaOrder, 0) |= CannedSuperIndex;
				GetEleOrder(ParaOrder, 1) |= PageObject;
				SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

				GetEleOrder(ParaOrder, 0) |= UIntElement;
				GetEleOrder(ParaOrder, 1) |= PageObject;
				ReadIntentionalityObjectFunction(ParaOrder, PageInformation);

				NewIntentionalityEmptyOrderFunction(EmptyElement, PageElement);
				InformationToIntentionalityEmptyOrderFunction(PageInformation, PageElement);
				GetEleOrder(GetEleOrder(GetEleOrder(Manager, ISIManager_PageOrder), midI),
					ISIMPage_Page) &= PageElement;

				ZeroElementFunction(EmptyElement, PageObject);
				ZeroElementFunction(EmptyElement, PageInformation);
			}

			IntentionalitySuperIndexManagerUpdateParameterFunction(EmptyElement, Manager);

			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, ObjectSuperIndex);
			ReleaseElementFunction(EmptyElement, CannedSuperIndex);
			ReleaseElementFunction(EmptyElement, UIntElement);
			ZeroElementFunction(EmptyElement, ManagerInfoObject);
			ZeroElementFunction(EmptyElement, ManagerInformation);
			return true;
		}

		// 缓存取 ISM；未缓存则物化。失败返回空元素引用（调用方先判 Null）。
		Element& WsManager(Element& CtxSI, unsigned int Offset, Element& EES, Element& Ops)
		{
			unsigned int Ctx = 0;
			WsCtxUInt(CtxSI, Ctx);
			auto It = gWsLibs.find(Ctx);
			if (It == gWsLibs.end()) {
				WsLib Lib;
				Lib.Offset = Offset;
				ZeroElementFunction(EmptyElement, Lib.Manager);
				if (!WsReadManager(CtxSI, Offset, EES, Ops, Lib.Manager)) {
					static Element NullManager;
					return NullManager;
				}
				It = gWsLibs.emplace(Ctx, std::move(Lib)).first;
			}
			return It->second.Manager;
		}

		bool WsISMDrop(Element& CtxSI)
		{
			unsigned int Ctx = 0;
			WsCtxUInt(CtxSI, Ctx);
			auto It = gWsLibs.find(Ctx);
			if (It == gWsLibs.end()) {
				return false;
			}
			ReleaseIntentionalitySuperIndexManagerFunction(EmptyElement, It->second.Manager);
			gWsLibs.erase(It);
			return true;
		}

		// ===== ISM 登录/注销（移植 IntentionalityCMD 递归原语）=====
		// 差异：IntentionalityManager/CoreKRSSuperIndex/EES 由 8Bit 引用
		// 改为显式参数；递归互相调用保持同构。

		bool WsISMLogin(Element& ISM, Element& CtxSI, Element& EES, Element& Ops, Element& Range);
		void WsISMLogout(Element& SI, Element& ISM, Element& CtxSI, Element& EES, Element& Ops);

		bool WsISMLogin(Element& ISM, Element& CtxSI, Element& EES, Element& Ops, Element& Range)
		{
			using namespace IntentionalitySuperIndexManagerLoginFeature;
			using namespace IntentionalitySuperIndex_1_2_MergeFeature;

			Element LogoutState;
			NewBoolElementFunction(EmptyElement, LogoutState);
			Element LogoutSuperIndex;

			{
				Element UIntElement;
				NewUIntElementFunction(EmptyElement, UIntElement);
				Element ParaOrder;
				GetUIntElement(UIntElement) = 3;
				UIntNewElementOrderFunction(UIntElement, ParaOrder);

				Element PageIndex;
				NewUIntElementFunction(EmptyElement, PageIndex);

			IntentionalitySuperIndexManagerWeightedScreenFunction(ISM, PageIndex);


				Element ActivePage;
				ActivePage |= GetEleOrder(GetEleOrder(GetEleOrder(ISM, ISIManager_PageOrder), GetUIntElement(PageIndex)), ISIMPage_Page);

				unsigned int WsBaseSeg = 0;
				{
					Element SegUInt;
					NewUIntElementFunction(EmptyElement, SegUInt);
					SuperIndexToUIntFunction(GetEleOrder(GetEleOrder(GetEleOrder(ISM, ISIManager_PageOrder),
						GetUIntElement(PageIndex)), ISIMPage_SuperIndex), SegUInt);
					WsBaseSeg = GetUIntElement(SegUInt) & 0xFFFF0000u;
					ReleaseElementFunction(EmptyElement, SegUInt);
				}

				Element PageInsideIndex;
				NewUIntElementFunction(EmptyElement, PageInsideIndex);

			IntentionalityEmptyOrderWeightedScreenFunction(ActivePage, PageInsideIndex);


				Element LoginFeature;

				GetEleOrder(ParaOrder, 0) |= ISM;
				GetEleOrder(ParaOrder, 1) |= PageIndex;
				GetEleOrder(ParaOrder, 2) |= PageInsideIndex;

			NewIntentionalitySuperIndexManagerLoginFeatureFunction(ParaOrder, LoginFeature);


				if (GetBoolElement(GetEleOrder(LoginFeature, ISIMLF_MergeOrder)) == false) {
					Element NewSuperIndex;

					if (!GetBoolElement(GetEleOrder(LoginFeature, ISIMLF_PageEnd)) &&
						GetBoolElement(GetEleOrder(LoginFeature, ISIMLF_End))) {
						SuperIndexSuccessFunction(GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)), NewSuperIndex);

						CopyElementFunction(NewSuperIndex, Range);

						ReleaseElementFunction(EmptyElement, GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)));

						Element NextPage;
						NextPage |= GetEleOrder(GetEleOrder(GetEleOrder(ISM, ISIManager_PageOrder), GetUIntElement(PageIndex) + 1), ISIMPage_Page);

						ReleaseElementFunction(EmptyElement, GetEleOrder(NextPage, 1));
						CopyElementFunction(NewSuperIndex, GetEleOrder(NextPage, 1));

						GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)) &= NewSuperIndex;

						ZeroElementFunction(EmptyElement, NextPage);
					}
					else {
						if (GetUIntElement(PageInsideIndex) % 2 == 0) {
							// 起始边恰在段基址（含 0 基址）时前驱跨界出段——直接回退同区间末端后继分配，禁止对 0 取前驱。
							Element CurUInt;
							NewUIntElementFunction(EmptyElement, CurUInt);
							SuperIndexToUIntFunction(GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)), CurUInt);
							bool AtSegStart = (GetUIntElement(CurUInt) == WsBaseSeg);
							ReleaseElementFunction(EmptyElement, CurUInt);

							bool CrossSeg = AtSegStart;
							if (!AtSegStart) {
								SuperIndexPrecursorFunction(GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)), NewSuperIndex);
								Element SegUInt;
								NewUIntElementFunction(EmptyElement, SegUInt);
								SuperIndexToUIntFunction(NewSuperIndex, SegUInt);
								CrossSeg = (GetUIntElement(SegUInt) & 0xFFFF0000u) != WsBaseSeg;
								ReleaseElementFunction(EmptyElement, SegUInt);
							}

							if (CrossSeg) {
								if (!AtSegStart) ReleaseElementFunction(EmptyElement, NewSuperIndex);
								SuperIndexSuccessFunction(GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex) + 1), NewSuperIndex);

								CopyElementFunction(NewSuperIndex, Range);

								ReleaseElementFunction(EmptyElement, GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex) + 1));
								GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex) + 1) &= NewSuperIndex;
							}
							else {
								CopyElementFunction(NewSuperIndex, Range);

								ReleaseElementFunction(EmptyElement, GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)));
								GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)) &= NewSuperIndex;
							}
						}
						else {
							SuperIndexSuccessFunction(GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)), NewSuperIndex);

							// 末端边恰在段顶时后继跨界出段——回退同区间起始前驱分配。
							Element SegUInt;
							NewUIntElementFunction(EmptyElement, SegUInt);
							SuperIndexToUIntFunction(NewSuperIndex, SegUInt);
							bool CrossSeg = (GetUIntElement(SegUInt) & 0xFFFF0000u) != WsBaseSeg;
							ReleaseElementFunction(EmptyElement, SegUInt);

							if (CrossSeg) {
								ReleaseElementFunction(EmptyElement, NewSuperIndex);
								SuperIndexPrecursorFunction(GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex) - 1), NewSuperIndex);

								CopyElementFunction(NewSuperIndex, Range);

								ReleaseElementFunction(EmptyElement, GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex) - 1));
								GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex) - 1) &= NewSuperIndex;
							}
							else {
								CopyElementFunction(NewSuperIndex, Range);

								ReleaseElementFunction(EmptyElement, GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)));
								GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)) &= NewSuperIndex;
							}
						}
					}
				}
				else {
					if (GetUIntElement(PageInsideIndex) % 2 == 0) {
						SuperIndexPrecursorFunction(GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)), Range);
					}
					else {
						SuperIndexSuccessFunction(GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex)), Range);
					}

					// 合并分支同样防跨界：输出 SI 出段时回退为同区间对侧端点。
					{
						Element SegUInt, AltSI;
						NewUIntElementFunction(EmptyElement, SegUInt);
						SuperIndexToUIntFunction(Range, SegUInt);
						if ((GetUIntElement(SegUInt) & 0xFFFF0000u) != WsBaseSeg) {
							if (GetUIntElement(PageInsideIndex) % 2 == 0) {
								ReleaseElementFunction(EmptyElement, Range);
								SuperIndexSuccessFunction(GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex) + 1), Range);
							}
							else {
								ReleaseElementFunction(EmptyElement, Range);
								SuperIndexPrecursorFunction(GetEleOrder(ActivePage, GetUIntElement(PageInsideIndex) - 1), Range);
							}
						}
						ReleaseElementFunction(EmptyElement, SegUInt);
					}

					if (GetBoolElement(GetEleOrder(LoginFeature, ISIMLF_First))) {
						GetUIntElement(PageIndex)--;

						IntentionalitySuperIndexManagerMergeOrderFunction(PageIndex, ISM);
					}
					else if (GetBoolElement(GetEleOrder(LoginFeature, ISIMLF_End))) {
						IntentionalitySuperIndexManagerMergeOrderFunction(PageIndex, ISM);
					}
					else {
						IntentionalityEmptyOrderMergeOrderFunction(PageInsideIndex, ActivePage);
					}

					Element _1_2_MergeOrderFeature;

					GetEleOrder(ParaOrder, 0) |= ISM;
					GetEleOrder(ParaOrder, 1) |= PageIndex;
					NewIntentionalitySuperIndex_1_2_MergeFeatureFunction(ParaOrder, _1_2_MergeOrderFeature);

					if (GetBoolElement(GetEleOrder(_1_2_MergeOrderFeature, ISIMF_Zero))) {
						CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(ISM, ISIManager_PageOrder),
							GetUIntElement(PageIndex)), ISIMPage_SuperIndex), LogoutSuperIndex);
						GetBoolElement(LogoutState) = true;

						if (GetBoolElement(GetEleOrder(_1_2_MergeOrderFeature, ISIMF_Next)) == false) {
							LogoutPageIntentionalitySuperIndexManagerFunction(PageIndex, ISM);
						}
						else {
							Element NextPage;
							NextPage |= GetEleOrder(GetEleOrder(GetEleOrder(
								ISM, ISIManager_PageOrder),
								GetUIntElement(PageIndex) + 1),
								ISIMPage_Page);

							ReleaseElementFunction(EmptyElement, GetEleOrder(NextPage, 1));

							ActivePage |= GetEleOrder(GetEleOrder(GetEleOrder(ISM, ISIManager_PageOrder), GetUIntElement(PageIndex)), ISIMPage_Page);
							CopyElementFunction(GetEleOrder(ActivePage, 0), GetEleOrder(NextPage, 1));

							ZeroElementFunction(EmptyElement, NextPage);
						}
					}
					else {
						if (GetBoolElement(GetEleOrder(_1_2_MergeOrderFeature, ISIMF_Merge))) {
							CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(ISM, ISIManager_PageOrder),
								GetUIntElement(PageIndex) + 1 - (unsigned int)GetBoolElement(GetEleOrder(_1_2_MergeOrderFeature, ISIMF_Last))), ISIMPage_SuperIndex), LogoutSuperIndex);
							GetBoolElement(LogoutState) = true;

							GetEleOrder(ParaOrder, 0) |= PageIndex;
							GetEleOrder(ParaOrder, 1) |= GetEleOrder(_1_2_MergeOrderFeature, ISIMF_Last);
							IntentionalitySuperIndexManagerMergePageFunction(ParaOrder, ISM);
						}
					}

					ReleaseIntentionalitySuperIndex_1_2_MergeFeatureFunction(EmptyElement, _1_2_MergeOrderFeature);
				}

				IntentionalitySuperIndexManagerUpdateParameterFunction(EmptyElement, ISM);

				ZeroElementFunction(EmptyElement, ActivePage);
				ReleaseIntentionalitySuperIndexManagerLoginFeatureFunction(EmptyElement, LoginFeature);

				// 分配结果注册进语境并放一空对象。
				GetEleOrder(ParaOrder, 0) |= CtxSI;
				GetEleOrder(ParaOrder, 1) |= Range;
				WSOP(Ops, WSOP_LOGIN).MapActive(ParaOrder, EES);


				Element IntentionalityObject;
				WSOP(Ops, WSOP_NEWOBJ).MapActive(EmptyElement, IntentionalityObject);

				GetEleOrder(ParaOrder, 2) &= IntentionalityObject;
				WSOP(Ops, WSOP_PUT).MapActive(ParaOrder, EES);
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 2));


				ReleaseElementFunction(EmptyElement, ParaOrder);
				ReleaseElementFunction(EmptyElement, UIntElement);
				ReleaseElementFunction(EmptyElement, PageIndex);
				ReleaseElementFunction(EmptyElement, PageInsideIndex);
			}

			if (GetBoolElement(LogoutState)) {
				WsISMLogout(LogoutSuperIndex, ISM, CtxSI, EES, Ops);
				ReleaseElementFunction(EmptyElement, LogoutSuperIndex);
			}
			ReleaseElementFunction(EmptyElement, LogoutState);
			return true;
		}

		void WsISMLogout(Element& SI, Element& ISM, Element& CtxSI, Element& EES, Element& Ops)
		{
			using namespace IntentionalitySuperIndexManagerLogoutFeature;
			using namespace IntentionalitySuperIndex_1_2_MergeFeature;

			Element LoginState;
			NewBoolElementFunction(EmptyElement, LoginState);
			Element LogoutState;
			NewBoolElementFunction(EmptyElement, LogoutState);
			Element LoginPageIndex;
			NewUIntElementFunction(EmptyElement, LoginPageIndex);

			Element OperateSuperIndex;

			{
				Element UIntElement;
				NewUIntElementFunction(EmptyElement, UIntElement);
				Element ParaOrder;
				GetUIntElement(UIntElement) = 4;
				UIntNewElementOrderFunction(UIntElement, ParaOrder);
				Element ResultPair;
				NewOrderedPairFunction(EmptyElement, ResultPair);

				Element PageIndex;
				NewUIntElementFunction(EmptyElement, PageIndex);
				Element PageInsideIndex;
				NewUIntElementFunction(EmptyElement, PageInsideIndex);

				GetEleOrder(ParaOrder, 0) |= SI;
				GetEleOrder(ParaOrder, 1) |= ISM;
				GetEleOrder(ResultPair, 0) |= PageIndex;
				GetEleOrder(ResultPair, 1) |= PageInsideIndex;
				IntentionalitySuperIndexManagerSelectFunction(ParaOrder, ResultPair);

				if (GetUIntElement(PageIndex) == UINT_MAX) {
					ReleaseElementFunction(EmptyElement, ParaOrder);
					ReleaseElementFunction(EmptyElement, ResultPair);
					ReleaseElementFunction(EmptyElement, PageIndex);
					ReleaseElementFunction(EmptyElement, PageInsideIndex);
					ReleaseElementFunction(EmptyElement, UIntElement);
					ReleaseElementFunction(EmptyElement, LoginState);
					ReleaseElementFunction(EmptyElement, LogoutState);
					ReleaseElementFunction(EmptyElement, LoginPageIndex);
					return;
				}

				Element LogoutFeature;

				GetEleOrder(ParaOrder, 0) |= SI;
				GetEleOrder(ParaOrder, 1) |= PageIndex;
				GetEleOrder(ParaOrder, 2) |= PageInsideIndex;
				GetEleOrder(ParaOrder, 3) |= ISM;
				NewIntentionalitySuperIndexManagerLogoutFeatureFunction(ParaOrder, LogoutFeature);

				Element ActivePage;
				ActivePage |= GetEleOrder(GetEleOrder(GetEleOrder(ISM, ISIManager_PageOrder), GetUIntElement(PageIndex)), ISIMPage_Page);

				if (GetBoolElement(GetEleOrder(LogoutFeature, ISIMLF_Merge))) {
					IntentionalityEmptyOrderLogoutMergeFunction(PageInsideIndex, ActivePage);

					if (GetBoolElement(GetEleOrder(LogoutFeature, ISIMLF_End))) {
						Element NextPage;
						NextPage |= GetEleOrder(GetEleOrder(ISM, ISIManager_PageOrder), GetUIntElement(PageIndex) + 1);

						ReleaseElementFunction(EmptyElement, GetEleOrder(NextPage, 1));

						CopyElementFunction(GetEleOrder(ActivePage, ((GetUIntElement(GetEleOrder(ActivePage, 0)) + 1) << 1) | 0x1),
							GetEleOrder(NextPage, 1));
					}

					Element _1_2_MergeOrderFeature;

					GetEleOrder(ParaOrder, 0) |= ISM;
					GetEleOrder(ParaOrder, 1) |= PageIndex;
					NewIntentionalitySuperIndex_1_2_MergeFeatureFunction(ParaOrder, _1_2_MergeOrderFeature);

					if (GetBoolElement(GetEleOrder(_1_2_MergeOrderFeature, ISIMF_Zero))) {
						CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(ISM, ISIManager_PageOrder),
							GetUIntElement(PageIndex)), ISIMPage_SuperIndex), OperateSuperIndex);
						GetBoolElement(LogoutState) = true;

						if (GetBoolElement(GetEleOrder(_1_2_MergeOrderFeature, ISIMF_Next)) == false) {
							LogoutPageIntentionalitySuperIndexManagerFunction(PageIndex, ISM);
						}
						else {
							Element NextPage;
							NextPage |= GetEleOrder(GetEleOrder(GetEleOrder(
								ISM, ISIManager_PageOrder),
								GetUIntElement(PageIndex) + 1),
								ISIMPage_Page);

							ReleaseElementFunction(EmptyElement, GetEleOrder(NextPage, 1));

							ActivePage |= GetEleOrder(GetEleOrder(GetEleOrder(ISM, ISIManager_PageOrder), GetUIntElement(PageIndex)), ISIMPage_Page);
							CopyElementFunction(GetEleOrder(ActivePage, 0), GetEleOrder(NextPage, 1));

							ZeroElementFunction(EmptyElement, NextPage);
						}
					}
					else {
						if (GetBoolElement(GetEleOrder(_1_2_MergeOrderFeature, ISIMF_Merge))) {
							GetEleOrder(ParaOrder, 0) |= PageIndex;
							GetEleOrder(ParaOrder, 1) |= GetEleOrder(_1_2_MergeOrderFeature, ISIMF_Last);
							IntentionalitySuperIndexManagerMergePageFunction(ParaOrder, ISM);

							CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(ISM, ISIManager_PageOrder),
								GetUIntElement(PageIndex)), ISIMPage_SuperIndex), OperateSuperIndex);
							GetBoolElement(LogoutState) = true;

							LogoutPageIntentionalitySuperIndexManagerFunction(PageIndex, ISM);
						}
					}

					ReleaseIntentionalitySuperIndex_1_2_MergeFeatureFunction(EmptyElement, _1_2_MergeOrderFeature);
				}
				else if (GetBoolElement(GetEleOrder(LogoutFeature, ISIMLF_Subsection))) {
					GetEleOrder(ParaOrder, 0) |= SI;
					GetEleOrder(ParaOrder, 1) |= PageInsideIndex;
					IntentionalityEmptyOrderSubsectionFunction(ParaOrder, ActivePage);

					Element SubsectionFeature;

					NewIntentionalityEmptyOrderSubsectionFeatureFunction(ActivePage, SubsectionFeature);

					if (GetBoolElement(SubsectionFeature)) {
						PageIntentionalitySuperIndexManagerSubsectionFunction(PageIndex, ISM);

						GetBoolElement(LoginState) = true;
						GetUIntElement(LoginPageIndex) = GetUIntElement(PageIndex) + 1;
					}

					ReleaseElementFunction(EmptyElement, SubsectionFeature);
				}
				else {
					if (GetBoolElement(GetEleOrder(LogoutFeature, ISIMLF_Side)) == true) {
						Element SuccessSuperIndex;
						SuperIndexSuccessFunction(GetEleOrder(ActivePage, (GetUIntElement(PageInsideIndex) + 1) << 1), SuccessSuperIndex);

						ReleaseElementFunction(EmptyElement, GetEleOrder(ActivePage, (GetUIntElement(PageInsideIndex) + 1) << 1));
						GetEleOrder(ActivePage, (GetUIntElement(PageInsideIndex) + 1) << 1) &= SuccessSuperIndex;
					}
					else {
						Element PrecursorSuperIndex;
						SuperIndexPrecursorFunction(GetEleOrder(ActivePage, ((GetUIntElement(PageInsideIndex) + 1) << 1) | 0x1), PrecursorSuperIndex);

						ReleaseElementFunction(EmptyElement, GetEleOrder(ActivePage, ((GetUIntElement(PageInsideIndex) + 1) << 1) | 0x1));

						if (GetBoolElement(GetEleOrder(LogoutFeature, ISIMLF_End)) && !GetBoolElement(GetEleOrder(LogoutFeature, ISIMLF_Last))) {
							Element NextPage;
							NextPage |= GetEleOrder(GetEleOrder(GetEleOrder(ISM, ISIManager_PageOrder), GetUIntElement(PageIndex) + 1), ISIMPage_Page);

							ReleaseElementFunction(EmptyElement, GetEleOrder(NextPage, 1));
							CopyElementFunction(PrecursorSuperIndex, GetEleOrder(NextPage, 1));

							ZeroElementFunction(EmptyElement, NextPage);
						}

						GetEleOrder(ActivePage, ((GetUIntElement(PageInsideIndex) + 1) << 1) | 0x1) &= PrecursorSuperIndex;
					}
				}

				ZeroElementFunction(EmptyElement, ActivePage);
				ReleaseIntentionalitySuperIndexManagerLogoutFeatureFunction(EmptyElement, LogoutFeature);

				// 语境摘出对象本体并注销 SI 键。
				Element IntentionalityObject;

				GetEleOrder(ParaOrder, 0) |= CtxSI;
				GetEleOrder(ParaOrder, 1) |= SI;
				GetEleOrder(ParaOrder, 2) |= EES;
				WSOP(Ops, WSOP_GET).MapActive(ParaOrder, IntentionalityObject);

				WSOP(Ops, WSOP_RELOBJ).MapActive(EmptyElement, IntentionalityObject);
				ZeroElementFunction(EmptyElement, IntentionalityObject);	// 外壳为宿主堆

				GetEleOrder(ParaOrder, 0) |= CtxSI;
				GetEleOrder(ParaOrder, 1) |= SI;
				WSOP(Ops, WSOP_LOGOUT).MapActive(ParaOrder, EES);

				ReleaseElementFunction(EmptyElement, ParaOrder);
				ReleaseElementFunction(EmptyElement, ResultPair);
				ReleaseElementFunction(EmptyElement, PageIndex);
				ReleaseElementFunction(EmptyElement, PageInsideIndex);
				ReleaseElementFunction(EmptyElement, UIntElement);
			}

			IntentionalitySuperIndexManagerUpdateParameterFunction(EmptyElement, ISM);

			if (GetBoolElement(LoginState)) {
				WsISMLogin(ISM, CtxSI, EES, Ops, OperateSuperIndex);
				CopyElementFunction(OperateSuperIndex, GetEleOrder(GetEleOrder(GetEleOrder(
					ISM, ISIManager_PageOrder),
						GetUIntElement(LoginPageIndex)),
					ISIMPage_SuperIndex));
				ReleaseElementFunction(EmptyElement, OperateSuperIndex);
			}
			if (GetBoolElement(LogoutState)) {
				WsISMLogout(OperateSuperIndex, ISM, CtxSI, EES, Ops);
				ReleaseElementFunction(EmptyElement, OperateSuperIndex);
			}

			ReleaseElementFunction(EmptyElement, LoginState);
			ReleaseElementFunction(EmptyElement, LogoutState);
			ReleaseElementFunction(EmptyElement, LoginPageIndex);
		}

		// ===== 对象文件读写（显式路径，绕开文件夹字典——
		//   本 DLL 的 CoreKRSFolderDictionaries 实例独立为空，见 §3.11 目录映射）=====

		bool WsWriteObjectFile(const std::string& Path, Element& Object)
		{
			Element Fstream;
			NewFstreamFunction(EmptyElement, Fstream);
			std::fstream& FS = *(std::fstream*)Fstream.KeySpace;
			FS.open(Path, std::ios::out | std::ios::binary | std::ios::trunc);
			if (!FS.is_open()) {
				ReleaseFstreamFunction(EmptyElement, Fstream);
				return false;
			}
			FstreamWriteIntentionalityObjectFunction(Object, Fstream);
			FS.close();
			ReleaseFstreamFunction(EmptyElement, Fstream);
			return true;
		}

		// 对象内容整表替换：Get 出旧对象释放 → 逐序偶建对象 → Put 回同 SI。
		bool WsObjectPut(Element& CtxSI, Element& SI, Element& Pairs, Element& EES, Element& Ops)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element OldObject;
			GetEleOrder(ParaOrder, 0) |= CtxSI;
			GetEleOrder(ParaOrder, 1) |= SI;
			GetEleOrder(ParaOrder, 2) |= EES;
			WSOP(Ops, WSOP_GET).MapActive(ParaOrder, OldObject);
			if (NullElementSetTest(OldObject, NullElementSet)) {
				ReleaseElementFunction(EmptyElement, ParaOrder);
				ReleaseElementFunction(EmptyElement, ParaPair);
				ReleaseElementFunction(EmptyElement, UIntElement);
				return false;
			}
			WSOP(Ops, WSOP_RELOBJ).MapActive(EmptyElement, OldObject);
			ZeroElementFunction(EmptyElement, OldObject);	// 外壳为宿主堆，RELOBJ 后禁 DLL 析构

			Element NewObject;
			WSOP(Ops, WSOP_NEWOBJ).MapActive(EmptyElement, NewObject);
			unsigned int PairNumber = ElementOrderSetTest(Pairs, ElementOrderSet) ?
				GetEleOrderSize(Pairs) : 0;
			for (unsigned int midI = 0; midI < PairNumber; midI++) {
				Element& Pair = GetEleOrder(Pairs, midI);
				if (!ElementOrderSetTest(Pair, ElementOrderSet) || GetEleOrderSize(Pair) < 2) {
					continue;
				}
				Element& Quality = GetEleOrder(Pair, 0);
				if (!SuperIndexSetTest(Quality, SuperIndexSet)) {
					continue;
				}
				WSOP(Ops, WSOP_ADD).MapActive(Quality, NewObject);

				GetEleOrder(ParaPair, 0) |= Quality;
				GetEleOrder(ParaPair, 1) |= NewObject;
				SelectIntentionalityObjectFunction(ParaPair, UIntElement);

				GetEleOrder(ParaPair, 0) |= UIntElement;
				WSOP(Ops, WSOP_COPY).MapActive(GetEleOrder(Pair, 1), GetEleOrder(ParaPair, 1));
				WSOP(Ops, WSOP_PUTMAT).MapActive(ParaPair, NewObject);
			}

			GetEleOrder(ParaOrder, 0) |= CtxSI;
			GetEleOrder(ParaOrder, 1) |= SI;
			GetEleOrder(ParaOrder, 2) &= NewObject;
			WSOP(Ops, WSOP_PUT).MapActive(ParaOrder, EES);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 2));

			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, ParaPair);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return true;
		}

		// 取/建对象 CannedData 槽并替换质料（写 ISM/页/SIID 元数据用）。
		void WsObjectReplaceCannedData(Element& CtxSI, Element& SI, Element& CannedQ,
			Element& Material, Element& EES, Element& Ops)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element Object;
			GetEleOrder(ParaOrder, 0) |= CtxSI;
			GetEleOrder(ParaOrder, 1) |= SI;
			GetEleOrder(ParaOrder, 2) |= EES;
			WSOP(Ops, WSOP_GET).MapActive(ParaOrder, Object);
			if (NullElementSetTest(Object, NullElementSet)) {
				ReleaseElementFunction(EmptyElement, ParaOrder);
				ReleaseElementFunction(EmptyElement, ParaPair);
				ReleaseElementFunction(EmptyElement, UIntElement);
				return;
			}

			GetEleOrder(ParaPair, 0) |= CannedQ;
			GetEleOrder(ParaPair, 1) |= Object;
			SelectIntentionalityObjectFunction(ParaPair, UIntElement);
			if (GetUIntElement(UIntElement) == UINT_MAX) {
				WSOP(Ops, WSOP_ADD).MapActive(CannedQ, Object);
				GetEleOrder(ParaPair, 0) |= CannedQ;
				SelectIntentionalityObjectFunction(ParaPair, UIntElement);
			}
			else {
				GetEleOrder(ParaPair, 0) |= UIntElement;
				Element OldMat;
				GetIntentionalityObjectFunction(ParaPair, OldMat);
				ZeroElementFunction(EmptyElement, OldMat);
			}

			GetEleOrder(ParaPair, 0) |= UIntElement;
			WSOP(Ops, WSOP_COPY).MapActive(Material, GetEleOrder(ParaPair, 1));
			WSOP(Ops, WSOP_PUTMAT).MapActive(ParaPair, Object);

			GetEleOrder(ParaOrder, 2) &= Object;
			WSOP(Ops, WSOP_PUT).MapActive(ParaOrder, EES);
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 2));

			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, ParaPair);
			ReleaseElementFunction(EmptyElement, UIntElement);
		}
	}

	bool WorkshopVersionFunction(Element& Domain, Element& Range)
	{
		(void)Domain;
		const char* V = "workshop/0.2";
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = (unsigned int)strlen(V) + 1;
		ResizeElementFunction(U, Range);
		memcpy_s(Range.KeySpace, Range.Size, V, Range.Size);
		ReleaseElementFunction(EmptyElement, U);
		return true;
	}

	// {ctxSI, kernelCtxSI} → Bool：目标语境可写。
	// 只读保护：内核语境（KRS_Base）一律拒绝；其余挂载语境放行。
	bool WorkshopGuardFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		Element& CtxSI = GetEleOrder(Domain, 0);
		Element& KernelCtx = GetEleOrder(Domain, 1);
		bool Writable = SuperIndexSetTest(CtxSI, SuperIndexSet) &&
			(!SuperIndexSetTest(KernelCtx, SuperIndexSet) ||
				!WsDetail::WsEqual(CtxSI, KernelCtx));
		WsDetail::WsBool(Writable, Range);
		return true;
	}

	// {ctxSI, offset UInt, EES} → SI：经本库 ISM 分配新对象 SI 并挂空对象。
	bool WorkshopObjectLoginFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		Element& CtxSI = GetEleOrder(Domain, 0);
		unsigned int Offset = GetUIntElement(GetEleOrder(Domain, 1));
		Element& EES = GetEleOrder(Domain, 2);
		Element& Ops = GetEleOrder(Domain, 3);

		Element& ISM = WsDetail::WsManager(CtxSI, Offset, EES, Ops);
		if (NullElementSetTest(ISM, NullElementSet)) {
			ZeroElementFunction(EmptyElement, Range);
			return true;
		}
		WsDetail::WsISMLogin(ISM, CtxSI, EES, Ops, Range);
		return true;
	}

	// {ctxSI, si, pairs序[{qSI,质料}], EES} → Bool：整表替换对象内容。
	bool WorkshopObjectPutFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		bool Ok = WsDetail::WsObjectPut(GetEleOrder(Domain, 0), GetEleOrder(Domain, 1),
			GetEleOrder(Domain, 2), GetEleOrder(Domain, 3), GetEleOrder(Domain, 4));
		WsDetail::WsBool(Ok, Range);
		return true;
	}

	// {ctxSI, si, offset UInt, EES} → Bool：摘出对象、注销 SI、ISM 回收区间。
	bool WorkshopObjectLogoutFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		Element& CtxSI = GetEleOrder(Domain, 0);
		Element& SI = GetEleOrder(Domain, 1);
		unsigned int Offset = GetUIntElement(GetEleOrder(Domain, 2));
		Element& EES = GetEleOrder(Domain, 3);
		Element& Ops = GetEleOrder(Domain, 4);

		Element& ISM = WsDetail::WsManager(CtxSI, Offset, EES, Ops);
		bool Ok = !NullElementSetTest(ISM, NullElementSet);
		if (Ok) {
			WsDetail::WsISMLogout(SI, ISM, CtxSI, EES, Ops);
		}
		WsDetail::WsBool(Ok, Range);
		return true;
	}

	// {ctxSI, offset UInt, folder流, EES} → Bool：
	// ISM 参数更新 → ISIMI/页/SIID 元数据对象写回 → 遍历 ISID 全区间逐对象落盘
	// （直写 <folder>\<UInt>.txt，不走文件夹字典——DLL 侧字典实例独立为空）。
	bool WorkshopPersistFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		using namespace IntentionalitySuperIndexManager_Struct;

		Element& CtxSI = GetEleOrder(Domain, 0);
		unsigned int Offset = GetUIntElement(GetEleOrder(Domain, 1));
		Element& Folder = GetEleOrder(Domain, 2);
		Element& EES = GetEleOrder(Domain, 3);
		Element& Ops = GetEleOrder(Domain, 4);

		std::string FolderPath(Folder.KeySpace != nullptr ? Folder.KeySpace : "");
		if (!FolderPath.empty() && FolderPath.back() != '\\' && FolderPath.back() != '/') {
			FolderPath += "\\";
		}

		Element& ISM = WsDetail::WsManager(CtxSI, Offset, EES, Ops);
		bool Ok = !NullElementSetTest(ISM, NullElementSet) && !FolderPath.empty();
		if (!Ok) {
			WsDetail::WsBool(false, Range);
			return true;
		}
		IntentionalitySuperIndexManagerUpdateParameterFunction(EmptyElement, ISM);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element CannedQ;
		GetUIntElement(UIntElement) = Offset + WorkshopIntentionalitySuperIndex::CannedData;
		UIntToSuperIndexFunction(UIntElement, CannedQ);

		// 1) ISM 本体 → ISIMI 对象 CannedData
		{
			Element Info;
			IntentionalitySuperIndexManagerToInformationFunction(ISM, Info);
			Element SI;
			GetUIntElement(UIntElement) = Offset + WorkshopIntentionalitySuperIndex::ISIMI;
			UIntToSuperIndexFunction(UIntElement, SI);
			WsDetail::WsObjectReplaceCannedData(CtxSI, SI, CannedQ, Info, EES, Ops);
			ReleaseElementFunction(EmptyElement, SI);
		}
		// 2) 各页空序 → 页对象 CannedData（含独立项前缀，与
		//    InformationToIntentionalityEmptyOrder 读取格式互逆）
		for (unsigned int midI = 0;
			midI < GetUIntElement(GetEleOrder(ISM, ISIManager_PageNumber)); midI++) {
			Element& PageItem = GetEleOrder(GetEleOrder(ISM, ISIManager_PageOrder), midI);
			Element Info;
			IntentionalityEmptyOrderToInformationFunction(
				GetEleOrder(PageItem, ISIMPage_Page), Info);
			WsDetail::WsObjectReplaceCannedData(CtxSI,
				GetEleOrder(PageItem, ISIMPage_SuperIndex), CannedQ, Info, EES, Ops);
		}
		// 3) ISID（ISM→字典区间重建）→ SIID 对象 CannedData
		Element DictionariesElement;
		NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, DictionariesElement);
		IntentionalitySuperIndexManagerToDictionariesFunction(ISM, DictionariesElement);
		{
			Element Info;
			IntentionalitySuperIndexDictionariesToInformationFunction(DictionariesElement, Info);
			Element SI;
			GetUIntElement(UIntElement) = Offset + WorkshopIntentionalitySuperIndex::SIIDI;
			UIntToSuperIndexFunction(UIntElement, SI);
			WsDetail::WsObjectReplaceCannedData(CtxSI, SI, CannedQ, Info, EES, Ops);
			ReleaseElementFunction(EmptyElement, SI);
		}
		// 4) 遍历 ISID 区间逐对象落盘
		{
			Element& ISIDOrder = GetEleOrder(DictionariesElement,
				IntentionalitySuperIndexDictionaries_Struct::ISID_Order);
			unsigned int IntervalNumber = GetUIntElement(GetEleOrder(ISIDOrder, 0));
			for (unsigned int midI = 0; midI < IntervalNumber; midI++) {
				unsigned int BeginSI = 0, EndSI = 0;
				SuperIndexToUIntFunction(GetEleOrder(ISIDOrder, (midI << 1) | 0x1), UIntElement);
				BeginSI = GetUIntElement(UIntElement);
				SuperIndexToUIntFunction(GetEleOrder(ISIDOrder, (midI + 1) << 1), UIntElement);
				EndSI = GetUIntElement(UIntElement);

				for (unsigned int Cur = BeginSI; Cur <= EndSI; Cur++) {
					Element SIEle;
					GetUIntElement(UIntElement) = Cur;
					UIntToSuperIndexFunction(UIntElement, SIEle);

					Element Obj;
					GetEleOrder(ParaOrder, 0) |= CtxSI;
					GetEleOrder(ParaOrder, 1) |= SIEle;
					GetEleOrder(ParaOrder, 2) |= EES;
					try {
						WSOP(Ops, WsDetail::WSOP_READ).MapActive(ParaOrder, Obj);
						if (!NullElementSetTest(Obj, NullElementSet)) {
							WsDetail::WsWriteObjectFile(
								FolderPath + std::to_string(Cur) + ".txt", Obj);
						}
					}
					catch (...) {
						// 区间内空洞跳过（SystemLogin 同款容错）
					}
					ZeroElementFunction(EmptyElement, Obj);
					ReleaseElementFunction(EmptyElement, SIEle);
				}
			}
		}
		ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, DictionariesElement);

		ReleaseElementFunction(EmptyElement, CannedQ);
		ReleaseElementFunction(EmptyElement, ParaOrder);
		ReleaseElementFunction(EmptyElement, UIntElement);

		WsDetail::WsBool(true, Range);
		return true;
	}

	// {ctxSI} → Bool：作废本语境缓存 ISM（快照还原/语境重挂后必须调用）。
	bool WorkshopISMDropFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		WsDetail::WsBool(WsDetail::WsISMDrop(GetEleOrder(Domain, 0)), Range);
		return true;
	}
namespace Ws5Detail {

	// ===== W5 文件/元素小助手（与 WorkshopKRSData 匿名空间同构）=====

	void MakeSI(unsigned int Value, Element& Out)
	{
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = Value;
		UIntToSuperIndexFunction(U, Out);
		ReleaseElementFunction(EmptyElement, U);
	}

	void MakeStream(const char* Text, Element& Out)
	{
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = (unsigned int)strlen(Text) + 1;
		ResizeElementFunction(U, Out);
		memcpy_s(Out.KeySpace, Out.Size, Text, Out.Size);
		ReleaseElementFunction(EmptyElement, U);
	}

	void ObjectAddPair(Element& Object, Element& Quality, Element& Material)
	{
		AddIntentionalityObjectFunction(Quality, Object);
		Element Pair;
		NewOrderedPairFunction(EmptyElement, Pair);
		Element Idx;
		NewUIntElementFunction(EmptyElement, Idx);
		GetEleOrder(Pair, 0) |= Quality;
		GetEleOrder(Pair, 1) |= Object;
		SelectIntentionalityObjectFunction(Pair, Idx);
		GetEleOrder(Pair, 0) |= Idx;
		GetEleOrder(Pair, 1) &= Material;
		PutIntentionalityObjectFunction(Pair, Object);
		ReleaseElementFunction(EmptyElement, Pair);
		ReleaseElementFunction(EmptyElement, Idx);
	}

	bool WriteObjectFile(const std::string& Path, Element& Object)
	{
		Element Fstream;
		NewFstreamFunction(EmptyElement, Fstream);
		std::fstream& FS = *(std::fstream*)Fstream.KeySpace;
		FS.open(Path.c_str(), std::ios::out | std::ios::binary | std::ios::trunc);
		if (!FS.is_open()) {
			ReleaseFstreamFunction(EmptyElement, Fstream);
			return false;
		}
		FstreamWriteIntentionalityObjectFunction(Object, Fstream);
		FS.close();
		ReleaseFstreamFunction(EmptyElement, Fstream);
		return true;
	}

	bool ReadObjectFile(const std::string& Path, Element& Object)
	{
		Element Fstream;
		NewFstreamFunction(EmptyElement, Fstream);
		std::fstream& FS = *(std::fstream*)Fstream.KeySpace;
		FS.open(Path.c_str(), std::ios::in | std::ios::binary);
		if (!FS.is_open()) {
			ReleaseFstreamFunction(EmptyElement, Fstream);
			return false;
		}
		bool Ok = true;
		try {
			FstreamReadIntentionalityObjectFunction(Fstream, Object);
		}
		catch (...) {
			Ok = false;
		}
		FS.close();
		ReleaseFstreamFunction(EmptyElement, Fstream);
		return Ok;
	}

	bool ObjectReadSlot(Element& Object, unsigned int QualityUInt, Element& Material)
	{
		Element Quality;
		MakeSI(QualityUInt, Quality);
		Element Pair;
		NewOrderedPairFunction(EmptyElement, Pair);
		Element Idx;
		NewUIntElementFunction(EmptyElement, Idx);
		GetEleOrder(Pair, 0) |= Quality;
		GetEleOrder(Pair, 1) |= Object;
		SelectIntentionalityObjectFunction(Pair, Idx);
		bool Found = GetUIntElement(Idx) != UINT_MAX;
		if (Found) {
			GetEleOrder(Pair, 0) |= Idx;
			GetEleOrder(Pair, 1) |= Object;
			ReadIntentionalityObjectFunction(Pair, Material);
		}
		ReleaseElementFunction(EmptyElement, Pair);
		ReleaseElementFunction(EmptyElement, Idx);
		ReleaseElementFunction(EmptyElement, Quality);
		return Found;
	}

	std::string StreamText(Element& S)
	{
		if (S.KeySpace == nullptr || S.Size == 0) return "";
		std::string T(S.KeySpace, S.Size);
		while (!T.empty() && T.back() == '\0') T.pop_back();
		return T;
	}


	// SI 序偶值流 [u32 count][{u32 size}{SI bytes}*N] -> UInt 序（页对象/SIID 共用）。
	bool DecodeSIItems(Element& Mat, std::vector<unsigned int>& Items)
	{
		if (Mat.KeySpace == nullptr || Mat.Size < sizeof(unsigned int)) return false;
		char* Cur = Mat.KeySpace;
		char* End = Mat.KeySpace + Mat.Size;
		unsigned int Count = *(unsigned int*)Cur; Cur += sizeof(unsigned int);
		(void)Count;	// count=区间对数而非 SI 条数（SIID=2*count，页=1+2*count）——按流到末尾解析
		for (unsigned int I = 0; Cur + sizeof(unsigned int) <= End; I++) {
			unsigned int SZ = *(unsigned int*)Cur; Cur += sizeof(unsigned int);
			if (Cur + SZ > End) return false;
			Element SIE, U;
			ZeroElementFunction(EmptyElement, SIE);
			SIE.KeySpace = Cur; SIE.Size = SZ;
			try {
				NewUIntElementFunction(EmptyElement, U);
				SuperIndexToUIntFunction(SIE, U);
				Items.push_back(GetUIntElement(U));
				ReleaseElementFunction(EmptyElement, U);
			}
			catch (...) {}
			ZeroElementFunction(EmptyElement, SIE);
			Cur += SZ;
		}
		return !Items.empty();
	}

	void EncodeSIItems(std::vector<unsigned int>& Items, unsigned int Head, Element& Out)
	{
		unsigned int Len = sizeof(unsigned int);
		std::vector<Element> SIs;
		for (unsigned int V : Items) {
			Element E;
			MakeSI(V, E);
			Len += (unsigned int)sizeof(unsigned int) + E.Size;
			SIs.push_back(E);
		}
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = Len;
		ResizeElementFunction(U, Out);
		ReleaseElementFunction(EmptyElement, U);
		char* Cur = Out.KeySpace;
		*(unsigned int*)Cur = (unsigned int)(SIs.size() - Head) / 2; Cur += sizeof(unsigned int);
		for (Element& E : SIs) {
			*(unsigned int*)Cur = E.Size; Cur += sizeof(unsigned int);
			memcpy_s(Cur, E.Size, E.KeySpace, E.Size); Cur += E.Size;
			ReleaseElementFunction(EmptyElement, E);
		}
	}

	// 页对象(Head=1，含独立项 SI)或 SIID(Head=0) 的区间尾扩展：
	// Begin 与末区间相邻/重叠则并区间，否则追加 {Begin,EndV}，写回对象文件。
	bool ExtendObjectRanges(const std::string& Path, unsigned int CannedQ,
		unsigned int Head, unsigned int Begin, unsigned int EndV)
	{
		Element Obj;
		if (!ReadObjectFile(Path, Obj)) return false;
		bool Ok = false;
		Element Mat;
		if (ObjectReadSlot(Obj, CannedQ, Mat)) {
			std::vector<unsigned int> Items;
			if (DecodeSIItems(Mat, Items) && Items.size() >= Head + 2) {
				unsigned int& LastE = Items[Items.size() - 1];
				if (Begin <= LastE + 1) {
					if (EndV > LastE) LastE = EndV;
				}
				else {
					Items.push_back(Begin);
					Items.push_back(EndV);
				}
				Element NewMat;
				EncodeSIItems(Items, Head, NewMat);
				Element Quality, Pair, Idx;
				MakeSI(CannedQ, Quality);
				NewOrderedPairFunction(EmptyElement, Pair);
				NewUIntElementFunction(EmptyElement, Idx);
				GetEleOrder(Pair, 0) |= Quality;
				GetEleOrder(Pair, 1) |= Obj;
				SelectIntentionalityObjectFunction(Pair, Idx);
				if (GetUIntElement(Idx) == UINT_MAX) {
					ObjectAddPair(Obj, Quality, NewMat);
					ReleaseElementFunction(EmptyElement, NewMat);
				}
				else {
					GetEleOrder(Pair, 0) |= Idx;
					GetEleOrder(Pair, 1) |= Obj;
					Element Old;
					GetIntentionalityObjectFunction(Pair, Old);
					ReleaseElementFunction(EmptyElement, Old);
					GetEleOrder(Pair, 0) |= Idx;
					GetEleOrder(Pair, 1) &= NewMat;
					PutIntentionalityObjectFunction(Pair, Obj);
				}
				ReleaseElementFunction(EmptyElement, Pair);
				ReleaseElementFunction(EmptyElement, Idx);
				ReleaseElementFunction(EmptyElement, Quality);
				Ok = WriteObjectFile(Path, Obj);
			}
			ZeroElementFunction(EmptyElement, Mat);
		}
		ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		return Ok;
	}

	// 脚本名/op 名安全字符：仅 [A-Za-z0-9_.-]。
	bool SafeName(const std::string& N)
	{
		if (N.empty() || N.size() > 64) return false;
		for (char C : N) {
			if (!((C >= 'a' && C <= 'z') || (C >= 'A' && C <= 'Z') ||
				(C >= '0' && C <= '9') || C == '_' || C == '.' || C == '-')) {
				return false;
			}
		}
		return true;
	}
}

// ===== W5 脚本/建库原语 =====

// {lan流, pi流} → {ok Bool, fNodes, sNodes, err流, slm}：
// 内容写 %TEMP% 临时文件 → FstreamConstruct 双图编译 → 删临时文件。
// 后图节点数 0 视为编译失败；slm 仅 ok 时持有（调用方释放）。
bool WorkshopSolutionCompileFunction(Element& Domain, Element& Range)
{
	std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
	using namespace SolutionLanguageExplainManager_Struct;
	using namespace SolutionLanguageNodeOrder_Struct;

	Element U5;
	NewUIntElementFunction(EmptyElement, U5);
	GetUIntElement(U5) = 5;
	UIntNewElementOrderFunction(U5, Range);
	ReleaseElementFunction(EmptyElement, U5);
	WsDetail::WsBool(false, GetEleOrder(Range, 0));
	NewUIntElementFunction(EmptyElement, GetEleOrder(Range, 1));
	NewUIntElementFunction(EmptyElement, GetEleOrder(Range, 2));
	Ws5Detail::MakeStream("", GetEleOrder(Range, 3));

	if (GetEleOrderSize(Domain) < 2) return true;
	Element& LanS = GetEleOrder(Domain, 0);
	Element& PiS = GetEleOrder(Domain, 1);
	if (LanS.KeySpace == nullptr || PiS.KeySpace == nullptr) {
		return true;
	}

	char TmpDir[MAX_PATH] = { 0 };
	GetTempPathA(MAX_PATH, TmpDir);
	std::string Base = std::string(TmpDir) + "qa_wsc_" +
		std::to_string(GetCurrentProcessId()) + "_" +
		std::to_string((unsigned long long)GetTickCount64());
	std::string LanPath = Base + ".lan";
	std::string PiPath = Base + ".pi";
	auto WriteTmp = [](const std::string& P, Element& S) -> bool {
		FILE* F = nullptr;
		if (fopen_s(&F, P.c_str(), "wb") != 0 || F == nullptr) return false;
		bool Ok = fwrite(S.KeySpace, 1, S.Size, F) == S.Size;
		fclose(F);
		return Ok;
	};
	if (!WriteTmp(LanPath, LanS) || !WriteTmp(PiPath, PiS)) {
		Ws5Detail::MakeStream("temp_write_failed", GetEleOrder(Range, 3));
		return true;
	}

	Element SLM;
	bool Ok = false;
		const char* WsStage = "stage_lan";
	try {
		Element Address, FstreamElement;
		NewFstreamFunction(EmptyElement, FstreamElement);
		Element StringElement;
		NewStringFunction(EmptyElement, StringElement);
		GetStringElement(StringElement) = LanPath;
		StringToStreamFunction(StringElement, Address);
		OpenFstreamFunction(Address, FstreamElement);
		NewSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
		FstreamConstructSolutionLanguageExplainManagerMapFunction(FstreamElement, SLM);
		CloseFstreamFunction(EmptyElement, FstreamElement);
		WsStage = "stage_pi";
		ReleaseElementFunction(EmptyElement, Address);

		GetStringElement(StringElement) = PiPath;
		StringToStreamFunction(StringElement, Address);
		OpenFstreamFunction(Address, FstreamElement);
		FstreamConstructSolutionParameterInformationFunction(FstreamElement, SLM);
		CloseFstreamFunction(EmptyElement, FstreamElement);
		ReleaseElementFunction(EmptyElement, Address);

		ReleaseStringFunction(EmptyElement, StringElement);
		ReleaseFstreamFunction(EmptyElement, FstreamElement);
		WsStage = "stage_loginout";
		SolutionLanguageExplainManagerConstructLoginOutDictionariesFunction(
			EmptyElement, SLM);
		Ok = true;
	}
	catch (...) {
		Ok = false;
	}
	DeleteFileA(LanPath.c_str());
	DeleteFileA(PiPath.c_str());

	auto Nodes = [](Element& SLM, unsigned int MapSlot) -> unsigned int {
		try {
			Element& FM = GetEleOrder(SLM, MapSlot);
			if (!ElementOrderSetTest(FM, ElementOrderSet) ||
				GetEleOrderSize(FM) <= SLNO_Parameter) return 0;
			Element& Prm = GetEleOrder(FM, SLNO_Parameter);
			if (!ElementOrderSetTest(Prm, ElementOrderSet) ||
				GetEleOrderSize(Prm) <= SLNO_End) return 0;
			return GetUIntElement(GetEleOrder(Prm, SLNO_End));
		}
		catch (...) { return 0; }
	};

	if (!Ok) {
	Ws5Detail::MakeStream(WsStage, GetEleOrder(Range, 3));
		ReleaseElementFunction(EmptyElement, SLM);
		return true;
	}
	unsigned int FN = Nodes(SLM, SL_FirstMap);
	unsigned int SN = Nodes(SLM, SL_SecoundMap);
	if (SN == 0) {
		Ws5Detail::MakeStream("empty_second_map", GetEleOrder(Range, 3));
		ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
		return true;
	}
	GetBoolElement(GetEleOrder(Range, 0)) = true;
	GetUIntElement(GetEleOrder(Range, 1)) = FN;
	GetUIntElement(GetEleOrder(Range, 2)) = SN;
	// Domain[2] 可选 Bool=false：仅校验不保留 SLM（本模块堆内释放，
	// 避免跨模块释放崩溃）；缺省 true 移交调用方（由归档 Map 消费）。
	bool KeepSLM = true;
	if (GetEleOrderSize(Domain) >= 3) {
		Element& KE = GetEleOrder(Domain, 2);
		if (KE.KeySpace != nullptr && KE.Size == sizeof(bool)) {
			KeepSLM = GetBoolElement(KE) != 0;
		}
	}
	if (KeepSLM) {
		GetEleOrder(Range, 4) &= SLM;
	}
	else {
		ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, SLM);
	}
	return true;
}

// {offset, archiveSI, cursorSI, slm, name流, folder流} → {ok Bool, endSI UInt}：
// 包装 SolutionArchiveWriteObjectsFunction；endSI = cursorSI+14。
bool WorkshopSolutionArchiveFunction(Element& Domain, Element& Range)
{
	std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
	Element U2;
	NewUIntElementFunction(EmptyElement, U2);
	GetUIntElement(U2) = 2;
	UIntNewElementOrderFunction(U2, Range);
	ReleaseElementFunction(EmptyElement, U2);
	WsDetail::WsBool(false, GetEleOrder(Range, 0));
	NewUIntElementFunction(EmptyElement, GetEleOrder(Range, 1));

	if (GetEleOrderSize(Domain) < 6) return true;

	// Domain[2] 是 in/out：SolutionArchiveWriteObjects 会把推进后的
	// 游标写回（最后占用 SI = 写回值-1）。Begin 须取调用前原值。
	unsigned int BeginSI = GetUIntElement(GetEleOrder(Domain, 2));
	{
		// 归档失败的两种形态必须可区分：
		//   f=s=0  → 序列化器抛异常（SLM 的序表长度与 End 不一致）
		//   end>0  → 序列化成功但 ok=0（写盘/blob 复制失败）
		// 没有这行时宿主只能看到 archive_failed。
		unsigned int FNq = 0, SNq = 0, FPq = 0, SPq = 0;
		unsigned int FOr = 0, SOr = 0, FOz = 0, SOz = 0;
		try {
			Element& FMq = GetEleOrder(GetEleOrder(Domain, 3), 0);
			Element& SMq = GetEleOrder(GetEleOrder(Domain, 3), 1);
			Element& FP = GetEleOrder(FMq, 1);
			Element& SP = GetEleOrder(SMq, 1);
			FPq = GetUIntElement(GetEleOrder(FP, 0));
			FNq = GetUIntElement(GetEleOrder(FP, 1));
			Element& FOrE = GetEleOrder(FMq, 0);
			Element& SOrE = GetEleOrder(SMq, 0);
			FOr = GetEleOrderSize(FOrE);
			SOr = GetEleOrderSize(SOrE);
			for (unsigned int i = 0; i < FOr; i++)
				FOz += GetEleOrderSize(GetEleOrder(FOrE, i)) > 1 ? GetEleOrderSize(GetEleOrder(FOrE, i)) : 0;
			for (unsigned int i = 0; i < SOr; i++)
				SOz += GetEleOrderSize(GetEleOrder(SOrE, i)) > 1 ? GetEleOrderSize(GetEleOrder(SOrE, i)) : 0;
			(void)FPq;
			unsigned int SPq0 = GetUIntElement(GetEleOrder(SP, 0));
			SPq = SPq0;
		}
		catch (...) {}
		fprintf(stderr, "[ARCW] in begin=%u arch=%u off=%u F(end=%u pages=%u items=%u) S(end=%u pages=%u pagesz=%u items=%u)%c",
			BeginSI, GetUIntElement(GetEleOrder(Domain, 1)),
			GetUIntElement(GetEleOrder(Domain, 0)),
			FNq, FOr, FOz, SNq, SOr, SPq, SOz, 10);
		fflush(stderr);
	}

	Element ADom, BOut, U6;
	NewUIntElementFunction(EmptyElement, U6);
	GetUIntElement(U6) = 6;
	UIntNewElementOrderFunction(U6, ADom);
	ReleaseElementFunction(EmptyElement, U6);
	GetEleOrder(ADom, 0) |= GetEleOrder(Domain, 0);
	GetEleOrder(ADom, 1) |= GetEleOrder(Domain, 1);
	GetEleOrder(ADom, 2) |= GetEleOrder(Domain, 2);
	GetEleOrder(ADom, 3) |= GetEleOrder(Domain, 3);
	GetEleOrder(ADom, 4) |= GetEleOrder(Domain, 4);
	// SolutionArchiveWriteObjects 按 LibFolder+<SI>.txt 直拼——规范出尾分隔符
	{
		std::string F = Ws5Detail::StreamText(GetEleOrder(Domain, 5));
		if (!F.empty() && F.back() != '\\' && F.back() != '/') F.push_back('\\');
		Ws5Detail::MakeStream(F.c_str(), GetEleOrder(ADom, 5));
	}
	NewBoolElementFunction(EmptyElement, BOut);
	bool Ok = false;
		const char* WsStage = "stage_lan";
	try {
		SolutionArchiveWriteObjectsFunction(ADom, BOut);
		Ok = BOut.KeySpace != nullptr && BOut.Size == 1 && GetBoolElement(BOut);
	}
	catch (...) {
		// 序列化器在 ReadSolutionLanguageNodeOrder 越界时 throw Element。
		// 不把阶段写出去，宿主只会看到 archive_failed，无法区分
		// "SLM 结构不一致（序表长度不等于 End）" 与 "写盘失败"。
		// 实测：新建知识库 + 图1 为空的方案，走 arch2 分支时
		// 序表长度与 End 不一致，每节点都抛，最终 end=0 aok=0。
		Ok = false;
		fprintf(stderr, "[ARCW] %s catch (cursor=%u arch=%u off=%u) -> archive_failed%c",
			WsStage,
			GetEleOrderSize(Domain) > 2 ? GetUIntElement(GetEleOrder(Domain, 2)) : 0u,
			GetEleOrderSize(Domain) > 1 ? GetUIntElement(GetEleOrder(Domain, 1)) : 0u,
			GetEleOrderSize(Domain) > 0 ? GetUIntElement(GetEleOrder(Domain, 0)) : 0u, 10);
		fflush(stderr);
	}
	ReleaseElementFunction(EmptyElement, BOut);
	ReleaseElementFunction(EmptyElement, ADom);

	// SLM 所有权移交本函数：写完后在本模块堆内释放（宿主只持壳）。
	try {
		ReleaseSolutionLanguageExplainManagerFunction(EmptyElement, GetEleOrder(Domain, 3));
	}
	catch (...) {}

	GetBoolElement(GetEleOrder(Range, 0)) = Ok;
	if (Ok) {
		// 同步扩页对象(offset+1)与 SIID(offset+3) 区间尾——否则重启后
		// 归档对象落在 ISID 外不可挂载（生成器 LibEndSI 语义）。
		unsigned int Off = GetUIntElement(GetEleOrder(Domain, 0));
		unsigned int CursorSI = GetUIntElement(GetEleOrder(Domain, 2));
		unsigned int EndSI = CursorSI - 1;
		std::string Folder = Ws5Detail::StreamText(GetEleOrder(Domain, 5));
		if (!Folder.empty()) {
			const unsigned int CQ = Off + WorkshopIntentionalitySuperIndex::CannedData;
			Ws5Detail::ExtendObjectRanges(Folder + "\\" + std::to_string(Off + 1) + ".txt",
				CQ, 1, BeginSI, EndSI);
			Ws5Detail::ExtendObjectRanges(Folder + "\\" + std::to_string(Off + 3) + ".txt",
				CQ, 0, BeginSI, EndSI);
		}
		GetUIntElement(GetEleOrder(Range, 1)) = EndSI;
	}
	return true;
}

// {op流, archiveSI, flags} → Bool：向 Service 路由表对象追加/更新条目。
// 已注册同名 op 原地覆盖档案 SI/标志（幂等）；表对象不可读即失败。
bool WorkshopRouteRegisterFunction(Element& Domain, Element& Range)
{
	std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
	using namespace WorkshopIntentionalitySuperIndex;
	WsDetail::WsBool(false, Range);
	if (GetEleOrderSize(Domain) < 3) return true;

	std::string Op = Ws5Detail::StreamText(GetEleOrder(Domain, 0));
	if (!Ws5Detail::SafeName(Op)) return true;
	unsigned int ArchiveSI = GetUIntElement(GetEleOrder(Domain, 1));
	unsigned int Flags = GetUIntElement(GetEleOrder(Domain, 2));
	unsigned int TargetUid = (GetEleOrderSize(Domain) >= 4 &&
		GetEleOrder(Domain, 3).Size == sizeof(unsigned int))
		? GetUIntElement(GetEleOrder(Domain, 3))
		: (ArchiveSI >= 0x10000u ? 0u : 65623u);

	const char* MergedPath = "..\\..\\KRS\\Service_KRS\\merged.txt";
	const char* Scatter47Path = "..\\..\\KRS\\Service_KRS\\47.txt";
	const char* LegacyPath = "..\\..\\KRS\\Service_KRS\\524335.txt";

	auto ReadMergedRec = [&](const char* MP, unsigned int TargetSI, Element& OutObj) -> bool {
		Element Addr, NU, FS, U, SIT;
		NewUIntElementFunction(EmptyElement, NU);
		GetUIntElement(NU) = (unsigned int)strlen(MP) + 1;
		ResizeElementFunction(NU, Addr);
		memcpy_s(Addr.KeySpace, Addr.Size, MP, Addr.Size);
		ReleaseElementFunction(EmptyElement, NU);
		NewFstreamFunction(EmptyElement, FS);
		if (!OpenFstreamFunction(Addr, FS)) {
			ReleaseElementFunction(EmptyElement, Addr);
			ReleaseFstreamFunction(EmptyElement, FS);
			return false;
		}
		ReleaseElementFunction(EmptyElement, Addr);
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = TargetSI;
		UIntToSuperIndexFunction(U, SIT);
		ReleaseElementFunction(EmptyElement, U);
		bool Hit = false;
		while (true) {
			Element Rec;
			try { FstreamReadIntentionalityObjectSuperIndexFunction(FS, Rec); }
			catch (...) { break; }
			if (GetEleOrderSize(Rec) >= 2 &&
				GetEleOrder(Rec, 0).KeySpace != nullptr &&
				GetEleOrder(Rec, 0).Size == SIT.Size &&
				memcmp(GetEleOrder(Rec, 0).KeySpace, SIT.KeySpace, SIT.Size) == 0) {
				OutObj &= GetEleOrder(Rec, 1);
				ZeroElementFunction(EmptyElement, GetEleOrder(Rec, 0));
				Hit = true;
				ReleaseElementFunction(EmptyElement, Rec);
				break;
			}
			ReleaseElementFunction(EmptyElement, Rec);
		}
		ReleaseElementFunction(EmptyElement, SIT);
		CloseFstreamFunction(EmptyElement, FS);
		ReleaseFstreamFunction(EmptyElement, FS);
		return Hit;
	};

	auto WriteMergedRec = [&](const char* MP, unsigned int TargetSI, Element& NewObj) -> bool {
		Element Addr, NU, FS, U, SIT;
		NewUIntElementFunction(EmptyElement, NU);
		GetUIntElement(NU) = (unsigned int)strlen(MP) + 1;
		ResizeElementFunction(NU, Addr);
		memcpy_s(Addr.KeySpace, Addr.Size, MP, Addr.Size);
		ReleaseElementFunction(EmptyElement, NU);
		NewFstreamFunction(EmptyElement, FS);
		if (!OpenFstreamFunction(Addr, FS)) {
			ReleaseElementFunction(EmptyElement, Addr);
			ReleaseFstreamFunction(EmptyElement, FS);
			return false;
		}
		ReleaseElementFunction(EmptyElement, Addr);
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = TargetSI;
		UIntToSuperIndexFunction(U, SIT);
		ReleaseElementFunction(EmptyElement, U);
		std::vector<Element> AllRecs;
		int ReplacedIdx = -1;
		while (true) {
			Element Rec;
			try { FstreamReadIntentionalityObjectSuperIndexFunction(FS, Rec); }
			catch (...) { break; }
			if (ReplacedIdx < 0 &&
				GetEleOrderSize(Rec) >= 2 &&
				GetEleOrder(Rec, 0).KeySpace != nullptr &&
				GetEleOrder(Rec, 0).Size == SIT.Size &&
				memcmp(GetEleOrder(Rec, 0).KeySpace, SIT.KeySpace, SIT.Size) == 0) {
				ReplacedIdx = (int)AllRecs.size();
			}
			AllRecs.push_back(Rec);
		}
		CloseFstreamFunction(EmptyElement, FS);
		ReleaseFstreamFunction(EmptyElement, FS);
		ReleaseElementFunction(EmptyElement, SIT);
		if (ReplacedIdx < 0) {
			for (auto& R : AllRecs) {
				if (GetEleOrderSize(R) >= 2) ReleaseIntentionalityObjectFunction(EmptyElement, GetEleOrder(R, 1));
				ReleaseElementFunction(EmptyElement, R);
			}
			return false;
		}
		std::string TmpP = std::string(MP) + ".tmp";
		Element OutFS;
		NewFstreamFunction(EmptyElement, OutFS);
		std::fstream& Ofs = *(std::fstream*)OutFS.KeySpace;
		Ofs.open(TmpP.c_str(), std::ios::out | std::ios::binary | std::ios::trunc);
		if (!Ofs.is_open()) {
			ReleaseFstreamFunction(EmptyElement, OutFS);
			for (auto& R : AllRecs) {
				if (GetEleOrderSize(R) >= 2) ReleaseIntentionalityObjectFunction(EmptyElement, GetEleOrder(R, 1));
				ReleaseElementFunction(EmptyElement, R);
			}
			return false;
		}
		for (size_t Ri = 0; Ri < AllRecs.size(); ++Ri) {
			Element& R = AllRecs[Ri];
			if ((int)Ri == ReplacedIdx) {
				Element SavedOld;
				SavedOld &= GetEleOrder(R, 1);
				GetEleOrder(R, 1) |= NewObj;
				FstreamWriteIntentionalityObjectSuperIndexFunction(R, OutFS);
				ZeroElementFunction(EmptyElement, GetEleOrder(R, 1));
				ReleaseIntentionalityObjectFunction(EmptyElement, SavedOld);
			}
			else {
				FstreamWriteIntentionalityObjectSuperIndexFunction(R, OutFS);
				if (GetEleOrderSize(R) >= 2) ReleaseIntentionalityObjectFunction(EmptyElement, GetEleOrder(R, 1));
			}
			ReleaseElementFunction(EmptyElement, R);
		}
		Ofs.close();
		ReleaseFstreamFunction(EmptyElement, OutFS);
		return MoveFileExA(TmpP.c_str(), MP, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;
	};

	Element Obj;
	bool FromMerged = ReadMergedRec(MergedPath, 47u, Obj);
	bool From47 = !FromMerged && Ws5Detail::ReadObjectFile(Scatter47Path, Obj);
	bool FromLegacy = !FromMerged && !From47 && Ws5Detail::ReadObjectFile(LegacyPath, Obj);
	if (!FromMerged && !From47 && !FromLegacy) {
		ReleaseElementFunction(EmptyElement, Obj);
		return true;
	}
	Element Mat;
	ZeroElementFunction(EmptyElement, Mat);
	unsigned int SvcCannedQ = FromLegacy ? (0x80000u + CannedData) : CannedData;
	bool Found = Ws5Detail::ObjectReadSlot(Obj, SvcCannedQ, Mat);
	if (!Found && !FromLegacy) {
		SvcCannedQ = 0x80000u + CannedData;
		Found = Ws5Detail::ObjectReadSlot(Obj, SvcCannedQ, Mat);
	}
	if (!Found || Mat.KeySpace == nullptr ||
		Mat.Size < sizeof(unsigned int)) {
		ZeroElementFunction(EmptyElement, Mat);
		ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
		return true;
	}

	struct E { std::string Op; unsigned int TargetUid; unsigned int Archive; unsigned int Flags; };
	std::vector<E> Entries;
	char* Cur = Mat.KeySpace;
	char* End = Mat.KeySpace + Mat.Size;
	bool Replaced = false;
	if (Mat.Size >= 12 && memcmp(Cur, "SVRT", 4) == 0) {
		unsigned int Ver = *(unsigned int*)(Cur + 4);
		unsigned int N = *(unsigned int*)(Cur + 8);
		Cur += 12;
		if (Ver == 2) {
			for (unsigned int I = 0; I < N && Cur + 4 <= End; I++) {
				unsigned int NL = *(unsigned int*)Cur; Cur += 4;
				if (Cur + NL + 12 > End) break;
				E Item;
				Item.Op.assign(Cur, NL);
				while (!Item.Op.empty() && Item.Op.back() == '\0') Item.Op.pop_back();
				Cur += NL;
				Item.TargetUid = *(unsigned int*)Cur; Cur += 4;
				Item.Archive = *(unsigned int*)Cur; Cur += 4;
				Item.Flags = *(unsigned int*)Cur; Cur += 4;
				if (Item.Op == Op) {
					Item.TargetUid = TargetUid;
					Item.Archive = ArchiveSI;
					Item.Flags = Flags;
					Replaced = true;
				}
				Entries.push_back(Item);
			}
		}
	}
	else {
		unsigned int N = *(unsigned int*)Cur; Cur += 4;
		for (unsigned int I = 0; I < N && Cur + 4 <= End; I++) {
			unsigned int NL = *(unsigned int*)Cur; Cur += 4;
			if (Cur + NL + 8 > End) break;
			E Item;
			Item.Op.assign(Cur, NL);
			while (!Item.Op.empty() && Item.Op.back() == '\0') Item.Op.pop_back();
			Cur += NL;
			Item.TargetUid = 0;
			Item.Archive = *(unsigned int*)Cur; Cur += 4;
			Item.Flags = *(unsigned int*)Cur; Cur += 4;
			if (Item.Op == Op) {
				Item.TargetUid = TargetUid;
				Item.Archive = ArchiveSI;
				Item.Flags = Flags;
				Replaced = true;
			}
			Entries.push_back(Item);
		}
	}
	if (!Replaced) Entries.push_back({ Op, TargetUid, ArchiveSI, Flags });
	ZeroElementFunction(EmptyElement, Mat);

	Element U;
	NewUIntElementFunction(EmptyElement, U);
	unsigned int NewLen = 12u; // "SVRT" + ver(2) + N
	for (auto& EItem : Entries) {
		NewLen += 16u + (unsigned int)EItem.Op.size() + 1u;
	}
	GetUIntElement(U) = NewLen;
	Element NewMat;
	ResizeElementFunction(U, NewMat);
	ReleaseElementFunction(EmptyElement, U);
	char* WC = NewMat.KeySpace;
	memcpy_s(WC, 4, "SVRT", 4); WC += 4;
	*(unsigned int*)WC = 2u; WC += 4;
	*(unsigned int*)WC = (unsigned int)Entries.size(); WC += 4;
	for (auto& EItem : Entries) {
		unsigned int NL = (unsigned int)EItem.Op.size() + 1u;
		*(unsigned int*)WC = NL; WC += 4;
		memcpy_s(WC, NL, EItem.Op.c_str(), NL); WC += NL;
		*(unsigned int*)WC = EItem.TargetUid; WC += 4;
		*(unsigned int*)WC = EItem.Archive; WC += 4;
		*(unsigned int*)WC = EItem.Flags; WC += 4;
	}

	{
		Element Quality, Pair, Idx;
		Ws5Detail::MakeSI(SvcCannedQ, Quality);
		NewOrderedPairFunction(EmptyElement, Pair);
		NewUIntElementFunction(EmptyElement, Idx);
		GetEleOrder(Pair, 0) |= Quality;
		GetEleOrder(Pair, 1) |= Obj;
		SelectIntentionalityObjectFunction(Pair, Idx);
		if (GetUIntElement(Idx) == UINT_MAX) {
			Ws5Detail::ObjectAddPair(Obj, Quality, NewMat);
		}
		else {
			GetEleOrder(Pair, 0) |= Idx;
			Element Old;
			GetEleOrder(Pair, 1) |= Obj;
			GetIntentionalityObjectFunction(Pair, Old);
			ReleaseElementFunction(EmptyElement, Old);
			GetEleOrder(Pair, 0) |= Idx;
			GetEleOrder(Pair, 1) &= NewMat;
			PutIntentionalityObjectFunction(Pair, Obj);
		}
		ReleaseElementFunction(EmptyElement, Pair);
		ReleaseElementFunction(EmptyElement, Idx);
		ReleaseElementFunction(EmptyElement, Quality);
	}

	bool Ok = FromMerged ? WriteMergedRec(MergedPath, 47u, Obj) :
		Ws5Detail::WriteObjectFile(From47 ? Scatter47Path : LegacyPath, Obj);
	ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
	GetBoolElement(Range) = Ok;
	return true;
}

// {folder流, offset, name流} → Bool：新建"数据型知识库"——
// 4 管理对象 + 基础信息(+4) + 空符号表(+5) + _version.txt=0。
// 区间 = [offset, offset+5]。folder 已存在即拒绝（不覆盖既有库）。
bool WorkshopKRSCreateFunction(Element& Domain, Element& Range)
{
	std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
	using namespace WorkshopIntentionalitySuperIndex;
	WsDetail::WsBool(false, Range);
	if (GetEleOrderSize(Domain) < 3) return true;

	std::string Folder = Ws5Detail::StreamText(GetEleOrder(Domain, 0));
	unsigned int Off = GetUIntElement(GetEleOrder(Domain, 1));
	std::string Name = Ws5Detail::StreamText(GetEleOrder(Domain, 2));
	(void)Name;
	if (Folder.empty() || (Off & 0xFFFF) != 0) return true;
	if (Folder.back() != '\\' && Folder.back() != '/') Folder += '\\';
	if (GetFileAttributesA(Folder.c_str()) != INVALID_FILE_ATTRIBUTES) {
		return true;
	}
	if (!CreateDirectoryA(Folder.c_str(), nullptr)) return true;

	auto WriteObj = [&](unsigned int SI, Element& Obj) -> bool {
		return Ws5Detail::WriteObjectFile(
			Folder + std::to_string(SI) + ".txt", Obj);
	};
	const unsigned int LibEnd = Off + 5;
	Element UIntE;
	NewUIntElementFunction(EmptyElement, UIntE);

	// +0 ISIMI：[页数=1][{size, 首页SI}]
	{
		Element Obj;
		NewIntentionalityObjectFunction(EmptyElement, Obj);
		Element Quality;
		Ws5Detail::MakeSI(Off + CannedData, Quality);
		Element PageSI;
		Ws5Detail::MakeSI(Off + One_SuperIndex, PageSI);
		GetUIntElement(UIntE) = 8 + PageSI.Size;
		Element Mat;
		ResizeElementFunction(UIntE, Mat);
		*(unsigned int*)Mat.KeySpace = 1;
		*(unsigned int*)(Mat.KeySpace + 4) = PageSI.Size;
		memcpy_s(Mat.KeySpace + 8, PageSI.Size,
			PageSI.KeySpace, PageSI.Size);
		ReleaseElementFunction(EmptyElement, PageSI);
		Ws5Detail::ObjectAddPair(Obj, Quality, Mat);
		ReleaseElementFunction(EmptyElement, Quality);
		if (!WriteObj(Off, Obj)) {
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, UIntE);
			return true;
		}
		ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
	}

	// +1 页对象：EmptyOrder [count=1][页SI][{Off+ISIMI, LibEnd}]
	{
		Element Obj;
		NewIntentionalityObjectFunction(EmptyElement, Obj);
		Element Quality;
		Ws5Detail::MakeSI(Off + CannedData, Quality);
		Element PageSI, BeginSI, EndSI;
		Ws5Detail::MakeSI(Off + One_SuperIndex, PageSI);
		Ws5Detail::MakeSI(Off + ISIMI, BeginSI);
		Ws5Detail::MakeSI(LibEnd, EndSI);
		GetUIntElement(UIntE) = 4 + (4 + PageSI.Size) + (4 + BeginSI.Size) * 2;
		Element Mat;
		ResizeElementFunction(UIntE, Mat);
		char* Cur = Mat.KeySpace;
		*(unsigned int*)Cur = 1; Cur += 4;
		*(unsigned int*)Cur = PageSI.Size; Cur += 4;
		memcpy_s(Cur, PageSI.Size, PageSI.KeySpace, PageSI.Size); Cur += PageSI.Size;
		*(unsigned int*)Cur = BeginSI.Size; Cur += 4;
		memcpy_s(Cur, BeginSI.Size, BeginSI.KeySpace, BeginSI.Size); Cur += BeginSI.Size;
		*(unsigned int*)Cur = EndSI.Size; Cur += 4;
		memcpy_s(Cur, EndSI.Size, EndSI.KeySpace, EndSI.Size);
		ReleaseElementFunction(EmptyElement, PageSI);
		ReleaseElementFunction(EmptyElement, BeginSI);
		ReleaseElementFunction(EmptyElement, EndSI);
		Ws5Detail::ObjectAddPair(Obj, Quality, Mat);
		ReleaseElementFunction(EmptyElement, Quality);
		if (!WriteObj(Off + One_SuperIndex, Obj)) {
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, UIntE);
			return true;
		}
		ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
	}

	// +2 CannedData：空对象
	{
		Element Obj;
		NewIntentionalityObjectFunction(EmptyElement, Obj);
		if (!WriteObj(Off + CannedData, Obj)) {
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, UIntE);
			return true;
		}
		ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
	}

	// +3 SIID：[区间数=1][{Off+ISIMI, LibEnd}]
	{
		Element Obj;
		NewIntentionalityObjectFunction(EmptyElement, Obj);
		Element Quality;
		Ws5Detail::MakeSI(Off + CannedData, Quality);
		Element BeginSI, EndSI;
		Ws5Detail::MakeSI(Off + ISIMI, BeginSI);
		Ws5Detail::MakeSI(LibEnd, EndSI);
		GetUIntElement(UIntE) = 4 + (4 + BeginSI.Size) * 2;
		Element Mat;
		ResizeElementFunction(UIntE, Mat);
		char* Cur = Mat.KeySpace;
		*(unsigned int*)Cur = 1; Cur += 4;
		*(unsigned int*)Cur = BeginSI.Size; Cur += 4;
		memcpy_s(Cur, BeginSI.Size, BeginSI.KeySpace, BeginSI.Size); Cur += BeginSI.Size;
		*(unsigned int*)Cur = EndSI.Size; Cur += 4;
		memcpy_s(Cur, EndSI.Size, EndSI.KeySpace, EndSI.Size);
		ReleaseElementFunction(EmptyElement, BeginSI);
		ReleaseElementFunction(EmptyElement, EndSI);
		Ws5Detail::ObjectAddPair(Obj, Quality, Mat);
		ReleaseElementFunction(EmptyElement, Quality);
		if (!WriteObj(Off + SIIDI, Obj)) {
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, UIntE);
			return true;
		}
		ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
	}

	// +4 基础信息：{E_Belong_S→Off+ISIMI, CoreKRSMapTable→Off+5}
	{
		Element Obj;
		NewIntentionalityObjectFunction(EmptyElement, Obj);
		Element Q, V;
		Ws5Detail::MakeSI(Off + E_Belong_S, Q);
		Ws5Detail::MakeSI(Off + ISIMI, V);
		Ws5Detail::ObjectAddPair(Obj, Q, V);
		ReleaseElementFunction(EmptyElement, Q);
		ReleaseElementFunction(EmptyElement, V);
		Ws5Detail::MakeSI(Off + CoreKRSMapTable, Q);
		Ws5Detail::MakeSI(Off + 5, V);
		Ws5Detail::ObjectAddPair(Obj, Q, V);
		ReleaseElementFunction(EmptyElement, Q);
		ReleaseElementFunction(EmptyElement, V);
		if (!WriteObj(Off + 4, Obj)) {
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, UIntE);
			return true;
		}
		ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
	}

	// +5 符号表实例：CannedData = [u32 0] 空清单（数据型库无导出符号）
	{
		Element Obj;
		NewIntentionalityObjectFunction(EmptyElement, Obj);
		Element Quality;
		Ws5Detail::MakeSI(Off + CannedData, Quality);
		Element Mat;
		GetUIntElement(UIntE) = sizeof(unsigned int);
		ResizeElementFunction(UIntE, Mat);
		*(unsigned int*)Mat.KeySpace = 0;
		Ws5Detail::ObjectAddPair(Obj, Quality, Mat);
		ReleaseElementFunction(EmptyElement, Quality);
		if (!WriteObj(Off + 5, Obj)) {
			ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, UIntE);
			return true;
		}
		ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
	}

	{
		FILE* F = nullptr;
		if (fopen_s(&F, (Folder + "_version.txt").c_str(), "wb") == 0 && F) {
			fwrite("0", 1, 1, F);
			fclose(F);
		}
	}
	ReleaseElementFunction(EmptyElement, UIntE);
	GetBoolElement(Range) = true;
	return true;
}
// ---- W6：调试区输出原语（进程内环形缓冲，跨 Map 共享） ----
namespace Ws6Detail {
	struct DbgEntry { unsigned int Seq; std::string Line; };
	std::deque<DbgEntry> DbgRing;
	std::mutex DbgMutex;
	unsigned int DbgSeq = 0;
	const unsigned int DbgMax = 512;

	// 值元素按声明类型格式化为 "type:value"（调试展示，非持久化格式）。
	// Element 无运行时类型码——类型由序偶第一项的 type 流显式声明。
	void FormatValue(const std::string& T, Element& V, std::string& Out)
	{
		if (T == "bool") { Out += std::string("bool:") + (V.KeySpace != nullptr && GetBoolElement(V) ? "true" : "false"); return; }
		if (T == "uint") { Out += "uint:" + std::to_string(V.KeySpace != nullptr ? GetUIntElement(V) : 0); return; }
		if (T == "si") {
			if (V.KeySpace == nullptr) { Out += "si:0"; return; }
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			SuperIndexToUIntFunction(V, U);
			Out += "si:" + std::to_string(GetUIntElement(U));
			ReleaseElementFunction(EmptyElement, U);
			return;
		}
		if (T == "str") { Out += "str:\"" + Ws5Detail::StreamText(V) + "\""; return; }
		if (T == "bytes") { Out += "bytes:" + std::to_string(V.Size); return; }
		if (T == "order") { Out += "order:" + std::to_string(GetEleOrderSize(V)); return; }
		Out += T + ":" + std::to_string(V.Size) + "B";
	}
}

// WorkshopDebugOutput {item, item, ...} -> {ok Bool, seq UInt, line流}：
// 每个 item = 序偶 {type流, value元素}（type: bool/uint/si/str/bytes/order）。
// 合成一行追加进调试输出环形缓冲（512 行循环覆盖）。
// 供工作坊脚本/宿主 ws.debug.output 调用——调试区经 ws.debug.tail 拉取。
bool WorkshopDebugOutputFunction(Element& Domain, Element& Range)
{
	unsigned int N = GetEleOrderSize(Domain);
	Element U3;
	NewUIntElementFunction(EmptyElement, U3);
	GetUIntElement(U3) = 3;
	UIntNewElementOrderFunction(U3, Range);
	ReleaseElementFunction(EmptyElement, U3);
	WsDetail::WsBool(false, GetEleOrder(Range, 0));
	ZeroElementFunction(EmptyElement, GetEleOrder(Range, 1));
	ZeroElementFunction(EmptyElement, GetEleOrder(Range, 2));
	if (N == 0) return true;

	std::string Line;
	for (unsigned int I = 0; I < N; I++) {
		if (I) Line += " | ";
		Element& It = GetEleOrder(Domain, I);
		try {
			if (GetEleOrderSize(It) == 2 &&
				GetEleOrder(It, 0).KeySpace != nullptr) {
				std::string T = Ws5Detail::StreamText(GetEleOrder(It, 0));
				Ws6Detail::FormatValue(T, GetEleOrder(It, 1), Line);
				continue;
			}
		}
		catch (...) {}
		Line += "raw:" + std::to_string(It.Size) + "B";
	}

	unsigned int Seq;
	{
		std::lock_guard<std::mutex> G(Ws6Detail::DbgMutex);
		Seq = ++Ws6Detail::DbgSeq;
		Ws6Detail::DbgRing.push_back({ Seq, Line });
		while (Ws6Detail::DbgRing.size() > Ws6Detail::DbgMax) Ws6Detail::DbgRing.pop_front();
	}
	// 直接在 Range 槽内构造——|= 仅共享视图，槽外元素释放后 KeySpace 悬空
	NewUIntElementFunction(EmptyElement, GetEleOrder(Range, 1));
	GetUIntElement(GetEleOrder(Range, 1)) = Seq;
	Ws5Detail::MakeStream(Line.c_str(), GetEleOrder(Range, 2));
	GetBoolElement(GetEleOrder(Range, 0)) = true;
	return true;
}

// WorkshopDebugTail {since UInt} -> {ok Bool, lastSeq UInt, lines流}：
// 返回 seq > since 的全部行（换行分隔流）。无新行时 lastSeq=since。
bool WorkshopDebugTailFunction(Element& Domain, Element& Range)
{
	Element U3;
	NewUIntElementFunction(EmptyElement, U3);
	GetUIntElement(U3) = 3;
	UIntNewElementOrderFunction(U3, Range);
	ReleaseElementFunction(EmptyElement, U3);
	WsDetail::WsBool(false, GetEleOrder(Range, 0));
	ZeroElementFunction(EmptyElement, GetEleOrder(Range, 1));
	ZeroElementFunction(EmptyElement, GetEleOrder(Range, 2));
	unsigned int Since = GetEleOrderSize(Domain) >= 1 &&
		GetEleOrder(Domain, 0).KeySpace != nullptr ?
		GetUIntElement(GetEleOrder(Domain, 0)) : 0;

	std::string Lines;
	unsigned int Last = Since;
	{
		std::lock_guard<std::mutex> G(Ws6Detail::DbgMutex);
		for (auto& E : Ws6Detail::DbgRing) {
			if (E.Seq <= Since) continue;
			Lines += E.Line; Lines += '\n';
			Last = E.Seq;
		}
	}
	NewUIntElementFunction(EmptyElement, GetEleOrder(Range, 1));
	GetUIntElement(GetEleOrder(Range, 1)) = Last;
	Ws5Detail::MakeStream(Lines.c_str(), GetEleOrder(Range, 2));
	GetBoolElement(GetEleOrder(Range, 0)) = true;
	return true;
}
}
extern "C" {
	__declspec(dllexport) Q_A::Map WorkshopVersion(
		&Q_A::NullElementSet, &Q_A::UniversalSet, Q_A::WorkshopVersionFunction);
	__declspec(dllexport) Q_A::Map WorkshopGuard(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::WorkshopGuardFunction);
	__declspec(dllexport) Q_A::Map WorkshopObjectLogin(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::WorkshopObjectLoginFunction);
	__declspec(dllexport) Q_A::Map WorkshopObjectPut(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::WorkshopObjectPutFunction);
	__declspec(dllexport) Q_A::Map WorkshopObjectLogout(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::WorkshopObjectLogoutFunction);
	__declspec(dllexport) Q_A::Map WorkshopPersist(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::WorkshopPersistFunction);
	__declspec(dllexport) Q_A::Map WorkshopISMDrop(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::WorkshopISMDropFunction);
	__declspec(dllexport) Q_A::Map WorkshopSolutionCompile(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::WorkshopSolutionCompileFunction);
	__declspec(dllexport) Q_A::Map WorkshopSolutionArchive(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::WorkshopSolutionArchiveFunction);
	__declspec(dllexport) Q_A::Map WorkshopRouteRegister(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::WorkshopRouteRegisterFunction);
	__declspec(dllexport) Q_A::Map WorkshopKRSCreate(
		&Q_A::ElementOrderSet, &Q_A::NullElementSet, Q_A::WorkshopKRSCreateFunction);
	__declspec(dllexport) Q_A::Map WorkshopDebugOutput(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::WorkshopDebugOutputFunction);
	__declspec(dllexport) Q_A::Map WorkshopDebugTail(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::WorkshopDebugTailFunction);
}
