# start-web.ps1 - run the frontend server in service mode (foreground).
# The window closes by itself when the server exits (the launcher spawns this
# script WITHOUT -NoExit). The exit code is appended to data\server-run.log so
# an EADDRINUSE / crash is still traceable after the window disappears.
param([int]$Port = 0)
. (Join-Path $PSScriptRoot 'qa-common.ps1')
$cfg = Get-QAConfig
if (-not $Port) {
    if ($env:PORT) { $Port = [int]$env:PORT } else { $Port = 3789 }
}
$env:SERVICE_EXCHANGE_DIR = $cfg.Exchange
$env:KERNEL_MODE = 'service'
$env:PORT = [string]$Port
$log = Join-Path $cfg.WebDir 'data\server-run.log'
Set-Location $cfg.WebDir
$line = "[web] " + (Get-Date -Format 'yyyy-MM-dd HH:mm:ss') +
    " start: node server\server.js  cwd=$($cfg.WebDir)  PORT=$Port  KERNEL_MODE=service"
Write-Host $line
try {
    & node 'server\server.js'
    $code = $LASTEXITCODE
} catch {
    $code = -1
    Write-Host "[web] failed: $($_.Exception.Message)"
}
$tail = "[web] " + (Get-Date -Format 'yyyy-MM-dd HH:mm:ss') + " exit code=$code"
Write-Host $tail
try {
    Add-Content -Path $log -Value $line -Encoding UTF8
    Add-Content -Path $log -Value $tail -Encoding UTF8
} catch { }
# window closes here (no -NoExit, no pause)