#include"MCP_Tools.h"
#include"MCP_Kernel.h"

namespace mcp {

struct ToolDef {
	const char* Name;
	const char* Description;
	const char* InputSchema;
	bool (*Handler)(const mcpjson::Value& args, mcpjson::Value& result);
};

static void ResultText(mcpjson::Value& result, const std::string& text, bool isError) {
	mcpjson::Value content = mcpjson::Array();
	mcpjson::Value item = mcpjson::Object();
	item.Set("type", "text");
	item.Set("text", text);
	content.arr.push_back(std::move(item));
	result.Set("content", content);
	result.Set("isError", isError);
}

// ---------------- Tool handlers ----------------

static bool HandleEcho(const mcpjson::Value& args, mcpjson::Value& result) {
	std::string text = args.Get("text").IsString() ? args.Get("text").s : "";
	ResultText(result, "echo: " + text, false);
	return true;
}

static bool HandleKernelStartup(const mcpjson::Value&, mcpjson::Value& result) {
	return KernelStartup(result);
}

static bool HandleKernelShutdown(const mcpjson::Value&, mcpjson::Value& result) {
	return KernelShutdown(result);
}

static bool HandleBootstrapTest(const mcpjson::Value&, mcpjson::Value& result) {
	return KernelBootstrapTest(result);
}

static bool HandleSingleMatch(const mcpjson::Value&, mcpjson::Value& result) {
	return KernelSingleMatch(result);
}

static bool HandleDictionariesLoad(const mcpjson::Value&, mcpjson::Value& result) {
	return KernelDictionariesLoad(result);
}

static bool HandleIntentionalityShow(const mcpjson::Value&, mcpjson::Value& result) {
	return KernelIntentionalityShow(result);
}

// ---------------- Registry ----------------

static const ToolDef g_Tools[] = {
	{
		"mcp_echo",
		"Echo text back, for MCP connectivity self-check.",
		"{\"type\":\"object\",\"properties\":{\"text\":{\"type\":\"string\",\"description\":\"text to echo\"}},\"required\":[\"text\"]}",
		&HandleEcho
	},
	{
		"kernel_startup",
		"Initialize the kernel environment (equivalent to the Fast_CMD startup sequence: static env -> MainInitialize -> KRS restore -> environment construction).",
		"{\"type\":\"object\",\"properties\":{}}",
		&HandleKernelStartup
	},
	{
		"kernel_shutdown",
		"Recycle the kernel environment (MainRecycle + RecycleStatic).",
		"{\"type\":\"object\",\"properties\":{}}",
		&HandleKernelShutdown
	},
	{
		"bootstrap_test",
		"Run Bootstrap_Base SolutionMatch + SingleMatch unit tests.",
		"{\"type\":\"object\",\"properties\":{}}",
		&HandleBootstrapTest
	},
	{
		"single_match",
		"Single-node match (currently a boundary self-check with NodeAddress=UINT_MAX).",
		"{\"type\":\"object\",\"properties\":{}}",
		&HandleSingleMatch
	},
	{
		"dictionaries_load",
		"Load the intentionality super-index dictionaries (requires kernel_startup first).",
		"{\"type\":\"object\",\"properties\":{}}",
		&HandleDictionariesLoad
	},
	{
		"intentionality_show",
		"Show all intentionality objects (placeholder; requires a kernel session).",
		"{\"type\":\"object\",\"properties\":{}}",
		&HandleIntentionalityShow
	},
};

// ---------------- Public interface ----------------

mcpjson::Value ListTools() {
	mcpjson::Value tools = mcpjson::Array();
	for (const auto& t : g_Tools) {
		mcpjson::Value item = mcpjson::Object();
		item.Set("name", t.Name);
		item.Set("description", t.Description);
		mcpjson::Value schema;
		std::string err;
		if (!mcpjson::Value::Parse(t.InputSchema, schema, err)) {
			schema = mcpjson::Object();
		}
		item.Set("inputSchema", schema);
		tools.arr.push_back(std::move(item));
	}
	return tools;
}

bool HandleToolCall(const std::string& name, const mcpjson::Value& args, mcpjson::Value& result) {
	for (const auto& t : g_Tools) {
		if (name == t.Name) {
			bool ok = t.Handler(args, result);
			if (!ok) {
				ResultText(result, "tool handler error", true);
			}
			return true;
		}
	}
	return false;
}

}