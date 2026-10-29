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

namespace Q_A {

	namespace {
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

			Element QualityElement;
			Element InstanceSuperIndex;

			Element Entry;
			Element StartInfo;
			Element InstanceObject;

			Element FolderAddress;
			Element RelativeAddress;
			Element FileAddress;
			Element DictSIElem;
			ZeroElementFunction(EmptyElement, DictSIElem);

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
				// 链断裂：文件夹/相对地址其一读出一空——区别于「无文件链」
				// 的内核占位（两者皆空），断裂项不记兜底语境。
				bool ChainPartial = false;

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

					// 启动信息 →字典超索引实例（质性65602）→ CannedData → 字典对象SI。
					ReleaseElementFunction(EmptyElement, QualityElement);
					GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + CoreKRSDictionariesSuperIndexType;
					UIntToSuperIndexFunction(UIntElement, QualityElement);
					if (CoreKRSReadSlotInstance(QualityElement, StartInfo, InstanceSuperIndex)) {
						CoreKRSReadObject(Domain, InstanceSuperIndex, InstanceObject);
						ReleaseElementFunction(EmptyElement, InstanceSuperIndex);
						ReleaseElementFunction(EmptyElement, QualityElement);
						GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
						UIntToSuperIndexFunction(UIntElement, QualityElement);
						CoreKRSReadSlotInstance(QualityElement, InstanceObject, DictSIElem);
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
						if (!NullElementSetTest(DictSIElem, NullElementSet)) {
							// 合并格式：相对地址指合并文件 → 全记录 → 字典SI定位 ISID。
							Element MRecs2;
							ZeroElementFunction(EmptyElement, MRecs2);
							if (CoreKRSReadMergedFile(FileAddress, MRecs2) &&
								CoreKRSMergedDictISID(MRecs2, DictSIElem, DictDictionaries)) {
								ChainResolved = true;
								if (GetEleOrderSize(GetEleOrder(DictDictionaries, ISID_Order)) >= 3) {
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

				if (!ChainResolved &&
					(!NullElementSetTest(FolderAddress, NullElementSet) ||
					 !NullElementSetTest(RelativeAddress, NullElementSet))) {
					ChainPartial = true;
				}

				}
				catch (Element&) {
				}
				ReleaseElementFunction(EmptyElement, QualityElement);
				ReleaseElementFunction(EmptyElement, InstanceSuperIndex);
				ReleaseElementFunction(EmptyElement, FolderAddress);
				ReleaseElementFunction(EmptyElement, RelativeAddress);
				ReleaseElementFunction(EmptyElement, FileAddress);
				ReleaseElementFunction(EmptyElement, DictSIElem);
				// 结构化释放对空元素非法，须先判空。
				if (!NullElementSetTest(DictObject, NullElementSet)) {
					ReleaseIntentionalityObjectFunction(EmptyElement, DictObject);
				}
				ReleaseElementFunction(EmptyElement, DictInformation);
				ZeroElementFunction(EmptyElement, InstanceObject);
				ZeroElementFunction(EmptyElement, StartInfo);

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
			Element& Dictionaries, Element& ISID, unsigned int& KRSOffset, Element& ContextSI);
		static void CoreKRSEnsureKRSContextDependFirst(Element& Domain, Element& EntrySuperIndex,
			Element& Dictionaries, Element& VisitedOrder);
		static void CoreKRSTranslateKRSSymbols(Element& Domain, Element& EntrySuperIndex,
			Element& ContextSI, Element& ISID, Element& Dictionaries);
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
				PushElementOrderFunction(Rec, Records);
			}
			CloseFstreamFunction(EmptyElement, FS);
			ReleaseFstreamFunction(EmptyElement, FS);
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
			SortElementEnvironmentSearcherFunction(EmptyElement,
				GetEleOrder(Domain, Environment::EES));
			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, UIntElement);
		}

		// 合并库全量重写：按 ISID 逐 SI 读语境对象 → {SI,Obj} 记录写入单文件。
		static bool CoreKRSWriteMergedKRSObjects(Element& Domain, Element& ContextSI,
			Element& ISID, Element& FileAddress)
		{
			using namespace IntentionalitySuperIndexDictionaries_Struct;
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);

			Element& Order = GetEleOrder(ISID, ISID_Order);
			unsigned int Sz = GetEleOrderSize(Order);
			if (Sz < 2) {
				ReleaseElementFunction(EmptyElement, ParaOrder);
				ReleaseElementFunction(EmptyElement, UIntElement);
				return false;
			}
			unsigned int BaseI = Sz == 2 ? 0 : 1;
			unsigned int Length = Sz == 2 ? 1 : GetUIntElement(GetEleOrder(Order, 0));

			Element Records;
			GetUIntElement(UIntElement) = 0;
			UIntNewElementOrderFunction(UIntElement, Records);
			for (unsigned int midI = 0; midI < Length; midI++) {
				Element First;
				CopyElementFunction(GetEleOrder(Order, BaseI + (midI << 1)), First);
				Element& End = GetEleOrder(Order, BaseI + (midI << 1) + 1);
				Element Next, Pair, Obj;
				Element BoolE;
				NewBoolElementFunction(EmptyElement, BoolE);
				while (true) {
					GetEleOrder(ParaOrder, 0) |= First;
					GetEleOrder(ParaOrder, 1) |= End;
					ElementEqualFunction(ParaOrder, BoolE);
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

			bool Ok = false;
			try {
				Ok = CoreKRSWriteRecordsToFile(FileAddress, Records);
			}
			catch (...) {
				Ok = false;
			}
			CoreKRSReleaseMergedRecords(Records);
			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return Ok;
		}

		// 语境命中合并映射 → 全量重写合并文件；未命中返回 false（走旧逐文件路径）。
		static bool CoreKRSPersistMergedIfNeeded(Element& Domain, Element& ContextSI, Element& ISID)
		{
			Element MInfo;
			if (!ReadKRSMergedFileDictionariesFunction(ContextSI, MInfo)) return false;
			bool Ok = false;
			try {
				Ok = CoreKRSWriteMergedKRSObjects(Domain, ContextSI, ISID,
					GetEleOrder(MInfo, 0));
			}
			catch (...) {
				Ok = false;
			}
			ZeroElementFunction(EmptyElement, GetEleOrder(MInfo, 0));
			ZeroElementFunction(EmptyElement, GetEleOrder(MInfo, 1));
			ReleaseElementFunction(EmptyElement, MInfo);
			return Ok;
		}

		// 启动信息含字典超索引槽（质性65602）→ 合并存储：相对地址指合并文件，
		// 字典SI实例 CannedData 给字典对象SI。后三个可选出参回填合并产物（挂载复用）。
		static bool CoreKRSResolveKRSFile(Element& Domain, Element& EntrySuperIndex,
			Element& ISID, Element& FolderAddress, Element* MergedFileAddress = nullptr,
			Element* MergedRecords = nullptr, Element* MergedDictSI = nullptr)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			Element QualityElement;
			Element InstanceSuperIndex;
			Element Entry;
			Element StartInfo;
			Element InstanceObject;
			Element RelativeAddress;
			Element FileAddress;
			Element DictObject;
			Element DictInformation;
			Element DictSIElem;
			Element MRecs;
			ZeroElementFunction(EmptyElement, DictSIElem);
			ZeroElementFunction(EmptyElement, MRecs);

			bool Resolved = false;
			try {
				CoreKRSReadObject(Domain, EntrySuperIndex, Entry);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CoreKRSDExecuteInformation;
				UIntToSuperIndexFunction(UIntElement, QualityElement);
				if (CoreKRSReadSlotInstance(QualityElement, Entry, InstanceSuperIndex)) {
					CoreKRSReadObject(Domain, InstanceSuperIndex, StartInfo);
					ReleaseElementFunction(EmptyElement, InstanceSuperIndex);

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

					// 启动信息 →字典超索引实例（质性65602）→ CannedData → 字典对象SI。
					ReleaseElementFunction(EmptyElement, QualityElement);
					GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + CoreKRSDictionariesSuperIndexType;
					UIntToSuperIndexFunction(UIntElement, QualityElement);
					if (CoreKRSReadSlotInstance(QualityElement, StartInfo, InstanceSuperIndex)) {
						CoreKRSReadObject(Domain, InstanceSuperIndex, InstanceObject);
						ReleaseElementFunction(EmptyElement, InstanceSuperIndex);
						ReleaseElementFunction(EmptyElement, QualityElement);
						GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
						UIntToSuperIndexFunction(UIntElement, QualityElement);
						CoreKRSReadSlotInstance(QualityElement, InstanceObject, DictSIElem);
						ZeroElementFunction(EmptyElement, InstanceObject);
					}
					ZeroElementFunction(EmptyElement, StartInfo);
				}
			}
			catch (Element&) {
			}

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

			ReleaseElementFunction(EmptyElement, QualityElement);
			ReleaseElementFunction(EmptyElement, InstanceSuperIndex);
			ReleaseElementFunction(EmptyElement, RelativeAddress);
			ReleaseElementFunction(EmptyElement, DictSIElem);
			if (!NullElementSetTest(MRecs, NullElementSet)) {
				CoreKRSReleaseMergedRecords(MRecs);
			}
			if (!NullElementSetTest(DictObject, NullElementSet)) {
				ReleaseIntentionalityObjectFunction(EmptyElement, DictObject);
			}
			ZeroElementFunction(EmptyElement, Entry);
			ZeroElementFunction(EmptyElement, StartInfo);
			ZeroElementFunction(EmptyElement, InstanceObject);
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

	ReleaseElementFunction(EmptyElement, BelongQuality);
	ReleaseElementFunction(EmptyElement, BaseInfoType);
	ReleaseElementFunction(EmptyElement, BoolElement);
	ReleaseElementFunction(EmptyElement, UIntElement);
	ReleaseElementFunction(EmptyElement, ParaPair);
}

		// 解析登记项启动信息链 → DLL 信息实例（质性 65577）→ CannedData 地址流
		// （拥有拷贝输出，调用方 Release）；链任一环节缺失返回 false。
		static bool CoreKRSResolveKRSDllAddress(Element& Domain, Element& EntrySuperIndex,
			Element& DllAddress)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);

			Element QualityElement;
			Element InstanceSuperIndex;
			Element Entry;
			Element StartInfo;
			Element InstanceObject;

			bool Resolved = false;
			try {
				CoreKRSReadObject(Domain, EntrySuperIndex, Entry);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CoreKRSDExecuteInformation;
				UIntToSuperIndexFunction(UIntElement, QualityElement);
				if (CoreKRSReadSlotInstance(QualityElement, Entry, InstanceSuperIndex)) {
					CoreKRSReadObject(Domain, InstanceSuperIndex, StartInfo);
					ReleaseElementFunction(EmptyElement, InstanceSuperIndex);

					ReleaseElementFunction(EmptyElement, QualityElement);
					GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + CoreKRSDllInformationType;
					UIntToSuperIndexFunction(UIntElement, QualityElement);
					if (CoreKRSReadSlotInstance(QualityElement, StartInfo, InstanceSuperIndex)) {
						CoreKRSReadObject(Domain, InstanceSuperIndex, InstanceObject);
						ReleaseElementFunction(EmptyElement, InstanceSuperIndex);
						ReleaseElementFunction(EmptyElement, QualityElement);
						GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CannedData;
						UIntToSuperIndexFunction(UIntElement, QualityElement);
						Resolved = CoreKRSReadSlotInstance(QualityElement, InstanceObject, DllAddress);
						ZeroElementFunction(EmptyElement, InstanceObject);
					}
					ZeroElementFunction(EmptyElement, StartInfo);
				}
			}
			catch (Element&) {
			}

			ReleaseElementFunction(EmptyElement, QualityElement);
			ReleaseElementFunction(EmptyElement, InstanceSuperIndex);
			ReleaseElementFunction(EmptyElement, UIntElement);
			ZeroElementFunction(EmptyElement, Entry);
			ZeroElementFunction(EmptyElement, StartInfo);
			ZeroElementFunction(EmptyElement, InstanceObject);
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
			Element& Dictionaries, Element& ISID, unsigned int& KRSOffset, Element& ContextSI)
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

				// 符号转译：文件中跨库槽位是符号占位 SI，按 DependOrder
				// 序位置的实际依赖库换回目标 SI（无符号表则空转）。
				CoreKRSTranslateKRSSymbols(Domain, EntrySuperIndex, ContextSI,
					ISID, Dictionaries);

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
			CoreKRSBridgeKRSMaps(Domain, EntrySuperIndex, Dictionaries, KRSOffset);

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

		// ===== 依赖库质性/质料符号表 =====
		// 跨库序偶槽位在对象文件中写本库符号占位对象 SI（防止所依赖的多个
		// 知识库下出现重复超索引干扰判断）；符号对象带 ShowStream=符号名
		// （KRSQ<依赖序索引>_<目标SI UInt> / KRSM<依赖序索引>_<目标SI UInt>，
		// 表内符号名唯一）+ CannedData={依赖序索引, 目标SI}。
		// 符号表实例对象（本库空间意向性对象）挂启动信息实例：
		//   质性=ISIOffset+CoreKRSQualitySymbolTable   → 质性符号表实例 SI
		//   质性=ISIOffset+CoreKRSMaterialSymbolTable  → 质料符号表实例 SI
		// 表实例序偶 = {质性=符号占位SI → 质料=序{依赖序索引 u32, 目标SI}}。
		// 装载：文件中符号SI → 按 DependOrder[i] 的实际依赖知识库转译为目标 SI；
		// 写回：序偶中的外部库 SI → 查/建符号 → 写符号SI（写完恢复运行时值）。

		// 读启动信息实例挂接的符号表实例 SI（内核语境读取）。
		// 返回 false = 未挂接，TableInstanceSI 为空。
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

		// 依赖序第 i 项知识库的私有段基址（其 ISID 首元素 UInt>>16）。
		// 链不可解析返回 false。
		static bool CoreKRSDependBaseSegment(Element& Domain, Element& DependEntrySI,
			unsigned int& BaseSegment)
		{
			using namespace IntentionalitySuperIndexDictionaries_Struct;

			Element ISID;
			NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID);
			Element FolderAddress;
			bool Resolved = false;
			if (CoreKRSResolveKRSFile(Domain, DependEntrySI, ISID, FolderAddress) &&
				GetEleOrderSize(GetEleOrder(ISID, ISID_Order)) >= 3) {
				Element UIntElement;
				NewUIntElementFunction(EmptyElement, UIntElement);
				SuperIndexToUIntFunction(GetEleOrder(GetEleOrder(ISID, ISID_Order), 1), UIntElement);
				BaseSegment = GetUIntElement(UIntElement) >> 16;
				Resolved = true;
			}
			ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID);
			if (!NullElementSetTest(FolderAddress, NullElementSet)) {
				ReleaseElementFunction(EmptyElement, FolderAddress);
			}
			return Resolved;
		}

		// 在指定语境中探测元素（超索引形态）是否注册（非异常路径）。
		static bool CoreKRSContextSelectSI(Element& ContextSI, Element& SIElem, Element& EES)
		{
			using namespace EES_Base_Struct;

			Element SearcherEle;
			Element BoolElement;
			NewBoolElementFunction(EmptyElement, BoolElement);
			Element PairSelect;
			NewOrderedPairFunction(EmptyElement, PairSelect);

			unsigned int SubEESNumber = GetEleOrder(EES, EESSubEES).Size / sizeof(Element);
			for (unsigned int midI = 0; midI < SubEESNumber; midI++) {
				GetEleOrder(PairSelect, 0) |= ContextSI;
				GetEleOrder(PairSelect, 1) |= GetEleOrder(GetEleOrder(
					GetEleOrder(EES, EESSubEES), midI), SubEESSuperIndex);
				ElementEqualFunction(PairSelect, BoolElement);
				if (GetBoolElement(BoolElement)) {
					SearcherEle |= GetEleOrder(GetEleOrder(
						GetEleOrder(EES, EESSubEES), midI), SubEESEle);
					break;
				}
			}
			ReleaseElementFunction(EmptyElement, BoolElement);
			ReleaseElementFunction(EmptyElement, PairSelect);

			if (NullElementSetTest(SearcherEle, NullElementSet)) {
				return false;
			}

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			Element SelectResult;
			NewUIntElementFunction(EmptyElement, SelectResult);

			GetEleOrder(ParaPair, 0) |= SIElem;
			GetEleOrder(ParaPair, 1) |= SearcherEle;
			SelectSuperIndexSubEESFunction(ParaPair, SelectResult);

			bool Hit = GetUIntElement(SelectResult) != UINT_MAX;

			ReleaseElementFunction(EmptyElement, SelectResult);
			ReleaseElementFunction(EmptyElement, ParaPair);
			ZeroElementFunction(EmptyElement, SearcherEle);
			return Hit;
		}

		// 装载转译：把 ContextSI 语境中 ISID 全部对象的跨库槽位从
		// 符号占位 SI 换回实际目标 SI。
		// 按 DependOrder[依赖序索引] 的当前实际依赖库校验——索引越界
		// （依赖声明缺失）的符号保留占位（运行时该槽语义失效但不破坏结构）。
		static void CoreKRSTranslateKRSSymbols(Element& Domain, Element& EntrySuperIndex,
			Element& ContextSI, Element& ISID, Element& Dictionaries)
		{
			using namespace IntentionalitySuperIndexDictionaries_Struct;

			Element QTableSI;
			Element MTableSI;
			bool HasQ = CoreKRSReadSymbolTableInstance(Domain, EntrySuperIndex,
				IntentionalitySuperIndex::CoreKRSQualitySymbolTable, QTableSI);
			bool HasM = CoreKRSReadSymbolTableInstance(Domain, EntrySuperIndex,
				IntentionalitySuperIndex::CoreKRSMaterialSymbolTable, MTableSI);
			if (!HasQ && !HasM) {
				return;
			}

			Element QTable;
			Element MTable;
			if (HasQ) {
				CoreKRSReadSymbolTableObject(Domain, ContextSI, QTableSI, QTable);
				HasQ = !NullElementSetTest(QTable, NullElementSet);
			}
			if (HasM) {
				CoreKRSReadSymbolTableObject(Domain, ContextSI, MTableSI, MTable);
				HasM = !NullElementSetTest(MTable, NullElementSet);
			}
			if (!HasQ && !HasM) {
				ReleaseElementFunction(EmptyElement, QTableSI);
				ReleaseElementFunction(EmptyElement, MTableSI);
				ZeroElementFunction(EmptyElement, QTable);
				ZeroElementFunction(EmptyElement, MTable);
				return;
			}

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			Element BoolElement;
			NewBoolElementFunction(EmptyElement, BoolElement);

			// 自身登记项的运行时依赖序（符号依赖序索引的运行时语境）。
			Element DependOrder;
			GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
			GetEleOrder(ParaPair, 1) |= Dictionaries;
			ReadCoreKRSDictionariesDependFunction(ParaPair, DependOrder);
			unsigned int DepCount = NullElementSetTest(DependOrder, NullElementSet) ?
				0 : GetEleOrderSize(DependOrder);

			Element Object;
			Element FirstSuperIndex;
			Element NextSuperIndex;
			unsigned int midI;
			unsigned int Length = GetUIntElement(GetEleOrder(GetEleOrder(ISID, ISID_Order), 0));
			for (midI = 0; midI < Length; midI++) {
				CopyElementFunction(GetEleOrder(GetEleOrder(ISID, ISID_Order),
					(midI << 1) | 0x1), FirstSuperIndex);
				bool WhileState = true;
				while (WhileState) {
					GetEleOrder(ParaPair, 0) |= FirstSuperIndex;
					GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(ISID, ISID_Order),
						(midI + 1) << 1);
					ElementEqualFunction(ParaPair, BoolElement);
					if (GetBoolElement(BoolElement)) {
						WhileState = false;
					}

					// 符号表实例对象自身不转译（其序偶质性即符号占位 SI）。
					bool IsTable = false;
					if (HasQ) {
						GetEleOrder(ParaPair, 0) |= FirstSuperIndex;
						GetEleOrder(ParaPair, 1) |= QTableSI;
						ElementEqualFunction(ParaPair, BoolElement);
						IsTable = GetBoolElement(BoolElement);
					}
					if (!IsTable && HasM) {
						GetEleOrder(ParaPair, 0) |= FirstSuperIndex;
						GetEleOrder(ParaPair, 1) |= MTableSI;
						ElementEqualFunction(ParaPair, BoolElement);
						IsTable = GetBoolElement(BoolElement);
					}

					if (!IsTable) {
						Element ParaOrder;
						GetUIntElement(UIntElement) = 3;
						UIntNewElementOrderFunction(UIntElement, ParaOrder);
						try {
							GetEleOrder(ParaOrder, 0) |= ContextSI;
							GetEleOrder(ParaOrder, 1) |= FirstSuperIndex;
							GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
							ReadElementEnvironmentSearcherFunction(ParaOrder, Object);
						}
						catch (Element&) {
						}
						ReleaseElementFunction(EmptyElement, ParaOrder);
					}

					if (!NullElementSetTest(Object, NullElementSet)) {
						// 逐序偶：质性槽查质性符号表，质料槽查质料符号表。
						Element& PairOrder = GetEleOrder(Object, 0);
						for (unsigned int midP = 0; midP < GetEleOrderSize(PairOrder); midP++) {
							Element& Pair = GetEleOrder(PairOrder, midP);
							// 质性槽 vs 质性符号表（序偶质性=符号SI 命中→换目标SI）。
							if (HasQ) {
								Element& SymPairs = GetEleOrder(QTable, 0);
								for (unsigned int midJ = 0; midJ < GetEleOrderSize(SymPairs); midJ++) {
									Element& SymPair = GetEleOrder(SymPairs, midJ);
									GetEleOrder(ParaPair, 0) |= GetEleOrder(Pair, 0);
									GetEleOrder(ParaPair, 1) |= GetEleOrder(SymPair, 0);
									ElementEqualFunction(ParaPair, BoolElement);
									if (GetBoolElement(BoolElement)) {
										// 条目质料扁平字节 [u32依赖索引|目标SI字节]。
										Element& Entry = GetEleOrder(SymPair, 1);
										if (Entry.KeySpace != nullptr &&
											Entry.Size > sizeof(unsigned int) &&
											Entry.Size <= sizeof(unsigned int) + 4) {
											unsigned int DepIndex = *(unsigned int*)Entry.KeySpace;
											if (DepIndex < DepCount) {
												Element TargetView;
												TargetView.Size = Entry.Size - sizeof(unsigned int);
												TargetView.KeySpace = Entry.KeySpace + sizeof(unsigned int);
												Element TargetCopy;
												CopyElementFunction(TargetView, TargetCopy);
												ZeroElementFunction(EmptyElement, TargetView);
												GetEleOrder(Pair, 0) &= TargetCopy;
											}
										}
										break;
									}
								}
							}
							// 质料槽 vs 质料符号表（元素等值命中符号占位 SI→换目标SI）。
							if (HasM) {
								Element& SymPairs = GetEleOrder(MTable, 0);
								for (unsigned int midJ = 0; midJ < GetEleOrderSize(SymPairs); midJ++) {
									Element& SymPair = GetEleOrder(SymPairs, midJ);
									GetEleOrder(ParaPair, 0) |= GetEleOrder(Pair, 1);
									GetEleOrder(ParaPair, 1) |= GetEleOrder(SymPair, 0);
									ElementEqualFunction(ParaPair, BoolElement);
									if (GetBoolElement(BoolElement)) {
										Element& Entry = GetEleOrder(SymPair, 1);
										if (Entry.KeySpace != nullptr &&
											Entry.Size > sizeof(unsigned int) &&
											Entry.Size <= sizeof(unsigned int) + 4) {
											unsigned int DepIndex = *(unsigned int*)Entry.KeySpace;
											if (DepIndex < DepCount) {
												Element TargetView;
												TargetView.Size = Entry.Size - sizeof(unsigned int);
												TargetView.KeySpace = Entry.KeySpace + sizeof(unsigned int);
												Element TargetCopy;
												CopyElementFunction(TargetView, TargetCopy);
												ZeroElementFunction(EmptyElement, TargetView);
												GetEleOrder(Pair, 1) &= TargetCopy;
											}
										}
										break;
									}
								}
							}
						}
						ZeroElementFunction(EmptyElement, Object);
					}

					SuperIndexSuccessFunction(FirstSuperIndex, NextSuperIndex);
					ReleaseElementFunction(EmptyElement, FirstSuperIndex);
					FirstSuperIndex &= NextSuperIndex;
				}
				ReleaseElementFunction(EmptyElement, FirstSuperIndex);
			}

			ZeroElementFunction(EmptyElement, DependOrder);
			ZeroElementFunction(EmptyElement, Object);
			ReleaseElementFunction(EmptyElement, BoolElement);
			ReleaseElementFunction(EmptyElement, ParaPair);
			ZeroElementFunction(EmptyElement, QTable);
			ZeroElementFunction(EmptyElement, MTable);
			ReleaseElementFunction(EmptyElement, QTableSI);
			ReleaseElementFunction(EmptyElement, MTableSI);
		}

		// 在符号表实例对象中反查 {依赖序索引, 目标SI} 对应的符号占位 SI。
		// TableObject 为表实例对象（本库语境读出的共享视图）；命中输出
		// SymbolSI（视图，调用方不得 Release——Zero 即可）并返回 true。
		static bool CoreKRSFindSymbol(Element& TableObject, unsigned int DependIndex,
			Element& TargetSI, Element& SymbolSI)
		{
			Element BoolElement;
			NewBoolElementFunction(EmptyElement, BoolElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			bool Found = false;
			Element& SymPairs = GetEleOrder(TableObject, 0);
			for (unsigned int midJ = 0; midJ < GetEleOrderSize(SymPairs); midJ++) {
				Element& SymPair = GetEleOrder(SymPairs, midJ);
				Element& Entry = GetEleOrder(SymPair, 1);
				// 条目质料是扁平字节 [u32依赖索引|目标SI字节]：
				// size=4+SI(1~4B) → 5~8 字节。其余质料（表名串等）跳过。
				if (Entry.KeySpace == nullptr ||
					Entry.Size <= sizeof(unsigned int) ||
					Entry.Size > sizeof(unsigned int) + 4) {
					continue;
				}
				if (*(unsigned int*)Entry.KeySpace != DependIndex) {
					continue;
				}
				Element TargetView;
				TargetView.Size = Entry.Size - sizeof(unsigned int);
				TargetView.KeySpace = Entry.KeySpace + sizeof(unsigned int);
				GetEleOrder(ParaPair, 0) |= TargetView;
				GetEleOrder(ParaPair, 1) |= TargetSI;
				ElementEqualFunction(ParaPair, BoolElement);
				// 视图元素：KeySpace 指向共享存储，析构前必须清零。
				ZeroElementFunction(EmptyElement, TargetView);
				if (GetBoolElement(BoolElement)) {
					SymbolSI |= GetEleOrder(SymPair, 0);
					Found = true;
					break;
				}
			}
			ReleaseElementFunction(EmptyElement, BoolElement);
			ReleaseElementFunction(EmptyElement, ParaPair);
			return Found;
		}

		// 确保启动信息实例挂接了符号表实例对象（本库空间）。
		// 须在本库管理界面语境中调用（RecursionLogin 经 Quote_IntentionalityAllotor
		// 向本库分配超索引，对象注册进本库语境）。返回 true=已存在。
		static bool CoreKRSEnsureSymbolTableInstance(Element& Domain, Element& EntrySuperIndex,
			unsigned int TableOffset, Element& ContextSI, Element& TableInstanceSI)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			if (CoreKRSReadSymbolTableInstance(Domain, EntrySuperIndex, TableOffset,
				TableInstanceSI)) {
				return true;
			}

			// 新建：本库管理器分配 SI 并注册空对象。
			IntentionalityCMDRecursionLoginFunction(Domain, TableInstanceSI);

			// 表实例对象写 ShowStream 符号名（表内查重的"表名"层面）。
			Element TableObject;
			GetEleOrder(ParaOrder, 0) |= ContextSI;
			GetEleOrder(ParaOrder, 1) |= TableInstanceSI;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			try {
				ReadElementEnvironmentSearcherFunction(ParaOrder, TableObject);
			}
			catch (Element&) {
			}

			if (!NullElementSetTest(TableObject, NullElementSet)) {
				Element ShowSuperIndex;
				GetUIntElement(UIntElement) = KRSIntentionalityISIOffset +
					IntentionalitySuperIndex::ShowStream;
				UIntToSuperIndexFunction(UIntElement, ShowSuperIndex);
				Element Index;
				CoreKRSEnsureSlot(ShowSuperIndex, TableObject, Index);

				char NameBuf[64];
				sprintf_s(NameBuf, "KRS %s Symbol Table",
					TableOffset == IntentionalitySuperIndex::CoreKRSQualitySymbolTable ?
					"Quality" : "Material");
				unsigned int NameLength = (unsigned int)strlen(NameBuf) + 1;
				Element NameElement;
				GetUIntElement(UIntElement) = NameLength;
				ResizeElementFunction(UIntElement, NameElement);
				memcpy_s(NameElement.KeySpace, NameLength, NameBuf, NameLength);

				GetEleOrder(ParaPair, 0) |= Index;
				GetEleOrder(ParaPair, 1) &= NameElement;
				PutIntentionalityObjectFunction(ParaPair, TableObject);

				ReleaseElementFunction(EmptyElement, Index);
				ReleaseElementFunction(EmptyElement, ShowSuperIndex);
				ZeroElementFunction(EmptyElement, TableObject);
			}

			// 挂接启动信息实例：入口→启动信息→PutSlotInstance。
			Element QualityElement;
			Element StartInfoSI;
			Element StartInfoObject;
			Element EntryObject;
			CoreKRSReadObject(Domain, EntrySuperIndex, EntryObject);
			GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset +
				IntentionalitySuperIndex::CoreKRSDExecuteInformation;
			UIntToSuperIndexFunction(UIntElement, QualityElement);
			if (CoreKRSReadSlotInstance(QualityElement, EntryObject, StartInfoSI)) {
				CoreKRSReadObject(Domain, StartInfoSI, StartInfoObject);
				ReleaseElementFunction(EmptyElement, QualityElement);
				GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + TableOffset;
				UIntToSuperIndexFunction(UIntElement, QualityElement);
				CoreKRSPutSlotInstance(Domain, QualityElement, TableInstanceSI, StartInfoObject);

				// 挂接立即落盘：启动信息对象属内核语境（内核 ISID），
				// 本库 Update 只写本库对象——不写则会话结束挂接丢失，
				// 重启转译读不到表实例、符号无法还原。
				{
					Element Fstream;
					NewFstreamFunction(EmptyElement, Fstream);
					Element FstreamAddress;
					IntentionalitySuperIndexToTxtAddressFunction(StartInfoSI,
						FstreamAddress);
					GetUIntElement(UIntElement) =
						std::ios::out | std::ios::trunc | std::ios::binary;
					GetEleOrder(ParaOrder, 0) |= FstreamAddress;
					GetEleOrder(ParaOrder, 1) |= UIntElement;
					OpenFstreamByParaFunction(ParaOrder, Fstream);
					ReleaseElementFunction(EmptyElement, FstreamAddress);
					FstreamWriteIntentionalityObjectFunction(StartInfoObject, Fstream);
					CloseFstreamFunction(EmptyElement, Fstream);
					ReleaseFstreamFunction(EmptyElement, Fstream);
				}
				ZeroElementFunction(EmptyElement, StartInfoObject);
			}
			ReleaseElementFunction(EmptyElement, QualityElement);
			ReleaseElementFunction(EmptyElement, StartInfoSI);
			ZeroElementFunction(EmptyElement, EntryObject);
			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, ParaPair);
			return false;
		}

		// 在符号表中确保 {依赖序索引, 目标SI} 的符号存在：命中复用，缺失新建
		// （本库分配占位 SI + 符号名 + CannedData={依赖索引,目标SI} + 表内登记序偶）。
		// TableObject 为表实例对象共享视图。输出 SymbolSI 为独立元素（调用方持有）。
		static void CoreKRSEnsureSymbol(Element& Domain, Element& EntrySuperIndex,
			Element& ContextSI, unsigned int TableOffset, Element& TableInstanceSI,
			Element& TableObject, unsigned int DependIndex, Element& TargetSI,
			Element& SymbolSI)
		{
			Element FoundSI;
			if (CoreKRSFindSymbol(TableObject, DependIndex, TargetSI, FoundSI)) {
				CopyElementFunction(FoundSI, SymbolSI);
				ZeroElementFunction(EmptyElement, FoundSI);
				return;
			}

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);

			// 符号名 KRSQ<dep>_<target> / KRSM<dep>_<target>（表内唯一）——
			// 自动名按 {依赖序索引, 目标SI} 生成天然唯一；建符号前的
			// CoreKRSFindSymbol 反查保证同 {dep,target} 复用不重复建。
			char NameBuf[64];
			{
				Element TargetUIntEle;
				NewUIntElementFunction(EmptyElement, TargetUIntEle);
				SuperIndexToUIntFunction(TargetSI, TargetUIntEle);
				sprintf_s(NameBuf, "KRS%c%u_%u",
					TableOffset == IntentionalitySuperIndex::CoreKRSQualitySymbolTable ? 'Q' : 'M',
					DependIndex, GetUIntElement(TargetUIntEle));
				ReleaseElementFunction(EmptyElement, TargetUIntEle);
			}

			// 本库分配符号占位 SI + 注册空对象。
			IntentionalityCMDRecursionLoginFunction(Domain, SymbolSI);

			// 符号对象写 ShowStream=符号名 + CannedData={dep,target}（冗余可读信息）。
			Element SymbolObject;
			GetEleOrder(ParaOrder, 0) |= ContextSI;
			GetEleOrder(ParaOrder, 1) |= SymbolSI;
			GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
			try {
				ReadElementEnvironmentSearcherFunction(ParaOrder, SymbolObject);
			}
			catch (Element&) {
			}

			if (!NullElementSetTest(SymbolObject, NullElementSet)) {
				Element ShowSuperIndex;
				GetUIntElement(UIntElement) = KRSIntentionalityISIOffset +
					IntentionalitySuperIndex::ShowStream;
				UIntToSuperIndexFunction(UIntElement, ShowSuperIndex);
				Element Index;
				CoreKRSEnsureSlot(ShowSuperIndex, SymbolObject, Index);

				unsigned int NameLength = (unsigned int)strlen(NameBuf) + 1;
				Element NameElement;
				GetUIntElement(UIntElement) = NameLength;
				ResizeElementFunction(UIntElement, NameElement);
				memcpy_s(NameElement.KeySpace, NameLength, NameBuf, NameLength);
				GetEleOrder(ParaPair, 0) |= Index;
				GetEleOrder(ParaPair, 1) &= NameElement;
				PutIntentionalityObjectFunction(ParaPair, SymbolObject);
				ReleaseElementFunction(EmptyElement, Index);
				ReleaseElementFunction(EmptyElement, ShowSuperIndex);

				Element CannedSuperIndex;
				GetUIntElement(UIntElement) = KRSIntentionalityISIOffset +
					IntentionalitySuperIndex::CannedData;
				UIntToSuperIndexFunction(UIntElement, CannedSuperIndex);
				CoreKRSEnsureSlot(CannedSuperIndex, SymbolObject, Index);

				Element CannedData;
				GetUIntElement(UIntElement) = sizeof(unsigned int) + TargetSI.Size;
				ResizeElementFunction(UIntElement, CannedData);
				*(unsigned int*)CannedData.KeySpace = DependIndex;
				memcpy_s(CannedData.KeySpace + sizeof(unsigned int), TargetSI.Size,
					TargetSI.KeySpace, TargetSI.Size);
				GetEleOrder(ParaPair, 0) |= Index;
				GetEleOrder(ParaPair, 1) &= CannedData;
				PutIntentionalityObjectFunction(ParaPair, SymbolObject);
				ReleaseElementFunction(EmptyElement, Index);
				ReleaseElementFunction(EmptyElement, CannedSuperIndex);
				ZeroElementFunction(EmptyElement, SymbolObject);
			}

			// 表实例登记序偶 {符号SI → 字节流[u32依赖索引|目标SI字节]}。
			// 质料必须是扁平字节——序元素落盘会写出 Element 结构体
			// 原始字节（含指针），重载后即垃圾。
			{
				Element Index;
				NewUIntElementFunction(EmptyElement, Index);
				AddIntentionalityObjectFunction(SymbolSI, TableObject);
				GetEleOrder(ParaPair, 0) |= SymbolSI;
				GetEleOrder(ParaPair, 1) |= TableObject;
				SelectIntentionalityObjectFunction(ParaPair, Index);

				Element EntryBytes;
				GetUIntElement(UIntElement) = sizeof(unsigned int) + TargetSI.Size;
				ResizeElementFunction(UIntElement, EntryBytes);
				*(unsigned int*)EntryBytes.KeySpace = DependIndex;
				memcpy_s(EntryBytes.KeySpace + sizeof(unsigned int), TargetSI.Size,
					TargetSI.KeySpace, TargetSI.Size);

				GetEleOrder(ParaPair, 0) |= Index;
				GetEleOrder(ParaPair, 1) &= EntryBytes;
				PutIntentionalityObjectFunction(ParaPair, TableObject);
				ReleaseElementFunction(EmptyElement, Index);
			}

			ReleaseElementFunction(EmptyElement, ParaPair);
			ReleaseElementFunction(EmptyElement, ParaOrder);
		}

		// 在符号表实例对象中反查"目标 SI"对应的符号占位 SI（不限依赖序索引——
		// 写回符号化时先按值反查，命中即复用）。
		// 命中输出 SymbolSI 为视图（Zero 释放）。
		static bool CoreKRSFindSymbol_Reverse(Element& TableObject, Element& TargetSI,
			Element& SymbolSI)
		{
			Element BoolElement;
			NewBoolElementFunction(EmptyElement, BoolElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);

			bool Found = false;
			Element& SymPairs = GetEleOrder(TableObject, 0);
			for (unsigned int midJ = 0; midJ < GetEleOrderSize(SymPairs); midJ++) {
				Element& SymPair = GetEleOrder(SymPairs, midJ);
				Element& Entry = GetEleOrder(SymPair, 1);
				// 条目质料是扁平字节 [u32依赖索引|目标SI字节]（5~8 字节）。
				if (Entry.KeySpace == nullptr ||
					Entry.Size <= sizeof(unsigned int) ||
					Entry.Size > sizeof(unsigned int) + 4) {
					continue;
				}
				Element TargetView;
				TargetView.Size = Entry.Size - sizeof(unsigned int);
				TargetView.KeySpace = Entry.KeySpace + sizeof(unsigned int);
				GetEleOrder(ParaPair, 0) |= TargetView;
				GetEleOrder(ParaPair, 1) |= TargetSI;
				ElementEqualFunction(ParaPair, BoolElement);
				// 视图元素：KeySpace 指向共享存储，析构前必须清零。
				ZeroElementFunction(EmptyElement, TargetView);
				if (GetBoolElement(BoolElement)) {
					SymbolSI |= GetEleOrder(SymPair, 0);
					Found = true;
					break;
				}
			}
			ReleaseElementFunction(EmptyElement, BoolElement);
			ReleaseElementFunction(EmptyElement, ParaPair);
			return Found;
		}

		// 记录一条符号化改动：{对象SI拷贝, u32序偶序号, u32槽位, 原值拷贝} 压入
		// ChangeOrder（元素序的序偶序；元素序=4元序）。
		static void CoreKRSRecordSymbolChange(Element& ChangeOrder, Element& ObjectSI,
			unsigned int PairIndex, unsigned int Slot, Element& OldValue)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element Change;
			GetUIntElement(UIntElement) = 4;
			UIntNewElementOrderFunction(UIntElement, Change);
			GetEleOrder(Change, 0) |= ObjectSI;
			NewUIntElementFunction(EmptyElement, GetEleOrder(Change, 1));
			GetUIntElement(GetEleOrder(Change, 1)) = PairIndex;
			NewUIntElementFunction(EmptyElement, GetEleOrder(Change, 2));
			GetUIntElement(GetEleOrder(Change, 2)) = Slot;
			CopyElementFunction(OldValue, GetEleOrder(Change, 3));
			PushElementOrderFunction(Change, ChangeOrder);
		}

		// 恢复符号化改动：把 ChangeOrder 记录的槽位换回运行时目标 SI。
		// ChangeOrder 内元素被消耗释放（&&= 转交原值回槽位）。
		static void CoreKRSRestoreSymbolized(Element& Domain, Element& ContextSI,
			Element& ChangeOrder)
		{
			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);

			for (unsigned int midI = 0; midI < GetEleOrderSize(ChangeOrder); midI++) {
				Element& Change = GetEleOrder(ChangeOrder, midI);
				Element& ObjectSI = GetEleOrder(Change, 0);
				unsigned int PairIndex = GetUIntElement(GetEleOrder(Change, 1));
				unsigned int Slot = GetUIntElement(GetEleOrder(Change, 2));

				Element Object;
				GetEleOrder(ParaOrder, 0) |= ContextSI;
				GetEleOrder(ParaOrder, 1) |= ObjectSI;
				GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
				try {
					ReadElementEnvironmentSearcherFunction(ParaOrder, Object);
				}
				catch (Element&) {
				}
				if (!NullElementSetTest(Object, NullElementSet)) {
					Element& PairOrder = GetEleOrder(Object, 0);
					if (PairIndex < GetEleOrderSize(PairOrder)) {
						GetEleOrder(GetEleOrder(PairOrder, PairIndex), Slot) &=
							GetEleOrder(Change, 3);
					}
					ZeroElementFunction(EmptyElement, Object);
				}

				// Change 项逐槽释放：[0] 共享视图 / [1][2] UInt 元素 /
				// [3] 已转交（空）→ 序本体 → 全部归并到 ChangeOrder 统一释放。
				ZeroElementFunction(EmptyElement, ObjectSI);
				ReleaseElementFunction(EmptyElement, GetEleOrder(Change, 1));
				ReleaseElementFunction(EmptyElement, GetEleOrder(Change, 2));
				ReleaseElementFunction(EmptyElement, GetEleOrder(Change, 3));
				ReleaseElementFunction(EmptyElement, Change);
			}
			ReleaseElementFunction(EmptyElement, ChangeOrder);
			ReleaseElementFunction(EmptyElement, ParaOrder);
		}

		// 判定超索引 UInt 值归属的依赖序索引：遍历 DependOrder 各项私有段
		// 基址（高 16 位段号）匹配。返回命中索引，未命中返回 UINT_MAX。
		static unsigned int CoreKRSSegmentDependIndex(Element& Domain, Element& DependOrder,
			unsigned int TargetUInt)
		{
			unsigned int Segment = TargetUInt >> 16;
			for (unsigned int midI = 0; midI < GetEleOrderSize(DependOrder); midI++) {
				unsigned int Base;
				if (CoreKRSDependBaseSegment(Domain, GetEleOrder(DependOrder, midI), Base) &&
					Base == Segment) {
					return midI;
				}
			}
			return UINT_MAX;
		}

		// 写回符号化：遍历本库语境 ISID 对象，外部库引用槽位换成符号占位 SI，
		// 改动记入 ChangeOrder（供写盘后 CoreKRSRestoreSymbolized 恢复运行时值）。
		//   质性槽：SI 非内核段（0x1xxxx）且非本库段 → 质表反查/按依赖段判定
		//     惰性建符号；
		//   质料槽：料表反查命中 → 符号化；未登记值若在某依赖库语境中已注册
		//     （视作跨库对象引用）→ 惰性建料符号。
		// 表实例对象与符号对象自身不符号化（符号 SI 属本库段，段判定天然跳过）。
		// 须在本库管理界面语境中调用（惰性建符号经本库管理器分配 SI）。
		static void CoreKRSSymbolizeKRSObjects(Element& Domain, Element& EntrySuperIndex,
			Element& ContextSI, Element& ISID, Element& Dictionaries, unsigned int KRSOffset,
			Element& ChangeOrder)
		{
			using namespace IntentionalitySuperIndexDictionaries_Struct;

			Element UIntElement;
			NewUIntElementFunction(EmptyElement, UIntElement);
			Element ParaPair;
			NewOrderedPairFunction(EmptyElement, ParaPair);
			Element BoolElement;
			NewBoolElementFunction(EmptyElement, BoolElement);
			Element ParaOrder;
			GetUIntElement(UIntElement) = 3;
			UIntNewElementOrderFunction(UIntElement, ParaOrder);

			// 1. 读两符号表实例（可缺省——符号化发现外部引用时再惰性建）。
			Element QTableSI;
			Element MTableSI;
			bool HasQ = CoreKRSReadSymbolTableInstance(Domain, EntrySuperIndex,
				IntentionalitySuperIndex::CoreKRSQualitySymbolTable, QTableSI);
			bool HasM = CoreKRSReadSymbolTableInstance(Domain, EntrySuperIndex,
				IntentionalitySuperIndex::CoreKRSMaterialSymbolTable, MTableSI);
			Element QTable;
			Element MTable;
			if (HasQ) {
				CoreKRSReadSymbolTableObject(Domain, ContextSI, QTableSI, QTable);
				HasQ = !NullElementSetTest(QTable, NullElementSet);
			}
			if (HasM) {
				CoreKRSReadSymbolTableObject(Domain, ContextSI, MTableSI, MTable);
				HasM = !NullElementSetTest(MTable, NullElementSet);
			}

			// 2. 运行时依赖序（段判定/依赖语境 Select 的依据）。
			Element DependOrder;
			GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
			GetEleOrder(ParaPair, 1) |= Dictionaries;
			ReadCoreKRSDictionariesDependFunction(ParaPair, DependOrder);

			unsigned int OwnSegment = KRSOffset >> 16;

			// 3. 逐对象逐序偶符号化。
			Element Object;
			Element FirstSuperIndex;
			Element NextSuperIndex;
			unsigned int midI;
			unsigned int Length = GetUIntElement(GetEleOrder(GetEleOrder(ISID, ISID_Order), 0));
			for (midI = 0; midI < Length; midI++) {
				CopyElementFunction(GetEleOrder(GetEleOrder(ISID, ISID_Order),
					(midI << 1) | 0x1), FirstSuperIndex);
				bool WhileState = true;
				while (WhileState) {
					GetEleOrder(ParaPair, 0) |= FirstSuperIndex;
					GetEleOrder(ParaPair, 1) |= GetEleOrder(GetEleOrder(ISID, ISID_Order),
						(midI + 1) << 1);
					ElementEqualFunction(ParaPair, BoolElement);
					if (GetBoolElement(BoolElement)) {
						WhileState = false;
					}

					// 符号表实例对象自身不符号化。
					bool IsTable = false;
					if (HasQ) {
						GetEleOrder(ParaPair, 0) |= FirstSuperIndex;
						GetEleOrder(ParaPair, 1) |= QTableSI;
						ElementEqualFunction(ParaPair, BoolElement);
						IsTable = GetBoolElement(BoolElement);
					}
					if (!IsTable && HasM) {
						GetEleOrder(ParaPair, 0) |= FirstSuperIndex;
						GetEleOrder(ParaPair, 1) |= MTableSI;
						ElementEqualFunction(ParaPair, BoolElement);
						IsTable = GetBoolElement(BoolElement);
					}

					if (!IsTable) {
						try {
							GetEleOrder(ParaOrder, 0) |= ContextSI;
							GetEleOrder(ParaOrder, 1) |= FirstSuperIndex;
							GetEleOrder(ParaOrder, 2) |= GetEleOrder(Domain, Environment::EES);
							ReadElementEnvironmentSearcherFunction(ParaOrder, Object);
						}
						catch (Element&) {
						}
					}

					if (!NullElementSetTest(Object, NullElementSet)) {
						Element& PairOrder = GetEleOrder(Object, 0);
						for (unsigned int midP = 0; midP < GetEleOrderSize(PairOrder); midP++) {
							Element& Pair = GetEleOrder(PairOrder, midP);

							// ---- 质性槽 ----
							Element& Quality = GetEleOrder(Pair, 0);
							if (!NullElementSetTest(Quality, NullElementSet) &&
								!NullElementSetTest(DependOrder, NullElementSet)) {
								SuperIndexToUIntFunction(Quality, UIntElement);
								unsigned int QualityUInt = GetUIntElement(UIntElement);
								if ((QualityUInt >> 16) != 1 &&
									(QualityUInt >> 16) != OwnSegment) {
									Element SymSI;
									if (HasQ) {
										CoreKRSFindSymbol_Reverse(QTable, Quality, SymSI);
									}
									if (NullElementSetTest(SymSI, NullElementSet)) {
										unsigned int DepIndex = CoreKRSSegmentDependIndex(
											Domain, DependOrder, QualityUInt);
										if (DepIndex != UINT_MAX) {
											if (!HasQ) {
												CoreKRSEnsureSymbolTableInstance(Domain,
													EntrySuperIndex,
													IntentionalitySuperIndex::CoreKRSQualitySymbolTable,
													ContextSI, QTableSI);
												CoreKRSReadSymbolTableObject(Domain, ContextSI,
													QTableSI, QTable);
												HasQ = !NullElementSetTest(QTable,
													NullElementSet);
											}
											if (HasQ) {
												CoreKRSEnsureSymbol(Domain, EntrySuperIndex,
													ContextSI,
													IntentionalitySuperIndex::CoreKRSQualitySymbolTable,
													QTableSI, QTable, DepIndex, Quality, SymSI);
											}
										}
									}
									if (!NullElementSetTest(SymSI, NullElementSet)) {
										CoreKRSRecordSymbolChange(ChangeOrder,
											FirstSuperIndex, midP, 0, Quality);
										Element SymCopy;
										CopyElementFunction(SymSI, SymCopy);
										GetEleOrder(Pair, 0) &= SymCopy;
									}
								}
							}

							// ---- 质料槽 ----
							// 仅处理 SI 形态质料；段判定与质性同构——目标段恰为
							// 某依赖库 ISID 段 → 跨库对象引用，符号化。
							// （不作依赖语境 Select 探测：未挂载依赖的语境槽是
							//   内核兜底 SI，会把指向内核对象的质料误判为依赖引用。）
							Element& Material = GetEleOrder(Pair, 1);
							if (!NullElementSetTest(Material, NullElementSet) &&
								SuperIndexSetTest(Material, SuperIndexSet) &&
								!NullElementSetTest(DependOrder, NullElementSet)) {
								Element SymSI;
								if (HasM) {
									CoreKRSFindSymbol_Reverse(MTable, Material, SymSI);
								}
								if (NullElementSetTest(SymSI, NullElementSet)) {
									SuperIndexToUIntFunction(Material, UIntElement);
									unsigned int MaterialUInt = GetUIntElement(UIntElement);
									unsigned int Segment = MaterialUInt >> 16;
									if (Segment != 1 && Segment != OwnSegment) {
										unsigned int DepIndex = CoreKRSSegmentDependIndex(
											Domain, DependOrder, MaterialUInt);
										if (DepIndex != UINT_MAX) {
											if (!HasM) {
												CoreKRSEnsureSymbolTableInstance(Domain,
													EntrySuperIndex,
													IntentionalitySuperIndex::CoreKRSMaterialSymbolTable,
													ContextSI, MTableSI);
												CoreKRSReadSymbolTableObject(Domain, ContextSI,
													MTableSI, MTable);
												HasM = !NullElementSetTest(MTable,
													NullElementSet);
											}
											if (HasM) {
												CoreKRSEnsureSymbol(Domain, EntrySuperIndex,
													ContextSI,
													IntentionalitySuperIndex::CoreKRSMaterialSymbolTable,
													MTableSI, MTable, DepIndex, Material, SymSI);
											}
										}
									}
								}
								if (!NullElementSetTest(SymSI, NullElementSet)) {
									CoreKRSRecordSymbolChange(ChangeOrder,
										FirstSuperIndex, midP, 1, Material);
									Element SymCopy;
									CopyElementFunction(SymSI, SymCopy);
									GetEleOrder(Pair, 1) &= SymCopy;
								}
								ZeroElementFunction(EmptyElement, SymSI);
							}
						}
						ZeroElementFunction(EmptyElement, Object);
					}

					SuperIndexSuccessFunction(FirstSuperIndex, NextSuperIndex);
					ReleaseElementFunction(EmptyElement, FirstSuperIndex);
					FirstSuperIndex &= NextSuperIndex;
				}
				ReleaseElementFunction(EmptyElement, FirstSuperIndex);
			}

			ZeroElementFunction(EmptyElement, DependOrder);
			ZeroElementFunction(EmptyElement, Object);
			ZeroElementFunction(EmptyElement, QTable);
			ZeroElementFunction(EmptyElement, MTable);
			ReleaseElementFunction(EmptyElement, QTableSI);
			ReleaseElementFunction(EmptyElement, MTableSI);
			ReleaseElementFunction(EmptyElement, ParaOrder);
			ReleaseElementFunction(EmptyElement, BoolElement);
			ReleaseElementFunction(EmptyElement, ParaPair);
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

				// 依赖声明持久化：运行时 DependOrder 写回启动信息依赖实例
				// CannedData（只经内核语境，与该项自身语境存活无关；
				// 对全部登记项执行，含语境空/内核语境项）。
				{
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
			CoreKRSDictionariesToDataFunction(
				GetEleOrder(Domain, Environment::CoreKRSDictionaries), Information);
			GetEleOrder(ParaPair, 0) |= Index;
			GetEleOrder(ParaPair, 1) &= Information;
			PutIntentionalityObjectFunction(ParaPair, Object);

			bool Ok = CoreKRSWriteObjectToFolder(KernelFolder,
				IntentionalitySuperIndex::ISIOffset +
				IntentionalitySuperIndex::CoreKRSDictionaries, Object);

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

		// 内核库文件夹（相对运行目录）。
		Element KernelFolder;
		{
			Element Str;
			NewStringFunction(EmptyElement, Str);
			GetStringElement(Str) = "..\\..\\KRS\\KRS_Base\\";
			StringToStreamFunction(Str, KernelFolder);
			ReleaseStringFunction(EmptyElement, Str);
		}

		// 1) 经 ISID(65539) 末区间末 SI 定位链 SI 分配基址。
		unsigned int TopUInt = 0;
		if (!CoreKRSBaseTopSI(Domain, ISIOffset + SIIDI, TopUInt)) {
			ReleaseElementFunction(EmptyElement, KernelFolder);
			ReleaseElementFunction(EmptyElement, UIntElement);
			return false;
		}
		const unsigned int EntrySI = TopUInt + 1;
		const unsigned int StartSI = TopUInt + 2;
		const unsigned int FolderSI = TopUInt + 3;
		const unsigned int RelativeSI = TopUInt + 4;
		const unsigned int DllSI = TopUInt + 5;
		const unsigned int EndSI = DllAddr.empty() ? RelativeSI : DllSI;

		// 2) 建链对象（内存）→ 写文件 → 注入内核语境。
		const unsigned int KQShow = ISIOffset + ShowStream;
		const unsigned int KQCanned = ISIOffset + CannedData;
		const unsigned int KQStartInfo = ISIOffset + CoreKRSDExecuteInformation;
		const unsigned int KQDll = ISIOffset + CoreKRSDllInformationType;
		const unsigned int KQFolder = ISIOffset + CoreKRSFolderAddressType;
		const unsigned int KQRelative = ISIOffset + CoreKRSRelativeAddressType;

		auto BuildObject = [&](unsigned int SI, Element& ObjSI) {
			GetUIntElement(UIntElement) = SI;
			UIntToSuperIndexFunction(UIntElement, ObjSI);
		};

		// 2a) 入口：{ShowStream→名, 65557→启动信息SI}
		{
			Element Obj, Q;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			GetUIntElement(UIntElement) = KQShow;
			UIntToSuperIndexFunction(UIntElement, Q);
			CoreKRSPutSlotStream(Q, Obj, Name);
			ReleaseElementFunction(EmptyElement, Q);
			GetUIntElement(UIntElement) = KQStartInfo;
			UIntToSuperIndexFunction(UIntElement, Q);
			CoreKRSPutSlotSI(Q, StartSI, Obj);
			ReleaseElementFunction(EmptyElement, Q);

			CoreKRSWriteObjectToFolder(KernelFolder, EntrySI, Obj);
			Element ObjSI;
			BuildObject(EntrySI, ObjSI);
			CoreKRSContextPutObject(Domain, ObjSI, Obj);
			ReleaseElementFunction(EmptyElement, ObjSI);
		}
		// 2b) 启动信息：{ShowStream→名, 65589→文件夹, 65590→相对, 65577→Dll(可选)}
		{
			Element Obj, Q;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			GetUIntElement(UIntElement) = KQShow;
			UIntToSuperIndexFunction(UIntElement, Q);
			CoreKRSPutSlotStream(Q, Obj,
				Name + "\xC6\xF4\xB6\xAF\xD0\xC5\xCF\xA2"); // "启动信息"
			ReleaseElementFunction(EmptyElement, Q);
			if (!DllAddr.empty()) {
				GetUIntElement(UIntElement) = KQDll;
				UIntToSuperIndexFunction(UIntElement, Q);
				CoreKRSPutSlotSI(Q, DllSI, Obj);
				ReleaseElementFunction(EmptyElement, Q);
			}
			GetUIntElement(UIntElement) = KQFolder;
			UIntToSuperIndexFunction(UIntElement, Q);
			CoreKRSPutSlotSI(Q, FolderSI, Obj);
			ReleaseElementFunction(EmptyElement, Q);
			GetUIntElement(UIntElement) = KQRelative;
			UIntToSuperIndexFunction(UIntElement, Q);
			CoreKRSPutSlotSI(Q, RelativeSI, Obj);
			ReleaseElementFunction(EmptyElement, Q);

			CoreKRSWriteObjectToFolder(KernelFolder, StartSI, Obj);
			Element ObjSI;
			BuildObject(StartSI, ObjSI);
			CoreKRSContextPutObject(Domain, ObjSI, Obj);
			ReleaseElementFunction(EmptyElement, ObjSI);
		}
		// 2c) 文件夹地址实例：{CannedData→文件夹, ShowStream→名}
		{
			Element Obj, Q;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			GetUIntElement(UIntElement) = KQCanned;
			UIntToSuperIndexFunction(UIntElement, Q);
			CoreKRSPutSlotStream(Q, Obj, Folder);
			ReleaseElementFunction(EmptyElement, Q);
			GetUIntElement(UIntElement) = KQShow;
			UIntToSuperIndexFunction(UIntElement, Q);
			CoreKRSPutSlotStream(Q, Obj,
				Name + "\xCE\xC4\xBC\xFE\xBC\xD0\xB5\xD8\xD6\xB7"); // "文件夹地址"
			ReleaseElementFunction(EmptyElement, Q);

			CoreKRSWriteObjectToFolder(KernelFolder, FolderSI, Obj);
			Element ObjSI;
			BuildObject(FolderSI, ObjSI);
			CoreKRSContextPutObject(Domain, ObjSI, Obj);
			ReleaseElementFunction(EmptyElement, ObjSI);
		}
		// 2d) 相对地址实例：{CannedData→相对, ShowStream→名}
		{
			Element Obj, Q;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			GetUIntElement(UIntElement) = KQCanned;
			UIntToSuperIndexFunction(UIntElement, Q);
			CoreKRSPutSlotStream(Q, Obj, Relative);
			ReleaseElementFunction(EmptyElement, Q);
			GetUIntElement(UIntElement) = KQShow;
			UIntToSuperIndexFunction(UIntElement, Q);
			CoreKRSPutSlotStream(Q, Obj,
				Name + "\xCF\xE0\xB6\xD4\xB5\xD8\xD6\xB7"); // "相对地址"
			ReleaseElementFunction(EmptyElement, Q);

			CoreKRSWriteObjectToFolder(KernelFolder, RelativeSI, Obj);
			Element ObjSI;
			BuildObject(RelativeSI, ObjSI);
			CoreKRSContextPutObject(Domain, ObjSI, Obj);
			ReleaseElementFunction(EmptyElement, ObjSI);
		}
		// 2e) Dll 信息实例（可选）：{CannedData→Dll地址, ShowStream→名}
		if (!DllAddr.empty()) {
			Element Obj, Q;
			NewIntentionalityObjectFunction(EmptyElement, Obj);
			GetUIntElement(UIntElement) = KQCanned;
			UIntToSuperIndexFunction(UIntElement, Q);
			CoreKRSPutSlotStream(Q, Obj, DllAddr);
			ReleaseElementFunction(EmptyElement, Q);
			GetUIntElement(UIntElement) = KQShow;
			UIntToSuperIndexFunction(UIntElement, Q);
			CoreKRSPutSlotStream(Q, Obj,
				Name + "\xB6\xAF\xCC\xAC\xC1\xB4\xBD\xD3\xBF\xE2\xD0\xC5\xCF\xA2"); // "动态链接库信息"
			ReleaseElementFunction(EmptyElement, Q);

			CoreKRSWriteObjectToFolder(KernelFolder, DllSI, Obj);
			Element ObjSI;
			BuildObject(DllSI, ObjSI);
			CoreKRSContextPutObject(Domain, ObjSI, Obj);
			ReleaseElementFunction(EmptyElement, ObjSI);
		}

		// 3) ISID(65539)/首页(65537) 末元素 SI 扩展到链尾。
		CoreKRSExtendBaseObjectEnd(Domain, KernelFolder, ISIOffset + SIIDI, EndSI);
		CoreKRSExtendBaseObjectEnd(Domain, KernelFolder, ISIOffset + One_SuperIndex, EndSI);

		// 4) 字典/管理器登记 → 65558 对象序列化重写（内存+文件）。
		Element EntrySIEle;
		GetUIntElement(UIntElement) = EntrySI;
		UIntToSuperIndexFunction(UIntElement, EntrySIEle);
		LoginCoreKRSDictionariesFunction(EntrySIEle, Dictionaries);
		LoginCoreKRSManagerFunction(EntrySIEle, Manager);
		CoreKRSWriteDictionariesObject(Domain, KernelFolder);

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
				// 落盘前符号化：外部库（依赖库）引用槽位换成本库符号占位 SI，
				// 写完恢复运行时值——文件层以符号表解跨库 SI 歧义。
				// ChangeOrder 由 Restore 内部逐元素释放（异常路径同）。
				Element ChangeOrder;
				try {
					CoreKRSSymbolizeKRSObjects(Domain, EntrySuperIndex, ContextSI,
						ISID, Dictionaries, KRSOffset, ChangeOrder);
					// 符号化可能经本库分配器新建符号/表对象——先把 ISM
					// 写回 ISIMI 与页空序对象（等价内核菜单 Update Manager
					// Information），否则空序陈旧导致下次装载重复分配已占用
					// 超索引；随后的全量落盘会把这些对象一并写盘。
					IntentionalityCMDUpdateMainFunction(Domain, EmptyElement);
					UpdateIntentionalitySuperIndexDictionariesFunction(Domain,
						EmptyElement);
					CoreKRSRestoreSymbolized(Domain, ContextSI, ChangeOrder);
				}
				catch (Element&) {
					if (!NullElementSetTest(ChangeOrder, NullElementSet)) {
						CoreKRSRestoreSymbolized(Domain, ContextSI, ChangeOrder);
					}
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
			LoginElementEnvironmentSearcherFunction(ParaOrder,
				GetEleOrder(Domain, Environment::EES));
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

		// 任意语境对象的 CannedData 末元素 SI 改写（ISID/页末区间扩展），
		// 语境对象与库文件同步更新。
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
		ReleaseElementFunction(EmptyElement, Index);

		bool Mounted = false;
		if (Registered) {
			Element ContextSI;
			if (CoreKRSEntryContextSI(Domain, EntrySuperIndex, ContextSI)) {
				Mounted = true;
				ZeroElementFunction(EmptyElement, ContextSI);
			}
			else {
				Element VisitedOrder;
				CoreKRSEnsureKRSContextDependFirst(Domain, EntrySuperIndex,
					Dictionaries, VisitedOrder);
				for (unsigned int I = 0; I < GetEleOrderSize(VisitedOrder); I++) {
					ReleaseElementFunction(EmptyElement, GetEleOrder(VisitedOrder, I));
				}
				ReleaseElementFunction(EmptyElement, VisitedOrder);
				CoreKRSRecordDictionariesContext(Domain, Dictionaries);
				Mounted = CoreKRSEntryContextSI(Domain, EntrySuperIndex, ContextSI);
				ZeroElementFunction(EmptyElement, ContextSI);

				Element KernelFolder;
				Element Str;
				NewStringFunction(EmptyElement, Str);
				GetStringElement(Str) = "..\\..\\KRS\\KRS_Base\\";
				StringToStreamFunction(Str, KernelFolder);
				ReleaseStringFunction(EmptyElement, Str);
				CoreKRSWriteDictionariesObject(Domain, KernelFolder);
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
	//   → Range[3] 回填分配到的本库符号 SI。
	// 语义：目标库在当前库 DependOrder 中定位依赖序索引（缺失则登记依赖并
	// 持久化）；查本库质性符号表(0x8100)——表缺失先初始化——{依赖序,目标SI}
	// 命中复用已分配 SI，未命中本库 ISID 顶+1 分配符号对象并登记进表。
	bool CoreKRSQualityXrefServiceFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndex;
		using namespace IntentionalitySuperIndexDictionaries_Struct;
		std::lock_guard<std::recursive_mutex> KRSLock(KRSWriteMutex);
		if (GetEleOrderSize(Range) < 3) return false;
		try {

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		unsigned int EntryU = GetUIntElement(GetEleOrder(Range, 0));
		unsigned int Tok1U = GetUIntElement(GetEleOrder(Range, 1));
		unsigned int TargetObjU = GetUIntElement(GetEleOrder(Range, 2));
		Element EntrySuperIndex, Tok1SI;
		GetUIntElement(UIntElement) = EntryU;
		UIntToSuperIndexFunction(UIntElement, EntrySuperIndex);
		GetUIntElement(UIntElement) = Tok1U;
		UIntToSuperIndexFunction(UIntElement, Tok1SI);

		Element ContextSI;
		bool Ok = CoreKRSEntryContextSI(Domain, EntrySuperIndex, ContextSI);
		Element ISID, FolderAddress;
		ZeroElementFunction(EmptyElement, ISID);
		ZeroElementFunction(EmptyElement, FolderAddress);
		if (Ok) {
			NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID);
			try { Ok = CoreKRSResolveKRSFile(Domain, EntrySuperIndex, ISID, FolderAddress); }
			catch (Element&) { Ok = false; }
		}
		if (!Ok) { ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID); ReleaseElementFunction(EmptyElement, FolderAddress); ReleaseElementFunction(EmptyElement, UIntElement); return false; }

		// 本库域基址切换：本库对象的质性槽属本库超索引域，
		// KRSIntentionalityISIOffset 临时切到 ISID 首区间起点（函数返回自动还原）。
		unsigned int SavedISIOff = KRSIntentionalityISIOffset;
		struct ISIOffGuard {
			unsigned int S;
			~ISIOffGuard() { KRSIntentionalityISIOffset = S; }
		} ISIOffG{ SavedISIOff };
		{
			Element& Order0 = GetEleOrder(ISID, ISID_Order);
			if (GetEleOrderSize(Order0) >= 2) {
				Element U0;
				NewUIntElementFunction(EmptyElement, U0);
				SuperIndexToUIntFunction(GetEleOrder(Order0, 1), U0);
				KRSIntentionalityISIOffset = GetUIntElement(U0);
				ReleaseElementFunction(EmptyElement, U0);
			}
		}
		// 本库 ISID 末区间顶+1 分配对象 SI（服务态等价管理界面 RecursionLogin）。
		// 仅分配+扩区间：对象构造/写槽/写文件/语境注入由调用方按序完成
		// （ContextPutElement 以 &= 转走对象，必须先写槽再注入）。
		auto AllocLibSI = [&]() -> unsigned int {
			Element& Order = GetEleOrder(ISID, ISID_Order);
			unsigned int Sz = GetEleOrderSize(Order);
			if (Sz < 3) return 0;
			SuperIndexToUIntFunction(GetEleOrder(Order, Sz - 1), UIntElement);
			unsigned int NewU = GetUIntElement(UIntElement) + 1;
			SuperIndexToUIntFunction(GetEleOrder(Order, 1), UIntElement);
			unsigned int IsidObjU = GetUIntElement(UIntElement) + SIIDI;
			CoreKRSIsidExtendEnd(ISID, NewU);
			CoreKRSExtendContextObjectEnd(Domain, ContextSI, FolderAddress, IsidObjU, NewU);
			return NewU;
		};

		// 目标库登记项定位：Tok1 即登记项 SI 或其 ISID 基段 SI。
		Element& Dictionaries = GetEleOrder(Domain, Environment::CoreKRSDictionaries);
		Element TargetEntrySI;
		ZeroElementFunction(EmptyElement, TargetEntrySI);
		{
			Element& Manager = GetEleOrder(Domain, Environment::CoreKRSManager);
			using namespace CoreKRSManager_Struct;
			Element UE; NewUIntElementFunction(EmptyElement, UE);
			unsigned int End = GetUIntElement(GetEleOrder(GetEleOrder(
				Manager, CoreKRSM_Parameter), CoreKRSM_End));
			unsigned int Pg = GetUIntElement(GetEleOrder(GetEleOrder(
				Manager, CoreKRSM_Parameter), CoreKRSM_PageSize));
			for (unsigned int I = 0; I < End && NullElementSetTest(TargetEntrySI, NullElementSet); I++) {
				Element& Slot = GetEleOrder(GetEleOrder(GetEleOrder(
					Manager, CoreKRSM_Order), I / Pg),
					(I % Pg) * CoreKRSM_OrderSize + CoreKRSM_SuperIndex);
				if (NullElementSetTest(Slot, NullElementSet)) continue;
				SuperIndexToUIntFunction(Slot, UE);
				unsigned int EU = GetUIntElement(UE);
				if (EU == Tok1U) { TargetEntrySI |= Slot; break; }
				// 按基段比对：该项 ISID 首 SI >>16 == Tok1>>16
				Element ES, EISID, EFolder;
				GetUIntElement(UE) = EU; UIntToSuperIndexFunction(UE, ES);
				NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, EISID);
				ZeroElementFunction(EmptyElement, EFolder);
				bool Rv = false;
				try { Rv = CoreKRSResolveKRSFile(Domain, ES, EISID, EFolder); } catch (Element&) {}
				if (Rv && GetEleOrderSize(GetEleOrder(EISID, ISID_Order)) >= 2) {
					SuperIndexToUIntFunction(GetEleOrder(GetEleOrder(EISID, ISID_Order), 1), UE);
					if ((GetUIntElement(UE) >> 16) == (Tok1U >> 16)) TargetEntrySI |= Slot;
				}
				ReleaseElementFunction(EmptyElement, ES);
				ReleaseElementFunction(EmptyElement, EISID);
				ReleaseElementFunction(EmptyElement, EFolder);
			}
			ReleaseElementFunction(EmptyElement, UE);
		}
		if (NullElementSetTest(TargetEntrySI, NullElementSet)) {
			ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID); ReleaseElementFunction(EmptyElement, FolderAddress);
			ZeroElementFunction(EmptyElement, ContextSI); ReleaseElementFunction(EmptyElement, UIntElement); return false;
		}

		// 依赖序定位：当前库 DependOrder 中比对目标登记项，未命中则 LoginCoreKRSDepend
		// 补登并把新序索引作为依赖索引，同时持久化到启动信息依赖实例。
		Element ParaPair;
		NewOrderedPairFunction(EmptyElement, ParaPair);
		unsigned int DepIdx = UINT_MAX;
		bool NeedLogin = true;
		{
			Element DependOrder;
			GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
			GetEleOrder(ParaPair, 1) |= Dictionaries;
			ReadCoreKRSDictionariesDependFunction(ParaPair, DependOrder);
			Element BoolE;
			NewBoolElementFunction(EmptyElement, BoolE);
			for (unsigned int midI = 0;
				!NullElementSetTest(DependOrder, NullElementSet) &&
				midI < GetEleOrderSize(DependOrder); midI++) {
				GetEleOrder(ParaPair, 0) |= TargetEntrySI;
				GetEleOrder(ParaPair, 1) |= GetEleOrder(DependOrder, midI);
				ElementEqualFunction(ParaPair, BoolE);
				if (GetBoolElement(BoolE)) { DepIdx = midI; NeedLogin = false; break; }
			}
			ReleaseElementFunction(EmptyElement, BoolE);
			if (NeedLogin) DepIdx = NullElementSetTest(DependOrder, NullElementSet) ?
				0 : GetEleOrderSize(DependOrder);
			ZeroElementFunction(EmptyElement, DependOrder);
		}
		if (NeedLogin) {
			try {
				GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
				GetEleOrder(ParaPair, 1) |= TargetEntrySI;
				LoginCoreKRSDependFunction(ParaPair, Dictionaries);
				Element DependOrder2;
				GetEleOrder(ParaPair, 0) |= EntrySuperIndex;
				GetEleOrder(ParaPair, 1) |= Dictionaries;
				ReadCoreKRSDictionariesDependFunction(ParaPair, DependOrder2);
				Element KernelFolder;
				{
					Element Str;
					NewStringFunction(EmptyElement, Str);
					GetStringElement(Str) = "..\\..\\KRS\\KRS_Base\\";
					StringToStreamFunction(Str, KernelFolder);
					ReleaseStringFunction(EmptyElement, Str);
				}
				CoreKRSPersistDependOrderSvc(Domain, KernelFolder, EntrySuperIndex, DependOrder2);
				ReleaseElementFunction(EmptyElement, KernelFolder);
				ZeroElementFunction(EmptyElement, DependOrder2);
			}
			catch (Element&) { DepIdx = UINT_MAX; }
			catch (...) { DepIdx = UINT_MAX; }
		}
		if (DepIdx == UINT_MAX) {
			ReleaseElementFunction(EmptyElement, ParaPair);
			ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID); ReleaseElementFunction(EmptyElement, FolderAddress);
			ZeroElementFunction(EmptyElement, TargetEntrySI); ZeroElementFunction(EmptyElement, ContextSI); ReleaseElementFunction(EmptyElement, UIntElement);
			return false;
		}
		try {
		// 目标对象 SI（跨域可及校验留给装载转译，不在此强制）。
		Element TargetSI;
		GetUIntElement(UIntElement) = TargetObjU;
		UIntToSuperIndexFunction(UIntElement, TargetSI);

		// 质性符号表实例：读不到则初始化（本库分配 + 挂启动信息 0x8100 槽）。
		Element TableSI;
		if (!CoreKRSReadSymbolTableInstance(Domain, EntrySuperIndex,
			CoreKRSQualitySymbolTable, TableSI)) {
			unsigned int TableU = AllocLibSI();
			if (TableU == 0) {
				ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID); ReleaseElementFunction(EmptyElement, FolderAddress);
				ReleaseElementFunction(EmptyElement, ParaPair);
				ZeroElementFunction(EmptyElement, TargetEntrySI); ZeroElementFunction(EmptyElement, ContextSI);
				ReleaseElementFunction(EmptyElement, TargetSI); ReleaseElementFunction(EmptyElement, UIntElement);
				return false;
			}
			Element TObj;
			NewIntentionalityObjectFunction(EmptyElement, TObj);
			GetUIntElement(UIntElement) = TableU; UIntToSuperIndexFunction(UIntElement, TableSI);
			{
				Element Q, Idx;
				GetUIntElement(UIntElement) = KRSIntentionalityISIOffset + ShowStream;
				UIntToSuperIndexFunction(UIntElement, Q);
				CoreKRSEnsureSlot(Q, TObj, Idx);
				Element NM;
				const char* TN = "KRS Quality Symbol Table";
				GetUIntElement(UIntElement) = 25; ResizeElementFunction(UIntElement, NM);
				memcpy_s(NM.KeySpace, 25, TN, 25);
				Element PP; NewOrderedPairFunction(EmptyElement, PP);
				GetEleOrder(PP, 0) |= Idx; GetEleOrder(PP, 1) &= NM;
				PutIntentionalityObjectFunction(PP, TObj);
				ReleaseElementFunction(EmptyElement, PP);
				ReleaseElementFunction(EmptyElement, Idx); ReleaseElementFunction(EmptyElement, Q);
			}
			CoreKRSWriteObjectToFolder(FolderAddress, TableU, TObj);
			CoreKRSContextPutElement(Domain, ContextSI, TableSI, TObj);
			// 挂接启动信息 0x8100 槽。
			Element EntryObj, QE, StartSI, StartObj;
			CoreKRSReadObject(Domain, EntrySuperIndex, EntryObj);
			GetUIntElement(UIntElement) = ISIOffset + CoreKRSDExecuteInformation;
			UIntToSuperIndexFunction(UIntElement, QE);
			if (CoreKRSReadSlotInstance(QE, EntryObj, StartSI)) {
				CoreKRSReadObject(Domain, StartSI, StartObj);
				ReleaseElementFunction(EmptyElement, QE);
				GetUIntElement(UIntElement) = ISIOffset + CoreKRSQualitySymbolTable;
				UIntToSuperIndexFunction(UIntElement, QE);
				CoreKRSPutSlotInstance(Domain, QE, TableSI, StartObj);
				Element FA2;
				IntentionalitySuperIndexToTxtAddressFunction(StartSI, FA2);
				Element Fs, FsP;
				NewFstreamFunction(EmptyElement, Fs);
				GetUIntElement(UIntElement) = 3; UIntNewElementOrderFunction(UIntElement, FsP);
				GetEleOrder(FsP, 0) |= FA2;
				GetUIntElement(UIntElement) = std::ios::out | std::ios::trunc | std::ios::binary;
				GetEleOrder(FsP, 1) |= UIntElement;
				OpenFstreamByParaFunction(FsP, Fs);
				FstreamWriteIntentionalityObjectFunction(StartObj, Fs);
				CloseFstreamFunction(EmptyElement, Fs);
				ReleaseFstreamFunction(EmptyElement, Fs);
				ReleaseElementFunction(EmptyElement, FsP);
				ReleaseElementFunction(EmptyElement, FA2);
				ZeroElementFunction(EmptyElement, StartObj);
			}
			ReleaseElementFunction(EmptyElement, QE);
			ReleaseElementFunction(EmptyElement, StartSI);
			ZeroElementFunction(EmptyElement, EntryObj);
			ZeroElementFunction(EmptyElement, TObj);
		}

		// 符号查找/注册。
		Element TableObject;
		CoreKRSReadSymbolTableObject(Domain, ContextSI, TableSI, TableObject);
		Element SymbolSI;
		ZeroElementFunction(EmptyElement, SymbolSI);
		if (!NullElementSetTest(TableObject, NullElementSet)) {
			Element FoundSI;
			if (CoreKRSFindSymbol(TableObject, DepIdx, TargetSI, FoundSI)) {
				CopyElementFunction(FoundSI, SymbolSI);
				ZeroElementFunction(EmptyElement, FoundSI);
			}
		}
		if (NullElementSetTest(SymbolSI, NullElementSet)) {
			// 未注册：本库分配符号占位 SI + ShowStream 符号名 + CannedData={dep,target}。
			Element SymObj;
			NewIntentionalityObjectFunction(EmptyElement, SymObj);
			unsigned int SymU = AllocLibSI();
			GetUIntElement(UIntElement) = SymU;
			UIntToSuperIndexFunction(UIntElement, SymbolSI);
			{
				char NBuf[64];
				sprintf_s(NBuf, "KRSQ%u_%u", DepIdx, TargetObjU);
				Element Q, Idx;
				GetUIntElement(UIntElement) = KRSIntentionalityISIOffset + ShowStream;
				UIntToSuperIndexFunction(UIntElement, Q);
				CoreKRSEnsureSlot(Q, SymObj, Idx);
				Element NM;
				GetUIntElement(UIntElement) = (unsigned int)strlen(NBuf) + 1;
				ResizeElementFunction(UIntElement, NM);
				memcpy_s(NM.KeySpace, NM.Size, NBuf, NM.Size);
				Element PP; NewOrderedPairFunction(EmptyElement, PP);
				GetEleOrder(PP, 0) |= Idx; GetEleOrder(PP, 1) &= NM;
				PutIntentionalityObjectFunction(PP, SymObj);
				ReleaseElementFunction(EmptyElement, PP);
				ReleaseElementFunction(EmptyElement, Idx);
				ReleaseElementFunction(EmptyElement, Q);
			}
			{
				Element Q, Idx;
				GetUIntElement(UIntElement) = KRSIntentionalityISIOffset + CannedData;
				UIntToSuperIndexFunction(UIntElement, Q);
				CoreKRSEnsureSlot(Q, SymObj, Idx);
				Element CD;
				GetUIntElement(UIntElement) = sizeof(unsigned int) + TargetSI.Size;
				ResizeElementFunction(UIntElement, CD);
				*(unsigned int*)CD.KeySpace = DepIdx;
				memcpy_s(CD.KeySpace + sizeof(unsigned int), TargetSI.Size, TargetSI.KeySpace, TargetSI.Size);
				Element PP; NewOrderedPairFunction(EmptyElement, PP);
				GetEleOrder(PP, 0) |= Idx; GetEleOrder(PP, 1) &= CD;
				PutIntentionalityObjectFunction(PP, SymObj);
				ReleaseElementFunction(EmptyElement, PP);
				ReleaseElementFunction(EmptyElement, Idx);
				ReleaseElementFunction(EmptyElement, Q);
			}
			CoreKRSWriteObjectToFolder(FolderAddress, SymU, SymObj);
			// 语境注入（&= 转走 SymObj）须在全部槽写完后。
			{
				Element SymSIE;
				CopyElementFunction(SymbolSI, SymSIE);
				CoreKRSContextPutElement(Domain, ContextSI, SymSIE, SymObj);
				ReleaseElementFunction(EmptyElement, SymSIE);
			}
			// 表内登记序偶 {符号SI → 字节流[u32依赖索引|目标SI]}。
			if (!NullElementSetTest(TableObject, NullElementSet)) {
				Element Idx;
				NewUIntElementFunction(EmptyElement, Idx);
				AddIntentionalityObjectFunction(SymbolSI, TableObject);
				Element PP; NewOrderedPairFunction(EmptyElement, PP);
				GetEleOrder(PP, 0) |= SymbolSI; GetEleOrder(PP, 1) |= TableObject;
				SelectIntentionalityObjectFunction(PP, Idx);
				Element EB;
				GetUIntElement(UIntElement) = sizeof(unsigned int) + TargetSI.Size;
				ResizeElementFunction(UIntElement, EB);
				*(unsigned int*)EB.KeySpace = DepIdx;
				memcpy_s(EB.KeySpace + sizeof(unsigned int), TargetSI.Size, TargetSI.KeySpace, TargetSI.Size);
				GetEleOrder(PP, 0) |= Idx; GetEleOrder(PP, 1) &= EB;
				PutIntentionalityObjectFunction(PP, TableObject);
				ReleaseElementFunction(EmptyElement, PP);
				ReleaseElementFunction(EmptyElement, Idx);
				SuperIndexToUIntFunction(TableSI, UIntElement);
				CoreKRSWriteObjectToFolder(FolderAddress, GetUIntElement(UIntElement), TableObject);
			}
			ReleaseElementFunction(EmptyElement, SymObj);
		}

		// 输出符号 SI。
		{
			Element SU;
			NewUIntElementFunction(EmptyElement, SU);
			SuperIndexToUIntFunction(SymbolSI, SU);
			if (GetEleOrderSize(Range) > 3) GetEleOrder(Range, 3) &= SU;
			ReleaseElementFunction(EmptyElement, SU);
		}

		ReleaseElementFunction(EmptyElement, SymbolSI);
		ZeroElementFunction(EmptyElement, TableObject);
		ReleaseElementFunction(EmptyElement, TableSI);
		ReleaseElementFunction(EmptyElement, TargetSI);
		ZeroElementFunction(EmptyElement, TargetEntrySI);
		ReleaseElementFunction(EmptyElement, Tok1SI);
		ReleaseElementFunction(EmptyElement, ParaPair);
		ZeroElementFunction(EmptyElement, ContextSI);
		ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, ISID);
		ReleaseElementFunction(EmptyElement, FolderAddress);
		ReleaseElementFunction(EmptyElement, EntrySuperIndex);
		ReleaseElementFunction(EmptyElement, UIntElement);
		} catch (Element&) { return false; } catch (...) { return false; }
		return true;
		} catch (Element&) { return false; }
		catch (unsigned int) { return false; }
		catch (...) { return false; }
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

		// 质性对象定位：本库语境直读，失败则符号→依赖DFS。
		Element Obj;
		CoreKRSContextReadObject(Domain, ContextSI, QSIEle, Obj);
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
				GetEleOrder(ParaPair, 0) |= PQ; GetEleOrder(ParaPair, 1) |= MatTypeSI;
				ElementEqualFunction(ParaPair, BoolE);
				Annot = GetBoolElement(BoolE);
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
				// 命中标注槽——质料即类型对象（同域SI / 符号SI / UInt 编码）。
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


	// 登记项是否合并存储：启动信息含字典超索引槽（质性65602）→ Range[1]=Bool。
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
		Element Entry, Q, StartSI, StartObj;
		CoreKRSReadObject(Domain, EntrySI, Entry);
		GetUIntElement(UIntElement) = ISIOffset + CoreKRSDExecuteInformation;
		UIntToSuperIndexFunction(UIntElement, Q);
		if (CoreKRSReadSlotInstance(Q, Entry, StartSI)) {
			CoreKRSReadObject(Domain, StartSI, StartObj);
			ReleaseElementFunction(EmptyElement, StartSI);
			ReleaseElementFunction(EmptyElement, Q);
			GetUIntElement(UIntElement) = ISIOffset + CoreKRSDictionariesSuperIndexType;
			UIntToSuperIndexFunction(UIntElement, Q);
			Element InstSI;
			Merged = CoreKRSReadSlotInstance(Q, StartObj, InstSI);
			ReleaseElementFunction(EmptyElement, InstSI);
			ZeroElementFunction(EmptyElement, StartObj);
		}
		ReleaseElementFunction(EmptyElement, Q);
		ZeroElementFunction(EmptyElement, Entry);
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
			CoreKRSReadObject(Domain, EntrySI, Entry);
			GetUIntElement(UIntElement) = ISIOffset + CoreKRSDExecuteInformation;
			UIntToSuperIndexFunction(UIntElement, Q);
			if (CoreKRSReadSlotInstance(Q, Entry, StartSIEl)) {
				CoreKRSReadObject(Domain, StartSIEl, StartObj);
				ReleaseElementFunction(EmptyElement, Q);
				GetUIntElement(UIntElement) = ISIOffset + CoreKRSFolderAddressType;
				UIntToSuperIndexFunction(UIntElement, Q);
				Element InstObj;
				if (CoreKRSReadSlotInstance(Q, StartObj, FolderInstSI)) {
					CoreKRSReadObject(Domain, FolderInstSI, InstObj);
					ReleaseElementFunction(EmptyElement, Q);
					GetUIntElement(UIntElement) = ISIOffset + CannedData;
					UIntToSuperIndexFunction(UIntElement, Q);
					CoreKRSReadSlotInstance(Q, InstObj, FolderCanned);
					ZeroElementFunction(EmptyElement, InstObj);
				}
				ReleaseElementFunction(EmptyElement, Q);
				GetUIntElement(UIntElement) = ISIOffset + CoreKRSRelativeAddressType;
				UIntToSuperIndexFunction(UIntElement, Q);
				if (CoreKRSReadSlotInstance(Q, StartObj, RelInstSI)) {
					CoreKRSReadObject(Domain, RelInstSI, InstObj);
					ReleaseElementFunction(EmptyElement, Q);
					GetUIntElement(UIntElement) = ISIOffset + CannedData;
					UIntToSuperIndexFunction(UIntElement, Q);
					CoreKRSReadSlotInstance(Q, InstObj, RelCanned);
					ZeroElementFunction(EmptyElement, InstObj);
				}
			}
			ReleaseElementFunction(EmptyElement, Q);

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
							GetEleOrder(ParaO, 0) |= First;
							GetEleOrder(ParaO, 1) |= End;
							ElementEqualFunction(ParaO, BoolE);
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

	bool CoreKRSObjectOpServiceFunction(Element& Domain, Element& Range)
	{
		using namespace IntentionalitySuperIndex;
		using namespace IntentionalitySuperIndexDictionaries_Struct;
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
		bool Mounted = CoreKRSEntryContextSI(Domain, EntrySuperIndex, ContextSI);
		bool Ok = false;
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

		if (Ok && Op == 1) {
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
				if (!Merged) CoreKRSWriteObjectToFolder(FolderAddress, NewU, Obj);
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
			CoreKRSPersistMergedIfNeeded(Domain, ContextSI, ISID);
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
		bool Mounted = CoreKRSEntryContextSI(Domain, EntrySuperIndex, ContextSI);
		if (GetEleOrderSize(Range) > 3 && GetEleOrder(Range, 3).KeySpace != nullptr) {
			GetBoolElement(GetEleOrder(Range, 3)) = Mounted;
		}
		if (Mounted) ZeroElementFunction(EmptyElement, ContextSI);

		// 名：入口对象 ShowStream
		Element Entry, Q;
		CoreKRSReadObject(Domain, EntrySuperIndex, Entry);
		GetUIntElement(UIntElement) = ISIOffset + ShowStream;
		UIntToSuperIndexFunction(UIntElement, Q);
		Element Mat;
		if (CoreKRSReadSlotInstance(Q, Entry, Mat)) {
			PutText(2, Mat);
			ReleaseElementFunction(EmptyElement, Mat);
		}
		ReleaseElementFunction(EmptyElement, Q);

		// 文件夹：入口→65557→启动信息→65589→文件夹实例→CannedData
		Element StartSI;
		GetUIntElement(UIntElement) = ISIOffset + CoreKRSDExecuteInformation;
		UIntToSuperIndexFunction(UIntElement, Q);
		if (CoreKRSReadSlotInstance(Q, Entry, StartSI)) {
			Element StartObj;
			CoreKRSReadObject(Domain, StartSI, StartObj);
			ReleaseElementFunction(EmptyElement, StartSI);
			Element FolderSI;
			ReleaseElementFunction(EmptyElement, Q);
			GetUIntElement(UIntElement) = ISIOffset + CoreKRSFolderAddressType;
			UIntToSuperIndexFunction(UIntElement, Q);
			if (CoreKRSReadSlotInstance(Q, StartObj, FolderSI)) {
				Element FolderObj;
				CoreKRSReadObject(Domain, FolderSI, FolderObj);
				ReleaseElementFunction(EmptyElement, FolderSI);
				ReleaseElementFunction(EmptyElement, Q);
				GetUIntElement(UIntElement) = ISIOffset + CannedData;
				UIntToSuperIndexFunction(UIntElement, Q);
				if (CoreKRSReadSlotInstance(Q, FolderObj, Mat)) {
					PutText(1, Mat);
					ReleaseElementFunction(EmptyElement, Mat);
				}
				ZeroElementFunction(EmptyElement, FolderObj);
			}
			ZeroElementFunction(EmptyElement, StartObj);
		}
		ReleaseElementFunction(EmptyElement, Q);
		ZeroElementFunction(EmptyElement, Entry);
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
}