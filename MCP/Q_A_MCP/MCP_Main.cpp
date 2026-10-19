#include"MCP_Server.h"
#include <string>
#include <windows.h>

int main() {
	// The kernel resolves KRS files via relative paths ("..\..\KRS\KRS_Base\<UInt>.txt"),
	// which only resolve correctly when the working directory is the exe directory
	// (x64\<Config>, two levels below the repo root). Anchor cwd to the exe location
	// so the server works no matter which directory the host launched it from.
	char path[MAX_PATH];
	DWORD len = GetModuleFileNameA(NULL, path, MAX_PATH);
	if (len > 0 && len < MAX_PATH) {
		std::string dir(path, len);
		size_t sep = dir.find_last_of("\\/");
		if (sep != std::string::npos) {
			SetCurrentDirectoryA(dir.substr(0, sep).c_str());
		}
	}

	mcp::ServerInfo info;
	info.Name = "q_a";
	info.Version = "1.0.0";
	return mcp::RunServer(info);
}
