#pragma once
#include"Polling_Base\h.cpp\All_Polling_Base.h"

namespace Q_A {
	bool NewSandBoxPollingDrivenZeroFunction(Element& Domain, Element& Range);

	extern Map NewSandBoxPollingDrivenZero;

	bool InitializeSandBoxPollingDrivenZeroFunction(Element& Domain, Element& Range);

	extern Map InitializeSandboxPollingDirvenZero;

	bool PDZConstructSandBoxPDZFunction(Element& Domain, Element& Range);

	extern Map PDZConstructSandBoxPDZ;

	bool DestructSandBoxPDZQuestionFlowMapFunction(Element& Domain, Element& Range);

	extern Map PDZDestructSanBoxPDZQuestionFlowMap;

	bool ReleaseSandBoxPollingDrivenZeroFunction(Element& Domain, Element& Range);

	extern Map ReleaseSandBoxPollingDrivenZero;
}