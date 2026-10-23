// buf_replica.cpp —— 忠实复刻 Deubg_Test/buf.obj 的命令行缓冲区测试
//
// 原程序（反汇编还原）：
//   printf("A-no-newline");
//   Sleep(3000);
//   printf("\nB-with-newline\n");
//   fflush(stdout);
//   Sleep(3000);
//   printf("C-no-newline-end");
//   Sleep(2000);
//
// 用法：
//   buf_replica.exe            # 原时序（3s/3s/2s）
//   buf_replica.exe --fast     # 不等待，便于自动化测试
//   buf_replica.exe --no-flush # 更贴近原版：A 之后不 flush（观察缓冲）
#include <string>

#include "qacmd.hpp"

int main(int argc, char** argv) {
  bool fast = false;
  for (int i = 1; i < argc; ++i) if (std::string(argv[i]) == "--fast") fast = true;
  qa::bufReplica(fast);
  return 0;
}
