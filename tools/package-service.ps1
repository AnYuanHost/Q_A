# Q_A 服务包打包脚本
# 用法: powershell -ExecutionPolicy Bypass -File tools\package-service.ps1 [-OutDir dist]
# 产物: dist\Q_A_Service\ 目录 + dist\Q_A_Service-<日期>.zip
# 布局约定（硬编码相对路径要求）：
#   x64\Release\Service_Base.exe  → ..\.. = 包根（守护进程自锚定 exe 目录）
#   KRS\                          → 包根下一级（Intentionality_Manager: ..\..\KRS\KRS_Base）
#   前端网页\app\                  → server/service-exchange.js 上溯三级 = 包根
param([string]$OutDir = "dist")

$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot          # 仓库根 Q_A
$Pkg  = Join-Path $Root "$OutDir\Q_A_Service"
$Zip  = Join-Path $Root "$OutDir\Q_A_Service-$(Get-Date -Format yyyyMMdd-HHmm).zip"

if (Test-Path $Pkg) { Remove-Item $Pkg -Recurse -Force }
New-Item -ItemType Directory -Force -Path $Pkg | Out-Null

function Copy-Tree($Src, $Dst) {
    $s = Join-Path $Root $Src; $d = Join-Path $Pkg $Dst
    New-Item -ItemType Directory -Force -Path $d | Out-Null
    Copy-Item "$s\*" $d -Recurse -Force
    Write-Host "  + $Src -> $Dst"
}

Write-Host "== 内核程序 (x64\Release exe + x64\Debug 插件 dll) =="
New-Item -ItemType Directory -Force -Path "$Pkg\x64\Release", "$Pkg\x64\Debug" | Out-Null
foreach ($exe in 'Service_Base.exe','Bootstrap_Base.exe','Constant_Base.exe','Q_A_Start.exe') {
    $f = Join-Path $Root "x64\Release\$exe"
    if (Test-Path $f) { Copy-Item $f "$Pkg\x64\Release\"; Write-Host "  + $exe" }
}
foreach ($dll in 'Service_Base.dll','Bootstrap_Base.dll','Constant_Base.dll') {
    $f = Join-Path $Root "x64\Debug\$dll"
    if (Test-Path $f) { Copy-Item $f "$Pkg\x64\Debug\"; Write-Host "  + $dll (插件)" }
}

Write-Host "== KRS 数据 =="
foreach ($d in 'KRS_Base','Service_KRS','Constant_KRS','Bootstrap_KRS') { Copy-Tree "KRS\$d" "KRS\$d" }
foreach ($d in 'KRS_Solution','KRS_Base','KRS_Base_Adam','KRS_Base_Eve','Obsidian') { Copy-Tree "KRS\Data\$d" "KRS\Data\$d" }
New-Item -ItemType Directory -Force -Path "$Pkg\KRS\Service_Exchange\requests", "$Pkg\KRS\Service_Exchange\responses" | Out-Null
Write-Host "  + KRS\Service_Exchange (空交换目录)"

Write-Host "== 前端 =="
foreach ($d in 'server','web','plugins','data') { Copy-Tree "前端网页\app\$d" "前端网页\app\$d" }
Copy-Item (Join-Path $Root '前端网页\app\README.md') "$Pkg\前端网页\app\" -Force

Write-Host "== 启动脚本 =="
$ScriptDir = "$Pkg\scripts"
New-Item -ItemType Directory -Force -Path $ScriptDir | Out-Null

@'
@echo off
rem 启动 Q_A 内核服务（请求认领/响应循环）
cd /d "%~dp0..\x64\Release"
Service_Base.exe --daemon
'@ | Out-File "$ScriptDir\1-启动内核服务.cmd" -Encoding ascii

@'
@echo off
rem 启动前端网页服务（service 模式：经 Service_Exchange 文件协议直连内核）
cd /d "%~dp0..\前端网页\app"
set KERNEL_MODE=service
node server\server.js
'@ | Out-File "$ScriptDir\2-启动前端网页.cmd" -Encoding ascii

@'
@echo off
rem 一键启动：内核服务 + 前端网页（两个独立窗口）
start "Q_A Kernel Service" /min cmd /k "%~dp01-启动内核服务.cmd"
timeout /t 2 /nobreak >nul
start "Q_A Web Server" /min cmd /k "%~dp02-启动前端网页.cmd"
timeout /t 2 /nobreak >nul
start http://localhost:3789
'@ | Out-File "$ScriptDir\全部启动.cmd" -Encoding ascii

@'
@echo off
taskkill /F /IM Service_Base.exe 2>nul
echo 内核服务已停止
'@ | Out-File "$ScriptDir\停止内核服务.cmd" -Encoding ascii

Write-Host "  + scripts\*.cmd"

Write-Host "== INSTALL.md =="
@'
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
'@ | Out-File "$Pkg\INSTALL.md" -Encoding utf8

Write-Host "== 压缩 =="
Compress-Archive -Path $Pkg -DestinationPath $Zip -Force
$MB = [math]::Round((Get-Item $Zip).Length / 1MB, 1)
Write-Host ""
Write-Host "完成: $Pkg"
Write-Host "压缩: $Zip ($MB MB)"
