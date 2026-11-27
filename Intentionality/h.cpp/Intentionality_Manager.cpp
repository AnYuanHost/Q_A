#include <cstdarg>
#include"Intentionality_Manager.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"I_O/h.cpp/All_I_O.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"Math/h.cpp/All_Math.h"
#include"Language/h.cpp/All_Language.h"

#include"Intentionality.h"
#include"Intentionality_SuperIndex.h"
#include<excpt.h>

namespace Q_A {

	// 例行诊断开关：QA_DIAG=1 时输出 [SysLogin] 探测噪声
	// （ISID 空洞跳读本属常态）；崩溃/异常路径不受影响。
	static void IMDiagF(const char* Fmt, ...)
	{
		static int Dbg = -1;
		if (Dbg < 0) {
			char* E = nullptr; size_t EL = 0;
			Dbg = (_dupenv_s(&E, &EL, "QA_DIAG") == 0 && E != nullptr) ? 1 : 0;
			if (E) free(E);
		}
		if (!Dbg) return;
		va_list A; va_start(A, Fmt); vfprintf(stderr, Fmt, A); va_end(A);
	}
	// 活跃知识库意向性超索引基址：CMD 层计算对象槽质性/固定对象 SI
	// （CannedData/ShowStream/ISIMI/SIIDI 等）时以此为基址。
	// 内核知识库恒为 IntentionalitySuperIndex::ISIOffset(0x10000)；
	// 进入插件知识库管理界面期间切换为该库 ISID 首 SI（如 0x20000），退出恢复。
	unsigned int KRSIntentionalityISIOffset = IntentionalitySuperIndex::ISIOffset;

	namespace {
		// KRS 目录映射：SI 区间 → 知识库文件夹绝对地址流。
		// 元素序项 = {BeginSuperIndex, EndSuperIndex, FolderStream}。
		// 插件知识库（如 Bootstrap_KRS）挂载时登记其 ISID 区间与文件夹，
		// 使 IntentionalitySuperIndexToTxtAddress 能把对象文件解析到正确目录；
		// 未登记区间回落默认的 ..\..\KRS\KRS_Base\。
		Element KRSFolderDictionaries;

		static Element& CoreKRSFolderDictionariesInstance()
		{
			if (NullElementSetTest(KRSFolderDictionaries, NullElementSet)) {
				Element UIntElement;
				NewUIntElementFunction(EmptyElement, UIntElement);
				GetUIntElement(UIntElement) = 0;
				UIntNewElementOrderFunction(UIntElement, KRSFolderDictionaries);
			}
			return KRSFolderDictionaries;
		}
	}

	// 登记 SI 区间 → KRS 文件夹绝对地址。Folder 为含尾部 '\' 的路径流
	// （如 "D:\\AGI\\Q_A\\AI0001\\Q_A\\KRS\\Bootstrap_KRS\\"）。
	// Domain = {BeginSuperIndex, EndSuperIndex, Folder}；已存在同区间则覆盖。
	bool LoginKRSFolderDictionariesFunction(Element& Domain, Element& Range)
	{
		Element& Dict = CoreKRSFolderDictionariesInstance();

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		for (unsigned int midI = 0; midI < GetEleOrderSize(Dict); midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Dict, midI), 0);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Dict, midI), 0));
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Dict, midI), 1));
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Dict, midI), 2));
				GetEleOrder(GetEleOrder(Dict, midI), 0) &= GetEleOrder(Domain, 0);
				GetEleOrder(GetEleOrder(Dict, midI), 1) &= GetEleOrder(Domain, 1);
				GetEleOrder(GetEleOrder(Dict, midI), 2) &= GetEleOrder(Domain, 2);
				return true;
			}
		}

		Element Entry;
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, Entry);
		GetEleOrder(Entry, 0) &= GetEleOrder(Domain, 0);
		GetEleOrder(Entry, 1) &= GetEleOrder(Domain, 1);
		GetEleOrder(Entry, 2) &= GetEleOrder(Domain, 2);
		PushElementOrderFunction(Entry, Dict);

		return true;
	}

	Map LoginKRSFolderDictionaries(&ElementOrderSet, &NullElementSet, LoginKRSFolderDictionariesFunction);

	// 按 SI 查已登记的 KRS 文件夹地址流；命中返回 true 且 Folder 为共享视图
	// （用毕 Zero 解绑），未命中返回 false。
	bool ReadKRSFolderDictionariesFunction(Element& Domain, Element& Folder)
	{
		Element& Dict = CoreKRSFolderDictionariesInstance();

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		for (unsigned int midI = 0; midI < GetEleOrderSize(Dict); midI++) {
			GetEleOrder(ParaPair, 0) |= Domain;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Dict, midI), 0);
			SuperIndexLessFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				continue;
			}
			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Dict, midI), 1);
			GetEleOrder(ParaPair, 1) |= Domain;
			SuperIndexLessFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				continue;
			}
			Folder |= GetEleOrder(GetEleOrder(Dict, midI), 2);
			return true;
		}
		return false;
	}

	Map ReadKRSFolderDictionaries(&SuperIndexSet, &NullElementSet, ReadKRSFolderDictionariesFunction);

	// 合并存储映射：语境SI → {合并文件地址流, 字典对象超索引}。
	// 合并库挂载/转换时登记，语境卸载时注销；对象写路径命中时
	// 把逐对象文件写转为整库合并文件重写。
	static Element KRSMergedFileDictionaries;

	static Element& KRSMergedFileDictionariesInstance()
	{
		if (NullElementSetTest(KRSMergedFileDictionaries, NullElementSet)) {
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			GetUIntElement(UIntElement) = 0;
			UIntNewElementOrderFunction(UIntElement, KRSMergedFileDictionaries);
		}
		return KRSMergedFileDictionaries;
	}

	// Domain = {ContextSI, FileAddress, DictSI}（三元素均转交）；同语境覆盖。
	bool LoginKRSMergedFileDictionariesFunction(Element& Domain, Element& Range)
	{
		Element& Dict = KRSMergedFileDictionariesInstance();

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		for (unsigned int midI = 0; midI < GetEleOrderSize(Dict); midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Dict, midI), 0);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Dict, midI), 1));
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Dict, midI), 2));
				CopyElementFunction(GetEleOrder(Domain, 1),
					GetEleOrder(GetEleOrder(Dict, midI), 1));
				CopyElementFunction(GetEleOrder(Domain, 2),
					GetEleOrder(GetEleOrder(Dict, midI), 2));
				return true;
			}
		}

		Element Entry;
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, Entry);
		CopyElementFunction(GetEleOrder(Domain, 0), GetEleOrder(Entry, 0));
		CopyElementFunction(GetEleOrder(Domain, 1), GetEleOrder(Entry, 1));
		CopyElementFunction(GetEleOrder(Domain, 2), GetEleOrder(Entry, 2));
		PushElementOrderFunction(Entry, Dict);

		return true;
	}

	Map LoginKRSMergedFileDictionaries(&ElementOrderSet, &NullElementSet, LoginKRSMergedFileDictionariesFunction);

	// Domain = ContextSI；命中 → Range 为 OrderedPair{FileAddress, DictSI} 共享视图（Zero 解绑）。
	bool ReadKRSMergedFileDictionariesFunction(Element& Domain, Element& Range)
	{
		Element& Dict = KRSMergedFileDictionariesInstance();

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		for (unsigned int midI = 0; midI < GetEleOrderSize(Dict); midI++) {
			GetEleOrder(ParaPair, 0) |= Domain;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Dict, midI), 0);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				Element& E = GetEleOrder(Dict, midI);
				NewOrderedPairFunction(EmptyElement, Range);
				GetEleOrder(Range, 0) |= GetEleOrder(E, 1);
				GetEleOrder(Range, 1) |= GetEleOrder(E, 2);
				return true;
			}
		}
		return false;
	}

	Map ReadKRSMergedFileDictionaries(&SuperIndexSet, &NullElementSet, ReadKRSMergedFileDictionariesFunction);

	// Domain = ContextSI：摘除合并映射条目（语境卸载时调用）。
	bool LogoutKRSMergedFileDictionariesFunction(Element& Domain, Element& Range)
	{
		Element& Dict = KRSMergedFileDictionariesInstance();

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		for (unsigned int midI = 0; midI < GetEleOrderSize(Dict); midI++) {
			GetEleOrder(ParaPair, 0) |= Domain;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(Dict, midI), 0);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				Element PopPara;
				NewOrderedPairFunction(EmptyElement, PopPara);
				GetEleOrder(PopPara, 0) |= Dict;
				Element Idx;
				NewUIntElementFunction(EmptyElement, Idx);
				GetUIntElement(Idx) = midI;
				GetEleOrder(PopPara, 1) &= Idx;
				Element Removed;
				RandomPopElementOrderFunction(PopPara, Removed);
				ReleaseElementFunction(EmptyElement, PopPara);
				ReleaseElementFunction(EmptyElement, Removed);
				return true;
			}
		}
		return false;
	}

	Map LogoutKRSMergedFileDictionaries(&SuperIndexSet, &NullElementSet, LogoutKRSMergedFileDictionariesFunction);

	bool IntentionalitySuperIndexToTxtAddressFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element StreamOrder;
		GetUIntElement(UIntElement) = 4;
		UIntNewElementOrderFunction(UIntElement, StreamOrder);
		
		Element FirstStream;
		Element FolderView;
		if (ReadKRSFolderDictionariesFunction(Domain, FolderView)) {
			// 命中登记区间：文件夹流规范化——去尾 \0、补尾部 '\'。
			CopyElementFunction(FolderView, FirstStream);
			ZeroElementFunction(EmptyElement, FolderView);
			unsigned int FolderLength = FirstStream.Size;
			while (FolderLength != 0 && FirstStream.KeySpace[FolderLength - 1] == '\0') {
				FolderLength--;
			}
			bool NeedSeparator = FolderLength != 0 &&
				FirstStream.KeySpace[FolderLength - 1] != '\\' && FirstStream.KeySpace[FolderLength - 1] != '/';
			if (NeedSeparator) {
				GetUIntElement(UIntElement) = FolderLength + 1;
				Element Fixed;
				ResizeElementFunction(UIntElement, Fixed);
				memcpy_s(Fixed.KeySpace, FolderLength, FirstStream.KeySpace, FolderLength);
				Fixed.KeySpace[FolderLength] = '\\';
				ReleaseElementFunction(EmptyElement, FirstStream);
				FirstStream &= Fixed;
			}
			else {
				FirstStream.Size = FolderLength;
			}
		}
		else {
			GetUIntElement(UIntElement) = 19;
			ResizeElementFunction(UIntElement, FirstStream);
			memcpy_s(FirstStream.KeySpace, 19, (char*)"..\\..\\KRS\\KRS_Base\\", 19);
		}

		Element EndStream;
		GetUIntElement(UIntElement) = 5;
		ResizeElementFunction(UIntElement, EndStream);
		memcpy_s(EndStream.KeySpace, 5, (char*)".txt", 5);

		Element MidStream;
		SuperIndexToUIntFunction(Domain, UIntElement);
		UIntToStreamFunction(UIntElement, MidStream);

		// StreamOrderToStream 不补 NUL，fstream::open 需要终止符——末段带 \0。
		Element NULStream;
		GetUIntElement(UIntElement) = 1;
		ResizeElementFunction(UIntElement, NULStream);
		NULStream.KeySpace[0] = '\0';

		GetEleOrder(StreamOrder, 0) |= FirstStream;
		GetEleOrder(StreamOrder, 1) |= MidStream;
		GetEleOrder(StreamOrder, 2) |= EndStream;
		GetEleOrder(StreamOrder, 3) |= NULStream;

		StreamOrderToStreamFunction(StreamOrder, Range);

		return true;
	}

	Map IntentionalitySuperIndexToTxtAddress(&SuperIndexSet, &NullElementSet, IntentionalitySuperIndexToTxtAddressFunction);

	bool FstreamReadIntentionalityObjectFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;

		Element OrderSize;
		GetElementFromFstreamFunction(Domain, OrderSize);

		NewIntentionalityObjectFunction(EmptyElement, Range);

		unsigned int UIntTest = GetUIntElement(OrderSize);

		if (!UIntSetTest(OrderSize, UIntSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		UIntNewElementOrderFunction(OrderSize, GetEleOrder(Range, 0));

		Element* EleTest;

		for (midI = 0; midI < GetUIntElement(OrderSize); midI++) {
			NewOrderedPairFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, 0), midI));
			GetElementFromFstreamFunction(Domain, GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), midI), 0));

			EleTest = &GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), midI), 0);

			GetElementFromFstreamFunction(Domain, GetEleOrder(GetEleOrder(GetEleOrder(Range, 0), midI), 1));
		}

		return true;
	}

	Map FstreamReadIntentionalityObject(&FstreamSet, &NullElementSet, FstreamReadIntentionalityObjectFunction);

	bool FstreamWriteIntentionalityObjectFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;

		Element OrderSize;
		NewUIntElementFunction(EmptyElement, OrderSize);
		GetUIntElement(OrderSize) = GetEleOrderSize(GetEleOrder(Domain, 0));

		PutElementToFstreamFunction(OrderSize, Range);

		for (midI = 0; midI < GetUIntElement(OrderSize); midI++) {
			PutElementToFstreamFunction(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), midI), 0), Range);
			PutElementToFstreamFunction(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), midI), 1), Range);
		}

		return true;
	}

	Map FstreamWriteIntentionalityObject(&IntentionalityObjectSet, &FstreamSet, FstreamWriteIntentionalityObjectFunction);

	// 合并存储格式读映射：单文件多对象记录 = E{对象超索引} + 标准对象记录
	// （E{意向性数量} + 逐序偶 E{质性SI}E{质料}）。SI 随记录自描述，
	// 装载整个知识库不再需要意向性对象字典定位文件。
	// Domain = fstream；Range = OrderedPair{对象超索引, 意向性对象}（两者均移交）。
	bool FstreamReadIntentionalityObjectSuperIndexFunction(Element& Domain, Element& Range)
	{
		NewOrderedPairFunction(EmptyElement, Range);
		GetElementFromFstreamFunction(Domain, GetEleOrder(Range, 0));
		FstreamReadIntentionalityObjectFunction(Domain, GetEleOrder(Range, 1));
		return true;
	}

	Map FstreamReadIntentionalityObjectSuperIndex(&FstreamSet, &NullElementSet, FstreamReadIntentionalityObjectSuperIndexFunction);

	// 合并存储格式写映射：Domain = OrderedPair{对象超索引, 意向性对象}；Range = fstream。
	bool FstreamWriteIntentionalityObjectSuperIndexFunction(Element& Domain, Element& Range)
	{
		PutElementToFstreamFunction(GetEleOrder(Domain, 0), Range);
		FstreamWriteIntentionalityObjectFunction(GetEleOrder(Domain, 1), Range);
		return true;
	}

	Map FstreamWriteIntentionalityObjectSuperIndex(&OrderedPairSet, &FstreamSet, FstreamWriteIntentionalityObjectSuperIndexFunction);

	using namespace IntentionalityAscender_Struct;

	bool IntentionalityAscenderTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 5) {
				if (UIntSetTest(GetEleOrder(Ele, IA_Order_Size), UIntSet) &&
					UIntSetTest(GetEleOrder(Ele, IA_Order_Index), UIntSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, IA_Order), ElementOrderSet)) {
					unsigned int midI;
					for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Ele, IA_Order)); midI++) {
						if (!SuperIndexSetTest(GetEleOrder(GetEleOrder(Ele, IA_Order), midI), SuperIndexSet)) {
							return false;
						}
					}
					return true;
				}
			}
		}

		return false;
	}

	Set IntentionalityAscender(EmptyElement, IntentionalityAscenderTest);

	bool NewIntentionalityAscenderFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = 5;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, IA_Order_Size));
		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, IA_Order_Index));

		GetUIntElement(GetEleOrder(Range, IA_Order_Size)) = 0;
		GetUIntElement(GetEleOrder(Range, IA_Order_Index)) = 0;

		return true;
	}

	Map NewIntentionalityAscender(&NullElementSet, &NullElementSet, NewIntentionalityAscenderFunction);

	bool SetIntentionalityAscenderOrderFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, IA_Order), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, IA_Order) |= Domain;

		GetUIntElement(GetEleOrder(Range, IA_Order_Size)) = GetEleOrderSize(Domain) >> 1;
		GetUIntElement(GetEleOrder(Range, IA_Order_Index)) = 0;

		return true;
	}

	Map SetIntentionalityAscenderOrder(&ElementOrderSet, &IntentionalityAscender, SetIntentionalityAscenderOrderFunction);

	bool SetIntentionalityAscenderEESFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, IA_EES), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, IA_EES) |= Domain;

		return true;
	}

	Map SetIntentionalityAscenderEES(&ElementEnvironmentSearcher, &IntentionalityAscender, SetIntentionalityAscenderEESFunction);

	bool SetIntentionalityAscenderSubEESSuperIndexFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, IA_SubEES_SuperIndex), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, IA_SubEES_SuperIndex) &= Domain;

		return true;
	}

	Map SetIntentionalityAscenderSubEESSuperIndex(&SuperIndexSet, &IntentionalityAscender, SetIntentionalityAscenderSubEESSuperIndexFunction);

	bool NextIntentionalityAscenderFunction(Element& Domain, Element& Range)
	{
		if (GetUIntElement(GetEleOrder(Domain, IA_Order_Index)) > GetUIntElement(GetEleOrder(Range, IA_Order_Size))) {
			Element ExcElement;
			throw ExcElement;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element ZeroElement;
		// The ascender's step is the only place that can say which of the three
		// stages failed: reading the node object, selecting the quality, or
		// reading the quality's material. Without this the caller sees only
		// "the output did not change", which is indistinguishable from "the
		// node never ran".
		{
			unsigned int Idx = GetUIntElement(GetEleOrder(Domain, IA_Order_Index));
			unsigned int NodeSI = GetUIntElement(GetEleOrder(
				GetEleOrder(Domain, IA_Order), Idx << 1));
			try {
				ReadElementEnvironmentSearcherFunction(ParaOrder, ZeroElement);
				fprintf(stderr, "[ASC] step idx=%u node=%u ok=1 sz=%u ord=%d\n",
					Idx, NodeSI, ZeroElement.Size,
					ElementOrderSetTest(ZeroElement, ElementOrderSet) ? 1 : 0);
				fflush(stderr);
			}
			catch (Element&) {
				fprintf(stderr, "[ASC] step idx=%u node=%u read-EXCEPTION\n",
					Idx, NodeSI);
				fflush(stderr);
				throw;
			}
		}

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(Domain, IA_Order), (GetUIntElement(GetEleOrder(Domain, IA_Order_Index)) << 1) | 0x1);
		GetEleOrder(ParaOrder, 1) |= ZeroElement;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);
		fprintf(stderr, "[ASC]   select pos=%u\n", GetUIntElement(UIntElement));
		fflush(stderr);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= ZeroElement;

		ReadIntentionalityObjectFunction(ParaOrder, Range);
		fprintf(stderr, "[ASC]   read sz=%u ord=%d ks=%d\n", Range.Size,
			ElementOrderSetTest(Range, ElementOrderSet) ? 1 : 0,
			Range.KeySpace != nullptr ? 1 : 0);
		fflush(stderr);

		ZeroElementFunction(EmptyElement, ZeroElement);

		return true;
	}

	Map NextIntentionalityAscender(&IntentionalityAscender, &NullElementSet, NextIntentionalityAscenderFunction);

	bool ZeroIntentionalityAscenderFunction(Element& Domain, Element& Range)
	{
		GetUIntElement(GetEleOrder(Range, IA_Order_Index)) = 0;

		return true;
	}

	Map ZeroIntentionalityAscender(&NullElementSet, &IntentionalityAscender, ZeroIntentionalityAscenderFunction);

	bool ReleaseIntentionalityAscenderFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, IA_Order_Size));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, IA_Order_Index));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, IA_SubEES_SuperIndex));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseIntentionalityAscender(&NullElementSet, &IntentionalityAscender, ReleaseIntentionalityAscenderFunction);

	bool StreamToIntentionalityAscenderOrderFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		unsigned int Offset = 0;
		GetUIntElement(UIntElement) = *(unsigned int*)(Domain.KeySpace + Offset);
		Offset += sizeof(unsigned int);

		UIntNewElementOrderFunction(UIntElement, Range);

		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(UIntElement); midI++) {
			NewOrderedPairFunction(EmptyElement, GetEleOrder(Range, midI));

			GetUIntElement(UIntElement) = *(unsigned int*)(Domain.KeySpace + Offset);
			Offset += sizeof(unsigned int);

			ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(Range, midI), 0));
			memcpy_s(GetEleOrder(GetEleOrder(Range, midI), 0).KeySpace, GetUIntElement(UIntElement),
				Domain.KeySpace + Offset, GetUIntElement(UIntElement));
			Offset += GetUIntElement(UIntElement);

			GetUIntElement(UIntElement) = *(unsigned int*)(Domain.KeySpace + Offset);
			Offset += sizeof(unsigned int);

			ResizeElementFunction(UIntElement, GetEleOrder(GetEleOrder(Range, midI), 1));
			memcpy_s(GetEleOrder(GetEleOrder(Range, midI), 1).KeySpace, GetUIntElement(UIntElement),
				Domain.KeySpace + Offset, GetUIntElement(UIntElement));
			Offset += GetUIntElement(UIntElement);
		}

		return true;
	}

	Map StreamToIntentionalityAscenderOrder(&StreamSet, &NullElementSet, StreamToIntentionalityAscenderOrderFunction);

	bool IntentionalityAscenderOrderToStreamFunction(Element& Domain, Element& Range)
	{
		unsigned int StreamSize = sizeof(unsigned int);

		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(Domain); midI++) {
			StreamSize += sizeof(unsigned int) + GetEleOrder(GetEleOrder(Domain, midI), 0).Size
				+ sizeof(unsigned int) + GetEleOrder(GetEleOrder(Domain, midI), 1).Size;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = StreamSize;
		ResizeElementFunction(UIntElement, Range);

		unsigned int Offset = 0;
		*(unsigned int*)(Range.KeySpace) = GetEleOrderSize(Domain);
		Offset += sizeof(unsigned int);

		for (midI = 0; midI < GetEleOrderSize(Domain); midI++) {
			*(unsigned int*)(Range.KeySpace + Offset) = GetEleOrder(GetEleOrder(Domain, midI), 0).Size;
			Offset += sizeof(unsigned int);

			memcpy_s(Range.KeySpace + Offset, GetEleOrder(GetEleOrder(Domain, midI), 0).Size,
				GetEleOrder(GetEleOrder(Domain, midI), 0).KeySpace, GetEleOrder(GetEleOrder(Domain, midI), 0).Size);
			Offset += GetEleOrder(GetEleOrder(Domain, midI), 0).Size;

			*(unsigned int*)(Range.KeySpace + Offset) = GetEleOrder(GetEleOrder(Domain, midI), 1).Size;
			Offset += sizeof(unsigned int);

			memcpy_s(Range.KeySpace + Offset, GetEleOrder(GetEleOrder(Domain, midI), 1).Size,
				GetEleOrder(GetEleOrder(Domain, midI), 1).KeySpace, GetEleOrder(GetEleOrder(Domain, midI), 1).Size);
			Offset += GetEleOrder(GetEleOrder(Domain, midI), 1).Size;
		}

		return true;
	}

	Map IntentionalityAscenderOrderToStream(&ElementOrderSet, &NullElementSet, IntentionalityAscenderOrderToStreamFunction);

	bool ReleaseIntentionalityAscenderOrderFunction(Element& Domain, Element& Range)
	{
		unsigned int midI = 0;
		for (midI = 0; midI < GetEleOrderSize(Range); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, midI), 0));
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, midI), 1));

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, midI));
		}

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseIntentionalityAscenderOrder(&NullElementSet, &ElementOrderSet, ReleaseIntentionalityAscenderOrderFunction);

	bool IntentionalityEmptyOrderTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == (IntentionalitySuperIndexManager_Struct::ISIManager_PageSize + 1) << 1) {
				unsigned int midI;
				for (midI = 1; midI < GetEleOrderSize(Ele); midI++) {
					if (!SuperIndexSetTest(GetEleOrder(Ele, midI), SuperIndexSet)) {
						return false;
					}
				}
				return true;
			}
		}

		return false;
	}

	Set IntentionalityEmptyOrder(EmptyElement, IntentionalityEmptyOrderTest);

	bool NewIntentionalityEmptyOrderFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = (IntentionalitySuperIndexManager_Struct::ISIManager_PageSize + 1) << 1;

		UIntNewElementOrderFunction(UIntElement, Range);

		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, 0));

		return true;
	}

	Map NewIntentionalityEmptyOrder(&NullElementSet, &NullElementSet, NewIntentionalityEmptyOrderFunction);

	bool FstreamReadIntentionalityEmptyOrderFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;

		GetElementFromFstreamFunction(Domain, GetEleOrder(Range, 0));

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, 0)); midI++) {
			GetElementFromFstreamFunction(Domain, GetEleOrder(Range, (midI << 1) | 0x1));
			GetElementFromFstreamFunction(Domain, GetEleOrder(Range, (midI + 1) << 1));
		}

		return true;
	}

	Map FstreamReadIntentionalityEmptyOrder(&FstreamSet, &IntentionalityEmptyOrder, FstreamReadIntentionalityEmptyOrderFunction);

	bool FstreamWriteIntentionalityEmptyOrderFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;

		PutElementToFstreamFunction(GetEleOrder(Domain, 0), Range);

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Domain, 0)); midI++) {
			PutElementToFstreamFunction(GetEleOrder(Domain, (midI << 1) | 0x1), Range);
			PutElementToFstreamFunction(GetEleOrder(Domain, (midI + 1) << 1), Range);
		}

		return true;
	}

	Map FstreamWriteIntentionalityEmptyOrder(&IntentionalityEmptyOrder, &FstreamSet, FstreamWriteIntentionalityEmptyOrderFunction);

	bool InformationToIntentionalityEmptyOrderFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		// 流完整性校验：区间数若超出流可容纳上限即垃圾值，
		// 每区间至少 2 项 x (4B 偏移 + SI 3B) = 14B。防止死循环。
		if (Domain.KeySpace == nullptr || Domain.Size < sizeof(unsigned int)) {
			return false;
		}
		if (*(unsigned int*)Domain.KeySpace >
			(Domain.Size - sizeof(unsigned int)) / (2 * (sizeof(unsigned int) + 3))) {
			return false;
		}

		GetUIntElement(GetEleOrder(Range, 0)) = *(unsigned int*)Domain.KeySpace;

		GetUIntElement(UIntElement) = sizeof(unsigned int);

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= UIntElement;
		StreamGetElementFunction(ParaPair, GetEleOrder(Range, 1));

		GetUIntElement(UIntElement) += GetEleOrder(Range, 1).Size + sizeof(unsigned int);

		unsigned int UIntTest = GetUIntElement(UIntElement);

		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, 0)); midI++) {
			GetEleOrder(ParaPair, 0) |= Domain;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamGetElementFunction(ParaPair, GetEleOrder(Range, (midI + 1) << 1));

			GetUIntElement(UIntElement) += GetEleOrder(Range, (midI + 1) << 1).Size + sizeof(unsigned int);

			GetEleOrder(ParaPair, 0) |= Domain;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamGetElementFunction(ParaPair, GetEleOrder(Range, ((midI + 1) << 1) | 0x1));

			GetUIntElement(UIntElement) += GetEleOrder(Range, ((midI + 1) << 1) | 0x1).Size + sizeof(unsigned int);
		}

		return true;
	}

	Map InformationToIntentionalityEmptyOrder(&StreamSet, &IntentionalityEmptyOrder, InformationToIntentionalityEmptyOrderFunction);

	bool IntentionalityEmptyOrderToInformationFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		unsigned int Offset;

		Offset = sizeof(unsigned int) + sizeof(unsigned int) + GetEleOrder(Domain, 1).Size;

		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(Domain, 0)); midI++) {
			Offset += GetEleOrder(Domain, (midI + 1) << 1).Size + sizeof(unsigned int);
			Offset += GetEleOrder(Domain, ((midI + 1) << 1) | 0x1).Size + sizeof(unsigned int);
		}

		GetUIntElement(UIntElement) = Offset;

		ResizeElementFunction(UIntElement, Range);

		*(unsigned int*)Range.KeySpace = GetUIntElement(GetEleOrder(Domain, 0));

		GetUIntElement(UIntElement) = sizeof(unsigned int);
		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 1);
		GetEleOrder(ParaPair, 1) |= UIntElement;
		StreamPutElementFunction(ParaPair, Range);

		GetUIntElement(UIntElement) += sizeof(unsigned int) + GetEleOrder(Domain, 1).Size;

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Domain, 0)); midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, (midI + 1) << 1);
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamPutElementFunction(ParaPair, Range);

			GetUIntElement(UIntElement) += GetEleOrder(Domain, (midI + 1) << 1).Size + sizeof(unsigned int);

			GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, ((midI + 1) << 1) | 0x1);
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamPutElementFunction(ParaPair, Range);

			GetUIntElement(UIntElement) += GetEleOrder(Domain, ((midI + 1) << 1) | 0x1).Size + sizeof(unsigned int);
		}

		return true;
	}

	Map IntentionalityEmptyOrderToInformation(&IntentionalityEmptyOrder, &NullElementSet, IntentionalityEmptyOrderToInformationFunction);

	bool LoginIntentionalityEmptyOrderFunction(Element& Domain, Element& Range)
	{
		if (GetUIntElement(GetEleOrder(Domain, 0)) == 0) {
			Element ExcElement;
			throw ExcElement;
		}

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 1);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 2);
		ElementEqualFunction(ParaPair, BoolElement);
		if (GetBoolElement(BoolElement)) {
			Range &= GetEleOrder(Domain, 1);
			ReleaseElementFunction(EmptyElement, GetEleOrder(Domain, 2));

			unsigned int midI;

			for (midI = 1; midI < GetUIntElement(GetEleOrder(Domain, 0)); midI++) {
				GetEleOrder(Domain, (midI << 1) - 1) &= GetEleOrder(Domain, (midI << 1) | 0x1);
				GetEleOrder(Domain, midI << 1) &= GetEleOrder(Domain, (midI + 1) << 1);
			}

			GetUIntElement(GetEleOrder(Domain, 0))--;
		}
		else {
			SuperIndexToUIntFunction(GetEleOrder(Domain, 1), UIntElement);
			
			Range &= GetEleOrder(Domain, 1);

			GetUIntElement(UIntElement)++;

			UIntToSuperIndexFunction(UIntElement, GetEleOrder(Domain, 1));
		}

		return true;
	}

	Map LoginIntentionalityEmptyOrder(&IntentionalityEmptyOrder, &NullElementSet, LoginIntentionalityEmptyOrderFunction);

	bool LogoutIntentionalityEmptyOrderFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element UIntElement1, UIntElement2;
		NewUIntElementFunction(EmptyElement, UIntElement1);
		NewUIntElementFunction(EmptyElement, UIntElement2);

		unsigned int midI, midJ;
		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, 1);
		SuperIndexLessFunction(ParaPair, BoolElement);
		if (GetBoolElement(BoolElement)) {
			SuperIndexToUIntFunction(Domain, UIntElement1);
			SuperIndexToUIntFunction(GetEleOrder(Range, 1), UIntElement2);
			if (GetUIntElement(UIntElement1) + 1 == GetUIntElement(UIntElement2)) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 1));
				CopyElementFunction(Domain, GetEleOrder(Range, 1));
			}
			else {
				for (midI = GetUIntElement(GetEleOrder(Range, 1)); midI != 0; midI--) {
					GetEleOrder(Range, (midI << 1) | 0x1) &= GetEleOrder(Range, (midI << 1) - 1);
					GetEleOrder(Range, (midI + 1) << 1) &= GetEleOrder(Range, midI << 1);
				}
				CopyElementFunction(Domain, GetEleOrder(Range, 1));
				CopyElementFunction(Domain, GetEleOrder(Range, 2));
				GetUIntElement(GetEleOrder(Range, 0))++;
			}
			return true;
		}

		for (midI = 1; midI < GetUIntElement(GetEleOrder(Range, 0)); midI++) {
			GetEleOrder(ParaPair, 0) |= Domain;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, (midI << 1) | 0x1);
			SuperIndexLessFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				SuperIndexToUIntFunction(Domain, UIntElement1);
				SuperIndexToUIntFunction(GetEleOrder(Range, 1), UIntElement2);
				if (GetUIntElement(UIntElement1) + 1 == GetUIntElement(UIntElement2)) {
					SuperIndexToUIntFunction(GetEleOrder(Range, midI << 1), UIntElement2);
					if (GetUIntElement(UIntElement1) == GetUIntElement(UIntElement2) + 1) {
						ReleaseElementFunction(EmptyElement, GetEleOrder(Range, midI << 1));
						ReleaseElementFunction(EmptyElement, GetEleOrder(Range, (midI << 1) | 0x1));
						GetEleOrder(Range, midI << 1) &= GetEleOrder(Range, (midI + 1) << 1);

						for (midJ = midI + 1; midJ < GetUIntElement(GetEleOrder(Range, 0)); midJ++) {
							GetEleOrder(Range, (midJ << 1) - 1) &= GetEleOrder(Range, (midJ << 1) | 0x1);
							GetEleOrder(Range, midJ << 1) &= GetEleOrder(Range, (midJ + 1) << 1);
						}

						GetUIntElement(GetEleOrder(Range, 0))--;
					}
					else {
						ReleaseElementFunction(EmptyElement, GetEleOrder(Range, (midI << 1) | 0x1));
						CopyElementFunction(Domain, GetEleOrder(Range, (midI << 1) | 0x1));
					}
				}
				else {
					SuperIndexToUIntFunction(GetEleOrder(Range, midI << 1), UIntElement2);
					if (GetUIntElement(UIntElement1) == GetUIntElement(UIntElement2) + 1) {
						ReleaseElementFunction(EmptyElement, GetEleOrder(Range, midI << 1));
						CopyElementFunction(Domain, GetEleOrder(Range, midI << 1));
					}
					else {
						for (midJ = GetUIntElement(GetEleOrder(Range, 0)); midJ != midI; midJ--) {
							GetEleOrder(Range, (midJ << 1) | 0x1) &= GetEleOrder(Range, (midJ << 1) - 1);
							GetEleOrder(Range, (midI + 1) << 1) &= GetEleOrder(Range, midJ << 1);
						}

						CopyElementFunction(Domain, GetEleOrder(Range, (midI << 1) | 0x1));
						CopyElementFunction(Domain, GetEleOrder(Range, (midI + 1) << 1));

						GetUIntElement(GetEleOrder(Domain, 0))++;
					}
				}
				return true;
			}
		}

		SuperIndexToUIntFunction(GetEleOrder(Range, midI << 1), UIntElement2);
		if (GetUIntElement(UIntElement1) == GetUIntElement(UIntElement2) + 1) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, midI << 1));
			CopyElementFunction(Domain, GetEleOrder(Range, midI << 1));
		}
		else {
			CopyElementFunction(Domain, GetEleOrder(Range, (midI << 1) | 0x1));
			CopyElementFunction(Domain, GetEleOrder(Range, (midI + 1) << 1));

			GetUIntElement(GetEleOrder(Range, 0))++;
		}

		return true;
	}

	Map LogoutIntentionalityEmptyOrder(&SuperIndexSet, &IntentionalityEmptyOrder, LogoutIntentionalityEmptyOrderFunction);

	bool ReleaseIntentionalityEmptyOrderFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, 0)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, (midI + 1) << 1));
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ((midI + 1) << 1) | 0x1));
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 0));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 1));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseIntentionalityEmptyOrder(&NullElementSet, &IntentionalityEmptyOrder, ReleaseIntentionalityEmptyOrderFunction);

	bool IntentionalityEmptyOrderWeightedScreenFunction(Element& Domain, Element& Range)
	{
		unsigned int SpaceNumber;
		unsigned int RandIndex;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 1);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, 2);
		ElementEqualFunction(ParaPair, BoolElement);

		if (GetBoolElement(BoolElement)) {
			SpaceNumber = 0;
		}
		else {
			SpaceNumber = 1;
		}

		SpaceNumber += ((GetUIntElement(GetEleOrder(Domain, 0)) - 1) << 1) | 0x1;

		RandIndex = rand();
		RandIndex %= SpaceNumber;

		if (GetBoolElement(BoolElement)) {
			RandIndex += 3;
		}
		else {
			RandIndex += 2;
		}

		GetUIntElement(Range) = RandIndex;

		return true;
	}

	Map IntentionalityEmptyOrderWeightedScreen(&IntentionalityEmptyOrder, &UIntSet, IntentionalityEmptyOrderWeightedScreenFunction);

	bool IntentionalityEmptyOrderMergeOrderFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;
		unsigned int End;
		End = (GetUIntElement(GetEleOrder(Range, 0)) + 2) << 1;

		if (GetUIntElement(Domain) % 2 == 0) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, GetUIntElement(Domain) - 1));
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, GetUIntElement(Domain)));

			for (midI = GetUIntElement(Domain) + 1; midI < End; midI++) {
				GetEleOrder(Range, midI - 2) &= GetEleOrder(Range, midI);
			}
		}
		else {
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, GetUIntElement(Domain)));
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, GetUIntElement(Domain) + 1));

			for (midI = GetUIntElement(Domain) + 2; midI < End; midI++) {
				GetEleOrder(Range, midI - 2) &= GetEleOrder(Range, midI);
			}
		}

		GetUIntElement(GetEleOrder(Range, 0))--;

		return true;
	}

	Map IntentionalityEmptyOrderMergeOrder(&UIntSet, &IntentionalityEmptyOrder, IntentionalityEmptyOrderMergeOrderFunction);

	bool IntentionalityEmptyOrderLogoutMergeFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		unsigned int midI;

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, (GetUIntElement(Domain) + 1) << 1));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ((GetUIntElement(Domain) + 1) << 1) | 0x1));

		for (midI = GetUIntElement(Domain) + 1; midI < GetUIntElement(GetEleOrder(Range, 0)); midI++) {
			GetEleOrder(Range, midI << 1) &= GetEleOrder(Domain, (midI + 1) << 1);
			GetEleOrder(Range, (midI << 1) | 0x1) &= GetEleOrder(Domain, ((midI + 1) << 1) | 0x1);
		}

		GetUIntElement(GetEleOrder(Range, 0))--;

		return true;
	}

	Map IntentionalityEmptyOrderLogoutMerge(&UIntSet, &IntentionalityEmptyOrder, IntentionalityEmptyOrderLogoutMergeFunction);

	bool IntentionalityEmptyOrderSubsectionFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;

		GetEleOrder(Range, ((GetUIntElement(GetEleOrder(Range, 0)) + 1) << 1) | 0x1)
			&= GetEleOrder(Range, (GetUIntElement(GetEleOrder(Range, 0)) << 1) | 0x1);

		for (midI = GetUIntElement(GetEleOrder(Range, 0)) - 1; midI > GetUIntElement(GetEleOrder(Domain, 1)); midI--) {
			GetEleOrder(Range, (midI + 2) << 1) &= GetEleOrder(Range, (midI + 1) << 1);
			GetEleOrder(Range, ((midI + 1) << 1) | 0x1) &= GetEleOrder(Range, (midI << 1) | 0x1);
		}

		SuperIndexPrecursorFunction(GetEleOrder(Domain, 0), GetEleOrder(Range, (((GetUIntElement(GetEleOrder(Domain, 1)) + 1) << 1) | 0x1)));
		SuperIndexSuccessFunction(GetEleOrder(Domain, 0), GetEleOrder(Range, ((GetUIntElement(GetEleOrder(Domain, 1)) + 2) << 1)));

		GetUIntElement(GetEleOrder(Range, 0))++;

		return true;
	}

	Map IntentionalityEmptyOrderSubsection(&OrderedPairSet, &IntentionalityEmptyOrder, IntentionalityEmptyOrderSubsectionFunction);

	bool NewIntentionalityEmptyOrderSubsectionFeatureFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndexManager_Struct;

		NewBoolElementFunction(EmptyElement, Range);

		if (GetUIntElement(GetEleOrder(Domain, 0)) == ISIManager_PageSize) {
			GetBoolElement(Range) = true;
		}
		else {
			GetBoolElement(Range) = false;
		}

		return true;
	}

	Map NewIntentionalityEmptyOrderSubsectionFeature(&IntentionalityEmptyOrder, &NullElementSet, NewIntentionalityEmptyOrderSubsectionFeatureFunction);

	using namespace IntentionalitySuperIndexManager_Struct;

	bool IntentionalitySuperIndexManagerTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (UIntSetTest(GetEleOrder(Ele, ISIManager_PageNumber), UIntSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, ISIManager_PageOrder), ElementOrderSet)) {
					unsigned int midI;
					for (midI = 0; midI < GetUIntElement(GetEleOrder(Ele, ISIManager_PageNumber)); midI++) {
						if (!(SuperIndexSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
							Ele, ISIManager_PageOrder), midI), ISIMPage_SuperIndex), SuperIndexSet) &&
							IntentionalityEmptyOrderTest(GetEleOrder(GetEleOrder(GetEleOrder(
								Ele, ISIManager_PageOrder), midI), ISIMPage_Page), IntentionalityEmptyOrder) &&
							UIntSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
								Ele, ISIManager_PageOrder), midI), ISIMPage_EmptyNumber), UIntSet)) &&
							UIntSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
								Ele, ISIManager_PageOrder), midI), ISIMPage_AllotNumber), UIntSet)) {
							return false;
						}
					}
					return true;
				}
			}
		}

		return false;
	}

	Set IntentionalitySuperIndexManager(EmptyElement, IntentionalitySuperIndexManagerTest);

	bool NewIntentionalitySuperIndexManagerFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, ISIManager_PageNumber));

		return true;
	}

	Map NewIntentionalitySuperIndexManager(&NullElementSet, &NullElementSet, NewIntentionalitySuperIndexManagerFunction);

	bool FstreamReadIntentionalitySuperIndexManagerFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		unsigned int midI;

		GetElementFromFstreamFunction(Domain, GetEleOrder(Range, ISIManager_PageNumber));
		UIntNewElementOrderFunction(GetEleOrder(Range, ISIManager_PageNumber), GetEleOrder(Range, ISIManager_PageOrder));

		GetUIntElement(UIntElement) = 2;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, ISIManager_PageNumber)); midI++) {
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI));

			GetElementFromFstreamFunction(Domain, GetEleOrder(GetEleOrder(GetEleOrder(
				Range, ISIManager_PageOrder), midI), ISIMPage_SuperIndex));
			GetElementFromFstreamFunction(Domain, GetEleOrder(GetEleOrder(GetEleOrder(
				Range, ISIManager_PageOrder), midI), ISIMPage_EmptyNumber));
		}

		return true;
	}

	Map FstreamReadIntentionalitySuperIndexManager(&FstreamSet, &IntentionalitySuperIndexManager, FstreamReadIntentionalitySuperIndexManagerFunction);

	bool InformationToIntentionalitySuperIndexManagerFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element UIntOffset;
		NewUIntElementFunction(EmptyElement, UIntOffset);

		// 流完整性校验：PageNumber 取自流前4字节——旧版/异构对象读出的
		// 垃圾值会导致数十亿次分配循环。每页至少占 4B 数 + SI(3B) = 7B。
		if (Domain.KeySpace == nullptr || Domain.Size < sizeof(unsigned int)) {
			return false;
		}
		unsigned int PageN = *(unsigned int*)Domain.KeySpace;
		if (PageN > (Domain.Size - sizeof(unsigned int)) / (sizeof(unsigned int) + 3)) {
			return false;
		}

		GetUIntElement(GetEleOrder(Range, ISIManager_PageNumber)) = PageN;

		UIntNewElementOrderFunction(GetEleOrder(Range, ISIManager_PageNumber), GetEleOrder(Range, ISIManager_PageOrder));

		GetUIntElement(UIntOffset) = sizeof(unsigned int);
		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, ISIManager_PageNumber)); midI++) {
			GetUIntElement(UIntElement) = 5;
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI));

			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI), ISIMPage_EmptyNumber));
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI), ISIMPage_AllotNumber));

			GetEleOrder(ParaPair, 0) |= Domain;
			GetEleOrder(ParaPair, 1) |= UIntOffset;
			StreamGetElementFunction(ParaPair, GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI), ISIMPage_SuperIndex));

			GetUIntElement(UIntOffset) += sizeof(unsigned int) + GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI), ISIMPage_SuperIndex).Size;
		}

		return true;
	}

	Map InformationToIntentionalitySuperIndexManager(&StreamSet, &IntentionalitySuperIndexManager, InformationToIntentionalitySuperIndexManagerFunction);

	bool IntentionalitySuperIndexManagerToInformationFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		unsigned int Size;
		unsigned int midI;

		Size = sizeof(unsigned int);
		for (midI = 0; midI < GetUIntElement(GetEleOrder(Domain, ISIManager_PageNumber)); midI++) {
			Size += sizeof(unsigned int) + GetEleOrder(GetEleOrder(GetEleOrder(Domain, ISIManager_PageOrder), midI), ISIMPage_SuperIndex).Size;
		}

		GetUIntElement(UIntElement) = Size;

		ResizeElementFunction(UIntElement, Range);

		*(unsigned int*)Range.KeySpace = GetUIntElement(GetEleOrder(Domain, ISIManager_PageNumber));
		
		GetUIntElement(UIntElement) = sizeof(unsigned int);

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Domain, ISIManager_PageNumber)); midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, ISIManager_PageOrder), midI), ISIMPage_SuperIndex);
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamPutElementFunction(ParaPair, Range);

			GetUIntElement(UIntElement) += sizeof(unsigned int) + GetEleOrder(GetEleOrder(GetEleOrder(Domain, ISIManager_PageOrder), midI), ISIMPage_SuperIndex).Size;
		}

		return true;
	}

	Map IntentionalitySuperIndexManagerToInformation(&IntentionalitySuperIndexManager, &NullElementSet, IntentionalitySuperIndexManagerToInformationFunction);

	bool IntentionalitySuperIndexManagerUpdateParameterFunction(Element& Domain, Element& Range)
	{
		Element Page;

		unsigned int midI, midJ;

		Element UIntA, UIntB, UIntC;
		NewUIntElementFunction(EmptyElement, UIntA);
		NewUIntElementFunction(EmptyElement, UIntB);
		NewUIntElementFunction(EmptyElement, UIntC);

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		unsigned int UInt1, UInt2;

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, ISIManager_PageNumber)); midI++) {

			Page |= GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI), ISIMPage_Page);

			SuperIndexToUIntFunction(GetEleOrder(Page, 2), UIntA);
			SuperIndexToUIntFunction(GetEleOrder(Page, 1), UIntB);
			GetEleOrder(ParaPair, 0) |= UIntA;
			GetEleOrder(ParaPair, 1) |= UIntB;
			UIntSubFunction(ParaPair, UIntC);

			//UInt1 = GetUIntElement(UIntA) - IntentionalitySuperIndex::ISIOffset;
			//UInt1 = GetUIntElement(UIntB) - IntentionalitySuperIndex::ISIOffset;
			UInt1 = GetUIntElement(UIntC);

			SuperIndexToUIntFunction(GetEleOrder(Page, 3), UIntB);
			GetEleOrder(ParaPair, 0) |= UIntB;
			GetEleOrder(ParaPair, 1) |= UIntA;
			UIntSubFunction(ParaPair, UIntC);

			UInt2 = GetUIntElement(UIntC) + 1;

			for (midJ = 1; midJ < GetUIntElement(GetEleOrder(Page, 0)); midJ++) {
				SuperIndexToUIntFunction(GetEleOrder(Page, (midJ + 1) << 1), UIntA);
				SuperIndexToUIntFunction(GetEleOrder(Page, (midJ << 1) | 0x1), UIntB);
				GetEleOrder(ParaPair, 0) |= UIntA;
				GetEleOrder(ParaPair, 1) |= UIntB;
				UIntSubFunction(ParaPair, UIntC);

				UInt1 += GetUIntElement(UIntC) - 1;

				SuperIndexToUIntFunction(GetEleOrder(Page, ((midJ + 1) << 1) | 0x1), UIntB);
				GetEleOrder(ParaPair, 0) |= UIntB;
				GetEleOrder(ParaPair, 1) |= UIntA;
				UIntSubFunction(ParaPair, UIntC);

				UInt2 += GetUIntElement(UIntC) + 1;
			}

			GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI), ISIMPage_EmptyNumber)) = UInt1;

			GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI), ISIMPage_AllotNumber)) = UInt2;

			ZeroElementFunction(EmptyElement, Page);
		}

		return true;
	}

	Map IntentionalitySuperIndexManagerUpdateParameter(&NullElementSet, &IntentionalitySuperIndexManager, IntentionalitySuperIndexManagerUpdateParameterFunction);

	bool IntentionalitySuperIndexManagerSelectFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element Page;

		unsigned int midI, midJ;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(GetEleOrder(Domain, 1), ISIManager_PageNumber)); midI++) {
			Page |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), ISIManager_PageOrder), midI), ISIMPage_Page);

			for (midJ = 0; midJ < GetUIntElement(GetEleOrder(Page, 0)); midJ++) {
				GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(Page, (midJ + 1) << 1);

				SuperIndexGEFunction(ParaPair, BoolElement);

				if (GetBoolElement(BoolElement)) {
					GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
					GetEleOrder(ParaPair, 1) |= GetEleOrder(Page, ((midJ + 1) << 1) | 0x1);
					SuperIndexLEFunction(ParaPair, BoolElement);

					if (GetBoolElement(BoolElement)) {
						GetUIntElement(GetEleOrder(Range, 0)) = midI;
						GetUIntElement(GetEleOrder(Range, 1)) = midJ;
						ZeroElementFunction(EmptyElement, Page);
						return true;
					}
				}
			}

			ZeroElementFunction(EmptyElement, Page);
		}

		GetUIntElement(GetEleOrder(Range, 0)) = UINT_MAX;

		return true;
	}

	Map IntentionalitySuperIndexManagerSelect(&OrderedPairSet, &OrderedPairSet, IntentionalitySuperIndexManagerSelectFunction);

	bool IntentionalitySuperIndexManagerWeightedScreenFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;

		unsigned int EmptyNumber = 0;
		
		unsigned int UIntIndex;

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Domain, ISIManager_PageNumber)); midI++) {
			EmptyNumber += GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, ISIManager_PageOrder), midI), ISIMPage_EmptyNumber));
		}

		if (EmptyNumber == 0) {
			GetUIntElement(Range) = 0;
			return true;
		}

		UIntIndex = rand();
		UIntIndex %= EmptyNumber;

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Domain, ISIManager_PageNumber)); midI++) {
			if (UIntIndex <= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, ISIManager_PageOrder), midI), ISIMPage_EmptyNumber))) {
				GetUIntElement(Range) = midI;

				return true;
			}

			UIntIndex -= GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, ISIManager_PageOrder), midI), ISIMPage_EmptyNumber));
		}

		Element ExcElement;
		throw ExcElement;

		return true;
	}

	Map IntentionalitySuperIndexManagerWeightedScreen(&IntentionalitySuperIndexManager, &UIntSet, IntentionalitySuperIndexManagerWeightedScreenFunction);

	bool IntentionalitySuperIndexManagerMergeOrderFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndexManager_Struct;

		unsigned int midI;

		Element Page1;
		Element Page2;

		Page1 |= GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), GetUIntElement(Domain)), ISIMPage_Page);
		Page2 |= GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), GetUIntElement(Domain) + 1), ISIMPage_Page);

		ReleaseElementFunction(EmptyElement, GetEleOrder(Page1, (GetUIntElement(GetEleOrder(Page1, 0)) << 1) | 0x1));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Page2, 1));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Page2, 2));

		if (GetUIntElement(GetEleOrder(Page1, 0)) <= GetUIntElement(GetEleOrder(Page2, 0))) {
			CopyElementFunction(GetEleOrder(Page2, 3), GetEleOrder(Page2, 1));

			GetEleOrder(Page1, (GetUIntElement(GetEleOrder(Page1, 0)) << 1) | 0x1) &=
				GetEleOrder(Page2, 3);

			for (midI = 1; midI < GetUIntElement(GetEleOrder(Page2, 0)); midI++) {
				GetEleOrder(Page2, (midI << 1)) &= GetEleOrder(Page2, (midI + 1) << 1);
				GetEleOrder(Page2, (midI << 1) | 0x1) &= GetEleOrder(Page2, ((midI + 1) << 1) | 0x1);
			}

			GetUIntElement(GetEleOrder(Page2, 0))--;

			GetUIntElement(Domain)++;
		}
		else {
			CopyElementFunction(GetEleOrder(Page1, ((GetUIntElement(GetEleOrder(Page1, 0)) - 1) << 1) | 0x1),
				GetEleOrder(Page2, 1));

			GetEleOrder(Page2, 2) &= GetEleOrder(Page1, GetUIntElement(GetEleOrder(Page1, 0)) << 1);

			GetUIntElement(GetEleOrder(Page1, 0))--;
		}

		ZeroElementFunction(EmptyElement, Page1);
		ZeroElementFunction(EmptyElement, Page2);

		return true;
	}

	Map IntentionalitySuperIndexManagerMergeOrder(&UIntSet, &IntentionalitySuperIndexManager, IntentionalitySuperIndexManagerMergeOrderFunction);

	bool IntentionalitySuperIndexManagerMergePageFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ActivePage;
		Element AimPage;

		Element NewOrder;

		unsigned int midI, midJ;

		if (GetBoolElement(GetEleOrder(Domain, 1))) {
			AimPage |= GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), GetUIntElement(GetEleOrder(Domain, 0)) - 1), ISIMPage_Page);
			ActivePage |= GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), GetUIntElement(GetEleOrder(Domain, 0))), ISIMPage_Page);
		}
		else {
			AimPage |= GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), GetUIntElement(GetEleOrder(Domain, 0))), ISIMPage_Page);
			ActivePage |= GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), GetUIntElement(GetEleOrder(Domain, 0)) + 1), ISIMPage_Page);
		
			GetUIntElement(GetEleOrder(Domain, 0))++;
		}

		for (midI = 0, midJ = GetUIntElement(GetEleOrder(AimPage, 0)); midI < GetUIntElement(GetEleOrder(ActivePage, 0)); midI++, midJ++) {
			GetEleOrder(AimPage, (midJ + 1) << 1) &= GetEleOrder(ActivePage, (midI + 1) << 1);
			GetEleOrder(AimPage, ((midJ + 1) << 1) | 0x1) &= GetEleOrder(ActivePage, ((midI + 1) << 1) | 0x1);
		}

		Element* EleTest;
		EleTest = &GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), 2);

		GetUIntElement(GetEleOrder(AimPage, 0)) += GetUIntElement(GetEleOrder(ActivePage, 0));

		ReleaseElementFunction(EmptyElement, GetEleOrder(ActivePage, 0));
		ReleaseElementFunction(EmptyElement, GetEleOrder(ActivePage, 1));

		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder),
			GetUIntElement(GetEleOrder(Domain, 0))), ISIMPage_Page));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder),
			GetUIntElement(GetEleOrder(Domain, 0))), ISIMPage_SuperIndex));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder),
			GetUIntElement(GetEleOrder(Domain, 0))), ISIMPage_AllotNumber));
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder),
			GetUIntElement(GetEleOrder(Domain, 0))), ISIMPage_EmptyNumber));
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder),
				GetUIntElement(GetEleOrder(Domain, 0))));

		GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(Range, ISIManager_PageNumber)) - 1;
		UIntNewElementOrderFunction(UIntElement, NewOrder);

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Domain, 0)); midI++) {
			GetEleOrder(NewOrder, midI) &= GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI);
			EleTest = &GetEleOrder(NewOrder, midI);
		}
		for (midI++; midI < GetUIntElement(GetEleOrder(Range, ISIManager_PageNumber)); midI++) {
			GetEleOrder(NewOrder, midI - 1) &= GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI);
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ISIManager_PageOrder));
		GetEleOrder(Range, ISIManager_PageOrder) &= NewOrder;

		GetUIntElement(GetEleOrder(Range, ISIManager_PageNumber))--;

		ZeroElementFunction(EmptyElement, AimPage);
		ZeroElementFunction(EmptyElement, ActivePage);

		return true;
	}

	Map IntentionalitySuperIndexManagerMergePage(&OrderedPairSet, &IntentionalitySuperIndexManager, IntentionalitySuperIndexManagerMergePageFunction);

	bool LoginPageIntentionalitySuperIndexManagerFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element EleOrder;

		GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(Range, ISIManager_PageNumber)) + 1;
		UIntNewElementOrderFunction(UIntElement, EleOrder);

		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(Domain, 1)); midI++) {
			GetEleOrder(EleOrder, midI) &= GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI);
		}
		for (midI; midI < GetUIntElement(GetEleOrder(Range, ISIManager_PageNumber)); midI++) {
			GetEleOrder(EleOrder, midI + 1) &= GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI);
		}

		GetUIntElement(UIntElement) = 4;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(EleOrder, GetUIntElement(GetEleOrder(Domain, 1))));

		Element Page;
		Page |= GetEleOrder(EleOrder, GetUIntElement(GetEleOrder(Domain, 1)));

		CopyElementFunction(GetEleOrder(Domain, 0), GetEleOrder(Page, ISIMPage_SuperIndex));

		NewIntentionalityEmptyOrderFunction(EmptyElement, GetEleOrder(Page, ISIMPage_Page));

		NewUIntElementFunction(EmptyElement, GetEleOrder(Page, ISIMPage_AllotNumber));
		NewUIntElementFunction(EmptyElement, GetEleOrder(Page, ISIMPage_EmptyNumber));

		ZeroElementFunction(EmptyElement, Page);

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ISIManager_PageOrder));

		GetEleOrder(Range, ISIManager_PageOrder) &= EleOrder;
		GetUIntElement(GetEleOrder(Range, ISIManager_PageNumber))--;

		return true;
	}

	Map LoginPageIntentionalitySuperIndexManager(&OrderedPairSet, &IntentionalitySuperIndexManager, LoginPageIntentionalitySuperIndexManagerFunction);

	bool LogoutPageIntentionalitySuperIndexManagerFunction(Element& Domain, Element& Range)
	{
		if (GetUIntElement(GetEleOrder(Range, ISIManager_PageNumber)) == 0) {
			Element ExcElement;
			throw ExcElement;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element EleOrder;

		GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(Range, ISIManager_PageNumber)) - 1;
		UIntNewElementOrderFunction(UIntElement, EleOrder);

		unsigned int midI;
		for (midI = 0; midI < GetUIntElement(Domain); midI++) {
			GetEleOrder(EleOrder, midI) &= GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI);
		}
		for (midI++; midI < GetUIntElement(GetEleOrder(Range, ISIManager_PageNumber)); midI++) {
			GetEleOrder(EleOrder, midI - 1) &= GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI);
		}

		Element Page;
		Page |= GetEleOrder(EleOrder, GetUIntElement(Domain));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Page, ISIMPage_SuperIndex));

		ReleaseIntentionalityEmptyOrderFunction(EmptyElement, GetEleOrder(Page, ISIMPage_Page));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Page, ISIMPage_AllotNumber));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Page, ISIMPage_EmptyNumber));

		ZeroElementFunction(EmptyElement, Page);

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ISIManager_PageOrder));

		GetEleOrder(Range, ISIManager_PageOrder) &= EleOrder;
		GetUIntElement(GetEleOrder(Range, ISIManager_PageNumber))++;

		return true;
	}

	Map LogoutPageIntentionalitySuperIndexManager(&UIntSet, &IntentionalitySuperIndexManager, LogoutPageIntentionalitySuperIndexManagerFunction);

	bool PageIntentionalitySuperIndexManagerSubsectionFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndexManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element NewOrder;

		GetUIntElement(UIntElement) = GetUIntElement(GetEleOrder(Range, ISIManager_PageNumber)) + 1;

		UIntNewElementOrderFunction(UIntElement, NewOrder);

		unsigned int midI, midJ;

		for (midI = 0; midI <= GetUIntElement(Domain); midI++) {
			GetEleOrder(NewOrder, midI) &= GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI);
		}
		for (midI; midI < GetUIntElement(GetEleOrder(Range, ISIManager_PageNumber)); midI++) {
			GetEleOrder(NewOrder, midI + 1) &= GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI);	
		}

		GetUIntElement(UIntElement) = 4;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(NewOrder, GetUIntElement(Domain) + 1));
		NewIntentionalityEmptyOrderFunction(EmptyElement, GetEleOrder(GetEleOrder(NewOrder, GetUIntElement(Domain) + 1), ISIMPage_Page));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(NewOrder, GetUIntElement(Domain) + 1), ISIMPage_EmptyNumber));
		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(NewOrder, GetUIntElement(Domain) + 1), ISIMPage_AllotNumber));

		Element ActivePage;
		ActivePage |= GetEleOrder(GetEleOrder(NewOrder, GetUIntElement(Domain)), ISIMPage_Page);

		Element NextPage;
		NextPage |= GetEleOrder(GetEleOrder(NewOrder, GetUIntElement(Domain) + 1), ISIMPage_Page);

		unsigned int MidUInt;
		MidUInt = ISIManager_PageSize / 2;

		for (midI = 0, midJ = MidUInt; midJ < ISIManager_PageSize; midJ++, midI++) {
			GetEleOrder(NextPage, (midI + 1) << 1) &= GetEleOrder(ActivePage, (midJ + 1) << 1);
			GetEleOrder(NextPage, ((midI + 1) << 1) | 0x1) &= GetEleOrder(ActivePage, ((midJ + 1) << 1) | 0x1);
		}

		GetUIntElement(GetEleOrder(ActivePage, 0)) = MidUInt;
		GetUIntElement(GetEleOrder(NextPage, 0)) = ISIManager_PageSize - MidUInt;

		CopyElementFunction(GetEleOrder(ActivePage, (MidUInt << 1) | 0x1), GetEleOrder(NextPage, 1));

		GetUIntElement(GetEleOrder(Range, ISIManager_PageNumber))++;

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ISIManager_PageOrder));
		GetEleOrder(Range, ISIManager_PageOrder) &= NewOrder;

		ZeroElementFunction(EmptyElement, ActivePage);
		ZeroElementFunction(EmptyElement, NextPage);

		return true;
	}

	Map PageIntentionalitySuperIndexManagerSubsection(&UIntSet, &IntentionalitySuperIndexManager, PageIntentionalitySuperIndexManagerSubsectionFunction);

	bool FstreamWriteIntentionalitySuperIndexManagerFunction(Element& Domain, Element& Range)
	{
		unsigned int midI;

		PutElementToFstreamFunction(GetEleOrder(Domain, ISIManager_PageNumber), Range);

		for (midI = 0; midI < GetUIntElement(GetEleOrder(Domain, ISIManager_PageNumber)); midI++) {
			PutElementToFstreamFunction(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, ISIManager_PageOrder), midI), ISIMPage_SuperIndex), Range);
			PutElementToFstreamFunction(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, ISIManager_PageOrder), midI), ISIMPage_EmptyNumber), Range);
		}

		return true;
	}

	Map FstreamWriteIntentionalitySuperIndexManager(&IntentionalitySuperIndexManager, &FstreamSet, FstreamWriteIntentionalitySuperIndexManagerFunction);

	bool FirstSuperIndexIntentionalitySuperIndexManagerFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndexManager_Struct;

		CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, ISIManager_PageOrder), 0), ISIMPage_Page), 2), Range);

		return true;
	}

	Map FirstSuperIndexIntentionalitySuperIndexManager(&IntentionalitySuperIndexManager, &NullElementSet, FirstSuperIndexIntentionalitySuperIndexManagerFunction);

	bool NextSuperIndexIntentionalitySuperIndexManagerFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndexManager_Struct;

		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element ResultPair;
		NewOrderedPairFunction(EmptyElement, ResultPair);

		Element ResultPageIndex;
		NewUIntElementFunction(EmptyElement, ResultPageIndex);
		Element ResultPageInsideIndex;
		NewUIntElementFunction(EmptyElement, ResultPageInsideIndex);

		GetEleOrder(ResultPair, 0) |= ResultPageIndex;
		GetEleOrder(ResultPair, 1) |= ResultPageInsideIndex;
		
		IntentionalitySuperIndexManagerSelectFunction(Domain, ResultPair);

		if (GetUIntElement(ResultPageIndex) == UINT_MAX) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1),
			ISIManager_PageOrder),
			GetUIntElement(ResultPageIndex)),
			ISIMPage_Page),
			((GetUIntElement(ResultPageInsideIndex) + 1) << 1) | 0x1);
		ElementEqualFunction(ParaPair, BoolElement);

		if (GetBoolElement(BoolElement)) {
			if (GetUIntElement(ResultPageInsideIndex) ==
				GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1),
					ISIManager_PageOrder),
					GetUIntElement(ResultPageIndex)),
					ISIMPage_Page),
					0))) {
				if (GetUIntElement(ResultPageIndex) == GetUIntElement(GetEleOrder(GetEleOrder(Domain, 1), ISIManager_PageNumber))) {
					SuperIndexSuccessFunction(GetEleOrder(Domain, 0), Range);
				}
				else {
					CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), 
						ISIManager_PageOrder), 
						GetUIntElement(ResultPageIndex) + 1),
						ISIMPage_Page),
						2),
						Range);
				}
			}
			else {
				CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1),
					ISIManager_PageOrder),
					GetUIntElement(ResultPageIndex)),
					ISIMPage_Page),
					(GetUIntElement(ResultPageInsideIndex) + 2) << 1),
					Range);
			}
		}
		else {
			SuperIndexSuccessFunction(GetEleOrder(Domain, 0), Range);
		}

		return true;
	}

	Map NextSuperIndexIntentionalitySuperIndexManager(&OrderedPairSet, &NullElementSet, NextSuperIndexIntentionalitySuperIndexManagerFunction);

	bool OutTestIntentionalitySuperIndexManagerFunction(Element& Domain, Element& Range)
	{
		Element ResultPair;
		NewOrderedPairFunction(EmptyElement, ResultPair);
		
		Element ResultPageIndex;
		NewUIntElementFunction(EmptyElement, ResultPageIndex);
		Element ResultPageInsideIndex;
		NewUIntElementFunction(EmptyElement, ResultPageInsideIndex);

		GetEleOrder(ResultPair, 0) |= ResultPageIndex;
		GetEleOrder(ResultPair, 1) |= ResultPageInsideIndex;

		IntentionalitySuperIndexManagerSelectFunction(Domain, ResultPair);

		if (GetUIntElement(ResultPageIndex) == UINT_MAX) {
			GetBoolElement(Range) = true;
		}
		else {
			GetBoolElement(Range) = false;
		}

		return true;
	}

	Map OutTestIntentionalitySuperIndexManager(&OrderedPairSet, &BoolSet, OutTestIntentionalitySuperIndexManagerFunction);

	bool ReleaseIntentionalitySuperIndexManagerFunction(Element& Domain, Element& Range)
	{
		if (NullElementSetTest(Range, NullElementSet)) {
			return true;
		}

		if (!NullElementSetTest(GetEleOrder(Range, ISIManager_PageNumber), NullElementSet)) {
			unsigned int midI;

			for (midI = 0; midI < GetUIntElement(GetEleOrder(Range, ISIManager_PageNumber)); midI++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI), ISIMPage_SuperIndex));
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI), ISIMPage_EmptyNumber));
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI), ISIMPage_AllotNumber));

				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, ISIManager_PageOrder), midI));
			}

			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ISIManager_PageOrder));
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ISIManager_PageNumber));
		}

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseIntentionalitySuperIndexManager(&NullElementSet, &IntentionalitySuperIndexManager, ReleaseIntentionalitySuperIndexManagerFunction);

	bool NewIntentionalitySuperIndexManagerLoginFeatureFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndexManager_Struct;
		using namespace IntentionalitySuperIndexManagerLoginFeature;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = ISIMLF_Length;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewBoolElementFunction(EmptyElement, GetEleOrder(Range, ISIMLF_First));
		NewBoolElementFunction(EmptyElement, GetEleOrder(Range, ISIMLF_End));
		NewBoolElementFunction(EmptyElement, GetEleOrder(Range, ISIMLF_MergeOrder));
		NewBoolElementFunction(EmptyElement, GetEleOrder(Range, ISIMLF_PageEnd));

		if (GetUIntElement(GetEleOrder(Domain, 1)) + 1 == GetUIntElement(GetEleOrder(GetEleOrder(Domain, 0), ISIManager_PageNumber))) {
			GetBoolElement(GetEleOrder(Range, ISIMLF_PageEnd)) = true;
		}
		else {
			GetBoolElement(GetEleOrder(Range, ISIMLF_PageEnd)) = false;
		}

		Element Page;
		Page |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 0), ISIManager_PageOrder),
			GetUIntElement(GetEleOrder(Domain, 1))), ISIMPage_Page);

		Element NextSuperIndex;
		ZeroElementFunction(EmptyElement, NextSuperIndex);
		Element LastSuperIndex;
		
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		if (GetUIntElement(GetEleOrder(Domain, 2)) == 2) {

			GetBoolElement(GetEleOrder(Range, ISIMLF_First)) = true;

			GetBoolElement(GetEleOrder(Range, ISIMLF_End)) = false;

			SuperIndexSuccessFunction(GetEleOrder(Page, 1), LastSuperIndex);
			SuperIndexSuccessFunction(LastSuperIndex, NextSuperIndex);

			GetEleOrder(ParaPair, 0) |= NextSuperIndex;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Page, 2);
			ElementEqualFunction(ParaPair, BoolElement);

			if (GetBoolElement(BoolElement)) {
				GetBoolElement(GetEleOrder(Range, ISIMLF_MergeOrder)) = true;
			}
			else {
				GetBoolElement(GetEleOrder(Range, ISIMLF_MergeOrder)) = false;
			}

			ZeroElementFunction(EmptyElement, Page);
			return true;
		}

		unsigned int PageEnd;
		PageEnd = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 0), ISIManager_PageOrder), GetUIntElement(GetEleOrder(Domain, 1))), ISIMPage_Page), 0));
		PageEnd = (PageEnd << 1) | 0x1;

		if (GetUIntElement(GetEleOrder(Domain, 2)) == PageEnd) {
			GetBoolElement(GetEleOrder(Range, ISIMLF_First)) = false;

			GetBoolElement(GetEleOrder(Range, ISIMLF_End)) = true;

			if (GetUIntElement(GetEleOrder(Domain, 1)) + 1 ==
				GetUIntElement(GetEleOrder(GetEleOrder(Domain, 0), ISIManager_PageNumber))) {
				GetBoolElement(GetEleOrder(Range, ISIMLF_MergeOrder)) = false;

				ZeroElementFunction(EmptyElement, Page);
				return true;
			}

			Element NextPage;
			NextPage |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, 0), ISIManager_PageOrder),
					GetUIntElement(GetEleOrder(Domain, 1)) + 1),
				ISIMPage_Page);

			SuperIndexSuccessFunction(GetEleOrder(Page, PageEnd), LastSuperIndex);
			SuperIndexSuccessFunction(LastSuperIndex, NextSuperIndex);

			GetEleOrder(ParaPair, 0) |= NextSuperIndex;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(NextPage, 2);
			ElementEqualFunction(ParaPair, BoolElement);

			if (GetBoolElement(BoolElement)) {
				GetBoolElement(GetEleOrder(Range, ISIMLF_MergeOrder)) = true;
			}
			else {
				GetBoolElement(GetEleOrder(Range, ISIMLF_MergeOrder)) = false;
			}

			ZeroElementFunction(EmptyElement, Page);
			ZeroElementFunction(EmptyElement, NextPage);
			return true;
		}

		GetBoolElement(GetEleOrder(Range, ISIMLF_First)) = false;
		GetBoolElement(GetEleOrder(Range, ISIMLF_End)) = false;

		Element UIntElement1;
		NewUIntElementFunction(EmptyElement, UIntElement1);
		Element UIntElement2;
		NewUIntElementFunction(EmptyElement, UIntElement2);

		if (GetUIntElement(GetEleOrder(Domain, 2)) % 2 == 0) {
			SuperIndexToUIntFunction(GetEleOrder(Page, GetUIntElement(GetEleOrder(Domain, 2)) - 1), UIntElement1);
			SuperIndexToUIntFunction(GetEleOrder(Page, GetUIntElement(GetEleOrder(Domain, 2))), UIntElement2);
		}
		else {
			SuperIndexToUIntFunction(GetEleOrder(Page, GetUIntElement(GetEleOrder(Domain, 2))), UIntElement1);
			SuperIndexToUIntFunction(GetEleOrder(Page, GetUIntElement(GetEleOrder(Domain, 2)) + 1), UIntElement2);
		}

		unsigned int UIntTest;
		UIntTest = GetUIntElement(UIntElement1) - IntentionalitySuperIndex::ISIOffset;
		UIntTest = GetUIntElement(UIntElement2) - IntentionalitySuperIndex::ISIOffset;

		GetUIntElement(UIntElement1) += 2;

		if (GetUIntElement(UIntElement1) == GetUIntElement(UIntElement2)) {
			GetBoolElement(GetEleOrder(Range, ISIMLF_MergeOrder)) = true;
		}
		else {
			GetBoolElement(GetEleOrder(Range, ISIMLF_MergeOrder)) = false;
		}

		ZeroElementFunction(EmptyElement, Page);
		return true;
	}

	Map NewIntentionalitySuperIndexManagerLoginFeature(&ElementOrderSet, &NullElementSet, NewIntentionalitySuperIndexManagerLoginFeatureFunction);

	bool ReleaseIntentionalitySuperIndexManagerLoginFeatureFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndexManagerLoginFeature;

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ISIMLF_First));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ISIMLF_End));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ISIMLF_MergeOrder));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ISIMLF_PageEnd));

		ReleaseElementFunction(EmptyElement, Range);

		return false;
	}

	Map ReleaseIntentionalitySuperIndexManagerLoginFeature(&NullElementSet, &ElementOrderSet, ReleaseIntentionalitySuperIndexManagerLoginFeatureFunction);

	bool NewIntentionalitySuperIndex_1_2_MergeFeatureFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndex_1_2_MergeFeature;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = ISIMF_Length;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewBoolElementFunction(EmptyElement, GetEleOrder(Range, ISIMF_Last));
		NewBoolElementFunction(EmptyElement, GetEleOrder(Range, ISIMF_Next));
		NewBoolElementFunction(EmptyElement, GetEleOrder(Range, ISIMF_Merge));
		NewBoolElementFunction(EmptyElement, GetEleOrder(Range, ISIMF_Zero));

		Element ActivePage;
		ActivePage |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
			Domain, 0), ISIManager_PageOrder), GetUIntElement(GetEleOrder(Domain, 1))), ISIMPage_Page);

		Element AdjacentPage;

		if (GetUIntElement(GetEleOrder(ActivePage, 0)) == 0) {
			GetBoolElement(GetEleOrder(Range, ISIMF_Zero)) = true;

			if (GetUIntElement(GetEleOrder(Domain, 1)) == 0) {
				GetBoolElement(GetEleOrder(Range, ISIMF_Last)) = false;
			}
			else {
				GetBoolElement(GetEleOrder(Range, ISIMF_Last)) = true;
			}

			if (GetUIntElement(GetEleOrder(Domain, 1)) ==
				GetUIntElement(GetEleOrder(GetEleOrder(Domain, 0), ISIManager_PageNumber)) - 1) {
				GetBoolElement(GetEleOrder(Range, ISIMF_Next)) = false;
			}
			else {
				GetBoolElement(GetEleOrder(Range, ISIMF_Next)) = true;
			}

			GetBoolElement(GetEleOrder(Range, ISIMF_Merge)) = false;

			ZeroElementFunction(EmptyElement, ActivePage);

			return true;
		}

		GetBoolElement(GetEleOrder(Range, ISIMF_Zero)) = false;

		if (GetUIntElement(GetEleOrder(ActivePage, 0)) < (ISIManager_PageSize * ISIMF_MergeThreshold)) {
			if (GetUIntElement(GetEleOrder(Domain, 1)) != 0) {
				AdjacentPage |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, 0), ISIManager_PageOrder), GetUIntElement(GetEleOrder(Domain, 1)) - 1), ISIMPage_Page);

				if (GetUIntElement(GetEleOrder(AdjacentPage, 0)) < (ISIManager_PageSize * ISIMF_MergeThreshold)) {
					GetBoolElement(GetEleOrder(Range, ISIMF_Last)) = true;
					GetBoolElement(GetEleOrder(Range, ISIMF_Merge)) = true;

					GetBoolElement(GetEleOrder(Range, ISIMF_Next)) = false;

					ZeroElementFunction(EmptyElement, ActivePage);
					ZeroElementFunction(EmptyElement, AdjacentPage);

					return true;
				}
			}

			if (GetUIntElement(GetEleOrder(Domain, 1)) != (GetUIntElement(GetEleOrder(GetEleOrder(Domain, 0), ISIManager_PageNumber)) - 1)) {
				AdjacentPage  |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, 0), ISIManager_PageOrder), GetUIntElement(GetEleOrder(Domain, 1)) + 1), ISIMPage_Page);

				if (GetUIntElement(GetEleOrder(AdjacentPage, 0)) < (ISIManager_PageSize * ISIMF_MergeThreshold)) {
					GetBoolElement(GetEleOrder(Range, ISIMF_Next)) = true;
					GetBoolElement(GetEleOrder(Range, ISIMF_Merge)) = true;

					GetBoolElement(GetEleOrder(Range, ISIMF_Last)) = false;

					ZeroElementFunction(EmptyElement, ActivePage);
					ZeroElementFunction(EmptyElement, AdjacentPage);

					return true;
				}
			}
		}

		GetBoolElement(GetEleOrder(Range, ISIMF_Last)) = false;
		GetBoolElement(GetEleOrder(Range, ISIMF_Next)) = false;
		GetBoolElement(GetEleOrder(Range, ISIMF_Merge)) = false;

		ZeroElementFunction(EmptyElement, ActivePage);
		ZeroElementFunction(EmptyElement, AdjacentPage);

		return true;
	}

	Map NewIntentionalitySuperIndex_1_2_MergeFeature(&OrderedPairSet, &NullElementSet, NewIntentionalitySuperIndex_1_2_MergeFeatureFunction);

	bool ReleaseIntentionalitySuperIndex_1_2_MergeFeatureFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndex_1_2_MergeFeature;

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ISIMF_Last));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ISIMF_Next));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ISIMF_Merge));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ISIMF_Zero));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseIntentionalitySuperIndex_1_2_MergeFeature(&NullElementSet, &ElementOrderSet, ReleaseIntentionalitySuperIndex_1_2_MergeFeatureFunction);

	bool NewIntentionalitySuperIndexManagerLogoutFeatureFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndexManagerLogoutFeature;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		GetUIntElement(UIntElement) = ISIMLF_Length;
		UIntNewElementOrderFunction(UIntElement, Range);

		NewBoolElementFunction(EmptyElement, GetEleOrder(Range, ISIMLF_Merge));
		NewBoolElementFunction(EmptyElement, GetEleOrder(Range, ISIMLF_Subsection));
		NewBoolElementFunction(EmptyElement, GetEleOrder(Range, ISIMLF_Last));
		NewBoolElementFunction(EmptyElement, GetEleOrder(Range, ISIMLF_End));
		NewBoolElementFunction(EmptyElement, GetEleOrder(Range, ISIMLF_Side));

		Element Page;

		Page |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 3), ISIManager_PageOrder),
			GetUIntElement(GetEleOrder(Domain, 1))),
			ISIMPage_Page);

		if (GetUIntElement(GetEleOrder(GetEleOrder(Domain, 3), ISIManager_PageNumber)) - 1 == GetUIntElement(GetEleOrder(Domain, 1))) {
			GetBoolElement(GetEleOrder(Range, ISIMLF_Last)) = true;
		}
		else {
			GetBoolElement(GetEleOrder(Range, ISIMLF_Last)) = false;
		}

		if (GetUIntElement(GetEleOrder(Domain, 2)) == GetUIntElement(GetEleOrder(Page, 0)) - 1) {
			GetBoolElement(GetEleOrder(Range, ISIMLF_End)) = true;
		}
		else {
			GetBoolElement(GetEleOrder(Range, ISIMLF_End)) = false;
		}

		GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Page, (GetUIntElement(GetEleOrder(Domain, 2)) + 1) << 1);
		ElementEqualFunction(ParaPair, BoolElement);
		if (GetBoolElement(BoolElement)) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Page, ((GetUIntElement(GetEleOrder(Domain, 2)) + 1) << 1) | 0x1);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				GetBoolElement(GetEleOrder(Range, ISIMLF_Merge)) = true;
				GetBoolElement(GetEleOrder(Range, ISIMLF_Subsection)) = false;
			}
			else {
				GetBoolElement(GetEleOrder(Range, ISIMLF_Merge)) = false;
				GetBoolElement(GetEleOrder(Range, ISIMLF_Subsection)) = false;
				GetBoolElement(GetEleOrder(Range, ISIMLF_Side)) = true;
			}
		}
		else {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Page, ((GetUIntElement(GetEleOrder(Domain, 2)) + 1) << 1) | 0x1);
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				GetBoolElement(GetEleOrder(Range, ISIMLF_Side)) = false;
				GetBoolElement(GetEleOrder(Range, ISIMLF_Merge)) = false;
				GetBoolElement(GetEleOrder(Range, ISIMLF_Subsection)) = false;
			}
			else {
				GetBoolElement(GetEleOrder(Range, ISIMLF_Merge)) = false;
				GetBoolElement(GetEleOrder(Range, ISIMLF_Subsection)) = true;
			}
		}

		ZeroElementFunction(EmptyElement, Page);

		return true;
	}

	Map NewIntentionalitySuperIndexManagerLogoutFeature(&ElementOrderSet, &NullElementSet, NewIntentionalitySuperIndexManagerLogoutFeatureFunction);

	bool ReleaseIntentionalitySuperIndexManagerLogoutFeatureFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndexManagerLogoutFeature;

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ISIMLF_Subsection));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ISIMLF_Merge));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ISIMLF_Last));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ISIMLF_End));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ISIMLF_Side));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseIntentionalitySuperIndexManagerLogoutFeature(&NullElementSet, &ElementOrderSet, ReleaseIntentionalitySuperIndexManagerLogoutFeatureFunction);

	bool IntentionalitySuperIndexOrderTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			unsigned int midI;
			for (midI = 0; midI < GetEleOrderSize(Ele); midI++) {
				if (!SuperIndexSetTest(GetEleOrder(Ele, midI), SuperIndexSet)) {
					return false;
				}
			}
			return true;
		}
		return false;
	}

	Set IntentionalitySuperIndexOrder(EmptyElement, IntentionalitySuperIndexOrderTest);

	namespace IntentionalityCreater {

		using namespace IntentionalitySuperIndex;

		bool CreateSuperIndexManagerInitializeInformationFunction(Element& Domain, Element& Range)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			unsigned int Length;
			Length = sizeof(unsigned int);

			Element FirstPageSuperIndex;
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::One_SuperIndex;
			UIntToSuperIndexFunction(UIntElement, FirstPageSuperIndex);

			Length += sizeof(unsigned int) + FirstPageSuperIndex.Size;

			GetUIntElement(UIntElement) = Length;
			ResizeElementFunction(UIntElement, Range);

			*(unsigned int*)Range.KeySpace = 1;

			GetUIntElement(UIntElement) = sizeof(unsigned int);
			GetEleOrder(ParaPair, 0) |= FirstPageSuperIndex;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamPutElementFunction(ParaPair, Range);

			return true;
		}

		Map CreateSuperIndexManagerInitializeInformation(&NullElementSet, &NullElementSet, CreateSuperIndexManagerInitializeInformationFunction);

		bool CreateSuperIndexManagerIntentionalityFunction(Element& Domain, Element& Range)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			Element SuperIndexElement;

			Element IntentionalityObject;
			Element Information;

			Element SelectSuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + ISIMI;
			UIntToSuperIndexFunction(UIntElement, SelectSuperIndex);

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(SelectSuperIndex, Address);

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::out | std::ios::trunc | std::ios::binary;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			NewIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityObject);

			CreateSuperIndexManagerInitializeInformationFunction(EmptyElement, Information);

			GetEleOrder(ParaPair, 0) |= SuperIndexElement;
			GetEleOrder(ParaPair, 1) |= IntentionalityObject;
			SelectIntentionalityObjectFunction(ParaPair, UIntElement);

			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) &= Information;
			PutIntentionalityObjectFunction(ParaPair, IntentionalityObject);

			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateSuperIndexManagerIntentionality(&NullElementSet, &NullElementSet, CreateSuperIndexManagerIntentionalityFunction);

		bool CreateFirstEmptyOrderFunction(Element& Domain, Element& Range)
		{
			NewIntentionalityEmptyOrderFunction(EmptyElement, Range);

			GetUIntElement(GetEleOrder(Range, 0)) = 1;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ISIMI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(Range, 1));

			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ISIMI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(Range, 2));

			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SIIDI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(Range, 3));

			return true;
		}

		Map CreateFirstEmptyOrder(&NullElementSet, &NullElementSet, CreateFirstEmptyOrderFunction);

		bool CreateFirstEmptyOrderIntentionalityFunction(Element& Domain, Element& Range)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element IntentionalityObject;

			Element SelectSuperIndex;
			GetUIntElement(UIntElement) = ISIOffset + One_SuperIndex;
			UIntToSuperIndexFunction(UIntElement, SelectSuperIndex);

			Element SuperIndexElement;
			Element StreamElement;

			Element Address;
			IntentionalitySuperIndexToTxtAddressFunction(SelectSuperIndex, Address);

			Element IntentionalityFstream;
			NewFstreamFunction(EmptyElement, IntentionalityFstream);

			GetUIntElement(UIntElement) = std::ios::out | std::ios::trunc | std::ios::binary;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, IntentionalityFstream);

			NewIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, IntentionalityObject);

			{
				Element FirstEmptyOrder;
				
				CreateFirstEmptyOrderFunction(EmptyElement, FirstEmptyOrder);

				IntentionalityEmptyOrderToInformationFunction(FirstEmptyOrder, StreamElement);

				ReleaseIntentionalityEmptyOrderFunction(EmptyElement, FirstEmptyOrder);
			}

			GetEleOrder(ParaPair, 0) |= SuperIndexElement;
			GetEleOrder(ParaPair, 1) |= IntentionalityObject;
			SelectIntentionalityObjectFunction(ParaPair, UIntElement);

			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) &= StreamElement;
			PutIntentionalityObjectFunction(ParaPair, IntentionalityObject);

			FstreamWriteIntentionalityObjectFunction(IntentionalityObject, IntentionalityFstream);

			CloseFstreamFunction(EmptyElement, IntentionalityFstream);
			ReleaseFstreamFunction(EmptyElement, IntentionalityFstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, IntentionalityObject);

			return true;
		}

		Map CreateFirstEmptyOrderIntentionality(&NullElementSet, &NullElementSet, CreateFirstEmptyOrderIntentionalityFunction);

		bool CreateCannedDataIntentionalityObjectFunction(Element& Domain, Element& Range)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element Fstream;
			NewFstreamFunction(EmptyElement, Fstream);

			Element CannedSuperIndex;
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
			UIntToSuperIndexFunction(UIntElement, CannedSuperIndex);

			Element FstreamAddress;
			IntentionalitySuperIndexToTxtAddressFunction(CannedSuperIndex, FstreamAddress);

			GetUIntElement(UIntElement) = std::ios::out | std::ios::trunc | std::ios::binary;
			GetEleOrder(ParaPair, 0) |= FstreamAddress;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, Fstream);

			Element CannedDataObject;

			FstreamWriteIntentionalityObjectFunction(CannedDataObject, Fstream);

			CloseFstreamFunction(EmptyElement, Fstream);
			ReleaseFstreamFunction(EmptyElement, Fstream);

			return true;
		}

		Map CreateCannedDataIntentionalityObject(&NullElementSet, &NullElementSet, CreateCannedDataIntentionalityObjectFunction);

		bool CreateSuperIndexIntentionalityDictionariesFunction(Element& Domain, Element& Range)
		{
			using namespace IntentionalitySuperIndexDictionaries_Struct;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);

			Element SuperIndexElement;
			Element StreamElement;

			Element DictionariesSuperIndex;
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SIIDI;
			UIntToSuperIndexFunction(UIntElement, DictionariesSuperIndex);

			Element FstreamAddress;
			IntentionalitySuperIndexToTxtAddressFunction(DictionariesSuperIndex, FstreamAddress);

			Element DictionariesFstream;
			NewFstreamFunction(EmptyElement, DictionariesFstream);

			GetUIntElement(UIntElement) = std::ios::out | std::ios::trunc | std::ios::binary;
			GetEleOrder(ParaOrder, 0) |= FstreamAddress;
			GetEleOrder(ParaOrder, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaOrder, DictionariesFstream);

			Element Dictionaries;
			NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, Dictionaries);

			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(Dictionaries, ISID_Order));

			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Dictionaries, ISID_Order), 0));
			GetUIntElement(GetEleOrder(GetEleOrder(Dictionaries, ISID_Order), 0)) = 1;

			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ISIMI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(Dictionaries, ISID_Order), 1));

			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SIIDI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(Dictionaries, ISID_Order), 2));

			Element DictionariesObject;

			NewIntentionalityObjectFunction(EmptyElement, DictionariesObject);

			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			AddIntentionalityObjectFunction(SuperIndexElement, DictionariesObject);

			IntentionalitySuperIndexDictionariesToInformationFunction(Dictionaries, StreamElement);

			GetEleOrder(ParaOrder, 0) |= SuperIndexElement;
			GetEleOrder(ParaOrder, 1) |= DictionariesObject;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) &= StreamElement;
			PutIntentionalityObjectFunction(ParaOrder, DictionariesObject);

			FstreamWriteIntentionalityObjectFunction(DictionariesObject, DictionariesFstream);

			ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, Dictionaries);
			ReleaseIntentionalityObjectFunction(EmptyElement, DictionariesObject);

			CloseFstreamFunction(EmptyElement, DictionariesFstream);
			ReleaseFstreamFunction(EmptyElement, DictionariesFstream);

			return true;
		}

		Map CreateSuperIndexIntentionalityDictionaries(&NullElementSet, &NullElementSet, CreateSuperIndexIntentionalityDictionariesFunction);
	}

	using namespace IntentionalitySuperIndexDictionaries_Struct;

	bool IntentionalitySuperIndexDictionariesTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if(GetEleOrderSize(Ele) == 2){
				if (SuperIndexSetTest(GetEleOrder(Ele, ISID_SuperIndex), SuperIndexSet)){
					if (NullElementSetTest(GetEleOrder(Ele, ISID_Order), NullElementSet)) {
						return true;
					}
					else {
						if (ElementOrderSetTest(GetEleOrder(Ele, ISID_Order), ElementOrderSet)) {
							unsigned int Length;
							Length = GetUIntElement(GetEleOrder(GetEleOrder(Ele, ISID_Order), 0));
							if (GetEleOrderSize(GetEleOrder(Ele, ISID_Order)) == (Length << 1) + 1) {
								return true;
							}
						}

						return false;
					}
				}
			}
		}
		return false;
	}

	Set IntentionalitySuperIndexDictionaries(EmptyElement, IntentionalitySuperIndexDictionariesTest);

	bool NewIntentionalitySuperIndexDictionariesFunction(Element& Domain, Element& Range)
	{
		NewOrderedPairFunction(EmptyElement, Range);

		return true;
	}

	Map NewIntentionalitySuperIndexDictionaries(&NullElementSet, &NullElementSet, NewIntentionalitySuperIndexDictionariesFunction);

	bool SetIntentionalitySuperIndexDictionariesSuperIndexFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, ISID_SuperIndex), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, ISID_SuperIndex) &= Domain;

		return true;
	}

	Map SetIntentionalitySuperIndexDictionariesSuperIndex(&SuperIndexSet, &IntentionalitySuperIndexDictionaries, SetIntentionalitySuperIndexDictionariesSuperIndexFunction);

	bool SetIntentionalitySuperIndexDictionariesOrderFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, ISID_Order), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, ISID_Order) &= Domain;

		return true;
	}

	Map SetIntentionalitySuperIndexDictionariesOrder(&ElementOrderSet, &IntentionalitySuperIndexDictionaries, SetIntentionalitySuperIndexDictionariesOrderFunction);

	static bool SafeSI2Txt(Element& SI, Element& Out)
{
	__try { IntentionalitySuperIndexToTxtAddressFunction(SI, Out); return true; }
	__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

	static bool SafeOpenFS(Element& Addr, Element& FS)
{
	__try { OpenFstreamFunction(Addr, FS); return true; }
	__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

	static bool SafeReadObj(Element& FS, Element& Obj)
{
	__try { FstreamReadIntentionalityObjectFunction(FS, Obj); return true; }
	__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

	static bool SafeLoginEES(Element& P, Element& R)
{
	__try { LoginElementEnvironmentSearcherFunction(P, R); return true; }
	__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

	static bool SafePutEES(Element& P, Element& R)
{
	__try { PutElementEnvironmentSearcherFunction(P, R); return true; }
	__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

	bool SystemLoginIntentionalitySuperIndexDictionariesFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element Fstream;
		NewFstreamFunction(EmptyElement, Fstream);

		Element FstreamAddress;
		ZeroElementFunction(EmptyElement, FstreamAddress);

		Element IntentionalityObject;
		ZeroElementFunction(EmptyElement, IntentionalityObject);

		Element FirstSuperIndex;
		Element NextSuperIndex;

		bool WhileState;

		unsigned int midI;
		Element& LoginOrder = GetEleOrder(GetEleOrder(Domain, 1), ISID_Order);
		unsigned int BaseI = 1;
		unsigned int Length;
		if (GetEleOrderSize(LoginOrder) == 2) Length = 1, BaseI = 0;
		else Length = GetUIntElement(GetEleOrder(LoginOrder, 0));
		IMDiagF( "[SysLogin] ordsz=%u len=%u base=%u\n", GetEleOrderSize(LoginOrder), Length, BaseI);
		for (midI = 0; midI < Length; midI++) {
			CopyElementFunction(GetEleOrder(LoginOrder, BaseI + (midI << 1)), FirstSuperIndex);

			WhileState = true;

			while (WhileState) {
				GetEleOrder(ParaOrder, 0) |= FirstSuperIndex;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(LoginOrder, BaseI + (midI << 1) + 1);

				try { ElementEqualFunction(ParaOrder, BoolElement); } catch (...) { WhileState = false; break; }
				if (GetBoolElement(BoolElement)) {
					WhileState = false;
				}

				// ISID 区间允许空洞（如档案保留槽）：先读对象文件，读成功才
				// 注册键并写入——缺失/损坏的对象直接跳过，不产生任何键记录。
				bool Logged = false;
				try {
					IMDiagF( "[SysLogin] iter begin\n");
					if (!SafeSI2Txt(FirstSuperIndex, FstreamAddress)) { IMDiagF("[SysLogin] fail addr\n"); Element ExcX; throw ExcX; }

					if (!SafeOpenFS(FstreamAddress, Fstream)) { IMDiagF("[SysLogin] fail open\n"); Element ExcX; throw ExcX; }
					if (!GetFstreamElement(Fstream).is_open()) { IMDiagF("[SysLogin] fail isopen\n");
						Element ExcElement;
						throw ExcElement;
					}

					GetFstreamElement(Fstream).seekg(0, std::ios::cur);

					if (!SafeReadObj(Fstream, IntentionalityObject)) { IMDiagF("[SysLogin] fail read\n"); Element ExcX; throw ExcX; }

					GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 0);
					GetEleOrder(ParaOrder, 1) |= FirstSuperIndex;
					if (!SafeLoginEES(ParaOrder, Range)) { IMDiagF("[SysLogin] fail login\n"); Element ExcX; throw ExcX; }
					Logged = true;

					SortElementEnvironmentSearcherFunction(EmptyElement, Range);

					GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 0);
					GetEleOrder(ParaOrder, 1) |= FirstSuperIndex;
					GetEleOrder(ParaOrder, 2) &= IntentionalityObject;
					if (!SafePutEES(ParaOrder, Range)) { IMDiagF("[SysLogin] fail put\n"); Element ExcX; throw ExcX; }
					IMDiagF( "[SysLogin] put done\n");
				}
				catch (...) {
					if (Logged) {
						try {
							GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 0);
							GetEleOrder(ParaOrder, 1) |= FirstSuperIndex;
							LogoutElementEnvironmentSearcherFunction(ParaOrder, Range);
						}
						catch (...) {}
					}
				}
				try { CloseFstreamFunction(EmptyElement, Fstream); } catch (...) {}
				try { ReleaseElementFunction(EmptyElement, FstreamAddress); } catch (...) {}
				ZeroElementFunction(EmptyElement, FstreamAddress);
				if (IntentionalityObject.KeySpace != nullptr) {
					try { ReleaseElementFunction(EmptyElement, IntentionalityObject); } catch (...) {}
					ZeroElementFunction(EmptyElement, IntentionalityObject);
				}

				try { SuperIndexSuccessFunction(FirstSuperIndex, NextSuperIndex); } catch (...) { WhileState = false; break; }

				//SuperIndexToUIntFunction(NextSuperIndex, UIntElement);

				ReleaseElementFunction(EmptyElement, FirstSuperIndex);
				FirstSuperIndex &= NextSuperIndex;
			}
			
			ReleaseElementFunction(EmptyElement, FirstSuperIndex);
			IMDiagF( "[SysLogin] midI done\n");
		}

		IMDiagF( "[SysLogin] all done\n");
		ReleaseFstreamFunction(EmptyElement, Fstream);

		return true;
	}

	Map SystemLoginIntentionalitySuperIndexDictionaries(&OrderedPairSet, &ElementEnvironmentSearcher, SystemLoginIntentionalitySuperIndexDictionariesFunction);

	bool SystemLogoutIntentionalitySuperIndexDictionariesFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		bool WhileState;

		Element FirstSuperIndex;
		Element NextSuperIndex;

		Element ZeroElement;

		unsigned int midI;
		unsigned int Length;
		Length = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), ISID_Order), 0));
		for (midI = 0; midI < Length; midI++) {
			CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), ISID_Order), (midI << 1) | 0x1), FirstSuperIndex);

			WhileState = true;
			while (WhileState) {
				GetEleOrder(ParaOrder, 0) |= FirstSuperIndex;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), ISID_Order), (midI + 1) << 1);
				ElementEqualFunction(ParaOrder, BoolElement);

				if (GetBoolElement(BoolElement)) {
					WhileState = false;
				}

				// 区间内允许空洞：未注册/已摘除的 SI 跳过，不中断整个区间清理。
				try {
					GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 0);
					GetEleOrder(ParaOrder, 1) |= FirstSuperIndex;
					GetEleOrder(ParaOrder, 2) |= Range;
					GetElementEnvironmentSearcherFunction(ParaOrder, ZeroElement);

					ReleaseIntentionalityObjectFunction(EmptyElement, ZeroElement);

					GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 0);
					GetEleOrder(ParaOrder, 1) |= FirstSuperIndex;
					LogoutElementEnvironmentSearcherFunction(ParaOrder, Range);
				}
				catch (...) {}

				SuperIndexSuccessFunction(FirstSuperIndex, NextSuperIndex);
				ReleaseElementFunction(EmptyElement, FirstSuperIndex);
				FirstSuperIndex &= NextSuperIndex;
			}
		}

		ReleaseElementFunction(EmptyElement, FirstSuperIndex);

		return true;
	}

	Map SystemLogoutIntentionalitySuperIndexDictionaries(&OrderedPairSet, &ElementEnvironmentSearcher, SystemLogoutIntentionalitySuperIndexDictionariesFunction);

	bool FstreamPutIntentionalitySuperIndexDictionariesFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndexDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element Fstream;
		NewFstreamFunction(EmptyElement, Fstream);

		Element FstreamAddress;

		Element IntentionalityObject;

		Element FirstSuperIndex;
		Element NextSuperIndex;

		bool WhileState;

		unsigned int midI;
		unsigned int Length = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), ISID_Order), 0));
		for (midI = 0; midI < Length; midI++) {
			CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), ISID_Order), (midI << 1) | 0x1), FirstSuperIndex);

			WhileState = true;

			while (WhileState) {
				GetEleOrder(ParaOrder, 0) |= FirstSuperIndex;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), ISID_Order), (midI + 1) << 1);

				ElementEqualFunction(ParaOrder, BoolElement);
				if (GetBoolElement(BoolElement)) {
					WhileState = false;
				}

				{
					SuperIndexToUIntFunction(FirstSuperIndex, UIntElement);
					if (GetUIntElement(UIntElement) == 65568) {
						WhileState = WhileState;
					}
				}

				GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, 0);
				GetEleOrder(ParaOrder, 1) |= FirstSuperIndex;
				GetEleOrder(ParaOrder, 2) |= Range;
				ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityObject);

				IntentionalitySuperIndexToTxtAddressFunction(FirstSuperIndex, FstreamAddress);

				GetUIntElement(UIntElement) = std::ios::out | std::ios::trunc | std::ios::binary;
				GetEleOrder(ParaOrder, 0) |= FstreamAddress;
				GetEleOrder(ParaOrder, 1) |= UIntElement;
				OpenFstreamByParaFunction(ParaOrder, Fstream);

				ReleaseElementFunction(EmptyElement, FstreamAddress);

				FstreamWriteIntentionalityObjectFunction(IntentionalityObject, Fstream);

				CloseFstreamFunction(EmptyElement, Fstream);

				SuperIndexSuccessFunction(FirstSuperIndex, NextSuperIndex);

				ReleaseElementFunction(EmptyElement, FirstSuperIndex);
				FirstSuperIndex &= NextSuperIndex;

				ZeroElementFunction(EmptyElement, IntentionalityObject);
			}

			ReleaseElementFunction(EmptyElement, FirstSuperIndex);
		}

		ReleaseFstreamFunction(EmptyElement, Fstream);

		return true;
	}

	Map FstreamPutIntentionalitySuperIndexDictionaries(&OrderedPairSet, &ElementEnvironmentSearcher, FstreamPutIntentionalitySuperIndexDictionariesFunction);

	bool ReleaseIntentionalitySuperIndexDictionariesFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ISID_SuperIndex));

		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, ISID_Order)); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, ISID_Order), midI));
		}

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseIntentionalitySuperIndexDictionaries(&NullElementSet, &IntentionalitySuperIndexDictionaries, ReleaseIntentionalitySuperIndexDictionariesFunction);


	bool IntentionalitySuperIndexDictionariesInTestFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		unsigned int Length;
		Length = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), ISID_Order), 0));

		unsigned int midI;
		for (midI = 0; midI < Length; midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), ISID_Order), (midI << 1) | 0x1);
			SuperIndexGEFunction(ParaPair, BoolElement);

			if (GetBoolElement(BoolElement)) {
				GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, 0);
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(Domain, 1), ISID_Order), (midI + 1) << 1);
				SuperIndexLEFunction(ParaPair, BoolElement);
				
				if (GetBoolElement(BoolElement)) {
					GetBoolElement(BoolElement) = true;
					return true;
				}
			}
		}

		GetBoolElement(BoolElement) = false;

		return true;
	}

	extern Map IntentionalitySuperIndexDictionariesInTest(&OrderedPairSet, &BoolSet, IntentionalitySuperIndexDictionariesInTestFunction);

	/*

	bool LoginIntentionalitySuperIndexDictionariesFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= Range;

		try {
			SelectIntentionalitySuperIndexDictionariesFunction(ParaPair, UIntElement);
		}
		catch (Element& ExcElement) {
			if (!ExceptionSuccessTestFunction(ExcElement, BoolElement)) {
				throw ExcElement;
			}
		}

		unsigned int LoginIndex = GetUIntElement(UIntElement);

		Element NewOrder;
		GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(Range, ISID_Order)) + 1;
		UIntNewElementOrderFunction(UIntElement, NewOrder);

		unsigned int midI;
		for (midI = 0; midI < LoginIndex; midI++) {
			GetEleOrder(NewOrder, midI) &= GetEleOrder(GetEleOrder(Range, ISID_Order), midI);
		}
		CopyElementFunction(Domain, GetEleOrder(NewOrder, midI));
		for (midI; midI < GetEleOrderSize(GetEleOrder(Range, ISID_Order)); midI++) {
			GetEleOrder(NewOrder, midI + 1) &= GetEleOrder(GetEleOrder(Range, ISID_Order), midI);
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ISID_Order));

		GetEleOrder(Range, ISID_Order) &= NewOrder;

		return true;
	}

	Map LoginIntentionalitySuperIndexDictionaries(&SuperIndexSet, &IntentionalitySuperIndexDictionaries, LoginIntentionalitySuperIndexDictionariesFunction);

	bool LogoutIntentionalitySuperIndexDictionariesFunction(Element& Domain, Element& Range)
	{
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		GetEleOrder(ParaPair, 0) |= Domain;
		GetEleOrder(ParaPair, 1) |= Range;
		try {
			SelectIntentionalitySuperIndexDictionariesFunction(ParaPair, UIntElement);
		}
		catch (Element& ExcElement) {
			if (!ExceptionSuccessTestFunction(ExcElement, BoolElement)) {
				throw ExcElement;
			}
		}

		unsigned int LogoutIndex = GetUIntElement(UIntElement);

		Element NewOrder;
		GetUIntElement(UIntElement) = GetEleOrderSize(GetEleOrder(Range, ISID_Order)) - 1;
		UIntNewElementOrderFunction(UIntElement, NewOrder);

		unsigned int midI;
		for (midI = 0; midI < LogoutIndex; midI++) {
			GetEleOrder(NewOrder, midI) &= GetEleOrder(GetEleOrder(Range, ISID_Order), midI);
		}
		ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, ISID_Order), midI));
		for (midI++; midI < GetEleOrderSize(GetEleOrder(Range, ISID_Order)); midI++) {
			GetEleOrder(NewOrder, midI - 1) &= GetEleOrder(GetEleOrder(Range, ISID_Order), midI);
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ISID_Order));

		GetEleOrder(Range, ISID_Order) &= NewOrder;

		return true;
	}

	Map LogoutIntentionalitySuperIndexDictionaires(&SuperIndexSet, &IntentionalitySuperIndexDictionaries, LogoutIntentionalitySuperIndexDictionariesFunction);

	*/

	bool IntentionalitySuperIndexDictionariesToInformationFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		unsigned int StreamSize;

		StreamSize = sizeof(unsigned int);

		unsigned int midI;
		unsigned int Length;
		Length = GetUIntElement(GetEleOrder(GetEleOrder(Domain, ISID_Order), 0));
		for (midI = 0; midI < Length; midI++) {
			StreamSize += sizeof(unsigned int) + GetEleOrder(GetEleOrder(Domain, ISID_Order), (midI << 1) | 0x1).Size;
			StreamSize += sizeof(unsigned int) + GetEleOrder(GetEleOrder(Domain, ISID_Order), (midI + 1) << 1).Size;
		}

		GetUIntElement(UIntElement) = StreamSize;
		ResizeElementFunction(UIntElement, Range);

		*(unsigned int*)Range.KeySpace = Length;

		GetUIntElement(UIntElement) = sizeof(unsigned int);
		for (midI = 0; midI < Length; midI++) {
			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Domain, ISID_Order), (midI << 1) | 0x1);
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamPutElementFunction(ParaPair, Range);

			GetUIntElement(UIntElement) += sizeof(unsigned int) + GetEleOrder(GetEleOrder(Domain, ISID_Order), (midI << 1) | 0x1).Size;

			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(Domain, ISID_Order), (midI + 1) << 1);
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamPutElementFunction(ParaPair, Range);

			GetUIntElement(UIntElement) += sizeof(unsigned int) + GetEleOrder(GetEleOrder(Domain, ISID_Order), (midI + 1) << 1).Size;
		}

		return true;
	}

	Map IntentionalitySuperIndexDictionariesToInformation(&IntentionalitySuperIndexDictionaries, &NullElementSet, IntentionalitySuperIndexDictionariesToInformationFunction);

	bool InformationToIntentionalitySuperIndexDictionariesFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, ISID_Order), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		unsigned int Length = *(unsigned int*)Domain.KeySpace;

		GetUIntElement(UIntElement) = (Length << 1) | 0x1;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, ISID_Order));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, ISID_Order), 0));
		GetUIntElement(GetEleOrder(GetEleOrder(Range, ISID_Order), 0)) = Length;

		GetUIntElement(UIntElement) = sizeof(unsigned int);
		unsigned int midI;
		for (midI = 0; midI < Length; midI++) {
			GetEleOrder(ParaPair, 0) |= Domain;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamGetElementFunction(ParaPair, GetEleOrder(GetEleOrder(Range, ISID_Order), (midI << 1) | 0x1));

			GetUIntElement(UIntElement) += sizeof(unsigned int) + GetEleOrder(GetEleOrder(Range, ISID_Order), (midI << 1) | 0x1).Size;

			GetEleOrder(ParaPair, 0) |= Domain;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamGetElementFunction(ParaPair, GetEleOrder(GetEleOrder(Range, ISID_Order), (midI + 1) << 1));

			GetUIntElement(UIntElement) += sizeof(unsigned int) + GetEleOrder(GetEleOrder(Range, ISID_Order), (midI + 1) << 1).Size;
		}

		return true;
	}

	Map InformationToIntentionalitySuperIndexDictionaries(&UniversalSet, &IntentionalitySuperIndexDictionaries, InformationToIntentionalitySuperIndexDictionariesFunction);

	bool IntentionalitySuperIndexManagerToDictionariesFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		
		unsigned int Length;
		unsigned int midI, midJ, midK;

		Length = 0;
		for (midI = 0; midI < GetUIntElement(GetEleOrder(Domain, ISIManager_PageNumber)); midI++) {
			Length += GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, ISIManager_PageOrder), midI), ISIMPage_Page), 0));
		}

		GetUIntElement(UIntElement) = (Length << 1) | 0x1;
		UIntNewElementOrderFunction(UIntElement, GetEleOrder(Range, ISID_Order));

		NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, ISID_Order), 0));
		GetUIntElement(GetEleOrder(GetEleOrder(Range, ISID_Order), 0)) = Length;

		for (midI = 0, midK = 0; midI < GetUIntElement(GetEleOrder(Domain, ISIManager_PageNumber)); midI++) {
			Length = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, ISIManager_PageOrder), midI), ISIMPage_Page), 0));
			for (midJ = 0; midJ < Length; midJ++, midK++) {
				CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Domain, ISIManager_PageOrder), midI), ISIMPage_Page), (midJ + 1) << 1), 
					GetEleOrder(GetEleOrder(Range, ISID_Order), (midK << 1) | 0x1));
				CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
					Domain, ISIManager_PageOrder), midI), ISIMPage_Page), ((midJ + 1) << 1) | 0x1),
					GetEleOrder(GetEleOrder(Range, ISID_Order), (midK + 1) << 1));
			}
		}

		return true;
	}

	Map IntentionalitySuperIndexManagerToDictionaries(&IntentionalitySuperIndexManager, &IntentionalitySuperIndexDictionaries, IntentionalitySuperIndexManagerToDictionariesFunction);

	using namespace IntentionalitySuperIndexDictionariesManager_Struct;

	bool IntentionalitySuperIndexDictionariesManagerTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 2) {
				if (UIntSetTest(GetEleOrder(Ele, ISIDM_Number), UIntSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, ISIDM_Order), ElementOrderSet)) {
					return true;
				}
			}
		}
		return false;
	}

	Set IntentionalitySuperIndexDictionariesManager(EmptyElement, IntentionalitySuperIndexDictionariesManagerTest);

	bool NewIntentionalitySuperIndexDictionariesManagerFunction(Element& Domain, Element& Range)
	{
		NewOrderedPairFunction(EmptyElement, Range);

		NewUIntElementFunction(EmptyElement, GetEleOrder(Range, ISIDM_Number));

		return true;
	}

	Map NewIntentionalitySuperIndexDictionariesManager(&NullElementSet, &NullElementSet, NewIntentionalitySuperIndexDictionariesManagerFunction);

	bool ReleaseIntentionalitySuperIndexDictionariesManagerFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, ISIDM_Number));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}

	Map ReleaseIntentionalitySuperIndexDictionariesManager(&NullElementSet, &IntentionalitySuperIndexDictionaries, ReleaseIntentionalitySuperIndexDictionariesManagerFunction);

	using namespace IntentionalityPathAscender_Struct;

	bool IntentionalityPathAscenderTest(Element& Ele, Set& S)
	{
		if (ElementOrderSetTest(Ele, ElementOrderSet)) {
			if (GetEleOrderSize(Ele) == 5) {
				if (SuperIndexSetTest(GetEleOrder(Ele, IPA_First), SuperIndexSet) &&
					ElementOrderSetTest(GetEleOrder(Ele, IPA_NextOrder), SuperIndexSet)  &&
					ElementEnvironmentSearcherTest(GetEleOrder(Ele, IPA_Object), ElementEnvironmentSearcher) &&
					SuperIndexSetTest(GetEleOrder(Ele, IPA_SubEES), SuperIndexSet)) {
					return true;
				}
			}
		}
		return false;
	}

	Set IntentionalityPathAscender(EmptyElement, IntentionalityPathAscenderTest);

	bool NewIntentionalityPathAscenderFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		GetUIntElement(UIntElement) = 5;
		UIntNewElementOrderFunction(UIntElement, Range);

		return true;
	}

	Map NewIntentionalityPathAscender(&NullElementSet, &NullElementSet, NewIntentionalityPathAscenderFunction);

	bool SetIntentionalityPathAscenderEESFunction(Element& Domain, Element& Range)
	{
		GetEleOrder(Range, IPA_EES) |= Domain;

		return true;
	}

	Map SetIntentionalityPathAscenderEES(&ElementEnvironmentSearcher, &IntentionalityPathAscender, SetIntentionalityPathAscenderEESFunction);

	bool SetIntentionalityPathAscenderSubEESFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, IPA_SubEES), NullElementSet)) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, IPA_SubEES));
		}

		CopyElementFunction(Domain, GetEleOrder(Range, IPA_SubEES));

		return true;
	}

	Map SetIntentionalityPathAscenderSubEES(&SuperIndexSet, &IntentionalityPathAscender, SetIntentionalityPathAscenderSubEESFunction);

	bool SetIntentionalityPathAscenderFirstFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, IPA_First), NullElementSet)) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, IPA_First));
		}

		CopyElementFunction(Domain, GetEleOrder(Range, IPA_First));

		return true;
	}

	Map SetIntentionalityPathAscenderFirst(&SuperIndexSet, &IntentionalityPathAscender, SetIntentionalityPathAscenderFirstFunction);

	bool SetIntentionalityPathAscenderNextOrderFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, IPA_NextOrder), NullElementSet)) {
			Element ExcElement;
			throw ExcElement;
		}

		GetEleOrder(Range, IPA_NextOrder) &= Domain;

		return true;
	}

	Map SetIntentionalityPathAscenderNextOrder(&ElementOrderSet, &IntentionalityPathAscender, SetIntentionalityPathAscenderNextOrderFunction);

	bool UpdateIntentionalityPathAscenderFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element IntObject;
		Element NextSuperIndex;

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Range, IPA_SubEES);
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, IPA_First);
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, IPA_EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntObject);

		unsigned int midI;
		for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, IPA_NextOrder)) - 1; midI++) {
			GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(Range, IPA_NextOrder), midI);
			GetEleOrder(ParaOrder, 1) |= IntObject;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			if (GetUIntElement(UIntElement) == UINT_MAX) {
				Element ExcElement;
				throw ExcElement;
			}

			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) |= IntObject;
			ReadIntentionalityObjectFunction(ParaOrder, NextSuperIndex);

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Range, IPA_SubEES);
			GetEleOrder(ParaOrder, 1) |= NextSuperIndex;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Range, IPA_EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntObject);
		}

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(GetEleOrder(Range, IPA_NextOrder), midI);
		GetEleOrder(ParaOrder, 1) |= IntObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			Element ExcELement;
			throw ExcELement;
		}

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= IntObject;
		ReadIntentionalityObjectFunction(UIntElement, GetEleOrder(Range, IPA_Object));

		return true;
	}

	Map UpdateIntentionalityPathAscender(&NullElementSet, &IntentionalityPathAscender, UpdateIntentionalityPathAscenderFunction);

	bool ReadIntentionalityPathAscenderFunction(Element& Domain, Element& Range)
	{
		Range |= GetEleOrder(Domain, IPA_Object);

		return true;
	}

	Map ReadIntentionalityPathAscender(&IntentionalityPathAscender, &NullElementSet, ReadIntentionalityPathAscenderFunction);

	bool ReleaseIntentionalityPathAscenderFunction(Element& Domain, Element& Range)
	{
		if (!NullElementSetTest(GetEleOrder(Range, IPA_NextOrder), NullElementSet)) {
			unsigned int midI;
			for (midI = 0; midI < GetEleOrderSize(GetEleOrder(Range, IPA_NextOrder)); midI++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Range, IPA_NextOrder), midI));
			}
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, IPA_NextOrder));
		}

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, IPA_First));

		ReleaseElementFunction(EmptyElement, GetEleOrder(Range, IPA_SubEES));

		ReleaseElementFunction(EmptyElement, Range);

		return true;
	}
	 
	Map ReleaseIntentionalityPathAscender(&NullElementSet, &IntentionalityPathAscender, ReleaseIntentionalityPathAscenderFunction);
}