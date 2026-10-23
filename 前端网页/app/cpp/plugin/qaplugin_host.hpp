// qaplugin_host.hpp —— 内核插件宿主（Windows / C++17）
//
// 职责：
//   - 扫描目录加载插件 DLL（LoadLibrary + CreatePlugin）
//   - 注入 HostApi（KRS 路径 / 日志 / 事件）
//   - 路由命令：invoke(pluginId, command, argsJson)
//   - 输出插件清单 JSON（供前端/演示）
#pragma once

#include <windows.h>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "qaplugin.hpp"

namespace qa {

struct LoadedPlugin {
  HMODULE mod = nullptr;
  IPlugin* plugin = nullptr;
  DestroyPluginFn destroy = nullptr;
  std::string path;
  PluginInfo info{};
  std::vector<CommandDef> commands;
};

inline std::string jsonEscapeStr(const std::string& s) {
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

class PluginHost {
 public:
  explicit PluginHost(std::string krsPath) : krsPath_(std::move(krsPath)) {
    api_.user = this;
    api_.krsPath = &PluginHost::thunkKrsPath;
    api_.log = &PluginHost::thunkLog;
    api_.emit = &PluginHost::thunkEmit;
  }

  /** 加载单个 DLL；失败返回 false */
  bool load(const std::string& dllPath) {
    HMODULE mod = LoadLibraryA(dllPath.c_str());
    if (!mod) { log("LoadLibrary failed: " + dllPath); return false; }

    auto create = reinterpret_cast<CreatePluginFn>(GetProcAddress(mod, "CreatePlugin"));
    auto destroy = reinterpret_cast<DestroyPluginFn>(GetProcAddress(mod, "DestroyPlugin"));
    if (!create || !destroy) { log("missing CreatePlugin/DestroyPlugin: " + dllPath); FreeLibrary(mod); return false; }

    IPlugin* p = create();
    if (!p) { log("CreatePlugin returned null: " + dllPath); FreeLibrary(mod); return false; }
    if (!p->onLoad(&api_)) { log("onLoad failed: " + dllPath); destroy(p); FreeLibrary(mod); return false; }

    LoadedPlugin lp;
    lp.mod = mod; lp.plugin = p; lp.destroy = destroy; lp.path = dllPath;
    lp.info = p->info();
    lp.commands = p->commands();
    plugins_.push_back(std::move(lp));
    return true;
  }

  /** 扫描目录下所有 .dll */
  int loadDirectory(const std::string& dir) {
    int n = 0;
    try {
      for (const auto& e : std::filesystem::directory_iterator(dir)) {
        if (!e.is_regular_file()) continue;
        if (e.path().extension() != ".dll") continue;
        if (load(e.path().string())) ++n;
      }
    } catch (const std::exception& e) {
      log(std::string("scan dir failed: ") + e.what());
    }
    return n;
  }

  void unloadAll() {
    for (auto& p : plugins_) {
      if (p.plugin) { p.plugin->onUnload(); if (p.destroy) p.destroy(p.plugin); }
      if (p.mod) FreeLibrary(p.mod);
    }
    plugins_.clear();
  }

  ~PluginHost() { unloadAll(); }

  const std::vector<LoadedPlugin>& plugins() const { return plugins_; }
  const std::string& krsPath() const { return krsPath_; }
  const std::vector<std::pair<std::string, std::string>>& events() const { return events_; }

  /** 调用插件命令；未找到返回错误 JSON */
  std::string invoke(const std::string& id, const std::string& command, const std::string& args) {
    for (const auto& p : plugins_) {
      if (id != p.info.id) continue;
      for (const auto& c : p.commands) {
        if (command == c.name) {
          const char* r = c.run(args.c_str());
          return r ? std::string(r) : std::string("{\"ok\":false,\"error\":\"plugin returned null\"}");
        }
      }
      return "{\"ok\":false,\"error\":\"command not found\"}";
    }
    return "{\"ok\":false,\"error\":\"plugin not found\"}";
  }

  std::string listJson() const {
    std::ostringstream o;
    o << "[";
    for (size_t i = 0; i < plugins_.size(); ++i) {
      const auto& p = plugins_[i];
      if (i) o << ",";
      o << "{\"id\":\"" << jsonEscapeStr(p.info.id) << "\",\"name\":\"" << jsonEscapeStr(p.info.name)
        << "\",\"version\":\"" << jsonEscapeStr(p.info.version) << "\",\"description\":\""
        << jsonEscapeStr(p.info.description) << "\",\"file\":\"" << jsonEscapeStr(p.path) << "\",\"commands\":[";
      for (size_t j = 0; j < p.commands.size(); ++j) {
        if (j) o << ",";
        o << "{\"name\":\"" << jsonEscapeStr(p.commands[j].name) << "\",\"title\":\"" << jsonEscapeStr(p.commands[j].title) << "\"}";
      }
      o << "]}";
    }
    o << "]";
    return o.str();
  }

  void log(const std::string& msg) {
    logs_.push_back(msg);
    if (verbose_) OutputDebugStringA(("[qaplugin] " + msg + "\n").c_str());
  }
  void setVerbose(bool v) { verbose_ = v; }
  const std::vector<std::string>& logs() const { return logs_; }

 private:
  std::string krsPath_;
  HostApi api_{};
  std::vector<LoadedPlugin> plugins_;
  std::vector<std::pair<std::string, std::string>> events_;
  std::vector<std::string> logs_;
  bool verbose_ = false;

  static const char* thunkKrsPath(void* u) { return static_cast<PluginHost*>(u)->krsPath_.c_str(); }
  static void thunkLog(void* u, const char* msg) { static_cast<PluginHost*>(u)->log(msg ? msg : ""); }
  static bool thunkEmit(void* u, const char* topic, const char* payload) {
    static_cast<PluginHost*>(u)->events_.emplace_back(topic ? topic : "", payload ? payload : "null");
    return true;
  }
};

}  // namespace qa
