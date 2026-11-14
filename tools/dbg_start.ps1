# 以完全脱离方式重启沙盒 daemon（不受调用 shell 生命周期影响）
param(
    [string]$Dir = 'D:\AGI\Q_A\AI0001\Q_A\前端网页\app\data\sandbox\dbg\x64\Release',
    [switch]$NoDiag
)
Get-Process Service_Base -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Milliseconds 800
Remove-Item (Join-Path $Dir 'daemon_err.log') -ErrorAction SilentlyContinue
Remove-Item (Join-Path $Dir 'daemon_out.log') -ErrorAction SilentlyContinue
Remove-Item (Join-Path $Dir 'svc_engine_crash.log') -ErrorAction SilentlyContinue
Remove-Item (Join-Path $Dir 'svc_attach_trace.log') -ErrorAction SilentlyContinue
$env:QA_DIAG = if ($NoDiag) { $null } else { '1' }
if ($NoDiag) { Remove-Item Env:\QA_DIAG -ErrorAction SilentlyContinue }
$p = Start-Process -FilePath (Join-Path $Dir 'Service_Base.exe') `
    -ArgumentList '--sandbox','--daemon' `
    -WorkingDirectory $Dir -WindowStyle Hidden -PassThru `
    -RedirectStandardOutput (Join-Path $Dir 'daemon_out.log') `
    -RedirectStandardError (Join-Path $Dir 'daemon_err.log')
Start-Sleep -Seconds 8
Write-Output ("started pid=" + $p.Id + " exited=" + $p.HasExited)
