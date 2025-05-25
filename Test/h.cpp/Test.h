#pragma once
#include"E_S_M/h.cpp/All_E_S_M.h"
#include"ESM_Manage/h.cpp/All_ESM_Manage.h"
#include"DL_KRS/h.cpp/All_DL_KRS.h"
#include"I_O/h.cpp/All_I_O.h"
#include"Interpreter/h.cpp/All_Interpreter.h"
#include"Language/h.cpp/All_Language.h"
#include"Math/h.cpp/All_Math.h"
#include"Question_Answer/h.cpp/All_Q_A.h"
#include"Expression_Win/h.cpp/All_Expression_Win.h"
#include"Interpreter_IO/h.cpp/All_Interpreter_IO.h"
#include"Language_IO/h.cpp/All_Language_IO.h"
#include"Polling_Base/h.cpp/All_Polling_Base.h"
#include"Solution/h.cpp/All_Solution.h"
#include"Fast_CMD/h.cpp/Main_CMD.h"

using namespace Q_A;

#define Test_Index 5

#if (Test_Index == 1)
	int Test_K_Means();
#elif (Test_Index == 2)
	int Test_ESM_Manage();
#elif (Test_Index == 3)
	int Test_ElementEnvironment_Expression();
#elif (Test_Index == 4)
	int Test_LexOrder_Expression();
#elif (Test_Index == 5)
	int Test_Expression();
#elif(Test_Index == 6)
	int Test_Show();

#else
	int Test_Default();
#endif

int Test();