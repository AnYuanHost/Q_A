// QaGuiDelegate —— 把界面构造交给内核脚本，「递交 + 泵」的宿主侧。
//
// 为什么需要这一层：
//   BuildPage/BuildDashboard/BuildKbasePage 等约 4000 行 C++ 在逐页搬进
//   .lan 方案。搬完之后 GUI 不该再自己建树，而应当「递交任务 + 泵」：
//   递交 = 把页面任务投进内核；泵 = 步进内核让方案展开。
//
// 为什么泵必须独立于渲染帧：
//   sandbox.step 实测 164ms（含文件交换往返）。若在渲染循环里同步泵，
//   帧率被钉死在 6 FPS。故泵放后台线程，主线程只读快照；
//   渲染用快照生成 DSL 交给 UiFrameFromSpec，与泵的节奏解耦。
//
// 为什么用 DSL 而不是直接渲染脚本里的 ImGui 调用：
//   脚本的 ImGuiInit/NewFrame/Destroy 跑在 daemon 进程内（每帧建一个真窗口），
//   QaGui 是另一个进程，拿不到那个窗口。所以脚本负责「算出这一屏该有什么」，
//   由 QaGui 在自己进程内画出来——这也是编辑器/服务分进程的既有边界。
#pragma once
#include "QaGuiSvc.h"
#include <Windows.h>
#include <string>
#include <vector>
#include <map>
#include <atomic>
#include <mutex>
#include <thread>
#include <cstdio>

namespace QaGuiDelegate {

	using QaGuiSvc::Node;
	using QaGuiSvc::Call;
	using QaGuiSvc::Result;

	// 字符串键带尾 NUL（StrPkgN 打包时 Size=len+1），
	// 直接比 Stream 会永远不相等。
	inline std::string KeyStr(const Node& N)
	{
		std::string S = N.Stream;
		while (!S.empty() && S.back() == 0) S.pop_back();
		return S;
	}

	// ===== Node 取值小工具（与 QaGuiSvc 的 Tag 约定一致）=====
	inline const std::string* Field(const Node& Obj, const char* Name)
	{
		for (const auto& K : Obj.Kids) {
			if (K.Tag != QaGuiSvc::TagOrder || K.Kids.size() < 2) continue;
			const Node& Key = K.Kids[0];
			if (Key.Tag != QaGuiSvc::TagStream) continue;
			if (KeyStr(Key) != Name) continue;
			return &K.Kids[1].Stream;
		}
		return nullptr;
	}

	inline const Node* FieldNode(const Node& Obj, const char* Name)
	{
		for (const auto& K : Obj.Kids) {
			if (K.Tag != QaGuiSvc::TagOrder || K.Kids.size() < 2) continue;
			const Node& Key = K.Kids[0];
			if (Key.Tag != QaGuiSvc::TagStream || KeyStr(Key) != Name) continue;
			return &K.Kids[1];
		}
		return nullptr;
	}

	inline unsigned int FieldUInt(const Node& Obj, const char* Name, unsigned int Def = 0)
	{
		for (const auto& K : Obj.Kids) {
			if (K.Tag != QaGuiSvc::TagOrder || K.Kids.size() < 2) continue;
			const Node& Key = K.Kids[0];
			if (Key.Tag != QaGuiSvc::TagStream || KeyStr(Key) != Name) continue;
			const Node& V = K.Kids[1];
			if (V.Tag == QaGuiSvc::TagUInt) return V.UInt;
			return Def;
		}
		return Def;
	}

	// ===== 链快照：泵线程写、渲染线程读的最小共享状态 =====
	struct NodeSnap {
		std::string Label;
		std::string State;
		unsigned int Inspire = 0;
		unsigned int Ante = 0;
	};

	struct ChainSnap {
		std::string Key;
		std::string State;
		std::vector<NodeSnap> Nodes;
	};

	struct Snapshot {
		unsigned int Round = 0;
		unsigned int Code = 0;
		bool Finished = false;
		bool Ok = false;			// 最近一次 step 是否成功
		std::string Err;
		unsigned int ElapsedMs = 0;
		std::vector<ChainSnap> Chains;

		unsigned int DoneNodes() const
		{
			unsigned int N = 0;
			for (const auto& C : Chains)
				for (const auto& X : C.Nodes)
					if (X.State == "done") N++;
			return N;
		}
		unsigned int AllNodes() const
		{
			unsigned int N = 0;
			for (const auto& C : Chains) N += (unsigned int)C.Nodes.size();
			return N;
		}
	};

	// 从 sandbox.step 的载荷解析出链快照。
	// 载荷结构：Order{code,step,finished,inflight,vars,solution,flow,qflow,allot}
	// qflow = Order{chains: Order[ Order{key,state,nodes: Order[label,state,inspire,ante,addr]} ]}
	inline bool ParseStep(const Node& Payload, Snapshot& Out)
	{
		Out.Code = FieldUInt(Payload, "code", 0);
		Out.Finished = FieldUInt(Payload, "finished", 0) != 0;
		const Node* Qf = FieldNode(Payload, "qflow");
		Out.Chains.clear();
		if (Qf == nullptr) return false;
		const Node* Chs = FieldNode(*Qf, "chains");
		if (Chs == nullptr || Chs->Tag != QaGuiSvc::TagOrder) return false;
		for (const auto& C : Chs->Kids) {
			if (C.Tag != QaGuiSvc::TagOrder) continue;
			ChainSnap Cs;
			if (const std::string* K = Field(C, "key")) Cs.Key = *K;
			if (Cs.Key.empty()) continue;
			if (const std::string* S = Field(C, "state")) Cs.State = *S;
			if (const Node* Ns = FieldNode(C, "nodes")) {
				if (Ns->Tag == QaGuiSvc::TagOrder) {
					for (const auto& N : Ns->Kids) {
						if (N.Tag != QaGuiSvc::TagOrder) continue;
						NodeSnap Sn;
						if (const std::string* L = Field(N, "label")) Sn.Label = *L;
						if (const std::string* S = Field(N, "state")) Sn.State = *S;
						Sn.Inspire = FieldUInt(N, "inspire", 0);
						// ante 是 UInt 数组：取首项即可表示「有无前驱」
						if (const Node* A = FieldNode(N, "ante")) {
							if (A->Tag == QaGuiSvc::TagOrder && !A->Kids.empty())
								Sn.Ante = A->Kids[0].UInt;
						}
						Cs.Nodes.push_back(Sn);
					}
				}
			}
			Out.Chains.push_back(Cs);
		}
		return true;
	}

	// ===== 泵：后台线程按节奏步进内核 =====
	class Pump {
	public:
		~Pump() { Stop(); }

		// Key：任务键（页面方案的方案名）。IntervalMs：两次 step 的最小间隔。
		bool Start(const std::string& ExchangeDir, const std::string& Key,
			unsigned int MaxRounds, unsigned int IntervalMs)
		{
			ExchangeDir_ = ExchangeDir;
			Key_ = Key;
			MaxRounds_ = MaxRounds;
			IntervalMs_ = IntervalMs;
			Stop_ = false;
			Running_ = true;
			Thread_ = std::thread([this] { Loop(); });
			return true;
		}

		void Stop()
		{
			Stop_ = true;
			if (Thread_.joinable()) Thread_.join();
			Running_ = false;
		}

		bool Running() const { return Running_; }

		Snapshot Get()
		{
			std::lock_guard<std::mutex> G(Mtx_);
			return Snap_;
		}

		// 递交任务：投递一份待展开的页面任务。
		// 返回 true 表示 daemon 接受了投递（不代表方案已展开）。
		// 参数显式传入：投递发生在 Start 之前，依赖成员会导致 dir/key 为空。
		bool Post(const std::string& ExchangeDir, const std::string& Key,
			bool& AlreadyPosted)
		{
			ExchangeDir_ = ExchangeDir;
			Key_ = Key;
			AlreadyPosted = false;
			std::vector<Node> P = {
				MkPair("name", QaGuiSvc::MkStr(Key)),
				MkPair("count", QaGuiSvc::MkUInt(1)),
			};
			unsigned long long T0D = GetTickCount64();
			Result R = Call(ExchangeDir, "sandbox.task.post", P);
			printf("[DELEG] post dir=%s key=%s spend=%llums\n", ExchangeDir.c_str(),
				Key.c_str(), (unsigned long long)(GetTickCount64() - T0D));
			if (!R.Ok) {
				printf("[DELEG] post failed: err=%s elapsed=%ums\n",
					R.Err.empty() ? "(none)" : R.Err.c_str(), R.ElapsedMs);
				fflush(stdout);
				std::lock_guard<std::mutex> G(Mtx_);
				Snap_.Ok = false;
				Snap_.Err = R.Err;
				return false;
			}
			printf("[DELEG] post ok elapsed=%ums\n", R.ElapsedMs);
			fflush(stdout);
			AlreadyPosted = true;
			return true;
		}

	private:
		static Node MkPair(const char* K, const Node& V)
		{
			Node O;
			O.Tag = QaGuiSvc::TagOrder;
			O.Kids.push_back(QaGuiSvc::MkStr(K));
			O.Kids.push_back(V);
			return O;
		}

		void Loop()
		{
			unsigned int Round = 0;
			while (!Stop_ && Round < MaxRounds_) {
				unsigned long long T0 = GetTickCount64();
				std::vector<Node> P;	// sandbox.step 无参数
				Result R = Call(ExchangeDir_, "sandbox.step", P, 30000);
				Round++;
				Snapshot S;
				{
					std::lock_guard<std::mutex> G(Mtx_);
					S = Snap_;
				}
				S.Round = Round;
				S.Ok = R.Ok;
				S.Err = R.Err;
				S.ElapsedMs = R.ElapsedMs;
				if (R.Ok) {
					Snapshot Parsed;
					Parsed.Round = Round;
					Parsed.Ok = true;
					Parsed.ElapsedMs = R.ElapsedMs;
					{
					int KC = (int)R.Payload.Kids.size();
					const Node* QF = FieldNode(R.Payload, "qflow");
					const Node* ST = FieldNode(R.Payload, "solution");
					printf("[DELEG] step r=%u kids=%d qflow=%s sol=%s\n",
						Round, KC, (QF && QF->Tag == QaGuiSvc::TagOrder) ? "order" : "nil",
						(ST && ST->Tag == QaGuiSvc::TagStream) ? ST->Stream.c_str() : "nil");
					for (int KI = 0; KI < KC; KI++) {
						const Node& KP = R.Payload.Kids[KI];
						if (KP.Tag != QaGuiSvc::TagOrder || KP.Kids.size() < 2) continue;
						printf("[DELEG]   kid%d key='%s' tag=%d\n", KI,
							KP.Kids[0].Stream.c_str(), (int)KP.Kids[1].Tag);
					}
					fflush(stdout);
				}
				{
					Snapshot T; ParseStep(R.Payload, T);
					printf("[DELEG]   chains=%d\n", (int)T.Chains.size());
					fflush(stdout);
				}
				if (ParseStep(R.Payload, Parsed)) {
						// 只保留目标键的链，其它方案的链不干扰这一屏
						std::vector<ChainSnap> Keep;
						for (const auto& C : Parsed.Chains)
							if (C.Key == Key_) Keep.push_back(C);
						Parsed.Chains.swap(Keep);
						S = Parsed;
					}
				}
				{
					std::lock_guard<std::mutex> G(Mtx_);
					Snap_ = S;
				}
				unsigned long long Spent = GetTickCount64() - T0;
				if (Spent < IntervalMs_) Sleep((DWORD)(IntervalMs_ - Spent));
			}
			Running_ = false;
		}

		std::string ExchangeDir_;
		std::string Key_;
		unsigned int MaxRounds_ = 0;
		unsigned int IntervalMs_ = 0;
		std::atomic<bool> Stop_{ false };
		std::atomic<bool> Running_{ false };
		std::thread Thread_;
		std::mutex Mtx_;
		Snapshot Snap_;
	};

	// ===== 快照 → DSL =====
	// DSL 语法（见 UiFrame::ParseDsl）：每行 "<Kind> <Id> [Title] [k=v ...]"，
	// 缩进用两个空格表示层级。Kind 未认识的会被当成 Text。
	inline std::string BuildDsl(const Snapshot& S, const std::string& Title)
	{
		std::string Out;
		char Buf[512];

		snprintf(Buf, sizeof(Buf), "Panel top %.200s w=980 h=640\n", Title.c_str());
		Out += Buf;
		Out += "  Text top.status 内核委托模式\n";
		snprintf(Buf, sizeof(Buf),
			"  Text top.round 轮次=%u 节点=%u/%u 步进=%ums%s\n",
			S.Round, S.DoneNodes(), S.AllNodes(), S.ElapsedMs,
			S.Ok ? "" : " STEP-FAILED");
		Out += Buf;
		if (!S.Err.empty()) {
			snprintf(Buf, sizeof(Buf), "  Text top.err %s\n", S.Err.c_str());
			Out += Buf;
		}
		Out += "  Separator top.sep\n";

		if (S.Chains.empty()) {
			Out += "  Text top.wait 等待方案展开…\n";
			return Out;
		}

		for (size_t Ci = 0; Ci < S.Chains.size(); Ci++) {
			const ChainSnap& C = S.Chains[Ci];
			snprintf(Buf, sizeof(Buf), "  Panel chain%u %s [%s]\n",
				(unsigned int)Ci, C.Key.c_str(), C.State.c_str());
			Out += Buf;
			for (size_t Ni = 0; Ni < C.Nodes.size(); Ni++) {
				const NodeSnap& N = C.Nodes[Ni];
				// 状态即视觉：done 绿、其它灰（本层只用文本，配色由渲染层决定）
				snprintf(Buf, sizeof(Buf), "    Text chain%u.node%u %s : %s\n",
					(unsigned int)Ci, (unsigned int)Ni,
					N.Label.empty() ? "?" : N.Label.c_str(),
					N.State.empty() ? "?" : N.State.c_str());
				Out += Buf;
			}
		}
		return Out;
	}

	// 快照 → 界面树（Element）。建树这一步本来散在 QaGuiMain 里，
	// 收到这里之后 QaGuiMain 的委托分支只剩一行调用。
	// CallUi 由宿主注入：delegate 不该依赖宿主怎么解析符号。
	typedef bool (*UiCallFn)(const char*, Q_A::Element&, Q_A::Element&);
	typedef void (*PutStrFn_t)(const std::string&, Q_A::Element&);

	inline bool BuildTreeFromSnapshot(UiCallFn CallFn, PutStrFn_t PutStrFn,
		const Snapshot& S, const std::string& Title, Q_A::Element& Out)
	{
		if (CallFn == nullptr) return false;
		std::string Dsl = BuildDsl(S, Title);

		// GetUIntElement / GetEleOrder / EmptyElement 中前两个是宏（不能加 Q_A::），
		// EmptyElement 是 Q_A 命名空间的变量。
		Q_A::Element SD, U;
		Q_A::NewUIntElementFunction(Q_A::EmptyElement, U);
		GetUIntElement(U) = 1;
		Q_A::UIntNewElementOrderFunction(U, SD);
		Q_A::ReleaseElementFunction(Q_A::EmptyElement, U);

		// 首个槽装 DSL 文本。PutStr 由宿主注入：字符串槽的建立方式
		// 属于宿主约定（含尾 NUL 等），delegate 不该自己复刻一份。
		if (PutStrFn == nullptr) return false;
		PutStrFn(Dsl, GetEleOrder(SD, 0));

		Q_A::Element R;
		Q_A::ZeroElementFunction(Q_A::EmptyElement, R);
		CallFn("UiFrameFromSpec", SD, R);
		Q_A::ZeroElementFunction(Q_A::EmptyElement, GetEleOrder(SD, 0));
		Q_A::ReleaseElementFunction(Q_A::EmptyElement, SD);

		bool Ok = (R.KeySpace != nullptr);
		if (Ok) Out &= R;
		if (R.KeySpace != nullptr) Q_A::ReleaseElementFunction(Q_A::EmptyElement, R);
		return Ok;
	}
}
