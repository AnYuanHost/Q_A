#pragma once
#include"E_S_M/h.cpp/E_S_M.h"

namespace Q_A{

	bool WinFileGetExpressionSuperIndexFunction(Element& Domain, Element& Range);

	extern Map WinFileGetExpressionSuperIndex;

	bool WinFilePutExpressionSuperIndexFunction(Element& Domain, Element& Range);

	extern Map WinFilePutExpressionSuperIndex;

	bool WinFileGetExpressionStreamFunction(Element& Domain, Element& Range);

	extern Map WinFileGetExpressionStream;

	bool WinFilePutExpressionStreamFunction(Element& Domain, Element& Range);

	extern Map WinFilePutExpressionStream;
}