#pragma once
#include"MCP_Json.h"
#include <string>

// Kernel bridge: forwards MCP tool calls to Q_A kernel Maps.
// Each function fills the tool result (content + isError) directly.

namespace mcp {

bool KernelStartup(mcpjson::Value& result);          // initialize kernel environment
bool KernelShutdown(mcpjson::Value& result);         // recycle kernel environment

bool KernelBootstrapTest(mcpjson::Value& result);    // Bootstrap SolutionMatch unit test
bool KernelSingleMatch(mcpjson::Value& result);      // single-node match
bool KernelDictionariesLoad(mcpjson::Value& result); // load intentionality super-index dictionaries
bool KernelIntentionalityShow(mcpjson::Value& result);// show all intentionality

}