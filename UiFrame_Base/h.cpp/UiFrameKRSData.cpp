#include"UiFrame.h"
#include"KRSGen_Shared/h.cpp/KrsGenSupport.h"

#include"E_S_M/h.cpp/All_E_S_M.h"

#include<Windows.h>
#include<iostream>
#include<string>
#include<vector>

namespace Q_A {
	namespace {
		using namespace UiFrameIntentionalitySuperIndex;
		using namespace KrsGen;

		const SixObjectLayout kLayout = {
			ISIOffset,
			ISIMI, One_SuperIndex, CannedData, SIIDI, ShowStream, BaseInformation,
			MapTable, E_Belong_S, CoreKRSMapTable, CoreKRSBaseInformation,
			ObjectBegin, ObjectEnd
		};

		const char* kSymbols[] = {
			"UiFrameVersion",
			"UiFrameIde",
			"UiFrameFromSpec",
			"UiFrameValidate",
			"UiFrameFlatten",
			"UiFrameFind",
			"UiFrameFromTable",
			"UiFrameInspire",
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

	bool UiFrameGenerateKRSDataFunction(Element& Domain, Element& Range)
	{
		(void)Domain;
		(void)Range;

		const std::string LibFolder = "..\\..\\KRS\\UiFrame_KRS\\";
		const std::string KernelFolder = "..\\..\\KRS\\KRS_Base\\";
		const std::string DictPath = KernelFolder + "65558.txt";

		// Q_A_UIF_FORCE_GEN=1 强制走完整注册。
		// AlreadyGenerated 不查内核 section end 是否推进，故「字典已登记但
		// section end 没扩」会被永久判成已完成（见 Skill §3.40）。
		const bool Force = GetEnvironmentVariableA("Q_A_UIF_FORCE_GEN", nullptr, 0) != 0;
		bool SixOk = false;
		if (!Force && AlreadyGenerated(kLayout, LibFolder, DictPath, EntrySI, SixOk)) {
			std::cout << "UiFrame: already generated and registered; skipped." << std::endl;
			return true;
		}
		if (Force) std::cout << "UiFrame: force regeneration" << std::endl;

		if (GetFileAttributesA(LibFolder.c_str()) == INVALID_FILE_ATTRIBUTES) {
			if (!CreateDirectoryA(LibFolder.c_str(), nullptr)) {
				std::cout << "UiFrame: cannot create " << LibFolder << "\n";
				return false;
			}
		}

		std::vector<unsigned int> MergedSIs;
		std::vector<Element> MergedObjs;

		if (!BuildSixObjects(kLayout, LibFolder,
			L"界面框架知识库管理者",
			L"界面框架知识库第一存储页",
			L"界面框架知识库包含信息",
			L"界面框架知识库意向性管理者字典",
			L"界面框架知识库基础信息",
			L"界面框架知识库通用映射符号表",
			kSymbols, (unsigned int)(sizeof(kSymbols) / sizeof(kSymbols[0])),
			MergedSIs, MergedObjs)) {
			for (auto& O : MergedObjs) ReleaseIntentionalityObjectFunction(EmptyElement, O);
			std::cout << "UiFrame: six base objects failed\n";
			return false;
		}
		std::cout << "UiFrame: six base objects written ("
			<< (sizeof(kSymbols) / sizeof(kSymbols[0])) << " symbols)\n";

		const struct { unsigned int Code; const wchar_t* Name; } kTypes[] = {
			{ T_UiNode,		L"界面节点" },
			{ T_UiAttr,		L"界面属性" },
			{ T_UiFrame,	L"界面框架" },
			{ T_UiInspire,	L"启发工作项" },
		};
		for (const auto& T : kTypes) {
			Element Obj;
			if (!WriteTypeObject(LibFolder, T.Code, T.Name, Obj)) {
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				for (auto& O : MergedObjs) ReleaseIntentionalityObjectFunction(EmptyElement, O);
				std::cout << "UiFrame: type object " << T.Code << " failed\n";
				return false;
			}
			MergedSIs.push_back(ISIOffset + T.Code);
			MergedObjs.push_back(Obj);
		}

		// 领域概念条目：界面语义只服务本库，不具通用性
		const struct {
			unsigned int Code; unsigned int Type; const wchar_t* Name; const wchar_t* Note;
		} kConcepts[] = {
			{ 16, T_UiNode, L"固定六槽节点",
			  L"节点用固定六槽（Kind/Id/Title/Attrs/Children/Flags），"
			  L"不用任意 key-value：渲染侧读取要常数时间、无解析、无歧义；"
			  L"可变的部分放进 Attrs。与监控库的规则序同构。" },
			{ 17, T_UiNode, L"区域树",
			  L"一个界面是一棵区域树，子节点递归同构。深度上限 8 层、节点上限 4096，"
			  L"超出即截断——界面结构失控比画面难看更该防。" },
			{ 18, T_UiAttr, L"弱类型属性",
			  L"属性值是字节流而非强类型：属性种类会持续增加，强类型序每加一种就要改结构；"
			  L"渲染时才解释，解释失败可降级为默认值并记一条诊断。" },
			{ 19, T_UiFrame, L"框架与渲染分离",
			  L"框架库不含渲染代码：它只声明「有哪些区域、什么层级」。"
			  L"同一个框架描述可以被 ImGui 渲染、被 DOM 渲染、或只做结构校验。" },
			{ 20, T_UiInspire, L"启发投递与去重",
			  L"每个非 Root 节点投递为一条启发工作项，键为 ui/<Kind>/<Id>。"
			  L"投递成功即置 Flags.Inspire 位，重复调用返回 0——"
			  L"避免同键解法并发部署互踩共享工作槽。" },
			{ 21, T_UiInspire, L"只投递不执行",
			  L"框架库只负责把界面元素变成可捕获的工作项，不负责怎么画。"
			  L"渲染由捕获方（渲染库）完成——这是「框架提供节点、其他库捕获解决」的落点。" },
		};
		for (const auto& C : kConcepts) {
			Element Obj;
			if (!WriteConcept(LibFolder, C.Code, C.Type, C.Name, C.Note, Obj)) {
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				for (auto& O : MergedObjs) ReleaseIntentionalityObjectFunction(EmptyElement, O);
				std::cout << "UiFrame: concept " << C.Code << " failed\n";
				return false;
			}
			MergedSIs.push_back(ISIOffset + C.Code);
			MergedObjs.push_back(Obj);
		}
		std::cout << "UiFrame: 4 type objects + "
			<< (sizeof(kConcepts) / sizeof(kConcepts[0])) << " concept entries written\n";

		std::string Why;
		bool Reg = FinishRegistration(kLayout, LibFolder, KernelFolder, EntrySI,
			L"界面框架知识库",
			"..\\..\\x64\\Debug\\UiFrame_Base.dll",
			{ 65595, 66191 }, MergedSIs, MergedObjs, Why);
		for (auto& O : MergedObjs) ReleaseIntentionalityObjectFunction(EmptyElement, O);
		if (!Reg) {
			std::cout << "UiFrame: registration failed: " << Why << "\n";
			return false;
		}
		std::cout << "UiFrame: merged.txt (" << MergedSIs.size()
			<< " records), entry " << EntrySI << " -> "
			<< (Why.empty() ? "appended" : Why) << "\n";
		return true;
	}
}