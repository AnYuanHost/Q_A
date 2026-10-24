#include"Thread_Base.h"
#include<cstdio>
#include<windows.h>
#ifndef EXCEPTION_EXECUTE_HANDLER
#define EXCEPTION_EXECUTE_HANDLER 1
#endif

#include"E_S_M/h.cpp/All_E_S_M.h"
#include"Math/h.cpp/All_Math.h"
#include"Polling_Base\h.cpp\All_Polling_Base.h"

#include<future>

namespace Q_A {
	bool ThreadSetTest(Element& Ele, Set& S)
	{
		if (Ele.Size == sizeof(std::thread)) {
			return true;
		}

		return false;
	}

	Set ThreadSet(EmptyElement, ThreadSetTest);

	static int SehThreadFilter(unsigned int Code)
	{
		fprintf(stderr, "[TH] node thread AV code=0x%08X", Code);
		fflush(stderr);
		return EXCEPTION_EXECUTE_HANDLER;
	}

	static void ThreadExecBody(Element& Domain, Element& Range)
	{
		ActiveMapExecuteFunction(EmptyElement, Domain);
	}

	bool ThreadFunctionFunction(Element& Domain, Element& Range)
	{
		Element& ExecEngine = GetEleOrder(Domain, 1);
		QuestionFlowExecEnter(ExecEngine);
		__try {
			ThreadExecBody(Domain, Range);
		}
		__except (SehThreadFilter(GetExceptionCode())) {
		}
		QuestionFlowExecLeave(ExecEngine);

		GetBoolElement(Range) = true;

		return true;
	}

	Map ThreadFunction(&ActiveMapSet, &BoolSet, ThreadFunctionFunction);

	bool NewAndActiveThreadFunction(Element& Domain, Element& Range)
	{
		
		NewBoolElementFunction(EmptyElement, Range);
		GetBoolElement(Range) = false;

		std::thread MapThread(ThreadFunctionFunction, std::ref(Domain), std::ref(Range));
		MapThread.detach();

		return true;
	}

	Map NewAndActiveThread(&ActiveMapSet, &NullElementSet, NewAndActiveThreadFunction);

	bool ThreadComplateTestFunction(Element& Domain, Element& Range)
	{
		GetBoolElement(Range) = GetBoolElement(Domain);
		return true;
	}

	Map ThreadComplateTest(&BoolSet, &BoolSet, ThreadComplateTestFunction);

	bool ThreadComplateFunction(Element& Domain, Element& Range)
	{
		ReleaseElementFunction(EmptyElement, Range);
		return true;
	}

	Map ThreadComplate(&NullElementSet, &BoolSet, ThreadComplateFunction);

	bool LoginThreadMapFunction(Element& Domain, Element& Range)
	{
		using namespace PollingDrivenZero_Struct;

		Element UIntElement;
		NewUIntElementFunction(EmptyElement, UIntElement);
		GetUIntElement(UIntElement) = 3;
		UIntNewElementOrderFunction(UIntElement, Range);

		for (unsigned int midI = 0; midI < GetEleOrderSize(Range); midI++) {
			GetEleOrder(Range, midI).Size = sizeof(Map);
		}

		GetEleOrder(Range, PDZ_Thread_Active		).KeySpace = (char*)&NewAndActiveThread;
		GetEleOrder(Range, PDZ_Thread_Test			).KeySpace = (char*)&ThreadComplateTest;
		GetEleOrder(Range, PDZ_Thread_Release		).KeySpace = (char*)&ThreadComplate;

		return true;
	}

	Map LoginThreadMap(&NullElementSet, &NullElementSet, LoginThreadMapFunction);
}