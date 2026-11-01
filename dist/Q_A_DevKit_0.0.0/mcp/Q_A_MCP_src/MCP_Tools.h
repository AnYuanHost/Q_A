#pragma once
#include"MCP_Json.h"
#include <string>

namespace mcp {

// List all tools (returns a tools array; each item has name/description/inputSchema).
mcpjson::Value ListTools();

// Call a tool: name = tool name, args = arguments object; result is the
// tools/call result object (content array + isError). Returns false if the
// tool does not exist.
bool HandleToolCall(const std::string& name, const mcpjson::Value& args, mcpjson::Value& result);

}