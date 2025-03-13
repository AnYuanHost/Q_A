#pragma once
#include"DL_KRS/h.cpp/All_DL_KRS.h"
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"Expression_Win/h.cpp/All_Expression_Win.h"
#include"I_O/h.cpp/All_I_O.h"
#include"Intentionality/h.cpp/All_Intentionality.h"
#include"Interpreter/h.cpp/All_Interpreter.h"
#include"Interpreter_IO/h.cpp/All_Interpreter_IO.h"
#include"KRS_Base/h.cpp/All_KRS_Base.h"
#include"Language/h.cpp/All_Language.h"
#include"Language_IO/h.cpp/All_Language_IO.h"
#include"MapSearcher/h.cpp/All_MapSearcher.h"
#include"Math/h.cpp/All_Math.h"
#include"Polling_Base/h.cpp/All_Polling_Base.h"
#include"Question_Answer/h.cpp/All_Q_A.h"
#include"Solution/h.cpp/All_Solution.h"
#include"Thread_Base/h.cpp/All_Thread_Base.h"


namespace Q_A {

	constexpr auto LibElementNumber = 450;

	extern Element ESM_Lib_Manage;

	bool InitializeESMLibOrderFunction(Element& Domain, Element& Range);

	extern Map InitializeESMLibOrder;

	bool ReleaseESMLibOrderFunction(Element& Domain, Element& Range);

	extern Map ReleaseESMLibOrder;

	extern Element ESM_Lib_NameOrder;

	bool InitializeESMLibNameOrderFunction(Element& Domain, Element& Range);

	extern Map InitializeESMLibNameOrder;

	bool ReleaseESMLibNameOrderFunction(Element& Domain, Element& Range);

	extern Map ReleaseESMLibNameOrder;

	bool GetElementFromESMLibFunction(Element& Domain, Element& Range);

	extern Map GetElementFromESMLib;

	bool GetUIntFromESMLibFunction(Element& Domain, Element& Range);

	extern Map GetUIntFromESMLib;

	bool GetStreamNameFromESMLibFunction(Element& Domain, Element& Range);

	extern Map GetStreamNameFromESMLib;

}