#pragma once
#include"../../ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"../../Language_IO/h.cpp/Stream_WinFile.h"

namespace Q_A {
	bool StandedTernaryFormTest(Element& Ele, Set& S);

	extern Set StandedTernaryForm;

	bool StandedTernaryFormExecuteFunction(Element& Domain, Element& Range);

	extern Map StandedTernaryFormExecute;
}