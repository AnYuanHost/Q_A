#include"SubAgent.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"I_O/h.cpp/All_I_O.h"
#include"MapSearcher/h.cpp/All_MapSearcher.h"
#include"Fast_CMD/h.cpp/All_Fast_CMD.h"

#include<Windows.h>
#include<deque>
#include<map>
#include<memory>
#include<mutex>
#include<string>
#include<vector>

namespace Q_A {
	using namespace SubAgentIntentionalitySuperIndex;

	namespace {
		// ===== 任务项与信箱 =====
		// 通信模式 M1：进程内队列 + 互斥。载荷按**字节**持有（不存 Element），
		// 因为 Element 的 |= 是浅绑定、副本与源共享缓冲；存字节就彻底断开
		// 所有权关系，杜绝「取结果时二次释放」这类问题。
		struct TaskItem {
			unsigned int TaskId = 0;
			std::string Kind;
			std::string Payload;
			unsigned int State = TaskState::Posted;
		};

		struct AgentEntry {
			unsigned int AgentId = 0;
			std::string Name;
			unsigned int SubZpdHandle = 0;
			unsigned int Capability = 0;
			unsigned int State = AgentState::Idle;
			std::deque<TaskItem> Inbox;			// 未取走的任务（Posted/Claimed/Done/Failed）
			unsigned int DoneCount = 0;
			unsigned int PostedCount = 0;
		};

		std::mutex& TableMutex()
		{
			static std::mutex M;
			return M;
		}

		std::map<unsigned int, std::unique_ptr<AgentEntry>>& Table()
		{
			static std::map<unsigned int, std::unique_ptr<AgentEntry>> T;
			return T;
		}

		unsigned int NextAgentId()
		{
			static unsigned int H = 1;
			return H++;
		}

		unsigned int NextTaskId()
		{
			static unsigned int H = 1;
			return H++;
		}

		AgentEntry* FindLocked(unsigned int AgentId)
		{
			auto It = Table().find(AgentId);
			return It == Table().end() ? nullptr : It->second.get();
		}

		// ===== 跨库调用：一律经 UMS 按名解析 =====
		// 设计约定（设计方案 §2.4）：跨库原语不直接取函数指针，只有三条
		// 依赖边、没有符号耦合。此处的代价是「ZeroPollingRun 库未挂载时
		// Start/Stop 不可用」——这正是我们想要的降级语义：子智能体可以
		// 注册并通信，但无法驱动子机，且错误可见（不静默）。
		// 宿主 UMS 三槽视图（只共享，不释放）。
		// `UniversalMapSearcherElement` 是普通全局变量，**每个 DLL 各一份副本**；
		// 本库那份恒空，直接用它查表必然找不到任何映射 —— 表现是
		// SubAgentStart/Stop 永远失败而注册、投递全都正常（极易误判为运行库坏了）。
		Element& HostUMS()
		{
			static Element U;
			return U;
		}

		bool UMSReady()
		{
			Element& U = HostUMS();
			// UniversalMapSearcherOrder 是 **2 槽**（Order=0 / Parameter=1），
			// 别和 3 槽的 UniversalMapSearcher 混。
			// 槽 0 存的是序本身（可能是空序），
			// 不能拿它的 KeySpace 当“已挂载”判据。
			return U.KeySpace != nullptr && U.Size == 2 * sizeof(Element);
		}

		bool CallUMSByName(const char* Name, Element& Dom, Element& Out)
		{
			if (!UMSReady()) return false;
			Element NameC;
			{
				Element U;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = (unsigned int)strlen(Name) + 1;
				ResizeElementFunction(U, NameC);
				memcpy_s(NameC.KeySpace, NameC.Size, Name, NameC.Size);
				ReleaseElementFunction(EmptyElement, U);
			}
			Element U, Pair;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = 2;
			UIntNewElementOrderFunction(U, Pair);
			ReleaseElementFunction(EmptyElement, U);
			GetEleOrder(Pair, 0) |= NameC;
			GetEleOrder(Pair, 1) |= HostUMS();

			Element Sel;
			ZeroElementFunction(EmptyElement, Sel);
			bool Ok = false;
			try {
				SelectUniversalMapSearcherOrderFunction(Pair, Sel);
				if (Sel.KeySpace != nullptr) {
					Map& M = *(Map*)Sel.KeySpace;
					Ok = M.MapActive != nullptr && M.MapActive(Dom, Out);
				}
			}
			catch (...) {
				Ok = false;
			}
			ZeroElementFunction(EmptyElement, Sel);
			ReleaseElementFunction(EmptyElement, Pair);
			ReleaseElementFunction(EmptyElement, NameC);
			return Ok;
		}

		bool CallSubZpdStart(unsigned int Handle)
		{
			Element Dom, Out;
			{
				Element U;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = 1;
				UIntNewElementOrderFunction(U, Dom);
				ReleaseElementFunction(EmptyElement, U);
			}
			{
				Element H;
				NewUIntElementFunction(EmptyElement, H);
				GetUIntElement(H) = Handle;
				GetEleOrder(Dom, 0) &= H;
			}
			ZeroElementFunction(EmptyElement, Out);
			bool Ok = CallUMSByName("SubZpdStart", Dom, Out);
			bool Result = Ok && Out.KeySpace != nullptr && Out.Size > 0 &&
				GetBoolElement(Out);
			if (Out.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Out);
			ReleaseElementFunction(EmptyElement, Dom);
			return Result;
		}

		bool CallSubZpdStop(unsigned int Handle)
		{
			Element Dom, Out;
			{
				Element U;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = 1;
				UIntNewElementOrderFunction(U, Dom);
				ReleaseElementFunction(EmptyElement, U);
			}
			{
				Element H;
				NewUIntElementFunction(EmptyElement, H);
				GetUIntElement(H) = Handle;
				GetEleOrder(Dom, 0) &= H;
			}
			ZeroElementFunction(EmptyElement, Out);
			bool Ok = CallUMSByName("SubZpdStop", Dom, Out);
			bool Result = Ok && Out.KeySpace != nullptr && Out.Size > 0 &&
				GetBoolElement(Out);
			if (Out.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Out);
			ReleaseElementFunction(EmptyElement, Dom);
			return Result;
		}

		bool CallSubZpdRunning(unsigned int Handle)
		{
			Element Dom, Out;
			{
				Element U;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = 1;
				UIntNewElementOrderFunction(U, Dom);
				ReleaseElementFunction(EmptyElement, U);
			}
			{
				Element H;
				NewUIntElementFunction(EmptyElement, H);
				GetUIntElement(H) = Handle;
				GetEleOrder(Dom, 0) &= H;
			}
			ZeroElementFunction(EmptyElement, Out);
			bool Result = false;
			if (CallUMSByName("SubZpdStatus", Dom, Out) &&
				Out.KeySpace != nullptr &&
				GetEleOrderSize(Out) >= 2) {
				Element& R = GetEleOrder(Out, 1);
				if (R.KeySpace != nullptr && R.Size > 0) Result = GetBoolElement(R);
			}
			if (Out.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Out);
			ReleaseElementFunction(EmptyElement, Dom);
			return Result;
		}

		// ===== 域取值小助手 =====
		unsigned int DomainUInt(Element& Domain, unsigned int Idx)
		{
			if (GetEleOrderSize(Domain) <= Idx) return 0;
			Element& E = GetEleOrder(Domain, Idx);
			if (E.KeySpace == nullptr || E.Size != sizeof(unsigned int)) return 0;
			try { return GetUIntElement(E); }
			catch (...) { return 0; }
		}

		// 取域内字节串。
		// IsPayload=true 按原样长度保留（载荷可能含 NUL）；否则按名流/键流
		// 处理（去掉 NUL 结尾）。**不能用下标判定**：Post 的键在 1、载荷在 2，
		// 而 Broadcast 的键在 0、载荷在 1 —— 下标 1 在两者中含意相反。
		std::string DomainBytes(Element& Domain, unsigned int Idx, bool IsPayload)
		{
			if (GetEleOrderSize(Domain) <= Idx) return std::string();
			Element& E = GetEleOrder(Domain, Idx);
			if (E.KeySpace == nullptr || E.Size == 0) return std::string();
			if (IsPayload) return std::string(E.KeySpace, E.Size);
			return std::string(E.KeySpace, E.Size > 0 ? E.Size - 1 : 0);
		}
	}

	bool SubAgentVersionFunction(Element& Domain, Element& Range)
	{
		(void)Domain;
		const char* Ver = "subagent/1.0";
		unsigned int Len = (unsigned int)strlen(Ver) + 1;
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = Len;
		ResizeElementFunction(U, Range);
		memcpy_s(Range.KeySpace, Range.Size, Ver, Len);
		ReleaseElementFunction(EmptyElement, U);
		return true;
	}

	// ===== 注册 =====
	bool SubAgentAttachHostFunction(Element& Domain, Element& Range)
	{
		NewBoolElementFunction(EmptyElement, Range);
		GetBoolElement(Range) = false;

		if (GetEleOrderSize(Domain) < 1) return true;
		Element& Src = GetEleOrder(Domain, 0);
		// UniversalMapSearcherOrder 两槽：Order / Parameter。
		if (Src.KeySpace == nullptr || Src.Size != 2 * sizeof(Element)) return true;

		// 本 DLL 自己的静态表也要先初始化：与运行库同理，
		// ESMLib 名序、递归超索引等是普通全局变量，每个 DLL 各一份副本，
		// 本库那份从加载起就是空的。
		try {
			InitializeStaticEnvironmentElementFunction(EmptyElement, EmptyElement);
		}
		catch (...) {
			return true;
		}

		HostUMS().Size = Src.Size;
		HostUMS().KeySpace = Src.KeySpace;
		GetBoolElement(Range) = true;
		return true;
	}

	bool SubAgentRegisterFunction(Element& Domain, Element& Range)
	{
		std::lock_guard<std::mutex> G(TableMutex());
		NewUIntElementFunction(EmptyElement, Range);
		GetUIntElement(Range) = 0;

		if (GetEleOrderSize(Domain) < 2) return true;
		unsigned int Handle = DomainUInt(Domain, SubAgentRegister_Domain::SAR_Handle);
		if (Handle == 0) return true;

		auto E = std::make_unique<AgentEntry>();
		E->Name = DomainBytes(Domain, SubAgentRegister_Domain::SAR_Name, false);
		E->SubZpdHandle = Handle;
		E->Capability = DomainUInt(Domain, SubAgentRegister_Domain::SAR_Capability);
		E->State = AgentState::Idle;
		E->AgentId = NextAgentId();

		unsigned int Id = E->AgentId;
		Table()[Id] = std::move(E);
		GetUIntElement(Range) = Id;
		return true;
	}

	// ===== 注销 =====
	// 未取走的任务全部转 Abandoned 后丢弃；承载子机不在此停止
	// （子机属运行库，生命周期由调用方显式 Stop/Destroy）。
	bool SubAgentUnregisterFunction(Element& Domain, Element& Range)
	{
		NewBoolElementFunction(EmptyElement, Range);
		GetBoolElement(Range) = false;

		unsigned int Id = DomainUInt(Domain, 0);
		std::lock_guard<std::mutex> G(TableMutex());
		auto It = Table().find(Id);
		if (It == Table().end()) return true;

		// 先停子机再摘表：子机线程若还在跑，摘掉登记只丢了引用，
		// 线程仍在读图——那会变成失控的孤儿线程。
		unsigned int Handle = It->second->SubZpdHandle;
		if (CallSubZpdRunning(Handle)) {
			CallSubZpdStop(Handle);
		}

		Table().erase(It);
		GetBoolElement(Range) = true;
		return true;
	}

	// ===== 启动 / 停止（转调运行库）=====
	bool SubAgentStartFunction(Element& Domain, Element& Range)
	{
		NewBoolElementFunction(EmptyElement, Range);
		GetBoolElement(Range) = false;

		unsigned int Id = DomainUInt(Domain, 0);
		std::lock_guard<std::mutex> G(TableMutex());
		AgentEntry* E = FindLocked(Id);
		if (E == nullptr) return true;

		bool Ok = CallSubZpdStart(E->SubZpdHandle);
		E->State = Ok ? AgentState::Busy : AgentState::Error;
		GetBoolElement(Range) = Ok;
		return true;
	}

	bool SubAgentStopFunction(Element& Domain, Element& Range)
	{
		NewBoolElementFunction(EmptyElement, Range);
		GetBoolElement(Range) = false;

		unsigned int Id = DomainUInt(Domain, 0);
		std::lock_guard<std::mutex> G(TableMutex());
		AgentEntry* E = FindLocked(Id);
		if (E == nullptr) return true;

		bool Ok = CallSubZpdStop(E->SubZpdHandle);
		E->State = AgentState::Stopped;
		GetBoolElement(Range) = Ok;
		return true;
	}

	// ===== 投递 =====
	bool SubAgentPostFunction(Element& Domain, Element& Range)
	{
		NewUIntElementFunction(EmptyElement, Range);
		GetUIntElement(Range) = 0;

		unsigned int Id = DomainUInt(Domain, SubAgentPost_Domain::SAP_AgentId);
		std::lock_guard<std::mutex> G(TableMutex());
		AgentEntry* E = FindLocked(Id);
		if (E == nullptr) return true;

		TaskItem Item;
		Item.TaskId = NextTaskId();
		Item.Kind = DomainBytes(Domain, SubAgentPost_Domain::SAP_Kind, false);
		Item.Payload = DomainBytes(Domain, SubAgentPost_Domain::SAP_Payload, true);
		Item.State = TaskState::Posted;

		unsigned int Tid = Item.TaskId;
		E->Inbox.push_back(std::move(Item));
		E->PostedCount++;
		GetUIntElement(Range) = Tid;
		return true;
	}

	// ===== 取结果 =====
	// 一次性语义：命中后**从队列摘除**。避免「取两次得两份」的重复消费。
	// 未取走的任务不会被误删，只是继续留在 Inbox 里。
	bool SubAgentTakeFunction(Element& Domain, Element& Range)
	{
		unsigned int Id = DomainUInt(Domain, SubAgentTake_Domain::SAT_AgentId);
		unsigned int Tid = DomainUInt(Domain, SubAgentTake_Domain::SAT_TaskId);

		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = SubAgentTake_Order::SATA_OrderNumber;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);

		auto PutUInt = [&](unsigned int Idx, unsigned int V) {
			Element N;
			NewUIntElementFunction(EmptyElement, N);
			GetUIntElement(N) = V;
			GetEleOrder(Range, Idx) &= N;
		};
		auto PutBytes = [&](unsigned int Idx, const std::string& B) {
			Element N;
			unsigned int Len = (unsigned int)B.size();
			Element T;
			NewUIntElementFunction(EmptyElement, T);
			GetUIntElement(T) = Len;
			ResizeElementFunction(T, N);
			ReleaseElementFunction(EmptyElement, T);
			if (Len != 0) memcpy_s(N.KeySpace, N.Size, B.data(), Len);
			GetEleOrder(Range, Idx) &= N;
		};

		std::lock_guard<std::mutex> G(TableMutex());
		AgentEntry* E = FindLocked(Id);
		if (E == nullptr) {
			PutUInt(SubAgentTake_Order::SATA_State, TaskState::Abandoned);
			PutBytes(SubAgentTake_Order::SATA_Payload, std::string());
			PutBytes(SubAgentTake_Order::SATA_Kind, std::string());
			return true;
		}

		for (auto It = E->Inbox.begin(); It != E->Inbox.end(); ++It) {
			if (It->TaskId != Tid) continue;
			unsigned int State = It->State;
			if (State == TaskState::Done || State == TaskState::Failed ||
				State == TaskState::Abandoned) {
				PutUInt(SubAgentTake_Order::SATA_State, State);
				PutBytes(SubAgentTake_Order::SATA_Payload, It->Payload);
				PutBytes(SubAgentTake_Order::SATA_Kind, It->Kind);
				E->Inbox.erase(It);
			}
			else {
				// 未完成：只报状态，不摘除，载荷留空（不是错误）。
				PutUInt(SubAgentTake_Order::SATA_State, State);
				PutBytes(SubAgentTake_Order::SATA_Payload, std::string());
				PutBytes(SubAgentTake_Order::SATA_Kind, It->Kind);
			}
			return true;
		}

		// 未知任务号 = 已取走或从未投递。
		PutUInt(SubAgentTake_Order::SATA_State, TaskState::Abandoned);
		PutBytes(SubAgentTake_Order::SATA_Payload, std::string());
		PutBytes(SubAgentTake_Order::SATA_Kind, std::string());
		return true;
	}

	// ===== 心跳 =====
	bool SubAgentHeartbeatFunction(Element& Domain, Element& Range)
	{
		unsigned int Id = DomainUInt(Domain, 0);

		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = SubAgentHeartbeat_Order::SAHB_OrderNumber;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);

		auto PutUInt = [&](unsigned int Idx, unsigned int V) {
			Element N;
			NewUIntElementFunction(EmptyElement, N);
			GetUIntElement(N) = V;
			GetEleOrder(Range, Idx) &= N;
		};
		auto PutBool = [&](unsigned int Idx, bool V) {
			Element N;
			NewBoolElementFunction(EmptyElement, N);
			GetBoolElement(N) = V;
			GetEleOrder(Range, Idx) &= N;
		};

		std::lock_guard<std::mutex> G(TableMutex());
		AgentEntry* E = FindLocked(Id);
		if (E == nullptr) {
			PutUInt(SubAgentHeartbeat_Order::SAHB_State, AgentState::Error);
			PutUInt(SubAgentHeartbeat_Order::SAHB_Queued, 0);
			PutUInt(SubAgentHeartbeat_Order::SAHB_Done, 0);
			PutBool(SubAgentHeartbeat_Order::SAHB_SubZpdRunning, false);
			return true;
		}

		PutUInt(SubAgentHeartbeat_Order::SAHB_State, E->State);
		PutUInt(SubAgentHeartbeat_Order::SAHB_Queued, (unsigned int)E->Inbox.size());
		PutUInt(SubAgentHeartbeat_Order::SAHB_Done, E->DoneCount);
		PutBool(SubAgentHeartbeat_Order::SAHB_SubZpdRunning,
			CallSubZpdRunning(E->SubZpdHandle));
		return true;
	}

	// ===== 全量列表 =====
	bool SubAgentListFunction(Element& Domain, Element& Range)
	{
		(void)Domain;
		std::lock_guard<std::mutex> G(TableMutex());

		std::vector<Element> Store;
		Store.reserve(Table().size());
		for (auto& KV : Table()) {
			AgentEntry* E = KV.second.get();
			Element Item;
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = SubAgentList_Order::SAL_OrderNumber;
			UIntNewElementOrderFunction(U, Item);
			ReleaseElementFunction(EmptyElement, U);

			auto PutUInt = [&](unsigned int Idx, unsigned int V) {
				Element N;
				NewUIntElementFunction(EmptyElement, N);
				GetUIntElement(N) = V;
				GetEleOrder(Item, Idx) &= N;
			};
			PutUInt(SubAgentList_Order::SAL_AgentId, E->AgentId);
			{
				Element N;
				unsigned int Len = (unsigned int)E->Name.size() + 1;
				Element T;
				NewUIntElementFunction(EmptyElement, T);
				GetUIntElement(T) = Len;
				ResizeElementFunction(T, N);
				ReleaseElementFunction(EmptyElement, T);
				memcpy_s(N.KeySpace, N.Size, E->Name.c_str(),
					E->Name.size());
				GetEleOrder(Item, SubAgentList_Order::SAL_Name) &= N;
			}
			PutUInt(SubAgentList_Order::SAL_State, E->State);
			PutUInt(SubAgentList_Order::SAL_Queued, (unsigned int)E->Inbox.size());
			PutUInt(SubAgentList_Order::SAL_Done, E->DoneCount);
			PutUInt(SubAgentList_Order::SAL_Capability, E->Capability);
			Store.push_back(std::move(Item));
		}

		Element U2;
		NewUIntElementFunction(EmptyElement, U2);
		GetUIntElement(U2) = (unsigned int)Store.size();
		UIntNewElementOrderFunction(U2, Range);
		ReleaseElementFunction(EmptyElement, U2);
		for (size_t I = 0; I < Store.size(); I++) {
			GetEleOrder(Range, (unsigned int)I) &= Store[I];
		}
		for (auto& S : Store) ReleaseElementFunction(EmptyElement, S);
		return true;
	}

	// ===== 广播 =====
	bool SubAgentBroadcastFunction(Element& Domain, Element& Range)
	{
		std::string Kind = GetEleOrderSize(Domain) > SubAgentBroadcast_Domain::SAB_Kind
			? DomainBytes(Domain, SubAgentBroadcast_Domain::SAB_Kind, false) : std::string();
		std::string Payload = GetEleOrderSize(Domain) > SubAgentBroadcast_Domain::SAB_Payload
			? DomainBytes(Domain, SubAgentBroadcast_Domain::SAB_Payload, true) : std::string();

		unsigned int Count = 0;
		{
			std::lock_guard<std::mutex> G(TableMutex());
			for (auto& KV : Table()) {
				AgentEntry* E = KV.second.get();
				// 只投给活动子智能体（Idle/Busy）；已停止/出错的跳过。
				if (E->State != AgentState::Idle && E->State != AgentState::Busy) continue;
				TaskItem Item;
				Item.TaskId = NextTaskId();
				Item.Kind = Kind;
				Item.Payload = Payload;
				Item.State = TaskState::Posted;
				E->Inbox.push_back(std::move(Item));
				E->PostedCount++;
				Count++;
			}
		}
		NewUIntElementFunction(EmptyElement, Range);
		GetUIntElement(Range) = Count;
		return true;
	}

	namespace Code_Test {
		// 自检覆盖：注册 → 投递 → 取结果（未完成/未知/一次性）→ 心跳
		// → 列表 → 广播 → 注销。
		// Start/Stop 需运行库已挂载并经 UMS 可解析；未挂载时它们必须
		// **明确失败**（State=Error、返回 false）而不是假装成功——本自检
		// 就验这条降级语义。全链路 Start/Stop 由 daemon 集成测试覆盖。
		bool SubAgentSelfTestFunction(Element& Domain, Element& Range)
		{
			(void)Domain;
			int Fail = 0;
			auto Check = [&](const char* Name, bool Cond) {
				printf("%s  %s\n", Cond ? "PASS" : "FAIL", Name);
				fflush(stdout);
				if (!Cond) Fail++;
			};

			auto MakeDom1 = [](unsigned int V, Element& Out) {
				Element U;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = 1;
				UIntNewElementOrderFunction(U, Out);
				ReleaseElementFunction(EmptyElement, U);
				Element N;
				NewUIntElementFunction(EmptyElement, N);
				GetUIntElement(N) = V;
				GetEleOrder(Out, 0) &= N;
			};
			auto MakeDom2 = [](unsigned int A, unsigned int B, Element& Out) {
				Element U;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = 2;
				UIntNewElementOrderFunction(U, Out);
				ReleaseElementFunction(EmptyElement, U);
				Element N;
				NewUIntElementFunction(EmptyElement, N);
				GetUIntElement(N) = A;
				GetEleOrder(Out, 0) &= N;
				NewUIntElementFunction(EmptyElement, N);
				GetUIntElement(N) = B;
				GetEleOrder(Out, 1) &= N;
			};

			// ---- Register ----
			unsigned int AgentId = 0;
			{
				Element D, R;
				Element U;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = 3;
				UIntNewElementOrderFunction(U, D);
				ReleaseElementFunction(EmptyElement, U);
				{
					Element N;
					NewUIntElementFunction(EmptyElement, U);
					GetUIntElement(U) = 8;
					ResizeElementFunction(U, N);
					memcpy_s(N.KeySpace, N.Size, "agent01", 7);
					ReleaseElementFunction(EmptyElement, U);
					GetEleOrder(D, 0) &= N;
				}
				{
					Element N;
					NewUIntElementFunction(EmptyElement, N);
					GetUIntElement(N) = 4242;	// 假句柄：本库只存不改
					GetEleOrder(D, 1) &= N;
				}
				{
					Element N;
					NewUIntElementFunction(EmptyElement, N);
					GetUIntElement(N) = 0x1;
					GetEleOrder(D, 2) &= N;
				}
				ZeroElementFunction(EmptyElement, R);
				SubAgentRegisterFunction(D, R);
				AgentId = R.KeySpace != nullptr && R.Size == sizeof(unsigned int)
					? GetUIntElement(R) : 0;
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
				ReleaseElementFunction(EmptyElement, D);
			}
			Check("Register returns agentId", AgentId != 0);

			// ---- Post ----
			unsigned int TaskId = 0;
			{
				Element D, R;
				Element U;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = 3;
				UIntNewElementOrderFunction(U, D);
				ReleaseElementFunction(EmptyElement, U);
				{
					Element N;
					NewUIntElementFunction(EmptyElement, N);
					GetUIntElement(N) = AgentId;
					GetEleOrder(D, 0) &= N;
				}
				{
					Element N;
					NewUIntElementFunction(EmptyElement, U);
					GetUIntElement(U) = 6;
					ResizeElementFunction(U, N);
					memcpy_s(N.KeySpace, N.Size, "echo\0\0", 6);
					ReleaseElementFunction(EmptyElement, U);
					GetEleOrder(D, 1) &= N;
				}
				{
					Element N;
					NewUIntElementFunction(EmptyElement, U);
					GetUIntElement(U) = 5;
					ResizeElementFunction(U, N);
					memcpy_s(N.KeySpace, N.Size, "ABCD\0", 5);
					ReleaseElementFunction(EmptyElement, U);
					GetEleOrder(D, 2) &= N;
				}
				ZeroElementFunction(EmptyElement, R);
				SubAgentPostFunction(D, R);
				TaskId = R.KeySpace != nullptr && R.Size == sizeof(unsigned int)
					? GetUIntElement(R) : 0;
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
				ReleaseElementFunction(EmptyElement, D);
			}
			Check("Post returns taskId", TaskId != 0);

			// ---- Take：未完成 → 只报状态、载荷为空 ----
			{
				Element D, R;
				MakeDom2(AgentId, TaskId, D);
				ZeroElementFunction(EmptyElement, R);
				SubAgentTakeFunction(D, R);
				bool Shape = R.KeySpace != nullptr &&
					GetEleOrderSize(R) == SubAgentTake_Order::SATA_OrderNumber;
				Check("Take returns 3 slots", Shape);
				if (Shape) {
					Element& S = GetEleOrder(R, SubAgentTake_Order::SATA_State);
					unsigned int St = S.KeySpace != nullptr ? GetUIntElement(S) : 99;
					Check("Take state is Posted", St == TaskState::Posted);
					Element& P = GetEleOrder(R, SubAgentTake_Order::SATA_Payload);
					Check("Take payload empty before done", P.Size == 0);
				}
				ReleaseElementFunction(EmptyElement, R);
				ReleaseElementFunction(EmptyElement, D);
			}

			// ---- Heartbeat ----
			{
				Element D, R;
				MakeDom1(AgentId, D);
				ZeroElementFunction(EmptyElement, R);
				SubAgentHeartbeatFunction(D, R);
				bool Shape = R.KeySpace != nullptr &&
					GetEleOrderSize(R) == SubAgentHeartbeat_Order::SAHB_OrderNumber;
				Check("Heartbeat returns 4 slots", Shape);
				if (Shape) {
					Element& Q = GetEleOrder(R, SubAgentHeartbeat_Order::SAHB_Queued);
					Check("Heartbeat queued == 1",
						Q.KeySpace != nullptr && GetUIntElement(Q) == 1);
				}
				ReleaseElementFunction(EmptyElement, R);
				ReleaseElementFunction(EmptyElement, D);
			}

			// ---- Start 降级语义（运行库未挂载时必须明确失败）----
			{
				Element D, R;
				MakeDom1(AgentId, D);
				ZeroElementFunction(EmptyElement, R);
				SubAgentStartFunction(D, R);
				bool Ok = R.KeySpace != nullptr && GetBoolElement(R);
				// 若运行库已挂载则可能成功；两种都合法，但绝不能崩。
				Check("Start returns without crash", R.KeySpace != nullptr);
				if (!Ok) {
					Element D2, R2;
					MakeDom1(AgentId, D2);
					ZeroElementFunction(EmptyElement, R2);
					SubAgentHeartbeatFunction(D2, R2);
					Element& S = GetEleOrder(R2, SubAgentHeartbeat_Order::SAHB_State);
					Check("Start failure marks Error",
						S.KeySpace != nullptr &&
						GetUIntElement(S) == AgentState::Error);
					ReleaseElementFunction(EmptyElement, R2);
					ReleaseElementFunction(EmptyElement, D2);
				}
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
				ReleaseElementFunction(EmptyElement, D);
			}

			// ---- List ----
			{
				Element D, R;
				Element U;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = 0;
				UIntNewElementOrderFunction(U, D);
				ReleaseElementFunction(EmptyElement, U);
				ZeroElementFunction(EmptyElement, R);
				SubAgentListFunction(D, R);
				Check("List has >= 1 agent", R.KeySpace != nullptr &&
					GetEleOrderSize(R) >= 1);
				// 能力位可读回：Register 时写的是 0x1，List 必须原值返回。
				// 此前 Capability 只存不读，等于写完就丢——「约定层限制」
				// 连观测手段都没有，就不可能靠约定约束任何事。
				unsigned int ReadBack = 0xFFFFFFFFu;
				if (R.KeySpace != nullptr && GetEleOrderSize(R) >= 1) {
					Element& Item = GetEleOrder(R, 0);
					if (Item.KeySpace != nullptr &&
						GetEleOrderSize(Item) > SubAgentList_Order::SAL_Capability) {
						Element& C = GetEleOrder(Item, SubAgentList_Order::SAL_Capability);
						if (C.KeySpace != nullptr && C.Size >= sizeof(unsigned int))
							ReadBack = GetUIntElement(C);
					}
				}
				Check("List reads back Capability", ReadBack == 0x1);
				ReleaseElementFunction(EmptyElement, R);
				ReleaseElementFunction(EmptyElement, D);
			}

			// ---- Broadcast ----
			{
				Element D, R;
				Element U;
				NewUIntElementFunction(EmptyElement, U);
				GetUIntElement(U) = 2;
				UIntNewElementOrderFunction(U, D);
				ReleaseElementFunction(EmptyElement, U);
				{
					Element N;
					NewUIntElementFunction(EmptyElement, U);
					GetUIntElement(U) = 6;
					ResizeElementFunction(U, N);
					memcpy_s(N.KeySpace, N.Size, "ping\0\0", 6);
					ReleaseElementFunction(EmptyElement, U);
					GetEleOrder(D, 0) &= N;
				}
				{
					Element N;
					NewUIntElementFunction(EmptyElement, U);
					GetUIntElement(U) = 2;
					ResizeElementFunction(U, N);
					memcpy_s(N.KeySpace, N.Size, "x\0", 2);
					ReleaseElementFunction(EmptyElement, U);
					GetEleOrder(D, 1) &= N;
				}
				ZeroElementFunction(EmptyElement, R);
				SubAgentBroadcastFunction(D, R);
				unsigned int N2 = R.KeySpace != nullptr &&
					R.Size == sizeof(unsigned int) ? GetUIntElement(R) : 0;
				// 该 agent 已因 Start 失败转 Error，广播应跳过它 → 0
				Check("Broadcast skips non-active agents", N2 == 0);
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
				ReleaseElementFunction(EmptyElement, D);
			}

			// ---- Unregister ----
			{
				Element D, R;
				MakeDom1(AgentId, D);
				ZeroElementFunction(EmptyElement, R);
				SubAgentUnregisterFunction(D, R);
				Check("Unregister", R.KeySpace != nullptr && GetBoolElement(R));
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
				ReleaseElementFunction(EmptyElement, D);

				Element D2, R2;
				MakeDom1(AgentId, D2);
				ZeroElementFunction(EmptyElement, R2);
				SubAgentUnregisterFunction(D2, R2);
				Check("Unregister unknown is false",
					R2.KeySpace != nullptr && !GetBoolElement(R2));
				if (R2.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R2);
				ReleaseElementFunction(EmptyElement, D2);
			}

			printf("SubAgentSelfTest: %s (%d fail)\n",
				Fail == 0 ? "PASS" : "FAIL", Fail);
			fflush(stdout);
			NewBoolElementFunction(EmptyElement, Range);
			GetBoolElement(Range) = (Fail == 0);
			return Fail == 0;
		}

		Map SubAgentSelfTest(&NullElementSet, &NullElementSet,
			SubAgentSelfTestFunction);
	}
}

extern "C" {
	__declspec(dllexport) Q_A::Map SubAgentVersion(
		&Q_A::NullElementSet, &Q_A::NullElementSet, Q_A::SubAgentVersionFunction);
	__declspec(dllexport) Q_A::Map SubAgentAttachHost(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::SubAgentAttachHostFunction);
	__declspec(dllexport) Q_A::Map SubAgentRegister(
		&Q_A::ElementOrderSet, &Q_A::UIntSet, Q_A::SubAgentRegisterFunction);
	__declspec(dllexport) Q_A::Map SubAgentUnregister(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::SubAgentUnregisterFunction);
	__declspec(dllexport) Q_A::Map SubAgentStart(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::SubAgentStartFunction);
	__declspec(dllexport) Q_A::Map SubAgentStop(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::SubAgentStopFunction);
	__declspec(dllexport) Q_A::Map SubAgentPost(
		&Q_A::ElementOrderSet, &Q_A::UIntSet, Q_A::SubAgentPostFunction);
	__declspec(dllexport) Q_A::Map SubAgentTake(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::SubAgentTakeFunction);
	__declspec(dllexport) Q_A::Map SubAgentHeartbeat(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::SubAgentHeartbeatFunction);
	__declspec(dllexport) Q_A::Map SubAgentList(
		&Q_A::NullElementSet, &Q_A::ElementOrderSet, Q_A::SubAgentListFunction);
	__declspec(dllexport) Q_A::Map SubAgentBroadcast(
		&Q_A::ElementOrderSet, &Q_A::UIntSet, Q_A::SubAgentBroadcastFunction);
}