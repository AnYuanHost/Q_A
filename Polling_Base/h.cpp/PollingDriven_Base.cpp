#include <map>
#include "PollingDriven_Base.h"
#include <excpt.h>
#ifndef EXCEPTION_EXECUTE_HANDLER
#define EXCEPTION_EXECUTE_HANDLER 1
#endif
#include <string>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <unordered_map>
#include <unordered_set>

	// 叶级签出所有权登记：EES 项的 occupy 标志是单项布尔——并发 PD
	// 下"项被占"不等于"本 PD 占"。构造期成功 Occupy 的叶按叶对
	// KeySpace 登记；析构期仅对本 PD 真正持有的叶做 relieve/put。
	// 缺此登记时，构造空 Get 抛出的 PD 会把别人持有的标志误清、
	// 并把空 Range 写回项（BCR 类共享槽一旦写空即永久砖化）。
	// 登记值带 {节点地址,MI名}——析构期可还原真实持有节点归因。
	namespace Q_A {

	// 构造期语句号：把 `live=2`（pre-construct）再细分到具体语句。
	// 只写整数、无副作用 —— 供 KRS_Base 的 `__except` 过滤器直接读。
	volatile unsigned int gPDConstructStep = 0;

		extern unsigned int PDZDiagLastAllotNode();
		extern const char* PDZDiagLastAllotMI();
	}
	struct PDHeldRec { unsigned int Node; char MI[40]; };
	static std::mutex PDHeldMtx;
	static std::unordered_map<const void*, PDHeldRec> PDHeldLeaves;
	static void PDHeldMark(const void* LeafPtr)
	{
		PDHeldRec R; R.Node = Q_A::PDZDiagLastAllotNode();
		const char* S = Q_A::PDZDiagLastAllotMI();
		unsigned int N = 0;
		if (S != nullptr) { while (S[N] && N < 39) { R.MI[N] = S[N]; N++; } }
		R.MI[N] = 0;
		std::lock_guard<std::mutex> L(PDHeldMtx);
		PDHeldLeaves[LeafPtr] = R;
	}
	static bool PDHeldTake(const void* LeafPtr)
	{
		std::lock_guard<std::mutex> L(PDHeldMtx);
		auto It = PDHeldLeaves.find(LeafPtr);
		if (It == PDHeldLeaves.end()) return false;
		PDHeldLeaves.erase(It);
		return true;
	}
	static bool PDHeldTakeRec(const void* LeafPtr, PDHeldRec& Out)
	{
		std::lock_guard<std::mutex> L(PDHeldMtx);
		auto It = PDHeldLeaves.find(LeafPtr);
		if (It == PDHeldLeaves.end()) return false;
		Out = It->second;
		PDHeldLeaves.erase(It);
		return true;
	}

	static bool PDProbeOn()
	{
		static int On = -1;
		if (On < 0) {
			char* E = nullptr; size_t L = 0;
			_dupenv_s(&E, &L, "QA_DIAG_PD");
			On = (E != nullptr) ? 1 : 0;
			free(E);
		}
		return On != 0;
	}

#include<cstdio>
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"QuestionNode_Base.h"
#include"MapSearcher/h.cpp/UniversalMapSearcher.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"Solution/h.cpp/All_Solution.h"
#include"Math/h.cpp/All_Math.h"
#include"Question_Answer/h.cpp/All_Q_A.h"

namespace Q_A {
	using namespace PollingDriven_Struct;
	using namespace PollingDriven_StateCode;

	bool PollingDrivenSetTest(Element& Ele, Set& S)
	{
		return true;
	}

	Set PollingDrivenSet(EmptyElement, PollingDrivenSetTest);

	bool NewPollingDrivenFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 8;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, PD_State));
		GetUIntElement(GetEleOrder(Range, PD_State)) = PD_Free;

		NewActiveMapFunction(EmptyElement, GetEleOrder(Range, PD_MapElement));

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, PD_Map));

		return true;
	}

	Map NewPollingDriven(&NullElementSet, &NullElementSet, NewPollingDrivenFunction);
	
	bool SetEESPollingDrivenFunction(Element& Domain, Element& Range)
	{
		if (!(NullElementSetTest(GetEleOrder(Range, PD_EES), NullElementSet))) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, PD_EES) &= GetEleOrder(Domain, 0);
		GetEleOrder(GetEleOrder(Range, PD_Map), PD_EES_Map) &= GetEleOrder(Domain, 1);

		return true;
	}

	Map SetEESPollingDriven(&OrderedPairSet, &PollingDrivenSet, SetEESPollingDrivenFunction);

	bool GetEESPollingDrivenFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Domain, PD_Map), PD_EES_Map));

		Range &= GetEleOrder(Domain, PD_EES);

		return true;
	}

	Map GetEESPollingDriven(&PollingDrivenSet, &NullElementSet, GetEESPollingDrivenFunction);

	bool SetStatePollingDrivenFunction(Element& Domain, Element& Range)
	{
		GetUIntElement(GetEleOrder(Range, PD_State)) = GetUIntElement(Domain);

		return true;
	}

	Map SetStatePollingDriven(&UIntSet, &PollingDrivenSet, SetStatePollingDrivenFunction);

	bool GetStatePollingDrivenFunction(Element& Domain, Element& Range)
	{
		GetUIntElement(Range) = GetUIntElement(GetEleOrder(Domain, PD_State));

		return true;
	}

	Map GetStatePollingDriven(&PollingDrivenSet, &UIntSet, GetStatePollingDrivenFunction);

	bool SetQuestionNodePollingDrivenFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, PD_QuestionNode), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, PD_QuestionNode) |= Domain;

		return true;
	}

	Map SetQuestionNodePollingDriven(&QuestionNodeSet, &PollingDrivenSet, SetQuestionNodePollingDrivenFunction);

	bool GetQuestionNodePollingDrivenFunction(Element& Domain, Element& Range)
	{
		Range |= GetEleOrder(Domain, PD_QuestionNode);

		return true;
	}

	Map GetQuestionNodePollingDriven(&PollingDrivenSet, &NullElementSet, GetQuestionNodePollingDrivenFunction);

	bool QuestionNodeConstructMapPollingDrivenFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Range, PD_QuestionNode), DomainTree);
		GetEleOrder(ParaPair, 1) |= Range;

		QuestionNodeConstructMapDomainPollingDrivenFunction(ParaPair,
			GetEleOrder(GetEleOrder(Range, PD_MapElement), 0));

		GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Range, PD_QuestionNode), RangeTree);
		QuestionNodeConstructMapDomainPollingDrivenFunction(ParaPair,
			GetEleOrder(GetEleOrder(Range, PD_MapElement), 1));

		QuestionNodeConstructMapMapPollingDrivenFunction(
			Range, 
			GetEleOrder(GetEleOrder(Range, PD_MapElement), 2)
		);

		return true;
	}

	Map QuestionNodeConstructMapPollingDriven(&NullElementSet, &PollingDrivenSet, QuestionNodeConstructMapPollingDrivenFunction);

	bool QuestionNodeDestructMapPollingDrivenFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Range, PD_QuestionNode), DomainTree);
		GetEleOrder(ParaPair, 1) |= Range;

		QuestionNodeDestructMapDomainPollingDrivenFunction(ParaPair,
			GetEleOrder(GetEleOrder(Range, PD_MapElement), 0));

		GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Range, PD_QuestionNode), RangeTree);
		QuestionNodeDestructMapDomainPollingDrivenFunction(ParaPair,
			GetEleOrder(GetEleOrder(Range, PD_MapElement), 1));
		return true;
	}

	Map QuestionNodeDestructMapPollingDriven(&NullElementSet, &PollingDrivenSet, QuestionNodeDestructMapPollingDrivenFunction);

	bool QuestionNodeConstructMapMapPollingDrivenFunction(Element& Domain, Element& Range)
	{
		using namespace PollingDriven_Struct;
		using namespace QuestionNode_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element ZeroElement;

		ZeroElementFunction(EmptyElement, Range);

		if (PDProbeOn()) {
			Element& PDMIR = GetEleOrder(GetEleOrder(Domain, PD_QuestionNode), MapInformation);
			char PDTxt[80] = {0};
			if (PDMIR.KeySpace != nullptr && PDMIR.Size != 0) {
				unsigned int PDN = PDMIR.Size - 1 < 79 ? PDMIR.Size - 1 : 79;
				memcpy(PDTxt, PDMIR.KeySpace, PDN);
			}
			printf("[PDR] mi=%s\n", PDTxt);
			fflush(stdout);
		}

		if (!NullElementSetTest(GetEleOrder(Domain, PD_PMapSet), NullElementSet)) {

			if (!NullElementSetTest(GetEleOrder(GetEleOrder(Domain, PD_Map), PD_PMapSet_Map), NullElementSet)) {
				GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Domain, PD_QuestionNode), MapInformation);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, PD_PMapSet);
				GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, PD_Map), PD_PMapSet_Map), PD_PMapSet_Select)).MapActive(
					ParaPair,
					Range
				);
			}

		}

		if (!NullElementSetTest(Range, NullElementSet)) {
			if (PDProbeOn()) { printf("[PDR] -> pmap\n"); fflush(stdout); }
			return true;
		}

		if (!NullElementSetTest(GetEleOrder(Domain, PD_UMapSet), NullElementSet)) {

			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Domain, PD_QuestionNode), MapInformation);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, PD_UMapSet);
			SelectUniversalMapSearcherOrderFunction(ParaPair, Range);

		}

		if (!NullElementSetTest(Range, NullElementSet)) {
			if (PDProbeOn()) { printf("[PDR] -> ums\n"); fflush(stdout); }
			return true;
		}

		ElementNameToSuperIndexRQFunction(GetEleOrder(GetEleOrder(Domain, PD_QuestionNode), MapInformation), ZeroElement);

		if (NullElementSetTest(ZeroElement, NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		SuperIndexToElementRQFunction(ZeroElement, Range);

		if (NullElementSetTest(Range, NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		return true;
	}

	Map QuestionNodeConstructMapMapPollingDriven(&SuperIndexSet, &NullElementSet, QuestionNodeConstructMapMapPollingDrivenFunction);

	bool QuestionNodeConstructMapDomainPollingDrivenFunction(Element& Domain, Element& Range)
	{
		if (NullElementSetTest(GetEleOrder(Domain, 0), NullElementSet)) {
			return true;
		}

		using namespace RQNCMDPD_Domain;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element DomainElement;
		GetUIntElement(UIntElement) = 6;
		UIntNewElementOrderFunction(UIntElement, DomainElement);

		GetEleOrder(DomainElement, QuestionTreeNode) |= GetEleOrder(Domain, 0);
		GetEleOrder(DomainElement, EES) |= GetEleOrder(GetEleOrder(Domain, 1), PD_EES);

		NewUIntElementFunction(EmptyElement, GetEleOrder(DomainElement, DomainUInt));

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(DomainElement, EESParameter));

		if (PDProbeOn()) {
			Element& EESMapRef = GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PD_Map), PD_EES_Map);
			printf("[PDD] tree-sz=%u eesmap-null=%d get=%d occ=%d\n",
				GetEleOrderSize(GetEleOrder(Domain, 0)),
				(int)NullElementSetTest(EESMapRef, NullElementSet),
				(int)!NullElementSetTest(GetEleOrder(EESMapRef, PD_EES_Get), NullElementSet),
				(int)!NullElementSetTest(GetEleOrder(EESMapRef, PD_EES_Occupy), NullElementSet));
			fflush(stdout);
		}

		GetEleOrder(DomainElement, EESGetMap) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PD_Map), PD_EES_Map), PD_EES_Get);
		GetEleOrder(DomainElement, EESOccupyMap) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PD_Map), PD_EES_Map), PD_EES_Occupy);

		RecursionQuestionNodeConstructMapDomainPollingDrivenFunction(DomainElement, Range);

		ReleaseElementFunction(EmptyElement, GetEleOrder(DomainElement, EESParameter));
		ReleaseElementFunction(EmptyElement, GetEleOrder(DomainElement, DomainUInt));

		return true;
	}

	Map QuestionNodeConstructMapDomainPollingDriven(&OrderedPairSet, &NullElementSet, QuestionNodeConstructMapDomainPollingDrivenFunction);

	// Occupy-flag probe for the empty-Get diagnostic path (SEH-safe,
	// separate noinline frame: __try cannot coexist with object
	// unwinding in the caller). Returns 1=held 0=free -1=probe failed.
	__declspec(noinline) static int PDEmptyGetOccInner(Element& Param,
		Element& Flag)
	{
		__try {
			GetOccupyElementEnvironmentSearcherFunction(Param, Flag);
			return (Flag.KeySpace != nullptr && Flag.Size > 0 &&
				GetBoolElement(Flag)) ? 1 : 0;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
	}
	static int PDEmptyGetOccProbe(Element& Param)
	{
		Element Flag;
		NewBoolElementFunction(EmptyElement, Flag);
		int R;
		try { R = PDEmptyGetOccInner(Param, Flag); }
		catch (...) { R = -1; }
		ReleaseElementFunction(EmptyElement, Flag);
		return R;
	}

	bool RecursionQuestionNodeConstructMapDomainPollingDrivenFunction(Element& Domain, Element& Range)
	{
		using namespace RQNCMDPD_Domain;
		unsigned int midI;
		unsigned int OrderSize;

		Element DomainElement;

		gPDConstructStep = 1;
		GetUIntElement(GetEleOrder(Domain, DomainUInt)) = 6;

		gPDConstructStep = 2;
		UIntNewElementOrderFunction(GetEleOrder(Domain, DomainUInt), DomainElement);

		gPDConstructStep = 3;
		GetEleOrder(DomainElement, EES) |= GetEleOrder(Domain, EES);
		GetEleOrder(DomainElement, DomainUInt) |= GetEleOrder(Domain, DomainUInt);
		GetEleOrder(DomainElement, EESParameter) |= GetEleOrder(Domain, EESParameter);
		GetEleOrder(DomainElement, EESGetMap) |= GetEleOrder(Domain, EESGetMap);
		GetEleOrder(DomainElement, EESOccupyMap) |= GetEleOrder(Domain, EESOccupyMap);

		// 判据**不能**用 Size，也不能用 GetEleOrderSize：叶子对偶自身的
		// Size 恒为 0，其内容是 KeySpace 指向的两个槽，所以
		// `GetEleOrderSize` 对叶子同样恒为 0。旧实现用
		// `GetEleOrderSize(QuestionTreeNode) > 0` 分流，把**每一个**参数
		// 叶子都判成"无子项"走下面的 else 分支，于是
		// `[PDL] unbound-leaf l1null=1 l1sz=0` 铺满日志、绑定永远做不成。
		//
		// 正确判据就是叶子对偶的定义：`Size == 0 && KeySpace != nullptr`。
		// 普通序则 `Size % sizeof(Element) == 0 && 子项数 > 0`。
			gPDConstructStep = 4;
			Element& TreeNode = GetEleOrder(Domain, QuestionTreeNode);
			bool IsOrder = (TreeNode.KeySpace != nullptr &&
				TreeNode.Size != 0 &&
				TreeNode.Size % sizeof(Element) == 0 &&
				GetEleOrderSize(TreeNode) > 0);
			if (IsOrder) {
			gPDConstructStep = 5;
			OrderSize = GetEleOrderSize(GetEleOrder(Domain, QuestionTreeNode));
			GetUIntElement(GetEleOrder(Domain, DomainUInt)) = OrderSize;
			gPDConstructStep = 51;
			UIntNewElementOrderFunction(GetEleOrder(Domain, DomainUInt), Range);
			gPDConstructStep = 52;
			for (midI = 0; midI < OrderSize; midI++){
				if (PDProbeOn()) {
					Element& It = GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), midI);
					printf("[PDD] item=%u null=%d ord=%d sz=%u itemsz=%u\n", midI,
						(int)NullElementSetTest(It, NullElementSet),
						(int)ElementOrderSetTest(It, ElementOrderSet),
						It.Size, GetEleOrderSize(It));
					fflush(stdout);
				}
				// 逐元素域指纹：多元素域走的是"每个元素一个叶子"的分支，
				// 这里能看到工厂产出被读回后究竟是不是空叶子（0B）。
				{
					// 逐节点配额：全局配额会被先跑的节点吃光
					static std::map<unsigned int, unsigned int> s_PdmByNode;
					unsigned int& s_Pdm = s_PdmByNode[PDZDiagLastAllotNode()];
					if (s_Pdm < 8) {
						s_Pdm++;
						gPDConstructStep = 53;
						Element& _It = GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), midI);
						// ★ 这两次取子槽必须验形状：`_It` 可能是**叶子对偶**
						// （`Size == 0`，内容在 `KeySpace` 指向的两个槽里），
						// 此时 `GetEleOrder(_It, 0)` 走的是野指针。
						// 实测 `[PDMX] seh code=0xC0000005 pdms=99 live=2 cst=53`
						// —— cst=53 就是这个诊断块内部，**崩溃是诊断自己造成的**，
						// 不是业务路径。这解释了为什么之前在外围加的所有守卫
						// 都不命中（它们根本没被执行到）。
						unsigned int _l0 = 0, _l1 = 0;
						if (_It.KeySpace != nullptr && GetEleOrderSize(_It) > 1) {
							_l0 = GetEleOrder(_It, 0).Size;
							_l1 = GetEleOrder(_It, 1).Size;
						}
						fprintf(stderr, "[PDLS] tree node=%u mi=%s i=%u it(%uB) l0(%uB) l1(%uB) qf=%p tn=%u%c",
							PDZDiagLastAllotNode(), PDZDiagLastAllotMI(), midI,
							_It.Size, _l0, _l1,
							// QFM 基址 + 参数树项数：两张 QFM 的地址空间重叠
							// （`end=6` 与 `end=8/10` 里都有 a=2），
							// 只按地址比对会把不同图的节点当成同一个，
							// 进而得出"同一节点前后项数不同"这种不成立的结论。
							// 带上 `qf=` 才能确认是不是同一张图。
							(void*)GetEleOrder(Domain, QuestionTreeNode).KeySpace,
							ElementOrderSetTest(GetEleOrder(Domain, QuestionTreeNode),
								ElementOrderSet) ?
								(unsigned)GetEleOrderSize(
									GetEleOrder(Domain, QuestionTreeNode)) : 0u,
							10);
						fflush(stderr);
					}
					gPDConstructStep = 54;
				}
				// 逐语句标记：`cst=5` 只说明崩在循环体内，无法区分
				// "取子项" 与 "取输出槽（递归实参求值）"。
				gPDConstructStep = 6;
				Element& ChildOut = GetEleOrder(Range, midI);
				gPDConstructStep = 7;
				GetEleOrder(DomainElement, QuestionTreeNode) |= GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), midI);
				gPDConstructStep = 8;
				RecursionQuestionNodeConstructMapDomainPollingDrivenFunction(DomainElement, ChildOut);
				gPDConstructStep = 9;
			}
		}
		else {
			gPDConstructStep = 10;
			// Empty leaf (unbound output slot): nothing to resolve, skip the
			// EES occupy/get pair entirely. Reading order slots on a null
			// KeySpace dereferences a null pointer.
			if (NullElementSetTest(GetEleOrder(Domain, QuestionTreeNode), NullElementSet)) {
				return true;
			}
			if (PDProbeOn()) {
				Element& Lf = GetEleOrder(Domain, QuestionTreeNode);
				Element& L0 = GetEleOrder(Lf, 0);
				Element& L1 = GetEleOrder(Lf, 1);
				printf("[PDD] leaf l0=");
				if (L0.KeySpace != nullptr)
					for (unsigned int bi = 0; bi < L0.Size && bi < 16; bi++)
						printf("%02X", (unsigned char)L0.KeySpace[bi]);
				printf("(%uB) l1=", L0.Size);
				if (L1.KeySpace != nullptr)
					for (unsigned int bi = 0; bi < L1.Size && bi < 16; bi++)
						printf("%02X", (unsigned char)L1.KeySpace[bi]);
				printf("(%uB)\n", L1.Size);
				fflush(stdout);
			}
			if (!NullElementSetTest(GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), 0), NullElementSet) &&
				!NullElementSetTest(GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), 1), NullElementSet)) {


				gPDConstructStep = 11;
				GetEleOrder(GetEleOrder(Domain, EESParameter), 0) |= GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), 0);
				GetEleOrder(GetEleOrder(Domain, EESParameter), 1) |= GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), 1);

				gPDConstructStep = 12;
				GetEleOrder(GetEleOrder(Domain, EESParameter), 2) |= GetEleOrder(Domain, EES);
				if (PDProbeOn()) { printf("[PDD] leaf get\n"); fflush(stdout); }
				gPDConstructStep = 13;
				try {
					gPDConstructStep = 14;
					GetMapElement(GetEleOrder(Domain, EESGetMap)).MapActive(
						GetEleOrder(Domain, EESParameter),
						Range
					);
					// 期一签出窗口修复：语境项被并发 PD 签出（槽已腾空
					// 未归还）时 Get 得空元素——空参数派发即 map 解引用
					// 空域 AV（TwoIntAdd/BuildKeyed 指纹）。上抛由
					// AllotPD 回退节点为 Tractable 下轮重试，此时不再
					// Occupy——未持槽不置占用标记，失败路径零副作用。
					if (NullElementSetTest(Range, NullElementSet)) {
						// 低频失败指纹：Get 取空的语境键字节——死 PD
						// 未归还的项（键名/占位数）可直接指认。
						Element& _t2 = GetEleOrder(Domain, QuestionTreeNode);
						Element& _k0 = GetEleOrder(_t2, 0);
						Element& _k1 = GetEleOrder(_t2, 1);
						extern unsigned int PDZDiagLastAllotNode();
						extern const char* PDZDiagLastAllotMI();
						int _occ = PDEmptyGetOccProbe(
							GetEleOrder(Domain, EESParameter));
						FILE* EF = nullptr; fopen_s(&EF, "svc_engine_crash.log", "a");
						if (EF) {
							fprintf(EF, "[PDD] empty-get node=%u mi=%s occ=%d k0sz=%u k1sz=%u k1=",
								PDZDiagLastAllotNode(), PDZDiagLastAllotMI(), _occ,
								_k0.Size, _k1.Size);
							if (_k1.KeySpace != nullptr) {
								for (unsigned int bi = 0; bi < _k1.Size && bi < 24; bi++) {
									fprintf(EF, "%02X", (unsigned char)_k1.KeySpace[bi]);
								}
							}
							fputc('\n', EF);
							fclose(EF);
						}
						Element ExcElement;
						throw ExcElement;
					}
					if (PDProbeOn()) { printf("[PDD] leaf occupy\n"); fflush(stdout); }
					GetMapElement(GetEleOrder(Domain, EESOccupyMap)).MapActive(
						GetEleOrder(Domain, EESParameter),
						GetEleOrder(Domain, EES)
					);
					// 签出成功即登记本 PD 持有权（以叶对缓冲地址为键）。
					PDHeldMark(GetEleOrder(Domain, QuestionTreeNode).KeySpace);
					// Fingerprint: which {context, name} leaf produced this value,
					// and what came back. Two leaves resolving to the same buffer
					// is what makes a primitive read an element instead of its
					// content - so the leaf identity, not just the result size,
					// has to be on the record.
					{
						// ★ 配额耗尽必须**显式说出来**。
						//
						// 旧写法只有 `if (s_Pdg < 60)`，配额用完后静默停止打印。
						// 后果是读数看起来像"某轮只解析出 7 个参数"，
						// 而实际是诊断不再打印了 —— 我据此把"第 3 轮起
						// 取不到第 8 项之后"当成真因排查了一整轮，
						// 把配额从 60 提到 400 后每轮都是完整的 10 项。
						//
						// 带计数上限的诊断**必须**在触顶时打一条墓碑，
						// 否则"数据不全"与"数据本就没有"无法区分。
						static unsigned int s_Pdg = 0;
						if (s_Pdg < 2000) {
							s_Pdg++;
							Element& TN = GetEleOrder(Domain, QuestionTreeNode);
							Element& K0 = GetEleOrder(TN, 0);
							Element& K1 = GetEleOrder(TN, 1);
							char H0[32] = { 0 }, H1[48] = { 0 };
							unsigned int P0 = 0, P1 = 0;
							if (K0.KeySpace != nullptr)
								for (unsigned int bi = 0; bi < K0.Size && bi < 8; bi++)
									P0 += (unsigned int)sprintf_s(H0 + P0, sizeof(H0) - P0,
										"%02X", (unsigned char)K0.KeySpace[bi]);
							if (K1.KeySpace != nullptr)
								for (unsigned int bi = 0; bi < K1.Size && bi < 20; bi++)
									P1 += (unsigned int)sprintf_s(H1 + P1, sizeof(H1) - P1,
										"%02X", (unsigned char)K1.KeySpace[bi]);
							fprintf(stderr, "[PDG] node=%u mi=%s k0=%s k1=%s got sz=%u ord=%d%c",
								PDZDiagLastAllotNode(), PDZDiagLastAllotMI(), H0, H1,
								Range.Size,
								ElementOrderSetTest(Range, ElementOrderSet) ? 1 : 0, 10);
							fflush(stderr);
						}
					}
					if (PDProbeOn()) {
						printf("[PDD] got sz=%u ord=%d", Range.Size,
							(int)ElementOrderSetTest(Range, ElementOrderSet));
						if (Range.KeySpace != nullptr && Range.Size == 2 * sizeof(Element)) {
							Element& C0 = ((Element*)Range.KeySpace)[0];
							Element& C1 = ((Element*)Range.KeySpace)[1];
							printf(" c0sz=%u c0ks=%d c1sz=%u c1ks=%d",
								C0.Size, (int)(C0.KeySpace != nullptr),
								C1.Size, (int)(C1.KeySpace != nullptr));
							if (C0.KeySpace != nullptr && C0.Size <= 16) {
								printf(" c0=");
								for (unsigned int bi = 0; bi < C0.Size; bi++)
									printf("%02X", (unsigned char)C0.KeySpace[bi]);
							}
							if (C1.KeySpace != nullptr && C1.Size <= 16) {
								printf(" c1=");
								for (unsigned int bi = 0; bi < C1.Size; bi++)
									printf("%02X", (unsigned char)C1.KeySpace[bi]);
							}
						}
						printf("%c", 10);
						fflush(stdout);
					}
				}
				catch (Element&) {
					if (PDProbeOn()) {
						using namespace EES_Base_Struct;
						Element& EESRef = GetEleOrder(Domain, EES);
						Element& SubOrd = GetEleOrder(EESRef, EESSubEES);
						Element& Key0 = GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), 0);
						Element EqP;
						NewOrderedPairFunction(EmptyElement, EqP);
						Element Bl;
						NewBoolElementFunction(EmptyElement, Bl);
						GetEleOrder(EqP, 0) |= Key0;
						for (unsigned int si = 0; si < GetEleOrderSize(SubOrd); si++) {
							GetEleOrder(EqP, 1) |= GetEleOrder(GetEleOrder(SubOrd, si), SubEESSuperIndex);
							ElementEqualFunction(EqP, Bl);
							if (GetBoolElement(Bl)) {
								Element& Store = GetEleOrder(GetEleOrder(SubOrd, si), SubEESEle);
								unsigned int PS = GetUIntElement(GetEleOrder(GetEleOrder(Store, 2), 2));
								unsigned int End2 = GetUIntElement(GetEleOrder(GetEleOrder(Store, 2), 5));
								printf("[PDD] ctx-subEES entries=%u\n", End2);
								for (unsigned int e = 0; e < End2 && e < 160; e++) {
									Element& K = GetEleOrder(GetEleOrder(GetEleOrder(Store, 1), e / PS), (e % PS) * 3);
									unsigned int HK = 0;
									if (K.KeySpace != nullptr && K.Size != 0)
										memcpy(&HK, K.KeySpace, K.Size < 4 ? K.Size : 4);
									printf("[PDD]  key%u=0x%X(%uB) ord=%d\n", e, HK, K.Size,
										(int)ElementOrderSetTest(K, ElementOrderSet));
								}
								break;
							}
						}
						ReleaseElementFunction(EmptyElement, EqP);
						ReleaseElementFunction(EmptyElement, Bl);
						fflush(stdout);
					}
					throw;
				}
			}
			else {
				// 未绑定叶指纹：leaf[0]=语境段 / leaf[1]=绑定信息——
				// 统计 stage-7 空叶来源（重部署实例语境绑定缺失?）。
				Element& _t = GetEleOrder(Domain, QuestionTreeNode);
				Element& _s0 = GetEleOrder(_t, 0);
				Element& _s1 = GetEleOrder(_t, 1);
				// `GetEleOrder(_t, 0)` re-reads `_t.KeySpace`, which the `|=`
				// below REPLACES (it overwrites the descriptor, it does not
				// fill in place). Binding `_s0`/`_s1` first and reading them
				// afterwards therefore reads through the OLD buffer - the
				// fingerprint always reported 0B even for a bound leaf.
				// Read the two slot sizes BEFORE touching the destination.
				unsigned int _s0sz = _s0.Size;
				unsigned int _s1sz = _s1.Size;
				extern unsigned int PDZDiagLastAllotNode();
				extern const char* PDZDiagLastAllotMI();
				// Mirror the unbound-leaf fingerprint to stderr: the crash log is
				// opened exclusively by the kernel and cannot be read from
				// outside, so a fingerprint only written there is unreadable
				// when it matters.
				{
					static unsigned int s_Pdl = 0;
					if (s_Pdl < 30) {
						s_Pdl++;
						// 叶子内字节：l0 是语境段、l1 是绑定信息名。只报"空/非空"
						// 无法区分"l1 根本没建"与"l1 建了但内容是空的"——后者在
						// 每个节点上都复现，指向工厂赋值而不是某个方案。
						fprintf(stderr, "[PDLS] unbound node=%u mi=%s l0(%uB) l1(%uB) leafsz=%u h0=%u%c",
							PDZDiagLastAllotNode(), PDZDiagLastAllotMI(),
							_s0sz, _s1sz, _t.Size,
							(_s0sz >= 4 && _s0.KeySpace != nullptr) ? *(unsigned int*)_s0.KeySpace : 0u, 10);
						fflush(stderr);
					}
				}
				FILE* LF = nullptr; fopen_s(&LF, "svc_engine_crash.log", "a");
				if (LF) {
					fprintf(LF, "[PDL] unbound-leaf node=%u mi=%s l0null=%d l1null=%d l1sz=%u l1=",
						PDZDiagLastAllotNode(), PDZDiagLastAllotMI(),
						(int)(_s0sz == 0),
						(int)(_s1sz == 0),
						_s1sz);
					if (_s1sz != 0 && _s1.KeySpace != nullptr) {
						for (unsigned int bi = 0; bi < _s1sz && bi < 16; bi++) {
							fprintf(LF, "%02X", (unsigned char)_s1.KeySpace[bi]);
						}
					}
					fputc('\n', LF);
					fclose(LF);
				}
				// 注：{0,{null,null}} 与 EmptyElement 字面量物理同构，
				// 此处不可抛异常——EmptyElement 参数本就经此路解析为空元素。
			}
		}

		return true;
	}

	Map RecursionQuestionNodeConstructMapDomainPollingDriven(&ElementOrderSet, &NullElementSet, RecursionQuestionNodeConstructMapDomainPollingDrivenFunction);;

	bool QuestionNodeDestructMapDomainPollingDrivenFunction(Element& Domain, Element& Range)
	{
		if (NullElementSetTest(GetEleOrder(Domain, 0), NullElementSet)) {
			return true;
		}

		using namespace RQNDCMDPD_Domain;
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = 6;

		Element DomainElement;
		UIntNewElementOrderFunction(UIntElement, DomainElement);

		GetEleOrder(DomainElement, QuestionTreeNode) |= GetEleOrder(Domain, 0);
		GetEleOrder(DomainElement, EES) |= GetEleOrder(GetEleOrder(Domain, 1), PD_EES);

		NewUIntElementFunction(EmptyElement, GetEleOrder(DomainElement, DomainUInt));

		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(DomainElement, EESParameter));

		Map* MapTest = &GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PD_Map), PD_EES_Map), PD_EES_Put));

		GetEleOrder(DomainElement, EESPutMap) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PD_Map), PD_EES_Map), PD_EES_Put);
		GetEleOrder(DomainElement, EESRelieveOccupyMap) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PD_Map), PD_EES_Map), PD_EES_RelieveOccupy);

		RecursionQuestionNodeDestructMapDomainPollingDrivenFunction(DomainElement, Range);

		ReleaseElementFunction(EmptyElement, GetEleOrder(DomainElement, EESParameter));
		ReleaseElementFunction(EmptyElement, GetEleOrder(DomainElement, DomainUInt));

		return true;
	}

	Map QuestionNodeDestructMapDomainPollingDriven(&ElementOrderSet, &ElementOrderSet, QuestionNodeDestructMapDomainPollingDrivenFunction);

	// Occupy-gate probe for the destruct write-back path: returns true
	// only when the {ctx,key} item is currently flagged occupied. A PD
	// whose construct failed mid-walk never occupied the trailing
	// leaves; its empty Range slots would otherwise be Put over the
	// live items (engine/BSDM/ACM/shared slots wiped -> every later
	// checkout throws -> permanent stall cascade).
	__declspec(noinline) static int PDOccupyHeldSEH(Element& Param, Element& Flag)
	{
		__try {
			GetOccupyElementEnvironmentSearcherFunction(Param, Flag);
			return 1;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
	}

	static bool PDOccupyHeld(Element& Param, Element& EES)
	{
		GetEleOrder(Param, 2) |= EES;
		Element Flag;
		// Flag must be a real bool element before GetOccupy: the SubEES
		// GetOccupy maps write GetBoolElement(Range) = *(bool*)KeySpace
		// directly. A fresh Element has KeySpace=null - the write AVs,
		// PDOccupyHeldSEH swallows it, Held is always false and every
		// empty-leaf write-back is skipped (stale dangling records for
		// ReleaseElement / empty-producing maps).
		NewBoolElementFunction(EmptyElement, Flag);
		int Ok;
		try { Ok = PDOccupyHeldSEH(Param, Flag); }
		catch (...) { Ok = 0; }
		bool Held = Ok &&
			Flag.KeySpace != nullptr && Flag.Size > 0 &&
			GetBoolElement(Flag);
		ReleaseElementFunction(EmptyElement, Flag);
		ZeroElementFunction(EmptyElement, GetEleOrder(Param, 2));
		return Held;
	}

	bool RecursionQuestionNodeDestructMapDomainPollingDrivenFunction(Element& Domain, Element& Range)
	{
		using namespace RQNDCMDPD_Domain;
		unsigned int midI;
		unsigned int OrderSize;

		if (GetEleOrder(Domain, QuestionTreeNode).Size  != 0) {

			Element DomainElement;

			GetUIntElement(GetEleOrder(Domain, DomainUInt)) = 6;

			UIntNewElementOrderFunction(GetEleOrder(Domain, DomainUInt), DomainElement);

			GetEleOrder(DomainElement, EES) |= GetEleOrder(Domain, EES);
			GetEleOrder(DomainElement, DomainUInt) |= GetEleOrder(Domain, DomainUInt);
			GetEleOrder(DomainElement, EESParameter) |= GetEleOrder(Domain, EESParameter);
			GetEleOrder(DomainElement, EESPutMap) |= GetEleOrder(Domain, EESPutMap);
			GetEleOrder(DomainElement, EESRelieveOccupyMap) |= GetEleOrder(Domain, EESRelieveOccupyMap);

			OrderSize = GetEleOrderSize(GetEleOrder(Domain, QuestionTreeNode));
			GetUIntElement(GetEleOrder(Domain, DomainUInt)) = OrderSize;
			for (midI = 0; midI < OrderSize; midI++) {
				GetEleOrder(DomainElement, QuestionTreeNode) |= GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), midI);
				RecursionQuestionNodeDestructMapDomainPollingDrivenFunction(DomainElement, GetEleOrder(Range, midI));
			}

			ReleaseElementFunction(EmptyElement, Range);
		}
		else {
			if (!NullElementSetTest(GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), 0), NullElementSet) &&
				!NullElementSetTest(GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), 1), NullElementSet)) {
				GetEleOrder(GetEleOrder(Domain, EESParameter), 0) |= GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), 0);
				GetEleOrder(GetEleOrder(Domain, EESParameter), 1) |= GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), 1);
				// 持有门控：只对构造期本 PD 真正 Occupy 成功的叶做
				// relieve/put（PDHeldTake 消费登记位）。项级占用标志
				// 单项布尔分不清"本 PD 持有"与"并发 PD 持有"——
				// 构造空 Get 抛出的 PD 若按项标志判定，会把别人
				// 持有的标志误清并把空 Range 写回项，共享槽一次
				// 写空即永久砖化（BCR 停滞实证）。Range 非空的叶
				// 同样按持有判定：非持有者的回写会顶掉持有者的值。
				PDHeldRec Held;
				bool Owned = PDHeldTakeRec(
					GetEleOrder(Domain, QuestionTreeNode).KeySpace, Held);
				if (!Owned) {
					// 构造中途失败/空 Get 抛出的 PD 未持有此叶——
					// 项级占用标志仍可能为真（他人持有），不可清。
					if (PDProbeOn()) { fprintf(stderr, "[RET] skip-notowned%c", 10); fflush(stderr); }
					return true;
				}
				if (PDProbeOn()) {
					Element& LK = GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), 1);
					fprintf(stderr, "[RET] relieve l1sz=%u rsz=%u%c", LK.Size, Range.Size, 10);
					fflush(stderr);
				}
				try {
					GetMapElement(GetEleOrder(Domain, EESRelieveOccupyMap)).MapActive(
						GetEleOrder(Domain, EESParameter),
						GetEleOrder(Domain, EES)
					);
				}
				catch (...) {
					if (PDProbeOn()) { fprintf(stderr, "[RET] relieve-throw%c", 10); fflush(stderr); }
					throw;
				}

				// Placeholder-clobber guard: a reader that checked out a
				// name-as-value placeholder ("InitResult " etc.) before a
				// producer Put the real value would clobber it on Put-back.
				// Drop the stale placeholder ONLY when the slot already
				// holds a newer value; otherwise keep the normal write-back
				// (items whose placeholder is their working value rely on it).
				{
					Element& LK = GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), 1);
					if (LK.KeySpace != nullptr && LK.Size > 0 &&
						Range.KeySpace != nullptr && Range.Size == LK.Size &&
						memcmp(Range.KeySpace, LK.KeySpace, LK.Size) == 0) {
						Element& EP = GetEleOrder(Domain, EESParameter);
						Element& VS = GetEleOrder(EP, 2);
						ZeroElementFunction(EmptyElement, VS);
						VS |= GetEleOrder(Domain, EES);
						Element Probe;
						ZeroElementFunction(EmptyElement, Probe);
						bool HasNewer = false;
						try {
							HasNewer = ReadElementEnvironmentSearcherFunction(EP, Probe) &&
								Probe.KeySpace != nullptr && Probe.Size > 0 &&
								!(Probe.Size == LK.Size &&
									memcmp(Probe.KeySpace, LK.KeySpace, LK.Size) == 0);
						}
						catch (...) { HasNewer = false; }
						ZeroElementFunction(EmptyElement, Probe);
						ZeroElementFunction(EmptyElement, VS);
						if (HasNewer) {
							if (PDProbeOn()) { fprintf(stderr, "[RET] skip-placeholder\n", 10); fflush(stderr); }
							ZeroElementFunction(EmptyElement, Range);
							return true;
						}
					}
				}

				{
					// 写回指纹：把叶键与写回值空/非空记入崩溃日志——
					// 空写回是共享槽砖化（BCR stall）的唯一通道。
					// 归因取持有登记里的真实节点 {addr,MI}。
					Element& _lk1 = GetEleOrder(GetEleOrder(Domain, QuestionTreeNode), 1);
					static std::mutex PDFpMtx;
					std::lock_guard<std::mutex> _plk(PDFpMtx);
					static FILE* WF = []() { FILE* T = nullptr; fopen_s(&T, "svc_engine_crash.log", "a"); return T; }();
					if (WF) {
						// 同时落到 stderr：崩溃日志每叶一行 fopen/fclose，
						// 与 [RTD]/[PDT] 的时间顺序需要同一路输出来对齐。
						fprintf(stderr, "[RETS] node=%u mi=%s rsz=%u ord=%d k1=",
							Held.Node, Held.MI, (unsigned)Range.Size,
							(int)ElementOrderSetTest(Range, ElementOrderSet));
						if (_lk1.KeySpace != nullptr) {
							for (unsigned int bi = 0; bi < _lk1.Size && bi < 12; bi++) {
								fprintf(stderr, "%02X", (unsigned char)_lk1.KeySpace[bi]);
							}
						}
						fputc(10, stderr);
						fflush(stderr);
						fprintf(WF, "[RET] put-back node=%u mi=%s rnull=%d rsz=%u k1=",
							Held.Node, Held.MI,
							(int)NullElementSetTest(Range, NullElementSet),
							Range.Size);
						if (_lk1.KeySpace != nullptr) {
							for (unsigned int bi = 0; bi < _lk1.Size && bi < 12; bi++) {
								fprintf(WF, "%02X", (unsigned char)_lk1.KeySpace[bi]);
							}
						}
if (Range.KeySpace != nullptr && Range.Size > 0) {
							fprintf(WF, " v=");
							for (unsigned int bi = 0; bi < Range.Size && bi < 8; bi++) {
								fprintf(WF, "%02X", (unsigned char)Range.KeySpace[bi]);
							}
						}
												fputc('\n', WF);
						fflush(WF);
					}
				}
				{
					static unsigned int s_WbIn = 0;
					if (s_WbIn < 40) {
						s_WbIn++;
						fprintf(stderr, "[WbIn] a=%u mi=%s rgsz=%u rgks=%d nullset=%d%c",
							Held.Node, Held.MI,
							(unsigned)Range.Size,
							Range.KeySpace != nullptr ? 1 : 0,
							(int)NullElementSetTest(Range, NullElementSet), 10);
						fflush(stderr);
					}
				}
				// null 写回禁写：项的空值与"被签出"在 Get 侧不可区分——
				// 一次 null Put 即永久砖化该槽（BCR/NC 停滞实证）。
				// occupy 不腾值槽，跳过写回即保留签出前的旧值；
				// 被 map 消耗移走的合法空值按"无新值"处理而非写 null。
				if (NullElementSetTest(Range, NullElementSet)) {
					// éæ¾ç±» mapï¼ReleaseElementï¼æ¯æ¾å¼è¾ç©ºåç´ ï¼å¿é¡»æ
					// ç©ºå¼ååè¯­å¢é¡¹ï¼å¦åé¡¹ä¿çå·²éæ¾çæ¬ç©ºæéï¼
					// åéé¢æ¿å¿«ç§è¯»å°éå¼ï¼æ°¸è¿çä¸å°âå®å¨éæ¾âï¼ã
					bool ForceZero = (Held.MI[0] != 0 && strcmp(Held.MI, "ReleaseElement") == 0);
					if (!ForceZero) {
						if (PDProbeOn()) { fprintf(stderr, "[RET] skip-null-put%c", 10); fflush(stderr); }
						return true;
					}
				}
				GetEleOrder(GetEleOrder(Domain, EESParameter), 2) &= Range;
				try {
					GetMapElement(GetEleOrder(Domain, EESPutMap)).MapActive(
						GetEleOrder(Domain, EESParameter),
						GetEleOrder(Domain, EES)
					);
				}
				catch (...) {
					if (PDProbeOn()) { fprintf(stderr, "[RET] put-throw%c", 10); fflush(stderr); }
					throw;
				}
				// ★ 写回完成即「输出就绪」：前驱门控按这个标志判定下游能不能跑。
				// 不标记的话，下游会把「节点已落定」当成「值已在 EES」，
				// 读到上一代的空值而不自知（实测 a=2 读 BCR 恒为 0）。
				{
					extern void PdZRoundMarkKeyReady(unsigned int Addr);
					extern bool PdZRoundKeyReady(unsigned int PreAddr);
					try { PdZRoundMarkKeyReady(Held.Node); } catch (...) {}
					// 标记后立即读回：标记明明调了而门控仍读到 rdy=0，
					// 说明两者看的不是同一张表（不同翻译单元各有一份
					// static），这正是本轮必须区分的一件事。
					bool Back = false;
					try { Back = PdZRoundKeyReady(Held.Node); } catch (...) {}
					fprintf(stderr, "[MKRDY] a=%u back=%d%c", Held.Node, (int)Back, 10);
					fflush(stderr);
				}
			}
		}

		return true;
	}

	Map RecursionQuestionNodeDestructMapDomainPollingDriven(&ElementOrderSet, &ElementOrderSet, RecursionQuestionNodeDestructMapDomainPollingDrivenFunction);

	// 派单执行（PDMain）内部阶段：1=enter 2=pre-construct 3=construct-done
	// 4=pre-active 5=active-done 6=return。无锁可读，供停摆归因。
	// 注意：**不能加 static**。KRS_Base 的 `__except` 过滤器要直接读它。
	// 过滤器里只能做纯数据访问——调用 `PollingDrivenMainStageGet()`
	// 这类跨模块函数会让整趟运行提前截断（实测日志停在第 5784 行、
	// `built=1` 归零）。读一个导出变量则没有这个问题。
	volatile unsigned int gPDMainStage = 0;
	void PollingDrivenMainStageSet(unsigned int S) { gPDMainStage = S; }
	unsigned int PollingDrivenMainStageGet() { return gPDMainStage; }

	bool PollingDrivenMainFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_Struct;
		Element& MIDbg = GetEleOrder(GetEleOrder(Range, PD_QuestionNode), MapInformation);
		// 阶段指纹（无锁可读）：AllotPD 派单后整进程可能停摆，外部唯一
		// 能区分"卡在构造参数 / 卡在算子执行"的就是这个 volatile。
		PollingDrivenMainStageSet(1);

		if (PDProbeOn()) {
			char PDTxt[80] = {0};
			if (MIDbg.KeySpace != nullptr && MIDbg.Size != 0) {
				unsigned int PDN = MIDbg.Size - 1 < 79 ? MIDbg.Size - 1 : 79;
				memcpy(PDTxt, MIDbg.KeySpace, PDN);
			}
			printf("[PDM] enter mi=%s\n", PDTxt);
			fflush(stdout);
			// dump SubEES key list of PD_EES
			Element& EESRef = GetEleOrder(Range, PD_EES);
			unsigned int SubN = GetEleOrder(EESRef, 1).Size / sizeof(Element);
			printf("[PDM] ees-subn=%u:", SubN);
			for (unsigned int subI = 0; subI < SubN && subI < 24; subI++) {
				Element& SE = GetEleOrder(GetEleOrder(GetEleOrder(EESRef, 1), subI), 0);
				unsigned int HV = 0;
				if (SE.KeySpace != nullptr && SE.Size >= 4) memcpy(&HV, SE.KeySpace, 4);
				else if (SE.KeySpace != nullptr && SE.Size != 0) memcpy(&HV, SE.KeySpace, SE.Size < 4 ? SE.Size : 4);
				printf(" %u:0x%X(%uB)", subI, HV, SE.Size);
			}
			printf("\n");
			fflush(stdout);
		}

		GetUIntElement(GetEleOrder(Range, PD_State)) = PD_Wait;

		try {
			PollingDrivenMainStageSet(2);
			QuestionNodeConstructMapPollingDrivenFunction(EmptyElement, Range);
			PollingDrivenMainStageSet(3);
			if (PDProbeOn()) { printf("[PDM] construct-ok\n"); fflush(stdout); }
			// 构造落地形状：`PD_MapElement` 三槽（操作数域 / 算子输出 / Map）。
			{
				Element& ME0 = GetEleOrder(Range, PD_MapElement);
				fprintf(stderr, "[PDT0] node=%u mi=%s mesz=%u nm=%u:",
					PDZDiagLastAllotNode(), PDZDiagLastAllotMI(),
					(unsigned)ME0.Size,
					ElementOrderSetTest(ME0, ElementOrderSet) ?
						(unsigned)GetEleOrderSize(ME0) : 0u);
				for (unsigned int mi = 0; mi < 3; mi++) {
					Element& TE = GetEleOrder(ME0, mi);
					fprintf(stderr, " [%u sz=%u ord=%d n=%u]", mi,
						(unsigned)TE.Size,
						(int)ElementOrderSetTest(TE, ElementOrderSet),
						ElementOrderSetTest(TE, ElementOrderSet) ?
							(unsigned)GetEleOrderSize(TE) : 0u);
				}
				fprintf(stderr, " rgsz=%u%c", (unsigned)Range.Size, 10);
				fflush(stderr);
			}
		}
		catch (std::exception& Ex) {
			if (PDProbeOn()) { printf("[PDM] construct-throw: %s\n", Ex.what()); fflush(stdout); }
			throw;
		}
		catch (...) {
			if (PDProbeOn()) { printf("[PDM] construct-throw-element\n"); fflush(stdout); }
			throw;
		}
		{
			Element& MapEleDbg = GetEleOrder(GetEleOrder(Range, PD_MapElement), 2);
		}

		// construct-stage null-domain gate: a fully empty resolved domain
		// is only legal for maps that declare NullElementSet (no-operand
		// maps); every other declaration means the operands failed to
		// materialize — throw so AllotPD reverts the node to Tractable
		// for bounded retry. The declared-set test was removed: several
		// maps declare a Domain set that does not match their actual
		// operand convention (BootstrapSetBool/ClearBool take a Bool
		// element despite NullElementSet; BootstrapInspireRearm takes a
		// 3-element order despite OrderedPairSet) — enforcing it rejected
		// legitimate nodes.
		{
			bool DomBad = false;
			try {
				Element& AM = GetEleOrder(Range, PD_MapElement);
				if (!NullElementSetTest(GetEleOrder(AM, 2), NullElementSet) &&
					NullElementSetTest(GetEleOrder(AM, 0), NullElementSet)) {
					Map* Mp = &GetMapElement(GetEleOrder(AM, 2));
					DomBad = Mp == nullptr || Mp->Domain != &NullElementSet;
				}
			}
			catch (...) { DomBad = false; }
			if (DomBad) {
				Element ExcElement;
				throw ExcElement;
			}
		}

		GetUIntElement(GetEleOrder(Range, PD_State)) = PD_Active;

		try {
			PollingDrivenMainStageSet(4);
			GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, PD_Map), PD_Thread_Map), PD_Thread_Active)).MapActive(
				GetEleOrder(Range, PD_MapElement),
				GetEleOrder(Range, PD_Thread)
			);
			PollingDrivenMainStageSet(5);
			// 交付瞬间指纹：`PD_MapElement` 是三个槽的 ActiveMap
			// （`[0]`=操作数域、`[1]`=算子输出、`[2]`=算子 Map）。
			// 必须同时打印三槽，否则「算子的 Range 到底是不是这一格」
			// 这件事根本无从判断——之前的打印只取一格，读数是
			// `thsz=1 n=0` 而写回却有 128B，两者无法对齐。
			{
				Element& ME = GetEleOrder(Range, PD_MapElement);
				fprintf(stderr, "[PDT] node=%u mi=%s mesz=%u nm=%u:",
					PDZDiagLastAllotNode(), PDZDiagLastAllotMI(),
					(unsigned)ME.Size,
					ElementOrderSetTest(ME, ElementOrderSet) ?
						(unsigned)GetEleOrderSize(ME) : 0u);
				for (unsigned int mi = 0; mi < 3; mi++) {
					Element& TE = GetEleOrder(ME, mi);
					fprintf(stderr, " [%u sz=%u ord=%d n=%u]", mi,
						(unsigned)TE.Size,
						(int)ElementOrderSetTest(TE, ElementOrderSet),
						ElementOrderSetTest(TE, ElementOrderSet) ?
							(unsigned)GetEleOrderSize(TE) : 0u);
				}
				fprintf(stderr, " rgsz=%u%c", (unsigned)Range.Size, 10);
				fflush(stderr);
			}
		}
		catch (...) {
			throw;
		}

		PollingDrivenMainStageSet(6);
		return true;
	}

	Map PollingDrivenMain(&NullElementSet, &PollingDrivenSet, PollingDrivenMainFunction);

	bool PollingDrivenComplateFunction(Element& Domain, Element& Range)
	{
		GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, PD_Map), PD_Thread_Map), PD_Thread_Release)).MapActive(
			EmptyElement,
			GetEleOrder(Range, PD_Thread)
		);

		GetUIntElement(GetEleOrder(Range, PD_State)) = PD_Processed;

		QuestionNodeDestructMapPollingDrivenFunction(EmptyElement, Range);

		return true;
	}

	Map PollingDrivenComplate(&NullElementSet, &PollingDrivenSet, PollingDrivenComplateFunction);

	bool PollingDrivenComplateTestFunction(Element& Domain, Element& Range)
	{
		return GetMapElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, PD_Map), PD_Thread_Map), PD_Thread_Test)).MapActive(
			GetEleOrder(Domain, PD_Thread),
			Range
		);
	}

	Map PollingDrivenComplateTest(&PollingDrivenSet, &BoolSet, PollingDrivenComplateTestFunction);

	bool ReleasePollingDrivenFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, PD_State));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, PD_MapElement));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, PD_Map));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleasePollingDriven(&NullElementSet, &PollingDrivenSet, ReleasePollingDrivenFunction);

	using namespace PollingDrivenManager_Struct;

	bool PollingDrivenManagerTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (ElementOrderSetTest(GetEleOrder(Ele, PDOrderParameter), ElementOrderSet)) {
					if (GetEleOrderSize(GetEleOrder(Ele, PDOrderParameter)) == 5) {
						if (UIntSetTest(GetEleOrder(GetEleOrder(Ele, PDOrderParameter), PDOrderPageSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, PDOrderParameter), PDOrderExpandSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, PDOrderParameter), PDOrderRetainSize), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, PDOrderParameter), PDOrderEnd), UIntSet) &&
							UIntSetTest(GetEleOrder(GetEleOrder(Ele, PDOrderParameter), PDOrderEmptySize), UIntSet)) {
							return true;
						}
					}
				}
			}
		}

		return false;
	}

	Set PollingDrivenManager(EmptyElement, PollingDrivenManagerTest);

	bool NewPollingDrivenManagerFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		GetUIntElement(UIntElement) = 5;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, PDOrderParameter));

		{
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderPageSize));
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderExpandSize));
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderRetainSize));
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEnd));
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEmptySize));
			GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderPageSize)) = 16;
			GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderExpandSize)) = 3;
			GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderRetainSize)) = 2;
			GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEnd)) = 0;
			GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEmptySize)) = 0;
		}

		return true;
	}

	Map NewPollingDrivenManager(&NullElementSet, &NullElementSet, NewPollingDrivenManagerFunction);

	bool ReadPollingDrivenManagerFunction(Element& Domain, Element& Range)
	{
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PDOrderParameter), PDOrderPageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PDOrderParameter), PDOrderEnd));
		unsigned int Address = GetUIntElement(GetEleOrder(Domain, 0));

		if (Address >= End) {
			Element ExcElement;
			throw ExcElement;
		}

		Range |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), PDOrder), Address / PageSize), Address % PageSize);

		return true;
	}

	Map ReadPollingDrivenManager(&OrderedPairSet, &NullElementSet, ReadPollingDrivenManagerFunction);

	bool RecursionPollingDrivenNodeOccupyTestFunction(Element& Domain, Element& Range)
	{
		if (GetEleOrder(Domain, 0).Size == 0) {
			if (GetEleOrder(GetEleOrder(Domain, 0), 0).Size == 0) {
				return true;
			}
			else {
				GetEleOrder(GetEleOrder(Domain, 3), 0) |= GetEleOrder(GetEleOrder(Domain, 0), 0);
				GetEleOrder(GetEleOrder(Domain, 3), 1) |= GetEleOrder(GetEleOrder(Domain, 0), 1);
				GetEleOrder(GetEleOrder(Domain, 3), 2) |= GetEleOrder(Domain, 1);
				GetOccupyElementEnvironmentSearcherFunction(GetEleOrder(Domain, 3), GetEleOrder(Domain, 4));

				if (GetBoolElement(GetEleOrder(Domain, 4)) == true) {
					GetBoolElement(Range) = true;
				}
			}
		}
		else {
			unsigned int midI;

			Element ParaOrder;
			GetUIntElement(GetEleOrder(Domain, 3)) = 4;
			UIntNewElementOrderFunction(GetEleOrder(Domain, 3), ParaOrder);

			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, 0)); midI++) {
				GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(Domain, 0), midI);
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 1);
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, 2);
				GetEleOrder(ParaOrder, 3) |= GetEleOrder(Domain, 3);
				RecursionPollingDrivenNodeOccupyTestFunction(ParaOrder, Range);

				if (GetBoolElement(Range) == true) {
					break;
				}
			}
		}

		return true;
	}

	Map RecursionPollingDrivenNodeOccupyTest(&ElementOrderSet, &BoolSet, RecursionPollingDrivenNodeOccupyTestFunction);

	bool PollingDrivenNodeOccupyTestFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_Struct;

		GetBoolElement(Range) = false;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ParaOrder;
		GetUIntElement(UIntElement) = 4;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element RecursionParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, RecursionParaOrder);

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(Domain, 0), DomainTree);
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 1);
		GetEleOrder(ParaOrder, 2) |= UIntElement;
		GetEleOrder(ParaOrder, 3) |= RecursionParaOrder;
		RecursionPollingDrivenNodeOccupyTestFunction(ParaOrder, Range);

		if (GetBoolElement(Range) == true) {
			return true;
		}

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(Domain, 0), RangeTree);
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 1);
		GetEleOrder(ParaOrder, 2) |= UIntElement;
		GetEleOrder(ParaOrder, 3) |= RecursionParaOrder;
		RecursionPollingDrivenNodeOccupyTestFunction(ParaOrder, Range);

		return true;
	}

	Map PollingDrivenNodeOccupyTest(&OrderedPairSet, &BoolSet, PollingDrivenNodeOccupyTestFunction);

	bool RecursionPollingDrivenNodeOccupyFunction(Element& Domain, Element& Range)
	{
		if (GetEleOrder(Domain, 0).Size == 0) {
			if (GetEleOrder(GetEleOrder(Domain, 0), 0).Size == 0) {
				return true;
			}
			else {
				GetEleOrder(GetEleOrder(Domain, 2), 0) |= GetEleOrder(GetEleOrder(Domain, 0), 0);
				GetEleOrder(GetEleOrder(Domain, 2), 1) |= GetEleOrder(GetEleOrder(Domain, 0), 1);
				OccupyElementEnvironmentSearcherFunction(GetEleOrder(Domain, 2), Range);
			}

			return true;
		}
		else {
			Element ParaOrder;
			GetUIntElement(GetEleOrder(GetEleOrder(Domain, 1), 2)) = 3;
			UIntNewElementOrderFunction(GetEleOrder(GetEleOrder(Domain, 1), 2), ParaOrder);

			unsigned int midI;
			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, 0)); midI++) {
				GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(Domain, 0), midI);
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 1);
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, 2);
				RecursionPollingDrivenNodeOccupyFunction(ParaOrder, Range);
			}
		}

		return true;
	}

	Map RecursionPollingDrivenNodeOccupy(&ElementOrderSet, &ElementEnvironmentSearcher, RecursionPollingDrivenNodeOccupyFunction);

	bool PollingDrivenNodeOccupyFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element RecursionParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, RecursionParaOrder);

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, DomainTree);
		GetEleOrder(ParaOrder, 1) |= UIntElement;
		GetEleOrder(ParaOrder, 2) |= RecursionParaOrder;
		RecursionPollingDrivenNodeOccupyFunction(ParaOrder, Range);

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, RangeTree);
		GetEleOrder(ParaOrder, 1) |= UIntElement;
		GetEleOrder(ParaOrder, 2) |= RecursionParaOrder;
		RecursionPollingDrivenNodeOccupyFunction(ParaOrder, Range);

		return true;
	}

	Map PollingDrivenNodeOccupy(&QuestionNodeSet, &ElementEnvironmentSearcher, PollingDrivenNodeOccupyFunction);

	bool RecursionPollingDrivenNodeRelieveOccupyFunction(Element& Domain, Element& Range)
	{
		if (GetEleOrder(Domain, 0).Size == 0) {
			if (GetEleOrder(GetEleOrder(Domain, 0), 0).Size == 0) {
				return true;
			}
			else {
				GetEleOrder(GetEleOrder(Domain, 2), 0) |= GetEleOrder(GetEleOrder(Domain, 0), 0);
				GetEleOrder(GetEleOrder(Domain, 2), 1) |= GetEleOrder(GetEleOrder(Domain, 0), 1);
				RelieveOccupyElementEnvironmentSearcherFunction(GetEleOrder(Domain, 2), Range);
			}
		}
		else {
			Element ParaOrder;
			GetUIntElement(GetEleOrder(Domain, 1)) = 3;
			UIntNewElementOrderFunction(GetEleOrder(Domain, 1), ParaOrder);

			unsigned int midI;
			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Domain, 0)); midI++) {
				GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(Domain, 0), midI);
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, 1);
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, 2);
				RecursionPollingDrivenNodeRelieveOccupyFunction(ParaOrder, Range);
			}
		}

		return true;
	}

	Map RecursionPollingDrivenNodeRelieveOccupy(&ElementOrderSet, &ElementEnvironmentSearcher, RecursionPollingDrivenNodeRelieveOccupyFunction);

	bool PollingDrivenNodeRelieveOccupyFunction(Element& Domain, Element& Range)
	{
		using namespace QuestionNode_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element RecursionParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, RecursionParaOrder);

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, DomainTree);
		GetEleOrder(ParaOrder, 1) |= UIntElement;
		GetEleOrder(ParaOrder, 2) |= RecursionParaOrder;
		RecursionPollingDrivenNodeRelieveOccupyFunction(ParaOrder, Range);

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, RangeTree);
		GetEleOrder(ParaOrder, 1) |= UIntElement;
		GetEleOrder(ParaOrder, 2) |= RecursionParaOrder;
		RecursionPollingDrivenNodeRelieveOccupyFunction(ParaOrder, Range);

		return true;
	}

	Map PollingDrivenNodeRelieveOccupy(&QuestionNodeSet, &ElementEnvironmentSearcher, PollingDrivenNodeRelieveOccupyFunction);

	bool AddPollingDrivenManagerFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;

		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderPageSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEnd));
		unsigned int ExpandSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderExpandSize));
		unsigned int OrderSize = GetEleOrderSize(GetEleOrder(Range, PDOrder));

		// 空槽复用回收（与 ExpandQuestionFlowMap 同策）：EmptySize>0 说明
		// 存在已摘除空槽——先复用再扩尾，End 仅在无洞时增长；槽内 PD
		// 元素地址永不搬迁，管理器外视图零失效面。
		unsigned int EmptySize = GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEmptySize));
		if (EmptySize > 0 && End > 0 && PageSize > 0) {
			for (midI = 0; midI < End; midI++) {
				Element& Slot = GetEleOrder(GetEleOrder(GetEleOrder(Range, PDOrder), midI / PageSize), midI % PageSize);
				if (NullElementSetTest(Slot, NullElementSet)) {
					Slot &= Domain;
					GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEmptySize))--;
					return true;
				}
			}
			// 账本与实况不符：校正后走尾部追加路径。
			GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEmptySize)) = 0;
		}

		unsigned int AimSize = OrderSize + ExpandSize;

		if (End % PageSize == 0 &&
			End / PageSize == GetEleOrderSize(GetEleOrder(Range, PDOrder))) {
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element EleOrder;

			GetUIntElement(UIntElement) = AimSize;
			UIntNewElementOrderFunction(UIntElement, EleOrder);

			for (midI = 0; midI < OrderSize; midI++) {
				GetEleOrder(EleOrder, midI) &= GetEleOrder(GetEleOrder(Range, PDOrder), midI);
			}

			GetUIntElement(UIntElement) = PageSize;
			for (midI; midI < AimSize; midI++) {
				UIntNewElementOrderFunction(UIntElement, GetEleOrder(EleOrder, midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, PDOrder));
			GetEleOrder(Range, PDOrder) &= EleOrder;
		}

		GetEleOrder(GetEleOrder(GetEleOrder(Range, PDOrder), End / PageSize), End % PageSize) &= Domain;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEnd))++;

		return true;
	}

	Map AddPollingDrivenManager(&PollingDrivenSet, &PollingDrivenManager, AddPollingDrivenManagerFunction);

	bool RemovePollingDrivenManagerFunction(Element& Domain, Element& Range)
	{
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderPageSize));
		unsigned int AimAddress = GetUIntElement(Domain);
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEnd));

		if (AimAddress >= End) {
			Element ExcElement;
			throw ExcElement;
		}
		
		ReleasePollingDrivenFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, PDOrder), AimAddress / PageSize), AimAddress % PageSize));
		GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEmptySize))++;

		return true;
	}

	Map RemovePollingDrivenManager(&UIntSet, &PollingDrivenManager, RemovePollingDrivenManagerFunction);

	bool DefragmentPollingDrivenManagerFunction(Element& Domain, Element& Range)
	{
		unsigned int midI, midJ;
		unsigned int OrderSize = GetEleOrderSize(GetEleOrder(Range, PDOrder));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderPageSize));
		unsigned int RetainSize = GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderRetainSize));
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEnd));
		unsigned int EmptySize = GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEmptySize));

		unsigned int AimSize;
		bool SwapState;

		if (End == 0) {
			Element ExcElement;
			throw ExcElement;
		}

		for (midI = 0; midI < End; midI++) {
			SwapState = true;
			for (midJ = End - 1; midJ > 0; midJ--) {
				if (!NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, PDOrder), midJ / PageSize), midJ % PageSize), NullElementSet) &&
					NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(Range, PDOrder), (midJ - 1) / PageSize), (midJ - 1) % PageSize), NullElementSet)) {
					SwapElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Range, PDOrder), midJ / PageSize), midJ % PageSize),
						GetEleOrder(GetEleOrder(GetEleOrder(Range, PDOrder), (midJ - 1) / PageSize), (midJ - 1) % PageSize));
					SwapState = false;
				}
			}
			if (SwapState) {
				break;
			}
		}

		// 全空时 (End-EmptySize-1) 无符号下溢成天量——按 0 活槽处理：
		// AimSize=RetainSize（必然 < OrderSize 时截页），末尾 End/EmptySize
		// 归零完成全空池复位。
		unsigned int LiveSize = End - EmptySize;
		AimSize = LiveSize == 0 ? RetainSize
			: (LiveSize - 1) / PageSize + RetainSize;
		if (AimSize < OrderSize) {
			Element ElementOrder;
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			GetUIntElement(UIntElement) = AimSize;
			UIntNewElementOrderFunction(UIntElement, ElementOrder);

			for (midI = 0; midI < AimSize; midI++) {
				GetEleOrder(ElementOrder, midI) &= GetEleOrder(GetEleOrder(Range, PDOrder), midI);
			}
			for (midI; midI < OrderSize; midI++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDOrder), midI));
			}

			GetEleOrder(Range, PDOrder) &= ElementOrder;
		}

		GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEnd)) = End - EmptySize;
		GetUIntElement(GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEmptySize)) = 0;

		return true;
	}

	Map DefragmentPollingDrivenManager(&NullElementSet, &PollingDrivenManager, DefragmentPollingDrivenManagerFunction);

	bool ReleasePollingDrivenManagerFunction(Element& Domain, Element& Range)
	{
		{
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderPageSize));
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderExpandSize));
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderRetainSize));
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEnd));
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, PDOrderParameter), PDOrderEmptySize));
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, PDOrderParameter));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleasePollingDrivenManager(&NullElementSet, &PollingDrivenManager, ReleasePollingDrivenManagerFunction);
}
