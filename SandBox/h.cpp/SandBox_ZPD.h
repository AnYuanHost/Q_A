#pragma once
#include"E_S_M/h.cpp/E_S_M.h"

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