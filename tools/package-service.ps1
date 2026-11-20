# Q_A Service package builder
# Usage: powershell -ExecutionPolicy Bypass -File tools\package-service.ps1 -Ver W4.39 [-OutDir dist]
param([string]$OutDir = "dist", [Parameter(Mandatory=$true)][string]$Ver,
      [switch]$Major, [switch]$Confirm)
# 版本规则（.devin/rules/packaging.md）：
#   小版本 = 日常迭代打包，dist/ 内仅保留最新 3 个；
#   大版本 = 仅显式要求并核验后，-Major -Confirm，输出到 dist/history/，不自动清理。
if ($Major -and -not $Confirm) { throw 'Major package requires -Confirm after user verification' }
if ($Major) { $OutDir = "$OutDir\history" }
$PkgName = "Q_A_Service_$Ver"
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
    # 不要用 Copy-Item "$s\*"：目录里上千个文件时 PowerShell 会把通配展开成
    # 超长参数列表，抛 IOException（Device not ready）——实测 ImGuiCore_KRS
    # （1090 个文件）必失败，而 robocopy 一次就好。
    robocopy $s $d /E /NFL /NDL /NJH /NJS /R:1 /W:1 | Out-Null
    if ($LASTEXITCODE -ge 8) { throw "robocopy failed ($LASTEXITCODE): $Src" }
    Write-Host "  + $Src -> $Dst"
}
Write-Host "== Kernel binaries =="
New-Item -ItemType Directory -Force -Path "$Pkg\x64\Release", "$Pkg\x64\Debug" | Out-Null
foreach ($exe in 'Service_Base.exe','Bootstrap_Base.exe','Constant_Base.exe','Context_Base.exe','Q_A_Start.exe','QaGui.exe','ImGuiCore_Base.exe','ImGuiWidget_Base.exe','ImGuiTheme_Base.exe') {
    $f = Join-Path $Root "x64\Release\$exe"; if (Test-Path $f) { Copy-Item $f "$Pkg\x64\Release\"; Write-Host "  + $exe" } }
foreach ($dll in 'Service_Base.dll','Bootstrap_Base.dll','Constant_Base.dll','Context_Base.dll','Workshop_Base.dll','ImGuiCore_Base.dll','ImGuiWidget_Base.dll','ImGuiTheme_Base.dll','ZeroPollingRun_Base.dll','SubAgent_Base.dll','Monitor_Base.dll','UiFrame_Base.dll','UiRender_Base.dll') {
    $f = Join-Path $Root "x64\Debug\$dll"; if (Test-Path $f) { Copy-Item $f "$Pkg\x64\Debug\"; Write-Host "  + $dll" } }
Write-Host "== KRS data =="
Get-ChildItem (Join-Path $Root 'KRS') -Directory |
  Where-Object { $_.Name -notin @('Data','Service_Exchange','Service_Exchange_Test','_snapshots','Test_KRS') } |
  ForEach-Object { Copy-Tree "KRS\$($_.Name)" "KRS\$($_.Name)" }
foreach ($d in 'KRS_Solution') { Copy-Tree "KRS\Data\$d" "KRS\Data\$d" }
New-Item -ItemType Directory -Force -Path "$Pkg\KRS\Service_Exchange\requests", "$Pkg\KRS\Service_Exchange\responses" | Out-Null
Write-Host "  + KRS\Service_Exchange (empty requests/responses)"
# allow_post.txt is a REAL gate, not runtime residue: the kernel's post path is
# fail-closed, so a package without it rejects every sandbox.task.post with
# "not allowed" and the frontend parks on "no task can be posted". It must ship.
$allow = Join-Path $Root 'KRS\Service_Exchange\allow_post.txt'
if (-not (Test-Path $allow)) {
    $allow = Join-Path $Root '前端网页\app\data\sandbox\dbg\KRS\Service_Exchange\allow_post.txt'
}
if (Test-Path $allow) {
    Copy-Item $allow "$Pkg\KRS\Service_Exchange\allow_post.txt" -Force
    Write-Host "  + KRS\Service_Exchange\allow_post.txt"
} else {
    Write-Warning 'allow_post.txt not found -- packaged sandbox will reject every task.post'
}
Write-Host "== Frontend (prefer 前端网页; fallback: first dir with app\server\server.js) =="
$AppSrc = $null
$Preferred = Join-Path $Root '前端网页'
if (Test-Path (Join-Path $Preferred 'app\server\server.js')) { $AppSrc = $Preferred }
if (-not $AppSrc) {
    $AppSrc = Get-ChildItem $Root -Directory |
        Where-Object { $_.Name -notlike 'dist' -and (Test-Path (Join-Path $_.FullName 'app\server\server.js')) } |
        Select-Object -First 1 -ExpandProperty FullName
}
if (-not $AppSrc) { throw 'frontend app dir not found under repo root' }
Write-Host "  source: $AppSrc"
$AppSrc = Join-Path $AppSrc 'app'
foreach ($d in 'server','web','plugins','data') {
    $dst = Join-Path $Pkg "webapp\app\$d"; New-Item -ItemType Directory -Force -Path $dst | Out-Null
    robocopy (Join-Path $AppSrc $d) $dst /E /NFL /NDL /NJH /NJS /XD "$AppSrc\data\sandbox" node_modules .git /XF *.log server-port.txt server-pid.txt tools_t_*.js | Out-Null; Write-Host "  + webapp\app\$d"
}
Copy-Item (Join-Path $AppSrc 'README.md') "$Pkg\webapp\app\" -Force
Write-Host "== Launch scripts =="
$ScriptDir = "$Pkg\scripts"; New-Item -ItemType Directory -Force -Path $ScriptDir | Out-Null
@'
# stop-all: kill EVERY Q_A instance, not just the one this package started.
# Notes from the field:
#  - Stop-Process can fail SILENTLY on detached/foreign-session processes;
#    every kill goes through Stop-QAProcess: verify death, taskkill fallback.
#  - Messages MUST use Write-Host: callers suppress the function's output
#    stream (| Out-Null) to discard the bool return, which would also eat
#    Write-Output messages - the old script looked "successful but silent".
#  - The web server's sandbox keepalive respawns Service_Base daemons every
#    ~10s; if any server survives, daemons come back after this script exits.
#    So: kill servers FIRST, then daemons; post-sweep runs ONLY when a server
#    was actually seen (a dead keepalive cannot respawn anything).
#  - netstat -ano is used for listener scans: Get-NetTCPConnection snapshots
#    the whole system table and takes seconds per call on busy machines.
function Stop-QAProcess([int]$procId, [string]$why) {
    if (-not $procId) { return $true }
    if (-not (Get-Process -Id $procId -ErrorAction SilentlyContinue)) { return $true }
    Stop-Process -Id $procId -Force -ErrorAction SilentlyContinue
    Start-Sleep -Milliseconds 300
    if (Get-Process -Id $procId -ErrorAction SilentlyContinue) {
        & taskkill /F /T /PID $procId 2>&1 | Out-Null
        Start-Sleep -Milliseconds 300
    }
    if (Get-Process -Id $procId -ErrorAction SilentlyContinue) {
        # 最后手段：用 Win32_TerminateProcess 直杀（对 Stop-Process 因权限/
        # 句柄受限失败的进程常常有效），并等待一次完整 GC 周期。
        try {
            $w = Get-CimInstance Win32_Process -Filter "ProcessId=$procId" -ErrorAction SilentlyContinue
            if ($w) { Invoke-CimMethod -InputObject $w -MethodName Terminate -Arguments @{ Reason = 0 } -ErrorAction SilentlyContinue | Out-Null }
        } catch { }
        Start-Sleep -Milliseconds 500
    }
    if (Get-Process -Id $procId -ErrorAction SilentlyContinue) {
        # 失败时打印可诊断信息：进程名/会话/父进程/命令行，而不是只让人去开管理员 shell
        $d = ''
        try {
            $c = Get-CimInstance Win32_Process -Filter "ProcessId=$procId" -ErrorAction SilentlyContinue
            if ($c) {
                $me = [Security.Principal.WindowsIdentity]::GetCurrent().Name
                $owner = ''
                try { $owner = (Invoke-CimMethod -InputObject $c -MethodName GetOwner -ErrorAction SilentlyContinue).User } catch { }
                $d = " name=$($c.Name) ppid=$($c.ParentProcessId) owner=$owner me=$me"
            }
        } catch { }
        Write-Host "[stop-all] WARNING: could not kill pid $procId ($why)$d"
        return $false
    }
    Write-Host "[stop-all] killed $why pid $procId."
    return $true
}
# Fast listener scan: netstat parses the Q_A port range (3789-3809) in <1s.
function Get-QAListeners() {
    netstat -ano 2>$null | ForEach-Object {
        if ($_ -match '\s+TCP\s+\S+:(\d+)\s+\S+\s+LISTENING\s+(\d+)\s*$') {
            $pt = [int]$Matches[1]
            if ($pt -ge 3789 -and $pt -le 3809) {
                [pscustomobject]@{ Port = $pt; Pid = [int]$Matches[2] }
            }
        }
    }
}
$wpid = 0
$serverSeen = $false
$webMsg = 'Web server: no pid file (already stopped or never started via scripts)'
try {
    $pf = [System.IO.Path]::GetFullPath("$PSScriptRoot\..\webapp\app\data\server-pid.txt")
    if ([System.IO.File]::Exists($pf)) {
        $wpid = [int]([System.IO.File]::ReadAllText($pf).Trim())
        $p = Get-Process -Id $wpid -ErrorAction SilentlyContinue
        if ($p -and $p.ProcessName -eq 'node') {
            $serverSeen = $true
            Stop-QAProcess $wpid 'web server' | Out-Null
            $webMsg = "Web server stopped (pid $wpid)."
        } else { $webMsg = "Web server pid $wpid not alive (stale pid file)." }
        [System.IO.File]::Delete($pf)
    }
} catch { $webMsg = "Web server stop error: $_" }
# Stray Q_A web servers (dev tree, older dist packages, manual node runs).
# 匹配「路径形态」的 server\server.js 与「裸调用」的 node server.js——
# start-web.cmd 里是 `node server\server.js`，手工/脚本起常是 `node server.js`。
# 注意 .NET 正则的 [\/] 只等于 `/`（`\/` 就是转义的 `/`），必须写 [\\/]
# 才能同时覆盖 Windows 反斜杠——旧写法把两类真实进程全漏掉。
$listenerPids = @()
try { $listenerPids = @(Get-QAListeners | ForEach-Object { $_.Pid } | Sort-Object -Unique) } catch { }
try {
    Get-CimInstance Win32_Process -Filter "Name='node.exe'" -ErrorAction SilentlyContinue |
        Where-Object {
            if ($_.ProcessId -eq $PID) { return $false }
            $cl = [string]$_.CommandLine
            if ($cl -match 'server[\\/]server\.js') { return $true }
            # 裸 server.js：只在「确实监听 Q_A 端口」时才认，避免误杀别的项目
            if ($cl -match '(^|[\s"])server\.js(\s|"|$)') { return ($listenerPids -contains [int]$_.ProcessId) }
            return $false
        } |
        ForEach-Object {
            $serverSeen = $true
            Stop-QAProcess ([int]$_.ProcessId) 'stray web server' | Out-Null
        }
} catch { }
# Leftover "cmd /k start-*.cmd" windows: stop-all kills the daemons but the
# cmd /k host windows stay open, locking x64\Release / webapp\app dirs.
try {
    Get-CimInstance Win32_Process -Filter "Name='cmd.exe'" -ErrorAction SilentlyContinue |
        Where-Object { $_.CommandLine -match 'start-kernel\.cmd|start-web\.cmd' } |
        ForEach-Object { Stop-QAProcess ([int]$_.ProcessId) 'start window' | Out-Null }
} catch { }
# Kill whatever still LISTENs on the Q_A port range - universal catch for
# servers started in ways the cmdline match above cannot see (npm, pm2, ...).
try {
    Get-QAListeners | ForEach-Object { $_.Pid } | Sort-Object -Unique | ForEach-Object {
        $serverSeen = $true
        Stop-QAProcess ([int]$_) 'listener on Q_A port' | Out-Null
    }
} catch { }
# Kernel daemons: retry loop + taskkill fallback when Stop-Process fails.
$svcGone = $false
for ($i = 0; $i -lt 5 -and -not $svcGone; $i++) {
    Get-Process -Name Service_Base -ErrorAction SilentlyContinue |
        Stop-Process -Force -ErrorAction SilentlyContinue
    Start-Sleep -Milliseconds 800
    if (Get-Process -Name Service_Base -ErrorAction SilentlyContinue) {
        & taskkill /F /T /IM Service_Base.exe 2>&1 | Out-Null
        Start-Sleep -Milliseconds 500
    }
    $svcGone = -not (Get-Process -Name Service_Base -ErrorAction SilentlyContinue)
}
# Post-sweep: a respawn can only come from a keepalive tick that was already
# in flight when its server died - it lands within ~1s of the spawn call.
# Sweep once after 4s, but ONLY when a server existed (no server = no
# keepalive = nothing to wait for; this keeps clean-run stops fast).
if ($svcGone -and $serverSeen) {
    Start-Sleep -Seconds 4
    Get-Process -Name Service_Base -ErrorAction SilentlyContinue | ForEach-Object {
        Stop-QAProcess ([int]$_.Id) 'respawned kernel daemon' | Out-Null
    }
    $svcGone = -not (Get-Process -Name Service_Base -ErrorAction SilentlyContinue)
}
if (-not $svcGone) {
    Write-Output '[stop-all] WARNING: Service_Base.exe still running - check task manager.'
} else { Write-Output 'Kernel service stopped.' }
$busy = @()
try { $busy = @(Get-QAListeners | ForEach-Object { $_.Port } | Sort-Object -Unique) } catch { }
if ($busy) {
    Write-Output "[stop-all] WARNING: ports still listening: $($busy -join ', ') - web server will fail to bind."
} elseif ($wpid -and (Get-Process -Id $wpid -ErrorAction SilentlyContinue)) {
    Write-Output "[stop-all] WARNING: web server pid $wpid still running."
} else { Write-Output $webMsg }
'@ | Out-File "$ScriptDir\stop-all.ps1" -Encoding ascii

@'
@echo off
rem Start Q_A kernel service (request claim/response loop)
cd /d "%~dp0..\x64\Release"
Service_Base.exe --daemon
'@ | Out-File "$ScriptDir\start-kernel.cmd" -Encoding ascii

@'
@echo off
rem Start frontend web server (service mode via Service_Exchange file protocol)
rem PORT pinned: bind strictly, fail loudly if held - never shift to wrong port.
set "PKGROOT=%~dp0.."
set "SERVICE_EXCHANGE_DIR=%PKGROOT%\KRS\Service_Exchange"
set KERNEL_MODE=service
if not defined PORT set PORT=3789
cd /d "%PKGROOT%\webapp\app"
node server\server.js
'@ | Out-File "$ScriptDir\start-web.cmd" -Encoding ascii

@'
@echo off
rem One-click: kill every prior Q_A instance, then kernel + web on the fixed
rem port (default 3789, override by setting PORT first), then open browser.
call "%~dp0stop-all.cmd"
if not defined PORT set PORT=3789
start "Q_A Kernel Service" /min cmd /k "%~dp0start-kernel.cmd"
del /q "%~dp0..\webapp\app\data\server-port.txt" 2>nul
del /q "%~dp0..\webapp\app\data\server-pid.txt" 2>nul
ping -n 3 127.0.0.1 >nul
start "Q_A Web Server" /min cmd /k "%~dp0start-web.cmd"
set "PF=%~dp0..\webapp\app\data\server-port.txt"
set BOUND=
for /l %%i in (1,1,30) do (
  if exist "%PF%" set /p BOUND=<"%PF%"
  if defined BOUND goto :open
  ping -n 2 127.0.0.1 >nul
)
echo [start-all] ERROR: web server wrote no port file within 60s - not opening browser.
echo [start-all] Check the "Q_A Web Server" window; EADDRINUSE means port %PORT% is still held.
goto :eof
:open
start http://localhost:%BOUND%
'@ | Out-File "$ScriptDir\start-all.cmd" -Encoding ascii

@'
@echo off
rem Stop all Q_A kernel daemons (PowerShell impl - immune to GNU tasklist/find shadowing)
powershell -NoProfile -ExecutionPolicy Bypass -Command "Get-Process -Name Service_Base -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep -Milliseconds 800; if (Get-Process -Name Service_Base -ErrorAction SilentlyContinue) { Write-Output '[stop-kernel] WARNING: still running - if web server is up its keepalive respawns daemons; use scripts\stop-all.cmd' } else { Write-Output 'Kernel service stopped.' }"
'@ | Out-File "$ScriptDir\stop-kernel.cmd" -Encoding ascii

@'
@echo off
rem Stop EVERY Q_A web server + all kernel daemons. Thin wrapper -> stop-all.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0stop-all.ps1"
'@ | Out-File "$ScriptDir\stop-all.cmd" -Encoding ascii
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
- first kills EVERY prior Q_A instance (web + kernel), then binds the fixed port 3789
- opens the browser only after the server confirms its bound port

Manual: `scripts\start-kernel.cmd` then `scripts\start-web.cmd`.

Verify: Inspect page footer shows kernel data source (inspect.snapshot),
or `curl http://localhost:<port>/api/v1/status` -> "kernelAlive": true.

## 3. Stop
- `scripts\stop-all.cmd` stops **every** Q_A web server (pid file, any node server.js, anything listening on 3789..3809) **and** all kernel daemons - use this for a full shutdown.
`scripts\stop-kernel.cmd` stops kernel daemons only; NOTE: while the web server is running, its sandbox keepalive may respawn a daemon within seconds - use stop-all for a real shutdown.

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
- Port busy (EADDRINUSE in the web window): another process still holds 3789 - run scripts\stop-all.cmd first, or `set PORT=3790` before start-all.cmd to pick another port.
- PORT is pinned (default 3789): the server fails loudly instead of silently moving to a wrong port and serving stale content.
'@ | Out-File "$Pkg\INSTALL.md" -Encoding utf8
Write-Host "== Verify package content vs source =="
$VerifyFail = @()
function Get-MD5([string]$f) { if (Test-Path $f) { (Get-FileHash -Algorithm MD5 -Path $f).Hash } else { '' } }
# 1) 前端关键脚本必须与源一致（历史事故：dist 目录已同步但 zip 陈旧）
foreach ($rel in 'web\js\ide-panels.js', 'web\js\app.js', 'web\index.html') {
    $srcF = Join-Path $AppSrc $rel
    $pkgF = Join-Path $Pkg "webapp\app\$rel"
    if ((Get-MD5 $srcF) -ne (Get-MD5 $pkgF)) { $VerifyFail += "frontend mismatch: $rel" }
    else { Write-Host "  = $rel" }
}
# 2) 内核 exe 必须与仓库 x64\Release 一致
foreach ($exe in 'Service_Base.exe', 'Bootstrap_Base.exe') {
    $srcF = Join-Path $Root "x64\Release\$exe"
    $pkgF = Join-Path $Pkg "x64\Release\$exe"
    if ((Test-Path $srcF) -and ((Get-MD5 $srcF) -ne (Get-MD5 $pkgF))) { $VerifyFail += "binary mismatch: $exe" }
    else { Write-Host "  = $exe" }
}
# 3) 案例参数表与源一致（Common/Login 判定依赖它）
Get-ChildItem (Join-Path $Root 'KRS\Data\KRS_Solution\cases') -Filter *.pi | ForEach-Object {
    $pkgF = Join-Path $Pkg "KRS\Data\KRS_Solution\cases\$($_.Name)"
    if ((Get-MD5 $_.FullName) -ne (Get-MD5 $pkgF)) { $VerifyFail += "case pi mismatch: $($_.Name)" }
}
if ($VerifyFail.Count -gt 0) {
    $VerifyFail | ForEach-Object { Write-Host "  ! $_" }
    throw 'package verification failed: package content does not match source'
}
Write-Host "  verify OK"

Write-Host "== Purge runtime residue (keep zip deterministic) =="
# 若打包后有服务从包内运行，会混入运行期产物：交换请求/回执、沙盒保活播种的 dbg 布局、端口/pid 文件、日志。zip 前一律清除——
# 目录内允许残留属运行期行为，zip 必须是干净的构建产物。
foreach ($p in "$Pkg\KRS\Service_Exchange\requests\*",
             "$Pkg\KRS\Service_Exchange\responses\*") {
    if (Test-Path $p) { Remove-Item $p -Recurse -Force -ErrorAction SilentlyContinue } }
foreach ($p in "$Pkg\webapp\app\data\sandbox",
             "$Pkg\webapp\app\data\server-port.txt",
             "$Pkg\webapp\app\data\server-pid.txt") {
    if (Test-Path $p) { Remove-Item $p -Recurse -Force -ErrorAction SilentlyContinue; Write-Host "  - purged $p" } }
Get-ChildItem $Pkg -Recurse -File -Filter *.log -ErrorAction SilentlyContinue |
    ForEach-Object { Remove-Item $_.FullName -Force -ErrorAction SilentlyContinue }

# 小文件统计：磁盘占用 ≈ 文件数 × 卷分配单元（exFAT 移动盘常见 128KB 簇），
# <4K 小文件过多时“占用空间”会是“大小”的数倍——属文件系统效应非内容膨胀。
$AllFiles = Get-ChildItem $Pkg -Recurse -File
$SmallN = ($AllFiles | Where-Object { $_.Length -lt 4096 }).Count
$AppMB = [math]::Round(($AllFiles | Measure-Object Length -Sum).Sum / 1MB, 1)
Write-Host "  package: $($AllFiles.Count) files / $AppMB MB apparent, $SmallN files <4K"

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
