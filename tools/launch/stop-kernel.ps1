# stop-kernel.ps1 - stop all kernel daemons (keeps web servers running).
# A live web server respawns daemons via its sandbox keepalive, so this is
# only meaningful before the server starts or together with stop-all.
param([switch]$Quiet)
. (Join-Path $PSScriptRoot 'qa-common.ps1')
$gone = Stop-QAKernel -DeadlineSec 8 -Quiet:$Quiet
if ($gone) { Write-Host 'Kernel service stopped.'; exit 0 }
Write-Host '[stop-kernel] WARNING: Service_Base.exe still running.'
Write-Host '[stop-kernel] a live web server keepalive respawns it - use stop-all.cmd'
exit 1