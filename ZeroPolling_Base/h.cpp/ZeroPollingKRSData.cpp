#include"ZeroPolling.h"
#include"KRSGen_Shared/h.cpp/KrsGenSupport.h"

#include"E_S_M/h.cpp/All_E_S_M.h"

#include<Windows.h>
#include<iostream>
#include<string>
#include<vector>

namespace Q_A {
	namespace {
		using namespace ZeroPollingIntentionalitySuperIndex;
		using namespace KrsGen;

		const SixObjectLayout kLayout = {
			ISIOffset,
			ISIMI, One_SuperIndex, CannedData, SIIDI, ShowStream, BaseInformation,
			MapTable, E_Belong_S, CoreKRSMapTable, CoreKRSBaseInformation,
			ObjectBegin, ObjectEnd
		};

		// 类型对象：只含 ShowStream（类型对象只需名字，不承载数据）。
		bool WriteTypeObject(const std::string& LibFolder, unsigned int Code,
			const wchar_t* Name, Element& Out)
		{
			NewIntentionalityObjectFunction(EmptyElement, Out);
			Element Stream;
			MakeGBKStream(Name, Stream);
			ObjectAddPairUInt(Out, ISIOffset + ShowStream, Stream);
			return WriteObjectFile(LibFolder + std::to_string(ISIOffset + Code) + ".txt", Out);
		}

		// 概念条目：{E_Belong_S→类型, ShowStream→名, Q_ConceptOrder→序号,
		//            Q_Note→说明, [Q_PhaseCode/Q_StateCode/Q_SlotIndex], Q_IsReadOnly}
		struct ConceptSpec {
			unsigned int Code;
			unsigned int TypeCode;
			const wchar_t* Name;
			unsigned int Order;
			const wchar_t* Note;
			unsigned int PhaseCode;		// UINT_MAX = 不写
			unsigned int StateCode;		// UINT_MAX = 不写
			unsigned int SlotIndex;		// UINT_MAX = 不写
		};

		// 相位码对齐 PDZRecursionStateCode（概念条目里显式记下来，
		// 脚本据此不必硬编码 KRS_PollingDrivenZero.h 的常量）。
		// 槽序对齐 KRSPollingDrivenZero_Struct。
		const ConceptSpec kConcepts[] = {
			{ C_MainLoop, T_ZeroPolling, L"主循环", 0,
			  L"零轮询机以 while(1) 反复执行递归四相位；每轮前置 guard 检查递归状态、"
			  L"退出闩与图是否已排空。这是机件图的驱动循环，业务图的推进由宿主或步进泵单独驱动。",
			  UINT_MAX, UINT_MAX, UINT_MAX },
			{ C_PhaseRecursionReplace, T_Phase, L"递归替换相位", 1,
			  L"扫描递归图的 Pending 链，按五条机件映射（替换/回收PD/分配PD/后推/回收）展开机件节点。",
			  1 /*PDZ_Recursion*/, UINT_MAX, UINT_MAX },
			{ C_PhaseRecursionActive, T_Phase, L"递归执行相位", 2,
			  L"执行机件图中已展开的可执行节点（机件图的派单与内联执行）。",
			  UINT_MAX, UINT_MAX, UINT_MAX },
			{ C_PhaseRecursionPushBack, T_Phase, L"递归后推相位", 3,
			  L"把本轮处理完的节点链向后推动，为下一轮替换准备可见状态。",
			  UINT_MAX, UINT_MAX, UINT_MAX },
			{ C_PhaseRecursionRecycle, T_Phase, L"递归回收相位", 4,
			  L"回收机件节点；三链（Processed/Untractable/Tractable）排空即置递归状态为 PDZ_End。"
			  L"注意 PDZ_End 只是回收排空，不是终止态。",
			  UINT_MAX, 7 /*PDZ_End*/, UINT_MAX },
			{ C_PhaseBusinessReplace, T_Phase, L"业务替换相位", 5,
			  L"把解决方案管理中的解替换进业务问答流图（子图替换 + 边界拼接）。"
			  L"主循环不执行本相位，须由宿主或步进泵调用。",
			  UINT_MAX, UINT_MAX, UINT_MAX },
			{ C_PDAllot, T_PollingDriven, L"轮询机分配", 6,
			  L"为业务图中可执行节点分配轮询机：占用节点、打包信息、申请线程并行执行。",
			  UINT_MAX, UINT_MAX, UINT_MAX },
			{ C_PDRecycle, T_PollingDriven, L"轮询机回收", 7,
			  L"检测线程完成态，回写节点状态，归还轮询机并释放中间变量。",
			  UINT_MAX, UINT_MAX, UINT_MAX },
			{ C_ExitLatch, T_ZeroPolling, L"退出闩", 8,
			  L"KRSPDZ_Exit 是唯一的硬停止信号。PDZ_End 不检查 Pending，"
			  L"只持有路由匹配 Pending 的图同样会 End——故停止子机必须置退出闩，不能只等 End。",
			  UINT_MAX, UINT_MAX, 9 /*KRSPDZ_Exit*/ },
			{ C_RecursionState, T_State, L"递归状态", 9,
			  L"八态：0 递归 / 1 询问替换 / 2 替换 / 3 回收PD / 4 新PD / 5 后推 / 6 回收映射 / 7 结束。",
			  UINT_MAX, UINT_MAX, UINT_MAX },
			{ C_ThreadActive, T_Thread, L"线程启用", 10,
			  L"把打包好的方法委托给新线程执行；线程生命周期必须落在轮询机生命周期内。",
			  UINT_MAX, UINT_MAX, UINT_MAX },
			{ C_ThreadTest, T_Thread, L"线程检测", 11,
			  L"零轮询机轮询时用它监听线程完成态，命中则触发收尾。",
			  UINT_MAX, UINT_MAX, UINT_MAX },
			{ C_ThreadRelease, T_Thread, L"线程结束", 12,
			  L"回收线程并释放检测方法创建的中间变量——线程自动销毁不等于中间变量已释放。",
			  UINT_MAX, UINT_MAX, UINT_MAX },
			{ C_MapInherit, T_EES, L"映射继承", 13,
			  L"三级检索：静态库映射、通用映射、私有映射。轮询机不自己持有，一律从零轮询机继承。",
			  UINT_MAX, UINT_MAX, UINT_MAX },
			{ C_NodeRefSuffice, T_QuestionMap, L"节点引用充分性", 14,
			  L"轮询机不需要问答流图全图，只需单个节点引用——ESM 架构承诺经引用可获得问题全部信息。",
			  UINT_MAX, UINT_MAX, UINT_MAX },
			{ C_SubAgentBind, T_SubAgent, L"子智能体依附律", 15,
			  L"子智能体是强依附的残缺智能体：严格说已建立多个智能体，其生命周期完全受主智能体管控，"
			  L"没有自主启停权。子零轮询机因此只响应主侧指令。",
			  UINT_MAX, UINT_MAX, UINT_MAX },
			{ C_MailboxPost, T_Mailbox, L"信箱投递", 16,
			  L"投递即入队，载荷所有权随任务项移交；每项携带任务号用于后续收取与去重。",
			  UINT_MAX, UINT_MAX, UINT_MAX },
			{ C_MailboxTake, T_Mailbox, L"信箱收取", 17,
			  L"按任务号出队，一次性语义：取走后即摘除，避免重复消费同一结果。",
			  UINT_MAX, UINT_MAX, UINT_MAX },
			{ C_PhaseIsolation, T_ZeroPolling, L"相位隔离", 18,
			  L"每个相位由 SEH 外壳包裹：相位内 AV 只终止本相位、不拖垮主循环，"
			  L"且外壳按进入时持锁深度补解递归锁（否则计数会变负、SRW 永占）。",
			  UINT_MAX, UINT_MAX, UINT_MAX },
			{ C_LockRescue, T_ZeroPolling, L"锁与救援", 19,
			  L"流图与解决方案管理器用递归锁；持锁线程死亡会留下孤儿锁，"
			  L"看护线程按「计数异常 / 持有者已死 / SRW 占用但归属缺失」三形态救援。",
			  UINT_MAX, UINT_MAX, UINT_MAX },
			{ C_MailboxModeInProc, T_Mailbox, L"信箱模式：进程内", 20,
			  L"M1 默认模式。进程内队列 + 互斥，任务项无序列化，最低延迟；不可跨进程。",
			  UINT_MAX, UINT_MAX, UINT_MAX },
			{ C_MailboxModeContext, T_Mailbox, L"信箱模式：语境项", 21,
			  L"M2 模式。子机语境内的私有项，投递=Put、收取=Get，便于子机脚本内部直接读取；"
			  L"须遵守占用签出协议，不并发安全。",
			  UINT_MAX, UINT_MAX, UINT_MAX },
			{ C_MailboxModeFile, T_Mailbox, L"信箱模式：文件", 22,
			  L"M3 模式。复用服务交换帧格式，可跨进程/跨机；代价是序列化与轮询延迟。",
			  UINT_MAX, UINT_MAX, UINT_MAX },
			{ C_TaskState, T_Mailbox, L"任务状态机", 23,
			  L"投递(0)→认领(1)→完成(2) 或 失败(3)；超时或注销转放弃(4)。",
			  UINT_MAX, UINT_MAX, UINT_MAX },
		};
	}

	bool ZeroPollingGenerateKRSDataFunction(Element& Domain, Element& Range)
	{
		(void)Domain;
		(void)Range;

		const std::string LibFolder = "..\\..\\KRS\\ZeroPolling_KRS\\";
		const std::string KernelFolder = "..\\..\\KRS\\KRS_Base\\";
		const std::string DictPath = KernelFolder + "65558.txt";

		bool SixOk = false;
		if (AlreadyGenerated(kLayout, LibFolder, DictPath, EntrySI, SixOk)) {
			std::cout << "ZeroPolling: already generated and registered; skipped.\n";
			return true;
		}

		if (GetFileAttributesA(LibFolder.c_str()) == INVALID_FILE_ATTRIBUTES) {
			if (!CreateDirectoryA(LibFolder.c_str(), nullptr)) {
				std::cout << "ZeroPolling: cannot create " << LibFolder << "\n";
				return false;
			}
		}

		std::vector<unsigned int> MergedSIs;
		std::vector<Element> MergedObjs;

		// 本库无 DLL：符号表写空表（项数 0），桥接侧幂等跳过。
		if (!BuildSixObjects(kLayout, LibFolder,
			L"零轮询机概念知识库管理者",
			L"零轮询机概念知识库第一存储页",
			L"零轮询机概念知识库包含信息",
			L"零轮询机概念知识库意向性管理者字典",
			L"零轮询机概念知识库基础信息",
			L"零轮询机概念知识库通用映射符号表",
			nullptr, 0, MergedSIs, MergedObjs)) {
			for (auto& O : MergedObjs) ReleaseIntentionalityObjectFunction(EmptyElement, O);
			std::cout << "ZeroPolling: six base objects failed\n";
			return false;
		}
		std::cout << "ZeroPolling: six base objects written to " << LibFolder << "\n";

		// ===== 类型对象 =====
		const struct { unsigned int Code; const wchar_t* Name; } kTypes[] = {
			{ T_ZeroPolling,		L"零轮询机" },
			{ T_PollingDriven,		L"轮询机" },
			{ T_Phase,				L"零轮询机相位" },
			{ T_State,				L"零轮询机状态" },
			{ T_Thread,				L"轮询机线程" },
			{ T_QuestionMap,		L"问答流图" },
			{ T_EES,				L"元素环境检索器" },
			{ T_SolutionManager,	L"解决方案管理" },
			{ T_SubAgent,			L"子智能体" },
			{ T_Mailbox,			L"信箱" },
		};
		for (const auto& T : kTypes) {
			Element Obj;
			if (!WriteTypeObject(LibFolder, T.Code, T.Name, Obj)) {
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				for (auto& O : MergedObjs) ReleaseIntentionalityObjectFunction(EmptyElement, O);
				std::cout << "ZeroPolling: type object " << T.Code << " failed\n";
				return false;
			}
			MergedSIs.push_back(ISIOffset + T.Code);
			MergedObjs.push_back(Obj);
		}
		std::cout << "ZeroPolling: " << (sizeof(kTypes) / sizeof(kTypes[0]))
			<< " type objects written\n";

		// ===== 概念条目 =====
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		for (const auto& C : kConcepts) {
			Element Obj;
			NewIntentionalityObjectFunction(EmptyElement, Obj);

			Element V;
			MakeSI(ISIOffset + C.TypeCode, V);
			ObjectAddPairUInt(Obj, ISIOffset + E_Belong_S, V);

			Element Name;
			MakeGBKStream(C.Name, Name);
			ObjectAddPairUInt(Obj, ISIOffset + ShowStream, Name);

			GetUIntElement(U) = C.Order;
			Element Ord;
			NewUIntElementFunction(EmptyElement, Ord);
			GetUIntElement(Ord) = C.Order;
			ObjectAddPairUInt(Obj, ISIOffset + Q_ConceptOrder, Ord);

			Element Note;
			MakeGBKStream(C.Note, Note);
			ObjectAddPairUInt(Obj, ISIOffset + Q_Note, Note);

			auto PutUInt = [&](unsigned int Quality, unsigned int Value) {
				Element E;
				NewUIntElementFunction(EmptyElement, E);
				GetUIntElement(E) = Value;
				ObjectAddPairUInt(Obj, ISIOffset + Quality, E);
			};
			if (C.PhaseCode != UINT_MAX) PutUInt(Q_PhaseCode, C.PhaseCode);
			if (C.StateCode != UINT_MAX) PutUInt(Q_StateCode, C.StateCode);
			if (C.SlotIndex != UINT_MAX) PutUInt(Q_SlotIndex, C.SlotIndex);

			// 只读标记：概念条目一律只读（4 字节 Bool，与 DomainBool 校验一致）。
			{
				Element B;
				NewBoolElementFunction(EmptyElement, B);
				GetBoolElement(B) = true;
				ObjectAddPairUInt(Obj, ISIOffset + Q_IsReadOnly, B);
			}

			if (!WriteObjectFile(LibFolder + std::to_string(ISIOffset + C.Code) + ".txt", Obj)) {
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
				ReleaseElementFunction(EmptyElement, U);
				for (auto& O : MergedObjs) ReleaseIntentionalityObjectFunction(EmptyElement, O);
				std::cout << "ZeroPolling: concept " << C.Code << " failed\n";
				return false;
			}
			MergedSIs.push_back(ISIOffset + C.Code);
			MergedObjs.push_back(Obj);
		}
		ReleaseElementFunction(EmptyElement, U);
		std::cout << "ZeroPolling: " << (sizeof(kConcepts) / sizeof(kConcepts[0]))
			<< " concept entries written\n";

		// ===== 合并 + 登记 =====
		std::string Why;
		bool Reg = FinishRegistration(kLayout, LibFolder, KernelFolder, EntrySI,
			L"零轮询机概念知识库", std::string(),
			{ 65595 }, MergedSIs, MergedObjs, Why);
		for (auto& O : MergedObjs) ReleaseIntentionalityObjectFunction(EmptyElement, O);
		if (!Reg) {
			std::cout << "ZeroPolling: registration failed: " << Why << "\n";
			return false;
		}
		std::cout << "ZeroPolling: merged.txt (" << MergedSIs.size()
			<< " records), entry " << EntrySI << " -> "
			<< (Why.empty() ? "appended" : Why) << "\n";
		return true;
	}

	Map ZeroPollingGenerateKRSData(&NullElementSet, &NullElementSet,
		ZeroPollingGenerateKRSDataFunction);

	namespace Code_Test {
		// 自检：六基础对象 + 类型对象 + 概念条目均落盘且槽数符合预期。
		bool ZeroPollingKRSDataTestFunction(Element& Domain, Element& Range)
		{
			(void)Domain;
			const std::string LibFolder = "..\\..\\KRS\\ZeroPolling_KRS\\";
			int Fail = 0;

			auto CheckFile = [&](unsigned int Code, unsigned int MinPairs, const char* What) {
				Element Obj;
				if (!ReadObjectFile(LibFolder + std::to_string(ISIOffset + Code) + ".txt", Obj)) {
					std::cout << "FAIL  missing " << What << " (" << (ISIOffset + Code) << ")\n";
					Fail++;
					return;
				}
				unsigned int N = GetEleOrderSize(GetEleOrder(Obj, 0));
				if (N < MinPairs) {
					std::cout << "FAIL  " << What << " pairs=" << N
						<< " expect>=" << MinPairs << "\n";
					Fail++;
				}
				else {
					std::cout << "PASS  " << What << " pairs=" << N << "\n";
				}
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			};

			CheckFile(ISIMI, 2, "ISIMI");
			CheckFile(One_SuperIndex, 2, "One_SuperIndex");
			CheckFile(CannedData, 1, "CannedData");
			CheckFile(SIIDI, 2, "SIIDI");
			CheckFile(BaseInformation, 3, "BaseInformation");
			CheckFile(MapTable, 2, "MapTable");
			CheckFile(T_ZeroPolling, 1, "type ZeroPolling");
			CheckFile(T_Mailbox, 1, "type Mailbox");
			CheckFile(C_MainLoop, 5, "concept MainLoop");
			CheckFile(C_TaskState, 5, "concept TaskState");

			// 概念条目数应覆盖 16..39 连续区间。
			for (unsigned int Code = C_MainLoop; Code <= C_TaskState; Code++) {
				Element Obj;
				if (!ReadObjectFile(LibFolder + std::to_string(ISIOffset + Code) + ".txt", Obj)) {
					std::cout << "FAIL  concept gap at " << (ISIOffset + Code) << "\n";
					Fail++;
					continue;
				}
				ReleaseIntentionalityObjectFunction(EmptyElement, Obj);
			}

			// 合并单文件存在。
			if (GetFileAttributesA((LibFolder + "merged.txt").c_str()) == INVALID_FILE_ATTRIBUTES) {
				std::cout << "FAIL  merged.txt missing\n";
				Fail++;
			}
			else {
				std::cout << "PASS  merged.txt present\n";
			}

			if (Fail == 0) {
				std::cout << "ZeroPollingKRSDataTest: PASS\n";
				NewBoolElementFunction(EmptyElement, Range);
				GetBoolElement(Range) = true;
			}
			else {
				std::cout << "ZeroPollingKRSDataTest: FAIL (" << Fail << ")\n";
				NewBoolElementFunction(EmptyElement, Range);
				GetBoolElement(Range) = false;
			}
			return Fail == 0;
		}

		Map ZeroPollingKRSDataTest(&NullElementSet, &NullElementSet,
			ZeroPollingKRSDataTestFunction);
	}
}