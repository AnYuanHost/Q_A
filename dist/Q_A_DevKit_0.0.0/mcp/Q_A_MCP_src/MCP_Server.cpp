#include"MCP_Server.h"
#include"MCP_Tools.h"
#include <iostream>

namespace mcp {

static mcpjson::Value MakeError(int code, const std::string& msg) {
	mcpjson::Value e = mcpjson::Object();
	e.Set("code", code);
	e.Set("message", msg);
	return e;
}

static mcpjson::Value Response(const mcpjson::Value& id, const mcpjson::Value& result) {
	mcpjson::Value r = mcpjson::Object();
	r.Set("jsonrpc", "2.0");
	if (id.IsNumber() || id.IsString()) r.Set("id", id);
	r.Set("result", result);
	return r;
}

static mcpjson::Value ResponseError(const mcpjson::Value& id, int code, const std::string& msg) {
	mcpjson::Value r = mcpjson::Object();
	r.Set("jsonrpc", "2.0");
	if (id.IsNumber() || id.IsString()) r.Set("id", id);
	r.Set("error", MakeError(code, msg));
	return r;
}

bool HandleMessage(const mcpjson::Value& request, std::string& out, const ServerInfo& info) {
	const mcpjson::Value& method = request.Get("method");
	const mcpjson::Value& id = request.Get("id");
	std::string m = method.IsString() ? method.s : "";

	// Notifications (no id) produce no response.
	if (!id.IsNumber() && !id.IsString()) {
		out.clear();
		return false;
	}

	if (m == "initialize") {
		mcpjson::Value caps = mcpjson::Object();
		mcpjson::Value tools = mcpjson::Object();
		caps.Set("tools", tools);

		mcpjson::Value si = mcpjson::Object();
		si.Set("name", info.Name);
		si.Set("version", info.Version);

		mcpjson::Value result = mcpjson::Object();
		result.Set("protocolVersion", "2024-11-05");
		result.Set("capabilities", caps);
		result.Set("serverInfo", si);

		out = Response(id, result).Dump();
		return false;
	}

	if (m == "ping") {
		out = Response(id, mcpjson::Object()).Dump();
		return false;
	}

	if (m == "tools/list") {
		mcpjson::Value result = mcpjson::Object();
		result.Set("tools", ListTools());
		out = Response(id, result).Dump();
		return false;
	}

	if (m == "tools/call") {
		const mcpjson::Value& params = request.Get("params");
		std::string name = params.Get("name").IsString() ? params.Get("name").s : "";
		const mcpjson::Value& args = params.Get("arguments");

		mcpjson::Value toolResult;
		bool found = HandleToolCall(name, args, toolResult);

		if (!found) {
			out = ResponseError(id, -32602, "unknown tool: " + name).Dump();
			return false;
		}

		out = Response(id, toolResult).Dump();
		return false;
	}

	// Unknown method.
	out = ResponseError(id, -32601, "method not found: " + m).Dump();
	return false;
}

bool RunOneLine(const ServerInfo& info) {
	std::string line;
	if (!std::getline(std::cin, line)) {
		return false; // EOF
	}

	mcpjson::Value req;
	std::string err;
	if (!mcpjson::Value::Parse(line, req, err)) {
		mcpjson::Value r = mcpjson::Object();
		r.Set("jsonrpc", "2.0");
		r.Set("id", mcpjson::Value::Null());
		r.Set("error", MakeError(-32700, "parse error: " + err));
		std::cout << r.Dump() << "\n" << std::flush;
		return true;
	}

	std::string out;
	HandleMessage(req, out, info);
	if (!out.empty()) {
		std::cout << out << "\n" << std::flush;
	}
	return true;
}

int RunServer(const ServerInfo& info) {
	while (RunOneLine(info)) {
	}
	return 0;
}

}