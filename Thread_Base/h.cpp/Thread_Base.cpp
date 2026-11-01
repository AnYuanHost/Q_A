#include"Thread_Base.h"
#include<cstdio>
#include<windows.h>
#include<DbgHelp.h>
#pragma comment(lib, "dbghelp.lib")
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

	// 崩溃指纹：追加到进程工作目录 svc_engine_crash.log。
	// 期一止血项——与 ServiceDaemon 的引擎指纹共用同一文件。
	static void ThreadCrashLog(const char* Line)
	{
		FILE* F = nullptr; fopen_s(&F, "svc_engine_crash.log", "a");
		if (F) {
			fprintf(F, "[%llu] %s\n",
				(unsigned long long)GetTickCount64(), Line);
			fclose(F);
		}
	}

	static int SehThreadFilter(unsigned int Code, void* Info)
	{
		char LineBuf[384];
		int Pos = snprintf(LineBuf, sizeof(LineBuf),
			"[TH] node thread AV code=0x%08X", Code);
		fprintf(stderr, "%s", LineBuf);
		if (Info) {
			EXCEPTION_POINTERS* EP = (EXCEPTION_POINTERS*)Info;
			void* Addr = (void*)EP->ExceptionRecord->ExceptionAddress;
			HANDLE HP = GetCurrentProcess();
			static bool SymReady = false;
			if (!SymReady) {
				SymSetOptions(SYMOPT_DEFERRED_LOADS | SYMOPT_UNDNAME);
				SymReady = SymInitialize(HP, NULL, TRUE) != 0;
			}
			if (SymReady) {
				char Buf[sizeof(SYMBOL_INFO) + 256];
				SYMBOL_INFO* Sym = (SYMBOL_INFO*)Buf;
				Sym->SizeOfStruct = sizeof(SYMBOL_INFO);
				Sym->MaxNameLen = 255;
				DWORD64 Disp = 0;
				if (SymFromAddr(HP, (DWORD64)Addr, &Disp, Sym)) {
					Pos += snprintf(LineBuf + Pos, sizeof(LineBuf) - Pos,
						" at %s+0x%llx", Sym->Name, (unsigned long long)Disp);
					fprintf(stderr, " at %s+0x%llx", Sym->Name, (unsigned long long)Disp);
				}
				else {
					Pos += snprintf(LineBuf + Pos, sizeof(LineBuf) - Pos, " at %p", Addr);
					fprintf(stderr, " at %p", Addr);
				}
			}
		}
		fputs("\n", stderr);
		fflush(stderr);
		ThreadCrashLog(LineBuf);
		return EXCEPTION_EXECUTE_HANDLER;
	}

	static void ThreadExecBody(Element& Domain, Element& Range)
	{
		ActiveMapExecuteFunction(EmptyElement, Domain);
	}


	bool ThreadFunctionFunction(Element& Domain, Element& Range)
	{
		// 全程 SEH 边界：ExecEngine 提取、在飞计数、执行体、计数归还
		// 各步独立防护——执行体崩溃后 Leave/完成标志仍尽量送达，
		// 避免悬空引用二次异常逃出线程体（std::terminate 级进程事故）。
		__try {
			Element& ExecEngine = GetEleOrder(Domain, 1);
			QuestionFlowExecEnter(ExecEngine);
			__try {
				ThreadExecBody(Domain, Range);
			}
			__except (SehThreadFilter(GetExceptionCode(), GetExceptionInformation())) {
			}
			QuestionFlowExecLeave(ExecEngine);
		}
		__except (SehThreadFilter(GetExceptionCode(), GetExceptionInformation())) {
		}

		__try {
			GetBoolElement(Range) = true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			ThreadCrashLog("[TH] completion-flag write AV — node stays QN_Wait");
		}

		return true;
	}

	Map ThreadFunction(&ActiveMapSet, &BoolSet, ThreadFunctionFunction);

	// 期一线程所有权修复：detached 线程不再以 std::ref 持有
	// PD 元素序（KeySpace）内的 Element 引用——序内引用在 PD 元素
	// 释放/重排后立即悬空。描述符 {Size,KeySpace} 值拷贝移交堆任务，
	// 线程只依赖共享缓冲本体（由完成协议保活）；描述副本收尾置空，
	// 防止 ~Element 误 delete 共享 KeySpace。
	struct NodeThreadJob {
		Element Domain;
		Element Range;
	};

	static void NodeThreadMain(NodeThreadJob* Job)
	{
		ThreadFunctionFunction(Job->Domain, Job->Range);
		Job->Domain.Size = 0; Job->Domain.KeySpace = nullptr;
		Job->Range.Size = 0; Job->Range.KeySpace = nullptr;
		delete Job;
	}

	bool NewAndActiveThreadFunction(Element& Domain, Element& Range)
	{
		
		NewBoolElementFunction(EmptyElement, Range);
		GetBoolElement(Range) = false;

		NodeThreadJob* Job;
		try {
			Job = new NodeThreadJob();
		}
		catch (...) {
			// 任务分配失败：置完成标志让节点走完回收通路，
			// 指纹记录"未执行即完成"供排查。
			ThreadCrashLog("[TH] job alloc failed — node completes unexecuted");
			GetBoolElement(Range) = true;
			return true;
		}
		Job->Domain.Size = Domain.Size; Job->Domain.KeySpace = Domain.KeySpace;
		Job->Range.Size = Range.Size; Job->Range.KeySpace = Range.KeySpace;

		try {
			std::thread MapThread(NodeThreadMain, Job);
			MapThread.detach();
		}
		catch (...) {
			ThreadCrashLog("[TH] thread spawn failed — node completes unexecuted");
			Job->Domain.Size = 0; Job->Domain.KeySpace = nullptr;
			Job->Range.Size = 0; Job->Range.KeySpace = nullptr;
			delete Job;
			GetBoolElement(Range) = true;
		}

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