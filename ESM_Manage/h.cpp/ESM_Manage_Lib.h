#pragma once
#include"ESM_Manage.h"
#include"../../DL_KRS/h.cpp/All_DL_KRS.h"
#include"../../E_S_M/h.cpp/All_E_S_M.h"
#include"../../Interpreter/h.cpp/All_Interpreter.h"
#include"../../I_O/h.cpp/All_I_O.h"
#include"../../Language/h.cpp/All_Language.h"
#include"../../Math/h.cpp/All_Math.h"
#include"../../Question_Answer/h.cpp/All_Q_A.h"
#include"../../Expression_Win/h.cpp/All_Expression_Win.h"
#include"../../Language_IO/h.cpp/Stream_WinFile.h"
#include"../../Interpreter_IO/h.cpp/STF_WinFile.h"

namespace Q_A {

	constexpr auto LibElementNumber = 270;

	extern Element ESM_Lib_Manage;

	bool NewESMLibOrderFunction(Element& Domain, Element& Range);

	extern Map NewESMLibOrder;

	bool ReleaseESMLibOrderFunction(Element& Domain, Element& Range);

	extern Map ReleaseESMLibOrder;

	extern Element ESM_Lib_NameOrder;

	bool NewESMLibNameOrderFunction(Element& Domain, Element& Range);

	extern Map NewESMLibNameOrder;

	bool ReleaseLibNameOrderFunction(Element& Domain, Element& Range);

	extern Map ReleaseLibNameOrder;

	bool GetElementFromESMLibFunction(Element& Domain, Element& Range);

	extern Map GetElementFromESMLib;

	bool GetUIntFromESMLibFunction(Element& Domain, Element& Range);

	extern Map GetUIntFromESMLib;

	bool GetStreamNameFromESMLibFunction(Element& Domain, Element& Range);

	extern Map GetStreamNameFromESMLib;

}