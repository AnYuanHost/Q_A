// qacmd.hpp —— 命令行基础（行读取 / 参数切分 / 缓冲区 A-B-C 复刻）
#pragma once

#include <cstdio>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

namespace qa {

/** 读一行：剥离 \r；返回 false 表示 EOF（与"空行"区分） */
inline bool readLine(std::istream& in, std::string& out) {
  if (!std::getline(in, out)) return false;
  if (!out.empty() && out.back() == '\r') out.pop_back();
  return true;
}

/** 按空白切分参数 */
inline std::vector<std::string> splitArgs(const std::string& line) {
  std::vector<std::string> out;
  std::istringstream is(line);
  std::string t;
  while (is >> t) out.push_back(t);
  return out;
}

/**
 * 复刻 Deubg_Test/buf.obj 的命令行缓冲区测试：
 *   printf("A-no-newline");            // 不换行、不 flush
 *   Sleep(3000);
 *   printf("\nB-with-newline\n");      // 前置换行 + 结尾换行
 *   fflush(stdout);
 *   Sleep(3000);
 *   printf("C-no-newline-end");        // 结尾不换行
 *   Sleep(2000);
 *
 * 观察点：
 *   - 控制台（行缓冲）下，A 会在 B 的前置换行处出现；
 *   - 重定向到文件（块缓冲）下，A 要等到 fflush 才落盘；
 *   - C 在进程退出时由 CRT 自动 flush。
 */
inline void bufCase(char which, bool fast) {
  const int d1 = fast ? 0 : 3000;
  const int d2 = fast ? 0 : 3000;
  const int d3 = fast ? 0 : 2000;
#ifdef _WIN32
  const auto sleepMs = [](int ms) { if (ms > 0) Sleep(static_cast<DWORD>(ms)); };
#else
  const auto sleepMs = [](int) {};
#endif

  switch (which) {
    case 'A':
      // 原版：不换行、不 flush（留在缓冲区）
      std::printf("A-no-newline");
      sleepMs(d1);
      break;
    case 'B':
      // 原版：前置换行 + 结尾换行 + 显式 fflush
      std::printf("\nB-with-newline\n");
      std::fflush(stdout);
      sleepMs(d2);
      break;
    case 'C':
      // 原版：结尾无换行，进程退出时由 CRT flush
      std::printf("C-no-newline-end");
      sleepMs(d3);
      break;
    default:
      std::printf("[buf] unknown case %c (expected A/B/C)\n", which);
      break;
  }
}

/** 完整复刻原程序的时序（A → B → C） */
inline void bufReplica(bool fast) {
  bufCase('A', fast);
  bufCase('B', fast);
  bufCase('C', fast);
}

}  // namespace qa
