# Q_A 服务包 · 安装与运行

## 1. 环境要求

| 依赖 | 要求 |
|---|---|
| 操作系统 | Windows 10/11 (x64) |
| Node.js | >= v18（前端网页服务器需要；本包已用 v24 验证） |
| 其他 | 无（内核程序为原生 exe，无需运行时） |

## 2. 快速开始

解压后进入包根目录，双击 `scripts\全部启动.cmd`：

- 自动启动内核服务窗口（`Service_Base.exe --daemon`）
- 自动启动前端网页窗口（`node server\server.js`，KERNEL_MODE=service）
- 自动打开浏览器 `http://localhost:3789`

### 手动分步启动

```cmd
rem 终端 1：内核服务
scripts\1-启动内核服务.cmd

rem 终端 2：前端网页
scripts\2-启动前端网页.cmd
```

### 验证内核在线

- 浏览器进入「内核检视」（Inspect）页，底部应显示 `数据源：内核服务（inspect.snapshot）`
- 或命令行：`curl http://localhost:3789/api/v1/status` → `kernelAlive: true`

## 3. 停止

- 内核服务：`scripts\停止内核服务.cmd`（或关闭其窗口）
- 前端网页：关闭 node 窗口，或 `taskkill /F /IM node.exe`

## 4. 目录说明

```
Q_A_Service\
  x64\Release\Service_Base.exe   内核服务进程（--daemon 服务模式；无参=回环自检）
  x64\Debug\*.dll                内核插件库（引擎装载用）
  KRS\                           知识库数据（KRS_Base / Service_KRS / Data\KRS_Solution 脚本）
  KRS\Service_Exchange\          前后端文件交换目录（requests/ responses/）
  前端网页\app\                   前端服务器 + 页面（纯 Node，无 npm 依赖）
  scripts\                       启动/停止脚本
```

## 5. 服务协议

前后端经 `KRS\Service_Exchange\` 文件交换通信，详见仓库
`.devin/skills/kernel-service-protocol/SKILL.md`。

- 前端写 `requests\<seq>.req`（TLV 编码，魔数 QSRQ）
- 内核认领后写 `responses\<seq>.rsp`（魔数 QSRP）
- 已支持 op：`service.ping` / `service.echo` / `service.shutdown` / `inspect.snapshot`

## 6. 常见问题

- **页面显示 OFFLINE/静态快照**：内核服务未运行或交换目录不匹配；确认 `1-启动内核服务.cmd` 窗口有 `ServiceDaemon listening` 输出
- **端口占用**：`set PORT=3790` 后再启动前端；访问 `http://localhost:3790`
- **防火墙提示**：仅本机访问可保持默认阻止；端口 3789 走 127.0.0.1
