#pragma once
#include"../../Math/h.cpp/Expression_Base.h"
#include"../../I_O/h.cpp/WinFile.h"
#include"../../Question_Answer/h.cpp/All_Q_A.h"

namespace Q_A {
	bool WinFileGetExpressionStructFunction(Element& Domain, Element& Range);

	extern Map WinFileGetExpressionStruct;

	bool WinFilePutExpressionStructFunction(Element& Domain, Element& Range);

	extern Map WinFilePutExpressionStruct;
}