# Build command-line replica + kernel CLI (requires VS2026 x64 tools)
$ErrorActionPreference = 'Continue'
$vc = "C:\Program Files\Microsoft Visual Studio\18\VC\Auxiliary\Build\vcvars64.bat"
if (-not (Test-Path $vc)) {
  $vc = (Get-ChildItem "C:\Program Files\Microsoft Visual Studio" -Recurse -Filter vcvars64.bat -ErrorAction SilentlyContinue | Select-Object -First 1).FullName
}
if (-not $vc) { Write-Host "vcvars64.bat not found"; exit 1 }

Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force build | Out-Null

$cmds = @(
  "cl /nologo /EHsc /std:c++17 /utf-8 buf_replica.cpp /Fe:build\buf_replica.exe",
  "cl /nologo /EHsc /std:c++17 /utf-8 qa_cli.cpp      /Fe:build\qa_cli.exe"
)
foreach ($c in $cmds) {
  Write-Host ">> $c"
  cmd /c "`"$vc`" >nul 2>&1 && $c"
}
Write-Host "done. outputs in build\"
