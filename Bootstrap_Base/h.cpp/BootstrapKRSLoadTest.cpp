#include"BootstrapKRSLoadTest.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"I_O/h.cpp/All_I_O.h"
#include"Language/h.cpp/All_Language.h"
#include"Intentionality/h.cpp/Intentionality.h"
#include"Intentionality/h.cpp/Intentionality_SuperIndex.h"
#include"Intentionality/h.cpp/Intentionality_Manager.h"
#include"Bootstrap_Base/h.cpp/BootstrapIntentionalitySuperIndex.h"

#include<iostream>
#include<string>
#include<vector>

namespace Q_A {
	namespace Code_Test {

		extern bool TestResultCode;
		void Test_Assert(const char* TestName, bool Condition);

		namespace {
			// 内核启动信息链中各类实例的质性（内核超索引空间）
			constexpr unsigned int KISIOffset				= IntentionalitySuperIndex::ISIOffset;		// 0x10000
			constexpr unsigned int KCannedDataQuality		= KISIOffset + IntentionalitySuperIndex::CannedData;	// 65538
			constexpr unsigned int KStartInfoQuality		= KISIOffset + 21;	// 65557 启动信息链质性
			constexpr unsigned int KFolderAddressQuality	= KISIOffset + 53;	// 65589 文件夹地址类型
			constexpr unsigned int KRelativeAddressQuality	= KISIOffset + 54;	// 65590 相对地址类型

			constexpr unsigned int BISIOffset				= BootstrapIntentionalitySuperIndex::ISIOffset;	// 0x20000
			constexpr unsigned int BCannedDataQuality		= BISIOffset + BootstrapIntentionalitySuperIndex::CannedData;	// 131074
			constexpr unsigned int BInspireSolutionSI		= BISIOffset + BootstrapIntentionalitySuperIndex::BootstrapInspireSolution;	// 164096 自举构建用解决方案类型对象

			const char* const KernelKRSFolder = "..\\..\\KRS\\KRS_Base\\";

			// 打开 <Path> 并读入一个意向性对象；失败返回 false（成功时 Object 由调用方 Release）
			bool ReadObjectFile(const std::string& Path, Element& Object)
			{
				Element Address;
				Address.Size = (unsigned int)Path.size() + 1;
				Address.KeySpace = (char*)Path.c_str();

				Element Fstream;
				NewFstreamFunction(EmptyElement, Fstream);
				if (!OpenFstreamFunction(Address, Fstream)) {
					ZeroElementFunction(EmptyElement, Address);
					ReleaseFstreamFunction(EmptyElement, Fstream);
					return false;
				}
				ZeroElementFunction(EmptyElement, Address);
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

			// 找对象内 QualityUInt 质性槽并读质料；无槽或空质料返回 false。
			// 质料为对象内共享视图，调用方用后 Zero 解绑。
			bool ReadObjectSlot(Element& Object, unsigned int QualityUInt, Element& Material)
			{
				Element UIntElement;
				NewUIntElementFunction(EmptyElement, UIntElement);
				Element Quality;
				GetUIntElement(UIntElement) = QualityUInt;
				UIntToSuperIndexFunction(UIntElement, Quality);

				Element ParaPair;
				NewOrderedPairFunction(EmptyElement, ParaPair);
				Element Index;
				NewUIntElementFunction(EmptyElement, Index);

				GetEleOrder(ParaPair, 0) |= Quality;
				GetEleOrder(ParaPair, 1) |= Object;
				SelectIntentionalityObjectFunction(ParaPair, Index);
				ReleaseElementFunction(EmptyElement, Quality);
				ReleaseElementFunction(EmptyElement, UIntElement);

				if (GetUIntElement(Index) == UINT_MAX) {
					ReleaseElementFunction(EmptyElement, Index);
					return false;
				}
				GetEleOrder(ParaPair, 0) |= Index;
				GetEleOrder(ParaPair, 1) |= Object;
				ReadIntentionalityObjectFunction(ParaPair, Material);
				ReleaseElementFunction(EmptyElement, Index);

				if (NullElementSetTest(Material, NullElementSet)) {
					ZeroElementFunction(EmptyElement, Material);
					return false;
				}
				return true;
			}

			unsigned int SuperIndexUInt(Element& SuperIndex)
			{
				Element UIntElement;
				NewUIntElementFunction(EmptyElement, UIntElement);
				SuperIndexToUIntFunction(SuperIndex, UIntElement);
				unsigned int Result = GetUIntElement(UIntElement);
				ReleaseElementFunction(EmptyElement, UIntElement);
				return Result;
			}

			std::string MaterialToPath(Element& Material)
			{
				std::string Result(Material.KeySpace, Material.KeySpace + Material.Size);
				if (!Result.empty() && Result[Result.size() - 1] == '\0') {
					Result.resize(Result.size() - 1);
				}
				return Result;
			}

			void ReleaseObject(Element& Object)
			{
				ReleaseIntentionalityObjectFunction(EmptyElement, Object);
			}
		}

		bool BootstrapKRSLoadTestFunction(Element& Domain, Element& Range)
		{
			using namespace IntentionalitySuperIndexDictionaries_Struct;
			using namespace IntentionalitySuperIndexManager_Struct;

			// 共享断言标志只反映本测试自身的断言结果
			bool SavedTestResultCode = TestResultCode;
			TestResultCode = true;

			std::cout << "=== BootstrapKRSLoad tests ===\n";
			std::cout.flush();

			// ===== 1. 内核字典：枚举已登记的知识库入口超索引 =====
			Element DictObject;
			if (!ReadObjectFile(std::string(KernelKRSFolder) + "65558.txt", DictObject)) {
				Test_Assert("open CoreKRS dictionaries object", false);
				TestResultCode = SavedTestResultCode;
				return false;
			}
			Element DictData;
			bool DictOk = ReadObjectSlot(DictObject, KCannedDataQuality, DictData);
			Test_Assert("read CoreKRS dictionaries CannedData", DictOk);

			std::vector<unsigned int> Entries;
			if (DictOk) {
				unsigned int EntryNumber = *(unsigned int*)DictData.KeySpace;
				unsigned int Offset = sizeof(unsigned int) * 4;
				for (unsigned int midI = 0; midI < EntryNumber; midI++) {
					unsigned int EleSize = *(unsigned int*)(DictData.KeySpace + Offset);
					Element SuperIndex;
					SuperIndex.Size = EleSize;
					SuperIndex.KeySpace = DictData.KeySpace + Offset + sizeof(unsigned int);
					Entries.push_back(SuperIndexUInt(SuperIndex));
					ZeroElementFunction(EmptyElement, SuperIndex);
					Offset += sizeof(unsigned int) + EleSize;
				}
				ZeroElementFunction(EmptyElement, DictData);
			}
			ReleaseObject(DictObject);
			Test_Assert("dictionaries contain at least one KRS entry", !Entries.empty());

			// ===== 2. 遍历入口：定位 Bootstrap_KRS 登记项，解析启动信息链 =====
			std::string Folder, Relative;
			for (unsigned int midI = 0; midI < Entries.size() && Folder.empty(); midI++) {
				Element Entry;
				std::string EntryPath = std::string(KernelKRSFolder) + std::to_string(Entries[midI]) + ".txt";
				if (!ReadObjectFile(EntryPath, Entry)) {
					continue;
				}
				Element StartSI;
				if (!ReadObjectSlot(Entry, KStartInfoQuality, StartSI)) {
					ReleaseObject(Entry);
					continue;
				}
				unsigned int StartUInt = SuperIndexUInt(StartSI);
				ZeroElementFunction(EmptyElement, StartSI);
				ReleaseObject(Entry);

				Element StartInfo;
				if (!ReadObjectFile(std::string(KernelKRSFolder) + std::to_string(StartUInt) + ".txt", StartInfo)) {
					continue;
				}
				Element InstSI;
				if (ReadObjectSlot(StartInfo, KFolderAddressQuality, InstSI)) {
					unsigned int InstUInt = SuperIndexUInt(InstSI);
					ZeroElementFunction(EmptyElement, InstSI);
					Element Inst;
					if (ReadObjectFile(std::string(KernelKRSFolder) + std::to_string(InstUInt) + ".txt", Inst)) {
						Element FolderData;
						if (ReadObjectSlot(Inst, KCannedDataQuality, FolderData)) {
							std::string midFolder = MaterialToPath(FolderData);
							ZeroElementFunction(EmptyElement, FolderData);
							if (midFolder.size() >= 13 && midFolder.compare(midFolder.size() - 13, 13, "Bootstrap_KRS") == 0) {
								Folder = midFolder;
							}
						}
						ReleaseObject(Inst);
					}
				}
				if (!Folder.empty()) {
					// 相对地址实例：意向性字典对象相对文件夹的路径
					if (ReadObjectSlot(StartInfo, KRelativeAddressQuality, InstSI)) {
						unsigned int InstUInt = SuperIndexUInt(InstSI);
						ZeroElementFunction(EmptyElement, InstSI);
						Element Inst;
						if (ReadObjectFile(std::string(KernelKRSFolder) + std::to_string(InstUInt) + ".txt", Inst)) {
							Element RelData;
							if (ReadObjectSlot(Inst, KCannedDataQuality, RelData)) {
								Relative = MaterialToPath(RelData);
								ZeroElementFunction(EmptyElement, RelData);
							}
							ReleaseObject(Inst);
						}
					}
				}
				ReleaseObject(StartInfo);
			}
			Test_Assert("locate Bootstrap_KRS entry in dictionaries", !Folder.empty());
			Test_Assert("relative dictionaries address recorded", !Relative.empty());
			if (Folder.empty() || Relative.empty()) {
				TestResultCode = SavedTestResultCode;
				return false;
			}

			// ===== 3. 文件夹地址 + 相对地址 → 打开意向性管理字典 → ISID =====
			Element BootstrapDictObject;
			std::string DictPath = Folder + "\\" + Relative;
			Test_Assert("open Bootstrap dictionaries object file",
				ReadObjectFile(DictPath, BootstrapDictObject));

			Element ISIDData;
			bool ISIDOk = ReadObjectSlot(BootstrapDictObject, BCannedDataQuality, ISIDData);
			Test_Assert("read Bootstrap dictionaries CannedData", ISIDOk);
			if (!ISIDOk) {
				ReleaseObject(BootstrapDictObject);
				TestResultCode = SavedTestResultCode;
				return false;
			}

			Element Dictionaries;
			NewIntentionalitySuperIndexDictionariesFunction(EmptyElement, Dictionaries);
			try {
				InformationToIntentionalitySuperIndexDictionariesFunction(ISIDData, Dictionaries);
			}
			catch (Element&) {
				Test_Assert("deserialize ISID", false);
				ZeroElementFunction(EmptyElement, ISIDData);
				ReleaseObject(BootstrapDictObject);
				ReleaseElementFunction(EmptyElement, Dictionaries);
				TestResultCode = SavedTestResultCode;
				return false;
			}
			ZeroElementFunction(EmptyElement, ISIDData);
			ReleaseObject(BootstrapDictObject);

			unsigned int RangeCount = GetUIntElement(GetEleOrder(GetEleOrder(Dictionaries, ISID_Order), 0));
			Test_Assert("ISID has base-objects + type-object ranges", RangeCount == 2);
			unsigned int RangeBegin = SuperIndexUInt(GetEleOrder(GetEleOrder(Dictionaries, ISID_Order), 1));
			unsigned int RangeEnd = SuperIndexUInt(GetEleOrder(GetEleOrder(Dictionaries, ISID_Order), 2));
			Test_Assert("ISID range covers Bootstrap base objects",
				RangeBegin == BISIOffset && RangeEnd >= BISIOffset + 3);
			unsigned int Range2Begin = SuperIndexUInt(GetEleOrder(GetEleOrder(Dictionaries, ISID_Order), 3));
			unsigned int Range2End = SuperIndexUInt(GetEleOrder(GetEleOrder(Dictionaries, ISID_Order), 4));
			Test_Assert("ISID second range = inspire-solution type object",
				Range2Begin == BInspireSolutionSI && Range2End == BInspireSolutionSI);

			// ===== 4. 管理者对象 → 页序 → 首存储页空序（仿 IntentionalityManageLoad） =====
			Element ManagerObject;
			std::string ManagerPath = Folder + "\\" + std::to_string(RangeBegin) + ".txt";
			Test_Assert("open intentionality manager object", ReadObjectFile(ManagerPath, ManagerObject));

			Element ManagerInfo;
			bool MngOk = ReadObjectSlot(ManagerObject, BCannedDataQuality, ManagerInfo);
			Test_Assert("read manager CannedData", MngOk);

			Element Manager;
			NewIntentionalitySuperIndexManagerFunction(EmptyElement, Manager);
			if (MngOk) {
				try {
					InformationToIntentionalitySuperIndexManagerFunction(ManagerInfo, Manager);
				}
				catch (Element&) {
					Test_Assert("deserialize manager information", false);
					ZeroElementFunction(EmptyElement, ManagerInfo);
					ReleaseObject(ManagerObject);
					ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, Dictionaries);
					TestResultCode = SavedTestResultCode;
					return false;
				}
				ZeroElementFunction(EmptyElement, ManagerInfo);
			}
			ReleaseObject(ManagerObject);

			unsigned int PageNumber = GetUIntElement(GetEleOrder(Manager, ISIManager_PageNumber));
			Test_Assert("manager has exactly one storage page", PageNumber == 1);
			unsigned int PageSI = 0;
			if (PageNumber > 0) {
				PageSI = SuperIndexUInt(GetEleOrder(GetEleOrder(GetEleOrder(Manager, ISIManager_PageOrder), 0), ISIMPage_SuperIndex));
			}
			Test_Assert("first page super index = base+1", PageSI == BISIOffset + 1);

			Element PageObject;
			std::string PagePath = Folder + "\\" + std::to_string(PageSI) + ".txt";
			Test_Assert("open first storage page object", ReadObjectFile(PagePath, PageObject));

			Element PageInfo;
			bool PageOk = ReadObjectSlot(PageObject, BCannedDataQuality, PageInfo);
			Test_Assert("read page CannedData", PageOk);

			Element EmptyOrder;
			NewIntentionalityEmptyOrderFunction(EmptyElement, EmptyOrder);
			if (PageOk) {
				try {
					InformationToIntentionalityEmptyOrderFunction(PageInfo, EmptyOrder);
				}
				catch (Element&) {
					Test_Assert("deserialize page empty order", false);
					ZeroElementFunction(EmptyElement, PageInfo);
					ReleaseObject(PageObject);
					ReleaseIntentionalitySuperIndexManagerFunction(EmptyElement, Manager);
					ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, Dictionaries);
					TestResultCode = SavedTestResultCode;
					return false;
				}
				ZeroElementFunction(EmptyElement, PageInfo);
			}
			ReleaseObject(PageObject);

			Test_Assert("empty order independent item = manager SI",
				SuperIndexUInt(GetEleOrder(EmptyOrder, 1)) == RangeBegin);
			Test_Assert("empty order occupied ranges cover all ISID ranges",
				GetUIntElement(GetEleOrder(EmptyOrder, 0)) == RangeCount &&
				SuperIndexUInt(GetEleOrder(EmptyOrder, 2)) == RangeBegin &&
				SuperIndexUInt(GetEleOrder(EmptyOrder, 3)) == RangeEnd &&
				SuperIndexUInt(GetEleOrder(EmptyOrder, 4)) == Range2Begin &&
				SuperIndexUInt(GetEleOrder(EmptyOrder, 5)) == Range2End);

			ReleaseIntentionalityEmptyOrderFunction(EmptyElement, EmptyOrder);
			ReleaseIntentionalitySuperIndexManagerFunction(EmptyElement, Manager);
			ReleaseIntentionalitySuperIndexDictionariesFunction(EmptyElement, Dictionaries);

			// ===== 5. 逐对象装载 ISID 全部区间内对象 =====
			bool AllLoaded = true;
			const unsigned int Ranges[2][2] = { { RangeBegin, RangeEnd }, { Range2Begin, Range2End } };
			for (unsigned int RI = 0; RI < RangeCount && RI < 2; RI++) {
				for (unsigned int SI = Ranges[RI][0]; SI <= Ranges[RI][1]; SI++) {
					Element Obj;
					std::string ObjPath = Folder + "\\" + std::to_string(SI) + ".txt";
					bool Ok = ReadObjectFile(ObjPath, Obj);
					std::string Name = "load intentionality object " + std::to_string(SI);
					Test_Assert(Name.c_str(), Ok);
					if (Ok) {
						ReleaseObject(Obj);
					}
					else {
						AllLoaded = false;
					}
				}
			}
			Test_Assert("all ISID objects loadable", AllLoaded);

			bool Result = TestResultCode;
			TestResultCode = SavedTestResultCode;
			return Result;
		}
	}
}
