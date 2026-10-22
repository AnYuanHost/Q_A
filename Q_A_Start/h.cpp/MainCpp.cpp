#include"Startup.h"

#include <string>
#include <windows.h>

int main(int argc, char** argv) {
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
