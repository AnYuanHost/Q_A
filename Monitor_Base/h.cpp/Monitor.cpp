#include"All_Monitor_Base.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"I_O/h.cpp/All_I_O.h"
#include"Monitor_Shared/h.cpp/MonitorProvider.h"

#include<Windows.h>
#include<cstdio>
#include<cstring>
#include<cmath>
#include<deque>
#include<mutex>
#include<string>
#include<vector>

namespace Q_A {

	namespace {
		// ===== 一条监视规则 =====
		struct WatchRule {
			std::string Key;
			unsigned int Op = MonOp::Gt;
			double Threshold = 0.0;
			unsigned int Action = MonAction::Alert;
			unsigned int CooldownMs = 0;
			double Scale = 1.0;
			// 抑制窗口：上次报此规则的 tick（0 = 从未），按规则自身保存，
			// 不能按「键」保存——两个不同阈值的同键规则应各自独立抑制。
			unsigned long long LastAlertTick = 0;
		};

		// ===== 一条告警 =====
		struct AlertRec {
			unsigned int Seq = 0;
			std::string Key;
			unsigned int Op = 0;
			double Threshold = 0.0;
			double RawValue = 0.0;
			double ScaledValue = 0.0;
			unsigned int Action = 0;
			unsigned long long TickMs = 0;
		};

		// ===== 全局监控状态 =====
		// 为什么全部集中在 DLL 静态：daemon 的自走线程会周期性调用
		// MonitorEvaluateFunction，状态必须跨调用存活。放 op 栈上等于每轮丢失。
		struct MonState {
			std::mutex Mtx;
			const Q_A::Monitor::MonitorProvider* Provider = nullptr;
			unsigned int ProviderVersion = 0;
			std::vector<WatchRule> Rules;
			std::deque<AlertRec> Alerts;		// 环形缓冲（固定上限）
			unsigned int AlertSeq = 0;			// 自增序号
			unsigned int AlertsTotal = 0;		// 累计告警数（含已被挤出的）
			unsigned int Rounds = 0;
			unsigned int LastError = MonError::Ok;
			bool StopRequested = false;
			unsigned int MaxAlerts = 64;		// 环形缓冲上限
		};

		MonState& S()
		{
			static MonState St;
			return St;
		}

		// 便捷取字节流（GBK 含 NUL 与不含 NUL 两种情况都处理）
		std::string EleToString(Element& E, bool TrimNul)
		{
			if (E.KeySpace == nullptr || E.Size == 0) return std::string();
			unsigned int N = E.Size;
			if (TrimNul && N > 0 && E.KeySpace[N - 1] == '\0') N--;
			return std::string(E.KeySpace, N);
		}

		// 把一个 double 写成 8 字节元素。
		// **必须用输出参数**：Element 内含裸 KeySpace 且无深拷贝构造，
		// 按值返回会让临时对象析构 delete[] 掉已交出的缓冲（use-after-free）。
		void EleFromDouble(double V, Element& Out)
		{
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = sizeof(double);
			ResizeElementFunction(U, Out);
			ReleaseElementFunction(EmptyElement, U);
			memcpy_s(Out.KeySpace, Out.Size, &V, sizeof(double));
		}

		double DoubleFromEle(Element& E)
		{
			if (E.KeySpace == nullptr || E.Size < sizeof(double)) return 0.0;
			double V = 0.0;
			memcpy_s(&V, sizeof(double), E.KeySpace, sizeof(double));
			return V;
		}

		// 比较算子判定
		bool Compare(double Lhs, unsigned int Op, double Rhs)
		{
			switch (Op) {
			case MonOp::Gt: return Lhs > Rhs;
			case MonOp::Ge: return Lhs >= Rhs;
			case MonOp::Lt: return Lhs < Rhs;
			case MonOp::Le: return Lhs <= Rhs;
			case MonOp::Eq: return Lhs == Rhs;
			case MonOp::Ne: return Lhs != Rhs;
			default: return false;
			}
		}

		// 键是否被 Provider 认（用于 SetPlan 校验未知键）
		bool ProviderHasKey(const Q_A::Monitor::MonitorProvider* P, const std::string& Key)
		{
			if (P == nullptr || P->EnumKeys == nullptr) return false;
			const char* K = nullptr;
			for (unsigned int I = 0; ; I++) {
				unsigned int Kind = 0;
				if (!P->EnumKeys(I, &K, &Kind)) break;
				if (K != nullptr && Key == K) return true;
			}
			return false;
		}

		unsigned int ProviderKeyCount(const Q_A::Monitor::MonitorProvider* P)
		{
			if (P == nullptr || P->EnumKeys == nullptr) return 0;
			const char* K = nullptr;
			unsigned int N = 0;
			for (unsigned int I = 0; ; I++) {
				unsigned int Kind = 0;
				if (!P->EnumKeys(I, &K, &Kind)) break;
				N++;
			}
			return N;
		}
	}

	// ===== 版本探针 =====
	bool MonitorVersionFunction(Element& Domain, Element& Range)
	{
		(void)Domain;
		const char* Ver = "monitor/1.0";
		unsigned int Len = (unsigned int)strlen(Ver) + 1;
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = Len;
		ResizeElementFunction(U, Range);
		memcpy_s(Range.KeySpace, Range.Size, Ver, Len);
		ReleaseElementFunction(EmptyElement, U);
		return true;
	}

	// ===== 挂接 Provider =====
	// Domain = {Provider 视图}。Provider 对象由 daemon 静态持有，
	// 这里只存指针、不释放（与 ZeroPollingAttachHost 同一约定：
	// 宿主交进来的是视图，DLL 若当自有释放就是 bad-free FOREIGN）。
	bool MonitorAttachProviderFunction(Element& Domain, Element& Range)
	{
		NewBoolElementFunction(EmptyElement, Range);
		GetBoolElement(Range) = false;

		if (GetEleOrderSize(Domain) < 1) {
			S().LastError = MonError::BadDomain;
			return true;
		}
		Element& Pv = GetEleOrder(Domain, 0);
		if (Pv.KeySpace == nullptr ||
			Pv.Size != sizeof(Q_A::Monitor::MonitorProvider)) {
			S().LastError = MonError::BadDomain;
			return true;
		}
		auto* P = (const Q_A::Monitor::MonitorProvider*)Pv.KeySpace;
		if (P->Version != Q_A::Monitor::ProviderVersion ||
			P->Query == nullptr || P->EnumKeys == nullptr) {
			S().LastError = MonError::BadDomain;
			return true;
		}

		{
			std::lock_guard<std::mutex> G(S().Mtx);
			S().Provider = P;
			S().ProviderVersion = P->Version;
			S().LastError = MonError::Ok;
		}
		GetBoolElement(Range) = true;
		return true;
	}

	// ===== 设置监控需求（整体替换）=====
	bool MonitorSetPlanFunction(Element& Domain, Element& Range)
	{
		NewUIntElementFunction(EmptyElement, Range);
		GetUIntElement(Range) = 0;

		const Q_A::Monitor::MonitorProvider* P = S().Provider;
		if (P == nullptr) {
			S().LastError = MonError::NoProvider;
			return true;
		}
		// Domain 本身就是**规则序**（每槽一条规则），不再多取一层。
		// 第一版把 Domain[0] 当规则序，于是每条规则被当成「序的序」拆开读，
		// 拿到的是各槽的字节流（实测 itemsz=12/4/8/4 而非 96）。
		Element& Plan = Domain;
		unsigned int N = GetEleOrderSize(Plan);
		std::vector<WatchRule> NewRules;
		unsigned int BadKey = 0;
		unsigned int BadShape = 0;

		for (unsigned int I = 0; I < N; I++) {
			Element& Item = GetEleOrder(Plan, I);
			if (Item.KeySpace == nullptr ||
				GetEleOrderSize(Item) < MonitorWatch_Order::MW_OrderNumber) {
				BadShape++;
				continue;
			}
			WatchRule R;
			R.Key = EleToString(GetEleOrder(Item, MonitorWatch_Order::MW_Key), true);
			Element& OpE = GetEleOrder(Item, MonitorWatch_Order::MW_Op);
			R.Op = (OpE.KeySpace != nullptr && OpE.Size >= sizeof(unsigned int))
				? GetUIntElement(OpE) : MonOp::Gt;
			R.Threshold = DoubleFromEle(GetEleOrder(Item, MonitorWatch_Order::MW_Threshold));
			Element& AcE = GetEleOrder(Item, MonitorWatch_Order::MW_Action);
			R.Action = (AcE.KeySpace != nullptr && AcE.Size >= sizeof(unsigned int))
				? GetUIntElement(AcE) : MonAction::Alert;
			Element& CdE = GetEleOrder(Item, MonitorWatch_Order::MW_CooldownMs);
			R.CooldownMs = (CdE.KeySpace != nullptr && CdE.Size >= sizeof(unsigned int))
				? GetUIntElement(CdE) : 0;
			R.Scale = DoubleFromEle(GetEleOrder(Item, MonitorWatch_Order::MW_Scale));
			if (R.Scale == 0.0) R.Scale = 1.0;

			// 未知键必须显式拒绝——静默接受会让规则永不触发且毫无线索。
			if (R.Key.empty() || !ProviderHasKey(P, R.Key)) {
				BadKey++;
				continue;
			}
			NewRules.push_back(R);
		}

		{
			std::lock_guard<std::mutex> G(S().Mtx);
			S().Rules = NewRules;
			S().LastError = (BadKey != 0) ? MonError::BadKey
				: (BadShape != 0 ? MonError::BadShape : MonError::Ok);
			GetUIntElement(Range) = (unsigned int)S().Rules.size();
		}
		return true;
	}

	// ===== 回读监控需求 =====
	bool MonitorGetPlanFunction(Element& Domain, Element& Range)
	{
		(void)Domain;
		std::vector<WatchRule> Copy;
		{
			std::lock_guard<std::mutex> G(S().Mtx);
			Copy = S().Rules;
		}
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = (unsigned int)Copy.size();
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);

		for (unsigned int I = 0; I < Copy.size(); I++) {
			Element& Item = GetEleOrder(Range, I);
			{
				Element NU;
				NewUIntElementFunction(EmptyElement, NU);
				GetUIntElement(NU) = MonitorWatch_Order::MW_OrderNumber;
				UIntNewElementOrderFunction(NU, Item);
				ReleaseElementFunction(EmptyElement, NU);
			}
			{
				unsigned int Len = (unsigned int)Copy[I].Key.size() + 1;
				Element T, N;
				NewUIntElementFunction(EmptyElement, T);
				GetUIntElement(T) = Len;
				ResizeElementFunction(T, N);
				ReleaseElementFunction(EmptyElement, T);
				memcpy_s(N.KeySpace, N.Size, Copy[I].Key.c_str(), Len);
				GetEleOrder(Item, MonitorWatch_Order::MW_Key) &= N;
			}
			auto PutUInt = [&](unsigned int Idx, unsigned int V) {
				Element N;
				NewUIntElementFunction(EmptyElement, N);
				GetUIntElement(N) = V;
				GetEleOrder(Item, Idx) &= N;
			};
			auto PutDouble = [&](unsigned int Idx, double V) {
				Element N;
				EleFromDouble(V, N);
				GetEleOrder(Item, Idx) &= N;
			};
			PutUInt(MonitorWatch_Order::MW_Op, Copy[I].Op);
			PutDouble(MonitorWatch_Order::MW_Threshold, Copy[I].Threshold);
			PutUInt(MonitorWatch_Order::MW_Action, Copy[I].Action);
			PutUInt(MonitorWatch_Order::MW_CooldownMs, Copy[I].CooldownMs);
			PutDouble(MonitorWatch_Order::MW_Scale, Copy[I].Scale);
		}
		return true;
	}

	// ===== 立即采集一次 =====
	bool MonitorSampleFunction(Element& Domain, Element& Range)
	{
		(void)Domain;
		const Q_A::Monitor::MonitorProvider* P = S().Provider;
		unsigned int KeyNum = ProviderKeyCount(P);
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = KeyNum;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);

		const char* K = nullptr;
		unsigned int Written = 0;
		for (unsigned int I = 0; ; I++) {
			unsigned int Kind = 0;
			if (!P->EnumKeys(I, &K, &Kind)) break;
			double V = 0.0;
			unsigned int R = (P->Query != nullptr) ? P->Query(K, &V)
				: Q_A::Monitor::QueryUnknown;
			// Item 必须先建成 N 槽序再写：GetEleOrder 的边界来自 Size，
			// 对 Size==0 的空元素取槽 0 会越界（本轮实测崩点）。
			// 既有三库都是「UIntNewElementOrderFunction 先建、再逐槽写」，
			// 这里第一版漏了这一步。
			Element& Item = GetEleOrder(Range, Written);
			{
				Element NU;
				NewUIntElementFunction(EmptyElement, NU);
				GetUIntElement(NU) = MonitorSample_Order::MS_OrderNumber;
				UIntNewElementOrderFunction(NU, Item);
				ReleaseElementFunction(EmptyElement, NU);
			}
			// 键（GBK 含 NUL）
			{
				unsigned int Len = (unsigned int)strlen(K) + 1;
				Element T, N;
				NewUIntElementFunction(EmptyElement, T);
				GetUIntElement(T) = Len;
				ResizeElementFunction(T, N);
				ReleaseElementFunction(EmptyElement, T);
				memcpy_s(N.KeySpace, N.Size, K, Len);
				GetEleOrder(Item, MonitorSample_Order::MS_Key) &= N;
			}
			{
				Element N;
				EleFromDouble(V, N);
				GetEleOrder(Item, MonitorSample_Order::MS_Value) &= N;
			}
			{
				Element N;
				NewUIntElementFunction(EmptyElement, N);
				GetUIntElement(N) = R;
				GetEleOrder(Item, MonitorSample_Order::MS_Query) &= N;
			}
			{
				Element N;
				NewUIntElementFunction(EmptyElement, N);
				GetUIntElement(N) = Kind;
				GetEleOrder(Item, MonitorSample_Order::MS_Kind) &= N;
			}
			Written++;
		}
		return true;
	}

	// ===== 单步判定（daemon 自走线程与外部驱动共用）=====
	bool MonitorEvaluateFunction(Element& Domain, Element& Range)
	{
		(void)Domain;
		NewUIntElementFunction(EmptyElement, Range);
		GetUIntElement(Range) = 0;

		const Q_A::Monitor::MonitorProvider* P = S().Provider;
		if (P == nullptr) {
			S().LastError = MonError::NoProvider;
			return true;
		}

		unsigned int Added = 0;
		unsigned long long Now = GetTickCount64();
		{
			std::lock_guard<std::mutex> G(S().Mtx);
			S().Rounds++;
			for (auto& R : S().Rules) {
				double Raw = 0.0;
				unsigned int Q = P->Query(R.Key.c_str(), &Raw);
				if (Q != Q_A::Monitor::QueryOk) continue;	// 取不到就跳过，不误报
				double Scaled = Raw * (R.Scale == 0.0 ? 1.0 : R.Scale);
				if (!Compare(Scaled, R.Op, R.Threshold)) continue;

				// 抑制窗口：同一条规则在窗口内只报一次。
				// 500ms 一轮且指标持续越界时，不去重会把报告缓冲瞬间撑满。
				if (R.CooldownMs != 0 && R.LastAlertTick != 0 &&
					Now - R.LastAlertTick < (unsigned long long)R.CooldownMs) {
					continue;
				}
				AlertRec A;
				A.Seq = ++S().AlertSeq;
				A.Key = R.Key;
				A.Op = R.Op;
				A.Threshold = R.Threshold;
				A.RawValue = Raw;
				A.ScaledValue = Scaled;
				A.Action = R.Action;
				A.TickMs = (unsigned long long)Now;
				S().Alerts.push_back(A);
				while (S().Alerts.size() > S().MaxAlerts) S().Alerts.pop_front();
				S().AlertsTotal++;
				R.LastAlertTick = Now;
				Added++;
				if (R.Action == MonAction::AlertStop) S().StopRequested = true;
			}
		}
		GetUIntElement(Range) = Added;
		return true;
	}

	// ===== 取报告（增量）=====
	bool MonitorReportFunction(Element& Domain, Element& Range)
	{
		unsigned int Since = 0;
		if (GetEleOrderSize(Domain) >= 1) {
			Element& D0 = GetEleOrder(Domain, 0);
			if (D0.KeySpace != nullptr && D0.Size >= sizeof(unsigned int))
				Since = GetUIntElement(D0);
		}

		std::vector<AlertRec> Pick;
		{
			std::lock_guard<std::mutex> G(S().Mtx);
			for (auto& A : S().Alerts) {
				if (A.Seq > Since) Pick.push_back(A);
			}
		}

		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = (unsigned int)Pick.size();
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);

		for (unsigned int I = 0; I < Pick.size(); I++) {
			Element& Item = GetEleOrder(Range, I);
			{
				Element NU;
				NewUIntElementFunction(EmptyElement, NU);
				GetUIntElement(NU) = MonitorAlert_Order::MA_OrderNumber;
				UIntNewElementOrderFunction(NU, Item);
				ReleaseElementFunction(EmptyElement, NU);
			}
			{
				Element N;
				NewUIntElementFunction(EmptyElement, N);
				GetUIntElement(N) = Pick[I].Seq;
				GetEleOrder(Item, MonitorAlert_Order::MA_Seq) &= N;
			}
			{
				unsigned int Len = (unsigned int)Pick[I].Key.size() + 1;
				Element T, N;
				NewUIntElementFunction(EmptyElement, T);
				GetUIntElement(T) = Len;
				ResizeElementFunction(T, N);
				ReleaseElementFunction(EmptyElement, T);
				memcpy_s(N.KeySpace, N.Size, Pick[I].Key.c_str(), Len);
				GetEleOrder(Item, MonitorAlert_Order::MA_Key) &= N;
			}
			auto PutUInt = [&](unsigned int Idx, unsigned int V) {
				Element N;
				NewUIntElementFunction(EmptyElement, N);
				GetUIntElement(N) = V;
				GetEleOrder(Item, Idx) &= N;
			};
			auto PutDouble = [&](unsigned int Idx, double V) {
				Element N;
				EleFromDouble(V, N);
				GetEleOrder(Item, Idx) &= N;
			};
			PutUInt(MonitorAlert_Order::MA_Op, Pick[I].Op);
			PutDouble(MonitorAlert_Order::MA_Threshold, Pick[I].Threshold);
			PutDouble(MonitorAlert_Order::MA_RawValue, Pick[I].RawValue);
			PutDouble(MonitorAlert_Order::MA_ScaledValue, Pick[I].ScaledValue);
			PutUInt(MonitorAlert_Order::MA_Action, Pick[I].Action);
			PutUInt(MonitorAlert_Order::MA_TickMs, (unsigned int)Pick[I].TickMs);
		}
		return true;
	}

	// ===== 状态 =====
	bool MonitorStatusFunction(Element& Domain, Element& Range)
	{
		(void)Domain;
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = MonitorStatus_Order::MST_OrderNumber;
		UIntNewElementOrderFunction(U, Range);
		ReleaseElementFunction(EmptyElement, U);

		auto PutUInt = [&](unsigned int Idx, unsigned int V) {
			Element N;
			NewUIntElementFunction(EmptyElement, N);
			GetUIntElement(N) = V;
			GetEleOrder(Range, Idx) &= N;
		};
		{
			std::lock_guard<std::mutex> G(S().Mtx);
			Element B;
			NewBoolElementFunction(EmptyElement, B);
			GetBoolElement(B) = (S().Provider != nullptr) && !S().StopRequested;
			GetEleOrder(Range, MonitorStatus_Order::MST_Alive) &= B;
			PutUInt(MonitorStatus_Order::MST_Rounds, S().Rounds);
			PutUInt(MonitorStatus_Order::MST_Watches, (unsigned int)S().Rules.size());
			PutUInt(MonitorStatus_Order::MST_Alerts, S().AlertsTotal);
			PutUInt(MonitorStatus_Order::MST_LastSeq, S().AlertSeq);
			PutUInt(MonitorStatus_Order::MST_Keys, ProviderKeyCount(S().Provider));
			Element PB;
			NewBoolElementFunction(EmptyElement, PB);
			GetBoolElement(PB) = (S().Provider != nullptr);
			GetEleOrder(Range, MonitorStatus_Order::MST_ProviderOk) &= PB;
			PutUInt(MonitorStatus_Order::MST_LastError, S().LastError);
			PutUInt(MonitorStatus_Order::MST_Orders, (unsigned int)S().Alerts.size());
		}
		return true;
	}

	// ===== 清空 =====
	bool MonitorResetFunction(Element& Domain, Element& Range)
	{
		(void)Domain;
		{
			std::lock_guard<std::mutex> G(S().Mtx);
			S().Rules.clear();
			S().Alerts.clear();
			S().AlertSeq = 0;
			S().AlertsTotal = 0;
			S().Rounds = 0;
			S().LastError = MonError::Ok;
			S().StopRequested = false;
		}
		NewBoolElementFunction(EmptyElement, Range);
		GetBoolElement(Range) = true;
		return true;
	}



// ===== 扁平 C 导出：供 daemon 自走线程直接调用 =====
	// 为什么另开一组而不是让 daemon 走 UMS 按名查表：
	//   自走线程是高频（500ms）路径，每轮都做「按名解析 + 构造域序 + 释放」
	//   既浪费又引入额外失败面。直接导出函数让节拍器只做一件事——调它。
	// 语义与对应原语完全一致，只是绕过了 Map 包装。
	extern "C" __declspec(dllexport) unsigned int QaMonitorTick()
	{
		Element R;
		ZeroElementFunction(EmptyElement, R);
		unsigned int Added = 0;
		try {
			MonitorEvaluateFunction(EmptyElement, R);
			if (R.KeySpace != nullptr && R.Size == sizeof(unsigned int))
				Added = GetUIntElement(R);
		}
		catch (...) {
			Added = 0;
		}
		if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
		return Added;
	}

	extern "C" __declspec(dllexport) int QaMonitorAttach(void* ProviderPtr)
	{
		if (ProviderPtr == nullptr) return 0;
		Element D, R;
		Element U;
		NewUIntElementFunction(EmptyElement, U);
		GetUIntElement(U) = 1;
		UIntNewElementOrderFunction(U, D);
		ReleaseElementFunction(EmptyElement, U);
		Element PV;
		PV.KeySpace = (char*)ProviderPtr;
		PV.Size = sizeof(Q_A::Monitor::MonitorProvider);
		GetEleOrder(D, 0) |= PV;
		ZeroElementFunction(EmptyElement, PV);	// 视图，不可交析构释放
		ZeroElementFunction(EmptyElement, R);
		int Ok = 0;
		try {
			MonitorAttachProviderFunction(D, R);
			Ok = (R.KeySpace != nullptr && R.Size > 0 && GetBoolElement(R)) ? 1 : 0;
		}
		catch (...) { Ok = 0; }
		ZeroElementFunction(EmptyElement, GetEleOrder(D, 0));
		ReleaseElementFunction(EmptyElement, D);
		if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
		return Ok;
	}
}

// ===== 导出（必须在 namespace 之外 + extern "C"）=====
// 为什么：MSVC 对 C++ 命名空间内全局对象做名字修饰，导出名会变成
// ?MonitorVersion@Q_A@@3UMap@1@A；而内核按名 GetProcAddress("MonitorVersion")
// 取不到 → Map 槽记成 {sizeof(Map), nullptr} → found 恒为 0，且完全静默。
// 放进 extern "C" 且置于 namespace 之外后，导出名即为裸名（与 SubAgent 同构）。
extern "C" {
	// ===== 导出 =====
// **导出名必须无修饰**。MSVC 默认对 C++ 全局对象做名字修饰，导出名会变成
// ?MonitorVersion@Q_A@@3UMap@1@A 这种形式，而内核桥接用
// GetProcAddress(dll, "MonitorVersion") 取不到——字符串名与修饰名不匹配。
// 内核对此的处理是**静默的**：Map 槽记成 {sizeof(Map), nullptr}，
// 符号名仍会写进 UMS（所以 ums.dump 能列出名字），
// 但 Select 只能取到空 Map（所以 found 恒为 0）。
//
	__declspec(dllexport) Q_A::Map MonitorVersion(
		&Q_A::NullElementSet, &Q_A::NullElementSet, Q_A::MonitorVersionFunction);
	__declspec(dllexport) Q_A::Map MonitorAttachProvider(
		&Q_A::ElementOrderSet, &Q_A::BoolSet, Q_A::MonitorAttachProviderFunction);
	__declspec(dllexport) Q_A::Map MonitorSetPlan(
		&Q_A::ElementOrderSet, &Q_A::UIntSet, Q_A::MonitorSetPlanFunction);
	__declspec(dllexport) Q_A::Map MonitorGetPlan(
		&Q_A::NullElementSet, &Q_A::ElementOrderSet, Q_A::MonitorGetPlanFunction);
	__declspec(dllexport) Q_A::Map MonitorSample(
		&Q_A::NullElementSet, &Q_A::ElementOrderSet, Q_A::MonitorSampleFunction);
	__declspec(dllexport) Q_A::Map MonitorReport(
		&Q_A::ElementOrderSet, &Q_A::ElementOrderSet, Q_A::MonitorReportFunction);
	__declspec(dllexport) Q_A::Map MonitorStatus(
		&Q_A::NullElementSet, &Q_A::ElementOrderSet, Q_A::MonitorStatusFunction);
	__declspec(dllexport) Q_A::Map MonitorEvaluate(
		&Q_A::NullElementSet, &Q_A::UIntSet, Q_A::MonitorEvaluateFunction);
	__declspec(dllexport) Q_A::Map MonitorReset(
		&Q_A::NullElementSet, &Q_A::BoolSet, Q_A::MonitorResetFunction);
}
