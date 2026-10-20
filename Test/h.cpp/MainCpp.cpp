#include"Test.h"

#include <string>
#include <windows.h>

int main() {
	// KRS 相对路径 "..\..\KRS\KRS_Base\<UInt>.txt" 以进程工作目录为基准，
	// 正确解析要求 cwd 距仓库根恰好两级。构建输出位于 <Repo>\x64\Debug\，
	// 因此锚定 exe 所在目录自身即可（x64\Debug -> ..\.. = 仓库根）。
	// 无论从 VS 调试还是任意 shell 启动都能正确定位 KRS 数据。
	char path[MAX_PATH];
	DWORD len = GetModuleFileNameA(NULL, path, MAX_PATH);
	if (len > 0 && len < MAX_PATH) {
		std::string dir(path, len);
		size_t sep = dir.find_last_of("\\/");
		if (sep != std::string::npos)
			SetCurrentDirectoryA(dir.substr(0, sep).c_str());
	}

	return Test();
}