#include"ZeroPollingRun.h"
#include"KRSGen_Shared/h.cpp/KrsGenSupport.h"

#include"E_S_M/h.cpp/All_E_S_M.h"

#include<Windows.h>
#include<iostream>
#include<string>
#include<vector>

namespace Q_A {
	namespace {
		using namespace ZeroPollingRunIntentionalitySuperIndex;
		using namespace KrsGen;

		const SixObjectLayout kLayout = {
			ISIOffset,
			ISIMI, One_SuperIndex, CannedData, SIIDI, ShowStream, BaseInformation,
			MapTable, E_Belong_S, CoreKRSMapTable, CoreKRSBaseInformation,
			ObjectBegin, ObjectEnd
		};

		// 符号表必须与 DLL 实际导出**完全一致**：内核按名 GetProcAddress 装配，
		// 表里没列的符号即使 dll 导出了也无法按名调用（表现为 probe 里 found=0）。
		const char* kSymbols[] = {
			"ZeroPollingVersion",
			"ZeroPollingAttachHost",
			"SubZpdCreate",
			"SubZpdStart",
			"SubZpdStop",
			"SubZpdDestroy",
			"SubZpdStep",
			"SubZpdStatus",
			"SubZpdIsValid",
			"SubZpdListContexts",
			"SubZpdPrivateMap",
			"SubZpdMountKRS",
			"SubZpdList",
			"SubZpdMetric",
			"SubZpdShareContext",
		};

		bool WriteTypeObject(const std::string& LibFolder, unsigned int Code,
			const wchar_t* Name, Element& Out)
		{
			NewIntentionalityObjectFunction(EmptyElement, Out);
			Element Stream;
			MakeGBKStream(Name, Stream);
			ObjectAddPairUInt(Out, ISIOffset + ShowStream, Stream);
			return WriteObjectFile(LibFolder + std::to_string(ISIOffset + Code) + ".txt", Out);
		}
	}

	bool ZeroPollingRunGenerateKRSDataFunction(Element& Domain, Element& Range)
	{
		(void)Domain;
		(void)Range;

		const std::string LibFolder = "..\\..\\KRS\\ZeroPollingRun_KRS\\";
		const std::string KernelFolder = "..\\..\\KRS\\KRS_Base\\";
		const std::string DictPath = KernelFolder + "65558.txt";

		bool SixOk = false;
		if (AlreadyGenerated(kLayout, LibFolder, DictPath, EntrySI, SixOk)) {
			std::cout << "ZeroPollingRun: already generated and registered; skipped.\n";
			return true;
		}

		if (GetFileAttributesA(LibFolder.c_str()) == INVALID_FILE_ATTRIBUTES) {
			if (!CreateDirectoryA(LibFolder.c_str(), nullptr)) {
				std::cout << "ZeroPollingRun: cannot create " << LibFolder << "\n";
				return false;
			}
		}

		std::vector<unsigned int> MergedSIs;
		std::vector<Element> MergedObjs;

		if (!BuildSixObjects(kLayout, LibFolder,
			L"零轮询机运行知识库管理者",
			L"零轮询机运行知识库第一存储页",
			L"零轮询机运行知识库包含信息",
			L"零轮询机运行知识库意向性管理者字典",
			L"零轮询机运行知识库基础信息",
			L"零轮询机运行知识库通用映射符号表",
			kSymbols, (unsigned int)(sizeof(kSymbols) / sizeof(kSymbols[0])),
			MergedSIs, MergedObjs)) {
			for (auto& O : MergedObjs) ReleaseIntentionalityObjectFunction(EmptyElement, O);
			std::cout << "ZeroPollingRun: six base objects failed\n";
			return false;
		}
		std::cout << "ZeroPollingRun: six base objects written ("
			<< (sizeof(kSymbols) / sizeof(kSymbols[0])) << " symbols)\n";

		const struct { unsigned int Code; const wchar_t* Name; } kTypes[] = {
			{ T_SubZpd,		L"子零轮询机实例" },
			{ T_RunStats,	L"子零轮询机运行统计" },
			{ T_RunError,	L"子零轮询机运行错误" },
		};
		for (const auto& T : kTypes) {
			Element Obj;
			if (!WriteTypeObject(LibFolder, T.Code, T.Name, Obj)) {
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				for (auto& O : MergedObjs) ReleaseIntentionalityObjectFunction(EmptyElement, O);
				std::cout << "ZeroPollingRun: type object " << T.Code << " failed\n";
				return false;
			}
			MergedSIs.push_back(ISIOffset + T.Code);
			MergedObjs.push_back(Obj);
		}
		std::cout << "ZeroPollingRun: " << (sizeof(kTypes) / sizeof(kTypes[0]))
			<< " type objects written\n";

		// 依赖：自举（语法/字典）+ 零轮询机概念库（66191）——概念先于运行进语境。
		std::string Why;
		bool Reg = FinishRegistration(kLayout, LibFolder, KernelFolder, EntrySI,
			L"零轮询机运行知识库",
			"..\\..\\x64\\Debug\\ZeroPollingRun_Base.dll",
			{ 65595, 66191 }, MergedSIs, MergedObjs, Why);
		for (auto& O : MergedObjs) ReleaseIntentionalityObjectFunction(EmptyElement, O);
		if (!Reg) {
			std::cout << "ZeroPollingRun: registration failed: " << Why << "\n";
			return false;
		}
		std::cout << "ZeroPollingRun: merged.txt (" << MergedSIs.size()
			<< " records), entry " << EntrySI << " -> "
			<< (Why.empty() ? "appended" : Why) << "\n";
		return true;
	}

	Map ZeroPollingRunGenerateKRSData(&NullElementSet, &NullElementSet,
		ZeroPollingRunGenerateKRSDataFunction);
}