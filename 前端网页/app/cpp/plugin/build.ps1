# Build kernel plugins + host demo (requires VS2026 x64 tools)
# Usage: powershell -ExecutionPolicy Bypass -File build.ps1
$ErrorActionPreference = 'Continue'
$vc = "C:\Program Files\Microsoft Visual Studio\18\VC\Auxiliary\Build\vcvars64.bat"
if (-not (Test-Path $vc)) {
  $vc = (Get-ChildItem "C:\Program Files\Microsoft Visual Studio" -Recurse -Filter vcvars64.bat -ErrorAction SilentlyContinue | Select-Object -First 1).FullName
}
if (-not $vc) { Write-Host "vcvars64.bat not found"; exit 1 }

Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force build | Out-Null

$cmds = @(
  "cl /nologo /EHsc /std:c++17 /utf-8 /LD plugins\const_plugin.cpp  /Fe:build\const_plugin.dll",
  "cl /nologo /EHsc /std:c++17 /utf-8 /LD plugins\kbase_plugin.cpp  /Fe:build\kbase_plugin.dll",
  "cl /nologo /EHsc /std:c++17 /utf-8 /LD plugins\status_plugin.cpp /Fe:build\status_plugin.dll",
  "cl /nologo /EHsc /std:c++17 /utf-8 plugin_host_demo.cpp /Fe:build\plugin_host_demo.exe"
)
foreach ($c in $cmds) {
  Write-Host ">> $c"
  cmd /c "`"$vc`" >nul 2>&1 && $c"
}
Write-Host "done. outputs in build\"
