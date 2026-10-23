# 内核命令行（复刻 + 扩展）

***

复刻 `运行快照\Deubg_Test\buf.obj` 里的**命令行缓冲行为**，并扩展成一个可用的内核 CLI（可直接调用内核插件）。

***

## 1. 复刻对象（反汇编还原）

`buf.obj` 的 `main` 逻辑：

```c
printf("A-no-newline");        // 不换行、不 flush
Sleep(3000);
printf("\nB-with-newline\n");  // 前置换行 + 结尾换行
fflush(stdout);
Sleep(3000);
printf("C-no-newline-end");    // 结尾不换行
Sleep(2000);
return 0;
```

精确字节（`.rdata`）：

| 偏移 | 内容 |
|---|---|
| 0x00 | `A-no-newline\0` |
| 0x10 | `\nB-with-newline\n\0` |
| 0x28 | `C-no-newline-end\0` |

**观察点**：

- 控制台（行缓冲）下，`A` 会在 `B` 的前置换行处出现；
- 重定向到文件（块缓冲）下，`A` 要等 `fflush` 才落盘；
- `C` 在进程退出时由 CRT 自动 flush。

## 2. 复刻实现

`buf_replica.exe` —— 与原程序同样的字符串、同样的顺序、同样的 flush 时机。

```powershell
buf_replica.exe           # 原时序（3s / 3s / 2s）
buf_replica.exe --fast    # 不等待，便于自动化
```

输出（`--fast`，JSON 表示）：

```text
"A-no-newline\r\nB-with-newline\r\nC-no-newline-end"
```

## 3. 扩展：`qa_cli.exe`

在复刻基础上提供真正可用的命令行：

```powershell
qa_cli.exe                                  # 交互式
qa_cli.exe --demo                           # 演示脚本
qa_cli.exe --script commands.txt            # 从文件执行
qa_cli.exe --krs <KRS> --plugins <dll目录>  # 指定 KRS 与内核插件
```

| 命令 | 说明 |
|---|---|
| `help` | 帮助 |
| `hello` | `CMDPutHelloWorld` 复刻（输出 Hello World） |
| `echo <text>` | `CMDPutLine` 复刻 |
| `buf A\|B\|C [--fast]` | 单个缓冲区用例 |
| `buf all [--fast]` | 完整复刻原程序时序 |
| `krs stats` | 统计 KRS 的 txt/md/字节数 |
| `plugin list` | 列出内核插件（C++ DLL） |
| `plugin run <id> <cmd> [args]` | 调用内核插件命令 |
| `quit` / `exit` | 退出 |

## 4. 构建

```powershell
powershell -ExecutionPolicy Bypass -File build.ps1
```

等价命令（VS2026 x64 开发者命令行）：

```text
cl /nologo /EHsc /std:c++17 /utf-8 buf_replica.cpp /Fe:build\buf_replica.exe
cl /nologo /EHsc /std:c++17 /utf-8 qa_cli.cpp      /Fe:build\qa_cli.exe
```

> 必须 `/utf-8`（源文件 UTF-8 无 BOM）。

## 5. 实测

```text
Q_A> hello
Hello World
Q_A> buf all --fast
A-no-newline
B-with-newline
C-no-newline-end
Q_A> krs stats
KRS: ..\..\..\Q_A_Test-master\KRS
  txt=147 md=93 bytes=40529
Q_A> plugin run kbase stats
{"ok":true,"data":{"krs":"..\\..\\..\\Q_A_Test-master\\KRS","txt":147,"md":93,"bytes":40529}}
```

## 6. 文件

| 文件 | 说明 |
|---|---|
| `qacmd.hpp` | 行读取（剥离 `\r`、区分 EOF 与空行）、参数切分、A/B/C 复刻 |
| `buf_replica.cpp` | 原程序忠实复刻 |
| `qa_cli.cpp` | 交互式内核 CLI（接入 `qaplugin_host`） |
| `build.ps1` | 一键编译 |

## 7. 说明

- `buf.obj` 的换行/缓冲语义与 `CMDGetLine` / `CMDPutLine` 相关；本复刻**只还原命令行层**，不依赖预编译的 `I_O.lib`。
- `qa_cli` 的内核插件调用走 `qaplugin_host.hpp`（`LoadLibrary` + `IPlugin`），与 `app/cpp/plugin/` 一致。
