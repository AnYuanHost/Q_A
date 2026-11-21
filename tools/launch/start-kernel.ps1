# start-kernel.ps1 - run the kernel daemon in this window (foreground).
# The window closes by itself when the daemon exits: the launcher spawns this
# script WITHOUT -NoExit, so the PowerShell host ends with the last statement.
# Whatever the reason for the exit, the code and the last console lines are
# appended to data\kernel-run.log so nothing is lost when the window vanishes.
. (Join-Path $PSScriptRoot 'qa-common.ps1')
$cfg = Get-QAConfig
$log = Join-Path $cfg.WebDir 'data\kernel-run.log'
Set-Location (Split-Path -Parent $cfg.Kernel)
$line = "[kernel] " + (Get-Date -Format 'yyyy-MM-dd HH:mm:ss') + " start: $($cfg.Kernel) --daemon"
Write-Host $line
try {
    & $cfg.Kernel --daemon
    $code = $LASTEXITCODE
} catch {
    $code = -1
    Write-Host "[kernel] failed: $($_.Exception.Message)"
}
$tail = "[kernel] " + (Get-Date -Format 'yyyy-MM-dd HH:mm:ss') + " exit code=$code"
Write-Host $tail
try {
    Add-Content -Path $log -Value $line -Encoding UTF8
    Add-Content -Path $log -Value $tail -Encoding UTF8
} catch { }
# window closes here (no -NoExit, no pause)