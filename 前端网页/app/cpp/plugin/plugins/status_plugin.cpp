// status_plugin.cpp —— 内核插件示例：状态上报
// 命令：status（返回插件/内核信息）；加载时向前端推送 plugin-loaded 事件
#include <sstream>
#include <string>

#include "../qaplugin.hpp"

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

const char* cmdStatus(const char*) {
  std::string krs = (g_host && g_host->krsPath) ? g_host->krsPath(g_host->user) : "";
  std::ostringstream o;
  o << "{\"ok\":true,\"data\":{\"plugin\":\"status\",\"kernelLinked\":true,\"krs\":\"" << esc(krs)
    << "\",\"time\":\"" << __DATE__ << " " << __TIME__ << "\"}}";
  g_out = o.str();
  return g_out.c_str();
}

class StatusPlugin : public qa::IPlugin {
 public:
  qa::PluginInfo info() const override {
    return {"status", "状态上报", "0.1.0", "向内核/前端上报运行状态与 KRS 路径（内核侧）"};
  }
  bool onLoad(qa::HostApi* host) override {
    g_host = host;
    if (host && host->log) host->log(host->user, "status plugin loaded");
    if (host && host->emit) host->emit(host->user, "plugin-loaded", "{\"plugin\":\"status\"}");
    return true;
  }
  void onUnload() override { g_host = nullptr; }
  std::vector<qa::CommandDef> commands() override { return {{"status", "上报状态", cmdStatus}}; }
};
}  // namespace

QA_PLUGIN_EXPORT qa::IPlugin* CreatePlugin() { return new StatusPlugin(); }
QA_PLUGIN_EXPORT void DestroyPlugin(qa::IPlugin* p) { delete p; }
