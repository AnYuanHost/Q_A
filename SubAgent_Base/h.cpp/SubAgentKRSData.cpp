#include"SubAgent.h"
#include"KRSGen_Shared/h.cpp/KrsGenSupport.h"

#include"E_S_M/h.cpp/All_E_S_M.h"

#include<Windows.h>
#include<iostream>
#include<string>
#include<vector>

namespace Q_A {
	namespace {
		using namespace SubAgentIntentionalitySuperIndex;
		using namespace KrsGen;

		const SixObjectLayout kLayout = {
			ISIOffset,
			ISIMI, One_SuperIndex, CannedData, SIIDI, ShowStream, BaseInformation,
			MapTable, E_Belong_S, CoreKRSMapTable, CoreKRSBaseInformation,
			ObjectBegin, ObjectEnd
		};

		const char* kSymbols[] = {
			"SubAgentVersion",
			"SubAgentAttachHost",
			"SubAgentRegister",
			"SubAgentUnregister",
			"SubAgentStart",
			"SubAgentStop",
			"SubAgentPost",
			"SubAgentTake",
			"SubAgentHeartbeat",
			"SubAgentList",
			"SubAgentBroadcast",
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

		// 领域概念条目：{E_Belong_S→类型, ShowStream→名, Q_Note→说明}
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
			ObjectAddPairUInt(Out, ISIOffset + Q_TaskKind, T);

			return WriteObjectFile(LibFolder + std::to_string(ISIOffset + Code) + ".txt", Out);
		}
	}

	bool SubAgentGenerateKRSDataFunction(Element& Domain, Element& Range)
	{
		(void)Domain;
		(void)Range;

		const std::string LibFolder = "..\\..\\KRS\\SubAgent_KRS\\";
		const std::string KernelFolder = "..\\..\\KRS\\KRS_Base\\";
		const std::string DictPath = KernelFolder + "65558.txt";

		bool SixOk = false;
		if (AlreadyGenerated(kLayout, LibFolder, DictPath, EntrySI, SixOk)) {
			std::cout << "SubAgent: already generated and registered; skipped.\n";
			return true;
		}

		if (GetFileAttributesA(LibFolder.c_str()) == INVALID_FILE_ATTRIBUTES) {
			if (!CreateDirectoryA(LibFolder.c_str(), nullptr)) {
				std::cout << "SubAgent: cannot create " << LibFolder << "\n";
				return false;
			}
		}

		std::vector<unsigned int> MergedSIs;
		std::vector<Element> MergedObjs;

		if (!BuildSixObjects(kLayout, LibFolder,
			L"子智能体知识库管理者",
			L"子智能体知识库第一存储页",
			L"子智能体知识库包含信息",
			L"子智能体知识库意向性管理者字典",
			L"子智能体知识库基础信息",
			L"子智能体知识库通用映射符号表",
			kSymbols, (unsigned int)(sizeof(kSymbols) / sizeof(kSymbols[0])),
			MergedSIs, MergedObjs)) {
			for (auto& O : MergedObjs) ReleaseIntentionalityObjectFunction(EmptyElement, O);
			std::cout << "SubAgent: six base objects failed\n";
			return false;
		}
		std::cout << "SubAgent: six base objects written ("
			<< (sizeof(kSymbols) / sizeof(kSymbols[0])) << " symbols)\n";

		// ===== 类型对象 =====
		const struct { unsigned int Code; const wchar_t* Name; } kTypes[] = {
			{ T_SubAgentInstance,	L"子智能体实例" },
			{ T_TaskItem,			L"子智能体任务项" },
			{ T_MailboxBox,			L"子智能体信箱" },
			{ T_AgentState,			L"子智能体状态" },
		};
		for (const auto& T : kTypes) {
			Element Obj;
			if (!WriteTypeObject(LibFolder, T.Code, T.Name, Obj)) {
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				for (auto& O : MergedObjs) ReleaseIntentionalityObjectFunction(EmptyElement, O);
				std::cout << "SubAgent: type object " << T.Code << " failed\n";
				return false;
			}
			MergedSIs.push_back(ISIOffset + T.Code);
			MergedObjs.push_back(Obj);
		}

		// ===== 领域概念条目（本库自己的语义，与概念库 C_SubAgentBind 呼应）=====
		const struct {
			unsigned int Code; unsigned int Type; const wchar_t* Name; const wchar_t* Note;
		} kConcepts[] = {
			{ 16, T_SubAgentInstance, L"子智能体登记项",
			  L"身份（名与编号）+ 载体（子零轮询机句柄）+ 能力位（残缺在哪）。"
			  L"子智能体无自主启停权，启停一律转调运行库。" },
			{ 17, T_MailboxBox, L"进程内信箱",
			  L"M1 模式：任务项按投递顺序入队，装载荷字节副本而非 Element。"
			  L"存字节彻底断开所有权，规避浅绑定别名导致的二次释放。" },
			{ 18, T_TaskItem, L"任务项所有权",
			  L"投递即移交：载荷随任务项进入信箱，调用方不再持有。"
			  L"收取时复制出一份新缓冲交回调用方（视图由 Element 生命周期自管）。" },
			{ 19, T_TaskItem, L"一次性消费",
			  L"取走后即从队列摘除。未完成任务只报状态不摘除，避免「取两次得两份」。" },
			{ 20, T_AgentState, L"智能体状态",
			  L"0 空闲（已注册未启动）/ 1 忙碌（子机线程在跑）/ 2 已停止 / 3 出错。" },
		};
		for (const auto& C : kConcepts) {
			Element Obj;
			if (!WriteConcept(LibFolder, C.Code, C.Type, C.Name, C.Note, Obj)) {
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				for (auto& O : MergedObjs) ReleaseIntentionalityObjectFunction(EmptyElement, O);
				std::cout << "SubAgent: concept " << C.Code << " failed\n";
				return false;
			}
			MergedSIs.push_back(ISIOffset + C.Code);
			MergedObjs.push_back(Obj);
		}
		std::cout << "SubAgent: 4 type objects + "
			<< (sizeof(kConcepts) / sizeof(kConcepts[0])) << " concept entries written\n";

		// 依赖：自举 + 概念库 + 运行库（子智能体的载体是运行库的子机）。
		std::string Why;
		bool Reg = FinishRegistration(kLayout, LibFolder, KernelFolder, EntrySI,
			L"子智能体知识库",
			"..\\..\\x64\\Debug\\SubAgent_Base.dll",
			{ 65595, 66191, 66192 }, MergedSIs, MergedObjs, Why);
		for (auto& O : MergedObjs) ReleaseIntentionalityObjectFunction(EmptyElement, O);
		if (!Reg) {
			std::cout << "SubAgent: registration failed: " << Why << "\n";
			return false;
		}
		std::cout << "SubAgent: merged.txt (" << MergedSIs.size()
			<< " records), entry " << EntrySI << " -> "
			<< (Why.empty() ? "appended" : Why) << "\n";
		return true;
	}

	Map SubAgentGenerateKRSData(&NullElementSet, &NullElementSet,
		SubAgentGenerateKRSDataFunction);
}