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
foreach ($d in 'KRS_Solution','KB_Registry') {
    if (Test-Path (Join-Path $Root "KRS\Data\$d")) { Copy-Tree "KRS\Data\$d" "KRS\Data\$d" }
}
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
Write-Host "== Docs (Doc\MD kernel & map manuals) =="
if (Test-Path (Join-Path $Root 'Doc\MD')) {
    Copy-Tree 'Doc\MD' 'Doc\MD'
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
foreach ($d in 'server','web','plugins','data','docs') {
    $srcSub = Join-Path $AppSrc $d
    if (-not (Test-Path $srcSub)) { continue }
    $dst = Join-Path $Pkg "webapp\app\$d"; New-Item -ItemType Directory -Force -Path $dst | Out-Null
    robocopy $srcSub $dst /E /NFL /NDL /NJH /NJS /XD "$AppSrc\data\sandbox" node_modules .git /XF *.log server-port.txt server-pid.txt tools_t_*.js | Out-Null; Write-Host "  + webapp\app\$d"
}
Copy-Item (Join-Path $AppSrc 'README.md') "$Pkg\webapp\app\" -Force
Write-Host "== Launch scripts =="
# 单一来源：tools\launch\*。以前这些脚本内嵌在本文件的 here-string 里，用
# -Encoding ascii 落盘——中文注释全被换成 "?"，且开发树里根本没法试跑。
# 改成整目录按字节复制：同一套脚本在两棵树里都能直接跑（它们靠向上探测
# KRS\ + x64\Release 自己定位根目录）。
$ScriptDir = "$Pkg\scripts"
New-Item -ItemType Directory -Force -Path $ScriptDir | Out-Null
$LaunchSrc = Join-Path $Root "tools\launch"
if (-not (Test-Path $LaunchSrc)) { throw "launch script source missing: $LaunchSrc" }
Get-ChildItem $LaunchSrc -File | ForEach-Object {
    Copy-Item $_.FullName (Join-Path $ScriptDir $_.Name) -Force
    Write-Host "  + scripts\$($_.Name)"
}
$PubTool = Join-Path $Root "tools\kb_github_publisher.py"
if (Test-Path $PubTool) {
    New-Item -ItemType Directory -Force -Path "$Pkg\tools" | Out-Null
    Copy-Item $PubTool "$Pkg\tools\kb_github_publisher.py" -Force
    Write-Host "  + tools\kb_github_publisher.py"
}
@'
# Q_A Service Package - Install & Run

## 1. Requirements
- Windows 10/11 x64
- Node.js >= v18 (frontend server only; verified on v24)
- Nothing else - kernel service is a native exe

## 2. Quick start
Double-click `scripts\start-all.cmd`:
- first stops EVERY prior Q_A instance (web servers, then kernel daemons) and
  refuses to continue if any of them survived
- starts the kernel service window (Service_Base.exe --daemon)
- starts the web server window (node server\server.js, KERNEL_MODE=service)
- **runs `verify-conn` and only opens the browser when it PASSES**
- on FAIL it prints the reason and exits non-zero instead of showing a page
  that would only display OFFLINE

Manual: `scripts\start-kernel.cmd` then `scripts\start-web.cmd`, then
`scripts\verify-conn.cmd`.

## 2b. verify-conn (mandatory gate)
`scripts\verify-conn.cmd` is the single definition of "connected":

1. a listener exists on the port from `webapp\app\data\server-port.txt`
2. `GET /api/v1/health` -> 200 and `ok: true`
3. `GET /api/v1/status` -> `mode: "service"` and `kernelAlive: true`

Step 3 is a real `service.ping` round trip
HTTP -> node server -> KRS\Service_Exchange -> Service_Base and back.
A listening port or a live process is NOT a connection: the kernel needs
10-40s to initialise before it answers, and the server answers `/health` the
whole time. Exit code 0 = PASS, 1 = FAIL.

## 2c. windows close by themselves
The kernel and web windows started by `start-all` do **not** use `-NoExit`:
the moment the daemon / server process exits, that window disappears. Because
the console message would vanish with it, both scripts append the command line
and the exit code to `webapp\app\data\kernel-run.log` and `server-run.log`.
Read those two files first when a window closed "for no reason".

## 3. Stop
- `scripts\stop-all.cmd` stops **every** Q_A web server (pid file, any node server.js, anything listening on 3789..3809) **and** all kernel daemons, then proves they are gone (exit 0) or lists what survived (exit 1) - use this for a full shutdown.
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
# 1) 前端关键脚本与数据必须与源一致（历史事故：dist 目录已同步但 zip 陈旧）
foreach ($rel in 'web\js\ide-panels.js', 'web\js\app.js', 'web\js\flow-draw.js', 'web\js\solution-overview.js', 'web\js\map-overview-ui.js', 'web\js\offline-data.js', 'web\index.html', 'data\map-overviews.json', 'data\solution-overviews.json') {
    $srcF = Join-Path $AppSrc $rel
    $pkgF = Join-Path $Pkg "webapp\app\$rel"
    if ((Get-MD5 $srcF) -ne (Get-MD5 $pkgF)) { $VerifyFail += "frontend mismatch: $rel" }
    else { Write-Host "  = $rel" }
}
$srcMan = Join-Path $Root 'Doc\MD\Lib_Introduce\Service_Base-Project\MapOverview_Base\MapOverviewQuery.md'
$pkgMan = Join-Path $Pkg  'Doc\MD\Lib_Introduce\Service_Base-Project\MapOverview_Base\MapOverviewQuery.md'
if ((Test-Path $srcMan) -and ((Get-MD5 $srcMan) -ne (Get-MD5 $pkgMan))) { $VerifyFail += 'Doc\MD map manual missing or mismatch' }
else { Write-Host '  = Doc\MD\...\MapOverviewQuery.md' }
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
# 4) 动态知识库扩展名录必须入包且与源一致（否则 86 个动态库在打包态全部缺失）
$srcCat = Join-Path $Root 'KRS\Data\KB_Registry\kb_catalog.json'
$pkgCat = Join-Path $Pkg 'KRS\Data\KB_Registry\kb_catalog.json'
if ((Get-MD5 $srcCat) -ne (Get-MD5 $pkgCat)) { $VerifyFail += 'kb_catalog.json mismatch or missing' }
else { Write-Host '  = KRS\Data\KB_Registry\kb_catalog.json' }
# 5) 启动脚本必须与 tools\launch 逐字节一致（否则包内跑的是旧启动流程）
Get-ChildItem (Join-Path $Root 'tools\launch') -File | ForEach-Object {
    $pkgF = Join-Path $ScriptDir $_.Name
    if ((Get-MD5 $_.FullName) -ne (Get-MD5 $pkgF)) { $VerifyFail += "launch script mismatch: $($_.Name)" }
    else { Write-Host "  = scripts\$($_.Name)" }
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
