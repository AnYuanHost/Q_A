#pragma once
#include"MCP_Json.h"
#include <string>

namespace mcp {

// Protocol metadata (used in the initialize response)
struct ServerInfo {
	std::string Name;
	std::string Version;
};

// Handle one JSON-RPC message. Writes the response text to `out`.
bool HandleMessage(const mcpjson::Value& request, std::string& out, const ServerInfo& info);

// Read one newline-delimited JSON line from stdin and write the response to stdout.
// Returns false on EOF.
bool RunOneLine(const ServerInfo& info);

// Main loop: repeatedly RunOneLine until it returns false.
int RunServer(const ServerInfo& info);

}