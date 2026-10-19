#pragma once
#include <string>
#include <vector>
#include <utility>
#include <cstddef>

// Minimal JSON value model covering the subset needed by MCP JSON-RPC:
// object / array / string / number / bool / null. No third-party deps.

namespace mcpjson {

enum class Type {
	Null,
	Bool,
	Number,
	String,
	Array,
	Object
};

class Value {
public:
	Type type = Type::Null;
	bool b = false;
	double n = 0.0;
	std::string s;
	std::vector<Value> arr;
	// Object members preserve insertion order (MCP does not require it, but helps debugging)
	std::vector<std::pair<std::string, Value>> obj;

	Value() = default;
	static Value Null() { return Value(); }
	static Value Bool(bool v) { Value x; x.type = Type::Bool; x.b = v; return x; }
	static Value Number(double v) { Value x; x.type = Type::Number; x.n = v; return x; }
	static Value String(const std::string& v) { Value x; x.type = Type::String; x.s = v; return x; }
	static Value Array() { Value x; x.type = Type::Array; return x; }
	static Value Object() { Value x; x.type = Type::Object; return x; }

	bool IsNull() const { return type == Type::Null; }
	bool IsBool() const { return type == Type::Bool; }
	bool IsNumber() const { return type == Type::Number; }
	bool IsString() const { return type == Type::String; }
	bool IsArray() const { return type == Type::Array; }
	bool IsObject() const { return type == Type::Object; }

	// Object access
	bool Has(const std::string& key) const;
	const Value& Get(const std::string& key) const;   // returns static Null when missing
	Value& Get(const std::string& key);
	void Set(const std::string& key, Value v);
	void Set(const std::string& key, const std::string& v) { Set(key, String(v)); }
	void Set(const std::string& key, const char* v) { Set(key, std::string(v)); }
	void Set(const std::string& key, bool v) { Set(key, Bool(v)); }
	void Set(const std::string& key, int v) { Set(key, Number((double)v)); }

	// Serialization
	std::string Dump() const;
	// Parse: returns true on success, otherwise false with an error message.
	static bool Parse(const std::string& text, Value& out, std::string& err);
};

// Convenience factories
inline Value Object() { return Value::Object(); }
inline Value Array() { return Value::Array(); }

}