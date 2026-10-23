// plugin_host_demo.cpp —— 内核插件宿主演示
//
// 功能：
//   1. 扫描目录加载插件 DLL（CreatePlugin/DestroyPlugin）
//   2. 注入 HostApi（KRS 路径 / 日志 / 事件）
//   3. 调用演示命令（status / stats / expand）
//   4. --serve 时通过 qacomm 暴露 /api/v1/*，供前端控制台接入
//
// 编译：cl /EHsc /std:c++17 /utf-8 plugin_host_demo.cpp /Fe:build\plugin_host_demo.exe
// 运行：build\plugin_host_demo.exe --krs ..\..\..\Q_A_Test-master\KRS --dir build
//       build\plugin_host_demo.exe ... --serve 3801
#include <iostream>
#include <string>

#include "../qacomm.hpp"
#include "qaplugin_host.hpp"

static std::string argValue(int argc, char** argv, const std::string& key, const std::string& def) {
  for (int i = 1; i + 1 < argc; ++i) if (key == argv[i]) return argv[i + 1];
  return def;
}

static std::string queryParam(const std::string& path, const std::string& key) {
  auto q = path.find('?');
  if (q == std::string::npos) return "";
  std::string qs = path.substr(q + 1);
  auto p = qs.find(key + "=");
  if (p == std::string::npos) return "";
  p += key.size() + 1;
  auto e = qs.find('&', p);
  return qs.substr(p, e == std::string::npos ? std::string::npos : e - p);
}

int main(int argc, char** argv) {
  std::string krs = argValue(argc, argv, "--krs", "../../../Q_A_Test-master/KRS");
  std::string dir = argValue(argc, argv, "--dir", "build");
  bool serve = false;
  int port = 3801;
  for (int i = 1; i < argc; ++i) {
    if (std::string(argv[i]) == "--serve") {
      serve = true;
      if (i + 1 < argc) port = std::atoi(argv[i + 1]);
    }
  }

  qa::PluginHost host(krs);
  host.setVerbose(true);
  int n = host.loadDirectory(dir);

  std::cout << "[host] loaded " << n << " plugin(s) from " << dir << "\n";
  std::cout << "[host] krs = " << krs << "\n";
  std::cout << "[host] plugins = " << host.listJson() << "\n\n";

  std::cout << "[demo] status.status  -> " << host.invoke("status", "status", "{}") << "\n";
  std::cout << "[demo] kbase.stats    -> " << host.invoke("kbase", "stats", "{}") << "\n";
  std::cout << "[demo] const.expand   -> "
            << host.invoke("const", "expand", "const Ten = 10;\n{\n}\n{\n}") << "\n\n";

  if (!serve) return 0;

  qa::HttpServer server;
  bool ok = server.start(port, [&host](const qa::Request& req) -> qa::Response {
    qa::Response res;
    if (req.path == "/api/v1/status") {
      res.body = qa::okJson("{\"mode\":\"kernel-plugin-host\",\"plugins\":" + std::to_string(host.plugins().size()) + "}");
      return res;
    }
    if (req.path == "/api/v1/plugins") {
      res.body = qa::okJson(host.listJson());
      return res;
    }
    if (req.path.rfind("/api/v1/plugins/command", 0) == 0) {
      std::string id = queryParam(req.path, "id");
      std::string cmd = queryParam(req.path, "cmd");
      res.body = host.invoke(id, cmd, req.body);
      return res;
    }
    res.status = 404;
    res.body = qa::errJson("not found");
    return res;
  });

  if (!ok) { std::cerr << "[host] http start failed\n"; return 1; }
  std::cout << "[host] serving http://127.0.0.1:" << port << "\n";
  std::cout << "       GET  /api/v1/status\n";
  std::cout << "       GET  /api/v1/plugins\n";
  std::cout << "       POST /api/v1/plugins/command?id=<plugin>&cmd=<command>\n";
  server.runLoop();
  return 0;
}
