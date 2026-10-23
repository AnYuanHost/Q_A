// qa_cli.cpp —— 内核命令行（复刻 + 扩展）
//
// 复刻 Deubg_Test 的命令行行为（CMDPutHelloWorld / CMDPutLine / 缓冲区 A-B-C），
// 并接入内核插件宿主（plugin list / plugin run）与 KRS 统计。
//
// 用法：
//   qa_cli.exe                                   # 交互式
//   qa_cli.exe --demo                            # 跑一段演示脚本后退出
//   qa_cli.exe --script commands.txt             # 从文件执行命令
//   qa_cli.exe --krs <KRS> --plugins <dllDir>    # 指定 KRS 与插件目录
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include "qacmd.hpp"
#include "../plugin/qaplugin_host.hpp"

namespace fs = std::filesystem;

static std::string joinFrom(const std::vector<std::string>& a, size_t from) {
  std::string s;
  for (size_t i = from; i < a.size(); ++i) { if (i > from) s += " "; s += a[i]; }
  return s;
}

int main(int argc, char** argv) {
  std::string krs = "../../../Q_A_Test-master/KRS";
  std::string pluginsDir;
  std::string script;
  bool demo = false;

  for (int i = 1; i < argc; ++i) {
    std::string a = argv[i];
    if (a == "--krs" && i + 1 < argc) krs = argv[++i];
    else if (a == "--plugins" && i + 1 < argc) pluginsDir = argv[++i];
    else if (a == "--script" && i + 1 < argc) script = argv[++i];
    else if (a == "--demo") demo = true;
  }

  qa::PluginHost host(krs);
  int loaded = 0;
  if (!pluginsDir.empty()) loaded = host.loadDirectory(pluginsDir);

  auto cmdHello = []() { std::printf("Hello World\n"); std::fflush(stdout); };

  auto run = [&](const std::string& line) -> bool {
    auto args = qa::splitArgs(line);
    if (args.empty()) return true;
    const std::string& c = args[0];

    if (c == "quit" || c == "exit") return false;
    if (c == "help") {
      std::printf(
          "命令：\n"
          "  help                     显示帮助\n"
          "  hello                    CMDPutHelloWorld 复刻\n"
          "  echo <text>              CMDPutLine 复刻\n"
          "  buf A|B|C [--fast]       缓冲区测试（A 无换行 / B 带换行 / C 结尾无换行）\n"
          "  buf all [--fast]         完整复刻原程序时序\n"
          "  krs stats                统计 KRS 文件\n"
          "  plugin list              列出内核插件\n"
          "  plugin run <id> <cmd> [args]  调用内核插件命令\n"
          "  quit                     退出\n");
      return true;
    }
    if (c == "hello") { cmdHello(); return true; }
    if (c == "echo") { std::printf("%s\n", joinFrom(args, 1).c_str()); std::fflush(stdout); return true; }
    if (c == "buf") {
      bool fast = line.find("--fast") != std::string::npos;
      std::string which = args.size() > 1 ? args[1] : "all";
      if (which == "all") qa::bufReplica(fast);
      else qa::bufCase(which.empty() ? 'A' : which[0], fast);
      std::printf("\n");
      std::fflush(stdout);
      return true;
    }
    if (c == "krs" && args.size() > 1 && args[1] == "stats") {
      long long txt = 0, md = 0, bytes = 0;
      try {
        for (const auto& e : fs::recursive_directory_iterator(krs)) {
          if (!e.is_regular_file()) continue;
          const auto ext = e.path().extension().string();
          if (ext == ".txt") ++txt;
          else if (ext == ".md") ++md;
          bytes += static_cast<long long>(e.file_size());
        }
      } catch (...) { /* ignore */ }
      std::printf("KRS: %s\n  txt=%lld md=%lld bytes=%lld\n", krs.c_str(), txt, md, bytes);
      return true;
    }
    if (c == "plugin") {
      if (args.size() > 1 && args[1] == "list") {
        std::printf("%s\n", host.listJson().c_str());
        return true;
      }
      if (args.size() >= 4 && args[1] == "run") {
        std::string out = host.invoke(args[2], args[3], joinFrom(args, 4));
        std::printf("%s\n", out.c_str());
        return true;
      }
      std::printf("用法：plugin list | plugin run <id> <cmd> [args]\n");
      return true;
    }
    std::printf("未知命令：%s（输入 help 查看）\n", c.c_str());
    return true;
  };

  std::printf("=== Q_A 内核命令行（复刻） ===\n");
  std::printf("KRS: %s\n插件: %d 个（%s）\n输入 help 查看命令，quit 退出。\n\n",
              krs.c_str(), loaded, pluginsDir.empty() ? "未指定插件目录" : pluginsDir.c_str());

  if (demo) {
    const char* scripted[] = {
        "hello",
        "echo 这是 CMDPutLine 的复刻输出",
        "buf all --fast",
        "krs stats",
        "plugin list",
        "hello",
    };
    for (const char* s : scripted) { std::printf("Q_A> %s\n", s); run(s); }
    return 0;
  }

  if (!script.empty()) {
    std::ifstream in(script);
    std::string line;
    bool cont = true;
    while (cont && qa::readLine(in, line)) {
      if (!line.empty() && line[0] == '#') continue;
      std::printf("Q_A> %s\n", line.c_str());
      cont = run(line);
    }
    return cont ? 0 : 0;
  }

  std::string line;
  for (;;) {
    std::printf("Q_A> ");
    std::fflush(stdout);
    if (!qa::readLine(std::cin, line)) break;
    if (!run(line)) break;
  }
  return 0;
}
