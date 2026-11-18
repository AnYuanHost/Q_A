#include"All_Monitor_Base.h"

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Monitor_Shared/h.cpp/MonitorProvider.h"

#include<Windows.h>
#include<cstdio>
#include<cstring>
#include<string>

namespace Q_A {
	namespace Code_Test {

		// 自检用的最小 Provider：不依赖 daemon，直接给几个可控指标。
		// 这样自检能独立跑（不启动内核/daemon），把「判定/抑制/增量取」
		// 这些纯逻辑先测干净——它们与「指标从哪来」是两件事。
		static double gTestMonValue = 0.0;
		static double gTestFixedValue = 7.0;

		unsigned int TestProviderQuery(const char* Key, double* Out)
		{
			if (Key == nullptr || Out == nullptr) return Q_A::Monitor::QueryUnknown;
			std::string K(Key);
			if (K == "test.monotonic") { *Out = gTestMonValue; return Q_A::Monitor::QueryOk; }
			if (K == "test.fixed") { *Out = gTestFixedValue; return Q_A::Monitor::QueryOk; }
			if (K == "test.unavailable") { return Q_A::Monitor::QueryUnavailable; }
			return Q_A::Monitor::QueryUnknown;
		}

		bool TestProviderEnum(unsigned int Index, const char** OutKey, unsigned int* OutKind)
		{
			static const char* Keys[] = { "test.monotonic", "test.fixed", "test.unavailable" };
			static const unsigned int Kinds[] = {
				Q_A::Monitor::MetricKind::Count,
				Q_A::Monitor::MetricKind::Count,
				Q_A::Monitor::MetricKind::Count
			};
			if (Index >= 3) return false;
			if (OutKey) *OutKey = Keys[Index];
			if (OutKind) *OutKind = Kinds[Index];
			return true;
		}

		static Q_A::Monitor::MonitorProvider gTestProvider = {
			"selftest", Q_A::Monitor::ProviderVersion,
			&TestProviderQuery, &TestProviderEnum
		};

		// 构造一条规则序：{Key, Op, Threshold, Action, CooldownMs, Scale}
		static void MakeRule(const char* Key, unsigned int Op, double Th,
			unsigned int Action, unsigned int Cooldown, double Scale, Element& Out)
		{
			Element U;
			NewUIntElementFunction(EmptyElement, U);
			GetUIntElement(U) = MonitorWatch_Order::MW_OrderNumber;
			UIntNewElementOrderFunction(U, Out);
			ReleaseElementFunction(EmptyElement, U);

			unsigned int Len = (unsigned int)strlen(Key) + 1;
			Element T, N;
			NewUIntElementFunction(EmptyElement, T);
			GetUIntElement(T) = Len;
			ResizeElementFunction(T, N);
			ReleaseElementFunction(EmptyElement, T);
			memcpy_s(N.KeySpace, N.Size, Key, Len);
			GetEleOrder(Out, MonitorWatch_Order::MW_Key) &= N;

			auto PutUInt = [&](unsigned int Idx, unsigned int V) {
				Element X;
				NewUIntElementFunction(EmptyElement, X);
				GetUIntElement(X) = V;
				GetEleOrder(Out, Idx) &= X;
			};
			auto PutDouble = [&](unsigned int Idx, double V) {
				// 不能用 ResizeElementFunction(X, X) —— 输入输出同一元素会
				// 先读 Size 再覆盖 KeySpace，行为未定义。用两个 Element。
				Element L, X;
				NewUIntElementFunction(EmptyElement, L);
				GetUIntElement(L) = sizeof(double);
				ResizeElementFunction(L, X);
				ReleaseElementFunction(EmptyElement, L);
				memcpy_s(X.KeySpace, X.Size, &V, sizeof(double));
				GetEleOrder(Out, Idx) &= X;
			};
			PutUInt(MonitorWatch_Order::MW_Op, Op);
			PutDouble(MonitorWatch_Order::MW_Threshold, Th);
			PutUInt(MonitorWatch_Order::MW_Action, Action);
			PutUInt(MonitorWatch_Order::MW_CooldownMs, Cooldown);
			PutDouble(MonitorWatch_Order::MW_Scale, Scale);
		}

		bool MonitorSelfTestFunction(Element& Domain, Element& Range)
		{
			(void)Domain;
			NewBoolElementFunction(EmptyElement, Range);
			GetBoolElement(Range) = false;

			int Fail = 0;
			auto Check = [&](const char* Name, bool Cond) {
				printf("%s  %s\n", Cond ? "PASS" : "FAIL", Name);
				fflush(stdout);
				if (!Cond) Fail++;
			};

			// ---- 版本 ----
			{
				Element R;
				ZeroElementFunction(EmptyElement, R);
				MonitorVersionFunction(EmptyElement, R);
				bool Ok = R.KeySpace != nullptr && R.Size > 0 &&
					strncmp(R.KeySpace, "monitor/", 8) == 0;
				Check("Version returns monitor/ prefix", Ok);
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			}

			// ---- 无 Provider 时必须明确失败（不能静默）----
			{
				// 绝不能把 EmptyElement 当 Range 传：NewBoolElementFunction 会写
				// EmptyElement 的 Size/KeySpace，污染这个全局空元素，之后所有
				// 判空逻辑全乱（本轮实测：崩在后续 Sample，且打点一条都不打印）。
				Element Rst;
				ZeroElementFunction(EmptyElement, Rst);
				MonitorResetFunction(EmptyElement, Rst);
				if (Rst.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, Rst);
				Element D, R;
				ZeroElementFunction(EmptyElement, D);
				ZeroElementFunction(EmptyElement, R);
				MonitorSetPlanFunction(D, R);
				unsigned int N = (R.KeySpace != nullptr &&
					R.Size == sizeof(unsigned int)) ? GetUIntElement(R) : 99;
				Element SR;
				ZeroElementFunction(EmptyElement, SR);
				MonitorStatusFunction(EmptyElement, SR);
				unsigned int Err = 99;
				if (SR.KeySpace != nullptr &&
					GetEleOrderSize(SR) > MonitorStatus_Order::MST_LastError) {
					Element& E = GetEleOrder(SR, MonitorStatus_Order::MST_LastError);
					if (E.KeySpace != nullptr && E.Size >= sizeof(unsigned int))
						Err = GetUIntElement(E);
				}
				Check("SetPlan without provider rejects (0 rules)", N == 0);
				Check("SetPlan without provider sets NoProvider",
					Err == MonError::NoProvider);
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
				if (SR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, SR);
			}

			// ---- 挂接 Provider ----
			{
				Element D, R;
				Element U2;
				NewUIntElementFunction(EmptyElement, U2);
				GetUIntElement(U2) = 1;
				UIntNewElementOrderFunction(U2, D);
				ReleaseElementFunction(EmptyElement, U2);
				// PV 是**视图**（指向静态 Provider 表）。必须先 Zero 再让它出块：
				// Element 析构会对 KeySpace 无条件 delete[]（守卫只判 Size/非空），
				// 拿静态表去 delete[] 就是 [MF] bad-free kind=FOREIGN。
				// 与子机库 HostEES 那个坑完全同型。
				Element PV;
				PV.KeySpace = (char*)&gTestProvider;
				PV.Size = sizeof(Q_A::Monitor::MonitorProvider);
				GetEleOrder(D, 0) |= PV;
				ZeroElementFunction(EmptyElement, PV);
				ZeroElementFunction(EmptyElement, R);
				MonitorAttachProviderFunction(D, R);
				Check("AttachProvider accepts valid table",
					R.KeySpace != nullptr && R.Size > 0 && GetBoolElement(R));
				ZeroElementFunction(EmptyElement, GetEleOrder(D, 0));
				ReleaseElementFunction(EmptyElement, D);
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			}

			// ---- 采样 ----
			{
				Element R;
				ZeroElementFunction(EmptyElement, R);
				MonitorSampleFunction(EmptyElement, R);
				unsigned int N = GetEleOrderSize(R);
				Check("Sample returns one row per provider key", N == 3);
				// 第 0 行应是 test.monotonic
				std::string K0;
				if (N >= 1) {
					Element& It = GetEleOrder(R, 0);
					Element& KE = GetEleOrder(It, MonitorSample_Order::MS_Key);
					if (KE.KeySpace != nullptr && KE.Size > 0) K0.assign(KE.KeySpace, KE.Size - 1);
				}
				Check("Sample first key is test.monotonic", K0 == "test.monotonic");
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			}

			// ---- 未知键必须被拒 ----
			{
				Element D, R;
				Element U1;
				NewUIntElementFunction(EmptyElement, U1);
				GetUIntElement(U1) = 1;
				UIntNewElementOrderFunction(U1, D);
				ReleaseElementFunction(EmptyElement, U1);
				Element Rule;
				MakeRule("no.such.key", MonOp::Gt, 0.0, MonAction::Alert, 0, 1.0, Rule);
				GetEleOrder(D, 0) &= Rule;
				ZeroElementFunction(EmptyElement, R);
				MonitorSetPlanFunction(D, R);
				unsigned int N = (R.KeySpace != nullptr &&
					R.Size == sizeof(unsigned int)) ? GetUIntElement(R) : 99;
				Check("SetPlan rejects unknown key (0 accepted)", N == 0);
				ReleaseElementFunction(EmptyElement, D);
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			}

			// ---- 有效规则 + 判定 ----
			{
				Element D, R;
				Element U1;
				NewUIntElementFunction(EmptyElement, U1);
				GetUIntElement(U1) = 1;
				UIntNewElementOrderFunction(U1, D);
				ReleaseElementFunction(EmptyElement, U1);
				Element Rule;
				// test.fixed = 7.0；规则值 > 5 → 必越界
				MakeRule("test.fixed", MonOp::Gt, 5.0, MonAction::Alert, 0, 1.0, Rule);
				GetEleOrder(D, 0) &= Rule;
				ZeroElementFunction(EmptyElement, R);
				MonitorSetPlanFunction(D, R);
				unsigned int N = (R.KeySpace != nullptr &&
					R.Size == sizeof(unsigned int)) ? GetUIntElement(R) : 0;
				Check("SetPlan accepts valid rule", N == 1);

				Element ER, CR;
				ZeroElementFunction(EmptyElement, ER);
				MonitorEvaluateFunction(EmptyElement, ER);
				unsigned int Added = (ER.KeySpace != nullptr &&
					ER.Size == sizeof(unsigned int)) ? GetUIntElement(ER) : 0;
				Check("Evaluate produces alert for breaching rule", Added == 1);

				// 取报告
				ZeroElementFunction(EmptyElement, CR);
				Element DR;
				ZeroElementFunction(EmptyElement, DR);
				MonitorReportFunction(DR, CR);
				unsigned int RN = GetEleOrderSize(CR);
				Check("Report returns 1 alert", RN == 1);
				// 原始值必须记录（区分「阈值错」还是「单位错」）
				double RawV = -1.0;
				if (RN >= 1) {
					Element& It = GetEleOrder(CR, 0);
					Element& VE = GetEleOrder(It, MonitorAlert_Order::MA_RawValue);
					if (VE.KeySpace != nullptr && VE.Size >= sizeof(double))
						memcpy_s(&RawV, sizeof(double), VE.KeySpace, sizeof(double));
				}
				Check("Report records raw value 7.0", RawV == 7.0);

				// 增量取：sinceSeq = 第一条的序号 → 应为 0 条
				unsigned int FirstSeq = 0;
				if (RN >= 1) {
					Element& It = GetEleOrder(CR, 0);
					Element& SE = GetEleOrder(It, MonitorAlert_Order::MA_Seq);
					if (SE.KeySpace != nullptr && SE.Size >= sizeof(unsigned int))
						FirstSeq = GetUIntElement(SE);
				}
				Element SD, CR2;
				NewUIntElementFunction(EmptyElement, SD);
				GetUIntElement(SD) = 1;
				UIntNewElementOrderFunction(SD, DR);
				Element SeqE;
				NewUIntElementFunction(EmptyElement, SeqE);
				GetUIntElement(SeqE) = FirstSeq;
				GetEleOrder(DR, 0) &= SeqE;
				ZeroElementFunction(EmptyElement, CR2);
				MonitorReportFunction(DR, CR2);
				Check("Report(sinceSeq) returns nothing newer", GetEleOrderSize(CR2) == 0);

				ReleaseElementFunction(EmptyElement, D);
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
				if (ER.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, ER);
				if (CR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, CR);
				if (CR2.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, CR2);
				ReleaseElementFunction(EmptyElement, DR);
				ReleaseElementFunction(EmptyElement, SD);
			}

			// ---- 抑制窗口 ----
			{
				Element D, R;
				Element U1;
				NewUIntElementFunction(EmptyElement, U1);
				GetUIntElement(U1) = 1;
				UIntNewElementOrderFunction(U1, D);
				ReleaseElementFunction(EmptyElement, U1);
				Element Rule;
				// 60000ms 窗口：连跑 3 轮只应报 1 条
				MakeRule("test.fixed", MonOp::Gt, 5.0, MonAction::Alert, 60000, 1.0, Rule);
				GetEleOrder(D, 0) &= Rule;
				ZeroElementFunction(EmptyElement, R);
				MonitorSetPlanFunction(D, R);

				Element ER;
				unsigned int Total = 0;
				for (int I = 0; I < 3; I++) {
					ZeroElementFunction(EmptyElement, ER);
					MonitorEvaluateFunction(EmptyElement, ER);
					Total += (ER.KeySpace != nullptr &&
						ER.Size == sizeof(unsigned int)) ? GetUIntElement(ER) : 0;
					if (ER.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, ER);
				}
				Check("Cooldown suppresses repeats (3 rounds -> 1 alert)", Total == 1);
				ReleaseElementFunction(EmptyElement, D);
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			}

			// ---- 不越界不告警 ----
			{
				Element D, R;
				Element U1;
				NewUIntElementFunction(EmptyElement, U1);
				GetUIntElement(U1) = 1;
				UIntNewElementOrderFunction(U1, D);
				ReleaseElementFunction(EmptyElement, U1);
				Element Rule;
				MakeRule("test.fixed", MonOp::Gt, 999.0, MonAction::Alert, 0, 1.0, Rule);
				GetEleOrder(D, 0) &= Rule;
				ZeroElementFunction(EmptyElement, R);
				MonitorSetPlanFunction(D, R);
				Element ER;
				ZeroElementFunction(EmptyElement, ER);
				MonitorEvaluateFunction(EmptyElement, ER);
				unsigned int Added = (ER.KeySpace != nullptr &&
					ER.Size == sizeof(unsigned int)) ? GetUIntElement(ER) : 99;
				Check("No alert when threshold not breached", Added == 0);
				ReleaseElementFunction(EmptyElement, D);
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
				if (ER.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, ER);
			}

			// ---- 状态与自走性 ----
			{
				Element SR;
				ZeroElementFunction(EmptyElement, SR);
				MonitorStatusFunction(EmptyElement, SR);
				unsigned int Rounds = 0, Keys = 0;
				bool POk = false;
				if (SR.KeySpace != nullptr) {
					Element& RE = GetEleOrder(SR, MonitorStatus_Order::MST_Rounds);
					if (RE.KeySpace != nullptr && RE.Size >= sizeof(unsigned int))
						Rounds = GetUIntElement(RE);
					Element& KE = GetEleOrder(SR, MonitorStatus_Order::MST_Keys);
					if (KE.KeySpace != nullptr && KE.Size >= sizeof(unsigned int))
						Keys = GetUIntElement(KE);
					Element& PE = GetEleOrder(SR, MonitorStatus_Order::MST_ProviderOk);
					if (PE.KeySpace != nullptr && PE.Size > 0) POk = GetBoolElement(PE);
				}
				Check("Status reports provider attached", POk);
				Check("Status reports 3 provider keys", Keys == 3);
				Check("Status rounds advanced by evaluates", Rounds >= 5);
				Check("Status slot count", SR.KeySpace != nullptr &&
					GetEleOrderSize(SR) == MonitorStatus_Order::MST_OrderNumber);
				if (SR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, SR);
			}

			// ---- GetPlan 回读 ----
			{
				Element R;
				ZeroElementFunction(EmptyElement, R);
				MonitorGetPlanFunction(EmptyElement, R);
				Check("GetPlan returns current rules", GetEleOrderSize(R) == 1);
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
			}

			// ---- Reset ----
			{
				Element R;
				ZeroElementFunction(EmptyElement, R);
				MonitorResetFunction(EmptyElement, R);
				Check("Reset clears rules and alerts",
					R.KeySpace != nullptr && GetBoolElement(R));
				if (R.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, R);
				Element SR;
				ZeroElementFunction(EmptyElement, SR);
				MonitorStatusFunction(EmptyElement, SR);
				unsigned int W = 99;
				if (SR.KeySpace != nullptr) {
					Element& WE = GetEleOrder(SR, MonitorStatus_Order::MST_Watches);
					if (WE.KeySpace != nullptr && WE.Size >= sizeof(unsigned int))
						W = GetUIntElement(WE);
				}
				Check("Reset leaves 0 watches", W == 0);
				if (SR.KeySpace != nullptr) ReleaseElementFunction(EmptyElement, SR);
			}

			printf("MonitorSelfTest: %s (%d fail)\n", Fail == 0 ? "PASS" : "FAIL", Fail);
			fflush(stdout);
			GetBoolElement(Range) = (Fail == 0);
			return Fail == 0;
		}

		Map MonitorSelfTest(&NullElementSet, &NullElementSet, MonitorSelfTestFunction);
	}
}