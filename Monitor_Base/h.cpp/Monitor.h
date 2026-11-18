#pragma once
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"MonitorIntentionalitySuperIndex.h"

namespace Q_A {
	using namespace MonitorIntentionalitySuperIndex;

	// ===== 版本探针 =====
	bool MonitorVersionFunction(Element& Domain, Element& Range);
	__declspec(dllexport) extern Q_A::Map MonitorVersion;

	// ===== 挂接指标提供者（跨 DLL 回调表）=====
	// Domain = {Provider 视图}，Range = Bool
	bool MonitorAttachProviderFunction(Element& Domain, Element& Range);
	__declspec(dllexport) extern Q_A::Map MonitorAttachProvider;

	// ===== 监控需求（规则计划）=====
	// Domain = {规则序}，Range = UInt 生效规则数
	bool MonitorSetPlanFunction(Element& Domain, Element& Range);
	__declspec(dllexport) extern Q_A::Map MonitorSetPlan;

	// Domain = {}，Range = 规则序
	bool MonitorGetPlanFunction(Element& Domain, Element& Range);
	__declspec(dllexport) extern Q_A::Map MonitorGetPlan;

	// Domain = {}，Range = 采样序
	bool MonitorSampleFunction(Element& Domain, Element& Range);
	__declspec(dllexport) extern Q_A::Map MonitorSample;

	// Domain = {sinceSeq?:UInt}，Range = 告警序
	bool MonitorReportFunction(Element& Domain, Element& Range);
	__declspec(dllexport) extern Q_A::Map MonitorReport;

	// Domain = {}，Range = 状态序
	bool MonitorStatusFunction(Element& Domain, Element& Range);
	__declspec(dllexport) extern Q_A::Map MonitorStatus;

	// 变量筛选（v2）：只检测符合要求的变量。
	// Domain = {筛选序}；Range = Bool
	bool MonitorSetSelectFunction(Element& Domain, Element& Range);
	extern Map MonitorSetSelect;

	// 回读筛选。Domain = {}；Range = {白名单键序, 量纲掩码}
	bool MonitorGetSelectFunction(Element& Domain, Element& Range);
	extern Map MonitorGetSelect;

	// 单步判定：采集一次 + 按规则判定一次 + 追加告警。
	// Domain = {}，Range = UInt 本轮新增告警数。
	// 供外部显式驱动与自检使用（daemon 的自走线程也调这个）。
	bool MonitorEvaluateFunction(Element& Domain, Element& Range);
	__declspec(dllexport) extern Q_A::Map MonitorEvaluate;

	// 清空规则与告警。Domain = {}，Range = Bool
	bool MonitorResetFunction(Element& Domain, Element& Range);
	__declspec(dllexport) extern Q_A::Map MonitorReset;

	// ===== 生成器 =====
	bool MonitorGenerateKRSDataFunction(Element& Domain, Element& Range);

	// ===== 自检 =====
	namespace Code_Test {
		bool MonitorSelfTestFunction(Element& Domain, Element& Range);
		__declspec(dllexport) extern Q_A::Map MonitorSelfTest;
	}
}