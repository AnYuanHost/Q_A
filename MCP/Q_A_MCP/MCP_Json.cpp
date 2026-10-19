#include"MCP_Json.h"
#include <cctype>
#include <cstdio>
#include <cstdlib>

namespace mcpjson {

static const Value g_NullValue;

bool Value::Has(const std::string& key) const {
	for (const auto& kv : obj) {
		if (kv.first == key) return true;
	}
	return false;
}

const Value& Value::Get(const std::string& key) const {
	for (const auto& kv : obj) {
		if (kv.first == key) return kv.second;
	}
	return g_NullValue;
}

Value& Value::Get(const std::string& key) {
	if (type != Type::Object) { obj.clear(); type = Type::Object; }
	for (auto& kv : obj) {
		if (kv.first == key) return kv.second;
	}
	obj.push_back(std::make_pair(key, Value::Null()));
	return obj.back().second;
}

void Value::Set(const std::string& key, Value v) {
	if (type != Type::Object) { obj.clear(); type = Type::Object; }
	for (auto& kv : obj) {
		if (kv.first == key) { kv.second = std::move(v); return; }
	}
	obj.push_back(std::make_pair(key, std::move(v)));
}

// ---------------- Serialization ----------------

static void AppendEscaped(const std::string& s, std::string& out) {
	out += '"';
	for (char c : s) {
		switch (c) {
		case '"': out += "\\\""; break;
		case '\\': out += "\\\\"; break;
		case '\n': out += "\\n"; break;
		case '\r': out += "\\r"; break;
		case '\t': out += "\\t"; break;
		default:
			if ((unsigned char)c < 0x20) {
				char buf[8];
				std::snprintf(buf, sizeof(buf), "\\u%04x", (unsigned char)c);
				out += buf;
			} else {
				out += c;
			}
		}
	}
	out += '"';
}

static void DumpRec(const Value& v, std::string& out) {
	switch (v.type) {
	case Type::Null: out += "null"; break;
	case Type::Bool: out += v.b ? "true" : "false"; break;
	case Type::Number: {
		char buf[64];
		if (v.n == (long long)v.n) {
			std::snprintf(buf, sizeof(buf), "%lld", (long long)v.n);
		} else {
			std::snprintf(buf, sizeof(buf), "%g", v.n);
		}
		out += buf;
		break;
	}
	case Type::String: AppendEscaped(v.s, out); break;
	case Type::Array: {
		out += '[';
		for (size_t i = 0; i < v.arr.size(); i++) {
			if (i) out += ',';
			DumpRec(v.arr[i], out);
		}
		out += ']';
		break;
	}
	case Type::Object: {
		out += '{';
		for (size_t i = 0; i < v.obj.size(); i++) {
			if (i) out += ',';
			AppendEscaped(v.obj[i].first, out);
			out += ':';
			DumpRec(v.obj[i].second, out);
		}
		out += '}';
		break;
	}
	}
}

std::string Value::Dump() const {
	std::string out;
	DumpRec(*this, out);
	return out;
}

// ---------------- Parsing ----------------

namespace {

class Parser {
public:
	const std::string& text;
	size_t pos = 0;
	std::string err;

	explicit Parser(const std::string& t) : text(t) {}

	void SkipWs() {
		while (pos < text.size() && std::isspace((unsigned char)text[pos])) pos++;
	}

	bool ParseValue(Value& out) {
		SkipWs();
		if (pos >= text.size()) { err = "unexpected end"; return false; }
		char c = text[pos];
		if (c == '{') return ParseObject(out);
		if (c == '[') return ParseArray(out);
		if (c == '"') return ParseString(out);
		if (c == 't' || c == 'f') return ParseBool(out);
		if (c == 'n') return ParseNull(out);
		if (c == '-' || std::isdigit((unsigned char)c)) return ParseNumber(out);
		err = std::string("unexpected char: ") + c;
		return false;
	}

	bool ParseObject(Value& out) {
		out = Value::Object();
		pos++; // {
		SkipWs();
		if (pos < text.size() && text[pos] == '}') { pos++; return true; }
		while (true) {
			SkipWs();
			if (pos >= text.size() || text[pos] != '"') { err = "expected key string"; return false; }
			std::string key;
			if (!ParseStringRaw(key)) return false;
			SkipWs();
			if (pos >= text.size() || text[pos] != ':') { err = "expected ':'"; return false; }
			pos++;
			Value val;
			if (!ParseValue(val)) return false;
			out.obj.push_back(std::make_pair(std::move(key), std::move(val)));
			SkipWs();
			if (pos >= text.size()) { err = "unterminated object"; return false; }
			if (text[pos] == ',') { pos++; continue; }
			if (text[pos] == '}') { pos++; return true; }
			err = "expected ',' or '}'";
			return false;
		}
	}

	bool ParseArray(Value& out) {
		out = Value::Array();
		pos++; // [
		SkipWs();
		if (pos < text.size() && text[pos] == ']') { pos++; return true; }
		while (true) {
			Value val;
			if (!ParseValue(val)) return false;
			out.arr.push_back(std::move(val));
			SkipWs();
			if (pos >= text.size()) { err = "unterminated array"; return false; }
			if (text[pos] == ',') { pos++; continue; }
			if (text[pos] == ']') { pos++; return true; }
			err = "expected ',' or ']'";
			return false;
		}
	}

	bool ParseString(Value& out) {
		std::string s;
		if (!ParseStringRaw(s)) return false;
		out = Value::String(std::move(s));
		return true;
	}

	bool ParseStringRaw(std::string& out) {
		if (pos >= text.size() || text[pos] != '"') { err = "expected '\"'"; return false; }
		pos++;
		out.clear();
		while (pos < text.size()) {
			char c = text[pos];
			if (c == '"') { pos++; return true; }
			if (c == '\\') {
				pos++;
				if (pos >= text.size()) { err = "bad escape"; return false; }
				char e = text[pos];
				switch (e) {
				case '"': out += '"'; break;
				case '\\': out += '\\'; break;
				case '/': out += '/'; break;
				case 'n': out += '\n'; break;
				case 'r': out += '\r'; break;
				case 't': out += '\t'; break;
				case 'b': out += '\b'; break;
				case 'f': out += '\f'; break;
				case 'u': {
					if (pos + 4 >= text.size()) { err = "bad unicode escape"; return false; }
					unsigned int cp = 0;
					for (int i = 1; i <= 4; i++) {
						char h = text[pos + i];
						cp <<= 4;
						if (h >= '0' && h <= '9') cp |= (h - '0');
						else if (h >= 'a' && h <= 'f') cp |= (h - 'a' + 10);
						else if (h >= 'A' && h <= 'F') cp |= (h - 'A' + 10);
						else { err = "bad unicode escape"; return false; }
					}
					pos += 4;
					// encode BMP code points as UTF-8
					if (cp < 0x80) out += (char)cp;
					else if (cp < 0x800) {
						out += (char)(0xC0 | (cp >> 6));
						out += (char)(0x80 | (cp & 0x3F));
					} else {
						out += (char)(0xE0 | (cp >> 12));
						out += (char)(0x80 | ((cp >> 6) & 0x3F));
						out += (char)(0x80 | (cp & 0x3F));
					}
					break;
				}
				default: err = "bad escape char"; return false;
				}
				pos++;
				continue;
			}
			out += c;
			pos++;
		}
		err = "unterminated string";
		return false;
	}

	bool ParseBool(Value& out) {
		if (text.compare(pos, 4, "true") == 0) { out = Value::Bool(true); pos += 4; return true; }
		if (text.compare(pos, 5, "false") == 0) { out = Value::Bool(false); pos += 5; return true; }
		err = "bad bool";
		return false;
	}

	bool ParseNull(Value& out) {
		if (text.compare(pos, 4, "null") == 0) { out = Value::Null(); pos += 4; return true; }
		err = "bad null";
		return false;
	}

	bool ParseNumber(Value& out) {
		size_t start = pos;
		if (pos < text.size() && text[pos] == '-') pos++;
		while (pos < text.size() && std::isdigit((unsigned char)text[pos])) pos++;
		if (pos < text.size() && text[pos] == '.') {
			pos++;
			while (pos < text.size() && std::isdigit((unsigned char)text[pos])) pos++;
		}
		if (pos < text.size() && (text[pos] == 'e' || text[pos] == 'E')) {
			pos++;
			if (pos < text.size() && (text[pos] == '+' || text[pos] == '-')) pos++;
			while (pos < text.size() && std::isdigit((unsigned char)text[pos])) pos++;
		}
		std::string num = text.substr(start, pos - start);
		out = Value::Number(std::atof(num.c_str()));
		return true;
	}
};

} // namespace

bool Value::Parse(const std::string& text, Value& out, std::string& err) {
	Parser p(text);
	if (!p.ParseValue(out)) {
		err = p.err;
		return false;
	}
	p.SkipWs();
	if (p.pos != text.size()) {
		err = "trailing content";
		return false;
	}
	return true;
}

}