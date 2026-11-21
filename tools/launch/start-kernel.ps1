# start-kernel.ps1 - run the kernel daemon in this window (foreground).
. (Join-Path $PSScriptRoot 'qa-common.ps1')
$cfg = Get-QAConfig
Set-Location (Split-Path -Parent $cfg.Kernel)
Write-Host "[kernel] $($cfg.Kernel) --daemon"
& $cfg.Kernel --daemon