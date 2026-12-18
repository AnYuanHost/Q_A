# Q_A & Q_A_KRS Panoramic Showcase Packager -> dist\Show
# Usage: powershell -ExecutionPolicy Bypass -File tools\package-show.ps1 [-OutDir dist] [-FolderName Show] [-Zip]
param(
    [string]$OutDir = "dist",
    [string]$FolderName = "Show",
    [switch]$Zip
)

$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
$Pkg  = Join-Path $Root "$OutDir\$FolderName"

Write-Host "==========================================================" -ForegroundColor Cyan
Write-Host "  Building Panoramic Showcase Package: $Pkg" -ForegroundColor Cyan
Write-Host "==========================================================" -ForegroundColor Cyan

if (Test-Path $Pkg) { cmd /c "rmdir /s /q `"$Pkg`"" | Out-Null }
if (Test-Path $Pkg) { Remove-Item $Pkg -Recurse -Force }
New-Item -ItemType Directory -Force -Path $Pkg | Out-Null

function Copy-Tree($SrcAbs, $DstRel, [string[]]$ExcludeDirs = @('.git','node_modules','__pycache__'), [string[]]$ExcludeFiles = @('*.log','_backup*')) {
    if (-not (Test-Path $SrcAbs)) { throw "Copy-Tree source missing: $SrcAbs" }
    $d = Join-Path $Pkg $DstRel
    New-Item -ItemType Directory -Force -Path $d | Out-Null
    $rcArgs = @($SrcAbs, $d, '/E', '/NFL', '/NDL', '/NJH', '/NJS', '/R:1', '/W:1')
    if ($ExcludeDirs.Count -gt 0) { $rcArgs += '/XD'; $rcArgs += $ExcludeDirs }
    if ($ExcludeFiles.Count -gt 0) { $rcArgs += '/XF'; $rcArgs += $ExcludeFiles }
    & robocopy @rcArgs | Out-Null
    if ($LASTEXITCODE -ge 8) { throw "robocopy failed ($LASTEXITCODE): $SrcAbs -> $DstRel" }
    Write-Host "  + $DstRel"
}

# 1. Q_A Root READMEs
Write-Host "== [1/8] Q_A Root Manuals =="
foreach ($md in 'README.md','README_DEV.md') {
    $srcMd = Join-Path $Root $md
    if (Test-Path $srcMd) {
        Copy-Item $srcMd (Join-Path $Pkg $md) -Force
        Write-Host "  + $md"
    }
}

# 2. Q_A Full Executable & Plugin DLL Matrix
Write-Host "== [2/8] Q_A Kernel, Tooling & Dynamic Plugin Binaries =="
New-Item -ItemType Directory -Force -Path "$Pkg\x64\Release", "$Pkg\x64\Debug" | Out-Null

$ReleaseExes = @(
    'Service_Base.exe',
    'Bootstrap_Base.exe',
    'Constant_Base.exe',
    'Context_Base.exe',
    'Workshop_Base.exe',
    'Q_A_Start.exe',
    'QaGui.exe',
    'Q_A_MCP.exe',
    'ImGuiCore_Base.exe',
    'ImGuiWidget_Base.exe',
    'ImGuiTheme_Base.exe',
    'ZeroPolling_Base.exe',
    'ZeroPollingRun_Base.exe',
    'SubAgent_Base.exe',
    'Monitor_Base.exe',
    'UiFrame_Base.exe',
    'UiRender_Base.exe'
)
foreach ($exe in $ReleaseExes) {
    $f = Join-Path $Root "x64\Release\$exe"
    if (Test-Path $f) {
        Copy-Item $f "$Pkg\x64\Release\" -Force
        Write-Host "  + x64\Release\$exe"
    } else {
        throw "Required Release executable missing: $f"
    }
}
foreach ($vcDll in 'MSVCP140.dll','VCRUNTIME140.dll','VCRUNTIME140_1.dll') {
    $vf = Join-Path $Root "q_a_mcp\x64\Release\$vcDll"
    if (Test-Path $vf) {
        Copy-Item $vf "$Pkg\x64\Release\" -Force
        Write-Host "  + x64\Release\$vcDll (VC++ Runtime)"
    }
}

$DebugDlls = @(
    'Service_Base.dll',
    'Bootstrap_Base.dll',
    'Constant_Base.dll',
    'Context_Base.dll',
    'Workshop_Base.dll',
    'ImGuiCore_Base.dll',
    'ImGuiWidget_Base.dll',
    'ImGuiTheme_Base.dll',
    'ZeroPollingRun_Base.dll',
    'SubAgent_Base.dll',
    'Monitor_Base.dll',
    'UiFrame_Base.dll',
    'UiRender_Base.dll',
    'MapOverview_Base.dll',
    'SolutionOverview_Base.dll'
)
foreach ($dll in $DebugDlls) {
    $f = Join-Path $Root "x64\Debug\$dll"
    if (Test-Path $f) {
        Copy-Item $f "$Pkg\x64\Debug\" -Force
        Write-Host "  + x64\Debug\$dll"
    } else {
        throw "Required Debug DLL missing: $f"
    }
}

# 3. Full Runtime KRS (KRS_Base + 19 Seed KBs + 152 Dynamic KBs + ImGui_KRS + Full Solutions)
Write-Host "== [3/8] Full Pre-Localized KRS Runtime (172+ KBs + Solutions) =="
Get-ChildItem (Join-Path $Root 'KRS') -Directory |
    Where-Object { $_.Name -notin @('Data','Service_Exchange','Service_Exchange_Test','_snapshots','Test_KRS') } |
    ForEach-Object {
        Copy-Tree $_.FullName "KRS\$($_.Name)" @('.git','__pycache__') @('*.log')
    }
Copy-Tree (Join-Path $Root 'KRS\Data\KRS_Solution') 'KRS\Data\KRS_Solution' @('.git') @('*.log')

New-Item -ItemType Directory -Force -Path "$Pkg\KRS\Service_Exchange\requests", "$Pkg\KRS\Service_Exchange\responses" | Out-Null
$allow = Join-Path $Root 'KRS\Service_Exchange\allow_post.txt'
if (-not (Test-Path $allow)) {
    $allow = Join-Path $Root '前端网页\app\data\sandbox\dbg\KRS\Service_Exchange\allow_post.txt'
}
if (Test-Path $allow) {
    Copy-Item $allow "$Pkg\KRS\Service_Exchange\allow_post.txt" -Force
    Write-Host "  + KRS\Service_Exchange (clean requests/responses + allow_post.txt)"
} else {
    throw "allow_post.txt not found"
}

# 4. Complete Q_A_KRS v2.0 Repository Tree & All Per-KB Release Packages
Write-Host "== [4/8] Exporting Complete Q_A_KRS v2.0 Repository & Per-KB Release Packages =="
python -X utf8 (Join-Path $Root 'tools\export_show_krs_repo.py') --root $Root --pkg $Pkg
if ($LASTEXITCODE -ne 0) { throw "export_show_krs_repo.py failed ($LASTEXITCODE)" }

# 5. Full Web Console & 24 Workbench Plugins (with complete 140-KB / 1,018-Map / 438-Solution snapshots)
Write-Host "== [5/8] Q_A Web Console & Workbench Plugins =="
$FeRoot = Join-Path $Root '前端网页'
$AppSrc = Join-Path $FeRoot 'app'
if (-not (Test-Path (Join-Path $AppSrc 'server\server.js'))) { throw "Frontend source missing: $AppSrc" }
foreach ($d in 'server','web','plugins','data','docs') {
    $srcSub = Join-Path $AppSrc $d
    if (-not (Test-Path $srcSub)) { continue }
    $xdList = @("$AppSrc\data\sandbox", 'node_modules', '.git')
    if ($d -eq 'data') { $xdList += 'sandbox' }
    Copy-Tree $srcSub "webapp\app\$d" $xdList @('*.log', 'server-port.txt', 'server-pid.txt', 'tools_t_*.js')
}
Copy-Item (Join-Path $AppSrc 'README.md') "$Pkg\webapp\app\README.md" -Force

# 6. VS Code Language Extension & MCP Server Kit
Write-Host "== [6/8] VS Code Extension (q-a-lan) & MCP Server Kit =="
$VsixSrc = Join-Path $FeRoot 'vscode-q_a-lan'
if (Test-Path $VsixSrc) {
    Copy-Tree $VsixSrc 'vscode-q_a-lan' @('node_modules','.git','out-test') @('*.log')
}

New-Item -ItemType Directory -Force -Path "$Pkg\mcp" | Out-Null
if (Test-Path (Join-Path $Root 'q_a_mcp\README.md')) {
    Copy-Item (Join-Path $Root 'q_a_mcp\README.md') "$Pkg\mcp\README.md" -Force
}
@'
@echo off
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1"
pause
'@ | Set-Content "$Pkg\mcp\install.bat" -Encoding ASCII

@'
# Q_A MCP 一键配置与连通性测试脚本（适配 Show 全景展示包目录结构）
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$OutputEncoding = New-Object System.Text.UTF8Encoding($false)

$McpDir   = Split-Path -Parent $MyInvocation.MyCommand.Path
$ShowRoot = Split-Path -Parent $McpDir
$Exe      = Join-Path $ShowRoot 'x64\Release\Q_A_MCP.exe'
$Config   = Join-Path $McpDir 'mcp_config.json'

if (-not (Test-Path $Exe)) {
    throw "未找到 Q_A_MCP.exe: $Exe"
}
$escaped = $Exe.Replace('\', '\\')
$json = @"
{
  "mcpServers": {
    "q_a": {
      "command": "$escaped",
      "args": []
    }
  }
}
"@
[System.IO.File]::WriteAllText($Config, $json, (New-Object System.Text.UTF8Encoding($false)))
Write-Host "[1/2] 已生成绝对路径配置: $Config" -ForegroundColor Green

$request = '{"jsonrpc":"2.0","id":1,"method":"tools/call","params":{"name":"mcp_echo","arguments":{"text":"show-mcp-ok"}}}'
$out = $request | & $Exe 2>&1
Write-Host "[2/2] MCP 连通性回显: $out" -ForegroundColor Cyan
'@ | Set-Content "$Pkg\mcp\install.ps1" -Encoding UTF8
[System.IO.File]::WriteAllText(
    "$Pkg\mcp\mcp_config.json",
    '{"mcpServers":{"q_a":{"command":"../x64/Release/Q_A_MCP.exe","args":[]}}}' + "`n",
    (New-Object System.Text.UTF8Encoding($false))
)
Write-Host "  + mcp\ (install.bat, install.ps1, mcp_config.json, README.md)"

# 7. Complete Documentation Suite (Doc\MD, 接口文档, PDF, 项目资料, 交付)
Write-Host "== [7/8] Complete Documentation & Delivery Materials =="
foreach ($docSub in 'MD','接口文档','PDF','项目资料') {
    $srcDoc = Join-Path $Root "Doc\$docSub"
    if (Test-Path $srcDoc) {
        Copy-Tree $srcDoc "Doc\$docSub" @('.git') @('*.log','_backup*')
    }
}
$DelivSrc = Join-Path $FeRoot '交付'
if (Test-Path $DelivSrc) {
    Copy-Tree $DelivSrc 'Doc\交付' @('.git') @('*.log','~$*')
}

# 8. Launch Scripts, Toolchain & Panoramic Showcase Guide
Write-Host "== [8/8] Launch Scripts, Toolchain & Showcase Guide =="
New-Item -ItemType Directory -Force -Path "$Pkg\scripts", "$Pkg\tools" | Out-Null
Get-ChildItem (Join-Path $Root 'tools\launch') -File | ForEach-Object {
    Copy-Item $_.FullName (Join-Path "$Pkg\scripts" $_.Name) -Force
    Write-Host "  + scripts\$($_.Name)"
}
foreach ($pyTool in 'kb_github_publisher.py','krs_source_compiler.py','export_seed_manifest.py','export_show_krs_repo.py','dbg_cases.all.json') {
    $tp = Join-Path $Root "tools\$pyTool"
    if (Test-Path $tp) {
        Copy-Item $tp "$Pkg\tools\$pyTool" -Force
        Write-Host "  + tools\$pyTool"
    }
}

$Utf8NoBom = New-Object System.Text.UTF8Encoding($false)
$ShowReadme = @'
# Q_A & Q_A_KRS 全景展示包（`dist/Show`）

本目录是 **Q_A 演绎问答与零轮询机平台（`Q_A` 主仓）** 与 **远端动态知识库权威注册中心（`Q_A_KRS` 仓库 v2.0）** 的一体化全景展示包，无需额外编译或联网拉取，即可一站式运行、演示并审阅两套仓库的全部二进制、全部 172+ 个知识库运行时与无损源码（含 `DemoCase_KRS` 基础演示案例知识库与 29 个 `<Domain>_Demo_KRS` 绑定演示案例知识库）、全部解决方案、Web 可视化工作台、VS Code 插件、MCP 服务与完整技术文档。

---

## 一、快速启动与停机

- **一键启动（内核守护进程 + Web 工作台 + 强制连通性核验 + 自动打开浏览器）**：
  ```bat
  scripts\start-all.cmd
  ```
- **独立连通性门禁校验**：
  ```bat
  scripts\verify-conn.cmd
  ```
- **一键干净停机**：
  ```bat
  scripts\stop-all.cmd
  ```
- **原生 ImGui 桌面端启动**：运行 `x64\Release\QaGui.exe` 或 `x64\Release\Q_A_Start.exe`。

---

## 二、全景目录导览

| 目录 / 文件 | 归属体系 | 全景展示内容说明 |
| :--- | :---: | :--- |
| `x64/Release/` | **Q_A** | 全量 17 个 Release 可执行程序（`Service_Base.exe`、`Bootstrap_Base.exe`、`Q_A_Start.exe`、`QaGui.exe`、`Q_A_MCP.exe`、零轮询机/子智能体/监控/UI 独立宿主等）及随附 VC++ 运行库 |
| `x64/Debug/` | **Q_A + Q_A_KRS** | 全量 15 个内核与动态扩展插件 DLL（5 个内核基础 DLL + 10 个扩展插件 DLL，含独立抽离的 `MapOverview_Base.dll` 与 `SolutionOverview_Base.dll`） |
| `KRS/` | **Q_A + Q_A_KRS** | 全量预挂载 **172+ 个知识库**（`KRS_Base` 根库 + **19 个内核种子库**含 `Math_KRS` + **152 个动态知识库**含 `DemoCase_KRS` 与 29 个 `<Domain>_Demo_KRS` + `ImGui_KRS` 示例）、`Data/KRS_Solution/` 全量 `.lan`/`.pi` 解决方案与用例、`Data/KB_Registry/` 名录与路由 |
| `Q_A_KRS/` | **Q_A_KRS (v2.0)** | **完整的 `Q_A_KRS` 仓库全景镜像与内置离线同步源**：<br>• `README.md` / `KB_PACKAGE_STANDARD.md` / `kb_catalog.remote.json`<br>• `src/<152 个动态知识库>/`：无损意向性对象源码 `objects/objects.json`、C++ 插件源码与构建工程 `h.cpp/`、映射与设计手册 `docs/`、解决方案 `solutions/`、生成规约 `spec/`<br>• `releases/<152 个 .krs.zip>`：每库独立最新版本编译包（同时作为 `kb_sync_route.json` 的本地离线服务端 `..\..\Q_A_KRS`，断网环境下亦可演示动态卸载与重装同步）<br>• `sdk/` & `tools/`：21 个内核模块公共 C++ 头文件 SDK、`third_party/imgui` 及无损编译器 `krs_source_compiler.py` |
| `webapp/app/` | **Q_A** | Web 可视化控制台与 24 个工作台插件（预载全量知识库 / 意向性对象 / 1,025 条映射概述 / 548 条解决方案概述 / 29 个绑定演示案例库 90 套演示方案完整快照，支持绑定演示案例知识库原生抛问题与子图替换流图回放、单步脚本/系统沙盒调试、流图节点一键查看映射/解决方案概述、知识库动态加卸载与版本同步演示） |
| `vscode-q_a-lan/` | **Q_A** | VS Code 解决方案语言插件（`q-a-lan-0.3.0.vsix` 安装包及语法高亮/代码片段源码） |
| `mcp/` | **Q_A** | Model Context Protocol 服务端一键配置脚本（`install.bat` / `install.ps1`）与配置模板，直接对接 `x64/Release/Q_A_MCP.exe` |
| `Doc/` | **Q_A + Q_A_KRS** | 全量技术文档体系：`Doc/MD/`（1,400+ 篇映射参考手册、脚本语言手册、`MainMarkDown.md`）、`Doc/接口文档/`、`Doc/PDF/`、`Doc/项目资料/`（全部知识库群设计方案与包标准）及 `Doc/交付/`（项目简介、计划书、落地计划与交付说明） |
| `scripts/` & `tools/` | **Q_A + Q_A_KRS** | 启动运维脚本与知识库无损编译/远端发布工具链 |

---

## 三、在线 / 离线双模动态加卸载演示说明

`KRS/Data/KB_Registry/kb_sync_route.json` 已配置双通道高可用同步路由：
1. **在线主通道（`git`）**：指向 `https://github.com/AnYuanHost/Q_A_KRS.git` 与 GitHub Releases；
2. **内置离线回退通道（`server`）**：指向包内 `..\..\Q_A_KRS`（直接读取 `Q_A_KRS/kb_catalog.remote.json` 与 `Q_A_KRS/releases/<KBId>-v<semver>-r<rev>.krs.zip`）。

无论演示环境是否具备外网连接，均可在前端工作台完整演示动态知识库的卸载、远端名单刷新、版本戳比对与按需拉取热装载全链路。
'@
[System.IO.File]::WriteAllText("$Pkg\README_SHOW.md", $ShowReadme, $Utf8NoBom)
[System.IO.File]::WriteAllText("$Pkg\INSTALL.md", $ShowReadme, $Utf8NoBom)
Write-Host "  + README_SHOW.md & INSTALL.md"

# Purge any accidental runtime residue
Write-Host "== Purging any runtime residue =="
foreach ($p in "$Pkg\KRS\Service_Exchange\requests\*",
             "$Pkg\KRS\Service_Exchange\responses\*",
             "$Pkg\webapp\app\data\sandbox",
             "$Pkg\webapp\app\data\server-port.txt",
             "$Pkg\webapp\app\data\server-pid.txt") {
    if (Test-Path $p) { Remove-Item $p -Recurse -Force -ErrorAction SilentlyContinue }
}
Get-ChildItem $Pkg -Recurse -File -Filter *.log -ErrorAction SilentlyContinue |
    ForEach-Object { Remove-Item $_.FullName -Force -ErrorAction SilentlyContinue }

# Strict Verification Gate
Write-Host "== Verifying Show Package Completeness =="
$VerifyFail = @()
function Get-MD5([string]$f) { if (Test-Path $f) { (Get-FileHash -Algorithm MD5 -Path $f).Hash } else { '' } }

foreach ($rel in 'web\js\ide-panels.js', 'web\js\app.js', 'web\js\flow-draw.js', 'web\js\solution-overview.js', 'web\js\map-overview-ui.js', 'web\js\sys-debug.js', 'web\js\offline-data.js', 'web\index.html', 'server\kernel-adapter.js', 'plugins\sandbox\main.js', 'plugins\sandbox\plugin.json', 'data\map-overviews.json', 'data\solution-overviews.json', 'data\debug-suites.json', 'data\demo-cases.json') {
    $srcF = Join-Path $AppSrc $rel
    $pkgF = Join-Path $Pkg "webapp\app\$rel"
    if ((Get-MD5 $srcF) -ne (Get-MD5 $pkgF)) { $VerifyFail += "frontend mismatch: $rel" }
}
$srcPluginCnt = @(Get-ChildItem "$AppSrc\plugins" -Directory).Count
$pkgPluginCnt = @(Get-ChildItem "$Pkg\webapp\app\plugins" -Directory -ErrorAction SilentlyContinue).Count
if ($pkgPluginCnt -ne $srcPluginCnt) {
    $VerifyFail += "plugin directory count mismatch: expected $srcPluginCnt, got $pkgPluginCnt"
}
foreach ($exe in $ReleaseExes) {
    $srcF = Join-Path $Root "x64\Release\$exe"
    $pkgF = Join-Path $Pkg "x64\Release\$exe"
    if ((Get-MD5 $srcF) -ne (Get-MD5 $pkgF)) { $VerifyFail += "exe mismatch: $exe" }
}
foreach ($dll in $DebugDlls) {
    $srcF = Join-Path $Root "x64\Debug\$dll"
    $pkgF = Join-Path $Pkg "x64\Debug\$dll"
    if ((Get-MD5 $srcF) -ne (Get-MD5 $pkgF)) { $VerifyFail += "dll mismatch: $dll" }
}

$srcCat = Get-Content "$Root\KRS\Data\KB_Registry\kb_catalog.json" -Raw -Encoding UTF8 | ConvertFrom-Json
$expTotal = $srcCat.entries.Count
$expSeed  = @($srcCat.entries | Where-Object { $_.isSeed }).Count
$expDyn   = @($srcCat.entries | Where-Object { -not $_.isSeed }).Count

$pkgCat = Get-Content "$Pkg\KRS\Data\KB_Registry\kb_catalog.json" -Raw -Encoding UTF8 | ConvertFrom-Json
$remCat = Get-Content "$Pkg\Q_A_KRS\kb_catalog.remote.json" -Raw -Encoding UTF8 | ConvertFrom-Json
$seedCnt = @($pkgCat.entries | Where-Object { $_.isSeed }).Count
$dynCnt  = @($pkgCat.entries | Where-Object { -not $_.isSeed }).Count
if ($pkgCat.entries.Count -ne $expTotal -or $seedCnt -ne $expSeed -or $dynCnt -ne $expDyn) {
    $VerifyFail += "unexpected kb_catalog counts: total=$($pkgCat.entries.Count) seed=$seedCnt dyn=$dynCnt (expected total=$expTotal seed=$expSeed dyn=$expDyn)"
}
if ($remCat.entries.Count -ne $expDyn) {
    $VerifyFail += "unexpected Q_A_KRS remote catalog count: $($remCat.entries.Count) (expected $expDyn)"
}

$srcKbDirs = @(Get-ChildItem "$Pkg\Q_A_KRS\src" -Directory).Count
$relZips   = @(Get-ChildItem "$Pkg\Q_A_KRS\releases" -File -Filter '*.krs.zip').Count
if ($srcKbDirs -ne $expDyn) { $VerifyFail += "expected $expDyn Q_A_KRS\src dirs, got $srcKbDirs" }
if ($relZips -ne $expDyn)   { $VerifyFail += "expected $expDyn Q_A_KRS\releases zips, got $relZips" }

$vsixFiles = @(Get-ChildItem "$Pkg\vscode-q_a-lan" -File -Filter '*.vsix' -ErrorAction SilentlyContinue).Count
if ($vsixFiles -lt 1) { $VerifyFail += "missing VSIX package under vscode-q_a-lan" }

foreach ($mustPath in 'Q_A_KRS\sdk\sdk_manifest.json', 'Q_A_KRS\tools\krs_source_compiler.py', 'Doc\MD\MainMarkDown.md', 'Doc\项目资料\知识库包与远端同步发布标准.md', 'Doc\交付\项目简介.md', 'README_SHOW.md') {
    if (-not (Test-Path (Join-Path $Pkg $mustPath))) {
        $VerifyFail += "missing required showcase file: $mustPath"
    }
}

if ($VerifyFail.Count -gt 0) {
    $VerifyFail | ForEach-Object { Write-Host "  ! $_" -ForegroundColor Red }
    throw "Show package verification failed"
}

$AllFiles = Get-ChildItem $Pkg -Recurse -File
$TotalMB  = [math]::Round(($AllFiles | Measure-Object Length -Sum).Sum / 1MB, 1)
$TotalMountedKbs = $expTotal
Write-Host "  = Verification PASSED: 17 Release EXEs, 15 Debug DLLs, $TotalMountedKbs KBs ($expSeed seeds incl. KRS_Base + $expDyn dynamic), $expDyn Q_A_KRS/src trees, $expDyn Q_A_KRS/releases zips" -ForegroundColor Green
Write-Host "  = Total in $($Pkg): $($AllFiles.Count) files / $TotalMB MB" -ForegroundColor Green

if ($Zip) {
    $ZipPath = Join-Path $Root "$OutDir\$FolderName.zip"
    if (Test-Path $ZipPath) { Remove-Item $ZipPath -Force }
    Write-Host "== Creating $ZipPath =="
    Compress-Archive -Path $Pkg -DestinationPath $ZipPath -Force
    $ZipMB = [math]::Round((Get-Item $ZipPath).Length / 1MB, 1)
    Write-Host "  = Zip: $ZipPath ($ZipMB MB)" -ForegroundColor Green
}

Write-Host ""
Write-Host "Done: $Pkg" -ForegroundColor Cyan
