#include"Startup.h"

#include <string>
#include <windows.h>
#include <crtdbg.h>
#include <dbghelp.h>
#pragma comment(lib, "dbghelp.lib")

// 排障：崩溃时把异常信息与符号化调用栈打到 stderr。
static LONG WINAPI QACrashDump(EXCEPTION_POINTERS* ep) {
	EXCEPTION_RECORD* rec = ep->ExceptionRecord;
	fprintf(stderr, "\n[CRASH] code=0x%08lx addr=%p", rec->ExceptionCode, rec->ExceptionAddress);
	if (rec->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && rec->NumberParameters >= 2)
		fprintf(stderr, " %s %p", rec->ExceptionInformation[0] == 0 ? "read" : (rec->ExceptionInformation[0] == 1 ? "write" : "exec"),
			(void*)rec->ExceptionInformation[1]);
	fprintf(stderr, "\n");

	HANDLE proc = GetCurrentProcess();
	SymInitialize(proc, NULL, TRUE);
	SymSetOptions(SYMOPT_LOAD_LINES | SYMOPT_UNDNAME);

	CONTEXT ctx = *ep->ContextRecord;
	STACKFRAME64 sf = {};
	sf.AddrPC.Offset = ctx.Rip; sf.AddrPC.Mode = AddrModeFlat;
	sf.AddrStack.Offset = ctx.Rsp; sf.AddrStack.Mode = AddrModeFlat;
	sf.AddrFrame.Offset = ctx.Rbp; sf.AddrFrame.Mode = AddrModeFlat;

	for (int i = 0; i < 48; i++) {
		if (!StackWalk64(IMAGE_FILE_MACHINE_AMD64, proc, GetCurrentThread(), &sf, &ctx,
			NULL, SymFunctionTableAccess64, SymGetModuleBase64, NULL))
			break;
		if (sf.AddrPC.Offset == 0) break;
		char buf[sizeof(SYMBOL_INFO) + 256];
		SYMBOL_INFO* sym = (SYMBOL_INFO*)buf;
		sym->SizeOfStruct = sizeof(SYMBOL_INFO);
		sym->MaxNameLen = 255;
		DWORD64 disp = 0;
		if (SymFromAddr(proc, sf.AddrPC.Offset, &disp, sym))
			fprintf(stderr, "  %2d %016llx %s+0x%llx\n", i, (unsigned long long)sf.AddrPC.Offset, sym->Name, (unsigned long long)disp);
		else
			fprintf(stderr, "  %2d %016llx ?\n", i, (unsigned long long)sf.AddrPC.Offset);
	}
	fflush(stderr);
	return EXCEPTION_CONTINUE_SEARCH;
}

int main(int argc, char** argv) {
	// 排障：每次分配/释放都做全堆一致性校验，定位首个堆踩踏点。
	// 通过环境变量 QA_HEAPCHECK=1 启用（默认关，避免拖慢正常运行）。
	if (GetEnvironmentVariableA("QA_HEAPCHECK", NULL, 0) > 0) {
		_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_CHECK_ALWAYS_DF | _CrtSetDbgFlag(_CRTDBG_REPORT_FLAG));
		_CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
		_CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
	}
	// 排障：QA_STACKDUMP=1 时装载 VEH，崩溃输出符号化栈。
	if (GetEnvironmentVariableA("QA_STACKDUMP", NULL, 0) > 0)
		AddVectoredExceptionHandler(1, QACrashDump);

	// KRS 相对路径 "..\..\KRS\KRS_Base\<UInt>.txt" 以进程工作目录为基准，
	// 正确解析要求 cwd 距仓库根恰好两级。构建输出位于 <Repo>\x64\<Config>\，
	// 因此锚定 exe 所在目录自身即可（x64\<Config> -> ..\.. = 仓库根）。
	char path[MAX_PATH];
	DWORD len = GetModuleFileNameA(NULL, path, MAX_PATH);
	if (len > 0 && len < MAX_PATH) {
		std::string dir(path, len);
		size_t sep = dir.find_last_of("\\/");
		if (sep != std::string::npos)
			SetCurrentDirectoryA(dir.substr(0, sep).c_str());
	}

	return Q_A_Start::StandardStartup(argc, argv);
}
