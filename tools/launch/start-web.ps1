# start-web.ps1 - run the frontend server in service mode (foreground).
param([int]$Port = 0)
. (Join-Path $PSScriptRoot 'qa-common.ps1')
$cfg = Get-QAConfig
if (-not $Port) {
    if ($env:PORT) { $Port = [int]$env:PORT } else { $Port = 3789 }
}
$env:SERVICE_EXCHANGE_DIR = $cfg.Exchange
$env:KERNEL_MODE = 'service'
$env:PORT = [string]$Port
Set-Location $cfg.WebDir
Write-Host "[web] node server\server.js  cwd=$($cfg.WebDir)  PORT=$Port  KERNEL_MODE=service"
& node 'server\server.js'