#include"UiRender.h"
#include"KRSGen_Shared/h.cpp/KrsGenSupport.h"
#include"E_S_M/h.cpp/All_E_S_M.h"
#include <Windows.h>
#include <iostream>
#include <string>
#include <vector>

namespace Q_A {
	namespace {
		using namespace UiRenderIntentionalitySuperIndex;
		using namespace KrsGen;

		const SixObjectLayout kLayout = {
			ISIOffset,
			ISIMI, One_SuperIndex, CannedData, SIIDI, ShowStream, BaseInformation,
			MapTable, E_Belong_S, CoreKRSMapTable, CoreKRSBaseInformation,
			ObjectBegin, ObjectEnd
		};

		const char* kSymbols[] = {
			"UiRenderVersion",
			"UiRenderTree",
			"UiRenderStatus",
			"UiRenderCommands",
			"UiRenderClearCmds",
			"UiRenderItemRect",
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

	bool UiRenderGenerateKRSDataFunction(Element& Domain, Element& Range)
	{
		(void)Domain; (void)Range;
		const std::string LibFolder = "..\\..\\KRS\\UiRender_KRS\\";
		const std::string KernelFolder = "..\\..\\KRS\\KRS_Base\\";
		const std::string DictPath = KernelFolder + "65558.txt";

		const bool Force = GetEnvironmentVariableA("Q_A_UIR_FORCE_GEN", nullptr, 0) != 0;
		bool SixOk = false;
		if (!Force && AlreadyGenerated(kLayout, LibFolder, DictPath, EntrySI, SixOk)) {
			std::cout << "UiRender: already generated and registered; skipped." << std::endl;
			return true;
		}
		if (Force) std::cout << "UiRender: force regeneration" << std::endl;

		if (GetFileAttributesA(LibFolder.c_str()) == INVALID_FILE_ATTRIBUTES) {
			if (!CreateDirectoryA(LibFolder.c_str(), nullptr)) {
				std::cout << "UiRender: cannot create " << LibFolder << "\n";
				return false;
			}
		}

		std::vector<unsigned int> MergedSIs;
		std::vector<Element> MergedObjs;

		if (!BuildSixObjects(kLayout, LibFolder,
			L"界面渲染知识库管理者",
			L"界面渲染知识库第一存储页",
			L"界面渲染知识库包含信息",
			L"界面渲染知识库意向性管理者字典",
			L"界面渲染知识库基础信息",
			L"界面渲染知识库通用映射符号表",
			kSymbols, (unsigned int)(sizeof(kSymbols) / sizeof(kSymbols[0])),
			MergedSIs, MergedObjs)) {
			for (auto& O : MergedObjs) ReleaseIntentionalityObjectFunction(EmptyElement, O);
			std::cout << "UiRender: six base objects failed\n";
			return false;
		}
		std::cout << "UiRender: six base objects written ("
			<< (sizeof(kSymbols) / sizeof(kSymbols[0])) << " symbols)\n";

		const struct { unsigned int Code; const wchar_t* Name; } kTypes[] = {
			{ T_RenderReport,	L"渲染报告" },
			{ T_RenderCmd,		L"交互命令" },
			{ T_RenderStat,		L"渲染统计" },
		};
		for (const auto& T : kTypes) {
			Element Obj;
			if (!WriteTypeObject(LibFolder, T.Code, T.Name, Obj)) {
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				for (auto& O : MergedObjs) ReleaseIntentionalityObjectFunction(EmptyElement, O);
				return false;
			}
			MergedSIs.push_back(ISIOffset + T.Code);
			MergedObjs.push_back(Obj);
		}

		const struct {
			unsigned int Code; unsigned int Type; const wchar_t* Name; const wchar_t* Note;
		} kConcepts[] = {
			{ 16, T_RenderReport, L"跳过可见",
			  L"未支持的 Kind 计入 skipped 并记录名称，绝不静默丢。"
			  L"「声明了但画不出来」若不可见，界面缺块会无从查起。" },
			{ 17, T_RenderCmd, L"只入队不执行",
			  L"按钮点击不在渲染循环里执行业务逻辑（会递归与状态撕裂），"
			  L"只把 cmd 属性推进命令队列，由调用方在帧后取走执行。" },
			{ 18, T_RenderCmd, L"帧后派发",
			  L"调用方在 UiRenderTree 之后逐个取命令执行并清队列，"
			  L"这样「画」与「决策」彻底解耦，渲染器可以脱离业务单测。" },
			{ 19, T_RenderStat, L"注入而非链接",
			  L"渲染库不静态链接 ImGuiCore：它只依赖「按名调 ImGui 原语」这一契约，"
			  L"由 QaUiRenderSetUms 注入调用器。这样可以脱离 ImGui 用桩函数单测。" },
		};
		for (const auto& C : kConcepts) {
			Element Obj;
			if (!WriteConcept(LibFolder, C.Code, C.Type, C.Name, C.Note, Obj)) {
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				for (auto& O : MergedObjs) ReleaseIntentionalityObjectFunction(EmptyElement, O);
				return false;
			}
			MergedSIs.push_back(ISIOffset + C.Code);
			MergedObjs.push_back(Obj);
		}
		std::cout << "UiRender: 3 type objects + "
			<< (sizeof(kConcepts) / sizeof(kConcepts[0])) << " concept entries written\n";

		std::string Why;
		bool Reg = FinishRegistration(kLayout, LibFolder, KernelFolder, EntrySI,
			L"界面渲染知识库",
			"..\\..\\x64\\Debug\\UiRender_Base.dll",
			{ 65595, 66195 }, MergedSIs, MergedObjs, Why);
		for (auto& O : MergedObjs) ReleaseIntentionalityObjectFunction(EmptyElement, O);
		if (!Reg) {
			std::cout << "UiRender: registration failed: " << Why << "\n";
			return false;
		}
		std::cout << "UiRender: merged.txt (" << MergedSIs.size()
			<< " records), entry " << EntrySI << " -> "
			<< (Why.empty() ? "appended" : Why) << "\n";
		return true;
	}
}