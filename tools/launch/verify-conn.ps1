# verify-conn.ps1 - MANDATORY gate: prove the page can really reach the kernel.
# Exit 0 = PASS, 1 = FAIL. Safe to run any time (read only).
param(
    [int]$Port = 0,
    [int]$TimeoutSec = 90,
    [switch]$Quiet
)
. (Join-Path $PSScriptRoot 'qa-common.ps1')

$r = Test-QAConnection -Port $Port -TimeoutSec $TimeoutSec -Quiet:$Quiet
if ($r.Pass) {
    Write-Host ("[verify-conn] PASS  port={0} mode={1} kernelAlive=True kernelPid={2} ping={3} ({4}s)" -f `
        $r.Port, $r.Mode, $r.KernelPid, $r.Reply, $r.ElapsedSec)
    exit 0
}
Write-Host ("[verify-conn] FAIL  port={0} reason={1}" -f $r.Port, $r.Reason)
Write-Host '[verify-conn] what PASS means: GET /api/v1/status returns kernelAlive=true,'
Write-Host '[verify-conn] i.e. the request really travelled HTTP -> node server ->'
Write-Host '[verify-conn] KRS\Service_Exchange -> Service_Base and came back.'
Write-Host '[verify-conn] a listening port alone is NOT a connection.'
Write-Host '[verify-conn] next: check the "Q_A Web Server" and "Q_A Kernel Service" windows;'
Write-Host '[verify-conn] run scripts\stop-all.cmd and scripts\start-all.cmd again.'
exit 1