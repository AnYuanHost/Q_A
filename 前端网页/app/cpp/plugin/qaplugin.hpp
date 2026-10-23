// qaplugin.hpp —— 内核插件 SDK（C++17）
//
// 插件 = 一个 DLL，导出 CreatePlugin / DestroyPlugin，实现 IPlugin：
//   - info()      元信息（id/名称/版本/描述）
//   - onLoad()    注册命令、订阅宿主能力
//   - commands()  命令表（名称/标题/执行函数）
//   - onUnload()  释放资源
//
// 宿主（qaplugin_host.hpp）负责 LoadLibrary、调用生命周期、路由命令；
// 插件通过 HostApi 访问内核路径、写日志、向前端推送事件。
#pragma once

#include <string>
#include <vector>

namespace qa {

/** 宿主提供给插件的能力（函数指针 + user 上下文，避免跨 DLL 传 C++ 对象） */
struct HostApi {
  void* user = nullptr;
  /** 内核 KRS 数据目录（由宿主注入） */
  const char* (*krsPath)(void* user) = nullptr;
  /** 写日志 */
  void (*log)(void* user, const char* msg) = nullptr;
  /** 向前端推送事件（topic + JSON 字符串） */
  bool (*emit)(void* user, const char* topic, const char* payloadJson) = nullptr;
};

struct PluginInfo {
  const char* id;
  const char* name;
  const char* version;
  const char* description;
};

struct CommandDef {
  const char* name;
  const char* title;
  /** 入参/出参均为 JSON 字符串；返回的指针需在插件存活期内有效 */
  const char* (*run)(const char* argsJson);
};

class IPlugin {
 public:
  virtual ~IPlugin() = default;
  virtual PluginInfo info() const = 0;
  virtual bool onLoad(HostApi* host) = 0;
  virtual void onUnload() = 0;
  virtual std::vector<CommandDef> commands() = 0;
};

using CreatePluginFn = IPlugin* (*)();
using DestroyPluginFn = void (*)(IPlugin*);

}  // namespace qa

#define QA_PLUGIN_EXPORT extern "C" __declspec(dllexport)
