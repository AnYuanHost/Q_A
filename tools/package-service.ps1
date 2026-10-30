# Q_A Service package builder
# Usage: powershell -ExecutionPolicy Bypass -File tools\package-service.ps1 [-OutDir dist]
param([string]$OutDir = "dist", [string]$PkgName = "Q_A_Service",
      [switch]$Major, [switch]$Confirm)
# 版本规则（.devin/rules/packaging.md）：
#   小版本 = 日常迭代打包，dist/ 内仅保留最新 3 个；
#   大版本 = 仅显式要求并核验后，-Major -Confirm，输出到 dist/history/，不自动清理。
if ($Major -and -not $Confirm) { throw 'Major package requires -Confirm after user verification' }
if ($Major) { $OutDir = "$OutDir\history" }
$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
$Pkg  = Join-Path $Root "$OutDir\$PkgName"
$Zip  = Join-Path $Root "$OutDir\$PkgName-$(Get-Date -Format yyyyMMdd-HHmm).zip"
if (Test-Path $Pkg) { cmd /c "rmdir /s /q `"$Pkg`"" | Out-Null }
if (Test-Path $Pkg) { Remove-Item $Pkg -Recurse -Force }
New-Item -ItemType Directory -Force -Path $Pkg | Out-Null
function Copy-Tree($Src, $Dst) {
    $s = Join-Path $Root $Src; $d = Join-Path $Pkg $Dst
    New-Item -ItemType Directory -Force -Path $d | Out-Null
    Copy-Item "$s\*" $d -Recurse -Force
    Write-Host "  + $Src -> $Dst"
}
Write-Host "== Kernel binaries =="
New-Item -ItemType Directory -Force -Path "$Pkg\x64\Release", "$Pkg\x64\Debug" | Out-Null
foreach ($exe in 'Service_Base.exe','Bootstrap_Base.exe','Constant_Base.exe','Context_Base.exe','Q_A_Start.exe') {
    $f = Join-Path $Root "x64\Release\$exe"; if (Test-Path $f) { Copy-Item $f "$Pkg\x64\Release\"; Write-Host "  + $exe" } }
foreach ($dll in 'Service_Base.dll','Bootstrap_Base.dll','Constant_Base.dll','Context_Base.dll','Workshop_Base.dll') {
    $f = Join-Path $Root "x64\Debug\$dll"; if (Test-Path $f) { Copy-Item $f "$Pkg\x64\Debug\"; Write-Host "  + $dll" } }
Write-Host "== KRS data =="
Get-ChildItem (Join-Path $Root 'KRS') -Directory |
  Where-Object { $_.Name -notin @('Data','Service_Exchange','Service_Exchange_Test','_snapshots','Test_KRS') } |
  ForEach-Object { Copy-Tree "KRS\$($_.Name)" "KRS\$($_.Name)" }
foreach ($d in 'KRS_Solution') { Copy-Tree "KRS\Data\$d" "KRS\Data\$d" }
New-Item -ItemType Directory -Force -Path "$Pkg\KRS\Service_Exchange\requests", "$Pkg\KRS\Service_Exchange\responses" | Out-Null
Write-Host "  + KRS\Service_Exchange (empty)"
Write-Host "== Frontend (locate dir containing app\server\server.js) =="
$AppSrc = Get-ChildItem $Root -Directory | Where-Object { Test-Path (Join-Path $_.FullName 'app\server\server.js') } | Select-Object -First 1 -ExpandProperty FullName
if (-not $AppSrc) { throw 'frontend app dir not found under repo root' }
$AppSrc = Join-Path $AppSrc 'app'
foreach ($d in 'server','web','plugins','data') {
    $dst = Join-Path $Pkg "webapp\app\$d"; New-Item -ItemType Directory -Force -Path $dst | Out-Null
    robocopy (Join-Path $AppSrc $d) $dst /E /NFL /NDL /NJH /NJS /XD sandbox node_modules .git /XF *.log server-port.txt tools_t_*.js | Out-Null; Write-Host "  + webapppp\$d"
}
Copy-Item (Join-Path $AppSrc 'README.md') "$Pkg\webapp\app\" -Force
Write-Host "== Launch scripts =="
$ScriptDir = "$Pkg\scripts"; New-Item -ItemType Directory -Force -Path $ScriptDir | Out-Null
@'
@echo off
rem Start Q_A kernel service (request claim/response loop)
cd /d "%~dp0..\x64\Release"
Service_Base.exe --daemon
'@ | Out-File "$ScriptDir\start-kernel.cmd" -Encoding ascii
@'
@echo off
rem Start frontend web server (service mode via Service_Exchange file protocol)
set "PKGROOT=%~dp0.."
set "SERVICE_EXCHANGE_DIR=%PKGROOT%\KRS\Service_Exchange"
set KERNEL_MODE=service
cd /d "%PKGROOT%\webapp\app"
node server\server.js
'@ | Out-File "$ScriptDir\start-web.cmd" -Encoding ascii
@'
@echo off
rem One-click: kernel + web (two windows) + open browser
call "%~dp0stop-kernel.cmd"
start "Q_A Kernel Service" /min cmd /k "%~dp0start-kernel.cmd"
del /q "%~dp0..\webapp\app\data\server-port.txt" 2>nul
timeout /t 2 /nobreak >nul
start "Q_A Web Server" /min cmd /k "%~dp0start-web.cmd"
set "PF=%~dp0..\webapp\app\data\server-port.txt"
set PORT=
for /l %%i in (1,1,30) do (
  if exist "%PF%" set /p PORT=<"%PF%"
  if defined PORT goto :open
  timeout /t 1 /nobreak >nul
)
:open
if not defined PORT set PORT=3789
start http://localhost:%PORT%
'@ | Out-File "$ScriptDir\start-all.cmd" -Encoding ascii
@'
@echo off
taskkill /F /IM Service_Base.exe 2>nul
echo Kernel service stopped.
'@ | Out-File "$ScriptDir\stop-kernel.cmd" -Encoding ascii
@'
# Q_A Service Package - Install & Run

## 1. Requirements
- Windows 10/11 x64
- Node.js >= v18 (frontend server only; verified on v24)
- Nothing else - kernel service is a native exe

## 2. Quick start
Double-click `scripts\start-all.cmd`:
- starts the kernel service window (Service_Base.exe --daemon)
- starts the web server window (node server\server.js, KERNEL_MODE=service)
- opens the browser at the actual bound port (auto-scans 3789..3809 if busy)

Manual: `scripts\start-kernel.cmd` then `scripts\start-web.cmd`.

Verify: Inspect page footer shows kernel data source (inspect.snapshot),
or `curl http://localhost:<port>/api/v1/status` -> "kernelAlive": true.

## 3. Stop
`scripts\stop-kernel.cmd` for the kernel; close the node window for the web.

## 4. Layout
  x64\Release\Service_Base.exe   kernel service (--daemon; no args = self-test)
  x64\Debug\*.dll                kernel plugin libraries
  KRS\                           knowledge base data (KRS_Base / *_KRS / Data\KRS_Solution)
  KRS\Service_Exchange\          frontend<->kernel exchange dir (requests/ responses/)
  webapp\app\                    frontend server + pages (pure Node, no npm deps)
  scripts\                       start/stop scripts (ASCII, codepage-safe)

## 5. Protocol
Frontend<->kernel communicate via KRS\Service_Exchange\ file exchange;
see repo .devin/skills/kernel-service-protocol/SKILL.md.
Ops: service.ping / service.echo / service.shutdown / inspect.snapshot

## 6. Troubleshooting
- Page OFFLINE/static snapshot: kernel not running; start-kernel window
  must print "ServiceDaemon listening".
- Port busy: set PORT=3790 before start-web.cmd, browse localhost:3790.
- Port busy: server auto-scans 3789..3809; PORT env forces a specific port.
'@ | Out-File "$Pkg\INSTALL.md" -Encoding utf8
Write-Host "== Zip =="
Compress-Archive -Path $Pkg -DestinationPath $Zip -Force
$MB = [math]::Round((Get-Item $Zip).Length / 1MB, 1)
Write-Host ""
Write-Host "Done: $Pkg"
Write-Host "Zip:  $Zip ($MB MB)"

# --- 小版本清理：dist/ 下 Q_A_Service_W* 目录与 zip 仅保留最新 3 个 ---
if (-not $Major) {
  $base = Join-Path $Root $OutDir
  $dirs = Get-ChildItem $base -Directory -Filter 'Q_A_Service_W*' | Sort-Object LastWriteTime -Descending
  $dirs | Select-Object -Skip 3 | ForEach-Object {
    Write-Host "  - prune dir $($_.Name)"
    Remove-Item $_.FullName -Recurse -Force -ErrorAction SilentlyContinue
  }
  $zips = Get-ChildItem $base -File -Filter 'Q_A_Service_W*.zip' | Sort-Object LastWriteTime -Descending
  $zips | Select-Object -Skip 3 | ForEach-Object {
    Write-Host "  - prune zip $($_.Name)"
    Remove-Item $_.FullName -Force -ErrorAction SilentlyContinue
  }
}
