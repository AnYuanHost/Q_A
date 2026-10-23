// kbase_plugin.cpp —— 内核插件示例：知识库统计
// 命令：stats（KRS 目录 .txt/.md 数量与字节数）、list（前 N 个超索引文件）
#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

#include "../qaplugin.hpp"

namespace fs = std::filesystem;

namespace {
qa::HostApi* g_host = nullptr;
std::string g_out;

std::string esc(const std::string& s) {
  std::ostringstream o;
  for (char c : s) {
    if (c == '"' || c == '\\') o << '\\' << c;
    else if (c == '\n') o << "\\n";
    else o << c;
  }
  return o.str();
}

std::string krs() {
  return (g_host && g_host->krsPath) ? std::string(g_host->krsPath(g_host->user)) : std::string();
}

const char* cmdStats(const char*) {
  long long txt = 0, md = 0, bytes = 0;
  std::string base = krs();
  try {
    if (fs::exists(base)) {
      for (const auto& e : fs::recursive_directory_iterator(base)) {
        if (!e.is_regular_file()) continue;
        const auto ext = e.path().extension().string();
        if (ext == ".txt") ++txt;
        else if (ext == ".md") ++md;
        bytes += static_cast<long long>(e.file_size());
      }
    }
  } catch (...) { /* ignore */ }

  std::ostringstream o;
  o << "{\"ok\":true,\"data\":{\"krs\":\"" << esc(base) << "\",\"txt\":" << txt
    << ",\"md\":" << md << ",\"bytes\":" << bytes << "}}";
  g_out = o.str();
  return g_out.c_str();
}

const char* cmdList(const char* args) {
  int limit = 50;
  if (args && *args) { try { limit = std::stoi(args); } catch (...) { /* ignore */ } }

  std::ostringstream o;
  o << "{\"ok\":true,\"data\":{\"items\":[";
  int n = 0;
  try {
    for (const auto& e : fs::recursive_directory_iterator(krs())) {
      if (!e.is_regular_file() || e.path().extension() != ".txt") continue;
      if (n >= limit) break;
      if (n) o << ",";
      o << "{\"name\":\"" << esc(e.path().filename().string()) << "\",\"size\":"
        << static_cast<long long>(e.file_size()) << "}";
      ++n;
    }
  } catch (...) { /* ignore */ }
  o << "]}}";
  g_out = o.str();
  return g_out.c_str();
}

class KbasePlugin : public qa::IPlugin {
 public:
  qa::PluginInfo info() const override {
    return {"kbase", "知识库统计", "0.1.0", "统计 KRS 知识单元/知识域，列出超索引文件（内核侧）"};
  }
  bool onLoad(qa::HostApi* host) override {
    g_host = host;
    if (host && host->log) host->log(host->user, "kbase plugin loaded");
    return true;
  }
  void onUnload() override { g_host = nullptr; }
  std::vector<qa::CommandDef> commands() override {
    return {{"stats", "知识库统计", cmdStats}, {"list", "列出知识单元", cmdList}};
  }
};
}  // namespace

QA_PLUGIN_EXPORT qa::IPlugin* CreatePlugin() { return new KbasePlugin(); }
QA_PLUGIN_EXPORT void DestroyPlugin(qa::IPlugin* p) { delete p; }
