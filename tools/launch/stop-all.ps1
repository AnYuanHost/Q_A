# stop-all.ps1 - kill EVERY Q_A instance (web servers first, then kernels).
# Exit code 0 = everything is really gone, 1 = something survived (details on stdout).
param(
    [switch]$Quiet,
    [int]$DeadlineSec = 12
)
. (Join-Path $PSScriptRoot 'qa-common.ps1')

$cfg = Get-QAConfig
if (-not $Quiet) { Write-Host "[stop] root=$($cfg.Root)" }

# Order matters: the web server's sandbox keepalive respawns Service_Base
# every ~10s, so kernels are only killed for good once no server is left.
$web = Stop-QAWebServers -WebDir $cfg.WebDir -Quiet:$Quiet

$kernelGone = Stop-QAKernel -DeadlineSec $DeadlineSec -Quiet:$Quiet

# A keepalive tick already in flight can still land: sweep once more whenever
# any server was seen. (The old script only swept when it had recognised a
# server, which is exactly the case it mis-detected - that is where the
# repeating "could not kill" / "still running" warnings came from.)
if ($web.ServerSeen -and $kernelGone) {
    Start-Sleep -Milliseconds 1500
    $kernelGone = Stop-QAKernel -DeadlineSec 4 -Quiet:$Quiet
}

$busy = @()
$foreign = @()
try {
    $busy = @(Get-QAOwnedListeners | ForEach-Object { $_.Port } | Sort-Object -Unique)
    $all = @(Get-QAListeners | ForEach-Object { $_.Port } | Sort-Object -Unique)
    $foreign = @($all | Where-Object { $busy -notcontains $_ })
} catch { }
if ($foreign.Count -gt 0 -and -not $Quiet) {
    Write-Host "[stop] note: port(s) $($foreign -join ', ') are held by a NON-Q_A program (left alone)"
}

$survivors = @(Get-Process -Name Service_Base -ErrorAction SilentlyContinue)
$ok = $kernelGone -and ($survivors.Count -eq 0) -and ($busy.Count -eq 0)

if ($ok) {
    Write-Host "[stop] OK - no Q_A kernel daemon, no listener on ports $((Get-QAPortRange) -join '-')"
    exit 0
}
if ($survivors.Count -gt 0) {
    foreach ($p in $survivors) {
        Write-Host "[stop] WARNING: Service_Base.exe survived pid $($p.Id)" (Get-QAProcInfo ([int]$p.Id))
    }
}
if ($busy.Count -gt 0) {
    Write-Host "[stop] WARNING: port(s) still listening: $($busy -join ', ')"
}
Write-Host '[stop] HINT: a Q_A web server that is still alive respawns the kernel; kill node first'
Write-Host '[stop] HINT: press Ctrl+C in the "Q_A Web Server" window, then rerun stop-all'
exit 1