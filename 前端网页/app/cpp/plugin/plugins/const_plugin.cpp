// const_plugin.cpp —— 内核插件示例：常数预处理
// 导出命令：expand（入参为 .lan 文本，返回展开后的节点序列 + .pi）
#include <sstream>
#include <string>

#include "../qaplugin.hpp"
#include "../../qaconst.hpp"

namespace {
qa::HostApi* g_host = nullptr;
std::string g_out;

std::string esc(const std::string& s) {
  std::ostringstream o;
  for (char c : s) {
    switch (c) {
      case '"': o << "\\\""; break;
      case '\\': o << "\\\\"; break;
      case '\n': o << "\\n"; break;
      case '\r': o << "\\r"; break;
      case '\t': o << "\\t"; break;
      default:
        if (static_cast<unsigned char>(c) < 0x20) o << ' ';
        else o << c;
    }
  }
  return o.str();
}

const char* cmdExpand(const char* argsJson) {
  auto r = qa::expandConstants(argsJson ? argsJson : "");
  std::ostringstream o;
  o << "{\"ok\":true,\"data\":{\"lan\":\"" << esc(r.lan) << "\",\"piCount\":" << r.pi.size()
    << ",\"warningCount\":" << r.warnings.size() << ",\"pi\":[";
  for (size_t i = 0; i < r.pi.size(); ++i) { if (i) o << ","; o << "\"" << esc(r.pi[i]) << "\""; }
  o << "]}}";
  g_out = o.str();
  if (g_host && g_host->emit) g_host->emit(g_host->user, "const.expanded", "{\"ok\":true}");
  return g_out.c_str();
}

const char* cmdInfo(const char*) {
  g_out = "{\"ok\":true,\"data\":{\"id\":\"const\",\"kernel\":true,\"capability\":\"constant-expansion\"}}";
  return g_out.c_str();
}

class ConstPlugin : public qa::IPlugin {
 public:
  qa::PluginInfo info() const override {
    return {"const", "常数预处理", "0.1.0", "把 const Name = N; 展开为节点序列 + .pi（内核侧）"};
  }
  bool onLoad(qa::HostApi* host) override {
    g_host = host;
    if (host && host->log) host->log(host->user, "const plugin loaded");
    return true;
  }
  void onUnload() override { g_host = nullptr; }
  std::vector<qa::CommandDef> commands() override {
    return {{"expand", "展开常数", cmdExpand}, {"info", "插件信息", cmdInfo}};
  }
};
}  // namespace

QA_PLUGIN_EXPORT qa::IPlugin* CreatePlugin() { return new ConstPlugin(); }
QA_PLUGIN_EXPORT void DestroyPlugin(qa::IPlugin* p) { delete p; }
