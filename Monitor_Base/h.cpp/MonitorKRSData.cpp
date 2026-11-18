#include"Monitor.h"
#include"KRSGen_Shared/h.cpp/KrsGenSupport.h"

#include"E_S_M/h.cpp/All_E_S_M.h"

#include<Windows.h>
#include<iostream>
#include<string>
#include<vector>

namespace Q_A {
	namespace {
		using namespace MonitorIntentionalitySuperIndex;
		using namespace KrsGen;

		const SixObjectLayout kLayout = {
			ISIOffset,
			ISIMI, One_SuperIndex, CannedData, SIIDI, ShowStream, BaseInformation,
			MapTable, E_Belong_S, CoreKRSMapTable, CoreKRSBaseInformation,
			ObjectBegin, ObjectEnd
		};

		const char* kSymbols[] = {
			"MonitorVersion",
			"MonitorAttachProvider",
			"MonitorSetPlan",
			"MonitorGetPlan",
			"MonitorSample",
			"MonitorReport",
			"MonitorStatus",
			"MonitorEvaluate",
			"MonitorReset",
			"MonitorSetSelect",
			"MonitorGetSelect",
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

		bool WriteConcept(const std::string& LibFolder, unsigned int Code,
			unsigned int TypeCode, const wchar_t* Name, const wchar_t* Note,
			Element& Out)
		{
			NewIntentionalityObjectFunction(EmptyElement, Out);
			Element V;
			MakeSI(ISIOffset + TypeCode, V);
			ObjectAddPairUInt(Out, ISIOffset + E_Belong_S, V);

			Element N;
			MakeGBKStream(Name, N);
			ObjectAddPairUInt(Out, ISIOffset + ShowStream, N);

			Element T;
			MakeGBKStream(Note, T);
			ObjectAddPairUInt(Out, ISIOffset + Q_Note, T);

			return WriteObjectFile(LibFolder + std::to_string(ISIOffset + Code) + ".txt", Out);
		}
	}

	bool MonitorGenerateKRSDataFunction(Element& Domain, Element& Range)
	{
		(void)Domain;
		(void)Range;

		const std::string LibFolder = "..\\..\\KRS\\Monitor_KRS\\";
		const std::string KernelFolder = "..\\..\\KRS\\KRS_Base\\";
		const std::string DictPath = KernelFolder + "65558.txt";

		// Q_A_MON_FORCE_GEN=1 强制走完整注册流程。
		// 为什么需要：AlreadyGenerated 只查「六个基础对象非空 + merged 存在 +
		// 字典登记位为 1」，它**不查内核 section end 是否已推进到本库**。
		// 于是「字典已登记但 section end 没扩展」这种中间态会被判成「已完成」
		// 永久跳过 —— 库挂了名却不会被扫描到，表现为 kbase.object 返回空。
		const bool Force = GetEnvironmentVariableA("Q_A_MON_FORCE_GEN", nullptr, 0) != 0;
		bool SixOk = false;
		if (!Force && AlreadyGenerated(kLayout, LibFolder, DictPath, EntrySI, SixOk)) {
			std::cout << "Monitor: already generated and registered; skipped." << std::endl;
			return true;
		}
		if (Force) std::cout << "Monitor: force regeneration" << std::endl;

		if (GetFileAttributesA(LibFolder.c_str()) == INVALID_FILE_ATTRIBUTES) {
			if (!CreateDirectoryA(LibFolder.c_str(), nullptr)) {
				std::cout << "Monitor: cannot create " << LibFolder << "\n";
				return false;
			}
		}

		std::vector<unsigned int> MergedSIs;
		std::vector<Element> MergedObjs;

		if (!BuildSixObjects(kLayout, LibFolder,
			L"监控知识库管理者",
			L"监控知识库第一存储页",
			L"监控知识库包含信息",
			L"监控知识库意向性管理者字典",
			L"监控知识库基础信息",
			L"监控知识库通用映射符号表",
			kSymbols, (unsigned int)(sizeof(kSymbols) / sizeof(kSymbols[0])),
			MergedSIs, MergedObjs)) {
			for (auto& O : MergedObjs) ReleaseIntentionalityObjectFunction(EmptyElement, O);
			std::cout << "Monitor: six base objects failed\n";
			return false;
		}
		std::cout << "Monitor: six base objects written ("
			<< (sizeof(kSymbols) / sizeof(kSymbols[0])) << " symbols)\n";

		// ===== 类型对象 =====
		const struct { unsigned int Code; const wchar_t* Name; } kTypes[] = {
			{ T_MonitorWatch,	 L"监控项" },
			{ T_MonitorSample,	 L"监控采样" },
			{ T_MonitorAlert,	 L"监控告警" },
			{ T_MonitorReport,	 L"监控报告" },
			{ T_MonitorProvider, L"监控提供者" },
		};
		for (const auto& T : kTypes) {
			Element Obj;
			if (!WriteTypeObject(LibFolder, T.Code, T.Name, Obj)) {
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				for (auto& O : MergedObjs) ReleaseIntentionalityObjectFunction(EmptyElement, O);
				std::cout << "Monitor: type object " << T.Code << " failed\n";
				return false;
			}
			MergedSIs.push_back(ISIOffset + T.Code);
			MergedObjs.push_back(Obj);
		}

		// ===== 领域概念条目（监控语义只服务本库，不具通用性，故建在此处）=====
		const struct {
			unsigned int Code; unsigned int Type; const wchar_t* Name; const wchar_t* Note;
		} kConcepts[] = {
			{ 16, T_MonitorWatch, L"阈值判据",
			  L"一条监视规则 = 指标键 + 比较算子 + 阈值 + 越界动作 + 抑制窗口 + 缩放系数。"
			  L"策略与采集分离：采集由提供者负责，本条目只描述「何时算异常」。" },
			{ 17, T_MonitorWatch, L"未知键拒绝",
			  L"键必须在提供者枚举中出现，否则该规则被拒并计入 LastError。"
			  L"静默接受会让规则永不触发且毫无线索——这类静默失效最难查。" },
			{ 18, T_MonitorSample, L"原始值与缩放值",
			  L"采样记原始值；判定用「原始值 × 缩放系数」，便于把字节换算成 MB。"
			  L"告警里两个值都留，避免事后无法判断是阈值错还是单位错。" },
			{ 19, T_MonitorAlert, L"抑制窗口",
			  L"同一条规则在窗口内只报一次。周期 500ms 且指标持续越界时，"
			  L"不去重会把报告缓冲瞬间撑满，反而淹没真正的突变。" },
			{ 20, T_MonitorReport, L"增量取报告",
			  L"每条告警带自增序号，调用方传 sinceSeq 只取更新的部分，"
			  L"避免重复处理。环形缓冲固定上限，超出按 FIFO 丢弃。" },
			{ 21, T_MonitorProvider, L"跨 DLL 指标来源",
			  L"提供者是函数指针表，由 daemon 静态持有、本库只存指针不释放。"
			  L"关键指标都是宿主进程静态量，DLL 看不到，故必须反向调用。" },
			{ 22, T_MonitorProvider, L"键表枚举",
			  L"提供者以 EnumKeys 枚举可用键，本库不内置清单。"
			  L"内置清单必然与宿主漂移——这正是「四处对齐」那类坑的同型。" },
		};
		for (const auto& C : kConcepts) {
			Element Obj;
			if (!WriteConcept(LibFolder, C.Code, C.Type, C.Name, C.Note, Obj)) {
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				for (auto& O : MergedObjs) ReleaseIntentionalityObjectFunction(EmptyElement, O);
				std::cout << "Monitor: concept " << C.Code << " failed\n";
				return false;
			}
			MergedSIs.push_back(ISIOffset + C.Code);
			MergedObjs.push_back(Obj);
		}
		std::cout << "Monitor: 5 type objects + "
			<< (sizeof(kConcepts) / sizeof(kConcepts[0])) << " concept entries written\n";

		// 依赖：自举 + 概念库 + 运行库（监控对象是零轮询机）+ 子智能体库（承载形态）。
		std::string Why;
		bool Reg = FinishRegistration(kLayout, LibFolder, KernelFolder, EntrySI,
			L"监控知识库",
			"..\\..\\x64\\Debug\\Monitor_Base.dll",
			{ 65595, 66191, 66192 }, MergedSIs, MergedObjs, Why);
		for (auto& O : MergedObjs) ReleaseIntentionalityObjectFunction(EmptyElement, O);
		if (!Reg) {
			std::cout << "Monitor: registration failed: " << Why << "\n";
			return false;
		}
		std::cout << "Monitor: merged.txt (" << MergedSIs.size()
			<< " records), entry " << EntrySI << " -> "
			<< (Why.empty() ? "appended" : Why) << "\n";
		return true;
	}
}