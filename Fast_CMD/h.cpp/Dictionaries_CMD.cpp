#include"Dictionaries_CMD.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Intentionality/h.cpp/All_Intentionality.h"
#include"Initialize_CMD.h"
#include"Math/h.cpp/All_Math.h"
#include"I_O/h.cpp/All_I_O.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"

#include"KRS_Lib/h.cpp/All_KRS_Lib.h"
#include"Language/h.cpp/All_Language.h"

#include"Intentionality_CMD.h"

#include<iostream>
#include<fstream>

namespace Q_A {

	namespace {
		// 类型对象偏移：内核 KRS 中的结构性对象（仅提供网络结构，不承载数据），
		// 其超索引 = ISIOffset + 偏移，在知识库启动信息实例上作为槽位质性使用；
		// 槽位质料为插件自建的"信息实例"对象超索引，实例的 CannedData 存实际地址。
		constexpr unsigned int CoreKRSDllInformationType		= 41;	// 类型对象65577 系统内核知识库动态链接库信息
		constexpr unsigned int CoreKRSFolderAddressType			= 53;	// 类型对象65589 文件夹地址
		constexpr unsigned int CoreKRSRelativeAddressType		= 54;	// 类型对象65590 系统内核用知识库字典意向性对象相对地址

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
			if (!NullElementSetTest(Object, NullElementSet)) {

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
		static void CoreKRSRecordDictionariesContext(Element& Domain, Element& Dictionaries)
		{
			using namespace CoreKRSDictionaries_Struct;
			using namespace IntentionalitySuperIndexDictionaries_Struct;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			Element QualityElement;
			Element InstanceSuperIndex;

			Element Entry;
			Element StartInfo;
			Element InstanceObject;

			Element FolderAddress;
			Element RelativeAddress;
			Element FileAddress;

			Element DictObject;
			Element DictInformation;
			Element DictDictionaries;
			NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, DictDictionaries);

			Element Context;

			unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(Dictionaries, CoreKRSD_Parameter), CoreKRSD_End));
			unsigned int PageSize = GetUIntElement(GetEleOrder(GetEleOrder(Dictionaries, CoreKRSD_Parameter), CoreKRSD_PageSize));

			for (unsigned int midI = 0; midI < End; midI++) {
				Element& EntrySuperIndex = GetEleOrder(GetEleOrder(GetEleOrder(Dictionaries, CoreKRSD_Order),
					midI / PageSize), (midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_SuperIndex);

				if (NullElementSetTest(EntrySuperIndex, NullElementSet)) {
					continue;
				}

				bool ChainResolved = false;

				// 链解析中途任一对象读取失败时整体放弃本项解析，落兜底语境记录。
				try {

				// 入口 →启动信息（质性 65557）。
				CoreKRSReadObject(Domain, EntrySuperIndex, Entry);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CoreKRSDExecuteInformation;
				UIntToSuperIndexFunction(UIntElement, QualityElement);
				if (CoreKRSReadSlotInstance(QualityElement, Entry, InstanceSuperIndex)) {
					CoreKRSReadObject(Domain, InstanceSuperIndex, StartInfo);
					ReleaseElementFunction(EmptyElement, InstanceSuperIndex);

					// 启动信息 →文件夹地址实例（质性 65589）→ CannedData。
					ReleaseElementFunction(EmptyElement, QualityElement);
					GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + CoreKRSFolderAddressType;
					UIntToSuperIndexFunction(UIntElement, QualityElement);
					if (CoreKRSReadSlotInstance(QualityElement, StartInfo, InstanceSuperIndex)) {
						CoreKRSReadObject(Domain, InstanceSuperIndex, InstanceObject);
						ReleaseElementFunction(EmptyElement, InstanceSuperIndex);

						ReleaseElementFunction(EmptyElement, QualityElement);
						GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
						UIntToSuperIndexFunction(UIntElement, QualityElement);
						CoreKRSReadSlotInstance(QualityElement, InstanceObject, FolderAddress);
						ZeroElementFunction(EmptyElement, InstanceObject);
					}

					// 启动信息 →相对地址实例（质性 65590）→ CannedData。
					ReleaseElementFunction(EmptyElement, QualityElement);
					GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + CoreKRSRelativeAddressType;
					UIntToSuperIndexFunction(UIntElement, QualityElement);
					if (CoreKRSReadSlotInstance(QualityElement, StartInfo, InstanceSuperIndex)) {
						CoreKRSReadObject(Domain, InstanceSuperIndex, InstanceObject);
						ReleaseElementFunction(EmptyElement, InstanceSuperIndex);

						ReleaseElementFunction(EmptyElement, QualityElement);
						GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
						UIntToSuperIndexFunction(UIntElement, QualityElement);
						CoreKRSReadSlotInstance(QualityElement, InstanceObject, RelativeAddress);
						ZeroElementFunction(EmptyElement, InstanceObject);
					}

					// 启动信息 →依赖信息实例（质性 65600）→ CannedData → 依赖入口超索引流。
					ReleaseElementFunction(EmptyElement, QualityElement);
					GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CoreKRSDependInformation;
					UIntToSuperIndexFunction(UIntElement, QualityElement);
					if (CoreKRSReadSlotInstance(QualityElement, StartInfo, InstanceSuperIndex)) {
						CoreKRSReadObject(Domain, InstanceSuperIndex, InstanceObject);
						ReleaseElementFunction(EmptyElement, InstanceSuperIndex);

						ReleaseElementFunction(EmptyElement, QualityElement);
						GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
						UIntToSuperIndexFunction(UIntElement, QualityElement);
						Element DependInformation;
						if (CoreKRSReadSlotInstance(QualityElement, InstanceObject, DependInformation)) {
							CoreKRSLoginDependInformation(EntrySuperIndex, DependInformation, Dictionaries);
							ReleaseElementFunction(EmptyElement, DependInformation);
						}
						ZeroElementFunction(EmptyElement, InstanceObject);
					}

					// 文件夹+相对地址 → 打开字典对象 → CannedData → ISID → 首区间首超索引。
					if (!NullElementSetTest(FolderAddress, NullElementSet) &&
						!NullElementSetTest(RelativeAddress, NullElementSet)) {
						CoreKRSJoinFileAddress(FolderAddress, RelativeAddress, FileAddress);
						if (CoreKRSReadFileObject(FileAddress, DictObject)) {
							// 字典对象的数据序偶（CannedData 类质性，序偶按质性升序在首位）：
							// 其质性属该知识库自身超索引空间，故不按内核质性查找而直接读序偶0的质料。
							if (GetEleOrderSize(GetEleOrder(DictObject, 0)) != 0) {
								Element& DictInfoView = GetEleOrder(GetEleOrder(GetEleOrder(DictObject, 0), 0), 1);
								CopyElementFunction(DictInfoView, DictInformation);
								InformationToIntentionalitySuperIndexDictionariesFunction(DictInformation, DictDictionaries);
								ReleaseElementFunction(EmptyElement, DictInformation);
								ChainResolved = true;

								if (GetEleOrderSize(GetEleOrder(DictDictionaries, ISID_Order)) >= 3) {
									// 以 ISID 首区间首超索引为探针，逐语境探测挂载位置。
									if (CoreKRSProbeContext(Domain,
										GetEleOrder(GetEleOrder(DictDictionaries, ISID_Order), 1), Context)) {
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

					ZeroElementFunction(EmptyElement, StartInfo);
				}

				}
				catch (Element&) {
				}
				ReleaseElementFunction(EmptyElement, QualityElement);
				ReleaseElementFunction(EmptyElement, InstanceSuperIndex);
				ReleaseElementFunction(EmptyElement, FolderAddress);
				ReleaseElementFunction(EmptyElement, RelativeAddress);
				ReleaseElementFunction(EmptyElement, FileAddress);
				// 结构化释放对空元素非法，须先判空。
				if (!NullElementSetTest(DictObject, NullElementSet)) {
					ReleaseIntentionalityObjectFunction(EmptyElement, DictObject);
				}
				ReleaseElementFunction(EmptyElement, DictInformation);
				ZeroElementFunction(EmptyElement, InstanceObject);
				ZeroElementFunction(EmptyElement, StartInfo);

				// 链不可解析（自举内核等不走文件链的知识库）：其对象恒在内核知识库
				// 子检索器语境下，直接记录环境引用。链可解析但探测未命中者属"已登记未装载"，
				// 语境槽留空——待其实际装载时由装载路径写入。
				if (!ChainResolved && NullElementSetTest(GetEleOrder(GetEleOrder(GetEleOrder(
					Dictionaries, CoreKRSD_Order), midI / PageSize),
					(midI % PageSize) * CoreKRSD_OrderSize + CoreKRSD_Context), NullElementSet)) {
					CopyElementFunction(GetEleOrder(Domain, Environment::CoreKRSSuperIndex), Context);
					GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
					GetEleOrder(ParaPair, 1) &= Context;
					PutCoreKRSDictionariesContextFunction(ParaPair, Dictionaries);
				}

				ZeroElementFunction(EmptyElement, Entry);
			}

			ReleaseElementFunction(EmptyElement, QualityElement);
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
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::SIIDI;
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
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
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

		GetEleOrder(ParaOrder, 0) |= CoreKRSSuperIndex;
		GetEleOrder(ParaOrder, 1) |= DictionariesElement;
		FstreamPutIntentionalitySuperIndexDictionariesFunction(ParaOrder, GetEleOrder(Domain, Environment::EES));

		ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, DictionariesElement);

		ZeroElementFunction(EmptyElement, DictionariesIntentionality);
		ZeroElementFunction(EmptyElement, CoreKRSSuperIndex);
		ZeroElementFunction(EmptyElement, IntentionalityManage);

		return true;
	}

	Map UpdateIntentionalitySuperIndexDictionaries(&ElementOrderSet, &NullElementSet, UpdateIntentionalitySuperIndexDictionariesFunction);

	bool LoadCoreKRSDictionariesCMDFunction(Element& Domain, Element& Range)
	{
		using namespace CoreKRSDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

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

		// 字典常驻环境槽：重复装载前先释放旧登记项再反序列化，防旧槽内容泄漏。
		if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 1), CoreKRSD_Parameter), CoreKRSD_End)) != 0) {
			ReleaseCoreKRSDictionariesFunction(EmptyElement, GetEleOrder(Domain, Environment::CoreKRSDictionaries));
			NewCoreKRSDictionariesFunction(EmptyElement, GetEleOrder(Domain, Environment::CoreKRSDictionaries));
			GetEleOrder(Range, 1) |= GetEleOrder(Domain, Environment::CoreKRSDictionaries);
		}

		DataToCoreKRSDictionariesFunction(Information, GetEleOrder(Range, 1));

		// 同步清空管理器索引再重建，防重复登记。
		if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(Range, 2), CoreKRSManager_Struct::CoreKRSM_Parameter), CoreKRSManager_Struct::CoreKRSM_End)) != 0) {
			ReleaseCoreKRSManagerFunction(EmptyElement, GetEleOrder(Range, 2));
			NewCoreKRSManagerFunction(EmptyElement, GetEleOrder(Range, 2));
		}
		DictionariesConstructCoreKRSManagerFunction(GetEleOrder(Range, 1), GetEleOrder(Range, 2));

		// 逐登记项解析启动信息链并探测各知识库已挂载的子检索器语境，写入字典语境槽。
		CoreKRSRecordDictionariesContext(Domain, GetEleOrder(Range, 1));

		ZeroElementFunction(EmptyElement, Information);

		ZeroElementFunction(EmptyElement, IntentionalityElement);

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
			std::cout << "Core KRS Not Found.\n";

			getchar();
			getchar();

			return true;
		}

		unsigned int UInt;

		std::cout << "Release The Intentionality Objects?\n";

		std::cout << "1. Yes.\n";

		std::cout << "2. No.\n";

		std::cin >> UInt;

		if (UInt == 1) {
			// 以被注销的意向性字典为根节点，沿意向性结构递归释放所有意向性对象。
			Element Visited;
			CoreKRSRecursionLogoutObject(Domain, KRSSuperIndex, Visited);

			for (unsigned int midI = 0; midI < GetEleOrderSize(Visited); midI++) {
				ReleaseElementFunction(EmptyElement, GetEleOrder(Visited, midI));
			}
			ReleaseElementFunction(EmptyElement, Visited);
		}

		LogoutCoreKRSDictionariesFunction(KRSSuperIndex, GetEleOrder(Range, 1));
		LogoutCoreKRSManagerFunction(KRSSuperIndex, GetEleOrder(Range, 2));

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

		CoreKRSDictionariesToDataFunction(GetEleOrder(Range, 1), Information);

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

			CoreKRSDictionariesToDataFunction(GetEleOrder(Range, 1), Information);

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
	}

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

	bool CoreKRSManagerCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here Is The List About Core KRS Manager/Dictionaries CMD.\n";

		std::cout << "1. Load Core KRS Dictionaries.\n";

		std::cout << "2. Show All Core KRS.\n";

		std::cout << "3. Login Core KRS.\n";

		std::cout << "4. Logout Core KRS.\n";

		std::cout << "5. Select Core KRS.\n";

		std::cout << "6. Update Core KRS Manager/Dictionaries.\n";

		std::cout << "7. Return.\n";

		std::cout << "101. Reconstruct Core KRS Dictionaries.\n";

		return true;
	}

	Map CoreKRSManagerCMDMainPrintf(&NullElementSet, &NullElementSet, CoreKRSManagerCMDMainPrintfFunction);

	bool CoreKRSManagerCMDMainFunction(Element& Domain, Element& Range)
	{
		using namespace CoreKRSDictionaries_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 5;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element CoreKRSDictionariesSuperIndex;
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CoreKRSDictionaries;
		UIntToSuperIndexFunction(UIntElement, CoreKRSDictionariesSuperIndex);

		// 字典登记表常驻环境槽（Environment::CoreKRSDictionaries），跨菜单会话与插件可用；
		// 管理器为会话级索引，字典已有登记而管理器为空时重建（如重入菜单未再 Load）。
		Element Manager;
		NewCoreKRSManagerFunction(EmptyElement, Manager);

		GetEleOrder(ParaOrder, 0) &= CoreKRSDictionariesSuperIndex;
		GetEleOrder(ParaOrder, 1) |= GetEleOrder(Domain, Environment::CoreKRSDictionaries);
		GetEleOrder(ParaOrder, 2) &= Manager;

		if (GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(ParaOrder, 1), CoreKRSD_Parameter), CoreKRSD_End)) != 0 &&
			GetUIntElement(GetEleOrder(GetEleOrder(GetEleOrder(ParaOrder, 2), CoreKRSManager_Struct::CoreKRSM_Parameter), CoreKRSManager_Struct::CoreKRSM_End)) == 0) {
			DictionariesConstructCoreKRSManagerFunction(GetEleOrder(ParaOrder, 1), GetEleOrder(ParaOrder, 2));
		}

		unsigned int SwitchUInt;

		bool WhileState = true;

		while (WhileState) {

			CoreKRSManagerCMDMainPrintfFunction(EmptyElement, EmptyElement);

			if (!(std::cin >> SwitchUInt)) SwitchUInt = 0;

			switch (SwitchUInt) {
			case 1:
				LoadCoreKRSDictionariesCMDFunction(Domain, ParaOrder);
				break;
			case 2:
				ShowCoreKRSDictionariesCMDFunction(Domain, ParaOrder);
				break;
			case 3:
				LoginCoreKRSDictionariesCMDFunction(Domain, ParaOrder);
				break;
			case 4:
				LogoutCoreKRSDictionariesCMDFunction(Domain, ParaOrder);
				break;
			case 5:
				SelectCoreKRSDictionariesCMDFunction(Domain, ParaOrder);
				break;
			case 6:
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

		UpdateCoreKRSDictionariesCMDFunction(Domain, ParaOrder);

		CoreKRSDictionariesSuperIndex &= GetEleOrder(ParaOrder, 0);
		Manager &= GetEleOrder(ParaOrder, 2);

		ReleaseCoreKRSManagerFunction(EmptyElement, Manager);

		return true;
	}

	Map CoreKRSManagerCMDMain(&ElementOrderSet, &NullElementSet, CoreKRSManagerCMDMainFunction);

	bool DictionariesCMDMainPrintfFunction(Element& Domain, Element& Range)
	{
		system("cls");

		std::cout << "Here is the list of relevant operations for Dictionaries CMD.\n";

		std::cout << "1. Load Intentionality Super Index Dictionaries.\n";

		std::cout << "2. Update Intentionality Super Index Dictionaries.\n";

		std::cout << "3. Core KRS Dictionaries CMD.\n";

		std::cout << "4. Return.\n";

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
				OpenIntentionalitySuperIndexDictionariesFunction(Domain, EmptyElement);
				break;
			case 2:
				UpdateIntentionalitySuperIndexDictionariesFunction(Domain, EmptyElement);
				break;
			case 3:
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
}