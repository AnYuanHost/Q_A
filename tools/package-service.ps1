# Q_A Service package builder (Default: Pure 19-Seed Kernel Package; Dynamic KBs pulled on demand from Q_A_KRS)
# Usage: powershell -ExecutionPolicy Bypass -File tools\package-service.ps1 -Ver W6.47 [-OutDir dist] [-IncludeDynamic]
param([string]$OutDir = "dist", [Parameter(Mandatory=$true)][string]$Ver,
      [switch]$Major, [switch]$Confirm, [switch]$IncludeDynamic)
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
    robocopy $s $d /E /NFL /NDL /NJH /NJS /R:1 /W:1 | Out-Null
    if ($LASTEXITCODE -ge 8) { throw "robocopy failed ($LASTEXITCODE): $Src" }
    Write-Host "  + $Src -> $Dst"
}

Write-Host "== Kernel binaries ($(if ($IncludeDynamic) { 'Full' } else { 'Pure 19-Seed Kernel' })) =="
New-Item -ItemType Directory -Force -Path "$Pkg\x64\Release", "$Pkg\x64\Debug" | Out-Null
$ReleaseExes = @('Service_Base.exe','Bootstrap_Base.exe','Constant_Base.exe','Context_Base.exe','Q_A_Start.exe','QaGui.exe')
if ($IncludeDynamic) {
    $ReleaseExes += @('ImGuiCore_Base.exe','ImGuiWidget_Base.exe','ImGuiTheme_Base.exe')
}
foreach ($exe in $ReleaseExes) {
    $f = Join-Path $Root "x64\Release\$exe"
    if (Test-Path $f) { Copy-Item $f "$Pkg\x64\Release\"; Write-Host "  + $exe" }
}

$DebugDlls = @('Service_Base.dll','Bootstrap_Base.dll','Constant_Base.dll','Context_Base.dll','Workshop_Base.dll')
if ($IncludeDynamic) {
    $DebugDlls += @('ImGuiCore_Base.dll','ImGuiWidget_Base.dll','ImGuiTheme_Base.dll','ZeroPollingRun_Base.dll','SubAgent_Base.dll','Monitor_Base.dll','UiFrame_Base.dll','UiRender_Base.dll','MapOverview_Base.dll','SolutionOverview_Base.dll')
}
foreach ($dll in $DebugDlls) {
    $f = Join-Path $Root "x64\Debug\$dll"
    if (Test-Path $f) { Copy-Item $f "$Pkg\x64\Debug\"; Write-Host "  + $dll" }
}

Write-Host "== KRS data & Docs =="
if ($IncludeDynamic) {
    Get-ChildItem (Join-Path $Root 'KRS') -Directory |
      Where-Object { $_.Name -notin @('Data','Service_Exchange','Service_Exchange_Test','_snapshots','Test_KRS') } |
      ForEach-Object { Copy-Tree "KRS\$($_.Name)" "KRS\$($_.Name)" }
    foreach ($d in 'KRS_Solution','KB_Registry') {
        if (Test-Path (Join-Path $Root "KRS\Data\$d")) { Copy-Tree "KRS\Data\$d" "KRS\Data\$d" }
    }
    if (Test-Path (Join-Path $Root 'Doc\MD')) { Copy-Tree 'Doc\MD' 'Doc\MD' }
} else {
    python -X utf8 (Join-Path $Root 'tools\export_seed_manifest.py') --root $Root --pkg $Pkg
    if ($LASTEXITCODE -ne 0) { throw 'export_seed_manifest.py failed' }
}

New-Item -ItemType Directory -Force -Path "$Pkg\KRS\Service_Exchange\requests", "$Pkg\KRS\Service_Exchange\responses" | Out-Null
Write-Host "  + KRS\Service_Exchange (empty requests/responses)"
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

Write-Host "== Frontend =="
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
    robocopy $srcSub $dst /E /NFL /NDL /NJH /NJS /XD "$AppSrc\data\sandbox" node_modules .git /XF *.log server-port.txt server-pid.txt tools_t_*.js | Out-Null
    Write-Host "  + webapp\app\$d"
}
Copy-Item (Join-Path $AppSrc 'README.md') "$Pkg\webapp\app\" -Force

if (-not $IncludeDynamic) {
    # Pure-seed package: do not ship pre-baked dynamic overview snapshots; live requests trigger on-demand localization & DLL loading from Q_A_KRS!
    [System.IO.File]::WriteAllText(
        "$Pkg\webapp\app\data\map-overviews.json",
        '{"schemaVersion":1,"centralKBId":"MapOverview_KRS","overviewKBCount":0,"totalMaps":0,"maps":{}}' + "`n",
        (New-Object System.Text.UTF8Encoding($false))
    )
    [System.IO.File]::WriteAllText(
        "$Pkg\webapp\app\data\solution-overviews.json",
        '{"schemaVersion":1,"centralKBId":"SolutionOverview_KRS","overviewKBCount":0,"totalSolutions":0,"solutions":{}}' + "`n",
        (New-Object System.Text.UTF8Encoding($false))
    )
    Write-Host "  + reset webapp\app\data\{map,solution}-overviews.json for pure-seed on-demand localization"
}

Write-Host "== Launch & sync scripts =="
$ScriptDir = "$Pkg\scripts"
New-Item -ItemType Directory -Force -Path $ScriptDir | Out-Null
$LaunchSrc = Join-Path $Root "tools\launch"
if (-not (Test-Path $LaunchSrc)) { throw "launch script source missing: $LaunchSrc" }
Get-ChildItem $LaunchSrc -File | ForEach-Object {
    Copy-Item $_.FullName (Join-Path $ScriptDir $_.Name) -Force
    Write-Host "  + scripts\$($_.Name)"
}
New-Item -ItemType Directory -Force -Path "$Pkg\tools" | Out-Null
foreach ($pyTool in 'kb_github_publisher.py','krs_source_compiler.py') {
    $tp = Join-Path $Root "tools\$pyTool"
    if (Test-Path $tp) {
        Copy-Item $tp "$Pkg\tools\$pyTool" -Force
        Write-Host "  + tools\$pyTool"
    }
}

@'
# Q_A Service Package (Pure 19-Seed Kernel Edition) - Install & Run

## 1. Requirements
- Windows 10/11 x64
- Node.js >= v18 (frontend server)
- Git & Python 3 (used by KBComm_KRS / KBSync_KRS to pull dynamic knowledge bases from GitHub `AnYuanHost/Q_A_KRS` on demand)

## 2. Pure-Seed Architecture & On-Demand Cloud Localization
This package ships strictly `KRS_Base` + the **19 core seed knowledge bases** (`Bootstrap_KRS`, `Constant_KRS`, `Service_KRS`, `Context_KRS`, `Workshop_KRS`, `Assist_KRS`, `MaterialType_KRS`, `Filter_KRS`, `QuestionFlowMaintain_KRS`, `CategoryService_KRS`, `Math_KRS`, and the 8 KB Lifecycle seed KBs).

All **152 dynamic extension knowledge bases** (including `MapOverview_KRS` / `MapOverview_Base.dll`, `SolutionOverview_KRS` / `SolutionOverview_Base.dll`, `DemoCase_KRS`, and the 29 bound `<Domain>_Demo_KRS` demonstration case knowledge bases) live in `https://github.com/AnYuanHost/Q_A_KRS`:
- On first click of a map/solution overview node or on any `kb.lifecycle.load` request, the kernel automatically pulls `kb_catalog.remote.json` from `Q_A_KRS`, downloads the required per-KB latest `.krs.zip` Release package(s), verifies dual SHA-256 digests, localizes them into `KRS/` & `x64/Debug/*.dll`, and hot-loads the plugin DLLs.

## 3. Quick Start & Shutdown
- Start: `scripts\start-all.cmd`
- Verify connection: `scripts\verify-conn.cmd`
- Stop: `scripts\stop-all.cmd`
'@ | Out-File "$Pkg\INSTALL.md" -Encoding utf8

Write-Host "== Verify package content vs source =="
$VerifyFail = @()
function Get-MD5([string]$f) { if (Test-Path $f) { (Get-FileHash -Algorithm MD5 -Path $f).Hash } else { '' } }
foreach ($rel in 'web\js\ide-panels.js', 'web\js\app.js', 'web\js\flow-draw.js', 'web\js\solution-overview.js', 'web\js\map-overview-ui.js', 'web\js\sys-debug.js', 'web\js\offline-data.js', 'web\index.html', 'server\kernel-adapter.js') {
    $srcF = Join-Path $AppSrc $rel
    $pkgF = Join-Path $Pkg "webapp\app\$rel"
    if ((Get-MD5 $srcF) -ne (Get-MD5 $pkgF)) { $VerifyFail += "frontend mismatch: $rel" }
    else { Write-Host "  = $rel" }
}
foreach ($exe in 'Service_Base.exe', 'Bootstrap_Base.exe') {
    $srcF = Join-Path $Root "x64\Release\$exe"
    $pkgF = Join-Path $Pkg "x64\Release\$exe"
    if ((Test-Path $srcF) -and ((Get-MD5 $srcF) -ne (Get-MD5 $pkgF))) { $VerifyFail += "binary mismatch: $exe" }
    else { Write-Host "  = $exe" }
}
$pkgCatJson = Get-Content "$Pkg\KRS\Data\KB_Registry\kb_catalog.json" -Raw -Encoding UTF8 | ConvertFrom-Json
if (-not $IncludeDynamic) {
    if ($pkgCatJson.entries.Count -ne 20) { $VerifyFail += "expected 20 seed entries (KRS_Base + 19 seed KBs) in kb_catalog.json, got $($pkgCatJson.entries.Count)" }
    else { Write-Host "  = KRS\Data\KB_Registry\kb_catalog.json (KRS_Base + 19 seed KBs = 20 entries)" }
    foreach ($dynDll in 'MapOverview_Base.dll','SolutionOverview_Base.dll','ImGuiCore_Base.dll','Monitor_Base.dll') {
        if (Test-Path "$Pkg\x64\Debug\$dynDll") { $VerifyFail += "unexpected dynamic DLL in pure-seed package: $dynDll" }
    }
    $pkgKrsDirs = (Get-ChildItem "$Pkg\KRS" -Directory | Where-Object { $_.Name -notin @('Data','Service_Exchange') }).Count
    if ($pkgKrsDirs -ne 20) { $VerifyFail += "expected 20 KRS dirs (KRS_Base + 19 seeds), got $pkgKrsDirs" }
    else { Write-Host "  = KRS\ contains strictly KRS_Base + 19 seed KBs ($pkgKrsDirs dirs)" }
}
Get-ChildItem (Join-Path $Root 'tools\launch') -File | ForEach-Object {
    $pkgF = Join-Path $ScriptDir $_.Name
    if ((Get-MD5 $_.FullName) -ne (Get-MD5 $pkgF)) { $VerifyFail += "launch script mismatch: $($_.Name)" }
    else { Write-Host "  = scripts\$($_.Name)" }
}
if ($VerifyFail.Count -gt 0) {
    $VerifyFail | ForEach-Object { Write-Host "  ! $_" }
    throw 'package verification failed'
}
Write-Host "  verify OK"

Write-Host "== Purge runtime residue (keep zip deterministic) =="
foreach ($p in "$Pkg\KRS\Service_Exchange\requests\*",
             "$Pkg\KRS\Service_Exchange\responses\*") {
    if (Test-Path $p) { Remove-Item $p -Recurse -Force -ErrorAction SilentlyContinue } }
foreach ($p in "$Pkg\webapp\app\data\sandbox",
             "$Pkg\webapp\app\data\server-port.txt",
             "$Pkg\webapp\app\data\server-pid.txt") {
    if (Test-Path $p) { Remove-Item $p -Recurse -Force -ErrorAction SilentlyContinue; Write-Host "  - purged $p" } }
Get-ChildItem $Pkg -Recurse -File -Filter *.log -ErrorAction SilentlyContinue |
    ForEach-Object { Remove-Item $_.FullName -Force -ErrorAction SilentlyContinue }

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
