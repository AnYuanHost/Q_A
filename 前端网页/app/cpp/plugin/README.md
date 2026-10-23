# 内核插件（C++ DLL）

***

这是**系统内核侧**的插件体系：插件编译为 DLL，由宿主进程加载，与内核同进程运行；宿主通过 HTTP 把插件能力暴露给前端控制台。

> 与 `app/plugins/`（前端生态侧的"扩展面板"）不同——这里的插件跑在**内核侧**，可以直接访问 KRS、调用内核库、参与启动流程。

***

## 1. 目录

```text
app/cpp/plugin/
├── qaplugin.hpp           插件 SDK（IPlugin / HostApi / CommandDef）
├── qaplugin_host.hpp      宿主（LoadLibrary / 生命周期 / 命令路由 / 事件）
├── plugin_host_demo.cpp   宿主演示（--serve 时提供 HTTP）
├── plugins/
│   ├── const_plugin.cpp   常数预处理（expand）
│   ├── kbase_plugin.cpp   知识库统计（stats / list）
│   └── status_plugin.cpp  状态上报（status）
├── build.ps1              一键编译（VS2026）
└── build/                 产物（3 个 DLL + 宿主 exe）
```

## 2. 插件接口

```cpp
class IPlugin {
 public:
  virtual PluginInfo info() const = 0;
  virtual bool onLoad(HostApi* host) = 0;
  virtual void onUnload() = 0;
  virtual std::vector<CommandDef> commands() = 0;
};
```

- 导出：`CreatePlugin()` / `DestroyPlugin(IPlugin*)`（`QA_PLUGIN_EXPORT`）
- 命令：`{ name, title, const char* (*run)(const char* argsJson) }`，入参/出参均为 JSON 字符串
- 宿主能力 `HostApi`：`krsPath()`、`log()`、`emit(topic, payloadJson)`

## 3. 写一个新插件（最小）

```cpp
#include "../qaplugin.hpp"

namespace {
qa::HostApi* g_host = nullptr;
std::string g_out;

const char* cmdHello(const char*) {
  g_out = "{\"ok\":true,\"data\":{\"msg\":\"hello from kernel\"}}";
  return g_out.c_str();
}

class HelloPlugin : public qa::IPlugin {
 public:
  qa::PluginInfo info() const override { return {"hello", "示例插件", "0.1.0", "最小内核插件"}; }
  bool onLoad(qa::HostApi* h) override { g_host = h; return true; }
  void onUnload() override { g_host = nullptr; }
  std::vector<qa::CommandDef> commands() override { return {{"hello", "打招呼", cmdHello}}; }
};
}
QA_PLUGIN_EXPORT qa::IPlugin* CreatePlugin() { return new HelloPlugin(); }
QA_PLUGIN_EXPORT void DestroyPlugin(qa::IPlugin* p) { delete p; }
```

## 4. 编译

```powershell
powershell -ExecutionPolicy Bypass -File build.ps1
```

等价命令（VS2026 x64 开发者命令行）：

```text
cl /nologo /EHsc /std:c++17 /utf-8 /LD plugins\const_plugin.cpp  /Fe:build\const_plugin.dll
cl /nologo /EHsc /std:c++17 /utf-8 /LD plugins\kbase_plugin.cpp  /Fe:build\kbase_plugin.dll
cl /nologo /EHsc /std:c++17 /utf-8 /LD plugins\status_plugin.cpp /Fe:build\status_plugin.dll
cl /nologo /EHsc /std:c++17 /utf-8 plugin_host_demo.cpp /Fe:build\plugin_host_demo.exe
```

> 必须 `/utf-8`（源文件 UTF-8 无 BOM）。

## 5. 运行

```powershell
# 列出插件并调用演示命令
build\plugin_host_demo.exe --krs ..\..\..\Q_A_Test-master\KRS --dir build

# 作为 HTTP 宿主（供控制台接入）
build\plugin_host_demo.exe --krs ..\..\..\Q_A_Test-master\KRS --dir build --serve 3801
```

HTTP 端点：

| 方法 | 路径 | 说明 |
|---|---|---|
| GET | `/api/v1/status` | 宿主状态 |
| GET | `/api/v1/plugins` | 插件清单 |
| POST | `/api/v1/plugins/command?id=<plugin>&cmd=<command>` | 执行命令（body 为参数） |

## 6. 接入控制台

```powershell
$env:KERNEL_ENDPOINT="http://127.0.0.1:3801"
node app\server\server.js
```

控制台「工作区 → 库 → **内核插件**」面板会列出插件并可直接调用命令（后端 `/api/v1/kernel/plugins` 转发）。

## 7. 生命周期与约定

1. 宿主 `LoadLibrary` → `CreatePlugin()` → `onLoad(host)`；
2. 宿主按 `pluginId + command` 路由；
3. 卸载：`onUnload()` → `DestroyPlugin()` → `FreeLibrary`；
4. 命令返回的 `const char*` 需在插件存活期内有效（示例用静态 `std::string`）；
5. 插件间不直接互调（保持隔离），需要协作时通过宿主或事件。

## 8. 已实现插件

| 插件 | 命令 | 说明 |
|---|---|---|
| `const` | `expand` / `info` | `const X = N` → 节点序列 + `.pi`（复用 `qaconst.hpp`） |
| `kbase` | `stats` / `list` | 统计 KRS 的 `.txt` / `.md` 与字节数，列出超索引文件 |
| `status` | `status` | 上报 KRS 路径与构建时间；加载时 emit `plugin-loaded` |
