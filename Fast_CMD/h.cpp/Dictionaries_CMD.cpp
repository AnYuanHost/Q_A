#include"Dictionaries_CMD.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Intentionality/h.cpp/All_Intentionality.h"
#include"Initialize_CMD.h"
#include"Math/h.cpp/All_Math.h"
#include"I_O/h.cpp/All_I_O.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"

#include"KRS_Lib/h.cpp/All_KRS_Lib.h"
#include"Language/h.cpp/All_Language.h"
#include"MapSearcher/h.cpp/All_MapSearcher.h"
#include"Question_Answer/h.cpp/Q_A_Base.h"

#include"Intentionality_CMD.h"

#include<iostream>
#include<fstream>
#include<cstdarg>
#include<set>
#include<vector>
#include<mutex>
#include<Windows.h>

namespace Q_A {

	namespace {
		static std::set<unsigned int> gCoreSeedEntries;
		static bool gCoreSeedInitialized = false;
		static std::recursive_mutex gCoreSeedMtx;

		static bool CoreKRSSeedContains(unsigned int EntryU)
		{
			std::lock_guard<std::recursive_mutex> L(gCoreSeedMtx);
			if (!gCoreSeedInitialized) return true;
			return gCoreSeedEntries.find(EntryU) != gCoreSeedEntries.end();
		}

		static bool CoreKRSSeedContainsSI(Element& EntrySI)
		{
			if (NullElementSetTest(EntrySI, NullElementSet)) return false;
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			bool Ok = false;
			try {
				if (SuperIndexToUIntFunction(EntrySI, U)) {
					Ok = CoreKRSSeedContains(GetUIntElement(U));
				}
			}
			catch (...) { Ok = false; }
			ReleaseElementFunction(EmptyElement, U);
			return Ok;
		}

		// 仅序列化种子集合（gCoreSeedEntries）内的知识库登记项到 65558 流，
		// 外部 kb_catalog.json 动态加载的条目只驻留内存，绝不污染内核 65558.txt。
		static bool CoreKRSSeedDictionariesToData(Element& Domain, Element& Range)
		{
			using namespace CoreKRSDictionaries_Struct;
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Parameter), CoreKRSD_End));
			unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Parameter), CoreKRSD_PageSize));
			unsigned int StreamLength = sizeof(unsigned int) * 4;
			unsigned int EntryNumber = 0;

			for (unsigned int midI = 0; midI < End; midI++) {
				Element& SISlot = GetEleOrder(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Order),
					midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex);
				if (NullElementSetTest(SISlot, NullElementSet) || !CoreKRSSeedContainsSI(SISlot)) {
					continue;
				}
				Element& InfoSlot = GetEleOrder(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Order),
					midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_StartupInfo);
				StreamLength += sizeof(unsigned int) + SISlot.Size + sizeof(unsigned int) + InfoSlot.Size;
				EntryNumber++;
			}

			GetUIntElement(UIntElement) = StreamLength;
			ResizeElementFunction(UIntElement, Range);

			*(unsigned int*)(Range.KeySpace + sizeof(unsigned int) * 0) = EntryNumber | 0x80000000u;
			*(unsigned int*)(Range.KeySpace + sizeof(unsigned int) * 1) = PageSize;
			*(unsigned int*)(Range.KeySpace + sizeof(unsigned int) * 2) =
				GetUIntElement(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Parameter), CoreKRSD_ExpandSize));
			*(unsigned int*)(Range.KeySpace + sizeof(unsigned int) * 3) =
				GetUIntElement(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Parameter), CoreKRSD_RetainSize));

			GetUIntElement(UIntElement) = sizeof(unsigned int) * 4;
			for (unsigned int midI = 0; midI < End; midI++) {
				Element& SISlot = GetEleOrder(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Order),
					midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex);
				if (NullElementSetTest(SISlot, NullElementSet) || !CoreKRSSeedContainsSI(SISlot)) {
					continue;
				}
				Element& InfoSlot = GetEleOrder(GetEleOrder(GetEleOrder(Domain, CoreKRSD_Order),
					midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_StartupInfo);
				GetEleOrder(ParaPair, 0) |= SISlot;
				GetEleOrder(ParaPair, 1) |= UIntElement;
				StreamPutElementFunction(ParaPair, Range);
				GetUIntElement(UIntElement) += sizeof(unsigned int) + SISlot.Size;

				if (InfoSlot.KeySpace != nullptr && InfoSlot.Size != 0) {
					GetEleOrder(ParaPair, 0) |= InfoSlot;
					GetEleOrder(ParaPair, 1) |= UIntElement;
					StreamPutElementFunction(ParaPair, Range);
					GetUIntElement(UIntElement) += sizeof(unsigned int) + InfoSlot.Size;
				}
				else {
					*(unsigned int*)(Range.KeySpace + GetUIntElement(UIntElement)) = 0;
					GetUIntElement(UIntElement) += sizeof(unsigned int);
				}
			}

			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
			ReleaseElementFunction(EmptyElement, ParaPair);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return true;
		}
		// 类型对象偏移：内核 KRS 中的结构性对象（仅提供网络结构，不承载数据），
		// 其超索引 = ISIOffset + 偏移，在知识库启动信息实例上作为槽位质性使用；
		// 槽位质料为插件自建的"信息实例"对象超索引，实例的 CannedData 存实际地址。
		constexpr unsigned int CoreKRSDllInformationType		= 41;	// 类型对象65577 系统内核知识库动态链接库信息
		constexpr unsigned int CoreKRSFolderAddressType			= 53;	// 类型对象65589 文件夹地址
		constexpr unsigned int CoreKRSRelativeAddressType		= 54;	// 类型对象65590 系统内核用知识库字典意向性对象相对地址
		constexpr unsigned int CoreKRSDictionariesSuperIndexType = 66;	// 类型对象65602 系统内核用知识库字典意向性对象超索引

		// 从 CoreKRS SubEES 读取 SuperIndex 对应的意向性对象（返回读引用，用 Zero 解绑）。
		static void CoreKRSReadObject(Element& Domain, Element& SuperIndex, Element& Object)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
			GetEleOrder(ParaOrder, 1) |= SuperIndex;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, Object);
		}

		// 以 SuperIndex 为根节点沿意向性结构递归释放所有意向性对象：
		// 逐槽取质料，凡质料解码为管理器内已分配超索引者递归释放其子树，
		// 最后调用 IntentionalityCMD 递归注销注销根对象本身。
		// CannedData/ShowStream 为数据槽（质料是字节流）不作超索引解释；
		// Visited 为已处理超索引集合，防环与重复注销。
		static void CoreKRSRecursionLogoutObject(Element& Domain, Element& SuperIndex, Element& Visited)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			Element BoolElement;
			NewBoolElementFunction(EmptyElement, BoolElement);

			for (unsigned int midI = 0; midI < GetEleOrderSize(Visited); midI++) {
				GetEleOrder(ParaPair, 0) |= SuperIndex;
				GetEleOrder(ParaPair, 1) |= GetEleOrder(Visited, midI);
				ElementEqualFunction(ParaPair, BoolElement);
				if (GetBoolElement(BoolElement)) {
					return;
				}
			}
			{
				Element VisitedSuperIndex;
				CopyElementFunction(SuperIndex, VisitedSuperIndex);
				PushElementOrderFunction(VisitedSuperIndex, Visited);
			}

			Element Object;
			try {
				CoreKRSReadObject(Domain, SuperIndex, Object);
			}
			catch (Element&) {
				// EES 中无法读取时仍应尝试注销：管理器占用标记独立于可读性。
			}
			// 仅意向性对象（[0] 为序偶表）才遍历质料链；ISM 管理器对象等
			// 非意向性对象不误解析其内部结构。
			if (!NullElementSetTest(Object, NullElementSet) &&
				IntentionalityObjectSetTest(Object, IntentionalityObjectSet)) {

			Element CannedQuality;
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
			UIntToSuperIndexFunction(UIntElement, CannedQuality);
			Element ShowQuality;
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
			UIntToSuperIndexFunction(UIntElement, ShowQuality);

			unsigned int PairCount = GetEleOrderSize(GetEleOrder(Object, 0));
			for (unsigned int midI = 0; midI < PairCount; midI++) {
				Element& Quality = GetEleOrder(GetEleOrder(GetEleOrder(Object, 0), midI), 0);

				GetEleOrder(ParaPair, 0) |= Quality;
				GetEleOrder(ParaPair, 1) |= CannedQuality;
				ElementEqualFunction(ParaPair, BoolElement);
				if (GetBoolElement(BoolElement)) {
					continue;
				}
				GetEleOrder(ParaPair, 0) |= Quality;
				GetEleOrder(ParaPair, 1) |= ShowQuality;
				ElementEqualFunction(ParaPair, BoolElement);
				if (GetBoolElement(BoolElement)) {
					continue;
				}

				Element& Material = GetEleOrder(GetEleOrder(GetEleOrder(Object, 0), midI), 1);
				// 超索引编码不超过 4 字节；超出的必为字节流。
				if (Material.KeySpace == nullptr ||
					Material.Size == 0 || Material.Size > sizeof(unsigned int)) {
					continue;
				}

				GetEleOrder(ParaPair, 0) |= Material;
				GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, Environment::IntentionalityManager);
				OutTestIntentionalitySuperIndexManagerFunction(ParaPair, BoolElement);
				if (GetBoolElement(BoolElement)) {
					continue;
				}

				CoreKRSRecursionLogoutObject(Domain, Material, Visited);
			}

			ReleaseElementFunction(EmptyElement, CannedQuality);
			ReleaseElementFunction(EmptyElement, ShowQuality);
			ZeroElementFunction(EmptyElement, Object);
			}
			else {
				ZeroElementFunction(EmptyElement, Object);
			}

			IntentionalityCMDRecursionLogoutFunction(SuperIndex, Domain);
		}

		// 确保对象存在 Quality 质性槽；Index 返回槽位序号（函数内部分配 UInt，
		// 调用方用完须 ReleaseElementFunction——Select 写 GetUIntElement 需已分配 4 字节）。
		static void CoreKRSEnsureSlot(Element& QualitySuperIndex, Element& Object, Element& Index)
		{
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			ReleaseElementFunction(EmptyElement, Index);
			NewUIntElementFunction(EmptyElement, Index);

			GetEleOrder(ParaPair, 0) |= QualitySuperIndex;
			GetEleOrder(ParaPair, 1) |= Object;
// 对象形态防线：空/炸序对象不可按槽序分析，否则 Select 会按破损序号索引出 -1 地址 AV。
			if (Object.KeySpace == nullptr || Object.Size < sizeof(Element) ||
				Object.Size % sizeof(Element) != 0) {
				GetUIntElement(Index) = UINT_MAX;
				return;
			}
			SelectIntentionalityObjectFunction(ParaPair, Index);

			if (GetUIntElement(Index) == UINT_MAX) {
				AddIntentionalityObjectFunction(QualitySuperIndex, Object);

				GetEleOrder(ParaPair, 0) |= QualitySuperIndex;
				GetEleOrder(ParaPair, 1) |= Object;
				SelectIntentionalityObjectFunction(ParaPair, Index);
			}
		}

		// 读取对象 Quality 槽的质料（应为实例超索引）；无槽或质料为空返回 false。
		// 返回自有拷贝（调用方用 Release 释放）；共享视图须先 Zero 防止析构误删。
		static bool CoreKRSReadSlotInstance(Element& QualitySuperIndex, Element& Object, Element& InstanceSuperIndex)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			GetEleOrder(ParaPair, 0) |= QualitySuperIndex;
			GetEleOrder(ParaPair, 1) |= Object;
			SelectIntentionalityObjectFunction(ParaPair, UIntElement);

			if (GetUIntElement(UIntElement) == UINT_MAX) {
				return false;
			}

			Element Information;
			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) |= Object;
			ReadIntentionalityObjectFunction(ParaPair, Information);

			if (NullElementSetTest(Information, NullElementSet)) {
				ZeroElementFunction(EmptyElement, Information);
				return false;
			}

			CopyElementFunction(Information, InstanceSuperIndex);
			ZeroElementFunction(EmptyElement, Information);

			return true;
		}

		// 新建实例对象：RecursionLogin 分配超索引并挂空对象，
		// 然后向用户询问 ShowStream（每次新建都询问）与可选 CannedData。
		static void CoreKRSNewInstanceObject(Element& Domain, Element& InstanceSuperIndex,
			const char* NamePrompt, const char* DataPrompt)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			Element SuperIndexElement;
			Element Index;

			Element Instance;

			IntentionalityCMDRecursionLoginFunction(Domain, InstanceSuperIndex);

			CoreKRSReadObject(Domain, InstanceSuperIndex, Instance);

			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			CoreKRSEnsureSlot(SuperIndexElement, Instance, Index);

			std::cout << NamePrompt;
			IntentionalitySingleManageCMDReconstructStreamFunction(Index, Instance);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);

			if (DataPrompt != nullptr) {
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

				CoreKRSEnsureSlot(SuperIndexElement, Instance, Index);

				std::cout << DataPrompt;
				IntentionalitySingleManageCMDReconstructStreamFunction(Index, Instance);

				ReleaseElementFunction(EmptyElement, SuperIndexElement);
			}

			ReleaseElementFunction(EmptyElement, Index);

			ZeroElementFunction(EmptyElement, Instance);
		}

		// 在宿主对象 Quality 槽上写入质料=实例超索引；旧质料指向的实例先递归注销。
		static void CoreKRSPutSlotInstance(Element& Domain, Element& QualitySuperIndex,
			Element& InstanceSuperIndex, Element& HostObject)
		{
			Element Index;

			CoreKRSEnsureSlot(QualitySuperIndex, HostObject, Index);

			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			// Get 移出旧质料（Put 的 &= 不释放旧内容）；非空则按实例超索引递归注销旧实例。
			Element OldInformation;

			GetEleOrder(ParaPair, 0) |= Index;
			GetEleOrder(ParaPair, 1) |= HostObject;
			GetIntentionalityObjectFunction(ParaPair, OldInformation);

			if (!NullElementSetTest(OldInformation, NullElementSet)) {
				IntentionalityCMDRecursionLogoutFunction(OldInformation, Domain);
			}
			ReleaseElementFunction(EmptyElement, OldInformation);

			Element Information;
			CopyElementFunction(InstanceSuperIndex, Information);

			GetEleOrder(ParaPair, 0) |= Index;
			GetEleOrder(ParaPair, 1) &= Information;
			PutIntentionalityObjectFunction(ParaPair, HostObject);

			ReleaseElementFunction(EmptyElement, Index);
		}

		// ===== 新知识库基础意向性对象初始化辅助 =====

		// 组装知识库对象文件地址："<文件夹地址>\<UInt>.txt"；
		// 文件夹流去尾 NUL，末位非 \ 或 / 时补 \。
		static void CoreKRSBaseFileAddress(Element& Folder, unsigned int ObjectUInt, Element& Address)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element StreamOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, StreamOrder);

			unsigned int FolderLength = Folder.Size;
			if (FolderLength != 0 && Folder.KeySpace[FolderLength - 1] == '\0') {
				FolderLength--;
			}
			bool NeedSeparator = FolderLength != 0 &&
				Folder.KeySpace[FolderLength - 1] != '\\' && Folder.KeySpace[FolderLength - 1] != '/';

			GetUIntElement(UIntElement) = FolderLength + (NeedSeparator ? 1 : 0);
			ResizeElementFunction(UIntElement, GetEleOrder(StreamOrder, 0));
			if (FolderLength != 0) {
				memcpy_s(GetEleOrder(StreamOrder, 0).KeySpace, FolderLength, Folder.KeySpace, FolderLength);
			}
			if (NeedSeparator) {
				GetEleOrder(StreamOrder, 0).KeySpace[FolderLength] = '\\';
			}

			GetUIntElement(UIntElement) = ObjectUInt;
			UIntToStreamFunction(UIntElement, GetEleOrder(StreamOrder, 1));

			GetUIntElement(UIntElement) = 6;
			ResizeElementFunction(UIntElement, GetEleOrder(StreamOrder, 2));
			memcpy_s(GetEleOrder(StreamOrder, 2).KeySpace, 6, (char*)".txt\0", 6);

			StreamOrderToStreamFunction(StreamOrder, Address);

			ReleaseElementFunction(EmptyElement, GetEleOrder(StreamOrder, 0));
			ReleaseElementFunction(EmptyElement, GetEleOrder(StreamOrder, 1));
			ReleaseElementFunction(EmptyElement, GetEleOrder(StreamOrder, 2));
		}

		// 打开知识库对象文件（out|trunc|binary）；返回是否成功。
		// 每次调用内部新建 fstream（ReleaseFstream 后 KeySpace 悬空，元素不可复用）；
		// Fstream 传入空元素即可，失败时内部已释放、调用方无需处理。
		static bool CoreKRSOpenBaseFile(Element& Folder, unsigned int ObjectUInt, Element& Fstream)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element Address;
			CoreKRSBaseFileAddress(Folder, ObjectUInt, Address);

			NewFstreamFunction(EmptyElement, Fstream);

			GetUIntElement(UIntElement) = std::ios::out | std::ios::trunc | std::ios::binary;
			GetEleOrder(ParaPair, 0) |= Address;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			OpenFstreamByParaFunction(ParaPair, Fstream);

			ReleaseElementFunction(EmptyElement, Address);

			if (!GetFstreamElement(Fstream).is_open()) {
				ReleaseFstreamFunction(EmptyElement, Fstream);
				return false;
			}
			return true;
		}

		// 构造只含一个 CannedData 槽的对象；质性 = Offset + CannedData（新知识库自身索引空间），
		// 质料为 Information（&= 转交，调用方不再释放）。
		static void CoreKRSNewBaseObject(unsigned int Offset, Element& Information, Element& Object)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			Element CannedSuperIndex;

			NewIntentionalityObjectFunction(EmptyElement, Object);

			GetUIntElement(UIntElement) = Offset + IntentionalitySuperIndex::CannedData;
			UIntToSuperIndexFunction(UIntElement, CannedSuperIndex);

			AddIntentionalityObjectFunction(CannedSuperIndex, Object);

			GetEleOrder(ParaPair, 0) |= CannedSuperIndex;
			GetEleOrder(ParaPair, 1) |= Object;
			SelectIntentionalityObjectFunction(ParaPair, UIntElement);

			GetEleOrder(ParaPair, 0) |= UIntElement;
			GetEleOrder(ParaPair, 1) &= Information;
			PutIntentionalityObjectFunction(ParaPair, Object);

			ReleaseElementFunction(EmptyElement, CannedSuperIndex);
		}

		// 写对象入文件并收尾：写文件、关流、放流、放对象。
		static void CoreKRSWriteBaseObject(Element& Object, Element& Fstream)
		{
			FstreamWriteIntentionalityObjectFunction(Object, Fstream);

			CloseFstreamFunction(EmptyElement, Fstream);
			ReleaseFstreamFunction(EmptyElement, Fstream);

			ReleaseIntentionalityObjectFunction(EmptyElement, Object);
		}

		// ===== 语境记录辅助 =====

		// 拼接 "<文件夹地址>\<相对地址>"：两流均去尾 NUL，文件夹末位非分隔符时补 \，
		// 末尾补 \0（fstream.open 要求 C 字符串路径）。
		static void CoreKRSJoinFileAddress(Element& Folder, Element& Relative, Element& Address)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element StreamOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, StreamOrder);

			unsigned int FolderLength = Folder.Size;
			if (FolderLength != 0 && Folder.KeySpace[FolderLength - 1] == '\0') {
				FolderLength--;
			}
			unsigned int RelativeLength = Relative.Size;
			if (RelativeLength != 0 && Relative.KeySpace[RelativeLength - 1] == '\0') {
				RelativeLength--;
			}
			bool NeedSeparator = FolderLength != 0 &&
				Folder.KeySpace[FolderLength - 1] != '\\' && Folder.KeySpace[FolderLength - 1] != '/';

			GetUIntElement(UIntElement) = FolderLength + (NeedSeparator ? 1 : 0);
			ResizeElementFunction(UIntElement, GetEleOrder(StreamOrder, 0));
			if (FolderLength != 0) {
				memcpy_s(GetEleOrder(StreamOrder, 0).KeySpace, FolderLength, Folder.KeySpace, FolderLength);
			}
			if (NeedSeparator) {
				GetEleOrder(StreamOrder, 0).KeySpace[FolderLength] = '\\';
			}

			GetUIntElement(UIntElement) = RelativeLength;
			ResizeElementFunction(UIntElement, GetEleOrder(StreamOrder, 1));
			if (RelativeLength != 0) {
				memcpy_s(GetEleOrder(StreamOrder, 1).KeySpace, RelativeLength, Relative.KeySpace, RelativeLength);
			}

			GetUIntElement(UIntElement) = 1;
			ResizeElementFunction(UIntElement, GetEleOrder(StreamOrder, 2));
			GetEleOrder(StreamOrder, 2).KeySpace[0] = '\0';

			StreamOrderToStreamFunction(StreamOrder, Address);

			ReleaseElementFunction(EmptyElement, GetEleOrder(StreamOrder, 0));
			ReleaseElementFunction(EmptyElement, GetEleOrder(StreamOrder, 1));
			ReleaseElementFunction(EmptyElement, GetEleOrder(StreamOrder, 2));
		}

		// 按文件地址打开并反序列化一个意向性对象；失败（打不开/读异常）返回 false。
		static bool CoreKRSReadFileObject(Element& Address, Element& Object)
		{
			Element Fstream;
			NewFstreamFunction(EmptyElement, Fstream);

			if (!OpenFstreamFunction(Address, Fstream)) {
				ReleaseFstreamFunction(EmptyElement, Fstream);
				return false;
			}
			try {
				FstreamReadIntentionalityObjectFunction(Fstream, Object);
			}
			catch (Element&) {
				CloseFstreamFunction(EmptyElement, Fstream);
				ReleaseFstreamFunction(EmptyElement, Fstream);
				return false;
			}
			CloseFstreamFunction(EmptyElement, Fstream);
			ReleaseFstreamFunction(EmptyElement, Fstream);
			return true;
		}

		// 前置声明：实现在下方同匿名命名空间的服务辅助。
		static bool CoreKRSWriteObjectToFolder(Element& Folder, unsigned int SIUInt,
			Element& Object);
		static void CoreKRSContextPutObject(Element& Domain, Element& ObjectSI,
			Element& Object);
		static bool CoreKRSBaseTopSI(Element& Domain, unsigned int ObjUInt,
			unsigned int& TopUInt);
		static bool CoreKRSExtendBaseObjectEnd(Element& Domain, Element& KernelFolder,
			unsigned int ObjUInt, unsigned int NewEnd);
		static bool CoreKRSWriteDictionariesObject(Element& Domain, Element& KernelFolder);

		// ===== KRIR 知识库登记信息记录（管理字典数据化格式）=====
		// 各知识库启动信息（名/文件夹/相对地址/字典SI/Dll/依赖流/附属实例链）
		// 不再经意向性对象链展开，统一为 KRIR 记录存入登记字典登记项
		// StartupInfo 槽，随 CoreKRSDictionariesToData 序列化进字典对象
		// CannedData 持久化——登记/注销/挂载只改管理字典的持久化数据，
		// 不调整内核意向性网络；其他知识库在内核库中不再产生意向性对象。
		//
		// 记录布局（小端）：
		//   'K''R''I''R' | u8 版本=1 | u8 标志 | u16 字段数 | 字段*
		//   字段 := u8 标签 | u32 长度 | 载荷
		//   0x01 名(GBK含\0)  0x02 文件夹  0x03 相对地址  0x04 字典对象SI
		//   0x05 Dll地址      0x06 依赖流(同 CoreKRSDependOrderToInformation)
		//   0x07 附属实例链 [u32 n]{u32 质性偏移, u32 长, SI字节}*
		namespace CoreKRSEntryRecord_Tag {
			constexpr unsigned char KRIR_Name		= 0x01;
			constexpr unsigned char KRIR_Folder		= 0x02;
			constexpr unsigned char KRIR_Relative	= 0x03;
			constexpr unsigned char KRIR_DictSI		= 0x04;
			constexpr unsigned char KRIR_Dll		= 0x05;
			constexpr unsigned char KRIR_Depend		= 0x06;
			constexpr unsigned char KRIR_Aux		= 0x07;
		}

		// 登记项信息统一视图：字段为拥有拷贝（调用方 CoreKRSEntryInfoRelease）。
		struct CoreKRSEntryInfo {
			Element Folder;
			Element Relative;
			Element DictSI;
			Element Depend;
			Element Dll;
			Element Aux;
			bool Compact;
		};

		static void CoreKRSEntryInfoInit(CoreKRSEntryInfo& Info)
		{
			ZeroElementFunction(EmptyElement, Info.Folder);
			ZeroElementFunction(EmptyElement, Info.Relative);
			ZeroElementFunction(EmptyElement, Info.DictSI);
			ZeroElementFunction(EmptyElement, Info.Depend);
			ZeroElementFunction(EmptyElement, Info.Dll);
			ZeroElementFunction(EmptyElement, Info.Aux);
			Info.Compact = false;
		}

		static void CoreKRSEntryInfoRelease(CoreKRSEntryInfo& Info)
		{
			ReleaseElementFunction(EmptyElement, Info.Folder);
			ReleaseElementFunction(EmptyElement, Info.Relative);
			ReleaseElementFunction(EmptyElement, Info.DictSI);
			ReleaseElementFunction(EmptyElement, Info.Depend);
			ReleaseElementFunction(EmptyElement, Info.Dll);
			ReleaseElementFunction(EmptyElement, Info.Aux);
		}

		// KRIR 记录字节解析：按标签分派进 Info 字段（载荷原样拷贝）。
		static bool CoreKRSParseEntryRecord(const char* Data, unsigned int Size,
			CoreKRSEntryInfo& Info)
		{
			using namespace CoreKRSEntryRecord_Tag;
			if (Data == nullptr || Size < 8 ||
				memcmp(Data, "KRIR", 4) != 0 || (unsigned char)Data[4] != 1) {
				return false;
			}
			unsigned int Fields = *(unsigned short*)(Data + 6);
			unsigned int Off = 8;
			for (unsigned int midI = 0; midI < Fields && Off + 5 <= Size; midI++) {
				unsigned char Tag = (unsigned char)Data[Off];
				unsigned int Len = *(unsigned int*)(Data + Off + 1);
				Off += 5;
				if (Off + Len > Size) break;
				Element* Dst = nullptr;
				switch (Tag) {
				case KRIR_Folder:	Dst = &Info.Folder;	break;
				case KRIR_Relative:	Dst = &Info.Relative;	break;
				case KRIR_DictSI:	Dst = &Info.DictSI;	break;
				case KRIR_Depend:	Dst = &Info.Depend;	break;
				case KRIR_Dll:		Dst = &Info.Dll;	break;
				case KRIR_Aux:		Dst = &Info.Aux;	break;
				default: break;
				}
				if (Dst != nullptr && Len != 0) {
					Element UIntE;
					NewUIntElementFunction(EmptyElement, UIntE);
					GetUIntElement(UIntE) = Len;
					ResizeElementFunction(UIntE, *Dst);
					ReleaseElementFunction(EmptyElement, UIntE);
					memcpy_s(Dst->KeySpace, Len, Data + Off, Len);
				}
				Off += Len;
			}
			return true;
		}

		// KRIR 记录序列化：Tag/载荷对逐个追加；空载荷字段不写入。
		static void CoreKRSEntryRecordField(std::string& Out, unsigned char Tag,
			const char* Data, unsigned int Len)
		{
			if (Data == nullptr || Len == 0) return;
			Out.push_back((char)Tag);
			unsigned int L = Len;
			Out.append((char*)&L, sizeof(unsigned int));
			Out.append(Data, Len);
		}

		static void CoreKRSBuildEntryRecord(CoreKRSEntryInfo& Info,
			const std::string& Name, Element& Record)
		{
			using namespace CoreKRSEntryRecord_Tag;
			std::string Buf("KRIR", 4);
			Buf.push_back((char)1);
			Buf.push_back((char)0);
			unsigned short Fields = 0;
			// 字段数先行占位，构建后回填。
			Buf.append(2, '\0');
			size_t BodyOff = Buf.size();
			CoreKRSEntryRecordField(Buf, KRIR_Name, Name.c_str(),
				(unsigned int)Name.size() + 1);
			CoreKRSEntryRecordField(Buf, KRIR_Folder,
				Info.Folder.KeySpace, Info.Folder.Size);
			CoreKRSEntryRecordField(Buf, KRIR_Relative,
				Info.Relative.KeySpace, Info.Relative.Size);
			CoreKRSEntryRecordField(Buf, KRIR_DictSI,
				Info.DictSI.KeySpace, Info.DictSI.Size);
			CoreKRSEntryRecordField(Buf, KRIR_Dll,
				Info.Dll.KeySpace, Info.Dll.Size);
			CoreKRSEntryRecordField(Buf, KRIR_Depend,
				Info.Depend.KeySpace, Info.Depend.Size);
			CoreKRSEntryRecordField(Buf, KRIR_Aux,
				Info.Aux.KeySpace, Info.Aux.Size);
			for (size_t midI = BodyOff; midI + 5 <= Buf.size();) {
				unsigned int Len = *(unsigned int*)(Buf.data() + midI + 1);
				Fields++;
				midI += 5 + Len;
			}
			*(unsigned short*)(Buf.data() + 6) = Fields;

			Element UIntE;
			NewUIntElementFunction(EmptyElement, UIntE);
			GetUIntElement(UIntE) = (unsigned int)Buf.size();
			ResizeElementFunction(UIntE, Record);
			ReleaseElementFunction(EmptyElement, UIntE);
			memcpy_s(Record.KeySpace, Record.Size, Buf.data(), Buf.size());
		}

		// 登记项名解析：记录 0x01 字段优先（解析记录名），否则入口对象
		// ShowStream（遗留链格式）。找不到返回空串。
		static std::string CoreKRSEntryName(Element& Domain, Element& EntrySuperIndex);

		// 登记项记录槽读取：字典 StartupInfo 槽中的 KRIR 数据元素（拥有拷贝）。
		// 字典未加载/未登记/空槽（遗留链格式）返回 false。
		static bool CoreKRSReadEntryStartupRecord(Element& Domain,
			Element& EntrySuperIndex, Element& Record)
		{
			Element& Dictionaries = GetEleOrder(Domain, Environment::CoreKRSDictionaries);
			if (NullElementSetTest(Dictionaries, NullElementSet)) {
				return false;
			}
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
			GetEleOrder(ParaPair, 1) |= Dictionaries;
			Element RecView;
			ReadCoreKRSDictionariesStartupInfoFunction(ParaPair, RecView);
			ReleaseElementFunction(EmptyElement, ParaPair);
			if (NullElementSetTest(RecView, NullElementSet) ||
				RecView.KeySpace == nullptr || RecView.Size < 8 ||
				memcmp(RecView.KeySpace, "KRIR", 4) != 0) {
				ZeroElementFunction(EmptyElement, RecView);
				return false;
			}
			CopyElementFunction(RecView, Record);
			ZeroElementFunction(EmptyElement, RecView);
			return true;
		}

		// 记录写回：Info（+名）构建 KRIR → 登记字典 StartupInfo 槽 →
		// 字典对象（65558）序列化重写并落盘。登记信息变更只经此通道。
		static bool CoreKRSWriteEntryInfo(Element& Domain, Element& KernelFolder,
			Element& EntrySuperIndex, CoreKRSEntryInfo& Info,
			const std::string& Name)
		{
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
			CoreKRSBuildEntryRecord(Info, Name, GetEleOrder(ParaPair, 1));
			PutCoreKRSDictionariesStartupInfoFunction(ParaPair,
				GetEleOrder(Domain, Environment::CoreKRSDictionaries));
			ReleaseElementFunction(EmptyElement, ParaPair);

			return CoreKRSWriteDictionariesObject(Domain, KernelFolder);
		}

		// 启动信息对象 → 类型槽 → 实例对象 → CannedData 质料（拥有拷贝）。
		static bool CoreKRSReadInstanceCanned(Element& Domain, Element& StartInfo,
			unsigned int QualityOffset, Element& Material)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element QualityElement;
			Element InstanceSuperIndex;
			Element InstanceObject;
			bool Got = false;
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + QualityOffset;
			UIntToSuperIndexFunction(UIntElement, QualityElement);
			if (CoreKRSReadSlotInstance(QualityElement, StartInfo, InstanceSuperIndex)) {
				CoreKRSReadObject(Domain, InstanceSuperIndex, InstanceObject);
				ReleaseElementFunction(EmptyElement, InstanceSuperIndex);
				ReleaseElementFunction(EmptyElement, QualityElement);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset +
					IntentionalitySuperIndex::CannedData;
				UIntToSuperIndexFunction(UIntElement, QualityElement);
				Got = CoreKRSReadSlotInstance(QualityElement, InstanceObject, Material);
				ZeroElementFunction(EmptyElement, InstanceObject);
			}
			ReleaseElementFunction(EmptyElement, QualityElement);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return Got;
		}

		// 登记项信息统一解析（服务全链路唯一入口）：依次探测 ①登记字典
		// StartupInfo 槽 KRIR 记录（数据化格式）②入口对象 CannedData KRIR
		// （旧迁移数据）③遗留启动信息链（65557→各类型槽实例）。
		// 任一路径异常收敛为字段留空。
		static bool CoreKRSReadEntryInfo(Element& Domain, Element& EntrySuperIndex,
			CoreKRSEntryInfo& Info)
		{
			using namespace IntentionalitySuperIndex;
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element QualityElement;
			Element StartInfoSI;
			Element StartInfo;
			Element Entry;

			bool HasInfo = false;
			try {
				// ①数据化记录：登记字典 StartupInfo 槽载荷以 'KRIR' 起头。
				{
					Element Record;
					if (CoreKRSReadEntryStartupRecord(Domain, EntrySuperIndex, Record)) {
						if (CoreKRSParseEntryRecord(Record.KeySpace, Record.Size, Info)) {
							Info.Compact = true;
							HasInfo = true;
						}
						ReleaseElementFunction(EmptyElement, Record);
						ReleaseElementFunction(EmptyElement, UIntElement);
						return true;
					}
				}

				CoreKRSReadObject(Domain, EntrySuperIndex, Entry);

				// ②旧迁移格式：入口对象 CannedData 槽载荷以 'KRIR' 起头。
				GetUIntElement(UIntElement) = ISIOffset + CannedData;
				UIntToSuperIndexFunction(UIntElement, QualityElement);
				Element Canned;
				if (CoreKRSReadSlotInstance(QualityElement, Entry, Canned) &&
					Canned.KeySpace != nullptr && Canned.Size >= 8 &&
					memcmp(Canned.KeySpace, "KRIR", 4) == 0) {
					if (CoreKRSParseEntryRecord(Canned.KeySpace, Canned.Size, Info)) {
						Info.Compact = true;
						HasInfo = true;
					}
					ReleaseElementFunction(EmptyElement, Canned);
					ReleaseElementFunction(EmptyElement, QualityElement);
					ZeroElementFunction(EmptyElement, Entry);
					ReleaseElementFunction(EmptyElement, UIntElement);
					return true;
				}
				if (!NullElementSetTest(Canned, NullElementSet)) {
					ReleaseElementFunction(EmptyElement, Canned);
				}
				ReleaseElementFunction(EmptyElement, QualityElement);

				// ③遗留链：入口 →启动信息(65557)→ 各类型槽实例。
				GetUIntElement(UIntElement) = ISIOffset + CoreKRSDExecuteInformation;
				UIntToSuperIndexFunction(UIntElement, QualityElement);
				if (CoreKRSReadSlotInstance(QualityElement, Entry, StartInfoSI)) {
					CoreKRSReadObject(Domain, StartInfoSI, StartInfo);
					ReleaseElementFunction(EmptyElement, StartInfoSI);

					CoreKRSReadInstanceCanned(Domain, StartInfo,
						CoreKRSFolderAddressType, Info.Folder);
					CoreKRSReadInstanceCanned(Domain, StartInfo,
						CoreKRSRelativeAddressType, Info.Relative);
					CoreKRSReadInstanceCanned(Domain, StartInfo,
						CoreKRSDictionariesSuperIndexType, Info.DictSI);
					CoreKRSReadInstanceCanned(Domain, StartInfo,
						CoreKRSDependInformation, Info.Depend);
					CoreKRSReadInstanceCanned(Domain, StartInfo,
						CoreKRSDllInformationType, Info.Dll);

					// 附属实例链：启动信息上除上述标准槽与 ShowStream 外的
					// 实例槽原样收进 Aux（遗留符号表等）。
					{
						std::string AuxBuf;
						unsigned int AuxN = 0;
						Element& Pairs = GetEleOrder(StartInfo, 0);
						for (unsigned int midI = 0; midI < GetEleOrderSize(Pairs); midI++) {
							Element& QE = GetEleOrder(GetEleOrder(Pairs, midI), 0);
							if (QE.KeySpace == nullptr || QE.Size == 0) continue;
							Element QU;
							NewUIntElementFunction(EmptyElement, QU);
							SuperIndexToUIntFunction(QE, QU);
							unsigned int QOff = GetUIntElement(QU);
							ReleaseElementFunction(EmptyElement, QU);
							if (QOff < ISIOffset) continue;
							unsigned int Off2 = QOff - ISIOffset;
							if (Off2 == ShowStream || Off2 == CoreKRSFolderAddressType ||
								Off2 == CoreKRSRelativeAddressType ||
								Off2 == CoreKRSDictionariesSuperIndexType ||
								Off2 == CoreKRSDependInformation ||
								Off2 == CoreKRSDllInformationType) {
								continue;
							}
							Element& ME = GetEleOrder(GetEleOrder(Pairs, midI), 1);
							if (ME.KeySpace == nullptr || ME.Size == 0) continue;
							unsigned int Q32 = QOff;
							unsigned int ML = ME.Size;
							AuxBuf.append((char*)&Q32, 4);
							AuxBuf.append((char*)&ML, 4);
							AuxBuf.append(ME.KeySpace, ML);
							AuxN++;
						}
						if (AuxN != 0) {
							std::string H;
							unsigned int N32 = AuxN;
							H.append((char*)&N32, 4);
							H += AuxBuf;
							Element UIntE;
							NewUIntElementFunction(EmptyElement, UIntE);
							GetUIntElement(UIntE) = (unsigned int)H.size();
							ResizeElementFunction(UIntE, Info.Aux);
							ReleaseElementFunction(EmptyElement, UIntE);
							memcpy_s(Info.Aux.KeySpace, Info.Aux.Size, H.data(), H.size());
						}
					}

					HasInfo = true;
					ZeroElementFunction(EmptyElement, StartInfo);
				}
				ReleaseElementFunction(EmptyElement, QualityElement);
			}
			catch (Element&) {
			}
			ZeroElementFunction(EmptyElement, Entry);
			ReleaseElementFunction(EmptyElement, StartInfoSI);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return HasInfo;
		}

		// 登记项名：登记字典 KRIR 记录名优先（数据化项无入口对象），
		// 否则入口对象 ShowStream 质料（GBK，去尾 \0）。
		static std::string CoreKRSEntryName(Element& Domain, Element& EntrySuperIndex)
		{
			using namespace IntentionalitySuperIndex;
			std::string Name;
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element Q, M, Entry;
			try {
				Element Record;
				if (CoreKRSReadEntryStartupRecord(Domain, EntrySuperIndex, Record)) {
					if (Record.Size > 8 && memcmp(Record.KeySpace, "KRIR", 4) == 0) {
						unsigned int Fields = *(unsigned short*)(Record.KeySpace + 6);
						unsigned int Off = 8;
						for (unsigned int midI = 0; midI < Fields &&
							Off + 5 <= Record.Size; midI++) {
							unsigned char Tag = (unsigned char)Record.KeySpace[Off];
							unsigned int Len = *(unsigned int*)(Record.KeySpace + Off + 1);
							Off += 5;
							if (Off + Len > Record.Size) break;
							if (Tag == CoreKRSEntryRecord_Tag::KRIR_Name && Len != 0) {
								Name.assign(Record.KeySpace + Off,
									Record.KeySpace[Off + Len - 1] == '\0' ? Len - 1 : Len);
								break;
							}
							Off += Len;
						}
					}
					ReleaseElementFunction(EmptyElement, Record);
				}
				if (!Name.empty()) {
					ReleaseElementFunction(EmptyElement, UIntElement);
					return Name;
				}
				CoreKRSReadObject(Domain, EntrySuperIndex, Entry);
				GetUIntElement(UIntElement) = ISIOffset + ShowStream;
				UIntToSuperIndexFunction(UIntElement, Q);
				if (CoreKRSReadSlotInstance(Q, Entry, M) &&
					M.KeySpace != nullptr) {
					Name.assign(M.KeySpace, M.Size > 0 ? M.Size - 1 : 0);
					ReleaseElementFunction(EmptyElement, M);
				}
				ReleaseElementFunction(EmptyElement, Q);
			}
			catch (Element&) {
			}
			ZeroElementFunction(EmptyElement, Entry);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return Name;
		}

		// 探测 ProbeSuperIndex 挂在 EES 的哪个子检索器语境下：
		// 枚举 EES 的 SubEES 表，逐语境用 SelectSuperIndexSubEES 查询（返回
		// UINT_MAX=未注册 / 地址=已注册），命中时把语境超索引拷贝进 Context 并返回 true。
		// 不用 ReadElementEnvironmentSearcher——其"未注册"以 throw Element(OrderOut)
		// 表达，枚举探测会在每个未挂载语境上触发一次 first-chance 异常中断。
		static bool CoreKRSProbeContext(Element& Domain, Element& ProbeSuperIndex, Element& Context)
		{
			using namespace EES_Base_Struct;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element& SubEESOrder = GetEleOrder(GetEleOrder(Domain, Environment::EES), EESSubEES);
			Element UInt2;
			NewUIntElementFunction(EmptyElement, UInt2);

			Element SelectResult;
			NewUIntElementFunction(EmptyElement, SelectResult);

			for (unsigned int midI = 0; midI < GetEleOrderSize(SubEESOrder); midI++) {
				Element& ContextSuperIndex = GetEleOrder(GetEleOrder(SubEESOrder, midI), SubEESSuperIndex);
				// 超索引 0 是系统子检索器（8位引用映射），其 Map 非对象检索布局，不能探测。
				SuperIndexToUIntFunction(ContextSuperIndex, UInt2);
				if (GetUIntElement(UInt2) == 0) {
					continue;
				}

				GetEleOrder(ParaPair, 0) |= ProbeSuperIndex;
				GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(SubEESOrder, midI), SubEESEle);
				SelectSuperIndexSubEESFunction(ParaPair, SelectResult);
				if (GetUIntElement(SelectResult) == UINT_MAX) {
					continue;
				}
				// 命中：对象已挂载在该语境下；拷贝语境超索引返回。
				CopyElementFunction(ContextSuperIndex, Context);
				ReleaseElementFunction(EmptyElement, SelectResult);
				ReleaseElementFunction(EmptyElement, UInt2);
				ReleaseElementFunction(EmptyElement, UIntElement);
				ReleaseElementFunction(EmptyElement, ParaPair);
				return true;
			}
			ReleaseElementFunction(EmptyElement, SelectResult);
			ReleaseElementFunction(EmptyElement, UInt2);
			ReleaseElementFunction(EmptyElement, UIntElement);
			ReleaseElementFunction(EmptyElement, ParaPair);
			return false;
		}

		// ===== 依赖关系辅助 =====

		// 依赖信息流格式（依赖信息实例的 CannedData）：
		//   [count 原始 UInt32][count × 超索引元素帧(4B长度+SI字节)]
		// 逐项反序列化出被依赖知识库的入口超索引，登记进 EntrySuperIndex 的 DependOrder 槽。
		static void CoreKRSLoginDependInformation(Element& EntrySuperIndex, Element& Information, Element& Dictionaries)
		{
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			Element DependSuperIndex;

			unsigned int Offset = sizeof(unsigned int);
			unsigned int Count = *(unsigned int*)Information.KeySpace;

			for (unsigned int midI = 0; midI < Count && Offset + sizeof(unsigned int) <= Information.Size; midI++) {
				unsigned int Size = *(unsigned int*)(Information.KeySpace + Offset);
				Offset += sizeof(unsigned int);
				if (Size == 0 || Offset + Size > Information.Size) {
					break;
				}

				DependSuperIndex.Size = Size;
				DependSuperIndex.KeySpace = new char[Size];
				memcpy_s(DependSuperIndex.KeySpace, Size, Information.KeySpace + Offset, Size);
				Offset += Size;

				GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
				GetEleOrder(ParaPair, 1) |= DependSuperIndex;
				try {
					LoginCoreKRSDependFunction(ParaPair, Dictionaries);
				}
				catch (Element&) {
					// 重复依赖或未登记项：忽略。
				}
				ReleaseElementFunction(EmptyElement, DependSuperIndex);
			}
		}

		// 反序列化依赖信息流 → 超索引元素序（各槽自有拷贝；UIntNewElementOrder 构造空序）。
		static void CoreKRSInformationToDependOrder(Element& Information, Element& DependOrder)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			GetUIntElement(UIntElement) = 0;
			UIntNewElementOrderFunction(UIntElement, DependOrder);

			if (NullElementSetTest(Information, NullElementSet) || Information.Size < sizeof(unsigned int)) {
				return;
			}

			unsigned int Offset = sizeof(unsigned int);
			unsigned int Count = *(unsigned int*)Information.KeySpace;

			for (unsigned int midI = 0; midI < Count && Offset + sizeof(unsigned int) <= Information.Size; midI++) {
				unsigned int Size = *(unsigned int*)(Information.KeySpace + Offset);
				Offset += sizeof(unsigned int);
				if (Size == 0 || Offset + Size > Information.Size) {
					break;
				}

				Element DependSuperIndex;
				DependSuperIndex.Size = Size;
				DependSuperIndex.KeySpace = new char[Size];
				memcpy_s(DependSuperIndex.KeySpace, Size, Information.KeySpace + Offset, Size);
				Offset += Size;

				PushElementOrderFunction(DependSuperIndex, DependOrder);
			}
		}

		// 序列化超索引元素序 → 依赖信息流（Range 覆盖为自有新流）。
		static void CoreKRSDependOrderToInformation(Element& DependOrder, Element& Information)
		{
			unsigned int Size = sizeof(unsigned int);
			for (unsigned int midI = 0; midI < GetEleOrderSize(DependOrder); midI++) {
				Size += sizeof(unsigned int) + GetEleOrder(DependOrder, midI).Size;
			}

			ZeroElementFunction(EmptyElement, Information);
			Information.Size = Size;
			Information.KeySpace = new char[Size];

			*(unsigned int*)Information.KeySpace = GetEleOrderSize(DependOrder);
			unsigned int Offset = sizeof(unsigned int);
			for (unsigned int midI = 0; midI < GetEleOrderSize(DependOrder); midI++) {
				Element& DependSuperIndex = GetEleOrder(DependOrder, midI);
				*(unsigned int*)(Information.KeySpace + Offset) = DependSuperIndex.Size;
				Offset += sizeof(unsigned int);
				memcpy_s(Information.KeySpace + Offset, Size - Offset, DependSuperIndex.KeySpace, DependSuperIndex.Size);
				Offset += DependSuperIndex.Size;
			}
		}

		// 确保启动信息对象挂接依赖信息实例（质性 65600）；无则新建实例对象
		// （RecursionLogin 分配超索引，CannedData=空依赖流）并挂接。
		// InstanceSuperIndex 得自有拷贝；返回是否已存在（false=新建）。
		static bool CoreKRSEnsureDependInstance(Element& Domain, Element& StartInfoObject,
			Element& InstanceSuperIndex)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element QualityElement;
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CoreKRSDependInformation;
			UIntToSuperIndexFunction(UIntElement, QualityElement);

			if (CoreKRSReadSlotInstance(QualityElement, StartInfoObject, InstanceSuperIndex)) {
				ReleaseElementFunction(EmptyElement, QualityElement);
				return true;
			}

			// 新建依赖信息实例：分配超索引 + 空依赖流 CannedData。
			IntentionalityCMDRecursionLoginFunction(Domain, InstanceSuperIndex);

			Element Instance;
			CoreKRSReadObject(Domain, InstanceSuperIndex, Instance);

			Element DependOrder;
			GetUIntElement(UIntElement) = 0;
			UIntNewElementOrderFunction(UIntElement, DependOrder);
			Element Information;
			CoreKRSDependOrderToInformation(DependOrder, Information);
			ReleaseElementFunction(EmptyElement, DependOrder);

			Element CannedSuperIndex;
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
			UIntToSuperIndexFunction(UIntElement, CannedSuperIndex);
			Element Index;
			CoreKRSEnsureSlot(CannedSuperIndex, Instance, Index);

			GetEleOrder(ParaPair, 0) |= Index;
			GetEleOrder(ParaPair, 1) &= Information;
			PutIntentionalityObjectFunction(ParaPair, Instance);

			ReleaseElementFunction(EmptyElement, Index);
			ReleaseElementFunction(EmptyElement, CannedSuperIndex);
			ZeroElementFunction(EmptyElement, Instance);

			CoreKRSPutSlotInstance(Domain, QualityElement, InstanceSuperIndex, StartInfoObject);
			ReleaseElementFunction(EmptyElement, QualityElement);
			return false;
		}

		// 重写依赖信息实例的 CannedData 为 DependOrder 对应的流。
		static void CoreKRSWriteDependInstance(Element& Domain, Element& InstanceSuperIndex,
			Element& DependOrder)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element Instance;
			CoreKRSReadObject(Domain, InstanceSuperIndex, Instance);

			Element CannedSuperIndex;
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
			UIntToSuperIndexFunction(UIntElement, CannedSuperIndex);
			Element Index;
			CoreKRSEnsureSlot(CannedSuperIndex, Instance, Index);

			Element OldInformation;
			GetEleOrder(ParaPair, 0) |= Index;
			GetEleOrder(ParaPair, 1) |= Instance;
			GetIntentionalityObjectFunction(ParaPair, OldInformation);
			ReleaseElementFunction(EmptyElement, OldInformation);

			Element Information;
			CoreKRSDependOrderToInformation(DependOrder, Information);
			GetEleOrder(ParaPair, 0) |= Index;
			GetEleOrder(ParaPair, 1) &= Information;
			PutIntentionalityObjectFunction(ParaPair, Instance);

			ReleaseElementFunction(EmptyElement, Index);
			ReleaseElementFunction(EmptyElement, CannedSuperIndex);
			ZeroElementFunction(EmptyElement, Instance);
		}

		// 逐登记项解析启动信息链（入口 →启动信息→ 文件夹/相对地址实例 → CannedData），
		// 打开其知识库字典文件得 ISID，探测其对象已挂载的语境并写进字典语境槽；
		// 顺带解析启动信息上的依赖信息实例（质性=内核类型对象65600），把依赖入口
		// 超索引序写进字典 DependOrder 槽。
		// 链不可解析（自举内核等不走文件链的知识库）时按内核语境记录。
		// 前置声明：合并存储辅助（实现位于下方同匿名命名空间）。
		static bool CoreKRSReadMergedFile(Element& FileAddress, Element& Records);
		static bool CoreKRSMergedDictISID(Element& Records, Element& DictSI, Element& ISID);
		static void CoreKRSReleaseMergedRecords(Element& Records);

		static void CoreKRSRecordDictionariesContext(Element& Domain, Element& Dictionaries)
		{
			using namespace CoreKRSDictionaries_Struct;
			using namespace IntentionalitySuperIndexDictionaries_Struct;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element FileAddress;

			Element DictObject;
			Element DictInformation;
			Element DictDictionaries;
			NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, DictDictionaries);

			Element Context;

			unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Dictionaries, CoreKRSD_Parameter), CoreKRSD_End));
			unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Dictionaries, CoreKRSD_Parameter), CoreKRSD_PageSize));

			unsigned int RecPageCount = GetEleOrderSize(GetEleOrder(Dictionaries, CoreKRSD_Order));
			for (unsigned int midI = 0; midI < End; midI++) {
				// 页/槽边界防线：End 越过已分配页时停止（新登记项页扩展缺口 AV 根因）。
				if (PageSize == 0 || midI / PageSize >= RecPageCount) {
					break;
				}
				Element& RecPage = GetEleOrder(GetEleOrder(Dictionaries, CoreKRSD_Order), midI / PageSize);
				unsigned int RecSlot = (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex;
				if (RecPage.KeySpace == nullptr || RecSlot >= GetEleOrderSize(RecPage)) {
					continue;
				}
				Element& EntrySuperIndex = GetEleOrder(RecPage, RecSlot);

				if (NullElementSetTest(EntrySuperIndex, NullElementSet)) {
					continue;
				}

				bool ChainResolved = false;
				// 链断裂：文件夹/相对地址其一读出一空——区别于「无文件链」
				// 的内核占位（两者皆空），断裂项不记兜底语境。
				bool ChainPartial = false;

				// 登记项信息统一解析（KRIR 紧凑记录优先，否则遗留启动信息链）。
				CoreKRSEntryInfo EInfo;
				CoreKRSEntryInfoInit(EInfo);
				try {

				if (CoreKRSReadEntryInfo(Domain, EntrySuperIndex, EInfo)) {

					// 依赖信息流 → DependOrder 槽。
					if (!NullElementSetTest(EInfo.Depend, NullElementSet)) {
						CoreKRSLoginDependInformation(EntrySuperIndex, EInfo.Depend, Dictionaries);
					}

					// 文件夹+相对地址 → 打开字典对象 → CannedData → ISID → 首区间首超索引。
					if (!NullElementSetTest(EInfo.Folder, NullElementSet) &&
						!NullElementSetTest(EInfo.Relative, NullElementSet)) {
						CoreKRSJoinFileAddress(EInfo.Folder, EInfo.Relative, FileAddress);
						if (!NullElementSetTest(EInfo.DictSI, NullElementSet)) {
							// 合并格式：相对地址指合并文件 → 全记录 → 字典SI定位 ISID。
							Element MRecs2;
							ZeroElementFunction(EmptyElement, MRecs2);
							if (CoreKRSReadMergedFile(FileAddress, MRecs2) &&
								CoreKRSMergedDictISID(MRecs2, EInfo.DictSI, DictDictionaries)) {
								ChainResolved = true;
								if (GetEleOrderSize(GetEleOrder(DictDictionaries, ISID_Order)) >= 3) {
									Element& ProbeSI = GetEleOrder(GetEleOrder(DictDictionaries, ISID_Order), 1);
									Element ProbeU;
									NewUIntElementFunction(EmptyElement, ProbeU);
									unsigned int ProbeVal = 0;
									if (SuperIndexToUIntFunction(ProbeSI, ProbeU)) {
										ProbeVal = GetUIntElement(ProbeU);
									}
									ReleaseElementFunction(EmptyElement, ProbeU);
									// 0基知识库全部以 SI(0) 为首对象，禁止跨全体 SubEES 盲探 SI(0)
									// （否则会把未装载库误记到首个已装载的 0基库语境）；已装载库的语境
									// 由 CoreKRSEnsureKRSContext 显式写入，此处仅保留已有槽或非 0 遗留段探测。
									Element ExistingCtx;
									GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
									GetEleOrder(ParaPair, 1) |= Dictionaries;
									ReadCoreKRSDictionariesContextFunction(ParaPair, ExistingCtx);
									bool AlreadyHasCtx = !NullElementSetTest(ExistingCtx, NullElementSet);
									ZeroElementFunction(EmptyElement, ExistingCtx);
									if (!AlreadyHasCtx && ProbeVal != 0 &&
										CoreKRSProbeContext(Domain, ProbeSI, Context)) {
										GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
										GetEleOrder(ParaPair, 1) &= Context;
										PutCoreKRSDictionariesContextFunction(ParaPair, Dictionaries);
									}
								}
								ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, DictDictionaries);
								NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, DictDictionaries);
							}
							if (!NullElementSetTest(MRecs2, NullElementSet)) {
								CoreKRSReleaseMergedRecords(MRecs2);
							}
						}
						else if (CoreKRSReadFileObject(FileAddress, DictObject)) {
							// 字典对象的数据序偶（CannedData 类质性，序偶按质性升序在首位）：
							// 其质性属该知识库自身超索引空间，故不按内核质性查找而直接读序偶0的质料。
							if (GetEleOrderSize(GetEleOrder(DictObject, 0)) != 0) {
								Element& DictInfoView = GetEleOrder(GetEleOrder(GetEleOrder(DictObject, 0), 0), 1);
								CopyElementFunction(DictInfoView, DictInformation);
								InformationToIntentionalitySuperIndexDictionariesFunction(DictInformation, DictDictionaries);
								ReleaseElementFunction(EmptyElement, DictInformation);
								ChainResolved = true;

								if (GetEleOrderSize(GetEleOrder(DictDictionaries, ISID_Order)) >= 3) {
									Element& ProbeSI = GetEleOrder(GetEleOrder(DictDictionaries, ISID_Order), 1);
									Element ProbeU;
									NewUIntElementFunction(EmptyElement, ProbeU);
									unsigned int ProbeVal = 0;
									if (SuperIndexToUIntFunction(ProbeSI, ProbeU)) {
										ProbeVal = GetUIntElement(ProbeU);
									}
									ReleaseElementFunction(EmptyElement, ProbeU);
									Element ExistingCtx;
									GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
									GetEleOrder(ParaPair, 1) |= Dictionaries;
									ReadCoreKRSDictionariesContextFunction(ParaPair, ExistingCtx);
									bool AlreadyHasCtx = !NullElementSetTest(ExistingCtx, NullElementSet);
									ZeroElementFunction(EmptyElement, ExistingCtx);
									if (!AlreadyHasCtx && ProbeVal != 0 &&
										CoreKRSProbeContext(Domain, ProbeSI, Context)) {
										GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
										GetEleOrder(ParaPair, 1) &= Context;
										PutCoreKRSDictionariesContextFunction(ParaPair, Dictionaries);
									}
								}
								ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, DictDictionaries);
								NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, DictDictionaries);
							}
							ReleaseIntentionalityObjectFunction(EmptyElement, DictObject);
						}
						ReleaseElementFunction(EmptyElement, FileAddress);
					}
				}

				if (!ChainResolved &&
					(!NullElementSetTest(EInfo.Folder, NullElementSet) ||
					 !NullElementSetTest(EInfo.Relative, NullElementSet))) {
					ChainPartial = true;
				}

				}
				catch (Element&) {
				}
				CoreKRSEntryInfoRelease(EInfo);
				ReleaseElementFunction(EmptyElement, FileAddress);
				// 结构化释放对空元素非法，须先判空。
				if (!NullElementSetTest(DictObject, NullElementSet)) {
					ReleaseIntentionalityObjectFunction(EmptyElement, DictObject);
				}
				ReleaseElementFunction(EmptyElement, DictInformation);

				// 链不可解析（自举内核等不走文件链的知识库）：其对象恒在内核知识库
				// 子检索器语境下，直接记录环境引用。链可解析但探测未命中者属"已登记未装载"，
				// 语境槽留空——待其实际装载时由装载路径写入。链断裂（ChainPartial）
				// 同样留空——兜底记内核会把未挂载依赖误指到内核语境。
				if (!ChainResolved && !ChainPartial &&
					NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
					Dictionaries, CoreKRSD_Order), midI / PageSize),
					(midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_Context), NullElementSet)) {
					CopyElementFunction(GetEleOrder(Domain, Environment::CoreKRSSuperIndex), Context);
					GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
					GetEleOrder(ParaPair, 1) &= Context;
					PutCoreKRSDictionariesContextFunction(ParaPair, Dictionaries);
				}
			}

			ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, DictDictionaries);
		}
	}

	bool OpenIntentionalitySuperIndexDictionariesFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		// 幂等保护：内核字典已挂载（8Bit 引用 Quote_CoreKRSSuperIndex 已注册）时
		// 直接返回——重复执行会再次申请 SubEES、全量重注册对象并改写引用，
		// 导致 CoreKRS 语境指针漂移、登记项 Context 与实际挂载点不一致。
		// 检测走 Select8BitSearcher（SI=0 系统子检索器的专用查询，
		// 返回 UINT_MAX 表示未注册）——不可用 ReadElementEnvironmentSearcher，
		// 其"未注册"语义以抛异常表达，调试器会在 throw 处误报崩溃。
		{
			using namespace EES_Base_Struct;
			Element SubEESSuperIndexEle;
			Element BoolElement;
			NewBoolElementFunction(EmptyElement, BoolElement);
			Element ZeroSI;
			GetUIntElement(UIntElement) = 0;
			UIntToSuperIndexFunction(UIntElement, ZeroSI);
			Element PairSelect;
			NewOrderedPairFunction(EmptyElement, PairSelect);

			Element SubEESZeroEle;
			unsigned int SubEESNumber = GetEleOrder(GetEleOrder(Domain, Environment::EES), EESSubEES).Size / sizeof(Element);
			for (unsigned int i = 0; i < SubEESNumber; i++) {
				GetEleOrder(PairSelect, 0) |= ZeroSI;
				GetEleOrder(PairSelect, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, Environment::EES), EESSubEES), i), SubEESSuperIndex);
				ElementEqualFunction(PairSelect, BoolElement);
				if (GetBoolElement(BoolElement)) {
					SubEESZeroEle |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(Domain, Environment::EES), EESSubEES), i), SubEESEle);
					break;
				}
			}
			ReleaseElementFunction(EmptyElement, BoolElement);
			ReleaseElementFunction(EmptyElement, ZeroSI);
			ReleaseElementFunction(EmptyElement, PairSelect);

			if (!NullElementSetTest(SubEESZeroEle, NullElementSet)) {
				Element Check8Bit;
				New8BitElementFunction(EmptyElement, Check8Bit);
				Get8BitElement(Check8Bit) = SubEES_8Bit_Code::Quote_CoreKRSSuperIndex;

				Element SelectResult;
				NewUIntElementFunction(EmptyElement, SelectResult);

				GetEleOrder(ParaOrder, 0) |= Check8Bit;
				GetEleOrder(ParaOrder, 1) |= SubEESZeroEle;
				Select8BitSearcherFunction(ParaOrder, SelectResult);

				ReleaseElementFunction(EmptyElement, Check8Bit);
				ZeroElementFunction(EmptyElement, SubEESZeroEle);

				if (GetUIntElement(SelectResult) != UINT_MAX) {
					ReleaseElementFunction(EmptyElement, SelectResult);
					std::cout << "Intentionality Super Index Dictionaries Already Loaded.\n";
					getchar();
					getchar();
					return true;
				}
				ReleaseElementFunction(EmptyElement, SelectResult);
			}
		}

		Element DictionariesSuperIndex;
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SIIDI;
		UIntToSuperIndexFunction(UIntElement, DictionariesSuperIndex);

		Element FstreamAddress;
		IntentionalitySuperIndexToTxtAddressFunction(DictionariesSuperIndex, FstreamAddress);

		Element Fstream;
		NewFstreamFunction(EmptyElement, Fstream);

		OpenFstreamFunction(FstreamAddress, Fstream);

		Element DictionariesObject;
		FstreamReadIntentionalityObjectFunction(Fstream, DictionariesObject);

		CloseFstreamFunction(EmptyElement, Fstream);
		ReleaseFstreamFunction(EmptyElement, Fstream);

		Element CannedDataSuperIndex;
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
		UIntToSuperIndexFunction(UIntElement, CannedDataSuperIndex);

		GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
		GetEleOrder(ParaOrder, 1) |= DictionariesObject;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		Element DictionariesInformation;

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= DictionariesObject;
		ReadIntentionalityObjectFunction(ParaOrder, DictionariesInformation);

		Element Dictionaries;
		NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, Dictionaries);

		InformationToIntentionalitySuperIndexDictionariesFunction(DictionariesInformation, Dictionaries);

		ReleaseIntentionalityObjectFunction(EmptyElement, DictionariesObject);

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);
		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRSSuperIndex;

		Element _8BitSubEESSuperIndex;
		GetUIntElement(UIntElement) = 0;
		UIntToSuperIndexFunction(UIntElement, _8BitSubEESSuperIndex);

		GetEleOrder(ParaOrder, 0) |= _8BitSubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		LoginElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Domain, Environment::EES));

		SortElementEnvironmentSearcherFunction(EmptyElement, GetEleOrder(Domain, Environment::EES));

		Element KRSSuperIndex;
		ApplySubEESSuperIndexFunction(GetEleOrder(Domain, Environment::EES), KRSSuperIndex);

		GetEleOrder(ParaOrder, 0) |= _8BitSubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		CopyElementFunction(KRSSuperIndex, GetEleOrder(ParaOrder, 2));
		PutElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Domain, Environment::EES));

		Element SuperIndexSubEESParameter;
		NewSuperIndexSubEESDefaultParameterFunction(EmptyElement, SuperIndexSubEESParameter);

		Element SuperIndexSubEESElement;
		NewSuperIndexSubEESFunction(SuperIndexSubEESParameter, SuperIndexSubEESElement);

		GetEleOrder(ParaOrder, 0) |= KRSSuperIndex;
		GetEleOrder(ParaOrder, 1) &= SuperIndexSubEESElement;
		LoginSuperIndexSubEESMapSetFunction(EmptyElement, GetEleOrder(ParaOrder, 2));

		LoginSubEESEESFunction(ParaOrder, GetEleOrder(Domain, Environment::EES));

		GetEleOrder(ParaOrder, 0) |= KRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= Dictionaries;

		SystemLoginIntentionalitySuperIndexDictionariesFunction(ParaOrder, GetEleOrder(Domain, Environment::EES));

		ZeroElementFunction(EmptyElement, DictionariesInformation);

		return true;
	}

	Map OpenIntentionalitySuperIndexDictionaries(&ElementOrderSet, &NullElementSet, OpenIntentionalitySuperIndexDictionariesFunction);

namespace {
	// 前置声明：实现位于下方匿名命名空间。
	static bool CoreKRSWriteMergedKRSObjects(Element& Domain, Element& ContextSI,
		Element& ISID, Element& FileAddress);
}

	bool UpdateIntentionalitySuperIndexDictionariesFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element SystemSubEESSuperIndex;
		GetUIntElement(UIntElement) = 0;
		UIntToSuperIndexFunction(UIntElement, SystemSubEESSuperIndex);

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);

		Element CoreKRSSuperIndex;

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 0) |= SystemSubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, CoreKRSSuperIndex);

		Element IntentionalitySuperIndex;
		GetUIntElement(UIntElement) = KRSIntentionalityISIOffset + IntentionalitySuperIndex::SIIDI;
		UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

		Element DictionariesIntentionality;

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= IntentionalitySuperIndex;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, DictionariesIntentionality);

		Element IntentionalityManage;

		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_IntentionalityAllotor;
		GetEleOrder(ParaOrder, 0) |= SystemSubEESSuperIndex;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityManage);

		Element DictionariesElement;
		NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, DictionariesElement);

		IntentionalitySuperIndexManagerToDictionariesFunction(IntentionalityManage, DictionariesElement);

		Element InformationElement;

		IntentionalitySuperIndexDictionariesToInformationFunction(DictionariesElement, InformationElement);

		ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);

		ReleaseElementFunction(EmptyElement, IntentionalitySuperIndex);
		GetUIntElement(UIntElement) = KRSIntentionalityISIOffset + IntentionalitySuperIndex::CannedData;
		UIntToSuperIndexFunction(UIntElement, IntentionalitySuperIndex);

		Element ZeroElement;

		GetEleOrder(ParaOrder, 0) |= IntentionalitySuperIndex;
		GetEleOrder(ParaOrder, 1) |= DictionariesIntentionality;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= DictionariesIntentionality;
		GetIntentionalityObjectFunction(ParaOrder, ZeroElement);

		ReleaseElementFunction(EmptyElement, ZeroElement);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) &= InformationElement;
		PutIntentionalityObjectFunction(ParaOrder, DictionariesIntentionality);

		// 合并库 → 整库重写单文件；否则逐对象 .txt 落盘。
		{
			Element MInfo;
			if (ReadKRSMergedFileDictionariesFunction(CoreKRSSuperIndex, MInfo)) {
				CoreKRSWriteMergedKRSObjects(Domain, CoreKRSSuperIndex,
					DictionariesElement, GetEleOrder(MInfo, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(MInfo, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(MInfo, 1));
				ReleaseElementFunction(EmptyElement, MInfo);
			}
			else {
				GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
				GetEleOrder(ParaOrder, 1) |= DictionariesElement;
				FstreamPutIntentionalitySuperIndexDictionariesFunction(ParaOrder, GetEleOrder(Domain, Environment::EES));
			}
		}

		ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, DictionariesElement);

		ZeroElementFunction(EmptyElement, DictionariesIntentionality);
		ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);
		ZeroElementFunction(EmptyElement, IntentionalityManage);

		return true;
	}

	Map UpdateIntentionalitySuperIndexDictionaries(&ElementOrderSet, &NullElementSet, UpdateIntentionalitySuperIndexDictionariesFunction);

	namespace {
		// 前置声明：实现位于下方匿名命名空间（与 CoreKRSMountKRS 等共用设施同区）。
		static bool CoreKRSEnsureKRSContext(Element& Domain, Element& EntrySuperIndex,
			Element& Dictionaries, Element& ISID, unsigned int& KRSOffset, Element& ContextSI,
			bool SkipDllBridge = false);
		static void CoreKRSEnsureKRSContextDependFirst(Element& Domain, Element& EntrySuperIndex,
			Element& Dictionaries, Element& VisitedOrder);
		static void CoreKRSUnmountAllDictionaries(Element& Domain, Element& Dictionaries);
	}

	bool LoadCoreKRSDictionariesCMDFunction(Element& Domain, Element& Range)
	{
		using namespace CoreKRSDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		// 幂等保护：字典常驻环境槽已装载则直接返回——重复装载会先卸载
		// 旧语境再重建，卸载路径与释放路径叠加会 double-free 语境槽 SI，
		// 且孤儿 SubEES 难以收敛。本进程内字典只装载一次。
		if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 1), CoreKRSD_Parameter), CoreKRSD_End)) != 0) {
			return true;
		}

		Element CannedDataSuperIndex;
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
		UIntToSuperIndexFunction(UIntElement, CannedDataSuperIndex);

		Element IntentionalityElement;

		Element Information;

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 0);
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

		GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			std::cout << "Intentionality Not Found.";

			getchar();
			getchar();

			ZeroElementFunction(EmptyElement, IntentionalityElement);

			return true;
		}

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		ReadIntentionalityObjectFunction(ParaOrder, Information);

		// 字典常驻环境槽：重复装载已由幂等保护拦截，此处仅首次装载。
		if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 1), CoreKRSD_Parameter), CoreKRSD_End)) != 0) {
			ReleaseCoreKRSDictionariesFunction(EmptyElement, GetEleOrder(Domain, Environment::CoreKRSDictionaries));
			NewCoreKRSDictionariesFunction(EmptyElement, GetEleOrder(Domain, Environment::CoreKRSDictionaries));
			GetEleOrder(Range, 1) |= GetEleOrder(Domain, Environment::CoreKRSDictionaries);
		}

		DataToCoreKRSDictionariesFunction(Information, GetEleOrder(Range, 1));

		// 记录 65558.txt 初始装载的内核种子登记项集合：动态从 kb_catalog.json 挂载的知识库
		// 仅驻留内存字典，后续任何字典写盘只持久化种子集合，不再修改内核 65558.txt。
		{
			std::lock_guard<std::recursive_mutex> L(gCoreSeedMtx);
			gCoreSeedEntries.clear();
			Element& SeedDict = GetEleOrder(Range, 1);
			unsigned int SeedEnd = GetUIntElement(GetEleOrder(GetEleOrder(
				SeedDict, CoreKRSD_Parameter), CoreKRSD_End));
			unsigned int SeedPg = GetUIntElement(GetEleOrder(GetEleOrder(
				SeedDict, CoreKRSD_Parameter), CoreKRSD_PageSize));
			for (unsigned int sI = 0; sI < SeedEnd && SeedPg != 0; sI++) {
				Element& EntrySI = GetEleOrder(GetEleOrder(GetEleOrder(SeedDict, CoreKRSD_Order),
					sI / SeedPg), (sI % SeedPg) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex);
				if (NullElementSetTest(EntrySI, NullElementSet)) continue;
				if (SuperIndexToUIntFunction(EntrySI, UIntElement)) {
					gCoreSeedEntries.insert(GetUIntElement(UIntElement));
				}
			}
			gCoreSeedInitialized = true;
		}

		// 同步清空管理器索引再重建，防重复登记。
		if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 2), CoreKRSManager_Struct::CoreKRSM_Parameter), CoreKRSManager_Struct::CoreKRSM_End)) != 0) {
			ReleaseCoreKRSManagerFunction(EmptyElement, GetEleOrder(Range, 2));
			NewCoreKRSManagerFunction(EmptyElement, GetEleOrder(Range, 2));
		}
		DictionariesConstructCoreKRSManagerFunction(GetEleOrder(Range, 1), GetEleOrder(Range, 2));

		// 逐登记项解析启动信息链并探测各知识库已挂载的子检索器语境，写入字典语境槽。
		CoreKRSRecordDictionariesContext(Domain, GetEleOrder(Range, 1));

		// 为每个登记知识库在总元素环境检索器中分配子检索器（超索引子检索器类型）：
		// 语境槽已填（探测到既有挂载）→ 复用；链可解析而语境空 → 申请新子检索器
		// 并把 ISID 区间全部对象注册进该语境。链不可解析（如内核自身）跳过。
		// 挂载按依赖序 DFS：登记项声明的依赖知识库先于被依赖者完成挂载，
		// 访问集判重防环（A→B→A 依赖环不会死递归）。
		{
			Element& Dictionaries = GetEleOrder(Range, 1);
			unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(
				Dictionaries, CoreKRSD_Parameter), CoreKRSD_End));
			unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(
				Dictionaries, CoreKRSD_Parameter), CoreKRSD_PageSize));
			unsigned int midI;

			Element VisitedOrder;
			GetUIntElement(UIntElement) = 0;
			UIntNewElementOrderFunction(UIntElement, VisitedOrder);

			for (midI = 0; midI < End; midI++) {
				Element& Entry = GetEleOrder(GetEleOrder(GetEleOrder(Dictionaries, CoreKRSD_Order),
					midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex);

				CoreKRSEnsureKRSContextDependFirst(Domain, Entry, Dictionaries, VisitedOrder);
			}

			for (midI = 0; midI < GetEleOrderSize(VisitedOrder); midI++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(VisitedOrder, midI));
			}
			ReleaseElementFunction(EmptyElement, VisitedOrder);
		}

		ZeroElementFunction(EmptyElement, Information);

		ZeroElementFunction(EmptyElement, IntentionalityElement);

		// 按外部持久化配置 kb_catalog.json 自动挂载声明了 autoMount=true 的非种子知识库（纯内存挂载，不改写 65558.txt）。
		CoreKRSMountAutoCatalogEntries(Domain);

		return true;
	}

	Map LoadCoreKRSDictionariesCMD(&ElementOrderSet, &ElementOrderSet, LoadCoreKRSDictionariesCMDFunction);

	bool ShowCoreKRSDictionariesCMDFunction(Element& Domain, Element& Range)
	{
		using namespace CoreKRSManager_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element ShowSuperIndex;
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
		UIntToSuperIndexFunction(UIntElement, ShowSuperIndex);

		Element SuperIndexElement;
		Element IntentionalityElement;

		Element StreamElement;
		Element ContextElement;
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		unsigned int midI, midJ;

		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 2), CoreKRSM_Parameter), CoreKRSM_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 2), CoreKRSM_Parameter), CoreKRSM_PageSize));
		unsigned int EmptyNumber = GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 2), CoreKRSM_Parameter), CoreKRSM_EmptyNumber));

		getchar();
		system("cls");

		std::cout << "Manager Show: Core KRS Manager" << " 0/" << End - EmptyNumber << std::endl;

		for (midI = 0, midJ = 0; midI < End; midI++, midJ++) {

			if (NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Range, 2), CoreKRSM_Order), midI / PageSize), (midI % PageSize) * CoreKRSM_OrderSize + CoreKRSM_SuperIndex), NullElementSet)) {
				continue;
			}

			SuperIndexToUIntFunction(GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Range, 2), CoreKRSM_Order), midI / PageSize), (midI % PageSize) * CoreKRSM_OrderSize + CoreKRSM_SuperIndex),
				UIntElement);
			std::cout << "Super Index: " << GetUIntElement(UIntElement) << " Show: ";

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Range, 2), CoreKRSM_Order), midI / PageSize), (midI % PageSize) * CoreKRSM_OrderSize + CoreKRSM_SuperIndex);
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= ShowSuperIndex;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

			if (GetUIntElement(UIntElement) == UINT_MAX) {
				std::cout << "The Intentionality Object didn't have Show Stream Intentionality.";
			}
			else {
				GetEleOrder(ParaOrder, 0) |= UIntElement;
				GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
				ReadIntentionalityObjectFunction(ParaOrder, StreamElement);

				std::cout << StreamElement.KeySpace;
			}

			// 查询字典语境槽：装载时已探测并记录的知识库显示其语境超索引。
			GetEleOrder(ParaPair, 0) |= GetEleOrder(GetEleOrder(GetEleOrder(GetEleOrder(
				Range, 2), CoreKRSM_Order), midI / PageSize), (midI % PageSize) * CoreKRSM_OrderSize + CoreKRSM_SuperIndex);
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, 1);
			ReadCoreKRSDictionariesContextFunction(ParaPair, ContextElement);

			if (NullElementSetTest(ContextElement, NullElementSet)) {
				std::cout << "  Context: -";
			}
			else {
				SuperIndexToUIntFunction(ContextElement, UIntElement);
				std::cout << "  Context: " << GetUIntElement(UIntElement);
			}
			ZeroElementFunction(EmptyElement, ContextElement);

			// 依赖列表：显示该知识库声明依赖的其他知识库入口超索引。
			Element DependOrder;
			ReadCoreKRSDictionariesDependFunction(ParaPair, DependOrder);
			if (!NullElementSetTest(DependOrder, NullElementSet)) {
				std::cout << "  Depends:";
				for (unsigned int midK = 0; midK < GetEleOrderSize(DependOrder); midK++) {
					SuperIndexToUIntFunction(GetEleOrder(DependOrder, midK), UIntElement);
					std::cout << " " << GetUIntElement(UIntElement);
				}
			}
			ZeroElementFunction(EmptyElement, DependOrder);

			std::cout << std::endl;

			ZeroElementFunction(EmptyElement, IntentionalityElement);
			ZeroElementFunction(EmptyElement, StreamElement);

			if ((midJ + 1) % PageSize == 0 && (midI + 1) != End) {
				getchar();

				system("cls");

				std::cout << "Manager Show: Core KRS Manager" << " " << midI << "/" << End - EmptyNumber << std::endl;
			}
		}

		getchar();

		return true;
	}

	Map ShowCoreKRSDictionariesCMD(&ElementOrderSet, &ElementOrderSet, ShowCoreKRSDictionariesCMDFunction);

	bool LoginCoreKRSDictionariesCMDFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element Address;
		NewUIntElementFunction(EmptyElement, Address);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element SuperIndexElement;

		Element KRSSuperIndex;

		Element InstanceSuperIndex;
		Element StartInfoSuperIndex;
		Element IntentionalityElement;
		Element IntentionalityElement1;

		Element ZeroElement;

		unsigned int UInt;

		std::cout << "Add Or New?\n";

		std::cout << "1. Add.\n";

		std::cout << "2. New.\n";

		std::cin >> UInt;

		if (UInt == 1) {
			std::cout << "Entry Super Index: ";

			std::cin >> GetUIntElement(UIntElement);

			UIntToSuperIndexFunction(UIntElement, KRSSuperIndex);

			GetEleOrder(ParaOrder, 0) |= KRSSuperIndex;
			GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, Environment::IntentionalityManager);
			OutTestIntentionalitySuperIndexManagerFunction(ParaOrder, BoolElement);

			if (GetBoolElement(BoolElement)) {
				std::cout << "Intentionality Object Not Found.\n";

				getchar();
				getchar();

				return true;
			}
			else {
				LoginCoreKRSDictionariesFunction(KRSSuperIndex, GetEleOrder(Range, 1));
				LoginCoreKRSManagerFunction(KRSSuperIndex, GetEleOrder(Range, 2));
			}
		}
		else {
			Element ShowSuperIndex;
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
			UIntToSuperIndexFunction(UIntElement, ShowSuperIndex);

			// 分配入口对象超索引并挂空对象，随后登记入字典与管理器。
			IntentionalityCMDRecursionLoginFunction(Domain, KRSSuperIndex);

			LoginCoreKRSDictionariesFunction(KRSSuperIndex, GetEleOrder(Range, 1));
			LoginCoreKRSManagerFunction(KRSSuperIndex, GetEleOrder(Range, 2));

			// 入口对象：ShowStream（每次新建对象都询问）。
			CoreKRSReadObject(Domain, KRSSuperIndex, IntentionalityElement);

			CoreKRSEnsureSlot(ShowSuperIndex, IntentionalityElement, UIntElement);

			std::cout << "Entry Core KRS Name: ";

			IntentionalitySingleManageCMDReconstructStreamFunction(UIntElement, IntentionalityElement);

			// 入口对象 <质性=启动信息类型(65557)> → 质料=启动信息实例；
			// 实例每次新建均询问 ShowStream。
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CoreKRSDExecuteInformation;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			CoreKRSNewInstanceObject(Domain, StartInfoSuperIndex,
				"Entry Core KRS Start Information Show Stream: ", nullptr);

			CoreKRSPutSlotInstance(Domain, SuperIndexElement, StartInfoSuperIndex, IntentionalityElement);

			// 启动信息实例：质性65577/65589/65590 → 各地址信息实例（CannedData 存地址）。
			CoreKRSReadObject(Domain, StartInfoSuperIndex, IntentionalityElement1);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + CoreKRSDllInformationType;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			CoreKRSNewInstanceObject(Domain, InstanceSuperIndex,
				"Entry Dll Information Show Stream: ", "Entry Dll Address: ");
			CoreKRSPutSlotInstance(Domain, SuperIndexElement, InstanceSuperIndex, IntentionalityElement1);
			ReleaseElementFunction(EmptyElement, InstanceSuperIndex);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + CoreKRSFolderAddressType;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			CoreKRSNewInstanceObject(Domain, InstanceSuperIndex,
				"Entry Folder Address Information Show Stream: ", "Entry Folder Address: ");
			CoreKRSPutSlotInstance(Domain, SuperIndexElement, InstanceSuperIndex, IntentionalityElement1);
			ReleaseElementFunction(EmptyElement, InstanceSuperIndex);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + CoreKRSRelativeAddressType;
			UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

			CoreKRSNewInstanceObject(Domain, InstanceSuperIndex,
				"Entry Relative Address Information Show Stream: ", "Entry Object Relative Address: ");
			CoreKRSPutSlotInstance(Domain, SuperIndexElement, InstanceSuperIndex, IntentionalityElement1);
			ReleaseElementFunction(EmptyElement, InstanceSuperIndex);

			// 读回文件夹地址实例的 CannedData，询问新 KRS 超索引偏移，
			// 在文件夹上初始化基础意向性对象（文件夹无法打开则跳过）。
			{
				ReleaseElementFunction(EmptyElement, SuperIndexElement);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + CoreKRSFolderAddressType;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

				Element FolderInstanceSI;
				if (CoreKRSReadSlotInstance(SuperIndexElement, IntentionalityElement1, FolderInstanceSI)) {
					Element FolderObject;
					CoreKRSReadObject(Domain, FolderInstanceSI, FolderObject);
					ReleaseElementFunction(EmptyElement, FolderInstanceSI);

					ReleaseElementFunction(EmptyElement, SuperIndexElement);
					GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
					UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

					Element FolderAddress;
					if (CoreKRSReadSlotInstance(SuperIndexElement, FolderObject, FolderAddress)) {
						std::cout << "Entry New KRS Intentionality Super Index Offset: ";
						std::cin >> GetUIntElement(UIntElement);

						Element InitDomain;
						NewOrderedPairFunction(EmptyElement, InitDomain);
						GetEleOrder(InitDomain, 0) |= FolderAddress;
						GetEleOrder(InitDomain, 1) |= UIntElement;

						if (InitializeNewCoreKRSIntentionalityCMDFunction(InitDomain, EmptyElement)) {
							std::cout << "New KRS Base Intentionality Objects Initialized.\n";
						}
						else {
							std::cout << "Folder Cannot Be Opened, Initialize Skipped.\n";
						}
						getchar(); getchar();

						ReleaseElementFunction(EmptyElement, FolderAddress);
					}

					ZeroElementFunction(EmptyElement, FolderObject);
				}
			}

			ZeroElementFunction(EmptyElement, IntentionalityElement1);

			ReleaseElementFunction(EmptyElement, StartInfoSuperIndex);

			ReleaseElementFunction(EmptyElement, SuperIndexElement);
			ReleaseElementFunction(EmptyElement, ShowSuperIndex);

			ZeroElementFunction(EmptyElement, IntentionalityElement);
		}

		// 登记完成后刷新语境记录：已挂载的知识库探测其实际语境，未挂载者留空。
		CoreKRSRecordDictionariesContext(Domain, GetEleOrder(Range, 1));

		return true;
	}

	Map LoginCoreKRSDictionariesCMD(&ElementOrderSet, &ElementOrderSet, LoginCoreKRSDictionariesCMDFunction);

	// 仿照内核知识库初始化流程，在文件夹地址上创建新知识库的基础意向性对象文件：
	// 知识库管理者(Offset+ISIMI)、第一存储页(Offset+One_SuperIndex)、
	// 包含信息(Offset+CannedData)、意向性管理者字典(Offset+SIIDI)，并完成数据初始化。
	// Domain = { 文件夹地址流, 新 KRS 超索引偏移 UInt }；文件无法打开时不进行任何初始化并返回 false。
	bool InitializeNewCoreKRSIntentionalityCMDFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndexDictionaries_Struct;

		unsigned int Offset = GetUIntElement(GetEleOrder(Domain, 1));
		Element& Folder = GetEleOrder(Domain, 0);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element Fstream;

		Element SuperIndexElement;
		Element Information;
		Element Object;

		// ===== 1) 知识库管理者对象（Offset + ISIMI）=====
		// CannedData = 管理器初始化信息：[页数=1][{size, 首页超索引(Offset+One_SuperIndex)}]
		if (!CoreKRSOpenBaseFile(Folder, Offset + IntentionalitySuperIndex::ISIMI, Fstream)) {
			return false;
		}
		{
			Element FirstPageSuperIndex;
			GetUIntElement(UIntElement) = Offset + IntentionalitySuperIndex::One_SuperIndex;
			UIntToSuperIndexFunction(UIntElement, FirstPageSuperIndex);

			GetUIntElement(UIntElement) = sizeof(unsigned int) + sizeof(unsigned int) + FirstPageSuperIndex.Size;
			ResizeElementFunction(UIntElement, Information);
			*(unsigned int*)Information.KeySpace = 1;
			GetUIntElement(UIntElement) = sizeof(unsigned int);
			GetEleOrder(ParaPair, 0) |= FirstPageSuperIndex;
			GetEleOrder(ParaPair, 1) |= UIntElement;
			StreamPutElementFunction(ParaPair, Information);
			ReleaseElementFunction(EmptyElement, FirstPageSuperIndex);
		}
		CoreKRSNewBaseObject(Offset, Information, Object);
		CoreKRSWriteBaseObject(Object, Fstream);

		// ===== 2) 第一存储页对象（Offset + One_SuperIndex）=====
		// CannedData = 首空序信息：独立项 ISIMI + 占用区间 [ISIMI, SIIDI]
		if (!CoreKRSOpenBaseFile(Folder, Offset + IntentionalitySuperIndex::One_SuperIndex, Fstream)) {
			return false;
		}
		{
			Element EmptyOrder;
			NewIntentionalityEmptyOrderFunction(EmptyElement, EmptyOrder);
			GetUIntElement(GetEleOrder(EmptyOrder, 0)) = 1;

			GetUIntElement(UIntElement) = Offset + IntentionalitySuperIndex::ISIMI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(EmptyOrder, 1));
			GetUIntElement(UIntElement) = Offset + IntentionalitySuperIndex::ISIMI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(EmptyOrder, 2));
			GetUIntElement(UIntElement) = Offset + IntentionalitySuperIndex::SIIDI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(EmptyOrder, 3));

			IntentionalityEmptyOrderToInformationFunction(EmptyOrder, Information);
			ReleaseIntentionalityEmptyOrderFunction(EmptyElement, EmptyOrder);
		}
		CoreKRSNewBaseObject(Offset, Information, Object);
		CoreKRSWriteBaseObject(Object, Fstream);

		// ===== 3) 包含信息对象（Offset + CannedData）：空对象 =====
		if (!CoreKRSOpenBaseFile(Folder, Offset + IntentionalitySuperIndex::CannedData, Fstream)) {
			return false;
		}
		NewIntentionalityObjectFunction(EmptyElement, Object);
		CoreKRSWriteBaseObject(Object, Fstream);

		// ===== 4) 意向性管理者字典对象（Offset + SIIDI）=====
		// CannedData = 超索引意向性字典信息：{ 独立项 ISIMI, 占用区间 [ISIMI, SIIDI] }
		if (!CoreKRSOpenBaseFile(Folder, Offset + IntentionalitySuperIndex::SIIDI, Fstream)) {
			return false;
		}
		{
			Element Dictionaries;
			NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, Dictionaries);

			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(Dictionaries, ISID_Order));

			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(Dictionaries, ISID_Order), 0));
			GetUIntElement(GetEleOrder(GetEleOrder(Dictionaries, ISID_Order), 0)) = 1;

			GetUIntElement(UIntElement) = Offset + IntentionalitySuperIndex::ISIMI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(Dictionaries, ISID_Order), 1));
			GetUIntElement(UIntElement) = Offset + IntentionalitySuperIndex::SIIDI;
			UIntToSuperIndexFunction(UIntElement, GetEleOrder(GetEleOrder(Dictionaries, ISID_Order), 2));

			IntentionalitySuperIndexDictionariesToInformationFunction(Dictionaries, Information);
			ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, Dictionaries);
		}
		CoreKRSNewBaseObject(Offset, Information, Object);
		CoreKRSWriteBaseObject(Object, Fstream);

		return true;
	}

	Map InitializeNewCoreKRSIntentionalityCMD(&OrderedPairSet, &NullElementSet, InitializeNewCoreKRSIntentionalityCMDFunction);

	bool LogoutCoreKRSDictionariesCMDFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element KRSSuperIndex;
		Element Index;

		std::cout << "Entry the UInt of the Core KRS Super Index to Logout:\t";

		std::cin >> GetUIntElement(UIntElement);

		UIntToSuperIndexFunction(UIntElement, KRSSuperIndex);

		// 先确认该超索引已登记于管理器。
		{
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			NewUIntElementFunction(EmptyElement, Index);

			GetEleOrder(ParaPair, 0) |= KRSSuperIndex;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, 2);
			SelectCoreKRSManagerFunction(ParaPair, Index);
		}

		if (GetUIntElement(Index) == UINT_MAX) {
			// 未登记仍继续执行对象清理：登记项可能已先行移除而意向性对象
			// 残留在内核意向性管理中（孤儿对象清理路径）。
			std::cout << "Core KRS Not Registered. Clean Orphan Intentionality Objects Only.\n";
		}

		// 注销知识库时同步移除其相关意向性对象：以入口对象为根沿质料链
		// 递归（启动信息实例/各类信息实例/依赖实例/符号表实例…），每对象
		// 经 IntentionalityCMDRecursionLogout 归还内核管理器超索引并摘除
		// EES 注册——不再询问，注销语义含对象清理。
		{
			Element Visited;
			try {
				CoreKRSRecursionLogoutObject(Domain, KRSSuperIndex, Visited);
			}
			catch (Element&) {
			}

			for (unsigned int midI = 0; midI < GetEleOrderSize(Visited); midI++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(Visited, midI));
			}
			ReleaseElementFunction(EmptyElement, Visited);
		}

		if (GetUIntElement(Index) != UINT_MAX) {
			LogoutCoreKRSDictionariesFunction(KRSSuperIndex, GetEleOrder(Range, 1));
			LogoutCoreKRSManagerFunction(KRSSuperIndex, GetEleOrder(Range, 2));
		}
		ReleaseElementFunction(EmptyElement, Index);

		ReleaseElementFunction(EmptyElement, KRSSuperIndex);

		return true;
	}

	Map LogoutCoreKRSDictionariesCMD(&ElementOrderSet, &ElementOrderSet, LogoutCoreKRSDictionariesCMDFunction);

	bool SelectCoreKRSDictionariesCMDFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element KRSSuperIndex;
		Element Index;

		std::cout << "Entry the UInt of the Core KRS Super Index:\t";

		std::cin >> GetUIntElement(UIntElement);

		UIntToSuperIndexFunction(UIntElement, KRSSuperIndex);

		// 在管理器中按超索引查找选中项。
		{
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			NewUIntElementFunction(EmptyElement, Index);

			GetEleOrder(ParaPair, 0) |= KRSSuperIndex;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, 2);
			SelectCoreKRSManagerFunction(ParaPair, Index);
		}

		if (GetUIntElement(Index) == UINT_MAX) {
			std::cout << "Core KRS Not Found.\n";

			getchar();
			getchar();
		}
		else {
			// 单项菜单需访问字典以管理运行时依赖槽：传入 {入口超索引, 字典}。
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			GetEleOrder(ParaPair, 0) |= KRSSuperIndex;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Range, 1);
			CoreKRSDictionariesSingleCMDMainFunction(Domain, ParaPair);
		}

		ReleaseElementFunction(EmptyElement, KRSSuperIndex);

		return true;
	}

	Map SelectCoreKRSDictionariesCMD(&ElementOrderSet, &ElementOrderSet, SelectCoreKRSDictionariesCMDFunction);

	bool UpdateCoreKRSDictionariesCMDFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element CannedDataSuperIndex;
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
		UIntToSuperIndexFunction(UIntElement, CannedDataSuperIndex);

		// 序列化字典登记表，写回字典对象（Range[0] 指向的 65558）的 CannedData 槽。
		Element IntentionalityElement;
		Element Information;

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 0);
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

		GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			AddIntentionalityObjectFunction(CannedDataSuperIndex, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);
		}

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		GetIntentionalityObjectFunction(ParaOrder, Information);

		ReleaseElementFunction(EmptyElement, Information);

		CoreKRSSeedDictionariesToData(GetEleOrder(Range, 1), Information);

		GetEleOrder(ParaOrder, 0) |= UIntElement;
		GetEleOrder(ParaOrder, 1) &= Information;
		PutIntentionalityObjectFunction(ParaOrder, IntentionalityElement);

		ZeroElementFunction(EmptyElement, IntentionalityElement);

		// 全量落盘：重建字典并把字典覆盖范围内全部意向性对象写回 .txt。
		UpdateIntentionalitySuperIndexDictionariesFunction(Domain, EmptyElement);

		return true;
	}

	Map UpdateCoreKRSDictionariesCMD(&ElementOrderSet, &ElementOrderSet, UpdateCoreKRSDictionariesCMDFunction);

	bool ReconstructCoreKRSDictionariesCMDFunction(Element& Domain, Element& Range)
	{
		using namespace CoreKRSDictionaries_Struct;

		if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 1), CoreKRSD_Parameter), CoreKRSD_End)) != 0) {
			std::cout << "Dictionaries Has Loaded.\n";

			getchar();
			getchar();

			return true;
		}

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element CannedDataSuperIndex;
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
		UIntToSuperIndexFunction(UIntElement, CannedDataSuperIndex);

		Element Information;

		Element IntentionalityElement;

		unsigned int UInt;

		GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Range, 0);
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		ReadElementEnvironmentSearcherFunction(ParaOrder, IntentionalityElement);

		GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
		GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
		SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

		if (GetUIntElement(UIntElement) == UINT_MAX) {
			AddIntentionalityObjectFunction(CannedDataSuperIndex, IntentionalityElement);

			GetEleOrder(ParaOrder, 0) |= CannedDataSuperIndex;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);
		}

		std::cout << "Reconstruct Canned Data?\n";

		std::cout << "1. Yes.\n";

		std::cout << "2. No.\n";

		std::cin >> UInt;

		if (UInt == 1) {
			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) |= IntentionalityElement;
			GetIntentionalityObjectFunction(ParaOrder, Information);

			ReleaseElementFunction(EmptyElement, Information);

			CoreKRSSeedDictionariesToData(GetEleOrder(Range, 1), Information);

			GetEleOrder(ParaOrder, 0) |= UIntElement;
			GetEleOrder(ParaOrder, 1) &= Information;
			PutIntentionalityObjectFunction(ParaOrder, IntentionalityElement);
		}

		ZeroElementFunction(EmptyElement, IntentionalityElement);

		return true;
	}

	Map ReconstructCoreKRSDictionariesCMD(&ElementOrderSet, &ElementOrderSet, ReconstructCoreKRSDictionariesCMDFunction);

	namespace {
		// 展示启动信息实例上 Quality 槽所挂实例的 ShowStream 与 CannedData。
		static void CoreKRSShowSlotInstance(Element& Domain, Element& QualitySuperIndex,
			Element& StartInfoObject, const char* Label)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element CannedDataSuperIndex;
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
			UIntToSuperIndexFunction(UIntElement, CannedDataSuperIndex);

			Element InstanceSuperIndex;
			Element Instance;
			Element Information;

			std::cout << Label << ": ";

			if (!CoreKRSReadSlotInstance(QualitySuperIndex, StartInfoObject, InstanceSuperIndex)) {
				std::cout << "(Not Set)\n";
				return;
			}

			SuperIndexToUIntFunction(InstanceSuperIndex, UIntElement);
			std::cout << GetUIntElement(UIntElement) << "\t";

			CoreKRSReadObject(Domain, InstanceSuperIndex, Instance);

			IntentionalitySingleManageCMDShowFunction(Instance, EmptyElement);

			GetEleOrder(ParaPair, 0) |= CannedDataSuperIndex;
			GetEleOrder(ParaPair, 1) |= Instance;
			SelectIntentionalityObjectFunction(ParaPair, UIntElement);

			if (GetUIntElement(UIntElement) != UINT_MAX) {
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= Instance;
				ReadIntentionalityObjectFunction(ParaPair, Information);

				if (!NullElementSetTest(Information, NullElementSet)) {
					std::cout << "CannedData:\t" << Information.KeySpace << std::endl;
				}

				ZeroElementFunction(EmptyElement, Information);
			}

			ZeroElementFunction(EmptyElement, Instance);
			ReleaseElementFunction(EmptyElement, InstanceSuperIndex);
		}

		// 重建启动信息实例上 Quality 槽：无实例则新建（询问 ShowStream 与 CannedData）；
		// 已有实例则展示并询问是否重写 CannedData。
		static void CoreKRSReconstructSlotInstance(Element& Domain, Element& QualitySuperIndex,
			Element& StartInfoObject, const char* Label, const char* NamePrompt, const char* DataPrompt)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element InstanceSuperIndex;
			Element Instance;
			Element Index;

			if (!CoreKRSReadSlotInstance(QualitySuperIndex, StartInfoObject, InstanceSuperIndex)) {
				// 无实例：新建并挂接（新建即询问 ShowStream 与 CannedData）。
				CoreKRSNewInstanceObject(Domain, InstanceSuperIndex, NamePrompt, DataPrompt);

				CoreKRSPutSlotInstance(Domain, QualitySuperIndex, InstanceSuperIndex, StartInfoObject);

				ReleaseElementFunction(EmptyElement, InstanceSuperIndex);

				return;
			}

			std::cout << "Current " << Label << ":\n";

			CoreKRSReadObject(Domain, InstanceSuperIndex, Instance);

			IntentionalitySingleManageCMDShowFunction(Instance, EmptyElement);

			unsigned int UInt;

			std::cout << "Reconstruct?\n";

			std::cout << "1. Yes.\n";

			std::cout << "2. No.\n";

			std::cin >> UInt;

			if (UInt == 1) {
				Element CannedDataSuperIndex;
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
				UIntToSuperIndexFunction(UIntElement, CannedDataSuperIndex);

				CoreKRSEnsureSlot(CannedDataSuperIndex, Instance, Index);

				std::cout << DataPrompt;
				IntentionalitySingleManageCMDReconstructStreamFunction(Index, Instance);

				ReleaseElementFunction(EmptyElement, Index);
				ReleaseElementFunction(EmptyElement, CannedDataSuperIndex);
			}

			ZeroElementFunction(EmptyElement, Instance);
			ReleaseElementFunction(EmptyElement, InstanceSuperIndex);
		}

	
	// ===== 单知识库意向性对象字典管理 =====

		// 解析登记项启动信息链 → 字典文件 → ISID 与文件夹地址。
		// 成功返回 true（ISID/Folder 有效）；链不可解析返回 false。
		// ── 合并存储：单文件多对象记录 E{SI}+E{对数}+序偶 ──
		// 读合并文件全部记录到 Records（ElementOrder of OrderedPair{SI,Obj}）。
		static bool CoreKRSReadMergedFile(Element& FileAddress, Element& Records)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			GetUIntElement(UIntElement) = 0;
			UIntNewElementOrderFunction(UIntElement, Records);
			Element FS;
			NewFstreamFunction(EmptyElement, FS);
			if (!OpenFstreamFunction(FileAddress, FS) || !GetFstreamElement(FS).is_open()) {
				CloseFstreamFunction(EmptyElement, FS);
				ReleaseFstreamFunction(EmptyElement, FS);
				ReleaseElementFunction(EmptyElement, Records);
				ReleaseElementFunction(EmptyElement, UIntElement);
				return false;
			}
			struct RawRecSlot { unsigned int Size; char* KeySpace; };
			std::vector<RawRecSlot> RecVec;
			RecVec.reserve(128);
			while (GetFstreamElement(FS).good() &&
				GetFstreamElement(FS).peek() != std::char_traits<char>::eof()) {
				Element Rec;
				try {
					FstreamReadIntentionalityObjectSuperIndexFunction(FS, Rec);
				}
				catch (...) {
					break;
				}
				if (GetFstreamElement(FS).fail()) {
					ReleaseElementFunction(EmptyElement, Rec);
					break;
				}
				RawRecSlot Slot = { Rec.Size, Rec.KeySpace };
				Rec.Size = 0;
				Rec.KeySpace = nullptr;
				RecVec.push_back(Slot);
			}
			CloseFstreamFunction(EmptyElement, FS);
			ReleaseFstreamFunction(EmptyElement, FS);
			if (!RecVec.empty()) {
				ReleaseElementFunction(EmptyElement, Records);
				GetUIntElement(UIntElement) = (unsigned int)RecVec.size();
				UIntNewElementOrderFunction(UIntElement, Records);
				for (size_t i = 0; i < RecVec.size(); ++i) {
					Element& Dst = GetEleOrder(Records, (unsigned int)i);
					Dst.Size = RecVec[i].Size;
					Dst.KeySpace = RecVec[i].KeySpace;
				}
			}
			ReleaseElementFunction(EmptyElement, UIntElement);
			return GetEleOrderSize(Records) != 0;
		}

		// 记录序中定位字典对象（SI==DictSI），其序偶0质料反序列化为 ISID。
		static bool CoreKRSMergedDictISID(Element& Records, Element& DictSI, Element& ISID)
		{
			Element BoolElement;
			NewBoolElementFunction(EmptyElement, BoolElement);
			// 字节级比对（文件读回的 SI 是裸字节元素，与超索引元素可能类型不等）。
			bool Found = false;
			for (unsigned int i = 0; i < GetEleOrderSize(Records); i++) {
				Element& Rec = GetEleOrder(Records, i);
				Element& RecSI = GetEleOrder(Rec, 0);
				if (RecSI.KeySpace == nullptr || DictSI.KeySpace == nullptr ||
					RecSI.Size != DictSI.Size ||
					memcmp(RecSI.KeySpace, DictSI.KeySpace, DictSI.Size) != 0) continue;
				Element& Obj = GetEleOrder(Rec, 1);
				try {
					if (GetEleOrderSize(Obj) != 0 &&
						GetEleOrderSize(GetEleOrder(Obj, 0)) != 0) {
						Element DictInfo;
						CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Obj, 0), 0), 1), DictInfo);
						InformationToIntentionalitySuperIndexDictionariesFunction(DictInfo, ISID);
						ReleaseElementFunction(EmptyElement, DictInfo);
						Found = true;
					}
				}
				catch (Element&) {
				}
				break;
			}
			ReleaseElementFunction(EmptyElement, BoolElement);
			return Found;
		}

		// 记录序列化写入单文件。
		static bool CoreKRSWriteRecordsToFile(Element& FileAddress, Element& Records)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element FS;
			NewFstreamFunction(EmptyElement, FS);
			GetUIntElement(UIntElement) = std::ios::out | std::ios::trunc | std::ios::binary;
			Element FP;
			NewOrderedPairFunction(EmptyElement, FP);
			GetEleOrder(FP, 0) |= FileAddress;
			GetEleOrder(FP, 1) |= UIntElement;
			OpenFstreamByParaFunction(FP, FS);
			ReleaseElementFunction(EmptyElement, FP);
			if (!GetFstreamElement(FS).is_open()) {
				ReleaseFstreamFunction(EmptyElement, FS);
				ReleaseElementFunction(EmptyElement, UIntElement);
				return false;
			}
			for (unsigned int i = 0; i < GetEleOrderSize(Records); i++) {
				Element& Rec = GetEleOrder(Records, i);
				FstreamWriteIntentionalityObjectSuperIndexFunction(Rec, FS);
			}
			CloseFstreamFunction(EmptyElement, FS);
			ReleaseFstreamFunction(EmptyElement, FS);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return true;
		}

		// 释放记录序。
		static void CoreKRSReleaseMergedRecords(Element& Records)
		{
			for (unsigned int i = 0; i < GetEleOrderSize(Records); i++) {
				Element& Rec = GetEleOrder(Records, i);
				ReleaseElementFunction(EmptyElement, GetEleOrder(Rec, 0));
				ReleaseElementFunction(EmptyElement, GetEleOrder(Rec, 1));
				ReleaseElementFunction(EmptyElement, Rec);
			}
			ReleaseElementFunction(EmptyElement, Records);
		}

		// 挂载合并库：申请语境后逐记录 {SI,Obj} 登录+放值（无文件读）。
		static void CoreKRSMountKRSMerged(Element& Domain, Element& Records, Element& ContextSI)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);

			ApplySubEESSuperIndexFunction(GetEleOrder(Domain, Environment::EES), ContextSI);
			Element SubEESParameter;
			NewSuperIndexSubEESDefaultParameterFunction(EmptyElement, SubEESParameter);
			Element SubEESElement;
			NewSuperIndexSubEESFunction(SubEESParameter, SubEESElement);
			GetEleOrder(ParaOrder, 0) |= ContextSI;
			GetEleOrder(ParaOrder, 1) &= SubEESElement;
			LoginSuperIndexSubEESMapSetFunction(EmptyElement, GetEleOrder(ParaOrder, 2));
			LoginSubEESEESFunction(ParaOrder, GetEleOrder(Domain, Environment::EES));

			for (unsigned int i = 0; i < GetEleOrderSize(Records); i++) {
				Element& Rec = GetEleOrder(Records, i);
				try {
					GetEleOrder(ParaOrder, 0) |= ContextSI;
					GetEleOrder(ParaOrder, 1) |= GetEleOrder(Rec, 0);
					LoginElementEnvironmentSearcherFunction(ParaOrder,
						GetEleOrder(Domain, Environment::EES));
					GetEleOrder(ParaOrder, 2) &= GetEleOrder(Rec, 1);
					PutElementEnvironmentSearcherFunction(ParaOrder,
						GetEleOrder(Domain, Environment::EES));
				}
				catch (...) {
				}
			}
			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, UIntElement);
		}

		// 合并库快照构造：按 ISID 逐 SI 读语境对象 → {SI,Obj} 记录序（深拷贝）。
		// 须在 KRSWriteMutex 内调用——枚举与对象拷贝依赖写互斥防并发变异。
		static bool CoreKRSBuildMergedRecords(Element& Domain, Element& ContextSI,
			Element& ISID, Element& Records)
		{
			using namespace IntentionalitySuperIndexDictionaries_Struct;
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);

			GetUIntElement(UIntElement) = 0;
			UIntNewElementOrderFunction(UIntElement, Records);

			Element& Order = GetEleOrder(ISID, ISID_Order);
			unsigned int Sz = GetEleOrderSize(Order);
			if (Sz < 2) {
				ReleaseElementFunction(EmptyElement, ParaOrder);
				ReleaseElementFunction(EmptyElement, UIntElement);
				return false;
			}
			unsigned int BaseI = Sz == 2 ? 0 : 1;
			unsigned int Length = Sz == 2 ? 1 : GetUIntElement(GetEleOrder(Order, 0));

			for (unsigned int midI = 0; midI < Length; midI++) {
				Element First;
				CopyElementFunction(GetEleOrder(Order, BaseI + (midI << 1)), First);
				Element& End = GetEleOrder(Order, BaseI + (midI << 1) + 1);
				Element Next, Pair, Obj;
				Element BoolE;
				NewBoolElementFunction(EmptyElement, BoolE);
				while (true) {
					// End 为含端点（ISID 区间 [st,en] 闭区间，同 2562 原生扫描约定）。
					GetEleOrder(ParaOrder, 0) |= End;
					GetEleOrder(ParaOrder, 1) |= First;
					SuperIndexLessFunction(ParaOrder, BoolE);
					if (GetBoolElement(BoolE)) break;
					GetEleOrder(ParaOrder, 0) |= ContextSI;
					GetEleOrder(ParaOrder, 1) |= First;
					GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
					try {
						ReadElementEnvironmentSearcherFunction(ParaOrder, Obj);
						if (Obj.KeySpace != nullptr) {
							NewOrderedPairFunction(EmptyElement, Pair);
							CopyElementFunction(First, GetEleOrder(Pair, 0));
							CopyElementFunction(Obj, GetEleOrder(Pair, 1));
							PushElementOrderFunction(Pair, Records);
						}
						ZeroElementFunction(EmptyElement, Obj);
					}
					catch (...) {
					}
					SuperIndexSuccessFunction(First, Next);
					ReleaseElementFunction(EmptyElement, First);
					First &= Next;
				}
				ReleaseElementFunction(EmptyElement, First);
				ReleaseElementFunction(EmptyElement, BoolE);
			}

			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return true;
		}

		// 合并库全量重写（Update 路径用）：调用方已持 KRSWriteMutex（递归可达），
		// IO 锁定序保证与 op 路径的落盘顺序=快照顺序。
		static bool CoreKRSWriteMergedKRSObjects(Element& Domain, Element& ContextSI,
			Element& ISID, Element& FileAddress)
		{
			std::lock_guard<std::mutex> IOLock(KRSMergedFileMutex);
			Element Records;
			bool Ok = CoreKRSBuildMergedRecords(Domain, ContextSI, ISID, Records);
			if (Ok) {
				try {
					Ok = CoreKRSWriteRecordsToFile(FileAddress, Records);
				}
				catch (...) {
					Ok = false;
				}
			}
			CoreKRSReleaseMergedRecords(Records);
			return Ok;
		}

		// 语境命中合并映射 → 锁内快照：文件地址与记录序出参移交调用方，
		// 由调用方在 KRSWriteMutex 外、KRSMergedFileMutex 内写盘。
		// 未命中返回 false（走旧逐文件路径）。
		static bool CoreKRSSnapshotMergedIfNeeded(Element& Domain, Element& ContextSI,
			Element& ISID, Element& FileAddress, Element& Records)
		{
			Element MInfo;
			if (!ReadKRSMergedFileDictionariesFunction(ContextSI, MInfo)) return false;
			CopyElementFunction(GetEleOrder(MInfo, 0), FileAddress);
			ZeroElementFunction(EmptyElement, GetEleOrder(MInfo, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(MInfo, 1));
			ReleaseElementFunction(EmptyElement, MInfo);
			return CoreKRSBuildMergedRecords(Domain, ContextSI, ISID, Records);
		}

		// 登记项含字典超索引信息（KRIR DictSI 域 / 旧链质性65602）→ 合并存储：
		// 相对地址指合并文件，字典SI 定位记录取 ISID。后三个可选出参回填合并产物（挂载复用）。
		static bool CoreKRSResolveKRSFile(Element& Domain, Element& EntrySuperIndex,
			Element& ISID, Element& FolderAddress, Element* MergedFileAddress = nullptr,
			Element* MergedRecords = nullptr, Element* MergedDictSI = nullptr)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			CoreKRSEntryInfo EInfo;
			CoreKRSEntryInfoInit(EInfo);

			Element RelativeAddress;
			Element FileAddress;
			Element DictObject;
			Element DictInformation;
			Element MRecs;
			ZeroElementFunction(EmptyElement, MRecs);

			bool Resolved = false;
			try {
				if (CoreKRSReadEntryInfo(Domain, EntrySuperIndex, EInfo)) {
					FolderAddress &= EInfo.Folder;
					RelativeAddress &= EInfo.Relative;
				}
			}
			catch (Element&) {
			}
			Element DictSIElem;
			DictSIElem &= EInfo.DictSI;
			CoreKRSEntryInfoRelease(EInfo);

			if (!NullElementSetTest(DictSIElem, NullElementSet) &&
				!NullElementSetTest(FolderAddress, NullElementSet) &&
				!NullElementSetTest(RelativeAddress, NullElementSet)) {
				// 合并格式：相对地址指合并文件 → 全记录读入 → 按字典SI取 ISID。
				CoreKRSJoinFileAddress(FolderAddress, RelativeAddress, FileAddress);
				bool MfOk = CoreKRSReadMergedFile(FileAddress, MRecs);
				if (MfOk &&
					CoreKRSMergedDictISID(MRecs, DictSIElem, ISID)) {
					Resolved = true;
					if (MergedFileAddress != nullptr) {
						*MergedFileAddress &= FileAddress;
					}
					if (MergedRecords != nullptr) {
						*MergedRecords &= MRecs;
					}
					if (MergedDictSI != nullptr) {
						*MergedDictSI &= DictSIElem;
					}
				}
				if (!NullElementSetTest(FileAddress, NullElementSet)) {
					ReleaseElementFunction(EmptyElement, FileAddress);
				}
			}
			else if (!NullElementSetTest(FolderAddress, NullElementSet) &&
				!NullElementSetTest(RelativeAddress, NullElementSet)) {
				CoreKRSJoinFileAddress(FolderAddress, RelativeAddress, FileAddress);
				if (CoreKRSReadFileObject(FileAddress, DictObject)) {
					// 字典对象的数据序偶按质性升序在首位；其质性属该知识库
					// 自身超索引空间，故直接读序偶0的质料。
					if (GetEleOrderSize(GetEleOrder(DictObject, 0)) != 0) {
						Element& DictInfoView = GetEleOrder(GetEleOrder(GetEleOrder(DictObject, 0), 0), 1);
						CopyElementFunction(DictInfoView, DictInformation);
						InformationToIntentionalitySuperIndexDictionariesFunction(DictInformation, ISID);
						ReleaseElementFunction(EmptyElement, DictInformation);
						Resolved = true;
					}
					ReleaseIntentionalityObjectFunction(EmptyElement, DictObject);
				}
				ReleaseElementFunction(EmptyElement, FileAddress);
			}

			ReleaseElementFunction(EmptyElement, RelativeAddress);
			ReleaseElementFunction(EmptyElement, DictSIElem);
			if (!NullElementSetTest(MRecs, NullElementSet)) {
				CoreKRSReleaseMergedRecords(MRecs);
			}
			if (!NullElementSetTest(DictObject, NullElementSet)) {
				ReleaseIntentionalityObjectFunction(EmptyElement, DictObject);
			}
			return Resolved;
		}

		// 挂载知识库：申请 SubEES 语境并把 ISID 区间全部对象注册进该语境。
		// 前置：LoginKRSFolderDictionaries 已登记目录映射（文件读路径依赖）。
		// ContextSI 输出语境超索引（转交）。
		static void CoreKRSMountKRS(Element& Domain, Element& ISID, Element& ContextSI)
		{
			using namespace EES_Base_Struct;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);

			ApplySubEESSuperIndexFunction(GetEleOrder(Domain, Environment::EES), ContextSI);

			Element SubEESParameter;
			NewSuperIndexSubEESDefaultParameterFunction(EmptyElement, SubEESParameter);
			Element SubEESElement;
			NewSuperIndexSubEESFunction(SubEESParameter, SubEESElement);

			GetEleOrder(ParaOrder, 0) |= ContextSI;
			GetEleOrder(ParaOrder, 1) &= SubEESElement;
			LoginSuperIndexSubEESMapSetFunction(EmptyElement, GetEleOrder(ParaOrder, 2));
			LoginSubEESEESFunction(ParaOrder, GetEleOrder(Domain, Environment::EES));

			GetEleOrder(ParaOrder, 0) |= ContextSI;
			GetEleOrder(ParaOrder, 1) |= ISID;
			SystemLoginIntentionalitySuperIndexDictionariesFunction(ParaOrder,
				GetEleOrder(Domain, Environment::EES));
		}

		// 从已挂载语境物化知识库的意向性超索引管理器：
		// 读 ISIMI 对象 CannedData → ISM 主体；逐页读空序对象 CannedData → 各页空序。
		// 对象固定槽按该库自身基址（Offset = ISID 首区间首 SI）计算。
		static void CoreKRSReadKRSManager(Element& Domain, Element& ContextSI,
			unsigned int Offset, Element& Manager)
		{
			using namespace IntentionalitySuperIndexManager_Struct;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);

			Element ObjectSuperIndex;
			GetUIntElement(UIntElement) = Offset + IntentionalitySuperIndex::ISIMI;
			UIntToSuperIndexFunction(UIntElement, ObjectSuperIndex);

			Element ManagerInfoObject;
			GetEleOrder(ParaOrder, 0) |= ContextSI;
			GetEleOrder(ParaOrder, 1) |= ObjectSuperIndex;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, ManagerInfoObject);

			Element CannedSuperIndex;
			GetUIntElement(UIntElement) = Offset + IntentionalitySuperIndex::CannedData;
			UIntToSuperIndexFunction(UIntElement, CannedSuperIndex);

			GetEleOrder(ParaOrder, 0) |= CannedSuperIndex;
			GetEleOrder(ParaOrder, 1) |= ManagerInfoObject;
			SelectIntentionalityObjectFunction(ParaOrder, UIntElement);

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
				GetEleOrder(ParaOrder, 0) |= ContextSI;
				GetEleOrder(ParaOrder, 1) |= GetEleOrder(GetEleOrder(
					GetEleOrder(Manager, ISIManager_PageOrder), midI), ISIMPage_SuperIndex);
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				ReadElementEnvironmentSearcherFunction(ParaOrder, PageObject);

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

			ReleaseElementFunction(EmptyElement, ObjectSuperIndex);
			ReleaseElementFunction(EmptyElement, CannedSuperIndex);
			ZeroElementFunction(EmptyElement, ManagerInfoObject);
			ZeroElementFunction(EmptyElement, ManagerInformation);
		}

		// 解析登记项启动信息链并确保其知识库语境已挂载：
		//   链可解析 → 登记本库偏移段 [Offset, Offset+0xFFFF] → 文件夹的目录映射（幂等）；
		//   登记项语境槽非空 → 已挂载复用；空 → 申请新 SubEES 语境并装载 ISID 全部对象、
		//   写回语境槽。
		// 输出：ISID（物化的字典结构，调用方持有并释放）、KRSOffset（私有基址）、
		// 遍历本库 ISID 区间查找"知识库基础信息"实例（对象含序偶
// E_Belong_S → CoreKRSBaseInformation），命中后把该实例超索引装填进
// 登记项 BaseInformation 槽——运行期即可按 {登记项, 超索引} 在该库
// 语境中直接读基础信息实例，并经 CoreKRSElementTable/CoreKRSMapTable
// 质性继续取符号表实例。
static void CoreKRSScanBaseInformation(Element& Domain, Element& EntrySuperIndex,
	Element& ContextSI, Element& ISID, Element& Dictionaries, unsigned int KRSOffset)
{
	using namespace IntentionalitySuperIndexDictionaries_Struct;
	using namespace IntentionalitySuperIndex;

	Element UIntElement;
	NewUIntElementFunction(EmptyElement, UIntElement);
	Element ParaPair;
	NewOrderedPairFunction(EmptyElement, ParaPair);
	Element BoolElement;
	NewBoolElementFunction(EmptyElement, BoolElement);

	Element BelongQuality;
	GetUIntElement(UIntElement) = KRSOffset + E_Belong_S;
	UIntToSuperIndexFunction(UIntElement, BelongQuality);
	Element BaseInfoType;
	GetUIntElement(UIntElement) = KRSOffset + CoreKRSBaseInformation;
	UIntToSuperIndexFunction(UIntElement, BaseInfoType);

	unsigned int SectionNumber = GetUIntElement(GetEleOrder(GetEleOrder(ISID, ISID_Order), 0));
	for (unsigned int midS = 0; midS < SectionNumber; midS++) {
		Element Cursor;
		CopyElementFunction(GetEleOrder(GetEleOrder(ISID, ISID_Order), (midS << 1) | 0x1), Cursor);
		Element SectionEnd;
		CopyElementFunction(GetEleOrder(GetEleOrder(ISID, ISID_Order), (midS + 1) << 1), SectionEnd);

		while (1) {
			// 终止：Cursor > SectionEnd（SectionEnd < Cursor）。
			GetEleOrder(ParaPair, 0) |= SectionEnd;
			GetEleOrder(ParaPair, 1) |= Cursor;
			SuperIndexLessFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				break;
			}

			Element Object;
			ZeroElementFunction(EmptyElement, Object);
			{
				// 以挂载返回的 ContextSI 显式读对象（环境序引用非本库语境）。
				Element ParaOrder;
				GetUIntElement(UIntElement) = 3;
				UIntNewElementOrderFunction(UIntElement, ParaOrder);
				GetEleOrder(ParaOrder, 0) |= ContextSI;
				GetEleOrder(ParaOrder, 1) |= Cursor;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				try {
					ReadElementEnvironmentSearcherFunction(ParaOrder, Object);
				}
				catch (...) {
				}
				ReleaseElementFunction(EmptyElement, ParaOrder);
			}

			if (NullElementSetTest(Object, NullElementSet)) {
				// 未注册/读失败（如 ISID 区间含缺文件对象）：跳过继续。
				Element NextSkip;
				SuperIndexSuccessFunction(Cursor, NextSkip);
				ZeroElementFunction(EmptyElement, Cursor);
				Cursor &= NextSkip;
				continue;
			}

			GetEleOrder(ParaPair, 0) |= BelongQuality;
			GetEleOrder(ParaPair, 1) |= Object;
			SelectIntentionalityObjectFunction(ParaPair, UIntElement);

			if (GetUIntElement(UIntElement) != UINT_MAX) {
				Element Material;
				GetEleOrder(ParaPair, 0) |= UIntElement;
				GetEleOrder(ParaPair, 1) |= Object;
				ReadIntentionalityObjectFunction(ParaPair, Material);

				GetEleOrder(ParaPair, 0) |= Material;
				GetEleOrder(ParaPair, 1) |= BaseInfoType;
				ElementEqualFunction(ParaPair, BoolElement);

				if (GetBoolElement(BoolElement)) {
					Element PutPair;
					NewOrderedPairFunction(EmptyElement, PutPair);
					GetEleOrder(PutPair, 0) |= EntrySuperIndex;
					// Put 按 &= 移交槽内所有权：必须给深拷贝——
					// 传 |= 视图会把 Cursor 的缓冲区搬进槽，随后
					// Cursor 释放同一缓冲区导致槽悬垂（退出阶段堆损坏）。
					CopyElementFunction(Cursor, GetEleOrder(PutPair, 1));
					PutCoreKRSDictionariesBaseInformationFunction(PutPair, Dictionaries);
					ReleaseElementFunction(EmptyElement, PutPair);

					ZeroElementFunction(EmptyElement, Material);
					ZeroElementFunction(EmptyElement, Object);
					ReleaseElementFunction(EmptyElement, Cursor);
					ReleaseElementFunction(EmptyElement, SectionEnd);
					ReleaseElementFunction(EmptyElement, BelongQuality);
					ReleaseElementFunction(EmptyElement, BaseInfoType);
					ReleaseElementFunction(EmptyElement, BoolElement);
					ReleaseElementFunction(EmptyElement, UIntElement);
					ReleaseElementFunction(EmptyElement, ParaPair);
					return;
				}
				ZeroElementFunction(EmptyElement, Material);
			}
			ZeroElementFunction(EmptyElement, Object);

			Element Next;
			SuperIndexSuccessFunction(Cursor, Next);
			ZeroElementFunction(EmptyElement, Cursor);
			Cursor &= Next;
		}

		ReleaseElementFunction(EmptyElement, Cursor);
		ReleaseElementFunction(EmptyElement, SectionEnd);
	}

	// 0基知识库兜底：固定头槽 KRSOffset+ShowStream (SI=4) 兼作知识库基础信息与跨库符号表挂接载体。
	{
		Element FallbackSI, FallbackObj, ParaOrder;
		GetUIntElement(UIntElement) = KRSOffset + ShowStream;
		UIntToSuperIndexFunction(UIntElement, FallbackSI);
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		GetEleOrder(ParaOrder, 0) |= ContextSI;
		GetEleOrder(ParaOrder, 1) |= FallbackSI;
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
		try {
			ReadElementEnvironmentSearcherFunction(ParaOrder, FallbackObj);
		}
		catch (...) {
			ZeroElementFunction(EmptyElement, FallbackObj);
		}
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 1));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 2));
		ReleaseElementFunction(EmptyElement, ParaOrder);
		if (!NullElementSetTest(FallbackObj, NullElementSet)) {
			ZeroElementFunction(EmptyElement, FallbackObj);
			Element PutPair;
			NewOrderedPairFunction(EmptyElement, PutPair);
			GetEleOrder(PutPair, 0) |= EntrySuperIndex;
			GetEleOrder(PutPair, 1) &= FallbackSI;
			PutCoreKRSDictionariesBaseInformationFunction(PutPair, Dictionaries);
			ReleaseElementFunction(EmptyElement, PutPair);
		}
		else {
			ReleaseElementFunction(EmptyElement, FallbackSI);
		}
	}

	ReleaseElementFunction(EmptyElement, BelongQuality);
	ReleaseElementFunction(EmptyElement, BaseInfoType);
	ReleaseElementFunction(EmptyElement, BoolElement);
	ReleaseElementFunction(EmptyElement, UIntElement);
	ReleaseElementFunction(EmptyElement, ParaPair);
}

		// 解析登记项信息 → Dll 地址流（拥有拷贝输出，调用方 Release）；
		// KRIR 记录与遗留启动信息链均支持，缺失返回 false。
		static bool CoreKRSResolveKRSDllAddress(Element& Domain, Element& EntrySuperIndex,
			Element& DllAddress)
		{
			CoreKRSEntryInfo EInfo;
			CoreKRSEntryInfoInit(EInfo);
			bool Resolved = false;
			try {
				if (CoreKRSReadEntryInfo(Domain, EntrySuperIndex, EInfo) &&
					!NullElementSetTest(EInfo.Dll, NullElementSet)) {
					DllAddress &= EInfo.Dll;
					Resolved = true;
				}
			}
			catch (Element&) {
			}
			CoreKRSEntryInfoRelease(EInfo);
			return Resolved;
		}

		// 按已解析的 DllElementManager 符号清单构造通用映射检索器：
		// UMS={表实例SI, [{符号名流(深拷贝), Map元素视图(DLL内对象指针)}*N], {N}}。
		// Map 槽是借用视图（ReleaseUniversalMapSearcher 只释放偶数键槽，不触及 Map 槽）。
		static void CoreKRSConstructMapUMS(Element& DEM, Element& TableSI, Element& UMS)
		{
			using namespace DllElementManager_Struct;
			using namespace UniversalMapSearcher_Struct;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, UMS);

			CopyElementFunction(TableSI, GetEleOrder(UMS, UMS_SuperIndex));

			unsigned int Number = GetUIntElement(GetEleOrder(GetEleOrder(DEM, DEM_Parameter), DEM_End));
			GetUIntElement(UIntElement) = Number << 1;
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(UMS, UMS_Order));
			for (unsigned int midI = 0; midI < Number; midI++) {
				Element& Order = GetEleOrder(DEM, DEM_Order);
				CopyElementFunction(GetEleOrder(Order, midI * DEM_OrderSize + DEM_Information),
					GetEleOrder(GetEleOrder(UMS, UMS_Order), midI << 1));
				GetEleOrder(GetEleOrder(UMS, UMS_Order), (midI << 1) | 0x1) |=
					GetEleOrder(Order, midI * DEM_OrderSize + DEM_Element);
			}

			GetUIntElement(UIntElement) = 1;
			UIntNewElementOrderFunction(UIntElement, GetEleOrder(UMS, UMS_Parameter));
			NewUIntElementFunction(EmptyElement, GetEleOrder(GetEleOrder(UMS, UMS_Parameter), UMS_Number));
			GetUIntElement(GetEleOrder(GetEleOrder(UMS, UMS_Parameter), UMS_Number)) = Number;

			ReleaseElementFunction(EmptyElement, UIntElement);
		}

		// 挂载桥接：登记项 Dll 槽装填（启动信息链解析 DLL 地址 → LoadLibrary），
		// UMap 槽装填（基础信息实例 CoreKRSMapTable 槽 → 符号表实例 CannedData →
		// DEM 重建 + GetProcAddress 重解析 → 通用映射检索器），并把检索器登录进
		// 全局 UMSO（KRSPDZ_UMapSet 派发路径）。幂等：槽已装填即跳过；
		// 无 DLL/无映射符号表的知识库属合法形态，任一环节缺失静默略过。
		static void CoreKRSBridgeKRSMaps(Element& Domain, Element& EntrySuperIndex,
			Element& Dictionaries, unsigned int KRSOffset)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element& Manager = GetEleOrder(Domain, Environment::CoreKRSManager);

			Element Index;
			NewUIntElementFunction(EmptyElement, Index);
			GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
			GetEleOrder(ParaPair, 1) |= Manager;
			SelectCoreKRSManagerFunction(ParaPair, Index);
			if (GetUIntElement(Index) == UINT_MAX) {
				ReleaseElementFunction(EmptyElement, Index);
				ReleaseElementFunction(EmptyElement, UIntElement);
				ReleaseElementFunction(EmptyElement, ParaPair);
				return;
			}

			// Dll 槽：空则解析启动信息链 DLL 地址并 LoadLibrary 装入。
			Element DllView;
			ZeroElementFunction(EmptyElement, DllView);
			GetEleOrder(ParaPair, 0) |= Index;
			GetEleOrder(ParaPair, 1) |= Manager;
			ReadCoreKRSManagerDllFunction(ParaPair, DllView);
			if (NullElementSetTest(DllView, NullElementSet)) {
				Element DllAddress;
				ZeroElementFunction(EmptyElement, DllAddress);
				if (CoreKRSResolveKRSDllAddress(Domain, EntrySuperIndex, DllAddress) &&
					!NullElementSetTest(DllAddress, NullElementSet) && DllAddress.Size > 1) {
					Element WinDll;
					NewWinDllFunction(EmptyElement, WinDll);
					LoadWinDllFunction(DllAddress, WinDll);
					if (GetWinDllElement(WinDll) != 0) {
						GetEleOrder(ParaPair, 0) |= Index;
						GetEleOrder(ParaPair, 1) &= WinDll;
						PutCoreKRSManagerDllFunction(ParaPair, Manager);
					}
					else {
						ReleaseElementFunction(EmptyElement, WinDll);
					}
				}
				ZeroElementFunction(EmptyElement, DllAddress);

				ZeroElementFunction(EmptyElement, DllView);
				GetEleOrder(ParaPair, 0) |= Index;
				GetEleOrder(ParaPair, 1) |= Manager;
				ReadCoreKRSManagerDllFunction(ParaPair, DllView);
			}

			// UMap 槽：空且 Dll 已就位 → 映射符号表 → UMS → 槽与全局 UMSO。
			Element UMapView;
			ZeroElementFunction(EmptyElement, UMapView);
			GetEleOrder(ParaPair, 0) |= Index;
			GetEleOrder(ParaPair, 1) |= Manager;
			ReadCoreKRSManagerUMapFunction(ParaPair, UMapView);
			if (NullElementSetTest(UMapView, NullElementSet) &&
				!NullElementSetTest(DllView, NullElementSet)) {
				try {
					Element OffsetUInt;
					NewUIntElementFunction(EmptyElement, OffsetUInt);
					GetUIntElement(OffsetUInt) = KRSOffset;

					Element ParaOrder;
					GetUIntElement(UIntElement) = 6;
					UIntNewElementOrderFunction(UIntElement, ParaOrder);
					GetEleOrder(ParaOrder, 0) |= OffsetUInt;
					GetEleOrder(ParaOrder, 1) |= Dictionaries;
					GetEleOrder(ParaOrder, 2) |= EntrySuperIndex;
					GetEleOrder(ParaOrder, 3) |= GetEleOrder(Domain, Environment::EES);

					Element TableSI;
					ZeroElementFunction(EmptyElement, TableSI);
					CoreKRSReadBaseInformationMapTableFunction(ParaOrder, TableSI);
					if (!NullElementSetTest(TableSI, NullElementSet)) {
						GetEleOrder(ParaOrder, 4) |= DllView;
						GetEleOrder(ParaOrder, 5) |= TableSI;

						Element DEM;
						CoreKRSLoadElementTableFunction(ParaOrder, DEM);

						Element UMS;
						CoreKRSConstructMapUMS(DEM, TableSI, UMS);
						Element UMS2;
						CoreKRSConstructMapUMS(DEM, TableSI, UMS2);

						ReleaseDllElementManagerFunction(EmptyElement, DEM);

						GetEleOrder(ParaPair, 0) |= Index;
						GetEleOrder(ParaPair, 1) &= UMS;
						PutCoreKRSManagerUMapFunction(ParaPair, Manager);

						LoginUniversalMapSearcherOrderFunction(UMS2, UniversalMapSearcherElement);
					}
					ReleaseElementFunction(EmptyElement, TableSI);
					ReleaseElementFunction(EmptyElement, ParaOrder);
					ReleaseElementFunction(EmptyElement, OffsetUInt);
				}
				catch (Element&) {
				}
			}

			ZeroElementFunction(EmptyElement, UMapView);
			ZeroElementFunction(EmptyElement, DllView);
			ReleaseElementFunction(EmptyElement, Index);
			ReleaseElementFunction(EmptyElement, UIntElement);
			ReleaseElementFunction(EmptyElement, ParaPair);
		}

		//   ContextSI（独立语境超索引元素，调用方持有并释放）。
		// 返回 false = 链不可解析（如内核自身占位登记），ISID/ContextSI 可能部分初始化。
		static bool CoreKRSEnsureKRSContext(Element& Domain, Element& EntrySuperIndex,
			Element& Dictionaries, Element& ISID, unsigned int& KRSOffset, Element& ContextSI,
			bool SkipDllBridge)
		{
			using namespace IntentionalitySuperIndexDictionaries_Struct;

			Element FolderAddress;
			Element MergedFileAddress;
			Element MergedRecords;
			Element MergedDictSI;
			ZeroElementFunction(EmptyElement, MergedFileAddress);
			ZeroElementFunction(EmptyElement, MergedRecords);
			ZeroElementFunction(EmptyElement, MergedDictSI);
			if (!CoreKRSResolveKRSFile(Domain, EntrySuperIndex, ISID, FolderAddress,
				&MergedFileAddress, &MergedRecords, &MergedDictSI) ||
				GetEleOrderSize(GetEleOrder(ISID, ISID_Order)) < 2) {
				if (!NullElementSetTest(FolderAddress, NullElementSet)) {
					ReleaseElementFunction(EmptyElement, FolderAddress);
				}
				if (!NullElementSetTest(MergedFileAddress, NullElementSet)) {
					ReleaseElementFunction(EmptyElement, MergedFileAddress);
				}
				if (!NullElementSetTest(MergedDictSI, NullElementSet)) {
					ReleaseElementFunction(EmptyElement, MergedDictSI);
				}
				if (!NullElementSetTest(MergedRecords, NullElementSet)) {
					CoreKRSReleaseMergedRecords(MergedRecords);
				}
				return false;
			}

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			unsigned int OffIdx = GetEleOrderSize(GetEleOrder(ISID, ISID_Order)) == 2 ? 0 : 1;
			SuperIndexToUIntFunction(GetEleOrder(GetEleOrder(ISID, ISID_Order), OffIdx), UIntElement);
			KRSOffset = GetUIntElement(UIntElement);

			// 目录映射：整个偏移段（覆盖管理器后续新分配的对象）。
			{
				Element MapDomain;
				GetUIntElement(UIntElement) = 3;
				UIntNewElementOrderFunction(UIntElement, MapDomain);
				CopyElementFunction(GetEleOrder(GetEleOrder(ISID, ISID_Order), OffIdx),
					GetEleOrder(MapDomain, 0));
				GetUIntElement(UIntElement) = KRSOffset + 0xFFFF;
				UIntToSuperIndexFunction(UIntElement, GetEleOrder(MapDomain, 1));
				CopyElementFunction(FolderAddress, GetEleOrder(MapDomain, 2));
				LoginKRSFolderDictionariesFunction(MapDomain, EmptyElement);
				ReleaseElementFunction(EmptyElement, MapDomain);
			}
			ReleaseElementFunction(EmptyElement, FolderAddress);

			GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
			GetEleOrder(ParaPair, 1) |= Dictionaries;
			ReadCoreKRSDictionariesContextFunction(ParaPair, ContextSI);

			if (NullElementSetTest(ContextSI, NullElementSet)) {
				Element NewContext;
				if (!NullElementSetTest(MergedFileAddress, NullElementSet)) {
					// 合并库：记录序直接注入语境 + 合并映射登记。
					CoreKRSMountKRSMerged(Domain, MergedRecords, NewContext);
					Element MReg, MU;
					NewUIntElementFunction(EmptyElement, MU);
					GetUIntElement(MU) = 3;
					UIntNewElementOrderFunction(MU, MReg);
					ReleaseElementFunction(EmptyElement, MU);
					GetEleOrder(MReg, 0) |= NewContext;
					GetEleOrder(MReg, 1) |= MergedFileAddress;
					GetEleOrder(MReg, 2) |= MergedDictSI;
					LoginKRSMergedFileDictionariesFunction(MReg, EmptyElement);
					ReleaseElementFunction(EmptyElement, MReg);
				}
				else {
					CoreKRSMountKRS(Domain, ISID, NewContext);
				}
				GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
				CopyElementFunction(NewContext, GetEleOrder(ParaPair, 1));
				PutCoreKRSDictionariesContextFunction(ParaPair, Dictionaries);
				ContextSI &= NewContext;


				// 基础信息装填：遍历本库 ISID 找 E_Belong_S→CoreKRSBaseInformation
				// 实例，其超索引写入登记项 BaseInformation 槽（运行期查询入口）。
				CoreKRSScanBaseInformation(Domain, EntrySuperIndex, ContextSI,
					ISID, Dictionaries, KRSOffset);
			}
			else {
				// 统一输出所有权：视图 → 独立副本（调用方一律按独立元素释放）。
				Element ContextCopy;
				CopyElementFunction(ContextSI, ContextCopy);
				ZeroElementFunction(EmptyElement, ContextSI);
				ContextSI &= ContextCopy;
			}

			if (!NullElementSetTest(MergedFileAddress, NullElementSet)) {
				ReleaseElementFunction(EmptyElement, MergedFileAddress);
			}
			if (!NullElementSetTest(MergedDictSI, NullElementSet)) {
				ReleaseElementFunction(EmptyElement, MergedDictSI);
			}
			if (!NullElementSetTest(MergedRecords, NullElementSet)) {
				CoreKRSReleaseMergedRecords(MergedRecords);
			}

			// 通用映射桥接：管理器 Dll 槽装载、UMap 槽构建映射检索器并登录全局 UMSO。
			if (!SkipDllBridge) {
				CoreKRSBridgeKRSMaps(Domain, EntrySuperIndex, Dictionaries, KRSOffset);
			}

			return true;
		}

		// 依赖优先 DFS 挂载：先递归确保登记项 DependOrder 中声明的依赖知识库
		// 完成 CoreKRSEnsureKRSContext（依赖先于被依赖者进入语境），再挂载自身。
		// VisitedOrder（超索引元素序，槽=超索引拷贝）判重防环；
		// 单个登记项的挂载失败（链不可解析/异常）不中断其余登记项。
		static void CoreKRSEnsureKRSContextDependFirst(Element& Domain, Element& EntrySuperIndex,
			Element& Dictionaries, Element& VisitedOrder)
		{
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			Element BoolElement;
			NewBoolElementFunction(EmptyElement, BoolElement);

			for (unsigned int midI = 0; midI < GetEleOrderSize(VisitedOrder); midI++) {
				GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
				GetEleOrder(ParaPair, 1) |= GetEleOrder(VisitedOrder, midI);
				ElementEqualFunction(ParaPair, BoolElement);
				if (GetBoolElement(BoolElement)) {
					ReleaseElementFunction(EmptyElement, BoolElement);
					ReleaseElementFunction(EmptyElement, ParaPair);
					return;
				}
			}
			{
				Element VisitedSuperIndex;
				CopyElementFunction(EntrySuperIndex, VisitedSuperIndex);
				PushElementOrderFunction(VisitedSuperIndex, VisitedOrder);
			}

			// 先确保依赖项挂载。
			Element DependOrder;
			GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
			GetEleOrder(ParaPair, 1) |= Dictionaries;
			ReadCoreKRSDictionariesDependFunction(ParaPair, DependOrder);

			for (unsigned int midI = 0; midI < GetEleOrderSize(DependOrder); midI++) {
				CoreKRSEnsureKRSContextDependFirst(Domain, GetEleOrder(DependOrder, midI),
					Dictionaries, VisitedOrder);
			}
			ZeroElementFunction(EmptyElement, DependOrder);

			// 再挂载自身。
			Element ISID;
			NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID);
			Element ContextSI;
			unsigned int KRSOffset = 0;
			try {
				CoreKRSEnsureKRSContext(Domain, EntrySuperIndex, Dictionaries,
					ISID, KRSOffset, ContextSI);
			}
			catch (Element&) {
			}
			ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID);
			if (!NullElementSetTest(ContextSI, NullElementSet)) {
				ReleaseElementFunction(EmptyElement, ContextSI);
			}

			ReleaseElementFunction(EmptyElement, BoolElement);
			ReleaseElementFunction(EmptyElement, ParaPair);
		}

		// 把登记项的运行时依赖序持久化到启动信息链依赖实例的 CannedData：
		// 入口对象（内核语境读）→启动信息实例→EnsureDependInstance（无则新建挂接；
		// 此时 Quote_IntentionalityAllotor 为内核管理器，新实例分配在内核空间）
		// →WriteDependInstance 重写依赖流。调用方负责异常边界。
		static void CoreKRSPersistDependOrder(Element& Domain, Element& EntrySuperIndex,
			Element& DependOrder)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			Element QualityElement;
			Element StartInfoSI;
			Element StartInfoObject;
			Element DependInstanceSI;
			Element EntryObject;

			// 数据化登记项：依赖序重写进登记字典 StartupInfo 记录并落盘。
			{
				Element RecProbe;
				if (CoreKRSReadEntryStartupRecord(Domain, EntrySuperIndex, RecProbe)) {
					ReleaseElementFunction(EmptyElement, RecProbe);
					CoreKRSEntryInfo EInfo;
					CoreKRSEntryInfoInit(EInfo);
					CoreKRSReadEntryInfo(Domain, EntrySuperIndex, EInfo);
					Element NewDepend;
					CoreKRSDependOrderToInformation(DependOrder, NewDepend);
					ReleaseElementFunction(EmptyElement, EInfo.Depend);
					EInfo.Depend &= NewDepend;
					Element KernelFolder;
					{
						Element Str;
						NewStringFunction(EmptyElement, Str);
						GetStringElement(Str) = "..\\..\\KRS\\KRS_Base\\";
						StringToStreamFunction(Str, KernelFolder);
						ReleaseStringFunction(EmptyElement, Str);
					}
					CoreKRSWriteEntryInfo(Domain, KernelFolder, EntrySuperIndex,
						EInfo, CoreKRSEntryName(Domain, EntrySuperIndex));
					CoreKRSEntryInfoRelease(EInfo);
					ReleaseElementFunction(EmptyElement, KernelFolder);
					ReleaseElementFunction(EmptyElement, StartInfoSI);
					ZeroElementFunction(EmptyElement, StartInfoObject);
					ReleaseElementFunction(EmptyElement, DependInstanceSI);
					ReleaseElementFunction(EmptyElement, UIntElement);
					return;
				}
			}

			CoreKRSReadObject(Domain, EntrySuperIndex, EntryObject);

			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset +
				IntentionalitySuperIndex::CoreKRSDExecuteInformation;
			UIntToSuperIndexFunction(UIntElement, QualityElement);
			bool HasStart = CoreKRSReadSlotInstance(QualityElement, EntryObject, StartInfoSI);
			if (HasStart) {
				CoreKRSReadObject(Domain, StartInfoSI, StartInfoObject);
				bool Existed = CoreKRSEnsureDependInstance(Domain, StartInfoObject, DependInstanceSI);
				CoreKRSWriteDependInstance(Domain, DependInstanceSI, DependOrder);
			}
			ReleaseElementFunction(EmptyElement, QualityElement);
			ReleaseElementFunction(EmptyElement, StartInfoSI);
			ZeroElementFunction(EmptyElement, StartInfoObject);
			ReleaseElementFunction(EmptyElement, DependInstanceSI);
			ZeroElementFunction(EmptyElement, EntryObject);
		}

		// ===== 依赖库质性/质料符号表（遗留只读） =====
		// 旧格式对象文件中跨库槽位可能仍是本库符号占位 SI；符号表实例对象
		// 挂启动信息实例（质性=ISIOffset+CoreKRSQualitySymbolTable /
		// CoreKRSMaterialSymbolTable），序偶 = {符号占位SI → 序{依赖序索引,
		// 目标SI}}。新逻辑直接存真实超索引、不再建/写符号；以下两个读函数
		// 仅为解释遗留符号数据保留（kb.obj.materialtype 类型标注解码用）。

		// 读登记项挂接的符号表实例 SI（内核语境读取）：数据化项查 KRIR Aux
		// 附属实例链，遗留项走启动信息链实例槽。返回 false = 未挂接。
		static bool CoreKRSReadSymbolTableInstance(Element& Domain, Element& EntrySuperIndex,
			unsigned int TableOffset, Element& TableInstanceSI)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element QualityElement;
			Element StartInfoSI;
			Element StartInfoObject;
			Element EntryObject;
			bool Found = false;
			try {
				// 数据化记录：登记字典 StartupInfo 槽为 KRIR 时从 Aux 域取实例 SI。
				Element Canned;
				if (CoreKRSReadEntryStartupRecord(Domain, EntrySuperIndex, Canned)) {
					CoreKRSEntryInfo EInfo;
					CoreKRSEntryInfoInit(EInfo);
					CoreKRSParseEntryRecord(Canned.KeySpace, Canned.Size, EInfo);
					if (!NullElementSetTest(EInfo.Aux, NullElementSet)) {
						const char* AP = EInfo.Aux.KeySpace;
						unsigned int AS = EInfo.Aux.Size;
						if (AS >= 4) {
							unsigned int AN = *(unsigned int*)AP;
							unsigned int AO = 4;
							for (unsigned int midI = 0; midI < AN && AO + 8 <= AS; midI++) {
								unsigned int AQ = *(unsigned int*)(AP + AO);
								unsigned int AL = *(unsigned int*)(AP + AO + 4);
								AO += 8;
								if (AO + AL > AS) break;
								if (AQ == IntentionalitySuperIndex::ISIOffset + TableOffset) {
									Element U2;
									NewUIntElementFunction(EmptyElement, U2);
									GetUIntElement(U2) = AL;
									ResizeElementFunction(U2, TableInstanceSI);
									ReleaseElementFunction(EmptyElement, U2);
									memcpy_s(TableInstanceSI.KeySpace, AL, AP + AO, AL);
									Found = true;
								}
								AO += AL;
							}
						}
					}
					CoreKRSEntryInfoRelease(EInfo);
					ReleaseElementFunction(EmptyElement, Canned);
					ReleaseElementFunction(EmptyElement, QualityElement);
					ZeroElementFunction(EmptyElement, EntryObject);
					ReleaseElementFunction(EmptyElement, StartInfoSI);
					ReleaseElementFunction(EmptyElement, UIntElement);
					return Found;
				}
				if (!NullElementSetTest(Canned, NullElementSet)) {
					ReleaseElementFunction(EmptyElement, Canned);
				}

				CoreKRSReadObject(Domain, EntrySuperIndex, EntryObject);

				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset +
					IntentionalitySuperIndex::CoreKRSDExecuteInformation;
				UIntToSuperIndexFunction(UIntElement, QualityElement);
				if (CoreKRSReadSlotInstance(QualityElement, EntryObject, StartInfoSI)) {
					CoreKRSReadObject(Domain, StartInfoSI, StartInfoObject);
					ReleaseElementFunction(EmptyElement, QualityElement);
					GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + TableOffset;
					UIntToSuperIndexFunction(UIntElement, QualityElement);
					Found = CoreKRSReadSlotInstance(QualityElement, StartInfoObject, TableInstanceSI);
					ZeroElementFunction(EmptyElement, StartInfoObject);
				}
			}
			catch (Element&) {
			}
			ReleaseElementFunction(EmptyElement, QualityElement);
			ReleaseElementFunction(EmptyElement, StartInfoSI);
			ZeroElementFunction(EmptyElement, StartInfoObject);
			ZeroElementFunction(EmptyElement, EntryObject);
			return Found;
		}

		// 在本库语境中读符号表实例对象；读不到（未挂载/空洞）输出空元素。
		static void CoreKRSReadSymbolTableObject(Element& Domain, Element& ContextSI,
			Element& TableInstanceSI, Element& TableObject)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);

			GetEleOrder(ParaOrder, 0) |= ContextSI;
			GetEleOrder(ParaOrder, 1) |= TableInstanceSI;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			try {
				ReadElementEnvironmentSearcherFunction(ParaOrder, TableObject);
			}
			catch (Element&) {
			}
			ReleaseElementFunction(EmptyElement, ParaOrder);
		}


		// 逐登记项按语境槽 SI：先 SystemLogout 按 ISID 逐对象清空（取回对象本体释放
		// + 注销注册项），再 LogoutSubEESEES 把子检索器从总 EES 摘除、
		// ReleaseSuperIndexSubEES 销毁，最后移出并释放语境槽内容。
		// 内核语境（Environment::CoreKRSSuperIndex）跳过——属系统资源不可注销。
		// 清理前先把各登记项的运行时依赖序持久化（跨库质性引用经
		// CoreKRSQualitySelectCMD 只进内存，统一在此固化进依赖实例）。
		static void CoreKRSUnmountAllDictionaries(Element& Domain, Element& Dictionaries)
		{
			using namespace CoreKRSDictionaries_Struct;
			using namespace IntentionalitySuperIndexDictionaries_Struct;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);
			Element BoolElement;
			NewBoolElementFunction(EmptyElement, BoolElement);

			unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(
				Dictionaries, CoreKRSD_Parameter), CoreKRSD_End));
			unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(
				Dictionaries, CoreKRSD_Parameter), CoreKRSD_PageSize));
			unsigned int midI;

			for (midI = 0; midI < End; midI++) {
				Element& Entry = GetEleOrder(GetEleOrder(GetEleOrder(Dictionaries, CoreKRSD_Order),
					midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex);

				// 依赖声明持久化：仅对内核种子登记项执行，外部 kb_catalog.json 条目不写回内核库。
				if (CoreKRSSeedContainsSI(Entry)) {
					Element DependOrderView;
					GetEleOrder(ParaPair, 0) |= Entry;
					GetEleOrder(ParaPair, 1) |= Dictionaries;
					ReadCoreKRSDictionariesDependFunction(ParaPair, DependOrderView);
					if (!NullElementSetTest(DependOrderView, NullElementSet) &&
						GetEleOrderSize(DependOrderView) != 0) {
						try {
							CoreKRSPersistDependOrder(Domain, Entry, DependOrderView);
						}
						catch (Element&) {
						}
					}
					ZeroElementFunction(EmptyElement, DependOrderView);
				}

				Element ContextSI;
				GetEleOrder(ParaPair, 0) |= Entry;
				GetEleOrder(ParaPair, 1) |= Dictionaries;
				ReadCoreKRSDictionariesContextFunction(ParaPair, ContextSI);
				if (NullElementSetTest(ContextSI, NullElementSet)) {
					continue;
				}

				// 内核语境跳过（语境槽内容保留）。
				GetEleOrder(ParaPair, 0) |= ContextSI;
				GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
				ElementEqualFunction(ParaPair, BoolElement);
				if (GetBoolElement(BoolElement)) {
					ZeroElementFunction(EmptyElement, ContextSI);
					continue;
				}

				// 按字典提供的索引（ISID）逐对象清空子检索器；
				// 部分失败也继续注销——残留项随检索器结构一并销毁。
				Element ISID;
				NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID);
				Element FolderAddress;
				try {
					if (CoreKRSResolveKRSFile(Domain, Entry, ISID, FolderAddress) &&
						GetEleOrderSize(GetEleOrder(ISID, ISID_Order)) >= 3) {
						GetEleOrder(ParaOrder, 0) |= ContextSI;
						GetEleOrder(ParaOrder, 1) |= ISID;
						SystemLogoutIntentionalitySuperIndexDictionariesFunction(ParaOrder,
							GetEleOrder(Domain, Environment::EES));
					}
				}
				catch (Element&) {
				}
				ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID);
				if (!NullElementSetTest(FolderAddress, NullElementSet)) {
					ReleaseElementFunction(EmptyElement, FolderAddress);
				}

				// 注销子检索器：{语境SI, EES} → 摘出的子检索器元素 → 结构化释放。
				Element SubEES;
				GetEleOrder(ParaPair, 0) |= ContextSI;
				GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, Environment::EES);
				try {
					LogoutSubEESEESFunction(ParaPair, SubEES);
				}
				catch (Element&) {
				}
				if (!NullElementSetTest(SubEES, NullElementSet)) {
					ReleaseSuperIndexSubEESFunction(EmptyElement, SubEES);
				}
				LogoutKRSMergedFileDictionariesFunction(ContextSI, EmptyElement);
				ZeroElementFunction(EmptyElement, ContextSI);

				// 移出并释放语境槽内容（槽复位空位）。
				Element OldContext;
				GetEleOrder(ParaPair, 0) |= Entry;
				GetEleOrder(ParaPair, 1) |= Dictionaries;
				GetCoreKRSDictionariesContextFunction(ParaPair, OldContext);
				if (!NullElementSetTest(OldContext, NullElementSet)) {
					ReleaseElementFunction(EmptyElement, OldContext);
				}
			}
		}

		// 读/改写 8Bit 系统子检索器引用槽：Domain={SI0占位, Quote码, EES}→Read/Get；
		// Put 用 Domain={SI0, Quote码, 元素}（值转移）。SI0 恒为超索引 0。
		static void CoreKRSRead8BitQuote(Element& Domain, unsigned int QuoteCode, Element& Value)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);
			Element _8BitElement;
			New8BitElementFunction(EmptyElement, _8BitElement);
			Get8BitElement(_8BitElement) = QuoteCode;
			Element ZeroSI;
			GetUIntElement(UIntElement) = 0;
			UIntToSuperIndexFunction(UIntElement, ZeroSI);
			GetEleOrder(ParaOrder, 0) |= ZeroSI;
			GetEleOrder(ParaOrder, 1) |= _8BitElement;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			ReadElementEnvironmentSearcherFunction(ParaOrder, Value);
		}

		static void CoreKRSGet8BitQuote(Element& Domain, unsigned int QuoteCode, Element& Value)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);
			Element _8BitElement;
			New8BitElementFunction(EmptyElement, _8BitElement);
			Get8BitElement(_8BitElement) = QuoteCode;
			Element ZeroSI;
			GetUIntElement(UIntElement) = 0;
			UIntToSuperIndexFunction(UIntElement, ZeroSI);
			GetEleOrder(ParaOrder, 0) |= ZeroSI;
			GetEleOrder(ParaOrder, 1) |= _8BitElement;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			GetElementEnvironmentSearcherFunction(ParaOrder, Value);
		}

		static void CoreKRSPut8BitQuote(Element& Domain, unsigned int QuoteCode, Element& Value)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);
			Element _8BitElement;
			New8BitElementFunction(EmptyElement, _8BitElement);
			Get8BitElement(_8BitElement) = QuoteCode;
			Element ZeroSI;
			GetUIntElement(UIntElement) = 0;
			UIntToSuperIndexFunction(UIntElement, ZeroSI);
			GetEleOrder(ParaOrder, 0) |= ZeroSI;
			GetEleOrder(ParaOrder, 1) |= _8BitElement;
			GetEleOrder(ParaOrder, 2) &= Value;
			PutElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Domain, Environment::EES));
		}
	}

	// ===== 标准启动流程 API =====

	// 定位启动解决方案意向性对象。Domain = Environment。
	// Range 得启动解决方案超索引（独立副本，调用方释放）；
	// 未配置（无内核登记项/无基础信息实例/无 CoreKRSStartupSolution 槽）→ Range 为空。
	// 定位链：内核登记项（语境槽 = 内核语境超索引）→ BaseInformation 槽
	// → 基础信息实例对象 → 质性 ISIOffset+CoreKRSStartupSolution → 质料 = 解决方案超索引。
	// 内核登记项的启动信息链不可解析，EnsureKRSContext 不为它装填基础信息槽，
	// 故槽空时此函数先用内核 ISID 对象重建 ISID 并触发一次 CoreKRSScanBaseInformation。
	bool CoreKRSReadStartupSolutionFunction(Element& Domain, Element& Range)
	{
		using namespace CoreKRSDictionaries_Struct;
		using namespace IntentionalitySuperIndex;

		ZeroElementFunction(EmptyElement, Range);

		Element& Dictionaries = GetEleOrder(Domain, Environment::CoreKRSDictionaries);
		if (NullElementSetTest(Dictionaries, NullElementSet)) {
			return true;
		}

		Element& CoreContext = GetEleOrder(Domain, Environment::CoreKRSSuperIndex);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		// 找内核登记项：语境槽等于内核语境超索引（链不可解析的登记项
		// 在 RecordDictionariesContext 中被记为内核语境，其余登记项语境为空或私有）。
		Element KernelEntrySI;
		unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Dictionaries, CoreKRSD_Parameter), CoreKRSD_End));
		unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Dictionaries, CoreKRSD_Parameter), CoreKRSD_PageSize));
		for (unsigned int midI = 0; midI < End; midI++) {
			Element& ContextSlot = GetEleOrder(GetEleOrder(GetEleOrder(Dictionaries, CoreKRSD_Order),
				midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_Context);
			if (NullElementSetTest(ContextSlot, NullElementSet)) {
				continue;
			}
			GetEleOrder(ParaPair, 0) |= ContextSlot;
			GetEleOrder(ParaPair, 1) |= CoreContext;
			ElementEqualFunction(ParaPair, BoolElement);
			if (GetBoolElement(BoolElement)) {
				CopyElementFunction(GetEleOrder(GetEleOrder(GetEleOrder(Dictionaries, CoreKRSD_Order),
					midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex),
					KernelEntrySI);
				break;
			}
		}

		if (NullElementSetTest(KernelEntrySI, NullElementSet)) {
			ReleaseElementFunction(EmptyElement, BoolElement);
			ReleaseElementFunction(EmptyElement, UIntElement);
			ReleaseElementFunction(EmptyElement, ParaPair);
			return true;
		}

		// 读内核登记项基础信息槽；空则用内核 ISID 对象重建 ISID 并扫描装填。
		Element BaseInfoSI;
		GetEleOrder(ParaPair, 0) |= KernelEntrySI;
		GetEleOrder(ParaPair, 1) |= Dictionaries;
		ReadCoreKRSDictionariesBaseInformationFunction(ParaPair, BaseInfoSI);

		if (NullElementSetTest(BaseInfoSI, NullElementSet)) {
			ZeroElementFunction(EmptyElement, BaseInfoSI);
			Element KernelISID;
			{
				Element ISIDSuperIndex;
				GetUIntElement(UIntElement) = ISIOffset + SIIDI;
				UIntToSuperIndexFunction(UIntElement, ISIDSuperIndex);
				Element ISIDObject;
				try {
					CoreKRSReadObject(Domain, ISIDSuperIndex, ISIDObject);
				}
				catch (Element&) {
				}
				ReleaseElementFunction(EmptyElement, ISIDSuperIndex);
				if (!NullElementSetTest(ISIDObject, NullElementSet)) {
					Element CannedDataQuality;
					GetUIntElement(UIntElement) = ISIOffset + CannedData;
					UIntToSuperIndexFunction(UIntElement, CannedDataQuality);
					Element ISIDInformation;
					if (CoreKRSReadSlotInstance(CannedDataQuality, ISIDObject, ISIDInformation)) {
						NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, KernelISID);
						InformationToIntentionalitySuperIndexDictionariesFunction(ISIDInformation, KernelISID);
						ReleaseElementFunction(EmptyElement, ISIDInformation);
					}
					ReleaseElementFunction(EmptyElement, CannedDataQuality);
					ZeroElementFunction(EmptyElement, ISIDObject);
				}
			}
			if (!NullElementSetTest(KernelISID, NullElementSet)) {
				CoreKRSScanBaseInformation(Domain, KernelEntrySI, CoreContext,
					KernelISID, Dictionaries, ISIOffset);
				ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, KernelISID);
			}
			GetEleOrder(ParaPair, 0) |= KernelEntrySI;
			GetEleOrder(ParaPair, 1) |= Dictionaries;
			ReadCoreKRSDictionariesBaseInformationFunction(ParaPair, BaseInfoSI);
		}

		if (!NullElementSetTest(BaseInfoSI, NullElementSet)) {
			Element BaseInfoObject;
			try {
				CoreKRSReadObject(Domain, BaseInfoSI, BaseInfoObject);
			}
			catch (Element&) {
			}
			if (!NullElementSetTest(BaseInfoObject, NullElementSet)) {
				Element StartupQuality;
				GetUIntElement(UIntElement) = ISIOffset + CoreKRSStartupSolution;
				UIntToSuperIndexFunction(UIntElement, StartupQuality);
				CoreKRSReadSlotInstance(StartupQuality, BaseInfoObject, Range);
				ReleaseElementFunction(EmptyElement, StartupQuality);
				ZeroElementFunction(EmptyElement, BaseInfoObject);
			}
			ZeroElementFunction(EmptyElement, BaseInfoSI);
		}

		ReleaseElementFunction(EmptyElement, KernelEntrySI);
		ReleaseElementFunction(EmptyElement, BoolElement);
		ReleaseElementFunction(EmptyElement, UIntElement);
		ReleaseElementFunction(EmptyElement, ParaPair);
		return true;
	}

	Map CoreKRSReadStartupSolution(&ElementOrderSet, &NullElementSet, CoreKRSReadStartupSolutionFunction);

	// 标准启动流程的卸载阶段：逐登记项持久化运行时依赖序并卸载各知识库语境
	// （内核语境跳过）。Domain = Environment；字典未装载时为空转。
	bool CoreKRSUnloadDictionariesFunction(Element& Domain, Element& Range)
	{
		Element& Dictionaries = GetEleOrder(Domain, Environment::CoreKRSDictionaries);
		if (NullElementSetTest(Dictionaries, NullElementSet)) {
			return true;
		}
		CoreKRSUnmountAllDictionaries(Domain, Dictionaries);
		return true;
	}

	Map CoreKRSUnloadDictionaries(&ElementOrderSet, &NullElementSet, CoreKRSUnloadDictionariesFunction);

	// ===== 非交互式内核知识库登记/注销（服务宿主链路用） =====
	// 前端请求经服务交换层由后端捕获处理后可直接完成
	// 「指定地址新建知识库 → 初始化 → 登记入内核知识库（含运行时挂载与落盘）」
	// 与「解除登记不再加载（含运行时卸载与落盘）」全链路。
	// 实现不依赖内核意向性分配器（服务语境下不可用），而是按既有的
	// 离线登记链布局直接写 KRS_Base 链对象文件、扩展 ISID/页末区间、
	// 追加字典登记项，并把对象注入内核语境使运行时路径立即可达。

	namespace {
		// 把字节串写入宿主对象 Quality 槽（质料=NUL 结尾流）。
		static void CoreKRSPutSlotStream(Element& QualitySuperIndex, Element& HostObject,
			const std::string& Data)
		{
			Element Index;
			CoreKRSEnsureSlot(QualitySuperIndex, HostObject, Index);

			Element Str;
			NewStringFunction(EmptyElement, Str);
			GetStringElement(Str) = Data;
			Element StreamEle;
			StringToStreamFunction(Str, StreamEle);
			ReleaseStringFunction(EmptyElement, Str);

			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			GetEleOrder(ParaPair, 0) |= Index;
			GetEleOrder(ParaPair, 1) &= StreamEle;
			PutIntentionalityObjectFunction(ParaPair, HostObject);

			ReleaseElementFunction(EmptyElement, ParaPair);
			ReleaseElementFunction(EmptyElement, Index);
		}

		// 把超索引值写入宿主对象 Quality 槽（质料=SI 元素）。
		static void CoreKRSPutSlotSI(Element& QualitySuperIndex, unsigned int SIUInt,
			Element& HostObject)
		{
			Element Index;
			CoreKRSEnsureSlot(QualitySuperIndex, HostObject, Index);
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			GetUIntElement(UIntElement) = SIUInt;
			Element SIE;
			UIntToSuperIndexFunction(UIntElement, SIE);

			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			GetEleOrder(ParaPair, 0) |= Index;
			GetEleOrder(ParaPair, 1) &= SIE;
			PutIntentionalityObjectFunction(ParaPair, HostObject);

			ReleaseElementFunction(EmptyElement, ParaPair);
			ReleaseElementFunction(EmptyElement, SIE);
			ReleaseElementFunction(EmptyElement, UIntElement);
			ReleaseElementFunction(EmptyElement, Index);
		}

		// 对象写文件：<文件夹>\<SI>.txt（Folder 为流元素）。
		static bool CoreKRSWriteObjectToFolder(Element& Folder, unsigned int SIUInt,
			Element& Object)
		{
			Element FS;
			if (!CoreKRSOpenBaseFile(Folder, SIUInt, FS)) return false;
			FstreamWriteIntentionalityObjectFunction(Object, FS);
			CloseFstreamFunction(EmptyElement, FS);
			ReleaseFstreamFunction(EmptyElement, FS);
			return true;
		}

		// 对象注入内核语境：{CoreCtx, SI} 登录键 → {CoreCtx, SI, Obj} 放值（值转交）。
		static void CoreKRSContextPutObject(Element& Domain, Element& ObjectSI, Element& Object)
		{
			Element ParaOrder;
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, UIntElement);

			GetEleOrder(ParaOrder, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
			GetEleOrder(ParaOrder, 1) |= ObjectSI;
			LoginElementEnvironmentSearcherFunction(ParaOrder,
				GetEleOrder(Domain, Environment::EES));
			GetEleOrder(ParaOrder, 2) &= Object;
			PutElementEnvironmentSearcherFunction(ParaOrder,
				GetEleOrder(Domain, Environment::EES));
			ReleaseElementFunction(EmptyElement, ParaOrder);
		}

		// 读取内核对象 CannedData 末元素超索引（ISID 65539 → 已分配 SI 顶）。
		static bool CoreKRSBaseTopSI(Element& Domain, unsigned int ObjUInt, unsigned int& TopUInt)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			GetUIntElement(UIntElement) = ObjUInt;
			Element ObjSI;
			UIntToSuperIndexFunction(UIntElement, ObjSI);

			Element Object;
			CoreKRSReadObject(Domain, ObjSI, Object);
			ReleaseElementFunction(EmptyElement, ObjSI);

			Element Quality;
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset +
				IntentionalitySuperIndex::CannedData;
			UIntToSuperIndexFunction(UIntElement, Quality);
			Element Mat;
			bool Ok = CoreKRSReadSlotInstance(Quality, Object, Mat);
			ReleaseElementFunction(EmptyElement, Quality);
			ZeroElementFunction(EmptyElement, Object);
			if (!Ok || Mat.KeySpace == nullptr) {
				ReleaseElementFunction(EmptyElement, UIntElement);
				return false;
			}

			// [u32 count][{u32 size}{SI bytes}*N] → 末元素 SI → UInt。
			char* Cur = Mat.KeySpace + sizeof(unsigned int);
			char* LastElem = Cur;
			while (Cur + sizeof(unsigned int) <= Mat.KeySpace + Mat.Size) {
				LastElem = Cur;
				Cur += sizeof(unsigned int) + *(unsigned int*)Cur;
			}
			if (LastElem == Mat.KeySpace + sizeof(unsigned int)) {
				ReleaseElementFunction(EmptyElement, Mat);
				ReleaseElementFunction(EmptyElement, UIntElement);
				return false;
			}
			Element LastSI;
			LastSI.Size = *(unsigned int*)LastElem;
			LastSI.KeySpace = LastElem + sizeof(unsigned int);
			SuperIndexToUIntFunction(LastSI, UIntElement);
			TopUInt = GetUIntElement(UIntElement);
			ZeroElementFunction(EmptyElement, LastSI);
			ReleaseElementFunction(EmptyElement, Mat);
			return true;
		}

		// 内核对象 CannedData 末元素 SI 改写（65539 ISID/65537 页末区间扩展），
		// 内存对象与文件同步更新。
		static bool CoreKRSExtendBaseObjectEnd(Element& Domain, Element& KernelFolder,
			unsigned int ObjUInt, unsigned int NewEndUInt)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			GetUIntElement(UIntElement) = ObjUInt;
			Element ObjSI;
			UIntToSuperIndexFunction(UIntElement, ObjSI);
			Element Object;
			CoreKRSReadObject(Domain, ObjSI, Object);
			ReleaseElementFunction(EmptyElement, ObjSI);

			Element Quality;
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset +
				IntentionalitySuperIndex::CannedData;
			UIntToSuperIndexFunction(UIntElement, Quality);

			Element Index;
			CoreKRSEnsureSlot(Quality, Object, Index);
			ReleaseElementFunction(EmptyElement, Quality);

			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			Element OldMat;
			GetEleOrder(ParaPair, 0) |= Index;
			GetEleOrder(ParaPair, 1) |= Object;
			GetIntentionalityObjectFunction(ParaPair, OldMat);

			bool Ok = false;
			if (!NullElementSetTest(OldMat, NullElementSet)) {
				// 重排：保留末元素之外的全部元素，末元素 SI 改为 NewEnd。
				Element NewEndSI;
				GetUIntElement(UIntElement) = NewEndUInt;
				UIntToSuperIndexFunction(UIntElement, NewEndSI);

				char* Cur = OldMat.KeySpace + sizeof(unsigned int);
				char* LastElem = Cur;
				while (Cur + sizeof(unsigned int) <= OldMat.KeySpace + OldMat.Size) {
					LastElem = Cur;
					Cur += sizeof(unsigned int) + *(unsigned int*)Cur;
				}
				if (LastElem != OldMat.KeySpace + sizeof(unsigned int)) {
					unsigned int HeadLen =
						(unsigned int)(LastElem - (OldMat.KeySpace + sizeof(unsigned int)));
					GetUIntElement(UIntElement) =
						sizeof(unsigned int) + HeadLen + sizeof(unsigned int) + NewEndSI.Size;
					Element NewMat;
					ResizeElementFunction(UIntElement, NewMat);
					memcpy_s(NewMat.KeySpace, sizeof(unsigned int),
						OldMat.KeySpace, sizeof(unsigned int));
					memcpy_s(NewMat.KeySpace + sizeof(unsigned int), HeadLen,
						OldMat.KeySpace + sizeof(unsigned int), HeadLen);
					char* Tail = NewMat.KeySpace + sizeof(unsigned int) + HeadLen;
					*(unsigned int*)Tail = NewEndSI.Size;
					memcpy_s(Tail + sizeof(unsigned int), NewEndSI.Size,
						NewEndSI.KeySpace, NewEndSI.Size);

					GetEleOrder(ParaPair, 0) |= Index;
					GetEleOrder(ParaPair, 1) &= NewMat;
					PutIntentionalityObjectFunction(ParaPair, Object);
					Ok = CoreKRSWriteObjectToFolder(KernelFolder, ObjUInt, Object);
				}
				ReleaseElementFunction(EmptyElement, NewEndSI);
			}
			ReleaseElementFunction(EmptyElement, OldMat);
			ZeroElementFunction(EmptyElement, Object);
			ReleaseElementFunction(EmptyElement, ParaPair);
			ReleaseElementFunction(EmptyElement, Index);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return Ok;
		}

		// ===== 服务态依赖实例确保/依赖序持久化 =====
		// 交互版 CoreKRSEnsureDependInstance 的新建分支经
		// IntentionalityCMDRecursionLogin（Quote_IntentionalityAllotor 加权筛页），
		// 服务态 daemon 下该分配路径不可用（挂起）；改用内核 ISID 顶+1 分配，
		// 显式写盘+注入内核语境。仅在服务宿主链路调用。
		static bool CoreKRSEnsureDependInstanceSvc(Element& Domain, Element& KernelFolder,
			Element& StartInfoObject, Element& InstanceSuperIndex)
		{
			using namespace IntentionalitySuperIndex;
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element QualityElement;
			GetUIntElement(UIntElement) = ISIOffset + CoreKRSDependInformation;
			UIntToSuperIndexFunction(UIntElement, QualityElement);
			if (CoreKRSReadSlotInstance(QualityElement, StartInfoObject, InstanceSuperIndex)) {
				ReleaseElementFunction(EmptyElement, QualityElement);
				ReleaseElementFunction(EmptyElement, UIntElement);
				return true;
			}

			unsigned int Top = 0;
			if (!CoreKRSBaseTopSI(Domain, ISIOffset + SIIDI, Top)) {
				ReleaseElementFunction(EmptyElement, QualityElement);
				ReleaseElementFunction(EmptyElement, UIntElement);
				return false;
			}
			unsigned int NewU = Top + 1;
			GetUIntElement(UIntElement) = NewU;
			UIntToSuperIndexFunction(UIntElement, InstanceSuperIndex);

			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			Element DependOrder0;
			GetUIntElement(UIntElement) = 0;
			UIntNewElementOrderFunction(UIntElement, DependOrder0);
			Element Info;
			CoreKRSDependOrderToInformation(DependOrder0, Info);
			ReleaseElementFunction(EmptyElement, DependOrder0);
			{
				Element Q, Idx;
				GetUIntElement(UIntElement) = ISIOffset + CannedData;
				UIntToSuperIndexFunction(UIntElement, Q);
				CoreKRSEnsureSlot(Q, Obj, Idx);
				Element PP;
				NewOrderedPairFunction(EmptyElement, PP);
				GetEleOrder(PP, 0) |= Idx;
				GetEleOrder(PP, 1) &= Info;
				PutIntentionalityObjectFunction(PP, Obj);
				ReleaseElementFunction(EmptyElement, PP);
				ReleaseElementFunction(EmptyElement, Idx);
				ReleaseElementFunction(EmptyElement, Q);
			}

			CoreKRSPutSlotInstance(Domain, QualityElement, InstanceSuperIndex, StartInfoObject);
			CoreKRSExtendBaseObjectEnd(Domain, KernelFolder, ISIOffset + SIIDI, NewU);
			CoreKRSExtendBaseObjectEnd(Domain, KernelFolder, ISIOffset + One_SuperIndex, NewU);
			CoreKRSWriteObjectToFolder(KernelFolder, NewU, Obj);
			CoreKRSContextPutObject(Domain, InstanceSuperIndex, Obj);
			ReleaseElementFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, QualityElement);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return false;
		}

		// 服务态依赖序持久化：启动信息→依赖实例（缺失则服务态分配新建）→
		// CannedData 重写；启动信息/依赖实例对象显式写回内核目录。
		static void CoreKRSPersistDependOrderSvc(Element& Domain, Element& KernelFolder,
			Element& EntrySuperIndex, Element& DependOrder)
		{
			using namespace IntentionalitySuperIndex;
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element QualityElement, StartInfoSI, StartInfoObject, DependInstanceSI, EntryObject;

			// 数据化登记项：依赖序重写进登记字典 StartupInfo 记录。
			{
				Element RecProbe;
				if (CoreKRSReadEntryStartupRecord(Domain, EntrySuperIndex, RecProbe)) {
					ReleaseElementFunction(EmptyElement, RecProbe);
					CoreKRSEntryInfo EInfo;
					CoreKRSEntryInfoInit(EInfo);
					CoreKRSReadEntryInfo(Domain, EntrySuperIndex, EInfo);
					Element NewDepend;
					CoreKRSDependOrderToInformation(DependOrder, NewDepend);
					ReleaseElementFunction(EmptyElement, EInfo.Depend);
					EInfo.Depend &= NewDepend;
					CoreKRSWriteEntryInfo(Domain, KernelFolder, EntrySuperIndex,
						EInfo, CoreKRSEntryName(Domain, EntrySuperIndex));
					CoreKRSEntryInfoRelease(EInfo);
					ReleaseElementFunction(EmptyElement, StartInfoSI);
					ZeroElementFunction(EmptyElement, StartInfoObject);
					ReleaseElementFunction(EmptyElement, DependInstanceSI);
					ReleaseElementFunction(EmptyElement, UIntElement);
					return;
				}
			}

			CoreKRSReadObject(Domain, EntrySuperIndex, EntryObject);

			GetUIntElement(UIntElement) = ISIOffset + CoreKRSDExecuteInformation;
			UIntToSuperIndexFunction(UIntElement, QualityElement);
			if (CoreKRSReadSlotInstance(QualityElement, EntryObject, StartInfoSI)) {
				CoreKRSReadObject(Domain, StartInfoSI, StartInfoObject);
				CoreKRSEnsureDependInstanceSvc(Domain, KernelFolder, StartInfoObject, DependInstanceSI);
				CoreKRSWriteDependInstance(Domain, DependInstanceSI, DependOrder);
				Element U2;
				NewUIntElementFunction(EmptyElement, U2);
				SuperIndexToUIntFunction(StartInfoSI, U2);
				CoreKRSWriteObjectToFolder(KernelFolder, GetUIntElement(U2), StartInfoObject);
				if (!NullElementSetTest(DependInstanceSI, NullElementSet)) {
					Element InstObj;
					CoreKRSReadObject(Domain, DependInstanceSI, InstObj);
					SuperIndexToUIntFunction(DependInstanceSI, U2);
					CoreKRSWriteObjectToFolder(KernelFolder, GetUIntElement(U2), InstObj);
					ZeroElementFunction(EmptyElement, InstObj);
				}
				ReleaseElementFunction(EmptyElement, U2);
			}
			ReleaseElementFunction(EmptyElement, QualityElement);
			ReleaseElementFunction(EmptyElement, StartInfoSI);
			ZeroElementFunction(EmptyElement, StartInfoObject);
			ReleaseElementFunction(EmptyElement, DependInstanceSI);
			ZeroElementFunction(EmptyElement, EntryObject);
			ReleaseElementFunction(EmptyElement, UIntElement);
		}

		// 字典对象 65558 的 CannedData 槽重写为 CoreKRSDictionaries 序列化数据，
		// 内存对象与文件同步更新。
		static bool CoreKRSWriteDictionariesObject(Element& Domain, Element& KernelFolder)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset +
				IntentionalitySuperIndex::CoreKRSDictionaries;
			Element ObjSI;
			UIntToSuperIndexFunction(UIntElement, ObjSI);
			Element Object;
			CoreKRSReadObject(Domain, ObjSI, Object);
			ReleaseElementFunction(EmptyElement, ObjSI);
// 对象形态防线：非意向性对象（炸序/空对象）不参与槽位序列化，直接返回失败。
			// 只做槽序结构检查——IntentionalityObjectSetTest 的循环体在首项即 return，
			// 槽数!=2 的对象会被误判为非意向性对象（登记字典对象恒被拒于落盘之外）。
			if (Object.KeySpace == nullptr || Object.Size < sizeof(Element) ||
				Object.Size % sizeof(Element) != 0 ||
				GetEleOrder(Object, 0).KeySpace == nullptr ||
				GetEleOrder(Object, 0).Size % sizeof(Element) != 0) {
				fprintf(stderr, "[WDO] shape-bad ks=%p sz=%u\n",
					(void*)Object.KeySpace, Object.Size); fflush(stderr);
				ZeroElementFunction(EmptyElement, Object);
				ReleaseElementFunction(EmptyElement, UIntElement);
				return false;
			}

			Element Quality;
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset +
				IntentionalitySuperIndex::CannedData;
			UIntToSuperIndexFunction(UIntElement, Quality);
			Element Index;
			CoreKRSEnsureSlot(Quality, Object, Index);
			ReleaseElementFunction(EmptyElement, Quality);

			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			Element OldMat;
			GetEleOrder(ParaPair, 0) |= Index;
			GetEleOrder(ParaPair, 1) |= Object;
			GetIntentionalityObjectFunction(ParaPair, OldMat);
			ReleaseElementFunction(EmptyElement, OldMat);

			Element Information;
			CoreKRSSeedDictionariesToData(
				GetEleOrder(Domain, Environment::CoreKRSDictionaries), Information);
			GetEleOrder(ParaPair, 0) |= Index;
			GetEleOrder(ParaPair, 1) &= Information;
			PutIntentionalityObjectFunction(ParaPair, Object);

			bool Ok = CoreKRSWriteObjectToFolder(KernelFolder,
				IntentionalitySuperIndex::ISIOffset +
				IntentionalitySuperIndex::CoreKRSDictionaries, Object);
			fprintf(stderr, "[WDO] ok=%d sz=%u\n", Ok ? 1 : 0, Object.Size); fflush(stderr);

			ZeroElementFunction(EmptyElement, Object);
			ReleaseElementFunction(EmptyElement, ParaPair);
			ReleaseElementFunction(EmptyElement, Index);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return Ok;
		}
	}

	// 非交互式内核登记：等价 LoginCoreKRSDictionariesCMD 的 New 分支（免 std::cin、
	// 不走内核意向性分配器）。Domain = Environment；
	// Range = {登记名流(GBK), 文件夹地址流, 相对地址流, Dll地址流, 回填UInt}；
	// 完成：按 ISID 顶分配链 SI → 写入口/启动信息/文件夹/相对地址对象文件并注入
	// 内核语境 → 扩 ISID/页末区间 → 字典/管理器登记+字典落盘 → 依赖优先挂载语境
	// → 语境记录刷新。Range[4] 回填登记项超索引的 UInt。
	// 挂载链路指纹落盘：daemon 的 stderr 可能被宿主吞掉，svc_mount_trace.log
	// 与 svc_engine_crash.log 并列作为阶段定位依据。
	static void CoreKRSMountTrace(const char* Fmt, ...)
	{
		va_list Args;
		va_start(Args, Fmt);
		vfprintf(stderr, Fmt, Args);
		va_end(Args);
		fflush(stderr);
		FILE* F = nullptr;
		fopen_s(&F, "svc_mount_trace.log", "a");
		if (F) {
			va_list Args2;
			va_start(Args2, Fmt);
			vfprintf(F, Fmt, Args2);
			va_end(Args2);
			fclose(F);
		}
	}

	// 字典对象落盘 SEH 薄壳：悬空页元素导致的 AV 收敛为失败而非终止调用方。
	__declspec(noinline) static bool CoreKRSWriteDictionariesObjectSafe(Element& Domain, Element& KernelFolder)
	{
		__try {
			return CoreKRSWriteDictionariesObject(Domain, KernelFolder);
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			CoreKRSMountTrace("[MNT] write-av code=0x%08X\n", GetExceptionCode());
			fflush(stderr);
			return false;
		}
	}

	bool CoreKRSRegisterServiceFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndex;
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);

		Element& Dictionaries = GetEleOrder(Domain, Environment::CoreKRSDictionaries);
		Element& Manager = GetEleOrder(Domain, Environment::CoreKRSManager);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		auto SlotText = [&](unsigned int I) -> std::string {
			std::string S;
			if (GetEleOrderSize(Range) > I && GetEleOrder(Range, I).KeySpace != nullptr) {
				S.assign(GetEleOrder(Range, I).KeySpace,
					GetEleOrder(Range, I).Size > 0 ? GetEleOrder(Range, I).Size - 1 : 0);
			}
			return S;
		};
		std::string Name = SlotText(0);
		std::string Folder = SlotText(1);
		std::string Relative = SlotText(2);
		std::string DllAddr = SlotText(3);
		// 可选依赖槽 Range[5]：ElementOrder，逐槽为依赖库登记 SI 的 UInt 元素。
		Element DependsSrc;
		ZeroElementFunction(EmptyElement, DependsSrc);
		if (GetEleOrderSize(Range) > 5 && GetEleOrder(Range, 5).KeySpace != nullptr) {
			CopyElementFunction(GetEleOrder(Range, 5), DependsSrc);
		}

		// 内核库文件夹（相对运行目录）。
		Element KernelFolder;
		{
			Element Str;
			NewStringFunction(EmptyElement, Str);
			GetStringElement(Str) = "..\\..\\KRS\\KRS_Base\\";
			StringToStreamFunction(Str, KernelFolder);
			ReleaseStringFunction(EmptyElement, Str);
		}

		// 1) 经 ISID(65539) 末区间末 SI 定位登记项分配基址。
		unsigned int TopUInt = 0;
		if (!CoreKRSBaseTopSI(Domain, ISIOffset + SIIDI, TopUInt)) {
			ReleaseElementFunction(EmptyElement, KernelFolder);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return false;
		}
		const unsigned int EntrySI = TopUInt + 1;

		// 2) 数据化登记项：不产生任何意向性对象——启动信息（名/文件夹/
		//    相对地址/Dll）收进 KRIR 记录入登记字典 StartupInfo 槽。
		//    ISID/首页末元素扩展到登记 SI 仅为分配预留（防止后续内核对象
		//    分配撞号），登记信息全部在管理字典持久化数据中。
		CoreKRSExtendBaseObjectEnd(Domain, KernelFolder, ISIOffset + SIIDI, EntrySI);
		CoreKRSExtendBaseObjectEnd(Domain, KernelFolder, ISIOffset + One_SuperIndex, EntrySI);

		CoreKRSEntryInfo EInfo;
		CoreKRSEntryInfoInit(EInfo);
		EInfo.Compact = true;
		{
			Element S;
			NewStringFunction(EmptyElement, S);
			GetStringElement(S) = Folder;
			StringToStreamFunction(S, EInfo.Folder);
			ReleaseStringFunction(EmptyElement, S);
			NewStringFunction(EmptyElement, S);
			GetStringElement(S) = Relative;
			StringToStreamFunction(S, EInfo.Relative);
			ReleaseStringFunction(EmptyElement, S);
			if (!DllAddr.empty()) {
				NewStringFunction(EmptyElement, S);
				GetStringElement(S) = DllAddr;
				StringToStreamFunction(S, EInfo.Dll);
				ReleaseStringFunction(EmptyElement, S);
			}
			// 持久化依赖流：KRIR 0x06 字段（CoreKRSDependOrderToInformation 编码）。
			if (GetEleOrderSize(DependsSrc) > 0) {
				Element DepOrder;
				Element UDep2;
				NewUIntElementFunction(EmptyElement, UDep2);
				GetUIntElement(UDep2) = 0;
				UIntNewElementOrderFunction(UDep2, DepOrder);
				for (unsigned int DI = 0; DI < GetEleOrderSize(DependsSrc); DI++) {
					Element& Src = GetEleOrder(DependsSrc, DI);
					unsigned int DepU = 0;
					if (Src.KeySpace != nullptr && Src.Size == sizeof(unsigned int)) {
						DepU = *(unsigned int*)Src.KeySpace;
					}
					if (DepU == 0) continue;
					Element DepSelf;
					GetUIntElement(UDep2) = DepU;
					UIntToSuperIndexFunction(UDep2, DepSelf);
					PushElementOrderFunction(DepSelf, DepOrder);
					ReleaseElementFunction(EmptyElement, DepSelf);
				}
				ReleaseElementFunction(EmptyElement, UDep2);
				CoreKRSDependOrderToInformation(DepOrder, EInfo.Depend);
				ReleaseElementFunction(EmptyElement, DepOrder);
			}
		}

		// 3) 字典/管理器登记 → 记录入槽 → 65558 对象序列化重写（内存+文件）。
		Element EntrySIEle;
		GetUIntElement(UIntElement) = EntrySI;
		UIntToSuperIndexFunction(UIntElement, EntrySIEle);
		LoginCoreKRSDictionariesFunction(EntrySIEle, Dictionaries);
		LoginCoreKRSManagerFunction(EntrySIEle, Manager);
		// 依赖登录：DependOrder 槽（CoreKRSD_DependOrder）逐项登录依赖库登记超索引。
		for (unsigned int DI = 0; DI < GetEleOrderSize(DependsSrc); DI++) {
			Element& Src = GetEleOrder(DependsSrc, DI);
			unsigned int DepU = 0;
			if (Src.KeySpace != nullptr && Src.Size == sizeof(unsigned int)) {
				DepU = *(unsigned int*)Src.KeySpace;
			}
			if (DepU == 0) continue;
			Element DepSelf;
			GetUIntElement(UIntElement) = DepU;
			UIntToSuperIndexFunction(UIntElement, DepSelf);
			Element DepDomain;
			NewOrderedPairFunction(EmptyElement, DepDomain);
			GetEleOrder(DepDomain, 0) |= EntrySIEle;
			GetEleOrder(DepDomain, 1) |= DepSelf;
			try {
				LoginCoreKRSDependFunction(DepDomain, Dictionaries);
			}
			catch (Element&) {
			}
			ReleaseElementFunction(EmptyElement, DepDomain);
			ReleaseElementFunction(EmptyElement, DepSelf);
		}
		CoreKRSWriteEntryInfo(Domain, KernelFolder, EntrySIEle, EInfo, Name);
		CoreKRSEntryInfoRelease(EInfo);
		ReleaseElementFunction(EmptyElement, DependsSrc);

		// 5) 依赖优先挂载：新库无依赖项时仅自身建 SubEES 语境+目录映射+UMap 桥接。
		{
			Element VisitedOrder;
			CoreKRSEnsureKRSContextDependFirst(Domain, EntrySIEle,
				Dictionaries, VisitedOrder);
			for (unsigned int midI = 0; midI < GetEleOrderSize(VisitedOrder); midI++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(VisitedOrder, midI));
			}
			ReleaseElementFunction(EmptyElement, VisitedOrder);
		}

		// 6) 语境记录刷新：已挂载项记实际语境，未挂载者留空。
		CoreKRSRecordDictionariesContext(Domain, Dictionaries);
		CoreKRSWriteDictionariesObject(Domain, KernelFolder);

		// 7) 回填登记项超索引（UInt）。
		if (GetEleOrderSize(Range) >= 5 && GetEleOrder(Range, 4).KeySpace != nullptr) {
			SuperIndexToUIntFunction(EntrySIEle, GetEleOrder(Range, 4));
		}
		ReleaseElementFunction(EmptyElement, EntrySIEle);
		ReleaseElementFunction(EmptyElement, KernelFolder);
		ReleaseElementFunction(EmptyElement, UIntElement);
		return true;
	}

	// 非交互式内核注销：等价 LogoutCoreKRSDictionariesCMD（免 std::cin、
	// 不走内核意向性分配器）。Domain = Environment；
	// Range = {登记项超索引(UInt), 回填Bool}。完成：运行时语境卸载 →
	// 内核语境摘除入口链对象 → 字典/管理器摘除+字典落盘。库文件夹与
	// KRS_Base 链对象文件保留（孤儿对象不挂载即不可达）。
	// 语境确保服务：{entry UInt} → 建/取本库语境并回写字典条目语境槽
	// （mount 前置条件；手写登记链缺语境时用它补）。
	bool CoreKRSEnsureContextServiceFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndexDictionaries_Struct;
		unsigned int EntryU = GetEleOrderSize(Range) > 0 ?
			GetUIntElement(GetEleOrder(Range, 0)) : 0;
		if (EntryU == 0) return false;
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element EntrySuperIndex;
		GetUIntElement(UIntElement) = EntryU;
		UIntToSuperIndexFunction(UIntElement, EntrySuperIndex);
		Element& Dictionaries = GetEleOrder(Domain, Environment::CoreKRSDictionaries);
		Element ISID;
		NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID);
		unsigned int KRSOffset = 0;
		Element ContextSI;
		bool Ok = false;
		try {
			Ok = CoreKRSEnsureKRSContext(Domain, EntrySuperIndex, Dictionaries,
				ISID, KRSOffset, ContextSI);
		}
		catch (Element&) { Ok = false; }
		ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID);
		ZeroElementFunction(EmptyElement, ContextSI);
		ReleaseElementFunction(EmptyElement, EntrySuperIndex);
		ReleaseElementFunction(EmptyElement, UIntElement);
		return Ok;
	}

	bool CoreKRSUnregisterServiceFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndex;
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);

		Element& Dictionaries = GetEleOrder(Domain, Environment::CoreKRSDictionaries);
		Element& Manager = GetEleOrder(Domain, Environment::CoreKRSManager);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element EntrySuperIndex;
		UIntToSuperIndexFunction(GetEleOrder(Range, 0), EntrySuperIndex);

		Element KernelFolder;
		{
			Element Str;
			NewStringFunction(EmptyElement, Str);
			GetStringElement(Str) = "..\\..\\KRS\\KRS_Base\\";
			StringToStreamFunction(Str, KernelFolder);
			ReleaseStringFunction(EmptyElement, Str);
		}

		// 登记确认：未登记者直接返回（Range[1]=false）。
		Element Index;
		NewUIntElementFunction(EmptyElement, Index);
		GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
		GetEleOrder(ParaPair, 1) |= Manager;
		SelectCoreKRSManagerFunction(ParaPair, Index);
		if (GetUIntElement(Index) == UINT_MAX) {
			if (GetEleOrderSize(Range) >= 2 && GetEleOrder(Range, 1).KeySpace != nullptr) {
				GetBoolElement(GetEleOrder(Range, 1)) = false;
			}
			ReleaseElementFunction(EmptyElement, Index);
			ReleaseElementFunction(EmptyElement, KernelFolder);
			ReleaseElementFunction(EmptyElement, EntrySuperIndex);
			ReleaseElementFunction(EmptyElement, BoolElement);
			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, ParaPair);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return true;
		}
		ReleaseElementFunction(EmptyElement, Index);

		// 1) 语境槽摘除：只清字典中的挂载记录，不拆 SubEES——
		//    LogoutSubEESEES 会破坏 EES 子检索器序（后续语境写扫雷 AV），
		//    运行时语境留作孤儿（字典摘除后不可达，重启本就不加载）。
		{
			Element ContextSI;
			GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
			GetEleOrder(ParaPair, 1) |= Dictionaries;
			ReadCoreKRSDictionariesContextFunction(ParaPair, ContextSI);
			if (!NullElementSetTest(ContextSI, NullElementSet)) {
				Element OldContext;
				GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
				GetEleOrder(ParaPair, 1) |= Dictionaries;
				GetCoreKRSDictionariesContextFunction(ParaPair, OldContext);
				if (!NullElementSetTest(OldContext, NullElementSet)) {
					ReleaseElementFunction(EmptyElement, OldContext);
				}
			}
			ZeroElementFunction(EmptyElement, ContextSI);
		}

		// 2) 内核语境链对象保留（与 KRS_Base 文件孤儿一致——字典摘除后
		// 登记项即不可达；登出语境会破坏子检索器槽位布局，引发后续
		// Login/Put 扫描悬空，故不做）。
		if (false) {
			std::vector<Element> ChainSIs;
			Element EntryCopy;
			CopyElementFunction(EntrySuperIndex, EntryCopy);
			ChainSIs.push_back(EntryCopy);

			Element Quality;
			Element InstSI;
			Element Entry;
			CoreKRSReadObject(Domain, EntrySuperIndex, Entry);
			GetUIntElement(UIntElement) = ISIOffset + CoreKRSDExecuteInformation;
			UIntToSuperIndexFunction(UIntElement, Quality);
			if (CoreKRSReadSlotInstance(Quality, Entry, InstSI)) {
				Element StartInfo;
				CoreKRSReadObject(Domain, InstSI, StartInfo);
				ChainSIs.push_back(InstSI);

				const unsigned int SubQ[3] = { CoreKRSDllInformationType,
					CoreKRSFolderAddressType, CoreKRSRelativeAddressType };
				for (int Q = 0; Q < 3; Q++) {
					Element SubSI;
					ReleaseElementFunction(EmptyElement, Quality);
					GetUIntElement(UIntElement) = ISIOffset + SubQ[Q];
					UIntToSuperIndexFunction(UIntElement, Quality);
					if (CoreKRSReadSlotInstance(Quality, StartInfo, SubSI)) {
						ChainSIs.push_back(SubSI);
					}
				}
				ZeroElementFunction(EmptyElement, StartInfo);
			}
			ReleaseElementFunction(EmptyElement, Quality);
			ZeroElementFunction(EmptyElement, Entry);

			for (auto& SI : ChainSIs) {
				GetEleOrder(ParaPair, 0) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
				GetEleOrder(ParaPair, 1) |= SI;
				try {
					LogoutElementEnvironmentSearcherFunction(ParaPair,
						GetEleOrder(Domain, Environment::EES));
				}
				catch (Element&) {
				}
				ReleaseElementFunction(EmptyElement, SI);
			}
		}

		// 3) 字典/管理器摘除 → 65558 对象序列化重写（内存+文件）。
		LogoutCoreKRSDictionariesFunction(EntrySuperIndex, Dictionaries);
		LogoutCoreKRSManagerFunction(EntrySuperIndex, Manager);
		ReleaseElementFunction(EmptyElement, EntrySuperIndex);
		CoreKRSWriteDictionariesObject(Domain, KernelFolder);

		if (GetEleOrderSize(Range) >= 2 && GetEleOrder(Range, 1).KeySpace != nullptr) {
			GetBoolElement(GetEleOrder(Range, 1)) = true;
		}

		ReleaseElementFunction(EmptyElement, KernelFolder);
		ReleaseElementFunction(EmptyElement, BoolElement);
		ReleaseElementFunction(EmptyElement, ParaOrder);
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, UIntElement);
		return true;
	}


	// 内核知识库管理启动：构造字典与管理元素本体并注册进系统语境
	// （8Bit SubEES 引用码 Quote_CoreKRSDictionaries / Quote_CoreKRSManager）。
	// 本体经 &= 移交系统语境；环境槽引用由 ConstructEnvironmentMain 固化视图。
	// Domain = Environment。须在系统 8Bit SubEES 已挂载后调用（Initiator 阶段）。
	bool CoreKRSInitializeManagementFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element ZeroSI;
		GetUIntElement(UIntElement) = SubEES_8Bit_Code::System_SuperIndex;
		UIntToSuperIndexFunction(UIntElement, ZeroSI);

		Element _8BitElement;
		New8BitElementFunction(EmptyElement, _8BitElement);

		// 字典：New → Login 键 → Put 本体进系统语境。
		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRSDictionaries;
		GetEleOrder(ParaOrder, 0) |= ZeroSI;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		LoginElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Domain, Environment::EES));
		Element Dictionaries;
		NewCoreKRSDictionariesFunction(EmptyElement, Dictionaries);
		GetEleOrder(ParaOrder, 2) &= Dictionaries;
		PutElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Domain, Environment::EES));

		// 管理元素：同上注册到 Quote_CoreKRSManager。
		Get8BitElement(_8BitElement) = SubEES_8Bit_Code::Quote_CoreKRSManager;
		GetEleOrder(ParaOrder, 0) |= ZeroSI;
		GetEleOrder(ParaOrder, 1) |= _8BitElement;
		LoginElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Domain, Environment::EES));
		Element Manager;
		NewCoreKRSManagerFunction(EmptyElement, Manager);
		GetEleOrder(ParaOrder, 2) &= Manager;
		PutElementEnvironmentSearcherFunction(ParaOrder, GetEleOrder(Domain, Environment::EES));

		// 序内 [0]/[1] 是 |= 视图（随序释放自动消失），[2] 已 &= 移交 EES
		// （Size=0）——直接释放序数组即可。
		ReleaseElementFunction(EmptyElement, ParaOrder);
		ReleaseElementFunction(EmptyElement, _8BitElement);
		ReleaseElementFunction(EmptyElement, ZeroSI);
		ReleaseElementFunction(EmptyElement, UIntElement);

		return true;
	}

	Map CoreKRSInitializeManagement(&ElementOrderSet, &NullElementSet, CoreKRSInitializeManagementFunction);

	// 组装内核知识库管理 Range = {字典对象超索引, 字典, 管理元素}：
	// 字典/管理元素取环境槽固化视图（本体在系统语境，视图共享读写）。
	// 调用方用完须调 CoreKRSManagementParaOrderFree——[0] 是 &= 拥有元素
	// 须显式释放（序释放只 delete 数组、不递归子元素，否则泄漏）。
	static void CoreKRSManagementParaOrder(Element& Domain, Element& ParaOrder)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element DictSuperIndex;
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CoreKRSDictionaries;
		UIntToSuperIndexFunction(UIntElement, DictSuperIndex);

		GetEleOrder(ParaOrder, 0) &= DictSuperIndex;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, Environment::CoreKRSDictionaries);
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::CoreKRSManager);

		ReleaseElementFunction(EmptyElement, UIntElement);
	}

	// 释放 CoreKRSManagementParaOrder 组装的序：释放 [0] 拥有元素，
	// 两个视图槽随序释放自动消失（序不递归子元素析构）。
	static void CoreKRSManagementParaOrderFree(Element& ParaOrder)
	{
		ReleaseElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));
		ReleaseElementFunction(EmptyElement, ParaOrder);
	}

	// 内核知识库管理装载：按启动信息链恢复字典登记项、重建管理器索引并
	// 依赖序挂载各知识库语境。Domain = Environment。
	bool LoadCoreKRSManagementFunction(Element& Domain, Element& Range)
	{
		Element ParaOrder;
		CoreKRSManagementParaOrder(Domain, ParaOrder);
		LoadCoreKRSDictionariesCMDFunction(Domain, ParaOrder);
		CoreKRSManagementParaOrderFree(ParaOrder);
		return true;
	}

	Map LoadCoreKRSManagement(&ElementOrderSet, &NullElementSet, LoadCoreKRSManagementFunction);

	// 内核知识库管理落盘：字典序列化写回字典对象并全量落盘覆盖范围内对象。
	// Domain = Environment。
	bool UpdateCoreKRSManagementFunction(Element& Domain, Element& Range)
	{
		Element ParaOrder;
		CoreKRSManagementParaOrder(Domain, ParaOrder);
		UpdateCoreKRSDictionariesCMDFunction(Domain, ParaOrder);
		CoreKRSManagementParaOrderFree(ParaOrder);
		return true;
	}

	Map UpdateCoreKRSManagement(&ElementOrderSet, &NullElementSet, UpdateCoreKRSManagementFunction);

	// 自举构建字典管理装载分派：经 ESMLib 名称序把插件编排 Map
	// "BootstrapLoadInspireDictionaries" 解析为元素并激活（Domain 组装为
	// {CoreKRSDictionaries 视图, EES 视图}）。插件侧确保固定语境与
	// Inspire BSDM 注册存在并逐库装载特殊解决方案字典。
	// 名称未解析/指针槽未桥接时静默跳过——桥接就位后即自动生效。
	bool BootstrapInspireDictionariesDispatchFunction(Element& Domain, Element& Range)
	{
		GetUIntElement(Range) = 0;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);

		Element NameElement;
		GetUIntElement(UIntElement) = sizeof("BootstrapLoadInspireDictionaries");
		ResizeElementFunction(UIntElement, NameElement);
		memcpy_s(NameElement.KeySpace, NameElement.Size,
			"BootstrapLoadInspireDictionaries", NameElement.Size);

		Element MapSuperIndex;
		ElementNameToSuperIndexRQFunction(NameElement, MapSuperIndex);
		ReleaseElementFunction(EmptyElement, NameElement);
		if (NullElementSetTest(MapSuperIndex, NullElementSet)) {
			ReleaseElementFunction(EmptyElement, UIntElement);
			return true;
		}

		Element MapElement;
		SuperIndexToElementRQFunction(MapSuperIndex, MapElement);
		ReleaseElementFunction(EmptyElement, MapSuperIndex);
		if (NullElementSetTest(MapElement, NullElementSet) ||
			MapElement.KeySpace == nullptr) {
			ReleaseElementFunction(EmptyElement, UIntElement);
			return true;
		}

		Element LoadDomain;
		GetUIntElement(UIntElement) = 2;
		UIntNewElementOrderFunction(UIntElement, LoadDomain);
		GetEleOrder(LoadDomain, 0) |= GetEleOrder(Domain, Environment::CoreKRSDictionaries);
		GetEleOrder(LoadDomain, 1) |= GetEleOrder(Domain, Environment::EES);

		try {
			GetMapElement(MapElement).MapActive(LoadDomain, Range);
		}
		catch (Element&) {
		}

		ZeroElementFunction(EmptyElement, GetEleOrder(LoadDomain, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(LoadDomain, 1));
		ReleaseElementFunction(EmptyElement, LoadDomain);
		ZeroElementFunction(EmptyElement, MapElement);
		ReleaseElementFunction(EmptyElement, UIntElement);

		return true;
	}

	// 三级语境质性校验：检测质性超索引是否可在自身所在语境、系统内核
	// 知识库语境、自身登记项依赖的知识库语境中被查询到。
	// Domain={CMDDomain, QualitySI}：CMDDomain 为含 Environment 槽的命令域。
	// Range=UInt（1=命中可查询，0=不可查询）。
	// 命中非自身的外部登记库语境时自动 LoginCoreKRSDepend 记录运行时依赖
	// （持久化由 CoreKRSManager 菜单退出时统一写回依赖实例并落盘）。
	bool CoreKRSQualitySelectCMDFunction(Element& Domain, Element& Range)
	{
		using namespace CoreKRSDictionaries_Struct;

		Element& CMDDomain = GetEleOrder(Domain, 0);
		Element& QualitySI = GetEleOrder(Domain, 1);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolElement;
		NewBoolElementFunction(EmptyElement, BoolElement);

		Element& Dictionaries = GetEleOrder(CMDDomain, Environment::CoreKRSDictionaries);
		Element& EES = GetEleOrder(CMDDomain, Environment::EES);
		Element& CoreContextSI = GetEleOrder(CMDDomain, Environment::CoreKRSSuperIndex);

		GetUIntElement(Range) = 0;

		// 1. 当前活跃语境（Quote_CoreKRSSuperIndex 引用值——单库管理时为该库语境）。
		Element CurContextSI;
		try {
			CoreKRSRead8BitQuote(CMDDomain, SubEES_8Bit_Code::Quote_CoreKRSSuperIndex, CurContextSI);
		}
		catch (Element&) {
		}
		if (NullElementSetTest(CurContextSI, NullElementSet)) {
			return true;
		}

		// 2. 反查自身登记项：Context==当前语境。无匹配项则 SelfEntrySI 空（纯内核路径）。
		Element SelfEntrySI;
		unsigned int DictEnd = GetUIntElement(GetEleOrder(GetEleOrder(
			Dictionaries, CoreKRSD_Parameter), CoreKRSD_End));
		unsigned int DictPageSize = GetUIntElement(GetEleOrder(GetEleOrder(
			Dictionaries, CoreKRSD_Parameter), CoreKRSD_PageSize));
		for (unsigned int midI = 0; midI < DictEnd; midI++) {
			Element& Entry = GetEleOrder(GetEleOrder(GetEleOrder(Dictionaries, CoreKRSD_Order),
				midI / DictPageSize), (midI % DictPageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex);
			GetEleOrder(ParaPair, 0) |= Entry;
			GetEleOrder(ParaPair, 1) |= Dictionaries;
			Element EntryContext;
			ReadCoreKRSDictionariesContextFunction(ParaPair, EntryContext);
			if (!NullElementSetTest(EntryContext, NullElementSet)) {
				GetEleOrder(ParaPair, 0) |= EntryContext;
				GetEleOrder(ParaPair, 1) |= CurContextSI;
				ElementEqualFunction(ParaPair, BoolElement);
				if (GetBoolElement(BoolElement)) {
					CopyElementFunction(Entry, SelfEntrySI);
					ZeroElementFunction(EmptyElement, EntryContext);
					break;
				}
			}
			ZeroElementFunction(EmptyElement, EntryContext);
		}

		// 3. 三级语境定位：自身 → 内核 → 自身依赖链 DFS。
		Element QueryDomain;
		GetUIntElement(UIntElement) = 6;
		UIntNewElementOrderFunction(UIntElement, QueryDomain);
		GetEleOrder(QueryDomain, 0) |= Dictionaries;
		GetEleOrder(QueryDomain, 1) |= SelfEntrySI;
		GetEleOrder(QueryDomain, 2) |= CurContextSI;
		GetEleOrder(QueryDomain, 3) |= CoreContextSI;
		GetEleOrder(QueryDomain, 4) |= QualitySI;
		GetEleOrder(QueryDomain, 5) |= EES;

		Element Result;
		SelectCoreKRSQualityContextFunction(QueryDomain, Result);
		ReleaseElementFunction(EmptyElement, QueryDomain);

		if (NullElementSetTest(Result, NullElementSet)) {
			ReleaseElementFunction(EmptyElement, SelfEntrySI);
			ZeroElementFunction(EmptyElement, CurContextSI);
			return true;
		}
		GetUIntElement(Range) = 1;

		// 4. 命中依赖链上的外部登记库（HitEntrySI 非空且≠自身）→ 运行时依赖登记。
		//    持久化延迟到 CoreKRSManager 菜单退出统一写依赖实例——此时
		//    Quote_IntentionalityAllotor 可能指向本库管理器，新建实例会分配到错误空间。
		Element& HitEntrySI = GetEleOrder(Result, 1);
		if (!NullElementSetTest(HitEntrySI, NullElementSet) &&
			!NullElementSetTest(SelfEntrySI, NullElementSet)) {
			bool SameAsSelf = false;
			GetEleOrder(ParaPair, 0) |= HitEntrySI;
			GetEleOrder(ParaPair, 1) |= SelfEntrySI;
			ElementEqualFunction(ParaPair, BoolElement);
			SameAsSelf = GetBoolElement(BoolElement);

			if (!SameAsSelf) {
				// 查运行时 DependOrder 是否已含该依赖项。
				Element DependOrder;
				GetEleOrder(ParaPair, 0) |= SelfEntrySI;
				GetEleOrder(ParaPair, 1) |= Dictionaries;
				ReadCoreKRSDictionariesDependFunction(ParaPair, DependOrder);
				bool ExistState = false;
				if (!NullElementSetTest(DependOrder, NullElementSet)) {
					for (unsigned int midK = 0; midK < GetEleOrderSize(DependOrder); midK++) {
						GetEleOrder(ParaPair, 0) |= HitEntrySI;
						GetEleOrder(ParaPair, 1) |= GetEleOrder(DependOrder, midK);
						ElementEqualFunction(ParaPair, BoolElement);
						if (GetBoolElement(BoolElement)) {
							ExistState = true;
							break;
						}
					}
				}
				ZeroElementFunction(EmptyElement, DependOrder);

				if (!ExistState) {
					try {
						Element DependCopy;
						CopyElementFunction(HitEntrySI, DependCopy);
						GetEleOrder(ParaPair, 0) |= SelfEntrySI;
						GetEleOrder(ParaPair, 1) &= DependCopy;
						LoginCoreKRSDependFunction(ParaPair, Dictionaries);
					}
					catch (Element&) {
					}
				}
			}
		}

		ReleaseElementFunction(EmptyElement, Result);
		ReleaseElementFunction(EmptyElement, SelfEntrySI);
		ZeroElementFunction(EmptyElement, CurContextSI);
		return true;
	}

	Map CoreKRSQualitySelectCMD(&OrderedPairSet, &UIntSet, CoreKRSQualitySelectCMDFunction);

	// 单知识库意向性对象字典管理界面：把 Quote_CoreKRSSuperIndex /
	// Quote_IntentionalityAllotor 两个 8Bit 引用临时切换到该知识库的
	// 语境与管理器，复用内核的 IntentionalityManageMain 全套操作，
	// 退出时恢复引用与活跃基址。Range = {入口超索引, CoreKRSDictionaries}。
	bool CoreKRSIntentionalityCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace CoreKRSDictionaries_Struct;
		using namespace IntentionalitySuperIndexDictionaries_Struct;

		Element& EntrySuperIndex = GetEleOrder(Range, 0);
		Element& Dictionaries = GetEleOrder(Range, 1);

		// 1. 解析启动信息链并确保语境已挂载（Load 已统一挂载时此处直接复用）。
		Element ISID;
		NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID);
		Element ContextSI;
		unsigned int KRSOffset = 0;
		if (!CoreKRSEnsureKRSContext(Domain, EntrySuperIndex, Dictionaries,
			ISID, KRSOffset, ContextSI)) {
			std::cout << "This KRS has no mountable intentionality dictionaries "
				"(it may be the core kernel KRS itself).\n";
			getchar();
			getchar();
			ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID);
			return true;
		}

		// 4. 物化该库的意向性超索引管理器。
		Element Manager;
		CoreKRSReadKRSManager(Domain, ContextSI, KRSOffset, Manager);

		// 5. 切换活跃基址与两个系统引用：语境 → 本库，管理器 → 本库。
		unsigned int SavedOffset = KRSIntentionalityISIOffset;
		Element SavedCoreKRS;
		Element SavedManager;
		bool Switched = false;
		try {
			KRSIntentionalityISIOffset = KRSOffset;
			CoreKRSGet8BitQuote(Domain, SubEES_8Bit_Code::Quote_CoreKRSSuperIndex, SavedCoreKRS);
			CoreKRSGet8BitQuote(Domain, SubEES_8Bit_Code::Quote_IntentionalityAllotor, SavedManager);
			Element ContextCopy;
			CopyElementFunction(ContextSI, ContextCopy);
			CoreKRSPut8BitQuote(Domain, SubEES_8Bit_Code::Quote_CoreKRSSuperIndex, ContextCopy);
			CoreKRSPut8BitQuote(Domain, SubEES_8Bit_Code::Quote_IntentionalityAllotor, Manager);
			Switched = true;

			// 6. 进入与内核一致的管理界面（5 项操作全经两个引用定位资源）。
			IntentionalityManageMainFunction(Domain, EmptyElement);

			// 7. 退出时询问持久化（仿主菜单 Update Intentionality Dictionaries）：
			//    ISID 重写回 SIID 对象并逐对象落盘到本库文件夹。
			std::cout << "Update KRS Intentionality Dictionaries?\n";
			std::cout << "1. Yes.\n";
			std::cout << "2. No.\n";
			unsigned int UpdateSwitch;
			if (!(std::cin >> UpdateSwitch)) UpdateSwitch = 2;
			if (UpdateSwitch == 1) {
				try {
					// 先把 ISM 写回 ISIMI 与页空序对象（等价内核菜单 Update
					// Manager Information），否则空序陈旧导致下次装载重复分配
					// 已占用超索引；随后的全量落盘会把这些对象一并写盘。
					IntentionalityCMDUpdateMainFunction(Domain, EmptyElement);
					UpdateIntentionalitySuperIndexDictionariesFunction(Domain,
						EmptyElement);
				}
				catch (Element&) {
				}
			}
		}
		catch (Element&) {
		}

		// 8. 恢复：取回槽中现值（释放本库管理器与语境副本），还原内核引用与基址。
		if (Switched) {
			Element UsedManager;
			Element UsedContext;
			CoreKRSGet8BitQuote(Domain, SubEES_8Bit_Code::Quote_IntentionalityAllotor, UsedManager);
			CoreKRSGet8BitQuote(Domain, SubEES_8Bit_Code::Quote_CoreKRSSuperIndex, UsedContext);
			ReleaseIntentionalitySuperIndexManagerFunction(EmptyElement, UsedManager);
			ReleaseElementFunction(EmptyElement, UsedContext);
			CoreKRSPut8BitQuote(Domain, SubEES_8Bit_Code::Quote_CoreKRSSuperIndex, SavedCoreKRS);
			CoreKRSPut8BitQuote(Domain, SubEES_8Bit_Code::Quote_IntentionalityAllotor, SavedManager);
		}
		else {
			ReleaseElementFunction(EmptyElement, SavedCoreKRS);
			ReleaseElementFunction(EmptyElement, SavedManager);
			if (!NullElementSetTest(Manager, NullElementSet)) {
				ReleaseIntentionalitySuperIndexManagerFunction(EmptyElement, Manager);
			}
		}
		KRSIntentionalityISIOffset = SavedOffset;

		ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID);
		ReleaseElementFunction(EmptyElement, ContextSI);

		return true;
	}

	Map CoreKRSIntentionalityCMDMain(&ElementOrderSet, &NullElementSet, CoreKRSIntentionalityCMDMainFunction);

	bool CoreKRSDictionariesSingleCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here is the list of single Core KRS Start Information manage.\n";

		std::cout << "Start Information Show: ";

		IntentionalitySingleManageCMDShowFunction(Domain, EmptyElement);

		std::cout << "1. Show Start Information.\n";

		std::cout << "2. Reconstruct Dll Information.\n";

		std::cout << "3. Reconstruct Folder Address Information.\n";

		std::cout << "4. Reconstruct Relative Address Information.\n";

		std::cout << "5. Reconstruct Start Information Show Stream.\n";

		std::cout << "6. Show Depend Information.\n";

		std::cout << "7. Login Depend.\n";

		std::cout << "8. Logout Depend.\n";

		std::cout << "9. Return.\n";

		std::cout << "10. Test Depend Read.\n";

		std::cout << "11. KRS Intentionality CMD.\n";

		return true;
	}

	Map CoreKRSDictionariesSingleCMDMainPrintf(&IntentionalityObjectSet, &NullElementSet, CoreKRSDictionariesSingleCMDMainPrintfFunction);

	bool CoreKRSDictionariesSingleCMDMainFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);
		Element ParaPair2;
		NewOrderedPairFunction(EmptyElement, ParaPair2);

		Element SuperIndexElement;
		Element StartInfoSuperIndex;
		Element Index;

		Element IntentionalityElement;
		Element IntentionalityElement1;

		// Range = {入口超索引, CoreKRSDictionaries}：依赖管理需同步运行时依赖槽。
		Element& KRSSuperIndex = GetEleOrder(Range, 0);
		Element& Dictionaries = GetEleOrder(Range, 1);

		// 数据化登记项（KRIR 记录）：无启动信息链可供逐槽编辑——提示后返回。
		{
			Element M0;
			if (CoreKRSReadEntryStartupRecord(Domain, KRSSuperIndex, M0)) {
				ReleaseElementFunction(EmptyElement, M0);
				std::cout << "Data Entry (KRIR Record): Managed Via Dictionary Record, No Start Information Chain.\n";
				getchar(); getchar();
				ReleaseElementFunction(EmptyElement, UIntElement);
				ReleaseElementFunction(EmptyElement, ParaOrder);
				ReleaseElementFunction(EmptyElement, ParaPair2);
				return true;
			}
		}

		// 入口对象 → <质性=启动信息类型(65557)> → 启动信息实例超索引；
		// 若缺失则新建实例（询问 ShowStream）并挂接。
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CoreKRSDExecuteInformation;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		CoreKRSReadObject(Domain, KRSSuperIndex, IntentionalityElement);

		if (!CoreKRSReadSlotInstance(SuperIndexElement, IntentionalityElement, StartInfoSuperIndex)) {
			CoreKRSNewInstanceObject(Domain, StartInfoSuperIndex,
				"Entry Core KRS Start Information Show Stream: ", nullptr);

			CoreKRSPutSlotInstance(Domain, SuperIndexElement, StartInfoSuperIndex, IntentionalityElement);
		}

		CoreKRSReadObject(Domain, StartInfoSuperIndex, IntentionalityElement1);

		unsigned int SwitchUInt;
		unsigned int TypeOrder[3] = {
			CoreKRSDllInformationType, CoreKRSFolderAddressType, CoreKRSRelativeAddressType };
		const char* TypeLabel[3] = {
			"Dll Information", "Folder Address Information", "Relative Address Information" };
		const char* NamePrompt[3] = {
			"Entry Dll Information Show Stream: ",
			"Entry Folder Address Information Show Stream: ",
			"Entry Relative Address Information Show Stream: " };
		const char* DataPrompt[3] = {
			"Entry Dll Address: ", "Entry Folder Address: ", "Entry Object Relative Address: " };

		bool WhileState = true;
		while (WhileState) {
			CoreKRSDictionariesSingleCMDMainPrintfFunction(IntentionalityElement1, EmptyElement);

			if (!(std::cin >> SwitchUInt)) SwitchUInt = 0;

			switch (SwitchUInt) {
			case 1: {
				system("cls");

				std::cout << "Core KRS Super Index:\t";

				SuperIndexToUIntFunction(KRSSuperIndex, UIntElement);
				std::cout << GetUIntElement(UIntElement) << "\t";

				CoreKRSReadObject(Domain, KRSSuperIndex, IntentionalityElement);
				IntentionalitySingleManageCMDShowFunction(IntentionalityElement, EmptyElement);
				ZeroElementFunction(EmptyElement, IntentionalityElement);

				std::cout << "Start Information Super Index:\t";
				SuperIndexToUIntFunction(StartInfoSuperIndex, UIntElement);
				std::cout << GetUIntElement(UIntElement) << "\t";
				IntentionalitySingleManageCMDShowFunction(IntentionalityElement1, EmptyElement);

				unsigned int midI;
				for (midI = 0; midI < 3; midI++) {
					ReleaseElementFunction(EmptyElement, SuperIndexElement);
					GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + TypeOrder[midI];
					UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

					CoreKRSShowSlotInstance(Domain, SuperIndexElement, IntentionalityElement1, TypeLabel[midI]);
				}

				getchar();
				getchar();

				// 回读启动信息实例（循环外引用可能已被槽内编辑影响，重新绑定保持一致）。
				ZeroElementFunction(EmptyElement, IntentionalityElement1);
				CoreKRSReadObject(Domain, StartInfoSuperIndex, IntentionalityElement1);

				break;
			}
			case 2:
			case 3:
			case 4: {
				unsigned int midI = SwitchUInt - 2;

				ReleaseElementFunction(EmptyElement, SuperIndexElement);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + TypeOrder[midI];
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

				CoreKRSReconstructSlotInstance(Domain, SuperIndexElement, IntentionalityElement1,
					TypeLabel[midI], NamePrompt[midI], DataPrompt[midI]);

				break;
			}
			case 5: {
				Element ShowSuperIndex;
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::ShowStream;
				UIntToSuperIndexFunction(UIntElement, ShowSuperIndex);

				CoreKRSEnsureSlot(ShowSuperIndex, IntentionalityElement1, Index);

				std::cout << "Entry Start Information Show Stream: ";
				IntentionalitySingleManageCMDReconstructStreamFunction(Index, IntentionalityElement1);

				ReleaseElementFunction(EmptyElement, Index);
				ReleaseElementFunction(EmptyElement, ShowSuperIndex);

				break;
			}
			case 6: {
				// 显示依赖声明：启动信息上 65600 槽的依赖信息实例 → CannedData 超索引流。
				ReleaseElementFunction(EmptyElement, SuperIndexElement);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CoreKRSDependInformation;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

				std::cout << "Depend Information: ";
				Element DependInstanceSI;
				if (!CoreKRSReadSlotInstance(SuperIndexElement, IntentionalityElement1, DependInstanceSI)) {
					std::cout << "(Not Set)";
				}
				else {
					Element DependInstance;
					CoreKRSReadObject(Domain, DependInstanceSI, DependInstance);

					ReleaseElementFunction(EmptyElement, SuperIndexElement);
					GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
					UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

					Element DependInformation;
					if (CoreKRSReadSlotInstance(SuperIndexElement, DependInstance, DependInformation)) {
						Element DependOrder;
						CoreKRSInformationToDependOrder(DependInformation, DependOrder);
						for (unsigned int midK = 0; midK < GetEleOrderSize(DependOrder); midK++) {
							SuperIndexToUIntFunction(GetEleOrder(DependOrder, midK), UIntElement);
							std::cout << GetUIntElement(UIntElement) << " ";
						}
						for (unsigned int midK = 0; midK < GetEleOrderSize(DependOrder); midK++) {
							ReleaseElementFunction(EmptyElement, GetEleOrder(DependOrder, midK));
						}
						ReleaseElementFunction(EmptyElement, DependOrder);
						ReleaseElementFunction(EmptyElement, DependInformation);
					}
					ZeroElementFunction(EmptyElement, DependInstance);
					ReleaseElementFunction(EmptyElement, DependInstanceSI);
				}

				// 同步显示运行时 DependOrder（字典视图）。
				Element DependOrderView;
				GetEleOrder(ParaPair2, 0) |= KRSSuperIndex;
				GetEleOrder(ParaPair2, 1) |= Dictionaries;
				ReadCoreKRSDictionariesDependFunction(ParaPair2, DependOrderView);
				std::cout << "  Runtime Depends:";
				if (!NullElementSetTest(DependOrderView, NullElementSet)) {
					for (unsigned int midK = 0; midK < GetEleOrderSize(DependOrderView); midK++) {
						SuperIndexToUIntFunction(GetEleOrder(DependOrderView, midK), UIntElement);
						std::cout << " " << GetUIntElement(UIntElement);
					}
				}
				ZeroElementFunction(EmptyElement, DependOrderView);
				std::cout << std::endl;

				getchar();
				getchar();
				break;
			}
			case 7: {
				// 登录依赖：持久化（依赖实例 CannedData 追加）+ 运行时（字典 DependOrder）。
				std::cout << "Entry the UInt of the Depend Core KRS Super Index:\t";
				unsigned int DependUInt;
				std::cin >> DependUInt;

				Element DependSuperIndex;
				GetUIntElement(UIntElement) = DependUInt;
				UIntToSuperIndexFunction(UIntElement, DependSuperIndex);

				Element DependInstanceSI;
				CoreKRSEnsureDependInstance(Domain, IntentionalityElement1, DependInstanceSI);

				Element DependInstance;
				Element CannedSuperIndex;
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
				UIntToSuperIndexFunction(UIntElement, CannedSuperIndex);
				Element DependOrder;
				GetUIntElement(UIntElement) = 0;
				UIntNewElementOrderFunction(UIntElement, DependOrder);

				// 读现有持久依赖序；实例超索引可能因 ISID 未覆盖而未装载，
				// 此时持久层视为空序，仅运行时登记生效。
				bool PersistState = true;
				try {
					CoreKRSReadObject(Domain, DependInstanceSI, DependInstance);
					Element DependInformation;
					if (CoreKRSReadSlotInstance(CannedSuperIndex, DependInstance, DependInformation)) {
						ReleaseElementFunction(EmptyElement, DependOrder);
						CoreKRSInformationToDependOrder(DependInformation, DependOrder);
						ReleaseElementFunction(EmptyElement, DependInformation);
					}
				}
				catch (Element&) {
					PersistState = false;
				}

				// 持久流中已有则跳过追加。
				Element BoolElement;
				NewBoolElementFunction(EmptyElement, BoolElement);
				bool ExistState = false;
				for (unsigned int midK = 0; midK < GetEleOrderSize(DependOrder); midK++) {
					GetEleOrder(ParaPair2, 0) |= DependSuperIndex;
					GetEleOrder(ParaPair2, 1) |= GetEleOrder(DependOrder, midK);
					ElementEqualFunction(ParaPair2, BoolElement);
					if (GetBoolElement(BoolElement)) {
						ExistState = true;
						break;
					}
				}
				// 运行时登记须在 Push 前：Push 转移掏空 DependSuperIndex。
				if (!ExistState) {
					bool RuntimeOk = true;
					try {
						GetEleOrder(ParaPair2, 0) |= KRSSuperIndex;
						GetEleOrder(ParaPair2, 1) |= DependSuperIndex;
						LoginCoreKRSDependFunction(ParaPair2, Dictionaries);
					}
					catch (Element&) {
						RuntimeOk = false;
						std::cout << "Depend Already Login Or Core KRS Not Found.\n";
						getchar();
						getchar();
					}
					if (RuntimeOk && PersistState) {
						PushElementOrderFunction(DependSuperIndex, DependOrder);
						try {
							CoreKRSWriteDependInstance(Domain, DependInstanceSI, DependOrder);
						}
						catch (Element&) {
						}
					}
				}

				for (unsigned int midK = 0; midK < GetEleOrderSize(DependOrder); midK++) {
					ReleaseElementFunction(EmptyElement, GetEleOrder(DependOrder, midK));
				}
				ReleaseElementFunction(EmptyElement, DependOrder);
				ReleaseElementFunction(EmptyElement, BoolElement);
				ReleaseElementFunction(EmptyElement, CannedSuperIndex);
				ZeroElementFunction(EmptyElement, DependInstance);
				ReleaseElementFunction(EmptyElement, DependInstanceSI);
				ReleaseElementFunction(EmptyElement, DependSuperIndex);
				break;
			}
			case 8: {
				// 注销依赖：从依赖实例 CannedData 移除 + 运行时 DependOrder 移除。
				std::cout << "Entry the UInt of the Depend Core KRS Super Index:\t";
				unsigned int DependUInt;
				std::cin >> DependUInt;

				Element DependSuperIndex;
				GetUIntElement(UIntElement) = DependUInt;
				UIntToSuperIndexFunction(UIntElement, DependSuperIndex);

				// 注销路径必须容错：依赖实例超索引可能存在但对象尚未装载
				// （例如分配后未执行 Update 导致 ISID 未覆盖），此时跳过持久层
				// 清理、仅做运行时移除，不能让异常穿透菜单层。
				Element QualityElement;
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CoreKRSDependInformation;
				UIntToSuperIndexFunction(UIntElement, QualityElement);

				Element DependInstanceSI;
				bool InstanceExist = CoreKRSReadSlotInstance(QualityElement, IntentionalityElement1, DependInstanceSI);

				if (InstanceExist) {
					try {
					Element DependInstance;
					CoreKRSReadObject(Domain, DependInstanceSI, DependInstance);
					Element CannedSuperIndex;
					GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
					UIntToSuperIndexFunction(UIntElement, CannedSuperIndex);
					Element DependInformation;
					if (CoreKRSReadSlotInstance(CannedSuperIndex, DependInstance, DependInformation)) {
						Element DependOrder;
						CoreKRSInformationToDependOrder(DependInformation, DependOrder);
						ReleaseElementFunction(EmptyElement, DependInformation);

						Element BoolElement;
						NewBoolElementFunction(EmptyElement, BoolElement);
						for (unsigned int midK = 0; midK < GetEleOrderSize(DependOrder); midK++) {
							GetEleOrder(ParaPair2, 0) |= DependSuperIndex;
							GetEleOrder(ParaPair2, 1) |= GetEleOrder(DependOrder, midK);
							ElementEqualFunction(ParaPair2, BoolElement);
							if (GetBoolElement(BoolElement)) {
								ReleaseElementFunction(EmptyElement, GetEleOrder(DependOrder, midK));
								if (midK + 1 < GetEleOrderSize(DependOrder)) {
									GetEleOrder(DependOrder, midK) &=
										GetEleOrder(DependOrder, GetEleOrderSize(DependOrder) - 1);
								}
								Element TailElement;
								TailPopElementOrderFunction(DependOrder, TailElement);
								ReleaseElementFunction(EmptyElement, TailElement);
								CoreKRSWriteDependInstance(Domain, DependInstanceSI, DependOrder);
								break;
							}
						}
						ReleaseElementFunction(EmptyElement, BoolElement);

						// 依赖清空后移除启动信息上的依赖序偶，避免悬空引用空实例。
						if (GetEleOrderSize(DependOrder) == 0) {
							ReleaseElementFunction(EmptyElement, Index);
							NewUIntElementFunction(EmptyElement, Index);
							GetEleOrder(ParaPair2, 0) |= QualityElement;
							GetEleOrder(ParaPair2, 1) |= IntentionalityElement1;
							SelectIntentionalityObjectFunction(ParaPair2, Index);
							if (GetUIntElement(Index) != UINT_MAX) {
								RemoveIntentionalityObjectFunction(Index, IntentionalityElement1);
							}
						}

						for (unsigned int midK = 0; midK < GetEleOrderSize(DependOrder); midK++) {
							ReleaseElementFunction(EmptyElement, GetEleOrder(DependOrder, midK));
						}
						ReleaseElementFunction(EmptyElement, DependOrder);
					}
					ReleaseElementFunction(EmptyElement, CannedSuperIndex);
					ZeroElementFunction(EmptyElement, DependInstance);
					}
					catch (Element&) {
					}
				}
				ReleaseElementFunction(EmptyElement, DependInstanceSI);
				ReleaseElementFunction(EmptyElement, QualityElement);

				// 运行时移除。
				try {
					GetEleOrder(ParaPair2, 0) |= KRSSuperIndex;
					GetEleOrder(ParaPair2, 1) |= DependSuperIndex;
					LogoutCoreKRSDependFunction(ParaPair2, Dictionaries);
				}
				catch (Element&) {
				}

				ReleaseElementFunction(EmptyElement, DependSuperIndex);
				break;
			}
			case 10: {
				// 依赖级联读取测试：以本知识库入口为起点，先自身语境再沿依赖图
				// DFS 到各级依赖语境读取目标意向性对象，验证跨语境检索路径。
				std::cout << "Entry the UInt of the Target Intentionality Super Index:\t";
				unsigned int TargetUInt;
				std::cin >> TargetUInt;

				ReleaseElementFunction(EmptyElement, SuperIndexElement);
				GetUIntElement(UIntElement) = TargetUInt;
				UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

				Element ReadDomain;
				GetUIntElement(UIntElement) = 4;
				UIntNewElementOrderFunction(UIntElement, ReadDomain);
				GetEleOrder(ReadDomain, 0) |= Dictionaries;
				GetEleOrder(ReadDomain, 1) |= KRSSuperIndex;
				GetEleOrder(ReadDomain, 2) |= SuperIndexElement;
				GetEleOrder(ReadDomain, 3) |= GetEleOrder(Domain, Environment::EES);

				Element Object;
				try {
					ReadCoreKRSDependObjectFunction(ReadDomain, Object);
					std::cout << "Object Found. Show: ";
					IntentionalitySingleManageCMDShowFunction(Object, EmptyElement);
					ZeroElementFunction(EmptyElement, Object);
				}
				catch (Element&) {
					std::cout << "Object Not Found In Any Depend Context.\n";
				}

				ReleaseElementFunction(EmptyElement, ReadDomain);
				getchar();
				getchar();
				break;
			}
			case 11: {
				// 进入本知识库的意向性对象字典管理：临时切换系统引用
				// 到本库语境/管理器，复用内核 IntentionalityManageMain。
				CoreKRSIntentionalityCMDMainFunction(Domain, Range);
				break;
			}
			default:
				WhileState = false;
				break;
			}
		}

		ZeroElementFunction(EmptyElement, IntentionalityElement1);
		ZeroElementFunction(EmptyElement, IntentionalityElement);

		ReleaseElementFunction(EmptyElement, Index);
		ReleaseElementFunction(EmptyElement, StartInfoSuperIndex);
		ReleaseElementFunction(EmptyElement, SuperIndexElement);

		return true;
	}

	Map CoreKRSDictionariesSingleCMDMain(&ElementOrderSet, &SuperIndexSet, CoreKRSDictionariesSingleCMDMainFunction);

	// ===== 非交互式挂载/意向性对象操作（服务宿主链路用） =====
	// assist.kb.load → CoreKRSMountServiceFunction（登记未挂载项的依赖优先挂载）
	// kb.obj.*      → CoreKRSObjectOpServiceFunction（库语境对象增删改+ISID扩区+落盘）

	namespace {
		// 任意语境读对象（借出视图，调用方 Zero 脱离）。
		static void CoreKRSContextReadObject(Element& Domain, Element& ContextSuperIndex,
			Element& ObjectSuperIndex, Element& Object)
		{
			Element ParaOrder;
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, UIntElement);
			GetEleOrder(ParaOrder, 0) |= ContextSuperIndex;
			GetEleOrder(ParaOrder, 1) |= ObjectSuperIndex;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			try {
				ReadElementEnvironmentSearcherFunction(ParaOrder, Object);
			}
			catch (Element&) {
				ZeroElementFunction(EmptyElement, Object);
			}
			ReleaseElementFunction(EmptyElement, ParaOrder);
		}

		// Login 薄壳：MSVC 下 __try 不能与需析构的对象共存于同一函数。
		__declspec(noinline) static bool CoreKRSLoginProbe(Element& ParaOrder, Element& EES)
		{
			__try {
				return LoginElementEnvironmentSearcherFunction(ParaOrder, EES);
			}
			__except (EXCEPTION_EXECUTE_HANDLER) {
				fflush(stderr);
				return false;
			}
		}

		// 对象注入任意语境：{Ctx, SI} 登录键 → {Ctx, SI, Obj} 放值（值转交）。
		static void CoreKRSContextPutElement(Element& Domain, Element& ContextSuperIndex,
			Element& ObjectSI, Element& Object)
		{
			Element ParaOrder;
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, UIntElement);
			GetEleOrder(ParaOrder, 0) |= ContextSuperIndex;
			GetEleOrder(ParaOrder, 1) |= ObjectSI;
			bool LoginRv = CoreKRSLoginProbe(ParaOrder, GetEleOrder(Domain, Environment::EES));
			GetEleOrder(ParaOrder, 2) &= Object;
			PutElementEnvironmentSearcherFunction(ParaOrder,
				GetEleOrder(Domain, Environment::EES));
			ReleaseElementFunction(EmptyElement, ParaOrder);
		}

		// 对象从任意语境摘除。
		static void CoreKRSContextLogoutObject(Element& Domain, Element& ContextSuperIndex,
			Element& ObjectSI)
		{
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			GetEleOrder(ParaPair, 0) |= ContextSuperIndex;
			GetEleOrder(ParaPair, 1) |= ObjectSI;
			try {
				LogoutElementEnvironmentSearcherFunction(ParaPair,
					GetEleOrder(Domain, Environment::EES));
			}
			catch (Element&) {
			}
			ReleaseElementFunction(EmptyElement, ParaPair);
		}

		// 登记项 → 挂载语境超索引（未挂载返回 false）。
		static bool CoreKRSEntryContextSI(Element& Domain, Element& EntrySuperIndex,
			Element& ContextSI)
		{
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
			GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, Environment::CoreKRSDictionaries);
			ReadCoreKRSDictionariesContextFunction(ParaPair, ContextSI);
			ReleaseElementFunction(EmptyElement, ParaPair);
			return !NullElementSetTest(ContextSI, NullElementSet);
		}

		// 语境读取 SEH 薄壳：页结构异常导致的 AV 收敛为"无语境"（挂载回落）。
		__declspec(noinline) static bool CoreKRSEntryContextSISafe(Element& Domain,
			Element& EntrySuperIndex, Element& ContextSI)
		{
			__try {
				return CoreKRSEntryContextSI(Domain, EntrySuperIndex, ContextSI);
			

			}
			__except (EXCEPTION_EXECUTE_HANDLER) {
				CoreKRSMountTrace("[MNT] ctx-av code=0x%08X\n", GetExceptionCode());
				fflush(stderr);
				return false;
			}
		}

		// 字典本体就地重建：按 65558 流重构页结构（消除追加登记项的
		// 槽位不一致/悬空页），旧条目的语境/依赖/基础信息槽以视图继承。
		static bool CoreKRSRebuildDictionariesBody(Element& Domain)
		{
			using namespace CoreKRSDictionaries_Struct;
			Element& OldDict = GetEleOrder(Domain, Environment::CoreKRSDictionaries);
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			GetUIntElement(UIntElement) = 65558;
			Element ObjSI;
			UIntToSuperIndexFunction(UIntElement, ObjSI);
			Element Obj;
			try { CoreKRSReadObject(Domain, ObjSI, Obj); }
			catch (Element&) { ReleaseElementFunction(EmptyElement, ObjSI); ReleaseElementFunction(EmptyElement, UIntElement); return false; }
			ReleaseElementFunction(EmptyElement, ObjSI);
			// Obj is an EES view (CoreKRSReadObject via EES searcher): read-only.
			// Do NOT EnsureSlot (may write), GetObject (take steals slot material),
			// or ReleaseElementFunction (delete[] foreign EES memory = heap damage
			// that corrupts the 65558 slot order for the next rebuild).
			if (Obj.KeySpace == nullptr || Obj.Size < sizeof(Element) ||
				Obj.Size % sizeof(Element) != 0 ||
				GetEleOrder(Obj, 0).KeySpace == nullptr ||
				GetEleOrder(Obj, 0).Size % sizeof(Element) != 0) {
				CoreKRSMountTrace("[MNT] rbd-shape\n");
				ZeroElementFunction(EmptyElement, Obj);
				ReleaseElementFunction(EmptyElement, UIntElement);
				return false;
			}
			Element Q;
			GetUIntElement(UIntElement) = 0x10000 + 2;
			UIntToSuperIndexFunction(UIntElement, Q);
			Element Idx;
			NewUIntElementFunction(EmptyElement, Idx);
			Element Pp;
			NewOrderedPairFunction(EmptyElement, Pp);
			GetEleOrder(Pp, 0) |= Q;
			GetEleOrder(Pp, 1) |= Obj;
			SelectIntentionalityObjectFunction(Pp, Idx);
			ReleaseElementFunction(EmptyElement, Pp);
			ReleaseElementFunction(EmptyElement, Q);
			if (GetUIntElement(Idx) == UINT_MAX) {
				CoreKRSMountTrace("[MNT] rbd-noslot sz=%u o0=%u\n",
					Obj.Size, GetEleOrder(Obj,0).Size);
				ZeroElementFunction(EmptyElement, Obj);
				ReleaseElementFunction(EmptyElement, Idx);
				ReleaseElementFunction(EmptyElement, UIntElement);
				return false;
			}
			Element& SlotPair = GetEleOrder(GetEleOrder(Obj, 0), GetUIntElement(Idx));
			if (SlotPair.Size < 2 * sizeof(Element)) {
				ZeroElementFunction(EmptyElement, Obj);
				ReleaseElementFunction(EmptyElement, Idx);
				ReleaseElementFunction(EmptyElement, UIntElement);
				return false;
			}
			Element& StreamElem = GetEleOrder(SlotPair, 1);
			if (NullElementSetTest(StreamElem, NullElementSet)) {
				ZeroElementFunction(EmptyElement, Obj);
				ReleaseElementFunction(EmptyElement, Idx);
				ReleaseElementFunction(EmptyElement, UIntElement);
				return false;
			}
			Element NewDict;
			NewCoreKRSDictionariesFunction(EmptyElement, NewDict);
			bool Ok = false;
			try { Ok = DataToCoreKRSDictionariesFunction(StreamElem, NewDict); }
			catch (Element&) { Ok = false; }
			ZeroElementFunction(EmptyElement, Obj);
			ReleaseElementFunction(EmptyElement, Idx);
			ReleaseElementFunction(EmptyElement, UIntElement);
			if (!Ok) { ReleaseCoreKRSDictionariesFunction(EmptyElement, NewDict); return false; }
			unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(NewDict, CoreKRSD_Parameter), CoreKRSD_End));
			unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(NewDict, CoreKRSD_Parameter), CoreKRSD_PageSize));
			unsigned int OldPC = GetEleOrderSize(GetEleOrder(OldDict, CoreKRSD_Order));
			for (unsigned int i = 0; i < End; i++) {
				if (PageSize == 0 || i / PageSize >= OldPC) break;
				Element& Op = GetEleOrder(GetEleOrder(OldDict, CoreKRSD_Order), i / PageSize);
				if (Op.KeySpace == nullptr) continue;
				Element& Np = GetEleOrder(GetEleOrder(NewDict, CoreKRSD_Order), i / PageSize);
				if (Np.KeySpace == nullptr) continue;
				unsigned int Base = (i % PageSize) * CoreKRSD_OrderSize;
				for (unsigned int sl = 1; sl < CoreKRSD_OrderSize; sl++) {
					if (Base + sl < GetEleOrderSize(Op) && Base + sl < GetEleOrderSize(Np)) {
						GetEleOrder(Np, Base + sl) |= GetEleOrder(Op, Base + sl);
					}
				}
			}
			OldDict &= NewDict;
			CoreKRSMountTrace("[MNT] rebuild end=%u\n", End);
			fflush(stderr);
			return true;
		}

		// 字典登记项存在性（带页/槽防线）：区分"管理器漏项"与"字典也漏项"，
		// 孤儿自愈据此避免对已登记项重复 LoginCoreKRSDictionaries。
		static bool CoreKRSDictionaryEntryExists(Element& Dictionaries, Element& EntrySuperIndex)
		{
			using namespace CoreKRSDictionaries_Struct;
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			Element BoolElement;
			NewBoolElementFunction(EmptyElement, BoolElement);
			unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Dictionaries, CoreKRSD_Parameter), CoreKRSD_End));
			unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Dictionaries, CoreKRSD_Parameter), CoreKRSD_PageSize));
			unsigned int PageCount = GetEleOrderSize(GetEleOrder(Dictionaries, CoreKRSD_Order));
			bool Found = false;
			for (unsigned int I = 0; I < End; I++) {
				if (PageSize == 0 || I / PageSize >= PageCount) break;
				Element& Page = GetEleOrder(GetEleOrder(Dictionaries, CoreKRSD_Order), I / PageSize);
				unsigned int Slot = (I % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex;
				if (Page.KeySpace == nullptr || Slot >= GetEleOrderSize(Page)) continue;
				Element& SlotSI = GetEleOrder(Page, Slot);
				if (NullElementSetTest(SlotSI, NullElementSet)) continue;
				GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
				GetEleOrder(ParaPair, 1) |= SlotSI;
				ElementEqualFunction(ParaPair, BoolElement);
				if (GetBoolElement(BoolElement)) { Found = true; break; }
			}
			ReleaseElementFunction(EmptyElement, BoolElement);
			ReleaseElementFunction(EmptyElement, ParaPair);
			return Found;
		}

		// 管理器槽位安全寻址：页数/页元素/槽界任一不满足时返回空。
		static Element* CoreKRSManagerSlotRef(Element& Manager,
			unsigned int Index, unsigned int Slot)
		{
			using namespace CoreKRSManager_Struct;
			unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Manager, CoreKRSM_Parameter), CoreKRSM_End));
			unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Manager, CoreKRSM_Parameter), CoreKRSM_PageSize));
			if (Index >= End || PageSize == 0 ||
				Index / PageSize >= GetEleOrderSize(GetEleOrder(Manager, CoreKRSM_Order))) {
				return nullptr;
			}
			Element& Page = GetEleOrder(GetEleOrder(Manager, CoreKRSM_Order), Index / PageSize);
			unsigned int Offset = (Index % PageSize) * CoreKRSM_OrderSize + Slot;
			if (Page.KeySpace == nullptr || Offset >= GetEleOrderSize(Page)) return nullptr;
			return &GetEleOrder(Page, Offset);
		}

		// 管理器本体重建：管理器非持久化，按字典登记键重构页结构，并把旧
		// Dll/UMap 槽以视图继承（旧本体不释放，继承视图保持有效）。
		static bool CoreKRSRebuildManagerBody(Element& Domain)
		{
			using namespace CoreKRSManager_Struct;
			Element& OldManager = GetEleOrder(Domain, Environment::CoreKRSManager);
			Element& Dictionaries = GetEleOrder(Domain, Environment::CoreKRSDictionaries);
			Element NewManager;
			NewCoreKRSManagerFunction(EmptyElement, NewManager);
			bool Ok = false;
			try { Ok = DictionariesConstructCoreKRSManagerFunction(Dictionaries, NewManager); }
			catch (Element&) { Ok = false; }
			if (!Ok) {
				ReleaseCoreKRSManagerFunction(EmptyElement, NewManager);
				return false;
			}
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			Element BoolElement;
			NewBoolElementFunction(EmptyElement, BoolElement);
			unsigned int NewEnd = GetUIntElement(GetEleOrder(GetEleOrder(NewManager, CoreKRSM_Parameter), CoreKRSM_End));
			unsigned int OldEnd = GetUIntElement(GetEleOrder(GetEleOrder(OldManager, CoreKRSM_Parameter), CoreKRSM_End));
			for (unsigned int NI = 0; NI < NewEnd; NI++) {
				Element* NewSI = CoreKRSManagerSlotRef(NewManager, NI, CoreKRSM_SuperIndex);
				if (NewSI == nullptr || NullElementSetTest(*NewSI, NullElementSet)) continue;
				for (unsigned int OI = 0; OI < OldEnd; OI++) {
					Element* OldSI = CoreKRSManagerSlotRef(OldManager, OI, CoreKRSM_SuperIndex);
					if (OldSI == nullptr || NullElementSetTest(*OldSI, NullElementSet)) continue;
					GetEleOrder(ParaPair, 0) |= *NewSI;
					GetEleOrder(ParaPair, 1) |= *OldSI;
					ElementEqualFunction(ParaPair, BoolElement);
					if (!GetBoolElement(BoolElement)) continue;
					for (unsigned int Sl = 1; Sl < CoreKRSM_OrderSize; Sl++) {
						Element* NewSlot = CoreKRSManagerSlotRef(NewManager, NI, Sl);
						Element* OldSlot = CoreKRSManagerSlotRef(OldManager, OI, Sl);
						if (NewSlot != nullptr && OldSlot != nullptr) {
							*NewSlot |= *OldSlot;
						}
					}
					break;
				}
			}
			ReleaseElementFunction(EmptyElement, BoolElement);
			ReleaseElementFunction(EmptyElement, ParaPair);
			OldManager &= NewManager;
			CoreKRSMountTrace("[MNT] manager-rebuild end=%u\n", NewEnd);
			fflush(stderr);
			return true;
		}

		// 重建 SEH 薄壳：坏页/悬空槽导致的 AV 收敛为重建失败，挂载继续走
		// 既有守卫回落，而不是让外层 op 直接 ensure-ctx 失败。
		__declspec(noinline) static bool CoreKRSRebuildDictionariesSafe(Element& Domain)
		{
			__try { return CoreKRSRebuildDictionariesBody(Domain); }
			__except (EXCEPTION_EXECUTE_HANDLER) {
				CoreKRSMountTrace("[MNT] rebuild-av code=0x%08X\n", GetExceptionCode());
				fflush(stderr);
				return false;
			}
		}

		__declspec(noinline) static bool CoreKRSRebuildManagerSafe(Element& Domain)
		{
			__try { return CoreKRSRebuildManagerBody(Domain); }
			__except (EXCEPTION_EXECUTE_HANDLER) {
				CoreKRSMountTrace("[MNT] manager-rebuild-av code=0x%08X\n", GetExceptionCode());
				fflush(stderr);
				return false;
			}
		}

		static bool CoreKRSExtendContextObjectEnd(Element& Domain, Element& ContextSuperIndex,
			Element& LibFolder, unsigned int ObjUInt, unsigned int NewEndUInt)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			GetUIntElement(UIntElement) = ObjUInt;
			Element ObjSI;
			UIntToSuperIndexFunction(UIntElement, ObjSI);
			Element Object;
			CoreKRSContextReadObject(Domain, ContextSuperIndex, ObjSI, Object);
			ReleaseElementFunction(EmptyElement, ObjSI);
			if (NullElementSetTest(Object, NullElementSet)) {
				ReleaseElementFunction(EmptyElement, UIntElement);
				return false;
			}

			Element Quality;
			// 本库语境对象的槽位属本库超索引域——用可调基址（调用方切换
			// KRSIntentionalityISIOffset 为库基址；内核调用时其默认=ISIOffset 等价）。
			GetUIntElement(UIntElement) = KRSIntentionalityISIOffset +
				IntentionalitySuperIndex::CannedData;
			UIntToSuperIndexFunction(UIntElement, Quality);
			Element Index;
			CoreKRSEnsureSlot(Quality, Object, Index);
			ReleaseElementFunction(EmptyElement, Quality);

			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			Element OldMat;
			GetEleOrder(ParaPair, 0) |= Index;
			GetEleOrder(ParaPair, 1) |= Object;
			GetIntentionalityObjectFunction(ParaPair, OldMat);

			bool Ok = false;
			if (!NullElementSetTest(OldMat, NullElementSet)) {
				Element NewEndSI;
				GetUIntElement(UIntElement) = NewEndUInt;
				UIntToSuperIndexFunction(UIntElement, NewEndSI);

				char* Cur = OldMat.KeySpace + sizeof(unsigned int);
				char* LastElem = Cur;
				while (Cur + sizeof(unsigned int) <= OldMat.KeySpace + OldMat.Size) {
					LastElem = Cur;
					Cur += sizeof(unsigned int) + *(unsigned int*)Cur;
				}
				if (LastElem != OldMat.KeySpace + sizeof(unsigned int)) {
					unsigned int HeadLen =
						(unsigned int)(LastElem - (OldMat.KeySpace + sizeof(unsigned int)));
					GetUIntElement(UIntElement) =
						sizeof(unsigned int) + HeadLen + sizeof(unsigned int) + NewEndSI.Size;
					Element NewMat;
					ResizeElementFunction(UIntElement, NewMat);
					memcpy_s(NewMat.KeySpace, sizeof(unsigned int),
						OldMat.KeySpace, sizeof(unsigned int));
					memcpy_s(NewMat.KeySpace + sizeof(unsigned int), HeadLen,
						OldMat.KeySpace + sizeof(unsigned int), HeadLen);
					char* Tail = NewMat.KeySpace + sizeof(unsigned int) + HeadLen;
					*(unsigned int*)Tail = NewEndSI.Size;
					memcpy_s(Tail + sizeof(unsigned int), NewEndSI.Size,
						NewEndSI.KeySpace, NewEndSI.Size);
					GetEleOrder(ParaPair, 0) |= Index;
					GetEleOrder(ParaPair, 1) &= NewMat;
					PutIntentionalityObjectFunction(ParaPair, Object);
					Element MInfoE;
					if (ReadKRSMergedFileDictionariesFunction(ContextSuperIndex, MInfoE)) {
						Ok = true;
						ZeroElementFunction(EmptyElement, GetEleOrder(MInfoE, 0));
						ZeroElementFunction(EmptyElement, GetEleOrder(MInfoE, 1));
						ReleaseElementFunction(EmptyElement, MInfoE);
					}
					else {
						Ok = CoreKRSWriteObjectToFolder(LibFolder, ObjUInt, Object);
					}
				}
				ReleaseElementFunction(EmptyElement, NewEndSI);
			}
			ReleaseElementFunction(EmptyElement, OldMat);
			ZeroElementFunction(EmptyElement, Object);
			ReleaseElementFunction(EmptyElement, ParaPair);
			ReleaseElementFunction(EmptyElement, Index);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return Ok;
		}

		// ISID 结构末区间末 SI 改写（内存结构：ISID_Order=[count,st1,en1,...]）。
		static void CoreKRSIsidExtendEnd(Element& ISID, unsigned int NewEndUInt)
		{
			using namespace IntentionalitySuperIndexDictionaries_Struct;
			Element& Order = GetEleOrder(ISID, ISID_Order);
			unsigned int Sz = GetEleOrderSize(Order);
			if (Sz < 3) return;
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			GetUIntElement(UIntElement) = NewEndUInt;
			Element NewEnd;
			UIntToSuperIndexFunction(UIntElement, NewEnd);
			Element& Last = GetEleOrder(Order, Sz - 1);
			ReleaseElementFunction(EmptyElement, Last);
			Last &= NewEnd;
			ReleaseElementFunction(EmptyElement, UIntElement);
		}

		// 库语境对象落盘：{Ctx, ISID} → UpdateIntentionalitySuperIndexDictionaries。
		static void CoreKRSLibPersistObjects(Element& Domain, Element& ContextSuperIndex,
			Element& ISID)
		{
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			GetEleOrder(ParaPair, 0) |= ContextSuperIndex;
			GetEleOrder(ParaPair, 1) |= ISID;
			try {
				UpdateIntentionalitySuperIndexDictionariesFunction(ParaPair,
					GetEleOrder(Domain, Environment::EES));
			}
			catch (Element&) {
			}
			ReleaseElementFunction(EmptyElement, ParaPair);
		}
	}

	// 非交互式挂载：Range[0] = 登记项超索引(UInt)。登记未挂载项执行
	// 依赖优先挂载 + 语境记录刷新 + 字典落盘；已挂载/未登记者直接回报状态。
	bool CoreKRSMountServiceFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndex;
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		CoreKRSMountTrace("[MNT] enter\n"); fflush(stderr);

		// 先按持久化字典流重建内存页结构，再查登记状态——孤儿登记也必须
		// 落在重建后的页上，不能继续写旧页/悬空槽。
		CoreKRSRebuildDictionariesSafe(Domain);
		CoreKRSRebuildManagerSafe(Domain);

		Element& Dictionaries = GetEleOrder(Domain, Environment::CoreKRSDictionaries);
		Element& Manager = GetEleOrder(Domain, Environment::CoreKRSManager);

		Element EntrySuperIndex;
		UIntToSuperIndexFunction(GetEleOrder(Range, 0), EntrySuperIndex);

		// 登记确认
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element Index;
		NewUIntElementFunction(EmptyElement, Index);
		GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
		GetEleOrder(ParaPair, 1) |= Manager;
		SelectCoreKRSManagerFunction(ParaPair, Index);
		bool Registered = GetUIntElement(Index) != UINT_MAX;
		CoreKRSMountTrace("[MNT] reg=%d\n", Registered?1:0); fflush(stderr);
		ReleaseElementFunction(EmptyElement, Index);
		if (!Registered) {
			// 游离登记项自愈：对象存在且含启动信息槽但不在管理器序中
			// （历史注销残留/字典丢失）→ 补登记入字典+管理器后走正常挂载。
			bool Orphan = false;
			{
				// 语境内登记对象已被注销清空为空壳，判定须按
				// KRS_Base\<EntryU>.txt 文件对象是否含启动信息槽。
				Element FAddr0, FObj0;
				ZeroElementFunction(EmptyElement, FAddr0);
				ZeroElementFunction(EmptyElement, FObj0);
				try {
					Element KFold0, KStr0, RelStr0, RelE0;
					NewStringFunction(EmptyElement, KStr0);
					GetStringElement(KStr0) = "..\\..\\KRS\\KRS_Base\\";
					StringToStreamFunction(KStr0, KFold0);
					ReleaseStringFunction(EmptyElement, KStr0);
					NewStringFunction(EmptyElement, RelStr0);
					GetStringElement(RelStr0) =
						std::to_string(GetUIntElement(GetEleOrder(Range, 0))) + ".txt";
					StringToStreamFunction(RelStr0, RelE0);
					ReleaseStringFunction(EmptyElement, RelStr0);
					CoreKRSJoinFileAddress(KFold0, RelE0, FAddr0);
					ReleaseElementFunction(EmptyElement, RelE0);
					ReleaseElementFunction(EmptyElement, KFold0);
				if (CoreKRSReadFileObject(FAddr0, FObj0)) {
						Element QSIE;
						{
							Element UIntE2;
							NewUIntElementFunction(EmptyElement, UIntE2);
							GetUIntElement(UIntE2) = ISIOffset + CoreKRSDExecuteInformation;
							UIntToSuperIndexFunction(UIntE2, QSIE);
							ReleaseElementFunction(EmptyElement, UIntE2);
						}
						Element QCanned;
						{
							Element UIntE3;
							NewUIntElementFunction(EmptyElement, UIntE3);
							GetUIntElement(UIntE3) = ISIOffset + CannedData;
							UIntToSuperIndexFunction(UIntE3, QCanned);
							ReleaseElementFunction(EmptyElement, UIntE3);
						}
						Element& Pairs = GetEleOrder(FObj0, 0);
						for (unsigned int PI = 0; PI < GetEleOrderSize(Pairs); PI++) {
							Element& QE = GetEleOrder(GetEleOrder(Pairs, PI), 0);
							if (QE.KeySpace != nullptr && QSIE.KeySpace != nullptr &&
								QE.Size == QSIE.Size &&
								memcmp(QE.KeySpace, QSIE.KeySpace, QSIE.Size) == 0) {
											Orphan = true;
								break;
							}
						}
						ReleaseElementFunction(EmptyElement, QCanned);
						ReleaseElementFunction(EmptyElement, QSIE);
					}
				}
				catch (Element&) {
				}
				if (!NullElementSetTest(FObj0, NullElementSet)) {
					ReleaseIntentionalityObjectFunction(EmptyElement, FObj0);
				}
				ReleaseElementFunction(EmptyElement, FAddr0);
			}
			// 数据化登记项：登记字典 StartupInfo 槽有记录而管理器未登记 = 游离。
			if (!Orphan) {
				Element RecProbe;
				if (CoreKRSReadEntryStartupRecord(Domain, EntrySuperIndex, RecProbe)) {
					Orphan = true;
					ReleaseElementFunction(EmptyElement, RecProbe);
				}
			}
			CoreKRSMountTrace("[MNT] orphan=%d\n", Orphan ? 1 : 0); fflush(stderr);
			if (Orphan) {
				// 字典/管理器可能一侧已含该项（历史半登记）：先判定字典侧，
				// 缺失才补登记；管理器侧仍按 Select 结果补登。两侧都在重建
				// 后的合法页结构上执行，重复登记异常按幂等命中处理。
				bool DictHas = CoreKRSDictionaryEntryExists(Dictionaries, EntrySuperIndex);
				CoreKRSMountTrace("[MNT] dict-has=%d\n", DictHas ? 1 : 0); fflush(stderr);
				if (!DictHas) {
					try { LoginCoreKRSDictionariesFunction(EntrySuperIndex, Dictionaries); }
					catch (Element&) { }
					DictHas = CoreKRSDictionaryEntryExists(Dictionaries, EntrySuperIndex);
				}
				try { LoginCoreKRSManagerFunction(EntrySuperIndex, Manager); }
				catch (Element&) { }
				NewUIntElementFunction(EmptyElement, Index);
				GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
				GetEleOrder(ParaPair, 1) |= Manager;
				SelectCoreKRSManagerFunction(ParaPair, Index);
				Registered = GetUIntElement(Index) != UINT_MAX && DictHas;
				CoreKRSMountTrace("[MNT] reg-heal=%d dict=%d\n", Registered ? 1 : 0, DictHas ? 1 : 0);
				fflush(stderr);
				ReleaseElementFunction(EmptyElement, Index);
				if (Registered) {
					Element KFolder;
					Element KStr;
					NewStringFunction(EmptyElement, KStr);
					GetStringElement(KStr) = "..\\..\\KRS\\KRS_Base\\";
					StringToStreamFunction(KStr, KFolder);
					ReleaseStringFunction(EmptyElement, KStr);
					CoreKRSWriteDictionariesObjectSafe(Domain, KFolder);
					ReleaseElementFunction(EmptyElement, KFolder);
				}
			}
		}


		bool Mounted = false;
		if (Registered) {
			Element ContextSI;
			CoreKRSMountTrace("[MNT] r1\n"); fflush(stderr);
			if (CoreKRSEntryContextSISafe(Domain, EntrySuperIndex, ContextSI)) {
				CoreKRSMountTrace("[MNT] r2-have\n"); fflush(stderr);
				Mounted = true;
				ZeroElementFunction(EmptyElement, ContextSI);
			}
			else {
				CoreKRSMountTrace("[MNT] r3-need\n"); fflush(stderr);
				Element VisitedOrder;
				CoreKRSEnsureKRSContextDependFirst(Domain, EntrySuperIndex,
					Dictionaries, VisitedOrder);
				CoreKRSMountTrace("[MNT] r4-ensured\n"); fflush(stderr);
				for (unsigned int I = 0; I < GetEleOrderSize(VisitedOrder); I++) {
					ReleaseElementFunction(EmptyElement, GetEleOrder(VisitedOrder, I));
				}
				ReleaseElementFunction(EmptyElement, VisitedOrder);
				CoreKRSMountTrace("[MNT] r5-record\n"); fflush(stderr);
				CoreKRSRecordDictionariesContext(Domain, Dictionaries);
				CoreKRSMountTrace("[MNT] r6-recorded\n"); fflush(stderr);
				Mounted = CoreKRSEntryContextSISafe(Domain, EntrySuperIndex, ContextSI);
				CoreKRSMountTrace("[MNT] r7-reread\n"); fflush(stderr);
				ZeroElementFunction(EmptyElement, ContextSI);

				Element KernelFolder;
				Element Str;
				NewStringFunction(EmptyElement, Str);
				GetStringElement(Str) = "..\\..\\KRS\\KRS_Base\\";
				StringToStreamFunction(Str, KernelFolder);
				ReleaseStringFunction(EmptyElement, Str);
				CoreKRSMountTrace("[MNT] r7b-prewrite\n"); fflush(stderr);
				CoreKRSWriteDictionariesObjectSafe(Domain, KernelFolder);
				CoreKRSMountTrace("[MNT] r8-written\n"); fflush(stderr);
				ReleaseElementFunction(EmptyElement, KernelFolder);
			}
		}

		if (GetEleOrderSize(Range) >= 2 && GetEleOrder(Range, 1).KeySpace != nullptr) {
			GetBoolElement(GetEleOrder(Range, 1)) = Registered && Mounted;
		}
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, EntrySuperIndex);
		return true;
	}

	// 非交互式意向性对象操作：Range = {Op UInt, EntrySI UInt, ObjSI UInt,
	// QualitySI UInt, Data流, Out UInt}。
	//   Op1 新建对象：ISID 顶+1 分配 SI → 空对象注入库语境（Data 非空写 ShowStream）
	//      → ISID/语境对象/结构末区间扩展 → 库落盘 → Out=新SI；
	//   Op2 删除对象：库语境摘除 → 库落盘；
	//   Op3 置槽材料：Quality 槽写 Data 流 → 库落盘；
	//   Op4 删槽：按 Quality 定位槽序移除 → 库落盘。
	// 库文件夹与链对象保留；登记/语境结构不受影响。
	// ===== 跨库质性引用 =====
	// Range = {当前库登记项SI, 目标库指示SI(登记项或库内对象), 目标对象SI}
	//   → Range[3] 回填目标对象的真实全局超索引。
	// 语义：目标库在当前库 DependOrder 中定位依赖序索引（缺失则登记依赖并
	// 持久化）；引用以目标对象的全局超索引直接落盘——同一远端对象永远只有
	// 唯一引用形态（真实 SI），不再分配本库符号占位对象，天然去重。
	namespace {
		static bool CoreKRSDecodeCrossSymbolBlob(const char* Data, unsigned int Size,
			unsigned int& OutKRSU, unsigned int& OutObjU)
		{
			if (Data == nullptr || Size < 10) return false;
			unsigned int L1 = *(const unsigned int*)Data;
			if (L1 == 0 || L1 > 4 || 4u + L1 + 4u > Size) return false;
			unsigned int L2 = *(const unsigned int*)(Data + 4u + L1);
			if (L2 == 0 || L2 > 4 || 8u + L1 + L2 != Size) return false;
			Element B1, B2, U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = L1;
			ResizeElementFunction(U, B1);
			memcpy(B1.KeySpace, Data + 4u, L1);
			GetUIntElement(U) = L2;
			ResizeElementFunction(U, B2);
			memcpy(B2.KeySpace, Data + 8u + L1, L2);
			bool Ok = SuperIndexToUIntFunction(B1, U);
			if (Ok) OutKRSU = GetUIntElement(U);
			if (Ok) Ok = SuperIndexToUIntFunction(B2, U);
			if (Ok) OutObjU = GetUIntElement(U);
			ReleaseElementFunction(EmptyElement, B2);
			ReleaseElementFunction(EmptyElement, B1);
			ReleaseElementFunction(EmptyElement, U);
			return Ok;
		}

		static void CoreKRSEncodeCrossSymbolBlob(unsigned int TargetKRSU, unsigned int TargetObjU,
			Element& OutBlob)
		{
			Element U, S1, S2;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = TargetKRSU;
			UIntToSuperIndexFunction(U, S1);
			GetUIntElement(U) = TargetObjU;
			UIntToSuperIndexFunction(U, S2);
			unsigned int Total = 8u + S1.Size + S2.Size;
			GetUIntElement(U) = Total;
			ResizeElementFunction(U, OutBlob);
			*(unsigned int*)OutBlob.KeySpace = S1.Size;
			memcpy(OutBlob.KeySpace + 4u, S1.KeySpace, S1.Size);
			*(unsigned int*)(OutBlob.KeySpace + 4u + S1.Size) = S2.Size;
			memcpy(OutBlob.KeySpace + 8u + S1.Size, S2.KeySpace, S2.Size);
			ReleaseElementFunction(EmptyElement, S2);
			ReleaseElementFunction(EmptyElement, S1);
			ReleaseElementFunction(EmptyElement, U);
		}

		static bool CoreKRSReadContextSymbolTableView(Element& EES, unsigned int ContextU,
			unsigned int& OutSymTabU, Element& OutSymTabView)
		{
			ZeroElementFunction(EmptyElement, OutSymTabView);
			OutSymTabU = 0;
			if (ContextU == 0 || NullElementSetTest(EES, NullElementSet)) return false;

			Element U, CtxSI, Obj4SI, HookQSI, Para3, Pair, Idx, Obj4;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = ContextU;
			UIntToSuperIndexFunction(U, CtxSI);
			GetUIntElement(U) = IntentionalitySuperIndex::ShowStream; // 0-based slot 4
			UIntToSuperIndexFunction(U, Obj4SI);
			GetUIntElement(U) = IntentionalitySuperIndex::CoreKRSCrossSymbolHook; // 0x8100
			UIntToSuperIndexFunction(U, HookQSI);

			GetUIntElement(U) = 3;
			UIntNewElementOrderFunction(U, Para3);
			GetEleOrder(Para3, 0) |= CtxSI;
			GetEleOrder(Para3, 1) |= Obj4SI;
			GetEleOrder(Para3, 2) |= EES;
			try { ReadElementEnvironmentSearcherFunction(Para3, Obj4); }
			catch (...) { ZeroElementFunction(EmptyElement, Obj4); }
			ZeroElementFunction(EmptyElement, GetEleOrder(Para3, 1));

			auto IsIntentObjShape = [](Element& E) -> bool {
				return E.KeySpace != nullptr &&
					ElementOrderSetTest(E, ElementOrderSet) &&
					GetEleOrderSize(E) >= 1 &&
					ElementOrderSetTest(GetEleOrder(E, 0), ElementOrderSet);
			};

			bool Found = false;
			if (IsIntentObjShape(Obj4)) {
				NewOrderedPairFunction(EmptyElement, Pair);
				NewUIntElementFunction(EmptyElement, Idx);
				GetEleOrder(Pair, 0) |= HookQSI;
				GetEleOrder(Pair, 1) |= Obj4;
				SelectIntentionalityObjectFunction(Pair, Idx);
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
				if (GetUIntElement(Idx) != UINT_MAX) {
					Element SymTabSIView;
					GetEleOrder(Pair, 0) |= Idx;
					ReadIntentionalityObjectFunction(Pair, SymTabSIView);
					ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
					if (SymTabSIView.KeySpace != nullptr && SymTabSIView.Size >= 1 && SymTabSIView.Size <= 4 &&
						SuperIndexToUIntFunction(SymTabSIView, U)) {
						OutSymTabU = GetUIntElement(U);
						GetEleOrder(Para3, 1) |= SymTabSIView;
						try { ReadElementEnvironmentSearcherFunction(Para3, OutSymTabView); }
						catch (...) { ZeroElementFunction(EmptyElement, OutSymTabView); }
						ZeroElementFunction(EmptyElement, GetEleOrder(Para3, 1));
						Found = IsIntentObjShape(OutSymTabView);
						if (!Found) ZeroElementFunction(EmptyElement, OutSymTabView);
					}
					ZeroElementFunction(EmptyElement, SymTabSIView);
				}
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
				ReleaseElementFunction(EmptyElement, Idx);
				ReleaseElementFunction(EmptyElement, Pair);
			}
			ZeroElementFunction(EmptyElement, Obj4);
			ZeroElementFunction(EmptyElement, GetEleOrder(Para3, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(Para3, 2));
			ReleaseElementFunction(EmptyElement, Para3);
			ReleaseElementFunction(EmptyElement, HookQSI);
			ReleaseElementFunction(EmptyElement, Obj4SI);
			ReleaseElementFunction(EmptyElement, CtxSI);
			ReleaseElementFunction(EmptyElement, U);
			return Found;
		}
	}

	bool CoreKRSResolveCrossSymbolInContext(Element& EES, unsigned int ContextU,
		unsigned int LocalSymU, unsigned int& OutTargetKRSU, unsigned int& OutTargetObjU)
	{
		OutTargetKRSU = 0;
		OutTargetObjU = 0;
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		unsigned int SymTabU = 0;
		Element SymTabView;
		if (!CoreKRSReadContextSymbolTableView(EES, ContextU, SymTabU, SymTabView)) {
			return false;
		}
		Element U, KeySI, Pair, Idx;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = LocalSymU;
		UIntToSuperIndexFunction(U, KeySI);
		NewOrderedPairFunction(EmptyElement, Pair);
		NewUIntElementFunction(EmptyElement, Idx);
		GetEleOrder(Pair, 0) |= KeySI;
		GetEleOrder(Pair, 1) |= SymTabView;
		SelectIntentionalityObjectFunction(Pair, Idx);
		ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
		bool Ok = false;
		if (GetUIntElement(Idx) != UINT_MAX) {
			Element MatView;
			GetEleOrder(Pair, 0) |= Idx;
			ReadIntentionalityObjectFunction(Pair, MatView);
			Ok = CoreKRSDecodeCrossSymbolBlob(MatView.KeySpace, MatView.Size, OutTargetKRSU, OutTargetObjU);
			ZeroElementFunction(EmptyElement, MatView);
		}
		ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
		ZeroElementFunction(EmptyElement, SymTabView);
		ReleaseElementFunction(EmptyElement, Idx);
		ReleaseElementFunction(EmptyElement, Pair);
		ReleaseElementFunction(EmptyElement, KeySI);
		ReleaseElementFunction(EmptyElement, U);
		return Ok;
	}

	bool CoreKRSFindLocalSymbolForTargetInContext(Element& EES, unsigned int ContextU,
		unsigned int TargetKRSU, unsigned int TargetObjU, unsigned int& OutLocalSymU)
	{
		OutLocalSymU = 0;
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		unsigned int SymTabU = 0;
		Element SymTabView;
		if (!CoreKRSReadContextSymbolTableView(EES, ContextU, SymTabU, SymTabView)) {
			return false;
		}
		bool Found = false;
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		Element& Pairs = GetEleOrder(SymTabView, 0);
		for (unsigned int I = 0; I < GetEleOrderSize(Pairs); ++I) {
			Element& Pr = GetEleOrder(Pairs, I);
			if (GetEleOrderSize(Pr) < 2) continue;
			Element& PQ = GetEleOrder(Pr, 0);
			Element& PM = GetEleOrder(Pr, 1);
			unsigned int KU = 0, OU = 0;
			if (CoreKRSDecodeCrossSymbolBlob(PM.KeySpace, PM.Size, KU, OU) &&
				KU == TargetKRSU && OU == TargetObjU &&
				SuperIndexToUIntFunction(PQ, U)) {
				OutLocalSymU = GetUIntElement(U);
				Found = true;
				break;
			}
		}
		ReleaseElementFunction(EmptyElement, U);
		ZeroElementFunction(EmptyElement, SymTabView);
		return Found;
	}

	bool CoreKRSResolveKRSContextUInt(Element& Domain, unsigned int TargetKRSU,
		unsigned int& OutContextU)
	{
		OutContextU = 0;
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		if (TargetKRSU == IntentionalitySuperIndex::CoreKRSBaseAnchorUid) {
			Element& CoreCtx = GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
			if (SuperIndexSetTest(CoreCtx, SuperIndexSet) && SuperIndexToUIntFunction(CoreCtx, U)) {
				OutContextU = GetUIntElement(U);
			}
			ReleaseElementFunction(EmptyElement, U);
			return OutContextU != 0;
		}
		Element EntrySI, Pair, CtxView;
		GetUIntElement(U) = TargetKRSU;
		UIntToSuperIndexFunction(U, EntrySI);
		NewOrderedPairFunction(EmptyElement, Pair);
		GetEleOrder(Pair, 0) |= EntrySI;
		GetEleOrder(Pair, 1) |= GetEleOrder(Domain, Environment::CoreKRSDictionaries);
		try { ReadCoreKRSDictionariesContextFunction(Pair, CtxView); }
		catch (...) { ZeroElementFunction(EmptyElement, CtxView); }
		ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
		if (!NullElementSetTest(CtxView, NullElementSet) &&
			SuperIndexSetTest(CtxView, SuperIndexSet) &&
			SuperIndexToUIntFunction(CtxView, U)) {
			OutContextU = GetUIntElement(U);
		}
		ZeroElementFunction(EmptyElement, CtxView);
		ReleaseElementFunction(EmptyElement, Pair);
		ReleaseElementFunction(EmptyElement, EntrySI);
		ReleaseElementFunction(EmptyElement, U);
		return OutContextU != 0;
	}

	bool CoreKRSInternCrossSymbolInEntry(Element& Domain, unsigned int EntryU,
		unsigned int TargetKRSU, unsigned int TargetObjU, unsigned int& OutLocalSymU)
	{
		OutLocalSymU = 0;
		if (EntryU == 0 || TargetKRSU == 0) return false;
		if (EntryU == TargetKRSU) {
			OutLocalSymU = TargetObjU;
			return true;
		}
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		unsigned int CtxU = 0;
		if (!CoreKRSResolveKRSContextUInt(Domain, EntryU, CtxU) || CtxU == 0) {
			return false;
		}
		Element& EES = GetEleOrder(Domain, Environment::EES);
		if (CoreKRSFindLocalSymbolForTargetInContext(EES, CtxU, TargetKRSU, TargetObjU, OutLocalSymU)) {
			return true;
		}

		// Ensure Symbol Table local object exists (hooked on Object 4 slot 0x8100)
		unsigned int SymTabU = 0;
		unsigned int MaxSymU = IntentionalitySuperIndex::CoreKRSCrossSymbolBase - 1u;
		{
			Element SymTabView;
			if (CoreKRSReadContextSymbolTableView(EES, CtxU, SymTabU, SymTabView)) {
				Element U;
				NewUIntElementFunction(EmptyElement, U);
				Element& Pairs = GetEleOrder(SymTabView, 0);
				for (unsigned int I = 0; I < GetEleOrderSize(Pairs); ++I) {
					Element& PQ = GetEleOrder(GetEleOrder(Pairs, I), 0);
					if (SuperIndexToUIntFunction(PQ, U)) {
						unsigned int V = GetUIntElement(U);
						if (V >= IntentionalitySuperIndex::CoreKRSCrossSymbolBase &&
							V < IntentionalitySuperIndex::CoreKRSCrossSymbolEnd &&
							V > MaxSymU) {
							MaxSymU = V;
						}
					}
				}
				ReleaseElementFunction(EmptyElement, U);
				ZeroElementFunction(EmptyElement, SymTabView);
			}
		}

		if (SymTabU == 0) {
			// Create Symbol Table object via CoreKRSObjectOpServiceFunction(Op=1)
			Element P, U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 6;
			UIntNewElementOrderFunction(U, P);
			NewUIntElementFunction(EmptyElement, GetEleOrder(P, 0)); GetUIntElement(GetEleOrder(P, 0)) = 1u;
			NewUIntElementFunction(EmptyElement, GetEleOrder(P, 1)); GetUIntElement(GetEleOrder(P, 1)) = EntryU;
			NewUIntElementFunction(EmptyElement, GetEleOrder(P, 2)); GetUIntElement(GetEleOrder(P, 2)) = 0u;
			NewUIntElementFunction(EmptyElement, GetEleOrder(P, 3)); GetUIntElement(GetEleOrder(P, 3)) = 0u;
			const char* Nm = "CrossSymbolTable";
			GetUIntElement(U) = (unsigned int)strlen(Nm) + 1u;
			ResizeElementFunction(U, GetEleOrder(P, 4));
			memcpy(GetEleOrder(P, 4).KeySpace, Nm, strlen(Nm) + 1u);
			NewUIntElementFunction(EmptyElement, GetEleOrder(P, 5)); GetUIntElement(GetEleOrder(P, 5)) = 0u;
			bool Created = CoreKRSObjectOpServiceFunction(Domain, P);
			SymTabU = GetUIntElement(GetEleOrder(P, 5));
			for (unsigned int I = 0; I < 6; ++I) ReleaseElementFunction(EmptyElement, GetEleOrder(P, I));
			ReleaseElementFunction(EmptyElement, P);
			ReleaseElementFunction(EmptyElement, U);
			if (!Created || SymTabU == 0) return false;

			// Hook 0x8100 -> SI(SymTabU) on Object 4 via Op=3 (Mode=2 SI)
			Element P2, U2;
			NewUIntElementFunction(EmptyElement, U2);
			GetUIntElement(U2) = 7;
			UIntNewElementOrderFunction(U2, P2);
			NewUIntElementFunction(EmptyElement, GetEleOrder(P2, 0)); GetUIntElement(GetEleOrder(P2, 0)) = 3u;
			NewUIntElementFunction(EmptyElement, GetEleOrder(P2, 1)); GetUIntElement(GetEleOrder(P2, 1)) = EntryU;
			NewUIntElementFunction(EmptyElement, GetEleOrder(P2, 2)); GetUIntElement(GetEleOrder(P2, 2)) = IntentionalitySuperIndex::ShowStream;
			NewUIntElementFunction(EmptyElement, GetEleOrder(P2, 3)); GetUIntElement(GetEleOrder(P2, 3)) = IntentionalitySuperIndex::CoreKRSCrossSymbolHook;
			GetUIntElement(U2) = 1; ResizeElementFunction(U2, GetEleOrder(P2, 4)); GetEleOrder(P2, 4).KeySpace[0] = 0;
			NewUIntElementFunction(EmptyElement, GetEleOrder(P2, 5)); GetUIntElement(GetEleOrder(P2, 5)) = 2u;
			NewUIntElementFunction(EmptyElement, GetEleOrder(P2, 6)); GetUIntElement(GetEleOrder(P2, 6)) = SymTabU;
			CoreKRSObjectOpServiceFunction(Domain, P2);
			for (unsigned int I = 0; I < 7; ++I) ReleaseElementFunction(EmptyElement, GetEleOrder(P2, I));
			ReleaseElementFunction(EmptyElement, P2);
			ReleaseElementFunction(EmptyElement, U2);
		}

		unsigned int NewSymU = MaxSymU + 1u;
		Element Blob, P3, U3;
		CoreKRSEncodeCrossSymbolBlob(TargetKRSU, TargetObjU, Blob);
		NewUIntElementFunction(EmptyElement, U3);
		GetUIntElement(U3) = 7;
		UIntNewElementOrderFunction(U3, P3);
		NewUIntElementFunction(EmptyElement, GetEleOrder(P3, 0)); GetUIntElement(GetEleOrder(P3, 0)) = 3u;
		NewUIntElementFunction(EmptyElement, GetEleOrder(P3, 1)); GetUIntElement(GetEleOrder(P3, 1)) = EntryU;
		NewUIntElementFunction(EmptyElement, GetEleOrder(P3, 2)); GetUIntElement(GetEleOrder(P3, 2)) = SymTabU;
		NewUIntElementFunction(EmptyElement, GetEleOrder(P3, 3)); GetUIntElement(GetEleOrder(P3, 3)) = NewSymU;
		GetEleOrder(P3, 4) &= Blob;
		NewUIntElementFunction(EmptyElement, GetEleOrder(P3, 5)); GetUIntElement(GetEleOrder(P3, 5)) = 0u;
		NewUIntElementFunction(EmptyElement, GetEleOrder(P3, 6)); GetUIntElement(GetEleOrder(P3, 6)) = 0u;
		bool PutOk = CoreKRSObjectOpServiceFunction(Domain, P3);
		for (unsigned int I = 0; I < 7; ++I) ReleaseElementFunction(EmptyElement, GetEleOrder(P3, I));
		ReleaseElementFunction(EmptyElement, P3);
		ReleaseElementFunction(EmptyElement, U3);
		if (!PutOk) return false;

		OutLocalSymU = NewSymU;
		return true;
	}

	bool CoreKRSQualityXrefServiceFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		if (GetEleOrderSize(Range) < 3) return false;
		unsigned int EntryU = GetUIntElement(GetEleOrder(Range, 0));
		unsigned int TargetEntryU = GetUIntElement(GetEleOrder(Range, 1));
		unsigned int TargetObjU = GetUIntElement(GetEleOrder(Range, 2));
		if (EntryU == 0 || TargetEntryU == 0) return false;

		// Ensure dependency recorded if TargetEntryU is a non-kernel plugin KB
		if (TargetEntryU != EntryU && TargetEntryU != IntentionalitySuperIndex::CoreKRSBaseAnchorUid) {
			Element& Dictionaries = GetEleOrder(Domain, Environment::CoreKRSDictionaries);
			Element U, EntrySI, TargetSI, Pair;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = EntryU; UIntToSuperIndexFunction(U, EntrySI);
			GetUIntElement(U) = TargetEntryU; UIntToSuperIndexFunction(U, TargetSI);
			NewOrderedPairFunction(EmptyElement, Pair);
			GetEleOrder(Pair, 0) |= EntrySI;
			GetEleOrder(Pair, 1) |= TargetSI;
			try { LoginCoreKRSDependFunction(Pair, Dictionaries); }
			catch (...) {}
			ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(Pair, 1));
			ReleaseElementFunction(EmptyElement, Pair);
			ReleaseElementFunction(EmptyElement, TargetSI);
			ReleaseElementFunction(EmptyElement, EntrySI);
			ReleaseElementFunction(EmptyElement, U);
		}

		unsigned int LocalSymU = 0;
		if (!CoreKRSInternCrossSymbolInEntry(Domain, EntryU, TargetEntryU, TargetObjU, LocalSymU)) {
			return false;
		}
		if (GetEleOrderSize(Range) > 3) {
			Element SU;
			NewUIntElementFunction(EmptyElement, SU);
			GetUIntElement(SU) = LocalSymU;
			ReleaseElementFunction(EmptyElement, GetEleOrder(Range, 3));
			GetEleOrder(Range, 3) &= SU;
		}
		return true;
	}

	// ===== 质料类型查询（质料类型知识库标注） =====
	// Range = {当前库登记SI, 质性SI, 类型库登记SI, 质料类型SI, UInt型SI, 超索引型SI,
	//   布尔型SI, 文本流型SI} → Range[8]=类型码(0无/1uint/2si/3bool/4text)、
	//   Range[9]=解析出的类型对象SI UInt。
	// 质性对象经本库语境或质性符号表转译（跨域符号→依赖DFS）定位；
	// 其上"质性=质料类型"槽的质料即标注的类型对象（同域SI或符号SI）。
	bool CoreKRSMaterialTypeQueryServiceFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndex;
		using namespace IntentionalitySuperIndexDictionaries_Struct;
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		if (GetEleOrderSize(Range) < 10) return false;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		unsigned int EntryU = GetUIntElement(GetEleOrder(Range, 0));
		unsigned int QU = GetUIntElement(GetEleOrder(Range, 1));
		unsigned int TypeEntryU = GetUIntElement(GetEleOrder(Range, 2));
		unsigned int MatTypeU = GetUIntElement(GetEleOrder(Range, 3));
		unsigned int TypeUs[4] = {
			GetUIntElement(GetEleOrder(Range, 4)), GetUIntElement(GetEleOrder(Range, 5)),
			GetUIntElement(GetEleOrder(Range, 6)), GetUIntElement(GetEleOrder(Range, 7)) };

		Element EntrySI, QSIEle, MatTypeSI;
		GetUIntElement(UIntElement) = EntryU; UIntToSuperIndexFunction(UIntElement, EntrySI);
		GetUIntElement(UIntElement) = QU; UIntToSuperIndexFunction(UIntElement, QSIEle);
		GetUIntElement(UIntElement) = MatTypeU; UIntToSuperIndexFunction(UIntElement, MatTypeSI);
		Element TypeSIs[4];
		for (unsigned int i = 0; i < 4; i++) {
			GetUIntElement(UIntElement) = TypeUs[i];
			UIntToSuperIndexFunction(UIntElement, TypeSIs[i]);
		}
		GetUIntElement(GetEleOrder(Range, 8)) = 0;
		GetUIntElement(GetEleOrder(Range, 9)) = 0;

		Element& Dictionaries = GetEleOrder(Domain, Environment::CoreKRSDictionaries);
		Element ContextSI;
		bool Ok = CoreKRSEntryContextSI(Domain, EntrySI, ContextSI);
		Element ISID, FolderAddress;
		ZeroElementFunction(EmptyElement, ISID);
		ZeroElementFunction(EmptyElement, FolderAddress);
		if (Ok) {
			NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID);
			try { Ok = CoreKRSResolveKRSFile(Domain, EntrySI, ISID, FolderAddress); }
			catch (Element&) { Ok = false; }
		}
		if (!Ok) {
			ReleaseElementFunction(EmptyElement, ISID); ReleaseElementFunction(EmptyElement, FolderAddress);
			ReleaseElementFunction(EmptyElement, EntrySI); ReleaseElementFunction(EmptyElement, QSIEle);
			ReleaseElementFunction(EmptyElement, MatTypeSI); ReleaseElementFunction(EmptyElement, UIntElement);
			for (unsigned int i = 0; i < 4; i++) ReleaseElementFunction(EmptyElement, TypeSIs[i]);
			return false;
		}
		unsigned int SavedISIOff = KRSIntentionalityISIOffset;
		struct ISIOffGuard { unsigned int S; ~ISIOffGuard() { KRSIntentionalityISIOffset = S; } } G{ SavedISIOff };
		{
			Element& O0 = GetEleOrder(ISID, ISID_Order);
			if (GetEleOrderSize(O0) >= 2) {
				SuperIndexToUIntFunction(GetEleOrder(O0, 1), UIntElement);
				KRSIntentionalityISIOffset = GetUIntElement(UIntElement);
			}
		}

		// 本库质性符号表（可能不存在）——用于符号↔{dep,target} 双向解释。
		Element TableSI, TableObj;
		ZeroElementFunction(EmptyElement, TableObj);
		if (CoreKRSReadSymbolTableInstance(Domain, EntrySI, CoreKRSQualitySymbolTable, TableSI))
			CoreKRSReadSymbolTableObject(Domain, ContextSI, TableSI, TableObj);

		Element ParaPair, BoolE;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		NewBoolElementFunction(EmptyElement, BoolE);

		// 符号表键 SI → {dep, targetSI视图}（TargetOut 为视图须 Zero）。
		auto LookupSym = [&](Element& KeySI, unsigned int& DepOut, Element& TargetOut) -> bool {
			if (NullElementSetTest(TableObj, NullElementSet)) return false;
			Element Idx; NewUIntElementFunction(EmptyElement, Idx);
			GetEleOrder(ParaPair, 0) |= KeySI; GetEleOrder(ParaPair, 1) |= TableObj;
			SelectIntentionalityObjectFunction(ParaPair, Idx);
			if (GetUIntElement(Idx) == UINT_MAX) {
				ReleaseElementFunction(EmptyElement, Idx); return false;
			}
			Element MV;
			GetEleOrder(ParaPair, 0) |= Idx; GetEleOrder(ParaPair, 1) |= TableObj;
			ReadIntentionalityObjectFunction(ParaPair, MV);
			ReleaseElementFunction(EmptyElement, Idx);
			bool ok = MV.KeySpace != nullptr && MV.Size > sizeof(unsigned int) &&
				MV.Size <= sizeof(unsigned int) + 4;
			if (ok) {
				DepOut = *(unsigned int*)MV.KeySpace;
				TargetOut.Size = MV.Size - sizeof(unsigned int);
				TargetOut.KeySpace = MV.KeySpace + sizeof(unsigned int);
			}
			ZeroElementFunction(EmptyElement, MV);
			return ok;
		};

		// 质性对象定位：本库语境直读，失败则经统一跨库符号表 <LocalSym> -> <TargetKRS, TargetObj> 定位目标库语境读取（并兼容遗留符号表）。
		Element Obj;
		unsigned int HostCtxU = 0;
		if (SuperIndexToUIntFunction(ContextSI, UIntElement)) HostCtxU = GetUIntElement(UIntElement);
		unsigned int ObjOwnerCtxU = HostCtxU;
		CoreKRSContextReadObject(Domain, ContextSI, QSIEle, Obj);
		if (NullElementSetTest(Obj, NullElementSet) && HostCtxU != 0) {
			unsigned int TargetKRSU = 0, TargetObjU = 0, TargetCtxU = 0;
			if (CoreKRSResolveCrossSymbolInContext(GetEleOrder(Domain, Environment::EES),
				HostCtxU, QU, TargetKRSU, TargetObjU) &&
				CoreKRSResolveKRSContextUInt(Domain, TargetKRSU, TargetCtxU)) {
				Element TCtxSI, TObjSI;
				GetUIntElement(UIntElement) = TargetCtxU; UIntToSuperIndexFunction(UIntElement, TCtxSI);
				GetUIntElement(UIntElement) = TargetObjU; UIntToSuperIndexFunction(UIntElement, TObjSI);
				CoreKRSContextReadObject(Domain, TCtxSI, TObjSI, Obj);
				ObjOwnerCtxU = TargetCtxU;
				ReleaseElementFunction(EmptyElement, TObjSI);
				ReleaseElementFunction(EmptyElement, TCtxSI);
			}
		}
		if (NullElementSetTest(Obj, NullElementSet)) {
			unsigned int Dep0 = 0; Element Tgt0;
			if (LookupSym(QSIEle, Dep0, Tgt0)) {
				Element RD;
				GetUIntElement(UIntElement) = 4; UIntNewElementOrderFunction(UIntElement, RD);
				GetEleOrder(RD, 0) |= Dictionaries;
				GetEleOrder(RD, 1) |= EntrySI;
				GetEleOrder(RD, 2) |= Tgt0;
				GetEleOrder(RD, 3) |= GetEleOrder(Domain, Environment::EES);
				try { ReadCoreKRSDependObjectFunction(RD, Obj); } catch (Element&) {}
				ReleaseElementFunction(EmptyElement, RD);
				ZeroElementFunction(EmptyElement, Tgt0);
			}
		}

		unsigned int TypeU = 0, TypeSIU = 0;
		if (!NullElementSetTest(Obj, NullElementSet)) {
			Element& Pairs = GetEleOrder(Obj, 0);
			for (unsigned int i = 0; i < GetEleOrderSize(Pairs); i++) {
				Element& Pr = GetEleOrder(Pairs, i);
				if (GetEleOrderSize(Pr) < 2) continue;
				Element& PQ = GetEleOrder(Pr, 0);
				Element& PM = GetEleOrder(Pr, 1);
				bool Annot = false;
				unsigned int PQU = 0;
				if (SuperIndexToUIntFunction(PQ, UIntElement)) PQU = GetUIntElement(UIntElement);
				if (TypeEntryU == EntryU || ObjOwnerCtxU == 0) {
					GetEleOrder(ParaPair, 0) |= PQ; GetEleOrder(ParaPair, 1) |= MatTypeSI;
					ElementEqualFunction(ParaPair, BoolE);
					Annot = GetBoolElement(BoolE);
				}
				if (!Annot && ObjOwnerCtxU != 0) {
					unsigned int K1 = 0, O1 = 0;
					if (CoreKRSResolveCrossSymbolInContext(GetEleOrder(Domain, Environment::EES),
						ObjOwnerCtxU, PQU, K1, O1)) {
						if ((TypeEntryU == 0 || K1 == TypeEntryU) && O1 == MatTypeU) Annot = true;
					}
					else if (PQU == MatTypeU) {
						unsigned int TypeCtxU = 0;
						if (TypeEntryU != 0 && CoreKRSResolveKRSContextUInt(Domain, TypeEntryU, TypeCtxU) &&
							TypeCtxU == ObjOwnerCtxU) {
							Annot = true;
						}
					}
				}
				if (!Annot) {
					unsigned int D1 = 0; Element T1;
					if (LookupSym(PQ, D1, T1)) {
						GetEleOrder(ParaPair, 0) |= T1; GetEleOrder(ParaPair, 1) |= MatTypeSI;
						ElementEqualFunction(ParaPair, BoolE);
						Annot = GetBoolElement(BoolE);
						ZeroElementFunction(EmptyElement, T1);
					}
				}
				if (!Annot || PM.KeySpace == nullptr) continue;
				// 命中标注槽——质料即类型对象（同库直读 / 统一跨库符号表解析 / 遗留符号表 / UInt 编码）。
				unsigned int PMU = 0;
				bool PMIsSI = (PM.Size >= 1 && PM.Size <= 4 && SuperIndexToUIntFunction(PM, UIntElement));
				if (PMIsSI) PMU = GetUIntElement(UIntElement);
				if (PMIsSI && ObjOwnerCtxU != 0) {
					unsigned int K2 = 0, O2 = 0;
					if (CoreKRSResolveCrossSymbolInContext(GetEleOrder(Domain, Environment::EES),
						ObjOwnerCtxU, PMU, K2, O2)) {
						if (TypeEntryU == 0 || K2 == TypeEntryU) {
							for (unsigned int k = 0; k < 4 && !TypeU; k++) {
								if (O2 == TypeUs[k]) { TypeU = k + 1; TypeSIU = TypeUs[k]; break; }
							}
						}
					}
				}
				for (unsigned int k = 0; k < 4 && !TypeU; k++) {
					GetEleOrder(ParaPair, 0) |= PM; GetEleOrder(ParaPair, 1) |= TypeSIs[k];
					ElementEqualFunction(ParaPair, BoolE);
					if (GetBoolElement(BoolE)) { TypeU = k + 1; TypeSIU = TypeUs[k]; break; }
				}
				if (!TypeU) {
					unsigned int D2 = 0; Element T2;
					if (LookupSym(PM, D2, T2)) {
						for (unsigned int k = 0; k < 4 && !TypeU; k++) {
							GetEleOrder(ParaPair, 0) |= T2; GetEleOrder(ParaPair, 1) |= TypeSIs[k];
							ElementEqualFunction(ParaPair, BoolE);
							if (GetBoolElement(BoolE)) { TypeU = k + 1; TypeSIU = TypeUs[k]; break; }
						}
						ZeroElementFunction(EmptyElement, T2);
					}
				}
				if (!TypeU && PM.Size >= sizeof(unsigned int)) {
					unsigned int V = *(unsigned int*)PM.KeySpace;
					for (unsigned int k = 0; k < 4 && !TypeU; k++)
						if (V == TypeUs[k]) { TypeU = k + 1; TypeSIU = TypeUs[k]; }
				}
				if (!TypeU) {
					std::string T(PM.KeySpace, PM.Size);
					unsigned int V = (unsigned int)strtoul(T.c_str(), nullptr, 10);
					for (unsigned int k = 0; k < 4 && !TypeU; k++)
						if (V && V == TypeUs[k]) { TypeU = k + 1; TypeSIU = TypeUs[k]; }
				}
				break;
			}
		}

		GetUIntElement(GetEleOrder(Range, 8)) = TypeU;
		GetUIntElement(GetEleOrder(Range, 9)) = TypeSIU;
		ZeroElementFunction(EmptyElement, Obj);
		ZeroElementFunction(EmptyElement, TableObj);
		ReleaseElementFunction(EmptyElement, TableSI);
		ReleaseElementFunction(EmptyElement, BoolE); ReleaseElementFunction(EmptyElement, ParaPair);
		ZeroElementFunction(EmptyElement, ContextSI);
		ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID);
		ReleaseElementFunction(EmptyElement, FolderAddress);
		ReleaseElementFunction(EmptyElement, EntrySI); ReleaseElementFunction(EmptyElement, QSIEle);
		ReleaseElementFunction(EmptyElement, MatTypeSI); ReleaseElementFunction(EmptyElement, UIntElement);
		for (unsigned int i = 0; i < 4; i++) ReleaseElementFunction(EmptyElement, TypeSIs[i]);
		return true;
	}


	// 登记项是否合并存储：信息含字典超索引（KRIR DictSI 域 / 旧链质性65602）
	// → Range[1]=Bool。
	bool CoreKRSIsMergedEntryServiceFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndex;
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		unsigned int EntryU = GetEleOrderSize(Range) > 0 ?
			GetUIntElement(GetEleOrder(Range, 0)) : 0;
		Element EntrySI;
		GetUIntElement(UIntElement) = EntryU;
		UIntToSuperIndexFunction(UIntElement, EntrySI);
		bool Merged = false;
		{
			CoreKRSEntryInfo EInfo;
			CoreKRSEntryInfoInit(EInfo);
			try {
				if (CoreKRSReadEntryInfo(Domain, EntrySI, EInfo)) {
					Merged = !NullElementSetTest(EInfo.DictSI, NullElementSet);
				}
			}
			catch (Element&) {
			}
			CoreKRSEntryInfoRelease(EInfo);
		}
		ReleaseElementFunction(EmptyElement, EntrySI);
		if (GetEleOrderSize(Range) > 1 && GetEleOrder(Range, 1).KeySpace != nullptr) {
			GetBoolElement(GetEleOrder(Range, 1)) = Merged;
		}
		ReleaseElementFunction(EmptyElement, UIntElement);
		return true;
	}

	// 多文件库 → 合并单文件转换：Range = {登记项SI UInt, 回填Bool}。
	bool CoreKRSMergeKRSStorageFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndex;
		using namespace IntentionalitySuperIndexDictionaries_Struct;
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		// IO 定序（W→IO，同 op 持久化路径）：与快照式重写统一落盘顺序。
		std::lock_guard<std::mutex> IOLock(KRSMergedFileMutex);

		unsigned int EntryU = GetEleOrderSize(Range) > 0 ?
			GetUIntElement(GetEleOrder(Range, 0)) : 0;
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element EntrySI;
		GetUIntElement(UIntElement) = EntryU;
		UIntToSuperIndexFunction(UIntElement, EntrySI);
		bool Done = false;
		if (GetEleOrderSize(Range) > 1 && GetEleOrder(Range, 1).KeySpace != nullptr) {
			GetBoolElement(GetEleOrder(Range, 1)) = false;
		}
		{
			Element MQ, MU2;
			NewUIntElementFunction(EmptyElement, MU2);
			GetUIntElement(MU2) = 2;
			UIntNewElementOrderFunction(MU2, MQ);
			ReleaseElementFunction(EmptyElement, MU2);
			NewUIntElementFunction(EmptyElement, GetEleOrder(MQ, 0));
			GetUIntElement(GetEleOrder(MQ, 0)) = EntryU;
			NewBoolElementFunction(EmptyElement, GetEleOrder(MQ, 1));
			GetBoolElement(GetEleOrder(MQ, 1)) = false;
			try {
				CoreKRSIsMergedEntryServiceFunction(Domain, MQ);
			}
			catch (Element&) {
			}
			Done = GetEleOrder(MQ, 1).KeySpace != nullptr &&
				GetBoolElement(GetEleOrder(MQ, 1));
			ReleaseElementFunction(EmptyElement, MQ);
		}

		Element ISID;
		Element FolderAddress;
		ZeroElementFunction(EmptyElement, ISID);
		ZeroElementFunction(EmptyElement, FolderAddress);
		Element Records;
		ZeroElementFunction(EmptyElement, Records);
		Element ContextSI;
		ZeroElementFunction(EmptyElement, ContextSI);
		Element KernelFolder;
		ZeroElementFunction(EmptyElement, KernelFolder);

		if (!Done && EntryU != 0) {
			NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID);
			if (!CoreKRSResolveKRSFile(Domain, EntrySI, ISID, FolderAddress)) {
				ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID);
				ZeroElementFunction(EmptyElement, ISID);
			}
		}

		if (!NullElementSetTest(ISID, NullElementSet)) {
			Element Entry, StartObj, Q, StartSIEl, FolderInstSI, RelInstSI;
			Element FolderCanned, RelCanned;
			bool CompactEntry = false;
			// 统一登记项信息解析：数据化项字段直出；遗留项照旧走启动信息链
			// （写回需实例 SI，顺带保留 StartSIEl/RelInstSI 引用）。
			{
				CoreKRSEntryInfo EInfo;
				CoreKRSEntryInfoInit(EInfo);
				try {
					if (CoreKRSReadEntryInfo(Domain, EntrySI, EInfo)) {
						CompactEntry = EInfo.Compact;
						FolderCanned &= EInfo.Folder;
						RelCanned &= EInfo.Relative;
					}
				}
				catch (Element&) {
				}
				CoreKRSEntryInfoRelease(EInfo);
			}
			if (!CompactEntry) {
				CoreKRSReadObject(Domain, EntrySI, Entry);
				GetUIntElement(UIntElement) = ISIOffset + CoreKRSDExecuteInformation;
				UIntToSuperIndexFunction(UIntElement, Q);
				if (CoreKRSReadSlotInstance(Q, Entry, StartSIEl)) {
					CoreKRSReadObject(Domain, StartSIEl, StartObj);
					ReleaseElementFunction(EmptyElement, Q);
					GetUIntElement(UIntElement) = ISIOffset + CoreKRSRelativeAddressType;
					UIntToSuperIndexFunction(UIntElement, Q);
					CoreKRSReadSlotInstance(Q, StartObj, RelInstSI);
				}
				ReleaseElementFunction(EmptyElement, Q);
				ZeroElementFunction(EmptyElement, Entry);
			}

			if (!NullElementSetTest(RelCanned, NullElementSet) &&
				!NullElementSetTest(FolderAddress, NullElementSet)) {
				unsigned int DictU = 0;
				{
					std::string RelStr(RelCanned.KeySpace,
						RelCanned.Size > 0 ? RelCanned.Size - 1 : 0);
					size_t Slash = RelStr.find_last_of("\\/");
					if (Slash != std::string::npos) RelStr = RelStr.substr(Slash + 1);
					if (RelStr.size() > 4 &&
						RelStr.compare(RelStr.size() - 4, 4, ".txt") == 0) {
						RelStr.resize(RelStr.size() - 4);
						DictU = (unsigned int)strtoul(RelStr.c_str(), nullptr, 10);
					}
					if (DictU == 0 &&
						GetEleOrderSize(GetEleOrder(ISID, ISID_Order)) >= 3) {
						Element U2;
						NewUIntElementFunction(EmptyElement, U2);
						SuperIndexToUIntFunction(
							GetEleOrder(GetEleOrder(ISID, ISID_Order), 1), U2);
						DictU = GetUIntElement(U2) + SIIDI;
						ReleaseElementFunction(EmptyElement, U2);
					}
				}

				bool Mounted = CoreKRSEntryContextSI(Domain, EntrySI, ContextSI);
				GetUIntElement(UIntElement) = 0;
				UIntNewElementOrderFunction(UIntElement, Records);
				{
					Element& Order = GetEleOrder(ISID, ISID_Order);
					unsigned int Sz = GetEleOrderSize(Order);
					unsigned int BaseI = Sz == 2 ? 0 : 1;
					unsigned int Length = Sz == 2 ? 1 :
						GetUIntElement(GetEleOrder(Order, 0));
					for (unsigned int midI = 0; midI < Length; midI++) {
						Element First;
						CopyElementFunction(GetEleOrder(Order, BaseI + (midI << 1)), First);
						Element& End = GetEleOrder(Order, BaseI + (midI << 1) + 1);
						Element Next, Pair, Obj;
						Element BoolE;
						NewBoolElementFunction(EmptyElement, BoolE);
						Element ParaO;
						GetUIntElement(UIntElement) = 3;
						UIntNewElementOrderFunction(UIntElement, ParaO);
						while (true) {
							// End 为含端点（ISID 区间 [st,en] 闭区间）。
							GetEleOrder(ParaO, 0) |= End;
							GetEleOrder(ParaO, 1) |= First;
							SuperIndexLessFunction(ParaO, BoolE);
							if (GetBoolElement(BoolE)) break;
							ZeroElementFunction(EmptyElement, Obj);
							bool Got = false;
							if (Mounted) {
								CoreKRSContextReadObject(Domain, ContextSI, First, Obj);
								if (Obj.KeySpace != nullptr &&
									!NullElementSetTest(Obj, NullElementSet)) {
									Element OC;
									CopyElementFunction(Obj, OC);
									Obj &= OC;
									Got = true;
								}
								else {
									ZeroElementFunction(EmptyElement, Obj);
								}
							}
							else {
								SuperIndexToUIntFunction(First, UIntElement);
								Element R2;
								{
									Element Str;
									NewStringFunction(EmptyElement, Str);
									GetStringElement(Str) =
										std::to_string(GetUIntElement(UIntElement)) + ".txt";
									StringToStreamFunction(Str, R2);
									ReleaseStringFunction(EmptyElement, Str);
								}
								Element FA2;
								CoreKRSJoinFileAddress(FolderAddress, R2, FA2);
								ReleaseElementFunction(EmptyElement, R2);
								Got = CoreKRSReadFileObject(FA2, Obj) &&
									Obj.KeySpace != nullptr;
								ReleaseElementFunction(EmptyElement, FA2);
							}
							if (Got && Obj.KeySpace != nullptr) {
								NewOrderedPairFunction(EmptyElement, Pair);
								CopyElementFunction(First, GetEleOrder(Pair, 0));
								GetEleOrder(Pair, 1) &= Obj;
								PushElementOrderFunction(Pair, Records);
							}
							else {
								ReleaseElementFunction(EmptyElement, Obj);
							}
							SuperIndexSuccessFunction(First, Next);
							ReleaseElementFunction(EmptyElement, First);
							First &= Next;
						}
						ReleaseElementFunction(EmptyElement, ParaO);
						ReleaseElementFunction(EmptyElement, First);
						ReleaseElementFunction(EmptyElement, BoolE);
					}
				}

				Element MergedRel;
				{
					Element Str;
					NewStringFunction(EmptyElement, Str);
					GetStringElement(Str) = "merged.txt";
					StringToStreamFunction(Str, MergedRel);
					ReleaseStringFunction(EmptyElement, Str);
				}
				Element MergedFile;
				CoreKRSJoinFileAddress(FolderAddress, MergedRel, MergedFile);
				ReleaseElementFunction(EmptyElement, MergedRel);

				bool WOk = CoreKRSWriteRecordsToFile(MergedFile, Records);

				if (WOk) {
					{
						Element Str;
						NewStringFunction(EmptyElement, Str);
						GetStringElement(Str) = "..\\..\\KRS\\KRS_Base\\";
						StringToStreamFunction(Str, KernelFolder);
						ReleaseStringFunction(EmptyElement, Str);
					}

					bool WDone = false;
					if (CompactEntry) {
						// 数据化登记项：KRIR 记录就地更新（相对地址→merged.txt、
						// 字典SI→DictU），不建字典SI实例对象。
						CoreKRSEntryInfo EInfo2;
						CoreKRSEntryInfoInit(EInfo2);
						try {
							CoreKRSReadEntryInfo(Domain, EntrySI, EInfo2);
						}
						catch (Element&) {
						}
						ReleaseElementFunction(EmptyElement, EInfo2.Relative);
						{
							Element Str2;
							NewStringFunction(EmptyElement, Str2);
							GetStringElement(Str2) = "merged.txt";
							StringToStreamFunction(Str2, EInfo2.Relative);
							ReleaseStringFunction(EmptyElement, Str2);
						}
						ReleaseElementFunction(EmptyElement, EInfo2.DictSI);
						GetUIntElement(UIntElement) = DictU;
						UIntToSuperIndexFunction(UIntElement, EInfo2.DictSI);
						WDone = CoreKRSWriteEntryInfo(Domain, KernelFolder, EntrySI,
							EInfo2, CoreKRSEntryName(Domain, EntrySI));
						CoreKRSEntryInfoRelease(EInfo2);
					}
					else {
					unsigned int TopU = 0;
					bool TGot = CoreKRSBaseTopSI(Domain, ISIOffset + SIIDI, TopU);
					if (TGot) {
						unsigned int InstU = TopU + 1;
						Element InstObj, Q2;
						NewIntentionalityObjectFunction(EmptyElement, InstObj);
						GetUIntElement(UIntElement) = ISIOffset + CannedData;
						UIntToSuperIndexFunction(UIntElement, Q2);
						CoreKRSPutSlotSI(Q2, DictU, InstObj);
						ReleaseElementFunction(EmptyElement, Q2);
						GetUIntElement(UIntElement) = ISIOffset + ShowStream;
						UIntToSuperIndexFunction(UIntElement, Q2);
						CoreKRSPutSlotStream(Q2, InstObj,
							"字典意向性对象超索引");
						ReleaseElementFunction(EmptyElement, Q2);
						CoreKRSWriteObjectToFolder(KernelFolder, InstU, InstObj);
						Element InstSIE;
						GetUIntElement(UIntElement) = InstU;
						UIntToSuperIndexFunction(UIntElement, InstSIE);
						CoreKRSContextPutObject(Domain, InstSIE, InstObj);
						ReleaseElementFunction(EmptyElement, InstSIE);
						CoreKRSExtendBaseObjectEnd(Domain, KernelFolder, ISIOffset + SIIDI, InstU);
						CoreKRSExtendBaseObjectEnd(Domain, KernelFolder, ISIOffset + One_SuperIndex, InstU);

						unsigned int StartU = 0;
						SuperIndexToUIntFunction(StartSIEl, UIntElement);
						StartU = GetUIntElement(UIntElement);
						GetUIntElement(UIntElement) = ISIOffset + CoreKRSDictionariesSuperIndexType;
						UIntToSuperIndexFunction(UIntElement, Q2);
						CoreKRSPutSlotSI(Q2, InstU, StartObj);
						ReleaseElementFunction(EmptyElement, Q2);
						CoreKRSWriteObjectToFolder(KernelFolder, StartU, StartObj);

						unsigned int RelU = 0;
						SuperIndexToUIntFunction(RelInstSI, UIntElement);
						RelU = GetUIntElement(UIntElement);
						Element RelObj;
						CoreKRSReadObject(Domain, RelInstSI, RelObj);
						GetUIntElement(UIntElement) = ISIOffset + CannedData;
						UIntToSuperIndexFunction(UIntElement, Q2);
						CoreKRSPutSlotStream(Q2, RelObj, "merged.txt");
						ReleaseElementFunction(EmptyElement, Q2);
						CoreKRSWriteObjectToFolder(KernelFolder, RelU, RelObj);
						ZeroElementFunction(EmptyElement, RelObj);
						WDone = true;
						}
					}

					if (WDone) {
						{
							std::string DirS(FolderAddress.KeySpace,
								FolderAddress.Size > 0 ? FolderAddress.Size - 1 : 0);
							while (!DirS.empty() &&
								(DirS.back() == '\\' || DirS.back() == '/')) DirS.pop_back();
							WIN32_FIND_DATAA FD;
							HANDLE HF = FindFirstFileA((DirS + "\\*.txt").c_str(), &FD);
							if (HF != INVALID_HANDLE_VALUE) {
								do {
									std::string N2 = FD.cFileName;
									if (N2.size() > 4 &&
										N2.compare(N2.size() - 4, 4, ".txt") == 0) {
										bool Digits = true;
										for (size_t ci = 0; ci + 4 < N2.size(); ci++)
											if (!isdigit((unsigned char)N2[ci])) { Digits = false; break; }
										if (Digits) {
											// 仅删 ISID 覆盖对象：路由档案等不在 ISID 的
											// 边车数字文件（如 524335.txt）须保留。
											unsigned int FSU = (unsigned int)strtoul(N2.c_str(), nullptr, 10);
											bool InIsid = false;
											Element& IO = GetEleOrder(ISID, ISID_Order);
											if (ElementOrderSetTest(IO, ElementOrderSet) &&
												GetEleOrderSize(IO) >= 1) {
												unsigned int IC = GetUIntElement(GetEleOrder(IO, 0));
												for (unsigned int RI = 0; RI < IC; RI++) {
													unsigned int BI = (RI << 1) | 0x1, EI = (RI + 1) << 1;
													if (EI >= GetEleOrderSize(IO)) break;
													SuperIndexToUIntFunction(GetEleOrder(IO, BI), UIntElement);
													unsigned int RB = GetUIntElement(UIntElement);
													SuperIndexToUIntFunction(GetEleOrder(IO, EI), UIntElement);
													unsigned int RE = GetUIntElement(UIntElement);
													if (FSU >= RB && FSU <= RE) { InIsid = true; break; }
												}
											}
											if (InIsid) DeleteFileA((DirS + "\\" + N2).c_str());
										}
									}
								} while (FindNextFileA(HF, &FD));
								FindClose(HF);
							}
						}

						if (Mounted) {
							Element MReg, MU3, DSIE;
							NewUIntElementFunction(EmptyElement, MU3);
							GetUIntElement(MU3) = 3;
							UIntNewElementOrderFunction(MU3, MReg);
							ReleaseElementFunction(EmptyElement, MU3);
							GetUIntElement(UIntElement) = DictU;
							UIntToSuperIndexFunction(UIntElement, DSIE);
							GetEleOrder(MReg, 0) |= ContextSI;
							GetEleOrder(MReg, 1) |= MergedFile;
							GetEleOrder(MReg, 2) |= DSIE;
							LoginKRSMergedFileDictionariesFunction(MReg, EmptyElement);
							ReleaseElementFunction(EmptyElement, MReg);
							ReleaseElementFunction(EmptyElement, DSIE);
						}
						Done = true;
					}
				}
				ReleaseElementFunction(EmptyElement, MergedFile);
			}
			ReleaseElementFunction(EmptyElement, FolderCanned);
			ReleaseElementFunction(EmptyElement, RelCanned);
			ReleaseElementFunction(EmptyElement, StartSIEl);
			ReleaseElementFunction(EmptyElement, FolderInstSI);
			ReleaseElementFunction(EmptyElement, RelInstSI);
			ZeroElementFunction(EmptyElement, StartObj);
			ZeroElementFunction(EmptyElement, Entry);
		}

		if (GetEleOrderSize(Range) > 1 && GetEleOrder(Range, 1).KeySpace != nullptr) {
			GetBoolElement(GetEleOrder(Range, 1)) = Done;
		}
		if (!NullElementSetTest(Records, NullElementSet)) {
			CoreKRSReleaseMergedRecords(Records);
		}
		if (!NullElementSetTest(ISID, NullElementSet)) {
			ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID);
		}
		if (!NullElementSetTest(FolderAddress, NullElementSet)) {
			ReleaseElementFunction(EmptyElement, FolderAddress);
		}
		if (!NullElementSetTest(KernelFolder, NullElementSet)) {
			ReleaseElementFunction(EmptyElement, KernelFolder);
		}
		ZeroElementFunction(EmptyElement, ContextSI);
		ReleaseElementFunction(EmptyElement, EntrySI);
		ReleaseElementFunction(EmptyElement, UIntElement);
		return true;
	}

	// 单库卸载（assist.kb.unmount/unload）：{entry} → 逐项注销——ISID
	// 系统登出、子检索器摘除释放、merged 文件登出、语境槽复位。
	// 内核语境项跳过（与 CoreKRSUnmountAllDictionaries 同语义）。
	bool CoreKRSUnmountSingleServiceFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndexDictionaries_Struct;

		unsigned int EntryU = GetEleOrderSize(Range) > 0 ?
			GetUIntElement(GetEleOrder(Range, 0)) : 0;
		if (EntryU == 0) { return false; }
		// Range[1] 为真 = 硬卸载（unload，全量释放 ISID/merged 缓存）；
		// 否则软卸载（unmount，仅摘运行态，缓存保留供重挂载复用——
		// 缓存释放后重挂载读悬空，实测 AV 根因）。
		bool FullUnload = GetEleOrderSize(Range) > 1 &&
			GetEleOrder(Range, 1).KeySpace != nullptr &&
			GetBoolElement(GetEleOrder(Range, 1));

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element EntrySuperIndex;
		GetUIntElement(UIntElement) = EntryU;
		UIntToSuperIndexFunction(UIntElement, EntrySuperIndex);

		Element ContextSI;
		if (!CoreKRSEntryContextSI(Domain, EntrySuperIndex, ContextSI)) {
			ReleaseElementFunction(EmptyElement, EntrySuperIndex);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return true;
		}

		{
			Element ParaPairK;
			NewOrderedPairFunction(EmptyElement, ParaPairK);
			Element BoolElement;
			NewBoolElementFunction(EmptyElement, BoolElement);
			GetEleOrder(ParaPairK, 0) |= ContextSI;
			GetEleOrder(ParaPairK, 1) |= GetEleOrder(Domain, Environment::CoreKRSSuperIndex);
			ElementEqualFunction(ParaPairK, BoolElement);
			bool IsKernel = GetBoolElement(BoolElement);
			ReleaseElementFunction(EmptyElement, BoolElement);
			ReleaseElementFunction(EmptyElement, ParaPairK);
			if (IsKernel) {
				ReleaseElementFunction(EmptyElement, ContextSI);
				ReleaseElementFunction(EmptyElement, EntrySuperIndex);
				ReleaseElementFunction(EmptyElement, UIntElement);
				return true;
			}
		}

		Element& Dictionaries = GetEleOrder(Domain, Environment::CoreKRSDictionaries);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);

		Element ISID;
		NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID);
		Element FolderAddress;
		ZeroElementFunction(EmptyElement, FolderAddress);
		try {
			if (FullUnload && CoreKRSResolveKRSFile(Domain, EntrySuperIndex, ISID, FolderAddress) &&
				GetEleOrderSize(GetEleOrder(ISID, ISID_Order)) >= 3) {
				Element ParaOrder;
				GetUIntElement(UIntElement) = 3;
				UIntNewElementOrderFunction(UIntElement, ParaOrder);
				GetEleOrder(ParaOrder, 0) |= ContextSI;
				GetEleOrder(ParaOrder, 1) |= ISID;
				SystemLogoutIntentionalitySuperIndexDictionariesFunction(ParaOrder,
					GetEleOrder(Domain, Environment::EES));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(ParaOrder, 1));
				ReleaseElementFunction(EmptyElement, ParaOrder);
			}
		}
		catch (Element&) {
		}
		ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID);
		if (!NullElementSetTest(FolderAddress, NullElementSet)) {
			ReleaseElementFunction(EmptyElement, FolderAddress);
		}

		Element SubEES;
		GetEleOrder(ParaPair, 0) |= ContextSI;
		GetEleOrder(ParaPair, 1) |= GetEleOrder(Domain, Environment::EES);
		try { LogoutSubEESEESFunction(ParaPair, SubEES); }
		catch (Element&) {
		}
		if (!NullElementSetTest(SubEES, NullElementSet)) {
			ReleaseSuperIndexSubEESFunction(EmptyElement, SubEES);
		}
		if (FullUnload) {
			// 缓存可能已被前序软卸载/部分释放——登出抛 Element 属幂等残留。
			try { LogoutKRSMergedFileDictionariesFunction(ContextSI, EmptyElement); }
			catch (Element&) {
			}
		}

		// 语境槽复位：先取旧内容视图，再置空槽描述符（防重挂载读到
		// 已释放缓冲——单库卸载后重挂载 AV 的根因），最后释放旧内容。
		Element OldContext;
		GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
		GetEleOrder(ParaPair, 1) |= Dictionaries;
		GetCoreKRSDictionariesContextFunction(ParaPair, OldContext);
		{
			Element EmptyCtx;
			ZeroElementFunction(EmptyElement, EmptyCtx);
			GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
			GetEleOrder(ParaPair, 1) &= EmptyCtx;
			PutCoreKRSDictionariesContextFunction(ParaPair, Dictionaries);
		}
		if (!NullElementSetTest(OldContext, NullElementSet)) {
			ReleaseElementFunction(EmptyElement, OldContext);
		}

		ZeroElementFunction(EmptyElement, ContextSI);
		ReleaseElementFunction(EmptyElement, ContextSI);
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, EntrySuperIndex);
		ReleaseElementFunction(EmptyElement, UIntElement);
		return true;
	}

	bool CoreKRSSetDependServiceFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndex;
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		if (GetEleOrderSize(Range) < 2 || GetEleOrder(Range, 0).KeySpace == nullptr ||
			GetEleOrder(Range, 0).Size != sizeof(unsigned int)) {
			return false;
		}
		unsigned int EntryU = GetUIntElement(GetEleOrder(Range, 0));
		if (EntryU == 0) return false;

		Element& Dictionaries = GetEleOrder(Domain, Environment::CoreKRSDictionaries);
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element EntrySIEle;
		GetUIntElement(UIntElement) = EntryU;
		UIntToSuperIndexFunction(UIntElement, EntrySIEle);
		if (!CoreKRSDictionaryEntryExists(Dictionaries, EntrySIEle)) {
			ReleaseElementFunction(EmptyElement, EntrySIEle);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return false;
		}

		Element& DepSrc = GetEleOrder(Range, 1);
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		Element BoolE;
		NewBoolElementFunction(EmptyElement, BoolE);
		if (DepSrc.KeySpace != nullptr && ElementOrderSetTest(DepSrc, ElementOrderSet)) {
			for (unsigned int DI = 0; DI < GetEleOrderSize(DepSrc); DI++) {
				Element& Src = GetEleOrder(DepSrc, DI);
				if (Src.KeySpace == nullptr || Src.Size != sizeof(unsigned int)) continue;
				unsigned int DepU = GetUIntElement(Src);
				if (DepU == 0 || DepU == EntryU) continue;
				Element DepSelf;
				GetUIntElement(UIntElement) = DepU;
				UIntToSuperIndexFunction(UIntElement, DepSelf);

				bool Exists = false;
				Element ExistingView;
				GetEleOrder(ParaPair, 0) |= EntrySIEle;
				GetEleOrder(ParaPair, 1) |= Dictionaries;
				try { ReadCoreKRSDictionariesDependFunction(ParaPair, ExistingView); }
				catch (Element&) { ZeroElementFunction(EmptyElement, ExistingView); }
				if (!NullElementSetTest(ExistingView, NullElementSet) &&
					ElementOrderSetTest(ExistingView, ElementOrderSet)) {
					for (unsigned int K = 0; K < GetEleOrderSize(ExistingView); K++) {
						Element PairCmp;
						NewOrderedPairFunction(EmptyElement, PairCmp);
						GetEleOrder(PairCmp, 0) |= GetEleOrder(ExistingView, K);
						GetEleOrder(PairCmp, 1) |= DepSelf;
						ElementEqualFunction(PairCmp, BoolE);
						ZeroElementFunction(EmptyElement, GetEleOrder(PairCmp, 0));
						ZeroElementFunction(EmptyElement, GetEleOrder(PairCmp, 1));
						ReleaseElementFunction(EmptyElement, PairCmp);
						if (GetBoolElement(BoolE)) { Exists = true; break; }
					}
				}
				ZeroElementFunction(EmptyElement, ExistingView);

				if (!Exists) {
					Element DepDomain;
					NewOrderedPairFunction(EmptyElement, DepDomain);
					GetEleOrder(DepDomain, 0) |= EntrySIEle;
					GetEleOrder(DepDomain, 1) |= DepSelf;
					try { LoginCoreKRSDependFunction(DepDomain, Dictionaries); }
					catch (Element&) {}
					ZeroElementFunction(EmptyElement, GetEleOrder(DepDomain, 0));
					ZeroElementFunction(EmptyElement, GetEleOrder(DepDomain, 1));
					ReleaseElementFunction(EmptyElement, DepDomain);
				}
				ReleaseElementFunction(EmptyElement, DepSelf);
			}
		}

		Element KernelFolder;
		{
			Element Str;
			NewStringFunction(EmptyElement, Str);
			GetStringElement(Str) = "..\\..\\KRS\\KRS_Base\\";
			StringToStreamFunction(Str, KernelFolder);
			ReleaseStringFunction(EmptyElement, Str);
		}
		Element DependOrder2;
		GetEleOrder(ParaPair, 0) |= EntrySIEle;
		GetEleOrder(ParaPair, 1) |= Dictionaries;
		try { ReadCoreKRSDictionariesDependFunction(ParaPair, DependOrder2); }
		catch (Element&) { ZeroElementFunction(EmptyElement, DependOrder2); }
		if (NullElementSetTest(DependOrder2, NullElementSet)) {
			Element U0;
			NewUIntElementFunction(EmptyElement, U0);
			GetUIntElement(U0) = 0;
			Element EmptyDep;
			UIntNewElementOrderFunction(U0, EmptyDep);
			ReleaseElementFunction(EmptyElement, U0);
			CoreKRSPersistDependOrderSvc(Domain, KernelFolder, EntrySIEle, EmptyDep);
			ReleaseElementFunction(EmptyElement, EmptyDep);
		}
		else {
			CoreKRSPersistDependOrderSvc(Domain, KernelFolder, EntrySIEle, DependOrder2);
			ZeroElementFunction(EmptyElement, DependOrder2);
		}

		ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, BoolE);
		ReleaseElementFunction(EmptyElement, KernelFolder);
		ReleaseElementFunction(EmptyElement, EntrySIEle);
		ReleaseElementFunction(EmptyElement, UIntElement);
		return true;
	}

	bool CoreKRSObjectOpServiceFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndex;
		using namespace IntentionalitySuperIndexDictionaries_Struct;

		// IO 写互斥（defer）：快照在写锁内取锁定序（W→IO）保证落盘序=快照序；
		// 文件重写在写锁释放后、本锁内完成——慢 I/O 不再阻塞后续内存变更。
		std::unique_lock<std::mutex> IOLock(KRSMergedFileMutex, std::defer_lock);
		Element PendingFile;
		Element PendingRecords;
		ZeroElementFunction(EmptyElement, PendingFile);
		ZeroElementFunction(EmptyElement, PendingRecords);
		bool Persist = false;
		unsigned int PersistOp = 0;
		bool Ok = false;
		{
			std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);

		unsigned int Op = GetEleOrderSize(Range) > 0 ?
			GetUIntElement(GetEleOrder(Range, 0)) : 0;
		unsigned int EntryU = GetEleOrderSize(Range) > 1 ?
			GetUIntElement(GetEleOrder(Range, 1)) : 0;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element EntrySuperIndex;
		GetUIntElement(UIntElement) = EntryU;
		UIntToSuperIndexFunction(UIntElement, EntrySuperIndex);

		Element ContextSI;
		bool Mounted = CoreKRSEntryContextSISafe(Domain, EntrySuperIndex, ContextSI);
		Element ISID;
		Element FolderAddress;
		ZeroElementFunction(EmptyElement, ISID);
		ZeroElementFunction(EmptyElement, FolderAddress);
		bool Merged = false;

		if (Mounted) {
			NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID);
			try {
				Ok = CoreKRSResolveKRSFile(Domain, EntrySuperIndex, ISID, FolderAddress);
			}
			catch (Element&) {
				Ok = false;
			}
		}

		// 本库域基址切换：本库对象槽位属本库超索引域（ExtendContextObjectEnd/
		// EnsureSlot 等内部以 KRSIntentionalityISIOffset 组质性），按 ISID 首区间
		// 起点切换，函数返回自动还原。
		unsigned int SavedISIOff = KRSIntentionalityISIOffset;
		struct ISIOffGuard {
			unsigned int S;
			~ISIOffGuard() { KRSIntentionalityISIOffset = S; }
		} ISIOffG{ SavedISIOff };
		if (Ok) {
			Element& Order0 = GetEleOrder(ISID, ISID_Order);
			if (GetEleOrderSize(Order0) >= 2) {
				Element U0;
				NewUIntElementFunction(EmptyElement, U0);
				SuperIndexToUIntFunction(GetEleOrder(Order0, 1), U0);
				KRSIntentionalityISIOffset = GetUIntElement(U0);
				ReleaseElementFunction(EmptyElement, U0);
			}
		}

		{
			Element MInfoOp;
			if (Ok && ReadKRSMergedFileDictionariesFunction(ContextSI, MInfoOp)) {
				Merged = true;
				ZeroElementFunction(EmptyElement, GetEleOrder(MInfoOp, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(MInfoOp, 1));
				ReleaseElementFunction(EmptyElement, MInfoOp);
			}
		}

		unsigned int ObjU = GetEleOrderSize(Range) > 2 ?
			GetUIntElement(GetEleOrder(Range, 2)) : 0;
		GetUIntElement(UIntElement) = ObjU;
		Element ObjSIEle;
		UIntToSuperIndexFunction(UIntElement, ObjSIEle);

		Element QualitySIEle;
		GetUIntElement(UIntElement) = GetEleOrderSize(Range) > 3 ?
			GetUIntElement(GetEleOrder(Range, 3)) : 0;
		UIntToSuperIndexFunction(UIntElement, QualitySIEle);

		// Op=9：按盘上已有对象**原地登记**（不分配新 SI、不改对象内容）。
		// 为何需要：归档写入器 SolutionArchiveWriteObjectsFunction 用
		// NextObjectSI 自行 CursorSI++ 分配 SI，这些 SI 只写文件、不进 SubEES
		// 页槽，因此 kbase.objects 枚举不到。Op=3 只能写**单个质性**
		// 的质料，无法整对象复制；而改分配新 SI 会打断对象之间
		// 按原始 SI 编码的互引。故这里读回文件里的完整
		// IntentionalityObject，按 Op=1 同一登记序列（CoreKRSContextPutElement）
		// 登录**原 SI**。范围：Range={9,EntryU,ObjSI}。
		if (Ok && Op == 9 && ObjU != 0) {
			// Op=9：将「盘上/库内已存在但未登记」的对象登记进语境，
			// 不分配新 SI、不改对象内容。与 Op=1 的区别：SI 由调用方指定
			// （而非 Top+1），ISID 扩尾只单调前进（不回缩，否则会把后续
			// 已归档对象切出可枚举区间）。
			Element U9;
			NewUIntElementFunction(EmptyElement, U9);
			Element ObjSI9;
			GetUIntElement(U9) = ObjU;
			UIntToSuperIndexFunction(U9, ObjSI9);
			Element Object9;
			bool Have9 = false;
			CoreKRSContextReadObject(Domain, ContextSI, ObjSI9, Object9);
			if (!NullElementSetTest(Object9, NullElementSet)) { Have9 = true; }
			// 库内读不到时回退到盘上文件（非 merged 库的归档对象）
			if (!Have9 && FolderAddress.KeySpace != nullptr) {
				Element FS9, Address9;
				CoreKRSBaseFileAddress(FolderAddress, ObjU, Address9);
				NewFstreamFunction(EmptyElement, FS9);
				bool Opened9 = false;
				try { Opened9 = OpenFstreamFunction(Address9, FS9); }
				catch (...) { Opened9 = false; }
				ReleaseElementFunction(EmptyElement, Address9);
				if (Opened9) {
					try {
						FstreamReadIntentionalityObjectFunction(FS9, Object9);
						Have9 = !NullElementSetTest(Object9, NullElementSet);
					}
					catch (...) { Have9 = false; }
					CloseFstreamFunction(EmptyElement, FS9);
				}
				ReleaseFstreamFunction(EmptyElement, FS9);
			}
			if (Have9) {
				CoreKRSContextPutElement(Domain, ContextSI, ObjSI9, Object9);
				unsigned int Top9 = 0;
				{
					Element& Order = GetEleOrder(ISID, ISID_Order);
					unsigned int Sz9 = GetEleOrderSize(Order);
					if (Sz9 >= 3) { SuperIndexToUIntFunction(GetEleOrder(Order, Sz9 - 1), U9); Top9 = GetUIntElement(U9); }
				}
				if (ObjU > Top9) { CoreKRSIsidExtendEnd(ISID, ObjU); }
				Ok = true;
				if (GetEleOrderSize(Range) > 5 && GetEleOrder(Range, 5).KeySpace != nullptr) {
					GetUIntElement(GetEleOrder(Range, 5)) = ObjU;
				}
				fprintf(stderr, "[KO9] si=%u ok top=%u\n", ObjU, Top9); fflush(stderr);
			}
			else {
				Ok = false;
				fprintf(stderr, "[KO9] si=%u notfound\n", ObjU); fflush(stderr);
			}
			ReleaseElementFunction(EmptyElement, ObjSI9);
			ReleaseElementFunction(EmptyElement, U9);
		}
		// Op=6：内核库（无登记项）按语境新建命名对象——kb.obj.create 依赖
		// entry→context 登记项解析，内核库（entry=2，由系统直接装载）无此路径。
		if (Op == 6) {
			Element& EES6 = GetEleOrder(Domain, Environment::EES);
			unsigned int NewU = 0;
			Element KernelFolder6;
			{
				Element Str;
				NewStringFunction(EmptyElement, Str);
				GetStringElement(Str) = "..\\..\\KRS\\KRS_Base\\";
				StringToStreamFunction(Str, KernelFolder6);
				ReleaseStringFunction(EmptyElement, Str);
			}
			unsigned int Top6 = 0;
			bool Got6 = CoreKRSBaseTopSI(Domain, ISIOffset + SIIDI, Top6);
			fprintf(stderr, "[KGC] pre got=%d top=%u\n", Got6 ? 1 : 0, Top6); fflush(stderr);
			if (Got6) {
				NewU = Top6 + 1;
				Element Obj6;
				NewIntentionalityObjectFunction(EmptyElement, Obj6);
				Element U6;
				NewUIntElementFunction(EmptyElement, U6);
				if (GetEleOrderSize(Range) > 4 && GetEleOrder(Range, 4).KeySpace != nullptr) {
					Element Q6;
					GetUIntElement(U6) = KRSIntentionalityISIOffset + ShowStream;
					UIntToSuperIndexFunction(U6, Q6);
					std::string D6(GetEleOrder(Range, 4).KeySpace,
						GetEleOrder(Range, 4).Size > 0 ? GetEleOrder(Range, 4).Size - 1 : 0);
					CoreKRSPutSlotStream(Q6, Obj6, D6);
					ReleaseElementFunction(EmptyElement, Q6);
				}
				CoreKRSExtendBaseObjectEnd(Domain, KernelFolder6, ISIOffset + SIIDI, NewU);
				CoreKRSExtendBaseObjectEnd(Domain, KernelFolder6, ISIOffset + One_SuperIndex, NewU);
				CoreKRSWriteObjectToFolder(KernelFolder6, NewU, Obj6);
				GetUIntElement(U6) = NewU;
				Element SI6;
				UIntToSuperIndexFunction(U6, SI6);
				CoreKRSContextPutObject(Domain, SI6, Obj6);
				ReleaseElementFunction(EmptyElement, SI6);
				ReleaseElementFunction(EmptyElement, U6);
				ZeroElementFunction(EmptyElement, Obj6);
				ReleaseElementFunction(EmptyElement, KernelFolder6);
				Ok = true;
				if (GetEleOrderSize(Range) > 2 && GetEleOrder(Range, 2).KeySpace != nullptr) {
					GetUIntElement(GetEleOrder(Range, 2)) = NewU;
				}
				fprintf(stderr, "[KGC] new si=%u ok\n", NewU);
				fflush(stderr);
			}
			else {
				ReleaseElementFunction(EmptyElement, KernelFolder6);
				Ok = false;
			}
		}
		else if (Op == 7) {
			// 内核库（无登记项）按语境写槽：Range={7,CtxUInt,ObjSI,Quality,Data}。
			// 与 Op=3 等价，但语境由 Range[1] 显式给出（内核库无登记项可解析），
			// 且直接写回内核目录（CoreKRSWriteObjectToFolder）。
			Element& EES7 = GetEleOrder(Domain, Environment::EES);
			unsigned int Ctx7U = GetEleOrderSize(Range) > 1 &&
				GetEleOrder(Range, 1).KeySpace != nullptr ?
				GetUIntElement(GetEleOrder(Range, 1)) : 0;
			unsigned int Obj7 = GetEleOrderSize(Range) > 2 &&
				GetEleOrder(Range, 2).KeySpace != nullptr ?
				GetUIntElement(GetEleOrder(Range, 2)) : 0;
			unsigned int Q7U = GetEleOrderSize(Range) > 3 &&
				GetEleOrder(Range, 3).KeySpace != nullptr ?
				GetUIntElement(GetEleOrder(Range, 3)) : 0;
			if (Ctx7U != 0 && Obj7 != 0 && Q7U != 0 && GetEleOrderSize(Range) > 4 &&
				GetEleOrder(Range, 4).KeySpace != nullptr) {
				Element U7;
				NewUIntElementFunction(EmptyElement, U7);
				Element ObjSI7, QSI7, CtxSI7;
				GetUIntElement(U7) = Obj7;
				UIntToSuperIndexFunction(U7, ObjSI7);
				GetUIntElement(U7) = Q7U;
				UIntToSuperIndexFunction(U7, QSI7);
				GetUIntElement(U7) = Ctx7U;
				UIntToSuperIndexFunction(U7, CtxSI7);
				Element ObjB;
				CoreKRSContextReadObject(Domain, CtxSI7, ObjSI7, ObjB);
				if (!NullElementSetTest(ObjB, NullElementSet)) {
					Element KK, PP, Idx7;
					GetUIntElement(U7) = KRSIntentionalityISIOffset + CannedData;
					UIntToSuperIndexFunction(U7, KK);
					CoreKRSEnsureSlot(KK, ObjB, Idx7);
					NewOrderedPairFunction(EmptyElement, PP);
					GetEleOrder(PP, 0) |= Idx7;
					GetEleOrder(PP, 1) |= ObjB;
					Element OldB;
					GetIntentionalityObjectFunction(PP, OldB);
					if (!NullElementSetTest(OldB, NullElementSet)) {
						ReleaseElementFunction(EmptyElement, OldB);
					}
					// 类型化质料：Range[5]=模式(0字节流/1UInt/2SI/3Bool)，Range[6]=值。
					unsigned int MatMode7 = GetEleOrderSize(Range) > 5 &&
						GetEleOrder(Range, 5).KeySpace != nullptr ?
						GetUIntElement(GetEleOrder(Range, 5)) : 0;
					unsigned int MatVal7 = GetEleOrderSize(Range) > 6 &&
						GetEleOrder(Range, 6).KeySpace != nullptr ?
						GetUIntElement(GetEleOrder(Range, 6)) : 0;
					Element QC7;
					GetUIntElement(U7) = Q7U;
					UIntToSuperIndexFunction(U7, QC7);
					Element Data7;
					if (MatMode7 == 1) {
						GetUIntElement(U7) = sizeof(unsigned int);
						ResizeElementFunction(U7, Data7);
						*(unsigned int*)Data7.KeySpace = MatVal7;
					}
					else if (MatMode7 == 2) {
						GetUIntElement(U7) = MatVal7;
						UIntToSuperIndexFunction(U7, Data7);
					}
					else if (MatMode7 == 3) {
						GetUIntElement(U7) = 1;
						ResizeElementFunction(U7, Data7);
						Data7.KeySpace[0] = (MatVal7 != 0) ? 1 : 0;
					}
					else {
						unsigned int DL7 = GetEleOrder(Range, 4).Size;
						GetUIntElement(U7) = DL7;
						ResizeElementFunction(U7, Data7);
						if (DL7 > 0) {
							memcpy_s(Data7.KeySpace, DL7,
								GetEleOrder(Range, 4).KeySpace, DL7);
						}
					}
					{
						Element IdxW, PairW;
						CoreKRSEnsureSlot(QC7, ObjB, IdxW);
						NewOrderedPairFunction(EmptyElement, PairW);
						GetEleOrder(PairW, 0) |= IdxW;
						GetEleOrder(PairW, 1) &= Data7;
						PutIntentionalityObjectFunction(PairW, ObjB);
						ReleaseElementFunction(EmptyElement, PairW);
						ReleaseElementFunction(EmptyElement, IdxW);
					}
					Element KF7;
					{
						Element Str;
						NewStringFunction(EmptyElement, Str);
						GetStringElement(Str) = "..\\\\..\\\\KRS\\\\KRS_Base\\\\";
						StringToStreamFunction(Str, KF7);
						ReleaseStringFunction(EmptyElement, Str);
					}
					Ok = CoreKRSWriteObjectToFolder(KF7, Obj7, ObjB);
					ReleaseElementFunction(EmptyElement, KF7);
					ReleaseElementFunction(EmptyElement, QC7);
					ReleaseElementFunction(EmptyElement, PP);
					ReleaseElementFunction(EmptyElement, Idx7);
					ReleaseElementFunction(EmptyElement, KK);
					fprintf(stderr, "[KGW] si=%u q=%u ok=%d\n", Obj7, Q7U, Ok ? 1 : 0);
					fflush(stderr);
					ZeroElementFunction(EmptyElement, ObjB);
				}
				ReleaseElementFunction(EmptyElement, QSI7);
				ReleaseElementFunction(EmptyElement, ObjSI7);
				ReleaseElementFunction(EmptyElement, U7);
				if (!NullElementSetTest(EES7, NullElementSet)) {
					/* EES 由 Domain 持有，不释放 */
				}
			}
			else {
				Ok = false;
			}
		}
		else if (Ok && Op == 5) {
			// 只推进 ISID 末端（归档后补扩区）：Range[2] = 目标 endSI。
			// 单调前进，不打洞；已覆盖则直接成功。
			unsigned int EndU = GetEleOrderSize(Range) > 2 &&
				GetEleOrder(Range, 2).KeySpace != nullptr ?
				GetUIntElement(GetEleOrder(Range, 2)) : 0;
			unsigned int TopU = 0;
			{
				Element& Order = GetEleOrder(ISID, ISID_Order);
				unsigned int Sz = GetEleOrderSize(Order);
				if (Sz >= 3) {
					SuperIndexToUIntFunction(GetEleOrder(Order, Sz - 1), UIntElement);
					TopU = GetUIntElement(UIntElement);
				}
			}
			if (TopU != 0 && EndU > TopU) {
				unsigned int IsidObjU = 0;
				{
					Element& Order = GetEleOrder(ISID, ISID_Order);
					if (GetEleOrderSize(Order) >= 3) {
						SuperIndexToUIntFunction(GetEleOrder(Order, 1), UIntElement);
						IsidObjU = GetUIntElement(UIntElement) + SIIDI;
					}
				}
				CoreKRSIsidExtendEnd(ISID, EndU);
				bool EO = CoreKRSExtendContextObjectEnd(Domain, ContextSI, FolderAddress,
					IsidObjU, EndU);
				// ISID **对象本体**也要写回盘。
				//
				// `CoreKRSIsidExtendEnd` 只改内存里的 ISID 结构，
				// `CoreKRSExtendContextObjectEnd` 写的是语境里那份 ISID 对象；
				// 对 merged 库，后者走 `ReadKRSMergedFileDictionariesFunction`
				// 成功分支后只置 `Ok=true`、**不落盘**——末端只在内存前进，
				// 重启即回到旧值，`[MPS] skip-shrink` 于是永远拒绝写盘。
				//
				// 实测：数学库 595 个对象分散在 10 个区间，ISID 末端停在
				// 0x2A0002，扩到 0x2A0399 后日志报 `objend-ok=1`，
				// 但下次读 top 仍是 0x2A0002，写盘恒为 `lost=23`。
				// 这里把语境里的 ISID 对象按库目录再写一次，末端才真正落地。
				bool ISIDPersist = false;
				if (IsidObjU != 0) {
					try {
						Element CtxISIDObj;
						Element Uip;
						NewUIntElementFunction(EmptyElement, Uip);
						GetUIntElement(Uip) = IsidObjU;
						Element IsidSI;
						UIntToSuperIndexFunction(Uip, IsidSI);
						CoreKRSContextReadObject(Domain, ContextSI, IsidSI, CtxISIDObj);
						ReleaseElementFunction(EmptyElement, IsidSI);
						ReleaseElementFunction(EmptyElement, Uip);
						if (!NullElementSetTest(CtxISIDObj, NullElementSet)) {
							ISIDPersist = CoreKRSWriteObjectToFolder(
								FolderAddress, IsidObjU, CtxISIDObj);
						}
						ZeroElementFunction(EmptyElement, CtxISIDObj);
					}
					catch (...) { ISIDPersist = false; }
				}
				fprintf(stderr, "[ISE] top=%u end=%u isidobj=%u objend-ok=%d isid-wrote=%d\n",
					TopU, EndU, IsidObjU, EO ? 1 : 0, ISIDPersist ? 1 : 0);
				fflush(stderr);
			}
			Ok = true;
			if (GetEleOrderSize(Range) > 2 && GetEleOrder(Range, 2).KeySpace != nullptr) {
				GetUIntElement(GetEleOrder(Range, 2)) = EndU;
			}
		}
		else if (Ok && Op == 1) {
			// 新建：ISID 末区间末 SI +1 → 注入语境 → 扩 ISID 结构/对象末区间 → 落盘
			unsigned int TopU = 0;
			{
				Element& Order = GetEleOrder(ISID, ISID_Order);
				unsigned int Sz = GetEleOrderSize(Order);
				if (Sz >= 3) {
					SuperIndexToUIntFunction(GetEleOrder(Order, Sz - 1), UIntElement);
					TopU = GetUIntElement(UIntElement);
				}
			}
			if (TopU != 0) {
				unsigned int NewU = TopU + 1;
				// ISID 对象 SI = 库基址(首区间起点) + SIIDI
				unsigned int IsidObjU = 0;
				{
					Element& Order = GetEleOrder(ISID, ISID_Order);
					if (GetEleOrderSize(Order) >= 3) {
						SuperIndexToUIntFunction(GetEleOrder(Order, 1), UIntElement);
						IsidObjU = GetUIntElement(UIntElement) + SIIDI;
					}
				}

				Element Obj;
				NewIntentionalityObjectFunction(EmptyElement, Obj);
				if (GetEleOrderSize(Range) > 4 && GetEleOrder(Range, 4).KeySpace != nullptr) {
					Element Q;
					GetUIntElement(UIntElement) = KRSIntentionalityISIOffset + ShowStream;
					UIntToSuperIndexFunction(UIntElement, Q);
					std::string D(GetEleOrder(Range, 4).KeySpace,
						GetEleOrder(Range, 4).Size > 0 ? GetEleOrder(Range, 4).Size - 1 : 0);
					CoreKRSPutSlotStream(Q, Obj, D);
					ReleaseElementFunction(EmptyElement, Q);
				}

				Element NewSIEle;
				GetUIntElement(UIntElement) = NewU;
				UIntToSuperIndexFunction(UIntElement, NewSIEle);
				if (!Merged) { CoreKRSWriteObjectToFolder(FolderAddress, NewU, Obj); }
				CoreKRSContextPutElement(Domain, ContextSI, NewSIEle, Obj);

				// ISID 结构末区间 + 语境 ISID 对象末元素 + 文件，统一扩到 NewU。
				CoreKRSIsidExtendEnd(ISID, NewU);
				CoreKRSExtendContextObjectEnd(Domain, ContextSI, FolderAddress,
					IsidObjU, NewU);

				// 对象/ISID 文件已直写，不做全量 Update（重入必崩）

				if (GetEleOrderSize(Range) > 5 && GetEleOrder(Range, 5).KeySpace != nullptr) {
					GetUIntElement(GetEleOrder(Range, 5)) = NewU;
				}
				ReleaseElementFunction(EmptyElement, NewSIEle);
				Ok = true;
			}
		}
		else if (Ok && Op == 2) {
			CoreKRSContextLogoutObject(Domain, ContextSI, ObjSIEle);
			// 同步移除知识库对象文件——ISID 区间不可打洞但缺文件挂载跳过，
			// 对象自此不可达（真正从知识库字典摘除，而非仅语境登出）。
			if (!Merged && FolderAddress.KeySpace != nullptr) {
				std::string ObjPath(FolderAddress.KeySpace,
					FolderAddress.Size > 0 ? FolderAddress.Size - 1 : 0);
				while (!ObjPath.empty() && ObjPath.back() == '\\') ObjPath.pop_back();
				ObjPath += "\\" + std::to_string(ObjU) + ".txt";
				DeleteFileA(ObjPath.c_str());
			}
			// ISID 末区间收缩：仅当移除的恰为末 SI 时回退（中段留空洞由挂载跳过）。
			{
				Element& IsidOrder = GetEleOrder(ISID, ISID_Order);
				unsigned int IsidSz = GetEleOrderSize(IsidOrder);
				if (IsidSz >= 3) {
					Element TopU2; NewUIntElementFunction(EmptyElement, TopU2);
					SuperIndexToUIntFunction(GetEleOrder(IsidOrder, IsidSz - 1), TopU2);
					if (GetUIntElement(TopU2) == ObjU) {
						GetUIntElement(TopU2) = ObjU - 1;
						Element NewEnd2; UIntToSuperIndexFunction(TopU2, NewEnd2);
						Element& Last2 = GetEleOrder(IsidOrder, IsidSz - 1);
						ReleaseElementFunction(EmptyElement, Last2);
						Last2 &= NewEnd2;
						if (!Merged) CoreKRSWriteDictionariesObject(Domain, FolderAddress);
					}
					ReleaseElementFunction(EmptyElement, TopU2);
				}
			}
			Ok = true;
		}
		else if (Ok && Op == 3 && GetEleOrderSize(Range) > 4 &&
			GetEleOrder(Range, 4).KeySpace != nullptr) {
			Element Object;
			CoreKRSContextReadObject(Domain, ContextSI, ObjSIEle, Object);
			if (!NullElementSetTest(Object, NullElementSet)) {
				Element Index;
				CoreKRSEnsureSlot(QualitySIEle, Object, Index);
				Element ParaPair;
				NewOrderedPairFunction(EmptyElement, ParaPair);
				Element OldMat;
				GetEleOrder(ParaPair, 0) |= Index;
				GetEleOrder(ParaPair, 1) |= Object;
				GetIntentionalityObjectFunction(ParaPair, OldMat);
				if (!NullElementSetTest(OldMat, NullElementSet)) {
					ReleaseElementFunction(EmptyElement, OldMat);
				}
				// 类型化质料：Range[6]=模式(0字节流/1无符号整型/2超索引/3布尔)，
				// Range[7]=值 UInt——质料类型知识库标注驱动前端选定。
				unsigned int MatMode = GetEleOrderSize(Range) > 6 &&
					GetEleOrder(Range, 6).KeySpace != nullptr ?
					GetUIntElement(GetEleOrder(Range, 6)) : 0;
				unsigned int MatVal = GetEleOrderSize(Range) > 7 &&
					GetEleOrder(Range, 7).KeySpace != nullptr ?
					GetUIntElement(GetEleOrder(Range, 7)) : 0;
				Element DataCopy;
				if (MatMode == 1) {
					Element VE; NewUIntElementFunction(EmptyElement, VE);
					GetUIntElement(VE) = sizeof(unsigned int);
					ResizeElementFunction(VE, DataCopy);
					*(unsigned int*)DataCopy.KeySpace = MatVal;
					ReleaseElementFunction(EmptyElement, VE);
				}
				else if (MatMode == 2) {
					Element VE; NewUIntElementFunction(EmptyElement, VE);
					GetUIntElement(VE) = MatVal;
					UIntToSuperIndexFunction(VE, DataCopy);
					ReleaseElementFunction(EmptyElement, VE);
				}
				else if (MatMode == 3) {
					Element BE; NewBoolElementFunction(EmptyElement, BE);
					GetBoolElement(BE) = (MatVal != 0);
					GetUIntElement(UIntElement) = 1;
					ResizeElementFunction(UIntElement, DataCopy);
					DataCopy.KeySpace[0] = GetBoolElement(BE) ? 1 : 0;
					ReleaseElementFunction(EmptyElement, BE);
				}
				else {
					GetUIntElement(UIntElement) = GetEleOrder(Range, 4).Size;
					ResizeElementFunction(UIntElement, DataCopy);
					memcpy_s(DataCopy.KeySpace, DataCopy.Size,
						GetEleOrder(Range, 4).KeySpace, DataCopy.Size);
				}
				GetEleOrder(ParaPair, 0) |= Index;
				GetEleOrder(ParaPair, 1) &= DataCopy;
				PutIntentionalityObjectFunction(ParaPair, Object);
				ReleaseElementFunction(EmptyElement, ParaPair);
				ReleaseElementFunction(EmptyElement, Index);
				if (!Merged) CoreKRSWriteObjectToFolder(FolderAddress, ObjU, Object);
				Ok = true;
			}
			ZeroElementFunction(EmptyElement, Object);
		}
		else if (Ok && Op == 4) {
			Element Object;
			CoreKRSContextReadObject(Domain, ContextSI, ObjSIEle, Object);
			if (!NullElementSetTest(Object, NullElementSet)) {
				Element ParaPair;
				NewOrderedPairFunction(EmptyElement, ParaPair);
				Element Index;
				NewUIntElementFunction(EmptyElement, Index);
				GetEleOrder(ParaPair, 0) |= QualitySIEle;
				GetEleOrder(ParaPair, 1) |= Object;
				SelectIntentionalityObjectFunction(ParaPair, Index);
				if (GetUIntElement(Index) != UINT_MAX) {
					RemoveIntentionalityObjectFunction(Index, Object);
					if (!Merged) CoreKRSWriteObjectToFolder(FolderAddress, ObjU, Object);
					Ok = true;
				}
				ReleaseElementFunction(EmptyElement, Index);
				ReleaseElementFunction(EmptyElement, ParaPair);
			}
			ZeroElementFunction(EmptyElement, Object);
		}

		if (Merged && Ok) {
			// 写锁内取 IO 定序 → 快照记录序+文件地址；写盘移到写锁外。
			IOLock.lock();
			PersistOp = Op;
			Persist = CoreKRSSnapshotMergedIfNeeded(Domain, ContextSI, ISID,
				PendingFile, PendingRecords);
		}
		ReleaseElementFunction(EmptyElement, QualitySIEle);
		ReleaseElementFunction(EmptyElement, ObjSIEle);
		if (!NullElementSetTest(ISID, NullElementSet)) {
			ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID);
		}
		if (!NullElementSetTest(FolderAddress, NullElementSet)) {
			ReleaseElementFunction(EmptyElement, FolderAddress);
		}
		if (!NullElementSetTest(ContextSI, NullElementSet)) {
			ZeroElementFunction(EmptyElement, ContextSI);
		}
		ReleaseElementFunction(EmptyElement, EntrySuperIndex);
		ReleaseElementFunction(EmptyElement, UIntElement);
		}

		if (Persist) {
			// 防丢写盘：快照记录数不得少于文件既有记录数（删除除外）。合并库
			// 快照取自语境已登录对象——库未挂载/ISID 区间不完整时快照为空或残缺，
			// 直接 trunc 写回会清空整库存储（曾致 Math/DocManual 等库对象丢失）。
			bool WriteOk = true;
			if (PersistOp != 2 && PendingFile.KeySpace != nullptr) {
				Element OldRecs;
				unsigned int OldN = 0;
				try {
					if (CoreKRSReadMergedFile(PendingFile, OldRecs)) {
						OldN = GetEleOrderSize(OldRecs);
					}
				}
				catch (...) {
				}
				unsigned int NewN = GetEleOrderSize(PendingRecords);
				// 判据改为「逐 SI 比对」：允许新增记录，但文件里已有的 SI 不得消失。
				// 原「记录总数不得减少」过粗——语境暂缺若干对象时（快照 438 < 文件 595）
				// 会把「新增一个对象」的正常写盘也永久拒绝，导致新对象重启即丢。
				if (OldN > 0 && !NullElementSetTest(OldRecs, NullElementSet)) {
					unsigned int Lost = 0, Gain = 0;
					for (unsigned int i = 0; i < OldN; i++) {
						Element& R = GetEleOrder(OldRecs, i);
						Element& S = GetEleOrder(R, 0);
						if (S.KeySpace == nullptr) continue;
						bool Found = false;
						for (unsigned int j = 0; j < NewN && !Found; j++) {
							Element& S2 = GetEleOrder(GetEleOrder(PendingRecords, j), 0);
							if (S2.KeySpace != nullptr && S2.Size == S.Size &&
								memcmp(S2.KeySpace, S.KeySpace, S.Size) == 0) {
								Found = true;
							}
						}
						if (!Found) Lost++;
					}
					if (NewN > OldN) Gain = NewN - OldN;
					if (Lost > 0) {
						WriteOk = false;
						fprintf(stderr, "[MPS] skip-shrink old=%u new=%u lost=%u\n",
							OldN, NewN, Lost);
						fflush(stderr);
					}
					else {
						fprintf(stderr, "[MPS] write old=%u new=%u added=%u\n",
							OldN, NewN, Gain);
						fflush(stderr);
					}
				}
				if (!NullElementSetTest(OldRecs, NullElementSet)) {
					CoreKRSReleaseMergedRecords(OldRecs);
				}
			}
			if (WriteOk) {
				try {
					CoreKRSWriteRecordsToFile(PendingFile, PendingRecords);
				}
				catch (...) {
				}
			}
		}
		if (!NullElementSetTest(PendingRecords, NullElementSet)) {
			CoreKRSReleaseMergedRecords(PendingRecords);
		}
		else {
			ReleaseElementFunction(EmptyElement, PendingRecords);
		}
		if (!NullElementSetTest(PendingFile, NullElementSet)) {
			ReleaseElementFunction(EmptyElement, PendingFile);
		}
		return Ok;
	}

	// 非交互式登记项信息查询：Range = {EntrySI UInt, 文件夹流(回填),
	// 名流(回填), 挂载Bool(回填)}。解析入口→启动信息→文件夹实例。
	bool CoreKRSEntryInfoServiceFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndex;
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element EntrySuperIndex;
		UIntToSuperIndexFunction(GetEleOrder(Range, 0), EntrySuperIndex);

		auto PutText = [&](unsigned int I, Element& Src) {
			if (GetEleOrderSize(Range) <= I || GetEleOrder(Range, I).KeySpace == nullptr ||
				Src.KeySpace == nullptr) return;
			GetUIntElement(UIntElement) = Src.Size;
			ResizeElementFunction(UIntElement, GetEleOrder(Range, I));
			memcpy_s(GetEleOrder(Range, I).KeySpace, Src.Size, Src.KeySpace, Src.Size);
		};

		// 挂载态
		Element ContextSI;
		bool Mounted = CoreKRSEntryContextSISafe(Domain, EntrySuperIndex, ContextSI);
		if (GetEleOrderSize(Range) > 3 && GetEleOrder(Range, 3).KeySpace != nullptr) {
			GetBoolElement(GetEleOrder(Range, 3)) = Mounted;
		}
		if (Mounted) ZeroElementFunction(EmptyElement, ContextSI);

		// 名：统一入口（KRIR 记录名→入口对象 ShowStream 回退——零对象
		// 登记架构下记录名是唯一来源，直接读入口对象恒为空）。
		{
			std::string Nm = CoreKRSEntryName(Domain, EntrySuperIndex);
			if (!Nm.empty() && GetEleOrderSize(Range) > 2 &&
				GetEleOrder(Range, 2).KeySpace != nullptr) {
				Element NmE;
				GetUIntElement(UIntElement) = (unsigned int)Nm.size() + 1;
				ResizeElementFunction(UIntElement, NmE);
				memcpy_s(NmE.KeySpace, NmE.Size, Nm.c_str(), Nm.size() + 1);
				PutText(2, NmE);
				ReleaseElementFunction(EmptyElement, NmE);
			}
		}

		// 文件夹：统一登记项信息解析（KRIR 记录 / 遗留启动信息链）。
		{
			CoreKRSEntryInfo EInfo;
			CoreKRSEntryInfoInit(EInfo);
			try {
				if (CoreKRSReadEntryInfo(Domain, EntrySuperIndex, EInfo) &&
					!NullElementSetTest(EInfo.Folder, NullElementSet)) {
					PutText(1, EInfo.Folder);
				}
			}
			catch (Element&) {
			}
			CoreKRSEntryInfoRelease(EInfo);
		}
		ReleaseElementFunction(EmptyElement, EntrySuperIndex);
		ReleaseElementFunction(EmptyElement, UIntElement);
		return true;
	}

	bool CoreKRSManagerCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here Is The List About Core KRS Manager/Dictionaries CMD.\n";

		std::cout << "1. Show All Core KRS.\n";

		std::cout << "2. Login Core KRS.\n";

		std::cout << "3. Logout Core KRS.\n";

		std::cout << "4. Select Core KRS.\n";

		std::cout << "5. Update Core KRS Manager/Dictionaries.\n";

		std::cout << "6. Return.\n";

		std::cout << "101. Reconstruct Core KRS Dictionaries.\n";

		return true;
	}

	Map CoreKRSManagerCMDMainPrintf(&NullElementSet, &NullElementSet, CoreKRSManagerCMDMainPrintfFunction);

	bool CoreKRSManagerCMDMainFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element CoreKRSDictionariesSuperIndex;
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CoreKRSDictionaries;
		UIntToSuperIndexFunction(UIntElement, CoreKRSDictionariesSuperIndex);

		// 字典与管理元素常驻系统语境（Initiator 注册、MainCMD 装载、
		// MainRecycle 释放）——此处仅取环境槽固化视图，不构造不注销；
		// 装载/卸载/落盘由 MainCMD 统一管理。
		GetEleOrder(ParaOrder, 0) &= CoreKRSDictionariesSuperIndex;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, Environment::CoreKRSDictionaries);
		GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::CoreKRSManager);

		unsigned int SwitchUInt;

		bool WhileState = true;

		while (WhileState) {

			CoreKRSManagerCMDMainPrintfFunction(EmptyElement, EmptyElement);

			if (!(std::cin >> SwitchUInt)) SwitchUInt = 0;

			switch (SwitchUInt) {
			case 1:
				ShowCoreKRSDictionariesCMDFunction(Domain, ParaOrder);
				break;
			case 2:
				LoginCoreKRSDictionariesCMDFunction(Domain, ParaOrder);
				break;
			case 3:
				LogoutCoreKRSDictionariesCMDFunction(Domain, ParaOrder);
				break;
			case 4:
				SelectCoreKRSDictionariesCMDFunction(Domain, ParaOrder);
				break;
			case 5:
				UpdateCoreKRSDictionariesCMDFunction(Domain, ParaOrder);
				break;
			case 101:
				ReconstructCoreKRSDictionariesCMDFunction(Domain, ParaOrder);
				break;
			default:
				WhileState = false;
				break;
			}
		}

		// 取回 [0] 拥有元素防序释放泄漏；[1]/[2] 视图随序释放自动消失。
		CoreKRSDictionariesSuperIndex &= GetEleOrder(ParaOrder, 0);

		ReleaseElementFunction(EmptyElement, CoreKRSDictionariesSuperIndex);

		return true;
	}

	Map CoreKRSManagerCMDMain(&ElementOrderSet, &NullElementSet, CoreKRSManagerCMDMainFunction);

	bool DictionariesCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here is the list of relevant operations for Dictionaries CMD.\n";

		std::cout << "1. Update Intentionality Super Index Dictionaries.\n";

		std::cout << "2. Core KRS Dictionaries CMD.\n";

		std::cout << "3. Return.\n";

		return false;
	}

	Map DictionariesCMDMainPrintf(&NullElementSet, &NullElementSet, DictionariesCMDMainPrintfFunction);

	bool DictionariesCMDMainFunction(Element& Domain, Element& Range)
	{
		unsigned int SwitchUInt;

		bool WhileState;

		WhileState = true;
		while (WhileState) {
			
			DictionariesCMDMainPrintfFunction(EmptyElement, EmptyElement);

			if (!(std::cin >> SwitchUInt)) SwitchUInt = 0;
			switch (SwitchUInt) {
			case 1:
				UpdateIntentionalitySuperIndexDictionariesFunction(Domain, EmptyElement);
				break;
			case 2:
				CoreKRSManagerCMDMainFunction(Domain, EmptyElement);
				break;
			default:
				WhileState = false;
				break;
			}
		}

		return true;
	}

	Map DictionariesCMDMain(&ElementOrderSet, &NullElementSet, DictionariesCMDMainFunction);

	// ===== 外部条目字典配置（kb_catalog.json）与内核 65558 种子解耦实现 =====
	void CoreKRSMarkEntryAsSeed(unsigned int EntryU, bool IsSeed)
	{
		std::lock_guard<std::recursive_mutex> L(gCoreSeedMtx);
		gCoreSeedInitialized = true;
		if (IsSeed) {
			gCoreSeedEntries.insert(EntryU);
		}
		else {
			gCoreSeedEntries.erase(EntryU);
		}
	}

	bool CoreKRSIsEntrySeed(unsigned int EntryU)
	{
		return CoreKRSSeedContains(EntryU);
	}

	namespace {
		static std::string CoreKRSUtf8ToGbk(const std::string& Utf8)
		{
			if (Utf8.empty()) return std::string();
			int WLen = MultiByteToWideChar(CP_UTF8, 0, Utf8.c_str(), -1, nullptr, 0);
			if (WLen <= 0) return Utf8;
			std::wstring WStr((size_t)WLen, L'\0');
			MultiByteToWideChar(CP_UTF8, 0, Utf8.c_str(), -1, &WStr[0], WLen);
			constexpr unsigned int GBKCodePage = 936;
			int GLen = WideCharToMultiByte(GBKCodePage, 0, WStr.c_str(), -1, nullptr, 0, nullptr, nullptr);
			if (GLen <= 1) return Utf8;
			std::string Out((size_t)(GLen - 1), '\0');
			WideCharToMultiByte(GBKCodePage, 0, WStr.c_str(), -1, &Out[0], GLen, nullptr, nullptr);
			return Out;
		}

		static void CoreKRSMakeCStringElement(const std::string& S, Element& Out)
		{
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = (unsigned int)S.size() + 1;
			ResizeElementFunction(U, Out);
			if (!S.empty()) {
				memcpy_s(Out.KeySpace, Out.Size, S.data(), S.size());
			}
			Out.KeySpace[S.size()] = '\0';
			ReleaseElementFunction(EmptyElement, U);
		}

		static size_t JsonSkipWs(const std::string& J, size_t P)
		{
			while (P < J.size() && (J[P] == ' ' || J[P] == '\t' || J[P] == '\r' || J[P] == '\n')) P++;
			return P;
		}

		static bool JsonParseStringAt(const std::string& J, size_t& P, std::string& Out)
		{
			Out.clear();
			P = JsonSkipWs(J, P);
			if (P >= J.size() || J[P] != '"') return false;
			P++;
			while (P < J.size()) {
				char C = J[P++];
				if (C == '"') return true;
				if (C == '\\' && P < J.size()) {
					char E = J[P++];
					switch (E) {
					case '"': Out.push_back('"'); break;
					case '\\': Out.push_back('\\'); break;
					case '/': Out.push_back('/'); break;
					case 'n': Out.push_back('\n'); break;
					case 'r': Out.push_back('\r'); break;
					case 't': Out.push_back('\t'); break;
					default: Out.push_back(E); break;
					}
				}
				else {
					Out.push_back(C);
				}
			}
			return false;
		}

		static bool JsonFindKeyInRange(const std::string& J, size_t Begin, size_t End,
			const char* Key, size_t& ValPos)
		{
			std::string Pat = std::string("\"") + Key + "\"";
			size_t Cur = Begin;
			while (Cur < End) {
				size_t Hit = J.find(Pat, Cur);
				if (Hit == std::string::npos || Hit >= End) return false;
				size_t After = JsonSkipWs(J, Hit + Pat.size());
				if (After < End && J[After] == ':') {
					ValPos = JsonSkipWs(J, After + 1);
					return true;
				}
				Cur = Hit + Pat.size();
			}
			return false;
		}

		static std::string JsonReadStrField(const std::string& J, size_t Begin, size_t End, const char* Key)
		{
			size_t VP = 0;
			std::string Out;
			if (JsonFindKeyInRange(J, Begin, End, Key, VP)) {
				JsonParseStringAt(J, VP, Out);
			}
			return Out;
		}

		static unsigned int JsonReadUIntField(const std::string& J, size_t Begin, size_t End,
			const char* Key, unsigned int DefVal = 0)
		{
			size_t VP = 0;
			if (!JsonFindKeyInRange(J, Begin, End, Key, VP) || VP >= End) return DefVal;
			if (J[VP] == '"') {
				std::string S;
				if (!JsonParseStringAt(J, VP, S) || S.empty()) return DefVal;
				return (unsigned int)strtoul(S.c_str(), nullptr, 0);
			}
			return (unsigned int)strtoul(J.c_str() + VP, nullptr, 0);
		}

		static bool JsonReadBoolField(const std::string& J, size_t Begin, size_t End,
			const char* Key, bool DefVal)
		{
			size_t VP = 0;
			if (!JsonFindKeyInRange(J, Begin, End, Key, VP) || VP >= End) return DefVal;
			if (End - VP >= 4 && J.compare(VP, 4, "true") == 0) return true;
			if (End - VP >= 5 && J.compare(VP, 5, "false") == 0) return false;
			return DefVal;
		}

		static void JsonReadUIntArrayField(const std::string& J, size_t Begin, size_t End,
			const char* Key, std::vector<unsigned int>& Out)
		{
			Out.clear();
			size_t VP = 0;
			if (!JsonFindKeyInRange(J, Begin, End, Key, VP) || VP >= End || J[VP] != '[') return;
			size_t P = VP + 1;
			while (P < End && J[P] != ']') {
				P = JsonSkipWs(J, P);
				if (P >= End || J[P] == ']') break;
				if ((J[P] >= '0' && J[P] <= '9') || J[P] == '+') {
					char* EndPtr = nullptr;
					unsigned int V = (unsigned int)strtoul(J.c_str() + P, &EndPtr, 10);
					if (EndPtr != J.c_str() + P && V != 0) Out.push_back(V);
					P = (size_t)(EndPtr - J.c_str());
				}
				else {
					P++;
				}
			}
		}

		static size_t JsonMatchingBrace(const std::string& J, size_t OpenPos)
		{
			int Depth = 0;
			bool InStr = false;
			for (size_t P = OpenPos; P < J.size(); P++) {
				char C = J[P];
				if (InStr) {
					if (C == '\\') P++;
					else if (C == '"') InStr = false;
					continue;
				}
				if (C == '"') InStr = true;
				else if (C == '{') Depth++;
				else if (C == '}') {
					Depth--;
					if (Depth == 0) return P;
				}
			}
			return std::string::npos;
		}
	}

	bool CoreKRSCatalogEnsureInMemoryEntry(Element& Domain, unsigned int EntryU,
		const std::string& NameUtf8, const std::string& Folder,
		const std::string& Relative, unsigned int DictSIU,
		const std::string& DllAddr, const std::vector<unsigned int>& Depends)
	{
		if (EntryU == 0 || Folder.empty()) return false;
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);

		Element& Dictionaries = GetEleOrder(Domain, Environment::CoreKRSDictionaries);
		Element& Manager = GetEleOrder(Domain, Environment::CoreKRSManager);
		if (NullElementSetTest(Dictionaries, NullElementSet) ||
			NullElementSetTest(Manager, NullElementSet)) {
			return false;
		}

		Element UIntE, EntrySIEle, ParaPair, Index;
		NewUIntElementFunction(EmptyElement, UIntE);
		GetUIntElement(UIntE) = EntryU;
		UIntToSuperIndexFunction(UIntE, EntrySIEle);
		NewOrderedPairFunction(EmptyElement, ParaPair);
		NewUIntElementFunction(EmptyElement, Index);

		GetEleOrder(ParaPair, 0) |= EntrySIEle;
		GetEleOrder(ParaPair, 1) |= Manager;
		SelectCoreKRSManagerFunction(ParaPair, Index);
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
		bool Exists = (GetUIntElement(Index) != UINT_MAX);
		ReleaseElementFunction(EmptyElement, Index);

		if (!Exists) {
			Element CopyD, CopyM;
			CopyElementFunction(EntrySIEle, CopyD);
			CopyElementFunction(EntrySIEle, CopyM);
			try { LoginCoreKRSDictionariesFunction(CopyD, Dictionaries); }
			catch (...) {}
			try { LoginCoreKRSManagerFunction(CopyM, Manager); }
			catch (...) {}
			ReleaseElementFunction(EmptyElement, CopyD);
			ReleaseElementFunction(EmptyElement, CopyM);
		}

		CoreKRSEntryInfo EInfo;
		CoreKRSEntryInfoInit(EInfo);
		EInfo.Compact = true;
		CoreKRSMakeCStringElement(Folder, EInfo.Folder);
		CoreKRSMakeCStringElement(Relative.empty() ? "merged.txt" : Relative, EInfo.Relative);
		if (DictSIU != 0) {
			GetUIntElement(UIntE) = DictSIU;
			UIntToSuperIndexFunction(UIntE, EInfo.DictSI);
		}
		if (!DllAddr.empty()) {
			CoreKRSMakeCStringElement(DllAddr, EInfo.Dll);
		}
		if (!Depends.empty()) {
			Element DepOrder;
			GetUIntElement(UIntE) = 0;
			UIntNewElementOrderFunction(UIntE, DepOrder);
			for (size_t I = 0; I < Depends.size(); I++) {
				if (Depends[I] == 0) continue;
				Element DepSI;
				GetUIntElement(UIntE) = Depends[I];
				UIntToSuperIndexFunction(UIntE, DepSI);
				PushElementOrderFunction(DepSI, DepOrder);
				ReleaseElementFunction(EmptyElement, DepSI);

				Element DepDom;
				NewOrderedPairFunction(EmptyElement, DepDom);
				GetEleOrder(DepDom, 0) |= EntrySIEle;
				Element DepSI2;
				GetUIntElement(UIntE) = Depends[I];
				UIntToSuperIndexFunction(UIntE, DepSI2);
				GetEleOrder(DepDom, 1) |= DepSI2;
				try { LoginCoreKRSDependFunction(DepDom, Dictionaries); }
				catch (...) {}
				ZeroElementFunction(EmptyElement, GetEleOrder(DepDom, 0));
				ZeroElementFunction(EmptyElement, GetEleOrder(DepDom, 1));
				ReleaseElementFunction(EmptyElement, DepSI2);
				ReleaseElementFunction(EmptyElement, DepDom);
			}
			CoreKRSDependOrderToInformation(DepOrder, EInfo.Depend);
			ReleaseElementFunction(EmptyElement, DepOrder);
		}

		std::string NameGbk = CoreKRSUtf8ToGbk(NameUtf8);
		Element PutPair;
		NewOrderedPairFunction(EmptyElement, PutPair);
		GetEleOrder(PutPair, 0) |= EntrySIEle;
		CoreKRSBuildEntryRecord(EInfo, NameGbk, GetEleOrder(PutPair, 1));
		PutCoreKRSDictionariesStartupInfoFunction(PutPair, Dictionaries);
		ZeroElementFunction(EmptyElement, GetEleOrder(PutPair, 0));
		ReleaseElementFunction(EmptyElement, PutPair);

		CoreKRSEntryInfoRelease(EInfo);
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, EntrySIEle);
		ReleaseElementFunction(EmptyElement, UIntE);
		return true;
	}

	bool CoreKRSCatalogMountContextOnly(Element& Domain, unsigned int EntryU,
		unsigned int& OutContextU, unsigned int& OutOffsetU)
	{
		OutContextU = 0;
		OutOffsetU = 0;
		if (EntryU == 0) return false;
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);

		Element& Dictionaries = GetEleOrder(Domain, Environment::CoreKRSDictionaries);
		Element UIntE, EntrySI, ISID, ContextSI;
		NewUIntElementFunction(EmptyElement, UIntE);
		GetUIntElement(UIntE) = EntryU;
		UIntToSuperIndexFunction(UIntE, EntrySI);
		NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID);
		ZeroElementFunction(EmptyElement, ContextSI);

		bool Ok = false;
		try {
			Ok = CoreKRSEnsureKRSContext(Domain, EntrySI, Dictionaries, ISID, OutOffsetU, ContextSI, true);
		}
		catch (...) { Ok = false; }

		if (Ok && !NullElementSetTest(ContextSI, NullElementSet)) {
			if (SuperIndexToUIntFunction(ContextSI, UIntE)) {
				OutContextU = GetUIntElement(UIntE);
			}
		}
		if (!NullElementSetTest(ContextSI, NullElementSet)) {
			ReleaseElementFunction(EmptyElement, ContextSI);
		}
		ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID);
		ReleaseElementFunction(EmptyElement, EntrySI);
		ReleaseElementFunction(EmptyElement, UIntE);
		return Ok && OutContextU != 0;
	}

	bool CoreKRSCatalogBridgeDllOnly(Element& Domain, unsigned int EntryU,
		unsigned int KRSOffset, bool& OutDllLoaded)
	{
		OutDllLoaded = false;
		if (EntryU == 0) return false;
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);

		Element& Dictionaries = GetEleOrder(Domain, Environment::CoreKRSDictionaries);
		Element& Manager = GetEleOrder(Domain, Environment::CoreKRSManager);
		Element UIntE, EntrySI, ParaPair, Index;
		NewUIntElementFunction(EmptyElement, UIntE);
		GetUIntElement(UIntE) = EntryU;
		UIntToSuperIndexFunction(UIntE, EntrySI);

		try {
			CoreKRSBridgeKRSMaps(Domain, EntrySI, Dictionaries, KRSOffset);
		}
		catch (...) {}

		NewOrderedPairFunction(EmptyElement, ParaPair);
		NewUIntElementFunction(EmptyElement, Index);
		GetEleOrder(ParaPair, 0) |= EntrySI;
		GetEleOrder(ParaPair, 1) |= Manager;
		SelectCoreKRSManagerFunction(ParaPair, Index);
		if (GetUIntElement(Index) != UINT_MAX) {
			Element DllView;
			ZeroElementFunction(EmptyElement, DllView);
			GetEleOrder(ParaPair, 0) |= Index;
			GetEleOrder(ParaPair, 1) |= Manager;
			ReadCoreKRSManagerDllFunction(ParaPair, DllView);
			OutDllLoaded = !NullElementSetTest(DllView, NullElementSet);
			ZeroElementFunction(EmptyElement, DllView);
		}
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
		ReleaseElementFunction(EmptyElement, Index);
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, EntrySI);
		ReleaseElementFunction(EmptyElement, UIntE);
		return true;
	}

	bool CoreKRSCatalogUnbridgeDllOnly(Element& Domain, unsigned int EntryU)
	{
		if (EntryU == 0 || CoreKRSIsEntrySeed(EntryU)) return true;
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		Element& Manager = GetEleOrder(Domain, Environment::CoreKRSManager);
		Element UIntE, EntrySI, ParaPair, Index;
		NewUIntElementFunction(EmptyElement, UIntE);
		GetUIntElement(UIntE) = EntryU;
		UIntToSuperIndexFunction(UIntE, EntrySI);
		NewOrderedPairFunction(EmptyElement, ParaPair);
		NewUIntElementFunction(EmptyElement, Index);

		GetEleOrder(ParaPair, 0) |= EntrySI;
		GetEleOrder(ParaPair, 1) |= Manager;
		SelectCoreKRSManagerFunction(ParaPair, Index);
		if (GetUIntElement(Index) != UINT_MAX) {
			Element EmptyUMap, EmptyDll;
			ZeroElementFunction(EmptyElement, EmptyUMap);
			ZeroElementFunction(EmptyElement, EmptyDll);
			GetEleOrder(ParaPair, 0) |= Index;
			GetEleOrder(ParaPair, 1) &= EmptyUMap;
			try { PutCoreKRSManagerUMapFunction(ParaPair, Manager); }
			catch (...) {}
			GetEleOrder(ParaPair, 0) |= Index;
			GetEleOrder(ParaPair, 1) &= EmptyDll;
			try { PutCoreKRSManagerDllFunction(ParaPair, Manager); }
			catch (...) {}
		}
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 0));
		ZeroElementFunction(EmptyElement, GetEleOrder(ParaPair, 1));
		ReleaseElementFunction(EmptyElement, Index);
		ReleaseElementFunction(EmptyElement, ParaPair);
		ReleaseElementFunction(EmptyElement, EntrySI);
		ReleaseElementFunction(EmptyElement, UIntE);
		return true;
	}

	bool CoreKRSCatalogUnmountContextOnly(Element& Domain, unsigned int EntryU,
		bool RemoveFromInMemoryDict)
	{
		if (EntryU == 0 || CoreKRSIsEntrySeed(EntryU)) return false;
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);

		Element Prms, U2;
		NewUIntElementFunction(EmptyElement, U2);
		GetUIntElement(U2) = 2;
		UIntNewElementOrderFunction(U2, Prms);
		ReleaseElementFunction(EmptyElement, U2);
		NewUIntElementFunction(EmptyElement, GetEleOrder(Prms, 0));
		GetUIntElement(GetEleOrder(Prms, 0)) = EntryU;
		NewBoolElementFunction(EmptyElement, GetEleOrder(Prms, 1));
		GetBoolElement(GetEleOrder(Prms, 1)) = false;

		bool Ok = false;
		try {
			Ok = CoreKRSUnmountSingleServiceFunction(Domain, Prms);
		}
		catch (...) { Ok = false; }
		ReleaseElementFunction(EmptyElement, GetEleOrder(Prms, 0));
		ReleaseElementFunction(EmptyElement, GetEleOrder(Prms, 1));
		ReleaseElementFunction(EmptyElement, Prms);

		if (Ok && RemoveFromInMemoryDict) {
			Element UIntE, EntrySI;
			NewUIntElementFunction(EmptyElement, UIntE);
			GetUIntElement(UIntE) = EntryU;
			UIntToSuperIndexFunction(UIntE, EntrySI);
			try { LogoutCoreKRSDictionariesFunction(EntrySI, GetEleOrder(Domain, Environment::CoreKRSDictionaries)); }
			catch (...) {}
			try { LogoutCoreKRSManagerFunction(EntrySI, GetEleOrder(Domain, Environment::CoreKRSManager)); }
			catch (...) {}
			ReleaseElementFunction(EmptyElement, EntrySI);
			ReleaseElementFunction(EmptyElement, UIntE);
		}
		return Ok;
	}

	namespace {
		struct DeferredCatalogEntrySpec {
			unsigned int AnchorUid = 0;
			std::string Name;
			std::string Folder;
			std::string Relative;
			unsigned int DictSI = 0;
			std::string DllPath;
			std::vector<unsigned int> Depends;
		};
		std::mutex gDeferredCatalogMtx;
		bool gDeferNonSeedCatalogMount = false;
		std::vector<DeferredCatalogEntrySpec> gDeferredCatalogSpecs;
	}

	void CoreKRSSetDeferNonSeedCatalogMount(bool Defer)
	{
		std::lock_guard<std::mutex> L(gDeferredCatalogMtx);
		gDeferNonSeedCatalogMount = Defer;
	}

	unsigned int CoreKRSMountAutoCatalogEntries(Element& Domain)
	{
		bool DeferNonSeed = false;
		{
			std::lock_guard<std::mutex> L(gDeferredCatalogMtx);
			DeferNonSeed = gDeferNonSeedCatalogMount;
			gDeferredCatalogSpecs.clear();
		}

		const char* Paths[2] = {
			"..\\..\\KRS\\Data\\KB_Registry\\kb_catalog.json",
			"KRS\\Data\\KB_Registry\\kb_catalog.json"
		};
		std::string Content;
		for (unsigned int R = 0; R < 2; R++) {
			std::ifstream In(Paths[R], std::ios::in | std::ios::binary);
			if (!In.is_open()) continue;
			Content.assign((std::istreambuf_iterator<char>(In)), std::istreambuf_iterator<char>());
			In.close();
			if (!Content.empty()) break;
		}
		if (Content.empty()) return 0;

		size_t EntriesPos = 0;
		if (!JsonFindKeyInRange(Content, 0, Content.size(), "entries", EntriesPos) ||
			EntriesPos >= Content.size() || Content[EntriesPos] != '[') {
			return 0;
		}

		std::vector<unsigned int> AutoEntries;
		std::vector<DeferredCatalogEntrySpec> DeferredSpecs;
		size_t P = EntriesPos + 1;
		while (P < Content.size()) {
			P = JsonSkipWs(Content, P);
			if (P >= Content.size() || Content[P] == ']') break;
			if (Content[P] != '{') { P++; continue; }
			size_t ObjEnd = JsonMatchingBrace(Content, P);
			if (ObjEnd == std::string::npos) break;

			bool IsSeed = JsonReadBoolField(Content, P, ObjEnd, "isSeed", false);
			bool AutoMount = JsonReadBoolField(Content, P, ObjEnd, "autoMount", true);
			bool IsLocalized = JsonReadBoolField(Content, P, ObjEnd, "isLocalized", true);
			unsigned int AnchorUid = JsonReadUIntField(Content, P, ObjEnd, "anchorUid", 0);
			if (AnchorUid != 0 &&
				AnchorUid != IntentionalitySuperIndex::CoreKRSBaseAnchorUid &&
				IsLocalized && !CoreKRSIsEntrySeed(AnchorUid)) {
				std::string Name = JsonReadStrField(Content, P, ObjEnd, "name");
				if (Name.empty()) Name = JsonReadStrField(Content, P, ObjEnd, "kbId");
				std::string Folder = JsonReadStrField(Content, P, ObjEnd, "localFolder");
				std::string Relative = JsonReadStrField(Content, P, ObjEnd, "relativeEntry");
				unsigned int DictSI = JsonReadUIntField(Content, P, ObjEnd, "dictSI", 0);
				std::string DllPath = JsonReadStrField(Content, P, ObjEnd, "dllPath");
				std::vector<unsigned int> Depends;
				JsonReadUIntArrayField(Content, P, ObjEnd, "depends", Depends);

				if (!IsSeed && DeferNonSeed) {
					if (AutoMount) {
						DeferredCatalogEntrySpec Spec;
						Spec.AnchorUid = AnchorUid;
						Spec.Name = std::move(Name);
						Spec.Folder = std::move(Folder);
						Spec.Relative = std::move(Relative);
						Spec.DictSI = DictSI;
						Spec.DllPath = std::move(DllPath);
						Spec.Depends = std::move(Depends);
						DeferredSpecs.push_back(std::move(Spec));
					}
				}
				else if (CoreKRSCatalogEnsureInMemoryEntry(Domain, AnchorUid, Name, Folder,
					Relative, DictSI, DllPath, Depends)) {
					if (IsSeed) {
						CoreKRSMarkEntryAsSeed(AnchorUid, true);
					}
					if (IsSeed || AutoMount) {
						AutoEntries.push_back(AnchorUid);
					}
				}
			}
			P = ObjEnd + 1;
		}

		if (!DeferredSpecs.empty()) {
			std::lock_guard<std::mutex> L(gDeferredCatalogMtx);
			gDeferredCatalogSpecs = std::move(DeferredSpecs);
		}

		if (AutoEntries.empty()) return 0;

		Element& Dictionaries = GetEleOrder(Domain, Environment::CoreKRSDictionaries);
		Element UIntE, VisitedOrder;
		NewUIntElementFunction(EmptyElement, UIntE);
		GetUIntElement(UIntE) = 0;
		UIntNewElementOrderFunction(UIntE, VisitedOrder);

		unsigned int MountedCount = 0;
		for (size_t I = 0; I < AutoEntries.size(); I++) {
			Element EntrySI;
			GetUIntElement(UIntE) = AutoEntries[I];
			UIntToSuperIndexFunction(UIntE, EntrySI);
			CoreKRSEnsureKRSContextDependFirst(Domain, EntrySI, Dictionaries, VisitedOrder);
			ReleaseElementFunction(EmptyElement, EntrySI);
			MountedCount++;
		}
		for (unsigned int midI = 0; midI < GetEleOrderSize(VisitedOrder); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(VisitedOrder, midI));
		}
		ReleaseElementFunction(EmptyElement, VisitedOrder);
		ReleaseElementFunction(EmptyElement, UIntE);
		return MountedCount;
	}

	unsigned int CoreKRSMountDeferredCatalogEntries(Element& Domain,
		const volatile bool* AbortFlag, unsigned int YieldEveryN)
	{
		std::vector<DeferredCatalogEntrySpec> Specs;
		{
			std::lock_guard<std::mutex> L(gDeferredCatalogMtx);
			Specs.swap(gDeferredCatalogSpecs);
		}
		if (Specs.empty()) return 0;

		std::vector<unsigned int> MountIds;
		MountIds.reserve(Specs.size());
		{
			std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
			for (size_t I = 0; I < Specs.size(); ++I) {
				if (AbortFlag != nullptr && *AbortFlag) break;
				const DeferredCatalogEntrySpec& S = Specs[I];
				if (!CoreKRSIsEntrySeed(S.AnchorUid) &&
					CoreKRSCatalogEnsureInMemoryEntry(Domain, S.AnchorUid, S.Name, S.Folder,
						S.Relative, S.DictSI, S.DllPath, S.Depends)) {
					MountIds.push_back(S.AnchorUid);
				}
			}
		}
		if (MountIds.empty()) return 0;

		Element UIntE, VisitedOrder;
		NewUIntElementFunction(EmptyElement, UIntE);
		GetUIntElement(UIntE) = 0;
		UIntNewElementOrderFunction(UIntE, VisitedOrder);

		unsigned int MountedCount = 0;
		for (size_t I = 0; I < MountIds.size(); ++I) {
			if (AbortFlag != nullptr && *AbortFlag) break;
			{
				std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
				Element& Dictionaries = GetEleOrder(Domain, Environment::CoreKRSDictionaries);
				Element EntrySI;
				GetUIntElement(UIntE) = MountIds[I];
				UIntToSuperIndexFunction(UIntE, EntrySI);
				CoreKRSEnsureKRSContextDependFirst(Domain, EntrySI, Dictionaries, VisitedOrder);
				ReleaseElementFunction(EmptyElement, EntrySI);
			}
			MountedCount++;
			if (YieldEveryN > 0 && (MountedCount % YieldEveryN) == 0) {
				SwitchToThread();
			}
		}
		for (unsigned int midI = 0; midI < GetEleOrderSize(VisitedOrder); midI++) {
			ReleaseElementFunction(EmptyElement, GetEleOrder(VisitedOrder, midI));
		}
		ReleaseElementFunction(EmptyElement, VisitedOrder);
		ReleaseElementFunction(EmptyElement, UIntE);
		return MountedCount;
	}
}