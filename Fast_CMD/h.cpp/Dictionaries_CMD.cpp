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

			GetUIntElement(UIntElement) = 5;
			ResizeElementFunction(UIntElement, GetEleOrder(StreamOrder, 2));
			memcpy_s(GetEleOrder(StreamOrder, 2).KeySpace, 5, (char*)".txt", 5);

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
	}

	bool OpenIntentionalitySuperIndexDictionariesFunction(Element& Domain, Element& Range)
	{
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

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

		DataToCoreKRSDictionariesFunction(Information, GetEleOrder(Range, 1));

		DictionariesConstructCoreKRSManagerFunction(GetEleOrder(Range, 1), GetEleOrder(Range, 2));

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
			CoreKRSDictionariesSingleCMDMainFunction(Domain, KRSSuperIndex);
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

		std::cout << "6. Return.\n";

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

		Element SuperIndexElement;
		Element StartInfoSuperIndex;
		Element Index;

		Element IntentionalityElement;
		Element IntentionalityElement1;

		// 入口对象 → <质性=启动信息类型(65557)> → 启动信息实例超索引；
		// 若缺失则新建实例（询问 ShowStream）并挂接。
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CoreKRSDExecuteInformation;
		UIntToSuperIndexFunction(UIntElement, SuperIndexElement);

		CoreKRSReadObject(Domain, Range, IntentionalityElement);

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

			std::cin >> SwitchUInt;

			switch (SwitchUInt) {
			case 1: {
				system("cls");

				std::cout << "Core KRS Super Index:\t";

				SuperIndexToUIntFunction(Range, UIntElement);
				std::cout << GetUIntElement(UIntElement) << "\t";

				CoreKRSReadObject(Domain, Range, IntentionalityElement);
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
		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		Element ParaOrder;
		GetUIntElement(UIntElement) = 5;
		UIntNewElementOrderFunction(UIntElement, ParaOrder);

		Element CoreKRSDictionariesSuperIndex;
		GetUIntElement(UIntElement) = IntentionalitySuperIndex::ISIOffset + IntentionalitySuperIndex::CoreKRSDictionaries;
		UIntToSuperIndexFunction(UIntElement, CoreKRSDictionariesSuperIndex);

		Element Dictionaries;
		NewCoreKRSDictionariesFunction(EmptyElement, Dictionaries);
		Element Manager;
		NewCoreKRSManagerFunction(EmptyElement, Manager);

		GetEleOrder(ParaOrder, 0) &= CoreKRSDictionariesSuperIndex;
		GetEleOrder(ParaOrder, 1) &= Dictionaries;
		GetEleOrder(ParaOrder, 2) &= Manager;

		unsigned int SwitchUInt;

		bool WhileState = true;

		while (WhileState) {

			CoreKRSManagerCMDMainPrintfFunction(EmptyElement, EmptyElement);

			std::cin >> SwitchUInt;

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
		Dictionaries &= GetEleOrder(ParaOrder, 1);
		Manager &= GetEleOrder(ParaOrder, 2);

		ReleaseCoreKRSDictionariesFunction(EmptyElement, Dictionaries);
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

			std::cin >> SwitchUInt;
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