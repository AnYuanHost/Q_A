#pragma once
#include"../../Math/h.cpp/Expression_Base.h"
#include"../../I_O/h.cpp/WinFile.h"
#include"../../Question_Answer/h.cpp/All_Q_A.h"
#include"../../Language_IO/h.cpp/Stream_WinFile.h"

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