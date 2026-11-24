# start-all.ps1 - one click: clean slate -> kernel -> web -> MANDATORY verify -> browser.
# This is the only supported startup path. It refuses to open the browser
# unless verify-conn passes, so "page shows OFFLINE" can no longer happen
# silently on a fresh start.
param(
    [int]$Port = 0,
    [switch]$NoBrowser,
    [int]$VerifyTimeoutSec = 120,
    # SandboxDiag: pass QA_SB_DIAG to the web process so sandbox daemons inherit
    # QA_DIAG. Only for measuring step cost - it makes the kernel ~100x slower.
    [switch]$SandboxDiag
)
. (Join-Path $PSScriptRoot 'qa-common.ps1')

$cfg = Get-QAConfig
if (-not $Port) {
    if ($env:PORT) { $Port = [int]$env:PORT } else { $Port = 3789 }
}
Write-Host "[start-all] root=$($cfg.Root)"
Write-Host "[start-all] port=$Port"

# --- 1. clean slate -------------------------------------------------------
Write-Host '[start-all] stopping every prior Q_A instance ...'
& (Join-Path $PSScriptRoot 'stop-all.ps1') -Quiet
if ($LASTEXITCODE -ne 0) {
    Write-Host '[start-all] ABORT: could not stop the previous Q_A instance.'
    Write-Host '[start-all] Rerun scripts\stop-all.cmd to see which pid/port survives.'
    exit 1
}
Remove-Item -Force -ErrorAction SilentlyContinue $cfg.PortFile, $cfg.PidFile

# --- 1b. port arbitration -------------------------------------------------
# A foreign program (proxy / unrelated dev server) may squat on the requested
# port. Binding it would die with EADDRINUSE and look like "the web server
# refuses to start", so move to the first free port in the Q_A range instead.
if (Test-QAPortListening $Port) {
    $why = if (Test-QAOwnedEndpoint $Port) { 'a Q_A server that survived stop-all' } else { 'a NON-Q_A program' }
    $free = Find-QAFreePort
    if (-not $free) {
        Write-Host "[start-all] ABORT: port $Port is held by $why and the whole Q_A range is busy."
        exit 1
    }
    Write-Host "[start-all] port $Port is held by $why - using $free instead"
    $Port = $free
}

# --- 2. kernel window -----------------------------------------------------
# No -NoExit: the spawned host ends together with the last statement of the
# script, i.e. the window closes by itself the moment the daemon exits. The
# exit code is logged to data\kernel-run.log instead of being left on screen.
$kernelPs1 = Join-Path $PSScriptRoot 'start-kernel.ps1'
Start-Process -FilePath 'powershell.exe' -WindowStyle Minimized -ArgumentList @(
    '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$kernelPs1`""
) | Out-Null
Write-Host '[start-all] kernel window spawned, waiting for Service_Base.exe ...'
$sw = [System.Diagnostics.Stopwatch]::StartNew()
while ($sw.Elapsed.TotalSeconds -lt 30) {
    if (@(Get-Process -Name Service_Base -ErrorAction SilentlyContinue).Count -gt 0) { break }
    Start-Sleep -Milliseconds 400
}
if (@(Get-Process -Name Service_Base -ErrorAction SilentlyContinue).Count -eq 0) {
    Write-Host '[start-all] ABORT: Service_Base.exe did not stay alive (see the kernel window).'
    exit 1
}

# --- 3. web window --------------------------------------------------------
# Same rule: no -NoExit, the window dies with the server process.
$webPs1 = Join-Path $PSScriptRoot 'start-web.ps1'
$webArgs = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$webPs1`"", '-Port', "$Port")
if ($SandboxDiag) { $webArgs += '-SandboxDiag' }
Start-Process -FilePath 'powershell.exe' -WindowStyle Minimized -ArgumentList $webArgs | Out-Null
Write-Host '[start-all] web window spawned, waiting for the bound port ...'
$bound = 0
$sw.Restart()
while ($sw.Elapsed.TotalSeconds -lt 60) {
    $bound = Get-QAPortFromFiles $cfg
    if ($bound) { break }
    Start-Sleep -Milliseconds 500
}
if (-not $bound) {
    Write-Host '[start-all] ABORT: the web server wrote no port file within 60s.'
    Write-Host '[start-all] Check the "Q_A Web Server" window; EADDRINUSE means the port is still held.'
    exit 1
}

# --- 4. MANDATORY connectivity gate --------------------------------------
Write-Host "[start-all] verifying connectivity (port $bound) ..."
$r = Test-QAConnection -Port $bound -TimeoutSec $VerifyTimeoutSec
if (-not $r.Pass) {
    Write-Host ("[start-all] FAIL: frontend cannot reach the kernel - port={0} reason={1}" -f $r.Port, $r.Reason)
    Write-Host '[start-all] the browser is NOT opened on purpose: a page loaded without a'
    Write-Host '[start-all] verified kernel link only shows OFFLINE and hides the real fault.'
    Write-Host '[start-all] look at the two windows; then: stop-all.cmd, start-all.cmd'
    exit 1
}

Write-Host ("[start-all] verify-conn PASS  mode={0} kernelPid={1} ping={2} ({3}s)" -f `
    $r.Mode, $r.KernelPid, $r.Reply, $r.ElapsedSec)
if (-not $NoBrowser) {
    Start-Process "http://localhost:$bound" | Out-Null
    Write-Host "[start-all] browser opened: http://localhost:$bound"
} else {
    Write-Host "[start-all] (browser skipped) open http://localhost:$bound"
}
exit 0