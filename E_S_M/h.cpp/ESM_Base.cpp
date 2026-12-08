#include <cstdio>
#include <cstdlib>
#include"ESM_Base.h"
#include"Exception.h"

namespace Q_A {
	static bool ESM_DiagOn()
	{
		static int On = -1;
		if (On < 0) {
			char* E = nullptr; size_t L = 0;
			_dupenv_s(&E, &L, "QA_DIAG");
			On = (E != nullptr && E[0] != '0') ? 1 : 0;
			free(E);
		}
		return On != 0;
	}

	Element EmptyElement(0, 0);

	bool SetSetTest(Element& Ele, Set& S)
	{
		return Ele.Size == sizeof(Set);
	}

	Set SetSet(EmptyElement, SetSetTest);

	bool MapSetTest(Element& Ele, Set& S)
	{
		return Ele.Size == sizeof(Map);
	}

	Set MapSet(EmptyElement, MapSetTest);

	bool UniversalSetTest(Element& Ele, Set& S)
	{
		return true;
	}

	Set UniversalSet(EmptyElement, UniversalSetTest);

	bool NullSetTest(Element& Ele, Set& S)
	{
		return false;
	}

	Set NullSet(EmptyElement, NullSetTest);

	bool NullElementSetTest(Element& Ele, Set& S)
	{
		return Ele.Size == 0 && Ele.KeySpace == nullptr;
	}

	Set NullElementSet(EmptyElement, NullElementSetTest);

	bool OrderedPairTest(Element& Ele, Set& S)
	{
		return Ele.Size == sizeof(Element) * 2;
	}

	Set OrderedPairSet(EmptyElement, OrderedPairTest);

	bool NewOrderedPairFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);
		return true;
	}

	Map NewOrderedPair(&NullElementSet, &NullElementSet, NewOrderedPairFunction);

	bool CopyOrderedPairFunction(Element& Domain, Element& Range)
	{
		Range.Size = sizeof(Element) * 2;
		Range.KeySpace = new char[Range.Size];
		if (Range.KeySpace == nullptr) {
			throw Element(ExceptionCode::MemoryOut, nullptr);
		}
		try {
			CopyElementFunction(GetEleOrder(Domain, 0), GetEleOrder(Range, 0));
			CopyElementFunction(GetEleOrder(Domain, 1), GetEleOrder(Range, 1));
		}
		catch (Element& midException) {
			throw Element(ExceptionCode::MapError, nullptr);
		}
		return true;
	}

	Map CopyOrderedPair(&OrderedPairSet, &NullElementSet, CopyOrderedPairFunction);

	bool PutPairFirstElementFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, 0), NullElementSet)) {
			throw Element(ExceptionCode::RezeroElement, nullptr);
		}
		GetEleOrder(Range, 0) &= Domain;
		return true;
	}

	Map PutPairFirstElement(&UniversalSet, &OrderedPairSet, PutPairFirstElementFunction);

	bool PutPairSecoundElementFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, 1), NullElementSet)) {
			throw Element(ExceptionCode::RezeroElement, nullptr);
		}
		GetEleOrder(Range, 1) &= Domain;
		return true;
	}

	Map PutPairSecoundElement(&UniversalSet, &OrderedPairSet, PutPairSecoundElementFunction);

	bool GetPairFirstElementFunction(Element& Domain, Element& Range)
	{
		Range &= GetEleOrder(Domain,0);
		return true;
	}

	Map GetPairFirstElement(&OrderedPairSet, &UniversalSet, GetPairFirstElementFunction);

	bool GetPairSecoundElementFunction(Element& Domain, Element& Range) 
	{ 
		Range &= GetEleOrder(Domain, 1);
		return true;
	}

	Map GetPairSecoundElement(&OrderedPairSet, &UniversalSet, GetPairSecoundElementFunction);

	bool UIntSetTest(Element& Ele, Set& S)
	{
		return Ele.Size == sizeof(unsigned int);
	}

	Set UIntSet(EmptyElement, UIntSetTest);

	bool NewUIntElementFunction(Element& Domain, Element& Range)
	{
		Range.Size = sizeof(unsigned int);
		Range.KeySpace = new char[Range.Size];
		if (Range.KeySpace == nullptr) {
			throw Element(ExceptionCode::MemoryOut, nullptr);
		}
		GetUIntElement(Range) = 0;
		return true;
	}

	Map NewUIntElement(&NullElementSet, &NullElementSet, NewUIntElementFunction);

	bool UIntSuccessorFunction(Element& Domain, Element& Range)
	{
		GetUIntElement(Range) = GetUIntElement(Domain) + 1;
		return true;
	}

	Map UIntSuccessor(&UIntSet, &UIntSet, UIntSuccessorFunction);

	bool ResizeElementFunction(Element& Domain, Element& Range)
	{
		Range.Size = GetUIntElement(Domain);
		Range.KeySpace = new char[Range.Size];
		if (Range.KeySpace == nullptr) {
			throw Element(ExceptionCode::MemoryOut, nullptr);
		}
		return true;
	}

	Map ResizeElement(&UIntSet, &NullElementSet, ResizeElementFunction);

	bool ReleaseElementFunction(Element& Domain, Element& Range)
	{
		if (Range.Size != 0 && Range.KeySpace != nullptr) {
			delete[] Range.KeySpace;
		}
		Range.Size = 0;
		Range.KeySpace = nullptr;
		return true;
	}

	Map ReleaseElement(&NullElementSet, &UniversalSet, ReleaseElementFunction);

	bool ZeroElementFunction(Element& Domain, Element& Range)
	{
		Range.Size = 0;
		Range.KeySpace = nullptr;
		return true;
	}

	Map ZeroElement(&NullElementSet, &UniversalSet, ZeroElementFunction);

	bool CopyElementFunction(Element& Domain, Element& Range)
	{
		// Diagnostic: CopyElement writes Range in place, so whether the result
		// reaches the declared output slot depends entirely on what the engine
		// passed as Range. Printing both shapes is the only way to tell "the
		// copy did not run" from "the copy ran into a detached element".
		//
		// 结论（2026-11-27 实测）：域是 {ctx|node|param} 序时，ESM 在调用算子前
		// 已把它解析成一层"值元素"，本函数再按 Element 结构逐字节复制，输出槽
		// 拿到的是 {Size, 指针, 引用计数} —— "元素的元素"。实测 KBProbeE：
		// Mid=UInt(2) 4 字节 → Cp 得 Size 字段=4 → Out 得 Size 字段=16。
		// 这与链/调度无关，是语义：CopyElement 复制元素本身，取值该用
		// UIntCopy 或先物化成 UInt。
		if (ESM_DiagOn()) {
			static unsigned int s_CopyProbe = 0;
			if (s_CopyProbe < 200) {
				s_CopyProbe++;
				fprintf(stderr, "[COPYN] dom sz=%u ks=%d rng sz=%u ks=%d&rng=%p&dom=%p empty=%d%c",
					Domain.Size, Domain.KeySpace != nullptr ? 1 : 0,
					Range.Size, Range.KeySpace != nullptr ? 1 : 0,
					(void*)&Range, (void*)&Domain,
					(&Range == &EmptyElement) ? 1 : 0, 10);
				fflush(stderr);
			}
		}

		Range.Size = Domain.Size;
		if (Domain.Size == 0) {
			Range.KeySpace = nullptr;
			return true;
		}
		Range.KeySpace = new char[Domain.Size];
		if (Range.KeySpace == nullptr) {
			throw Element(ExceptionCode::MemoryOut, nullptr);
		}
		for (unsigned int midI = 0; midI < Domain.Size; midI++) {
			Range.KeySpace[midI] = Domain.KeySpace[midI];
		}
		return true;
	}

	Map CopyElement(&UniversalSet, &NullElementSet, CopyElementFunction);

	bool SwapElementFunction(Element& Domain, Element& Range)
	{
		Element midEle;
		midEle |= Range;
		Range |= Domain;
		Domain |= midEle;
		ZeroElementFunction(EmptyElement, midEle);
		return true;
	}

	Map SwapElement(&UniversalSet, &UniversalSet, SwapElementFunction);

	bool QuoteElementFunction(Element& Domain, Element& Range)
	{
		Range |= Domain;
		return true;
	}

	Map QuoteElement(&UniversalSet, &NullElementSet, QuoteElementFunction);

	bool CareElementFunction(Element& Domain, Element& Range)
	{
		Range &= Domain;
		return true;
	}

	Map CareElement(&UniversalSet, &NullElementSet, CareElementFunction);

	bool ActiveMapSetTest(Element& Ele, Set& S)
	{
		if (Ele.Size != sizeof(Element) * 3) {
			return false;
		}
		if (GetEleOrder(Ele, 2).Size != sizeof(Map)) {
			return false;
		}
		return GetMapElement(GetEleOrder(Ele,2)).Domain->TestFunction(GetEleOrder(Ele, 0),
			*GetMapElement(GetEleOrder(Ele, 2)).Domain) &&
			GetMapElement(GetEleOrder(Ele, 2)).Range->TestFunction(GetEleOrder(Ele, 1),
				*GetMapElement(GetEleOrder(Ele, 2)).Range);
	}

	Set ActiveMapSet(EmptyElement, ActiveMapSetTest);

	bool ActiveMapExecuteFunction(Element& Domain, Element& Range)
	{
		return GetMapElement(GetEleOrder(Range, 2)).MapActive(GetEleOrder(Range, 0),GetEleOrder(Range, 1));
	}

	Map ActiveMapExecute(&NullElementSet, &ActiveMapSet, ActiveMapExecuteFunction);

	bool NewActiveMapFunction(Element& Domain, Element& Range)
	{
		Range.Size = sizeof(Element) * 3;
		Range.KeySpace = new char[Range.Size];
		if (Range.KeySpace == nullptr) {
			throw Element(ExceptionCode::MemoryOut, nullptr);
		}
		GetEleOrder(Range, 0).Size = 0;
		GetEleOrder(Range, 0).KeySpace = nullptr;
		GetEleOrder(Range, 1).Size = 0;
		GetEleOrder(Range, 1).KeySpace = nullptr;
		GetEleOrder(Range, 2) |= Domain;
		return true;
	}

	Map NewActiveMap(&MapSet, &NullElementSet, NewActiveMapFunction);

	bool CharSetTest(Element& Ele, Set& S)
	{
		return Ele.Size == sizeof(char);
	}

	Set CharSet(EmptyElement, CharSetTest);

	bool NewCharElementFunction(Element& Domain, Element& Range)
	{
		Range.Size = sizeof(char);
		Range.KeySpace = new char[1];
		if (Range.KeySpace == nullptr) {
			throw Element(ExceptionCode::MemoryOut, nullptr);
		}

		GetCharElement(Range) = 0;

		return true;
	}

	Map NewCharElement(&NullElementSet, &NullElementSet, NewCharElementFunction);

	bool CharZeroFunction(Element& Domain, Element& Range)
	{
		GetCharElement(Range) = '\0';
		return true;
	}

	Map CharZero(&NullElementSet, &CharSet, CharZeroFunction);

	bool CharNextFunction(Element& Domain, Element& Range)
	{
		return GetCharElement(Range)++;
	}

	Map CharNext(&NullElementSet, &CharSet, CharNextFunction);

	bool ElementOrderSetTest(Element& Ele, Set& S)
	{
		return Ele.Size % sizeof(Element) == 0;
	}

	Set ElementOrderSet(EmptyElement, ElementOrderSetTest);

	bool ElementOrderationFunction(Element& Domain, Element& Range)
	{
		Element midElement;
		midElement.Size = sizeof(Element);
		midElement.KeySpace = new char[midElement.Size];
		if (midElement.KeySpace == nullptr) {
			throw Element(ExceptionCode::MemoryOut, nullptr);
		}
		GetEleOrder(midElement, 0) &= Range;
		Range &= midElement;
		return true;
	}

	Map ElementOrderation(&NullElementSet, &UniversalSet, ElementOrderationFunction);

	bool ElementOrderMergeFunction(Element& Domain, Element& Range)
	{
		unsigned int AimSize = (GetEleOrder(Domain, 0).Size + GetEleOrder(Domain, 1).Size) / sizeof(Element);
		unsigned int OrderSize;
		unsigned int midI, Index;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = AimSize;

		UIntNewElementOrderFunction(UIntElement, Range);

		OrderSize = GetEleOrder(Domain, 0).Size / sizeof(Element);
		for (midI = 0, Index = 0; midI < OrderSize; midI++, Index++) {
			GetEleOrder(Range, Index) &= GetEleOrder(GetEleOrder(Domain, 0), midI);
		}

		OrderSize = GetEleOrder(Domain, 1).Size / sizeof(Element);
		for (midI = 0, Index; midI < OrderSize; midI++, Index++) {
			GetEleOrder(Range, Index) &= GetEleOrder(GetEleOrder(Domain, 1), midI);
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Domain, 0));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Domain, 1));

		return false;
	}

	Map ElementOrderMerge(&OrderedPairSet, &NullElementSet, ElementOrderMergeFunction);

	bool ElementOrderIndexPairSetTest(Element& Ele, Set& S)
	{
		if (OrderedPairTest(Ele, OrderedPairSet)) {
			if (UIntSetTest(GetEleOrder(Ele,1),UIntSet)) {
				return true;
			}
		}
		return false;
	}

	Set ElementOrderIndexPairSet(EmptyElement, ElementOrderIndexPairSetTest);

	bool UIntNewElementOrderFunction(Element& Domain, Element& Range)
	{
		Range.Size = sizeof(Element) * GetUIntElement(Domain);
		if (Range.Size == 0) {
			Range.KeySpace = nullptr;
			return true;
		}
		Range.KeySpace = new char[Range.Size];
		if (Range.KeySpace == nullptr) {
			throw Element(ExceptionCode::MemoryOut, nullptr);
		}
		for (unsigned int midI = 0; midI < GetUIntElement(Domain); midI++) {
			ZeroElementFunction(EmptyElement, GetEleOrder(Range, midI));
		}
		return true;
	}

	Map UIntNewElementOrder(&UIntSet, &NullElementSet, UIntNewElementOrderFunction);
	
	bool UIntGetElementOrderFunction(Element& Domain, Element& Range)
	{
		Range &= GetEleOrder(GetEleOrder(Domain, 0), GetUIntElement(GetEleOrder(Domain, 1)));
		return true;
	}

	Map UIntGetElementOrder(&ElementOrderIndexPairSet, &NullElementSet, UIntGetElementOrderFunction);

	bool UIntGetQuoteElementOrderFunction(Element& Domain, Element& Range)
	{
		Range |= GetEleOrder(GetEleOrder(Domain, 0), GetUIntElement(GetEleOrder(Domain, 1)));;
		return true;
	}

	Map UIntGetQuoteElementOrder(&ElementOrderIndexPairSet, &NullElementSet, UIntGetQuoteElementOrderFunction);

	bool UIntPutElementOrderFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, GetUIntElement(GetEleOrder(Domain, 1))), NullElementSet)) {
			throw Element(ExceptionCode::RezeroElement, nullptr);
		}

		GetEleOrder(Range, GetUIntElement(GetEleOrder(Domain, 1))) &= GetEleOrder(Domain, 0);

		return true;
	}

	Map UIntPutElementOrder(&OrderedPairSet, &ElementOrderSet, UIntPutElementOrderFunction);

	bool CopyElementOrderFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = GetEleOrderSize(Domain);
		UIntNewElementOrderFunction(UIntElement, Range);

		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(Domain); midI++) {
			CopyElementFunction(GetEleOrder(Domain, midI), GetEleOrder(Range, midI));
		}

		return true;
	}

	Map CopyElementOrder(&ElementOrderSet, &NullElementSet, CopyElementOrderFunction);

	bool PushElementOrderFunction(Element& Domain, Element& Range)
	{
		unsigned int Number = Range.Size / sizeof(Element);
		char* midEleOrder = new char[sizeof(Element) * (Number + 1)];
		if (midEleOrder == nullptr) {
			throw Element(ExceptionCode::RezeroElement, nullptr);
		}
		Element* RangeEleOrder = (Element*)Range.KeySpace;
		for (unsigned int midI = 0; midI < Number ; midI++) {
			((Element*)midEleOrder)[midI] |= RangeEleOrder[midI];
		}
		((Element*)midEleOrder)[Number] &= Domain;
		try {
			ReleaseElementFunction(EmptyElement, Range);
		}
		catch (Element& ExceptionElement) {
			try {
				Element ElementPair;
				Element midElement(ExceptionCode::MapError, nullptr);
				NewOrderedPairFunction(EmptyElement, ElementPair);
				GetEleOrder(ElementPair, 0) &= ExceptionElement;
				GetEleOrder(ElementPair, 1) &= midElement;
				throw ElementPair;
			}
			catch (Element& ExcExcElement) {
				throw Element(ExceptionCode::ExceptionException, nullptr);
			}
		}
		Range.Size = long long(Number + 1) * sizeof(Element);
		Range.KeySpace = (char*)midEleOrder;
		return true;
	}

	Map PushElementOrder(&UniversalSet, &ElementOrderSet, PushElementOrderFunction);

	bool HeadPopElementOrderFunction(Element& Domain, Element& Range)
	{
		unsigned int Number = Domain.Size / sizeof(Element) - 1;
		if (Number == UINT_MAX) {
			throw Element(ExceptionCode::OrderEmpty, nullptr);
		}
		Element* midEleOrder = new Element[Number];
		if (midEleOrder == nullptr) {
			throw(ExceptionCode::MemoryOut, nullptr);
		}
		Element* DomainEleOrder = (Element*)Domain.KeySpace;
		for (unsigned int midI = 0; midI < Number; midI++) {
			midEleOrder[midI] = DomainEleOrder[midI + 1];
		}
		Range &= DomainEleOrder[0];
		try {
			ReleaseElementFunction(EmptyElement, Domain);
		}
		catch (Element& ExceptionElement) {
			try {
				Element ElementPair;
				Element midElement(ExceptionCode::MapError, nullptr);
				NewOrderedPairFunction(EmptyElement, ElementPair);
				GetEleOrder(ElementPair, 0) &= ExceptionElement;
				GetEleOrder(ElementPair, 1) &= midElement;
				throw ElementPair;
			}
			catch (Element& ExcExcElement) {
				throw Element(ExceptionCode::ExceptionException, nullptr);
			}
		}
		Domain.Size = Number * sizeof(Element);
		Domain.KeySpace = (char*)midEleOrder;
		return true;
	}

	Map HeadPopElementOrder(&ElementOrderSet, &NullElementSet, HeadPopElementOrderFunction);

	bool TailPopElementOrderFunction(Element& Domain, Element& Range)
	{
		// 空序/空槽必须先挡住：Number = Size/8 - 1 在 Size==0 时下溢成
		// UINT_MAX，随后 DomainEleOrder[midI+1] 直接解引用空（或 -1）的
		// KeySpace —— 表现为 [GV] av=addr=FFFFFFFFFFFFFFFF，栈顶落在本函数。
		// 这不是"数据有问题"，而是"对空序取了尾元素"。
		// 注意 KeySpace 也可能是 -1 这类哨兵值（UINT_MAX 被当指针写入），
		// 只判 nullptr 不够，必须同时挡掉明显不可解的地址。
		if (Domain.KeySpace == nullptr ||
			(size_t)Domain.KeySpace < (size_t)0x10000 ||
			Domain.Size < sizeof(Element)) {
			throw Element(ExceptionCode::OrderEmpty, nullptr);
		}
		unsigned int Number = Domain.Size / sizeof(Element) - 1;
		Element* midEleOrder = new Element[Number];
		if (midEleOrder == nullptr) {
			throw Element(ExceptionCode::MemoryOut, nullptr);
		}
		Element* DomainEleOrder = (Element*)Domain.KeySpace;
		for (unsigned int midI = 0; midI < Number; midI++) {
			midEleOrder[midI] = DomainEleOrder[midI + 1];
		}
		Range &= DomainEleOrder[Number];
		try {
			ReleaseElementFunction(EmptyElement, Domain);
		}
		catch (Element& ExceptionElement) {
			try {
				Element ElementPair;
				Element midElement(ExceptionCode::MapError, nullptr);
				NewOrderedPairFunction(EmptyElement, ElementPair);
				GetEleOrder(ElementPair, 0) &= ExceptionElement;
				GetEleOrder(ElementPair, 1) &= midElement;
				throw ElementPair;
			}
			catch (Element& ExcExcElement) {
				throw Element(ExceptionCode::ExceptionException, nullptr);
			}
		}
		Domain.Size = Number * sizeof(Element);
		Domain.KeySpace = (char*)midEleOrder;
		return true;
	}

	Map TailPopElementOrder(&ElementOrderSet, &NullElementSet, TailPopElementOrderFunction);

	bool RandomPopElementOrderFunction(Element& Domain, Element& Range)
	{
		unsigned int Number = GetEleOrder(Domain, 0).Size / sizeof(Element) - 1;
		if (Number == UINT_MAX) {
			throw Element(ExceptionCode::OrderEmpty, nullptr);
		}
		unsigned int Place = GetUIntElement(GetEleOrder(Domain, 1));
		if (Place >= Number) {
			throw Element(ExceptionCode::OrderOut, nullptr);
		}
		Element* midEleOrder = new Element[Number];
		if (midEleOrder == nullptr) {
			throw Element(ExceptionCode::MemoryOut, nullptr);
		}
		Element* DomainEleOrder = (Element*)GetEleOrder(Domain, 0).KeySpace;
		unsigned int midI;
		for (midI = 0; midI < Place; midI++) {
			midEleOrder[midI] = DomainEleOrder[midI];
		}
		Range &= DomainEleOrder[midI];
		for (; midI < Number; midI++) {
			midEleOrder[midI] = DomainEleOrder[midI + 1];
		}
		try {
			ReleaseElementFunction(EmptyElement, GetEleOrder(Domain, 0));
		}
		catch (Element& ExceptionElement) {
			try {
				Element ElementPair;
				Element midElement(ExceptionCode::MapError, nullptr);
				NewOrderedPairFunction(EmptyElement, ElementPair);
				GetEleOrder(ElementPair, 0) &= ExceptionElement;
				GetEleOrder(ElementPair, 1) &= midElement;
				throw ElementPair;
			}
			catch (Element& ExcExcElement) {
				throw Element(ExceptionCode::ExceptionException, nullptr);
			}
		}
		GetEleOrder(Domain, 0).Size = Number * sizeof(Element);
		GetEleOrder(Domain, 0).KeySpace = (char*)midEleOrder;
		return false;
	}

	Map RandomPopElementOrder(&ElementOrderIndexPairSet, &NullElementSet, RandomPopElementOrderFunction);

	bool BoolSetTest(Element& Domain, Set& S)
	{
		return Domain.Size == sizeof(bool);
	}

	Set BoolSet(EmptyElement, BoolSetTest);

	bool PointerSetTest(Element& Ele, Set& S)
	{
		return Ele.Size == sizeof(void*);
	}

	Set PointerSet(EmptyElement, PointerSetTest);

	bool NewBoolElementFunction(Element& Domain, Element& Range)
	{
		Range.Size = sizeof(bool);
		Range.KeySpace = new char[sizeof(bool)];
		if (Range.KeySpace == nullptr) {
			return false;
		}
		GetBoolElement(Range) = false;
		return true;
	}

	Map NewBoolElement(&NullElementSet, &NullElementSet, NewBoolElementFunction);

	bool NewPointerElementFunction(Element& Domain, Element& Range)
	{
		Range.Size = sizeof(void*);
		Range.KeySpace = new char[sizeof(void*)];
		if (Range.KeySpace == nullptr) {
			throw Element(ExceptionCode::MemoryOut, nullptr);
		}
		GetPointerElement(Range) = nullptr;
		return true;
	}

	Map NewPointerElement(&NullElementSet, &NullElementSet, NewPointerElementFunction);

	bool PointerSSetTest(Element& Ele, Set& S)
	{
		return Ele.Size % sizeof(void*) == 0;
	}

	Set PointerSSet(EmptyElement, PointerSSetTest);

	bool PointerSUIntPairSetTest(Element& Ele, Set& S)
	{
		if (OrderedPairTest(Ele,OrderedPairSet)) {
			return GetEleOrder(Ele, 0).Size == sizeof(void*) && GetEleOrder(Ele, 1).Size == sizeof(unsigned int);
		}
		return false;
	}

	Set PointerSUIntPairSet(EmptyElement, PointerSUIntPairSetTest);

	bool GetPointerSFunction(Element& Domain, Element& Range)
	{
		return GetPointerElement(Range) = GetPointerSElement(GetEleOrder(Domain, 0), GetUIntElement(GetEleOrder(Domain, 1)));
	}

	Map GetPointerS(&PointerSUIntPairSet, &PointerSet, GetPointerSFunction);

	bool PutPointerSFunction(Element& Domain, Element& Range)
	{
		return GetPointerSElement(GetEleOrder(Range, 0), GetUIntElement(GetEleOrder(Range, 1))) = GetPointerElement(Domain);
	}

	Map PutPointerS(&PointerSet, &PointerSUIntPairSet, PutPointerSFunction);

	bool TwoCharPairSetTest(Element& Ele, Set& S)
	{
		if (OrderedPairTest(Ele,OrderedPairSet)) {
			return GetEleOrder(Ele, 0).Size == sizeof(char) && GetEleOrder(Ele, 1).Size == sizeof(char);
		}
		return false;
	}

	Set TwoCharPairSet(EmptyElement, TwoCharPairSetTest);

	bool TwoCharEqualFunction(Element& Domain, Element& Range)
	{
		return GetBoolElement(Range) = (GetCharElement(GetEleOrder(Domain, 0)) == GetCharElement(GetEleOrder(Domain, 1)));
	}

	Map TwoCharEqual(&TwoCharPairSet, &BoolSet, TwoCharEqualFunction);

	bool ElementEqualFunction(Element& Domain, Element& Range)
	{
		if (GetEleOrder(Domain, 0).Size != GetEleOrder(Domain, 1).Size) {
			GetBoolElement(Range) = false;
			return true;
		}
		for (unsigned int midI = 0; midI < GetEleOrder(Domain, 0).Size; midI++) {
			if (GetEleOrder(Domain, 0).KeySpace[midI] != GetEleOrder(Domain, 1).KeySpace[midI]) {
				GetBoolElement(Range) = false;
				return true;
			}
		}
		GetBoolElement(Range) = true;
		return true;
	}

	Map ElementEqual(&OrderedPairSet, &BoolSet, ElementEqualFunction);

	bool ArraySetTest(Element& Ele, Set& S)
	{
		if (Ele.Size >= sizeof(unsigned int)) {
			return (Ele.Size - sizeof(unsigned int)) % GetUIntElement(Ele) == 0;
		}
		return false;
	}

	Set ArraySet(EmptyElement, ArraySetTest);

	bool ArrayIndexPairSetTest(Element& Ele, Set& S)
	{
		if (OrderedPairTest(Ele,OrderedPairSet)) {
			if (ArraySetTest(GetEleOrder(Ele, 0), ArraySet) &&
				UIntSetTest(GetEleOrder(Ele, 1), UIntSet)) {
				return true;
			}
		}
		return false;
	}

	Set ArrayIndexPairSet(EmptyElement, ArrayIndexPairSetTest);

	bool GetArraySectionFunction(Element& Domain, Element& Range)
	{
		Range.Size = GetUIntElement(GetEleOrder(Domain,0));
		Range.KeySpace = GetEleOrder(Domain,0).KeySpace + (unsigned long long)sizeof(unsigned int) + (unsigned long long)Range.Size * GetUIntElement(GetEleOrder(Domain, 1));
		return true;
	}

	Map GetArraySection(&ArrayIndexPairSet, &NullElementSet, GetArraySectionFunction);

	bool PutArraySectionFunction(Element& Domain, Element& Range)
	{
		if (Domain.Size == GetUIntElement(GetEleOrder(Range, 0))) {
			if(Domain.KeySpace == GetEleOrder(Range, 0).KeySpace + (unsigned long long)sizeof(unsigned int) + (unsigned long long)Domain.Size * GetUIntElement(GetEleOrder(Range, 1))){
				return true;
			}
			else {
				char* KeySpace = GetEleOrder(Range, 0).KeySpace + sizeof(unsigned int) + Domain.Size * GetUIntElement(GetEleOrder(Range, 1));
				for (unsigned int midI = 0; midI < Domain.Size; midI++) {
					KeySpace[midI] = Domain.KeySpace[midI];
				}
			}
		}
		return false;
	}

	Map PutArraySection(&UniversalSet, &ArrayIndexPairSet, PutArraySectionFunction);

	bool GetElementPointerFunction(Element& Domain, Element& Range)
	{
		Range |= *(Element*)(GetPointerElement(Domain));
		return true;
	}

	Map GetElementPointer(&PointerSet, &NullElementSet, GetElementPointerFunction);

	bool CopySetElementFunction(Element& Domain, Element& Range)
	{
		Range.Size = sizeof(Set);
		Range.KeySpace = new char[Range.Size];
		if (Range.KeySpace == nullptr) {
			throw Element(ExceptionCode::MemoryOut, nullptr);
		}
		GetSetElement(Range).TestFunction = GetSetElement(Domain).TestFunction;
		return true;
	}

	Map CopySetElement(&SetSet, &NullElementSet, CopySetElementFunction);

	bool SetSetParameterFunction(Element& Domain, Element& Range)
	{
		if (NullElementSetTest(GetSetElement(Range).SetParameter, NullElementSet)) {
			throw Element(ExceptionCode::RezeroElement, nullptr);
		}
		GetSetElement(Range).SetParameter &= Domain;
		return true;
	}

	Map SetSetParameter(&UniversalSet, &SetSet, SetSetParameterFunction);

	bool GetSetParameterFunction(Element& Domain, Element& Range)
	{
		Range &= GetSetElement(Domain).SetParameter;
		return true;
	}

	Map GetSetParameter(&SetSet, &NullElementSet, GetSetParameterFunction);

	bool UniversalIndexPairTest(Element& Ele, Set& S)
	{
		if (OrderedPairTest(Ele, OrderedPairSet)) {
			if (UIntSetTest(GetEleOrder(Ele, 1), UIntSet)) {
				return true;
			}
		}
		return false;
	}

	Set UniversalIndexPair(EmptyElement, UniversalIndexPairTest);

	bool CarePointerFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(*(Element*)(*(void**)Range.KeySpace), NullElementSet)) {
			throw Element(ExceptionCode::RezeroElement, nullptr);
		}
		*(Element*)(*(void**)Range.KeySpace) &= Domain;
		return true;
	}

	Map CarePointer(&UniversalSet, &PointerSet, CarePointerFunction);

	bool EmptyMapFunction(Element& Domain, Element& Range)
	{
		return true;
	}

	Map EmptyMap(&UniversalSet, &UniversalSet, EmptyMapFunction);
}